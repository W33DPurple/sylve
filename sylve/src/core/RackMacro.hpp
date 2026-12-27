#pragma once
// (2026-11-05) wave 3: RACK MACROS. Pure C++17, no Rack dependency
// (tests/test_rackmix.cpp).
//
// Eight macros of the whole rack, on the Session page: Device pressed again
// from the rack view (machine > RACK > MACRO) = the RACK MACRO page, the eight
// encoders are the eight macros (0..100 %). Each macro drives up to eight
// controls of any machines ("TENSION" closes RACINE's filter, shortens the
// hats of FORET and opens BRUME's space).
//
// LEARN: a finger on a macro's encoder + Device = LEARN for that macro; go to
// any machine (its button), any page (Note, a tab of Device) and turn its
// controls: each one turned joins the macro, its range = how far it was
// turned (1 % a detent, Shift 0.2 %; the direction gives the direction, as the
// MOD gesture). The control itself does not move while it is learnt. Turned
// back to 0 % = it leaves the macro. Session (or Device on the RACK MACRO
// page, or Note) = learn off. Delete + a finger on a macro = its targets
// cleared. A macro held + User = its NAME (8 characters).
//
// A target is what an encoder of the machine turns, as the automation lanes
// see it (Instrument::autoTarget / autoRead / autoWrite: every PushRack
// machine has them), or a Rack param when it was learnt with the mouse
// (Core's menu: "Learn with the mouse", then touch a knob). The macro at v
// puts the target at base + depth * v (clamped 0..1); base is chosen when the
// target is learnt so that the control stays where it is at the macro's
// present value. Only a turn of the macro writes its targets: between two
// turns the hand (or a lane, or a scene) keeps the controls.
//
// Threading, as everywhere in Core: Core never calls into an instrument. It
// writes cells (one a target: module id, target, value, behind a sequence
// lock) in a MacroBus and bumps a generation; each Instrument reads the bus
// in its own process() (MacroReceiver: one atomic load a sample while
// nothing moves) and writes its own targets. LEARN goes the other way: the
// focused instrument posts the turns it swallowed (MacroLearnTurn) and Core
// takes them. Nothing here allocates.
#include "Quantum.hpp"
#include "../push/Push1.hpp"
#include "SpscQueue.hpp"
#include "Undo.hpp"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {

constexpr int kRackMacros = 8;
constexpr int kMacroTargets = 8;
constexpr int kMacroCells = kRackMacros * kMacroTargets;
constexpr float kMacroStep = 0.01f;   // a detent of a macro, and of LEARN's range
constexpr float kMacroFine = 0.002f;  // with Shift
constexpr int kMacroNameLen = 8;

/// How a target is written.
enum MacroKind : uint8_t {
	MK_AUTO = 0,   // Instrument::autoWrite(target): what the Push's encoders turn
	MK_PARAM = 1,  // Instrument::setParamNorm(target): a Rack param (learnt with the mouse)
};
/// (2026-11-13, r1) On the bus only, or'ed into the kind: the target was
/// learnt before 13/11 (a patch of before: "range" absent), its value is over
/// the range its control had then. A machine whose stepped control grew since
/// (RACINE FAMILY, FORET VOICE, BRUME ENGINE) maps it back
/// (Instrument::macroOldMax): the macro gives the same sound as before.
constexpr uint8_t MK_OLD_RANGE = 0x40;
constexpr uint8_t kMacroKindMask = 0x3F;

inline float macroClamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
/// (2026-11-13, r1) The soft takeover's resorbing difference: the macro's
/// target at `v`, which was `v0` when the control was at `n0`; `e0` / `e1` the
/// target at the macro's ends. The control goes from n0 to the end the macro
/// goes towards, in step with it: no jump, the whole travel.
inline float macroResorb(float v, float v0, float n0, float e0, float e1) {
	if (v == v0)
		return n0;
	// the end in the direction the target moves
	float end = v > v0 ? (e1 > e0 ? e1 : e0) : (e1 > e0 ? e0 : e1);
	float span = end - v0;
	if (std::fabs(span) < 1e-9f || (span > 0.f) != (v > v0))
		return n0;
	float t = (v - v0) / span;
	t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
	return n0 + t * (end - n0);
}
/// (2026-11-13, r1) `v` (0..1 over lo..oldMax, a range before 13/11) as 0..1
/// over lo..newMax: the same value of the control.
inline float macroOldNorm(float v, float lo, float oldMax, float newMax) {
	if (newMax <= lo || oldMax <= lo)
		return v;
	return macroClamp01((oldMax - lo) * macroClamp01(v) / (newMax - lo));
}

