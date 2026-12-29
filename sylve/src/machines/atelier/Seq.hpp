#pragma once
// (lot1512 atelier) ATELIER's sequencer: 32 patterns of up to 64 steps,
// each step up to four notes (a chord), its velocity, its gate (in quarters of
// a step) and its probability. It runs on Core's clock (24 ppqn: onTick, a
// step every `rate` ticks, the global swing on the off-beats) and plays the
// engine through two callbacks; the notes it started stop on their gate, on a
// pattern change and on stop (allOff). Pure C++17, no allocation: the audio
// thread's. Saved as text (write / read: "p=0 len=16 rate=6 tr=0 | s=3 n=60,64 v=100 g=2 pr=100 ...").
// (lot2012 atelier3) Each step also has a trig condition (core/StepExtras.hpp:
// 1:2, 2:2, FILL, 1ST ...) and up to eight locks of ONDE params (core::LockList:
// the param's number, a value 0..1 over its range, a condition each); written
// after the fields of before (":c5", " k=3:120=0.50000#9"), a text of before
// reads as it did.
// (lot2012 atelier4) TIE (the step goes on with the notes of the step before, no
// new attack) and SLIDE (the step's notes held into the next step, which glides
// to its own by the engine's glide); written after the rest (":T", ":S").
// (atelier6) DOUBLE (doubleUp), a step copied (copyStep), and RECORD (recAt, recOn, recOff:
// the keys played written on the nearest step, with their velocity and their length); the
// machine keeps its Undo before the first write.
#include "../Machine.hpp"
#include "../../core/MachineFreeze.hpp"
#include "../../core/PlayDir.hpp"
#include "../../core/StepGrammar.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace atelier {

constexpr int kSeqSteps = 64;
constexpr int kSeqPatterns = 32;
static_assert(kSeqPatterns <= 32, "Session pattern mask is 32 bits");
constexpr int kStepNotes = 4;
constexpr int kRates = 4;
constexpr int kRateTicks[kRates] = {3, 6, 12, 24};  // 1/32, 1/16, 1/8, 1/4
constexpr const char* kRateNames[kRates] = {"1/32", "1/16", "1/8", "1/4"};

struct SeqStep {
	int8_t note[kStepNotes] = {-1, -1, -1, -1};
	uint8_t vel = 100;
	uint8_t gate = 2;    // quarters of a step, 1..16
	uint8_t prob = 100;  // %
	uint8_t cond = 0;    // (lot2012 atelier3) core::TrigCond, 0 = always
	core::LockList<8> locks;  // (lot2012 atelier3) ONDE param -> 0..1
	uint8_t tie = 0;    // (lot2012 atelier4) the notes of the step before go on (its notes unused)
	uint8_t slide = 0;  // (lot2012 atelier4) its notes glide into the next step's
	bool on() const { return note[0] >= 0; }
	void clear() { *this = SeqStep(); }
	int count() const {
		int n = 0;
		for (int8_t k : note)
			n += k >= 0;
		return n;
	}
	/// Note `k` in: a note already there leaves (a second tap on its key), else it takes a free place.
	void toggle(int k) {
		for (int i = 0; i < kStepNotes; i++)
			if (note[i] == k) {
				for (int j = i; j < kStepNotes - 1; j++)
					note[j] = note[j + 1];
				note[kStepNotes - 1] = -1;
				return;
			}
		for (int8_t& n : note)
			if (n < 0) {
				n = static_cast<int8_t>(k);
				return;
			}
		note[kStepNotes - 1] = static_cast<int8_t>(k);
	}
};

struct Pattern {
	SeqStep s[kSeqSteps];
	int len = 16;
	bool any() const {
		for (const SeqStep& st : s)
			if (st.on())
				return true;
		return false;
	}
};

/// (1.6) What step `i` is to core::genfresh: 1 a note, 2 a tie, 0 a rest, -1 past the end.
inline int seqKind(const Pattern& p, int i) { return i >= p.len ? -1 : p.s[i].on() ? 1 : p.s[i].tie ? 2 : 0; }

