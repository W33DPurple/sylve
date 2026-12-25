#pragma once
// (lot 0812C genre) FORET: the genres of a factory kit (core/Genre.hpp), for
// Browse's filter: its name, the GEN style it sets (GenSound.hpp) and its
// family (Families.hpp; HARD/PSY only when the name says nothing: GABBER is
// not psy). A kit of no genre (ACOUSTIC, ORGANIC): downtempo and psychill.
// Read, never saved. Pure C++17.
#include <vector>
#include "../../core/Genre.hpp"
#include "Families.hpp"
#include "GenSound.hpp"

#include <cstring>

namespace foret {

inline uint32_t kitGenresRead(int kit) {
	if (kit < 0 || kit >= kKits)
		return 0;
	if (!std::strcmp(kitName(kit), "INIT"))
		return 0;  // the empty kit: in ALL only
	uint32_t m = core::genreOfWord(kitName(kit));
	const int st = kitGenStyle(kit);
	if (st >= 0)
		m |= core::genreOfStyle(kGenStyleNames[st]);
	const int fam = kitFamilyOf(kit);
	if (fam >= 0 && (fam != kKitHardPsy || !m))
		m |= core::genreOfWord(kKitFamilyName[fam]);
	if (!m)
		m = core::genreBit(core::G_DOWNTEMPO) | core::genreBit(core::G_PSYCHILL);
	return m;
}

/// The same, read once for all (the first call, made by the module's
/// constructor: never on the audio thread).
inline uint32_t kitGenres(int i) {
	static const std::vector<uint32_t> table = [] {
		std::vector<uint32_t> t(static_cast<size_t>(kKits));
		for (int k = 0; k < kKits; k++)
			t[static_cast<size_t>(k)] = kitGenresRead(k);
		return t;
	}();
	return i >= 0 && i < static_cast<int>(table.size()) ? table[static_cast<size_t>(i)] : 0u;
}

}  // namespace foret
