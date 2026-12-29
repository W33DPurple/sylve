#pragma once
// Push Chant, the melody machine: what a phrase is and what can be done to it.
// Pure C++17, no Rack dependency (tests/test_chant.cpp).
//
// A PHRASE is a monophonic line of up to 64 notes over 1 to 64 steps; a step
// is a division of the beat (1/32 to 1/4, its own for each phrase, so two
// phrases of different lengths drift against each other: polymeter). A note
// is written in DEGREES of the key, not in pitches, so that a phrase lands in
// whatever key and mood Push Core has: degree 0 = the root, 7 = the root an
// octave up, plus a chromatic alteration of a semitone or two for a note
// outside the mood. The degrees are those of a seven-note frame: the mood
// itself, or, for the pentatonic mood, the major scale snapped to it, so that
// a phrase keeps its contour in every mood.
//
// Everything below is bounded (64 notes, a few hundred operations), allocates
// nothing and runs on the audio thread: a transform, Continue and the
// counter-melody are computed at the press and take effect on the next bar.
#include "../core/HarmonyLink.hpp"
#include "../core/StepGrammar.hpp"
#include "../theory/Theory.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace chant {

constexpr int kMaxNotes = 128;  // (lot 1212, longueurs) 64 before
constexpr int kMaxSteps = 128;  // (lot 1212, longueurs) 64 before: any length 1..128
/// (lot 1212) The bounds GEN drew with when there were 64 steps: its dice stay the same.
constexpr int kGenSteps = 64;
// (patterns32, 2026-11-22) one phrase per rack scene, A1-D8 (core/ScenePages.hpp).
constexpr int kSlots = 32;
constexpr int kBar16Ticks = 96;  // 24 ppqn; 16 sixteenths: a bar of 4/4 (the rack's bar: meterWeight, Phrase::barSteps)
constexpr int kDivisions = 5;
constexpr int kDivTicks[kDivisions] = {3, 6, 8, 12, 24};
constexpr const char* kDivNames[kDivisions] = {"1/32", "1/16", "1/8T", "1/8", "1/4"};
constexpr int kDefaultDiv = 1;  // 1/16

// --- (lot2012 mesure step 2) the rack's meter seen from a phrase ------------------------
// A phrase's steps count from a bar line (its offset aside, as ever). Where a step
// falls in the bar of the rack's meter says how strong it is; in 4/4 every
// function below gives what `% 96`, `% 48`, `% 24`, `% 12` gave before.

/// The weight of a position `g` (ticks from a bar line) in the rack's meter: 4 the
/// bar line, 3 its middle beat (4/4: beat 3, 6/8: the second dotted beat, 12/8:
/// beat 3; none in 3/4, 5/4, 7/8), 2 a beat, 1 an eighth, 0 the rest.
inline int meterWeight(int g) {
	const core::meter::State m = core::meter::current();
	const core::meter::Def& d = core::meter::def(m.id);
	const int tpb = m.ticksPerBar();
	int p = g % tpb;
	if (p < 0)
		p += tpb;
	if (p == 0)
		return 4;
	if (d.beats % 2 == 0 && p == d.beatAt[d.beats / 2] * core::meter::kStepTicks)
		return 3;
	for (int k = 1; k < d.beats; k++)
		if (p == d.beatAt[k] * core::meter::kStepTicks)
			return 2;
	return p % 12 == 0 ? 1 : 0;
}
/// Ticks from the beat at or before position `g` (4/4: g % 24).
inline int meterInBeat(int g) {
	const core::meter::State m = core::meter::current();
	const core::meter::Def& d = core::meter::def(m.id);
	const int tpb = m.ticksPerBar();
	int p = g % tpb;
	if (p < 0)
		p += tpb;
	int at = 0;
	for (int k = 1; k < d.beats; k++)
		if (p >= d.beatAt[k] * core::meter::kStepTicks)
			at = d.beatAt[k] * core::meter::kStepTicks;
	return p - at;
}
/// The meter's beat is a dotted quarter (6/8, 12/8): its beat divides in three.
inline bool meterCompound() {
	const int id = core::meter::id();
	return id == core::meter::M68 || id == core::meter::M128;
}
/// (lot2012 mesure3) THE CELLS OF A PHRASE IN THE METER. RHYTHM and CONTINUE draw (and
/// read) a rhythm by cells of four steps, bit 0 the beat. In sixteenths, in the rack's
/// meter (not 4/4), the span (`span` steps from step `from` of the phrase, which counts
/// from a bar line) is cut in the meter's beats instead: a cell is a beat (4 steps in 3/4;
/// in a dotted beat of 6/8 or 12/8 its bits fall on the triplet eighths and the last
/// sixteenth: 0 2 4 5, MeterGrid's beatSub); the beats that start in the span. Else (4/4,
/// another division): cells of four from the span's start, as before.
inline bool meterCellsOn(int span, int stepTicks) {
	return core::meter::stepsPerBar() != 16 && stepTicks == core::meter::kStepTicks && span > 0;
}
/// Beat `q` of the phrase (counted from its bar line): its first step and its length.
inline void meterBeatAbs(int q, int& start, int& len) {
	const core::meter::Def& d = core::meter::def(core::meter::id());
	const int bar = q / d.beats, k = q % d.beats;
	start = bar * d.steps + d.beatAt[k];
	len = (k + 1 < d.beats ? d.beatAt[k + 1] : d.steps) - d.beatAt[k];
}
/// The first beat starting at or after step `from`.
inline int meterFirstBeat(int from) {
	int q = 0, st = 0, ln = 0;
	for (meterBeatAbs(q, st, ln); st < from; meterBeatAbs(++q, st, ln)) {
	}
	return q;
}
/// The cells over the span.
inline int cellCount(int span, int stepTicks, int from = 0) {
	if (!meterCellsOn(span, stepTicks))
		return (span + 3) / 4;
	int n = 0, st = 0, ln = 0;
	for (int q = meterFirstBeat(from);; q++, n++) {
		meterBeatAbs(q, st, ln);
		if (st >= from + span)
			return n;
	}
}
/// The step (from the span's start) of bit `b` (0..3) of cell `c`, -1 = none.
inline int cellStep(int c, int b, int span, int stepTicks, int from = 0) {
	if (!meterCellsOn(span, stepTicks))
		return c * 4 + b;
	int st = 0, len = 0;
	meterBeatAbs(meterFirstBeat(from) + c, st, len);
	static const int kT[4] = {0, 2, 4, 5};
	const int o = len == 6 ? kT[b & 3] : (b < len ? b : -1);
	return o < 0 ? -1 : st + o - from;
}
/// A step of the span no cell plays (between the triplet eighths of a dotted beat).
inline bool cellBetween(int step, int stepTicks) {
	if (!meterCellsOn(1, stepTicks))
		return false;
	const int spb = core::meter::stepsPerBar();
	int st = 0, len = 0;
	const int j = step % spb;
	const int q = meterFirstBeat(j + 1) - 1;
	meterBeatAbs(q < 0 ? 0 : q, st, len);
	return len == 6 && ((j - st) & 1);
}
/// A new phrase: one bar of the rack's meter in sixteenths (16 in 4/4).
inline uint8_t meterBarSixteenths() { return static_cast<uint8_t>(core::meter::stepsPerBar()); }

// --- dice --------------------------------------------------------------------------

/// Seeded, the same on every machine: the same seed gives the same phrase.
struct Rng {
	uint32_t state = 1;
	explicit Rng(uint32_t s = 1) { seed(s); }
	void seed(uint32_t s) { state = s ? s : 0x9E3779B9u; }
	uint32_t next() {
		uint32_t x = state;
		x ^= x << 13;
		x ^= x >> 17;
		x ^= x << 5;
		state = x;
		return x;
	}
	float uniform() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	int below(int n) { return n <= 0 ? 0 : static_cast<int>(uniform() * static_cast<float>(n)) % n; }
	bool chance(float p) { return uniform() < p; }
};
inline uint32_t hash(uint32_t a, uint32_t b) {
	uint32_t x = a * 0x9E3779B9u + b + 0x7F4A7C15u;
	x ^= x >> 16;
	x *= 0x85EBCA6Bu;
	x ^= x >> 13;
	x *= 0xC2B2AE35u;
	x ^= x >> 16;
	return x;
}
inline float hash01(uint32_t a, uint32_t b) { return static_cast<float>(hash(a, b) >> 8) * (1.f / 16777216.f); }

/// (lot1512 liste) CHAOS (+ STYLE 2/2 AUTO, encoder 8; the owner: "too little random, too
/// much in the style"): at each note as it plays, a pass at a time (`key`: the pass and the
/// note; `seed` GEN's), at dose `chaos` (0..1): a note drops out (the rhythm broken, at
/// most a quarter of them), a note moves 1-4 degrees out of the motif (staying in the scale),
/// a jump of an octave, a gate cut short or held over. Nothing is written into the phrase:
/// at 0 CHANT plays as before, to the bit; the same seed, the same disorder.
struct ChaosHit {
	bool drop = false;
	int degrees = 0;   // the move in the scale
	int octave = 0;    // -1, 0, +1
	int gate = 0;      // -1 = short, +1 = held over
};
inline ChaosHit chaosHit(float chaos, uint32_t seed, uint32_t key) {
	ChaosHit h;
	if (!(chaos > 0.f))
		return h;
	const float c = chaos > 1.f ? 1.f : chaos;
	const uint32_t k = key ^ 0x5EED1512u;
	if (hash01(seed ^ 0xC0A5u, k) < 0.25f * c) {
		h.drop = true;
		return h;
	}
	if (hash01(seed ^ 0xC0A6u, k) < 0.6f * c) {
		h.degrees = 1 + static_cast<int>(hash01(seed ^ 0xC0A7u, k) * 3.99f);
		if (hash01(seed ^ 0xC0A8u, k) < 0.5f)
			h.degrees = -h.degrees;
	}
	if (hash01(seed ^ 0xC0A9u, k) < 0.3f * c)
		h.octave = hash01(seed ^ 0xC0AAu, k) < 0.5f ? -1 : 1;
	const float g = hash01(seed ^ 0xC0ABu, k);
	h.gate = g < 0.3f * c ? -1 : (g < 0.45f * c ? 1 : 0);
	return h;
}
inline uint32_t nextSeed(uint32_t s) {
	uint32_t x = hash(s, 0x51ED27u);
	return x ? x : 1u;
}

// --- notes and phrases ----------------------------------------------------------------

enum Ornament : uint8_t { OrnNone, OrnGrace, OrnMordent, OrnTrill, OrnScoop, OrnCount };
constexpr const char* kOrnamentNames[OrnCount] = {"none", "GRACE", "MORDENT", "TRILL", "SCOOP"};

/// The trig conditions of a note (the grammar of every machine: RACINE's list).
enum Cond : uint8_t {
	C_ALWAYS, C_1_2, C_2_2, C_1_3, C_2_3, C_3_3, C_1_4, C_2_4, C_3_4, C_4_4, C_FIRST, C_NOTFIRST,
	// (lot 0812D, verrous, G3) Then the A:B of FORET's list that were missing
	// (1:5 .. 8:8, core/StepExtras.hpp), at the end: a phrase of before reads as it was.
	C_RATIO58,
	// (lot 0812F, glisse, G3) Then FILL, !FILL, PRE, !PRE of FORET's list, at
	// the end (a phrase of before reads as it was). NEI: CHANT has one line.
	C_FILL = C_RATIO58 + 5 + 6 + 7 + 8, C_NOTFILL, C_PRE, C_NOTPRE,
	C_LAST,  // (corrjeu) the last pass before another scene (core/StepExtras.hpp)
	C_COUNT
};
constexpr const char* kCondNames[C_COUNT] = {"ALWAYS", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "FIRST", "!FIRST",
	"1:5", "2:5", "3:5", "4:5", "5:5", "1:6", "2:6", "3:6", "4:6", "5:6", "6:6",
	"1:7", "2:7", "3:7", "4:7", "5:7", "6:7", "7:7", "1:8", "2:8", "3:8", "4:8", "5:8", "6:8", "7:8", "8:8",
	"FILL", "!FILL", "PRE", "!PRE", "LAST"};  // (lot 0812F)
/// (lot 0812F, glisse) PRE / !PRE read the last result of a conditional note.
constexpr bool condReadsPre(int c) { return c == C_PRE || c == C_NOTPRE; }
/// (lot 0812F, glisse, G7) The dice decide it (FREEZE writes it): A:B, PRE.
constexpr bool condIsDice(int c) { return (c >= C_1_2 && c <= C_4_4) || (c >= C_RATIO58 && c < C_FILL) || condReadsPre(c); }
/// (corrjeu) A note the dice decide: PROB under 100 %, or a condition of dice; FILL and FIRST are the player's.
constexpr bool noteIsDice(int cond, int prob) { return cond != C_ALWAYS ? condIsDice(cond) : prob < 100; }
/// Whether a note of condition `c` plays on pass `pass` of its phrase
/// ((lot 0812F) `fill`: FILL held; `pre`: the last conditional note's result).
inline bool condition(int c, int64_t pass, bool fill = false, bool pre = true) {
	int64_t p = pass < 0 ? -pass : pass;
	switch (c) {
		case C_1_2: return p % 2 == 0;
		case C_2_2: return p % 2 == 1;
		case C_1_3: return p % 3 == 0;
		case C_2_3: return p % 3 == 1;
		case C_3_3: return p % 3 == 2;
		case C_1_4: return p % 4 == 0;
		case C_2_4: return p % 4 == 1;
		case C_3_4: return p % 4 == 2;
		case C_4_4: return p % 4 == 3;
		case C_FIRST: return pass == 0;
		case C_NOTFIRST: return pass != 0;
		case C_FILL: return fill;  // (lot 0812F)
		case C_NOTFILL: return !fill;
		case C_PRE: return pre;
		case C_NOTPRE: return !pre;
		case C_LAST: return core::lastLap();
		default:
			if (c >= C_RATIO58 && c < C_FILL) {  // (lot 0812D) 1:5 .. 8:8
				int a, b;
				core::trigCondRatio(core::trigRatioCond(1, 5) + (c - C_RATIO58), a, b);
				return p % b == a - 1;
			}
			return true;
	}
}
constexpr int kMaxRatchet = 4;

/// A step's locks (the grammar of every machine): ids of CHANT's settings
/// (chant::Param), values 0..1 over their range.
using Locks = core::LockList<8>;
inline bool sameLocks(const Locks& a, const Locks& b) {
	if (a.count() != b.count())
		return false;
	for (int i = 0; i < Locks::kMax; i++)
		if (a.id[i] >= 0 && (!b.has(a.id[i]) || b.get(a.id[i], -1.f) != a.value[i] || b.condOf(a.id[i]) != a.cond[i]))  // (lot 1512, verrous) + its condition
			return false;
	return true;
}

