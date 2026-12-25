#pragma once
// (lot 0812C genre) BRUME and FRICHE: the genres of what Browse lists
// (core/Genre.hpp). A factory atmosphere: the GEN style it sets and its name;
// a sound of the selected layer: its name and what its engine is ("breath
// drone", "rolling tail"), else BRUME's air (ambient, psychill) or FRICHE's
// (techno, dark). Scenes, EMPTY and the DICE: none. Read, never saved.
#include "../../core/Genre.hpp"
#include "PushBrume.hpp"

namespace pushbrume {

/// The genres of GEN style `s` (gen::Style): the names of no genre's word by hand.
inline uint32_t styleGenres(int s) {
	using namespace core;
	switch (s) {
		case gen::ST_DEEP: return genreBit(G_AMBIENT) | genreBit(G_PSYCHILL);
		case gen::ST_SHIMMER: return genreBit(G_AMBIENT) | genreBit(G_PSYCHILL);
		case gen::ST_CHOIR: return genreBit(G_AMBIENT);
		case gen::ST_RISE: return genreBit(G_PSY) | genreBit(G_PSYCHILL);
		case gen::ST_VOID: return genreBit(G_DARK) | genreBit(G_AMBIENT);
		case gen::ST_FACTORY: return genreBit(G_TECHNO) | genreBit(G_MENTAL);
		default: return genreOfStyle(gen::styleName(s));
	}
}
inline uint32_t browseGenres(const Surface& s, int index) {
	using namespace core;
	if (index < 0)
		return 0;
	if (index < factory::kCount)
		return styleGenres(s.atmosGenStyle(index)) | genreOfWord(s.factoryTable()[index].name);
	const int first = factory::kCount + kScenes + 1;
	if (index < first || index >= Surface::kBrowseDice)
		return 0;  // a scene, EMPTY, the DICE
	const int kind = s.engine.layer[s.selected].want;
	const uint32_t m = genreOfWord(sound(kind, index - first).name) | genreOfWord(kindRole(kind));
	if (m)
		return m;
	return s.friche ? genreBit(G_TECHNO) | genreBit(G_DARK) : genreBit(G_AMBIENT) | genreBit(G_PSYCHILL);
}
/// The genres of style `i` of this machine's own (styleOf).
inline uint32_t machineStyleGenres(bool friche, int i) { return styleGenres(gen::styleOf(friche, i)); }

}  // namespace pushbrume
