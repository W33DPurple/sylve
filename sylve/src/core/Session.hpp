#pragma once
// The Session page: the scenes of the rack and the overview, on one page.
// Pure C++17, no Rack dependency (tests/test_session.cpp).
//
// A column is an instrument of the rack, in rack order, whether it holds
// patterns or not; a row is a pattern (top row = pattern 1, next to scene
// button 1). The view owns nothing: it reads what each instrument publishes in
// its core::PatternLink and writes requests there. The instrument changes
// pattern in its own process(), on its own boundary, exactly as when its own
// pattern button is pressed; a whole-rack scene may ask for the bar line
// instead (EVERYBODY ON THE BAR).
//
//   pad            that instrument goes to that pattern (again on the one that
//                  plays: it stops, when the instrument can be silent)
//   scene button   every instrument goes to its pattern of that scene: a scene
//   lower row      mute that column's machine (the caller does it: the view
//                  only says which column)
//
// What a scene asks of each column (2026-11-02): by default the pattern of its
// own row, for everybody, as it always was. A scene can say otherwise, column
// by column: another pattern, or nothing (that machine stops; one that cannot
// be silent is left as it plays). That choice is the SceneMap below, kept per
// instrument (its Rack module id, which a saved patch keeps), saved by Push
// Core. Push Core edits it while a scene button is held:
//   scene held + pad          that column plays that pattern in this scene
//                             (the same pad again: nothing for that column)
//   Delete + scene            the scene back to "same row for everybody"
//   Duplicate + scene + scene the second gets the choices of the first
//
// What a column shows:
//   patterns       lit = playing, blinking white = waiting, dim = holds
//                  something, faint = empty; red instead of its colour = muted
//   no pattern     one pad at the top: its colour when it sounds, grey when
//                  it is silent, red when muted
//   lower button   red = muted, green = it has automation lanes, amber = neither
//   display        its name (with * when it has automation lanes), what plays
//
// Push Core shows the page on the Session button and fills the columns; the
// Push Session module shows the same matrix on the screen.
//
// THE CHAIN OF THE RACK'S SCENES (2026-11-04, core/SceneChain.hpp): a scene
// button held + another scene button = the scene held chains to the other one
// (the same pair again = the chain off); the press of the held one is taken
// back as by an edit. A pass is a number of bars, the same for every scene
// (Bars, 1..16, 4 at first); a scene that chains plays Times passes, then the
// rack goes to the next scene on the bar line, as if its button had been
// pressed then. While a scene button is held, encoder 1 = its Times, encoder
// 2 = the bars of a pass (2026-11-05, charter live 3: encoder 1 = Next,
// 2 = Times, 3 = the bars of a pass, as on every machine). The table is part of the SceneMap (its Undo, the
// patch: "sceneChain", "sceneChainBars"); ChainRunner counts the bars.
//
// LIVE (2026-11-05): a rack scene has a NAME (8 characters, scene held + User
// on Push Core's Session page; part of the map, its Undo and the patch:
// "sceneNames"); ChainRunner::position() says where the scene that plays is
// in its phrase ("DROP1 13/16 > BREAK"); View::reload() asks every column the
// scene plays for its pattern as stored by hand (Select + scene); View::
// snapshot() makes a scene of what plays now (Duplicate + one scene).
#include "Guide.hpp"
#include "SceneChain.hpp"
#include "SceneMood.hpp"  // (2026-11-05) wave 3: scene key & tempo
#include "ScenePages.hpp"  // (2026-11-05) wave 4: 32 rack scenes, pages A-D
#include "SceneRoles.hpp"  // (lot 1212 jointures) a scene derived for a role
#include "Shared.hpp"
//
// 32 SCENES (2026-11-05, wave 4, core/ScenePages.hpp): a scene is a number
// 0..31 (A1..D8) everywhere in the map, the chain, the names, the moods; the
// scene buttons are the eight of the page shown (View::scenePage). "The same
// row" of scene n is the row of its button (rowOfScene(n)): B3 asks pattern 3.

#include <cstdio>
#include <cstring>

namespace session {

constexpr int kColumns = push::kPadCols;  // on the pads at once
constexpr int kRows = push::kPadRows;
constexpr int kMaxColumns = 96;           // every instrument, twice (patterns and loops)
constexpr int kBlinkTicks = core::kPPQN / 2;  // a waiting pad blinks on the eighth notes

// --- what each scene asks of each instrument ------------------------------------
constexpr int kSameRow = -1;   // the default: the pattern of the scene's own row
constexpr int kNothing = -2;   // that machine stops (left alone when it cannot stop)
constexpr int64_t kNoKey = -1;  // a column without a stable name: always the default

/// A copy of the map in one plain struct (Push Core's Undo keeps these).
// (2026-11-05) wave 4: every table below has the 32 scenes (kScenes), not 8.
struct SceneMapData {
	int64_t keys[kMaxColumns];
	int8_t cells[kMaxColumns][kScenes];
	// (2026-11-04) the chain of the scenes and the bars of a pass.
	core::ChainLink chain[kScenes];
	int chainBars;
	char names[kScenes][9];  // (2026-11-05) the names of the scenes, "" = none
	scenemood::SceneMood moods[kScenes];  // (2026-11-05) wave 3: scene key & tempo (KEEP = default)
	uint16_t mutes[kScenes], solos[kScenes];  // (lot2012 rack) SCENE MUTES
	uint64_t cuts[kScenes];  // (voies)
	uint32_t mutesHas;
	// (corrjeu) An entry of Session's Undo that holds the rack's clock, not its scenes.
	enum Clock : uint8_t { CLOCK_NONE = 0, CLOCK_TEMPO, CLOCK_METER };
	uint8_t clock;
	bool half;
	float bpm;
	int meter;
};
/// The bars of a pass of the rack's scenes: 4 at first, up to 16.
constexpr int kChainBarsDefault = 4;
constexpr int kChainBarsPerPassMax = 16;
using RackChain = core::SceneChain<kScenes>;
/// (2026-11-05) wave 4: "A1 x2 > B3", "A1: no chain" (the rack's scenes by their tags).
inline void rackChainText(const RackChain& t, int n, char* out, size_t size) {
	if (t.hasAlt(n))  // (lot2012 core2) "A1 x2 > B3 70% / C1": A at 70 %, B else
		std::snprintf(out, size, "%s x%d > %s %d%% / %s", sceneTag(n), t.times(n), sceneTag(t.next(n)), t.chance(n), sceneTag(t.alt(n)));
	else if (t.chained(n))
		std::snprintf(out, size, "%s x%d %s %s", sceneTag(n), t.times(n), t.isAny(n) ? "?>" : ">", sceneTag(t.next(n)));  // (reanalyse 4) "?>": at random
	else
		std::snprintf(out, size, "%s: no chain", sceneTag(n));
}

/// What each scene asks of each column, kSameRow where nobody said otherwise.
/// A column is named by its key: the Rack module id of its instrument, twice
/// (its patterns, its note loops). The cells are atomics: Push Core edits them
/// on its thread, a Push Session module launches scenes on its own. A slot that
/// went back to the default everywhere is free again. Nothing allocated.
struct SceneMap {
	static constexpr int kSlots = kMaxColumns;
	std::atomic<int64_t> keys[kSlots];
	std::atomic<int8_t> cells[kSlots][kScenes];
	// (2026-11-04) The chain of the scenes: what each scene goes to (-1 none),
	// after how many passes, and the bars of a pass (Push Core edits them).
	std::atomic<int8_t> chainNext[kScenes];
	std::atomic<uint8_t> chainTimes[kScenes];
	/// (reanalyse 4, manques) The scenes whose chain is "?" (at random), a bit each.
	std::atomic<uint32_t> chainAny{0};
	std::atomic<int> chainBars{kChainBarsDefault};
	// (lot2012 core2) The second outcome of each chain: B (-1 none) and the chance of A (100 = A always).
	std::atomic<int8_t> chainAlt[kScenes];
	std::atomic<uint8_t> chainChance[kScenes];
	/// (2026-11-05) The names of the scenes ("" = none, "A3" is shown). Push
	/// Core alone writes them, on its thread.
	char names[kScenes][9] = {};
	/// (2026-11-05) wave 3: scene key & tempo (core/SceneMood.hpp), KEEP by
	/// default. Push Core alone writes them, on its thread.
	scenemood::SceneMood moods[kScenes];
	/// (lot2012 rack) SCENE MUTES: the mutes and solos of Core's 16 channels
	/// a scene keeps (bit c = channel c), `mutesHas` a bit a scene (none: the
	/// scene leaves the mutes alone, as before). Push Core alone writes them.
	uint16_t mutes[kScenes] = {}, solos[kScenes] = {};
	/// (voies) The machines cut alone out of a channel they share, a bit a place
	/// (core/ChannelOrder.hpp: channel * kShare + place).
	uint64_t cuts[kScenes] = {};
	uint32_t mutesHas = 0;
	bool hasMutes(int n) const { return validScene(n) && ((mutesHas >> n) & 1u) != 0; }
	void setMutes(int n, uint16_t m, uint16_t s, uint64_t c = 0) {
		if (!validScene(n))
			return;
		mutes[n] = m;
		solos[n] = s;
		cuts[n] = c;
		mutesHas |= 1u << n;
	}
	void dropMutes(int n) {
		if (!validScene(n))
			return;
		mutes[n] = solos[n] = 0;
		cuts[n] = 0;
		mutesHas &= ~(1u << n);
	}

