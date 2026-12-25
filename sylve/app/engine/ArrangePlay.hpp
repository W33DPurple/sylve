#pragma once
// The arrangement played back, on the audio thread. Pure C++17: what it reads
// and moves goes through Port (app/engine/Arrangement.cpp: the rack;
// app/tests/arrange_check.cpp: a false one). Nothing allocated.
//
//   advance(tick)  at each tick, at once: params, tempo, macros land on it. A
//                  pattern or a scene that starts on a bar line is asked in the
//                  bar before ("on the bar"), the scene first, the patterns
//                  after: a block of a machine wins over the scene's.
//   observe()      the same tick a little later, once everybody has answered:
//                  a setting that is not where the arrangement left it was
//                  touched. It stays the hand's until resume().
#include "Timeline.hpp"
#include <atomic>
#include <memory>

namespace arr {

struct PlayLane {
	Kind kind = SCENE;
	int64_t id = -1;
	int machine = -1;  // its place among the Plan's machines
	std::vector<Ev> ev;
	std::atomic<bool> hand{false};  // read by the screen
	// the audio thread's
	bool said = false;       // `expect` holds
	float expect = 0.f;      // params: the value left there
	float before = kNone;    // params: what was there; Core may take a moment to answer
	int fresh = 0;           // looks since then
	float seen = kNone;      // SCENE, PATTERN: what played at the last look
	float asked = kNone;     // SCENE, PATTERN: the last one asked
	bool stepped() const { return kind == SCENE || kind == PATTERN; }
};

struct Port {
	virtual ~Port() = default;
	virtual float read(const PlayLane& l) = 0;  // kNone: not there
	virtual void set(const PlayLane& l, float v) = 0;
	virtual void askPattern(const PlayLane& l, float v, bool onBar) = 0;
	virtual void askScene(int n, bool onBar) = 0;
	virtual int waiting(const PlayLane& l) = 0;  // PATTERN: the one that waits, -1 none
	virtual bool chains(const PlayLane& l) = 0;  // the machine goes from pattern to pattern by itself
	virtual void plays(bool on) = 0;
	virtual void run() = 0;                      // the clock
};

struct Player {
	enum Mode { OFF, STARTING, ARMED, ON };
	static constexpr int kLeadScene = 30, kLeadPattern = 18, kLeadFree = 3;  // ticks

	std::unique_ptr<PlayLane[]>* lanes = nullptr;
	int count = 0;
	int32_t len = 0, loopA = 0, loopB = 0;
	bool loop = false;

	Mode mode = OFF;
	int32_t from = 0;      // where it starts
	int64_t base = 0;      // the clock's tick of the arrangement's 0
	int64_t last = -1;     // the last tick advanced
	int32_t jump = -1;     // goes there on the next bar line
	bool chase = false;    // everything said again on the next bar line
	bool sceneDone = false, patternDone = false, sceneAsked = false;  // for the bar line that comes
	int start = 0;         // STARTING: its steps
	int landed = 1000;       // ticks since a scene landed (its mutes, its tempo)
	bool ended = false;    // came to its end (the screen says it)

	PlayLane& lane(int i) { return (*lanes)[i]; }
	int32_t pos() const { return mode == ON ? int32_t(last - base) : from; }
	bool on() const { return mode != OFF; }
	static bool same(Kind k, float a, float b) { return std::fabs(a - b) <= (k == TEMPO ? 0.02f : 1e-3f); }

