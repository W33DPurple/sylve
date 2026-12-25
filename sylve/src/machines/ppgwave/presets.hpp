// The factory presets of the module: sound designs written for it, on the
// wavetables written for it. They are not sounds of the PPG Wave 2.2 (its
// hundred factory programs and its wavetables are ROM content and are not
// reproduced). Each one is a list of the parameters that differ from the
// blank panel.
//
// tools/make_presets.cpp writes them as presets/Wave22/<name>.vcvm, the folder
// Rack lists in the Preset menu of the module (in the order of the file names,
// without their two digits); tests/test_wave22.cpp checks the files against
// this list and plays every one of them.
#pragma once
#include "dsp/Panel.hpp"

#include <vector>

namespace wave22 {

struct PresetValue {
	int id;
	float value;
};

struct PresetDef {
	const char* name;
	std::vector<PresetValue> values;
	std::vector<int> notes;  // MIDI: what the sound is meant for, used by the renders and the tests
};

inline const std::vector<PresetDef>& factoryPresets() {
	static const std::vector<PresetDef> presets = {
		// --- Pads: slow courses through a table ---------------------------------
		// The classic use of the machine: envelope 1 takes four seconds to climb
		// 46 waves of a resonant sweep and comes half the way back; the
		// sub-oscillator follows six waves further, a little out of tune. The
		// filter stays wide: the waves do the opening.
		{"01_Slow Sweep Pad", {
			{P_WAVETABLE, 0.f}, {P_WAVES_OSC, 4.f}, {P_ENV1_WAVES, 46.f},
			{P_A1, 44.f}, {P_D1, 50.f}, {P_S1, 30.f}, {P_R1, 44.f},
			{P_SW, SUB_PARALLEL}, {P_WAVES_SUB, 6.f}, {P_DETU, 2.f},
			{P_A2, 36.f}, {P_D2, 40.f}, {P_S2, 56.f}, {P_R2, 44.f},
			{P_CUTOFF, 46.f}, {P_EMPHASIS, 24.f}, {P_KF, 3.f},
			{P_MO, 1.f}, {P_MOD_WHEEL, 5.f}, {P_LFO_RATE, 36.f}, {P_LFO_DELAY, 32.f},
			{P_BASIS, 63.f}, {P_MASTER, 30.f},
		}, {45, 52, 57, 60}},
		// The LFO walks slowly back and forth over forty waves of far apart
		// harmonics; nothing else moves. Two voices per key, one on each side.
		{"02_Glass Drift Pad", {
			{P_WAVETABLE, 6.f}, {P_WAVES_OSC, 6.f},
			{P_MW, 1.f}, {P_MOD_WHEEL, 40.f}, {P_LFO_RATE, 6.f}, {P_LFO_SHAPE, 0.f},
			{P_SW, SUB_PARALLEL}, {P_WAVES_SUB, 12.f}, {P_DETU, 3.f},
			{P_A2, 40.f}, {P_D2, 30.f}, {P_S2, 63.f}, {P_R2, 46.f},
			{P_CUTOFF, 50.f}, {P_KF, 3.f}, {P_KEYB, 1.f},
			{P_BASIS, 63.f}, {P_MASTER, 26.f},
		}, {48, 55, 62}},
		// A sawtooth through a comb that the envelope moves, slowly, and that
		// the keyboard also moves: no two notes of a chord sit on the same wave.
		{"03_Phaser Strings Pad", {
			{P_WAVETABLE, 10.f}, {P_WAVES_OSC, 8.f}, {P_ENV1_WAVES, 30.f}, {P_KW, 2.f},
			{P_A1, 52.f}, {P_D1, 52.f}, {P_S1, 40.f}, {P_R1, 48.f},
			{P_SW, SUB_PARALLEL}, {P_WAVES_SUB, 9.f}, {P_DETU, 2.f},
			{P_A2, 32.f}, {P_D2, 44.f}, {P_S2, 58.f}, {P_R2, 46.f},
			{P_CUTOFF, 44.f}, {P_ENV1_VCF, 16.f}, {P_KF, 3.f},
			{P_BASIS, 63.f}, {P_MASTER, 27.f},
		}, {43, 50, 55, 59}},
		// The oscillator stays on a soft formant; envelope 3 takes the
		// sub-oscillator through the brighter ones and brings it back.
		{"04_Choir Mist Pad", {
			{P_WAVETABLE, 4.f}, {P_WAVES_OSC, 10.f}, {P_ENV1_WAVES, 14.f},
			{P_A1, 48.f}, {P_D1, 48.f}, {P_S1, 32.f}, {P_R1, 44.f},
			{P_SW, SUB_ENV3}, {P_WAVES_SUB, 4.f}, {P_ATTACK3, 48.f}, {P_DECAY3, 52.f}, {P_ENV3_ATT, 56.f}, {P_DETU, 1.f},
			{P_A2, 38.f}, {P_D2, 40.f}, {P_S2, 60.f}, {P_R2, 48.f},
			{P_CUTOFF, 48.f}, {P_EMPHASIS, 22.f}, {P_KF, 3.f},
			{P_MO, 1.f}, {P_MS, 1.f}, {P_MOD_WHEEL, 4.f}, {P_LFO_RATE, 38.f}, {P_LFO_DELAY, 36.f},
			{P_BASIS, 63.f}, {P_MASTER, 30.f},
		}, {48, 52, 55, 60}},
		// --- Bell, voice, organ, lead ---------------------------------------------
		// The whole strike of the bell table at the attack, its hum and prime
		// alone a second later; the sub-oscillator an octave above on one fixed
		// wave. The velocity sets the loudness.
		{"05_Glass Bell", {
			{P_WAVETABLE, 5.f}, {P_WAVES_OSC, 0.f}, {P_ENV1_WAVES, 59.f},
			{P_A1, 0.f}, {P_D1, 36.f}, {P_S1, 0.f}, {P_R1, 36.f},
			{P_SW, SUB_FIXED}, {P_WAVES_SUB, 24.f}, {P_DETU, 6.f},
			{P_A2, 0.f}, {P_D2, 44.f}, {P_S2, 0.f}, {P_R2, 40.f},
			{P_CUTOFF, 52.f}, {P_ENV1_VCF, 20.f}, {P_KF, 3.f}, {P_VL, 1.f},
			{P_BASIS, 63.f}, {P_MASTER, 32.f},
		}, {72, 79, 84}},
		// Five vowels spread over the keyboard, and a slow LFO that pushes each
		// note towards the next one.
		{"06_Vocal Texture", {
			{P_WAVETABLE, 3.f}, {P_WAVES_OSC, 0.f}, {P_KW, 3.f},
			{P_MW, 1.f}, {P_MOD_WHEEL, 22.f}, {P_LFO_RATE, 12.f}, {P_LFO_SHAPE, 0.f},
			{P_SW, SUB_PARALLEL}, {P_WAVES_SUB, 12.f}, {P_DETU, 1.f},
			{P_A2, 24.f}, {P_D2, 30.f}, {P_S2, 60.f}, {P_R2, 36.f},
			{P_CUTOFF, 54.f}, {P_EMPHASIS, 28.f}, {P_KF, 3.f},
			{P_BASIS, 63.f}, {P_MASTER, 42.f},
		}, {41, 48, 53, 57}},
		// One registration of the drawbar table and, an octave above, another:
		// no course, no filter, a key click of eight bits.
		{"07_Digital Organ", {
			{P_WAVETABLE, 2.f}, {P_WAVES_OSC, 29.f},
			{P_SW, SUB_FIXED}, {P_WAVES_SUB, 52.f}, {P_DETU, 6.f},
			{P_A2, 0.f}, {P_D2, 0.f}, {P_S2, 63.f}, {P_R2, 6.f},
			{P_CUTOFF, 60.f}, {P_ML, 1.f}, {P_LFO_RATE, 46.f}, {P_LFO_SHAPE, 0.f},
			{P_BASIS, 40.f}, {P_MASTER, 27.f},
		}, {48, 60, 64, 67}},
		// The table of coarse, held sines, the sub-oscillator a fifth above, the
		// filter wide open: what the converter does to high notes is the sound.
		{"08_Harsh Alias Lead", {
			{P_WAVETABLE, 13.f}, {P_WAVES_OSC, 14.f}, {P_ENV1_WAVES, 40.f},
			{P_A1, 0.f}, {P_D1, 30.f}, {P_S1, 24.f}, {P_R1, 20.f},
			{P_SW, SUB_PARALLEL}, {P_WAVES_SUB, 5.f}, {P_DETU, 5.f},
			{P_A2, 0.f}, {P_D2, 20.f}, {P_S2, 56.f}, {P_R2, 12.f},
			{P_CUTOFF, 63.f}, {P_MO, 1.f}, {P_MS, 1.f}, {P_MOD_WHEEL, 8.f}, {P_LFO_RATE, 44.f}, {P_LFO_DELAY, 24.f},
			{P_BI, 1.f}, {P_MASTER, 24.f},
		}, {81, 84, 88, 93}},
		// --- Basses --------------------------------------------------------------
		// The short wave-sweep bass: envelope 1 falls through forty waves of the
		// resonant sweep in a tenth of a second and closes the filter with them.
		// Sub-oscillator off, PHASE RESET on: every note is the same.
		{"09_Rolling Bass 1", {
			{P_WAVETABLE, 0.f}, {P_WAVES_OSC, 3.f}, {P_ENV1_WAVES, 40.f},
			{P_A1, 0.f}, {P_D1, 12.f}, {P_S1, 0.f}, {P_R1, 8.f},
			{P_A2, 0.f}, {P_D2, 16.f}, {P_S2, 20.f}, {P_R2, 4.f},
			{P_CUTOFF, 30.f}, {P_ENV1_VCF, 28.f}, {P_EMPHASIS, 24.f}, {P_KF, 2.f},
			{P_PHASE_RESET, 1.f}, {P_MASTER, 54.f},
		}, {31}},
		// Darker: a few harmonics over a sine that the sub-oscillator doubles,
		// both started together, the filter lower and more resonant.
		{"10_Rolling Bass 2 Dark", {
			{P_WAVETABLE, 12.f}, {P_WAVES_OSC, 18.f}, {P_ENV1_WAVES, 36.f},
			{P_A1, 0.f}, {P_D1, 10.f}, {P_S1, 0.f}, {P_R1, 8.f},
			{P_SW, SUB_FIXED}, {P_WAVES_SUB, 0.f},
			{P_A2, 0.f}, {P_D2, 14.f}, {P_S2, 24.f}, {P_R2, 4.f},
			{P_CUTOFF, 24.f}, {P_ENV1_VCF, 24.f}, {P_EMPHASIS, 36.f}, {P_KF, 2.f},
			{P_PHASE_RESET, 1.f}, {P_MASTER, 52.f},
		}, {30}},
		// Long and hollow: from the sine towards the sawtooth and slowly back,
		// under it a sine of the sub-oscillator that beats against it. The
		// oscillators run free: no two notes start alike.
		{"11_Deep Long Bass", {
			{P_WAVETABLE, 1.f}, {P_WAVES_OSC, 6.f}, {P_ENV1_WAVES, 16.f},
			{P_A1, 8.f}, {P_D1, 46.f}, {P_S1, 8.f}, {P_R1, 34.f},
			{P_SW, SUB_FIXED}, {P_WAVES_SUB, 0.f}, {P_DETU, 1.f},
			{P_A2, 8.f}, {P_D2, 50.f}, {P_S2, 48.f}, {P_R2, 34.f},
			{P_CUTOFF, 26.f}, {P_ENV1_VCF, 12.f}, {P_KF, 2.f},
			{P_MASTER, 36.f},
		}, {36}},
		// --- Strange ---------------------------------------------------------------
		// Spectra drawn by lot: the keyboard chooses where each note starts, a
		// square LFO throws it eleven waves further and back, envelope 3 bends
		// the sub-oscillator down at each attack.
		{"12_Wild Lottery", {
			{P_WAVETABLE, 15.f}, {P_WAVES_OSC, 0.f}, {P_KW, 4.f}, {P_ENV1_WAVES, 10.f},
			{P_A1, 20.f}, {P_D1, 40.f}, {P_S1, 20.f}, {P_R1, 40.f},
			{P_MW, 1.f}, {P_MOD_WHEEL, 11.f}, {P_LFO_RATE, 26.f}, {P_LFO_SHAPE, 60.f},
			{P_SW, SUB_PARALLEL}, {P_WAVES_SUB, 20.f}, {P_DETU, 4.f},
			{P_ES, 1.f}, {P_ATTACK3, 0.f}, {P_DECAY3, 30.f}, {P_ENV3_ATT, 20.f},
			{P_A2, 12.f}, {P_D2, 40.f}, {P_S2, 50.f}, {P_R2, 42.f},
			{P_CUTOFF, 48.f}, {P_EMPHASIS, 32.f}, {P_KF, 3.f},
			{P_BASIS, 63.f}, {P_MASTER, 44.f},
		}, {38, 50, 57}},
	};
	return presets;
}

/** The whole panel of a preset: the blank panel, then what it changes. */
inline void presetParams(const PresetDef& preset, float* v) {
	defaultParams(v);
	for (const PresetValue& pv : preset.values)
		v[pv.id] = pv.value;
}

/** The name Rack shows: the file name without its two digits. */
inline const char* presetTitle(const PresetDef& preset) {
	return preset.name + 3;
}

inline const PresetDef* findPreset(const char* title) {
	for (const PresetDef& d : factoryPresets())
		if (!std::strcmp(presetTitle(d), title))
			return &d;
	return nullptr;
}

}  // namespace wave22
