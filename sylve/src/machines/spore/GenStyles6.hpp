// SPORE (v2-spore, 23/11) — THE LEAD STYLES of GEN: the two pages SPORE's
// pads show first (kGenStylePads), the styles the owner asked for: the psy
// ones (DARKPSY, HITECH, GOA, FULL-ON, FOREST), the free parties (TRIBE,
// TEKNO, HARDTEK), the hard ones (HARDCORE, HARD TECHNO, INDUS), the acid
// scream, and the chill ones (AMBIENT CRY, PSYCHILL, DOWNTEMPO), and RIFF (no
// genre). Rows of data in the format of the fourth page (GenStyles4.hpp,
// genfig4::Style4): a lead's figures, its pitches further from the root and
// higher, held screams, bursts. Their sounds: the recipes (GenSound.hpp, the
// macro below) and the cries (kCryRecipes, GenSound.hpp).
// Read twice by Generator.hpp, as GenStyles5.hpp: first its macros, then its rows.
// The bass styles of RACINE stay after them (pages 3..7 of the pads); five of
// them were renamed "... BS" so that a name saved means one style.

#ifndef SPORE_GENSTYLES6_MACROS
#define SPORE_GENSTYLES6_MACROS
#define SPORE_GENSTYLES6_ENUM                                                                                                       \
	GS_L_DARKPSY, GS_L_HITECH, GS_L_GOA, GS_L_TEKNO, GS_L_HARDCORE, GS_L_INDUS, GS_L_ACIDSCREAM, GS_L_AMBCRY, GS_L_FULLON, GS_L_FOREST, \
	    GS_L_TRIBE, GS_L_HARDTEK, GS_L_HARDTECHNO, GS_L_PSYCHILL, GS_L_DOWNTEMPO, GS_L_RIFF,
#define SPORE_GENSTYLES6_CASES                                                                                               \
	case GS_L_DARKPSY: case GS_L_HITECH: case GS_L_GOA: case GS_L_TEKNO: case GS_L_HARDCORE: case GS_L_INDUS:            \
	case GS_L_ACIDSCREAM: case GS_L_AMBCRY: case GS_L_FULLON: case GS_L_FOREST: case GS_L_TRIBE: case GS_L_HARDTEK:       \
	case GS_L_HARDTECHNO: case GS_L_PSYCHILL: case GS_L_DOWNTEMPO: case GS_L_RIFF:
