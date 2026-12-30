#pragma once
// ROSÉE: the sound starting points of a voice and the eight factory climates.
// Pure C++17, plain data and the few lines that turn it into controls.
//
// A starting point (drop, bubble, blop, bip, bell, pluck, cricket, glitch,
// texture) is not a voice of its own: it is a setting of the one sculptor
// structure (Sculptor.hpp), every control of SOURCE, GATE, BODY and AIR and the
// sound controls of MAIN. Loading one leaves the brain and its sequence alone.
//
// A climate is everything: the eight voices (sound, brain, sequences, seeds),
// the weather and the space.
#include "Brains.hpp"
#include "Params.hpp"
#include "../../core/Insert.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace rosee {

struct Climate {
	char name[16] = {};
	float v[kVoices][VP_COUNT] = {};
	float g[G_COUNT] = {};
	Sequence seq[kVoices];
	uint32_t seed[kVoices] = {};
	int8_t sound[kVoices] = {};  // the starting point each voice came from, -1 = none
	core::InsertState ins;       // the insert (core/Insert.hpp): none in the factory climates
	int8_t src[kVoices] = {};    // (ULTIME) the source of each voice (OscSource): 0 = the 259 (the factory climates)
	// (r2, son.md S3) The trim of the climate's output (LevelMatch): what GEN
	// measured so that a climate it made plays at the loudness of the factory's.
	// 1 = none (every climate of before, the factory's). The patch's " Z".
	float trim = 1.f;
	uint32_t drawn = 0;  // (corrjeu, S14) the GEN or MUTATE the trim measures (0: none), not saved
	VoiceX vx[kVoices];  // (r2, P1) each voice's sources' own settings and its filter (" Z")
	float soundDb[kVoices] = {};  // (lot 0812B) the level of the starting point the hand gave each voice (soundTrimDb), 0 = none
};

// ---------------------------------------------------------------------------
// Sound starting points
// ---------------------------------------------------------------------------
enum Sound { S_DROP, S_BUBBLE, S_BLOP, S_BIP, S_BELL, S_PLUCK, S_CRICKET, S_GLITCH, S_TEXTURE, S_COUNT };
constexpr const char* kSoundNames[S_COUNT] = {"drop", "bubble", "blop", "bip", "bell", "pluck", "cricket", "glitch", "texture"};

/// (lot 0812B, niveaux) The level of each starting point when the hand (Browse,
/// ?SON) gives it to a voice, dB on that voice's LEVEL. Each written into the
/// 8 voices of Morning dew (tools/lot0812b_niveaux.cpp PART_ROSEE, 12 s): bip
/// -46.1, glitch -34.3, texture -31.9, cricket -30.0, drop -24.5, blop -21.3,
/// bubble -17.1, bell -15.0, pluck -13.7 LUFS (32 dB); brought to -19.5 +-2 LU
/// (the climates' median is -18.4), a boost's peak at most 9 V. The factory
/// climates and the GEN keep their own balance (0 dB: they are not the hand's).
constexpr float kSoundTrimDb[S_COUNT] = {3.f, -0.4f, 0.f, 20.3f, -2.5f, -3.8f, 5.f, 12.2f, 9.7f};
inline float soundTrimDb(int s) { return s >= 0 && s < S_COUNT ? kSoundTrimDb[s] : 0.f; }

/// The controls a starting point sets: every sound control (MAIN's Timbre,
/// Decay, Body, Drop, Octave, and SOURCE, GATE, BODY, AIR).
inline bool isSoundParam(int p) {
	return p == V_OCTAVE || p == V_TIMBRE || p == V_DECAY || p == V_BODY || p == V_DROP || (p >= V_OSC && p <= V_GSIZE);
}

struct Set {
	int p;
	float v;
};

inline float startingDecay(int sound) {
	constexpr float values[S_COUNT] = {0.2f, 0.4f, 0.3f, 0.08f, 0.65f, 0.42f, 0.15f, 0.04f, 0.75f};
	return sound >= 0 && sound < S_COUNT ? values[sound] : 0.4f;
}

