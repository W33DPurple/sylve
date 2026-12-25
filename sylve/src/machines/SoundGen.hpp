#pragma once
// (lot 0812D repliques, G9 of ANALYSE_0712/SYNTHESE.md) GEN / MUTATE of the
// SOUND of a replica that had only Browse (DX7, CZ-101, PPG Wave 2.2): the
// charter's gestures (Ultime § 1), the same on the three. Pure C++17, nothing
// allocated (tests/test_lot0812d_repliques_gensound.cpp).
//
//   New                         MUTATE: the anchor's sound, a few settings moved
//   Shift + New                 GEN: a new sound in the role chosen
//   Shift + New held + pad 1-n  GEN in role n of the bottom row (it stays chosen)
//   Delete + New                the anchor back (the sound of the last GEN)
//   Undo                        the machine's own (what waits for the bar first)
// On the bar when the clock runs (core/GenBar.hpp), at once when it stops.
// Each surface holds one Keys, draws with its own dice (Dice below) and keeps
// its anchor (the values of its sound) itself.
#include "../core/GenBar.hpp"
#include "../push/Push1.hpp"
#include "Machine.hpp"  // core::Canvas

#include <cmath>
#include <cstdint>

namespace sgen {

/// Small dice (xorshift), never stuck at 0.
struct Dice {
	uint32_t s;
	explicit Dice(uint32_t seed) : s(seed ? seed : 0x5EEDu) {}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float unit() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	int below(int n) { return n > 0 ? static_cast<int>(next() % static_cast<uint32_t>(n)) : 0; }
	/// A whole number in [lo, hi].
	int range(int lo, int hi) { return hi > lo ? lo + below(hi - lo + 1) : lo; }
	bool chance(float p) { return unit() < p; }
	template <typename T, int N>
	T pick(const T (&a)[N]) { return a[below(N)]; }
};

enum Act { ACT_NONE, ACT_GEN, ACT_MUTATE, ACT_ANCHOR };

/// The gestures. A surface passes its events through button() / pad(); an
/// action to do now comes back in `act` (ACT_NONE: nothing, or it waits).
struct Keys {
	bool newHeld = false, newUsed = false, deleteHeld = false;
	int style = 0;
	int styles = 1;
	uint32_t serial = 0x51A7E5u;
	core::GenBar bar;

	uint32_t nextSeed() {
		serial = serial * 1664525u + 1013904223u;
		return serial ? serial : 1u;
	}
	/// True when the event was New or Delete (Delete is only watched).
	bool button(push::Button b, bool down, bool shift, bool running, Act& act) {
		act = ACT_NONE;
		if (b == push::Button::Delete) {
			deleteHeld = down;
			return false;
		}
		if (b != push::Button::New)
			return false;
		if (down) {
			newHeld = true;
			newUsed = false;
			if (deleteHeld) {
				newUsed = true;
				bar.cancel();
				act = ACT_ANCHOR;
			}
			return true;
		}
		if (!newHeld)
			return true;
		newHeld = false;
		if (!newUsed)
			act = ask(shift ? ACT_GEN : ACT_MUTATE, -1, running);
		return true;
	}
	/// Shift + New held + a pad of the bottom row: true when it was taken.
	bool pad(int row, int col, bool shift, bool running, Act& act) {
		act = ACT_NONE;
		if (!(newHeld && shift && row == 0))
			return false;
		newUsed = true;
		if (col < styles)
			act = ask(ACT_GEN, col, running);
		return true;
	}
	Act ask(Act a, int st, bool running) {
		if (a == ACT_GEN && st >= 0 && st < styles)
			style = st;
		if (bar.ask(a == ACT_GEN ? core::GenBar::GEN : core::GenBar::MUTATE, st, running))
			return ACT_NONE;
		return a;
	}
	/// At a tick of Core: what lands on the bar.
	Act land(int64_t tick) {
		core::GenBar::Kind k;
		int a;
		if (!bar.land(tick, k, a))
			return ACT_NONE;
		return k == core::GenBar::GEN ? ACT_GEN : ACT_MUTATE;
	}
	/// The clock stopped with something waiting: now.
	Act stopped(bool running) {
		core::GenBar::Kind k;
		int a;
		if (running || !bar.take(k, a))
			return ACT_NONE;
		return k == core::GenBar::GEN ? ACT_GEN : ACT_MUTATE;
	}
	void release() { newHeld = newUsed = deleteHeld = false; }
	/// New's LED, and the roles on the bottom row while Shift + New is held.
	void draw(core::Canvas& cv, bool shift) const {
		cv.setButton(push::Button::New, newHeld ? push::Led::Full : (bar.waiting() ? push::Led::Blink : push::Led::Dim));
		if (newHeld && shift)
			for (int k = 0; k < push::kPadCols; k++)
				cv.setPad(0, k, k >= styles ? push::PushColor::Off : k == style ? push::PushColor::White : push::PushColor::Orange);
	}
};

/// A value moved by MUTATE: `v` by at most `spread` of [lo, hi] (whole numbers).
inline float nudge(Dice& d, float v, float lo, float hi, float spread) {
	float span = (hi - lo) * spread;
	float r = std::round(v + (d.unit() * 2.f - 1.f) * span);
	return r < lo ? lo : (r > hi ? hi : r);
}

}  // namespace sgen
