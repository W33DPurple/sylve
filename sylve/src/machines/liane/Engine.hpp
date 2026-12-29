#pragma once
// LIANE: the four lianes (the sequencer) and the voice of its own. Pure C++17,
// no Rack dependency, nothing allocated (tests/test_liane.cpp).
//
// THE LIANES. Time is Push Core's (24 ticks a quarter note). The base pulse is
// RATE (1/16 by default; at 1/16 the off-beat pulses wait for Core's swing as
// in every machine). Liane L fires on the pulses where (pulse - origin - SHIFT)
// is a multiple of its DIV (1..16): four dividers of one clock, the rhythm
// generators of the Subharmonicon (3 against 4 against 5 against 7...). The
// origin is the transport's start, or the last bar line that is a multiple of
// RESET bars (RESET = 0: free). Its k-th fire is step k mod LEN of its eight
// (the register of the Labyrinth): it plays when that step's bit is on, with
// the chance DENSITY, at the step's number:
//   SCALE  a degree of Core's scale from its root (+ OCT, + TRANSPOSE)
//   SUB    the subharmonic 1/n (n = the number + 1) of the root two octaves up
//   FIX    the root (a drum: the pitch does not matter)
//   MUSE   (lot 2512) the liane composes: its steps are sliders, its k-th fire the
//          k-th pulse of a register (../seve/Muse.hpp), the note a degree of the scale
// Everything is a function of the tick: the same tick gives the same step,
// whatever happened before (a scene, a jump of the transport).
//
// CHAOS (the machine's, raised by ENERGY): at each turn of a liane's eight,
// each bit flips with the chance 0.35 x CHAOS and each note moves one or two
// degrees with the chance 0.3 x CHAOS, from a hash of the turn: what is
// written stays written, the liane comes back to it when CHAOS falls.
// ENERGY (the strip, 0.5 = as written): below, the density falls (NRG>DEN);
// above, CHAOS rises (NRG>CHA) and from 0.85 every hit has a second one half a
// pulse later (a roll), softer.
//
// THE VOICE (target OWN): the Subharmonicon's (machines/racine/subharm,
// unchanged): two VCOs, each with two subharmonics (SUB 1, SUB 2 divide it),
// the ladder, two envelopes. Lianes 1 and 3 play VCO 1, lianes 2 and 4 VCO 2
// (SEQ 1 / SEQ 2 of the Subharmonicon); a VCO no liane plays follows the other
// at INTERVAL. Mono: the newest hit strikes the envelopes.
#include "../../core/Drive.hpp"
#include "../../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE
#include "../../core/PlayDir.hpp"  // (corrjeu) DIRECTION
#include "../../core/Meter.hpp"  // (lot2012 mesure2b) RESET in bars of the meter
#include "../../theory/Theory.hpp"
#include "../Machine.hpp"
#include "../ecorce/Loudness.hpp"  // (lot 27) how loud a sound is
#include "../racine/subharm/Subharmonicon.hpp"
#include "Params.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>

namespace liane {

constexpr float kOutVolts = 5.f;
constexpr float kGateMinSeconds = 0.005f;

inline uint32_t hash32(uint32_t x) {
	x ^= x >> 16;
	x *= 0x7FEB352Du;
	x ^= x >> 15;
	x *= 0x846CA68Bu;
	x ^= x >> 16;
	return x;
}
inline uint32_t hashOf(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
	return hash32(a ^ hash32(b + 0x9E3779B9u * hash32(c ^ hash32(d + 0x85EBCA6Bu))));
}
inline float unit01(uint32_t h) { return static_cast<float>(h >> 8) * (1.f / 16777216.f); }

/// One hit of a liane.
struct Fire {
	int lane = 0;
	int step = 0;
	int degree = 0;      // SCALE: the degree (with OCT in degrees); else 0
	float volts = 0.f;   // 1 V/oct, 0 V = C4
	float vel = 0.8f;
	int gateSamples = 0;
	bool roll = false;   // the second hit of ENERGY's roll
	// (lot 0812F, glisse) A step of its liane in samples, and how many steps
	// to its next one that is on (its locks slide there: StepLocks::glide).
	float span = 0.f;
	int nextGap = 0;
	int nextStep = 0;  // (corrjeu) that step
};

/// What the lianes need from Core and the machine at a tick.
struct Clock {
	const theory::Scale* scale = &theory::mood(0);
	int root = 0;
	float swing = 0.f;
	float bpm = 120.f;
	float sampleRate = 48000.f;
	float energy = 0.5f;
};

struct Lianes {
	// For the displays: the step each liane stands on, the time since it played.
	int stepNow[kLanes] = {-1, -1, -1, -1};
	float flash[kLanes] = {};
	bool playedNow[kLanes] = {};
	int held[kLanes] = {};       // (lot 6, effets) PASS: the number each liane struck last (muted too)
	bool hasHeld[kLanes] = {};
	// The bits and notes as CHAOS plays them this turn (shown on the pads).
	uint8_t liveBits[kLanes] = {};
	int8_t liveStep[kLanes][kSteps] = {};
	int64_t turnOf[kLanes] = {-1, -1, -1, -1};
	// What the last turnLine() read: an edit plays and lights up at the next pulse, no
	// longer at the next turn of the liane (up to 5 s).
	int64_t lineOrigin[kLanes] = {};
	float lineChaos[kLanes] = {};
	float lineRead[kLanes][kSteps + 1] = {};
	int lineAnswer[kLanes] = {};  // (lot 27) PHRASE: which answer this turn plays (0 = the line as written)
	uint32_t seed = 0x11A2E5u;
	// ENERGY's roll: a second hit waiting (the tick it falls on).
	int64_t rollAt[kLanes] = {-1, -1, -1, -1};
	Fire rollFire[kLanes];
	int64_t lastTick = -1;
	muse::Muse mus[kLanes];  // MUSE: the register, and the fire it is at (a function of it)
	int museAt[kLanes] = {-1, -1, -1, -1};
	int dir = 0;  // (corrjeu) DIRECTION (core/PlayDir.hpp): each liane over its own LEN; 0 = as before

	void reset() {
		for (int l = 0; l < kLanes; l++) {
			stepNow[l] = -1;
			flash[l] = 0.f;
			turnOf[l] = -1;
			rollAt[l] = -1;
			hasHeld[l] = false;
		}
		lastTick = -1;
	}

	static float chaosOf(const float* v, float energy) {
		float c = v[P_CHAOS];
		if (energy > 0.5f)
			c += (energy - 0.5f) * 2.f * v[P_NRG_CHAOS];
		return c < 0.f ? 0.f : (c > 1.f ? 1.f : c);
	}
	static float densityOf(const float* v, float energy) {
		if (energy >= 0.5f)
			return 1.f;
		float d = 1.f - (0.5f - energy) * 2.f * v[P_NRG_DENS];
		return d < 0.f ? 0.f : d;
	}

	/// The bits and notes of liane `l` on turn `turn` (from `origin`): the
	/// written ones, CHAOS over them.
	void turnLine(const float* v, int l, int64_t origin, int64_t turn, float chaos) {
		int bits = static_cast<int>(std::lround(v[laneParam(l, LP_BITS)])) & 0xFF;
		lineOrigin[l] = origin;
		lineChaos[l] = chaos;
		lineRead[l][kSteps] = v[laneParam(l, LP_BITS)];
		int line[kSteps];
		for (int s = 0; s < kSteps; s++) {
			lineRead[l][s] = v[stepParam(l, s)];
			line[s] = static_cast<int>(std::lround(v[stepParam(l, s)]));
		}
		if (lineAnswer[l])  // (lot 27)
			answer(v, l, lineAnswer[l], bits, line);
		for (int s = 0; s < kSteps; s++) {
			int n = line[s];
			if (chaos > 0.f) {
				uint32_t h = hashOf(seed, static_cast<uint32_t>(origin) * 31u + static_cast<uint32_t>(l), static_cast<uint32_t>(turn), static_cast<uint32_t>(s));
				if (unit01(h) < 0.35f * chaos)
					bits ^= 1 << s;
				uint32_t g = hash32(h ^ 0xC0FFEEu);
				if (unit01(g) < 0.3f * chaos) {
					int d = (g & 1u) ? 1 : -1;
					if (g & 2u)
						d *= 2;
					n += d;
				}
			}
			n = n < kStepMin ? kStepMin : (n > kStepMax ? kStepMax : n);
			liveStep[l][s] = static_cast<int8_t>(n);
		}
		liveBits[l] = static_cast<uint8_t>(bits);
		turnOf[l] = turn;
	}

	/// (lot 27) PHRASE: what the turn of liane `l` that starts at tick `at` (`span` ticks long) plays:
	/// 0 the line as written, 1 and up its answer (the last bar of the phrase, the last half bar of a
	/// phrase of two), kTouch one note of it (before the middle). A turn longer than half the phrase:
	/// one turn in two answers. A function of the clock alone: the same each time round.
	static constexpr int kTouch = 64;
	static int answerAt(const float* v, int64_t at, int64_t span, const core::meter::State& m) {
		const int bars = phraseBars(v);
		if (!bars || span <= 0)
			return 0;
		const int64_t bar = std::max<int64_t>(1, static_cast<int64_t>(m.ticksPerBar())), whole = bar * bars;
		int64_t x = (at - m.origin) % whole;
		if (x < 0)
			x += whole;
		if (2 * span > whole)
			return ((at - m.origin) / span) & 1 ? 1 : 0;
		const int64_t last = std::max(span, bars == 2 ? bar / 2 : bar);
		if (x >= whole - last)
			return 1 + static_cast<int>(std::min<int64_t>(7, (x - (whole - last)) / span));
		const int64_t mid = std::max(span, bar / 2);
		if (bars >= 4 && x >= whole / 2 - mid && x < whole / 2)
			return kTouch;
		return 0;
	}
	/// The answer of the line `line` (its hits `bits`): its end goes elsewhere along the scale and comes
	/// home, a hit comes in or goes. Drawn from the line itself: the same as long as nobody writes in it.
	static void answer(const float* v, int l, int which, int& bits, int* line) {
		const int len = clampi(static_cast<int>(std::lround(v[laneParam(l, LP_LEN)])), 1, kSteps);
		int on = 0, last = -1;
		uint32_t h = hashOf(0xA115u + static_cast<uint32_t>(which), static_cast<uint32_t>(l), static_cast<uint32_t>(len), static_cast<uint32_t>(bits & 0xFF));
		for (int s = 0; s < len; s++) {
			h = hash32(h ^ static_cast<uint32_t>(line[s] + 64));
			if ((bits >> s) & 1)
				on++, last = s;
		}
		if (on == 0)
			return;
		const int mode = static_cast<int>(std::lround(v[laneParam(l, LP_MODE)]));
		const bool tune = mode == MD_SCALE || mode == MD_SUB;
		static constexpr int kWay[6] = {-2, -1, 1, 2, 1, -1};
		if (which == kTouch) {
			if (tune && len > 1)
				line[last] += kWay[h % 6u];
			return;
		}
		if (tune) {
			// the second half goes a third or a step away, all together: a contour, not dice
			static constexpr int kGo[6] = {2, -2, 1, 3, -1, 2};
			const int go = kGo[(h >> 4) % 6u], from = len / 2;
			for (int s = from; s < len; s++)
				if (((bits >> s) & 1) && s > 0)
					line[s] += go;
			if (last >= from && last > 0 && (h >> 9) % 3u)  // ... and its last note leads home
				line[last] = line[0] + kWay[(h >> 12) % 6u];
		}
		if (len < 3)
			return;
		// a hit comes in on the last free step, or the one before the last goes (never the first)
		int free = -1;
		for (int s = len - 1; s > 0 && free < 0; s--)
			if (!((bits >> s) & 1))
				free = s;
		const bool in = free > 0 && (on < 3 || (h >> 16) % 5u < 3u);
		if (in) {
			bits |= 1 << free;
			if (tune)
				line[free] = line[0] + kWay[(h >> 20) % 6u];
		}
		else if (on > 2)
			for (int s = len - 2; s > 0; s--)
				if ((bits >> s) & 1) {
					bits &= ~(1 << s);
					break;
				}
	}

	/// The bits or the notes written changed since turnLine() read them.
	bool lineEdited(const float* v, int l) const {
		if (lineRead[l][kSteps] != v[laneParam(l, LP_BITS)])
			return true;
		for (int s = 0; s < kSteps; s++)
			if (lineRead[l][s] != v[stepParam(l, s)])
				return true;
		return false;
	}

	/// The pitch of a step's number `n` on liane `l` (volts), and its degree.
	static float pitchOf(const float* v, int l, int n, const Clock& c, int& degree) {
		int mode = static_cast<int>(std::lround(v[laneParam(l, LP_MODE)]));
		int oct = static_cast<int>(std::lround(v[laneParam(l, LP_OCT)]));
		float tr = std::round(v[P_TRANSPOSE]);
		degree = 0;
		if (mode == MD_SUB) {
			int div = n < 0 ? 1 : (n + 1 > 16 ? 16 : n + 1);
			return (static_cast<float>(c.root) + tr) / 12.f + static_cast<float>(oct) + 2.f - std::log2(static_cast<float>(div));
		}
		if (mode == MD_FIX)
			return (static_cast<float>(c.root) + tr) / 12.f + static_cast<float>(oct);
		const theory::Scale& sc = *c.scale;
		degree = n + oct * sc.size;
		int semis = degreeSemis(sc.semis, sc.size, n) + c.root + 12 * oct;
		return (static_cast<float>(semis) + tr) / 12.f;
	}

	/// A liane put on MUSE with eight notes alike (they would hold one note): the sliders of
	/// a tune to start from, written, so that the screen shows what plays. true = written.
	static bool museFirst(float* v, int l) {
		static constexpr uint8_t kFirst[muse::kSliders] = {9, 11, 14, 6, 11, 14, 4, 0};
		if (static_cast<int>(std::lround(v[laneParam(l, LP_MODE)])) != MD_MUSE)
			return false;
		const int first = museTapOf(static_cast<int>(std::lround(v[stepParam(l, 0)])));
		for (int s = 1; s < kSteps; s++)
			if (museTapOf(static_cast<int>(std::lround(v[stepParam(l, s)]))) != first)
				return false;
		for (int s = 0; s < kSteps; s++)
			v[stepParam(l, s)] = static_cast<float>(museNumberOf(kFirst[s]));
		return true;
	}

