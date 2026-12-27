#pragma once
// SPORE (réitération 1, n° 12): GEN of a real sound. GEN with the Target
// SOUND (or ALL) no longer draws a factory patch (they stay in Browse): it
// draws a family of the style, starts from that family's FAM INIT (a sound
// that is known to sit well: Patches.hpp familySound) and draws each musical
// setting in the range of the style, around it. The level stays the family's
// (Bodies.hpp kFamilyGain evens the families out, S_LEVEL at the factory's
// 0.8 / 0.78), so a draw does not jump in volume. Then the MUTATE of before
// (soundMutate) and Delete + New = back, as with a factory sound.
// Pure: no allocation, the dice are the caller's seed.
#include "../racine/GenMoteurs.hpp"  // (lot 2412 moteurs)
#include "../racine/GenBasses.hpp"  // (lot 2412 basses)
#include "../moteurs/GenCircuits.hpp"  // (lot 2512, circuits)
#include "../racine/GenVintage.hpp"  // (2026-12-25, moteurs 4)
#include "../racine/GenPuces.hpp"  // (2026-12-25, moteurs 5)
#include "../racine/GenBoard.hpp"  // (1.3)
#include "../moteurs/GenOscillos.hpp"  // (lot 2412 moteurs 2)
#include "Generator.hpp"
#include "Natives.hpp"
#include "Patches.hpp"

#include <cstdint>

namespace spore {

/// The dice of a draw (xorshift on the seed; 0..1).
struct SoundDice {
	uint32_t s;
	explicit SoundDice(uint32_t seed) : s(seed ? seed : 0x9E3779B9u) {}
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s >> 8) / 16777216.f;
	}
	float range(float lo, float hi) { return lo + (hi - lo) * next(); }
	int pick(int n) { return n > 0 ? static_cast<int>(next() * static_cast<float>(n)) % n : 0; }
};

/// What a style draws: its families (the first ones twice as often), and the
/// ranges of the settings it moves (absolute 0..1 on the knob; a family's
/// FAM INIT value is pulled into them).
struct SoundRecipe {
	int families[8];
	int familyCount;
	float cutLo, cutHi, resLo, resHi, envLo, envHi, decLo, decHi;
	float drvLo, drvHi, accLo, accHi, glideHi;
	float stackChance;  // the chance of a second family on B (else B = A's family, other tones)
};

