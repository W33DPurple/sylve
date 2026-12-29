#pragma once
// CANOPÉE — a line per layer, GEN and MUTATE (2026-11-03). Pure C++17, fixed
// arrays, nothing allocated (tests/test_canopee_lines.cpp).
//
// A LINE PER LAYER (as RACINE's DUO, a setting of the scene, off by default =
// as before): LOWER plays a line of its own (Canopee::seqLo: its notes or
// chords, its own length; the step and the gate are the sequence's), UPPER
// keeps the sequence of before. Off: one sequence for both layers, exactly as
// it was.
//
// GEN (Shift + New, let go; with a pad of the bottom row: that style): a
// chord progression of the style, in Core's mood, voice led as Push Chords
// leads its chords (theory::voiceLead inside theory::Register, the chain of
// chordsgen::Voicing), its rhythm from the style (held pads, offbeat stabs, a
// trance gate...); the step rate and the length come from the style too (a
// whole progression in 32 steps). With a line per layer, LOWER gets a bass
// line (root, octave, fifth on the figures of the style: the rolling bass of
// forest, the offbeat of trance, the long notes of dub...) or an arpeggio of
// the chord that sounds above it.
//
// MUTATE (New), anchored (the law of the house, nuit/decision_mutate.txt):
// the line as it was before the first MUTATE (or as GEN / the hand / a load
// last wrote it) is the ANCHOR; each MUTATE is a fresh variation of the anchor
// at the distance of Mutate, never of the variation before; Delete + New =
// back to the anchor. "Written by the hand" needs no hook in every edit: the
// anchor remembers the hash of what MUTATE last wrote (LineAnchor::out); a line
// that is not that any more was written since, and becomes the anchor at the
// next press. What MUTATE moves on the chords: inversions and the spread of the
// voicing, the rhythm (hits moved, added, taken away), the chords themselves
// (a neighbour that shares two notes, the dominant) and passing chords at the
// end of a chord, a fill on the last bar; the first chord (the idea) is the
// last to change. On the LOWER line: octaves and fifths, the rhythm, a fill.
// Typed (Shift + New + a pad of row 2): CHORDS, RHYTHM, VOICING, FILL.
//
// (2026-12-10) MELODIES: S1 Line = MELODY makes GEN write a melody on SON 1's
// line instead of chords (genMelody: degrees of the scale, the rhythm of the
// style's arpeggio thinned by Density, a motif A B A C over the bars, chord
// notes on the strong beats); Lines = +MELO gives SON 2 a melody of its own
// over (or under) SON 1's line. MUTATE of a melodic line: mutateMelody.
#include "Arp.hpp"
#include "Json.hpp"
#include "StylePool.hpp"  // (lot2012 scanopee) what each style draws from
#include "../../theory/Theory.hpp"
#include "../../core/ChordRoot.hpp"  // (lot 0812B) rootOfMask
#include "../../core/DriftLeash.hpp"  // (2026-12-10) the leash of DRIFT
#include "../../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE
#include "../../core/MeterGen.hpp"  // (lot2012 mesure2b) the lines in the rack's meter

#include <cstdint>
#include <cstring>
#include <string>

