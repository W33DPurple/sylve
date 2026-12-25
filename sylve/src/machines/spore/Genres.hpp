#pragma once
// (lot 0812C genre) SPORE: the genres of a factory lead (core/Genre.hpp), for
// Browse's filter: its name, what it is, the GEN style it sets (Patches.hpp
// patchGenStyle) and its page (PSY, TEKNO / HARD, CHILL). Pure C++17.
#include <vector>
#include "../../core/Genre.hpp"
#include "Patches.hpp"

#include <algorithm>

namespace spore {

inline uint32_t patchGenresRead(int index) {
	if (index < 0 || index >= factory().count)
		return 0;
	const FactoryPatch& p = factory().p[index];
	uint32_t m = core::genreOfWord(p.name) | core::genreOfWord(p.style);
	m |= core::genreOfStyle(kGenStyleNames[std::max(0, std::min(GS_COUNT - 1, patchGenStyle(p)))]);
	if (index / 8 < kFactoryPages)
		m |= core::genreOfWord(kFactoryPageNames[index / 8]);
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

}  // namespace spore
