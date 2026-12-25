// SPORE — the fifth page of GEN's styles (reanalysis 3, 2026-11-19): the
// genres the 32 styles still did not reach, the owner's own two among them
// (PSYCHILL and DOWNTEMPO had no line of their own: DUB and REGGAE stood in),
// and the hard ones (MANQUES §2.1: the reverse bass of hardstyle). Rows of
// data in the format of the fourth page (GenStyles4.hpp, genfig4::Style4),
// read through style4() by Generator.hpp, Mutate.hpp, GenSound.hpp and
// PushSpore.hpp; their sounds (kSoundRecipes) are the macro at the end.
// Read twice by Generator.hpp: first (before the enum of the styles) for its
// macros, then inside namespace spore after GenStyles4.hpp for its rows.

#ifndef SPORE_GENSTYLES5_MACROS
#define SPORE_GENSTYLES5_MACROS
// The styles, appended to GenStyle (after KWAITO: a style saved keeps its number).
#define SPORE_GENSTYLES5_ENUM GS_HARDSTYLE, GS_DRILL, GS_PHONK, GS_HITECH, GS_GOA, GS_PSYCHILL, GS_DOWNTEMPO, GS_EBM,
#define SPORE_GENSTYLES5_CASES \
	case GS_HARDSTYLE: case GS_DRILL: case GS_PHONK: case GS_HITECH: case GS_GOA: case GS_PSYCHILL: case GS_DOWNTEMPO: case GS_EBM:
// GEN SOUND: their families (the first two twice as often) and ranges, in
// the format of GenSound.hpp's SoundRecipe. (DRILL's decays stop at 0.7 and
// BASIC is its last family: a BASIC held long drew -9.5 LUFS, out of the
// 9 LU of tests/test_r2_racine_foret.cpp r2_racine_gen_sound_levelled.)
#define SPORE_GENSTYLES5_RECIPES                                                                                                               \
	{{F_SUPERSAW, F_SAW, F_REESE, F_NEURO, F_FM, F_MS20, F_SQUARE, F_SUB808}, 8, 0.4f, 0.75f, 0.1f, 0.4f, 0.2f, 0.6f, 0.3f, 0.6f, 0.4f, 0.8f,  \
	 0.4f, 0.8f, 0.05f, 0.25f},                                                                                                                 \
	    {{F_SUB808, F_SINE, F_SUB808, F_TRI, F_FM, F_DUB, F_SQUARE, F_BASIC}, 8, 0.35f, 0.7f, 0.05f, 0.3f, 0.05f, 0.35f, 0.4f, 0.7f, 0.1f,    \
	     0.4f, 0.3f, 0.7f, 0.8f, 0.2f},                                                                                                       \
	    {{F_SUB808, F_FM, F_SQUARE, F_SAW, F_CZ, F_MS20, F_BASIMILUS, F_DPO}, 8, 0.35f, 0.75f, 0.05f, 0.35f, 0.1f, 0.45f, 0.35f, 0.7f, 0.5f,   \
	     0.9f, 0.4f, 0.8f, 0.5f, 0.25f},                                                                                                        \
	    {{F_FM, F_SYNC, F_SQUARE, F_ROLLING, F_SAW, F_PROONE, F_SH101, F_WAVETABLE}, 8, 0.45f, 0.8f, 0.1f, 0.4f, 0.5f, 0.9f, 0.03f, 0.16f, 0.05f, \
	     0.35f, 0.3f, 0.7f, 0.f, 0.3f},  /* (corr rythme, C4) HITEC BS shorter, higher, FM and sync first: apart from PSYFULL and ACID (was ROLLING SAW FM ACID.., cut 0.28-0.6, dec 0.08-0.3) */ \
	    {{F_ACID, F_ROLLING, F_SAW, F_SH101, F_SQUARE, F_MS20, F_PROONE, F_SYNC}, 8, 0.3f, 0.65f, 0.3f, 0.7f, 0.45f, 0.85f, 0.15f, 0.45f,     \
	     0.05f, 0.35f, 0.35f, 0.8f, 0.2f, 0.3f},                                                                                                \
	    {{F_ROLLING, F_DUB, F_MOOG, F_SINE, F_WEST, F_TRI, F_SEM, F_WAVETABLE}, 8, 0.25f, 0.55f, 0.1f, 0.45f, 0.15f, 0.5f, 0.3f, 0.7f, 0.f,   \
	     0.25f, 0.2f, 0.6f, 0.4f, 0.3f},                                                                                                        \
	    {{F_MOOG, F_SINE, F_DUB, F_BASSGTR, F_SEM, F_TRI, F_PLUCKED, F_ARP2600}, 8, 0.25f, 0.55f, 0.05f, 0.35f, 0.05f, 0.35f, 0.4f, 0.8f, 0.f, \
	     0.3f, 0.2f, 0.5f, 0.45f, 0.25f},                                                                                                       \
	    {{F_SAW, F_SQUARE, F_MS20, F_PROONE, F_SH101, F_SYNC, F_ODYSSEY, F_ARP2600}, 8, 0.3f, 0.65f, 0.15f, 0.5f, 0.35f, 0.75f, 0.1f, 0.35f,  \
	     0.2f, 0.55f, 0.4f, 0.8f, 0.f, 0.3f},
