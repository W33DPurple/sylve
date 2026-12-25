#pragma once
// (2026-11-17, SONS3 jeu) HUMANIZE: the small differences of a player, for
// every machine with a sequencer. Pure C++17, no Rack dependency, nothing
// allocated (tests/test_jeu.cpp).
//
// Not white noise. A hit of lane `lane` (a track, a line, a voice) on
// sixteenth `s` is moved by the sum of:
//   * the lane's LEAN: each lane pushes or pulls a little, always the same
//     way (the character's dice; a ROLE says it when the machine knows it:
//     the kick or the bass ANCHOR near the grid, a backbeat BACK, the hats
//     FRONT);
//   * the beat: the downbeat on time, the backbeat laid back, the off-beat
//     sixteenths a touch late (the character says how much);
//   * the phrase MEMORY: a deviation dealt by the lane and the place in a two
//     bar phrase, so that a repeated phrase is played again the same way;
//   * a slow BREATH: dealt every four bars and glided between, for the lane
//     and for the whole player (they breathe together);
//   * a little that is never the same.
// The velocity has its groove accents (downbeat, beats, off-beats softer),
// the same memory and breath, and a late hit is a little softer.
//
// Everything is a pure function of (character, take, lane, sixteenth): the
// same hit asked twice is the same (a machine that decides a step ahead and
// again on time agrees with itself), and nothing accumulates: the hits move
// around the grid, the tempo never drifts (tests measure both).
//
// AMOUNT 0..1 (100 % = a loose player: about 7 ms of spread, 25 ms at most).
// The machine's own value, or RACK = Push Core's (Setting::amount). 0 =
// nothing moves, to the bit. GEN (Shift + New) deals a new character, MUTATE
// (New) a new take of the same character, Delete + New the anchor back
// (Setting::onNew, Instrument sees the gestures).
#include "../push/Push1.hpp"
#include "Genre.hpp"  // (lot1512 son, 5) HUMAN by style

#include <atomic>
#include <cmath>
#include <cstdint>

