#pragma once
// BRUME's GEN and MUTATE (2026-11-03). Pure C++17, no Rack header, nothing
// allocated: the surface (PushBrume.hpp) calls them on the audio thread, the
// tests and a GEN of the whole rack (Session) the same way.
//
// GEN writes a whole atmosphere in a style of the owner's music: which layers
// play, the engine of each from the column's own list and one of its sounds
// (Sounds.hpp), the harmony on the field (Field.hpp: rows in Core's key and
// mood, or partials in just intonation when the atmosphere's Tuning says so:
// GEN keeps the Tuning it finds), the swell and the release, the sends, the
// modulators, the space; and, when asked, the voyage: two to four steps on
// that atmosphere, their lengths, and locks on the steps after the first
// (the tone opening, a layer coming forward, the space growing): a journey
// inside one atmosphere.
//
// MUTATE varies an anchor (the material as it was before the first MUTATE):
// slow and gentle, each control moved by at most `amount` times its own
// small distance, never from the previous variation. Its kinds: HARMONY (the
// old New: a new chord for the selected layer), LAYERS (the sound of the
// layers nearby: timbre, tone, their engines' colour, a detune; at large
// amounts another sound of the same engine), VOYAGE (the lengths of the steps
// and their locks), MOTION (the modulators), SPACE (the reverb, the echo, the
// sends); ALL = a little of each (the harmony moving one note at most).
#include "Atmos.hpp"
#include "../../core/Liberty.hpp"  // (lot 1212 styles) LIBERTE
#include "BrumeEngine.hpp"
#include "Sounds.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace brume {
namespace gen {

// (v2 FRICHE) FRICHE's eight after BRUME's (a BRUME offers the first eight,
// a FRICHE the last: genSet.style holds the number, as saved).
// (2026-11-23, v2 styles melo) A second page for each: BRUME's eight more
// (the chill, the psy, the free party in the scale) then FRICHE's eight more
// (the free party, the hard ones, the psy and the chill in the dark), after
// the sixteen of before (their numbers stay: a patch reads the same style).
// Each machine shows its sixteen in order (styleOf(): its first page, then
// its second); Shift + New + the arrows turn the page.
enum Style { ST_DEEP, ST_FOREST, ST_SHIMMER, ST_DUB, ST_DARK, ST_DAWN, ST_CHOIR, ST_RISE,
             ST_INDUS, ST_TEKNO, ST_HARD, ST_DARKPSY, ST_HITECH, ST_GOA, ST_VOID, ST_FACTORY,
             // (v2 styles melo) BRUME's second page
             ST_PSYCHILL, ST_AMBIENT, ST_DOWNTEMPO, ST_BGOA, ST_FULLON, ST_TRIBE, ST_BDARKPSY, ST_BHITECH,
             // (v2 styles melo) FRICHE's second page
             ST_FTRIBE, ST_HARDTEK, ST_HARDCORE, ST_FFULLON, ST_FFOREST, ST_FPSYCHILL, ST_FAMBIENT, ST_FDOWNTEMPO,
             // (v4 balayage, 2026-11-23) BRUME's third page: the hard ones, beds and drones
             ST_BTEKNO, ST_BHARDTEK, ST_BHRDTECHN, ST_BHARDCORE,
             // (lot 0812F gensons) and the rack's acid of the free party, at the end of the third page
             ST_BMENTAL, ST_BACIDCORE,
             // (lot 1212 styles) and the rack's TECHNO, and FREE (no frame), at the end of the third page
             ST_BTECHNO, ST_BFREE,
             // (corr2 melodie, M15) and the rack's HOUSE (contract 8: named as the genre), a fourth page
             ST_BHOUSE,
             // (lot2012 liane) the jazzy and the classical (ANALYSE_FINALE3, BRUME manque 4), on the fourth page
             ST_BJAZZ, ST_BORCH, ST_COUNT };
constexpr int kBrumeStyles = 8;  // a page
constexpr int kMachineStyles = 16;  // (v2 styles melo) FRICHE's, two pages (BRUME: machineStyles())
constexpr int kBrumeMachineStyles = 27;  // (lot2012 liane) + JAZZ, ORCHESTR (page 4)  // (corr2 melodie, M15) + HOUSE (page 4);  // (lot 1212 styles) + TECHNO FREE: the third page full;  // (v4 balayage) BRUME's: two pages and four on the third ((lot 0812F gensons) six: was 20)
constexpr int ST_FRICHE0 = ST_INDUS;
constexpr int ST_BRUME2 = ST_PSYCHILL, ST_FRICHE2 = ST_FTRIBE;  // (v2 styles melo) the second pages
constexpr int ST_BRUME3 = ST_BTEKNO;  // (v4 balayage) BRUME's third page
/// (v4 balayage) How many styles the machine shows (BRUME 20, FRICHE 16).
constexpr int machineStyles(bool friche) { return friche ? kMachineStyles : kBrumeMachineStyles; }
constexpr bool isFricheStyle(int s) { return (s >= ST_FRICHE0 && s < ST_BRUME2) || (s >= ST_FRICHE2 && s < ST_BRUME3); }
/// (v2 styles melo) Style `i` (0..15; BRUME 0..19) of a BRUME or a FRICHE, in the order of its pads.
constexpr int styleOf(bool friche, int i) {
	return i < 0 ? styleOf(friche, 0)
	       : i < kBrumeStyles ? (friche ? ST_FRICHE0 : 0) + i
	       : i < kMachineStyles ? (friche ? ST_FRICHE2 : ST_BRUME2) + i - kBrumeStyles
	       : i < machineStyles(friche) ? ST_BRUME3 + i - kMachineStyles
	                                   : styleOf(friche, machineStyles(friche) - 1);
}
/// Its place among the styles of its machine (0..15; BRUME's third page 16..19).
constexpr int styleIndex(int s) {
	return s < ST_FRICHE0 ? s : s < ST_BRUME2 ? s - ST_FRICHE0 : s < ST_FRICHE2 ? s - ST_BRUME2 + kBrumeStyles : s < ST_BRUME3 ? s - ST_FRICHE2 + kBrumeStyles : s - ST_BRUME3 + kMachineStyles;
}
/// (v4 balayage) FRICHE's own of BRUME's hard ones (a FRICHE handed one: its
/// TEKNO, HARDTEK, HARD, HARDCORE); any other style as it is.
constexpr int fricheTwin(int s) {
	return s == ST_BTEKNO ? ST_TEKNO : s == ST_BHARDTEK ? ST_HARDTEK : s == ST_BHRDTECHN ? ST_HARD : s == ST_BHARDCORE ? ST_HARDCORE
	       : s == ST_BMENTAL ? ST_HARDTEK : s == ST_BACIDCORE ? ST_HARDCORE  // (lot 0812F gensons)
	       : s == ST_BTECHNO ? ST_TEKNO : s == ST_BFREE ? ST_VOID  // (lot 1212 styles)
	       : s == ST_BHOUSE || s == ST_BJAZZ || s == ST_BORCH ? ST_FAMBIENT : s;  // (lot2012 liane) JAZZ, ORCHESTR too  // (corr2 melodie, M15) U33: a soft drone, not TEKNO
}
/// FRICHE's pulse of style `s` (0..15: its first page, then its second).
constexpr int fricheIndex(int s) { return styleIndex(s); }
inline const char* styleName(int s) {
	static const char* const n[ST_COUNT] = {"DEEP", "FOREST", "SHIMMER", "DUB", "DARK", "DAWN", "CHOIR", "RISE",
	                                        "INDUS", "TEKNO", "HARD", "DARKPSY", "HITECH", "GOA", "VOID", "FACTORY",
	                                        "PSYCHILL", "AMBIENT", "DOWNTMPO", "GOA", "FULL-ON", "TRIBE", "DARKPSY", "HI-TECH",
	                                        "TRIBE", "HARDTEK", "HARDCORE", "FULL-ON", "FOREST", "PSYCHILL", "AMBIENT", "DOWNTMPO",
	                                        "TEKNO", "HARDTEK", "HRDTECHN", "HARDCORE", "MENTAL", "ACIDCORE", "TECHNO", "FREE",
	                                        "HOUSE", "JAZZ", "ORCHESTR"};  // (corr2 melodie, M15) (lot2012 liane)
	return n[s >= 0 && s < ST_COUNT ? s : 0];
}
/// (v2 styles melo) BRUME's styles of the free party and the dark psy: a hard
/// drive (the insert CLIP) on the deepest layer. (v4 balayage) And its third
/// page, the hard ones.
constexpr bool brumeHard(int s) { return s == ST_TRIBE || s == ST_BDARKPSY || (s >= ST_BRUME3 && s < ST_COUNT && s != ST_BFREE && s != ST_BHOUSE && s != ST_BJAZZ && s != ST_BORCH); }  // (lot 1212 styles) FREE not; (corr2 melodie, M15) HOUSE not
/// The kinds of MUTATE: Shift + New + a pad of row 2, left to right (ALL is New alone).
enum Kind { MK_ALL = -1, MK_HARMONY = 0, MK_LAYERS, MK_VOYAGE, MK_MOTION, MK_SPACE, MK_COUNT };
inline const char* kindName(int k) {
	static const char* const n[MK_COUNT] = {"HARMONY", "LAYERS", "VOYAGE", "MOTION", "SPACE"};
	return k >= 0 && k < MK_COUNT ? n[k] : "ALL";
}

/// (ultime) What GEN and MUTATE touch (PAS 2/5 GEN, encoder 7): NOTES = the
/// harmony (which layers sound, their chords, their octaves), SOUND = the
/// layers' sound and the space (the notes, the motion and the voyage stay),
/// ALL = everything (what they always did).
enum Target { TG_NOTES, TG_SOUND, TG_ALL, TG_COUNT };
inline const char* targetName(int t) {
	static const char* const n[TG_COUNT] = {"NOTES", "SOUND", "ALL"};
	return n[t >= 0 && t < TG_COUNT ? t : TG_ALL];
}

inline uint32_t hash32(uint32_t x) {
	x ^= x >> 16;
	x *= 0x7FEB352Du;
	x ^= x >> 15;
	x *= 0x846CA68Bu;
	x ^= x >> 16;
	return x;
}
struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed) : s(hash32(seed) | 1u) {}
	float uni() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return (s >> 8) * (1.f / 16777216.f);
	}
	float range(float a, float b) { return a + (b - a) * uni(); }
	float around(float c, float d) { return c + d * (2.f * uni() - 1.f); }
	bool chance(float p) { return uni() < p; }
	int below(int n) { return n <= 1 ? 0 : static_cast<int>(uni() * n) % n; }
};

/// What GEN writes and MUTATE varies: an atmosphere (its params hold the
/// voyage's lengths and steps too) and the locks of the voyage.
struct Material {
	Atmos a;
	VoyLock locks[kVoyageSteps][kVoyLocks];
	bool level = false;  // (lot 27) the sounds drawn come with their level (Engine::Fin::life)
};