struct MacroTarget {
	int64_t module = -1;  // the Instrument's module id
	int32_t target = -1;  // its autoTarget id (MK_AUTO) or Rack param id (MK_PARAM)
	uint8_t kind = MK_AUTO;
	float base = 0.f;     // the value at macro 0 %
	float depth = 0.f;    // -1..+1: the travel from 0 % to 100 %
	char who[kMacroNameLen + 1] = {};  // the machine ("RACINE")
	char name[17] = {};                // the control ("CUTOFF")
	uint8_t range = 1;  // (2026-11-13, r1) 1 = learnt over today's ranges; 0 = before 13/11 (MK_OLD_RANGE)
	/// (2026-11-14, r2 B3) The maximum of the control (a stepped Rack param,
	/// its range from 0) when it was learnt; < 0 = unknown or not stepped. A
	/// later version whose control grew maps the value back over it
	/// (Instrument::macroMaxValue): the macro keeps its sound. Saved as "max".
	float lmax = -1.f;
	/// What the bus carries of it: only for a target over the ranges of today.
	float busMax() const { return range ? lmax : -1.f; }

	bool used() const { return module >= 0 && target >= 0; }
	/// The kind as the bus carries it.
	uint8_t busKind() const { return static_cast<uint8_t>(kind | (range ? 0u : MK_OLD_RANGE)); }
	/// The target's value (0..1) with the macro at `v`.
	float at(float v) const { return macroClamp01(base + depth * v); }
	bool same(int64_t m, int t, int k) const { return module == m && target == t && kind == k; }
};

struct Macro {
	char name[kMacroNameLen + 1] = {};  // "" = "MACRO n"
	float value = 0.f;                  // 0..1
	MacroTarget t[kMacroTargets];

	int count() const {
		int n = 0;
		for (const MacroTarget& x : t)
			n += x.used() ? 1 : 0;
		return n;
	}
};

/// The eight macros: plain data, in Core's Undo (the RACK MACRO page).
struct MacroSet {
	Macro m[kRackMacros];

	enum Learn { L_NONE = 0, L_ADDED, L_MOVED, L_REMOVED, L_FULL };