struct Note {
	uint8_t start = 0;   // step
	uint8_t len = 1;     // steps, 1..kMaxSteps
	int8_t degree = 0;   // of the seven-note frame, from the root
	int8_t chroma = 0;   // semitones added (a note outside the mood)
	uint8_t vel = 100;   // 1..127
	uint8_t prob = 100;  // 0..100 %
	int8_t micro = 0;    // ticks early (-) or late (+), at most half a step
	uint8_t slide = 0;   // 1 = tied into the next note, which glides
	uint8_t orn = 0;     // Ornament
	uint8_t cond = 0;    // Cond (the grammar of the steps; 0 = always)
	uint8_t ratch = 1;   // 1..4 strikes in its first step
	uint8_t glide = 0;   // (lot 0812F, glisse) 1 = its locks slide to the next note's (SLIDE LOCK)
	Locks locks;         // the settings this note plays with (Device, a step held + an encoder)
	bool operator==(const Note& o) const {
		return start == o.start && len == o.len && degree == o.degree && chroma == o.chroma && vel == o.vel && prob == o.prob
		       && micro == o.micro && slide == o.slide && orn == o.orn && cond == o.cond && ratch == o.ratch && glide == o.glide && sameLocks(locks, o.locks);
	}
	bool operator!=(const Note& o) const { return !(*this == o); }
};

struct Phrase {
	Note n[kMaxNotes];
	uint8_t count = 0;
	uint8_t length = meterBarSixteenths();  // steps: a new phrase is one bar of the rack's meter (16 in 4/4)
	uint8_t div = kDefaultDiv;
	int16_t offset = 0;      // ticks from a bar line to its first step (a recording starts on its first note)

	int stepTicks() const { return kDivTicks[div < kDivisions ? div : kDefaultDiv]; }
	int loopTicks() const { return length * stepTicks(); }
	int barSteps() const { return core::meter::ticksPerBar() / stepTicks(); }  // (lot2012 mesure) the rack's bar
	/// (lot2012 mesure) A beat of the rack's meter in steps (a dotted quarter in 6/8: 6 in 1/16).
	int beatSteps() const {
		const int b = core::meter::beatTicks() / stepTicks();
		return b > 0 ? b : 1;
	}
	/// (lot 0812, A14) Step `s` falls on a beat (a quarter) at this division:
	/// every 4th step in 1/16, every 2nd in 1/8, every 3rd in 1/8T, every 8th
	/// in 1/32 (it was `s % 4` whatever the division).
	bool onBeat(int s) const { return onBeatAt(s, stepTicks()); }
	/// (lot2012 mesure) A beat of the rack's meter (a dotted quarter in 6/8, 12/8).
	static bool onBeatAt(int s, int stepTicks) { return meterWeight(s * stepTicks) >= 2; }
	bool has() const { return count > 0; }
	void clear() {
		count = 0;
		offset = 0;
	}
	/// The note that starts on `step`, -1 = none.
	int find(int step) const {
		for (int i = 0; i < count; i++)
			if (n[i].start == step)
				return i;
		return -1;
	}
	/// The note that sounds on `step` (its start or its tail), -1 = none.
	int covering(int step) const {
		for (int i = 0; i < count; i++)
			if (step >= n[i].start && step < n[i].start + n[i].len)
				return i;
		return -1;
	}
	void sort() {
		for (int i = 1; i < count; i++) {
			Note v = n[i];
			int j = i - 1;
			while (j >= 0 && n[j].start > v.start) {
				n[j + 1] = n[j];
				j--;
			}
			n[j + 1] = v;
		}
	}
	/// One line: a note on a step replaces the one there. False when full.
	bool put(const Note& note) {
		if (note.start >= length)
			return false;
		int at = find(note.start);
		if (at >= 0) {
			n[at] = note;
			return true;
		}
		if (count >= kMaxNotes)
			return false;
		n[count++] = note;
		sort();
		return true;
	}
	void remove(int i) {
		if (i < 0 || i >= count)
			return;
		for (int k = i; k < count - 1; k++)
			n[k] = n[k + 1];
		count--;
	}
	/// One voice: a note ends where the next one starts, and inside the phrase.
	void fit() {
		sort();
		int w = 0;
		for (int i = 0; i < count; i++) {
			if (n[i].start >= length)
				continue;
			if (w > 0 && n[w - 1].start == n[i].start) {
				n[w - 1] = n[i];
				continue;
			}
			n[w++] = n[i];
		}
		count = static_cast<uint8_t>(w);
		for (int i = 0; i < count; i++) {
			int end = i + 1 < count ? n[i + 1].start : length;
			int room = end - n[i].start;
			if (n[i].len > room)
				n[i].len = static_cast<uint8_t>(room < 1 ? 1 : room);
			if (n[i].len < 1)
				n[i].len = 1;
			int half = stepTicks() / 2;
			if (n[i].micro > half)
				n[i].micro = static_cast<int8_t>(half);
			if (n[i].micro < -half)
				n[i].micro = static_cast<int8_t>(-half);
		}
	}
	bool operator==(const Phrase& o) const {
		if (count != o.count || length != o.length || div != o.div || offset != o.offset)
			return false;
		for (int i = 0; i < count; i++)
			if (n[i] != o.n[i])
				return false;
		return true;
	}
	bool operator!=(const Phrase& o) const { return !(*this == o); }
};

// --- the key: degrees to pitches -------------------------------------------------------

/// Push Core's mood and root. Pitches are semitones, 0 = C4.
struct Key {
	const theory::Scale* scale = &theory::mood(0);
	int root = 0;
	/// Seven degrees, whatever the scale has (theory::frameOf); pitch() then
	/// takes the nearest note of the scale.
	const theory::Scale& frame() const { return theory::frameOf(*scale); }
	/// The pitch of a degree (octave 4 holds degree 0).
	int pitch(int degree, int chroma = 0) const {
		int p = root + theory::degreeToSemitone(frame(), degree);
		if (scale->size != 7)
			p = theory::quantize(*scale, root, p);
		return p + chroma;
	}
	/// The degree and the alteration of a pitch.
	void fromPitch(int p, int& degree, int& chroma) const {
		degree = theory::pitchToDegree(frame(), root, p);
		chroma = p - pitch(degree, 0);
		if (chroma > 2 || chroma < -2) {  // the pentatonic frame: take the nearest degree that holds it
			for (int d = degree - 2; d <= degree + 2; d++)
				if (std::abs(p - pitch(d, 0)) < std::abs(chroma)) {
					degree = d;
					chroma = p - pitch(d, 0);
				}
		}
	}
	bool inScale(int p) const { return theory::inScale(*scale, root, p); }
	int pc(int p) const { return theory::floorMod(p, 12); }
};

// --- the harmony of the moment -----------------------------------------------------------

/// What CHANT knows of the harmony: the chord of a Push Chords in the rack
/// (core/HarmonyLink.hpp) or, without one, the key alone.
struct Harmony {
	bool fromChords = false;
	core::HarmonyFrame f;
	bool hasChord() const { return fromChords && f.any(); }
	/// The stable notes: those of the chord, or the tonic triad of the key.
	uint16_t stable(const Key& k) const {
		if (hasChord())
			return f.mask;
		uint16_t m = 0;
		for (int d : {0, 2, 4})
			m = static_cast<uint16_t>(m | (1u << k.pc(k.pitch(d))));
		return m;
	}
	int rootPc(const Key& k) const { return hasChord() ? f.rootPc : k.pc(k.root); }
	bool isStable(const Key& k, int p) const { return (stable(k) >> k.pc(p)) & 1u; }
};

/// How a pad of the keyboard lights (the harmony guide).
enum Role : uint8_t { RoleOut, RoleScale, RoleTonic, RoleChord, RoleChordRoot };
inline Role role(const Key& k, const Harmony& h, int p) {
	int pc = k.pc(p);
	if (h.hasChord()) {
		if (pc == h.f.rootPc)
			return RoleChordRoot;
		if ((h.f.mask >> pc) & 1u)
			return RoleChord;
	}
	if (!k.inScale(p))
		return RoleOut;
	if (pc == k.pc(k.root))
		return RoleTonic;
	return RoleScale;
}
/// What a note is to the chord ("root", "3rd"...) or to the key ("deg 4").
inline void roleName(const Key& k, const Harmony& h, int p, char* out, size_t size) {
	int pc = k.pc(p);
	if (h.hasChord() && ((h.f.mask >> pc) & 1u)) {
		int iv = theory::floorMod(pc - h.f.rootPc, 12);
		const char* names[12] = {"root", "b9", "9th", "3rd", "3rd", "11th", "#11", "5th", "b13", "6th", "7th", "7th"};
		std::snprintf(out, size, "%s", names[iv]);
		return;
	}
	int d = 0, c = 0;
	k.fromPitch(p, d, c);
	std::snprintf(out, size, "%sdeg %d", c > 0 ? "#" : c < 0 ? "b" : "", theory::floorMod(d, 7) + 1);
}
/// Consonant with each other (unison, thirds, fifth, sixths, octaves).
inline bool consonant(int a, int b) {
	int iv = theory::floorMod(a - b, 12);
	return iv == 0 || iv == 3 || iv == 4 || iv == 7 || iv == 8 || iv == 9;
}

// --- styles: rhythmic cells and phrase shapes ----------------------------------------------

