#pragma once
// (lot 0812C genre) ROSEE: the genres of what Browse lists (core/Genre.hpp).
// A factory climate: the GEN style it sets (Surface::kClimateStyle) and its
// name; a sound of the voice ("bell", "cricket", "glitch") and Plonk's
// presets: their name, else ROSEE's air (psychill, ambient, forest). The
// scenes and the DICE: none. Read, never saved.
#include "../../core/Genre.hpp"
#include "PushRosee.hpp"

namespace pushrosee {

inline uint32_t browseGenres(int i) {
	using namespace core;
	const uint32_t air = genreBit(G_PSYCHILL) | genreBit(G_AMBIENT) | genreBit(G_FOREST);
	if (i < 0 || i >= Surface::browseCount() || Surface::browseGap(i) || i == Surface::kDiceClimate || i == Surface::kDiceSound)
		return 0;
	if (i >= Surface::kPlonkFirst) {
		const uint32_t m = genreOfWord(plonk::factoryPresets()[i - Surface::kPlonkFirst].name);
		return m ? m : air;
	}
	if (i >= Surface::kScenesFirst && i < Surface::kScenesFirst + 8)
		return 0;
	if (i < Surface::kFactoryFirst + kFactoryClimates) {
		const int k = i - Surface::kFactoryFirst;
		return genreOfStyle(gen::kStyleNames[Surface::kClimateStyle[k]]) | genreOfWord(climateRecipe(k).name);
	}
	const int s = i - Surface::kSoundsFirst;
	const uint32_t m = s >= 0 && s < S_COUNT ? genreOfWord(kSoundNames[s]) : 0u;
	return m ? m : air;
}

}  // namespace pushrosee
