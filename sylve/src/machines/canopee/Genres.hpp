#pragma once
// (lot 0812C genre) CANOPEE, POLLEN, SOURCE: the genres of a sound of the
// library (core/Genre.hpp), for Browse's filter. Its name first ("RollBas",
// "Dub Skank", "Tekno Voice"); the GEN style it sets when that style is its
// own and not its category's (the Hoover, the Virus leads, POLLEN's clouds,
// SOURCE's voices: itemGenStyle); a name of no genre (an instrument: "EP",
// "Harp") takes its category's (the table below). Read, never saved.
#include "../../core/Genre.hpp"
#include "PushCanopee.hpp"

namespace pushcanopee {

/// The genres of a category, for a name that says none: what he plays it in.
inline uint32_t categoryGenres(int cat) {
	using namespace core;
	switch (cat) {
		case CAT_PAD: return genreBit(G_PSYCHILL) | genreBit(G_AMBIENT);
		case CAT_STRINGS: return genreBit(G_AMBIENT) | genreBit(G_PSYCHILL);
		case CAT_LEAD: return genreBit(G_PSY) | genreBit(G_GOA);
		case CAT_BASS: return genreBit(G_PSY) | genreBit(G_TECHNO);
		case CAT_KEYS: return genreBit(G_DUB) | genreBit(G_DOWNTEMPO);
		case CAT_PLUCK: return genreBit(G_FOREST) | genreBit(G_PSY) | genreBit(G_PSYCHILL);
		case CAT_BELL: return genreBit(G_AMBIENT) | genreBit(G_DOWNTEMPO) | genreBit(G_PSYCHILL);
		case CAT_BRASS: return genreBit(G_DUB) | genreBit(G_TECHNO);
		case CAT_TEXTURE: return genreBit(G_AMBIENT) | genreBit(G_DARK) | genreBit(G_FOREST);
		case CAT_FX: return genreBit(G_PSY) | genreBit(G_DARK) | genreBit(G_TECHNO);
		default: return 0;
	}
}
/// The style itemGenStyle gives a category alone (its last switch).
inline int categoryGenStyle(int cat) {
	LibraryItem it{static_cast<int8_t>(cat), static_cast<int8_t>(kOwnMachine), 0};
	return itemGenStyle(VAR_CANOPEE, it);
}
inline uint32_t itemGenres(int var, const LibraryItem& it, const char* name) {
	uint32_t m = core::genreOfWord(name);
	const int st = itemGenStyle(var, it);
	if (st >= 0 && st < GS_COUNT && st != categoryGenStyle(it.category))
		m |= core::genreOfStyle(kGenStyleNames[st]);
	return m ? m : categoryGenres(it.category);
}

}  // namespace pushcanopee