	static bool valid(int macro) { return macro >= 0 && macro < kRackMacros; }
	bool any() const {
		for (const Macro& x : m)
			if (x.count() > 0)
				return true;
		return false;
	}
	/// "TENSION", or "MACRO 3" when it has no name.
	void label(int macro, char* out, size_t size) const {
		if (!valid(macro)) {
			std::snprintf(out, size, "-");
			return;
		}
		if (m[macro].name[0])
			std::snprintf(out, size, "%s", m[macro].name);
		else
			std::snprintf(out, size, "MACRO %d", macro + 1);
	}
	/// A turn of macro `macro`: its value moves. True = it moved (its targets
	/// are to be written).
	bool turn(int macro, int delta, bool fine) {
		if (!valid(macro) || delta == 0)
			return false;
		float was = m[macro].value;
		m[macro].value = macroClamp01(was + static_cast<float>(delta) * (fine ? kMacroFine : kMacroStep));
		return m[macro].value != was;
	}
	bool setValue(int macro, float v) {
		if (!valid(macro))
			return false;
		float was = m[macro].value;
		m[macro].value = macroClamp01(v);
		return m[macro].value != was;
	}
	/// LEARN: control (`module`, `target`, `kind`) of machine `who`, named
	/// `name`, at `now` (0..1), turned by `delta` detents. A new one joins the
	/// macro; one already there gets a longer or shorter range; back to 0 %
	/// it leaves. `index` = its place in the macro (-1 = none).
	int learn(int macro, int64_t module, int target, int kind, float now, int delta, bool fine, const char* who,
	          const char* name, int* index = nullptr, float max = -1.f) {
		if (index)
			*index = -1;
		if (!valid(macro) || module < 0 || target < 0 || delta == 0)
			return L_NONE;
		Macro& mc = m[macro];
		int at = -1;
		for (int i = 0; i < kMacroTargets && at < 0; i++)
			if (mc.t[i].same(module, target, kind))
				at = i;
		int result = L_MOVED;
		if (at < 0) {
			for (int i = 0; i < kMacroTargets && at < 0; i++)
				if (!mc.t[i].used())
					at = i;
			if (at < 0)
				return L_FULL;
			MacroTarget fresh;
			fresh.module = module;
			fresh.target = target;
			fresh.kind = static_cast<uint8_t>(kind);
			fresh.lmax = max;  // (2026-11-14, r2 B3)
			std::snprintf(fresh.who, sizeof(fresh.who), "%s", who ? who : "");
			std::snprintf(fresh.name, sizeof(fresh.name), "%s", name ? name : "");
			mc.t[at] = fresh;
			result = L_ADDED;
		}
		MacroTarget& t = mc.t[at];
		float d = t.depth + static_cast<float>(delta) * (fine ? kMacroFine : kMacroStep);
		d = d < -1.f ? -1.f : (d > 1.f ? 1.f : d);
		// Back to 0 % (or across it): the target leaves the macro.
		if (result == L_MOVED && (std::fabs(d) < 1e-4f || (t.depth > 0.f) != (d > 0.f))) {
			t = MacroTarget();
			return L_REMOVED;
		}
		t.depth = d;
		// The control stays where it is at the macro's present value.
		t.base = macroClamp01(now) - d * mc.value;
		if (index)
			*index = at;
		return result;
	}
	/// With the mouse: (module, param) joins at `depth` (its control stays
	/// where it is at the macro's present value). Same answers as learn().
	int add(int macro, int64_t module, int target, int kind, float now, float depth, const char* who, const char* name,
	        float max = -1.f) {
		if (!valid(macro) || module < 0 || target < 0)
			return L_NONE;
		Macro& mc = m[macro];
		for (MacroTarget& t : mc.t)
			if (t.same(module, target, kind)) {
				setDepth(macro, static_cast<int>(&t - mc.t), depth, now);
				return L_MOVED;
			}
		for (MacroTarget& t : mc.t)
			if (!t.used()) {
				t = MacroTarget();
				t.module = module;
				t.target = target;
				t.kind = static_cast<uint8_t>(kind);
				t.lmax = max;  // (2026-11-14, r2 B3)
				std::snprintf(t.who, sizeof(t.who), "%s", who ? who : "");
				std::snprintf(t.name, sizeof(t.name), "%s", name ? name : "");
				setDepth(macro, static_cast<int>(&t - mc.t), depth, now);
				return L_ADDED;
			}
		return L_FULL;
	}
	/// The range of target `i`, the control staying at `now` for the present value.
	void setDepth(int macro, int i, float depth, float now) {
		if (!valid(macro) || i < 0 || i >= kMacroTargets || !m[macro].t[i].used())
			return;
		MacroTarget& t = m[macro].t[i];
		t.depth = depth < -1.f ? -1.f : (depth > 1.f ? 1.f : depth);
		t.base = macroClamp01(now) - t.depth * m[macro].value;
	}
	bool remove(int macro, int i) {
		if (!valid(macro) || i < 0 || i >= kMacroTargets || !m[macro].t[i].used())
			return false;
		m[macro].t[i] = MacroTarget();
		return true;
	}
	/// Every target of the macro gone (its name and value stay).
	bool clear(int macro) {
		if (!valid(macro) || m[macro].count() == 0)
			return false;
		for (MacroTarget& t : m[macro].t)
			t = MacroTarget();
		return true;
	}
	void rename(int macro, const char* name) {
		if (!valid(macro))
			return;
		char buf[kMacroNameLen + 1];
		std::snprintf(buf, sizeof(buf), "%s", name ? name : "");
		// a last letter of several bytes cut in two: out (the patch would lose the whole name)
		const int bytes = static_cast<int>(std::strlen(buf));
		int lead = bytes - 1;
		while (lead > 0 && (static_cast<unsigned char>(buf[lead]) & 0xC0) == 0x80)
			lead--;
		if (lead >= 0) {
			const unsigned char c = static_cast<unsigned char>(buf[lead]);
			if (bytes - lead < (c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1))
				buf[lead] = 0;
		}
		// trailing spaces dropped
		for (int k = static_cast<int>(std::strlen(buf)) - 1; k >= 0 && buf[k] == ' '; k--)
			buf[k] = 0;
		std::snprintf(m[macro].name, sizeof(m[macro].name), "%s", buf);
	}
	/// "RACINE CUTOFF +40%" (the target's line in the list).
	static void targetText(const MacroTarget& t, char* out, size_t size) {
		if (!t.used()) {
			std::snprintf(out, size, "-");
			return;
		}
		int pct = static_cast<int>(std::lround(t.depth * 100.f));
		std::snprintf(out, size, "%s %s %+d%%", t.who, t.name[0] ? t.name : "?", pct);
	}
	/// "37%" (the macro's value on the display).
	static void valueText(float v, char* out, size_t size) {
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(macroClamp01(v) * 100.f)));
	}
};