inline float clampTo(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// --- the styles ------------------------------------------------------------------------
constexpr uint8_t kNo = K_COUNT;
struct Recipe {
	int layersMin, layersMax;
	float chance[kLayers];       // how likely each column plays
	uint8_t kinds[kLayers][2];   // its engines (kNo = none), the first more likely
	float rowW[kRows];           // the rows of the field, in scale mode
	float partW[kRows];          // in partials (just intonation): partials 1 to 8
	int bassOct;                 // the deepest layer's OCTAVE
	int upOct;                   // the strings' and the resonators' OCTAVE (+1: high)
	float level, timbre, tone, toneSpread, swell, release, send, move;
	float rateLo, rateHi, depth;
	int shapes;                  // the modulators' shapes (bits of Shape)
	int targets[3];              // their targets, one of three (bits of Target)
	float revDecay, shimmer, revReturn, echoTime, echoFb, echoRet;
	int revProg;
	int voyMin, voyMax;          // steps of the voyage
	int barsLo, barsHi;          // their length: 2^n bars
	int sound[K_COUNT];          // the sound each engine prefers (-1 any)
};
constexpr int B(int t) { return 1 << t; }

inline const Recipe& recipe(int s) {
	using namespace std;
	static const Recipe r[ST_COUNT] = {
		// DEEP: a warm low bed, few layers, long swells, slow drift.
		{2, 4, {1.f, .6f, .35f, .7f, .3f, .3f, .3f, .5f},
		 {{K_MANGROVE, K_EASEL}, {K_SOLINA, kNo}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .8f, .35f, .45f, .05f, .2f, .05f}, {1.f, .9f, .8f, .7f, .3f, .4f, .05f, .3f},
		 0, 0, .55f, .45f, .55f, .1f, .72f, .75f, .32f, .4f, .25f, .42f, .5f, B(S_DRIFT) | B(S_SINE),
		 {B(T_LEVEL) | B(T_TIMBRE), B(T_TONE), B(T_TIMBRE) | B(T_POSITION)},
		 .76f, .05f, .6f, .35f, .3f, .15f, 2, 2, 3, 4, 5,
		 {3, 1, 1, 1, 1, 0, 0, 0, 0}},
		// FOREST: night in the forest, bowed and breathing, noise singing, an echo.
		{3, 5, {.8f, .3f, .3f, .6f, .4f, .7f, .9f, .4f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, K_PS3100}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .6f, .3f, .5f, .35f, .2f, .3f}, {1.f, .8f, .7f, .5f, .3f, .4f, .45f, .3f},
		 0, 0, .5f, .45f, .5f, .14f, .62f, .72f, .4f, .5f, .38f, .5f, .55f, B(S_DRIFT) | B(S_TRIANGLE),
		 {B(T_TIMBRE) | B(T_LEVEL), B(T_POSITION), B(T_TONE) | B(T_PAN)},
		 .7f, .0f, .6f, .4f, .48f, .3f, 3, 3, 4, 4, 5,
		 {0, -1, 1, 1, 1, 0, 0, 0, 1}},
		// SHIMMER: high and bright, the grains, an endless shimmering space.
		{3, 4, {.5f, .9f, .6f, .3f, .8f, .2f, .4f, .3f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, K_PS3100}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {.6f, .7f, 1.f, .8f, .8f, .2f, .7f, .6f}, {.6f, 1.f, .8f, 1.f, .6f, .8f, .1f, .9f},
		 0, 1, .45f, .55f, .8f, .08f, .75f, .8f, .7f, .5f, .35f, .5f, .55f, B(S_DRIFT) | B(S_SINE),
		 {B(T_POSITION) | B(T_PAN), B(T_TONE), B(T_LEVEL) | B(T_TIMBRE)},
		 .97f, .55f, .7f, .3f, .3f, .15f, 4, 3, 4, 4, 5,
		 {2, 1, 0, 0, 0, 0, 0, 2, 0}},
		// DUB: chords in a tape echo, space and pan, a tape loop of the whole.
		{3, 4, {.7f, .8f, .5f, .3f, .3f, .2f, .4f, .8f},
		 {{K_MANGROVE, kNo}, {K_PS3100, K_SOLINA}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .8f, .5f, .8f, .4f, .3f, .2f, .2f}, {1.f, .8f, .8f, .5f, .6f, .5f, .1f, .2f},
		 0, 0, .5f, .5f, .62f, .1f, .5f, .6f, .45f, .45f, .45f, .58f, .5f, B(S_TRIANGLE) | B(S_SINE),
		 {B(T_PAN), B(T_SEND) | B(T_TONE), B(T_LEVEL)},
		 .6f, .05f, .5f, .28f, .62f, .5f, 0, 2, 3, 3, 4,
		 {0, 0, 0, 2, 0, 0, 0, 0, 1}},
		// DARK: an octave down, closed tones, the seventh and the ninth, long.
		{3, 4, {1.f, .2f, .3f, .8f, .3f, .4f, .5f, .6f},
		 {{K_MANGROVE, K_EASEL}, {K_SOLINA, kNo}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .8f, .4f, .2f, .3f, .55f, .1f, .45f}, {1.f, .8f, .6f, .3f, .2f, .3f, .7f, .2f},
		 -1, 0, .58f, .4f, .42f, .1f, .8f, .85f, .32f, .4f, .2f, .35f, .5f, B(S_DRIFT) | B(S_SINE),
		 {B(T_TIMBRE) | B(T_LEVEL), B(T_TONE), B(T_PITCH)},
		 .84f, .0f, .58f, .4f, .35f, .18f, 0, 2, 3, 4, 5,
		 {3, 2, 1, 3, 1, 3, 1, 0, 2}},
		// DAWN: a warm chillout morning, strings and resonators, fifths and tenths.
		{3, 5, {.6f, .9f, .6f, .2f, .6f, .2f, .4f, .4f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, kNo}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .8f, .7f, .6f, .1f, .3f, .2f}, {1.f, .9f, .9f, .7f, .6f, .6f, .05f, .3f},
		 0, 0, .5f, .5f, .72f, .1f, .58f, .64f, .42f, .42f, .4f, .55f, .5f, B(S_DRIFT) | B(S_TRIANGLE),
		 {B(T_TONE), B(T_LEVEL) | B(T_TIMBRE), B(T_POSITION) | B(T_PAN)},
		 .66f, .15f, .6f, .3f, .4f, .28f, 2, 3, 4, 4, 5,
		 {0, 0, 0, 0, 0, 0, 0, 1, 0}},
		// CHOIR: voices: the resonators' choir, the noise singing, open voicings, a large hall.
		{3, 4, {.5f, .6f, .9f, .3f, .3f, .4f, .7f, .2f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, kNo}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .9f, .6f, .7f, .1f, .5f, .2f}, {1.f, 1.f, .9f, .8f, .7f, .8f, .2f, .5f},
		 0, 0, .5f, .5f, .66f, .08f, .72f, .78f, .5f, .4f, .3f, .45f, .5f, B(S_DRIFT) | B(S_SINE),
		 {B(T_LEVEL), B(T_TONE) | B(T_TIMBRE), B(T_POSITION)},
		 .82f, .25f, .62f, .3f, .3f, .12f, 2, 3, 4, 4, 5,
		 {0, 0, 0, 1, 1, 0, 0, 1, 0}},
		// RISE: the bed of a psytrance breakdown: bright, moving, faster.
		{3, 5, {.7f, .9f, .5f, .3f, .5f, .3f, .7f, .3f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, kNo}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .9f, .6f, .6f, .35f, .5f, .2f}, {1.f, 1.f, .9f, .8f, .6f, .7f, .2f, .5f},
		 0, 0, .52f, .6f, .82f, .08f, .42f, .5f, .45f, .65f, .62f, .72f, .55f, B(S_TRIANGLE) | B(S_SINE) | B(S_RAMP),
		 {B(T_TIMBRE), B(T_TONE) | B(T_PAN), B(T_TONE)},
		 .66f, .3f, .6f, .35f, .35f, .4f, 2, 2, 3, 3, 4,
		 {2, 2, 3, 0, 0, 0, 0, 0, 0}},
		// --- (v2 FRICHE) FRICHE's styles: the industrial engines, a pulse of their own (Friche.hpp genPulse) ---
		// INDUS: the factory under the kick: the tail rolling, the sheets struck, the mains, a larsen.
		{3, 5, {1.f, .7f, .8f, .6f, .3f, .5f, .3f, .3f},
		 {{K_RUMBLE, K_SUBHARM}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, K_SPECTRAL}, {K_FEEDBACK, kNo}, {K_SHEPARD, K_STORM}, {K_LYRA, kNo}},
		 {1.f, .7f, .8f, .1f, .4f, .35f, .3f, .25f}, {1.f, .8f, .7f, .3f, .5f, .6f, .7f, .3f},
		 -1, 0, .55f, .5f, .6f, .12f, .3f, .45f, .3f, .35f, .3f, .5f, .45f, B(S_TRIANGLE) | B(S_RAMP),
		 {B(T_TONE), B(T_TIMBRE) | B(T_LEVEL), B(T_POSITION)},
		 .7f, .0f, .55f, .3f, .35f, .15f, 3, 2, 3, 3, 4,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 2, 0, 1, 0, 1, 0, 0, 0}},
		// TEKNO: tribe / tekno / hardtek: the rolling bass up front, the subs, the dirt, little space.
		{3, 4, {1.f, .9f, .5f, .4f, .2f, .5f, .3f, .3f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, K_SUBHARM}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SHEPARD, kNo}, {K_LYRA, K_FEEDBACK}},
		 {1.f, .6f, .9f, .05f, .3f, .4f, .2f, .15f}, {1.f, .9f, .6f, .2f, .4f, .5f, .6f, .2f},
		 -1, 0, .6f, .55f, .65f, .1f, .2f, .35f, .2f, .3f, .4f, .6f, .4f, B(S_SAW) | B(S_TRIANGLE),
		 {B(T_TONE), B(T_TIMBRE), B(T_LEVEL)},
		 .55f, .0f, .45f, .25f, .3f, .1f, 6, 2, 3, 2, 3,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3, 2, 1, 0, 3, 0, 1, 0, 0}},
		// HARD: hard techno / hardcore: crushed, dense, the larsen and the girders.
		{3, 5, {1.f, .8f, .7f, .5f, .2f, .7f, .3f, .4f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SHEPARD, kNo}, {K_LYRA, kNo}},
		 {1.f, .5f, .9f, .05f, .3f, .5f, .3f, .3f}, {1.f, .9f, .6f, .2f, .4f, .6f, .6f, .3f},
		 -1, 0, .6f, .6f, .7f, .1f, .15f, .3f, .25f, .35f, .5f, .7f, .45f, B(S_SAW) | B(S_RAMP),
		 {B(T_TONE), B(T_TIMBRE) | B(T_LEVEL), B(T_TONE)},
		 .6f, .0f, .45f, .2f, .35f, .12f, 4, 2, 3, 2, 3,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 2, 2, 3, 3, 3, 1, 1, -1, 0}},
		// DARKPSY: dark / forest psy at night: the subs and the larsen, the Lyra howling, a storm far off.
		{3, 5, {.9f, .8f, .6f, .3f, .4f, .6f, .5f, .6f},
		 {{K_RUMBLE, K_SUBHARM}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, K_SPECTRAL}, {K_FEEDBACK, kNo}, {K_SHEPARD, K_STORM}, {K_LYRA, kNo}},
		 {1.f, .6f, .7f, .1f, .5f, .45f, .4f, .4f}, {1.f, .8f, .6f, .3f, .5f, .7f, .8f, .4f},
		 -1, 0, .52f, .5f, .55f, .15f, .35f, .55f, .4f, .5f, .45f, .65f, .55f, B(S_TRIANGLE) | B(S_DRIFT) | B(S_RAMP),
		 {B(T_TONE) | B(T_PAN), B(T_TIMBRE), B(T_POSITION) | B(T_LEVEL)},
		 .78f, .05f, .55f, .4f, .45f, .3f, 2, 2, 3, 3, 4,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 3, 0, 1, 2, 0, 3, 0, 0}},
		// HITECH: fast and bright: the sheets, the resynthesis, the endless rise, quick gates.
		{3, 5, {.8f, .7f, .8f, .3f, .4f, .5f, .7f, .4f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_SPECTRAL, K_GRAINS}, {K_FEEDBACK, kNo}, {K_SHEPARD, kNo}, {K_LYRA, kNo}},
		 {1.f, .7f, .8f, .2f, .5f, .3f, .5f, .4f}, {1.f, .9f, .8f, .4f, .6f, .5f, .7f, .5f},
		 -1, 1, .5f, .6f, .75f, .12f, .2f, .4f, .35f, .55f, .6f, .85f, .5f, B(S_SAW) | B(S_SINE) | B(S_RAMP),
		 {B(T_TONE), B(T_POSITION) | B(T_PAN), B(T_TIMBRE)},
		 .62f, .1f, .5f, .2f, .4f, .25f, 4, 2, 3, 2, 3,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3, 1, 1, 3, 2, 2, 2, 2, 0}},
		// GOA: goa / full-on: the rolling bass, the endless rise, the Lyra, open and moving.
		{3, 5, {1.f, .6f, .4f, .2f, .4f, .4f, .8f, .7f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, K_SPECTRAL}, {K_FEEDBACK, kNo}, {K_SHEPARD, kNo}, {K_LYRA, kNo}},
		 {1.f, .8f, .8f, .3f, .5f, .3f, .4f, .4f}, {1.f, .9f, .8f, .5f, .6f, .5f, .5f, .5f},
		 -1, 0, .52f, .55f, .72f, .12f, .3f, .5f, .4f, .5f, .5f, .7f, .5f, B(S_TRIANGLE) | B(S_SINE),
		 {B(T_TONE) | B(T_PAN), B(T_TIMBRE), B(T_LEVEL)},
		 .66f, .2f, .55f, .35f, .4f, .3f, 2, 2, 3, 3, 4,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 3, 2, 0, 0, 3, 0, 1, 1}},
		// VOID: ambient / psychill in the dark: the hum, the storm, the resynthesis, slow gates, a large space.
		{2, 4, {.7f, .7f, .5f, .7f, .5f, .3f, .5f, .6f},
		 {{K_SUBHARM, K_RUMBLE}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_SPECTRAL, K_GRAINS}, {K_FEEDBACK, kNo}, {K_STORM, K_SHEPARD}, {K_LYRA, kNo}},
		 {1.f, .8f, .7f, .2f, .5f, .4f, .4f, .3f}, {1.f, .8f, .8f, .5f, .6f, .7f, .8f, .4f},
		 -1, 0, .5f, .45f, .5f, .12f, .65f, .75f, .55f, .45f, .25f, .45f, .5f, B(S_DRIFT) | B(S_SINE),
		 {B(T_TONE) | B(T_LEVEL), B(T_POSITION), B(T_TIMBRE) | B(T_PAN)},
		 .88f, .1f, .65f, .4f, .45f, .25f, 2, 2, 3, 4, 5,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, 0, 0, 2, 0, 0, 3, 0, 0}},
		// FACTORY: downtempo machinery: the sheets and chains on 1/8 and 3/16, the transformer, the tail.
		{3, 5, {.9f, .6f, 1.f, .7f, .3f, .4f, .3f, .4f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_STORM, K_SHEPARD}, {K_LYRA, K_METAL}},
		 {1.f, .7f, .7f, .15f, .4f, .4f, .3f, .3f}, {1.f, .8f, .7f, .3f, .5f, .6f, .7f, .3f},
		 -1, 0, .55f, .5f, .6f, .12f, .3f, .5f, .35f, .4f, .3f, .55f, .45f, B(S_TRIANGLE) | B(S_TRAPEZE),
		 {B(T_TONE), B(T_TIMBRE), B(T_POSITION) | B(T_LEVEL)},
		 .72f, .0f, .55f, .35f, .4f, .2f, 3, 2, 3, 3, 4,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3, 0, 1, 2, 1, 1, 0, 3, 3}},
		// --- (v2 styles melo) BRUME's second page ---
		// PSYCHILL: the morning after: warm strings and resonators, a tape echo, the chord moving slowly.
		{3, 5, {.7f, .9f, .6f, .4f, .5f, .3f, .4f, .6f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, K_PS3100}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .8f, .5f, .7f, .2f, .3f, .2f}, {1.f, .9f, .9f, .7f, .6f, .6f, .1f, .3f},
		 0, 0, .5f, .5f, .68f, .1f, .6f, .66f, .5f, .45f, .35f, .5f, .5f, B(S_DRIFT) | B(S_TRIANGLE),
		 {B(T_TONE) | B(T_PAN), B(T_LEVEL) | B(T_TIMBRE), B(T_POSITION)},
		 .72f, .12f, .6f, .38f, .45f, .35f, 2, 3, 4, 4, 5,
		 {0, 0, 0, 1, 0, 0, 0, 1, 0}},
		// AMBIENT: very slow, few layers, a long hall and a shimmer, wide.
		{2, 4, {.8f, .7f, .7f, .4f, .6f, .2f, .4f, .3f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, K_PS3100}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .8f, .9f, .6f, .6f, .1f, .5f, .3f}, {1.f, .9f, .9f, .8f, .5f, .7f, .1f, .5f},
		 0, 0, .5f, .45f, .6f, .1f, .85f, .88f, .6f, .3f, .15f, .3f, .45f, B(S_DRIFT) | B(S_SINE),
		 {B(T_LEVEL) | B(T_TIMBRE), B(T_TONE), B(T_POSITION) | B(T_PAN)},
		 .95f, .3f, .7f, .35f, .3f, .15f, 4, 2, 3, 5, 6,
		 {2, 0, 0, 0, 1, 0, 0, 2, 0}},
		// DOWNTEMPO: chords in a tape echo, a little lower, the tape loop of the whole.
		{3, 4, {.8f, .8f, .5f, .3f, .3f, .3f, .3f, .7f},
		 {{K_MANGROVE, K_EASEL}, {K_PS3100, K_SOLINA}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .8f, .6f, .8f, .4f, .3f, .3f, .2f}, {1.f, .8f, .8f, .6f, .6f, .5f, .1f, .2f},
		 0, 0, .52f, .5f, .58f, .1f, .55f, .62f, .45f, .4f, .4f, .55f, .5f, B(S_TRIANGLE) | B(S_SINE),
		 {B(T_PAN) | B(T_TONE), B(T_SEND), B(T_LEVEL) | B(T_TIMBRE)},
		 .62f, .05f, .55f, .3f, .55f, .45f, 0, 2, 3, 3, 4,
		 {0, 0, 0, 2, 0, 0, 0, 0, 1}},
		// GOA: the breakdown of a goa track: bright, moving, the resonators sing, fast modulators.
		{3, 5, {.7f, .9f, .6f, .5f, .5f, .3f, .6f, .3f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, K_PS3100}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .9f, .6f, .6f, .4f, .5f, .3f}, {1.f, 1.f, .9f, .8f, .6f, .7f, .2f, .5f},
		 0, 1, .5f, .62f, .85f, .08f, .4f, .48f, .45f, .7f, .65f, .8f, .6f, B(S_TRIANGLE) | B(S_RAMP) | B(S_SINE),
		 {B(T_TIMBRE) | B(T_TONE), B(T_TONE) | B(T_PAN), B(T_POSITION)},
		 .66f, .35f, .6f, .3f, .4f, .4f, 2, 2, 3, 2, 3,
		 {2, 2, 3, 0, 0, 0, 0, 0, 0}},
		// FULL-ON: the bed under a full-on lead: wide and bright, quick movement, the pitch rising.
		{3, 5, {.7f, .9f, .7f, .3f, .5f, .3f, .7f, .3f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, K_PS3100}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .9f, .6f, .6f, .3f, .5f, .2f}, {1.f, 1.f, .9f, .8f, .6f, .7f, .2f, .5f},
		 0, 1, .52f, .65f, .88f, .08f, .35f, .45f, .45f, .72f, .7f, .85f, .6f, B(S_RAMP) | B(S_SAW) | B(S_TRIANGLE),
		 {B(T_TONE), B(T_TIMBRE) | B(T_PAN), B(T_TONE) | B(T_LEVEL)},
		 .62f, .3f, .55f, .3f, .35f, .35f, 2, 2, 3, 2, 3,
		 {2, 2, 3, 0, 0, 0, 0, 0, 0}},
		// TRIBE: the free party at dawn: the didgeridoo and the drone low, the noise, a dirty bed.
		{3, 4, {1.f, .4f, .4f, .8f, .3f, .4f, .7f, .5f},
		 {{K_MANGROVE, K_EASEL}, {K_SOLINA, kNo}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .7f, .8f, .2f, .3f, .5f, .2f, .3f}, {1.f, .8f, .6f, .3f, .3f, .4f, .6f, .2f},
		 -1, 0, .58f, .55f, .55f, .12f, .45f, .55f, .3f, .45f, .4f, .6f, .5f, B(S_TRIANGLE) | B(S_SAW),
		 {B(T_TIMBRE) | B(T_LEVEL), B(T_TONE), B(T_PITCH)},
		 .6f, .0f, .5f, .3f, .4f, .2f, 3, 2, 3, 3, 4,
		 {3, 2, 1, 3, 1, 3, 1, 0, 2}},
		// DARKPSY: the night of a dark psy: low, closed, the pitch bending, a grain cloud.
		{3, 5, {1.f, .3f, .4f, .8f, .5f, .5f, .6f, .5f},
		 {{K_MANGROVE, K_EASEL}, {K_SOLINA, kNo}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .8f, .4f, .3f, .4f, .6f, .2f, .5f}, {1.f, .8f, .6f, .3f, .3f, .3f, .7f, .2f},
		 -1, 0, .56f, .45f, .45f, .12f, .6f, .7f, .4f, .55f, .35f, .55f, .55f, B(S_DRIFT) | B(S_RAMP) | B(S_TRIANGLE),
		 {B(T_TIMBRE) | B(T_PITCH), B(T_TONE) | B(T_PAN), B(T_POSITION)},
		 .8f, .0f, .55f, .4f, .45f, .25f, 0, 2, 3, 3, 4,
		 {3, 2, 1, 3, 1, 3, 1, 0, 2}},
		// HI-TECH: fast and glittering: the grains and the resonators high, quick modulators.
		{3, 5, {.5f, .8f, .6f, .6f, .9f, .4f, .5f, .2f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, K_PS3100}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {.7f, .8f, 1.f, .8f, .8f, .4f, .7f, .6f}, {.7f, 1.f, .8f, 1.f, .6f, .8f, .2f, .9f},
		 0, 1, .48f, .65f, .85f, .1f, .2f, .35f, .45f, .8f, .75f, .95f, .55f, B(S_SAW) | B(S_RAMP) | B(S_SINE),
		 {B(T_POSITION) | B(T_PAN), B(T_TONE), B(T_TIMBRE)},
		 .6f, .25f, .55f, .2f, .35f, .3f, 4, 2, 3, 2, 3,
		 {2, 1, 0, 0, 0, 0, 0, 2, 0}},
		// --- (v2 styles melo) FRICHE's second page ---
		// TRIBE: the free party: the rolling tail, the sheets struck, the larsen, dirty and dry.
		{3, 4, {1.f, .8f, .8f, .4f, .2f, .6f, .3f, .4f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SHEPARD, kNo}, {K_LYRA, K_FEEDBACK}},
		 {1.f, .6f, .9f, .05f, .3f, .4f, .3f, .2f}, {1.f, .9f, .6f, .2f, .4f, .5f, .6f, .2f},
		 -1, 0, .6f, .58f, .65f, .1f, .2f, .35f, .25f, .35f, .4f, .6f, .45f, B(S_SAW) | B(S_TRIANGLE),
		 {B(T_TONE), B(T_TIMBRE) | B(T_LEVEL), B(T_POSITION)},
		 .55f, .0f, .45f, .25f, .35f, .12f, 3, 2, 3, 2, 3,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3, 2, 2, 0, 3, 1, 1, 0, 0}},
		// HARDTEK: harder and faster: the tail hammering, the larsen up front, little space.
		{3, 5, {1.f, .8f, .7f, .4f, .2f, .7f, .3f, .4f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SHEPARD, kNo}, {K_LYRA, K_FEEDBACK}},
		 {1.f, .5f, .9f, .05f, .3f, .5f, .3f, .2f}, {1.f, .9f, .6f, .2f, .4f, .6f, .6f, .3f},
		 -1, 0, .62f, .62f, .7f, .1f, .15f, .3f, .2f, .35f, .5f, .7f, .45f, B(S_SAW) | B(S_RAMP),
		 {B(T_TONE), B(T_TIMBRE) | B(T_LEVEL), B(T_TONE)},
		 .55f, .0f, .4f, .2f, .3f, .1f, 6, 2, 3, 2, 3,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3, 3, 3, 1, 3, 1, 1, 0, 0}},
		// HARDCORE: crushed and fast: everything driven, the girders, the larsen screaming.
		{3, 5, {1.f, .7f, .8f, .5f, .3f, .8f, .3f, .4f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SHEPARD, kNo}, {K_LYRA, kNo}},
		 {1.f, .5f, .9f, .05f, .3f, .5f, .3f, .3f}, {1.f, .9f, .6f, .2f, .4f, .6f, .6f, .3f},
		 -1, 0, .6f, .65f, .75f, .1f, .12f, .28f, .25f, .4f, .55f, .8f, .45f, B(S_SAW) | B(S_RAMP),
		 {B(T_TONE), B(T_TIMBRE) | B(T_LEVEL), B(T_TONE)},
		 .6f, .0f, .45f, .2f, .35f, .12f, 4, 2, 3, 2, 3,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 2, 3, 3, 3, 3, 1, 1, -1, 0}},
		// FULL-ON: the rolling bass, the endless rise, open and bright, moving fast.
		{3, 5, {1.f, .6f, .5f, .2f, .5f, .4f, .8f, .6f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_SPECTRAL, K_GRAINS}, {K_FEEDBACK, kNo}, {K_SHEPARD, kNo}, {K_LYRA, kNo}},
		 {1.f, .8f, .8f, .3f, .5f, .3f, .4f, .4f}, {1.f, .9f, .8f, .5f, .6f, .5f, .5f, .5f},
		 -1, 1, .52f, .6f, .78f, .12f, .25f, .45f, .4f, .6f, .55f, .8f, .5f, B(S_TRIANGLE) | B(S_RAMP),
		 {B(T_TONE) | B(T_PAN), B(T_TIMBRE), B(T_POSITION)},
		 .64f, .2f, .55f, .3f, .4f, .3f, 2, 2, 3, 2, 3,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 3, 2, 0, 0, 3, 0, 1, 1}},
		// FOREST: forest psy at night: the storm and the clicks of the metal, the larsen far off.
		{3, 5, {.8f, .7f, .8f, .3f, .4f, .5f, .7f, .6f},
		 {{K_RUMBLE, K_SUBHARM}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, K_SPECTRAL}, {K_FEEDBACK, kNo}, {K_SHEPARD, K_STORM}, {K_LYRA, kNo}},
		 {1.f, .7f, .7f, .2f, .5f, .4f, .5f, .4f}, {1.f, .8f, .7f, .4f, .5f, .6f, .8f, .4f},
		 -1, 0, .5f, .5f, .6f, .15f, .3f, .5f, .45f, .55f, .45f, .7f, .55f, B(S_TRIANGLE) | B(S_DRIFT),
		 {B(T_TONE) | B(T_PAN), B(T_TIMBRE) | B(T_POSITION), B(T_LEVEL)},
		 .74f, .05f, .55f, .4f, .48f, .3f, 3, 3, 4, 3, 4,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 2, 1, 1, 2, 0, 3, 0, 0}},
		// PSYCHILL: the dark chill: the subs and the Lyra, slow gates, a long echo, some light.
		{2, 4, {.7f, .8f, .4f, .5f, .5f, .3f, .5f, .7f},
		 {{K_SUBHARM, K_RUMBLE}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_SPECTRAL, K_GRAINS}, {K_FEEDBACK, kNo}, {K_STORM, K_SHEPARD}, {K_LYRA, kNo}},
		 {1.f, .8f, .8f, .3f, .5f, .4f, .4f, .3f}, {1.f, .9f, .8f, .5f, .6f, .6f, .7f, .4f},
		 -1, 0, .5f, .45f, .58f, .12f, .55f, .7f, .55f, .45f, .3f, .5f, .5f, B(S_DRIFT) | B(S_SINE),
		 {B(T_TONE) | B(T_LEVEL), B(T_POSITION) | B(T_PAN), B(T_TIMBRE)},
		 .82f, .15f, .6f, .4f, .5f, .35f, 2, 2, 3, 4, 5,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, 0, 0, 2, 0, 0, 3, 0, 0}},
		// AMBIENT: dark ambient: the hum, the storm, the resynthesis frozen, a huge space.
		{2, 4, {.6f, .7f, .6f, .8f, .6f, .3f, .7f, .4f},
		 {{K_SUBHARM, K_RUMBLE}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_SPECTRAL, K_GRAINS}, {K_FEEDBACK, kNo}, {K_STORM, K_SHEPARD}, {K_LYRA, kNo}},
		 {1.f, .7f, .7f, .2f, .5f, .4f, .4f, .3f}, {1.f, .8f, .8f, .5f, .6f, .7f, .8f, .4f},
		 -1, 0, .5f, .4f, .45f, .12f, .75f, .85f, .6f, .35f, .15f, .35f, .45f, B(S_DRIFT) | B(S_SINE),
		 {B(T_LEVEL) | B(T_TIMBRE), B(T_TONE), B(T_POSITION) | B(T_PAN)},
		 .93f, .1f, .7f, .4f, .4f, .2f, 4, 2, 3, 5, 6,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, 0, 1, 2, 0, 0, 3, 0, 0}},
		// DOWNTEMPO: slow machinery: the chains on 1/8 and the triplets, the transformer, a tape echo.
		{3, 5, {.9f, .6f, .9f, .7f, .3f, .3f, .3f, .5f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, kNo}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_STORM, K_SHEPARD}, {K_LYRA, K_METAL}},
		 {1.f, .7f, .7f, .15f, .4f, .4f, .3f, .3f}, {1.f, .8f, .7f, .3f, .5f, .6f, .7f, .3f},
		 -1, 0, .55f, .48f, .55f, .12f, .4f, .55f, .4f, .35f, .25f, .45f, .45f, B(S_TRIANGLE) | B(S_TRAPEZE),
		 {B(T_TONE), B(T_TIMBRE) | B(T_PAN), B(T_POSITION) | B(T_LEVEL)},
		 .7f, .0f, .55f, .35f, .5f, .35f, 0, 2, 3, 3, 4,
		 {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 3, 0, 1, 2, 1, 1, 0, 3, 3}},
		// --- (v4 balayage) BRUME's third page: the hard ones, its beds and drones (dark, tight,
		// driven: the CLIP on the deepest layer) with FRICHE's engines of its list; the rolling
		// tail (Rumble) under them runs at the tempo. ---
		// TEKNO: the free party at night: the tail on the off-beat, cellos and a dark PS-3100, the transformer.
		{3, 5, {1.f, .8f, .6f, .5f, .3f, .5f, .4f, .4f},
		 {{K_RUMBLE, K_SUBHARM}, {K_SOLINA, K_PS3100}, {K_PS3100, K_METAL}, {K_SMR, K_HUM}, {K_GRAINS, kNo}, {K_FEEDBACK, K_PLONK}, {K_SISTERS, kNo}, {K_TAPE, K_LYRA}},
		 {1.f, .6f, .9f, .05f, .3f, .5f, .2f, .2f}, {1.f, .9f, .6f, .2f, .4f, .5f, .6f, .2f},
		 -1, 0, .56f, .55f, .5f, .1f, .3f, .45f, .3f, .45f, .4f, .65f, .45f, B(S_SAW) | B(S_TRIANGLE) | B(S_RAMP),
		 {B(T_TONE), B(T_TIMBRE) | B(T_LEVEL), B(T_TONE) | B(T_PAN)},
		 .62f, .0f, .5f, .3f, .35f, .15f, 3, 2, 3, 2, 3,
		 {3, 1, 1, 3, 3, 1, 1, 0, 1, 2, 3, 3, 0, 3, 0, 0, 2, 2, 1, 0, 1, 1, 1, 0, 0}},
		// HARDTEK: faster and dirtier: the tail hammering, the subharmonics of a machine, the larsen grinding.
		{3, 5, {1.f, .8f, .6f, .5f, .3f, .6f, .4f, .4f},
		 {{K_RUMBLE, kNo}, {K_SOLINA, K_SUBHARM}, {K_PS3100, K_METAL}, {K_HUM, K_SMR}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SISTERS, kNo}, {K_TAPE, K_LYRA}},
		 {1.f, .55f, .9f, .05f, .3f, .5f, .25f, .2f}, {1.f, .9f, .6f, .2f, .4f, .6f, .6f, .3f},
		 -1, 0, .58f, .6f, .58f, .1f, .22f, .38f, .25f, .5f, .45f, .75f, .5f, B(S_SAW) | B(S_RAMP),
		 {B(T_TONE), B(T_TIMBRE) | B(T_LEVEL), B(T_TONE)},
		 .58f, .0f, .45f, .25f, .3f, .12f, 6, 2, 3, 2, 3,
		 {3, 1, 1, 3, 3, 1, 1, 0, 2, 2, 3, 3, 0, 3, 0, 0, 3, 2, 1, 0, 3, 1, 1, 0, 0}},
		// HRDTECHN: hard techno: a straight rolling tail, the girders, the growl, a dark cave, tight.
		{3, 5, {1.f, .7f, .7f, .5f, .3f, .6f, .4f, .4f},
		 {{K_RUMBLE, K_SUBHARM}, {K_SUBHARM, K_SOLINA}, {K_METAL, K_PS3100}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SISTERS, K_SHEPARD}, {K_LYRA, K_TAPE}},
		 {1.f, .5f, .9f, .05f, .3f, .55f, .3f, .3f}, {1.f, .9f, .6f, .2f, .4f, .6f, .6f, .3f},
		 -1, 0, .58f, .62f, .55f, .1f, .2f, .35f, .22f, .5f, .5f, .8f, .5f, B(S_SAW) | B(S_RAMP) | B(S_TRAPEZE),
		 {B(T_TONE), B(T_TIMBRE), B(T_TONE) | B(T_LEVEL)},
		 .6f, .0f, .45f, .2f, .3f, .1f, 4, 2, 3, 2, 3,
		 {3, 2, 1, 3, 3, 1, 1, 0, 1, 2, 3, 3, 0, 3, 0, 0, 2, 1, 3, 0, 0, 1, 1, 0, 0}},
		// HARDCORE: crushed and fast: everything driven, the larsen screaming, the neon crackling, a ruined tape.
		{3, 5, {1.f, .7f, .7f, .5f, .3f, .7f, .4f, .4f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, K_SOLINA}, {K_METAL, K_PS3100}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SISTERS, kNo}, {K_TAPE, K_LYRA}},
		 {1.f, .5f, .9f, .05f, .3f, .5f, .3f, .3f}, {1.f, .9f, .6f, .2f, .4f, .6f, .6f, .3f},
		 -1, 0, .58f, .7f, .68f, .1f, .15f, .3f, .22f, .55f, .55f, .9f, .5f, B(S_SAW) | B(S_RAMP),
		 {B(T_TONE), B(T_TIMBRE) | B(T_LEVEL), B(T_TONE)},
		 .58f, .0f, .45f, .2f, .3f, .1f, 4, 2, 3, 2, 3,
		 {3, 2, 3, 3, 3, 1, 1, 0, 2, 2, 3, 3, 0, 3, 0, 0, 2, 1, 3, 0, 3, 2, 1, 0, 0}},
		// (lot 0812F gensons) MENTAL: the acid of the free party at 190 under its stabs: the tail
		// hammering, metal and the larsen, the modulators fast on the tone (the squelch), a tight cave.
		{3, 5, {1.f, .7f, .8f, .5f, .3f, .6f, .4f, .4f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, K_SOLINA}, {K_METAL, K_PS3100}, {K_HUM, K_SMR}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SISTERS, kNo}, {K_TAPE, K_LYRA}},
		 {1.f, .55f, .9f, .05f, .3f, .5f, .3f, .25f}, {1.f, .9f, .6f, .2f, .4f, .6f, .6f, .3f},
		 -1, 0, .56f, .66f, .62f, .1f, .15f, .3f, .22f, .55f, .6f, .9f, .55f, B(S_SAW) | B(S_RAMP) | B(S_TRAPEZE),
		 {B(T_TONE), B(T_TONE) | B(T_TIMBRE), B(T_TONE) | B(T_LEVEL)},
		 .58f, .0f, .45f, .22f, .3f, .1f, 6, 2, 3, 2, 3,
		 {3, 1, 3, 3, 3, 1, 1, 0, 2, 2, 3, 3, 0, 3, 0, 0, 3, 2, 1, 0, 3, 1, 1, 0, 0}},
		// ACIDCORE: harder: crushed, the larsen screaming, the metal stabbed, the driest.
		{3, 5, {1.f, .7f, .8f, .5f, .3f, .7f, .4f, .4f},
		 {{K_RUMBLE, kNo}, {K_SUBHARM, kNo}, {K_METAL, K_PS3100}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SISTERS, kNo}, {K_TAPE, K_LYRA}},
		 {1.f, .5f, .9f, .05f, .3f, .5f, .3f, .3f}, {1.f, .9f, .6f, .2f, .4f, .6f, .6f, .3f},
		 -1, 0, .56f, .72f, .68f, .1f, .12f, .28f, .2f, .6f, .6f, .95f, .55f, B(S_SAW) | B(S_RAMP),
		 {B(T_TONE), B(T_TIMBRE) | B(T_TONE), B(T_TONE) | B(T_LEVEL)},
		 .56f, .0f, .42f, .2f, .28f, .1f, 4, 2, 3, 2, 3,
		 {3, 2, 3, 3, 3, 1, 1, 0, 2, 2, 3, 3, 0, 3, 0, 0, 2, 1, 3, 0, 3, 2, 1, 0, 0}},
		// (lot 1212 styles) TECHNO: Berlin at 130: a straight tail, the girders and the growl, fewer layers, less crushed.
		{2, 4, {1.f, .6f, .6f, .4f, .3f, .4f, .3f, .3f},
		 {{K_RUMBLE, K_SUBHARM}, {K_SUBHARM, K_SOLINA}, {K_METAL, K_PS3100}, {K_HUM, kNo}, {K_GRAINS, kNo}, {K_FEEDBACK, kNo}, {K_SISTERS, K_SHEPARD}, {K_LYRA, K_TAPE}},
		 {1.f, .5f, .9f, .05f, .3f, .55f, .3f, .3f}, {1.f, .9f, .6f, .2f, .4f, .6f, .6f, .3f},
		 -1, 0, .55f, .5f, .45f, .1f, .2f, .35f, .22f, .5f, .5f, .8f, .5f, B(S_SAW) | B(S_RAMP) | B(S_TRAPEZE),
		 {B(T_TONE), B(T_TIMBRE), B(T_TONE) | B(T_LEVEL)},
		 .6f, .0f, .45f, .2f, .3f, .1f, 4, 2, 3, 2, 3,
		 {3, 2, 1, 3, 3, 1, 1, 0, 1, 2, 3, 3, 0, 3, 0, 0, 2, 1, 3, 0, 0, 1, 1, 0, 0}},
		// FREE: no frame: any column as likely as the next, two to six layers (LIBERTE 50 % at least on top).
		{2, 6, {.8f, .6f, .6f, .6f, .6f, .6f, .6f, .6f},
		 {{K_MANGROVE, kNo}, {K_SOLINA, K_PS3100}, {K_PS3100, kNo}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .8f, .5f, .7f, .2f, .3f, .2f}, {1.f, .9f, .9f, .7f, .6f, .6f, .1f, .3f},
		 0, 0, .5f, .5f, .68f, .1f, .6f, .66f, .5f, .45f, .35f, .5f, .5f, B(S_DRIFT) | B(S_TRIANGLE),
		 {B(T_TONE) | B(T_PAN), B(T_LEVEL) | B(T_TIMBRE), B(T_POSITION)},
		 .72f, .12f, .6f, .38f, .45f, .35f, 2, 3, 4, 4, 5,
		 {0, 0, 0, 1, 0, 0, 0, 1, 0}},
		// (corr2 melodie, M15) HOUSE: deep house at 122: warm string and poly chords (the minor 7th
		// of DEEP), a short swell that breathes with the bar, the tape echo and a little room, no
		// rumble under the kick (the bed's low cut of the club styles: clubStyle).
		{2, 4, {.6f, 1.f, .8f, .3f, .2f, .3f, .3f, .5f},
		 {{K_MANGROVE, K_EASEL}, {K_SOLINA, K_PS3100}, {K_PS3100, K_SOLINA}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .9f, .8f, .35f, .45f, .05f, .2f, .05f}, {1.f, .9f, .8f, .7f, .3f, .4f, .05f, .3f},
		 0, 0, .52f, .5f, .6f, .1f, .35f, .45f, .4f, .4f, .4f, .55f, .45f, B(S_TRIANGLE) | B(S_SINE),
		 {B(T_TONE), B(T_LEVEL) | B(T_TIMBRE), B(T_TONE) | B(T_PAN)},
		 .6f, .0f, .5f, .3f, .35f, .2f, 3, 2, 3, 2, 3,
		 {3, 1, 1, 1, 1, 0, 0, 0, 1}},
		// (lot2012 liane) JAZZ: a bed of sevenths and ninths (the tenth, the fourteenth, the ninth
		// rows), the organ and the tine of an FM piano, soft, slow, a warm room and a little tape.
		{3, 4, {.8f, .9f, .9f, .3f, .2f, .3f, .2f, .5f},
		 {{K_MANGROVE, K_EASEL}, {K_PS3100, K_SOLINA}, {K_FM, K_PS3100}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .45f, .35f, .95f, .25f, .95f, .1f, .9f}, {1.f, .6f, .5f, .85f, .9f, .4f, .9f, .5f},
		 0, 0, .5f, .4f, .55f, .08f, .55f, .65f, .38f, .3f, .2f, .4f, .4f, B(S_DRIFT) | B(S_SINE),
		 {B(T_TONE), B(T_LEVEL) | B(T_TIMBRE), B(T_PAN)},
		 .62f, .0f, .55f, .3f, .3f, .2f, 2, 2, 3, 3, 4,
		 {1, 0, 0, 2, 0, 0, 0, 1, 0, 2, 2}},
		// (lot2012 liane) ORCHESTR: strings in divisi (cellos low, the full section, violins an
		// octave up), the choir, open fifths and octaves, the slow swell of a crescendo, a large hall.
		{3, 5, {1.f, 1.f, .8f, .4f, .2f, .3f, .6f, .1f},
		 {{K_SOLINA, K_MANGROVE}, {K_SOLINA, K_PS3100}, {K_PS3100, K_SOLINA}, {K_SMR, kNo}, {K_GRAINS, kNo}, {K_PLONK, kNo}, {K_SISTERS, kNo}, {K_TAPE, kNo}},
		 {1.f, .95f, .9f, .7f, .6f, .1f, .5f, .15f}, {1.f, 1.f, .9f, .7f, .6f, .5f, .1f, .3f},
		 -1, 1, .55f, .45f, .6f, .1f, .85f, .8f, .5f, .3f, .1f, .25f, .5f, B(S_DRIFT) | B(S_SINE),
		 {B(T_LEVEL), B(T_LEVEL) | B(T_TONE), B(T_TONE)},
		 .86f, .1f, .65f, .3f, .2f, .1f, 2, 3, 4, 4, 5,
		 {0, 0, 3, 1, 0, 0, 0, 1, 0, 1}},
	};
	return r[s >= 0 && s < ST_COUNT ? s : 0];
}