	SceneMap() { clear(); }

	static int64_t keyOf(int64_t moduleId, bool loops) { return moduleId < 0 ? kNoKey : moduleId * 2 + (loops ? 1 : 0); }
	// (patterns32) a scene can name any of a machine's 32 patterns (A1-D8).
	static bool valid(int v) { return v == kSameRow || v == kNothing || (v >= 0 && v < kScenes); }

	void clear() {
		for (int s = 0; s < kSlots; s++) {
			keys[s].store(kNoKey, std::memory_order_relaxed);
			for (auto& c : cells[s])
				c.store(static_cast<int8_t>(kSameRow), std::memory_order_relaxed);
		}
		clearChain();
		for (auto& n : names)
			n[0] = 0;
		for (auto& m : moods)  // (2026-11-05) wave 3: scene key & tempo
			m = scenemood::SceneMood();
		for (int n = 0; n < kScenes; n++)  // (lot2012 rack) SCENE MUTES
			dropMutes(n);
	}
	/// (2026-11-05) Scene `n`'s name, "" when it has none.
	const char* name(int n) const { return validScene(n) ? names[n] : ""; }
	/// Its name or "A3" (wave 4: was "S3"), for the display (8 characters at most).
	void label(int n, char* out, size_t size) const {
		if (validScene(n) && names[n][0])
			std::snprintf(out, size, "%.8s", names[n]);
		else
			std::snprintf(out, size, "%s", sceneTag(n));
	}
	/// (2026-11-05) wave 4: nothing at all for scene `n` (no choice, chain,
	/// name, key or tempo): the patch need not list it.
	bool sceneBlank(int n) const {
		return sceneIsDefault(n) && next(n) < 0 && chainTimes[n].load(std::memory_order_relaxed) <= 1 && !names[n][0]
		       && moods[n].isDefault() && moods[n].ramp == 0 && !hasMutes(n);
	}
	/// Trailing spaces go; "" = no name.
	void setName(int n, const char* text) {
		if (!validScene(n))
			return;
		std::snprintf(names[n], sizeof(names[n]), "%.8s", text ? text : "");
		int end = static_cast<int>(std::strlen(names[n]));
		while (end > 0 && names[n][end - 1] == ' ')
			names[n][--end] = 0;
	}

	// --- the chain of the scenes (2026-11-04) ------------------------------------
	void clearChain() {
		for (int r = 0; r < kScenes; r++) {
			chainNext[r].store(-1, std::memory_order_relaxed);
			chainTimes[r].store(1, std::memory_order_relaxed);
			chainAlt[r].store(-1, std::memory_order_relaxed);  // (lot2012 core2)
			chainChance[r].store(100, std::memory_order_relaxed);
		}
		chainAny.store(0, std::memory_order_relaxed);
		chainBars.store(kChainBarsDefault, std::memory_order_relaxed);
	}
	/// The table as it is (the links only).
	void chainTable(RackChain& out) const {
		for (int r = 0; r < kScenes; r++) {
			out.link[r].next = chainNext[r].load(std::memory_order_relaxed);
			out.link[r].times = chainTimes[r].load(std::memory_order_relaxed);
			out.link[r].any = ((chainAny.load(std::memory_order_relaxed) >> r) & 1u) != 0;  // (reanalyse 4)
			out.link[r].alt = chainAlt[r].load(std::memory_order_relaxed);  // (lot2012 core2)
			out.link[r].chance = chainChance[r].load(std::memory_order_relaxed);
		}
	}
	void setChainTable(const RackChain& t) {
		for (int r = 0; r < kScenes; r++) {
			chainNext[r].store(t.chained(r) ? t.link[r].next : static_cast<int8_t>(-1), std::memory_order_relaxed);
			chainTimes[r].store(static_cast<uint8_t>(t.times(r)), std::memory_order_relaxed);
			chainAlt[r].store(t.alt(r) >= 0 ? t.link[r].alt : static_cast<int8_t>(-1), std::memory_order_relaxed);  // (lot2012 core2)
			chainChance[r].store(static_cast<uint8_t>(t.chance(r)), std::memory_order_relaxed);
		}
		uint32_t any = 0;  // (reanalyse 4) "?"
		for (int r = 0; r < kScenes; r++)
			if (t.isAny(r))
				any |= 1u << r;
		chainAny.store(any, std::memory_order_relaxed);
	}

