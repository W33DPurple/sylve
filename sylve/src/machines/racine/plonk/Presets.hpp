// Plonk: the factory presets of the module. Sound designs written for it,
// for the owner's music (forest percussion, wood and metal, plucked basses);
// not the factory presets of Intellijel, which are not reproduced.
// Each one is a list of the parameters that differ from the blank panel.
//
// tools/make_presets.cpp writes them as presets/Plonk/<NN_name>.vcvm, the
// folder Rack lists in the Preset menu of the module; tests/test_plonk.cpp
// checks the files against this list and plays every one of them. The module
// can also copy them into its own preset memory (menu), for Preset Step and
// Morph.
//
// The pitch stays that of Rack (Octave 4: 0 V = C4) in every preset; `volts`
// is the note a preset is meant for, used by the renders and the tests.
#pragma once
#include "Modes.hpp"
#include "Panel.hpp"

#include <vector>

namespace plonk {

struct PresetValue {
	int id;
	float value;
};

struct PresetDef {
	const char* name;
	std::vector<PresetValue> values;
	float volts;
};

inline const std::vector<PresetDef>& factoryPresets() {
	static const std::vector<PresetDef> presets = {
		// --- Rolling basses: psytrance, sixteenth notes at 140 to 148 BPM -----
		// A plucked string, short, woody (the high partials die first), one
		// voice so that each note chokes the one before. Mallet only: two
		// notes of the same pitch give the same samples.
		{"Rolling Bass Pluck", {
			{P_R_TYPE, STRING}, {P_R_DECAY, 54.f}, {P_R_TONE, 10.f}, {P_R_POSITION, 48.f},
			{P_STIFFNESS, 36.f}, {P_R_PENV_AMT, 4.f}, {P_R_PENV_DECAY, 20.f},
			{P_POLYPHONY, 1.f}, {P_OUT_GAIN, 0.f},
		}, -2.6666667f},  // E1
		// A wooden bar, tuned 1 : 4 : 10, struck near its end: a round, hollow
		// knock with a short tail.
		{"Rolling Bass Wood", {
			{P_R_TYPE, MARIMBA}, {P_R_DECAY, 50.f}, {P_R_TONE, 16.f}, {P_R_POSITION, 6.f},
			{P_STIFFNESS, 48.f}, {P_R_INHARM, -6.f}, {P_POLYPHONY, 1.f}, {P_OUT_GAIN, 4.f},
		}, -2.6666667f},  // E1
		// --- Deep long bass: chillout ----------------------------------------
		// A long string struck softly near its middle: almost a sine with its
		// odd harmonics, ringing for seconds.
		{"Deep Long Bass", {
			{P_R_TYPE, STRING}, {P_R_DECAY, 100.f}, {P_R_TONE, 36.f}, {P_R_POSITION, 96.f},
			{P_STIFFNESS, 22.f}, {P_POLYPHONY, 1.f}, {P_OUT_GAIN, 0.f},
		}, -2.6666667f},  // E1
		// --- Forest percussion -------------------------------------------------
		{"Log Drum", {
			{P_R_TYPE, BEAM}, {P_R_DECAY, 66.f}, {P_R_TONE, 24.f}, {P_R_POSITION, 14.f},
			{P_STIFFNESS, 72.f}, {P_R_INHARM, -10.f},
		}, -1.f},
		{"Bamboo Marimba", {
			{P_R_TYPE, MARIMBA}, {P_R_DECAY, 78.f}, {P_R_TONE, 44.f}, {P_R_POSITION, 30.f},
			{P_STIFFNESS, 64.f}, {P_MIX, 12.f}, {P_N_DECAY, 8.f}, {P_N_LP_CUT, 96.f},
			{P_OUT_GAIN, 3.f},
		}, 0.f},
		{"Moss Hand Drum", {
			{P_R_TYPE, DRUMHEAD}, {P_R_DECAY, 56.f}, {P_R_TONE, 30.f}, {P_R_POSITION, 52.f},
			{P_STIFFNESS, 50.f}, {P_R_PENV_AMT, 12.f}, {P_R_PENV_DECAY, 36.f},
			{P_MIX, 18.f}, {P_N_DECAY, 14.f}, {P_N_LP_CUT, 84.f}, {P_OUT_GAIN, -2.f},
		}, -1.f},
		{"Rain Shaker", {
			{P_R_TYPE, MEMBRANE}, {P_R_DECAY, 30.f}, {P_R_TONE, 70.f}, {P_R_POSITION, 40.f},
			{P_MIX, 127.f}, {P_N_DENSITY, 58.f}, {P_N_ATTACK, 20.f}, {P_N_DECAY, 30.f},
			{P_N_LP_CUT, 110.f}, {P_N_HP_CUT, 70.f}, {P_OUT_GAIN, 6.f},
		}, 1.f},
		// --- Metal and long hits ----------------------------------------------
		{"Metal Bowl", {
			{P_R_TYPE, PLATE}, {P_R_DECAY, 98.f}, {P_R_TONE, 84.f}, {P_R_POSITION, 22.f},
			{P_STIFFNESS, 88.f}, {P_R_INHARM, 6.f}, {P_OUT_GAIN, -4.f},
		}, 0.f},
		// A large drumhead let ring, a breath of noise in the strike, a
		// slow fall of the pitch: the long resonant hit of the renders.
		{"Long Resonant Hit", {
			{P_R_TYPE, DRUMHEAD}, {P_R_DECAY, 112.f}, {P_R_TONE, 64.f}, {P_R_POSITION, 40.f},
			{P_STIFFNESS, 70.f}, {P_R_PENV_AMT, -6.f}, {P_R_PENV_DECAY, 100.f},
			{P_MIX, 20.f}, {P_N_DECAY, 34.f}, {P_N_LP_CUT, 90.f}, {P_OUT_GAIN, -4.f},
		}, -1.f},
	};
	return presets;
}

/** The values of a preset: the blank panel, then its own. */
inline void presetParams(const PresetDef& preset, float* v) {
	defaultParams(v);
	for (const PresetValue& pv : preset.values)
		v[pv.id] = pv.value;
}

}  // namespace plonk