constexpr SoundRecipe kSoundRecipes[GS_COUNT] = {
    // ROLLING: psy, tight, the filter half open, short decays
    {{F_ROLLING, F_SAW, F_ACID, F_SH101, F_PROONE, F_MS20, F_FM, F_SQUARE}, 8, 0.30f, 0.62f, 0.15f, 0.55f, 0.35f, 0.75f, 0.15f, 0.40f,
     0.05f, 0.35f, 0.3f, 0.7f, 0.1f, 0.35f},
    // ACID: the 303 and its cousins, resonance up, the envelope wide
    {{F_ACID, F_MS20, F_SH101, F_SQUARE, F_SAW, F_ODYSSEY, F_CZ, F_DPO}, 8, 0.18f, 0.48f, 0.55f, 0.85f, 0.5f, 0.9f, 0.2f, 0.55f, 0.1f,
     0.45f, 0.5f, 0.9f, 0.35f, 0.2f},
    // OFFBEAT: round, a little pluck
    {{F_MOOG, F_SEM, F_SAW, F_MONOPOLY, F_SH101, F_BASIC, F_PLUCKED, F_SQUARE}, 8, 0.35f, 0.65f, 0.1f, 0.45f, 0.3f, 0.65f, 0.25f, 0.5f,
     0.0f, 0.25f, 0.3f, 0.6f, 0.15f, 0.3f},
    // DUB: deep, sub, long
    {{F_DUB, F_SINE, F_SUB808, F_TRI, F_MOOG, F_ARP2600, F_BASIC, F_SUBHARM}, 8, 0.25f, 0.55f, 0.05f, 0.35f, 0.05f, 0.4f, 0.45f, 0.85f, 0.0f,
     0.25f, 0.2f, 0.5f, 0.3f, 0.25f},
    // FUNK: the Moog, the slap
    {{F_MOOG, F_BASSGTR, F_PLUCKED, F_ODYSSEY, F_PROONE, F_SEM, F_MONOPOLY, F_FM}, 8,  // (SONS4) BASS GTR (was FM, CZ)
     0.32f, 0.62f, 0.15f, 0.55f, 0.4f, 0.8f, 0.2f, 0.45f, 0.0f,
     0.3f, 0.4f, 0.8f, 0.25f, 0.3f},
    // TECHNO: dry, metallic, the rumble
    {{F_FM, F_WEST, F_XMOD, F_SAW, F_ROLLING, F_WAVETABLE, F_BASIMILUS, F_DPO}, 8, 0.25f, 0.6f, 0.1f, 0.5f, 0.25f, 0.7f, 0.15f, 0.5f,
     0.1f, 0.5f, 0.3f, 0.7f, 0.1f, 0.4f},
    // REESE: wide, detuned, moving
    {{F_REESE, F_SUPERSAW, F_SAW, F_ARP2600, F_MONOPOLY, F_WAVETABLE, F_SYNC, F_REESE}, 8, 0.35f, 0.7f, 0.1f, 0.45f, 0.1f, 0.45f, 0.4f, 0.8f,
     0.15f, 0.55f, 0.2f, 0.5f, 0.2f, 0.45f},
    // TRAP: the 808 held, the boom
    {{F_SUB808, F_BASIMILUS, F_SINE, F_DUB, F_TRI, F_SUBHARM, F_SINE, F_BASIC}, 8, 0.6f, 0.95f, 0.05f, 0.3f, 0.0f, 0.3f, 0.5f, 0.9f, 0.1f,
     0.45f, 0.2f, 0.6f, 0.45f, 0.15f},
    // (2026-11-16) FREE: any family, wide ranges
    {{F_SAW, F_MOOG, F_FM, F_REESE, F_ACID, F_SUB808, F_WAVETABLE, F_PLUCKED}, 8, 0.2f, 0.8f, 0.05f, 0.7f, 0.1f, 0.85f, 0.15f, 0.8f, 0.0f,
     0.5f, 0.2f, 0.8f, 0.35f, 0.35f},
    // GALLOP: as ROLLING
    {{F_ROLLING, F_SAW, F_ACID, F_SH101, F_PROONE, F_MS20, F_FM, F_SQUARE}, 8, 0.30f, 0.62f, 0.15f, 0.55f, 0.35f, 0.75f, 0.15f, 0.40f,
     0.05f, 0.35f, 0.3f, 0.7f, 0.1f, 0.35f},
    // RUMBLE: dark, low, driven
    {{F_ROLLING, F_FM, F_SINE, F_XMOD, F_WEST, F_SAW, F_BASIMILUS, F_TRI}, 8, 0.15f, 0.4f, 0.1f, 0.4f, 0.2f, 0.55f, 0.2f, 0.5f, 0.2f,
     0.6f, 0.3f, 0.7f, 0.1f, 0.3f},
    // ELECTRO: bright, square, snappy
    {{F_SQUARE, F_SH101, F_FM, F_PROONE, F_MS20, F_CZ, F_SAW, F_ODYSSEY}, 8, 0.35f, 0.7f, 0.15f, 0.55f, 0.4f, 0.8f, 0.15f, 0.4f, 0.05f,
     0.4f, 0.4f, 0.8f, 0.2f, 0.3f},
    // WALKING: round, plucked, plain
    {{F_PLUCKED, F_BASSGTR, F_BASIC, F_TRI, F_SEM, F_SINE, F_MONOPOLY, F_MOOG}, 8,  // (SONS4) BASS GTR (was MOOG, FM)
     0.3f, 0.6f, 0.05f, 0.3f, 0.2f, 0.55f, 0.3f, 0.6f, 0.0f,
     0.2f, 0.2f, 0.5f, 0.15f, 0.2f},
    // DISCO: the Moog, the pluck
    {{F_MOOG, F_SEM, F_PLUCKED, F_MONOPOLY, F_SAW, F_SH101, F_FM, F_BASSGTR}, 8,  // (SONS4) BASS GTR (was SQUARE)
     0.35f, 0.65f, 0.1f, 0.45f, 0.35f, 0.7f, 0.2f, 0.45f, 0.0f,
     0.25f, 0.3f, 0.7f, 0.15f, 0.3f},
    // DNB: the reese and the sub ((SONS3) NEURO in DUB's place)
    {{F_REESE, F_SUB808, F_SINE, F_SUPERSAW, F_FM, F_WAVETABLE, F_SYNC, F_NEURO}, 8, 0.3f, 0.7f, 0.1f, 0.45f, 0.1f, 0.5f, 0.4f, 0.8f, 0.1f,
     0.55f, 0.2f, 0.5f, 0.35f, 0.4f},
    // GARAGE: organ-like, round, short
    {{F_SINE, F_FM, F_TRI, F_MOOG, F_SQUARE, F_PLUCKED, F_BASIC, F_SEM}, 8, 0.35f, 0.7f, 0.05f, 0.35f, 0.2f, 0.6f, 0.2f, 0.45f, 0.0f,
     0.3f, 0.3f, 0.6f, 0.2f, 0.25f},
    // (second lot) PSYFULL: as ROLLING, a little brighter
    {{F_ROLLING, F_SAW, F_SH101, F_ACID, F_PROONE, F_MS20, F_SQUARE, F_FM}, 8, 0.35f, 0.68f, 0.15f, 0.5f, 0.4f, 0.8f, 0.15f, 0.38f, 0.05f,
     0.35f, 0.3f, 0.7f, 0.1f, 0.3f},
    // DARKPSY: dark, driven, metallic
    {{F_FM, F_ROLLING, F_XMOD, F_WEST, F_MS20, F_SAW, F_BASIMILUS, F_DPO}, 8, 0.2f, 0.5f, 0.2f, 0.6f, 0.3f, 0.7f, 0.12f, 0.35f, 0.2f,
     0.6f, 0.3f, 0.7f, 0.1f, 0.4f},
    // MINIMAL: round, short, plain
    // (corr rythme, C4) plainer and shorter, the filter low and still, no glide:
    // apart from DUBSTEP (wide, long, moving). Before: {SINE, TRI, FM, MOOG,
    // SQUARE, PLUCKED, BASIC, SEM}, cut 0.25-0.55, env 0.2-0.6, dec 0.15-0.4, glide 0.15
    {{F_SINE, F_TRI, F_PLUCKED, F_BASIC, F_MOOG, F_SEM, F_SQUARE, F_TRI}, 8, 0.2f, 0.42f, 0.05f, 0.3f, 0.1f, 0.35f, 0.08f, 0.22f, 0.0f,
     0.15f, 0.2f, 0.5f, 0.f, 0.15f},
    // DUBSTEP: wide, heavy, moving ((SONS3) NEURO in SAW's place)
    {{F_REESE, F_SUPERSAW, F_FM, F_WAVETABLE, F_SYNC, F_SUB808, F_XMOD, F_NEURO}, 8, 0.3f, 0.75f, 0.2f, 0.6f, 0.1f, 0.5f, 0.4f, 0.85f, 0.2f,
     0.65f, 0.2f, 0.5f, 0.35f, 0.45f},
    // REGGAE: deep and round, no highs
    {{F_DUB, F_SINE, F_TRI, F_MOOG, F_SUB808, F_BASSGTR, F_SEM, F_PLUCKED}, 8,  // (SONS4) BASS GTR (was BASIC)
     0.2f, 0.45f, 0.05f, 0.3f, 0.05f, 0.35f, 0.35f, 0.7f, 0.0f,
     0.2f, 0.2f, 0.5f, 0.2f, 0.2f},
    // SYNTH: the eighties, saw and square, snappy
    {{F_SAW, F_SQUARE, F_MOOG, F_PROONE, F_SH101, F_SEM, F_MONOPOLY, F_SUPERSAW}, 8, 0.35f, 0.65f, 0.1f, 0.45f, 0.35f, 0.75f, 0.2f, 0.45f, 0.0f,
     0.3f, 0.3f, 0.6f, 0.1f, 0.3f},
    // HOUSE: organ and pluck, round
    {{F_FM, F_SINE, F_MOOG, F_PLUCKED, F_SQUARE, F_SEM, F_SH101, F_BASSGTR}, 8,  // (SONS4) BASS GTR (was TRI)
     0.35f, 0.65f, 0.1f, 0.45f, 0.3f, 0.65f, 0.2f, 0.45f, 0.0f,
     0.3f, 0.3f, 0.7f, 0.15f, 0.3f},
    // BREAKS: gritty, mid, moving
    {{F_REESE, F_SAW, F_MS20, F_FM, F_ARP2600, F_SYNC, F_ODYSSEY, F_SUB808}, 8, 0.3f, 0.7f, 0.15f, 0.55f, 0.25f, 0.7f, 0.25f, 0.6f, 0.1f,
     0.5f, 0.3f, 0.7f, 0.25f, 0.35f},
    // (SONS4) the fourth page. AMAPIANO: the log drum (PLUCKED as a BEAM or a
    // MARIMBA, genfig4Natives below), the sub, long glides
    {{F_PLUCKED, F_SINE, F_PLUCKED, F_SUB808, F_FM, F_BASSGTR, F_TRI, F_BASIMILUS}, 8, 0.4f, 0.75f, 0.05f, 0.3f, 0.1f, 0.4f, 0.35f, 0.65f,
     0.0f, 0.3f, 0.3f, 0.7f, 0.6f, 0.25f},
    // AFROHOUSE: round, plucked, tom-like
    {{F_PLUCKED, F_BASSGTR, F_SINE, F_MOOG, F_FM, F_BASIMILUS, F_SEM, F_TRI}, 8, 0.35f, 0.65f, 0.05f, 0.35f, 0.15f, 0.5f, 0.25f, 0.55f,
     0.0f, 0.3f, 0.3f, 0.7f, 0.15f, 0.3f},
    // GQOM: dark, heavy, distorted low
    {{F_SUB808, F_FM, F_ROLLING, F_SINE, F_XMOD, F_BASIMILUS, F_DPO, F_REESE}, 8, 0.2f, 0.5f, 0.1f, 0.45f, 0.1f, 0.5f, 0.3f, 0.7f,
     0.2f, 0.6f, 0.3f, 0.8f, 0.2f, 0.3f},
    // BOUNCE: the donk: a short FM or plucked knock
    {{F_FM, F_PLUCKED, F_SQUARE, F_BASIMILUS, F_CZ, F_SAW, F_SH101, F_DPO}, 8, 0.45f, 0.8f, 0.1f, 0.5f, 0.3f, 0.8f, 0.1f, 0.3f,
     0.1f, 0.4f, 0.4f, 0.8f, 0.05f, 0.2f},
    // UKFUNKY: round, percussive
    {{F_SINE, F_FM, F_BASSGTR, F_SQUARE, F_TRI, F_MOOG, F_PLUCKED, F_SEM}, 8, 0.35f, 0.7f, 0.05f, 0.4f, 0.2f, 0.6f, 0.2f, 0.45f,
     0.0f, 0.3f, 0.3f, 0.7f, 0.15f, 0.25f},
    // BAILE: the 808 and a punch
    {{F_SUB808, F_SINE, F_FM, F_BASIMILUS, F_SQUARE, F_TRI, F_SAW, F_DUB}, 8, 0.35f, 0.7f, 0.05f, 0.35f, 0.1f, 0.5f, 0.3f, 0.6f,
     0.1f, 0.5f, 0.4f, 0.8f, 0.2f, 0.25f},
    // JERSEY: the 808, bright and short
    {{F_SUB808, F_SQUARE, F_FM, F_SAW, F_SINE, F_SH101, F_BASIMILUS, F_CZ}, 8, 0.4f, 0.75f, 0.1f, 0.45f, 0.2f, 0.6f, 0.2f, 0.45f,
     0.1f, 0.5f, 0.4f, 0.8f, 0.25f, 0.3f},
    // KWAITO: deep house, round and held
    {{F_MOOG, F_SINE, F_BASSGTR, F_SEM, F_TRI, F_DUB, F_FM, F_BASIC}, 8, 0.3f, 0.6f, 0.05f, 0.35f, 0.1f, 0.45f, 0.4f, 0.75f,
     0.0f, 0.3f, 0.2f, 0.6f, 0.15f, 0.3f},
    // (reana3) the fifth page (GenStyles5.hpp): HARDSTYL DRILL PHONK HITECH GOA PSYCHILL DOWNTMPO EBM
    SPORE_GENSTYLES5_RECIPES
    // (v2-spore) the lead styles (GenStyles6.hpp)
    SPORE_GENSTYLES6_RECIPES
    // (lot 0812D mental) MENTAL ACIDCORE (GenStyles7.hpp)
    SPORE_GENSTYLES7_RECIPES
    // (lot 2012 sbasses) the melodic leads (GenStyles8.hpp)
    SPORE_GENSTYLES8_RECIPES
};

