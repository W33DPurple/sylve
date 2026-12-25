// SPORE (lot 2012 sbasses, 20/12) — THE MELODIC LEADS, after ACIDCORE (a style
// saved keeps its number): TRANCE, HOUSE, FUNK, JAZZ, CLASSIC (ANALYSE_FINALE3
// FICHE_synthes.md § 2: "aucun lead pour trance, house, funk, jazz, classique";
// every lead style drew a cry). Lines that sing: a phrase that moves by steps
// and lands on the chord's notes on the beats, the last note of a phrase
// resolved and held (Generator.hpp, 2c), six figures a style (kFigs, the seed
// picks one). Their sounds are clean leads: saws, squares, the Moog, the sine,
// the triangle; their cry FORMANT or LARSEN with SCREAM at 0 .. 0.06 and no
// feedback, metal, dive (GenSound.hpp kCryRecipes): the lead sings clean, and
// screams again when the player turns SCREAM up.
// Rows of data in the format of the fourth page (GenStyles4.hpp, genfig4::Style4),
// read through style4() as GenStyles6.hpp.
// Read twice by Generator.hpp, as GenStyles7.hpp: first its macros, then its rows.

#ifndef SPORE_GENSTYLES8_MACROS
#define SPORE_GENSTYLES8_MACROS
#define SPORE_GENSTYLES8_ENUM GS_L_TRANCE, GS_L_HOUSE, GS_L_FUNK, GS_L_JAZZ, GS_L_CLASSIC, GS_L_ESWING,
#define SPORE_GENSTYLES8_CASES case GS_L_TRANCE: case GS_L_HOUSE: case GS_L_FUNK: case GS_L_JAZZ: case GS_L_CLASSIC: case GS_L_ESWING:
// GEN SOUND: clean leads (no source of SPORE's cries among them).
#define SPORE_GENSTYLES8_RECIPES                                                                                                          \
	{{F_SUPERSAW, F_HYPER, F_SAW, F_VIRUS, F_SYNC, F_WAVETABLE, F_ODYSSEY, F_PROONE}, 8, 0.5f, 0.85f, 0.05f, 0.35f, 0.2f, 0.6f, 0.25f,   \
	 0.6f, 0.0f, 0.15f, 0.3f, 0.7f, 0.2f, 0.35f},                                                                                        \
	    {{F_SQUARE, F_SAW, F_MOOG, F_SH101, F_FM, F_CZ, F_KOBOL, F_PROONE}, 8, 0.4f, 0.75f, 0.1f, 0.45f, 0.3f, 0.7f, 0.1f, 0.35f, 0.0f,   \
	     0.2f, 0.3f, 0.7f, 0.1f, 0.3f},                                                                                                    \
	    {{F_MOOG, F_ODYSSEY, F_SQUARE, F_SEM, F_PROONE, F_SH101, F_SAW, F_ARP2600}, 8, 0.35f, 0.7f, 0.15f, 0.5f, 0.35f, 0.75f, 0.15f,    \
	     0.45f, 0.05f, 0.25f, 0.4f, 0.8f, 0.35f, 0.25f},                                                                                  \
	    {{F_SINE, F_TRI, F_MOOG, F_SQUARE, F_PLUCKED, F_SEM, F_BASIC, F_KOBOL}, 8, 0.3f, 0.6f, 0.0f, 0.25f, 0.1f, 0.4f, 0.3f, 0.7f, 0.0f,  \
	     0.1f, 0.2f, 0.5f, 0.15f, 0.25f},                                                                                                  \
	    {{F_TRI, F_SINE, F_SAW, F_PLUCKED, F_SQUARE, F_SEM, F_WAVETABLE, F_BASIC}, 8, 0.35f, 0.65f, 0.0f, 0.25f, 0.1f, 0.4f, 0.3f, 0.7f,  \
	     0.0f, 0.08f, 0.2f, 0.5f, 0.1f, 0.3f}, \
	    {{F_SEM, F_SQUARE, F_SAW, F_ODYSSEY, F_MOOG, F_SH101, F_CZ, F_FM}, 8, 0.42f, 0.72f, 0.12f, 0.34f, 0.3f, 0.65f, 0.12f, 0.32f, \
	     0.f, 0.12f, 0.3f, 0.6f, 0.2f, 0.25f},
