#pragma once
// Push Chant: the melody writer of GEN (dekel melodie, 2026-11-17). Pure C++17,
// fixed arrays, nothing allocated, deterministic for a seed: the same key, the
// same chords, the same style, seed, Variation and Density give the same
// phrase (tests/test_dekel_melodie.cpp measures what it writes).
//
// GEN drew two bars from the cells and intervals of its style before
// (continuePhrase with nothing to learn from): the right notes on the half
// bars, but no idea that came back, no shape, no breath. It writes like a
// player now:
//   - THE CHORDS UNDER THE PHRASE, beat by beat (ChordPlan): the chords heard
//     over the last bars repeat (HarmonyMemory: CANOPEE's, a Chords', their
//     period found, 1 to 8 bars), else the chord that sounds now, else a
//     progression of the style in the key (the melody alone implies it);
//   - A MOTIF of one or two beats: its rhythm from the style (the grid weighed
//     by the beat, syncopation), its notes chord tones on the beats, passing
//     notes and neighbours between, an appoggiatura on a beat that resolves a
//     step down, a leap followed by a step back the other way;
//   - A FORM of four sections (AABA, ABAC, AAB A'...): an A again is the motif
//     moved onto the chord of its section (the nearest move, a sequence, its
//     contour inverted, its tail answered), B is new material that rides the
//     peak of the CONTOUR (an arch, a descent, a wave); the second section
//     ends open (a half cadence, the question), the last one closes (the
//     answer: by step onto the tonic or the root, held long, silence after);
//   - the AMBITUS of the style, breaths at the ends of the sections, the
//     velocities of the beat, the style's swing (late off-beat steps), slides
//     and ornaments.
// Every note is in Core's mood (chroma 0). The STYLES are the eight of
// + STYLE (kStyle in ChantPhrase.hpp, its pads of row 8), each with a voice
// below: SONG, PSY LEAD (rolling sixteenths round a pedal), TECHNO (a short
// hypnotic motif, three pitches), ARPEGGIO (the chord broken), AMBIENT (very
// long notes, suspensions), DEEP (house: syncopated chord tones, call and
// answer, sevenths), LO-FI (hip-hop: lazy swing, scoops), DOWNTEMP (slow,
// spaced, long notes, appoggiaturas, a little swing).
//
// MUTATE (New, kind ALL) keeps the form: the motif of the first section is
// varied (VARY) and every section that repeats its rhythm takes the same
// change, the rest of the phrase stays (mutateMotif). The counter-melody's
// ANSWER (Ctr Mode, 2026-11-17) plays in the silences of the melody: what was
// heard just before the silence, a third below (answerNote).
#include "ChantPhrase.hpp"
#include "../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace chant {

// --- the chords under a phrase ------------------------------------------------------------

constexpr int kPlanBeats = 64;
/// The chord of each beat of a phrase: its notes (pitch classes) and its root.
struct ChordPlan {
	int beats = 0;
	uint16_t mask[kPlanBeats] = {};
	int8_t root[kPlanBeats] = {};
	uint8_t from = 0;  // where it comes from (PlanFrom)
	uint16_t at(int beat) const { return beats > 0 ? mask[((beat % beats) + beats) % beats] : 0; }
	int rootAt(int beat) const { return beats > 0 ? root[((beat % beats) + beats) % beats] : 0; }
};
enum PlanFrom : uint8_t { PLAN_IMPLIED, PLAN_NOW, PLAN_HEARD };
constexpr const char* kPlanFromNames[3] = {"IMPLIED", "CHORD", "HEARD"};

/// The chords heard, a beat at a time (Core's beats), over the last sixteen
/// bars; their period (1, 2, 4 or 8 bars) predicts the chords to come.
struct HarmonyMemory {
	static constexpr int kBeats = 64;
	uint16_t mask[kBeats] = {};
	int8_t root[kBeats] = {};
	int64_t beat[kBeats];
	int64_t last = -1;
	HarmonyMemory() { clear(); }
	void clear() {
		for (int i = 0; i < kBeats; i++) {
			beat[i] = -1;
			mask[i] = 0;
			root[i] = 0;
		}
		last = -1;
	}
	static int idx(int64_t b) { return static_cast<int>(((b % kBeats) + kBeats) % kBeats); }
	/// Beat `b` of Core: the chord that sounds (none: an empty mask).
	void hear(int64_t b, const Harmony& h) {
		if (b < 0)
			return;
		if (last >= 0 && b < last)
			clear();  // the transport went back: what was heard is another song
		int i = idx(b);
		beat[i] = b;
		mask[i] = h.hasChord() ? static_cast<uint16_t>(h.f.mask & 0xFFF) : 0;
		root[i] = static_cast<int8_t>(h.hasChord() ? h.f.rootPc : 0);
		last = b;
	}
	bool has(int64_t b) const { return b >= 0 && beat[idx(b)] == b; }
	uint16_t maskOf(int64_t b) const { return has(b) ? mask[idx(b)] : 0; }
	/// How many beats were heard in a row up to the last one.
	int run() const {
		int r = 0;
		while (r < kBeats && last - r >= 0 && has(last - r))
			r++;
		return r;
	}
	/// (corr3) `P` bars of the rack's meter in beats of the memory (quarters); 0 = not a whole number.
	static int beatsOf(int P) {
		const int t = P * core::meter::ticksPerBar();
		return t % 24 == 0 ? t / 24 : 0;
	}
	/// The period of the chords heard, in bars (two cycles heard alike at
	/// 85 % of the beats); 0 = none (nothing heard, or no repetition yet).
	int period() const {
		if (last < 0)
			return 0;
		int r = run();
		for (int P : {1, 2, 4, 8}) {
			int n = beatsOf(P);
			if (n <= 0)
				continue;
			if (r < 2 * n)
				break;
			int same = 0, tot = 0;
			for (int j = 0; j < n; j++) {
				uint16_t a = maskOf(last - j), b = maskOf(last - j - n);
				if (a || b) {
					tot++;
					same += a == b;
				}
			}
			if (tot >= n / 2 && same * 100 >= tot * 85)
				return P;
		}
		return 0;
	}
	/// The plan of `beats` beats from beat `beat0` of Core: each beat the chord
	/// heard at the same place of the last cycle. False: no period.
	bool plan(int64_t beat0, int beats, ChordPlan& out) const {
		int P = period();
		if (P <= 0 || beats <= 0)
			return false;
		int n = beatsOf(P);
		out.beats = beats > kPlanBeats ? kPlanBeats : beats;
		bool any = false;
		for (int j = 0; j < out.beats; j++) {
			int64_t B = beat0 + j;
			int64_t back = ((last - B) % n + n) % n;
			int64_t b = last - back;
			out.mask[j] = maskOf(b);
			out.root[j] = has(b) ? root[idx(b)] : 0;
			any = any || out.mask[j];
		}
		if (!any)
			return false;
		// A beat without a chord (between two, a pad let go) takes the one before.
		for (int pass = 0; pass < 2; pass++)
			for (int j = 0; j < out.beats; j++)
				if (!out.mask[j]) {
					int p = (j - 1 + out.beats) % out.beats;
					out.mask[j] = out.mask[p];
					out.root[j] = out.root[p];
				}
		out.from = PLAN_HEARD;
		return true;
	}
};

// --- the voices of the styles --------------------------------------------------------------

enum Contour : uint8_t { CT_ARCH, CT_DESCENT, CT_WAVE, CT_RISE, CT_COUNT };
constexpr const char* kContourNames[CT_COUNT] = {"ARCH", "DESCENT", "WAVE", "RISE"};

