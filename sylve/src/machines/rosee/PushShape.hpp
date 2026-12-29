#pragma once
#include "../../core/SoundShape.hpp"
#include "../../core/ShapeCells.hpp"
#include "../../core/ModIn.hpp"

// The same eight-column pages on ROSEE, RECOLTE and BRUME / FRICHE.
namespace pushshape {
using namespace core::shape;
constexpr int filter[8] = {SH_FAMT, SH_FATK, SH_FDEC, SH_FSUS, SH_FREL, SH_DRIVE, SH_DTYPE, SH_DPLACE};
constexpr int fold[8] = {SH_FOLD, SH_FSYM, SH_FLEVEL, SH_FVEL, SH_FTYPE, SH_FPLACE, -1, -1};

// The app resolves gestures by the same keys as the panel. Append after all old targets.
inline void addTargets(core::ModTable& table, int base, int elements, const int* list, int count, int filterPage, int ampPage) {
	for (int el = 0; el < elements; ++el) {
		char pre[4];
		std::snprintf(pre, sizeof(pre), "%d", el + 1);
		for (int k = 0; k < count; ++k) {
			const int i = list[k];
			const Def& d = kDefs[i];
			char key[24];
			std::snprintf(key, sizeof(key), "%s_%s", pre, d.key);
			core::ModTarget m;
			m.set(key, pre, d.name, refOf(base, el, i), d.min, d.max, d.steps != nullptr);
			const bool amp = i >= SH_ATK && i <= SH_REL;
			table.add(m, amp ? core::TAB_AMPLI : core::TAB_FILTRE, amp ? ampPage : filterPage);
		}
	}
}

inline void value(int i, float v, char* out, size_t size) {
	v = clampCtl(i, v);
	float seconds;
	if (i == SH_ATK || i == SH_FATK)
		seconds = ownpoly::addedAttack(v);
	else if (i == SH_DEC || i == SH_FDEC)
		seconds = ownpoly::addedFall(v);
	else if (i == SH_FREL || (i == SH_REL && v > 0.f))
		seconds = ownpoly::addedRelease(v);
	else if (i == SH_HOLD && v < 0.995f)
		seconds = 2.f * v * v;
	else if (!isSwitch(i) && i != SH_HOLD && i != SH_REL) {
		std::snprintf(out, size, kDefs[i].min < 0.f ? "%+.1f%%" : "%.1f%%", static_cast<double>(100.f * v));
		return;
	}
	else {
		text(i, v, out, size);
		return;
	}
	std::snprintf(out, size, "%d ms", static_cast<int>(std::lround(1000.f * seconds)));
}
}  // namespace pushshape
