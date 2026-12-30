#pragma once
#include "../../core/StepOffset.hpp"
// FORÊT — what a pattern holds. Pure C++17, nothing allocated.
//
// A pattern is eight tracks; a track is up to 128 steps ((lot 1212) 64 before) with its own length
// (polymeter: each track turns on its own length, all of them restart together
// when a pattern starts) and its own Euclidean generator. A step is a trig with
// its velocity, micro-timing, ratchet, probability, trig condition and
// parameter locks.
//
// Room for the later steps: Step::note (a pitch, for track 8 as a rolling
// bass), Track::kind (a drum track now; a bass track later). The lockable
// params are the sound params of Params.hpp (kLockParams, step 2 included):
// a step holds up to kStepLocks of them, a sparse list (id + value); locks
// are saved by the key of their param, so a patch of step 1 still loads (its
// dense locks, up to thirteen a step, read into the list: the first eight
// written are kept).
#include "Params.hpp"
#include "../../core/StepExtras.hpp"  // (lot 0812D, verrous) the common list, lock slide, roll shapes

#include <cmath>
#include <cstdio>
#include <cstring>

namespace foret {

constexpr int kSteps = 128;  // (lot 1212, longueurs) 64 before: any length 1..128
// (patterns32, 2026-11-22) one per rack scene, A1-D8 (core/ScenePages.hpp): the
// scene buttons are the page of the rack shown; a patch of before = A1-A8.
constexpr int kPatterns = 32;
constexpr int kMicroMax = 12;  // micro-timing, in 1/24 of a step: +/- half a step
// (reanalyse 4, manques) The SPEED of a track (Track::speed): its steps per
// sixteenth of FORET, num / den. "1" = as ever (index 3, the default).
constexpr int kTrackSpeeds = 6;
constexpr int kSpeedNormal = 3;
constexpr int kSpeedNum[kTrackSpeeds] = {1, 1, 3, 1, 3, 2};
constexpr int kSpeedDen[kTrackSpeeds] = {4, 2, 4, 1, 2, 1};
constexpr const char* kTrackSpeedNames[kTrackSpeeds] = {"1/4", "1/2", "3/4", "1", "3/2", "2"};
constexpr const char* kTrackSpeedSteps = "1/4|1/2|3/4|1|3/2|2";

// --- trig conditions ------------------------------------------------------------
// The Elektron list: FILL, !FILL, PRE, !PRE, NEI, !NEI, 1ST, !1ST and A:B
// (the A-th pass of every B passes of the track, B = 2..8).
enum Cond : uint8_t {
	COND_NONE, COND_FILL, COND_NOT_FILL, COND_PRE, COND_NOT_PRE, COND_NEI, COND_NOT_NEI, COND_FIRST, COND_NOT_FIRST,
	COND_RATIO,  // first of the A:B conditions: 1:2, 2:2, 1:3, 2:3, 3:3, 1:4 ... 8:8
	COND_LAST = core::TC_LAST,  // (corrjeu) the last pass before another scene
};
constexpr int kRatioConds = 2 + 3 + 4 + 5 + 6 + 7 + 8;
constexpr int kConds = COND_LAST + 1;
// (lot 0812D, verrous, G3) This list is core's (core/StepExtras.hpp), for every machine.
static_assert(kConds == core::kTrigConds && int(COND_RATIO) == int(core::TC_RATIO) && int(COND_NEI) == int(core::TC_NEI) &&
                  int(COND_NOT_FIRST) == int(core::TC_NOT_FIRST),
              "FORET's conditions are core's, number for number");

/// The A and the B of condition `c` (COND_RATIO and after).
inline void condRatio(int c, int& a, int& b) {
	int i = c - COND_RATIO;
	for (b = 2; b <= 8; b++) {
		if (i < b) {
			a = i + 1;
			return;
		}
		i -= b;
	}
	a = b = 1;
}
inline int ratioCond(int a, int b) {
	if (b < 2 || b > 8 || a < 1 || a > b)
		return COND_NONE;
	int i = COND_RATIO;
	for (int k = 2; k < b; k++)
		i += k;
	return i + a - 1;
}
/// Six characters at most.
inline void condName(int c, char* out, size_t size) {
	static const char* const names[COND_RATIO] = {"-", "FILL", "!FILL", "PRE", "!PRE", "NEI", "!NEI", "1ST", "!1ST"};
	if (c < 0 || c >= kConds)
		c = COND_NONE;
	if (c < COND_RATIO) {
		std::snprintf(out, size, "%s", names[c]);
		return;
	}
	if (c == COND_LAST) {
		std::snprintf(out, size, "LAST");
		return;
	}
	int a, b;
	condRatio(c, a, b);
	std::snprintf(out, size, "%d:%d", a, b);
}
inline int condByName(const char* name) {
	char buf[8];
	for (int c = 0; c < kConds; c++) {
		condName(c, buf, sizeof(buf));
		if (!std::strcmp(buf, name))
			return c;
	}
	return COND_NONE;
}
/// PRE and NEI read what came before; they are not results themselves.
constexpr bool condReadsOthers(int c) { return c >= COND_PRE && c <= COND_NOT_NEI; }

// --- ratchets ---------------------------------------------------------------------
constexpr int kRatchets[6] = {1, 2, 3, 4, 6, 8};
inline int ratchetIndex(int r) {
	int best = 0;
	for (int i = 0; i < 6; i++)
		if (kRatchets[i] <= r)
			best = i;
	return best;
}

// --- the Euclidean generator (as Push Euclid: src/instruments/Euclid.cpp) --------------
inline bool euclidHit(int steps, int hits, int rotate, int i) {
	if (steps <= 0 || hits <= 0)
		return false;
	int k = ((i - rotate) % steps + steps) % steps;
	return ((k * hits) % steps) < hits;
}

// --- a step -----------------------------------------------------------------------
/// A parameter lock: a sound param of the track (its index in kSoundParams,
/// 16 bits) and the value it takes on the step. A step holds a short list of
/// them, packed from the first place (Step::nlocks), saved by the key of the
/// param: a patch keeps them whatever the ids become.
constexpr int kStepLocks = 8;
// (lot 1412, condverrou) A lock has its own trig condition (COND_*, the list of the
// step's COND): the step's condition says whether the step plays, the lock's
// whether the lock takes over on this pass (else the track's value, or the slide
// G2 to it). COND_NONE = always, as every lock of before. Two pseudo locks, ids
// past every param (kLockRatch, kLockVel): the step's ratchet / velocity on the
// passes of their condition, the step's own on the others ("RATCH x4 in 2:2").
// Saved " Lc <key>=<cond>" (and " L STEP_RATCH=4"), only when set.
constexpr int LK_FOLD = kLockIds;  // the track's fold amount, after DRIVE TYPE
constexpr int kPatternLockIds = LK_FOLD + 1;
static_assert(kPatternLockIds <= 64, "a hit keeps its locks in a 64-bit mask");
inline const ParamDef& patternLockDef(int k) {
	static const ParamDef fold = {"fold", "FOLD", 0.f, 1.f, 0.f, false};
	return k == LK_FOLD ? fold : lockParamDef(k);
}
inline float stepLockPlayed(int k, float base, float v) {
	if (!core::nativeOffset(v) || k < 0 || k >= kPatternLockIds) return v;
	const auto& d = patternLockDef(k);
	return core::nativePlay(base, v, d.min, d.max);
}
constexpr uint16_t kLockRatch = 0xFF00, kLockVel = 0xFF01;
constexpr const char* kLockRatchKey = "STEP_RATCH";
constexpr const char* kLockVelKey = "STEP_VEL";
// (lot 1512, verrous) MICRO the same: the step's micro-timing on the passes of
// its condition ("MICRO -6 in 2:2"), saved " L STEP_MICRO=-6".
constexpr uint16_t kLockMicro = 0xFF02;
constexpr const char* kLockMicroKey = "STEP_MICRO";
constexpr bool pseudoLock(int id) { return id == kLockRatch || id == kLockVel || id == kLockMicro; }
struct Lock {
	uint16_t id = 0;
	uint8_t cond = 0;  // (lot 1412, condverrou) COND_NONE = always (fits in the padding)
	float value = 0.f;
};
static_assert(sizeof(Lock) == 8, "a lock stays eight bytes");

struct Step {
	uint8_t on = 0;
	uint8_t vel = 100;     // 1..127
	int8_t micro = 0;      // -kMicroMax..+kMicroMax, 1/24 of a step
	uint8_t ratchet = 1;   // hits in the step: 1, 2, 3, 4, 6, 8
	uint8_t prob = 100;    // percent
	uint8_t cond = COND_NONE;
	int8_t note = 0;       // reserved: the pitch of a bass step (a later step)
	uint8_t nlocks = 0;    // the locks in use, lock[0 .. nlocks-1]
	Lock lock[kStepLocks];
	// (lot 0812D, verrous) G2: the locks slide to the next step's over the
	// step; G6: the ratchet's shape (core::RollShape). Saved "g 1", "rs <n>"
	// only when set: a patch of before reads 0, as it played.
	uint8_t glide = 0;
	uint8_t roll = 0;