/// How a style writes (index = the style of + STYLE).
struct Voice {
	uint8_t div;          // the grid (kDivNames)
	uint8_t bars;         // the phrase, four sections
	uint8_t motifBeats;   // the motif: 1 or 2 beats
	float fill;           // the share of the grid's steps that start a note (Density 50 %)
	float offbeat;        // the weight of the steps off the beat (0 = the beats only)
	float sync;           // a beat's note anticipated a step early
	float leap;           // how welcome leaps are (0..1)
	uint8_t ambitus;      // degrees from the lowest note to the highest
	int8_t centre;        // the middle of the line (degrees above the root)
	float appog;          // appoggiaturas on the beats
	float rest;           // a breath at the end of a section
	float legato;         // how much of the gap a note holds
	float swing;          // the off-beat steps late (0..1 of half a step)
	float lazy;           // every note a tick late (the hip-hop pocket), ticks
	float slide;          // tied notes that glide
	float roll;           // rolling sixteenths (psy): the grid filled
	float pedal;          // notes between the figures on a pedal (the root)
	uint8_t pitches;      // the most pitches the motif uses (0 = free)
	uint8_t contours;     // bit c = contour c allowed
	const char* forms;    // four letters each, ' ' between
	int8_t prog[3][4];    // progressions implied without chords (degrees, a section each)
	bool sevenths;        // implied chords with their seventh
	uint8_t velStrong, velWeak;
	float orn;            // ornaments on long notes
	uint8_t ornKind;      // which (Ornament)
	float vary;           // how far an A again moves (times Variation)
	// (lot2012 schant) what a sub-genre adds (subVoice); 0 = nothing, as before
	float chroma = 0.f;         // the chance an eligible note goes chromatic (always resolved, chromaNote)
	uint8_t chromaKind = 0;     // which (ChromaKind bits)
	uint8_t rollKind = 0;       // the figures of the roll (kRoll), for a style that rolls
	float octJump = 0.f;        // the roll: an off-beat note an octave up
	float beatRest = 0.f;       // the roll: a beat of the motif left silent (never the first)
	int8_t loop = -1;           // the riff that comes back: -1 the style's (loopStyle), 0 no, 1 yes
};
/// (lot2012 schant) The chromatic notes GEN writes: an approach a half step under or over the
/// note of the next beat (bebop), the blue notes (b3 into the 3rd, b5 into the 4th or the 5th),
/// a chromatic appoggiatura (the half step under the note it resolves to, classical).
enum ChromaKind : uint8_t { CK_BELOW = 1, CK_ABOVE = 2, CK_BLUE = 4, CK_APPOG = 8 };
constexpr int kVoiceArch = 1 << CT_ARCH, kVoiceDesc = 1 << CT_DESCENT, kVoiceWave = 1 << CT_WAVE, kVoiceRise = 1 << CT_RISE;
// clang-format off
constexpr Voice kVoice[kStyles] = {
	// SONG: cantabile, eighths and longer, an arch, AABA.
	{1, 4, 2, 0.28f, 0.35f, 0.15f, 0.35f, 9, 4, 0.12f, 0.45f, 0.92f, 0.10f, 0.f, 0.06f, 0.f, 0.f, 0, kVoiceArch | kVoiceDesc | kVoiceWave,
	 "AABA ABAC AABC", {{0, 4, 5, 3}, {0, 5, 3, 4}, {0, 3, 4, 0}}, false, 104, 84, 0.08f, OrnMordent, 0.8f},
	// PSY LEAD: rolling sixteenths round a pedal, a one-beat figure.
	{1, 4, 1, 0.92f, 1.0f, 0.f, 0.45f, 7, 3, 0.f, 0.10f, 0.70f, 0.f, 0.f, 0.10f, 1.f, 0.35f, 4, kVoiceWave | kVoiceRise | kVoiceArch,
	 "AABA AAAB ABAB", {{0, 0, 0, 6}, {0, 0, 5, 6}, {0, 0, 0, 0}}, false, 116, 84, 0.f, OrnNone, 0.6f},
	// TECHNO: a short hypnotic motif, three pitches, syncopated, repeated.
	{1, 4, 1, 0.45f, 0.95f, 0.40f, 0.30f, 5, 2, 0.f, 0.15f, 0.50f, 0.f, 0.f, 0.12f, 0.f, 0.30f, 3, kVoiceWave,
	 "AAAB AAAA AABA", {{0, 0, 0, 0}, {0, 0, 5, 5}, {0, 0, 0, 6}}, false, 112, 88, 0.f, OrnNone, 0.4f},
	// ARPEGGIO: the chord broken, up and down.
	{1, 4, 1, 0.80f, 0.90f, 0.f, 1.0f, 10, 4, 0.f, 0.10f, 0.70f, 0.f, 0.f, 0.f, 0.f, 0.f, 0, kVoiceArch | kVoiceWave,
	 "AAAA AABA ABAB", {{5, 3, 0, 4}, {0, 5, 3, 4}, {0, 3, 5, 4}}, false, 110, 86, 0.f, OrnNone, 0.5f},
	// AMBIENT: very long notes, suspensions that resolve, eight bars of eighths.
	{3, 8, 2, 0.13f, 0.30f, 0.f, 0.30f, 7, 4, 0.30f, 0.60f, 1.00f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0, kVoiceArch | kVoiceDesc,
	 "ABAC AABA ABCA", {{0, 3, 0, 3}, {0, 5, 3, 0}, {3, 0, 4, 0}}, true, 92, 80, 0.10f, OrnScoop, 0.7f},
	// DEEP: house, syncopated chord tones, call and answer, sevenths.
	{1, 4, 2, 0.30f, 0.85f, 0.50f, 0.35f, 7, 4, 0.10f, 0.40f, 0.60f, 0.20f, 0.f, 0.05f, 0.f, 0.f, 0, kVoiceWave | kVoiceDesc,
	 "ABAB AABA ABAC", {{1, 4, 0, 0}, {0, 3, 0, 3}, {0, 5, 1, 4}}, true, 108, 84, 0.f, OrnNone, 0.6f},
	// LO-FI: hip-hop, lazy swing, scoops, ii-V-I.
	{1, 4, 2, 0.30f, 0.70f, 0.45f, 0.35f, 7, 4, 0.15f, 0.45f, 0.80f, 0.75f, 1.f, 0.08f, 0.f, 0.f, 0, kVoiceDesc | kVoiceArch,
	 "AABA ABAC AAB?", {{1, 4, 0, 5}, {3, 2, 1, 0}, {0, 5, 1, 4}}, true, 100, 78, 0.20f, OrnScoop, 0.7f},
	// DOWNTEMP: slow, spaced, long notes, appoggiaturas, a little swing.
	{1, 4, 2, 0.20f, 0.45f, 0.30f, 0.30f, 8, 4, 0.28f, 0.55f, 0.80f, 0.35f, 0.f, 0.15f, 0.f, 0.f, 0, kVoiceArch | kVoiceDesc,
	 "AABA ABAC ABA?", {{0, 5, 3, 4}, {0, 3, 5, 4}, {0, 5, 2, 3}}, false, 100, 80, 0.15f, OrnGrace, 0.7f},
	// --- (v2 styles melo) the second eight ---
	// GOA: the goa riff: sixteenths that roll, wider than PSY LEAD, the bII of
	// phrygian under it, the motif climbing and coming back.
	{1, 4, 1, 0.92f, 1.0f, 0.f, 0.55f, 9, 3, 0.f, 0.10f, 0.65f, 0.f, 0.f, 0.15f, 1.f, 0.20f, 6, kVoiceRise | kVoiceWave | kVoiceArch,
	 "AABA ABAB AAAB", {{0, 1, 0, 1}, {0, 0, 6, 5}, {0, 5, 6, 0}}, false, 118, 86, 0.f, OrnNone, 0.6f},
	// ACID: the 303 line: sixteenths with rests, slides, the accent loud, the octave jump.
	{1, 4, 1, 0.62f, 0.95f, 0.30f, 0.45f, 8, 2, 0.f, 0.10f, 0.55f, 0.f, 0.f, 0.35f, 0.f, 0.40f, 4, kVoiceWave,
	 "AAAB AABA ABAB", {{0, 0, 0, 0}, {0, 0, 6, 0}, {0, 1, 0, 0}}, false, 124, 82, 0.f, OrnNone, 0.5f},
	// TEKNO: a motif of sixteenths round one note, two pitches, the accent off the beat.
	{1, 4, 1, 0.70f, 1.0f, 0.20f, 0.15f, 4, 2, 0.f, 0.08f, 0.40f, 0.f, 0.f, 0.05f, 0.f, 0.60f, 2, kVoiceWave,
	 "AAAA AAAB AABA", {{0, 0, 0, 0}, {0, 0, 0, 6}, {0, 0, 5, 5}}, false, 96, 118, 0.f, OrnNone, 0.3f},
	// HARD: hard techno / hardcore: a short staccato riff, three pitches, syncopated, loud.
	{1, 4, 1, 0.50f, 0.85f, 0.45f, 0.35f, 7, 2, 0.f, 0.12f, 0.35f, 0.f, 0.f, 0.05f, 0.f, 0.30f, 3, kVoiceWave | kVoiceDesc,
	 "AAAB AABA AAAA", {{0, 0, 6, 5}, {0, 1, 0, 1}, {0, 0, 0, 6}}, false, 124, 104, 0.f, OrnNone, 0.4f},
	// FULL-ON: the roll on a pedal that climbs at the turn of the phrase.
	{1, 4, 1, 0.92f, 1.0f, 0.f, 0.40f, 8, 3, 0.f, 0.10f, 0.70f, 0.f, 0.f, 0.10f, 1.f, 0.50f, 5, kVoiceRise | kVoiceWave,
	 "AAAB AABA ABAB", {{0, 0, 0, 6}, {0, 0, 5, 6}, {0, 1, 0, 0}}, false, 118, 86, 0.f, OrnNone, 0.5f},
	// DARKPSY: the roll down low, three pitches, a half step that grinds.
	{1, 4, 1, 0.90f, 1.0f, 0.f, 0.25f, 5, 0, 0.f, 0.10f, 0.60f, 0.f, 0.f, 0.20f, 1.f, 0.60f, 3, kVoiceWave | kVoiceDesc,
	 "AAAB AABA AAAA", {{0, 1, 0, 1}, {0, 0, 1, 0}, {0, 6, 1, 0}}, false, 114, 88, 0.f, OrnNone, 0.4f},
	// HI-TECH: the roll on the thirty-seconds (two bars), wide, quick.
	{0, 4, 1, 0.92f, 1.0f, 0.f, 0.45f, 7, 3, 0.f, 0.10f, 0.70f, 0.f, 0.f, 0.10f, 1.f, 0.35f, 4, kVoiceWave | kVoiceRise | kVoiceArch,
	 "AABA ABAB AAAB", {{0, 1, 0, 6}, {0, 0, 1, 0}, {0, 6, 1, 0}}, false, 116, 88, 0.f, OrnNone, 0.6f},
	// PSYCHILL: slow eighths, long notes that glide, eastern ornaments, sevenths.
	{3, 8, 2, 0.18f, 0.45f, 0.25f, 0.35f, 9, 4, 0.25f, 0.50f, 0.95f, 0.15f, 0.f, 0.25f, 0.f, 0.f, 0, kVoiceArch | kVoiceDesc | kVoiceWave,
	 "ABAC AABA ABA?", {{0, 5, 6, 0}, {0, 3, 6, 5}, {0, 6, 5, 6}}, true, 96, 80, 0.20f, OrnTrill, 0.7f},
	// --- (v4 balayage) the third page ---
	// TRIBE: the acid riff of the tribe: sixteenths with rests, the off-beat loud (weak > strong),
	// slides, the octave jump, four pitches round the root (the drive is the synth's: CHANT sends notes).
	{1, 4, 1, 0.75f, 1.0f, 0.35f, 0.45f, 8, 2, 0.f, 0.10f, 0.50f, 0.f, 0.f, 0.30f, 0.f, 0.45f, 4, kVoiceWave,
	 "AAAB AABA ABAB", {{0, 0, 0, 0}, {0, 0, 6, 0}, {0, 1, 0, 6}}, false, 98, 124, 0.f, OrnNone, 0.5f},
	// HARDTEK: a short riff, three pitches, syncopated, staccato, loud.
	{1, 4, 1, 0.55f, 0.90f, 0.40f, 0.25f, 5, 2, 0.f, 0.12f, 0.30f, 0.f, 0.f, 0.03f, 0.f, 0.40f, 3, kVoiceWave | kVoiceDesc,
	 "AAAB AAAA AABA", {{0, 0, 0, 6}, {0, 0, 5, 5}, {0, 1, 0, 0}}, false, 120, 110, 0.f, OrnNone, 0.35f},
	// HARDCORE: stabs: few short notes, the loudest, three pitches, the half step and the fifth.
	{1, 4, 2, 0.62f, 0.80f, 0.35f, 0.35f, 7, 2, 0.f, 0.15f, 0.25f, 0.f, 0.f, 0.f, 0.f, 0.25f, 3, kVoiceWave | kVoiceDesc,
	 "AAAB AABA AAAA", {{0, 0, 6, 5}, {0, 5, 6, 0}, {0, 1, 0, 6}}, false, 127, 112, 0.f, OrnNone, 0.4f},
	// FOREST: small organic figures of the forest psy: sixteenths here and there, five pitches,
	// appoggiaturas that resolve (the grace notes of its long notes), a figure that answers itself, the half step of phrygian.
	{1, 4, 1, 0.55f, 0.90f, 0.25f, 0.40f, 7, 3, 0.15f, 0.15f, 0.55f, 0.f, 0.f, 0.12f, 0.f, 0.30f, 5, kVoiceWave | kVoiceRise | kVoiceDesc,
	 "ABAC AABA ABAB", {{0, 1, 0, 6}, {0, 0, 1, 0}, {0, 6, 5, 0}}, false, 112, 84, 0.12f, OrnGrace, 0.7f},
	// --- (lot 0812D mental) the third page, pads 5 and 6 ---
	// MENTAL: the melodic acid of the mental: sixteenths with rests, a two-beat motif of five
	// pitches that walks, B answers A (ABAB: the question, the answer), slides, the octave jump.
	{1, 4, 2, 0.68f, 0.95f, 0.30f, 0.50f, 9, 3, 0.f, 0.10f, 0.55f, 0.f, 0.f, 0.40f, 0.f, 0.30f, 5, kVoiceWave | kVoiceRise | kVoiceArch,
	 "ABAB ABAC AABA", {{0, 0, 6, 0}, {0, 1, 0, 6}, {0, 5, 6, 0}}, false, 124, 84, 0.f, OrnNone, 0.6f},
	// ACIDCORE: the 303 hammered: nearly every sixteenth, four pitches round the root, the octave,
	// slides everywhere, the accent loud on the beat.
	{1, 4, 1, 0.85f, 1.0f, 0.20f, 0.50f, 8, 2, 0.f, 0.06f, 0.50f, 0.f, 0.f, 0.45f, 0.f, 0.45f, 4, kVoiceWave,
	 "AAAB AABA AAAA", {{0, 0, 0, 0}, {0, 0, 1, 0}, {0, 6, 0, 0}}, false, 127, 92, 0.f, OrnNone, 0.4f},	// --- (lot 1212 styles) FREE, at the end ---
	// FREE: no frame: sixteenths, every contour, any pitch, the forms that move,
	// progressions with no cadence; LIBERTE at least 50 % on top (core/Liberty.hpp).
	{1, 4, 2, 0.45f, 0.75f, 0.35f, 0.65f, 12, 4, 0.10f, 0.30f, 0.60f, 0.10f, 0.f, 0.15f, 0.f, 0.10f, 0, kVoiceArch | kVoiceDesc | kVoiceWave | kVoiceRise,
	 "ABCB ABAC ACBC", {{0, 3, 5, 2}, {0, 4, 1, 5}, {0, 6, 2, 4}}, true, 112, 86, 0.10f, OrnGrace, 1.0f},
	// --- (corr melodie, M5) at the end ---
	// FUNK: the riff: sixteenths off the beat, short and syncopated, four pitches round the
	// root on a pedal, a one-beat figure, the vamp of one chord, a little swing.
	{1, 4, 1, 0.55f, 0.95f, 0.50f, 0.35f, 7, 2, 0.f, 0.15f, 0.35f, 0.15f, 0.f, 0.05f, 0.f, 0.35f, 4, kVoiceWave | kVoiceDesc,
	 "AAAB AABA ABAB", {{0, 0, 0, 0}, {0, 0, 3, 3}, {0, 0, 6, 6}}, true, 120, 86, 0.08f, OrnGrace, 0.5f},
	// JAZZ: the bebop line: running eighths swung, steps and arpeggios of the sevenths, the
	// ii-V-I, a two-beat motif that moves, wide, grace notes into the chord tones.
	{3, 4, 2, 0.80f, 0.90f, 0.20f, 0.40f, 12, 4, 0.25f, 0.20f, 0.75f, 0.65f, 0.f, 0.05f, 0.f, 0.f, 0, kVoiceWave | kVoiceDesc | kVoiceArch,
	 "ABAC AABA ABAB", {{1, 4, 0, 0}, {1, 4, 0, 5}, {2, 5, 1, 4}}, true, 106, 84, 0.15f, OrnGrace, 0.8f},
	// CLASSIC: the cantabile: eighths and longer over eight bars, stepwise, an arch, appoggiaturas
	// that resolve, a breath at each section, the cadence I-IV-V-I, a trill on the long notes.
	{3, 8, 2, 0.30f, 0.35f, 0.05f, 0.30f, 10, 4, 0.30f, 0.50f, 0.95f, 0.f, 0.f, 0.05f, 0.f, 0.f, 0, kVoiceArch | kVoiceDesc | kVoiceRise,
	 "AABA ABAC AABC", {{0, 3, 4, 0}, {0, 5, 3, 4}, {0, 4, 5, 0}}, false, 100, 80, 0.12f, OrnTrill, 0.7f},
	// --- (lot2012 schant) at the end ---
	// SWING: the electro swing riff: short syncopated phrases of the 30s horns in swung eighths,
	// notes repeated (the pedal), call and answer, a riff that comes back, blue notes and approaches.
	{3, 4, 1, 0.60f, 0.95f, 0.45f, 0.35f, 8, 4, 0.10f, 0.45f, 0.55f, 0.70f, 0.f, 0.10f, 0.f, 0.25f, 4, kVoiceWave | kVoiceDesc | kVoiceArch,
	 "AAAB AABA ABAB", {{0, 0, 3, 4}, {0, 5, 1, 4}, {0, 3, 0, 4}}, true, 116, 88, 0.10f, OrnGrace, 0.5f, 0.35f, CK_BELOW | CK_BLUE},
	// --- (lot 2512, machines) at the end ---
	// DNB: the liquid line over the broken beat: a two-beat figure with holes, anticipated, sevenths.
	{1, 4, 2, 0.34f, 0.85f, 0.45f, 0.45f, 9, 4, 0.15f, 0.35f, 0.70f, 0.f, 0.f, 0.10f, 0.f, 0.10f, 0, kVoiceWave | kVoiceDesc | kVoiceArch,
	 "AABA ABAC AAAB", {{0, 5, 3, 4}, {0, 0, 5, 6}, {0, 3, 5, 4}}, true, 112, 86, 0.08f, OrnScoop, 0.6f},
	// LATIN: the montuno: the broken chord anticipated on nearly every beat, short, a riff that comes back.
	{1, 4, 2, 0.55f, 0.95f, 0.65f, 0.70f, 9, 4, 0.f, 0.05f, 0.45f, 0.f, 0.f, 0.f, 0.f, 0.f, 0, kVoiceWave,
	 "AAAB AABA ABAB", {{0, 3, 4, 3}, {1, 4, 0, 0}, {0, 3, 4, 0}}, true, 118, 98, 0.f, OrnNone, 0.35f, 0.10f, CK_BELOW},
	// AFRO: the twelve-eight: triplet eighths, a figure of two beats on five pitches that turns and turns.
	{2, 4, 2, 0.62f, 0.90f, 0.f, 0.40f, 8, 3, 0.f, 0.12f, 0.45f, 0.f, 0.f, 0.f, 0.f, 0.20f, 5, kVoiceWave | kVoiceDesc,
	 "AAAB AABA ABAB", {{0, 0, 3, 3}, {0, 3, 4, 0}, {0, 4, 3, 4}}, false, 114, 92, 0.f, OrnNone, 0.45f},
	// ORIENT: the sung maqam: steps that wind round a note, appoggiaturas, trills, slides, the bII below.
	{1, 4, 2, 0.42f, 0.60f, 0.20f, 0.20f, 8, 3, 0.25f, 0.35f, 0.85f, 0.f, 0.f, 0.30f, 0.f, 0.15f, 0, kVoiceArch | kVoiceDesc | kVoiceWave,
	 "ABAC AABA ABCA", {{0, 1, 0, 1}, {0, 6, 5, 0}, {0, 3, 1, 0}}, false, 110, 82, 0.35f, OrnTrill, 0.7f, 0.20f, CK_APPOG},
};
// clang-format on
inline const Voice& voice(int i) { return kVoice[i < 0 ? 0 : (i >= kStyles ? kStyles - 1 : i)]; }