// GEN SOUND: the families of each (SPORE's sources first) and the ranges of
// the filter (SoundRecipe of GenSound.hpp).
// (lot 0312) CHAOS in DARKPSY (once MS-20), INDUS (once DPO), FOREST (once X-MOD);
// PULSAR in GOA (once PPG), AMBIENT CRY (once TRI), PSYCHILL (once ACID).
// (lot 0312 petits) VIRUS in GOA (for SAW: PPG was PULSAR's) and FULL-ON (for SYNC), BYTEBEAT in
// HITECH (for SYNC) and INDUS (for TRAUTO: DPO was CHAOS's), WASP in TEKNO (for SH-101) and HARDTEK (for SAW).
// (lot 0312 theremine) THEREMIN took a place in AMBIENT CRY (HYPER: TRI was PULSAR's),
// PSYCHILL (SUPERSAW: ACID was PULSAR's) and DOWNTEMPO (was SEM).
// (lot 0412 rares2) RACINE's three rare ones, where their character is: POLIVOKS
// in DARKPSY (for TRAUTO) and HARD TECHNO (for SQUARE), KOBOL in TRIBE (for
// SYNC) and DOWNTEMPO (for TRI), XPANDER in AMBIENT CRY (for PPG) and FOREST
// (for EASEL); none of the places lot 0312 gave stirred.
#define SPORE_GENSTYLES6_RECIPES                                                                                                            \
	{{F_FMHOT, F_RING, F_CMOS, F_SYNTHI, F_HYPER, F_ACID, F_CHAOS, F_POLIVOKS}, 8, 0.3f, 0.7f, 0.3f, 0.75f, 0.3f, 0.8f, 0.2f, 0.6f, 0.2f, 0.6f, \
	 0.4f, 0.9f, 0.4f, 0.3f},                                                                                                              \
	    {{F_CMOS, F_ACID, F_FMHOT, F_SUPERSAW, F_RING, F_SAW, F_SQUARE, F_BYTEBEAT}, 8, 0.4f, 0.8f, 0.3f, 0.7f, 0.4f, 0.9f, 0.08f, 0.3f, 0.1f,     \
	     0.5f, 0.5f, 0.9f, 0.05f, 0.25f},                                                                                                    \
	    {{F_HYPER, F_SUPERSAW, F_ACID, F_TRAUTO, F_CMOS, F_VIRUS, F_SYNC, F_PULSAR}, 8, 0.4f, 0.75f, 0.2f, 0.6f, 0.4f, 0.8f, 0.15f, 0.45f,   \
	     0.05f, 0.35f, 0.4f, 0.8f, 0.2f, 0.3f},                                                                                               \
	    {{F_ACID, F_CMOS, F_MS20, F_SQUARE, F_SAW, F_RING, F_FMHOT, F_WASP}, 8, 0.25f, 0.6f, 0.5f, 0.85f, 0.5f, 0.9f, 0.15f, 0.5f, 0.2f,     \
	     0.6f, 0.5f, 0.95f, 0.3f, 0.2f},                                                                                                      \
	    {{F_HYPER, F_SUPERSAW, F_CMOS, F_FMHOT, F_SYNTHI, F_REESE, F_SAW, F_RING}, 8, 0.45f, 0.85f, 0.2f, 0.6f, 0.3f, 0.7f, 0.3f, 0.7f, 0.3f, \
	     0.8f, 0.4f, 0.8f, 0.5f, 0.3f},                                                                                                       \
	    {{F_RING, F_SYNTHI, F_FMHOT, F_CMOS, F_BASIMILUS, F_CHAOS, F_XMOD, F_BYTEBEAT}, 8, 0.3f, 0.7f, 0.3f, 0.7f, 0.3f, 0.8f, 0.1f, 0.4f, 0.3f,  \
	     0.8f, 0.4f, 0.9f, 0.05f, 0.3f},                                                                                                      \
	    {{F_ACID, F_ACID, F_CMOS, F_MS20, F_SQUARE, F_SH101, F_RING, F_FMHOT}, 8, 0.2f, 0.55f, 0.6f, 0.9f, 0.55f, 0.95f, 0.15f, 0.55f, 0.3f,  \
	     0.7f, 0.6f, 1.f, 0.4f, 0.15f},                                                                                                       \
	    {{F_ONDES, F_TRAUTO, F_THEREMIN, F_SINE, F_WEST, F_XPANDER, F_PULSAR, F_SYNTHI}, 8, 0.3f, 0.65f, 0.1f, 0.5f, 0.1f, 0.45f, 0.4f, 0.8f, 0.f, \
	     0.25f, 0.2f, 0.6f, 0.7f, 0.35f},                                                                                                     \
	    {{F_SUPERSAW, F_HYPER, F_ACID, F_CMOS, F_SAW, F_VIRUS, F_TRAUTO, F_FMHOT}, 8, 0.4f, 0.8f, 0.2f, 0.65f, 0.4f, 0.85f, 0.1f, 0.4f, 0.05f, \
	     0.4f, 0.4f, 0.8f, 0.15f, 0.3f},                                                                                                      \
	    {{F_SYNTHI, F_RING, F_FMHOT, F_ACID, F_TRAUTO, F_CMOS, F_XPANDER, F_CHAOS}, 8, 0.3f, 0.65f, 0.4f, 0.8f, 0.4f, 0.85f, 0.1f, 0.45f, 0.15f,  \
	     0.5f, 0.4f, 0.9f, 0.3f, 0.3f},                                                                                                       \
	    {{F_CMOS, F_ACID, F_SQUARE, F_RING, F_MS20, F_SAW, F_FMHOT, F_KOBOL}, 8, 0.35f, 0.7f, 0.3f, 0.7f, 0.3f, 0.8f, 0.15f, 0.45f, 0.2f,      \
	     0.6f, 0.4f, 0.8f, 0.2f, 0.25f},                                                                                                      \
	    {{F_ACID, F_CMOS, F_FMHOT, F_RING, F_MS20, F_SQUARE, F_HYPER, F_WASP}, 8, 0.3f, 0.7f, 0.45f, 0.85f, 0.45f, 0.9f, 0.1f, 0.4f, 0.3f,     \
	     0.7f, 0.5f, 0.95f, 0.25f, 0.2f},                                                                                                     \
	    {{F_CMOS, F_FMHOT, F_RING, F_HYPER, F_MS20, F_SAW, F_SYNTHI, F_POLIVOKS}, 8, 0.35f, 0.75f, 0.3f, 0.7f, 0.3f, 0.75f, 0.1f, 0.4f, 0.35f,  \
	     0.8f, 0.4f, 0.9f, 0.1f, 0.25f},                                                                                                      \
	    {{F_ONDES, F_HYPER, F_TRAUTO, F_WEST, F_THEREMIN, F_SINE, F_WAVETABLE, F_PULSAR}, 8, 0.35f, 0.7f, 0.1f, 0.5f, 0.2f, 0.6f, 0.3f, 0.7f,   \
	     0.f, 0.3f, 0.3f, 0.7f, 0.6f, 0.35f},                                                                                                 \
	    {{F_ONDES, F_TRAUTO, F_SINE, F_HYPER, F_WEST, F_KOBOL, F_THEREMIN, F_SYNTHI}, 8, 0.3f, 0.6f, 0.05f, 0.4f, 0.1f, 0.5f, 0.35f, 0.75f, 0.f,     \
	     0.25f, 0.2f, 0.6f, 0.6f, 0.3f},                                                                                                      \
	    {{F_CMOS, F_HYPER, F_FMHOT, F_RING, F_TRAUTO, F_ONDES, F_SYNTHI, F_ACID}, 8, 0.3f, 0.75f, 0.2f, 0.7f, 0.3f, 0.8f, 0.15f, 0.55f, 0.1f, \
	     0.5f, 0.4f, 0.85f, 0.3f, 0.3f},