	/// MUSE: the degree at the liane's `k`-th fire, counted from the start of the clock:
	/// RESET starts the rhythm again, not the tune (it would only play its first notes,
	/// on a register still empty). Its state is that of `k` alone
	/// (a jump: gone through again from the start; it starts again every 4096).
	int museNote(int l, int64_t k, const theory::Scale& sc) {
		uint8_t taps[muse::kSliders];
		for (int s = 0; s < kSteps; s++)
			taps[s] = static_cast<uint8_t>(museTapOf(liveStep[l][s]));
		const int n = static_cast<int>(k % 4096);
		if (museAt[l] < 0 || n < museAt[l])
			mus[l].start();
		while (mus[l].pulse < static_cast<uint32_t>(n))
			mus[l].step(taps);
		museAt[l] = n;
		const int note = mus[l].note(taps);
		return (note & 7) + (note & 8 ? sc.size : 0);
	}

	/// (lot 2512, machines) LINK's half on the hits: may liane `l` strike, the one before striking or not?
	static bool linkOpen(const float* v, int l, bool other, int64_t tick, const core::meter::State& m) {
		const int64_t bar = (tick - m.origin) / std::max<int64_t>(1, static_cast<int64_t>(m.ticksPerBar()));
		switch (linkOf(v, l)) {
			case LN_WITH: return other;
			case LN_GAPS: return !other;
			case LN_BAR12: return bar % 2 == 0;
			case LN_BAR22: return bar % 2 == 1;
			case LN_BAR44: return bar % 4 == 3;
			default: return true;
		}
	}
	/// ... and on the notes: the number liane `l` plays at its `k`-th fire, `own` its own.
	/// `next`, `struck`: the notes of this tick, those of the lianes before `l` worked out.
	int linkNote(const float* v, int l, int own, int64_t k, const int* next, const bool* struck) const {
		const int link = linkOf(v, l), p = l ? l - 1 : kLanes - 1;
		if (link < LN_TUNE)
			return own;
		if (link != LN_PASS && static_cast<int>(std::lround(v[laneParam(p, LP_MODE)])) == MD_MUSE) {
			// the one before composes (MUSE): the note it plays, not the places of its sliders
			if (!(p < l && struck[p]) && !hasHeld[p])
				return own;
			const int n = p < l && struck[p] ? next[p] : held[p];
			return link == LN_ADD ? own + n : link == LN_TUNE ? n : -n;
		}
		const int len = clampi(static_cast<int>(std::lround(v[laneParam(p, LP_LEN)])), 1, kSteps);
		auto at = [&](int s) { return turnOf[p] >= 0 ? static_cast<int>(liveStep[p][s]) : static_cast<int>(std::lround(v[stepParam(p, s)])); };
		if (link == LN_PASS)
			return hasHeld[p] ? held[p] : own;
		if (link == LN_ADD)
			return own + at(stepNow[p] < 0 ? 0 : stepNow[p] % kSteps);
		const int n = at(static_cast<int>(k % len));
		return link == LN_TUNE ? n : 2 * at(0) - n;  // turned over about its first note
	}

	/// (lot 0612) The locks of the steps (the surface's, nullptr = none): a
	/// step's GATE and VELOCITY locks replace its liane's for its hit.
	const StepLocks* locks = nullptr;

	/// Core's tick `tick` (>= 0): the hits of this tick, handed to `fire(const Fire&)`.
	template <class F>
	void tick(int64_t tick, const float* v, const Clock& c, F&& fire) {
		lastTick = tick;
		// ENERGY's rolls that fall now.
		for (int l = 0; l < kLanes; l++)
			if (rollAt[l] >= 0 && tick >= rollAt[l]) {
				rollAt[l] = -1;
				if (!(v[laneParam(l, LP_MUTE)] > 0.5f))
					fire(rollFire[l]);
			}
		// (lot2012 liane) RATE PAR LIANE: each liane on its own pulse (laneRate:
		// the machine's RATE unless the liane has its own), each RATE's pulse
		// worked out once a tick. All lianes on the machine's = as before.
		bool isPulse[RT_COUNT] = {};
		int64_t pulseOf[RT_COUNT] = {};
		bool anyPulse = false;
		for (int l = 0; l < kLanes; l++) {
			const int r = laneRate(v, l);
			if (isPulse[r] || pulseOf[r] < 0)
				continue;
			if (r == RT_16) {
				int64_t six = 0;
				isPulse[r] = machine::stepStarts(tick, c.swing, six);
				pulseOf[r] = isPulse[r] ? six : -1;
			}
			else {
				isPulse[r] = tick % kRateTicks[r] == 0;
				pulseOf[r] = isPulse[r] ? tick / kRateTicks[r] : -1;
			}
			anyPulse = anyPulse || isPulse[r];
		}
		if (!anyPulse)
			return;
		const int reset = static_cast<int>(std::lround(v[P_RESET]));
		const core::meter::State meterNow = core::meter::current();  // (lot2012 mesure2b)
		const float chaos = chaosOf(v, c.energy), densMul = densityOf(v, c.energy);
		const float spt = 60.f * c.sampleRate / ((c.bpm > 1.f ? c.bpm : 120.f) * static_cast<float>(core::kPPQN));  // samples a tick
		// (lot 2512, machines) First where each liane stands and whether it strikes (its steps
		// and DENSITY; its MUTE apart), then its LINK to the liane before, then the hits.
		bool here[kLanes] = {}, strikes[kLanes] = {};
		int64_t kAt[kLanes] = {}, originAt[kLanes] = {}, pulseAt[kLanes] = {};
		int divAt[kLanes] = {}, lenAt[kLanes] = {}, stepAt[kLanes] = {};
		for (int l = 0; l < kLanes; l++) {
			const int rate = laneRate(v, l);
			if (!isPulse[rate])
				continue;
			if (turnOf[l] >= 0 && lineEdited(v, l))  // CHAOS' dice are a hash: the same ones
				turnLine(v, l, lineOrigin[l], turnOf[l], lineChaos[l]);
			const int pt = kRateTicks[rate];
			const int64_t pulse = pulseOf[rate];
			// (lot2012 mesure2b) RESET counts bars of the rack's meter from its origin (4/4
			// never changed: 96 ticks from tick 0, as before); the line starts again on them.
			int64_t origin = 0;
			if (reset > 0) {
				const int64_t spanT = static_cast<int64_t>(meterNow.ticksPerBar()) * reset;
				const int64_t ot = meterNow.origin + ((pulse * pt - meterNow.origin) / spanT) * spanT;
				origin = ot >= 0 ? (ot + pt - 1) / pt : ot / pt;
			}
			const int div = clampi(static_cast<int>(std::lround(v[laneParam(l, LP_DIV)])), 1, kDivMax);
			const int shift = clampi(static_cast<int>(std::lround(v[laneParam(l, LP_SHIFT)])), 0, kDivMax - 1);
			const int len = clampi(static_cast<int>(std::lround(v[laneParam(l, LP_LEN)])), 1, kSteps);
			int64_t rel = pulse - origin - shift;
			if (rel < 0 || rel % div != 0)
				continue;
			int64_t k = rel / div;
			int s = core::playDirIndex(dir, k, len, 0x71u + static_cast<uint32_t>(l));  // (corrjeu)
			int64_t turn = k / len;
			if (turn != turnOf[l] || k % len == 0) {
				lineAnswer[l] = answerAt(v, (origin + shift + turn * len * div) * pt, static_cast<int64_t>(len) * div * pt, meterNow);  // (lot 27)
				turnLine(v, l, origin, turn, chaos);
			}
			stepNow[l] = s;
			playedNow[l] = false;
			here[l] = true;
			kAt[l] = k;
			originAt[l] = origin;
			pulseAt[l] = pulse;
			divAt[l] = div;
			lenAt[l] = len;
			stepAt[l] = s;
			strikes[l] = (liveBits[l] >> s) & 1;
			float dens = v[laneParam(l, LP_DENS)] * densMul;
			if (strikes[l] && dens < 1.f) {
				uint32_t h = hashOf(seed ^ 0xD3u, static_cast<uint32_t>(origin) + static_cast<uint32_t>(l) * 977u, static_cast<uint32_t>(k), 77u);
				strikes[l] = unit01(h) < dens;
			}
		}
		int next[kLanes] = {};
		bool struck[kLanes] = {};
		for (int l = 0; l < kLanes; l++) {
			if (!here[l])
				continue;
			const int pt = kRateTicks[laneRate(v, l)], div = divAt[l], len = lenAt[l], s = stepAt[l];
			const int64_t k = kAt[l];
			const int number = linkNote(v, l, static_cast<int>(std::lround(v[laneParam(l, LP_MODE)])) == MD_MUSE ? museNote(l, pulseAt[l] / div, *c.scale) : liveStep[l][s], k, next, struck);
			if (!strikes[l] || !linkOpen(v, l, strikes[l ? l - 1 : kLanes - 1], tick, meterNow))
				continue;
			next[l] = number;
			struck[l] = true;
			if (v[laneParam(l, LP_MUTE)] > 0.5f)
				continue;
			Fire f;
			f.lane = l;
			f.step = s;
			f.volts = pitchOf(v, l, number, c, f.degree);
			const bool locked = locks && locks->any(l, s);  // (lot 0612)
			float vel = (locked ? locks->get(l, s, LK_VEL, v[laneParam(l, LP_VEL)]) : v[laneParam(l, LP_VEL)]) + (s == 0 ? 0.15f : 0.f);
			if (chaos > 0.f)
				vel += 0.15f * chaos * (unit01(hashOf(seed, static_cast<uint32_t>(k), static_cast<uint32_t>(l), 5u)) - 0.5f);
			if (v[P_ACCENT] > 0.f && !(locked && locks->has(l, s, LK_VEL)))
				vel += v[P_ACCENT] * accentAt(pulseAt[l] * pt - meterNow.origin, l, s, liveBits[l]);  // (lot 27)
			f.vel = vel < 0.05f ? 0.05f : (vel > 1.f ? 1.f : vel);
			float span = static_cast<float>(div * pt) * spt;
			float g = locked ? locks->get(l, s, LK_GATE, v[laneParam(l, LP_GATE)]) : v[laneParam(l, LP_GATE)];
			int gs = static_cast<int>(g >= 0.999f ? span + 2.f : g * span);
			int minG = static_cast<int>(kGateMinSeconds * c.sampleRate);
			f.gateSamples = gs < minG ? minG : gs;
			f.span = span;  // (lot 0812F, glisse)
			for (int d = 1; d <= len && !f.nextGap; d++)
				if ((liveBits[l] >> core::playDirIndex(dir, k + d, len, 0x71u + static_cast<uint32_t>(l))) & 1) {
					f.nextGap = d;
					f.nextStep = core::playDirIndex(dir, k + d, len, 0x71u + static_cast<uint32_t>(l));
				}
			flash[l] = 1.f;
			playedNow[l] = true;
			fire(f);
			// ENERGY's roll: a second hit half a pulse later, softer.
			if (c.energy > 0.85f && pt >= 2) {
				rollFire[l] = f;
				rollFire[l].roll = true;
				rollFire[l].vel = f.vel * 0.7f;
				rollFire[l].gateSamples = std::max(minG, f.gateSamples / 2);
				rollAt[l] = tick + pt / 2;
			}
		}
		for (int l = 0; l < kLanes; l++)  // all of them at once, as the stages of a register
			if (struck[l])
				held[l] = next[l], hasHeld[l] = true;
	}
	/// (lot 27) ACCENT at 100 %: a hit on a beat of the bar over its liane's velocity, one between two
	/// eighths well under it (a ghost), and each step of a line its own part on top, always the same.
	static float accentAt(int64_t tick, int l, int s, int bits) {
		int64_t in = tick % core::kPPQN;
		if (in < 0)
			in += core::kPPQN;
		const float beat = in == 0 ? 0.16f : in == core::kPPQN / 2 ? -0.04f : -0.3f;
		return beat + 0.24f * (unit01(hashOf(0xACCu, static_cast<uint32_t>(l), static_cast<uint32_t>(s), static_cast<uint32_t>(bits & 1))) - 0.5f);
	}
	void advance(float dt) {
		for (float& f : flash)
			f = f > dt * 6.f ? f - dt * 6.f : 0.f;
	}
	static int clampi(int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); }
};

/// (lot 0612) A step's number as the liane's MODE reads it, the note named in
/// SCALE: "+2 B" (the degree, then the note it plays: Core's root and scale,
/// the liane's OCT and TRANSPOSE, as Lianes::pitchOf; Core's names, C C# D...).
/// SUB and FIX as stepText(). Six characters at most: it holds in a column (8).
inline void stepNoteText(const float* v, int lane, int n, const theory::Scale& sc, int root, char* out, size_t size) {
	int mode = static_cast<int>(std::lround(v[laneParam(lane, LP_MODE)]));
	if (mode != MD_SCALE) {
		stepText(mode, n, out, size);
		return;
	}
	int oct = static_cast<int>(std::lround(v[laneParam(lane, LP_OCT)]));
	int tr = static_cast<int>(std::lround(v[P_TRANSPOSE]));
	int semis = degreeSemis(sc.semis, sc.size, n) + root + 12 * oct + tr;
	std::snprintf(out, size, "%+d %s", n, theory::noteName(semis));
}