// --- (lot2012 schant) the sub-genres the seed draws --------------------------------------------
// "Style and genre too precise": a style was one frozen voice, two GEN of a style sounded alike.
// Now the seed of GEN draws a sub-genre inside the broad styles (JAZZ: bebop, ballad, bossa,
// modal, blues; CLASSIC: baroque, romantic, minimalist; FUNK, DEEP (house), SWING, LO-FI,
// DOWNTMPO, TECHNO, TEKNO, ACID; the five psy rolls), each with its cells, its intervals, its
// range, its chromatic notes. No setting: the seed chooses, GEN's line names it ("GEN JAZZ BOSSA").
/// The figures of a roll: `group` steps a figure (4: one a beat; 3: groups of three across the
/// beats, three against four), bit i = a note on step i of the figure, with their weights.
struct RollSet {
	uint8_t group, count;
	uint8_t fig[5];
	float w[5];
};
enum RollKind : uint8_t { RK_ROLL, RK_GALLOP, RK_OFFBEAT, RK_TRIPLE, RK_STAB, RK_RUN, RK_STUTTER, RollKinds };
constexpr RollSet kRoll[RollKinds] = {
	{4, 5, {0xF, 0xD, 0xE, 0xB, 0x7}, {4.f, 2.f, 1.f, 1.f, 0.3f}},     // ROLL: the four, one left out (the psy lead of before)
	{4, 4, {0xD, 0xF, 0x9, 0xB, 0}, {4.f, 1.5f, 1.f, 1.f, 0.f}},       // GALLOP: x.xx, the full-on gallop
	{4, 4, {0xE, 0x6, 0xA, 0xF, 0}, {4.f, 1.5f, 1.5f, 0.7f, 0.f}},     // OFFBEAT: .xxx, the beat left to the kick
	{3, 4, {0x7, 0x3, 0x5, 0x1, 0}, {2.f, 3.f, 2.f, 1.f, 0.f}},        // TRIPLE: groups of three over the sixteenths
	{4, 5, {0x1, 0x5, 0x9, 0x3, 0xF}, {3.f, 2.f, 2.f, 1.f, 0.5f}},     // STAB: few short notes
	{4, 3, {0xF, 0xB, 0x7, 0, 0}, {6.f, 1.f, 1.f, 0.f, 0.f}},          // RUN: the long goa runs
	{4, 5, {0xF, 0x3, 0xC, 0x5, 0xE}, {3.f, 2.f, 2.f, 1.f, 1.f}},      // STUTTER: halves of beats, the dark stutter
};
/// The sub-genres of style `st` (1 = none: the style as it was).
inline int subCount(int st) {
	switch (st) {
		case 24: return 5;  // JAZZ
		case 1: case 2: case 5: case 6: case 7: case 8: case 9: case 10: case 12: case 13: case 14: case 23: case 25: case 26: return 3;
		case 27: case 28: case 29: case 30: return 3;  // (lot 2512, machines)
		default: return 1;
	}
}
/// Its name (<= 8 characters), "" for a style without.
inline const char* subName(int st, int sub) {
	struct Names {
		int8_t st;
		const char* n[5];
	};
	static const Names kNames[] = {
		{24, {"BEBOP", "BALLAD", "BOSSA", "MODAL", "BLUES"}}, {1, {"ROLLING", "GALLOP", "SPARSE", "", ""}},
		{2, {"HYPNO", "DUB", "STAB", "", ""}},                 {5, {"DEEP", "DISCO", "PIANO", "", ""}},
		{6, {"BOOMBAP", "JAZZY", "SOUL", "", ""}},             {7, {"CHILL", "TRIPHOP", "CINEMA", "", ""}},
		{8, {"RUN", "TRIPLET", "ACIDIC", "", ""}},             {9, {"303", "SQUELCH", "JUMP", "", ""}},
		{10, {"ROUND", "BOUNCE", "LEAP", "", ""}},             {12, {"GALLOP", "OFFBEAT", "OCTAVE", "", ""}},
		{13, {"STUTTER", "CRAWL", "TRIPLE", "", ""}},          {14, {"TRIPLE", "ZAP", "SPIRAL", "", ""}},
		{23, {"RIFF", "GHOST", "CLAV", "", ""}},               {25, {"BAROQUE", "ROMANTIC", "MINIMAL", "", ""}},
		{26, {"RIFF", "CLARINET", "SHOUT", "", ""}},
		{27, {"LIQUID", "JUNGLE", "NEURO", "", ""}},           {28, {"MONTUNO", "SAMBA", "BOLERO", "", ""}},
		{29, {"KORA", "HIGHLIFE", "AFROBEAT", "", ""}},        {30, {"MAQAM", "TAKSIM", "DABKE", "", ""}},
	};
	if (sub < 0 || sub >= subCount(st))
		return "";
	for (const Names& e : kNames)
		if (e.st == st)
			return e.n[sub];
	return "";
}
/// The sub-genre the seed draws for style `st`.
inline int subOf(int st, uint32_t seed) {
	const int n = subCount(st);
	return n > 1 ? static_cast<int>(hash(seed, 0x5B6E7u + static_cast<uint32_t>(st)) % static_cast<uint32_t>(n)) : 0;
}
inline void setProg(Voice& v, int r, int a, int b, int c, int d) {
	v.prog[r][0] = static_cast<int8_t>(a);
	v.prog[r][1] = static_cast<int8_t>(b);
	v.prog[r][2] = static_cast<int8_t>(c);
	v.prog[r][3] = static_cast<int8_t>(d);
}
/// Style `st`'s voice as sub-genre `sub` writes it.
inline void subVoice(Voice& v, int st, int sub) {
	switch (st * 8 + sub) {
		// JAZZ: the bebop line (the voice of before) with its approaches; the ballad in quarters and
		// halves, space; the bossa in straight eighths, anticipated; modal on one chord, fourths;
		// the blues, a riff on I-IV-V with its blue notes.
		case 24 * 8 + 0: v.chroma = 0.45f; v.chromaKind = CK_BELOW | CK_ABOVE; break;
		case 24 * 8 + 1:
			v.div = 4; v.bars = 8; v.fill = 0.40f; v.offbeat = 0.2f; v.sync = 0.15f; v.leap = 0.45f; v.ambitus = 10; v.appog = 0.30f;
			v.rest = 0.55f; v.legato = 0.98f; v.swing = 0.f; v.orn = 0.25f; v.ornKind = OrnScoop; v.chroma = 0.20f; v.chromaKind = CK_BELOW;
			v.velStrong = 98; v.velWeak = 80; v.forms = "AABA ABAC ABA?";
			break;
		case 24 * 8 + 2:
			v.fill = 0.55f; v.sync = 0.55f; v.swing = 0.f; v.legato = 0.70f; v.leap = 0.30f; v.ambitus = 9; v.rest = 0.35f;
			v.chroma = 0.12f; v.chromaKind = CK_BELOW; setProg(v, 0, 1, 4, 0, 0); setProg(v, 1, 0, 1, 4, 0); setProg(v, 2, 0, 5, 1, 4);
			break;
		case 24 * 8 + 3:
			v.fill = 0.50f; v.leap = 0.60f; v.rest = 0.45f; v.ambitus = 11; v.swing = 0.55f; v.chroma = 0.10f; v.chromaKind = CK_BELOW;
			setProg(v, 0, 1, 1, 1, 1); setProg(v, 1, 1, 1, 2, 1); setProg(v, 2, 0, 0, 6, 0); v.forms = "ABAC ABCB AABA";
			break;
		case 24 * 8 + 4:
			v.motifBeats = 1; v.fill = 0.55f; v.sync = 0.35f; v.ambitus = 8; v.pedal = 0.15f; v.pitches = 5; v.chroma = 0.40f;
			v.chromaKind = CK_BLUE | CK_BELOW; v.forms = "AAAB AABA AAB?"; v.loop = 1;
			setProg(v, 0, 0, 3, 0, 4); setProg(v, 1, 0, 3, 4, 0); setProg(v, 2, 0, 0, 3, 4);
			break;
		// FUNK: the riff (before) with its blue notes; the ghosts (many quiet sixteenths); the clav
		// (a two-beat riff, three pitches, syncopated)
		case 23 * 8 + 0: v.chroma = 0.15f; v.chromaKind = CK_BLUE; break;
		case 23 * 8 + 1:
			v.fill = 0.75f; v.offbeat = 1.0f; v.velWeak = 64; v.legato = 0.25f; v.chroma = 0.25f; v.chromaKind = CK_BELOW | CK_BLUE;
			break;
		case 23 * 8 + 2: v.motifBeats = 2; v.pitches = 3; v.sync = 0.60f; v.leap = 0.50f; v.chroma = 0.10f; v.chromaKind = CK_BLUE; break;
		// DEEP (house): the deep (before); the disco (octaves off the beat); the house piano riff
		case 5 * 8 + 1:
			v.motifBeats = 1; v.fill = 0.50f; v.offbeat = 1.0f; v.sync = 0.20f; v.leap = 0.80f; v.pitches = 3; v.legato = 0.40f; v.loop = 1;
			v.velWeak = 104;
			break;
		case 5 * 8 + 2: v.fill = 0.45f; v.sync = 0.55f; v.ambitus = 9; v.legato = 0.45f; v.forms = "AAAB ABAB AABA"; v.loop = 1; break;
		// LO-FI: boom bap (before) and its blue note; jazzy (approaches, more swing); soul (long, sung)
		case 6 * 8 + 0: v.chroma = 0.15f; v.chromaKind = CK_BLUE; break;
		case 6 * 8 + 1: v.fill = 0.45f; v.swing = 0.60f; v.chroma = 0.30f; v.chromaKind = CK_BELOW | CK_ABOVE; break;
		case 6 * 8 + 2: v.fill = 0.25f; v.legato = 0.92f; v.ambitus = 9; v.appog = 0.25f; v.chroma = 0.10f; v.chromaKind = CK_BLUE; break;
		// DOWNTMPO: chill (before); trip-hop (late, swung, sparse, the blue note); cinema (long, wide)
		case 7 * 8 + 1: v.lazy = 1.f; v.swing = 0.20f; v.fill = 0.25f; v.pitches = 4; v.chroma = 0.10f; v.chromaKind = CK_BLUE; break;
		case 7 * 8 + 2: v.div = 3; v.legato = 1.0f; v.appog = 0.35f; v.leap = 0.40f; v.ambitus = 11; v.fill = 0.25f; break;
		// TECHNO: hypnotic (before); dub (long notes, two pitches, off the beat); stabs
		case 2 * 8 + 1: v.fill = 0.25f; v.legato = 0.90f; v.pitches = 2; v.offbeat = 1.0f; v.sync = 0.55f; break;
		case 2 * 8 + 2: v.fill = 0.30f; v.legato = 0.20f; v.sync = 0.60f; v.leap = 0.45f; break;
		// TEKNO: round one note (before); bounce (three pitches off the beat); the octave leap
		case 10 * 8 + 1: v.pitches = 3; v.ambitus = 7; v.sync = 0.40f; v.fill = 0.60f; break;
		case 10 * 8 + 2: v.pitches = 3; v.leap = 0.85f; v.ambitus = 8; v.legato = 0.30f; break;
		// ACID: the 303 (before); squelch (slides, three pitches, dense); the jump (octaves, gaps)
		case 9 * 8 + 1: v.slide = 0.60f; v.fill = 0.75f; v.pitches = 3; v.legato = 0.75f; break;
		case 9 * 8 + 2: v.leap = 0.75f; v.fill = 0.50f; v.ambitus = 10; v.slide = 0.20f; break;
		// CLASSIC: baroque (running eighths, sequences, trills); romantic (long lines, wide, chromatic
		// appoggiaturas); minimalist (an arpeggio ostinato that repeats)
		case 25 * 8 + 0:
			v.fill = 0.85f; v.motifBeats = 1; v.legato = 0.85f; v.vary = 1.0f; v.leap = 0.20f; v.orn = 0.20f; v.rest = 0.25f;
			v.chroma = 0.12f; v.chromaKind = CK_APPOG | CK_BELOW; setProg(v, 2, 0, 3, 6, 2);
			break;
		case 25 * 8 + 1: v.fill = 0.25f; v.leap = 0.45f; v.ambitus = 12; v.appog = 0.45f; v.rest = 0.50f; v.chroma = 0.35f; v.chromaKind = CK_APPOG; break;
		case 25 * 8 + 2:
			v.fill = 0.90f; v.leap = 0.95f; v.motifBeats = 1; v.pitches = 4; v.legato = 0.80f; v.appog = 0.f; v.orn = 0.f; v.rest = 0.10f;
			v.forms = "AAAA AAAB AABA"; v.loop = 1;
			break;
		// SWING: the riff (the voice); the clarinet (a running two-beat line, approaches); the shout
		// (the brass section: few notes, loud, syncopated)
		case 26 * 8 + 1: v.fill = 0.75f; v.motifBeats = 2; v.leap = 0.45f; v.ambitus = 10; v.legato = 0.70f; v.chroma = 0.45f; v.chromaKind = CK_BELOW | CK_ABOVE; v.loop = 0; break;
		case 26 * 8 + 2: v.fill = 0.45f; v.pitches = 3; v.legato = 0.40f; v.velStrong = 124; v.sync = 0.60f; v.chroma = 0.25f; v.chromaKind = CK_BLUE; break;
		// (lot 2512, machines) DNB: liquid (the voice); jungle (a short stab riff, three pitches); neuro
		// (low, few pitches, half steps that slide)
		case 27 * 8 + 1: v.motifBeats = 1; v.fill = 0.42f; v.pitches = 3; v.legato = 0.30f; v.sync = 0.60f; v.chroma = 0.15f; v.chromaKind = CK_BLUE; v.velStrong = 122; break;
		case 27 * 8 + 2:
			v.motifBeats = 1; v.fill = 0.50f; v.pitches = 3; v.ambitus = 5; v.centre = -1; v.legato = 0.55f; v.slide = 0.30f; v.pedal = 0.45f;
			v.chroma = 0.30f; v.chromaKind = CK_BELOW | CK_ABOVE; setProg(v, 0, 0, 0, 1, 0); setProg(v, 1, 0, 0, 0, 6); v.sevenths = false;
			break;
		// LATIN: montuno (the voice); samba (a beat's figure, nearly every sixteenth, lighter); bolero
		// (eighths, long, sung, eight bars)
		case 28 * 8 + 1: v.motifBeats = 1; v.fill = 0.68f; v.sync = 0.45f; v.pitches = 4; v.leap = 0.35f; v.velWeak = 80; break;
		case 28 * 8 + 2:
			v.div = 3; v.bars = 8; v.fill = 0.30f; v.offbeat = 0.55f; v.leap = 0.40f; v.legato = 0.92f; v.rest = 0.45f; v.appog = 0.25f;
			v.orn = 0.20f; v.ornKind = OrnMordent; v.vary = 0.7f; v.loop = 0; v.forms = "AABA ABAC ABA?"; v.velStrong = 102; v.velWeak = 82;
			break;
		// AFRO: kora (the voice, its runs that fall); highlife (two guitars in sixteenths, thirds);
		// afrobeat (the horns: three pitches, syncopated, one chord)
		case 29 * 8 + 0: v.contours = static_cast<uint8_t>(kVoiceDesc); v.ambitus = 10; v.fill = 0.72f; v.pitches = 0; break;
		case 29 * 8 + 1: v.div = 1; v.fill = 0.50f; v.sync = 0.35f; v.leap = 0.55f; v.pitches = 0; v.vary = 0.35f; setProg(v, 0, 0, 3, 4, 0); break;
		case 29 * 8 + 2:
			v.div = 1; v.fill = 0.36f; v.sync = 0.60f; v.pitches = 3; v.ambitus = 6; v.pedal = 0.f; v.rest = 0.30f; v.velStrong = 122;
			v.chroma = 0.12f; v.chromaKind = CK_BLUE; setProg(v, 0, 0, 0, 0, 0); setProg(v, 1, 0, 0, 0, 0); setProg(v, 2, 0, 0, 3, 0);
			break;
		// ORIENT: maqam (the voice); taksim (free, eighths, eight bars, long notes that bend); dabke
		// (the dance: one beat, short, the pedal, a riff that comes back)
		case 30 * 8 + 1: v.div = 3; v.bars = 8; v.fill = 0.24f; v.legato = 0.98f; v.rest = 0.55f; v.slide = 0.45f; v.appog = 0.40f; v.orn = 0.50f; break;
		case 30 * 8 + 2:
			v.motifBeats = 1; v.fill = 0.70f; v.legato = 0.45f; v.pedal = 0.35f; v.pitches = 4; v.ambitus = 6; v.orn = 0.10f; v.ornKind = OrnGrace;
			v.appog = 0.f; v.rest = 0.08f; v.vary = 0.4f; v.loop = 1; v.velStrong = 122;
			break;
		// THE PSY ROLLS, each its own: PSY LEAD rolls (before), gallops or breathes; GOA runs long,
		// in threes or acid; FULL-ON gallops (never PSY LEAD's figures), off the beat or jumps the
		// octave; DARKPSY stutters short, crawls or rolls in threes; HI-TECH (thirty-seconds) in
		// threes, zaps or spirals.
		case 1 * 8 + 1: v.rollKind = RK_GALLOP; v.octJump = 0.15f; break;
		case 1 * 8 + 2: v.rollKind = RK_STAB; v.motifBeats = 2; v.beatRest = 0.20f; v.legato = 0.50f; break;
		case 8 * 8 + 0: v.rollKind = RK_RUN; v.legato = 0.85f; v.ambitus = 10; break;
		case 8 * 8 + 1: v.rollKind = RK_TRIPLE; v.motifBeats = 3; v.legato = 0.65f; break;
		case 8 * 8 + 2: v.slide = 0.30f; v.octJump = 0.10f; break;
		case 12 * 8 + 0: v.rollKind = RK_GALLOP; v.octJump = 0.25f; break;
		case 12 * 8 + 1: v.rollKind = RK_OFFBEAT; v.octJump = 0.30f; break;
		case 12 * 8 + 2: v.rollKind = RK_GALLOP; v.motifBeats = 2; v.octJump = 0.45f; v.beatRest = 0.15f; break;
		case 13 * 8 + 0: v.rollKind = RK_STUTTER; v.legato = 0.35f; break;
		case 13 * 8 + 1: v.rollKind = RK_OFFBEAT; v.motifBeats = 2; v.centre = -2; v.legato = 0.30f; v.beatRest = 0.20f; break;
		case 13 * 8 + 2: v.rollKind = RK_TRIPLE; v.motifBeats = 3; v.legato = 0.40f; break;
		case 14 * 8 + 0: v.rollKind = RK_TRIPLE; v.motifBeats = 3; break;  // 3 beats of 1/32: 8 groups of three
		case 14 * 8 + 1: v.rollKind = RK_STAB; v.motifBeats = 2; v.octJump = 0.30f; v.legato = 0.30f; break;
		case 14 * 8 + 2: v.ambitus = 9; v.leap = 0.50f; break;
		default: break;
	}
}
/// (lot2012 schant) The voice GEN writes style `st` in for seed `seed`: its sub-genre drawn.
/// (lot2012 mesure step 2) The voice in the rack's meter (4/4: untouched). In 6/8 and
/// 12/8 the beat is a dotted quarter: a style of triplets or quarters, and the rolls
/// (psy, acid, techno: each beat struck, the rest in triplet eighths), write in eighths,
/// three to a beat. The four sections of a phrase are whole beats: its bars rounded up
/// (3/4, 5/4, 7/8: four bars; 6/8: two).
namespace write {
inline bool loopStyle(int st);
}
/// (lot2012 mesure) In 6/8 and 12/8: a roll or a riff that comes back (psy, acid,
/// techno, funk) plays the beat and its triplet eighths, never sixteenths.
inline bool meterEighths(const Voice& v, int st) {
	return meterCompound() && (v.roll > 0.f || (v.loop >= 0 ? v.loop > 0 : write::loopStyle(st)));
}
inline void meterVoice(Voice& v, int st) {
	const int id = core::meter::id();
	if (id == core::meter::M44)
		return;
	if (meterCompound() && (v.div == 2 || v.div == 4 || meterEighths(v, st)))
		v.div = 3;
	const int beats = core::meter::def(id).beats;
	int bars = v.bars < 1 ? 1 : v.bars;
	while ((bars * beats) % 4 != 0 && bars < 16)
		bars++;
	v.bars = static_cast<uint8_t>(bars);
}
inline Voice voiceFor(int st, uint32_t seed) {
	Voice v = voice(st);
	subVoice(v, st, subOf(st, seed));
	meterVoice(v, st);
	return v;
}
/// (lot2012 chant, B) From 75 % a style of eighths writes in sixteenths; (lot2012 mesure)
/// not a roll in 6/8 or 12/8 (its triplet eighths stay).
inline bool writesSixteenths(const Voice& v, int st, int div, int lenSteps, float density) {
	return div < 0 && lenSteps <= 0 && density >= 0.75f && v.div == 3 && !meterEighths(v, st);
}

