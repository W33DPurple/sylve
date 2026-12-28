#pragma once
// CONFLUENCE: four decks, their strips, one clock. No Rack here (tests/moteurs/confluence.cpp).
//
// THE CLOCK. While the session plays, it is the clock: a deck under SYNC falls on its beats, with the
// drums and the bass of the other machines. While it does not, the deck that has been playing the
// longest leads and the others follow it. LEAD = DECK: the leader's tempo fader moves the session's
// tempo too. A session started from here (sessionOnBar) starts on the leader's next bar.
//
// THE THREADS. Everything here belongs to the audio thread. The window and the controllers put an
// Ask in a queue of their own; a piece comes by `incoming` and goes back by `returned` (freed by the
// window); what is shown is read in `view`, a copy made fifty times a second.
#include "../../core/SpscQueue.hpp"
#include "Deck.hpp"
#include "Mixer.hpp"
#include "Params.hpp"
#include <atomic>

namespace confluence {

enum Do : uint8_t {
	A_NONE, A_PLAY, A_PLAY_ON, A_PLAY_OFF, A_CUE, A_HOT, A_HOT_CLEAR, A_LOOP, A_LOOP_IN, A_LOOP_OUT, A_LOOP_TOGGLE, A_LOOP_HALF, A_LOOP_TWICE,
	A_LOOP_MOVE, A_ROLL, A_CENSOR, A_JUMP, A_SEEK, A_TOUCH, A_DRAG, A_NUDGE, A_SYNC, A_TAP_GRID, A_GRID_MOVE, A_GRID_BPM, A_EJECT, A_SESSION_BAR,
	A_SET, A_ADD, A_KEY_MATCH, A_DOUBLE, A_TEMPO_ZERO, A_STEM, A_STEM_ONLY
};
/// Something asked of a deck. `n`: which cue, which setting; `v`: beats, seconds, on or off (1, 0), a value.
struct Ask {
	Do what = A_NONE;
	int8_t deck = 0;
	int16_t n = 0;
	double v = 0.0;
};

/// What is shown of a deck.
struct DeckView {
	uint64_t track = 0;   // changes with the piece
	uint64_t id = 0;      // the piece the deck holds, in the library: everything here is of this one, whatever is being loaded
	bool loaded = false, playing = false, loop = false, touched = false, leads = false, waits = false, apart = false;
	double pos = 0.0, cue = 0.0, loopIn = -1.0, loopOut = -1.0;  // seconds
	double bpm = 0.0, speed = 0.0;  // as it plays
	double phase = 0.0;   // beats ahead of the clock
	Grid grid;
	double cueAt[kCues] = {}, cueLen[kCues] = {};
	bool cueOn[kCues] = {};
	uint8_t colour[kCues] = {};
	float peak = 0.f;
	uint32_t edition = 0;
};
struct View {
	DeckView deck[kDecks];
	float sessionPeak = 0.f, masterL = 0.f, masterR = 0.f;
	double beat = 0.0, bpm = 0.0;  // of the clock
	bool alive = false, session = false;
	int leader = -1;
};

struct Table {
	Deck deck[kDecks];
	Strip strip[kDecks];
	float v[kParams];       // the settings
	Beat clock;
	int leader = -1;        // the deck the others follow, -1: the session, or nobody
	bool sessionRuns = false;
	float sessionBpm = 120.f;
	float cross[3] = {1.f, 1.f, 1.f};
	float askBpm = 0.f;     // over 0: the tempo the session should take (the module gives it to Core and puts it back to 0)
	bool askRun = false;    // the session should start now
	bool wantSession = false;
	float cueL = 0.f, cueR = 0.f;      // the headphones, before their level
	float peakL = 0.f, peakR = 0.f;
	std::atomic<Prepared*> incoming[kDecks];
	std::atomic<Prepared*> returned{nullptr}, spare{nullptr};
	SpscQueue<Ask, 512> fromWindow, fromHands;
	std::atomic<uint32_t> viewAt{0};
	View view;

	Table() {
		for (int i = 0; i < kParams; i++) v[i] = def(i).def;
		for (auto& p : incoming) p.store(nullptr);
		for (int d = 0; d < kDecks; d++) v[deckParam(d, D_SIDE)] = d & 1 ? SIDE_B : SIDE_A;  // A C | B D
		setRate(48000.f), sweep();
	}
	~Table() {
		for (auto& p : incoming) delete p.exchange(nullptr);
		for (Deck& d : deck) delete d.load(nullptr);
		sweep();
		delete spare.exchange(nullptr);
	}
	Table(const Table&) = delete;
	Table& operator=(const Table&) = delete;