// --- the voice of its own -----------------------------------------------------------------
/// (29/12) The drive at one of its two places (DrvPos): the stage and the followers of its make-up, that
/// Voice had for the only one. `share` 0..1: how much of it is heard while the place changes.
struct DriveSpot {
	core::drive::Set set;
	core::drive::Stage stage;
	float msIn = 0.f, msOut = 0.f;  // (v6) mean squares, in and out
	float wet = 1.f;  // (v10) its share while it comes back from off (1 = all of it; a patch with DRIVE plays as before)
	void reset() {
		stage.reset();
		msIn = msOut = 0.f;
	}
	/// `full`: what the drive meets as its full scale; `k`: the followers' coefficient; `step`: of the 10 ms fade.
	float process(float y, float drive, int type, float share, float full, float sampleRate, float k, float step) {
		if (drive > 0.001f && share > 0.f) {
			if (wet <= 0.f)
				stage.reset();  // (v10) back from off: no state of long ago, faded in over 10 ms (below)
			set.set(type, drive, sampleRate);
			const float d = full * stage.process(y * (1.f / full), set);
			// (v6) and the drive's out brought back to the filter's RMS (two
			// followers of 30 ms on the steady tone, before the envelope),
			// with a little more as DRIVE rises (+1.6 dB at the top): it
			// thickens, it does not turn into a volume knob on a saw.
			msIn += (y * y - msIn) * k;
			msOut += (d * d - msOut) * k;
			float g = std::sqrt((msIn + 1e-9f) / (msOut + 1e-9f));
			g = g > 2.f ? 2.f : g;
			const float driven = d * g * (1.f + 0.2f * drive);
			if (wet < 1.f)
				wet = wet + step >= 1.f ? 1.f : wet + step;
			const float s = wet * share;
			return s < 1.f ? y + (driven - y) * s : driven;
		}
		wet = 0.f;
		// (v10) the followers go on with the dry note (make-up 1): DRIVE that comes
		// back up starts from the level of now, not from a gain worked out on one sample.
		msIn += (y * y - msIn) * k;
		msOut = msIn;
		return y;
	}
};

/// (lot 27) The Subharmonicon's envelope (subharm/Subharmonicon.hpp: attack, hold, decay) with a
/// SUSTAIN: while the step is held the level falls from the top to it, at the decay's pace, then to
/// nothing once let go. At 100 % the hold of before, to the sample; the powers are worked out only
/// when a time moves (they were at every sample).
struct Env {
	enum Stage { DECAY, ATTACK, HOLD };
	int stage = DECAY;
	float level = 0.f;
	bool lastGate = false;
	float atkAt = -1.f, atkK = 0.f, decAt = -1.f, decK = 0.f, dtAt = 0.f;
	float relAt = -1.f, relK = 0.f;  // (29/12) its RELEASE (seconds); 0 = the decay
	void reset() {
		stage = DECAY;
		level = 0.f;
		lastGate = false;
	}
	float process(bool trigger, bool gate, float attack, float decay, float sustain, float dt, float release = 0.f) {
		if ((trigger || (gate && !lastGate)) && stage != ATTACK)
			stage = ATTACK;
		lastGate = gate;
		if (release > 0.f && (release != relAt || dt != dtAt)) {
			relAt = release;
			relK = std::exp(-dt * 4.605f / release);
		}
		else if (dt != dtAt)
			relAt = -1.f;
		if (attack != atkAt || decay != decAt || dt != dtAt) {
			atkAt = attack, decAt = decay, dtAt = dt;
			atkK = 1.f - std::exp(-dt / (attack / 1.4663f));
			decK = std::exp(-dt * 4.605f / decay);
		}
		if (stage == ATTACK) {
			level += (1.3f - level) * atkK;
			if (level >= 1.f) {
				level = 1.f;
				stage = gate ? HOLD : DECAY;
			}
		}
		else if (stage == HOLD) {
			if (sustain >= 1.f)
				level = 1.f;
			else
				level = sustain + (level - sustain) * decK;
			if (!gate)
				stage = DECAY;
		}
		else {
			level *= release > 0.f && !gate ? relK : decK;
			if (level < 1e-5f)
				level = 0.f;
		}
		return level;
	}
};

struct Voice {
	subh::Voice vco[2];
	subh::Ladder ladder;
	core::OwnFilter own;  // (lot2012 filtres) MODEL: SUBH (0) = the ladder, as before
	Env fenv, aenv;
	core::velvol::Follower force;  // (lot 27) VEL>VOL
	bool alive = false;            // (lot 27) no two notes quite the same (a new LIANE; a patch of before: no)
	uint32_t noteCount = 0;
	float cutOff = 0.f, cutOffNow = 0.f, decMul = 1.f, tuneOff[2] = {};  // what this note got
	DriveSpot spot[2];             // (29/12) before, after the filter
	float placeNow = 1.f;          // 1 = after (as before); in 10 ms from one to the other
	core::shape::Dirt fold;        // its FOLD (its drive stays at 0)
	core::shape::Set foldSet;
	float relAt = -1.f, relIs = 0.f, frelAt = -1.f, frelIs = 0.f;  // the last RELEASE and F.REL, in seconds
	float sampleRate = 48000.f;
	float target[2] = {-1.f, -1.f};  // volts of each VCO (target of the glide)
	float now[2] = {-1.f, -1.f};
	float penvOct = 0.f;  // (lot1512 sounddesign) the pitch envelope of MOD:PITCH, octaves (PushLiane sets it; 0 = as before)
	bool has[2] = {false, false};    // a liane played this VCO (else it follows the other)
	bool trig = false;
	int gateLeft = 0;
	float vel = 0.f;
	float level = 0.f;  // a follower, for the panel
	// The last knob of GLIDE and the last pitches, and what they gave (std::exp and exp2 only when they move).
	float glideAt = -1.f, glideIs = 1.f;
	float pitchAt[2] = {-1e9f, -1e9f}, pitchHz[2] = {};

	void setSampleRate(float sr) {
		sampleRate = sr > 1000.f ? sr : 48000.f;
		glideAt = -1.f;
		ladder.setSampleRate(sampleRate);
		own.setSampleRate(sampleRate);
	}
	void reset() {
		for (auto& o : vco)
			o.reset();
		ladder.reset();
		own.reset();
		fenv.reset();
		aenv.reset();
		force = core::velvol::Follower();
		cutOff = cutOffNow = 0.f;
		decMul = 1.f;
		tuneOff[0] = tuneOff[1] = 0.f;
		trimFresh = true;
		for (DriveSpot& d : spot)
			d.reset();
		fold.reset();
		gateLeft = 0;
		smPrimed = false;
		trig = false;
	}
	/// A hit of liane `lane` (its VCO: lanes 1 and 3 VCO 1, 2 and 4 VCO 2).
	void note(int lane, float volts, float velocity, int gateSamples) {
		int o = lane & 1;
		target[o] = volts;
		if (!has[o])
			now[o] = volts;
		has[o] = true;
		trig = true;
		gateLeft = gateSamples;
		vel = fold.vel = velocity;
		if (alive) {  // (lot 27) an analog voice never strikes twice the same: the cutoff within a
			// semitone and a half, the decay within 6 %, each VCO within 3 cents
			const uint32_t h = hash32(++noteCount * 2654435761u);
			cutOff = (unit01(h) - 0.5f) * (0.25f / 9.966f);  // of the knob's travel (9.966 octaves)
			decMul = 1.f + 0.12f * (unit01(hash32(h ^ 0xD1u)) - 0.5f);
			tuneOff[o] = (unit01(hash32(h ^ 0xD2u)) - 0.5f) * (6.f / 1200.f);
		}
	}
	/// Which VCOs the lianes play now (the module, at each change of targets).
	void playedBy(bool vco1, bool vco2) {
		has[0] = has[0] && vco1;
		has[1] = has[1] && vco2;
	}
	/// One sample, volts (`v` the controls as they play).
	float process(const float* v) {
		const float dt = 1.f / sampleRate;
		const float interval = std::round(v[P_INTERVAL]) / 12.f;
		float tgt[2] = {target[0], target[1]};
		if (!has[1] && has[0])
			tgt[1] = tgt[0] + interval;
		else if (!has[0] && has[1])
			tgt[0] = tgt[1] - interval;
		float glide = v[P_GLIDE];
		if (glide != glideAt) {
			glideAt = glide;
			glideIs = glide <= 0.001f ? 1.f : 1.f - std::exp(-dt / (0.002f + 0.5f * glide * glide));
		}
		const float a = glideIs;
		for (int o = 0; o < 2; o++)
			now[o] += (tgt[o] - now[o]) * a;
		int wave = static_cast<int>(std::lround(v[P_WAVE]));
		int div[2] = {static_cast<int>(std::lround(v[P_SUB1])), static_cast<int>(std::lround(v[P_SUB2]))};
		for (int& d : div)
			d = d < 1 ? 1 : (d > 16 ? 16 : d);
		float mixV = 0.f, mixS = 0.f;
		for (int o = 0; o < 2; o++) {
			float pitch = penvOct == 0.f ? now[o] : now[o] + penvOct;  // (lot1512 sounddesign) + P ENV
			if (alive)
				pitch += tuneOff[o];  // (lot 27)
			if (pitch != pitchAt[o]) {
				pitchAt[o] = pitch;
				const float f = subh::kFreqC4 * std::exp2(pitch);
				pitchHz[o] = f < 8.f ? 8.f : (f > 12000.f ? 12000.f : f);
			}
			const float hz = pitchHz[o];
			float out[3];
			vco[o].process(hz * dt, div, wave, false, 0.f, out);
			mixV += out[0];
			mixS += out[1] + out[2];
		}
		float sm = v[P_SUBMIX];
		float x = (1.f - sm) * 0.5f * mixV + sm * 0.25f * mixS;
		bool gate = gateLeft > 0;
		if (gateLeft > 0)
			gateLeft--;
		float fatk = 0.001f + 2.f * v[P_FATK] * v[P_FATK], fdec = 0.01f + 4.f * v[P_FDEC] * v[P_FDEC];
		float atk = 0.001f + 2.f * v[P_ATK] * v[P_ATK], dec = 0.01f + 6.f * v[P_DEC] * v[P_DEC];
		// (lot 27) VEL>VOL: the force in the level (below) and in the filter, as on RACINE and SPORE
		const float vv = v[P_VELVOL];
		const float loud = force.process(vv, forceOf(vel), trig, trig && aenv.level < 1e-3f, false, dt);
		const float sus = v[P_SUSTAIN];
		if (alive)
			dec *= decMul, fdec *= decMul;
		if (v[P_REL] != relAt)  // (29/12)
			relIs = ownpoly::addedRelease(relAt = v[P_REL]);
		if (v[P_FREL] != frelAt)
			frelIs = ownpoly::addedRelease(frelAt = v[P_FREL]);
		float fe = fenv.process(trig, gate, fatk, fdec, v[P_FSUS] < 0.f ? sus : v[P_FSUS], dt, frelIs);
		float ae = aenv.process(trig, gate, atk, dec, sus, dt, relIs);
		trig = false;
		// (v10) CUTOFF, F.ENV and DRIVE glide over about 8 ms: a detent turned
		// fast was a step (v8: CUTOFF down to the bottom 3.6 V of corner, DRIVE
		// 0 -> 60 % 3.8 to 5.6 V, 8 clicks in 90). At rest they are the knobs
		// exactly (a patch plays as before to the sample).
		if (smRate != sampleRate) {
			smRate = sampleRate;
			smCoef = 1.f - std::exp(-dt / 0.008f);
			msCoef = 1.f - std::exp(-dt / 0.03f);
			drCoef = 1.f - std::exp(-dt / 0.04f);
			wetStep = dt / 0.01f;
		}
		auto glideTo = [&](float& now, float to) {
			if (!smPrimed)
				now = to;
			now += (to - now) * smCoef;
			if (std::fabs(to - now) < 1e-5f)
				now = to;
		};
		glideTo(cutNow, v[P_CUTOFF]);
		glideTo(fenvNow, v[P_FENV]);
		{  // DRIVE glides slower (40 ms): its make-up follows over 30 ms, a faster
			// rise stepped the level before the make-up caught it
			if (!smPrimed)
				driveNow = v[P_DRIVE];
			driveNow += (v[P_DRIVE] - driveNow) * drCoef;
			if (std::fabs(v[P_DRIVE] - driveNow) < 1e-5f)
				driveNow = v[P_DRIVE];
		}
		smPrimed = true;
		if (cutOffNow != cutOff)  // (lot 27) this note's own
			cutOffNow = std::fabs(cutOff - cutOffNow) < 1e-5f ? cutOff : cutOffNow + (cutOff - cutOffNow) * smCoef;
		const float at = cutOffNow == 0.f && force.tone == 0.f ? cutNow : cutNow + cutOffNow + force.tone;
		float cut = 20.f * std::pow(1000.f, at) * std::exp2(5.f * fenvNow * fe);
		cut = cut < 20.f ? 20.f : (cut > 20000.f ? 20000.f : cut);
		// (29/12) The drive and the fold at the place chosen: here, or after the filter (below).
		const float drive = driveNow;  // (v10) glided
		const int driveType = static_cast<int>(std::lround(v[P_DTYPE]));
		{
			const float to = v[P_DPLACE] >= 0.5f ? 1.f : 0.f;
			if (placeNow != to)
				placeNow = std::fabs(to - placeNow) <= wetStep ? to : placeNow + (to > placeNow ? wetStep : -wetStep);
		}
		if (placeNow < 1.f)
			x = spot[0].process(x, drive, driveType, 1.f - placeNow, 1.f, sampleRate, msCoef, wetStep);
		foldSet.v[core::shape::SH_FOLD] = v[P_FOLD];
		foldSet.v[core::shape::SH_FSYM] = v[P_FSYM];
		foldSet.v[core::shape::SH_FLEVEL] = v[P_FLEVEL];
		foldSet.v[core::shape::SH_FVEL] = v[P_FVEL];
		foldSet.v[core::shape::SH_FPLACE] = v[P_FPLACE];
		foldSet.v[core::shape::SH_FTYPE] = v[P_FTYPE];
		fold.before1(x, foldSet, sampleRate, 1.f);
		// (lot2012 filtres) MODEL: SUBH = the ladder below, as before; a model =
		// FILTER+'s cell at the same cutoff (15 ms between them), one cell (mono).
		own.step(core::ownFilterModel(v[P_FMODEL]));
		float y = 0.f;
		if (own.needOwn()) {
			if (own.ownFresh())
				ladder.reset();
			y = ladder.process(x, cut, v[P_RESO]);
			// (v10) RESO no longer a volume knob: the ladder thins the note as RESO
			// rises then whistles at the top (v8: +4.6 LU at 0 %, -2.4 at 50 %, +6.5 at
			// 100 %, against its default 25 %). Its level brought back to the default's
			// (tools/v10_rythme.cpp lreso, by eighths); at 25 % the gain is 1 exactly.
			if (v[P_RESO] != resoAt) {
				resoAt = v[P_RESO];
				resoGain = resoLevelGain(resoAt);
			}
			if (resoGain != 1.f)
				y *= resoGain;
		}
		if (own.needPlus()) {
			float pl = kOwnIn * x, pr = pl, yr = y;
			own.plus(pl, pr, std::log2(cut * (1.f / 20.f)), v[P_RESO], true);
			own.blend(y, yr, pl * (kOwnOut / kOwnIn), pr);
		}
		// (v6) DRIVE before the amp envelope, on the filter's out brought to the
		// full scale the drive is calibrated on (kDriveIn): the drive's make-up
		// holds the level of a steady tone, so turning DRIVE thickens the note
		// without sustaining its decay into a louder one (it was +13 to +16 LU
		// after the envelope, a volume knob).
		if (placeNow > 0.f)
			y = spot[1].process(y, drive, driveType, placeNow, kDriveIn, sampleRate, msCoef, wetStep);
		fold.after1(y, foldSet, sampleRate, kDriveIn);  // (29/12)
		y *= ae * levelOf(vv, loud);
		if (v[P_TRIM] != trimAt || trimFresh) {  // (lot 27) the sound's own level: up in 8 ms, down in 1 (the
			trimAt = v[P_TRIM];                  // first hit of a GEN kept the gain of the sound before: 10 V)
			trimTo = std::pow(10.f, trimAt / 20.f);
			trimNow = trimFresh ? trimTo : trimNow;
			trimFresh = false;
		}
		if (trimNow != trimTo) {
			trimNow += (trimTo - trimNow) * (trimTo < trimNow ? std::min(1.f, 8.f * smCoef) : smCoef);
			if (std::fabs(trimTo - trimNow) < 1e-5f)
				trimNow = trimTo;
		}
		y *= trimNow;
		float outV = kOutVolts * v[P_LEVEL] * 2.4f * y;  // a struck note near 5 V peak at LEVEL 0.7, as the other machines
		outV = outGuard(outV);
		if (!std::isfinite(outV)) {
			reset();
			outV = 0.f;
		}
		float r = std::fabs(outV);
		level = r > level ? r : level * 0.9995f;
		return outV;
	}
	/// (lot 27) The force as VEL>VOL's law counts it: a plain step of a liane (80 %) is its plain one.
	static float forceOf(float vel) {
		constexpr float kPlainVel = 0.8f, p = core::velvol::kPlain;
		return vel <= kPlainVel ? vel * (p / kPlainVel) : p + (vel - kPlainVel) * ((1.f - p) / (1.f - kPlainVel));
	}
	/// The level of the note: the law of before (9 dB from the softest to the hardest) at 0 %, giving way
	/// to VEL>VOL's from a fresh lead's amount up; a plain step the same at every amount.
	float levelOf(float amount, float loud) const {
		const float was = 0.35f + 0.65f * vel;
		if (!(amount > 0.f))
			return was;
		constexpr float kPlainWas = 0.35f + 0.65f * 0.8f;
		const float m = amount >= core::velvol::kFreshLead ? 1.f : amount / core::velvol::kFreshLead;
		return was + (kPlainWas * loud - was) * m;
	}
	/// (v10) The gain that keeps the note's loudness as RESO turns (dB by eighths, measured).
	static float resoLevelGain(float r) {
		static constexpr float kDb[9] = {-4.7f, -1.9f, 0.f, 1.5f, 2.5f, 3.1f, 2.7f, 1.5f, -3.6f};
		r = r < 0.f ? 0.f : (r > 1.f ? 1.f : r);
		if (r == 0.25f)
			return 1.f;
		float f = r * 8.f;
		int i = static_cast<int>(f);
		if (i >= 8)
			return std::pow(10.f, kDb[8] / 20.f);
		float d = kDb[i] + (kDb[i + 1] - kDb[i]) * (f - static_cast<float>(i));
		return std::pow(10.f, d / 20.f);
	}
	float resoAt = -1.f, resoGain = 1.f;
	float trimAt = 0.f, trimTo = 1.f, trimNow = 1.f;  // (lot 27)
	bool trimFresh = true;
	/// (v10) CUTOFF, F.ENV, DRIVE as they play (glided), the glide's coefficient.
	float cutNow = 0.f, fenvNow = 0.f, driveNow = 0.f, smCoef = 1.f, msCoef = 1.f, drCoef = 1.f, wetStep = 1.f, smRate = -1.f;
	bool smPrimed = false;
	/// (v6) The filter's out that the drive meets as its full scale.
	static constexpr float kDriveIn = 0.5f;
	/// (lot2012 filtres) The voice before its filter onto the Rack volts FILTER+'s
	/// cells are made for (+/-5 V; the voice's own runs near +/-1), and back.
	static constexpr float kOwnIn = 5.f;
	/// The models' level brought to the ladder's: CLEAN 12 came out 6.5 dB over
	/// SUBH (GEN style 1, defaults: build/tmp/ll.cpp); the low-passes now sit
	/// within about 2 dB of it, the high and band passes lower (no bass).
	static constexpr float kOwnOut = 0.47f;
	/// (v6) The out's guard, as FORET's bus: untouched up to 6 V, then a tanh
	/// to a 10 V ceiling (slope 1 at the knee): LEVEL and DRIVE at the top
	/// cannot send 20 V to Core and the sends.
	static float outGuard(float x) {
		constexpr float knee = 6.f, room = 4.f;
		float a = std::fabs(x);
		if (a <= knee)
			return x;
		float y = knee + room * std::tanh((a - knee) / room);
		return x < 0.f ? -y : y;
	}
	/// Silent and asleep: no envelope and no gate (the machine skips process()).
	bool asleep() const { return aenv.level <= 0.f && gateLeft <= 0 && !trig; }
};