	bool locked() const { return nlocks != 0; }
	/// The place of the lock of sound param `k`, -1 if none.
	int lockAt(int k) const {
		for (int i = 0; i < nlocks; i++)
			if (lock[i].id == k)
				return i;
		return -1;
	}
	bool hasLock(int k) const { return lockAt(k) >= 0; }
	/// The value locked for `k`, or `otherwise`.
	float lockValue(int k, float otherwise = 0.f) const {
		int i = lockAt(k);
		return i >= 0 ? stepLockPlayed(k, otherwise, lock[i].value) : otherwise;
	}
	/// False: `k` is not a sound param, or the step holds kStepLocks locks already.
	bool setLock(int k, float v) {
		if ((k < 0 || k >= kPatternLockIds) && !pseudoLock(k))
			return false;
		int i = lockAt(k);
		if (i < 0) {
			if (nlocks >= kStepLocks)
				return false;
			i = nlocks++;
			lock[i].id = static_cast<uint16_t>(k);
		}
		lock[i].value = v;
		return true;
	}
	void clearLock(int k) {
		int i = lockAt(k);
		if (i < 0)
			return;
		lock[i] = lock[--nlocks];
		lock[nlocks] = Lock();
	}
	void clearLocks() {
		for (Lock& l : lock)
			l = Lock();
		nlocks = 0;
	}
	/// (lot 1412, condverrou) The condition of the lock of `k` (COND_NONE: none, or no lock).
	int lockCond(int k) const {
		int i = lockAt(k);
		return i >= 0 ? lock[i].cond : COND_NONE;
	}
	/// A lock of the step has a condition (the pad pulses as a step with one).
	bool lockConditional() const {
		for (int i = 0; i < nlocks; i++)
			if (lock[i].cond != COND_NONE)
				return true;
		return false;
	}
	/// The ratchet / velocity of the step on a pass where lock `i` (a pseudo lock) plays.
	static int pseudoRatch(float v) { return kRatchets[ratchetIndex(v < 1.f ? 1 : (v > 8.f ? 8 : static_cast<int>(v + 0.5f)))]; }
	static int pseudoVel(float v) { return v < 1.f ? 1 : (v > 127.f ? 127 : static_cast<int>(v + 0.5f)); }
	static int pseudoMicro(float v) { return static_cast<int>(std::lround(v < -kMicroMax ? -kMicroMax : (v > kMicroMax ? kMicroMax : v))); }  // (lot 1512, verrous)
	/// (lot 1512, verrous) The earliest the step can be heard: its micro, or a MICRO lock's if earlier.
	int earliestMicro() const {
		int m = micro;
		for (int i = 0; i < nlocks; i++)
			if (lock[i].id == kLockMicro && pseudoMicro(lock[i].value) < m)
				m = pseudoMicro(lock[i].value);
		return m;
	}
	/// Something on the step decides whether it plays (it pulses on the pads).
	bool conditional() const { return cond != COND_NONE || prob < 100; }
	/// Everything but `on` is as a new step has it.
	bool plain() const { return vel == 100 && micro == 0 && ratchet == 1 && prob == 100 && cond == COND_NONE && note == 0 && !nlocks && !glide && !roll; }
};

enum TrackKind : uint8_t { KIND_DRUM, KIND_BASS };  // KIND_BASS: a later step

// --- ENERGY, track by track (26/10/2026) -----------------------------------------
// What the touch strip's ENERGY does to a track: nothing (OFF), its Euclid's
// pulses around their number (EUCLID), the soft steps out below the middle
// (THIN), ghost notes on the empty sixteenths above it (GHOST), or both
// (THIN+GHOST, what every track did before). The ghosts are dealt by a seed of
// the track and the bar (the same ENERGY plays the same ghosts again); a
// track read from a patch of before keeps the dice of before (Track::legacy).
enum EnergyMode : uint8_t { EM_OFF, EM_EUCLID, EM_THIN, EM_GHOST, EM_BOTH, kEnergyModes };
constexpr const char* kEnergyModeSteps = "OFF|EUCLID|THIN|GHOST|THIN+GH";
constexpr const char* kEnergyModeKeys[kEnergyModes] = {"off", "euclid", "thin", "ghost", "both"};
/// The mode a track of before had: the first track (the kick) thinned and
/// never ghosted, the others both.
constexpr uint8_t legacyEnergyMode(int track) { return track == 0 ? EM_THIN : EM_BOTH; }

/// (corrjeu) PAS 5/5 EUCLID 2: how a second Euclid of the same length joins the
/// first. Saved as a number: append only.
enum Euclid2Mode : uint8_t { E2_OFF, E2_OR, E2_AND, E2_XOR, E2_SUB, kEuclid2Modes };
constexpr const char* kEuclid2Steps = "OFF|OR|AND|XOR|SUB";

struct Track {
	Step steps[kSteps];
	uint8_t length = 16;   // 1..kSteps
	uint8_t pulses = 0;    // Euclid: 0 = off (the steps are as written)
	uint8_t rotate = 0;
	uint8_t kind = KIND_DRUM;
	// ENERGY (EnergyMode). `legacy`: the ghosts of a patch of before, drawn from
	// the engine's shared dice as they were (they cannot be dealt again by a
	// seed and stay the same); any change of the mode ends it.
	uint8_t emode = EM_BOTH;
	uint8_t legacy = 0;
	// The page EUCLIDE (PAS 2/3): the accents of the Euclid (an Euclid of their
	// own over the same length, 0 = none), the probability and the velocity of
	// its hits (100 / 0 = as written), the pulses FILL adds. All neutral = the
	// Euclid of before.
	uint8_t accPulses = 0, accRotate = 0;
	uint8_t eprob = 100;
	uint8_t evel = 0;      // 0 = each step's own velocity
	uint8_t fillPlus = 0;
	// (reanalyse 4, manques) SPEED of the track against FORET's sixteenths
	// (kTrackSpeedNames, "1" = as ever): Elektron's scale per track.
	uint8_t speed = kSpeedNormal;
	// (corrjeu) The second Euclid (Euclid2Mode): OFF, or 0 pulses = the first alone.
	// ENERGY and FILL+ move the first one's pulses only.
	uint8_t pulses2 = 0, rotate2 = 0, mode2 = E2_OFF;

