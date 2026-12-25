#pragma once
// FORÊT — the percussion of the world (lot 2512, 2026-12-25): the list of the voices (Monde.hpp plays them).
//
// One line a voice: its number, the name on the display (eight characters), its fine family, the law of
// its pitch (1 = `hz` at the middle of TUNE, TUNE's travel `demi` semitones either way; 2 = NOTE, a degree
// of Core's key, `hz` = the MIDI note of the root's octave; 0 = no pitch), its controls, their first
// values, its long name. The order is saved in patches (through perc::Kind): a new voice goes at the end.
//
// What FORET had already, and is not here: darbuka, djembe, bendir, riqq, tabla NA and GE alone, hang, bowl,
// kalimba, claves, wood block, cajon, udu (Acoustic.hpp); taiko, timbales, agogo, cuica, surdo, pandeiro,
// castanets, conga, bongo, talking drum, shekere, dhol, mridangam, chimes, triangle, gong, tam-tam (Perc.hpp);
// dholak, daf, tar, vibraslap, apito (Perc2.hpp).
#define MONDE_MOITIE 0.5f, 0.5f
#define MONDE(X) \
	X(TABLA, "TABLA", V_HAND, 1, 277.18f, 12.f, ("TUNE", "DECAY", "MEEND", "BOL", "GLIDE", "BAYAN", "SYAHI", "FINGER", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.8125f, 0.62f, 0.5f, 1.f, 0.5f, 0.5f, 0.5f), "TABLA PAIR (eight bols; press = the palm raises the bayan)") \
	X(GHATAM, "GHATAM", V_HAND, 1, 104.f, 12.f, ("TUNE", "DECAY", "BELLY", "STROKE", "CLAY", "NAIL", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.45f, 0.5f, 0.4f, MONDE_MOITIE, MONDE_MOITIE), "GHATAM (clay pot: mouth, belly, neck; press = against the stomach)") \
	X(TAMBORIM, "TAMBORIM", V_HAND, 1, 740.f, 12.f, ("TUNE", "DECAY", "FINGER", "TURN", "PRONGS", "RIM", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.f, 0.4f, 0.3f, MONDE_MOITIE, MONDE_MOITIE), "TAMBORIM (samba; press = the finger under the skin)") \
	X(DUNUN, "DUNUN", V_TOM, 1, 82.4f, 12.f, ("TUNE", "DECAY", "DAMP", "STROKE", "BELL", "BELL PIT", "STICK", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.f, 0.3f, 0.5f, 0.5f, 0.5f, MONDE_MOITIE), "DUNUN (the djembe's bass drum and its iron bell)") \
	X(SHIME, "SHIME", V_TOM, 1, 415.3f, 12.f, ("TUNE", "DECAY", "DAMP", "POSITION", "BODY", "FLAM", "TENSION", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.25f, 0.4f, 0.f, 0.5f, 0.5f, MONDE_MOITIE), "SHIME-DAIKO (small roped taiko, very tight)") \
	X(REPIQUE, "REPIQUE", V_TOM, 1, 233.08f, 12.f, ("TUNE", "DECAY", "DAMP", "STROKE", "SHELL", "HEAD 2", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.125f, 0.5f, 0.3f, MONDE_MOITIE, MONDE_MOITIE), "REPIQUE (samba: stick, rim, hand, slap)") \
	X(TEMPLE, "TEMPLE B", V_WOOD, 1, 523.25f, 12.f, ("TUNE", "DECAY", "DAMP", "BLOCK", "HOLLOW", "MALLET", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.5f, 0.6f, 0.5f, MONDE_MOITIE, MONDE_MOITIE), "TEMPLE BLOCKS (the five Chinese blocks)") \
	X(GUIRO, "GUIRO", V_SHAKER, 0, 0.f, 12.f, ("TUNE", "LENGTH", "SCRAPE", "STROKE", "SPEED", "GOURD", "ACCEL", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.17f, 0.4f, 0.5f, 0.65f, 0.5f, MONDE_MOITIE), "GUIRO (scraped gourd; press = keeps scraping)") \
	X(GUIRA, "GUIRA", V_SHAKER, 0, 0.f, 12.f, ("TUNE", "LENGTH", "SCRAPE", "STROKE", "SPEED", "METAL", "ACCEL", "", "", ""), \
	  (0.5f, 0.25f, 0.f, 0.5f, 0.6f, 0.5f, 0.5f, 0.5f, MONDE_MOITIE), "GUIRA (scraped steel, merengue; press = keeps scraping)") \
	X(CAXIXI, "CAXIXI", V_SHAKER, 0, 0.f, 12.f, ("TUNE", "DECAY", "SHAKE", "ANGLE", "SEEDS", "BACK", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.35f, 0.5f, 0.f, MONDE_MOITIE, MONDE_MOITIE), "CAXIXI (seeds in a basket, a hard base; press = keeps shaking)") \
	X(CENCERRO, "CENCERRO", V_COWBELL, 1, 554.37f, 12.f, ("TUNE", "DECAY", "DAMP", "MOUTH", "STICK", "WELD", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.6f, 0.4f, 0.4f, MONDE_MOITIE, MONDE_MOITIE), "CENCERRO (the timbales' cowbell: neck .. mouth)") \
	X(SAGAT, "SAGAT", V_METAL, 1, 2093.f, 12.f, ("TUNE", "DECAY", "DAMP", "STROKE", "BEAT", "CHATTER", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.f, 0.4f, 0.2f, MONDE_MOITIE, MONDE_MOITIE), "SAGAT (finger cymbals; low: manjira, tingsha)") \
	X(KRAKEB, "KRAKEB", V_METAL, 0, 0.f, 12.f, ("TUNE", "DECAY", "DAMP", "ROLL", "GAP", "LEFT", "IRON", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.35f, 0.5f, 0.35f, 0.5f, 0.5f, MONDE_MOITIE), "KRAKEB (the gnawa's iron castanets)") \
	X(OPERA_GONG, "OPERA G", V_METAL, 1, 392.f, 12.f, ("TUNE", "DECAY", "DAMP", "GLIDE", "BLOOM", "BRIGHT", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 1.f, 0.4f, 0.5f, MONDE_MOITIE, MONDE_MOITIE), "OPERA GONG (Peking: large falls .. small rises)") \
	X(KANE, "KANE", V_METAL, 1, 1174.66f, 12.f, ("TUNE", "DECAY", "HAND", "STROKE", "HORN", "EDGE", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.17f, 0.5f, 0.5f, MONDE_MOITIE, MONDE_MOITIE), "ATARIGANE (Japanese hand gong: chon, chi, chiki)") \
	X(FLEXATONE, "FLEXATON", V_METAL, 1, 880.f, 12.f, ("TUNE", "LENGTH", "THUMB", "GLIDE", "SPEED", "BEADS", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.75f, 0.5f, 0.4f, MONDE_MOITIE, MONDE_MOITIE), "FLEXATONE (press = the thumb bends the blade)") \
	X(GHUNGROO, "GHUNGROO", V_TAMB, 0, 0.f, 12.f, ("TUNE", "DECAY", "SHAKE", "BELLS", "STAMP", "SPREAD", "", "", "", ""), \
	  (0.5f, 0.45f, 0.f, 0.5f, 0.3f, 0.5f, MONDE_MOITIE, MONDE_MOITIE), "GHUNGROO (ankle bells and the foot; press = keeps shaking)") \
	X(STEELPAN, "STEELPAN", V_TONAL, 2, 60.f, 12.f, ("NOTE", "DECAY", "DAMP", "STICK", "COUPLE", "AROUND", "BEAT", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.4f, 0.5f, 0.35f, 0.35f, 0.5f, MONDE_MOITIE), "STEEL PAN (in Core's key)") \
	X(BALAFON, "BALAFON", V_TONAL, 2, 60.f, 12.f, ("NOTE", "DECAY", "DAMP", "MALLET", "BUZZ", "GOURD", "", "", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.4f, 0.45f, 0.5f, MONDE_MOITIE, MONDE_MOITIE), "BALAFON (wood bars, buzzing gourds; in Core's key)") \
	X(ANGKLUNG, "ANGKLUNG", V_TONAL, 2, 60.f, 12.f, ("NOTE", "LENGTH", "SHAKE", "SPEED", "TUBES", "CLACK", "", "", "", ""), \
	  (0.5f, 0.45f, 0.f, 0.5f, 0.5f, 0.4f, MONDE_MOITIE, MONDE_MOITIE), "ANGKLUNG (shaken bamboo, in Core's key; press = keeps shaking)") \
	X(BERIMBAU, "BERIMBAU", V_TONAL, 2, 48.f, 12.f, ("NOTE", "DECAY", "GOURD", "COIN", "BUZZ", "WAH", "CAXIXI", "STRIKE", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.17f, 0.5f, 0.3f, 0.35f, 0.4f, 0.5f, 0.5f), "BERIMBAU (in Core's key; press = the gourd on the belly)") \
	X(GOPICHAND, "GOPICHND", V_TONAL, 2, 48.f, 12.f, ("NOTE", "DECAY", "SQUEEZE", "GLIDE", "PLUCK", "SKIN", "WOBBLE", "RATE", "", ""), \
	  (0.5f, 0.5f, 0.f, 0.25f, 0.35f, 0.5f, 0.f, 0.5f, 0.5f, 0.5f), "GOPICHAND (the Bauls' one string; press = squeezes the bamboo)") \
	X(RAINSTICK, "RAINSTIK", V_FX, 0, 0.f, 12.f, ("TUNE", "LENGTH", "TILT", "GRAIN", "TUBE", "SPREAD", "", "", "", ""), \
	  (0.5f, 0.4f, 0.f, 0.5f, 0.5f, 0.5f, MONDE_MOITIE, MONDE_MOITIE), "RAIN STICK (press = keeps it falling)") \
	X(BRUSHES, "BR SWISH", V_SNARE, 0, 0.f, 12.f, ("TUNE", "LENGTH", "PRESS", "SHAPE", "COAT", "WIRES", "HEAD", "", "", ""), \
	  (0.5f, 0.45f, 0.2f, 0.125f, 0.5f, 0.35f, 0.3f, 0.5f, MONDE_MOITIE), "BRUSHES, THE SWISH (half, circle, tap-drag, fan)")