/// (lot 27) HOW LOUD A SOUND OF THE VOICE IS, worked out before it plays: one plain note of it,
/// K-weighted (ECORCE's meter), on a voice apart at 16 kHz (5 ms of audio time for a GEN, nothing
/// allocated once built). A GEN of the sound sets TRIM with it, so that a dark sound and a bright
/// one come at the level of a new LIANE's on the same notes; a MUTATE keeps the level it finds.
struct Probe {
	static constexpr float kRate = 16000.f;
	Voice voice;
	ecorce::KWeighting k;
	Probe() {
		voice.setSampleRate(kRate);
		k.setSampleRate(kRate);
	}
	/// The loudest tenth of a second (dB, 0 = 1 V rms), its peak in volts. `volts`: the note of each
	/// VCO, `plays`: those the lianes play.
	float loudness(const float* v, const float* volts, const bool* plays, float& peak) {
		std::copy(v, v + P_COUNT, at);
		at[P_TRIM] = at[P_GLIDE] = at[P_VELVOL] = 0.f;
		at[P_LEVEL] = param(P_LEVEL).def;
		voice.reset();
		voice.has[0] = voice.has[1] = false;
		k.reset();
		const float held = 0.12f + 2.f * at[P_ATK] * at[P_ATK];
		for (int o = 0; o < 2; o++)
			if (plays[o])
				voice.note(o, volts[o], 0.8f, static_cast<int>(held * kRate));
		constexpr int kHop = static_cast<int>(0.025f * kRate);
		const int hops = std::min(24, 4 + static_cast<int>(held / 0.025f));
		double sum[4] = {}, best = 0.0;
		peak = 0.f;
		for (int h = 0; h < hops; h++) {
			double e = 0.0;
			for (int i = 0; i < kHop; i++) {
				const float y = voice.process(at);
				peak = std::max(peak, std::fabs(y));
				const double w = k.process(y);
				e += w * w;
			}
			sum[h & 3] = e / kHop;
			best = std::max(best, 0.25 * (sum[0] + sum[1] + sum[2] + sum[3]));
		}
		return best > 1e-10 ? static_cast<float>(10.0 * std::log10(best)) : -100.f;
	}
	/// The TRIM that brings `v` to `target` dB, its plain note never over 4.4 V of peak: an accent
	/// (+2.6 dB) then stays under the 6 V of outGuard's knee.
	static float trimFor(float target, float loud, float peak) {
		float t = target - loud;
		if (peak > 1e-3f)
			t = std::min(t, 20.f * std::log10(4.4f / peak));
		return clampParam(P_TRIM, 0.1f * std::round(10.f * t));
	}
	float at[P_COUNT] = {};
};

// --- GEN and MUTATE -------------------------------------------------------------------------
// (v4 balayage) A second page of eight after the eight of before (Shift + New
// held + Right): their numbers never move, an old patch GENs as it did.
enum GenStyle {
	GS_POLY, GS_TRIBE, GS_TEKNO, GS_PSY, GS_DARK, GS_CHILL, GS_LABY, GS_EUCLID,
	GS_HARDCORE, GS_HITECH, GS_GOA, GS_FOREST, GS_AMBIENT, GS_DOWNTMPO, GS_HARDTEK, GS_FULLON,
	GS_DUB, GS_INDUS,  // (v6) a third page: as FORET's (offbeats and long gates; the machine-room)
	// (v10) the two styles of the charter LIANE had not: HARDTECH (hard techno at
	// 150, FORET's and RACINE's), PSYCHILL (CHILL stays: an old patch GENs as it did)
	GS_HARDTECH, GS_PSYCHILL,
	// (lot 1212 styles) the genres of the rack LIANE had not, and FREE (no frame)
	GS_TECHNO, GS_MENTAL, GS_ACIDCORE, GS_FREE,
	// (lot2012 liane) a fourth page: the groove, the jazzy, the latin, the
	// classical (ANALYSE_FINALE3, LIANE manque 2), four variants each by the seed
	GS_HOUSE, GS_DISCO, GS_FUNK, GS_JAZZ, GS_SWING, GS_LATIN, GS_AFRO, GS_CLASSIC,
	GS_COUNT
};
constexpr int kGenStylesOld = 8;  // the first page, the eight of before v4
constexpr const char* kGenNames[GS_COUNT] = {"POLY",     "TRIBE",   "TEKNO", "PSY",    "DARKPSY",    "CHILL",    "LABY",    "EUCLID",
                                             "HARDCORE", "HI-TECH", "GOA",   "FOREST", "AMBIENT", "DOWNTMPO", "HARDTEK", "FULL-ON",
                                             "DUB",      "INDUS",   "HARDTECH", "PSYCHILL", "TECHNO", "MENTAL", "ACIDCORE", "FREE",
                                             "HOUSE",    "DISCO",   "FUNK",  "JAZZ",   "SWING",   "LATIN",    "AFRO",    "CLASSIC"};

struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed) : s(seed ? seed : 1u) {}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	int in(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<uint32_t>(hi - lo + 1)); }
	bool chance(float p) { return uni() < p; }
};

/// `pulses` hits spread over `len` steps (Bjorklund), rotated by `rot`: the bits.
inline int euclidBits(int pulses, int len, int rot) {
	int bits = 0;
	if (len <= 0)
		return 0;
	for (int s = 0; s < len; s++)
		if (((s * pulses) % len) < pulses)
			bits |= 1 << ((s + rot) % len);
	return bits;
}

/// (lot 27) The laws of GEN's draws (Surface::drawLaw, "drawLaw" in the patch, absent = 1: a patch of
/// before draws as it did). 2: the fixed rhythms have kin, the lines are shaped, accents, a phrase.
constexpr int kDrawLaw1 = 1, kDrawLawPro = 2, kDrawLawLast = 2;
/// (lot 27) Twelve styles wrote liane 1 (and 2) with the same eight steps at every draw. One time in
/// three those, else one of their kin: the same place in the bar (the rolling bass keeps its gap on
/// the kick, the offbeats stay off the beat), a hit more or less.
inline int rhythmKin(int bits, uint32_t h) {
	static constexpr uint8_t k[7][9] = {
		{0xEE, 0xEE, 0xEE, 0x6E, 0xCE, 0xEC, 0xE6, 0xEA, 0xAE},  // the three after the kick
		{0xFF, 0xFF, 0xFF, 0x7F, 0xBF, 0xFB, 0xF7, 0xDF, 0xFD},  // every one
		{0xAA, 0xAA, 0xAA, 0xEA, 0xAE, 0xBA, 0x8A, 0xA8, 0x2A},  // the offbeats
		{0x55, 0x55, 0x55, 0x75, 0x5D, 0xD5, 0x57, 0x51, 0x15},  // the beats
		{0xDB, 0xDB, 0xB6, 0x6D, 0xDA, 0xD6, 0x5B, 0xDD, 0xBB},  // two and one
		{0x44, 0x44, 0x44, 0x46, 0xC4, 0x64, 0x4C, 0x54, 0x45},  // the backbeat
		{0x49, 0x49, 0x92, 0x4A, 0x52, 0x29, 0x25, 0xC9, 0x59},  // three and three
	};
	for (const auto& row : k)
		if (bits == row[0])
			return row[h % 9u];
	return bits;
}
/// (lot 27) The eight notes were eight dice: no motif, no ending. One line in two says its first half
/// again and ends otherwise; liane 1 starts home, and a line whose hits all fall on one note moves one.
inline void shapeNotes(int lane, uint32_t h, int len, int bits, float* v) {
	const int half = len / 2;
	if (half >= 3 && unit01(h) < 0.55f)
		for (int s = half; s < len - 1 - static_cast<int>(hash32(h ^ 1u) % 2u); s++)
			v[stepParam(lane, s)] = v[stepParam(lane, s - half)];
	int first = -1, last = -1;
	bool same = true;
	for (int s = 0; s < len; s++)
		if ((bits >> s) & 1) {
			if (first < 0)
				first = s;
			else if (v[stepParam(lane, s)] != v[stepParam(lane, first)])
				same = false;
			last = s;
		}
	if (first < 0)
		return;
	if (lane == 0) {
		same = same && v[stepParam(lane, first)] == 0.f;
		v[stepParam(lane, first)] = 0.f;
	}
	if (same && last > first) {
		static constexpr int kStep[4] = {2, 4, -1, 1};
		v[stepParam(lane, last)] = clampParam(stepParam(lane, last), v[stepParam(lane, first)] + static_cast<float>(kStep[hash32(h ^ 2u) % 4u]));
	}
}
/// (lot 27) ACCENT and PHRASE of a draw, dice of their own: wide accents where the groove is, long
/// phrases where it breathes.
inline void genLife(int st, uint32_t seed, float* v) {
	Rng r(hash32(seed ^ 0x4C494645u) | 1u);
	const bool slow = st == GS_CHILL || st == GS_AMBIENT || st == GS_DOWNTMPO || st == GS_PSYCHILL || st == GS_DUB || st == GS_CLASSIC;
	const bool groove = st == GS_JAZZ || st == GS_SWING || st == GS_LATIN || st == GS_AFRO || st == GS_HOUSE || st == GS_DISCO || st == GS_FUNK || st == GS_TRIBE;
	const float lo = slow ? 0.25f : groove ? 0.6f : 0.4f;
	v[P_ACCENT] = lo + (slow ? 0.35f : 0.4f) * r.uni();
	v[P_PHRASE] = static_cast<float>(st == GS_FREE ? r.in(PH_OFF, PH_8) : slow ? (r.chance(0.6f) ? PH_8 : PH_4) : r.chance(0.25f) ? PH_2 : r.chance(0.65f) ? PH_4 : PH_8);
}

