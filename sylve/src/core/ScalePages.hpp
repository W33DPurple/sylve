#pragma once
// (2026-11-30, GAMMES) The pages of scales of Push Core's Scales page. Pure
// C++17, no Rack dependency (tests/test_scales.cpp).
//
//   top row of pads   the eight scales of the page shown; page 1 is the eight
//                     moods, at their places of always
//   Left / Right      the page before / after (Shift = the first / the last),
//                     as on Volume and Session: lit = a page that way. The names
//                     of the eight scales show on line 4 for two seconds, and
//                     while Select is held
//   encoder 1         the next scale of the whole list: the page follows
// The page only chooses what the pads are: turning it changes no note. It
// opens on the page of the scale that plays (or waits for the bar), and goes
// to a scale chosen from elsewhere (an encoder, a memory, Undo, a tuning).
#include "LiveCore.hpp"
#include "StepGrammar.hpp"
#include "../push/Push1.hpp"
#include "../theory/Theory.hpp"

#include <cstdio>

namespace scalepages {

/// Whatever a patch, a param or a menu gives: an index of the list.
inline int clampMood(int64_t mood) {
	return mood < 0 ? 0 : (mood >= theory::kMoodCount ? theory::kMoodCount - 1 : static_cast<int>(mood));
}

struct ScalePage {
	int page = 0;

	/// The page of scale `mood`.
	void follow(int mood) { page = clampMood(mood) / theory::kScalesPerPage; }
	/// Left / Right pressed. False: not an arrow.
	bool arrow(push::Button b, bool shift) {
		int p = core::arrowPage(b, shift, page, theory::kScalePages);
		if (p < 0)
			return false;
		page = p;
		return true;
	}
	/// The scale of pad `col` of the top row, -1 none.
	int moodAt(int col) const { return col < 0 || col >= theory::kScalesPerPage ? -1 : page * theory::kScalesPerPage + col; }
	/// The pad of the top row that is scale `mood`, -1 when it is on another page.
	int colOf(int mood) const { return mood >= 0 && mood / theory::kScalesPerPage == page ? mood % theory::kScalesPerPage : -1; }
	/// Encoder 1: a scale a click, over the whole list.
	static int turn(int mood, int delta) { return clampMood(static_cast<int64_t>(clampMood(mood)) + (delta > 0 ? 1 : (delta < 0 ? -1 : 0))); }

	push::Led leftLed() const { return page > 0 ? push::Led::Full : push::Led::Dim; }
	push::Led rightLed() const { return page < theory::kScalePages - 1 ? push::Led::Full : push::Led::Dim; }

	/// The top row: the scale that plays bright, the one asked for the next bar
	/// (`next`, -1 none) blinking. `S`: a surface or a canvas.
	template <typename S>
	void drawRow(S& s, int mood, int next) const {
		for (int c = 0; c < theory::kScalesPerPage; c++) {
			int m = moodAt(c);
			push::PushColor col = static_cast<push::PushColor>(theory::mood(m).padColor);
			s.setPad(push::kPadRows - 1, c, m == mood ? col : push::dim(col));
		}
		int c = next == mood ? -1 : colOf(next);
		if (c >= 0)
			s.setPad(push::kPadRows - 1, c, push::PushColor::White, push::PadAnim::BlinkQuarter, push::PushColor::Off);
	}
	/// Lines 2 and 3: the page over encoder 6, the notes of the scale that plays
	/// in the last block (a long scale takes both lines).
	template <typename S>
	void drawText(S& s, int root, int mood) const {
		char buf[24];
		s.setColumn(1, 5, theory::scalePageName(page));
		std::snprintf(buf, sizeof(buf), "< %d/%d >", page + 1, theory::kScalePages);
		s.setColumn(2, 5, buf);
		const theory::Scale& sc = theory::mood(mood);
		int at = theory::notesText(sc, root, 0, push::kDisplayBlockWidth, buf, sizeof(buf));
		s.setBlock(1, 3, buf);
		theory::notesText(sc, root, at, push::kDisplayBlockWidth, buf, sizeof(buf));
		s.setBlock(2, 3, buf);
	}
	/// Line 4: the names of the eight scales, over their pads.
	template <typename S>
	void drawNames(S& s) const {
		for (int c = 0; c < theory::kScalesPerPage; c++)
			s.setColumn(3, c, theory::mood(moodAt(c)).name);
	}
};

}  // namespace scalepages
