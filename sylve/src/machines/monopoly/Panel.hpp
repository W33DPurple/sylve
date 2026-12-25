// The front panel as a list: one entry per knob, switch, button and wheel,
// with its range and where it stands when the machine is switched on. The Rack
// module, the preset generator (tools/make_presets.cpp), the renders and the
// tests all read the panel through this file, so that an id means the same
// thing everywhere. Free of <rack.hpp>.
//
// The ids follow one another in pages of eight, for the eight encoders of a
// controller: filter and its envelope; amplifier envelope and the four
// levels; waveforms and octaves; tuning; EFFECTS and pulse width; modulation
// generators and wheels' routing; keys and arpeggiator; wheels and output.
#pragma once
#include "Synth.hpp"

namespace monopoly {

// Ids are in saved patches and in the presets: new ones go at the end.
enum ParamId {
	// VCF, VCF EG
	CUTOFF_PARAM,
	RESONANCE_PARAM,
	EG_INT_PARAM,
	KBD_TRACK_PARAM,
	FILTER_A_PARAM,
	FILTER_D_PARAM,
	FILTER_S_PARAM,
	FILTER_R_PARAM,
	// VCA EG, levels
	AMP_A_PARAM,
	AMP_D_PARAM,
	AMP_S_PARAM,
	AMP_R_PARAM,
	LEVEL_1_PARAM,
	LEVEL_2_PARAM,
	LEVEL_3_PARAM,
	LEVEL_4_PARAM,
	// VCO bank
	WAVE_1_PARAM,
	WAVE_2_PARAM,
	WAVE_3_PARAM,
	WAVE_4_PARAM,
	OCTAVE_1_PARAM,
	OCTAVE_2_PARAM,
	OCTAVE_3_PARAM,
	OCTAVE_4_PARAM,
	// Noise, tuning
	NOISE_PARAM,
	TUNE_2_PARAM,
	TUNE_3_PARAM,
	TUNE_4_PARAM,
	DETUNE_PARAM,
	PORTAMENTO_PARAM,
	TRANSPOSE_PARAM,
	MASTER_TUNE_PARAM,
	// EFFECTS, pulse width
	EFFECTS_PARAM,
	EFFECT_MODE_PARAM,
	SINGLE_PARAM,
	XMOD_PARAM,
	FREQ_MOD_PARAM,
	FREQ_MOD_SOURCE_PARAM,
	PW_PARAM,
	PWM_INT_PARAM,
	// Modulation generators, wheels' routing
	PWM_SOURCE_PARAM,
	MG1_FREQ_PARAM,
	MG1_WAVE_PARAM,
	MG2_FREQ_PARAM,
	BEND_INT_PARAM,
	BEND_DEST_PARAM,
	MG_INT_PARAM,
	MG_DEST_PARAM,
	// Keys, arpeggiator
	KEY_ASSIGN_PARAM,
	HOLD_PARAM,
	TRIGGER_PARAM,
	AUTO_DAMP_PARAM,
	ARP_PARAM,
	ARP_MODE_PARAM,
	ARP_RANGE_PARAM,
	PHASE_RESET_PARAM,  // added for Rack
	// Wheels, output
	BEND_WHEEL_PARAM,
	MG_WHEEL_PARAM,
	VOLUME_PARAM,
	OUTPUT_PARAM,
	PARAMS_LEN
};

enum ParamKind {
	KNOB,     // continuous
	SWITCH,   // whole positions, from the bottom of the panel to the top (or
	          // from left to right for a selector and for the buttons)
};

struct ParamInfo {
	const char* name;  // short: it is what a controller shows
	int kind;
	float min, max, init;
	bool preset;       // part of a sound: written in the presets
};

// Switched on, the machine is blank: the four VCOs on the sawtooth at 8', all
// at 10 and in unison, the filter open, both envelopes as an organ, no
// modulation, no effect.
static const ParamInfo kPanel[PARAMS_LEN] = {
	{"Cutoff", KNOB, 0.f, 1.f, 1.f, true},
	{"Resonance", KNOB, 0.f, 1.f, 0.f, true},
	{"EG Intensity", KNOB, -1.f, 1.f, 0.f, true},
	{"Kbd Track", KNOB, 0.f, 1.f, 0.f, true},
	{"VCF Attack", KNOB, 0.f, 1.f, 0.f, true},
	{"VCF Decay", KNOB, 0.f, 1.f, 0.f, true},
	{"VCF Sustain", KNOB, 0.f, 1.f, 1.f, true},
	{"VCF Release", KNOB, 0.f, 1.f, 0.f, true},

	{"VCA Attack", KNOB, 0.f, 1.f, 0.f, true},
	{"VCA Decay", KNOB, 0.f, 1.f, 0.f, true},
	{"VCA Sustain", KNOB, 0.f, 1.f, 1.f, true},
	{"VCA Release", KNOB, 0.f, 1.f, 0.f, true},
	{"VCO1 Level", KNOB, 0.f, 1.f, 1.f, true},
	{"VCO2 Level", KNOB, 0.f, 1.f, 1.f, true},
	{"VCO3 Level", KNOB, 0.f, 1.f, 1.f, true},
	{"VCO4 Level", KNOB, 0.f, 1.f, 1.f, true},

	{"VCO1 Wave", SWITCH, 0.f, 3.f, 1.f, true},
	{"VCO2 Wave", SWITCH, 0.f, 3.f, 1.f, true},
	{"VCO3 Wave", SWITCH, 0.f, 3.f, 1.f, true},
	{"VCO4 Wave", SWITCH, 0.f, 3.f, 1.f, true},
	{"VCO1 Octave", SWITCH, 0.f, 3.f, 1.f, true},
	{"VCO2 Octave", SWITCH, 0.f, 3.f, 1.f, true},
	{"VCO3 Octave", SWITCH, 0.f, 3.f, 1.f, true},
	{"VCO4 Octave", SWITCH, 0.f, 3.f, 1.f, true},

	{"Noise Level", KNOB, 0.f, 1.f, 0.f, true},
	{"VCO2 Tune", KNOB, -1.f, 1.f, 0.f, true},
	{"VCO3 Tune", KNOB, -1.f, 1.f, 0.f, true},
	{"VCO4 Tune", KNOB, -1.f, 1.f, 0.f, true},
	{"Detune", KNOB, 0.f, 1.f, 0.f, true},
	{"Portamento", KNOB, 0.f, 1.f, 0.f, true},
	{"Transpose", SWITCH, 0.f, 2.f, 1.f, true},
	{"Master Tune", KNOB, -1.f, 1.f, 0.f, false},

	{"Effects", SWITCH, 0.f, 1.f, 0.f, true},
	{"Effect Mode", SWITCH, 0.f, 2.f, 2.f, true},
	{"Single/Double", SWITCH, 0.f, 1.f, 1.f, true},
	{"X-Mod", KNOB, 0.f, 1.f, 0.f, true},
	{"Freq Mod", KNOB, 0.f, 1.f, 0.f, true},
	{"Freq Mod Src", SWITCH, 0.f, 1.f, 1.f, true},
	{"PW", KNOB, 0.f, 1.f, 0.5f, true},
	{"PWM Intensity", KNOB, 0.f, 1.f, 0.f, true},

	{"PWM Source", SWITCH, 0.f, 2.f, 1.f, true},
	{"MG1 Freq", KNOB, 0.f, 1.f, 0.5f, true},
	{"MG1 Wave", SWITCH, 0.f, 3.f, 0.f, true},
	{"MG2 Freq", KNOB, 0.f, 1.f, 0.5f, true},
	{"Bend Intensity", KNOB, 0.f, 1.f, 0.5f, true},
	{"Bend Dest", SWITCH, 0.f, 2.f, 1.f, true},
	{"MG1 Intensity", KNOB, 0.f, 1.f, 0.5f, true},
	{"MG1 Dest", SWITCH, 0.f, 2.f, 1.f, true},

	{"Key Assign", SWITCH, 0.f, 3.f, 1.f, true},
	{"Hold", SWITCH, 0.f, 1.f, 0.f, true},
	{"Trigger", SWITCH, 0.f, 1.f, 0.f, true},
	{"Auto Damp", SWITCH, 0.f, 1.f, 1.f, true},
	{"Arpeggio", SWITCH, 0.f, 2.f, 0.f, true},
	{"Arp Mode", SWITCH, 0.f, 2.f, 2.f, true},
	{"Arp Range", SWITCH, 0.f, 2.f, 0.f, true},
	{"Phase Reset", SWITCH, 0.f, 1.f, 0.f, true},

	{"Bend Wheel", KNOB, -1.f, 1.f, 0.f, false},
	{"MG1 Wheel", KNOB, 0.f, 1.f, 0.f, false},
	{"Volume", KNOB, 0.f, 1.f, 1.f, false},
	{"Output", SWITCH, 0.f, 2.f, 2.f, false},
};

/** The panel as it is when the machine is switched on. */
inline void panelInit(float* values) {
	for (int i = 0; i < PARAMS_LEN; i++)
		values[i] = kPanel[i].init;
}

/** The positions of the knobs and switches, as the engine wants them. */
inline void readPanel(const float* v, Params& p) {
	auto sw = [&](int id) { return (int) std::lround(clampf(v[id], kPanel[id].min, kPanel[id].max)); };
	auto on = [&](int id) { return v[id] > 0.5f; };
	for (int i = 0; i < kVcos; i++) {
		// WAVEFORM, from left to right: triangle, sawtooth, PWM, PW. OCTAVE:
		// 16', 8', 4', 2'.
		p.waveform[i] = sw(WAVE_1_PARAM + i);
		p.octave[i] = sw(OCTAVE_1_PARAM + i);
		p.level[i] = v[LEVEL_1_PARAM + i];
	}
	p.tune[0] = 0.f;
	p.tune[1] = v[TUNE_2_PARAM];
	p.tune[2] = v[TUNE_3_PARAM];
	p.tune[3] = v[TUNE_4_PARAM];
	p.noise = v[NOISE_PARAM];
	p.masterTune = v[MASTER_TUNE_PARAM];
	p.detune = v[DETUNE_PARAM];
	p.portamento = v[PORTAMENTO_PARAM];
	p.transpose = sw(TRANSPOSE_PARAM);          // DOWN, NORMAL, UP
	p.cutoff = v[CUTOFF_PARAM];
	p.resonance = v[RESONANCE_PARAM];
	p.egIntensity = v[EG_INT_PARAM];
	p.kbdTrack = v[KBD_TRACK_PARAM];
	p.filterA = v[FILTER_A_PARAM];
	p.filterD = v[FILTER_D_PARAM];
	p.filterS = v[FILTER_S_PARAM];
	p.filterR = v[FILTER_R_PARAM];
	p.ampA = v[AMP_A_PARAM];
	p.ampD = v[AMP_D_PARAM];
	p.ampS = v[AMP_S_PARAM];
	p.ampR = v[AMP_R_PARAM];
	p.multiple = !on(TRIGGER_PARAM);            // MULTIPLE, SINGLE
	p.autoDamp = on(AUTO_DAMP_PARAM);           // OFF, ON
	p.mg1Freq = v[MG1_FREQ_PARAM];
	p.mg1Wave = sw(MG1_WAVE_PARAM);
	p.mg2Freq = v[MG2_FREQ_PARAM];
	p.pwmSource = sw(PWM_SOURCE_PARAM);         // MG2, MG1, VCF EG
	p.pwmIntensity = v[PWM_INT_PARAM];
	p.pw = v[PW_PARAM];
	p.effects = on(EFFECTS_PARAM);
	p.effectMode = sw(EFFECT_MODE_PARAM);       // X-MOD, S&X, SYNC
	p.single = on(SINGLE_PARAM);                // DOUBLE, SINGLE
	p.xmod = v[XMOD_PARAM];
	p.freqMod = v[FREQ_MOD_PARAM];
	p.freqModEg = on(FREQ_MOD_SOURCE_PARAM);    // MG1, VCF EG
	p.keyMode = sw(KEY_ASSIGN_PARAM);           // CHORD MEMORY, UNISON, UNISON/SHARE, POLY
	p.hold = on(HOLD_PARAM);
	p.arp = sw(ARP_PARAM);                      // OFF, ON, LATCH
	p.arpMode = sw(ARP_MODE_PARAM);             // UP/DOWN, DOWN, UP
	p.arpRange = sw(ARP_RANGE_PARAM);           // 1 OCT, 2 OCT, FULL
	p.bend = v[BEND_WHEEL_PARAM];
	p.mgWheel = v[MG_WHEEL_PARAM];
	p.bendIntensity = v[BEND_INT_PARAM];
	p.mgIntensity = v[MG_INT_PARAM];
	p.bendDest = sw(BEND_DEST_PARAM);           // VCF, PITCH, VCO1/SLAVE VCO
	p.mgDest = sw(MG_DEST_PARAM);
	p.volume = v[VOLUME_PARAM];
	p.output = sw(OUTPUT_PARAM);                // OFF, LOW, HIGH
	p.phaseReset = on(PHASE_RESET_PARAM);
}

}  // namespace monopoly