// --- the bus: Core -> instruments, and LEARN back ------------------------------------
struct MacroCell {
	qt::Timed<uint32_t> seq{0};  // odd while Core writes it
	qt::Timed<int64_t> module{-1};
	qt::Timed<int32_t> target{-1};
	qt::Timed<uint8_t> kind{MK_AUTO};
	qt::Timed<float> value{0.f};
	// (2026-11-13, r1) The target's values with the macro at 0 % and 100 %
	// (the soft takeover resorbs towards them); < 0 = unknown (0 and 1).
	qt::Timed<float> at0{-1.f};
	qt::Timed<float> at1{-1.f};
	// (2026-11-14, r2 B3) The maximum of the control when it was learnt (< 0 = unknown).
	qt::Timed<float> lmax{-1.f};
	// (corrmod) The target's value before this write (the macro where it was); < 0 = unknown.
	qt::Timed<float> was{-1.f};
	};

/// A turn the focused instrument swallowed while a macro learns.
struct MacroLearnTurn {
	int64_t module = -1;
	int32_t target = -1;  // -1: that encoder turns nothing a macro can take
	uint8_t kind = MK_AUTO;
	uint8_t fine = 0;
	int16_t delta = 0;
	float now = 0.f;      // the target's value (0..1)
	float max = -1.f;     // (2026-11-14, r2 B3) the maximum of a stepped Rack param, < 0 = none
	char who[kMacroNameLen + 1] = {};
	char name[17] = {};
};

struct MacroBus {
	MacroCell cell[kMacroCells];
	qt::Timed<uint32_t> generation{0};
	/// The macro that learns (Core writes it), -1 = none.
	std::atomic<int> learning{-1};
	/// (2026-11-13, r1) The soft takeover after a scene (MacroReceiver): on
	/// for a new Push Core; Push Core's patch says it ("softTakeover"), absent
	/// (a patch of before) = off: the control jumps to the macro, as before.
	std::atomic<bool> soft{true};

	/// Core: cell `c` = target (module, target, kind) at `value`. module < 0 = empty.
	void write(int c, int64_t module, int target, int kind, float value, float at0 = -1.f, float at1 = -1.f, float lmax = -1.f,
	           float was = -1.f) {
		if (c < 0 || c >= kMacroCells)
			return;
		MacroCell& x = cell[c];
		if (was < 0.f && x.module.load(std::memory_order_relaxed) == module && x.target.load(std::memory_order_relaxed) == target
		    && x.kind.load(std::memory_order_relaxed) == static_cast<uint8_t>(kind))
			was = x.value.load(std::memory_order_relaxed);  // (corrmod) what this cell said last
		uint32_t s = x.seq.load(std::memory_order_relaxed);
		x.seq.store(s + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		x.module.store(module, std::memory_order_relaxed);
		x.target.store(target, std::memory_order_relaxed);
		x.kind.store(static_cast<uint8_t>(kind), std::memory_order_relaxed);
		x.value.store(value, std::memory_order_relaxed);
		x.at0.store(at0, std::memory_order_relaxed);
		x.at1.store(at1, std::memory_order_relaxed);
		x.lmax.store(lmax, std::memory_order_relaxed);
		x.was.store(was, std::memory_order_relaxed);
		x.seq.store(s + 2, std::memory_order_release);
		generation.fetch_add(1, std::memory_order_release);
	}
	/// Core: every target of `macro` written at the macro's value. (corrmod) `from`: where the
	/// macro was before the turn (< 0 = not a turn).
	void writeMacro(const MacroSet& set, int macro, float from = -1.f) {
		if (!MacroSet::valid(macro))
			return;
		const Macro& mc = set.m[macro];
		for (int i = 0; i < kMacroTargets; i++) {
			const MacroTarget& t = mc.t[i];
			if (t.used())
				write(macro * kMacroTargets + i, t.module, t.target, t.busKind(), t.at(mc.value), t.at(0.f), t.at(1.f), t.busMax(),
				      from < 0.f ? -1.f : t.at(from));
		}
	}

	/// An instrument while a macro learns (only the focused one gets encoders;
	/// a second one at the same instant is dropped, never blocks).
	bool post(const MacroLearnTurn& t) {
		if (busy_.test_and_set(std::memory_order_acquire))
			return false;
		bool ok = turns_.push(t);
		busy_.clear(std::memory_order_release);
		return ok;
	}
	/// Core: the turns posted since.
	bool take(MacroLearnTurn& t) { return turns_.pop(t); }

	/// The one of the plugin.
	static MacroBus& get() {
		static MacroBus b;
		return b;
	}

private:
	SpscQueue<MacroLearnTurn, 64> turns_;
	std::atomic_flag busy_ = ATOMIC_FLAG_INIT;
};

/// The instrument side (one per Instrument): at every sample, the cells that
/// changed and are this module's are written with `write(kind, target, value)`.
struct MacroReceiver {
	uint32_t seen = 0;
	uint32_t cellSeen[kMacroCells] = {};