/// The native controls that colour a sound (MUTATE LAYERS nudges them), and
/// those that detune it a hair; -1 ends a list.
inline const int* colourOf(int kind) {
	static const int c[K_COUNT][9] = {
		{2, 3, 4, -1},                    // Mangrove: Formant, Barrel, Air
		{1, 2, 5, -1},                    // Easel: Timbre, Shape, ModIndex
		{-1},                             // Solina
		{0, 1, 8, 9, 10, 11, 17, 21, -1}, // PS-3100: Cutoff, Peak, ResoInt, Reso 1-3, PWM Int, MG2 Freq
		{0, 1, 2, 3, -1},                 // SMR: Res Q, Morph, the nudges
		{0, 1, 2, 3, 6, -1},              // Grains: Scan, Spray, Intensity, Length, Window
		{2, 3, 14, 21, 22, 23, 24, -1},   // Plonk: X, Y, N LP Cut, R Decay, R Positn, R Tone, R Inharm
		{1, 2, -1},                       // 3 Sisters: Span, Quality
		{1, 2, 3, -1},                    // Tape: Degrade, Saturate, Wow
		{TA_FILTER, TA_BEAT, TA_EMPHASIS, TA_CONTOUR, -1},  // (ultime) Taurus: foot filter, beat, emphasis, contour
		{FM_FINE, FM_INDEX, FM_BRIGHT, FM_SWELL, -1},       // FM: fine, index, bright, swell
		{WV_WAVE, WV_SPAN, WV_DRIFT, WV_DETUNE, -1},        // Wave: the place, span, drift, detune
		{MI_RATE, MI_COLOR, MI_HALO, -1},                   // Mimeo: rate, color, halo
		{nature::NA_DENSITY, nature::NA_SIZE, nature::NA_GUST, nature::NA_TONE, -1},  // (SONS4) Nature
		{additive::AD_SLOPE, additive::AD_EVEN, additive::AD_FORMANT, additive::AD_MORPH, additive::AD_SHIMMER, -1},  // (SONS4) Additive
		{vox::VX_VOWEL, vox::VX_MOVE, vox::VX_BUZZ, vox::VX_WHISTLE, vox::VX_PULSE, -1},                           // (reana3) Vox
		// (v2 FRICHE) the industrial engines
		{indus::SH_CUTOFF, indus::SH_RESO, indus::SH_DECAY, indus::SH_MIX, -1},        // Subharm
		{indus::FB_GAIN, indus::FB_GRIT, indus::FB_WANDER, indus::FB_TONE, -1},        // Feedback
		{indus::MT_STRIKE, indus::MT_SCRAPE, indus::MT_BRIGHT, indus::MT_SPREAD, -1},  // Metal
		{indus::SP_WIDTH, indus::SP_BRIGHT, indus::SP_DETUNE, -1},                     // Shepard
		{indus::RU_DECAY, indus::RU_PUNCH, indus::RU_DRIVE, indus::RU_NOISE, -1},      // Rumble
		{indus::HU_BUZZ, indus::HU_CRACKLE, indus::HU_FLICKER, indus::HU_TONE, -1},    // Hum
		{indus::LY_FM, indus::LY_TIME, indus::LY_FEEDBACK, indus::LY_MOD, indus::LY_RATE, indus::LY_FREQB, indus::LY_SHARP, indus::LY_TIME2, -1},  // Lyra (LOT0312: + the LFO, the edge, the second line)
		{indus::SX_BLUR, indus::SX_TILT, indus::SX_SHARP, -1},                         // Spectral
		{nature::NA_DENSITY, nature::NA_SIZE, nature::NA_GUST, nature::NA_TONE, -1},   // Storm
	};
	// (lot 0312) The engines past those rows: their own list (the table above is
	// read by its index; its rows past the seventh are empty).
	static const int tanpuraC[] = {tanpura::TP_JAWARI, tanpura::TP_BRIGHT, tanpura::TP_SYMP, tanpura::TP_DAMP, -1};
	static const int chaosC[] = {chaosdrone::CD_CHAOS, chaosdrone::CD_SMOOTH, chaosdrone::CD_DRIFT, chaosdrone::CD_DETUNE, -1};
	if (kind == K_TANPURA)
		return tanpuraC;
	if (kind == K_CHAOS)
		return chaosC;
	static const int xpanderC[] = {xpander::XP_CUTOFF, xpander::XP_RESO, xpander::XP_PW, xpander::XP_M1AMT, xpander::XP_M2AMT, xpander::XP_LFO1, -1};  // (lot 0312 rares)
	if (kind == K_XPANDER)
		return xpanderC;
	static const int binauralC[] = {binaural::BN_BEAT, binaural::BN_HARM, binaural::BN_DRIFT, binaural::BN_SOFT, -1};  // (lot 0312 petits)
	if (kind == K_BINAURAL)
		return binauralC;
	static const int synthiC[] = {synthidrone::SY_XMOD, synthidrone::SY_RATE, synthidrone::SY_CUTOFF, synthidrone::SY_RESP, synthidrone::SY_TRAP, synthidrone::SY_SPRING, -1};  // (lot 0312 croise)
	if (kind == K_SYNTHI)
		return synthiC;
	static const int baschetC[] = {baschet::BA_FORCE, baschet::BA_GRIP, baschet::BA_WHISK, baschet::BA_TUNE, baschet::BA_PANEL, -1};  // (lot 2412)
	if (kind == K_BASCHET)
		return baschetC;
	static const int scannedC[] = {scanned::SC_STRENGTH, scanned::SC_DAMP, scanned::SC_TENSION, scanned::SC_CENTRE, scanned::SC_STIR, -1};  // (lot 2412)
	if (kind == K_SCANNED)
		return scannedC;
	static const int ansC[] = {ans::AN_STROKES, ans::AN_SLOPE, ans::AN_LENGTH, ans::AN_HEIGHT, ans::AN_CHORD, -1};  // (lot 2412)
	if (kind == K_ANS)
		return ansC;
	static const int dronecmdC[] = {dronecmd::DC_BEAT, dronecmd::DC_MIX, dronecmd::DC_SHAPE, dronecmd::DC_DEPTH, dronecmd::DC_PDEPTH, dronecmd::DC_RESO, -1};  // (lot 2412)
	if (kind == K_DRONECMD)
		return dronecmdC;
	static const int resonaC[] = {resona::RE_STRUCT, resona::RE_DAMP, resona::RE_BREATH, resona::RE_WIDE, -1};  // (lot 2412 moteurs 2)
	if (kind == K_RESONA)
		return resonaC;
	static const int foursesC[] = {fourses::FO_RATES, fourses::FO_BOUNCE, fourses::FO_PULSE, fourses::FO_WIDE, -1};  // (lot 2512, circuits)
	if (kind == K_FOURSES)
		return foursesC;
	static const int weirdC[] = {weird::WE_GLIDE, weird::WE_ODD, weird::WE_DRIFT, -1};
	if (kind == K_WEIRD)
		return weirdC;
	return c[kind >= 0 && kind < K_COUNT ? kind : 0];
}
inline int detuneOf(int kind) {
	switch (kind) {
		case K_MANGROVE: return 1;    // Fine
		case K_EASEL: return E_PITCH;
		case K_SOLINA: return SO_TUNING;
		case K_PS3100: return 20;     // Fine
		default: return -1;
	}
}

