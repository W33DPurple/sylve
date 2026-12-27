#pragma once
// The steps of one machine into another (2026-11-04). The owner: "comment je
// copie juste les pas de RACINE vers n'importe quel synthé ?"
//
//   Duplicate + Clip  on a machine with a note sequence: COPY its steps (the
//                     sequence edited, what STEP / Clip shows) into one
//                     clipboard for the whole plugin; on another machine,
//                     the same gesture PASTES them into its sequence,
//                     transposed by octaves into its range (one Undo entry).
//                     "COPIED RACINE 16 steps" / "PASTED from RACINE 16 steps".
//   Shift + Duplicate + Clip  the other one: on the machine copied from =
//                     paste its own steps back (into another scene of it);
//                     on another one = copy its steps instead of pasting.
//   The Rack menu     "Copy steps" / "Paste steps from RACINE (16)" (core/StepClipMenu.hpp).
//
// The clipboard holds a neutral sequence: a step is a REST, a NOTE (one note
// or a chord, in MIDI numbers, 60 = C4) or a TIE (the note before goes on),
// with its velocity, gate, accent, slide, probability, condition, micro-timing
// and ratchet; the length, the name of the machine and its step division.
// What a machine has of its own (locks, envelopes, ornaments...) stays home.
// Pure C++17, nothing allocated (tests/test_stepclip.cpp).
#include "StepExtras.hpp"  // (corrjeu) the conditions of the machines on core's list

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

/// The conditions, RACINE's list (the longest); a machine maps its own onto
/// it, one it does not have = always.
enum ClipCond : uint8_t {
	CC_ALWAYS, CC_1_2, CC_2_2, CC_1_3, CC_2_3, CC_3_3, CC_1_4, CC_2_4, CC_3_4, CC_4_4,
	CC_FILL, CC_NOTFILL, CC_FIRST, CC_NOTFIRST, CC_PRE, CC_NOTPRE,
	CC_LAST,  // (corrjeu)
	CC_COUNT
};