	/// What a GEN writes over: all of it but its ENERGY mode and its second Euclid (the hand's only).
	void clearForGen() {
		const uint8_t em = emode, p2 = pulses2, r2 = rotate2, m2 = mode2;
		clear();
		emode = em;
		pulses2 = p2;
		rotate2 = r2;
		mode2 = m2;
	}
	void clear() {
		for (Step& s : steps)
			s = Step();
		length = 16;
		pulses = 0;
		rotate = 0;
		emode = EM_BOTH;
		legacy = 0;
		accPulses = accRotate = 0;
		eprob = 100;
		evel = 0;
		fillPlus = 0;
		speed = kSpeedNormal;
		pulses2 = rotate2 = 0;
		mode2 = E2_OFF;
	}
	/// (reanalyse 4) The step count `k` of this track at sixteenth `pos` of its
	/// pattern (the first step that starts at or before it): pos at "1".
	int64_t speedStep(int64_t pos) const {
		int sp = speed < kTrackSpeeds ? speed : kSpeedNormal;
		if (sp == kSpeedNormal || pos < 0)
			return pos;
		return pos * kSpeedNum[sp] / kSpeedDen[sp];
	}
	/// The Euclid's settings of the page EUCLIDE are all neutral.
	bool euclidPlain() const { return !accPulses && !accRotate && eprob == 100 && !evel && !fillPlus; }
	/// The velocity a hit of the Euclid plays at (`written`: its step's), with
	/// the page's VEL and accents. A track with no Euclid: `written`.
	int euclidVel(int i, int written) const {
		if (!pulses)
			return written;
		int v = evel ? evel : written;
		if (accPulses && euclidHit(length, accPulses, accRotate, i))
			v = 127;
		return v;
	}
	/// The pulses of the Euclid at this moment: ENERGY (`energyDelta`, EUCLID
	/// mode) and FILL (FILL+) add to them.
	int pulsesNow(int energyDelta, bool fill) const {
		int p = pulses + energyDelta + (fill ? fillPlus : 0);
		return p < 0 ? 0 : (p > length ? length : p);
	}
	/// EUCLID mode: how many pulses ENERGY adds (or takes) around the written
	/// number, a quarter of the length at either end, 0 at the middle.
	int energyPulses(float energy) const {
		if (!pulses || emode != EM_EUCLID)
			return 0;
		int span = length / 4 < 1 ? 1 : length / 4;
		float d = (energy - 0.5f) * 2.f * static_cast<float>(span);
		return static_cast<int>(d < 0.f ? -std::floor(-d + 0.5f) : std::floor(d + 0.5f));
	}
	bool empty() const {
		for (const Step& s : steps)
			if (s.on)
				return false;
		return true;
	}
	int count() const {
		int n = 0;
		for (int i = 0; i < length; i++)
			n += steps[i].on;
		return n;
	}
	bool euclid2() const { return mode2 != E2_OFF && pulses2; }
	/// (corrjeu) A hit of the Euclid at step `i` of `len`, the first one with `now` pulses.
	bool euclidOn(int len, int now, int i) const {
		const bool a = euclidHit(len, now, rotate, i);
		if (!euclid2())
			return a;
		const bool b = euclidHit(len, pulses2, rotate2, i);
		return mode2 == E2_OR ? a || b : mode2 == E2_AND ? a && b : mode2 == E2_XOR ? a != b : a && !b;
	}
	/// The generator writes the trigs of the length: on where the Euclidean
	/// rhythm has a pulse, off elsewhere. What else a step holds stays.
	void generate() {
		if (!pulses)
			return;
		for (int i = 0; i < length; i++)
			steps[i].on = euclidOn(length, pulses, i) ? 1 : 0;
	}
};

struct Pattern {
	Track track[kTracks];
	/// Empty: the first track (the kick) thins with ENERGY but never ghosts,
	/// as before; the others both. A factory kit then turns its kick OFF.
	void clear() {
		for (Track& t : track)
			t.clear();
		track[0].emode = EM_THIN;
	}
	bool empty() const {
		for (const Track& t : track)
			if (!t.empty())
				return false;
		return true;
	}
};

// --- the text of a pattern in the patch -------------------------------------------
// Line by line, a keyword first; a reader skips what it does not know, so that
// a later step can add keywords and still read a patch of step 1:
//   T <track> len <n> pul <k> rot <r> en <mode> [eg 1] ap <a> ar <r> ep <p> ev <v> fp <f>
//     (en: ENERGY, kEnergyModeKeys; eg 1: the dice of before; ap .. fp: the
//     page EUCLIDE. A T line with no `en` is a track of before: legacy.)
//   S <step> v <vel> m <micro> r <ratchet> p <prob> c <cond> n <note> L <key>=<value> ...
// Only the steps that hold something are written.
//   (lot 1412, condverrou) after the L: Lc <key>=<cond> for a lock with a condition.
/// The key a lock is saved by (a param's, or a pseudo lock's).
inline const char* lockKey(int id) {
	return id == kLockRatch ? kLockRatchKey : id == kLockVel ? kLockVelKey : id == kLockMicro ? kLockMicroKey : patternLockDef(id).key;
}
/// The lock id of key `key` (a param's or a pseudo lock's), -1 if unknown.
inline int lockIdByKey(const char* key) {
	if (!std::strcmp(key, patternLockDef(LK_FOLD).key))
		return LK_FOLD;
	if (!std::strcmp(key, kLockRatchKey))
		return kLockRatch;
	if (!std::strcmp(key, kLockVelKey))
		return kLockVel;
	if (!std::strcmp(key, kLockMicroKey))  // (lot 1512, verrous)
		return kLockMicro;
	return lockParamByKey(key);
}
template <typename Out>
void writePattern(const Pattern& p, Out&& out) {
	char buf[96];
	for (int t = 0; t < kTracks; t++) {
		const Track& tr = p.track[t];
		std::snprintf(buf, sizeof(buf), "T %d len %d pul %d rot %d en %s%s ap %d ar %d ep %d ev %d fp %d\n", t, tr.length, tr.pulses, tr.rotate,
		              kEnergyModeKeys[tr.emode < kEnergyModes ? static_cast<int>(tr.emode) : static_cast<int>(EM_BOTH)], tr.legacy ? " eg 1" : "", tr.accPulses, tr.accRotate, tr.eprob,
		              tr.evel, tr.fillPlus);
		if (tr.speed != kSpeedNormal && tr.speed < kTrackSpeeds) {  // (reanalyse 4) only when moved: old texts unchanged
			size_t n = std::strlen(buf);
			if (n > 0 && buf[n - 1] == '\n')
				buf[n - 1] = 0;
			out(buf);
			std::snprintf(buf, sizeof(buf), " sp %d\n", tr.speed);
		}
		if (tr.mode2 || tr.pulses2 || tr.rotate2) {  // (corrjeu) only when set: old texts unchanged
			size_t n = std::strlen(buf);
			if (n > 0 && buf[n - 1] == '\n')
				buf[n - 1] = 0;
			out(buf);
			std::snprintf(buf, sizeof(buf), " e2 %d e2p %d e2r %d\n", tr.mode2, tr.pulses2, tr.rotate2);
		}
		out(buf);
		for (int i = 0; i < kSteps; i++) {
			const Step& s = tr.steps[i];
			if (!s.on && s.plain())
				continue;
			char cond[8];
			condName(s.cond, cond, sizeof(cond));
			std::snprintf(buf, sizeof(buf), "S %d o %d v %d m %d r %d p %d c %s n %d", i, s.on, s.vel, s.micro, s.ratchet, s.prob, cond, s.note);
			out(buf);
			if (s.glide)  // (lot 0812D, verrous) only when set: old texts unchanged
				out(" g 1");
			if (s.roll) {
				std::snprintf(buf, sizeof(buf), " rs %d", static_cast<int>(s.roll));
				out(buf);
			}
			for (int k = 0; k < s.nlocks; k++) {
				std::snprintf(buf, sizeof(buf), " L %s=%.9g", lockKey(s.lock[k].id), static_cast<double>(s.lock[k].value));
				out(buf);
			}
			for (int k = 0; k < s.nlocks; k++)  // (lot 1412, condverrou) only when set: old texts unchanged
				if (s.lock[k].cond != COND_NONE) {
					char c[8];
					condName(s.lock[k].cond, c, sizeof(c));
					std::snprintf(buf, sizeof(buf), " Lc %s=%s", lockKey(s.lock[k].id), c);
					out(buf);
				}
			out("\n");
		}
	}
}

/// The next word of `p` into `w` (up to the next space or end of line).
inline const char* nextWord(const char* p, char* w, size_t size) {
	while (*p == ' ' || *p == '\t')
		p++;
	size_t n = 0;
	while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
		if (n + 1 < size)
			w[n++] = *p;
		p++;
	}
	w[n] = 0;
	return p;
}
inline int clampInt(long v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : static_cast<int>(v)); }
inline float clampF(float v, float lo, float hi) { return !(v >= lo) ? lo : (v > hi ? hi : v); }