/// The column that sounds lowest of those that play (their root's octave).
inline int deepest(const Atmos& a) {
	int best = -1;
	float low = 1e9f;
	for (int l = 0; l < kLayers; l++) {
		if (!a.notes[l])
			continue;
		float o = static_cast<float>(kHomeOctave[l]) + std::round(a.param[pB(l, B_OCTAVE)]);
		if (o < low) {
			low = o;
			best = l;
		}
	}
	return best;
}
inline int popcount8(uint8_t m) {
	int n = 0;
	for (int r = 0; r < 8; r++)
		n += (m >> r) & 1;
	return n;
}
/// A row drawn by weight, among those not in `not`.
inline int drawRow(Rng& g, const float* w, uint8_t notMask) {
	float sum = 0.f;
	for (int r = 0; r < kRows; r++)
		sum += (notMask >> r) & 1 ? 0.f : w[r];
	if (sum <= 0.f)
		return -1;
	float x = g.uni() * sum;
	for (int r = 0; r < kRows; r++) {
		if ((notMask >> r) & 1)
			continue;
		x -= w[r];
		if (x <= 0.f)
			return r;
	}
	for (int r = kRows - 1; r >= 0; r--)
		if (!((notMask >> r) & 1))
			return r;
	return -1;
}
inline int pickShape(Rng& g, int mask) {
	int n = 0, pick[S_COUNT];
	for (int s = 0; s < S_COUNT; s++)
		if ((mask >> s) & 1)
			pick[n++] = s;
	return n ? pick[g.below(n)] : S_DRIFT;
}
/// voyageBars() back: the knob of a length of 2^n bars.
inline float barsKnob(int n) { return clampTo(static_cast<float>(n) / 6.f, 0.f, 1.f); }

/// GEN: a whole atmosphere into `out` in `style` (seed: the same gives the
/// same), `density` 0..1 (fewer or more layers and notes), from `base` (what
/// plays: its Tuning, its Freeze, its inserts, the layers that do not play
/// keep their engine and sound). `scene` >= 0: the voyage too, its steps on
/// that atmosphere (1-based in the knobs), its locks; < 0: the voyage of
/// `base` stays.
/// (ultime) The engine past the nine of before that column `l` may take in
/// `style` when GEN draws from every engine (-1: none): the Taurus under the
/// deep styles' bass, the FM pad and the wavetable above.
inline int newKindFor(int style, int l) {
	static const int8_t k[ST_COUNT][kLayers] = {
		{K_TAURUS, K_FM, K_WAVE, K_XPANDER, -1, -1, -1, -1},  // DEEP ((lot 0312 rares) the Xpander's matrix pad)
		{-1, K_FM, K_FM, K_TANPURA, -1, -1, K_NATURE, -1},  // FOREST ((SONS4) the birds in a column; (lot 0312) the tanpura under them)
		{-1, K_WAVE, K_FM, -1, -1, K_ADDITIVE, K_WAVE, -1},  // SHIMMER ((SONS4) the partials)
		{K_TAURUS, K_FM, -1, -1, -1, -1, -1, -1},        // DUB
		{K_TAURUS, K_WAVE, -1, K_TAURUS, -1, -1, -1, -1},  // DARK
		{-1, K_FM, K_WAVE, -1, -1, -1, -1, K_NATURE},    // DAWN ((SONS4) a landscape)
		{-1, K_WAVE, K_WAVE, K_ADDITIVE, -1, K_VOX, -1, -1},  // CHOIR ((SONS4) a vowel of partials; (reana3) a throat singing its overtones)
		{-1, K_WAVE, K_FM, K_XPANDER, -1, -1, K_WAVE, -1},  // RISE ((lot 0312 rares) XPANDER)
		// (v2 FRICHE) the alternates of FRICHE's styles (Engines = ALL)
		{K_SUBHARM, -1, -1, K_FEEDBACK, K_SPECTRAL, K_LYRA, K_STORM, K_FEEDBACK},  // INDUS
		{-1, -1, K_HUM, K_RUMBLE, -1, K_METAL, -1, K_SUBHARM},                     // TEKNO
		{-1, K_RUMBLE, K_FEEDBACK, -1, K_SPECTRAL, -1, K_FEEDBACK, K_METAL},       // HARD
		{K_SUBHARM, -1, K_LYRA, K_STORM, K_SPECTRAL, K_LYRA, K_STORM, K_FEEDBACK}, // DARKPSY
		{-1, -1, K_SPECTRAL, -1, K_GRAINS, K_METAL, -1, K_SPECTRAL},               // HITECH
		{-1, -1, K_LYRA, -1, K_SPECTRAL, K_LYRA, -1, K_SHEPARD},                   // GOA
		{K_STORM, K_LYRA, K_SPECTRAL, K_CHAOS, K_GRAINS, K_SHEPARD, -1, K_SPECTRAL},  // VOID ((lot 0312) CHAOS)
		{K_SUBHARM, -1, -1, K_FEEDBACK, K_SPECTRAL, K_METAL, -1, K_HUM},           // FACTORY
		// (v2 styles melo) BRUME's second page
		{-1, K_FM, K_WAVE, K_TANPURA, K_XPANDER, K_ADDITIVE, K_BINAURAL, K_NATURE},  // PSYCHILL: a shore far off ((lot 0312) a tanpura; (lot 0312 rares) XPANDER; (lot 0312 petits) the beating sines, column 6)
		{-1, K_ADDITIVE, K_WAVE, K_BINAURAL, -1, K_ADDITIVE, K_NATURE, -1},  // AMBIENT: the partials, a landscape; (lot 0312 petits) the beating sines (was -1)
		{K_TAURUS, K_FM, K_XPANDER, -1, -1, -1, -1, -1},       // DOWNTEMPO ((lot 0312 rares) XPANDER)
		{-1, K_WAVE, K_FM, -1, -1, -1, K_WAVE, -1},            // GOA
		{-1, K_WAVE, K_FM, -1, -1, -1, K_WAVE, -1},            // FULL-ON
		{K_VOX, K_SUBHARM, -1, K_VOX, -1, -1, -1, -1},         // TRIBE: the didgeridoo, the subharmonics
		{K_SUBHARM, K_WAVE, K_CHAOS, K_TAURUS, -1, K_VOX, -1, -1},  // DARKPSY: the throat in the dark ((lot 0312) an attractor)
		{-1, K_WAVE, K_FM, -1, -1, K_ADDITIVE, K_WAVE, -1},    // HI-TECH
		// (v2 styles melo) FRICHE's second page
		{-1, -1, K_HUM, K_RUMBLE, -1, K_METAL, -1, K_SUBHARM},                     // TRIBE
		{-1, K_RUMBLE, K_FEEDBACK, -1, K_SPECTRAL, -1, K_FEEDBACK, K_METAL},       // HARDTEK
		{-1, K_RUMBLE, K_FEEDBACK, -1, K_SPECTRAL, -1, K_FEEDBACK, K_METAL},       // HARDCORE
		{-1, -1, K_LYRA, -1, K_SPECTRAL, K_LYRA, -1, K_SHEPARD},                   // FULL-ON
		{K_SUBHARM, -1, K_LYRA, K_STORM, K_SPECTRAL, K_LYRA, K_STORM, K_METAL},    // FOREST
		{K_STORM, K_LYRA, K_SPECTRAL, -1, K_GRAINS, K_SHEPARD, -1, K_SPECTRAL},    // PSYCHILL
		{K_STORM, K_LYRA, K_SPECTRAL, -1, K_GRAINS, K_SHEPARD, -1, K_SPECTRAL},    // AMBIENT
		{K_SUBHARM, -1, -1, K_FEEDBACK, K_SPECTRAL, K_METAL, -1, K_HUM},           // DOWNTEMPO
		// (v4 balayage) BRUME's third page
		{K_SUBHARM, K_WAVE, K_METAL, K_TAURUS, -1, K_FEEDBACK, -1, K_LYRA},       // TEKNO
		{K_SUBHARM, K_WAVE, K_METAL, -1, K_SPECTRAL, -1, K_FEEDBACK, K_LYRA},     // HARDTEK
		{-1, K_WAVE, -1, K_TAURUS, K_SPECTRAL, K_LYRA, K_FEEDBACK, K_METAL},      // HRDTECHN
		{-1, K_WAVE, -1, -1, K_SPECTRAL, -1, K_FEEDBACK, K_FEEDBACK},             // HARDCORE
		{K_SUBHARM, K_WAVE, K_METAL, -1, K_SPECTRAL, K_METAL, K_FEEDBACK, -1},    // (lot 0812F gensons) MENTAL
		{-1, K_WAVE, K_METAL, -1, K_SPECTRAL, -1, K_FEEDBACK, K_FEEDBACK},        // ACIDCORE
		{-1, K_WAVE, K_METAL, K_TAURUS, -1, -1, K_FEEDBACK, -1},                  // (lot 1212 styles) TECHNO
		{K_TAURUS, K_FM, K_WAVE, K_XPANDER, K_SPECTRAL, K_ADDITIVE, K_LYRA, K_NATURE},  // FREE: any of them
		{-1, K_FM, K_XPANDER, -1, -1, -1, -1, -1},  // (corr2 melodie, M15) HOUSE: the FM pad, the Xpander's chords
		{K_TAURUS, K_ADDITIVE, K_XPANDER, -1, -1, -1, -1, -1},  // (lot2012 liane) JAZZ: a soft bass, the organ's partials, the Xpander
		{K_TAURUS, K_WAVE, K_ADDITIVE, -1, -1, -1, K_VOX, -1},  // (lot2012 liane) ORCHESTR: the tuba, the choir's table, the vowel, the monks
	};
	return k[style >= 0 && style < ST_COUNT ? style : 0][l & 7];
}
/// (LOT0312) The column of style `style` that may take the Synthi AKS when GEN
/// draws from every engine, and the patch it plays there (-1: none): its drones
/// in the slow styles, its bleeps in the psychill and the hi-tech, its ring and
/// its run in the goa and the full-on, its chaos and its pumping trapezoid in
/// the dark and hard ones.
/// (fusion2) Moved off the columns the other engines of the lot took: FOREST 3 -> 4
/// (TANPURA), VOID 3 -> 6 (CHAOS), PSYCHILL 3 -> 5 (TANPURA), AMBIENT 3 -> 4
/// (BINAURAL), DARKPSY 2 -> 4 (CHAOS).
inline int synthiPatchFor(int style, int l) {
	using namespace synthidrone;
	struct At {
		int8_t col, patch;
	};
	static const At k[ST_COUNT] = {
		{-1, -1}, {4, PT_WIND}, {7, PT_BLEEP}, {-1, -1}, {2, PT_DRONE}, {-1, -1}, {-1, -1}, {6, PT_RUN},   // DEEP .. RISE
		{7, PT_CHAOS}, {-1, -1}, {-1, -1}, {1, PT_WIND}, {3, PT_BLEEP}, {3, PT_RING}, {6, PT_DRONE}, {6, PT_TRAPEZ},  // INDUS .. FACTORY
		{5, PT_BLEEP}, {4, PT_DRONE}, {-1, -1}, {6, PT_RING}, {6, PT_RUN}, {-1, -1}, {4, PT_CHAOS}, {3, PT_BLEEP},  // PSYCHILL .. HI-TECH
		{-1, -1}, {-1, -1}, {-1, -1}, {3, PT_RING}, {1, PT_WIND}, {3, PT_BLEEP}, {3, PT_DRONE}, {6, PT_TRAPEZ},  // FRICHE's second page
		{6, PT_TRAPEZ}, {-1, -1}, {2, PT_CHAOS}, {-1, -1},  // TEKNO .. HARDCORE
		{7, PT_TRAPEZ}, {-1, -1},  // (lot 0812F gensons) MENTAL (the pumping trapezoid), ACIDCORE
		{6, PT_TRAPEZ}, {3, PT_CHAOS},  // (lot 1212 styles) TECHNO (the pumping trapezoid), FREE (its chaos)
		{6, PT_TRAPEZ},  // (corr2 melodie, M15) HOUSE: the pumping trapezoid
		{-1, -1}, {-1, -1},  // (lot2012 liane) JAZZ, ORCHESTR: no Synthi
	};
	const At& a = k[style >= 0 && style < ST_COUNT ? style : 0];
	return a.col == (l & 7) ? a.patch : -1;
}
/// (lot 2412, moteurs) The engines of the lot, a column each in some styles when
/// GEN draws from every engine (-1: none), on their own dice (GEN's other draws
/// do not move): the rubbed glass in the calm styles.
inline int lot2412KindFor(int style, int l) {
	struct At {
		int8_t style, col, kind;
	};
	static const At k[] = {
		{ST_AMBIENT, 6, K_BASCHET}, {ST_DAWN, 3, K_BASCHET}, {ST_CHOIR, 2, K_BASCHET}, {ST_SHIMMER, 3, K_BASCHET}, {ST_DEEP, 5, K_BASCHET}, {ST_FOREST, 5, K_BASCHET},
		{ST_BORCH, 5, K_BASCHET}, {ST_FAMBIENT, 3, K_BASCHET},
		// the scanned ring where the sound moves
		{ST_RISE, 5, K_SCANNED}, {ST_BGOA, 3, K_SCANNED}, {ST_FULLON, 5, K_SCANNED}, {ST_TRIBE, 5, K_SCANNED}, {ST_BHITECH, 6, K_SCANNED}, {ST_DOWNTEMPO, 3, K_SCANNED},
		{ST_BMENTAL, 3, K_SCANNED}, {ST_BTECHNO, 5, K_SCANNED}, {ST_GOA, 6, K_SCANNED}, {ST_FFULLON, 6, K_SCANNED}, {ST_DARKPSY, 1, K_SCANNED},
		// the drawn plate where it is dark or has no frame
		{ST_DARK, 5, K_ANS}, {ST_BDARKPSY, 6, K_ANS}, {ST_PSYCHILL, 1, K_ANS}, {ST_AMBIENT, 1, K_ANS}, {ST_BFREE, 2, K_ANS}, {ST_VOID, 1, K_ANS}, {ST_FPSYCHILL, 3, K_ANS},
		{ST_FFOREST, 1, K_ANS},
		// the pulsing band-pass where the machine is heard
		{ST_INDUS, 5, K_DRONECMD}, {ST_FACTORY, 4, K_DRONECMD}, {ST_TEKNO, 5, K_DRONECMD}, {ST_HARD, 4, K_DRONECMD}, {ST_DUB, 5, K_DRONECMD}, {ST_DARKPSY, 5, K_DRONECMD},
		{ST_HITECH, 5, K_DRONECMD}, {ST_VOID, 5, K_DRONECMD}, {ST_BTECHNO, 3, K_DRONECMD}, {ST_BHITECH, 4, K_DRONECMD},
		// (lot 2412 moteurs 2) the resonator struck, blown, where bells and strings belong
		{ST_SHIMMER, 5, K_RESONA}, {ST_DAWN, 5, K_RESONA}, {ST_PSYCHILL, 6, K_RESONA}, {ST_FOREST, 6, K_RESONA}, {ST_CHOIR, 6, K_RESONA}, {ST_BGOA, 5, K_RESONA},
		{ST_BFREE, 5, K_RESONA}, {ST_FPSYCHILL, 5, K_RESONA}, {ST_FFOREST, 5, K_RESONA}, {ST_DUB, 6, K_RESONA}, {ST_FAMBIENT, 5, K_RESONA},
		// (lot 2512, circuits) the bouncing slopes and the toy, in columns the lot had left alone
		{ST_DARK, 3, K_FOURSES}, {ST_BDARKPSY, 4, K_FOURSES}, {ST_VOID, 3, K_FOURSES}, {ST_BFREE, 4, K_FOURSES}, {ST_FFOREST, 3, K_FOURSES}, {ST_BHITECH, 2, K_FOURSES},
		{ST_RISE, 3, K_FOURSES}, {ST_FACTORY, 6, K_FOURSES},
		{ST_INDUS, 6, K_WEIRD}, {ST_TEKNO, 3, K_WEIRD}, {ST_HARD, 6, K_WEIRD}, {ST_BMENTAL, 5, K_WEIRD}, {ST_TRIBE, 6, K_WEIRD}, {ST_HITECH, 3, K_WEIRD}, {ST_DUB, 3, K_WEIRD},
	};
	for (const At& a : k)
		if (a.style == style && a.col == l)
			return a.kind;
	return -1;
}
/// The sound of a new engine a style prefers.
inline int newSoundFor(int style, int kind) {
	switch (kind) {
		case K_TAURUS: return style == ST_BJAZZ ? 2 : style == ST_BORCH ? 1 : style == ST_DUB || style == ST_DOWNTEMPO || style == ST_BHOUSE ? 2 : (style == ST_DARK || style == ST_BDARKPSY || style >= ST_BRUME3 ? 3 : 0);  // (corr2 melodie, M15) HOUSE as DUB
		case K_FM: return style == ST_BJAZZ ? 2 : style == ST_SHIMMER || style == ST_RISE || style == ST_BGOA || style == ST_FULLON || style == ST_BHITECH ? 0 : (style == ST_FOREST ? 1 : 3);
		case K_WAVE: return style == ST_CHOIR || style == ST_BORCH ? 1 : style == ST_BJAZZ ? 0 : (style == ST_DARK || style == ST_BDARKPSY || (style >= ST_BRUME3 && style != ST_BHOUSE) ? 3 : (style == ST_SHIMMER || style == ST_BHITECH ? 2 : 0));
		case K_NATURE: return style == ST_FOREST ? 0 : (style == ST_DAWN || style == ST_PSYCHILL ? 2 : 3);  // (SONS4) forest, shore, night
		case K_ADDITIVE: return style == ST_CHOIR || style == ST_BORCH ? 2 : (style == ST_SHIMMER || style == ST_BHITECH ? 1 : 0);  // (SONS4) vowel, bell, organ
		case K_VOX: return style == ST_CHOIR || style == ST_BORCH ? 1 : (style == ST_TRIBE ? 0 : 3);
		case K_CHAOS: return style == ST_BDARKPSY ? 0 : 3;  // (lot 0312) Rossler, Swarm
		case K_TANPURA: return style == ST_FOREST ? 0 : (style == ST_PSYCHILL ? 3 : 2);  // (lot 0312) Pa, Slow, Ni
		case K_XPANDER: return style == ST_PSYCHILL ? 2 : (style == ST_DOWNTEMPO ? 1 : 0);  // (lot 0312 rares) the phaser for psychill, the vowel downtempo  // (reana3) CHOIR: the overtones (the monks elsewhere); (v2) TRIBE the didgeridoo
		case K_BINAURAL: return style == ST_AMBIENT ? 0 : 2;  // (lot 0312 petits) AMBIENT: delta, slow; else alpha
		default: return 0;
	}
}