/// (SONS4) The natives a style asks of a family GEN SOUND drew (after
/// drawNatives): AMAPIANO and AFROHOUSE play PLUCKED as the log drum (Plonk's
/// BEAM or MARIMBA, dark, the pitch falling into the note, the "Log Drum" of
/// Plonk's presets); BOUNCE as a short knock. Offsets as Natives.hpp keeps them.
template <class Dice>
inline void genfig4Natives(int style, int family, float* off, Dice&& next) {
	if (family != F_PLUCKED || (style != GS_AMAPIANO && style != GS_AFROHOUSE && style != GS_BOUNCE))
		return;
	bool log = style != GS_BOUNCE;
	off[0] = natOffset(F_PLUCKED, 0, next() < (log ? 0.7f : 0.4f) ? 1.f : 2.f);  // BEAM / MARIMBA
	off[1] = natOffset(F_PLUCKED, 1, log ? 18.f + 14.f * next() : 40.f + 30.f * next());  // R Tone: dark
	off[2] = natOffset(F_PLUCKED, 2, -14.f + 8.f * next());                              // Inharm, the wood's
	off[5] = natOffset(F_PLUCKED, 5, log ? 6.f + 14.f * next() : 0.f);                    // P.Env: the boing
}

/// (v2-spore) What a lead style draws for the cry and the dirt of each sound,
/// and the machine's CRY RATE and SPACE (the ranges absolute, 0..1 on the knob).
struct CryRecipe {
	int cry[2];  // the two cries it chooses between (the first twice as often)
	float screamLo, screamHi, fbLo, fbHi, metalLo, metalHi, diveLo, diveHi, dirtLo, dirtHi;
	int dirtType[2];
	int rate;  // CRY RATE (kCryRateSteps), -1 = drawn
	float spaceLo, spaceHi;
};
constexpr CryRecipe kCryRecipes[GS_COUNT - GS_L_DARKPSY] = {
	{{CRY_FORMANT, CRY_LARSEN}, 0.3f, 0.7f, 0.f, 0.3f, 0.f, 0.3f, 0.f, 0.25f, 0.2f, 0.6f, {core::drive::DT_FUZZ, core::drive::DT_STACK}, 6, 0.15f, 0.35f},     // DARKPSY
	{{CRY_LARSEN, CRY_SIREN}, 0.2f, 0.5f, 0.f, 0.2f, 0.f, 0.15f, 0.f, 0.1f, 0.2f, 0.5f, {core::drive::DT_HARD, core::drive::DT_DIGITAL}, 5, 0.1f, 0.25f},     // HITECH
	{{CRY_FORMANT, CRY_SIREN}, 0.2f, 0.5f, 0.f, 0.15f, 0.f, 0.1f, 0.f, 0.1f, 0.1f, 0.35f, {core::drive::DT_TUBE, core::drive::DT_HARD}, 3, 0.15f, 0.35f},     // GOA
	{{CRY_LARSEN, CRY_FORMANT}, 0.3f, 0.7f, 0.1f, 0.4f, 0.f, 0.2f, 0.f, 0.15f, 0.3f, 0.7f, {core::drive::DT_STACK, core::drive::DT_RECT}, 3, 0.1f, 0.25f},    // TEKNO
	{{CRY_SIREN, CRY_LARSEN}, 0.4f, 0.8f, 0.1f, 0.4f, 0.f, 0.2f, 0.1f, 0.4f, 0.4f, 0.8f, {core::drive::DT_HARD, core::drive::DT_STACK}, 2, 0.1f, 0.3f},       // HARDCORE
	{{CRY_METAL, CRY_LARSEN}, 0.3f, 0.8f, 0.f, 0.3f, 0.3f, 0.7f, 0.f, 0.2f, 0.4f, 0.8f, {core::drive::DT_DIGITAL, core::drive::DT_FOLD}, 4, 0.2f, 0.45f},     // INDUS
	{{CRY_LARSEN, CRY_FORMANT}, 0.4f, 0.8f, 0.2f, 0.5f, 0.f, 0.1f, 0.f, 0.1f, 0.3f, 0.7f, {core::drive::DT_RECT, core::drive::DT_FUZZ}, 5, 0.1f, 0.25f},      // ACIDSCR
	{{CRY_FORMANT, CRY_METAL}, 0.1f, 0.4f, 0.f, 0.2f, 0.1f, 0.4f, 0.f, 0.1f, 0.f, 0.15f, {core::drive::DT_TUBE, core::drive::DT_SOFT}, 0, 0.5f, 0.85f},       // AMB CRY
	{{CRY_FORMANT, CRY_SIREN}, 0.2f, 0.5f, 0.f, 0.2f, 0.f, 0.1f, 0.f, 0.1f, 0.15f, 0.4f, {core::drive::DT_HARD, core::drive::DT_TUBE}, 5, 0.15f, 0.3f},       // FULL-ON
	{{CRY_FORMANT, CRY_METAL}, 0.3f, 0.6f, 0.1f, 0.3f, 0.1f, 0.4f, 0.f, 0.2f, 0.2f, 0.5f, {core::drive::DT_FOLD, core::drive::DT_FUZZ}, 6, 0.2f, 0.4f},       // FOREST
	{{CRY_LARSEN, CRY_METAL}, 0.3f, 0.6f, 0.1f, 0.35f, 0.1f, 0.3f, 0.f, 0.15f, 0.3f, 0.6f, {core::drive::DT_STACK, core::drive::DT_HARD}, 3, 0.1f, 0.3f},     // TRIBE
	{{CRY_LARSEN, CRY_SIREN}, 0.3f, 0.7f, 0.2f, 0.45f, 0.f, 0.2f, 0.f, 0.2f, 0.4f, 0.75f, {core::drive::DT_STACK, core::drive::DT_RECT}, 5, 0.1f, 0.25f},     // HARDTEK
	{{CRY_LARSEN, CRY_DIVE}, 0.3f, 0.7f, 0.1f, 0.4f, 0.1f, 0.3f, 0.1f, 0.3f, 0.4f, 0.8f, {core::drive::DT_HARD, core::drive::DT_DIGITAL}, 3, 0.1f, 0.3f},     // HARDTECH
	{{CRY_FORMANT, CRY_NONE}, 0.1f, 0.35f, 0.f, 0.15f, 0.f, 0.2f, 0.f, 0.1f, 0.f, 0.2f, {core::drive::DT_TUBE, core::drive::DT_SOFT}, 1, 0.35f, 0.6f},        // PSYCHILL
	{{CRY_FORMANT, CRY_METAL}, 0.1f, 0.3f, 0.f, 0.1f, 0.f, 0.25f, 0.f, 0.1f, 0.05f, 0.25f, {core::drive::DT_TUBE, core::drive::DT_SOFT}, 2, 0.3f, 0.5f},      // DOWNTMPO
	{{CRY_LARSEN, CRY_FORMANT}, 0.2f, 0.6f, 0.f, 0.3f, 0.f, 0.3f, 0.f, 0.2f, 0.1f, 0.5f, {core::drive::DT_HARD, core::drive::DT_FUZZ}, -1, 0.1f, 0.35f},      // RIFF
	// (lot 0812D mental) the acid squelch held: the larsen and the formant, the dirt hard, the room small
	{{CRY_LARSEN, CRY_FORMANT}, 0.3f, 0.7f, 0.15f, 0.45f, 0.f, 0.1f, 0.f, 0.1f, 0.3f, 0.65f, {core::drive::DT_HARD, core::drive::DT_FUZZ}, 5, 0.1f, 0.25f},     // MENTAL
	{{CRY_LARSEN, CRY_SIREN}, 0.4f, 0.8f, 0.2f, 0.5f, 0.f, 0.15f, 0.f, 0.15f, 0.4f, 0.8f, {core::drive::DT_HARD, core::drive::DT_STACK}, 5, 0.08f, 0.2f},      // ACIDCORE
	// (lot 2012 sbasses) the melodic leads: a clean lead, the cry there but SCREAM
	// at 0 .. 0.06, no feedback, metal or dive, little dirt (the player turns
	// SCREAM up to make it cry); a soft drive, the room by the genre
	{{CRY_FORMANT, CRY_LARSEN}, 0.f, 0.06f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.1f, {core::drive::DT_TUBE, core::drive::DT_SOFT}, 3, 0.25f, 0.45f},  // TRANCE
	{{CRY_FORMANT, CRY_LARSEN}, 0.f, 0.05f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.12f, {core::drive::DT_TUBE, core::drive::DT_SOFT}, 3, 0.1f, 0.3f},   // HOUSE LD
	{{CRY_FORMANT, CRY_LARSEN}, 0.f, 0.06f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.02f, 0.15f, {core::drive::DT_TUBE, core::drive::DT_SOFT}, 3, 0.1f, 0.25f}, // FUNK LD
	{{CRY_FORMANT, CRY_LARSEN}, 0.f, 0.04f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.06f, {core::drive::DT_TUBE, core::drive::DT_SOFT}, 1, 0.2f, 0.4f},   // JAZZ
	{{CRY_FORMANT, CRY_LARSEN}, 0.f, 0.04f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.05f, {core::drive::DT_TUBE, core::drive::DT_SOFT}, 1, 0.3f, 0.55f},  // CLASSIC
	{{CRY_FORMANT, CRY_LARSEN}, 0.f, 0.05f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.02f, 0.12f, {core::drive::DT_TUBE, core::drive::DT_SOFT}, 1, 0.12f, 0.28f}, // E-SWING
};
/// (v2-spore) The cry and the dirt of sound `snd` drawn for lead style `style`
/// (a bass style: the cry left as it is), and a lead's register: no SUB, the
/// crossover at its foot (the body whole).
/// (lot 0812B basse) A bass style (RACINE's) keeps the SUB and the crossover of
/// its family; its register (two octaves down, RACINE's) is Son::bassReg, set
/// by genSound (Octave -2 would move the body only: the SUB is on the note).
/// Before: the 40 bass styles played at 220-440 Hz with no SUB (0.0 to 1.6 %
/// of their energy under 80 Hz).
inline void drawCry(int style, int snd, SoundDice& d, float* knob) {
	float* s = knob + snd * kSoundParams;
	if (!isLeadStyle(style))
		return;
	s[S_SUBLVL] = 0.f;
	s[S_XOVER] = 0.f;
	const CryRecipe& c = kCryRecipes[clampi(style - GS_L_DARKPSY, 0, GS_COUNT - GS_L_DARKPSY - 1)];
	int k = d.pick(3);
	knob[soundId(snd, S_CRY)] = static_cast<float>(c.cry[k < 2 ? 0 : 1]);
	knob[soundId(snd, S_SCREAM)] = d.range(c.screamLo, c.screamHi);
	knob[soundId(snd, S_FEEDBACK)] = d.range(c.fbLo, c.fbHi);
	knob[soundId(snd, S_METAL)] = d.range(c.metalLo, c.metalHi);
	knob[soundId(snd, S_DIVE)] = d.next() < 0.5f ? 0.f : d.range(c.diveLo, c.diveHi);
	knob[soundId(snd, S_DIRT)] = d.range(c.dirtLo, c.dirtHi);
	knob[soundId(snd, S_DIRTTYPE)] = static_cast<float>(c.dirtType[d.pick(2)]);
}
/// (v2-spore) The machine's CRY RATE and SPACE for lead style `style`.
inline void drawCryMachine(int style, SoundDice& d, float* knob) {
	if (!isLeadStyle(style))
		return;
	const CryRecipe& c = kCryRecipes[clampi(style - GS_L_DARKPSY, 0, GS_COUNT - GS_L_DARKPSY - 1)];
	knob[M_CRYRATE] = static_cast<float>(c.rate >= 0 ? c.rate : 2 + d.pick(5));
	knob[M_SPACE] = d.range(c.spaceLo, c.spaceHi);
}

