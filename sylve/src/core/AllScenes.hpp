#pragma once
// (app, all scenes) ALL SCENES: while it is lit, a setting of the sound turned by the hand (an encoder of the
// Push, a knob of the XL, the mouse) goes into every filled scene of the machine, in the scene as stored.
//   - a knob: the same distance added in each scene, within its range (the scenes keep their differences);
//   - a list, a switch, an effect, an engine: the same place in each scene, with what it brought along;
//   - a setting that belongs to an engine or to an effect: the scenes that play that one only.
// Not the notes, the steps, the lengths, the mutes, the RATE, the chain, nor the version stored by hand
// (Select + scene): that one is the way back. The machine's own entry of Undo (before the turn) holds the
// scenes: one Undo takes the turn back everywhere.
// Only the hand: the sound is read right before and right after its event, on the audio thread
// (Instrument.cpp); a lane, a morph, a macro, an LFO never passes here.
// A machine gives: allKept (the sound before), allNow() (the sound now), allEach(f) (its filled scenes),
// allVisit(m) (its settings and their ranges), allScene(), allCapture(State&), allAt(kept, param).
#include "Insert.hpp"
#include "Undo.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

namespace core {

struct AllScenes {
	std::atomic<bool> on{false};  // off at each start, never saved
	/// The knob under the mouse: set by the window, read by the machine it belongs to.
	struct Mouse {
		std::atomic<int64_t> module{-1};
		std::atomic<int> param{-1};
		std::atomic<float> from{0.f};  // its value right before the press
		std::atomic<uint32_t> press{0};
		uint32_t seen = 0;  // that machine's audio thread, from here
		int wait = 0;
		float last = 0.f;
	} mouse;
	/// Shift + Select tapped alone (the thread of the machine the Push shows).
	bool tapArmed = false;
	double tapAt = 0.0;
	/// The turn under way, for the display.
	const void* turnOf = nullptr;
	int turn = -1;
	double turnAt = 0.0;
	float turned = 0.f;
	/// What the ends of the travel cut off each scene during the turn under way: turned back, the
	/// scenes find their differences again (32 scenes, the first four settings one encoder moves).
	struct Rest {
		const void* who = nullptr;
		unsigned serial = 0;
		int key = -1;
		float cut[32][4] = {};
	} rest;
	static AllScenes& get() {
		static AllScenes a;
		return a;
	}
	static bool lit() { return get().on.load(std::memory_order_relaxed); }
};

struct AllDone {
	int scenes = 0;       // that took it
	bool moved = false;   // a setting of the scenes moved
	bool choice = false;  // a list, a switch
	float by = 0.f;       // else how far, and its range
	float top = 1.f;
	char what[32] = "";   // the setting, as Undo names it
};

/// What Instrument.cpp calls, on the audio thread.
struct AllScenesMachine {
	virtual ~AllScenesMachine() = default;
	virtual void allOpen() = 0;                              // before the hand's event
	virtual AllDone allClose() = 0;                          // after it
	virtual void allKeep(int gesture, const char* what) = 0;  // an entry of Undo (the XL, the mouse: the machine keeps none)
	virtual void allKeepIdle() = 0;                          // nothing moved since: no entry
	virtual AllDone allKnob(int param, float was) = 0;       // a Rack param the mouse moved from `was`
};

/// The settings one after the other: `to` null = what moved; else into that scene.
template <class W, class N, class T>
struct AllMove {
	const W& was;
	const N& now;
	T* to = nullptr;
	bool choice = false, whole = false, hit = false;
	int moved = 0;
	float by = 0.f, top = 1.f;  // the first knob that moved
	int calls = 0, key = 0;     // which settings moved
	float still = 0.f;          // AllMark::still
	float* cut = nullptr;       // AllScenes::Rest, of the scene written
	int cuts = 0;

