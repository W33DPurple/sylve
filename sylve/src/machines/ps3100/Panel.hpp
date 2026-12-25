// The front panel as a list: one entry per knob, switch and selector, with its
// range and where it stands in the "normal setting" of the owner's manual
// [Manual, fig. 2], which is how the module starts. The Rack module, the
// preset generator (tools/make_presets.cpp), the renders and the tests all
// read the panel through this file, so that an id means the same thing
// everywhere. Free of <rack.hpp>.
//
// The ids follow one another in pages of eight, for the eight encoders of a
// controller: filters and envelope; resonators and amplitude modulator;
// signal generators; the two modulations and MG1; sample and hold and the
// general envelope generator; its switches, the VCAs and the voltage
// processors; balance, volumes and the manual controller; then the twelve
// TEMPERAMENT ADJUST knobs from C to B.
#pragma once
#include "Synth.hpp"

namespace ps3100 {

// Ids are in saved patches and in the presets: new ones go at the end.
enum ParamId {
	// Dynamic low-pass filters, envelope modifiers
	CUTOFF_PARAM,
	PEAK_PARAM,
	EXPAND_PARAM,
	KBD_F_BAL_PARAM,
	ATTACK_PARAM,
	DECAY_PARAM,
	SUSTAIN_PARAM,
	RELEASE_PARAM,
	// Resonators, amplitude modulator
	RESO_INT_PARAM,
	RESO_1_PARAM,
	RESO_2_PARAM,
	RESO_3_PARAM,
	RESO_MG2_PARAM,
	RESO_EXT_PARAM,
	AM_PARAM,
	AM_ON_PARAM,
	// Signal generators
	WAVE_PARAM,
	PWM_INT_PARAM,
	SCALE_PARAM,
	COARSE_PARAM,
	FINE_PARAM,
	MG2_FREQ_PARAM,
	ENSEMBLE_PARAM,
	HOLD_PARAM,
	// Frequency modulation, cutoff modulation, MG1
	FM_ON_PARAM,
	FM_POLARITY_PARAM,
	FM_MG1_PARAM,
	FM_EXT_PARAM,
	FCM_ON_PARAM,
	FCM_MG1_PARAM,
	FCM_EXT_PARAM,
	MG1_FREQ_PARAM,
	// MG1, sample and hold, general envelope generator
	MG1_WAVE_PARAM,
	MVCA_SELECT_PARAM,
	SH_CLOCK_PARAM,
	SH_SYNCHRO_PARAM,
	KBD_TRIG_PARAM,
	GEG_DELAY_PARAM,
	GEG_ATTACK_PARAM,
	GEG_RELEASE_PARAM,
	// Its switches, the VCAs, the voltage processors
	GEG_AUTO_PARAM,
	GEG_POLARITY_PARAM,
	VCA1_ON_PARAM,
	VCA2_ON_PARAM,
	VP1_A_PARAM,
	VP1_B_PARAM,
	VP2_A_PARAM,
	VP2_B_PARAM,
	// Balance, volumes, manual controller
	VP2_SELECT_PARAM,
	KBD_BAL_PARAM,
	FINAL_VOL_PARAM,
	PHONE_VOL_PARAM,
	DIRECT_VOL_PARAM,
	WHEEL_PARAM,
	MOMENTARY_PARAM,
	PHASE_RESET_PARAM,  // added for Rack
	// Temperament adjust, C to G
	TEMPER_PARAM,
	// ... G# to B
	DRIFT_PARAM = TEMPER_PARAM + 12,  // added for Rack
	PARAMS_LEN
};

enum ParamKind {
	KNOB,     // continuous
	SWITCH,   // whole positions, from the bottom of the panel to the top (from
	          // left to right for a horizontal switch, clockwise for a selector)
};

struct ParamInfo {
	const char* name;  // short: it is what a controller shows
	int kind;
	float min, max, init;
	bool preset;       // part of a sound: written in the presets
};

// The normal setting: "all modulation functions are disconnected to produce a
// basic organ tone" [Manual, fig. 2]. Sawtooth on 8', the filters open, the
// envelope as an organ, DAMPED, the three resonators at mid travel and their
// intensity at 0.
static const ParamInfo kPanel[PARAMS_LEN] = {
	{"Cutoff", KNOB, 0.f, 1.f, 1.f, true},
	{"Peak", KNOB, 0.f, 1.f, 0.f, true},
	{"Expand", KNOB, 0.f, 1.f, 0.f, true},
	{"Kbd Filter Bal", KNOB, -1.f, 1.f, 0.f, true},
	{"Attack", KNOB, 0.f, 1.f, 0.f, true},
	{"Decay", KNOB, 0.f, 1.f, 0.f, true},
	{"Sustain", KNOB, 0.f, 1.f, 1.f, true},
	{"Release", SWITCH, 0.f, 2.f, 2.f, true},

	{"Reso Intensity", KNOB, 0.f, 1.f, 0.f, true},
	{"Reso 1", KNOB, 0.f, 1.f, 0.5f, true},
	{"Reso 2", KNOB, 0.f, 1.f, 0.5f, true},
	{"Reso 3", KNOB, 0.f, 1.f, 0.5f, true},
	{"Reso by MG2", SWITCH, 0.f, 1.f, 0.f, true},
	{"Reso Ext Mod", KNOB, 0.f, 1.f, 0.f, true},
	{"AM Intensity", KNOB, 0.f, 1.f, 0.f, true},
	{"AM On", SWITCH, 0.f, 1.f, 0.f, true},

	{"Wave Form", SWITCH, 0.f, 5.f, 1.f, true},
	{"PWM Intensity", KNOB, 0.f, 1.f, 0.f, true},
	{"Scale", SWITCH, 0.f, 3.f, 1.f, true},
	{"Coarse", KNOB, -1.f, 1.f, 0.f, true},
	{"Fine", KNOB, -1.f, 1.f, 0.f, true},
	{"MG2 Freq", KNOB, 0.f, 1.f, 0.f, true},
	{"Ensemble", SWITCH, 0.f, 1.f, 0.f, true},
	{"Hold", SWITCH, 0.f, 1.f, 0.f, true},

	{"FM On", SWITCH, 0.f, 1.f, 0.f, true},
	{"FM Polarity", SWITCH, 0.f, 1.f, 1.f, true},
	{"FM MG1 Int", KNOB, 0.f, 1.f, 0.f, true},
	{"FM GEG/Ext Int", KNOB, 0.f, 1.f, 0.f, true},
	{"FcM On", SWITCH, 0.f, 1.f, 0.f, true},
	{"FcM MG1 Int", KNOB, 0.f, 1.f, 0.f, true},
	{"FcM GEG/Ext Int", KNOB, 0.f, 1.f, 0.f, true},
	{"MG1 Freq", KNOB, 0.f, 1.f, 0.f, true},

	{"MG1 Wave", SWITCH, 0.f, 5.f, 0.f, true},
	{"MVCA Source", SWITCH, 0.f, 1.f, 0.f, true},
	{"S/H Clock", KNOB, 0.f, 1.f, 0.f, true},
	{"S/H Synchro", SWITCH, 0.f, 1.f, 0.f, true},
	{"Kbd Trig Select", SWITCH, 0.f, 5.f, 0.f, true},
	{"GEG Delay", KNOB, 0.f, 1.f, 0.f, true},
	{"GEG Attack", KNOB, 0.f, 1.f, 0.f, true},
	{"GEG Release", KNOB, 0.f, 1.f, 0.f, true},

	{"GEG Auto", SWITCH, 0.f, 1.f, 0.f, true},
	{"GEG Polarity", SWITCH, 0.f, 1.f, 1.f, true},
	{"VCA1 On", SWITCH, 0.f, 1.f, 0.f, true},
	{"VCA2 On", SWITCH, 0.f, 1.f, 0.f, true},
	{"VP1 Limiter A", KNOB, -1.f, 1.f, 0.f, true},
	{"VP1 Limiter B", KNOB, -1.f, 1.f, 0.f, true},
	{"VP2 Limiter A", KNOB, -1.f, 1.f, 0.f, true},
	{"VP2 Limiter B", KNOB, -1.f, 1.f, 0.f, true},

	{"VP2 Input", SWITCH, 0.f, 1.f, 1.f, true},
	{"Kbd Volume Bal", KNOB, -1.f, 1.f, 0.f, true},
	{"Final Volume", KNOB, 0.f, 1.f, 0.5f, true},
	{"Phone Volume", KNOB, 0.f, 1.f, 0.5f, false},
	{"Direct Volume", KNOB, 0.f, 1.f, 0.5f, false},
	{"Control Wheel", KNOB, -1.f, 1.f, 0.f, false},
	{"Momentary", SWITCH, 0.f, 1.f, 0.f, false},
	{"Phase Reset", SWITCH, 0.f, 1.f, 0.f, true},

	{"Temper C", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper C#", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper D", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper D#", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper E", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper F", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper F#", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper G", KNOB, -1.f, 1.f, 0.f, true},

	{"Temper G#", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper A", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper A#", KNOB, -1.f, 1.f, 0.f, true},
	{"Temper B", KNOB, -1.f, 1.f, 0.f, true},
	{"Drift", KNOB, 0.f, 1.f, 0.f, true},
};

/** The panel in its normal setting. */
inline void panelInit(float* values) {
	for (int i = 0; i < PARAMS_LEN; i++)
		values[i] = kPanel[i].init;
}

/** The positions of the knobs and switches, as the engine wants them. */
inline void readPanel(const float* v, Params& p) {
	auto sw = [&](int id) { return (int) std::lround(clampf(v[id], kPanel[id].min, kPanel[id].max)); };
	auto on = [&](int id) { return v[id] > 0.5f; };
	for (int i = 0; i < 12; i++)
		p.temper[i] = v[TEMPER_PARAM + i];
	p.wave = sw(WAVE_PARAM);                    // TRI, SAW, REC 1:1, REC 1:2, PULSE, PWM
	p.pwmInt = v[PWM_INT_PARAM];
	p.fine = v[FINE_PARAM];
	p.coarse = v[COARSE_PARAM];
	p.scale = sw(SCALE_PARAM);                  // 16', 8', 4', 2'
	p.fmReverse = !on(FM_POLARITY_PARAM);       // R below, N above
	p.fmOn = on(FM_ON_PARAM);
	p.fmMg1 = v[FM_MG1_PARAM];
	p.fmExt = v[FM_EXT_PARAM];
	p.cutoff = v[CUTOFF_PARAM];
	p.peak = v[PEAK_PARAM];
	p.filterBalance = v[KBD_F_BAL_PARAM];
	p.expand = v[EXPAND_PARAM];
	p.fcmOn = on(FCM_ON_PARAM);
	p.fcmMg1 = v[FCM_MG1_PARAM];
	p.fcmExt = v[FCM_EXT_PARAM];
	p.attack = v[ATTACK_PARAM];
	p.decay = v[DECAY_PARAM];
	p.sustain = v[SUSTAIN_PARAM];
	p.release = sw(RELEASE_PARAM);              // RELEASE, HALF DAMPED, DAMPED
	p.hold = on(HOLD_PARAM);
	p.resoInt = v[RESO_INT_PARAM];
	for (int i = 0; i < 3; i++)
		p.reso[i] = v[RESO_1_PARAM + i];
	p.resoByMg2 = on(RESO_MG2_PARAM);
	p.resoExt = v[RESO_EXT_PARAM];
	p.am = v[AM_PARAM];
	p.amOn = on(AM_ON_PARAM);
	p.ensemble = on(ENSEMBLE_PARAM);
	p.vca1On = on(VCA1_ON_PARAM);
	p.vca2On = on(VCA2_ON_PARAM);
	p.volumeBalance = v[KBD_BAL_PARAM];
	p.finalVolume = v[FINAL_VOL_PARAM];
	p.phoneVolume = v[PHONE_VOL_PARAM];
	p.directVolume = v[DIRECT_VOL_PARAM];
	p.mg1Wave = sw(MG1_WAVE_PARAM);             // TRI, SAW I, SAW II, REC, PINK, WHITE
	p.mg1Freq = v[MG1_FREQ_PARAM];
	p.mg2Freq = v[MG2_FREQ_PARAM];
	p.shClock = v[SH_CLOCK_PARAM];
	p.shSynchro = on(SH_SYNCHRO_PARAM);
	p.mvcaFromSh = on(MVCA_SELECT_PARAM);       // MG1 below, S/H above
	p.kbdTrig = sw(KBD_TRIG_PARAM);             // OFF, 1 .. 5
	p.gegDelay = v[GEG_DELAY_PARAM];
	p.gegAttack = v[GEG_ATTACK_PARAM];
	p.gegRelease = v[GEG_RELEASE_PARAM];
	p.gegAuto = on(GEG_AUTO_PARAM);
	p.gegFalling = !on(GEG_POLARITY_PARAM);     // falling to 0 V below, rising to 0 V above
	p.vp1A = v[VP1_A_PARAM];
	p.vp1B = v[VP1_B_PARAM];
	p.vp2A = v[VP2_A_PARAM];
	p.vp2B = v[VP2_B_PARAM];
	p.vp2FromVp1 = !on(VP2_SELECT_PARAM);       // the VP1 input on the left, its own on the right
	p.wheel = v[WHEEL_PARAM];
	p.momentary = on(MOMENTARY_PARAM);
	p.phaseReset = on(PHASE_RESET_PARAM);
	p.drift = v[DRIFT_PARAM];
}

}  // namespace ps3100