	int next(int scene) const {
		int n = scene >= 0 && scene < kScenes ? chainNext[scene].load(std::memory_order_relaxed) : -1;
		return n >= 0 && n < kScenes ? n : -1;
	}
	int barsPerPass() const {
		int b = chainBars.load(std::memory_order_relaxed);
		return b < 1 ? 1 : (b > kChainBarsPerPassMax ? kChainBarsPerPassMax : b);
	}
	void setBarsPerPass(int b) { chainBars.store(b < 1 ? 1 : (b > kChainBarsPerPassMax ? kChainBarsPerPassMax : b), std::memory_order_relaxed); }
	int find(int64_t key) const {
		if (key < 0)
			return -1;
		for (int s = 0; s < kSlots; s++)
			if (keys[s].load(std::memory_order_relaxed) == key)
				return s;
		return -1;
	}
	int get(int64_t key, int scene) const {
		int s = find(key);
		if (s < 0 || scene < 0 || scene >= kScenes)
			return kSameRow;
		return cells[s][scene].load(std::memory_order_relaxed);
	}
	/// False: no key, or no free slot left (the caller may prune() and retry).
	bool set(int64_t key, int scene, int value) {
		if (key < 0 || scene < 0 || scene >= kScenes || !valid(value))
			return false;
		int s = find(key);
		if (s < 0) {
			if (value == kSameRow)
				return true;  // nothing to remember
			for (int f = 0; f < kSlots && s < 0; f++)
				if (keys[f].load(std::memory_order_relaxed) == kNoKey)
					s = f;
			if (s < 0)
				return false;
			for (auto& c : cells[s])
				c.store(static_cast<int8_t>(kSameRow), std::memory_order_relaxed);
			keys[s].store(key, std::memory_order_relaxed);
		}
		cells[s][scene].store(static_cast<int8_t>(value), std::memory_order_relaxed);
		freeIfDefault(s);
		return true;
	}
	/// The scene back to "the same row for everybody".
	void resetScene(int scene) {
		if (scene < 0 || scene >= kScenes)
			return;
		chainNext[scene].store(-1, std::memory_order_relaxed);  // (2026-11-04) and its chain off
		chainTimes[scene].store(1, std::memory_order_relaxed);
		chainAlt[scene].store(-1, std::memory_order_relaxed);  // (lot2012 core2)
		chainChance[scene].store(100, std::memory_order_relaxed);
		moods[scene] = scenemood::SceneMood();  // (2026-11-05) wave 3: key & tempo back to KEEP
		dropMutes(scene);  // (lot2012 rack) SCENE MUTES
		for (int s = 0; s < kSlots; s++) {
			if (keys[s].load(std::memory_order_relaxed) == kNoKey)
				continue;
			cells[s][scene].store(static_cast<int8_t>(kSameRow), std::memory_order_relaxed);
			freeIfDefault(s);
		}
	}
	/// Scene `to` gets the choices of scene `from`. A choice of the same row
	/// stays the same row (scene 2 on "row 2" copied to scene 5 = "row 5"); a
	/// pattern named stays that pattern.
	void copyScene(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes || from == to)
			return;
		// (2026-11-04) its chain too.
		chainNext[to].store(chainNext[from].load(std::memory_order_relaxed), std::memory_order_relaxed);
		chainTimes[to].store(chainTimes[from].load(std::memory_order_relaxed), std::memory_order_relaxed);
		chainAlt[to].store(chainAlt[from].load(std::memory_order_relaxed), std::memory_order_relaxed);  // (lot2012 core2)
		chainChance[to].store(chainChance[from].load(std::memory_order_relaxed), std::memory_order_relaxed);
		moods[to] = moods[from];  // (2026-11-05) wave 3: its key & tempo too
		if (hasMutes(from))  // (lot2012 rack) SCENE MUTES
			setMutes(to, mutes[from], solos[from], cuts[from]);
		else
			dropMutes(to);
		for (int s = 0; s < kSlots; s++) {
			if (keys[s].load(std::memory_order_relaxed) == kNoKey)
				continue;
			int v = cells[s][from].load(std::memory_order_relaxed);
			cells[s][to].store(static_cast<int8_t>(v == rowOfScene(to) ? kSameRow : v), std::memory_order_relaxed);  // (2026-11-05) wave 4: its row
			freeIfDefault(s);
		}
	}
	/// (v1 coherence, 2026-11-23) A PATCH FROM BEFORE THE 32 PATTERNS (patterns32):
	/// there, rack scene B3 asked each machine its pattern 3; now it asks its
	/// pattern B3, empty in such a patch. So that it is heard as before, each
	/// rack scene of pages B-D that is in use (it says something: a choice, a
	/// name, a chain, a key; a scene chains to it; or it plays, `playing`) asks a
	/// machine of 32 patterns whose B-D are all empty (`used`: its bit mask) for
	/// its pattern of page A of the same row, when that one holds something and
	/// the scene left that machine at "the same row". The choice is an ordinary
	/// one (scene held + pad changes it, Delete + scene undoes it). `keys`,
	/// `used`, `counts`: the columns (their key, their patterns, how many they
	/// have). Returns how many choices were made.
	int legacyPagesFill(const int64_t* keys, const uint32_t* used, const int* counts, int n, int playing) {
		bool inUse[kScenes] = {};
		for (int s = kScenesPerPage; s < kScenes; s++)
			inUse[s] = !sceneBlank(s) || s == playing;
		for (int s = 0; s < kScenes; s++) {
			int to = next(s);
			if (to >= kScenesPerPage && to < kScenes)
				inUse[to] = true;
		}
		int made = 0;
		for (int i = 0; i < n; i++) {
			if (keys[i] == kNoKey || counts[i] != kMachinePatterns || (used[i] & ~0xFFu) != 0 || used[i] == 0)
				continue;
			for (int s = kScenesPerPage; s < kScenes; s++) {
				int row = rowOfScene(s);
				if (!inUse[s] || get(keys[i], s) != kSameRow || !((used[i] >> row) & 1u))
					continue;
				if (set(keys[i], s, row))
					made++;
			}
		}
		return made;
	}
	/// True: nobody says otherwise for that scene.
	bool sceneIsDefault(int scene) const {
		for (int s = 0; s < kSlots; s++)
			if (keys[s].load(std::memory_order_relaxed) != kNoKey
			    && cells[s][scene].load(std::memory_order_relaxed) != kSameRow)
				return false;
		return true;
	}
	/// Frees the slots of the instruments that are not in `live` (the keys of
	/// the columns now): room, when the table is full of machines long gone.
	void prune(const int64_t* live, int n) {
		for (int s = 0; s < kSlots; s++) {
			int64_t k = keys[s].load(std::memory_order_relaxed);
			if (k == kNoKey)
				continue;
			bool found = false;
			for (int i = 0; i < n && !found; i++)
				found = live[i] == k;
			if (!found)
				keys[s].store(kNoKey, std::memory_order_relaxed);
		}
	}

	void save(SceneMapData& d) const {
		d.clock = SceneMapData::CLOCK_NONE;
		d.half = false;
		d.bpm = 0.f;
		d.meter = 0;
		for (int s = 0; s < kSlots; s++) {
			d.keys[s] = keys[s].load(std::memory_order_relaxed);
			for (int r = 0; r < kScenes; r++)
				d.cells[s][r] = cells[s][r].load(std::memory_order_relaxed);
		}
		RackChain c;
		chainTable(c);
		for (int r = 0; r < kScenes; r++)
			d.chain[r] = c.link[r];
		d.chainBars = barsPerPass();
		std::memcpy(d.names, names, sizeof(names));
		for (int r = 0; r < kScenes; r++)  // (2026-11-05) wave 3: scene key & tempo
			d.moods[r] = moods[r];
		std::memcpy(d.mutes, mutes, sizeof(mutes));  // (lot2012 rack) SCENE MUTES
		std::memcpy(d.solos, solos, sizeof(solos));
		std::memcpy(d.cuts, cuts, sizeof(cuts));
		d.mutesHas = mutesHas;
	}
	void load(const SceneMapData& d) {
		for (int s = 0; s < kSlots; s++) {
			for (int r = 0; r < kScenes; r++)
				cells[s][r].store(valid(d.cells[s][r]) ? d.cells[s][r] : static_cast<int8_t>(kSameRow), std::memory_order_relaxed);
			keys[s].store(d.keys[s] < 0 ? kNoKey : d.keys[s], std::memory_order_relaxed);
		}
		RackChain c;
		for (int r = 0; r < kScenes; r++)
			c.link[r] = d.chain[r];
		setChainTable(c);
		setBarsPerPass(d.chainBars);
		for (int r = 0; r < kScenes; r++)
			setName(r, d.names[r]);
		for (int r = 0; r < kScenes; r++) {  // (2026-11-05) wave 3: scene key & tempo
			moods[r] = d.moods[r];
			moods[r].sanitize();
		}
		std::memcpy(mutes, d.mutes, sizeof(mutes));  // (lot2012 rack) SCENE MUTES
		std::memcpy(solos, d.solos, sizeof(solos));
		std::memcpy(cuts, d.cuts, sizeof(cuts));
		mutesHas = d.mutesHas;
	}

