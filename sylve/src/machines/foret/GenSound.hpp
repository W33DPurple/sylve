#pragma once
// FORÊT — GEN of the SOUND (lot "ultime", 2026-11-13). Pure C++17, nothing
// allocated, no state: the same seed gives the same choice.
//
// The page GEN's Target (encoder 7: NOTES / SOUND / ALL; a patch of before:
// NOTES, the pattern alone as ever). SOUND: each track that is not kept draws
// a sound of the library (Sounds.hpp) that suits the STYLE and the ROLE of
// the track (Gen.hpp: the side chain's track is the KICK, the others as
// their voice): first among the sounds of the factory kits of the style's
// family (Families.hpp: PSY -> FOREST PSY, TECHNO -> TECHNO, ORIENT ->
// ACOUSTIC...), sometimes a bare voice of that instrument (the variants: the
// widest choice); then a light MUTATE of its four first controls (TUNE,
// DECAY, CTRL 1, CTRL 2). MUTATE of the sound (New with Target SOUND or ALL)
// moves the same four controls around the sound's anchor.
#include "Gen.hpp"
#include "Sounds.hpp"
#include "../../core/GenFilter.hpp"  // (corrfiltres) the filter GEN gives a track
#include "../../core/Drive.hpp"  // (v2 styles rythme) the types GEN SOUND gives the hard styles

#include <cstdint>