namespace core {
namespace feel {

/// Push Core's amount (the rack's), published for every machine.
struct Rack {
	std::atomic<float> amount{0.f};
	// (lot1512 son, 5) HUMAN BY STYLE (Core's Scales page, Shift + HUMAN): each machine's amount
	// times its style's share (styleScale). Off by default: the amounts of before to the bit.
	std::atomic<bool> byStyle{false};
};
inline Rack g_rack;  // one for the plugin
inline Rack& rack() { return g_rack; }

enum Role : uint8_t { ROLE_ANY, ROLE_ANCHOR, ROLE_BACK, ROLE_FRONT };

/// (lot1512 son, 5) How much a style is played by hand: the genre of the machine's GEN style
/// (core::genreOfStyle, its first genre). The grid styles (psy of every kind, techno, the free
/// party) none; the swing and the groove the most (JAZZ / FUNK / SWING 1.6, the breaks and
/// hip-hop 1.3); nullptr / FREE: 1 (the amount as set).
inline float styleScale(const char* style) {
	if (!style || !*style)
		return 1.f;
	const int g = genreFirst(genreOfStyle(style));
	static const float kScale[G_COUNT] = {
	    0.f,   // PSY
	    0.f,   // FOREST
	    0.f,   // DARK
	    0.f,   // GOA
	    0.5f,  // PSYCHILL
	    0.6f,  // AMBIENT
	    0.8f,  // DUB
	    1.f,   // DOWNTMPO (lo-fi, trip-hop)
	    0.f,   // TECHNO
	    0.f,   // MENTAL
	    0.6f,  // CLUB
	    1.6f,  // JAZZFUNK (jazz, funk, swing, disco, soul)
	    0.5f,  // HOUSE
	    1.3f,  // BREAKS (DnB, hip-hop, breaks)
	    1.f,   // CLASSIC
	    1.2f,  // WORLD
	};
	static_assert(G_COUNT == 16, "a share for each genre (lot1512 son)");
	return g >= 0 && g < G_COUNT ? kScale[g] : 1.f;
}

struct Params {
	float amount = 0.f;
	uint32_t character = 0;
	uint32_t take = 0;
	float bpm = 120.f;
	bool on() const { return amount > 0.f; }
};
/// What a hit gets: `micro24` = how late in 24ths of a sixteenth (negative =
/// early), `vel` = its velocity times this.
struct Hit {
	float micro24 = 0.f;
	float vel = 1.f;
	float ms = 0.f;  // the same lateness in milliseconds
};

inline uint32_t mix(uint32_t h) {
	h ^= h >> 16;
	h *= 0x7FEB352Du;
	h ^= h >> 15;
	h *= 0x846CA68Bu;
	h ^= h >> 16;
	return h;
}
inline uint32_t hash4(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
	return mix(a * 0x9E3779B1u ^ mix(b * 0x85EBCA77u ^ mix(c * 0xC2B2AE3Du ^ mix(d + 0x27D4EB2Fu))));
}
/// -1..1, flat.
inline float uni(uint32_t h) { return static_cast<float>(h & 0xFFFFFFu) / 8388607.5f - 1.f; }
/// About normal, sigma 1 (the sum of three flat dice), within -1.73..1.73.
inline float gauss(uint32_t h) {
	float a = uni(mix(h ^ 0x1u)), b = uni(mix(h ^ 0x2u)), c = uni(mix(h ^ 0x3u));
	return a + b + c;
}

constexpr float kMaxMs = 25.f;
constexpr float kMaxMicro24 = 10.f;  // both machines that take it decide half a step ahead at most

/// The hit of lane `lane` on sixteenth `s` (`s` counts from the start of the
/// clock, bar 1 = 0..15).
inline Hit at(const Params& p, int lane, int64_t s, int role = ROLE_ANY) {
	Hit h;
	if (!p.on())
		return h;
	const float amt = p.amount > 1.f ? 1.f : p.amount;
	const uint32_t ch = p.character, tk = p.take, ln = static_cast<uint32_t>(lane) & 0xFFu;
	const uint64_t su = static_cast<uint64_t>(s < 0 ? -s : s);
	const int pos = static_cast<int>(su % 16u);
	const uint32_t phrase = static_cast<uint32_t>(su % 32u);
	const uint32_t bar = static_cast<uint32_t>(su / 16u);

	// The lean of the lane (the character's), as its role says.
	float lean = 4.f * gauss(hash4(ch, ln, 1u, 0u));
	if (role == ROLE_ANCHOR)
		lean *= 0.3f;
	else if (role == ROLE_BACK)
		lean = 3.f + 0.5f * lean;
	else if (role == ROLE_FRONT)
		lean = -3.f + 0.5f * lean;
	// The beat: downbeat on time, backbeat laid back, off-beat sixteenths late.
	static const float kBeatMs[16] = {0.f, 2.5f, -0.5f, 2.f, 1.5f, 2.5f, -0.5f, 2.f, 0.f, 2.5f, -0.5f, 2.f, 1.5f, 2.5f, -0.5f, 2.f};
	float beatK = 0.6f + 0.4f * (uni(hash4(ch, ln, 2u, 0u)) + 1.f);  // 0.6 .. 1.4
	// The phrase that comes back.
	float memory = 4.5f * gauss(hash4(tk, ln, 3u, phrase));
	// The breath: every four bars, glided (the lane's and the player's).
	uint32_t cell = bar / 4u;
	float t = (static_cast<float>(bar % 4u) * 16.f + static_cast<float>(pos)) / 64.f;
	t = t * t * (3.f - 2.f * t);
	float laneB = (1.f - t) * gauss(hash4(tk, ln, 4u, cell)) + t * gauss(hash4(tk, ln, 4u, cell + 1u));
	float allB = (1.f - t) * gauss(hash4(tk, 0xFFu, 4u, cell)) + t * gauss(hash4(tk, 0xFFu, 4u, cell + 1u));
	float breath = 2.f * laneB + 1.5f * allB;
	// Never twice the same.
	float fresh = 1.5f * gauss(hash4(tk, ln, 5u, static_cast<uint32_t>(su) ^ static_cast<uint32_t>(su >> 32)));

	float ms = amt * (lean + beatK * kBeatMs[pos] + memory + breath + fresh);
	ms = ms > kMaxMs ? kMaxMs : (ms < -kMaxMs ? -kMaxMs : ms);
	// 24ths of a sixteenth: a sixteenth lasts 15000 / bpm ms.
	float bpm = p.bpm > 20.f ? p.bpm : 20.f;
	float m24 = ms * bpm / 625.f;
	m24 = m24 > kMaxMicro24 ? kMaxMicro24 : (m24 < -kMaxMicro24 ? -kMaxMicro24 : m24);
	h.micro24 = m24;
	h.ms = m24 * 625.f / bpm;

	// The velocity: the groove's accents, the memory, the breath; late = softer.
	static const float kAccent[16] = {0.10f, -0.07f, -0.02f, -0.06f, 0.05f, -0.07f, -0.02f, -0.06f,
	                                  0.07f, -0.07f, -0.02f, -0.06f, 0.05f, -0.07f, -0.02f, -0.06f};
	float accK = 0.6f + 0.4f * (uni(hash4(ch, ln, 6u, 0u)) + 1.f);
	float vMem = 0.05f * gauss(hash4(tk, ln, 7u, phrase));
	float vBreath = 0.03f * ((1.f - t) * gauss(hash4(tk, ln, 8u, cell)) + t * gauss(hash4(tk, ln, 8u, cell + 1u)));
	float vFresh = 0.025f * gauss(hash4(tk, ln, 9u, static_cast<uint32_t>(su)));
	float v = 1.f + amt * (accK * kAccent[pos] + vMem + vBreath + vFresh) - 0.004f * h.ms;
	h.vel = v < 0.4f ? 0.4f : (v > 1.4f ? 1.4f : v);
	return h;
}

/// A machine's own setting, kept by Instrument (its patch: "pushFeel").
/// Written by Push Core's Scales page and the panel's menu (any thread: atomics),
/// read by the machine's audio thread.
struct Setting {
	static constexpr float kRack = -1.f;
	std::atomic<float> own{kRack};          // -1 = RACK (Push Core's), else 0..1
	std::atomic<uint32_t> character{0};     // the player (GEN)
	std::atomic<uint32_t> take{0};          // the take (MUTATE)
	std::atomic<uint32_t> anchorTake{0};    // Delete + New: back here
	std::atomic<uint32_t> anchorChar{0};
	std::atomic<uint32_t> news{0};          // how many New were seen (the dice)
	bool deleteHeld = false;                // audio thread only
	bool redone = false;                    // the event before was a Redo of the machine
	// (corrjeu, 24/12) The player and the take of before each New / GEN, at the place
	// of its entry in the machine's Undo: Undo gives them back with the notes.
	struct Kept {
		int pos = 0;  // the entry of the machine's Undo that is this New
		bool landed = false;  // the machine kept its entry (a GEN on the bar lands later)
		uint32_t before[4] = {}, after[4] = {};
	};
	static constexpr int kKept = 16;
	Kept kept[kKept];
	int nKept = 0;
	int undoPos = 0;  // where the machine's Undo stands (UndoPlace, core/Undo.hpp)
	uint32_t was[4] = {};                   // (ergo) before the last press of New; audio thread only

