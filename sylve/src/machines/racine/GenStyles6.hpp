// RACINE — the sixth page of GEN's styles (lot v2 styles rythme, 2026-11-23):
// the free parties' basses and the hard ones the 40 styles still missed
// (MANQUES_STYLES § 1.1, 1.2, 2.3 n° 2), with forest psy and ambient. Rows of
// data in the format of the fourth page (GenStyles4.hpp, genfig4::Style4),
// read through style4() by Generator.hpp, Mutate.hpp, GenSound.hpp and
// PushRacine.hpp; their sounds (kSoundRecipes) are the macro at the end, their
// types of DRIVE genStyleDrive() (GenSound.hpp).
// Read twice by Generator.hpp, as GenStyles5.hpp: first its macros, then its rows.

#ifndef RACINE_GENSTYLES6_MACROS
#define RACINE_GENSTYLES6_MACROS
// The styles, appended to GenStyle (after EBM: a style saved keeps its number).
#define RACINE_GENSTYLES6_ENUM GS_TEKNO, GS_HARDTEK, GS_HARDCORE, GS_HARDTECH, GS_TRIBACID, GS_KICKBASS, GS_FOREST, GS_AMBIENT,
#define RACINE_GENSTYLES6_CASES \
	case GS_TEKNO: case GS_HARDTEK: case GS_HARDCORE: case GS_HARDTECH: case GS_TRIBACID: case GS_KICKBASS: case GS_FOREST: case GS_AMBIENT:
// GEN SOUND: their families (the first two twice as often) and ranges, in
// the format of GenSound.hpp's SoundRecipe. (lot 0312 rares) POLIVOKS in
// HARDTEK (was X-MOD), XPANDER in FOREST (was DPO) and AMBIENT (was PPG).
// (lot 0312 petits) MORSING in FOREST (was SH-101: SQUARE was PULSAR's).
#define RACINE_GENSTYLES6_RECIPES                                                                                                           \
	{{F_ACID, F_WASP, F_MS20, F_SAW, F_SQUARE, F_KICKBASS, F_SH101, F_VIRUS}, 8, 0.3f, 0.65f, 0.2f, 0.6f, 0.35f, 0.75f, 0.1f, 0.35f, 0.3f,  \
	 0.7f, 0.4f, 0.8f, 0.1f, 0.3f},                                                                                                         \
	    {{F_WASP, F_POLIVOKS, F_KICKBASS, F_WASP, F_POLIVOKS, F_KICKBASS, F_MS20, F_SAW}, 8, 0.2f, 0.5f, 0.2f, 0.5f, 0.25f, 0.6f, 0.2f, 0.45f, 0.75f, \
	     1.f, 0.5f, 0.9f, 0.f, 0.3f},  /* (corr2 rythme, R13, G45) HARDTEK darker (cut 0.2-0.5), the drive at the top, no acid nor FM (GOA's, HI-TECH's); (corr rythme, C4) was {WASP POLIVOKS MS20 KICKBASS FM SAW SQUARE ACID} cut 0.35-0.75 drv 0.6-0.95 */ \
	    {{F_KICKBASS, F_SUB808, F_FM, F_SAW, F_WASP, F_SUPERSAW, F_REESE, F_SQUARE}, 8, 0.3f, 0.7f, 0.1f, 0.5f, 0.2f, 0.6f, 0.3f, 0.6f,    \
	     0.5f, 0.9f, 0.5f, 0.9f, 0.05f, 0.3f},                                                                                              \
	    {{F_KICKBASS, F_ROLLING, F_FM, F_WASP, F_XMOD, F_SINE, F_BASIMILUS, F_SAW}, 8, 0.15f, 0.45f, 0.1f, 0.45f, 0.2f, 0.55f, 0.15f,      \
	     0.45f, 0.3f, 0.7f, 0.3f, 0.7f, 0.05f, 0.3f},                                                                                       \
	    {{F_ACID, F_ACID, F_MS20, F_WASP, F_SH101, F_SQUARE, F_SAW, F_ODYSSEY}, 8, 0.15f, 0.5f, 0.6f, 0.9f, 0.55f, 0.95f, 0.15f, 0.5f,     \
	     0.35f, 0.8f, 0.5f, 1.f, 0.4f, 0.15f},                                                                                              \
	    {{F_KICKBASS, F_KICKBASS, F_SUB808, F_SINE, F_BASIMILUS, F_FM, F_TRI, F_ROLLING}, 8, 0.3f, 0.7f, 0.05f, 0.3f, 0.1f, 0.5f, 0.2f,    \
	     0.5f, 0.3f, 0.7f, 0.3f, 0.7f, 0.f, 0.2f},                                                                                          \
	    {{F_ROLLING, F_VIRUS, F_FM, F_WEST, F_ACID, F_MORSING, F_XPANDER, F_PULSAR}, 8, 0.25f, 0.55f, 0.15f, 0.55f, 0.35f, 0.75f, 0.1f, 0.3f,    \
	     0.05f, 0.35f, 0.3f, 0.7f, 0.1f, 0.3f},                                                                                             \
	    {{F_SINE, F_SUBHARM, F_DUB, F_TRI, F_WEST, F_XPANDER, F_SEM, F_MOOG}, 8, 0.2f, 0.5f, 0.05f, 0.3f, 0.f, 0.3f, 0.5f, 0.9f, 0.f,    \
	     0.2f, 0.2f, 0.5f, 0.6f, 0.35f},
