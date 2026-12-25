#pragma once
// THE TRANSITIONS CARRY THE MACHINES' KNOBS (2026-11-03). Pure C++17, no Rack
// header (tests/test_orage_deck.cpp).
//
// A recorded transition slot of ORAGE (Record + a slot pad) also records the
// LIVE encoders of the other machines turned through ORAGE's deck during its
// bars (core/LiveLanes.hpp: Core tells ORAGE each turn it sent). A lane a
// machine's LIVE encoder: the machine's module id, the encoder, fine or not;
// its moves are where the knob is, in detents from where it was when the
// transition started. Played back, the knob is moved there again, by the
// difference, through Core (ORAGE never drives another module). At the landing
// (or a stop) the knobs go back where they were when it started (RETURN, the
// default) or stay where the transition left them (KEEP).
//
// Why detents and not the knob's value: a machine's LIVE encoder is turned
// from outside by detents only (Instrument::askLiveTurn); no machine tells
// its value as a number (its text only, "1.2k", "40%"). Detents replay the
// gesture exactly while the knob stays inside its travel; a knob pushed
// against an end during the replay (it started elsewhere) comes back a little
// off on RETURN (TODO(verify) by ear).
//
// A machine no longer in the rack: Core drops its turns, its lanes sleep. An
// old slot has none of this and plays as before.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace pushorage {

constexpr int kKnobLanes = 8;        // machines' encoders a slot carries
constexpr int kMaxKnobEvents = 512;  // their moves, per slot
constexpr int kKnobPosMax = 30000;

struct KnobLane {
	int64_t id = -1;   // the machine's module id
	int8_t slot = -1;  // its LIVE encoder, 0-15
	int8_t fine = 0;   // turned with Shift (fine)
	bool on() const { return id >= 0 && slot >= 0 && slot < 16; }  // LIVE 9-16: page 2 of the deck (2026-11-03)
	bool same(const KnobLane& b) const { return on() == b.on() && (!on() || (id == b.id && slot == b.slot && fine == b.fine)); }
};
struct KnobEvent {
	uint16_t tick;
	uint8_t lane;
	int16_t pos;  // detents from the start
};

/// The lanes of the machines' knobs of one slot: plain data (the Undo and the
/// bank copy it whole).
struct KnobLanes {
	KnobLane lane[kKnobLanes];
	int count = 0;
	bool keep = false;  // at the landing: false = RETURN (back where they were), true = KEEP
	KnobEvent ev[kMaxKnobEvents];