/// A family of style `style` (the first two of the list twice as often).
inline int drawFamily(const SoundRecipe& r, SoundDice& d) {
	int n = r.familyCount + 2;
	int k = d.pick(n);
	return r.families[k < 2 ? k : k - 2];
}

/// One setting pulled from its FAM INIT value `init` into [lo, hi], drawn there.
inline float drawIn(SoundDice& d, float init, float lo, float hi) {
	float target = d.range(lo, hi);
	return clampf(0.35f * init + 0.65f * target, 0.f, 1.f);
}

/// (lot 2412 accord) TONE 2 is the 303's Tuning on ACID and DEVIL (+-5 semitones, the middle = the note):
/// GEN leaves it on the note, MUTATE where the hand put it.
inline bool tone2Tunes(int f) { return f == F_ACID || f == F_DEVIL || f == F_BOARD; }
/// Sound `snd` (its 32 controls at `s`) drawn for `r`, on family `f`.
inline void drawOneSound(const SoundRecipe& r, int f, SoundDice& d, float* s, float level) {
	familySound(f, s);
	s[S_CUTOFF] = drawIn(d, s[S_CUTOFF], r.cutLo, r.cutHi);
	s[S_RESO] = drawIn(d, s[S_RESO], r.resLo, r.resHi);
	s[S_ENVAMT] = drawIn(d, s[S_ENVAMT], r.envLo, r.envHi);
	s[S_DECAY] = drawIn(d, s[S_DECAY], r.decLo, r.decHi);
	s[S_DRIVE] = drawIn(d, s[S_DRIVE], r.drvLo, r.drvHi);
	s[S_ACCENT] = drawIn(d, s[S_ACCENT], r.accLo, r.accHi);
	// The family's own two knobs anywhere around their init (their range is the family's).
	s[S_TONE1] = clampf(s[S_TONE1] + d.range(-0.35f, 0.35f), 0.f, 1.f);
	const float t2 = d.range(-0.35f, 0.35f);  // (lot 2412 accord) thrown for every family: the dice after it stay
	if (!tone2Tunes(f))
		s[S_TONE2] = clampf(s[S_TONE2] + t2, 0.f, 1.f);
	s[S_GLIDE] = d.next() < 0.5f ? 0.f : d.range(0.f, r.glideHi);
	s[S_LEVEL] = level;
}