/// (lot 0812I, niveaux, a_son 3.5) The FM pad GOA, FULL-ON and HI-TECH draw
/// (Glass, newSoundFor) softened: since its FM came back (lot 0812G) the draws
/// that played it put up to 35 % of their energy over 4 kHz (0.2 % for BRUME at
/// large). Its INDEX and BRIGHT held under 0.6 (was 0.8 / 0.92): ENGINES = ALL,
/// 6 GEN a style, over 4 kHz GOA n. 3 34.8 -> 14.3 %, FULL-ON n. 4 / 5 13.4 / 11.9
/// -> 0.8 / 5.1, HI-TECH n. 2 / 3 5.9 / 13.8 -> 0.0 / 0.2; the level the same
/// (Gen Lvl's match). What stays over 4 kHz in GOA and FULL-ON is the Wave of
/// column 6 (newKindFor), not the FM (the same at INDEX and BRIGHT 0.2). The
/// sound itself, the hand's pick and every patch as before.
constexpr float kGenFmIndexMax = 0.6f, kGenFmBrightMax = 0.6f;
inline void genFmSoften(int style, int kind, float* native) {
	if (kind != K_FM || !(style == ST_BGOA || style == ST_FULLON || style == ST_BHITECH))
		return;
	native[FM_INDEX] = std::min(native[FM_INDEX], kGenFmIndexMax);
	native[FM_BRIGHT] = std::min(native[FM_BRIGHT], kGenFmBrightMax);
}

inline void generateAll(Material& out, const Material& base, int scene, uint32_t seed, int style, float density, bool pool, int barsShift = 0);

/// (lot 0812C, C7) The chord atmosphere `atmos` (0..31) of a style stands on:
/// a degree of the mood, its progression read along the atmospheres (A1 the
/// key's root, A2 the next chord...). The beds of psychill go round i VI III
/// VII, downtempo i iv, dub i VII; the drones, the hard ones, AMBIENT and
/// FRICHE stay on the root (0: as before). -1 (no atmosphere) = the root.
inline int chordDegree(int style, int atmos) {
	static const int8_t kPsychill[4] = {0, 5, 2, 6}, kDown[2] = {0, 3}, kDub[2] = {0, 6}, kDawn[4] = {0, 3, 5, 4},
	                    kShimmer[2] = {0, 5}, kChoir[4] = {0, 5, 3, 4}, kDeep[2] = {0, 3}, kForest[2] = {0, 6}, kRise[3] = {0, 5, 6},
	                    kJazz[4] = {1, 4, 0, 5}, kOrch[4] = {0, 3, 4, 5};  // (lot2012 liane)
	const int8_t* p = nullptr;
	int n = 0;
	switch (style) {
		case ST_PSYCHILL: p = kPsychill; n = 4; break;
		case ST_DOWNTEMPO: p = kDown; n = 2; break;
		case ST_DUB: p = kDub; n = 2; break;
		case ST_DAWN: p = kDawn; n = 4; break;
		case ST_SHIMMER: p = kShimmer; n = 2; break;
		case ST_CHOIR: p = kChoir; n = 4; break;
		case ST_DEEP: p = kDeep; n = 2; break;
		case ST_FOREST: p = kForest; n = 2; break;
		case ST_RISE: p = kRise; n = 3; break;
		case ST_BHOUSE: p = kDeep; n = 2; break;  // (corr2 melodie, M15) i - iv, as DEEP
		case ST_BJAZZ: p = kJazz; n = 4; break;  // (lot2012 liane) ii - V - I - vi
		case ST_BORCH: p = kOrch; n = 4; break;  // i - iv - V - vi
		default: return 0;
	}
	return atmos < 0 ? 0 : p[atmos % n];
}
/// (lot 1212 styles) LIBERTE on what GEN wrote (core/Liberty.hpp): NOTES =
/// the rows of each layer that sounds broken (a note dropped, added, moved
/// to the next row; one at least stays), an octave now and then; SOUND = the
/// timbre, tone, send, motion and pan of each layer pulled further than the
/// style put them (the level stays: the loudness is the style's). 0: nothing.
/// (lot2012 liane, BRUME manque 1) `style` >= 0: SOUND also opens each column
/// to every engine its machine's styles give that column (their two and their
/// new one, libertyKinds): with the chance 0.6 x LIBERTE a layer that sounds
/// takes one of them, a sound of the style's or any (its own dice: what was
/// drawn above stays). Not the engines with a memory (GRAINS, TAPE, MIMEO),
/// nor the Synthi and the Xpander (their pins, their matrix). `pool` false:
/// the nine of before only.
inline int libertyKinds(int style, int l, bool pool, uint8_t* out) {
	const bool fr = isFricheStyle(style);
	bool seen[K_COUNT] = {};
	int n = 0;
	auto add = [&](int k) {
		if (k < 0 || k >= K_COUNT || seen[k] || singleton(k) || relative(k) || k == K_SYNTHI || k == K_XPANDER || (!pool && k >= K_TAURUS))
			return;
		seen[k] = true;
		out[n++] = static_cast<uint8_t>(k);
	};
	for (int st = 0; st < ST_COUNT; st++) {
		if (isFricheStyle(st) != fr)
			continue;
		const Recipe& R = recipe(st);
		add(R.kinds[l][0] == kNo ? -1 : R.kinds[l][0]);
		add(R.kinds[l][1] == kNo ? -1 : R.kinds[l][1]);
		add(newKindFor(st, l));
	}
	return n;
}
inline void libertyMaterial(Material& m, uint32_t seed, int target, float amt, int style = -1, bool pool = true) {
	core::Liberty L(amt, seed ^ 0xB2E0u);
	if (!L.on())
		return;
	Rng gk(seed * 0x165667B1u + 0x4C1Bu);  // (lot2012 liane) the engines' own dice
	for (int l = 0; l < kLayers; l++) {
		if (m.a.param[pB(l, B_MUTE)] > 0.5f)
			continue;
		const int kind = static_cast<int>(std::lround(m.a.param[pB(l, B_ENGINE)]));
		if (style >= 0 && target != TG_NOTES && m.a.notes[l] && kind >= 0 && kind < K_COUNT && !singleton(kind) && !relative(kind) &&
		    kind != K_SYNTHI && kind != K_XPANDER && gk.chance(0.6f * clampTo(amt, 0.f, 1.f))) {
			uint8_t ks[K_COUNT];
			const int n = libertyKinds(style, l, pool, ks);
			if (n > 1) {
				int at = gk.below(n);
				if (ks[at] == kind)  // another than its own
					at = (at + 1 + gk.below(n - 1)) % n;
				const int k = ks[at];
				if (k != kind) {
					m.a.param[pB(l, B_ENGINE)] = static_cast<float>(k);
					nativeDefaults(k, m.a.native[l]);
					const Recipe& R = recipe(style);
					loadSoundGen(k, R.sound[k] >= 0 && gk.chance(0.5f) ? R.sound[k] : gk.below(kSoundsPerKind), m.a.native[l], m.level);
					genFmSoften(style, k, m.a.native[l]);
					if (k == K_TANPURA)
						m.a.notes[l] = 1;  // its SA on the root row, as GEN
					int voices = 0;  // no more notes than the engine has voices (the low rows first)
					for (int r = 0; r < kRows; r++)
						if ((m.a.notes[l] >> r) & 1u) {
							if (++voices > kKindVoices[k])
								m.a.notes[l] = static_cast<uint8_t>(m.a.notes[l] & ~(1u << r));
						}
				}
			}
		}
		if (target != TG_SOUND && m.a.notes[l]) {
			bool row[kRows] = {};
			for (int r = 0; r < kRows; r++)
				row[r] = (m.a.notes[l] >> r) & 1u;
			L.rhythm(row, kRows, [](int, int) {});
			uint8_t bits = 0;
			for (int r = 0; r < kRows; r++)
				bits |= row[r] ? static_cast<uint8_t>(1u << r) : 0u;
			if (bits)
				m.a.notes[l] = bits;
			const ParamDef& d = param(pB(l, B_OCTAVE));
			m.a.param[pB(l, B_OCTAVE)] = static_cast<float>(L.octaves(static_cast<int>(std::lround(m.a.param[pB(l, B_OCTAVE)])), static_cast<int>(d.min), static_cast<int>(d.max)));
		}
		if (target != TG_NOTES)
			for (int c : {A_TIMBRE, A_TONE, A_SEND, A_MOVE, A_PAN}) {
				const ParamDef& d = param(pA(l, c));
				m.a.param[pA(l, c)] = L.pull(m.a.param[pA(l, c)], d.min, d.max);
			}
	}
}


/// GEN with a Target (ultime): ALL = generateAll, as before; NOTES = the
/// harmony of a GEN (which layers sound, their chords, their octaves) on what
/// plays; SOUND = the layers' sound and the space of a GEN on what plays (its
/// notes, octaves, modulators, voyage and locks kept). `pool`: GEN may take
/// the engines past the nine of before (a second draw of its own: with
/// `pool` false, GEN is what it was, seed for seed).
/// (r2) `barsShift`: the voyage's steps that many doublings longer (or
/// shorter); 0 = the style's, as before (the same draws).
inline void generate(Material& out, const Material& base, int scene, uint32_t seed, int style, float density, int target = TG_ALL,
                     bool pool = false, int barsShift = 0) {
	if (target != TG_NOTES && target != TG_SOUND) {
		generateAll(out, base, scene, seed, style, density, pool, barsShift);
		return;
	}
	Material tmp;  // on the stack (a few kB): nothing allocated, no state shared between two BRUME
	generateAll(tmp, base, -1, seed, style, density, pool);
	out = base;
	if (target == TG_NOTES) {
		for (int l = 0; l < kLayers; l++) {
			out.a.notes[l] = tmp.a.notes[l];
			std::memcpy(out.a.key[l], tmp.a.key[l], sizeof(out.a.key[l]));
			out.a.param[pB(l, B_OCTAVE)] = tmp.a.param[pB(l, B_OCTAVE)];
		}
		// (v2 FRICHE) FRICHE's rhythm goes with its notes: the gates of the GEN
		// (its macros, the dirt and the space, stay as they play).
		if (isFricheStyle(style) && base.a.pulse.on) {
			for (int l = 0; l < kLayers; l++) {
				out.a.pulse.pat[l] = tmp.a.pulse.pat[l];
				out.a.pulse.div[l] = tmp.a.pulse.div[l];
				out.a.pulse.gate[l] = tmp.a.pulse.gate[l];
				out.a.pulse.filt[l] = tmp.a.pulse.filt[l];
			}
			out.a.pulse.roll = tmp.a.pulse.roll;
		}
		return;
	}
	// SOUND: the generated atmosphere, but the notes, the octaves, the
	// modulators and the voyage of what plays.
	const Recipe& R = recipe(style);
	Rng g(seed * 0x85EBCA6Bu + static_cast<uint32_t>(style) * 31u + 5u);
	out.a = tmp.a;
	{  // (corr3) FRICHE's rhythm goes with its notes: the gates stay, the dirt and the space are the GEN's
		friche::Pulse p = base.a.pulse;
		if (p.on && tmp.a.pulse.on) {
			p.grit = tmp.a.pulse.grit;
			p.low = tmp.a.pulse.low;
			p.metal = tmp.a.pulse.metal;
			p.motion = tmp.a.pulse.motion;
			p.dark = tmp.a.pulse.dark;
		}
		out.a.pulse = p;
	}
	std::memcpy(out.a.name, base.a.name, sizeof(out.a.name));
	for (int l = 0; l < kLayers; l++) {
		out.a.notes[l] = base.a.notes[l];
		std::memcpy(out.a.key[l], base.a.key[l], sizeof(out.a.key[l]));
		out.a.param[pB(l, B_OCTAVE)] = base.a.param[pB(l, B_OCTAVE)];
		out.a.param[pB(l, B_MUTE)] = base.a.param[pB(l, B_MUTE)];
		bool genPlays = tmp.a.notes[l] != 0;
		if (!genPlays && base.a.notes[l]) {
			// It sounds here but not in the GEN: its own controls, a sound of the style for its engine.
			for (int c = 0; c < A_COUNT; c++)
				out.a.param[pA(l, c)] = base.a.param[pA(l, c)];
			for (int c = 0; c < B_COUNT; c++)
				out.a.param[pB(l, c)] = base.a.param[pB(l, c)];
			out.a.filt.model[l] = base.a.filt.model[l];  // (lot2012 filtres) with its Tone
			out.a.filt.reso[l] = base.a.filt.reso[l];
			out.a.filt.xfm[l] = base.a.filt.xfm[l];  // (lot2012 restes3)
			out.a.filt.env[l] = base.a.filt.env[l];
			out.a.filt.shape[l] = base.a.filt.shape[l];  // (29/12)
			int kind = static_cast<int>(std::lround(base.a.param[pB(l, B_ENGINE)]));
			int snd = kind >= K_TAURUS ? newSoundFor(style, kind) : (R.sound[kind] >= 0 && g.chance(0.6f) ? R.sound[kind] : g.below(kSoundsPerKind));
			loadSoundGen(kind, snd, out.a.native[l], base.level);
			genFmSoften(style, kind, out.a.native[l]);  // (lot 0812I)
		}
	}
	for (int m = 0; m < kMods; m++)
		for (int c = 0; c < M_COUNT; c++)
			out.a.param[pM(m, c)] = base.a.param[pM(m, c)];
	for (int s = 0; s < kVoyageSteps; s++) {
		out.a.param[kVoyageDur + s] = base.a.param[kVoyageDur + s];
		out.a.param[kVoyageStep + s] = base.a.param[kVoyageStep + s];
	}
	std::memcpy(out.locks, base.locks, sizeof(out.locks));
	// One column holds the grains and the tape: a column that takes one
	// another holds keeps its engine of before.
	for (int l = 0; l < kLayers; l++) {
		int k = static_cast<int>(std::lround(out.a.param[pB(l, B_ENGINE)]));
		if (!singleton(k))
			continue;
		for (int o = 0; o < kLayers; o++)
			if (o != l && std::lround(out.a.param[pB(o, B_ENGINE)]) == k) {
				int keep = static_cast<int>(std::lround(base.a.param[pB(l, B_ENGINE)]));
				if (keep == k)
					keep = singleton(kHomeKind[l]) ? K_MANGROVE : kHomeKind[l];
				out.a.param[pB(l, B_ENGINE)] = static_cast<float>(keep);
				std::memcpy(out.a.native[l], base.a.native[l], sizeof(out.a.native[l]));
				break;
			}
	}
}

/// (lot 0812B couleur, B5) BRUME clearer and wider (analyse 0712, m_brume 3.2: 28
/// engines of 30 under 1.5 % above 4 kHz; 18 styles of 20 between -7.6 and
/// -17.6 dB side / mid, SHIMMER and AMBIENT among the narrowest). The upper
/// layers of a BRUME style (not FRICHE's, not the hard ones) after the draw:
/// their Tone a little more open (+0.1, the dark ones +0.05: about 2/3 of an
/// octave on the low-pass), and a chorus insert
/// (JUNO, slot A when free) on one of them, two from density 0.5 (their copies
/// apart left and right). The deepest layer stays as drawn: the low end mono
/// and as dark as it was. Its own dice: the draws of before stay; the GEN's
/// level (GenTrim) brings the whole back to its target. (Spread +0.2 was tried:
/// its detune made GenTrim land 0.9 LU lower, r2_brume_gen test; left as drawn.) The JUNO a GEN put
/// carries WIDTH kGenJunoWidth: the next GEN takes it away first (a GEN keeps
/// the inserts of before); one the hand put or moved stays.
constexpr float kGenJunoWidth = 0.96f;
constexpr int kBedHall = 2;      // (corr melodie, M14) LgHallB (kRevSteps)
inline bool genJuno(const core::InsertState& ins) {
	return ins.fx == core::IFX_JUNO && std::fabs(ins.p[core::IFX_JUNO][2] - kGenJunoWidth) < 1e-4f;
}
inline void colour(Atmos& a, uint8_t plays, int bass, int style, float density, uint32_t seed) {
	for (int l = 0; l < kLayers; l++)
		if (genJuno(a.layerIns[l])) {
			a.layerIns[l].fx = core::IFX_NONE;
			a.layerIns[l].p[core::IFX_JUNO][2] = core::insertSpec(core::IFX_JUNO).p[2].def;
		}
	if (isFricheStyle(style) || brumeHard(style))
		return;
	Rng gc(seed * 0x9E3779B1u + static_cast<uint32_t>(style) * 211u + 0xC01u);
	const bool dark = style == ST_DEEP || style == ST_DARK;
	const bool slow = style == ST_PSYCHILL || style == ST_AMBIENT || style == ST_DAWN || style == ST_CHOIR || style == ST_SHIMMER || style == ST_DEEP;
	int upper[kLayers], n = 0;
	for (int l = 0; l < kLayers; l++) {
		if (!((plays >> l) & 1) || l == bass)
			continue;
		float& tone = a.param[pA(l, A_TONE)];
		tone = clampTo(tone + (dark ? 0.05f : 0.1f), 0.f, 0.95f > tone ? 0.95f : tone);
		if (a.layerIns[l].fx == core::IFX_NONE)
			upper[n++] = l;
	}
	int want = density >= 0.5f ? 2 : 1;
	for (int k = 0; k < want && n > 0; k++) {
		int i = gc.below(n);
		const int l = upper[i];
		upper[i] = upper[--n];
		core::InsertState& ins = a.layerIns[l];
		ins.fx = core::IFX_JUNO;
		ins.mix = 1.f;
		float* q = ins.p[core::IFX_JUNO];
		q[0] = slow ? 0.f : 1.f;          // MODE: I (0.55 Hz) for the slow beds, II (0.9 Hz)
		q[1] = gc.range(0.35f, 0.55f);    // SPEED: a little under the Juno's own, at most it
		q[2] = kGenJunoWidth;             // WIDTH: the two copies apart (the GEN's mark)
	}
}

