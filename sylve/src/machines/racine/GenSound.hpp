#pragma once
// RACINE (réitération 1, n° 12): GEN of a real sound. GEN with the Target
// SOUND (or ALL) no longer draws a factory patch (they stay in Browse): it
// draws a family of the style, starts from that family's FAM INIT (a sound
// that is known to sit well: Patches.hpp familySound) and draws each musical
// setting in the range of the style, around it. The level stays the family's
// (Bodies.hpp kFamilyGain evens the families out, S_LEVEL at the factory's
// 0.8 / 0.78), so a draw does not jump in volume. Then the MUTATE of before
// (soundMutate) and Delete + New = back, as with a factory sound.
// Pure: no allocation, the dice are the caller's seed.
#include "GenMoteurs.hpp"  // (lot 2412 moteurs)
#include "GenBasses.hpp"  // (lot 2412 basses)
#include "GenVintage.hpp"  // (2026-12-25, moteurs 4)
#include "GenPuces.hpp"  // (2026-12-25, moteurs 5)
#include "GenBoard.hpp"  // (1.3)
#include "../moteurs/GenOscillos.hpp"  // (lot 2412 moteurs 2)
#include "Generator.hpp"
#include "Natives.hpp"
#include "Patches.hpp"

#include <cstdint>
#include <cstring>

