#pragma once
// (2026-12-24, familles) The long lists of ONDE turned by families, for every machine
// that has it on its pages (ATELIER, LISIERE, CANOPEE, RACINE, SPORE): Table and Table
// B (43), the filters (28), the Source (sourceStep) and the Dest (83) of the MATRIX. A
// turn stays in the family, then the next one; Shift = the next / previous family. The
// numbers in the patch do not move. Pure C++17, nothing allocated: the audio thread's.
#include "../../core/Families.hpp"
#include "Onde.hpp"

namespace onde {

enum DestFamily : uint8_t { DF_OFF, DF_PITCH, DF_OSC1, DF_OSC2, DF_OSC3, DF_SUB, DF_F1, DF_F2, DF_MIX, DF_LFO, DF_LINKS, DF_FOLD, DF_MORPH, DF_COUNT };
constexpr const char* kDestFamilies[DF_COUNT] = {"OFF",   "PITCH",    "OSC 1", "OSC 2",    "OSC 3", "SUB NOIS", "FILTER 1", "FILTER 2",
                                                 "MIX",   "LFO RATE", "LINKS", "FOLD",     "MORPH"};
inline int destFamily(int i) {
	const int p = i > 0 && i < kDestCount ? dests()[i].param : -1;
	if (p < 0 && p != kPitch)
		return DF_OFF;
	if (p == kPitch)
		return DF_PITCH;
	if (p < P_SUBLVL)
		return DF_OSC1 + p / OP_COUNT;
	if (p < P_F1)
		return DF_SUB;
	if (p < P_ROUTE)
		return p < P_F2 ? DF_F1 : DF_F2;
	if (p == P_FMIX || p == P_FSPREAD || p == P_LEVEL)
		return DF_MIX;
	if (p >= P_OFOLD && p < P_LINKS)
		return DF_FOLD;
	if (p >= P_LINKS && p < P_LAW)
		return DF_LINKS;
	return p >= P_TMORPH && p < P_TMORPH + kOsc ? DF_MORPH : p >= P_FMORPH && p < P_FMORPH + 2 ? DF_MORPH : DF_LFO;
}
constexpr bool isLinkSource(int p) { return p == V_SRC || p == V_AUX || (p >= P_LINKS && p < P_LAW && (p - P_LINKS) % LK_COUNT == LK_SRC) || (p >= P_LINKAUX && p < P_LINKAUX + kLinks); }
constexpr bool isLinkDest(int p) { return p == V_DST || (p >= P_LINKS && p < P_LAW && (p - P_LINKS) % LK_COUNT == LK_DST); }

/// The two lists of the MATRIX for a menu on the panel, by how many choices the cell has.
constexpr const char* kSourceFamilies[] = {"OFF",      "VEL",      "ENV",      "LFO",  "MACROS",  "PLAY",
                                           "MACHINE",  "RACK MAC", "ENV OF",   "LFO OF", "SEVE", "LUCIOLE", "MORE"};
inline core::families::List menuList(int positions) {
	static_assert(kDestCount != SRC_COUNT && SRC_COUNT <= core::families::kMax, "the lists of the MATRIX");
	constexpr int kF = static_cast<int>(sizeof(kSourceFamilies) / sizeof(kSourceFamilies[0]));
	if (positions == kDestCount) {
		static uint8_t fam[kDestCount];
		for (int i = 0; i < kDestCount; i++)
			fam[i] = static_cast<uint8_t>(destFamily(i));
		return core::families::List{fam, kDestCount, DF_COUNT, kDestFamilies};
	}
	if (positions == SRC_COUNT) {
		static uint8_t fam[SRC_COUNT];
		const SourceOrder& o = sourceOrder();
		for (int s = 0; s < SRC_COUNT; s++) {
			const int f = o.family[o.rank[s]];
			fam[s] = static_cast<uint8_t>(f < kF ? f : kF - 1);
		}
		return core::families::List{fam, SRC_COUNT, kF, kSourceFamilies};
	}
	return core::families::List();
}

/// Param `p` (or V_SRC, V_DST) at position `at`, turned; -1: no long list, the caller's
/// own law. `group` (may be null): the family it lands in, "" when it has no name.
inline int listTurn(int p, int at, int delta, bool family, const char** group = nullptr) {
	if (group)
		*group = "";
	if (isLinkSource(p))
		return sourceStep(at, delta, family);
	if (isLinkDest(p)) {
		uint8_t fam[kDestCount];
		static_assert(kDestCount <= core::families::kMax, "the destinations of the MATRIX");
		for (int i = 0; i < kDestCount; i++)
			fam[i] = static_cast<uint8_t>(destFamily(i));
		const core::families::List l{fam, kDestCount, DF_COUNT, kDestFamilies};
		const int to = core::families::turn(l, at, delta, family);
		if (group)
			*group = l.name(to);
		return to;
	}
	if (p == P_DRIVEX || p == P_DRIVEX + 1) {  // a Drive's type: the nine before the filter, then the nine after
		static constexpr const char* kPlaces[] = {"BEFORE F", "AFTER F"};
		uint8_t fam[kDrivePlaces];
		for (int i = 0; i < kDrivePlaces; i++)
			fam[i] = static_cast<uint8_t>(i & 1);
		const core::families::List l{fam, kDrivePlaces, 2, kPlaces};
		const int to = core::families::turn(l, at, delta, family);
		if (group)
			*group = l.name(to);
		return to;
	}
	if (p < 0 || p >= P_COUNT || !params()[p].stepped || !params()[p].steps)
		return -1;
	int to = at;
	if (!core::families::stepsTurn(params()[p].steps, to, delta, family))
		return -1;
	if (group)
		if (const char* g = core::families::stepsFamily(params()[p].steps, to))
			*group = g;
	return to;
}

}  // namespace onde
