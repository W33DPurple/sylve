#pragma once
// ÉPINE: GEN, MUTATE and DICE. Pure C++17, nothing allocated; the same style
// and the same seed give the same page (tests/test_epine.cpp).
//
// GEN in a style writes the 64 pads (the locked ones stay). (lot 0412) Each
// row of pads keeps a ROLE (impacts, lasers, squelch, bubbles, voices,
// rise/fall, percs, textures: the style orders them, the impacts on row 1);
// each pad draws one of the role's families (the families lot 0312's style
// named three times as likely, none twice side by side) and a recipe of its
// own (the family's ranges, the style's lean, a character: short and dry,
// long and far, bright, dark, the sweep reversed), the pitch leaning up from
// left to right. tests/test_epine_variety.cpp measures how different the pads
// sound. (lot 0812C) The style counts: its genre's roles only, and each pad
// draws by the style's weights (famWeight: its own families four times as
// likely, the ones out of its genre never). GEN may also write a
// sequence (MACHINE: TARGET = SEQ or ALL): sparse hits, a few lanes, the
// style's density.
// MUTATE: every knob of the unlocked pads (or of one pad) moves a little
// (MUTATE amount), a few dice change; the families stay.
// DICE: one pad drawn again, in one of the families of its row's role.
#include "Params.hpp"
#include "../../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE
#include "../MeterGrid.hpp"  // (lot2012 mesure2) a bar of the rack's meter
#include "Sounds.hpp"
#include "Life.hpp"  // (lot 16) lines, movers, effects

#include <cstdlib>
#include <initializer_list>