namespace racine {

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
    // ROLLING: psy, tight, the filter half open, short decays ((v2 moteurs) VIRUS in SQUARE's place)
    {{F_ROLLING, F_SAW, F_ACID, F_SH101, F_PROONE, F_PULSAR, F_FM, F_VIRUS}, 8,  // (lot 0312) PULSAR (was MS-20)
     0.30f, 0.62f, 0.15f, 0.55f, 0.35f, 0.75f, 0.15f, 0.40f,
     0.05f, 0.35f, 0.3f, 0.7f, 0.1f, 0.35f},
    // ACID: the 303 and its cousins, resonance up, the envelope wide
    {{F_ACID, F_MS20, F_SH101, F_SQUARE, F_SAW, F_ODYSSEY, F_CZ, F_WASP}, 8,  // (v2 moteurs) WASP (was DPO)
     0.18f, 0.48f, 0.55f, 0.85f, 0.5f, 0.9f, 0.2f, 0.55f, 0.1f,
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
    // TECHNO: dry, metallic, the rumble ((v2 moteurs) KICKBASS in WAVETBL's place)
    {{F_FM, F_WEST, F_XMOD, F_SAW, F_ROLLING, F_KICKBASS, F_BASIMILUS, F_DPO}, 8, 0.25f, 0.6f, 0.1f, 0.5f, 0.25f, 0.7f, 0.15f, 0.5f,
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
    // RUMBLE: dark, low, driven ((v2 moteurs) KICKBASS in TRI's place)
    {{F_ROLLING, F_FM, F_SINE, F_XMOD, F_WEST, F_SAW, F_BASIMILUS, F_KICKBASS}, 8, 0.15f, 0.4f, 0.1f, 0.4f, 0.2f, 0.55f, 0.2f, 0.5f, 0.2f,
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
    // (second lot) PSYFULL: as ROLLING, a little brighter ((v2 moteurs) VIRUS in SAW's place: the full-on bass)
    // (corr rythme, C4, T16) the rolling KBBB bass, round and even: ROLLING drawn
    // most, the filter mid, little resonance, short even notes, no glide (GOA
    // and HI-TECH drew it alike: FULL-ON ~ GOA x0.74, ~ HI-TECH x0.82). Before:
    // {ROLLING, VIRUS, SH101, ACID, PROONE, MS20, SQUARE, FM}, cut 0.35-0.68,
    // res 0.15-0.5, env 0.4-0.8, dec 0.15-0.38, acc 0.3-0.7, glide 0.1
    {{F_ROLLING, F_ROLLING, F_VIRUS, F_PROONE, F_SAW, F_SH101, F_PULSAR, F_SQUARE}, 8, 0.32f, 0.52f, 0.08f, 0.3f, 0.3f, 0.55f, 0.12f, 0.26f, 0.05f,
     0.3f, 0.3f, 0.55f, 0.f, 0.3f},
    // DARKPSY: dark, driven, metallic
    {{F_FM, F_ROLLING, F_XMOD, F_WEST, F_MS20, F_WASP, F_BASIMILUS, F_POLIVOKS}, 8,  // (v2 moteurs) WASP (was SAW); (lot 0312 rares) POLIVOKS (was DPO)
     0.2f, 0.5f, 0.2f, 0.6f, 0.3f, 0.7f, 0.12f, 0.35f, 0.2f,
     0.6f, 0.3f, 0.7f, 0.1f, 0.4f},
    // MINIMAL: round, short, plain
    {{F_SINE, F_TRI, F_FM, F_MOOG, F_SQUARE, F_PLUCKED, F_BASIC, F_SEM}, 8, 0.25f, 0.55f, 0.05f, 0.4f, 0.2f, 0.6f, 0.15f, 0.4f, 0.0f,
     0.25f, 0.2f, 0.6f, 0.15f, 0.2f},
    // DUBSTEP: wide, heavy, moving ((SONS3) NEURO in SAW's place)
    {{F_REESE, F_SUPERSAW, F_FM, F_WAVETABLE, F_SYNC, F_SUB808, F_XMOD, F_NEURO}, 8, 0.3f, 0.75f, 0.2f, 0.6f, 0.1f, 0.5f, 0.4f, 0.85f, 0.2f,
     0.65f, 0.2f, 0.5f, 0.35f, 0.45f},
    // REGGAE: deep and round, no highs
    {{F_DUB, F_SINE, F_TRI, F_MOOG, F_SUB808, F_BASSGTR, F_SEM, F_PLUCKED}, 8,  // (SONS4) BASS GTR (was BASIC)
     0.2f, 0.45f, 0.05f, 0.3f, 0.05f, 0.35f, 0.35f, 0.7f, 0.0f,
     0.2f, 0.2f, 0.5f, 0.2f, 0.2f},
    // SYNTH: the eighties, saw and square, snappy ((lot 0312 rares) KOBOL in SUPERSAW's place)
    {{F_SAW, F_SQUARE, F_MOOG, F_PROONE, F_SH101, F_SEM, F_MONOPOLY, F_KOBOL}, 8, 0.35f, 0.65f, 0.1f, 0.45f, 0.35f, 0.75f, 0.2f, 0.45f, 0.0f,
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
    {{F_SUB808, F_FM, F_ROLLING, F_SINE, F_XMOD, F_BASIMILUS, F_DPO, F_KICKBASS}, 8,  // (v2 moteurs) KICKBASS (was REESE)
     0.2f, 0.5f, 0.1f, 0.45f, 0.1f, 0.5f, 0.3f, 0.7f,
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
    RACINE_GENSTYLES5_RECIPES
    // (v2 styles rythme) the sixth page (GenStyles6.hpp): TEKNO HARDTEK HARDCORE HARDTECH TRIBACID KICKBASS FOREST AMBIENT
    RACINE_GENSTYLES6_RECIPES
    // (lot 0812D mental) the seventh page (GenStyles7.hpp): MENTAL ACIDCORE
    RACINE_GENSTYLES7_RECIPES
    // (corr rythme, C16) the eighth page (GenStyles8.hpp): BOOMBAP SWING TRANCE
    RACINE_GENSTYLES8_RECIPES
    // (lot 2012 sbasses) the ninth page (GenStyles9.hpp): CLASSIC LATIN
    RACINE_GENSTYLES9_RECIPES
};

/// (v2 styles rythme) The TYPE of DRIVE GEN SOUND gives sound `snd` (0 A, 1 B)
/// of `style` (core/Drive.hpp; Son::drvType): the tribe, tekno, hard, psy and
/// indus styles draw the hard types, the others SOFT (the curve of before; a
/// GEN of the sound no longer keeps the type the sound before had).
inline int genStyleDrive(int style, int snd, float die) {
	using namespace core::drive;
	bool a = snd == 0;
	switch (style) {
		case GS_TEKNO: return a ? DT_STACK : (die < 0.5f ? DT_STACK : DT_FUZZ);  // A never FUZZ: it hit the 10 V guard
		case GS_HARDTEK: return a ? (die < 0.5f ? DT_STACK : DT_HARD) : DT_FUZZ;
		case GS_HARDCORE: return die < 0.4f ? DT_HARD : die < 0.75f ? DT_DIGITAL : DT_STACK;
		case GS_HARDTECH: return die < 0.6f ? DT_HARD : DT_TUBE;
		case GS_TRIBACID: return die < 0.6f ? DT_FUZZ : DT_STACK;
		// (lot 0812D mental) the 303 that screams in its filter: a hard type, set
		// BEFORE the filter by genSound (S_DRVPOS 0: inside the voice, lot 0812 A7)
		case GS_MENTAL: return a ? (die < 0.5f ? DT_HARD : DT_FUZZ) : DT_STACK;
		case GS_ACIDCORE: return a ? (die < 0.6f ? DT_FUZZ : DT_STACK) : DT_HARD;
		case GS_KICKBASS: return die < 0.6f ? DT_HARD : DT_TUBE;
		case GS_HARDSTYLE: return DT_HARD;
		case GS_DARKPSY: return die < 0.5f ? DT_RECT : DT_TUBE;
		case GS_HITECH: return die < 0.5f ? DT_DIGITAL : DT_HARD;
		case GS_EBM: return a ? DT_TUBE : DT_FOLD;
		case GS_RUMBLE: return DT_TUBE;
		case GS_FOREST:
		case GS_GOA:
		case GS_PSYFULL:
		case GS_ROLLING: return a ? DT_TUBE : DT_SOFT;
		default: return DT_SOFT;
	}
}

/// (SONS4) The natives a style asks of a family GEN SOUND drew (after
/// drawNatives): AMAPIANO and AFROHOUSE play PLUCKED as the log drum (Plonk's
/// BEAM or MARIMBA, dark, the pitch falling into the note, the "Log Drum" of
/// Plonk's presets); BOUNCE as a short knock. Offsets as Natives.hpp keeps them.
template <class Dice>
inline void genfig4Natives(int style, int family, float* off, Dice&& next) {
	// (lot 0312 rares) XPANDER: its filter's response among those a bass takes
	// (LP 4 most often, LP 2, LP 3, BP 2, the high-pass, notch and phase each
	// with their pole of low-pass), in every style.
	if (family == F_XPANDER) {
		static const int kModes[8] = {3, 3, 3, 1, 2, 7, 11, 13};
		off[0] = natOffset(F_XPANDER, 0, static_cast<float>(kModes[static_cast<int>(next() * 7.999f)]));
		if (next() < 0.15f)
			off[0] = natOffset(F_XPANDER, 0, 14.f);  // PHS+LP1, now and then
		return;
	}
	if (family != F_PLUCKED || (style != GS_AMAPIANO && style != GS_AFROHOUSE && style != GS_BOUNCE))
		return;
	bool log = style != GS_BOUNCE;
	off[0] = natOffset(F_PLUCKED, 0, next() < (log ? 0.7f : 0.4f) ? 1.f : 2.f);  // BEAM / MARIMBA
	off[1] = natOffset(F_PLUCKED, 1, log ? 18.f + 14.f * next() : 40.f + 30.f * next());  // R Tone: dark
	off[2] = natOffset(F_PLUCKED, 2, -14.f + 8.f * next());                              // Inharm, the wood's
	off[5] = natOffset(F_PLUCKED, 5, log ? 6.f + 14.f * next() : 0.f);                    // P.Env: the boing
}

/// (lot 0412 rares2) How far the amounts of the matrix GEN draws for XPANDER go
/// (racine::xpm::gen): the chill styles move most, the club ones least.
inline float genMatrixDepth(int style) {
	switch (style) {
		case GS_AMBIENT:
		case GS_PSYCHILL:
		case GS_DOWNTEMPO: return 0.6f;
		case GS_FOREST:
		case GS_GOA:
		case GS_DARKPSY:
		case GS_PSYFULL: return 0.5f;
		default: return 0.4f;
	}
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
constexpr float kGenLevelTarget = -19.5f;  // (2026-11-17, crash test) the median of the factory patches levelled (-20 before)
constexpr float kGenLevelMin = 0.2f;
constexpr float kGenPeakMax = 6.f;  // volts ((2026-11-17) 7 before: the output takes +6 dB, the guard holds 10 V)
/// Sound `snd` of `knob` (drawn at Level 0.8) set to land near kGenLevelTarget:
/// its Level first; what a Level of 1 cannot lift, Body Lvl and Sub Lvl
/// (each up to 1).
/// Returns the gain in dB it aimed at.
/// (v6) What the fit still misses per family, LU (GEN ALL of the 48 styles at
/// their tempo, 8 seeds, the kick on the side chain: tools/final_rythme_racine.cpp
/// families): VIRUS, WASP, KICKBASS came out 3 to 5 LU under the median of the
/// others and their crests far under the guard (their peak fit is pessimistic:
/// the trim lifts their peak room too); SINE, SQUARE 1 to 1.5 under; ACID 1.7
/// over and at the guard. PRO-ONE and BASS GTR, low too, are held by their
/// real crests (the guard): left as they are.
inline float genLevelTrim(int f) {
	switch (f) {
		case F_VIRUS: return 4.f;
		case F_WASP: return 4.5f;
		case F_KICKBASS: return 3.f;
		case F_SINE: return 1.5f;
		case F_SQUARE: return 1.f;
		case F_ACID: case F_BOARD: return -1.5f;
		default: return 0.f;
	}
}
/// (lot 0812I kickbasse) WHERE A GEN OF THE SOUND LANDS, LUFS at a Volume of 80 %
/// (PushRacine's GenMatch, as SPORE's kGenLandLufs): at most there, and there
/// when nothing was heard before. The analysis of 09/12 (a_son 3.2, 3.3) had
/// RACINE's GENs at -13.5 LUFS median over FORET's -14.9 (a GEN from an empty
/// FORET lands at -15), 5.6 LU between draws (SPORE 0.8), and the bass 9 to
/// 14 dB over the kick under 120 Hz in AMBIENT, DUB, HI-TECH, TECHNO.
constexpr float kGenLandLufs = -16.5f;
/// (lot 0812I kickbasse) And its low end: the mean power under 120 Hz at most,
/// dB of volts squared at a Volume of 80 % (PushRacine's GenMatch::lowLand).
/// FORET's GEN from empty: -11 to +7 dB, median +1 (a kick with a long body
/// +3 to +7, a short 909 or a sparse one -4 to -11); RACINE's GEN at
/// -16.5 LUFS: -5 to +3, a SUB-heavy draw up to +3. At -1 a sub-heavy draw
/// comes down 1 to 3 dB, a lighter one is left as it lands (-1 took the
/// rolling basses to -19 LUFS, 4 LU under the kick).
constexpr float kGenLowLand = 0.f;
inline float genLandLufs(const char* style) {
	struct Off {
		const char* name;
		float db;
	};
	static const Off kOff[] = {{"", 0.f}};
	for (const Off& o : kOff)
		if (style && o.name[0] && !std::strcmp(style, o.name))
			return kGenLandLufs + o.db;
	return kGenLandLufs;
}
inline bool genLevelTrimRoom(int f) { return f == F_VIRUS || f == F_WASP || f == F_KICKBASS; }
inline float genLevelSet(float* knob, int snd, const float* nat = nullptr) {
	int fam = clampi(static_cast<int>(std::lround(knob[snd * kSoundParams + S_FAMILY])), 0, F_COUNT - 1);
	float want = kGenLevelTarget - (genLevelPredict(knob, snd, kGenLevelFit, nat) - genLevelTrim(fam));
	// Its peak stays under kGenPeakMax (the estimate and 1 dB of margin).
	float room = 20.f * std::log10(kGenPeakMax) - genLevelPredict(knob, snd, kGenPeakFit, nat) - 1.f;
	if (genLevelTrimRoom(fam))
		room += genLevelTrim(fam);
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
/// chose, drawn on them in the style's ranges (the dice as without: the same
/// draw otherwise).
inline int drawSounds(int style, uint32_t seed, float* knob, int famA = -1, int famB = -1) {
	const SoundRecipe& r = kSoundRecipes[clampi(style, 0, GS_COUNT - 1)];
	SoundDice d(seed);
	int fa = drawFamily(r, d);
	// (lot 0812C) GEN ACID draws the 303 three times in four (its first family
	// was drawn 2 times in 10: s_mental, a 303 in 1 render of 96); the fourth
	// keeps the style's cousins (WASP, MS-20...). A die of its own: the dice as before.
	if ((style == GS_ACID || style == GS_TRIBACID) && acidDie(seed))
		fa = F_ACID;
	// (lot 0812D mental) MENTAL and ACIDCORE: the 303 always (the acid is the star).
	if (isMental(style))
		fa = F_ACID;
	if (famA >= 0 && famA < F_COUNT)
		fa = famA;
	drawOneSound(r, fa, d, knob, 0.8f);
	int fb = d.next() < r.stackChance ? drawFamily(r, d) : fa;
	if (famB >= 0 && famB < F_COUNT)
		fb = famB;
	drawOneSound(r, fb, d, knob + kSoundParams, 0.78f);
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

}  // namespace racine
