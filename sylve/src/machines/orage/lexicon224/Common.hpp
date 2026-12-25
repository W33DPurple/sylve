// Reverb224: what the whole engine shares. No <rack.hpp> here.
//
// Sources, named in the comments by these tags:
//   [SM]  Lexicon 224 Service Manual, 1980 (ref/Lexicon_224_Service_Manual.pdf):
//         theory of operation of the audio input / output boards, the
//         floating point converter, the data memory.
//   [OM]  Model 224 Owner's Manual (ref/Lexicon_224_Owners_Manual_part1..3.pdf):
//         the remote control panel (fig. 2.1), operating systems list (3.3),
//         program descriptions (3.4 ...), Mode Enhancement, Decay Optimization.
//   [FW]  What the reflexion-224 project read in the firmware of the 224
//         (ref/reflexion224/): the tables the display shows for each slider
//         position, the factory presets, the panel logic of v4.3 / v4.4, the
//         arithmetic of the processor, and the annotated microcode of the
//         224XL Concert Hall. A secondary source, but read from the ROMs.
//   [UA]  Universal Audio's manual of its v4.4 model
//         (ref/UAD_guide_v5.9_chapter26_Lexicon224.txt): program list of v4.4,
//         default values (table 16), pre-delay ranges (table 14).
//   [DA]  J. Dattorro, "Effect Design, Part 1", JAES 1997 (ref/dattorro_part1.pdf):
//         the plate "in the style of Griesinger", its topology and lengths.
//   [E]   An estimate of mine: nothing published gives the value.
//
// What is NOT published: the delay offsets and the wiring of each program of
// the 224. They exist only in its ROMs. The networks in Network.hpp are
// therefore built by me in Griesinger's manner (see there), not copied.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace lex224 {

constexpr float kPi = 3.14159265358979323846f;

/** The machine samples at 20 kHz [SM, audio input board: "sampled at 20kHz"]. */
constexpr float kMachineRate = 20000.f;
/** 16 dynamic RAMs behind a 14 bit address: 16384 words, 0.82 s [SM, data memory card]. */
constexpr int kMemoryWords = 16384;
/** 5 V peak "will just cause limit or full scale of the floating point ADC" [SM]. */
constexpr float kFullScaleVolts = 5.f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