	/// From `t` (a bar line of the arrangement).
	void play(int32_t t, bool running, Port& p) {
		from = std::max(0, t), ended = false;
		for (int i = 0; i < count; i++) lane(i).hand.store(false, std::memory_order_relaxed);
		fresh(p);
		sceneDone = patternDone = sceneAsked = false;
		chase = false;
		if (running) mode = mode == ON ? ON : ARMED, jump = from;
		else mode = STARTING, start = 0, jump = -1;
		p.plays(true);
	}
	void stop(Port& p) {
		if (mode == ON) from = std::max(0, pos());
		if (mode != OFF) p.plays(false);
		mode = OFF, jump = -1, chase = false;
	}
	/// Every setting the hand took, given back.
	void resume(Port& p) {
		for (int i = 0; i < count; i++) {
			PlayLane& l = lane(i);
			if (!l.hand.load(std::memory_order_relaxed)) continue;
			l.hand.store(false, std::memory_order_relaxed);
			l.said = false, l.seen = p.read(l);
			if (mode == ON && !l.stepped()) apply(l, valueAt(l.ev, pos()), p);
		}
		chase = mode == ON;
		sceneDone = patternDone = false;
	}
	/// The lanes were replaced while it plays.
	void fresh(Port& p) {
		for (int i = 0; i < count; i++) lane(i).said = false, lane(i).asked = kNone, lane(i).seen = p.read(lane(i));
	}

	/// The lanes were edited while it plays: what they say here, now.
	void edited(Port& p) {
		fresh(p);
		if (mode != ON) return;
		for (int i = 0; i < count; i++)
			if (!lane(i).stepped()) apply(lane(i), valueAt(lane(i).ev, pos()), p);
		chase = true, sceneDone = patternDone = false;
	}

	/// The clock is stopped, called often: the start, one thing after the other.
	void idle(Port& p) {
		if (mode == ON || mode == ARMED) return stop(p);
		if (mode != STARTING) return;
		const int k = start++;
		if (k == 0) {
			for (int i = 0; i < count; i++) {
				PlayLane& l = lane(i);
				const float v = valueAt(l.ev, from);
				if (l.kind == SCENE && v >= 0.f) p.askScene(int(v), false), l.asked = v;
				else if (!l.stepped()) apply(l, v, p);
			}
		}
		else if (k == 24) patterns(from, true, false, p);
		else if (k == 48) p.run();
		else if (k > 20000) stop(p);  // the clock never came (an external one)
	}
	void apply(PlayLane& l, float v, Port& p) {
		if (v == kNone || l.hand.load(std::memory_order_relaxed)) return;
		l.before = p.read(l), l.fresh = 0;
		p.set(l, v);
		l.expect = v, l.said = true;
	}
	void scene(int32_t q, bool all, bool onBar, Port& p) {
		for (int i = 0; i < count; i++) {
			PlayLane& l = lane(i);
			if (l.kind != SCENE || l.hand.load(std::memory_order_relaxed)) continue;
			const Ev* e = eventAt(l.ev, q);
			const float v = all ? valueAt(l.ev, q) : e ? e->v : kNone;
			if (v < 0.f || (all && !e && v == p.read(l))) continue;
			p.askScene(int(v), onBar);
			l.asked = v, sceneAsked = true;
		}
	}
	void patterns(int32_t q, bool all, bool onBar, Port& p) {
		for (int i = 0; i < count; i++) {
			PlayLane& l = lane(i);
			if (l.kind != PATTERN || l.hand.load(std::memory_order_relaxed)) continue;
			const Ev* e = eventAt(l.ev, q);
			const float v = all ? valueAt(l.ev, q) : e ? e->v : kNone;
			if (v == kNone) continue;
			const int w = p.waiting(l);
			if (w >= 0 ? float(w) == v : v == p.read(l)) {  // it is there, or on its way
				l.asked = v;
				continue;
			}
			p.askPattern(l, v, onBar);
			l.asked = v;
		}
	}

