#pragma once
// ROSÉE (ULTIME, 2026-11-13): GEN and MUTATE, the grammar of every machine
// (releve_jeu.md § A.3). Pure C++17, plain functions on a Climate and on a
// voice; the surface (PushRosee.hpp) decides when and on what.
//
//   GEN     a climate in a style, from a seed: for each voice not KEPT, its
//           brain, its density, its grid, its stages (NOTES), its sound
//           starting point, its source, its octave, its sends (SOUND), and the
//           weather / the space of the machine. Target NOTES / SOUND / ALL.
//   MUTATE  a variation of a voice around its ANCHOR (what it was before the
//           first MUTATE, or what GEN made), `amount` far, of one kind: ALL,
//           NOTES, RHYTHM, ACCENTS, FILL, SEED (the re-roll of before), SOUND.
//
// Written from the climates of the factory (Climates.hpp): the same sound
// starting points, brains and spaces, recombined; nothing new in the sound.
#include "Climates.hpp"
#include "../../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE
#include "Sculptor.hpp"

#include <cstdint>
#include <cstring>

namespace rosee {
namespace gen {

// (2026-11-23, v2 styles melo) A second page of eight after the eight of before
// (their numbers stay: a patch keeps its style): the free party and the hard
// ones (TEKNO, HARD), the psy that was missing (GOA, FULL-ON, DARKPSY,
// HI-TECH), the chill (PSYCHILL, DOWNTEMPO). Shift + New + the arrows.
enum Style { ST_MINIMAL, ST_AMBIENT, ST_DUB, ST_TECHNO, ST_PSY, ST_FOREST, ST_GLITCH, ST_BELLS,
             ST_TEKNO, ST_HARD, ST_GOA, ST_FULLON, ST_DARKPSY, ST_HITECH, ST_PSYCHILL, ST_DOWNTEMPO,
             // (v4 balayage, 2026-11-23) the third page: the free party's acid, the hard ones (HARD stays hard techno)
             ST_TRIBE, ST_HARDTEK, ST_HARDCORE,
             // (lot 0812F gensons) the rack's acid of the free party, at the end
             ST_MENTAL, ST_ACIDCORE,
             // (lot 1212 styles) no frame: every brain, every sound, wide ranges (LIBERTE 50 % at least)
             ST_FREE, ST_COUNT };
constexpr int kStylesOld = 8;  // the eight of before
constexpr int kStylesV2 = 16;  // (v4 balayage) the sixteen of before the third page
constexpr const char* kStyleNames[ST_COUNT] = {"MINIMAL", "AMBIENT", "DUB", "TECHNO", "PSY", "FOREST", "GLITCH", "BELLS",
                                               "TEKNO", "HRDTECHN", "GOA", "FULL-ON", "DARKPSY", "HI-TECH", "PSYCHILL", "DOWNTMPO",
                                               "TRIBE", "HARDTEK", "HARDCORE", "MENTAL", "ACIDCORE", "FREE"};
/// (v2 styles melo) The styles whose climate takes a hard drive (the insert CLIP).
/// (v4 balayage) TRIBE, HARDTEK and HARDCORE too.
/// (v6) The marks of a CLIP GEN put in the climate's insert (InsertState::spare[2], saved: "gen=").
constexpr uint8_t kGenClipA = 1, kGenClipB = 2;
constexpr uint8_t kGenAirA = 4, kGenAirB = 8;  // (corr melodie, M13) the EQ of air GEN put (same mark)
/// (corr melodie, M10) The share of the CLIP GEN puts on a hard climate (the insert's MIX).
constexpr float kGenClipBlend = 0.15f;
constexpr bool styleHard(int s) {
	return s == ST_TEKNO || s == ST_HARD || s == ST_DARKPSY || s == ST_TRIBE || s == ST_HARDTEK || s == ST_HARDCORE || s == ST_MENTAL || s == ST_ACIDCORE;
}
/// (v2 styles melo) The styles on the grid that accent like TECHNO (loud / soft).
constexpr bool styleAccented(int s) {
	return s == ST_MINIMAL || s == ST_TECHNO || s == ST_TEKNO || s == ST_HARD || s == ST_HITECH || s == ST_TRIBE || s == ST_HARDTEK || s == ST_HARDCORE ||
	       s == ST_MENTAL || s == ST_ACIDCORE;  // (lot 0812F gensons)
}
/// (v4 balayage) The accent off the beat (the odd stages loud): TEKNO, TRIBE.
constexpr bool styleOffbeat(int s) { return s == ST_TEKNO || s == ST_TRIBE; }
enum Target { GT_NOTES, GT_SOUND, GT_ALL, GT_COUNT };
constexpr const char* kTargetNames[GT_COUNT] = {"NOTES", "SOUND", "ALL"};
/// The kinds of MUTATE, in the order of row 2 (ALL on pad 1, the rule).
enum Kind { MK_ALL, MK_NOTES, MK_RHYTHM, MK_ACCENTS, MK_FILL, MK_SEED, MK_SOUND, MK_COUNT };
constexpr const char* kKindNames[MK_COUNT] = {"ALL", "NOTES", "RHYTHM", "ACCENTS", "FILL", "SEED", "SOUND"};

/// What GEN reads (the page PAS GEN): 0.5 = the style as it is.
struct Knobs {
	int style = ST_MINIMAL;
	float density = 0.5f;  // how much the brains play
	float grid = 0.5f;     // free time (0) .. the style's .. all on the grid (1)
	float sources = 0.5f;  // the chance of a source other than the 259 (0 = never, 1 = always)
	float space = 0.5f;    // dry (0) .. the style's .. wet (1)
	int voices = 8;        // how many voices it fills (the others rest at level 0)
	// (r1, modulation.md n. 12) GEN of SOUND draws the timbre too: after the
	// sound starting point, the oscillator, the gate's strike and the body's
	// tone are drawn in the style's ranges (kDraw). A new ROSEE (the patch's
	// " Y"); a patch of before: off (the recombination of the factory alone).
	bool draw = false;
};

/// (r1) The ranges GEN draws in, 0..1 of each control's travel, by style.
struct DrawRange {
	int param;
	float lo[ST_COUNT], hi[ST_COUNT];
};
//                                     MINIMAL AMBIENT DUB  TECHNO PSY  FOREST GLITCH BELLS
// (v2) TEKNO HARD GOA FULL-ON DARKPSY HI-TECH PSYCHILL DOWNTMPO, (v4 balayage) TRIBE HARDTEK HARDCORE,
// (lot 0812F gensons) MENTAL (between TRIBE and HARDTEK) ACIDCORE (HARDCORE's)
constexpr DrawRange kDraw[] = {
	{V_TIMBRE, {0.10f, 0.05f, 0.05f, 0.25f, 0.40f, 0.15f, 0.45f, 0.20f, 0.35f, 0.45f, 0.30f, 0.30f, 0.40f, 0.45f, 0.05f, 0.10f, 0.35f, 0.45f, 0.50f, 0.40f, 0.50f, 0.05f}, {0.40f, 0.35f, 0.30f, 0.60f, 0.85f, 0.50f, 0.95f, 0.55f, 0.70f, 0.85f, 0.70f, 0.65f, 0.85f, 0.90f, 0.35f, 0.40f, 0.75f, 0.85f, 0.95f, 0.80f, 0.95f, 0.95f}},
	{V_INDEX, {0.00f, 0.00f, 0.00f, 0.10f, 0.25f, 0.05f, 0.30f, 0.20f, 0.15f, 0.25f, 0.20f, 0.15f, 0.30f, 0.35f, 0.00f, 0.00f, 0.15f, 0.25f, 0.30f, 0.20f, 0.30f, 0.05f}, {0.25f, 0.25f, 0.20f, 0.45f, 0.75f, 0.35f, 0.90f, 0.60f, 0.50f, 0.70f, 0.60f, 0.50f, 0.80f, 0.85f, 0.25f, 0.25f, 0.55f, 0.70f, 0.80f, 0.62f, 0.80f, 0.95f}},
	{V_RATIO, {0.20f, 0.20f, 0.15f, 0.25f, 0.30f, 0.20f, 0.10f, 0.45f, 0.20f, 0.15f, 0.30f, 0.25f, 0.10f, 0.30f, 0.20f, 0.20f, 0.20f, 0.15f, 0.10f, 0.17f, 0.10f, 0.05f}, {0.55f, 0.60f, 0.45f, 0.60f, 0.80f, 0.60f, 0.95f, 0.90f, 0.55f, 0.60f, 0.80f, 0.70f, 0.90f, 0.90f, 0.60f, 0.55f, 0.60f, 0.60f, 0.70f, 0.60f, 0.70f, 0.95f}},
	{V_SYMMETRY, {0.30f, 0.40f, 0.30f, 0.20f, 0.10f, 0.30f, 0.00f, 0.40f, 0.20f, 0.10f, 0.20f, 0.20f, 0.05f, 0.10f, 0.40f, 0.30f, 0.20f, 0.10f, 0.05f, 0.15f, 0.05f, 0.05f}, {0.70f, 0.80f, 0.70f, 0.80f, 0.90f, 0.70f, 1.00f, 0.90f, 0.80f, 0.90f, 0.80f, 0.80f, 0.95f, 0.90f, 0.80f, 0.70f, 0.80f, 0.90f, 0.95f, 0.85f, 0.95f, 0.95f}},
	{V_ORDER, {0.10f, 0.30f, 0.20f, 0.10f, 0.20f, 0.20f, 0.00f, 0.30f, 0.10f, 0.10f, 0.20f, 0.15f, 0.10f, 0.10f, 0.30f, 0.20f, 0.10f, 0.10f, 0.10f, 0.10f, 0.10f, 0.05f}, {0.50f, 0.80f, 0.60f, 0.50f, 0.70f, 0.60f, 0.60f, 0.80f, 0.50f, 0.50f, 0.70f, 0.60f, 0.60f, 0.60f, 0.80f, 0.60f, 0.50f, 0.50f, 0.50f, 0.50f, 0.50f, 0.95f}},
	{V_STRIKE, {0.40f, 0.10f, 0.30f, 0.50f, 0.50f, 0.30f, 0.60f, 0.40f, 0.55f, 0.65f, 0.50f, 0.50f, 0.55f, 0.60f, 0.10f, 0.30f, 0.50f, 0.65f, 0.70f, 0.57f, 0.70f, 0.05f}, {0.80f, 0.50f, 0.70f, 0.90f, 0.95f, 0.70f, 1.00f, 0.80f, 0.95f, 1.00f, 0.90f, 0.90f, 1.00f, 1.00f, 0.45f, 0.65f, 0.90f, 1.00f, 1.00f, 0.95f, 1.00f, 0.95f}},
	{V_BTONE, {0.30f, 0.20f, 0.15f, 0.40f, 0.50f, 0.30f, 0.40f, 0.50f, 0.40f, 0.45f, 0.50f, 0.45f, 0.35f, 0.55f, 0.20f, 0.20f, 0.40f, 0.45f, 0.50f, 0.43f, 0.50f, 0.05f}, {0.60f, 0.60f, 0.45f, 0.70f, 0.90f, 0.70f, 0.95f, 0.90f, 0.75f, 0.85f, 0.90f, 0.85f, 0.80f, 0.95f, 0.55f, 0.50f, 0.80f, 0.85f, 0.90f, 0.82f, 0.90f, 0.95f}},
	{V_BINHARM, {0.40f, 0.40f, 0.40f, 0.40f, 0.30f, 0.40f, 0.20f, 0.50f, 0.40f, 0.40f, 0.30f, 0.35f, 0.30f, 0.25f, 0.40f, 0.40f, 0.40f, 0.40f, 0.35f, 0.40f, 0.35f, 0.05f}, {0.60f, 0.70f, 0.60f, 0.65f, 0.80f, 0.60f, 0.90f, 0.90f, 0.65f, 0.75f, 0.80f, 0.70f, 0.90f, 0.90f, 0.65f, 0.60f, 0.65f, 0.75f, 0.80f, 0.70f, 0.80f, 0.95f}},
};
/// (r1) The timbre of voice `kv` drawn in style `style` (the sound starting point under it).
inline void drawTimbre(float* kv, Rng& q, int style) {
	style = clampi(style, 0, ST_COUNT - 1);
	for (const DrawRange& d : kDraw) {
		const ParamDef& p = kVoiceParams[d.param];
		float u = d.lo[style] + (d.hi[style] - d.lo[style]) * q.uniform();
		float v = p.min + (p.max - p.min) * u;
		kv[d.param] = stepped(p) ? std::round(v) : v;
	}
}

/// (r2, P1) The voice's extra settings drawn too (GEN of SOUND with draw): the
/// own settings of its source, around the controls just drawn, and now and then
/// a filter after the voice, by style.
inline void drawExtra(VoiceX& x, int src, const float* kv, Rng& q, int style) {
	src = clampi(src, 0, OS_COUNT - 1);
	style = clampi(style, 0, ST_COUNT - 1);
	if (src == OS_ONDE)  // (lot2012 rosee5) a Table drawn: the table ATELIER sent goes
		for (float& f : x.sent)
			f = 0.f;
	for (int j = 0; j < 4; j++) {
		int p = kOwnMap[src].param[j];
		if (p >= 0)
			x.own[src][j] = clampf(kv[p] + (q.uniform() - 0.5f) * 0.3f, 0.f, 1.f);
	}
	//                                      MINIMAL AMBIENT DUB  TECHNO PSY  FOREST GLITCH BELLS
	static const float kFilterChance[ST_COUNT] = {0.25f, 0.5f, 0.45f, 0.3f, 0.4f, 0.45f, 0.5f, 0.3f,
	                                              0.4f, 0.45f, 0.4f, 0.35f, 0.5f, 0.4f, 0.5f, 0.45f,  // (v2 styles melo)
	                                              0.5f, 0.4f, 0.35f,  // (v4 balayage) TRIBE (the acid's filter) HARDTEK HARDCORE
	                                              0.55f, 0.45f,  // (lot 0812F gensons) MENTAL ACIDCORE: the acid's filter
	                                              0.45f};  // (lot 1212 styles) FREE
	if (q.chance(kFilterChance[style])) {
		float u = q.uniform();
		x.filt = static_cast<float>(u < 0.65f ? VF_LP : (u < 0.9f ? VF_BP : VF_HP));
		float c = q.uniform();
		x.cut = x.filt == VF_LP ? 0.45f + 0.4f * c : (x.filt == VF_BP ? 0.35f + 0.4f * c : 0.2f + 0.3f * c);
		x.res = 0.05f + 0.45f * q.uniform();
	}
	else
		x.filt = static_cast<float>(VF_OFF);
}

/// (LOT0312) The styles whose GEN may give a voice the source LYRA.
inline bool lyraStyle(int s) { return s == ST_AMBIENT || s == ST_PSY || s == ST_FOREST || s == ST_GLITCH || s == ST_PSYCHILL; }
/// (lot 1412) The styles whose GEN may give a voice the source ONDE (its tables,
/// its folds): the techno, the psy of every kind, the chill's moving tables, FREE.
inline bool ondeStyle(int s) {
	return s == ST_TECHNO || s == ST_PSY || s == ST_GOA || s == ST_FULLON || s == ST_DARKPSY || s == ST_HITECH || s == ST_PSYCHILL ||
	       s == ST_TEKNO || s == ST_MENTAL || s == ST_FREE;
}
/// (lot 2412 moteurs 2) The styles whose GEN may give a voice the source RESONA:
/// the bells, the strings, the forest.
inline bool resonaStyle(int s) {
	return s == ST_MINIMAL || s == ST_AMBIENT || s == ST_DUB || s == ST_FOREST || s == ST_GLITCH || s == ST_BELLS || s == ST_GOA ||
	       s == ST_PSYCHILL || s == ST_TRIBE || s == ST_FREE;
}
/// (lot 0412) A voice GEN gave LYRA: the Lyra's Delay, Dist, Hyper (VoiceX::lyra)
/// dosed by style, on dice of their own (`seed`: the voice's, the other draws
/// untouched); each one off (-1) when its chance fails. Off in the other styles.
inline void drawLyraFx(VoiceX& x, uint32_t seed, int style) {
	struct Dose {
		int style;
		float chance[LF_COUNT], lo[LF_COUNT], hi[LF_COUNT];
	};
	//                     Delay  Dist  Hyper      Delay Dist Hyper      Delay Dist Hyper
	static const Dose kDose[] = {
		{ST_AMBIENT, {0.7f, 0.1f, 0.4f}, {0.3f, 0.1f, 0.05f}, {0.8f, 0.3f, 0.3f}},   // the long echoes, a slow pulse
		{ST_PSYCHILL, {0.6f, 0.2f, 0.5f}, {0.25f, 0.1f, 0.1f}, {0.7f, 0.35f, 0.45f}},
		{ST_FOREST, {0.5f, 0.25f, 0.5f}, {0.2f, 0.15f, 0.1f}, {0.6f, 0.45f, 0.5f}},   // the insects: the crossed FM in squares
		{ST_PSY, {0.4f, 0.5f, 0.6f}, {0.15f, 0.2f, 0.2f}, {0.5f, 0.7f, 0.7f}},
		{ST_GLITCH, {0.3f, 0.6f, 0.7f}, {0.1f, 0.3f, 0.4f}, {0.4f, 0.9f, 1.f}},     // torn, fast squares
	};
	for (float& f : x.lyra)
		f = -1.f;
	for (const Dose& d : kDose) {
		if (d.style != style)
			continue;
		Rng q;
		q.seed(seed ^ 0x4C594658u);
		for (int k = 0; k < LF_COUNT; k++) {
			float u = q.uniform(), w = q.uniform();
			if (u < d.chance[k])
				x.lyra[k] = d.lo[k] + (d.hi[k] - d.lo[k]) * w;
		}
	}
}

struct StyleRecipe {
	float weather, grid;   // the weather, the share of voices on Core's grid
	float echo[6], verb[6];
	int sounds[6];         // the sound starting points it draws from
	int sourcePool[3];     // the sources it likes (beside the 259); (réanalyse 3) AMBIENT and BELLS
	                       // draw ADDITIVE (once PPG, SINE), DUB the REED (the melodica; once SINE)
	                       // (v1-rosee) PSY the RING (once FORMANT), FOREST the BIA and the DPO
	                       // (once 808, SINE), GLITCH the BIA and the RING (once PPG, 808)
	float brainW[B_COUNT]; // the weight of each brain
	int octLo, octHi;
	float densLo, densHi;
	int lens[3];           // the lengths of its Steps
	float busy;            // the share of stages on
	float send;            // echo and space sends
	int degrees[5];        // the degrees its notes take
	int degreeCount;
};

inline const StyleRecipe& recipe(int s) {
	static const StyleRecipe k[ST_COUNT] = {
		// MINIMAL: Steps on the grid, short, dry, few notes.
		{0.35f, 1.f, {2, 0.5f, 0.2f, 0.5f, 0.1f, 0.35f}, {6, 0.15f, 0.05f, 0.6f, 0.5f, 0.45f}, {S_BLOP, S_BIP, S_PLUCK, S_GLITCH, S_BELL, S_DROP},
		 {OS_808, OS_SINE, OS_FM}, {1.f, 0.1f, 0.f, 0.f}, -1, 2, 0.45f, 0.55f, {16, 16, 8}, 0.25f, 0.1f, {0, 0, 2, 4, 7}, 5},
		// AMBIENT: Rain and Fireflies free in time, long, wet.
		{0.25f, 0.f, {4, 0.45f, 0.55f, 0.55f, 0.6f, 0.65f}, {2, 0.85f, 0.3f, 0.5f, 0.7f, 0.8f}, {S_BELL, S_TEXTURE, S_BUBBLE, S_DROP, S_PLUCK, S_BELL},
		 {OS_FORMANT, OS_SINE, OS_ADDITIVE}, {0.3f, 0.6f, 1.f, 0.8f}, -1, 2, 0.2f, 0.4f, {12, 16, 10}, 0.35f, 0.45f, {0, 2, 4, 7, 9}, 5},
		// DUB: Steps on the grid, long echo, low.
		{0.4f, 0.8f, {5, 0.5f, 0.65f, 0.4f, 0.5f, 0.7f}, {3, 0.7f, 0.25f, 0.4f, 0.6f, 0.6f}, {S_BLOP, S_PLUCK, S_BUBBLE, S_DROP, S_BIP, S_TEXTURE},
		 {OS_808, OS_FORMANT, OS_REED}, {1.f, 0.4f, 0.3f, 0.1f}, -1, 1,  // (corr melodie, M11) -1 (was -2): over the bass (13 to 33 % under 120 Hz)
		  0.3f, 0.5f, {16, 16, 32}, 0.22f, 0.5f, {0, 3, 4, 7, 0}, 5},
		// TECHNO: Steps on the grid, busy, short room.
		{0.5f, 1.f, {2, 0.55f, 0.3f, 0.55f, 0.2f, 0.4f}, {6, 0.25f, 0.05f, 0.6f, 0.5f, 0.45f}, {S_BIP, S_BLOP, S_GLITCH, S_PLUCK, S_CRICKET, S_BIP},
		 {OS_FM, OS_808, OS_WAVE}, {1.f, 0.5f, 0.f, 0.f}, -1, 2, 0.5f, 0.7f, {16, 16, 8}, 0.45f, 0.15f, {0, 0, 3, 7, 5}, 5},
		// PSY: Uncertainty and Steps on the grid, rolling, bright.
		{0.55f, 1.f, {3, 0.6f, 0.4f, 0.75f, 0.35f, 0.5f}, {4, 0.35f, 0.1f, 0.75f, 0.6f, 0.5f}, {S_GLITCH, S_BIP, S_BLOP, S_CRICKET, S_BELL, S_GLITCH},
		 {OS_FM, OS_WAVE, OS_RING}, {1.f, 0.9f, 0.f, 0.2f}, 0, 3, 0.55f, 0.8f, {16, 12, 16}, 0.55f, 0.25f, {0, 1, 3, 4, 7}, 5},
		// FOREST: the factory's own: rain, drops, wood.
		{0.4f, 0.3f, {4, 0.5f, 0.45f, 0.65f, 0.5f, 0.6f}, {0, 0.65f, 0.2f, 0.55f, 0.6f, 0.7f}, {S_DROP, S_PLUCK, S_BUBBLE, S_BLOP, S_CRICKET, S_DROP},
		 {OS_FORMANT, OS_BIA, OS_DPO}, {0.5f, 0.5f, 1.f, 0.7f}, -1, 2, 0.3f, 0.5f, {10, 12, 8}, 0.4f, 0.35f, {0, 2, 4, 7, 9}, 5},
		// GLITCH: short strikes, ratchets, the grid half the time.
		{0.6f, 0.5f, {3, 0.7f, 0.35f, 0.8f, 0.2f, 0.45f}, {6, 0.3f, 0.02f, 0.8f, 0.4f, 0.4f}, {S_GLITCH, S_BIP, S_CRICKET, S_GLITCH, S_TEXTURE, S_BIP},
		 {OS_FM, OS_BIA, OS_RING}, {1.f, 1.f, 0.3f, 0.5f}, 0, 3, 0.4f, 0.8f, {16, 12, 7}, 0.5f, 0.25f, {0, 1, 6, 7, 10}, 5},
		// BELLS: bells and glass, Fireflies, a hall.
		{0.3f, 0.2f, {4, 0.5f, 0.45f, 0.7f, 0.5f, 0.55f}, {1, 0.75f, 0.15f, 0.8f, 0.7f, 0.7f}, {S_BELL, S_BELL, S_BIP, S_PLUCK, S_BUBBLE, S_DROP},
		 {OS_FM, OS_ADDITIVE, OS_FORMANT}, {0.6f, 0.6f, 0.2f, 1.f}, 0, 3, 0.25f, 0.45f, {12, 16, 8}, 0.3f, 0.4f, {0, 2, 4, 7, 9}, 5},
		// --- (v2 styles melo) the second page ---
		// TEKNO: free party: Steps on the grid, busy, hard short strikes, the
		// root and the minor third, the accent off the beat, a dry room.
		{0.55f, 1.f, {2, 0.6f, 0.25f, 0.6f, 0.15f, 0.35f}, {6, 0.2f, 0.03f, 0.55f, 0.4f, 0.35f}, {S_BIP, S_BLOP, S_GLITCH, S_BIP, S_CRICKET, S_PLUCK},
		 {OS_SYNC, OS_808, OS_RING}, {1.f, 0.4f, 0.f, 0.f}, -1, 1, 0.55f, 0.8f, {16, 16, 12}, 0.55f, 0.12f, {0, 0, 3, 7, 10}, 5},
		// HARD: hard techno / hardcore: Steps, very busy, metal and noise, dry.
		{0.6f, 1.f, {2, 0.65f, 0.2f, 0.7f, 0.1f, 0.3f}, {6, 0.15f, 0.02f, 0.65f, 0.35f, 0.3f}, {S_GLITCH, S_BIP, S_CRICKET, S_GLITCH, S_BLOP, S_BIP},
		 {OS_RING, OS_SYNC, OS_NOISE}, {1.f, 0.3f, 0.f, 0.f}, 0, 2,  // (corr melodie, M10) the eight hard climates by register: 0..2 (was -1..1)
		  0.6f, 0.85f, {16, 16, 8}, 0.65f, 0.1f, {0, 0, 1, 7, 6}, 5},
		// GOA: rolling sixteenths in phrygian, bright bubbles and FM, an echo.
		{0.55f, 1.f, {3, 0.6f, 0.45f, 0.7f, 0.4f, 0.55f}, {4, 0.4f, 0.1f, 0.7f, 0.6f, 0.45f}, {S_BUBBLE, S_BIP, S_BELL, S_BLOP, S_GLITCH, S_BUBBLE},
		 {OS_FM, OS_SUPERSAW, OS_WAVE}, {1.f, 0.7f, 0.f, 0.2f}, 0, 3, 0.55f, 0.8f, {16, 16, 12}, 0.6f, 0.3f, {0, 1, 3, 5, 7}, 5},
		// FULL-ON: Steps rolling, the bubbles, a short echo, bright.
		{0.6f, 1.f, {3, 0.65f, 0.35f, 0.7f, 0.3f, 0.45f}, {4, 0.3f, 0.08f, 0.7f, 0.5f, 0.4f}, {S_BLOP, S_BUBBLE, S_BIP, S_GLITCH, S_BLOP, S_PLUCK},
		 {OS_FM, OS_SUPERSAW, OS_CZ}, {1.f, 0.6f, 0.f, 0.f}, 0, 2, 0.6f, 0.85f, {16, 16, 8}, 0.65f, 0.22f, {0, 1, 3, 7, 0}, 5},
		// DARKPSY: low, metallic, uncertain, the half step that grinds, a dark room.
		{0.65f, 0.9f, {3, 0.6f, 0.5f, 0.5f, 0.3f, 0.5f}, {3, 0.55f, 0.1f, 0.35f, 0.6f, 0.45f}, {S_GLITCH, S_CRICKET, S_TEXTURE, S_BLOP, S_GLITCH, S_BIP},
		 {OS_RING, OS_BIA, OS_CHAOS}, {1.f, 1.f, 0.f, 0.3f}, -2, 1, 0.5f, 0.85f, {16, 12, 7}, 0.55f, 0.3f, {0, 1, 6, 7, 3}, 5},  // (lot 0312) CHAOS (once NOISE)
		// HI-TECH: fast, short, ratchets, FM zaps, bright.
		{0.65f, 1.f, {2, 0.75f, 0.3f, 0.8f, 0.2f, 0.4f}, {6, 0.25f, 0.02f, 0.8f, 0.4f, 0.35f}, {S_BIP, S_GLITCH, S_CRICKET, S_BIP, S_GLITCH, S_BUBBLE},
		 {OS_FM, OS_BIA, OS_SYNC}, {1.f, 0.8f, 0.f, 0.2f}, 0, 3, 0.65f, 0.9f, {16, 12, 16}, 0.7f, 0.2f, {0, 1, 4, 7, 10}, 5},
		// PSYCHILL: slow drops and bells, free in time, a deep echo, wet.
		{0.3f, 0.3f, {4, 0.45f, 0.6f, 0.5f, 0.65f, 0.65f}, {2, 0.8f, 0.25f, 0.45f, 0.7f, 0.75f}, {S_BELL, S_DROP, S_PLUCK, S_BUBBLE, S_TEXTURE, S_BELL},
		 {OS_FORMANT, OS_ADDITIVE, OS_REED}, {0.4f, 0.5f, 1.f, 0.9f}, -1, 2, 0.25f, 0.45f, {12, 16, 10}, 0.35f, 0.45f, {0, 3, 5, 7, 10}, 5},
		// DOWNTEMPO: Steps half on the grid, plucks and blops, a tape echo, warm.
		{0.35f, 0.6f, {5, 0.45f, 0.55f, 0.4f, 0.5f, 0.6f}, {3, 0.6f, 0.2f, 0.45f, 0.6f, 0.55f}, {S_PLUCK, S_BLOP, S_BELL, S_DROP, S_BUBBLE, S_PLUCK},
		 {OS_808, OS_FORMANT, OS_SINE}, {1.f, 0.4f, 0.5f, 0.3f}, -1, 2, 0.3f, 0.5f, {16, 12, 8}, 0.3f, 0.4f, {0, 2, 3, 7, 10}, 5},
		// --- (v4 balayage) the third page ---
		// TRIBE: the acid of the free party: Steps on the grid, busy, the CZ and the sync resonant,
		// the minor seventh, the accent off the beat, a dotted echo, a dry room.
		{0.55f, 1.f, {3, 0.6f, 0.4f, 0.6f, 0.25f, 0.45f}, {6, 0.25f, 0.05f, 0.55f, 0.45f, 0.35f}, {S_BLOP, S_BIP, S_PLUCK, S_BLOP, S_GLITCH, S_BUBBLE},
		 {OS_CZ, OS_SYNC, OS_808}, {1.f, 0.4f, 0.f, 0.1f}, -1, 1, 0.55f, 0.8f, {16, 16, 12}, 0.55f, 0.18f, {0, 3, 7, 10, 5}, 5},
		// HARDTEK: faster and harder: Steps, very busy, short strikes of sync and ring, dry.
		{0.6f, 1.f, {2, 0.65f, 0.25f, 0.65f, 0.15f, 0.35f}, {6, 0.18f, 0.03f, 0.6f, 0.4f, 0.32f}, {S_BIP, S_GLITCH, S_BLOP, S_CRICKET, S_BIP, S_GLITCH},
		 {OS_SYNC, OS_RING, OS_NOISE}, {1.f, 0.35f, 0.f, 0.f}, -1, 0,  // (corr melodie, M10) -1..0 (was -1..1; -2..0 tried: 21 % under 120 Hz)
		  0.6f, 0.85f, {16, 16, 8}, 0.62f, 0.1f, {0, 0, 3, 7, 1}, 5},
		// HARDCORE: crushed: the densest Steps, metal and noise, the half step, ratchets, the driest.
		{0.65f, 1.f, {2, 0.7f, 0.15f, 0.7f, 0.1f, 0.25f}, {6, 0.12f, 0.02f, 0.65f, 0.3f, 0.25f}, {S_GLITCH, S_BIP, S_GLITCH, S_CRICKET, S_BIP, S_BLOP},
		 {OS_RING, OS_NOISE, OS_SYNC}, {1.f, 0.25f, 0.f, 0.f}, 0, 1,  // (corr melodie, M10) 0..1 (was -1..1: 3.98 dB from TEKNO)
		  0.65f, 0.9f, {16, 16, 8}, 0.72f, 0.08f, {0, 0, 1, 7, 6}, 5},
		// --- (lot 0812F gensons) the rack's acid of the free party (s_mental: 180-200 BPM) ---
		// MENTAL: hard stabs of the CZ and the sync, the tight minor (root, minor third, fifth,
		// the half step), busy sixteenths, metal crickets, a short dotted echo, dry.
		{0.6f, 1.f, {3, 0.65f, 0.3f, 0.65f, 0.2f, 0.4f}, {6, 0.18f, 0.03f, 0.6f, 0.4f, 0.3f}, {S_BIP, S_GLITCH, S_BLOP, S_CRICKET, S_BIP, S_GLITCH},
		 {OS_CZ, OS_SYNC, OS_RING}, {1.f, 0.35f, 0.f, 0.f}, 0, 2,  // (corr melodie, M10) 0..2 (was -1..1)
		  0.6f, 0.85f, {16, 16, 12}, 0.62f, 0.12f, {0, 3, 7, 0, 1}, 5},
		// ACIDCORE: harder: the densest, the CZ crushed with noise, the root hammered, the driest.
		{0.65f, 1.f, {2, 0.7f, 0.2f, 0.7f, 0.1f, 0.3f}, {6, 0.12f, 0.02f, 0.65f, 0.3f, 0.25f}, {S_GLITCH, S_BIP, S_BLOP, S_GLITCH, S_CRICKET, S_BIP},
		 {OS_CZ, OS_NOISE, OS_RING}, {1.f, 0.25f, 0.f, 0.f}, 1, 3,  // (corr melodie, M10) 1..3 (was -1..1)
		  0.65f, 0.9f, {16, 16, 8}, 0.7f, 0.08f, {0, 0, 3, 7, 1}, 5},
		// (lot 1212 styles) FREE: no frame: half on the grid, the four brains alike, a sound of each
		// kind, odd lengths, the notes anywhere in the scale, a middle room.
		{0.45f, 0.5f, {3, 0.55f, 0.45f, 0.6f, 0.4f, 0.5f}, {4, 0.5f, 0.1f, 0.6f, 0.6f, 0.55f}, {S_BLOP, S_BELL, S_GLITCH, S_DROP, S_PLUCK, S_BIP},
		 {OS_FM, OS_FORMANT, OS_RING}, {1.f, 1.f, 1.f, 1.f}, -1, 3, 0.3f, 0.7f, {16, 12, 7}, 0.45f, 0.3f, {0, 1, 4, 6, 9}, 5},
	};
	return k[s < 0 ? 0 : (s >= ST_COUNT ? ST_COUNT - 1 : s)];
}

/// The stages of a voice in a style: `len` stages, a share `busy` on, spread
/// as evenly as a Euclidean rhythm (rotated), notes from the style's degrees.
inline void writeStages(Sequence& q, Rng& r, const StyleRecipe& sr, int len, float busy, int style) {
	int hits = clampi(static_cast<int>(std::lround(busy * len)), 1, len);
	int rot = r.below(len);
	for (int i = 0; i < kStagesMax; i++) {
		Stage& x = q.st[i];
		x = Stage();
		if (i >= len) {
			x.on = false;
			continue;
		}
		int j = (i + rot) % len;
		x.on = (j * hits) % len < hits;  // Bjorklund's spread
		x.degree = static_cast<int8_t>(sr.degrees[r.below(sr.degreeCount)]);
		x.vel = static_cast<uint8_t>(styleAccented(style) ? (r.chance(0.25f) ? 55 : 100) : 70 + r.below(50));
		// (v2 styles melo) TEKNO: the accent off the beat (the odd stages loud); (v4 balayage) TRIBE too
		if (styleOffbeat(style) && x.on)
			x.vel = static_cast<uint8_t>(i % 2 ? 118 : 78);
		x.prob = static_cast<uint8_t>(style == ST_AMBIENT || style == ST_FOREST || style == ST_PSYCHILL ? (r.chance(0.5f) ? 100 : 60 + r.below(40))
		                                                                                                : (r.chance(0.85f) ? 100 : 70));
		x.ratchet = static_cast<uint8_t>((style == ST_GLITCH && r.chance(0.2f)) || (style == ST_HITECH && r.chance(0.3f)) ||
		                                         (style == ST_HARDCORE && r.chance(0.15f)) ||  // (v4 balayage) the rolls of the hardcore
		                                         (style == ST_ACIDCORE && r.chance(0.1f))  // (lot 0812F gensons)
		                                     ? 2 + r.below(2)
		                                     : 1);
		x.mod = static_cast<int8_t>(r.below(40) - 20);
	}
}

/// (v10, pass 2) A voice of GEN that is struck is heard. Of 912 voices (19 climates,
/// 6 draws, tools/v10_rosee_voices.cpp) 132 were struck and inaudible (14.5 %):
///  - in BLOP (107 of them) the function only pings the vactrol, 2 ms + 500 ms x
///    Decay^3, and the vactrol takes 12 ms to light up: bip (Decay 0.08) and glitch
///    (0.04) came out 12 to 25 dB under a pluck. The least Decay for its Strike gives a
///    ping the gate opens to; it rings 60 to 100 ms longer, the tail is the vactrol's;
///  - the gate is a low pass too: the higher the voice, the harder it must be struck;
///  - a band pass after a gated voice, any filter but a high pass after the crickets
///    (all treble), took away what was left.
/// Draws only: a factory climate, a voice kept, a patch keep theirs. Not in
/// generate(), whose results are held by a fingerprint (test_v4_balayage_a_empreinte):
/// generateHeard() below applies it to what GEN gives the player.
inline float gateStrikeMin(float octave) { return clampf(0.45f + 0.12f * std::max(0.f, octave), 0.45f, 0.9f); }
inline float blopDecayMin(float strike, float octave) { return 0.42f - 0.22f * strike + 0.03f * std::max(0.f, octave); }
inline void hearVoice(float* kv, VoiceX* x) {
	const int lpg = static_cast<int>(std::lround(kv[V_LPG]));
	const float oct = kv[V_OCTAVE];
	const bool gated = lpg != LPG_OPEN && kv[V_OSC] > 0.f;
	if (gated) {
		kv[V_STRIKE] = std::max(kv[V_STRIKE], gateStrikeMin(oct));
		if (lpg == LPG_BLOP)
			kv[V_DECAY] = std::max(kv[V_DECAY], blopDecayMin(kv[V_STRIKE], oct));
	}
	if (!x)
		return;
	const int filt = static_cast<int>(std::lround(x->filt));
	if (kv[V_OSC] <= 0.f && kv[V_GRAINS] > 0.5f && (filt == VF_LP || filt == VF_BP))
		x->filt = static_cast<float>(VF_OFF);  // the crickets
	else if (gated && filt == VF_BP) {
		x->filt = static_cast<float>(VF_LP);
		x->cut = std::max(x->cut, 0.6f);
	}
	else if (gated && filt == VF_LP && oct >= 1.f)
		x->cut = std::max(x->cut, 0.65f);
}

/// GEN: climate `c` (holding what plays) rewritten in style `k.style` from
/// `seed`, voices whose bit is in `keep` untouched, `target` NOTES / SOUND / ALL.
inline void generate(Climate& c, uint32_t seed, const Knobs& k, uint8_t keep, int target) {
	const StyleRecipe& sr = recipe(k.style);
	Rng r;
	r.seed(seed * 2654435761u + 17u);
	bool notes = target != GT_SOUND, sound = target != GT_NOTES;
	float dens = clampf(k.density, 0.f, 1.f);
	auto around = [](float styleV, float knob) {  // 0.5 = the style's, 0 / 1 = the ends
		knob = clampf(knob, 0.f, 1.f);
		return knob < 0.5f ? styleV * knob * 2.f : styleV + (1.f - styleV) * (knob - 0.5f) * 2.f;
	};
	float gridShare = around(sr.grid, k.grid);
	float wet = clampf(k.space, 0.f, 1.f) * 2.f;  // x0 .. x2 of the style's sends
	if (notes) {
		c.g[G_WEATHER] = clampf(sr.weather + (dens - 0.5f) * 0.3f, 0.05f, 0.9f);
		c.g[G_GRID] = 0.f;
	}
	if (sound) {
		for (int e = 0; e < 6; e++) {
			c.g[G_ECHO_ZONE + e] = sr.echo[e];
			c.g[G_VERB_PROGRAM + e] = sr.verb[e];
		}
		c.g[G_ECHO_LEVEL] = clampf(sr.echo[5] * (0.5f + 0.5f * wet), 0.f, 1.f);
		c.g[G_VERB_LEVEL] = clampf(sr.verb[5] * (0.5f + 0.5f * wet), 0.f, 1.f);
	}
	// (v2 styles melo, the drives of v1) The hard styles: the insert CLIP on
	// the climate (slot A when free or a CLIP, else B; another effect stays).
	if (sound && styleHard(k.style)) {
		Rng d;
		d.seed(seed ^ 0xC1B5u);
		static const int kTypes[4] = {core::drive::DT_HARD, core::drive::DT_STACK, core::drive::DT_RECT, core::drive::DT_FUZZ};
		uint8_t* slot = c.ins.fx == core::IFX_NONE || c.ins.fx == core::IFX_CLIP     ? &c.ins.fx
		                : c.ins.fx2 == core::IFX_NONE || c.ins.fx2 == core::IFX_CLIP ? &c.ins.fx2
		                                                                             : nullptr;
		if (slot) {
			*slot = core::IFX_CLIP;
			// (corr melodie, M10) blended with the dry climate: the eight hard climates came
			// out a wall (PLR 1.0 to 5.4 dB); the grind stays under the strikes.
			(slot == &c.ins.fx ? c.ins.mix : c.ins.mix2) = kGenClipBlend;
			// (v6) marked as GEN's (InsertState::spare[2]): a soft GEN takes it off
			c.ins.spare[2] |= slot == &c.ins.fx ? kGenClipA : kGenClipB;
			float* q = c.ins.p[core::IFX_CLIP];
			q[0] = static_cast<float>(kTypes[d.below(4)]);
			// DRIVE: (v4 balayage) HARDTEK harder, HARDCORE the hardest (the others as before)
			// (v10, pass 2) TRIBE, HARDTEK, HARDCORE lighter (0.2, 0.3, 0.4 + 0.25, 0.25, 0.3 before: few attacks left)
			// (lot 0812F gensons) MENTAL as HARDTEK, ACIDCORE as HARDCORE
			const float lo = k.style == ST_HARDCORE || k.style == ST_ACIDCORE ? 0.3f : k.style == ST_HARDTEK || k.style == ST_MENTAL ? 0.2f : k.style == ST_TRIBE ? 0.12f : 0.2f;
			q[1] = lo + (k.style == ST_TRIBE || k.style == ST_HARDTEK || k.style == ST_MENTAL ? 0.18f : 0.25f) * d.uniform();
			q[2] = 0.6f + 0.25f * d.uniform();  // TONE
			q[3] = 0.6f;                        // LEVEL: the match of the loudness follows
			q[4] = 0.1f + 0.2f * d.uniform();   // TIGHT
		}
	}
	// (v6, final reanalysis) A soft style after a hard one: the CLIP the hard GEN
	// put there goes (HARDCORE then AMBIENT kept it: -24.6 LUFS, squashed); a
	// CLIP the hand put (no mark) stays.
	// (v10) Whatever the Target: it is on NOTES on a new ROSEE, so only the very
	// first GEN (an empty module: ALL) drew the sound, and AMBIENT after HARDCORE
	// by the hand's gesture kept the CLIP (v8: -24.6 LUFS, crest 1.55 V).
	else if (!styleHard(k.style)) {
		if ((c.ins.spare[2] & kGenClipA) && c.ins.fx == core::IFX_CLIP) {
			c.ins.fx = core::IFX_NONE;
			c.ins.mix = 1.f;  // (corr melodie, M10) the blend goes with it
		}
		if ((c.ins.spare[2] & kGenClipB) && c.ins.fx2 == core::IFX_CLIP) {
			c.ins.fx2 = core::IFX_NONE;
			c.ins.mix2 = 1.f;
		}
		c.ins.spare[2] &= static_cast<uint8_t>(~(kGenClipA | kGenClipB));
	}
	static const float kPan[kVoices] = {-0.55f, 0.5f, -0.3f, 0.3f, -0.7f, 0.65f, -0.1f, 0.15f};
	int voices = clampi(k.voices, 1, kVoices);
	float wsum = 0.f;
	for (float w : sr.brainW)
		wsum += w;
	for (int v = 0; v < kVoices; v++) {
		uint32_t vs = r.next();
		if ((keep >> v) & 1u)
			continue;
		Rng q;
		q.seed(vs);
		float* kv = c.v[v];
		if (sound) {
			int s = sr.sounds[q.below(6)];
			loadSound(s, kv);
			c.sound[v] = static_cast<int8_t>(s);
			c.soundDb[v] = 0.f;  // the level of the sound loaded before goes with it
			c.src[v] = static_cast<int8_t>(q.chance(clampf(k.sources, 0.f, 1.f)) ? sr.sourcePool[q.below(3)] : OS_259);
			// (LOT0312) LYRA in the styles of textures and the psy, on its own draw (q's
			// untouched): a voice next to one that plays it takes it more often, so
			// that the pairs cross.
			if (lyraStyle(k.style)) {
				Rng ql;
				ql.seed(vs ^ 0x4C595241u);
				bool partner = (v & 1) && c.src[v - 1] == OS_LYRA;
				if ((c.src[v] != OS_259 || partner) && ql.chance(partner ? 0.6f : 0.15f))
					c.src[v] = static_cast<int8_t>(OS_LYRA);
			}
			// (lot 1412) ONDE, on its own draw too (q's untouched): a voice that took a
			// source other than the 259 (and not LYRA) takes ONDE one time in four.
			if (ondeStyle(k.style) && c.src[v] != OS_259 && c.src[v] != OS_LYRA) {
				Rng qo;
				qo.seed(vs ^ 0x4F4E4445u);
				if (qo.chance(0.25f))
					c.src[v] = static_cast<int8_t>(OS_ONDE);
			}
			// (lot 2412 moteurs 2) RESONA the same way, among those still on another source.
			if (resonaStyle(k.style) && c.src[v] != OS_259 && c.src[v] != OS_LYRA && c.src[v] != OS_ONDE) {
				Rng qr;
				qr.seed(vs ^ 0x5245534Fu);
				if (qr.chance(0.3f))
					c.src[v] = static_cast<int8_t>(OS_RESONA);
			}
			kv[V_OCTAVE] = static_cast<float>(sr.octLo + q.below(sr.octHi - sr.octLo + 1));
			if (k.draw) {  // (r1) the timbre drawn too (a new ROSEE): its own dice, the notes' untouched
				Rng t;
				t.seed(vs ^ 0x5bd1e995u);
				drawTimbre(kv, t, k.style);
				drawExtra(c.vx[v], c.src[v], kv, t, k.style);  // (r2, P1)
				if (c.src[v] == OS_LYRA)  // (lot 0412) its delay, distortion, LFO
					drawLyraFx(c.vx[v], vs, k.style);
			}
			if (q.chance(0.4f)) {
				kv[V_BODY] = 0.3f + 0.4f * q.uniform();
				kv[V_BTYPE] = static_cast<float>(q.below(BODY_COUNT));
			}
			kv[V_DECAY] = clampf(kv[V_DECAY] * (0.7f + 0.6f * q.uniform()), 0.f, 1.f);
			kv[V_LEVEL] = v < voices ? 0.45f + 0.3f * q.uniform() : 0.f;
			kv[V_PAN] = kPan[v];
			kv[V_ECHO] = clampf(sr.send * wet * (0.5f + q.uniform()), 0.f, 1.f);
			kv[V_SPACE] = clampf(sr.send * wet * (0.6f + 0.8f * q.uniform()), 0.f, 1.f);
		}
		else
			q.next();
		if (notes) {
			float pick = q.uniform() * (wsum > 0.f ? wsum : 1.f);
			int b = 0;
			for (; b < B_COUNT - 1; b++) {
				if (pick < sr.brainW[b])
					break;
				pick -= sr.brainW[b];
			}
			while (b > 0 && sr.brainW[b] <= 0.f)  // (CELLS, PARROT: not in the recipes, genBrains() below)
				b--;
			kv[V_BRAIN] = static_cast<float>(b);
			kv[V_DENSITY] = clampf(sr.densLo + (sr.densHi - sr.densLo) * q.uniform() + (dens - 0.5f) * 0.5f, 0.05f, 1.f);
			kv[V_GRID] = q.chance(gridShare) ? 1.f : 0.f;
			int len = sr.lens[q.below(3)];
			kv[V_SLEN] = static_cast<float>(len);
			kv[V_SRATE] = 0.2f + 0.3f * q.uniform();
			kv[V_SGATE] = 0.3f + 0.4f * q.uniform();
			kv[V_SSPREAD] = styleAccented(k.style) ? 0.f : 0.15f * q.uniform();
			kv[V_UMUTATE] = 0.05f + 0.25f * q.uniform();
			kv[V_URATE] = 0.2f + 0.4f * q.uniform();
			kv[V_RRATE] = 0.2f + 0.5f * q.uniform();
			kv[V_RLEAVES] = q.uniform();
			kv[V_FRATE] = 0.2f + 0.5f * q.uniform();
			kv[V_FCOUPLE] = q.uniform();
			c.seed[v] = q.next() | 1u;
			writeStages(c.seq[v], q, sr, len, clampf(sr.busy * (0.6f + 0.8f * q.uniform()) + (dens - 0.5f) * 0.4f, 0.05f, 1.f), k.style);
		}
	}
}

/// (v10, pass 2) What GEN gives the player: generate(), then each voice whose sound
/// was drawn made audible (hearVoice draws nothing: the rest is generate()'s).
/// (corr melodie, M13) The bright climates (GLITCH, BELLS, HI-TECH, FULL-ON): what closed
/// their treble is the gate itself, BLOP / PLUCK (the vactrol's low pass follows the
/// strike down; measured on GLITCH: 0.12 % above 6 kHz gated, 7.1 % OPEN; Timbre, the
/// body's tone, the noise's tone and the space moved nothing). A draw opens the gate of
/// the voices of the oscillator (BELLS 0.4 %, FULL-ON 0.5 % open: airEq below).
inline bool brightClimate(int style) { return style == ST_GLITCH || style == ST_BELLS || style == ST_HITECH || style == ST_FULLON; }
inline void openBright(float* kv) {
	if (kv[V_OSC] > 0.f)
		kv[V_LPG] = static_cast<float>(LPG_OPEN);
}
/// (corr melodie, M13) and BELLS / FULL-ON, open already, have little above 6 kHz in their
/// sources (0.4, 0.5 %; Index, Timbre, the filter moved it under 2 %): an EQ of air on the
/// climate's insert (a free slot), HIGH +15 dB from 6 kHz. A climate of another style
/// takes off the one GEN put (marked); one the hand put stays.
/// (lot14) `open`: the gates of its voices are true amplifiers (genDew, VCA): +8 dB are enough
/// (+15 put a quarter of the sound over 6 kHz, tests/moteurs/rosee_lieux.cpp bright).
inline void airEq(Climate& c, int style, bool open = false) {
	core::InsertState& ins = c.ins;
	if ((ins.spare[2] & kGenAirA) && ins.fx == core::IFX_EQ)
		ins.fx = core::IFX_NONE;
	if ((ins.spare[2] & kGenAirB) && ins.fx2 == core::IFX_EQ)
		ins.fx2 = core::IFX_NONE;
	ins.spare[2] &= static_cast<uint8_t>(~(kGenAirA | kGenAirB));
	if (style != ST_BELLS && style != ST_FULLON)
		return;  // GLITCH, HI-TECH: their open gate is enough (7.1, 4.1 %; +9 dB took them to 24, 17 %)
	if (ins.fx == core::IFX_EQ || ins.fx2 == core::IFX_EQ)
		return;  // the hand's EQ: A and B share its settings, a second one would double them
	const bool second = ins.fx != core::IFX_NONE;
	if (second && ins.fx2 != core::IFX_NONE)
		return;
	(second ? ins.fx2 : ins.fx) = core::IFX_EQ;
	(second ? ins.mix2 : ins.mix) = 1.f;
	ins.spare[2] |= second ? kGenAirB : kGenAirA;
	float* e = ins.p[core::IFX_EQ];
	for (int i = 0; i < 5; i++)
		e[i] = 0.5f;  // LOW, MID flat
	e[5] = open ? 0.767f : 1.f;  // HIGH +15 dB (+8)
	e[6] = 0.586f;    // from 6 kHz (core::insdyn::eqHighHz)
}
/// (corrfiltres, M1) A voice's filter MODEL (VX_MODEL): in place of the filter drawn, or on
/// a voice without one, two times in five one of the style's list. Cutoff 30 x 2^(9.2 c).
inline void voiceFilterTake(float& model, float& cut, float& res, const float* kv, int style, core::genfilter::Dice& d) {
	namespace gf = core::genfilter;
	const bool crickets = kv[V_OSC] <= 0.f && kv[V_GRAINS] > 0.5f;  // all treble (hearVoice)
	if (crickets)
		return;
	const gf::Pick p = gf::pick(gf::tasteOf(kStyleNames[clampi(style, 0, ST_COUNT - 1)]), d, static_cast<int>(std::lround(kv[V_LPG])) == LPG_OPEN, false);
	model = static_cast<float>(p.model);
	res = p.reso;
	cut = gf::highModel(p.model) ? d.range(0.2f, 0.38f) : gf::combModel(p.model) ? d.range(0.3f, 0.6f) : gf::thinModel(p.model) ? d.range(0.45f, 0.65f) : d.range(0.6f, 0.88f);
}
inline void genVoiceFilter(VoiceX& x, const float* kv, uint32_t seed, int style) {
	core::genfilter::Dice d(seed);
	x.model = 0.f;
	if (d.chance(0.4f))
		voiceFilterTake(x.model, x.cut, x.res, kv, style, d);
	// (29/12) A filter that moves, half of the time (dice of its own: what was drawn before is the same).
	core::genfilter::Dice e(seed ^ 0x53484150u);
	if ((x.model > 0.f || x.filt > 0.f) && e.chance(0.5f)) {
		float* s = x.shape.v;
		s[core::shape::SH_FAMT] = e.chance(0.75f) ? e.range(0.15f, 0.55f) : -e.range(0.1f, 0.3f);
		s[core::shape::SH_FATK] = e.chance(0.35f) ? e.range(0.1f, 0.5f) : 0.f;
		s[core::shape::SH_FDEC] = e.range(0.2f, 0.7f);
		if (s[core::shape::SH_FAMT] > 0.f)
			x.cut = std::max(0.25f, x.cut - 0.3f * s[core::shape::SH_FAMT]);
	}
}
/// (lot14) What a climate is made of: two kinds of drop and two of body that its voices
/// share, the first more often. Eight voices of one place, not eight samples of a catalogue.
struct DewPalette {
	int drop[2], body[2];
	explicit DewPalette(uint32_t seed) {
		core::genfilter::Dice d(seed ^ 0x50414C45u);
		auto two = [&d](int* to, int count) {  // two different ones, never the first of the list
			to[0] = 1 + d.below(count - 1);
			to[1] = 1 + (to[0] + d.below(count - 2)) % (count - 1);
		};
		two(drop, dew::DM_COUNT);
		two(body, dew::BM_COUNT);
	}
};
/// (lot14) The kinds of drop, gate and body, and the place of the strikes (Dew.hpp), dice of
/// their own: what was drawn before is drawn the same. No style here: every kind may come in
/// every one. `place` false: the sound alone, the mix stays the hand's.
inline void genDew(VoiceX& x, float* kv, uint32_t seed, const DewPalette& of, bool place = true) {
	core::genfilter::Dice d(seed ^ 0x44455753u);
	auto rest = [&x](int i) { x.dew[i] = kVxDefs[VX_DEW + i].def; };
	for (int i : {DS_DROP, DS_GATE, DS_AMT, DS_BODY, DS_VARY})
		rest(i);
	x.shape.rest();  // (29/12) a new sound: not the envelopes, the drive and the fold of the one before
	const bool low = kv[V_OCTAVE] <= -1.f;  // a bass stays a point in the middle of its place
	if (kv[V_DROP] <= 0.05f && !low && d.chance(0.16f))
		kv[V_DROP] = d.range(0.3f, 0.6f);
	if (kv[V_DROP] > 0.05f && d.chance(0.68f))
		x.dew[DS_DROP] = static_cast<float>(of.drop[d.chance(0.65f) ? 0 : 1]);
	const float gate = d.range(0.f, 1.f);
	x.dew[DS_GATE] = static_cast<float>(gate < 0.3f ? dew::GM_GLOW : gate < 0.46f ? dew::GM_BONGO : dew::GM_292);
	// OPEN on the 292 lets nearly nothing of an oscillator through (Dew.hpp, Vca): the
	// climates that open their gates to be bright are heard with a gate that opens.
	if (static_cast<int>(std::lround(kv[V_LPG])) == LPG_OPEN && kv[V_OSC] > 0.f && x.dew[DS_GATE] == static_cast<float>(dew::GM_292))
		x.dew[DS_GATE] = static_cast<float>(dew::GM_VCA);
	x.dew[DS_AMT] = d.range(0.2f, 0.85f);
	if (kv[V_BODY] > 0.1f && d.chance(0.62f)) {
		const int b = of.body[d.chance(0.65f) ? 0 : 1];
		x.dew[DS_BODY] = static_cast<float>(b);
		// A bowl, a bell, a gong ring for seconds: shorter where the strikes are close.
		if (dew::kSpecs[b].seconds > 5.f)
			kv[V_BDECAY] = clampf(kv[V_BDECAY], 0.15f, 0.62f - 0.3f * clampf(kv[V_DENSITY], 0.f, 1.f));
	}
	if (d.chance(0.8f))
		x.dew[DS_VARY] = d.range(0.12f, 0.6f);
	if (!place)
		return;
	for (int i : {DS_WIDTH, DS_SCATTER, DS_DISTANCE})
		rest(i);
	if (d.chance(0.75f))
		x.dew[DS_WIDTH] = low ? d.range(0.05f, 0.2f) : d.range(0.2f, 0.8f);
	if (d.chance(0.6f) && !low)
		x.dew[DS_SCATTER] = d.range(0.15f, 0.7f);
	if (d.chance(0.45f) && !low)
		x.dew[DS_DISTANCE] = d.range(0.1f, 0.6f);
}
/// (lot 2512, machines) CELLS and PARROT in a GEN, dice of their own: two climates in five
/// give one or two voices (never the first) to them, a parrot only at the right of a voice
/// that speaks. The others stay as they were drawn.
inline void genBrains(Climate& c, uint32_t seed, int style, uint8_t keep) {
	core::genfilter::Dice d(seed ^ 0x42524E53u);
	if (!d.chance(0.42f))
		return;
	const int n = d.chance(0.4f) ? 2 : 1;
	for (int i = 0; i < n; i++) {
		const int v = 1 + d.below(kVoices - 1);
		const bool parrot = d.chance(0.55f);
		float* k = c.v[v];
		const float* left = c.v[v - 1];
		if (((keep >> v) & 1u) || k[V_LEVEL] <= 0.f)
			continue;
		const bool slow = style == ST_AMBIENT || style == ST_PSYCHILL || style == ST_FOREST;
		if (parrot && left[V_LEVEL] > 0.f && static_cast<int>(std::lround(left[V_BRAIN])) != B_PARROT) {
			static constexpr uint8_t kDelays[8] = {2, 3, 4, 4, 6, 8, 8, 12};
			static constexpr int8_t kTrans[8] = {0, 0, 2, 4, -3, 7, 4, -7};
			k[V_BRAIN] = B_PARROT;
			k[V_USRC] = 0.f;
			k[V_UBITS] = kDelays[d.below(8)];
			k[V_STRANS] = kTrans[d.below(8)];
			k[V_FCOUNT] = static_cast<float>(1 + d.below(3));
			k[V_SSPREAD] = d.chance(0.6f) ? 0.f : d.range(0.1f, 0.4f);
			k[V_GRID] = left[V_GRID];
			k[V_DENSITY] = std::fmax(k[V_DENSITY], 0.45f);
		}
		else {
			static constexpr uint8_t kWidths[6] = {5, 7, 8, 8, 12, 16};
			k[V_BRAIN] = B_CELLS;
			k[V_USRC] = static_cast<float>(d.below(4));
			k[V_UBITS] = kWidths[d.below(6)];
			k[V_URANGE] = static_cast<float>(4 + d.below(8));
			k[V_UMUTATE] = d.chance(0.5f) ? 0.f : d.range(0.1f, 0.4f);
			k[V_URATE] = slow ? d.range(0.2f, 0.45f) : d.range(0.4f, 0.65f);
		}
	}
}
inline void generateHeard(Climate& c, uint32_t seed, const Knobs& k, uint8_t keep, int target) {
	auto lent = [&c](int v) {  // CELLS and PARROT read the controls of the other brains their own way
		const int b = static_cast<int>(std::lround(c.v[v][V_BRAIN]));
		return b == B_CELLS || b == B_PARROT;
	};
	bool was[kVoices];
	for (int v = 0; v < kVoices; v++)
		was[v] = lent(v);
	generate(c, seed, k, keep, target);
	if (target != GT_SOUND) {
		genBrains(c, seed, k.style, keep);
		for (int v = 0; v < kVoices; v++)  // a voice that leaves them: these controls back where they start
			if (was[v] && !((keep >> v) & 1u) && !lent(v))
				for (int p : {V_STRANS, V_UBITS, V_USRC, V_URANGE, V_FCOUNT})
					c.v[v][p] = kVoiceParams[p].def;
	}
	if (target == GT_NOTES)
		return;
	airEq(c, k.style, k.draw);  // (corr melodie, M13)
	const DewPalette of(seed);
	for (int v = 0; v < kVoices; v++)
		if (!((keep >> v) & 1u)) {
			c.vx[v].bank[MAIN] = c.vx[v].bank[AMOUNT] = 0.f;
			if (brightClimate(k.style))
				openBright(c.v[v]);  // (corr melodie, M13) before hearVoice: an open gate needs no least strike
			hearVoice(c.v[v], k.draw ? &c.vx[v] : nullptr);
			if (k.draw)
				genDew(c.vx[v], c.v[v], seed ^ (0x0D0E0B0Du + static_cast<uint32_t>(v) * 0x9E3779B1u), of);  // (lot14)
			if (k.draw)
				genVoiceFilter(c.vx[v], c.v[v], seed ^ (0x46494C00u + static_cast<uint32_t>(v) * 0x9E3779B1u), k.style);
		}
}

/// (lot 1212 styles) LIBERTE on what GEN wrote (core/Liberty.hpp): in each
/// voice not kept, the stages' rhythm broken (a stage turned off, on, moved),
/// degrees out of the motif, a ratchet now and then, velocities and timbre
/// pulled. Target SOUND: the notes stay. 0: nothing drawn.
inline void libertyClimate(Climate& c, uint32_t seed, uint8_t keep, int target, float amt) {
	core::Liberty L(amt, seed ^ 0x2055Eu);
	if (!L.on() || target == GT_SOUND)
		return;
	for (int v = 0; v < kVoices; v++) {
		if ((keep >> v) & 1u)
			continue;
		Stage* st = c.seq[v].st;
		bool on[kStagesMax] = {};
		for (int i = 0; i < kStagesMax; i++)
			on[i] = st[i].on;
		L.rhythm(on, kStagesMax, [&](int from, int to) {
			if (to < 0)
				st[from].on = false;
			else if (from < 0)
				st[to].on = true;
			else {
				const Stage s0 = st[from];
				st[to] = s0;
				st[from].on = false;
			}
		});
		for (int i = 0; i < kStagesMax; i++) {
			const int d = L.degree(st[i].degree);
			st[i].degree = static_cast<int8_t>(d < -24 ? -24 : (d > 36 ? 36 : d));
			if (st[i].ratchet == 1 && L.roll(0.06f))
				st[i].ratchet = 2;
			st[i].vel = static_cast<uint8_t>(L.pull(static_cast<float>(st[i].vel), 20.f, 127.f));
			st[i].mod = static_cast<int8_t>(L.pull(static_cast<float>(st[i].mod), -64.f, 63.f));
		}
	}
}

/// A voice: its controls, its stages, its seed, its source.
struct VoiceState {
	float bank[BANK_CTLS] = {};
	float k[VP_COUNT] = {};
	Sequence seq;
	uint32_t seed = 1;
	int8_t src = 0;
	int8_t sound = -1;
	float soundDb = 0.f;  // (lot 0812B) the level of a starting point the hand gave (Climates.hpp soundTrimDb)
	float fmodel = 0.f, fcut = 0.7f, fres = 0.2f;  // (corrfiltres, M1) its filter's MODEL, cutoff, resonance
	float own[4] = {-1.f, -1.f, -1.f, -1.f};  // its source's own settings (kOwnMap; -1: the control plays)
	float dew[DS_COUNT] = {0.f, 0.f, 0.5f, 0.f, 0.f, 0.f, 0.f, 0.f};  // (lot14) VoiceX::dew
	core::shape::Set shape;  // (29/12) VoiceX::shape
};
/// (corrfiltres, M1) MUTATE of the SOUND, or ALL: the voice's MODEL changes now and then.
inline void mutateFilter(VoiceState& out, float amount, int kind, uint32_t seed, int style) {
	core::genfilter::Dice d(seed ^ 0x46494C4Du);
	if ((kind == MK_ALL || kind == MK_SOUND) && core::genfilter::mutates(d, out.fmodel >= 0.5f, kind == MK_ALL ? 0.6f * amount : amount))
		voiceFilterTake(out.fmodel, out.fcut, out.fres, out.k, style, d);
}
/// (lot14) MUTATE of the SOUND, or ALL: now and then another drop, another gate, another body
/// (those the voice makes heard), the amounts move. Where the strikes land stays the hand's.
inline void mutateDew(VoiceState& out, float amount, int kind, uint32_t seed) {
	if (kind != MK_ALL && kind != MK_SOUND)
		return;
	core::genfilter::Dice d(seed ^ 0x44455732u);
	const float a = kind == MK_ALL ? 0.6f * amount : amount;
	// Another place of the list, never the one it has.
	auto other = [&](int i, int count) {
		const int now = clampi(static_cast<int>(std::lround(out.dew[i])), 0, count - 1);
		out.dew[i] = static_cast<float>((now + 1 + d.below(count - 1)) % count);
	};
	const bool drop = d.chance(0.45f * a), gate = d.chance(0.35f * a), body = d.chance(0.45f * a);
	if (drop && out.k[V_DROP] > 0.05f)
		other(DS_DROP, dew::DM_COUNT);
	if (gate)
		other(DS_GATE, dew::GM_COUNT);
	if (body && out.k[V_BODY] > 0.1f)
		other(DS_BODY, dew::BM_COUNT);
	out.dew[DS_AMT] = clampf(out.dew[DS_AMT] + 0.3f * a * d.range(-1.f, 1.f), 0.f, 1.f);
	if (out.dew[DS_VARY] > 0.f)
		out.dew[DS_VARY] = clampf(out.dew[DS_VARY] + 0.2f * a * d.range(-1.f, 1.f), 0.05f, 1.f);
	core::shape::mutate(out.shape, a, [&] { return d.range(0.f, 1.f); });  // (29/12) what is on moves
}

/// MUTATE: `out` = `anchor` varied `amount` (0..1) of kind `kind`, from `seed`.
inline void mutate(VoiceState& out, const VoiceState& anchor, float amount, int kind, uint32_t seed) {
	out = anchor;
	amount = clampf(amount, 0.f, 1.f);
	Rng r;
	r.seed(seed * 2246822519u + 3u);
	static const int kDeg[7] = {0, 1, 2, 4, 5, 7, 9};
	bool all = kind == MK_ALL;
	int len = clampi(static_cast<int>(std::lround(anchor.k[V_SLEN])), 1, kStagesMax);
	if (kind == MK_SEED) {  // the re-roll of before: another seed, its stages written again
		out.seed = anchor.seed * 1103515245u + 12345u + seed;
		if (static_cast<int>(std::lround(anchor.k[V_BRAIN])) == B_STEPS)
			writeSequence(out.seq, out.seed, anchor.k[V_DENSITY]);
		return;
	}
	for (int i = 0; i < len; i++) {
		Stage& x = out.seq.st[i];
		if ((all || kind == MK_NOTES) && x.on && r.chance(amount))
			x.degree = static_cast<int8_t>(clampi(x.degree + (r.chance(0.5f) ? 1 : -1) * (1 + r.below(2)), -24, 36));
		if ((all || kind == MK_RHYTHM) && i > 0 && r.chance(amount * 0.5f))
			x.on = !x.on;
		if ((all || kind == MK_ACCENTS) && x.on && r.chance(amount))
			x.vel = static_cast<uint8_t>(clampi(x.vel + (r.chance(0.5f) ? 30 : -30), 30, 127));
		if (kind == MK_FILL && !x.on && r.chance(amount * 0.6f)) {
			x.on = true;
			x.degree = static_cast<int8_t>(kDeg[r.below(7)]);
			x.vel = static_cast<uint8_t>(60 + r.below(40));
		}
		if (kind == MK_FILL && x.on && r.chance(amount * 0.15f))
			x.ratchet = 2;
	}
	auto jitter = [&](int p, float span) {
		const ParamDef& d = kVoiceParams[p];
		const float x = r.bipolar(), v = out.k[p] + (d.max - d.min) * span * amount * x;
		out.k[p] = clampf(v, d.min, d.max);
		// The own setting that plays in its place moves as much (EXT's From: a place, not a sound).
		const int src = clampi(out.src, 0, OS_COUNT - 1);
		for (int j = src == OS_EXT ? 1 : 0; j < 4; j++)
			if (kOwnMap[src].param[j] == p && out.own[j] >= 0.f)
				out.own[j] = clampf(out.own[j] + span * amount * x, 0.f, 1.f);
	};
	if (static_cast<int>(std::lround(anchor.k[V_BRAIN])) != B_STEPS) {  // no stages: the controls that say the same
		if (kind == MK_ACCENTS)
			jitter(V_VELO, 0.15f);
		if (kind == MK_FILL) {
			jitter(V_DENSITY, 0.15f);
			out.k[V_DENSITY] = clampf(anchor.k[V_DENSITY] + std::fabs(out.k[V_DENSITY] - anchor.k[V_DENSITY]), kVoiceParams[V_DENSITY].min, kVoiceParams[V_DENSITY].max);
		}
	}
	if (all || kind == MK_RHYTHM) {
		for (int p : {V_URATE, V_RRATE, V_FRATE, V_SRATE})
			jitter(p, 0.15f);
		if (static_cast<int>(std::lround(anchor.k[V_BRAIN])) != B_STEPS)
			out.seed = anchor.seed + seed;  // the other brains: another seed each press
	}
	if (all || kind == MK_NOTES)
		for (int p : {V_UMUTATE, V_RSPREAD, V_SSPREAD})
			jitter(p, 0.15f);
	if (all || kind == MK_SOUND) {
		if (out.bank[AMOUNT] > 0.f)
			for (int j = 0; j < 8; ++j)
				out.bank[MAC+j] = clampf(out.bank[MAC+j] + r.bipolar() * amount * .25f,0.f,1.f);
		float s = all ? 0.5f : 1.f;
		for (int p : {V_TIMBRE, V_DECAY, V_RATIO, V_INDEX, V_BTONE, V_DSIZE})
			jitter(p, 0.25f * s);
	}
}

}  // namespace gen
}  // namespace rosee