/// (corr melodie, M11) The styles where a bass plays in the rack (the club ones): the
/// bed under 120 Hz took 15 to 95 % of BRUME's energy there, in the bass's band. A GEN
/// of them puts a low shelf of -15 dB at 150 Hz (EQ insert, a free slot) on every layer
/// that plays; the EQ a GEN put (its mark: LOW at kGenCutHz, -15 dB) goes at the next GEN.
/// (corr melodie, M15) FRICHE's hard styles (INDUS, TEKNO, HARD, HARDTEK, HARDCORE): a
/// GEN of them is aimed this much over Gen Lvl. They played at the beds' level (-25 LUFS
/// shown; -21.6 to -24.4 measured) under the rack's kicks, which they should stand by
/// (-20 LUFS). Their pulse's DEPTH comes up too (friche::genPulse).
inline bool fricheHard(int style) {
	return style == ST_INDUS || style == ST_TEKNO || style == ST_HARD || style == ST_HARDTEK || style == ST_HARDCORE;
}
constexpr float kFricheHardDb = 4.5f;
inline float fricheHardDb(int style) { return fricheHard(style) ? kFricheHardDb : 0.f; }
inline bool clubStyle(int style) {
	switch (style) {
		case ST_DUB: case ST_BGOA: case ST_FULLON: case ST_TRIBE: case ST_BDARKPSY: case ST_BHITECH: case ST_BTEKNO:
		case ST_BHARDTEK: case ST_BHRDTECHN: case ST_BHARDCORE: case ST_BMENTAL: case ST_BACIDCORE: case ST_BTECHNO: return true;
		case ST_BHOUSE: return true;  // (corr2 melodie, M15)
		default: return false;
	}
}
constexpr float kGenCutHz = 0.572f;  // core::insdyn::eqLowHz: 150 Hz (100 Hz left 4 to 62 % under 120 Hz)
constexpr float kGenCutQ = 0.f;  // core::insdyn::eqQ: 0.3
inline bool genCut(const core::InsertState& ins, bool second) {
	const float* e = ins.p[core::IFX_EQ];
	return (second ? ins.fx2 : ins.fx) == core::IFX_EQ && e[0] == 0.f && std::fabs(e[1] - kGenCutHz) < 1e-4f;
}
/// (corr melodie, M14) GOA and FULL-ON hissed: 10 to 47 % of their energy over 6 kHz
/// (HI-TECH, their neighbour: 0 to 2.4 %), every time from a PPG layer at its Tone
/// open (0.93 to 0.95; the wavetables' top). A GEN of them closes a PPG's Tone to
/// kHissTone at most; the other engines as drawn.
constexpr float kHissTone = 0.6f;
inline void tameHiss(Atmos& a, uint8_t plays, int style) {
	if (style != ST_BGOA && style != ST_FULLON)
		return;
	for (int l = 0; l < kLayers; l++)
		if (((plays >> l) & 1) && static_cast<int>(std::lround(a.param[pB(l, B_ENGINE)])) == K_WAVE && a.param[pA(l, A_TONE)] > kHissTone)
			a.param[pA(l, A_TONE)] = kHissTone;
}
inline void bassCut(Atmos& a, uint8_t plays, int bass, int style) {
	for (int l = 0; l < kLayers; l++) {
		core::InsertState& ins = a.layerIns[l];
		if (genCut(ins, false))
			ins.fx = core::IFX_NONE;
		if (genCut(ins, true))
			ins.fx2 = core::IFX_NONE;
	}
	if (!clubStyle(style))
		return;
	for (int l = 0; l < kLayers; l++) {
		if (!((plays >> l) & 1))
			continue;
		core::InsertState& ins = a.layerIns[l];
		const bool second = ins.fx != core::IFX_NONE;
		if (second && ins.fx2 != core::IFX_NONE)
			continue;  // both slots taken: the hand's
		(second ? ins.fx2 : ins.fx) = core::IFX_EQ;
		(second ? ins.mix2 : ins.mix) = 1.f;
		float* e = ins.p[core::IFX_EQ];
		e[0] = 0.f;  // LOW -15 dB
		e[1] = kGenCutHz;
		for (int i = 2; i < 7; i++)
			e[i] = 0.5f;  // MID, HIGH flat
		// The deepest layer and the low engines (Subharm, Rumble, Hum: their subs kept 27 to
		// 62 % of the energy under 120 Hz through the shelf alone): MID -15 dB at 150 Hz too, wide (Q 0.3).
		const int kind = static_cast<int>(std::lround(a.param[pB(l, B_ENGINE)]));
		if (l == bass || kind == K_SUBHARM || kind == K_RUMBLE || kind == K_HUM) {
			e[2] = 0.f;
			e[3] = 0.f;
			e[4] = kGenCutQ;
		}
	}
}

// --- (corrfiltres, S7) THE REGISTER OF A GEN ----------------------------------------------
// Some GEN stayed 10 to 15 dB under the others (DUB, HOUSE), GenTrim and LEVEL at their top.
// Not the engine alone: the club styles put a shelf of -15 dB at 150 Hz on every layer
// (bassCut), and what was drawn at 65 to 130 Hz went with it (SMR at C2: -35 LUFS as it is,
// -48 through the shelf, -58 on the deepest layer). So the octave is drawn knowing what the
// engine gives there: when all that plays cannot reach the level, the layer that gains the most
// goes up an octave (the same notes of the scale, the same chord), before anything is heard.
/// What an engine gives (LUFS, one note, LEVEL 0.7, the mean of its four sounds) at C2, C3, C4,
/// C5: as it is, through bassCut's shelf, through the shelf and the bell of the deepest layer.
constexpr int8_t kRegister[K_COUNT][3][4] = {
	{{-29, -27, -27, -29}, {-36, -33, -29, -29}, {-48, -44, -38, -35}},  // MANGROVE
	{{-28, -27, -26, -26}, {-34, -31, -27, -27}, {-45, -40, -34, -31}},  // EASEL
	{{-32, -34, -37, -40}, {-38, -39, -39, -40}, {-48, -49, -48, -46}},  // SOLINA
	{{-33, -32, -31, -34}, {-38, -37, -33, -34}, {-47, -47, -44, -42}},  // PS3100
	{{-38, -35, -31, -32}, {-52, -45, -34, -33}, {-61, -58, -48, -42}},  // SMR
	{{-99, -99, -99, -99}, {-99, -99, -99, -99}, {-99, -99, -99, -99}},  // GRAINS (it treats a SOURCE)
	{{-28, -29, -28, -28}, {-30, -30, -29, -28}, {-36, -36, -34, -32}},  // PLONK
	{{-36, -35, -34, -34}, {-43, -40, -37, -35}, {-52, -48, -44, -42}},  // SISTERS
	{{-99, -99, -99, -99}, {-99, -99, -99, -99}, {-99, -99, -99, -99}},  // TAPE (it treats a SOURCE)
	{{-24, -24, -24, -25}, {-33, -30, -27, -26}, {-43, -42, -38, -33}},  // TAURUS
	{{-28, -27, -26, -26}, {-35, -30, -27, -26}, {-47, -41, -35, -31}},  // FM
	{{-28, -27, -27, -28}, {-32, -30, -28, -28}, {-39, -36, -33, -33}},  // WAVE
	{{-99, -99, -99, -99}, {-99, -99, -99, -99}, {-99, -99, -99, -99}},  // MIMEO (it treats a SOURCE)
	{{-29, -29, -29, -30}, {-30, -30, -30, -31}, {-32, -32, -32, -33}},  // NATURE
	{{-30, -29, -29, -29}, {-32, -30, -30, -29}, {-38, -36, -36, -36}},  // ADDITIVE
	{{-29, -28, -28, -28}, {-30, -29, -28, -28}, {-38, -36, -35, -35}},  // VOX
	{{-32, -31, -29, -31}, {-38, -36, -33, -33}, {-50, -48, -45, -44}},  // SUBHARM
	{{-28, -28, -27, -27}, {-32, -30, -28, -27}, {-41, -37, -33, -30}},  // FEEDBACK
	{{-31, -29, -29, -28}, {-37, -33, -30, -28}, {-47, -41, -36, -33}},  // METAL
	{{-29, -28, -27, -26}, {-32, -28, -27, -26}, {-44, -37, -32, -29}},  // SHEPARD
	{{-26, -25, -24, -24}, {-36, -30, -26, -24}, {-48, -42, -36, -30}},  // RUMBLE
	{{-29, -28, -28, -28}, {-38, -37, -36, -36}, {-50, -48, -47, -46}},  // HUM
	{{-30, -28, -28, -28}, {-38, -35, -30, -28}, {-48, -47, -41, -36}},  // LYRA
	{{-26, -26, -26, -27}, {-27, -27, -27, -27}, {-33, -31, -30, -30}},  // SPECTRAL
	{{-28, -28, -28, -28}, {-28, -28, -28, -28}, {-32, -32, -32, -32}},  // STORM
	{{-31, -28, -25, -23}, {-34, -29, -25, -23}, {-45, -37, -30, -26}},  // TANPURA
	{{-32, -31, -29, -28}, {-45, -40, -32, -29}, {-56, -53, -44, -37}},  // CHAOS
	{{-30, -29, -28, -27}, {-35, -32, -29, -27}, {-44, -40, -36, -33}},  // XPANDER
	{{-30, -31, -29, -29}, {-39, -40, -32, -29}, {-53, -53, -45, -38}},  // BINAURAL
	{{-25, -25, -24, -24}, {-30, -27, -25, -24}, {-40, -36, -32, -28}},  // SYNTHI
	{{-30, -30, -30, -30}, {-34, -32, -31, -30}, {-44, -39, -36, -34}},  // BASCHET
	{{-30, -30, -30, -30}, {-34, -32, -31, -30}, {-44, -39, -36, -34}},  // SCANNED
	{{-30, -30, -30, -30}, {-34, -32, -31, -30}, {-44, -39, -36, -34}},  // ANS
	{{-30, -30, -30, -30}, {-34, -32, -31, -30}, {-44, -39, -36, -34}},  // DRONECMD
	{{-30, -30, -30, -30}, {-34, -32, -31, -30}, {-44, -39, -36, -34}},  // RESONA/ (lot 2412 moteurs 2)
	{{-30, -30, -30, -30}, {-34, -32, -31, -30}, {-44, -39, -36, -34}},  // FOURSES (lot 2512, circuits)
	{{-30, -30, -30, -30}, {-34, -32, -31, -30}, {-44, -39, -36, -34}},  // WEIRD
};
inline float registerDb(int kind, int cut, float semis) {  // semis from C4
	const int8_t* t = kRegister[kind][cut];
	const float x = clampTo(semis / 12.f + 2.f, -1.f, 3.f);
	const int i = x < 0.f ? 0 : x >= 2.f ? 2 : static_cast<int>(x);
	return static_cast<float>(t[i]) + (x - static_cast<float>(i)) * static_cast<float>(t[i + 1] - t[i]);
}
/// The energy layer `l` can give, its octave moved by `up`, its LEVEL where GenTrim may take it (`lift`).
inline double layerReach(const Atmos& a, int l, const theory::Scale& scale, int root, int up, bool lift) {
	const int kind = static_cast<int>(std::lround(clampTo(a.param[pB(l, B_ENGINE)], 0.f, K_COUNT - 1.f)));
	const core::InsertState& ins = a.layerIns[l];
	const int cut = genCut(ins, false) || genCut(ins, true) ? (ins.p[core::IFX_EQ][2] == 0.f ? 2 : 1) : 0;
	const int oct = static_cast<int>(std::lround(a.param[pB(l, B_OCTAVE)])) + up;
	const bool partials = a.param[pG(G_TUNING)] > 0.5f;
	const int bank = a.param[pB(l, B_BANK)] > 0.5f ? 1 : 0;
	double e = 0.0;
	for (int r = 0; r < kRows; r++)
		if ((a.notes[l] >> r) & 1u) {
			const float st = 12.f * std::log2(padHz(scale, root, l, oct, r, partials, bank) / kC4Hz);
			e += std::pow(10.0, 0.1 * registerDb(kind, cut, st));
		}
	const float level = std::max(a.param[pA(l, A_LEVEL)], 0.05f);
	const double to = lift ? std::min(1.0, 2.0 * level) : level;  // +12 dB (GenTrim::kMaxUp), 1 at most
	return e * std::pow(to / 0.7, 4.0);
}
/// That estimate (LUFS), 70 GEN: those heard under -30 were at -37 and -40, the others at -31 and
/// over. Under kReachLow the octaves move, until kReachLufs; the other GEN stay as they were.
constexpr float kReachLow = -32.f, kReachLufs = -24.f;
/// `a` as a GEN drew it (its notes and octaves; the layers of `keep` are the player's, never moved).
inline void raiseRegister(Atmos& a, const theory::Scale& scale, int root, uint8_t keep) {
	int moved[kLayers] = {};
	for (int turn = 0; turn < 2 * kLayers; turn++) {
		double all = 0.0, best = 0.0;
		int who = -1;
		for (int l = 0; l < kLayers; l++) {
			if (!a.notes[l] || a.param[pB(l, B_MUTE)] > 0.5f)
				continue;
			const bool kept = (keep >> l) & 1;
			const double now = layerReach(a, l, scale, root, 0, !kept);
			all += now;
			const int kind = static_cast<int>(std::lround(a.param[pB(l, B_ENGINE)]));
			if (kept || relative(kind) || moved[l] >= 2 || a.param[pB(l, B_OCTAVE)] > 1.5f)
				continue;
			const double gain = layerReach(a, l, scale, root, 1, true) - now;
			if (gain > best && gain > 0.5 * now) {
				best = gain;
				who = l;
			}
		}
		if (all >= std::pow(10.0, 0.1 * (turn ? kReachLufs : kReachLow)))
			return;
		if (who < 0) {
			// Still short (DUB: an SMR two octaves up, a Mangrove under the wide bell of the deepest
			// layer, which hides what an octave gives): that layer goes two octaves up, where it is no
			// longer the deep one: its bell goes, the shelf stays.
			for (int l = 0; l < kLayers; l++) {
				core::InsertState& ins = a.layerIns[l];
				float* e = ins.p[core::IFX_EQ];
				if (!a.notes[l] || ((keep >> l) & 1) || relative(static_cast<int>(std::lround(a.param[pB(l, B_ENGINE)]))) ||
				    !(genCut(ins, false) || genCut(ins, true)) || e[2] != 0.f)
					continue;
				a.param[pB(l, B_OCTAVE)] = std::min(2.f, a.param[pB(l, B_OCTAVE)] + static_cast<float>(2 - moved[l]));
				e[2] = e[3] = e[4] = 0.5f;
			}
			return;
		}
		a.param[pB(who, B_OCTAVE)] += 1.f;
		moved[who]++;
	}
}

/// (lot 30) The PS-3100 of a GEN is heard: its low-pass (TIMBRE on the cutoff of its sound) at the lowest
/// note of the layer at least. Under it, 20 dB an octave are lost: Dark and Choir came out at -28 to
/// -70 LUFS. TIMBRE goes up, the sound stays. `was`: a MUTATE, the layers it left as they were stay.
inline void openPs3100(Atmos& a, const theory::Scale& scale, int root, uint8_t keep, const Atmos* was = nullptr) {
	const bool partials = a.param[pG(G_TUNING)] > 0.5f;
	for (int l = 0; l < kLayers; l++) {
		if (!a.notes[l] || ((keep >> l) & 1) || std::lround(a.param[pB(l, B_ENGINE)]) != K_PS3100)
			continue;
		float& timbre = a.param[pA(l, A_TIMBRE)];
		const float cut = a.native[l][ps3100::CUTOFF_PARAM];
		if (was && was->native[l][ps3100::CUTOFF_PARAM] == cut && was->param[pA(l, A_TIMBRE)] == timbre)
			continue;
		float hz = 1e9f;
		for (int r = 0; r < kRows; r++)
			if ((a.notes[l] >> r) & 1u)
				hz = std::min(hz, padHz(scale, root, l, static_cast<int>(std::lround(a.param[pB(l, B_OCTAVE)])), r, partials, a.param[pB(l, B_BANK)] > 0.5f ? 1 : 0));
		const float least = 1.f + std::log2(hz * 1.1f / ps3100::kCutoffTop) / ps3100::kCutoffOctaves;  // the knob there
		timbre = clampTo(std::max(timbre, 0.5f + (least - cut) / 0.8f), 0.f, 1.f);  // Ps3100Layer::params()
	}
}

/// (lot2012 filtres) The layer's own filter (LayerFilt.hpp) a GEN draws, past its
/// Tone, with its own dice (every draw of before stays as it was): mostly the Tone;
/// sometimes a warm low-pass of the classics (BRUME: 1 in 4), a darker, more
/// resonant one for FRICHE (1 in 3). Never the deepest layer (its low end as
/// drawn), never MS-20 nor WASP (the two dearest on the CPU).
inline void genFilter(Atmos& a, int l, bool deepest, int style, uint32_t seed) {
	Rng gf(seed * 0x3C6EF372u + static_cast<uint32_t>(style) * 173u + static_cast<uint32_t>(l) * 29u + 0x4C46u);
	a.filt.model[l] = 0.f;
	a.filt.reso[l] = core::kOwnFilterReso;
	const bool fr = isFricheStyle(style);
	a.filt.shape[l].rest();
	if (!deepest) {  // (29/12) its shape, with its own dice too: a filter that opens at each note; for FRICHE a dirt or a fold
		namespace sh = core::shape;
		Rng gs(seed * 0x51ED270Bu + static_cast<uint32_t>(style) * 211u + static_cast<uint32_t>(l) * 37u + 0x5348u);
		sh::Set& s = a.filt.shape[l];
		if (gs.chance(fr ? 0.3f : 0.2f)) {
			s.v[sh::SH_FAMT] = gs.range(0.15f, 0.45f) * (gs.chance(0.25f) ? -1.f : 1.f);
			s.v[sh::SH_FATK] = fr ? gs.range(0.f, 0.3f) : gs.range(0.3f, 0.7f);
			s.v[sh::SH_FDEC] = fr ? gs.range(0.3f, 0.6f) : gs.range(0.5f, 0.85f);
			s.v[sh::SH_FSUS] = gs.range(0.1f, 0.6f);
			s.v[sh::SH_FREL] = gs.range(0.4f, 0.7f);
		}
		if (fr && gs.chance(0.25f)) {
			s.v[sh::SH_DTYPE] = static_cast<float>(gs.below(core::drive::kTypes));
			s.v[sh::SH_DRIVE] = gs.range(0.15f, 0.4f);
			s.v[sh::SH_DPLACE] = gs.chance(0.5f) ? 1.f : 0.f;
		}
		if (gs.chance(fr ? 0.2f : 0.08f)) {
			s.v[sh::SH_FTYPE] = static_cast<float>(gs.below(core::drive::FO_COUNT));
			s.v[sh::SH_FOLD] = gs.range(0.1f, 0.35f);
			s.v[sh::SH_FSYM] = gs.range(-0.4f, 0.4f);
		}
	}
	if (deepest || !gf.chance(fr ? 0.33f : 0.25f))
		return;
	// The steps of core::kOwnFilterSteps.
	// (corrfiltres) + NOTCH, MORPH; for FRICHE COMB-, VOWEL, SCREAM, SYNTHI.
	static const int kSoft[9] = {1, 5, 7, 8, 9, 11, 17, core::OF_NOTCH, core::OF_MORPH};  // LADDER SEM JUPITER PROPHET POLYSIX LOPASS G CLEAN 24
	static const int kHard[10] = {2, 1, 4, 10, 15, 7, core::OF_COMBM, core::OF_VOWEL, core::OF_SCREAM, core::OF_SYNTHI};  // 303 LADDER POLIVOKS ODYSSEY BELGRAD JUPITER
	a.filt.model[l] = static_cast<float>(fr ? kHard[gf.below(10)] : kSoft[gf.below(9)]);
	a.filt.reso[l] = std::min(fr ? gf.range(0.25f, 0.65f) : gf.range(0.1f, 0.45f), core::genfilter::resoTop(static_cast<int>(a.filt.model[l])));
}
/// (lot2012 filtres) MUTATE on a layer: its RESO nudged where it has a model, and
/// now and then (with the amount) another model; the Tone stays the Tone but for a
/// rare draw. Its own dice (`salt`): the draws of before stay.
inline void mutateFilter(Atmos& a, const Atmos& anchor, int l, float amount, uint32_t salt) {
	Rng gs(salt * 0x3C6EF35Fu + static_cast<uint32_t>(l) * 97u + 0x5348u);  // (29/12) its shape
	a.filt.shape[l] = anchor.filt.shape[l];
	core::shape::mutate(a.filt.shape[l], amount, [&gs] { return gs.range(0.f, 1.f); });
	Rng gf(salt * 0x2545F491u + static_cast<uint32_t>(l) * 131u + 0x4C46u);
	int m = core::ownFilterModel(anchor.filt.model[l]);
	static const int kSoft[7] = {1, 5, 7, 8, 9, 11, 17};
	if (m == 0) {
		if (gf.chance(0.08f * amount)) {
			a.filt.model[l] = static_cast<float>(kSoft[gf.below(7)]);
			a.filt.reso[l] = gf.range(0.1f, 0.4f);
		}
		return;
	}
	if (gf.chance(0.2f * amount))
		a.filt.model[l] = static_cast<float>(kSoft[gf.below(7)]);
	a.filt.reso[l] = clampTo(anchor.filt.reso[l] + gf.around(0.f, 0.15f * amount), 0.f, 0.85f);
	a.filt.reso[l] = core::genfilter::drawnReso(static_cast<int>(a.filt.model[l]), anchor.filt.reso[l], a.filt.reso[l]);  // (corrfiltres)
}