	/// The clock is at `tick`, `inBar` ticks after a bar line of `bar` ticks. True: the tick was played.
	void advance(int64_t tick, int inBar, int bar, Port& p) {
		if (mode == OFF) return;
		if (mode == STARTING) {
			if (start <= 48) return stop(p);  // somebody else started it
			mode = ON, base = tick - inBar - from, last = tick - 1;
			sceneDone = patternDone = sceneAsked = false;
		}
		if (last < 0 || tick <= last || tick - last > 4 * bar) {  // the clock was put elsewhere
			if (mode == ON && last >= 0) base = tick - inBar - (last - base) / bar * bar;  // on its bar
			last = tick - 1;
		}
		for (int64_t t = last + 1; t <= tick && mode != OFF; t++) {
			int64_t in = (inBar - (tick - t)) % bar;
			if (in < 0) in += bar;
			one(t, int(in), bar, p);
		}
		last = tick;
	}
	void one(int64_t t, int in, int bar, Port& p) {
		landed++;
		bool all = false;
		if (in == 0) {
			if (jump >= 0) base = t - jump, loopWas = jump, jump = -1, mode = ON, all = true;
			sceneDone = patternDone = sceneAsked = false;
			chase = false;
		}
		if (mode == ON) {
			last = t;
			int32_t s = int32_t(t - base);
			if (loop && loopB > loopA && s >= loopB && s - loopB < bar && loopWas < loopB) base += loopB - loopA, s -= loopB - loopA, all = true;
			loopWas = s;
			if (s >= len) {
				ended = true;
				stop(p);
				from = 0;
				return;
			}
			for (int i = 0; i < count; i++) {
				PlayLane& l = lane(i);
				if (l.stepped()) continue;
				if (all) apply(l, valueAt(l.ev, s), p);
				else if (const Ev* e = eventAt(l.ev, s)) apply(l, e->v, p);
			}
			// what lands off the bar lines: the machine's own boundary
			if (const int f = in + kLeadFree; f != bar && f % bar != 0) {
				scene(s + kLeadFree, false, false, p);
				patterns(s + kLeadFree, false, false, p);
				sceneAsked = false;
			}
		}
		// what lands on the next bar line
		const int left = bar - in;
		if (left > kLeadScene || (sceneDone && patternDone)) return;
		bool whole = chase;
		int32_t q = 0;
		if (jump >= 0) q = jump, whole = true;
		else if (mode != ON) return;
		else {
			const int32_t s = int32_t(t - base);
			q = s + left;
			if (loop && loopB > loopA && s < loopB && q >= loopB) q = loopA, whole = true;
			if (q >= len) return;
		}
		if (!sceneDone) sceneDone = true, scene(q, whole, true, p);
		if (!patternDone && left <= kLeadPattern) patternDone = true, patterns(q, whole || sceneAsked, true, p);
	}
	int32_t loopWas = 0;

	/// Everybody has answered to the last tick. `sceneLanded`: a scene landed since the last look.
	void observe(bool sceneLanded, Port& p) {
		if (sceneLanded) landed = 0;
		if (mode != ON) return;
		const int32_t s = pos();
		bool taken = false;
		for (int i = 0; i < count; i++) {
			PlayLane& l = lane(i);
			const float v = p.read(l);
			if (!l.stepped()) {
				if (!l.said || v == kNone || l.hand.load(std::memory_order_relaxed) || same(l.kind, v, l.expect)) continue;
				if (l.fresh < 1 && same(l.kind, v, l.before)) { l.fresh++; continue; }
				if (landed <= 2 && l.kind != LEVEL && l.kind != MACRO) p.set(l, l.expect);  // the scene's own mutes and tempo
				else l.hand.store(true, std::memory_order_relaxed), l.said = false;
				continue;
			}
			const float was = l.seen;
			l.seen = v;
			if (v == was || l.hand.load(std::memory_order_relaxed)) continue;
			const float want = valueAt(l.ev, s);
			if (want == kNone || v == want || v == l.asked || v == kNone) continue;
			if (l.kind == PATTERN && p.chains(l)) p.askPattern(l, want, true), l.asked = want;
			else l.hand.store(true, std::memory_order_relaxed), taken |= l.kind == SCENE;
		}
		if (taken)  // a scene launched by hand: the whole rack is the hand's
			for (int i = 0; i < count; i++)
				if (lane(i).kind == PATTERN) lane(i).hand.store(true, std::memory_order_relaxed);
	}
};

}  // namespace arr