	// (2026-11-12, final) SOFT TAKEOVER. A scene of the machine recalled (its
	// own, or the rack's) puts its controls elsewhere than the macros left
	// them: rebase() says so, and at the next turn of a macro each of its
	// targets here starts from where its control is now (the difference is
	// kept and the turns move it from there), instead of jumping to the
	// macro's value. Nothing changes until a scene is recalled.
	// (2026-11-13, r1) The difference is no longer kept for ever (the macro
	// could not reach its ends any more): it resorbs as the macro goes towards
	// an end. From where the control was (n0, the macro's target then at v0),
	// the control reaches the target's value at that end with the macro, and
	// from there on follows it as before (MacroBus::soft off: no takeover).
	// (corrmod) The same as soon as the control is no longer where the macro left it: the
	// hand, a lane that ended, another macro, a GEN moved it. `out` / `got`: what the macro
	// wrote last and what the control read just after (a switch rounds it); before any
	// write (a patch opened), where the macro was before its turn says it.
	static constexpr float kMovedElsewhere = 5e-4f;
	bool known[kMacroCells] = {};
	float outWas[kMacroCells] = {};
	float got[kMacroCells] = {};
	bool rebasing[kMacroCells] = {};
	bool taking[kMacroCells] = {};
	float v0[kMacroCells] = {};
	float n0[kMacroCells] = {};
	int64_t cellModule[kMacroCells];
	int32_t cellTarget[kMacroCells];
	MacroReceiver() {
		for (int c = 0; c < kMacroCells; c++) {
			cellModule[c] = -1;
			cellTarget[c] = -1;
		}
	}
	/// A scene was recalled on this machine: the next write of every cell takes over.
	void rebase() {
		for (bool& b : rebasing)
			b = true;
	}