	/// One instrument as the patch holds it (Push Core writes them in JSON).
	struct Entry {
		int64_t id = -1;     // the Rack module id
		bool loops = false;  // its note loops, not its patterns
		int8_t scenes[kScenes];  // (2026-11-05) wave 4: the 32 scenes
		Entry() {
			for (auto& v : scenes)
				v = static_cast<int8_t>(kSameRow);
		}
	};
	/// The instruments that say something: up to `max` in `out`, how many.
	int entries(Entry* out, int max) const {
		int n = 0;
		for (int s = 0; s < kSlots && n < max; s++) {
			int64_t k = keys[s].load(std::memory_order_relaxed);
			if (k == kNoKey)
				continue;
			Entry& e = out[n++];
			e.id = k / 2;
			e.loops = (k & 1) != 0;
			for (int r = 0; r < kScenes; r++)
				e.scenes[r] = cells[s][r].load(std::memory_order_relaxed);
		}
		return n;
	}
	/// The map of a patch: what it holds, nothing else (a value it cannot
	/// mean is the default).
	void fromEntries(const Entry* in, int n) {
		clear();
		for (int i = 0; i < n; i++)
			for (int r = 0; r < kScenes; r++)
				set(keyOf(in[i].id, in[i].loops), r, in[i].scenes[r]);
	}

private:
	void freeIfDefault(int s) {
		for (const auto& c : cells[s])
			if (c.load(std::memory_order_relaxed) != kSameRow)
				return;
		keys[s].store(kNoKey, std::memory_order_relaxed);
	}
};
static_assert(kScenes == 32, "SceneMap::Entry lists the 32 scenes (wave 4)");

/// The one the plugin uses (Push Core edits and saves it, every view reads it).
inline SceneMap& sharedMap() {
	static SceneMap m;
	return m;
}

/// The bars of the rack's scene that plays, for its chain (2026-11-04). Push
/// Core tells it every scene launched (launched(): a scene button, the wall,
/// a transition's landing) and calls onTick() at every tick; it answers with
/// the scene to ask now, on the bar line: one bar before the end of the last
/// pass, so that the next scene lands on the bar that ends it. Nothing
/// allocated; the table is read from the map at each bar.
struct ChainRunner {
	// (lot2012 mesure) the bars are the rack's meter's (core::meter)
	RackChain count;          // the counter (its table: the map's, at each bar)
	int64_t origin = -1;      // the bar the scene that plays counts from (-1: the next bar seen)
	int pending = -1;         // a scene asked, landing on pendingBar
	int64_t pendingBar = -1;
	/// (2026-11-05) wave 3: one more each time a scene lands (the clock
	/// stopped: at once; else on its bar). Push Core reads it for the scene's
	/// key & tempo (core/SceneMood.hpp); a press taken back restores it.
	uint32_t landings = 0;

	int playing() const { return count.playing; }
	/// Scene `n` was launched at `tick`: it counts from the next bar line (it
	/// lands there with EVERYBODY ON THE BAR; else about then). Clock stopped:
	/// from the first bar the clock plays.
	void launched(int n, int64_t tick, bool running) {
		if (n < 0 || n >= kScenes)
			return;
		if (!running || tick < 0) {
			count.start(n);
			origin = -1;
			pending = -1;
			landings++;  // (2026-11-05) wave 3
			return;
		}
		pending = n;
		pendingBar = core::meter::barIndex(tick) + 1;
	}
	/// (2026-11-05, live) Where the scene that plays is: `bar` (1-based) of
	/// `total` bars, its whole chain (Times x the bars of a pass) when it
	/// chains, else one pass. False: nothing counted yet (no scene, or the
	/// first bar not reached).
	bool position(int64_t tick, const SceneMap& m, int& bar, int& total) const {
		if (count.playing < 0 || origin < 0 || tick < 0)
			return false;
		int64_t b = core::meter::barIndex(tick) - origin;
		if (b < 0)
			return false;
		int pass = m.barsPerPass();
		RackChain t;
		m.chainTable(t);
		total = t.chained(count.playing) ? pass * t.times(count.playing) : pass;
		bar = static_cast<int>(b % total) + 1;
		return true;
	}
	/// (corr 2212) The clock was put elsewhere while it runs (a MIDI Start, the external
	/// clock back): the bars asked are of the count of before; from `tick` on, again.
	void clockMoved(int64_t tick) {
		origin = -1;
		if (pending >= 0)
			pendingBar = core::meter::barIndex(tick) + (core::meter::isBarLine(tick) ? 0 : 1);
	}
	/// The scene asked and not landed yet (-1 none).
	int waiting() const { return pending; }
	/// The scene that plays chains to (for the LED of the next one), -1 none.
	int nextOf(const SceneMap& m) const {
		int p = pending >= 0 ? pending : count.playing;
		if (pending < 0 && count.drawn >= 0)
			return count.drawn;  // (lot2012 core2) "?" or A / B drawn: the scene that will come
		return m.next(p);
	}
	/// At every tick. Returns the scene to launch now on the bar (-1 none).
	int onTick(int64_t tick, bool running, const SceneMap& m) {
		if (!running) {
			origin = -1;  // counted again from the first bar of the next run
			// (2026-11-04) its passes too: a stop in the middle of Times = 3
			// played one pass less after Play.
			if (pending >= 0)
				landings++;  // (2026-11-05) wave 3: the clock stopped, what waited lands
			count.start(pending >= 0 ? pending : count.playing);
			pending = -1;
			return -1;
		}
		if (tick < 0 || !core::meter::isBarLine(tick))
			return -1;
		int64_t bar = core::meter::barIndex(tick);
		RackChain table;
		m.chainTable(table);
		count.copyFrom(table);
		int bars = m.barsPerPass();
		if (pending >= 0 && bar >= pendingBar) {
			count.start(pending);  // the scene asked has landed: its first pass
			origin = bar;
			pending = -1;
			landings++;  // (2026-11-05) wave 3
		}
		else if (count.playing >= 0 && origin < 0)
			origin = bar;
		else if (pending < 0 && count.playing >= 0 && bar > origin && (bar - origin) % bars == 0) {
			// The end of a pass; a chain not asked ahead (Times changed in the
			// last bar) is asked now and lands on the next bar.
			int n = count.passEnded();
			if (n >= 0) {
				pending = n;
				pendingBar = bar + 1;
				return n;
			}
		}
		// The last bar of a pass starts: the scene it chains to is asked now.
		if (pending < 0 && count.playing >= 0 && origin >= 0 && bar >= origin && (bar - origin) % bars == bars - 1) {
			int n = count.dueNext();
			if (n >= 0) {
				pending = n;
				pendingBar = bar + 1;
				return n;
			}
		}
		return -1;
	}
};

struct Column {
	core::PatternLink* link = nullptr;  // nullptr: the instrument has no patterns
	int64_t key = kNoKey;  // its name in the SceneMap (SceneMap::keyOf)
	const char* name = "";
	const char* kind = "";  // (corrjeu) Instrument::rackKind(), for the roles of the scenes
	push::PushColor color = push::PushColor::Grey;
	bool loops = false;    // the rows are the note loops (a scene skips an empty one)
	bool canMute = false;  // a mixer channel carries it
	bool muted = false;
	bool sounds = false;   // its channel carries a signal right now
	bool lanes = false;    // it has automation lanes

	int patterns() const { return link ? link->count.load(std::memory_order_relaxed) : 0; }
	/// (patterns32) A machine of 32 patterns, one per rack scene: its rows on
	/// the pads are the page of scenes shown, the same row of scene B3 is its
	/// pattern B3. The others keep their eight (B3 asks their pattern 3).
	bool paged() const { return patterns() > kRows; }
};

/// What a scene button shows: the whole rack is on that row, a column waits
/// for it, something is stored there, nothing.
enum class SceneState : uint8_t { Empty, Used, Queued, Playing };

