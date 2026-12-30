#pragma once
#include "../../core/StepOffset.hpp"
// ROSÉE: the four brains. Pure C++17, written here (no replica plays this).
//
// A brain decides when its voice strikes and on which degree of the key; the
// voice (Sculptor.hpp) decides how it sounds. Every brain runs at the control
// rate, on "units" of time: in free time a unit is the brain's own (a rate in
// Hz), locked on Core it is a sixteenth of Core's tempo; the Grid of the voice
// goes from one to the other (PushRosee.hpp). Each brain draws from its own
// random generator, seeded: the same seed and the same gestures give the same
// music (tests/test_rosee.cpp relies on it).
//
//   Steps        up to 32 written stages (the spirit of the 248 Marf): degree,
//                duration in units, probability, strike or skip, ratchet,
//                velocity, a timbre offset, a tie, eight locks of the
//                voice's controls (the charter's grammar of the steps);
//   Uncertainty  a loop of bits (the spirit of the 266): a bit that leaves the
//                loop comes back as it was or flipped (Mutate: 0 = locked);
//                a 1 strikes; the pitch is a stored random voltage, a
//                fluctuating one, a slow drift, or the bits themselves;
//   Rain         drops fall down the column at a gravity, land on a leaf or
//                on the ground, bounce: each impact quieter, higher and
//                sooner than the one before; the row of the landing is the
//                pitch;
//   Fireflies    pulses that blink by themselves and pull each other's phase
//                (Kuramoto): free at no coupling, one flash at strong coupling.
#include "Sculptor.hpp"
#include "../../core/StepExtras.hpp"  // (lot 0812D, verrous) the conditions

#include <cmath>
#include <cstdint>

namespace rosee {

// (lot 1512, verrous) Two pseudo locks over every id of the voice: the stage's
// ratchet (1..4) and velocity (1..127) on the passes of their condition, the
// stage's own on the others ("RATCH x4 in 2:2"); their byte is the value.
static_assert(kLockVxBase + VX_BANK <= kLockRatch, "the pseudo locks over the voice's lock ids");
constexpr bool pseudoLock(int id) { return id == kLockRatch || id == kLockVel; }

/// One stage of Steps.
struct Stage {
	int8_t degree = 0;     // degrees above the voice's root
	uint8_t dur = 1;       // units (1..16)
	uint8_t prob = 100;    // %
	uint8_t ratchet = 1;   // strikes in the stage (1..4)
	uint8_t vel = 90;      // 0..127
	int8_t mod = 0;        // timbre offset, -64..63
	bool on = true;
	bool strike = true;    // false: the pitch moves, the gate is not struck (skip = SLIDE)
	bool tie = false;      // the note before goes on: no strike, the gate stays up
	// Locks (the charter): up to kStageLocks controls of the voice (VoiceParam
	// ids) at their own value on this stage, 0..255 over the control's range.
	int8_t lockId[kStageLocks] = {-1, -1, -1, -1, -1, -1, -1, -1};
	uint16_t lockVal[kStageLocks] = {};
	// (lot 0812D, verrous, G3) The trig condition (core/StepExtras.hpp, FORET's
	// list: FILL, PRE, 1ST, 1:2 .. 8:8), on the passes of the sequence. Saved
	// by the tag " Q" at the end of the patch: a patch of before reads none.
	uint8_t cond = 0;
	// (lot 0812F, glisse, G2) Its locks that play over time (the filter's
	// cutoff and resonance, SEND A / B) slide to the next stage's. Saved by the
	// tag " J" at the end of the patch: a patch of before reads none.
	bool glide = false;
	// (lot 1512, verrous) The trig condition of each lock (its place), in the
	// stage's list (core::TrigCond; TC_NONE = always, as every lock of before):
	// the stage's says whether it strikes, a lock's whether that lock plays on
	// this pass. Saved by the tag " T" at the end of the patch, only when set.
	uint8_t lockCond[kStageLocks] = {};