#elif !defined(SPORE_GENSTYLES5_ROWS)
#define SPORE_GENSTYLES5_ROWS

namespace genfig5 {

// HARDSTYL: the reverse bass: one note on each off-beat, held to the next
//   kick, the kick alone on the beat (GEN SOUND gives it a swell: the attack
//   long, the release short, genfig5Shape below).
// DRILL: UK drill: the 808 sliding between syncopated notes, held, the
//   slides everywhere.
// PHONK: drift / Memphis phonk: the 808 on the kick's figure, distorted.
// HITECH: hi-tech psytrance: the rolling sixteenths at 180+, gaps and
//   bursts, very short.
// GOA: goa trance: rolling sixteenths that move, the octave on the off-beat,
//   the line walking (the root less often).
// PSYCHILL: psychill / psydub: slow, syncopated, round notes held into the
//   next, the octave on the off-beat, glides.
// DOWNTMPO: downtempo, trip-hop: few notes, held, warm, on the kick.
// EBM: electronic body music: straight eighths or sixteenths of a sequencer,
//   the octave on the off-beat.
constexpr genfig4::Style4 kStyles[8] = {
	{{{0.03f, 0.03f, 1.f, 0.03f, 0.03f, 0.03f, 1.f, 0.03f, 0.03f, 0.03f, 1.f, 0.03f, 0.03f, 0.03f, 1.f, 0.03f},
	  {0.03f, 0.03f, 1.f, 0.35f, 0.03f, 0.03f, 1.f, 0.35f, 0.03f, 0.03f, 1.f, 0.35f, 0.03f, 0.03f, 1.f, 0.35f}},
	 0.85f, 0.05f, false, 1, 0.7f, 0.f, 0.f, 0.4f, 0.9f, 0.05f, true, false, 1, 0.1f, 0.05f},
	{{{1.f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.7f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.6f, 0.03f, 0.4f, 0.03f},
	  {0.9f, 0.03f, 0.03f, 0.03f, 0.03f, 0.6f, 0.03f, 0.6f, 0.03f, 0.03f, 0.7f, 0.03f, 0.03f, 0.5f, 0.03f, 0.4f}},
	 0.5f, 0.25f, false, 3, 0.6f, 0.f, 0.08f, 0.6f, 0.7f, 0.9f, true, true, 0, 0.5f, 0.9f},
	{{{1.f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.7f, 0.03f, 0.8f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.6f, 0.2f},
	  {1.f, 0.03f, 0.6f, 0.03f, 0.03f, 0.03f, 0.6f, 0.03f, 1.f, 0.03f, 0.03f, 0.4f, 0.03f, 0.6f, 0.03f, 0.03f}},
	 0.7f, 0.2f, false, 2, 0.5f, 0.f, 0.05f, 0.8f, 0.5f, 0.5f, false, false, 2, 0.8f, 0.5f},
	{{{0.03f, 1.f, 1.f, 1.f, 0.03f, 1.f, 1.f, 1.f, 0.03f, 1.f, 1.f, 1.f, 0.03f, 1.f, 1.f, 1.f},
	  {0.03f, 0.9f, 0.9f, 0.3f, 0.03f, 0.9f, 0.4f, 0.9f, 0.03f, 0.9f, 0.9f, 0.3f, 0.03f, 0.9f, 0.4f, 0.9f}},
	 0.75f, 0.3f, false, 0, 0.f, 0.15f, 0.15f, 0.2f, 0.6f, 0.1f, true, false, 1, 0.1f, 0.1f},
	{{{0.03f, 0.95f, 0.9f, 0.95f, 0.03f, 0.95f, 0.9f, 0.95f, 0.03f, 0.95f, 0.9f, 0.95f, 0.03f, 0.95f, 0.9f, 0.95f},
	  {0.03f, 0.9f, 0.9f, 0.03f, 0.03f, 0.9f, 0.9f, 0.9f, 0.03f, 0.9f, 0.9f, 0.03f, 0.03f, 0.9f, 0.9f, 0.9f}},
	 0.5f, 0.5f, true, 0, 0.f, 0.1f, 0.05f, 0.3f, 0.6f, 0.2f, true, true, 1, 0.1f, 0.2f},
	{{{0.9f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.7f, 0.03f, 0.4f, 0.03f, 0.6f, 0.03f, 0.03f, 0.4f, 0.03f, 0.3f},
	  {0.8f, 0.03f, 0.5f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.7f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.6f, 0.03f}},
	 0.65f, 0.15f, true, 3, 0.5f, 0.1f, 0.f, 0.5f, 0.6f, 0.4f, true, true, 0, 0.5f, 0.4f},
	{{{1.f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.03f, 0.03f, 0.3f},
	  {0.9f, 0.03f, 0.03f, 0.4f, 0.03f, 0.03f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f}},
	 0.6f, 0.1f, false, 4, 0.7f, 0.05f, 0.f, 0.5f, 0.4f, 0.35f, true, true, 2, 0.6f, 0.35f},
	{{{1.f, 0.03f, 1.f, 0.03f, 1.f, 0.03f, 1.f, 0.03f, 1.f, 0.03f, 1.f, 0.03f, 1.f, 0.03f, 1.f, 0.03f},
	  {0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f}},
	 0.85f, 0.35f, true, 0, 0.f, 0.2f, 0.f, 0.8f, 0.4f, 0.05f, true, false, 0, 0.9f, 0.05f},
};
// (v2-spore) HITECH, GOA, PSYCHILL, DOWNTMPO: SPORE's lead styles have those names (GenStyles6.hpp); the bass ones "... BS".
constexpr const char* kNames[8] = {"HARDSTYL", "DRILL", "PHONK", "HITEC BS", "GOA BS", "PSYCH BS", "DOWNT BS", "EBM"};
constexpr const char* kWhat[8] = {
	"hardstyle: the reverse bass, one note on each off-beat, swelling",
	"UK drill: the 808 sliding between syncopated held notes",
	"phonk: the distorted 808 on the kick's figure",
	"hi-tech psy: rolling sixteenths at 180+, gaps and bursts",
	"goa trance: rolling sixteenths that walk, the octave off the beat",
	"psychill / psydub: slow, syncopated, round notes held, glides",
	"downtempo, trip-hop: few notes, held, warm, on the kick",
	"EBM: the straight eighths of a sequencer, the octave off the beat",
};
}  // namespace genfig5
#endif