/// (lot 1212 styles) LIBERTE on a phrase GEN wrote (core/Liberty.hpp): degrees
/// out of the motif, octave jumps, a broken rhythm (a note dropped, one added
/// on an empty step with its neighbour's degree, one moved), velocity and
/// slides pulled. `amt` 0: nothing drawn, the phrase as written.
inline void libertyPhrase(Phrase& ph, float amt, uint32_t seed) {
	core::Liberty L(amt, seed ^ 0xC4A27u);
	if (!L.on() || !ph.count)
		return;
	for (int i = 0; i < ph.count; i++) {
		Note& n = ph.n[i];
		int d = L.degree(n.degree);
		if (L.roll(0.25f))
			d += (L.next() & 1u) ? 7 : -7;
		n.degree = static_cast<int8_t>(d < -10 ? d + 7 : (d > 17 ? d - 7 : d));
		n.vel = static_cast<uint8_t>(L.pull(static_cast<float>(n.vel), 40.f, 127.f) + 0.5f);
		if (L.roll(0.15f))
			n.slide = n.slide ? 0 : 1;
	}
	const int len = ph.length < kMaxSteps ? ph.length : kMaxSteps;  // (lot 1212 fusion) 128 since LONGUEURS
	bool gate[kMaxSteps] = {};
	for (int i = 0; i < ph.count; i++)
		if (ph.n[i].start < len)
			gate[ph.n[i].start] = true;
	Phrase was = ph;
	L.rhythm(gate, len, [&](int from, int to) {
		if (from >= 0 && to < 0) {
			int at = ph.find(from);
			if (at >= 0 && ph.count > 1)
				ph.remove(at);
		}
		else if (from < 0 && to >= 0) {
			int src = was.covering(to);
			for (int k = to; src < 0 && k >= 0; k--)
				src = was.find(k);
			Note n = src >= 0 ? was.n[src] : Note();
			n.start = static_cast<uint8_t>(to);
			n.len = 1;
			ph.put(n);
		}
		else if (from >= 0) {
			int at = ph.find(from);
			if (at >= 0)
				ph.n[at].start = static_cast<uint8_t>(to);
		}
	});
	ph.fit();
}

/// (lot 25) What LIBERTE gives GEN's phrase besides: notes that do not come at every pass. A weak note in eight at
/// 50 % (in four at 100 %) at 60 to 80 %, or one pass in two; in FULL-ON, DARKPSY, HI-TECH, HARDTEK, ACIDCORE a roll on the
/// last weak note of the second and the last section. Never the first note nor the last. `amt` 0: nothing.
inline void livingPhrase(Phrase& ph, float amt, int st, uint32_t seed) {
	if (amt <= 0.f || ph.count < 4)
		return;
	const uint32_t sd = hash(seed, 0x11FEu);
	auto weak = [&](int i) { return meterWeight(ph.n[i].start * ph.stepTicks()) < 2; };
	for (int i = 1; i + 1 < ph.count; i++) {
		Note& n = ph.n[i];
		if (!weak(i) || n.prob < 100 || n.cond || hash01(sd, static_cast<uint32_t>(i)) >= 0.25f * amt)
			continue;
		const float x = hash01(sd, 1000u + static_cast<uint32_t>(i));
		if (x < 0.35f)
			n.cond = static_cast<uint8_t>(x < 0.18f ? C_1_2 : C_2_2);
		else
			n.prob = static_cast<uint8_t>(60 + 5 * static_cast<int>((x - 0.35f) / 0.65f * 4.99f));
	}
	if (st != 12 && st != 13 && st != 14 && st != 17 && st != 21)
		return;
	const int sec = ph.length / 4;
	for (int j = 1; j < 4 && sec > 0; j += 2) {
		if (hash01(sd, 2000u + static_cast<uint32_t>(j)) >= 1.6f * amt)
			continue;
		int at = -1;
		for (int i = 1; i + 1 < ph.count; i++)
			if (ph.n[i].start / sec == j && weak(i))
				at = i;
		if (at < 0)
			continue;
		ph.n[at].ratch = static_cast<uint8_t>(2 + static_cast<int>(hash01(sd, 3000u + static_cast<uint32_t>(j)) * 2.99f));
		ph.n[at].prob = 100;
		ph.n[at].cond = C_ALWAYS;
	}
}

namespace write {
/// Steps a beat on the grid `div` (1/16: 4, 1/8: 2, 1/4: 1, 1/8T: 3, 1/32: 8).
inline int stepsPerBeat(int div) { return 24 / kDivTicks[div >= 0 && div < kDivisions ? div : kDefaultDiv]; }
/// The length of a phrase of style `st` in steps (four sections, 64 at most).
inline int phraseSteps(const Voice& v) {
	// (lot2012 mesure) a bar of the rack's meter (4 beats in 4/4, as before); out of
	// 4/4 up to 128 steps, so that the sections stay whole beats
	int bar = core::meter::ticksPerBar() / kDivTicks[v.div < kDivisions ? v.div : kDefaultDiv];
	bar = bar < 1 ? 1 : bar;
	int bars = v.bars;
	const int cap = core::meter::id() == core::meter::M44 ? kGenSteps : kMaxSteps;
	while (bars > 1 && bars * bar > cap)  // (lot 1212) the styles write 64 steps at most, as before
		bars /= 2;
	// (an2212) quarters in 7/8: a bar is three and a half, the phrase whole bars all the same
	const int divT = kDivTicks[v.div < kDivisions ? v.div : kDefaultDiv], ticks = bars * core::meter::ticksPerBar();
	if (ticks % divT == 0 && ticks / divT <= cap)
		return ticks / divT;
	return bars * bar;
}
/// (lot 0812B, C6) The length GEN writes a phrase of Length `len` in: four
/// sections of whole steps (up to the next multiple of four, four at least);
/// the steps past `len` are cut after.
inline int shapeSteps(int len) {
	len = len < 1 ? 1 : (len > kMaxSteps ? kMaxSteps : len);
	int l = (len + 3) / 4 * 4;
	return l < 4 ? 4 : (l > kMaxSteps ? kMaxSteps : l);
}
/// (lot 0812B, C6) The styles of the riff that comes back (techno, acid, the
/// psy rolls, the hard ones): bars 2 and 3 play bar 1 again while the chords
/// stay, bar 4 its first half then the turn. The songs keep four bars apart.
inline bool loopStyle(int st) {
	switch (st) {
		case 1: case 2: case 8: case 9: case 10: case 11: case 12: case 13: case 16: case 17: case 18: return true;
		case 20: case 21: return true;  // (lot 0812D mental) MENTAL ACIDCORE
		case 23: return true;  // (corr melodie, M5) FUNK: a riff that comes back (JAZZ, CLASSIC: songs)
		case 26: return true;  // (lot2012 schant) SWING: the horns' riff comes back (CLARINET: its own line)
		case 27: case 28: case 29: return true;  // (lot 2512, machines) DNB LATIN AFRO (BOLERO: its own line)
		default: return false;
	}
}
inline bool inMask(const Key& k, uint16_t m, int d) { return (m >> k.pc(k.pitch(d))) & 1u; }
/// The triad (and seventh) on degree `d` of the key.
inline uint16_t chordOf(const Key& k, int d, bool seventh) {
	uint16_t m = 0;
	for (int x : {0, 2, 4, 6})
		if (x < 6 || seventh)
			m = static_cast<uint16_t>(m | (1u << k.pc(k.pitch(d + x))));
	return m;
}
inline float shape(int contour, float x) {
	switch (contour) {
		case CT_DESCENT: return 0.85f - 0.75f * x;
		case CT_WAVE: return 0.5f + 0.35f * std::sin(6.2831853f * 2.f * x);
		case CT_RISE: return x < 0.75f ? 0.25f + 0.85f * x : 0.9f - 2.4f * (x - 0.75f);
		default: return 0.2f + 0.75f * std::sin(3.14159265f * (x < 0.f ? 0.f : (x > 1.f ? 1.f : x)) * 0.95f);
	}
}
}  // namespace write

/// The chords under a phrase of style `st`: heard (the memory, from beat
/// `beat0` of Core), or the chord that sounds now, or the style's progression
/// in the key (drawn by the seed).
/// (lot 0812B, C6) `div` >= 0 and `lenSteps` > 0: the phrase's own Division and
/// Length (+ STYLE), else the style's.
inline void planFor(const Key& k, const Harmony& h, const HarmonyMemory* mem, int64_t beat0, int st, uint32_t seed, ChordPlan& out, int div = -1,
                    int lenSteps = 0) {
	const Voice v = voiceFor(st, seed);  // (lot2012 schant) its sub-genre
	int S = write::stepsPerBeat(div >= 0 ? div : v.div);
	int beats = (lenSteps > 0 ? write::shapeSteps(lenSteps) : write::phraseSteps(v)) / S;
	beats = beats < 1 ? 1 : (beats > kPlanBeats ? kPlanBeats : beats);  // (corr3) Length 128 at 1/4: past the arrays
	out = ChordPlan();
	if (mem && mem->plan(beat0, beats, out))
		return;
	out.beats = beats;
	if (h.hasChord()) {
		for (int j = 0; j < beats; j++) {
			out.mask[j] = static_cast<uint16_t>(h.f.mask & 0xFFF);
			out.root[j] = static_cast<int8_t>(h.f.rootPc);
		}
		out.from = PLAN_NOW;
		return;
	}
	Rng rng(hash(seed, 0xC40Du));
	const int8_t* prog = v.prog[rng.below(3)];
	for (int j = 0; j < beats; j++) {
		int d = prog[(j * 4) / beats];
		out.mask[j] = write::chordOf(k, d, v.sevenths);
		out.root[j] = static_cast<int8_t>(k.pc(k.pitch(d)));
	}
	out.from = PLAN_IMPLIED;
}

// --- (lot2012 schant) the chromatic notes --------------------------------------------------------