	int lockOf(int id) const {
		for (int i = 0; i < kStageLocks; i++)
			if (lockId[i] == id)
				return i;
		return -1;
	}
	// SOURCE and MAINROW both store the row index directly. Keep the condition in place.
	int sourceLock() const {
		int i = lockOf(vxLockId(VX_BANK));
		return i >= 0 ? i : lockOf(VP_COUNT + LX_SOURCE);
	}
	void migrateSource() {
		int i = lockOf(VP_COUNT + LX_SOURCE);
		if (i < 0) return;
		if (lockOf(vxLockId(VX_BANK)) < 0) lockId[i] = vxLockId(VX_BANK);
		else { lockId[i] = -1; lockCond[i] = 0; }
	}
	bool hasLocks() const {
		for (int i = 0; i < kStageLocks; i++)
			if (lockId[i] >= 0)
				return true;
		return false;
	}
	int lockCount() const {
		int n = 0;
		for (int i = 0; i < kStageLocks; i++)
			n += lockId[i] >= 0;
		return n;
	}
	/// `v`: 0..1 over the control's range. False: eight locks already.
	bool editLock(int id, float v) {
		if (lockByIndex(id)) {
			migrateSource();
			id = vxLockId(VX_BANK);
		}
		return setLock(id, v);
	}
	bool setLock(int id, float v) {
		int i = lockOf(id);
		for (int j = 0; j < kStageLocks && i < 0; j++)
			if (lockId[j] < 0)
				i = j;
		if (i < 0)
			return false;
		if (lockId[i] != id)
			lockCond[i] = 0;  // (lot 1512, verrous) a new lock: always
		lockId[i] = static_cast<int8_t>(id);
		lockVal[i] = core::packStep(v);
		return true;
	}
	void removeLock(int id) {
		for (int i = 0; i < kStageLocks; ++i) {
			if (lockId[i] != id && !(lockByIndex(id) && lockByIndex(lockId[i]))) continue;
			lockId[i] = -1;
			lockCond[i] = 0;  // (lot 1512, verrous) its condition with it
		}
	}
	void clearLocks() {
		for (int i = 0; i < kStageLocks; i++) {
			lockId[i] = -1;
			lockCond[i] = 0;
		}
	}
	/// (lot 1512, verrous) A lock of the stage has a condition (its pad pulses).
	bool lockConditional() const {
		for (int i = 0; i < kStageLocks; i++)
			if (lockId[i] >= 0 && lockCond[i])
				return true;
		return false;
	}
	/// The locks whose condition fails on pass `pass` (a bit a place).
	uint8_t locksOff(int64_t pass, bool fill, bool pre) const {
		uint8_t off = 0;
		for (int i = 0; i < kStageLocks; i++)
			if (lockId[i] >= 0 && lockCond[i] && !core::trigCondPasses(lockCond[i], pass, fill, pre, false))
				off = static_cast<uint8_t>(off | (1u << i));
		return off;
	}
	static float lockValue(uint16_t v) { return core::unpackStep(v); }
};
struct Sequence {
	Stage st[kStagesMax];
};

/// What a brain hands back: up to four strikes for a block.
struct BrainOut {
	static constexpr int kMax = 4;
	struct Hit {
		int degree;
		float vel;
		float dur;    // in units
		float timbre;
		float grains;
		int row;
		bool strike;
		float delay;  // units after now (a ratchet)
		int stage;    // the stage of Steps it comes from (its locks), -1 = none
		bool tie;     // a tie: the note before goes on
		float tied;   // units the ties written after it add to it
	} hit[kMax];
	int n = 0;
	void add(int degree, float vel, float dur, int row, float timbre = 0.f, float grains = 0.f, bool strike = true, float delay = 0.f,
	         int stage = -1, bool tie = false) {
		if (n >= kMax)
			return;
		hit[n++] = {degree, vel, dur, timbre, grains, row, strike, delay, stage, tie, 0.f};
	}
};

/// The setting a brain plays with this block.
struct BrainIn {
	const float* k = nullptr;  // the VP_COUNT controls of the voice
	float density = 0.5f;      // density, with the weather and the hand
	float weather = 0.3f;      // 0..1
	float activity = 0.f;      // 0..1, the pressure of the hand
	// (FINAL) Steps AS WRITTEN: the density never thins the stages written (a
	// stage at 100 % always plays, one at 60 % plays at 60 %); above 50 % it
	// still adds to the stages of a lower probability. False: as before.
	bool written = false;
	bool fill = false;  // (lot 0812D, verrous, G3) FILL (held or the rack's): the FILL conditions
};

inline int rowOf(int degree) { return clampi(degree, 0, 7); }

// ---------------------------------------------------------------------------
// Steps
// ---------------------------------------------------------------------------
struct StepsBrain {
	int pos = -1;          // the stage that plays, -1 = not started
	int dir = 1;
	float inStage = 0.f;   // units since the stage began
	bool started = false;
	int64_t pass = 0;      // (lot 0812D, verrous, G3) the passes of the sequence (the conditions)
	bool pre = true;       // the last result of a conditional stage (PRE)
	core::DiceMemo dice;   // (lot 0812F, glisse, G7) what the dice decided, stage by stage (FREEZE)
	// (lot 1512, verrous) The locks of each stage whose condition failed when it
	// was entered last (a bit a place; the voice skips them), and for FREEZE the
	// locks with a condition decided then and those that played.
	uint8_t lockOff[kStagesMax] = {}, lockSeen[kStagesMax] = {}, lockPlayed[kStagesMax] = {};

