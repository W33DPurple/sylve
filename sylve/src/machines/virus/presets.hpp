// The factory presets of the module: sound designs written for it, not sounds
// of the Virus (its factory programs are ROM content and are not reproduced).
// Each one is a list of the parameters that differ from the blank panel.
//
// tools/make_presets.cpp writes them as presets/VirusB/<name>.vcvm, the folder
// Rack lists in the Preset menu of the module; tests/test_virus.cpp checks the
// files against this list and plays every one of them.
#pragma once
#include "dsp/Panel.hpp"

#include <vector>

namespace virusb {

struct PresetValue {
	int id;
	float value;
};

struct PresetDef {
	const char* name;
	std::vector<PresetValue> values;
	float volts;  // a pitch the sound is meant for, used by the renders and the tests
};

inline const std::vector<PresetDef>& factoryPresets() {
	static const std::vector<PresetDef> presets = {
		// --- Rolling basses: psytrance, sixteenth notes at 140 to 148 BPM ---------
		// One sawtooth, started at the same phase at every note, a 24 dB low
		// pass opened for 90 ms by its envelope, the punch of the amplifier and
		// a little saturation. Mono, so that a note cuts the one before.
		{"Rolling Bass 1", {
			{P_OSC1_SHAPE, 64.f}, {P_OSC_BAL, -64.f}, {P_OSC_VOL, 18.f},
			{P_PHASE_INIT, 1.f}, {P_KEY_MODE, KEY_MONO1},
			{P_ROUTING, ROUTE_SER6}, {P_FILTER_BAL, -64.f},
			{P_CUTOFF, 44.f}, {P_RESONANCE, 18.f}, {P_ENV_AMOUNT, 46.f}, {P_KEY_FOLLOW, 30.f},
			{P_FLT_ATTACK, 0.f}, {P_FLT_DECAY, 28.f}, {P_FLT_SUSTAIN, 0.f}, {P_FLT_RELEASE, 14.f},
			{P_AMP_ATTACK, 0.f}, {P_AMP_DECAY, 44.f}, {P_AMP_SUSTAIN, 70.f}, {P_AMP_RELEASE, 12.f},
			{P_PUNCH, 100.f}, {P_SAT_CURVE, SAT_LIGHT}, {P_PATCH_VOL, 70.f},
		}, -2.4167f},
		// Darker and rounder: a narrow pulse over a triangle sub-oscillator, two
		// 12 dB filters in a row, a soft curve driven harder.
		{"Rolling Bass 2", {
			{P_OSC1_SHAPE, 127.f}, {P_OSC1_PW, 38.f}, {P_OSC_BAL, -64.f}, {P_OSC_VOL, 30.f},
			{P_SUB_OSC, 78.f}, {P_SUB_SHAPE, 1.f},
			{P_PHASE_INIT, 1.f}, {P_KEY_MODE, KEY_MONO1},
			{P_ROUTING, ROUTE_SER4}, {P_FILTER_BAL, 0.f},
			{P_CUTOFF, 50.f}, {P_RESONANCE, 30.f}, {P_ENV_AMOUNT, 38.f}, {P_KEY_FOLLOW, 24.f},
			{P_FLT_DECAY, 24.f}, {P_FLT_SUSTAIN, 0.f}, {P_FLT_RELEASE, 12.f},
			{P_AMP_DECAY, 38.f}, {P_AMP_SUSTAIN, 60.f}, {P_AMP_RELEASE, 10.f},
			{P_PUNCH, 127.f}, {P_SAT_CURVE, SAT_SOFT}, {P_PATCH_VOL, 56.f},
		}, -2.5f},
		// A sine carrier whose frequency modulation falls with the filter
		// envelope: a wet, knocking attack on a clean fundamental.
		{"Rolling Bass FM", {
			{P_OSC1_SHAPE, 0.f}, {P_OSC1_WAVE, 0.f}, {P_OSC2_SHAPE, 0.f}, {P_OSC2_WAVE, 0.f},
			{P_OSC_BAL, 63.f}, {P_OSC_VOL, 10.f}, {P_FM_MODE, FM_TRI}, {P_FM_AMOUNT, 0.f}, {P_FENV_FM, 34.f},
			{P_SUB_OSC, 40.f}, {P_SUB_SHAPE, 1.f},
			{P_PHASE_INIT, 1.f}, {P_KEY_MODE, KEY_MONO1},
			{P_ROUTING, ROUTE_SER4}, {P_FILTER_BAL, 0.f},
			{P_CUTOFF, 62.f}, {P_RESONANCE, 8.f}, {P_ENV_AMOUNT, 30.f}, {P_KEY_FOLLOW, 32.f},
			{P_FLT_DECAY, 30.f}, {P_FLT_SUSTAIN, 0.f}, {P_FLT_RELEASE, 12.f},
			{P_AMP_DECAY, 42.f}, {P_AMP_SUSTAIN, 64.f}, {P_AMP_RELEASE, 12.f},
			{P_PUNCH, 90.f}, {P_SAT_CURVE, SAT_MIDDLE}, {P_PATCH_VOL, 70.f},
		}, -2.3333f},
		// --- Chillout ---------------------------------------------------------------
		// A long, deep note: half sine and half sawtooth over a loud triangle an
		// octave below, a 24 dB low pass that closes slowly, no punch.
		{"Deep Long Bass", {
			{P_OSC1_SHAPE, 30.f}, {P_OSC1_WAVE, 0.f}, {P_OSC_BAL, -64.f}, {P_OSC_VOL, 0.f},
			{P_SUB_OSC, 104.f}, {P_SUB_SHAPE, 1.f}, {P_PHASE_INIT, 1.f},
			{P_ROUTING, ROUTE_SER6}, {P_FILTER_BAL, -64.f},
			{P_CUTOFF, 46.f}, {P_RESONANCE, 6.f}, {P_ENV_AMOUNT, 24.f}, {P_KEY_FOLLOW, 26.f},
			{P_FLT_ATTACK, 18.f}, {P_FLT_DECAY, 84.f}, {P_FLT_SUSTAIN, 40.f}, {P_FLT_RELEASE, 62.f},
			{P_AMP_ATTACK, 22.f}, {P_AMP_DECAY, 92.f}, {P_AMP_SUSTAIN, 112.f}, {P_AMP_RELEASE, 64.f},
			{P_KEY_MODE, KEY_MONO4}, {P_PORTAMENTO, 30.f}, {P_PATCH_VOL, 90.f},
		}, -2.f},
		// Nothing but the fundamental: a sine and a triangle below it.
		{"Sub Sine", {
			{P_OSC1_SHAPE, 0.f}, {P_OSC1_WAVE, 0.f}, {P_OSC_BAL, -64.f},
			{P_SUB_OSC, 60.f}, {P_SUB_SHAPE, 1.f}, {P_PHASE_INIT, 1.f},
			{P_CUTOFF, 70.f}, {P_KEY_FOLLOW, 32.f},
			{P_AMP_ATTACK, 12.f}, {P_AMP_DECAY, 70.f}, {P_AMP_SUSTAIN, 120.f}, {P_AMP_RELEASE, 40.f},
			{P_KEY_MODE, KEY_MONO3},
		}, -1.5f},
		// A slow pad: two pulses whose width LFO 1 moves, a second voice per
		// note on the other side, a low pass and a high pass side by side.
		{"Chill Pad", {
			{P_OSC1_SHAPE, 127.f}, {P_OSC1_PW, 20.f}, {P_OSC2_SHAPE, 100.f}, {P_OSC2_PW, 40.f},
			{P_OSC2_DETUNE, 44.f}, {P_OSC_BAL, 0.f}, {P_OSC_VOL, -12.f},
			{P_LFO1_RATE, 44.f}, {P_LFO1_SHAPE, LFO_TRIANGLE}, {P_LFO1_PW, 22.f},
			{P_LFO2_RATE, 30.f}, {P_LFO2_SHAPE, LFO_SINE}, {P_LFO2_FILT1, 10.f}, {P_LFO2_PAN, 12.f},
			{P_ROUTING, ROUTE_PAR4}, {P_FILT2_MODE, MODE_HP}, {P_FILTER_BAL, -24.f},
			{P_CUTOFF, 74.f}, {P_CUTOFF2, 20.f}, {P_RESONANCE, 20.f}, {P_ENV_AMOUNT, 22.f}, {P_KEY_FOLLOW, 20.f},
			{P_FLT_ATTACK, 70.f}, {P_FLT_DECAY, 90.f}, {P_FLT_SUSTAIN, 60.f}, {P_FLT_RELEASE, 80.f},
			{P_AMP_ATTACK, 66.f}, {P_AMP_DECAY, 80.f}, {P_AMP_SUSTAIN, 110.f}, {P_AMP_RELEASE, 78.f},
			{P_UNISON_MODE, 1.f}, {P_UNISON_DETUNE, 40.f}, {P_UNISON_SPREAD, 100.f}, {P_PATCH_VOL, 80.f},
		}, 0.f},
		// --- Leads and effects -----------------------------------------------------
		// The squelch: one sawtooth, a resonant 24 dB low pass, a saturation curve
		// behind it, and a glide when two notes overlap.
		{"Acid Lead", {
			{P_OSC1_SHAPE, 64.f}, {P_OSC_BAL, -64.f}, {P_OSC_VOL, 20.f}, {P_PHASE_INIT, 1.f},
			{P_ROUTING, ROUTE_SER6}, {P_FILTER_BAL, -64.f},
			{P_CUTOFF, 52.f}, {P_RESONANCE, 92.f}, {P_ENV_AMOUNT, 52.f}, {P_KEY_FOLLOW, 40.f},
			{P_FLT_DECAY, 44.f}, {P_FLT_SUSTAIN, 10.f}, {P_FLT_RELEASE, 30.f},
			{P_AMP_DECAY, 60.f}, {P_AMP_SUSTAIN, 100.f}, {P_AMP_RELEASE, 20.f},
			{P_SAT_CURVE, SAT_MIDDLE}, {P_KEY_MODE, KEY_MONO2}, {P_PORTAMENTO, 48.f}, {P_PATCH_VOL, 110.f},
			{P_VEL_FILT, 40.f}, {P_MOD_DEST, MOD_CUTOFF}, {P_MOD_AMOUNT, 30.f},
		}, -1.f},
		// Forest: a band pass that a stepped random LFO throws about, the ring
		// modulator between two oscillators a fifth apart.
		{"Forest Squelch", {
			{P_OSC1_SHAPE, 64.f}, {P_OSC2_SHAPE, 90.f}, {P_OSC2_PW, 30.f}, {P_OSC2_SEMI, 7.f},
			{P_OSC_BAL, -10.f}, {P_OSC_VOL, 20.f}, {P_RING_MOD, 70.f}, {P_PHASE_INIT, 20.f},
			{P_ROUTING, ROUTE_SER4}, {P_FILT1_MODE, MODE_BP}, {P_FILT2_MODE, MODE_LP}, {P_FILTER_BAL, 0.f},
			{P_CUTOFF, 66.f}, {P_CUTOFF2, 14.f}, {P_RESONANCE, 70.f}, {P_ENV_AMOUNT, 30.f}, {P_KEY_FOLLOW, 20.f},
			{P_FLT_DECAY, 40.f}, {P_FLT_SUSTAIN, 0.f},
			{P_LFO2_RATE, 96.f}, {P_LFO2_SHAPE, LFO_SH}, {P_LFO2_FILT1, 26.f}, {P_LFO2_TRIG, 1.f},
			{P_AMP_DECAY, 50.f}, {P_AMP_SUSTAIN, 90.f}, {P_AMP_RELEASE, 26.f},
			{P_SAT_CURVE, SAT_SHAPER}, {P_KEY_MODE, KEY_MONO1}, {P_PUNCH, 40.f}, {P_PATCH_VOL, 34.f},
		}, -1.f},
		// Two detuned sawtooths, doubled and spread: the wide lead.
		{"Twin Saw Lead", {
			{P_OSC1_SHAPE, 64.f}, {P_OSC2_SHAPE, 64.f}, {P_OSC2_DETUNE, 52.f}, {P_OSC_BAL, 0.f}, {P_OSC_VOL, 0.f},
			{P_OSC3_MODE, OSC3_SLAVE}, {P_SUB_OSC, 30.f},
			{P_ROUTING, ROUTE_SER4}, {P_CUTOFF, 86.f}, {P_RESONANCE, 16.f}, {P_ENV_AMOUNT, 26.f}, {P_KEY_FOLLOW, 32.f},
			{P_FLT_DECAY, 60.f}, {P_FLT_SUSTAIN, 50.f}, {P_FLT_RELEASE, 40.f},
			{P_AMP_ATTACK, 4.f}, {P_AMP_DECAY, 70.f}, {P_AMP_SUSTAIN, 110.f}, {P_AMP_RELEASE, 36.f},
			{P_UNISON_MODE, 1.f}, {P_UNISON_DETUNE, 56.f}, {P_UNISON_SPREAD, 110.f},
			{P_LFO1_RATE, 86.f}, {P_LFO1_SHAPE, LFO_SINE}, {P_MOD_DEST, MOD_CUTOFF}, {P_MOD_AMOUNT, 24.f},
			{P_PATCH_VOL, 70.f},
		}, 0.f},
		// Oscillator 2 locked to oscillator 1 and swept by the filter envelope.
		{"Sync Lead", {
			{P_OSC1_SHAPE, 64.f}, {P_OSC2_SHAPE, 64.f}, {P_OSC2_SEMI, 12.f}, {P_SYNC, 1.f},
			{P_FENV_PITCH, 34.f}, {P_OSC_BAL, 50.f}, {P_OSC_VOL, 10.f}, {P_PHASE_INIT, 1.f},
			{P_ROUTING, ROUTE_SER4}, {P_CUTOFF, 100.f}, {P_RESONANCE, 10.f}, {P_KEY_FOLLOW, 20.f},
			{P_FLT_ATTACK, 0.f}, {P_FLT_DECAY, 66.f}, {P_FLT_SUSTAIN, 30.f}, {P_FLT_RELEASE, 40.f},
			{P_AMP_DECAY, 70.f}, {P_AMP_SUSTAIN, 100.f}, {P_AMP_RELEASE, 30.f},
			{P_SAT_CURVE, SAT_SOFT}, {P_KEY_MODE, KEY_MONO2}, {P_PORTAMENTO, 40.f}, {P_PUNCH, 40.f},
		}, 0.f},
		// A zap: a sine that falls three octaves in 60 ms, the same at every hit.
		{"Perc Zap", {
			{P_OSC1_SHAPE, 0.f}, {P_OSC2_SHAPE, 0.f}, {P_OSC_BAL, 63.f}, {P_OSC_VOL, 16.f},
			{P_FENV_PITCH, 55.f}, {P_PHASE_INIT, 32.f},
			{P_CUTOFF, 127.f}, {P_FLT_DECAY, 24.f}, {P_FLT_SUSTAIN, 0.f}, {P_FLT_RELEASE, 24.f},
			{P_AMP_DECAY, 40.f}, {P_AMP_SUSTAIN, 0.f}, {P_AMP_RELEASE, 30.f},
			{P_PUNCH, 127.f}, {P_SAT_CURVE, SAT_LIGHT}, {P_KEY_MODE, KEY_MONO1}, {P_PATCH_VOL, 70.f},
		}, -1.f},
	};
	return presets;
}

/** The parameter values of a preset: the blank panel with its own on top. */
inline void presetParams(const PresetDef& preset, float* v) {
	defaultParams(v);
	for (const PresetValue& pv : preset.values)
		v[pv.id] = pv.value;
}

}  // namespace virusb
