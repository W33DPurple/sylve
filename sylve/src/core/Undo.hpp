#pragma once
// UndoSlot: one level of undo for the instruments written here (the machines keep their
// own in their surface): what a destructive gesture is about to replace is
// copied into a slot that already exists, and the Undo button swaps the slot
// with what is there now. So a second Undo puts the change back.
// Pure C++17, nothing allocated: T is a plain struct.
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <type_traits>

#include "Temp.hpp"

namespace core {

template <typename T>
struct UndoSlot {
	bool armed = false;   // something is kept
	bool undone = false;  // the last press took the change back (the next one redoes it)
	int index = 0;        // which pattern, scene, progression...
	T kept{};
	char what[32] = {};   // "scene 3 overwritten"
	unsigned serial = 0;  // one more at each keep() (Instrument::undoStamp)

	/// Before the destructive edit of item `i`, which holds `now`.
	void keep(int i, const T& now, const char* fmt, ...) {
		kept = now;
		index = i;
		armed = true;
		undone = false;
		serial++;
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(what, sizeof(what), fmt, ap);
		va_end(ap);
	}
	/// The Undo button, on the item `index` names. False when nothing is kept.
	bool swap(T& live) {
		if (!armed)
			return false;
		T now = live;
		live = kept;
		kept = now;
		undone = !undone;
		return true;
	}
	/// After swap(): what the press did.
	const char* verb() const { return undone ? "UNDO" : "REDO"; }
};

/// Sixteen levels of undo, and redo (the charter of the machines, § 5): what a
/// gesture is about to change is copied into a slot that already exists, the
/// slots are a ring, the seventeenth gesture forgets the first one. Undo puts
/// the state before the last gesture back (and keeps the state it replaces,
/// for Redo = Shift + Undo); a new gesture after an Undo forgets what could be
/// redone. Nothing is allocated after construction: build it with the machine
/// (its surface lives on the heap), never on the audio thread's stack.
///
/// The state T is whatever the machine wants back (its patterns, its sounds,
/// its scenes): a plain struct, copied whole. A gesture of an encoder is one
/// entry: keepGesture() keeps only at the first turn of a gesture, and the
/// gesture ends when the encoder is let go (endGesture(), on the touch
/// release) or after kGestureSeconds without a turn (advance(), for a Push
/// without touch sensors, the virtual one).
///
/// Use (see core/README_charte.md):
///   if (T* s = undo.keep("scene %d recalled", i + 1)) *s = stateNow();
///   if (T* s = undo.keepGesture(encoder, "%s", name)) *s = stateNow();
///   undo.undo(live, msg, sizeof msg)  /  undo.redo(live, msg, sizeof msg)
///
/// (v6 console, M1) A state over a megabyte (FORET 2.6 MB a level, CANOPEE
/// 1.7, BRUME 1.6: their 32 patterns and their sounds) keeps 10 levels, not
/// 16: about 35 MB less of the 131 the Undo of the machines took. An Undo that
/// keeps only the pattern or the sound touched would keep the 16, but each
/// machine copies its whole state into the slot itself (`*s = stateNow()`):
/// that is the machines' code, gesture by gesture, not this one. 10, not 8:
/// the panel's menu of a step undoes nine attributes one by one.
/// (lot1512 atelier) 1.25 MB: RACINE's state passed 1 MB when ONDE's params grew
/// (190 -> 308, Son::ond[2][P_COUNT] x 65 sounds: 1.07 MB) and kept its 16 levels
/// (+6.4 MB); the big ones (1.6 MB and more) keep 10.
constexpr int kUndoBigState = 1280 * 1024;
#ifdef PUSHRACK_APP
/// (souris) SEVERAL GESTURES, ONE ENTRY. While one is open on this thread, the first entry a
/// machine keeps holds the state before them all, and the ones after it are not kept (keep()
/// gives no slot, as a turn of a gesture under way does): one Undo takes everything back.
struct UndoFold {
	const void* stack = nullptr;
	int asks = 0;  // the entries asked for: what followed did something
	static UndoFold*& open() {
		static thread_local UndoFold* f = nullptr;
		return f;
	}
	UndoFold() { open() = this; }
	~UndoFold() { open() = nullptr; }
	UndoFold(const UndoFold&) = delete;
	UndoFold& operator=(const UndoFold&) = delete;
	bool joins(const void* s) {
		asks++;
		if (!stack)
			stack = s;
		else if (stack == s)
			return true;
		return false;
	}
};
#endif
template <typename T, int N = (sizeof(T) > kUndoBigState ? 10 : 16)>
struct UndoStack {
	static_assert(std::is_trivially_copyable<T>::value, "the state of an undo is a plain struct");
	static constexpr int kLevels = N;
	static constexpr float kGestureSeconds = 1.0f;