struct View {
	Column columns[kMaxColumns];
	char nameBuf[kMaxColumns][push::kDisplayColumnWidth + 1] = {};  // for a caller that composes names
	int count = 0;
	int first = 0;     // the column on the first pad column (Left / Right: eight at a time)
	int touched = -1;  // the column of the last pad or lower button pressed
	/// What each scene asks of each column; nullptr = the same row for
	/// everybody (Push Core and Push Session point it at sharedMap()).
	SceneMap* map = nullptr;
	/// (2026-11-05) wave 4: the page of scenes shown (0 = A): scene button b
	/// is scene scenePage * 8 + b.
	int scenePage = 0;
	int sceneOf(int button) const { return clampScenePage(scenePage) * kScenesPerPage + ((button % kScenesPerPage) + kScenesPerPage) % kScenesPerPage; }
	/// The button of scene `n` on the page shown, -1 = on another page.
	int buttonOf(int n) const { return validScene(n) && pageOfScene(n) == clampScenePage(scenePage) ? rowOfScene(n) : -1; }
	/// (patterns32) The pattern on the bottom-up row 0 of column `i`'s pads:
	/// the first of the page shown for a machine of 32, else 0.
	int rowBase(int i) const { return i >= 0 && i < count && columns[i].paged() ? clampScenePage(scenePage) * kRows : 0; }
	/// (patterns32) What "the same row" of scene `n` is for column `i`: its
	/// pattern n (B3) for a machine of 32, else the row of the button (3).
	int samePattern(int i, int n) const { return i >= 0 && i < count && columns[i].paged() ? n : rowOfScene(n); }
	/// (patterns32) "3" for a machine of eight, "B3" for one of 32.
	void patternName(int i, int p, char* out, size_t size) const {
		if (i >= 0 && i < count && columns[i].paged())
			std::snprintf(out, size, "%s", sceneTag(p));
		else
			std::snprintf(out, size, "%d", p + 1);
	}

	/// What an event asks of the caller.
	struct Result {
		int mute = -1;  // the column whose machine is to be muted or unmuted
	};

	static int patternAt(int row) { return kRows - 1 - row; }
	int pages() const { return count <= kColumns ? 1 : (count + kColumns - 1) / kColumns; }
	int page() const { return first / kColumns; }
	/// Left (-1) and Right (+1): the pages do not wrap.
	void step(int direction) {
		int p = page() + direction;
		p = p < 0 ? 0 : (p >= pages() ? pages() - 1 : p);
		first = p * kColumns;
	}
	/// After the columns were filled: the page shown still exists.
	void clampPage() {
		if (first >= count)
			first = count > 0 ? ((count - 1) / kColumns) * kColumns : 0;
		if (touched >= count)
			touched = -1;
	}
	/// The column on pad column `col`, -1 = none.
	int at(int col) const {
		int i = first + col;
		return col >= 0 && col < kColumns && i < count ? i : -1;
	}

	/// `onBar`: a scene lands on the next bar line for everybody.
	Result onEvent(const push::PushEvent& e, bool onBar = false) {
		using T = push::PushEvent::Type;
		Result r;
		if (e.type == T::PadDown) {
			int i = at(e.col);
			if (i < 0)
				return r;
			touched = i;
			core::PatternLink* l = columns[i].link;
			int p = rowBase(i) + patternAt(e.row);  // (patterns32) the page shown
			if (!l || p >= l->count.load(std::memory_order_relaxed))
				return r;
			// The pattern that plays, pressed again: silence, where there is one.
			if (l->stoppable.load(std::memory_order_relaxed) && p == l->current.load(std::memory_order_relaxed)
			    && l->queued.load(std::memory_order_relaxed) < 0)
				l->askStop();
			else
				l->ask(p);
		}
		else if (e.type == T::SceneButton && e.down)
			launch(sceneOf(e.index), onBar);  // (2026-11-05) wave 4: the scene of the page shown
		else if (e.type == T::LowerButton && e.down) {
			int i = at(e.index);
			if (i >= 0) {
				touched = i;
				r.mute = i;
			}
		}
		return r;
	}

	// --- what a scene asks of a column ---------------------------------------------
	/// The choice of scene `n` for column `i`: kSameRow, kNothing or a pattern.
	int cell(int i, int n) const {
		if (!map || i < 0 || i >= count || columns[i].key < 0)
			return kSameRow;
		return map->get(columns[i].key, n);
	}
	/// What scene `n` does to column `i` when it is launched.
	struct Target {
		enum Kind : uint8_t { Leave, Play, Stop };
		Kind kind = Leave;
		int pattern = -1;
	};
	/// Leave: a pattern the column does not have, a note loop that holds
	/// nothing (the loop that plays goes on), or "nothing" asked of a machine
	/// that cannot be silent (it is left as it plays: muting it is the row above
	/// the pads, not a scene).
	Target target(int i, int n) const {
		Target t;
		const core::PatternLink* l = columns[i].link;
		if (!l)
			return t;
		int c = cell(i, n);
		if (c == kNothing) {
			if (l->stoppable.load(std::memory_order_relaxed))
				t.kind = Target::Stop;
			return t;
		}
		int p = c == kSameRow ? samePattern(i, n) : c;  // (patterns32) B3 = pattern B3 of a machine of 32, else row 3
		if (p < 0 || p >= l->count.load(std::memory_order_relaxed))
			return t;
		if (columns[i].loops && !((l->used.load(std::memory_order_relaxed) >> p) & 1u))
			return t;
		t.kind = Target::Play;
		t.pattern = p;
		return t;
	}

	/// (2026-11-13, ultime) The columns whose machine scene `n` plays (a
	/// pattern column, not a column of note loops): the rack's GEN / MUTATE /
	/// ANCHOR go to their machines. `out` holds kMaxColumns; the count.
	int playersOf(int n, int* out) const {
		int k = 0;
		for (int i = 0; i < count && i < kMaxColumns; i++)
			if (!columns[i].loops && target(i, n).kind == Target::Play)
				out[k++] = i;
		return k;
	}

	/// (2026-11-12, final) The contract of Session with a silent machine: a
	/// scene does not wake it up for a pattern that holds nothing (it would
	/// start, and play nothing, or its sound with no steps). Only when the
	/// machine says which patterns hold something (used != 0); one that says
	/// nothing, or has something waiting, is asked as before.
	static bool wakesForNothing(const core::PatternLink& l, int pattern) {
		uint32_t used = l.used.load(std::memory_order_relaxed);
		return used != 0 && pattern >= 0 && pattern < core::PatternLink::kMax && !((used >> pattern) & 1u)
		    && l.silent.load(std::memory_order_relaxed) && l.queued.load(std::memory_order_relaxed) < 0;
	}
	/// A scene: every instrument goes to its pattern of scene `n` (every
	/// column, not only the eight on the pads), or stops when the scene says
	/// nothing for it. By default that is pattern `n` for everybody, and an
	/// instrument without it stays as it is. A stop lands at once, or on the
	/// bar line with EVERYBODY ON THE BAR (2026-11-02), like the patterns.
	void launch(int n, bool onBar = false) {
		for (int i = 0; i < count; i++) {
			core::PatternLink* l = columns[i].link;
			Target t = target(i, n);
			if (t.kind == Target::Play && wakesForNothing(*l, t.pattern))
				continue;  // (2026-11-12, final) silent, and that pattern holds nothing: it stays silent
			if (t.kind == Target::Play)
				l->ask(t.pattern, onBar);
			else if (t.kind == Target::Stop && (!l->silent.load(std::memory_order_relaxed)
			                                    || l->queued.load(std::memory_order_relaxed) >= 0))
				l->askStop(onBar);
		}
	}
	/// Takes back scene `n` asked on the bar and not landed yet (a rack
	/// transition chosen while its scene button is held, core/Transition.hpp, or
	/// the first edit of the scene held): every column the scene asked is asked
	/// again, on the bar, for what it plays (a scene that plays already is not
	/// restarted), or to stay silent.
	void withdraw(int n) {
		for (int i = 0; i < count; i++) {
			core::PatternLink* l = columns[i].link;
			Target t = target(i, n);
			if (t.kind == Target::Leave)
				continue;
			bool silent = l->silent.load(std::memory_order_relaxed);
			int current = l->current.load(std::memory_order_relaxed);
			if (t.kind == Target::Stop && !silent)
				l->askCancel();  // its stop waits for the bar (2026-11-02): it is not to land
			else if (current >= 0)
				l->ask(current, true);
			else if (silent)
				l->askStop();
			else
				l->askCancel();  // it plays with no pattern (BRUME from Browse): it goes on
		}
	}