	/// Another sequence comes: what the dice decided was for the stages of the one before (FREEZE).
	void forgetDice() {
		dice.clear();
		std::memset(lockOff, 0, sizeof(lockOff));
		std::memset(lockSeen, 0, sizeof(lockSeen));
		std::memset(lockPlayed, 0, sizeof(lockPlayed));
	}
	void reset() {
		forgetDice();
		pos = -1;
		dir = 1;
		inStage = 0.f;
		started = false;
		pass = 0;
		pre = true;
	}
	static int length(const float* k) { return clampi(static_cast<int>(std::lround(k[V_SLEN])), 1, kStagesMax); }
	/// (lot 0812F, glisse) The stage after the one that plays, nothing moved
	/// (FORWARD, BACK, PING); -1 when it is not known (RANDOM, not started).
	int peekNext(const float* k) const {
		int len = length(k);
		int mode = clampi(static_cast<int>(std::lround(k[V_SDIR])), 0, DIR_COUNT - 1);
		if (pos < 0 || mode == DIR_RANDOM)
			return -1;
		if (mode == DIR_BACK)
			return (pos - 1 + len) % len;
		if (mode == DIR_PING) {
			if (len == 1)
				return 0;
			int p = pos + dir;
			return clampi(p >= len || p < 0 ? pos - dir : p, 0, len - 1);
		}
		return (pos + 1) % len;
	}

	int nextPos(const float* k, Rng& rng) {
		int len = length(k);
		int mode = clampi(static_cast<int>(std::lround(k[V_SDIR])), 0, DIR_COUNT - 1);
		if (pos < 0)
			return mode == DIR_BACK ? len - 1 : 0;
		switch (mode) {
			case DIR_BACK:
				return (pos - 1 + len) % len;
			case DIR_PING: {
				if (len == 1)
					return 0;
				int p = pos + dir;
				if (p >= len || p < 0) {
					dir = -dir;
					p = pos + dir;
				}
				return clampi(p, 0, len - 1);
			}
			case DIR_RANDOM:
				return rng.below(len);
			default:
				return (pos + 1) % len;
		}
	}

	static constexpr float kRestFill = 0.5f;
	/// The probability a stage written at `p` plays at density `d` (0.5 =
	/// as written; 0 = never; 1 = every stage that is on).
	static float chance(float p, float d) {
		d = clampf(d, 0.f, 1.f);
		return d <= 0.5f ? p * 2.f * d : p + (1.f - p) * (d - 0.5f) * 2.f;
	}

