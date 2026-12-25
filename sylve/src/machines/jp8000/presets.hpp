// The factory presets of the module: sound designs written for it, not sounds
// of the JP-8000 (its preset patches are ROM content and are not reproduced).
// Each one is a list of the parameters that differ from the blank panel.
//
// tools/make_presets.cpp writes them as presets/Jp8000/<NN>_<name>.vcvm, the
// folder Rack lists in the Preset menu of the module (in the order of the
// numbers, which it does not show); tests/test_jp8000.cpp checks the files
// against this list and plays every one of them.
#pragma once
#include "dsp/Panel.hpp"

#include <vector>

namespace jp8000 {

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
		// --- The Super Saw -----------------------------------------------------------
		// The lead: seven sawtooths well apart, a second sawtooth an octave
		// above, a 24 dB low pass that the envelope opens a little, a chorus and
		// a panning delay.
		{"Super Saw Lead", {
			{P_OSC1_WAVE, W1_SUPER_SAW}, {P_OSC1_CTRL1, 72.f}, {P_OSC1_CTRL2, 104.f},
			{P_OSC2_WAVE, W2_SAW}, {P_OSC2_RANGE, 12.f}, {P_OSC2_FINE, 6.f}, {P_OSC2_CTRL1, 38.f}, {P_OSC_BALANCE, -28.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 1.f}, {P_CUTOFF, 96.f}, {P_RESONANCE, 22.f}, {P_KEY_FOLLOW, 16.f}, {P_FLT_ENV, 14.f},
			{P_FLT_A, 0.f}, {P_FLT_D, 72.f}, {P_FLT_S, 70.f}, {P_FLT_R, 60.f},
			{P_AMP_A, 4.f}, {P_AMP_D, 80.f}, {P_AMP_S, 110.f}, {P_AMP_R, 58.f}, {P_AMP_LEVEL, 54.f},
			{P_CHORUS_TYPE, CHORUS_SUPER_MID}, {P_CHORUS_LEVEL, 46.f},
			{P_DELAY_TYPE, DELAY_PAN_LR}, {P_DELAY_TIME, 65.f}, {P_DELAY_FEEDBACK, 52.f}, {P_DELAY_LEVEL, 44.f},
			{P_LFO2_PITCH, 14.f}, {P_VEL_CUTOFF, 16.f},
		}, 1.f},
		// The pad for chillout: the sawtooths close together, both envelopes
		// slow, LFO 1 drifting on the filter, the slow chorus and a long echo.
		{"Super Saw Pad", {
			{P_OSC1_WAVE, W1_SUPER_SAW}, {P_OSC1_CTRL1, 52.f}, {P_OSC1_CTRL2, 118.f},
			{P_OSC2_WAVE, W2_TRIANGLE}, {P_OSC2_RANGE, -12.f}, {P_OSC2_CTRL1, 20.f}, {P_OSC_BALANCE, -34.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 0.f}, {P_CUTOFF, 74.f}, {P_RESONANCE, 16.f}, {P_KEY_FOLLOW, 14.f},
			{P_FLT_ENV, 16.f}, {P_FLT_LFO1, 8.f},
			{P_FLT_A, 96.f}, {P_FLT_D, 100.f}, {P_FLT_S, 80.f}, {P_FLT_R, 98.f},
			{P_AMP_A, 92.f}, {P_AMP_D, 90.f}, {P_AMP_S, 118.f}, {P_AMP_R, 100.f}, {P_AMP_LEVEL, 52.f},
			{P_LFO1_WAVE, LFO_TRIANGLE}, {P_LFO1_RATE, 26.f}, {P_LFO1_FADE, 60.f},
			{P_TREBLE, -10.f},
			{P_CHORUS_TYPE, CHORUS_SUPER_SLOW}, {P_CHORUS_LEVEL, 84.f},
			{P_DELAY_TYPE, DELAY_MONO_LONG}, {P_DELAY_TIME, 54.f}, {P_DELAY_FEEDBACK, 60.f}, {P_DELAY_LEVEL, 34.f},
		}, 0.f},
		// --- Leads ----------------------------------------------------------------------
		// The feedback oscillator howling on its fourth harmonic, a glide
		// between notes, the lever for vibrato.
		{"Feedback Lead", {
			{P_OSC1_WAVE, W1_FEEDBACK}, {P_OSC1_CTRL1, 55.f}, {P_OSC1_CTRL2, 104.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 0.f}, {P_CUTOFF, 100.f}, {P_RESONANCE, 20.f}, {P_KEY_FOLLOW, 20.f}, {P_FLT_ENV, 10.f},
			{P_FLT_D, 80.f}, {P_FLT_S, 60.f}, {P_FLT_R, 50.f},
			{P_AMP_A, 10.f}, {P_AMP_D, 90.f}, {P_AMP_S, 115.f}, {P_AMP_R, 52.f}, {P_AMP_LEVEL, 101.f},
			{P_MONO, MONO_LEGATO}, {P_PORTAMENTO, 1.f}, {P_PORTA_TIME, 44.f},
			{P_LFO2_PITCH, 16.f}, {P_LFO2_RATE, 96.f},
			{P_DELAY_TYPE, DELAY_PAN_LR}, {P_DELAY_TIME, 70.f}, {P_DELAY_FEEDBACK, 46.f}, {P_DELAY_LEVEL, 40.f},
		}, 1.f},
		// Oscillator 2 locked to oscillator 1 and swept by the envelope of the
		// oscillators.
		{"Sync Lead", {
			{P_OSC1_WAVE, W1_SAW}, {P_OSC1_CTRL1, 38.f},
			{P_OSC2_WAVE, W2_SAW}, {P_OSC2_CTRL1, 38.f}, {P_OSC2_SYNC, 1.f}, {P_OSC2_RANGE, 7.f}, {P_OSC_BALANCE, 63.f},
			{P_MOD_DEST, DEST_OSC2}, {P_OSC_ENV, 44.f}, {P_OSC_ENV_A, 0.f}, {P_OSC_ENV_D, 84.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 0.f}, {P_CUTOFF, 108.f}, {P_RESONANCE, 12.f}, {P_KEY_FOLLOW, 16.f},
			{P_AMP_A, 2.f}, {P_AMP_D, 86.f}, {P_AMP_S, 108.f}, {P_AMP_R, 48.f}, {P_AMP_LEVEL, 93.f},
			{P_MONO, MONO_LEGATO}, {P_PORTAMENTO, 1.f}, {P_PORTA_TIME, 36.f},
			{P_LFO2_PITCH, 12.f},
			{P_DELAY_TYPE, DELAY_MONO_SHORT}, {P_DELAY_TIME, 100.f}, {P_DELAY_FEEDBACK, 30.f}, {P_DELAY_LEVEL, 30.f},
		}, 0.f},
		// --- Bells, textures, arpeggio ---------------------------------------------------
		// The wrapped triangle with a triangle a twelfth above it: a short,
		// hollow bell that the panning delay repeats.
		{"Triangle Mod Bell", {
			{P_OSC1_WAVE, W1_TRIANGLE_MOD}, {P_OSC1_CTRL1, 96.f}, {P_OSC1_CTRL2, 0.f},
			{P_OSC2_WAVE, W2_TRIANGLE}, {P_OSC2_RANGE, 19.f}, {P_OSC2_FINE, 4.f}, {P_OSC2_CTRL1, 0.f}, {P_OSC_BALANCE, -20.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 1.f}, {P_CUTOFF, 84.f}, {P_RESONANCE, 10.f}, {P_KEY_FOLLOW, 24.f}, {P_FLT_ENV, 22.f},
			{P_FLT_A, 0.f}, {P_FLT_D, 70.f}, {P_FLT_S, 0.f}, {P_FLT_R, 70.f},
			{P_AMP_A, 0.f}, {P_AMP_D, 84.f}, {P_AMP_S, 0.f}, {P_AMP_R, 84.f}, {P_AMP_LEVEL, 70.f},
			{P_CHORUS_TYPE, CHORUS_SUPER_CLEAR}, {P_CHORUS_LEVEL, 40.f},
			{P_DELAY_TYPE, DELAY_PAN_RL}, {P_DELAY_TIME, 72.f}, {P_DELAY_FEEDBACK, 58.f}, {P_DELAY_LEVEL, 50.f},
			{P_VELOCITY, 1.f}, {P_VEL_LEVEL, 30.f}, {P_VEL_CUTOFF, 24.f},
		}, 1.f},
		// A metallic texture: a triangle whose frequency another triangle, a
		// tritone and a bit above, throws about, more at the start of the note
		// than at its end; a band pass and the twisting effect.
		{"X-Mod Metal", {
			{P_OSC1_WAVE, W1_TRIANGLE}, {P_OSC1_CTRL1, 10.f},
			{P_OSC2_WAVE, W2_TRIANGLE}, {P_OSC2_RANGE, 18.f}, {P_OSC2_FINE, 31.f}, {P_OSC_BALANCE, -40.f},
			{P_XMOD, 62.f}, {P_MOD_DEST, DEST_XMOD}, {P_OSC_ENV, 40.f}, {P_OSC_ENV_A, 0.f}, {P_OSC_ENV_D, 96.f}, {P_OSC_LFO1, 10.f},
			{P_LFO1_WAVE, LFO_SAMPLE_HOLD}, {P_LFO1_RATE, 70.f},
			{P_FLT_TYPE, FILTER_BPF}, {P_FLT_SLOPE, 0.f}, {P_CUTOFF, 88.f}, {P_RESONANCE, 36.f}, {P_KEY_FOLLOW, 20.f}, {P_FLT_ENV, -14.f},
			{P_FLT_A, 40.f}, {P_FLT_D, 96.f}, {P_FLT_S, 50.f}, {P_FLT_R, 92.f},
			{P_AMP_A, 30.f}, {P_AMP_D, 100.f}, {P_AMP_S, 90.f}, {P_AMP_R, 94.f}, {P_AMP_LEVEL, 44.f},
			{P_CHORUS_TYPE, CHORUS_TWISTING}, {P_CHORUS_LEVEL, 60.f},
			{P_DELAY_TYPE, DELAY_MONO_LONG}, {P_DELAY_TIME, 40.f}, {P_DELAY_FEEDBACK, 64.f}, {P_DELAY_LEVEL, 40.f},
		}, 0.f},
		// A pluck that the arpeggiator runs up two octaves in sixteenth notes,
		// with a dotted-eighth echo at 140 beats per minute. Hold a chord.
		{"Arp Pluck Delay", {
			{P_OSC1_WAVE, W1_SQUARE}, {P_OSC1_CTRL1, 46.f}, {P_OSC1_CTRL2, 30.f},
			{P_OSC2_WAVE, W2_SAW}, {P_OSC2_CTRL1, 38.f}, {P_OSC2_FINE, 8.f}, {P_OSC_BALANCE, -8.f},
			{P_LFO1_RATE, 60.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 1.f}, {P_CUTOFF, 62.f}, {P_RESONANCE, 44.f}, {P_KEY_FOLLOW, 20.f}, {P_FLT_ENV, 30.f},
			{P_FLT_A, 0.f}, {P_FLT_D, 58.f}, {P_FLT_S, 0.f}, {P_FLT_R, 56.f},
			{P_AMP_A, 0.f}, {P_AMP_D, 66.f}, {P_AMP_S, 0.f}, {P_AMP_R, 60.f}, {P_AMP_LEVEL, 56.f},
			{P_ARP_ON, 1.f}, {P_ARP_MODE, ARP_UP}, {P_ARP_RANGE, 1.f}, {P_ARP_BEAT, BEAT_16}, {P_ARP_GATE, 60.f}, {P_TEMPO, 0.7f},
			{P_DELAY_TYPE, DELAY_PAN_LR}, {P_DELAY_TIME, 65.f}, {P_DELAY_FEEDBACK, 56.f}, {P_DELAY_LEVEL, 60.f},
		}, 0.f},
		// --- Basses -----------------------------------------------------------------------
		// A bass line sound: one thick sawtooth through the 24 dB low pass with
		// a lot of resonance, the envelope closing it in a fifth of a second.
		{"Resonant Bass 24", {
			{P_OSC1_WAVE, W1_SAW}, {P_OSC1_CTRL1, 0.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 1.f}, {P_CUTOFF, 40.f}, {P_RESONANCE, 92.f}, {P_KEY_FOLLOW, 12.f}, {P_FLT_ENV, 34.f},
			{P_FLT_A, 0.f}, {P_FLT_D, 64.f}, {P_FLT_S, 10.f}, {P_FLT_R, 50.f},
			{P_AMP_A, 0.f}, {P_AMP_D, 76.f}, {P_AMP_S, 90.f}, {P_AMP_R, 40.f}, {P_AMP_LEVEL, 79.f},
			{P_MONO, MONO_LEGATO}, {P_PORTAMENTO, 1.f}, {P_PORTA_TIME, 30.f}, {P_PHASE_RESET, 1.f},
			{P_VELOCITY, 1.f}, {P_VEL_CUTOFF, 20.f},
		}, -2.f},
		// Rolling basses: psytrance, sixteenth notes at 140 to 148 BPM. One
		// oscillator, every note started at the same phase, mono so that a note
		// cuts the one before. First a plain sawtooth, the 24 dB low pass opened
		// for 50 ms by its envelope.
		{"Rolling Bass 1", {
			{P_OSC1_WAVE, W1_SAW}, {P_OSC1_CTRL1, 38.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 1.f}, {P_CUTOFF, 42.f}, {P_RESONANCE, 26.f}, {P_KEY_FOLLOW, 16.f}, {P_FLT_ENV, 30.f},
			{P_FLT_A, 0.f}, {P_FLT_D, 46.f}, {P_FLT_S, 0.f}, {P_FLT_R, 30.f},
			{P_AMP_A, 0.f}, {P_AMP_D, 58.f}, {P_AMP_S, 70.f}, {P_AMP_R, 26.f}, {P_AMP_LEVEL, 90.f},
			{P_MONO, MONO_ON}, {P_PHASE_RESET, 1.f},
		}, -2.4167f},
		// Darker and rounder: a narrow pulse, the 12 dB low pass, a little more
		// resonance, the bass of the tone control raised.
		{"Rolling Bass 2", {
			{P_OSC1_WAVE, W1_SQUARE}, {P_OSC1_CTRL1, 52.f}, {P_OSC1_CTRL2, 0.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 0.f}, {P_CUTOFF, 36.f}, {P_RESONANCE, 40.f}, {P_KEY_FOLLOW, 16.f}, {P_FLT_ENV, 34.f},
			{P_FLT_A, 0.f}, {P_FLT_D, 44.f}, {P_FLT_S, 0.f}, {P_FLT_R, 28.f},
			{P_AMP_A, 0.f}, {P_AMP_D, 56.f}, {P_AMP_S, 64.f}, {P_AMP_R, 24.f}, {P_AMP_LEVEL, 64.f},
			{P_BASS, 20.f},
			{P_MONO, MONO_ON}, {P_PHASE_RESET, 1.f},
		}, -2.5f},
		// Chillout: a long, deep note. A triangle with a square an octave below
		// it, the 24 dB low pass closing slowly, a glide when notes overlap.
		{"Deep Long Bass", {
			{P_OSC1_WAVE, W1_TRIANGLE}, {P_OSC1_CTRL1, 12.f},
			{P_OSC2_WAVE, W2_SQUARE}, {P_OSC2_RANGE, -12.f}, {P_OSC2_CTRL1, 0.f}, {P_OSC_BALANCE, -14.f},
			{P_FLT_TYPE, FILTER_LPF}, {P_FLT_SLOPE, 1.f}, {P_CUTOFF, 36.f}, {P_RESONANCE, 8.f}, {P_KEY_FOLLOW, 16.f}, {P_FLT_ENV, 12.f},
			{P_FLT_A, 60.f}, {P_FLT_D, 104.f}, {P_FLT_S, 40.f}, {P_FLT_R, 84.f},
			{P_AMP_A, 56.f}, {P_AMP_D, 100.f}, {P_AMP_S, 112.f}, {P_AMP_R, 86.f}, {P_AMP_LEVEL, 85.f},
			{P_MONO, MONO_LEGATO}, {P_PORTAMENTO, 1.f}, {P_PORTA_TIME, 50.f}, {P_PHASE_RESET, 1.f},
		}, -2.f},
	};
	return presets;
}

/** The parameter values of a preset: the blank panel with its own on top. */
inline void presetParams(const PresetDef& preset, float* v) {
	defaultParams(v);
	for (const PresetValue& pv : preset.values)
		v[pv.id] = pv.value;
}

}  // namespace jp8000
