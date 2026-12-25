#pragma once
// (corr console, A16, 14/12) THE GROUP BUSES of Push Core: the channels of a
// VCA group (core/VcaGroups.hpp: A, B, C, lot 1212 jointures) are also summed
// into that group's channel, with its insert (A and B, as a channel's:
// core/Insert.hpp) and a COMP (the house glue, core/Dyn.hpp), before the
// master. The group's level is its VCA (on each member, before the sum: the
// COMP sees the level, as on a desk): one place a channel's group is chosen,
// one level a group.
//
//   in a patch  "group": {"comp": [3 x 0..1], "insert": [3 lines]} and
//               "groupScenes" (the rack scenes'); absent = groups that do
//               nothing (as before).
//   the sound   the members' outputs after their faders (their sends, meters,
//               stems, cue: their own, as before) summed into their group,
//               the group's insert PRE, COMP, insert POST, into the master.
//               A group with nothing in it (no insert, COMP 0): skipped, its
//               members go to the master as before, in the same order (the
//               sum to the bit: neutral()).
//   Push        Volume > Device > MIX 3/3 GROUP (README_charte.md, Console):
//               pads rows 1-3 = the channel in A / B / C, encoders GROUP,
//               INS A, A MIX, INS B, B MIX, COMP, LEVEL, CH; Add Effect = the
//               group's insert in full (INSERT 1/2, 2/2), New there = DICE.
//   Undo        GroupUndo: the console's Undo (clairiere::Mix) with the groups
//               alongside each entry (membership, VCA levels, COMP, inserts).
//   scenes      GroupScenes: COMP and inserts of each rack scene, with the
//               common effects (sceneFxOn), as SceneFx keeps the buses.
// Pure C++17, no Rack (tests/test_corr_console_group.cpp).
#include "Dyn.hpp"
#include "Insert.hpp"

#include "Undo.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <type_traits>

namespace core {
namespace group {

constexpr float kUnityFader = 1.f;  // 0 dB on Core's fader law (faderGain: the square)

/// What a patch keeps of the group (plain data: in the console's Undo).
struct GroupSet {
	uint32_t mask = 0;
	float comp = 0.f;
	float level = kUnityFader;
	bool operator==(const GroupSet& o) const { return mask == o.mask && comp == o.comp && level == o.level; }
	bool operator!=(const GroupSet& o) const { return !(*this == o); }
	bool has(int c) const { return c >= 0 && c < 32 && ((mask >> c) & 1u); }
	void toggle(int c) {
		if (c >= 0 && c < 32)
			mask ^= 1u << c;
	}
	int count() const {
		int n = 0;
		for (uint32_t m = mask; m; m &= m - 1)
			n++;
		return n;
	}
};

/// The COMP of the group: 0 = off; up to 4:1 at -18 dB, makeup up to +6 dB.
/// (Measured in Core on FORET + RACINE grouped, the report: the old -24 dB
/// threshold took 7.5 dB at 100 %; a makeup giving it all back pushed the
/// kick's front to 13 V: this one keeps the peaks near 10 V.)
constexpr float kMakeupShare = 0.62f;  // (corr2 console, A19)
inline dyn::GlueSet compSet(float comp) {
	dyn::GlueSet g;
	float c = comp < 0.f ? 0.f : (comp > 1.f ? 1.f : comp);
	g.ratio = 1.5f + 2.5f * c;
	g.thresholdDb = -6.f - 12.f * c;
	g.attackMs = 10.f;
	g.autoRelease = 1.f;
	g.kneeDb = 6.f;
	// (corr2 console, A19, D13) 0.62 x the reduction (was 0.45: COMP 100 % = -2.2 dB
	// on FORET + RACINE, finale2_group; 0.7 gave +1.2 dB): COMP 0 -> 100 % keeps the
	// level (-0.1 dB), the kick's front at 12 V (13.6 with 0.7).
	g.makeupDb = kMakeupShare * (-g.thresholdDb) * (1.f - 1.f / g.ratio) * c;
	return g;
}

struct GroupBus {
	GroupSet set;
	std::unique_ptr<Insert> ins{new Insert};
	dyn::Glue glue;
	float sr = 0.f;
	/// The fader's law: Core's (faderGain), handed by Core once.
	float (*fader)(float) = nullptr;
	float gainNow = 1.f, gainFor = -1.f, gainWant = 1.f;

