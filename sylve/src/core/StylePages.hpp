#pragma once
// (v1 cohérence, 2026-11-23) THE STYLES OF GEN, A PAGE OF EIGHT: one rule for
// every machine (the charter, "Ultime" § 1; tests/test_charte.cpp).
//
//   Shift + New held + a pad of row 1   GEN in style n of the page shown
//   Shift + New held + Left / Right     the page of styles before / after
//                                       (the display names its eight)
//
// The pages follow the order of the machine's styles (its GEN page, encoder 1
// Style): page 1 = styles 1-8 (the eight of before: a hand that never turns
// the page plays what it always played), page 2 = 9-16... Each press of
// Shift + New starts on page 1. A machine with eight styles or fewer has one
// page: the arrows say so and do nothing. FORET keeps its row 3 (= page 2) as
// it was. Pure C++17, nothing allocated, no Rack header.
//
// (02/12) showStylePage(): while New is held, the machine takes the arrows
// (Push Core forwards Left / Right only to a machine that asks, Canvas::arrows:
// without it, page 2 and after were out of reach) and names the eight styles of
// the page on the display, each over its pad of row 1.
//
// (lot 1212 styles) TWO ROWS: row 3 (Shift + New held + a pad of row 3)
// shows the page after the one shown (styleAtRow3): sixteen styles in view,
// at the same place on every machine (FORET's row 3 was its page 2 already).
// The arrows still turn one page of eight: row 1 plays what it always
// played; row 3 is the next eight, and on the last page it is dark (its pads
// do what they did). The display names row 1 on line 3, row 3 on line 4.
#include "StepGrammar.hpp"

#include <cstddef>
#include <cstdio>

namespace core {

constexpr int kStylesPerPage = 8;

struct StylePager {
	int page = 0;
	static int pages(int count) { return count <= 0 ? 1 : (count + kStylesPerPage - 1) / kStylesPerPage; }
	/// Shift + New pressed: page 1.
	void reset() { page = 0; }
	/// An arrow while Shift + New is held (dir -1 / +1): true = the page moved.
	bool turn(int dir, int count) {
		int last = pages(count) - 1;
		int to = page + (dir < 0 ? -1 : 1);
		to = to < 0 ? 0 : (to > last ? last : to);
		bool moved = to != page;
		page = to;
		return moved;
	}
	/// The style under pad `col` of row 1 on the page shown; -1 = none there.
	int styleAt(int col, int count) const {
		int s = page * kStylesPerPage + col;
		return col >= 0 && col < kStylesPerPage && s >= 0 && s < count ? s : -1;
	}
	/// (lot 1212 styles) The style under pad `col` of row 3: the page after
	/// the one shown; -1 = none there (the last page: row 3 dark).
	int styleAtRow3(int col, int count) const {
		int s = (page + 1) * kStylesPerPage + col;
		return col >= 0 && col < kStylesPerPage && s >= 0 && s < count ? s : -1;
	}
	/// "STYLES 3/5 PSYFULL..BREAKS" (the first and the last of the page) in
	/// `out`: it fits the 34 characters of a message.
	template <typename NameOf>
	void say(char* out, size_t size, int count, NameOf nameOf) const {
		if (!size)
			return;
		int first = styleAt(0, count), last = first;
		for (int c = 1; c < kStylesPerPage; c++)
			if (styleAt(c, count) >= 0)
				last = styleAt(c, count);
		if (first < 0)
			std::snprintf(out, size, "STYLES %d/%d", page + 1, pages(count));
		else
			std::snprintf(out, size, "STYLES %d/%d %.8s..%.8s", page + 1, pages(count), nameOf(first), nameOf(last));
	}
};

/// (02/12) New held: the arrows taken with their LEDs (pageArrows), "GEN 2/3:
/// pad of row 1" on line 2 of the display, the names of the page on line 3,
/// each over its pad of row 1 (nameOf(style) = the name of the style shown).
template <typename NameOf>
inline void showStylePage(Canvas& cv, const StylePager& pager, int count, NameOf nameOf) {
	const int pages = StylePager::pages(count);
	pageArrows(cv, pager.page, pages);
	char head[32];
	const bool row3 = pager.styleAtRow3(0, count) >= 0;  // (lot 1212 styles)
	std::snprintf(head, sizeof(head), row3 ? "GEN %d/%d: pad of row 1 or 3" : "GEN %d/%d: pad of row 1", pager.page + 1, pages);
	cv.setLine(1, head);
	for (int col = 0; col < kStylesPerPage; col++) {
		const int st = pager.styleAt(col, count);
		cv.setColumn(2, col, st < 0 ? "" : nameOf(st));
		if (row3) {  // (lot 1212 styles) row 3's names on line 4
			const int s3 = pager.styleAtRow3(col, count);
			cv.setColumn(3, col, s3 < 0 ? "" : nameOf(s3));
		}
	}
}
/// (lot 1212 styles) Row 3's pads while New is held: the styles of the page
/// after (styleAtRow3), the current one white, the others `hue`; a pad with
/// no style is left as the machine drew it. `current`: the style GEN uses,
/// in the pager's order (-1 none).
inline void drawStyleRow3(Canvas& cv, const StylePager& pager, int count, int current, push::PushColor hue) {
	for (int col = 0; col < kStylesPerPage; col++) {
		const int st = pager.styleAtRow3(col, count);
		if (st >= 0)
			cv.setPad(2, col, st == current ? push::PushColor::White : hue);
	}
}

}  // namespace core
