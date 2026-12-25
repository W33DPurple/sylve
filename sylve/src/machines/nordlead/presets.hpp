// The factory presets of the module: twelve sounds of our own (none of them is
// taken from the programs of the machine), described as the parameters that
// differ from the blank panel. tools/make_presets.cpp writes them as Rack
// presets in presets/Lead2, tools/render.cpp plays them, and the tests check
// the files against the parameter table of src/dsp/Panel.hpp.
//
// Rack sorts the files by name and leaves the leading number out of the menu.
#pragma once
#include "dsp/Panel.hpp"

#include <vector>

namespace lead2 {

struct Setting {
	int id;
	float value;
};

struct Preset {
	const char* file;  // without the extension
	std::vector<Setting> settings;
};

/** Position of an envelope knob for a time in seconds. */
inline float forSeconds(float seconds) {
	return std::log(seconds / kEnvShortest) / std::log(kEnvLongest / kEnvShortest);
}
/** Position of the FREQUENCY knob for a cutoff in hertz. */
inline float forCutoff(float hz) {
	return 12.f * std::log2(hz / kCutoffBottomHz) / kCutoffSteps;
}
/** Position of a RATE knob for a frequency in hertz. */
inline float forRate(float hz) {
	return (64.f + 12.f * std::log2(hz / kLfoMidHz)) / 127.f;
}

inline const std::vector<Preset>& factoryPresets() {
	static const std::vector<Preset> presets = {
		// --- Basses ---------------------------------------------------------------
		// Psytrance rolling bass: one sawtooth, the 24 dB filter almost closed
		// and opened by a short envelope, no sustain. MONO, and PHASE RESET
		// on: every sixteenth note attacks the same.
		{"01_Rolling bass 1", {
			{P_OSC1_WAVE, 2}, {P_MIX, 0.f},
			{P_FILTER_TYPE, 1}, {P_FREQUENCY, forCutoff(105.f)}, {P_RESONANCE, 0.18f}, {P_ENV_AMOUNT, 0.32f},
			{P_F_ATTACK, 0.f}, {P_F_DECAY, forSeconds(0.22f)}, {P_F_SUSTAIN, 0.f}, {P_F_RELEASE, forSeconds(0.08f)},
			{P_A_ATTACK, 0.f}, {P_A_DECAY, forSeconds(0.55f)}, {P_A_SUSTAIN, 0.f}, {P_A_RELEASE, forSeconds(0.04f)},
			{P_VOICE_MODE, 2}, {P_PHASE_RESET, 1}, {P_MASTER, 1.f},
		}},
		// The same line with more teeth: a pulse and a sawtooth an octave
		// higher in the 12 dB filter, DISTORTION on.
		{"02_Rolling bass 2", {
			{P_OSC1_WAVE, 3}, {P_PULSE_WIDTH, 0.3f}, {P_OSC2_WAVE, 1}, {P_SEMITONES, 12}, {P_MIX, 0.3f},
			{P_FILTER_TYPE, 0}, {P_FREQUENCY, forCutoff(95.f)}, {P_RESONANCE, 0.28f}, {P_ENV_AMOUNT, 0.33f},
			{P_KBD_TRACK, 1}, {P_DISTORTION, 1},
			{P_F_ATTACK, 0.f}, {P_F_DECAY, forSeconds(0.2f)}, {P_F_SUSTAIN, 0.f}, {P_F_RELEASE, forSeconds(0.06f)},
			{P_A_ATTACK, 0.f}, {P_A_DECAY, forSeconds(0.45f)}, {P_A_SUSTAIN, 0.f}, {P_A_RELEASE, forSeconds(0.03f)},
			{P_VOICE_MODE, 2}, {P_PHASE_RESET, 1}, {P_MASTER, 1.f},
		}},
		// A sine knocked by FM: the modulation envelope gives each note its
		// click, then the sine alone.
		{"03_Rolling bass 3 FM", {
			{P_OSC1_WAVE, 0}, {P_OSC2_WAVE, 0}, {P_SEMITONES, 0}, {P_MIX, 0.f}, {P_FM_AMOUNT, 0.04f},
			{P_M_DEST, 1}, {P_M_AMOUNT, 0.3f}, {P_M_ATTACK, 0.f}, {P_M_DECAY, forSeconds(0.2f)},
			{P_FILTER_TYPE, 1}, {P_FREQUENCY, forCutoff(900.f)}, {P_RESONANCE, 0.f},
			{P_A_ATTACK, 0.f}, {P_A_DECAY, forSeconds(0.6f)}, {P_A_SUSTAIN, 0.f}, {P_A_RELEASE, forSeconds(0.04f)},
			{P_VOICE_MODE, 2}, {P_PHASE_RESET, 1}, {P_MASTER, 1.f},
		}},
		// Chillout: a long, low note that opens slowly and slides to the next
		// one when played legato.
		{"04_Deep long bass", {
			{P_OSC1_WAVE, 2}, {P_OSC2_WAVE, 2}, {P_PULSE_WIDTH, 0.f}, {P_SEMITONES, -12}, {P_FINE_TUNE, 0.06f}, {P_MIX, 0.45f},
			{P_FILTER_TYPE, 1}, {P_FREQUENCY, forCutoff(110.f)}, {P_RESONANCE, 0.2f}, {P_ENV_AMOUNT, 0.2f}, {P_KBD_TRACK, 1},
			{P_F_ATTACK, forSeconds(0.9f)}, {P_F_DECAY, forSeconds(9.f)}, {P_F_SUSTAIN, 0.35f}, {P_F_RELEASE, forSeconds(3.f)},
			{P_A_ATTACK, forSeconds(0.03f)}, {P_A_DECAY, forSeconds(12.f)}, {P_A_SUSTAIN, 0.8f}, {P_A_RELEASE, forSeconds(2.5f)},
			{P_LFO1_WAVE, 2}, {P_LFO1_DEST, 3}, {P_LFO1_RATE, forRate(0.17f)}, {P_LFO1_AMOUNT, 0.05f},
			{P_VOICE_MODE, 1}, {P_PORTAMENTO, 0.6f}, {P_AUTO, 1}, {P_MASTER, 1.f},
		}},
		// Resonant 12 dB line, slides on legato notes.
		{"05_Acid line", {
			{P_OSC1_WAVE, 2}, {P_MIX, 0.f},
			{P_FILTER_TYPE, 0}, {P_FREQUENCY, forCutoff(160.f)}, {P_RESONANCE, 0.78f}, {P_ENV_AMOUNT, 0.4f},
			{P_KBD_TRACK, 1}, {P_VELOCITY, 1}, {P_DISTORTION, 1},
			{P_F_ATTACK, 0.f}, {P_F_DECAY, forSeconds(0.9f)}, {P_F_SUSTAIN, 0.f}, {P_F_RELEASE, forSeconds(0.2f)},
			{P_A_ATTACK, 0.f}, {P_A_DECAY, forSeconds(3.f)}, {P_A_SUSTAIN, 0.5f}, {P_A_RELEASE, forSeconds(0.1f)},
			{P_VOICE_MODE, 1}, {P_PORTAMENTO, 0.45f}, {P_AUTO, 1}, {P_MASTER, 1.f},
		}},
		// --- Leads ----------------------------------------------------------------
		// OSC 2 locked to OSC 1 and swept by the modulation envelope; the wheel
		// sweeps it again.
		{"06_Sync lead", {
			{P_OSC1_WAVE, 2}, {P_OSC2_WAVE, 1}, {P_SEMITONES, 7}, {P_MIX, 1.f}, {P_SYNC, 1},
			{P_M_DEST, 3}, {P_M_AMOUNT, 0.62f}, {P_M_ATTACK, 0.f}, {P_M_DECAY, forSeconds(2.2f)},
			{P_FILTER_TYPE, 1}, {P_FREQUENCY, forCutoff(5000.f)}, {P_RESONANCE, 0.1f}, {P_KBD_TRACK, 2},
			{P_A_ATTACK, 0.f}, {P_A_DECAY, forSeconds(6.f)}, {P_A_SUSTAIN, 0.7f}, {P_A_RELEASE, forSeconds(0.5f)},
			{P_VOICE_MODE, 1}, {P_PORTAMENTO, 0.4f}, {P_AUTO, 1}, {P_WHEEL_DEST, 2}, {P_MASTER, 1.f},
		}},
		// Four detuned voices on one key, spread over the two outputs.
		{"07_Unison lead", {
			{P_OSC1_WAVE, 2}, {P_OSC2_WAVE, 1}, {P_SEMITONES, 0}, {P_FINE_TUNE, 0.12f}, {P_MIX, 0.5f},
			{P_FILTER_TYPE, 1}, {P_FREQUENCY, forCutoff(1400.f)}, {P_RESONANCE, 0.25f}, {P_ENV_AMOUNT, 0.3f}, {P_KBD_TRACK, 2},
			{P_F_ATTACK, 0.f}, {P_F_DECAY, forSeconds(1.5f)}, {P_F_SUSTAIN, 0.3f}, {P_F_RELEASE, forSeconds(0.6f)},
			{P_A_ATTACK, 0.f}, {P_A_DECAY, forSeconds(4.f)}, {P_A_SUSTAIN, 0.8f}, {P_A_RELEASE, forSeconds(0.6f)},
			{P_LFO1_WAVE, 2}, {P_LFO1_DEST, 1}, {P_LFO1_RATE, forRate(5.5f)}, {P_LFO1_AMOUNT, 0.f}, {P_WHEEL_DEST, 1},
			{P_VOICE_MODE, 2}, {P_UNISON, 1}, {P_UNISON_DETUNE, 5}, {P_PORTAMENTO, 0.35f}, {P_GAIN, 0.72f}, {P_MASTER, 1.f},
		}},
		// --- Pads and keys ----------------------------------------------------------
		// Two voices per key, one on each output; a slow LFO on the filter.
		{"08_Soft pad", {
			{P_OSC1_WAVE, 2}, {P_OSC2_WAVE, 1}, {P_SEMITONES, 0}, {P_FINE_TUNE, 0.16f}, {P_MIX, 0.5f},
			{P_FILTER_TYPE, 1}, {P_FREQUENCY, forCutoff(650.f)}, {P_RESONANCE, 0.12f}, {P_ENV_AMOUNT, 0.16f}, {P_KBD_TRACK, 2},
			{P_F_ATTACK, forSeconds(2.5f)}, {P_F_DECAY, forSeconds(8.f)}, {P_F_SUSTAIN, 0.6f}, {P_F_RELEASE, forSeconds(5.f)},
			{P_A_ATTACK, forSeconds(1.2f)}, {P_A_DECAY, forSeconds(6.f)}, {P_A_SUSTAIN, 0.85f}, {P_A_RELEASE, forSeconds(4.5f)},
			{P_LFO1_WAVE, 2}, {P_LFO1_DEST, 3}, {P_LFO1_RATE, forRate(0.22f)}, {P_LFO1_AMOUNT, 0.1f},
			{P_UNISON, 1}, {P_UNISON_DETUNE, 3}, {P_GAIN, 0.75f},
		}},
		// Two pulses whose width is moved by LFO 1.
		{"09_PWM strings", {
			{P_OSC1_WAVE, 3}, {P_OSC2_WAVE, 2}, {P_SEMITONES, 0}, {P_FINE_TUNE, 0.1f}, {P_MIX, 0.5f}, {P_PULSE_WIDTH, 0.35f},
			{P_LFO1_WAVE, 2}, {P_LFO1_DEST, 4}, {P_LFO1_RATE, forRate(0.7f)}, {P_LFO1_AMOUNT, 0.3f},
			{P_FILTER_TYPE, 0}, {P_FREQUENCY, forCutoff(2600.f)}, {P_RESONANCE, 0.05f}, {P_KBD_TRACK, 1},
			{P_A_ATTACK, forSeconds(0.35f)}, {P_A_DECAY, forSeconds(5.f)}, {P_A_SUSTAIN, 0.9f}, {P_A_RELEASE, forSeconds(2.2f)},
			{P_LFO2_DEST, 0}, {P_LFO2_RATE, forRate(5.f)}, {P_LFO2_AMOUNT, 0.04f},
			{P_OUT_MODE, 2}, {P_GAIN, 0.75f},
		}},
		// A sine modulated by a triangle an octave and a fifth above; the FM
		// dies away with the modulation envelope.
		{"10_FM bell", {
			{P_OSC1_WAVE, 0}, {P_OSC2_WAVE, 0}, {P_SEMITONES, 19}, {P_MIX, 0.f}, {P_FM_AMOUNT, 0.05f},
			{P_M_DEST, 1}, {P_M_AMOUNT, 0.35f}, {P_M_ATTACK, 0.f}, {P_M_DECAY, forSeconds(3.f)},
			{P_FILTER_TYPE, 0}, {P_FREQUENCY, 1.f},
			{P_A_ATTACK, 0.f}, {P_A_DECAY, forSeconds(7.f)}, {P_A_SUSTAIN, 0.f}, {P_A_RELEASE, forSeconds(5.f)},
			{P_OUT_MODE, 2}, {P_GAIN, 0.9f}, {P_MASTER, 1.f},
		}},
		// --- Movement ---------------------------------------------------------------
		// Hold a chord: sixteenth notes at 140 BPM over two octaves. The wheel
		// opens the filter.
		{"11_Arp pluck", {
			{P_OSC1_WAVE, 3}, {P_PULSE_WIDTH, 0.2f}, {P_OSC2_WAVE, 1}, {P_SEMITONES, 12}, {P_MIX, 0.3f},
			{P_FILTER_TYPE, 1}, {P_FREQUENCY, forCutoff(280.f)}, {P_RESONANCE, 0.35f}, {P_ENV_AMOUNT, 0.4f}, {P_KBD_TRACK, 2},
			{P_F_ATTACK, 0.f}, {P_F_DECAY, forSeconds(0.5f)}, {P_F_SUSTAIN, 0.f}, {P_F_RELEASE, forSeconds(0.5f)},
			{P_A_ATTACK, 0.f}, {P_A_DECAY, forSeconds(1.2f)}, {P_A_SUSTAIN, 0.f}, {P_A_RELEASE, forSeconds(0.9f)},
			{P_ARP, 1}, {P_ARP_MODE, 0}, {P_LFO2_AMOUNT, 0.4f}, {P_LFO2_RATE, forRate(140.f / 15.f)},
			{P_WHEEL_DEST, 4}, {P_GAIN, 0.95f}, {P_MASTER, 1.f},
		}},
		// Coloured noise through the band-pass, swept by the falling sawtooth
		// of LFO 1.
		{"12_Noise sweep", {
			{P_OSC2_WAVE, 3}, {P_SEMITONES, 40}, {P_MIX, 1.f},
			{P_FILTER_TYPE, 3}, {P_FREQUENCY, forCutoff(700.f)}, {P_RESONANCE, 0.4f},
			{P_LFO1_WAVE, 3}, {P_LFO1_DEST, 3}, {P_LFO1_RATE, forRate(0.25f)}, {P_LFO1_AMOUNT, 0.55f},
			{P_A_ATTACK, forSeconds(0.8f)}, {P_A_DECAY, forSeconds(5.f)}, {P_A_SUSTAIN, 1.f}, {P_A_RELEASE, forSeconds(3.f)},
			{P_MASTER, 1.f},
		}},
	};
	return presets;
}

/** The whole panel for a preset: the blank panel, then its settings. */
inline void presetValues(const Preset& preset, float* values) {
	initialValues(values);
	for (const Setting& s : preset.settings)
		values[s.id] = paramValue(s.id, s.value);
}

}  // namespace lead2