// --- (r2) the level of a sound drawn ------------------------------------------------
// GEN SOUND drew sounds 13 LU apart (son.md § 3.1: a closed filter, a short
// decay, a high resonance...). After the draw (and its light MUTATE), the
// loudness of each sound at Level 0.8 is estimated from its family and its
// drawn controls (a linear fit per family of 120 renders a family, Pure Sub's
// line at 128 bpm: tools/r2_racine_genlevel.cpp, r2 report), and its Level
// set so that it lands near kGenLevelTarget, within [kGenLevelMin, 1].
/// (lot 0412 rares2) How far the amounts of the matrix GEN draws for XPANDER go
/// (racine::xpm::gen, a lead's): the chill styles move most, the hard ones least.
inline float genMatrixDepth(int style) {
	switch (style) {
		case GS_L_AMBCRY:
		case GS_L_PSYCHILL:
		case GS_L_DOWNTEMPO: return 0.6f;
		case GS_L_FOREST:
		case GS_L_GOA:
		case GS_L_DARKPSY:
		case GS_L_FULLON: return 0.5f;
		default: return 0.4f;
	}
}
constexpr int kGenLevelFeatures = 14 + kNatMax;  // (r2) the controls, then the NATIVE offsets
/// The controls the fit reads, in its order (then the six natives).
constexpr int kGenLevelIds[14] = {S_CUTOFF, S_RESO,    S_ENVAMT,  S_DECAY,    S_ACCENT,   S_DRIVE, S_TONE1,
                                                 S_TONE2,  S_ADECAY,  S_SUSTAIN, S_RELEASE,  S_FSUSTAIN, S_GLIDE, S_OCTAVE};