	template <typename F>
	void take(int64_t self, MacroBus& bus, F&& write) {
		take(self, bus, write, [](int, int) { return -1.f; });
	}
	/// The same, `read(kind, target)` giving the control's value now (0..1;
	/// < 0 = unknown: no takeover) for the soft takeover.
	template <typename F, typename R>
	void take(int64_t self, MacroBus& bus, F&& write, R&& read) {
		take(self, bus, write, read, [](int, int, float v) { return v; });
	}
	/// (2026-11-13, r1) The same, `map(kind, target, value)` turning the value
	/// of a target learnt before 13/11 (MK_OLD_RANGE) into today's range, before
	/// the soft takeover. `write` and `read` get the kind without the flag.
	template <typename F, typename R, typename M>
	void take(int64_t self, MacroBus& bus, F&& write, R&& read, M&& map) {
		take(self, bus, write, read, map, [](int, int, float v, float) { return v; });
	}
	/// (2026-11-14, r2 B3) The same, `mapMax(kind, target, value, lmax)` turning
	/// the value of a target learnt over a control whose maximum was `lmax`
	/// (> 0) into its range now, before the soft takeover.
	template <typename F, typename R, typename M, typename X>
	void take(int64_t self, MacroBus& bus, F&& write, R&& read, M&& map, X&& mapMax) {
		take(self, bus, write, read, map, mapMax, [](int, int) { return false; });
	}
	/// (corrmod) The same, `lane(kind, target)`: a lane of automation plays this control now:
	/// it moves by itself, that is no hand to take over from.
	template <typename F, typename R, typename M, typename X, typename L>
	void take(int64_t self, MacroBus& bus, F&& write, R&& read, M&& map, X&& mapMax, L&& lane) {
		uint32_t g = bus.generation.load(std::memory_order_acquire);
		if (g == seen)
			return;
		bool clean = true;
		for (int c = 0; c < kMacroCells; c++) {
			MacroCell& x = bus.cell[c];
			uint32_t s1 = x.seq.load(std::memory_order_acquire);
			if (s1 == cellSeen[c])
				continue;
			if (s1 & 1u) {
				clean = false;  // being written: again at the next sample
				continue;
			}
			int64_t module = x.module.load(std::memory_order_relaxed);
			int target = x.target.load(std::memory_order_relaxed);
			int busKind = x.kind.load(std::memory_order_relaxed);
			float value = x.value.load(std::memory_order_relaxed);
			float e0 = x.at0.load(std::memory_order_relaxed);
			float e1 = x.at1.load(std::memory_order_relaxed);
			float lmax = x.lmax.load(std::memory_order_relaxed);
			float was = x.was.load(std::memory_order_relaxed);
			std::atomic_thread_fence(std::memory_order_acquire);
			if (x.seq.load(std::memory_order_relaxed) != s1) {
				clean = false;
				continue;
			}
			cellSeen[c] = s1;
			if (module == self && target >= 0) {
				int kind = busKind & kMacroKindMask;
				if (e0 < 0.f || e1 < 0.f) {
					e0 = 0.f;
					e1 = 1.f;
				}
				if (busKind & MK_OLD_RANGE) {
					value = macroClamp01(map(kind, target, value));
					e0 = macroClamp01(map(kind, target, e0));
					e1 = macroClamp01(map(kind, target, e1));
					was = was < 0.f ? was : macroClamp01(map(kind, target, was));
					}
					else if (lmax > 0.f) {  // (2026-11-14, r2 B3)
					value = macroClamp01(mapMax(kind, target, value, lmax));
					e0 = macroClamp01(mapMax(kind, target, e0, lmax));
					e1 = macroClamp01(mapMax(kind, target, e1, lmax));
					was = was < 0.f ? was : macroClamp01(mapMax(kind, target, was, lmax));
					}
				// (2026-11-12, final) Another target in this cell: no difference kept.
				if (cellModule[c] != module || cellTarget[c] != target) {
					cellModule[c] = module;
					cellTarget[c] = target;
					taking[c] = false;
					known[c] = false;
				}
				const bool soft = bus.soft.load(std::memory_order_relaxed);
				const float now = soft ? read(kind, target) : -1.f;
				if (rebasing[c]) {
					rebasing[c] = false;
					taking[c] = now >= 0.f && std::fabs(now - value) > 1e-6f;
					v0[c] = value;
					n0[c] = now;
				}
				else if (now >= 0.f && was >= 0.f && std::fabs(now - was) <= kMovedElsewhere)
					taking[c] = false;  // where the macro had it (learnt again since): its own value
				else if (now >= 0.f && !lane(kind, target)
				         && (known[c] ? std::fabs(now - got[c]) > kMovedElsewhere && std::fabs(now - outWas[c]) > kMovedElsewhere : was >= 0.f)) {
					taking[c] = std::fabs(now - value) > 1e-6f;
					v0[c] = was >= 0.f ? was : value;
					n0[c] = now;
				}
				float out = value;
				if (taking[c]) {
					out = macroResorb(value, v0[c], n0[c], e0, e1);
					if (std::fabs(out - value) <= 1e-6f)
						taking[c] = false;  // met: the macro's own value from here on
				}
				write(kind, target, macroClamp01(out));
				if (soft) {
					known[c] = true;
					outWas[c] = macroClamp01(out);
					got[c] = read(kind, target);
				}
				else
					known[c] = false;
			}
		}
		if (clean)
			seen = g;
	}
};

// --- (2026-11-12, final) the macros in the rack scenes --------------------------------
/// The values of the eight macros in each rack scene, as AUTO STORE does for
/// a machine: the scene left keeps the values it had, the scene launched
/// gives back the ones it kept (none kept: the values stay). Only the values
/// move, the targets are not written (the machines' scenes put their controls
/// back; MacroReceiver::rebase takes over softly at the next turn).
struct SceneMacros {
	static constexpr int kScenesMax = 32;
	float v[kScenesMax][kRackMacros] = {};
	bool has[kScenesMax] = {};

	void clear() { *this = SceneMacros(); }
	static bool valid(int s) { return s >= 0 && s < kScenesMax; }
	/// The rack scene went from `from` to `to` (-1 = none). True: `set`'s values moved.
	bool change(int from, int to, MacroSet& set) {
		if (from == to)
			return false;
		if (valid(from)) {
			for (int n = 0; n < kRackMacros; n++)
				v[from][n] = set.m[n].value;
			has[from] = true;
		}
		if (!valid(to) || !has[to])
			return false;
		bool moved = false;
		for (int n = 0; n < kRackMacros; n++)
			moved = set.setValue(n, v[to][n]) || moved;
		return moved;
	}
};

// --- what the Session page asks of the macros (the gestures, Rack-free) ------------
/// UI thread -> Core's audio thread (Core's menu).
struct MacroAsk {
	enum Op : uint8_t { NONE, VALUE, REMOVE, CLEAR, DEPTH, RENAME, ADD, LEARN_MOUSE, LEARN_OFF };
	uint8_t op = NONE;
	int8_t macro = -1;
	int8_t index = -1;
	float v = 0.f;
	int64_t module = -1;
	int32_t target = -1;
	uint8_t kind = MK_PARAM;  // ADD: MK_AUTO, a setting of the machine's table
	char who[kMacroNameLen + 1] = {};
	char name[17] = {};
};

/// Core's RACK MACRO page: the macros, their Undo, LEARN, what the display
/// says. Core owns one and calls it from its audio thread.
struct MacroPage {
	MacroSet set;
	UndoStack<MacroSet> undo;
	MacroSet live;        // the state now during an Undo (never on the stack)
	int learning = -1;    // the macro that learns, -1 = none
	int lastLearnt = -1;  // its target turned last (line 4 says it)
	char said[72] = {};   // what the last gesture says (Core shows it)

