#pragma once
// (2026-11-13, r1, socle) Push Core's common effects as targets of the rack
// macros and as part of the rack scenes (modulation.md n° 1). Pure C++17, no
// Rack (tests/test_r1_socle_corefx.cpp).
//
// TARGETS. What encoders 2-8 of Volume > SENDS > REVERB and ECHO turn (the
// engine chosen's settings: PROGRAM, DECAY... of the 224; SIZE, TONE... of
// ROOM; TIME, FEEDBACK... of the ECHO; ZONE, REPEATS, HOLD... of the
// MIMEOPHON), and the MIX (the dose) of each channel's insert, are rack macro
// targets with Push Core as their module (MK_AUTO, the ids below). LEARN: a
// finger on a macro + Device, then Volume > SENDS > REVERB (or ECHO, or a
// channel's INSERT page) and turn: that setting joins the macro, as a
// machine's does. Encoder 1 (OFF / the engine) is not a target. A setting of
// an engine that is not chosen moves too, and is heard when it is chosen.
//
// SCENES. With "the effects in the rack scenes" on (a new Push Core; absent
// in a patch = off, as before), each rack scene keeps the two buses (engine,
// settings, ON / OFF) and the inserts' MIX as AUTO STORE does: the scene left
// keeps what they were, the scene launched gives back what it kept (none
// kept: they stay). A change of engine there lets the tail ring (SharedFx).
//
// AUTOMATION: Push Core has no lanes (core/PlayWrite.hpp is the machines'):
// not done.
//
// (2026-11-14, r2) The settings of each channel's insert too (not only its MIX):
// every setting of every effect, as INSERT (encoders 4-8) and INSERT 2 show
// them (insertFxTarget: a setting of an effect that is not chosen moves too,
// and is heard when it is chosen). And a rack macro can be animated by the
// RACK LFO (Push Core: RACK MACRO page, MOD held + the macro's encoder).
#include "Insert.hpp"
#include "SharedFx.hpp"

#include <cstdio>