struct Seq {
	Pattern pat[kSeqPatterns];
	int cur = 0, queued = -1;
	int rate = 1;        // kRateTicks
	int transpose = 0;   // semitones
	int pos = -1;        // the step playing, -1 = stopped (its place in the pass: readStep() is the one read)
	int dir = core::DIR_FORWARD;  // (corrjeu, M9) DIRECTION (core/PlayDir.hpp), the machine's: Instrument::playDir
	uint32_t dirSalt = 0xA7u;     // two tracks' RANDOM differ
	int ticks = 0;       // since the step started
	uint32_t dice = 0x2545F491u;
	int64_t loop = 0;  // (lot2012 atelier3) the passes of the pattern playing (conditions A:B, 1ST)
	bool pre = false;  // the last result of a step with a condition (PRE)
	bool fill = false; // FILL (none on ATELIER yet: false)
	struct Playing {
		int key = -1;
		int left = 0;  // ticks
		bool hold = false;  // (lot2012 atelier4) held into the next step (a TIE or a SLIDE after it)
	};
	int tieGate = 1;         // (lot2012 atelier4) the gate of the note a TIE goes on with (ticks)
	bool tieSlide = false;   // and its SLIDE (at the end of the ties)
	Playing playing[16];
	// (atelier6) RECORD. A key held by the hand is the hand's: the sequence neither attacks
	// nor stops it meanwhile (`hold`), nor plays a second time a note written just ahead of
	// its step (`early`, one bit a key, for the next step alone).
	struct RecHold {
		int64_t at = 0;    // the tick it was played on
		int16_t step = -1; // where it was written, -1 = none
		int8_t pat = 0, note = -1;
	};
	RecHold hold[128];
	uint64_t early[2] = {};
	int64_t clock = 0;                // Core's last tick
	int64_t stepDone = -1;            // the step of the grid (tick / its ticks) played last
	int rtWas = 0;                    // the ticks of a step then, 0 = unknown (the place is where it was put)
	bool skipped = false;             // ticks did not come (a bypass): the place goes where it would be
	int64_t stepAt = 0, nextAt = 0;   // when the step playing started, when the next does (swing and all)

