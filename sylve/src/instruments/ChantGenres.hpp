#pragma once
// (lot 0812C genre) CHANT: the genres of a factory phrase (core/Genre.hpp),
// for Browse's filter: its name and its style (its page). The styles of no
// genre's word (SONG, ARPEGGIO, DEEP) by hand. Read, never saved.
#include "../core/Genre.hpp"
#include "ChantPhrase.hpp"

#include <cstring>

namespace chant {

inline uint32_t styleGenres(int st) {
	using namespace core;
	const char* n = style(st).name;
	if (!std::strcmp(n, "SONG"))
		return genreBit(G_PSYCHILL) | genreBit(G_DOWNTEMPO);
	if (!std::strcmp(n, "ARPEGGIO"))
		return genreBit(G_PSY) | genreBit(G_PSYCHILL);
	if (!std::strcmp(n, "DEEP"))
		return genreBit(G_TECHNO) | genreBit(G_DUB);
	// (fusion) FUNK, JAZZ, CLASSIC (corr melodie, M5): their genres are the lot genres' (JAZZFUNK, CLASSIC), by the rule
	return genreOfStyle(n);
}
/// Factory phrase `f`.
inline uint32_t phraseGenres(int f) {
	if (f < 0 || f >= kFactoryCount)
		return 0;
	return core::genreOfWord(kFactory[f].name) | styleGenres(kFactory[f].style);
}

}  // namespace chant