	void enter(const Sequence& s, const BrainIn& in, Rng& rng, BrainOut& out) {
		{  // (lot 0812D) back at the first stage: a pass more
			const int np = nextPos(in.k, rng);
			const int first = clampi(static_cast<int>(std::lround(in.k[V_SDIR])), 0, DIR_COUNT - 1) == DIR_BACK ? length(in.k) - 1 : 0;
			if (pos >= 0 && np == first)
				pass++;
			pos = np;
		}
		inStage = 0.f;
		const Stage& st = s.st[pos];
		// The dice are thrown whatever the stage holds: a change of one stage
		// does not move the others.
		float roll = rng.uniform();
		float spreadRoll = rng.uniform();
		int spreadStep = rng.below(4);
		// (lot 1512, verrous) The conditions of its locks: this pass, FILL, and PRE
		// as the stage before left it (no die thrown: the others do not move).
		core::lapIs(0);  // (corrjeu) LAST: the last bar (its stages have no fixed length)
		const uint8_t off = st.locksOff(pass, in.fill, pre);
		lockOff[pos] = off;
		if (st.lockConditional()) {
			uint8_t seen = 0;
			for (int i = 0; i < kStageLocks; i++)
				seen = static_cast<uint8_t>(seen | (st.lockId[i] >= 0 && st.lockCond[i] ? 1u << i : 0u));
			lockSeen[pos] = seen;
			lockPlayed[pos] = static_cast<uint8_t>(seen & ~off);
		}
		float d = in.written && in.density < 0.5f ? 0.5f : in.density;  // (FINAL) AS WRITTEN
		// (crash test, 17/11) AS WRITTEN above 50 %: the rests fill in too (half
		// of them at 100 %), so the strip lives on a pattern written at 100 %
		// (Min dots played 13.0 strikes/s from 0 to 1). The same dice: a stage
		// that plays as written still plays.
		const bool restFills = in.written && d > 0.5f && !st.on && !st.tie && roll < kRestFill * (d - 0.5f) * 2.f;
		bool plays = restFills || (st.on && roll < chance(st.prob / 100.f, d));
		// (lot 0812D, verrous, G3) Its condition, after the dice (they are thrown
		// whatever it says: a condition set does not move the other stages).
		if (st.on && !restFills && st.cond != core::TC_NONE) {
			plays = plays && core::trigCondPasses(st.cond, pass, in.fill, pre, false);
			if (!core::trigCondReadsOthers(st.cond))
				pre = plays;
		}
		else if (st.on && !restFills && st.prob < 100)
			pre = plays;
		// (lot 0812F, glisse, G7) What the dice decided (a probability, A:B, PRE): FREEZE writes it.
		if (st.on && !restFills && (st.prob < 100 || core::trigCondIsDice(st.cond)))
			dice.note(pass, pos, plays);
		if (!plays)
			return;
		if (st.tie) {
			// The note before goes on over this stage: the gate stays up.
			out.add(st.degree + static_cast<int>(std::lround(in.k[V_STRANS])), st.vel / 127.f, static_cast<float>(st.dur), rowOf(st.degree),
			        0.f, 0.f, false, 0.f, pos, true);
			return;
		}
		int degree = st.degree + static_cast<int>(std::lround(in.k[V_STRANS]));
		if (spreadRoll < clampf(in.k[V_SSPREAD], 0.f, 1.f))
			degree += spreadStep < 2 ? spreadStep - 2 : spreadStep - 1;  // -2, -1, +1, +2
		float dur = st.dur * clampf(in.k[V_SGATE], 0.02f, 1.f);
		int r = clampi(st.ratchet, 1, 4);
		int vel = st.vel;
		for (int i = 0; i < kStageLocks; i++)  // (lot 1512, verrous) RATCH and VEL as locks (off: the stage's own)
			if (pseudoLock(st.lockId[i]) && !((off >> i) & 1u)) {
				if (st.lockId[i] == kLockRatch)
					r = clampi(st.lockVal[i], 1, 4);
				else
					vel = clampi(st.lockVal[i], 1, 127);
			}
		for (int i = 0; i < r; i++)
			out.add(degree, vel / 127.f, dur / r, rowOf(st.degree), st.mod / 64.f, 0.f, st.strike || i > 0,
			        static_cast<float>(st.dur) * i / r, pos);
		if (out.n > 0)
			out.hit[out.n - 1].tied = tiedAfter(s, in.k, rng);
	}
	/// The units of the ties written after the stage that plays, in the way it reads (RANDOM: not
	/// known, none): the strike must know how long it holds before they come.
	float tiedAfter(const Sequence& s, const float* k, Rng& rng) {
		if (clampi(static_cast<int>(std::lround(k[V_SDIR])), 0, DIR_COUNT - 1) == DIR_RANDOM)
			return 0.f;
		const int pos0 = pos, dir0 = dir, len = length(k);
		float u = 0.f;
		for (int i = 1; i < len; i++) {
			pos = nextPos(k, rng);  // (no die thrown out of RANDOM)
			const Stage& x = s.st[pos];
			if (!x.on || !x.tie || x.prob < 100 || x.cond != core::TC_NONE)
				break;
			u += x.dur;
		}
		pos = pos0;
		dir = dir0;
		return u;
	}

	/// `du` units have gone by.
	void advance(float du, const Sequence& s, const BrainIn& in, Rng& rng, BrainOut& out) {
		if (!started) {
			started = true;
			enter(s, in, rng, out);
			return;
		}
		inStage += du;
		int guard = 0;
		while (pos >= 0 && inStage + 1e-4f >= s.st[pos].dur && guard++ < 4) {
			float over = inStage - s.st[pos].dur;
			enter(s, in, rng, out);
			inStage = over > 0.f ? over : 0.f;
		}
	}
};

// ---------------------------------------------------------------------------
// Uncertainty
// ---------------------------------------------------------------------------
struct UncertBrain {
	uint16_t reg = 0x5A3Cu;
	float fluct = 0.5f, fluctTarget = 0.5f, fluctLeft = 0.f;
	float drift = 0.5f;
	float acc = 0.f;
	float stored = 0.f;
	int lastBit = 0;
	bool fired = false;