/// Writes starting point `s` into the controls `k` of a voice.
inline void loadSound(int s, float* k) {
	for (int p = 0; p < VP_COUNT; p++)
		if (isSoundParam(p))
			k[p] = kVoiceParams[p].def;
	static const Set kDrop[] = {{V_OCTAVE, 1}, {V_OSC, 0.f}, {V_DROP, 0.9f}, {V_RISE, 0.45f}, {V_DSIZE, 0.5f}, {V_DECAY, 0.2f}, {V_GRAINS, 0.08f}, {V_GSIZE, 0.2f}, {-1, 0}};
	static const Set kBubble[] = {{V_OCTAVE, 0}, {V_OSC, 0.25f}, {V_TIMBRE, 0.f}, {V_INDEX, 0.f}, {V_DROP, 0.85f}, {V_RISE, 0.9f}, {V_DSIZE, 0.75f}, {V_BODY, 0.25f}, {V_BTYPE, BODY_WATER}, {V_BDECAY, 0.35f}, {-1, 0}};
	static const Set kBlop[] = {{V_OCTAVE, 0}, {V_OSC, 0.9f}, {V_TIMBRE, 0.2f}, {V_INDEX, 0.1f}, {V_RATIO, 0.6f}, {V_LPG, LPG_BLOP}, {V_DECAY, 0.3f}, {-1, 0}};
	static const Set kBip[] = {{V_OCTAVE, 2}, {V_OSC, 0.8f}, {V_TIMBRE, 0.45f}, {V_RATIO, 0.4f}, {V_INDEX, 0.3f}, {V_LPG, LPG_BLOP}, {V_DECAY, 0.08f}, {V_STRIKE, 0.9f}, {-1, 0}};
	static const Set kBell[] = {{V_OCTAVE, 1}, {V_OSC, 0.7f}, {V_TIMBRE, 0.3f}, {V_RATIO, 0.76f}, {V_INDEX, 0.4f}, {V_LPG, LPG_PLUCK}, {V_DECAY, 0.65f}, {V_BODY, 0.45f}, {V_BTYPE, BODY_METAL}, {V_BDECAY, 0.7f}, {V_BTONE, 0.6f}, {-1, 0}};
	static const Set kPluck[] = {{V_OCTAVE, 0}, {V_OSC, 0.6f}, {V_TIMBRE, 0.5f}, {V_SYMMETRY, 0.7f}, {V_LPG, LPG_PLUCK}, {V_DECAY, 0.42f}, {V_BODY, 0.5f}, {V_BTYPE, BODY_WOOD}, {V_BDECAY, 0.45f}, {V_BHARD, 0.7f}, {-1, 0}};
	static const Set kCricket[] = {{V_OCTAVE, 2}, {V_OSC, 0.f}, {V_GRAINS, 0.9f}, {V_GRATE, 0.85f}, {V_GSIZE, 0.15f}, {V_NOISE, 0.08f}, {V_NTONE, 0.9f}, {V_NDECAY, 0.15f}, {V_LPG, LPG_OPEN}, {V_DECAY, 0.15f}, {-1, 0}};
	static const Set kGlitch[] = {{V_OCTAVE, 1}, {V_OSC, 0.8f}, {V_TIMBRE, 0.8f}, {V_RATIO, 0.35f}, {V_INDEX, 0.9f}, {V_MODSHAPE, 1}, {V_MODDEST, MOD_FM_TIMBRE}, {V_LPG, LPG_BLOP}, {V_DECAY, 0.04f}, {V_GRAINS, 0.3f}, {V_GRATE, 0.95f}, {V_GSIZE, 0.05f}, {-1, 0}};
	static const Set kTexture[] = {{V_OCTAVE, 0}, {V_OSC, 0.2f}, {V_TIMBRE, 0.35f}, {V_NOISE, 0.6f}, {V_NTONE, 0.5f}, {V_NDECAY, 0.75f}, {V_GRAINS, 0.4f}, {V_GRATE, 0.5f}, {V_LPG, LPG_OPEN}, {V_ATTACK, 0.45f}, {V_DECAY, 0.75f}, {V_HOLD, 0.8f}, {-1, 0}};
	static const Set* const kAll[S_COUNT] = {kDrop, kBubble, kBlop, kBip, kBell, kPluck, kCricket, kGlitch, kTexture};
	if (s < 0 || s >= S_COUNT)
		return;
	for (const Set* x = kAll[s]; x->p >= 0; x++)
		k[x->p] = x->v;
}

// ---------------------------------------------------------------------------
// Sequences
// ---------------------------------------------------------------------------
/// A written sequence of `len` stages from a seed: degrees of the pentatonic
/// inside the mood (I II III V VI), short and long stages, a few rests and
/// ratchets. `busy` 0..1.
inline void writeSequence(Sequence& s, uint32_t seed, float busy) {
	Rng r;
	r.seed(seed * 2246822519u + 7u);
	static const int kDeg[7] = {0, 1, 2, 4, 5, 7, 9};
	for (int i = 0; i < kStagesMax; i++) {
		Stage& st = s.st[i];
		st = Stage();
		st.degree = static_cast<int8_t>(kDeg[r.below(7)]);
		st.dur = static_cast<uint8_t>(r.chance(0.3f + 0.5f * busy) ? 1 : (r.chance(0.6f) ? 2 : 3));
		st.prob = static_cast<uint8_t>(r.chance(0.7f) ? 100 : 55 + r.below(40));
		st.on = r.chance(0.55f + 0.4f * busy);
		st.ratchet = static_cast<uint8_t>(r.chance(0.08f) ? 2 : 1);
		st.vel = static_cast<uint8_t>(70 + r.below(57));
		st.mod = static_cast<int8_t>(r.below(40) - 20);
	}
	s.st[0].on = true;
	s.st[0].degree = 0;
}