/// A cell is four steps: bit k = a note on step k (bit 0 = the beat).
struct Style {
	const char* name;   // <= 8 characters
	uint8_t cell[16];   // weight of each cell
	float repeat, step, third, leap;  // the intervals the style likes
	uint8_t div;        // the division a phrase made from nothing gets
	float legato;       // how much of the gap a note holds
	float slide;        // share of tied notes
};
// (dekel melodie, 2026-11-17) Four styles of before became the owner's: RIFF
// TECHNO, CALL+RSP DEEP, HOOK LO-FI, FREE DOWNTEMP (the same places: a patch
// keeps its number; only a new GEN writes in the new style). GEN itself
// writes with the voices of ChantWrite.hpp; these cells and intervals stay
// for RHYTHM, MUTATE RHYTHM and Continue.
// (2026-11-23, v2 styles melo) Eight more after the eight of before (their
// numbers stay: a patch keeps its style): the goa riff, the acid line, the
// tekno motif round one note, the hard riff, the full-on roll, the dark psy
// roll down low, the hi-tech roll on the thirty-seconds, the psychill melody.
// Their pads: + STYLE row 8 with Shift (the second eight), Shift + New + the
// arrows (the second page).
// (v4 balayage, 2026-11-23) A third page of four: the acid riff of the tribe
// on the off-beat, the hardtek riff, the hardcore stabs, the small organic
// figures of the forest. Their pads: + STYLE, the arrows (the page of row 8:
// 3/3) then a pad; Shift + New + the arrows (page 3) + a pad of row 1.
// (lot 0812D mental) Two more at the end (the numbers of before stay): MENTAL,
// the melodic acid of the mental (Six ou Sept: a 303 phrase that walks and
// answers itself), and ACIDCORE, the 303 riff hammered (sixteenths, slides,
// the octave). Their pads: 5 and 6 of the third page (+ STYLE's arrows, Shift + New + the arrows).
constexpr int kStyles = 31;  // (lot 2512, machines) + DNB LATIN AFRO ORIENT, 27 before;  // (lot2012 schant) + SWING at the end; (lot 0812D mental) 20 before; (lot 1212 styles) 22 before, + FREE; (corr melodie, M5) + FUNK JAZZ CLASSIC
constexpr int kStylesV2 = 16;  // (v4 balayage) the sixteen of before the third page
constexpr int kStylesOld = 8;  // the eight of before (+ STYLE's row 8 without Shift)
//                                      cells by mask: 0     1  2  3  4  5  6  7  8  9 10 11 12 13 14 15
constexpr Style kStyle[kStyles] = {
	{"SONG",     {1, 3, 0, 1, 0, 4, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0}, 0.15f, 0.50f, 0.25f, 0.10f, 1, 0.92f, 0.05f},
	{"PSY LEAD", {0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 2, 0, 2, 0, 6}, 0.20f, 0.45f, 0.20f, 0.15f, 1, 0.60f, 0.15f},
	{"TECHNO",   {0, 1, 2, 1, 2, 2, 1, 1, 0, 2, 3, 1, 0, 1, 1, 0}, 0.35f, 0.35f, 0.15f, 0.15f, 1, 0.50f, 0.10f},
	{"ARPEGGIO", {0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5}, 0.05f, 0.10f, 0.60f, 0.25f, 1, 0.80f, 0.00f},
	{"AMBIENT",  {5, 4, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 0.10f, 0.55f, 0.25f, 0.10f, 3, 1.00f, 0.30f},
	{"DEEP",     {1, 1, 1, 1, 2, 2, 1, 0, 1, 2, 2, 1, 0, 1, 0, 0}, 0.20f, 0.45f, 0.25f, 0.10f, 1, 0.60f, 0.05f},
	{"LO-FI",    {2, 2, 0, 1, 1, 3, 0, 0, 1, 2, 0, 0, 0, 1, 0, 0}, 0.20f, 0.50f, 0.20f, 0.10f, 1, 0.80f, 0.08f},
	{"DOWNTMPO", {4, 3, 0, 1, 1, 3, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0}, 0.15f, 0.55f, 0.20f, 0.10f, 1, 0.90f, 0.15f},
	// (v2 styles melo)
	{"GOA",      {0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 2, 0, 3, 0, 6}, 0.10f, 0.45f, 0.30f, 0.20f, 1, 0.65f, 0.15f},
	{"ACID",     {0, 1, 1, 2, 1, 3, 1, 2, 0, 2, 2, 2, 1, 2, 2, 2}, 0.30f, 0.35f, 0.15f, 0.25f, 1, 0.55f, 0.35f},
	{"TEKNO",    {0, 0, 1, 1, 1, 1, 2, 2, 0, 1, 2, 2, 1, 2, 3, 2}, 0.55f, 0.30f, 0.10f, 0.05f, 1, 0.45f, 0.05f},
	{"HRDTECHN", {0, 1, 1, 1, 2, 3, 1, 1, 0, 2, 2, 1, 1, 1, 1, 0}, 0.35f, 0.35f, 0.20f, 0.15f, 1, 0.35f, 0.05f},
	{"FULL-ON",  {0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 2, 0, 2, 0, 6}, 0.25f, 0.45f, 0.20f, 0.10f, 1, 0.65f, 0.10f},
	{"DARKPSY",  {0, 0, 0, 0, 0, 1, 0, 2, 0, 0, 0, 2, 0, 2, 0, 5}, 0.35f, 0.50f, 0.10f, 0.05f, 1, 0.55f, 0.20f},
	{"HI-TECH",  {0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 2, 0, 6}, 0.15f, 0.40f, 0.30f, 0.15f, 0, 0.55f, 0.05f},
	{"PSYCHILL", {5, 3, 0, 1, 1, 2, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0}, 0.10f, 0.55f, 0.25f, 0.10f, 3, 0.95f, 0.25f},
	// (v4 balayage) the third page: the cells off the beat (masks with step 3 and not the beat) for TRIBE
	{"TRIBE",    {0, 1, 1, 1, 3, 2, 3, 2, 0, 1, 2, 2, 2, 1, 3, 1}, 0.35f, 0.30f, 0.15f, 0.25f, 1, 0.50f, 0.30f},
	{"HARDTEK",  {0, 1, 1, 1, 3, 2, 2, 1, 0, 2, 2, 1, 2, 1, 2, 0}, 0.45f, 0.30f, 0.15f, 0.10f, 1, 0.30f, 0.03f},
	{"HARDCORE", {0, 2, 1, 2, 1, 3, 1, 2, 0, 2, 1, 2, 1, 2, 1, 1}, 0.40f, 0.30f, 0.20f, 0.10f, 1, 0.25f, 0.00f},
	{"FOREST",   {0, 1, 0, 1, 1, 2, 0, 1, 0, 2, 1, 1, 1, 2, 1, 3}, 0.20f, 0.45f, 0.20f, 0.15f, 1, 0.55f, 0.12f},
	// (lot 0812D mental) the third page, pads 5 and 6
	{"MENTAL",   {0, 1, 1, 2, 1, 3, 1, 2, 0, 2, 2, 3, 1, 3, 2, 3}, 0.25f, 0.40f, 0.20f, 0.25f, 1, 0.60f, 0.40f},
	{"ACIDCORE", {0, 1, 1, 2, 1, 2, 2, 3, 0, 1, 2, 3, 1, 3, 3, 6}, 0.40f, 0.30f, 0.10f, 0.30f, 1, 0.50f, 0.45f},
	// (lot 1212 styles) FREE: no genre's frame, every cell as likely, every interval welcome
	{"FREE",     {1, 2, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2}, 0.20f, 0.30f, 0.25f, 0.30f, 1, 0.60f, 0.15f},
	// (corr melodie, M5) the genres of the rack it lacked, at the end: the funk riff (sixteenths off
	// the beat, short), the bebop line (running eighths, steps, the swing), the cantabile (long, stepwise)
	{"FUNK",     {0, 2, 1, 2, 1, 2, 2, 2, 0, 3, 2, 2, 1, 2, 2, 1}, 0.25f, 0.35f, 0.20f, 0.20f, 1, 0.40f, 0.05f},
	{"JAZZ",     {1, 1, 1, 2, 1, 3, 1, 1, 1, 3, 1, 2, 1, 2, 1, 2}, 0.05f, 0.55f, 0.25f, 0.15f, 3, 0.75f, 0.05f},
	{"CLASSIC",  {4, 3, 0, 1, 1, 3, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0}, 0.10f, 0.60f, 0.20f, 0.10f, 3, 0.95f, 0.10f},
	// (lot2012 schant) SWING, the electro swing: short syncopated riffs of the 30s horns, notes repeated
	{"SWING",    {1, 2, 1, 2, 1, 3, 1, 1, 0, 3, 2, 2, 1, 2, 1, 1}, 0.40f, 0.35f, 0.15f, 0.10f, 3, 0.55f, 0.05f},
	// (lot 2512, machines) what the list had not: the broken beat, the claves, the twelve-eight, the maqam
	{"DNB",      {1, 2, 1, 2, 1, 3, 1, 1, 0, 3, 2, 1, 1, 2, 1, 1}, 0.20f, 0.45f, 0.20f, 0.20f, 1, 0.70f, 0.10f},
	{"LATIN",    {0, 1, 1, 2, 2, 2, 3, 2, 0, 3, 3, 2, 1, 2, 2, 1}, 0.15f, 0.25f, 0.30f, 0.30f, 1, 0.45f, 0.00f},
	{"AFRO",     {0, 1, 1, 2, 1, 2, 2, 3, 0, 2, 2, 2, 1, 2, 2, 2}, 0.25f, 0.35f, 0.25f, 0.15f, 2, 0.45f, 0.00f},
	{"ORIENT",   {1, 2, 0, 2, 0, 3, 0, 2, 0, 2, 0, 1, 1, 3, 0, 2}, 0.15f, 0.65f, 0.10f, 0.10f, 1, 0.85f, 0.25f},
};
constexpr int kStyleFree = 22;  // (lot 1212 styles) at the end: the numbers of before stay
inline const Style& style(int i) { return kStyle[i < 0 ? 0 : (i >= kStyles ? kStyles - 1 : i)]; }
/// (corr melodie, M4) How strongly a note on beat 1 or 3 is drawn to the chord heard, by
/// style (the chance it moves to the nearest chord tone, Fit OFF): the songs and the chill
/// ones strongly, the psy rolls and the riffs not at all (their pedal and their grind stay).
inline float beatPullOf(int st) {
	const char* n = style(st).name;
	for (const char* s : {"SONG", "DEEP", "LO-FI", "DOWNTMPO", "PSYCHILL", "AMBIENT", "JAZZ", "CLASSIC"})
		if (!std::strcmp(n, s))
			return 0.85f;
	if (std::strcmp(n, "DNB") == 0 || std::strcmp(n, "LATIN") == 0)  // (lot 2512, machines)
		return 0.6f;
	return std::strcmp(n, "FUNK") == 0 || std::strcmp(n, "SWING") == 0 ? 0.5f : 0.f;  // (lot2012 schant) SWING as FUNK
}
inline float intervalPrior(const Style& s, int iv) {
	int a = iv < 0 ? -iv : iv;
	return a == 0 ? s.repeat : a == 1 ? s.step : a == 2 ? s.third : (a <= 4 ? s.leap : s.leap * 0.3f);
}
inline int popcount4(int m) { return (m & 1) + ((m >> 1) & 1) + ((m >> 2) & 1) + ((m >> 3) & 1); }

/// Draws among `w[0..n)` (all zero: the first).
template <int N>
inline int roulette(const float (&w)[N], Rng& rng) {
	float total = 0.f;
	for (float v : w)
		total += v > 0.f ? v : 0.f;
	if (total <= 0.f)
		return 0;
	float x = rng.uniform() * total;
	int last = 0;  // (corr3) the rounding let none be found: the last that has a weight
	for (int i = 0; i < N; i++) {
		float v = w[i] > 0.f ? w[i] : 0.f;
		if (x < v)
			return i;
		x -= v;
		last = v > 0.f ? i : last;
	}
	return last;
}

/// The nearest degree to `d` that is a stable note (the tonic preferred when as near).
inline int nearestStable(const Key& k, const Harmony& h, int d, bool tonicOnly) {
	for (int r = 0; r <= 7; r++)
		for (int s : {-1, 1}) {
			int c = d + r * s;
			int p = k.pitch(c);
			bool ok = tonicOnly ? k.pc(p) == k.pc(k.root) : h.isStable(k, p);
			if (ok)
				return c;
			if (r == 0)
				break;
		}
	return d;
}

// --- the transforms ----------------------------------------------------------------------
// Each reads `in` and writes `out` (never the same object), deterministic for a
// seed. They keep what their name promises: tests/test_chant.cpp checks it.

/// Bounds of the degrees of a phrase.
inline void range(const Phrase& p, int& lo, int& hi) {
	lo = 127;
	hi = -128;
	for (int i = 0; i < p.count; i++) {
		lo = p.n[i].degree < lo ? p.n[i].degree : lo;
		hi = p.n[i].degree > hi ? p.n[i].degree : hi;
	}
	if (p.count == 0)
		lo = hi = 0;
}

/// VARY: the same rhythm (starts, lengths, velocities untouched), the same
/// contour (each interval keeps its direction), other degrees.
inline bool vary(const Phrase& in, Phrase& out, const Key& k, const Harmony& h, uint32_t seed, float amount) {
	out = in;
	if (in.count < 2)
		return false;
	Rng rng(hash(seed, 1));
	float p = 0.25f + 0.75f * (amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount));
	int lo, hi;
	range(in, lo, hi);
	// (crash test, 17/11) The room to move: two degrees past the phrase's range
	// while it is narrow, none once it spans kVarySpan (40 VARY in a row took a
	// SONG phrase from 0..+9 to -9..+28: each VARY widened it by two).
	constexpr int kVarySpan = 11;
	int room = (kVarySpan - (hi - lo)) / 2;
	room = room < 0 ? 0 : (room > 2 ? 2 : room);
	// (FIX2) The room no longer walks: 200 VARY still took SONG 0..+9 to -5..+15
	// (each VARY measured from where the last one left). The room stops at a
	// window around the tonic (-3..+11 degrees); a phrase already past it (a
	// GEN, a hand) keeps its notes but is not pushed further.
	constexpr int kVaryLo = -3, kVaryHi = 11;
	int roomDn = lo - room < kVaryLo ? (lo > kVaryLo ? lo - kVaryLo : 0) : room;
	int roomUp = hi + room > kVaryHi ? (hi < kVaryHi ? kVaryHi - hi : 0) : room;
	bool changed = false;
	for (int pass = 0; pass < 2 && !changed; pass++)
		for (int i = 1; i < in.count; i++) {
			int iv = in.n[i].degree - in.n[i - 1].degree;
			int was = out.n[i - 1].degree;
			int nv = iv;
			if (rng.chance(pass ? 1.f : p)) {
				int d = rng.chance(0.5f) ? 1 : -1;
				if (rng.chance(0.2f))
					d *= 2;
				nv = iv + d;
				if (iv > 0 && nv < 1)
					nv = iv + 1;
				if (iv < 0 && nv > -1)
					nv = iv - 1;
				if (iv == 0)
					nv = rng.chance(0.5f) ? 0 : d > 0 ? 1 : -1;
				int to = was + nv;
				if (to < lo - roomDn || to > hi + roomUp)
					nv = iv;
			}
			// Still outside (the notes before it moved): back to its own degree.
			int to = was + nv;
			out.n[i].degree = static_cast<int8_t>(to < lo - roomDn || to > hi + roomUp ? in.n[i].degree : to);
			if (out.n[i].degree != in.n[i].degree) {
				out.n[i].chroma = 0;
				changed = true;
			}
			if (pass && changed)
				break;
		}
	// A phrase that ended at home still ends at home.
	int last = in.count - 1;
	if (h.isStable(k, k.pitch(in.n[last].degree, in.n[last].chroma))) {
		int prev = out.n[last - 1].degree;
		int iv = in.n[last].degree - in.n[last - 1].degree;
		int want = nearestStable(k, h, out.n[last].degree, false);
		// Keep the direction of the last interval when a stable note allows it.
		if ((iv > 0 && want <= prev) || (iv < 0 && want >= prev))
			want = nearestStable(k, h, prev + (iv > 0 ? 2 : -2), false);
		bool inside = want >= lo - roomDn && want <= hi + roomUp;  // (FIX2) the home note does not walk either
		if (inside && ((iv > 0 && want > prev) || (iv < 0 && want < prev) || iv == 0))
			out.n[last].degree = static_cast<int8_t>(want);
	}
	return out != in;
}

/// ANSWER: a response with the same rhythm that ends on the tonic. A phrase
/// of half the room or less becomes a question / answer pair (twice as long:
/// the question, then the answer); a longer one answers its first half with
/// its second half. The question ends away from home. `grow` false (a span
/// of steps held, 2026-10-27): always the second way, the length kept.
inline bool answer(const Phrase& in, Phrase& out, const Key& k, const Harmony& h, uint32_t seed, float amount, bool grow = true) {
	out = in;
	if (in.count == 0)
		return false;
	int half = in.length;
	Phrase call = in;
	if (grow && 2 * in.length <= kMaxSteps && 2 * in.count <= kMaxNotes) {
		out.length = static_cast<uint8_t>(2 * in.length);
	}
	else {
		half = in.length / 2;
		call.count = 0;
		for (int i = 0; i < in.count; i++)
			if (in.n[i].start < half)
				call.n[call.count++] = in.n[i];
		call.length = static_cast<uint8_t>(half);
		out.count = call.count;
		for (int i = 0; i < call.count; i++)
			out.n[i] = call.n[i];
		if (call.count == 0)
			return false;
	}
	// The question: its last note leaves home (a step above the tonic).
	int q = call.count - 1;
	if (k.pc(k.pitch(out.n[q].degree, out.n[q].chroma)) == k.pc(k.root)) {
		out.n[q].degree = static_cast<int8_t>(out.n[q].degree + 1);
		out.n[q].chroma = 0;
	}
	// The answer: the same rhythm, a little varied, home at the end.
	Phrase varied;
	vary(call, varied, k, h, seed, amount * 0.5f);
	int base = out.count;
	for (int i = 0; i < call.count && out.count < kMaxNotes; i++) {
		Note nn = varied.n[i];
		nn.start = static_cast<uint8_t>(call.n[i].start + half);
		nn.len = call.n[i].len;
		out.n[out.count++] = nn;
	}
	int last = out.count - 1;
	if (last >= base) {
		out.n[last].degree = static_cast<int8_t>(nearestStable(k, h, out.n[last].degree, true));
		out.n[last].chroma = 0;
	}
	out.fit();
	return true;
}

/// SEQUENCE: the motif (the first bar, or the first half of a short phrase)
/// played again a degree higher (`dir` = +1) or lower each time, in the scale.
inline bool sequence(const Phrase& in, Phrase& out, int dir) {
	out = in;
	if (in.count == 0)
		return false;
	int m = in.barSteps();
	if (in.length < 2 * m)
		m = in.length / 2;
	if (m < 1)
		return false;
	Note motif[kMaxNotes];
	int mc = 0;
	for (int i = 0; i < in.count; i++)
		if (in.n[i].start < m)
			motif[mc++] = in.n[i];
	if (mc == 0)
		return false;
	out.count = 0;
	for (int rep = 0; rep * m < in.length; rep++)
		for (int i = 0; i < mc && out.count < kMaxNotes; i++) {
			Note nn = motif[i];
			int s = motif[i].start + rep * m;
			if (s >= in.length)
				continue;
			nn.start = static_cast<uint8_t>(s);
			nn.degree = static_cast<int8_t>(motif[i].degree + rep * dir);
			if (rep > 0)
				nn.chroma = 0;
			out.n[out.count++] = nn;
		}
	out.fit();
	return out != in;
}

/// INVERT: every interval upside down, around the first note.
inline bool invert(const Phrase& in, Phrase& out) {
	out = in;
	if (in.count == 0)
		return false;
	int axis = in.n[0].degree;
	for (int i = 0; i < in.count; i++) {
		out.n[i].degree = static_cast<int8_t>(2 * axis - in.n[i].degree);
		out.n[i].chroma = static_cast<int8_t>(-in.n[i].chroma);
	}
	return out != in;
}

