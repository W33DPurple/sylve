#pragma once
// What Push Core decides about its fader wall and about the mute of a whole
// machine, kept free of Rack so that tests/test_wall.cpp checks it:
//   * the banks of the wall (Left / Right arrows, scene buttons). Core's own
//     eight channels (the machines heard without a cable) are the wall. Only
//     with the option "Pilot a MindMeld console" on (off by default, 2026-11-19
//     MIX) does a MindMeld in the rack add its banks before Core's;
//   * which mixer channel carries an instrument (Mute / Solo + its button);
//   * a pad tap that only selects a column;
//   * the line Shift shows: root, scale, tempo, swing, position;
//   * the pages that come over the instrument (Volume, Scales, Session): a
//     short press latches one, holding its button shows it while held.
#include "Shared.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>

namespace wall {

constexpr int kCoreChannels = 16;  // (2026-11-20, volume2) were 8

/// (2026-11-19, MIX) Whether Core pilots a MindMeld console (its wall, Mute /
/// Solo on its tracks): the patch key "consoleMindMeld". Off unless saved on:
/// a patch of before (no key) has Core as its console, MindMeld or not.
inline bool mindMeldOption(bool keyPresent, bool keyValue) { return keyPresent && keyValue; }
/// The banks of a MindMeld the wall shows: none while the option is off,
/// whatever is in the rack (a cable from Core into one of its tracks too).
inline int consoleBanksShown(bool option, bool bound, int consoleBanks) { return option && bound ? consoleBanks : 0; }

struct Banks {
	int console = 0;  // banks of the MindMeld console (2 or 3), 0 = none in the rack
	int core = 1;     // (volume2) Core's own banks: 1-8, and 9-16 when a ninth machine is heard

	int count() const { return console + (core > 1 ? 2 : 1); }
	/// Core's own channels: the only banks without a console, the last ones with.
	bool isCore(int bank) const { return bank >= console; }
	/// (volume2) The first channel of a bank of Core's (0 or 8).
	int coreFirst(int bank) const { return isCore(bank) && clamp(bank) - console > 0 ? 8 : 0; }
	int clamp(int bank) const { return bank < 0 ? 0 : (bank >= count() ? count() - 1 : bank); }
	/// Left (-1) and Right (+1): the banks do not wrap.
	int step(int bank, int direction) const { return clamp(clamp(bank) + direction); }
	/// Groups and returns: the last bank of the console.
	bool isBuses(int bank) const { return console > 0 && bank == console - 1; }
};

/// The bank in words, 16 characters at most (a display block).
inline void bankName(char* out, size_t size, const Banks& b, int bank, int tracks) {
	bank = b.clamp(bank);
	if (b.console == 0)
		std::snprintf(out, size, b.coreFirst(bank) ? "channels 9-16" : "channels 1-8");
	else if (b.isCore(bank))
		std::snprintf(out, size, b.coreFirst(bank) ? "Push Core ch 9-16" : "Push Core ch 1-8");
	else if (b.isBuses(bank))
		std::snprintf(out, size, "groups + returns");
	else
		std::snprintf(out, size, "tracks %d-%d", bank * 8 + 1, tracks < bank * 8 + 8 ? tracks : bank * 8 + 8);
}

/// The top lit pad of a column of Core's wall for a level (0..1), -1 = none.
inline int coreLitRow(float level) {
	return static_cast<int>(std::lround(level * 8.f)) - 1;
}
/// The faders of the console on the pads. Row 6 is the fader's own 0 dB, the
/// rows under it even steps of its travel down to nothing, the top row the end
/// of the travel (+6 dB on a MixMaster). `unity`: where 0 dB is on the travel
/// (0..1). On a MindMeld fader that is its default value, at 79 % of the travel
/// and not at the half: it is asked from the fader, not written here (a table
/// that took the half for 0 dB left the top pad at -7 dB).
constexpr int kUnityRow = 6;
inline float consoleRowLevel(int row, float unity) {
	if (!(unity > 0.f && unity < 1.f))
		unity = 0.5f;  // a fader that does not say: the half
	if (row <= 0)
		return 0.f;
	if (row > kUnityRow)
		return 1.f;
	return unity * static_cast<float>(row) / kUnityRow;
}
/// The top lit pad of a console column for a fader position (0..1).
inline int consoleLitRow(float scaled, float unity) {
	int best = 0;
	for (int r = 0; r < 8; r++)
		if (scaled >= consoleRowLevel(r, unity) - 0.02f)
			best = r;
	return best;
}
/// A pad sets the level of its column and selects it. The pad that already
/// shows the level (the top lit one) only selects: the level, which an encoder
/// may have set between two pads, does not jump to the pad's own value.
inline bool tapSelectsOnly(int row, int litRow) {
	return row == litRow;
}

/// The mixer channel that carries an instrument.
struct Route {
	enum Kind { None, Core, Console };
	Kind kind = None;
	int channel = -1;  // Core channel 0-15, or console track 0-15
};
/// `ref`: the instrument (core::Registry::Ref, 0 = nobody). `coreRefs`: what
/// feeds each of Core's channels (a cable in its inputs, or a machine heard
/// without one). `consoleRefs`: the instrument cabled straight into each track
/// input of the console. Core's own channel comes first: that is where a
/// machine without a cable is.
inline Route routeOf(uint32_t ref, const uint32_t* coreRefs, int coreCount, const uint32_t* consoleRefs, int consoleCount) {
	Route r;
	if (!ref)
		return r;
	for (int i = 0; i < coreCount; i++)
		if (coreRefs[i] == ref) {
			r.kind = Route::Core;
			r.channel = i;
			return r;
		}
	for (int i = 0; i < consoleCount; i++)
		if (consoleRefs[i] == ref) {
			r.kind = Route::Console;
			r.channel = i;
			return r;
		}
	return r;
}

/// The pages Core shows over the focused instrument. One rule for the three
/// buttons: a press shorter than kTapSeconds latches the page, a longer one
/// shows it only while the button is held; a press on the button of the
/// latched page closes it; Note closes whatever is up.
/// (2026-11-18, fix4) A page held for a quick look over a latched one gives
/// that one back when it is let go (Session latched, Volume held to check the
/// levels, let go = Session again): it fell to the machine, whose scene
/// buttons then launched its own scenes instead of the rack's.
struct Pages {
	enum Page : uint8_t { None, FaderWall, Mood, Session };
	static constexpr double kTapSeconds = 0.35;
	Page page = None;
	bool latched = false;
	double pressTime = 0.0;
	Page under = None;  // (fix4) the latched page a held one is over (None: the machine)