	/// (2026-11-05, live) Select + scene: every column scene `n` plays (its
	/// patterns, not its note loops) is asked for that pattern as stored by
	/// hand (core::PatternLink::askReload); the caller then launches the scene.
	/// How many were asked.
	int reload(int n) {
		int asked = 0;
		for (int i = 0; i < count; i++) {
			if (columns[i].loops)
				continue;
			Target t = target(i, n);
			if (t.kind != Target::Play)
				continue;
			columns[i].link->askReload(t.pattern);
			asked++;
		}
		return asked;
	}
	/// (2026-11-05, live) Duplicate + one scene: scene `n` asks each column
	/// what it plays now (its pattern; nothing when it is silent and can
	/// stop). False: a column could not be written (the table is full).
	bool snapshot(int n) {
		if (!map || n < 0 || n >= kScenes)
			return false;
		bool ok = true;
		for (int i = 0; i < count; i++) {
			const core::PatternLink* l = columns[i].link;
			if (!l || columns[i].key < 0 || l->count.load(std::memory_order_relaxed) <= 0)
				continue;
			int current = l->current.load(std::memory_order_relaxed);
			bool silent = l->silent.load(std::memory_order_relaxed);
			int v;
			if (silent && l->stoppable.load(std::memory_order_relaxed))
				v = kNothing;
			else if (current >= 0)
				v = current == samePattern(i, n) ? kSameRow : current;  // (patterns32) its pattern of the same scene
			else
				continue;
			ok = setCell(i, n, v) && ok;
		}
		return ok;
	}
	/// (lot 0812) Duplicate + one scene, the real copy (ANALYSE_0712 A4: the
	/// links of snapshot() made an edit of the copy an edit of what plays).
	/// A machine of 32 patterns that can copy (PatternLink::copies) copies
	/// what it plays into its pattern `n`, as its own Duplicate + scene
	/// button does, and scene `n` asks it its own row. A silent one that can
	/// stop = nothing; the others (eight patterns: their row is shared by four
	/// scenes) keep the link of snapshot(). `copied`: the machines asked.
	bool copyPlaying(int n, int* copied = nullptr) {
		if (copied)
			*copied = 0;
		refused = 0;
		if (!map || n < 0 || n >= kScenes)
			return false;
		bool ok = true;
		for (int i = 0; i < count; i++) {
			core::PatternLink* l = columns[i].link;
			if (!l || columns[i].key < 0 || l->count.load(std::memory_order_relaxed) <= 0)
				continue;
			int current = l->current.load(std::memory_order_relaxed);
			bool silent = l->silent.load(std::memory_order_relaxed);
			int v;
			if (silent && l->stoppable.load(std::memory_order_relaxed))
				v = kNothing;
			else if (current >= 0 && columns[i].paged() && l->copies.load(std::memory_order_relaxed)) {
				v = kSameRow;
				if (current != n) {
					if (l->askCopy(n)) {
						if (copied)
							(*copied)++;
					}
					else {  // (corrjeu) its copies are full: a link
						refused++;
						v = current;
					}
				}
			}
			else if (current >= 0)
				v = current == samePattern(i, n) ? kSameRow : current;
			else
				continue;
			ok = setCell(i, n, v) && ok;
		}
		return ok;
	}

	SceneState sceneState(int n) const {
		if (!validScene(n))  // (2026-11-05) wave 4: n is a scene 0..31, its row below
			return SceneState::Empty;
		const int row = rowOfScene(n);
		bool all = false, any = false, queued = false, none = true;
		for (int i = 0; i < count; i++) {
			const core::PatternLink* l = columns[i].link;
			int patterns = l ? l->count.load(std::memory_order_relaxed) : 0;
			if (patterns <= 0)
				continue;
			if (none) {
				none = false;
				all = true;
			}
			int current = l->current.load(std::memory_order_relaxed);
			int waiting = l->queued.load(std::memory_order_relaxed);
			if (cell(i, n) == kSameRow) {
				const int same = columns[i].paged() ? n : row;  // (patterns32) B3 of a machine of 32
				all = all && (same >= patterns || same == current);
				any = any || (same < patterns && ((l->used.load(std::memory_order_relaxed) >> same) & 1u));
				queued = queued || same == waiting;
				continue;
			}
			// A choice of its own: on it (or silent, for nothing), waiting for it.
			any = true;
			Target t = target(i, n);
			if (t.kind == Target::Play) {
				all = all && current == t.pattern;
				queued = queued || waiting == t.pattern;
			}
			else if (t.kind == Target::Stop)
				all = all && l->silent.load(std::memory_order_relaxed);
		}
		return all ? SceneState::Playing : queued ? SceneState::Queued : any ? SceneState::Used : SceneState::Empty;
	}