#elif !defined(SPORE_GENSTYLES8_ROWS)
#define SPORE_GENSTYLES8_ROWS

namespace genfig8 {

/// Six figures a style (a weight a sixteenth), the seed picks one.
constexpr float kFigs[6][6][16] = {
	// TRANCE: the gated 3-3-2; the off-beat eighths and their pickups; the
	// eighths; the long notes; the rolling sixteenths; syncopated.
	{{0.95f, 0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.95f, 0.03f, 0.95f, 0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.95f, 0.03f},
	 {0.05f, 0.03f, 0.95f, 0.3f, 0.05f, 0.03f, 0.95f, 0.3f, 0.05f, 0.03f, 0.95f, 0.3f, 0.05f, 0.03f, 0.95f, 0.2f},
	 {0.9f, 0.03f, 0.9f, 0.03f, 0.9f, 0.03f, 0.9f, 0.03f, 0.9f, 0.03f, 0.9f, 0.03f, 0.9f, 0.03f, 0.9f, 0.03f},
	 {0.97f, 0.02f, 0.02f, 0.02f, 0.02f, 0.02f, 0.6f, 0.02f, 0.8f, 0.02f, 0.02f, 0.02f, 0.5f, 0.02f, 0.02f, 0.02f},
	 {0.95f, 0.8f, 0.85f, 0.8f, 0.95f, 0.8f, 0.85f, 0.8f, 0.95f, 0.8f, 0.85f, 0.8f, 0.95f, 0.8f, 0.85f, 0.8f},
	 {0.95f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.03f, 0.9f, 0.03f, 0.9f, 0.03f, 0.9f, 0.03f}},
	// HOUSE: the hook (3-3-4 from the one); the off-beat stabs; busy; off the
	// beat only; dotted; answered.
	{{0.95f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.03f, 0.9f, 0.03f, 0.8f, 0.03f, 0.03f, 0.03f},
	 {0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.03f, 0.95f, 0.3f, 0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.03f, 0.95f, 0.03f},
	 {0.9f, 0.03f, 0.8f, 0.8f, 0.03f, 0.03f, 0.9f, 0.03f, 0.8f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.9f, 0.03f},
	 {0.03f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.9f, 0.03f},
	 {0.95f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.9f, 0.03f, 0.9f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.9f, 0.03f},
	 {0.9f, 0.03f, 0.03f, 0.03f, 0.8f, 0.03f, 0.8f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.8f, 0.03f, 0.8f, 0.03f}},
	// FUNK: the sixteenths' syncopes; with ghosts; dense; pushed; answered; the
	// dotted-eighth chain.
	{{0.97f, 0.05f, 0.05f, 0.6f, 0.05f, 0.05f, 0.8f, 0.4f, 0.05f, 0.05f, 0.8f, 0.05f, 0.05f, 0.6f, 0.5f, 0.05f},
	 {0.95f, 0.3f, 0.8f, 0.7f, 0.05f, 0.4f, 0.05f, 0.3f, 0.9f, 0.3f, 0.8f, 0.7f, 0.05f, 0.4f, 0.8f, 0.3f},
	 {0.95f, 0.6f, 0.7f, 0.6f, 0.9f, 0.6f, 0.7f, 0.6f, 0.95f, 0.6f, 0.7f, 0.6f, 0.9f, 0.6f, 0.7f, 0.6f},
	 {0.9f, 0.05f, 0.05f, 0.05f, 0.05f, 0.05f, 0.9f, 0.8f, 0.05f, 0.05f, 0.9f, 0.05f, 0.7f, 0.05f, 0.05f, 0.8f},
	 {0.9f, 0.05f, 0.05f, 0.05f, 0.5f, 0.05f, 0.9f, 0.05f, 0.05f, 0.7f, 0.05f, 0.05f, 0.5f, 0.05f, 0.9f, 0.05f},
	 {0.05f, 0.05f, 0.05f, 0.95f, 0.05f, 0.05f, 0.95f, 0.05f, 0.05f, 0.95f, 0.05f, 0.05f, 0.95f, 0.05f, 0.05f, 0.95f}},
	// JAZZ: the bebop eighths; a phrase and its breath; from the "and"; a
	// quarter and eighths; the ballad's long notes; eighths and their turns.
	{{0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f},
	 {0.9f, 0.f, 0.85f, 0.f, 0.1f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.1f, 0.f, 0.8f, 0.f},
	 {0.05f, 0.f, 0.9f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.3f, 0.f},
	 {0.9f, 0.f, 0.05f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.9f, 0.f, 0.05f, 0.f, 0.85f, 0.f, 0.85f, 0.f},
	 {0.9f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.5f, 0.f, 0.7f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.4f, 0.f},
	 {0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.4f, 0.85f, 0.f, 0.85f, 0.4f, 0.85f, 0.f}},
	// CLASSIC: the eighths; the sixteenths (the runs); quarter and eighths; the
	// dotted rhythm; half and quarters; an eighth and two sixteenths.
	{{0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f},
	 {0.95f, 0.9f, 0.9f, 0.9f, 0.95f, 0.9f, 0.9f, 0.9f, 0.95f, 0.9f, 0.9f, 0.9f, 0.95f, 0.9f, 0.9f, 0.9f},
	 {0.95f, 0.f, 0.f, 0.f, 0.95f, 0.f, 0.9f, 0.f, 0.95f, 0.f, 0.f, 0.f, 0.95f, 0.f, 0.9f, 0.f},
	 {0.95f, 0.f, 0.f, 0.9f, 0.95f, 0.f, 0.f, 0.9f, 0.95f, 0.f, 0.f, 0.9f, 0.95f, 0.f, 0.f, 0.9f},
	 {0.95f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.95f, 0.f, 0.f, 0.f, 0.9f, 0.f, 0.f, 0.f},
	 {0.95f, 0.f, 0.9f, 0.9f, 0.95f, 0.f, 0.9f, 0.9f, 0.95f, 0.f, 0.9f, 0.9f, 0.95f, 0.f, 0.9f, 0.9f}},
	// E-SWING: brass calls and syncopated answers, with space for the backbeat.
	{{0.9f, 0.0f, 0.9f, 0.0f, 0.2f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.9f, 0.0f, 0.3f, 0.0f, 0.9f, 0.0f},
	 {0.2f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.9f, 0.2f},
	 {0.9f, 0.0f, 0.9f, 0.2f, 0.0f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f},
	 {0.0f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f, 0.2f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.9f, 0.0f},
	 {0.9f, 0.0f, 0.2f, 0.0f, 0.0f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f, 0.9f, 0.2f, 0.0f, 0.0f, 0.9f, 0.0f},
	 {0.9f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.9f, 0.2f, 0.0f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f}},
};
/// How each sings (Generator.hpp, 2c): a chord's note on the beats this often,
/// a step / a third this often (else a leap to a chord's note), broken chords
/// (arpeggios) on a seed in `arp`, the octave on the off-beat eighths, the
/// ghost notes, the half step into the next note, the swing of the "and"
/// (twenty-fourths of a step), how long the last note of a phrase holds.
struct Melo {
	float chordPull, stepP, thirdP, arp, octave, ghost, chroma;
	int swing, endHold;
};
constexpr Melo kMelo[6] = {
	{0.7f, 0.45f, 0.35f, 0.5f, 0.15f, 0.f, 0.f, 0, 6},     // TRANCE
	{0.75f, 0.4f, 0.3f, 0.2f, 0.2f, 0.1f, 0.f, 0, 3},     // HOUSE
	{0.6f, 0.4f, 0.3f, 0.f, 0.3f, 0.35f, 0.12f, 0, 2},    // FUNK
	{0.65f, 0.6f, 0.25f, 0.15f, 0.f, 0.1f, 0.3f, 6, 6},   // JAZZ
	{0.6f, 0.65f, 0.2f, 0.5f, 0.f, 0.f, 0.f, 0, 8},       // CLASSIC
	{0.82f, 0.32f, 0.46f, 0.15f, 0.22f, 0.18f, 0.24f, 7, 2},  // E-SWING
};
constexpr genfig4::Style4 kStyles[6] = {
	{{{0.95f, 0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.95f, 0.03f, 0.95f, 0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.95f, 0.03f},
	  {0.05f, 0.03f, 0.95f, 0.3f, 0.05f, 0.03f, 0.95f, 0.3f, 0.05f, 0.03f, 0.95f, 0.3f, 0.05f, 0.03f, 0.95f, 0.2f}},
	 0.3f, 0.f, false, 2, 0.3f, 0.f, 0.f, 0.6f, 0.4f, 0.3f, true, false, 0, 0.6f, 0.3f},
	{{{0.95f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.9f, 0.03f, 0.03f, 0.03f, 0.9f, 0.03f, 0.8f, 0.03f, 0.03f, 0.03f},
	  {0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.03f, 0.95f, 0.3f, 0.03f, 0.03f, 0.95f, 0.03f, 0.03f, 0.03f, 0.95f, 0.03f}},
	 0.4f, 0.f, false, 0, 0.f, 0.f, 0.f, 0.7f, 0.5f, 0.15f, true, false, 0, 0.6f, 0.15f},
	{{{0.97f, 0.05f, 0.05f, 0.6f, 0.05f, 0.05f, 0.8f, 0.4f, 0.05f, 0.05f, 0.8f, 0.05f, 0.05f, 0.6f, 0.5f, 0.05f},
	  {0.95f, 0.3f, 0.8f, 0.7f, 0.05f, 0.4f, 0.05f, 0.3f, 0.9f, 0.3f, 0.8f, 0.7f, 0.05f, 0.4f, 0.8f, 0.3f}},
	 0.35f, 0.f, false, 1, 0.15f, 0.f, 0.f, 0.8f, 0.5f, 0.5f, true, false, 0, 0.6f, 0.5f},
	{{{0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f},
	  {0.9f, 0.f, 0.85f, 0.f, 0.1f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.85f, 0.f, 0.1f, 0.f, 0.8f, 0.f}},
	 0.3f, 0.f, false, 1, 0.4f, 0.f, 0.f, 0.4f, 0.3f, 0.25f, true, false, 0, 0.5f, 0.25f},
	{{{0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f, 0.95f, 0.f},
	  {0.95f, 0.9f, 0.9f, 0.9f, 0.95f, 0.9f, 0.9f, 0.9f, 0.95f, 0.9f, 0.9f, 0.9f, 0.95f, 0.9f, 0.9f, 0.9f}},
	 0.35f, 0.f, false, 1, 0.3f, 0.f, 0.f, 0.5f, 0.2f, 0.1f, true, false, 0, 0.5f, 0.1f},
	{{{0.9f, 0.0f, 0.9f, 0.0f, 0.2f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.9f, 0.0f, 0.3f, 0.0f, 0.9f, 0.0f},
	  {0.2f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.9f, 0.2f}},
	 0.28f, 0.f, false, 1, 0.15f, 0.f, 0.f, 0.75f, 0.45f, 0.2f, true, false, 0, 0.55f, 0.2f},
};
constexpr const char* kNames[6] = {"TRANCE", "HOUSE LD", "FUNK LD", "JAZZ", "CLASSIC", "SWING"};
constexpr const char* kWhat[6] = {
	"trance lead: a melody gated in sixteenths, clean",
	"house lead: the hook, syncopated, clean",
	"funk lead: the Moog's sixteenths, slides, ghosts",
	"jazz lead: bebop eighths, swung, half steps",
	"classic lead: scales and broken chords, a cadence",
	"electro swing lead: swung brass calls, chromatic pickups",
};
}  // namespace genfig8
#endif