/// (lot 0812, A8) The degree of `sc` nearest to `semis` semitones from the root;
/// between two, the one farther from the root (a step stays a step).
inline int semisToDegree(const theory::Scale& sc, int semis) {
	if (sc.size <= 0)
		return 0;
	int best = 0, bestGap = 1 << 20;
	for (int d = -3 * sc.size; d <= 3 * sc.size; d++) {
		int gap = std::abs(degreeSemis(sc.semis, sc.size, d) - semis);
		if (gap < bestGap || (gap == bestGap && std::abs(d) > std::abs(best))) {
			best = d;
			bestGap = gap;
		}
	}
	return best;
}

/// A line of `len` notes in a style: degrees around the root. (lot 0812, A8)
/// The pools are written in semitones (the octave, the fifth, the tritone...)
/// and were stored as degrees: an "octave" of 12 played 12 degrees, octave and
/// a sixth (jumps of 24 to 34 semitones). They become the nearest degrees of
/// `sc`, the scale that plays (Core's), so the intervals of each style sound.
inline void genNotes(Rng& r, int style, int lane, float* v, const theory::Scale& sc) {
	static const int pools[GS_COUNT][8] = {
		{0, 2, 4, 7, 9, 11, 14, 5},   // POLY: the scale, wide
		{0, 0, 7, 3, 0, 5, 0, 10},    // TRIBE: the root and its fifth
		{0, 0, 0, 7, 0, 3, 0, 0},     // TEKNO: one note that turns
		{0, 1, 0, 3, 0, 7, 5, 0},     // PSY: the root rolling, a step
		{0, -1, 0, -2, 0, 1, 0, -5},  // DARK: under and around the root
		{0, 2, 4, 9, 7, 11, 14, 4},   // CHILL: open, high
		{0, 3, 5, 7, 10, 12, -2, 2},  // LABY: anything
		{0, 4, 7, 0, 2, 9, 7, 0},     // EUCLID
		{0, 0, 1, 0, -5, 0, 3, 0},    // HARDCORE: the root hammered, a semitone, the low fifth
		{0, 12, 7, 1, 13, 0, 6, -1},  // HI-TECH: octave jumps, the tritone, chromatic
		{0, 1, 3, 5, 7, 8, 10, 12},   // GOA: the phrygian scale, up and down
		{0, 1, -2, 6, 0, 3, -1, 0},   // FOREST: dark, organic, the tritone
		{0, 7, 12, 4, 9, 14, 2, 5},   // AMBIENT: wide, open, high
		{0, 3, 5, 7, 10, 0, -2, 12},  // DOWNTMPO: the minor pentatonic
		{0, 0, 12, 0, -2, 0, 3, 0},   // HARDTEK: the root, its octave
		{0, 0, 12, 0, 7, 1, 3, 0},    // FULL-ON: the rolling root, a step
		{0, 0, 7, 0, 5, 0, 10, 3},    // (v6) DUB: the root, its fifth and fourth, the minor seventh
		{0, 0, 1, 0, 6, 0, -1, 0},    // (v6) INDUS: the root hammered, the semitone, the tritone
		{0, 0, 0, 12, 0, -2, 0, 3},   // (v10) HARDTECH: the root rumbling, its octave, the minor seventh below, the third
		{0, 3, 7, 10, 5, 12, -2, 0},  // (v10) PSYCHILL: the minor seventh chord, open, a fourth
		{0, 0, 3, 0, 7, 0, 10, 0},    // (lot 1212 styles) TECHNO: the root, the minor chord's notes, few
		{0, 1, 0, 12, 0, 7, -2, 3},   // MENTAL: the acid that walks, the octave, the semitone
		{0, 0, 12, 0, 1, 0, 7, 0},    // ACIDCORE: the root hammered, its octave, the semitone
		{0, 2, 5, 7, 11, 3, 14, 6},   // FREE: anything (14 semitones wide at most, as the widest pools)
		{0, 0, 7, 0, 10, 0, 3, 5},    // (lot2012 liane) HOUSE: the root, the organ's minor seventh chord
		{0, 12, 0, 12, 7, 0, 10, 5},  // DISCO: the octave bass, the fifth, the seventh
		{0, 0, 12, 10, 7, 0, 3, 5},   // FUNK: the root slapped, its octave, the minor pentatonic
		{0, 4, 7, 11, 9, 2, 5, -1},   // JAZZ: the major seventh chord, the sixth, the leading note
		{0, 4, 7, 9, 12, 7, 4, 2},    // SWING: the sixth chord of the big band
		{0, 7, 12, 7, 5, 0, 7, 10},   // LATIN: the tumbao, root and fifth
		{0, 3, 5, 7, 10, 0, 0, 7},    // AFRO: the minor pentatonic around the root
		{0, 4, 7, 4, 0, 7, 12, 5},    // CLASSIC: the triad broken (Alberti), the fourth
	};
	for (int s = 0; s < kSteps; s++) {
		int n = pools[style][r.in(0, 7)];
		if (style == GS_TEKNO || style == GS_PSY)
			n = r.chance(0.65f) ? 0 : n;
		else if (style == GS_HARDTEK || style == GS_FULLON || style == GS_HARDCORE || style == GS_HARDTECH)
			n = r.chance(0.55f) ? 0 : n;
		if (lane == 3 && style != GS_DARK && style != GS_FOREST && style != GS_AMBIENT)
			n += r.chance(0.5f) ? 7 : 0;
		n = semisToDegree(sc, n);
		v[stepParam(lane, s)] = static_cast<float>(n < kStepMin ? kStepMin : (n > kStepMax ? kStepMax : n));
	}
}

/// (v6) The RATE a style plays at (-1: the hand's, kept).
/// (lot2012 liane) JAZZ, SWING and AFRO on the eighth triplets (1/8T): the swing
/// and the 12/8 are written in the bits (a bar = 12 pulses).
inline int genStyleRate(int style) {
	return style == GS_HITECH ? RT_32 : (style == GS_JAZZ || style == GS_SWING || style == GS_AFRO) ? RT_8T : -1;
}
/// (v6) The styles whose lianes start apart (SHIFT drawn): the polyrhythms.
inline bool genStyleShifts(int style) {
	return style == GS_POLY || style == GS_LABY || style == GS_EUCLID || style == GS_FOREST || style == GS_FREE;  // (lot 1212 styles) FREE
}