	float amount() const {
		float o = own.load(std::memory_order_relaxed);
		return o >= 0.f ? (o > 1.f ? 1.f : o) : rack().amount.load(std::memory_order_relaxed);
	}
	bool followsRack() const { return own.load(std::memory_order_relaxed) < 0.f; }
	/// `style`: the machine's GEN style (HUMAN BY STYLE, lot1512 son); off, or nullptr: as before.
	Params params(float bpm, uint32_t salt, const char* style = nullptr) const {
		Params p;
		p.amount = amount();
		if (style && p.amount > 0.f && rack().byStyle.load(std::memory_order_relaxed)) {
			const float a = p.amount * styleScale(style);
			p.amount = a > 1.f ? 1.f : a;
		}
		p.character = character.load(std::memory_order_relaxed) ^ salt;
		p.take = take.load(std::memory_order_relaxed) ^ (salt * 0x9E3779B1u);
		p.bpm = bpm;
		return p;
	}
	/// GEN: a new player (which becomes the anchor).
	void gen(uint32_t seed) {
		uint32_t n = news.fetch_add(1, std::memory_order_relaxed) + 1;
		uint32_t c = mix(seed ^ mix(n * 0x632BE5ABu ^ character.load(std::memory_order_relaxed))) | 1u;
		uint32_t t = mix(c ^ 0xA5A5A5A5u) | 1u;
		character.store(c, std::memory_order_relaxed);
		take.store(t, std::memory_order_relaxed);
		anchorChar.store(c, std::memory_order_relaxed);
		anchorTake.store(t, std::memory_order_relaxed);
	}
	/// MUTATE: a new take of the anchor's player.
	void mutate(uint32_t seed) {
		uint32_t n = news.fetch_add(1, std::memory_order_relaxed) + 1;
		character.store(anchorChar.load(std::memory_order_relaxed), std::memory_order_relaxed);
		take.store(mix(seed ^ mix(n * 0x2545F491u ^ anchorTake.load(std::memory_order_relaxed))) | 1u, std::memory_order_relaxed);
	}
	void read(uint32_t* v) const {
		v[0] = character.load(std::memory_order_relaxed);
		v[1] = take.load(std::memory_order_relaxed);
		v[2] = anchorChar.load(std::memory_order_relaxed);
		v[3] = anchorTake.load(std::memory_order_relaxed);
	}
	void write(const uint32_t* v) {
		character.store(v[0], std::memory_order_relaxed);
		take.store(v[1], std::memory_order_relaxed);
		anchorChar.store(v[2], std::memory_order_relaxed);
		anchorTake.store(v[3], std::memory_order_relaxed);
	}
	/// Before each event: where the machine's Undo stands.
	void follow(int pos) {
		if (pos > undoPos && !redone)  // (chant2) another gesture where an undone GEN was: its Redo is gone, the player's too
			while (nKept > 0 && kept[nKept - 1].landed && kept[nKept - 1].pos > undoPos)
				nKept--;
		redone = false;
		undoPos = pos;
		for (int i = 0; i < nKept; i++)
			kept[i].landed = kept[i].landed || undoPos >= kept[i].pos;
	}
	void keepBefore(const uint32_t* before) {
		while (nKept > 0 && kept[nKept - 1].pos > undoPos)
			nKept--;  // undone, and played over
		if (nKept == kKept) {
			for (int i = 1; i < kKept; i++)
				kept[i - 1] = kept[i];
			nKept--;
		}
		Kept& k = kept[nKept++];
		k.pos = undoPos + 1;
		k.landed = false;
		for (int i = 0; i < 4; i++)
			k.before[i] = before[i];
		read(k.after);
	}
	/// Undo (Shift = redo) of the machine.
	void undo(bool redo) {
		redone = redo;
		if (!redo && nKept > 0 && !kept[nKept - 1].landed) {  // still waiting for the bar: cancelled
			write(kept[--nKept].before);
			return;
		}
		const int at = redo ? undoPos + 1 : undoPos;
		for (int i = 0; i < nKept; i++)
			if (kept[i].pos == at)
				write(redo ? kept[i].after : kept[i].before);
	}
	/// Delete + New: the anchor back.
	void anchor() {
		character.store(anchorChar.load(std::memory_order_relaxed), std::memory_order_relaxed);
		take.store(anchorTake.load(std::memory_order_relaxed), std::memory_order_relaxed);
	}
	/// Every Push event the machine gets (Instrument::process): New, Shift +
	/// New, Delete + New, as the charter's GEN / MUTATE gestures.
	void onEvent(const push::PushEvent& e, bool shift) {
		if (e.type != push::PushEvent::Type::Button)
			return;
		if (e.button == push::Button::Delete)
			deleteHeld = e.down;
		else if (e.button == push::Button::New && e.down) {
			was[0] = character.load(std::memory_order_relaxed);
			was[1] = take.load(std::memory_order_relaxed);
			was[2] = anchorChar.load(std::memory_order_relaxed);
			was[3] = anchorTake.load(std::memory_order_relaxed);
			if (deleteHeld)
				anchor();
			else if (shift)
				gen(0x5EEDu);
			else
				mutate(0x5EEDu);
			keepBefore(was);
		}
	}
	/// (ergo) The New held only set LIBERTE: the player and the take of before its press.
	void newSpent() {
		if (nKept > 0)
			nKept--;
		character.store(was[0], std::memory_order_relaxed);
		take.store(was[1], std::memory_order_relaxed);
		anchorChar.store(was[2], std::memory_order_relaxed);
		anchorTake.store(was[3], std::memory_order_relaxed);
	}
	/// Push Core's rack GEN / MUTATE / ANCHOR (core::RackGenAsk numbers).
	void onRack(int what, uint32_t seed) {
		uint32_t before[4];
		read(before);
		if (what == 1)
			gen(seed);
		else if (what == 2)
			mutate(seed);
		else if (what == 3)
			anchor();
		keepBefore(before);
	}
	/// 0..100 for the display: -1 = RACK.
	int ownPercent() const {
		float o = own.load(std::memory_order_relaxed);
		return o < 0.f ? -1 : static_cast<int>(std::lround(o * 100.f));
	}
	/// A turn of `delta` clicks: RACK below 0 %, a percent a click.
	void turn(int delta) {
		int p = ownPercent() + delta;
		own.store(p < 0 ? kRack : (p > 100 ? 1.f : static_cast<float>(p) / 100.f), std::memory_order_relaxed);
	}
};

}  // namespace feel
}  // namespace core
