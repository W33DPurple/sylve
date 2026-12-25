#pragma once
// RACINE (v9 gen browse, 2026-11-23): Browse and GEN speak of the same styles.
// The owner: "dans GEN je devrais avoir la même chose que dans Browse, ou en
// tout cas, si un Browse est choisi, qu'il soit aussi dans PAS". A factory
// sound loaded from Browse sets GEN's Style (PAS 2/6) to its own; a sound of no
// genre of GEN's takes the nearest (the display says "(nearest)"). Browse's
// pages are by sound (SUB, ANALOG, ACID / PSY...), not by genre: each patch
// says its style here, by its name (the indices of the factory never move).
// Every style but FREE (no genre) has at least one sound (tests); the ten that
// had none were made by GEN (Patches.hpp, pages 10 and 11).
// Pure C++17, no Rack header.
#include "Generator.hpp"
#include "Patches.hpp"

#include <cstring>

namespace racine {

struct PatchStyle {
	const char* name;  // the factory patch's name
	int style;         // GenStyle
	bool exact;        // the patch is that genre (else the nearest style)
};

constexpr PatchStyle kPatchStyles[] = {
	// page 1 SUB
	{"Pure Sub", GS_TECHNO, false},   // a sine; its line: techno octaves
	{"Trap 808", GS_TRAP, true},
	{"808 Dist", GS_DRILL, true},     // distorted drill 808
	{"HeldSub", GS_DOWNTEMPO, false}, // held sub under a pad, 80
	{"Dembow", GS_BAILE, false},      // reggaeton: the nearest club rhythm of GEN's
	{"Dub Sub", GS_DUB, true},
	{"OneDrop", GS_REGGAE, true},
	{"Deep Sin", GS_KWAITO, false},   // a round deep-house sine
	// page 2 ANALOG
	{"MoogFunk", GS_FUNK, true},
	{"Fat Moog", GS_FUNK, false},
	{"Disco", GS_DISCO, true},
	{"Motown", GS_FUNK, false},
	{"Saw Bass", GS_TECHNO, false},
	{"PWM 101", GS_SYNTH, false},
	{"Square", GS_SYNTH, false},
	{"Hollow", GS_OFFBEAT, false},
	// page 3 ACID / PSY
	{"Acid 303", GS_ACID, true},
	{"Acid Sqk", GS_MENTAL, true},   // (lot 0812D mental) the squelch driven: MENTAL's (GS_ACID before)
	{"AcidSlow", GS_ACID, true},
	{"Acid Sq", GS_ACIDCORE, true},   // (lot 0812D mental) ACIDCORE's (GS_ACID before; Acid 303 and AcidSlow stay ACID's)
	{"PsyRoll", GS_ROLLING, true},
	{"PsyTight", GS_PSYFULL, false},  // psy, short and clicking
	{"Goa", GS_GALLOP, true},         // goa gallop: GALLOP's own line
	{"TechRmbl", GS_RUMBLE, true},
	// page 4 DIGITAL
	{"FM Bass", GS_TECHNO, true},
	{"Rubber", GS_FUNK, false},
	{"DX Slap", GS_FUNK, false},
	{"Electro", GS_ELECTRO, true},
	{"DeepHous", GS_HOUSE, true},
	{"Minimal", GS_MINIMAL, true},
	{"PPG Bass", GS_MINIMAL, false},
	{"SyncBass", GS_ELECTRO, true},
	// page 5 HEAVY
	{"Reese", GS_REESE, true},
	{"Neuro", GS_DNB, false},         // rolling neurofunk at 172
	{"Dubstep", GS_DUBSTEP, true},
	{"Wobble", GS_DUBSTEP, true},
	{"Garage", GS_GARAGE, true},
	{"Growl", GS_BREAKS, false},      // a sync growl at 140, broken
	{"Dist Saw", GS_EBM, false},      // an overdriven saw at 130
	{"Fuzz Sq", GS_UKFUNKY, false},
	// page 6 PLUCK / POP
	{"Upright", GS_WALKING, true},
	{"Fingered", GS_FUNK, false},
	{"Picked", GS_DISCO, false},
	{"Wood", GS_MINIMAL, false},
	{"SynthPop", GS_SYNTH, true},
	{"Trance", GS_GOA, false},        // trance off the kick
	{"Organ", GS_WALKING, false},
	{"Donk", GS_BOUNCE, true},        // the donk of hard bounce
	// page 7 WAVES / FILTERS
	{"CZ Bass", GS_ELECTRO, true},
	{"CZ Reso", GS_ACID, false},
	{"West", GS_MINIMAL, false},
	{"Bongo", GS_AMAPIANO, false},    // a struck gate that rings: the log drum's nearest
	{"X-Growl", GS_DNB, false},
	{"JP Pro", GS_OFFBEAT, false},
	{"Talker", GS_RUMBLE, false},
	{"Hi Pass", GS_GARAGE, false},
	// page 8 MONOSYNTHS
	{"MS-20 Sq", GS_ACID, false},
	{"SEM Bass", GS_FUNK, false},
	{"OdySync", GS_TECHNO, false},
	{"ProOne", GS_RUMBLE, false},
	{"101 Sub", GS_MINIMAL, false},
	{"MonoPoly", GS_OFFBEAT, false},
	{"2600 Fat", GS_PSYCHILL, false}, // round, held, on the dub line
	{"MonoStck", GS_ROLLING, false},
	// page 9 DRUM BASS
	{"BIA Kick", GS_KICKBASS, true},  // a kick that is the bass
	{"BIA Boom", GS_PHONK, false},    // a long boom, an 808 of its own
	{"BIA Tom", GS_AFROHOUSE, true},  // the root like a tom
	{"BIA Ring", GS_MINIMAL, false},
	{"SubHarm", GS_RUMBLE, false},
	{"DPO Fold", GS_ACID, false},
	{"NeuroTbl", GS_DNB, false},
	{"Yoy Wob", GS_DUBSTEP, true},
	// page 10 MORE / PSY
	{"FingrBas", GS_FUNK, false},
	{"BridgBas", GS_FUNK, true},
	{"VirusPsy", GS_PSYFULL, true},   // the full-on bass
	{"WaspDirt", GS_TRIBACID, false},
	{"KickRmbl", GS_HARDTECH, true},  // hard techno
	{"DARKPSY", GS_DARKPSY, true},    // (v9) made by GEN for these styles
	{"FOREST", GS_FOREST, true},
	{"HI-TECH", GS_HITECH, true},
	// page 11 HARD / CLUB
	{"AMBIENT", GS_AMBIENT, true},
	{"TEKNO", GS_TEKNO, true},
	{"HARDTEK", GS_HARDTEK, true},
	{"HARDCORE", GS_HARDCORE, true},
	{"HARDSTYL", GS_HARDSTYLE, true},
	{"GQOM", GS_GQOM, true},
	{"JERSEY", GS_JERSEY, true},
	{"PulsarBs", GS_PSYCHILL, false},  // (lot 0312) GEN draws PULSAR in PSYCHILL
	{"Morsing", GS_PSYCHILL, false},  // (lot 0312) the jaw harp
};
constexpr int kPatchStyleCount = sizeof(kPatchStyles) / sizeof(kPatchStyles[0]);

/// The entry of factory patch `index`, nullptr = none (out of range, or a patch with no style).
inline const PatchStyle* patchStyleEntry(int index) {
	const Factory& f = factory();
	if (index < 0 || index >= f.count)
		return nullptr;
	for (const PatchStyle& e : kPatchStyles)
		if (!std::strcmp(e.name, f.p[index].name))
			return &e;
	return nullptr;
}
/// GEN's style for factory patch `index`: -1 = none (GEN's style stays).
inline int patchBrowseStyle(int index) {
	const PatchStyle* e = patchStyleEntry(index);
	return e ? e->style : -1;
}
inline bool patchBrowseExact(int index) {
	const PatchStyle* e = patchStyleEntry(index);
	return e && e->exact;
}

}  // namespace racine