inline void generateAll(Material& out, const Material& base, int scene, uint32_t seed, int style, float density, bool pool, int barsShift) {
	const Recipe& R = recipe(style);
	Rng g(seed * 2654435761u + static_cast<uint32_t>(style) * 97u + 13u);
	Rng g2(seed * 0x27D4EB2Fu + static_cast<uint32_t>(style) * 61u + 3u);  // (ultime) the new engines' own draw
	density = clampTo(density, 0.f, 1.f);
	out = base;
	Atmos& a = out.a;
	bool partials = a.param[pG(G_TUNING)] > 0.5f;
	// Every control of the atmosphere to its default, but the field's tuning and Freeze.
	float tuning = a.param[pG(G_TUNING)], fz = a.param[pG(G_FREEZE_SIZE)], fr = a.param[pG(G_FREEZE_RELEASE)];
	for (int i = 0; i < kParamCount; i++)
		if (param(i).atmos && !(i >= kBBase && i < kModBase && (i - kBBase) % B_COUNT == B_ENGINE))
			a.param[i] = param(i).def;
	a.param[pG(G_TUNING)] = tuning;
	a.param[pG(G_FREEZE_SIZE)] = fz;
	a.param[pG(G_FREEZE_RELEASE)] = fr;
	std::snprintf(a.name, sizeof(a.name), "%s", styleName(style));
	for (char* c = a.name + 1; *c; c++)
		*c = static_cast<char>(*c >= 'A' && *c <= 'Z' ? *c - 'A' + 'a' : *c);
	// Which columns play: as many as the density says, drawn by their chance.
	int want = R.layersMin + static_cast<int>(std::lround(density * (R.layersMax - R.layersMin) + g.around(0.f, 0.45f)));
	want = want < R.layersMin ? R.layersMin : (want > R.layersMax ? R.layersMax : want);
	uint8_t plays = 0;
	for (int n = 0; n < want; n++) {
		float sum = 0.f;
		for (int l = 0; l < kLayers; l++)
			sum += (plays >> l) & 1 ? 0.f : R.chance[l];
		float x = g.uni() * sum;
		for (int l = 0; l < kLayers; l++) {
			if ((plays >> l) & 1)
				continue;
			x -= R.chance[l];
			if (x <= 0.f) {
				plays |= static_cast<uint8_t>(1u << l);
				break;
			}
		}
	}
	if (!plays)
		plays = 1;
	// The deepest column that plays carries the root.
	int bass = -1;
	for (int l : {0, 3, 7, 5, 1, 2, 6, 4})
		if ((plays >> l) & 1) {
			bass = l;
			break;
		}
	const float* w = partials ? R.partW : R.rowW;
	for (int l = 0; l < kLayers; l++) {
		a.notes[l] = 0;
		std::memset(a.key[l], 0, sizeof(a.key[l]));  // (2026-12-01) GEN writes on the field
		if (!((plays >> l) & 1)) {
			a.param[pB(l, B_ENGINE)] = base.a.param[pB(l, B_ENGINE)];  // its engine and sound stay
			continue;
		}
		// Its engine: the column's first, sometimes its second.
		int kind = R.kinds[l][0];
		if (R.kinds[l][1] != kNo && g.chance(0.35f))
			kind = R.kinds[l][1];
		// (ultime) Every engine: sometimes the column's new one (its own draw).
		bool fresh = false;
		if (pool) {
			int alt = newKindFor(style, l);
			if (alt >= 0 && g2.chance(0.4f)) {
				kind = alt;
				fresh = true;
			}
		}
		// (LOT0312) The Synthi AKS in the column some styles give it (its own draw:
		// where it does not come, GEN draws what it drew).
		Rng gy(seed * 0x9E3779B1u + static_cast<uint32_t>(style) * 131u + static_cast<uint32_t>(l) * 7u + 11u);
		int synPatch = pool ? synthiPatchFor(style, l) : -1;
		if (synPatch >= 0 && gy.chance(0.35f))
			kind = K_SYNTHI;
		// (lot 2412, moteurs) The engines of the lot: their own draw too.
		Rng gm(seed * 0x85EBCA6Bu + static_cast<uint32_t>(style) * 197u + static_cast<uint32_t>(l) * 13u + 0x2412u);
		const int newest = pool ? lot2412KindFor(style, l) : -1;
		if (newest >= 0 && kind != K_SYNTHI && gm.chance(0.4f))
			kind = newest;
		a.param[pB(l, B_ENGINE)] = static_cast<float>(kind);
		// Its sound: the style's, or another of the engine's four.
		nativeDefaults(kind, a.native[l]);
		int snd = R.sound[kind] >= 0 && g.chance(0.6f) ? R.sound[kind] : g.below(kSoundsPerKind);
		if (fresh && g2.chance(0.7f))
			snd = newSoundFor(style, kind);
		if (kind == newest)
			snd = gm.below(kSoundsPerKind);
		loadSoundGen(kind, snd, a.native[l], base.level);
		genFmSoften(style, kind, a.native[l]);  // (lot 0812I)
		if (kind == K_ANS)  // (lot 2412) a plate of its own
			a.native[l][ans::AN_IMAGE] = static_cast<float>(gm.below(ans::kImages));
		if (kind == K_FOURSES)  // (lot 2512, circuits) back in place every 1, 2 or 4 turns: in tune
			a.native[l][fourses::FO_LOCK] = static_cast<float>(gm.below(3));
		if (kind == K_WEIRD) {  // (lot 2512, circuits) intervals that agree, the shake by the tempo or by the note
			static const int8_t kWay[8] = {-12, -7, -5, 0, 5, 7, 12, 12}, kJump[6] = {0, 5, 7, 12, 12, 19};
			a.native[l][weird::WE_WACKY] = kWay[gm.below(8)];
			a.native[l][weird::WE_MEET] = static_cast<float>(gm.below(4));
			a.native[l][weird::WE_ZANY] = static_cast<float>(gm.chance(0.2f) ? 9 : 1 + gm.below(6));
			a.native[l][weird::WE_JUMP] = kJump[gm.below(6)];
		}
		if (kind == K_RESONA) {  // (lot 2412 moteurs 2) its model, its strikes
			a.native[l][resona::RE_MODEL] = static_cast<float>(gm.below(moteurs::rings::kModelsOld));
			a.native[l][resona::RE_STRIKE] = static_cast<float>(1 + gm.below(5));
			a.native[l][resona::RE_BREATH] = gm.chance(0.5f) ? 0.15f + 0.4f * gm.uni() : 0.f;
			if (base.level)  // (lot 27)
				a.native[l][kSoundLevelSlot] = resonaTrimDb(a.native[l]);
		}
		if (kind == K_SYNTHI)
			synthidrone::genPins(gy, a.native[l], synPatch);  // its patch and pins
		if (kind == K_XPANDER)  // (lot 0412 rares2) a matrix that plays (its own dice: the draws above stay)
			xpander::genMatrix(a.native[l], seed * 0x2C1B3C6Du + static_cast<uint32_t>(style) * 977u + static_cast<uint32_t>(l) * 31u + 0x58504Du,
			                   style == ST_RISE ? 0.7f : style == ST_PSYCHILL ? 0.6f : style == ST_DEEP ? 0.4f : 0.5f);
		// Its notes.
		uint8_t m = 0;
		if (l == bass)
			m = static_cast<uint8_t>(1u | (g.chance(0.45f) ? 2u : 0u));
		else if (relative(kind))
			m = static_cast<uint8_t>(1u | (g.chance(0.3f) ? 4u : 0u));
		else {
			int n = 1 + static_cast<int>(std::lround(density * 1.6f + g.around(0.f, 0.6f)));
			n = n < 1 ? 1 : (n > 3 ? 3 : n);
			n = n > kKindVoices[kind] ? kKindVoices[kind] : n;
			float wl[kRows];
			for (int r = 0; r < kRows; r++)
				wl[r] = w[r] * (r == 0 ? 0.5f : 1.f);  // an upper layer: its root less often
			for (int k = 0; k < n; k++) {
				int r = drawRow(g, wl, m);
				if (r >= 0)
					m |= static_cast<uint8_t>(1u << r);
			}
		}
		if (kind == K_TANPURA)
			m = 1;  // (lot 0312) the tanpura on the tonic: its SA is the root row
		a.notes[l] = m ? m : 1;
		// Its controls.
		bool noise = kind == K_SISTERS || kind == K_SMR;
		a.param[pA(l, A_LEVEL)] = clampTo(l == bass ? R.level + 0.08f : g.around(noise ? R.level - 0.15f : R.level - 0.04f, 0.06f), 0.15f, 0.8f);
		a.param[pA(l, A_TIMBRE)] = clampTo(g.around(R.timbre, 0.1f), 0.f, 1.f);
		a.param[pA(l, A_TONE)] = clampTo(g.around(R.tone, R.toneSpread), 0.15f, 0.98f);
		a.param[pA(l, A_ATTACK)] = clampTo(g.around(R.swell, 0.08f), 0.f, 1.f);
		a.param[pA(l, A_RELEASE)] = clampTo(g.around(R.release, 0.06f), 0.f, 1.f);
		a.param[pA(l, A_SEND)] = clampTo(g.around(R.send, 0.1f), 0.f, 1.f);
		a.param[pA(l, A_MOVE)] = clampTo(g.around(R.move, 0.1f), 0.f, 1.f);
		a.param[pA(l, A_PAN)] = clampTo(kHomePan[l] + g.around(0.f, 0.15f), -1.f, 1.f);
		a.param[pB(l, B_OCTAVE)] = static_cast<float>(l == bass ? R.bassOct : ((kind == K_SOLINA || kind == K_PS3100) && g.chance(0.5f) ? R.upOct : 0));
		a.param[pB(l, B_SPREAD)] = clampTo(g.around(0.3f, 0.15f), 0.f, 1.f);
		a.param[pB(l, B_POSITION)] = clampTo(g.around(0.5f, 0.15f), 0.f, 1.f);
		if (relative(kind))
			a.param[pB(l, B_FEED)] = clampTo(g.around(0.5f, 0.1f), 0.f, 1.f);
		genFilter(a, l, l == bass, style, seed);  // (lot2012 filtres) its own dice: the draws of before stay
		// Its modulator.
		a.param[pM(l, M_RATE)] = clampTo(g.range(R.rateLo, R.rateHi), 0.f, 1.f);
		a.param[pM(l, M_DEPTH)] = clampTo(g.around(R.depth, 0.1f), 0.f, 1.f);
		a.param[pM(l, M_SHAPE)] = static_cast<float>(pickShape(g, R.shapes));
		a.param[pM(l, M_LAYER)] = static_cast<float>(l);
		a.param[pM(l, M_TARGETS)] = static_cast<float>(R.targets[g.below(3)]);
	}
	// One column at a time holds the grains and the tape: a column that does
	// not play gives one up to the column that takes it.
	for (int l = 0; l < kLayers; l++) {
		if ((plays >> l) & 1)
			continue;
		int k = static_cast<int>(std::lround(a.param[pB(l, B_ENGINE)]));
		if (!singleton(k))
			continue;
		bool taken = false;
		for (int o = 0; o < kLayers; o++)
			taken = taken || (o != l && ((plays >> o) & 1) && std::lround(a.param[pB(o, B_ENGINE)]) == k);
		if (taken) {
			int home = singleton(kHomeKind[l]) ? K_MANGROVE : kHomeKind[l];
			a.param[pB(l, B_ENGINE)] = static_cast<float>(home);
			nativeDefaults(home, a.native[l]);
		}
	}
	// The space.
	a.param[pG(G_REV_DECAY)] = clampTo(R.revDecay >= 0.97f ? 0.9f + 0.08f * g.uni() : g.around(R.revDecay, 0.05f), 0.f, 1.f);
	a.param[pG(G_REV_SIZE)] = static_cast<float>(R.revProg);
	// (corr melodie, M14) AMBIENT and SHIMMER drew PercPlt, and the 224's three plates
	// (VocPlate, PercPlt, CnstPlt) come out mono in Space (A+B = C+D: width 0.000 on noise,
	// the halls 0.99): their tail, 2 to 58 times the dry, made the beds mono (0.01 to 0.10).
	// A hall for them (LgHallB, the big beds'); the program stays the hand's after.
	if (style == ST_AMBIENT || style == ST_SHIMMER)
		a.param[pG(G_REV_SIZE)] = static_cast<float>(kBedHall);
	a.param[pG(G_SHIMMER)] = clampTo(g.around(R.shimmer, 0.05f), 0.f, 1.f);
	a.param[pG(G_REV_RETURN)] = clampTo(g.around(R.revReturn, 0.05f), 0.f, 1.f);
	a.param[pG(G_ECHO_TIME)] = clampTo(g.around(R.echoTime, 0.06f), 0.f, 1.f);
	a.param[pG(G_ECHO_FEEDBACK)] = clampTo(g.around(R.echoFb, 0.05f), 0.f, 0.8f);
	a.param[pG(G_ECHO_RETURN)] = clampTo(g.around(R.echoRet, 0.05f), 0.f, 1.f);
	// (v2 FRICHE) A style of FRICHE writes its pulse: the gates of the layers
	// that play, the machine's macros (a draw of its own: BRUME's draws stay).
	if (isFricheStyle(style))
		friche::genPulse(a.pulse, seed * 0x2C1B3C6Du + static_cast<uint32_t>(style), fricheIndex(style), plays, bass, core::meter::id());  // (lot2012 mesure2)
	// (v2 styles melo, the drives of v1) BRUME's TRIBE and DARKPSY: the insert
	// CLIP on the deepest layer (slot A when free or a CLIP, else B; another
	// effect stays), a draw of its own (the other draws stay).
	if (brumeHard(style) && bass >= 0) {
		Rng gd(seed * 0x9E3779B1u + 77u);
		core::InsertState& ins = a.layerIns[bass];
		uint8_t* slot = ins.fx == core::IFX_NONE || ins.fx == core::IFX_CLIP     ? &ins.fx
		                : ins.fx2 == core::IFX_NONE || ins.fx2 == core::IFX_CLIP ? &ins.fx2
		                                                                         : nullptr;
		if (slot) {
			static const int kTypes[3] = {core::drive::DT_TUBE, core::drive::DT_HARD, core::drive::DT_STACK};
			// (v4 balayage) the third page drives harder, HARDCORE the most (TRIBE, DARKPSY as before)
			const float dLo = style == ST_BHARDCORE || style == ST_BACIDCORE ? 0.45f : style >= ST_BRUME3 ? 0.3f : 0.2f;  // (lot 0812F gensons) ACIDCORE as HARDCORE
			const float dHi = style == ST_BHARDCORE || style == ST_BACIDCORE ? 0.65f : style >= ST_BRUME3 ? 0.5f : 0.4f;
			*slot = core::IFX_CLIP;
			float* q = ins.p[core::IFX_CLIP];
			q[0] = static_cast<float>(kTypes[gd.below(3)]);
			q[1] = gd.range(dLo, dHi);     // DRIVE
			q[2] = gd.range(0.5f, 0.75f);  // TONE
			q[3] = 0.6f;                   // LEVEL
			q[4] = gd.range(0.f, 0.15f);   // TIGHT
		}
	}
	colour(a, plays, bass, style, density, seed);
	bassCut(a, plays, bass, style);  // (corr melodie, M11)
	tameHiss(a, plays, style);       // (corr melodie, M14)
	a.used = true;
	if (scene < 0 || scene >= kScenes)
		return;
	// The voyage: steps on this atmosphere, their lengths, their locks.
	int steps = R.voyMin + static_cast<int>(std::lround(density * (R.voyMax - R.voyMin)));
	steps = steps < 1 ? 1 : (steps > kVoyageSteps ? kVoyageSteps : steps);
	for (int s = 0; s < kVoyageSteps; s++) {
		a.param[kVoyageStep + s] = s < steps ? static_cast<float>(scene + 1) : 0.f;
		a.param[kVoyageDur + s] = barsKnob(R.barsLo + g.below(R.barsHi - R.barsLo + 1) + barsShift);  // (r2) barsKnob clamps
		for (int k = 0; k < kVoyLocks; k++)
			out.locks[s][k] = VoyLock();
	}
	int playing[kLayers], np = 0;
	for (int l = 0; l < kLayers; l++)
		if ((plays >> l) & 1)
			playing[np++] = l;
	for (int s = 1; s < steps; s++) {
		int n = 1 + g.below(3), k = 0;
		for (int tries = 0; tries < 12 && k < n; tries++) {
			int l = playing[g.below(np)];
			int ref = -1;
			float v = 0.f;
			switch (g.below(7)) {
				case 0: ref = pA(l, A_TONE); v = a.param[ref] + (g.chance(0.7f) ? 1.f : -1.f) * g.range(0.1f, 0.22f); break;
				case 1: ref = pA(l, A_LEVEL); v = a.param[ref] * (l == bass ? g.range(0.75f, 0.95f) : g.range(1.15f, 1.4f)); break;
				case 2: ref = pA(l, A_SEND); v = a.param[ref] + g.range(0.12f, 0.3f); break;
				case 3: ref = pA(l, A_MOVE); v = a.param[ref] + g.range(0.15f, 0.3f); break;
				case 4: ref = pM(l, M_DEPTH); v = a.param[ref] + g.range(0.1f, 0.25f); break;
				case 5: ref = pA(l, A_TIMBRE); v = a.param[ref] + g.around(0.f, 0.2f); break;
				default:
					ref = R.shimmer > 0.1f ? pG(G_SHIMMER) : pG(G_REV_DECAY);
					v = a.param[ref] + g.range(0.06f, 0.15f);
					break;
			}
			const ParamDef& d = param(ref);
			v = clampTo(v, d.min, ref == pG(G_REV_DECAY) ? 0.97f : d.max);
			bool dup = false;
			for (int j = 0; j < k; j++)
				dup = dup || out.locks[s][j].ref == ref;
			if (dup)
				continue;
			out.locks[s][k].ref = ref;
			out.locks[s][k].store(a.param[ref], v, d.min, d.max);
			k++;
		}
	}
}

// --- MUTATE --------------------------------------------------------------------------------
/// One control of the table moved around the anchor's value by up to `d` of its travel.
inline void nudge(Rng& g, Atmos& a, const Atmos& anchor, int id, float d) {
	const ParamDef& p = param(id);
	float v = anchor.param[id] + g.around(0.f, d) * (p.max - p.min);
	a.param[id] = clampTo(v, p.min, id == pG(G_REV_DECAY) && anchor.param[id] < 0.98f ? 0.97f : p.max);
}
inline bool sounds(const Atmos& a, int l) { return a.notes[l] != 0 && a.param[pB(l, B_MUTE)] < 0.5f; }

