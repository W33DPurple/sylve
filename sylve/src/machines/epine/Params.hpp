#pragma once
// ÉPINE (lot 0312): the one-shot sounds of psytrance and psychill, generated
// (no sample): zaps, lasers, acid squelches, bubbles, drops, short risers and
// downlifters, impacts, tape stops, alien babble, sirens, glitches, synthetic
// vocal chops. Pure C++17, no Rack header: the module (instruments/Epine.cpp)
// configures its Rack params from this table, the surface (PushEpine.hpp) and
// the tests read the same one.
//
// Two kinds of controls:
//   the PADS   64 sounds (8 x 8), each its family and sixteen knobs (Sound):
//              kept in the patch text, the patterns and the Undo, not Rack
//              params (64 x 17 would be a thousand params);
//   the MACHINE the Rack params below (Param): the offsets that move every
//              pad at once (+ GLOBAL), the space, the sequence, the sends,
//              ENERGY. These are what MOD, LIVE and the automation reach.
// Ids are in saved patches: add at the end, never move.
#include "../../core/DuckUnder.hpp"
#include "../../core/Device.hpp"
#include "../../core/Insert.hpp"  // (29/12) the effects of the whole machine
#include "../../core/OwnFilter.hpp"  // (lot2012 filtres3) a pad's filter MODEL
#include "../../core/SoundShape.hpp"  // (29/12) a pad's envelopes, drive and fold