/// (corrjeu) The same as core's list (TrigCond), and back: a condition the clipboard has not = always.
inline int clipToTrig(int c) {
	static constexpr const char* names[CC_FILL] = {"", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4"};
	switch (c) {
		case CC_FILL: return TC_FILL;
		case CC_NOTFILL: return TC_NOT_FILL;
		case CC_FIRST: return TC_FIRST;
		case CC_NOTFIRST: return TC_NOT_FIRST;
		case CC_PRE: return TC_PRE;
		case CC_NOTPRE: return TC_NOT_PRE;
		case CC_LAST: return TC_LAST;
		default: break;
	}
	for (int k = TC_RATIO; c > 0 && c < CC_FILL && k < kTrigConds; k++)
		if (!std::strcmp(kTrigCondNames[k], names[c]))
			return k;
	return TC_NONE;
}
inline uint8_t trigToClip(int t) {
	for (int c = 1; c < CC_COUNT; c++)
		if (clipToTrig(c) == t)
			return static_cast<uint8_t>(c);
	return CC_ALWAYS;
}

struct ClipStep {
	enum Kind : uint8_t { REST, NOTE, TIE };
	static constexpr int kNotes = 6;
	uint8_t kind = REST;
	uint8_t count = 0;            // notes of a NOTE (a chord: more than one)
	uint8_t note[kNotes] = {};    // MIDI 0..127
	uint8_t vel = 100;            // 1..127
	uint8_t gate = 0;             // % of the step, 0 = the target's own gate
	uint8_t accent = 0, slide = 0;
	uint8_t prob = 100;           // %
	uint8_t cond = CC_ALWAYS;
	int8_t micro = 0;             // 1/24 of a step, - early
	uint8_t ratch = 1;            // 1..4
	// (souris) A step edited in the application's grid (StepClip::edit): the step it comes from in the
	// sequence as it is (-1 = a new one) and what was changed of it. All the rest of that step stays
	// (its locks, its envelope, its ornaments).
	enum Touch : uint16_t { T_NOTE = 1, T_VEL = 2, T_GATE = 4, T_ACCENT = 8, T_SLIDE = 16, T_PROB = 32, T_COND = 64, T_MICRO = 128, T_RATCH = 256 };
	int16_t from = -1;
	uint16_t touch = 0;
	int lowest() const {
		int v = 128;
		for (int i = 0; i < count; i++)
			v = note[i] < v ? note[i] : v;
		return count ? v : -1;
	}
	int highest() const {
		int v = -1;
		for (int i = 0; i < count; i++)
			v = note[i] > v ? note[i] : v;
		return v;
	}
	/// A note added (kept sorted low to high, no twice the same).
	void add(int n) {
		if (n < 0 || n > 127 || count >= kNotes)
			return;
		for (int i = 0; i < count; i++)
			if (note[i] == n)
				return;
		int i = count++;
		while (i > 0 && note[i - 1] > n) {
			note[i] = note[i - 1];
			i--;
		}
		note[i] = static_cast<uint8_t>(n);
	}
};

struct StepClip {
	static constexpr int kMaxSteps = 128;
	ClipStep step[kMaxSteps];
	int length = 0;          // 0 = nothing in it
	char source[12] = {};    // "RACINE"
	char division[8] = {};   // "1/16"
	int64_t sourceId = -1;   // the module copied from
	const void* scale = nullptr;  // (relecture) RACINE, SPORE: the scale and the root it was copied in
	int root = -1;                // (pasted in the same ones, a note out of the scale stays itself)
	// (souris) The grid of the application: a copy asked with it gives an empty sequence too and lets the
	// Push's gestures alone; a paste with it changes the steps edited only (ClipStep::from, touch).
	bool edit = false;
	bool sets(const ClipStep& s, int what) const { return !edit || s.from < 0 || (s.touch & what) != 0; }
	/// Step `i`, past the end of the sequence as it was (`len` steps) and back inside: what it had, had not been cleared.
	bool back(int i, int len) const { return edit && i >= len && i < length && step[i].from == i && !step[i].touch; }
	/// The step of the sequence as it was that `s` starts from, -1 = a new step.
	int base(const ClipStep& s, int steps) const { return edit && s.from >= 0 && s.from < steps ? s.from : -1; }
	bool empty() const { return length <= 0; }
	int notes() const {
		int n = 0;
		for (int i = 0; i < length; i++)
			n += step[i].kind == ClipStep::NOTE;
		return n;
	}
	void clear() {
		for (ClipStep& s : step)
			s = ClipStep();
		length = 0;
		source[0] = division[0] = 0;
		sourceId = -1;
		scale = nullptr;
		root = -1;
		edit = false;
	}
};

/// What a machine takes: its range (MIDI), notes a step, steps, and what a
/// chord becomes on a machine of one note (the bass: the lowest, the root of
/// the chord; a melody: the highest, the line on top).
struct StepTarget {
	int lo = 24, hi = 60;
	int voices = 1;
	int maxSteps = 64;
	bool pickLow = true;
};

/// `in` made to fit `t`: the length clipped, a chord cut to the voices
/// (one: the lowest or the highest; more: the lowest ones and the top), the
/// whole line moved by octaves so that its middle lands nearest the middle of
/// the range, then each note folded by octaves into the range.
inline void fitClip(const StepClip& in, const StepTarget& t, StepClip& out) {
	out = in;
	if (out.length > t.maxSteps)
		out.length = t.maxSteps < 0 ? 0 : t.maxSteps;
	int voices = t.voices < 1 ? 1 : (t.voices > ClipStep::kNotes ? ClipStep::kNotes : t.voices);
	int lo = 128, hi = -1;
	for (int i = 0; i < out.length; i++) {
		ClipStep& s = out.step[i];
		if (s.kind != ClipStep::NOTE || s.count == 0) {
			if (s.kind == ClipStep::NOTE)
				s.kind = ClipStep::REST;
			s.count = 0;
			continue;
		}
		if (s.count > voices) {
			ClipStep c = s;
			s.count = 0;
			if (voices == 1)
				s.add(t.pickLow ? c.lowest() : c.highest());
			else {
				for (int k = 0; k < voices - 1; k++)
					s.add(c.note[k]);
				s.add(c.note[c.count - 1]);
			}
		}
		lo = s.lowest() < lo ? s.lowest() : lo;
		hi = s.highest() > hi ? s.highest() : hi;
	}
	if (hi < 0)
		return;
	int shift = 0;
	{
		int mid2 = lo + hi, want2 = t.lo + t.hi;  // twice the middles
		int d = want2 - mid2;                      // twice the distance
		// The nearest multiple of twelve to d / 2.
		int q = d >= 0 ? (d + 12) / 24 : -((-d + 12) / 24);
		shift = 12 * q;
	}
	for (int i = 0; i < out.length; i++) {
		ClipStep& s = out.step[i];
		if (s.kind != ClipStep::NOTE)
			continue;
		ClipStep c = s;
		s.count = 0;
		for (int k = 0; k < c.count; k++) {
			int n = c.note[k] + shift;
			if (t.hi - t.lo >= 11) {
				while (n < t.lo)
					n += 12;
				while (n > t.hi)
					n -= 12;
			}
			n = n < t.lo ? t.lo : (n > t.hi ? t.hi : n);
			n = n < 0 ? 0 : (n > 127 ? 127 : n);
			s.add(n);
		}
	}
}

/// Duplicate + Clip: copy or paste. Plain: paste when the clipboard holds the
/// steps of another machine, else copy; Shift: the other one (an empty
/// clipboard: copy).
enum ClipAct { CLIP_COPY, CLIP_PASTE };
inline ClipAct clipGesture(bool boardFull, int64_t boardSource, int64_t self, bool shift) {
	bool paste = boardFull && boardSource != self;
	if (shift)
		paste = boardFull && !paste;
	return paste ? CLIP_PASTE : CLIP_COPY;
}
/// (2026-11-04) The gesture from what StepBoard::look() said (1 full, 0 empty,
/// -1 busy): -1 = do nothing (busy: a COPY then would overwrite the steps
/// copied before, a PASTE could not read them; it is pressed again).
inline int clipGestureOf(int look, int64_t boardSource, int64_t self, bool shift) {
	return look < 0 ? -1 : clipGesture(look > 0, boardSource, self, shift);
}

/// The one clipboard of the plugin (one DLL: every machine sees it). Written
/// and read on the audio threads of the machines (a button event, a menu ask
/// taken in process()), the menu reads its name on the UI thread. A try-lock,
/// never waited on: the rare reader or writer that finds it busy gives up and
/// says so (the gesture is a press, it is pressed again).
struct StepBoard {
	std::atomic<bool> busy{false};
	std::atomic<uint32_t> serial{0};  // one more each copy; 0 = never filled
	StepClip clip;

	bool lock() const { return !const_cast<std::atomic<bool>&>(busy).exchange(true, std::memory_order_acquire); }
	void unlock() const { const_cast<std::atomic<bool>&>(busy).store(false, std::memory_order_release); }
	/// False: busy, nothing written.
	bool put(const StepClip& c) {
		if (!lock())
			return false;
		clip = c;
		serial.fetch_add(1, std::memory_order_relaxed);
		unlock();
		return true;
	}
	/// False: busy or empty.
	bool take(StepClip& out) const { return takeOr(out) > 0; }
	/// (2026-11-04) 1 taken, 0 empty, -1 busy (nothing read).
	int takeOr(StepClip& out) const {
		if (!lock())
			return -1;
		bool ok = !clip.empty();
		if (ok)
			out = clip;
		unlock();
		return ok ? 1 : 0;
	}
	/// What is in it, without the steps: who, how many. False: busy or empty.
	bool peek(int64_t& source, int& length, char* name, size_t size) const { return look(source, length, name, size) > 0; }
	/// (2026-11-04) peek() telling busy from empty: 1 full, 0 empty, -1 busy
	/// (nothing read).
	int look(int64_t& source, int& length, char* name, size_t size) const {
		if (!lock())
			return -1;
		bool ok = !clip.empty();
		source = clip.sourceId;
		length = clip.length;
		if (size)
			std::snprintf(name, size, "%s", clip.source);
		unlock();
		return ok ? 1 : 0;
	}
	void clear() {
		if (!lock())
			return;
		clip.clear();
		unlock();
	}
};

/// The clipboard (an inline variable: one for the plugin, constant-initialised,
/// so that the first touch takes no guard).
inline StepBoard gStepBoard;
inline StepBoard& stepBoard() { return gStepBoard; }

/// A name in capitals for the display ("Racine" -> "RACINE").
inline void clipName(const char* from, char* out, size_t size) {
	size_t i = 0;
	for (; from && from[i] && i + 1 < size; i++) {
		char ch = from[i];
		out[i] = ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - 'a' + 'A') : ch;
	}
	if (size)
		out[i] = 0;
}

}  // namespace core