inline void mutateHarmonyLayer(Rng& g, Atmos& a, int l) {
	// The old New: two or three of the layer's five lowest rows, the root always.
	uint8_t m = 1;
	int n = 1 + (g.uni() < 0.5f ? 1 : 2);
	while (popcount8(m) < n)
		m |= static_cast<uint8_t>(1u << (1 + static_cast<int>(g.uni() * 4.f) % 4));
	a.notes[l] = m;
	std::memset(a.key[l], 0, sizeof(a.key[l]));
}
/// One note of one layer (not the deepest, not the grains nor the tape) to a
/// row next to it, or one more, or one less.
/// (ultime v2) `rowW` (MUTATE in a style: its rows, or its partials in just
/// intonation): a note added is drawn from them (rows 2-8, as GEN weighs
/// them) instead of rows 2-6 alike. nullptr: as before, seed for seed.
inline void mutateHarmonyGentle(Rng& g, Atmos& a, const Atmos& anchor, float amount, const float* rowW = nullptr) {
	if (!g.chance(0.25f + 0.75f * amount))
		return;
	int bass = deepest(anchor), cand[kLayers], n = 0;
	for (int l = 0; l < kLayers; l++) {
		int k = static_cast<int>(std::lround(anchor.param[pB(l, B_ENGINE)]));
		if (anchor.notes[l] && l != bass && !relative(k))
			cand[n++] = l;
	}
	if (!n)
		return;
	int l = cand[g.below(n)];
	uint8_t m = anchor.notes[l];
	int count = popcount8(m);
	float x = g.uni();
	if (x < 0.6f || count >= 3) {
		// Move one of its notes up or down a row (onto a free one).
		int pick = g.below(count), r = -1;
		for (int i = 0; i < kRows; i++)
			if ((m >> i) & 1 && pick-- == 0)
				r = i;
		int to = r + (g.chance(0.5f) ? 1 : -1);
		if (to < 0 || to >= kRows || ((m >> to) & 1))
			to = r - (to - r);
		if (to >= 0 && to < kRows && !((m >> to) & 1))
			m = static_cast<uint8_t>((m & ~(1u << r)) | (1u << to));
	}
	else if (x < 0.85f || count <= 1) {
		int to = -1;
		if (rowW) {
			float wl[kRows];
			for (int r = 0; r < kRows; r++)
				wl[r] = r == 0 ? 0.f : rowW[r];  // not the root: an upper note
			to = drawRow(g, wl, m);
		}
		else
			to = 1 + g.below(5);
		if (to >= 0)
			m |= static_cast<uint8_t>(1u << to);
	}
	else {
		int pick = g.below(count);
		for (int i = 0; i < kRows; i++)
			if ((m >> i) & 1 && pick-- == 0)
				m = static_cast<uint8_t>(m & ~(1u << i));
	}
	a.notes[l] = m ? m : anchor.notes[l];
	tidyKeys(a);  // a note moved is on the field
}
inline void mutateLayers(Rng& g, Atmos& a, const Atmos& anchor, float amount, bool level = false) {
	int done = 0;
	for (int pass = 0; pass < 2 && !done; pass++)
		for (int l = 0; l < kLayers; l++) {
			if (!sounds(anchor, l) || !(pass == 1 || g.chance(0.35f + 0.65f * amount)))
				continue;
			done++;
			int kind = static_cast<int>(std::lround(anchor.param[pB(l, B_ENGINE)]));
			nudge(g, a, anchor, pA(l, A_TIMBRE), 0.15f * amount);
			nudge(g, a, anchor, pA(l, A_TONE), 0.12f * amount);
			mutateFilter(a, anchor, l, amount, g.s);  // (lot2012 filtres) with the Tone; g not drawn
			nudge(g, a, anchor, pB(l, B_SPREAD), 0.12f * amount);
			nudge(g, a, anchor, pB(l, B_POSITION), 0.12f * amount);
			const NativeTable& t = nativeTable(kind);
			const int* c = colourOf(kind);
			int count = 0;
			while (c[count] >= 0)
				count++;
			int moves = count ? 1 + static_cast<int>(3.f * amount) : 0;
			for (int k = 0; k < moves; k++) {
				int i = c[g.below(count)];
				if (i >= t.count)
					continue;
				const NativeDef& d = t.defs[i];
				a.native[l][i] = clampTo(anchor.native[l][i] + g.around(0.f, 0.12f * amount) * (d.max - d.min), d.min, d.max);
			}
			int dt = detuneOf(kind);
			if (dt >= 0 && dt < t.count) {
				const NativeDef& d = t.defs[dt];
				a.native[l][dt] = clampTo(anchor.native[l][dt] + g.around(0.f, (kind == K_EASEL ? 0.012f : 0.025f) * amount) * (d.max - d.min), d.min, d.max);
			}
			if (kind == K_XPANDER) {  // (lot 0412 rares2) the matrix nudged from the anchor's (its dice from what g drew above: g's draws stay)
				uint32_t h = 0x811C9DC5u ^ static_cast<uint32_t>(l);
				for (int i = 0; i < xpander::XP_CODE0; i++)
					h = (h ^ static_cast<uint32_t>(std::lround(a.native[l][i] * 100000.f))) * 16777619u;
				xpander::mutateMatrix(a.native[l], anchor.native[l], h ^ static_cast<uint32_t>(std::lround(amount * 1000.f)), amount);
			}
			// (2026-11-18, fix2) NATURE: MUTATE moves its SCENE too (30 MUTATE
			// never left WIND: a switch is not a colour); CROSS makes it a fade.
			if (kind == K_NATURE && g.chance(0.2f + 0.4f * amount)) {
				int sc = static_cast<int>(std::lround(anchor.native[l][nature::NA_SCENE]));
				a.native[l][nature::NA_SCENE] = static_cast<float>((sc + 1 + g.below(nature::SC_COUNT - 1)) % nature::SC_COUNT);
			}
			// (LOT0312) LYRA: the links of its FM drift too (a switch is not a
			// colour): one pair's source moves one place, or the structure turns.
			// Its own draws (gl, from g's state, g not moved): the rest of
			// MUTATE draws as before (v4 empreinte).
			Rng gl(g.s ^ (0x4C595241u + static_cast<uint32_t>(l)));
			if (kind == K_LYRA && gl.chance(0.15f + 0.45f * amount)) {
				int which = gl.below(5);
				if (which < 4) {
					int i = indus::LY_SRC12 + which;
					int s = static_cast<int>(std::lround(anchor.native[l][i]));
					a.native[l][i] = static_cast<float>((s + 1 + gl.below(2)) % 3);
				}
				else
					a.native[l][indus::LY_STRUCT] = anchor.native[l][indus::LY_STRUCT] > 0.5f ? 0.f : 1.f;
			}
			// (LOT0312) SYNTHI: its pins move (one to a neighbouring hole, one more,
			// one less; far, another patch), on its own draws as LYRA's.
			Rng gsy(g.s ^ (0x53594E54u + static_cast<uint32_t>(l)));
			if (kind == K_SYNTHI)
				synthidrone::mutatePins(gsy, anchor.native[l], a.native[l], amount);
			// (lot 2412) ANS: another plate now and then, on its own draws as LYRA's.
			Rng gan(g.s ^ (0x414E5321u + static_cast<uint32_t>(l)));
			if (kind == K_ANS && gan.chance(0.2f + 0.6f * amount))
				a.native[l][ans::AN_IMAGE] = static_cast<float>(gan.below(ans::kImages));
			// (lot 2412) DRONECMD: its pulse at another multiple now and then.
			if (kind == K_DRONECMD && gan.chance(0.2f + 0.5f * amount))
				a.native[l][dronecmd::DC_PULSE] = static_cast<float>(gan.below(4));
			// (lot 2412 moteurs 2) RESONA: another model now and then.
			Rng gre(g.s ^ (0x5245534Fu + static_cast<uint32_t>(l)));
			if (kind == K_RESONA && gre.chance(0.1f + 0.5f * amount)) {
				a.native[l][resona::RE_MODEL] = static_cast<float>(gre.below(moteurs::rings::kModelsOld));
				if (level)  // (lot 27)
					a.native[l][kSoundLevelSlot] = resonaTrimDb(a.native[l]);
			}
			// (lot 2512, circuits) FOURSES: another LOCK; WEIRD: another shake, another meeting.
			Rng gci(g.s ^ (0x43495243u + static_cast<uint32_t>(l)));
			if (kind == K_FOURSES && gci.chance(0.4f * amount))
				a.native[l][fourses::FO_LOCK] = static_cast<float>(gci.below(3));
			if (kind == K_WEIRD && gci.chance(0.2f + 0.5f * amount)) {
				static const int8_t kJump[6] = {0, 5, 7, 12, 12, 19};
				a.native[l][weird::WE_JUMP] = kJump[gci.below(6)];
				a.native[l][weird::WE_MEET] = static_cast<float>(gci.below(4));
			}
			// Far: another sound of the same engine.
			if (amount > 0.7f && g.chance(0.3f * (amount - 0.7f) / 0.3f)) {
				loadSoundGen(kind, g.below(kSoundsPerKind), a.native[l], level);
				if (dt >= 0 && dt < t.count)
					a.native[l][dt] = anchor.native[l][dt];
			}
		}
}
inline void mutateMotion(Rng& g, Atmos& a, const Atmos& anchor, float amount) {
	for (int l = 0; l < kLayers; l++) {
		if (!sounds(anchor, l))
			continue;
		// The modulators that move this layer (its own, or one on every layer).
		for (int m = 0; m < kMods; m++) {
			int at = static_cast<int>(std::lround(anchor.param[pM(m, M_LAYER)]));
			if (at != l && !(at == 8 && m == l))
				continue;
			nudge(g, a, anchor, pM(m, M_RATE), 0.12f * amount);
			nudge(g, a, anchor, pM(m, M_DEPTH), 0.15f * amount);
			if (g.chance(0.3f * amount))
				a.param[pM(m, M_SHAPE)] = static_cast<float>(g.chance(0.5f) ? S_DRIFT : S_SINE + g.below(S_DRIFT));
			if (g.chance(0.25f * amount)) {
				int bits = static_cast<int>(std::lround(anchor.param[pM(m, M_TARGETS)])) ^ (1 << g.below(T_COUNT));
				if (bits & ((1 << T_COUNT) - 1))
					a.param[pM(m, M_TARGETS)] = static_cast<float>(bits);
			}
		}
		nudge(g, a, anchor, pA(l, A_MOVE), 0.15f * amount);
	}
}
inline void mutateSpace(Rng& g, Atmos& a, const Atmos& anchor, float amount) {
	if (anchor.param[pG(G_REV_DECAY)] < 0.98f)
		nudge(g, a, anchor, pG(G_REV_DECAY), 0.1f * amount);
	nudge(g, a, anchor, pG(G_SHIMMER), 0.12f * amount);
	nudge(g, a, anchor, pG(G_REV_RETURN), 0.08f * amount);
	nudge(g, a, anchor, pG(G_ECHO_TIME), 0.1f * amount);
	nudge(g, a, anchor, pG(G_ECHO_FEEDBACK), 0.1f * amount);
	a.param[pG(G_ECHO_FEEDBACK)] = clampTo(a.param[pG(G_ECHO_FEEDBACK)], 0.f, std::fmax(0.8f, anchor.param[pG(G_ECHO_FEEDBACK)]));
	nudge(g, a, anchor, pG(G_ECHO_RETURN), 0.1f * amount);
	for (int l = 0; l < kLayers; l++)
		if (sounds(anchor, l))
			nudge(g, a, anchor, pA(l, A_SEND), 0.1f * amount);
}
inline void mutateVoyage(Rng& g, Material& out, const Material& anchor, float amount) {
	for (int s = 0; s < kVoyageSteps; s++) {
		if (std::lround(anchor.a.param[kVoyageStep + s]) < 1)
			continue;
		if (g.chance(0.5f * amount)) {
			float bars = voyageBars(anchor.a.param[kVoyageDur + s]);
			int n = static_cast<int>(std::lround(std::log2(bars < 1.f ? 1.f : bars))) + (g.chance(0.5f) ? 1 : -1);
			out.a.param[kVoyageDur + s] = barsKnob(n < 0 ? 0 : (n > 6 ? 6 : n));
		}
		for (int k = 0; k < kVoyLocks; k++) {
			const VoyLock& L = anchor.locks[s][k];
			if (L.ref < 0 || L.ref >= kParamCount)
				continue;
			const ParamDef& d = param(L.ref);
			if (d.stepped)
				continue;
			out.locks[s][k].store(out.a.param[L.ref], L.play(anchor.a.param[L.ref]) + g.around(0.f, 0.15f * amount) * (d.max - d.min), d.min, d.max);
		}
	}
}

/// MUTATE: `out` = a variation of `anchor` (seed: the same gives the same),
/// of `kind` (MK_ALL: a little of each), `amount` 0..1 its distance;
/// `layer` = the selected one (HARMONY's new chord).
/// (ultime) `style` >= 0: MUTATE reads it (style -1: as before, seed for
/// seed): the modulators take its shapes and targets, the space and the
/// layers' sends lean towards its own, a note added comes from its rows, a
/// far sound of a layer is its sound. `target` (MK_ALL only; a kind asked
/// by name is that kind): NOTES = the harmony, SOUND = LAYERS + SPACE, ALL.
inline void mutateStyled(Material& out, const Material& anchor, uint32_t seed, int kind, float amount, int layer, int style, int target);

inline void mutate(Material& out, const Material& anchor, uint32_t seed, int kind, float amount, int layer, int style = -1, int target = TG_ALL) {
	if (style >= 0 || (kind == MK_ALL && target != TG_ALL)) {
		mutateStyled(out, anchor, seed, kind, amount, layer, style, target);
		return;
	}
	Rng g(seed * 0x9E3779B9u + static_cast<uint32_t>(kind + 2) * 131u + 7u);
	amount = clampTo(amount, 0.f, 1.f);
	out = anchor;
	switch (kind) {
		case MK_HARMONY: mutateHarmonyLayer(g, out.a, layer < 0 ? 0 : (layer >= kLayers ? kLayers - 1 : layer)); break;
		case MK_LAYERS: mutateLayers(g, out.a, anchor.a, amount, anchor.level); break;
		case MK_VOYAGE: mutateVoyage(g, out, anchor, amount); break;
		case MK_MOTION: mutateMotion(g, out.a, anchor.a, amount); break;
		case MK_SPACE: mutateSpace(g, out.a, anchor.a, amount); break;
		default:
			mutateHarmonyGentle(g, out.a, anchor.a, amount);
			mutateLayers(g, out.a, anchor.a, 0.6f * amount, anchor.level);
			mutateMotion(g, out.a, anchor.a, 0.6f * amount);
			mutateSpace(g, out.a, anchor.a, 0.4f * amount);
			mutateVoyage(g, out, anchor, 0.5f * amount);
			break;
	}
}

inline void mutateStyled(Material& out, const Material& anchor, uint32_t seed, int kind, float amount, int layer, int style, int target) {
	Rng g(seed * 0x9E3779B9u + static_cast<uint32_t>(kind + 2) * 131u + 7u);
	Rng gs(seed * 0xC2B2AE35u + static_cast<uint32_t>(style + 3) * 57u + 11u);
	amount = clampTo(amount, 0.f, 1.f);
	out = anchor;
	bool doLayers = false, doMotion = false, doSpace = false;
	// (ultime v2) A note added follows the style's rows (its partials in just intonation).
	const float* sw = style >= 0 && style < ST_COUNT ? (anchor.a.param[pG(G_TUNING)] > 0.5f ? recipe(style).partW : recipe(style).rowW) : nullptr;
	switch (kind) {
		case MK_HARMONY: mutateHarmonyLayer(g, out.a, layer < 0 ? 0 : (layer >= kLayers ? kLayers - 1 : layer)); break;
		case MK_LAYERS: mutateLayers(g, out.a, anchor.a, amount, anchor.level); doLayers = true; break;
		case MK_VOYAGE: mutateVoyage(g, out, anchor, amount); break;
		case MK_MOTION: mutateMotion(g, out.a, anchor.a, amount); doMotion = true; break;
		case MK_SPACE: mutateSpace(g, out.a, anchor.a, amount); doSpace = true; break;
		default:
			if (target == TG_NOTES) {
				// The harmony: one note moves (tried until one did, a few times).
				for (int t = 0; t < 4 && !std::memcmp(out.a.notes, anchor.a.notes, sizeof(out.a.notes)); t++)
					mutateHarmonyGentle(g, out.a, anchor.a, amount < 0.5f ? 0.5f : amount, sw);
			}
			else if (target == TG_SOUND) {
				mutateLayers(g, out.a, anchor.a, amount, anchor.level);
				mutateSpace(g, out.a, anchor.a, 0.7f * amount);
				doLayers = doSpace = true;
			}
			else {
				mutateHarmonyGentle(g, out.a, anchor.a, amount, sw);
				mutateLayers(g, out.a, anchor.a, 0.6f * amount, anchor.level);
				mutateMotion(g, out.a, anchor.a, 0.6f * amount);
				mutateSpace(g, out.a, anchor.a, 0.4f * amount);
				mutateVoyage(g, out, anchor, 0.5f * amount);
				doLayers = doMotion = doSpace = true;
			}
			break;
	}
	if (style < 0 || style >= ST_COUNT)
		return;
	const Recipe& R = recipe(style);
	Atmos& a = out.a;
	if (doSpace) {
		// The space leans towards the style's own.
		float k = 0.3f * amount;
		auto lean = [&](int id, float to, float hi) { a.param[id] = clampTo(a.param[id] + (to - a.param[id]) * k, param(id).min, hi); };
		if (anchor.a.param[pG(G_REV_DECAY)] < 0.98f)
			lean(pG(G_REV_DECAY), R.revDecay >= 0.97f ? 0.95f : R.revDecay, 0.97f);
		lean(pG(G_SHIMMER), R.shimmer, 1.f);
		lean(pG(G_REV_RETURN), R.revReturn, 1.f);
		lean(pG(G_ECHO_TIME), R.echoTime, 1.f);
		lean(pG(G_ECHO_FEEDBACK), R.echoFb, std::fmax(0.8f, anchor.a.param[pG(G_ECHO_FEEDBACK)]));
		lean(pG(G_ECHO_RETURN), R.echoRet, 1.f);
		for (int l = 0; l < kLayers; l++)
			if (sounds(anchor.a, l))
				lean(pA(l, A_SEND), R.send, 1.f);
	}
	if (doMotion)
		for (int m = 0; m < kMods; m++) {
			int at = static_cast<int>(std::lround(anchor.a.param[pM(m, M_LAYER)]));
			if (!(at == 8 || (at >= 0 && at < kLayers && sounds(anchor.a, at))))
				continue;
			// A shape moved takes one of the style's (and sometimes one that did not move).
			int sh = static_cast<int>(std::lround(a.param[pM(m, M_SHAPE)]));
			bool moved = sh != static_cast<int>(std::lround(anchor.a.param[pM(m, M_SHAPE)]));
			if ((moved && !((R.shapes >> sh) & 1)) || gs.chance(0.35f * amount))
				a.param[pM(m, M_SHAPE)] = static_cast<float>(pickShape(gs, R.shapes));
			if (gs.chance(0.25f * amount))
				a.param[pM(m, M_TARGETS)] = static_cast<float>(R.targets[gs.below(3)]);
			// Its rate towards the style's range.
			float lo = R.rateLo, hi = R.rateHi, v = a.param[pM(m, M_RATE)];
			float to = v < lo ? lo : (v > hi ? hi : v);
			a.param[pM(m, M_RATE)] = clampTo(v + (to - v) * 0.4f * amount, 0.f, 1.f);
		}
	if (doLayers && amount > 0.5f && gs.chance(0.6f * amount)) {
		// A far sound: one layer that sounds takes the style's sound of its engine.
		int cand[kLayers], n = 0;
		for (int l = 0; l < kLayers; l++)
			if (sounds(anchor.a, l))
				cand[n++] = l;
		if (n) {
			int l = cand[gs.below(n)];
			int k = static_cast<int>(std::lround(clampTo(anchor.a.param[pB(l, B_ENGINE)], 0.f, K_COUNT - 1.f)));
			int snd = k >= K_TAURUS ? newSoundFor(style, k) : (R.sound[k] >= 0 ? R.sound[k] : gs.below(kSoundsPerKind));
			int dt = detuneOf(k);
			float keep = dt >= 0 ? a.native[l][dt] : 0.f;
			loadSoundGen(k, snd, a.native[l], anchor.level);
			if (dt >= 0)
				a.native[l][dt] = keep;
			genFmSoften(style, k, a.native[l]);  // (lot 0812I)
		}
	}
}

}  // namespace gen
}  // namespace brume
