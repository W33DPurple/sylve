#pragma once
// (v2 FRICHE, 2026-11-23) FRICHE: the dark, rolling, tempo-locked drones.
// FRICHE is BRUME's eight layers, atmospheres, voyage, Absorb, Freeze, space,
// inserts, jacks and Push surface (one code: PushBrume.hpp with `friche`
// set), with what makes it FRICHE on top, all here (pure C++17, nothing
// allocated, no Rack header):
//
//   * THE PULSE of each atmosphere (Pulse, kept in Atmos): per layer a gate of
//     sixteen steps on a division of the tempo (ROLL, the machine's, or its
//     own: 1/4 .. 1/32, 3/16, the triplets), how deep it cuts (GATE) and how
//     much it opens the layer's filter on its steps (FILT); and the machine's
//     macros: ROLL, GRIT (the dirt: a hard drive on every layer), DEPTH (the
//     low end swelled), METAL (a metallic ring over the mix), MOTION (the
//     gates' filter sweeping on a slow wave of the tempo), DARK (the mix
//     closed). A BRUME atmosphere's pulse is off: nothing run, its sound as
//     before.
//   * MENACE, the strip (BRUME's breath): louder, dirtier, tighter in one
//     gesture: the gates shorten and cut deeper, GRIT and the filters open.
//   * Its GEN styles (gen::ST_INDUS ... in Gen.hpp) write the pulse too:
//     genPulse() below; MUTATE nudges it (mutatePulse()).
//   * Its home engines (the industrial ones of Indus.hpp) and its factory
//     atmospheres (one GEN of each style, fixed seeds: PushBrume.hpp).
#include "Indus.hpp"
#include "Params.hpp"
#include "../../core/Drive.hpp"
#include "../MeterGrid.hpp"  // (lot2012 mesure2) the bar of the rack's meter

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace brume {
namespace friche {

constexpr int kSteps = 16;
/// FRICHE's columns when it opens: the rolling tail under everything, the
/// subharmonics, the sheets, the mains, the grains (column 5, as BRUME's),
/// the larsen, the endless rise, the Lyra.
constexpr int kHomeKind[kLayers] = {K_RUMBLE, K_SUBHARM, K_METAL, K_HUM, K_GRAINS, K_FEEDBACK, K_SHEPARD, K_LYRA};
/// A layer's own division: -1 = the machine's ROLL.
constexpr int kDivRoll = -1;
constexpr const char* kLayerDivSteps = "ROLL|1/4|1/8|1/8T|3/16|1/16|1/16T|1/32";

struct Pulse {
	bool on = false;               // FRICHE's: a BRUME atmosphere has none (nothing run)
	uint16_t pat[kLayers] = {};    // bit s: step s opens the gate
	int8_t div[kLayers] = {kDivRoll, kDivRoll, kDivRoll, kDivRoll, kDivRoll, kDivRoll, kDivRoll, kDivRoll};
	float gate[kLayers] = {};      // how deep the gate cuts (0: no gate)
	float filt[kLayers] = {};      // how much the filter opens on a step (0: none)
	float roll = static_cast<float>(indus::DV_16);
	float grit = 0.3f, low = 0.3f, metal = 0.f, motion = 0.4f, dark = 0.2f;
	// (lot2012 rosee4) The level of each step (the accent): two bits a step,
	// 0 = full (as before), 1 = 70 %, 2 = 45 %, 3 = 25 %. Saved apart (" pacc"):
	// absent = every step full.
	uint32_t acc[kLayers] = {};
	// (lot 2512, machines) DRIFT: how far the gate of a layer wanders from turn to turn, 0..1
	// (driftPat()). Saved apart (" pdrift"): absent = 0, the gate as written.
	float drift[kLayers] = {};
};
constexpr int kPulseFloats = 7 + 4 * kLayers;
// --- (lot2012 rosee4) the level of a step ---------------------------------------------
constexpr int kAccLevels = 4;
constexpr float kAccGain[kAccLevels] = {1.f, 0.7f, 0.45f, 0.25f};
constexpr const char* kAccNames[kAccLevels] = {"100%", "70%", "45%", "25%"};
inline int accOf(const Pulse& p, int l, int s) { return static_cast<int>((p.acc[l] >> (2 * (s & 15))) & 3u); }
inline void accSet(Pulse& p, int l, int s, int v) {
	const int sh = 2 * (s & 15);
	p.acc[l] = (p.acc[l] & ~(3u << sh)) | (static_cast<uint32_t>(v & 3) << sh);
}
inline bool anyAcc(const Pulse& p) {
	for (uint32_t a : p.acc)
		if (a)
			return true;
	return false;
}
inline bool anyDrift(const Pulse& p) {
	for (float d : p.drift)
		if (d > 0.f)
			return true;
	return false;
}
inline void driftFrom(Pulse& p, const float* v) {
	for (int l = 0; l < kLayers; l++)
		p.drift[l] = v[l] > 0.f ? (v[l] < 1.f ? v[l] : 1.f) : 0.f;
}
/// (lot 2512, machines) The gate `pat` on its turn `turn` (0, 1, 2 ...) with DRIFT `d`: the
/// first turn of four is the written one, the three others move further and further from it, a
/// step to the one beside it (or a hole, when that one is taken), then home again. No memory:
/// the same turn of the same layer is always the same gate, a locate or a block of another
/// size changes nothing. A beat left empty on purpose (the roll off the kick) stays empty.
inline uint16_t driftPat(uint16_t pat, float d, int turn, int layer, int cycle) {
	const int away = turn & 3;
	if (d <= 0.f || away == 0 || cycle < 2)
		return pat;
	const bool offKick = cycle % 4 == 0 && !(pat & 0x1111u);
	const float p = 0.6f * d * static_cast<float>(1 + away) / 4.f;
	uint32_t h = static_cast<uint32_t>(turn >> 2) * 0x9E3779B1u ^ static_cast<uint32_t>(layer + 1) * 0x85EBCA6Bu ^ static_cast<uint32_t>(away) * 0xC2B2AE35u;
	uint16_t m = pat;
	for (int s = 0; s < cycle; s++) {
		h ^= h >> 15;
		h *= 0x2C1B3C6Du;
		h ^= h >> 13;
		h += 0x6D2B79F5u;
		if (!((pat >> s) & 1) || static_cast<float>(h >> 16) >= 65536.f * p)
			continue;
		const int to = (s + ((h & 1u) ? 1 : cycle - 1)) % cycle;
		if (offKick && to % 4 == 0)
			continue;
		if ((m >> to) & 1) {
			if (h & 2u)
				m = static_cast<uint16_t>(m & ~(1u << s));
			continue;
		}
		m = static_cast<uint16_t>((m & ~(1u << s)) | (1u << to));
	}
	return m ? m : pat;
}
/// The levels as numbers (two halves of 16 bits a layer: a float holds them exactly).
constexpr int kAccFloats = 2 * kLayers;
inline void accTo(const Pulse& p, float* v) {
	for (int l = 0; l < kLayers; l++) {
		v[2 * l] = static_cast<float>(p.acc[l] & 0xFFFFu);
		v[2 * l + 1] = static_cast<float>(p.acc[l] >> 16);
	}
}
inline void accFrom(Pulse& p, const float* v) {
	auto half = [](float x) { return x <= 0.f ? 0u : (x >= 65535.f ? 0xFFFFu : static_cast<uint32_t>(x)); };
	for (int l = 0; l < kLayers; l++)
		p.acc[l] = half(v[2 * l]) | (half(v[2 * l + 1]) << 16);
}
/// The pulse as numbers (the patch's text, the atmospheres' lines).
inline void pulseTo(const Pulse& p, float* v) {
	v[0] = p.on ? 1.f : 0.f;
	v[1] = p.roll;
	v[2] = p.grit;
	v[3] = p.low;
	v[4] = p.metal;
	v[5] = p.motion;
	v[6] = p.dark;
	for (int l = 0; l < kLayers; l++) {
		v[7 + 4 * l] = static_cast<float>(p.pat[l]);
		v[8 + 4 * l] = static_cast<float>(p.div[l]);
		v[9 + 4 * l] = p.gate[l];
		v[10 + 4 * l] = p.filt[l];
	}
}
inline float c01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline void pulseFrom(Pulse& p, const float* v) {
	p.on = v[0] > 0.5f;
	p.roll = static_cast<float>(indus::divOf(v[1]));
	p.grit = c01(v[2]);
	p.low = c01(v[3]);
	p.metal = c01(v[4]);
	p.motion = c01(v[5]);
	p.dark = c01(v[6]);
	for (int l = 0; l < kLayers; l++) {
		float pat = v[7 + 4 * l];
		p.pat[l] = static_cast<uint16_t>(pat < 0.f ? 0 : (pat > 65535.f ? 65535 : static_cast<int>(pat)));
		int d = static_cast<int>(std::lround(v[8 + 4 * l]));
		p.div[l] = static_cast<int8_t>(d < kDivRoll ? kDivRoll : (d >= indus::DV_COUNT ? indus::DV_COUNT - 1 : d));
		p.gate[l] = c01(v[9 + 4 * l]);
		p.filt[l] = c01(v[10 + 4 * l]);
	}
}
/// The division layer `l` plays (its own, else ROLL).
inline int divOf(const Pulse& p, int l) { return p.div[l] >= 0 ? p.div[l] : indus::divOf(p.roll); }
inline int stepsOn(uint16_t pat) {
	int n = 0;
	for (int s = 0; s < kSteps; s++)
		n += (pat >> s) & 1;
	return n;
}
/// k steps of n spread as evenly as they go (Bjorklund's result, by Bresenham), turned by `rot`.
inline uint16_t euclid(int k, int n = kSteps, int rot = 0) {
	if (n < 1)
		n = 1;
	if (n > kSteps)
		n = kSteps;
	k = k < 0 ? 0 : (k > n ? n : k);
	uint16_t m = 0;
	for (int i = 0; i < n; i++)
		if (((i * k) % n) < k)
			m |= static_cast<uint16_t>(1u << (((i + rot) % n + n) % n));
	// a pattern shorter than 16 repeats to fill the bar
	for (int i = n; i < kSteps; i++)
		if ((m >> (i % n)) & 1)
			m |= static_cast<uint16_t>(1u << i);
	return m;
}
/// (lot2012 mesure2) The steps a gate of `stepBeats` turns over in meter `meter`: whole
/// bars of it within the sixteen steps of a pattern (3/4 in 1/16: 12, a bar; in 1/8:
/// 12, two bars), half a bar when a bar is longer (12/8 in 1/16: 12); a division that
/// does not divide the bar: 16 as before. 4/4: 16, as before.
inline int gateCycle(int meter, float stepBeats) {
	if (meter == 0 || stepBeats <= 0.f)
		return kSteps;
	const double n = barmap::steps(meter) / 4.0 / static_cast<double>(stepBeats);
	const int ni = static_cast<int>(std::lround(n));
	if (ni < 1 || std::fabs(n - ni) > 1e-3)
		return kSteps;
	if (ni > kSteps)
		return ni % 2 == 0 && ni / 2 <= kSteps ? ni / 2 : kSteps;
	return (kSteps / ni) * ni;
}
/// (lot2012 mesure3) A gate written over 16 sixteenths (FILL's Euclid and shapes, the
/// psy roll, GEN's) read over a gate of sixteenths in the rack's meter `meter`: each of
/// its `gateCycle` steps takes the step of its role in the 4/4 bar (barmap::col44: the
/// waltz in 3/4, the triplet eighths of a dotted beat), never the step of the same number
/// (cut at 12, a gate of 16 lost its steps 13 to 16); repeated past the cycle, as euclid().
/// 4/4, or a gate of another division (`div` not a sixteenth): the pattern as it is.
inline uint16_t meterPat(uint16_t pat16, int meter, int div) {
	if (meter == 0 || std::fabs(indus::divBeats(div) - 0.25f) > 1e-4f)
		return pat16;
	const int cycle = gateCycle(meter, 0.25f);
	if (cycle >= kSteps || cycle < 1)
		return pat16;
	uint16_t m = 0;
	for (int at = 0; at < cycle; at++) {
		const int c = barmap::col44(meter, at);
		if (c >= 0 && ((pat16 >> c) & 1))
			m |= static_cast<uint16_t>(1u << at);
	}
	for (int i = cycle; i < kSteps; i++)
		if ((m >> (i % cycle)) & 1)
			m |= static_cast<uint16_t>(1u << i);
	return m;
}
/// The psy roll: every sixteenth but the kick's (x off the beat: .xxx .xxx).
constexpr uint16_t kRollPsy = 0xEEEE;
/// (lot2012 mesure3) The psy roll in meter `meter` (6/8: the triplet eighths after the kick).
inline uint16_t rollPsy(int meter) { return meterPat(kRollPsy, meter, indus::DV_16); }
/// The off-beat: the eighth after each beat (..x. ..x.).
constexpr uint16_t kOffBeat = 0x4444;
/// Every step.
constexpr uint16_t kAll = 0xFFFF;

// --- (lot2012 rosee4) the gates that are not euclidean --------------------------------
/// FILL's list goes on after 16/16 with these (GEN draws them too): the clave,
/// the tresillo, the pump of house / dub techno, the indus stomps, a break,
/// and two in triplets (their division with them).
struct GateShape {
	const char* name;
	uint16_t pat;
	int8_t div;
};
constexpr int kShapes = 12;
constexpr GateShape kShapeList[kShapes] = {
	{"CLAVE", 0x1449, indus::DV_16},     // x..x..x...x.x... the son clave 3-2
	{"RUMBA", 0x1489, indus::DV_16},     // x..x...x..x.x...
	{"TRESILLO", 0x4949, indus::DV_16},  // x..x..x.x..x..x.
	{"BOSSA", 0x2449, indus::DV_16},     // x..x..x...x..x..
	{"PUMP", 0x4444, indus::DV_16},      // ..x...x...x...x. the off-beat pump
	{"STOMP", 0x5151, indus::DV_16},     // x...x.x.x...x.x. EBM / indus
	{"GALLOP", 0xDDDD, indus::DV_16},    // x.xxx.xxx.xxx.xx
	{"BREAK", 0x0C85, indus::DV_16},     // x.x....x..xx....
	{"DOTTED", 0x9249, indus::DV_16},    // x..x..x..x..x..x three over four
	{"METAL", 0x5353, indus::DV_16},     // xx..x.x.xx..x.x. the factory
	{"TRIP 1/4", 0x5555, indus::DV_8T},  // the quarter triplets
	{"TRIP 1/8", 0xFFFF, indus::DV_8T},  // every eighth triplet
};
/// The shape layer `l` plays now, -1 none (its steps and its division).
inline int shapeOf(const Pulse& p, int l) {
	for (int i = 0; i < kShapes; i++)
		if (p.pat[l] == kShapeList[i].pat && p.div[l] == kShapeList[i].div)
			return i;
	return -1;
}
/// (lot2012 rosee4) The beat the gates read under Core's swing: the sixteenths
/// (or Core's eighths, Shift + SWING) fall where the other machines play them
/// (core::swingDelayTicks' law, `sw` 0..1: an off-beat sixteenth up to half a
/// step late). 0 = the beat as it is.
inline double swungBeat(double beat, float sw, bool eighths) {
	if (!(sw > 0.f))
		return beat;
	sw = sw > 1.f ? 1.f : sw;
	auto late = [&](int64_t k) -> double {  // beats sixteenth k is late by
		int64_t q = ((k % 4) + 4) % 4;
		if (!eighths)
			return (q & 1) ? sw * 0.125 : 0.0;
		return q == 2 ? sw * (4.0 / 24.0) : (q == 3 ? sw * (2.0 / 24.0) : 0.0);
	};
	int64_t k = static_cast<int64_t>(std::floor(beat * 4.0));
	double st = 0.25 * static_cast<double>(k) + late(k);
	if (beat < st) {
		k--;
		st = 0.25 * static_cast<double>(k) + late(k);
	}
	double nx = 0.25 * static_cast<double>(k + 1) + late(k + 1);
	return 0.25 * (static_cast<double>(k) + (beat - st) / (nx - st));
}

/// A blank FRICHE atmosphere's pulse: on, no gate (the GATE view or GEN write them).
inline void pulseDefaults(Pulse& p) {
	p = Pulse();
	p.on = true;
	for (int l = 0; l < kLayers; l++)
		p.pat[l] = l == 0 ? kRollPsy : euclid(l % 2 ? 5 : 7, kSteps, l);
}

// --- the styles' pulses (GEN) ----------------------------------------------------------
struct PulseStyle {
	int rolls[3];       // the ROLL drawn among these divisions
	float gateChance;   // how likely a layer that plays is gated
	float gateLo, gateHi;
	float filtHi;
	int kLo, kHi;       // the steps of a euclidean pattern
	bool psyBass;       // the deepest gated layer rolls off the kick (.xxx)
	int ownDiv[3];      // a layer's own division sometimes (-1 none)
	float grit, low, metal, motion, dark;
};
/// The pulse of FRICHE style `fs` (0 = INDUS ... 7 = FACTORY, (v2 styles
/// melo) 8 = TRIBE ... 15 = DOWNTEMPO: gen::fricheIndex()).
constexpr int kPulseStyles = 16;
inline const PulseStyle& pulseStyle(int fs) {
	using namespace indus;
	static const PulseStyle t[kPulseStyles] = {
		// INDUS: the factory under the kick, 1/16 and 3/16, euclidean, hard and metallic
		{{DV_16, DV_16, DV_316}, 0.75f, 0.6f, 0.95f, 0.6f, 4, 9, false, {DV_316, DV_8, -1}, 0.55f, 0.4f, 0.35f, 0.4f, 0.35f},
		// TEKNO: tribe / tekno / hardtek, the rolling bass, a lot of dirt
		{{DV_16, DV_16, DV_8}, 0.7f, 0.7f, 1.f, 0.5f, 6, 11, true, {DV_8, -1, -1}, 0.65f, 0.6f, 0.15f, 0.5f, 0.25f},
		// HARD: hard techno / hardcore, dense and crushed
		{{DV_16, DV_16, DV_32}, 0.85f, 0.75f, 1.f, 0.4f, 8, 13, true, {DV_32, DV_8, -1}, 0.85f, 0.55f, 0.2f, 0.6f, 0.15f},
		// DARKPSY: dark / forest psy, 1/16 and its triplets, sparse, moving
		{{DV_16, DV_16T, DV_316}, 0.7f, 0.5f, 0.9f, 0.8f, 3, 7, true, {DV_316, DV_16T, -1}, 0.45f, 0.45f, 0.35f, 0.65f, 0.3f},
		// HITECH: fast gates, 1/32 and the sixteenth triplets
		{{DV_32, DV_16T, DV_16}, 0.75f, 0.55f, 0.9f, 0.85f, 5, 12, false, {DV_32, DV_16T, -1}, 0.4f, 0.35f, 0.3f, 0.8f, 0.1f},
		// GOA: goa / full-on, the rolling bass and open gates
		{{DV_16, DV_16, DV_8}, 0.6f, 0.45f, 0.8f, 0.6f, 6, 12, true, {DV_8, -1, -1}, 0.3f, 0.45f, 0.1f, 0.5f, 0.2f},
		// VOID: ambient / psychill in the dark: slow, shallow gates
		{{DV_4, DV_8T, DV_8}, 0.45f, 0.15f, 0.45f, 0.5f, 2, 5, false, {DV_4, -1, -1}, 0.1f, 0.35f, 0.2f, 0.3f, 0.5f},
		// FACTORY: downtempo machinery: 1/8, 3/16, the triplets, metal
		{{DV_8, DV_316, DV_8T}, 0.65f, 0.5f, 0.85f, 0.55f, 3, 7, false, {DV_316, DV_8T, -1}, 0.5f, 0.4f, 0.5f, 0.35f, 0.4f},
		// --- (v2 styles melo) the second page ---
		// TRIBE: the free party, the rolling bass, 1/16 and 3/16, the metal and the dirt
		{{DV_16, DV_16, DV_316}, 0.7f, 0.65f, 1.f, 0.55f, 5, 11, true, {DV_316, DV_8, -1}, 0.6f, 0.55f, 0.3f, 0.5f, 0.25f},
		// HARDTEK: faster, denser, dirtier
		{{DV_16, DV_16, DV_32}, 0.8f, 0.75f, 1.f, 0.45f, 7, 13, true, {DV_32, DV_8, -1}, 0.8f, 0.6f, 0.2f, 0.55f, 0.2f},
		// HARDCORE: crushed, the thirty-seconds, everything gated hard
		{{DV_16, DV_32, DV_32}, 0.9f, 0.8f, 1.f, 0.4f, 9, 15, true, {DV_32, DV_16T, -1}, 0.95f, 0.6f, 0.25f, 0.65f, 0.15f},
		// FULL-ON: the rolling bass, open gates, bright
		{{DV_16, DV_16, DV_16}, 0.6f, 0.45f, 0.8f, 0.7f, 6, 12, true, {DV_8, DV_16T, -1}, 0.3f, 0.45f, 0.1f, 0.6f, 0.1f},
		// FOREST: the triplets and the 3/16, clicks, sparse, moving
		{{DV_16T, DV_16, DV_316}, 0.7f, 0.5f, 0.9f, 0.8f, 3, 7, true, {DV_316, DV_16T, DV_32}, 0.4f, 0.4f, 0.45f, 0.7f, 0.3f},
		// PSYCHILL: slow, shallow gates, the eighths and the quarters
		{{DV_8, DV_4, DV_8T}, 0.45f, 0.2f, 0.5f, 0.5f, 2, 6, false, {DV_4, DV_8T, -1}, 0.15f, 0.4f, 0.15f, 0.35f, 0.35f},
		// AMBIENT: hardly gated, very slow
		{{DV_4, DV_4, DV_8T}, 0.45f, 0.1f, 0.35f, 0.4f, 2, 4, false, {DV_4, -1, -1}, 0.05f, 0.35f, 0.15f, 0.25f, 0.55f},
		// DOWNTEMPO: 1/8 and the triplets, the chains, a little dirt
		{{DV_8, DV_8T, DV_316}, 0.6f, 0.45f, 0.8f, 0.5f, 3, 6, false, {DV_8T, DV_316, -1}, 0.4f, 0.45f, 0.4f, 0.3f, 0.35f},
	};
	return t[fs < 0 ? 0 : (fs >= kPulseStyles ? kPulseStyles - 1 : fs)];
}
struct PRng {
	uint32_t s;
	explicit PRng(uint32_t seed) : s((seed * 2246822519u + 0x165667B1u) | 1u) {}
	float uni() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return (s >> 8) * (1.f / 16777216.f);
	}
	float range(float a, float b) { return a + (b - a) * uni(); }
	int below(int n) { return n <= 1 ? 0 : static_cast<int>(uni() * n) % n; }
	bool chance(float p) { return uni() < p; }
};
constexpr float kHardDepth = 0.45f;  // (corr melodie, M15)
/// GEN's pulse: style `fs`, the layers that play (`plays`, bit l), the deepest of them `bass`.
inline void genPulse(Pulse& p, uint32_t seed, int fs, uint8_t plays, int bass, int meter = 0) {
	const PulseStyle& S = pulseStyle(fs);
	PRng g(seed ^ 0xF41C4Eu);
	p = Pulse();
	p.on = true;
	p.roll = static_cast<float>(S.rolls[g.below(3)]);
	auto around = [&](float c, float d) { return c01(c + d * (2.f * g.uni() - 1.f)); };
	p.grit = around(S.grit, 0.1f);
	p.low = around(S.low, 0.1f);
	// (corr melodie, M15) INDUS, TEKNO, HARD, HARDTEK, HARDCORE: DEPTH up (0.2 to 31 % of
	// their energy under 80 Hz; 25 % wanted). The draws after it are the same.
	if (fs == 0 || fs == 1 || fs == 2 || fs == 9 || fs == 10)
		p.low = c01(p.low + kHardDepth);
	p.metal = around(S.metal, 0.1f);
	p.motion = around(S.motion, 0.12f);
	p.dark = around(S.dark, 0.1f);
	for (int l = 0; l < kLayers; l++) {
		int k = S.kLo + g.below(S.kHi - S.kLo + 1);
		// (lot2012 mesure2) a gate of sixteenths turning on the bars of the rack's meter
		// (gateCycle: 12 in 3/4, 6/8 and 12/8; 14 in 7/8); 4/4: 16 as before.
		const int gn = gateCycle(meter, 0.25f);
		const int rot = g.below(gn);
		p.pat[l] = gn == kSteps ? euclid(k, kSteps, rot) : euclid(std::max(1, static_cast<int>(std::lround(k * gn / 16.0))), gn, rot);
		p.div[l] = kDivRoll;
		bool plays_ = (plays >> l) & 1;
		if (!plays_ || !g.chance(S.gateChance))
			continue;
		p.gate[l] = g.range(S.gateLo, S.gateHi);
		p.filt[l] = g.range(0.f, S.filtHi);
		if (l == bass && S.psyBass) {
			p.pat[l] = rollPsy(meter);  // the bass rolls off the kick ((lot2012 mesure3) in the meter)
			p.div[l] = indus::DV_16;
			p.gate[l] = g.range(0.8f, 1.f);
		}
		else if (g.chance(0.3f)) {
			int d = S.ownDiv[g.below(3)];
			if (d >= 0)
				p.div[l] = static_cast<int8_t>(d);
		}
	}
}
/// MUTATE: the pulse moved around the anchor's by `amount` (a step or two
/// flipped in a gated layer, the macros nudged).
inline void mutatePulse(Pulse& p, const Pulse& anchor, uint32_t seed, float amount, int meter = 0) {
	p = anchor;
	if (!anchor.on)
		return;
	PRng g(seed ^ 0x3A7E5u);
	auto nudge = [&](float v) { return c01(v + amount * 0.2f * (2.f * g.uni() - 1.f)); };
	p.grit = nudge(p.grit);
	p.motion = nudge(p.motion);
	p.dark = nudge(p.dark);
	p.metal = nudge(p.metal);
	for (int l = 0; l < kLayers; l++) {
		if (p.gate[l] <= 0.f || p.pat[l] == kRollPsy || p.pat[l] == rollPsy(meter))
			continue;
		int flips = static_cast<int>(amount * 3.f * g.uni() + 0.5f);
		for (int f = 0; f < flips; f++) {
			// (lot2012 mesure3) a step of the gate's turn in the meter (and its repeats); 4/4 as before
			const int c = meter ? gateCycle(meter, indus::divBeats(divOf(p, l))) : kSteps;
			const int b = g.below(kSteps) % c;
			for (int i = b; i < kSteps; i += c)
				p.pat[l] ^= static_cast<uint16_t>(1u << i);
		}
		if (!p.pat[l])
			p.pat[l] = anchor.pat[l];
		p.filt[l] = nudge(p.filt[l]);
	}
}

/// GEN (the hand's, not the factory's atmospheres): some gated layers take a
/// shape of their style instead of a euclidean gate, some an accent on the beat
/// (the other steps at 70 %). A draw of its own: the rest of the pulse stays.
inline void genShapes(Pulse& p, uint32_t seed, int fs, int meter = 0) {
	if (!p.on)
		return;
	static const int8_t kHard[] = {5, 6, 4, 9, 7, 2};       // STOMP GALLOP PUMP METAL BREAK TRESILLO
	static const int8_t kPsy[] = {6, 11, 8, 2, 10};         // GALLOP TRIP 1/8 DOTTED TRESILLO TRIP 1/4
	static const int8_t kSlow[] = {0, 1, 3, 2, 10, 7, 8};   // CLAVE RUMBA BOSSA TRESILLO TRIP 1/4 BREAK DOTTED
	const bool hard = fs == 0 || fs == 1 || fs == 2 || fs == 7 || fs == 8 || fs == 9 || fs == 10;
	const bool slow = fs == 6 || fs == 13 || fs == 14 || fs == 15;
	const int8_t* list = hard ? kHard : (slow ? kSlow : kPsy);
	const int n = hard ? 6 : (slow ? 7 : 5);
	const float chance = hard ? 0.3f : (slow ? 0.4f : 0.25f);
	PRng g(seed ^ 0x5A4E7u);
	for (int l = 0; l < kLayers; l++) {
		if (p.gate[l] <= 0.f || p.pat[l] == kRollPsy || p.pat[l] == rollPsy(meter))
			continue;
		if (g.chance(chance)) {
			const GateShape& sh = kShapeList[list[g.below(n)]];
			p.pat[l] = meterPat(sh.pat, meter, sh.div);  // (lot2012 mesure3) by role in the meter
			p.div[l] = sh.div;
		}
		if (g.chance(0.35f)) {
			// (lot2012 mesure3) the accent on the beats of the meter, on its gate's turn
			const int c = meter ? gateCycle(meter, indus::divBeats(divOf(p, l))) : kSteps;
			const bool sixteenths = std::fabs(indus::divBeats(divOf(p, l)) - 0.25f) < 1e-4f;
			for (int s = 0; s < kSteps; s++)
				accSet(p, l, s, (meter && sixteenths && c < kSteps ? !barmap::isBeat(meter, s % c) : s % 4 != 0) ? 1 : 0);
		}
	}
}
/// (lot 27) GEN (the hand's), after genShapes: two gated layers in three had every step at the same
/// level. Now most take an accent of their own: a climb to the beat, the off-beat in front, one half
/// of the bar under the other, or levels of their own; the roll off the kick leans on its last step.
/// Dice of its own: the gates themselves and the rest of the pulse stay.
inline void genAccents(Pulse& p, uint32_t seed, int fs, int meter = 0) {
	if (!p.on)
		return;
	const bool slow = fs == 6 || fs == 13 || fs == 14 || fs == 15;
	PRng g(seed ^ 0xACCE7u);
	for (int l = 0; l < kLayers; l++) {
		const float take = g.uni();
		const int kind = g.below(4);
		uint8_t own[kSteps];
		for (int s = 0; s < kSteps; s++)
			own[s] = static_cast<uint8_t>(g.below(5) >> 1);  // 0 0 1 1 2
		if (p.gate[l] <= 0.f || p.acc[l] || take > (slow ? 0.6f : 0.75f))
			continue;
		const int c = meter ? gateCycle(meter, indus::divBeats(divOf(p, l))) : kSteps;
		const bool roll = p.pat[l] == kRollPsy || p.pat[l] == rollPsy(meter);
		for (int s = 0; s < kSteps; s++) {
			const int at = s % c, q = at % 4;
			int v = 0;
			if (roll)
				v = q == 3 ? 0 : 1;
			else if (kind == 0)
				v = 3 - q;  // 25, 45, 70, 100 %
			else if (kind == 1)
				v = q == 2 ? 0 : (q == 0 ? 1 : 2);
			else if (kind == 2)
				v = at * 2 < c ? 0 : (q == 0 ? 1 : 2);
			else
				v = at == 0 ? 0 : own[at];
			accSet(p, l, s, v);
		}
	}
}
/// (lot 2512, machines) GEN (the hand's): a gate in three wanders, more in the psy and the slow
/// styles than under a hard kick; dice of its own, the rest of the pulse stays.
inline void genDrift(Pulse& p, uint32_t seed, int fs) {
	const bool hard = fs == 1 || fs == 2 || fs == 9 || fs == 10;
	PRng g(seed ^ 0xD41F7u);
	for (int l = 0; l < kLayers; l++) {
		const bool take = g.chance(hard ? 0.2f : 0.4f);
		const float d = g.range(0.25f, hard ? 0.5f : 0.85f);
		p.drift[l] = p.on && p.gate[l] > 0.f && take ? d : 0.f;
	}
}
/// MUTATE: now and then a gate starts to wander, or wanders otherwise (`p` = the anchor's).
inline void mutateDrift(Pulse& p, uint32_t seed, float amount) {
	if (!p.on)
		return;
	PRng g(seed ^ 0xD41F8u);
	for (int l = 0; l < kLayers; l++) {
		const bool take = g.chance(0.3f * amount);
		const float d = g.range(0.f, 0.8f);
		if (take && p.gate[l] > 0.f)
			p.drift[l] = d < 0.15f ? 0.f : d;
	}
}
// --- the sound: the gates, the dirt, the low end, the metal, the dark ---------------------
/// What the engine works out at each control block for the pulse.
struct LayerCtl {
	bool run = false;       // a gate, a filter or a drive: something to do
	float stepBeats = 0.25f;
	uint16_t pat = 0;
	float gate = 0.f, filt = 0.f, len = 0.7f;
	float drive = 0.f;
	uint32_t acc = 0;   // (lot2012 rosee4) the level of each step (Pulse::acc)
	bool swings = false;  // (lot2012 rosee4) a division on the sixteenths' grid: Core's swing moves it
	int cycle = 16;       // (lot2012 mesure2) the steps of the gate before it turns (gateCycle)
	float drift = 0.f;    // (lot 2512, machines) DRIFT, and the gate of the turn under way
	int turn = -1;
	uint16_t heard = 0;
};
/// The pulse's state, one per BRUME / FRICHE engine (pre-allocated arrays only).
struct Fx {
	Memo mOpen[kLayers], mLow, mDark;  // (corrlis)
	static constexpr int kComb = 4096;
	float sr = 48000.f;
	LayerCtl ctl[kLayers];
	float gs[kLayers] = {};          // the gate's envelope
	bool isOpen[kLayers] = {};       // (29/12) the gate, and how many times it opened: the layer's envelopes start again with it
	int opened[kLayers] = {};
	float gateS[kLayers] = {}, filtS[kLayers] = {};  // smoothed depths
	float ic1[kLayers][2] = {}, ic2[kLayers][2] = {};  // the gate's filter
	core::drive::Set dset[kLayers];
	core::drive::Stage dst[kLayers][2];
	float driveS[kLayers] = {};
	float eIn[kLayers] = {}, eOut[kLayers] = {};  // GRIT's level match: the energy before and after
	// The mix.
	float lowL = 0.f, lowR = 0.f, lowS = 0.f;
	float comb[2][kComb] = {};
	int cw = 0;
	float combLp[2] = {}, metalS = 0.f;
	float dk1[2] = {}, dk2[2] = {}, darkS = 0.f;
	float motionPh = 0.f;
	float menace = 0.5f;
	float rootHz = 65.4f;
	float swing = 0.f;     // (lot2012 rosee4) Core's swing (0..1), set before control()
	bool swing8 = false;   // Core's swing in eighths (Shift + SWING)
	Fx() { reset(); }
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		for (int l = 0; l < kLayers; l++) {
			gs[l] = gateS[l] = filtS[l] = driveS[l] = eIn[l] = eOut[l] = 0.f;
			ic1[l][0] = ic1[l][1] = ic2[l][0] = ic2[l][1] = 0.f;
			dst[l][0].reset();
			dst[l][1].reset();
			ctl[l] = LayerCtl();
		}
		lowL = lowR = lowS = 0.f;
		std::memset(comb, 0, sizeof(comb));
		cw = 0;
		combLp[0] = combLp[1] = metalS = 0.f;
		dk1[0] = dk1[1] = dk2[0] = dk2[1] = darkS = 0.f;
		motionPh = 0.f;
	}
	/// (lot2012 mesure2) The rack's meter and the beat its bars count from (Core's): the gates
	/// turn on its bars (gateCycle). 4/4 from 0: as before.
	int meter = 0;
	double originBeat = 0.0;
	/// At each control block: what each layer does (`menace` 0..1, 0.5 = at rest).
	void control(const Pulse& p, float menaceIn, float root) {
		menace = menaceIn;
		rootHz = root;
		float m = menace - 0.5f;  // -0.5 .. +0.5
		for (int l = 0; l < kLayers; l++) {
			LayerCtl& c = ctl[l];
			c.stepBeats = indus::divBeats(divOf(p, l));
			c.cycle = gateCycle(meter, c.stepBeats);  // (lot2012 mesure2)
			c.pat = c.heard = p.pat[l];
			c.drift = p.drift[l];  // (lot 2512, machines) worked out at the next sample
			c.turn = -1;
			c.acc = p.acc[l];  // (lot2012 rosee4)
			{
				const int d = divOf(p, l);
				c.swings = d != indus::DV_8T && d != indus::DV_16T;  // the triplets stay straight
			}
			c.gate = c01(p.gate[l] * (1.f + (m > 0.f ? 0.6f * m : m)) + (p.gate[l] > 0.f && m > 0.f ? 0.3f * m : 0.f));
			c.filt = c01(p.filt[l] + (p.filt[l] > 0.f ? 0.3f * m : 0.f));
			c.len = 0.85f - 0.9f * (m > 0.f ? m : 0.f);  // MENACE: the gates tighter
			c.drive = c01(p.grit * 0.85f + (m > 0.f ? 0.6f * m : 0.25f * m));
			c.run = p.on && (c.gate > 0.001f || c.filt > 0.001f || c.drive > 0.01f || driveS[l] > 0.01f || gateS[l] > 0.001f);
		}
	}
	/// The gate's filter: a low-pass on the step, a TPT state variable (its
	/// coefficient from a cheap tangent: the cutoff stays under a fifth of the rate).
	static float fastG(float hz, float sr) {
		float w = 3.14159265f * hz / sr;
		return w * (1.f + w * w * (1.f / 3.f + w * w * (2.f / 15.f)));
	}
	/// One sample of layer `l` (its audio after its tone, before its insert). `beat`: the tempo.
	void layer(int l, float beat, float& a, float& b) {
		LayerCtl& c = ctl[l];
		if (!c.run)
			return;
		const float smooth = 0.0015f;
		gateS[l] += (c.gate - gateS[l]) * smooth;
		filtS[l] += (c.filt - filtS[l]) * smooth;
		driveS[l] += (c.drive - driveS[l]) * smooth;
		// (lot2012 rosee4) Core's swing: the beat as the swung grid reads it.
		const float bt = c.swings && swing > 0.f ? static_cast<float>(swungBeat(beat, swing, swing8)) : beat;
		float pos = (meter ? bt - static_cast<float>(originBeat) : bt) / c.stepBeats;  // (lot2012 mesure2) from the meter's bar line
		float fl = std::floor(pos);
		int step = meter ? ((static_cast<int>(fl) % c.cycle) + c.cycle) % c.cycle : static_cast<int>(fl) % kSteps;
		float frac = pos - fl;
		if (c.drift > 0.f) {  // (lot 2512, machines) DRIFT: the gate of this turn
			const int turn = static_cast<int>(std::floor(fl / static_cast<float>(c.cycle))) & 0xFFFFFF;
			if (turn != c.turn) {
				c.turn = turn;
				c.heard = driftPat(c.pat, c.drift, turn, l, c.cycle);
			}
		}
		bool open = ((c.heard >> step) & 1) && frac < c.len;
		if (open != isOpen[l]) {
			isOpen[l] = open;
			opened[l] = (opened[l] + (open ? 1 : 0)) & 0xFFFF;
		}
		float tgt = open ? kAccGain[(c.acc >> (2 * step)) & 3u] : 0.f;  // (lot2012 rosee4) the step's level
		float k = open ? 0.02f : 0.004f;  // 1 ms up, 5 ms down at 48 kHz
		k *= 48000.f / sr;
		gs[l] += (tgt - gs[l]) * k;
		float gain = 1.f - gateS[l] * (1.f - gs[l]);
		// The filter that opens on the step (and sweeps with MOTION).
		if (filtS[l] > 0.001f) {
			float open01 = 1.f - filtS[l] * (1.f - gs[l]) * (0.7f + 0.3f * motionWave);
			float hz = 120.f * mOpen[l].exp2(7.f * open01);
			float hzMax = 0.2f * sr;
			hz = hz > hzMax ? hzMax : hz;
			float g = fastG(hz, sr), kq = 1.1f;
			float a1 = 1.f / (1.f + g * (g + kq)), a2 = g * a1, a3 = g * a2;
			float x[2] = {a, b};
			for (int ch = 0; ch < 2; ch++) {
				float v3 = x[ch] - ic2[l][ch];
				float v1 = a1 * ic1[l][ch] + a2 * v3;
				float v2 = ic2[l][ch] + a2 * ic1[l][ch] + a3 * v3;
				ic1[l][ch] = 2.f * v1 - ic1[l][ch];
				ic2[l][ch] = 2.f * v2 - ic2[l][ch];
				x[ch] = v2;
			}
			a = x[0];
			b = x[1];
		}
		// The dirt: STACK (the tekno sound systems' pedals), harder with MENACE.
		// Level matched (the energy before and after, over 0.2 s): GRIT
		// thickens and crushes, it does not get louder (MENACE's own gain does).
		if (driveS[l] > 0.01f) {
			dset[l].set(core::drive::DT_STACK, driveS[l], sr, 0.45f);
			const float in = 0.35f, out = 1.f / in;
			float da = dst[l][0].process(a * in, dset[l]) * out;
			float db = dst[l][1].process(b * in, dset[l]) * out;
			float w = driveS[l] < 0.1f ? driveS[l] * 10.f : 1.f;  // fades in from nothing
			float ya = a + (da - a) * w, yb = b + (db - b) * w;
			const float ke = 1.f / (0.2f * sr);
			eIn[l] += (a * a + b * b - eIn[l]) * ke;
			eOut[l] += (ya * ya + yb * yb - eOut[l]) * ke;
			float m = std::sqrt((eIn[l] + 1e-9f) / (eOut[l] + 1e-9f));
			m = m < 0.25f ? 0.25f : (m > 1.5f ? 1.5f : m);
			a = ya * m;
			b = yb * m;
		}
		a *= gain;
		b *= gain;
	}
	float motionWave = 0.f;
	/// The mix (before the space): DEPTH, METAL, DARK; MOTION's wave moves.
	void mix(const Pulse& p, float beat, float& l, float& r) {
		if (!p.on)
			return;
		const float smooth = 0.0008f;
		lowS += (p.low - lowS) * smooth;
		metalS += (p.metal - metalS) * smooth;
		float m = menace - 0.5f;
		float darkT = c01(p.dark - (m > 0.f ? 0.8f * m : 0.4f * m));
		darkS += (darkT - darkS) * smooth;
		// MOTION: a wave over two bars (faster as it grows), a sine of the tempo.
		float bars = 4.f - 3.f * p.motion;
		float ph = beat / (4.f * bars);
		ph -= std::floor(ph);
		motionWave = 0.5f + 0.5f * indus::sin01(ph) * (0.2f + 0.8f * p.motion);
		// DEPTH: the lows under 110 Hz swelled (up to +9 dB), a little saturated.
		float c = 1.f - mLow.exp(-6.2831853f * 110.f / sr);
		lowL += c * (l - lowL);
		lowR += c * (r - lowR);
		float lg = 1.2f * lowS;
		l += lg * indus::soft(lowL);
		r += lg * indus::soft(lowR);
		// METAL: two combs on the root (and an inharmonic second) ringing the mix.
		if (metalS > 0.002f) {
			float f1 = rootHz * 2.f, f2 = rootHz * 2.f * 1.4142f;
			float d1 = sr / f1, d2 = sr / f2;
			while (d1 > kComb - 4)
				d1 *= 0.5f;
			while (d2 > kComb - 4)
				d2 *= 0.5f;
			auto rd = [&](int ch, float d) {
				float rp = static_cast<float>(cw) - d;
				while (rp < 0.f)
					rp += kComb;
				int i0 = static_cast<int>(rp);
				float f = rp - i0;
				return comb[ch][i0 & (kComb - 1)] + (comb[ch][(i0 + 1) & (kComb - 1)] - comb[ch][i0 & (kComb - 1)]) * f;
			};
			float yl = rd(0, d1), yr = rd(1, d2);
			float fb = 0.82f + 0.14f * metalS;
			combLp[0] += 0.5f * (yl - combLp[0]);
			combLp[1] += 0.5f * (yr - combLp[1]);
			comb[0][cw] = indus::soft(0.25f * l + fb * combLp[0]);
			comb[1][cw] = indus::soft(0.25f * r + fb * combLp[1]);
			cw = (cw + 1) & (kComb - 1);
			l += metalS * 0.9f * yl;
			r += metalS * 0.9f * yr;
		}
		// DARK: the mix closed (20 kHz .. 400 Hz), MENACE opens it.
		if (darkS > 0.002f) {
			float hz = 400.f * mDark.exp2((1.f - darkS) * 5.6f);
			float hzMax = 0.2f * sr;
			hz = hz > hzMax ? hzMax : hz;
			float g = fastG(hz, sr), kq = 1.3f;
			float a1 = 1.f / (1.f + g * (g + kq)), a2 = g * a1, a3 = g * a2;
			float x[2] = {l, r};
			for (int ch = 0; ch < 2; ch++) {
				float v3 = x[ch] - dk2[ch];
				float v1 = a1 * dk1[ch] + a2 * v3;
				float v2 = dk2[ch] + a2 * dk1[ch] + a3 * v3;
				dk1[ch] = 2.f * v1 - dk1[ch];
				dk2[ch] = 2.f * v2 - dk2[ch];
				x[ch] = v2;
			}
			float w = darkS < 0.05f ? darkS * 20.f : 1.f;
			l += (x[0] - l) * w;
			r += (x[1] - r) * w;
		}
		if (!std::isfinite(l) || !std::isfinite(r)) {
			l = r = 0.f;
			reset();
		}
	}
};

}  // namespace friche
}  // namespace brume