/// Reads the lines written by writePattern() into `p` (cleared first). Lines
/// that are not a pattern's are skipped. Returns false on nothing readable.
inline bool readPattern(Pattern& p, const char* text) {
	if (!text)
		return false;
	p.clear();
	int track = -1;
	bool any = false;
	char w[48];
	const char* line = text;
	while (*line) {
		const char* q = nextWord(line, w, sizeof(w));
		if (!std::strcmp(w, "T")) {
			q = nextWord(q, w, sizeof(w));
			track = clampInt(std::strtol(w, nullptr, 10), -1, kTracks - 1);
			bool mode = false;  // an `en`: a track of now (none: of before, legacy)
			while (track >= 0) {
				q = nextWord(q, w, sizeof(w));
				if (!w[0])
					break;
				char v[16];
				q = nextWord(q, v, sizeof(v));
				long n = std::strtol(v, nullptr, 10);
				Track& tr = p.track[track];
				if (!std::strcmp(w, "len"))
					tr.length = static_cast<uint8_t>(clampInt(n, 1, kSteps));
				else if (!std::strcmp(w, "pul"))
					tr.pulses = static_cast<uint8_t>(clampInt(n, 0, kSteps));
				else if (!std::strcmp(w, "rot"))
					tr.rotate = static_cast<uint8_t>(clampInt(n, 0, kSteps - 1));
				else if (!std::strcmp(w, "en")) {
					mode = true;
					tr.emode = EM_BOTH;
					for (int m = 0; m < kEnergyModes; m++)
						if (!std::strcmp(v, kEnergyModeKeys[m]))
							tr.emode = static_cast<uint8_t>(m);
				}
				else if (!std::strcmp(w, "eg"))
					tr.legacy = n ? 1 : 0;
				else if (!std::strcmp(w, "ap"))
					tr.accPulses = static_cast<uint8_t>(clampInt(n, 0, kSteps));
				else if (!std::strcmp(w, "ar"))
					tr.accRotate = static_cast<uint8_t>(clampInt(n, 0, kSteps - 1));
				else if (!std::strcmp(w, "ep"))
					tr.eprob = static_cast<uint8_t>(clampInt(n, 0, 100));
				else if (!std::strcmp(w, "ev"))
					tr.evel = static_cast<uint8_t>(clampInt(n, 0, 127));
				else if (!std::strcmp(w, "fp"))
					tr.fillPlus = static_cast<uint8_t>(clampInt(n, 0, kSteps));
				else if (!std::strcmp(w, "sp"))  // (reanalyse 4) the track's SPEED
					tr.speed = static_cast<uint8_t>(clampInt(n, 0, kTrackSpeeds - 1));
				else if (!std::strcmp(w, "e2"))  // (corrjeu) the second Euclid
					tr.mode2 = static_cast<uint8_t>(n < 0 || n >= kEuclid2Modes ? static_cast<int>(E2_OFF) : static_cast<int>(n));
				else if (!std::strcmp(w, "e2p"))
					tr.pulses2 = static_cast<uint8_t>(clampInt(n, 0, kSteps));
				else if (!std::strcmp(w, "e2r"))
					tr.rotate2 = static_cast<uint8_t>(clampInt(n, 0, kSteps - 1));

			}
			// No `en`: a track saved before ENERGY by track, as it played.
			if (track >= 0 && !mode) {
				p.track[track].emode = legacyEnergyMode(track);
				p.track[track].legacy = 1;
			}
			any = true;
		}
		else if (!std::strcmp(w, "S") && track >= 0) {
			q = nextWord(q, w, sizeof(w));
			int i = clampInt(std::strtol(w, nullptr, 10), 0, kSteps - 1);
			Step s;
			s.on = 1;
			for (;;) {
				q = nextWord(q, w, sizeof(w));
				if (!w[0])
					break;
				char v[40];
				q = nextWord(q, v, sizeof(v));
				long n = std::strtol(v, nullptr, 10);
				if (!std::strcmp(w, "o"))
					s.on = n ? 1 : 0;
				else if (!std::strcmp(w, "v"))
					s.vel = static_cast<uint8_t>(clampInt(n, 1, 127));
				else if (!std::strcmp(w, "m"))
					s.micro = static_cast<int8_t>(clampInt(n, -kMicroMax, kMicroMax));
				else if (!std::strcmp(w, "r"))
					s.ratchet = static_cast<uint8_t>(kRatchets[ratchetIndex(clampInt(n, 1, 8))]);
				else if (!std::strcmp(w, "p"))
					s.prob = static_cast<uint8_t>(clampInt(n, 0, 100));
				else if (!std::strcmp(w, "c"))
					s.cond = static_cast<uint8_t>(condByName(v));
				else if (!std::strcmp(w, "n"))
					s.note = static_cast<int8_t>(clampInt(n, -64, 63));
				else if (!std::strcmp(w, "g"))  // (lot 0812D, verrous) the locks slide
					s.glide = n ? 1 : 0;
				else if (!std::strcmp(w, "rs"))  // (lot 0812D, verrous) the roll's shape
					s.roll = static_cast<uint8_t>(clampInt(n, 0, core::kRollShapes - 1));
				else if (!std::strcmp(w, "L")) {
					char* eq = std::strchr(v, '=');
					if (eq) {
						*eq = 0;
						int k = lockIdByKey(v);
						if (k == kLockMicro)  // (lot 1512, verrous) MICRO
							s.setLock(k, clampF(std::strtof(eq + 1, nullptr), static_cast<float>(-kMicroMax), static_cast<float>(kMicroMax)));
						else if (pseudoLock(k))  // (lot 1412, condverrou) RATCH, VEL
							s.setLock(k, clampF(std::strtof(eq + 1, nullptr), 1.f, k == kLockRatch ? 8.f : 127.f));
						else if (k >= 0) {
							const ParamDef& d = patternLockDef(k);
							const float v = std::strtof(eq + 1, nullptr);
							s.setLock(k, core::nativeOffset(v) && !d.stepped ? v : clampF(v, d.min, d.max));
						}
					}
				}
				else if (!std::strcmp(w, "Lc")) {  // (lot 1412, condverrou) a lock's condition
					char* eq = std::strchr(v, '=');
					if (eq) {
						*eq = 0;
						int i = s.lockAt(lockIdByKey(v));
						if (i >= 0)
							s.lock[i].cond = static_cast<uint8_t>(condByName(eq + 1));
					}
				}
			}
			p.track[track].steps[i] = s;
			any = true;
		}
		while (*q && *q != '\n')
			q++;
		line = *q ? q + 1 : q;
	}
	return any;
}

}  // namespace foret