	/// Encoder `n` of the page turned: the macro moves, its targets follow.
	bool turn(int n, int delta, bool fine, MacroBus& bus) {
		if (!MacroSet::valid(n))
			return false;
		char name[16];
		set.label(n, name, sizeof(name));
		if (MacroSet* s = undo.keepGesture(n, "%s", name))
			*s = set;
		const float from = set.m[n].value;
		if (!set.turn(n, delta, fine))
			return false;
		bus.writeMacro(set, n, from);
		return true;
	}
	/// LEARN on (`n`) or off (-1).
	void learn(int n, MacroBus& bus) {
		learning = MacroSet::valid(n) ? n : -1;
		lastLearnt = -1;
		bus.learning.store(learning, std::memory_order_relaxed);
	}
	/// A turn the focused machine swallowed. False: nothing learns.
	bool take(const MacroLearnTurn& t) {
		if (learning < 0)
			return false;
		char name[16];
		set.label(learning, name, sizeof(name));
		if (t.target < 0) {
			std::snprintf(said, sizeof(said), "%s: %s, that encoder turns nothing a macro can take", name, t.who);
			return true;
		}
		// One entry of Undo a target learnt (its turns grouped).
		int gesture = 100 + learning * 9973
		            + static_cast<int>((static_cast<uint64_t>(t.module) * 131u + static_cast<uint64_t>(t.target)) % 9973u);
		if (MacroSet* s = undo.keepGesture(gesture, "%s learn", name))
			*s = set;
		int at = -1;
		int r = set.learn(learning, t.module, t.target, t.kind, t.now, t.delta, t.fine != 0, t.who, t.name, &at, t.max);
		char line[48] = "";
		if (at >= 0)
			MacroSet::targetText(set.m[learning].t[at], line, sizeof(line));
		switch (r) {
			case MacroSet::L_ADDED: std::snprintf(said, sizeof(said), "%s > %s", name, line); break;
			case MacroSet::L_MOVED: std::snprintf(said, sizeof(said), "%s > %s", name, line); break;
			case MacroSet::L_REMOVED: std::snprintf(said, sizeof(said), "%s: %s %s left it (0%%)", name, t.who, t.name); break;
			case MacroSet::L_FULL: std::snprintf(said, sizeof(said), "%s: full (8 controls)   Delete + its finger = clear", name); break;
			default: break;
		}
		lastLearnt = at;
		return true;
	}
	/// (lot2012 core2) DICE: every macro that drives something to a value drawn
	/// (5..95 %), one entry of Undo; the empty ones stay. Returns how many moved.
	int dice(uint32_t& seed, MacroBus& bus) {
		int used = 0;
		for (int n = 0; n < kRackMacros; n++)
			used += set.m[n].count() > 0 ? 1 : 0;
		if (used == 0) {
			std::snprintf(said, sizeof(said), "DICE: no macro drives anything   (finger on a macro + Device = LEARN)");
			return 0;
		}
		if (MacroSet* s = undo.keep("DICE macros"))
			*s = set;
		int moved = 0;
		for (int n = 0; n < kRackMacros; n++) {
			if (set.m[n].count() == 0)
				continue;
			seed ^= seed << 13;
			seed ^= seed >> 17;
			seed ^= seed << 5;
			const float v = 0.05f + 0.9f * static_cast<float>(seed % 1001u) / 1000.f;
			moved += set.setValue(n, v) ? 1 : 0;
		}
		writeAll(bus);
		std::snprintf(said, sizeof(said), "DICE: %d macro%s drawn   Undo = back", used, used == 1 ? "" : "s");
		return moved;
	}
	/// Every cell of the bus = the macros as they are (after an Undo, a load).
	void writeAll(MacroBus& bus) {
		for (int n = 0; n < kRackMacros; n++)
			for (int i = 0; i < kMacroTargets; i++) {
				const MacroTarget& t = set.m[n].t[i];
				int c = n * kMacroTargets + i;
				if (t.used())
					bus.write(c, t.module, t.target, t.busKind(), t.at(set.m[n].value), t.at(0.f), t.at(1.f), t.busMax());
				else if (bus.cell[c].module.load(std::memory_order_relaxed) >= 0)
					bus.write(c, -1, -1, MK_AUTO, 0.f);
			}
	}
	/// Undo (Shift = redo) of the page: the macros as they were, their targets written.
	bool undoPress(bool redo, MacroBus& bus) {
		live = set;
		bool ok = redo ? undo.redo(live, said, sizeof(said)) : undo.undo(live, said, sizeof(said));
		if (ok) {
			set = live;
			writeAll(bus);
		}
		return ok;
	}
	/// Delete + a finger on macro `n`: its targets cleared.
	bool clear(int n, MacroBus& bus) {
		char name[16];
		set.label(n, name, sizeof(name));
		if (!MacroSet::valid(n) || set.m[n].count() == 0) {
			std::snprintf(said, sizeof(said), "%s: nothing to clear", name);
			return false;
		}
		if (MacroSet* s = undo.keep("%s cleared", name))
			*s = set;
		set.clear(n);
		writeAll(bus);
		std::snprintf(said, sizeof(said), "%s: its controls cleared   (Undo = back)", name);
		return true;
	}
	void rename(int n, const char* text) {
		char name[16];
		set.label(n, name, sizeof(name));
		if (MacroSet* s = undo.keep("%s name", name))
			*s = set;
		set.rename(n, text);
		set.label(n, name, sizeof(name));
		std::snprintf(said, sizeof(said), "MACRO %d: %s", n + 1, name);
	}
	/// What the Rack menu asks (Core's audio thread).
	void apply(const MacroAsk& a, MacroBus& bus) {
		int n = a.macro;
		if (!MacroSet::valid(n))
			return;
		char name[16];
		set.label(n, name, sizeof(name));
		switch (a.op) {
			case MacroAsk::VALUE: {
				const float from = set.m[n].value;
				if (MacroSet* s = undo.keep("%s", name))
					*s = set;
				set.setValue(n, a.v);
				bus.writeMacro(set, n, from);
				break;
			}
			case MacroAsk::REMOVE:
				if (MacroSet* s = undo.keep("%s remove", name))
					*s = set;
				set.remove(n, a.index);
				writeAll(bus);
				break;
			case MacroAsk::CLEAR: clear(n, bus); break;
			case MacroAsk::DEPTH: {
				if (a.index < 0 || a.index >= kMacroTargets || !set.m[n].t[a.index].used())
					break;
				// a drag of the dose is one entry (its number is past those of take())
				if (MacroSet* s = undo.keepGesture(100000 + n * kMacroTargets + a.index, "%s range", name))
					*s = set;
				MacroTarget& t = set.m[n].t[a.index];
				set.setDepth(n, a.index, a.v, t.at(set.m[n].value));
				break;
			}
			case MacroAsk::RENAME: rename(n, a.name); break;
			case MacroAsk::ADD: {
				if (MacroSet* s = undo.keep("%s learn", name))
					*s = set;
				int r = set.add(n, a.module, a.target, a.kind, a.v, 0.5f, a.who, a.name);
				std::snprintf(said, sizeof(said), r == MacroSet::L_FULL ? "%s: full (8 controls)" : "%s > %s %s +50%%", name, a.who, a.name);
				break;
			}
			default: break;
		}
	}
	/// Line 4: the macro's controls, "TENSION: RACINE CUTOFF +40%, FORET 3:DECAY -20%".
	void listText(int n, char* out, size_t size) const {
		char name[16];
		set.label(n, name, sizeof(name));
		int at = std::snprintf(out, size, "%s:", name);
		int count = 0;
		for (const MacroTarget& t : set.m[n].t) {
			if (!t.used() || at < 0 || static_cast<size_t>(at) >= size)
				continue;
			char line[48];
			MacroSet::targetText(t, line, sizeof(line));
			at += std::snprintf(out + at, size - static_cast<size_t>(at), "%s %s", count ? "," : "", line);
			count++;
		}
		if (count == 0 && at >= 0 && static_cast<size_t>(at) < size)
			std::snprintf(out + at, size - static_cast<size_t>(at), " nothing yet   (a finger on it + Device = LEARN)");
	}
};

}  // namespace core
