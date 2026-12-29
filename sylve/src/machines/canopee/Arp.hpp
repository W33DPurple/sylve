#pragma once
// CANOPÉE — the common arpeggiator and note sequencer, on Push Core's clock.
//
// Both sit before the layers, for every engine (the DX7, the Prophet-5 and the
// PPG, which have none, as the others). An engine that has its own (Juno-106's
// has none; Jupiter-8, Polysix, Mono/Poly, JP-8000, Nord Lead 2 do) keeps it on
// its own lower row and pages, untouched: the rule is that the common
// arpeggiator is the one of the Arp/Seq mode, off by default, and the native
// one is the engine's, off by default too. Both on: the common one plays the
// notes into the native one, which arpeggiates them again (said on the display).
//
// Arp: the keys held (in the order they were played), UP, DOWN, UP+DOWN,
// RANDOM, AS PLAYED or CHORD (all of them on every step), over 1-4 octaves, a
// step of 1/4 to 1/32 (triplets too) of Core's clock, a gate of 5-100 % of the
// step, latch (the keys stay after the hand leaves; a new gesture replaces them).
//
// Seq: up to 64 steps (32 before 2026-11-19, MIX: as FORET now), each a chord of up to six notes with its velocity, or a
// rest. Record writes into it: clock running, a note goes on the step that
// plays (the nearest one: a note in the second half of a step belongs to the
// next); clock stopped, step by step (each chord once all its keys are let go,
// then the next step). Plays on Core's clock, from the bar.
//
// The steps have the grammar of every machine (the unified charter, § 3;
// core/StepGrammar.hpp): a velocity, a length, a probability, a condition, a
// micro-timing (rounded to Core's ticks), ratchets, a slide into the next
// step, ties (a step with no note through which the step before goes on), an
// accent, and eight locks of the sound (StepLocks: Canopee applies them when
// the step plays, through NoteSink::sinkLocks).
//
// Pure C++17, fixed arrays, nothing allocated.
#include "../../core/Feel.hpp"  // (2026-11-17, SONS3 jeu) HUMAN
#include "../../core/StepGrammar.hpp"
#include "../../core/PlayDir.hpp"  // (reanalyse 4, manques) DIRECTION
#include "../Machine.hpp"  // (final) machine::stepStarts: Core's swing
#include "../../core/ArpEngine.hpp"  // (lot2012 arp) the arpeggiator, shared
#include "../../core/RecTake.hpp"  // (2026-11-22) RECORD into an empty line: its length to the bar

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace canopee {

// (lot2012 arp) The arpeggiator, its rates and NoteSink live in core/ArpEngine.hpp now,
// shared with RACINE, SPORE and ATELIER; CANOPEE names them as before.
using namespace arp;

/// The conditions of a step (the grammar of every machine, COND): always, the
/// a-th pass of every b, the first pass, every pass but the first.
/// (lot 0812D, verrous, G3) Then the A:B of FORET's list that were missing,
/// 1:5 .. 8:8 (core/StepExtras.hpp), at the end: a patch of before reads as it was.
constexpr int kCondsOld = 12;
// (lot 0812F, glisse, G3) Then FILL, !FILL, PRE, !PRE of FORET's list, at the end.
constexpr int kCondFill = kCondsOld + 5 + 6 + 7 + 8, kCondNotFill = kCondFill + 1, kCondPre = kCondFill + 2, kCondNotPre = kCondFill + 3;
constexpr int kCondLast = kCondFill + 4;  // (corrjeu) the last pass before another scene (core/StepExtras.hpp)
constexpr int kConds = kCondLast + 1;
constexpr const char* kCondNames[kConds] = {"always", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "first", "!first",
	"1:5", "2:5", "3:5", "4:5", "5:5", "1:6", "2:6", "3:6", "4:6", "5:6", "6:6",
	"1:7", "2:7", "3:7", "4:7", "5:7", "6:7", "7:7", "1:8", "2:8", "3:8", "4:8", "5:8", "6:8", "7:8", "8:8",
	"fill", "!fill", "pre", "!pre", "last"};  // (lot 0812F)
/// (lot 0812F) PRE / !PRE read the last result of a conditional step.
constexpr bool condReadsPre(int c) { return c == kCondPre || c == kCondNotPre; }
/// (lot 0812F, glisse, G7) The dice decide it (FREEZE writes it): A:B, PRE.
constexpr bool condIsDice(int c) { return (c > 0 && c < 10) || (c >= kCondsOld && c < kCondFill) || condReadsPre(c); }
/// (corrjeu) A step the dice decide: PROB under 100 %, or a condition of dice; FILL and FIRST are the player's.
constexpr bool stepIsDice(int cond, int prob) { return cond ? condIsDice(cond) : prob < 100; }
/// (lot 0812D) The A and the B of condition `cond` (1 and 1: not an A:B).
inline void condAB(int cond, int& a, int& b) {
	static const int8_t kA[kCondsOld] = {0, 1, 2, 1, 2, 3, 1, 2, 3, 4, 0, 0};
	static const int8_t kB[kCondsOld] = {1, 2, 2, 3, 3, 3, 4, 4, 4, 4, 1, 1};
	if (cond >= kCondsOld && cond < kConds) {
		core::trigCondRatio(core::trigRatioCond(1, 5) + (cond - kCondsOld), a, b);
		return;
	}
	a = cond > 0 && cond < kCondsOld ? kA[cond] : 0;
	b = cond > 0 && cond < kCondsOld ? kB[cond] : 1;
}
/// Step `cond` plays on pass `pass` (0 = the first since the sequence started).
inline bool condPasses(int cond, int pass, bool fill = false, bool pre = true) {
	if (cond <= 0 || cond >= kConds)
		return true;
	if (cond == kCondLast)
		return core::lastLap();
	if (cond >= kCondFill)  // (lot 0812F) FILL, !FILL, PRE, !PRE
		return cond == kCondFill ? fill : cond == kCondNotFill ? !fill : cond == kCondPre ? pre : !pre;
	if (cond == 10)
		return pass == 0;
	if (cond == 11)
		return pass > 0;
	int a, b;
	condAB(cond, a, b);
	return pass % b == a - 1;
}
/// The locks a step carries (ids of CANOPEE: Canopee::lockKey()).
using StepLocks = core::LockList<8>;
// (lot 1512, verrous) Two pseudo locks over every id of the sound (Canopee's
// lock ids stop under 32000; lockTarget reads these as no setting): the step's
// ratchet (1..4) and velocity (1..127) on the passes of their condition, the
// step's own on the others ("RATCH x4 in 2:2"); the value is the byte / 255.
constexpr int kLockRatch = 32000, kLockVel = 32001;
constexpr bool pseudoLock(int id) { return id == kLockRatch || id == kLockVel; }
inline int pseudoByte(float v) { return static_cast<int>(std::lround(v * 255.f)); }
/// The locks of `l` whose condition fails on pass `pass` (a bit a place).
inline uint8_t locksOff(const StepLocks& l, int pass, bool fill, bool pre) {
	uint8_t off = 0;
	for (int i = 0; i < StepLocks::kMax; i++)
		if (l.id[i] >= 0 && l.cond[i] && !condPasses(l.cond[i], pass, fill, pre))
			off = static_cast<uint8_t>(off | (1u << i));
	return off;
}
/// `l` as it plays: the locks off taken out.
inline void locksPlayed(const StepLocks& l, uint8_t off, StepLocks& out) {
	out = l;
	for (int i = 0; i < StepLocks::kMax; i++)
		if ((off >> i) & 1u)
			out.id[i] = -1;
}

struct Seq {
	// (2026-11-19, MIX) 64 steps, as FORET (32 before). A patch keeps writing
	// the first kSavedSteps whatever they hold, and the ones after only up to
	// the last that is not blank: a patch of before saves again as it was.
	// (lot 1212, longueurs) 128 steps: any length 1..128.
	static constexpr int kSteps = 128;
	static constexpr int kSavedSteps = 32;
	static constexpr int kNotes = 6;
	static constexpr int kMicroMax = 12;  // +- 1/24 of a step
	static constexpr int kRatchMax = 4;
	/// (2026-11-17, SONS3 jeu) HUMAN (core/Feel.hpp), set by the module: the
	/// weight of each step, its place to Core's ticks (CANOPEE counts in ticks).
	core::feel::Params feel;
	int feelLane = 0;
	float humanVel = 1.f;
	float humanLate = 0.f;  // (FIX2) of a tick, the strike's notes late (sinkLate)
	struct Step {
		int8_t note[kNotes] = {-1, -1, -1, -1, -1, -1};
		uint8_t vel = 100;
		int count = 0;
		// The grammar of the steps (2026-10-25). The defaults are the step of
		// before: a patch saved earlier plays exactly as it did.
		uint8_t gate = 0;     // percent of the step, 0 = the sequence's Gate
		uint8_t prob = 100;   // percent
		uint8_t cond = 0;     // kCondNames
		int8_t micro = 0;     // 1/24 of a step, - early, + late
		uint8_t ratch = 1;    // notes in the step
		uint8_t slide = 0;    // played legato into the next step
		uint8_t tie = 0;      // the notes before go on through this one (2026-11-04: with
		                      // notes of its own too, a chord over a long one)
		uint8_t accent = 0;   // played at the full velocity
		uint8_t glide = 0;    // (lot 0812F, glisse) its locks slide to the next step's (SLIDE LOCK)
		StepLocks locks;      // eight settings of the sound locked on this step
		bool empty() const { return count == 0 && !tie; }
		/// (2026-11-19, MIX) Every field as a new step's (no note, no lock left).
		bool blank() const {
			static const Step kNew;
			if (count != kNew.count || vel != kNew.vel || gate != kNew.gate || prob != kNew.prob || cond != kNew.cond || micro != kNew.micro
			    || ratch != kNew.ratch || slide != kNew.slide || tie != kNew.tie || accent != kNew.accent
			    || glide != kNew.glide)
				return false;
			for (int k = 0; k < kNotes; k++)
				if (note[k] != kNew.note[k])
					return false;
			for (int k = 0; k < StepLocks::kMax; k++)
				if (locks.id[k] != kNew.locks.id[k] || locks.value[k] != kNew.locks.value[k])
					return false;
			return true;
		}
	};
	/// (2026-11-19, MIX) How many steps of `st` (kSteps of them) a patch writes:
	/// kSavedSteps at least, then up to the last that is not blank.
	static int savedCount(const Step* st) {
		for (int i = kSteps - 1; i >= kSavedSteps; i--)
			if (!st[i].blank())
				return i + 1;
		return kSavedSteps;
	}
	Step step[kSteps];
	int length = 16;
	int rate = 3;          // 1/16
	/// (reanalyse 4, manques) DIRECTION (core/PlayDir.hpp), the machine's: set
	/// by the module; not saved here (Instrument "pushDir").
	int dir = 0;
	/// The step read at count `k` of the sequence (FORWARD: k % n).
	int dirStep(int64_t k, int n) const { return dir == 0 ? static_cast<int>(((k % n) + n) % n) : core::playDirIndex(dir, k, n, 0x5E9u); }
	float gate = 0.6f;
	float gateMod = 0.f;   // a MOD jack (Canopee::modPass), not saved
	/// The Gate as it plays: the setting and a MOD jack, 5-100 %.
	float gatePlayed() const {
		float g = gate + gateMod;
		return g < 0.05f ? 0.05f : (g > 1.f ? 1.f : g);
	}
	/// (v10) The Gate of the sequence before v10 (and a new one's): a step with
	/// a length of its own is played at that length times Gate / this (v8: every
	/// step a GEN writes has its own length, the Gate encoder and its MOD target
	/// did nothing after a GEN). At 60 % (the default, every GEN) as before. A patch of
	/// before v10 takes the Gate it was saved with (it did nothing then): as it was.
	static constexpr float kGateRef = 0.6f;
	float gateRef = kGateRef;
	/// The gate of step `s` as it plays, 5-100 % of the step.
	float stepGate(const Step& s) const {
		float g = s.gate ? static_cast<float>(s.gate) / 100.f * (gatePlayed() / gateRef) : gatePlayed();
		return g < 0.05f ? 0.05f : (g > 1.f ? 1.f : g);
	}
	bool playing = false;  // follows Core's Play once armed
	bool record = false;
	// (2026-11-05, the charter § live 4) FILL held: every step that plays is
	// struck twice at least (a ratchet of two), its probability passed over.
	// Nothing written into the steps; not saved.
	bool fill = false;
	bool condPre = true;      // (lot 0812F, glisse) PRE: the last conditional step's result
	core::DiceMemo diceMemo;  // (lot 0812F, glisse, G7) what the dice decided (FREEZE)
	// (lot 1512, verrous) The locks of the step that plays and of the next one
	// (its slide) as their conditions leave them on this pass; the velocity of a
	// VEL lock that plays (-1: the step's own); what the conditions of the locks
	// decided the last time each step was decided (a bit a place), for FREEZE.
	StepLocks lockPlay, lockNextPlay;
	int strikeVel = -1;
	uint8_t lockSeen[kSteps] = {}, lockPlayed[kSteps] = {};
	float swing = 0.f;     // (final) Core's swing, 0..1, set at each tick (not saved)
	// (corr2 melodie, M14, contract 3) a step written late (MICRO) on a step Core's swing moves:
	// the larger of the two, not their sum (Canopee::swingMax, a new module); false: the sum
	bool swingMax = false;
	int cursor = 0;        // step-record position (and the one shown)
	int at = -1;           // the step playing
	// The notes sounding, each with the tick its gate falls (2026-11-04: a
	// chord written over a long one plays with it, each note ends on its own).
	static constexpr int kSound = kNotes * 2;
	int sounding[kSound];
	int64_t soundOff[kSound] = {};
	int soundingCount = 0;
	bool legatoNext = false;  // the step sounding slides into the next one
	// Ratchets in progress: the step, the next hit, how many, from where.
	int ratchStep = -1, ratchHit = 0, ratchCount = 1;
	int64_t ratchBase = 0;
	// The passes of the sequence (the conditions), and the dice (PROB).
	int pass = 0;
	int64_t lastPos = -1;
	uint32_t dice = 0x2545F491u;
	// Step recording: the chord being gathered while keys are down.
	int gather[kNotes];
	int gathered = 0, gatherVel = 100, down = 0;
	// (2026-11-22) RECORD into an empty line, the clock running (core/RecTake.hpp):
	// a take over the longest span of whole bars, its length set when Record
	// goes off (the bars played, 1, 2, 4...). Not saved (a take ends with Record).
	bool takeArmed = false;  // Record just turned on: the first note decides (empty line = a take)
	bool take = false;
	int64_t takeFirst = -1, takeLast = -1;  // the absolute steps of the first / last note
	int takeLenBefore = 16;
	int64_t lastTick = -1;  // (lot 1212, longueurs) the last tick of Core seen (onTick), not saved
	Step takeScratch[kSteps];  // (lot 1212) the fold of a FREE take (not on the audio thread's stack)
	// (lot 2012, record) A note recorded live, the clock running: the step it
	// went to and the tick it was pressed (its length written when it is let
	// go: the step's gate, ties after it); the hand already played it, so the
	// strike of that step on the very tick of the press is skipped (no double).
	// The notes a full step could not take (kNotes) are counted. Not saved.
	int16_t recAt[128];
	int64_t recOnTick[128];
	int recGuardStep = -1;
	int64_t recGuardTick = -1;
	int recDropped = 0, recWritten = 0;
	uint8_t recTouched[kSteps] = {};  // the steps the take wrote notes into (CH+MEL: chords to CHORDS)
	// (lot2012 canopee2) Set by Canopee before each recordOn: the sound edited plays MONO /
	// LEGATO. Then a note recorded while the one before is still held (played legato) on
	// another step: the held note's step slides into it (Step::slide, as a 303's slide);
	// a note let go first, or on the same step (a chord): no slide. POLY: never. Not saved.
	bool recSlides = false;
	int recSlid = 0;  // the slides a take wrote (the tools count them)
	Seq() {
		for (int i = 0; i < 128; i++) {
			recAt[i] = -1;
			recOnTick[i] = 0;
		}
	}

	bool used(int i) const { return i >= 0 && i < kSteps && step[i].count > 0; }
	bool any() const {
		for (int i = 0; i < length; i++)
			if (step[i].count)
				return true;
		return false;
	}
	void clearStep(int i) {
		if (i < 0 || i >= kSteps)
			return;
		step[i] = Step();
	}
	void clearAll() {
		for (int i = 0; i < kSteps; i++)
			clearStep(i);
		cursor = 0;
	}
	void addTo(int i, int note, int vel) {
		if (i < 0 || i >= kSteps || note < 0 || note > 127)
			return;
		Step& s = step[i];
		s.tie = 0;
		for (int k = 0; k < s.count; k++)
			if (s.note[k] == note)
				return;
		if (s.count < 0 || s.count >= kNotes)  // (v10) a count out of its table writes nothing (-Wstringop-overflow)
			return;
		s.note[s.count++] = static_cast<int8_t>(note);
		s.vel = static_cast<uint8_t>(vel < 1 ? 1 : (vel > 127 ? 127 : vel));
	}
	/// A note added by hand over a long note (2026-11-04): a tie step keeps its
	/// tie, the long note goes on under it. Elsewhere as addTo().
	void addOver(int i, int note, int vel) {
		if (i < 0 || i >= kSteps)
			return;
		uint8_t tie = step[i].tie;
		addTo(i, note, vel);
		step[i].tie = tie;
	}
	/// The step that starts the long note step `i` is part of (itself when it
	/// is not a tie), -1 when the ties go back to no note.
	int headOf(int i) const {
		if (i < 0 || i >= kSteps)
			return -1;
		if (!step[i].tie)
			return step[i].count > 0 ? i : -1;
		int n = len(), k = i;
		for (int j = 1; j < n; j++) {
			k = (k + n - 1) % n;
			if (step[k].count > 0)
				return k;
			if (!step[k].tie)
				return -1;
		}
		return -1;
	}
	/// A long note erased in one go (2026-11-04): its first step and every tie
	/// after it; a chord written over it keeps its notes, its tie off.
	/// Returns how many steps changed.
	int eraseLong(int head) {
		if (head < 0 || head >= kSteps)
			return 0;
		int n = len(), changed = 1;
		clearStep(head);
		for (int j = 1; j < n; j++) {
			Step& t = step[(head + j) % n];
			if (!t.tie)
				break;
			changed++;
			if (t.count > 0) {
				t.tie = 0;  // its own notes stay, they start on their own
				break;      // the ties after it are its own
			}
			clearStep((head + j) % n);
		}
		return changed;
	}
	/// A short tap on a step, or Delete + step (2026-11-04): a chord over a
	/// long note = its notes off, the long note goes on; a step of a long note
	/// (its start or any tie of its tail) = the whole long note, in one go;
	/// any other step = that step.
	void eraseTap(int i) {
		if (i < 0 || i >= kSteps)
			return;
		Step& s = step[i];
		if (s.tie && s.count > 0) {
			s.count = 0;
			std::memset(s.note, -1, sizeof(s.note));
			return;
		}
		int h = headOf(i);
		if (h >= 0)
			eraseLong(h);
		else
			clearStep(i);
	}
	/// (28/12) The notes of `head` last up to step `last`, no further: the rests on the way become ties, the next
	/// written step stops it; past `last` its ties go (a chord over it starts on its own).
	void holdTo(int head, int last) {
		if (head < 0 || head >= kSteps || last < head || step[head].count == 0)
			return;
		const int end = head < len() ? len() : static_cast<int>(kSteps);
		for (int k = head + 1; k <= last && k < end; k++) {
			if (step[k].tie)
				continue;
			if (step[k].count > 0)
				return;
			clearStep(k);
			step[k].tie = 1;
		}
		for (int k = last + 1; k < end && step[k].tie; k++) {
			if (step[k].count > 0) {
				step[k].tie = 0;
				break;
			}
			clearStep(k);
		}
	}
	/// The notes of step `i` replaced by `n` notes (a chord), its other settings kept.
	void setNotes(int i, const int* notes, int n, int vel) {
		if (i < 0 || i >= kSteps)
			return;
		Step& s = step[i];
		s.count = 0;
		std::memset(s.note, -1, sizeof(s.note));
		for (int k = 0; k < n; k++)
			addTo(i, notes[k], vel);
	}
	int stepTicks() const { return kRateTicks[rate < 0 ? 0 : (rate >= kRates ? kRates - 1 : rate)]; }
	int len() const { return length < 1 ? 1 : (length > kSteps ? kSteps : length); }
	/// (lot2012 mesure2b) A tick counted from the rack's meter's origin (the bar line where
	/// the meter last changed; 0 in a rack that never changed it: the tick itself), so that
	/// a line of the meter's bars starts on its bar lines.
	static int64_t meterTick(int64_t tick) { return tick - core::meter::current().origin; }

	/// A key played while Record is on. `running`: Core's clock; `tick` its tick.
	void recordOn(int note, int vel, bool running, int64_t tick) {
		if (!record)
			return;
		if (running) {
			if (takeArmed) {  // (2026-11-22) an empty line: a take, its length to the bar at the end
				takeArmed = false;
				if (!any())
					takeBegin();
			}
			int st = stepTicks();
			if (take) {  // (v1 coherence) the loop follows the bars played (core/RecTake.hpp)
				int64_t abs = (tick + st / 2) / st;
				int64_t f = takeFirst < 0 || abs < takeFirst ? abs : takeFirst, l = abs > takeLast ? abs : takeLast;
				int was = len();
				int grown = core::takeLoopLength(f, l, core::takeStepsPerBar(st), kSteps, was);
				for (int i = was; i < grown && i < kSteps; i++) {
					step[i] = step[i % was];  // what was heard there stays
					recTouched[i] = recTouched[i % was];
				}
				length = grown;
			}
			int64_t span = static_cast<int64_t>(st) * len();
			const int64_t mt = meterTick(tick);  // (lot2012 mesure2b)
			int64_t pos = ((mt % span) + span) % span;
			int64_t k = (pos + st / 2) / st;  // the nearest step
			int i = static_cast<int>(k % len());
			bool fresh = step[i].empty();
			// (lot 2012, record) A step full (kNotes) keeps its notes: this one is counted, not written.
			bool had = false;
			for (int n = 0; n < step[i].count && n < kNotes; n++)
				had = had || step[i].note[n] == note;
			if (!had && step[i].count >= kNotes)
				recDropped++;
			addOver(i, note, vel);  // over a long note: it goes on under (2026-11-04 fix; addTo cut it)
			if (fresh && i >= 0 && i < kSteps) {  // (2026-11-22) its micro-timing, in 1/24 of a step
				int micro = static_cast<int>(std::lround(static_cast<double>(pos - k * st) * 24.0 / st));
				step[i].micro = static_cast<int8_t>(micro < -12 ? -12 : (micro > 12 ? 12 : micro));
				step[i].gate = 0;  // (lot 2012, record) its length is written when the key is let go
			}
			bool in = false;
			for (int n = 0; i >= 0 && i < kSteps && n < step[i].count && n < kNotes; n++)
				in = in || step[i].note[n] == note;
			if (in && recSlides) {  // (lot2012 canopee2) legato: the held note slides into this one
				int prev = -1;
				for (int p = 0; p < 128; p++)
					if (p != note && recAt[p] >= 0 && (prev < 0 || recOnTick[p] >= recOnTick[prev]))
						prev = p;
				if (prev >= 0 && recAt[prev] != i && recAt[prev] < kSteps) {
					step[recAt[prev]].slide = 1;
					recSlid++;
				}
			}
			if (in) {
				recAt[note] = static_cast<int16_t>(i);
				recOnTick[note] = tick;
				recTouched[i] = 1;
				recGuardStep = i;
				recGuardTick = tick;
				recWritten++;
			}
			if (take) {
				int64_t abs = (tick + st / 2) / st;
				if (takeFirst < 0 || abs < takeFirst)
					takeFirst = abs;
				if (abs > takeLast)
					takeLast = abs;
			}
			return;
		}
		if (down == 0) {
			gathered = 0;
			gatherVel = vel;
		}
		down++;
		if (gathered < kNotes)
			gather[gathered++] = note;
	}
	void recordOff(bool running) {
		if (!record || running || down == 0)
			return;
		if (--down > 0)
			return;
		cursor = cursor < len() ? cursor : 0;  // (corr3) Length turned down since
		StepLocks kept = step[cursor].locks;
		clearStep(cursor);
		step[cursor].locks = kept;  // a chord written over a step keeps its locks
		for (int k = 0; k < gathered; k++)
			addTo(cursor, gather[k], gatherVel);
		advance();
	}
	void advance() { cursor = (cursor + 1) % len(); }
	/// (2026-11-22) Record on: the first note played with the clock running
	/// decides whether it is a take (the line empty) or an overdub.
	void recordArm() {
		takeArmed = true;
		take = false;
		recReset();
	}
	/// (lot 2012, record) A new take: nothing open, nothing counted.
	void recReset() {
		for (int i = 0; i < 128; i++)
			recAt[i] = -1;
		std::memset(recTouched, 0, sizeof(recTouched));
		recDropped = recWritten = 0;
		recSlid = 0;
		recGuardStep = -1;
		recGuardTick = -1;
	}
	/// (lot 2012, record) A note recorded live let go at `tick`: its length
	/// written into its step. Shorter than a step: the step's gate (5..100 %, the
	/// longest note of a chord wins); longer: ties on the empty steps after it
	/// (up to a step with notes of its own, never round the whole line), the
	/// rest as the gate.
	void recordRelease(int note, int64_t tick) {
		if (note < 0 || note > 127)
			return;
		const int i = recAt[note];
		recAt[note] = -1;
		if (i < 0 || i >= kSteps || tick < recOnTick[note])
			return;
		Step& s = step[i];
		bool in = false;
		for (int n = 0; n < s.count && n < kNotes; n++)
			in = in || s.note[n] == note;
		if (!in)
			return;  // erased or changed meanwhile
		const int st = stepTicks(), n = len();
		int64_t dur = tick - recOnTick[note];
		int64_t ties = dur / st;
		if (ties > n - 1)
			ties = n - 1;
		int written = 0;
		for (int j = 1; j <= ties; j++) {
			Step& t = step[(i + j) % n];
			if (t.count > 0)
				break;
			t.tie = 1;
			written++;
		}
		int64_t rest = written > 0 ? dur - static_cast<int64_t>(written) * st : dur;
		if (written > 0 && written < ties)
			rest = st;  // stopped by a step of its own: the last tie whole
		int g = static_cast<int>((rest * 100 + st / 2) / st);
		g = g < 5 ? 5 : (g > 100 ? 100 : g);
		if (written == 0 && s.gate != 0 && s.gate > g)
			g = s.gate;  // a chord: its longest note
		s.gate = static_cast<uint8_t>(g);
	}
	/// (lot 2012, record) Record off: the notes still held end here.
	void recordFlush(int64_t tick) {
		for (int note = 0; note < 128; note++)
			if (recAt[note] >= 0)
				recordRelease(note, tick);
	}
	void takeBegin() {
		take = true;
		takeFirst = takeLast = -1;
		takeLenBefore = length;
		length = core::takeStartLength(core::takeStepsPerBar(stepTicks()), kSteps);  // (v1 coherence) one bar, then it grows
	}
	/// Record off: a take gets the length of the bars it touched, what lies
	/// beyond folded onto it (the same place of the loop). True: a take ended.
	bool takeEnd(bool free = false) {
		takeArmed = false;
		if (!take)
			return false;
		take = false;
		if (takeFirst < 0) {  // nothing played: the length of before
			length = takeLenBefore;
			return true;
		}
		// (lot 1212, longueurs) FREE (Fixed Length + Record): the take ends on the
		// press, to the step (core/RecTake.hpp), what was heard folded in.
		if (free && lastTick >= 0) {
			const int st = stepTicks(), spb = core::takeStepsPerBar(st);
			const int n = core::takeFreeLength(takeFirst, (lastTick + st / 2) / st, spb, kSteps);
			if (n > 0) {
				core::takeFreeFold(step, takeScratch, len(), core::takeFreeBase(takeFirst, spb), n, Step());
				length = n;
				if (cursor >= n)
					cursor = 0;
				return true;
			}
		}
		// (v1 coherence) The loop grew with the notes: its length is the take's.
		const int l = len();
		if (cursor >= l)
			cursor = 0;
		return true;
	}
	void rest() {  // step recording: an empty step, the cursor moves on
		if (!record)
			return;
		cursor = cursor < len() ? cursor : 0;
		clearStep(cursor);
		advance();
	}
	void tieStep() {  // step recording: the step before goes on, the cursor moves on
		if (!record)
			return;
		cursor = cursor < len() ? cursor : 0;
		clearStep(cursor);
		step[cursor].tie = 1;
		advance();
	}

	/// The notes sounding let go (the locks stay).
	void release(NoteSink& sink) {
		for (int i = 0; i < soundingCount; i++)
			sink.sinkOff(sounding[i]);
		soundingCount = 0;
		legatoNext = false;
	}
	/// The notes whose gate has fallen let go, each on its own.
	void releaseDue(int64_t tick, NoteSink& sink) {
		int kept = 0;
		for (int i = 0; i < soundingCount; i++) {
			if (tick >= soundOff[i]) {
				sink.sinkOff(sounding[i]);
				continue;
			}
			sounding[kept] = sounding[i];
			soundOff[kept++] = soundOff[i];
		}
		if (kept == 0 && soundingCount > 0)
			legatoNext = false;
		soundingCount = kept;
	}
	/// The sequence stops: its notes go, its locks with them.
	void stop(NoteSink& sink) {
		release(sink);
		ratchStep = -1;
		pass = 0;
		lastPos = -1;
		sink.sinkLocks(nullptr);
	}
	/// Its offset from the grid, in ticks (MICRO, rounded to Core's ticks).
	static int microTicks(const Step& s, int st) {
		int m = s.micro < -kMicroMax ? -kMicroMax : (s.micro > kMicroMax ? kMicroMax : s.micro);
		float t = static_cast<float>(m) * static_cast<float>(st) / 24.f;
		return static_cast<int>(t >= 0.f ? t + 0.5f : t - 0.5f);
	}
	/// The length of a note of step `k` from its start, in ticks: its gate,
	/// the ties after it, or up to the next step when it slides.
	int64_t noteTicks(int k, int st) const {
		const Step& s = step[k];
		float g = stepGate(s);  // (v10) the Gate acts on steps with a length of their own
		g = g < 0.05f ? 0.05f : (g > 1.f ? 1.f : g);
		int64_t n = static_cast<int64_t>(g * static_cast<float>(st) + 0.5f);
		int ties = 0;
		for (int j = 1; j < len(); j++) {
			const Step& t = step[(k + j) % len()];
			if (!t.tie)  // a tie with a chord over it goes on too
				break;
			ties++;
		}
		if (ties > 0)
			n = static_cast<int64_t>(ties) * st + n;
		if (s.slide)
			n = static_cast<int64_t>(ties + 1) * st + 1;  // over the start of the next step
		return n < 1 ? 1 : n;
	}
	/// The notes of step `k` start now, their gate falling at `off` (legato
	/// from the step before when it slid; over the notes sounding when the
	/// step is a tie with a chord of its own).
	void strike(int k, NoteSink& sink, int64_t off) {
		const Step& s = step[k];
		int was[kSound], wasCount = soundingCount;
		for (int i = 0; i < soundingCount; i++)
			was[i] = sounding[i];
		bool legato = legatoNext;
		if (!legato && !s.tie)
			release(sink);
		if (legato)
			soundingCount = 0;
		else if (s.tie) {
			// Over a long note: the notes of this step that sound already start again.
			int kept = 0;
			for (int i = 0; i < soundingCount; i++) {
				bool mine = false;
				for (int n = 0; n < s.count; n++)
					mine = mine || s.note[n] == sounding[i];
				if (mine) {
					sink.sinkOff(sounding[i]);
					continue;
				}
				sounding[kept] = sounding[i];
				soundOff[kept++] = soundOff[i];
			}
			soundingCount = kept;
		}
		int vel = s.accent ? 127 : strikeVel > 0 ? strikeVel : s.vel;  // (lot 1512, verrous) a VEL lock
		if (humanVel != 1.f)  // (SONS3 jeu) HUMAN
			vel = std::max(1, std::min(127, static_cast<int>(std::lround(static_cast<float>(vel) * humanVel))));
		for (int i = 0; i < s.count && soundingCount < kSound; i++) {
			soundOff[soundingCount] = off;
			sounding[soundingCount++] = s.note[i];
			if (i == 0 && humanLate > 0.f)
				sink.sinkLate(humanLate);
			sink.sinkOn(s.note[i], vel);
		}
		if (humanLate > 0.f)
			sink.sinkLate(0.f);
		if (legato)  // the new notes are on: the old ones go (the same note goes on, untouched)
			for (int i = 0; i < wasCount; i++)
				sink.sinkOff(was[i]);
		legatoNext = false;
	}
	void onTick(int64_t tick, NoteSink& sink) {
		lastTick = tick;  // (lot 1212, longueurs) where a FREE take ends
		if (soundingCount > 0)
			releaseDue(tick, sink);
		int st = stepTicks();
		// A ratchet: the next hits of its step.
		if (ratchStep >= 0 && playing) {
			int64_t due = ratchBase + (static_cast<int64_t>(ratchHit) * st + ratchCount / 2) / ratchCount;
			if (tick >= due) {
				const Step& s = step[ratchStep];
				float g = stepGate(s);  // (v10) the Gate acts on steps with a length of their own
				int64_t sub = static_cast<int64_t>(g * static_cast<float>(st) / static_cast<float>(ratchCount) + 0.5f);
				strike(ratchStep, sink, tick + (sub < 1 ? 1 : sub));
				if (++ratchHit >= ratchCount)
					ratchStep = -1;
			}
		}
		if (!playing)
			return;
		int n = len();
		int64_t span = static_cast<int64_t>(st) * n;
		core::lapIs(span);  // (corrjeu) LAST
		const int64_t mt = meterTick(tick);  // (lot2012 mesure2b) the bars from the meter's origin
		int64_t pos = ((mt % span) + span) % span;
		const bool firstTick = lastPos < 0;  // (FIX2) an early step at the very start: on the grid
		if (lastPos >= 0 && pos < lastPos)
			pass++;
		lastPos = pos;
		int cur = static_cast<int>(pos / st);
		const int64_t base = (mt - pos) / st;  // (reanalyse 4) the count of the steps before this round
		if (pos % st == 0)
			at = dirStep(base + cur, n);
		// The step of now and the next one: either may be due, early or late.
		for (int dk = 0; dk <= 1; dk++) {
			int64_t grid = static_cast<int64_t>(cur + dk) * st;
			int k = dirStep(base + cur + dk, n);  // (reanalyse 4) FORWARD: (cur + dk) % n

			const Step& s = step[k];
			// (final) Core's swing on top of its MICRO (0 without swing).
			// (2026-11-17, SONS3 jeu) HUMAN: the player's place. (FIX2) No longer
			// rounded to the ticks (nothing moved under 50 %, then a whole tick,
			// 20.8 ms at 120 BPM): the tick before the place, and the rest of the
			// tick played late by the router (sinkLate, a sample's precision).
			core::feel::Hit hh;
			float late = 0.f;
			int micro = microTicks(s, st);
			if (feel.on()) {
				hh = core::feel::at(feel, feelLane, (tick - pos) / st + cur + dk);
				float m = static_cast<float>(micro) + hh.micro24 * static_cast<float>(st) / 24.f;
				float lim = static_cast<float>(st / 2);
				m = m < -lim ? -lim : (m > lim ? lim : m);
				micro = static_cast<int>(std::floor(m));
				late = m - static_cast<float>(micro);
				if (late < 0.02f)
					late = 0.f;
				if (firstTick && dk == 0 && micro < 0) {  // its tick is gone: on time
					micro = 0;
					late = 0.f;
				}
			}
			const int sw = swingDelay(tick - pos + grid, st, swing);
			if (pos != grid + (swingMax && sw > 0 ? (micro > sw ? micro : sw) : micro + sw))  // (corr2 melodie, M14)
				continue;
			humanVel = hh.vel;
			humanLate = late;
			if (s.count == 0 && s.locks.count() == 0)
				continue;  // a rest, or a tie: nothing new
			if (k == recGuardStep && tick == recGuardTick)
				continue;  // (lot 2012, record) written on this very tick by the hand that played it
			if (k == recGuardStep && tick > recGuardTick)
				recGuardStep = -1;
			int thisPass = pass + (cur + dk >= n ? 1 : 0);
			const bool preBefore = condPre;  // (lot 1512, verrous) PRE for the locks: the die of the step before
			if (s.cond) {  // (lot 0812F, glisse) FILL and PRE too; the dice noted (FREEZE)
				const bool ok = condPasses(s.cond, thisPass, fill, condPre);
				if (!condReadsPre(s.cond))
					condPre = ok;
				if (condIsDice(s.cond) && (!ok || s.prob >= 100 || fill))
					diceMemo.note(thisPass, k, ok);
				if (!ok)
					continue;
			}
			if (s.prob < 100 && !fill) {
				dice = dice * 1664525u + 1013904223u;
				const bool ok = static_cast<int>((dice >> 9) % 100u) < s.prob;
				if (stepIsDice(s.cond, s.prob))  // (corrjeu) BAKE: PROB is dice too
					diceMemo.note(thisPass, k, ok);
				if (!ok)
					continue;
			}
			// (lot 1512, verrous) A lock whose condition fails on this pass is as none
			// (the sound's value; a RATCH / VEL lock: the step's own). No condition:
			// the step's list itself, as before.
			const StepLocks* played = &s.locks;
			uint8_t off = 0;
			if (s.locks.anyCond()) {
				off = locksOff(s.locks, thisPass, fill, preBefore);
				locksPlayed(s.locks, off, lockPlay);
				played = &lockPlay;
				uint8_t seen = 0;
				for (int i = 0; i < StepLocks::kMax; i++)
					seen = static_cast<uint8_t>(seen | (s.locks.id[i] >= 0 && s.locks.cond[i] ? 1u << i : 0u));
				lockSeen[k] = seen;
				lockPlayed[k] = static_cast<uint8_t>(seen & ~off);
			}
			sink.sinkLocks(played);
			// (lot 0812F, glisse, G2) its locks slide to the next step's, over the step
			const StepLocks* glideTo = s.glide ? &step[dirStep(base + cur + dk + 1, n)].locks : nullptr;
			if (glideTo && glideTo->anyCond()) {  // (lot 1512, verrous) the next step's as its pass leaves them
				locksPlayed(*glideTo, locksOff(*glideTo, pass + (cur + dk + 1 >= n ? 1 : 0), fill, condPre), lockNextPlay);
				glideTo = &lockNextPlay;
			}
			sink.sinkGlide(glideTo, st);
			if (s.count == 0)
				continue;  // a step of locks alone
			int r = s.ratch < 1 ? 1 : (s.ratch > kRatchMax ? kRatchMax : s.ratch);
			strikeVel = -1;
			for (int i = 0; i < StepLocks::kMax; i++)  // (lot 1512, verrous) RATCH and VEL as locks
				if (pseudoLock(s.locks.id[i]) && !((off >> i) & 1u)) {
					const int b = pseudoByte(s.locks.value[i]);
					if (s.locks.id[i] == kLockRatch)
						r = b < 1 ? 1 : (b > kRatchMax ? kRatchMax : b);
					else
						strikeVel = b < 1 ? 1 : (b > 127 ? 127 : b);
				}
			if (fill && r < 2)
				r = 2;  // FILL: the step twice
			if (r > st)
				r = st;
			if (r > 1) {
				float g = stepGate(s);  // (v10) the Gate acts on steps with a length of their own
				int64_t sub = static_cast<int64_t>(g * static_cast<float>(st) / static_cast<float>(r) + 0.5f);
				strike(k, sink, tick + (sub < 1 ? 1 : sub));
				ratchStep = k;
				ratchHit = 1;
				ratchCount = r;
				ratchBase = tick;
			}
			else {
				strike(k, sink, tick + noteTicks(k, st));
				ratchStep = -1;
				legatoNext = s.slide != 0;
			}
		}
	}
};

}  // namespace canopee
