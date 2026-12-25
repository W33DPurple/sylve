#pragma once
// (lot2012 atelier5) ATELIER'S STYLES: each one its colour, four recipes each.
//
// ONDE's GEN knows six styles and gives four colours (TECHNO plays as DARK,
// CHILL as AMBIENT: onde/Onde.hpp, Engine::gen). ONDE is shared (CANOPEE,
// RACINE, SPORE, ROSEE play it): ATELIER leaves it as it is and colours its
// sound after it. Every style has:
//   - a colour (filter 1 moved, its drive, the amp's attack and release, the
//     width, RACINE's circuits it takes, the families of its effects);
//   - four recipes, one drawn by the seed: tables, filter, warp, spectral,
//     unison, an envelope kind and a motion (vibrato, tremolo, wobble, acid
//     sweep, PWM, tape drift, shimmer). The family the player chose stays the
//     role (its register, ONDE's body); the recipe is the instrument.
// The six of before keep their place (a patch's "style" keeps its style),
// eight come at the end: ACID HOUSE FUNK JAZZ CLASSIC SWING LO-FI TRANCE (PSY
// is the first of before). The rack's genre finds them by name
// (core/RackGen.hpp localStyle: JAZZ, SWING, CLASSIC, FUNK / DISCO, HOUSE,
// ACID, TRANCE, LO-FI for trip hop / hip hop).
// Needs Dice (Atelier.hpp) and ONDE; included by Atelier.hpp.

