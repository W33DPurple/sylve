#pragma once
// (atelier6) The long lists of ONDE on an encoder: Table and Table B (43 choices), Dest of
// the MATRIX (83), the filters' type (28). (2026-12-24, familles) A turn stays in the
// family, then goes to the next; Shift = the next / previous family: machines/onde/Lists.hpp,
// the same for every machine that has ONDE. The numbers in the patch do not move; Source
// has its own (onde::sourceStep). Pure C++17, nothing allocated: the audio thread's.
#include "../onde/Lists.hpp"

namespace atelier {

struct Jump {
	int to = -1;             // the position it goes to, -1 = no families on this setting
	const char* group = "";  // the name of its family
};

/// The turn of param `p` (ONDE's) from position `at`; to = -1: `p` has no families.
inline Jump jumpOf(int p, int at, int delta, bool family = true) {
	Jump j;
	if (!onde::isLinkSource(p))
		j.to = onde::listTurn(p, at, delta, family, &j.group);
	return j;
}

}  // namespace atelier