	bool any() const {
		for (const KnobLane& l : lane)
			if (l.on())
				return true;
		return false;
	}
	int lanes() const {
		int n = 0;
		for (const KnobLane& l : lane)
			n += l.on();
		return n;
	}
	void clear() {
		for (KnobLane& l : lane)
			l = KnobLane();
		count = 0;
	}
	bool same(const KnobLanes& b) const {
		if (count != b.count || keep != b.keep)
			return false;
		for (int l = 0; l < kKnobLanes; l++)
			if (!lane[l].same(b.lane[l]))
				return false;
		return std::memcmp(ev, b.ev, sizeof(KnobEvent) * static_cast<size_t>(count)) == 0;
	}
	/// The lane of that encoder, made when `make` and there is room; -1 none.
	int laneOf(int64_t id, int slot, bool fine, bool make) {
		KnobLane want;
		want.id = id;
		want.slot = static_cast<int8_t>(slot);
		want.fine = fine ? 1 : 0;
		if (!want.on())
			return -1;
		for (int l = 0; l < kKnobLanes; l++)
			if (lane[l].same(want))
				return l;
		if (!make)
			return -1;
		for (int l = 0; l < kKnobLanes; l++)
			if (!lane[l].on()) {
				lane[l] = want;
				return l;
			}
		return -1;
	}
	/// Where lane `ln` is at tick `t` (its last move at or before it; 0 before).
	int posAt(int ln, int t) const {
		int p = 0;
		for (int n = 0; n < count && ev[n].tick <= t; n++)
			if (ev[n].lane == ln)
				p = ev[n].pos;
		return p;
	}
	/// Lane `ln` moves in [from, to).
	bool movesIn(int ln, int from, int to) const {
		for (int n = 0; n < count; n++)
			if (ev[n].lane == ln && ev[n].tick >= from && ev[n].tick < to)
				return true;
		return false;
	}
	bool moves(int ln) const { return movesIn(ln, 0, 0x10000); }
	/// The farthest lane `ln` goes from its start, in detents.
	int reach(int ln) const {
		int m = 0;
		for (int n = 0; n < count; n++)
			if (ev[n].lane == ln)
				m = std::abs(ev[n].pos) > m ? std::abs(ev[n].pos) : m;
		return m;
	}
	/// A turn heard at tick `t` (ticks only grow while recording). False: full.
	bool record(int t, int64_t id, int slot, bool fine, int delta) {
		int ln = laneOf(id, slot, fine, true);
		if (ln < 0 || t < 0 || t > 0xFFFF)
			return false;
		int last = -1;
		for (int n = count - 1; n >= 0 && last < 0; n--)
			if (ev[n].lane == ln)
				last = n;
		int pos = (last >= 0 ? ev[last].pos : 0) + delta;
		pos = pos > kKnobPosMax ? kKnobPosMax : pos < -kKnobPosMax ? -kKnobPosMax : pos;
		if (last >= 0 && ev[last].tick == t) {
			ev[last].pos = static_cast<int16_t>(pos);
			return true;
		}
		if (count >= kMaxKnobEvents)
			return false;
		int at = count;
		while (at > 0 && ev[at - 1].tick > t)
			at--;
		for (int n = count; n > at; n--)
			ev[n] = ev[n - 1];
		ev[at] = KnobEvent{static_cast<uint16_t>(t), static_cast<uint8_t>(ln), static_cast<int16_t>(pos)};
		count++;
		return true;
	}
	/// Lane `ln` erased (its moves and itself).
	void erase(int ln) {
		if (ln < 0 || ln >= kKnobLanes)
			return;
		int out = 0;
		for (int n = 0; n < count; n++)
			if (ev[n].lane != ln)
				ev[out++] = ev[n];
		count = out;
		lane[ln] = KnobLane();
	}
	/// The moves from tick `ticks` on dropped (a slot made shorter).
	void cut(int ticks) {
		int out = 0;
		for (int n = 0; n < count; n++)
			if (ev[n].tick < ticks)
				ev[out++] = ev[n];
		count = out;
	}
	/// The slot stretched from `from` to `to` bars (the curves stretch with it).
	void stretch(int from, int to, int ticksPerBar) {
		if (from <= 0 || to <= 0)
			return;
		for (int n = 0; n < count; n++) {
			int64_t t = int64_t(ev[n].tick) * to / from;
			int64_t last = int64_t(to) * ticksPerBar - 1;
			ev[n].tick = static_cast<uint16_t>(t < last ? t : last);
		}
	}
};

/// A slot played back: where each knob was moved to (detents from its start).
/// The lanes are copied at the start: what is sent back at the end is what
/// was sent, whatever is edited meanwhile.
struct KnobPlayer {
	KnobLane lane[kKnobLanes];
	int applied[kKnobLanes] = {};
	bool on = false;
	bool keep = false;
	// (2026-11-17, fix) RETURN glides: what is still to send back, sent over
	// kReturnTicks ticks (returnStep(), once a tick) instead of all at once at
	// the landing (512 detents in one go: a jump of the machine's knob).
	static constexpr int kReturnTicks = 12;  // an eighth note
	KnobLane backLane[kKnobLanes];
	int back[kKnobLanes] = {};
	int backLeft = 0;