inline int clampi(int x, int lo, int hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

// ---------------------------------------------------------------------------
// The tables of the firmware [FW, catalog of v4.3 / v4.4]
// ---------------------------------------------------------------------------

/** Reverb time shown for BASS and MID, by the pot reading >> 3 (1 to 31). */
static const float kTimeTable[32] = {0.6f, 0.6f, 0.8f, 0.9f, 1.1f, 1.2f, 1.3f, 1.4f, 1.5f, 1.7f, 1.8f,
	2.0f, 2.2f, 2.4f, 2.6f, 2.8f, 3.0f, 3.4f, 3.8f, 4.2f, 4.6f, 5.2f, 5.7f, 6.5f, 7.5f, 8.5f, 10.f, 12.f,
	16.f, 22.f, 35.f, 70.f};

/** Frequency shown for CROSSOVER and TREBLE DECAY, in Hz, same index. */
static const float kFreqTable[32] = {100.f, 100.f, 200.f, 300.f, 420.f, 540.f, 660.f, 780.f, 920.f, 1000.f,
	1200.f, 1300.f, 1500.f, 1700.f, 1830.f, 2000.f, 2200.f, 2400.f, 2600.f, 2800.f, 3100.f, 3400.f, 3700.f,
	4000.f, 4400.f, 4800.f, 5300.f, 5900.f, 6600.f, 7500.f, 8800.f, 10900.f};

/** The seven stored parameters of a setup, in the order of the pots. */
enum Slot { BASS, MID, CROSSOVER, TREBLE, DEPTH, PREDELAY, DIFFUSION, SLOTS };

/** How the firmware turns a pot reading (0 to 255) into a stored value [FW]:
BASS, MID, CROSSOVER, TREBLE: pot >> 3, 0 counting as 1; DEPTH: pot * 72 / 256;
DIFFUSION: pot / 4, 1 to 63. PRE-DELAY depends on the program: see Program. */
inline int quantiseSlot(int slot, int pot) {
	pot = clampi(pot, 0, 255);
	switch (slot) {
		case DEPTH: return pot * 72 / 256;
		case DIFFUSION: return clampi(pot / 4, 1, 63);
		default: return std::max(1, pot >> 3);
	}
}

// ---------------------------------------------------------------------------
// Programs
// ---------------------------------------------------------------------------

enum ProgramId {
	SMALL_HALL_B,
	VOCAL_PLATE,
	LARGE_HALL_B,
	CHAMBER,
	PERCUSSION_PLATE,
	SMALL_HALL_A,
	ROOM_A,
	CONSTANT_PLATE,
	PROGRAMS
};

struct Program {
	const char* name;
	// --- documented -------------------------------------------------------
	bool monoIn;          // the two inputs are averaged [OM chamber; UA constant density]
	bool diffusionFixed;  // DIFFUSION does nothing [UA: chamber]
	bool hasDecayOpt;     // [UA: not in the constant density plate]
	bool rearIsFront;     // D = A and B = C [UA: plates, constant density plate]
	int preMin, preMax;   // pre-delay shown, ms [OM, FW, UA table 14]
	int prePotDiv;        // pot counts per ms: 2 in the plates [FW], else 1
	// Factory setup: BASS, MID, CROSSOVER, TREBLE (table index), DEPTH,
	// PRE-DELAY (ms), DIFFUSION [FW raw presets for 1-6; UA table 16 for 7-8].
	uint8_t preset[SLOTS];
	uint8_t enhance, pitch, decayOpt;  // [UA table 16; OM: 2, and 5 for the halls]
	// --- estimated: the network (see Network.hpp) ----------------------------
	int diffusers;        // input all-pass cells per channel
	int diffLen[2][4];    // their lengths, samples at 20 kHz
	float diffScale[4];   // their coefficient, relative to the DIFFUSION one
	int ap1[2], d1[2], ap2[2], d2[2];  // the two halves of the loop
	float gAp1, gAp2;     // coefficients of the all-passes in the loop
	int excursion;        // peak travel of the moving taps, samples
	int early[2];         // delay of the pre-echo taps of A and C, samples
	float earlyGain;
	float wetGain;
	bool trebleOnInput;   // TREBLE DECAY also filters what enters the loop
	bool trebleBothSegments;
};

/** Software version 4.4, the last one: eight reverberation programs [UA].
Its ninth program, Chorus A, is not a reverberator and is not built here. */
static const Program kPrograms[PROGRAMS] = {
	// 1. SMALL CONCERT HALL - B. "Hall-like, uneven for 200 ms; moderate
	// diffusion, some clicking on an impulse" [OM]. TREBLE DECAY "affects the
	// early sound too" [OM]: hence trebleOnInput.
	{"Small Concert Hall B", false, false, true, false, 24, 152, 1, {16, 11, 5, 24, 23, 24, 21}, 2, 1, 5,
		2, {{71, 107, 0, 0}, {61, 131, 0, 0}}, {1.f, 0.833f, 0.f, 0.f},
		{331, 373}, {1277, 1187}, {547, 499}, {907, 1009}, 13.f / 32.f, 13.f / 32.f, 12, {340, 200}, 0.9f, 0.72f, true, true},
	// 2. VOCAL PLATE: the plate of [DA], its lengths scaled to fit the memory.
	{"Vocal Plate", false, false, true, true, 0, 107, 2, {12, 12, 9, 31, 0, 0, 4}, 2, 1, 5,
		4, {{71, 53, 191, 139}, {73, 59, 197, 137}}, {1.f, 1.f, 0.833f, 0.833f},
		{337, 457}, {2243, 2129}, {907, 1339}, {1873, 1597}, 22.f / 32.f, 16.f / 32.f, 8, {1, 1}, 0.45f, 0.70f, false, true},
	// 3. LARGE CONCERT HALL - B: "very low diffusion, clicking on transients;
	// very low coloration" [OM]. The same algorithm as program 1 [UA], longer.
	{"Large Concert Hall B", false, false, true, false, 24, 152, 1, {17, 14, 5, 23, 21, 24, 1}, 2, 1, 5,
		2, {{113, 163, 0, 0}, {97, 211, 0, 0}}, {1.f, 0.833f, 0.f, 0.f},
		{523, 601}, {2063, 1913}, {877, 797}, {1447, 1609}, 13.f / 32.f, 13.f / 32.f, 14, {340, 200}, 0.9f, 0.78f, true, true},
	// 4. ACOUSTIC CHAMBER: "gradual, flat for 150 ms, then decays; moderate
	// diffusion"; averages the two inputs to mono [OM]. DIFFUSION is preset [UA].
	{"Acoustic Chamber", true, true, true, false, 25, 255, 1, {15, 12, 9, 28, 0, 25, 1}, 2, 1, 5,
		4, {{43, 67, 89, 113}, {47, 61, 97, 109}}, {1.f, 1.f, 1.f, 1.f},
		{211, 251}, {743, 691}, {353, 317}, {587, 641}, 16.f / 32.f, 16.f / 32.f, 8, {60, 100}, 0.5f, 0.52f, false, true},
	// 5. PERCUSSION PLATE - A: the algorithm of program 2, more diffusion [UA].
	{"Percussion Plate A", false, false, true, true, 0, 107, 2, {12, 12, 9, 31, 0, 0, 37}, 2, 1, 5,
		4, {{71, 53, 191, 139}, {73, 59, 197, 137}}, {1.f, 1.f, 0.833f, 0.833f},
		{337, 457}, {2243, 2129}, {907, 1339}, {1873, 1597}, 22.f / 32.f, 16.f / 32.f, 8, {1, 1}, 0.45f, 0.70f, false, true},
	// 6. SMALL CONCERT HALL - A: as program 1, but TREBLE DECAY "affected the
	// sound only after the first 300 ms" [OM], "brighter, more gentle" [UA].
	{"Small Concert Hall A", false, false, true, false, 24, 152, 1, {16, 11, 5, 28, 23, 24, 28}, 2, 1, 5,
		2, {{71, 107, 0, 0}, {61, 131, 0, 0}}, {1.f, 0.833f, 0.f, 0.f},
		{331, 373}, {1277, 1187}, {547, 499}, {907, 1009}, 13.f / 32.f, 13.f / 32.f, 12, {340, 200}, 0.9f, 0.62f, false, false},
	// 7. ROOM A (v4.4): "moderate to high initial density, low to moderate
	// coloration, an especially wide output" [UA].
	{"Room A", false, false, true, false, 24, 265, 1, {10, 10, 5, 24, 23, 24, 24}, 2, 2, 5,
		3, {{37, 59, 83, 0}, {41, 53, 89, 0}}, {1.f, 1.f, 0.833f, 0.f},
		{149, 173}, {557, 509}, {239, 211}, {431, 479}, 18.f / 32.f, 14.f / 32.f, 6, {120, 80}, 0.7f, 0.62f, true, true},
	// 8. CONSTANT DENSITY PLATE A (v4.4): "high initial density; the density
	// does not increase over time" [UA]: no all-pass in the loop, so the loop
	// only repeats what the input diffusers made. Mono input, no Decay
	// Optimization [UA].
	{"Constant Density Plate A", true, false, false, true, 5, 185, 1, {10, 10, 5, 31, 23, 5, 37}, 7, 1, 5,
		4, {{89, 131, 211, 307}, {97, 127, 223, 293}}, {1.f, 1.f, 1.f, 0.833f},
		{199, 241}, {1601, 1487}, {283, 337}, {1373, 1523}, 0.f, 0.f, 8, {1, 1}, 0.45f, 0.68f, false, true},
};

/** A pot reading to the pre-delay of a program, in ms [FW]. */
inline int predelayOfPot(const Program& p, int pot) {
	return clampi(p.preMin + clampi(pot, 0, 255) / p.prePotDiv, p.preMin, p.preMax);
}

/** Words of delay memory a program uses, its longest pre-delay included. The
machine has kMemoryWords; the tests check that every program fits. */
inline int memoryWords(const Program& p) {
	int n = 0;
	for (int h = 0; h < 2; h++) {
		for (int i = 0; i < p.diffusers; i++)
			n += p.diffLen[h][i];
		n += p.ap1[h] + p.excursion + p.d1[h] + p.ap2[h] + p.d2[h] + p.early[h];
	}
	int pre = (int) std::lround((p.preMax - p.preMin) * 0.001f * kMachineRate);
	return n + pre * (p.monoIn ? 1 : 2);
}

}  // namespace lex224