// ---------------------------------------------------------------------------
// The eight factory climates
// ---------------------------------------------------------------------------
struct VoiceRecipe {
	int sound, brain, octave;
	float density, grid, level, echo, space;
	Set extra[5];
};
struct ClimateRecipe {
	const char* name;
	float weather, grid;
	float echo[6];  // zone, rate, repeats, color, halo, level
	float verb[6];  // program, decay, predelay, tone, diffusion, level
	VoiceRecipe voice[kVoices];
};

constexpr Set kEnd = {-1, 0.f};

/// (FINAL) The factory climates: the eight of before, then three for the
/// minimal (kMinimalFirst on): every voice Steps on Core's 1/16 (Grid 100 %),
/// patterns written stage by stage (minimalPattern), short tonal strikes, a
/// short room (0.9 s) instead of the long hall. Added after the eight, never
/// moved: a factory climate is named by its index (PA_FACTORY, Browse).
constexpr int kFactoryClimates = 11;
constexpr int kMinimalFirst = 8;

inline const ClimateRecipe& climateRecipe(int i) {
	static const ClimateRecipe kRecipes[kFactoryClimates] = {
		{"Morning dew", 0.15f, 0.f, {4, 0.5f, 0.45f, 0.65f, 0.5f, 0.6f}, {2, 0.6f, 0.15f, 0.7f, 0.6f, 0.7f}, {
			{S_DROP, B_RAIN, 1, 0.4f, 0.f, 0.7f, 0.3f, 0.35f, {{V_RLEAVES, 0.7f}, {V_RBOUNCE, 0.5f}, kEnd}},
			{S_DROP, B_RAIN, 2, 0.3f, 0.f, 0.55f, 0.35f, 0.4f, {{V_RGRAV, 0.65f}, kEnd}},
			{S_BUBBLE, B_UNCERT, 0, 0.35f, 0.f, 0.6f, 0.2f, 0.4f, {{V_UMUTATE, 0.1f}, {V_URATE, 0.35f}, kEnd}},
			{S_BELL, B_STEPS, 1, 0.4f, 0.f, 0.5f, 0.3f, 0.45f, {{V_SLEN, 12}, {V_SRATE, 0.3f}, kEnd}},
			{S_BLOP, B_FIREFLY, 0, 0.5f, 0.f, 0.6f, 0.15f, 0.3f, {{V_FCOUPLE, 0.2f}, kEnd}},
			{S_PLUCK, B_STEPS, -1, 0.3f, 0.f, 0.55f, 0.1f, 0.3f, {{V_SLEN, 8}, {V_SRATE, 0.2f}, kEnd}},
			{S_TEXTURE, B_UNCERT, 0, 0.2f, 0.f, 0.4f, 0.2f, 0.6f, {{V_USRC, SRC_DRIFT}, kEnd}},
			{S_CRICKET, B_FIREFLY, 2, 0.25f, 0.f, 0.35f, 0.1f, 0.3f, {{V_FCOUPLE, 0.5f}, kEnd}}}},
		{"Cave", 0.3f, 0.f, {5, 0.45f, 0.6f, 0.4f, 0.6f, 0.7f}, {2, 0.9f, 0.35f, 0.45f, 0.7f, 0.8f}, {
			{S_DROP, B_RAIN, 1, 0.35f, 0.f, 0.7f, 0.45f, 0.6f, {{V_BODY, 0.3f}, {V_BTYPE, BODY_WATER}, {V_RLEAVES, 0.3f}, kEnd}},
			{S_DROP, B_RAIN, 0, 0.25f, 0.f, 0.6f, 0.4f, 0.6f, {{V_RGRAV, 0.3f}, {V_RBOUNCE, 0.3f}, kEnd}},
			{S_BUBBLE, B_RAIN, -1, 0.2f, 0.f, 0.6f, 0.3f, 0.6f, {{V_RLEAVES, 0.f}, kEnd}},
			{S_BLOP, B_UNCERT, -1, 0.3f, 0.f, 0.6f, 0.3f, 0.5f, {{V_USRC, SRC_FLUCT}, {V_URATE, 0.2f}, kEnd}},
			{S_BELL, B_UNCERT, 1, 0.2f, 0.f, 0.4f, 0.4f, 0.7f, {{V_BTYPE, BODY_GLASS}, kEnd}},
			{S_TEXTURE, B_FIREFLY, -1, 0.3f, 0.f, 0.4f, 0.2f, 0.7f, {{V_FRATE, 0.1f}, kEnd}},
			{S_DROP, B_FIREFLY, 2, 0.3f, 0.f, 0.4f, 0.5f, 0.6f, {{V_FCOUPLE, 0.1f}, kEnd}},
			{S_PLUCK, B_STEPS, -2, 0.25f, 0.f, 0.5f, 0.2f, 0.5f, {{V_SRATE, 0.15f}, {V_BTYPE, BODY_SKIN}, kEnd}}}},
		{"Tin roof", 0.6f, 0.4f, {3, 0.55f, 0.35f, 0.7f, 0.3f, 0.5f}, {6, 0.45f, 0.05f, 0.75f, 0.6f, 0.6f}, {
			{S_DROP, B_RAIN, 1, 0.6f, 0.f, 0.6f, 0.2f, 0.3f, {{V_BODY, 0.5f}, {V_BTYPE, BODY_METAL}, {V_RLEAVES, 0.f}, kEnd}},
			{S_DROP, B_RAIN, 2, 0.6f, 0.f, 0.5f, 0.2f, 0.3f, {{V_BODY, 0.6f}, {V_BTYPE, BODY_METAL}, {V_BDECAY, 0.3f}, kEnd}},
			{S_BIP, B_RAIN, 1, 0.5f, 0.5f, 0.45f, 0.3f, 0.3f, {{V_RBOUNCE, 0.7f}, kEnd}},
			{S_BIP, B_STEPS, 2, 0.5f, 1.f, 0.45f, 0.35f, 0.3f, {{V_SLEN, 16}, kEnd}},
			{S_GLITCH, B_UNCERT, 1, 0.4f, 1.f, 0.35f, 0.3f, 0.2f, {{V_UMUTATE, 0.05f}, kEnd}},
			{S_BLOP, B_STEPS, -1, 0.5f, 1.f, 0.6f, 0.1f, 0.2f, {{V_SLEN, 8}, kEnd}},
			{S_TEXTURE, B_RAIN, 0, 0.5f, 0.f, 0.35f, 0.1f, 0.5f, {{V_NTONE, 0.8f}, kEnd}},
			{S_BELL, B_FIREFLY, 1, 0.3f, 0.5f, 0.35f, 0.4f, 0.4f, {{V_BTYPE, BODY_METAL}, kEnd}}}},
		{"Night swamp", 0.4f, 0.f, {4, 0.4f, 0.5f, 0.35f, 0.5f, 0.6f}, {3, 0.7f, 0.25f, 0.4f, 0.6f, 0.7f}, {
			{S_CRICKET, B_FIREFLY, 2, 0.5f, 0.f, 0.45f, 0.1f, 0.4f, {{V_FCOUPLE, 0.75f}, {V_FRATE, 0.6f}, kEnd}},
			{S_CRICKET, B_FIREFLY, 3, 0.4f, 0.f, 0.35f, 0.1f, 0.4f, {{V_FCOUPLE, 0.75f}, {V_FRATE, 0.65f}, kEnd}},
			{S_BUBBLE, B_RAIN, -1, 0.35f, 0.f, 0.6f, 0.3f, 0.5f, {{V_RLEAVES, 0.f}, {V_RGRAV, 0.2f}, kEnd}},
			{S_BUBBLE, B_UNCERT, -1, 0.3f, 0.f, 0.5f, 0.3f, 0.5f, {{V_USRC, SRC_STORED}, kEnd}},
			{S_BLOP, B_UNCERT, -2, 0.3f, 0.f, 0.65f, 0.2f, 0.4f, {{V_URATE, 0.15f}, {V_DECAY, 0.5f}, kEnd}},
			{S_TEXTURE, B_UNCERT, -1, 0.25f, 0.f, 0.4f, 0.2f, 0.6f, {{V_USRC, SRC_DRIFT}, kEnd}},
			{S_GLITCH, B_FIREFLY, 2, 0.2f, 0.f, 0.3f, 0.3f, 0.4f, {{V_FCOUPLE, 0.3f}, kEnd}},
			{S_PLUCK, B_STEPS, -1, 0.3f, 0.f, 0.5f, 0.2f, 0.4f, {{V_SRATE, 0.2f}, {V_BTYPE, BODY_SKIN}, kEnd}}}},
		{"Greenhouse", 0.35f, 0.f, {4, 0.6f, 0.4f, 0.8f, 0.45f, 0.55f}, {1, 0.7f, 0.1f, 0.85f, 0.7f, 0.7f}, {
			{S_BELL, B_UNCERT, 1, 0.4f, 0.f, 0.5f, 0.3f, 0.5f, {{V_BTYPE, BODY_GLASS}, {V_BODY, 0.6f}, kEnd}},
			{S_BELL, B_UNCERT, 2, 0.3f, 0.f, 0.4f, 0.3f, 0.5f, {{V_BTYPE, BODY_GLASS}, {V_USRC, SRC_BITS}, kEnd}},
			{S_DROP, B_RAIN, 2, 0.4f, 0.f, 0.55f, 0.3f, 0.4f, {{V_BODY, 0.5f}, {V_BTYPE, BODY_GLASS}, {V_RLEAVES, 0.7f}, kEnd}},
			{S_DROP, B_RAIN, 1, 0.35f, 0.f, 0.55f, 0.3f, 0.4f, {{V_RLEAVES, 1.f}, kEnd}},
			{S_BIP, B_FIREFLY, 2, 0.4f, 0.f, 0.35f, 0.4f, 0.4f, {{V_FCOUPLE, 0.4f}, kEnd}},
			{S_PLUCK, B_STEPS, 0, 0.35f, 0.f, 0.5f, 0.2f, 0.4f, {{V_SLEN, 12}, {V_SRATE, 0.35f}, kEnd}},
			{S_BUBBLE, B_UNCERT, 0, 0.25f, 0.f, 0.45f, 0.2f, 0.5f, {kEnd}},
			{S_TEXTURE, B_FIREFLY, 1, 0.2f, 0.f, 0.3f, 0.2f, 0.7f, {{V_FRATE, 0.15f}, kEnd}}}},
		{"Tropical", 0.5f, 0.5f, {3, 0.55f, 0.35f, 0.6f, 0.35f, 0.55f}, {6, 0.5f, 0.1f, 0.7f, 0.6f, 0.55f}, {
			{S_PLUCK, B_STEPS, 0, 0.55f, 1.f, 0.6f, 0.25f, 0.3f, {{V_SLEN, 16}, {V_BTYPE, BODY_WOOD}, kEnd}},
			{S_BIP, B_FIREFLY, 2, 0.5f, 1.f, 0.4f, 0.3f, 0.3f, {{V_FCOUPLE, 0.9f}, kEnd}},
			{S_BIP, B_FIREFLY, 1, 0.5f, 1.f, 0.4f, 0.3f, 0.3f, {{V_FCOUPLE, 0.9f}, kEnd}},
			{S_DROP, B_RAIN, 1, 0.5f, 0.f, 0.55f, 0.3f, 0.35f, {{V_RLEAVES, 0.7f}, kEnd}},
			{S_BLOP, B_STEPS, -1, 0.6f, 1.f, 0.65f, 0.1f, 0.2f, {{V_SLEN, 8}, kEnd}},
			{S_CRICKET, B_FIREFLY, 3, 0.4f, 0.f, 0.3f, 0.2f, 0.3f, {{V_FCOUPLE, 0.6f}, kEnd}},
			{S_BELL, B_UNCERT, 1, 0.3f, 0.5f, 0.35f, 0.4f, 0.4f, {kEnd}},
			{S_BUBBLE, B_RAIN, 0, 0.35f, 0.f, 0.4f, 0.2f, 0.4f, {kEnd}}}},
		{"Under canopy", 0.25f, 0.f, {4, 0.45f, 0.5f, 0.5f, 0.55f, 0.6f}, {0, 0.65f, 0.2f, 0.55f, 0.6f, 0.7f}, {
			{S_DROP, B_RAIN, 1, 0.4f, 0.f, 0.65f, 0.3f, 0.45f, {{V_RLEAVES, 1.f}, {V_RBOUNCE, 0.35f}, kEnd}},
			{S_DROP, B_RAIN, 2, 0.3f, 0.f, 0.5f, 0.35f, 0.45f, {{V_RLEAVES, 1.f}, {V_BODY, 0.3f}, {V_BTYPE, BODY_WOOD}, kEnd}},
			{S_PLUCK, B_STEPS, 0, 0.35f, 0.f, 0.55f, 0.2f, 0.4f, {{V_SLEN, 10}, {V_SRATE, 0.25f}, kEnd}},
			{S_PLUCK, B_UNCERT, -1, 0.3f, 0.f, 0.5f, 0.2f, 0.4f, {{V_BTYPE, BODY_WOOD}, kEnd}},
			{S_TEXTURE, B_UNCERT, 0, 0.2f, 0.f, 0.4f, 0.2f, 0.6f, {{V_USRC, SRC_FLUCT}, kEnd}},
			{S_BLOP, B_FIREFLY, 0, 0.4f, 0.f, 0.5f, 0.2f, 0.35f, {{V_FCOUPLE, 0.35f}, kEnd}},
			{S_BELL, B_FIREFLY, 1, 0.25f, 0.f, 0.35f, 0.4f, 0.5f, {{V_FCOUPLE, 0.35f}, kEnd}},
			{S_BUBBLE, B_RAIN, 0, 0.25f, 0.f, 0.45f, 0.2f, 0.5f, {{V_RLEAVES, 0.6f}, kEnd}}}},
		{"Bamboo", 0.45f, 0.6f, {3, 0.6f, 0.3f, 0.55f, 0.3f, 0.5f}, {5, 0.5f, 0.1f, 0.6f, 0.6f, 0.6f}, {
			{S_BLOP, B_STEPS, 0, 0.55f, 1.f, 0.65f, 0.2f, 0.3f, {{V_BODY, 0.6f}, {V_BTYPE, BODY_WOOD}, {V_SLEN, 16}, kEnd}},
			{S_BLOP, B_STEPS, 1, 0.5f, 1.f, 0.55f, 0.2f, 0.3f, {{V_BODY, 0.6f}, {V_BTYPE, BODY_WOOD}, {V_SLEN, 12}, kEnd}},
			{S_PLUCK, B_STEPS, -1, 0.5f, 1.f, 0.6f, 0.1f, 0.25f, {{V_SLEN, 8}, kEnd}},
			{S_DROP, B_RAIN, 1, 0.4f, 0.5f, 0.5f, 0.3f, 0.35f, {{V_BODY, 0.4f}, {V_BTYPE, BODY_WOOD}, kEnd}},
			{S_BIP, B_UNCERT, 2, 0.35f, 1.f, 0.35f, 0.3f, 0.3f, {{V_UMUTATE, 0.05f}, kEnd}},
			{S_GLITCH, B_FIREFLY, 1, 0.3f, 1.f, 0.3f, 0.3f, 0.3f, {{V_FCOUPLE, 0.7f}, kEnd}},
			{S_TEXTURE, B_UNCERT, 0, 0.2f, 0.f, 0.35f, 0.2f, 0.5f, {kEnd}},
			{S_BELL, B_FIREFLY, 1, 0.25f, 0.5f, 0.35f, 0.3f, 0.45f, {{V_BTYPE, BODY_WOOD}, kEnd}}}},
		// (FINAL) The minimal: Steps on the grid, the weather at "as written"
		// (0.35: the density 50 % plays each stage as it is written), ROOM A
		// short, little echo. The stages: minimalPattern(). (Their levels: dry and sparse, they sat 7-10 dB under the others in the render; raised x1.7.)
		{"Min dots", 0.35f, 1.f, {2, 0.5f, 0.2f, 0.5f, 0.1f, 0.35f}, {6, 0.15f, 0.05f, 0.6f, 0.5f, 0.45f}, {
			{S_BLOP, B_STEPS, -1, 0.5f, 1.f, 0.94f, 0.05f, 0.1f, {{V_DECAY, 0.18f}, kEnd}},
			{S_BIP, B_STEPS, 2, 0.5f, 1.f, 0.68f, 0.15f, 0.1f, {{V_DECAY, 0.06f}, kEnd}},
			{S_PLUCK, B_STEPS, 0, 0.5f, 1.f, 0.85f, 0.05f, 0.1f, {{V_DECAY, 0.2f}, {V_BDECAY, 0.25f}, kEnd}},
			{S_GLITCH, B_STEPS, 1, 0.5f, 1.f, 0.51f, 0.2f, 0.1f, {kEnd}},
			{S_BELL, B_STEPS, 1, 0.5f, 1.f, 0.51f, 0.2f, 0.2f, {{V_DECAY, 0.3f}, {V_BDECAY, 0.35f}, kEnd}},
			{S_DROP, B_STEPS, 1, 0.5f, 1.f, 0.6f, 0.1f, 0.15f, {kEnd}},
			{S_CRICKET, B_STEPS, 2, 0.5f, 1.f, 0.37f, 0.f, 0.05f, {{V_DECAY, 0.06f}, kEnd}},
			{S_BUBBLE, B_STEPS, 0, 0.5f, 1.f, 0.51f, 0.1f, 0.15f, {kEnd}}}},
		{"Min wood", 0.35f, 1.f, {3, 0.5f, 0.15f, 0.45f, 0.1f, 0.3f}, {6, 0.12f, 0.05f, 0.55f, 0.5f, 0.4f}, {
			{S_PLUCK, B_STEPS, -1, 0.5f, 1.f, 0.95f, 0.f, 0.05f, {{V_BODY, 0.6f}, {V_BTYPE, BODY_WOOD}, {V_DECAY, 0.2f}, kEnd}},
			{S_BLOP, B_STEPS, 0, 0.5f, 1.f, 0.85f, 0.05f, 0.1f, {{V_BODY, 0.5f}, {V_BTYPE, BODY_WOOD}, {V_DECAY, 0.15f}, kEnd}},
			{S_PLUCK, B_STEPS, 1, 0.5f, 1.f, 0.77f, 0.1f, 0.1f, {{V_BTYPE, BODY_WOOD}, {V_DECAY, 0.15f}, kEnd}},
			{S_BIP, B_STEPS, 2, 0.5f, 1.f, 0.51f, 0.15f, 0.1f, {{V_DECAY, 0.05f}, kEnd}},
			{S_BLOP, B_STEPS, 1, 0.5f, 1.f, 0.68f, 0.1f, 0.15f, {{V_BODY, 0.4f}, {V_BTYPE, BODY_WOOD}, kEnd}},
			{S_DROP, B_STEPS, 0, 0.5f, 1.f, 0.6f, 0.1f, 0.15f, {{V_BODY, 0.4f}, {V_BTYPE, BODY_WOOD}, kEnd}},
			{S_GLITCH, B_STEPS, 2, 0.5f, 1.f, 0.34f, 0.f, 0.05f, {{V_DECAY, 0.03f}, kEnd}},
			{S_BELL, B_STEPS, 0, 0.5f, 1.f, 0.51f, 0.15f, 0.2f, {{V_BTYPE, BODY_WOOD}, {V_DECAY, 0.35f}, kEnd}}}},
		{"Min glass", 0.35f, 1.f, {2, 0.55f, 0.2f, 0.6f, 0.15f, 0.35f}, {4, 0.18f, 0.05f, 0.7f, 0.6f, 0.45f}, {
			{S_BELL, B_STEPS, 0, 0.5f, 1.f, 0.77f, 0.1f, 0.15f, {{V_BTYPE, BODY_GLASS}, {V_DECAY, 0.2f}, {V_BDECAY, 0.3f}, kEnd}},
			{S_BIP, B_STEPS, 2, 0.5f, 1.f, 0.6f, 0.15f, 0.1f, {{V_DECAY, 0.06f}, kEnd}},
			{S_BLOP, B_STEPS, 0, 0.5f, 1.f, 0.85f, 0.05f, 0.1f, {{V_DECAY, 0.15f}, kEnd}},
			{S_DROP, B_STEPS, 2, 0.5f, 1.f, 0.51f, 0.15f, 0.15f, {{V_BODY, 0.4f}, {V_BTYPE, BODY_GLASS}, kEnd}},
			{S_PLUCK, B_STEPS, 1, 0.5f, 1.f, 0.68f, 0.1f, 0.1f, {{V_BTYPE, BODY_METAL}, {V_DECAY, 0.18f}, kEnd}},
			{S_GLITCH, B_STEPS, 1, 0.5f, 1.f, 0.43f, 0.2f, 0.05f, {kEnd}},
			{S_CRICKET, B_STEPS, 3, 0.5f, 1.f, 0.34f, 0.f, 0.05f, {{V_DECAY, 0.05f}, kEnd}},
			{S_BUBBLE, B_STEPS, 1, 0.5f, 1.f, 0.51f, 0.1f, 0.15f, {kEnd}}}},
	};
	return kRecipes[i < 0 ? 0 : (i >= kFactoryClimates ? kFactoryClimates - 1 : i)];
}

