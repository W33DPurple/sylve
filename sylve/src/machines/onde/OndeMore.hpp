#pragma once
// (app) ONDE as a sound of RACINE and SPORE, for the page of the machine (core/AppMore.hpp): on the Push its settings are
// fifteen pages of SOURCE; its page has them too. Those the machine plays itself (its filter, its AMP) and the levels (its
// NATIVE settings) are not there twice. Keys "<pre>_OWN_ONDE<p>".
#include "../../core/AppMore.hpp"
#include "OndeBass.hpp"

namespace onde {
namespace bass {
inline bool ownKnob(int p) { return p >= 0 && p < P_COUNT && !owned(p) && !keptParam(p) && levelOf(p) < 0; }
/// Numbers k0 + p. `off` = the sound (Son::ond), `pages` = the n pages of kPageParams the machine has.
inline void more(appcore::MoreList& o, int k0, const std::string& pre, const float* off, const int* pages, int n) {
	static const std::unique_ptr<Engine> view(new Engine);  // its words, never played: the UI's
	const auto put = [&](int p, const std::string& name) {
		if (!ownKnob(p))
			return;
		const ParamDef& d = params()[p];
		o.add(appcore::wordKept(pre + "_OWN_ONDE" + std::to_string(p)), appcore::wordKept(name), d.lo, d.hi, valueOf(nullptr, p), d.stepped, [off, p] { return valueOf(off, p); }, o.sets(k0 + p))
			.words = [off, p](float v) {
				char b[24] = {};
				valuesOf(off, view->v);  // the table a position is read in
				view->textOf(p, v, b, sizeof(b));
				return std::string(b);
			};
	};
	for (int q = 0; q < n; q++) {
		const int* at = kPageParams[pages[q]];
		if (at[0] != V_SRC) {
			o.page = appcore::wordKept(std::string("ONDE:") + kPageNames[pages[q]]);
			for (int i = 0; i < 8; i++)
				if (at[i] >= 0 && at[i] < P_COUNT)
					put(at[i], params()[at[i]].name);
			continue;
		}
		static const char* const kWord[LK_COUNT] = {"From", "To", "Amount", "Curve"};
		for (int l = 0; l < kLinks; l++) {  // the page shows one link at a time: here all of them, four a page
			o.page = appcore::wordKept("ONDE:LINKS " + std::to_string(4 * (l / 4) + 1) + "-" + std::to_string(4 * (l / 4) + 4));
			for (int k = 0; k < LK_COUNT; k++)
				put(linkP(l, k), std::to_string(l + 1) + " " + kWord[k]);
		}
		o.page = "ONDE:CHANCE";
		for (int i = 0; i < 8; i++)
			if (at[i] >= 0 && at[i] < P_COUNT)
				put(at[i], params()[at[i]].name);
	}
	o.page = "";
}
/// Setting `p` of the sound `off` to `x`, as an encoder of its pages (audio thread).
inline bool ownSet(float* off, int p, float x) {
	if (!ownKnob(p))
		return false;
	const ParamDef& d = params()[p];
	float v[P_COUNT];
	valuesOf(off, v);
	x = shapesTurn(v, p, v[p], clampf(x, d.lo, d.hi));  // ANALOG's Pos stops on its shapes; a hand on it reads them pure
	if (v[P_SHAPES] > 0.5f)
		off[P_SHAPES] = offsetOf(P_SHAPES, 1.f);
	off[p] = offsetOf(p, clampf(x, d.lo, d.hi));
	return true;
}
}  // namespace bass
}  // namespace onde
