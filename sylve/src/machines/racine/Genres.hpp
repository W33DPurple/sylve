#pragma once
// (lot 0812C genre) RACINE: the genres of a factory patch (core/Genre.hpp),
// for Browse's filter: its name, what it is ("trap 808, long and gliding"),
// the GEN style it sets (BrowseStyles.hpp); the tempo it is meant for when
// none says one. Read, never saved. Pure C++17.
#include <vector>
#include "../../core/Genre.hpp"
#include "BrowseStyles.hpp"

namespace racine {

/// (lot 0812F finitions) The genres a patch's settings say: its tempo (PSY
/// from 135, TECHNO from 118, DOWNTMPO under it); slow, a dark filter (Cutoff
/// 0.4 or less): DUB too; slow, long held notes (Sustain 0.9 and Release 0.3
/// or more): PSYCHILL too.
inline uint32_t patchGenresOfSettings(const FactoryPatch& p) {
	const bool slow = p.bpm < 118.f;
	uint32_t m = p.bpm >= 135.f ? core::genreBit(core::G_PSY) : !slow ? core::genreBit(core::G_TECHNO) : core::genreBit(core::G_DOWNTEMPO);
	if (slow && p.v[S_CUTOFF] <= 0.4f)
		m |= core::genreBit(core::G_DUB);
	if (slow && p.v[S_SUSTAIN] >= 0.9f && p.v[S_RELEASE] >= 0.3f)
		m |= core::genreBit(core::G_PSYCHILL);
	return m;
}

inline uint32_t patchGenresRead(int index) {
	if (index < 0 || index >= factory().count)
		return 0;
	const FactoryPatch& p = factory().p[index];
	const uint32_t said = core::genreOfWord(p.name) | core::genreOfWord(p.style);
	uint32_t m = said;
	const int st = patchBrowseStyle(index);
	if (st >= 0)
		m |= core::genreOfStyle(kGenStyleNames[st]);
	// (lot 0812F finitions) No genre clear: neither its name nor what it is
	// says one, and Browse's style gave CLUB only (a "Fat Moog", a "Square"
	// found under CLUB alone) or nothing: its settings add theirs.
	if (!said && (!m || (m & ~core::kGenreClubs) == 0))  // (corr genres) CLUB or one of its families
		m |= patchGenresOfSettings(p);
	return m;
}

/// The same, read once for all (the first call, made by the module's
/// constructor: never on the audio thread).
inline uint32_t patchGenres(int i) {
	static const std::vector<uint32_t> table = [] {
		std::vector<uint32_t> t(static_cast<size_t>(factory().count));
		for (int k = 0; k < factory().count; k++)
			t[static_cast<size_t>(k)] = patchGenresRead(k);
		return t;
	}();
	return i >= 0 && i < static_cast<int>(table.size()) ? table[static_cast<size_t>(i)] : 0u;
}

}  // namespace racine
