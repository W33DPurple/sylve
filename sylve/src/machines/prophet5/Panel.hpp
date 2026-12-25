// The front panel as a list: one entry per knob, switch and wheel, with its
// range and where it stands when the module is created. The Rack module, the
// preset generator (tools/make_presets.cpp), the renders and the tests all
// read the panel through this file, so that an id means the same thing
// everywhere. Free of <rack.hpp>.
#pragma once
#include "Synth.hpp"

namespace prophet5 {

// Ids are in saved patches and in the presets: new ones go at the end. They
// are ordered by pages of eight, for a controller with eight encoders:
// oscillator A and mixer, oscillator B, filter, amplifier, modulation
// sources, modulation destinations, master, program select.
enum ParamId {
	// OSCILLATOR A, MIXER
	FREQ_A_PARAM,
	SAW_A_PARAM,
	PULSE_A_PARAM,
	PW_A_PARAM,
	SYNC_PARAM,
	MIX_A_PARAM,
	MIX_B_PARAM,
	MIX_NOISE_PARAM,
	// OSCILLATOR B
	FREQ_B_PARAM,
	FINE_B_PARAM,
	SAW_B_PARAM,
	TRI_B_PARAM,
	PULSE_B_PARAM,
	PW_B_PARAM,
	LO_FREQ_PARAM,
	KBD_B_PARAM,
	// FILTER
	CUTOFF_PARAM,
	RESONANCE_PARAM,
	ENV_AMOUNT_PARAM,
	FILTER_KBD_PARAM,
	FILTER_A_PARAM,
	FILTER_D_PARAM,
	FILTER_S_PARAM,
	FILTER_R_PARAM,
	// AMPLIFIER, RELEASE, UNISON, GLIDE, VOLUME
	AMP_A_PARAM,
	AMP_D_PARAM,
	AMP_S_PARAM,
	AMP_R_PARAM,
	RELEASE_PARAM,
	UNISON_PARAM,
	GLIDE_PARAM,
	VOLUME_PARAM,
	// LFO, WHEEL-MOD and POLY-MOD: the sources
	LFO_FREQ_PARAM,
	LFO_SAW_PARAM,
	LFO_TRI_PARAM,
	LFO_SQUARE_PARAM,
	WMOD_MIX_PARAM,
	MOD_WHEEL_PARAM,
	PMOD_ENV_PARAM,
	PMOD_OSCB_PARAM,
	// WHEEL-MOD and POLY-MOD: the destinations
	WMOD_FREQ_A_PARAM,
	WMOD_FREQ_B_PARAM,
	WMOD_PW_A_PARAM,
	WMOD_PW_B_PARAM,
	WMOD_FILTER_PARAM,
	PMOD_FREQ_A_PARAM,
	PMOD_PW_A_PARAM,
	PMOD_FILTER_PARAM,
	// Master and programmer
	PITCH_WHEEL_PARAM,
	MASTER_TUNE_PARAM,
	PHASE_RESET_PARAM,  // added for Rack
	A440_PARAM,
	TUNE_PARAM,
	PRESET_PARAM,
	RECORD_PARAM,
	BANK_PARAM,
	// PROGRAM SELECT 1 to 8
	PROGRAM_PARAM,
	PROGRAM_LAST_PARAM = PROGRAM_PARAM + 7,
	PARAMS_LEN
};

enum ParamKind {
	KNOB,     // continuous
	STEPS,    // a knob with whole positions
	SWITCH,   // a push switch that stays: 0 off, 1 on (its LED lit)
	BUTTON,   // a push switch that does not
};

struct ParamInfo {
	const char* name;  // short: it is what a controller shows
	int kind;
	float min, max, init;
	// A black knob or switch: part of a sound, recorded in a program of the
	// machine and written in the presets. (PHASE RESET, added, is one too.)
	bool preset;
};

// Created, the module is blank: one sawtooth, filter and amplifier open, no
// modulation, both oscillators "up two octaves", the "normal keyboard range"
// [Tech 4-1]. The machine itself comes up on its program 1-1.
static const ParamInfo kPanel[PARAMS_LEN] = {
	{"OscA Freq", STEPS, 0.f, 48.f, 24.f, true},
	{"OscA Saw", SWITCH, 0.f, 1.f, 1.f, true},
	{"OscA Pulse", SWITCH, 0.f, 1.f, 0.f, true},
	{"OscA PW", KNOB, 0.f, 1.f, 0.475f, true},
	{"OscA Sync", SWITCH, 0.f, 1.f, 0.f, true},
	{"Mix OscA", KNOB, 0.f, 1.f, 1.f, true},
	{"Mix OscB", KNOB, 0.f, 1.f, 0.f, true},
	{"Mix Noise", KNOB, 0.f, 1.f, 0.f, true},
	{"OscB Freq", STEPS, 0.f, 48.f, 24.f, true},
	{"OscB Fine", KNOB, 0.f, 1.f, 0.f, true},
	{"OscB Saw", SWITCH, 0.f, 1.f, 1.f, true},
	{"OscB Tri", SWITCH, 0.f, 1.f, 0.f, true},
	{"OscB Pulse", SWITCH, 0.f, 1.f, 0.f, true},
	{"OscB PW", KNOB, 0.f, 1.f, 0.475f, true},
	{"OscB LoFreq", SWITCH, 0.f, 1.f, 0.f, true},
	{"OscB Kbd", SWITCH, 0.f, 1.f, 1.f, true},
	{"Cutoff", KNOB, 0.f, 1.f, 1.f, true},
	{"Resonance", KNOB, 0.f, 1.f, 0.f, true},
	{"Env Amount", KNOB, 0.f, 1.f, 0.f, true},
	{"Filter Kbd", SWITCH, 0.f, 1.f, 1.f, true},
	{"Filter Attack", KNOB, 0.f, 1.f, 0.f, true},
	{"Filter Decay", KNOB, 0.f, 1.f, 0.f, true},
	{"Filter Sustain", KNOB, 0.f, 1.f, 1.f, true},
	{"Filter Release", KNOB, 0.f, 1.f, 0.f, true},
	{"Amp Attack", KNOB, 0.f, 1.f, 0.f, true},
	{"Amp Decay", KNOB, 0.f, 1.f, 0.f, true},
	{"Amp Sustain", KNOB, 0.f, 1.f, 1.f, true},
	{"Amp Release", KNOB, 0.f, 1.f, 0.f, true},
	{"Release", SWITCH, 0.f, 1.f, 1.f, true},
	{"Unison", SWITCH, 0.f, 1.f, 0.f, true},
	{"Glide", KNOB, 0.f, 1.f, 0.f, true},
	{"Volume", KNOB, 0.f, 1.f, 1.f, false},
	{"LFO Freq", KNOB, 0.f, 1.f, 0.6f, true},
	{"LFO Saw", SWITCH, 0.f, 1.f, 0.f, true},
	{"LFO Tri", SWITCH, 0.f, 1.f, 1.f, true},
	{"LFO Square", SWITCH, 0.f, 1.f, 0.f, true},
	{"WMod Source", KNOB, 0.f, 1.f, 0.f, true},
	{"Mod Wheel", KNOB, 0.f, 1.f, 0.f, false},
	{"PMod FiltEnv", KNOB, 0.f, 1.f, 0.f, true},
	{"PMod OscB", KNOB, 0.f, 1.f, 0.f, true},
	{"WMod>FreqA", SWITCH, 0.f, 1.f, 0.f, true},
	{"WMod>FreqB", SWITCH, 0.f, 1.f, 0.f, true},
	{"WMod>PWA", SWITCH, 0.f, 1.f, 0.f, true},
	{"WMod>PWB", SWITCH, 0.f, 1.f, 0.f, true},
	{"WMod>Filter", SWITCH, 0.f, 1.f, 0.f, true},
	{"PMod>FreqA", SWITCH, 0.f, 1.f, 0.f, true},
	{"PMod>PWA", SWITCH, 0.f, 1.f, 0.f, true},
	{"PMod>Filter", SWITCH, 0.f, 1.f, 0.f, true},
	{"Pitch Wheel", KNOB, -1.f, 1.f, 0.f, false},
	{"Master Tune", KNOB, 0.f, 1.f, kMasterTuneCentre, false},
	{"Phase Reset", SWITCH, 0.f, 1.f, 0.f, true},
	{"A-440", SWITCH, 0.f, 1.f, 0.f, false},
	{"Tune", BUTTON, 0.f, 1.f, 0.f, false},
	{"Preset", SWITCH, 0.f, 1.f, 0.f, false},
	{"Record", SWITCH, 0.f, 1.f, 0.f, false},
	{"Bank Select", BUTTON, 0.f, 1.f, 0.f, false},
	{"Program 1", BUTTON, 0.f, 1.f, 0.f, false},
	{"Program 2", BUTTON, 0.f, 1.f, 0.f, false},
	{"Program 3", BUTTON, 0.f, 1.f, 0.f, false},
	{"Program 4", BUTTON, 0.f, 1.f, 0.f, false},
	{"Program 5", BUTTON, 0.f, 1.f, 0.f, false},
	{"Program 6", BUTTON, 0.f, 1.f, 0.f, false},
	{"Program 7", BUTTON, 0.f, 1.f, 0.f, false},
	{"Program 8", BUTTON, 0.f, 1.f, 0.f, false},
};

/** The panel as it is when the module is created. */
inline void panelInit(float* values) {
	for (int i = 0; i < PARAMS_LEN; i++)
		values[i] = kPanel[i].init;
}

/** The positions of the knobs and switches, as the engine wants them. */
inline void readPanel(const float* v, Controls& c) {
	auto on = [&](int id) { return v[id] > 0.5f; };
	auto steps = [&](int id) { return (int) std::lround(clampf(v[id], kPanel[id].min, kPanel[id].max)); };
	c.freqA = steps(FREQ_A_PARAM);
	c.sawA = on(SAW_A_PARAM);
	c.pulseA = on(PULSE_A_PARAM);
	c.pwA = v[PW_A_PARAM];
	c.sync = on(SYNC_PARAM);
	c.mixA = v[MIX_A_PARAM];
	c.mixB = v[MIX_B_PARAM];
	c.mixNoise = v[MIX_NOISE_PARAM];
	c.freqB = steps(FREQ_B_PARAM);
	c.fine = v[FINE_B_PARAM];
	c.sawB = on(SAW_B_PARAM);
	c.triB = on(TRI_B_PARAM);
	c.pulseB = on(PULSE_B_PARAM);
	c.pwB = v[PW_B_PARAM];
	c.loFreq = on(LO_FREQ_PARAM);
	c.kbdB = on(KBD_B_PARAM);
	c.cutoff = v[CUTOFF_PARAM];
	c.resonance = v[RESONANCE_PARAM];
	c.envAmount = v[ENV_AMOUNT_PARAM];
	c.filterKbd = on(FILTER_KBD_PARAM);
	c.filterA = v[FILTER_A_PARAM];
	c.filterD = v[FILTER_D_PARAM];
	c.filterS = v[FILTER_S_PARAM];
	c.filterR = v[FILTER_R_PARAM];
	c.ampA = v[AMP_A_PARAM];
	c.ampD = v[AMP_D_PARAM];
	c.ampS = v[AMP_S_PARAM];
	c.ampR = v[AMP_R_PARAM];
	c.release = on(RELEASE_PARAM);
	c.unison = on(UNISON_PARAM);
	c.glide = v[GLIDE_PARAM];
	c.volume = v[VOLUME_PARAM];
	c.lfoFreq = v[LFO_FREQ_PARAM];
	c.lfoSaw = on(LFO_SAW_PARAM);
	c.lfoTri = on(LFO_TRI_PARAM);
	c.lfoSquare = on(LFO_SQUARE_PARAM);
	c.wmodMix = v[WMOD_MIX_PARAM];
	c.modWheel = v[MOD_WHEEL_PARAM];
	c.pmodEnv = v[PMOD_ENV_PARAM];
	c.pmodOscB = v[PMOD_OSCB_PARAM];
	c.wFreqA = on(WMOD_FREQ_A_PARAM);
	c.wFreqB = on(WMOD_FREQ_B_PARAM);
	c.wPwA = on(WMOD_PW_A_PARAM);
	c.wPwB = on(WMOD_PW_B_PARAM);
	c.wFilter = on(WMOD_FILTER_PARAM);
	c.pmodFreqA = on(PMOD_FREQ_A_PARAM);
	c.pmodPwA = on(PMOD_PW_A_PARAM);
	c.pmodFilter = on(PMOD_FILTER_PARAM);
	c.pitchWheel = v[PITCH_WHEEL_PARAM];
	c.masterTune = v[MASTER_TUNE_PARAM];
	c.phaseReset = on(PHASE_RESET_PARAM);
	c.a440 = on(A440_PARAM);
	c.tune = on(TUNE_PARAM);
}

// --- What a knob means, for the tooltips and the tests ---------------------------

/** Pole of the filters for a position of CUTOFF alone, KEYBOARD off: 8.2 Hz
to 8.4 kHz, ten octaves by semitones. The keyboard adds its own volts: the
key that is middle C adds two octaves. */
inline float cutoffKnobHz(float knob) {
	return kFilterHz0 * std::exp2(potVolts(knob));
}
/** Part of the cycle the pulse is high, percent. */
inline float pulsePercent(float knob) {
	return clampf(100.f * kPwGain * potVolts(knob) / 5.f, 0.f, 100.f);
}
/** Time constant of an envelope stage for a position of its knob. */
inline float envKnobTau(float knob) {
	return envTau(kPotSteps * kStep7 - potVolts(knob));
}
inline float attackKnobSeconds(float knob) {
	return attackSeconds(envKnobTau(knob));
}
/** Seconds the glide takes for an octave. */
inline float glideKnobSeconds(float knob) {
	return 1.f / glideRate(potVolts(knob));
}
/** Cents of the FINE knob. */
inline float fineCents(float knob) {
	return (float) std::lround(clampf(knob, 0.f, 1.f) * kPotSteps) * 100.f / 128.f;
}
/** Cents of MASTER TUNE. */
inline float masterTuneCents(float knob) {
	return 1200.f * masterTuneOct(knob);
}

// --- PROGRAMMER [Manual 1-3, 1-9, 2-1; Tech 2-9, 2-15] ---------------------------
// "Organized as 40 24-byte programs", five banks of eight: "the least-
// significant seven bits of each byte represents a pot setting ... while the
// MSB represents a switch setting". Here a program is the positions of every
// black knob and switch, the knobs on the 121 steps the machine reads them
// with. (Revision 3.2 has three such files; one is kept.)
static constexpr int kBanks = 5, kProgramsPerBank = 8;

struct Programmer {
	float memory[kBanks * kProgramsPerBank][PARAMS_LEN];
	int bank = 0, program = 0;  // what the display shows, from 0
	bool bankWas = false, programWas[kProgramsPerBank] = {};

