// SPORE (lot 0812D, mental, 2026-12-08) — two more lead styles, after RIFF:
// MENTAL and ACIDCORE, the acid of the free party (ANALYSE_0712 SYNTHESE G1;
// Six ou Sept: the acid is the star, and the mental may be melodic). GEN of
// theirs plays the 303 (F_ACID on A, GenSound.hpp drawSounds), its drive a hard
// type BEFORE the filter (lot 0812 A7: inside the voice, the filter screams).
// Rows of data in the format of the fourth page (GenStyles4.hpp,
// genfig4::Style4), read through style4() as GenStyles6.hpp; their cries
// follow the sixteen of kCryRecipes. A last page of two on the pads.
// Read twice by Generator.hpp, as GenStyles6.hpp: first its macros, then its rows.

#ifndef SPORE_GENSTYLES7_MACROS
#define SPORE_GENSTYLES7_MACROS
#define SPORE_GENSTYLES7_ENUM GS_L_MENTAL, GS_L_ACIDCORE,
#define SPORE_GENSTYLES7_CASES case GS_L_MENTAL: case GS_L_ACIDCORE:
// GEN SOUND: the 303 first (imposed on A), its cousins for B.
#define SPORE_GENSTYLES7_RECIPES                                                                                                            \
	{{F_ACID, F_ACID, F_CMOS, F_MS20, F_SH101, F_SQUARE, F_ACID, F_FMHOT}, 8, 0.25f, 0.6f, 0.55f, 0.88f, 0.5f, 0.9f, 0.15f, 0.5f, 0.25f,  \
	 0.6f, 0.55f, 0.95f, 0.45f, 0.15f},                                                                                                    \
	    {{F_ACID, F_ACID, F_MS20, F_CMOS, F_RING, F_SQUARE, F_ACID, F_WASP}, 8, 0.2f, 0.55f, 0.65f, 0.95f, 0.6f, 1.f, 0.1f, 0.4f, 0.35f,   \
	     0.75f, 0.65f, 1.f, 0.35f, 0.15f},
#elif !defined(SPORE_GENSTYLES7_ROWS)
#define SPORE_GENSTYLES7_ROWS

namespace genfig7 {

// MENTAL: the melodic acid of the mental: a 303 riff in the scale that walks
//   (the root moves along the phrase, the approach before the bar), the
//   second figure an answer (the notes in the second half of the bar),
//   slides and accents, the octave now and then.
// ACIDCORE: the acid hammered: nearly every sixteenth, the root, the octave on
//   the off-beat, rolls, accents on most notes, slides everywhere.
constexpr genfig4::Style4 kStyles[2] = {
	{{{0.8f, 0.6f, 0.85f, 0.65f, 0.3f, 0.8f, 0.7f, 0.85f, 0.8f, 0.6f, 0.8f, 0.7f, 0.3f, 0.85f, 0.7f, 0.85f},
	  {0.7f, 0.4f, 0.75f, 0.5f, 0.3f, 0.7f, 0.5f, 0.6f, 0.9f, 0.6f, 0.85f, 0.8f, 0.6f, 0.9f, 0.8f, 0.9f}},
	 0.3f, 0.35f, false, 2, 0.1f, 0.05f, 0.05f, 0.6f, 0.6f, 1.f, true, true, 0, 0.6f, 1.f},
	{{{0.95f, 0.85f, 0.9f, 0.85f, 0.95f, 0.85f, 0.9f, 0.85f, 0.95f, 0.85f, 0.9f, 0.85f, 0.95f, 0.85f, 0.9f, 0.9f},
	  {0.95f, 0.9f, 0.8f, 0.9f, 0.95f, 0.9f, 0.8f, 0.9f, 0.95f, 0.9f, 0.8f, 0.9f, 0.95f, 0.9f, 0.9f, 0.95f}},
	 0.55f, 0.5f, true, 0, 0.f, 0.f, 0.15f, 0.8f, 0.7f, 0.9f, false, false, 0, 0.8f, 1.f},
};
constexpr const char* kNames[2] = {"MENTAL", "ACIDCORE"};
constexpr const char* kWhat[2] = {
	"mental acid lead: a 303 riff that walks, answers, slides",
	"acidcore lead: the 303 hammered, octaves, rolls, accents",
};
}  // namespace genfig7
#endif