/// The features of sound `snd` of `knob` (the controls as they are).
inline void genLevelFeatures(const float* knob, float* x, int snd = 0, const float* nat = nullptr) {
	for (int i = 0; i < 14; i++)
		x[i] = knob[snd * kSoundParams + kGenLevelIds[i]];
	for (int k = 0; k < kNatMax; k++)
		x[14 + k] = nat ? nat[k] : 0.f;
}
/// Per family: the LUFS at Level 0.8 with every feature at 0, then the slope of
/// each feature (LU per unit of the knob).
/// (GenLevelFit.hpp, written by tools/r2_genlevel_fit.py)
#include "GenLevelFit.hpp"
/// The estimate of `fit` (kGenLevelFit: LUFS; kGenPeakFit: the peak in dB of
/// a volt) for sound `snd` at Level 0.8.
inline float genLevelPredict(const float* knob, int snd, const float (*fit)[kGenLevelFeatures + 1] = kGenLevelFit, const float* nat = nullptr) {
	int f = clampi(static_cast<int>(std::lround(knob[snd * kSoundParams + S_FAMILY])), 0, F_COUNT - 1);
	float x[kGenLevelFeatures];
	genLevelFeatures(knob, x, snd, nat);
	float y = fit[f][0];
	for (int i = 0; i < kGenLevelFeatures; i++)
		y += fit[f][i + 1] * x[i];
	return y;
}
/// The loudness GEN SOUND aims at (the median of the factory sounds is -19.6;
/// a little under it, so that the quiet families can be lifted to it).
constexpr float kGenLevelTarget = -14.3f;  // (v2-spore) lands near -15.5 LUFS, the factory of SPORE (RACINE: -19.5 at +6 dB)
// (before: -19.5f, RACINE)
constexpr float kGenLevelTargetRacine = -19.5f;  // (2026-11-17, crash test) the median of the factory patches levelled (-20 before)
constexpr float kGenLevelMin = 0.2f;
constexpr float kGenPeakMax = 6.f;  // volts ((2026-11-17) 7 before: the output takes +6 dB, the guard holds 10 V)
/// Sound `snd` of `knob` (drawn at Level 0.8) set to land near kGenLevelTarget:
/// its Level first; what a Level of 1 cannot lift, Body Lvl and Sub Lvl
/// (each up to 1).
/// Returns the gain in dB it aimed at.
/// (v10) Where each lead style's GEN lands against the others (dB added to the
/// target): the v8 battery measured their medians from -18.9 (DARKPSY) to -13.3
/// LUFS (PSYCHILL), the two softest genres the loudest, 8 GEN a style
/// (v8spore_styles.txt). Each brought to the median of all (-16.8), then the
/// whole lead side 3 dB down: in a set SPORE played 3 to 8 LU over CANOPEE,
/// SOURCE and ROSEE (-11.7 .. -17.5 LUFS against -17.4 .. -21.6). A patch of
/// before keeps its Level; the bass styles (RACINE's) as before.
constexpr float kLeadLevelDown = 3.f;
inline float genLevelOffsetDb(int style) {
	//                                   DARKPSY HITECH GOA  TEKNO HARDCORE INDUS ACIDSCR AMBCRY
	static const float kMedian[GS_COUNT - GS_L_DARKPSY] = {-18.9f, -17.8f, -17.7f, -17.2f, -15.7f, -18.1f, -16.3f, -15.0f,
	                                  // FULL-ON FOREST TRIBE HARDTEK HARDTECH PSYCHILL DOWNTMPO RIFF
	                                  -16.3f, -15.8f, -18.1f, -17.6f, -17.7f, -13.3f, -16.5f, -15.4f,
	                                  // (lot 0812D mental) MENTAL ACIDCORE: ACIDSCR's (the same 303, not measured apart)
	                                  -16.3f, -16.3f,
	                                  // (lot 2012 sbasses) the melodic leads: not measured, at the median (the level fit of their family does the rest)
	                                  -16.8f, -16.8f, -16.8f, -16.8f, -16.8f, -16.8f};
	if (style < GS_L_DARKPSY || style >= GS_COUNT)
		return 0.f;
	return -16.8f - kMedian[style - GS_L_DARKPSY] - kLeadLevelDown;
}
inline float genLevelSet(float* knob, int snd, const float* nat = nullptr, float offsetDb = 0.f) {
	float want = kGenLevelTarget + offsetDb - genLevelPredict(knob, snd, kGenLevelFit, nat);
	// Its peak stays under kGenPeakMax (the estimate and 1 dB of margin).
	float room = 20.f * std::log10(kGenPeakMax) - genLevelPredict(knob, snd, kGenPeakFit, nat) - 1.f;
	want = std::min(want, room);
	float g = std::pow(10.f, want / 20.f);
	float* s = knob + snd * kSoundParams;
	float level = 0.8f * g;
	s[S_LEVEL] = clampf(level, kGenLevelMin, 1.f);
	if (level > 1.f) {
		// What is left to lift (x level), on each band as far as it goes.
		s[S_BODYLVL] = clampf(s[S_BODYLVL] * level, 0.f, 1.f);
		s[S_SUBLVL] = clampf(s[S_SUBLVL] * level, 0.f, 1.f);
	}
	return want;
}