	void setRate(float r) {
		rate_ = r;
		for (Strip& s : strip) s.setRate(r);
	}
	/// Window's thread: what the decks no longer need is freed.
	void sweep() {
		for (Prepared* p = returned.exchange(nullptr, std::memory_order_acquire); p;) {
			Prepared* n = p->next;
			delete p;
			p = n;
		}
		if (!spare.load(std::memory_order_acquire)) spare.store(new Prepared, std::memory_order_release);
	}
	/// Window's thread: `p` (it is the deck's from now on) at its next block.
	void give(int d, Prepared* p) { delete incoming[d].exchange(p, std::memory_order_acq_rel); }
	bool given(int d) const { return incoming[d].load(std::memory_order_relaxed); }  // and not taken yet
	View look() const {  // any thread
		View out;
		for (int k = 0; k < 100; k++) {
			const uint32_t a = viewAt.load(std::memory_order_acquire);
			out = view;
			std::atomic_thread_fence(std::memory_order_acquire);
			if (!(a & 1u) && viewAt.load(std::memory_order_relaxed) == a) break;
		}
		return out;
	}

	float at(int d, int p) const { return v[deckParam(d, p)]; }
	bool on(int d, int p) const { return at(d, p) > 0.5f; }
	float global(int p) const { return v[globalParam(p)]; }
	bool cut(int d, int part) const { return v[stemParam(d, T_XVOICE + part)] > 0.5f; }
	/// Only this part of the deck is heard.
	bool only(int d, int part) const {
		for (int q = 0; q < kStemParts; q++) if (cut(d, q) != (q != part)) return false;
		return true;
	}
	double rangeOf(int d) const { return kRanges[std::max(0, std::min(3, int(at(d, D_RANGE) + 0.5f)))]; }

	// --- the session's clock ----------------------------------------------------------------------
	/// A tick of the session (24 a beat) comes at this sample.
	void tick(int64_t t) {
		const double to = double(t) / 24.0, off = to - clock.at;
		if (!sessionRuns || std::fabs(off) > 0.2) clock.at = to;
		else clock.at += off * 0.25;
		sessionRuns = true;
	}
	void sessionStopped() { sessionRuns = false; }