	Programmer() {
		clear();
	}

	/** Every program blank: there are no factory programs in this module. */
	void clear() {
		for (auto& p : memory)
			panelInit(p);
		bank = program = 0;
	}

	/** A knob as a program remembers it. */
	static float stored(int id, float value) {
		const ParamInfo& info = kPanel[id];
		value = clampf(value, info.min, info.max);
		if (info.kind == KNOB)
			return (float) std::lround(value * kPotSteps) / kPotSteps;
		return std::round(value);
	}

	void record(int slot, const float* v) {
		for (int id = 0; id < PARAMS_LEN; id++)
			if (kPanel[id].preset)
				memory[slot][id] = stored(id, v[id]);
	}

	/** Looks at the switches of the PROGRAMMER and does what they ask. Returns
	true when it has written in `v`: a program recalled into the knobs (which,
	unlike those of the machine, then show it), or RECORD switched back off.

	PRESET on: a PROGRAM SELECT switch recalls that program of the bank shown.
	RECORD on: the next PROGRAM SELECT records the panel there instead, and
	RECORD goes off. BANK SELECT "steps through the file's five banks in
	order"; the sound does not change until a program is selected (est.).
	PRESET off (MANUAL): the PROGRAM SELECT switches do nothing (est.). */
	bool process(float* v) {
		bool wrote = false;
		bool bankNow = v[BANK_PARAM] > 0.5f;
		if (bankNow && !bankWas)
			bank = (bank + 1) % kBanks;
		bankWas = bankNow;
		for (int n = 0; n < kProgramsPerBank; n++) {
			bool down = v[PROGRAM_PARAM + n] > 0.5f;
			if (down && !programWas[n]) {
				int slot = bank * kProgramsPerBank + n;
				if (v[RECORD_PARAM] > 0.5f) {
					record(slot, v);
					v[RECORD_PARAM] = 0.f;
					program = n;
					wrote = true;
				}
				else if (v[PRESET_PARAM] > 0.5f) {
					for (int id = 0; id < PARAMS_LEN; id++)
						if (kPanel[id].preset)
							v[id] = memory[slot][id];
					program = n;
					wrote = true;
				}
			}
			programWas[n] = down;
		}
		return wrote;
	}
};

}  // namespace prophet5