#include "../../core/Families.hpp"  // (2026-12-24, familles)
#include "Motion.hpp"  // (lot 16) the lines drawn, the movers
#include "PadFx.hpp"  // (lot 16) the effect of a pad

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace epine {

constexpr int kRows = 8, kCols = 8, kPads = kRows * kCols;
constexpr int kSteps = 16;
/// (lot2012 mesure2) A sequence holds up to a bar of 12/8 (24 sixteenths); its length
/// (Seq::len) is a bar of the rack's meter when GEN writes it, 16 as before otherwise.
/// (lot2012 epine64) Up to 64 steps: four bars of 4/4 (Fixed Length + arrows, Double).
constexpr int kStepsMax = 64;
/// (lot2012 restes3) A step's MICRO (1/240 of a step, +/- half a step) and its locks (six, GRAINE's).
constexpr int kMicroMax = 120;
constexpr int kMicroPerSix = 240;
constexpr int kStepLocks = 6;
/// (lot2012 epine64) The locked steps a sequence holds: a pool, not six locks on each of the
/// 512 steps (18 KB a sequence, x 33 in each level of Undo). 192 = every step of 24 x 8
/// rows, what could be locked before.
constexpr int kLockPool = 192;
/// The patterns, one per rack scene, A1-D8 (core/ScenePages.hpp).
constexpr int kScenes = 32;
/// Voices at once (the oldest is taken past that).
constexpr int kVoices = 8;

// --- the families ----------------------------------------------------------------------------
enum Family {
	F_ZAP, F_LASER, F_ACID, F_BUBBLE, F_DROP, F_RISE, F_FALL, F_IMPACT, F_TAPE, F_ALIEN, F_SIREN, F_GLITCH, F_VOX,
	// (lot 0412) the engines of the house as sources (Hosts.hpp), after the thirteen
	// (the numbers are in the patches: new ones at the end, never in between)
	F_303, F_PULSAR, F_DXFM, F_FMHOT, F_VIRUS, F_WASP, F_CHAOS, F_BYTEBEAT, F_THEREMIN, F_SYNTHI, F_RING, F_MANGROVE,
	F_PLONK, F_EASEL, F_XMOD, F_CZ, F_NEURO, F_BOOM808, F_DPO, F_BIA,              // RACINE's and SPORE's bodies
	F_SCREAM, F_DIVEBOMB, F_FORMANT, F_METAL,                                     // SPORE's cries
	F_SIMMONS, F_DFAM, F_SYNCUSS, F_BLIP, F_CHIRP, F_GONG, F_TAIKO, F_MORSING,     // FORÊT's drums
	F_NOISEFX, F_DUBSIREN,                                                        // Push Drums, ORAGE
	F_BINAURAL, F_TANPURA, F_THUNDER, F_RAIN, F_FIRE, F_BIRDS,                    // BRUME
	F_MBIRA, F_BELLS, F_GAMELAN,                                                  // CANOPÉE
	F_SAMPLE,                                                                     // (point 4) a take of another machine
	// (lot2012 epine2) ÉPINE's own voices again, for the jazzy, the classic, the groovy, after SAMPLE
	// (a family's number is in the patches): SHAPE picks one of four kinds (Voice::handKind)
	F_CLAPS, F_CONGA, F_CLAVE, F_STAB, F_BRUSH, F_CYMBAL, F_VINYL,
	F_COUNT
};
constexpr int F_HOSTED = F_303;  // the first family played by an engine of the house
constexpr int F_HANDS = F_CLAPS;  // (lot2012 epine2) the first of the seven after SAMPLE (own voices, not hosted)
static_assert(F_COUNT <= 64, "famWeight keeps a family a bit of a uint64_t");
inline bool handFamily(int f) { return f >= F_HANDS && f < F_COUNT; }
constexpr const char* kFamNames[] = {"ZAP", "LASER", "ACID", "BUBBLE", "DROP", "RISE", "FALL",
                                            "IMPACT", "TAPESTOP", "ALIEN", "SIREN", "GLITCH", "VOX",
                                            "303", "PULSAR", "DX FM", "FM HOT", "VIRUS", "WASP", "CHAOS", "BYTEBEAT",
                                            "THEREMIN", "SYNTHI", "RING", "MANGROVE", "PLONK", "EASEL", "X-MOD", "CZ",
                                            "NEURO", "808 BOOM", "DPO", "BIA", "SCREAM", "DIVEBOMB", "FORMANT", "METAL",
                                            "SIMMONS", "DFAM", "SYNCUSS", "BLIP", "CHIRP", "GONG", "TAIKO", "MORSING",
                                            "NOISEFX", "DUBSIREN", "BINAURAL", "TANPURA", "THUNDER", "RAIN", "FIRE", "BIRDS",
                                            "MBIRA", "BELLS", "GAMELAN", "SAMPLE",
                                            "CLAPS", "CONGA", "CLAVE", "STAB", "BRUSH", "SOFT CYM", "VINYL"};
static_assert(sizeof(kFamNames) / sizeof(kFamNames[0]) == F_COUNT, "kFamNames: one entry per family (lot 0812D)");
/// (2026-12-24, familles) The engines by GROUPS, as the encoder walks them (core/Families.hpp): a turn = the
/// next of the group, then the next group; Shift + a turn = the next / previous group. The numbers saved do not
/// move. A new engine takes a `case` in its group, or nothing compiles.
constexpr const char* kFamGroups[] = {"LASERS", "MOVES", "ACID", "SYNTHS", "CHAOS", "VOICES", "DRUMS", "BELLS", "NATURE"};
constexpr uint8_t famGroupOf(int f) {
	switch (f) {
		case F_ZAP: case F_LASER: case F_SIREN: case F_BLIP: case F_CHIRP: case F_DUBSIREN: case F_THEREMIN:
			return 0;  // LASERS
		case F_BUBBLE: case F_DROP: case F_RISE: case F_FALL: case F_IMPACT: case F_TAPE: case F_DIVEBOMB:
			return 1;  // MOVES
		case F_ACID: case F_303: case F_WASP: case F_SCREAM: case F_STAB:
			return 2;  // ACID
		case F_DXFM: case F_FMHOT: case F_VIRUS: case F_MANGROVE: case F_EASEL: case F_XMOD: case F_CZ: case F_NEURO: case F_DPO:
			return 3;  // SYNTHS
		case F_ALIEN: case F_GLITCH: case F_CHAOS: case F_BYTEBEAT: case F_SYNTHI: case F_RING: case F_NOISEFX: case F_VINYL:
			return 4;  // CHAOS
		case F_VOX: case F_PULSAR: case F_FORMANT: case F_MORSING: case F_SAMPLE:
			return 5;  // VOICES
		case F_BOOM808: case F_BIA: case F_SIMMONS: case F_DFAM: case F_SYNCUSS: case F_TAIKO: case F_CLAPS: case F_CONGA: case F_CLAVE: case F_BRUSH: case F_CYMBAL:
			return 6;  // DRUMS
		case F_PLONK: case F_METAL: case F_GONG: case F_MBIRA: case F_BELLS: case F_GAMELAN:
			return 7;  // BELLS
		case F_BINAURAL: case F_TANPURA: case F_THUNDER: case F_RAIN: case F_FIRE: case F_BIRDS:
			return 8;  // NATURE
		default: return core::families::NO_FAMILY;
	}
}
constexpr auto kFamTable = core::families::tableOf<F_COUNT>(famGroupOf, kFamGroups);
static_assert(kFamTable.complete(), "an engine without a group (famGroupOf)");
/// The hue of a family on the pads: the first colour of its group of four
/// (push::PushColor: Light = 4k, full = 4k + 1, Dim = 4k + 2, Dark = 4k + 3).
constexpr uint8_t kFamHue[] = {
	12,  // ZAP     yellow
	36,  // LASER   sky
	16,  // ACID    lime
	32,  // BUBBLE  cyan
	40,  // DROP    ocean
	8,   // RISE    amber
	44,  // FALL    blue
	4,   // IMPACT  red
	24,  // TAPE    spring
	20,  // ALIEN   green
	56,  // SIREN   pink
	52,  // GLITCH  magenta
	48,  // VOX     orchid
	// (lot 0412) the hosted families: the hue of the role they mostly play
	16, 48, 36, 12, 16, 16, 52, 52, 48, 52, 52, 48,  // 303 PULSAR DX FMHOT VIRUS WASP CHAOS BYTE THEREMIN SYNTHI RING MANGROVE
	40, 32, 36, 16, 16, 4, 12, 28,                   // PLONK EASEL XMOD CZ NEURO 808 DPO BIA
	56, 8, 48, 4,                                    // SCREAM DIVEBOMB FORMANT METAL
	28, 28, 28, 32, 12, 4, 4, 16,                    // SIMMONS DFAM SYNCUSS BLIP CHIRP GONG TAIKO MORSING
	8, 56,                                           // NOISEFX DUBSIREN
	52, 28, 4, 40, 8, 20,                            // BINAURAL TANPURA THUNDER RAIN FIRE BIRDS
	40, 28, 28,                                      // MBIRA BELLS GAMELAN
	0,                                               // SAMPLE  white
	8, 28, 12, 4, 44, 36, 24,                        // (lot2012 epine2) CLAPS CONGA CLAVE STAB BRUSH SOFT CYM VINYL
};
static_assert(sizeof(kFamHue) / sizeof(kFamHue[0]) == F_COUNT, "kFamHue: one entry per family (lot 0812D)");

// --- the knobs of a pad ----------------------------------------------------------------------
enum Knob {
	K_PITCH, K_SWEEP, K_LENGTH, K_SPACE, K_DRIVE, K_TONE, K_SPREAD, K_LEVEL,  // SON 1/3: the eight of Note
	K_SHAPE, K_RATE, K_CURVE, K_RESO, K_FM, K_NOISE, K_CRUSH,                 // SON 2/3 (after FAMILY)
	K_PAN,                                                                    // SON 3/3
	K_BASE,  // (lot 16) the sixteen of before: a layer's, a recipe's, a line of the patch's text
	// how much its lines (Motion.hpp), its movers and its effect (PadFx.hpp) do: 0 = as before
	K_DPITCH = K_BASE, K_DTONE, K_DLEVEL, K_MOVE1, K_MOVE2, K_FXMIX, K_FXA, K_FXB,
	K_STRETCH, K_FORM,  // SAMPLE: its time, its formants, apart from its pitch
	K_COUNT
};
constexpr int K_NEW = K_COUNT - K_BASE;
/// How a value reads on the display.
enum Unit : uint8_t { U_PCT, U_SWITCH, U_INT, U_SEMI, U_BIP, U_BITS, U_SEC, U_HZ, U_ST, U_RATIO };

struct KnobDef {
	const char* name;   // the editor's, the help's
	const char* shortName;  // eight characters at most, over its encoder
	float min, max, def;
	Unit unit;
};
inline const KnobDef& knob(int k) {
	static const KnobDef d[K_COUNT] = {
		{"Pitch", "Pitch", -24.f, 24.f, 0.f, U_ST},
		{"Sweep (the pitch moves)", "Sweep", -1.f, 1.f, 0.5f, U_BIP},
		{"Length", "Length", 0.f, 1.f, 0.35f, U_SEC},
		{"Space (to the reverb and echo)", "Space", 0.f, 1.f, 0.2f, U_PCT},
		{"Drive", "Drive", 0.f, 1.f, 0.1f, U_PCT},
		{"Tone", "Tone", 0.f, 1.f, 0.6f, U_PCT},
		{"Spread (stereo)", "Spread", 0.f, 1.f, 0.3f, U_PCT},
		{"Level", "Level", 0.f, 1.f, 0.7f, U_PCT},
		{"Shape (the wave, the vowel)", "Shape", 0.f, 1.f, 0.3f, U_PCT},
		{"Rate (wobble, babble, stutter)", "Rate", 0.f, 1.f, 0.4f, U_HZ},
		{"Curve (of the sweep)", "Curve", -1.f, 1.f, 0.f, U_BIP},
		{"Resonance", "Reso", 0.f, 1.f, 0.3f, U_PCT},
		{"FM (metal, grit)", "FM", 0.f, 1.f, 0.f, U_PCT},
		{"Noise", "Noise", 0.f, 1.f, 0.1f, U_PCT},
		{"Crush (bits, rate)", "Crush", 0.f, 1.f, 0.f, U_PCT},
		{"Pan", "Pan", -1.f, 1.f, 0.f, U_BIP},
		{"Drawn pitch, how far", "DrwPitch", -48.f, 48.f, 0.f, U_ST},
		{"Drawn tone, how far", "DrwTone", -1.f, 1.f, 0.f, U_BIP},
		{"Drawn level, how much", "DrwLevel", 0.f, 1.f, 0.f, U_PCT},
		{"Mover 1, how far", "Move 1", -1.f, 1.f, 0.f, U_BIP},
		{"Mover 2, how far", "Move 2", -1.f, 1.f, 0.f, U_BIP},
		{"Its effect, how much", "FX Mix", 0.f, 1.f, 0.f, U_PCT},
		{"Its effect, first setting", "FX 1", 0.f, 1.f, 0.5f, U_PCT},
		{"Its effect, second setting", "FX 2", 0.f, 1.f, 0.5f, U_PCT},
		{"Stretch (SAMPLE: its time, the pitch kept)", "Stretch", -2.f, 2.f, 0.f, U_RATIO},
		{"Formants (SAMPLE: the size of the mouth)", "Formant", -12.f, 12.f, 0.f, U_ST},
	};
	return d[k < 0 ? 0 : (k >= K_COUNT ? K_COUNT - 1 : k)];
}
inline float clampKnob(int k, float v) {
	const KnobDef& d = knob(k);
	if (!std::isfinite(v))
		v = d.def;
	return v < d.min ? d.min : (v > d.max ? d.max : v);
}
/// LENGTH 0..1 -> seconds, 20 ms .. 4 s (exponential).
inline float lengthSeconds(float v) { return 0.02f * std::pow(200.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
/// RATE 0..1 -> Hz, 0.5 .. 40 (exponential).
inline float rateHz(float v) { return 0.5f * std::pow(80.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }

inline void knobText(int k, float v, char* out, size_t size) {
	switch (knob(k).unit) {
		case U_ST: std::snprintf(out, size, "%+.1fst", static_cast<double>(v)); break;
		case U_BIP: std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_SEC: {
			float s = lengthSeconds(v);
			if (s < 1.f)
				std::snprintf(out, size, "%dms", static_cast<int>(std::lround(s * 1000.f)));
			else
				std::snprintf(out, size, "%.2fs", static_cast<double>(s));
			break;
		}
		case U_HZ: std::snprintf(out, size, "%.1fHz", static_cast<double>(rateHz(v))); break;
		case U_RATIO: std::snprintf(out, size, "x%.2f", static_cast<double>(std::exp2(v))); break;
		default: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
	}
}
/// The key of a knob in the patch text and the editor.
constexpr const char* kKnobKeys[K_COUNT] = {"PITCH", "SWEEP", "LENGTH", "SPACE", "DRIVE", "TONE", "SPREAD", "LEVEL",
                                           "SHAPE", "RATE", "CURVE", "RESO", "FM", "NOISE", "CRUSH", "PAN",
                                           "DRAWPITCH", "DRAWTONE", "DRAWLEVEL", "MOVE1", "MOVE2", "FXMIX", "FXA", "FXB", "STRETCH", "FORMANT"};
/// (29/12) What a step locks of the insert of the whole machine (core/Insert.hpp, slot A): its MIX and its five main
/// settings, 0..1 of the range of the effect chosen. In the locks of a step (Seq::LockSet) after the knobs: K_COUNT + these.
enum InsLock { IL_MIX, IL_MAIN, IL_COUNT = IL_MAIN + core::kInsertMain };
constexpr const char* kInsLockKeys[IL_COUNT] = {"INS_MIX", "INS_1", "INS_2", "INS_3", "INS_4", "INS_5"};
static_assert(IL_COUNT == 6 && K_COUNT + IL_COUNT < 255, "a key each, a lock in one byte");
/// The key of lock `k` (0..K_COUNT - 1 a knob, then the insert's).
constexpr const char* lockKey(int k) { return k < K_COUNT ? kKnobKeys[k] : kInsLockKeys[k - K_COUNT]; }

/// A pad: its family, its knobs, the seed of its own dice (the details a
/// family draws: the FM ratio, the bubbles' times, the glitch's fragments...).
/// `on` false = an empty pad (silent): a new ÉPINE is empty, as every machine.
/// (lot 0412) A pad's second layer (B): another family played with the pad
/// (body + tail): its own seed and knobs; its pitch is the pad's plus `trans`,
/// its level the pad's times `mix`, it starts `delay` after; the pad's SPACE
/// and PAN carry it. Off in every patch of before (the text gains an "L" part
/// only when it is on).
constexpr float kLayerDelayMax = 0.5f;  // seconds
struct Layer {
	bool on = false;
	uint8_t fam = F_ZAP;
	uint32_t seed = 1;
	float k[K_BASE];
	float mix = 0.6f;    // 0..1
	float delay = 0.f;   // 0..kLayerDelayMax s
	float trans = 0.f;   // semitones, -24..24
	Layer() {
		for (int i = 0; i < K_BASE; i++)
			k[i] = knob(i).def;
	}
	bool same(const Layer& o) const {
		if (on != o.on)
			return false;
		if (!on)
			return true;
		if (fam != o.fam || seed != o.seed || std::fabs(mix - o.mix) > 1e-6f || std::fabs(delay - o.delay) > 1e-6f
		    || std::fabs(trans - o.trans) > 1e-6f)
			return false;
		for (int i = 0; i < K_BASE; i++)
			if (std::fabs(k[i] - o.k[i]) > 1e-6f)
				return false;
		return true;
	}
};
inline float clampMix(float v) { return std::isfinite(v) ? (v < 0.f ? 0.f : (v > 1.f ? 1.f : v)) : 0.6f; }
inline float clampDelay(float v) { return std::isfinite(v) ? (v < 0.f ? 0.f : (v > kLayerDelayMax ? kLayerDelayMax : v)) : 0.f; }
inline float clampTrans(float v) { return std::isfinite(v) ? (v < -24.f ? -24.f : (v > 24.f ? 24.f : v)) : 0.f; }
/// (lot 0812I, niveaux) A kit's trim (Kit::trim): -18 .. +12 dB, 1 if not a number.
inline float clampTrim(float v) { return std::isfinite(v) ? (v < 0.125f ? 0.125f : (v > 4.f ? 4.f : v)) : 1.f; }

/// (corrfiltres) A filter's ENV as kept: -1..1.
inline float clampFenv(float v) { return std::isfinite(v) ? std::fmin(1.f, std::fmax(-1.f, v)) : 0.f; }

/// (lot 2512, machines) BURST: one strike plays a volley of its pad, on Core's tempo.
/// `n` hits, 0 = one, as before; positive: each softer than the last, negative: louder.
/// The first gap is a division, each next one is ACCEL shorter (a ball that falls) or
/// longer; CLIMB semitones from a hit to the next.
constexpr int kBurstMax = 16, kBurstGaps = 8;
constexpr const char* kBurstGapSteps = "1/8|1/8T|1/16|1/16T|1/32|1/32T|1/64|1/64T";
constexpr float kBurstGapBeats[kBurstGaps] = {1.f / 2.f, 1.f / 3.f, 1.f / 4.f, 1.f / 6.f, 1.f / 8.f, 1.f / 12.f, 1.f / 16.f, 1.f / 24.f};
struct Burst {
	int8_t n = 0;      // -16..16, 0 = off (never +-1)
	int8_t gap = 4;    // of kBurstGapSteps
	int8_t climb = 0;  // semitones a hit, -12..12
	int8_t accel = 0;  // % a gap, -50 (longer and longer) .. 50 (shorter)
	int hits() const { return n < 0 ? -n : (n > 0 ? n : 1); }
	void clamp() {
		auto c = [](int v, int lo, int hi) { return static_cast<int8_t>(v < lo ? lo : (v > hi ? hi : v)); };
		n = c(n, -kBurstMax, kBurstMax);
		if (n == 1 || n == -1)
			n = 0;
		gap = c(gap, 0, kBurstGaps - 1);
		climb = c(climb, -12, 12);
		accel = c(accel, -50, 50);
	}
	/// Hit `i`'s share of the strike's velocity.
	float level(int i) const {
		const int m = hits();
		if (m < 2)
			return 1.f;
		const float p = static_cast<float>(n > 0 ? i : m - 1 - i) / static_cast<float>(m - 1);
		return 1.f - 0.65f * p;
	}
	/// From hit `i` to the next, in beats: 4 ms at least at any tempo (process()).
	float beats(int i) const { return kBurstGapBeats[gap] * std::pow(1.f - 0.01f * static_cast<float>(accel), static_cast<float>(i)); }
	bool same(const Burst& o) const { return n == o.n && (n == 0 || (gap == o.gap && climb == o.climb && accel == o.accel)); }
};

struct Sound {
	uint8_t fam = F_ZAP;
	bool on = false;
	bool lock = false;   // GEN, MUTATE and DICE pass it by
	uint32_t seed = 1;
	float k[K_COUNT];
	Layer layer;         // (lot 0412) the second layer, off = as before
	uint8_t slot = 0;    // (lot 0412) SAMPLE: the take it plays (Sampler.hpp)
	// (lot2012 filtres3) A filter after the pad's sound (its layer B too):
	// 0 = ORIG, nothing more (the pad of before); 1..19 = FILTER+'s cells
	// (core/OwnFilter.hpp), their cutoff the pad's TONE, their resonance its RESO.
	// Not a knob. (corrfiltres, M1) GEN and DICE draw it (genPadFilter), MUTATE now and then.
	uint8_t model = 0;
	float fenv = 0.f;  // (corrfiltres, M13) the level of the strike moves its cutoff, -1..1 (FILTER+'s ENV)
	Burst burst;       // (lot 2512, machines) one strike, a volley (off: as before)
	// (lot 16) What its new knobs turn up: heard once their depth is not 0 (layer B takes them too).
	Drawn draw[DR_COUNT] = {drawRest(DR_PITCH), drawRest(DR_TONE), drawRest(DR_LEVEL)};
	Mover move[kMovers];
	uint8_t fx = PX_OFF;
	core::shape::Set shape;  // (29/12) the envelope of its filter, the one over its volume, a drive of nine types, a fold (layer B takes them too)
	uint8_t clean = 0;  // its DRIVE folds nothing back (Drive.hpp): the pads made since; 0 in a session of before
	Sound() { defaults(); }
	void defaults() {
		for (int i = 0; i < K_COUNT; i++)
			k[i] = knob(i).def;
	}
	/// Every new thing at rest (GEN's new sound, INIT).
	void still() {
		for (int i = K_BASE; i < K_COUNT; i++)
			k[i] = knob(i).def;
		for (int i = 0; i < DR_COUNT; i++)
			draw[i] = drawRest(i);
		for (Mover& m : move)
			m = Mover();
		fx = PX_OFF;
		shape.rest();
	}
	bool sameLife(const Sound& o) const {
		for (int i = 0; i < DR_COUNT; i++)
			if (!draw[i].same(o.draw[i]))
				return false;
		for (int i = 0; i < kMovers; i++)
			if (!move[i].same(o.move[i]))
				return false;
		return fx == o.fx && clean == o.clean && shape.same(o.shape);
	}
	bool same(const Sound& o) const {
		if (fam != o.fam || on != o.on || lock != o.lock || seed != o.seed)
			return false;
		for (int i = 0; i < K_COUNT; i++)
			if (std::fabs(k[i] - o.k[i]) > 1e-6f)
				return false;
		return layer.same(o.layer) && (fam != F_SAMPLE || slot == o.slot) && model == o.model && fenv == o.fenv && burst.same(o.burst) && sameLife(o);
	}
};
/// (ergo) Pad sound `s` made bare (INIT): its family, its dice, its take, its pitch and its
/// level stay; TONE open, no sweep, space, drive, resonance, FM, noise, crush, layer, filter.
inline Sound drySound(const Sound& s) {
	Sound d;
	d.fam = s.fam;
	d.on = s.on;
	d.lock = s.lock;
	d.seed = s.seed;
	d.slot = s.slot;
	for (int k : {K_SWEEP, K_SPACE, K_DRIVE, K_SPREAD, K_RESO, K_FM, K_NOISE, K_CRUSH})
		d.k[k] = 0.f;
	d.k[K_TONE] = 1.f;
	d.k[K_PITCH] = s.k[K_PITCH];
	if (s.k[K_LEVEL] > 0.1f)
		d.k[K_LEVEL] = s.k[K_LEVEL];
	d.clean = s.clean;
	if (s.fam == F_SAMPLE) {  // (lot 16) from its start, forwards, no slices, as long as it was: not a piece of it
		d.k[K_SHAPE] = d.k[K_RATE] = d.k[K_CURVE] = 0.f;
		d.k[K_LENGTH] = s.k[K_LENGTH];
	}
	return d;
}
/// (lot 0412) Does the pad play a second layer?
inline bool padLayered(const Sound& s) { return s.on && s.layer.on; }
/// The sound layer B plays for pad sound `s`.
inline Sound layerSound(const Sound& s) {
	Sound b;
	const Layer& L = s.layer;
	b = s;  // (lot 16) its lines, its movers, its effect: the pad's
	b.layer = Layer();
	b.burst = Burst();
	b.slot = 0;
	b.on = true;
	b.lock = false;
	b.fam = L.fam;
	b.seed = L.seed;
	for (int i = 0; i < K_BASE; i++)
		b.k[i] = L.k[i];
	b.k[K_PITCH] = clampKnob(K_PITCH, s.k[K_PITCH] + L.trans);
	b.k[K_LEVEL] = clampKnob(K_LEVEL, s.k[K_LEVEL] * L.mix);
	b.k[K_SPACE] = s.k[K_SPACE];
	b.k[K_PAN] = s.k[K_PAN];
	b.model = s.model;  // (lot2012 filtres3) the pad's filter on its layer too
	b.fenv = s.fenv;
	return b;
}
// One slot, only the chosen effect. Never put an InsertState (all effects)
// in a sound, a volley, a step lock or the clipboard.
constexpr int kPadInserts = 16;
struct PadInsert {
	uint8_t fx = core::IFX_NONE;
	bool generated = false;
	float mix = 1.f;
	float p[core::kInsertParams] = {};
	void choose(int f) {
		fx = static_cast<uint8_t>(f);
		generated = false;
		const auto& spec = core::insertSpec(f);
		for (int k = 0; k < core::kInsertParams; ++k)
			p[k] = k < spec.count ? spec.p[k].def : 0.f;
	}
	void settings(core::InsertState& s) const {
		s.mix = mix;
		std::memcpy(s.p[fx], p, sizeof(p));
	}
	bool same(const PadInsert& b) const {
		return fx == b.fx && generated == b.generated && mix == b.mix && !std::memcmp(p, b.p, sizeof(p));
	}
};
struct PadPool {
	uint8_t id[kPads] = {};  // zero or 1..16
	uint16_t used = 0;
	uint32_t revision = 0;
	PadInsert slot[kPadInserts];
	PadPool() = default;
	PadPool(const PadPool& b) { *this = b; }
	PadPool& operator=(const PadPool& b) {
		if (this == &b)
			return *this;
		std::memcpy(id, b.id, sizeof(id));
		used = b.used;
		++revision;
		for (int i = 0; (used >> i) != 0; ++i)
			if (used & (1u << i))
				slot[i] = b.slot[i];
		return *this;
	}
	PadInsert get(int pad) const { return id[pad] ? slot[id[pad] - 1] : PadInsert{}; }
	bool same(const PadPool& b) const {
		if (!used && !b.used)
			return true;
		for (int p = 0; p < kPads; ++p)
			if ((id[p] || b.id[p]) && !get(p).same(b.get(p)))
				return false;
		return true;
	}
	bool room(int pad) const { return id[pad] || used != 0xffffu; }
	void clear(int pad) {
		if (id[pad]) {
			++revision;
			used &= ~(1u << (id[pad] - 1));
			id[pad] = 0;
		}
	}
	bool put(int pad, const PadInsert& a) {
		if (!a.fx) {
			clear(pad);
			return true;
		}
		if (!room(pad))
			return false;
		if (!id[pad]) {
			int i = 0;
			while (used & (1u << i))
				++i;
			id[pad] = static_cast<uint8_t>(i + 1);
			used |= 1u << i;
		}
		slot[id[pad] - 1] = a;
		++revision;
		return true;
	}
};

struct KitData {
	Sound pad[kPads];
	// (lot 0812I, niveaux) The gain the GEN's level match found for this kit
	// (Surface::genMatch), after the Master: 1 = none (a kit of before, saved
	// without it, plays as it did). Saved as a "<tag> trim <g>" line.
	float trim = 1.f;
};
struct Kit : KitData {
	PadPool inserts;
	bool same(const Kit& o, bool withTrim = true) const {
		if (!inserts.same(o.inserts))
			return false;
		for (int i = 0; i < kPads; i++)
			if (!pad[i].same(o.pad[i]))
				return false;
		return !withTrim || std::fabs(trim - o.trim) <= 1e-6f;
	}
	bool empty() const {
		for (const Sound& s : pad)
			if (s.on)
				return false;
		return true;
	}
};
/// The pad of row `row` (0 = the lowest, as the Push counts) and column `col`.
constexpr int padOf(int row, int col) { return row * kCols + col; }
constexpr int rowOf(int pad) { return pad / kCols; }
constexpr int colOf(int pad) { return pad % kCols; }

/// The sequence: one lane a row of pads, sixteen steps; a step holds which pad
/// of its row plays (0 = none, 1..8 = the column + 1) and how hard.
struct Seq {
	int8_t cell[kRows][kStepsMax] = {};
	uint8_t vel[kRows][kStepsMax] = {};
	// (lot 0812F, glisse, G3) The trig condition of each step, FORET's list
	// (core/StepExtras.hpp: FILL, PRE, NEI, 1ST, A:B), 0 = always. Saved by
	// "cnd" lines of their own: a patch of before reads none.
	uint8_t cond[kRows][kStepsMax] = {};
	// (lot2012 recolte2) PROB and RATCH of each step, FORET's gestures (a step
	// held + encoder 4 / encoder 7): drop = 100 - PROB (0 = always, as before),
	// ratch = RATCH - 1 (0 = one hit, as before). Saved by "prb" / "rat" lines.
	uint8_t drop[kRows][kStepsMax] = {};
	uint8_t ratch[kRows][kStepsMax] = {};
	/// (lot2012 mesure2) The steps it turns on (1..kStepsMax): GEN writes a bar of the
	/// rack's meter (12 in 3/4 and 6/8, 24 in 12/8); 16 = as before. Saved by a "len"
	/// line only when it is not 16 (a patch of before reads 16).
	uint8_t len = 16;
	// (lot2012 restes3) MICRO of each step (1/240 of a step, +/- half a step: GRAINE's
	// unit, shown in 1/24 as FORET), and its locks: up to kStepLocks knobs of the pad
	// it plays (lockK() = the knob + 1, 0 = none; lockV() = the knob's value). Saved by
	// "mic" / "lck" lines: a patch of before reads none.
	int8_t micro[kRows][kStepsMax] = {};
	// (lot2012 epine64) The locks of a step: lockAt = 1 + its set in the pool (0 = none). A set
	// in use has K[0] != 0; a step cleared gives its set back (K zeroed).
	struct LockSet {
		uint8_t K[kStepLocks];  // the knob + 1, 0 = none; (29/12) past K_COUNT: the insert's (InsLock)
		float V[kStepLocks];    // the knob's value
	};
	uint8_t lockAt[kRows][kStepsMax] = {};
	LockSet lockPool[kLockPool] = {};
	int steps() const { return len < 1 ? 1 : (len > kStepsMax ? kStepsMax : len); }
	bool locked(int r, int s) const { return lockAt[r][s] != 0; }
	/// The knobs locked on step (r, s) (kStepLocks of them, 0 = none: all 0 when it has none).
	const uint8_t* lockK(int r, int s) const {
		static const uint8_t none[kStepLocks] = {};
		return lockAt[r][s] ? lockPool[lockAt[r][s] - 1].K : none;
	}
	float lockV(int r, int s, int i) const { return lockAt[r][s] ? lockPool[lockAt[r][s] - 1].V[i] : 0.f; }
	void setLockV(int r, int s, int i, float v) {
		if (lockAt[r][s])
			lockPool[lockAt[r][s] - 1].V[i] = v;
	}
	/// A set of the pool for step (r, s) (its own if it has one); -1 = the pool is full.
	int lockSet(int r, int s) {
		if (lockAt[r][s])
			return lockAt[r][s] - 1;
		for (int i = 0; i < kLockPool; i++)
			if (!lockPool[i].K[0]) {
				lockAt[r][s] = static_cast<uint8_t>(i + 1);
				return i;
			}
		return -1;
	}
	/// The place of knob `k`'s lock on step (r, s): its own, else a free one taking
	/// `init`, else the oldest goes (the others move up). -1: the pool is full (no lock).
	int lockSlot(int r, int s, int k, float init) {
		const int set = lockSet(r, s);
		if (set < 0)
			return -1;
		uint8_t* K = lockPool[set].K;
		float* V = lockPool[set].V;
		int i = 0;
		for (; i < kStepLocks && K[i]; i++)
			if (K[i] == k + 1)
				return i;
		if (i == kStepLocks) {
			for (int j = 1; j < kStepLocks; j++) {
				K[j - 1] = K[j];
				V[j - 1] = V[j];
			}
			i = kStepLocks - 1;
		}
		K[i] = static_cast<uint8_t>(k + 1);
		V[i] = init;
		return i;
	}
	/// A step written anew (or cleared): no MICRO, no lock.
	void clearExtras(int r, int s) {
		micro[r][s] = 0;
		if (lockAt[r][s]) {
			LockSet& L = lockPool[lockAt[r][s] - 1];
			std::memset(L.K, 0, sizeof(L.K));
			std::memset(L.V, 0, sizeof(L.V));
			lockAt[r][s] = 0;
		}
	}
	/// (ergo) The locks of step (r, s) but the pitch's and the level's (INIT of its pad); (29/12) the insert's stay.
	void dryLocks(int r, int s) {
		if (!lockAt[r][s])
			return;
		LockSet& L = lockPool[lockAt[r][s] - 1];
		int n = 0;
		for (int i = 0; i < kStepLocks && L.K[i]; i++)
			if (L.K[i] == K_PITCH + 1 || L.K[i] == K_LEVEL + 1 || L.K[i] > K_COUNT) {
				L.K[n] = L.K[i];
				L.V[n++] = L.V[i];
			}
		for (int i = n; i < kStepLocks; i++) {
			L.K[i] = 0;
			L.V[i] = 0.f;
		}
		if (!n)
			lockAt[r][s] = 0;
	}
	/// (lot2012 epine64) Emptied, 16 steps (as Seq()), without a temporary on the stack (the
	/// audio thread's GEN).
	void clear() {
		std::memset(cell, 0, sizeof(cell));
		std::memset(vel, 0, sizeof(vel));
		std::memset(cond, 0, sizeof(cond));
		std::memset(drop, 0, sizeof(drop));
		std::memset(ratch, 0, sizeof(ratch));
		std::memset(micro, 0, sizeof(micro));
		std::memset(lockAt, 0, sizeof(lockAt));
		std::memset(lockPool, 0, sizeof(lockPool));
		len = 16;
	}
	/// (lot2012 epine64) Step `from` of row `r` of `src` written on step `to` of row `r` here
	/// (all it carries; its locks in a set of their own). `src` may be this sequence. False:
	/// the pool was full, the step's locks are left out.
	bool copyStep(int r, int to, const Seq& src, int from) {
		LockSet keep = {};
		const bool hadLocks = src.lockAt[r][from] != 0;
		if (hadLocks)
			keep = src.lockPool[src.lockAt[r][from] - 1];
		const int8_t c = src.cell[r][from], m = src.micro[r][from];
		const uint8_t v = src.vel[r][from], cd = src.cond[r][from], dr = src.drop[r][from], ra = src.ratch[r][from];
		clearExtras(r, to);
		cell[r][to] = c;
		vel[r][to] = v;
		cond[r][to] = cd;
		drop[r][to] = dr;
		ratch[r][to] = ra;
		micro[r][to] = m;
		if (!hadLocks)
			return true;
		const int set = lockSet(r, to);
		if (set < 0)
			return false;
		lockPool[set] = keep;
		return true;
	}
	bool empty() const {
		for (int r = 0; r < kRows; r++)
			for (int s = 0; s < kStepsMax; s++)
				if (cell[r][s])
					return false;
		return true;
	}
	bool same(const Seq& o) const {
		return len == o.len && std::memcmp(cell, o.cell, sizeof(cell)) == 0 && std::memcmp(vel, o.vel, sizeof(vel)) == 0 && std::memcmp(cond, o.cond, sizeof(cond)) == 0
		       && std::memcmp(drop, o.drop, sizeof(drop)) == 0 && std::memcmp(ratch, o.ratch, sizeof(ratch)) == 0
		       && std::memcmp(micro, o.micro, sizeof(micro)) == 0 && sameLocks(o);  // (lot2012 restes3)
	}
	/// (lot2012 epine64) The locks of every step alike (wherever their sets lie in the pools).
	bool sameLocks(const Seq& o) const {
		for (int r = 0; r < kRows; r++)
			for (int s = 0; s < kStepsMax; s++) {
				if (!lockAt[r][s] && !o.lockAt[r][s])
					continue;
				const uint8_t *a = lockK(r, s), *b = o.lockK(r, s);
				for (int i = 0; i < kStepLocks; i++)
					if (a[i] != b[i] || (a[i] && lockV(r, s, i) != o.lockV(r, s, i)))
						return false;
			}
		return true;
	}
};

// --- the machine (Rack params) -----------------------------------------------------------------
enum Quant { Q_OFF, Q_16, Q_8, Q_4, Q_BAR, Q_COUNT };
constexpr const char* kQuantSteps = "OFF|1/16|1/8|1/4|BAR";
constexpr int kQuantTicks[Q_COUNT] = {0, 6, 12, 24, 96};
enum EchoTime { ET_16, ET_8, ET_8D, ET_4, ET_4D, ET_2, ET_COUNT };
constexpr const char* kEchoSteps = "1/16|1/8|1/8D|1/4|1/4D|1/2";
constexpr float kEchoBeats[ET_COUNT] = {0.25f, 0.5f, 0.75f, 1.f, 1.5f, 2.f};
enum GenTarget { GT_SOUNDS, GT_SEQ, GT_ALL, GT_COUNT };
constexpr const char* kGenTargetSteps = "SOUNDS|SEQ|ALL";

/// (lot 16) The machine's space: ORIG the one of before, then Halls.hpp's.
enum SpaceKind { SPK_ORIG, SPK_ROOM, SPK_PLATE, SPK_HALL, SPK_CAVE, SPK_BLOOM, SPK_COUNT };
constexpr const char* kSpaceSteps = "ORIG|ROOM|PLATE|HALL|CAVE|BLOOM";
/// (lot 16) What GEN draws together: every pad on its own; each row one sound and its answers; the
/// whole kit of one matter, two sources a row.
enum Series { SER_FREE, SER_ROWS, SER_KIT, SER_COUNT };
constexpr const char* kSeriesSteps = "FREE|ROWS|KIT";

enum Param {
	// + GLOBAL: offsets on every pad (MOD and LIVE reach them)
	P_GPITCH, P_GSWEEP, P_GLENGTH, P_GSPACE, P_GDRIVE, P_GTONE, P_GSPREAD, P_GLEVEL,
	// the sequence and the play
	P_QUANT, P_SEQ, P_MUTES,
	// the space (FX 1/2)
	P_SIZE, P_DECAY, P_DAMP, P_WIDTH, P_ECHO, P_ETIME, P_EFB,
	// SORTIE
	P_LEVEL, P_CHOKE, P_VELTONE, P_PRESS,
	// ENVOIS: Core's buses
	P_SENDA, P_SENDB, P_SENDC, P_SENDD,
	// MOD: ENERGY and what it moves
	P_ENERGY, P_NRG_SEQ, P_NRG_SPACE,
	// MACHINE
	P_MUTAMT, P_GENTARGET,
	P_DUCK, P_DUCKREL,  // (corrlis) under the kick: at the end, the texts and Rack's ids of before stay
	P_SPACE, P_LIFE, P_SERIES,  // (lot 16) the space's kind; what GEN gives the sounds: lines, movers, effects; how they go together
	P_COUNT
};

struct ParamDef {
	char name[32];      // the Rack param's name
	char shortName[9];  // eight characters at most, over its encoder
	float min, max, def;
	Unit unit;
	const char* steps;  // U_SWITCH: the positions, '|' between them
};

inline const ParamDef& param(int id) {
	struct Table {
		ParamDef d[P_COUNT];
		Table() {
			auto set = [this](int i, const char* name, const char* sh, float lo, float hi, float def, Unit u, const char* steps = nullptr) {
				ParamDef& p = d[i];
				std::snprintf(p.name, sizeof(p.name), "%s", name);
				std::snprintf(p.shortName, sizeof(p.shortName), "%s", sh);
				p.min = lo;
				p.max = hi;
				p.def = def;
				p.unit = u;
				p.steps = steps;
			};
			set(P_GPITCH, "Every pad: pitch", "Pitch", -24.f, 24.f, 0.f, U_ST);
			set(P_GSWEEP, "Every pad: sweep", "Sweep", -1.f, 1.f, 0.f, U_BIP);
			set(P_GLENGTH, "Every pad: length", "Length", -1.f, 1.f, 0.f, U_BIP);
			set(P_GSPACE, "Every pad: space", "Space", -1.f, 1.f, 0.f, U_BIP);
			set(P_GDRIVE, "Every pad: drive", "Drive", -1.f, 1.f, 0.f, U_BIP);
			set(P_GTONE, "Every pad: tone", "Tone", -1.f, 1.f, 0.f, U_BIP);
			set(P_GSPREAD, "Every pad: spread", "Spread", -1.f, 1.f, 0.f, U_BIP);
			set(P_GLEVEL, "Every pad: level", "Level", -1.f, 1.f, 0.f, U_BIP);
			set(P_QUANT, "Quantize the taps", "Quant", 0.f, Q_COUNT - 1, Q_OFF, U_SWITCH, kQuantSteps);
			set(P_SEQ, "Sequence", "Seq", 0.f, 1.f, 1.f, U_SWITCH, "OFF|ON");
			set(P_MUTES, "Rows muted in the sequence", "Mutes", 0.f, 255.f, 0.f, U_BITS);
			set(P_SIZE, "Space: size", "Size", 0.f, 1.f, 0.55f, U_PCT);
			set(P_DECAY, "Space: decay", "Decay", 0.f, 1.f, 0.5f, U_PCT);
			set(P_DAMP, "Space: damping", "Damp", 0.f, 1.f, 0.35f, U_PCT);
			set(P_WIDTH, "Space: width", "Width", 0.f, 1.f, 0.8f, U_PCT);
			set(P_ECHO, "Echo (in the space)", core::words::kOwnEcho, 0.f, 1.f, 0.35f, U_PCT);
			set(P_ETIME, "Echo time", core::words::kEchoTim, 0.f, ET_COUNT - 1, ET_8D, U_SWITCH, kEchoSteps);
			set(P_EFB, "Echo feedback", core::words::kEchoFbk, 0.f, 0.95f, 0.45f, U_PCT);
			set(P_LEVEL, "Master level", "Master", 0.f, 1.f, 0.7f, U_PCT);
			set(P_CHOKE, "Row choke (a hit cuts its row)", "Choke", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON");
			set(P_VELTONE, "Velocity > tone", "Vel>Ton", 0.f, 1.f, 0.4f, U_PCT);
			set(P_PRESS, "Pressure depth", "Press", 0.f, 1.f, 0.6f, U_PCT);
			set(P_SENDA, "Send A (Core's bus A)", core::words::kReverb, 0.f, 1.f, 0.f, U_PCT);
			set(P_SENDB, "Send B (Core's bus B)", core::words::kEcho, 0.f, 1.f, 0.f, U_PCT);
			set(P_SENDC, "Send C (Core's bus C)", core::words::kGrains, 0.f, 1.f, 0.f, U_PCT);
			set(P_SENDD, "Send D (Core's bus D)", core::words::kShimmer, 0.f, 1.f, 0.f, U_PCT);
			set(P_ENERGY, "Energy (the strip)", "Energy", 0.f, 1.f, 0.5f, U_PCT);
			set(P_NRG_SEQ, "Energy > sequence", "Nrg>Seq", 0.f, 1.f, 0.8f, U_PCT);
			set(P_NRG_SPACE, "Energy > space", "Nrg>Spc", 0.f, 1.f, 0.5f, U_PCT);
			set(P_MUTAMT, "Mutate amount", "Mutate", 0.f, 1.f, 0.3f, U_PCT);
			set(P_GENTARGET, "GEN writes", "Target", 0.f, GT_COUNT - 1, GT_SOUNDS, U_SWITCH, kGenTargetSteps);
			set(P_DUCK, "Duck under the kick: depth", "Depth", 0.f, 1.f, 0.f, U_PCT);
			set(P_SPACE, "Space: its kind", "Space", 0.f, SPK_COUNT - 1, SPK_ORIG, U_SWITCH, kSpaceSteps);
			set(P_LIFE, "GEN: lines, movers, effects", "Life", 0.f, 1.f, 0.f, U_PCT);
			set(P_SERIES, "GEN: how the sounds go together", "Series", 0.f, SER_COUNT - 1, SER_FREE, U_SWITCH, kSeriesSteps);
			set(P_DUCKREL, "Duck: release", "Release", 0.f, 1.f, core::kDuckUnderRelease, U_SEC);
		}
	};
	static const Table t;
	return t.d[id < 0 ? 0 : (id >= P_COUNT ? P_COUNT - 1 : id)];
}

inline bool stepped(int id) {
	const ParamDef& d = param(id);
	return d.unit == U_SWITCH || d.unit == U_INT || d.unit == U_BITS;
}
inline float clampParam(int id, float v) {
	const ParamDef& d = param(id);
	if (!std::isfinite(v))
		v = d.def;
	if (stepped(id))
		v = std::round(v);
	return v < d.min ? d.min : (v > d.max ? d.max : v);
}
/// The key of a control (the patch's "live", MOD's targets, the editor, the bank).
inline void controlKey(int id, char* out, size_t size) {
	static const char* const keys[P_COUNT] = {"G_PITCH", "G_SWEEP", "G_LENGTH", "G_SPACE", "G_DRIVE", "G_TONE", "G_SPREAD", "G_LEVEL",
	                                          "QUANT", "SEQ", "MUTES", "SIZE", "DECAY", "DAMP", "WIDTH", "ECHO", "ETIME", "EFB",
	                                          "LEVEL", "CHOKE", "VELTONE", "PRESS", "SENDA", "SENDB", "SENDC", "SENDD",
	                                          "ENERGY", "NRG_SEQ", "NRG_SPACE", "MUTAMT", "GENTARGET", "DUCK", "DUCKREL", "SPACEKIND", "LIFE", "SERIES"};
	if (id >= 0 && id < P_COUNT)
		std::snprintf(out, size, "%s", keys[id]);
	else if (size)
		out[0] = 0;
}
inline void valueText(int id, float v, char* out, size_t size) {
	const ParamDef& d = param(id);
	int n = static_cast<int>(std::lround(v));
	switch (d.unit) {
		case U_PCT: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_BIP: std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_ST: std::snprintf(out, size, "%+.1fst", static_cast<double>(v)); break;
		case U_SEC: std::snprintf(out, size, "%dms", static_cast<int>(std::lround(core::duckUnderSeconds(v) * 1000.f))); break;  // (corrlis) the duck's release
		case U_BITS: {
			char b[kRows + 1];
			for (int r = 0; r < kRows; r++)
				b[r] = (n >> (kRows - 1 - r)) & 1 ? 'm' : '.';  // row 8 first, as on the pads from the top
			b[kRows] = 0;
			std::snprintf(out, size, "%s", b);
			break;
		}
		case U_SWITCH: {
			char buf[24];
			if (d.steps && core::deviceStepName(d.steps, n - static_cast<int>(d.min), buf, sizeof(buf)))
				std::snprintf(out, size, "%s", buf);
			else
				std::snprintf(out, size, "%d", n);
			break;
		}
		default: std::snprintf(out, size, "%d", n); break;
	}
}

struct Settings {
	float v[P_COUNT];
	Settings() { defaults(); }
	void defaults() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = param(i).def;
	}
	int step(int id) const { return static_cast<int>(std::lround(v[id])); }
	bool on(int id) const { return v[id] > 0.5f; }
};

/// A pattern: the machine's controls, the 64 sounds and the sequence.
template <class K> struct SceneData {
	bool used = false;
	char name[9] = {};
	float v[P_COUNT] = {};
	K kit;
	Seq seq;
	core::InsertState ins;  // (29/12) the effects of the whole machine: none in a patch of before
};

using Scene = SceneData<Kit>;

}  // namespace epine
