#pragma once
// Scene chaining (2026-11-04): RACINE's gesture for every machine.
// Pure C++17, no Rack dependency, nothing allocated (tests/test_scene_chain.cpp).
//
// The gesture, the same everywhere: hold a scene button + tap another = the
// scene held chains to the one tapped (after its passes, the machine goes
// there by itself, as if its button had been pressed); the same pair again =
// the chain off. Device > PAS > CHAIN: Next (the scene that follows the scene
// edited, "--" = none) and Times (how many passes before it). 1 x3 > 2 and
// 2 x1 > 1 plays 1-1-1-2-1-1-1-2...
//
// What a pass is belongs to each machine: one round of its pattern on the
// sequenced ones (FORET, CANOPEE, CHANT, ROSEE; RACINE keeps its own chain in
// its patterns, Sequencer.hpp), one bar on the machines without a pattern
// (BRUME, ORAGE, RECOLTE, ECORCE: Times = bars), and a number of bars set on
// the Session page for the scenes of the rack (Push Core).
//
// SceneChain holds the table (saved with the patch, kept by the Undo of the
// machine: it is a plain struct) and the pass counter of the scene that plays
// (not saved: it starts again at every recall). The machine calls start() at
// every recall of a scene, passEnded() at the end of each pass, and goes
// itself where passEnded() says, by its own recall (with AUTO STORE on, the
// scene left is stored first, as a normal change).
//
// (reanalyse 4, manques) "?" = a chain AT RANDOM, Ableton's follow action
// "Other": scene held + Shift + another scene (core::Instrument, for every
// machine). After its passes the scene goes to one of the scenes of its POOL,
// drawn each time, never itself: the scene tapped, and every scene that is in
// the table (chained, or chained to). Chain 1 > 2, 2 > 3, 3 ? > 1: after 3,
// 1 or 2 at random. The draw is made when the last pass starts (dueNext()
// shows it: the LED blinks on the scene that will come). In the patch: "1x3?".
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace core {

/// RACINE's limit (racine::kChainTimesMax): sixteen passes of a pattern.
constexpr int kChainPassesMax = 16;
/// The machines whose pass is a bar: up to 64 bars before the next scene.
constexpr int kChainBarsMax = 64;
/// The text of a table in the patch: "2x3,-,1x1,..." (32 x "32x64?,") with room
/// ((patterns32) a machine keeps 32 scenes, one per rack scene).
constexpr int kChainTextMax = 256;
/// (patterns32) The steps of a "Next" control over 32 scenes: none, A1 ... D8.
constexpr const char* kChainNextSteps32 =
    "--|A1|A2|A3|A4|A5|A6|A7|A8|B1|B2|B3|B4|B5|B6|B7|B8|C1|C2|C3|C4|C5|C6|C7|C8|D1|D2|D3|D4|D5|D6|D7|D8";
/// (patterns32) A scene of a machine of 32 by its rack tag: "A1" ... "D8".
inline void chainSceneTag(int s, char* out, size_t size) {
	if (s < 0 || s >= 32)
		std::snprintf(out, size, "-");
	else
		std::snprintf(out, size, "%c%d", 'A' + s / 8, s % 8 + 1);
}

/// What follows one scene: `next` (-1 none) after `times` passes.
struct ChainLink {
	int8_t next = -1;
	uint8_t times = 1;
	bool any = false;  // (reanalyse 4, manques) "?": at random in the pool (next: the scene tapped)
	// (lot2012 core2) Live's follow action with two outcomes: after its passes,
	// `next` (A) at `chance` %, else `alt` (B). -1 / 100 = no B (as before).
	int8_t alt = -1;
	uint8_t chance = 100;
	bool operator==(const ChainLink& o) const {
		return next == o.next && times == o.times && any == o.any && alt == o.alt && chance == o.chance;
	}
	bool operator!=(const ChainLink& o) const { return !(*this == o); }
};

/// The display of a link, the grammar of RACINE: "S1 x3 > S2", "S1: no chain";
/// `bars`: the machines whose pass is a bar ("S1 8 bars > S2").
inline void chainLinkText(int s, const ChainLink& l, bool bars, char* out, size_t size, char letter = 'S') {
	const char* go = l.any ? "?>" : ">";  // (lot 0812C, gestes, E8) "?" seen: "A3 x1 ?> B1", as Session
	if (letter == 0) {  // (patterns32) the scenes by their rack tags: "B3 x2 > C1"
		char a[4], b[4];
		chainSceneTag(s, a, sizeof(a));
		chainSceneTag(l.next, b, sizeof(b));
		if (l.next < 0)
			std::snprintf(out, size, "%s: no chain", a);
		else if (bars)
			std::snprintf(out, size, "%s %d bar%s %s %s", a, l.times, l.times == 1 ? "" : "s", go, b);
		else
			std::snprintf(out, size, "%s x%d %s %s", a, l.times, go, b);
		return;
	}
	if (l.next < 0)
		std::snprintf(out, size, "%c%d: no chain", letter, s + 1);
	else if (bars)
		std::snprintf(out, size, "%c%d %d bar%s %s %c%d", letter, s + 1, l.times, l.times == 1 ? "" : "s", go, letter, l.next + 1);
	else
		std::snprintf(out, size, "%c%d x%d %s %c%d", letter, s + 1, l.times, go, letter, l.next + 1);
}

template <int N>
struct SceneChain {
	static constexpr int kScenes = N;
	ChainLink link[N];
	// The pass counter: the scene it counts (-1 none) and the passes it has
	// played. Not saved, not in the Undo (copyFrom() leaves it).
	int playing = -1;
	int passes = 0;
	int drawn = -1;  // (reanalyse 4) "?": the scene drawn for the coming end
	uint32_t dice = 0x2545F491u;

	static int clampTimes(int t, int max) { return t < 1 ? 1 : (t > max ? max : t); }

	bool valid(int s) const { return s >= 0 && s < N; }
	bool chained(int s) const { return valid(s) && link[s].next >= 0 && link[s].next < N; }
	int next(int s) const { return chained(s) ? link[s].next : -1; }
	int times(int s) const { return valid(s) ? (link[s].times < 1 ? 1 : link[s].times) : 1; }
	bool any() const {
		for (int s = 0; s < N; s++)
			if (chained(s))
				return true;
		return false;
	}
	/// Everything unchained (a new machine, an old patch).
	void clear() {
		for (ChainLink& l : link)
			l = ChainLink();
	}
	/// The table only, from `o` (the Undo, a patch): the counter stays.
	void copyFrom(const SceneChain& o) {
		for (int s = 0; s < N; s++)
			link[s] = o.link[s];
	}
	bool sameTable(const SceneChain& o) const {
		for (int s = 0; s < N; s++)
			if (link[s] != o.link[s])
				return false;
		return true;
	}

	/// The gesture: scene `from` held + scene `to` tapped. `from` chains to
	/// `to`; the same pair again takes the chain off (RACINE). Returns true
	/// when `from` chains now.
	bool toggle(int from, int to) {
		if (!valid(from) || !valid(to))
			return false;
		if (link[from].next == to) {
			link[from].next = -1;
			return false;
		}
		link[from].next = static_cast<int8_t>(to);
		link[from].any = false;
		if (link[from].times < 1)
			link[from].times = 1;
		return true;
	}
	/// (reanalyse 4, manques) Scene held + Shift + scene tapped: `from` chains
	/// AT RANDOM ("?", its pool: `to` and the scenes of the table); the same
	/// again takes the chain off. Returns true when `from` chains now.
	bool toggleAny(int from, int to) {
		if (!valid(from) || !valid(to) || from == to)
			return false;
		if (link[from].next == to && link[from].any) {
			link[from].next = -1;
			link[from].any = false;
			return false;
		}
		link[from].next = static_cast<int8_t>(to);
		link[from].any = true;
		if (link[from].times < 1)
			link[from].times = 1;
		if (playing == from)
			drawn = -1;
		return true;
	}
	bool isAny(int s) const { return chained(s) && link[s].any; }
	/// (lot2012 core2) Two outcomes: A (`next`) at `chance` %, B (`alt`) else.
	bool hasAlt(int s) const {
		return chained(s) && !link[s].any && link[s].alt >= 0 && link[s].alt < N && link[s].chance < 100;
	}
	int alt(int s) const { return chained(s) && link[s].alt >= 0 && link[s].alt < N ? link[s].alt : -1; }
	int chance(int s) const { return valid(s) ? (link[s].chance > 100 ? 100 : link[s].chance) : 100; }
	/// The end of scene `s` is drawn (a "?", or A / B).
	bool drawsAt(int s) const { return isAny(s) || hasAlt(s); }
	/// B of scene `s` (-1 none) and the chance of A (0..100, step any). True = changed.
	bool setAlt(int s, int b, int pct) {
		if (!valid(s))
			return false;
		const int8_t a = static_cast<int8_t>(b >= 0 && b < N ? b : -1);
		const uint8_t c = static_cast<uint8_t>(pct < 0 ? 0 : (pct > 100 ? 100 : pct));
		if (link[s].alt == a && link[s].chance == c)
			return false;
		link[s].alt = a;
		link[s].chance = c;
		if (playing == s)
			drawn = -1;
		return true;
	}
	/// A or B for scene `s`, drawn.
	int drawAB(int s) {
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		return static_cast<int>(dice % 100u) < chance(s) ? link[s].next : link[s].alt;
	}
	int draw(int s) { return isAny(s) ? drawAny(s) : drawAB(s); }
	/// The pool of a "?" of scene `s`: its target and every scene of the table
	/// (a source or a target of a chain), never `s` itself. A bit a scene.
	uint64_t pool(int s) const {
		uint64_t m = 0;
		for (int k = 0; k < N; k++)
			if (chained(k)) {
				m |= 1ull << k;
				m |= 1ull << link[k].next;
			}
		if (valid(s))
			m &= ~(1ull << s);
		return m;
	}
	/// One scene of the pool of `s`, at random (-1: an empty pool).
	int drawAny(int s) {
		uint64_t m = pool(s);
		int n = 0;
		for (int k = 0; k < N; k++)
			n += static_cast<int>((m >> k) & 1u);
		if (n == 0)
			return -1;
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		int pick = static_cast<int>(dice % static_cast<uint32_t>(n));
		for (int k = 0; k < N; k++)
			if ((m >> k) & 1u) {
				if (pick == 0)
					return k;
				pick--;
			}
		return -1;
	}
	/// Next (-1 none) and Times of scene `s`, Times within 1..max. True = changed.
	bool set(int s, int next, int times, int max) {
		if (!valid(s))
			return false;
		ChainLink l;
		l.next = static_cast<int8_t>(next >= 0 && next < N ? next : -1);
		l.times = static_cast<uint8_t>(clampTimes(times, max));
		l.any = l.next >= 0 && l.next == link[s].next && link[s].any;  // (reanalyse 4) Times turned: "?" stays
		l.alt = link[s].alt;  // (lot2012 core2) B and its chance stay
		l.chance = link[s].chance;
		if (l == link[s])
			return false;
		link[s] = l;
		return true;
	}
	/// Delete + scene: that scene chains to nothing (the chains towards it stay:
	/// an empty scene recalled is the machine's own business). (2026-11-04) Its
	/// Times stay, on every machine (CANOPEE and FORET kept them, ROSEE and
	/// CHANT reset them to 1): chained again, it plays as many passes as before.
	void unlink(int s) {
		if (valid(s)) {
			link[s].next = -1;
			link[s].any = false;
		}
	}

	// --- the pass counter ----------------------------------------------------------
	/// Scene `s` starts (any recall: a button, the panel, Session, a chain).
	void start(int s) {
		playing = valid(s) ? s : -1;
		passes = 0;
		drawn = drawsAt(playing) && times(playing) <= 1 ? draw(playing) : -1;
	}
	/// One pass of the scene that plays has ended: the scene to go to now
	/// (the counter starts again), or -1 when it goes on.
	int passEnded() {
		if (!valid(playing))
			return -1;
		passes++;
		if (!chained(playing) || passes < times(playing)) {
			if (drawsAt(playing) && passes + 1 >= times(playing) && drawn < 0)
				drawn = draw(playing);  // (reanalyse 4) the last pass starts: the draw, for the LED
			return -1;
		}
		passes = 0;
		if (drawsAt(playing)) {
			int to = drawn >= 0 ? drawn : draw(playing);
			drawn = -1;  // the machine's recall of `to` calls start(): a new draw there
			return to;
		}
		return link[playing].next;
	}
	/// (corrjeu) The passes left before another scene, this one with them (0 = it stays): LAST.
	int passesLeft() const {
		if (!chained(playing) || (link[playing].next == playing && !drawsAt(playing)))
			return 0;
		return passes < times(playing) ? times(playing) - passes : 1;
	}
	/// (corrjeu) The scene the chain leaves for (the draw once it is made), -1 none: LAST asks
	/// whether it holds something.
	int goesTo() const { return chained(playing) && drawsAt(playing) && drawn >= 0 ? drawn : next(playing); }
	/// The scene the coming end of pass leads to (-1 = it goes on): for the
	/// LEDs and the display.
	int dueNext() const {
		if (!chained(playing) || passes + 1 < times(playing))
			return -1;
		if (drawsAt(playing))
			return drawn;
		return link[playing].next;
	}

	// --- display ----------------------------------------------------------------------
	void text(int s, bool bars, char* out, size_t size, char letter = 'S') const {
		if (!valid(s)) {
			std::snprintf(out, size, "-");
			return;
		}
		ChainLink l = link[s];
		if (!chained(s))
			l.next = -1;
		chainLinkText(s, l, bars, out, size, N > 8 ? 0 : letter);  // (patterns32) 32 scenes: "B3 x2 > C1"
	}

	// --- the patch ---------------------------------------------------------------------
	/// "2x3,-,-,1x1,-,-,-,-": per scene, the next one (from 1) and its passes,
	/// "-" = none. An empty string when nothing chains (nothing to save).
	void toText(char* out, size_t size) const {
		if (size == 0)
			return;
		out[0] = 0;
		if (!any())
			return;
		size_t at = 0;
		for (int s = 0; s < N && at < size; s++) {
			int n = chained(s) ? std::snprintf(out + at, size - at, "%s%dx%d%s", s ? "," : "", link[s].next + 1, times(s), link[s].any ? "?" : "")
			                   : std::snprintf(out + at, size - at, "%s-", s ? "," : "");
			if (n < 0)
				break;
			at += static_cast<size_t>(n);
		}
		// (patterns32) Beyond the eight of before, the scenes that chain to
		// nothing at the end are not written ("2x3,-,-,-,-,-,-,-" as before).
		if (at >= size)
			at = size - 1;
		int items = N;
		while (items > 8 && at >= 2 && out[at - 1] == '-' && out[at - 2] == ',') {
			at -= 2;
			out[at] = 0;
			items--;
		}
	}
	/// The table of a patch; anything it cannot read is "no chain" (an old patch:
	/// nullptr or "" = all unchained). Times within 1..max.
	void fromText(const char* in, int max) {
		clear();
		if (!in)
			return;
		const char* p = in;
		for (int s = 0; s < N && *p; s++) {
			if (*p != '-' && *p != ',') {
				char* end = nullptr;
				long nx = std::strtol(p, &end, 10);
				if (end && end != p && *end == 'x') {
					const char* q = end + 1;
					long t = std::strtol(q, &end, 10);
					if (end && end != q && nx >= 1 && nx <= N) {
						link[s].next = static_cast<int8_t>(nx - 1);
						link[s].times = static_cast<uint8_t>(clampTimes(static_cast<int>(t), max));
						link[s].any = end && *end == '?';  // (reanalyse 4) "1x3?"

					}
				}
			}
			while (*p && *p != ',')
				p++;
			if (*p == ',')
				p++;
		}
	}
};

/// (lot 0812C, gestes, E8) The scene a "?" chain has drawn for the coming end
/// of pass (its LED blinks on it, core::Instrument), -1: none (no "?" playing,
/// or not its last pass yet).
template <int N>
inline int chainAnyDue(const SceneChain<N>& c) {
	return c.isAny(c.playing) ? c.dueNext() : -1;
}
/// (lot 0812C, gestes, E8) The scene button that shows scene `s` of a machine
/// of `scenes` scenes on the rack's page `page` (8 a page), -1: not shown.
inline int chainSceneButton(int s, int scenes, int page) {
	if (s < 0)
		return -1;
	if (scenes <= 8)
		return s < 8 ? s : -1;
	return s / 8 == page ? s % 8 : -1;
}

}  // namespace core