/// RETROGRADE: the phrase backwards in time, every note at its mirror place.
inline bool retrograde(const Phrase& in, Phrase& out) {
	out = in;
	if (in.count == 0)
		return false;
	out.count = 0;
	for (int i = in.count - 1; i >= 0; i--) {
		Note nn = in.n[i];
		int s = in.length - in.n[i].start - in.n[i].len;
		nn.start = static_cast<uint8_t>(s < 0 ? 0 : s);
		nn.micro = static_cast<int8_t>(-in.n[i].micro);
		// What tied note i to the next one now ties the one before it.
		nn.slide = i > 0 ? in.n[i - 1].slide : 0;
		out.n[out.count++] = nn;
	}
	out.fit();
	return out != in;
}

// --- a span of steps (2026-10-27) -------------------------------------------------------------
// With steps held, a transform acts on the notes that start from the first
// held step to the last one: they are cut out as a phrase of their own (step
// `lo` = its step 0, its length to the end of the last of them, at least to
// `hi`), transformed, and put back; the notes outside do not move (a note
// before the span whose tail reached into it ends where a new note starts).

/// The length of the span lo..hi of `in`: to `hi`, or to the end of the last
/// note that starts in it (never past the phrase). 0 = no step of the phrase.
inline int spanLength(const Phrase& in, int lo, int hi) {
	if (lo < 0 || lo >= in.length || hi < lo)
		return 0;
	int end = (hi < in.length ? hi : in.length - 1) + 1;
	for (int i = 0; i < in.count; i++)
		if (in.n[i].start >= lo && in.n[i].start <= hi && in.n[i].start + in.n[i].len > end)
			end = in.n[i].start + in.n[i].len;
	if (end > in.length)
		end = in.length;
	return end - lo;
}
/// The notes of `in` that start in lo..hi, as a phrase of `spanLength` steps.
inline void spanCut(const Phrase& in, int lo, int hi, Phrase& sub) {
	sub = Phrase();
	sub.div = in.div;
	sub.length = static_cast<uint8_t>(spanLength(in, lo, hi));
	for (int i = 0; i < in.count; i++)
		if (in.n[i].start >= lo && in.n[i].start <= hi) {
			Note nn = in.n[i];
			nn.start = static_cast<uint8_t>(nn.start - lo);
			sub.n[sub.count++] = nn;
		}
	sub.fit();
}
/// `in` with the notes that start in lo..hi replaced by those of `sub`
/// (moved back by `lo`; a note of `sub` past `len` steps is left out).
inline void spanPaste(const Phrase& in, int lo, int hi, const Phrase& sub, int len, Phrase& out) {
	out = in;
	out.count = 0;
	for (int i = 0; i < in.count; i++)
		if (in.n[i].start < lo || in.n[i].start > hi)
			out.n[out.count++] = in.n[i];
	for (int i = 0; i < sub.count && out.count < kMaxNotes; i++) {
		if (sub.n[i].start >= len)
			continue;
		Note nn = sub.n[i];
		nn.start = static_cast<uint8_t>(nn.start + lo);
		if (nn.start + nn.len > lo + len)
			nn.len = static_cast<uint8_t>(lo + len - nn.start);
		out.n[out.count++] = nn;
	}
	out.fit();
}

/// The onsets of a new rhythm: `want` steps among `length`, drawn by cells of
/// the style. Sorted, the first on step 0.
inline int drawOnsets(int length, int want, const Style& st, Rng& rng, uint8_t* steps, int stepTicks = kDivTicks[kDefaultDiv]) {
	bool on[kMaxSteps] = {};
	int got = 0;
	const int cells = cellCount(length, stepTicks);  // (lot2012 mesure3) the meter's beats
	for (int c = 0; c < cells; c++) {
		float w[16];
		for (int m = 0; m < 16; m++)
			w[m] = static_cast<float>(st.cell[m]) + 0.05f;
		int mask = roulette(w, rng);
		for (int b = 0; b < 4; b++) {
			const int at = cellStep(c, b, length, stepTicks);
			if ((mask >> b) & 1 && at >= 0 && at < length && !on[at]) {
				on[at] = true;
				got++;
			}
		}
	}
	if (length > 0 && !on[0]) {
		on[0] = true;
		got++;
	}
	// Too many: drop off-beat ones first; too few: add.
	for (int guard = 0; got > want && guard < 4 * kGenSteps; guard++) {
		int s = 1 + rng.below(length - 1);
		bool weak = !Phrase::onBeatAt(s, stepTicks);  // (lot 0812, A14) the beats of the division
		if (on[s] && (weak || guard > 2 * kGenSteps)) {
			on[s] = false;
			got--;
		}
	}
	for (int guard = 0; got < want && got < length && guard < 8 * kGenSteps; guard++) {
		int s = rng.below(length);
		if (guard < 4 * kGenSteps && cellBetween(s, stepTicks))
			continue;  // (lot2012 mesure3) the triplet eighths first
		if (!on[s]) {
			on[s] = true;
			got++;
		}
	}
	int n = 0;
	for (int s = 0; s < length; s++)
		if (on[s])
			steps[n++] = static_cast<uint8_t>(s);
	return n;
}

/// RHYTHM: a new rhythm from the style, the same notes in the same order.
inline bool rhythm(const Phrase& in, Phrase& out, const Style& st, uint32_t seed) {
	out = in;
	if (in.count == 0)
		return false;
	Rng rng(hash(seed, 2));
	uint8_t steps[kMaxSteps];
	int want = in.count > in.length ? in.length : in.count;
	int n = 0;
	for (int attempt = 0; attempt < 6; attempt++) {
		n = drawOnsets(in.length, want, st, rng, steps, in.stepTicks());
		bool same = n == in.count;
		for (int i = 0; same && i < n; i++)
			same = steps[i] == in.n[i].start;
		if (!same || in.length <= in.count)
			break;
	}
	out.count = static_cast<uint8_t>(n);
	for (int i = 0; i < n; i++) {
		Note nn = in.n[i];
		nn.start = steps[i];
		int gap = (i + 1 < n ? steps[i + 1] : in.length) - steps[i];
		int len = static_cast<int>(std::lround(static_cast<float>(gap) * st.legato));
		nn.len = static_cast<uint8_t>(len < 1 ? 1 : len);
		nn.micro = 0;
		out.n[i] = nn;
	}
	out.fit();
	return true;
}

/// THIN: passing notes taken away (off the beat, not a stable note, or
/// between two neighbours); the note before holds over the gap.
inline bool thin(const Phrase& in, Phrase& out, const Key& k, const Harmony& h, uint32_t seed, float amount) {
	out = in;
	if (in.count < 3)
		return false;
	Rng rng(hash(seed, 3));
	bool drop[kMaxNotes] = {};
	int cand = -1, dropped = 0;
	for (int i = 1; i + 1 < in.count; i++) {
		const Note& a = in.n[i - 1];
		const Note& b = in.n[i];
		const Note& c = in.n[i + 1];
		bool weak = !in.onBeat(b.start);  // (lot 0812, A14)
		bool passing = (b.degree - a.degree) * (c.degree - b.degree) > 0 && std::abs(b.degree - a.degree) == 1;
		bool unstable = !h.isStable(k, k.pitch(b.degree, b.chroma));
		if (!weak && !unstable)
			continue;
		cand = cand < 0 ? i : cand;
		float p = (0.2f + 0.8f * amount) * (passing || unstable ? 1.f : 0.5f);
		if (rng.chance(p) && !drop[i - 1]) {
			drop[i] = true;
			dropped++;
		}
	}
	if (dropped == 0 && cand >= 0)
		drop[cand] = true;
	if (cand < 0)
		return false;
	out.count = 0;
	for (int i = 0; i < in.count; i++) {
		if (drop[i]) {
			if (out.count > 0) {
				int next = i + 1 < in.count ? in.n[i + 1].start : in.length;
				Note& prev = out.n[out.count - 1];
				int gapBefore = in.n[i].start - (prev.start + prev.len);
				if (gapBefore <= 0)
					prev.len = static_cast<uint8_t>(next - prev.start);
			}
			continue;
		}
		out.n[out.count++] = in.n[i];
	}
	out.fit();
	return out.count < in.count;
}

/// FILL: passing notes added, stepwise between two notes a third or more
/// apart, in the middle of the gap.
inline bool fill(const Phrase& in, Phrase& out, const Key& k, uint32_t seed, float amount) {
	(void) k;
	out = in;
	if (in.count == 0)
		return false;
	Rng rng(hash(seed, 4));
	Note add[kMaxNotes];
	int na = 0, cand = -1;
	for (int i = 0; i < in.count; i++) {
		const Note& a = in.n[i];
		bool lastNote = i + 1 == in.count;
		int bStart = lastNote ? in.length + in.n[0].start : in.n[i + 1].start;
		int bDeg = lastNote ? in.n[0].degree : in.n[i + 1].degree;
		int gap = bStart - a.start;
		int dist = bDeg - a.degree;
		if (gap < 2)
			continue;
		bool leap = dist >= 2 || dist <= -2;
		bool roomy = gap >= 4;
		if (!leap && !roomy)
			continue;
		int mid = a.start + gap / 2;
		if (mid >= in.length)
			continue;
		if (cand < 0)
			cand = i;
		float p = (0.2f + 0.8f * amount) * (leap ? 1.f : 0.4f);
		if (!rng.chance(p) || in.count + na >= kMaxNotes)
			continue;
		Note nn = a;
		nn.start = static_cast<uint8_t>(mid);
		nn.len = static_cast<uint8_t>(bStart - mid > 0 ? bStart - mid : 1);
		nn.degree = static_cast<int8_t>(leap ? a.degree + (dist > 0 ? 1 : -1) : a.degree + 1);
		nn.chroma = 0;
		nn.vel = static_cast<uint8_t>(a.vel * 4 / 5 > 0 ? a.vel * 4 / 5 : 1);
		nn.slide = 0;
		nn.orn = 0;
		nn.micro = 0;
		add[na++] = nn;
	}
	if (na == 0 && cand >= 0) {
		// At least one, on the first place that takes one.
		Rng again(hash(seed, 5));
		Phrase tmp;
		(void) again;
		const Note& a = in.n[cand];
		bool lastNote = cand + 1 == in.count;
		int bStart = lastNote ? in.length + in.n[0].start : in.n[cand + 1].start;
		int bDeg = lastNote ? in.n[0].degree : in.n[cand + 1].degree;
		int dist = bDeg - a.degree;
		Note nn = a;
		nn.start = static_cast<uint8_t>(a.start + (bStart - a.start) / 2);
		nn.len = 1;
		nn.degree = static_cast<int8_t>(dist >= 2 || dist <= -2 ? a.degree + (dist > 0 ? 1 : -1) : a.degree + 1);
		nn.chroma = 0;
		nn.vel = static_cast<uint8_t>(a.vel * 4 / 5 > 0 ? a.vel * 4 / 5 : 1);
		nn.slide = nn.orn = 0;
		nn.micro = 0;
		if (nn.start < in.length && in.count < kMaxNotes)
			add[na++] = nn;
	}
	if (na == 0)
		return false;
	for (int i = 0; i < na; i++) {
		// The note before ends where the new one starts.
		for (int j = 0; j < out.count; j++)
			if (out.n[j].start < add[i].start && out.n[j].start + out.n[j].len > add[i].start)
				out.n[j].len = static_cast<uint8_t>(add[i].start - out.n[j].start);
		if (out.find(add[i].start) < 0 && out.count < kMaxNotes)
			out.n[out.count++] = add[i];
	}
	out.fit();
	return out.count > in.count;
}

// --- Continue: the next two bars, in the style of what was played -------------------------
//
// THE MODEL. What was played (the first two bars of the phrase) is counted:
// (1) its rhythm, cut in cells of four steps, as a first-order Markov chain
// of cells (which cell follows which); (2) its melody as a first-order chain
// of intervals in degrees (which interval follows which), with how often each
// one came; (3) its contour: the range it used and its centre, which pulls
// the new notes back; its velocities on and off the beat, how much of a gap a
// note holds, how often notes are tied. The next two bars are drawn from those
// counts mixed with the style chosen (its cells and its intervals): Variation
// is how much the style weighs against what was played. The harmony then
// constrains the draw: the notes on the half-bars are notes of the chord that
// sounds (the tonic triad without Chords), the other beats prefer them, every
// note is in the mood, and the last note is a stable one, the tonic first.
// Same phrase, same harmony, same seed: the same two bars.

struct Model {
	float cell[16] = {};
	float cellNext[16][16] = {};
	float iv[15] = {};
	float ivNext[15][15] = {};
	int lastCell = -1, lastIv = 7, lastDegree = 0;
	int lo = 0, hi = 7;
	float centre = 2.f;
	float velStrong = 100.f, velWeak = 80.f, legato = 0.85f, slide = 0.05f;
	int notes = 0;

	void learn(const Phrase& src, int steps) {
		*this = Model();
		int prevCell = -1;
		const int cells = cellCount(steps, src.stepTicks());  // (lot2012 mesure3) the meter's beats
		for (int c = 0; c < cells; c++) {
			int mask = 0;
			for (int b = 0; b < 4; b++) {
				const int at = cellStep(c, b, steps, src.stepTicks());
				if (at >= 0 && at < steps && src.find(at) >= 0)
					mask |= 1 << b;
			}
			cell[mask] += 1.f;
			if (prevCell >= 0)
				cellNext[prevCell][mask] += 1.f;
			prevCell = mask;
		}
		lastCell = prevCell;
		int prevIv = -1;
		float vs = 0.f, vw = 0.f, ns = 0.f, nw = 0.f, leg = 0.f, sl = 0.f, sum = 0.f;
		lo = 127;
		hi = -128;
		for (int i = 0; i < src.count && src.n[i].start < steps; i++) {
			const Note& nn = src.n[i];
			notes++;
			lo = nn.degree < lo ? nn.degree : lo;
			hi = nn.degree > hi ? nn.degree : hi;
			sum += nn.degree;
			if (src.onBeat(nn.start)) {  // (lot 0812, A14)
				vs += nn.vel;
				ns += 1.f;
			}
			else {
				vw += nn.vel;
				nw += 1.f;
			}
			int next = i + 1 < src.count && src.n[i + 1].start < steps ? src.n[i + 1].start : steps;
			int gap = next - nn.start;
			leg += gap > 0 ? static_cast<float>(nn.len) / static_cast<float>(gap) : 1.f;
			sl += nn.slide ? 1.f : 0.f;
			if (i > 0) {
				int d = nn.degree - src.n[i - 1].degree;
				d = d < -7 ? -7 : (d > 7 ? 7 : d);
				iv[d + 7] += 1.f;
				if (prevIv >= 0)
					ivNext[prevIv][d + 7] += 1.f;
				prevIv = d + 7;
			}
			lastDegree = nn.degree;
		}
		if (notes == 0) {
			lo = 0;
			hi = 7;
			centre = 2.f;
			return;
		}
		lastIv = prevIv >= 0 ? prevIv : 7;
		centre = sum / static_cast<float>(notes);
		if (ns > 0.f)
			velStrong = vs / ns;
		if (nw > 0.f)
			velWeak = vw / nw;
		else
			velWeak = velStrong * 0.85f;
		legato = leg / static_cast<float>(notes);
		slide = sl / static_cast<float>(notes);
	}
};