namespace foret {
namespace monde {

#define MONDE_OUVRE(...) __VA_ARGS__
#define MONDE_ID(id, court, son, loi, hz, demi, noms, init, titre) id,
enum Kind { MONDE(MONDE_ID) kKinds };

struct Pitch {
	int law;
	float hz, semis;
};
#define MONDE_PITCH(id, court, son, loi, hz, demi, noms, init, titre) {loi, hz, demi},
#define MONDE_INIT(id, court, son, loi, hz, demi, noms, init, titre) {MONDE_OUVRE init},
#define MONDE_NAME(id, court, son, loi, hz, demi, noms, init, titre) court,
constexpr Pitch kPitch[kKinds] = {MONDE(MONDE_PITCH)};
constexpr float kInit[kKinds][10] = {MONDE(MONDE_INIT)};
constexpr const char* kName[kKinds] = {MONDE(MONDE_NAME)};
/// Brings each voice at its first values to the level of its family in FORET (measured: tests/moteurs/foret_monde.cpp).
constexpr float kLevel[kKinds] = {
#include "Niveaux.inl"
};

/// CTRL 2 where it chooses a stroke: how many places (0 = a knob), and their words.
constexpr int stepsOf(int kind, int i) {
	return i != 3 ? 0 : kind == TABLA ? 8 : kind == TEMPLE ? 5 : kind == REPIQUE || kind == BRUSHES ? 4 : kind == GUIRO || kind == GUIRA || kind == KANE || kind == BERIMBAU ? 3 : 0;
}
inline const char* stepWord(int kind, int i, float v) {
	static const char* const bols[8] = {"NA", "TIN", "TUN", "TE", "GE", "KE", "DHA", "DHIN"};
	static const char* const blocks[5] = {"1 LOW", "2", "3", "4", "5 HIGH"};
	static const char* const repique[4] = {"STICK", "RIM", "HAND", "SLAP"};
	static const char* const brush[4] = {"HALF", "CIRCLE", "TAP DRAG", "FAN"};
	static const char* const scrape[3] = {"LONG", "SHORT", "TWO WAY"};
	static const char* const kane[3] = {"CHON", "CHI", "CHIKI"};
	static const char* const coin[3] = {"DONG", "TCHI", "DIN"};
	const int n = stepsOf(kind, i);
	if (!n)
		return "";
	int s = static_cast<int>(v * static_cast<float>(n));
	s = s < 0 ? 0 : (s >= n ? n - 1 : s);
	switch (kind) {
		case TABLA: return bols[s];
		case TEMPLE: return blocks[s];
		case REPIQUE: return repique[s];
		case BRUSHES: return brush[s];
		case KANE: return kane[s];
		case BERIMBAU: return coin[s];
		default: return scrape[s];
	}
}

}  // namespace monde
}  // namespace foret
