#pragma once
// Pan & Send held = ORAGE from any machine or page of Core (2026-11-05, the
// live batch: rapport_live #7, rapport_orage #15, rapport_pages_core).
//
// While Pan & Send is held and an ORAGE is in the rack:
//   the 64 pads, the row above them, the scene buttons, encoders 1-4 (turn and
//   touch), the touch strip, Record, Accent and pedal 1 are ORAGE's: its Note
//   page (favourites on rows 1-2, the 48 effects above, the switches on the
//   row, the four controls of the effect held, the strip = the dose / TENSION,
//   Record = a transition recorded, a scene button = an ORAGE scene, Shift =
//   now). Shift goes to both (ORAGE's KEEP: a pad held + a tap on Shift).
//   (2026-11-05, wave 3) Double too: a tap = ORAGE's XY pad on / off.
//   Encoders 5-8 and everything else stay with the machine (or the page of
//   Core) that has the Push; the display shows ORAGE's half on the left, the
//   machine's encoders 5-8 on the right.
// ORAGE is told by a Pan & Send press / release in its own queue of events
// (pushorage::Surface::setOverlay: its Note, whatever its own page). Let go:
// the page of before is back; what was pressed under Pan & Send goes on to
// ORAGE until it is let go (nothing hangs); what is latched plays on.
// No ORAGE in the rack: Pan & Send says so and nothing changes.
//
// Rack-free (the routing only): Push Core (PushCore.cpp) finds ORAGE, pushes
// the events and draws ORAGE's canvas. tests/test_orage_live.cpp drives it.
#include "../push/Push1.hpp"

#include <cstdint>

namespace core {

struct OrageOverlay {
	enum Route {
		R_CORE,   // as without Pan & Send
		R_ORAGE,  // to ORAGE only
		R_BOTH,   // to ORAGE, and as usual (Shift)
	};
	static constexpr int kEncoders = 4;  // encoders 1-4: ORAGE's

	bool held = false;   // Pan & Send is down
	int64_t orage = -1;  // the ORAGE it plays (while held, or while a release is owed to it), -1 = none
	bool pad[push::kPadCount] = {};
	bool scene[push::kSceneButtons] = {};
	bool lower[push::kRowButtons] = {};
	bool enc[kEncoders] = {};
	bool strip = false, record = false, accent = false, pedal = false;
	bool dbl = false;  // (2026-11-05) wave 3: Double = ORAGE's XY pad

	/// Pan & Send under the hand of the player and an ORAGE found.
	bool active() const { return held && orage >= 0; }
	/// Something pressed under Pan & Send is still down: its release is ORAGE's.
	bool owed() const {
		for (bool b : pad)
			if (b)
				return true;
		for (bool b : scene)
			if (b)
				return true;
		for (bool b : lower)
			if (b)
				return true;
		for (bool b : enc)
			if (b)
				return true;
		return strip || record || accent || pedal || dbl;  // (2026-11-05) wave 3: + Double
	}
	/// Pan & Send pressed or let go. `found`: the ORAGE of the rack (-1 none).
	void press(bool down, int64_t found) {
		held = down;
		if (down)
			orage = found;
		else if (!owed())
			orage = -1;
	}
	/// Where event `e` goes; the presses are counted so that each release
	/// follows its press.
	Route route(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		if (orage < 0)
			return R_CORE;
		bool on = active();
		Route r = R_CORE;
		auto track = [&](bool& flag, bool down) {
			if (down && on) {
				flag = true;
				r = R_ORAGE;
			}
			else if (!down && flag) {
				flag = false;
				r = R_ORAGE;
			}
		};
		switch (e.type) {
			case T::PadDown:
			case T::PadUp: {
				int i = e.row * push::kPadCols + e.col;
				if (i >= 0 && i < push::kPadCount)
					track(pad[i], e.type == T::PadDown);
				break;
			}
			case T::PadPressure: {
				int i = e.row * push::kPadCols + e.col;
				if (i >= 0 && i < push::kPadCount && pad[i])
					r = R_ORAGE;
				break;
			}
			case T::ChannelPressure:
				for (bool b : pad)
					if (b)
						r = R_ORAGE;
				break;
			case T::SceneButton:
				if (e.index < push::kSceneButtons)
					track(scene[e.index], e.down);
				break;
			case T::LowerButton:
				if (e.index < push::kRowButtons)
					track(lower[e.index], e.down);
				break;
			case T::EncoderTouch: {
				int i = static_cast<int>(e.encoder);
				if (i < kEncoders)
					track(enc[i], e.down);
				break;
			}
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i < kEncoders && (on || enc[i]))
					r = R_ORAGE;
				break;
			}
			case T::StripTouch: track(strip, e.down); break;
			case T::Strip:
				if (strip || on)
					r = R_ORAGE;
				break;
			case T::Pedal:
				if (e.index == 0)
					track(pedal, e.down);
				break;
			case T::Button:
				if (e.button == push::Button::Record)
					track(record, e.down);
				else if (e.button == push::Button::Accent)
					track(accent, e.down);
				else if (e.button == push::Button::Double)  // (2026-11-05) wave 3: the XY pad
					track(dbl, e.down);
				else if (e.button == push::Button::Shift && on)
					r = R_BOTH;
				break;
			default: break;
		}
		if (!held && !owed())
			orage = -1;
		return r;
	}
};

}  // namespace core