	void reset(Rng& rng) {
		reg = static_cast<uint16_t>(rng.next() & 0xFFFFu);
		fluct = fluctTarget = rng.uniform();
		drift = 0.5f;
		acc = 0.f;
		stored = rng.uniform();
	}
	static int bits(const float* k) { return clampi(static_cast<int>(std::lround(k[V_UBITS])), 2, 16); }

	/// The smooth voltages move with the time (seconds), every block.
	void flow(float seconds, const float* k, Rng& rng) {
		float rate = 0.1f * std::exp2(clampf(k[V_UFLUCT], 0.f, 1.f) * 6.f);  // 0.1 .. 6.4 new targets a second
		fluctLeft -= seconds;
		if (fluctLeft <= 0.f) {
			fluctLeft = 1.f / rate;
			fluctTarget = rng.uniform();
		}
		fluct += (fluctTarget - fluct) * clampf(seconds * rate * 2.f, 0.f, 1.f);
		drift = clampf(drift + rng.bipolar() * 0.04f * std::sqrt(seconds), 0.f, 1.f);
	}

	/// One step of the loop of bits.
	void step(const BrainIn& in, Rng& rng, BrainOut& out) {
		int len = bits(in.k);
		uint16_t mask = static_cast<uint16_t>((1u << len) - 1u);
		int leaving = (reg >> (len - 1)) & 1;
		float roll = rng.uniform();
		int bit = roll < clampf(in.k[V_UMUTATE], 0.f, 1.f) ? !leaving : leaving;
		reg = static_cast<uint16_t>(((reg << 1) | bit) & mask);
		lastBit = bit;
		float d = clampf(in.density, 0.f, 1.f);
		float p = bit ? std::min(1.f, 2.f * d) : std::max(0.f, 2.f * d - 1.f) * 0.5f;
		float fire = rng.uniform();
		float newStored = rng.uniform();
		fired = fire < p;
		if (!fired)
			return;
		int range = clampi(static_cast<int>(std::lround(in.k[V_URANGE])), 1, 14);
		int src = clampi(static_cast<int>(std::lround(in.k[V_USRC])), 0, SRC_COUNT - 1);
		float v = 0.f;
		switch (src) {
			case SRC_STORED:
				stored = newStored;
				v = stored;
				break;
			case SRC_FLUCT: v = fluct; break;
			case SRC_DRIFT: v = drift; break;
			default: v = (reg & 0xFFu) / static_cast<float>((1 << std::min(len, 8)) - 1); break;  // Bits under 8: the whole of Range too
		}
		int degree = static_cast<int>(std::lround(v * range));
		out.add(degree, bit ? 0.85f : 0.55f, 1.f, rowOf(degree * 7 / std::max(range, 7)));
	}

	void advance(float du, const BrainIn& in, Rng& rng, BrainOut& out) {
		acc += du;
		int guard = 0;
		while (acc >= 1.f && guard++ < 4) {
			acc -= 1.f;
			step(in, rng, out);
		}
	}
};

// ---------------------------------------------------------------------------
// Rain
// ---------------------------------------------------------------------------
struct RainBrain {
	static constexpr int kDrops = 8;
	static constexpr float kTop = 8.f;
	struct DropP {
		bool alive = false;
		float y = kTop, v = 0.f;
		float surface = 0.f;  // where it bounces
		int bounces = 0;
		float vel = 0.f;
		bool decided[3] = {false, false, false};  // the leaves it passed
	} drop[kDrops];
	int leaf[3] = {5, 3, 1};
	int splashRow = -1;
	float splashAge = 9.f;  // seconds
	float splashVel = 0.f;
	uint32_t impacts = 0;

	void reset(Rng& rng) {
		for (DropP& d : drop)
			d = DropP();
		// The leaves: three rows of the column, from the seed.
		leaf[0] = 4 + rng.below(3);
		leaf[1] = 2 + rng.below(2);
		leaf[2] = 1;
		splashRow = -1;
		impacts = 0;
	}
	static int leaves(const float* k) { return clampi(static_cast<int>(std::lround(clampf(k[V_RLEAVES], 0.f, 1.f) * 3.f)), 0, 3); }
	/// The fall from the top of the column to the ground, in units.
	static float fallUnits(const float* k) { return 16.f * std::exp2(-clampf(k[V_RGRAV], 0.f, 1.f) * 4.f); }
	static float gravity(const float* k) {
		float t = fallUnits(k);
		return 2.f * kTop / (t * t);
	}
	/// Drops a unit, at density 0.5 and a weather of 0.35.
	static float rate(const float* k) { return 0.03f * std::exp2(clampf(k[V_RRATE], 0.f, 1.f) * 6.f); }

