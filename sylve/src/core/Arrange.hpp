#pragma once
// (2026-11-19, reanalyse 4, manques) ARRANGE: the rack scenes launched,
// recorded with their bars and played back (Elektron's song mode,
// Octatrack's arranger, Live's arrangement record). Pure C++17, nothing
// allocated (tests/test_arrange.cpp). Push Core holds one.
//
// On the Session page:
//   Record            empty: records (from the next bar, or from Play);
//                     recording: the end (the set is kept); a set kept:
//                     plays it back (from the next bar, or from Play);
//                     playing: off (what plays goes on).
//   Delete + Record   erases the set.
//   Shift + Record    the WAV of the set, as before (core/SetRecorder.hpp).
// What is recorded: each rack scene that lands (a tap, Select + scene, a
// chain, a transition), at its bar, counted from the start; the scene that
// played when the recording started is its bar 0. Playing back asks each
// scene in the bar before its own (it lands on its bar line, as a chain
// does). The hand wins: a scene that lands and was not asked by the set ends
// the playback. At the end of the set (its length) the playback stops and
// the last scene plays on. Clock stopped: the recording ends there; a
// playback starts again from its first scene at the next Play.
//
// In the patch: "L<bars>;<bar>:<scene>,<bar>:<scene>,..." (scenes from 0).
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace core {

struct Arrange {
	static constexpr int kEvents = 256;
	enum State : int { OFF = 0, REC = 1, PLAY = 2 };
	int count = 0;
	int32_t bar[kEvents] = {};
	int16_t scene[kEvents] = {};
	int32_t lengthBars = 0;
	int state = OFF;
	int64_t startBar = 0;  // the absolute bar of the set's bar 0
	int cursor = 0;        // PLAY: the next event to ask
	int expect = -1;       // PLAY: the scene asked last (its landing is the set's)
	int dropped = 0;       // (v10 console) REC: changes past the 256th, not kept (Core says it once)

	bool has() const { return count > 0 && lengthBars > 0; }
	void clear() {
		count = 0;
		lengthBars = 0;
		state = OFF;
		cursor = 0;
		expect = -1;
		dropped = 0;
	}

	// --- recording ---------------------------------------------------------------
	/// Record pressed on an empty set. `curBar`: the bar the clock is in;
	/// `playing`: the rack scene that plays (-1 none).
	void record(bool running, int64_t curBar, int playing) {
		clear();
		state = REC;
		startBar = running ? curBar + 1 : 0;
		if (playing >= 0)
			add(0, playing);
	}
	void add(int32_t b, int s) {
		if (count > 0 && bar[count - 1] == b) {  // two in the same bar: the last one
			scene[count - 1] = static_cast<int16_t>(s);
			return;
		}
		if (count > 0 && scene[count - 1] == s)
			return;  // the same scene again: nothing changes
		if (count >= kEvents) {
			dropped++;  // (v10) said, no longer silently
			return;
		}
		bar[count] = b;
		scene[count] = static_cast<int16_t>(s);
		count++;
	}
	/// Rack scene `s` landed in absolute bar `b`.
	void landed(int s, int64_t b) {
		if (state == REC) {
			if (s >= 0)
				add(static_cast<int32_t>(b < startBar ? 0 : b - startBar), s);
		}
		else if (state == PLAY && s != expect && expect >= 0)
			state = OFF;  // the hand took over
	}
	/// Record pressed while recording (or the clock stopped): the set ends at
	/// the bar line after `curBar` (at least one bar). False: nothing recorded.
	bool finish(int64_t curBar) {
		state = OFF;
		int64_t len = curBar + 1 - startBar;
		if (count > 0 && len < bar[count - 1] + 1)
			len = bar[count - 1] + 1;
		lengthBars = static_cast<int32_t>(len < 1 ? 1 : len);
		if (count == 0)
			lengthBars = 0;
		return has();
	}

	// --- playback ----------------------------------------------------------------
	/// Record pressed on a set kept. Returns its first scene, to launch now:
	/// on the next bar line (the clock runs: the set starts there), or at once
	/// (stopped: the set starts with Play). The others: onBar().
	int play(bool running, int64_t curBar) {
		if (!has())
			return -1;
		state = PLAY;
		startBar = running ? curBar + 1 : 0;
		cursor = 1;
		expect = scene[0];
		return scene[0];
	}
	/// The clock stopped while it played: from the first scene at the next Play.
	int rewind() {
		if (state != PLAY)
			return -1;
		return play(false, 0);
	}
	/// At the first tick of absolute bar `b` while the clock runs: the scene to
	/// ask for the next bar line (-1 none). -2: the set is over (state OFF).
	int onBar(int64_t b) {
		if (state != PLAY)
			return -1;
		int64_t rel = b + 1 - startBar;  // the set's bar that starts on the next bar line
		if (rel > lengthBars) {
			state = OFF;
			return -2;
		}
		int ask = -1;
		while (cursor < count && bar[cursor] <= rel) {
			if (bar[cursor] == rel)
				ask = scene[cursor];
			cursor++;
		}
		if (ask >= 0)
			expect = ask;
		return ask;
	}

	// --- the patch -----------------------------------------------------------------
	void toText(char* out, size_t size) const {
		if (size == 0)
			return;
		out[0] = 0;
		if (!has())
			return;
		size_t at = 0;
		int n = std::snprintf(out, size, "L%d;", static_cast<int>(lengthBars));
		if (n < 0 || static_cast<size_t>(n) >= size)
			return;
		at = static_cast<size_t>(n);
		for (int i = 0; i < count; i++) {
			n = std::snprintf(out + at, size - at, "%s%d:%d", i ? "," : "", static_cast<int>(bar[i]), static_cast<int>(scene[i]));
			if (n < 0 || at + static_cast<size_t>(n) >= size)
				break;
			at += static_cast<size_t>(n);
		}
	}
	/// Room for the longest text.
	static constexpr size_t kTextMax = 16 + kEvents * 12;
	void fromText(const char* in, int scenes) {
		clear();
		if (!in || in[0] != 'L')
			return;
		char* end = nullptr;
		long len = std::strtol(in + 1, &end, 10);
		if (!end || *end != ';' || len < 1)
			return;
		const char* p = end + 1;
		int32_t last = -1;
		while (*p && count < kEvents) {
			long b = std::strtol(p, &end, 10);
			if (!end || end == p || *end != ':')
				break;
			const char* q = end + 1;
			long s = std::strtol(q, &end, 10);
			if (!end || end == q)
				break;
			if (b > last && b >= 0 && s >= 0 && s < scenes) {
				bar[count] = static_cast<int32_t>(b);
				scene[count] = static_cast<int16_t>(s);
				count++;
				last = static_cast<int32_t>(b);
			}
			p = end;
			if (*p == ',')
				p++;
		}
		lengthBars = count > 0 ? static_cast<int32_t>(len < last + 1 ? last + 1 : len) : 0;
	}
};

}  // namespace core
