#pragma once
// The note a step tapped in Clip takes (ATELIER, LISIERE): the last key played, always in
// the key of the rack. Never played: the root (it was a C whatever the key was); the key
// changed since: the nearest note of the new one. Pure C++17, no Rack header.
#include "../../theory/Theory.hpp"

namespace atelier {

struct PenKey {
	const theory::Scale* scale = nullptr;
	int root = -1;
	/// The key now, before a step is written: `pens`, `n` of them, put in it when it changed.
	void follow(const theory::Scale* sc, int r, int* pens, int n) {
		if (!sc || (sc == scale && r == root))
			return;
		for (int i = 0; i < n; i++)
			pens[i] = scale ? theory::quantize(*sc, r, pens[i]) : pens[i] + r;  // the first key: the pens are C's
		scale = sc;
		root = r;
	}
};

}  // namespace atelier