	bool isLeaf(int row, const float* k) const {
		int n = leaves(k);
		for (int i = 0; i < n; i++)
			if (leaf[i] == row)
				return true;
		return false;
	}

	void spawn(Rng& rng) {
		for (DropP& d : drop)
			if (!d.alive) {
				d = DropP();
				d.alive = true;
				d.y = kTop;
				d.v = -0.2f * rng.uniform();
				return;
			}
	}

	void impact(DropP& d, int row, const BrainIn& in, Rng& rng, BrainOut& out, float vmax) {
		float speed = std::fabs(d.v);
		if (d.bounces == 0)
			d.vel = clampf(0.45f + 0.55f * std::sqrt(clampf(speed / vmax, 0.f, 1.f)), 0.f, 1.f);
		int spread = static_cast<int>(std::lround(rng.bipolar() * 2.f * clampf(in.k[V_RSPREAD], 0.f, 1.f)));
		// Each bounce: quieter and higher.
		int degree = row + spread + d.bounces;
		float splash = clampf(in.k[V_RSPLASH], 0.f, 1.f) * d.vel * (d.bounces == 0 ? 1.f : 0.4f);
		out.add(degree, d.vel, 0.5f, row, 0.f, splash);
		splashRow = row;
		splashAge = 0.f;
		splashVel = d.vel;
		impacts++;
		float e = 0.85f * clampf(in.k[V_RBOUNCE], 0.f, 1.f);
		d.bounces++;
		d.vel *= e;
		d.v = speed * e;
		d.y = d.surface;
		if (e <= 0.f || d.vel < 0.08f || d.bounces > 6 || d.v < 0.05f)
			d.alive = false;
	}

	void advance(float du, float seconds, const BrainIn& in, Rng& rng, BrainOut& out) {
		splashAge += seconds;
		float g = gravity(in.k);
		float vmax = std::sqrt(2.f * g * kTop);
		float expected = rate(in.k) * std::exp2((in.weather - 0.35f) * 4.f) * 2.f * clampf(in.density, 0.f, 1.f) * (1.f + 2.f * in.activity) * du;
		if (rng.uniform() < expected)
			spawn(rng);
		int nLeaves = leaves(in.k);
		for (DropP& d : drop) {
			if (!d.alive)
				continue;
			float y0 = d.y;
			d.v -= g * du;
			d.y += d.v * du;
			if (d.v >= 0.f)
				continue;  // going up from a bounce
			// The leaves it passes on the way down (not the one it bounces on).
			bool landed = false;
			for (int i = 0; i < nLeaves && !landed; i++) {
				float ly = static_cast<float>(leaf[i]);
				if (d.decided[i] || ly >= y0 || ly < d.y || ly == d.surface)
					continue;
				d.decided[i] = true;
				if (d.bounces == 0 && rng.uniform() < 0.55f) {
					d.surface = ly;
					d.y = ly;
					impact(d, leaf[i], in, rng, out, vmax);
					landed = true;
				}
			}
			if (landed)
				continue;
			if (d.y <= d.surface) {
				d.y = d.surface;
				impact(d, static_cast<int>(d.surface), in, rng, out, vmax);
			}
		}
	}
};

// ---------------------------------------------------------------------------
// Fireflies
// ---------------------------------------------------------------------------
struct FireflyBrain {
	static constexpr int kFlies = 3;
	struct Fly {
		double theta = 0.0;  // 0..1
		float detune = 0.f;  // -1..1
		int row = 0;
		float glow = 0.f;
	} fly[kFlies];
	uint32_t flashes = 0;

	void reset(Rng& rng) {
		static const int rows[kFlies] = {6, 3, 1};
		for (int i = 0; i < kFlies; i++) {
			fly[i].theta = rng.uniform();
			fly[i].detune = rng.bipolar();
			fly[i].row = clampi(rows[i] + rng.below(2), 0, 7);
			fly[i].glow = 0.f;
		}
	}
	static int count(const float* k) { return clampi(static_cast<int>(std::lround(k[V_FCOUNT])), 1, kFlies); }
	/// Flashes a unit, at its own rate.
	static float rate(const float* k) { return 0.05f * std::exp2(clampf(k[V_FRATE], 0.f, 1.f) * 4.3f); }