	// --- what is asked ----------------------------------------------------------------------------
	/// The one that follows `d` under SYNC has a clock; the one that leads has none.
	Beat beatOf(int d) const {
		Beat b = clock;
		b.alive = clock.alive && d != leader;
		return b;
	}
	void play(int d, bool now) {
		Deck& k = deck[d];
		if (!k.loaded()) return;
		const Beat b = beatOf(d);
		if (now && b.alive && global(G_PLAYAT) > 0.5f && k.grid.ok()) {
			const double every = global(G_PLAYAT) > 1.5f ? 4.0 : 1.0;
			start_[d] = (std::floor(clock.at / every + 1e-6) + 1.0) * every;
			return;
		}
		start_[d] = -1.0;
		if (now) fold(d);
		k.play(now, b);
		if (now) since_[d] = ++count_;
	}
	/// Twice or half its beats a beat of the clock, whichever changes its speed the least.
	void fold(int d) {
		Deck& k = deck[d];
		if (!k.grid.ok() || !clock.alive || clock.bpm <= 0.0) return;
		double best = 1e9;
		for (double f : {1.0, 2.0, 0.5}) {
			const double far = std::fabs(std::log(clock.bpm * f / k.grid.bpm)) + (f == 1.0 ? 0.0 : 0.05);
			if (far < best) best = far, k.fold = f;
		}
	}
	void ask(const Ask& a) {
		if (a.what == A_SESSION_BAR) { wantSession = !sessionRuns; return; }
		if (a.what == A_SET || a.what == A_ADD) {
			if (a.n >= 0 && a.n < kParams && def(a.n).key) {
				const float was = v[a.n];
				v[a.n] = clampParam(a.n, a.what == A_SET ? float(a.v) : was + float(a.v));
				if (v[a.n] != was) turned(a.n);
			}
			return;
		}
		const int d = a.deck;
		if (d < 0 || d >= kDecks) return;
		Deck& k = deck[d];
		const Beat b = beatOf(d);
		const bool down = a.v > 0.5;
		switch (a.what) {
			case A_PLAY: k.holding() ? k.play(true, b) : start_[d] >= 0.0 ? void(start_[d] = -1.0) : play(d, !k.playing); break;
			case A_PLAY_ON: if (!k.playing) play(d, true); break;
			case A_PLAY_OFF: play(d, false); break;
			case A_CUE: start_[d] = -1.0, k.cue(down, b); break;
			case A_HOT: {
				const bool was = k.playing;
				k.hotCue(a.n, b);
				if (!was && k.playing) since_[d] = ++count_;
				break;
			}
			case A_HOT_CLEAR: k.clearCue(a.n); break;
			case A_LOOP: k.loop(a.v > 0.0 ? a.v : kSizes[size(d, D_LOOP)]); break;
			case A_LOOP_IN: k.loopEdge(false); break;
			case A_LOOP_OUT: k.loopEdge(true); break;
			case A_LOOP_TOGGLE: k.loopIn >= 0.0 && k.loopOut > k.loopIn ? k.loopToggle(b) : k.loop(kSizes[size(d, D_LOOP)]); break;
			case A_LOOP_HALF: case A_LOOP_TWICE: {
				const float to = clampParam(deckParam(d, D_LOOP), at(d, D_LOOP) + (a.what == A_LOOP_HALF ? -1.f : 1.f));
				v[deckParam(d, D_LOOP)] = to;
				k.loopScale(a.what == A_LOOP_HALF ? 0.5 : 2.0);
				break;
			}
			case A_LOOP_MOVE: k.loopMove(a.v); break;
			case A_ROLL: k.roll(kSizes[std::max(0, std::min(kSizeCount - 1, int(a.n)))], down); break;
			case A_CENSOR: k.censor(down); break;
			case A_JUMP: k.jump(a.v, b); break;
			case A_SEEK: k.seek(std::max(0.0, a.v) * k.rate(), b); break;
			case A_TOUCH: k.touch(down); break;
			case A_DRAG: k.drag(a.v * k.rate()); break;
			case A_NUDGE: k.nudge(a.v); break;
			case A_SYNC: v[deckParam(d, D_SYNC)] = on(d, D_SYNC) ? 0.f : 1.f, turned(deckParam(d, D_SYNC)); break;
			case A_TAP_GRID: k.downbeatHere(); break;
			case A_GRID_MOVE: k.gridMove(a.v); break;
			case A_GRID_BPM: k.gridTempo(a.v); break;
			case A_EJECT: if (!k.playing) swap(d, nullptr); break;
			case A_KEY_MATCH: v[deckParam(d, D_KEY)] = float(a.v), v[deckParam(d, D_KEYLOCK)] = 1.f; break;
			case A_TEMPO_ZERO: v[deckParam(d, D_TEMPO)] = 0.f, turned(deckParam(d, D_TEMPO)); break;
			case A_STEM: if (a.n >= 0 && a.n < kStemParts) v[stemParam(d, T_XVOICE + a.n)] = a.v < 0.0 ? (cut(d, a.n) ? 0.f : 1.f) : down ? 1.f : 0.f; break;  // under 0: the other way
			case A_STEM_ONLY: {  // that one alone; again: all of them
				if (a.n < 0 || a.n >= kStemParts) break;
				const bool back = only(d, a.n);
				for (int q = 0; q < kStemParts; q++) v[stemParam(d, T_XVOICE + q)] = back || q == a.n ? 0.f : 1.f;
				break;
			}
			case A_DOUBLE: {  // the piece of deck `n`, at the same place, playing if it does
				if (a.n < 0 || a.n >= kDecks || a.n == d || !deck[a.n].loaded()) break;
				const Deck& o = deck[a.n];
				Prepared* p = spare.exchange(nullptr, std::memory_order_acq_rel);  // nothing is allocated here: sweep() makes the next one
				if (!p) break;
				p->track = o.p->track, p->onset = o.p->onset, p->stems = o.p->stems;
				for (int q = 0; q < T_COUNT; q++) v[stemParam(d, q)] = v[stemParam(a.n, q)];
				for (int q = 0; q < kStemParts; q++) k.part[q] = o.part[q];
				swap(d, p, true);
				k.grid = o.grid, k.cueAt = o.cueAt, k.tempo = o.tempo;
				for (int i = 0; i < kCues; i++) k.hot[i] = o.hot[i];
				v[deckParam(d, D_TEMPO)] = v[deckParam(a.n, D_TEMPO)], v[deckParam(d, D_RANGE)] = v[deckParam(a.n, D_RANGE)];
				v[deckParam(d, D_KEY)] = v[deckParam(a.n, D_KEY)];
				k.seek(o.pos, Beat());
				if (o.playing) k.play(true, Beat()), k.seek(o.pos, Beat()), since_[d] = ++count_;
				break;
			}
			default: break;
		}
	}
	/// A setting has moved, whoever moved it.
	void turned(int id) {
		const int d = deckOf(id);
		if (d < 0) return;
		const int p = id % kDeckParams;
		if (p == D_SYNC && on(d, D_SYNC)) fold(d), deck[d].lead = 0.0;
		if (p == D_SYNC && !on(d, D_SYNC) && deck[d].grid.ok()) keepTempo(d);
	}