namespace canopee {

// --- the styles of GEN ---------------------------------------------------------------
// (2026-11-23, v2 styles melo) A second page of eight after the eight of before
// (their numbers stay: a patch saved before reads the same style): the free
// party (TRIBE, TEKNO, HARDTEK), the hard ones (HARDTECHNO, HARDCORE) and the
// psy that was missing (FULL-ON, DARKPSY, HI-TECH). Shift + New + arrows.
enum GenStyle { GS_PSYCHILL, GS_FOREST, GS_DUB, GS_AMBIENT, GS_TRANCE, GS_GOA, GS_DOWNTEMPO, GS_PROG,
                GS_TRIBE, GS_TEKNO, GS_HARDTEK, GS_HARDTECHNO, GS_HARDCORE, GS_FULLON, GS_DARKPSY, GS_HITECH,
                GS_MENTAL, GS_ACIDCORE,  // (lot 0812F gensons) the rack's acid of the free party, at the end
                GS_TECHNO, GS_FREE,      // (lot 1212 styles) the techno it lacked (TEKNO stood in), FREE: no frame
                // (corr melodie, M6) the genres of the rack it lacked, at the end (a patch reads the same numbers)
                GS_HOUSE, GS_FUNK, GS_DISCO, GS_JAZZ, GS_SWING, GS_LOFI, GS_CLASSIC, GS_WORLD, GS_AFRO,
                GS_DNB, GS_BREAKS,  // (corr2 melodie, M15) the rack's DNB (liquid) and BREAKS, at the end
                GS_COUNT };
constexpr int kGenStylesOld = 8;  // the eight of before
constexpr const char* kGenStyleNames[GS_COUNT] = {"PSYCHILL", "FOREST", "DUB", "AMBIENT", "TRANCE", "GOA", "DOWNTMPO", "PROG",
                                                  "TRIBE", "TEKNO", "HARDTEK", "HRDTECHN", "HARDCORE", "FULL-ON", "DARKPSY", "HI-TECH",
                                                  "MENTAL", "ACIDCORE", "TECHNO", "FREE",
                                                  "HOUSE", "FUNK", "DISCO", "JAZZ", "SWING", "LOFI", "CLASSIC", "WORLD", "AFRO",  // (corr melodie, M6)
                                                  "DNB", "BREAKS"};  // (corr2 melodie, M15)
/// (v2 styles melo) The styles that want a hard drive on the sound GEN draws
/// (the insert CLIP, core/Drive.hpp's hard curves).
constexpr bool genStyleHard(int s) { return (s >= GS_TRIBE && s <= GS_HARDCORE) || s == GS_MENTAL || s == GS_ACIDCORE; }  // (lot 0812F gensons)

/// What the LOWER line is (Lines setting, PAS 1/2 encoder 5): none (one line
/// for both layers, as before), a bass line, an arpeggio, (2026-12-10) a
/// melody of its own (at the end: the patches of before read the same kinds).
enum LineKind { LN_ONE, LN_BASS, LN_ARP, LN_MELO, LN_COUNT };
constexpr const char* kLineKindNames[LN_COUNT] = {"1 LINE", "+BASS", "+ARP", "+MELO"};
/// (2026-12-10) What GEN writes on SON 1's line (S1 Line, PAS 1/6 encoder 7):
/// chords (as before) or a melody, one note at a time.
/// (lot1512 liste) CH+MEL: two lines on SON 1's sound (one engine, its voices shared):
/// the sequence = the CHORDS (held), Canopee::seqMel = the MELODY (its own steps,
/// LENGTH, VEL, locks; the step, the gate and Play are the sequence's). GEN writes the
/// melody over the chords (genMelodyOver). At the end: a patch of before reads the same.
enum UpKind { UP_CHORDS, UP_MELO, UP_BOTH, UP_COUNT };
constexpr const char* kUpKindNames[UP_COUNT] = {"CHORDS", "MELODY", "CH+MEL"};

/// The kinds of MUTATE: New = all of them; Shift + New + a pad of row 2 = one
/// (columns 1-4: CHORDS, RHYTHM, VOICING, FILL, as RACINE's NOTES, RHYTHM,
/// ACCENTS, FILL).
enum MutKind { MUT_ALL, MUT_CHORDS, MUT_RHYTHM, MUT_VOICING, MUT_FILL, MUT_COUNT };
constexpr const char* kMutKindNames[MUT_COUNT] = {"ALL", "CHORDS", "RHYTHM", "VOICING", "FILL"};
/// The pad column (row 2) of each typed kind, and back.
constexpr int kMutPadKinds = 4;
constexpr int mutKindOfColumn(int col) { return col >= 0 && col < kMutPadKinds ? MUT_CHORDS + col : -1; }

/// A style: the rate of its steps, how long a chord lasts, its progressions
/// (scale degrees, 0 = I), where the chords hit, how they ring, their colours,
/// the figures of its bass ('r' root, 'o' octave, 'f' fifth, '.' rest) and of
/// its arpeggio ('x' a note), a bar each (16 steps at 1/16, 8 at 1/8).
struct GenStyleDef {
	uint8_t rate;            // kRateNames: 1 = 1/8, 3 = 1/16
	uint8_t chordSteps;      // a chord lasts that many steps
	int8_t prog[5][4];       // up to four chords (32 / chordSteps of them play)
	const char* hits[2];     // over chordSteps: 'x' = the chord struck
	uint8_t gate;            // percent of a step; 0 = held up to the next hit (ties)
	uint8_t flavor[4];       // theory::ChordFlavor, the plainest first
	const char* bass[2];     // a bar
	uint8_t bassGate;
	const char* arp;         // a bar
	// (corr melodie, M3) the chords of the progressions that are dominants (bit p * 4 + k:
	// chord k of progression p): a 7th of major third and minor 7th whatever the scale
	// (V7 in the natural minor, V/V, V/ii); 0 = none, as before.
	uint32_t dom;
};
inline const GenStyleDef& genStyle(int s) {
	using F = theory::ChordFlavor;
	constexpr uint8_t B = static_cast<uint8_t>(F::Basic), W = static_cast<uint8_t>(F::Wide), S7 = static_cast<uint8_t>(F::Seventh),
	                  S9 = static_cast<uint8_t>(F::Ninth), SU = static_cast<uint8_t>(F::Sus), SP = static_cast<uint8_t>(F::Sparse),
	                  LO = static_cast<uint8_t>(F::Low);
	// (corr melodie, M3) the colours of jazz (Theory.hpp, after the eight)
	constexpr uint8_t X6 = static_cast<uint8_t>(F::Sixth), X69 = static_cast<uint8_t>(F::SixNine), X13 = static_cast<uint8_t>(F::Thirteenth),
	                  XM6 = static_cast<uint8_t>(F::MinorSixth);
	auto dm = [](int p, int k) constexpr { return 1u << (p * 4 + k); };
	static const GenStyleDef kStyles[GS_COUNT] = {
		// PSYCHILL: a chord a bar, held, struck again late in the bar; 8ths.
		{1, 8, {{0, 5, 6, 0}, {0, 3, 6, 5}, {0, 5, 3, 4}, {5, 6, 0, 0}, {0, 6, 5, 6}}, {"x.......", "x.....x."}, 0, {B, S7, S9, SU},
		 {"r.r.rf.o", "r..r..f."}, 70, "xxxxxxxx"},
		// FOREST: two dark chords, short stabs off the kick; the rolling bass.
		{3, 16, {{0, 1, 0, 1}, {0, 5, 0, 5}, {0, 6, 0, 6}, {0, 3, 0, 3}, {0, 0, 0, 0}}, {"..x...x...x..x..", "..x..x....x...x."}, 30, {B, SP, SU, LO},
		 {".rrr.rrr.rrr.rrr", ".rro.rrr.rro.rrf"}, 55, "xxxxxxxxxxxxxxxx"},
		// DUB: the skank on the offbeats, minor sevenths; long low notes.
		{3, 16, {{0, 3, 0, 3}, {0, 6, 0, 6}, {0, 4, 0, 4}, {3, 0, 3, 0}, {0, 0, 0, 0}}, {"..x...x...x...x.", "..x...x...x..xx."}, 25, {S7, S9, B, SU},
		 {"r......r..f.....", "r.....r...o..r.."}, 90, "x.x.x.x.x.x.x.x."},
		// AMBIENT: two chords of two bars, held; a slow arpeggio.
		{1, 16, {{0, 5, 0, 5}, {0, 3, 0, 3}, {5, 3, 5, 3}, {0, 4, 0, 4}, {3, 0, 3, 0}}, {"x...............", "x.......x......."}, 0, {S9, SU, W, S7},
		 {"r.......", "r...f..."}, 95, "xxxxxxxx"},
		// TRANCE: four chords of half a bar, the gate; the offbeat bass.
		{3, 8, {{0, 5, 2, 6}, {5, 6, 0, 0}, {0, 6, 5, 6}, {0, 3, 5, 4}, {5, 3, 0, 6}}, {"x.xx.xx.", "..x...x."}, 40, {B, SU, S7, W},
		 {"..r...r...r...r.", "..r...o...r...f."}, 50, "xxxxxxxxxxxxxxxx"},
		// GOA: two chords of a bar, the bII of phrygian, sixteenths; octaves in the bass.
		{3, 16, {{0, 1, 0, 1}, {0, 6, 0, 6}, {0, 5, 0, 5}, {0, 0, 0, 0}, {0, 3, 0, 3}}, {"x..x..x...x..x..", "x.....x.x.....x."}, 35, {SP, B, SU, S7},
		 {".rro.rro.rro.rro", ".rrr.rro.rrr.rrf"}, 55, "xxxxxxxxxxxxxxxx"},
		// DOWNTEMPO: four chords of a bar, 3 + 3 + 2, sevenths and ninths.
		{1, 8, {{0, 3, 6, 5}, {0, 5, 3, 6}, {0, 2, 3, 4}, {3, 4, 0, 0}, {0, 6, 3, 4}}, {"x..x..x.", "x.....x."}, 70, {S7, S9, B, W},
		 {"r..r.f..", "r.....o."}, 80, "x.xxx.xx"},
		// PROG: long suspended chords struck on the offbeat eighths; rolling bass.
		{3, 16, {{0, 5, 0, 5}, {0, 6, 0, 6}, {0, 3, 0, 3}, {5, 6, 5, 6}, {0, 0, 0, 0}}, {"..x...x...x...x.", "x.....x...x....."}, 50, {SU, B, SP, S7},
		 {".rrr.rrr.rrr.rrr", ".rrf.rrr.rro.rrr"}, 55, "x.xxx.xxx.xxx.xx"},
		// --- (v2 styles melo) the second page ---
		// TRIBE: free party, the rave stab on the off-beat eighths, a minor chord
		// that comes back, the bass rolling in sixteenths round one note.
		{3, 16, {{0, 0, 0, 0}, {0, 0, 5, 5}, {0, 6, 0, 6}, {0, 3, 0, 3}, {0, 0, 6, 5}}, {"..x...x...x...x.", "..x...x...x.x.x."}, 40, {B, SP, LO, SU},
		 {"rrrrrrrrrrrrrrrr", "rrorrrorrrorrrfr"}, 45, "xxxxxxxxxxxxxxxx"},
		// TEKNO: the stab of the tekno, on the 3/16 (x..x..x.), a chord a bar,
		// the accent on the off-beat; the bass on the sixteenths, the octave late.
		{3, 16, {{0, 0, 0, 0}, {0, 0, 0, 6}, {0, 5, 0, 5}, {0, 1, 0, 1}, {0, 0, 3, 3}}, {"x..x..x..x..x...", "x..x..x...x..x.x"}, 40, {SP, B, LO, SU},
		 {".rrr.rrr.rro.rrr", ".rrr.ror.rrr.rro"}, 45, "x.x.x.x.x.x.x.x."},
		// HARDTEK: faster and harder, the stab on every off-beat sixteenth of
		// the second half, two chords, the bass hammering the root.
		{3, 16, {{0, 0, 1, 1}, {0, 0, 6, 6}, {0, 0, 0, 0}, {0, 5, 0, 5}, {0, 3, 1, 0}}, {"x.x.x.x...x.x.xx", "x..xx..xx..xx.x."}, 35, {SP, LO, B, SU},
		 {"rrrrrrrrrrrrrrrr", "rrrorrrorrrorrro"}, 40, "xxxxxxxxxxxxxxxx"},
		// HARDTECHNO: one dark chord held under a short stab, hypnotic: the
		// stab on the "and" of each beat, the bass on the off-beat.
		{3, 16, {{0, 0, 0, 0}, {0, 0, 0, 1}, {0, 0, 6, 0}, {0, 0, 0, 0}, {0, 1, 0, 1}}, {"..x...x...x...x.", "..x..xx...x..xx."}, 45, {SP, LO, SU, B},
		 {"..r...r...r...r.", "..r..rr...r..ro."}, 50, "x..x..x..x..x..."},
		// HARDCORE: the hoover chords, half a bar each, struck on the beats and
		// the off-beats, octaves in the bass.
		{3, 8, {{0, 6, 5, 6}, {0, 0, 6, 6}, {0, 5, 6, 0}, {0, 1, 0, 6}, {0, 3, 6, 5}}, {"x.x.x.x.", "x.xxx.xx"}, 35, {B, LO, SP, SU},
		 {"rorororororororo", "rorororoffffoooo"}, 40, "xxxxxxxxxxxxxxxx"},
		// FULL-ON: the gate on the sixteenths over a chord a bar, phrygian; the
		// rolling bass (.rrr).
		{3, 16, {{0, 1, 0, 1}, {0, 0, 6, 5}, {0, 6, 5, 6}, {0, 0, 1, 0}, {0, 3, 6, 0}}, {"x.xx.xx.x.xx.xx.", "xxx.xx.xxx.xx.x."}, 30, {B, SU, SP, S7},
		 {".rrr.rrr.rrr.rrr", ".rrr.rrr.rro.rrf"}, 50, "xxxxxxxxxxxxxxxx"},
		// DARKPSY: two notes a fifth apart, a half step that grinds (bII), rare
		// short stabs off the grid; the bass rolls low.
		{3, 16, {{0, 1, 0, 1}, {0, 0, 1, 1}, {0, 1, 6, 1}, {0, 4, 0, 1}, {1, 0, 1, 0}}, {"...x.....x....x.", "..x..x.....x..x."}, 30, {SP, LO, B, SU},
		 {".rrr.rrr.rrr.rrr", ".rrr.rro.rrr.rrr"}, 40, "x.xx.x.xx.xx.x.x"},
		// HI-TECH: very short stabs, syncopated sixteenths ((v10, pass 2) 11 a bar, 6 to 8 before), the bII; a fast
		// arpeggio of the chord.
		{3, 16, {{0, 1, 0, 6}, {0, 0, 1, 0}, {0, 6, 1, 0}, {0, 5, 1, 6}, {0, 1, 0, 1}}, {"x.xx.xxx.xx.x.xx", "xx.xx.xx.xxx.xx."}, 30, {SP, B, LO, SU},
		 {".rrr.rrr.rrr.rrr", ".rro.rrr.rro.rrr"}, 35, "xxxxxxxxxxxxxxxx"},
		// --- (lot 0812F gensons) the rack's acid of the free party (s_mental: 180-200 BPM) ---
		// MENTAL: hard stabs of a tight minor chord on the 3/16, the bII and the bVII
		// that grind, short; the bass rolling round the root, the octave late.
		{3, 16, {{0, 0, 0, 0}, {0, 0, 1, 0}, {0, 5, 0, 5}, {0, 0, 6, 6}, {0, 1, 0, 6}}, {"x..x..x...x.x...", "x..x..x..x..x.x."}, 25, {B, LO, SP, SU},
		 {".rrr.rro.rrr.rro", "rrrorrrorrrorrro"}, 40, "x.xxx.xxx.xxx.xx"},
		// ACIDCORE: harder: half a bar a chord, struck on every eighth, the bass
		// hammering every sixteenth, the arpeggio on all of them.
		{3, 8, {{0, 1, 0, 1}, {0, 0, 6, 6}, {0, 5, 6, 0}, {0, 1, 6, 0}, {0, 0, 1, 1}}, {"x.x.x.x.", "xx.xx.x."}, 25, {B, LO, SP, SU},
		 {"rrrrrrrrrrrrrrrr", "rrorrrorrrorrrfr"}, 35, "xxxxxxxxxxxxxxxx"},
		// --- (lot 1212 styles) ---
		// TECHNO: the dub techno chord, a minor seventh that comes back, struck
		// off the beat and echoed; the bass on the beats, the arpeggio on the off-beats.
		{3, 16, {{0, 0, 0, 0}, {0, 0, 5, 5}, {0, 3, 0, 3}, {0, 6, 0, 6}, {0, 0, 0, 3}}, {"..x.....x..x....", "..x...x...x..x.."}, 30, {S7, S9, SP, B},
		 {"r...r...r...r...", "r..r..r...r..r.."}, 60, "..x...x...x...x."},
		// FREE: no frame: two chords a bar, progressions with no cadence, hits
		// off any grid; LIBERTE at least 50 % on top (core/Liberty.hpp).
		{3, 8, {{0, 3, 5, 2}, {0, 4, 1, 5}, {0, 6, 2, 4}, {0, 2, 4, 6}, {0, 5, 1, 3}}, {"x..x.x..", "x...xx.x"}, 50, {B, S7, SU, W},
		 {"r..o.f..r.f..o..", "r.f...o..r..f.r."}, 60, "x.xx..x.xx.x..x."},
		// --- (corr melodie, M6) the genres of the rack it lacked (ANALYSE_FINALE genres.md 5.4) ---
		// HOUSE: a 9th / 7th chord a bar, the organ stab on the off-beat eighths; the bass off the kick.
		{3, 16, {{0, 5, 3, 4}, {0, 0, 5, 5}, {1, 4, 0, 0}, {0, 3, 0, 3}, {5, 3, 4, 0}}, {"..x...x...x...x.", "..x..x....x..x.."}, 25, {S9, S7, B, W},
		 {"..r...r...r...r.", "..r..o....r...f."}, 45, "x.x.x.x.x.x.x.x."},
		// FUNK: one chord held two bars (a vamp), 16th stabs, 9ths; the bass on the One, octaves.
		{3, 16, {{0, 0, 0, 0}, {0, 0, 3, 3}, {0, 0, 6, 6}, {0, 3, 0, 3}, {0, 0, 4, 4}}, {"x..x..x.x.x..x..", "x.xx..x..xx.x..."}, 20, {S9, S7, B, SU},
		 {"r..o.r.fr.o..r..", "r.ro..r.o.r..f.r"}, 40, "x.xxx.xxx.xxx.xx"},
		// DISCO: strings held, a stab on the off-beat, I-IV-V; the octave bass.
		{1, 8, {{0, 3, 4, 0}, {0, 5, 3, 4}, {0, 3, 0, 4}, {5, 3, 4, 0}, {0, 6, 5, 4}}, {"x.......", "x...x..."}, 0, {S7, B, W, S9},
		 {"roroo.ro", "rorororo"}, 60, "xxxxxxxx",
		 dm(0, 2) | dm(1, 3) | dm(2, 3) | dm(3, 2) | dm(4, 3)},  // (corr melodie, M3) the V7
		// JAZZ: ii-V-I, two chords a bar, the Charleston (the 1 and the "and" of 2); a walking bass
		// on the quarters (a bar of 8 eighths: the figures of genres.md 5.4 written over the bar).
		{1, 4, {{1, 4, 0, 0}, {1, 4, 0, 5}, {0, 5, 1, 4}, {2, 5, 1, 4}, {3, 6, 2, 5}}, {"x..x", "x.x."}, 60, {S7, S9, X13, X69},
		 {"r.f.r.f.", "r.f.o.f."}, 80, "x.xxx.xx",
		 // (corr melodie, M3) the V of each ii-V-I, the VI7 that leads to ii (V/ii)
		 dm(0, 1) | dm(1, 1) | dm(2, 1) | dm(2, 3) | dm(3, 1) | dm(3, 3) | dm(4, 3)},
		// SWING: brass stabs on the swung "and", I-vi-ii-V in major; the four on the floor's bass.
		{1, 8, {{0, 5, 1, 4}, {0, 3, 4, 0}, {0, 0, 3, 4}, {1, 4, 0, 0}, {0, 5, 3, 4}}, {".x.x.x.x", "x..x.x.."}, 35, {X6, S7, X69, S9},
		 {"r.r.r.r.", "r.f.r.o."}, 60, ".x.x.x.x",
		 dm(0, 1) | dm(0, 3) | dm(1, 2) | dm(2, 3) | dm(3, 1) | dm(4, 3)},  // (corr melodie, M3) V7, VI7 = V/ii
		// LOFI: a 7th / 9th chord a bar, held, struck late; swung eighths; a round bass.
		{1, 8, {{0, 3, 6, 5}, {1, 4, 0, 0}, {0, 5, 3, 4}, {0, 2, 3, 4}, {3, 4, 0, 5}}, {"x.......", "x....x.."}, 0, {S9, S7, X69, XM6},
		 {"r....r..", "r..r..f."}, 85, "x.x.xx.x"},
		// CLASSIC: a Glass ostinato (the arpeggio on every eighth), chords held two bars, the dominant.
		{1, 16, {{0, 3, 4, 0}, {0, 5, 3, 4}, {0, 4, 5, 3}, {5, 3, 0, 4}, {0, 1, 4, 0}}, {"x...............", "x.......x......."}, 0, {B, W, S7, SU},
		 {"r.......", "r...f..."}, 95, "xxxxxxxx",
		 dm(0, 2) | dm(1, 3) | dm(2, 1) | dm(3, 3) | dm(4, 1) | dm(4, 2)},  // (corr melodie, M3) the V7 (major in minor), II7 = V/V
		// WORLD: a drone and the mode: one or two chords, sparse and low; a slow arpeggio.
		{3, 16, {{0, 0, 0, 0}, {0, 1, 0, 1}, {0, 6, 0, 6}, {0, 0, 1, 0}, {0, 3, 0, 3}}, {"x...............", "x.....x........."}, 0, {SP, LO, B, SU},
		 {"r...............", "r.......f......."}, 95, "x..x..x.x..x..x."},
		// AFRO: piano chords on the 3-3-2, 7ths and 9ths; the log drum's bass.
		// (corr2 melodie, M6) modal: i-iv, i-bVII, i-bVI-bVII (the degree 1 turned bII and the
		// v made a bII-v that no afro house plays); a 7th on every chord, a 9th on one in three.
		{3, 16, {{0, 3, 0, 6}, {0, 6, 0, 6}, {0, 3, 6, 0}, {0, 5, 6, 0}, {0, 0, 3, 6}}, {"x..x..x...x..x..", "x..x..x.x..x..x."}, 30, {S7, S9, S7, W},
		 {"r..r..r.r..r..r.", "r..o..r.r..f..r."}, 50, "x..x..x...x..x.."},
		// --- (corr2 melodie, M15) the rack's genres CANOPEE lacked (its DNB stood in DOWNTMPO) ---
		// DNB: liquid: a minor 9th a bar, held, i-bVI-bIII-bVII; the bass on the break's kicks
		// (the 1 and the "and" of 3), the arpeggio on the eighths.
		{3, 16, {{0, 5, 2, 6}, {0, 3, 5, 6}, {0, 5, 3, 6}, {5, 6, 0, 0}, {0, 2, 5, 6}}, {"x...............", "x.........x....."}, 0, {S9, S7, S9, W},
		 {"r.........r.....", "r.....r...f....."}, 70, "x.x.x.x.x.x.x.x."},
		// BREAKS: short stabs of 7ths over the breakbeat, i-bVII, i-iv; a bass that bounces.
		{3, 16, {{0, 6, 0, 6}, {0, 3, 0, 3}, {0, 0, 5, 6}, {0, 5, 6, 0}, {0, 3, 6, 0}}, {"x..x..x...x.....", "..x..x....x..x.."}, 35, {S7, B, S9, SU},
		 {"r..r..r...r.r...", "r.....rr..r..f.."}, 45, "x.x..x.x..x.x..x"},
	};
	return kStyles[s < 0 ? 0 : (s >= GS_COUNT ? GS_COUNT - 1 : s)];
}
inline int stepsPerBar(int rate) { return rate <= 1 ? 8 : 16; }
/// (corr melodie, M19) MELODY's own feel by style: the figure its rhythm is drawn
/// from (0 the arpeggio, as before; 1 the bass's first bar; 2 the chord's hits) and
/// the share of the steps off the beat it keeps (percent of before). Nine styles
/// drew the same melody rhythm (their arpeggio on every sixteenth: 22 notes, the
/// same entropy 1.15).
constexpr uint8_t kMeloFeel[GS_COUNT][2] = {
	{0, 100}, {1, 100}, {0, 100}, {0, 100}, {2, 100}, {0, 150}, {0, 100}, {0, 100},  // PSYCHILL FOREST DUB AMBIENT TRANCE GOA DOWNTEMPO PROG
	{2, 100}, {0, 100}, {2, 100}, {0, 100}, {0, 60}, {1, 100}, {0, 100}, {2, 100},   // TRIBE TEKNO HARDTEK HARDTECHNO HARDCORE FULL-ON DARKPSY HI-TECH
	{0, 100}, {0, 170},                                                              // MENTAL ACIDCORE
	{0, 100}, {0, 100},                                                              // TECHNO FREE
	{2, 100}, {0, 100}, {0, 100}, {0, 100}, {2, 100}, {0, 70}, {0, 100}, {0, 60}, {2, 100},  // HOUSE .. AFRO
	{0, 70}, {1, 100},                                                               // (corr2 melodie, M15) DNB BREAKS
};
/// The step `j` of a bar is in MELODY's figure (kMeloFeel).
inline bool meloFigAt(const GenStyleDef& d, int fig, int j) {
	if (fig == 1)
		return d.bass[0][j] != '.';
	if (fig == 2)
		return d.hits[0][j % d.chordSteps] == 'x';
	return d.arp[j] == 'x';
}
/// (lot 1212 styles) LIBERTE on a line GEN wrote (core/Liberty.hpp): notes out
/// of the motif along the scale, a step an octave away, a broken rhythm (a hit
/// dropped, the hit before copied on an empty step, a hit moved), the velocity
/// pulled. `amt` 0: nothing drawn, the line as written.
template <typename StepT>
inline void libertySteps(const theory::Scale& sc, int root, StepT* st, int length, float amt, uint32_t seed) {
	core::Liberty L(amt, seed ^ 0xCA90u);
	if (!L.on())
		return;
	length = length < 0 ? 0 : (length > Seq::kSteps ? Seq::kSteps : length);  // (lot 1212 fusion) 128 since LONGUEURS
	const uint16_t mask = core::scaleMask(sc.semis, sc.size, root);
	for (int i = 0; i < length; i++) {
		StepT& s = st[i];
		if (s.count <= 0)
			continue;
		const int up = L.octave(60) - 60;
		for (int k = 0; k < s.count; k++)
			if (s.note[k] >= 0) {
				int n = L.note(s.note[k], mask, 12, 115) + up;
				s.note[k] = static_cast<int8_t>(n < 0 ? n + 12 : (n > 127 ? n - 12 : n));
			}
		s.vel = static_cast<uint8_t>(L.pull(static_cast<float>(s.vel), 40.f, 127.f) + 0.5f);
	}
	bool gate[Seq::kSteps] = {};
	for (int i = 0; i < length; i++)
		gate[i] = st[i].count > 0;
	L.rhythm(gate, length, [&](int from, int to) {
		if (from >= 0 && to < 0) {
			st[from].count = 0;
			st[from].tie = 1;  // the notes before go on through it
		}
		else if (from < 0 && to >= 0) {
			for (int k = to - 1; k >= 0; k--)
				if (st[k].count > 0) {
					st[to] = st[k];
					st[to].tie = 0;
					return;
				}
			gate[to] = false;
		}
		else if (from >= 0) {
			StepT x = st[to];
			st[to] = st[from];
			st[from] = x;
		}
	});
}

// --- the dice -------------------------------------------------------------------------
struct LineDice {
	uint32_t s;
	explicit LineDice(uint32_t seed) : s(seed * 2654435761u + 0x9E3779B9u) {
		if (!s)
			s = 1;
		next();
	}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float unit() { return static_cast<float>(next() >> 8) / 16777216.f; }
	int below(int n) { return n > 0 ? static_cast<int>(next() % static_cast<uint32_t>(n)) : 0; }
	bool chance(float p) { return unit() < p; }
};

// --- the anchor --------------------------------------------------------------------------
/// The material MUTATE varies (one per line: UPPER's sequence, LOWER's line).
struct LineAnchor {
	bool set = false;
	int length = 16;
	uint32_t out = 0;  // the hash of what MUTATE (or back to the anchor) last wrote there
	Seq::Step step[Seq::kSteps];
};
/// The settings of the lines (the scene's, the Undo's, the patch's).
struct LineSettings {
	uint8_t kind = LN_ONE;      // LN_ONE = as before: one sequence for both layers
	uint8_t style = GS_PSYCHILL;
	float mutate = 0.35f;       // how far MUTATE goes from the anchor
	uint8_t up = UP_CHORDS;     // (2026-12-10) what GEN writes on SON 1's line (UpKind)
	// (lot1512 son, 6) JAZZ VOICINGS: GEN's chords in JAZZ, SWING, LOFI, FUNK voiced as a pianist
	// does (rootless, drop 2, the 9th / 11th / 13th: jazzVoice). On for a new CANOPÉE; a patch of
	// before (no "jazzV") off: its GEN draws as it did, a seed of before gives its chords back.
	bool jazz = true;
	bool duo() const { return kind != LN_ONE; }
};

/// A line as a number: every field of every step and the length (what a
/// gesture can change; padding is never read).
inline uint32_t lineHash(const Seq::Step* st, int length) {
	uint32_t h = 2166136261u;
	auto mix = [&](uint32_t v) { h = (h ^ v) * 16777619u; };
	mix(static_cast<uint32_t>(length));
	for (int i = 0; i < Seq::kSteps; i++) {
		const Seq::Step& s = st[i];
		// (2026-11-19, MIX) The steps past the 32 of before count only when
		// they hold something: the hash a patch of before saved stays its own.
		if (i >= Seq::kSavedSteps && s.blank())
			continue;
		mix(static_cast<uint32_t>(s.count));
		for (int k = 0; k < Seq::kNotes; k++)
			mix(static_cast<uint32_t>(s.note[k] + 1));
		mix(static_cast<uint32_t>(s.vel) | static_cast<uint32_t>(s.gate) << 8 | static_cast<uint32_t>(s.prob) << 16 | static_cast<uint32_t>(s.cond) << 24);
		mix(static_cast<uint32_t>(s.micro + 64) | static_cast<uint32_t>(s.ratch) << 8 | static_cast<uint32_t>(s.slide) << 16 |
		    static_cast<uint32_t>(s.tie) << 20 | static_cast<uint32_t>(s.accent) << 24);
		for (int k = 0; k < StepLocks::kMax; k++) {
			mix(static_cast<uint32_t>(s.locks.id[k] + 1));
			uint32_t b;
			std::memcpy(&b, &s.locks.value[k], sizeof(b));
			mix(b);
			if (s.locks.id[k] >= 0 && s.locks.cond[k] != 0)  // (corr3) set only: the hashes saved stay
				mix(0x10000u | static_cast<uint32_t>(s.locks.cond[k]));
		}
		if (s.glide != 0)
			mix(0x20000u | static_cast<uint32_t>(s.glide));
	}
	return h;
}
/// The line as it is becomes the anchor when it is not what MUTATE last wrote
/// (or there is none yet: a patch of before, the first press).
inline void anchorSync(LineAnchor& a, const Seq::Step* st, int length) {
	uint32_t h = lineHash(st, length);
	if (a.set && h == a.out)
		return;
	a.set = true;
	a.length = length;
	a.out = h;
	for (int i = 0; i < Seq::kSteps; i++)
		a.step[i] = st[i];
}
/// (2026-12-10) The leash of DRIFT (core/DriftLeash.hpp): how far line `now`
/// is from `home`, 0..1. A step's notes are the set of its notes (sorted, the
/// order and the other fields of the step do not count); a step is struck when
/// it holds a note; past a line's length a step holds nothing.
inline int stepNotesSorted(const Seq::Step& s, int8_t* out) {
	int n = 0;
	for (int k = 0; k < s.count && k < Seq::kNotes; k++)
		if (s.note[k] >= 0) {
			int8_t v = s.note[k];
			int j = n++;
			while (j > 0 && out[j - 1] > v) {
				out[j] = out[j - 1];
				j--;
			}
			out[j] = v;
		}
	return n;
}
inline float lineDistance(const Seq::Step* home, int homeLen, const Seq::Step* now, int nowLen) {
	auto lim = [](int l) { return l < 1 ? 1 : (l > Seq::kSteps ? Seq::kSteps : l); };
	homeLen = lim(homeLen);
	nowLen = lim(nowLen);
	const int steps = homeLen > nowLen ? homeLen : nowLen;
	int differ = 0, struckHome = 0, struckNow = 0;
	for (int i = 0; i < steps; i++) {
		int8_t a[Seq::kNotes], b[Seq::kNotes];
		const int na = i < homeLen ? stepNotesSorted(home[i], a) : 0;
		const int nb = i < nowLen ? stepNotesSorted(now[i], b) : 0;
		struckHome += na > 0;
		struckNow += nb > 0;
		bool same = na == nb;
		for (int k = 0; same && k < na; k++)
			same = a[k] == b[k];
		differ += !same;
	}
	return core::leashDistance(differ, steps, struckHome, struckNow);
}

// --- chords of the steps --------------------------------------------------------------
/// The notes of a step as a chord (relative to C4 = 60, sorted).
inline theory::Chord chordOf(const Seq::Step& s) {
	theory::Chord c;
	for (int k = 0; k < s.count && k < Seq::kNotes; k++)
		if (s.note[k] >= 0)
			c.add(s.note[k] - 60);
	c.sort();
	if (c.size)
		c.root = c.pitches[0];
	return c;
}
/// A chord into a step (its other settings kept), within the MIDI range.
inline void chordInto(const theory::Chord& c, Seq::Step& s) {
	s.count = 0;
	for (int k = 0; k < Seq::kNotes; k++)
		s.note[k] = -1;
	for (int i = 0; i < c.size && s.count < Seq::kNotes; i++) {
		int n = c.pitches[i] + 60;
		while (n < 0)
			n += 12;
		while (n > 127)
			n -= 12;
		bool dup = false;
		for (int k = 0; k < s.count; k++)
			dup = dup || s.note[k] == n;
		if (!dup)
			s.note[s.count++] = static_cast<int8_t>(n);
	}
	s.tie = 0;
}
inline bool sameNotes(const Seq::Step& a, const Seq::Step& b) {
	if (a.count != b.count)
		return false;
	for (int i = 0; i < a.count; i++) {
		bool found = false;
		for (int k = 0; k < b.count; k++)
			found = found || a.note[i] == b.note[k];
		if (!found)
			return false;
	}
	return true;
}
/// The degree of the mood a chord stands on (the triad that shares most of
/// its notes, its root sounding counts double).
inline int degreeOf(const theory::Scale& sc, int root, const theory::Chord& c) {
	int best = 0, bestScore = -1;
	for (int d = 0; d < sc.size; d++) {
		int score = 0;
		const theory::ChordSteps steps = theory::chordSteps(sc, d);
		for (int t = 0; t < 3; t++) {
			int pc = theory::floorMod(theory::degreePitch(sc, root, d + theory::chordStep(sc, steps, 2 * t)), 12);
			for (int i = 0; i < c.size; i++)
				if (theory::floorMod(c.pitches[i], 12) == pc) {
					score += t == 0 ? 3 : 2;
					break;
				}
		}
		if (score > bestScore) {
			bestScore = score;
			best = d;
		}
	}
	return best;
}
/// (GAMMES) A note the generators put a fifth away (MIDI): the nearest note of
/// the scale. The eight moods keep the plain fifth, as they always had.
inline int lineNote(const theory::Scale& sc, int root, int note) {
	return sc.page == 0 ? note : theory::quantize(sc, root, note - 60) + 60;
}
/// The register of the chain (theory::registerOf the tonic of octave 0).
inline theory::Register lineRegister(const theory::Scale& sc, int root) { return theory::registerOf(theory::degreePitch(sc, root, 0, 0)); }

/// The pitch class of the root of the chord sounding at step `i` of a line
/// (the last struck at or before it, round the line), -1 = none.
inline int rootAt(const theory::Scale& sc, int root, const Seq::Step* up, int length, int i, theory::Chord* out = nullptr) {
	for (int k = 0; k < length; k++) {
		int j = ((i - k) % length + length) % length;
		if (up[j].count > 0) {
			theory::Chord c = chordOf(up[j]);
			if (out)
				*out = c;
			int pc = theory::floorMod(theory::degreePitch(sc, root, degreeOf(sc, root, c)), 12);
			// (lot 0812B, A15) A chord off the mood (the bII): its own root.
			uint16_t mask = 0;
			for (int n = 0; n < c.size; n++)
				mask = static_cast<uint16_t>(mask | (1u << theory::floorMod(c.pitches[n], 12)));
			if (c.size > 0) {
				int own = core::rootOfMask(mask, theory::floorMod(c.pitches[0], 12));
				if (!theory::inScale(sc, root, own))
					pc = own;
			}
			return pc;
		}
	}
	return -1;
}

// --- (lot 0812B, C3) the key of the lines --------------------------------------------------
/// A note (MIDI) written in key (`from`, root `r0`) into key (`to`, root
/// `r1`): its root moved by `shift` semitones (the nearest way, the machine
/// says), the same degree of the new mood, a note off the mood (the bII) its
/// distance above its degree kept. Two scales of a different size: moved and
/// put on the nearest note of the new one. -1 (no note) stays.
inline int retuneNote(int note, const theory::Scale& from, int r0, const theory::Scale& to, int r1, int shift) {
	if (note < 0)
		return note;
	int n;
	if (from.size != to.size)
		n = theory::quantize(to, r1, note - 60 + shift) + 60;
	else {
		int rel = note - 60 - r0;
		int oct = theory::floorDiv(rel, 12), pc = theory::floorMod(rel, 12);
		int d = 0;
		for (int i = 0; i < from.size; i++)
			if (from.semis[i] <= pc)
				d = i;
		n = 60 + r0 + shift + 12 * oct + to.semis[d] + (pc - from.semis[d]);
	}
	return n < 0 ? 0 : (n > 127 ? 127 : n);
}
inline void retuneSteps(Seq::Step* st, int count, const theory::Scale& from, int r0, const theory::Scale& to, int r1, int shift) {
	for (int i = 0; i < count; i++)
		for (int k = 0; k < st[i].count && k < Seq::kNotes; k++)
			st[i].note[k] = static_cast<int8_t>(retuneNote(st[i].note[k], from, r0, to, r1, shift));
}

// --- GEN ---------------------------------------------------------------------------------
/// (lot 0812B, A15) The progressions write the bII of phrygian as degree 1
/// (GOA, FULL-ON, DARKPSY, HI-TECH, FOREST, the tekno styles): in a mood of
/// seven notes whose second is a whole step (Sad, Bright...), that degree is a
/// diminished or minor chord, not the half step that grinds. There the chord
/// is the bII itself, the major chord a half step above the root (phrygian's
/// II, in the colour drawn). The eight moods only (Bright, Warm, Dreamy, Sad,
/// Tense, Old): the moods whose second is a half step (Dark) keep their own
/// degree, and a scale of the library stays in its notes (GAMMES: each note
/// of GEN in the scale chosen, as lineNote).
inline bool bIIWanted(const theory::Scale& sc) { return sc.page == 0 && sc.size == 7 && sc.semis[1] == 2; }
inline theory::Chord bIIChord(int root, theory::ChordFlavor fl) {
	static const int kDark = 5;  // the mood "Dark", phrygian (Theory.hpp: the order of the eight never changes)
	return theory::buildChord(theory::mood(kDark), root, 1, fl, 0);
}
// --- (lot1512 son, 6) JAZZ VOICINGS ----------------------------------------------------------
/// The styles whose chords GEN voices as a jazz pianist (LineSettings::jazz).
constexpr bool jazzVoiced(int style) { return style == GS_JAZZ || style == GS_SWING || style == GS_LOFI || style == GS_FUNK; }
enum JazzVoicing { JV_ROOTLESS, JV_DROP2, JV_COUNT };
/// Chord `c` (as voice leading placed it: the root in the bass) voiced for the style:
///   ROOTLESS  the root left to the bass, its 5th too when a 9th is there; a 7th chord takes its
///             9th (the major 9th of the root, not the b9 that rubs) in its place: 3 7 9 (5 / 13),
///             close above where the chord's second voice was (the left hand of a pianist);
///   DROP 2    the four highest voices close under the top note, the second from the top an
///             octave down (the guitar's and the big band's spread); a fifth voice stays under.
/// `colour` 0..1: the 13th over a dominant 7th (JAZZ, SWING) and the 11th over a minor 7th
/// (FUNK) come in with it. Pitches as Chord's (semitones from C4), at most kMaxChordSize.
inline theory::Chord jazzVoice(const theory::Chord& c, int kind, int style, bool rubs, float colour, LineDice& dice) {
	if (c.size < 3)
		return c;
	const int root = theory::floorMod(c.root, 12);
	bool pc[12] = {};
	for (int i = 0; i < c.size; i++)
		pc[theory::floorMod(c.pitches[i], 12)] = true;
	auto has = [&](int semis) { return pc[theory::floorMod(root + semis, 12)]; };
	const bool minor3 = has(3), major3 = has(4), dom7 = has(10);
	// the dice drawn where they were (a seed of this lot gives the same chords back)
	const bool add13 = dom7 && major3 && (style == GS_JAZZ || style == GS_SWING) && dice.chance(0.25f + 0.5f * colour);
	const bool add11 = minor3 && dom7 && style == GS_FUNK && dice.chance(0.2f + 0.5f * colour);
	return theory::jazzVoicing(c, kind == JV_ROOTLESS ? 0 : 1, rubs, add13, add11);
}

/// (lot2012 scanopee) Chord `c` (pitches from C4, its root set) for an engine of
/// `voices` voices (0: no limit): a chord wider than the engine loses what matters
/// least, never by the engine stealing the voice: a class doubled first (the lower
/// copy), then the 5th, then the root (the bass plays it), then the lowest of the
/// extensions; the 3rd, the 7th, the highest extension and the top note stay.
inline theory::Chord fitVoices(const theory::Chord& c, int voices) {
	if (voices <= 0 || c.size <= voices)
		return c;
	theory::Chord o = c;
	const int r = theory::floorMod(c.root, 12);
	while (o.size > voices && o.size > 1) {
		int drop = -1;
		for (int i = 0; i < o.size - 1 && drop < 0; i++)
			for (int j = i + 1; j < o.size; j++)
				if (theory::floorMod(o.pitches[i] - o.pitches[j], 12) == 0) {
					drop = i;
					break;
				}
		auto iv = [&](int i) { return theory::floorMod(o.pitches[i] - r, 12); };
		for (int want : {7, 0})
			for (int i = 0; i < o.size - 1 && drop < 0; i++)
				if (iv(i) == want)
					drop = i;
		if (drop < 0)  // the lowest extension (not the 3rd, not the 7th, not the top)
			for (int i = 0; i < o.size - 1 && drop < 0; i++) {
				const int v = iv(i);
				if (v != 3 && v != 4 && v != 10 && v != 11)
					drop = i;
			}
		if (drop < 0)
			drop = 0;
		for (int i = drop; i < o.size - 1; i++)
			o.pitches[i] = o.pitches[i + 1];
		o.size--;
	}
	return o;
}

/// A chord progression of style `style` into `out`, voice led; `length` and `rate`
/// set to the style's. (lot2012 scanopee) The progression and the figures drawn from
/// the style's pool (StylePool.hpp): 32 steps at least (a short progression comes
/// round again), up to 128 for a long one. `amount` 0..1: plain triads and the
/// first figure at 0, more colours and figures towards 1. `voices` > 0: the fewest
/// voices of the engines that play it (fitVoices).
inline void genChords(const theory::Scale& sc, int root, int style, uint32_t seed, float amount, Seq::Step* out, int& length, int& rate, bool jazz = false,
                      int voices = 0, int sub = -2, int least = Seq::kSavedSteps) {
	const GenStyleDef& d = genStyle(style);
	const StylePool& P = stylePool(style);
	LineDice dice(seed);
	// (lot1512 son, 6) dice of their own for the voicing; (lot2012 scanopee) and for the figures
	LineDice jdice(seed ^ 0x6A5Du);
	LineDice fdice(seed ^ 0x2F16u);
	const bool voiced = jazz && jazzVoiced(style);
	for (int i = 0; i < Seq::kSteps; i++)
		out[i] = Seq::Step();
	rate = d.rate;
	// (lot2012 styles2) the sub-genre (-2: the seed's), its progressions and figures
	const SubGenre* sg = subGenre(style, sub == -2 ? subOf(style, seed) : sub);
	const int nProg = sg ? static_cast<int>(std::strlen(sg->progs)) : poolCount(P.prog);
	int progAt = dice.below(nProg > 0 ? nProg : 1);
	if (sg)
		progAt = subItem(sg->progs, progAt);
	const PoolProg pr = poolProg(P.prog, progAt);
	const int dur = pr.dur > 0 && pr.dur <= 32 ? pr.dur : d.chordSteps;
	const int span = pr.n * dur;
	least = least < Seq::kSavedSteps ? Seq::kSavedSteps : (least > Seq::kSteps ? Seq::kSteps : least);  // (lot 26)
	length = span < least ? least : (span > Seq::kSteps ? Seq::kSteps : span);
	const int chords = length / dur;
	const int nFig = sg ? static_cast<int>(std::strlen(sg->hits)) : poolCount(P.hits);
	int figMain = 0, figAlt = 1;
	pickTwo(fdice, nFig, sg ? sg->hits : nullptr, amount, figMain, figAlt);
	theory::Register reg = lineRegister(sc, root);
	theory::Chord chain;
	int colours = 1 + static_cast<int>(amount * 3.f + 0.5f);
	colours = colours > 4 ? 4 : colours;
	int bar = stepsPerBar(d.rate);
	bool holding = false;
	for (int k = 0; k < chords; k++) {
		int kind = 0;
		const int pd = poolDegree(pr.code[k % pr.n], &kind);
		int deg = theory::progressionDegree(sc, pd);
		theory::ChordFlavor fl = static_cast<theory::ChordFlavor>(d.flavor[dice.below(colours)]);
		const bool bII = kind == 0 && pd == 1 && bIIWanted(sc);
		// (corr melodie, M3) a dominant of the progression: its 7th (JAZZ: altered, the more
		// the more colour); a tritone substitute: the dominant 7th a tritone away
		if (kind == 1)
			fl = style == GS_JAZZ && dice.chance(0.2f + 0.4f * amount) ? theory::ChordFlavor::Alt : theory::ChordFlavor::Dom7;
		else if (kind == 2)
			fl = theory::ChordFlavor::Dom7;
		// (corr melodie, M2) A 9th a half step above the root (Em7b9 in A minor):
		// the 7th, but in the styles that want the grind.
		if (fl == theory::ChordFlavor::Ninth && style != GS_DARKPSY && style != GS_FREE && theory::ninthRubs(bII ? theory::mood(5) : sc, bII ? 1 : deg))
			fl = theory::ChordFlavor::Seventh;
		theory::Chord c = theory::buildChord(sc, root, deg, fl, 0);
		if (bII)
			c = bIIChord(root, fl);  // (lot 0812B, A15) the bII the dark styles mean
		if (kind == 2) {             // the tritone substitute: the same 3rd and 7th, the root a tritone away
			for (int i = 0; i < c.size; i++)
				c.pitches[i] -= 6;
			c.root -= 6;
		}
		chain = theory::voiceLead(chain, c, &reg);
		// (lot1512 son, 6) what the hand plays: the chord as led, voiced (the chain stays the led one)
		theory::Chord played = chain;
		if (voiced) {
			const float rootless = style == GS_JAZZ ? 0.6f : (style == GS_SWING ? 0.45f : 0.4f);
			const int jk = jdice.chance(rootless) ? JV_ROOTLESS : JV_DROP2;
			const bool rubs = kind == 0 && theory::ninthRubs(bII ? theory::mood(5) : sc, bII ? 1 : deg) && !theory::flavorChromatic(static_cast<int>(fl));
			played = jazzVoice(chain, jk, style, rubs, amount, jdice);
		}
		played = fitVoices(played, voices);  // (lot2012 scanopee) what the engine can hold
		// The figure: the main one, the other on the last chord(s) as the amount grows.
		bool last = k == chords - 1;
		const int fi = (last && fdice.chance(0.3f + 0.6f * amount)) || fdice.chance(0.4f * amount) ? figAlt : figMain;
		int flen = 0;
		const char* fig = poolToken(P.hits, fi, flen);
		int start = k * dur;
		for (int j = 0; j < dur; j++) {
			Seq::Step& s = out[start + j];
			const char f = flen > 0 ? fig[j % flen] : (j == 0 ? 'x' : '.');
			const int at = (start + j) % bar;
			const uint8_t vel = static_cast<uint8_t>(at == 0 ? 110 : 96);
			if (f == 'x' || f == 'X' || f == 's' || f == 'h') {
				chordInto(played, s);
				s.vel = f == 'X' ? 118 : (f == 's' ? 90 : vel);
				s.gate = f == 's' ? 20 : (f == 'h' ? 0 : d.gate);
				holding = f == 'h' || (f != 's' && d.gate == 0);
			}
			else if (f >= '1' && f <= '6' && played.size > 0) {  // one note of the chord
				int n = played.pitches[(f - '1') % played.size] + 60;
				s.note[0] = static_cast<int8_t>(n < 0 ? 0 : (n > 127 ? 127 : n));
				s.count = 1;
				s.tie = 0;
				s.vel = vel;
				s.gate = d.gate ? d.gate : 90;
				holding = d.gate == 0;
			}
			else if (holding)
				s.tie = 1;  // held up to the next hit
		}
	}
}
// --- (2026-12-10) a melody ----------------------------------------------------------------
/// A line of single notes: every step that plays holds one note at most (and
/// one at least does). A bass, an arpeggio, a melody; not chords.
inline bool lineIsMelodic(const Seq::Step* st, int length) {
	length = length < 0 ? 0 : (length > Seq::kSteps ? Seq::kSteps : length);
	bool any = false;
	for (int i = 0; i < length; i++) {
		if (st[i].count > 1)
			return false;
		any = any || st[i].count == 1;
	}
	return any;
}
/// Is degree `deg` a note of the triad on degree `cd` (root, third, fifth)?
inline bool melodyChordTone(const theory::Scale& sc, int cd, int deg) {
	const theory::ChordSteps steps = theory::chordSteps(sc, cd);
	for (int t = 0; t < 3; t++)
		if (theory::floorMod(deg - (cd + theory::chordStep(sc, steps, 2 * t)), sc.size) == 0)
			return true;
	return false;
}
/// The note of the triad on `cd` nearest to degree `deg` (`dir` > 0: upward
/// first on a tie, < 0 downward).
inline int melodyNearestTone(const theory::Scale& sc, int cd, int deg, int dir) {
	for (int k = 0; k <= sc.size; k++) {
		int a = dir < 0 ? deg - k : deg + k, b = dir < 0 ? deg + k : deg - k;
		if (melodyChordTone(sc, cd, a))
			return a;
		if (melodyChordTone(sc, cd, b))
			return b;
	}
	return deg;
}
/// A degree as a MIDI note (degreePitch + 60), within the keyboard by octaves.
inline int melodyNote(const theory::Scale& sc, int root, int deg) {
	int n = theory::degreePitch(sc, root, deg) + 60;
	while (n < 0)
		n += 12;
	while (n > 127)
		n -= 12;
	return n;
}
/// The rhythm of a bar of a melody: the hits of the style's arpeggio figure,
/// thinned by `amount` (Density); the downbeat nearly always, two at least.
/// (lot2012 styles2) The step `j` of a bar is in the melody's figure: `pf` (a bar of
/// linePool's melody, its 'x' 'X') when there is one, else kMeloFeel's (meloFigAt).
inline bool meloIn(const GenStyleDef& d, int fig, const char* pf, int j) {
	return pf ? (pf[j] == 'x' || pf[j] == 'X') : meloFigAt(d, fig, j);
}
inline void melodyRhythm(const GenStyleDef& d, LineDice& dice, float amount, int bar, bool* hit, int fig = 0, int dens = 100, const char* pf = nullptr) {
	const int beat = bar / 4 > 0 ? bar / 4 : 1;
	int n = 0;
	for (int j = 0; j < bar; j++) {
		hit[j] = false;
		if (!meloIn(d, fig, pf, j))
			continue;
		float keep = j == 0 ? 0.95f : (j % beat == 0 ? 0.55f + 0.35f * amount : 0.2f + 0.45f * amount);
		if (pf)  // (lot2012 styles2) a phrase written: most of its notes stay
			keep = j % beat == 0 ? 0.92f : 0.6f + 0.35f * amount;
		if (j % beat != 0 && dens != 100)  // (corr melodie, M19)
			keep = keep * 0.01f * static_cast<float>(dens) > 1.f ? 1.f : keep * 0.01f * static_cast<float>(dens);
		hit[j] = dice.chance(keep);
		n += hit[j] ? 1 : 0;
	}
	// Two at least: the beats first, then any step of the figure.
	for (int pass = 0; pass < 2 && n < 2; pass++)
		for (int j = 0; j < bar && n < 2; j++)
			if (!hit[j] && (pass == 1 || (j % beat == 0 && meloIn(d, fig, pf, j)))) {
				hit[j] = true;
				n++;
			}
}
/// The melody itself: over the degree of the chord of each step (`chordDeg`),
/// round degree `center` within [lo, hi], `length` steps into `out` (cleared).
inline void melodyWrite(const theory::Scale& sc, int root, const GenStyleDef& d, LineDice& dice, float amount, const int* chordDeg, int length,
                        int center, int lo, int hi, Seq::Step* out, int fig = 0, int dens = 100, const char* pfA = nullptr,
                        const char* pfC = nullptr) {
	for (int i = 0; i < Seq::kSteps; i++)
		out[i] = Seq::Step();
	length = length < 1 ? 1 : (length > Seq::kSteps ? Seq::kSteps : length);
	amount = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	const int bar = stepsPerBar(d.rate);
	const int beat = bar / 4 > 0 ? bar / 4 : 1;
	const int bars = (length + bar - 1) / bar;
	// (lot2012 styles2) a phrase written (linePool): A's figure, C (the answer) another
	if (!pfA)
		pfC = nullptr;
	bool rhyA[16], rhyB[16], rhyC[16];
	melodyRhythm(d, dice, amount, bar, rhyA, fig, dens, pfA);
	for (int j = 0; j < bar; j++)
		rhyB[j] = rhyC[j] = rhyA[j];
	// B: one or two hits moved (a step of the figure struck, another let go).
	for (int m = 1 + dice.below(2); m > 0; m--) {
		int j = 1 + dice.below(bar - 1);
		if (meloIn(d, fig, pfA, j) || rhyB[j])
			rhyB[j] = !rhyB[j];
	}
	int nB = 0;
	for (int j = 0; j < bar; j++)
		nB += rhyB[j] ? 1 : 0;
	for (int j = 0; j < bar && nB < 2; j++)
		if (!rhyB[j]) {
			rhyB[j] = true;
			nB++;
		}
	// C, the end: its second half fuller. (lot2012 styles2) A phrase written: the answer's figure.
	if (pfC)
		melodyRhythm(d, dice, amount, bar, rhyC, fig, dens, pfC);
	else
		for (int j = bar / 2; j < bar; j++)
			if (meloFigAt(d, fig, j) && dice.chance(0.45f + 0.35f * amount))
				rhyC[j] = true;
	int contour[16];  // the degrees of the first bar A, from its first note
	int contourN = -1, firstA = 0;
	int cur = center, dir = dice.chance(0.5f) ? 1 : -1;
	bool started = false;
	const float leap = pfA ? 0.06f + 0.14f * amount : 0.1f + 0.3f * amount;  // (lot2012 styles2) a phrase: steps, few leaps
	int lastAt = -1;
	for (int b = 0; b < bars; b++) {
		const int kindOf = bars > 1 && b == bars - 1 ? 2 : (b % 2);  // 0 A, 1 B, 2 C
		const bool* rhy = kindOf == 0 ? rhyA : kindOf == 1 ? rhyB : rhyC;
		const bool again = kindOf == 0 && contourN >= 0;  // a bar A after the first: its contour again
		int base = 0, k = 0;
		if (again)
			base = melodyNearestTone(sc, chordDeg[b * bar], firstA, 0);
		for (int j = 0; j < bar; j++) {
			const int i = b * bar + j;
			if (i >= length)
				break;
			if (!rhy[j])
				continue;
			const int cd = chordDeg[i];
			const char* pf = kindOf == 2 && pfC ? pfC : pfA;
			const bool accent = pf && pf[j] == 'X';
			const bool strong = j % beat == 0 || accent;  // (lot2012 styles2) an accent leans on the chord too
			if (again && k < contourN) {
				cur = base + contour[k];
			}
			else if (!started) {
				cur = melodyNearestTone(sc, cd, center, dir);
				started = true;
			}
			else {
				if (dice.chance(0.2f))
					dir = -dir;
				if (strong)
					cur = melodyNearestTone(sc, cd, cur + dir, dir);
				else if (dice.chance(leap))
					cur += dir * (2 + dice.below(3));
				else
					cur += dir;
			}
			// The register: a note past a bound comes back, the line turns.
			if (cur > hi) {
				cur = hi - dice.below(2);
				dir = -1;
			}
			else if (cur < lo) {
				cur = lo + dice.below(2);
				dir = 1;
			}
			if (kindOf == 0 && contourN < 0) {
				if (k == 0)
					firstA = cur;
				if (k < 16)
					contour[k] = cur - firstA;
			}
			k++;
			Seq::Step& s = out[i];
			s.note[0] = static_cast<int8_t>(melodyNote(sc, root, cur));
			s.count = 1;
			s.vel = static_cast<uint8_t>(accent ? 114 : (j == 0 ? 108 : (strong ? 98 : 82 + dice.below(10))));
			s.gate = static_cast<uint8_t>(60 + dice.below(16));
			lastAt = i;
		}
		if (kindOf == 0 && contourN < 0)
			contourN = k < 16 ? k : 16;
	}
	// (lot2012 styles2) A phrase written: its held notes ('-' after a note), and the end
	// of each phrase (bars B and C) on a note of its chord, held to the bar's end.
	if (pfA)
		for (int b = 0; b < bars; b++) {
			const int kindOf = bars > 1 && b == bars - 1 ? 2 : (b % 2);
			const char* pf = kindOf == 2 && pfC ? pfC : pfA;
			for (int j = 1; j < bar && b * bar + j < length; j++) {
				const int i = b * bar + j;
				if (pf[j] == '-' && out[i].count == 0 && (out[i - 1].count > 0 || out[i - 1].tie))
					out[i].tie = 1;
			}
			if (kindOf == 0)
				continue;
			int endAt = -1;
			for (int j = 0; j < bar && b * bar + j < length; j++)
				if (out[b * bar + j].count > 0)
					endAt = b * bar + j;
			if (endAt < 0)
				continue;
			const int deg = theory::pitchToDegree(sc, root, out[endAt].note[0] - 60);
			out[endAt].note[0] = static_cast<int8_t>(melodyNote(sc, root, melodyNearestTone(sc, chordDeg[endAt], deg, -1)));
			for (int i = endAt + 1; i < (b + 1) * bar && i < length; i++)
				out[i].tie = 1;
		}
	// The last note on a note of its chord.
	if (lastAt >= 0) {
		int deg = theory::pitchToDegree(sc, root, out[lastAt].note[0] - 60);
		out[lastAt].note[0] = static_cast<int8_t>(melodyNote(sc, root, melodyNearestTone(sc, chordDeg[lastAt], deg, -1)));
	}
	// A few notes held on (ties over the empty steps after them); the last one longer.
	for (int i = 0; i < length; i++) {
		if (out[i].count == 0)
			continue;
		bool last = i == lastAt;
		if (!last && !dice.chance(pfA ? 0.08f : 0.15f + 0.15f * (1.f - amount)))
			continue;
		for (int k = i + 1, n = 0; k < length && out[k].count == 0 && n < (last ? 8 : 3); k++, n++)
			out[k].tie = 1;
	}
}
/// (2026-12-10) A melody of style `style` for SON 1's line into `out` (32 steps
/// as genChords; `length` and `rate` set to the style's), over the style's
/// progression, round an octave above the tonic. Every note in the scale.
/// (lot2012 styles2) MELODY's two phrase figures (A's, and C's: the answer) drawn by the
/// seed from the style's six (linePool), the sub-genre's when it has one (`sub` -2: the
/// seed's). nullptr: none of the bar's length (kMeloFeel then, as before).
inline void meloFigures(int style, uint32_t seed, int sub, float amount, const char*& pfA, const char*& pfC) {
	pfA = pfC = nullptr;
	const char* pool = linePool(style).melo;
	const SubGenre* sg = subGenre(style, sub == -2 ? subOf(style, seed) : sub);
	const int n = sg ? static_cast<int>(std::strlen(sg->melo)) : poolCount(pool);
	LineDice mdice(seed ^ 0x4E1Fu);
	int a = 0, c = 0;
	pickTwo(mdice, n, sg ? sg->melo : nullptr, amount < 0.05f ? 0.05f : amount, a, c);
	const int bar = stepsPerBar(genStyle(style).rate);
	int la = 0, lc = 0;
	const char* fa = poolToken(pool, a, la);
	const char* fc = poolToken(pool, c, lc);
	if (la == bar)
		pfA = fa;
	if (lc == bar)
		pfC = fc;
}
inline void genMelody(const theory::Scale& sc, int root, int style, uint32_t seed, float amount, Seq::Step* out, int& length, int& rate,
                      int sub = -2) {
	const GenStyleDef& d = genStyle(style);
	LineDice dice(seed ^ 0x3E10D7u);
	rate = d.rate;
	// (corr melodie, M19) four bars: the motif A B A C (32 steps of sixteenths held two bars:
	// A then C, no A again)
	length = 4 * stepsPerBar(d.rate);
	length = length < Seq::kSavedSteps ? Seq::kSavedSteps : (length > Seq::kSteps ? Seq::kSteps : length);
	// (lot2012 scanopee) the progression from the style's pool (a dominant, a substitute: its degree)
	// (lot2012 styles2) the sub-genre's progressions when the style has some
	if (sub == -2)
		sub = subOf(style, seed);
	const SubGenre* sg = subGenre(style, sub);
	const int nProg = sg ? static_cast<int>(std::strlen(sg->progs)) : poolCount(stylePool(style).prog);
	int progAt = dice.below(nProg > 0 ? nProg : 1);
	if (sg)
		progAt = subItem(sg->progs, progAt);
	const PoolProg pr = poolProg(stylePool(style).prog, progAt);
	const int dur = pr.dur > 0 && pr.dur <= 32 ? pr.dur : d.chordSteps;
	int chordDeg[Seq::kSteps];
	for (int i = 0; i < Seq::kSteps; i++)
		chordDeg[i] = theory::progressionDegree(sc, poolDegree(pr.code[(i / dur) % pr.n]));
	const int center = sc.size;  // an octave above the tonic
	const int st = style < 0 ? 0 : (style >= GS_COUNT ? GS_COUNT - 1 : style);
	const char *pfA = nullptr, *pfC = nullptr;
	meloFigures(st, seed, sub, amount, pfA, pfC);
	melodyWrite(sc, root, d, dice, amount, chordDeg, length, center, center - sc.size / 2 - 1, center + sc.size - 1, out, kMeloFeel[st][0], kMeloFeel[st][1],
	            pfA, pfC);
}
/// (2026-12-10) SON 2's melody (+MELO) answering SON 1's line `up` (chords or
/// a melody): over the degree of the chord that sounds there, above the chords,
/// below a melody (a counter-line).
inline void genMelodyOver(const theory::Scale& sc, int root, int style, uint32_t seed, float amount, const Seq::Step* up, int length, Seq::Step* out,
                          int sub = -2) {
	const GenStyleDef& d = genStyle(style);
	LineDice dice(seed ^ 0x6E1A5u);
	length = length < 1 ? 1 : (length > Seq::kSteps ? Seq::kSteps : length);
	int chordDeg[Seq::kSteps];
	int top = -1000, bottom = 1000;
	for (int i = 0; i < length; i++)
		for (int k = 0; k < Seq::kNotes && k < up[i].count; k++)
			if (up[i].note[k] >= 0) {
				top = up[i].note[k] > top ? up[i].note[k] : top;
				bottom = up[i].note[k] < bottom ? up[i].note[k] : bottom;
			}
	// The chord sounding at each step: the last struck at or before it, round the line.
	for (int i = 0; i < length; i++) {
		int deg = 0;
		for (int k = 0; k < length; k++) {
			int j = ((i - k) % length + length) % length;
			if (up[j].count > 0) {
				deg = degreeOf(sc, root, chordOf(up[j]));
				break;
			}
		}
		chordDeg[i] = deg;
	}
	const int last = chordDeg[length - 1];
	for (int i = length; i < Seq::kSteps; i++)
		chordDeg[i] = last;
	int center;
	if (top < 0)
		center = sc.size;
	else if (lineIsMelodic(up, length)) {
		center = theory::pitchToDegree(sc, root, bottom - 60) - 3;  // under the melody
		center = center < -sc.size ? -sc.size : (center > sc.size / 2 ? sc.size / 2 : center);
	}
	else {
		center = theory::pitchToDegree(sc, root, top - 60) + 2;  // over the chords
		center = center < sc.size ? sc.size : (center > 2 * sc.size ? 2 * sc.size : center);
	}
	const int st = style < 0 ? 0 : (style >= GS_COUNT ? GS_COUNT - 1 : style);
	const char *pfA = nullptr, *pfC = nullptr;
	meloFigures(st, seed, sub, amount, pfA, pfC);  // (lot2012 styles2) a phrase of the style
	melodyWrite(sc, root, d, dice, amount, chordDeg, length, center, center - sc.size / 2 - 1, center + sc.size / 2 + 1, out, kMeloFeel[st][0], kMeloFeel[st][1],
	            pfA, pfC);
}

/// LOWER's line answering the chords `up` (the same length and rate): the
/// bass of the style on the root of the chord that sounds, or an arpeggio of
/// that chord.
inline void genLower(const theory::Scale& sc, int root, int style, int kind, uint32_t seed, float amount, const Seq::Step* up, int length,
                     Seq::Step* out, int sub = -2) {
	if (kind == LN_MELO) {  // (2026-12-10) a melody of its own
		genMelodyOver(sc, root, style, seed, amount, up, length, out, sub);
		return;
	}
	const GenStyleDef& d = genStyle(style);
	LineDice dice(seed ^ 0x51ED27u);
	for (int i = 0; i < Seq::kSteps; i++)
		out[i] = Seq::Step();
	int bar = stepsPerBar(d.rate);
	int bars = (length + bar - 1) / bar;
	int arpAt = 0, lastPc = -1;
	// (lot2012 scanopee) +ARP: its rhythm drawn (the style's bar, or a bar of the pool near
	// its density: rests, ratchets), its direction (up as before, down, up and down); dice
	// of their own (the bass draws as before)
	LineDice adice(seed ^ 0xA2F1u);
	const char* arpPool = bar == 8 ? kArpPool8 : kArpPool16;
	int arpFig[2] = {-1, -1};  // -1: the style's own bar
	int arpDir = 0;
	if (kind == LN_ARP) {
		int own = 0;
		for (int j = 0; j < bar && d.arp[j]; j++)
			own += d.arp[j] != '.' ? 1 : 0;
		int closeBy[16], nNear = 0;
		const int nPool = poolCount(arpPool);
		for (int t = 0; t < nPool && nNear < 16; t++) {
			int len = 0, dens = 0;
			const char* f = poolToken(arpPool, t, len);
			for (int j = 0; j < len; j++)
				dens += f[j] != '.' ? 1 : 0;
			if (len == bar && (dens - own) * (dens - own) * 16 <= bar * bar * 3)  // within 43 % of a bar
				closeBy[nNear++] = t;
		}
		for (int f = 0; f < 2; f++)
			arpFig[f] = nNear > 0 && adice.chance(0.65f) ? closeBy[adice.below(nNear)] : -1;
		arpDir = adice.below(3);
	}
	// (lot2012 styles2) the bass: two figures drawn from the style's eight (linePool; the
	// sub-genre's when it has some), dice of their own (the bar's choice draws as before)
	LineDice bdice(seed ^ 0xB4A5u);
	const char* bassPool = linePool(style).bass;
	const SubGenre* sg = subGenre(style, sub == -2 ? subOf(style, seed) : sub);
	int bassFig[2] = {0, 1};
	pickTwo(bdice, sg ? static_cast<int>(std::strlen(sg->bass)) : poolCount(bassPool), sg ? sg->bass : nullptr, amount, bassFig[0], bassFig[1]);
	for (int b = 0; b < bars; b++) {
		bool second = (b == bars - 1 && dice.chance(0.3f + 0.6f * amount)) || dice.chance(0.3f * amount);
		const char* fig = kind == LN_ARP ? d.arp : d.bass[second ? 1 : 0];
		if (kind != LN_ARP) {
			int len = 0;
			const char* f = poolToken(bassPool, bassFig[second ? 1 : 0], len);
			if (len == bar)
				fig = f;
		}
		if (kind == LN_ARP && arpFig[second ? 1 : 0] >= 0) {
			int len = 0;
			fig = poolToken(arpPool, arpFig[second ? 1 : 0], len);
		}
		for (int j = 0; j < bar; j++) {
			int i = b * bar + j;
			if (i >= length)
				break;
			char f = fig[j];
			if (f == '-' && kind != LN_ARP) {  // (lot2012 styles2) the note before held
				if (i > 0 && (out[i - 1].count > 0 || out[i - 1].tie))
					out[i].tie = 1;
				continue;
			}
			if (f == '.' || f == ' ' || f == '-' || f == 0)
				continue;
			theory::Chord ch;
			int pc = rootAt(sc, root, up, length, i, &ch);
			if (pc < 0)
				continue;
			Seq::Step& s = out[i];
			if (kind == LN_ARP) {
				if (ch.size <= 0)
					continue;
				if (pc != lastPc)
					arpAt = 0;
				// (lot2012 scanopee) the direction: up (as before), down, up and down
				const int span = 2 * ch.size;
				int at = arpAt % span;
				if (arpDir == 1)
					at = span - 1 - at;
				else if (arpDir == 2 && span > 2)
					at = arpAt % (2 * span - 2) < span ? arpAt % (2 * span - 2) : 2 * span - 2 - arpAt % (2 * span - 2);
				int n = ch.pitches[at % ch.size] + 60 + 12 * (at / ch.size);
				arpAt++;
				s.note[0] = static_cast<int8_t>(n < 0 ? 0 : (n > 127 ? 127 : n));
				s.count = 1;
				s.vel = static_cast<uint8_t>(f == 'X' ? 112 : (j == 0 ? 100 : 86));
				s.gate = 85;
				if (f == '2' || f == '3')
					s.ratch = static_cast<uint8_t>(f - '0');  // a ratchet
			}
			else {
				int n = 36 + pc;  // C2..B2
				if (f == 'o')
					n += 12;
				else if (f == 'f')
					n = lineNote(sc, root, n + 7);
				else if (f == 't') {  // (lot2012 styles2) the chord's third (else its fifth)
					int third = 7;
					for (int k = 0; k < ch.size; k++) {
						const int iv = theory::floorMod(ch.pitches[k] - ch.root, 12);
						if (iv == 3 || iv == 4)
							third = iv;
					}
					n = third == 7 ? lineNote(sc, root, n + 7) : n + third;
				}
				else if (f == 'p')  // (lot2012 styles2) the tonic of the key, a pedal
					n = 36 + theory::floorMod(theory::degreePitch(sc, root, 0), 12);
				else if (f == 'w') {  // (lot2012 styles2) into the next root: a half step under, a step above
					int to = (b + 1) * bar;
					for (int k = j + 1; k < bar; k++)
						if (fig[k] == 'r' || fig[k] == 'p') {
							to = b * bar + k;
							break;
						}
					int npc = rootAt(sc, root, up, length, to % length);
					npc = npc < 0 ? pc : npc;
					n = bdice.chance(0.5f) ? 36 + npc - 1 : lineNote(sc, root, 36 + npc + 2);
					if (n < 36)
						n += 12;
				}
				s.note[0] = static_cast<int8_t>(n);
				s.count = 1;
				s.vel = static_cast<uint8_t>(j == 0 || (j > 0 && (fig[j - 1] == '.' || fig[j - 1] == '-')) ? 110 : 96);
				s.gate = d.bassGate;
			}
			lastPc = pc;
		}
	}
}

// --- (lot2012 mesure2b) THE LINES IN THE RACK'S METER --------------------------------------
// The generators above write 4/4 bars (stepsPerBar: 16 sixteenths, 8 eighths for the slow
// styles). Not in 4/4, GEN draws them so and projects them by role onto the meter's bars
// (core/MeterGen.hpp): a chord held over the bar is held over the meter's bar, a change on
// beat 3 lands on the third beat of a 3/4, an arpeggio rolls in triplet eighths in 6/8 and
// 12/8. In 4/4 nothing changes (none of this runs).
namespace meterlines {
inline int kindOf(const Seq::Step& s) { return s.count > 0 ? 1 : (s.tie ? 2 : 0); }
inline Seq::Step restStep() { return Seq::Step(); }
inline Seq::Step tieStep(const Seq::Step&) {
	Seq::Step t;
	t.tie = 1;
	return t;
}
/// The bars of a line of `length` steps of the generators' 4/4 bar `per` to draw again in
/// the meter (0: none, 4/4 or a length of no whole 4/4 bar); `out` its length in the meter.
inline int freshBars(int length, int per, int& out) {
	const int id = core::meter::id();
	out = length;
	if (core::meter::def(id).steps == 16 || per <= 0 || length <= 0 || length % per)
		return 0;
	const int spb = core::metergen::barSteps(id, per);
	int bars = length / per;
	while (bars > 1 && bars * spb > Seq::kSteps)
		bars = bars % 2 == 0 ? bars / 2 : bars - 1;
	if (bars * spb > Seq::kSteps)
		return 0;
	out = bars * spb;
	return bars;
}
/// The bars of a line of the meter (`length` steps, `per` a 4/4 bar) a generator over it
/// reads back in 4/4 (0: none, the line is not in the meter's bars).
inline int meterBars(int length, int per) {
	const int id = core::meter::id();
	const int spb = core::metergen::barSteps(id, per);
	if (core::meter::def(id).steps == 16 || spb <= 0 || length <= 0 || length % spb || length / spb * per > Seq::kSteps)
		return 0;
	return length / spb;
}
/// `bars` bars of `per` steps of `st` onto the meter's bars, in place; the steps after
/// them blank.
inline void project(Seq::Step* st, int bars, int per) {
	const int id = core::meter::id();
	const int n = bars * core::metergen::barSteps(id, per);
	Seq::Step tmp[Seq::kSteps];
	for (int i = 0; i < bars * per && i < Seq::kSteps; i++)
		tmp[i] = st[i];
	core::metergen::project(tmp, bars, st, id, kindOf, restStep, tieStep, per);
	for (int i = n; i < Seq::kSteps; i++)
		st[i] = Seq::Step();
}
}  // namespace meterlines

/// A line genChords / genMelody wrote (`length`, `rate` theirs) put in the meter's bars.
inline void linesToMeter(Seq::Step* st, int& length, int rate) {
	const int per = stepsPerBar(rate);
	int out = length;
	const int bars = meterlines::freshBars(length, per, out);
	if (bars <= 0)
		return;
	meterlines::project(st, bars, per);
	length = out;
}
/// genMelodyOver / genLower over a line `up` of the meter: `up` read back in 4/4 bars, the
/// line drawn there, projected onto the meter. In 4/4 (or `up` of another length): as ever.
template <class Gen>
inline void overInMeter(int style, const Seq::Step* up, int length, Seq::Step* out, Gen gen) {
	const int per = stepsPerBar(genStyle(style).rate);
	const int bars = meterlines::meterBars(length, per);
	if (bars <= 0) {
		gen(up, length);
		return;
	}
	Seq::Step virt[Seq::kSteps];
	core::metergen::unproject(up, bars, virt, core::meter::id(), meterlines::kindOf, meterlines::restStep, meterlines::tieStep, per);
	for (int i = bars * per; i < Seq::kSteps; i++)
		virt[i] = Seq::Step();
	gen(virt, bars * per);
	meterlines::project(out, bars, per);
}
inline void genMelodyOverM(const theory::Scale& sc, int root, int style, uint32_t seed, float amount, const Seq::Step* up, int length, Seq::Step* out,
                           int sub = -2) {
	overInMeter(style, up, length, out, [&](const Seq::Step* u, int l) { genMelodyOver(sc, root, style, seed, amount, u, l, out, sub); });
}
inline void genLowerM(const theory::Scale& sc, int root, int style, int kind, uint32_t seed, float amount, const Seq::Step* up, int length,
                      Seq::Step* out, int sub = -2) {
	overInMeter(style, up, length, out, [&](const Seq::Step* u, int l) { genLower(sc, root, style, kind, seed, amount, u, l, out, sub); });
}

/// (lot2012 mesure3) MUTATE of a line of the meter (`in`, `n` steps of the meter's bars):
/// read back in 4/4 bars, varied there by `mut(virt, steps)` (which writes `out`) as ever
/// (its chords per bar, its cells of a beat), projected back: the cells are the meter's
/// beats. A step whose 4/4 place the variation left as it was keeps the line's step as it
/// is. In 4/4 (or a line of no whole bar of the meter): `mut(in, n)` as ever.
template <class Mut>
inline void mutateInMeter(int style, const Seq::Step* in, int n, Seq::Step* out, Mut mut) {
	const int per = stepsPerBar(genStyle(style).rate);
	const int bars = meterlines::meterBars(n, per);
	if (bars <= 0) {
		mut(in, n);
		return;
	}
	const int id = core::meter::id();
	Seq::Step virt[Seq::kSteps], o16[Seq::kSteps], proj[Seq::kSteps];
	core::metergen::unproject(in, bars, virt, id, meterlines::kindOf, meterlines::restStep, meterlines::tieStep, per);
	for (int i = bars * per; i < Seq::kSteps; i++)
		virt[i] = Seq::Step();
	mut(virt, bars * per);
	for (int i = 0; i < Seq::kSteps; i++)
		o16[i] = out[i];
	core::metergen::project(o16, bars, proj, id, meterlines::kindOf, meterlines::restStep, meterlines::tieStep, per);
	const int spb = core::metergen::barSteps(id, per);
	auto same = [&](int s) { return s < 0 || std::memcmp(&o16[s], &virt[s], sizeof(Seq::Step)) == 0; };
	bool prevSame = true;
	for (int i = 0; i < Seq::kSteps; i++) {
		if (i >= n) {
			out[i] = in[i];
			continue;
		}
		const int m = i / spb, j = i % spb;
		int alt = -1;
		const int s = core::metergen::srcStep(id, j, &alt, per);
		bool keep = prevSame;
		if (s >= 0) {
			keep = same(m * per + s) && (alt < 0 || same(m * per + alt));
			prevSame = keep;
		}
		out[i] = keep ? in[i] : proj[i];
	}
}

// --- MUTATE -------------------------------------------------------------------------------
/// The chords of a line: runs of steps where the same chord is struck again
/// (or held), from one change of chord to the next.
struct LineSegs {
	static constexpr int kMax = Seq::kSteps;
	int start[kMax], end[kMax];  // [start, end)
	int count = 0;
	void build(const Seq::Step* st, int length) {
		count = 0;
		int first = -1;
		for (int i = 0; i < length; i++)
			if (st[i].count > 0) {
				first = i;
				break;
			}
		if (first < 0)
			return;
		const Seq::Step* chord = nullptr;
		for (int i = first; i < length; i++) {
			if (st[i].count == 0)
				continue;
			if (!chord || !sameNotes(*chord, st[i])) {
				if (count > 0)
					end[count - 1] = i;
				start[count] = i;
				end[count] = length;
				count++;
				chord = &st[i];
			}
		}
	}
};

/// Voicing `v` of a chord: 1 = an inversion up, 2 = an inversion down, 3 = the
/// spread (every other voice an octave up), 4 = close (within an octave of the lowest).
inline theory::Chord revoice(theory::Chord c, int v) {
	if (c.size < 2)
		return c;
	switch (v) {
		case 1:
			c.pitches[0] += 12;
			c.sort();
			break;
		case 2:
			c.pitches[c.size - 1] -= 12;
			c.sort();
			break;
		case 3: theory::spread(c, 1); break;
		case 4:
			for (int i = 1; i < c.size; i++)
				while (c.pitches[i] - c.pitches[0] >= 12)
					c.pitches[i] -= 12;
			c.sort();
			break;
		default: break;
	}
	return c;
}

/// A variation of the chords of `anchor` (its `length` steps) into `out`,
/// at distance `amount` (0..1), of kind `kind` (MutKind). The first chord is
/// kept (the idea), the later ones change more; the steps past the length
/// are the anchor's.
inline void mutateChords(const theory::Scale& sc, int root, int style, uint32_t seed, float amount, int kind, const Seq::Step* anchor, int length,
                         Seq::Step* out, int voices = 0) {
	for (int i = 0; i < Seq::kSteps; i++)
		out[i] = anchor[i];
	amount = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	length = length < 1 ? 1 : (length > Seq::kSteps ? Seq::kSteps : length);
	LineDice dice(seed);
	const GenStyleDef& d = genStyle(style);
	LineSegs segs;
	segs.build(anchor, length);
	if (segs.count == 0 || amount <= 0.f)
		return;
	bool all = kind == MUT_ALL;
	theory::Register reg = lineRegister(sc, root);
	theory::Chord prev;
	for (int g = 0; g < segs.count; g++) {
		int a = segs.start[g], b = segs.end[g];
		// The later chords change more; the first one (the idea) least.
		float w = segs.count > 1 ? 0.35f + 0.65f * static_cast<float>(g) / static_cast<float>(segs.count - 1) : 0.6f;
		theory::Chord ch = chordOf(anchor[a]);
		// The idea (the first chord) stays as it is under all kinds at moderate amounts.
		// (corr melodie, M8) A line of one chord: the chord stays, its rhythm and
		// voicing move (else MUTATE did nothing there).
		bool idea = g == 0 && all && amount <= 0.5f && segs.count > 1;
		// CHORDS: a neighbour that shares two notes (a third away), or the dominant.
		if ((all || kind == MUT_CHORDS) && g > 0 && dice.chance((all ? 0.5f : 0.9f) * amount * w)) {
			int deg = degreeOf(sc, root, ch);
			static const int kMoves[4] = {2, -2, 4, 5};
			int nd = deg + kMoves[dice.below(4)];
			theory::ChordFlavor fl = ch.size >= 5 ? theory::ChordFlavor::Ninth : ch.size == 4 ? theory::ChordFlavor::Seventh : ch.size == 2 ? theory::ChordFlavor::Sparse : theory::ChordFlavor::Basic;
			if (fl == theory::ChordFlavor::Ninth && style != GS_DARKPSY && style != GS_FREE && theory::ninthRubs(sc, nd))
				fl = theory::ChordFlavor::Seventh;  // (corr melodie, M2)
			theory::Chord c = theory::buildChord(sc, root, nd, fl, 0);
			ch = prev.size > 0 ? theory::voiceLead(prev, c, &reg) : c;
		}
		// VOICING: an inversion, the spread, close.
		if ((all || kind == MUT_VOICING) && dice.chance((all ? 0.6f : 1.f) * amount * (all ? w : 1.f)) && !idea)
			ch = revoice(ch, 1 + dice.below(amount > 0.5f ? 4 : 2));
		ch = fitVoices(ch, voices);  // (lot2012 styles2) what the engine can hold, as GEN
		// The chord into its hits (their rhythm, velocity and gate kept).
		for (int i = a; i < b; i++)
			if (out[i].count > 0)
				chordInto(ch, out[i]);
		// RHYTHM: hits moved, added, taken away inside the chord (its first hit stays).
		if ((all || kind == MUT_RHYTHM) && !idea) {
			float p = (all ? 0.3f : 0.55f) * amount * (all ? w : 1.f);
			bool held = false;
			for (int i = a + 1; i < b; i++)
				held = held || out[i].tie;
			for (int i = a + 1; i < b; i++) {
				if (!dice.chance(p))
					continue;
				Seq::Step& s = out[i];
				if (s.count > 0) {
					StepLocks keep = s.locks;
					uint8_t vel = s.vel;
					s = Seq::Step();
					s.locks = keep;
					s.vel = vel;
					s.tie = held ? 1 : 0;
				}
				else {
					chordInto(ch, s);
					s.vel = 92;
					s.gate = held ? static_cast<uint8_t>(60) : out[a].gate;
				}
			}
		}
		// A passing chord at the end of a chord, towards the next one.
		if ((all || kind == MUT_CHORDS) && !idea && g + 1 < segs.count && b - a >= 4 && dice.chance((all ? 0.4f : 0.6f) * amount * w)) {
			theory::Chord next = chordOf(anchor[segs.start[g + 1]]);
			int nd = degreeOf(sc, root, next);
			int pd = dice.chance(0.5f) ? nd + 4 : nd + (dice.chance(0.5f) ? 1 : -1);
			theory::Chord pc = fitVoices(theory::voiceLead(ch, theory::buildChord(sc, root, pd, theory::ChordFlavor::Basic, 0), &reg), voices);
			int at = b - (b - a >= 8 ? 2 : 1);
			Seq::Step& s = out[at];
			if (s.count == 0 && !s.tie) {
				s.vel = 90;
				s.gate = d.gate ? d.gate : 90;
			}
			chordInto(pc, s);
			for (int i = at + 1; i < b; i++)
				if (out[i].count > 0)
					chordInto(pc, out[i]);
		}
		prev = ch;
	}
	// FILL: the last bar's end struck on every step (or every other), the voicing climbing.
	if (all ? dice.chance(0.25f * amount) : kind == MUT_FILL) {
		int bar = stepsPerBar(d.rate);
		int span = bar / 2 > length / 2 ? length / 2 : bar / 2;
		span = span < 2 ? (length < 2 ? length : 2) : span;
		int from = length - span;
		theory::Chord ch;
		rootAt(sc, root, out, length, from, &ch);
		int every = amount > 0.5f || kind == MUT_FILL ? 1 : 2;
		int climb = 0;
		for (int i = from; i < length; i++) {
			Seq::Step& s = out[i];
			if ((i - from) % every != 0) {
				if (s.count > 0) {
					StepLocks keep = s.locks;
					s = Seq::Step();
					s.locks = keep;
				}
				s.tie = 0;
				continue;
			}
			theory::Chord c = ch;
			for (int k = 0; k < climb; k++)
				c = revoice(c, 1);
			c = fitVoices(c, voices);  // (lot2012 styles2)
			climb++;
			chordInto(c, s);
			s.vel = static_cast<uint8_t>(80 + 40 * (i - from) / (span > 1 ? span - 1 : 1));
			s.gate = 45;
		}
	}
}

/// A variation of LOWER's line (a bass, an arpeggio): its notes an octave or
/// a fifth away, its rhythm, a fill; the first note of each bar kept.
inline void mutateLower(const theory::Scale& sc, int root, int style, uint32_t seed, float amount, int kind, const Seq::Step* anchor, int length,
                        Seq::Step* out) {
	for (int i = 0; i < Seq::kSteps; i++)
		out[i] = anchor[i];
	amount = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	length = length < 1 ? 1 : (length > Seq::kSteps ? Seq::kSteps : length);
	if (amount <= 0.f)
		return;
	LineDice dice(seed ^ 0xB0A55u);
	const GenStyleDef& d = genStyle(style);
	int bar = stepsPerBar(d.rate);
	bool all = kind == MUT_ALL;
	int lastNote = -1;
	for (int i = 0; i < length; i++) {
		float w = 0.4f + 0.6f * static_cast<float>(i) / static_cast<float>(length > 1 ? length - 1 : 1);
		Seq::Step& s = out[i];
		bool downbeat = i % bar == 0;
		if (s.count > 0)
			lastNote = s.note[0];
		if (downbeat)
			continue;
		// CHORDS / VOICING: the note an octave or a fifth away.
		if (s.count > 0 && (all || kind == MUT_CHORDS || kind == MUT_VOICING) && dice.chance((all ? 0.35f : 0.6f) * amount * w)) {
			static const int kMoves[4] = {12, -12, 7, -5};
			int move = kMoves[dice.below(kind == MUT_VOICING ? 2 : 4)];
			int n = s.note[0] + move;
			if (move % 12 != 0)
				n = lineNote(sc, root, n);
			n = n < 24 ? n + 12 : (n > 96 ? n - 12 : n);
			s.note[0] = static_cast<int8_t>(n);
		}
		// RHYTHM: a note taken away, a rest struck with the note before.
		if ((all || kind == MUT_RHYTHM) && dice.chance((all ? 0.2f : 0.4f) * amount * w)) {
			if (s.count > 0) {
				StepLocks keep = s.locks;
				s = Seq::Step();
				s.locks = keep;
			}
			else if (lastNote >= 0 && !s.tie) {
				s.note[0] = static_cast<int8_t>(lastNote);
				s.count = 1;
				s.vel = 92;
				s.gate = d.bassGate;
			}
		}
	}
	// FILL: the end of the last bar climbing (the note, its octave, the fifth above).
	if (all ? dice.chance(0.25f * amount) : kind == MUT_FILL) {
		int span = bar / 2 > length / 2 ? length / 2 : bar / 2;
		span = span < 2 ? (length < 2 ? length : 2) : span;
		int from = length - span, base = -1;
		for (int i = from; i >= 0 && base < 0; i--)
			if (out[i].count > 0)
				base = out[i].note[0];
		if (base < 0)
			base = 36;
		static const int kUp[8] = {0, 7, 12, 19, 24, 19, 12, 7};
		for (int i = from; i < length; i++) {
			Seq::Step& s = out[i];
			StepLocks keep = s.locks;
			s = Seq::Step();
			s.locks = keep;
			int up = kUp[(i - from) % 8], n = base + up;
			if (up % 12 != 0)
				n = lineNote(sc, root, n);
			s.note[0] = static_cast<int8_t>(n > 120 ? n - 24 : n);
			s.count = 1;
			s.vel = static_cast<uint8_t>(84 + 36 * (i - from) / (span > 1 ? span - 1 : 1));
			s.gate = 50;
		}
	}
	// (lot2012 fusion) A held bass (a root tied through the bar, a pedal: styles2's figures)
	// has nothing the passes above can move (they leave the downbeats and the tied steps):
	// MUTATE must still answer. One step off the downbeat is struck again (ALL, RHYTHM), or
	// one note leaves by an octave (CHORDS, VOICING, and a line with no step to strike).
	bool moved = kind == MUT_FILL;
	for (int i = 0; i < length && !moved; i++) {
		moved = out[i].count != anchor[i].count || out[i].vel != anchor[i].vel;
		for (int k = 0; k < out[i].count && !moved; k++)
			moved = out[i].note[k] != anchor[i].note[k];
	}
	if (!moved && (all || kind == MUT_RHYTHM)) {
		int at = -1, seen = 0, note = -1;
		for (int i = 1; i < length; i++)
			if (i % bar != 0 && out[i].count == 0 && dice.below(++seen) == 0)
				at = i;
		for (int i = at; i >= 0 && note < 0; i--)
			if (out[i].count > 0)
				note = out[i].note[0];
		if (at >= 0 && note >= 0) {
			Seq::Step& s = out[at];
			s.note[0] = static_cast<int8_t>(note);
			s.count = 1;
			s.vel = 92;
			s.gate = d.bassGate;
			s.tie = 0;
			moved = true;
		}
	}
	if (!moved) {
		int at = -1, seen = 0;
		for (int i = 0; i < length; i++)
			if (out[i].count > 0 && dice.below(++seen) == 0)
				at = i;
		if (at >= 0) {
			int n = out[at].note[0] + (out[at].note[0] >= 48 ? -12 : 12);
			out[at].note[0] = static_cast<int8_t>(n);
		}
	}
}

/// (2026-12-10) A variation of a melody (SON 1's line in MELODY, SON 2's in
/// +MELO): NOTES (the pad CHORDS) moves notes a degree or two along the scale,
/// VOICING an octave, RHYTHM takes a note away or strikes an empty step, FILL
/// climbs the scale at the end of the last bar. The first bar (the idea) is
/// kept under ALL at moderate amounts. One note a step, every note in the scale.
inline void mutateMelody(const theory::Scale& sc, int root, int style, uint32_t seed, float amount, int kind, const Seq::Step* anchor, int length,
                         Seq::Step* out) {
	for (int i = 0; i < Seq::kSteps; i++)
		out[i] = anchor[i];
	amount = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	length = length < 1 ? 1 : (length > Seq::kSteps ? Seq::kSteps : length);
	if (amount <= 0.f)
		return;
	LineDice dice(seed ^ 0x3E1D7u);
	const GenStyleDef& d = genStyle(style);
	const int bar = stepsPerBar(d.rate);
	const bool all = kind == MUT_ALL;
	const int from = all && amount <= 0.5f && length > bar ? bar : 0;  // the idea kept
	auto inRange = [](int n) {
		while (n < 36)
			n += 12;
		while (n > 96)
			n -= 12;
		return n;
	};
	auto clearAt = [&](int i) {
		StepLocks keep = out[i].locks;
		out[i] = Seq::Step();
		out[i].locks = keep;
		for (int k = i + 1; k < length && out[k].count == 0 && out[k].tie; k++)
			out[k].tie = 0;  // nothing left to hold
	};
	int lastNote = -1;
	for (int i = 0; i < from; i++)
		if (out[i].count > 0)
			lastNote = out[i].note[0];
	for (int i = from; i < length; i++) {
		const float w = 0.4f + 0.6f * static_cast<float>(i) / static_cast<float>(length > 1 ? length - 1 : 1);
		Seq::Step& s = out[i];
		if (s.count > 1)
			s.count = 1;  // one note a step
		// NOTES: a degree or two along the scale.
		if (s.count > 0 && (all || kind == MUT_CHORDS) && dice.chance((all ? 0.35f : 0.6f) * amount * w)) {
			static const int kMoves[4] = {1, -1, 2, -2};
			int deg = theory::pitchToDegree(sc, root, s.note[0] - 60) + kMoves[dice.below(amount > 0.5f ? 4 : 2)];
			s.note[0] = static_cast<int8_t>(inRange(theory::degreePitch(sc, root, deg) + 60));
		}
		// VOICING: an octave up or down.
		if (s.count > 0 && (all || kind == MUT_VOICING) && dice.chance((all ? 0.2f : 0.5f) * amount * w))
			s.note[0] = static_cast<int8_t>(inRange(s.note[0] + (dice.chance(0.5f) ? 12 : -12)));
		// RHYTHM: a note taken away (not a bar's first), an empty step struck with the note before.
		if ((all || kind == MUT_RHYTHM) && dice.chance((all ? 0.2f : 0.4f) * amount * w)) {
			if (s.count > 0 && i % bar != 0)
				clearAt(i);
			else if (s.count == 0 && !s.tie && lastNote >= 0) {
				s.note[0] = static_cast<int8_t>(lastNote);
				s.count = 1;
				s.vel = 90;
				s.gate = 65;
			}
		}
		if (s.count > 0) {
			if (!theory::inScale(sc, root, s.note[0] - 60))  // a note of the hand off the scale: on it
				s.note[0] = static_cast<int8_t>(inRange(theory::quantize(sc, root, s.note[0] - 60) + 60));
			lastNote = s.note[0];
		}
	}
	// FILL: the end of the last bar climbing the scale from the note before it.
	if (all ? dice.chance(0.25f * amount) : kind == MUT_FILL) {
		int span = bar / 2 > length / 2 ? length / 2 : bar / 2;
		span = span < 2 ? (length < 2 ? length : 2) : span;
		const int at = length - span;
		int base = -1;
		for (int i = at; i >= 0 && base < 0; i--)
			if (out[i].count > 0)
				base = out[i].note[0];
		int deg = theory::pitchToDegree(sc, root, (base < 0 ? 72 + root : base) - 60);
		for (int i = at; i < length; i++) {
			Seq::Step& s = out[i];
			StepLocks keep = s.locks;
			s = Seq::Step();
			s.locks = keep;
			s.note[0] = static_cast<int8_t>(inRange(theory::degreePitch(sc, root, deg + (i - at)) + 60));
			s.count = 1;
			s.vel = static_cast<uint8_t>(84 + 36 * (i - at) / (span > 1 ? span - 1 : 1));
			s.gate = 50;
		}
	}
}

// --- the patch ------------------------------------------------------------------------------
/// The steps of a line as a JSON array (Canopee::stepToJson each).
template <class StepJson>
inline void stepsJson(json::Writer& w, const Seq::Step* st, StepJson&& one) {
	w.raw("[");
	const int n = Seq::savedCount(st);  // (2026-11-19, MIX) 32, more only when used
	for (int i = 0; i < n; i++) {
		if (i)
			w.raw(",");
		w.raw(one(st[i]).c_str());
	}
	w.raw("]");
}

}  // namespace canopee