	// --- editing a scene (Push Core, a scene button held) --------------------------
	enum class Edit : uint8_t { None, NoPatterns, Fixed, Full, Pattern, Nothing };
	/// The column on pad column `col` can take a choice for the pad of `row`.
	bool editable(int col, int row) const {
		int i = at(col);
		if (i < 0 || !map || columns[i].key < 0 || !columns[i].link)
			return false;
		int p = rowBase(i) + patternAt(row);  // (patterns32)
		return p >= 0 && p < columns[i].patterns();
	}
	/// Scene `n` held, the pad (`col`, `row`) pressed: that column plays that
	/// pattern in this scene; the pattern it already plays there: nothing.
	Edit editScene(int n, int col, int row) {
		int i = at(col);
		if (i < 0)
			return Edit::None;
		touched = i;
		if (columns[i].patterns() <= 0)
			return Edit::NoPatterns;
		if (!map || columns[i].key < 0)
			return Edit::Fixed;
		int p = rowBase(i) + patternAt(row);  // (patterns32) the rows of the page shown
		if (p >= columns[i].patterns())
			return Edit::None;
		int c = cell(i, n);
		int mapped = c == kSameRow ? samePattern(i, n) : c;  // (patterns32) B3 = its pattern B3 / row 3
		int v = c != kNothing && mapped == p ? kNothing : (p == samePattern(i, n) ? kSameRow : p);
		if (!setCell(i, n, v))
			return Edit::Full;
		return v == kNothing ? Edit::Nothing : Edit::Pattern;
	}
	/// "SCENE 3: FORET pattern 2", for the message after an edit.
	void editText(Edit what, int n, char* out, size_t size) const {
		const char* name = touched >= 0 && touched < count ? columns[touched].name : "";
		switch (what) {
			case Edit::NoPatterns:
				std::snprintf(out, size, "%s: no patterns, a scene leaves it", name);
				break;
			case Edit::Fixed:
				std::snprintf(out, size, "%s: not in the rack yet", name);
				break;
			case Edit::Full:
				std::snprintf(out, size, "SCENES: no room left for another machine");
				break;
			case Edit::Pattern: {
				int c = cell(touched, n);
				int p = c == kSameRow ? samePattern(touched, n) : c;
				char pn[8];
				patternName(touched, p, pn, sizeof(pn));
				std::snprintf(out, size, "SCENE %s: %s %s %s%s", sceneTag(n), name, columns[touched].loops ? "loop" : "pattern", pn,
				              target(touched, n).kind == Target::Play ? "" : " (empty)");
				break;
			}
			case Edit::Nothing:
				std::snprintf(out, size, "SCENE %s: %s %s", sceneTag(n), name,
				              target(touched, n).kind == Target::Stop ? "nothing (stops)" : "nothing (cannot stop)");
				break;
			default:
				out[0] = 0;
				break;
		}
	}
	void resetScene(int n) {
		if (map)
			map->resetScene(n);
	}
	/// (lot 0812I session2) `links` (Shift + Duplicate + a scene + another):
	/// the map only, as before lot 0812F, and `to` asks each machine the very
	/// pattern `from` asks (an edit of one is heard in both); no content copied.
	/// (lot 1212 jointures) `out` (one per column, may be null): those columns
	/// say "nothing" in `to` (their pattern `to` is left as it is).
	/// (corrjeu) A machine whose copies are full keeps a link to the pattern of `from`;
	/// `refused` counts them.
	int refused = 0;
	void copyScene(int from, int to, bool links = false, const bool* out = nullptr) {
		refused = 0;
		if (!map)
			return;
		map->copyScene(from, to);
		// (patterns32) The map turns a pattern equal to the row of `to` into
		// "the same row"; for a machine of 32 the same row of `to` is its
		// pattern `to`: its choices are written again from `from`.
		if (!validScene(from) || !validScene(to) || from == to)
			return;
		for (int i = 0; i < count; i++) {
			if (out && out[i] && columns[i].key >= 0) {  // (lot 1212 jointures)
				setCell(i, to, kNothing);
				continue;
			}
			if (links && columns[i].key >= 0) {
				int v = map->get(columns[i].key, from);
				if (v == kSameRow)
					v = samePattern(i, from);
				setCell(i, to, v >= 0 && v == samePattern(i, to) ? kSameRow : v);
				continue;
			}
			if (!columns[i].paged() || columns[i].key < 0)
				continue;
			int v = map->get(columns[i].key, from);
			// (lot 0812F finitions) A machine that can copies the pattern scene
			// `from` asks of it into its pattern `to` (the content: an edit of
			// one no longer edits the other); `to` then asks its own row.
			core::PatternLink* l = columns[i].link;
			const int src = v == kSameRow ? from : v;
			// An empty source pattern: the choice as before (nothing of `to` erased).
			if (l && src >= 0 && src < 32 && src != to && l->copiesFrom.load(std::memory_order_relaxed)
			    && l->holds(src)) {
				const bool asked = l->askCopyFrom(src, to);
				refused += asked ? 0 : 1;
				setCell(i, to, asked ? static_cast<int>(kSameRow) : src);
				continue;
			}
			setCell(i, to, v == to ? kSameRow : v);
		}
	}
	/// (lot 1212 jointures, ANALYSE_1212 genres manque 1) Scene `to` = scene
	/// `from` as role `role` (core/SceneRoles.hpp): a real copy, the machines
	/// the role leaves out say "nothing" there. Returns how many were left out.
	int derivedLeft = 0;  // (corrjeu) the machines that still sound in the scene derived last
	int derive(int from, int to, int role) {
		bool out[kMaxColumns] = {};
		int n = 0;
		derivedLeft = 0;
		for (int i = 0; i < count && i < kMaxColumns; i++) {
			const char* kind = columns[i].kind[0] ? columns[i].kind : columns[i].name;
			if (columns[i].patterns() > 0 && sceneroles::leavesOut(role, sceneroles::classOf(kind))) {
				out[i] = true;
				n++;
			}
			else if (columns[i].patterns() > 0 && !sceneroles::soundless(kind)) {
				const Target t = target(i, from);
				derivedLeft += t.kind == Target::Play && (!columns[i].link || columns[i].link->holds(t.pattern)) ? 1 : 0;
			}
		}
		copyScene(from, to, false, out);
		return n;
	}
	bool sceneIsDefault(int n) const { return !map || map->sceneIsDefault(n); }
	/// The choice written; with the table full, the machines no longer in
	/// the rack make room first.
	bool setCell(int i, int n, int v) {
		if (!map)
			return false;
		if (map->set(columns[i].key, n, v))
			return true;
		int64_t live[kMaxColumns];
		for (int k = 0; k < count; k++)
			live[k] = columns[k].key;
		map->prune(live, count);
		return map->set(columns[i].key, n, v);
	}
	/// What scene `n` asks of column `i`, in the eight characters under its
	/// name: "> 3" (its own choice "> 3*"), "> STOP", "-" (left as it is).
	void sceneText(int i, int n, char* out, size_t size) const {
		int c = cell(i, n);
		Target t = target(i, n);
		if (columns[i].patterns() <= 0)
			std::snprintf(out, size, "-");
		else if (c == kNothing)
			std::snprintf(out, size, "%s", t.kind == Target::Stop ? "> STOP" : "no stop");
		else if (t.kind == Target::Play) {
			char pn[8];
			patternName(i, t.pattern, pn, sizeof(pn));  // (patterns32) "> B3"
			std::snprintf(out, size, "> %s%s", pn, c == kSameRow ? "" : "*");
		}
		else
			std::snprintf(out, size, "-");
	}
	/// Over what render() drew, while scene button `n` is held: the choice of
	/// each column (its pad lit in its colour, nothing = the column in dark
	/// red), what the gestures do, and that scene button lit.
	void renderScene(core::Canvas& cv, int n) const {
		using push::PushColor;
		if (n < 0 || n >= kScenes)
			return;
		for (int col = 0; col < kColumns; col++) {
			int i = at(col);
			if (i < 0)
				continue;
			const Column& c = columns[i];
			int patterns = c.patterns();
			if (patterns <= 0 || !c.link)  // (2026-11-05) wave 4: (no link = no patterns, said for the compiler)
				continue;  // its one pad still says whether it sounds
			int choice = cell(i, n);
			Target t = target(i, n);
			uint32_t used = c.link->used.load(std::memory_order_relaxed);
			const int base = rowBase(i);  // (patterns32) the page shown
			for (int r = 0; r < kRows; r++) {
				const int p = base + r;
				bool has = p < patterns && ((used >> p) & 1);
				PushColor pc = p >= patterns ? PushColor::Off
				             : choice == kNothing ? push::dark(PushColor::Red)
				             : t.kind == Target::Play && p == t.pattern ? c.color
				             : has ? push::dark(c.color) : PushColor::DarkGrey;
				cv.setPad(kRows - 1 - r, col, pc);
			}
			char buf[16];
			sceneText(i, n, buf, sizeof(buf));
			cv.setColumn(2, col, buf);
		}
		char buf[40];
		std::snprintf(buf, sizeof(buf), "SCENE %s%s", sceneTag(n), sceneIsDefault(n) ? ": same row" : ": its own");
		push::writeField(cv.lines[0], buf, 2 * push::kDisplayBlockWidth);
		push::writeField(cv.lines[0] + 2 * push::kDisplayBlockWidth, "pad = its pattern, again = none", 2 * push::kDisplayBlockWidth);
		if (buttonOf(n) >= 0)  // (2026-11-05) wave 4: lit when it is on the page shown
			cv.setScene(buttonOf(n), push::ButtonColor::Green, push::Led::Full);
	}
	/// The LED of scene button `n`: lit when the whole rack is on that row.
	push::TriState sceneLed(int n) const {
		push::TriState t;
		switch (sceneState(n)) {
			case SceneState::Playing:
				t.color = push::ButtonColor::Green;
				t.led = push::Led::Full;
				break;
			case SceneState::Queued:
				t.color = push::ButtonColor::Green;
				t.led = push::Led::Blink;
				break;
			case SceneState::Used:
				t.color = push::ButtonColor::Amber;
				t.led = push::Led::Dim;
				break;
			default:
				break;
		}
		return t;
	}