	// --- a sample ---------------------------------------------------------------------------------
	/// `l`, `r`: each deck after its strip, before the effects (the module's) and the sum.
	void process(float (&l)[kDecks], float (&r)[kDecks]) {
		if (--block_ <= 0) block_ = 32, control();
		if (clock.alive && (sessionRuns || leader < 0)) clock.at += clock.bpm / 60.0 / rate_;
		cueL = cueR = 0.f;
		for (int d = 0; d < kDecks; d++) {
			Deck& k = deck[d];
			const Beat b = beatOf(d);
			if (start_[d] >= 0.0 && clock.at >= start_[d]) {
				start_[d] = -1.0, fold(d);
				k.play(true, b), since_[d] = ++count_;
			}
			k.process(b, l[d], r[d]);
			strip[d].process(l[d], r[d], cross[strip[d].side]);
			if (strip[d].cue) cueL += strip[d].preL, cueR += strip[d].preR;
		}
		if (!sessionRuns && leader >= 0) clock.at = deck[leader].beatNow(), clock.bpm = deck[leader].bpmNow();
		if (wantSession) {
			const double in = clock.at / 4.0;
			if (!clock.alive || in - std::floor(in) < clock.bpm / 240.0 / rate_ * 1.5) askRun = true, wantSession = false;
		}
	}

private:
	float rate_ = 48000.f;
	int block_ = 0, shown_ = 0;
	double start_[kDecks] = {-1.0, -1.0, -1.0, -1.0};
	uint64_t since_[kDecks] = {}, count_ = 0, piece_[kDecks] = {}, pieces_ = 0;