namespace foret {

enum GenTarget : uint8_t { GT_NOTES, GT_SOUND, GT_ALL, kGenTargets };
constexpr const char* kGenTargetSteps = "NOTES|SOUND|ALL";
constexpr const char* kGenTargetNames[kGenTargets] = {"NOTES", "SOUND", "ALL"};
constexpr const char* kGenTargetKeys[kGenTargets] = {"notes", "sound", "all"};
inline bool genNotes(int target) { return target != GT_SOUND; }
inline bool genSound(int target) { return target == GT_SOUND || target == GT_ALL; }

/// The family of factory kits whose sounds suit each style (kKitFamilyName).
constexpr int kStyleKitFamily[kGenStyles] = {
	0,  // PSY      FOREST PSY
	1,  // PSYCHILL PSY CHILL
	3,  // TECHNO   TECHNO
	4,  // HOUSE    HOUSE
	5,  // DnB      BREAKS/DNB
	5,  // BREAK    BREAKS/DNB
	1,  // DUB      PSY CHILL (DUB is there)
	2,  // ORIENT   ACOUSTIC
	6,  // (SONS4) TRAP      HIPHOP/LOFI (TRAP is there)
	4,  // AFRO      HOUSE (AFRO is there)
	4,  // GARAGE    HOUSE (GARAGE is there)
	5,  // DUBSTEP   BREAKS/DNB
	6,  // REGGAETON HIPHOP/LOFI (DEMBOW is there)
	6,  // BOOMBAP   HIPHOP/LOFI
	2,  // LATIN     ACOUSTIC (LATIN is there)
	2,  // FUNK      ACOUSTIC (the ACOUSTIC KIT is there)
	7,  // (v2 styles rythme) TEKNO    HARD/PSY (TRIBE)
	7,  // HARDTEK  HARD/PSY
	3,  // HARDTECH TECHNO (HARDTECH; RUMBLE beside it in HARD/PSY)
	7,  // HARDCORE HARD/PSY (GABBER)
	0,  // GOA      FOREST PSY (TRANCE)
	7,  // FULLON   HARD/PSY (FULLON)
	7,  // DARKPSY  HARD/PSY (DARKPSY)
	7,  // HITECH   HARD/PSY (HITECH)
	1,  // AMBIENT  PSY CHILL (AMBIENT)
	1,  // DOWNTMPO PSY CHILL (DOWNTMPO)
	7,  // (v4 balayage) TRIBE  HARD/PSY (TRIBE)
	0,  // FOREST   FOREST PSY (FOREST)
	5,  // INDUS    BREAKS/DNB (INDUS is there)
	4,  // (lot 0812D mental) MENTAL    HOUSE (its kits are there: HARD/PSY's page is full)
	4,  // ACIDCORE  HOUSE
	0,  // (lot 1212 styles) FREE  FOREST PSY (its kits below: one of each world)
	3, 4, 2, 2, 3, 0,  // (corr rythme, C15) MINIMAL TECHNO, DISCO HOUSE, JAZZ and SWING ACOUSTIC, DUBTECH TECHNO, TRANCE FOREST PSY
	2, 5, 7, 6,  // CLASSIC, ELECTRO, HARDSTYL, DRILL
	4, 5, 6, 6, 4, 4, 6, 4, 5, 3, 1,
};
static_assert(sizeof(kStyleKitFamily) / sizeof(kStyleKitFamily[0]) == kGenStyles, "a family a style");

/// (v2 styles rythme) The kits a style of the third and fourth pages draws its
/// sounds from (GEN SOUND, a GEN into an empty FORET: the first), rather than
/// a whole family: -1 = none (the family, kStyleKitFamily, as before).
constexpr int kStyleKitsMax = 4;  // (lot 0312, percus) was 3: a fourth for the drum synthesizers' kits (-1: none)
constexpr int kStyleKits[kGenStyles][kStyleKitsMax] = {
	// (v6) the sixteen of before: three kits each too (their family drew 4 to 8
	// LU apart between seeds: FUNK on HANDPAN, PSYCHILL on AMBIENT/WORLD); the
	// first is still the family's first, the kit a GEN into an empty FORET loads.
	{kKitForest, kKitMixte, kKitTribal, kKitDrumsyn},        // PSY  (lot 0312, percus) + DRUMSYN
	{kKitPsychill, kKitDub, kKitDowntempo, -1},     // PSYCHILL
	{kKitTechno, kKitAcid, kKitDfam, kKitVermona},        // TECHNO  (lot 0312, percus) + DFAM; (corr2 rythme, R13, G45) DUBTECH's kit left to DUBTECH
	{kKitHouse, kKitDisco, kKitGarage, kKitKpr},         // HOUSE
	{kKitDnb, kKitJungle, kKitBreaks, kKitDrumsyn},          // DnB  (lot 0312, percus) + SIMMONS
	{kKitBreaks, kKitJungle, kKitElectro, kKitSimmons},      // BREAK  (lot 0312, percus) + SIMMONS
	{kKitPsychill, kKitDub, kKitDubtech, -1},       // DUB
	{kKitHandpan, kKitOrient, kKitRituel, -1},      // ORIENT
	{kKitTrap, kKitBoombap, kKitMachdrum, -1},        // TRAP
	{kKitHouse, kKitAfro, kKitBatucada, -1},        // AFRO
	{kKitGarage, kKitHouse, kKitKpr, -1},         // GARAGE
	{kKitDubstep, kKitDubtech, kKitElectro, kKitMachdrum},     // DUBSTEP
	{kKitBoombap, kKitDembow, kKitTrap, -1},        // REGGAETON
	{kKitBoombap, kKitLofi, kKitJazz, -1},          // BOOMBAP
	{kKitHandpan, kKitLatin, kKitBatucada, -1},     // LATIN
	{kKitDisco, kKitBoombap, kKitAcoustic, -1},     // FUNK  (corr2 rythme, R9, U23) was {HANDPAN, ACOUSTIC, DISCO}: GEN FUNK on an empty FORET loaded a handpan, no snare
	{kKitFreetek, kKitHardtech, kKitMachdrum, -1},            // TEKNO  (corr rythme, C4) was {TRIBE, FREETEK, HARDTECH}: TRIBE's kit is TRIBE's
	{kKitFreetek, kKitTribe, kKitRumble, kKitVolcaK},       // HARDTEK
	{kKitRumble, kKitHardtech, kKitTechno, kKitRytm},     // HARDTECH
	{kKitGabber, kKitHardstyl, kKitHardtech, -1},   // HARDCORE
	{kKitTrance, kKitFullon, kKitForest, kKitNord},       // GOA
	{kKitFullon, kKitTrance, kKitNord, -1},               // FULLON  (corr rythme, C4) was {FULLON, FOREST, TRANCE}: FOREST is PSY's and FOREST's
	{kKitDarkpsy, kKitNight, kKitForest, kKitPulsar},       // DARKPSY
	{kKitHitech, kKitMachdrum, kKitGlitch, kKitDrumsyn},      // HITECH  (lot 0312, percus) + DRUMSYN
	{kKitAmbient, kKitPsychill, kKitHandpan, kKitPulsar},   // AMBIENT
	{kKitDowntempo, kKitLofi, kKitDub, kKitMinipops},         // DOWNTMPO
	{kKitTribe, kKitTribal, kKitEr1, kKitVolcaK},                // (v4 balayage) TRIBE  (corr rythme, C4) was + FREETEK (TEKNO's, HARDTEK's)
	{kKitForest, kKitMixte, kKitNight, kKitDrumsyn},         // FOREST  (lot 0312, percus) + DRUMSYN
	{kKitIndus, kKitRumble, kKitHardtech, kKitRytm},      // INDUS
	{kKitMental, kKitFreetek, kKitTribe, kKitRumble},  // (lot 0812D mental) MENTAL
	{kKitAcidcore, kKitAcid, kKitGabber, kKitHardstyl},  // ACIDCORE
	{kKitDrumsyn, kKitRituel, kKitGlitch, kKitMixte},  // (lot 1212 styles) FREE: drum synths, hands, glitch, the mix
	{14 /* MINIMAL */, 4 /* MICRO */, kKitDr110, kKitVolcaB},          // (corr rythme, C15) MINIMAL; (corr2 rythme, R13) TECHNO's kit left to TECHNO
	{kKitDisco, kKitHouse, kKitGarage, kKitTechstar},            // DISCO
	{kKitJazz, kKitAcoustic, kKitLofi, -1},            // JAZZ
	{kKitDisco, kKitJazz, -1, -1},                     // SWING  (corr2 rythme, R13) DISCO first (electro swing: the four), no BOOMBAP
	{kKitDubtech, kKitDub, kKitVolcaB, -1},                    // DUBTECH  (corr2 rythme, R13) MINIMAL's kit left to MINIMAL
	{kKitTrance, kKitFullon, -1, -1},                  // TRANCE
	{35 /* ORCHSTRA */, -1, -1, -1},                    // (corr2 rythme, R10) CLASSIC: the orchestra alone
	{kKitElectro, kKitDmx, kKitBreaks, kKitKpr},
	{kKitHardstyl, kKitGabber, kKitHardtech, kKitRumble},
	{kKitTrap, kKitDmx, kKitDubstep, kKitMachdrum},
	{kKitHouse, kKitAfro, kKitGarage, -1},  // AMAPIANO
	{kKitDubstep, kKitIndus, kKitTribe, -1},  // GQOM
	{kKitDembow, kKitBatucada, kKitLatin, -1},  // BAILE
	{kKitBoombap, kKitDmx, kKitGarage, -1},  // JERSEY
	{kKitGarage, kKitAfro, kKitHouse, -1},  // UKFUNKY
	{kKitHouse, kKitDub, kKitDisco, -1},  // KWAITO
	{kKitTrap, kKitHardstyl, kKitHouse, -1},  // BOUNCE
	{kKitAfro, kKitHouse, kKitTribal, -1},  // AFROHOUS
	{kKitElectro, kKitTrap, kKitDmx, -1},  // PHONK
	{kKitTechno, kKitIndus, kKitTr707, -1},  // EBM
	{kKitDub, kKitAcoustic, kKitDembow, -1},  // REGGAE
};
static_assert(sizeof(kStyleKits) / sizeof(kStyleKits[0]) == kGenStyles, "kits a style");
/// (lot 2512) The kits of the world (KitsMonde.hpp) each style draws from too, for the seeds drawn since (GenSettings::pool).
inline bool styleWorldKit(int style, int kit) {
	switch (kit - kMondeKitFirst) {
		case 0: return style == GS_PSYCHILL || style == GS_DOWNTEMPO || style == GS_AMBIENT;                       // INDIA
		case 1: return style == GS_AFRO || style == GS_TRIBE || style == GS_HOUSE;                                 // AFRICA
		case 2: return style == GS_ORIENT || style == GS_FOREST;                                                   // DESERT
		case 3: return style == GS_LATIN || style == GS_FREE;                                                      // CAPOEIRA
		case 4: return style == GS_REGGAETON || style == GS_LATIN || style == GS_DISCO;                            // CARIBE
		case 5: return style == GS_FULLON || style == GS_CLASSIC || style == GS_DARKPSY || style == GS_FREE;       // TAIKO
		case 6: return style == GS_JAZZ || style == GS_SWING;                                                      // BRUSHES
		default: return false;
	}
}
/// A sound the seeds of before (pool 0) could not draw.
inline bool soundOfWorld(const SoundItem& it) { return it.kit >= kMondeKitFirst || it.voice >= kWorldVoiceFirst; }
/// (lot 2512) The kits of the late boxes (KitsBoites.hpp) each style draws from too, for the seeds drawn since (GenSettings::pool).
inline bool styleNewKit(int style, int kit) {
	// (lot 2512c) The six boxes no one sells: only seeds of pool 3 reach them (soundOfBox2512c).
	switch (kit) {
		case kKitTubes: return style == GS_SWING || style == GS_DISCO || style == GS_LATIN || style == GS_DOWNTEMPO || style == GS_MINIMAL || style == GS_FREE;
		case kKitBent: return style == GS_BREAK || style == GS_DNB || style == GS_DUBSTEP || style == GS_INDUS || style == GS_HITECH || style == GS_TRAP || style == GS_FREE;
		case kKitMouth: return style == GS_FUNK || style == GS_BOOMBAP || style == GS_REGGAETON || style == GS_GARAGE || style == GS_FREE;
		case kKitVactrol: return style == GS_PSYCHILL || style == GS_AMBIENT || style == GS_DOWNTEMPO || style == GS_PSY || style == GS_GOA || style == GS_DUB || style == GS_FREE;
		case kKitMesh: return style == GS_FOREST || style == GS_DARKPSY || style == GS_TRIBE || style == GS_AFRO || style == GS_ORIENT || style == GS_AMBIENT || style == GS_FREE;
		case kKitMotors: return style == GS_INDUS || style == GS_HARDTECH || style == GS_TECHNO || style == GS_DARKPSY || style == GS_FREE;
		// (lot 2512d) The eight of matter: seeds of pool 4 (soundOfBox2512d).
		case kKitWater: return style == GS_PSYCHILL || style == GS_AMBIENT || style == GS_DOWNTEMPO || style == GS_AFRO || style == GS_DUB || style == GS_FREE;
		case kKitGlass: return style == GS_AMBIENT || style == GS_MINIMAL || style == GS_GOA || style == GS_GARAGE || style == GS_FREE;
		case kKitPaper: return style == GS_BOOMBAP || style == GS_BREAK || style == GS_FUNK || style == GS_MINIMAL || style == GS_GARAGE || style == GS_FREE;
		case kKitWires: return style == GS_DNB || style == GS_DUBSTEP || style == GS_HITECH || style == GS_PSY || style == GS_INDUS || style == GS_FREE;
		case kKitPhone: return style == GS_TECHNO || style == GS_TRAP || style == GS_HOUSE || style == GS_DISCO || style == GS_FREE;
		case kKitRadio: return style == GS_DUBTECH || style == GS_INDUS || style == GS_DARKPSY || style == GS_TECHNO || style == GS_AMBIENT || style == GS_FREE;
		case kKitFauna: return style == GS_FOREST || style == GS_PSY || style == GS_GOA || style == GS_TRIBE || style == GS_PSYCHILL || style == GS_FREE;
		case kKitPalmas: return style == GS_LATIN || style == GS_ORIENT || style == GS_REGGAETON || style == GS_SWING || style == GS_FREE;
		// (lot 2612) The six of 2612: seeds of pool 5 (soundOfBox2612).
		case kKitDiscoBox: return style == GS_DISCO || style == GS_HOUSE || style == GS_FUNK || style == GS_PSY || style == GS_DUB || style == GS_FREE;
		case kKitLarsen: return style == GS_TECHNO || style == GS_HARDTECH || style == GS_INDUS || style == GS_TEKNO || style == GS_ACIDCORE || style == GS_FREE;
		case kKitPrepared: return style == GS_AMBIENT || style == GS_DOWNTEMPO || style == GS_MINIMAL || style == GS_PSYCHILL || style == GS_CLASSIC || style == GS_FREE;
		case kKitScrap: return style == GS_INDUS || style == GS_TRIBE || style == GS_BREAK || style == GS_DARKPSY || style == GS_HARDTEK || style == GS_FREE;
		case kKitGated: return style == GS_BOOMBAP || style == GS_FUNK || style == GS_DISCO || style == GS_BREAK || style == GS_TRAP || style == GS_FREE;
		case kKitTr707: return style == GS_HOUSE || style == GS_DISCO || style == GS_TECHNO || style == GS_FUNK || style == GS_BREAK || style == GS_GARAGE || style == GS_FREE;  // (28/12) pool 7
		case kKitSwarm: return style == GS_PSY || style == GS_GOA || style == GS_FULLON || style == GS_HITECH || style == GS_TRANCE || style == GS_FREE;
		default: break;
	}
	switch (style) {
		case GS_TECHNO: case GS_TRANCE: return kit == kKitXbase || kit == kKitPerkons;
		case GS_HOUSE: case GS_GARAGE: case GS_DISCO: return kit == kKitXbase || kit == kKitDmx;
		case GS_DUBTECH: return kit == kKitXbase;
		case GS_BREAK: case GS_DUBSTEP: case GS_DNB: return kit == kKitPerkons || kit == kKitDmx;
		case GS_BOOMBAP: case GS_FUNK: case GS_TRAP: case GS_REGGAETON: case GS_SWING: return kit == kKitDmx;
		case GS_HARDTECH: case GS_INDUS: return kit == kKitPerkons || kit == kKitHardcore;
		case GS_TEKNO: case GS_HARDTEK: case GS_TRIBE: return kit == kKitHardcore || kit == kKitXbase;
		case GS_MENTAL: return kit == kKitPlumbutt;
		case GS_HARDCORE: case GS_ACIDCORE: return kit == kKitHardcore;
		case GS_PSY: case GS_FOREST: case GS_DARKPSY: case GS_GOA: case GS_AMBIENT: case GS_PSYCHILL: case GS_DOWNTEMPO: case GS_DUB: return kit == kKitPlumbutt;
		case GS_HITECH: return kit == kKitPerkons;
		case GS_FREE: case GS_FULLON: return kit == kKitPlumbutt || kit == kKitPerkons;
		default: return false;  // JAZZ, LATIN, ORIENT, AFRO, CLASSIC: hands and orchestra (the bare voices reach them all)
	}
}
/// A sound the seeds of pool 1 (the world's voices, not yet these) could not draw either.
inline bool soundOfLateBox(const SoundItem& it) { return it.kit >= kLateKitFirst || it.voice >= kLateVoiceFirst; }
/// (lot 2512c) A sound the seeds of pool 2 (up to the DMX) could not draw either.
inline bool soundOfBox2512c(const SoundItem& it) { return it.kit >= kKitTubes || it.voice >= kVoice2512cFirst; }
/// (lot 2512d) A sound the seeds of pool 3 (up to the MOTORS) could not draw either.
inline bool soundOfBox2512d(const SoundItem& it) { return it.kit >= kKitWater || it.voice >= kVoice2512dFirst; }
/// (lot 2612) A sound the seeds of pool 4 (up to the PALMAS) could not draw either.
inline bool soundOfBox2612(const SoundItem& it) { return it.kit >= kKitDiscoBox || it.voice >= kVoice2612First; }
/// (28/12) A sound the seeds of pool 6 (up to the SWARM) could not draw either.
inline bool soundOfBox2812(const SoundItem& it) { return it.kit >= kKitTr707 || it.voice >= kVoice2812First; }
/// May GEN SOUND of `style` take a sound of factory kit `kit`?
inline bool styleKitFits(int style, int kit) {
	style = style < 0 || style >= kGenStyles ? 0 : style;
	if (kit < 0)
		return false;
	if (kStyleKits[style][0] < 0)
		return kitFamilyOf(kit) == kStyleKitFamily[style];
	for (int k : kStyleKits[style])
		if (k == kit)
			return true;
	return false;
}
/// The kit a GEN into an empty FORET loads first for `style`.
inline int styleFirstKit(int style) {
	style = style < 0 || style >= kGenStyles ? 0 : style;
	return kStyleKits[style][0] >= 0 ? kStyleKits[style][0] : kKitFamilyKits[kStyleKitFamily[style]][0];
}
// --- (v9 gen browse, 2026-11-23) Browse and GEN speak of the same styles -------------------
// The owner: "dans GEN je devrais avoir la même chose que dans Browse, ou en
// tout cas, si un Browse est choisi, qu'il soit aussi dans PAS". A kit loaded
// from Browse (or the panel's KIT menu) sets GEN's Style to its own; a kit with
// no style of its exact name takes the nearest, the display says "(nearest)".
// INIT has none: the style stays. The numbers are kits and styles as saved.
struct KitStyle {
	int8_t style;  // GenStyle, -1 = none (INIT: GEN's style stays)
	bool exact;    // the kit is that genre (else the nearest style)
};
constexpr KitStyle kKitGenStyle[kKits] = {
	{GS_PSY, true},         // FOREST    forest psy at 145: PSY's grid
	{GS_PSYCHILL, true},    // PSYCHILL
	{GS_DARKPSY, false},    // NIGHT     dark forest night
	{GS_PSY, false},        // ORGANIC   hands on skins, one of the psy eight
	{GS_FOREST, false},     // MICRO     clicks leaning off the grid: FOREST's small clicks
	{GS_DUB, true},         // DUB
	{GS_HITECH, false},     // GLITCH    ratchets of 6 and 8
	{GS_TRIBE, false},      // TRIBAL    toms and congas rolling
	{GS_TECHNO, true},      // TECHNO
	{GS_HOUSE, true},       // HOUSE
	{GS_DNB, true},         // DNB
	{GS_DUBTECH, true},     // DUBTECH   (lot 2012 sforet) its own style (was TECHNO)
	{GS_ELECTRO, true},     // ELECTRO   electro / hip-hop: broken
	{GS_AMBIENT, true},     // AMBIENT
	{GS_MINIMAL, true},     // MINIMAL   (lot 2012 sforet) its own style (was TECHNO)
	{-1, false},            // INIT      nothing written: the style stays
	{GS_ORIENT, true},      // ORIENT
	{GS_PSYCHILL, true},    // HANDPAN   psychill in Core's scale
	{GS_ORIENT, false},     // RITUEL    hand drums, udu, bowls
	{GS_PSY, true},         // MIXTE     electro-acoustic forest psy at 145
	{GS_TRANCE, true},      // TRANCE    138 (lot 2012 sforet) its own style (was GOA)
	{GS_HARDTECH, true},    // HARDTECH
	{GS_TECHNO, false},     // ACID      130, four on the floor
	{GS_DISCO, true},       // DISCO     120 (lot 2012 sforet) its own style (was HOUSE)
	{GS_AFRO, true},        // AFRO
	{GS_DNB, false},        // JUNGLE    170, a break by hand
	{GS_BREAK, true},       // BREAKS
	{GS_GARAGE, true},      // GARAGE
	{GS_TRAP, true},        // TRAP
	{GS_REGGAETON, true},   // DEMBOW    reggaeton
	{GS_BOOMBAP, true},     // BOOMBAP
	{GS_BOOMBAP, false},    // LOFI      80, swung
	{GS_FUNK, true},        // ACOUSTIC  a funk kit at 100
	{GS_JAZZ, true},        // JAZZ      brushes (lot 2012 sforet) its own style (was BOOMBAP)
	{GS_LATIN, true},       // LATIN
	{GS_CLASSIC, true},     // ORCHSTRA  (lot 2012 sforet) CLASSIC, the orchestra (was AMBIENT)
	{GS_AFRO, false},       // WORLD     three continents over a kick
	{GS_HARDSTYL, true},    // HARDSTYL  150: the kick on every beat, the clap on 2 and 4, an off-beat hat
	{GS_ORIENT, false},     // BAZAAR    bhangra, the Middle East
	{GS_LATIN, false},      // BATUCADA  samba
	{GS_BOOMBAP, true},     // TURNTBL   boom bap at 90
	{GS_TEKNO, true},       // FREETEK   free party tekno at 175
	{GS_TECHNO, false},     // DFAM
	{GS_TRIBE, true},       // TRIBE
	{GS_HARDCORE, true},    // GABBER    hardcore at 190
	{GS_HARDTECH, true},    // RUMBLE    hard techno at 150
	{GS_FULLON, true},      // FULLON
	{GS_DARKPSY, true},     // DARKPSY
	{GS_HITECH, true},      // HITECH
	{GS_DOWNTEMPO, true},   // DOWNTMPO
	{GS_INDUS, true},       // INDUS
	{GS_DUBSTEP, true},     // DUBSTEP   (v9) made for it
	{GS_BREAK, false},      // SIMMONS   (lot 0312, percus) electro, breaks
	{GS_PSY, false},        // DRUMSYN   forest psy on drum synthesizers
	{GS_MENTAL, true},      // MENTAL    (lot 0812D mental) acid mental at 190
	{GS_ACIDCORE, true},    // ACIDCORE  acidcore at 200
	{GS_TECHNO, false},     // VERMONA   (lot 2412) an analogue techno kit
	{GS_DOWNTEMPO, false},  // MINIPOPS  the organ's box, slow
	{GS_TRIBE, false},      // ER-1      tribe
	{GS_MINIMAL, false},    // DR-110    dry, few sounds
	{GS_FOREST, false},     // PULSAR23  forest, drones
	{GS_HOUSE, false},      // KPR-77    house
	{GS_BREAK, false},      // TECHSTAR  electro
	{GS_TEKNO, false},      // MACHDRUM  hard, digital
	{GS_HARDTECH, false},   // RYTM      hard techno, overdriven
	{GS_PSY, false},        // NORDDRUM  psychedelic percussion
	{GS_HARDTEK, false},    // VOLCA K   the kick's own machine
	{GS_DUBTECH, false},    // VOLCA B   dub techno
	{GS_PSYCHILL, false},   // INDIA     (lot 2512) tabla, bells
	{GS_AFRO, false},       // AFRICA    dunun, djembe, balafon
	{GS_ORIENT, false},     // DESERT    krakebs, darbuka
	{GS_LATIN, false},      // CAPOEIRA  berimbau, pandeiro
	{GS_REGGAETON, false},  // CARIBE    guira, congas, steel pan
	{GS_FULLON, false},     // TAIKO     the great drum at a gallop
	{GS_JAZZ, false},       // BRUSHES   slow jazz
	{GS_HOUSE, false},      // XBASE     (lot 2512) house
	{GS_TECHNO, false},     // PERKONS   loud, overdriven
	{GS_DOWNTEMPO, false},  // PLUMBUTT  gongs and undulations
	{GS_HARDCORE, false},   // HARDCORE  the distorted kicks
	{GS_BOOMBAP, false},    // DMX       hip-hop, electro
	{GS_SWING, false},      // TUBES     (lot 2512c) the dances of the parlour
	{GS_BREAK, false},      // BENT      a break rewired
	{GS_FUNK, false},       // MOUTH     beatbox
	{GS_FREE, false},       // VACTROL   drops, unequal lengths
	{GS_FOREST, false},     // MESH      skins and a gong
	{GS_INDUS, false},      // MOTORS    a workshop
	{GS_PSYCHILL, false},   // WATER     (lot 2512d) hands on the river, in twelve
	{GS_MINIMAL, false},    // GLASS     few sounds
	{GS_FUNK, false},       // PAPER     late on the beat
	{GS_BREAK, false},      // WIRES     electro
	{GS_TECHNO, false},     // PHONE     the exchange at night
	{GS_DUBTECH, false},    // RADIO     dub between the stations
	{GS_FOREST, false},     // FAUNA     a clearing at night
	{GS_LATIN, false},      // PALMAS    a buleria
	{GS_DISCO, false},      // DISCO BX  (lot 2612) four on the floor, the falls at the end of the phrase
	{GS_TECHNO, false},     // LARSEN    the loop that takes over
	{GS_DOWNTEMPO, false},  // PREPARED  rows of unequal lengths
	{GS_INDUS, false},      // SCRAP     the yard at work
	{GS_BOOMBAP, false},    // GATED     two and four, the great room
	{GS_GOA, false},        // SWARM     seven tones that meet
	{GS_HOUSE, false},      // TR-707    (28/12) Chicago, 1986
};
/// GEN's style for factory kit `kit` (-1 = none: the style stays).
inline int kitGenStyle(int kit) { return kit >= 0 && kit < kKits ? kKitGenStyle[kit].style : -1; }
inline bool kitGenStyleExact(int kit) { return kit >= 0 && kit < kKits && kKitGenStyle[kit].exact; }
/// Each style's kit in Browse (the one of its name, else the first that sets
/// it): every style has one (tests), and GEN's pages follow their families.
constexpr int kStyleBrowseKit[kGenStyles] = {
	kKitForest, kKitPsychill, kKitTechno, kKitHouse, kKitDnb, kKitBreaks, kKitDub, kKitOrient,
	kKitTrap, kKitAfro, kKitGarage, kKitDubstep, kKitDembow, kKitBoombap, kKitLatin, kKitAcoustic,
	kKitFreetek, kKitHardstyl, kKitHardtech, kKitGabber, kKitTrance, kKitFullon, kKitDarkpsy, kKitHitech,
	kKitAmbient, kKitDowntempo, kKitTribe, 4 /* MICRO */, kKitIndus,
	kKitMental, kKitAcidcore,  // (lot 0812D mental)
	kKitDrumsyn,  // (lot 1212 styles) FREE: no kit of its own (DRUMSYN stays PSY's in Browse)
	14 /* MINIMAL */, kKitDisco, kKitJazz, kKitJazz, kKitDubtech, kKitTrance,  // (corr rythme, C15)
	35 /* ORCHSTRA */, kKitElectro, kKitHardstyl, kKitTrap,
	kKitHouse, kKitDubstep, kKitDembow, kKitBoombap, kKitGarage, kKitHouse, kKitTrap, kKitAfro, kKitElectro, kKitTechno, kKitDub};  // (corr2 rythme, R10) CLASSIC
static_assert(sizeof(kStyleBrowseKit) / sizeof(kStyleBrowseKit[0]) == kGenStyles, "a Browse kit a style");
/// The family of Browse a style belongs to (its kit's).
inline int styleBrowseFamily(int style) { return style >= 0 && style < kGenStyles ? kitFamilyOf(kStyleBrowseKit[style]) : -1; }

/// (v2 styles rythme) The styles that drive hard (core/Drive.hpp's types).
constexpr bool styleHard(int style) { return style == GS_HARDSTYL || (style >= GS_TEKNO && style <= GS_HITECH) || style == GS_TRIBE || style == GS_INDUS || style == GS_MENTAL || style == GS_ACIDCORE; }  // (v4 balayage) + TRIBE, INDUS; (lot 0812D) + MENTAL, ACIDCORE
/// The TYPE of DRIVE GEN SOUND gives a track of role `role` in `style` (its
/// insert state: core::InsertState::drive), -1 = the track keeps its own (the
/// styles of before). The kick and the low drum of the hard styles: HARD,
/// STACK, FUZZ or DIGITAL; the dark and hi-tech percussion: RECTIFY, FOLD,
/// DIGITAL; the rest SOFT (the curve of before).
inline int genStyleDrive(int style, int role, uint32_t seed, int t) {
	using namespace core::drive;
	if (!styleHard(style))
		return -1;
	float d = genDice(seed, t, 3, 720);
	bool low = role == GR_KICK || role == GR_LOW;
	switch (style) {
		case GS_TEKNO: return low ? (d < 0.5f ? DT_STACK : DT_FUZZ) : role == GR_PERC ? DT_TUBE : DT_SOFT;
		case GS_HARDSTYL:
		case GS_HARDTEK: return low ? (d < 0.5f ? DT_STACK : DT_HARD) : role == GR_PERC || role == GR_SNARE ? DT_FUZZ : DT_SOFT;
		case GS_HARDTECH: return low ? (d < 0.6f ? DT_HARD : DT_TUBE) : role == GR_SNARE ? DT_HARD : DT_SOFT;
		case GS_HARDCORE: return low ? (d < 0.4f ? DT_HARD : d < 0.75f ? DT_DIGITAL : DT_STACK) : role == GR_SNARE ? DT_DIGITAL : DT_SOFT;
		case GS_DARKPSY: return low ? DT_TUBE : role == GR_PERC || role == GR_TONE ? (d < 0.5f ? DT_RECT : DT_FOLD) : DT_SOFT;
		case GS_HITECH: return low ? DT_HARD : role == GR_PERC || role == GR_TONE ? (d < 0.5f ? DT_DIGITAL : DT_FOLD) : DT_SOFT;
		case GS_TRIBE: return low ? (d < 0.6f ? DT_STACK : DT_TUBE) : role == GR_PERC ? DT_TUBE : role == GR_TONE ? DT_FUZZ : DT_SOFT;  // (v4 balayage)
		case GS_INDUS: return low ? (d < 0.6f ? DT_HARD : DT_DIGITAL) : role == GR_PERC || role == GR_OPEN ? (d < 0.5f ? DT_RECT : DT_FOLD) : role == GR_SNARE ? DT_DIGITAL : DT_SOFT;
		case GS_MENTAL: return low ? (d < 0.5f ? DT_HARD : DT_STACK) : role == GR_SNARE ? DT_HARD : role == GR_TONE ? DT_FUZZ : DT_SOFT;  // (lot 0812D mental)
		case GS_ACIDCORE: return low ? (d < 0.5f ? DT_HARD : DT_DIGITAL) : role == GR_SNARE ? DT_DIGITAL : role == GR_TONE || role == GR_PERC ? DT_FUZZ : DT_SOFT;
		default: return low ? DT_TUBE : DT_SOFT;  // GOA, FULLON: the kick pushed a little
	}
}
/// The DRIVE amount GEN SOUND gives at least to that track (0 = as drawn).
inline float genStyleDriveMin(int style, int role) {
	if (!styleHard(style))
		return 0.f;
	bool low = role == GR_KICK || role == GR_LOW;
	switch (style) {
		case GS_TEKNO:
		case GS_HARDSTYL:
		case GS_HARDTEK:
		case GS_HARDTECH: return low ? 0.4f : 0.f;
		case GS_HARDCORE: return low ? 0.55f : 0.f;
		case GS_TRIBE: return low ? 0.4f : 0.f;  // (v4 balayage)
		case GS_INDUS: return low ? 0.45f : role == GR_PERC ? 0.3f : 0.f;
		case GS_MENTAL: return low ? 0.5f : 0.f;  // (lot 0812D mental) the kick saturated
		case GS_ACIDCORE: return low ? 0.55f : 0.f;
		case GS_DARKPSY:
		case GS_HITECH: return low ? 0.2f : role == GR_PERC ? 0.25f : 0.f;
		default: return low ? 0.15f : 0.f;
	}
}

/// (lot 0312, percus) The styles of the samplers: GEN SOUND gives a track
/// the SP-1200's colour (its insert CRUSH, MODEL SP1200: 12 bits at 26.04 kHz,
/// its output filter) by the dice: BOOMBAP most tracks, DOWNTMPO and BREAK
/// some. Only on a track whose insert is empty (the player's stays); and the
/// colour GEN gave (CRUSH alone, SP1200, the rest at its defaults) GEN takes
/// back in a style that does not want it.
inline float styleSpChance(int style) {
	switch (style) {
		case GS_BOOMBAP: return 0.7f;
		case GS_DOWNTEMPO: return 0.4f;
		case GS_BREAK: return 0.3f;
		default: return 0.f;
	}
}
constexpr int kCrushModel = 4;  // CRUSH's MODEL (core/Insert.hpp), 1 = SP1200 (sons4::kLabelsVintage)
/// Is `ins` the SP-1200 colour exactly as genSpColour() writes it?
inline bool genSpGiven(const core::InsertState& ins) {
	if (ins.fx != core::IFX_CRUSH || ins.fx2 != core::IFX_NONE || ins.pos != core::INS_PRE || ins.mix != 1.f || ins.position(core::IFX_CRUSH, kCrushModel) != 1)
		return false;
	for (int k = 0; k < kCrushModel; k++)
		if (ins.p[core::IFX_CRUSH][k] != core::kInsertSpecs[core::IFX_CRUSH].p[k].def)
			return false;
	return true;
}
inline void genSpColour(core::InsertState& ins, int style, uint32_t seed, int t) {
	float chance = styleSpChance(style);
	if (genSpGiven(ins) && chance <= 0.f) {
		ins.fx = core::IFX_NONE;
		ins.p[core::IFX_CRUSH][kCrushModel] = core::kInsertSpecs[core::IFX_CRUSH].p[kCrushModel].def;
		return;
	}
	if (chance <= 0.f || ins.on() || genDice(seed, t, 50, 991) >= chance)
		return;
	ins.fx = core::IFX_CRUSH;
	ins.pos = core::INS_PRE;
	ins.mix = 1.f;
	for (int k = 0; k < kCrushModel; k++)
		ins.p[core::IFX_CRUSH][k] = core::kInsertSpecs[core::IFX_CRUSH].p[k].def;
	ins.p[core::IFX_CRUSH][kCrushModel] = 1.f;  // SP1200
}

/// May a sound of fine family `sf` play role `role` (GenRole)?
inline bool soundFitsRole(int sf, int role) {
	switch (role) {
		case GR_KICK:
		case GR_LOW: return sf == SF_KICK;
		case GR_SNARE: return sf == SF_SNARE || sf == SF_CLAP;
		case GR_HAT: return sf == SF_CH || sf == SF_SHAKER;
		case GR_OPEN: return sf == SF_OH || sf == SF_CYMBAL;
		case GR_TONE: return sf == SF_TONAL || sf == SF_BASS || sf == SF_FX;
		default:
			return sf == SF_TOM || sf == SF_CONGA || sf == SF_RIM || sf == SF_CLAVE || sf == SF_COWBELL || sf == SF_WOOD || sf == SF_TAMB || sf == SF_METAL
			       || sf == SF_HAND;
	}
}

/// (lot 25) Is `voice` no kick for a GEN in `style`? Measured (39 styles x 40 GEN): the kit PLUMBUTT
/// calls KICK the thud of a snare (15 to 24 dB less under 125 Hz than the kicks of the style); the MAST
/// of WIRES, a cable's fall, holds the floor of the slow and the raw styles, not of the others.
inline bool genKickHollow(int style, int voice) {
	const int f = voiceSoundFamily(voice);
	if (f == SF_SNARE || f == SF_CLAP || f == SF_CH || f == SF_OH || f == SF_CYMBAL || f == SF_RIM || f == SF_SHAKER)
		return true;
	return voice == 419 && style != GS_AMBIENT && style != GS_FREE && style != GS_DUB && style != GS_INDUS && style != GS_PSYCHILL;
}

/// The item of the library (an index of soundLibrary().item) GEN SOUND gives
/// track `t` of role `role` in `style` with the dice of `seed`; -1 = none fits.
/// (v9 gen browse) `family` >= 0: the family of the kit Browse chose (its
/// style still GEN's): the sounds of that family's kits only, no bare voice.
inline int genSoundPick(const SoundLibrary& L, int style, int role, uint32_t seed, int t, int family = -1, int pool = kGenPool) {
	style = style < 0 || style >= kGenStyles ? 0 : style;
	// The pitched log is catalogued as WOOD. Use the actual FM patch.
	if (family < 0 && ((style == GS_AMAPIANO && role == GR_LOW) || (style == GS_PHONK && role == GR_TONE))) {
		for (int j = 0; j < L.count; ++j) {
			const auto& x = L.item[j];
			if (style == GS_AMAPIANO ? x.kit == kKitAfro && x.track == 7 : x.kit == kKitElectro && x.family == SF_COWBELL)
				return j;
		}
	}
	auto fits = [&](int kit) {
		if (family >= 0) return kit >= 0 && kitFamilyOf(kit) == family;
		// Keep the original kick pools while separating the upper parts.
		if (style == GS_MINIMAL && role == GR_KICK && (kit == kKitMotors || kit == kKitXbase)) return true;
		if (style == GS_ACIDCORE && (role == GR_KICK || role == GR_LOW)) {
			if (kit == kKitMental) return true;
			if (kit == kKitAcid) return false;
		}
		return styleKitFits(style, kit) || styleWorldKit(style, kit) || styleNewKit(style, kit);
	};
	// Favour the kit palette over the common bare pool on these pairs.
	const bool focused = family < 0 && (style == GS_MINIMAL || style == GS_MENTAL
	    || style == GS_ACIDCORE || style == GS_DARKPSY || style == GS_HITECH);
	auto accepts = [&](const SoundItem& item) {
		const int sf = item.family;
		if (style >= GS_AMAPIANO && role == GR_LOW) return sf == SF_BASS;
		if (!soundFitsRole(sf, role)) return false;
		if (!focused || role != GR_PERC || (style == GS_MINIMAL && item.bare())) return true;
		switch (style) {
			case GS_MENTAL: return sf == SF_TOM || sf == SF_CONGA || sf == SF_HAND;
			case GS_ACIDCORE: return sf == SF_METAL || sf == SF_RIM || sf == SF_COWBELL;
			case GS_DARKPSY: return sf == SF_WOOD || sf == SF_HAND || sf == SF_TOM;
			case GS_HITECH: return sf == SF_METAL || sf == SF_RIM || sf == SF_CLAVE;
			default: return sf == SF_WOOD || sf == SF_RIM || sf == SF_CLAVE;
		}
	};
	int kitN = 0, bareN = 0;
	for (int i = 0; i < L.count; i++) {
		const SoundItem& it = L.item[i];
		if (!accepts(it) || it.voice == kSampleVoice || it.voice == kNoneVoice || (pool < 1 && soundOfWorld(it)) || (pool < 2 && soundOfLateBox(it)) || (pool < 3 && soundOfBox2512c(it)) || (pool < 4 && soundOfBox2512d(it)) || (pool < 5 && soundOfBox2612(it)) || (pool < 7 && soundOfBox2812(it)))
			continue;
		if (it.bare())
			bareN++;
		else if (fits(it.kit))  // (v2 styles rythme) the style's kits, else its family
			kitN++;
	}
	if (family >= 0 && kitN)
		bareN = 0;  // (v9) the chosen kit's family: no bare voice
	if (!kitN && !bareN)
		return -1;
	// Keep the low-end draw rate of existing styles. Start new grooves on a kit kick.
	const bool foundation = role == GR_KICK || role == GR_LOW;
	const bool barePerc = style == GS_MINIMAL && role == GR_PERC;
	float kitShare = focused && !foundation && !barePerc ? .92f : .7f;
	if (style >= GS_AMAPIANO && foundation) kitShare = 1.f;
	bool fromKits = kitN && (!bareN || genDice(seed, t, 0, 700) < kitShare);
	int n = fromKits ? kitN : bareN;
	auto draw = [&](int salt) {
		int want = static_cast<int>(genDice(seed, t, 1, 701 + salt) * static_cast<float>(n));
		want = want >= n ? n - 1 : want;
		for (int i = 0; i < L.count; i++) {
			const SoundItem& it = L.item[i];
			if (!accepts(it) || it.voice == kSampleVoice || it.voice == kNoneVoice || (pool < 1 && soundOfWorld(it)) || (pool < 2 && soundOfLateBox(it)) || (pool < 3 && soundOfBox2512c(it)) || (pool < 4 && soundOfBox2512d(it)) || (pool < 5 && soundOfBox2612(it)) || (pool < 7 && soundOfBox2812(it)))
				continue;
			bool ok = fromKits ? (!it.bare() && fits(it.kit)) : it.bare();
			if (ok && want-- == 0)
				return i;
		}
		return -1;
	};
	int pick = draw(0);
	// (lot 25) A kick that has no low end: other dice, the same kits (a seed of before keeps its own).
	for (int k = 1; pool >= 6 && role == GR_KICK && pick >= 0 && genKickHollow(style, L.item[pick].voice) && k <= 12; k++)
		pick = draw(7919 * k);
	return pick;
}

/// (lot1512 son, 9) THE BRUSHES OF JAZZ. GEN SOUND in JAZZ gave the brush 7 times in 24 (the snare
/// role drew any snare or clap of the JAZZ, ACOUSTIC and LOFI kits, or a bare voice) and the ride
/// 11 times. Now the first snare track of a GEN JAZZ takes the JAZZ kit's BRUSH (a tap, the
/// pressure the sweep), the first open track its RIDE: the item of the library, -1 = keep the draw.
/// Only JAZZ, only GEN (a saved FORET plays what it saved); `family` another kit family: none.
inline int jazzKitPick(const SoundLibrary& L, int style, int role, int family) {
	if (style != GS_JAZZ || (role != GR_SNARE && role != GR_OPEN) || (family >= 0 && family != kitFamilyOf(kKitJazz)))
		return -1;
	const int want = role == GR_SNARE ? 1 : 3;  // the JAZZ kit's tracks: 1 BRUSH, 3 RIDE (KitsPerc.hpp)
	for (int i = 0; i < L.count; i++)
		if (L.item[i].kit == kKitJazz && L.item[i].track == want)
			return i;
	return -1;
}

/// (corr rythme, C1, T14) THE PSY KICK OF A GEN. The kicks of his bank (Kick psy,
/// 5 one-shots) fall 20 dB in 105-220 ms with 0.2-0.9 % of their energy at
/// 2-8 kHz; the kick GEN drew in PSY / FOREST / FULL-ON took 325-375 ms and had
/// under 0.05 % there (son_rythme F1): it filled the whole beat at 145 BPM. In
/// those six styles the kick track's AMPLI envelope (voice-independent) holds
/// 45-90 ms then falls 60 dB in 300-480 ms (-20 dB near 105-180 ms with the
/// voice's own fall), and the
/// bank's CLICK layer is always on it. Other styles, other roles: as before.
inline bool psyKickStyle(int style) {
	return style == GS_PSY || style == GS_FOREST || style == GS_DARKPSY || style == GS_FULLON || style == GS_GOA || style == GS_HITECH
	       || style == GS_TRANCE;  // (corr2 rythme, R7, E21) TRANCE's kick short with its click too (new draws)
}
/// (corr rythme, C2, T15) The styles whose GEN puts the kick in Core's key
/// (SCALE on, its note the tonic, or the fifth when the tonic sits too low or
/// too high): the psy, trance and techno ones. The kicks of his bank are named
/// by their note (G, A, F#); GEN's sat at 45-50 Hz whatever the key, under a
/// bass in A (55 Hz).
inline bool genTunesKick(int style) {
	switch (style) {
		case GS_PSY: case GS_PSYCHILL: case GS_GOA: case GS_FULLON: case GS_DARKPSY: case GS_HITECH: case GS_FOREST:
		case GS_TRIBE: case GS_TECHNO: case GS_TEKNO: case GS_HARDTECH:
		case GS_MINIMAL: case GS_DUBTECH: case GS_TRANCE: return true;  // (C15) the new ones of techno and trance
		default: return false;
	}
}
/// (corr rythme, C3) Where a GEN from an empty FORET lands against GenLevel's
/// kEmptyTarget, by style (dB): AMBIENT 2 dB up (it sat 3 LU under the others,
/// a kit that stays quiet by its own crests); the others 0, as before.
/// (lot 25) The 8.8 dB heard between the styles were not theirs: GenLevel, GEN ALL after GEN ALL.
inline float genStyleLevelDb(int style) { return style == GS_AMBIENT ? 2.f : 0.f; }
/// (corrfiltres, S6) The lowest DECAY a GEN leaves the kick of these five styles, by voice (0: none).
/// Their crests already touch the bus's knee: a 909 kick drawn at 0.25 to 0.6 (45-60 ms at -20 dB)
/// held 5 to 14 dB less under 120 Hz than RACINE next to it, and no LEVEL could make that up.
/// The voices of the family that carry their low end by themselves are left as drawn.
/// (lot 25) The 909's in the others too (DNB, BREAKS, DUBSTEP: drawn at 0.26 to 0.36, the mix held 9 to
/// 13 dB less under 125 Hz than with the other kicks of the style).
inline float genKickDecayMin(int style, int voice, int pool = kGenPool) {
	if (pool >= 6 && voice == 16 && style != GS_HOUSE && style != GS_DISCO && style != GS_PSYCHILL && style != GS_MINIMAL && style != GS_TECHNO)
		return 0.6f;
	if (style != GS_HOUSE && style != GS_DISCO && style != GS_PSYCHILL && style != GS_MINIMAL && style != GS_TECHNO)
		return 0.f;
	switch (voice) {
		case 16: return 0.85f;   // the 909's
		case 72: return 0.65f;
		case 107: return 0.68f;
		case 163: return 0.65f;
		default: return 0.f;
	}
}
/// (corr rythme, C15) DUBTECH's kick muffled (genres.md 3.1: "kick feutre"):
/// its track's filter a low pass at 640 Hz.
inline bool genMuffledKick(int style) { return style == GS_DUBTECH; }
/// The AMPLI of that kick: TF_HOLD (2 h^2 s), TF_DEC (60 dB in 0.02 x 2^(8 d) s).
inline void genPsyKickAmp(float* s, int style, uint32_t seed, int t) {
	const float d = genDice(seed, t, 50, 983);
	// (corr rythme, C1) the hold 80-110 ms (HI-TECH 70-100): at 60-90 ms seven draws of 18 fell
	// to -20 dB before 105 ms (fr.exe kick with the layer bank)
	const float holdS = (style == GS_HITECH ? 0.07f : 0.08f) + 0.03f * d;     // HI-TECH (185 BPM) shorter
	const float t60 = (style == GS_HITECH ? 0.3f : 0.36f) + 0.12f * genDice(seed, t, 51, 983);
	s[soundFx(TF_ATK)] = 0.f;
	s[soundFx(TF_HOLD)] = std::sqrt(holdS * 0.5f);
	s[soundFx(TF_DEC)] = std::log2(t60 / 0.02f) / 8.f;
}

/// (corrfiltres, M1) The filter of a step of the common list (core::OwnFilterStep).
constexpr int filterOfStep(int step) {
	return step == core::OF_LADDER ? FK_LADDER : step == core::OF_303 ? FK_DIODE : step == core::OF_MS20 ? FK_MS20 : step == core::OF_POLIVOKS ? FK_POLIVOKS
	     : step == core::OF_SEM ? FK_SEM : step == core::OF_WASP ? FK_WASP : step == core::OF_HP24 ? FK_HP24 : step == core::OF_CLEAN12 ? FK_LP
	     : step == core::OF_CLEAN24 ? FK_LP24 : step == core::OF_HP12 ? FK_HP : step == core::OF_BP12 ? FK_BP
	     : step >= core::OF_JUPITER && step <= core::OF_FORMANT ? FK_JUPITER + (step - core::OF_JUPITER)
	     : step == core::OF_BANDPASS ? FK_BANDPASS : step == core::OF_BELGRAD ? FK_BELGRAD : step == core::OF_NOTCH ? FK_NOTCH
	     : step == core::OF_COMBP ? FK_COMB : step == core::OF_COMBM ? FK_COMBM : step == core::OF_VOWEL ? FK_VOWEL
	     : step == core::OF_MORPH ? FK_MORPH : step == core::OF_SCREAM ? FK_SCREAM : step == core::OF_SYNTHI ? FK_SYNTHI : -1;
}
/// (corrfiltres, M1) How often GEN filters a track of role `role` (the kick never).
inline float trackFilterChance(int role) {
	switch (role) {
		case GR_LOW: return 0.15f;
		case GR_SNARE: return 0.2f;
		case GR_HAT: case GR_OPEN: return 0.28f;
		case GR_PERC: return 0.4f;
		case GR_TONE: return 0.55f;
		default: return 0.f;
	}
}
/// (corrfiltres, M1) The five controls the draw writes.
constexpr int kGenFilterParams[5] = {TF_FTYPE, TF_CUTOFF, TF_RESO, TF_FENV, TF_FDEC};
/// A filter for a track of role `role`: `out` in the order of kGenFilterParams.
/// Each role keeps where it lives (the hats their top, the low drum its low end):
/// a GEN is never silent. CUTOFF = 20 Hz x 2^(10 x).
inline void drawTrackFilter(float* out, int role, int taste, core::genfilter::Dice& d) {
	namespace gf = core::genfilter;
	int kind = FK_LP;
	float cut = 1.f, reso = 0.f, env = 0.5f, dec = 0.4f;
	auto one = [&d](std::initializer_list<int> l) { return *(l.begin() + d.below(static_cast<int>(l.size()))); };
	switch (role) {
		case GR_LOW:
			kind = one({FK_LADDER, FK_POLYSIX, FK_LP24, FK_LPG});
			cut = d.range(0.5f, 0.7f);
			reso = d.range(0.f, 0.25f);
			break;
		case GR_SNARE:
			kind = taste == gf::T_HARD || taste == gf::T_ACID || taste == gf::T_DARK ? one({FK_POLIVOKS, FK_BP, FK_HP, FK_COMB, FK_LADDER})
			                                                                         : one({FK_HP, FK_LADDER, FK_BP, FK_COMB, FK_LPG});
			cut = kind == FK_HP ? d.range(0.3f, 0.42f) : kind == FK_BP ? d.range(0.55f, 0.7f) : kind == FK_COMB ? d.range(0.35f, 0.6f) : d.range(0.72f, 0.9f);
			reso = d.range(0.05f, 0.4f);
			break;
		case GR_HAT: case GR_OPEN:
			kind = one({FK_HP, FK_HP24, FK_HP, FK_BP, FK_BANDPASS, FK_COMB});
			cut = kind == FK_COMB ? d.range(0.5f, 0.72f) : kind == FK_HP || kind == FK_HP24 ? d.range(0.6f, 0.76f) : d.range(0.74f, 0.86f);
			reso = d.range(0.05f, 0.45f);
			break;
		case GR_PERC:
			kind = one({FK_BP, FK_COMB, FK_COMBM, FK_VOWEL, FK_HP, -1, -1, -1});
			if (kind >= 0) {
				cut = kind == FK_HP ? d.range(0.35f, 0.5f) : kind == FK_VOWEL ? d.range(0.f, 1.f) : d.range(0.42f, 0.68f);
				reso = d.range(0.15f, 0.55f);
				break;
			}
			[[fallthrough]];  // a filter of the style
		default: {
			const gf::Pick p = gf::pick(taste, d, role == GR_TONE && d.chance(0.3f), false);
			kind = filterOfStep(p.model);
			reso = p.reso;
			cut = gf::highModel(p.model) ? d.range(0.3f, 0.45f) : gf::combModel(p.model) ? d.range(0.3f, 0.6f) : gf::thinModel(p.model) ? d.range(0.48f, 0.68f) : d.range(0.52f, 0.82f);
			// An envelope one time in two, upward: the filter opens on the strike.
			if (!gf::highModel(p.model) && d.chance(0.5f)) {
				env = d.range(0.55f, 0.72f);
				dec = d.range(0.25f, 0.55f);
				cut -= 0.06f;
			}
			break;
		}
	}
	out[0] = static_cast<float>(kind < 0 ? static_cast<int>(FK_LADDER) : kind);
	out[1] = cut;
	out[2] = reso;
	out[3] = env;
	out[4] = dec;
}
/// GEN's, on a sound drawn (`s` its controls): the dice of its own; a sound that
/// came with its filter (a kit's) keeps it.
inline void genTrackFilter(float* s, int role, const char* style, uint32_t seed, int t) {
	core::genfilter::Dice d(seed * 0x9E3779B1u ^ (0x46494C00u + static_cast<uint32_t>(t)));
	if (!d.chance(trackFilterChance(role)) || s[soundFx(TF_FTYPE)] >= 0.5f)
		return;
	float f[5];
	drawTrackFilter(f, role, core::genfilter::tasteOf(style), d);
	for (int k = 0; k < 5; k++)
		s[soundFx(kGenFilterParams[k])] = f[k];
}

/// The four controls a MUTATE of the sound moves (TUNE, DECAY, CTRL 1, CTRL 2).
constexpr int kSoundMutParams[4] = {TP_TUNE, TP_DECAY, TP_C1, TP_C2};
/// Control `i` of kSoundMutParams of track `t` moved from `anchor` by up to
/// `amount` x 0.25 (a light MUTATE: 0.3 = 7.5 % of the travel at most).
inline float soundMutated(float anchor, float amount, uint32_t seed, int t, int i) {
	float d = genDice(seed, t, i, 800) - 0.5f;
	float v = anchor + 2.f * d * 0.25f * (amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount));
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

}  // namespace foret