namespace core {
namespace corefx {

constexpr int kReverbBase = 1000;  // + engine * 10 + slot (1..7)
constexpr int kEchoBase = 2000;
constexpr int kInsertMixBase = 3000;  // + channel
constexpr int kChannelsMax = 16;
/// (2026-11-14, r2) + channel * 1000 + effect * 10 + setting.
constexpr int kInsertFxBase = 10000;
/// (v1 coherence, 2026-11-23) A setting of bus C or D (or of A / B when their
/// TYPE is not the reverb / the echo of before): + bus * 2000 + family * 400 +
/// engine * 10 + setting (1..7). What Volume > Device > BUSES turns.
constexpr int kBusBase = 40000;

inline int reverbTarget(int engine, int slot) { return kReverbBase + engine * 10 + slot; }
inline int echoTarget(int engine, int slot) { return kEchoBase + engine * 10 + slot; }
inline int insertMixTarget(int channel) { return kInsertMixBase + channel; }
/// (2026-11-14, r2) Setting `k` of effect `fx` of channel `channel`'s insert.
inline int insertFxTarget(int channel, int fx, int k) { return kInsertFxBase + channel * 1000 + fx * 10 + k; }
/// (v1 coherence) Setting `k` (1..7) of engine `engine` of family `family` (sfx::BusFamily) of bus `bus` (0 = A).
inline int busTarget(int bus, int family, int engine, int k) { return kBusBase + bus * 2000 + family * 400 + engine * 10 + k; }
inline bool busTargetOf(int target, int& bus, int& family, int& engine, int& k) {
	if (target < kBusBase || target >= kBusBase + sfx::kBusCount * 2000)
		return false;
	int x = target - kBusBase;
	bus = x / 2000;
	family = (x % 2000) / 400;
	engine = (x % 400) / 10;
	k = x % 10;
	return family < sfx::kBusFamilies && k >= 1 && k <= sfx::kEngineKnobs;
}
inline bool insertFxOf(int target, int& channel, int& fx, int& k) {
	if (target < kInsertFxBase || target >= kInsertFxBase + kChannelsMax * 1000)
		return false;
	int x = target - kInsertFxBase;
	channel = x / 1000;
	fx = (x % 1000) / 10;
	k = x % 10;
	return fx > IFX_NONE && fx < IFX_COUNT && k < kInsertSpecs[fx].count;
}

/// What the targets act on (Core's settings).
struct Fx {
	sfx::ReverbSet* reverb = nullptr;
	sfx::EchoSet* echo = nullptr;
	InsertState* ins[kChannelsMax] = {};
	int channels = 0;
	/// (v1 coherence) The four buses (volume2): TYPE and settings of C and D,
	/// of A / B beyond their reverb / echo. Empty = only A's reverb and B's echo (as before).
	sfx::BusRef bus[sfx::kBusCount];
};

/// A target's value: where, its steps (0 = continuous) and its top.
struct Slot {
	float* v = nullptr;
	int steps = 0;
	float hi = 1.f;
	explicit operator bool() const { return v != nullptr; }
};

inline Slot slotOf(const Fx& fx, int target) {
	Slot s;
	int bb, bf, be, bk;
	if (busTargetOf(target, bb, bf, be, bk)) {  // (v1 coherence) a setting of one of the four buses
		const sfx::BusRef& r = fx.bus[bb];
		if (bf == sfx::FAM_REVERB && r.rv) {
			if (be == sfx::RV_224) {
				s.v = sfx::reverbSlot(*r.rv, bk);
				s.steps = sfx::reverbSteps(bk);
			}
			else if (be >= 1 && be < sfx::kReverbEngines && sfx::kReverbKnobs[be][bk - 1].show != sfx::SH_NONE) {
				s.v = &r.rv->x[be][bk - 1];
				s.steps = sfx::kReverbKnobs[be][bk - 1].steps;
			}
		}
		else if (bf == sfx::FAM_ECHO && r.ec) {
			if (be == sfx::EC_ECHO) {
				s.v = sfx::echoSlot(*r.ec, bk);
				s.steps = sfx::echoSteps(bk);
				s.hi = bk == 2 ? 1.1f : 1.f;
			}
			else if (be >= 1 && be < sfx::kEchoEngines && sfx::kEchoKnobs[be][bk - 1].show != sfx::SH_NONE) {
				s.v = &r.ec->x[be][bk - 1];
				s.steps = sfx::kEchoKnobs[be][bk - 1].steps;
			}
		}
		else if (bf == sfx::FAM_GRAINS && r.m) {
			s.v = &r.m->grains.x[bk - 1];
			s.steps = sfx::kGrainKnobs[bk - 1].steps;
		}
		else if (bf == sfx::FAM_CHORUS && r.m && sfx::kChorusKnobs[bk - 1].show != sfx::SH_NONE) {
			s.v = &r.m->chorus.x[bk - 1];
			s.steps = sfx::kChorusKnobs[bk - 1].steps;
		}
		if (s.steps <= 1)
			s.steps = 0;
		return s;
	}
	int ich, ifx, ik;
	if (insertFxOf(target, ich, ifx, ik)) {  // (2026-11-14, r2) a setting of an insert
		if (ich < fx.channels && fx.ins[ich]) {
			s.v = &fx.ins[ich]->p[ifx][ik];
			int st = insertNormSteps(*fx.ins[ich], ifx, ik);  // (lot2012 restes) FILTER+'s MODEL: 19 models, 17 in a patch of before
			s.steps = st > 1 ? st : 0;
		}
		return s;
	}
	if (target >= kInsertMixBase && target < kInsertMixBase + kChannelsMax) {
		int c = target - kInsertMixBase;
		if (c < fx.channels && fx.ins[c])
			s.v = &fx.ins[c]->mix;
		return s;
	}
	bool rev = target >= kReverbBase && target < kReverbBase + 10 * sfx::kReverbEngines;
	bool ech = target >= kEchoBase && target < kEchoBase + 10 * sfx::kEchoEngines;
	if (!rev && !ech)
		return s;
	int x = target - (rev ? kReverbBase : kEchoBase);
	int e = x / 10, k = x % 10;
	if (k < 1 || k > sfx::kEngineKnobs || e < 1)
		return s;
	if (rev && fx.reverb) {
		if (e == sfx::RV_224) {
			s.v = sfx::reverbSlot(*fx.reverb, k);
			s.steps = sfx::reverbSteps(k);
		}
		else if (sfx::kReverbKnobs[e][k - 1].show != sfx::SH_NONE) {
			s.v = &fx.reverb->x[e][k - 1];
			s.steps = sfx::kReverbKnobs[e][k - 1].steps;
		}
	}
	if (ech && fx.echo) {
		if (e == sfx::EC_ECHO) {
			s.v = sfx::echoSlot(*fx.echo, k);
			s.steps = sfx::echoSteps(k);
			s.hi = k == 2 ? 1.1f : 1.f;  // FEEDBACK goes past 100 %
		}
		else if (sfx::kEchoKnobs[e][k - 1].show != sfx::SH_NONE) {
			s.v = &fx.echo->x[e][k - 1];
			s.steps = sfx::kEchoKnobs[e][k - 1].steps;
		}
	}
	return s;
}
/// The target as 0..1, < 0 = none.
inline float read(const Fx& fx, int target) {
	Slot s = slotOf(fx, target);
	if (!s)
		return -1.f;
	if (s.steps > 1)
		return sfx::clampf(*s.v / static_cast<float>(s.steps - 1), 0.f, 1.f);
	return sfx::clampf(*s.v / s.hi, 0.f, 1.f);
}
/// The target at `v` (0..1; a list takes the nearest position). True = it moved.
inline bool write(const Fx& fx, int target, float v) {
	Slot s = slotOf(fx, target);
	if (!s)
		return false;
	v = sfx::clampf(std::isfinite(v) ? v : 0.f, 0.f, 1.f);
	float x = s.steps > 1 ? static_cast<float>(std::lround(v * static_cast<float>(s.steps - 1))) : v * s.hi;
	if (*s.v == x)
		return false;
	*s.v = x;
	return true;
}
/// The target the encoder `enc` (0..7) of REVERB (bus 0) or ECHO (bus 1)
/// turns now, -1 = none (encoder 1: the engine).
inline int pageTarget(const Fx& fx, int bus, int enc) {
	if (enc < 1 || enc > sfx::kEngineKnobs)
		return -1;
	int t = bus == 0 ? (fx.reverb ? reverbTarget(fx.reverb->engineIndex(), enc) : -1)
	                 : (fx.echo ? echoTarget(fx.echo->engineIndex(), enc) : -1);
	return t >= 0 && slotOf(fx, t) ? t : -1;
}
/// (v1 coherence) What encoder `enc` (1..7) of Volume > Device > BUSES turns on
/// bus `bus` as a target (its TYPE's setting), -1 = none (encoder 1: the TYPE).
inline int busPageTarget(const Fx& fx, int bus, int enc) {
	if (bus < 0 || bus >= sfx::kBusCount || enc < 1 || enc > sfx::kEngineKnobs)
		return -1;
	const sfx::BusRef& r = fx.bus[bus];
	if (!r.m)
		return -1;
	int f = r.family();
	int e = f == sfx::FAM_REVERB ? (r.rv ? r.rv->engineIndex() : -1) : f == sfx::FAM_ECHO ? (r.ec ? r.ec->engineIndex() : -1) : 1;
	if (e < 1)
		return -1;
	int t = busTarget(bus, f, e, enc);
	return slotOf(fx, t) ? t : -1;
}
/// (2026-11-14, r2) What encoder `enc` of INSERT (`sub` 0) or INSERT 2 (1) of
/// channel `channel` turns as a target: MIX, a setting of the effect chosen;
/// -1 = none (the effect, PRE / POST).
inline int insertPageTarget(const InsertState& st, int channel, int sub, int enc) {
	if (st.edit)
		return -1;  // (v2) SLOT B shown: its settings are not targets (the MOD plays A's)
	int slot = insertSlotOf(st, sub, enc);
	if (slot == -2)
		return insertMixTarget(channel);
	if (slot >= 0 && st.fx > IFX_NONE && st.fx < IFX_COUNT)
		return insertFxTarget(channel, st.fx, slot);
	return -1;
}
/// Its name in a macro's list: "224 DECAY", "MIMEO REPEATS", "CH3 INS MIX".
inline void name(int target, char* out, size_t size) {
	int bb, bf, be, bk;
	if (busTargetOf(target, bb, bf, be, bk)) {  // (v1 coherence) "C GRAINS SIZE", "D SHIMMER DECAY"
		const char* eng = bf == sfx::FAM_REVERB ? (be >= 0 && be < sfx::kReverbEngines ? sfx::kReverbEngineNames[be] : "?")
		                : bf == sfx::FAM_ECHO ? (be >= 0 && be < sfx::kEchoEngines ? sfx::kEchoEngineNames[be] : "?")
		                : bf == sfx::FAM_GRAINS ? "GRAINS" : "CHORUS";
		const char* k = bf == sfx::FAM_REVERB ? (be == sfx::RV_224 ? sfx::kReverbNames[bk] : sfx::kReverbKnobs[be < sfx::kReverbEngines ? be : 0][bk - 1].name)
		              : bf == sfx::FAM_ECHO ? (be == sfx::EC_ECHO ? sfx::kEchoNames[bk] : sfx::kEchoKnobs[be < sfx::kEchoEngines ? be : 0][bk - 1].name)
		              : bf == sfx::FAM_GRAINS ? sfx::kGrainKnobs[bk - 1].name : sfx::kChorusKnobs[bk - 1].name;
		std::snprintf(out, size, "%c %s %s", 'A' + bb, eng, k);
		return;
	}
	int ich, ifx, ik;
	if (insertFxOf(target, ich, ifx, ik)) {  // (2026-11-14, r2) "CH3 VIBE SPEED"
		std::snprintf(out, size, "CH%d %s %s", ich + 1, kInsertSpecs[ifx].name, kInsertSpecs[ifx].p[ik].name);
		return;
	}
	if (target >= kInsertMixBase && target < kInsertMixBase + kChannelsMax) {
		std::snprintf(out, size, "CH%d INS MIX", target - kInsertMixBase + 1);
		return;
	}
	bool rev = target >= kReverbBase && target < kReverbBase + 10 * sfx::kReverbEngines;
	bool ech = target >= kEchoBase && target < kEchoBase + 10 * sfx::kEchoEngines;
	int x = target - (rev ? kReverbBase : kEchoBase);
	int e = x / 10, k = x % 10;
	if ((!rev && !ech) || k < 1 || k > sfx::kEngineKnobs || e < 1) {
		std::snprintf(out, size, "?");
		return;
	}
	if (rev) {
		const char* n = e == sfx::RV_224 ? sfx::kReverbNames[k] : sfx::kReverbKnobs[e][k - 1].name;
		std::snprintf(out, size, "%s %s", sfx::kReverbEngineNames[e], n);
	}
	else {
		const char* n = e == sfx::EC_ECHO ? sfx::kEchoNames[k] : sfx::kEchoKnobs[e][k - 1].name;
		std::snprintf(out, size, "%s %s", sfx::kEchoEngineNames[e], n);
	}
}

// --- the rack scenes ---------------------------------------------------------------------------
/// The two buses and the inserts' MIX of each rack scene (as SceneMacros).
struct SceneFx {
	static constexpr int kScenesMax = 32;
	struct Snap {
		sfx::ReverbSet reverb;
		sfx::EchoSet echo;
		float insMix[kChannelsMax] = {};
		/// (v1 coherence) The four buses' TYPE and settings beyond A's reverb and
		/// B's echo (C and D first of all). `hasMore` false (a scene kept
		/// before, read from a patch): the buses stay as they are, as before.
		sfx::BusMore more[sfx::kBusCount];
		bool hasMore = false;
	};
	Snap s[kScenesMax];
	bool has[kScenesMax] = {};

