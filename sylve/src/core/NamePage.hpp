#pragma once
// The NAME page (2026-11-04): a sound of the machine's own bank gets a name of
// its own, on the Push, with the eight encoders. Pure C++17, no Rack
// dependency, nothing allocated (tests/test_user_names.cpp).
//
//   It opens   right after User has saved (the file is already on the disk as
//              "USER 03": walking away loses nothing), or with Shift + the
//              button under a name on the Browse > USER page (that file).
//   encoder k  steps character k of the name through " A-Z 0-9 - _ + ! #"
//              (UserBank::kNameChars; three steps of the encoder a character,
//              as Browse's lines); the column touched is highlighted.
//   User       = that name: the bank renames the file (on the UI thread,
//              core/UserBank.hpp); "KICKDEEP SAVED". A name another file has:
//              "NAME TAKEN", the page stays. Trailing spaces go; an empty name
//              (or the same) = the old one kept.
//   Delete     = the old name kept, the page closes. Browse, any other button
//              of the Push, another instrument, a Device page: the same.
//   The pads, the strip and the encoders past the eighth stay the machine's
//   (the sound is played while it is named).
#include "Shared.hpp"
#include "UserBank.hpp"

#include <cstdio>
#include <cstring>

namespace core {

struct NamePage {
	static constexpr int kLen = UserBank::kNameLen;
	static constexpr int kTurnsPerChar = 3;  // TODO(verify): as Browse's kTurnsPerItem, a guess

	enum Act { kNone, kConfirm, kCancel };

	bool open = false;
	bool waiting = false;     // the bank has the rename, its answer not back yet
	uint32_t ticket = 0;      // that rename (UserBank::askRename)
	char from[kLen + 1] = {}; // the file's name now ("USER 03")
	int ch[kLen] = {};        // index in UserBank::kNameChars of each character
	int turn[kLen] = {};
	int touched = -1;         // the column under the hand, -1 = none
	char msg[64] = {};        // what the last line says (NAME TAKEN...)

	static int charCount() { return static_cast<int>(std::strlen(UserBank::kNameChars)); }
	static int indexOf(char c) {
		if (c >= 'a' && c <= 'z')
			c = static_cast<char>(c - 'a' + 'A');
		const char* p = c ? std::strchr(UserBank::kNameChars, c) : nullptr;
		return p ? static_cast<int>(p - UserBank::kNameChars) : 0;
	}

	/// Opens on file `name` (as the list shows it).
	void start(const char* name) {
		open = true;
		waiting = false;
		touched = -1;
		std::snprintf(from, sizeof(from), "%s", name ? name : "");
		size_t n = std::strlen(from);
		for (int k = 0; k < kLen; k++) {
			ch[k] = k < static_cast<int>(n) ? indexOf(from[k]) : 0;
			turn[k] = 0;
		}
		std::snprintf(msg, sizeof(msg), "turn encoders 1-8   User = this name   Delete = keep %s", from);
	}
	void close() {
		open = waiting = false;
		touched = -1;
	}
	/// The name as it stands, trailing spaces gone (may be empty).
	void name(char* out, size_t size) const {
		if (!size)
			return;
		char buf[kLen + 1];
		for (int k = 0; k < kLen; k++)
			buf[k] = UserBank::kNameChars[ch[k]];
		buf[kLen] = 0;
		int end = kLen;
		while (end > 0 && buf[end - 1] == ' ')
			end--;
		buf[end] = 0;
		std::snprintf(out, size, "%s", buf);
	}
	/// Character `k` stepped `steps` places (wrapping round).
	void step(int k, int steps) {
		if (k < 0 || k >= kLen)
			return;
		int n = charCount();
		ch[k] = ((ch[k] + steps) % n + n) % n;
	}

	/// Every Push event while the page is up, before anything else sees it.
	/// True: the page took it. `act`: what the instrument does now (kConfirm:
	/// ask the bank for name(); kCancel: the page closed, the old name kept).
	bool onEvent(const push::PushEvent& e, Act& act) {
		using T = push::PushEvent::Type;
		act = kNone;
		if (!open)
			return false;
		switch (e.type) {
			case T::Encoder: {
				int k = static_cast<int>(e.encoder);
				if (k < 0 || k >= kLen)
					return false;
				touched = k;
				int& t = turn[k];
				if ((t > 0 && e.delta < 0) || (t < 0 && e.delta > 0))
					t = 0;
				t += e.delta;
				int steps = t / kTurnsPerChar;
				t -= steps * kTurnsPerChar;
				if (steps != 0 && !waiting)
					step(k, steps);
				return true;
			}
			case T::EncoderTouch: {
				int k = static_cast<int>(e.encoder);
				if (k < 0 || k >= kLen)
					return false;
				if (e.down)
					touched = k;
				else if (touched == k)
					touched = -1;
				turn[k] = 0;
				return true;
			}
			case T::Button:
				if (e.button == push::Button::Shift || e.button == push::Button::Select)
					return false;  // held for something else: nothing changes
				if (e.button == push::Button::User) {
					if (e.down && !waiting)
						act = kConfirm;
					return true;
				}
				if (e.button == push::Button::Delete) {
					if (e.down) {
						close();
						act = kCancel;
					}
					return true;  // (its release, the page closed, reaches the others)
				}
				if (e.down) {
					close();  // leaving the page: the old name kept
					act = kCancel;
				}
				return false;  // the button does what it does
			case T::LowerButton:
			case T::SceneButton:
			case T::UpperButton:
				if (e.down) {
					close();
					act = kCancel;
				}
				return false;
			default:
				return false;  // pads, strip, pedals: the machine's
		}
	}

	/// The bank's answer to the rename asked (UserBank::NameResult).
	void result(int r) {
		waiting = false;
		char n[kLen + 1];
		name(n, sizeof(n));
		if (r == UserBank::kNameTaken)
			std::snprintf(msg, sizeof(msg), "NAME TAKEN: %s is another sound's   change it, User", n);
		else if (r == UserBank::kNameBad)
			std::snprintf(msg, sizeof(msg), "NAME NOT ALLOWED   change it, User   Delete = keep %s", from);
		else
			close();  // renamed, kept, gone or refused by the disk: the bank says which
	}

	/// The page over everything the instrument drew. Line 1: what is named;
	/// line 2: the eight characters, one a column, the touched one in [ ];
	/// line 3: the name as it reads, and what to do (or what went wrong).
	void draw(Canvas& cv) const {
		if (!open)
			return;
		char buf[48];
		for (int l = 0; l < 3; l++)
			cv.setLine(l, "");
		std::snprintf(buf, sizeof(buf), "NAME  %s", from);
		cv.setBlock(0, 0, buf);
		cv.setBlock(0, 1, waiting ? "renaming..." : "User = this name");
		cv.setBlock(0, 2, "Delete = keep");
		for (int k = 0; k < kLen; k++) {
			char c = UserBank::kNameChars[ch[k]];
			if (k == touched)
				std::snprintf(buf, sizeof(buf), "  [%c]", c == ' ' ? '_' : c);
			else
				std::snprintf(buf, sizeof(buf), "   %c", c == ' ' ? '.' : c);
			cv.setColumn(1, k, buf);
		}
		char n[kLen + 1];
		name(n, sizeof(n));
		char line[push::kDisplayWidth + 1];
		std::snprintf(line, sizeof(line), "> %-8s  %s", n, msg);
		cv.setLine(2, line);
	}
};

}  // namespace core