namespace atelier {

enum AStyle { AS_PSY, AS_CHILL, AS_TECHNO, AS_FREE, AS_DARK, AS_AMBIENT, AS_ACID, AS_HOUSE, AS_FUNK, AS_JAZZ, AS_CLASSIC, AS_SWING, AS_LOFI, AS_TRANCE, AS_DUB, AS_DNB, AS_BREAKS, AS_GARAGE, AS_AMAPIANO, kStyles };
constexpr int kStylesOld = onde::ST_COUNT;  // the six of before (ONDE's own)
constexpr const char* kStyleNames[kStyles] = {"PSY", "CHILL", "TECHNO", "FREE", "DARK", "AMBIENT", "ACID", "HOUSE", "FUNK", "JAZZ", "CLASSIC", "SWING", "LO-FI", "TRANCE", "DUB", "DNB", "BREAKS", "GARAGE", "AMAPIANO"};
/// The ONDE style a style starts from (its body, its law of GEN).
constexpr int kOndeStyle[kStyles] = {onde::ST_PSY,   onde::ST_CHILL, onde::ST_TECHNO, onde::ST_FREE,  onde::ST_DARK,  onde::ST_AMBIENT, onde::ST_PSY,
                                     onde::ST_CHILL, onde::ST_CHILL, onde::ST_CHILL,  onde::ST_AMBIENT, onde::ST_CHILL, onde::ST_CHILL, onde::ST_PSY,
                                     onde::ST_CHILL, onde::ST_DARK, onde::ST_TECHNO, onde::ST_CHILL, onde::ST_CHILL};
inline int ondeStyleOf(int st) { return st >= 0 && st < kStyles ? kOndeStyle[st] : onde::ST_PSY; }

/// The amp's envelope a recipe asks (E_KEEP: the family's, ONDE's).
enum EnvKind : int8_t { E_KEEP, E_PERC, E_PLUCK, E_SUST, E_SWELL, E_ORGAN, E_LONG };
/// The motion a recipe adds.
enum ModKind : int8_t { M_NONE, M_VIB, M_TREM, M_WOB, M_ACID, M_PWM, M_DRIFT, M_SHIM };
constexpr int kMore = 16;  // a table >= kMore: the sixteen more (kTableMoreAt + x - 16)
// The tables, by name (OndeTables.hpp): ONDE's sixteen, then the sixteen more.
enum T : int8_t {
	T_KEEP = -1, T_ANALOG, T_PWM, T_VOWELS, T_CHOIR, T_GROWL, T_METAL, T_FM, T_FM31, T_STRINGS, T_BELLS, T_SYNC, T_FOLD, T_DIGITAL, T_ORGAN, T_COMB, T_GRIT,
	T_SUB, T_REESE, T_HOOVER, T_ACID, T_WARMPAD, T_GLASS, T_AIR, T_SAWOCT, T_VOXAH, T_VOXOO, T_FMBELL, T_BARS, T_GONG, T_NOISE, T_DIGINZ, T_PLUCK
};
constexpr int8_t kCircuit = 100;  // a filter >= 100: RACINE's circuit (x - 100: 303 LADDER MS-20 POLIVOKS SEM WASP JUPITER PROPHET POLYSIX ODYSSEY LPG FORMANT HP24 BP BELGRAD)

struct Recipe {
	const char* name;    // 8 characters at most (GEN's line)
	int8_t t0, t0b, t1;  // osc 1's table (one of two), osc 2's (T_KEEP: the role's)
	float pos;           // osc 1's Pos (< 0: kept), a little drawn around it
	int8_t filt;         // filter 1 (F_*, >= kCircuit a circuit, -1 kept)
	float cut, reso;     // its cutoff, its resonance (< 0: kept)
	int8_t warp;         // osc 1's warp (-1 kept)
	float warpAmt;
	int8_t spect;        // osc 1's spectral warp (-1 kept)
	float spectAmt;
	int8_t uni;          // osc 1's unison (0 kept)
	float det;           // its detune (< 0 kept)
	int8_t env;          // EnvKind
	int8_t mod;          // ModKind
	int8_t semi1;        // osc 2's semitones (-99 kept)
	int8_t fx;           // the first effect's family (core::IFAM_*, -1: the style's)
};
constexpr int kRecipes = 4;

/// A style's colour, on every recipe of it.
struct Colour {
	float cut, reso, drive;  // added to filter 1
	float atk, rel;          // added to the amp's attack and release
	float width;             // the width (< 0 kept)
	float noise;             // a noise of type noiseType at this level (0: none)
	int8_t noiseType;
	int8_t circuits[4];      // RACINE's circuits it draws among
	int8_t fx[3];            // the families of its effects
	float fxChance;          // the chance of effects at all
	float glide;             // the glide (< 0 kept)
};

namespace sty {
using namespace onde;
using core::IFAM_CLASSIC;
using core::IFAM_CLIP;
using core::IFAM_DELAYS;
using core::IFAM_DESIGN;
using core::IFAM_DRIVE;
using core::IFAM_DYN;
using core::IFAM_ECHO;
using core::IFAM_FILTER;
using core::IFAM_FUZZGATE;
using core::IFAM_GLITCH;
using core::IFAM_LOFI;
using core::IFAM_MODFX;
using core::IFAM_MOTION;
using core::IFAM_REVERB;
using core::IFAM_ROTARY;
using core::IFAM_SCREAM;
using core::IFAM_SPACE;
using core::IFAM_TAPEAMP;
constexpr int8_t K = -1;    // kept
constexpr int8_t KS = -99;  // osc 2's semitones kept
// clang-format off
constexpr Colour kColour[kStyles] = {
	// cut    reso   drive  atk    rel    width noise noiseT circuits          fx                                          chance glide
	{ 0.04f,  0.08f, 0.f,   0.f,  -0.03f, 0.5f,  0.f,  0, {0, 2, 3, 9},   {IFAM_DELAYS, IFAM_ECHO, IFAM_DRIVE},       0.8f, -1.f},  // PSY
	{-0.04f, -0.05f, 0.f,   0.05f, 0.05f, 0.7f,  0.f,  0, {4, 6, 7, 8},   {IFAM_TAPEAMP, IFAM_MODFX, IFAM_SPACE},     0.85f, -1.f},  // CHILL
	{ 0.02f,  0.06f, 0.15f,-0.05f,-0.08f, 0.25f, 0.f,  0, {0, 1, 2, 5},   {IFAM_DELAYS, IFAM_DYN, IFAM_CLIP},         0.6f, 0.f},   // TECHNO
	{ 0.f,    0.f,   0.f,   0.f,   0.f,  -1.f,   0.f,  0, {0, 0, 0, 0},   {IFAM_GLITCH, IFAM_DESIGN, IFAM_ECHO},      0.7f, -1.f},  // FREE
	{-0.12f,  0.f,   0.3f,  0.06f, 0.08f, 0.6f,  0.1f, 1, {3, 5, 2, 14},  {IFAM_REVERB, IFAM_SCREAM, IFAM_DRIVE},     0.9f, -1.f},  // DARK
	{ 0.f,   -0.1f, -0.2f,  0.2f,  0.14f, 0.95f, 0.06f,5, {10, 11, 14, 4},{IFAM_REVERB, IFAM_SPACE, IFAM_MOTION},     1.f,  -1.f},  // AMBIENT
	{ 0.f,    0.2f,  0.25f,-0.1f, -0.1f,  0.2f,  0.f,  0, {0, 0, 2, 3},   {IFAM_DRIVE, IFAM_DELAYS, IFAM_FILTER},     0.7f, 0.25f}, // ACID
	{ 0.05f, -0.05f, 0.f,  -0.05f, 0.f,   0.6f,  0.f,  0, {6, 8, 4, 7},   {IFAM_MODFX, IFAM_SPACE, IFAM_DELAYS},      0.8f, 0.f},   // HOUSE
	{ 0.06f,  0.1f,  0.1f, -0.1f, -0.06f, 0.35f, 0.f,  0, {9, 1, 4, 5},   {IFAM_FILTER, IFAM_FUZZGATE, IFAM_CLIP},    0.7f, 0.05f}, // FUNK
	{-0.06f, -0.15f, 0.f,   0.f,   0.02f, 0.55f, 0.f,  0, {10, 4, 1, 7},  {IFAM_ROTARY, IFAM_TAPEAMP, IFAM_SPACE},    0.9f, 0.f},   // JAZZ
	{-0.02f, -0.15f,-0.3f,  0.08f, 0.08f, 0.75f, 0.f,  0, {4, 7, 10, 6},  {IFAM_REVERB, IFAM_SPACE, IFAM_CLASSIC},    1.f,  0.f},   // CLASSIC
	{-0.08f, -0.1f,  0.05f, 0.f,   0.f,   0.4f,  0.f,  0, {10, 11, 4, 1}, {IFAM_TAPEAMP, IFAM_SPACE, IFAM_LOFI},      0.9f, 0.04f}, // SWING
	{-0.15f, -0.1f,  0.1f,  0.02f, 0.03f, 0.45f, 0.08f,3, {10, 8, 4, 11}, {IFAM_LOFI, IFAM_TAPEAMP, IFAM_MODFX},      1.f,  -1.f},  // LO-FI
	{ 0.1f,   0.f,   0.f,   0.f,   0.04f, 0.85f, 0.f,  0, {6, 7, 1, 8},   {IFAM_DELAYS, IFAM_REVERB, IFAM_ECHO},      0.95f, 0.f},  // TRANCE
	{-0.09f,-0.04f, 0.08f,-0.04f, 0.02f, 0.6f, 0.02f, 3, {1, 4, 8, 10}, {IFAM_ECHO, IFAM_TAPEAMP, IFAM_SPACE}, 1.f, 0.f}, // DUB
	{ 0.03f, 0.08f, 0.22f,-0.08f,-0.06f, 0.4f, 0.f, 0, {2, 3, 5, 14}, {IFAM_DRIVE, IFAM_DYN, IFAM_FILTER}, 0.8f, 0.12f}, // DNB
	{ 0.08f, 0.1f, 0.12f,-0.1f,-0.1f, 0.55f, 0.05f, 3, {0, 2, 4, 9}, {IFAM_FILTER, IFAM_GLITCH, IFAM_CLIP}, 0.75f, 0.f}, // BREAKS
	{-0.02f, 0.04f, 0.02f,-0.08f,-0.04f, 0.65f, 0.f, 0, {4, 6, 8, 11}, {IFAM_MODFX, IFAM_SPACE, IFAM_DELAYS}, 0.8f, 0.06f}, // GARAGE
	{-0.06f,-0.04f, 0.04f,-0.07f, 0.01f, 0.35f, 0.f, 0, {1, 4, 7, 10}, {IFAM_DYN, IFAM_SPACE, IFAM_TAPEAMP}, 0.7f, 0.02f}, // AMAPIANO
};
// name        t0         t0b        t1         pos    filt            cut    reso   warp     wAmt   spect      sAmt  uni det    env      mod     semi1 fx
constexpr Recipe kRecipe[kStyles][kRecipes] = {
	{   // PSY: ONDE's, the zap, the roll, the squelch
		{"ONDE",    T_KEEP,    T_KEEP,    T_KEEP,    -1.f,  K,              -1.f, -1.f,   K,       0.f,   K,         0.f,  0, -1.f,  E_KEEP,  M_NONE, KS, K},
		{"ZAP",     T_FM,      T_SYNC,    T_KEEP,    0.6f,  F_DIODE,        0.5f,  0.6f,  W_FM,    0.35f, K,         0.f,  1, -1.f,  E_PLUCK, M_NONE, 12, IFAM_DELAYS},
		{"ROLL",    T_GROWL,   T_ACID,    T_SUB,     0.45f, kCircuit + 0,   0.45f, 0.55f, W_BEND,  0.2f,  K,         0.f,  1, -1.f,  E_PERC,  M_WOB,  -12, IFAM_DRIVE},
		{"SQUELCH", T_DIGITAL, T_ACID,    T_KEEP,    0.5f,  F_DIODE,        0.4f,  0.7f,  W_SYNC,  0.3f,  K,         0.f,  2, 0.1f,  E_KEEP,  M_ACID, KS, IFAM_ECHO},
	},
	{   // CHILL: ONDE's, the warm pad, the glass keys, the soft voice
		{"ONDE",    T_KEEP,    T_KEEP,    T_KEEP,    -1.f,  K,              -1.f, -1.f,   K,       0.f,   K,         0.f,  0, -1.f,  E_KEEP,  M_NONE, KS, K},
		{"WARM",    T_WARMPAD, T_ANALOG,  T_WARMPAD, 0.3f,  F_LP12,         0.5f,  0.15f, W_NONE,  0.f,   K,         0.f,  4, 0.18f, E_SWELL, M_DRIFT, 12, IFAM_TAPEAMP},
		{"GLASS",   T_GLASS,   T_FMBELL,  T_BELLS,   0.35f, F_LP12,         0.62f, 0.1f,  K,       0.f,   S_STRETCH, 0.15f,2, 0.08f, E_PERC,  M_NONE, 12, IFAM_MODFX},
		{"SOFTVOX", T_VOXOO,   T_CHOIR,   T_WARMPAD, 0.4f,  F_FORMANT,      0.55f, 0.2f,  K,       0.f,   S_FORMANT, 0.2f, 3, 0.15f, E_SWELL, M_VIB,  7, IFAM_SPACE},
	},
	{   // TECHNO: the stab, the rumble, the hoover, the metal (short, dry, narrow: not DARK)
		{"STAB",    T_ANALOG,  T_PWM,     T_ANALOG,  0.72f, F_LADDER,       0.55f, 0.35f, K,       0.f,   K,         0.f,  5, 0.22f, E_PERC,  M_NONE, 7, IFAM_DELAYS},
		{"RUMBLE",  T_SUB,     T_ANALOG,  T_KEEP,    0.3f,  kCircuit + 1,   0.38f, 0.3f,  W_NONE,  0.f,   K,         0.f,  1, -1.f,  E_PERC,  M_WOB,  KS, IFAM_DYN},
		{"HOOVER",  T_HOOVER,  T_REESE,   T_SAWOCT,  0.5f,  F_LADDER,       0.6f,  0.25f, K,       0.f,   K,         0.f,  6, 0.3f,  E_SUST,  M_PWM,  -12, IFAM_CLIP},
		{"METAL",   T_METAL,   T_DIGITAL, T_KEEP,    0.4f,  F_BP12,         0.6f,  0.45f, W_FM,    0.4f,  K,         0.f,  1, -1.f,  E_PLUCK, M_NONE, KS, IFAM_DELAYS},
	},
	{   // FREE: ONDE's, anything, the folds, the combs
		{"ONDE",    T_KEEP,    T_KEEP,    T_KEEP,    -1.f,  K,              -1.f, -1.f,   K,       0.f,   K,         0.f,  0, -1.f,  E_KEEP,  M_NONE, KS, K},
		{"WILD",    T_DIGINZ,  T_GONG,    T_NOISE,   -1.f,  F_COMBP,        -1.f, 0.5f,   W_RM,    0.4f,  S_INHARM,  0.4f, 0, -1.f,  E_KEEP,  M_SHIM, KS, IFAM_GLITCH},
		{"FOLD",    T_FOLD,    T_GRIT,    T_KEEP,    -1.f,  K,              -1.f, -1.f,   W_MIRROR,0.5f,  K,         0.f,  0, -1.f,  E_KEEP,  M_WOB,  KS, IFAM_DESIGN},
		{"COMB",    T_COMB,    T_BARS,    T_KEEP,    -1.f,  F_COMBN,        0.55f, 0.6f,  K,       0.f,   S_DISPERSE,0.4f, 0, -1.f,  E_KEEP,  M_NONE, KS, IFAM_ECHO},
	},
	{   // DARK: ONDE's, the grit, the growl, the noise (low, driven, long)
		{"ONDE",    T_KEEP,    T_KEEP,    T_KEEP,    -1.f,  K,              -1.f, -1.f,   K,       0.f,   K,         0.f,  0, -1.f,  E_KEEP,  M_NONE, KS, K},
		{"GRIT",    T_GRIT,    T_FOLD,    T_REESE,   0.55f, kCircuit + 3,   0.4f,  0.4f,  W_SQUEEZE,0.3f, K,         0.f,  3, 0.25f, E_KEEP,  M_DRIFT, -12, IFAM_SCREAM},
		{"GROWL",   T_GROWL,   T_REESE,   T_SUB,     0.5f,  kCircuit + 5,   0.38f, 0.5f,  W_BEND,  0.3f,  K,         0.f,  2, 0.2f,  E_SUST,  M_WOB,  -12, IFAM_DRIVE},
		{"VOID",    T_DIGINZ,  T_GONG,    T_AIR,     0.4f,  kCircuit + 14,  0.35f, 0.55f, K,       0.f,   S_SPECLP,  0.4f, 4, 0.3f,  E_LONG,  M_SHIM, -12, IFAM_REVERB},
	},
	{   // AMBIENT: the air, the choir, the bells, the drone (slow, wide, washed)
		{"AIR",     T_AIR,     T_WARMPAD, T_AIR,     0.4f,  F_LP12,         0.6f,  0.1f,  K,       0.f,   S_SHEPARD, 0.25f,8, 0.3f,  E_LONG,  M_SHIM, 12, IFAM_REVERB},
		{"CHOIR",   T_CHOIR,   T_VOXAH,   T_VOWELS,  0.4f,  F_FORMANT,      0.6f,  0.15f, K,       0.f,   S_FORMANT, 0.25f,6, 0.22f, E_LONG,  M_VIB,  7, IFAM_SPACE},
		{"BELLS",   T_BELLS,   T_GONG,    T_FMBELL,  0.35f, F_OFF,          -1.f, -1.f,   K,       0.f,   S_STRETCH, 0.3f, 3, 0.1f,  E_LONG,  M_SHIM, 19, IFAM_REVERB},
		{"DRONE",   T_COMB,    T_STRINGS, T_WARMPAD, 0.3f,  kCircuit + 10,  0.5f,  0.2f,  K,       0.f,   S_DISPERSE,0.3f, 10,0.35f, E_LONG,  M_DRIFT, -12, IFAM_MOTION},
	},
	{   // ACID: the 303 saw, the square, the rubber, the scream
		{"303 SAW", T_ANALOG,  T_ANALOG,  T_KEEP,    0.5f,  kCircuit + 0,   0.35f, 0.7f,  W_NONE,  0.f,   K,         0.f,  1, -1.f,  E_KEEP,  M_ACID, KS, IFAM_DRIVE},
		{"303 SQR", T_ANALOG,  T_PWM,     T_KEEP,    0.75f, F_DIODE,        0.35f, 0.72f, W_NONE,  0.f,   K,         0.f,  1, -1.f,  E_KEEP,  M_ACID, KS, IFAM_DELAYS},
		{"RUBBER",  T_ACID,    T_SUB,     T_KEEP,    0.4f,  kCircuit + 2,   0.38f, 0.6f,  W_BEND,  0.25f, K,         0.f,  1, -1.f,  E_PERC,  M_ACID, KS, IFAM_FILTER},
		{"SCREAM",  T_ACID,    T_GRIT,    T_ANALOG,  0.6f,  kCircuit + 3,   0.4f,  0.8f,  W_SYNC,  0.3f,  K,         0.f,  2, 0.1f,  E_KEEP,  M_ACID, 12, IFAM_SCREAM},
	},
	{   // HOUSE: the M1 piano, the organ, the chord stab, the deep pad
		{"M1 PIANO",T_FM31,    T_FM,      T_BELLS,   0.3f,  F_LP12,         0.65f, 0.1f,  K,       0.f,   K,         0.f,  2, 0.06f, E_PERC,  M_NONE, 12, IFAM_SPACE},
		{"ORGAN",   T_ORGAN,   T_ORGAN,   T_KEEP,    0.45f, F_LP12,         0.7f,  0.05f, W_NONE,  0.f,   K,         0.f,  1, -1.f,  E_ORGAN, M_TREM, KS, IFAM_ROTARY},
		{"CHORDS",  T_ANALOG,  T_SAWOCT,  T_ANALOG,  0.5f,  F_LADDER,       0.55f, 0.25f, W_NONE,  0.f,   K,         0.f,  4, 0.18f, E_PERC,  M_NONE, 7, IFAM_MODFX},
		{"DEEP",    T_WARMPAD, T_ANALOG,  T_WARMPAD, 0.35f, kCircuit + 6,   0.5f,  0.2f,  K,       0.f,   K,         0.f,  4, 0.2f,  E_SWELL, M_WOB,  12, IFAM_DELAYS},
	},
	{   // FUNK: the clav, the slap, the brass stab, the wah
		{"CLAV",    T_PWM,     T_ANALOG,  T_KEEP,    0.85f, F_BP12,         0.6f,  0.35f, W_PWM,   0.4f,  K,         0.f,  1, -1.f,  E_PLUCK, M_NONE, KS, IFAM_FILTER},
		{"SLAP",    T_ANALOG,  T_SUB,     T_ANALOG,  0.7f,  kCircuit + 1,   0.45f, 0.3f,  W_NONE,  0.f,   K,         0.f,  1, -1.f,  E_PLUCK, M_NONE, 12, IFAM_CLIP},
		{"BRASSTAB",T_SAWOCT,  T_ANALOG,  T_ANALOG,  0.5f,  F_LADDER,       0.5f,  0.2f,  K,       0.f,   K,         0.f,  4, 0.15f, E_PERC,  M_NONE, 7, IFAM_FUZZGATE},
		{"WAH",     T_VOWELS,  T_ANALOG,  T_KEEP,    0.4f,  F_FORMANT,      0.5f,  0.5f,  K,       0.f,   S_FORMANT, 0.3f, 1, -1.f,  E_KEEP,  M_WOB,  KS, IFAM_FILTER},
	},
	{   // JAZZ: the electric piano (FM), the vibes, the organ, the soft brass
		{"EP",      T_FM,      T_FM31,    T_ANALOG,  0.2f,  F_LP12,         0.55f, 0.05f, W_FM,    0.12f, K,         0.f,  1, -1.f,  E_PERC,  M_TREM, 12, IFAM_ROTARY},
		{"VIBES",   T_FMBELL,  T_BELLS,   T_ANALOG,  0.25f, F_OFF,          -1.f, -1.f,   K,       0.f,   K,         0.f,  1, -1.f,  E_PERC,  M_TREM, 12, IFAM_SPACE},
		{"ORGAN",   T_ORGAN,   T_ORGAN,   T_KEEP,    0.3f,  F_LP12,         0.6f,  0.05f, W_NONE,  0.f,   K,         0.f,  1, -1.f,  E_ORGAN, M_TREM, KS, IFAM_ROTARY},
		{"SOFTBRSS",T_SAWOCT,  T_VOWELS,  T_ANALOG,  0.45f, kCircuit + 10,  0.42f, 0.1f,  K,       0.f,   S_FORMANT, 0.15f,2, 0.08f, E_SUST,  M_VIB,  KS, IFAM_TAPEAMP},
	},
	{   // CLASSIC: the strings, the winds, the church organ, the harp
		{"STRINGS", T_STRINGS, T_ANALOG,  T_STRINGS, 0.5f,  F_LP12,         0.6f,  0.1f,  K,       0.f,   K,         0.f,  6, 0.15f, E_SWELL, M_VIB,  12, IFAM_REVERB},
		{"WINDS",   T_VOXOO,   T_PWM,     T_KEEP,    0.3f,  F_LP12,         0.55f, 0.05f, K,       0.f,   S_FORMANT, 0.25f,1, -1.f,  E_SUST,  M_VIB,  KS, IFAM_SPACE},
		{"CHURCH",  T_ORGAN,   T_ORGAN,   T_ORGAN,   0.7f,  F_OFF,          -1.f, -1.f,   W_NONE,  0.f,   K,         0.f,  1, -1.f,  E_ORGAN, M_NONE, 12, IFAM_REVERB},
		{"HARP",    T_PLUCK,   T_ANALOG,  T_KEEP,    0.2f,  kCircuit + 10,  0.6f,  0.1f,  K,       0.f,   K,         0.f,  1, -1.f,  E_PLUCK, M_NONE, KS, IFAM_REVERB},
	},
	{   // SWING: the clarinet, the muted trumpet, the upright, the vibes
		{"CLARINET",T_PWM,     T_ANALOG,  T_KEEP,    0.75f, F_LP12,         0.45f, 0.1f,  K,       0.f,   S_SPECLP,  0.2f, 1, -1.f,  E_SUST,  M_VIB,  KS, IFAM_SPACE},
		{"MUTE TPT",T_VOWELS,  T_SAWOCT,  T_KEEP,    0.55f, kCircuit + 11,  0.45f, 0.3f,  K,       0.f,   S_FORMANT, 0.35f,1, -1.f,  E_SUST,  M_VIB,  KS, IFAM_TAPEAMP},
		{"UPRIGHT", T_SUB,     T_ANALOG,  T_ANALOG,  0.2f,  kCircuit + 10,  0.4f,  0.1f,  K,       0.f,   K,         0.f,  1, -1.f,  E_PLUCK, M_NONE, 12, IFAM_TAPEAMP},
		{"VIBES",   T_FMBELL,  T_BELLS,   T_KEEP,    0.25f, F_OFF,          -1.f, -1.f,   K,       0.f,   K,         0.f,  1, -1.f,  E_PERC,  M_TREM, KS, IFAM_LOFI},
	},
	{   // LO-FI: the tape EP, the dusty pad, the cassette lead, the crunch
		{"TAPE EP", T_FM,      T_FM31,    T_ANALOG,  0.2f,  kCircuit + 8,   0.45f, 0.05f, K,       0.f,   K,         0.f,  1, -1.f,  E_PERC,  M_DRIFT, 12, IFAM_LOFI},
		{"DUSTY",   T_WARMPAD, T_CHOIR,   T_WARMPAD, 0.3f,  kCircuit + 10,  0.4f,  0.1f,  K,       0.f,   S_SPECLP,  0.3f, 3, 0.15f, E_SWELL, M_DRIFT, 7, IFAM_TAPEAMP},
		{"CASSETTE",T_ANALOG,  T_PWM,     T_KEEP,    0.25f, F_LP12,         0.42f, 0.1f,  K,       0.f,   K,         0.f,  2, 0.08f, E_KEEP,  M_DRIFT, KS, IFAM_LOFI},
		{"CRUNCH",  T_DIGITAL, T_BARS,    T_KEEP,    0.3f,  kCircuit + 8,   0.4f,  0.2f,  W_QUANT, 0.4f,  K,         0.f,  1, -1.f,  E_PLUCK, M_DRIFT, KS, IFAM_LOFI},
	},
	{   // TRANCE: the supersaw, the pluck, the gated pad, the arp
		{"SUPERSAW",T_ANALOG,  T_SAWOCT,  T_ANALOG,  0.5f,  F_LP12,         0.72f, 0.15f, W_NONE,  0.f,   K,         0.f,  9, 0.38f, E_SUST,  M_NONE, 12, IFAM_DELAYS},
		{"PLUCK",   T_ANALOG,  T_SAWOCT,  T_ANALOG,  0.5f,  F_LADDER,       0.62f, 0.3f,  W_NONE,  0.f,   K,         0.f,  5, 0.25f, E_PLUCK, M_NONE, 12, IFAM_ECHO},
		{"GATED",   T_ANALOG,  T_WARMPAD, T_ANALOG,  0.5f,  F_LP12,         0.68f, 0.2f,  W_NONE,  0.f,   K,         0.f,  7, 0.32f, E_SUST,  M_TREM, 7, IFAM_REVERB},
		{"ARP",     T_SYNC,    T_ANALOG,  T_KEEP,    0.5f,  kCircuit + 6,   0.6f,  0.3f,  W_SYNC,  0.25f, K,         0.f,  3, 0.15f, E_PLUCK, M_NONE, KS, IFAM_DELAYS},
	},
	{   // DUB
		{"SKANK", T_ORGAN, T_PWM, T_ANALOG, 0.4f, kCircuit + 4, 0.54f, 0.28f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PLUCK, M_PWM, 7, IFAM_ECHO},
		{"TAPEKEYS", T_WARMPAD, T_ANALOG, T_ORGAN, 0.4f, kCircuit + 8, 0.50f, 0.21f, W_NONE, 0.f, K, 0.f, 5, 0.23f, E_ORGAN, M_DRIFT, 12, IFAM_TAPEAMP},
		{"DUBSUB", T_SUB, T_ANALOG, T_SUB, 0.4f, kCircuit + 1, 0.32f, 0.16f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_SUST, M_NONE, -12, IFAM_ECHO},
		{"MIST", T_CHOIR, T_AIR, T_WARMPAD, 0.4f, kCircuit + 10, 0.55f, 0.18f, W_NONE, 0.f, K, 0.f, 5, 0.23f, E_SWELL, M_DRIFT, 7, IFAM_SPACE},
	},
	{   // DNB
		{"REESERUN", T_REESE, T_HOOVER, T_SUB, 0.4f, kCircuit + 2, 0.52f, 0.32f, W_NONE, 0.f, K, 0.f, 5, 0.23f, E_SUST, M_WOB, -12, IFAM_DRIVE},
		{"NEURO", T_GROWL, T_METAL, T_FM31, 0.4f, kCircuit + 14, 0.46f, 0.35f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_SUST, M_WOB, -12, IFAM_FILTER},
		{"JUNGLE", T_HOOVER, T_SAWOCT, T_ANALOG, 0.4f, kCircuit + 5, 0.66f, 0.24f, W_NONE, 0.f, K, 0.f, 5, 0.23f, E_PLUCK, M_PWM, 12, IFAM_DYN},
		{"ROLLER", T_FM, T_GRIT, T_SUB, 0.4f, kCircuit + 3, 0.48f, 0.26f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PERC, M_ACID, -12, IFAM_CLIP},
	},
	{   // BREAKS
		{"RAVESTAB", T_SAWOCT, T_HOOVER, T_ORGAN, 0.4f, kCircuit + 9, 0.65f, 0.29f, W_NONE, 0.f, K, 0.f, 5, 0.23f, E_PLUCK, M_NONE, 7, IFAM_CLIP},
		{"CUTUP", T_DIGITAL, T_COMB, T_PWM, 0.4f, kCircuit + 2, 0.57f, 0.32f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PERC, M_TREM, 12, IFAM_GLITCH},
		{"BBOY", T_SYNC, T_ANALOG, T_SUB, 0.4f, kCircuit + 4, 0.52f, 0.20f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PLUCK, M_PWM, -12, IFAM_FILTER},
		{"BUBBLE", T_ACID, T_FOLD, T_FM, 0.4f, kCircuit + 0, 0.42f, 0.46f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PERC, M_ACID, 12, IFAM_DELAYS},
	},
	{   // GARAGE
		{"TWOSTEP", T_ORGAN, T_ANALOG, T_BARS, 0.4f, kCircuit + 8, 0.53f, 0.21f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PLUCK, M_NONE, 7, IFAM_SPACE},
		{"BUMP", T_SUB, T_FM, T_ANALOG, 0.4f, kCircuit + 6, 0.36f, 0.27f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PLUCK, M_WOB, -12, IFAM_DYN},
		{"CHOP", T_VOXAH, T_VOXOO, T_AIR, 0.4f, kCircuit + 11, 0.59f, 0.23f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PERC, M_TREM, 12, IFAM_DELAYS},
		{"SILK", T_PWM, T_WARMPAD, T_ORGAN, 0.4f, kCircuit + 4, 0.58f, 0.16f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_ORGAN, M_VIB, 7, IFAM_MODFX},
	},
	{   // AMAPIANO
		{"LOGDRUM", T_FM, T_SUB, T_SUB, 0.4f, kCircuit + 1, 0.38f, 0.22f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PERC, M_NONE, -12, IFAM_DYN},
		{"MALLETS", T_BARS, T_PLUCK, T_FM, 0.4f, kCircuit + 10, 0.54f, 0.17f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PLUCK, M_NONE, 12, IFAM_SPACE},
		{"GLASSKEY", T_FMBELL, T_GLASS, T_ANALOG, 0.4f, kCircuit + 7, 0.47f, 0.15f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_PLUCK, M_DRIFT, 7, IFAM_TAPEAMP},
		{"WHISTLE", T_AIR, T_ORGAN, T_VOWELS, 0.4f, kCircuit + 4, 0.64f, 0.24f, W_NONE, 0.f, K, 0.f, 1, 0.f, E_SUST, M_VIB, 12, IFAM_DELAYS},
	},
};
// clang-format on
}  // namespace sty

/// The recipe the seed draws in style `st` (0..kRecipes-1), from dice of its own.
inline int recipeOf(int st, uint32_t sd) {
	Dice d(sd ^ 0x5EC1BEu ^ (static_cast<uint32_t>(st) << 8));
	return d.below(kRecipes);
}
inline const Recipe& recipe(int st, int r) { return sty::kRecipe[st < 0 || st >= kStyles ? 0 : st][r < 0 || r >= kRecipes ? 0 : r]; }

/// The style's colour and the recipe on ONDE's GEN `v` (family `fam`), from `d`.
inline void colourSound(float* v, int st, int fam, int rc, Dice& d) {
	using namespace onde;
	if (st < 0 || st >= kStyles)
		return;
	const Colour& c = sty::kColour[st];
	const Recipe& R = recipe(st, rc);
	auto cl = [](float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); };
	auto around = [&](float x, float w) { return x + (d.uni() - 0.5f) * 2.f * w; };
	auto tableOf = [](int t) { return static_cast<float>(t >= kMore ? kTableMoreAt + (t - kMore) : t); };
	const bool low = fam == R_BASS;
	// --- the recipe: the instrument
	if (R.t0 >= 0) {
		const int t = d.chance(0.7f) || R.t0b < 0 ? R.t0 : R.t0b;
		v[oscP(0, OP_TABLE)] = tableOf(t);
		if (t == T_ANALOG)
			v[P_SHAPES] = 1.f;  // ANALOG's pure shapes: Pos on SINE TRI SAW SQUARE PULSE
		v[P_TABLEB] = 0.f, v[P_TMORPH] = 0.f;
	}
	if (R.t1 >= 0 && v[oscP(1, OP_LEVEL)] > 0.01f)
		v[oscP(1, OP_TABLE)] = tableOf(R.t1);
	if (R.pos >= 0.f)
		v[oscP(0, OP_POS)] = cl(around(R.pos, static_cast<int>(v[oscP(0, OP_TABLE)] + 0.5f) == T_ANALOG ? 0.04f : 0.12f), 0.f, 1.f);
	if (R.filt >= 0) {
		v[filtP(0, FP_TYPE)] = static_cast<float>(R.filt >= kCircuit ? F_MODEL + (R.filt - kCircuit) : R.filt);
		v[P_FMORPH] = 0.f;
	}
	if (R.cut >= 0.f)
		v[filtP(0, FP_CUTOFF)] = around(R.cut, 0.06f);
	if (R.reso >= 0.f)
		v[filtP(0, FP_RESO)] = around(R.reso, 0.06f);
	if (R.warp >= 0) {
		v[oscP(0, OP_WARP)] = static_cast<float>(R.warp);
		v[oscP(0, OP_WARPAMT)] = cl(around(R.warpAmt, 0.08f), 0.f, 1.f);
	}
	if (R.spect >= 0) {
		v[oscP(0, OP_SPECT)] = static_cast<float>(R.spect);
		v[oscP(0, OP_SPECTAMT)] = cl(around(R.spectAmt, 0.06f), 0.f, 1.f);
	}
	if (R.uni > 0) {
		v[oscP(0, OP_UNISON)] = static_cast<float>(low && R.uni > 2 ? 2 : R.uni);
		if (R.det >= 0.f)
			v[oscP(0, OP_DETUNE)] = cl(around(R.det, 0.04f), 0.f, 1.f);
	}
	if (R.semi1 != sty::KS)
		v[oscP(1, OP_SEMI)] = static_cast<float>(low && R.semi1 < 0 ? 0 : R.semi1), v[oscP(1, OP_OCT)] = 0.f;
	auto env = [&](int e, float a0, float a1, float d0, float d1, float s0, float s1, float r0, float r1) {
		v[envP(e, 0)] = a0 + (a1 - a0) * d.uni();
		v[envP(e, 1)] = d0 + (d1 - d0) * d.uni();
		v[envP(e, 2)] = s0 + (s1 - s0) * d.uni();
		v[envP(e, 3)] = r0 + (r1 - r0) * d.uni();
	};
	switch (R.env) {
		case E_PERC:
			env(0, 0.f, 0.02f, 0.34f, 0.46f, 0.f, 0.12f, 0.24f, 0.34f);
			env(1, 0.f, 0.01f, 0.28f, 0.4f, 0.f, 0.15f, 0.24f, 0.34f);
			v[filtP(0, FP_ENVAMT)] = 0.25f + 0.25f * d.uni();
			break;
		case E_PLUCK:
			env(0, 0.f, 0.01f, 0.24f, 0.34f, 0.f, 0.f, 0.18f, 0.26f);
			env(1, 0.f, 0.01f, 0.2f, 0.3f, 0.f, 0.f, 0.18f, 0.26f);
			v[filtP(0, FP_ENVAMT)] = 0.35f + 0.25f * d.uni();
			break;
		case E_SUST:
			env(0, 0.06f, 0.18f, 0.35f, 0.5f, 0.65f, 0.85f, 0.26f, 0.38f);
			env(1, 0.08f, 0.2f, 0.35f, 0.5f, 0.3f, 0.6f, 0.26f, 0.38f);
			v[filtP(0, FP_ENVAMT)] = 0.15f + 0.2f * d.uni();
			break;
		case E_SWELL:
			env(0, 0.38f, 0.54f, 0.5f, 0.6f, 0.75f, 1.f, 0.48f, 0.62f);
			v[filtP(0, FP_ENVAMT)] = 0.05f + 0.1f * d.uni();
			break;
		case E_ORGAN:
			env(0, 0.f, 0.02f, 0.3f, 0.3f, 1.f, 1.f, 0.12f, 0.2f);
			v[filtP(0, FP_ENVAMT)] = 0.f;
			break;
		case E_LONG:
			env(0, 0.55f, 0.7f, 0.55f, 0.65f, 0.8f, 1.f, 0.62f, 0.75f);
			v[filtP(0, FP_ENVAMT)] = 0.05f * d.uni();
			break;
		default: break;
	}
	// --- the motion
	auto freeLink = [&]() {
		for (int i = 0; i < kLinks; i++)
			if (static_cast<int>(v[linkP(i, LK_SRC)]) == SRC_OFF)
				return i;
		return -1;
	};
	auto link = [&](int src, int p, float amt) {
		const int i = freeLink();
		if (i < 0 || destOf(p) <= 0)
			return;
		v[linkP(i, LK_SRC)] = static_cast<float>(src);
		v[linkP(i, LK_DST)] = static_cast<float>(destOf(p));
		v[linkP(i, LK_AMT)] = cl(amt, -1.f, 1.f);
		v[linkP(i, LK_CURVE)] = 0.f;
	};
	switch (R.mod) {
		case M_VIB:  // LFO 4: a vibrato that comes in
			v[lfoP(3, LF_SHAPE)] = SH_SINE, v[lfoP(3, LF_MODE)] = LM_RETRIG;
			v[lfoP(3, LF_RATE)] = 0.58f + 0.06f * d.uni(), v[lfoP(3, LF_FADE)] = 0.45f + 0.15f * d.uni();
			link(SRC_LFO4, kPitch, 0.003f + 0.003f * d.uni());
			break;
		case M_TREM:  // LFO 4 on the level of osc 1: the suitcase's tremolo, the gate of the pad
			v[lfoP(3, LF_SHAPE)] = static_cast<float>(st == AS_TRANCE ? SH_SQUARE : SH_SINE), v[lfoP(3, LF_MODE)] = LM_FREEBPM;
			v[lfoP(3, LF_RATE)] = st == AS_TRANCE ? 0.78f : 0.6f + 0.1f * d.uni(), v[lfoP(3, LF_FADE)] = 0.f;
			link(SRC_LFO4, oscP(0, OP_LEVEL), st == AS_TRANCE ? -0.6f : -(0.15f + 0.2f * d.uni()));
			break;
		case M_WOB:  // LFO 4 in time on the cutoff
			v[lfoP(3, LF_SHAPE)] = static_cast<float>(d.chance(0.5f) ? SH_TRI : SH_SAW), v[lfoP(3, LF_MODE)] = LM_TRIGBPM;
			v[lfoP(3, LF_RATE)] = 0.6f + 0.2f * d.uni(), v[lfoP(3, LF_FADE)] = 0.f;
			link(SRC_LFO4, filtP(0, FP_CUTOFF), 0.15f + 0.2f * d.uni());
			break;
		case M_ACID:  // the 303: a short envelope on a resonant filter, glide, mono
			env(1, 0.f, 0.01f, 0.24f, 0.36f, 0.f, 0.f, 0.2f, 0.28f);
			v[filtP(0, FP_ENVAMT)] = 0.5f + 0.25f * d.uni();
			v[P_GLIDE] = 0.15f + 0.15f * d.uni();
			v[P_LEGATO] = 2.f;
			link(SRC_VEL, filtP(0, FP_ENVAMT), 0.2f + 0.2f * d.uni());
			break;
		case M_PWM:
			v[oscP(1, OP_WARP)] = W_PWM, v[oscP(1, OP_WARPAMT)] = 0.3f;
			v[lfoP(3, LF_SHAPE)] = SH_TRI, v[lfoP(3, LF_MODE)] = LM_FREE, v[lfoP(3, LF_RATE)] = 0.3f + 0.2f * d.uni();
			link(SRC_LFO4, oscP(1, OP_WARPAMT), 0.3f + 0.2f * d.uni());
			break;
		case M_DRIFT:  // the tape's wow: slow random on the pitch, the drift up
			v[P_DRIFT] = cl(v[P_DRIFT] + 0.25f + 0.25f * d.uni(), 0.f, 1.f);
			v[P_RNDRATE] = 0.1f + 0.15f * d.uni(), v[P_RNDSMOOTH] = 0.8f + 0.2f * d.uni();
			link(SRC_RANDOM, kPitch, 0.002f + 0.003f * d.uni());
			break;
		case M_SHIM:  // slow motion through the tables and the spectrum
			v[lfoP(3, LF_SHAPE)] = SH_SMOOTH, v[lfoP(3, LF_MODE)] = LM_FREE, v[lfoP(3, LF_RATE)] = 0.05f + 0.1f * d.uni();
			link(SRC_LFO4, oscP(0, OP_POS), 0.2f + 0.2f * d.uni());
			link(SRC_LFO4, oscP(0, OP_SPECTAMT), 0.15f + 0.2f * d.uni());
			break;
		default: break;
	}
	// --- the style's colour, on every recipe of it
	v[filtP(0, FP_CUTOFF)] = cl(v[filtP(0, FP_CUTOFF)] + c.cut, 0.2f, 1.f);
	v[filtP(0, FP_RESO)] = cl(v[filtP(0, FP_RESO)] + c.reso, 0.f, 0.92f);
	v[filtP(0, FP_DRIVE)] = cl(v[filtP(0, FP_DRIVE)] + c.drive, 0.f, 1.f);
	v[envP(0, 0)] = cl(v[envP(0, 0)] + c.atk, 0.f, 0.85f);
	v[envP(0, 3)] = cl(v[envP(0, 3)] + c.rel, 0.08f, 0.85f);
	if (c.width >= 0.f)
		v[P_WIDTH] = cl(0.5f * (v[P_WIDTH] + c.width), 0.f, 1.f);
	if (c.noise > 0.f && !low) {
		v[P_NOISE] = cl(c.noise * (0.6f + 0.8f * d.uni()), 0.f, 0.4f);
		v[P_NOISETYPE] = static_cast<float>(c.noiseType);
	}
	if (c.glide >= 0.f && (R.mod != M_ACID))
		v[P_GLIDE] = c.glide;
	if (st == AS_TECHNO || st == AS_ACID || st == AS_FUNK)
		for (int k = 0; k < kOsc; k++)
			v[oscP(k, OP_SPREAD)] = cl(v[oscP(k, OP_SPREAD)] * 0.5f, 0.f, 1.f);  // narrow, in the middle
	if (st == AS_AMBIENT || st == AS_TRANCE || st == AS_CLASSIC)
		v[oscP(0, OP_SPREAD)] = cl(v[oscP(0, OP_SPREAD)] + 0.3f, 0.f, 1.f);
}

/// A circuit of the style (racine::FilterType) for ATELIER's dice (FREE: any).
inline int circuitOf(int st, Dice& d, int any) {
	if (st == AS_FREE || st < 0 || st >= kStyles)
		return d.below(any);
	return sty::kColour[st].circuits[d.below(4)];
}
/// The family of an effect for the style (the first: the recipe's, if it has one).
inline int fxOf(int st, int rc, int k, Dice& d) {
	const Recipe& R = recipe(st, rc);
	if (k == 0 && R.fx >= 0)
		return R.fx;
	return sty::kColour[st < 0 || st >= kStyles ? 0 : st].fx[d.below(3)];
}

}  // namespace atelier
