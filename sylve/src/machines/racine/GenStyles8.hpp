// RACINE — the eighth page of GEN's styles (corr rythme, C16, 14/12; ANALYSE_FINALE
// rapports/genres.md § 3.4 and § 5.4): BOOMBAP, SWING, TRANCE, appended after
// ACIDCORE (a style saved keeps its number), named as the rack's genres.
// BOOMBAP and TRANCE: rows of data in the format of the fourth page
// (GenStyles4.hpp, genfig4::Style4), read through style4(). SWING: its row gives
// the rhythm (a note on each beat, now and then the triplet before the next),
// its notes are WALKING's (Generator.hpp: the fourth beat leads into the next
// bar's root, the chromatic approach of Step::semi).
// Read twice by Generator.hpp, as GenStyles7.hpp: first its macros, then its rows.

#ifndef RACINE_GENSTYLES8_MACROS
#define RACINE_GENSTYLES8_MACROS
#define RACINE_GENSTYLES8_ENUM GS_BOOMBAP, GS_SWING, GS_TRANCE,
// The rhythm from the row: the three.
#define RACINE_GENSTYLES8_CASES case GS_BOOMBAP: case GS_SWING: case GS_TRANCE:
// The notes from the row: SWING walks (WALKING's case).
#define RACINE_GENSTYLES8_NOTE_CASES case GS_BOOMBAP: case GS_TRANCE:
// GEN SOUND. BOOMBAP: round, low, long (the sampled bass of hip-hop: sine,
// the Moog, the bass guitar); SWING: the upright (WALKING's, plucked); TRANCE:
// the rolling off-beat saw of trance, tight and bright.
#define RACINE_GENSTYLES8_RECIPES                                                                                                    \
	{{F_MOOG, F_BASSGTR, F_SINE, F_MOOG, F_BASSGTR, F_TRI, F_SEM, F_PLUCKED}, 8, 0.25f, 0.5f, 0.05f, 0.3f, 0.1f, 0.4f, 0.45f, 0.8f, /* (corr2 rythme, R13) was + SUB808, DUB */ \
	 0.0f, 0.2f, 0.2f, 0.5f, 0.1f, 0.2f},                                                                                        \
	    {{F_PLUCKED, F_BASSGTR, F_BASIC, F_TRI, F_SEM, F_SINE, F_MONOPOLY, F_MOOG}, 8, 0.3f, 0.6f, 0.05f, 0.3f, 0.2f, 0.55f, 0.3f,  \
	     0.6f, 0.0f, 0.2f, 0.2f, 0.5f, 0.1f, 0.2f},                                                                               \
	    {{F_SAW, F_ROLLING, F_VIRUS, F_SH101, F_PROONE, F_SQUARE, F_SUPERSAW, F_ODYSSEY}, 8, 0.35f, 0.65f, 0.15f, 0.45f, 0.35f, 0.7f, \
	     0.1f, 0.3f, 0.05f, 0.3f, 0.3f, 0.6f, 0.05f, 0.3f},
#elif !defined(RACINE_GENSTYLES8_ROWS)
#define RACINE_GENSTYLES8_ROWS

namespace genfig8 {

// BOOMBAP (85-95): a round bass on the strong beats, long notes held over the
//   gaps, the root most of the time, the pickup before the three; FREE of the kick.
// SWING (120-200, a walking bass on the four): the four beats, the triplet
//   eighth before a beat now and then (the step before it, played soft).
//   The "and" of a beat at 10 %: with the kick AVOIDed (its beats all on the
//   kick) the line kept 2 notes in 64 steps (test_racine_gen: no slide at all).
// TRANCE (136-140): the off-beat bass (the kick on the beat, the bass on the
//   "and"), the root, short; the octave on a few; AVOID the kick.
constexpr genfig4::Style4 kStyles[3] = {
	{{{0.95f, 0.05f, 0.1f, 0.35f, 0.1f, 0.05f, 0.5f, 0.15f, 0.7f, 0.05f, 0.4f, 0.1f, 0.15f, 0.05f, 0.45f, 0.2f},
	  {0.95f, 0.05f, 0.05f, 0.1f, 0.4f, 0.05f, 0.15f, 0.5f, 0.8f, 0.05f, 0.1f, 0.35f, 0.1f, 0.05f, 0.3f, 0.15f}},
	 0.7f, 0.05f, false, 4, 0.7f, 0.1f, 0.f, 0.8f, 0.4f, 0.2f, true, true, 0, 0.6f, 0.15f},
	{{{0.97f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.1f, 0.12f, 0.97f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.1f, 0.15f},
	  {0.97f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.1f, 0.f, 0.97f, 0.f, 0.1f, 0.15f, 0.97f, 0.f, 0.1f, 0.f}},
	 0.3f, 0.f, false, 0, 0.f, 0.f, 0.f, 0.6f, 0.3f, 0.2f, true, false, 0, 0.6f, 0.2f},
	{{{0.f, 0.05f, 0.97f, 0.05f, 0.f, 0.05f, 0.97f, 0.05f, 0.f, 0.05f, 0.97f, 0.05f, 0.f, 0.05f, 0.97f, 0.2f},
	  {0.f, 0.05f, 0.97f, 0.4f, 0.f, 0.05f, 0.97f, 0.4f, 0.f, 0.05f, 0.97f, 0.4f, 0.f, 0.05f, 0.97f, 0.4f}},
	 0.85f, 0.15f, true, 0, 0.f, 0.f, 0.f, 0.3f, 0.8f, 0.1f, false, false, 1, 0.1f, 0.1f},
};
constexpr const char* kNames[3] = {"BOOMBAP", "SWING", "TRANCE"};
constexpr const char* kWhat[3] = {
	"boom bap: a round bass on the strong beats, long notes",
	"swing: a walking bass on the four, the next bar's root led to",
	"trance: the off-beat bass, the root, short",
};
}  // namespace genfig8
#endif
