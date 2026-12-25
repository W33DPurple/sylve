#pragma once
// The Oberheim Xpander's MATRIX MODULATION in full (lot 0412 rares2,
// 2026-12-04), shared by RACINE's and SPORE's XPANDER family and BRUME's
// XPANDER engine (included by RareBodies.hpp). Pure C++17, nothing allocated,
// nothing locked, no Rack header.
//
// What the Xpander has [SOS-X] [XP-OM]: per voice, up to 20 connections of a
// source to a destination, each with its amount; five LFOs, five DADSR
// envelopes ("no cut-down versions", with a delay), four ramp generators
// ("fades and sweeps"), a lag processor ("ideal for portamento", it can take
// velocity, an LFO, a pedal), three tracking generators, velocity, release
// velocity, pressure, two pedals, two levers: 27 sources, 47 destinations
// (VCO 1 / 2 frequency and pulse width, the VCAs, VCF frequency and
// resonance, FM gain, the envelopes' parameters, the LFOs' frequency and
// amount). Here: the 20 slots, the five LFOs (shape, rate, delay, sync), the
// five DADSR, the four ramps, the lag (its input any source), and 20 of the
// sources, 27 of the destinations (below): those a Push plays (no pedals,
// levers, release velocity; the tracking generators not made; the VCAs as
// LEVEL and VCO 2 LVL). The LFO shapes, the trigger modes, the ranges and
// laws of the times and rates are (est.): the sources name the parts, not
// their curves.
//
// Sources:
//   [SOS-X]  Sound On Sound, "Oberheim Xpander" (retro review,
//            soundonsound.com/reviews/oberheim-xpander): 27 sources, 47
//            destinations, "up to 20 connections per voice"; 5 LFOs, 5 DADSR
//            envelopes with a delay and trigger / run modes, 4 ramps, a lag
//            processor, 3 tracking generators, velocity, release velocity,
//            pressure, 2 pedals, 2 levers; destinations VCO 1 / 2 frequency
//            and PWM, the VCAs, VCF frequency and resonance, FM gain, envelope
//            parameters, LFO frequency and amount; times and rates in 64 steps.
//   [XP-OM]  Oberheim Xpander owner's manual, specifications: "Modulation
//            Matrix Modulation System utilizing 27 possible Sources routed to
//            47 possible Destinations in up to 20 Modulation Pages per Voice",
//            "5 Digital LFOs, 4 Ramp Generators, 1 Noise Generator".
//   [M12-OM] Oberheim Matrix-12 user's manual (the same voice): the lag
//            processor between any source and destination (portamento).
//
// STORAGE. A patch of the matrix is kCodes floats (codes, each an integer
// that a float holds exactly), so that a machine keeps them where it keeps
// its settings (RACINE / SPORE: racine::Son; BRUME: natives of the engine),
// a morph or a scene taking them as steps:
//   slot k        src + 32 dst + 1024 amount      (amount 0..200 = -1.00..+1.00)
//   LFO k         shape + 8 sync + 32 delay + 2048 rate   (delay 0..63, rate 0..255)
//                 + 524288 FAST (lot 0812F: x20 free, a quarter of the division;
//                 0 in every code of before: the LFO of before)
//   ENV k (A)     delay + 256 attack + 65536 decay        (0..255 each)
//   ENV k (B)     sustain + 256 release + 65536 flags     (flags 1: release = decay)
//   RAMP k        its time 0..255
//   LAG           src + 32 rate                           (rate 0..255)
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace racine {
namespace xpm {

constexpr int kSlots = 20, kLfos = 5, kEnvs = 5, kRamps = 4;
/// The codes of a patch.
enum Code { C_SLOT = 0, C_LFO = C_SLOT + kSlots, C_ENVA = C_LFO + kLfos, C_ENVB = C_ENVA + kEnvs, C_RAMP = C_ENVB + kEnvs, C_LAG = C_RAMP + kRamps, kCodes };

/// The sources: BRUME's six of before first (their numbers are in its patches), then the rest.
enum Src {
	SR_LFO1, SR_LFO2, SR_ENV1, SR_VOICE, SR_KEY, SR_LEVEL,  // (lot 0312) BRUME's three slots
	SR_LFO3, SR_LFO4, SR_LFO5, SR_ENV2, SR_ENV3, SR_ENV4, SR_ENV5, SR_RAMP1, SR_RAMP2, SR_RAMP3, SR_RAMP4, SR_LAG, SR_VEL, SR_PRESS,
	SR_COUNT
};
constexpr const char* kSrcNames[SR_COUNT] = {"LFO 1", "LFO 2", "ENV 1", "VOICE", "KEY",  "LEVEL", "LFO 3", "LFO 4", "LFO 5", "ENV 2",
                                             "ENV 3", "ENV 4", "ENV 5", "RAMP 1", "RAMP 2", "RAMP 3", "RAMP 4", "LAG", "VEL", "PRESS"};
constexpr const char* kSrcSteps = "LFO 1|LFO 2|ENV 1|VOICE|KEY|LEVEL|LFO 3|LFO 4|LFO 5|ENV 2|ENV 3|ENV 4|ENV 5|RAMP 1|RAMP 2|RAMP 3|RAMP 4|LAG|VEL|PRESS";
/// The order the encoder walks them in (the numbers stay those above).
constexpr int kSrcOrder[SR_COUNT] = {SR_LFO1, SR_LFO2, SR_LFO3, SR_LFO4, SR_LFO5, SR_ENV1, SR_ENV2, SR_ENV3, SR_ENV4, SR_ENV5,
                                     SR_RAMP1, SR_RAMP2, SR_RAMP3, SR_RAMP4, SR_LAG, SR_KEY, SR_VEL, SR_PRESS, SR_LEVEL, SR_VOICE};

/// The destinations: BRUME's seven of before first.
enum Dst {
	DS_CUTOFF, DS_PW, DS_PITCH2, DS_FM, DS_RESO, DS_PAN, DS_LEVEL,  // (lot 0312) BRUME's
	DS_PITCH, DS_PITCH1, DS_VCO2LVL,
	DS_LFO1SPD, DS_LFO2SPD, DS_LFO3SPD, DS_LFO4SPD, DS_LFO5SPD,
	DS_LFO1AMP, DS_LFO2AMP, DS_LFO3AMP, DS_LFO4AMP, DS_LFO5AMP,
	DS_ENV1AMP, DS_ENV2AMP, DS_ENV3AMP, DS_ENV4AMP, DS_ENV5AMP,
	DS_ENVTIME, DS_LAGSPD,
	DS_COUNT
};
constexpr const char* kDstNames[DS_COUNT] = {"CUTOFF", "PW",    "PITCH 2", "FM",    "RESO",  "PAN",   "LEVEL", "PITCH", "PITCH 1",
                                             "VCO2LVL", "L1 SPD", "L2 SPD", "L3 SPD", "L4 SPD", "L5 SPD", "L1 AMP", "L2 AMP", "L3 AMP",
                                             "L4 AMP", "L5 AMP", "E1 AMP", "E2 AMP", "E3 AMP", "E4 AMP", "E5 AMP", "ENVTIME", "LAG SPD"};
constexpr const char* kDstSteps = "CUTOFF|PW|PITCH 2|FM|RESO|PAN|LEVEL|PITCH|PITCH 1|VCO2LVL|L1 SPD|L2 SPD|L3 SPD|L4 SPD|L5 SPD|L1 AMP|L2 AMP|L3 AMP|L4 AMP|L5 AMP|E1 AMP|E2 AMP|E3 AMP|E4 AMP|E5 AMP|ENVTIME|LAG SPD";
constexpr int kDstOrder[DS_COUNT] = {DS_CUTOFF, DS_RESO, DS_PITCH, DS_PITCH1, DS_PITCH2, DS_PW, DS_FM, DS_VCO2LVL, DS_LEVEL, DS_PAN,
                                     DS_LFO1SPD, DS_LFO2SPD, DS_LFO3SPD, DS_LFO4SPD, DS_LFO5SPD, DS_LFO1AMP, DS_LFO2AMP, DS_LFO3AMP,
                                     DS_LFO4AMP, DS_LFO5AMP, DS_ENV1AMP, DS_ENV2AMP, DS_ENV3AMP, DS_ENV4AMP, DS_ENV5AMP, DS_ENVTIME, DS_LAGSPD};

/// LFO shapes [SOS-X: triangle, saws, square, random, noise; the sample setting]; GLIDE
/// is BRUME's LFO 2 of before (a random level, smoothed), SINE added (est.).
enum Shape { SH_TRI, SH_SAWUP, SH_SAWDN, SH_SQUARE, SH_RANDOM, SH_GLIDE, SH_NOISE, SH_SINE, SH_COUNT };
constexpr const char* kShapeNames[SH_COUNT] = {"TRI", "SAW UP", "SAW DN", "SQUARE", "RANDOM", "GLIDE", "NOISE", "SINE"};
/// LFO sync (est.): FREE runs on its own (the six voices apart), KEY starts at
/// each new note, TEMPO is the rate as a division of the beat, TMP+KEY both.
enum Sync { SY_FREE, SY_KEY, SY_TEMPO, SY_TEMPOKEY, SY_COUNT };
constexpr const char* kSyncNames[SY_COUNT] = {"FREE", "KEY", "TEMPO", "TMP+KEY"};
/// TEMPO: the beats of a cycle, slow to fast (the rate's 256 steps in 12).
constexpr int kDivs = 12;
constexpr float kDivBeats[kDivs] = {32.f, 16.f, 8.f, 4.f, 3.f, 2.f, 1.5f, 1.f, 0.75f, 0.5f, 1.f / 3.f, 0.25f};
constexpr const char* kDivNames[kDivs] = {"8 BAR", "4 BAR", "2 BAR", "1 BAR", "3/4", "1/2", "3/8", "1/4", "3/16", "1/8", "1/8T", "1/16"};
/// (lot 0812F, insertb) FAST, the logic of RACINE's LFO+ FAST (lot 0812D modfm):
/// FREE x20 (0.4 .. 205 Hz), TEMPO a quarter of the division (down to 1/64).
constexpr float kFastHz = 20.f, kFastDiv = 4.f;
constexpr const char* kDivFastNames[kDivs] = {"2 BAR", "1 BAR", "1/2", "1/4", "3/16", "1/8", "3/32", "1/16", "3/64", "1/32", "1/32T", "1/64"};

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline int clampi(int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); }
/// The source of LFO k, of ENV k, and back.
constexpr int lfoSrc(int k) { return k < 2 ? SR_LFO1 + k : SR_LFO3 + k - 2; }
constexpr int envSrc(int k) { return k == 0 ? SR_ENV1 : SR_ENV2 + k - 1; }
constexpr int lfoOfSrc(int s) { return s == SR_LFO1 ? 0 : s == SR_LFO2 ? 1 : s >= SR_LFO3 && s <= SR_LFO5 ? 2 + s - SR_LFO3 : -1; }
constexpr int envOfSrc(int s) { return s == SR_ENV1 ? 0 : s >= SR_ENV2 && s <= SR_ENV5 ? 1 + s - SR_ENV2 : -1; }
inline int codeInt(float c) { return c > 0.f && c < 16777216.f ? static_cast<int>(c + 0.5f) : 0; }

// --- the laws (est.) ---------------------------------------------------------------------
/// LFO rate, the knob 0..1: 0.02 .. 10.24 Hz (BRUME's of before).
inline float lfoHz(float k) { return 0.02f * std::exp2(9.f * clamp01(k)); }
/// LFO delay 0..63: 0 .. 5 s, squared.
inline float lfoDelaySec(int d) {
	float x = static_cast<float>(clampi(d, 0, 63)) / 63.f;
	return 5.f * x * x;
}
/// ENV attack, the knob 0..1: 2 ms .. 4 s; decay / release: 20 ms .. 8 s (BRUME's of before).
inline float envAtkSec(float k) { return 0.002f * std::exp2(11.f * clamp01(k)); }
inline float envDecSec(float k) { return 0.02f * std::exp2(8.6f * clamp01(k)); }
/// ENV delay 0..255: 0 .. 4 s, squared.
inline float envDelaySec(int d) {
	float x = static_cast<float>(clampi(d, 0, 255)) / 255.f;
	return 4.f * x * x;
}
/// RAMP 0..255: 10 ms .. 5 s.
inline float rampSec(int r) { return 0.01f * std::exp2(9.f * static_cast<float>(clampi(r, 0, 255)) / 255.f); }
/// LAG 0..255: 5 ms .. 5 s.
inline float lagSec(int r) { return 0.005f * std::exp2(10.f * static_cast<float>(clampi(r, 0, 255)) / 255.f); }
inline float byte01(int b) { return static_cast<float>(clampi(b, 0, 255)) / 255.f; }

// --- the codes ---------------------------------------------------------------------------
inline float slotCode(int src, int dst, int amt) { return static_cast<float>(clampi(src, 0, 31) + 32 * clampi(dst, 0, 31) + 1024 * clampi(amt, 0, 200)); }
inline float lfoCode(int shape, int sync, int delay, int rate, int fast = 0) {
	return static_cast<float>(clampi(shape, 0, 7) + 8 * clampi(sync, 0, 3) + 32 * clampi(delay, 0, 63) + 2048 * clampi(rate, 0, 255) +
	                          524288 * clampi(fast, 0, 1));
}
inline float envACode(int delay, int atk, int dec) { return static_cast<float>(clampi(delay, 0, 255) + 256 * clampi(atk, 0, 255) + 65536 * clampi(dec, 0, 255)); }
inline float envBCode(int sus, int rel, int flags) { return static_cast<float>(clampi(sus, 0, 255) + 256 * clampi(rel, 0, 255) + 65536 * clampi(flags, 0, 1)); }
inline float lagCode(int src, int rate) { return static_cast<float>(clampi(src, 0, 31) + 32 * clampi(rate, 0, 255)); }

/// The patch the codes start from: no slot sounds (every amount 0), the LFOs,
/// envelopes, ramps and lag ready to be routed. RACINE's and SPORE's XPANDER
/// of before had no matrix: these play it as it was.
inline void defaults(float* c) {
	for (int k = 0; k < kSlots; k++)
		c[C_SLOT + k] = slotCode(SR_LFO1, DS_CUTOFF, 100);
	static const int kShape[kLfos] = {SH_TRI, SH_GLIDE, SH_SINE, SH_SQUARE, SH_RANDOM};
	static const int kRate[kLfos] = {77, 51, 102, 128, 153};
	for (int k = 0; k < kLfos; k++)
		c[C_LFO + k] = lfoCode(kShape[k], SY_FREE, 0, kRate[k]);
	for (int k = 0; k < kEnvs; k++) {
		c[C_ENVA + k] = envACode(0, k == 0 ? 140 : 20, k == 0 ? 153 : 100);
		c[C_ENVB + k] = envBCode(k == 0 ? 102 : 0, k == 0 ? 153 : 90, 0);
	}
	for (int k = 0; k < kRamps; k++)
		c[C_RAMP + k] = static_cast<float>(128 + 24 * k);
	c[C_LAG] = lagCode(SR_KEY, 64);
}

// --- the fields as the Push turns them ---------------------------------------------------
/// The page's views: encoder 1 chooses one, encoder 2 the slot / LFO / ENV / RAMP in it.
enum View { V_MATRIX, V_LFO, V_ENV, V_RAMP, V_COUNT };
constexpr const char* kViewNames[V_COUNT] = {"MATRIX", "LFO", "ENV", "RAMP"};
inline int itemsOf(int view) { return view == V_MATRIX ? kSlots : view == V_LFO ? kLfos : view == V_ENV ? kEnvs : kRamps; }
/// The fields of a view, on encoders 3-8 (-1: none). RAMP: 3 its time, 6-7 the lag's input and rate.
enum Field { F_SRC, F_DST, F_AMT, F_SHAPE, F_RATE, F_DELAY, F_SYNC, F_EDELAY, F_ATK, F_DEC, F_SUS, F_REL, F_RAMP, F_LAGSRC, F_LAGRATE,
	F_FAST,  // (lot 0812F, insertb) an LFO's FAST (on / off), LFO view encoder 7
	F_COUNT };
constexpr const char* kFieldNames[] = {"Source", "Dest", "Amount", "Shape", "Rate", "Delay", "Sync", "Delay", "Attack", "Decay", "Sustain", "Release", "Time", "Lag In", "Lag", "Fast"};
/// (lot 0812F) A field of the whole matrix (the LAG's), not of an item.
constexpr bool fieldIsGlobal(int f) { return f == F_LAGSRC || f == F_LAGRATE; }
static_assert(sizeof(kFieldNames) / sizeof(kFieldNames[0]) == F_COUNT, "kFieldNames: one entry per family (lot 0812D)");
inline int fieldAt(int view, int enc) {
	static const int k[V_COUNT][6] = {{F_SRC, F_DST, F_AMT, -1, -1, -1},
	                                  {F_SHAPE, F_RATE, F_DELAY, F_SYNC, F_FAST, -1},
	                                  {F_EDELAY, F_ATK, F_DEC, F_SUS, F_REL, -1},
	                                  {F_RAMP, -1, -1, F_LAGSRC, F_LAGRATE, -1}};
	return view < 0 || view >= V_COUNT || enc < 2 || enc > 7 ? -1 : k[view][enc - 2];
}
inline int fieldMax(int f) {
	switch (f) {
		case F_SRC: return SR_COUNT - 1;
		case F_DST: return DS_COUNT - 1;
		case F_AMT: return 200;
		case F_SHAPE: return SH_COUNT - 1;
		case F_SYNC: return SY_COUNT - 1;
		case F_DELAY: return 63;
		case F_LAGSRC: return SR_COUNT - 1;
		case F_FAST: return 1;
		default: return 255;
	}
}
/// The integer of field `f` of item `it`, from the codes.
inline int getField(const float* c, int f, int it) {
	switch (f) {
		case F_SRC: return codeInt(c[C_SLOT + clampi(it, 0, kSlots - 1)]) & 31;
		case F_DST: return (codeInt(c[C_SLOT + clampi(it, 0, kSlots - 1)]) >> 5) & 31;
		case F_AMT: return clampi(codeInt(c[C_SLOT + clampi(it, 0, kSlots - 1)]) >> 10, 0, 200);
		case F_SHAPE: return codeInt(c[C_LFO + clampi(it, 0, kLfos - 1)]) & 7;
		case F_SYNC: return (codeInt(c[C_LFO + clampi(it, 0, kLfos - 1)]) >> 3) & 3;
		case F_DELAY: return (codeInt(c[C_LFO + clampi(it, 0, kLfos - 1)]) >> 5) & 63;
		case F_RATE: return (codeInt(c[C_LFO + clampi(it, 0, kLfos - 1)]) >> 11) & 255;
		case F_FAST: return (codeInt(c[C_LFO + clampi(it, 0, kLfos - 1)]) >> 19) & 1;
		case F_EDELAY: return codeInt(c[C_ENVA + clampi(it, 0, kEnvs - 1)]) & 255;
		case F_ATK: return (codeInt(c[C_ENVA + clampi(it, 0, kEnvs - 1)]) >> 8) & 255;
		case F_DEC: return (codeInt(c[C_ENVA + clampi(it, 0, kEnvs - 1)]) >> 16) & 255;
		case F_SUS: return codeInt(c[C_ENVB + clampi(it, 0, kEnvs - 1)]) & 255;
		case F_REL: return (codeInt(c[C_ENVB + clampi(it, 0, kEnvs - 1)]) >> 8) & 255;
		case F_RAMP: return clampi(codeInt(c[C_RAMP + clampi(it, 0, kRamps - 1)]), 0, 255);
		case F_LAGSRC: return codeInt(c[C_LAG]) & 31;
		case F_LAGRATE: return (codeInt(c[C_LAG]) >> 5) & 255;
		default: return 0;
	}
}
inline bool relFollowsDecay(const float* c, int it) { return (codeInt(c[C_ENVB + clampi(it, 0, kEnvs - 1)]) >> 16) & 1; }
/// The code index field `f` of item `it` lives in.
inline int codeOf(int f, int it) {
	switch (f) {
		case F_SRC:
		case F_DST:
		case F_AMT: return C_SLOT + clampi(it, 0, kSlots - 1);
		case F_SHAPE:
		case F_SYNC:
		case F_DELAY:
		case F_RATE:
		case F_FAST: return C_LFO + clampi(it, 0, kLfos - 1);
		case F_EDELAY:
		case F_ATK:
		case F_DEC: return C_ENVA + clampi(it, 0, kEnvs - 1);
		case F_SUS:
		case F_REL: return C_ENVB + clampi(it, 0, kEnvs - 1);
		case F_RAMP: return C_RAMP + clampi(it, 0, kRamps - 1);
		default: return C_LAG;
	}
}
/// Field `f` of item `it` set to `v` (clamped); turning RELEASE ends "release = decay".
inline void setField(float* c, int f, int it, int v) {
	v = clampi(v, 0, fieldMax(f));
	auto g = [&](int ff) { return ff == f ? v : getField(c, ff, it); };
	switch (f) {
		case F_SRC:
		case F_DST:
		case F_AMT: c[codeOf(f, it)] = slotCode(g(F_SRC), g(F_DST), g(F_AMT)); break;
		case F_SHAPE:
		case F_SYNC:
		case F_DELAY:
		case F_RATE:
		case F_FAST: c[codeOf(f, it)] = lfoCode(g(F_SHAPE), g(F_SYNC), g(F_DELAY), g(F_RATE), g(F_FAST)); break;
		case F_EDELAY:
		case F_ATK:
		case F_DEC: c[codeOf(f, it)] = envACode(g(F_EDELAY), g(F_ATK), g(F_DEC)); break;
		case F_SUS: c[codeOf(f, it)] = envBCode(v, getField(c, F_REL, it), relFollowsDecay(c, it) ? 1 : 0); break;
		case F_REL: c[codeOf(f, it)] = envBCode(getField(c, F_SUS, it), v, 0); break;
		case F_RAMP: c[codeOf(f, it)] = static_cast<float>(v); break;
		case F_LAGSRC: c[C_LAG] = lagCode(v == SR_LAG ? SR_KEY : v, g(F_LAGRATE)); break;
		case F_LAGRATE: c[C_LAG] = lagCode(g(F_LAGSRC), v); break;
		default: break;
	}
}
/// (2026-12-24, familles) Shift on a source or a destination: the next group of its order.
/// Where each group starts: LFO, ENV, RAMP and LAG, what is played; the sound, the
/// speeds and the amounts of the LFOs, the envelopes and the LAG.
constexpr int kSrcGroups[] = {0, 5, 10, 15};
constexpr int kDstGroups[] = {0, 10, 15, 20};
static_assert(SR_COUNT == 20 && DS_COUNT == 27, "a source or a destination more: its group (kSrcGroups, kDstGroups)");
constexpr int groupStart(const int (&g)[4], int pos, int d) {
	int k = 0;
	while (k < 3 && g[k + 1] <= pos)
		k++;
	return d > 0 ? (k < 3 ? g[k + 1] : pos) : (k > 0 ? g[k - 1] : pos);
}
/// A turn of `delta` detents on field `f` of item `it`: the sources and the
/// destinations walk their order (kSrcOrder, kDstOrder), the rest by one
/// (`fine` false: 4 a detent on the 0..255 ones).
inline void turnField(float* c, int f, int it, int delta, bool fine = false) {
	if (!delta)
		return;
	if (f == F_SRC || f == F_DST || f == F_LAGSRC) {
		const int* order = f == F_DST ? kDstOrder : kSrcOrder;
		const int n = f == F_DST ? static_cast<int>(DS_COUNT) : static_cast<int>(SR_COUNT);
		int cur = getField(c, f, it), pos = 0;
		for (int i = 0; i < n; i++)
			if (order[i] == cur)
				pos = i;
		pos = fine ? groupStart(f == F_DST ? kDstGroups : kSrcGroups, pos, delta) : clampi(pos + (delta > 0 ? 1 : -1), 0, n - 1);
		if (f == F_LAGSRC && order[pos] == SR_LAG)
			pos = clampi(pos + (delta > 0 ? 1 : -1), 0, n - 1);
		setField(c, f, it, order[pos]);
		return;
	}
	int step = fieldMax(f) == 255 && !fine ? 4 : 1;
	if (f == F_AMT && !fine)
		step = 2;
	setField(c, f, it, getField(c, f, it) + delta * step);
}
/// (lot 0812F) A free rate in words: "0.35 Hz", "6.4 Hz", "205 Hz" (FAST).
inline void rateText(float hz, char* out, int size) {
	std::snprintf(out, static_cast<size_t>(size), hz < 1.f ? "%.2f Hz" : (hz < 100.f ? "%.1f Hz" : "%.0f Hz"), hz);
}
/// The value of field `f` of item `it` in words (8 characters).
inline void fieldText(const float* c, int f, int it, char* out, int size, float bpm = 0.f) {
	(void)bpm;
	const int v = getField(c, f, it);
	auto secs = [&](float s) {
		if (s < 1.f)
			std::snprintf(out, static_cast<size_t>(size), "%.0f ms", 1000.f * s);
		else
			std::snprintf(out, static_cast<size_t>(size), "%.2f s", s);
	};
	switch (f) {
		case F_SRC:
		case F_LAGSRC: std::snprintf(out, static_cast<size_t>(size), "%s", kSrcNames[clampi(v, 0, SR_COUNT - 1)]); break;
		case F_DST: std::snprintf(out, static_cast<size_t>(size), "%s", kDstNames[clampi(v, 0, DS_COUNT - 1)]); break;
		case F_AMT: std::snprintf(out, static_cast<size_t>(size), "%+d", v - 100); break;
		case F_SHAPE: std::snprintf(out, static_cast<size_t>(size), "%s", kShapeNames[clampi(v, 0, SH_COUNT - 1)]); break;
		case F_SYNC: std::snprintf(out, static_cast<size_t>(size), "%s", kSyncNames[clampi(v, 0, SY_COUNT - 1)]); break;
		case F_RATE: {
			const int sy = getField(c, F_SYNC, it);
			const bool fast = getField(c, F_FAST, it) != 0;  // (lot 0812F) the rate as it plays
			if (sy == SY_TEMPO || sy == SY_TEMPOKEY)
				std::snprintf(out, static_cast<size_t>(size), "%s", (fast ? kDivFastNames : kDivNames)[clampi(v * kDivs / 256, 0, kDivs - 1)]);
			else
				rateText(lfoHz(byte01(v)) * (fast ? kFastHz : 1.f), out, size);
			break;
		}
		case F_FAST: std::snprintf(out, static_cast<size_t>(size), "%s", v ? "on" : "off"); break;
		case F_DELAY: secs(lfoDelaySec(v)); break;
		case F_EDELAY: secs(envDelaySec(v)); break;
		case F_ATK: secs(envAtkSec(byte01(v))); break;
		case F_DEC: secs(envDecSec(byte01(v))); break;
		case F_REL:
			if (relFollowsDecay(c, it))
				std::snprintf(out, static_cast<size_t>(size), "= DECAY");
			else
				secs(envDecSec(byte01(v)));
			break;
		case F_SUS: std::snprintf(out, static_cast<size_t>(size), "%d%%", static_cast<int>(std::lround(100.f * byte01(v)))); break;
		case F_RAMP: secs(rampSec(v)); break;
		case F_LAGRATE: secs(lagSec(v)); break;
		default: out[0] = 0; break;
	}
}
/// How many slots sound (an amount not 0).
inline int slotsUsed(const float* c, int first = 0) {
	int n = 0;
	for (int k = first; k < kSlots; k++)
		n += getField(c, F_AMT, k) != 100;
	return n;
}

// --- decoded -------------------------------------------------------------------------------
struct Lfo {
	int shape = SH_TRI, sync = SY_FREE;
	bool fast = false;    // (lot 0812F) FAST: x20 free, a quarter of the division
	float rate = 0.3f;    // the knob 0..1
	float delay = 0.f;    // seconds
};
struct Env {
	float delay = 0.f;            // seconds
	float atk = 0.55f, dec = 0.6f;  // the knobs 0..1
	float sus = 0.4f, rel = 0.6f;   // 0..1, the knob 0..1
	bool relIsDec = false;
};
struct Patch {
	int count = 0;                           // the slots that sound, in order
	int8_t src[kSlots] = {}, dst[kSlots] = {};
	float amt[kSlots] = {};
	Lfo lfo[kLfos];
	Env env[kEnvs];
	float rampSec[kRamps] = {0.5f, 0.5f, 0.5f, 0.5f};
	int lagSrc = SR_KEY;
	float lagSec = 0.05f;
	bool usesLag = false;
	// The generators that run: those a slot (or the lag) reads, and those the
	// machine always runs (BRUME: LFO 1 and 2, ENV 1, as before: LFO 2 draws
	// from the layer's generator, which the VCOs' phases share).
	uint8_t lfoRun = 0, envRun = 0;
	void mark(int s) {
		int l = lfoOfSrc(s), e = envOfSrc(s);
		if (l >= 0)
			lfoRun = static_cast<uint8_t>(lfoRun | (1u << l));
		if (e >= 0)
			envRun = static_cast<uint8_t>(envRun | (1u << e));
	}
};
/// The slots of the codes from `first` on, after those the patch holds (no reset).
inline void decodeSlots(const float* c, Patch& p, int first = 0) {
	for (int k = first; k < kSlots && p.count < kSlots; k++) {
		int a = getField(c, F_AMT, k);
		if (a == 100)
			continue;
		int s = getField(c, F_SRC, k), d = getField(c, F_DST, k);
		if (s >= SR_COUNT || d >= DS_COUNT)
			continue;
		p.src[p.count] = static_cast<int8_t>(s);
		p.dst[p.count] = static_cast<int8_t>(d);
		p.amt[p.count] = static_cast<float>(a - 100) / 100.f;
		p.usesLag = p.usesLag || s == SR_LAG;
		p.mark(s);
		p.count++;
	}
}
/// The LFOs, envelopes, ramps and lag of the codes.
inline void decodeGens(const float* c, Patch& p) {
	for (int k = 0; k < kLfos; k++) {
		p.lfo[k].shape = getField(c, F_SHAPE, k);
		p.lfo[k].sync = getField(c, F_SYNC, k);
		p.lfo[k].rate = byte01(getField(c, F_RATE, k));
		p.lfo[k].delay = lfoDelaySec(getField(c, F_DELAY, k));
		p.lfo[k].fast = getField(c, F_FAST, k) != 0;  // (lot 0812F)
	}
	for (int k = 0; k < kEnvs; k++) {
		Env& e = p.env[k];
		e.delay = envDelaySec(getField(c, F_EDELAY, k));
		e.atk = byte01(getField(c, F_ATK, k));
		e.dec = byte01(getField(c, F_DEC, k));
		e.sus = byte01(getField(c, F_SUS, k));
		e.rel = byte01(getField(c, F_REL, k));
		e.relIsDec = relFollowsDecay(c, k);
	}
	for (int k = 0; k < kRamps; k++)
		p.rampSec[k] = rampSec(getField(c, F_RAMP, k));
	p.lagSrc = getField(c, F_LAGSRC, 0);
	if (p.lagSrc >= SR_COUNT || p.lagSrc == SR_LAG)
		p.lagSrc = SR_KEY;
	p.lagSec = lagSec(getField(c, F_LAGRATE, 0));
}
inline void resetPatch(Patch& p) {
	p.count = 0;
	p.usesLag = false;
	p.lfoRun = p.envRun = 0;
}
/// The codes as the voice plays them.
inline void decode(const float* c, Patch& p) {
	resetPatch(p);
	decodeSlots(c, p, 0);
	decodeGens(c, p);
	if (p.usesLag)
		p.mark(p.lagSrc);
}
/// Slot `k` of the patch set by hand (BRUME's three of before, read from its own natives).
inline void putSlot(Patch& p, int s, int d, float a) {
	if (a == 0.f || s < 0 || s >= SR_COUNT || d < 0 || d >= DS_COUNT || p.count >= kSlots)
		return;
	p.src[p.count] = static_cast<int8_t>(s);
	p.dst[p.count] = static_cast<int8_t>(d);
	p.amt[p.count] = a;
	p.usesLag = p.usesLag || s == SR_LAG;
	p.mark(s);
	p.count++;
}

/// What a voice's sources are at a run of the matrix, besides its own generators.
struct Inputs {
	float hz = 130.81f;   // the note (KEY: octaves from C3)
	float level = 0.f;    // LEVEL: the note's level
	float vel = 0.f;      // VEL 0..1
	float press = 0.f;    // PRESS 0..1
	float bpm = 120.f;    // TEMPO sync
	int voice = 0;        // VOICE: which of the six (its spread value)
	int rateSlot = 0;     // the LFOs' rates a little apart for each voice (BRUME: = voice; a mono machine 0)
	bool on = false;      // the envelopes' gate
};

/// The matrix of one voice: its LFOs, envelopes, ramps, lag, and what the
/// destinations are moved by at the last run (`mod`, the slots' sum).
struct Voice {
	float ph[kLfos] = {}, val[kLfos] = {}, to[kLfos] = {};
	float lfoOut[kLfos] = {};
	float sinceOn = 0.f;  // seconds since the note began (the LFOs' delays)
	float env[kEnvs] = {};
	bool envUp[kEnvs] = {true, true, true, true, true};
	float envWait[kEnvs] = {};
	float ramp[kRamps] = {};
	float lag = 0.f, lagIn = 0.f;
	float mod[DS_COUNT] = {};
	/// The phases of before (BRUME: LFO 1 at 0.17 i, LFO 2's at 0.13 i), the rest apart too.
	void reset(int i, const Patch* p = nullptr) {
		static const float kPh[kLfos] = {0.17f, 0.13f, 0.11f, 0.19f, 0.07f};
		for (int k = 0; k < kLfos; k++) {
			ph[k] = kPh[k] * static_cast<float>(i);
			val[k] = to[k] = lfoOut[k] = 0.f;
		}
		(void)p;
		sinceOn = 0.f;
		for (int k = 0; k < kEnvs; k++) {
			env[k] = 0.f;
			envUp[k] = true;
			envWait[k] = 0.f;
		}
		for (float& r : ramp)
			r = 0.f;
		lag = lagIn = 0.f;
		for (float& m : mod)
			m = 0.f;
	}
	/// A new note: the envelopes from their attack (where they are: the
	/// Xpander's do not jump to 0), their delays, the ramps from 0, the LFOs
	/// that sync to the key from their start.
	void noteOn(const Patch& p) {
		sinceOn = 0.f;
		for (int k = 0; k < kEnvs; k++) {
			envUp[k] = true;
			envWait[k] = p.env[k].delay;
		}
		for (float& r : ramp)
			r = 0.f;
		for (int k = 0; k < kLfos; k++)
			if (p.lfo[k].sync == SY_KEY || p.lfo[k].sync == SY_TEMPOKEY) {
				ph[k] = 0.f;
				val[k] = 0.f;
			}
	}
	static float voiceValue(int v) {
		static const float k[6] = {-1.f, 0.6f, -0.2f, 1.f, -0.6f, 0.2f};
		return k[v < 0 ? 0 : v % 6];
	}
	float sourceOf(int s, const Inputs& in) const {
		switch (s) {
			case SR_LFO1: return lfoOut[0];
			case SR_LFO2: return lfoOut[1];
			case SR_LFO3: return lfoOut[2];
			case SR_LFO4: return lfoOut[3];
			case SR_LFO5: return lfoOut[4];
			case SR_ENV1: return env[0] * envAmp(0);
			case SR_ENV2: return env[1] * envAmp(1);
			case SR_ENV3: return env[2] * envAmp(2);
			case SR_ENV4: return env[3] * envAmp(3);
			case SR_ENV5: return env[4] * envAmp(4);
			case SR_VOICE: return voiceValue(in.voice);
			case SR_KEY: return std::log2(std::fmax(in.hz, 1.f) / 130.81f);
			case SR_LEVEL: return in.level;
			case SR_RAMP1: return ramp[0];
			case SR_RAMP2: return ramp[1];
			case SR_RAMP3: return ramp[2];
			case SR_RAMP4: return ramp[3];
			case SR_LAG: return lag;
			case SR_VEL: return in.vel;
			case SR_PRESS: return in.press;
			default: return 0.f;
		}
	}
	float envAmp(int k) const {
		float m = mod[DS_ENV1AMP + k];
		return m == 0.f ? 1.f : std::fmax(0.f, std::fmin(2.f, 1.f + m));
	}
	/// One run of the matrix, `dtc` seconds after the last; `rnd` draws 0..1
	/// (BRUME: the layer's generator, as before). The mods of the last run
	/// move the LFOs' and envelopes' own settings (a run late: the processor's way).
	template <class Rnd>
	void run(const Patch& p, const Inputs& in, float dtc, Rnd&& rnd) {
		sinceOn += dtc;
		// The LFOs. (BRUME's of before: LFO 1 the triangle, LFO 2 the glide, the same
		// operations in the same order.)
		static const float kSpread[kLfos] = {0.04f, 0.05f, 0.03f, 0.06f, 0.045f};
		for (int k = 0; k < kLfos; k++) {
			if (!((p.lfoRun >> k) & 1))
				continue;
			const Lfo& L = p.lfo[k];
			float r;
			if (L.sync == SY_TEMPO || L.sync == SY_TEMPOKEY) {
				int d = clampi(static_cast<int>(L.rate * 255.f + 0.5f) * kDivs / 256, 0, kDivs - 1);
				r = (in.bpm > 1.f ? in.bpm : 120.f) / 60.f / kDivBeats[d];
				if (mod[DS_LFO1SPD + k] != 0.f)
					r *= std::exp2(3.f * mod[DS_LFO1SPD + k]);
			}
			else {
				float knob = mod[DS_LFO1SPD + k] != 0.f ? L.rate + mod[DS_LFO1SPD + k] : L.rate;
				r = 0.02f * std::exp2(9.f * clamp01(knob)) * (1.f + kSpread[k] * static_cast<float>(in.rateSlot));
			}
			if (L.fast)  // (lot 0812F, insertb) FAST: x20 free, x4 on the tempo (off: the rate of before, to the bit)
				r *= L.sync == SY_TEMPO || L.sync == SY_TEMPOKEY ? kFastDiv : kFastHz;
			ph[k] += r * dtc;
			const bool wrap = ph[k] >= 1.f;
			if (wrap)
				ph[k] -= std::floor(ph[k]);
			float y;
			switch (L.shape) {
				case SH_TRI: y = ph[k] < 0.5f ? 4.f * ph[k] - 1.f : 3.f - 4.f * ph[k]; break;
				case SH_SAWUP: y = 2.f * ph[k] - 1.f; break;
				case SH_SAWDN: y = 1.f - 2.f * ph[k]; break;
				case SH_SQUARE: y = ph[k] < 0.5f ? 1.f : -1.f; break;
				case SH_RANDOM:
					if (wrap)
						val[k] = 2.f * rnd() - 1.f;
					y = val[k];
					break;
				case SH_GLIDE:
					if (wrap)
						to[k] = 2.f * rnd() - 1.f;
					val[k] += (to[k] - val[k]) * std::fmin(1.f, 4.f * r * dtc);
					y = val[k];
					break;
				case SH_NOISE: y = 2.f * rnd() - 1.f; break;
				default: y = std::sin(6.2831853f * ph[k]); break;
			}
			if (L.delay > 0.f && sinceOn < L.delay)
				y *= sinceOn / L.delay;
			if (mod[DS_LFO1AMP + k] != 0.f)
				y *= std::fmax(0.f, std::fmin(2.f, 1.f + mod[DS_LFO1AMP + k]));
			lfoOut[k] = y;
		}
		// The envelopes: DADSR. ENV 1 with no delay and "release = decay" is
		// BRUME's filter envelope of before, to the operation.
		const float tm = mod[DS_ENVTIME] != 0.f ? std::exp2(-2.f * mod[DS_ENVTIME]) : 1.f;
		for (int k = 0; k < kEnvs; k++) {
			if (!((p.envRun >> k) & 1))
				continue;
			const Env& E = p.env[k];
			float atk = 0.002f * std::exp2(11.f * clamp01(E.atk));
			float dec = 0.02f * std::exp2(8.6f * clamp01(E.dec));
			float rel = E.relIsDec ? dec : 0.02f * std::exp2(8.6f * clamp01(E.rel));
			if (tm != 1.f) {
				atk *= tm;
				dec *= tm;
				rel *= tm;
			}
			float& x = env[k];
			if (!in.on)
				x += (0.f - x) * std::fmin(1.f, dtc / rel);
			else if (envWait[k] > 0.f)
				envWait[k] -= dtc;
			else if (envUp[k]) {
				x += dtc / atk;
				if (x >= 1.f) {
					x = 1.f;
					envUp[k] = false;
				}
			}
			else
				x += (E.sus - x) * std::fmin(1.f, dtc / dec);
		}
		for (int k = 0; k < kRamps; k++)
			if (ramp[k] < 1.f)
				ramp[k] = std::fmin(1.f, ramp[k] + dtc / p.rampSec[k]);
		if (p.usesLag) {
			float t = p.lagSec;
			if (mod[DS_LAGSPD] != 0.f)
				t *= std::exp2(-3.f * mod[DS_LAGSPD]);
			lagIn = sourceOf(p.lagSrc, in);
			lag += (lagIn - lag) * std::fmin(1.f, dtc / t);
		}
		// The slots.
		for (float& m : mod)
			m = 0.f;
		for (int k = 0; k < p.count; k++)
			mod[p.dst[k]] += p.amt[k] * sourceOf(p.src[k], in);
	}
};

// --- GEN and MUTATE: matrices that play -----------------------------------------------------
/// What a matrix is drawn for.
enum Character { CH_PAD, CH_BASS, CH_LEAD, CH_COUNT };
struct Dice {
	uint32_t s;
	explicit Dice(uint32_t seed) : s(seed ? seed : 0x9E3779B9u) {}
	float next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return static_cast<float>(s >> 8) * (1.f / 16777216.f);
	}
	float range(float lo, float hi) { return lo + (hi - lo) * next(); }
	int below(int n) { return n > 0 ? clampi(static_cast<int>(next() * static_cast<float>(n)), 0, n - 1) : 0; }
	bool chance(float p) { return next() < p; }
};
/// A gesture: one or two connections that make a known sound of the Xpander
/// (its manual's and its players' usual patches: the breathing filter, the
/// PWM, the six voices apart, the plucked contour, the delayed vibrato, the
/// ramp's sweep, the tempo wobble...), its generator set to suit.
enum Gesture { G_BREATH, G_PWM, G_SPREAD, G_DRIFT, G_SWEEP, G_PLUCK, G_GROWL, G_VIBRATO, G_KEYTRK, G_VELO, G_WOBBLE, G_RESO, G_ORGANIC, G_SYNCSWEEP, G_PAN, G_LAGVEL, G_COUNT };
constexpr const char* kGestureNames[G_COUNT] = {"BREATH", "PWM", "SPREAD", "DRIFT", "SWEEP", "PLUCK", "GROWL", "VIBRATO", "KEYTRK", "VELO", "WOBBLE", "RESO", "ORGANIC", "SYNCSWP", "PAN", "LAGVEL"};
/// How often each gesture comes for each character (0: never).
constexpr float kGestureWeight[CH_COUNT][G_COUNT] = {
	// BREATH PWM SPREAD DRIFT SWEEP PLUCK GROWL VIBRATO KEYTRK VELO WOBBLE RESO ORGANIC SYNCSWP PAN LAGVEL
	{3.f, 2.f, 3.f, 2.f, 1.5f, 0.3f, 0.f, 0.7f, 0.5f, 0.3f, 0.2f, 0.6f, 1.5f, 0.3f, 1.5f, 0.3f},  // PAD
	{1.5f, 1.5f, 0.f, 0.5f, 0.7f, 3.f, 2.f, 0.2f, 1.f, 2.f, 1.5f, 0.5f, 0.7f, 0.8f, 0.f, 0.8f},   // BASS
	{1.5f, 1.5f, 0.f, 1.f, 1.f, 2.f, 1.f, 2.f, 1.f, 1.5f, 0.8f, 0.6f, 1.f, 1.f, 0.3f, 0.5f},      // LEAD
};
struct GenUse {
	int nextSlot = 0, nextLfo = 0, nextEnv = 1, nextRamp = 0;
};
/// One connection into the next free slot.
inline bool genSlot(float* c, GenUse& u, int src, int dst, float amt) {
	if (u.nextSlot >= kSlots)
		return false;
	int a = clampi(static_cast<int>(std::lround(amt * 100.f)) + 100, 0, 200);
	if (a == 100)
		a = amt < 0.f ? 99 : 101;
	c[C_SLOT + u.nextSlot++] = slotCode(src, dst, a);
	return true;
}
inline int rateIdx(float hz) { return clampi(static_cast<int>(std::lround(255.f * std::log2(std::fmax(hz, 0.02f) / 0.02f) / 9.f)), 0, 255); }
inline int knobIdx(float x) { return clampi(static_cast<int>(std::lround(255.f * clamp01(x))), 0, 255); }
/// An LFO of the patch set for a gesture (the next one free; -1: none left).
inline int genLfo(float* c, GenUse& u, int shape, int sync, float hz, int delay = 0, int tempoDiv = -1) {
	if (u.nextLfo >= kLfos)
		return -1;
	int k = u.nextLfo++;
	int r = tempoDiv >= 0 ? clampi(tempoDiv * 256 / kDivs + 10, 0, 255) : rateIdx(hz);
	c[C_LFO + k] = lfoCode(shape, sync, delay, r);
	return k;
}
inline int genEnv(float* c, GenUse& u, float atk, float dec, float sus, float rel, int delay = 0) {
	if (u.nextEnv >= kEnvs)
		return -1;
	int k = u.nextEnv++;
	c[C_ENVA + k] = envACode(delay, knobIdx(atk), knobIdx(dec));
	c[C_ENVB + k] = envBCode(knobIdx(sus), knobIdx(rel), 0);
	return k;
}
/// Gesture `g` into the patch (its amounts by `depth` 0..1).
inline void genGesture(float* c, GenUse& u, int g, int ch, float depth, Dice& d) {
	const bool pad = ch == CH_PAD;
	const float dp = 0.5f + depth;
	switch (g) {
		case G_BREATH: {  // a slow LFO on the cutoff
			int k = genLfo(c, u, d.chance(0.5f) ? SH_TRI : SH_SINE, SY_FREE, pad ? d.range(0.04f, 0.25f) : d.range(0.08f, 0.5f));
			if (k >= 0)
				genSlot(c, u, lfoSrc(k), DS_CUTOFF, dp * d.range(0.06f, pad ? 0.22f : 0.15f));
			break;
		}
		case G_PWM: {
			int k = genLfo(c, u, SH_TRI, SY_FREE, d.range(0.15f, 1.2f));
			if (k >= 0)
				genSlot(c, u, lfoSrc(k), DS_PW, dp * d.range(0.25f, 0.55f));
			break;
		}
		case G_SPREAD:  // each of the six its own colour
			genSlot(c, u, SR_VOICE, d.chance(0.7f) ? DS_CUTOFF : DS_PW, dp * d.range(0.08f, 0.25f) * (d.chance(0.5f) ? 1.f : -1.f));
			break;
		case G_DRIFT: {  // VCO 2 wandering a few cents
			int k = genLfo(c, u, SH_GLIDE, SY_FREE, d.range(0.05f, 0.4f));
			if (k >= 0)
				genSlot(c, u, lfoSrc(k), DS_PITCH2, d.range(0.01f, 0.03f));
			break;
		}
		case G_SWEEP: {  // a ramp opens the filter (or brings the FM) over the first seconds
			if (u.nextRamp >= kRamps)
				break;
			int k = u.nextRamp++;
			c[C_RAMP + k] = static_cast<float>(pad ? clampi(static_cast<int>(d.range(170.f, 235.f)), 0, 255) : clampi(static_cast<int>(d.range(90.f, 170.f)), 0, 255));
			genSlot(c, u, SR_RAMP1 + k, pad || d.chance(0.6f) ? DS_CUTOFF : DS_FM, dp * d.range(0.1f, pad ? 0.3f : 0.2f));
			break;
		}
		case G_PLUCK: {  // a short contour on the cutoff
			int k = genEnv(c, u, d.range(0.f, 0.1f), pad ? d.range(0.35f, 0.6f) : d.range(0.15f, 0.4f), d.range(0.f, 0.15f), d.range(0.2f, 0.4f));
			if (k >= 0)
				genSlot(c, u, envSrc(k), DS_CUTOFF, dp * d.range(0.1f, 0.25f));
			break;
		}
		case G_GROWL: {  // a contour on the FM of VCO 1 by VCO 2
			int k = genEnv(c, u, d.range(0.f, 0.15f), d.range(0.2f, 0.45f), d.range(0.f, 0.3f), d.range(0.2f, 0.4f));
			if (k >= 0)
				genSlot(c, u, envSrc(k), DS_FM, dp * d.range(0.08f, 0.22f));
			break;
		}
		case G_VIBRATO: {  // a delayed vibrato
			int k = genLfo(c, u, d.chance(0.7f) ? SH_SINE : SH_TRI, SY_KEY, d.range(4.f, 6.5f), clampi(static_cast<int>(d.range(16.f, 34.f)), 0, 63));
			if (k >= 0)
				genSlot(c, u, lfoSrc(k), DS_PITCH, d.range(0.008f, 0.02f));
			break;
		}
		case G_KEYTRK: genSlot(c, u, SR_KEY, DS_CUTOFF, d.range(0.08f, 0.2f)); break;
		case G_VELO: genSlot(c, u, SR_VEL, DS_CUTOFF, dp * d.range(0.06f, 0.18f)); break;
		case G_WOBBLE: {  // the filter on the tempo
			static const int kDiv[4] = {7, 9, 9, 11};  // 1/4, 1/8, 1/8, 1/16
			int k = genLfo(c, u, d.chance(0.6f) ? SH_TRI : SH_SAWDN, SY_TEMPOKEY, 0.f, 0, kDiv[d.below(4)]);
			if (k >= 0)
				genSlot(c, u, lfoSrc(k), DS_CUTOFF, dp * d.range(0.06f, 0.16f));
			break;
		}
		case G_RESO: {
			int k = genLfo(c, u, SH_SINE, SY_FREE, d.range(0.05f, 0.3f));
			if (k >= 0)
				genSlot(c, u, lfoSrc(k), DS_RESO, d.range(0.04f, 0.1f));
			break;
		}
		case G_ORGANIC: {  // an LFO that changes another's speed (the matrix's own trick)
			if (u.nextLfo == 0 || u.nextLfo >= kLfos)
				break;
			int target = d.below(u.nextLfo);
			int k = genLfo(c, u, SH_GLIDE, SY_FREE, d.range(0.03f, 0.15f));
			if (k >= 0)
				genSlot(c, u, lfoSrc(k), DS_LFO1SPD + target, d.range(0.06f, 0.15f));
			break;
		}
		case G_SYNCSWEEP: {  // a contour on VCO 2's pitch (with sync: the Glass)
			int k = genEnv(c, u, d.range(0.f, 0.1f), d.range(0.3f, 0.55f), 0.f, d.range(0.3f, 0.5f));
			if (k >= 0)
				genSlot(c, u, envSrc(k), DS_PITCH2, dp * d.range(0.15f, 0.4f));
			break;
		}
		case G_PAN:
			genSlot(c, u, SR_VOICE, DS_PAN, d.range(0.4f, 0.9f));
			break;
		case G_LAGVEL:  // the velocity, lagged, on the cutoff
			c[C_LAG] = lagCode(SR_VEL, clampi(static_cast<int>(d.range(120.f, 200.f)), 0, 255));
			genSlot(c, u, SR_LAG, DS_CUTOFF, dp * d.range(0.05f, 0.15f));
			break;
		default: break;
	}
}
/// A whole matrix drawn: the defaults, then two to five gestures (none twice)
/// of `character`, from slot `first` on (BRUME keeps its three of before
/// first). `depth` 0..1: how far the amounts go. Never LEVEL: a GEN keeps its
/// level (the level fit of the machines does not see the matrix).
inline void gen(float* c, uint32_t seed, int character, float depth = 0.5f, int first = 0, int firstLfo = 0) {
	Dice d(seed);
	defaults(c);
	GenUse u;
	u.nextSlot = first;
	u.nextLfo = firstLfo;
	const int ch = clampi(character, 0, CH_COUNT - 1);
	int n = 2 + d.below(3) + (ch == CH_PAD ? 1 : 0);
	bool used[G_COUNT] = {};
	for (int i = 0; i < n; i++) {
		float sum = 0.f;
		for (int g = 0; g < G_COUNT; g++)
			sum += used[g] ? 0.f : kGestureWeight[ch][g];
		if (sum <= 0.f)
			break;
		float x = d.next() * sum;
		int pick = 0;
		for (int g = 0; g < G_COUNT; g++) {
			if (used[g])
				continue;
			x -= kGestureWeight[ch][g];
			pick = g;
			if (x <= 0.f)
				break;
		}
		used[pick] = true;
		genGesture(c, u, pick, ch, depth, d);
	}
}
/// MUTATE: the amounts of the slots that sound nudged (`amount` 0..1, never
/// across 0: a connection stays what it is), the LFOs' rates a little, now and
/// then one gesture more in a free slot.
inline void mutate(float* c, uint32_t seed, float amount, int character, int first = 0, int firstLfo = 0) {
	Dice d(seed);
	amount = clamp01(amount);
	for (int k = first; k < kSlots; k++) {
		int a = getField(c, F_AMT, k);
		if (a == 100)
			continue;
		int sign = a > 100 ? 1 : -1;
		int na = a + static_cast<int>(std::lround(d.range(-1.f, 1.f) * 12.f * amount));
		if ((na - 100) * sign <= 0)
			na = 100 + sign;
		setField(c, F_AMT, k, clampi(na, 0, 200));
	}
	for (int k = firstLfo; k < kLfos; k++)
		setField(c, F_RATE, k, getField(c, F_RATE, k) + static_cast<int>(std::lround(d.range(-1.f, 1.f) * 20.f * amount)));
	if (d.chance(0.3f * amount)) {
		GenUse u;
		u.nextSlot = kSlots;
		for (int k = first; k < kSlots; k++)
			if (getField(c, F_AMT, k) == 100) {
				u.nextSlot = k;
				break;
			}
		// the generators not routed yet are free
		u.nextLfo = kLfos;
		u.nextEnv = kEnvs;
		u.nextRamp = kRamps;
		bool lfoUsed[kLfos] = {}, envUsed[kEnvs] = {}, rampUsed[kRamps] = {};
		for (int k = 0; k < kSlots; k++) {
			if (getField(c, F_AMT, k) == 100)
				continue;
			int s = getField(c, F_SRC, k);
			if (s == SR_LFO1 || s == SR_LFO2)
				lfoUsed[s - SR_LFO1] = true;
			else if (s >= SR_LFO3 && s <= SR_LFO5)
				lfoUsed[2 + s - SR_LFO3] = true;
			else if (s == SR_ENV1)
				envUsed[0] = true;
			else if (s >= SR_ENV2 && s <= SR_ENV5)
				envUsed[1 + s - SR_ENV2] = true;
			else if (s >= SR_RAMP1 && s <= SR_RAMP4)
				rampUsed[s - SR_RAMP1] = true;
		}
		for (int k = kLfos - 1; k >= firstLfo; k--)
			if (!lfoUsed[k])
				u.nextLfo = k;
		for (int k = kEnvs - 1; k >= 1; k--)
			if (!envUsed[k])
				u.nextEnv = k;
		for (int k = kRamps - 1; k >= 0; k--)
			if (!rampUsed[k])
				u.nextRamp = k;
		static const int kSafe[6] = {G_BREATH, G_PWM, G_DRIFT, G_RESO, G_KEYTRK, G_VELO};
		genGesture(c, u, kSafe[d.below(6)], character, 0.3f, d);
	}
}

}  // namespace xpm
}  // namespace racine
