#pragma once
// (lot 0812I, gestes2, ANALYSE_0912 g_gestes § 6.3 and § 10 rule 1) Select is
// the help, and only the help: holding it to read the names of the buttons
// changes nothing in the sound.
//   - PAGE MUTATE / PAGE DICE (core/PageDice.hpp) left Select + New for
//     Duplicate + New / Duplicate + Shift + New; Select + New only says where
//     it went.
//   - BOUNCE (core/MachineFreeze.hpp, the machine playing a tape of itself,
//     called FREEZE before) is Select + Record held one second, as PANIC
//     (Delete + Stop held one second): a quick press says so and does nothing.
//   - Select held alone one second = the map of the buttons of the machine on
//     the three lower lines of the display (core/ButtonMap.hpp), as long as it
//     is held; any other press while it is held gives the legend back.
// Pure C++17, nothing allocated, no clock of its own: the caller passes the
// time (tests/test_lot0812i_gestes2_select.cpp).

namespace core {

/// How long Select + Record must be held for BOUNCE (and to end one).
constexpr float kBounceHoldSeconds = 1.f;
/// How long Select must be held alone before the map of the buttons shows.
constexpr float kSelectMapSeconds = 1.f;

/// Select + Record held one second.
struct BounceHold {
	bool select = false;     // Select held
	bool recTaken = false;   // the Record of Select + Record: its release is ours too
	float left = 0.f;        // > 0: counting down to the BOUNCE
	enum Out : int { NONE = 0, TAKEN, STARTED, TOO_SHORT, FIRE };
	/// Select or Record, pressed or let go. TAKEN / STARTED / TOO_SHORT: the
	/// event is ours (the machine does not get it).
	int onSelect(bool down) {
		select = down;
		if (!down && left > 0.f) {
			left = 0.f;
			return TOO_SHORT;  // Select is everybody's: not taken, only said
		}
		return NONE;
	}
	int onRecord(bool down) {
		if (down && select) {
			recTaken = true;
			left = kBounceHoldSeconds;
			return STARTED;
		}
		if (!down && recTaken) {
			recTaken = false;
			if (left > 0.f) {
				left = 0.f;
				return TOO_SHORT;
			}
			return TAKEN;
		}
		return NONE;
	}
	/// Time passes; FIRE once when the second is up.
	int advance(float dt) {
		if (left <= 0.f)
			return NONE;
		left -= dt;
		if (left > 0.f)
			return NONE;
		left = 0.f;
		return FIRE;
	}
	void drop() { select = recTaken = false, left = 0.f; }
};

/// Select held alone: the map after a second, until it is let go or another
/// press comes.
struct SelectMap {
	bool held = false, used = false;
	float heldFor = 0.f;
	void select(bool down) {
		held = down;
		used = false;
		heldFor = 0.f;
	}
	/// Any other button, pad, encoder pressed or turned while Select is held.
	void other() {
		if (held)
			used = true;
	}
	void advance(float dt) {
		if (held && !used)
			heldFor += dt;
	}
	bool shown() const { return held && !used && heldFor >= kSelectMapSeconds; }
	void drop() { held = used = false, heldFor = 0.f; }
};

/// What New does with Select or Duplicate held.
enum PageNewGesture : int { PNG_NONE = 0, PNG_PAGE, PNG_SELECT_SAYS };
inline int pageNewGesture(bool duplicateHeld, bool selectHeld) {
	if (duplicateHeld)
		return PNG_PAGE;          // Duplicate + New = PAGE MUTATE, + Shift = PAGE DICE
	if (selectHeld)
		return PNG_SELECT_SAYS;   // Select + New: said, nothing done
	return PNG_NONE;
}

}  // namespace core