/// Note `nn` (a degree of the key) made chromatic when its style's sub-genre asks (v.chroma, its
/// kinds) and it can resolve: an approach (off the beat, the next note on a beat within a beat:
/// a half step under or over it; a blue note: the b3 under the 3rd, the b5 over the 4th or under
/// the 5th), or a chromatic appoggiatura (on the beat, `appog`: the half step under the note it
/// resolves to, right after). The next note (degree `next`, `gap` steps later) stays in the scale.
/// True: made chromatic.
inline bool chromaNote(Note& nn, const Key& k, const Voice& v, int next, int gap, int S, bool strong, bool nextStrong, bool appog, Rng& rng) {
	int dirs[2] = {0, 0}, nd = 0;
	if (appog) {
		if (!(v.chromaKind & CK_APPOG))
			return false;
		dirs[nd++] = -1;
	}
	else {
		if (strong || !nextStrong || gap > S || gap < 1)
			return false;
		const int dm = theory::floorMod(next, 7);
		if ((v.chromaKind & CK_BLUE) && (dm == 2 || dm == 3 || dm == 4))
			dirs[nd++] = dm == 3 ? 1 : -1;  // b3 -> 3, b5 -> 4, b5 -> 5
		else {
			const bool lo = (v.chromaKind & CK_BELOW) != 0, up = (v.chromaKind & CK_ABOVE) != 0;
			if (lo)
				dirs[nd++] = -1;
			if (up)
				dirs[nd++] = 1;
			if (nd == 2 && rng.chance(0.35f))
				std::swap(dirs[0], dirs[1]);  // under first, mostly (the bebop approach)
		}
	}
	if (!nd || !rng.chance(v.chroma))
		return false;
	const int target = k.pitch(next);
	for (int q = 0; q < nd; q++) {
		const int p = target + dirs[q];
		if (k.inScale(p))
			continue;  // that half step is a note of the scale: not chromatic here
		int d = 0, c = 0;
		k.fromPitch(p, d, c);
		if (c == 0 || k.pitch(d, c) != p)
			continue;
		nn.degree = static_cast<int8_t>(d);
		nn.chroma = static_cast<int8_t>(c);
		return true;
	}
	return false;
}
/// A chromatic note GEN wrote always resolves: the note after it, within a beat, in the scale and
/// a half or whole step away. One left without (the loop copied it, a cut, LIBERTE, an
/// instrument's breath took its note): its degree, in the scale.
inline void resolveChroma(Phrase& ph, const Key& k) {
	const int S = write::stepsPerBeat(ph.div);
	for (int i = 0; i < ph.count; i++) {
		Note& a = ph.n[i];
		if (!a.chroma)
			continue;
		bool ok = i + 1 < ph.count;
		if (ok) {
			const Note& b = ph.n[i + 1];
			const int d = std::abs(k.pitch(b.degree, b.chroma) - k.pitch(a.degree, a.chroma));
			ok = b.chroma == 0 && b.start - a.start <= S && b.start - a.start >= 1 && d >= 1 && d <= 2;
		}
		if (!ok)
			a.chroma = 0;
	}
}

// --- the writer ------------------------------------------------------------------------------