/// GEN: the four lianes in a style (their targets and lanes stay the hand's).
/// (v6) RATE and SHIFT stay the hand's too, except where the style has its
/// own (HI-TECH's 1/32, the polyrhythms' SHIFT and POLY's SUB, lent: see GenRateLoan).
/// The mutes stay the hand's (four lianes mute: all back, a GEN is heard).
/// (lot 0812, A8) MODE stays the hand's too (a SUB set for RACINE stays SUB):
/// only POLY turns a SCALE liane to SUB, as it drew before. `sc`: the scale
/// that plays (nullptr: Core's first, natural minor), the notes' degrees.
inline void genLianes(int style, uint32_t seed, float* v, GenRateLoan* loan = nullptr, const theory::Scale* sc = nullptr, int law = kDrawLaw1) {
	const theory::Scale& scale = sc ? *sc : theory::mood(0);
	Rng r(seed * 2654435761u + static_cast<uint32_t>(style) * 40503u + 7u);
	style = style < 0 ? 0 : (style >= GS_COUNT ? GS_COUNT - 1 : style);
	auto L = [&](int l, int k, float x) { v[laneParam(l, k)] = clampParam(laneParam(l, k), x); };
	int rate = genStyleRate(style), reset = 0;
	float chaos = 0.f;
	Rng rs(seed * 2246822519u + static_cast<uint32_t>(style) * 3266489917u + 11u);  // (v6) SHIFT's own dice: the rest draws as before
	// (lot2012 liane) the set of dividers, on dice of its own (the rest draws as before)
	const int dv = Rng(seed * 3266489917u + static_cast<uint32_t>(style) * 668265263u + 13u).in(0, 3);
	// (lot2012 styles3) DISCO, JAZZ, SWING, AFRO: the seed's bars (they wrote 16 to 50
	// rhythms in 200 draws), one for the four lianes; only those cases read it.
	Rng rw(seed * 2654435789u + static_cast<uint32_t>(style) * 374761393u + 17u);
	auto oneOf = [&rw](std::initializer_list<int> a) { return a.begin()[rw.in(0, static_cast<int>(a.size()) - 1)]; };
	const int bell = rw.in(0, 3);
	bool allMute = true;
	for (int l = 0; l < kLanes; l++) {
		allMute = allMute && v[laneParam(l, LP_MUTE)] > 0.5f;
		if (loan && loan->sub[l] && static_cast<int>(std::lround(v[laneParam(l, LP_MODE)])) == MD_SUB)
			L(l, LP_MODE, static_cast<float>(MD_SCALE));
		if (loan)
			loan->sub[l] = false;
	}
	for (int l = 0; l < kLanes; l++) {
		int div = 1, len = 8, bits = 0xFF, oct = l == 2 ? -2 : (l == 3 ? 0 : -1), mode = MD_SCALE;
		int shift = -1;  // (lot2012 liane) >= 0: the style's own SHIFT (two lianes that interlock)
		float dens = 1.f, gate = 0.5f, vel = 0.8f;
		switch (style) {
			case GS_POLY: {  // the Subharmonicon: dividers that do not meet
				static const int sets[4][4] = {{3, 4, 5, 7}, {2, 3, 5, 7}, {4, 5, 6, 7}, {3, 5, 7, 11}};
				div = sets[r.in(0, 3)][l];
				len = r.in(4, 8);
				bits = 0xFF;
				if (r.chance(0.4f))
					mode = MD_SUB;
				break;
			}
			case GS_TRIBE: {  // 175 bpm free party: a quarter, offbeats, rolling
				static const int d[4][4] = {{4, 2, 3, 1}, {4, 2, 6, 1}, {4, 2, 3, 2}, {4, 2, 5, 1}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xFF : l == 1 ? 0xAA : l == 2 ? euclidBits(5, 8, r.in(0, 7)) : euclidBits(r.in(5, 7), 8, 0);
				gate = l == 3 ? 0.3f : 0.5f;
				vel = l == 3 ? 0.65f : 0.85f;
				reset = 4;
				break;
			}
			case GS_TEKNO: {
				static const int d[4][4] = {{1, 2, 3, 6}, {1, 2, 3, 4}, {1, 4, 3, 6}, {1, 2, 6, 8}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xEE : euclidBits(r.in(3, 6), 8, r.in(0, 7));
				gate = 0.35f;
				reset = 2;
				break;
			}
			case GS_PSY: {  // the rolling sixteenths of full-on, groups of three
				static const int d[4][4] = {{1, 3, 4, 6}, {1, 3, 2, 6}, {1, 3, 4, 12}, {1, 6, 4, 3}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xEE : euclidBits(r.in(3, 5), 8, r.in(0, 7));
				gate = 0.25f;
				reset = 4;
				break;
			}
			case GS_DARK: {
				static const int d[4][4] = {{1, 3, 5, 7}, {1, 3, 5, 9}, {1, 5, 7, 11}, {1, 3, 7, 13}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = euclidBits(r.in(3, 6), 8, r.in(0, 7));
				dens = 0.85f;
				chaos = 0.25f;
				break;
			}
			case GS_CHILL: {
				static const int d[4][4] = {{4, 6, 8, 12}, {3, 4, 6, 8}, {4, 6, 10, 12}, {2, 6, 8, 16}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = euclidBits(r.in(3, 6), 8, r.in(0, 7));
				gate = 0.8f;
				vel = 0.65f;
				dens = 0.8f;
				break;
			}
			case GS_LABY: {  // the Labyrinth: two registers, bits at random, CHAOS on
				div = r.in(1, 4);
				len = r.in(5, 8);
				bits = static_cast<int>(r.next() & 0xFF) | 1;
				chaos = 0.45f;
				break;
			}
			// (v4 balayage) the second page
			case GS_HARDCORE: {  // 190-200: the bass on the offbeat, short and hammered
				static const int d[4][4] = {{2, 1, 4, 3}, {2, 1, 4, 6}, {2, 1, 4, 5}, {2, 1, 8, 3}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xAA : l == 2 ? 0xFF : euclidBits(r.in(3, 6), 8, r.in(0, 7));
				gate = 0.18f + 0.1f * r.uni();
				vel = 0.9f;
				reset = 4;
				chaos = 0.05f * r.in(0, 2);
				break;
			}
			case GS_HITECH: {  // 190+: thirty-seconds, lines that never sit still (RATE 1/32: genStyleRate)
				static const int d[4][4] = {{1, 2, 3, 5}, {1, 3, 5, 7}, {1, 2, 5, 7}, {1, 3, 4, 5}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				len = r.in(5, 8);
				bits = euclidBits(r.in(len / 2, len - 1), len, r.in(0, len - 1));
				gate = 0.12f + 0.08f * r.uni();
				vel = 0.75f;
				reset = 2;
				chaos = 0.15f + 0.15f * r.uni();
				break;
			}
			case GS_GOA: {  // the rolling sixteenths that sing, a line that climbs
				static const int d[4][4] = {{1, 2, 4, 3}, {1, 2, 4, 6}, {1, 3, 4, 2}, {1, 2, 8, 3}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xFF : l == 1 ? euclidBits(r.in(5, 7), 8, r.in(0, 7)) : euclidBits(r.in(3, 5), 8, r.in(0, 7));
				gate = 0.4f + 0.15f * r.uni();
				vel = 0.8f;
				reset = 8;
				break;
			}
			case GS_FOREST: {  // dark and organic: odd dividers, gaps, a little chaos
				static const int d[4][4] = {{1, 2, 5, 7}, {1, 3, 5, 7}, {1, 2, 7, 9}, {1, 3, 5, 11}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				len = r.in(6, 8);
				bits = euclidBits(r.in(4, len - 1), len, r.in(0, len - 1));
				dens = 0.8f + 0.15f * r.uni();
				gate = 0.25f + 0.1f * r.uni();
				chaos = 0.12f + 0.12f * r.uni();
				reset = r.chance(0.5f) ? 4 : 0;
				break;
			}
			case GS_AMBIENT: {  // long slow notes, few, far apart
				static const int d[4][4] = {{8, 12, 16, 6}, {6, 10, 16, 12}, {8, 12, 14, 5}, {12, 16, 10, 7}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = euclidBits(r.in(2, 4), 8, r.in(0, 7));
				gate = 0.9f + 0.08f * r.uni();
				vel = 0.5f + 0.1f * r.uni();
				dens = 0.7f;
				oct = l == 2 ? -1 : (l == 3 ? 1 : 0);
				break;
			}
			case GS_DOWNTMPO: {  // eighths that lay back, the minor pentatonic
				static const int d[4][4] = {{2, 3, 4, 6}, {2, 3, 6, 8}, {2, 4, 3, 6}, {4, 3, 6, 8}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? euclidBits(r.in(3, 5), 8, 0) : euclidBits(r.in(2, 5), 8, r.in(0, 7));
				gate = 0.55f + 0.15f * r.uni();
				vel = 0.7f;
				dens = 0.85f;
				reset = 4;
				break;
			}
			case GS_HARDTEK: {  // 165-180: the rolling bass with the kick's gap, offbeats
				static const int d[4][4] = {{1, 2, 4, 3}, {1, 2, 4, 6}, {1, 2, 3, 6}, {1, 2, 8, 3}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xEE : l == 1 ? 0xAA : euclidBits(r.in(3, 6), 8, r.in(0, 7));
				gate = 0.28f + 0.08f * r.uni();
				vel = 0.85f;
				reset = 4;
				break;
			}
			case GS_FULLON: {  // the rolling bass KBBB, groups of three above
				static const int d[4][4] = {{1, 3, 2, 4}, {1, 3, 2, 6}, {1, 3, 4, 6}, {1, 6, 2, 3}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xEE : euclidBits(r.in(3, 6), 8, r.in(0, 7));
				gate = 0.2f + 0.06f * r.uni();
				vel = 0.85f;
				reset = r.chance(0.5f) ? 4 : 8;
				chaos = 0.05f;
				break;
			}
			case GS_DUB: {  // (v6) the offbeat skank and long gates, an echo's room between the notes
				static const int d[4][4] = {{2, 4, 3, 8}, {2, 4, 6, 8}, {2, 8, 3, 16}, {2, 3, 4, 12}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xAA : l == 1 ? euclidBits(r.in(2, 4), 8, r.in(0, 7)) : euclidBits(r.in(2, 3), 8, r.in(0, 7));
				gate = l == 0 ? 0.3f : 0.75f + 0.15f * r.uni();
				vel = 0.75f;
				dens = 0.85f;
				reset = 4;
				break;
			}
			case GS_INDUS: {  // (v6) the machine-room: straight, short, metallic, a gap that comes back
				static const int d[4][4] = {{1, 2, 3, 4}, {1, 2, 3, 6}, {1, 2, 5, 4}, {1, 3, 2, 4}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xEE : l == 1 ? 0xDB : euclidBits(r.in(4, 6), 8, r.in(0, 7));
				gate = 0.12f + 0.1f * r.uni();
				vel = 0.9f;
				reset = 4;
				chaos = 0.05f * r.in(0, 2);
				break;
			}
			case GS_HARDTECH: {  // (v10) 145-155: the rumble off the kick (the three sixteenths after it), offbeats above
				static const int d[4][4] = {{1, 2, 4, 3}, {1, 2, 4, 6}, {1, 2, 3, 8}, {1, 2, 8, 3}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xEE : l == 1 ? 0x44 : euclidBits(r.in(3, 5), 8, r.in(0, 7));
				gate = l == 0 ? 0.2f + 0.06f * r.uni() : 0.3f + 0.1f * r.uni();
				vel = 0.88f;
				reset = 4;
				break;
			}
			case GS_PSYCHILL: {  // (v10) 95-110: slow dividers, long gates, a few notes that breathe
				static const int d[4][4] = {{3, 4, 6, 8}, {3, 4, 6, 12}, {4, 6, 8, 12}, {2, 3, 6, 8}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = euclidBits(r.in(3, 5), 8, r.in(0, 7));
				gate = 0.7f + 0.15f * r.uni();
				vel = 0.68f;
				dens = 0.8f;
				chaos = 0.1f;
				break;
			}
			// --- (lot 1212 styles) ---
			case GS_TECHNO: {  // 130: hypnotic, the dividers of the four on the floor, few notes, short
				static const int d[4][4] = {{2, 3, 4, 8}, {2, 3, 6, 8}, {2, 4, 3, 16}, {2, 3, 4, 6}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0x55 : euclidBits(r.in(2, 4), 8, r.in(0, 7));
				gate = 0.3f;
				vel = 0.8f;
				reset = 4;
				break;
			}
			case GS_MENTAL: {  // 190: the acid of the free party, the offbeats, rolling, a little chaos
				static const int d[4][4] = {{1, 2, 3, 1}, {1, 2, 3, 6}, {1, 2, 6, 1}, {1, 2, 5, 3}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xFF : l == 1 ? 0xAA : euclidBits(r.in(5, 7), 8, r.in(0, 7));
				gate = 0.25f;
				vel = 0.9f;
				chaos = 0.15f;
				reset = 4;
				break;
			}
			case GS_ACIDCORE: {  // 200: every sixteenth hammered, the octave
				static const int d[4][4] = {{1, 1, 2, 4}, {1, 1, 3, 4}, {1, 2, 2, 4}, {1, 1, 2, 3}};  // (lot2012 liane) 4 sets, the seed draws one (0 = the one of before)
				div = d[dv][l];
				bits = l == 0 ? 0xFF : euclidBits(r.in(6, 8), 8, r.in(0, 7));
				gate = 0.2f;
				vel = 0.95f;
				reset = 2;
				break;
			}
			case GS_FREE: {  // no frame: any divider, any length, any bits (LIBERTE 50 % at least on top)
				div = r.in(1, 7);
				len = r.in(3, 8);
				bits = static_cast<int>(r.next() & 0xFFu) | 1;
				dens = 0.5f + 0.5f * r.uni();
				oct = r.in(-2, 1);
				gate = 0.1f + 0.8f * r.uni();
				vel = 0.6f + 0.35f * r.uni();
				chaos = 0.4f * r.uni();
				break;
			}
			// --- (lot2012 liane) the fourth page: four variants each (dv) ---
			case GS_HOUSE: {  // 124: the offbeat (div 2), a syncope of three, the quarters, the hats
				static const int d[4][4] = {{2, 3, 4, 1}, {2, 3, 8, 1}, {2, 6, 4, 1}, {2, 3, 4, 2}};
				div = d[dv][l];
				bits = l == 0 ? 0xAA : l == 1 ? euclidBits(r.in(3, 5), 8, r.in(0, 7)) : l == 2 ? 0xFF : (div == 1 ? 0xEE : 0xAA);
				gate = l == 0 ? 0.25f : 0.4f + 0.2f * r.uni();
				vel = l == 3 ? 0.6f : 0.85f;
				reset = 4;
				break;
			}
			case GS_DISCO: {  // the octave bass in eighths, the backbeat, the open hat off
				static const int d[4][4] = {{2, 4, 2, 1}, {2, 4, 1, 3}, {2, 8, 2, 1}, {1, 4, 2, 2}};
				div = d[dv][l];
				// (lot2012 styles3) the bass skips an eighth, the hat opens twice, the sixteenths breathe
				bits = l == 0 ? (div == 1 ? oneOf({0xAA, 0xAE, 0xEA, 0xBA}) : oneOf({0xFF, 0xFF, 0xEF, 0x7F, 0xBB, 0xFD}))
				     : l == 1 ? (div == 4 ? 0xAA : 0x44)
				     : l == 2 ? (div == 2 ? oneOf({0xAA, 0xAA, 0xEA, 0xAE}) : oneOf({0xEE, 0xCC, 0x44, 0xFE}))
				              : euclidBits(r.in(5, 8), 8, 2 * rw.in(0, 3));
				gate = l == 0 ? 0.4f : 0.3f;
				vel = l == 3 ? 0.6f : 0.85f;
				reset = 2;
				break;
			}
			case GS_FUNK: {  // the one, the sixteenths that answer, the backbeat, the ghosts
				static const int d[4][4] = {{1, 4, 1, 3}, {1, 4, 2, 3}, {1, 8, 1, 3}, {2, 4, 1, 3}};
				div = d[dv][l];
				bits = l == 0 ? (euclidBits(r.in(3, 5), 8, r.in(0, 7)) | 1) : l == 1 ? (div == 4 ? 0xAA : 0x44) : euclidBits(r.in(4, 7), 8, r.in(0, 7));
				gate = l == 0 ? 0.3f + 0.1f * r.uni() : 0.2f;
				vel = l == 2 ? 0.55f : 0.85f;
				dens = l == 2 ? 0.85f : 1.f;
				reset = 2;
				break;
			}
			case GS_JAZZ: {  // 1/8T: the ride's ding ding-a, the walking quarters, the comp 3 against 2, the hat on 2 and 4
				static const int d[4][4] = {{1, 3, 2, 3}, {1, 3, 4, 3}, {1, 6, 2, 3}, {1, 3, 2, 6}};
				div = d[dv][l];
				len = l == 0 ? 6 : 8;
				bits = l == 0 ? oneOf({0x29, 0x29, 0x0D, 0x2D, 0x09}) : l == 1 ? oneOf({0xFF, 0xFF, 0x55, 0xDF, 0x7F}) : l == 2 ? euclidBits(r.in(2, 4), 8, r.in(0, 7)) : (div == 3 ? oneOf({0xAA, 0xAA, 0xEA, 0x8A}) : 0xFF);
				gate = l == 1 ? 0.85f : l == 2 ? 0.5f : 0.25f;
				vel = l == 0 ? 0.7f : l == 3 ? 0.55f : 0.75f;
				dens = l == 2 ? 0.8f : 1.f;
				reset = 2;
				break;
			}
			case GS_SWING: {  // electro swing, 1/8T: the swung eighths, the bass on the beats, the backbeat, the "a"
				static const int d[4][4] = {{1, 3, 3, 1}, {1, 6, 3, 1}, {1, 3, 6, 1}, {1, 3, 3, 2}};
				div = d[dv][l];
				len = l == 0 || (l == 3 && div == 1) ? 6 : 8;
				bits = l == 0 ? oneOf({0x2D, 0x29, 0x0D, 0x25, 0x2C})
				     : l == 1 ? (div == 3 ? oneOf({0x55, 0x75, 0xD5, 0x5D}) : oneOf({0xFF, 0xDD, 0xF7}))
				     : l == 2 ? (div == 3 ? oneOf({0xAA, 0xAA, 0xEA, 0xAE}) : 0xFF)
				              : (div == 1 ? oneOf({0x24, 0x04, 0x20, 0x26}) : euclidBits(r.in(3, 5), 8, r.in(0, 7)));
				gate = l == 1 ? 0.6f : 0.3f;
				vel = l == 3 ? 0.6f : 0.8f;
				reset = 2;
				break;
			}
			case GS_LATIN: {  // a clave on two lianes that interlock (even and odd sixteenths), the tumbao, the conga
				static const int clave[4][2] = {{0x69, 0x02}, {0x61, 0x0A}, {0x96, 0x20}, {0x29, 0x42}};  // son 3-2, rumba 3-2, son 2-3, bossa
				static const int d34[4][2] = {{2, 1}, {2, 3}, {4, 1}, {4, 3}};
				div = l < 2 ? 2 : d34[dv][l - 2];
				shift = l == 1 ? 1 : 0;
				bits = l < 2 ? clave[dv][l] : l == 2 ? (div == 2 ? 0x48 : 0x22) : euclidBits(r.in(5, 7), 8, r.in(0, 7));
				gate = l == 2 ? 0.45f : 0.2f;
				vel = l == 3 ? 0.65f : 0.85f;
				reset = 1;
				break;
			}
			case GS_AFRO: {  // 12/8 on 1/8T: the bell on two lianes that interlock, the beat, 2 against 3
				static const int d34[4][2] = {{3, 4}, {3, 6}, {6, 4}, {3, 2}};
				div = l < 2 ? 2 : d34[dv][l - 2];
				shift = l == 1 ? 1 : 0;
				len = l < 2 ? 6 : 8;
				// (lot2012 styles3) four bells of twelve: the bembe's seven (0 2 4 5 7 9 11), its
				// turned form (0 2 3 5 7 8 10), the five (0 2 5 7 10), the 3-3-2-2-2
				static const int kBell[4][2] = {{0x07, 0x3C}, {0x33, 0x0E}, {0x23, 0x0C}, {0x39, 0x02}};
				bits = l < 2 ? kBell[bell][l] : l == 2 ? oneOf({0xFF, 0xFF, 0xEE, 0xBB}) : euclidBits(r.in(4, 6), 8, r.in(0, 7));
				gate = 0.2f + 0.1f * r.uni();
				vel = l < 2 ? 0.75f : 0.85f;
				reset = 2;
				break;
			}
			case GS_CLASSIC: {  // the ostinato (Alberti), the hemiola 3:2, the long notes
				static const int d[4][4] = {{2, 8, 12, 4}, {2, 4, 6, 8}, {1, 4, 6, 8}, {2, 6, 4, 16}};
				div = d[dv][l];
				bits = l == 0 ? 0xFF : l == 3 ? euclidBits(r.in(3, 6), 8, r.in(0, 7)) : 0xFF;
				gate = l == 0 ? 0.5f : 0.85f + 0.1f * r.uni();
				vel = l == 0 ? 0.6f : 0.7f;
				oct = l == 0 ? 0 : (l == 1 ? -1 : (l == 2 ? 1 : -2));
				reset = 4;
				break;
			}
			case GS_EUCLID:
			default: {
				div = r.in(1, 3);
				len = r.in(5, 8);
				bits = euclidBits(r.in(2, len - 1), len, r.in(0, len - 1));
				reset = 1;
				break;
			}
		}
		L(l, LP_DIV, static_cast<float>(div));
		if (genStyleShifts(style))  // (v6) apart from lane 1, each by a part of its divider
			shift = l == 0 || div <= 1 ? 0 : rs.in(0, div - 1);
		// (else, lot2012 liane) LATIN's clave, AFRO's bell: the second liane one pulse after
		const int shiftWas = static_cast<int>(std::lround(v[laneParam(l, LP_SHIFT)]));
		if (shift >= 0) {
			if (loan && (loan->shift[l] < 0 || shiftWas != loan->shiftWrote[l]))
				loan->shift[l] = shiftWas;
			if (loan)
				loan->shiftWrote[l] = shift;
			L(l, LP_SHIFT, static_cast<float>(shift));
		} else if (loan) {
			if (loan->shift[l] >= 0 && shiftWas == loan->shiftWrote[l])
				L(l, LP_SHIFT, static_cast<float>(loan->shift[l]));
			loan->shift[l] = -1;
		}
		if (law >= kDrawLawPro && len == kSteps && !(l < 2 && (style == GS_LATIN || style == GS_AFRO)) && style != GS_CLASSIC && style != GS_FREE)  // (lot 27)
			bits = rhythmKin(bits & 0xFF, hashOf(seed, 0x4B494Eu, static_cast<uint32_t>(style), static_cast<uint32_t>(l)));
		else if (law >= kDrawLawPro && style == GS_CLASSIC && l < 3) {  // the bass breathes, the voices sing: 12 rhythms of 40, one in four come back
			static const uint8_t bass[8] = {0xFF, 0xFF, 0xFF, 0x7F, 0xF7, 0xDF, 0xDD, 0x77};
			static const uint8_t sung[10] = {0xFF, 0xFF, 0x7F, 0xF7, 0xDD, 0x75, 0x5D, 0x57, 0xD5, 0x7D};
			const uint32_t h = hashOf(seed, 0x4B494Eu, static_cast<uint32_t>(style), static_cast<uint32_t>(l));
			bits = l == 0 ? bass[h % 8u] : sung[h % 10u];
		}
		L(l, LP_LEN, static_cast<float>(len));
		L(l, LP_BITS, static_cast<float>(bits & 0xFF));
		L(l, LP_DENS, dens);
		L(l, LP_OCT, static_cast<float>(oct));
		if (mode != MD_SCALE && static_cast<int>(std::lround(v[laneParam(l, LP_MODE)])) == MD_SCALE) {  // (lot 0812, A8)
			L(l, LP_MODE, static_cast<float>(mode));
			if (loan)
				loan->sub[l] = true;
		}
		L(l, LP_GATE, gate);
		L(l, LP_VEL, vel);
		if (allMute)
			L(l, LP_MUTE, 0.f);
		genNotes(r, style, l, v, scale);
		if (law >= kDrawLawPro)  // (lot 27)
			shapeNotes(l, hashOf(seed, 0x534841u, static_cast<uint32_t>(style), static_cast<uint32_t>(l)), len, bits & 0xFF, v);
		if (style == GS_CLASSIC && l == 0) {  // (lot2012 liane) the Alberti bass in order: root, fifth, third, fifth
			static const int alberti[4] = {0, 7, 4, 7};
			for (int s = 0; s < kSteps; s++)
				v[stepParam(l, s)] = static_cast<float>(semisToDegree(scale, alberti[s & 3] + (s >= 4 && (dv & 1) ? 2 : 0)));
		}
		else if (style == GS_JAZZ && l == 1) {  // the walking bass: up the chord, down by steps
			static const int walk[4][8] = {{0, 2, 4, 5, 7, 5, 4, 2}, {0, 4, 7, 9, 10, 9, 7, 4}, {0, 2, 3, 5, 7, 8, 10, 11}, {0, -1, -3, -5, -7, -5, -3, -1}};
			for (int s = 0; s < kSteps; s++)
				v[stepParam(l, s)] = static_cast<float>(semisToDegree(scale, walk[dv][s]));
		}
		else if (style == GS_DISCO && l == 0) {  // the octave bass: root, octave
			static const int oct[4][8] = {{0, 12, 0, 12, 0, 12, 0, 12}, {0, 12, 0, 12, 7, 12, 7, 12}, {0, 12, 0, 12, 0, 12, 7, 10}, {0, 12, 7, 12, 0, 12, 7, 12}};
			const int o = rw.in(0, 3);  // (lot2012 styles3) the first the one of before
			for (int s = 0; s < kSteps; s++)
				v[stepParam(l, s)] = static_cast<float>(semisToDegree(scale, oct[o][s]));
		}
	}
	for (int l = 0; l < kLanes; l++)  // a liane set to MUSE: its sliders, on dice of its own
		if (static_cast<int>(std::lround(v[laneParam(l, LP_MODE)])) == MD_MUSE) {
			Rng rm(seed * 2246822519u + static_cast<uint32_t>(l) * 977u + 0x3057u);
			uint8_t t[muse::kSliders];
			muse::draw(t, [&rm] { return rm.uni(); });
			for (int s = 0; s < kSteps; s++)
				v[stepParam(l, s)] = static_cast<float>(museNumberOf(t[s]));
		}
	int now = static_cast<int>(std::lround(v[P_RATE]));
	if (rate >= 0) {
		if (loan && loan->hand < 0)
			loan->hand = now;
		if (loan)
			loan->wrote = rate;
		v[P_RATE] = static_cast<float>(rate);
	} else if (loan && loan->hand >= 0) {
		if (now == loan->wrote)
			v[P_RATE] = static_cast<float>(loan->hand);
		loan->hand = loan->wrote = -1;
	}
	v[P_RESET] = static_cast<float>(reset);
	v[P_CHAOS] = chaos;
	if (law >= kDrawLawPro)
		genLife(style, seed, v);  // (lot 27)
}

/// (lot 27) The rhythm of a draw, for the draws that must not come back (core/GenFresh.hpp): the
/// pulses [0, 32) of liane 1, then of the three others (its first bar is what must be new first).
inline int lineKind(const float* v, int i) {
	const int l = i / 32, p = i % 32;
	if (l >= kLanes)
		return -1;
	auto at = [&](int k) { return static_cast<int>(std::lround(v[laneParam(l, k)])); };
	const int div = Lianes::clampi(at(LP_DIV), 1, kDivMax), len = Lianes::clampi(at(LP_LEN), 1, kSteps), rel = p - at(LP_SHIFT);
	return rel >= 0 && rel % div == 0 && ((at(LP_BITS) >> (rel / div % len)) & 1) ? 1 : 0;
}

/// (lot 1212 styles) LIBERTE on the lianes GEN wrote (core/Liberty.hpp): the
/// bits broken (a hit dropped, added, moved), notes out of the motif along
/// the scale, an octave, gates and velocities pulled. 0: nothing drawn.
inline void libertyLianes(uint32_t seed, float amt, float* v) {
	core::Liberty L(amt, seed ^ 0x11A7Eu);
	if (!L.on())
		return;
	for (int l = 0; l < kLanes; l++) {
		int bits = static_cast<int>(std::lround(v[laneParam(l, LP_BITS)])) & 0xFF;
		const int len = Lianes::clampi(static_cast<int>(std::lround(v[laneParam(l, LP_LEN)])), 1, kSteps);
		bool g[kSteps] = {};
		for (int s = 0; s < len; s++)
			g[s] = (bits >> s) & 1;
		L.rhythm(g, len, [](int, int) {});
		bits = 0;
		for (int s = 0; s < len; s++)
			bits |= g[s] ? 1 << s : 0;
		v[laneParam(l, LP_BITS)] = static_cast<float>(bits ? bits : 1);
		for (int s = 0; s < kSteps; s++) {
			const int n = L.degree(static_cast<int>(std::lround(v[stepParam(l, s)])));
			v[stepParam(l, s)] = static_cast<float>(n < kStepMin ? kStepMin : (n > kStepMax ? kStepMax : n));
		}
		v[laneParam(l, LP_OCT)] = clampParam(laneParam(l, LP_OCT), static_cast<float>(L.octaves(static_cast<int>(std::lround(v[laneParam(l, LP_OCT)])), -3, 2)));
		v[laneParam(l, LP_GATE)] = clampParam(laneParam(l, LP_GATE), L.pull(v[laneParam(l, LP_GATE)], 0.05f, 1.f));
		v[laneParam(l, LP_VEL)] = clampParam(laneParam(l, LP_VEL), L.pull(v[laneParam(l, LP_VEL)], 0.3f, 1.f));
	}
}

/// (lot 2512, machines) LINK drawn by a GEN, dice of its own: two GEN in five link one or
/// two lianes (never the first: the ground stays). The bars only where the style goes by
/// bars, WITH only where the two clocks meet often.
inline void genLinks(int st, uint32_t seed, float* v) {
	Rng r(hash32(seed ^ 0x4C494E4Bu) | 1u);
	for (int l = 0; l < kLanes; l++)
		v[P_LINK + l] = LN_FREE;
	if (st == GS_CLASSIC || !r.chance(0.42f))
		return;
	const int n = r.chance(0.35f) ? 2 : 1;
	int l = r.in(1, kLanes - 1);
	for (int i = 0; i < n; i++, l = l % (kLanes - 1) + 1) {
		const int a = static_cast<int>(std::lround(v[laneParam(l, LP_DIV)])), b = static_cast<int>(std::lround(v[laneParam(l - 1, LP_DIV)]));
		const bool meet = laneRate(v, l) == laneRate(v, l - 1) && a > 0 && b > 0 && (a % b == 0 || b % a == 0) && v[laneParam(l, LP_SHIFT)] == v[laneParam(l - 1, LP_SHIFT)];
		const bool notes = std::lround(v[laneParam(l, LP_MODE)]) == MD_SCALE && std::lround(v[laneParam(l - 1, LP_MODE)]) == MD_SCALE;
		static constexpr uint8_t kNote[5] = {LN_TUNE, LN_TUNE, LN_MIRROR, LN_ADD, LN_PASS};
		static constexpr uint8_t kHit[6] = {LN_GAPS, LN_GAPS, LN_BAR12, LN_BAR22, LN_BAR22, LN_BAR44};
		int k = notes && r.chance(0.55f) ? kNote[r.in(0, 4)] : meet && r.chance(0.3f) ? static_cast<int>(LN_WITH) : kHit[r.in(0, 5)];
		if ((st == GS_AMBIENT || st == GS_CHILL || st == GS_PSYCHILL) && k >= LN_BAR12 && k <= LN_BAR44)
			k = notes ? LN_TUNE : LN_GAPS;  // no bar cut in the slow ones
		v[P_LINK + l] = static_cast<float>(k);
	}
}

/// (lot 2512, machines) THE SOUND of the voice of its own (OWN), when Target is SOUND or
/// ALL: before, a GEN left it as the hand had it, every style on the same wave. The master,
/// the sends and TRANSPOSE stay the hand's. Three frames by the style (short and dark for
/// what goes fast, acid, long for what breathes), the rest drawn.
inline void genVoice(int st, uint32_t seed, float* v, int law = kDrawLaw1) {
	Rng r(hash32(seed ^ 0x564F4943u) | 1u);
	auto P = [&](int id, float x) { v[id] = clampParam(id, x); };
	const bool slow = st == GS_CHILL || st == GS_AMBIENT || st == GS_DOWNTMPO || st == GS_PSYCHILL || st == GS_DUB || st == GS_CLASSIC;
	const bool acid = st == GS_MENTAL || st == GS_ACIDCORE || st == GS_TECHNO || st == GS_GOA;
	const bool soft = st == GS_JAZZ || st == GS_SWING || st == GS_LATIN || st == GS_AFRO || st == GS_HOUSE || st == GS_DISCO || st == GS_FUNK;
	auto u = [&r](float lo, float hi) { return lo + (hi - lo) * r.uni(); };
	P(P_WAVE, static_cast<float>(r.in(0, 2)));
	static constexpr uint8_t kSubs[10][2] = {{2, 3}, {2, 4}, {3, 4}, {2, 5}, {3, 5}, {4, 6}, {2, 7}, {5, 7}, {4, 8}, {1, 2}};
	const uint8_t* sub = kSubs[r.in(0, soft || slow ? 5 : 9)];
	P(P_SUB1, sub[0]);
	P(P_SUB2, sub[1]);
	static constexpr uint8_t kIntervals[8] = {7, 12, 0, 5, 7, 19, 3, 10};
	P(P_INTERVAL, kIntervals[r.in(0, 7)]);
	P(P_SUBMIX, u(0.15f, 0.75f));
	P(P_GLIDE, r.chance(acid || slow ? 0.45f : 0.2f) ? u(0.08f, 0.35f) : 0.f);
	P(P_CUTOFF, acid ? u(0.28f, 0.5f) : slow ? u(0.32f, 0.6f) : u(0.35f, 0.68f));
	P(P_RESO, acid ? u(0.5f, 0.75f) : u(0.08f, 0.5f));
	P(P_FENV, r.chance(0.1f) ? -u(0.15f, 0.35f) : acid ? u(0.5f, 0.85f) : u(0.2f, 0.65f));
	P(P_FATK, slow ? u(0.05f, 0.4f) : u(0.f, 0.05f));
	P(P_FDEC, slow ? u(0.4f, 0.75f) : u(0.15f, 0.45f));
	P(P_ATK, slow ? u(0.03f, 0.3f) : 0.01f);
	P(P_DEC, slow ? u(0.5f, 0.8f) : u(0.22f, 0.52f));
	const bool dirt = r.chance(slow || soft ? 0.25f : 0.6f);
	P(P_DRIVE, dirt ? u(0.1f, 0.4f) : 0.f);
	P(P_DTYPE, static_cast<float>(r.in(0, core::drive::kTypes - 1)));
	for (int id = P_REL; id < P_COUNT; id++)  // (29/12) a new sound: its release, its fold from rest
		v[id] = param(id).def;
	if (law >= kDrawLawPro) {  // (lot 27) a step held falls to its sustain, no longer flat to its end
		Rng s(hash32(seed ^ 0x5355u) | 1u);
		P(P_SUSTAIN, slow ? 0.45f + 0.5f * s.uni() : acid ? 0.05f + 0.4f * s.uni() : 0.1f + 0.6f * s.uni());
		Rng f(hash32(seed ^ 0x464Fu) | 1u);  // (29/12) a note that lets go slowly, a fold now and then
		if (slow && f.chance(0.6f))
			P(P_REL, 0.4f + 0.3f * f.uni());
		if (f.chance(soft || slow ? 0.12f : 0.25f)) {
			P(P_FOLD, 0.15f + 0.35f * f.uni());
			P(P_FTYPE, static_cast<float>(f.in(0, core::drive::FO_COUNT - 1)));
			P(P_FSYM, f.chance(0.4f) ? 0.6f * f.uni() - 0.3f : 0.f);
		}
	}
}
/// MUTATE's: a few settings of the voice moved a little, a wave or a divider now and then.
inline void mutateVoice(uint32_t seed, float amount, float* v) {
	Rng r(hash32(seed ^ 0x564F4D55u) | 1u);
	static constexpr int kMoves[10] = {P_SUBMIX, P_CUTOFF, P_RESO, P_FENV, P_FDEC, P_DEC, P_DRIVE, P_CUTOFF, P_FENV, P_SUBMIX};
	for (int id : kMoves)
		if (r.chance(0.5f) && !(id == P_DRIVE && v[P_DRIVE] <= 0.f))
			v[id] = clampParam(id, v[id] + (2.f * r.uni() - 1.f) * 0.24f * amount * (id == P_RESO ? 0.6f : 1.f));
	{  // (29/12) what is on moves too (dice of their own: the draws of before stay)
		Rng f(hash32(seed ^ 0x464Fu) | 1u);
		for (int id : {P_FOLD, P_FSYM, P_REL, P_FREL})
			if (f.chance(0.5f) && v[id == P_FSYM ? P_FOLD : id] > 0.f)
				v[id] = clampParam(id, v[id] + (2.f * f.uni() - 1.f) * 0.24f * amount);
	}
	if (r.chance(0.3f * amount))
		v[P_WAVE] = static_cast<float>(r.in(0, 2));
	if (r.chance(0.5f * amount)) {
		const int id = r.chance(0.5f) ? P_SUB1 : P_SUB2;
		v[id] = clampParam(id, v[id] + (r.chance(0.5f) ? 1.f : -1.f));
	}
}
/// MUTATE's LINK: one liane's changes now and then (one that was free stays so most times).
inline void mutateLinks(int st, uint32_t seed, float amount, float* v) {
	Rng r(hash32(seed ^ 0x4C4B4D55u) | 1u);
	if (r.chance(0.3f * amount)) {
		float w[kLanes];
		for (int l = 0; l < kLanes; l++)
			w[l] = v[P_LINK + l];
		genLinks(st, seed ^ 0x51u, v);
		const int one = r.in(1, kLanes - 1);
		for (int l = 0; l < kLanes; l++)
			if (l != one)
				v[P_LINK + l] = w[l];
	}
}

/// (corrfiltres, M1) GEN's filter MODEL, one time in two one of the style's list (the
/// low-passes: CUTOFF and RESO are the hand's), else SUBH, the voice's own ladder.
/// Dice of their own. MUTATE changes it now and then.
/// The model drawn; the voice's RESO (the hand's) comes down to what the model takes without whistling.
inline void filterModelTake(int st, core::genfilter::Dice& d, float* v) {
	const int m = core::genfilter::pick(core::genfilter::tasteOf(kGenNames[Lianes::clampi(st, 0, GS_COUNT - 1)]), d, false, false).model;
	v[P_FMODEL] = static_cast<float>(m);
	v[P_RESO] = std::min(v[P_RESO], core::genfilter::resoTop(m));
}
inline void genFilterModel(int st, uint32_t seed, float* v) {
	core::genfilter::Dice d(seed ^ 0x4C494146u);
	v[P_FMODEL] = 0.f;
	if (d.chance(0.5f))
		filterModelTake(st, d, v);
}
inline void mutateFilterModel(int st, uint32_t seed, float amount, float* v) {
	core::genfilter::Dice d(seed ^ 0x4C49414Du);
	if (core::genfilter::mutates(d, v[P_FMODEL] >= 0.5f, amount))
		filterModelTake(st, d, v);
}

/// MUTATE of the lines `v` (`amount` 0..1): in half of the lianes (one at least) a hit
/// moved to the place beside, added or taken (never the last two); in each a note or
/// none along the scale; one
/// divider at most, now and then. (lot2012 styles3) Before: two to four bits of eight
/// thrown over in each liane, piled press after press (PSY: 72 events, 42 after
/// twenty). PushLiane gives it the anchor's lines each time (MutBase).
inline void mutateLianes(uint32_t seed, float amount, float* v) {
	Rng r(seed * 747796405u + 2891336453u);
	amount = amount < 0.f ? 0.f : (amount > 1.f ? 1.f : amount);
	const int divLane = r.chance(0.3f * amount) ? r.in(0, kLanes - 1) : -1, sure = r.in(0, kLanes - 1);
	for (int l = 0; l < kLanes; l++) {
		int bits = static_cast<int>(std::lround(v[laneParam(l, LP_BITS)])) & 0xFF;
		const int len = Lianes::clampi(static_cast<int>(std::lround(v[laneParam(l, LP_LEN)])), 1, kSteps);
		const int turns = l == sure || r.uni() < amount * 0.7f ? 1 : 0;
		for (int i = 0; i < turns; i++) {
			int n = 0;
			for (int s = 0; s < len; s++)
				n += (bits >> s) & 1;
			if (n == 0)
				break;  // emptied by hand: it stays so
			const float g = r.uni();
			const int from = r.in(0, len - 1), dir = r.chance(0.5f) ? 1 : len - 1;
			if (n == len || (n > 2 && g < 0.25f)) {  // taken
				for (int k = 0; k < len && n > 2; k++)
					if ((bits >> ((from + k) % len)) & 1) {
						bits &= ~(1 << ((from + k) % len));
						break;
					}
			} else if (g < 0.5f) {  // added
				for (int k = 0; k < len; k++)
					if (!((bits >> ((from + k) % len)) & 1)) {
						bits |= 1 << ((from + k) % len);
						break;
					}
			} else  // moved
				for (int k = 0; k < len; k++) {
					const int s = (from + k) % len, to = (s + dir) % len;
					if (((bits >> s) & 1) && !((bits >> to) & 1)) {
						bits = (bits & ~(1 << s)) | (1 << to);
						break;
					}
				}
		}
		v[laneParam(l, LP_BITS)] = static_cast<float>(bits);
		const int moves = r.uni() < 0.4f + 0.6f * amount ? 1 : 0;
		for (int i = 0; i < moves; i++) {
			const int s = r.in(0, len - 1);
			const int n = static_cast<int>(std::lround(v[stepParam(l, s)])) + (r.chance(0.5f) ? 1 : -1) * r.in(1, 2);
			v[stepParam(l, s)] = static_cast<float>(n < kStepMin ? kStepMin : (n > kStepMax ? kStepMax : n));
		}
		if (l == divLane) {
			const int d = static_cast<int>(std::lround(v[laneParam(l, LP_DIV)])) + (r.chance(0.5f) ? 1 : -1);
			v[laneParam(l, LP_DIV)] = static_cast<float>(Lianes::clampi(d, 1, kDivMax));
		}
	}
}

/// (lot2012 styles3) WHAT MUTATE STARTS FROM: the lines of the last GEN (or those that
/// played before the first MUTATE), with what the hand changed since. Each MUTATE is a
/// variation of it, never of the one before (FORET's and RACINE's law).
struct MutBase {
	static constexpr int kPast = 32;  // more than Undo's levels
	float base[P_COUNT] = {};  // the lines
	float wrote[P_COUNT] = {};  // what the last MUTATE (or GEN) left
	struct Past {
		uint32_t mark = 0;
		float base[P_COUNT] = {};
	} past[kPast];
	int at = 0;

	/// What MUTATE moves (the rest of the settings is the hand's, always).
	static bool moves(int k) {
		for (int l = 0; l < kLanes; l++) {
			if (k == laneParam(l, LP_BITS) || k == laneParam(l, LP_DIV))
				return true;
			for (int s = 0; s < kSteps; s++)
				if (k == stepParam(l, s))
					return true;
		}
		if (k >= P_LINK && k < P_LINK + kLanes)  // (lot 2512, machines)
			return true;
		return k == P_BR_BRILL || k == P_BR_DETUNE || k == P_FMODEL || k == P_RESO;  // (corrfiltres) + the filter's MODEL, its RESO
	}
	static bool isBits(int k) {
		for (int l = 0; l < kLanes; l++)
			if (k == laneParam(l, LP_BITS))
				return true;
		return false;
	}
	/// The steps that play of the liane whose BITS are `k`.
	static int lenMask(int k, const float* v) {
		for (int l = 0; l < kLanes; l++)
			if (k == laneParam(l, LP_BITS))
				return (1 << Lianes::clampi(static_cast<int>(std::lround(v[laneParam(l, LP_LEN)])), 1, kSteps)) - 1;
		return 0xFF;
	}
	static uint32_t markOf(const float* v) {
		uint32_t h = 2166136261u;
		for (int k = 0; k < P_COUNT; k++)
			if (moves(k))
				h = hash32(h ^ static_cast<uint32_t>(static_cast<int32_t>(std::lround(v[k] * 4096.f)))) + 1u;
		return h ? h : 1u;
	}
	/// `v` as it plays stands on `base` (for an Undo that comes back to it).
	void note(const float* v) {
		past[at].mark = markOf(v);
		std::copy(base, base + P_COUNT, past[at].base);
		at = (at + 1) % kPast;
	}
	/// A new start: `v`.
	void take(const float* v) {
		std::copy(v, v + P_COUNT, base);
		std::copy(v, v + P_COUNT, wrote);
		note(v);
	}
	/// The hand's changes since the last MUTATE go into the base, `v` becomes the base
	/// (then mutateLianes on it, then done()).
	void start(float* v) {
		for (int k = 0; k < P_COUNT; k++) {
			if (!moves(k)) {
				base[k] = v[k];
				continue;
			}
			if (isBits(k)) {
				const int now = static_cast<int>(std::lround(v[k])) & 0xFF, was = static_cast<int>(std::lround(wrote[k])) & 0xFF;
				const int hand = now ^ was;
				int n = 0;
				for (int b = 0; b < 8; b++)
					n += (hand >> b) & 1;
				const int keep = static_cast<int>(std::lround(base[k])) & 0xFF;
				// the steps he turned; the whole line when he turned more than two (rotated, rewritten)
				int next = n > 2 ? now : (keep & ~hand) | (now & hand);
				// he took the base's only hit and left one that MUTATE had added: what plays stays
				if (!(next & lenMask(k, v)))
					next = now;
				base[k] = static_cast<float>(next);
			} else if (std::fabs(v[k] - wrote[k]) > 1e-4f)
				base[k] = v[k];
		}
		note(v);
		for (int k = 0; k < P_COUNT; k++)
			v[k] = base[k];
	}
	void done(const float* v) {
		std::copy(v, v + P_COUNT, wrote);
		note(v);
	}
	/// Undo or redo gave `v` back: the base it stood on, else `v` itself.
	void back(const float* v) {
		const uint32_t m = markOf(v);
		for (int i = 0; i < kPast; i++) {
			const Past& q = past[(at + kPast - 1 - i) % kPast];
			if (q.mark == m) {
				std::copy(q.base, q.base + P_COUNT, base);
				std::copy(v, v + P_COUNT, wrote);
				return;
			}
		}
		take(v);
	}
};

}  // namespace liane