	/// What column `i` plays, in the eight characters under its name.
	void stateText(int i, char* out, size_t size) const {
		const Column& c = columns[i];
		const char* m = c.muted ? "M " : "";
		if (c.patterns() <= 0) {
			std::snprintf(out, size, "%s", c.muted ? "MUTED" : c.sounds ? "plays" : "-");
			return;
		}
		int current = c.link->current.load(std::memory_order_relaxed);
		int queued = c.link->queued.load(std::memory_order_relaxed);
		char a[8], b[8];  // (patterns32) "B3" for a machine of 32
		patternName(i, current, a, sizeof(a));
		patternName(i, queued, b, sizeof(b));
		if (queued >= 0 && current >= 0)
			std::snprintf(out, size, "%s%s > %s", m, a, b);
		else if (queued >= 0)
			std::snprintf(out, size, "%s- > %s", m, b);
		else if (current >= 0)
			std::snprintf(out, size, "%s%s", m, a);
		else
			std::snprintf(out, size, "%s-", m);
	}
	/// The same in words, for the column under the last pad touched.
	void describe(int i, char* out, size_t size) const {
		const Column& c = columns[i];
		const char* what = c.loops ? "loop" : "pattern";
		char play[24];
		if (c.patterns() <= 0)
			std::snprintf(play, sizeof(play), "%s", c.sounds ? "plays" : "silent");
		else {
			int current = c.link->current.load(std::memory_order_relaxed);
			int queued = c.link->queued.load(std::memory_order_relaxed);
			char a[8], b[8];  // (patterns32) "B3" for a machine of 32
			patternName(i, current, a, sizeof(a));
			patternName(i, queued, b, sizeof(b));
			if (queued >= 0 && current >= 0)
				std::snprintf(play, sizeof(play), "%s %s, next %s", what, a, b);
			else if (queued >= 0)
				std::snprintf(play, sizeof(play), "next %s %s", what, b);
			else if (current >= 0)
				std::snprintf(play, sizeof(play), "%s %s", what, a);
			else
				std::snprintf(play, sizeof(play), "no %s", what);
		}
		std::snprintf(out, size, "%s: %s%s%s", c.name, play, c.muted ? ", MUTED" : "", c.lanes ? ", autom" : "");
	}

	void render(core::Canvas& cv, int64_t tick, bool onBar = false) const {
		using push::ButtonColor;
		using push::Led;
		using push::PushColor;
		bool blinkOn = (tick / kBlinkTicks) % 2 == 0;
		for (int col = 0; col < kColumns; col++) {
			int i = at(col);
			if (i < 0)
				continue;
			const Column& c = columns[i];
			int n = c.patterns();
			PushColor hue = c.color;
			if (n <= 0) {
				// No pattern: one pad says whether it sounds, the rest stays dark.
				cv.setPad(kRows - 1, col, c.muted ? PushColor::Red : c.sounds ? hue : PushColor::Grey);
			}
			else {
				int current = c.link->current.load(std::memory_order_relaxed);
				int queued = c.link->queued.load(std::memory_order_relaxed);
				uint32_t used = c.link->used.load(std::memory_order_relaxed);
				const int base = rowBase(i);  // (patterns32) a machine of 32: the page shown
				for (int r = 0; r < kRows; r++) {
					const int p = base + r;
					bool has = p < n && ((used >> p) & 1);
					// Playing: the instrument's colour (red when it is muted).
					// Waiting: blinking white. Holding something: dim. Empty but
					// there: a faint pad.
					PushColor pc = p >= n ? PushColor::Off
					             : p == queued ? (blinkOn ? PushColor::White : PushColor::Off)
					             : p == current ? (c.muted ? PushColor::Red : hue)
					             : has ? push::dark(hue) : PushColor::DarkGrey;
					cv.setPad(kRows - 1 - r, col, pc);
				}
			}
			if (c.muted)
				cv.setLower(col, ButtonColor::Red, Led::Full);
			else if (c.lanes)
				cv.setLower(col, ButtonColor::Green, Led::Dim);
			else if (c.canMute)
				cv.setLower(col, ButtonColor::Amber, Led::Dim);
			char buf[16];
			std::snprintf(buf, sizeof(buf), "%s", c.name);
			cv.setColumn(1, col, buf);
			if (c.lanes)  // the mark of an automated encoder, here for the whole instrument
				cv.lines[1][push::displayColumnOffset(col) + push::kDisplayColumnWidth - 1] = '*';
			stateText(i, buf, sizeof(buf));
			cv.setColumn(2, col, buf);
		}
		for (int b = 0; b < kRows; b++) {  // (2026-11-05) wave 4: the scenes of the page shown
			push::TriState t = sceneLed(sceneOf(b));
			if (t.led != Led::Off)
				cv.setScene(b, t.color, t.led);
		}
		char buf[40];
		// (2026-11-05) wave 4: the page of scenes first ("PAGE B").
		pageTitle(scenePage, first, first + kColumns < count ? first + kColumns : count, count, pages() > 1, buf, sizeof(buf));
		cv.setBlock(0, 0, buf);
		cv.setBlock(0, 1, count <= 0 ? "no instrument" : onBar ? "ON THE BAR: on" : "ON THE BAR: off");
		if (touched >= 0 && touched < count) {
			describe(touched, buf, sizeof(buf));
			push::writeField(cv.lines[0] + 2 * push::kDisplayBlockWidth, buf, 2 * push::kDisplayBlockWidth);
		}
		else if (count > 0) {
			cv.setBlock(0, 2, "pad = one pattern");
			cv.setBlock(0, 3, "scene = whole row");
		}
	}

	/// The names of the buttons (Select or Shift held: core/Guide.hpp): the scene
	/// buttons are the scenes of the rack, the row above the pads mutes.
	void legend(core::Legend& l, bool shiftLayer, bool onBar = false) const {
		if (shiftLayer) {
			l.setHint("SHIFT + Session = EVERYBODY ON THE BAR (now %s)", onBar ? "ON" : "off");
			// (2026-11-05) wave 4: Shift + Up / Down = the page of scenes.
			l.setHint2(onBar ? "a scene lands on the next bar for every machine   Up/Down = PAGE %c"
			                : "a scene: each machine on its own boundary   Up/Down = PAGE %c",
			           pageLetter(scenePage));
			return;
		}
		char name[9];
		for (int b = 0; b < kRows; b++) {
			int n = sceneOf(b);  // (2026-11-05) wave 4: the scenes of the page shown, "SCENE B3"
			std::snprintf(name, sizeof(name), "SCENE %s", sceneTag(n));
			if (map && map->name(n)[0])  // (2026-11-05) its name
				std::snprintf(name, sizeof(name), "%.8s", map->name(n));
			SceneState s = sceneState(n);
			const char* st = s == SceneState::Playing ? "play" : s == SceneState::Queued ? "next" : s == SceneState::Used ? "used" : "empty";
			// (2026-11-04) a scene that chains: where it goes ("play>A2").
			if (map && map->next(n) >= 0)
				l.setSceneF(b, name, "%s>%s", st, sceneTag(map->next(n)));
			else
				l.setScene(b, name, st);
		}
		for (int col = 0; col < kColumns; col++) {
			int i = at(col);
			if (i >= 0)
				l.setLower(col, "MUTE", !columns[i].canMute ? "-" : columns[i].muted ? "ON" : "off");
		}
		l.setHint("pad = that instrument (column) goes to that pattern (row 1 = top)");
		if (map)  // the gestures of Push Core, which edits the scenes
			l.setHint2("scene held + pad = its pattern; + scene = chain; Delete/Dup + scene");
	}
};

}  // namespace session