/// GEN: a whole phrase of style `st` over the chords `plan`. `variation` (0..1)
/// how far the sections that repeat the motif move, `density` (0..1) how many
/// notes. True: a phrase written (always, for a valid style).
/// (lot 0812B, C6) `div` >= 0, `lenSteps` > 0: written in the phrase's own
/// Division and Length (+ STYLE), not the style's.
inline bool writeMelody(Phrase& out, const Key& k, const ChordPlan& plan, int st, uint32_t seed, float variation, float density, int div = -1,
                        int lenSteps = 0) {
	using namespace write;
	const Voice v = voiceFor(st, seed);  // (lot2012 schant) the sub-genre the seed draws
	Rng rng(hash(seed, 0xD3E1u + static_cast<uint32_t>(st)));
	float var = variation < 0.f ? 0.f : (variation > 1.f ? 1.f : variation);
	float dens = density < 0.f ? 0.f : (density > 1.f ? 1.f : density);
	out = Phrase();
	// (lot2012 chant, B) From 75 % a style of eighths (AMBIENT, PSYCHILL, JAZZ, CLASSIC)
	// writes in sixteenths (its own grid not asked by + STYLE): 100 % is nearly every
	// sixteenth in every style. The phrase as long in bars, 64 steps at most.
	const bool sixteenths = writesSixteenths(v, st, div, lenSteps, dens);
	Voice v16 = v;
	v16.div = 1;
	out.div = static_cast<uint8_t>(sixteenths ? 1 : (div >= 0 && div < kDivisions ? div : v.div));
	const int S = stepsPerBeat(out.div);  // a quarter: the chords' unit (the plan)
	// (lot2012 mesure step 2) THE BEAT of the rack's meter in steps (a dotted quarter
	// in 6/8, 12/8), its off-beat (a third of it there, a half elsewhere), the bar.
	// In 4/4: B = S, off = S / 2, bar = 4 * S: the phrase of before, to the note.
	const int stT = kDivTicks[out.div < kDivisions ? out.div : kDefaultDiv];
	const int bt = core::meter::beatTicks();
	const int B = bt % stT == 0 && bt / stT >= 1 ? bt / stT : S;
	const bool tern = meterCompound() && B % 3 == 0;
	const int off = tern ? B / 3 : B / 2;
	auto inBeat = [&](int s) { return meterInBeat(s * stT) / stT; };
	const int len = lenSteps > 0 ? shapeSteps(lenSteps) : phraseSteps(sixteenths ? v16 : v);
	out.length = static_cast<uint8_t>(len);
	const int sec = len / 4;
	const int motif = v.motifBeats * B < sec ? v.motifBeats * B : sec;
	auto chordAt = [&](int s) -> uint16_t {
		uint16_t m = plan.at(s / S);
		return m ? m : Harmony().stable(k);
	};
	auto strongAt = [&](int s) { return Phrase::onBeatAt(s, stT); };
	// The range: the ambitus round the centre.
	const int lo = v.centre - v.ambitus / 2, hi = lo + v.ambitus;
	const int contour = [&] {
		int pick[CT_COUNT], n = 0;
		for (int c = 0; c < CT_COUNT; c++)
			if ((v.contours >> c) & 1)
				pick[n++] = c;
		return n > 0 ? pick[rng.below(n)] : static_cast<int>(CT_ARCH);
	}();
	auto target = [&](int s) { return static_cast<float>(lo) + static_cast<float>(v.ambitus) * shape(contour, static_cast<float>(s) / static_cast<float>(len)); };
	// The form: four letters.
	char form[4] = {'A', 'A', 'B', 'A'};
	{
		int nf = 0;
		const char* starts[8];
		for (const char* c = v.forms; *c && nf < 8; c++)
			if (c == v.forms || c[-1] == ' ')
				starts[nf++] = c;
		const char* f = starts[nf > 0 ? rng.below(nf) : 0];
		for (int i = 0; i < 4; i++)
			form[i] = f && f[i] && f[i] != ' ' ? f[i] : 'A';
		if (form[3] == '?')
			form[3] = rng.chance(0.5f) ? 'A' : 'C';
		form[0] = 'A';
	}

	// --- rhythms: one motif a letter -------------------------------------------------------
	float fillEff = v.fill * std::exp((dens - 0.5f) * 1.6f);
	fillEff = fillEff < 0.04f ? 0.04f : (fillEff > 1.f ? 1.f : fillEff);
	// (lot2012 chant, B) Density spread wider: under 50 % the off-beat steps fade out
	// (0 %: the beats alone), over it every step comes in (100 %: nearly all). At 50 %
	// the fill of before, to the note (fill50, the same dice).
	const float fill50 = v.fill < 0.04f ? 0.04f : (v.fill > 1.f ? 1.f : v.fill);
	const float dLo = dens < 0.5f ? dens * 2.f : 1.f, dHi = dens > 0.5f ? (dens - 0.5f) * 2.f : 0.f;
	auto weight = [&](int s) {
		int in = inBeat(s);
		if (in == 0)
			return s == 0 ? 1.5f : 1.f;
		if (tern ? in % off == 0 : (B % 2 == 0 && in == B / 2))
			return 0.15f + 0.75f * v.offbeat;
		return 0.05f + 0.55f * v.offbeat;
	};
	float wMean = 0.f;
	for (int s = 0; s < B; s++)
		wMean += weight(s + B);
	wMean /= static_cast<float>(B);
	auto drawMotif = [&](bool* on, uint32_t salt, float fillMul) {
		Rng r(hash(seed, salt));
		for (int s = 0; s < motif; s++)
			on[s] = false;
		if (v.roll > 0.f) {
			// Rolling: the figures of the style's roll (kRoll: one a beat, or groups of three
			// across the beats), (lot2012 schant) a beat left silent sometimes.
			const RollSet& R = kRoll[v.rollKind < RollKinds ? v.rollKind : 0];
			float wSum = 0.f;
			for (int f = 0; f < R.count; f++)
				wSum += R.w[f];
			auto pick = [&] {
				float x = r.uniform() * wSum;
				int f = 0;
				while (f < R.count - 1 && x >= R.w[f]) {
					x -= R.w[f];
					f++;
				}
				return R.fig[f];
			};
			if (R.group != 4)
				for (int p = 0; p < motif; p += R.group) {
					const uint8_t fig = pick();
					for (int i = 0; i < R.group && p + i < motif; i++)
						on[p + i] = (fig >> i) & 1;
				}
			for (int b = 0; b * B < motif; b++) {
				if (R.group == 4) {
					const uint8_t fig = pick();
					for (int i = 0; i < B && b * B + i < motif; i++)
						// (lot2012 mesure) a beat of three eighths (6/8, 12/8): the figure's
						// first sixteenth, its two middle ones, its last
						on[b * B + i] = tern && B == 3 ? (i == 0 ? fig & 1 : i == 1 ? (fig >> 1 | fig >> 2) & 1 : (fig >> 3) & 1) : (fig >> (i % 4)) & 1;
				}
				if (b > 0 && v.beatRest > 0.f && r.chance(v.beatRest)) {
					for (int i = 0; i < B && b * B + i < motif; i++)
						on[b * B + i] = false;
					continue;
				}
				// (lot 0812B, C6) Density: fewer sixteenths under 50 %, the gaps filled
				// over it (its own dice: at 50 % the roll of before, to the note).
				if (dens != 0.5f) {
					Rng rd(hash(seed, salt ^ (0x5D1Cu + 0x9E37u * static_cast<uint32_t>(b))));
					float drop = 0.9f * (1.f - dLo), add = 0.95f * dHi;  // (lot2012 chant, B) was 0.6 / 0.8 at the ends
					for (int i = 1; i < B && b * B + i < motif; i++) {
						float x = rd.uniform();
						if (on[b * B + i] && x < drop)
							on[b * B + i] = false;
						else if (!on[b * B + i] && x < add)
							on[b * B + i] = true;
					}
				}
			}
		}
		else {
			for (int s = 0; s < motif; s++) {
				float p = fill50 * fillMul * weight(s) / (wMean > 0.f ? wMean : 1.f);
				p = p > 0.97f ? 0.97f : p;
				if (dLo < 1.f && !strongAt(s))  // (lot2012 chant, B)
					p *= dLo;
				else if (dHi > 0.f)
					p += (0.97f - p) * dHi;
				on[s] = r.uniform() < p;
			}
			on[0] = true;  // the motif starts on its downbeat: each time it comes back, it is heard
			// (v10, pass 2) TRIBE and HARDCORE: the number of notes the fill asks for, not one
			// in two to twice as many (the styles of before 16 keep theirs: their fingerprint).
			if (st == 16 || st == 18) {
				int want = static_cast<int>(std::lround(fill50 * fillMul * static_cast<float>(motif))), n = 0;
				if (dens != 0.5f) {  // (lot2012 chant, B) the beats alone at 0 %, nearly all the steps at 100 %
					const float beats = static_cast<float>((motif + B - 1) / B), w50 = static_cast<float>(want < beats ? beats : want);
					want = static_cast<int>(std::lround(dLo < 1.f ? beats + (w50 - beats) * dLo : w50 + (0.95f * motif - w50) * dHi));
				}
				want = want < 1 ? 1 : (want > motif ? motif : want);
				for (int s = 0; s < motif; s++)
					n += on[s];
				for (; n != want; n += n < want ? 1 : -1) {
					const bool add = n < want;
					int pick = r.below(add ? motif - n : n - 1);  // never the downbeat taken away
					for (int s = 1; s < motif; s++)
						if (on[s] != add && pick-- == 0) {
							on[s] = add;
							break;
						}
				}
			}
		}
		// Syncopation: a beat's note anticipated a step early.
		for (int s = B; s < motif; s += B)
			if (on[s] && !on[s - 1] && r.chance(v.sync)) {
				on[s] = false;
				on[s - 1] = true;
			}
		int any = 0;
		for (int s = 0; s < motif; s++)
			any += on[s];
		if (!any)
			on[0] = true;
		if (any == 1 && motif >= 2 * B && fillEff > 0.15f)
			on[B + (r.chance(v.offbeat * 0.5f) && B > 1 ? off : 0)] = true;
	};
	bool motifOn[3][kMaxSteps];  // A, B, C
	drawMotif(motifOn[0], 0xA1u, 1.f);
	drawMotif(motifOn[1], 0xB2u, 1.15f);
	drawMotif(motifOn[2], 0xC3u, 0.9f);
	bool on[kMaxSteps] = {};
	for (int j = 0; j < 4; j++) {
		int L = form[j] == 'B' ? 1 : form[j] == 'C' ? 2 : 0;
		for (int s = 0; s < sec; s++)
			on[j * sec + s] = motifOn[L][s % motif];
		// An A again: its tail answered with another rhythm sometimes.
		if (j > 0 && form[j] == 'A' && sec >= 2 * motif && rng.chance(0.25f + 0.5f * var * v.vary)) {
			bool alt[kMaxSteps];
			drawMotif(alt, 0xD4u + static_cast<uint32_t>(j), 1.f);
			for (int s = sec - motif; s < sec; s++)
				on[j * sec + s] = alt[s - (sec - motif)];
		}
	}
	// Breaths: the end of each half (the question, the answer), sometimes the others.
	int breath = (B >= 2 ? B : 2) * (v.fill < 0.25f ? 2 : 1);  // the slow styles breathe two beats
	if (dHi > 0.f)  // (lot2012 chant, B) a dense phrase breathes shorter (a step at 100 %)
		breath = static_cast<int>(std::lround(static_cast<float>(breath) + static_cast<float>(1 - breath) * dHi));
	for (int j = 0; j < 3; j++)
		if (j == 1 || (v.roll <= 0.f && rng.chance(v.rest)))
			for (int s = (j + 1) * sec - breath; s < (j + 1) * sec; s++)
				if (s > j * sec)
					on[s] = false;
	// The cadence: on the third beat of the last bar (the last bar's downbeat for
	// sections of two bars or more), held to the end; silence after it.
	// (lot2012 mesure) the bar of the rack's meter; "the third beat" its middle beat
	// (6/8: the second dotted beat, 12/8: beat 3), the downbeat in an odd meter (a waltz).
	const int bar = core::meter::ticksPerBar() / stT;
	const core::meter::Def& md = core::meter::def(core::meter::id());
	const int midBeat = (md.beats % 2 == 0 ? md.beatAt[md.beats / 2] : 0) * core::meter::kStepTicks / stT;
	int cad = sec >= 2 * bar ? len - bar : len - bar + midBeat;
	if (cad <= 3 * sec)
		cad = 3 * sec + (sec > 1 ? sec / 2 : 0);
	if (dHi > 0.f && len - B > cad)  // (lot2012 chant, B) dense: the cadence later, on the last beat at 100 %
		cad += static_cast<int>(std::lround(static_cast<float>(len - B - cad) * dHi));
	for (int s = cad; s < len; s++)
		on[s] = false;
	on[cad] = true;
	// The approach: a note before the cadence, within a beat.
	{
		bool near = false;
		const int pre = B > 1 ? off : 1;
		for (int s = cad - 1; s >= cad - B && s >= 0; s--)
			near = near || on[s];
		if (!near && cad - pre >= 0)
			on[cad - pre] = true;
	}
	on[0] = true;

	// --- the notes ---------------------------------------------------------------------------
	int start[kMaxNotes];
	int n = 0;
	for (int s = 0; s < len && n < kMaxNotes; s++)
		if (on[s])
			start[n++] = s;
	int deg[kMaxNotes];
	bool appog[kMaxNotes] = {};
	int forced[kMaxNotes];
	for (int i = 0; i < n; i++)
		forced[i] = -1000;
	auto secOf = [&](int s) { return s / sec; };
	auto rootDeg = [&](int s) {
		int pc = plan.beats ? plan.rootAt(s / S) : k.pc(k.root);
		for (int d = 0; d < 7; d++)
			if (k.pc(k.pitch(d)) == pc)
				return d;
		int d = 0, c = 0;
		k.fromPitch(pc, d, c);
		return theory::floorMod(d, 7);
	};
	auto chordTone = [&](int s, float tgt, int prev, int prevIv, bool first) {
		uint16_t m = chordAt(s);
		int best = -1000;
		float bestScore = -1e9f;
		for (int d = lo - 1; d <= hi + 1; d++) {
			if (!inMask(k, m, d) || !k.inScale(k.pitch(d)))
				continue;
			float score = -std::fabs(static_cast<float>(d) - tgt) * 0.55f;
			if (!first) {
				int iv = d - prev, a = std::abs(iv);
				float cost = a == 0 ? 0.7f : a == 1 ? 0.f : a == 2 ? 0.25f : a == 3 ? 1.4f - 0.8f * v.leap : 2.4f - 1.2f * v.leap;
				score -= cost;
				if (std::abs(prevIv) >= 3) {
					// After a leap: back the other way, by step.
					if ((iv > 0) == (prevIv > 0) && iv != 0)
						score -= 4.f;
					else if (a <= 2)
						score += 1.f;
				}
			}
			if (d < lo || d > hi)
				score -= 1.5f;
			score += rng.uniform() * 0.6f;
			if (score > bestScore) {
				bestScore = score;
				best = d;
			}
		}
		if (best <= -1000)
			best = nearestStable(k, Harmony(), static_cast<int>(std::lround(tgt)), false);
		return best;
	};
	int pedal = [&] {
		uint16_t m = chordAt(0);
		for (int d = lo - 2; d <= lo + 5; d++)
			if (inMask(k, m, d) && k.pc(k.pitch(d)) == (plan.beats ? plan.rootAt(0) : k.pc(k.root)))
				return d;
		return lo;
	}();
	// Compose notes [a, b) fresh. `lift` raises the contour (B rides the peak).
	auto compose = [&](int a, int b, float lift) {
		for (int i = a; i < b; i++) {
			int s = start[i];
			bool first = i == 0;
			int prev = i > 0 ? deg[i - 1] : 0;
			int prevIv = i > 1 ? deg[i - 1] - deg[i - 2] : 0;
			float tgt = target(s) + lift;
			if (forced[i] > -1000) {
				deg[i] = forced[i];
				continue;
			}
			if (strongAt(s) || first) {
				int c = chordTone(s, tgt, prev, prevIv, first);
				// An appoggiatura: a step above the chord tone, on the beat, the note after resolves.
				bool room = i + 1 < n && start[i + 1] - s <= S && !strongAt(start[i + 1]);
				if (!first && room && i + 1 < b && rng.chance(v.appog) && !inMask(k, chordAt(s), c + 1)
				    && std::abs(c + 1 - prev) <= 2) {
					deg[i] = c + 1;
					appog[i] = true;
					forced[i + 1] = c;
				}
				else
					deg[i] = c;
				continue;
			}
			// Between the beats: toward the next beat's chord tone.
			int j = i + 1;
			while (j < n && !strongAt(start[j]))
				j++;
			int next = j < n ? chordTone(start[j], target(start[j]) + lift, prev, prevIv, false) : prev;
			int dist = next - prev;
			int d;
			if (v.pedal > 0.f && rng.chance(v.pedal) && prev != pedal)
				d = pedal;
			else if (v.leap >= 0.9f) {
				// The arpeggio: the chord's tones, on in the direction of the contour.
				int dir = dist > 0 ? 1 : dist < 0 ? -1 : (rng.chance(0.5f) ? 1 : -1);
				if ((dir > 0 && prev >= hi - 1) || (dir < 0 && prev <= lo + 1))
					dir = -dir;  // the top or the bottom of the range: back the other way
				d = prev + dir;
				for (int t = 0; t < 4 && !inMask(k, chordAt(s), d); t++)
					d += dir;
			}
			else if (std::abs(dist) >= 2)
				d = prev + (dist > 0 ? 1 : -1);  // passing
			else if (dist == 0)
				d = prev + (rng.chance(0.5f) ? 1 : -1);  // a neighbour
			else
				d = rng.chance(0.5f) ? prev : prev - dist;  // stays, or escapes the other way
			if (d > hi + 1)
				d -= 2;
			if (d < lo - 1)
				d += 2;
			deg[i] = d;
		}
	};
	// The notes of each section, by letter.
	int secFirst[5];
	for (int j = 0, i = 0; j <= 4; j++) {
		while (i < n && start[i] < j * sec)
			i++;
		secFirst[j] = i;
	}
	secFirst[4] = n;
	int letterSrc[3] = {-1, -1, -1};
	for (int j = 0; j < 4; j++) {
		int a = secFirst[j], b = secFirst[j + 1];
		if (a >= b)
			continue;
		int L = form[j] == 'B' ? 1 : form[j] == 'C' ? 2 : 0;
		int src = letterSrc[L];
		if (src < 0) {
			compose(a, b, L == 1 ? 1.5f : 0.f);
			letterSrc[L] = j;
			continue;
		}
		// The letter again: its notes moved onto this section's chord.
		int sa = secFirst[src], sb = secFirst[src + 1];
		int ds = deg[sa];
		uint16_t m = chordAt(j * sec);
		// A diatonic sequence: moved by as many degrees as the chord's root moved
		// (a chord tone stays a chord tone on chords of the key), at most a fourth.
		int delta = rootDeg(j * sec) - rootDeg(src * sec);
		delta = ((delta % 7) + 7) % 7;
		if (delta > 3)
			delta -= 7;
		if (!inMask(k, m, ds + delta))
			delta = 0;
		if (!inMask(k, m, ds + delta)) {
			for (int r = 1; r <= 3; r++) {
				bool up = inMask(k, m, ds + r), dn = inMask(k, m, ds - r);
				if (up || dn) {
					delta = up && dn ? (rng.chance(0.5f) ? r : -r) : up ? r : -r;
					break;
				}
			}
		}
		int op = 0;  // 0 the same, 1 a sequence, 2 inverted, 3 its tail answered
		float moveP = 0.6f * var * v.vary;
		if (rng.chance(moveP)) {
			float x = rng.uniform();
			op = x < 0.5f ? 1 : x < 0.85f ? 3 : 2;
		}
		if (op == 1)
			delta += rng.chance(0.5f) ? 1 : -1;
		{
			// Inside the range: the sequence an octave the other way when it would leave it.
			int smin = 1000, smax = -1000;
			for (int q = sa; q < sb; q++) {
				smin = deg[q] < smin ? deg[q] : smin;
				smax = deg[q] > smax ? deg[q] : smax;
			}
			if (smax + delta > hi + 1 && smin + delta - 7 >= lo - 2)
				delta -= 7;
			else if (smin + delta < lo - 1 && smax + delta + 7 <= hi + 2)
				delta += 7;
		}
		int half = sa + (sb - sa) / 2;
		for (int i = a; i < b; i++) {
			int rel = start[i] - j * sec;
			int si = -1;
			for (int q = sa; q < sb; q++)
				if (start[q] - src * sec == rel)
					si = q;
			if (si < 0 || (op == 3 && si >= half)) {
				compose(i, i + 1, 0.f);
				continue;
			}
			int d = deg[si] + delta;
			if (op == 2)
				d = ds + delta - (deg[si] - ds);
			if (strongAt(start[i]) && !appog[si] && !inMask(k, chordAt(start[i]), d)) {
				for (int r = 1; r <= 2; r++) {
					if (inMask(k, chordAt(start[i]), d + r)) {
						d += r;
						break;
					}
					if (inMask(k, chordAt(start[i]), d - r)) {
						d -= r;
						break;
					}
				}
			}
			deg[i] = d;
			appog[i] = appog[si] && i + 1 < b;
			if (appog[i] && i + 1 < b)
				forced[i + 1] = -1000;  // its resolution is copied as well
		}
	}
	// Techno: the motif keeps to a few pitches (the nearest of the first ones).
	if (v.pitches > 0) {
		int pool[8], np = 0;
		for (int i = 0; i < n && np < v.pitches; i++) {
			bool seen = false;
			for (int q = 0; q < np; q++)
				seen = seen || pool[q] == deg[i];
			if (!seen)
				pool[np++] = deg[i];
		}
		for (int i = 0; i + 1 < n; i++) {
			int best = pool[0];
			for (int q = 1; q < np; q++)
				if (std::abs(pool[q] - deg[i]) < std::abs(best - deg[i]))
					best = pool[q];
			if (!strongAt(start[i]) || inMask(k, chordAt(start[i]), best))
				deg[i] = best;
		}
	}

	// The range, last: a note that strayed an octave too far comes back.
	for (int i = 0; i < n; i++) {
		while (deg[i] > hi + 2)
			deg[i] -= 7;
		while (deg[i] < lo - 2)
			deg[i] += 7;
	}
	// A leap is answered: the note after it steps back the other way (a beat's
	// note to a chord tone that does, when one is near).
	if (v.leap < 0.9f)
		for (int i = 2; i < n; i++) {
			int iv = deg[i - 1] - deg[i - 2], nx = deg[i] - deg[i - 1];
			if (std::abs(iv) <= 2 || (nx != 0 && (nx > 0) != (iv > 0) && std::abs(nx) <= 2) || appog[i - 1])
				continue;
			int dir = iv > 0 ? -1 : 1;
			if (!strongAt(start[i]))
				deg[i] = deg[i - 1] + dir;
			else
				for (int r = 1; r <= 2; r++)
					if (inMask(k, chordAt(start[i]), deg[i - 1] + dir * r)) {
						deg[i] = deg[i - 1] + dir * r;
						break;
					}
		}
	// The question: the last note of the second section, on a beat, a stable
	// note that is not the tonic (open).
	{
		int last = secFirst[2] - 1;
		if (last >= secFirst[1] && last >= 0) {
			uint16_t m = chordAt(start[last]);
			int d = deg[last];
			if (!inMask(k, m, d) || k.pc(k.pitch(d)) == k.pc(k.root)) {
				for (int r = 1; r <= 3; r++) {
					int up = d + r, dn = d - r;
					if (inMask(k, m, dn) && k.pc(k.pitch(dn)) != k.pc(k.root)) {
						d = dn;
						break;
					}
					if (inMask(k, m, up) && k.pc(k.pitch(up)) != k.pc(k.root)) {
						d = up;
						break;
					}
				}
				deg[last] = d;
				appog[last] = false;
			}
		}
	}
	// The answer: the cadence note, the tonic when the last chord has it (else
	// the chord's root), the nearest to the line; the note before a step away.
	{
		int c = n - 1;
		uint16_t m = chordAt(start[c]);
		int tonicPc = k.pc(k.root);
		int want = (m >> tonicPc) & 1u ? tonicPc : (plan.beats ? plan.rootAt(start[c] / S) : tonicPc);
		int prev = c > 0 ? deg[c - 1] : deg[c];
		int best = deg[c], bestD = 1000;
		for (int d = lo - 3; d <= hi; d++)
			if (k.pc(k.pitch(d)) == want && std::abs(d - prev) + (d > v.centre + 1 ? 2 : 0) < bestD) {
				bestD = std::abs(d - prev) + (d > v.centre + 1 ? 2 : 0);
				best = d;
			}
		deg[c] = best;
		appog[c] = false;
		if (c > 0 && std::abs(deg[c - 1] - best) > 2) {
			deg[c - 1] = best + (deg[c - 1] > best ? 1 : -1);
			appog[c - 1] = false;
			// The note before it, a step again when it leapt.
			if (c > 1 && std::abs(deg[c - 2] - deg[c - 1]) > 3 && !strongAt(start[c - 2]))
				deg[c - 2] = deg[c - 1] + (deg[c - 2] > deg[c - 1] ? 1 : -1);
		}
	}
	// (lot2012 schant) The roll's octave jumps: an off-beat note an octave up (down from the top
	// of the range), never the last two (the cadence and its step).
	if (v.octJump > 0.f) {
		Rng ro(hash(seed, 0x0C7Au));
		for (int i = 1; i + 2 < n; i++)
			if (!strongAt(start[i]) && !appog[i] && ro.chance(v.octJump))
				deg[i] += deg[i] + 7 > hi + 4 ? -7 : 7;
	}
	// --- lengths, velocities, timing, slides, ornaments ------------------------------------------
	out.count = static_cast<uint8_t>(n);
	const int halfStep = out.stepTicks() / 2;
	for (int i = 0; i < n; i++) {
		Note& nn = out.n[i];
		int s = start[i];
		int next = i + 1 < n ? start[i + 1] : len;
		int gap = next - s;
		float leg = v.legato;
		bool breathAfter = i + 1 < n && secOf(next) != secOf(s) && gap > breath;
		int l = static_cast<int>(std::lround(static_cast<float>(gap) * leg));
		if (breathAfter)
			l = gap - breath / 2;
		if (i == n - 1)
			l = len - s;  // the cadence, held
		nn.start = static_cast<uint8_t>(s);
		nn.len = static_cast<uint8_t>(l < 1 ? 1 : (l > 64 ? 64 : l));
		nn.degree = static_cast<int8_t>(deg[i]);
		nn.chroma = 0;
		const bool chromatic = v.chroma > 0.f && i > 0 && i + 1 < n && chromaNote(nn, k, v, deg[i + 1], start[i + 1] - s, S, strongAt(s),
		                                                                          strongAt(start[i + 1]), appog[i], rng);
		float vel = strongAt(s) ? v.velStrong : v.velWeak;
		if (chromatic && !appog[i])
			vel -= 6.f;  // (lot2012 schant) an approach, lighter than the note it leads to
		if (s % bar == 0)
			vel += 6.f;
		if (v.roll > 0.f && !strongAt(s) && inBeat(s) % 2 == 1)
			vel -= 10.f;  // the ghosts of the roll
		if (appog[i])
			vel += 8.f;
		else if (i > 0 && appog[i - 1])
			vel -= 10.f;
		vel += 8.f * write::shape(CT_ARCH, static_cast<float>(s) / static_cast<float>(len)) - 4.f;
		vel += (rng.uniform() - 0.5f) * 10.f;
		if (i == n - 1)
			vel = static_cast<float>(v.velStrong);
		nn.vel = static_cast<uint8_t>(vel < 30.f ? 30 : (vel > 127.f ? 127 : static_cast<int>(vel)));
		int micro = 0;
		if (!tern && S % 2 == 0 && s % 2 == 1)  // (lot2012 mesure) a 6/8 swings already
			micro = static_cast<int>(std::lround(v.swing * static_cast<float>(halfStep)));
		micro += static_cast<int>(std::lround(v.lazy));
		nn.micro = static_cast<int8_t>(micro > halfStep ? halfStep : micro);
		nn.slide = i + 1 < n && nn.len == gap && std::abs(deg[i + 1] - deg[i]) <= 1 && deg[i + 1] != deg[i] && rng.chance(v.slide) ? 1 : 0;
		nn.orn = i + 1 < n && nn.len >= 2 * S && v.ornKind != OrnNone && rng.chance(v.orn) ? v.ornKind : static_cast<uint8_t>(OrnNone);
	}
	// (lot 0812B, C6) THE LOOP: the riff styles play bar 1 again in bars 2 and 3
	// while the chords under them are the same (bar 3 not always, by Variation),
	// and in the first half of bar 4; its second half keeps the turn and the cadence.
	if ((v.loop >= 0 ? v.loop > 0 : loopStyle(st)) && sec >= S && sec % S == 0 && n > 0) {  // (lot2012 schant) a sub-genre's own
		auto sameChords = [&](int j) {
			for (int b = 0; b < sec / S; b++)
				if (plan.at(b) != plan.at(j * sec / S + b))
					return false;
			return true;
		};
		Rng rl(hash(seed, 0x100Bu));
		const bool copy[4] = {false, sameChords(1), sameChords(2) && !rl.chance(0.5f * var), sameChords(3)};
		Note tmp[kMaxNotes];
		int m = 0;
		for (int j = 0; j < 4; j++) {
			int mid = j == 3 ? 3 * sec + sec / 2 : (j + 1) * sec;
			if (j == 3 && n >= 2 && out.n[n - 2].start >= 3 * sec && out.n[n - 2].start < mid)
				mid = out.n[n - 2].start;  // the note that steps into the cadence stays the writer's
			const int a = j * sec;
			if (copy[j])
				for (int i = 0; i < n && m < kMaxNotes; i++)
					if (out.n[i].start < mid - a) {
						tmp[m] = out.n[i];
						tmp[m].start = static_cast<uint8_t>(out.n[i].start + a);
						m++;
					}
			for (int i = 0; i < n && m < kMaxNotes; i++) {
				int s0 = out.n[i].start;
				if (s0 >= a && s0 < a + sec && (!copy[j] || s0 >= mid))
					tmp[m++] = out.n[i];
			}
		}
		for (int i = 0; i < m; i++) {
			int next = i + 1 < m ? tmp[i + 1].start : len;
			if (tmp[i].start + tmp[i].len > next)
				tmp[i].len = static_cast<uint8_t>(next - tmp[i].start < 1 ? 1 : next - tmp[i].start);
			if (i + 1 < m && tmp[i].len < next - tmp[i].start)
				tmp[i].slide = 0;  // a slide needs the note right after it
			out.n[i] = tmp[i];
		}
		n = m;
		out.count = static_cast<uint8_t>(n);
	}
	// (lot 0812B, C6) A Length that is not a whole of four sections: cut.
	if (lenSteps > 0 && lenSteps < len) {
		int m = 0;
		for (int i = 0; i < n; i++)
			if (out.n[i].start < lenSteps) {
				out.n[m] = out.n[i];
				if (out.n[m].start + out.n[m].len > lenSteps)
					out.n[m].len = static_cast<uint8_t>(lenSteps - out.n[m].start);
				m++;
			}
		out.count = static_cast<uint8_t>(m);
		out.length = static_cast<uint8_t>(lenSteps);
	}
	out.fit();
	resolveChroma(out, k);  // (lot2012 schant) a chromatic note the loop or the cut left alone: back in the scale
	return out.count > 0;
}