	bool up(Page p) const { return page == p; }
	void close() {
		page = None;
		latched = false;
		under = None;
	}
	/// The button of page `p`, at time `now` (seconds).
	void button(Page p, bool down, double now) {
		if (down) {
			if (page == p && latched) {
				close();
				return;
			}
			if (page != p && page != None && latched)
				under = page;  // a quick look over it, or a tap that replaces it (let go decides)
			else if (page != p)
				under = None;
			page = p;
			latched = false;
			pressTime = now;
		}
		else if (page == p && !latched) {
			if (now - pressTime < kTapSeconds) {
				latched = true;
				under = None;  // a tap: this page replaces the one it was over
			}
			else {
				Page back = under;
				close();
				if (back != None) {
					page = back;
					latched = true;
				}
			}
		}
	}
};

/// (2026-11-18, fix4) The bank Volume opens on. With a MindMeld console in the
/// rack the wall used to open on its first bank, even when the machine on the
/// Push is heard on one of Core's own channels (the downtempo rack: every
/// machine on Core, the console after it). Until a bank is chosen by hand
/// (Left / Right on the wall), the wall opens where the focused machine is
/// heard: Core's bank (the last), or the console's bank of its track.
/// `r` = the route of the focused machine (routeOf()).
inline int openBank(const Banks& b, int current, bool chosenByHand, const Route& r) {
	if (r.kind == Route::Core && !chosenByHand)  // (volume2) the bank of its channel, 1-8 or 9-16
		return b.clamp(b.console + (r.channel >= 8 && b.core > 1 ? 1 : 0));
	if (chosenByHand || b.console == 0)
		return b.clamp(current);
	if (r.kind == Route::Console && r.channel >= 0) {
		int bank = r.channel / 8;  // eight tracks a bank; the last bank of the console is its groups
		if (bank > b.console - 2)
			bank = b.console - 2;
		return b.clamp(bank < 0 ? 0 : bank);
	}
	return b.clamp(current);
}

/// The bottom line of the display while Shift is held: four blocks.
///   "root C#          Dreamy Dorian    120.0 bpm        sw 12% bar 3.2"
inline void globalLine(char* out, size_t size, const char* rootName, const char* moodName, const char* modeName, float bpm,
                       float swing, bool running, int64_t tick) {
	char scale[32], tempo[24], where[24];
	std::snprintf(scale, sizeof(scale), "%s %s", moodName, modeName);
	std::snprintf(tempo, sizeof(tempo), "%.1f bpm", static_cast<double>(bpm));
	int percent = static_cast<int>(std::lround(swing * 100.f));
	if (running)
		std::snprintf(where, sizeof(where), "sw %d%% bar %d.%d", percent, static_cast<int>(core::meter::barIndex(tick)) + 1,
		              core::meter::beatInBar(tick) + 1);
	else
		std::snprintf(where, sizeof(where), "sw %d%% stopped", percent);
	char root[24];
	std::snprintf(root, sizeof(root), "root %s", rootName);
	std::snprintf(out, size, "%-17.16s%-17.16s%-17.16s%.17s", root, scale, tempo, where);
}

}  // namespace wall