	/// (corrjeu, M9) The step read at place `p` of pass `lp` (FORWARD: `p`, as before).
	int readAt(int p, int64_t lp) const {
		const int len = now().len < 1 ? 1 : now().len;
		return dir == core::DIR_FORWARD ? p : core::playDirIndex(dir, lp * len + p, len, dirSalt);
	}
	/// The step heard now (-1 = stopped), and the one that comes.
	int readStep() const { return pos < 0 ? -1 : readAt(pos, loop); }
	int readNext() const {
		const int len = now().len < 1 ? 1 : now().len, p = (pos + 1) % len;
		return readAt(p, pos >= 0 && p == 0 ? loop + 1 : loop);
	}
	Pattern& now() { return pat[cur]; }
	const Pattern& now() const { return pat[cur]; }
	uint32_t used() const {
		uint32_t m = 0;
		for (int i = 0; i < kSeqPatterns; i++)
			if (pat[i].any())
				m |= 1u << i;
		return m;
	}
	float roll() {
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		return static_cast<float>(dice >> 8) * (1.f / 16777216.f);
	}
	/// (corrlis) BOUNCE: the ticks of the pattern over the passes of its A:B conditions, 0 = no note.
	int64_t bounceTicks() const {
		const Pattern& pt = now();
		if (!pt.any())
			return 0;
		int64_t passes = 1;
		const int len = pt.len < 1 ? 1 : pt.len;
		auto cond = [&](int c) {
			int a = 1, b = 1;
			core::trigCondRatio(c, a, b);
			passes = core::freezeLcm(passes, b, 840);
		};
		for (int i = 0; i < len; i++) {
			if (!pt.s[i].on())
				continue;
			cond(pt.s[i].cond);
			for (int l = 0; l < pt.s[i].locks.kMax; l++)
				if (pt.s[i].locks.id[l] >= 0)
					cond(pt.s[i].locks.cond[l]);
		}
		return len * passes * kRateTicks[rate < 0 || rate >= kRates ? 1 : rate];
	}
	template <class Off>
	void allOff(Off&& off) {
		for (Playing& p : playing)
			if (p.key >= 0) {
				off(p.key);
				p.key = -1;
				p.hold = false;
			}
	}
	/// Core's tick (24 ppqn, while it runs). `tick` since the transport started.
	template <class On, class Off>
	void onTick(int64_t tick, float swing, On&& on, Off&& off) {
		onTick(tick, swing, on, off, [](const SeqStep*) {});
	}
	/// (lot2012 atelier3) `onStep(st)` when a step starts: the step if it plays (its
	/// locks then held until the next step), nullptr if not.
	template <class On, class Off, class Step>
	void onTick(int64_t tick, float swing, On&& on, Off&& off, Step&& onStep) {
		onTick(tick, swing, on, off, onStep, [](int, int, int) { return false; });
	}
	/// (lot2012 atelier4) `slide(from, to, vel)`: the voice of key `from` glides to `to`
	/// with no new attack (false: none plays `from`, `to` is attacked).
	template <class On, class Off, class Step, class Slide>
	void onTick(int64_t tick, float swing, On&& on, Off&& off, Step&& onStep, Slide&& slide) {
		const bool follows = tick == clock + 1;
		clock = tick;
		for (Playing& p : playing)
			if (p.key >= 0 && --p.left <= 0) {
				off(p.key);
				p.key = -1;
			}
		const int rt = kRateTicks[rate < 0 || rate >= kRates ? 1 : rate];
		const int64_t step = tick / rt;
		const int phase = static_cast<int>(tick % rt);
		const int delay = rt == machine::kTicksPerStep ? core::swingTicks(step, swing) : 0;
		if (rt != rtWas || !follows) {
			// A start, another RATE, or ticks that did not come: a step under way is not
			// played late, and the pass goes on from where it began (step 1 on its bar).
			const bool under = phase > delay;
			const int64_t done = under ? step : step - 1;
			if (pos >= 0 && rtWas > 0 && (rt != rtWas || skipped)) {
				const int64_t len = now().len < 1 ? 1 : now().len, d = done * rt - (stepDone - pos) * rtWas;
				const int64_t p = d >= 0 ? d / rt : -((rt - 1 - d) / rt);
				pos = static_cast<int>((p % len + len) % len);
			}
			if (under) {
				stepAt = step * rt + delay;
				nextAt = (step + 1) * rt + (rt == machine::kTicksPerStep ? core::swingTicks(step + 1, swing) : 0);
			}
			stepDone = done;
			rtWas = rt;
			skipped = false;
		}
		if (step == stepDone || phase < delay)  // once a step, whatever SWING becomes meanwhile
			return;
		stepDone = step;
		if (queued >= 0 && queued < kSeqPatterns && (pos < 0 || (pos + 1) % now().len == 0)) {  // a pattern waits for the end of the one playing
			allOff(off);
			cur = queued;
			queued = -1;
			pos = -1;
			loop = 0;
		}
		stepAt = tick;
		nextAt = (step + 1) * rt + (rt == machine::kTicksPerStep ? core::swingTicks(step + 1, swing) : 0);
		const uint64_t ahead[2] = {early[0], early[1]};
		early[0] = early[1] = 0;
		const Pattern& pt = now();
		const int was = pos;
		pos = (pos + 1) % (pt.len < 1 ? 1 : pt.len);
		if (was >= 0 && pos == 0)
			loop++;
		core::lapIs(static_cast<int64_t>(rt) * (pt.len < 1 ? 1 : pt.len));  // (corrjeu) LAST
		const SeqStep& st = pt.s[readStep()];
		// (lot2012 atelier4) The step after: a TIE holds this step's notes into it.
		const SeqStep& nx = pt.s[readNext()];
		const int holdTicks = 2 * rt + 24;  // past the next step, swing and all (it sets them again)
		if (st.tie) {  // the notes held go on (no attack, the locks stay)
			const bool more = nx.tie != 0 || tieSlide;
			for (Playing& p : playing)
				if (p.key >= 0 && p.hold) {
					p.left = more ? holdTicks : tieGate;
					p.hold = more;
				}
			return;
		}
		auto dropHeld = [&]() {
			for (Playing& p : playing)
				if (p.key >= 0 && p.hold) {
					off(p.key);
					p.key = -1;
					p.hold = false;
				}
		};
		if (!st.on() || (st.prob < 100 && roll() * 100.f >= st.prob)) {
			dropHeld();
			onStep(static_cast<const SeqStep*>(nullptr));
			return;
		}
		if (st.cond) {
			const bool ok = core::trigCondPasses(st.cond, loop, fill, pre, false);
			if (!core::trigCondReadsOthers(st.cond))
				pre = ok;
			if (!ok) {
				dropHeld();
				onStep(static_cast<const SeqStep*>(nullptr));
				return;
			}
		}
		onStep(&st);
		const int gateTicks = st.gate * rt / 4 < 1 ? 1 : st.gate * rt / 4;
		const bool holdNext = nx.tie != 0 || st.slide != 0;
		tieGate = gateTicks;
		tieSlide = st.slide != 0;
		// The notes a SLIDE held: the first glides to this step's first note, and so on.
		int from[16], nFrom = 0;
		for (Playing& p : playing)
			if (p.key >= 0 && p.hold) {
				from[nFrom++] = static_cast<int>(&p - playing);
				p.hold = false;
			}
		int j = 0;
		for (int8_t n : st.note) {
			if (n < 0)
				continue;
			const int key = n + transpose < 0 ? 0 : (n + transpose > 127 ? 127 : n + transpose);
			if (hold[key].step >= 0 || ((ahead[key >> 6] >> (key & 63)) & 1u))  // (atelier6) the hand plays it
				continue;
			if (j < nFrom) {
				Playing& p = playing[from[j]];
				from[j++] = -1;
				if (p.key >= 0 && slide(p.key, key, st.vel)) {
					for (Playing& q : playing)
						if (&q != &p && q.key == key) {  // the same key sounding besides: stopped
							off(key);
							q.key = -1;
						}
					p.key = key;
					p.left = holdNext ? holdTicks : gateTicks;
					p.hold = holdNext;
					continue;
				}
			}
			for (Playing& p : playing)
				if (p.key == key) {  // the same key still sounding: stopped first
					off(key);
					p.key = -1;
					p.hold = false;
				}
			for (Playing& p : playing)
				if (p.key < 0) {
					p.key = key;
					p.left = holdNext ? holdTicks : gateTicks;
					p.hold = holdNext;
					on(key, st.vel);
					break;
				}
		}
		for (int k = 0; k < nFrom; k++)  // held notes nothing glided to: stopped
			if (from[k] >= 0 && playing[from[k]].key >= 0) {
				off(playing[from[k]].key);
				playing[from[k]].key = -1;
			}
	}
	// --- (atelier6) DOUBLE, a step copied ------------------------------------------------------
	/// The pattern twice as long, its second half the first with all its steps hold (locks,
	/// COND, SLIDE, TIE). False: more than kSeqSteps, nothing done.
	bool doubleUp() {
		Pattern& p = now();
		if (2 * p.len > kSeqSteps)
			return false;
		for (int i = 0; i < p.len; i++)
			p.s[p.len + i] = p.s[i];
		p.len *= 2;
		return true;
	}
	bool copyStep(int from, int to) {
		if (from < 0 || from >= kSeqSteps || to < 0 || to >= kSeqSteps || from == to)
			return false;
		now().s[to] = now().s[from];
		return true;
	}
	// --- (atelier6) RECORD ------------------------------------------------------------------------
	struct RecAt {
		int pat = 0, step = 0;
		bool ahead = false;  // the step to come (it would play the note again)
	};
	/// Where a key played now goes: the nearest step, in the pattern that will play it.
	RecAt recAt() const {
		RecAt a;
		a.pat = cur;
		a.step = readStep();
		const int len = now().len < 1 ? 1 : now().len;
		// a key falls between two ticks: half a tick after the last one
		if (pos >= 0 && 2 * (clock - stepAt) + 1 <= 2 * (nextAt - clock) - 1)
			return a;
		a.ahead = true;
		a.step = readNext();
		if ((pos + 1) % len == 0 && queued >= 0 && queued < kSeqPatterns)
			a.pat = queued;
		return a;
	}
	/// The hand takes key `key` from the sequence, which was playing it. True: it was.
	bool recSteal(int key) {
		bool was = false;
		for (Playing& p : playing)
			if (p.key == key) {
				p.key = -1;
				p.hold = false;
				was = true;
			}
		return was;
	}
	/// Key `key` (as it sounds) written at `a`; its length comes with recOff. False: the step
	/// has its four notes, or the key is out of reach of the transposition.
	bool recOn(const RecAt& a, int key, int vel) {
		const int n = key - transpose;
		if (key < 0 || key > 127 || n < 0 || n > 127 || a.pat < 0 || a.pat >= kSeqPatterns || a.step < 0 || a.step >= kSeqSteps)
			return false;
		SeqStep& s = pat[a.pat].s[a.step];
		const int count = s.count();
		bool in = false;
		for (int8_t k : s.note)
			in = in || k == n;
		if (!in && count >= kStepNotes)
			return false;
		const uint8_t v = static_cast<uint8_t>(vel < 1 ? 1 : (vel > 127 ? 127 : vel));
		if (count == 0) {
			s.clear();
			s.note[0] = static_cast<int8_t>(n);
			s.vel = v;
			s.gate = 1;
		}
		else if (in && count == 1) {  // played again: as played now
			s.vel = v;
			s.gate = 1;
		}
		else {
			if (!in)
				s.toggle(n);
			s.vel = v > s.vel ? v : s.vel;
		}
		RecHold& h = hold[key];
		h.at = clock;
		h.step = static_cast<int16_t>(a.step);
		h.pat = static_cast<int8_t>(a.pat);
		h.note = static_cast<int8_t>(n);
		if (a.ahead)
			early[key >> 6] |= uint64_t(1) << (key & 63);
		return true;
	}
	/// Key `key` let go: its length into its step (a chord: its longest note's). Past four
	/// steps, TIE on the empty steps after it, up to one with notes, never round the pattern.
	void recOff(int key) {
		if (key < 0 || key > 127 || hold[key].step < 0)
			return;
		const RecHold h = hold[key];
		hold[key].step = -1;
		Pattern& p = pat[h.pat];
		SeqStep& s = p.s[h.step];
		bool in = false;
		for (int8_t k : s.note)
			in = in || k == h.note;
		if (!in)
			return;  // erased meanwhile
		const int rt = kRateTicks[rate < 0 || rate >= kRates ? 1 : rate], len = p.len < 1 ? 1 : p.len;
		const int64_t held = ((clock - h.at) * 4 + rt / 2) / rt;
		int q = held < 1 ? 1 : (held > 4 * len ? 4 * len : static_cast<int>(held));  // quarters of a step
		const int want = q > 16 ? (q - 13) / 4 : 0;
		for (int j = 1; j <= want && j < len; j++) {
			SeqStep& t = p.s[(h.step + j) % len];
			if (t.on())
				break;
			if (!t.tie) {
				t.clear();
				t.tie = 1;
			}
			q -= 4;
		}
		q = q > 16 ? 16 : q;
		if (q > s.gate)
			s.gate = static_cast<uint8_t>(q);
	}
	/// The keys still held end here (Record off, stop, another gesture); `keep`: not those
	/// written in that pattern.
	void recFlush(int keep = -1) {
		for (int k = 0; k < 128; k++)
			if (hold[k].step >= 0 && hold[k].pat != keep)
				recOff(k);
	}
	/// Nothing more to write (the pattern was put back by Undo, or read).
	void recForget() {
		for (RecHold& h : hold)
			h.step = -1;
		early[0] = early[1] = 0;
	}
	template <class Off>
	void stop(Off&& off) {
		allOff(off);
		pos = -1;
		loop = 0;
	}

