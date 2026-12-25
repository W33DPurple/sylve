#pragma once
// What the display says on demand: the names of the buttons that have no text
// of their own on the Push.
//
// An instrument declares, in a Legend, a short name (and the current value) of
// each button of the row above the pads and of each scene button, for its plain
// layer and for its Shift layer. The Guide then draws, over the three display
// lines the instrument owns:
//   Select held   the names of the plain layer (nothing when the instrument
//                 declares none);
//   Shift held    the names of the Shift layer (nothing when the instrument has
//                 none; and not while an encoder is touched or was just turned:
//                 Shift is also the fine adjustment, the values must stay);
//   after a press on the lower row or on a scene button, and after say():
//                 "name: value", or the text, for two seconds on the right of
//                 the first line.
// Pure C++17, no allocation: fixed buffers, filled at every redraw.
#include "Shared.hpp"
#include "Fence.hpp"  // (corr2 surface) no word on a slot of the display

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace core {

/// Names and values of the sixteen buttons of one layer.
struct Legend {
	static constexpr int kText = push::kDisplayColumnWidth;  // 8 characters
	char lower[push::kRowButtons][kText + 1];
	char lowerValue[push::kRowButtons][kText + 1];
	char scene[push::kSceneButtons][kText + 1];
	char sceneValue[push::kSceneButtons][kText + 1];
	/// One line about what the layer does elsewhere (pads, strip, Delete...),
	/// and a second one, shown when a line is left.
	/// (Longer than a line so that a test can tell a hint that does not fit.)
	static constexpr int kHintRoom = 96;
	char hint[kHintRoom];
	char hint2[kHintRoom];
	/// The eight scene buttons do one thing that a hint line says ("scene =
	/// fill-in variation"): their names are not drawn, only shown after a press.
	bool sceneCompact;

	Legend() { clear(); }
	void clear() {
		std::memset(lower, 0, sizeof(lower));
		std::memset(lowerValue, 0, sizeof(lowerValue));
		std::memset(scene, 0, sizeof(scene));
		std::memset(sceneValue, 0, sizeof(sceneValue));
		hint[0] = hint2[0] = 0;
		sceneCompact = false;
	}
	static void put(char* dst, const char* text) { std::snprintf(dst, kText + 1, "%s", text ? text : ""); }
	void setLower(int i, const char* name, const char* value = "") {
		if (i < 0 || i >= push::kRowButtons)
			return;
		put(lower[i], name);
		put(lowerValue[i], value);
	}
	void setScene(int i, const char* name, const char* value = "") {
		if (i < 0 || i >= push::kSceneButtons)
			return;
		put(scene[i], name);
		put(sceneValue[i], value);
	}
	/// A value that is a number: setLowerF(2, "LENGTH", "%d", 12).
	void setLowerF(int i, const char* name, const char* fmt, ...) {
		char buf[kText + 1];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(buf, sizeof(buf), fmt, ap);
		va_end(ap);
		setLower(i, name, buf);
	}
	void setSceneF(int i, const char* name, const char* fmt, ...) {
		char buf[kText + 1];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(buf, sizeof(buf), fmt, ap);
		va_end(ap);
		setScene(i, name, buf);
	}
	void setHint(const char* fmt, ...) {
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(hint, sizeof(hint), fmt, ap);
		va_end(ap);
	}
	void setHint2(const char* fmt, ...) {
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(hint2, sizeof(hint2), fmt, ap);
		va_end(ap);
	}
	bool anyLower() const {
		for (const auto& n : lower)
			if (n[0])
				return true;
		return false;
	}
	bool anyLowerValue() const {
		for (const auto& n : lowerValue)
			if (n[0])
				return true;
		return false;
	}
	bool anyScene(int first = 0, int last = push::kSceneButtons) const {
		for (int i = first; i < last; i++)
			if (scene[i][0])
				return true;
		return false;
	}
	bool empty() const { return !anyLower() && !anyScene() && !hint[0] && !hint2[0]; }
};

/// The three lines of a legend:
///   line 2   the lower row, one name per column, over its button;
///   scene buttons, four per line as "3 NAME value" (1 = the top button): the
///            top four on line 0 and the bottom four on line 1, or on line 0
///            alone when only one half has names;
///   what is left: the values of the lower row on line 1 (over their names),
///            the hint and then the second hint on the free lines (line 2 too
///            when the lower row has no names).
/// `explain`: say so when a row has no function at all (Select).
inline void drawLegend(Canvas& cv, const Legend& l, bool explain) {
	char buf[push::kDisplayBlockWidth];  // 16 characters: a gap before the next block
	bool top = !l.sceneCompact && l.anyScene(0, 4), bottom = !l.sceneCompact && l.anyScene(4, 8);
	for (int line = 0; line < 3; line++)
		cv.setLine(line, "");
	auto sceneLine = [&](int line, int first) {
		for (int b = 0; b < 4; b++) {
			int i = first + b;
			if (!l.scene[i][0])
				continue;
			std::snprintf(buf, sizeof(buf), "%d %s %s", i + 1, l.scene[i], l.sceneValue[i]);
			cv.setBlock(line, b, buf);
		}
	};
	// The free lines take the hints in turn.
	const char* hints[2] = {l.hint, l.hint2};
	int nextHint = 0;
	auto hintLine = [&](int line, const char* otherwise) {
		while (nextHint < 2 && !hints[nextHint][0])
			nextHint++;
		cv.setLine(line, nextHint < 2 ? hints[nextHint++] : otherwise);
	};
	if (top && bottom) {
		sceneLine(0, 0);
		sceneLine(1, 4);
	}
	else {
		if (top || bottom)
			sceneLine(0, top ? 0 : 4);
		else
			hintLine(0, explain && !l.anyScene() ? "scene buttons: not used here" : "");
		if (l.anyLowerValue())
			for (int i = 0; i < push::kRowButtons; i++)
				cv.setColumn(1, i, l.lowerValue[i]);
		else
			hintLine(1, "");
	}
	if (l.anyLower())
		for (int i = 0; i < push::kRowButtons; i++)
			cv.setColumn(2, i, l.lower[i]);
	else
		hintLine(2, explain ? "row above the pads: not used here" : "");
}

struct Guide {
	static constexpr float kFlashSeconds = 2.f;
	static constexpr float kEncoderSeconds = 1.f;  // the legend stays away that long after a turn
	static constexpr int kTextLen = 2 * push::kDisplayBlockWidth;  // the right half of a line

	bool select = false;
	uint16_t touched = 0;       // encoders under a finger
	float encoderLeft = 0.f;
	enum class Flash : uint8_t { None, Lower, Scene, Text };
	Flash flash = Flash::None;
	int flashIndex = 0;
	bool flashShift = false;
	float flashLeft = 0.f;
	char text[kTextLen + 1] = {};

	/// Every Push event of the instrument, before or after it acts on it.
	void onEvent(const push::PushEvent& e, bool shift) {
		using T = push::PushEvent::Type;
		switch (e.type) {
			case T::Button:
				if (e.button == push::Button::Select)
					select = e.down;
				break;
			case T::LowerButton:
			case T::SceneButton:
				if (e.down) {
					flash = e.type == T::LowerButton ? Flash::Lower : Flash::Scene;
					flashIndex = e.index % push::kRowButtons;
					flashShift = shift;
					flashLeft = kFlashSeconds;
				}
				break;
			case T::Encoder:
				encoderLeft = kEncoderSeconds;
				break;
			case T::EncoderTouch: {
				uint16_t bit = static_cast<uint16_t>(1u << (static_cast<unsigned>(e.encoder) & 15u));
				touched = e.down ? (touched | bit) : (touched & static_cast<uint16_t>(~bit));
				break;
			}
			default:
				break;
		}
	}
	/// Time passes (call it at every sample, or with the time of a block).
	void advance(float seconds) {
		if (flashLeft > 0.f)
			flashLeft -= seconds;
		if (encoderLeft > 0.f)
			encoderLeft -= seconds;
	}
	/// The Push went to another instrument.
	void release() {
		select = false;
		touched = 0;
		encoderLeft = 0.f;
	}
	/// A message for two seconds ("UNDO: pattern 3 cleared").
	void say(const char* fmt, ...) {
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(text, sizeof(text), fmt, ap);
		va_end(ap);
		flash = Flash::Text;
		flashLeft = kFlashSeconds;
	}
	/// (corrjeu) A message that starts with `head` is over (TEMP let go).
	void hush(const char* head) {
		if (saying() && std::strncmp(text, head, std::strlen(head)) == 0)
			flashLeft = 0.f;
	}
	bool saying() const { return flash == Flash::Text && flashLeft > 0.f; }
	bool encoderBusy() const { return touched != 0 || encoderLeft > 0.f; }
	/// The legend is over the instrument's own lines (what apply() will do).
	bool covers(bool shift) const { return select || (shift && !encoderBusy()); }

	/// Call it last in the redraw. `fill(Legend&, bool shiftLayer)` declares the
	/// names of a layer.
	template <typename F>
	void apply(Canvas& cv, bool shift, F&& fill) const {
		Legend l;
		if (select) {
			fill(l, false);
			// An instrument that declares nothing keeps its own lines (and the
			// base class of the machines, whose surface draws its own legend,
			// leaves that one alone).
			if (!l.empty()) {
				drawLegend(cv, l, true);
				return;
			}
		}
		if (shift && !encoderBusy()) {
			fill(l, true);
			if (!l.empty()) {
				drawLegend(cv, l, false);
				return;
			}
			l.clear();
		}
		if (flashLeft <= 0.f || flash == Flash::None)
			return;
		char buf[kTextLen + 1];
		const char* shown = text;
		if (flash != Flash::Text) {
			fill(l, flashShift);
			const char* name = flash == Flash::Lower ? l.lower[flashIndex] : l.scene[flashIndex];
			const char* value = flash == Flash::Lower ? l.lowerValue[flashIndex] : l.sceneValue[flashIndex];
			if (!name[0])
				return;
			if (value[0])
				std::snprintf(buf, sizeof(buf), "%s: %s", name, value);
			else
				std::snprintf(buf, sizeof(buf), "%s", name);
			shown = buf;
		}
		// (corr2 surface, S14) the message's word off the slot between blocks 3 and 4
		char fenced[kTextLen + 8];
		std::snprintf(fenced, sizeof(fenced), "%s", shown);
		if (fenceFit(fenced, sizeof(fenced), kTextLen))
			shown = fenced;
		int len = static_cast<int>(std::strlen(shown));
		if (len <= push::kDisplayBlockWidth)
			cv.setBlock(0, 3, shown);
		else
			push::writeField(cv.lines[0] + 2 * push::kDisplayBlockWidth, shown, kTextLen);
	}
};

}  // namespace core
