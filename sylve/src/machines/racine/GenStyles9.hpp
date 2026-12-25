// RACINE — the ninth page of GEN's styles (lot 2012 sbasses, 20/12; ANALYSE_FINALE3
// FICHE_synthes.md § 1: "classique : aucun style", "latin"): CLASSIC and LATIN,
// appended after TRANCE (a style saved keeps its number), named as the rack's
// genres (core/Genre.hpp: CLASSIC, WORLD). FUNK, DISCO and HOUSE were there.
// Rows of data in the format of the fourth page (GenStyles4.hpp, genfig4::Style4,
// read through style4()), and six figures each (kFigs: the seed picks one);
// their notes are their own (Generator.hpp):
//   CLASSIC: the basso continuo (a line that walks by steps between the chord's
//     notes), the pedal (the root repeated in eighths, the octave now and then)
//     or the Alberti bass (root, fifth, third, fifth), by the seed;
//   LATIN: the tumbao of salsa and son (nothing on the one, the fifth on the
//     "and" of two, the NEXT bar's root on four, held over the bar line: the
//     anticipation; the sequencer reads that note against the next chord, as
//     the walking bass's fourth beat), the bossa and the cumbia by the seed.
// Read twice by Generator.hpp, as GenStyles8.hpp: first its macros, then its rows.

#ifndef RACINE_GENSTYLES9_MACROS
#define RACINE_GENSTYLES9_MACROS
#define RACINE_GENSTYLES9_ENUM GS_CLASSIC, GS_LATIN,
#define RACINE_GENSTYLES9_CASES case GS_CLASSIC: case GS_LATIN:
// GEN SOUND. CLASSIC: round and woody (the cello and the harpsichord's left hand:
// plucked, the triangle, the sine, the Moog closed); LATIN: the baby bass and the
// electric bass, round, short.
#define RACINE_GENSTYLES9_RECIPES                                                                                                  \
	{{F_PLUCKED, F_BASSGTR, F_TRI, F_SINE, F_MOOG, F_SEM, F_BASIC, F_KOBOL}, 8, 0.25f, 0.5f, 0.0f, 0.25f, 0.05f, 0.3f, 0.35f, 0.75f, \
	 0.0f, 0.15f, 0.15f, 0.45f, 0.05f, 0.2f},                                                                                    \
	    {{F_BASSGTR, F_PLUCKED, F_MOOG, F_SINE, F_TRI, F_SEM, F_BASIC, F_MONOPOLY}, 8, 0.3f, 0.55f, 0.05f, 0.3f, 0.1f, 0.4f, 0.3f,  \
	     0.6f, 0.0f, 0.2f, 0.2f, 0.5f, 0.08f, 0.2f},
#elif !defined(RACINE_GENSTYLES9_ROWS)
#define RACINE_GENSTYLES9_ROWS

namespace genfig9 {

/// Six figures a style (a weight a sixteenth), the seed picks one.
constexpr float kFigs[2][6][16] = {
	// CLASSIC: the eighths; the quarters; quarter, two eighths; the dotted quarter
	// and its eighth; the half notes and their pickup; the eighths, a run of
	// sixteenths into the next bar.
	{{0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f},
	 {0.97f, 0.f, 0.f, 0.f, 0.97f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.f, 0.f, 0.97f, 0.f, 0.15f, 0.f},
	 {0.97f, 0.f, 0.f, 0.f, 0.97f, 0.f, 0.9f, 0.f, 0.97f, 0.f, 0.f, 0.f, 0.97f, 0.f, 0.9f, 0.f},
	 {0.97f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.95f, 0.f, 0.97f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.95f, 0.f},
	 {0.97f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.97f, 0.f, 0.f, 0.f, 0.3f, 0.f, 0.9f, 0.f},
	 {0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.9f, 0.95f, 0.9f}},
	// LATIN: the tumbao; the tumbao with the one; the tumbao and its pickup; the
	// bossa (the dotted quarter, the eighth); the cumbia (one and three, the
	// "and" of each); the son's 3-3-2 (the clave's side of three).
	{{0.05f, 0.f, 0.f, 0.f, 0.05f, 0.f, 0.97f, 0.f, 0.05f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.05f, 0.f},
	 {0.7f, 0.f, 0.f, 0.f, 0.05f, 0.f, 0.97f, 0.f, 0.05f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.05f, 0.f},
	 {0.05f, 0.f, 0.f, 0.f, 0.05f, 0.f, 0.97f, 0.f, 0.05f, 0.f, 0.85f, 0.f, 0.97f, 0.f, 0.05f, 0.f},
	 {0.97f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.9f, 0.f, 0.97f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.9f, 0.f},
	 {0.97f, 0.f, 0.05f, 0.f, 0.f, 0.f, 0.7f, 0.f, 0.97f, 0.f, 0.05f, 0.f, 0.f, 0.f, 0.7f, 0.f},
	 {0.97f, 0.f, 0.f, 0.9f, 0.f, 0.f, 0.9f, 0.f, 0.05f, 0.f, 0.f, 0.f, 0.97f, 0.f, 0.05f, 0.f}},
};
constexpr genfig4::Style4 kStyles[2] = {
	{{{0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f, 0.97f, 0.f},
	  {0.97f, 0.f, 0.f, 0.f, 0.97f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.f, 0.f, 0.97f, 0.f, 0.15f, 0.f}},
	 0.5f, 0.1f, false, 0, 0.f, 0.f, 0.f, 0.5f, 0.2f, 0.05f, true, true, 0, 0.5f, 0.05f},
	{{{0.05f, 0.f, 0.f, 0.f, 0.05f, 0.f, 0.97f, 0.f, 0.05f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.05f, 0.f},
	  {0.7f, 0.f, 0.f, 0.f, 0.05f, 0.f, 0.97f, 0.f, 0.05f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.05f, 0.f}},
	 0.5f, 0.1f, false, 6, 0.8f, 0.f, 0.f, 0.6f, 0.4f, 0.1f, true, false, 0, 0.5f, 0.1f},
};
constexpr const char* kNames[2] = {"CLASSIC", "LATIN"};
constexpr const char* kWhat[2] = {
	"classic: basso continuo, pedal or Alberti",
	"latin: the tumbao, the next bar's root on four",
};
}  // namespace genfig9
#endif