#elif !defined(SPORE_GENSTYLES6_ROWS)
#define SPORE_GENSTYLES6_ROWS

namespace genfig6 {

// DARKPSY: dark psy lead: stabs off the kick, bursts of 32nds, a scream held.
// HITECH: hi-tech: the 16ths all through (the kick left), bursts, octaves.
// GOA: goa: a melody that rolls in 16ths and walks, the octave, the approach.
// TEKNO: tribe / tekno acid: a 16th riff on repeat, slides, accents.
// HARDCORE: the hoover's stabs on the off-beat, held into the next.
// INDUS: industrial: few hits on the eighths, metal, no slide.
// ACIDSCR: the acid scream: the 303's line pushed, slides and accents everywhere.
// AMB CRY: ambient: long held cries, a few notes, glides.
// FULL-ON: the rolling melodic 16ths of full-on, the octave off the beat.
// FOREST: forest psy: twisted, irregular, bursts and slides.
// TRIBE: tribal tekno: the 3-3-2 stabs, on the kick.
// HARDTEK: hardtek: the pushed 16ths, bursts.
// HARDTECH: hard techno: the off-beat stabs, short, low.
// PSYCHILL: psychill: slow melodic lines, held, glides, the approach.
// DOWNTMPO: downtempo: few held notes, warm.
// RIFF: no genre: a riff of the seed's own.
constexpr genfig4::Style4 kStyles[16] = {
	{{{0.03f, 0.35f, 0.6f, 0.2f, 0.03f, 0.4f, 0.2f, 0.65f, 0.03f, 0.3f, 0.6f, 0.2f, 0.05f, 0.6f, 0.5f, 0.7f},
	  {0.03f, 0.1f, 0.7f, 0.05f, 0.03f, 0.05f, 0.6f, 0.05f, 0.03f, 0.5f, 0.05f, 0.6f, 0.03f, 0.05f, 0.7f, 0.4f}},
	 0.35f, 0.3f, false, 4, 0.3f, 0.f, 0.2f, 0.5f, 0.8f, 0.3f, false, false, 1, 0.1f, 0.3f},
	{{{0.03f, 0.85f, 0.85f, 0.85f, 0.03f, 0.85f, 0.85f, 0.85f, 0.03f, 0.85f, 0.85f, 0.85f, 0.03f, 0.85f, 0.85f, 0.85f},
	  {0.03f, 0.9f, 0.4f, 0.9f, 0.03f, 0.9f, 0.9f, 0.4f, 0.03f, 0.9f, 0.4f, 0.9f, 0.03f, 0.9f, 0.9f, 0.9f}},
	 0.3f, 0.4f, false, 0, 0.f, 0.1f, 0.3f, 0.3f, 0.7f, 0.1f, false, false, 1, 0.1f, 0.1f},
	{{{0.5f, 0.85f, 0.8f, 0.85f, 0.4f, 0.85f, 0.8f, 0.85f, 0.5f, 0.85f, 0.8f, 0.85f, 0.4f, 0.85f, 0.8f, 0.85f},
	  {0.7f, 0.3f, 0.85f, 0.85f, 0.3f, 0.85f, 0.85f, 0.3f, 0.7f, 0.3f, 0.85f, 0.85f, 0.3f, 0.85f, 0.5f, 0.85f}},
	 0.25f, 0.35f, false, 1, 0.1f, 0.05f, 0.05f, 0.5f, 0.5f, 0.25f, true, true, 0, 0.6f, 0.25f},
	{{{0.9f, 0.4f, 0.7f, 0.5f, 0.8f, 0.4f, 0.7f, 0.6f, 0.9f, 0.4f, 0.7f, 0.5f, 0.8f, 0.5f, 0.7f, 0.7f},
	  {0.9f, 0.2f, 0.6f, 0.8f, 0.2f, 0.7f, 0.5f, 0.7f, 0.9f, 0.2f, 0.6f, 0.8f, 0.3f, 0.7f, 0.8f, 0.5f}},
	 0.5f, 0.3f, false, 1, 0.15f, 0.1f, 0.05f, 0.9f, 0.5f, 0.6f, false, false, 0, 0.8f, 0.6f},
	{{{0.03f, 0.03f, 0.95f, 0.05f, 0.03f, 0.03f, 0.95f, 0.1f, 0.03f, 0.03f, 0.95f, 0.05f, 0.03f, 0.3f, 0.95f, 0.1f},
	  {0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.03f, 0.95f, 0.5f}},
	 0.5f, 0.25f, false, 2, 0.5f, 0.f, 0.f, 0.5f, 0.9f, 0.5f, true, false, 1, 0.1f, 0.5f},
	{{{0.8f, 0.03f, 0.3f, 0.03f, 0.1f, 0.03f, 0.6f, 0.03f, 0.5f, 0.03f, 0.2f, 0.03f, 0.03f, 0.03f, 0.6f, 0.2f},
	  {0.7f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.7f, 0.03f, 0.03f, 0.4f}},
	 0.7f, 0.2f, false, 0, 0.f, 0.f, 0.1f, 0.9f, 0.5f, 0.f, false, false, 2, 0.7f, 0.f},
	{{{0.9f, 0.5f, 0.7f, 0.6f, 0.8f, 0.5f, 0.7f, 0.6f, 0.9f, 0.5f, 0.7f, 0.6f, 0.8f, 0.6f, 0.7f, 0.7f},
	  {0.9f, 0.3f, 0.6f, 0.8f, 0.3f, 0.7f, 0.5f, 0.7f, 0.9f, 0.3f, 0.6f, 0.8f, 0.4f, 0.7f, 0.8f, 0.5f}},
	 0.4f, 0.35f, false, 1, 0.2f, 0.05f, 0.f, 0.9f, 0.6f, 1.f, false, false, 0, 0.8f, 1.f},
	{{{0.9f, 0.02f, 0.02f, 0.02f, 0.02f, 0.02f, 0.02f, 0.02f, 0.3f, 0.02f, 0.02f, 0.02f, 0.02f, 0.02f, 0.1f, 0.02f},
	  {0.6f, 0.02f, 0.02f, 0.02f, 0.02f, 0.02f, 0.4f, 0.02f, 0.02f, 0.02f, 0.02f, 0.02f, 0.2f, 0.02f, 0.02f, 0.02f}},
	 0.3f, 0.3f, false, 15, 0.9f, 0.f, 0.f, 0.4f, 0.4f, 0.7f, true, true, 0, 0.5f, 0.7f},
	{{{0.03f, 0.9f, 0.5f, 0.9f, 0.03f, 0.9f, 0.5f, 0.9f, 0.03f, 0.9f, 0.5f, 0.9f, 0.03f, 0.9f, 0.9f, 0.9f},
	  {0.03f, 0.9f, 0.9f, 0.9f, 0.03f, 0.9f, 0.9f, 0.9f, 0.03f, 0.9f, 0.9f, 0.9f, 0.03f, 0.9f, 0.4f, 0.9f}},
	 0.3f, 0.4f, true, 0, 0.f, 0.1f, 0.05f, 0.3f, 0.6f, 0.2f, true, true, 1, 0.1f, 0.2f},
	{{{0.03f, 0.6f, 0.3f, 0.7f, 0.03f, 0.2f, 0.7f, 0.4f, 0.03f, 0.7f, 0.2f, 0.6f, 0.03f, 0.5f, 0.7f, 0.3f},
	  {0.03f, 0.3f, 0.7f, 0.2f, 0.03f, 0.7f, 0.3f, 0.6f, 0.03f, 0.2f, 0.6f, 0.7f, 0.03f, 0.7f, 0.2f, 0.6f}},
	 0.4f, 0.3f, false, 1, 0.15f, 0.1f, 0.25f, 0.4f, 0.7f, 0.5f, false, false, 1, 0.1f, 0.5f},
	{{{0.9f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.8f, 0.03f, 0.9f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.7f, 0.3f},
	  {0.9f, 0.03f, 0.6f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.9f, 0.03f, 0.6f, 0.03f, 0.03f, 0.8f, 0.03f, 0.5f}},
	 0.55f, 0.2f, false, 0, 0.f, 0.1f, 0.05f, 0.9f, 0.5f, 0.3f, false, false, 2, 0.8f, 0.3f},
	{{{0.8f, 0.6f, 0.8f, 0.6f, 0.8f, 0.6f, 0.8f, 0.6f, 0.8f, 0.6f, 0.8f, 0.6f, 0.8f, 0.6f, 0.8f, 0.7f},
	  {0.9f, 0.3f, 0.8f, 0.7f, 0.3f, 0.8f, 0.7f, 0.3f, 0.9f, 0.3f, 0.8f, 0.7f, 0.3f, 0.8f, 0.8f, 0.6f}},
	 0.5f, 0.3f, false, 0, 0.f, 0.1f, 0.15f, 0.8f, 0.5f, 0.4f, false, false, 0, 0.8f, 0.4f},
	{{{0.03f, 0.3f, 0.9f, 0.3f, 0.03f, 0.3f, 0.9f, 0.3f, 0.03f, 0.3f, 0.9f, 0.3f, 0.03f, 0.3f, 0.9f, 0.5f},
	  {0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.6f, 0.9f, 0.03f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.6f, 0.9f, 0.3f}},
	 0.7f, 0.15f, false, 1, 0.15f, 0.f, 0.05f, 0.5f, 0.8f, 0.2f, false, false, 1, 0.1f, 0.2f},
	{{{0.8f, 0.03f, 0.03f, 0.4f, 0.03f, 0.03f, 0.6f, 0.03f, 0.5f, 0.03f, 0.03f, 0.3f, 0.03f, 0.4f, 0.03f, 0.2f},
	  {0.7f, 0.03f, 0.5f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.5f, 0.03f}},
	 0.3f, 0.3f, false, 6, 0.6f, 0.05f, 0.f, 0.5f, 0.6f, 0.6f, true, true, 0, 0.5f, 0.6f},
	{{{0.9f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.03f, 0.03f, 0.3f},
	  {0.8f, 0.03f, 0.03f, 0.4f, 0.03f, 0.03f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f}},
	 0.35f, 0.25f, false, 8, 0.7f, 0.05f, 0.f, 0.5f, 0.5f, 0.5f, true, true, 2, 0.6f, 0.5f},
	{{{0.9f, 0.1f, 0.4f, 0.6f, 0.2f, 0.5f, 0.6f, 0.2f, 0.7f, 0.1f, 0.5f, 0.4f, 0.2f, 0.6f, 0.4f, 0.5f},
	  {0.9f, 0.4f, 0.1f, 0.6f, 0.5f, 0.1f, 0.7f, 0.3f, 0.6f, 0.2f, 0.6f, 0.1f, 0.6f, 0.4f, 0.2f, 0.7f}},
	 0.35f, 0.3f, false, 2, 0.25f, 0.1f, 0.1f, 0.6f, 0.6f, 0.4f, true, true, 0, 0.6f, 0.4f},
};
constexpr const char* kNames[16] = {"DARKPSY", "HI-TECH", "GOA", "TEKNO", "HARDCORE", "INDUS", "ACIDSCR", "AMBIENT",
                                    "FULL-ON", "FOREST", "TRIBE", "HARDTEK", "HRDTECHN", "PSYCHILL", "DOWNTMPO", "RIFF"};
constexpr const char* kWhat[16] = {
	"dark psy lead: stabs off the kick, bursts of 32nds, a scream held",
	"hi-tech lead: sixteenths all through, bursts and octaves",
	"goa lead: a melody rolling in sixteenths that walks",
	"tribe / tekno lead: the acid riff on repeat, slides, accents",
	"hardcore: the hoover's stabs on the off-beat, held",
	"industrial: few hits on the eighths, metal, no slide",
	"acid scream: the 303 line pushed, slides and accents everywhere",
	"ambient cry: long held cries, a few notes, glides",
	"full-on lead: rolling melodic sixteenths, the octave off the beat",
	"forest lead: twisted, irregular, bursts and slides",
	"tribal tekno: the 3-3-2 stabs, on the kick",
	"hardtek: pushed sixteenths, bursts",
	"hard techno: the off-beat stabs, short, low",
	"psychill lead: slow melodic lines, held, glides",
	"downtempo lead: few held notes, warm",
	"riff: no genre, a riff of the seed's own",
};
/// KICK at AUTO, GenKick order (0 AUTO is never a row's: 1 AVOID, 2 WITH; 0 = FREE here).
}  // namespace genfig6
#endif
