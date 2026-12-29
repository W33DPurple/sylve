#pragma once
// (app) An effect of the inserts as the pages name it: its family (0 none, 1 MODFX... the order of InsertFamily), its place
// in the family (the order of the effects).
#include "Insert.hpp"

namespace appcore {
inline int insertPlace(int fx) {
	int n = 0;
	for (int i = core::IFX_NONE + 1; i < fx && i < core::IFX_COUNT; i++)
		n += core::insertSpec(i).family == core::insertSpec(fx).family;
	return n;
}
/// The `n`-th effect of a family (its last one past them), IFX_NONE: no such family.
inline int insertNth(int family, int n) {
	int found = core::IFX_NONE;
	for (int i = core::IFX_NONE + 1; i < core::IFX_COUNT; i++)
		if (core::insertSpec(i).family == family) {
			found = i;
			if (n-- <= 0)
				break;
		}
	return found;
}
}  // namespace appcore