/// (FINAL) The stages of a minimal climate (index kMinimalFirst on), voice
/// by voice: one character a stage, '.' a rest, '0'..'9' a note on that
/// degree (velocity 100), 'a'..'j' a soft one (velocity 55) on degree 0..9;
/// the length of the text is the voice's Length. Every stage at 100 %, one
/// unit, no ratchet. Null for the climates of before.
inline const char* minimalPattern(int i, int v) {
	static const char* const kPatterns[kFactoryClimates - kMinimalFirst][kVoices] = {
		{"..0...0...0...0.", "4..2..4...2..4..", "...0.....2.....0", "......0.......c.", "0.......................2.......", "....0.......0...",
		 "a.a.a.a.a.a.a.a.", "..............0."},
		{"0.....0...0.....", "..2...2...2...2.", "...4..4....4..2.", ".......0.......0", "0...........2...", "......0.........0...",
		 "..a...a...a...a.", "0..............................."},
		{"0..0..0.0..0..0.", "..4.....2..4....", "....0.......0...", ".......2.......4", "0.....0.....0.....", "...........a....",
		 "a.a.a.a.a.a.a.a.", "...............0"},
	};
	if (i < kMinimalFirst || i >= kFactoryClimates || v < 0 || v >= kVoices)
		return nullptr;
	return kPatterns[i - kMinimalFirst][v];
}
/// A written pattern (minimalPattern) into a sequence; its length.
inline int writePattern(Sequence& s, const char* p) {
	int n = 0;
	for (int i = 0; i < kStagesMax; i++) {
		Stage& st = s.st[i];
		st = Stage();
		char c = p && p[n] ? p[n] : 0;
		if (!c) {
			st.on = false;
			continue;
		}
		n++;
		if (c >= '0' && c <= '9')
			st.degree = static_cast<int8_t>(c - '0');
		else if (c >= 'a' && c <= 'j') {
			st.degree = static_cast<int8_t>(c - 'a');
			st.vel = 55;
		}
		else {
			st.on = false;
			continue;
		}
		st.vel = c >= 'a' ? st.vel : 100;
	}
	return n < 1 ? 1 : n;
}