/// (lot 0812C) GEN ACID's die for the 303: true three times in four.
inline bool acidDie(uint32_t seed) {
	uint32_t h = seed ^ 0xAC1D303u;
	h ^= h >> 16;
	h *= 0x7FEB352Du;
	h ^= h >> 15;
	h *= 0x846CA68Bu;
	h ^= h >> 16;
	return (h & 3u) != 0u;
}
/// The two sounds of a draw into `knob` (A then B); the machine's controls
/// untouched. Returns A's family.
/// (v9 gen browse) `famA` / `famB` >= 0: the families of the sound Browse
/// chose (the dice as without: the same draw otherwise).
inline int drawSounds(int style, uint32_t seed, float* knob, int famA = -1, int famB = -1) {
	const SoundRecipe& r = kSoundRecipes[clampi(style, 0, GS_COUNT - 1)];
	SoundDice d(seed);
	int fa = drawFamily(r, d);
	// (lot 0812C) GEN ACID draws the 303 three times in four (its first family
	// was drawn 2 times in 10: s_mental, a 303 in 1 render of 96); the fourth
	// keeps the style's cousins (WASP, MS-20...). A die of its own: the dice as before.
	if ((style == GS_ACID || style == GS_L_ACIDSCREAM) && acidDie(seed))
		fa = F_ACID;
	if (isMental(style))  // (lot 0812D mental) the 303 imposed on A (Browse's choice still wins)
		fa = F_ACID;
	if (famA >= 0 && famA < F_COUNT)
		fa = famA;
	drawOneSound(r, fa, d, knob, 0.8f);
	int fb = d.next() < r.stackChance ? drawFamily(r, d) : fa;
	if (famB >= 0 && famB < F_COUNT)
		fb = famB;
	drawOneSound(r, fb, d, knob + kSoundParams, 0.78f);
	// (v2-spore) the cry and the dirt of each, the machine's rate and space
	drawCry(style, 0, d, knob);
	drawCry(style, 1, d, knob);
	drawCryMachine(style, d, knob);
	// B an octave apart now and then (as the factory's A / B often are).
	if (fb == fa && d.next() < 0.3f)
		knob[kSoundParams + S_OCTAVE] = clampf(knob[S_OCTAVE] + (d.next() < 0.5f ? 1.f : -1.f), 0.f, 3.f);
	// (reana3) HARDSTYL: the reverse bass swells into the next kick: the
	// attack over most of an eighth (the Model D contour, minimoog::contourTau:
	// knob 0.15 .. 0.17 = a time constant of 40 .. 80 ms, the peak reached in
	// about twice that), let go at once (release 0.05 .. 0.1: 3 .. 13 ms).
	if (style == GS_HARDSTYLE)
		for (int k = 0; k < 2; k++) {
			float* s = knob + k * kSoundParams;
			s[S_ATTACK] = d.range(0.15f, 0.17f);
			s[S_SUSTAIN] = std::max(s[S_SUSTAIN], 0.85f);
			s[S_RELEASE] = d.range(0.05f, 0.1f);
		}
	return fa;
}

}  // namespace spore