	struct Entry {
		T state{};
		char what[32] = {};
	};
	Entry entry[N];
	T spare{};            // dropIdle()
	Entry aside{};        // the Redo a gesture opened wrote over, given back by dropIdle()
	int asideRedo = 0;    // `redoable` then
	int first = 0;        // ring index of the oldest entry
	int count = 0;        // entries that Undo can reach
	int redoable = 0;     // entries after them that Redo can reach
	unsigned serial = 0;  // one more at each keep (Instrument::undoStamp)
	int gesture = -1;     // the encoder whose gesture is open, -1 = none
	float idle = 0.f;     // seconds since its last turn

	bool canUndo() const { return count > 0; }
	bool canRedo() const { return redoable > 0; }
	void clear() {
		count = redoable = 0;
		gesture = -1;
		serial++;
	}

	/// Before a destructive gesture: the slot to fill with the state now
	/// (the oldest entry is forgotten when the ring is full; nullptr: only while an UndoFold is open).
	T* keep(const char* fmt, ...) {
		va_list ap;
		va_start(ap, fmt);
		T* s = keepV(fmt, ap);
		va_end(ap);
		gesture = -1;
		return s;
	}
	/// Before a turn of encoder `id` (any id the machine likes, < 0 = no
	/// grouping): the slot to fill at the first turn of a gesture, nullptr for
	/// the turns after it (the entry of the gesture already holds the state
	/// before it).
	T* keepGesture(int id, const char* fmt, ...) {
		idle = 0.f;
		if (id >= 0 && id == gesture && count > 0)
			return nullptr;
		// The entry of Redo this one writes over, for dropIdle: an encoder at its end lost it.
		asideRedo = redoable;
		if (redoable > 0)
			std::memcpy(&aside, &entry[(first + count) % N], sizeof(Entry));
		va_list ap;
		va_start(ap, fmt);
		T* s = keepV(fmt, ap);
		va_end(ap);
		gesture = id;
		return s;
	}
	/// The encoder was let go: its next turn is a new gesture.
	void endGesture(int id = -1) {
		if (id < 0 || id == gesture)
			gesture = -1;
	}
	/// After the event of an encoder: the entry it opened (`before`: the serial before it) is
	/// forgotten when the state did not move (a setting at its end, half a step of a list):
	/// one press of Undo was empty. As if it never was: the serial goes back too, before
	/// anyone reads it. `capture(T&)`: the state now.
	template <typename F>
	void dropIdle(unsigned before, F capture) {
		if (gesture < 0 || count <= 0 || serial != before + 1)
			return;
		const T& top = entry[(first + count - 1) % N].state;
		std::memcpy(&spare, &top, sizeof(T));  // the holes between the fields, and what is not captured, the same
		capture(spare);
		if (std::memcmp(&spare, &top, sizeof(T)) != 0)
			return;
		count--;
		serial--;
		gesture = -1;
		if (asideRedo > 0) {
			std::memcpy(&entry[(first + count) % N], &aside, sizeof(Entry));
			redoable = asideRedo;
		}
	}
	/// Time passes (a block or a sample): a gesture with no turn for a second ends.
	void advance(float seconds) {
		if (gesture < 0)
			return;
		idle += seconds;
		if (idle >= kGestureSeconds)
			gesture = -1;
	}

