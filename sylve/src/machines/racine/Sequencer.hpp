#pragma once
#include "../../core/StepOffset.hpp"
// RACINE: the step sequencer. Pure C++17, no Rack header.
//
// THE DATA MODEL (kept plain, so that it can be unified with FORET's later):
//
//   Pattern   64 steps and a length (1..64). A step lasts a sixteenth of Push
//             Core's clock; the steps are counted from the bar where the
//             transport started (or where a scene launched the pattern), so a
//             pattern stays on the bars and a length that does not divide the
//             bar turns against it.
//   Step      kind      REST, NOTE or TIE (a tie holds the note before)
//             degree    a degree of Core's mood from its root (0 = the root,
//                       7 = an octave up in a mood of seven notes): a line
//                       follows the mood and the root like everything else
//             octave    -2..+2, added
//             accent, slide (the note glides into the next one, no new attack)
//             prob      0..100 %, thrown with a seeded die
//             cond      a trig condition (kCondNames: 1:2 ... 4:4, FILL, !FILL,
//                       FIRST, !FIRST, PRE, !PRE)
//             micro     -12..+12 twenty-fourths of a step (early or late)
//             ratchet   1..4 notes in the step
//             gate      0 = the machine's Gate control, else 5..100 % of the step
//             vel       1..127 (100, the default, plays as the steps always did;
//                       2026-10-25, the unified charter: Shift + step = 40)
//             lock[8]   parameter locks: a control (an id of Params.hpp) and its
//                       value (0..255 over the control's range), for that step
//             env       -100..+100: the step's envelope (2026-11-02), around the
//                       sound's: below 0 shorter and tighter (a pluck), above 0
//                       longer and more open (a swell); 0 = the sound's own
//
// A pattern also says (2026-11-02) whether sound B plays a line of its own
// (dual: B's steps are the pattern of the same number in a second bank, see
// PushRacine.hpp), and what follows it: chainNext (a pattern 0..7, -1 = none)
// after chainTimes passes (1..16), so that 1 x3 > 2 x1 > 1 ... plays A-A-A-B.
//
// THE PLAYER. At every sixteenth of Core's clock the player decides the step
// that starts there (a late micro-timing included) and the step after it when
// that one is early, and hands timed events to a small queue counted in
// samples: NOTE ON (pitch, accent, slide), NOTE OFF, and STEP (the locks of a
// step take over at that sample, and stay until the next step). Ratchets and
// micro-timing are therefore placed to the sample, from the length of a step
// measured on the clock (the samples between two ticks).
#include "../../core/GrownSwitch.hpp"  // (corrfiltres)
#include "Params.hpp"
#include "../../theory/Theory.hpp"
#include "../../core/ChordFollow.hpp"  // (2026-11-05) wave 3: chord follow
#include "../../core/Feel.hpp"  // (2026-11-17, SONS3 jeu) HUMAN
#include "../../core/MeterGen.hpp"
#include "../../core/PlayDir.hpp"  // (reanalyse 4, manques) DIRECTION
#include "../../core/StepExtras.hpp"  // (lot 0812D, verrous) conditions, lock slide, roll shapes, freeze

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace racine {

constexpr int kSteps = 128;  // (lot 1212, longueurs) 64 before: any length 1..128
/// (lot 1212) The steps a patch always writes (the text of before); the ones
/// after them only when one of them holds something (PushXxx.hpp, pack()).
constexpr int kSavedSteps = 64;
constexpr int kLocks = 8;  // four in the patches saved before 2026-10-24 (PushRacine.hpp reads both)
// (patterns32, 2026-11-22) one pattern per rack scene, A1-D8 (core/ScenePages.hpp).
constexpr int kUserPatterns = 32;
constexpr int kLineSlot = kUserPatterns;  // the last buffer: the line launched from the Patterns view
/// (patterns32) Where slot `s` (0..kLineSlot) sits in the patch's lists: A1-A8
/// at 0-7 and the line at 8, as a patch of before has them; B1-D8 after (9-32).
/// An old patch reads as it was, an old RACINE reads the page A of a new one.
constexpr int slotToSaved(int s) { return s < 8 ? s : (s == kLineSlot ? 8 : s + 1); }
constexpr int savedToSlot(int j) { return j < 8 ? j : (j == 8 ? kLineSlot : j - 1); }

enum StepKind : uint8_t { ST_REST, ST_NOTE, ST_TIE };
enum Cond : uint8_t {
	C_ALWAYS, C_1_2, C_2_2, C_1_3, C_2_3, C_3_3, C_1_4, C_2_4, C_3_4, C_4_4,
	C_FILL, C_NOTFILL, C_FIRST, C_NOTFIRST, C_PRE, C_NOTPRE,
	// (lot 0812D, verrous, G3) Then the A:B of FORET's list that were missing
	// (1:5 .. 8:8, core/StepExtras.hpp), at the end: a pattern of before reads
	// the sixteen of before.
	C_RATIO58,
	C_LAST = C_RATIO58 + 5 + 6 + 7 + 8,  // (corrjeu) the last pass before another scene (core/StepExtras.hpp)
	C_COUNT
};
constexpr const char* kCondNames[C_COUNT] = {"ALWAYS", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4",
	"FILL", "!FILL", "FIRST", "!FIRST", "PRE", "!PRE",
	"1:5", "2:5", "3:5", "4:5", "5:5", "1:6", "2:6", "3:6", "4:6", "5:6", "6:6",
	"1:7", "2:7", "3:7", "4:7", "5:7", "6:7", "7:7", "1:8", "2:8", "3:8", "4:8", "5:8", "6:8", "7:8", "8:8", "LAST"};
/// (lot 0812D) The A and B of condition `c` (an A:B of the list; 0 and 0 otherwise).
inline void condAB(int c, int& a, int& b) {
	a = b = 0;
	if (c >= C_1_2 && c <= C_4_4) {
		static const int8_t ka[9] = {1, 2, 1, 2, 3, 1, 2, 3, 4}, kb[9] = {2, 2, 3, 3, 3, 4, 4, 4, 4};
		a = ka[c - C_1_2];
		b = kb[c - C_1_2];
	}
	else if (c >= C_RATIO58 && c < C_LAST)
		core::trigCondRatio(core::trigRatioCond(1, 5) + (c - C_RATIO58), a, b);
}
/// (lot 0812D, verrous, G7) The dice decide it (FREEZE writes it): A:B, PRE.
constexpr bool condIsDice(int c) { return (c >= C_1_2 && c <= C_4_4) || c == C_PRE || c == C_NOTPRE || (c >= C_RATIO58 && c < C_LAST); }

// (lot 1412, condverrou) Two pseudo locks at the bottom of the negative ids
// (PushRacine.hpp asserts that the X, insert and Y locks stop above them): the
// step's ratchet (1..4) and velocity (1..127) on the passes of their condition,
// the step's own on the others ("RATCH x4 in 2:2"); their byte is the value.
constexpr int kLockRatch = -128, kLockVel = -127;
// (lot1512 ondebasse) A lock of one of ONDE's settings: its id, the setting in Step::lockOnde.
constexpr int kLockOnde = -126;
// (lot2012 bend) A lock of the pitch bend (a step held + the strip): its byte is the
// bend, 128 + 8 x semitones (an eighth of a semitone, +-12); its settings sit in the
// step's lockOnde[] byte of its place (0 for every lock but ONDE's, so free here):
// bits 0-3 the range - 2 (+-2..+-12), bits 4-7 the shape: 0 FIXED, 1..7 GLIDE to the
// value in time 1..7, 8..14 RETURN to the centre in time 1..7. One a step at most;
// no such lock = the step plays as before.
constexpr int kLockBend = -125;
enum BendShape : int { BS_FIXED, BS_GLIDE, BS_RETURN, BS_COUNT };
constexpr int kBendTimes = 7;
constexpr float kBendTimeFrac[kBendTimes] = {1.f / 16.f, 1.f / 8.f, 1.f / 4.f, 3.f / 8.f, 1.f / 2.f, 3.f / 4.f, 1.f};  // of the step
constexpr const char* kBendTimeNames[kBendTimes] = {"1/16", "1/8", "1/4", "3/8", "1/2", "3/4", "1 step"};
constexpr const char* kBendShapeNames[BS_COUNT] = {"FIXED", "GLIDE", "RETURN"};
constexpr int kBendRangeMin = 2, kBendRangeMax = 12;
struct BendLock {
	float semis = 0.f;  // -12..+12, in eighths
	int range = kBendRangeMin;
	int shape = BS_FIXED;
	int time = 0;  // 1..kBendTimes (GLIDE, RETURN); 0 with FIXED
	static BendLock of(uint8_t value, uint8_t par) {
		BendLock b;
		b.semis = static_cast<float>(clampi(static_cast<int>(value) - 128, -96, 96)) / 8.f;
		b.range = clampi(kBendRangeMin + (par & 15), kBendRangeMin, kBendRangeMax);
		const int s = par >> 4;
		b.shape = s == 0 ? BS_FIXED : s <= kBendTimes ? BS_GLIDE : s <= 2 * kBendTimes ? BS_RETURN : BS_FIXED;
		b.time = b.shape == BS_FIXED ? 0 : (s - 1) % kBendTimes + 1;
		return b;
	}
	uint8_t value() const { return static_cast<uint8_t>(128 + clampi(static_cast<int>(std::lround(semis * 8.f)), -96, 96)); }
	uint8_t par() const {
		const int t = clampi(time, 1, kBendTimes);
		const int s = shape == BS_GLIDE ? t : shape == BS_RETURN ? kBendTimes + t : 0;
		return static_cast<uint8_t>((s << 4) | clampi(range - kBendRangeMin, 0, kBendRangeMax - kBendRangeMin));
	}
	/// The bend (semitones) `age` samples into a step of `len` samples.
	float at(double age, double len) const {
		if (shape == BS_FIXED)
			return semis;
		const double T = len * kBendTimeFrac[clampi(time, 1, kBendTimes) - 1];
		const float ph = T > 0.0 ? static_cast<float>(std::min(1.0, std::max(0.0, age / T))) : 1.f;
		return shape == BS_GLIDE ? semis * ph : semis * (1.f - ph);
	}
};
constexpr bool pseudoLock(int id) { return id == kLockRatch || id == kLockVel; }
#pragma pack(push, 1)
struct Lock {
	// -1 = none. (2026-11-13, ultime) -2 and under: a setting that is no
	// param (PushRacine.hpp xLockId: SEND A / B, LFO+, SUB+), its value 0..255
	// over its own range.
	int8_t param = -1;
	uint16_t value = 0;
};
#pragma pack(pop)

struct Step {
	uint8_t kind = ST_REST;
	int8_t degree = 0;
	int8_t octave = 0;
	uint8_t accent = 0, slide = 0;
	uint8_t prob = 100;
	uint8_t cond = C_ALWAYS;
	int8_t micro = 0;
	uint8_t ratchet = 1;
	uint8_t gate = 0;
	uint8_t vel = 100;  // 100 = as before velocities existed
	Lock lock[kLocks];
	int8_t env = 0;     // -100..+100: the step's envelope, 0 = the sound's (2026-11-02)
	// (lot 0812D, verrous) G2: the locks slide to the next step's over the
	// step; G6: the ratchet's shape (core::RollShape). Saved in the free bits
	// of the flags (bit 2, bits 3-5): a pattern of before reads 0.
	uint8_t glide = 0, roll = 0;
	// (corr rythme, C16) A half step off the degree (-1, 0, +1): the chromatic
	// approach of the walking bass (GEN WALKING, its fourth beat). Saved in bits
	// 6-7 of the flags: a pattern of before reads 0, as it played.
	// (clavier) +2: a note a MIDI keyboard played under a wide step of the scale.
	int8_t semi = 0;
	// (lot 1412, condverrou) The trig condition of each lock (its place in lock[]):
	// Cond, the list of the step's COND; C_ALWAYS = always, as every lock of
	// before. The step's says whether it plays, a lock's whether that lock takes
	// over on this pass. After every byte of before (Mutate.hpp hashes them only
	// when set); saved in the locks by key ("A_CUTOFF?=1"), only when set. A
	// place freed keeps its byte until a lock takes it (setLock clears it): only
	// the conditions of locks in use count.
	uint8_t lockCond[kLocks] = {};
	// (lot1512 ondebasse) VOICES POLY: the chord of the step, up to three notes over
	// its own, in semitones (0 = none). After every byte of before; hashed and saved
	// ("chords" in the patch) only when set: a line of before is the same.
	int8_t chord[3] = {0, 0, 0};
	bool hasChord() const { return chord[0] || chord[1] || chord[2]; }
	// (lot1512 ondebasse) ONDE's locks: a lock of id kLockOnde is the setting 1 + `lockOnde`
	// - 1 (PushRacine.hpp: of A, then of B); 0 for every other lock. The lock id space of a
	// byte made larger by it (old steps: all 0, the same bytes); saved by key only.
	uint8_t lockOnde[kLocks] = {};
	int ondeLockOf(int idx) const {
		for (int i = 0; i < kLocks; i++)
			if (lock[i].param == kLockOnde && lockOnde[i] == idx + 1)
				return i;
		return -1;
	}
	bool setOndeLock(int idx, float value) {
		int i = ondeLockOf(idx);
		if (i < 0) {
			for (int j = 0; j < kLocks && i < 0; j++)
				if (lock[j].param == -1)
					i = j;
			if (i >= 0)
				lockCond[i] = 0;
		}
		if (i < 0 || idx < 0 || idx > 254)
			return false;
		lock[i].param = static_cast<int8_t>(kLockOnde);
		lockOnde[i] = static_cast<uint8_t>(idx + 1);
		lock[i].value = core::packStep(value);
		return true;
	}

	bool hasLocks() const {
		for (const Lock& l : lock)
			if (l.param != -1)
				return true;
		return false;
	}
	/// The lock of `param`, -1 if none. (lot2012 bend) ONDE's locks all have the id
	/// kLockOnde: -1 for it (it would be the first of them), ondeLockOf() finds each.
	int lockOf(int param) const {
		if (param == kLockOnde)
			return -1;
		for (int i = 0; i < kLocks; i++)
			if (lock[i].param == param)
				return i;
		return -1;
	}
	/// Locks `param` to `value` (0..1 over its range). False: eight locks already.
	bool setLock(int param, float value) {
		int i = lockOf(param);
		if (i < 0) {
			for (int j = 0; j < kLocks && i < 0; j++)
				if (lock[j].param == -1)
					i = j;
			if (i >= 0)
				lockCond[i] = 0;  // (lot 1412, condverrou) a new lock: always
		}
		if (i < 0)
			return false;
		lock[i].param = static_cast<int8_t>(param);
		lockOnde[i] = 0;  // (lot1512 ondebasse)
		lock[i].value = core::packStep(value);
		return true;
	}
	/// (lot2012 bend) The bend lock's place (-1: none), and setting it. False: eight locks already.
	int bendLockOf() const { return lockOf(kLockBend); }
	BendLock bendLock(int i) const { return BendLock::of(lock[i].value, lockOnde[i]); }
	bool setBendLock(const BendLock& b) {
		if (!setLock(kLockBend, 0.f))
			return false;
		const int i = lockOf(kLockBend);
		lock[i].value = b.value();
		lockOnde[i] = b.par();
		return true;
	}
	void clearBendLock() {
		const int i = lockOf(kLockBend);
		if (i >= 0)
			lock[i] = Lock(), lockCond[i] = 0, lockOnde[i] = 0;
	}
	void clearLocks() {
		for (Lock& l : lock)
			l = Lock();
		for (uint8_t& c : lockCond)
			c = 0;
		for (uint8_t& o : lockOnde)  // (lot1512 ondebasse)
			o = 0;
	}
	/// (lot 1412, condverrou) A lock of the step has a condition (its pad pulses).
	bool lockConditional() const {
		for (int i = 0; i < kLocks; i++)
			if (lock[i].param != -1 && lockCond[i] != C_ALWAYS)
				return true;
		return false;
	}
	/// The condition of the lock of `param` (C_ALWAYS: none, or no lock).
	int condOfLock(int param) const {
		int i = lockOf(param);
		return i >= 0 ? static_cast<int>(lockCond[i]) : static_cast<int>(C_ALWAYS);
	}
	/// (lot2012 bend) The condition of ONDE's lock of setting `idx` (each its own).
	int condOfOndeLock(int idx) const {
		int i = ondeLockOf(idx);
		return i >= 0 ? static_cast<int>(lockCond[i]) : static_cast<int>(C_ALWAYS);
	}
	/// A pseudo lock (kLockRatch, kLockVel) to `v` (its byte). False: eight locks already.
	bool setPseudo(int param, int v) {
		if (!setLock(param, 0.f))
			return false;
		lock[lockOf(param)].value = static_cast<uint8_t>(param == kLockRatch ? clampi(v, 1, 4) : clampi(v, 1, 127));
		return true;
	}
	/// Back to a plain step, its note kept.
	void plain() {
		accent = slide = 0;
		prob = 100;
		cond = C_ALWAYS;
		micro = 0;
		ratchet = 1;
		gate = 0;
		vel = 100;
		env = 0;
		glide = roll = 0;  // (lot 0812D)
		clearLocks();
	}
};

/// (lot 1212, longueurs) A step as a new one is, every byte (nothing written).
inline bool blankStep(const Step& s) {
	static const Step kNew;
	return std::memcmp(&s, &kNew, sizeof(Step)) == 0;
}

constexpr int kEnvMax = 100;
constexpr int kChainTimesMax = 16;

struct Pattern {
	Step step[kSteps];
	uint8_t length = 16;
	// (2026-11-02) Sound B plays its own line (the pattern of the same number
	// in the second bank), and the pattern that follows this one.
	uint8_t dual = 0;
	int8_t chainNext = -1;    // 0..kUserPatterns-1, -1 = none
	uint8_t chainTimes = 1;   // passes before it, 1..kChainTimesMax
	bool chainAny = false;    // (reanalyse 4, manques) "?": at random in the pool (chainNext: the one tapped)
	bool chained() const { return chainNext >= 0 && chainNext < kUserPatterns; }
	/// The settings that are not steps (DUO, the chain) from `o`: a line drawn
	/// or loaded into a pattern replaces its steps, not what follows it.
	void metaFrom(const Pattern& o) {
		dual = o.dual;
		chainNext = o.chainNext;
		chainTimes = o.chainTimes;
		chainAny = o.chainAny;
	}

	bool empty() const {
		for (int i = 0; i < length; i++)
			if (step[i].kind != ST_REST)
				return false;
		return true;
	}
	/// (2026-12-01) Something written on any of the kSteps steps, after the length
	/// too (empty() reads the length only, for the chain): a note, a tie, or
	/// the locks of a rest.
	bool written() const {
		for (const Step& s : step)
			if (s.kind != ST_REST || s.hasLocks())
				return true;
		return false;
	}
	void clear() {
		for (Step& s : step)
			s = Step();
		length = 16;
		dual = 0;
		chainNext = -1;
		chainTimes = 1;
		chainAny = false;
	}
	/// The steps once more after themselves (up to kSteps).
	bool makeDouble() {
		if (2 * length > kSteps)
			return false;
		for (int i = 0; i < length; i++)
			step[length + i] = step[i];
		length = static_cast<uint8_t>(2 * length);
		return true;
	}
};

/// The value of a lock, on the range of its control.
// (2026-11-13, ultime v2_a) A step's lock of FAMILY keeps the meaning it had in
// a patch of before: its byte was round(f * 255 / 18) when the families ended at
// X-MOD (18). The lot ultime added families at the end (19..), which stretched
// the range and moved every such lock to another family; now the eighteen of
// before keep their old byte, and a family after them takes a byte the old law
// never wrote (1 + f - 19: 1..13). Every other control: its range, as ever.
constexpr int kFamilyLockOld = 18;  // F_XMOD, the last family of before
inline int familyLockOldCode(int f) { return static_cast<int>(std::lround(static_cast<float>(f) * 255.f / kFamilyLockOld)); }
inline bool familyLockId(int id) { return id >= 0 && id < kParamCount && soundOfId(id) >= 0 && localOfId(id) == S_FAMILY; }
// (v2 moteurs) The bytes 1..13 end at family 31 (VIRUS, byte 13): the families
// after it take 15..27, the next gap the old law never wrote (it wrote 14 and 28).
constexpr int kFamilyLockSecond = kFamilyLockOld + 13;  // 31: the last family of the bytes 1..13
// (lot 2412 basses) They end at family 44; after it 29..42, the gap before the old law's 43.
constexpr int kFamilyLockThird = kFamilyLockSecond + 13;  // 44: the last family of the bytes 15..27
// (2026-12-25, moteurs 5) They end at family 58; after it 44..56, the gap before the old law's 57.
constexpr int kFamilyLockFourth = kFamilyLockThird + 14;  // 58: the last family of the bytes 29..42
inline int familyOfLockByte(int v) {
	int f = static_cast<int>(std::lround(static_cast<float>(v) * kFamilyLockOld / 255.f));
	if (familyLockOldCode(f) == v)
		return f;
	if (v >= 1 && v <= 13 && kFamilyLockOld + v < F_COUNT)
		return kFamilyLockOld + v;
	if (v >= 15 && v <= 27 && kFamilyLockSecond + v - 14 < F_COUNT)
		return kFamilyLockSecond + v - 14;
	if (v >= 29 && v <= 42 && kFamilyLockThird + v - 28 < F_COUNT)
		return kFamilyLockThird + v - 28;
	if (v >= 44 && v <= 56 && kFamilyLockFourth + v - 43 < F_COUNT)
		return kFamilyLockFourth + v - 43;
	return clampi(f, 0, F_COUNT - 1);
}
inline int familyLockByte(int f) {
	f = clampi(f, 0, F_COUNT - 1);
	return f <= kFamilyLockOld ? familyLockOldCode(f) : f <= kFamilyLockSecond ? f - kFamilyLockOld : f <= kFamilyLockThird ? 14 + f - kFamilyLockSecond : f <= kFamilyLockFourth ? 28 + f - kFamilyLockThird : 43 + f - kFamilyLockFourth;
}
static_assert(F_COUNT - 1 - kFamilyLockFourth <= 13, "the families after X-MOD take the bytes 1..13, 15..27, 29..42, then 44..56 of a lock");
/// (corrfiltres) FILTER: the filters of before keep their byte (core/GrownSwitch.hpp).
inline bool filterLockId(int id) { return id >= 0 && id < kParamCount && soundOfId(id) >= 0 && localOfId(id) == S_FILTER; }
inline float lockValue(const Lock& l, float base = 0.f) {
	if (familyLockId(l.param))
		return static_cast<float>(familyOfLockByte(l.value));
	if (filterLockId(l.param))
		return static_cast<float>(core::grownIndex(static_cast<float>(l.value) / 255.f, kFiltersOld, FT_COUNT));
	const Spec& s = spec(l.param);
	if (l.value > 255 && s.max > s.min)
		return s.min + (s.max - s.min) * core::stepPlay((base - s.min) / (s.max - s.min), core::unpackStep(l.value));
	return s.min + (s.max - s.min) * (l.value / 255.f);
}
/// (v2_a) What Step::setLock takes for control `id` at `v` (its units): 0..1
/// over its range, FAMILY by the byte above.
inline float lockNorm(int id, float v) {
	if (familyLockId(id))
		return static_cast<float>(familyLockByte(static_cast<int>(std::lround(v)))) / 255.f;
	if (filterLockId(id))
		return core::grownNorm(clampi(static_cast<int>(std::lround(v)), 0, FT_COUNT - 1), kFiltersOld);
	const Spec& s = spec(id);
	return s.max > s.min ? (v - s.min) / (s.max - s.min) : 0.f;
}

/// The ENV of a step (-100..+100) onto the controls `s` of one sound (its
/// local ids): below 0 the two contours shorter and the sustain down (a pluck,
/// a tight 303 note), above 0 longer, the filter more open, the release
/// longer and, past half way, a slower attack (a swell). Relative to the sound,
/// so that the same step stays itself when the sound changes; 0 = nothing.
inline void stepEnvInto(float* s, int env) {
	if (env == 0)
		return;
	float e = clampf(static_cast<float>(env) / static_cast<float>(kEnvMax), -1.f, 1.f);
	s[S_DECAY] = clampf(s[S_DECAY] + 0.45f * e, 0.f, 1.f);
	s[S_ADECAY] = clampf(s[S_ADECAY] + 0.45f * e, 0.f, 1.f);
	if (e < 0.f) {
		s[S_SUSTAIN] = clampf(s[S_SUSTAIN] * (1.f + 0.9f * e), 0.f, 1.f);
		s[S_FSUSTAIN] = clampf(s[S_FSUSTAIN] * (1.f + 0.9f * e), 0.f, 1.f);
		s[S_RELEASE] = clampf(s[S_RELEASE] * (1.f + 0.6f * e), 0.f, 1.f);
	}
	else {
		s[S_ENVAMT] = clampf(s[S_ENVAMT] + 0.25f * e, 0.f, 1.f);
		s[S_RELEASE] = clampf(s[S_RELEASE] + 0.35f * e, 0.f, 1.f);
		if (e > 0.5f) {
			s[S_ATTACK] = clampf(s[S_ATTACK] + 0.6f * (e - 0.5f), 0.f, 1.f);
			s[S_FATTACK] = clampf(s[S_FATTACK] + 0.6f * (e - 0.5f), 0.f, 1.f);
		}
	}
}

/// The pitch of a step, volts: the degree in the mood from the root, the root
/// in octave 1 (A1 = 55 Hz for a root of A), plus the step's octave and the
/// transposition (degrees).
inline float stepVolts(const theory::Scale& scale, int root, int degree, int octave, int transpose) {
	int semis = theory::floorMod(root, 12) + theory::degreeToSemitone(scale, degree + transpose) + 12 * octave - 36;
	return static_cast<float>(semis) / 12.f;
}

// --- seeded dice -------------------------------------------------------------------------
inline uint32_t hash32(uint32_t x) {
	x ^= x >> 16;
	x *= 0x7feb352dU;
	x ^= x >> 15;
	x *= 0x846ca68bU;
	x ^= x >> 16;
	return x;
}
/// 0..99, the same for the same seed, pass and step.
inline int dice(uint32_t seed, int64_t pass, int step) {
	return static_cast<int>(hash32(seed * 2654435761u ^ hash32(static_cast<uint32_t>(pass) * 40503u + static_cast<uint32_t>(step) * 97u + 1u)) % 100u);
}

/// MUTATE: a variation of the pattern, the same for the same seed. `amount`
/// 0..1: how much changes. Notes move by a degree or two, an octave now and
/// then; accents and slides are moved; a rest may become a note next to its
/// neighbour, a note a rest; the first step of each beat stays as it is, so
/// that the line keeps its feet.
inline void mutate(Pattern& p, uint32_t seed, float amount) {
	uint32_t r = hash32(seed + 0x9E3779B9u);
	auto next = [&r]() {
		r ^= r << 13;
		r ^= r >> 17;
		r ^= r << 5;
		return static_cast<int>(r % 1000u);
	};
	int a = static_cast<int>(clampf(amount, 0.f, 1.f) * 1000.f);
	int lastNote = 0;
	for (int i = 0; i < p.length; i++) {
		Step& s = p.step[i];
		bool onBeat = i % 4 == 0;
		if (s.kind == ST_NOTE) {
			lastNote = s.degree;
			if (!onBeat && next() < a / 2) {
				static const int kMoves[6] = {-2, -1, 1, 2, -1, 1};
				s.degree = static_cast<int8_t>(clampi(s.degree + kMoves[next() % 6], -14, 21));
			}
			if (next() < a / 6)
				s.octave = static_cast<int8_t>(s.octave == 0 ? (next() % 2 ? 1 : -1) : 0);
			if (next() < a / 3)
				s.accent = !s.accent;
			if (next() < a / 5)
				s.slide = !s.slide;
			if (!onBeat && next() < a / 8)
				s.kind = ST_REST;
		}
		else if (s.kind == ST_REST && !onBeat && next() < a / 6) {
			s.kind = ST_NOTE;
			s.degree = static_cast<int8_t>(lastNote + (next() % 3) - 1);
			s.octave = 0;
			s.accent = next() < 300;
			s.slide = 0;
		}
	}
}

// --- the timed events ----------------------------------------------------------------------
struct Event {
	enum Type : uint8_t { NOTE_ON, NOTE_OFF, STEP } type = NOTE_ON;
	int32_t delay = 0;   // samples from now
	float pitch = 0.f;
	bool accent = false, slide = false;
	float vel = 1.f;     // the step's velocity / 100 (1 = as before)
	float len = 0.f;     // (lot 0812D, verrous) STEP: the step's length in samples (its locks slide over it)
	int8_t pattern = 0, step = -1;
	uint32_t serial = 0;  // the note an ON starts, the note an OFF ends: an OFF of a note gone does nothing
	// (corr2 rythme, R8) A walking line in chord follow: its place (core::chordFollowWalk,
	// 0 = none) and what its pitch is made of, so that a chord heard just after the
	// note starts (it changes on the bar line, CANOPEE may publish it a sample after)
	// tunes it again: pitch = lateBase + chordFollowWalk(late, ...) / 12.
	int8_t late = 0, lateDeg = 0, lateOct = 0, lateTr = 0, lateMode = 0, lateRoot = 0;
	int8_t lateChRoot = -1;     // the chord the pitch was read on (-1: none)
	uint16_t lateChMask = 0;
	float lateBase = 0.f;
	const theory::Scale* lateScale = nullptr;
	// (lot 1412, condverrou) STEP: the locks of the step (a bit a place) whose
	// condition failed on this pass, and those of the step after it (the slide).
	uint8_t lockOff = 0, nextOff = 0;
	int8_t chord[3] = {0, 0, 0};  // (lot1512 ondebasse) NOTE_ON: the step's chord (semitones over pitch)
};

struct Queue {
	static constexpr int kMax = 48;
	Event e[kMax];
	int count = 0;
	void clear() { count = 0; }
	void push(const Event& ev) {
		if (count < kMax)
			e[count++] = ev;
	}
	/// One sample: the events that are due, in the order they were pushed;
	/// f(Event) is called for each.
	template <class F>
	void advance(F&& f) {
		int keep = 0;
		for (int i = 0; i < count; i++) {
			if (e[i].delay <= 0)
				f(e[i]);
			else {
				e[i].delay--;
				e[keep++] = e[i];
			}
		}
		count = keep;
	}
};

/// What the player needs from Core and the machine at a sixteenth.
struct PlayContext {
	const theory::Scale* scale = &theory::mood(0);
	int root = 0;
	int transpose = 0;       // degrees
	float gate = 0.5f;       // the machine's Gate control, 0..1
	float samplesPerStep = 6.f * 1000.f;
	bool fill = false;
	int swingTicks = 0;      // how late Core's swing puts the off-beat sixteenths (ticks)
	// (2026-11-05) wave 3: chord follow (core/ChordFollow.hpp): OFF = as ever.
	int follow = core::CF_OFF;
	core::ChordNow chord;
	// (2026-11-17, SONS3 jeu) HUMAN (core/Feel.hpp): amount 0 = the player of before.
	core::feel::Params feel;
	int lane = 0;  // A's line 0, B's 1
	bool walkApproach = false;  // (corr2 rythme, R8) GEN's style walks: the fourth beat leads to the next chord
	/// How long the step of `sixteenth` really lasts, the swing counted.
	float stepLength(int64_t sixteenth) const {
		int d = sixteenth % 2 ? -swingTicks : swingTicks;
		return samplesPerStep * static_cast<float>(6 + d) / 6.f;
	}
};

// --- (2026-11-16) THE GESTURES OF THE LINE --------------------------------------------------
// Played, never written: the pads of Track bend how the line that plays is
// read. Nothing set (the default) = the player of before, sample for sample.
//   energy   0 ROOT (the first note of each beat, on the bar's first note),
//            1 LIGHT (the first note of each beat and the even sixteenths),
//            2 FULL (the line as written), 3 BUSY (a soft ghost of the note
//            before on the odd sixteenths left empty)
//   speed    1 HALF (a step lasts two sixteenths), 2 DOUBLE (two steps a sixteenth)
//   reverse  the line read backwards (a held note still starts with its attack)
//   holes    every other note falls
//   loop     the line turns on `loop` sixteenths from loopStart (4 = a beat,
//            2, 1; loopRatchet 2 = thirty-seconds), and comes back in place
struct Perform {
	uint8_t energy = 2;
	uint8_t speed = 0;
	bool reverse = false, holes = false;
	uint8_t loop = 0, loopRatchet = 1;
	int loopStart = 0;
	bool active() const { return energy != 2 || speed != 0 || reverse || holes || loop != 0; }
};
/// Step `i` of `pat` as ENERGY and HOLES leave it.
inline Step performView(const Pattern& pat, int i, const Perform& pf) {
	const int L = clampi(pat.length, 1, kSteps);
	i = ((i % L) + L) % L;
	Step s = pat.step[i];
	// The note at `k` plays: ENERGY keeps it, HOLES too.
	auto keeps = [&](int k) {
		bool firstOfBeat = true;
		for (int j = (k / 4) * 4; j < k; j++)
			firstOfBeat = firstOfBeat && pat.step[j].kind != ST_NOTE;
		if (pf.energy == 0 && !firstOfBeat)
			return false;
		if (pf.energy == 1 && !firstOfBeat && k % 2 == 1)
			return false;
		if (pf.holes) {
			int ordinal = 0;
			for (int j = 0; j < k; j++)
				ordinal += pat.step[j].kind == ST_NOTE;
			if (ordinal % 2 == 1)
				return false;
		}
		return true;
	};
	if (s.kind == ST_NOTE) {
		if (!keeps(i))
			return Step();
		if (pf.energy == 0) {
			// The bar's first note: its pitch, plain.
			for (int j = (i / 16) * 16; j <= i; j++)
				if (pat.step[j].kind == ST_NOTE) {
					s.degree = pat.step[j].degree;
					break;
				}
			s.octave = 0;
			s.slide = 0;
			s.ratchet = 1;
		}
		return s;
	}
	if (s.kind == ST_TIE) {
		int k = i;
		while (k > 0 && pat.step[k].kind == ST_TIE)
			k--;
		return pat.step[k].kind == ST_NOTE && keeps(k) ? s : Step();
	}
	if (pf.energy == 3 && i % 2 == 1) {
		// BUSY: a ghost of the note before, soft, on an empty odd sixteenth.
		for (int d = 1; d < L; d++) {
			const Step& b = pat.step[((i - d) % L + L) % L];
			if (b.kind != ST_NOTE)
				continue;
			Step g;
			g.kind = ST_NOTE;
			g.degree = b.degree;
			g.octave = b.octave;
			g.vel = 50;
			return g;
		}
	}
	return s;
}
/// The index in `pat` of place `a` of the line as it is read (REVERSE: backwards).
inline int performIndex(const Pattern& pat, int64_t a, const Perform& pf) {
	const int L = clampi(pat.length, 1, kSteps);
	int k = static_cast<int>(((a % L) + L) % L);
	return pf.reverse ? L - 1 - k : k;
}
/// The step at place `a`, in the order of time.
inline Step performAt(const Pattern& pat, int64_t a, const Perform& pf) {
	const int L = clampi(pat.length, 1, kSteps);
	int i = performIndex(pat, a, pf);
	Step s = performView(pat, i, pf);
	if (pf.reverse) {
		// A held note backwards: its last tie is where it starts, its note where it ends.
		bool nextTie = i + 1 < L && performView(pat, i + 1, pf).kind == ST_TIE;
		if (s.kind == ST_TIE && !nextTie) {
			int k = i;
			while (k > 0 && pat.step[k].kind == ST_TIE)
				k--;
			Step n = performView(pat, k, pf);
			s = n.kind == ST_NOTE ? n : Step();
		}
		else if (s.kind == ST_NOTE && nextTie) {
			s = Step();
			s.kind = ST_TIE;
		}
		s.slide = 0;
	}
	return s;
}

struct Player {
	Pattern* bank = nullptr;  // kUserPatterns + 1 patterns
	const Perform* perf = nullptr;  // (2026-11-16) the gestures of the line, nullptr = none
	int64_t sixteenthNow = 0;       // the sixteenth decided last
	int playing = 0;          // the pattern that plays
	int queued = -1;          // the one that starts when this one ends
	int64_t origin16 = 0;     // the sixteenth the steps are counted from
	int64_t passStart = 0;    // the sixteenth the pattern that plays started at
	uint32_t seed = 1;        // of the probabilities
	bool held = false;        // a note of the sequencer is up
	bool slideOn = false;     // the note that is up slides into the next one
	bool pre = true;          // the result of the last conditional step (PRE)
	int stepNow = -1;         // the step that last started
	int64_t passNow = 0;      // how many times the pattern has come round since it started
	uint32_t serialNow = 0;   // the last note started
	float humanVel = 1.f;     // (2026-11-17, SONS3 jeu) HUMAN: the weight of the step fired
	bool chains = true;       // follows the chain of the patterns (B's player mirrors A's instead)
	/// (reanalyse 4, manques) DIRECTION of the steps (core/PlayDir.hpp), set by
	/// the module: FORWARD = as ever. The play page's REVERSE (perf) goes over it.
	int dir = 0;
	Queue queue;
	core::DiceMemo diceMemo;  // (lot 0812D, verrous, G7) what the dice decided, step by step (FREEZE)
	int dicePat = -1;     // the pattern they were noted in
	// (lot 1412, condverrou) What the conditions of the locks decided the last time
	// each step was decided (a bit a place; `lockSeen` = decided), for FREEZE.
	uint8_t lockSeen[kSteps] = {}, lockPlayed[kSteps] = {};

	/// The pattern that follows `p` once it has played `passes` times: its
	/// chain (2026-11-02), -1 = it goes on.
	int chainAfter(int p, int64_t passes) const {
		if (!chains || p < 0 || p >= kUserPatterns)
			return -1;
		const Pattern& pat = bank[p];
		if (!pat.chained() || passes < clampi(pat.chainTimes, 1, kChainTimesMax))
			return -1;
		int n = pat.chainAny ? chainAnyOf(p, passStart) : pat.chainNext;
		// (v10) A chain to an empty pattern goes on with the one that plays, as
		// LIANE's ("CHAIN: PATTERN A2 empty, goes on"; v8: RACINE fell silent).
		if (n >= 0 && n < kUserPatterns && bank[n].empty()) {
			chainSkipped = n;
			return -1;
		}
		return n;
	}
	/// (2312 chaine) The pattern the chain starts on `sixteenth`, -1 = none (onSixteenth's rule).
	int chainDue(int64_t sixteenth) const {
		if (queued >= 0 || playing < 0 || playing >= kUserPatterns || sixteenth <= passStart)
			return -1;
		const int len = clampi(bank[playing].length, 1, kSteps);
		return (sixteenth - passStart) % len == 0 ? chainAfter(playing, (sixteenth - passStart) / len) : -1;
	}
	/// (corrjeu) LAST: the sixteenths left before the chain (or the pattern waiting for the
	/// end of this one) brings another pattern, 0 = none.
	int64_t chainLeft16() const {
		if (!bank || playing < 0 || playing >= kUserPatterns || sixteenthNow < passStart)
			return 0;
		const Pattern& pat = bank[playing];
		const int len = clampi(pat.length, 1, kSteps);
		const int64_t pos = sixteenthNow - passStart;
		if (queued >= 0)
			return queued == playing ? 0 : len - pos % len;
		if (!chains || !pat.chained() || (pat.chainNext == playing && !pat.chainAny))
			return 0;
		const int to = pat.chainAny ? anyDue() : pat.chainNext;
		if (to >= 0 && to < kUserPatterns && bank[to].empty())
			return 0;  // chainAfter: an empty pattern, this one goes on
		const int64_t left = static_cast<int64_t>(clampi(pat.chainTimes, 1, kChainTimesMax)) * len - pos;
		return left > 0 ? left : len - pos % len;
	}
	/// (lot 0812C, gestes, E8) "?": the pattern the end of this pass goes to
	/// (its last pass: the same draw as chainAfter's then), -1 none.
	int anyDue() const {
		if (!chains || !bank || playing < 0 || playing >= kUserPatterns)
			return -1;
		const Pattern& pat = bank[playing];
		if (!pat.chained() || !pat.chainAny || passNow + 1 < clampi(pat.chainTimes, 1, kChainTimesMax))
			return -1;
		return chainAnyOf(playing, passStart);
	}
	mutable int chainSkipped = -1;  // (v10) the empty pattern a chain skipped (the surface says it, then -1)
	/// (reanalyse 4, manques) "?": a pattern of the pool of `p` (the one tapped
	/// and every pattern of the chains, never `p`), drawn from the pass that
	/// ends (`start`: its first sixteenth): asked twice, the same answer.
	int chainAnyOf(int p, int64_t start) const {
		uint32_t pool = 0;
		for (int k = 0; k < kUserPatterns; k++)
			if (bank[k].chained()) {
				pool |= 1u << k;
				pool |= 1u << bank[k].chainNext;
			}
		pool &= ~(1u << p);
		int n = 0;
		for (int k = 0; k < kUserPatterns; k++)
			n += static_cast<int>((pool >> k) & 1u);
		if (n == 0)
			return -1;
		uint32_t h = static_cast<uint32_t>(start) * 0x9E3779B1u ^ static_cast<uint32_t>(p) * 0x85EBCA77u;
		h ^= h >> 15;
		h *= 0x2C1B3C6Du;
		h ^= h >> 13;
		int pick = static_cast<int>(h % static_cast<uint32_t>(n));
		for (int k = 0; k < kUserPatterns; k++)
			if ((pool >> k) & 1u) {
				if (pick == 0)
					return k;
				pick--;
			}
		return -1;
	}


	void restart() {
		origin16 = 0;
		passStart = 0;
		held = slideOn = false;
		pre = true;
		stepNow = -1;
		passNow = 0;
		queue.clear();
	}
	/// The transport stopped: the note that is up comes down at once.
	void stop(Queue& out) {
		queue.clear();
		if (held) {
			Event off;
			off.type = Event::NOTE_OFF;
				off.serial = serialNow;
			out.push(off);
		}
		held = slideOn = false;
		stepNow = -1;
	}

	bool condition(int cond, int64_t pass, bool fill) const { return conditionWith(cond, pass, fill, pre); }
	/// (lot 1412, condverrou) The same with the result of PRE given.
	static bool conditionWith(int cond, int64_t pass, bool fill, bool pre) {
		switch (cond) {
			case C_1_2: return pass % 2 == 0;
			case C_2_2: return pass % 2 == 1;
			case C_1_3: return pass % 3 == 0;
			case C_2_3: return pass % 3 == 1;
			case C_3_3: return pass % 3 == 2;
			case C_1_4: return pass % 4 == 0;
			case C_2_4: return pass % 4 == 1;
			case C_3_4: return pass % 4 == 2;
			case C_4_4: return pass % 4 == 3;
			case C_FILL: return fill;
			case C_NOTFILL: return !fill;
			case C_FIRST: return pass == 0;
			case C_NOTFIRST: return pass != 0;
			case C_PRE: return pre;
			case C_NOTPRE: return !pre;
			case C_LAST: return core::lastLap();
			default: {
				int a, b;  // (lot 0812D, verrous, G3) 1:5 .. 8:8
				condAB(cond, a, b);
				return b > 0 ? pass % b == a - 1 : true;
			}
		}
	}
	/// (lot 1412, condverrou) The locks of `st` whose condition fails on pass
	/// `pass` (a bit a place): the step's list and pass counter, FILL, PRE.
	static uint8_t locksOff(const Step& st, int64_t pass, bool fill, bool pre) {
		uint8_t off = 0;
		for (int i = 0; i < kLocks; i++)
			if (st.lock[i].param != -1 && st.lockCond[i] != C_ALWAYS && !conditionWith(st.lockCond[i], pass, fill, pre))
				off = static_cast<uint8_t>(off | (1u << i));
		return off;
	}

	/// The step of `p` at `index`, decided now, its events `delay` samples
	/// ahead. `following`: the step after it (does it tie?).
	void fire(int p, int index, int64_t pass, const Step& following, int32_t delay, float stepLen, const PlayContext& c) {
		fireStep(bank[p].step[index], p, index, pass, following, delay, stepLen, c);
	}
	/// (2026-11-16) The same for step `st` as a gesture reads it (its locks
	/// stay those of the step written at `index`).
	void fireStep(const Step& st, int p, int index, int64_t pass, const Step& following, int32_t delay, float stepLen, const PlayContext& c) {
		Event step;
		step.type = Event::STEP;
		step.delay = delay;
		step.pattern = static_cast<int8_t>(p);
		step.step = static_cast<int8_t>(index);
		step.len = stepLen;  // (lot 0812D, verrous, G2)
		// (lot 1412, condverrou) The conditions of the locks: this pass, FILL, and PRE
		// as it is before the step decides (the die of the step before).
		core::lapIs(machine::kTicksPerStep * (p >= 0 && p < kUserPatterns ? clampi(bank[p].length, 1, kSteps) : kSteps));  // (corrjeu) LAST
		bool lockConds = false;
		for (int i = 0; i < kLocks; i++)
			lockConds = lockConds || (st.lock[i].param != -1 && st.lockCond[i] != C_ALWAYS);
		step.lockOff = lockConds ? locksOff(st, pass, c.fill, pre) : 0;
		bool plays = st.kind == ST_NOTE;
		if (plays && (st.cond != C_ALWAYS || st.prob < 100)) {
			bool ok = condition(st.cond, pass, c.fill);
			if (ok && st.prob < 100)
				ok = dice(seed, pass, index) < st.prob;
			if (st.cond != C_PRE && st.cond != C_NOTPRE)
				pre = ok;
			plays = ok;
			if (p >= 0 && p < kUserPatterns && index >= 0) {  // (lot 0812D, verrous, G7) FREEZE writes it
				if (dicePat != p) {
					diceMemo.clear();
					dicePat = p;
				}
				diceMemo.note(pass, index, ok);
			}
		}
		if (lockConds && p >= 0 && p < kUserPatterns && index >= 0 && index < kSteps) {  // (lot 1412, condverrou) FREEZE writes it
			if (dicePat != p) {
				diceMemo.clear();
				std::memset(lockSeen, 0, sizeof(lockSeen));
				dicePat = p;
			}
			uint8_t seen = 0;
			for (int i = 0; i < kLocks; i++)
				seen = static_cast<uint8_t>(seen | (st.lock[i].param != -1 && st.lockCond[i] != C_ALWAYS ? 1u << i : 0u));
			lockSeen[index] = seen;
			lockPlayed[index] = static_cast<uint8_t>(seen & ~step.lockOff);
		}
		// The step's event after its decision (no event in between: the same order
		// as before); the next step's locks with PRE as this one leaves it.
		step.nextOff = st.glide ? locksOff(following, pass, c.fill, pre) : 0;
		queue.push(step);
		// RATCH and VEL as locks (a lock off: the step's own).
		int stRatch = st.ratchet, stVel = st.vel;
		for (int i = 0; i < kLocks; i++)
			if (pseudoLock(st.lock[i].param) && !((step.lockOff >> i) & 1u)) {
				if (st.lock[i].param == kLockRatch)
					stRatch = st.lock[i].value;
				else
					stVel = st.lock[i].value;
			}
		float len = stepLen * (st.gate ? st.gate / 100.f : 0.1f + 0.9f * clampf(c.gate, 0.f, 1.f));
		bool holdOn = following.kind == ST_TIE;
		if (st.kind == ST_TIE) {
			// The note before goes on; it ends in this step unless the next
			// ties again, or this one slides.
			if (held && !(holdOn || st.slide || slideOn)) {
				Event off;
				off.type = Event::NOTE_OFF;
				off.serial = serialNow;
				off.delay = delay + static_cast<int32_t>(len);
				queue.push(off);
				held = false;
			}
			if (st.slide)
				slideOn = true;
			return;
		}
		if (!plays) {
			if (held) {
				Event off;
				off.type = Event::NOTE_OFF;
				off.serial = serialNow;
				off.delay = delay;
				queue.push(off);
			}
			held = slideOn = false;
			return;
		}
		// Follow the same beat projection as GEN. A line outside the meter
		// keeps its original 16-step phrasing, as in metergen::stepIsBeat.
		bool approach = false;
		if (c.walkApproach) {
			int role = index % 16;
			const int meterId = core::meter::id();
			const int bar = core::metergen::barSteps(meterId);
			if (bar != 16 && bank[p].length > 0 && bank[p].length % bar == 0)
				role = core::metergen::srcStep(meterId, index % bar);
			approach = role == 12 || (role > 12 && st.semi);
		}
		float pitch = st.semi ? static_cast<float>(st.semi) / 12.f : 0.f;  // (corr rythme, C16) 0: as before
		pitch += c.follow == core::CF_OFF ? stepVolts(*c.scale, c.root, st.degree, st.octave, c.transpose)
		              : static_cast<float>((approach ? core::chordFollowApproach : core::chordFollowSemis)(*c.scale, c.root, st.degree, st.octave, c.transpose, c.follow, c.chord)) / 12.f;  // (2026-11-05) wave 3  // (corr2 rythme, R8) the approach: to the next chord
		// (corr2 rythme, R8) a walking line in chord follow: the note can be tuned again
		const int8_t late = static_cast<int8_t>(c.walkApproach && c.follow != core::CF_OFF && c.scale ? (approach ? 2 : 1) : 0);
		int n = clampi(stRatch, 1, 4);  // (lot 1412, condverrou) the ratchet a lock may have set
		float sub = stepLen / static_cast<float>(n);
		for (int r = 0; r < n; r++) {
			Event on;
			if (late) {
				on.late = late;
				on.lateDeg = st.degree;
				on.lateOct = st.octave;
				on.lateTr = static_cast<int8_t>(c.transpose);
				on.lateMode = static_cast<int8_t>(c.follow);
				on.lateRoot = static_cast<int8_t>(c.root);
				on.lateScale = c.scale;
				on.lateChRoot = static_cast<int8_t>(c.chord.on ? c.chord.root : -1);
				on.lateChMask = c.chord.on ? c.chord.mask : 0;
				on.lateBase = static_cast<float>(st.semi + 0) / 12.f;
			}
			on.type = Event::NOTE_ON;
			on.serial = ++serialNow;
			// (lot 0812D, verrous, G6) the roll's shape: its pace, its velocity (FLAT: as before)
			on.delay = delay + static_cast<int32_t>(st.roll ? core::rollAt(st.roll, r, n) * stepLen : r * sub);
			on.pitch = pitch;
			on.accent = st.accent;
			on.vel = static_cast<float>(stVel) / 100.f * humanVel * (st.roll ? core::rollVel(st.roll, r, n) : 1.f);
			on.slide = r == 0 && held && slideOn;  // the note before slid into this one
			on.pattern = static_cast<int8_t>(p);
			on.step = static_cast<int8_t>(index);
			for (int k = 0; k < 3; k++)
				on.chord[k] = st.chord[k];  // (lot1512 ondebasse)
			queue.push(on);
			bool last = r == n - 1;
			if (!last || !(st.slide || holdOn)) {
				Event off;
				off.type = Event::NOTE_OFF;
				off.serial = serialNow;
				// (lot 0812D) a shaped roll: each note up to 90 % of its own gap at most
				float at = st.roll ? core::rollAt(st.roll, r, n) * stepLen : r * sub;
				float gap = st.roll ? (r + 1 < n ? core::rollAt(st.roll, r + 1, n) * stepLen : stepLen) - at : sub;
				off.delay = delay + static_cast<int32_t>(at + (n > 1 ? gap * std::min(len / stepLen, 0.9f) : len));
				queue.push(off);
			}
		}
		held = st.slide || holdOn;
		slideOn = st.slide;
	}

	/// The sixteenth `sixteenth` starts (with the swing of Core already in
	/// the tick it starts on). Decides its step, and the next one when that one
	/// is early.
	/// (2026-11-16) A sixteenth with a gesture on (Perform): the line read as
	/// the gesture says. The pattern that plays and its pass are decided already.
	void onSixteenthPerf(int64_t sixteenth, const PlayContext& c) {
		const Perform& pf = *perf;
		const Pattern& now = bank[playing];
		const int64_t pos = sixteenth >= passStart ? sixteenth - passStart : 0;
		const float stepLen = c.stepLength(sixteenth);
		auto at = [&](int64_t a) { return performAt(now, a, pf); };
		auto micro = [&](const Step& s) { return s.micro > 0 ? static_cast<int32_t>(s.micro * c.samplesPerStep / 24.f) : 0; };
		if (pf.loop > 0) {
			const int n = pf.loop;
			int64_t a = pf.loopStart + (((pos - pf.loopStart) % n) + n) % n;
			int64_t b = pf.loopStart + (((pos + 1 - pf.loopStart) % n) + n) % n;
			Step st = at(a);
			if (st.kind == ST_NOTE && pf.loopRatchet > 1)
				st.ratchet = pf.loopRatchet;
			stepNow = performIndex(now, a, pf);
			fireStep(st, playing, stepNow, passNow, at(b), 0, stepLen, c);
			return;
		}
		if (pf.speed == 1) {
			// HALF: a step every two sixteenths, twice as long.
			if (pos % 2)
				return;
			int64_t a = pos / 2;
			stepNow = performIndex(now, a, pf);
			fireStep(at(a), playing, stepNow, passNow, at(a + 1), 0, 2.f * stepLen, c);
			return;
		}
		if (pf.speed == 2) {
			// DOUBLE: two steps in a sixteenth.
			int64_t a = pos * 2;
			Step s0 = at(a), s1 = at(a + 1);
			stepNow = performIndex(now, a, pf);
			fireStep(s0, playing, stepNow, passNow, s1, 0, 0.5f * stepLen, c);
			fireStep(s1, playing, performIndex(now, a + 1, pf), passNow, at(a + 2), static_cast<int32_t>(0.5f * stepLen), 0.5f * stepLen, c);
			return;
		}
		Step st = at(pos);
		stepNow = performIndex(now, pos, pf);
		fireStep(st, playing, stepNow, passNow, at(pos + 1), micro(st), stepLen, c);
	}

	void onSixteenth(int64_t sixteenth, const PlayContext& c) {
		sixteenthNow = sixteenth;
		int64_t since = sixteenth >= origin16 ? sixteenth - origin16 : sixteenth;
		Pattern& pat = bank[playing];
		int len = clampi(pat.length, 1, kSteps);
		int index = static_cast<int>((sixteenth - passStart) % len);
		if (sixteenth < passStart)
			index = static_cast<int>(since % len);
		// The chain: after its passes, the next pattern waits (as a queued one).
		if (index == 0 && queued < 0 && sixteenth > passStart)
			queued = chainAfter(playing, (sixteenth - passStart) / len);
		if (index == 0 && queued >= 0 && sixteenth != passStart) {
			// The end of the pattern: the one waiting starts on its first step.
			playing = queued;
			queued = -1;
			passStart = sixteenth;
			passNow = 0;
		}
		Pattern& now = bank[playing];
		len = clampi(now.length, 1, kSteps);
		index = static_cast<int>((sixteenth - passStart) % len);
		passNow = (sixteenth - passStart) / len;
		const int64_t kNow = sixteenth >= passStart ? sixteenth - passStart : 0;  // (reanalyse 4) steps since the pass
		if (dir != 0)
			index = core::playDirIndex(dir, kNow, len, 0x8ACu);
		stepNow = index;
		if (perf && perf->active()) {  // (2026-11-16) a gesture of the line
			onSixteenthPerf(sixteenth, c);
			return;
		}
		// The step after this one, and the pattern it belongs to.
		bool wraps = dir != 0 ? (kNow + 1) % len == 0 : index + 1 >= len;  // (reanalyse 4) the pass ends
		int nextIndex = index + 1 < len ? index + 1 : 0;
		int nextPattern = playing;
		int64_t nextPass = passNow + (wraps ? 1 : 0);
		int upcoming = wraps ? (queued >= 0 ? queued : chainAfter(playing, passNow + 1)) : -1;
		if (upcoming >= 0) {
			nextPattern = upcoming;
			nextPass = 0;
		}
		int afterIndex = nextIndex + 1 < clampi(bank[nextPattern].length, 1, kSteps) ? nextIndex + 1 : 0;
		if (dir != 0) {  // (reanalyse 4) DIRECTION: the next steps in its order
			int nlen = clampi(bank[nextPattern].length, 1, kSteps);
			int64_t nk = upcoming >= 0 ? 0 : kNow + 1;
			nextIndex = core::playDirIndex(dir, nk, nlen, 0x8ACu);
			afterIndex = core::playDirIndex(dir, nk + 1, nlen, 0x8ACu);
		}
		const Step& st = now.step[index];
		const Step& following = bank[nextPattern].step[nextIndex];
		const Step& afterNext = bank[nextPattern].step[afterIndex];

		// (2026-11-17, SONS3 jeu) HUMAN: the player's place (early too) and weight.
		float microNow = st.micro, microNext = following.micro;
		float velNow = 1.f, velNext = 1.f;
		if (c.feel.on()) {
			int role = c.lane == 0 ? core::feel::ROLE_ANCHOR : core::feel::ROLE_ANY;
			core::feel::Hit a = core::feel::at(c.feel, c.lane, sixteenth, role), b = core::feel::at(c.feel, c.lane, sixteenth + 1, role);
			microNow = std::max(-12.f, std::min(12.f, microNow + a.micro24));
			microNext = std::max(-12.f, std::min(12.f, microNext + b.micro24));
			velNow = a.vel;
			velNext = b.vel;
		}
		if (microNow >= 0.f) {
			humanVel = velNow;
			fire(playing, index, passNow, following, static_cast<int32_t>(microNow * c.samplesPerStep / 24.f), c.stepLength(sixteenth), c);
		}
		if (microNext < 0.f) {
			humanVel = velNext;
			fire(nextPattern, nextIndex, nextPass, afterNext, static_cast<int32_t>(c.stepLength(sixteenth) + microNext * c.samplesPerStep / 24.f), c.stepLength(sixteenth + 1), c);
		}
		humanVel = 1.f;
	}

	/// A whole-rack scene on the bar: pattern `p` from its first step now.
	void launch(int p, int64_t sixteenth) {
		playing = clampi(p, 0, kUserPatterns);
		queued = -1;
		passStart = sixteenth;
		origin16 = sixteenth;
		passNow = 0;
	}
};

}  // namespace racine