	/// One setting; `list`: the same place everywhere.
	template <class G>
	void set(G at, float lo, float hi, bool list = false) {
		const auto a = at(was);
		const auto b = at(now);
		calls++;
		if (!whole && (a == b || (!list && std::fabs(static_cast<float>(b) - static_cast<float>(a)) <= still * std::min(hi - lo, 1.f))))
			return;
		if (!to) {
			key = key * 31 + calls;
			if (!moved++)
				by = static_cast<float>(b) - static_cast<float>(a), top = hi;
			choice = choice || list;
			return;
		}
		hit = true;
		auto& x = at(*to);
		using V = std::decay_t<decltype(x)>;
		if (whole || list || choice)
			x = static_cast<V>(b);
		else {
			float* rest = cut && cuts < 4 ? cut + cuts : nullptr;
			const float want = static_cast<float>(x) + (rest ? *rest : 0.f) + (static_cast<float>(b) - static_cast<float>(a));
			const float f = within(want, lo, hi);
			x = std::is_floating_point<V>::value ? static_cast<V>(f) : static_cast<V>(std::lround(f));
			if (rest)
				*rest = want - static_cast<float>(x);
			cuts++;
		}
	}
	/// A setting that follows another one until it is turned (`eff`: what it plays at).
	template <class G, class E>
	void follow(G at, E eff, float lo, float hi) {
		if (!whole && at(was) == at(now))
			return;
		if (!to) {
			if (!moved++)
				by = eff(now) - eff(was), top = hi;
			return;
		}
		hit = true;
		at(*to) = whole || choice ? at(now) : within(eff(*to) + (eff(now) - eff(was)), lo, hi);
	}
	/// Bytes that go with a choice (a name).
	template <class G>
	void raw(G at) {
		if (to && (whole || (choice && std::memcmp(&at(was), &at(now), sizeof(at(now))) != 0)))
			std::memcpy(&at(*to), &at(now), sizeof(at(now)));
	}
	/// An engine or an effect, and the settings that are its own.
	template <class G, class E>
	void family(G fam, E each) {
		const auto b = fam(now);
		if (whole || fam(was) != b) {
			if (!to) {
				moved++;
				choice = true;
				return;
			}
			hit = true;
			if (!whole && fam(*to) == b)
				return;  // it plays that one already: its own settings stay
			fam(*to) = b;
			const bool w = whole;
			whole = true;
			each(*this);
			whole = w;
		}
		else if (!to || fam(*to) == b)
			each(*this);
	}
	static float within(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
};

/// The settings of an insert (`ins`: the InsertState in the sound).
template <class M, class G>
void allInsert(M& m, G ins) {
	const int fa = ins(m.now).fx, fb = ins(m.now).fx2;
	auto params = [ins](auto& q, int f) {
		if (f <= IFX_NONE || f >= IFX_COUNT)
			return;
		for (int k = 0; k < kInsertSpecs[f].count; k++) {
			const int n = kInsertSpecs[f].p[k].steps;
			q.set([=](auto& s) -> auto& { return ins(s).p[f][k]; }, 0.f, n > 0 ? n - 1.f : 1.f, n > 0);
		}
	};
	m.family([ins](auto& s) -> auto& { return ins(s).fx; }, [&](auto& q) {
		q.set([ins](auto& s) -> auto& { return ins(s).mix; }, 0.f, 1.f);
		params(q, fa);
	});
	m.family([ins](auto& s) -> auto& { return ins(s).fx2; }, [&](auto& q) {
		q.set([ins](auto& s) -> auto& { return ins(s).mix2; }, 0.f, 1.f);
		if (fb != fa)  // the same effect in both slots: one set of settings
			params(q, fb);
	});
	m.set([ins](auto& s) -> auto& { return ins(s).pos; }, 0.f, 1.f, true);
	m.set([ins](auto& s) -> auto& { return ins(s).drive; }, 0.f, 255.f, true);
	m.set([ins](auto& s) -> auto& { return ins(s).band; }, 0.f, band::kModes - 1.f, true);
	m.set([ins](auto& s) -> auto& { return ins(s).bandHz; }, 50.f, 16000.f);
	m.set([ins](auto& s) -> auto& { return ins(s).bandOct; }, 0.5f, 4.f);
	m.set([ins](auto& s) -> auto& { return ins(s).spare[0]; }, 0.f, 1.f, true);
}

/// "ALL 8 SCENES: Cutoff +12%" for the display (34 characters); false: nothing to say. `gesture`: what turns,
/// `stayed`: the machine changed something that is not in the scenes' sound.
/// `name`: over the encoder, for a machine whose Undo does not name it ("a control").
inline bool allText(char* out, size_t size, const AllDone& d, const void* who, int gesture, double now, bool stayed, const char* name = "") {
	AllScenes& a = AllScenes::get();
	if (a.turnOf != who || a.turn != gesture || now - a.turnAt > 1.0)
		a.turned = 0.f;
	a.turnOf = who, a.turn = gesture, a.turnAt = now;
	if (!d.moved)
		return stayed && std::snprintf(out, size, "ALL SCENES: not this setting") > 0;
	if (!d.scenes)
		return std::snprintf(out, size, "ALL SCENES: no scene to change") > 0;
	const char* s = d.scenes > 1 ? "S" : "";
	const char* what = std::strncmp(d.what, "a ", 2) == 0 && name[0] ? name : d.what;
	a.turned += d.by;
	if (d.choice)
		std::snprintf(out, size, "ALL %d SCENE%s: %.14s same", d.scenes, s, what);
	else if (d.top <= 2.f)
		std::snprintf(out, size, "ALL %d SCENE%s: %.13s %+d%%", d.scenes, s, what, static_cast<int>(std::lround(a.turned * 100.f)));
	else
		std::snprintf(out, size, "ALL %d SCENE%s: %.13s %+.4g", d.scenes, s, what, static_cast<double>(a.turned));
	return true;
}

/// What a surface keeps between allOpen() and allClose().
struct AllMark {
	int scene = -1;
	unsigned serial = 0, kept = 0;
	float still = 0.f;  // up to this share of its range a setting did not move (a machine that rounds what modulates it)
};

/// What moved since `s.allKept`, into the filled scenes.
template <class S>
AllDone allSpread(S& s) {
	auto&& now = s.allNow();
	using W = std::decay_t<decltype(s.allKept)>;
	using N = std::decay_t<decltype(now)>;
	AllMove<W, N, N> scan{s.allKept, now};
	scan.still = s.allMark.still;
	s.allVisit(scan);
	AllDone d;
	if (!scan.moved)
		return d;
	d.moved = true;
	d.choice = scan.choice;
	d.by = scan.by, d.top = scan.top;
	if (s.undo.serial == s.allMark.serial && s.undo.gesture < 0)  // the machine kept nothing: the scenes at least
		if (auto* e = s.undo.keep("ALL SCENES"))
			s.allCapture(*e);
	AllScenes::Rest& rest = AllScenes::get().rest;
	if (rest.who != &s || rest.serial != s.undo.serial || rest.key != scan.key) {
		rest = AllScenes::Rest();
		rest.who = &s, rest.serial = s.undo.serial, rest.key = scan.key;
	}
	int n = 0;
	s.allEach([&](auto& to) {
		AllMove<W, N, std::decay_t<decltype(to)>> w{s.allKept, now, &to};
		w.choice = scan.choice, w.still = scan.still;
		w.cut = n < 32 ? rest.cut[n] : nullptr;
		n++;
		s.allVisit(w);
		d.scenes += w.hit ? 1 : 0;
	});
	if (d.scenes > 0 && s.undo.count > 0) {  // "UNDO 3/16 : ALL Cutoff"
		char (&what)[32] = s.undo.entry[(s.undo.first + s.undo.count - 1) % s.undo.kLevels].what;
		std::snprintf(d.what, sizeof(d.what), "%s", std::strncmp(what, "ALL ", 4) == 0 ? what + 4 : what);
		std::snprintf(what, sizeof(what), "ALL %.27s", d.what);
	}
	return d;
}
template <class S>
void allOpen(S& s) {
	s.allTake();
	s.allMark.scene = s.allScene();
	s.allMark.serial = s.undo.serial;
}
template <class S>
AllDone allClose(S& s) {
	return s.allScene() == s.allMark.scene ? allSpread(s) : AllDone();  // another scene came in: not the hand's setting
}
template <class S>
void allKeep(S& s, int gesture, const char* what) {
	s.allMark.kept = s.undo.serial;
	if (auto* e = s.undo.keepGesture(gesture, "%s", what))
		s.allCapture(*e);
}
template <class S>
void allKeepIdle(S& s) {
	s.undo.dropIdle(s.allMark.kept, [&s](auto& st) { s.allCapture(st); });
}
template <class S>
AllDone allKnob(S& s, int param, float was) {
	allOpen(s);
	s.allMark.still = 0.f;  // only this one differs: the mouse moves it by as little as it likes
	float* k = s.allAt(param);
	if (!k)
		return AllDone();
	*k = was;
	return allSpread(s);
}
/// An event of the panel's editor (the mouse on a page): `on` = one that sets a value.
template <class S>
struct AllHand {
	S& s;
	bool on;
	AllHand(S& surface, bool sets) : s(surface), on(sets && AllScenes::lit()) {
		if (on)
			allOpen(s);
	}
	~AllHand() {
		if (on)
			allClose(s);
	}
	AllHand(const AllHand&) = delete;
	AllHand& operator=(const AllHand&) = delete;
};

}  // namespace core

/// In the module of a machine: `surface` holds what is above, `read` / `write` its panel both ways,
/// `base` its first param (control 0 of the surface).
#define ALL_SCENES_MODULE(surface, read, write, base) \
	void allOpen() override { read; core::allOpen(surface); } \
	core::AllDone allClose() override { read; core::AllDone d = core::allClose(surface); write; return d; } \
	void allKeep(int gesture, const char* what) override { read; core::allKeep(surface, gesture, what); } \
	void allKeepIdle() override { read; core::allKeepIdle(surface); } \
	core::AllDone allKnob(int param, float was) override { read; return core::allKnob(surface, param - (base), was); }