	/// Undo: `live` gets the state before the last gesture, the entry keeps
	/// what `live` was (for Redo). `msg`: "UNDO 3/16 : scene 2 recalled".
	/// False: nothing to undo (msg says so).
	bool undo(T& live, char* msg = nullptr, size_t size = 0) {
		gesture = -1;
		if (count <= 0) {
			if (msg && size)
				std::snprintf(msg, size, "UNDO: nothing to undo");
			return false;
		}
		Entry& e = entry[(first + count - 1) % N];
		swapState(live, e.state);
		if (msg && size)
			std::snprintf(msg, size, "UNDO %d/%d : %s", count, N, e.what);
		count--;
		redoable++;
		serial++;
		return true;
	}
	/// Redo (Shift + Undo): the gesture taken back by the last Undo, again.
	bool redo(T& live, char* msg = nullptr, size_t size = 0) {
		gesture = -1;
		if (redoable <= 0) {
			if (msg && size)
				std::snprintf(msg, size, "REDO: nothing to redo");
			return false;
		}
		Entry& e = entry[(first + count) % N];
		swapState(live, e.state);
		count++;
		redoable--;
		serial++;
		if (msg && size)
			std::snprintf(msg, size, "REDO %d/%d : %s", count, N, e.what);
		return true;
	}
	/// What the next Undo takes back ("" = nothing).
	const char* nextUndo() const { return count > 0 ? entry[(first + count - 1) % N].what : ""; }

private:
	T* keepV(const char* fmt, va_list ap) {
		tempLeave();  // (corrjeu) TEMP: the entry holds the settings, not what is bent
#ifdef PUSHRACK_APP
		if (UndoFold* f = UndoFold::open(); f && f->joins(this))
			return nullptr;
#endif
		redoable = 0;
		if (count == N) {
			first = (first + 1) % N;  // the oldest is forgotten
			count--;
		}
		Entry& e = entry[(first + count) % N];
		std::vsnprintf(e.what, sizeof(e.what), fmt, ap);
		count++;
		serial++;
		return &e.state;
	}
	/// Swapped in place, a byte at a time through a small buffer: T may be tens
	/// of kilobytes, too big for the audio thread's stack.
	static void swapState(T& a, T& b) {
		unsigned char* pa = reinterpret_cast<unsigned char*>(&a);
		unsigned char* pb = reinterpret_cast<unsigned char*>(&b);
		unsigned char tmp[256];
		for (size_t at = 0; at < sizeof(T); at += sizeof(tmp)) {
			size_t n = sizeof(T) - at < sizeof(tmp) ? sizeof(T) - at : sizeof(tmp);
			std::memcpy(tmp, pa + at, n);
			std::memcpy(pa + at, pb + at, n);
			std::memcpy(pb + at, tmp, n);
		}
	}
};

/// (corrjeu, 24/12) Where a machine's Undo stands, read from its serial alone (one more
/// at each keep, and at each undo or redo that did something): +1 a gesture kept, -1 one
/// taken back, +1 one redone. What Core keeps beside it (PAGE MUTATE, the player of
/// HUMAN) is undone in its place among the machine's gestures.
struct UndoPlace {
	int pos = 0;
	uint32_t last = 0;
	int pending = 0;  // Undo (-1) or its redo (+1) just went to the machine
	bool seen = false;
	int peek(uint32_t serial) const {
		const int d = seen ? static_cast<int>(serial - last) : 0;
		return d <= 0 ? pos : pos + (pending ? pending + d - 1 : d);
	}
	/// True: a gesture was kept since the last call.
	bool follow(uint32_t serial) {
		const int d = seen ? static_cast<int>(serial - last) : 0;
		const bool kept = pending ? d > 1 : d > 0;
		pos = peek(serial);
		last = serial;
		seen = true;
		pending = 0;
		return kept;
	}
	void pressed(bool redo) { pending = redo ? 1 : -1; }
};

}  // namespace core