/// The source span of Continue in steps: two bars, at most half the room.
inline int continueSpan(const Phrase& p) {
	int span = 2 * p.barSteps();
	if (span > kGenSteps / 2)
		span = kGenSteps / 2;
	if (p.has() && p.length < span)
		span = p.length;
	return span;
}

/// CONTINUE. `in`: what was played; `out`: it, then the next two bars (the
/// proposal). An empty phrase gets two bars from the style alone (New).
inline bool continuePhrase(const Phrase& in, Phrase& out, const Key& k, const Harmony& h, const Style& st, uint32_t seed,
                           float variation, float density) {
	Rng rng(hash(seed, 6));
	Phrase src = in;
	if (!in.has()) {
		src = Phrase();
		src.div = st.div;
	}
	int span = in.has() ? continueSpan(in) : 0;
	int prop = in.has() ? span : continueSpan(src);
	Model m;
	m.learn(src, span);
	float learnW = in.has() ? 1.f - 0.7f * variation : 0.f;
	float styleW = 0.3f + variation;
	out = src;
	out.count = 0;
	for (int i = 0; i < src.count; i++)
		if (src.n[i].start < span)
			out.n[out.count++] = src.n[i];
	out.length = static_cast<uint8_t>(span + prop);
	if (!in.has())
		out.offset = 0;
	// Cells.
	int prev = m.lastCell;
	uint8_t onsets[kMaxSteps];
	int no = 0;
	const int cells = cellCount(prop, src.stepTicks(), span);  // (lot2012 mesure3) the meter's beats
	for (int c = 0; c < cells; c++) {
		float w[16];
		for (int mask = 0; mask < 16; mask++) {
			float learned = (prev >= 0 ? m.cellNext[prev][mask] : 0.f) + 0.5f * m.cell[mask];
			float styled = static_cast<float>(st.cell[mask]) * 0.25f;
			w[mask] = learnW * learned + styleW * styled + 0.02f;
			w[mask] *= std::exp((density - 0.5f) * 1.2f * static_cast<float>(popcount4(mask) - 2));
		}
		int mask = roulette(w, rng);
		for (int b = 0; b < 4; b++) {
			const int at = cellStep(c, b, prop, src.stepTicks(), span);
			if ((mask >> b) & 1 && at >= 0 && at < prop)
				onsets[no++] = static_cast<uint8_t>(span + at);
		}
		prev = mask;
	}
	if (no == 0)
		onsets[no++] = static_cast<uint8_t>(span);
	// Degrees, velocities, lengths.
	int deg = m.lastDegree, prevIv = m.lastIv;
	int half = src.barSteps() / 2 > 0 ? src.barSteps() / 2 : 1;
	uint16_t stableMask = h.stable(k);
	for (int o = 0; o < no && out.count < kMaxNotes; o++) {
		int s = onsets[o];
		bool hard = (s - span) % half == 0;
		bool beat = src.onBeat(s);  // (lot 0812, A14)
		bool last = o + 1 == no;
		float w[15];
		for (int i = 0; i < 15; i++) {
			int ivl = i - 7;
			int d = deg + ivl;
			float learned = m.ivNext[prevIv][i] + 0.5f * m.iv[i];
			float styled = intervalPrior(st, ivl);
			float x = learnW * learned + styleW * styled * 2.f + 0.01f;
			if (d < m.lo - 2 || d > m.hi + 2)
				x *= 0.05f;
			x *= std::exp(-std::fabs(static_cast<float>(d) - m.centre) * 0.08f);
			bool stable = (stableMask >> k.pc(k.pitch(d))) & 1u;
			if (hard || last)
				x = stable ? x : 0.f;
			else if (beat)
				x *= stable ? 3.f : 0.35f;
			if (last && k.pc(k.pitch(d)) == k.pc(k.root))
				x *= 2.f;
			w[i] = x;
		}
		int pick = roulette(w, rng);
		float total = 0.f;
		for (float v : w)
			total += v;
		int d = deg + pick - 7;
		if (total <= 0.f)
			d = nearestStable(k, h, deg, last);
		Note nn;
		nn.start = static_cast<uint8_t>(s);
		int next = o + 1 < no ? onsets[o + 1] : out.length;
		int gap = next - s;
		float leg = in.has() ? m.legato : st.legato;
		int len = static_cast<int>(std::lround(static_cast<float>(gap) * (leg > 1.f ? 1.f : leg)));
		nn.len = static_cast<uint8_t>(len < 1 ? 1 : len);
		nn.degree = static_cast<int8_t>(d);
		float v = beat ? m.velStrong : m.velWeak;
		v += (rng.uniform() - 0.5f) * 12.f;
		nn.vel = static_cast<uint8_t>(v < 30.f ? 30 : (v > 127.f ? 127 : static_cast<int>(v)));
		nn.slide = !last && gap == nn.len && rng.chance(in.has() ? m.slide : st.slide) ? 1 : 0;
		out.n[out.count++] = nn;
		prevIv = pick;
		deg = d;
	}
	out.fit();
	return true;
}

// --- MUTATE, anchored (2026-11-03, the law of the four machines) ---------------------------
// MUTATE is a variation of the ANCHOR (the phrase as it was before the first
// MUTATE, or as GEN or the player last wrote it), never of the variation
// before: a hundred presses stay at the distance Variation sets, Delete + New
// goes back to the anchor. The kind (Shift + New + a pad of row 2, or the
// "Mut Kind" of + STYLE for New itself):
//   ALL       the degrees of the whole phrase, its rhythm kept (VARY, as before)
//   NOTES     the degrees after the first bar (the idea kept, the answer moves)
//   RHYTHM    a new rhythm from the style in the answer (the second half; the
//             whole phrase from Variation 75 %), the same notes in order
//   ACCENTS   the velocities (the strong steps lifted, the others softer) and
//             the slides (where the line moves by a step)
//   FILL      the last bar only: from its middle, a run toward the first note
//             of the phrase (the next downbeat)
//   OCTAVES   notes an octave up or down (never the first)
//   ORNAMENT  ornaments on the longer notes (grace, mordent, trill, scoop)
// Same anchor, same seed, same amount: the same result.
enum MutKind : uint8_t { MutAll, MutNotes, MutRhythm, MutAccents, MutFill, MutOctaves, MutOrnaments, MutKinds };
constexpr const char* kMutKindNames[MutKinds] = {"ALL", "NOTES", "RHYTHM", "ACCENTS", "FILL", "OCTAVES", "ORNAMENT"};
/// The kinds as the pads of row 2 give them (Shift + New held), left to right
/// (the order RACINE's agent set: NOTES, RHYTHM, ACCENTS/SLIDES, FILL, OCTAVES).
constexpr int kMutPads[MutKinds] = {MutNotes, MutRhythm, MutAccents, MutFill, MutOctaves, MutOrnaments, MutAll};

/// A number that changes when anything of the phrase changes (its notes, their
/// locks): the anchor knows whether the phrase is still the variation it made.
inline uint32_t phraseHash(const Phrase& p) {
	uint32_t h = hash(0x51A7u, static_cast<uint32_t>(p.count) | static_cast<uint32_t>(p.length) << 8 | static_cast<uint32_t>(p.div) << 16);
	h = hash(h, static_cast<uint32_t>(static_cast<uint16_t>(p.offset)));
	for (int i = 0; i < p.count; i++) {
		const Note& n = p.n[i];
		h = hash(h, static_cast<uint32_t>(n.start) | static_cast<uint32_t>(n.len) << 8 | static_cast<uint32_t>(static_cast<uint8_t>(n.degree)) << 16
		                | static_cast<uint32_t>(static_cast<uint8_t>(n.chroma)) << 24);
		h = hash(h, static_cast<uint32_t>(n.vel) | static_cast<uint32_t>(n.prob) << 8 | static_cast<uint32_t>(static_cast<uint8_t>(n.micro)) << 16
		                | static_cast<uint32_t>(n.slide | n.glide << 1) << 24);  // (lot 0812F) glide: 0 = as before
		h = hash(h, static_cast<uint32_t>(n.orn) | static_cast<uint32_t>(n.cond) << 8 | static_cast<uint32_t>(n.ratch) << 16);
		for (int k = 0; k < Locks::kMax; k++)
			if (n.locks.id[k] >= 0) {
				// As the patch writes it (five decimals): a patch read back keeps its mark.
				uint32_t q = static_cast<uint32_t>(std::lround(n.locks.value[k] * 10000.f));
				h = hash(h, static_cast<uint32_t>(n.locks.id[k]) * 2654435761u ^ q);
			}
	}
	return h ? h : 1u;
}

namespace detail {
/// `t` applied to the notes that start in lo..hi of `in` only (the span of the
/// steps), the rest kept. False: nothing there.
template <class T>
inline bool onSpan(const Phrase& in, int lo, int hi, Phrase& out, T&& t) {
	int len = spanLength(in, lo, hi);
	if (len <= 0)
		return false;
	Phrase cut, done;
	spanCut(in, lo, hi, cut);
	if (!t(cut, done))
		return false;
	spanPaste(in, lo, hi, done, len, out);
	return out != in;
}
}  // namespace detail

// --- MUTATE that keeps the form (dekel melodie, 2026-11-17) -------------------------------

/// MUTATE ALL, a phrase of four sections of a bar or more (GEN's): the motif
/// of the first section varied (VARY: the rhythm and the contour kept, other
/// degrees) and the same change in every section that repeats its rhythm
/// (three quarters of the notes of its first half at the same places: a breath
/// or a cadence at its end does not hide it), note for note at the same place;
/// the other notes and the last one (the cadence) stay. False: no section
/// repeats the first, or a shorter phrase (the caller VARYs the whole phrase).
inline bool mutateMotif(const Phrase& anchor, Phrase& out, const Key& k, const Harmony& h, uint32_t seed, float amount) {
	out = anchor;
	if (anchor.count < 4 || anchor.length % 4 != 0 || anchor.length < 8)
		return false;
	const int sec = anchor.length / 4;
	if (sec < anchor.barSteps())
		return false;  // the form is of bars: a phrase of one or two bars is varied whole, as before
	int8_t at0[kMaxSteps];  // section 0's note at each place (its index in the cut), -1 none
	for (int s = 0; s < sec; s++)
		at0[s] = -1;
	int c0 = 0, h0 = 0;
	const int half = sec / 2 > 0 ? sec / 2 : sec;
	for (int i = 0; i < anchor.count && anchor.n[i].start < sec; i++) {
		h0 += anchor.n[i].start < half;
		at0[anchor.n[i].start] = static_cast<int8_t>(c0++);
	}
	if (c0 < 2)
		return false;
	bool family[4] = {true, false, false, false};
	int fam = 1;
	for (int j = 1; j < 4; j++) {
		int hit = 0;  // the notes of the first half of section 0 found at their places in section j
		for (int i = 0; i < anchor.count; i++)
			if (anchor.n[i].start >= j * sec && anchor.n[i].start < j * sec + half && at0[anchor.n[i].start - j * sec] >= 0)
				hit++;
		if (h0 >= 1 && hit * 4 >= h0 * 3) {
			family[j] = true;
			fam++;
		}
	}
	if (fam < 2)
		return false;
	Phrase cut, varied;
	spanCut(anchor, 0, sec - 1, cut);
	if (!vary(cut, varied, k, h, seed, amount) || varied.count != cut.count)
		return false;
	int delta[kMaxNotes];
	for (int i = 0; i < cut.count; i++)
		delta[i] = varied.n[i].degree - cut.n[i].degree;
	for (int i = 0; i + 1 < out.count; i++) {
		int j = out.n[i].start / sec;
		if (j > 3 || !family[j])
			continue;
		int q = at0[out.n[i].start - j * sec];
		if (q >= 0 && q < cut.count && delta[q] != 0) {
			out.n[i].degree = static_cast<int8_t>(anchor.n[i].degree + delta[q]);
			out.n[i].chroma = 0;
		}
	}
	return out != anchor;
}

/// (lot 25) MUTATE ALL touches the rhythm too: until then every New kept the same attacks, the same number of notes and
/// the same lengths, in the 31 styles. One touch from 25 % of Variation, two from 60 %: an attack a step away, a note
/// cut in two, two notes tied, an accent (the second touch only). Laid on the first section and said again where it comes
/// back (the sections whose rhythm is its own, as mutateMotif); never the first note of a section nor the last of the
/// phrase. `out`: the phrase whose pitches just moved. True: the rhythm is another.
inline bool touchRhythm(Phrase& out, uint32_t seed, float a) {
	if (a < 0.25f || out.count < 3)
		return false;
	Rng rng(hash(seed, 0x70C4u));
	int parts = 1;
	if (out.length % 4 == 0 && out.length / 4 >= out.barSteps())
		parts = 4;
	const int sec = out.length / parts;
	auto family = [&](int j) {  // section j has the attacks of the first, one in four aside
		int all = 0, hit = 0;
		for (int i = 0; i < out.count && out.n[i].start < sec; i++) {
			all++;
			hit += out.find(out.n[i].start + j * sec) >= 0;
		}
		return all > 0 && hit * 4 >= all * 3;
	};
	bool fam[4] = {true, false, false, false};
	for (int j = 1; j < parts; j++)
		fam[j] = family(j);
	const uint8_t end = out.n[out.count - 1].start;
	bool moved = false;
	const int touches = a < 0.6f ? 1 : 2;
	for (int q = 0; q < touches; q++) {
		const bool accentToo = q > 0;
		for (int tries = 0; tries < 12; tries++) {
			int c0 = 0;
			while (c0 < out.count && out.n[c0].start < sec)
				c0++;
			if (c0 < 2)
				break;
			const Note was = out.n[1 + rng.below(c0 - 1)];
			const int at = was.start, i0 = out.find(at), next = i0 + 1 < c0 ? out.n[i0 + 1].start : sec;
			// A busy line loses a note, an empty one gains one: New after New stays about as full.
			const float full = static_cast<float>(c0) / static_cast<float>(sec), x = rng.uniform();
			const int kind = accentToo && x > 0.8f ? 3 : x < 0.4f ? 0 : full > 0.6f || (full > 0.25f && x < 0.6f) ? 2 : 1;
			const int by = rng.chance(0.5f) ? 1 : -1, half = (next - at) / 2;
			const int to = kind == 0 ? at + by : at + half;
			if (kind == 0 && (to <= 0 || to >= sec || out.find(to) >= 0))
				continue;
			if (kind == 1 && half < 1)
				continue;
			if (kind == 2 && c0 < 4)
				continue;
			if (kind == 3 && was.vel >= 120)
				continue;
			bool done = false;
			for (int j = 0; j < parts; j++) {
				const int s = j * sec, i = fam[j] ? out.find(s + at) : -1;
				if (i < 0 || (kind != 1 && kind != 3 && out.n[i].start == end))
					continue;
				Note n = out.n[i];
				if (kind == 3)
					out.n[i].vel = 124;
				else if (kind == 2) {  // tied: the note before holds over it
					const int over = n.start + n.len;
					Note& b = out.n[i - 1];
					b.len = static_cast<uint8_t>(over - b.start > 0 && over - b.start < kMaxSteps ? over - b.start : b.len);
					b.slide = 0;
					out.remove(i);
				}
				else if (kind == 0) {
					if (out.find(s + to) >= 0)
						continue;
					const int over = n.start + n.len;
					n.start = static_cast<uint8_t>(s + to);
					n.len = static_cast<uint8_t>(over > n.start ? over - n.start : 1);
					out.n[i] = n;
					if (i > 0 && out.n[i - 1].slide)  // tied before: tied still
						out.n[i - 1].len = static_cast<uint8_t>(n.start > out.n[i - 1].start ? n.start - out.n[i - 1].start : 1);
				}
				else {
					if (out.count >= kMaxNotes || out.find(s + to) >= 0)
						continue;
					const int over = n.start + (n.len > half ? n.len : half + 1);
					out.n[i].len = static_cast<uint8_t>(half);
					out.n[i].slide = 0;
					n.start = static_cast<uint8_t>(s + to);
					n.len = static_cast<uint8_t>(over - n.start > 0 ? over - n.start : 1);
					n.vel = static_cast<uint8_t>(n.vel > 50 ? n.vel - 14 : n.vel);
					n.orn = OrnNone;
					n.ratch = 1;
					out.put(n);
				}
				out.fit();
				done = true;
			}
			if (!done)
				continue;
			moved = moved || kind != 3;
			break;
		}
	}
	return moved;
}

