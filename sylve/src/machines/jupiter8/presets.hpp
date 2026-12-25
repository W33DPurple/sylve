// The factory presets of the module: eleven sounds of our own (none of them is
// taken from the patches of the machine), described as the parameters that
// differ from the blank panel. tools/make_presets.cpp writes them as Rack
// presets in presets/Jupiter8, tools/render.cpp plays them, and the tests
// check the files against the parameter table of src/dsp/Panel.hpp.
//
// Rack sorts the files by name and leaves the leading number out of the menu.
#pragma once
#include "dsp/Panel.hpp"

#include <vector>

namespace jupiter8 {

struct Setting {
	int id;
	float value;
};

struct Preset {
	const char* file;  // without the extension
	std::vector<Setting> settings;
};

// --- Slider positions for a value: the laws of the engine, read backwards ------

/** CUTOFF FREQ for a cutoff in hertz at centre C. */
inline float forCutoff(float hz) {
	return std::log2(hz / kCutoffBottomHz) / kCutoffOctaves;
}
/** An attack slider for seconds to the peak. */
inline float forAttack(float seconds) {
	return std::log(seconds / kAttackShortest) / std::log(kAttackLongest / kAttackShortest);
}
/** A decay or release slider for seconds to 90 % of the way. */
inline float forDecay(float seconds) {
	return std::log(seconds / kDecayShortest) / std::log(kDecayLongest / kDecayShortest);
}
/** LFO RATE for hertz. */
inline float forLfo(float hz) {
	return std::log(hz / kLfoSlowest) / std::log(kLfoFastest / kLfoSlowest);
}
/** ARPEGGIO RATE for notes per second. */
inline float forArp(float hz) {
	return std::log(hz) / std::log(20.f);
}
/** A slider that feeds a BA662 through its transistor, for a share (0..1) of
its full effect. */
inline float forShare(float share) {
	return share > 0.f ? (share * (kCvFull - kVbe) + kVbe) / kCvFull : 0.f;
}
/** HPF CUTOFF FREQ for hertz. */
inline float forHpf(float hz) {
	return ((hz / kHpfHzPerAmp - 14.4e-6f) * 22e3f + kVbe) / kCvFull;
}
/** VCO-2 RANGE for semitones above the 8' of VCO-1. */
inline float semis(int n) {
	return 12.f + n;
}

inline void presetValues(const Preset& preset, float* values) {
	initialValues(values);
	for (const Setting& s : preset.settings)
		values[s.id] = paramValue(s.id, s.value);
}

inline const std::vector<Preset>& factoryPresets() {
	static const std::vector<Preset> presets = {
		// --- Basses ---------------------------------------------------------------
		// Psytrance rolling bass: the eight voices on one key, a sawtooth and
		// a pulse an octave under it, the 24 dB filter almost closed and
		// opened by a short ENV-1, no sustain. PHASE RESET on: every sixteenth
		// note attacks the same.
		{"01_Rolling bass 1", {
			{P_ASSIGN, UNISON}, {P_PHASE_RESET, 1},
			{P_VCO1_RANGE, 0}, {P_VCO1_WAVE, W1_SAW}, {P_VCO2_RANGE, semis(-12)}, {P_VCO2_WAVE, W2_PULSE}, {P_SOURCE_MIX, 0.3f},
			{P_CUTOFF, forCutoff(120.f)}, {P_RESONANCE, forShare(0.3f)}, {P_SLOPE, 1}, {P_VCF_ENV, forShare(0.55f)}, {P_VCF_ENV_SEL, 0},
			{P_KEY_FOLLOW, forShare(0.4f)},
			{P_A1, 0.f}, {P_D1, forDecay(0.16f)}, {P_S1, 0.f}, {P_R1, forDecay(0.06f)},
			{P_A2, 0.f}, {P_D2, forDecay(0.45f)}, {P_S2, 0.f}, {P_R2, forDecay(0.03f)},
			{P_VCA_LEVEL, 0.5f},
		}},
		// The same line with more teeth: two sawtooths a few cents apart in
		// the 12 dB filter, more resonance, the HPF taking the mud away.
		{"02_Rolling bass 2", {
			{P_ASSIGN, UNISON}, {P_PHASE_RESET, 1},
			{P_VCO1_RANGE, 0}, {P_VCO1_WAVE, W1_SAW}, {P_VCO2_RANGE, semis(-12)}, {P_VCO2_WAVE, W2_SAW}, {P_VCO2_FINE, 0.12f}, {P_SOURCE_MIX, 0.5f},
			{P_HPF, forHpf(45.f)},
			{P_CUTOFF, forCutoff(160.f)}, {P_RESONANCE, forShare(0.6f)}, {P_SLOPE, 0}, {P_VCF_ENV, forShare(0.6f)}, {P_VCF_ENV_SEL, 0},
			{P_KEY_FOLLOW, forShare(0.5f)},
			{P_A1, 0.f}, {P_D1, forDecay(0.12f)}, {P_S1, 0.f}, {P_R1, forDecay(0.05f)},
			{P_A2, 0.f}, {P_D2, forDecay(0.35f)}, {P_S2, 0.f}, {P_R2, forDecay(0.025f)},
			{P_VCA_LEVEL, 0.17f},
		}},
		// Chillout: one voice, a triangle and a sine under a slow filter, a
		// long release, the pitch sliding from one note to the next.
		{"03_Deep long bass", {
			{P_ASSIGN, SOLO},
			{P_VCO1_RANGE, 0}, {P_VCO1_WAVE, W1_TRIANGLE}, {P_VCO2_RANGE, semis(-12)}, {P_VCO2_WAVE, W2_SINE}, {P_SOURCE_MIX, 0.45f},
			{P_CROSS_MOD, forShare(0.03f)},
			{P_CUTOFF, forCutoff(130.f)}, {P_RESONANCE, forShare(0.25f)}, {P_SLOPE, 1}, {P_VCF_ENV, forShare(0.3f)}, {P_VCF_ENV_SEL, 0},
			{P_KEY_FOLLOW, forShare(0.5f)},
			{P_A1, forAttack(0.7f)}, {P_D1, forDecay(7.f)}, {P_S1, 0.3f}, {P_R1, forDecay(3.f)},
			{P_A2, forAttack(0.03f)}, {P_D2, forDecay(9.f)}, {P_S2, 0.8f}, {P_R2, forDecay(2.5f)},
			{P_LFO_RATE, forLfo(0.15f)}, {P_VCF_LFO, 0.06f},
			{P_PORTAMENTO, 0.55f}, {P_PORTA_MODE, PORTA_ON},
			{P_VCA_LEVEL, 1.f},
		}},
		// --- Pads and strings ---------------------------------------------------------
		// Two sawtooths a few cents apart, the 24 dB filter half open and
		// breathing with a slow LFO.
		{"04_Warm pad", {
			{P_VCO1_WAVE, W1_SAW}, {P_VCO2_WAVE, W2_SAW}, {P_VCO2_FINE, 0.16f}, {P_SOURCE_MIX, 0.5f},
			{P_CUTOFF, forCutoff(600.f)}, {P_RESONANCE, forShare(0.15f)}, {P_SLOPE, 1}, {P_VCF_ENV, forShare(0.2f)}, {P_VCF_ENV_SEL, 0},
			{P_KEY_FOLLOW, forShare(0.6f)},
			{P_A1, forAttack(2.2f)}, {P_D1, forDecay(6.f)}, {P_S1, 0.6f}, {P_R1, forDecay(5.f)},
			{P_A2, forAttack(1.1f)}, {P_D2, forDecay(5.f)}, {P_S2, 0.85f}, {P_R2, forDecay(4.f)},
			{P_LFO_RATE, forLfo(0.2f)}, {P_VCF_LFO, 0.08f},
			{P_VCA_LEVEL, 0.5f},
		}},
		// Strings: the 12 dB slope and the HPF thin the two sawtooths out; a
		// delayed vibrato.
		{"05_Thin strings", {
			{P_VCO1_WAVE, W1_SAW}, {P_VCO2_WAVE, W2_SAW}, {P_VCO2_RANGE, semis(12)}, {P_VCO2_FINE, 0.2f}, {P_SOURCE_MIX, 0.45f},
			{P_HPF, forHpf(420.f)},
			{P_CUTOFF, forCutoff(2200.f)}, {P_RESONANCE, 0.f}, {P_SLOPE, 0}, {P_KEY_FOLLOW, forShare(0.7f)},
			{P_A2, forAttack(0.55f)}, {P_D2, forDecay(4.f)}, {P_S2, 0.9f}, {P_R2, forDecay(1.8f)},
			{P_LFO_RATE, forLfo(5.2f)}, {P_LFO_DELAY, 0.75f}, {P_VCO_LFO, 0.012f},
			{P_VCA_LEVEL, 0.55f},
		}},
		// Two pulses whose width a slow LFO moves.
		{"06_PWM pad", {
			{P_VCO1_WAVE, W1_PULSE}, {P_VCO2_WAVE, W2_PULSE}, {P_VCO2_FINE, 0.1f}, {P_SOURCE_MIX, 0.5f},
			{P_PWM, forShare(0.7f)}, {P_PWM_MODE, PWM_LFO}, {P_LFO_RATE, forLfo(0.35f)}, {P_LFO_WAVE, LFO_SINE},
			{P_CUTOFF, forCutoff(1500.f)}, {P_RESONANCE, forShare(0.1f)}, {P_SLOPE, 1}, {P_KEY_FOLLOW, forShare(0.6f)},
			{P_A2, forAttack(0.9f)}, {P_D2, forDecay(5.f)}, {P_S2, 0.85f}, {P_R2, forDecay(3.f)},
			{P_VCA_LEVEL, 0.5f},
		}},
		// A slow sweep: ENV-1 opens the resonant 12 dB filter over seconds and
		// lets it fall back; the second sawtooth an octave up.
		{"07_Sweep pad", {
			{P_VCO1_WAVE, W1_SAW}, {P_VCO2_WAVE, W2_SAW}, {P_VCO2_RANGE, semis(12)}, {P_VCO2_FINE, -0.14f}, {P_SOURCE_MIX, 0.35f},
			{P_HPF, forHpf(120.f)},
			{P_CUTOFF, forCutoff(260.f)}, {P_RESONANCE, forShare(0.55f)}, {P_SLOPE, 0}, {P_VCF_ENV, forShare(0.5f)}, {P_VCF_ENV_SEL, 0},
			{P_KEY_FOLLOW, forShare(0.5f)},
			{P_A1, forAttack(3.5f)}, {P_D1, forDecay(8.f)}, {P_S1, 0.35f}, {P_R1, forDecay(6.f)},
			{P_A2, forAttack(1.4f)}, {P_D2, forDecay(6.f)}, {P_S2, 0.9f}, {P_R2, forDecay(5.f)},
			{P_VCA_LEVEL, 0.5f},
		}},
		// --- Brass, bell, lead, arpeggio ------------------------------------------------
		// Two sawtooths, the filter opened by ENV-1 in a twentieth of a second.
		{"08_Brass", {
			{P_VCO1_WAVE, W1_SAW}, {P_VCO2_WAVE, W2_SAW}, {P_VCO2_FINE, 0.08f}, {P_SOURCE_MIX, 0.5f},
			{P_CUTOFF, forCutoff(280.f)}, {P_RESONANCE, forShare(0.12f)}, {P_SLOPE, 1}, {P_VCF_ENV, forShare(0.55f)}, {P_VCF_ENV_SEL, 0},
			{P_KEY_FOLLOW, forShare(0.6f)},
			{P_A1, forAttack(0.06f)}, {P_D1, forDecay(0.9f)}, {P_S1, 0.6f}, {P_R1, forDecay(0.3f)},
			{P_A2, forAttack(0.015f)}, {P_D2, forDecay(2.f)}, {P_S2, 0.9f}, {P_R2, forDecay(0.3f)},
			{P_VCA_LEVEL, 0.5f},
		}},
		// VCO-1, a triangle, is cross-modulated by the sine of VCO-2 tuned
		// between its harmonics; ENV-2 rings out.
		{"09_Cross mod bell", {
			{P_VCO1_RANGE, 2}, {P_VCO1_WAVE, W1_TRIANGLE}, {P_VCO2_WAVE, W2_SINE}, {P_VCO2_RANGE, semis(21)}, {P_SOURCE_MIX, 0.f},
			{P_CROSS_MOD, forShare(0.16f)},
			{P_CUTOFF, forCutoff(9000.f)}, {P_SLOPE, 0}, {P_KEY_FOLLOW, forShare(0.5f)},
			{P_A2, 0.f}, {P_D2, forDecay(3.5f)}, {P_S2, 0.f}, {P_R2, forDecay(2.5f)},
			{P_VCA_LEVEL, 0.6f},
		}},
		// VCO-2 locked to VCO-1 and swept by ENV-1; the bender sweeps it again.
		{"10_Sync lead", {
			{P_ASSIGN, SOLO},
			{P_VCO1_WAVE, W1_SAW}, {P_VCO2_WAVE, W2_SAW}, {P_VCO2_RANGE, semis(7)}, {P_SYNC, 1}, {P_SOURCE_MIX, 1.f},
			{P_FREQ_MOD, MOD_VCO2}, {P_VCO_ENV, forShare(0.6f)},
			{P_A1, 0.f}, {P_D1, forDecay(1.6f)}, {P_S1, 0.15f}, {P_R1, forDecay(0.4f)},
			{P_CUTOFF, forCutoff(6000.f)}, {P_RESONANCE, forShare(0.1f)}, {P_SLOPE, 1}, {P_KEY_FOLLOW, forShare(0.8f)},
			{P_A2, 0.f}, {P_D2, forDecay(5.f)}, {P_S2, 0.75f}, {P_R2, forDecay(0.35f)},
			{P_PORTAMENTO, 0.35f}, {P_PORTA_MODE, PORTA_ON},
			{P_BEND_VCO1_SW, 0}, {P_BEND_VCO2_SW, 1}, {P_BEND_VCO, 0.75f},
			{P_VCA_LEVEL, 0.8f},
		}},
		// Hold a chord: the arpeggio plays it upwards over two octaves, in the
		// order in which the keys went down.
		{"11_Arpeggio", {
			{P_ARP_MODE, ARP_UP}, {P_ARP_RANGE, 2}, {P_ARP_RATE, forArp(9.67f)}, {P_ASSIGN, POLY2},
			{P_VCO1_WAVE, W1_PULSE}, {P_VCO2_WAVE, W2_SAW}, {P_VCO2_RANGE, semis(12)}, {P_SOURCE_MIX, 0.3f},
			{P_PWM, forShare(0.45f)}, {P_PWM_MODE, PWM_MANUAL},
			{P_CUTOFF, forCutoff(420.f)}, {P_RESONANCE, forShare(0.4f)}, {P_SLOPE, 1}, {P_VCF_ENV, forShare(0.45f)}, {P_VCF_ENV_SEL, 0},
			{P_KEY_FOLLOW, forShare(0.7f)},
			{P_A1, 0.f}, {P_D1, forDecay(0.22f)}, {P_S1, 0.f}, {P_R1, forDecay(0.2f)},
			{P_A2, 0.f}, {P_D2, forDecay(0.6f)}, {P_S2, 0.f}, {P_R2, forDecay(0.3f)},
			{P_VCA_LEVEL, 0.7f},
		}},
	};
	return presets;
}

}  // namespace jupiter8
