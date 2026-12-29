#pragma once
// (lot2012 recolte2) THE STYLE OF RECOLTE'S STEPS GEN. Pure C++17, no Rack
// header, nothing allocated: the cuts of a break by the genre of the rack
// (core/RackGen.hpp: RECOLTE's styles are the rack's genres, by number).
//
// Each genre belongs to a family of cuts; each family has four templates of
// sixteen steps (repeated over the lane's pages: GRID BAR = a bar each),
// one drawn by the seed, then spiced as far as SL AMT with the family's own
// gesture (a stutter for jungle and tekno, a half speed for boom bap, a cut
// on the third sixteenth for swing, a reversal for psy and ambient...).
//
// A template token: "." = the loop as it is (no step), a hex digit q = that
// step of the sixteen plays there (its slice), then flags: r REV, s STUT,
// h HALF, c CUT; "-" = a silent step (CUT).
#include "../../core/RackGen.hpp"

#include <cstdint>

namespace breakgen {

enum Family { F_PSY, F_STRAIGHT, F_TEKNO, F_JUNGLE, F_BREAKS, F_BOOMBAP, F_SWING, F_AMBIENT, F_DUB, F_JAZZ, F_ELECTRO_SWING, F_CLASSIC, kFamilies };
constexpr int kTemplates = 4;
constexpr const char* kFamilyNames[kFamilies] = {"PSY", "STRAIGHT", "TEKNO", "JUNGLE", "BREAKS", "BOOMBAP", "SWING", "AMBIENT", "DUB", "JAZZ", "E-SWING", "CLASSIC"};

/// The family of the rack's genre `g` (core::rackgen::Genre); -1 = none.
inline int familyOf(int g) {
	using namespace core::rackgen;
	static const int8_t f[kGenres] = {
	    F_PSY,     F_PSY,      F_PSY,      F_PSY,   F_PSY,      F_AMBIENT, F_BOOMBAP, F_AMBIENT,  // FOREST..AMBIENT
	    F_DUB,     F_STRAIGHT, F_STRAIGHT, F_TEKNO, F_TEKNO,    F_TEKNO,   F_TEKNO,   F_STRAIGHT, // DUB..ACID
	    F_TEKNO,   F_TEKNO,                                                                      // MENTAL ACIDCORE
	    F_PSY,                                                                                   // PROG
	    F_DUB,     F_STRAIGHT, F_STRAIGHT, F_STRAIGHT, F_BOOMBAP,                                // DUBTECH HOUSE MINIMAL TRANCE TRIPHOP
	    F_BREAKS,  F_STRAIGHT, F_JUNGLE,   F_BREAKS, F_BOOMBAP,  F_SWING,   F_JUNGLE,  F_SWING,   // FUNK DISCO DNB BREAKS HIPHOP AFRO IDM WORLD
	    F_JAZZ,    F_ELECTRO_SWING, F_CLASSIC};                                                       // JAZZ SWING CLASSIC
	return g >= 0 && g < kGenres ? f[g] : -1;
}

inline const char* templ(int family, int i) {
	static const char* const t[kFamilies][kTemplates] = {
	    // PSY: the loop rolls; the end of the bar turned, repeated, stuttered
	    {". . . . . . . . . . . . . . . fs", ". . . . . . . . . . . . 0 1 2 3", "0 1 2 3 0 1 2 3 8 9 a b cr dr er fr",
	     ". . . . . . . . . . . . 0s 1s 2s 3s"},
	    // STRAIGHT (house, techno): the first beat again, the half bar again
	    {"0 1 2 3 0 1 2 3 0 1 2 3 0 1 2 3", "0 1 2 3 4 5 6 7 0 1 2 3 4 5 6 7", ". . . . . . . . . . . . 0 1 2 3",
	     ". . . . . . . . . . . . . . es es"},
	    // TEKNO: STUT on the fourth beat, the kick doubled
	    {". . . . . . . . . . . . cs cs cs cs", "0 1 2 3 0 1 2 3 8 9 a b cs cs cs cs", "0 1 0 1 4 5 4 5 8 9 8 9 cs cs es es",
	     "0 1 2 3 4 5 6 7 8 9 a b 0s 1s 0s 1s"},
	    // JUNGLE (amen): 1-1-3-2, the last one rolled
	    {"0 1 0 1 4 5 2 3 8 9 a b c d es es", "0 1 2 3 4 5 2 3 8 9 0 1 4 5 es es", "0 - 4 5 2 3 6 7 0 1 a b cs cs e f",
	     "0 1 6 7 4 5 2 3 8 9 6 7 c d e fr"},
	    // BREAKS (two-step, funk)
	    {"0 1 2 3 4 5 6 7 0 1 a b 4 5 6 7", "0 1 2 3 c d 6 7 8 9 a b c d e f", "0 1 4 5 2 3 6 7 0 1 4 5 c d e f",
	     "0 1 2 3 4 5 6 7 8 9 2 3 4 5 es es"},
	    // BOOMBAP (hip-hop, trip-hop): lazy, half speed, a beat let ring
	    {"0 1 2 3 4 5 6 - 8 9 a b 4 5 6 7", "0 1 2 3 4 5 6 7 0 1 2 3 4 5 er er", "0h 0h 2 3 4 5 6 7 8h 8h a b 4 5 6 7",
	     "0 1 2 3 4h 4h 6 7 0 1 2 3 ch ch e f"},
	    // SWING (afro, world): long-short, the third sixteenth of a beat silent
	    {"0 1 - 3 4 5 - 7 8 9 - b c d - f", "0 1 2 - 4 5 6 - 8 9 a - c d e -", "0 1 - 3 0 1 - 3 8 9 - b 4 5 - 7",
	     "0 0 - 3 4 4 - 7 8 8 - b c c - f"},
	    // AMBIENT (psychill): long, half speed, backwards
	    {"0h 1h 2h 3h 4h 5h 6h 7h 8 9 a b c d e f", ". . . . . . . . 8r 9r ar br cr dr er fr", "0 1 2 3 4 5 6 7 4r 5r 6r 7r 0r 1r 2r 3r",
	     "0h 0h 0h 0h . . . . 8h 8h 8h 8h . . . ."},
	    // DUB: holes and repeats, as an echo
	    {". . . . . . . . . . . . 8 9 8 9", "0 1 2 3 - - - - 8 9 a b - - - -", ". . . . 0 1 2 3 . . . . 0 1 2 3",
	     "0 1 2 3 4 5 6 7 8 9 a b 8 9 8 9"},
	    // JAZZ: leave the downbeat open, answer with a pickup or a displaced phrase.
	    {". . . 7 4 5 - 7 . . . b c d - 3", "0 1 - 7 . . . b 8 9 - 3 4 5 6 7", ". . . . 4 5 - b 8 9 a - . . . 7",
	     "0 1 2 - . . . 3 4 5 6 - 8 9 - b"},
	    // ELECTRO SWING: repeated kick, clipped offbeats and a rolled turnaround.
	    {"0 1 - 7 0 5 - 7 0 9 - b 0 d - fs", "0 - 6 7 0 - a b 0 - 6 7 c d es fs", "0 1 - 3 4 5 - 3 0 1 - 3 4 5 6s 7s",
	     "0 1 - b 0 5 - 7 0 1 - b c - es f"},
	    // CLASSIC: contiguous phrases, antecedent and answer, a sustained cadence.
	    {"0 1 2 3 8 9 a b 4 5 6 7 c d e f", "4 5 6 7 0 1 2 3 8 9 a b c d e f", "0 1 2 3 4 5 6 7 0 1 2 3 ch dh eh fh",
	     "8 9 a b 4 5 6 7 8 9 a b c d e f"}};
	return t[family >= 0 && family < kFamilies ? family : 0][i >= 0 && i < kTemplates ? i : 0];
}

/// (lot2012 styles3) THE GENRES THAT HAVE THEIR OWN FIGURES. A family's four templates
/// were all its genres could draw (FUNK = BREAKS, HIPHOP = TRIPHOP, AFRO = WORLD...):
/// each of these thirteen has six of its own, and GEN may take the first half of one
/// and the second half of another (a break is cut so). The other genres: the family's.
constexpr int kOwnTemplates = 6;
constexpr int kOwnGenres = 13;
inline int ownOf(int g) {
	using namespace core::rackgen;
	switch (g) {
		case G_FUNK: return 0;
		case G_BREAKS: return 1;
		case G_CLASSIC: return 2;
		case G_DOWNTEMPO: return 3;
		case G_TRIPHOP: return 4;
		case G_HIPHOP: return 5;
		case G_DUB: return 6;
		case G_DUBTECH: return 7;
		case G_DNB: return 8;
		case G_IDM: return 9;
		case G_AFRO: return 10;
		case G_WORLD: return 11;
		case G_JAZZ: return 12;
		default: return -1;
	}
}
inline const char* ownTempl(int own, int i) {
	static const char* const t[kOwnGenres][kOwnTemplates] = {
	    // FUNK: the one kept; the ghosts, the kick pushed, the answer of the last beat
	    {"0 1 2 3 4 5 6 7 0 1 a b 4 5 6 7", "0 1 2 3 4 5 2 3 8 9 a b 4 5 e f",
	     "0 1 0 3 4 5 6 7 8 9 0 b 4 5 6 f", "0 1 2 7 4 5 6 7 2 3 a b c d a b",
	     "0 1 2 3 4 7 6 7 8 9 a b 4 7 es f", "0 - 2 3 4 5 - 7 0 - a b 4 5 - 7"},
	    // BREAKS: the two-step turned round: snares doubled, the kick of the third beat early
	    {"0 1 2 3 c d 6 7 8 9 a b c d e f", "0 1 4 5 2 3 6 7 0 1 4 5 c d e f",
	     "0 1 2 3 4 5 6 7 8 9 2 3 4 5 es es", "0 1 2 3 4 5 a b 0 1 2 3 4 5 4 5",
	     "8 9 a b 4 5 6 7 0 1 a b 4 5 er fr", "0 1 a b 4 5 0 1 a b 4 5 0 1 c d"},
	    // CLASSIC: contiguous phrases: antecedent and answer, the sequence, the held cadence
	    {"0 1 2 3 8 9 a b 4 5 6 7 c d e f", "4 5 6 7 0 1 2 3 8 9 a b c d e f",
	     "0 1 2 3 4 5 6 7 0 1 2 3 ch dh eh fh", "8 9 a b 4 5 6 7 8 9 a b c d e f",
	     "0 1 2 3 0 1 2 3 4 5 6 7 4 5 6 7", "0 1 2 3 4 5 6 7 7r 6r 5r 4r 3r 2r 1r 0r"},
	    // DOWNTMPO: the loop laid back: a beat let ring, a hole, the end at half speed
	    {"0 1 2 3 4 5 6 7 8 9 a b ch ch eh eh", ". . . . 4 5 6 - . . . . 4 5 6 -",
	     "0h 0h 2 3 4 5 6 7 8h 8h a b 4 5 6 7", "0 1 2 3 4 5 6 7 0 1 2 3 4h 4h 6 7",
	     ". . . . . . - - 8 9 a b - - e f", "0 1 2 3 4h 4h 4h 4h 8 9 a b c d e f"},
	    // TRIPHOP: half speed and scratches back, the snare alone, the needle's stop
	    {"0h 0h 0h 0h 4 5 6 7 8h 8h 8h 8h 4 5 6 7", "0 1 2 3 4 5 6 7 8 9 a b 4r 5r 6 7",
	     "0 1 2 - 4h 4h 6 - 8 9 a - 4h 4h 6 7", "0 1 2 3 ch ch e f 0 1 a b ch ch e f",
	     "0h 0h 2 3 4 5 - - 8h 8h a b 4 5 er fr", "0 1 0 1 4 5 6 7 8 9 - - 4h 4h - -"},
	    // HIPHOP: the MPC's chops: the kick doubled, the snare of 2 on 4, the stop
	    {"0 1 2 3 4 5 6 - 8 9 a b 4 5 6 7", "0 1 0 1 4 5 6 7 0 1 a b 4 5 6 7",
	     "0 1 2 3 4 5 0 1 8 9 0 1 4 5 6 -", "0 1 - 0 4 5 - 0 8 9 0 - 4 5 - -",
	     "0 1 2 0 4 5 6 7 a b 0 0 4 5 es es", "8 9 a b 4 5 6 7 8 9 8 9 4 5 6 7"},
	    // DUB: holes and echoes: a beat answered softer (HALF), the drop-out
	    {"0 1 2 3 - - - - 8 9 a b - - - -", "0 1 2 3 4 5 6 7 8 9 a b 8 9 8 9",
	     ". . . . 0 1 2 3 . . . . 0 1 2 3", "0 1 - - 4 5 4 5 4 5 - - c d c d",
	     "- - - - 4 5 6 7 8 9 - - 8 9 - -", "0 1 2 3 4 5 - 4 5 - 4 5 - - - -"},
	    // DUBTECH: the loop held, one chop echoed every three sixteenths, the air opened
	    {". . . . . . . . . . . . 8 9 8 9", "0 1 2 3 0 1 2 3 8 9 a b 8 9 a b",
	     ". . 2 . . 2 . . 2 . . 2 . . 2 .", ". . . . . . . . - - a b - - a b",
	     "0 1 2 3 4 5 6 7 0 1 2 3 - - 6 7", ". . . . 6 7 - - . . . . 6 7 - -"},
	    // DNB: the amen of jungle: 1-1-3-2, the snares rolled, the last kick pushed
	    {"0 1 0 1 4 5 2 3 8 9 a b c d es es", "0 1 2 3 4 5 2 3 8 9 0 1 4 5 es es",
	     "0 1 6 7 4 5 2 3 8 9 6 7 c d e fr", "0 1 2 3 4 5 6 7 2 3 0 1 4 5 6 7",
	     "0 1 a b 4 5 6 7 a b a b 4 5 4s 4s", "8 9 a b 4 5 6 4 6 7 a b 4 5 6 4"},
	    // IDM: cut fine: single steps thrown, stutters, a run backwards, a stop
	    {"0 - 4 5 2 3 6 7 0 1 a b cs cs e f", "0 0s 4 1 - 6 2 2r 8 - c 9 cs 3 e -",
	     "0 1 2 3 3r 2r 1r 0r 8 9s 9s a c - es es", "4 0 5 0 6 0 7 0 c 8 d 8 e 8 fs fs",
	     "0 3 6 9 c f 2 5 8 b e 1 4 7 a d", "0h 0h 2s 2s 4 - 6r 5r 8h 8h as as c - er dr"},
	    // AFRO: long-short: the bell's 3-3-2 put on the cuts, the loop's hand drums turned
	    {"0 1 - 3 4 5 - 7 8 9 - b c d - f", "0 1 2 0 1 2 0 1 8 9 a 8 9 a 8 9",
	     "0 1 2 3 4 0 1 2 3 4 a b c d e f", "0 - 2 0 - 2 0 - 8 - a 8 - a c -",
	     "0 1 2 3 4 5 6 7 6 7 a b 6 7 e f", "0 1 - 3 0 1 - 3 8 9 - b 4 5 - 7"},
	    // WORLD: cycles of two threes and a two, a phrase answered, the last beat open
	    {"0 1 2 - 4 5 6 - 8 9 a - c d e -", "0 0 - 3 4 4 - 7 8 8 - b c c - f",
	     "0 1 2 3 4 5 0 1 2 3 4 5 c d e f", "8 9 a b 0 1 2 3 c d e f 4 5 6 -",
	     "0 1 2 0 1 2 6 7 8 9 a 8 9 a e f", "0 1 2 3 0 1 2 3 4 5 4 5 c - e -"},
	    // JAZZ: the downbeat left open, an answer displaced, the brush's pickup
	    {". . . 7 4 5 - 7 . . . b c d - 3", "0 1 - 7 . . . b 8 9 - 3 4 5 6 7",
	     ". . . . 4 5 - b 8 9 a - . . . 7", "0 1 2 - . . . 3 4 5 6 - 8 9 - b",
	     "- 1 2 3 . . . . - 9 a b . . 6 7", ". . 6 7 . . 2 3 8 9 - 7 . . - f"},
	};
	return t[own >= 0 && own < kOwnGenres ? own : 0][i >= 0 && i < kOwnTemplates ? i : 0];
}

/// A step of a template: `q` the step of the sixteen it plays (-1 = the loop as
/// it is), its flags (bit 0 REV, 1 HALF, 2 STUT, 3 CUT: RECOLTE's LaneFlag).
struct Cut {
	int8_t q = -1;
	uint8_t flags = 0;
	bool on = false;
};
/// The sixteen steps of the template `p`.
inline void parseText(const char* p, Cut out[16]) {
	for (int k = 0; k < 16; k++) {
		while (*p == ' ')
			p++;
		Cut c;
		if (*p == '.') {
			p++;
		}
		else {
			c.on = true;
			if (*p == '-') {  // a silent step
				c.flags |= 8;
				p++;
			}
			else if ((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f')) {
				c.q = static_cast<int8_t>(*p <= '9' ? *p - '0' : 10 + *p - 'a');
				p++;
			}
			for (; *p && *p != ' '; p++)
				c.flags |= *p == 'r' ? 1 : *p == 'h' ? 2 : *p == 's' ? 4 : *p == 'c' ? 8 : 0;
		}
		out[k] = c;
	}
}
/// The sixteen steps of template `i` of `family`.
inline void parse(int family, int i, Cut out[16]) { parseText(templ(family, i), out); }
/// (lot2012 styles3) Own figures `a` (the first half) and `b` (the second).
inline void parseOwn(int own, int a, int b, Cut out[16]) {
	Cut second[16];
	parseText(ownTempl(own, a), out);
	parseText(ownTempl(own, b), second);
	for (int k = 8; k < 16; k++)
		out[k] = second[k];
}
/// (lot 29) Templates `a` (the first half) and `b` (the second) of a family.
inline void parseHalves(int family, int a, int b, Cut out[16]) {
	Cut second[16];
	parse(family, a, out);
	parse(family, b, second);
	for (int k = 8; k < 16; k++)
		out[k] = second[k];
}
/// (lot 29) The answer of a bar: its last beat says something else than its template (a fill's
/// part in a phrase). `spice`: the family's flag, for the one that uses it.
constexpr int kAnswers = 8;
inline void answer(Cut c[16], int which, uint8_t spice) {
	auto play = [&](int k, int q, uint8_t flags = 0) {
		c[k].on = true;
		c[k].q = static_cast<int8_t>(q);
		c[k].flags = flags;
	};
	switch (which) {
		case 0: play(12, 12); play(13, 13); play(14, 12); play(15, 13); break;             // the beat's half, twice
		case 1: play(14, 0); play(15, 1); break;                                           // the next one comes early
		case 2: play(12, 4); play(13, 5); play(14, 4); play(15, 4, 4); break;              // the second beat's, rolled
		case 3: play(13, 12); play(14, 12); play(15, 13); break;                           // three of the same, then on
		case 4: play(14, 15, 1); play(15, 14, 1); break;                                   // it turns back
		case 5: play(12, 8); play(13, 9); play(14, 10, spice); play(15, 11, spice); break; // the third beat's, the family's way
		case 6: play(10, 8); play(11, 8); play(12, 12); play(13, 13); break;               // the push before the fourth beat
		default: play(12, 12); play(13, -1, 8); play(14, 6); play(15, 7); break;           // a breath, the pickup of the second
	}
}
/// The family's spice: the flag SL AMT adds here and there (STUT, HALF, CUT, REV).
inline uint8_t spiceOf(int family) {
	static const uint8_t s[kFamilies] = {1, 4, 4, 4, 4, 2, 8, 1, 8, 8, 4, 2};
	return s[family >= 0 && family < kFamilies ? family : 0];
}

}  // namespace breakgen
