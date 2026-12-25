#pragma once
// (2026-11-19, reanalyse 4, manques) PAGE MUTATE and PAGE DICE: the dice on
// the eight encoders under the hand, the same on every machine. Pure C++17,
// no Rack dependency, nothing allocated (tests/test_pagedice.cpp).
//
// Where it comes from: the "randomize" of a page of a synth (MicroFreak,
// Digitone's per-page randomize, Live 12's rack randomize on Push 3). Here
// GEN and MUTATE already re-roll a whole machine (its style, its Target); what
// was missing was the dice on ONE page: the filter only, the envelopes only,
// the eight play encoders of Note only, without the rest moving.
//
//   Select + New          PAGE MUTATE: each of the eight things the encoders
//                         turn right now moves a little (a switch rarely moves,
//                         by one place).
//   Select + Shift + New  PAGE DICE: each one is drawn again over its range
//                         (a curve that prefers the middle: few extremes), a
//                         switch anywhere.
//   Undo                  takes the whole page back, in one press (PlayWrite's
//                         one level of undo, shared with the machine's own).
//
// Play running: the dice lands on the next bar (as GEN / MUTATE); stopped: at
// once. A level is never touched (LEVEL, VOLUME, GAIN, MASTER, OUTPUT, CEILING,
// LIMIT, TRIM in the name): no jump of loudness on stage. The machine whose
// encoders turn nothing that can be automated says so. ECORCE has none of it
// (Instrument::pageDiceAllowed()).
#include <cctype>
#include <cstdint>
#include <cstring>

namespace core {

enum PageDiceKind : uint8_t { PD_MUTATE = 0, PD_DICE = 1 };

/// How far PAGE MUTATE moves a continuous control (of its whole travel, at most).
constexpr float kPageMutateSpread = 0.12f;
/// PAGE MUTATE: the chance that a switch moves (by one place).
constexpr float kPageMutateSwitch = 0.15f;

/// A tiny generator of its own (xorshift32): the same seed, the same dice.
struct PageRng {
	uint32_t s = 0x9E3779B9u;
	void seed(uint32_t v) { s = v ? v : 0x9E3779B9u; }
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }  // [0, 1)
};

/// A level, by its name: never diced. Case does not matter.
inline bool pageDiceIsLevel(const char* name) {
	if (!name)
		return false;
	char up[40];
	size_t n = 0;
	for (; name[n] && n + 1 < sizeof(up); n++)
		up[n] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[n])));
	up[n] = 0;
	static const char* const kWords[] = {"LEVEL", "VOLUME", "GAIN", "MASTER", "OUTPUT", "CEIL", "LIMIT", "TRIM", "LVL"};
	for (const char* w : kWords)
		if (std::strstr(up, w))
			return true;
	// "VOL" alone or as a word (VOL, CH VOL) but not inside another word (VOLT...).
	for (const char* p = std::strstr(up, "VOL"); p; p = std::strstr(p + 1, "VOL")) {
		bool startOk = p == up || !std::isalpha(static_cast<unsigned char>(p[-1]));
		bool endOk = !std::isalpha(static_cast<unsigned char>(p[3]));
		if (startOk && endOk)
			return true;
	}
	return false;
}

/// The new value (0..1) of one control. `now`: its value (0..1); `steps`: 0 =
/// continuous, n > 0 = a switch with n + 1 places (0..n).
inline float pageDiceValue(PageDiceKind kind, float now, int steps, PageRng& rng) {
	now = now < 0.f ? 0.f : (now > 1.f ? 1.f : now);
	if (steps > 0) {
		int place = static_cast<int>(now * static_cast<float>(steps) + 0.5f);
		if (kind == PD_DICE)
			place = static_cast<int>(rng.uni() * static_cast<float>(steps + 1));
		else if (rng.uni() < kPageMutateSwitch && steps > 1)  // an on / off switch never moves on a MUTATE
			place += rng.uni() < 0.5f ? -1 : 1;
		place = place < 0 ? 0 : (place > steps ? steps : place);
		return static_cast<float>(place) / static_cast<float>(steps);
	}
	float v;
	if (kind == PD_DICE)
		v = (rng.uni() + rng.uni() + rng.uni()) * (1.f / 3.f);  // prefers the middle: few extremes
	else
		v = now + (rng.uni() + rng.uni() - 1.f) * kPageMutateSpread;  // triangle, at most the spread
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

/// One control of the page to dice.
struct PageDiceItem {
	int target = -1;   // what the encoder turns (PlayHost::autoTarget), -1 = nothing
	float now = 0.f;   // its value, 0..1
	int steps = 0;     // 0 = continuous, n = a switch of n + 1 places
	bool level = false;  // a level: kept as it is
};

/// The dice asked, waiting for its bar (or landing at once): the targets and
/// their new values, drawn when asked (the display can say how many).
struct PageDice {
	static constexpr int kMax = 8;
	bool pending = false;
	PageDiceKind kind = PD_MUTATE;
	int count = 0;
	int target[kMax] = {-1, -1, -1, -1, -1, -1, -1, -1};
	float value[kMax] = {};
	PageRng rng;

	/// Draws the dice over `items` (n of them). Duplicates and levels are left
	/// out. Returns how many controls will move (0 = nothing to dice: nothing
	/// pending).
	int ask(PageDiceKind k, const PageDiceItem* items, int n) {
		kind = k;
		count = 0;
		for (int i = 0; i < n && i < kMax; i++) {
			const PageDiceItem& it = items[i];
			if (it.target < 0 || it.level)
				continue;
			bool seen = false;
			for (int j = 0; j < count; j++)
				if (target[j] == it.target)
					seen = true;
			if (seen)
				continue;
			target[count] = it.target;
			value[count] = pageDiceValue(k, it.now, it.steps, rng);
			count++;
		}
		pending = count > 0;
		return count;
	}
	void cancel() { pending = false; }
	/// (fusion 6, live's rule) Undo while the dice waits for its bar: only the
	/// dice goes, nothing else is undone (true = Undo was taken). Redo: no.
	bool undoCancels(bool redo) {
		if (redo || !pending)
			return false;
		pending = false;
		return true;
	}
	/// The tick where a waiting dice lands: the first tick of a bar.
	static bool landsAt(int64_t tick, int ticksPerBar) { return ticksPerBar > 0 && tick % ticksPerBar == 0; }
	/// Takes the dice (the caller writes target[i] = value[i] for i < count).
	bool take() {
		if (!pending)
			return false;
		pending = false;
		return true;
	}
};

}  // namespace core
