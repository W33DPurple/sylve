#pragma once
// (29/12) The settings of core/SoundShape.hpp on the panel of a machine: cells of its editor after the
// ones its pages made (EditorTable::build), so that no cell, no page and no number of before moves.
// The ref of setting `i` of element `el` is ref0 + el * SH_COUNT + i, after every other ref of the
// machine. Its page shows them by key ("3_SHFAMT"); the Push has no encoder for them.
#include "Editor.hpp"
#include "SoundShape.hpp"

namespace core {
namespace shape {

constexpr int refsOf(int elements) { return elements * SH_COUNT; }
constexpr int refOf(int ref0, int el, int i) { return ref0 + el * SH_COUNT + i; }

/// The cells of `list` (n settings, Ctl) for element `el` ("3", or "" for a machine of one sound), said to be on flat page `page`.
inline void addCells(EditorTable& t, int page, int el, const char* pre, int ref0, const int* list, int n) {
	for (int k = 0; k < n && t.count < kEditCellsMax; k++) {
		const int i = list[k];
		if (i < 0 || i >= SH_COUNT)
			continue;
		const Def& d = kDefs[i];
		EditCell cell;
		char key[24];
		if (pre && pre[0])
			std::snprintf(key, sizeof(key), "%s_%s", pre, d.key);
		else
			std::snprintf(key, sizeof(key), "%s", d.key);
		cell.t.set(key, pre, d.name, refOf(ref0, el, i), d.min, d.max, d.steps != nullptr);
		cell.t.page = cell.page = static_cast<int16_t>(page);
		cell.t.tab = static_cast<int8_t>(t.tabs ? t.tabs->tabOf(page) : 0);
		cell.enc = static_cast<int8_t>(k % kEditCols);
		cell.element = static_cast<int8_t>(el);
		cell.def = d.def;
		cell.help = d.hint;
		if (cell.t.stepped)
			cell.kind = cell.positions() <= 3 ? EK_SWITCH : EK_LIST;
		t.c[t.count++] = cell;
	}
}

}  // namespace shape
}  // namespace core