	// --- the patch ---------------------------------------------------------------------------
	std::string write() const {
		std::string t;
		char b[96];
		std::snprintf(b, sizeof(b), "cur=%d rate=%d tr=%d", cur, rate, transpose);
		t += b;
		for (int p = 0; p < kSeqPatterns; p++) {
			if (!pat[p].any() && pat[p].len == 16)
				continue;
			std::snprintf(b, sizeof(b), " | p=%d len=%d", p, pat[p].len);
			t += b;
			for (int i = 0; i < kSeqSteps; i++) {
				const SeqStep& s = pat[p].s[i];
				if (!s.on() && !s.tie)
					continue;
				std::snprintf(b, sizeof(b), " s=%d:%d,%d,%d,%d:%d:%d:%d", i, s.note[0], s.note[1], s.note[2], s.note[3], s.vel, s.gate, s.prob);
				t += b;
				if (s.cond) {  // (lot2012 atelier3)
					std::snprintf(b, sizeof(b), ":c%d", s.cond);
					t += b;
				}
				if (s.tie)  // (lot2012 atelier4)
					t += ":T";
				if (s.slide)
					t += ":S";
				for (int l = 0; l < s.locks.kMax; l++)
					if (s.locks.id[l] >= 0) {
						std::snprintf(b, sizeof(b), " k=%d:%d=%.5f#%d", i, s.locks.id[l], static_cast<double>(s.locks.value[l]), s.locks.cond[l]);
						t += b;
					}
			}
		}
		return t;
	}
	void read(const char* t) {
		for (Pattern& p : pat)
			p = Pattern();
		recForget();
		cur = 0;
		rate = 1;
		transpose = 0;
		if (!t)
			return;
		int p = -1;
		for (const char* c = t; *c;) {
			while (*c == ' ' || *c == '|')
				c++;
			int a = 0, b = 0, cc = 0, d = 0, e = 0, f = 0, g = 0, h = 0, used = 0;
			float x = 0.f;
			if (std::sscanf(c, "cur=%d", &a) == 1)
				cur = a >= 0 && a < kSeqPatterns ? a : 0;
			else if (std::sscanf(c, "rate=%d", &a) == 1)
				rate = a >= 0 && a < kRates ? a : 1;
			else if (std::sscanf(c, "tr=%d", &a) == 1)
				transpose = a < -48 ? -48 : (a > 48 ? 48 : a);
			else if (std::sscanf(c, "p=%d", &a) == 1)
				p = a >= 0 && a < kSeqPatterns ? a : -1;
			else if (p >= 0 && std::sscanf(c, "len=%d", &a) == 1)
				pat[p].len = a < 1 ? 1 : (a > kSeqSteps ? kSeqSteps : a);
			else if (p >= 0 && std::sscanf(c, "k=%d:%d=%f", &a, &b, &x) == 3 && a >= 0 && a < kSeqSteps && b >= 0 && b < 32767) {
				SeqStep& s = pat[p].s[a];  // (lot2012 atelier3) a lock (its condition: # absent = always)
				if (std::sscanf(c, "k=%*d:%*d=%*f#%d", &cc) != 1)
					cc = 0;
				if (s.locks.set(b, x)) {
					const int l = s.locks.find(b);
					s.locks.cond[l] = static_cast<uint8_t>(cc > 0 && cc < core::kTrigConds ? cc : 0);
				}
			}
			else if (p >= 0 && std::sscanf(c, "s=%d:%d,%d,%d,%d:%d:%d:%d%n", &a, &b, &cc, &d, &e, &f, &g, &h, &used) >= 8 && a >= 0 && a < kSeqSteps) {
				SeqStep& s = pat[p].s[a];
				const int n[4] = {b, cc, d, e};
				for (int i = 0; i < kStepNotes; i++)
					s.note[i] = static_cast<int8_t>(n[i] < -1 ? -1 : (n[i] > 127 ? 127 : n[i]));
				s.vel = static_cast<uint8_t>(f < 1 ? 1 : (f > 127 ? 127 : f));
				s.gate = static_cast<uint8_t>(g < 1 ? 1 : (g > 16 ? 16 : g));
				s.prob = static_cast<uint8_t>(h < 0 ? 0 : (h > 100 ? 100 : h));
				// (lot2012 atelier3) ":c5" the condition (absent: always); (lot2012 atelier4) ":T" TIE, ":S" SLIDE
				for (const char* q = used > 0 ? c + used : nullptr; q && *q == ':';) {
					int k = 0;
					if (q[1] == 'T')
						s.tie = 1;
					else if (q[1] == 'S')
						s.slide = 1;
					else if (std::sscanf(q, ":c%d", &k) == 1)
						s.cond = static_cast<uint8_t>(k > 0 && k < core::kTrigConds ? k : 0);
					q++;
					while (*q && *q != ':' && *q != ' ')
						q++;
				}
			}
			while (*c && *c != ' ')
				c++;
		}
	}
};

}  // namespace atelier