	void setSampleRate(float rate) {
		if (rate == sr)
			return;
		sr = rate;
		ins->setSampleRate(rate);
		glue.setSampleRate(rate);
	}
	/// Nothing in the group acts: the members go to the master as before.
	bool neutral() const {
		return set.mask == 0 || (ins->s.fx == IFX_NONE && ins->s.fx2 == IFX_NONE && set.comp <= 0.f && set.level == kUnityFader);
	}
	/// Audio thread: the members' sum in `l`, `r` -> the group's out.
	void process(float& l, float& r) {
		ins->pre(l, r);
		if (set.comp > 0.f)
			glue.process(compSet(set.comp), l, r);
		ins->post(l, r);
		if (set.level != gainFor) {
			gainFor = set.level;
			gainWant = fader ? fader(set.level) : set.level / kUnityFader;
		}
		gainNow += (gainWant - gainNow) * 0.002f;  // ~10 ms at 48 kHz: a level turned does not click
		if (std::fabs(gainWant - gainNow) < 1e-6f)
			gainNow = gainWant;
		l *= gainNow;
		r *= gainNow;
	}
	void reset() {
		ins->restart();
		glue.reset();
		gainFor = set.level;
		gainWant = fader ? fader(set.level) : set.level / kUnityFader;
		gainNow = gainWant;
	}
};

// --- A, B, C ------------------------------------------------------------------------------------
constexpr int kGroups = 3;    // those of the VCA groups (vca::kGroups)
constexpr int kMembers = 16;  // Core's channels
constexpr const char* kNames[kGroups] = {"A", "B", "C"};

/// Everything of the groups that Undo and the rack scenes give back. Plain data.
struct GroupSnap {
	uint8_t of[kMembers] = {};  // the VCA group of each channel (0 none, 1..3)
	float db[kGroups] = {0.f, 0.f, 0.f};  // the VCA levels
	float comp[kGroups] = {0.f, 0.f, 0.f};
	InsertState ins[kGroups];
};
static_assert(std::is_trivially_copyable<GroupSnap>::value, "a plain struct");

/// The three group buses.
struct GroupBank {
	GroupBus g[kGroups];
	/// Members from the VCA groups (`of[c]` 0 none, 1..3); UI or audio thread.
	void members(const uint8_t* of, int n) {
		uint32_t m[kGroups] = {0u, 0u, 0u};
		for (int c = 0; c < n && c < 32; c++)
			if (of[c] >= 1 && of[c] <= kGroups)
				m[of[c] - 1] |= 1u << c;
		for (int k = 0; k < kGroups; k++)
			g[k].set.mask = m[k];
	}
	void setSampleRate(float rate) {
		for (GroupBus& b : g)
			b.setSampleRate(rate);
	}
	/// The group of channel `c` that acts, -1 none (the master as before).
	int acting(int c, const bool* on) const {
		for (int k = 0; k < kGroups; k++)
			if (on[k] && g[k].set.has(c))
				return k;
		return -1;
	}
	bool isDefault() const {
		for (const GroupBus& b : g)
			if (b.set.comp != 0.f || b.ins->s.fx != IFX_NONE || b.ins->s.fx2 != IFX_NONE)
				return false;
		return true;
	}
	void reset() {
		for (GroupBus& b : g)
			b.reset();
	}
};

/// Text over the group page's values: "-" / "FILTER", "40%", "off".
inline void compText(float c, char* out, size_t size) {
	if (c <= 0.f)
		std::snprintf(out, size, "off");
	else
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(c * 100.f)));
}
/// A turn of COMP (2 % a step, Shift a tenth), 0..1.
inline float compTurn(float c, int delta, bool fine) {
	c += 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
	return c < 0.f ? 0.f : (c > 1.f ? 1.f : c);
}

// --- Undo: the console's, with the groups alongside -------------------------------------------
/// The console's UndoStack (its entries, its gestures, its messages as they
/// are) with a GroupSnap kept beside each entry: a keep keeps the groups too,
/// Undo / Redo swap them with the entry. `take` / `give` read and write the
/// live groups (Core's); unset = the console's Undo alone.
template <class Base>
struct GroupUndo : Base {
	GroupSnap side[Base::kLevels];
	void* who = nullptr;
	void (*take)(void*, GroupSnap&) = nullptr;
	void (*give)(void*, const GroupSnap&) = nullptr;

	template <class... A>
	auto keep(const char* fmt, A... a) {
		auto* s = Base::keep(fmt, a...);
		keptNow();
		return s;
	}
	template <class... A>
	auto keepGesture(int id, const char* fmt, A... a) {
		auto* s = Base::keepGesture(id, fmt, a...);
		if (s)
			keptNow();
		return s;
	}
	template <class T>
	bool undo(T& live, char* msg = nullptr, size_t size = 0) {
		const int at = (this->first + this->count - 1 + Base::kLevels) % Base::kLevels;
		if (!Base::undo(live, msg, size))
			return false;
		swapSide(at);
		return true;
	}
	template <class T>
	bool redo(T& live, char* msg = nullptr, size_t size = 0) {
		const int at = (this->first + this->count) % Base::kLevels;
		if (!Base::redo(live, msg, size))
			return false;
		swapSide(at);
		return true;
	}

private:
	void keptNow() {
		if (take)
			take(who, side[(this->first + this->count - 1) % Base::kLevels]);
	}
	void swapSide(int at) {
		if (!take || !give)
			return;
		GroupSnap now;
		take(who, now);
		give(who, side[at]);
		side[at] = now;
	}
};

// --- the rack scenes -------------------------------------------------------------------------
/// COMP and inserts of the groups for each rack scene (as corefx::SceneFx the
/// buses): leaving a scene keeps them, coming to one kept gives them back.
/// Membership and VCA levels stay (as the faders do).
struct GroupScenes {
	static constexpr int kScenesMax = 32;
	struct Snap {
		float comp[kGroups] = {0.f, 0.f, 0.f};
		InsertState ins[kGroups];
	};
	Snap s[kScenesMax];
	bool has[kScenesMax] = {};
	static bool valid(int n) { return n >= 0 && n < kScenesMax; }
	void clear() {
		for (int i = 0; i < kScenesMax; i++) {
			s[i] = Snap();
			has[i] = false;
		}
	}
	static void take(const GroupBank& b, Snap& out) {
		for (int k = 0; k < kGroups; k++) {
			out.comp[k] = b.g[k].set.comp;
			out.ins[k] = b.g[k].ins->s;
		}
	}
	/// True: the groups were given back from `to`.
	bool change(int from, int to, GroupBank& b) {
		if (from == to)
			return false;
		if (valid(from)) {
			take(b, s[from]);
			has[from] = true;
		}
		if (!valid(to) || !has[to])
			return false;
		for (int k = 0; k < kGroups; k++) {
			b.g[k].set.comp = s[to].comp[k];
			if (b.g[k].ins->s != s[to].ins[k])
				b.g[k].ins->s = s[to].ins[k];
		}
		return true;
	}
};

}  // namespace group
}  // namespace core