/// GEN as CHANT calls it: the chords (planFor), then the writer.
inline bool genMelody(Phrase& out, const Key& k, const Harmony& h, int st, uint32_t seed, float variation, float density,
                      const HarmonyMemory* mem = nullptr, int64_t beat0 = 0, int div = -1, int lenSteps = 0) {
	ChordPlan plan;
	// (lot2012 chant, B) the chords of the bars a style of eighths writes in sixteenths (writeMelody)
	const bool sixteenths = writesSixteenths(voiceFor(st, seed), st, div, lenSteps, density);
	planFor(k, h, mem, beat0, st, seed, plan, sixteenths ? 1 : div, lenSteps);  // (lot 0812B) the phrase's own shape when asked
	return writeMelody(out, k, plan, st, seed, variation, density, div, lenSteps);
}

// --- (lot2012 chant3) the instrument GEN writes for ---------------------------------------------
// FICHE_son point 8: sax, trumpet, vibraphone drawn by GEN in JAZZ (and FUNK, LO-FI). CHANT's
// melody is one voice and CHANT does not choose its guest's sound (CANOPEE does, its own GEN):
// GEN draws the instrument from the seed and writes the phrase as that instrument plays it.
// A wind (sax, trumpet): breaths (a rest of half a beat at least after a breath), no note longer
// than a breath allows, the instrument's register. Mallets (vibraphone): short strokes, no slur,
// its register. The other styles: nothing drawn, the phrase as written.
enum GenInstr { GI_NONE, GI_SAX, GI_TRUMPET, GI_VIBES, GenInstrs };
constexpr const char* kGenInstrNames[GenInstrs] = {"", "SAX", "TRUMPET", "VIBES"};
/// The instrument GEN draws for style `st` and seed `seed` (GI_NONE: a style without one).
inline int genInstrument(int st, uint32_t seed) {
	const char* n = style(st).name;
	const uint32_t r = hash(seed, 0x5A7B0E5u) % 6u;
	if (!std::strcmp(n, "JAZZ"))
		return r < 2 ? GI_SAX : (r < 4 ? GI_TRUMPET : GI_VIBES);
	if (!std::strcmp(n, "FUNK"))
		return r < 3 ? GI_SAX : GI_TRUMPET;
	if (!std::strcmp(n, "LO-FI"))
		return r < 3 ? GI_SAX : GI_VIBES;
	if (!std::strcmp(n, "SWING"))  // (lot2012 schant) the 30s horns
		return r < 3 ? GI_TRUMPET : GI_SAX;
	return GI_NONE;
}
struct InstrShape {
	int lo, hi;           // the register, semitones from C4 at Octave 0 (concert pitch)
	int noteBeats4;       // the longest note, in quarters of a beat
	int breathBeats4;     // the longest stretch played without a rest, in quarters of a beat
	int restBeats4;       // the shortest breath, in quarters of a beat
	bool slur;            // slides kept
};
/// Tenor sax C3-C5 (its warm octaves), trumpet G3-F5, vibraphone G3-C6 (F3-F6 the bars).
constexpr InstrShape kInstrShape[GenInstrs] = {
	{-36, 36, 0, 0, 0, true},
	{-12, 12, 12, 32, 2, true},
	{-5, 17, 8, 24, 2, true},
	{-5, 24, 4, 0, 0, false},
};
/// The phrase GEN wrote, played as instrument `in` would (GI_NONE: untouched).
inline void instrumentPhrase(Phrase& ph, const Key& k, int in) {
	if (in <= GI_NONE || in >= GenInstrs || !ph.count)
		return;
	const InstrShape& s = kInstrShape[in];
	ph.sort();
	const int spb = write::stepsPerBeat(ph.div);
	auto steps4 = [&](int q) { return (q * spb + 3) / 4 < 1 ? 1 : (q * spb + 3) / 4; };
	const int noteMax = steps4(s.noteBeats4);
	for (int i = 0; i < ph.count; i++) {
		Note& n = ph.n[i];
		// the register: an octave (seven degrees) at a time
		for (int g = 0; g < 8 && k.pitch(n.degree, n.chroma) > s.hi; g++)
			n.degree = static_cast<int8_t>(n.degree - 7);
		for (int g = 0; g < 8 && k.pitch(n.degree, n.chroma) < s.lo; g++)
			n.degree = static_cast<int8_t>(n.degree + 7);
		if (n.len > noteMax)
			n.len = static_cast<uint8_t>(noteMax);
		if (!s.slur)
			n.slide = 0;
	}
	if (s.breathBeats4 <= 0)
		return;
	// the breaths: a stretch played without a rest is at most a breath long; the note that
	// would carry it past is shortened to leave the rest before the next (or dropped)
	const int breath = steps4(s.breathBeats4), rest = steps4(s.restBeats4);
	int from = ph.n[0].start;
	for (int i = 1; i < ph.count; i++) {
		Note& prev = ph.n[i - 1];
		const int gap = ph.n[i].start - (prev.start + prev.len);
		if (gap >= rest) {
			from = ph.n[i].start;
			continue;
		}
		if (ph.n[i].start + ph.n[i].len - from <= breath)
			continue;
		const int room = ph.n[i].start - prev.start - rest;  // what prev may keep
		if (room >= 1) {
			prev.len = static_cast<uint8_t>(room);
			prev.slide = 0;
			from = ph.n[i].start;
		}
		else if (ph.count > 1) {
			ph.remove(i);  // no room for the breath before it: it is the breath
			i--;
		}
	}
	// the phrase comes round: a breath before its first note again
	Note& last = ph.n[ph.count - 1];
	const int round = ph.length - (last.start + last.len) + ph.n[0].start;
	if (round < rest && last.len - (rest - round) >= 1) {
		last.len = static_cast<uint8_t>(last.len - (rest - round));
		last.slide = 0;
	}
}

// MUTATE that keeps the form: mutateMotif (ChantPhrase.hpp, before mutate()).

// --- the counter-melody's ANSWER ------------------------------------------------------------
// (lot 0612, answer) Its settings (SOURCE 3/3 ANSWER, ChantCore.hpp): what it
// plays in a silence (ECHO what was heard, as before; PHRASE a little phrase
// of its own; TONIC home by step), the interval from the melody, how far back
// the echo goes, the shortest silence it answers, the chance it answers one.
// Their defaults are ANSWER as it was (the same notes, to the step).

enum AnswerKind { ANS_ECHO, ANS_PHRASE, ANS_TONIC, ANS_KINDS };
constexpr const char* kAnswerKindSteps = "ECHO|PHRASE|TONIC";
/// Interval: degrees of the frame added to the note answered (3RD DN: as before).
constexpr int kAnswerIntervals = 11;
constexpr int kAnswerShift[kAnswerIntervals] = {0, -2, 2, -3, 3, -4, 4, -5, 5, -7, 7};
constexpr const char* kAnswerIntervalSteps = "SAME|3RD DN|3RD UP|4TH DN|4TH UP|5TH DN|5TH UP|6TH DN|6TH UP|OCT DN|OCT UP";
/// Delay of the echo: AUTO (as far back as the silence goes, one or two beats:
/// as before), one beat, two beats.
constexpr const char* kAnswerDelaySteps = "AUTO|1 BEAT|2 BEATS";
/// The shortest silence answered: half a beat, a beat (as before), two beats.
constexpr const char* kAnswerGapSteps = "1/2 BEAT|1 BEAT|2 BEATS";

/// How the counter-melody answers (the defaults: as before 2026-12-06).
struct AnswerSet {
	int kind = ANS_ECHO;
	int interval = 1;   // 3RD DN
	int delay = 0;      // AUTO
	int gap = 1;        // a beat
	float prob = 1.f;   // every silence
	uint32_t seed = 0;  // CHANT's seed: PHRASE's notes, the dice of the chance
	uint32_t pass = 0;  // the pass of the phrase: a new throw of the dice each pass
};

namespace detail {
inline int answerShift(int interval) {
	return kAnswerShift[interval < 0 ? 0 : (interval >= kAnswerIntervals ? kAnswerIntervals - 1 : interval)];
}
/// The notes of a PHRASE or TONIC answer: offsets from the start of the
/// silence, lengths, degrees (eight at most).
struct AnswerPlan {
	static constexpr int kMax = 8;
	int count = 0;
	int at[kMax] = {};
	int len[kMax] = {};
	int degree[kMax] = {};
};
/// The degree of the frame nearest `d` that is a note of the chord (the tonic
/// triad without one): `d` itself, else a step below, a step above...; none
/// (a chord outside the mood) = the nearest tonic.
inline int answerStable(int d, const Key& k, const Harmony& h) {
	for (int off : {0, -1, 1, -2, 2, -3, 3})
		if (h.isStable(k, k.pitch(d + off)))
			return d + off;
	return d + 3 - theory::floorMod(d + 3, 7);
}
/// A PHRASE (seeded: the same silence answers the same way while the seed
/// stays) or a TONIC descent in a silence of `gap` steps, from degree `ref`
/// (the note heard last, moved by the interval). The rhythm: half beats (a
/// silence under a beat: its halves), PHRASE three or four notes when there
/// is room, sometimes a longer one; the last note held to the end of the silence.
inline void answerPlan(int kind, int ref, int gap, int beat, uint32_t seed, const Key& k, const Harmony& h, AnswerPlan& out) {
	out.count = 0;
	if (gap < 1)
		return;
	int u = beat / 2 > 0 ? beat / 2 : 1;
	if (gap < 2 * u)
		u = gap / 2 > 0 ? gap / 2 : 1;
	int slots = gap / u;
	slots = slots < 1 ? 1 : (slots > AnswerPlan::kMax ? AnswerPlan::kMax : slots);
	if (kind == ANS_TONIC) {
		// Home: the root of the chord heard (the tonic without one, or when the
		// root is no degree of the mood), the nearest to `ref`, below first.
		int pc = h.hasChord() ? h.f.rootPc : k.pc(k.root);
		int t = -1000;
		for (int dist = 0; dist <= 6 && t < -999; dist++) {
			if (k.pc(k.pitch(ref - dist)) == pc)
				t = ref - dist;
			else if (k.pc(k.pitch(ref + dist)) == pc)
				t = ref + dist;
		}
		if (t < -999)
			t = ref + 3 - theory::floorMod(ref + 3, 7);
		// The path: by step from `ref` to `t` (ref excluded: it was just heard);
		// already home: the step above, then home.
		int path[AnswerPlan::kMax + 8];
		int n = 0;
		if (t == ref) {
			path[n++] = ref + 1;
			path[n++] = t;
		}
		else {
			int dir = t > ref ? 1 : -1;
			for (int d = ref + dir; n < AnswerPlan::kMax + 8; d += dir) {
				path[n++] = d;
				if (d == t)
					break;
			}
		}
		int m = n < slots ? n : slots;  // the end of the path: the notes that fit
		for (int j = 0; j < m; j++) {
			out.at[j] = j * u;
			out.degree[j] = path[n - m + j];
		}
		out.count = m;
	}
	else {
		Rng r(hash(seed, 0xA45u));
		int n = slots < 4 ? slots : 3 + r.below(2);
		n = n > slots ? slots : n;
		int spare = slots - n;
		int pos = 0, d = ref;
		for (int j = 0; j < n; j++) {
			out.at[j] = pos * u;
			pos++;
			if (j + 1 < n && spare > 0 && r.chance(0.35f)) {  // a longer note: the rhythm breathes
				pos++;
				spare--;
			}
			if (j + 1 == n)
				d = answerStable(d, k, h);  // it ends on a note of the chord
			else {
				int step = r.chance(0.7f) ? 1 : 2;
				bool up = r.chance(0.5f);
				if (d + step > ref + 4)
					up = false;
				else if (d - step < ref - 4)
					up = true;
				d += up ? step : -step;
			}
			out.degree[j] = d;
		}
		out.count = n;
	}
	for (int j = 0; j < out.count; j++)
		out.len[j] = (j + 1 < out.count ? out.at[j + 1] : gap) - out.at[j];
}
}  // namespace detail

