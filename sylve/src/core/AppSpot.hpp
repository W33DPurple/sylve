#pragma once
// (app) Where a word of a machine's panel is on the screen: the welcome points at it (app/ui/Welcome.cpp).
#include <math.hpp>

namespace appcore {
struct Spots {
	virtual ~Spots() = default;
	/// The button of the bar or the tab named `word`, in the window's own coordinates. False: not there.
	virtual bool spot(const char* word, rack::math::Rect& out) = 0;
};
}  // namespace appcore