inline bool mutate(const Phrase& anchor, Phrase& out, int kind, const Key& k, const Harmony& h, const Style& st, uint32_t seed, float amount) {
	out = anchor;
	if (!anchor.has())
		return false;
	float a = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	int bar = anchor.barSteps() > 0 ? anchor.barSteps() : 16;
	// The answer: after the first bar, or the second half of a phrase of a bar or less.
	int answerFrom = anchor.length > bar ? bar : anchor.length / 2;
	Rng rng(hash(seed, 0x6A7u + static_cast<uint32_t>(kind)));
	switch (kind) {
		case MutNotes: {
			bool ok = detail::onSpan(anchor, answerFrom, anchor.length - 1, out,
			                         [&](const Phrase& in, Phrase& o) { return vary(in, o, k, h, seed, a); });
			return ok || vary(anchor, out, k, h, seed, a);
		}
		case MutRhythm: {
			if (a >= 0.75f)
				return rhythm(anchor, out, st, seed) && out != anchor;
			bool ok = detail::onSpan(anchor, answerFrom, anchor.length - 1, out,
			                         [&](const Phrase& in, Phrase& o) { return rhythm(in, o, st, seed); });
			return ok || (rhythm(anchor, out, st, seed) && out != anchor);
		}
		case MutAccents: {
			bool changed = false;
			float p = 0.3f + 0.6f * a;
			for (int i = 0; i < out.count; i++) {
				Note& n = out.n[i];
				bool strong = out.onBeat(n.start);  // (lot 0812, A14)
				if (!rng.chance(p))
					continue;
				int v;
				if (strong)
					v = rng.chance(0.35f + 0.4f * a) ? 127 : 100 + rng.below(20);
				else
					v = 50 + rng.below(40);
				if (v != n.vel) {
					n.vel = static_cast<uint8_t>(v);
					changed = true;
				}
				if (i + 1 < out.count) {
					int iv = out.n[i + 1].degree - n.degree;
					bool step = iv == 1 || iv == -1;
					bool touching = n.start + n.len >= out.n[i + 1].start;
					uint8_t want = step && touching && rng.chance(0.2f + 0.5f * a) ? 1 : 0;
					if (want != n.slide) {
						n.slide = want;
						changed = true;
					}
				}
			}
			if (!changed && out.count > 0) {
				int i = rng.below(out.count);
				out.n[i].vel = static_cast<uint8_t>(out.n[i].vel >= 127 ? 90 : 127);
				changed = true;
			}
			return changed;
		}
		case MutFill: {
			// The last bar: what starts in its first half stays; from its middle,
			// a run a step at a time (two steps at low amounts) toward the first
			// note of the phrase, approached from a step away.
			int from = anchor.length > bar ? anchor.length - bar : 0;
			int mid = from + (anchor.length - from) / 2;
			int target = anchor.n[0].degree;
			int last = target + 2;
			int lastVel = 96;
			out.count = 0;
			for (int i = 0; i < anchor.count; i++) {
				if (anchor.n[i].start >= mid)
					continue;
				out.n[out.count++] = anchor.n[i];
				last = anchor.n[i].degree;
				lastVel = anchor.n[i].vel;
			}
			int every = a < 0.4f ? 2 : 1;
			int steps = (anchor.length - mid + every - 1) / every;
			if (steps <= 0)
				return false;
			int dir = rng.chance(0.5f) ? 1 : -1;
			int approach = target - dir;  // the run ends a step from the downbeat's note
			for (int s = 0; s < steps && out.count < kMaxNotes; s++) {
				Note nn;
				nn.start = static_cast<uint8_t>(mid + s * every);
				nn.len = static_cast<uint8_t>(every);
				float x = steps > 1 ? static_cast<float>(s) / static_cast<float>(steps - 1) : 1.f;
				nn.degree = static_cast<int8_t>(std::lround(static_cast<float>(last) + (static_cast<float>(approach) - static_cast<float>(last)) * x));
				if (s > 0 && nn.degree == out.n[out.count - 1].degree && rng.chance(0.6f))
					nn.degree = static_cast<int8_t>(nn.degree + (approach > last ? 1 : -1));
				int v = lastVel * 3 / 4 + 20 * s / steps;
				nn.vel = static_cast<uint8_t>(v < 1 ? 1 : (v > 127 ? 127 : v));
				out.n[out.count++] = nn;
			}
			out.fit();
			return out != anchor;
		}
		case MutOctaves: {
			bool changed = false;
			float p = 0.15f + 0.5f * a;
			for (int i = 1; i < out.count; i++)
				if (rng.chance(p)) {
					int d = out.n[i].degree + (rng.chance(0.5f) ? 7 : -7);
					if (d > anchor.n[i].degree + 7 || d < anchor.n[i].degree - 7 || d > 21 || d < -14)
						d = anchor.n[i].degree + (d > anchor.n[i].degree ? -7 : 7);
					out.n[i].degree = static_cast<int8_t>(d);
					changed = true;
				}
			if (!changed && out.count > 1) {
				int i = 1 + rng.below(out.count - 1);
				out.n[i].degree = static_cast<int8_t>(out.n[i].degree + (rng.chance(0.5f) ? 7 : -7));
				changed = true;
			}
			return changed;
		}
		case MutOrnaments: {
			bool changed = false;
			float p = 0.15f + 0.5f * a;
			for (int i = 0; i < out.count; i++) {
				Note& n = out.n[i];
				bool longish = n.len >= 2;
				if (!rng.chance(longish ? p : p * 0.4f))
					continue;
				uint8_t o = static_cast<uint8_t>(rng.chance(0.25f) ? OrnNone : 1 + rng.below(OrnCount - 1));
				if (o != n.orn) {
					n.orn = o;
					changed = true;
				}
			}
			if (!changed && out.count > 0) {
				int i = rng.below(out.count);
				out.n[i].orn = static_cast<uint8_t>(out.n[i].orn == OrnNone ? OrnMordent : OrnNone);
				changed = true;
			}
			return changed;
		}
		default:
			// (dekel melodie) ALL keeps the form: the motif varied where it repeats. (lot 25) Its rhythm touched
			// too, the same way; NOTES is what ALL did before, the pitches alone.
			if (!mutateMotif(anchor, out, k, h, seed, a) && !vary(anchor, out, k, h, seed, a))
				out = anchor;
			touchRhythm(out, seed, a);
			return out != anchor;
	}
}

// --- the counter-melody --------------------------------------------------------------------

enum CounterMode : uint8_t { CtrOff, Ctr3Up, Ctr3Down, Ctr6Up, Ctr6Down, CtrFree, CtrModes };
// (dekel melodie, 2026-11-17) ANSWER: the counter-melody plays in the silences
// of the melody (ChantWrite.hpp answerNote), after the six of the pads (+ STYLE
// row 6 keeps them: its pad 7 is Ctr>Syn); on the encoder Ctr Mode.
constexpr int CtrAnswer = CtrModes;
constexpr int kCounterModes = CtrModes + 1;
constexpr const char* kCounterNames[kCounterModes] = {"OFF", "3RD UP", "3RD DN", "6TH UP", "6TH DN", "FREE", "ANSWER"};

/// A second voice that follows the melody, note by note, as it plays.
struct Counter {
	int prevMel = -1000, prevCtr = -1000;
	uint32_t count = 0;
	void reset() {
		prevMel = prevCtr = -1000;
		count = 0;
	}
	/// Free counterpoint plays on the strong beats and under the long notes.
	static bool plays(int mode, bool strong, int lenSteps) { return mode != CtrAnswer && (mode != CtrFree || strong || lenSteps >= 2); }
	/// The counter pitch for a melody pitch. `strong`: on a beat.
	int pitchFor(int mel, bool strong, const Key& k, const Harmony& h, int mode, uint32_t seed) {
		int md = 0, mc = 0;
		k.fromPitch(mel, md, mc);
		int out = mel;
		if (mode == CtrFree)
			out = free(mel, md, strong, k, h, seed);
		else {
			int off = mode == Ctr3Up ? 2 : mode == Ctr3Down ? -2 : mode == Ctr6Up ? 5 : -5;
			bool above = off > 0;
			int best = -1000;
			float bestScore = -1e9f;
			// The diatonic third or sixth; on a beat a consonant one that is a note
			// of the chord, the nearest to the plain interval.
			for (int dd = -2; dd <= 2; dd++) {
				int c = k.pitch(md + off + dd);
				if (above ? c <= mel : c >= mel)
					continue;
				float score = -static_cast<float>(dd < 0 ? -dd : dd) * 2.f;
				if (consonant(c, mel))
					score += 10.f;
				else if (strong)
					score -= 100.f;
				if (strong && h.isStable(k, c))
					score += 1.5f;
				if (score > bestScore) {
					bestScore = score;
					best = c;
				}
			}
			out = best > -1000 ? best : k.pitch(md + off);
		}
		prevMel = mel;
		prevCtr = out;
		count++;
		return out;
	}

private:
	int free(int mel, int md, bool strong, const Key& k, const Harmony& h, uint32_t seed) {
		if (prevCtr < -999) {
			// It starts a sixth or a third below.
			for (int off : {-5, -2, -7})
				if (consonant(k.pitch(md + off), mel))
					return k.pitch(md + off);
			return mel - 12;
		}
		int dir = mel > prevMel ? -1 : mel < prevMel ? 1 : 0;  // contrary motion
		int cd = 0, cc = 0;
		k.fromPitch(prevCtr, cd, cc);
		Rng rng(hash(seed, count));
		int best = prevCtr;
		float bestScore = -1e9f;
		for (int step = -3; step <= 3; step++) {
			int c = k.pitch(cd + step);
			if (c >= mel || c < mel - 21)
				continue;
			float score = rng.uniform() * 0.5f;
			int s = step > 0 ? 1 : step < 0 ? -1 : 0;
			if (dir != 0 && s == dir)
				score += 3.f;
			else if (dir != 0 && s == -dir)
				score -= 2.f;
			score -= static_cast<float>(step < 0 ? -step : step) * 0.6f;
			bool cons = consonant(c, mel);
			// Parallel fifths and octaves are avoided.
			int ivNow = theory::floorMod(mel - c, 12), ivWas = theory::floorMod(prevMel - prevCtr, 12);
			bool parallel = (ivNow == 0 || ivNow == 7) && ivNow == ivWas && c != prevCtr;
			if (strong) {
				score += cons ? 6.f : -100.f;
				if (parallel)
					score -= 8.f;
				if (h.isStable(k, c))
					score += 1.f;
			}
			else
				score += cons ? 1.f : 0.f;
			if (score > bestScore) {
				bestScore = score;
				best = c;
			}
		}
		return best;
	}
};

// --- the factory phrases (Browse) ------------------------------------------------------------

struct FNote {
	uint8_t start, len;
	int8_t degree;
	uint8_t vel, slide;
};
struct Factory {
	const char* name;  // <= 8 characters
	uint8_t style, div, length;
	uint8_t count;
	FNote n[32];
};