	void clear() {
		for (int i = 0; i < kScenesMax; i++) {
			s[i] = Snap();
			has[i] = false;
		}
	}
	static bool valid(int n) { return n >= 0 && n < kScenesMax; }
	static void take(const Fx& fx, Snap& out) {
		if (fx.reverb)
			out.reverb = *fx.reverb;
		if (fx.echo)
			out.echo = *fx.echo;
		for (int c = 0; c < fx.channels && c < kChannelsMax; c++)
			out.insMix[c] = fx.ins[c] ? fx.ins[c]->mix : 1.f;
		out.hasMore = false;
		for (int b = 0; b < sfx::kBusCount; b++)
			if (fx.bus[b].m) {
				out.more[b] = *fx.bus[b].m;
				out.hasMore = true;
			}
	}
	/// The rack scene went from `from` to `to` (-1 = none). True: Core's
	/// settings were given back from `to`.
	bool change(int from, int to, const Fx& fx) {
		if (from == to)
			return false;
		if (valid(from)) {
			take(fx, s[from]);
			has[from] = true;
		}
		if (!valid(to) || !has[to])
			return false;
		const Snap& b = s[to];
		if (fx.reverb)
			*fx.reverb = b.reverb;
		if (fx.echo)
			*fx.echo = b.echo;
		for (int c = 0; c < fx.channels && c < kChannelsMax; c++)
			if (fx.ins[c])
				fx.ins[c]->mix = b.insMix[c];
		if (b.hasMore)  // (v1 coherence) C and D (and the TYPE of each bus) as the scene kept them
			for (int k = 0; k < sfx::kBusCount; k++)
				if (fx.bus[k].m)
					*fx.bus[k].m = b.more[k];
		return true;
	}
};

}  // namespace corefx
}  // namespace core
