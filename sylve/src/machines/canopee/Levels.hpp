#pragma once
// CANOPÉE — (crash test, 17/11) the level of every factory sound and of the own
// sounds, as a trim (LayerSettings::trim, the one GEN's DRAW writes).
//
// From the triad held 3 s at velocity 100 in 1 SON (tools/crash_melodie_canopee.cpp,
// part "table"), the machine's -5 dB in: a sound more than 3 dB from -22 dB RMS
// is brought to the edge of that band (-12 to +9 dB at most; a boost never takes
// its peak over 3.4 V, so a pluck or a rolling bass stays where its crests allow).
// Before: 28.8 dB from the quietest to the loudest (DeepBass to HOLOWLOG). The
// sounds that sit in the band are untouched; the timbre of none is changed.
//
// Tenths of dB, in each instrument's own Browse order (Library.hpp, kFactoryTags).
// An engine added later (not in the table) plays at its own level.
// (fusion, 18/11) The engines of SONS2, SONS3, SONS4 measured the same way
// (tools/crash_melodie_canopee.cpp table, -22 dB RMS +-3, a boost's peak at
// most 3.4 V) and added: TINE .. MALLET.
#include "Hosts.hpp"

#include <cmath>
#include <cstring>

namespace canopee {

inline float trimOfDb10(int d) { return d == 0 ? 1.f : std::pow(10.f, static_cast<float>(d) / 200.f); }

constexpr int kLevelEngines = 35;  // the engines measured (E_JUNO .. E_ONDE; (lot 1412) 34 before; (lot 0812B) 24 before, (fusion) 13)
static_assert(kLevelEngines <= E_COUNT, "CANOPEE: a level row for an engine that does not exist");
constexpr int kLevelMax = 32;
constexpr int16_t kFactoryTrimDb10[kLevelEngines][kLevelMax] = {
	{7, -7, 0, 16, -25, 0, 0, 80, 55, 0, 0, 0, -22, 18, 90, 0},  // Juno-106
	{-42, -94, -31, 0, 0, 0, 8, 0, 0, 0, 37},  // Prophet-5
	{65, 71, 0, 25, 16, 0, 28, 20, 0, 0, 32},  // Jupiter-8
	{28, 0, 0, 0, 0, 0, 3, -23, 0, -35, -72, 0},  // PPG Wave 2.2
	{112, 76, 56, 0, 0, 11, 0, 0, 0, 9, 0, 0},  // DX7
	{7, 0, 0, 20, 0, 30, 38, 17, 0, 0, 3, 0, 6, 0, 49, 51, 0, 0, 0, 35, 0, 0, 46, 0, 0, 0, -14, 0, 3, 0, 0, 0},  // Polysix ((lot 0812B couleur) C1-D8 new; were 9, 0, 0, 0, 0, 23, 30, 17, 0, 0, 0, 0, 6, 0, 27, 23)
	{39, 83, 61, 54, 7, 6},  // Solina (lot 0812B: was empty)
	{0, 0, 0, -44, -47, 0, -13, 0, -7, 0, 8},  // Virus B
	{0, 0, -14, 0, 0, 0, 13, 0, 6, -30, -8},  // JP-8000
	{26, 39, 55, -19, -28, 0, 4, 5, 6, 20, -7},  // CZ-101
	{0, 0, 0, 0, 11, 0, 14, 69, 78, -11, 42, 0},  // PS-3100
	{-9, -7, 0, 0, -5, 8, 12, 39, 0, 32, 41, 0},  // Mono/Poly
	{43, 38, 34, 0, 60, 0, 6, 34, 10, 0, 0, 14},  // Nord Lead 2
	// (fusion, 18/11) CANOPEE's own engines.
	{25, 11, 65, 21, 3, 20, 44, 24},  // Tine EP
	{37, 58, 90, 36, 62, 43},  // Reed EP
	{12, 90, 5, 15, 11, 12, 2, 34},  // Tonewheel Organ
	{0, 0, 9, 0, 0, 0},  // Choir
	{16, 34, 0, 43, 10, 44, 3, 0},  // Chiptune
	{52, 63, 65, 35, 52, 51},  // Hoover
	{33, 27, 90, 6, 0, 0, 0, 0},  // Bowed Strings
	{20, 27, 16, 0, 17, 0, 20},  // Winds
	{0, 0, 31, 0, 0, 0, 0, 0},  // Piano
	{14, 0, 0, 0, 0, 20, 0, 3, 38, 0, 3, 0},  // Plucked Strings
	{0, 42, 0, 0, 0, 0, 0, 0, 0, 0, 0},  // Mallets
	// (lot 0812B, niveaux) The ten engines out of the table (they played at their own
	// level, 4 to 11 dB under the others), measured the catalogue's way
	// (tools/lot0812b_niveaux.cpp: 1 SON, A2 a bass, A4 a lead, A3 C4 E4 the rest, LUFS):
	// brought to +-2 LU of the median of their role in the 24 engines above (bass
	// -23.7, lead and chords -22.1), a boost at most 12 dB, its peak at most 6 V.
	{0, 0, 0, 53, 39, 37, 40, 0, 59, 0},  // Drones
	{26, 15, 21, 15, 46, 97, 16, 29},  // Vector
	{23, 15, 17, 93, 93, 67, 1, 22},  // Additive
	{42, 25, 29, 2, 43, 21, 40, 68},  // Poly SEM
	{33, 24, 12, 93, 21, 93, 37, 52},  // CS-80
	{18, 58, 84, 51, 35, 23, 16, 78},  // Grains (POLLEN)
	{77, 0, 35, 19, 55, 48, 12, 0},  // VP-330 (SOURCE)
	{86, 80, 59, 41, 94, 120, 83, 20},  // Speak (SOURCE)
	{38, 63, 76, 66, 73, 43},  // Harmonizer (SOURCE)
	{0, 0, 40, 42, 64, 99, 0, 0},  // Terrain
	{0, 0, 0, 0, 0, 0, 0, 0},  // (lot 1412) Onde: its own levels set in its sounds (-22 dB, tests/test_lot1412_onde_canopee.cpp)
};
// (lot 0812B, niveaux) The 25 rolling basses ("Roll..." on 10 engines) spread 19
// dB (-35.8 .. -16.5 LUFS, A2 alone): brought into -25.7 .. -21.7 (the basses'
// median +-2 LU), from the trim they had. A sound saved with the trim of before
// (exactly) gets the new one (Canopee::retrofitTrim), as the own sounds did.
struct TrimMove {
	int8_t engine, index;
	int16_t before, now;  // tenths of dB
};
constexpr int kTrimMoves = 15;
constexpr TrimMove kTrimMoves0812B[kTrimMoves] = {
	{1, 0, 0, -42},
	{1, 1, -43, -94},
	{4, 0, 11, 112},
	{4, 1, 23, 76},
	{4, 2, 20, 56},
	{8, 8, 14, 6},
	{8, 9, 23, -30},
	{9, 0, 0, 26},
	{9, 1, 9, 39},
	{9, 2, 21, 55},
	{10, 7, 0, 69},
	{10, 8, 0, 78},
	{11, 0, 0, -9},
	{11, 1, 0, -7},
	{12, 0, 34, 43},
};
/// (lot 0812B) Factory sound `index` of `engine` saved with its trim of before
/// lot 0812B: that trim (0 = it did not move).
inline float factoryTrimBefore(int engine, int index) {
	for (const TrimMove& m : kTrimMoves0812B)
		if (m.engine == engine && m.index == index)
			return trimOfDb10(m.before);
	return 0.f;
}
/// The own sounds (Patches.hpp, in their order), by name.
constexpr int kOwnLevels = 14;
constexpr const char* kOwnLevelNames[kOwnLevels] = {"Canopy", "Forest Dawn", "Mist Choir", "Spore Pluck", "Moss Bells", "Psy Lead", "Root and Crown", "Velvet Strings", "Glass Drift", "Deep Drone", "Hollow to Brass", "Insect Night", "Sync Morph", "Juno Breath"};
// (FIX2) Played as music (the chords Am F C G by hand, 8 s, LUFS: the sortie
// measure, tools/reana_sortie.cpp solo) the own sounds spread 11.8 dB (Spore
// Pluck -27.9, Glass Drift -16.1); brought into about -24.3..-18.5: Spore Pluck
// +4.4, Root and Crown +1.9, Glass Drift -2.4, Deep Drone -0.8, Sync Morph -1 dB
// (Moss Bells stays: its ninth at velocity 127 would pass 8 V). kOwnTrimDb10Before:
// the trims a patch saved before carries (Canopee::retrofitTrim moves them).
constexpr int16_t kOwnTrimDb10[kOwnLevels] = {0, 0, 54, 61, 33, 0, 19, 45, 18, 70, 62, 86, -10, 0};
constexpr int16_t kOwnTrimDb10Before[kOwnLevels] = {0, 0, 54, 17, 33, 0, 0, 45, 42, 78, 62, 86, 0, 0};

/// (corr melodie, M21) The trim the match of a sound chosen by the hand (Browse) ends on,
/// tenths of dB, by factory sound: where it starts, so the first strike is at its level.
/// Measured: tools/corr_melodie_canopee.cpp hand <engine> (a chord every 0.5 s, 3 s).
/// kHandUnknown: not measured (the match starts from the factory trim, as before); the
/// cells after the last sound are 0 (a sound that does not exist).
constexpr int16_t kHandUnknown = -32768;
constexpr int kHandEngines = 3;
constexpr int kHandEngine[kHandEngines] = {4, 5, 34};  // DX7, Polysix, (corr2 melodie, M10) ONDE
constexpr int16_t kHandTrimDb10[kHandEngines][kLevelMax] = {
	{78, 45, 26, 20, -18, 70, 135, -21, -13, 65, 6, -6},  // DX7 (12 sounds): ROLLBAS1 .. SAW LEAD
	{50, 14, 15, 22, 10, 77, 64, 125, 8, 20, 13, 6, 36, 41, 111, 39, 47, 30, 25, 34, 54, 14, 53, 57, 13, 27, 43, -11, 38, 20, 37, 55},  // Polysix (32 sounds): A1 .. D8
	{40, 68, 95, 100, 113, 41, 59, 98},  // (corr2 melodie, M10) ONDE (8 sounds): Super Saw .. Growl Bass
};
inline int handRow(int engine) {
	for (int i = 0; i < kHandEngines; i++)
		if (kHandEngine[i] == engine)
			return i;
	return -1;
}
inline bool handTrimKnown(int engine, int index) {
	const int r = handRow(engine);
	return r >= 0 && index >= 0 && index < kLevelMax && kHandTrimDb10[r][index] != kHandUnknown;
}
inline int handTrimDb10(int engine, int index) { return kHandTrimDb10[handRow(engine)][index]; }

/// (lot 26) The trim an instrument of the Engine list chosen by the hand starts from, tenths of dB, in the
/// order of the list: where its first strike is as loud as the ones after, once its match has heard it (strikes
/// of A minor at velocity 100, build/tmp/b26 hand; then fitted in the application, a key held a second counting
/// twice as much as short chords). It started from the trim of the one before (GRUNGE came 23 dB loud).
constexpr int16_t kStartTrimDb10[] = {
	28, -12, 55, 10, -11, 47, 125, -16, 36, -17,  // Juno-106, Prophet5, Jupiter8, PPG Wave, DX7, Polysix, Solina, Virus B, JP-8000, CZ-101
	26, 28, -32, 55, 44, 74, 38, 29, 99, 80,  // PS-3100, MonoPoly, NordLd 2, Tine EP, Wurli EP, Organ, Choir, Chiptune, Hoover, Bowed
	84, -5, 41, -6, 35, 81, 72, 80, 54, 32,  // Winds, Piano, Pluck, Mallet, Drones, Vector, Additive, Poly SEM, CS-80, Grains
	115, 71, 85, 35, 63, 60, 83, 27, 56, 29,  // VP-330, Speak, Harmo, Terrain, Onde, TX81Z, Farfisa, FORMANT, Scanned, LINEAR
	48, 51, 57, 39, 61, 39, 85, 47, 57, 62,  // FM DAC, CROSS PW, NOVA, ONDIO, VAL TONE, ADD 8BIT, VOX HUM, ENSEMBLE, STYLO, OPTI
	84, 26, 68, 16, 64, 56, -2, 22, 32, 39,  // HOUSE, HYBRID, MEMORY, WAVE SEQ, TRIDENT, OMNI, TRACKER, RASP, BUZZER, WAVE RAM
	-6, -7, 15, 30, 75, 60, 10, 25, 65, 50,  // 1 BIT, GENDY, CHAIN, DUDUK, SHAKU, BANSURI, NEY, ZURNA, ERHU, SITAR
	-20, -2, -1, -11, 35, 6, -21, 29, 23, -31,  // OUD, KOTO, BANJO, KORA, GUZHENG, PIPA, SHAMISEN, SANTUR, BOUZOUKI, MANDOLIN
	11, 124, 45,  // SAZ, GRUNGE, PARTIALS
};
/// (lot 26) The instruments that swell (by their name in the list): matched on strikes, they stood 4 to 9 dB
/// over the others once held. Their start is between the two and the match brings it up 1 dB at most.
// The opening Prophet saw needs the same ceiling on held keys as on short ones.
constexpr const char* kSwells[] = {"DUDUK", "SHAKU", "OUD", "ERHU", "BANSURI", "VP-330", "NEY", "Prophet5"};
constexpr float kSwellRoof = 1.12f;
inline bool swells(const char* label) {
	for (const char* s : kSwells)
		if (!std::strcmp(s, label))
			return true;
	return false;
}

/// The trim of factory sound `index` of `engine` (1: none).
inline float factoryTrim(int engine, int index) {
	if (engine < 0 || engine >= kLevelEngines || engine >= E_COUNT || index < 0 || index >= kLevelMax)
		return 1.f;
	return trimOfDb10(kFactoryTrimDb10[engine][index]);
}
/// The trim of the own sound named `name`, 0 = not one of them.
inline float ownTrim(const char* name) {
	for (int i = 0; i < kOwnLevels; i++)
		if (std::strncmp(name, kOwnLevelNames[i], 23) == 0)
			return trimOfDb10(kOwnTrimDb10[i]);
	return 0.f;
}
/// (FIX2) The trim an own sound saved before FIX2 carries (0 = not one of them).
inline float ownTrimBefore(const char* name) {
	for (int i = 0; i < kOwnLevels; i++)
		if (std::strncmp(name, kOwnLevelNames[i], 23) == 0)
			return trimOfDb10(kOwnTrimDb10Before[i]);
	return 0.f;
}

}  // namespace canopee