#elif !defined(RACINE_GENSTYLES6_ROWS)
#define RACINE_GENSTYLES6_ROWS

namespace genfig6 {

// TEKNO: tribe / tekno at 175: the rolling sixteenths after each kick around
//   one note (the root most of the time), the accent on the off-beat, the
//   octave there now and then.
// HARDTEK: hardtek at 180: the off-beat and its sixteenths, octave jumps,
//   bursts, everything driven.
// HARDCORE: hardcore / gabber: the bass is the kick's: a note with each kick,
//   held a little, a stab off the beat now and then.
// HARDTECH: hard techno at 150: the rumble's notes on the off sixteenths, low,
//   the root.
// TRIBACID: tribe acid: the 303 distorted on the off-beats, slides and
//   accents everywhere, the line walking.
// KICKBASS: the kick's body as a bass (the KICKBASS family first): the
//   off-beat and the sixteenth after, short, the root.
// FOREST: forest psy: rolling sixteenths with gaps, short, low, bursts.
// AMBIENT: long notes held into the next, glides, a lot of air.
// (lot 0812C) TEKNO, HARDTECH and FOREST had the rolling of ROLLING (the
// analysis measured them twins of FULL-ON and RUMBLE): each its own figure.
// TEKNO the 3/16 (a note every three sixteenths, off the kick), HARDTECH the
// rumble on every sixteenth, kick included (WITH: the DUCK pumps it), FOREST
// rolling with holes and bursts of thirty-seconds.
constexpr genfig4::Style4 kStyles[8] = {
	{{{0.08f, 0.08f, 0.95f, 0.08f, 0.08f, 0.95f, 0.08f, 0.08f, 0.08f, 0.08f, 0.08f, 0.95f, 0.08f, 0.08f, 0.95f, 0.5f},
	  {0.08f, 0.95f, 0.08f, 0.08f, 0.08f, 0.08f, 0.08f, 0.95f, 0.08f, 0.08f, 0.95f, 0.08f, 0.08f, 0.95f, 0.08f, 0.5f}},
	 0.85f, 0.25f, true, 0, 0.f, 0.15f, 0.05f, 0.2f, 0.7f, 0.1f, false, false, 1, 0.1f, 0.1f},
	{{{0.03f, 0.5f, 1.f, 0.5f, 0.03f, 0.5f, 1.f, 0.5f, 0.03f, 0.5f, 1.f, 0.5f, 0.03f, 0.5f, 1.f, 0.5f},
	  {0.03f, 0.9f, 0.9f, 0.03f, 0.03f, 0.9f, 0.9f, 0.4f, 0.03f, 0.9f, 0.9f, 0.03f, 0.03f, 0.9f, 0.9f, 0.6f}},
	 0.8f, 0.35f, true, 0, 0.f, 0.1f, 0.1f, 0.3f, 0.8f, 0.15f, false, false, 1, 0.1f, 0.15f},
	{{{1.f, 0.03f, 0.4f, 0.03f, 1.f, 0.03f, 0.4f, 0.03f, 1.f, 0.03f, 0.4f, 0.03f, 1.f, 0.03f, 0.4f, 0.03f},
	  {1.f, 0.03f, 0.03f, 0.03f, 1.f, 0.03f, 0.6f, 0.03f, 1.f, 0.03f, 0.03f, 0.03f, 1.f, 0.03f, 0.6f, 0.3f}},
	 0.9f, 0.1f, false, 1, 0.3f, 0.f, 0.08f, 0.9f, 0.4f, 0.05f, false, false, 2, 0.95f, 0.05f},
	{{{0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f, 0.95f},
	  {0.95f, 0.6f, 0.95f, 0.95f, 0.95f, 0.6f, 0.95f, 0.95f, 0.95f, 0.6f, 0.95f, 0.95f, 0.95f, 0.6f, 0.95f, 0.95f}},
	 0.92f, 0.05f, false, 0, 0.f, 0.35f, 0.08f, 0.2f, 0.6f, 0.05f, false, false, 2, 0.95f, 0.05f},
	{{{0.03f, 0.6f, 0.95f, 0.6f, 0.03f, 0.5f, 0.95f, 0.7f, 0.03f, 0.6f, 0.95f, 0.5f, 0.03f, 0.7f, 0.95f, 0.6f},
	  {0.03f, 0.9f, 0.6f, 0.9f, 0.03f, 0.9f, 0.6f, 0.4f, 0.03f, 0.9f, 0.6f, 0.9f, 0.03f, 0.5f, 0.9f, 0.9f}},
	 0.5f, 0.45f, false, 1, 0.2f, 0.1f, 0.05f, 0.4f, 0.8f, 0.85f, true, false, 1, 0.1f, 0.85f},
	{{{0.03f, 0.03f, 1.f, 0.6f, 0.03f, 0.03f, 1.f, 0.6f, 0.03f, 0.03f, 1.f, 0.6f, 0.03f, 0.03f, 1.f, 0.6f},
	  {0.03f, 0.5f, 1.f, 0.03f, 0.03f, 0.5f, 1.f, 0.03f, 0.03f, 0.5f, 1.f, 0.03f, 0.03f, 0.5f, 1.f, 0.3f}},
	 0.9f, 0.f, false, 0, 0.f, 0.f, 0.f, 0.2f, 0.9f, 0.05f, false, false, 1, 0.1f, 0.05f},
	{{{0.03f, 0.9f, 0.35f, 0.9f, 0.03f, 0.35f, 0.9f, 0.9f, 0.03f, 0.9f, 0.9f, 0.3f, 0.03f, 0.9f, 0.3f, 0.9f},
	  {0.03f, 0.4f, 0.9f, 0.9f, 0.03f, 0.9f, 0.3f, 0.6f, 0.03f, 0.9f, 0.4f, 0.9f, 0.03f, 0.3f, 0.9f, 0.9f}},
	 0.75f, 0.15f, true, 0, 0.f, 0.1f, 0.3f, 0.2f, 0.6f, 0.1f, true, false, 1, 0.1f, 0.1f},
	{{{1.f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.4f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.2f, 0.03f},
	  {0.9f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.3f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f, 0.03f}},
	 0.6f, 0.1f, false, 15, 1.f, 0.f, 0.f, 0.5f, 0.2f, 0.5f, true, false, 0, 0.5f, 0.5f},  // (v10) held up to 15 sixteenths more (4 at 90 %: 2.6 a note, dotted)
};
constexpr const char* kNames[8] = {"TEKNO", "HARDTEK", "HARDCORE", "HARDTECH", "TRIBACID", "KICKBASS", "FOREST", "AMBIENT"};
constexpr const char* kWhat[8] = {
	"tribe / tekno: the 3/16 round one note, off the kick",
	"hardtek: the off-beat and its sixteenths, octave jumps, bursts",
	"hardcore / gabber: a note with each kick, a stab off the beat",
	"hard techno: the rumble on every sixteenth, under the kick",
	"tribe acid: the 303 driven on the off-beats, slides and accents",
	"kick bass: the kick's body played as a bass, off the beat",
	"forest psy: rolling with holes, 32nd bursts, short, low",
	"ambient: long notes held into the next, glides, air",
};
}  // namespace genfig6
#endif