	/// A strike on the column: the flies jump.
	void startle(float amount, Rng& rng) {
		for (Fly& f : fly) {
			f.theta += amount * (0.25 + 0.5 * rng.uniform());
			f.theta -= std::floor(f.theta);
		}
	}

	/// `du` units; `meanRe`, `meanIm`: the mean of e^(2 pi i theta) over every
	/// fly of every Firefly voice (the swarm); `coupling` 0..1.
	void advance(float du, float meanRe, float meanIm, float coupling, float decaySeconds, const BrainIn& in, Rng& rng, BrainOut& out) {
		int n = count(in.k);
		float f0 = rate(in.k) * (0.6f + 0.8f * in.weather);
		float spread = 0.35f * clampf(in.k[V_FDETUNE], 0.f, 1.f);
		float r = std::sqrt(meanRe * meanRe + meanIm * meanIm);
		float psi = std::atan2(meanIm, meanRe) / kTwoPi;
		float kc = clampf(coupling, 0.f, 1.f) * 1.2f * f0;
		float glowMul = std::exp(-decaySeconds / 0.15f);
		for (int i = 0; i < kFlies; i++) {
			Fly& f = fly[i];
			f.glow *= glowMul;
			if (i >= n)
				continue;
			// Kuramoto, in cycles: d theta = f_i + K r sin(2 pi (psi - theta)).
			double d = (f0 * (1.f + spread * f.detune) + kc * r * std::sin(kTwoPi * static_cast<float>(psi - f.theta))) * du;
			f.theta += d > 0.0 ? d : 0.0;
			if (f.theta >= 1.0) {
				f.theta -= std::floor(f.theta);
				f.glow = 1.f;
				flashes++;
				// Under 1/6 of Density (the velocity at its floor) some flashes do not strike: none at 0.
				if (in.density < 1.f / 6.f && rng.uniform() >= 6.f * in.density)
					continue;
				float vel = clampf(in.density * 1.2f, 0.2f, 1.f) * (0.55f + 0.45f * r);
				out.add(f.row, vel, 0.6f, f.row);
			}
		}
	}
};

// ---------------------------------------------------------------------------
// (lot 2512, machines) Cells
// ---------------------------------------------------------------------------
/// A line of cells read one a unit, as a sequence of Width; at its end the next line is
/// born of it by an elementary cellular automaton (S. Wolfram's rules 30, 54, 110, 150, on a
/// ring). A phrase that is never quite the one before and always its child: UNCERT drifts
/// bit by bit, CELLS turns a page. The pitch is the cell's neighbourhood (the same shape,
/// the same note). A line that dies, or comes back twice, is sown again.
struct CellsBrain {
	static constexpr uint8_t kRules[4] = {30, 54, 110, 150};
	uint16_t line = 0x0012u, before = 0u;
	int pos = -1;
	float acc = 0.f;
	int births = 0;