constexpr Factory kFactory[] = {
	{"SUNRISE", 0, 1, 32, 9, {{0, 4, 0, 100, 0}, {4, 2, 2, 90, 0}, {6, 2, 4, 90, 0}, {8, 6, 5, 105, 0}, {14, 2, 4, 85, 0},
	                           {16, 4, 2, 100, 0}, {20, 2, 3, 85, 0}, {22, 2, 1, 85, 0}, {24, 8, 0, 100, 0}}},
	{"MORNING", 0, 1, 32, 10, {{0, 2, 4, 100, 0}, {2, 2, 5, 85, 0}, {4, 4, 4, 95, 0}, {8, 2, 2, 90, 0}, {10, 2, 4, 85, 0},
	                            {12, 4, 7, 110, 0}, {16, 3, 6, 100, 0}, {19, 1, 5, 80, 1}, {20, 4, 4, 95, 0}, {24, 8, 2, 100, 0}}},
	{"PSYLEAD1", 1, 1, 16, 16, {{0, 1, 0, 120, 0}, {1, 1, 7, 80, 0}, {2, 1, 4, 90, 0}, {3, 1, 7, 80, 0}, {4, 1, 5, 115, 0},
	                             {5, 1, 7, 80, 0}, {6, 1, 4, 90, 0}, {7, 1, 2, 80, 0}, {8, 1, 0, 120, 0}, {9, 1, 7, 80, 0},
	                             {10, 1, 4, 90, 0}, {11, 1, 7, 80, 0}, {12, 1, 5, 115, 0}, {13, 1, 4, 85, 0}, {14, 1, 2, 90, 0},
	                             {15, 1, 1, 85, 1}}},
	{"PSYLEAD2", 1, 1, 32, 20, {{0, 1, 4, 120, 0}, {2, 1, 4, 90, 0}, {3, 1, 5, 95, 0}, {4, 2, 7, 115, 1}, {6, 1, 6, 90, 0},
	                             {7, 1, 5, 85, 0}, {8, 1, 4, 120, 0}, {10, 1, 2, 90, 0}, {11, 1, 3, 90, 0}, {12, 2, 4, 115, 0},
	                             {16, 1, 4, 120, 0}, {18, 1, 4, 90, 0}, {19, 1, 5, 95, 0}, {20, 2, 9, 115, 1}, {22, 1, 8, 90, 0},
	                             {23, 1, 7, 85, 0}, {24, 1, 6, 120, 0}, {26, 1, 5, 90, 0}, {27, 1, 4, 90, 0}, {28, 4, 2, 110, 0}}},
	{"FOREST", 1, 1, 32, 24, {{0, 1, 0, 115, 0}, {1, 1, 2, 80, 0}, {2, 1, 3, 90, 0}, {3, 1, 2, 80, 0}, {4, 1, 4, 115, 0},
	                           {5, 1, 3, 80, 0}, {6, 1, 2, 90, 0}, {7, 1, 0, 80, 0}, {8, 1, 1, 115, 0}, {9, 1, 2, 80, 0},
	                           {10, 1, 3, 90, 0}, {11, 1, 4, 80, 0}, {12, 2, 5, 120, 1}, {14, 1, 4, 90, 0}, {15, 1, 3, 80, 0},
	                           {16, 1, 2, 115, 0}, {18, 1, 3, 90, 0}, {19, 1, 2, 80, 0}, {20, 1, 0, 115, 0}, {22, 1, -1, 90, 0},
	                           {23, 1, 0, 80, 0}, {24, 2, 2, 115, 1}, {26, 2, 1, 95, 0}, {28, 4, 0, 110, 0}}},
	{"RIFF 1", 2, 1, 16, 8, {{0, 1, 0, 120, 0}, {1, 1, 0, 80, 0}, {3, 2, 2, 100, 0}, {6, 1, 0, 90, 0}, {7, 1, 4, 110, 0},
	                          {10, 2, 3, 100, 0}, {12, 1, 2, 95, 0}, {14, 2, 0, 100, 0}}},
	{"RIFF 2", 2, 1, 32, 14, {{0, 2, 0, 120, 0}, {3, 1, 0, 90, 0}, {4, 2, -1, 100, 0}, {6, 2, 0, 100, 0}, {9, 1, 2, 90, 0},
	                           {10, 2, 4, 110, 0}, {12, 4, 3, 100, 0}, {16, 2, 0, 120, 0}, {19, 1, 0, 90, 0}, {20, 2, -1, 100, 0},
	                           {22, 2, 0, 100, 0}, {25, 1, 2, 90, 0}, {26, 2, -3, 110, 0}, {28, 4, -2, 100, 0}}},
	{"ARP UP", 3, 1, 16, 16, {{0, 1, 0, 115, 0}, {1, 1, 2, 85, 0}, {2, 1, 4, 95, 0}, {3, 1, 7, 85, 0}, {4, 1, 9, 110, 0},
	                           {5, 1, 7, 85, 0}, {6, 1, 4, 95, 0}, {7, 1, 2, 85, 0}, {8, 1, -2, 115, 0}, {9, 1, 0, 85, 0},
	                           {10, 1, 2, 95, 0}, {11, 1, 4, 85, 0}, {12, 1, 7, 110, 0}, {13, 1, 4, 85, 0}, {14, 1, 2, 95, 0},
	                           {15, 1, 0, 85, 0}}},
	{"ARP WIDE", 3, 1, 32, 16, {{0, 2, 0, 115, 0}, {2, 2, 4, 90, 0}, {4, 2, 7, 100, 0}, {6, 2, 9, 90, 0}, {8, 2, 11, 110, 0},
	                             {10, 2, 9, 90, 0}, {12, 2, 7, 100, 0}, {14, 2, 4, 90, 0}, {16, 2, -2, 115, 0}, {18, 2, 2, 90, 0},
	                             {20, 2, 5, 100, 0}, {22, 2, 7, 90, 0}, {24, 2, 9, 110, 0}, {26, 2, 7, 90, 0}, {28, 2, 5, 100, 0},
	                             {30, 2, 2, 90, 0}}},
	{"SLOWRISE", 4, 3, 32, 6, {{0, 6, 4, 90, 0}, {6, 2, 5, 75, 1}, {8, 8, 7, 100, 0}, {16, 6, 6, 90, 0}, {22, 2, 4, 75, 1},
	                            {24, 8, 2, 95, 0}}},
	{"MIST", 4, 3, 32, 5, {{0, 8, 0, 85, 0}, {8, 4, 2, 80, 1}, {12, 4, 1, 75, 0}, {16, 12, -1, 85, 0}, {28, 4, 0, 70, 0}}},
	{"DRIFT", 4, 4, 16, 5, {{0, 4, 0, 85, 0}, {4, 3, 4, 85, 1}, {7, 1, 3, 70, 0}, {8, 6, 2, 90, 0}, {14, 2, 1, 70, 0}}},
	{"CALL 1", 5, 1, 32, 10, {{0, 2, 4, 105, 0}, {2, 2, 5, 90, 0}, {4, 2, 4, 95, 0}, {6, 4, 2, 100, 0}, {12, 2, 1, 80, 0},
	                           {16, 2, 2, 105, 0}, {18, 2, 3, 90, 0}, {20, 2, 2, 95, 0}, {22, 2, 1, 90, 0}, {24, 8, 0, 100, 0}}},
	{"CALL 2", 5, 1, 32, 10, {{0, 1, 7, 110, 0}, {2, 1, 6, 90, 0}, {3, 3, 4, 100, 0}, {8, 1, 5, 90, 0}, {9, 3, 4, 95, 0},
	                           {16, 1, 4, 110, 0}, {18, 1, 3, 90, 0}, {19, 3, 2, 100, 0}, {24, 2, 1, 90, 0}, {26, 6, 0, 100, 0}}},
	{"HOOK 1", 6, 1, 16, 7, {{0, 3, 4, 115, 0}, {3, 1, 4, 85, 0}, {4, 2, 5, 100, 0}, {6, 2, 4, 90, 0}, {8, 3, 2, 110, 0},
	                          {11, 1, 2, 85, 0}, {12, 4, 0, 100, 0}}},
	{"HOOK 2", 6, 1, 32, 12, {{0, 3, 0, 115, 0}, {3, 1, 2, 85, 0}, {4, 2, 4, 100, 0}, {6, 2, 5, 90, 0}, {8, 3, 4, 110, 0},
	                           {11, 5, 2, 90, 0}, {16, 3, 0, 115, 0}, {19, 1, 2, 85, 0}, {20, 2, 4, 100, 0}, {22, 2, 7, 95, 1},
	                           {24, 3, 6, 110, 0}, {27, 5, 4, 90, 0}}},
	{"TRANCE", 1, 1, 32, 16, {{0, 2, 0, 120, 1}, {2, 2, 2, 100, 0}, {4, 2, 4, 110, 1}, {6, 2, 5, 100, 0}, {8, 2, 4, 120, 1},
	                           {10, 2, 2, 100, 0}, {12, 2, 4, 110, 0}, {14, 2, 7, 105, 1}, {16, 2, 6, 120, 0}, {18, 2, 4, 100, 0},
	                           {20, 2, 5, 110, 1}, {22, 2, 4, 100, 0}, {24, 2, 2, 120, 0}, {26, 2, 1, 100, 1}, {28, 4, 0, 110, 0},
	                           {30, 2, -1, 90, 0}}},
	{"LULLABY", 0, 3, 32, 11, {{0, 3, 4, 90, 0}, {3, 1, 5, 75, 0}, {4, 4, 4, 85, 0}, {8, 4, 2, 85, 0}, {12, 4, 0, 80, 0},
	                            {16, 3, 2, 90, 0}, {19, 1, 3, 75, 0}, {20, 4, 2, 85, 0}, {24, 2, 1, 80, 0}, {26, 2, -1, 75, 0},
	                            {28, 4, 0, 85, 0}}},
	{"BIRDSONG", 6, 0, 32, 14, {{0, 1, 7, 110, 0}, {1, 1, 8, 80, 0}, {2, 1, 7, 90, 0}, {3, 1, 8, 80, 0}, {4, 4, 9, 105, 0},
	                             {10, 1, 7, 85, 0}, {11, 1, 6, 80, 0}, {12, 4, 4, 100, 0}, {18, 1, 9, 90, 0}, {19, 1, 8, 80, 0},
	                             {20, 1, 9, 95, 0}, {21, 1, 11, 90, 0}, {22, 4, 9, 105, 0}, {28, 4, 7, 90, 0}}},
	{"CHANT", 0, 1, 32, 12, {{0, 4, 0, 100, 0}, {4, 2, 0, 85, 0}, {6, 2, 1, 85, 0}, {8, 4, 2, 100, 0}, {12, 4, 1, 85, 0},
	                          {16, 2, 0, 95, 0}, {18, 2, 1, 85, 0}, {20, 2, 2, 90, 0}, {22, 2, 3, 85, 0}, {24, 4, 2, 100, 0},
	                          {28, 2, 1, 85, 0}, {30, 2, 0, 90, 0}}},
	// (lot 0812B, C6) a phrase for each style that had none (DOWNTMPO .. FOREST):
	// after the twenty of before (the factory index is in the patches).
	{"SLOWBURN", 7, 3, 32, 11, {{0, 3, 4, 95, 0}, {3, 1, 3, 75, 0}, {4, 4, 2, 90, 0}, {8, 2, 0, 85, 0}, {10, 2, 2, 80, 0}, {12, 4, 4, 95, 1}, {16, 3, 5, 95, 0}, {19, 1, 4, 75, 0}, {20, 4, 2, 85, 0}, {24, 2, 1, 80, 0}, {26, 6, 0, 90, 0}}},
	{"GOA RIFF", 8, 1, 16, 16, {{0, 1, 0, 120, 0}, {1, 1, 7, 85, 0}, {2, 1, 4, 85, 0}, {3, 1, 7, 85, 0}, {4, 1, 1, 120, 0}, {5, 1, 7, 85, 0}, {6, 1, 4, 85, 0}, {7, 1, 7, 85, 0}, {8, 1, 0, 120, 0}, {9, 1, 7, 85, 0}, {10, 1, 5, 85, 0}, {11, 1, 7, 85, 0}, {12, 1, 4, 120, 0}, {13, 1, 3, 85, 0}, {14, 1, 1, 85, 0}, {15, 1, 0, 85, 1}}},
	{"ACID 303", 9, 1, 16, 12, {{0, 1, 0, 124, 0}, {2, 1, 0, 90, 0}, {3, 1, 7, 110, 1}, {4, 1, 0, 95, 0}, {6, 2, 3, 120, 1}, {8, 1, 0, 124, 0}, {9, 1, 7, 90, 0}, {10, 1, 0, 85, 0}, {11, 1, 4, 110, 1}, {12, 1, 3, 95, 0}, {14, 1, -3, 115, 1}, {15, 1, 0, 90, 0}}},
	{"TEKNO", 10, 1, 16, 10, {{0, 1, 0, 96, 0}, {2, 1, 0, 118, 0}, {3, 1, 0, 90, 0}, {5, 1, 0, 118, 0}, {6, 1, 1, 96, 0}, {8, 1, 0, 96, 0}, {10, 1, 0, 118, 0}, {11, 1, 0, 90, 0}, {13, 1, 0, 118, 0}, {14, 1, -1, 100, 0}}},
	{"HARDLOOP", 11, 1, 16, 8, {{0, 1, 0, 124, 0}, {3, 1, 0, 110, 0}, {4, 1, 4, 104, 0}, {6, 1, 0, 124, 0}, {9, 1, 3, 110, 0}, {10, 1, 0, 104, 0}, {12, 1, 4, 124, 0}, {14, 1, 3, 110, 0}}},
	{"FULL-ON", 12, 1, 32, 32, {{0, 1, 0, 118, 0}, {1, 1, 4, 86, 0}, {2, 1, 0, 86, 0}, {3, 1, 5, 86, 0}, {4, 1, 0, 118, 0}, {5, 1, 4, 86, 0}, {6, 1, 0, 86, 0}, {7, 1, 7, 86, 0}, {8, 1, 0, 118, 0}, {9, 1, 4, 86, 0}, {10, 1, 0, 86, 0}, {11, 1, 5, 86, 0}, {12, 1, 0, 118, 0}, {13, 1, 3, 86, 0}, {14, 1, 0, 86, 0}, {15, 1, 2, 86, 0}, {16, 1, 0, 118, 0}, {17, 1, 4, 86, 0}, {18, 1, 0, 86, 0}, {19, 1, 5, 86, 0}, {20, 1, 0, 118, 0}, {21, 1, 4, 86, 0}, {22, 1, 0, 86, 0}, {23, 1, 7, 86, 0}, {24, 1, 0, 118, 0}, {25, 1, 7, 86, 0}, {26, 1, 8, 86, 0}, {27, 1, 9, 86, 0}, {28, 1, 10, 118, 0}, {29, 1, 9, 86, 0}, {30, 1, 8, 86, 0}, {31, 1, 7, 86, 0}}},
	{"DARKROLL", 13, 1, 16, 16, {{0, 1, 0, 114, 0}, {1, 1, 1, 88, 0}, {2, 1, 0, 88, 0}, {3, 1, 0, 88, 0}, {4, 1, 0, 114, 0}, {5, 1, 1, 88, 0}, {6, 1, 0, 88, 0}, {7, 1, -1, 88, 0}, {8, 1, 0, 114, 0}, {9, 1, 1, 88, 0}, {10, 1, 0, 88, 0}, {11, 1, 0, 88, 0}, {12, 1, 0, 114, 0}, {13, 1, 1, 88, 0}, {14, 1, 2, 88, 0}, {15, 1, 1, 88, 0}}},
	{"HITEK", 14, 0, 32, 32, {{0, 1, 0, 116, 0}, {1, 1, 4, 88, 0}, {2, 1, 7, 88, 0}, {3, 1, 4, 88, 0}, {4, 1, 1, 88, 0}, {5, 1, 4, 88, 0}, {6, 1, 7, 88, 0}, {7, 1, 4, 88, 0}, {8, 1, 0, 116, 0}, {9, 1, 4, 88, 0}, {10, 1, 7, 88, 0}, {11, 1, 4, 88, 0}, {12, 1, 1, 88, 0}, {13, 1, 4, 88, 0}, {14, 1, 7, 88, 0}, {15, 1, 4, 88, 0}, {16, 1, 0, 116, 0}, {17, 1, 5, 88, 0}, {18, 1, 8, 88, 0}, {19, 1, 5, 88, 0}, {20, 1, 1, 88, 0}, {21, 1, 5, 88, 0}, {22, 1, 8, 88, 0}, {23, 1, 5, 88, 0}, {24, 1, 7, 116, 0}, {25, 1, 4, 88, 0}, {26, 1, 1, 88, 0}, {27, 1, 0, 88, 0}, {28, 1, 7, 88, 0}, {29, 1, 4, 88, 0}, {30, 1, 1, 88, 0}, {31, 1, 0, 88, 0}}},
	{"FLOAT", 15, 3, 32, 7, {{0, 4, 0, 90, 0}, {4, 4, 2, 85, 1}, {8, 6, 4, 95, 0}, {14, 2, 5, 80, 1}, {16, 8, 7, 95, 0}, {24, 4, 5, 85, 1}, {28, 4, 4, 90, 0}}},
	{"TRIBE", 16, 1, 16, 11, {{0, 1, 0, 98, 0}, {2, 1, 0, 124, 0}, {3, 1, 3, 100, 1}, {4, 1, 4, 98, 0}, {6, 1, 7, 124, 0}, {7, 1, 0, 96, 0}, {8, 1, 0, 98, 0}, {10, 1, 0, 124, 0}, {11, 1, 1, 100, 1}, {12, 1, 0, 98, 0}, {14, 2, 4, 124, 1}}},
	{"HARDTEK", 17, 1, 16, 8, {{0, 1, 0, 120, 0}, {2, 1, 0, 110, 0}, {3, 1, 4, 110, 0}, {6, 1, 0, 120, 0}, {8, 1, 0, 120, 0}, {10, 1, 3, 110, 0}, {11, 1, 0, 110, 0}, {14, 1, -1, 120, 0}}},
	{"HOOVER", 18, 1, 32, 9, {{0, 2, 0, 127, 0}, {4, 2, 0, 112, 0}, {6, 2, 1, 120, 0}, {12, 2, 4, 127, 0}, {16, 2, 0, 127, 0}, {20, 2, 0, 112, 0}, {22, 2, 6, 120, 0}, {26, 2, 4, 127, 0}, {30, 2, 3, 112, 0}}},
	{"SOUSBOIS", 19, 1, 32, 16, {{0, 1, 0, 112, 0}, {1, 1, 1, 84, 0}, {2, 2, 0, 100, 0}, {6, 1, 2, 90, 0}, {7, 1, 3, 84, 0}, {8, 3, 4, 112, 0}, {11, 1, 3, 84, 0}, {14, 1, 1, 90, 0}, {16, 1, 0, 112, 0}, {18, 1, 4, 90, 0}, {19, 1, 5, 84, 1}, {20, 2, 4, 100, 0}, {24, 1, 1, 112, 0}, {25, 1, 2, 84, 0}, {26, 2, 1, 90, 0}, {28, 4, 0, 100, 0}}},
	// (lot 0812D mental) MENTAL and ACIDCORE (their Browse pages 21 and 22), after the thirty-five of before.
	// MENTAL: a 303 phrase of two bars, the question then its answer a step lower, slides and the octave.
	{"MENTAL", 20, 1, 32, 20, {{0, 1, 0, 124, 0}, {2, 1, 2, 90, 0}, {3, 1, 7, 110, 1}, {4, 1, 4, 96, 0}, {6, 1, 3, 118, 1}, {7, 1, 2, 88, 0}, {9, 1, 0, 110, 0}, {10, 2, 4, 120, 1}, {12, 1, 5, 96, 0}, {14, 1, 7, 118, 1}, {16, 1, -1, 124, 0}, {18, 1, 1, 90, 0}, {19, 1, 6, 110, 1}, {20, 1, 3, 96, 0}, {22, 1, 2, 118, 1}, {23, 1, 1, 88, 0}, {25, 1, -1, 110, 0}, {26, 2, 2, 120, 1}, {28, 1, 1, 96, 0}, {30, 2, 0, 118, 0}}},
	// ACIDCORE: the 303 hammered: every sixteenth, the root and its octave, slides, accents on the beat.
	{"ACIDCORE", 21, 1, 16, 16, {{0, 1, 0, 127, 0}, {1, 1, 7, 92, 1}, {2, 1, 0, 100, 0}, {3, 1, 0, 92, 0}, {4, 1, 0, 127, 0}, {5, 1, 3, 92, 1}, {6, 1, 0, 100, 0}, {7, 1, 7, 92, 0}, {8, 1, 0, 127, 0}, {9, 1, 7, 92, 1}, {10, 1, 0, 100, 0}, {11, 1, 1, 92, 0}, {12, 1, 0, 127, 0}, {13, 1, 4, 92, 1}, {14, 1, 3, 110, 0}, {15, 1, 7, 92, 1}}},
	// (lot 1212 styles) FREE (its Browse page 23): no frame, the notes anywhere, a slide or two.
	{"FREE", 22, 1, 16, 9, {{0, 2, 0, 110, 0}, {3, 1, 5, 90, 0}, {5, 3, 2, 100, 1}, {8, 1, -2, 85, 0}, {9, 2, 6, 105, 0}, {12, 1, 3, 80, 0}, {13, 1, 9, 95, 1}, {14, 1, 4, 90, 0}, {15, 1, 1, 85, 0}}},
	// (corr melodie, M5) FUNK, JAZZ, CLASSIC (Browse pages 24-26), after the thirty-nine of before.
	// FUNK: a sixteenth riff, the root ghosted, the minor third and the fourth pushed off the beat.
	{"FUNKRIFF", 23, 1, 16, 10, {{0, 1, 0, 124, 0}, {2, 1, 0, 70, 0}, {3, 1, 2, 110, 0}, {5, 1, 3, 104, 0}, {6, 1, 0, 80, 0}, {8, 1, 4, 118, 0}, {10, 1, 3, 96, 1}, {11, 1, 2, 90, 0}, {13, 1, 0, 110, 0}, {14, 2, -1, 100, 0}}},
	// JAZZ: a bebop line in eighths over ii-V-I, chord tones on the beats, a passing step between.
	{"BEBOP", 24, 3, 32, 15, {{0, 2, 1, 110, 0}, {2, 2, 2, 85, 0}, {4, 2, 3, 100, 0}, {6, 2, 5, 85, 0}, {8, 2, 4, 110, 0}, {10, 2, 3, 85, 0}, {12, 2, 2, 100, 0}, {14, 2, 1, 85, 0}, {16, 2, 0, 110, 0}, {18, 2, 2, 85, 0}, {20, 2, 4, 100, 0}, {22, 2, 6, 90, 0}, {24, 4, 5, 110, 1}, {28, 2, 4, 90, 0}, {30, 2, 2, 85, 0}}},
	// CLASSIC: a cantabile of two bars, a rise to the sixth, the fall back by step to the root.
	{"CANTABIL", 25, 3, 32, 9, {{0, 4, 0, 95, 0}, {4, 2, 2, 85, 0}, {6, 2, 4, 90, 0}, {8, 6, 5, 105, 0}, {14, 2, 4, 85, 0}, {16, 4, 3, 95, 0}, {20, 4, 2, 90, 0}, {24, 2, 1, 85, 0}, {26, 6, 0, 95, 0}}},
};
constexpr int kFactoryCount = sizeof(kFactory) / sizeof(kFactory[0]);

