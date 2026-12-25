// RACINE — the seventh page of GEN's styles (lot 0812D, mental, 2026-12-08):
// MENTAL and ACIDCORE, the owner's acid at 190-200 (Six ou Sept: acid mental,
// acidcore, acidtekno; ANALYSE_0712 SYNTHESE G1, s_mental, w_techno_mental).
// The acid is the star: GEN of these two always plays the 303 (F_ACID, A;
// GenSound.hpp drawSounds), its drive a hard type BEFORE the filter (the 303
// that screams in its own filter: Bodies.hpp's preFilter, lot 0812 A7).
// Rows of data in the format of the fourth page (GenStyles4.hpp,
// genfig4::Style4), read through style4() as GenStyles6.hpp. Two styles: a
// page of two (the pads after them are empty).
// Read twice by Generator.hpp, as GenStyles6.hpp: first its macros, then its rows.

#ifndef RACINE_GENSTYLES7_MACROS
#define RACINE_GENSTYLES7_MACROS
// The styles, appended to GenStyle (after AMBIENT: a style saved keeps its number).
#define RACINE_GENSTYLES7_ENUM GS_MENTAL, GS_ACIDCORE,
#define RACINE_GENSTYLES7_CASES case GS_MENTAL: case GS_ACIDCORE:
// GEN SOUND: the 303 first (drawSounds imposes it on A), its cousins for B
// now and then; high resonance, a deep envelope, short decays, hard accents.
#define RACINE_GENSTYLES7_RECIPES                                                                                                              \
	{{F_ACID, F_ACID, F_ACID, F_MS20, F_SH101, F_ACID, F_WASP, F_ACID}, 8, 0.2f, 0.55f, 0.65f, 0.92f, 0.55f, 0.95f, 0.12f, 0.45f, 0.35f, \
	 0.75f, 0.6f, 1.f, 0.35f, 0.1f},                                                                                                       \
	    {{F_ACID, F_ACID, F_ACID, F_WASP, F_MS20, F_ACID, F_SH101, F_ACID}, 8, 0.25f, 0.6f, 0.7f, 0.95f, 0.6f, 1.f, 0.08f, 0.35f, 0.45f,  \
	     0.85f, 0.7f, 1.f, 0.25f, 0.1f},
#elif !defined(RACINE_GENSTYLES7_ROWS)
#define RACINE_GENSTYLES7_ROWS

namespace genfig7 {

// MENTAL: acid mental at 190: the 303 runs on the sixteenths between the
//   kicks (the kick, long and tuned, is the bass), the line walks (it may be
//   melodic), slides and accents everywhere, octave jumps, a ratchet now and
//   then. AVOID the kick.
// ACIDCORE: acidcore at 200: harder and more repetitive: nearly every
//   sixteenth off the kick, the root hammered, the octave on the off-beats,
//   more ratchets, accents on most notes.
constexpr genfig4::Style4 kStyles[2] = {
	{{{0.04f, 0.85f, 0.9f, 0.8f, 0.04f, 0.85f, 0.9f, 0.7f, 0.04f, 0.9f, 0.85f, 0.85f, 0.04f, 0.8f, 0.9f, 0.9f},
	  {0.04f, 0.9f, 0.6f, 0.95f, 0.04f, 0.7f, 0.95f, 0.6f, 0.04f, 0.95f, 0.5f, 0.9f, 0.04f, 0.6f, 0.95f, 0.95f}},
	 0.45f, 0.4f, false, 1, 0.15f, 0.05f, 0.05f, 0.35f, 0.75f, 0.9f, true, true, 1, 0.1f, 1.f},
	{{{0.04f, 0.95f, 0.95f, 0.9f, 0.04f, 0.95f, 0.95f, 0.9f, 0.04f, 0.95f, 0.95f, 0.9f, 0.04f, 0.95f, 0.9f, 0.95f},
	  {0.04f, 0.9f, 0.95f, 0.95f, 0.04f, 0.9f, 0.95f, 0.95f, 0.04f, 0.9f, 0.95f, 0.8f, 0.04f, 0.95f, 0.95f, 0.95f}},
	 0.65f, 0.55f, true, 0, 0.f, 0.f, 0.12f, 0.45f, 0.85f, 0.7f, false, false, 1, 0.1f, 0.8f},
};
constexpr const char* kNames[2] = {"MENTAL", "ACIDCORE"};
constexpr const char* kWhat[2] = {
	"acid mental: the 303 between the kicks, slides, accents, octaves",
	"acidcore: every sixteenth off the kick, the root hammered, rolls",
};
}  // namespace genfig7
#endif