	/// The return still owed, sent now (a new start, a load).
	template <typename F>
	void flushReturn(F&& send) {
		for (int l = 0; l < kKnobLanes; l++)
			if (back[l]) {
				send(backLane[l], back[l]);
				back[l] = 0;
			}
		backLeft = 0;
	}
	/// Once a tick: a share of the return owed.
	template <typename F>
	void returnStep(F&& send) {
		if (backLeft <= 0)
			return;
		for (int l = 0; l < kKnobLanes; l++)
			if (back[l]) {
				int d = back[l] / backLeft;
				if (d == 0)
					d = back[l] > 0 ? 1 : -1;
				send(backLane[l], d);
				back[l] -= d;
			}
		if (--backLeft <= 0)
			flushReturn(send);
	}
	bool returning() const { return backLeft > 0; }

	template <typename F>
	void start(const KnobLanes& k, F&& send) {
		flushReturn(send);
		start(k);
	}
	void start(const KnobLanes& k) {
		for (int l = 0; l < kKnobLanes; l++) {
			lane[l] = k.lane[l];
			applied[l] = 0;
		}
		keep = k.keep;
		on = k.any();
	}
	/// The knobs where the slot has them at tick `at`: `send(lane, delta)` with
	/// the difference.
	template <typename F>
	void to(const KnobLanes& k, int at, F&& send) {
		if (!on)
			return;
		for (int l = 0; l < kKnobLanes; l++) {
			if (!lane[l].on())
				continue;
			int target = k.lane[l].same(lane[l]) ? k.posAt(l, at) : 0;  // a lane erased meanwhile: back
			int d = target - applied[l];
			if (d) {
				send(lane[l], d);
				applied[l] = target;
			}
		}
	}
	/// The landing, or a stop: RETURN sends each knob back where it started
	/// (`glide`: over kReturnTicks, by returnStep(); else at once).
	template <typename F>
	void stop(F&& send, bool glide = false) {
		if (on && !keep) {
			flushReturn(send);
			for (int l = 0; l < kKnobLanes; l++)
				if (lane[l].on() && applied[l]) {
					if (glide) {
						backLane[l] = lane[l];
						back[l] = -applied[l];
					}
					else
						send(lane[l], -applied[l]);
				}
			if (glide)
				backLeft = kReturnTicks;
		}
		on = false;
		for (int& a : applied)
			a = 0;
	}
};

// --- the patch: text, as the effect lanes ------------------------------------------------
/// The moves: ten hex digits each (tick, lane, position as 16 bits).
inline void encodeKnobEvents(const KnobLanes& k, std::string& out) {
	out.clear();
	out.reserve(static_cast<size_t>(k.count) * 10);
	char b[16];
	for (int i = 0; i < k.count; i++) {
		std::snprintf(b, sizeof(b), "%04x%02x%04x", k.ev[i].tick, k.ev[i].lane, static_cast<unsigned>(static_cast<uint16_t>(k.ev[i].pos)));
		out += b;
	}
}
inline void decodeKnobEvents(const char* text, KnobLanes& k, int maxTick) {
	k.count = 0;
	size_t n = text ? std::strlen(text) / 10 : 0;
	for (size_t i = 0; i < n && k.count < kMaxKnobEvents; i++) {
		char b[11];
		std::memcpy(b, text + 10 * i, 10);
		b[10] = 0;
		unsigned long long w = std::strtoull(b, nullptr, 16);
		KnobEvent e{static_cast<uint16_t>(w >> 24), static_cast<uint8_t>((w >> 16) & 0xFF), static_cast<int16_t>(static_cast<uint16_t>(w & 0xFFFF))};
		if (e.lane < kKnobLanes && e.tick < maxTick && k.lane[e.lane].on() && (k.count == 0 || k.ev[k.count - 1].tick <= e.tick))
			k.ev[k.count++] = e;
	}
}

}  // namespace pushorage