/// A factory phrase as a phrase.
inline Phrase factoryPhrase(int i) {
	Phrase p;
	if (i < 0 || i >= kFactoryCount)
		return p;
	const Factory& f = kFactory[i];
	p.length = f.length;
	p.div = f.div;
	p.count = 0;
	for (int k = 0; k < f.count && k < 32; k++) {
		Note nn;
		nn.start = f.n[k].start;
		nn.len = f.n[k].len;
		nn.degree = f.n[k].degree;
		nn.vel = f.n[k].vel;
		nn.slide = f.n[k].slide;
		p.n[p.count++] = nn;
	}
	p.fit();
	return p;
}

/// The factory phrases the eight scenes start with (a new CHANT is never
/// silent: Session has something from the first minute).
constexpr int kDefaultScenes[8] = {0, 2, 4, 5, 7, 9, 12, 14};  // (patterns32) A1-A8  // SUNRISE PSYLEAD1 FOREST RIFF 1 ARP UP SLOWRISE CALL 1 HOOK 1

// --- a phrase as text (the patch, the bank, the clipboard) --------------------------------
// "<length>,<div>,<offset>:" then the notes, 22 hexadecimal digits each: start,
// len, degree, chroma, vel, prob, micro, slide, ornament, condition, ratchet.
// (lot 0812F) The slide's byte: bit 0 the pitch slides, bit 1 the locks slide.
// The 18 digits of the first format (no condition, no ratchet) are read too.

constexpr int kNoteBytes = 11, kNoteBytesV1 = 9;

inline void phraseText(const Phrase& ph, std::string& out) {
	char buf[40];
	std::snprintf(buf, sizeof(buf), "%d,%d,%d:", ph.length, ph.div, ph.offset);
	out += buf;
	static const char kHex[] = "0123456789abcdef";
	for (int i = 0; i < ph.count; i++) {
		const Note& n = ph.n[i];
		uint8_t b[kNoteBytes] = {n.start, n.len, static_cast<uint8_t>(n.degree), static_cast<uint8_t>(n.chroma), n.vel, n.prob,
		                         static_cast<uint8_t>(n.micro), static_cast<uint8_t>(n.slide | n.glide << 1), n.orn, n.cond, n.ratch};  // (lot 0812F) glide: bit 1
		for (uint8_t x : b) {
			out.push_back(kHex[x >> 4]);
			out.push_back(kHex[x & 15]);
		}
	}
}
/// Reads what phraseText() wrote (`bytes`: 11, or 9 for the first format).
/// Returns where it stopped, nullptr when it is no phrase.
inline const char* readPhrase(const char* text, Phrase& ph, int bytes = kNoteBytes) {
	int len = 0, div = 0, off = 0, used = 0;
	ph = Phrase();
	if (!text || std::sscanf(text, "%d,%d,%d:%n", &len, &div, &off, &used) != 3 || used == 0)
		return nullptr;
	ph.length = static_cast<uint8_t>(len < 1 ? 1 : (len > kMaxSteps ? kMaxSteps : len));
	ph.div = static_cast<uint8_t>(div < 0 || div >= kDivisions ? kDefaultDiv : div);
	ph.offset = static_cast<int16_t>(off < 0 ? 0 : (off > 30000 ? 0 : off));
	auto digit = [](char ch) { return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1; };
	const char* d = text + used;
	while (ph.count < kMaxNotes) {
		uint8_t b[kNoteBytes] = {};
		bool ok = true;
		for (int k = 0; k < bytes && ok; k++) {
			int hi = digit(d[2 * k]), lo = hi >= 0 ? digit(d[2 * k + 1]) : -1;
			ok = hi >= 0 && lo >= 0;
			b[k] = static_cast<uint8_t>(ok ? hi * 16 + lo : 0);
		}
		if (!ok)
			break;
		d += 2 * bytes;
		Note n;
		n.start = b[0];
		n.len = b[1] ? b[1] : 1;
		n.degree = static_cast<int8_t>(b[2]);
		n.chroma = static_cast<int8_t>(b[3]);
		n.vel = b[4] ? (b[4] > 127 ? 127 : b[4]) : 1;
		n.prob = b[5] > 100 ? 100 : b[5];
		n.micro = static_cast<int8_t>(b[6]);
		n.slide = b[7] & 1;  // (lot 0812F, glisse) bit 1 = the locks slide; a phrase of before wrote 0 / 1
		n.glide = (b[7] >> 1) & 1;
		n.orn = b[8] < OrnCount ? b[8] : 0;
		if (bytes >= kNoteBytes) {
			n.cond = b[9] < C_COUNT ? b[9] : 0;
			n.ratch = b[10] < 1 ? 1 : (b[10] > kMaxRatchet ? kMaxRatchet : b[10]);
		}
		ph.n[ph.count++] = n;
	}
	ph.fit();
	return d;
}

// --- a phrase as a MIDI file (the panel's menu) ---------------------------------------------
/// A standard MIDI file (format 0, 96 ticks a quarter note) of one pass of
/// `ph` in key `k`, `octave` octaves up, `transpose` degrees: the notes as they
/// are written (probability, conditions and the energy left out). Not for the
/// audio thread (it grows `out`).
inline void phraseMidi(const Phrase& ph, const Key& k, int octave, int transpose, float bpm, std::string& out) {
	struct Ev {
		uint32_t at;
		uint8_t status, key, vel;
	};
	Ev ev[2 * kMaxNotes];
	int n = 0;
	int tpq = 96, perTick = tpq / 24;  // a tick of Core = 4 MIDI ticks
	for (int i = 0; i < ph.count && n + 2 <= 2 * kMaxNotes; i++) {
		const Note& note = ph.n[i];
		int pitch = 60 + k.pitch(note.degree + transpose, note.chroma) + 12 * octave;
		pitch = pitch < 0 ? 0 : (pitch > 127 ? 127 : pitch);
		int on = note.start * ph.stepTicks() + note.micro;
		on = on < 0 ? 0 : on;
		int off = (note.start + note.len) * ph.stepTicks() - (note.slide ? 0 : 1);
		off = off <= on ? on + 1 : off;
		ev[n++] = {static_cast<uint32_t>(on * perTick), 0x90, static_cast<uint8_t>(pitch), note.vel};
		ev[n++] = {static_cast<uint32_t>(off * perTick), 0x80, static_cast<uint8_t>(pitch), 0};
	}
	// Sorted by time, the note offs first at the same time.
	for (int i = 1; i < n; i++) {
		Ev v = ev[i];
		int j = i - 1;
		while (j >= 0 && (ev[j].at > v.at || (ev[j].at == v.at && ev[j].status == 0x90 && v.status == 0x80))) {
			ev[j + 1] = ev[j];
			j--;
		}
		ev[j + 1] = v;
	}
	std::string track;
	auto vlq = [&](uint32_t v) {
		uint8_t b[5];
		int c = 0;
		b[c++] = v & 0x7F;
		while ((v >>= 7) > 0)
			b[c++] = static_cast<uint8_t>(0x80 | (v & 0x7F));
		while (c > 0)
			track.push_back(static_cast<char>(b[--c]));
	};
	uint32_t usq = static_cast<uint32_t>(60000000.f / (bpm > 1.f ? bpm : 120.f));
	vlq(0);
	track += std::string("\xFF\x51\x03", 3);
	track.push_back(static_cast<char>((usq >> 16) & 0xFF));
	track.push_back(static_cast<char>((usq >> 8) & 0xFF));
	track.push_back(static_cast<char>(usq & 0xFF));
	uint32_t at = 0;
	for (int i = 0; i < n; i++) {
		vlq(ev[i].at - at);
		at = ev[i].at;
		track.push_back(static_cast<char>(ev[i].status));
		track.push_back(static_cast<char>(ev[i].key));
		track.push_back(static_cast<char>(ev[i].vel));
	}
	uint32_t end = static_cast<uint32_t>(ph.loopTicks() * perTick);
	vlq(end > at ? end - at : 0);
	track += std::string("\xFF\x2F\x00", 3);
	auto be32 = [&](uint32_t v) {
		for (int s = 24; s >= 0; s -= 8)
			out.push_back(static_cast<char>((v >> s) & 0xFF));
	};
	out = std::string("MThd", 4);
	be32(6);
	out += std::string("\x00\x00\x00\x01", 4);
	out.push_back(static_cast<char>(tpq >> 8));
	out.push_back(static_cast<char>(tpq & 0xFF));
	out += std::string("MTrk", 4);
	be32(static_cast<uint32_t>(track.size()));
	out += track;
}

}  // namespace chant