	void reset(Rng& rng) {
		sow(rng);
		pos = -1;
		acc = 0.f;
		births = 0;
	}
	void sow(Rng& rng) {
		line = static_cast<uint16_t>(rng.next() & rng.next() & 0xFFFFu);
		line = static_cast<uint16_t>(line | (1u << rng.below(3)));
		before = 0u;
	}
	static int width(const float* k) { return clampi(static_cast<int>(std::lround(k[V_UBITS])), 2, 16); }
	static int shape(uint16_t x, int i, int w) {
		return (((x >> ((i + w - 1) % w)) & 1) << 2) | (((x >> i) & 1) << 1) | ((x >> ((i + 1) % w)) & 1);
	}
	void next(const float* k, Rng& rng) {
		const int w = width(k);
		const uint8_t rule = kRules[clampi(static_cast<int>(std::lround(k[V_USRC])), 0, 3)];
		uint16_t y = 0;
		const float flip = 0.5f * clampf(k[V_UMUTATE], 0.f, 1.f);
		for (int i = 0; i < w; i++) {
			bool on = (rule >> shape(line, i, w)) & 1;
			on ^= rng.uniform() < flip * flip;
			y = static_cast<uint16_t>(y | (on ? 1u << i : 0u));
		}
		const uint16_t mask = static_cast<uint16_t>((1u << w) - 1u);
		births++;
		if (y == 0 || y == mask || y == (line & mask) || y == before) {
			sow(rng);
			line = static_cast<uint16_t>(line & mask ? line : 1u);
			return;
		}
		before = static_cast<uint16_t>(line & mask);
		line = y;
	}
	void step(const BrainIn& in, Rng& rng, BrainOut& out) {
		const int w = width(in.k);
		if (++pos >= w) {
			pos = 0;
			next(in.k, rng);
		}
		const bool on = (line >> pos) & 1;
		const int s = shape(line, pos, w);
		const float d = clampf(in.density, 0.f, 1.f), roll = rng.uniform();
		if (roll >= (on ? std::min(1.f, 2.f * d) : std::max(0.f, 2.f * d - 1.f) * 0.4f))
			return;
		static constexpr int8_t kShape[8] = {0, 2, 0, 4, 3, 5, 1, 7};  // sevenths of Range
		const int range = clampi(static_cast<int>(std::lround(in.k[V_URANGE])), 1, 14);
		const int degree = (kShape[s] * range + 3) / 7;
		out.add(degree, on ? (pos == 0 ? 0.95f : 0.6f + 0.12f * static_cast<float>((s & 1) + (s >> 2))) : 0.45f, 0.8f, rowOf(degree * 7 / std::max(range, 7)));
	}
	void advance(float du, const BrainIn& in, Rng& rng, BrainOut& out) {
		acc += du;
		for (int guard = 0; acc >= 1.f && guard < 4; guard++) {
			acc -= 1.f;
			step(in, rng, out);
		}
	}
};

// ---------------------------------------------------------------------------
// (lot 2512, machines) Parrot
// ---------------------------------------------------------------------------
/// It plays nothing of its own: what another voice strikes (or the hand) comes back Delay
/// units later on this voice, with its sound, its octave, Transp degrees away, said Times
/// times, softer each time. The answer of a call; under Density 50 % it forgets some.
/// Parrots in a row answer each other: what they pass on fades, so a ring dies out.
struct ParrotBrain {
	static constexpr int kSays = 12;
	struct Say {
		float left = -1.f;    // units before it speaks, < 0 = free
		float wait = 8.f;     // ... and before it says it again
		int degree = 0, times = 0;
		float vel = 0.f;
		int64_t heard = -1;   // the sample it was heard: a line already counted is not again
	} say[kSays];

	void reset() {
		for (Say& s : say)
			s = Say();
	}
	static int listens(const float* k) { return clampi(static_cast<int>(std::lround(k[V_USRC])), 0, 3); }
	void hear(int degree, float vel, int64_t now, const BrainIn& in, Rng& rng) {
		const float roll = rng.uniform();
		if (vel < 0.12f || roll >= std::min(1.f, 2.f * clampf(in.density, 0.f, 1.f)))
			return;
		for (Say& s : say)
			if (s.left < 0.f) {
				s.wait = s.left = std::round(clampf(in.k[V_UBITS], 2.f, 16.f));
				s.degree = degree;
				s.times = clampi(static_cast<int>(std::lround(in.k[V_FCOUNT])), 1, 3);
				s.vel = 0.82f * vel;
				s.heard = now;
				return;
			}
	}
	void advance(float du, int64_t now, const BrainIn& in, Rng& rng, BrainOut& out) {
		for (Say& s : say) {
			if (s.left < 0.f || s.heard == now)
				continue;
			s.left -= du;
			if (s.left > 1e-3f || out.n >= BrainOut::kMax)
				continue;
			int d = s.degree + static_cast<int>(std::lround(in.k[V_STRANS]));
			if (rng.uniform() < clampf(in.k[V_SSPREAD], 0.f, 1.f))
				d += rng.below(2) ? 1 : -1;
			out.add(d, s.vel, 0.8f, rowOf(d < 0 ? d + 7 : d % 8));
			s.vel *= 0.7f;
			s.left = --s.times > 0 && s.vel >= 0.1f ? s.wait : -1.f;
		}
	}
	/// The rows of what waits, a bit each (the pads).
	uint8_t rows() const {
		uint8_t b = 0;
		for (const Say& s : say)
			if (s.left >= 0.f)
				b = static_cast<uint8_t>(b | (1u << rowOf(s.degree < 0 ? s.degree + 7 : s.degree % 8)));
		return b;
	}
};

/// The order parameter of a set of phases: 1 = in sync, near 0 = spread.
inline float syncOf(const double* theta, int n) {
	double re = 0.0, im = 0.0;
	for (int i = 0; i < n; i++) {
		re += std::cos(2.0 * 3.141592653589793 * theta[i]);
		im += std::sin(2.0 * 3.141592653589793 * theta[i]);
	}
	return n > 0 ? static_cast<float>(std::sqrt(re * re + im * im) / n) : 0.f;
}

}  // namespace rosee