/// (crash test, 17/11) The level of each factory climate (its trim, dB): +5 dB
/// for all (ROSEE did not cut through the rack: -28.7 LUFS median at the
/// factory weather), then the loudest brought back into a band of +-3 dB
/// around the median (measured at each one's own weather: 10.4 dB from Morning
/// dew to Tropical, 5.4 after).
constexpr float kClimateTrimDb[kFactoryClimates] = {5.f, 5.f, 1.8f, 4.4f, 5.f, 0.f, 5.f, 0.f, 5.f, 5.f, 5.f};
inline float climateTrim(int i) { return i >= 0 && i < kFactoryClimates ? std::pow(10.f, kClimateTrimDb[i] / 20.f) : 1.f; }
/// The factory climate a name is, -1 = none.
inline int factoryNamed(const char* name) {
	for (int i = 0; i < kFactoryClimates; i++)
		if (std::strncmp(name, climateRecipe(i).name, 15) == 0)
			return i;
	return -1;
}

/// (lot0712) Morning dew's ENERGY on a new ROSEE: 0.3 (its recipe's 0.15 was
/// almost silent: the first climate of Browse). A patch of before keeps 0.15
/// (R2::dewWarm, the patch's " Z" version 6).
constexpr float kDewWarmWeather = 0.3f;
/// The weather of factory climate `i` (`warm`: a new ROSEE's Morning dew).
inline float factoryWeather(int i, bool warm) {
	return warm && i == 0 ? kDewWarmWeather : climateRecipe(i).weather;
}
/// Factory climate `i` (0..7). (lot0712) `warm`: as a new ROSEE has it (factoryWeather).
inline void factoryClimate(int i, Climate& c, bool warm = false) {
	const ClimateRecipe& r = climateRecipe(i);
	std::snprintf(c.name, sizeof(c.name), "%s", r.name);
	c.trim = climateTrim(i);
	c.drawn = 0;
	for (int g = 0; g < G_COUNT; g++)
		c.g[g] = kGlobalParams[g].def;
	c.g[G_WEATHER] = factoryWeather(i, warm);
	c.g[G_GRID] = r.grid;
	for (int e = 0; e < 6; e++) {
		c.g[G_ECHO_ZONE + e] = r.echo[e];
		c.g[G_VERB_PROGRAM + e] = r.verb[e];
	}
	static const float kPan[kVoices] = {-0.55f, 0.5f, -0.3f, 0.3f, -0.7f, 0.65f, -0.1f, 0.15f};
	for (int v = 0; v < kVoices; v++) {
		const VoiceRecipe& vr = r.voice[v];
		float* k = c.v[v];
		for (int p = 0; p < VP_COUNT; p++)
			k[p] = kVoiceParams[p].def;
		loadSound(vr.sound, k);
		k[V_BRAIN] = static_cast<float>(vr.brain);
		k[V_OCTAVE] = static_cast<float>(vr.octave);
		k[V_DENSITY] = vr.density;
		k[V_GRID] = vr.grid;
		k[V_LEVEL] = vr.level;
		k[V_ECHO] = vr.echo;
		k[V_SPACE] = vr.space;
		k[V_PAN] = kPan[v];
		for (const Set& x : vr.extra) {
			if (x.p < 0)
				break;
			k[x.p] = x.v;
		}
		c.sound[v] = static_cast<int8_t>(vr.sound);
		c.seed[v] = 1000u * static_cast<uint32_t>(i + 1) + static_cast<uint32_t>(v) * 77u + 13u;
		writeSequence(c.seq[v], c.seed[v], vr.density);
		// (FINAL) A minimal climate: its stages as written, short gates.
		if (const char* p = minimalPattern(i, v)) {
			k[V_SLEN] = static_cast<float>(writePattern(c.seq[v], p));
			k[V_SGATE] = 0.35f;
			k[V_SSPREAD] = 0.f;
		}
	}
}

}  // namespace rosee
