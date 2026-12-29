#pragma once
// (app) The Xpander's matrix for the page of a machine (core/AppMore.hpp): on the Push it is a page of its own, one slot at a
// time; the page of RACINE, SPORE, BRUME and FRICHE shows all of it, five slots a page. Keys "<pre>_OWN_XPM<k>".
#include "../../core/AppMore.hpp"
#include "XpanderMatrix.hpp"

namespace racine {
namespace xpm {
struct At {
	int f, it;
};
constexpr int kAts = 3 * kSlots + 5 * kLfos + 5 * kEnvs + kRamps + 2;
/// Setting `k` of the whole matrix: its field, its item.
inline At at(int k) {
	static const int slot[3] = {F_SRC, F_DST, F_AMT}, lfo[5] = {F_SHAPE, F_RATE, F_DELAY, F_SYNC, F_FAST}, env[5] = {F_EDELAY, F_ATK, F_DEC, F_SUS, F_REL};
	if (k < 3 * kSlots)
		return {slot[k % 3], k / 3};
	k -= 3 * kSlots;
	if (k < 5 * kLfos)
		return {lfo[k % 5], k / 5};
	k -= 5 * kLfos;
	if (k < 5 * kEnvs)
		return {env[k % 5], k / 5};
	k -= 5 * kEnvs;
	return k < kRamps ? At{F_RAMP, k} : At{k == kRamps ? F_LAGSRC : F_LAGRATE, 0};
}
/// Numbers k0 to k0 + kAts - 1. `get(f, it)` = the field now, `text(f, it, v, out, size)` = its words at `v`.
inline void more(appcore::MoreList& o, int k0, const std::string& pre, const std::function<int(int, int)>& get, const std::function<void(int, int, int, char*, int)>& text) {
	static const char* const kSlotWords[3] = {"From", "To", "Amount"};
	float d[kCodes];
	defaults(d);
	for (int k = 0; k < kAts; k++) {
		const At a = at(k);
		std::string page, name = std::to_string(a.it + 1) + " ";
		if (a.f == F_SRC || a.f == F_DST || a.f == F_AMT) {
			const int g = 5 * (a.it / 5);
			page = "MATRIX:SLOTS " + std::to_string(g + 1) + "-" + std::to_string(g + 5);
			name += kSlotWords[k % 3];
		}
		else if (a.f == F_RAMP || fieldIsGlobal(a.f)) {
			page = "MATRIX:RAMPS + LAG";
			name = a.f == F_RAMP ? "Ramp " + std::to_string(a.it + 1) : kFieldNames[a.f];
		}
		else {
			page = std::string(k < 3 * kSlots + 5 * kLfos ? "MATRIX:LFO " : "MATRIX:ENV ") + (a.it < 3 ? "1-3" : "4-5");
			name += kFieldNames[a.f];
		}
		const bool steps = a.f == F_SRC || a.f == F_DST || a.f == F_LAGSRC || a.f == F_SHAPE || a.f == F_SYNC || a.f == F_FAST;
		o.page = appcore::wordKept(page);
		o.add(appcore::wordKept(pre + "_OWN_XPM" + std::to_string(k)), appcore::wordKept(name), 0.f, static_cast<float>(fieldMax(a.f)), static_cast<float>(getField(d, a.f, a.it)), steps,
		      [get, a] { return static_cast<float>(get(a.f, a.it)); }, o.sets(k0 + k))
			.words = [text, a](float v) {
				char b[24] = {};
				text(a.f, a.it, static_cast<int>(std::lround(v)), b, sizeof(b));
				return std::string(b);
			};
	}
	o.page = "";
}
}  // namespace xpm
}  // namespace racine