	int size(int d, int p) const { return std::max(0, std::min(kSizeCount - 1, int(at(d, p) + 0.5f))); }
	/// SYNC let go: the fader is put where the tempo was, nothing jumps.
	void keepTempo(int d) {
		if (!clock.alive || d == leader) return;
		const double t = clock.bpm * deck[d].fold / deck[d].grid.bpm - 1.0;
		for (int k = int(at(d, D_RANGE) + 0.5f); k < 4; k++)
			if (std::fabs(t) <= kRanges[k] || k == 3) {
				v[deckParam(d, D_RANGE)] = float(k), v[deckParam(d, D_TEMPO)] = float(std::max(-1.0, std::min(1.0, t / kRanges[k])));
				return;
			}
	}
	/// `stems`: their settings are the ones of the piece that comes; else they leave with the piece that goes.
	void swap(int d, Prepared* n, bool stems = false) {
		if (deck[d].p && !stems)
			for (int q = 0; q < T_COUNT; q++) v[stemParam(d, q)] = stemDef(q).def;
		if (!stems) parts(d);
		Prepared* was = const_cast<Prepared*>(deck[d].load(n));
		piece_[d] = n ? ++pieces_ : 0, start_[d] = -1.0;
		handBack(was);
	}
	void parts(int d) {
		for (int q = 0; q < kStemParts; q++) {
			const float g = v[stemParam(d, q)];
			deck[d].part[q] = cut(d, q) ? 0.f : g * g;
		}
	}
	/// Back to the window, that frees it.
	void handBack(Prepared* was) {
		if (!was) return;
		was->next = returned.load(std::memory_order_relaxed);
		while (!returned.compare_exchange_weak(was->next, was, std::memory_order_acq_rel)) {}
	}
	/// Every 32 samples.
	void control() {
		Ask a;
		while (fromHands.pop(a)) ask(a);
		while (fromWindow.pop(a)) ask(a);
		const bool even = global(G_AUTOGAIN) > 0.5f;
		for (int d = 0; d < kDecks; d++) {
			if (Prepared* p = incoming[d].exchange(nullptr, std::memory_order_acq_rel)) {
				if (deck[d].p && deck[d].p->track == p->track) handBack(const_cast<Prepared*>(deck[d].renew(p)));  // the same, with its parts
				else if (p->parts) handBack(p);  // taken off in between
				else swap(d, p), v[deckParam(d, D_KEY)] = 0.f, fold(d);
			}
			Deck& k = deck[d];
			parts(d);
			k.tempo = 1.0 + double(at(d, D_TEMPO)) * rangeOf(d);
			k.keyLock = on(d, D_KEYLOCK), k.keyShift = at(d, D_KEY);
			k.sync = on(d, D_SYNC), k.quantize = on(d, D_QUANT), k.slipOn = on(d, D_SLIP);
			k.startTime = 4.f * at(d, D_START) * at(d, D_START), k.brakeTime = 4.f * at(d, D_BRAKE) * at(d, D_BRAKE);
			Strip& s = strip[d];
			s.trim = at(d, D_TRIM), s.low = at(d, D_LOW), s.mid = at(d, D_MID), s.high = at(d, D_HIGH);
			s.killLow = on(d, D_KLOW), s.killMid = on(d, D_KMID), s.killHigh = on(d, D_KHIGH);
			s.filter = at(d, D_FILTER), s.reso = at(d, D_RESO), s.fader = at(d, D_FADER);
			s.side = uint8_t(at(d, D_SIDE) + 0.5f), s.cue = on(d, D_CUE);
			s.level = even && k.track() ? std::max(-14.f, std::min(6.f, kLoud - k.track()->facts.loudness)) : 0.f;
		}
		for (int s : {SIDE_A, SIDE_THRU, SIDE_B}) cross[s] = crossGain(s, global(G_XFADE), global(G_CURVE));
		// who leads
		if (sessionRuns) {
			const int old = global(G_LEAD) > 0.5f ? oldest() : -1;
			leader = -1;
			clock.alive = true;
			if (old >= 0 && !on(old, D_SYNC) && deck[old].grid.ok()) {
				const float b = float(deck[old].bpmNow());
				if (std::fabs(b - sessionBpm) > 0.005f && b > 20.f) askBpm = b;
			}
			clock.bpm = sessionBpm;
		}
		else {
			if (leader < 0 || !deck[leader].playing || !deck[leader].grid.ok()) {
				const int next = oldest();
				leader = -1;
				if (next >= 0 && on(next, D_SYNC)) {  // it followed: it goes on at the tempo of the mix
					keepTempo(next);
					deck[next].tempo = 1.0 + double(at(next, D_TEMPO)) * rangeOf(next);
				}
				leader = next;
			}
			clock.alive = leader >= 0;
			if (leader >= 0) clock.at = deck[leader].beatNow(), clock.bpm = deck[leader].bpmNow();
		}
		if ((shown_ -= 32) <= 0) shown_ = int(rate_ / 50.f), publish();
	}
	int oldest() const {
		int o = -1;
		for (int d = 0; d < kDecks; d++)
			if (deck[d].playing && deck[d].grid.ok() && (o < 0 || since_[d] < since_[o])) o = d;
		return o;
	}
	void publish() {
		viewAt.fetch_add(1, std::memory_order_acq_rel);
		std::atomic_thread_fence(std::memory_order_release);
		for (int d = 0; d < kDecks; d++) {
			const Deck& k = deck[d];
			DeckView& o = view.deck[d];
			const double r = k.rate();
			o.id = k.track() ? k.track()->facts.id : 0;
			o.track = piece_[d], o.loaded = k.loaded(), o.playing = k.playing, o.loop = k.loopOn, o.touched = k.touched(), o.leads = leader == d, o.waits = start_[d] >= 0.0, o.apart = k.apart();
			o.pos = k.pos / r, o.cue = k.cueAt / r, o.loopIn = k.loopIn < 0.0 ? -1.0 : k.loopIn / r, o.loopOut = k.loopOut < 0.0 ? -1.0 : k.loopOut / r;
			const Beat b = beatOf(d);
			o.speed = k.asked(b), o.bpm = k.grid.bpm * o.speed, o.phase = b.alive ? k.phase(b) : 0.0, o.grid = k.grid;
			for (int i = 0; i < kCues; i++) o.cueOn[i] = k.hot[i].used, o.cueAt[i] = k.hot[i].at, o.cueLen[i] = k.hot[i].len, o.colour[i] = k.hot[i].colour;
			o.peak = strip[d].peak, o.edition = k.edition;
		}
		view.masterL = peakL, view.masterR = peakR, view.beat = clock.at, view.bpm = clock.bpm, view.alive = clock.alive, view.session = sessionRuns, view.leader = leader;
		viewAt.fetch_add(1, std::memory_order_acq_rel);
	}
	static constexpr float kLoud = -13.f;  // LUFS: where every piece is brought
};

}  // namespace confluence