/// In a silence of the melody (at least `a.gap`: a beat by default), step `s`:
/// what the counter-melody plays there. ECHO: the note of the melody heard
/// before the silence, as far back as the silence goes in (two beats at most;
/// `a.delay` 1 or 2: that many beats), moved by the interval (a third below),
/// softer. PHRASE / TONIC: the notes of answerPlan, from the note heard last.
/// Each silence answers with the chance `a.prob` (a throw of CHANT's seed, the
/// pass and the silence: no rand()). False: nothing here (the melody sounds,
/// the silence is short, the dice said no, or no note starts here).
inline bool answerNote(const Phrase& ph, int s, const AnswerSet& a, const Key& k, const Harmony& h, int& degree, int& lenSteps, int& vel) {
	if (!ph.has() || s < 0 || s >= ph.length || ph.covering(s) >= 0)
		return false;
	int L = ph.length;
	int back = 0;
	while (back < L && ph.covering(((s - back - 1) % L + L) % L) < 0)
		back++;
	int ahead = 0;
	while (ahead < L && ph.covering((s + ahead) % L) < 0)
		ahead++;
	int beat = ph.beatSteps();
	int gap = back + ahead;
	int least = a.gap <= 0 ? (beat / 2 > 0 ? beat / 2 : 1) : (a.gap >= 2 ? 2 * beat : beat);
	if (gap < least || back >= L)
		return false;
	int start = s - back;  // where the silence began (below 0: in the pass before)
	if (a.prob < 1.f) {
		uint32_t pass = start < 0 ? a.pass - 1u : a.pass;
		uint32_t at = static_cast<uint32_t>((start % L + L) % L);
		if (!(hash01(hash(a.seed, 0xA05u), pass * 128u + at) < a.prob))
			return false;
	}
	int shift = detail::answerShift(a.interval);
	if (a.kind == ANS_PHRASE || a.kind == ANS_TONIC) {
		int ref = ph.covering(((start - 1) % L + L) % L);
		if (ref < 0)
			return false;
		detail::AnswerPlan plan;
		uint32_t where = static_cast<uint32_t>((start % L + L) % L);
		detail::answerPlan(a.kind, ph.n[ref].degree + shift, gap, beat, hash(a.seed, 0x5A0u + where), k, h, plan);
		for (int j = 0; j < plan.count; j++)
			if (plan.at[j] == back) {
				degree = plan.degree[j];
				lenSteps = plan.len[j] < ahead ? plan.len[j] : ahead;
				if (lenSteps < 1)
					lenSteps = 1;
				vel = ph.n[ref].vel * 85 / 100;
				return true;
			}
		return false;
	}
	int F;
	if (a.delay == 1 || a.delay == 2)
		F = a.delay * beat;
	else {
		F = gap < 2 * beat ? gap : 2 * beat;
		F = F / beat * beat;
		if (F < beat)  // a silence under a beat (Silence 1/2 BEAT): a beat back
			F = beat;
	}
	if (F <= 0 || back >= F)
		return false;
	int src = ((s - F) % L + L) % L;
	int i = ph.find(src);
	if (i < 0)
		return false;
	degree = ph.n[i].degree + shift;
	int l = ph.n[i].len;
	lenSteps = l < ahead ? l : ahead;
	if (lenSteps < 1)
		lenSteps = 1;
	vel = ph.n[i].vel * 85 / 100;
	return true;
}
/// (lot 0812F gensons) The shortest silence ANSWER answers (a.gap), in steps.
inline int answerLeast(const Phrase& ph, const AnswerSet& a) {
	int beat = ph.beatSteps();
	return a.gap <= 0 ? (beat / 2 > 0 ? beat / 2 : 1) : (a.gap >= 2 ? 2 * beat : beat);
}
/// (lot 0812F gensons) A DENSE phrase: not one silence as long as a.gap in
/// it (around the loop). PSY LEAD and FULL-ON roll on every step; TECHNO,
/// TEKNO, HRDTECHN, TRIBE leave silences of one sixteenth: ANSWER, which
/// plays in the silences, was mute on them (lot 0812B theorie).
inline bool answerDense(const Phrase& ph, const AnswerSet& a) {
	if (!ph.has() || ph.length < 1)
		return false;
	const int L = ph.length, least = answerLeast(ph, a);
	int first = -1;
	for (int s = 0; s < L && first < 0; s++)
		if (ph.covering(s) >= 0)
			first = s;
	if (first < 0)
		return false;  // all silence: the normal way
	int run = 0;
	for (int j = 1; j <= L; j++) {  // from the first note around the loop: a silence that wraps counts whole
		if (ph.covering((first + j) % L) < 0) {
			if (++run >= least)
				return false;
		}
		else
			run = 0;
	}
	return true;
}
/// (lot 0812F gensons) ANSWER on a dense phrase: it answers on the next bar,
/// over the melody, since there is no silence to answer in. The last beat of
/// every second bar (bars 2 and 4; a phrase of one bar: every second pass)
/// is taken as a silence of one beat: ECHO plays the melody of the bar
/// before (moved by the interval), PHRASE / TONIC their notes from the note
/// heard just before that beat. Softer (85 %), the chance as in a silence.
/// The threshold is not lowered: the phrases with a silence answer as before.
inline bool answerDenseNote(const Phrase& ph, int s, const AnswerSet& a, const Key& k, const Harmony& h, int& degree, int& lenSteps, int& vel) {
	if (!ph.has() || s < 0 || s >= ph.length)
		return false;
	// (corr3) A phrase under a bar long answers in its own last beat; the beat is the meter's.
	const int L = ph.length, bar = ph.barSteps() > 0 && ph.barSteps() < L ? ph.barSteps() : L;
	const int half = bar / 2 > 0 ? bar / 2 : 1, beat = ph.beatSteps() < half ? ph.beatSteps() : half;
	const int bars = L / bar > 0 ? L / bar : 1;
	const int b = s / bar;
	const uint32_t barNo = static_cast<uint32_t>(b) + a.pass * static_cast<uint32_t>(bars);
	if (!(barNo & 1u))
		return false;
	const int start = b * bar + bar - beat;  // the last beat of the bar
	if (s < start || start < 0)
		return false;
	const int back = s - start, ahead = start + beat - s;
	if (a.prob < 1.f && !(hash01(hash(a.seed, 0xA05u), a.pass * 128u + static_cast<uint32_t>(start) + 64u) < a.prob))
		return false;
	const int shift = detail::answerShift(a.interval);
	if (a.kind == ANS_PHRASE || a.kind == ANS_TONIC) {
		const int ref = ph.covering(((start - 1) % L + L) % L);
		if (ref < 0)
			return false;
		detail::AnswerPlan plan;
		detail::answerPlan(a.kind, ph.n[ref].degree + shift, beat, beat, hash(a.seed, 0x5A0u + static_cast<uint32_t>(start) + 0x40u), k, h, plan);
		for (int j = 0; j < plan.count; j++)
			if (plan.at[j] == back) {
				degree = plan.degree[j];
				lenSteps = plan.len[j] < ahead ? plan.len[j] : ahead;
				lenSteps = lenSteps < 1 ? 1 : lenSteps;
				vel = ph.n[ref].vel * 85 / 100;
				return true;
			}
		return false;
	}
	const int i = ph.find(((s - bar) % L + L) % L);  // ECHO: a bar back
	if (i < 0)
		return false;
	degree = ph.n[i].degree + shift;
	lenSteps = ph.n[i].len < ahead ? ph.n[i].len : ahead;
	lenSteps = lenSteps < 1 ? 1 : lenSteps;
	vel = ph.n[i].vel * 85 / 100;
	return true;
}
/// ANSWER as it was (2026-11-17): its settings at their defaults.
inline bool answerNote(const Phrase& ph, int s, int& degree, int& lenSteps, int& vel) {
	return answerNote(ph, s, AnswerSet(), Key(), Harmony(), degree, lenSteps, vel);
}

// --- what a phrase is, measured (the tests, the renders) --------------------------------------

struct MelodyStats {
	int notes = 0;
	int strong = 0, strongChord = 0;  // notes on a beat, of them on a chord tone
	int moves = 0, conjunct = 0, leaps = 0, leapsBack = 0;  // intervals: <= 1 degree, > 2 (fourth or more), followed by a step back
	int outOfScale = 0;
	int lo = 0, hi = 0;
	float perBar = 0.f;
	bool endsStable = false, endsLong = false, endsByStep = false;
	int motifRepeats = 0;  // sections whose rhythm is the first's
	float motifMatch = 0.f;  // of them, the share of intervals going the same way as the first's (the contour)
	float motifExact = 0.f;  // the share of intervals exactly the same
	int silentSteps = 0;
};
inline MelodyStats measure(const Phrase& ph, const Key& k, const ChordPlan& plan) {
	MelodyStats m;
	m.notes = ph.count;
	if (!ph.count)
		return m;
	int S = 24 / ph.stepTicks() > 0 ? 24 / ph.stepTicks() : 1;
	m.lo = m.hi = ph.n[0].degree;
	for (int i = 0; i < ph.count; i++) {
		const Note& n = ph.n[i];
		int p = k.pitch(n.degree, n.chroma);
		if (!k.inScale(p))
			m.outOfScale++;
		m.lo = n.degree < m.lo ? n.degree : m.lo;
		m.hi = n.degree > m.hi ? n.degree : m.hi;
		if (n.start % S == 0) {
			m.strong++;
			uint16_t mask = plan.at(n.start / S);
			if ((mask >> k.pc(p)) & 1u)
				m.strongChord++;
		}
		if (i > 0) {
			int iv = n.degree - ph.n[i - 1].degree;
			m.moves++;
			if (std::abs(iv) <= 1)
				m.conjunct++;
			if (std::abs(iv) > 2) {
				m.leaps++;
				if (i + 1 < ph.count) {
					int nx = ph.n[i + 1].degree - n.degree;
					if (std::abs(nx) <= 2 && (nx == 0 || (nx > 0) != (iv > 0)))
						m.leapsBack++;
				}
				else
					m.leapsBack++;
			}
		}
	}
	for (int s = 0; s < ph.length; s++)
		m.silentSteps += ph.covering(s) < 0;
	float bars = static_cast<float>(ph.length) / static_cast<float>(ph.barSteps() > 0 ? ph.barSteps() : 16);
	m.perBar = bars > 0.f ? static_cast<float>(ph.count) / bars : 0.f;
	const Note& last = ph.n[ph.count - 1];
	int lp = k.pitch(last.degree, last.chroma);
	m.endsStable = ((plan.at(last.start / S) >> k.pc(lp)) & 1u) || k.pc(lp) == k.pc(k.root);
	m.endsLong = last.len >= S * 2 || last.start + last.len >= ph.length;
	m.endsByStep = ph.count < 2 || std::abs(last.degree - ph.n[ph.count - 2].degree) <= 2;
	if (ph.length % 4 == 0) {
		// The sections that repeat the first one's rhythm (three quarters of its
		// notes at the same places), and how their intervals compare, pair by
		// pair of notes found at the same places.
		int sec = ph.length / 4;
		int at0[kMaxSteps];
		for (int s = 0; s < sec; s++)
			at0[s] = -1;
		int nf = 0;
		const int half = sec / 2 > 0 ? sec / 2 : sec;  // the motif's first statement (a breath or a cadence may end a section)
		for (int i = 0; i < ph.count && ph.n[i].start < half; i++) {
			at0[ph.n[i].start] = i;
			nf++;
		}
		int same = 0, exact = 0, tot = 0;
		for (int j = 1; j < 4 && nf > 0; j++) {
			int atj[kMaxSteps];
			for (int s = 0; s < sec; s++)
				atj[s] = -1;
			int hit = 0;
			for (int i = 0; i < ph.count; i++)
				if (ph.n[i].start >= j * sec && ph.n[i].start < j * sec + half) {
					atj[ph.n[i].start - j * sec] = i;
					hit += at0[ph.n[i].start - j * sec] >= 0;
				}
			if (hit * 4 < nf * 3)
				continue;
			m.motifRepeats++;
			int p0 = -1, pj = -1;
			for (int s = 0; s < sec; s++) {
				if (at0[s] < 0)
					continue;
				if (atj[s] >= 0 && p0 >= 0 && pj >= 0) {
					tot++;
					int a = ph.n[atj[s]].degree - ph.n[pj].degree, b = ph.n[at0[s]].degree - ph.n[p0].degree;
					same += (a > 0) == (b > 0) && (a < 0) == (b < 0);
					exact += a == b;
				}
				p0 = at0[s];
				pj = atj[s];
			}
		}
		m.motifMatch = tot > 0 ? static_cast<float>(same) / static_cast<float>(tot) : (m.motifRepeats ? 1.f : 0.f);
		m.motifExact = tot > 0 ? static_cast<float>(exact) / static_cast<float>(tot) : (m.motifRepeats ? 1.f : 0.f);
	}
	return m;
}

}  // namespace chant