namespace epine {

enum GenStyle {
	GS_PSY, GS_FOREST, GS_DARK, GS_PSYCHILL, GS_DUB, GS_TEKNO, GS_FULLON, GS_GOA,
	GS_HITECH, GS_AMBIENT, GS_DOWNTMPO, GS_INDUS,
	GS_MENTAL, GS_ACIDCORE,  // (lot 0812F gensons) the acid of the free party, at the end: a style saved keeps its number
	// (lot 1212 styles) the rack's genres ÉPINE took by alias, its own now; FREE (no frame) last
	GS_TECHNO, GS_TRIBE, GS_HARDCORE, GS_PROG, GS_FREE,
	GS_FUNK, GS_DNB, GS_JAZZ,  // (corr2 rythme, R11, U33) the rack's genres, after FREE: a style saved keeps its number
	GS_HOUSE, GS_DISCO, GS_SWING, GS_CLASSIC, GS_LATIN, GS_AFRO,  // (lot2012 recolte2) at the end, four grids each
	GS_BREAKS, GS_TRANCE,  // (lot2012 epine2) at the end, four grids each
	GS_COUNT
};
constexpr const char* kGenNames[GS_COUNT] = {"PSY", "FOREST", "DARKPSY", "PSYCHILL", "DUB", "TEKNO", "FULL-ON", "GOA",
                                             "HI-TECH", "AMBIENT", "DOWNTMPO", "INDUS", "MENTAL", "ACIDCORE",
                                             "TECHNO",  "TRIBE",  "HARDCORE", "PROG", "FREE",
                                             "FUNK", "DNB", "JAZZ",  // (corr2 rythme, R11)
                                             "HOUSE", "DISCO", "SWING", "CLASSIC", "LATIN", "AFRO",  // (lot2012 recolte2)
                                             "BREAKS", "TRANCE"};  // (lot2012 epine2)

/// A style: the family of each row (row 8 at the top first) and how it leans
/// the knobs (offsets on the family's recipe).
struct StyleDef {
	uint8_t rows[kRows];  // top row first
	float pitch;          // semitones
	float length;         // on LENGTH (0..1)
	float drive, space, tone, crush, spread;
	float density;        // the sequence: hits a lane, a bar
};
inline const StyleDef& style(int s) {
	static const StyleDef d[GS_COUNT] = {
		// PSY: zaps, lasers, acid, babble, glitch, the risers, the impact
		{{F_ZAP, F_LASER, F_ACID, F_ALIEN, F_GLITCH, F_RISE, F_FALL, F_IMPACT}, 0.f, 0.f, 0.15f, 0.05f, 0.1f, 0.f, 0.1f, 2.5f},
		// FOREST: wet, organic, dark: bubbles, drops, babble, slow acid
		{{F_BUBBLE, F_DROP, F_ALIEN, F_ACID, F_GLITCH, F_ZAP, F_FALL, F_IMPACT}, -3.f, 0.08f, 0.1f, 0.2f, -0.12f, 0.f, 0.2f, 2.f},
		// DARKPSY: babble and glitch, hard acid, sirens, tape stops
		{{F_ALIEN, F_GLITCH, F_ACID, F_ZAP, F_SIREN, F_TAPE, F_FALL, F_IMPACT}, -5.f, -0.03f, 0.35f, 0.1f, -0.15f, 0.15f, 0.15f, 3.f},
		// PSYCHILL: drops, bubbles, voices, long lasers, space
		{{F_DROP, F_BUBBLE, F_VOX, F_LASER, F_RISE, F_FALL, F_TAPE, F_IMPACT}, 0.f, 0.12f, 0.f, 0.35f, 0.f, 0.f, 0.35f, 1.5f},
		// DUB: sirens, voices, drops, echoes
		{{F_SIREN, F_VOX, F_DROP, F_LASER, F_TAPE, F_RISE, F_FALL, F_IMPACT}, -2.f, 0.1f, 0.1f, 0.4f, -0.05f, 0.f, 0.25f, 1.5f},
		// TEKNO: zaps, acid, glitch, sirens
		{{F_ZAP, F_ACID, F_GLITCH, F_SIREN, F_LASER, F_RISE, F_TAPE, F_IMPACT}, 0.f, -0.05f, 0.3f, 0.05f, 0.05f, 0.1f, 0.1f, 3.f},
		// FULL-ON: lasers, zaps, acid, risers, voices
		// (corr2 rythme, R13: a FULL-ON of risers and voices came nearer PSY, x0.96 -> x0.86: put back)
		{{F_LASER, F_ZAP, F_ACID, F_RISE, F_VOX, F_GLITCH, F_FALL, F_IMPACT}, 3.f, 0.f, 0.15f, 0.1f, 0.15f, 0.f, 0.2f, 3.f},
		// GOA: lasers, acid, zaps, sirens, babble, bubbles
		{{F_LASER, F_ACID, F_ZAP, F_SIREN, F_ALIEN, F_BUBBLE, F_RISE, F_IMPACT}, 2.f, 0.03f, 0.1f, 0.15f, 0.1f, 0.f, 0.25f, 2.5f},
		// HI-TECH: very short, very high, crushed
		{{F_GLITCH, F_ZAP, F_ACID, F_LASER, F_ALIEN, F_BUBBLE, F_TAPE, F_IMPACT}, 6.f, -0.12f, 0.2f, 0.f, 0.2f, 0.25f, 0.1f, 4.f},
		// AMBIENT: long, soft, far
		{{F_DROP, F_BUBBLE, F_VOX, F_RISE, F_FALL, F_ALIEN, F_LASER, F_IMPACT}, -2.f, 0.2f, 0.f, 0.5f, -0.1f, 0.f, 0.4f, 1.f},
		// DOWNTMPO: voices, drops, tape stops
		{{F_VOX, F_DROP, F_TAPE, F_LASER, F_BUBBLE, F_SIREN, F_FALL, F_IMPACT}, -3.f, 0.08f, 0.1f, 0.3f, -0.05f, 0.05f, 0.3f, 1.5f},
		// INDUS: glitch, impacts, tape, crushed
		{{F_GLITCH, F_IMPACT, F_TAPE, F_ZAP, F_SIREN, F_ACID, F_FALL, F_IMPACT}, -4.f, 0.f, 0.45f, 0.1f, -0.1f, 0.35f, 0.1f, 3.f},
		// (lot 0812F gensons) MENTAL: the 303 squelch first, sirens, metal and noise
		// hits, short and driven, dry, busy (180-200 BPM: s_mental)
		{{F_ACID, F_SIREN, F_ZAP, F_GLITCH, F_METAL, F_NOISEFX, F_TAPE, F_IMPACT}, 0.f, -0.08f, 0.4f, 0.05f, 0.1f, 0.15f, 0.1f, 3.5f},
		// ACIDCORE: harder: squelch and impacts, crushed, lower, the densest
		{{F_ACID, F_IMPACT, F_GLITCH, F_ZAP, F_SIREN, F_METAL, F_TAPE, F_IMPACT}, -2.f, -0.1f, 0.5f, 0.03f, 0.05f, 0.25f, 0.08f, 4.f},
		// (lot 1212 styles) TECHNO: metal and noise hits, a siren, dry and tight, few
		{{F_METAL, F_NOISEFX, F_GLITCH, F_ZAP, F_SIREN, F_TAPE, F_FALL, F_IMPACT}, -2.f, -0.06f, 0.25f, 0.08f, -0.05f, 0.1f, 0.08f, 2.f},
		// TRIBE: the free party: acid, sirens, zaps, the dub siren, driven
		{{F_ACID, F_SIREN, F_ZAP, F_DUBSIREN, F_GLITCH, F_TAPE, F_RISE, F_IMPACT}, 0.f, -0.05f, 0.35f, 0.08f, 0.f, 0.1f, 0.12f, 3.f},
		// HARDCORE: impacts and noise, crushed, short, the densest
		{{F_IMPACT, F_NOISEFX, F_GLITCH, F_ACID, F_SIREN, F_METAL, F_TAPE, F_IMPACT}, -3.f, -0.12f, 0.55f, 0.02f, 0.05f, 0.35f, 0.05f, 4.f},
		// PROG: few hits, long risers and falls, lasers, voices, space
		{{F_RISE, F_LASER, F_FALL, F_VOX, F_ZAP, F_DROP, F_TAPE, F_IMPACT}, 0.f, 0.06f, 0.1f, 0.25f, 0.05f, 0.f, 0.3f, 1.5f},
		// FREE: no frame: one family of each, the knobs as the families have them
		{{F_ZAP, F_BUBBLE, F_ALIEN, F_ACID, F_GLITCH, F_RISE, F_VOX, F_IMPACT}, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 2.5f},
		// (corr2 rythme, R11) FUNK: hands and wood (the Basimilus' congas, the plucks,
		// the morsing), the shaker's noise, a wah of acid, short, dry, a little room
		{{F_BIA, F_SYNCUSS, F_PLONK, F_MORSING, F_NOISEFX, F_ACID, F_BLIP, F_IMPACT}, 0.f, -0.08f, 0.1f, 0.12f, 0.05f, 0.f, 0.25f, 3.f},
		// DNB: the break's hits (SIMMONS, 808 boom, impacts), the reese and neuro, glitch,
		// short and hard at 174
		{{F_SIMMONS, F_NEURO, F_BOOM808, F_GLITCH, F_IMPACT, F_ZAP, F_TAPE, F_IMPACT}, -2.f, -0.1f, 0.25f, 0.06f, 0.05f, 0.1f, 0.12f, 3.f},
		// JAZZ: the ride and the brushes (metal, noise), plucks and bells, warm, long, room
		{{F_METAL, F_NOISEFX, F_PLONK, F_BELLS, F_FORMANT, F_DROP, F_FALL, F_IMPACT}, -1.f, 0.08f, 0.f, 0.3f, -0.08f, 0.f, 0.3f, 2.f},
		// (lot2012 recolte2) HOUSE: hats and claps of noise and metal, a vocal chop, an FM stab, short, a little room
		{{F_NOISEFX, F_METAL, F_VOX, F_PLONK, F_DXFM, F_RISE, F_FALL, F_IMPACT}, 0.f, -0.04f, 0.1f, 0.15f, 0.05f, 0.f, 0.2f, 2.5f},
		// DISCO: the syndrum's pew (SIMMONS), the open hat, plucks and bells, a voice, the laser
		{{F_SIMMONS, F_NOISEFX, F_PLONK, F_BELLS, F_VOX, F_LASER, F_FALL, F_IMPACT}, 2.f, 0.f, 0.05f, 0.2f, 0.1f, 0.f, 0.25f, 2.5f},
		// SWING (electro swing): brushes and ride, plucks, bells, a muted horn's formant, the tape (a 78's crackle)
		{{F_METAL, F_NOISEFX, F_PLONK, F_BELLS, F_FORMANT, F_VOX, F_TAPE, F_IMPACT}, 0.f, 0.05f, 0.05f, 0.25f, 0.f, 0.05f, 0.25f, 2.5f},
		// CLASSIC: bells, the gong, a choir's formant, plucked strings, swells and falls, a timpani hit, far
		{{F_BELLS, F_GONG, F_FORMANT, F_PLONK, F_RISE, F_FALL, F_DROP, F_IMPACT}, -1.f, 0.15f, 0.f, 0.45f, -0.05f, 0.f, 0.35f, 1.5f},
		// LATIN: congas and bongos (BIA), the guiro's morsing, the cowbell's plucks, shakers, dry
		{{F_BIA, F_MORSING, F_PLONK, F_SYNCUSS, F_BELLS, F_NOISEFX, F_VOX, F_IMPACT}, 0.f, -0.06f, 0.05f, 0.12f, 0.05f, 0.f, 0.3f, 3.f},
		// AFRO: hand drums, the taiko's low, the mbira, the bell, shakers
		{{F_BIA, F_TAIKO, F_MBIRA, F_SYNCUSS, F_MORSING, F_NOISEFX, F_VOX, F_IMPACT}, -1.f, -0.02f, 0.1f, 0.15f, 0.f, 0.f, 0.25f, 3.f},
		// (lot2012 epine2) BREAKS: the break's hits, the vinyl's scratch, a stab, a voice, short, a little drive
		{{F_SIMMONS, F_BOOM808, F_NOISEFX, F_GLITCH, F_VOX, F_TAPE, F_FALL, F_IMPACT}, -1.f, -0.06f, 0.2f, 0.1f, 0.05f, 0.05f, 0.15f, 3.f},
		// TRANCE: lasers and FM leads, risers and falls, voices, bright, wide, the space
		{{F_LASER, F_DXFM, F_RISE, F_VOX, F_ZAP, F_FALL, F_TAPE, F_IMPACT}, 2.f, 0.04f, 0.1f, 0.3f, 0.12f, 0.f, 0.35f, 2.f},
	};
	static_assert(sizeof(d) / sizeof(d[0]) == GS_COUNT, "a style for each style");
	return d[s < 0 ? 0 : (s >= GS_COUNT ? GS_COUNT - 1 : s)];
}


// --- (lot 0412) the roles of the rows ----------------------------------------------------------
// A row of pads keeps a role (its colour of use); each pad of it draws one of
// the role's families (the style's own ones three times as likely), and a
// recipe of its own: 64 pads, 64 sounds. A family may serve two roles.
enum Role { R_IMPACT, R_LASER, R_SQUELCH, R_BUBBLE, R_VOICE, R_RISE, R_PERC, R_TEXTURE, R_COUNT };
constexpr const char* kRoleNames[R_COUNT] = {"IMPACTS", "LASERS", "SQUELCH", "BUBBLES", "VOICES", "RISE/FALL", "PERCS", "TEXTURES"};
struct RolePool {
	uint8_t fam[12];
	int count;
};
inline const RolePool& rolePool(int role) {
	static const RolePool d[R_COUNT] = {
		// (lot2012 epine2) the seven after SAMPLE at the end of their roles' lists (famWeight: only
		// the styles that love them draw them; the other styles' draws stay as they were)
		{{F_IMPACT, F_BOOM808, F_TAIKO, F_GONG, F_METAL, F_SIMMONS, F_THUNDER, F_BIA, F_STAB}, 9},
		{{F_LASER, F_ZAP, F_DXFM, F_FMHOT, F_XMOD, F_EASEL, F_CHIRP, F_DPO}, 8},
		{{F_ACID, F_303, F_VIRUS, F_WASP, F_CZ, F_NEURO, F_MORSING, F_STAB}, 8},
		{{F_BUBBLE, F_DROP, F_BLIP, F_PLONK, F_MBIRA, F_EASEL, F_RAIN, F_CLAVE}, 8},
		{{F_ALIEN, F_VOX, F_PULSAR, F_MANGROVE, F_FORMANT, F_SCREAM, F_THEREMIN, F_BIRDS}, 8},
		{{F_RISE, F_FALL, F_TAPE, F_DIVEBOMB, F_SIREN, F_DUBSIREN, F_NOISEFX, F_THEREMIN, F_CYMBAL, F_VINYL}, 10},
		{{F_DFAM, F_SYNCUSS, F_SIMMONS, F_BIA, F_BLIP, F_TANPURA, F_BELLS, F_GAMELAN, F_MBIRA, F_CLAPS, F_CONGA, F_CLAVE}, 12},
		{{F_GLITCH, F_CHAOS, F_BYTEBEAT, F_SYNTHI, F_RING, F_BINAURAL, F_FIRE, F_TANPURA, F_BRUSH, F_CYMBAL, F_VINYL}, 11},
	};
	return d[role < 0 ? 0 : (role >= R_COUNT ? R_COUNT - 1 : role)];
}
/// Each style: the role of each row (top first; the impacts on row 1, the
/// sequence's one) and the chance a pad gets a second layer (Layers: point 3).
struct StyleRoles {
	uint8_t role[kRows];
	float layer;
};
inline const StyleRoles& styleRoles(int s) {
	// (lot 0812C) A style keeps the roles of its genre: the rows of a role it has
	// no use for take one of its own again (AMBIENT: no squelch, no lasers; HI-TECH:
	// no voices, no bubbles...). PSY, FULL-ON and GOA keep the eight.
	static const StyleRoles d[GS_COUNT] = {
		{{R_LASER, R_SQUELCH, R_VOICE, R_TEXTURE, R_BUBBLE, R_RISE, R_PERC, R_IMPACT}, 0.3f},    // PSY
		{{R_BUBBLE, R_VOICE, R_TEXTURE, R_SQUELCH, R_PERC, R_BUBBLE, R_RISE, R_IMPACT}, 0.4f},   // FOREST
		{{R_VOICE, R_TEXTURE, R_SQUELCH, R_LASER, R_RISE, R_PERC, R_TEXTURE, R_IMPACT}, 0.35f},  // DARKPSY
		{{R_BUBBLE, R_VOICE, R_PERC, R_LASER, R_TEXTURE, R_RISE, R_VOICE, R_IMPACT}, 0.3f},      // PSYCHILL
		{{R_RISE, R_VOICE, R_BUBBLE, R_LASER, R_TEXTURE, R_PERC, R_RISE, R_IMPACT}, 0.25f},      // DUB
		{{R_LASER, R_SQUELCH, R_TEXTURE, R_RISE, R_PERC, R_VOICE, R_SQUELCH, R_IMPACT}, 0.25f},  // TEKNO
		{{R_LASER, R_RISE, R_SQUELCH, R_VOICE, R_TEXTURE, R_BUBBLE, R_PERC, R_IMPACT}, 0.35f},   // FULL-ON
		{{R_LASER, R_SQUELCH, R_VOICE, R_RISE, R_BUBBLE, R_TEXTURE, R_PERC, R_IMPACT}, 0.3f},    // GOA
		{{R_TEXTURE, R_LASER, R_SQUELCH, R_PERC, R_LASER, R_TEXTURE, R_RISE, R_IMPACT}, 0.2f},   // HI-TECH
		{{R_BUBBLE, R_TEXTURE, R_VOICE, R_RISE, R_PERC, R_BUBBLE, R_TEXTURE, R_IMPACT}, 0.4f},   // AMBIENT
		{{R_VOICE, R_BUBBLE, R_RISE, R_PERC, R_LASER, R_TEXTURE, R_PERC, R_IMPACT}, 0.3f},       // DOWNTMPO
		{{R_TEXTURE, R_PERC, R_RISE, R_LASER, R_SQUELCH, R_VOICE, R_TEXTURE, R_IMPACT}, 0.3f},   // INDUS
		{{R_SQUELCH, R_LASER, R_TEXTURE, R_SQUELCH, R_PERC, R_RISE, R_PERC, R_IMPACT}, 0.25f},   // (lot 0812F gensons) MENTAL: two rows of squelch, metal percs
		{{R_SQUELCH, R_PERC, R_TEXTURE, R_LASER, R_SQUELCH, R_RISE, R_PERC, R_IMPACT}, 0.2f},    // ACIDCORE
		{{R_PERC, R_TEXTURE, R_LASER, R_RISE, R_PERC, R_SQUELCH, R_TEXTURE, R_IMPACT}, 0.2f},    // (lot 1212 styles) TECHNO
		{{R_SQUELCH, R_RISE, R_LASER, R_TEXTURE, R_PERC, R_VOICE, R_SQUELCH, R_IMPACT}, 0.25f},  // TRIBE
		{{R_PERC, R_SQUELCH, R_TEXTURE, R_PERC, R_LASER, R_RISE, R_TEXTURE, R_IMPACT}, 0.2f},    // HARDCORE
		{{R_RISE, R_LASER, R_VOICE, R_BUBBLE, R_TEXTURE, R_RISE, R_PERC, R_IMPACT}, 0.35f},      // PROG
		{{R_LASER, R_SQUELCH, R_VOICE, R_TEXTURE, R_BUBBLE, R_RISE, R_PERC, R_IMPACT}, 0.4f},    // FREE: the eight roles
		{{R_PERC, R_BUBBLE, R_PERC, R_TEXTURE, R_SQUELCH, R_VOICE, R_PERC, R_IMPACT}, 0.2f},     // (corr2 rythme, R11) FUNK: three rows of percussion
		{{R_PERC, R_SQUELCH, R_TEXTURE, R_IMPACT, R_PERC, R_LASER, R_RISE, R_IMPACT}, 0.25f},    // DNB: the break's hits, the reese
		{{R_PERC, R_TEXTURE, R_BUBBLE, R_VOICE, R_PERC, R_RISE, R_BUBBLE, R_IMPACT}, 0.3f},      // JAZZ: the ride and brushes, plucks
		{{R_PERC, R_TEXTURE, R_VOICE, R_PERC, R_SQUELCH, R_RISE, R_LASER, R_IMPACT}, 0.25f},     // (lot2012 recolte2) HOUSE
		{{R_PERC, R_TEXTURE, R_BUBBLE, R_VOICE, R_LASER, R_RISE, R_PERC, R_IMPACT}, 0.3f},       // DISCO
		{{R_PERC, R_TEXTURE, R_BUBBLE, R_VOICE, R_PERC, R_RISE, R_TEXTURE, R_IMPACT}, 0.3f},     // SWING
		{{R_BUBBLE, R_VOICE, R_RISE, R_TEXTURE, R_BUBBLE, R_RISE, R_PERC, R_IMPACT}, 0.35f},     // CLASSIC
		{{R_PERC, R_PERC, R_BUBBLE, R_PERC, R_TEXTURE, R_VOICE, R_RISE, R_IMPACT}, 0.2f},        // LATIN
		{{R_PERC, R_PERC, R_BUBBLE, R_TEXTURE, R_PERC, R_VOICE, R_RISE, R_IMPACT}, 0.25f},       // AFRO
		{{R_PERC, R_TEXTURE, R_SQUELCH, R_PERC, R_VOICE, R_RISE, R_TEXTURE, R_IMPACT}, 0.25f},   // (lot2012 epine2) BREAKS
		{{R_LASER, R_RISE, R_VOICE, R_PERC, R_LASER, R_TEXTURE, R_RISE, R_IMPACT}, 0.35f},       // TRANCE
	};
	static_assert(sizeof(d) / sizeof(d[0]) == GS_COUNT, "roles for each style");
	return d[s < 0 ? 0 : (s >= GS_COUNT ? GS_COUNT - 1 : s)];
}
/// The role of row `row` (0 = the lowest) in style `st`.
inline int rowRole(int st, int row) { return styleRoles(st).role[kRows - 1 - (row < 0 ? 0 : (row >= kRows ? kRows - 1 : row))]; }
/// Is `fam` one of the families the style named (lot 0312's rows)?
inline bool styleLikes(int st, int fam) {
	for (int r = 0; r < kRows; r++)
		if (style(st).rows[r] == fam)
			return true;
	return false;
}
/// (lot 0812C) What a style makes of a family: 0 = not in its genre (never
/// drawn: no 303, scream nor taiko in an AMBIENT kit, no tanpura nor birds in
/// a HI-TECH one), 4 = its own (the families lot 0312 named, and the engines
/// of its genre), 1 = the others. Before, every pad of a row drew a family of
/// the role without repeating one before the pool had gone round: with eight
/// pads for seven to nine families, every kit had the same 56 families.
inline float famWeight(int st, int fam) {
	struct Table {
		uint64_t love[GS_COUNT] = {}, ban[GS_COUNT] = {};
		void set(int s, std::initializer_list<int> lv, std::initializer_list<int> bn) {
			for (int f : lv)
				love[s] |= 1ull << f;
			for (int f : bn)
				ban[s] |= 1ull << f;
		}
		Table() {
			set(GS_PSY, {F_303, F_DXFM, F_FMHOT, F_PULSAR, F_BLIP, F_DFAM, F_VIRUS},
			    {F_THUNDER, F_FIRE, F_RAIN, F_GAMELAN, F_BELLS, F_PLONK});
			set(GS_FOREST, {F_BIRDS, F_RAIN, F_MANGROVE, F_MORSING, F_CHAOS, F_SYNTHI, F_FIRE, F_MBIRA, F_EASEL},
			    {F_SCREAM, F_DIVEBOMB, F_BOOM808, F_DUBSIREN, F_BYTEBEAT, F_DPO});
			set(GS_DARK, {F_SCREAM, F_FORMANT, F_METAL, F_CHAOS, F_RING, F_NEURO, F_WASP},
			    {F_BELLS, F_GAMELAN, F_MBIRA, F_PLONK, F_BLIP, F_BINAURAL, F_RAIN, F_BIRDS});
			set(GS_PSYCHILL, {F_BINAURAL, F_TANPURA, F_MBIRA, F_BELLS, F_THEREMIN, F_PULSAR, F_RAIN, F_GONG},
			    {F_SCREAM, F_DIVEBOMB, F_303, F_VIRUS, F_WASP, F_NEURO, F_TAIKO, F_THUNDER, F_BOOM808, F_BYTEBEAT, F_FMHOT, F_METAL,
			     F_SIMMONS, F_CZ, F_DFAM, F_SYNCUSS});
			set(GS_DUB, {F_DUBSIREN, F_THUNDER, F_BOOM808, F_PLONK, F_RAIN},
			    {F_SCREAM, F_DIVEBOMB, F_VIRUS, F_WASP, F_NEURO, F_BYTEBEAT, F_FMHOT, F_CHAOS, F_GLITCH});
			set(GS_TEKNO, {F_303, F_WASP, F_VIRUS, F_BYTEBEAT, F_METAL, F_NOISEFX, F_DFAM, F_SYNCUSS, F_BOOM808},
			    {F_TANPURA, F_MBIRA, F_BIRDS, F_GAMELAN, F_RAIN, F_BELLS, F_BINAURAL, F_MORSING, F_PLONK, F_FIRE, F_THEREMIN});
			set(GS_FULLON, {F_303, F_DXFM, F_FMHOT, F_PULSAR, F_VIRUS, F_DIVEBOMB, F_NOISEFX},
			    {F_RAIN, F_FIRE, F_THUNDER, F_TANPURA, F_BINAURAL, F_MORSING, F_GAMELAN, F_BIRDS});
			set(GS_GOA, {F_303, F_TANPURA, F_GONG, F_PULSAR, F_DXFM},
			    {F_THUNDER, F_BYTEBEAT, F_BOOM808, F_NEURO, F_RAIN});
			set(GS_HITECH, {F_BYTEBEAT, F_FMHOT, F_CHIRP, F_BLIP, F_XMOD, F_DPO, F_SYNCUSS, F_CHAOS},
			    {F_TANPURA, F_MBIRA, F_BIRDS, F_GAMELAN, F_RAIN, F_BELLS, F_FIRE, F_MORSING, F_GONG, F_TAIKO, F_BOOM808, F_THUNDER,
			     F_BINAURAL, F_DUBSIREN, F_PLONK, F_MANGROVE});
			set(GS_AMBIENT, {F_BINAURAL, F_TANPURA, F_BELLS, F_GONG, F_RAIN, F_BIRDS, F_THEREMIN, F_MBIRA, F_GAMELAN, F_FIRE, F_SYNTHI},
			    {F_SCREAM, F_DIVEBOMB, F_303, F_ACID, F_VIRUS, F_WASP, F_NEURO, F_CZ, F_TAIKO, F_THUNDER, F_BOOM808, F_BYTEBEAT,
			     F_FMHOT, F_METAL, F_SIMMONS, F_DFAM, F_SYNCUSS, F_GLITCH, F_NOISEFX, F_XMOD});
			set(GS_DOWNTMPO, {F_PLONK, F_BOOM808, F_DUBSIREN, F_MBIRA, F_THEREMIN, F_BELLS},
			    {F_SCREAM, F_DIVEBOMB, F_VIRUS, F_WASP, F_NEURO, F_BYTEBEAT, F_FMHOT, F_CHAOS});
			set(GS_INDUS, {F_METAL, F_NOISEFX, F_BYTEBEAT, F_RING, F_CHAOS, F_DFAM, F_SYNCUSS, F_THUNDER, F_WASP, F_NEURO},
			    {F_TANPURA, F_MBIRA, F_BIRDS, F_GAMELAN, F_RAIN, F_BELLS, F_BINAURAL, F_MORSING, F_PLONK, F_BUBBLE, F_DROP, F_THEREMIN});
			// (lot 0812F gensons) MENTAL: the 303 and its cousins, metal, noise, the siren; nothing of the forest nor the chill
			set(GS_MENTAL, {F_303, F_ACID, F_WASP, F_METAL, F_NOISEFX, F_SYNCUSS, F_DFAM, F_SCREAM, F_DUBSIREN},
			    {F_TANPURA, F_MBIRA, F_BIRDS, F_GAMELAN, F_RAIN, F_BELLS, F_BINAURAL, F_MORSING, F_PLONK, F_FIRE, F_THEREMIN, F_GONG});
			// ACIDCORE: the 303 driven, the 808 boom, the dive, the crushed bytes
			set(GS_ACIDCORE, {F_303, F_ACID, F_VIRUS, F_METAL, F_NOISEFX, F_BYTEBEAT, F_BOOM808, F_SIMMONS, F_THUNDER, F_DIVEBOMB},
			    {F_TANPURA, F_MBIRA, F_BIRDS, F_GAMELAN, F_RAIN, F_BELLS, F_BINAURAL, F_MORSING, F_PLONK, F_FIRE, F_THEREMIN, F_BUBBLE, F_DROP});
			// (lot 1212 styles) TECHNO, TRIBE, HARDCORE, PROG; FREE: nothing loved, nothing banned
			set(GS_TECHNO, {F_METAL, F_NOISEFX, F_DFAM, F_SYNCUSS, F_BYTEBEAT, F_RING, F_BOOM808},
			    {F_TANPURA, F_MBIRA, F_BIRDS, F_GAMELAN, F_RAIN, F_BELLS, F_MORSING, F_PLONK, F_FIRE, F_THEREMIN, F_SCREAM});
			set(GS_TRIBE, {F_303, F_ACID, F_WASP, F_DUBSIREN, F_METAL, F_NOISEFX, F_DFAM, F_BOOM808},
			    {F_TANPURA, F_MBIRA, F_BIRDS, F_GAMELAN, F_RAIN, F_BELLS, F_BINAURAL, F_MORSING, F_PLONK, F_THEREMIN});
			set(GS_HARDCORE, {F_BOOM808, F_NOISEFX, F_METAL, F_BYTEBEAT, F_SCREAM, F_DIVEBOMB, F_SIMMONS, F_THUNDER},
			    {F_TANPURA, F_MBIRA, F_BIRDS, F_GAMELAN, F_RAIN, F_BELLS, F_BINAURAL, F_MORSING, F_PLONK, F_FIRE, F_THEREMIN, F_BUBBLE, F_DROP});
			set(GS_PROG, {F_DXFM, F_PULSAR, F_THEREMIN, F_BINAURAL, F_GONG, F_FORMANT},
			    {F_SCREAM, F_DIVEBOMB, F_BYTEBEAT, F_THUNDER, F_BOOM808, F_NEURO});
			// (corr2 rythme, R11) FUNK, DNB, JAZZ
			set(GS_FUNK, {F_BIA, F_SYNCUSS, F_PLONK, F_MORSING, F_BLIP, F_NOISEFX, F_CZ},
			    {F_SCREAM, F_DIVEBOMB, F_THUNDER, F_BYTEBEAT, F_CHAOS, F_BINAURAL, F_TANPURA, F_NEURO, F_DUBSIREN});
			set(GS_DNB, {F_SIMMONS, F_NEURO, F_BOOM808, F_GLITCH, F_WASP, F_DFAM},
			    {F_TANPURA, F_MBIRA, F_BIRDS, F_GAMELAN, F_RAIN, F_BELLS, F_BINAURAL, F_THEREMIN, F_FIRE});
			set(GS_JAZZ, {F_METAL, F_NOISEFX, F_PLONK, F_BELLS, F_MBIRA, F_FORMANT, F_RING},
			    {F_SCREAM, F_DIVEBOMB, F_303, F_ACID, F_VIRUS, F_WASP, F_NEURO, F_BYTEBEAT, F_FMHOT, F_GLITCH, F_THUNDER, F_BOOM808,
			     F_DUBSIREN, F_SIREN});
			// (lot2012 recolte2) HOUSE, DISCO, SWING, CLASSIC, LATIN, AFRO
			set(GS_HOUSE, {F_NOISEFX, F_METAL, F_DXFM, F_SYNCUSS, F_BOOM808, F_CZ, F_PLONK},
			    {F_SCREAM, F_DIVEBOMB, F_NEURO, F_BYTEBEAT, F_CHAOS, F_TANPURA, F_THUNDER});
			set(GS_DISCO, {F_SIMMONS, F_NOISEFX, F_PLONK, F_BELLS, F_DXFM, F_CZ, F_SYNCUSS},
			    {F_SCREAM, F_NEURO, F_BYTEBEAT, F_CHAOS, F_WASP, F_THUNDER, F_DIVEBOMB});
			set(GS_SWING, {F_METAL, F_NOISEFX, F_PLONK, F_BELLS, F_FORMANT, F_SYNCUSS, F_CZ},
			    {F_SCREAM, F_DIVEBOMB, F_NEURO, F_BYTEBEAT, F_VIRUS, F_WASP, F_THUNDER, F_303});
			set(GS_CLASSIC, {F_BELLS, F_GONG, F_FORMANT, F_PLONK, F_TAIKO, F_THEREMIN, F_GAMELAN},
			    {F_SCREAM, F_DIVEBOMB, F_303, F_ACID, F_VIRUS, F_WASP, F_NEURO, F_BYTEBEAT, F_FMHOT, F_GLITCH, F_BOOM808, F_DUBSIREN,
			     F_SIREN, F_NOISEFX});
			set(GS_LATIN, {F_BIA, F_MORSING, F_PLONK, F_SYNCUSS, F_BELLS, F_TAIKO, F_MBIRA},
			    {F_SCREAM, F_DIVEBOMB, F_NEURO, F_BYTEBEAT, F_VIRUS, F_WASP, F_303});
			set(GS_AFRO, {F_BIA, F_TAIKO, F_MBIRA, F_SYNCUSS, F_MORSING, F_BELLS, F_GAMELAN},
			    {F_SCREAM, F_DIVEBOMB, F_NEURO, F_BYTEBEAT, F_VIRUS, F_WASP});
			// (lot2012 epine2) the seven after SAMPLE: drawn only by the styles that love them
			// (handFamily: weight 0 elsewhere), each style its own
			set(GS_JAZZ, {F_BRUSH, F_CYMBAL, F_STAB, F_VINYL, F_CLAPS}, {});
			set(GS_SWING, {F_BRUSH, F_CYMBAL, F_STAB, F_VINYL, F_CLAPS, F_CLAVE}, {});
			set(GS_FUNK, {F_CLAPS, F_CONGA, F_CLAVE, F_STAB, F_BRUSH, F_VINYL}, {});
			set(GS_HOUSE, {F_CLAPS, F_STAB, F_CLAVE, F_CONGA, F_CYMBAL}, {});
			set(GS_DISCO, {F_CLAPS, F_STAB, F_CONGA, F_CLAVE, F_CYMBAL}, {});
			set(GS_CLASSIC, {F_STAB, F_CYMBAL}, {});
			set(GS_LATIN, {F_CONGA, F_CLAVE, F_CLAPS, F_CYMBAL, F_STAB}, {});
			set(GS_AFRO, {F_CONGA, F_CLAVE, F_CLAPS, F_STAB}, {});
			set(GS_DOWNTMPO, {F_VINYL, F_BRUSH}, {});
			set(GS_DNB, {F_VINYL, F_CLAPS}, {});
			// (lot2012 epine2) BREAKS (the breakbeat's hits, the scratch, the stabs) and TRANCE (the
			// lasers and risers of the uplifting, claps, the orchestra hit, the reverse cymbal)
			set(GS_BREAKS, {F_CLAPS, F_VINYL, F_STAB, F_SIMMONS, F_BOOM808, F_NOISEFX, F_METAL, F_CZ, F_SYNCUSS},
			    {F_TANPURA, F_BIRDS, F_GAMELAN, F_RAIN, F_BINAURAL, F_THEREMIN, F_FIRE});
			set(GS_TRANCE, {F_DXFM, F_PULSAR, F_FMHOT, F_NOISEFX, F_CLAPS, F_STAB, F_CYMBAL, F_GONG, F_DIVEBOMB},
			    {F_RAIN, F_FIRE, F_BIRDS, F_TANPURA, F_MORSING, F_SCREAM, F_BYTEBEAT, F_CHAOS});
		}
	};
	static const Table t;
	st = st < 0 ? 0 : (st >= GS_COUNT ? GS_COUNT - 1 : st);
	if (fam < 0 || fam >= F_COUNT)
		return 0.f;
	uint64_t bit = 1ull << fam;
	if (t.ban[st] & bit)
		return 0.f;
	if (handFamily(fam))  // (lot2012 epine2) the seven: their styles only (FREE: all of them)
		return (t.love[st] & bit) ? 4.f : (st == GS_FREE ? 1.f : 0.f);
	return (t.love[st] & bit) || styleLikes(st, fam) ? 4.f : 1.f;
}
/// (lot 0812C) A family of `pool` by the style's weights (not `avoid`, not one
/// already `capped`); a pool the style bans whole falls back to every family.
inline int pickFamily(const RolePool& pool, int st, Rng& r, int avoid = -1, const bool* capped = nullptr) {
	float w[12] = {}, total = 0.f;
	for (int pass = 0; pass < 3 && total <= 0.f; pass++)
		for (int i = 0; i < pool.count; i++) {
			bool out = pool.fam[i] == avoid || (pass == 0 && capped && capped[i]);
			w[i] = out && pass < 2 ? 0.f : (pass == 2 ? 1.f : famWeight(st, pool.fam[i]));
			if (pass == 2 && handFamily(pool.fam[i]) && famWeight(st, pool.fam[i]) <= 0.f)
				w[i] = 0.f;  // (lot2012 epine2) the seven stay out of the other styles even there
			total += w[i];
		}
	float x = r.uni() * total;
	int pick = 0;
	for (int i = 0; i < pool.count; i++) {
		if (w[i] <= 0.f)
			continue;
		pick = i;
		x -= w[i];
		if (x <= 0.f)
			break;
	}
	return pool.fam[pick];
}
/// The eight families of a row, drawn from its role. (lot 0812C) By the
/// style's weights (famWeight), a family may come back (at most three times a
/// row), never twice side by side.
constexpr int kFamPerRowMax = 3;
inline void rowFamilies(int st, int row, uint32_t seed, uint8_t out[kCols]) {
	const RolePool& pool = rolePool(rowRole(st, row));
	Rng r(hash32(seed ^ 0x51A7u ^ static_cast<uint32_t>(row * 977)));
	int count[12] = {};
	bool capped[12] = {};
	int last = -1;
	for (int c = 0; c < kCols; c++) {
		int fam = pickFamily(pool, st, r, last, capped);
		for (int i = 0; i < pool.count; i++)
			if (pool.fam[i] == fam && ++count[i] >= kFamPerRowMax)
				capped[i] = true;
		last = fam;
		out[c] = static_cast<uint8_t>(fam);
	}
}

/// A family's recipe: the range of each knob (lo, hi) a take is drawn in.
struct Recipe {
	float lo[K_BASE], hi[K_BASE];
	float pitchStep;  // semitones from one column to the next
};
inline const Recipe& recipe(int fam) {
	struct Table {
		Recipe r[F_COUNT];
		Table() {
			auto set = [this](int f, float step, std::initializer_list<float> lo, std::initializer_list<float> hi) {
				int i = 0;
				for (float v : lo)
					r[f].lo[i++] = v;
				i = 0;
				for (float v : hi)
					r[f].hi[i++] = v;
				r[f].pitchStep = step;
			};
			//           PITCH SWEEP LEN  SPACE DRIVE TONE SPREAD LEVEL SHAPE RATE CURVE RESO  FM   NOISE CRUSH PAN
			set(F_ZAP, 2.f, {-6, 0.4f, 0.12f, 0.f, 0.f, 0.35f, 0.1f, 0.62f, 0.f, 0.2f, -0.6f, 0.1f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 1.f, 0.38f, 0.3f, 0.4f, 0.9f, 0.6f, 0.78f, 0.7f, 0.6f, 0.6f, 0.5f, 0.6f, 0.4f, 0.15f, 0.3f});
			set(F_LASER, 2.f, {-5, 0.3f, 0.3f, 0.05f, 0.f, 0.3f, 0.2f, 0.6f, 0.f, 0.2f, -0.6f, 0.3f, 0.f, 0.f, 0.f, -0.4f},
			    {7, 1.f, 0.55f, 0.4f, 0.3f, 0.8f, 0.7f, 0.76f, 1.f, 0.6f, 0.4f, 0.8f, 0.5f, 0.2f, 0.1f, 0.4f});
			set(F_ACID, 1.f, {-7, -0.6f, 0.35f, 0.f, 0.1f, 0.15f, 0.f, 0.62f, 0.f, 0.3f, -0.8f, 0.5f, 0.f, 0.f, 0.f, -0.2f},
			    {7, 0.6f, 0.6f, 0.3f, 0.6f, 0.6f, 0.4f, 0.76f, 1.f, 0.8f, 0.8f, 0.95f, 0.f, 0.f, 0.1f, 0.2f});
			set(F_BUBBLE, 2.f, {-6, 0.2f, 0.45f, 0.1f, 0.f, 0.2f, 0.3f, 0.62f, 0.f, 0.3f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 1.f, 0.7f, 0.5f, 0.1f, 0.8f, 0.9f, 0.78f, 0.6f, 0.75f, 0.5f, 0.3f, 0.f, 0.f, 0.f, 0.3f});
			set(F_DROP, 2.f, {-6, 0.2f, 0.3f, 0.1f, 0.f, 0.f, 0.1f, 0.62f, 0.f, 0.f, -0.6f, 0.2f, 0.f, 0.f, 0.f, -0.4f},
			    {8, 1.f, 0.55f, 0.6f, 0.1f, 0.7f, 0.6f, 0.78f, 0.6f, 0.9f, 0.6f, 0.7f, 0.f, 0.f, 0.f, 0.4f});
			set(F_RISE, 1.f, {-5, 0.3f, 0.62f, 0.1f, 0.f, 0.3f, 0.3f, 0.6f, 0.f, 0.3f, -0.4f, 0.1f, 0.f, 0.3f, 0.f, -0.2f},
			    {5, 1.f, 0.82f, 0.5f, 0.3f, 0.8f, 0.8f, 0.74f, 1.f, 0.6f, 0.6f, 0.6f, 0.f, 0.8f, 0.05f, 0.2f});
			set(F_FALL, 1.f, {-5, 0.3f, 0.55f, 0.1f, 0.f, 0.3f, 0.3f, 0.6f, 0.f, 0.3f, -0.6f, 0.1f, 0.f, 0.3f, 0.f, -0.2f},
			    {5, 1.f, 0.78f, 0.5f, 0.3f, 0.8f, 0.8f, 0.74f, 1.f, 0.6f, 0.4f, 0.6f, 0.f, 0.8f, 0.05f, 0.2f});
			set(F_IMPACT, 1.f, {-6, 0.3f, 0.55f, 0.15f, 0.1f, 0.2f, 0.1f, 0.66f, 0.f, 0.3f, -0.5f, 0.f, 0.f, 0.2f, 0.f, -0.1f},
			    {4, 1.f, 0.78f, 0.6f, 0.6f, 0.7f, 0.5f, 0.8f, 0.6f, 0.6f, 0.5f, 0.2f, 0.f, 0.7f, 0.1f, 0.1f});
			set(F_TAPE, 1.f, {-6, 0.2f, 0.45f, 0.05f, 0.f, 0.3f, 0.2f, 0.62f, 0.f, 0.3f, -0.6f, 0.f, 0.f, 0.f, 0.f, -0.2f},
			    {6, 0.9f, 0.68f, 0.4f, 0.3f, 0.8f, 0.6f, 0.76f, 1.f, 0.6f, 0.6f, 0.4f, 0.f, 0.1f, 0.1f, 0.2f});
			set(F_ALIEN, 2.f, {-6, -0.4f, 0.45f, 0.05f, 0.f, 0.3f, 0.2f, 0.62f, 0.f, 0.4f, -0.3f, 0.3f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.4f, 0.7f, 0.4f, 0.4f, 0.8f, 0.7f, 0.78f, 1.f, 0.85f, 0.3f, 0.8f, 0.6f, 0.2f, 0.2f, 0.4f});
			set(F_SIREN, 2.f, {-6, 0.2f, 0.45f, 0.05f, 0.f, 0.3f, 0.2f, 0.6f, 0.f, 0.35f, -1.f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 1.f, 0.68f, 0.5f, 0.3f, 0.8f, 0.6f, 0.74f, 1.f, 0.7f, 1.f, 0.4f, 0.f, 0.f, 0.1f, 0.3f});
			set(F_GLITCH, 2.f, {-6, -0.6f, 0.3f, 0.f, 0.f, 0.3f, 0.2f, 0.62f, 0.f, 0.45f, 0.f, 0.f, 0.f, 0.2f, 0.1f, -0.4f},
			    {6, 0.6f, 0.55f, 0.3f, 0.4f, 0.9f, 0.7f, 0.76f, 1.f, 0.9f, 0.f, 0.5f, 0.f, 0.8f, 0.6f, 0.4f});
			set(F_VOX, 2.f, {-5, -0.6f, 0.3f, 0.1f, 0.f, 0.3f, 0.1f, 0.62f, 0.f, 0.f, 0.f, 0.3f, 0.f, 0.f, 0.f, -0.3f},
			    {5, 0.6f, 0.52f, 0.5f, 0.2f, 0.8f, 0.5f, 0.78f, 1.f, 0.7f, 0.f, 0.7f, 0.f, 0.3f, 0.1f, 0.3f});
			// (lot 0412) the hosted families (Hosts.hpp). SHAPE RATE FM NOISE RESO are the
			// engine's (Hosts::control: Tone 1, F.Decay, Tone 2, Env Amt...), SWEEP ÉPINE's.
			//              PITCH SWEEP LEN  SPACE DRIVE TONE SPREAD LEVEL SHAPE RATE CURVE RESO  FM   NOISE CRUSH PAN
			set(F_303, 1.f, {-7, -0.25f, 0.3f, 0.f, 0.f, 0.15f, 0.f, 0.62f, 0.f, 0.2f, -0.5f, 0.5f, 0.3f, 0.4f, 0.f, -0.2f},
			    {7, 0.25f, 0.55f, 0.3f, 0.5f, 0.6f, 0.4f, 0.76f, 1.f, 0.7f, 0.5f, 0.95f, 0.7f, 1.f, 0.1f, 0.2f});
			set(F_PULSAR, 2.f, {-6, -0.3f, 0.35f, 0.1f, 0.f, 0.3f, 0.1f, 0.62f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 0.3f, 0.6f, 0.5f, 0.3f, 0.9f, 0.6f, 0.78f, 1.f, 0.8f, 0.5f, 0.5f, 1.f, 0.6f, 0.1f, 0.3f});
			set(F_DXFM, 2.f, {-6, 0.f, 0.25f, 0.05f, 0.f, 0.4f, 0.1f, 0.62f, 0.f, 0.1f, -0.6f, 0.f, 0.3f, 0.f, 0.f, -0.4f},
			    {8, 0.7f, 0.5f, 0.5f, 0.3f, 1.f, 0.6f, 0.78f, 1.f, 0.6f, 0.6f, 0.3f, 1.f, 0.3f, 0.1f, 0.4f});
			set(F_FMHOT, 2.f, {-6, 0.2f, 0.15f, 0.f, 0.f, 0.4f, 0.1f, 0.62f, 0.2f, 0.1f, -0.6f, 0.f, 0.3f, 0.f, 0.f, -0.4f},
			    {6, 1.f, 0.4f, 0.3f, 0.3f, 1.f, 0.6f, 0.78f, 1.f, 0.5f, 0.6f, 0.4f, 1.f, 0.4f, 0.3f, 0.4f});
			set(F_VIRUS, 1.f, {-7, -0.2f, 0.3f, 0.f, 0.f, 0.2f, 0.f, 0.62f, 0.f, 0.2f, -0.4f, 0.3f, 0.f, 0.3f, 0.f, -0.2f},
			    {7, 0.3f, 0.55f, 0.3f, 0.4f, 0.8f, 0.5f, 0.76f, 1.f, 0.7f, 0.4f, 0.85f, 1.f, 0.9f, 0.1f, 0.2f});
			set(F_WASP, 1.f, {-7, -0.2f, 0.3f, 0.f, 0.f, 0.2f, 0.f, 0.62f, 0.f, 0.2f, -0.4f, 0.3f, 0.f, 0.3f, 0.f, -0.2f},
			    {7, 0.3f, 0.55f, 0.3f, 0.4f, 0.8f, 0.5f, 0.76f, 1.f, 0.7f, 0.4f, 0.9f, 1.f, 0.9f, 0.1f, 0.2f});
			set(F_CHAOS, 2.f, {-6, -0.4f, 0.3f, 0.05f, 0.f, 0.3f, 0.2f, 0.62f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.4f, 0.65f, 0.5f, 0.4f, 0.9f, 0.8f, 0.78f, 1.f, 0.8f, 0.5f, 0.6f, 1.f, 0.6f, 0.3f, 0.4f});
			set(F_BYTEBEAT, 2.f, {-6, -0.2f, 0.3f, 0.f, 0.f, 0.4f, 0.1f, 0.62f, 0.f, 0.2f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.2f, 0.6f, 0.3f, 0.3f, 1.f, 0.6f, 0.76f, 1.f, 0.8f, 0.3f, 0.4f, 1.f, 0.5f, 0.4f, 0.4f});
			set(F_THEREMIN, 2.f, {-5, -0.6f, 0.4f, 0.1f, 0.f, 0.4f, 0.1f, 0.62f, 0.f, 0.2f, -0.6f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {7, 0.6f, 0.7f, 0.6f, 0.2f, 1.f, 0.6f, 0.78f, 1.f, 0.6f, 0.6f, 0.3f, 1.f, 0.3f, 0.05f, 0.3f});
			set(F_SYNTHI, 2.f, {-6, -0.4f, 0.3f, 0.05f, 0.f, 0.3f, 0.2f, 0.62f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.4f, 0.65f, 0.5f, 0.4f, 0.9f, 0.8f, 0.78f, 1.f, 0.8f, 0.5f, 0.7f, 1.f, 0.6f, 0.2f, 0.4f});
			set(F_RING, 2.f, {-6, -0.3f, 0.2f, 0.05f, 0.f, 0.4f, 0.1f, 0.62f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.5f, 0.5f, 0.5f, 0.3f, 1.f, 0.7f, 0.78f, 1.f, 0.8f, 0.5f, 0.5f, 1.f, 0.4f, 0.2f, 0.4f});
			set(F_MANGROVE, 2.f, {-6, -0.3f, 0.3f, 0.1f, 0.f, 0.3f, 0.1f, 0.62f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 0.3f, 0.6f, 0.5f, 0.3f, 0.9f, 0.6f, 0.78f, 1.f, 0.7f, 0.5f, 0.5f, 1.f, 0.6f, 0.1f, 0.3f});
			set(F_PLONK, 2.f, {-6, -0.1f, 0.3f, 0.1f, 0.f, 0.4f, 0.1f, 0.64f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {8, 0.2f, 0.6f, 0.6f, 0.2f, 1.f, 0.6f, 0.8f, 1.f, 0.8f, 0.5f, 0.4f, 1.f, 0.3f, 0.05f, 0.4f});
			set(F_EASEL, 2.f, {-6, -0.3f, 0.2f, 0.05f, 0.f, 0.4f, 0.1f, 0.62f, 0.f, 0.2f, -0.6f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {7, 0.8f, 0.5f, 0.5f, 0.3f, 1.f, 0.7f, 0.78f, 1.f, 0.7f, 0.6f, 0.4f, 1.f, 0.5f, 0.1f, 0.4f});
			set(F_XMOD, 2.f, {-6, 0.f, 0.2f, 0.05f, 0.f, 0.4f, 0.1f, 0.62f, 0.f, 0.2f, -0.6f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {7, 1.f, 0.5f, 0.4f, 0.3f, 1.f, 0.6f, 0.78f, 1.f, 0.7f, 0.6f, 0.5f, 1.f, 0.5f, 0.1f, 0.4f});
			set(F_CZ, 1.f, {-7, -0.2f, 0.3f, 0.f, 0.f, 0.2f, 0.f, 0.62f, 0.f, 0.2f, -0.4f, 0.2f, 0.f, 0.3f, 0.f, -0.2f},
			    {7, 0.3f, 0.55f, 0.3f, 0.4f, 0.8f, 0.5f, 0.76f, 1.f, 0.7f, 0.4f, 0.8f, 1.f, 1.f, 0.1f, 0.2f});
			set(F_NEURO, 1.f, {-7, -0.3f, 0.35f, 0.f, 0.f, 0.3f, 0.f, 0.62f, 0.f, 0.2f, -0.4f, 0.f, 0.f, 0.f, 0.f, -0.2f},
			    {5, 0.3f, 0.6f, 0.3f, 0.4f, 0.9f, 0.4f, 0.76f, 1.f, 0.8f, 0.4f, 0.6f, 1.f, 0.8f, 0.1f, 0.2f});
			set(F_BOOM808, 1.f, {-5, 0.f, 0.45f, 0.1f, 0.f, 0.4f, 0.f, 0.66f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.1f},
			    {5, 0.5f, 0.75f, 0.5f, 0.5f, 1.f, 0.3f, 0.8f, 0.8f, 0.6f, 0.5f, 0.2f, 0.6f, 0.3f, 0.05f, 0.1f});
			set(F_DPO, 2.f, {-6, 0.f, 0.2f, 0.05f, 0.f, 0.4f, 0.1f, 0.62f, 0.f, 0.2f, -0.6f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {7, 0.8f, 0.5f, 0.4f, 0.3f, 1.f, 0.6f, 0.78f, 1.f, 0.7f, 0.6f, 0.4f, 1.f, 0.5f, 0.1f, 0.4f});
			set(F_BIA, 2.f, {-6, -0.1f, 0.25f, 0.05f, 0.f, 0.4f, 0.1f, 0.64f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.3f, 0.5f, 0.4f, 0.3f, 1.f, 0.6f, 0.8f, 1.f, 0.8f, 0.5f, 0.4f, 1.f, 0.5f, 0.1f, 0.4f});
			set(F_SCREAM, 2.f, {-5, -0.2f, 0.35f, 0.1f, 0.f, 0.3f, 0.1f, 0.6f, 0.3f, 0.2f, -0.4f, 0.f, 0.2f, 0.f, 0.f, -0.3f},
			    {7, 0.4f, 0.65f, 0.5f, 0.3f, 0.9f, 0.6f, 0.74f, 1.f, 0.8f, 0.4f, 0.4f, 1.f, 0.6f, 0.1f, 0.3f});
			set(F_DIVEBOMB, 2.f, {-4, 0.3f, 0.4f, 0.1f, 0.f, 0.3f, 0.1f, 0.6f, 0.f, 0.2f, -0.4f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {8, 1.f, 0.7f, 0.5f, 0.3f, 0.9f, 0.6f, 0.74f, 1.f, 0.8f, 0.4f, 0.4f, 0.5f, 0.6f, 0.1f, 0.3f});
			set(F_FORMANT, 2.f, {-5, -0.3f, 0.35f, 0.1f, 0.f, 0.3f, 0.1f, 0.62f, 0.2f, 0.2f, -0.4f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 0.3f, 0.65f, 0.5f, 0.3f, 0.9f, 0.6f, 0.76f, 1.f, 0.9f, 0.4f, 0.4f, 0.4f, 0.6f, 0.1f, 0.3f});
			set(F_METAL, 2.f, {-6, -0.1f, 0.3f, 0.1f, 0.f, 0.4f, 0.1f, 0.62f, 0.f, 0.2f, -0.4f, 0.2f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 0.3f, 0.6f, 0.5f, 0.3f, 1.f, 0.6f, 0.78f, 0.6f, 0.6f, 0.4f, 1.f, 0.4f, 0.4f, 0.1f, 0.3f});
			set(F_SIMMONS, 2.f, {-6, -0.1f, 0.3f, 0.05f, 0.f, 0.3f, 0.f, 0.66f, 0.2f, 0.2f, -0.3f, 0.2f, 0.3f, 0.2f, 0.f, -0.3f},
			    {6, 0.2f, 0.6f, 0.4f, 0.4f, 0.9f, 0.4f, 0.8f, 1.f, 0.8f, 0.3f, 0.8f, 1.f, 0.8f, 0.1f, 0.3f});
			set(F_DFAM, 2.f, {-6, -0.1f, 0.25f, 0.05f, 0.f, 0.3f, 0.f, 0.66f, 0.f, 0.2f, -0.3f, 0.2f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 0.2f, 0.55f, 0.4f, 0.4f, 0.9f, 0.4f, 0.8f, 1.f, 0.8f, 0.3f, 0.8f, 1.f, 0.6f, 0.1f, 0.3f});
			set(F_SYNCUSS, 2.f, {-6, -0.1f, 0.25f, 0.05f, 0.f, 0.3f, 0.f, 0.66f, 0.f, 0.2f, -0.3f, 0.2f, 0.f, 0.2f, 0.f, -0.3f},
			    {6, 0.2f, 0.55f, 0.4f, 0.4f, 0.9f, 0.4f, 0.8f, 1.f, 0.8f, 0.3f, 0.8f, 1.f, 0.8f, 0.1f, 0.3f});
			set(F_BLIP, 2.f, {-6, -0.1f, 0.15f, 0.1f, 0.f, 0.3f, 0.1f, 0.64f, 0.f, 0.2f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.2f, 0.4f, 0.5f, 0.2f, 0.9f, 0.6f, 0.78f, 1.f, 0.8f, 0.3f, 0.5f, 1.f, 0.5f, 0.1f, 0.4f});
			set(F_CHIRP, 2.f, {-6, -0.1f, 0.15f, 0.05f, 0.f, 0.3f, 0.1f, 0.64f, 0.f, 0.2f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.2f, 0.4f, 0.4f, 0.3f, 0.9f, 0.6f, 0.78f, 1.f, 0.8f, 0.3f, 0.5f, 1.f, 0.5f, 0.1f, 0.4f});
			set(F_GONG, 1.f, {-6, -0.1f, 0.6f, 0.1f, 0.f, 0.3f, 0.1f, 0.64f, 0.f, 0.2f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.2f},
			    {4, 0.1f, 0.85f, 0.5f, 0.2f, 0.9f, 0.5f, 0.78f, 1.f, 0.8f, 0.3f, 0.5f, 1.f, 0.5f, 0.05f, 0.2f});
			set(F_TAIKO, 1.f, {-6, -0.1f, 0.4f, 0.1f, 0.f, 0.3f, 0.f, 0.66f, 0.f, 0.2f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.2f},
			    {4, 0.2f, 0.7f, 0.5f, 0.4f, 0.9f, 0.3f, 0.8f, 1.f, 0.8f, 0.3f, 0.5f, 1.f, 0.5f, 0.05f, 0.2f});
			set(F_MORSING, 1.f, {-6, -0.1f, 0.35f, 0.05f, 0.f, 0.3f, 0.f, 0.64f, 0.f, 0.2f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.2f},
			    {6, 0.2f, 0.6f, 0.4f, 0.3f, 0.9f, 0.4f, 0.78f, 1.f, 0.8f, 0.3f, 0.5f, 1.f, 0.5f, 0.05f, 0.2f});
			set(F_NOISEFX, 2.f, {-12, -0.4f, 0.4f, 0.1f, 0.f, 0.2f, 0.2f, 0.62f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {12, 0.4f, 0.75f, 0.6f, 0.3f, 0.9f, 0.8f, 0.76f, 1.f, 0.8f, 0.5f, 0.5f, 0.5f, 0.5f, 0.1f, 0.4f});
			set(F_DUBSIREN, 2.f, {-6, -0.1f, 0.45f, 0.2f, 0.f, 0.3f, 0.1f, 0.6f, 0.f, 0.3f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {8, 0.2f, 0.75f, 0.6f, 0.3f, 0.9f, 0.6f, 0.74f, 1.f, 0.7f, 0.3f, 0.4f, 0.5f, 0.3f, 0.1f, 0.3f});
			set(F_BINAURAL, 1.f, {-6, -0.1f, 0.55f, 0.1f, 0.f, 0.3f, 0.3f, 0.62f, 0.f, 0.2f, -1.f, 0.f, 0.f, 0.f, 0.f, -0.2f},
			    {6, 0.1f, 0.85f, 0.6f, 0.2f, 0.9f, 0.8f, 0.78f, 1.f, 1.f, 1.f, 0.4f, 1.f, 0.5f, 0.05f, 0.2f});
			set(F_TANPURA, 1.f, {-5, -0.05f, 0.65f, 0.1f, 0.f, 0.3f, 0.3f, 0.62f, 0.2f, 0.4f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.2f},
			    {5, 0.05f, 0.9f, 0.6f, 0.2f, 0.9f, 0.8f, 0.78f, 1.f, 0.9f, 0.3f, 0.3f, 1.f, 0.5f, 0.05f, 0.2f});
			set(F_THUNDER, 1.f, {-6, 0.f, 0.75f, 0.1f, 0.f, 0.3f, 0.3f, 0.66f, 0.f, 0.f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 0.f, 0.95f, 0.5f, 0.3f, 0.9f, 0.8f, 0.8f, 0.3f, 0.6f, 0.3f, 0.3f, 0.6f, 0.3f, 0.05f, 0.3f});
			set(F_RAIN, 1.f, {-6, 0.f, 0.55f, 0.1f, 0.f, 0.3f, 0.3f, 0.62f, 0.2f, 0.f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 0.f, 0.85f, 0.5f, 0.2f, 0.9f, 0.8f, 0.78f, 1.f, 1.f, 0.3f, 0.3f, 0.8f, 0.3f, 0.05f, 0.3f});
			set(F_FIRE, 1.f, {-6, 0.f, 0.55f, 0.1f, 0.f, 0.3f, 0.3f, 0.62f, 0.2f, 0.f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 0.f, 0.85f, 0.5f, 0.2f, 0.9f, 0.8f, 0.78f, 1.f, 1.f, 0.3f, 0.3f, 0.8f, 0.3f, 0.05f, 0.3f});
			set(F_BIRDS, 2.f, {-6, 0.f, 0.6f, 0.2f, 0.f, 0.3f, 0.3f, 0.62f, 0.f, 0.f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {6, 0.f, 0.85f, 0.6f, 0.1f, 0.9f, 0.8f, 0.78f, 1.f, 1.f, 0.3f, 0.3f, 0.6f, 0.3f, 0.05f, 0.3f});
			set(F_MBIRA, 2.f, {-6, -0.05f, 0.4f, 0.1f, 0.f, 0.3f, 0.1f, 0.64f, 0.f, 0.f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {8, 0.05f, 0.75f, 0.6f, 0.2f, 0.9f, 0.6f, 0.8f, 1.f, 1.f, 0.3f, 0.8f, 0.6f, 0.5f, 0.05f, 0.4f});
			set(F_BELLS, 2.f, {-6, -0.05f, 0.55f, 0.1f, 0.f, 0.3f, 0.1f, 0.64f, 0.f, 0.f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.05f, 0.85f, 0.6f, 0.2f, 0.9f, 0.6f, 0.8f, 1.f, 1.f, 0.3f, 0.3f, 0.6f, 0.5f, 0.05f, 0.4f});
			// (point 4) SAMPLE: the knobs of a take (GEN never draws it: padKept)
			set(F_SAMPLE, 1.f, {-12, 0.f, 0.5f, 0.f, 0.f, 0.4f, 0.f, 0.6f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {12, 0.f, 1.f, 0.5f, 0.3f, 1.f, 0.6f, 0.8f, 1.f, 0.f, 1.f, 0.6f, 0.f, 0.f, 0.3f, 0.3f});
			set(F_GAMELAN, 2.f, {-6, -0.05f, 0.5f, 0.1f, 0.f, 0.3f, 0.1f, 0.64f, 0.f, 0.f, -0.3f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {6, 0.05f, 0.85f, 0.6f, 0.2f, 0.9f, 0.6f, 0.8f, 1.f, 1.f, 0.3f, 0.3f, 0.6f, 0.5f, 0.05f, 0.4f});
			// (lot2012 epine2) the seven after SAMPLE: SHAPE over all of 0..1 = the four kinds drawn alike
			//              PITCH SWEEP LEN  SPACE DRIVE TONE SPREAD LEVEL SHAPE RATE CURVE RESO  FM   NOISE CRUSH PAN
			set(F_CLAPS, 1.f, {-4, -0.1f, 0.25f, 0.05f, 0.f, 0.3f, 0.1f, 0.64f, 0.f, 0.2f, -0.6f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {4, 0.1f, 0.5f, 0.35f, 0.15f, 0.8f, 0.5f, 0.8f, 1.f, 0.7f, 0.6f, 0.5f, 0.f, 0.3f, 0.05f, 0.4f});
			set(F_CONGA, 2.f, {-5, -0.05f, 0.25f, 0.05f, 0.f, 0.2f, 0.f, 0.66f, 0.f, 0.2f, -0.6f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {5, 0.3f, 0.5f, 0.3f, 0.2f, 0.8f, 0.3f, 0.8f, 1.f, 0.6f, 0.6f, 0.4f, 0.f, 0.2f, 0.03f, 0.4f});
			set(F_CLAVE, 1.f, {-4, 0.f, 0.2f, 0.05f, 0.f, 0.3f, 0.f, 0.64f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {4, 0.15f, 0.45f, 0.35f, 0.1f, 0.8f, 0.3f, 0.8f, 1.f, 0.6f, 0.5f, 0.6f, 0.6f, 0.2f, 0.03f, 0.4f});
			set(F_STAB, 1.f, {-5, -0.1f, 0.3f, 0.1f, 0.f, 0.3f, 0.1f, 0.62f, 0.f, 0.2f, -0.4f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {5, 0.1f, 0.55f, 0.45f, 0.3f, 0.85f, 0.5f, 0.78f, 1.f, 0.6f, 0.4f, 0.5f, 0.f, 0.2f, 0.05f, 0.3f});
			set(F_BRUSH, 1.f, {-3, 0.f, 0.3f, 0.1f, 0.f, 0.3f, 0.1f, 0.64f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {3, 0.1f, 0.6f, 0.4f, 0.1f, 0.8f, 0.5f, 0.8f, 1.f, 0.6f, 0.5f, 0.4f, 0.f, 0.3f, 0.03f, 0.4f});
			set(F_CYMBAL, 1.f, {-3, 0.f, 0.5f, 0.1f, 0.f, 0.3f, 0.2f, 0.62f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.4f},
			    {3, 0.f, 0.85f, 0.5f, 0.1f, 0.8f, 0.7f, 0.78f, 1.f, 0.6f, 0.5f, 0.4f, 0.f, 0.3f, 0.03f, 0.4f});
			set(F_VINYL, 1.f, {-5, 0.f, 0.45f, 0.05f, 0.f, 0.3f, 0.1f, 0.62f, 0.f, 0.2f, -0.5f, 0.f, 0.f, 0.f, 0.f, -0.3f},
			    {5, 0.f, 0.8f, 0.3f, 0.2f, 0.8f, 0.5f, 0.76f, 1.f, 0.8f, 0.5f, 0.5f, 0.f, 0.5f, 0.1f, 0.3f});
		}
	};
	static const Table t;
	return t.r[fam < 0 ? 0 : (fam >= F_COUNT ? F_COUNT - 1 : fam)];
}

/// (corrlis) In mono the far side comes back over the near one, up to 6 ms late (Voice: SPREAD):
/// half a turn of the pad's note late, the note is gone (a clave, a tom, -8 to -15 dB). GEN and
/// DICE keep it short of that, two and a half times over the pad's own note (where a tom, a
/// blip, a clave start); the noises, the birds, the cymbals and the like, no note that stays, as drawn. The hand's
/// SPREAD goes where it wants.
inline float monoSpread(int fam, float pitch, float spread) {
	if (fam == F_NOISEFX || fam == F_RAIN || fam == F_FIRE || fam == F_THUNDER || fam == F_BIRDS ||
	    fam == F_CLAPS || fam == F_CYMBAL || fam == F_PULSAR || fam == F_ALIEN)
		return spread;
	const float hz = kFamBase[fam] * std::exp2(clampf(pitch, -48.f, 48.f) / 12.f);
	return std::fmin(spread, 0.08f / (0.006f * hz));
}
/// (lot 2412 accord) The 303's Tone 2 is its Tuning (+-5 semitones, the middle = the pad's PITCH): GEN
/// and DICE leave it in the middle, MUTATE where the hand put it (the dice thrown as before).
inline bool tone2Tunes(int fam) { return fam == F_303; }
/// (corr3) Core's key, for the families that hold one clear note: GEN and DICE put them on a
/// note of it, MUTATE moves them from one to the next. The pitch the hand sets stays free.
struct GenKey {
	int root = 0, size = 0;  // size 0: no key, the pitch as drawn
	int semis[16] = {};
};
inline bool tunedFam(int f) { return f == F_STAB || f == F_MBIRA || f == F_BELLS || f == F_GAMELAN || f == F_TANPURA || f == F_PLONK; }
/// PITCH `pitch` of family `fam` on the nearest note of the key.
inline float snapPitch(const GenKey& key, int fam, float pitch) {
	const int base = static_cast<int>(std::lround(69.f + 12.f * std::log2(kFamBase[fam] / 440.f)));
	const int m = static_cast<int>(std::lround(static_cast<float>(base) + pitch));
	for (int i = 0; i <= 24; i++) {
		const int n = m + (i & 1 ? (i + 1) / 2 : -(i / 2));
		const int pc = ((n - key.root) % 12 + 12) % 12;
		for (int k = 0; k < key.size && k < 16; k++)
			if (key.semis[k] % 12 == pc) {
				float p = static_cast<float>(n - base);
				while (p > knob(K_PITCH).max)
					p -= 12.f;
				while (p < knob(K_PITCH).min)
					p += 12.f;
				return p;
			}
	}
	return pitch;
}
inline void snapLayer(Sound& s, const GenKey& key) {
	if (s.layer.on && tunedFam(s.layer.fam))
		s.layer.trans = clampTrans(snapPitch(key, s.layer.fam, s.k[K_PITCH] + s.layer.trans) - s.k[K_PITCH]);
}
/// A pad just drawn, on the key (no SWEEP: it would only reach its note at the end).
inline void tunePad(Sound& s, const GenKey* key) {
	if (!key || key->size <= 0 || !s.on)
		return;
	if (tunedFam(s.fam)) {
		s.k[K_PITCH] = snapPitch(*key, s.fam, s.k[K_PITCH]);
		s.k[K_SWEEP] = 0.f;
	}
	if (s.layer.on && tunedFam(s.layer.fam))
		s.layer.k[K_SWEEP] = 0.f;
	snapLayer(s, *key);
}
/// One take of family `fam` in style `st`, column `col` (the pitch climbs with it).
inline void drawSound(Sound& s, int fam, int st, int col, Rng& r) {
	const Recipe& rc = recipe(fam);
	const StyleDef& sd = style(st);
	s.on = true;
	s.fam = static_cast<uint8_t>(fam);
	s.seed = r.next() | 1u;
	s.still();  // (lot 16) another sound: nothing drawn on it, nothing that moves it, no effect
	for (int k = 0; k < K_BASE; k++)
		s.k[k] = rc.lo[k] + (rc.hi[k] - rc.lo[k]) * r.uni();
	// The row leans up from left to right, each pad free around it.
	float mid = 0.5f * (rc.lo[K_PITCH] + rc.hi[K_PITCH]);
	s.k[K_PITCH] = mid + sd.pitch + 0.6f * rc.pitchStep * (static_cast<float>(col) - 3.5f) + r.bi() * 2.f * rc.pitchStep;
	s.k[K_PITCH] = std::round(s.k[K_PITCH] * 2.f) * 0.5f;
	s.k[K_LENGTH] += sd.length;
	s.k[K_DRIVE] += sd.drive * r.uni();
	s.k[K_SPACE] += sd.space * (0.5f + 0.5f * r.uni());
	s.k[K_TONE] += sd.tone;
	s.k[K_CRUSH] += sd.crush * r.uni() * (r.chance(0.5f) ? 1.f : 0.f);
	s.k[K_SPREAD] += sd.spread * r.uni();
	// (lot 0412) A character of its own: short and dry, long and far, bright,
	// dark, the sweep the other way, or as drawn.
	switch (r.in(0, 5)) {
		case 0: s.k[K_LENGTH] -= 0.12f; s.k[K_SPACE] *= 0.4f; break;
		case 1: s.k[K_LENGTH] += 0.12f; s.k[K_SPACE] += 0.15f; break;
		case 2: s.k[K_TONE] += 0.2f; s.k[K_RESO] += 0.15f; break;
		case 3: s.k[K_TONE] -= 0.2f; s.k[K_DRIVE] += 0.1f; break;
		case 4: s.k[K_SWEEP] = -s.k[K_SWEEP]; break;
		default: break;
	}
	if (tone2Tunes(fam))
		s.k[K_FM] = 0.5f;
	for (int k = 0; k < K_BASE; k++)
		s.k[k] = clampKnob(k, s.k[k]);
	s.k[K_SPREAD] = monoSpread(fam, s.k[K_PITCH], s.k[K_SPREAD]);
}

/// (lot 0412) A pad GEN and DICE leave alone besides the locked ones (a
/// sample taken from another machine: point 4).
inline bool padKept(const Sound& s) { return s.on && s.fam == F_SAMPLE; }
/// (lot 0412) The second layer GEN puts on a pad, with the style's chance: a
/// tail of another role (an impact's texture, a laser's rise...), longer, a
/// little later, an octave or a fifth away.
constexpr uint8_t kTailRole[R_COUNT] = {R_TEXTURE, R_RISE, R_LASER, R_BUBBLE, R_TEXTURE, R_VOICE, R_BUBBLE, R_RISE};
inline void genLayer(Sound& s, int st, int row, Rng& r) {
	Layer& L = s.layer;
	L = Layer();
	if (!r.chance(styleRoles(st).layer))
		return;
	// (lot 0812C) a family of the tail's role the style plays (famWeight), not the pad's own
	const RolePool& pool = rolePool(kTailRole[rowRole(st, row)]);
	int fam = pickFamily(pool, st, r, s.fam);
	Sound t;
	drawSound(t, fam, st, 4, r);
	L.on = true;
	L.fam = static_cast<uint8_t>(fam);
	L.seed = t.seed;
	for (int k = 0; k < K_BASE; k++)
		L.k[k] = t.k[k];
	L.k[K_LENGTH] = clampKnob(K_LENGTH, std::fmax(L.k[K_LENGTH], s.k[K_LENGTH]) + 0.1f);
	static const float kTrans[6] = {0.f, 0.f, 12.f, -12.f, 7.f, -5.f};
	L.trans = kTrans[r.in(0, 5)];
	L.k[K_SPREAD] = monoSpread(fam, clampKnob(K_PITCH, s.k[K_PITCH] + L.trans), t.k[K_SPREAD]);
	L.mix = 0.35f + 0.45f * r.uni();
	L.delay = clampDelay(r.chance(0.5f) ? 0.f : 0.01f + (0.04f + 0.2f * style(st).space) * r.uni());
}

/// (corrfiltres, M1) The pad's filter MODEL a GEN draws, one time in three: a model of the
/// style's list, dice of its own. TONE is its cutoff (50 x 2^(8.6 t), 730 Hz at 0.45): a
/// pad darker than that keeps ORIG, an impact a low-pass alone (its body stays).
inline void padFilterTake(Sound& s, int st, int row, core::genfilter::Dice& d) {
	namespace gf = core::genfilter;
	const bool impact = rowRole(st, row) == R_IMPACT;
	const gf::Pick p = gf::pick(gf::tasteOf(kGenNames[st < 0 || st >= GS_COUNT ? 0 : st]), d, !impact, false);
	if (gf::highModel(p.model) && s.k[K_TONE] > 0.6f)
		return;  // over 2 kHz: nothing left
	s.model = static_cast<uint8_t>(p.model);
	s.k[K_RESO] = std::fmin(s.k[K_RESO], gf::resoTop(p.model));
}
inline void genPadFilter(Sound& s, int st, int row, uint32_t seed) {
	s.model = 0;
	s.fenv = 0.f;  // (corr3) the ENV of the pad before goes with its model
	core::genfilter::Dice d(seed ^ 0x50414446u);
	if (d.chance(0.33f) && s.k[K_TONE] >= 0.45f)
		padFilterTake(s, st, row, d);
	// (29/12) A model that moves with the hit, half of the time (dice of its own).
	core::genfilter::Dice e(seed ^ 0x53484150u);
	if (s.model && e.chance(0.5f)) {
		float* v = s.shape.v;
		v[core::shape::SH_FAMT] = e.chance(0.7f) ? e.range(0.15f, 0.5f) : -e.range(0.1f, 0.3f);
		v[core::shape::SH_FATK] = e.chance(0.3f) ? e.range(0.05f, 0.35f) : 0.f;
		v[core::shape::SH_FDEC] = e.range(0.15f, 0.6f);
	}
}

/// (lot 2512, machines) The BURST a GEN draws, dice of its own: lasers that fall in steps,
/// squelches and bubbles that bounce, drums that roll, now and then a voice that stammers.
/// Never on a long sound, a rise or a texture; the slow styles draw it less, and slower.
inline void padBurstTake(Sound& s, int st, core::genfilter::Dice& d) {
	const bool slow = st == GS_PSYCHILL || st == GS_DUB || st == GS_AMBIENT || st == GS_DOWNTMPO || st == GS_CLASSIC;
	auto in = [&d](int lo, int hi) { return lo + d.below(hi - lo + 1); };
	static constexpr int8_t kN[6] = {3, 4, 4, 6, 8, 12};
	static constexpr int8_t kClimb[8] = {0, 0, 1, -1, -2, 3, 7, -5};
	Burst& b = s.burst;
	b.n = static_cast<int8_t>(d.chance(0.3f) ? -kN[in(0, 5)] : kN[in(0, 5)]);
	b.gap = static_cast<int8_t>(slow ? in(1, 4) : in(2, 6));
	b.climb = kClimb[in(0, 7)];
	b.accel = static_cast<int8_t>(d.chance(0.5f) ? 0 : 5 * in(2, 6) * (d.chance(0.25f) ? -1 : 1));
	b.clamp();
}
inline void genPadBurst(Sound& s, int st, int row, uint32_t seed) {
	static constexpr float kOdds[R_COUNT] = {0.04f, 0.3f, 0.2f, 0.25f, 0.12f, 0.f, 0.22f, 0.f};
	s.burst = Burst();
	core::genfilter::Dice d(seed ^ 0x42555253u);
	const bool slow = st == GS_PSYCHILL || st == GS_DUB || st == GS_AMBIENT || st == GS_DOWNTMPO || st == GS_CLASSIC;
	if (d.chance(kOdds[rowRole(st, row)] * (slow ? 0.6f : 1.f)) && s.k[K_LENGTH] < 0.6f)
		padBurstTake(s, st, d);
}

/// GEN: the pads (not the locked ones) in style `st` with dice `seed`. Each
/// row keeps its role; each pad draws a family of it and its own recipe.
inline void genKit(Kit& kit, int st, uint32_t seed, const GenKey* key = nullptr) {
	for (int row = 0; row < kRows; row++) {
		uint8_t fams[kCols];
		rowFamilies(st, row, seed, fams);
		for (int col = 0; col < kCols; col++) {
			Sound& s = kit.pad[padOf(row, col)];
			Rng r(hash32(seed ^ hash32(static_cast<uint32_t>(row * 131 + col * 7 + 1))));
			if (s.lock || padKept(s))
				continue;
			drawSound(s, fams[col], st, col, r);
			genLayer(s, st, row, r);
			tunePad(s, key);  // (corr3)
			genPadFilter(s, st, row, r.next());
			genPadBurst(s, st, row, seed ^ hash32(static_cast<uint32_t>(padOf(row, col)) + 0x4275u));
		}
	}
}
/// (corr rythme, C6, E11) WHERE EACH STYLE PUTS ITS HITS (GRAINE's oneGrid,
/// FORET's grids): a weight a step (0-9, '.' never), the lanes, the echo of
/// dub, the braids of three of the tribe. Before, every style drew its steps
/// alike (anywhere, 60 % off the beat): 112 pairs of styles of 171 could not be
/// told apart (PSY and TRIBE among them). Psy and full-on on the offbeats and
/// the bar's end, dub on the 3 and in echo, tribe in braids of 3, ambient almost
/// nothing. By style number: a style added at the end of GenStyle gets a line
/// at the end here (static_assert).
struct SeqDef {
	const char* grid;  // 16 weights
	uint8_t lanesLo, lanesHi;
	uint8_t echo;      // dub: each hit again 3 and 6 steps on, softer
	uint8_t braid;     // tribe: the lanes in braids of 3 steps, one step apart
};
inline const SeqDef& seqDef(int st) {
	static const SeqDef d[] = {
		{"..5...5...5..797", 2, 3, 0, 0},  // PSY: the offbeats, the bar's end
		{".3..3.5..3..3.75", 2, 3, 0, 0},  // FOREST: rolling, sparse
		{".5.5.5.5.5.5.797", 2, 4, 0, 0},  // DARKPSY: every off sixteenth
		{"5.......3.....5.", 1, 2, 0, 0},  // PSYCHILL: few, open
		{"........9.......", 2, 2, 1, 0},  // DUB: the 3, then its echo
		{"..6.2.6.2.6.2.66", 2, 3, 0, 0},  // TEKNO: the offbeats, a ghost between
		{"..7...7...7..999", 2, 3, 0, 0},  // FULL-ON: the offbeats, the end hammered
		{"..6..36...6..36.", 2, 3, 0, 0},  // GOA: the offbeat and its answer
		{".5.5.5.5.5.5.5.5", 2, 4, 0, 0},  // HI-TECH: every off sixteenth
		{"9.......5.......", 2, 2, 0, 0},  // AMBIENT: two lanes, one or two hits each ((corr rythme, second pass) 1-2 lanes: a sub lane alone, -22.9 LUFS on draw 3, held by its crests)
		{"....6.......6..3", 1, 2, 0, 0},  // DOWNTMPO: the backbeats
		{"6..6..6...6.6...", 2, 3, 0, 0},  // INDUS: broken
		{"5.5.5.5.5.5.5.55", 2, 4, 0, 0},  // MENTAL: busy
		{"5555555555555555", 3, 4, 0, 0},  // ACIDCORE: the densest
		{"..4.......4....6", 1, 2, 0, 0},  // TECHNO: few, dry
		{"9..9..9..9..9..9", 2, 3, 0, 1},  // TRIBE: braids of 3
		{"7.7.7.7.7.7.7.77", 2, 4, 0, 0},  // HARDCORE
		{"6.......4.......", 1, 2, 0, 0},  // PROG: few, long
		{"4444444444444444", 2, 4, 0, 0},  // FREE: anywhere
		{"7..5..6.3.6..55.", 2, 3, 0, 0},  // (corr2 rythme, R11) FUNK: the one, the syncopated sixteenths
		{"9.....7.8.3...5.", 2, 3, 0, 0},  // DNB: two-step: the one, the "and" of 2, the 3 (174)
		{"7...5.37...5.37.", 1, 2, 0, 0},  // JAZZ: the ride's ding ding-a ding, few lanes
		{"..7...7...7...7.", 2, 3, 0, 0},  // (lot2012 recolte2) HOUSE: its first grid (genSeq draws one of four)
		{"..8...8...8...8.", 2, 3, 0, 0},  // (lot2012 recolte2) DISCO: its first grid (genSeq draws one of four)
		{"7..57..57..57..5", 1, 3, 0, 0},  // (lot2012 recolte2) SWING: its first grid (genSeq draws one of four)
		{"9...............", 1, 2, 0, 0},  // (lot2012 recolte2) CLASSIC: its first grid (genSeq draws one of four)
		{"8..8..8...8.8...", 2, 4, 0, 0},  // (lot2012 recolte2) LATIN: its first grid (genSeq draws one of four)
		{"8.6.8..68.6.8..6", 2, 4, 0, 0},  // (lot2012 recolte2) AFRO: its first grid (genSeq draws one of four)
		{"8.....6.8.4...6.", 2, 3, 0, 0},  // (lot2012 epine2) BREAKS: its first grid (genSeq draws one of four)
		{"..7...7...7...7.", 2, 3, 0, 0},  // (lot2012 epine2) TRANCE: its first grid (genSeq draws one of four)
	};
	static_assert(sizeof(d) / sizeof(d[0]) == GS_COUNT, "a sequence line for each style");
	return d[st < 0 ? 0 : (st >= GS_COUNT ? GS_COUNT - 1 : st)];
}
/// (lot2012 recolte2) The styles added at the end have four grids each: GEN
/// draws one by its seed (the styles of before: their one grid, as before).
inline const char* seqGrid(int st, uint32_t seed) {
	static const char* const g[GS_COUNT - GS_HOUSE][4] = {
		{"..7...7...7...7.", "....8.......8...", "..7.4.7...7.4.76", "6.3.6.3.6.3.6.3."},  // HOUSE
		{"..8...8...8...8.", "....7..5....7.5.", "..6.6.6...6.6.66", "9.....5.9...5..7"},  // DISCO
		{"7..57..57..57..5", "....8..5....8..5", "9..4..6.9..4..6.", "5..35..35..35..3"},  // SWING
		{"9...............", "9.......6.......", "9...4...6...4...", "9..........5.7.9"},  // CLASSIC
		{"8..8..8...8.8...", "8..8...8..8.8...", "..6.5.6...6.5.66", "7.7.77.7.7.77.7."},  // LATIN
		{"8.6.8..68.6.8..6", "..7..7..7..7..7.", "9..5..7.9..5..7.", "6.6.8.6.6.6.8.6."},  // AFRO
		{"8.....6.8.4...6.", "..5.8..5..5.8.5.", "9.3...7.3.9...7.", "....9.......9.5."},  // (lot2012 epine2) BREAKS: the amen's kicks, the snare's 2 and 4
		{"..7...7...7...7.", "..6.4.6...6.4.67", "9...............", "....5.......5.89"},  // TRANCE: the offbeats, the bar's end, the crash on the one
	};
	// (lot2012 styles3) The five sparse styles drew on one line of one to three places
	// (DUB: 21 % of the draws different): six lines each, the first the one of before.
	constexpr int kSparse = 6;
	static const char* const dub[kSparse] = {"........9.......", "..5...4...5.....", "....9.......4...", "......7...4.....", "..........8...4.", "...5..5..5......"};
	static const char* const ambient[kSparse] = {"9.......5.......", "9.....4.....3...", "9...........4...", "....5.......5...", "9...3...4...3...", "9.........5....."};
	// PROG: the one and the half bar, long; DOWNTMPO: the backbeats and a pickup; TECHNO: off the beats
	static const char* const prog[kSparse] = {"6.......4.......", "6.....4.4.......", "6.......4.....4.", "6..4....5.......", "5.......5..4....", "6.......4......5"};
	static const char* const downtempo[kSparse] = {"....6.......6..3", "....6.....4.6...", "..3.6.......6...", "....6..3....6...", "....6.......6.4.", "....7...3...5..."};
	static const char* const techno[kSparse] = {"..4.......4....6", "..5...5...5...5.", "..5......5.5....", "...5..5......5..", "......5...5....5", ".....5....5..5.."};
	const uint32_t line = hash32(seed ^ 0x6A1Du) % static_cast<uint32_t>(kSparse);
	switch (st) {
		case GS_DUB: return dub[line];
		case GS_AMBIENT: return ambient[line];
		case GS_PROG: return prog[line];
		case GS_DOWNTMPO: return downtempo[line];
		case GS_TECHNO: return techno[line];
		default: break;
	}
	if (st < GS_HOUSE || st >= GS_COUNT)
		return seqDef(st).grid;
	return g[st - GS_HOUSE][hash32(seed ^ 0x6A1Du) % 4u];
}
/// A step of `grid` drawn by its weights, not one of `taken` (-1: none left).
/// (lot2012 mesure2) Over `n` steps (a bar of the rack's meter).
inline int gridStep(const char* grid, const bool* taken, Rng& r, int n = kSteps) {
	int sum = 0;
	for (int i = 0; i < n; i++)
		if (!taken[i] && grid[i] >= '1' && grid[i] <= '9')
			sum += grid[i] - '0';
	if (sum <= 0)
		return -1;
	int x = r.in(0, sum - 1);
	for (int i = 0; i < n; i++)
		if (!taken[i] && grid[i] >= '1' && grid[i] <= '9') {
			x -= grid[i] - '0';
			if (x < 0)
				return i;
		}
	return -1;
}
/// (lot2012 epine64) The bars GEN writes into a sequence of `len` steps, bars of `n`:
/// one (as before) under two bars; else as many whole bars as it holds, at most kStepsMax
/// (64 steps of 4/4: 4; 32: 2; 48: 3; 12/8: 2 at most).
inline int genBars(int len, int n) {
	if (n <= 0 || len < 2 * n)
		return 1;
	const int b = len / n, most = kStepsMax / n;
	return b < most ? b : most;
}
/// (lot2012 epine64) A phrase of `bars` bars from the bar GEN drew (steps 0..n-1), FORET's
/// way (Gen.hpp, lot 2012 sforet): every bar a copy of it; the second bar of each pair
/// answers (in each lane a hit moved on the style's grid now and then, one added softly);
/// the last bar of each phrase (of 4 bars when they are 4 or 8, else of 2) ends it on its
/// last beat: a roll of the lane (rising), a ratchet, or a break (the lanes quiet, the
/// lowest row kept, two hits of the lane). Its own dice: the first bar is the one of before.
inline void phraseSeq(Seq& q, const char* grid, int n, int bars, uint32_t seed, int meter) {
	for (int b = 1; b < bars; b++)
		for (int row = 0; row < kRows; row++)
			for (int s = 0; s < n; s++)
				q.copyStep(row, b * n + s, q, s);
	q.len = static_cast<uint8_t>(bars * n);
	auto put = [&q](int row, int at, int8_t cell, int vel, int ratch) {
		q.clearExtras(row, at);
		q.cell[row][at] = cell;
		q.vel[row][at] = static_cast<uint8_t>(vel < 1 ? 1 : (vel > 127 ? 127 : vel));
		q.cond[row][at] = q.drop[row][at] = 0;
		q.ratch[row][at] = static_cast<uint8_t>(ratch);
	};
	// The answers: bars 2, 4...
	for (int b = 1; b < bars; b += 2) {
		Rng v(hash32(seed ^ (0xA45u + 977u * static_cast<uint32_t>(b))));
		const int o = b * n;
		for (int row = 0; row < kRows; row++) {
			bool taken[kStepsMax] = {};
			int hits = 0;
			for (int s = 0; s < n; s++)
				hits += (taken[s] = q.cell[row][o + s] != 0) ? 1 : 0;
			if (!hits)
				continue;
			if (v.chance(0.55f)) {  // a hit moved (never the one on the bar line)
				int k = v.in(0, hits - 1), from = -1;
				for (int s = 0; s < n && from < 0; s++)
					if (taken[s] && k-- == 0)
						from = s;
				const int to = from > 0 ? gridStep(grid, taken, v, n) : -1;
				if (to >= 0) {
					q.copyStep(row, o + to, q, o + from);
					q.cell[row][o + from] = 0;
					q.clearExtras(row, o + from);
					taken[from] = false;
					taken[to] = true;
				}
			}
			if (v.chance(0.35f)) {  // a soft hit added, the lane's pad
				const int to = gridStep(grid, taken, v, n);
				int8_t pad = 0;
				for (int s = 0; s < n && !pad; s++)
					pad = q.cell[row][o + s];
				if (to >= 0 && pad)
					put(row, o + to, pad, 45 + v.in(0, 25), 0);
			}
		}
	}
	// The end of each phrase: its last beat.
	const int phrase = bars % 4 == 0 ? 4 : 2;
	const int lb = barmap::lastBeat(meter);
	for (int b = phrase - 1; b < bars; b += phrase) {
		Rng f(hash32(seed ^ (0xF111u + 131u * static_cast<uint32_t>(b))));
		const int kind = f.in(0, 2);
		const int o = b * n;
		int lane = -1, count = 0;  // a lane that plays, another than the lowest when there is one
		for (int row = kRows - 1; row >= 0; row--) {
			bool any = false;
			for (int s = 0; s < n && !any; s++)
				any = q.cell[row][o + s] != 0;
			if (any && (row > 0 || lane < 0) && f.in(0, count++) == 0)
				lane = row;
		}
		if (lane < 0)
			continue;
		int8_t pad = 0;
		for (int s = n - 1; s >= 0 && !pad; s--)
			pad = q.cell[lane][o + s];
		auto sub = [&](int k) { return o + barmap::beatSub(meter, lb, k); };
		if (kind == 0) {  // a roll, rising
			for (int k = 0; k < 4; k++)
				put(lane, sub(k), pad, 64 + 18 * k, 0);
		}
		else if (kind == 1) {  // a ratchet: x2 then x3
			put(lane, sub(2), pad, 92, 1);
			put(lane, sub(3), pad, 112, 2);
		}
		else {  // a break: the last beat quiet but the lowest row, two hits of the lane
			for (int row = 1; row < kRows; row++)
				for (int s = o + lb; s < o + n; s++)
					if (q.cell[row][s]) {
						q.cell[row][s] = 0;
						q.clearExtras(row, s);
					}
			put(lane, sub(2), pad, 120, 0);
			put(lane, sub(3), pad, 100, 0);
		}
	}
}
/// GEN of the sequence: a few lanes, sparse hits where the style puts them
/// (seqDef); the impact on the one.
/// (lot2012 mesure2) A bar of the rack's meter `meter` (core::meter::Id): the style's
/// grid read by the role of each step (barmap::col44: the beats, the off-beats, the
/// triplet eighths of a beat of 6); the braid of the tribe and the echo of dub in it.
/// 4/4: the sixteen steps of before, the same dice.
inline void genSeq(Seq& q, int st, uint32_t seed, int meter = 0) {
	const StyleDef& sd = style(st);
	const SeqDef& g = seqDef(st);
	const char* const grid16 = seqGrid(st, seed);  // (lot2012 recolte2) one of four for the new styles
	const int n = barmap::steps(meter);
	char mgrid[kStepsMax + 1];
	for (int i = 0; i < n; i++) {
		const int c = barmap::col44(meter, i);
		mgrid[i] = c < 0 ? '.' : grid16[c];
	}
	mgrid[n] = 0;
	// (an2212) A grid whose only places are on a beat the meter leaves out (DUB: beat 3, in
	// 3/4, 6/8, 7/8) gave no hit at all: its first place goes to the beat nearest the same
	// point of the bar.
	bool place = false;
	for (int i = 0; i < n; i++)
		place = place || (mgrid[i] >= '1' && mgrid[i] <= '9');
	for (int c = 0; c < 16 && !place; c++)
		if (grid16[c] >= '1' && grid16[c] <= '9') {
			int best = 0;
			for (int i = 1; i < n; i++)
				if (barmap::isBeat(meter, i) && std::abs(16 * i - n * c) < std::abs(16 * best - n * c))
					best = i;
			mgrid[best] = grid16[c];
			place = true;
		}
	const char* const grid = mgrid;
	Rng r(hash32(seed + 0x5E9u));
	const int bars = genBars(q.steps(), n);  // (lot2012 epine64) as many bars as the sequence holds (1, 2 or 4)
	q.clear();
	q.len = static_cast<uint8_t>(n);
	const int lanes = g.lanesLo + r.in(0, g.lanesHi - g.lanesLo);
	for (int k = 0; k < lanes; k++) {
		int row = r.in(0, kRows - 1);
		int hits = 1 + static_cast<int>(sd.density * r.range(0.3f, 1.f));
		const int8_t cell = static_cast<int8_t>(1 + r.in(0, kCols - 1));
		bool taken[kStepsMax] = {};
		for (int i = 0; i < n; i++)
			taken[i] = q.cell[row][i] != 0;
		for (int h = 0; h < hits; h++) {
			int step;
			if (row == 0 && h == 0)
				step = 0;  // the lowest row (an impact in most styles): on the one
			else if (g.braid)
				step = (k + 3 * h) % n;  // the braid: every 3 steps, the lanes a step apart
			else
				step = gridStep(grid, taken, r, n);
			if (step < 0)
				break;
			taken[step] = true;
			q.cell[row][step] = r.chance(0.7f) ? cell : static_cast<int8_t>(1 + r.in(0, kCols - 1));
			q.vel[row][step] = static_cast<uint8_t>(r.in(70, 120));
			if (g.echo)
				for (int e = 1; e <= 2; e++) {
					const int at = step + 3 * e;
					if (at < n && !q.cell[row][at]) {
						q.cell[row][at] = q.cell[row][step];
						q.vel[row][at] = static_cast<uint8_t>(q.vel[row][step] * (e == 1 ? 0.6f : 0.35f));
						taken[at] = true;
					}
				}
		}
	}
	if (bars > 1)
		phraseSeq(q, grid, n, bars, seed, meter);
}
/// (lot 30) The law of a new machine (Surface::drawLaw 1): genSeq(), drawn again while its first bar holds
/// one hit alone (three draws of ten in PSYCHILL and DOWNTMPO, four in CLASSIC: a sound a bar, no line).
/// `seed` alone decides, as before.
inline void genSeqFull(Seq& q, int st, uint32_t seed, int meter = 0) {
	const uint8_t len = q.len;
	for (int t = 0; t < 8; t++) {
		q.len = len;
		genSeq(q, st, seed, meter);
		int hits = 0;
		for (int row = 0; row < kRows; row++)
			for (int s = 0; s < barmap::steps(meter); s++)
				hits += q.cell[row][s] != 0;
		if (hits > 1)
			return;
		seed = hash32(seed + 0x1B17u);
	}
}
/// (lot 30) What GEN, DICE or MUTATE just drew must be heard (drawLaw 1; one pad of 250 was not, under -40 LUFS,
/// and a sequence on that pad was a silent GEN): a band-pass left above every partial of the sound, a low-pass
/// under all of a cymbal's, take their MODEL off; a GLITCH whose first fragment is a gap as long as its LENGTH
/// takes the next dice. `was`: the pad before, left alone when nothing of this changed.
inline void padHeard(Sound& s, const Sound* was = nullptr) {
	namespace gf = core::genfilter;
	if (!s.on || s.lock || padKept(s))
		return;
	if (was && was->fam == s.fam && was->model == s.model && was->seed == s.seed && was->k[K_TONE] == s.k[K_TONE] && was->k[K_LENGTH] == s.k[K_LENGTH])
		return;
	const bool band = s.model == core::OF_BANDPASS || s.model == core::OF_BP12;
	const bool bright = s.fam == F_CYMBAL || s.fam == F_CLAPS || s.fam == F_CLAVE || s.fam == F_BRUSH || s.fam == F_NOISEFX || s.fam == F_VINYL;
	if (s.model && ((band && s.k[K_TONE] > 0.62f) || (gf::highModel(s.model) && s.k[K_TONE] > 0.66f)
	                || (bright && !gf::thinModel(s.model) && !gf::combModel(s.model) && s.k[K_TONE] < 0.66f)))
		s.model = 0;
	if (s.fam == F_GLITCH && s.k[K_LENGTH] < 0.6f)
		for (int t = 0; t < 8; t++) {
			Rng first(hash32(s.seed + 0x68E31DA4u));  // the voice's own dice (Sounds.hpp, strike)
			first.uni();
			if (first.uni() < 0.85f)
				break;
			s.seed = hash32(s.seed + 0x9E3779B9u) | 1u;
		}
}
/// (lot 1212 styles) LIBERTE on the sequence GEN wrote (core/Liberty.hpp):
/// in each row that plays, the hits broken (dropped, added: the row's pad
/// before it; moved), a hit on another pad of its row now and then, the
/// velocities pulled. An empty row stays empty. 0: nothing drawn.
inline void libertySeq(Seq& q, uint32_t seed, float amt) {
	core::Liberty L(amt, seed ^ 0xE919u);
	if (!L.on())
		return;
	const int n = q.steps();  // (lot2012 mesure2) the sequence's own length (16 as before)
	for (int row = 0; row < kRows; row++) {
		bool on[kStepsMax] = {};
		int hits = 0;
		for (int i = 0; i < n; i++)
			hits += (on[i] = q.cell[row][i] != 0) ? 1 : 0;
		if (!hits)
			continue;
		L.rhythm(on, n, [&](int from, int to) {
			if (to < 0) {
				q.cell[row][from] = 0;
			} else if (from < 0) {
				int k = to;
				for (int m = 0; m < n && !q.cell[row][k]; m++)
					k = (k + n - 1) % n;
				q.cell[row][to] = q.cell[row][k] ? q.cell[row][k] : 1;
				q.vel[row][to] = q.vel[row][k] ? q.vel[row][k] : 90;
			} else {
				// (lot2012 recolte2, restes3) its COND, PROB, RATCH, MICRO and locks move with it
				q.copyStep(row, to, q, from);
				q.cell[row][from] = 0;
				q.clearExtras(row, from);
			}
		});
		for (int i = 0; i < n; i++) {
			if (!q.cell[row][i])
				continue;
			q.cell[row][i] = static_cast<int8_t>(1 + L.pick(q.cell[row][i] - 1, kCols));
			q.vel[row][i] = static_cast<uint8_t>(L.pull(static_cast<float>(q.vel[row][i]), 40.f, 127.f));
		}
	}
}
/// MUTATE pad `s` by `amount` (0..1). (lot 0812, A17) A SAMPLE pad is left
/// alone, as GEN and DICE leave it (padKept): its take, START and SLICES stay.
inline void mutateSound(Sound& s, float amount, Rng& r, const GenKey* key = nullptr) {
	if (!s.on || s.lock || padKept(s))
		return;
	const float pitchWas = s.k[K_PITCH], sweepWas = s.k[K_SWEEP], sweepWasB = s.layer.k[K_SWEEP];
	const float resoWas = s.k[K_RESO], fmWas = s.k[K_FM], fmWasB = s.layer.k[K_FM];
	for (int k = 0; k < K_BASE; k++) {
		const KnobDef& d = knob(k);
		float span = d.max - d.min;
		if (r.chance(0.6f))
			s.k[k] = clampKnob(k, s.k[k] + r.bi() * amount * 0.3f * span);
	}
	s.k[K_RESO] = core::genfilter::drawnReso(s.model, resoWas, s.k[K_RESO]);  // (corrfiltres)
	if (tone2Tunes(s.fam))
		s.k[K_FM] = fmWas;
	if (r.chance(0.3f * amount + 0.1f))
		s.seed = r.next() | 1u;
	// (lot 0412) layer B: its mix and a few knobs move, bounded.
	if (s.layer.on) {
		s.layer.mix = clampMix(s.layer.mix + r.bi() * amount * 0.2f);
		for (int k = 0; k < K_BASE; k++)
			if (r.chance(0.3f))
				s.layer.k[k] = clampKnob(k, s.layer.k[k] + r.bi() * amount * 0.2f * (knob(k).max - knob(k).min));
		if (tone2Tunes(s.layer.fam))
			s.layer.k[K_FM] = fmWasB;
	}
	if (key && key->size > 0) {  // (corr3) the melodic ones stay on the key
		if (tunedFam(s.fam)) {
			s.k[K_SWEEP] = sweepWas;
			if (s.k[K_PITCH] != pitchWas)
				s.k[K_PITCH] = snapPitch(*key, s.fam, s.k[K_PITCH]);
		}
		if (s.layer.on && tunedFam(s.layer.fam)) {
			s.layer.k[K_SWEEP] = sweepWasB;
			if (s.k[K_PITCH] != pitchWas)
				snapLayer(s, *key);
		}
	}
}
/// (corrfiltres, M1) MUTATE's: the MODEL of pad `pad` changes now and then (style `st`).
inline void mutatePadFilter(Sound& s, int pad, int st, float amount, uint32_t seed) {
	core::genfilter::Dice d(seed ^ (0x50414D00u + static_cast<uint32_t>(pad)));
	if (s.on && !s.lock && !padKept(s) && core::genfilter::mutates(d, s.model != 0, amount) && s.k[K_TONE] >= 0.45f)
		padFilterTake(s, st, rowOf(pad), d);
	if (s.on && !s.lock && !padKept(s))  // (29/12) what is on moves
		core::shape::mutate(s.shape, amount, [&] { return d.range(0.f, 1.f); });
}
/// (lot 2512, machines) MUTATE's BURST: one that plays changes a little, a few come or go.
inline void mutatePadBurst(Sound& s, int pad, int st, float amount, uint32_t seed) {
	core::genfilter::Dice d(seed ^ (0x42550000u + static_cast<uint32_t>(pad) * 257u));
	if (!s.on || s.lock || padKept(s))
		return;
	if (s.burst.n == 0) {
		if (d.chance(0.06f * amount))
			genPadBurst(s, st, rowOf(pad), seed ^ static_cast<uint32_t>(pad));
		return;
	}
	if (d.chance(0.1f * amount))
		s.burst = Burst();
	else if (d.chance(0.6f * amount)) {
		Burst was = s.burst;
		padBurstTake(s, st, d);
		if (d.chance(0.5f))
			s.burst.n = was.n;
		else
			s.burst.gap = was.gap, s.burst.climb = was.climb;
	}
}
inline void mutateKit(Kit& kit, float amount, uint32_t seed, int st = -1, const GenKey* key = nullptr) {
	Rng r(hash32(seed + 0x1D2Eu));
	for (Sound& s : kit.pad)
		mutateSound(s, amount, r, key);
	for (int p = 0; p < kPads && st >= 0; p++) {
		mutatePadFilter(kit.pad[p], p, st, amount, seed);
		mutatePadBurst(kit.pad[p], p, st, amount, seed);
	}
}
/// DICE: pad `pad` drawn again in one of the families of its row's role.
inline void dicePad(Kit& kit, int pad, int st, uint32_t seed, const GenKey* key = nullptr) {
	Sound& s = kit.pad[pad < 0 ? 0 : (pad >= kPads ? kPads - 1 : pad)];
	if (s.lock || padKept(s))
		return;
	Rng r(hash32(seed + 0xD1CEu));
	const RolePool& pool = rolePool(rowRole(st, rowOf(pad)));
	int fam = pickFamily(pool, st, r);  // (lot 0812C) by the style's weights
	drawSound(s, fam, st, colOf(pad), r);
	genLayer(s, st, rowOf(pad), r);
	tunePad(s, key);  // (corr3)
	genPadFilter(s, st, rowOf(pad), r.next());
	genPadBurst(s, st, rowOf(pad), seed ^ 0x4275u);
}

// --- (lot 16) LIFE and SERIES --------------------------------------------------------------------
// LIFE: how many of the sounds GEN draws get a line along them, a mover, an effect of their own.
// SERIES: how the sounds go together. Both at rest (0, FREE): the kits of before, to the pad.

inline bool slowStyle(int st) { return st == GS_PSYCHILL || st == GS_DUB || st == GS_AMBIENT || st == GS_DOWNTMPO || st == GS_CLASSIC || st == GS_PROG; }
/// An effect for a role in a style: the slow ones ring, the hard ones bite.
inline int lifeEffect(int role, int st, Rng& r) {
	static constexpr uint8_t kFx[R_COUNT][6] = {
		{PX_DISPERSE, PX_ROOM, PX_FOLD, PX_DISPERSE, PX_COMB, PX_ROOM},      // IMPACT
		{PX_DISPERSE, PX_ECHO, PX_SHIFT, PX_FLANGE, PX_COMB, PX_STUTTER},    // LASER
		{PX_ECHO, PX_FOLD, PX_VOWEL, PX_PHASER, PX_STUTTER, PX_FLANGE},      // SQUELCH
		{PX_ECHO, PX_COMB, PX_ROOM, PX_SHIFT, PX_DISPERSE, PX_ECHO},         // BUBBLE
		{PX_VOWEL, PX_STUTTER, PX_ECHO, PX_SHIFT, PX_RING, PX_COMB},         // VOICE
		{PX_PHASER, PX_FLANGE, PX_SHIFT, PX_ROOM, PX_COMB, PX_PHASER},       // RISE
		{PX_ROOM, PX_DISPERSE, PX_COMB, PX_FOLD, PX_RING, PX_ECHO},          // PERC
		{PX_PHASER, PX_COMB, PX_ECHO, PX_FLANGE, PX_ROOM, PX_SHIFT}};        // TEXTURE
	if (slowStyle(st) && r.chance(0.5f))
		return r.chance(0.6f) ? PX_ECHO : PX_ROOM;
	return kFx[role < 0 || role >= R_COUNT ? 0 : role][r.in(0, 5)];
}
inline void lifeMover(Sound& s, int i, int role, int st, Rng& r) {
	static constexpr uint8_t kTo[10] = {MT_TONE, MT_TONE, MT_PITCH, MT_SHAPE, MT_PAN, MT_LEVEL, MT_RESO, MT_FM, MT_PITCH, MT_FXA};
	Mover& m = s.move[i];
	m = Mover();
	m.wave = static_cast<uint8_t>(r.in(0, MW_COUNT - 1));
	m.to = kTo[r.in(0, s.fx != PX_OFF ? 9 : 8)];
	if (tunedFam(s.fam) && m.to == MT_PITCH)
		m.to = MT_TONE;
	const bool noises = m.to == MT_SHAPE && handFamily(s.fam);  // there SHAPE is the kind: it would be another hit
	if (noises)
		m.to = MT_TONE;
	m.rate = static_cast<uint8_t>(r.chance(0.6f) ? r.in(slowStyle(st) ? 3 : 5, slowStyle(st) ? 7 : 9) : kMoveSync + r.in(10, 28));  // 1.4 .. 32 Hz
	m.climb = static_cast<int8_t>(r.chance(0.5f) ? 0 : 5 * r.in(-12, 16));
	m.start = static_cast<uint8_t>(m.wave == MW_SINE || m.wave == MW_TRI ? 25 * r.in(0, 3) : 0);
	for (int8_t& v : m.step)
		v = static_cast<int8_t>(10 * r.in(-10, 10));
	float depth = r.range(0.25f, 0.75f) * (r.chance(0.3f) ? -1.f : 1.f);
	if (m.to == MT_PITCH)
		depth *= role == R_LASER || role == R_VOICE ? 0.7f : 0.45f;
	s.k[K_MOVE1 + i] = clampKnob(K_MOVE1 + i, depth);
}
/// What LIFE gives sound `s` (role `role`, style `st`): `amount` 0..1. `only`: the effect the kit shares, -1 = the role's own.
inline void genLife(Sound& s, int st, int role, float amount, uint32_t seed, int only = -1) {
	if (amount <= 0.f || !s.on)
		return;
	role = role < 0 || role >= R_COUNT ? 0 : role;
	Rng r(hash32(seed ^ 0x4C494645u));
	static constexpr float kPitch[R_COUNT] = {0.15f, 0.65f, 0.35f, 0.45f, 0.5f, 0.3f, 0.12f, 0.35f};
	static constexpr float kLevel[R_COUNT] = {0.08f, 0.3f, 0.35f, 0.2f, 0.4f, 0.15f, 0.08f, 0.5f};
	static constexpr float kEffect[R_COUNT] = {0.25f, 0.6f, 0.45f, 0.45f, 0.65f, 0.4f, 0.35f, 0.6f};
	const bool tuned = tunedFam(s.fam), brief = s.k[K_LENGTH] < 0.28f;
	auto line = [&](int of, int form) {  // a form, its inner points a little elsewhere
		Drawn d = drawForm(of, form).d;
		for (int i = 1; i < d.n - 1; i++)
			d.put(i, d.x[i] + r.in(-9, 9), d.y[i] + (d.y[i] ? r.in(-15, 15) : 0), of == DR_LEVEL);
		s.draw[of] = d;
	};
	if (r.chance(kEffect[role] * amount)) {
		const int kind = only >= 0 ? only : lifeEffect(role, st, r);
		s.k[K_FXMIX] = 0.f;
		setPadFx(s, kind);
		if (kind != PX_STUTTER && kind != PX_ECHO)
			s.k[K_FXA] = clampKnob(K_FXA, s.k[K_FXA] + 0.22f * r.bi());
		else
			s.k[K_FXA] = clampKnob(K_FXA, s.k[K_FXA] + static_cast<float>(r.in(-1, 2)) / 7.f);
		s.k[K_FXB] = clampKnob(K_FXB, s.k[K_FXB] + 0.18f * r.bi());
		s.k[K_FXMIX] = clampKnob(K_FXMIX, s.k[K_FXMIX] * r.range(0.6f, 1.05f));
	}
	if (r.chance(kPitch[role] * amount)) {
		static constexpr float kFar[6] = {5.f, 7.f, 12.f, 12.f, 19.f, 24.f};
		line(DR_PITCH, r.in(0, tuned ? 7 : 9));  // a melodic one ends on its note
		s.k[K_DPITCH] = kFar[r.in(0, tuned ? 3 : 5)] * (r.chance(0.25f) ? -1.f : 1.f);
		if (!brief && r.chance(0.2f))
			s.draw[DR_PITCH].cycle = static_cast<uint8_t>(r.in(4, 7));
		if (!tuned)
			s.k[K_SWEEP] *= 0.4f;  // the line leads
	}
	if (r.chance(0.5f * amount)) {
		line(DR_TONE, r.in(0, kDrawForms - 1));
		s.k[K_DTONE] = r.range(0.2f, 0.6f) * (r.chance(0.3f) ? -1.f : 1.f);
	}
	if (!brief && r.chance(kLevel[role] * amount)) {
		static constexpr uint8_t kForm[6] = {3, 5, 6, 7, 8, 6};
		line(DR_LEVEL, role == R_RISE ? 1 : kForm[r.in(0, 5)]);
		s.k[K_DLEVEL] = r.range(0.7f, 1.f);
		if (role != R_RISE && s.k[K_LENGTH] > 0.55f && r.chance(0.4f))
			s.draw[DR_LEVEL].cycle = static_cast<uint8_t>(r.in(4, 7));
	}
	if (r.chance(0.6f * amount))
		lifeMover(s, 0, role, st, r);
	if (r.chance(0.25f * amount))
		lifeMover(s, 1, role, st, r);
}
/// The notes of a chord of the key (its root, third, fifth, seventh); without a key, a minor seventh on A.
inline GenKey chordOf(const GenKey* key) {
	GenKey c;
	if (key && key->size > 0) {
		c.root = key->root;
		for (int i = 0; i < key->size && i < 16; i += key->size >= 7 ? 2 : 1)
			c.semis[c.size++] = key->semis[i];
		return c;
	}
	c.root = 9;
	c.size = 4;
	c.semis[1] = 3, c.semis[2] = 7, c.semis[3] = 10;
	return c;
}
/// ROWS: the row's first free sound, then its answers: shorter, higher, the other way, with a
/// tail, in a volley, an octave up, and one that goes further. One material, eight uses.
inline void seriesRow(Kit& kit, int row, int st, float life, uint32_t seed, const GenKey& chord) {
	int first = -1;
	for (int c = 0; c < kCols && first < 0; c++) {
		const Sound& s = kit.pad[padOf(row, c)];
		if (s.on && !s.lock && !padKept(s))
			first = c;
	}
	if (first < 0)
		return;
	Sound m = kit.pad[padOf(row, first)];
	m.burst = Burst();
	m.k[K_PITCH] = clampKnob(K_PITCH, m.k[K_PITCH] > 6.f ? m.k[K_PITCH] - 12.f : m.k[K_PITCH]);  // room to climb
	m.k[K_PITCH] = snapPitch(chord, m.fam, m.k[K_PITCH]);
	static constexpr float kUp[kCols] = {0.f, 0.f, 3.f, 5.f, 0.f, 7.f, 12.f, 12.f};
	Rng r(hash32(seed ^ hash32(0x524F57u + static_cast<uint32_t>(row))));
	for (int c = 0; c < kCols; c++) {
		Sound& s = kit.pad[padOf(row, c)];
		if (s.lock || padKept(s))
			continue;
		s = m;
		auto add = [&s](int k, float v) { s.k[k] = clampKnob(k, s.k[k] + v); };
		s.k[K_PITCH] = snapPitch(chord, m.fam, clampKnob(K_PITCH, m.k[K_PITCH] + kUp[c]));
		switch (c) {
			case 1: add(K_LENGTH, -0.15f); s.k[K_SPACE] *= 0.4f; break;
			case 2: add(K_TONE, 0.08f); add(K_SHAPE, handFamily(m.fam) ? 0.f : 0.15f * r.bi()); break;
			case 3: s.k[K_SWEEP] = -s.k[K_SWEEP]; s.k[K_DPITCH] = -s.k[K_DPITCH]; break;
			case 4: add(K_LENGTH, 0.14f); add(K_SPACE, 0.25f); add(K_SPREAD, 0.15f); break;
			case 5:
				if (s.k[K_LENGTH] < 0.6f) {
					core::genfilter::Dice d(seed ^ (0x524F42u + static_cast<uint32_t>(row)));
					padBurstTake(s, st, d);
				}
				break;
			case 6: add(K_LENGTH, -0.08f); add(K_DRIVE, 0.12f); add(K_RESO, 0.12f); break;
			case 7:
				add(K_FM, tone2Tunes(m.fam) ? 0.f : 0.25f);
				add(K_CURVE, 0.4f * r.bi());
				genLife(s, st, rowRole(st, row), life > 0.f ? std::fmin(1.f, life + 0.4f) : 0.f, seed ^ hash32(0x57494C44u + static_cast<uint32_t>(row)));
				break;
			default: break;
		}
		s.k[K_SPREAD] = monoSpread(s.fam, s.k[K_PITCH], s.k[K_SPREAD]);
	}
}
/// KIT, first: a role keeps two sources (those that came the most), not eight, and the sounds of
/// a source are near the first of them.
inline void kitFamilies(Kit& kit, int st, uint32_t seed, const GenKey& chord) {
	auto free = [&kit](int p) { return kit.pad[p].on && !kit.pad[p].lock && !padKept(kit.pad[p]); };
	for (int row = 0; row < kRows; row++) {
		int many[F_COUNT] = {}, keep[2] = {-1, -1};
		for (int c = 0; c < kCols; c++)
			if (free(padOf(row, c)))
				many[kit.pad[padOf(row, c)].fam]++;
		for (int& k : keep)
			for (int f = 0; f < F_COUNT; f++)
				if (many[f] && f != keep[0] && (k < 0 || many[f] > many[k]))
					k = f;
		const Sound* first[2] = {};
		for (int c = 0; c < kCols; c++) {
			if (!free(padOf(row, c)))
				continue;
			Sound& s = kit.pad[padOf(row, c)];
			if (s.fam != keep[0] && s.fam != keep[1]) {
				Rng r(hash32(seed ^ hash32(0x4D415454u + static_cast<uint32_t>(padOf(row, c)))));
				drawSound(s, keep[c & 1] >= 0 ? keep[c & 1] : keep[0], st, c, r);
				tunePad(s, &chord);
				genPadFilter(s, st, row, r.next());
			}
			const Sound*& m = first[s.fam == keep[0] ? 0 : 1];
			if (!m) {
				m = &s;
				continue;
			}
			for (int k : {K_SHAPE, K_RATE, K_CURVE, K_RESO, K_FM, K_NOISE})
				if (!(k == K_SHAPE && handFamily(s.fam)) && !(k == K_FM && tone2Tunes(s.fam)))
					s.k[k] += 0.6f * (m->k[k] - s.k[k]);
		}
	}
}
/// KIT: the roles stay apart, the matter is one: a brightness, a grain, a distance, two filters
/// and two effects for all (`fx`: one for the even rows, one for the odd), the notes of one chord.
inline void seriesKit(Kit& kit, uint32_t seed, const GenKey& chord, const int* fx) {
	Rng r(hash32(seed ^ 0x4B495421u));
	const float to[4] = {r.range(0.35f, 0.75f), r.range(0.f, 0.45f), r.range(0.05f, 0.45f), r.chance(0.3f) ? r.range(0.1f, 0.35f) : 0.f};
	static constexpr int kK[4] = {K_TONE, K_DRIVE, K_SPACE, K_CRUSH};
	float set[2][2];
	for (int i = 0; i < 2; i++) {
		Sound x;
		setPadFx(x, fx[i]);
		set[i][0] = clampKnob(K_FXA, x.k[K_FXA] + 0.15f * r.bi());
		set[i][1] = clampKnob(K_FXB, x.k[K_FXB] + 0.15f * r.bi());
	}
	uint8_t model[2] = {};
	int found = 0;
	for (int p = 0; p < kPads && found < 2; p++)
		if (kit.pad[p].on && !padKept(kit.pad[p]) && kit.pad[p].model && (!found || kit.pad[p].model != model[0]))
			model[found++] = kit.pad[p].model;
	for (int p = 0; p < kPads; p++) {
		Sound& s = kit.pad[p];
		if (!s.on || s.lock || padKept(s))
			continue;
		for (int i = 0; i < 4; i++)
			s.k[kK[i]] += 0.75f * (to[i] - s.k[kK[i]]);
		if (s.fx != PX_OFF || r.chance(0.45f)) {
			const int row = rowOf(p) & 1;
			setPadFx(s, fx[row]);
			s.k[K_FXA] = set[row][0];
			s.k[K_FXB] = set[row][1];
		}
		if (s.model && found) {
			s.model = model[found > 1 ? rowOf(p) & 1 : 0];
			s.k[K_RESO] = std::fmin(s.k[K_RESO], core::genfilter::resoTop(s.model));
			if (s.k[K_TONE] < 0.45f || (core::genfilter::highModel(s.model) && s.k[K_TONE] > 0.6f))
				s.model = 0;
		}
		s.k[K_PITCH] = snapPitch(chord, s.fam, s.k[K_PITCH]);
		s.k[K_SPREAD] = monoSpread(s.fam, s.k[K_PITCH], s.k[K_SPREAD]);
		snapLayer(s, chord);
	}
}
/// After genKit, same style, same seed: LIFE, then SERIES. (0, FREE): nothing drawn, nothing moved.
inline void genTogether(Kit& kit, int st, uint32_t seed, const GenKey* key, float life, int series) {
	const GenKey chord = chordOf(key);
	int fx[2] = {-1, -1};
	if (series == SER_KIT) {
		Rng r(hash32(seed ^ 0x46583221u));
		fx[0] = lifeEffect(R_LASER, st, r);
		fx[1] = lifeEffect(R_VOICE, st, r);
		kitFamilies(kit, st, seed, chord);
	}
	for (int p = 0; p < kPads && life > 0.f; p++) {
		Sound& s = kit.pad[p];
		if (s.on && !s.lock && !padKept(s))
			genLife(s, st, rowRole(st, rowOf(p)), life, seed ^ hash32(static_cast<uint32_t>(p) * 911u + 17u), fx[rowOf(p) & 1]);
	}
	if (series == SER_ROWS)
		for (int row = 0; row < kRows; row++)
			seriesRow(kit, row, st, life, seed, chord);
	else if (series == SER_KIT)
		seriesKit(kit, seed, chord, fx);
}
/// What is made now has the clean DRIVE; what was there keeps its own.
inline void cleanKit(Kit& kit) {
	for (Sound& s : kit.pad)
		if (s.on && !s.lock && !padKept(s))
			s.clean = 1;
}
/// DICE's: the same on one pad.
inline void diceTogether(Kit& kit, int pad, int st, uint32_t seed, const GenKey* key, float life, int series) {
	Sound& s = kit.pad[pad < 0 ? 0 : (pad >= kPads ? kPads - 1 : pad)];
	if (!s.on || s.lock || padKept(s))
		return;
	genLife(s, st, rowRole(st, rowOf(pad)), life, seed);
	if (series != SER_FREE)
		s.k[K_PITCH] = snapPitch(chordOf(key), s.fam, s.k[K_PITCH]);
}
/// MUTATE's: what lives moves a little; what rests stays at rest, but for a few when LIFE is up.
inline void mutateLife(Sound& s, int pad, int st, float amount, float life, uint32_t seed) {
	if (!s.on || s.lock || padKept(s))
		return;
	Rng r(hash32(seed ^ hash32(0x4D4C0000u + static_cast<uint32_t>(pad))));
	for (int k = K_BASE; k <= K_FXB; k++) {
		const bool asleep = k < K_FXA ? s.k[k] == 0.f : s.fx == PX_OFF;
		if (!asleep && r.chance(0.5f))
			s.k[k] = clampKnob(k, s.k[k] + r.bi() * amount * (k == K_DPITCH ? 8.f : 0.3f));
	}
	for (int i = 0; i < DR_COUNT; i++) {
		if (s.k[K_DPITCH + i] == 0.f)
			continue;
		Drawn& d = s.draw[i];
		if (r.chance(0.25f * amount))
			d = drawForm(i, r.in(0, kDrawForms - 1)).d;
		else
			for (int p = 1; p < d.n - 1; p++)
				if (r.chance(0.5f))
					d.put(p, d.x[p] + static_cast<int>(40.f * amount * r.bi()), d.y[p] + static_cast<int>(50.f * amount * r.bi()), i == DR_LEVEL);
	}
	for (int i = 0; i < kMovers; i++)
		if (s.k[K_MOVE1 + i] != 0.f) {
			Mover& m = s.move[i];
			if (r.chance(0.4f * amount))
				m.wave = static_cast<uint8_t>(r.in(0, MW_COUNT - 1));
			if (r.chance(0.5f * amount))
				m.rate = static_cast<uint8_t>(std::max(0, std::min(kMoveRates - 1, m.rate + r.in(-3, 3))));
			for (int8_t& v : m.step)
				if (r.chance(0.4f))
					v = static_cast<int8_t>(std::max(-100, std::min(100, v + static_cast<int>(60.f * amount * r.bi()))));
		}
	if (life > 0.f && r.chance(0.08f * amount))
		genLife(s, st, rowRole(st, rowOf(pad)), life, r.next());
}

}  // namespace epine
