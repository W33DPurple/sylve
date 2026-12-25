// Virus B: the list of the Rack parameters, and how a set of their values
// becomes a sound. Free of <rack.hpp>: the module, the renders, the tests and
// the tool that writes the factory presets all read the parameters from here,
// so an id means the same thing everywhere.
//
// The values are those the machine shows: 0..127, or -64..+63 for the bipolar
// parameters, with their neutral point at 0 [Manual p.258-268]. A knob of Rack
// is continuous where the machine has 128 steps.
//
// The order is that of the pages of eight a controller will show:
//   1 oscillators        2 mixer             3 filters           4 filter envelope and modes
//   5 amplifier          6 second filter     7 oscillator menu   8 oscillator 3, keys, unison
//   9 LFO 1             10 LFO 2            11 velocity and wheel
// Ids are in saved patches and in the presets: add at the end, never move.
#pragma once
#include "Virus.hpp"

namespace virusb {

// X(id, name, minimum, maximum, default, steps)   steps: 1 = a switch
#define VIRUSB_PARAMS(X) \
	/* --- 1: oscillators (front panel) --- */ \
	X(OSC1_SHAPE, "Osc 1 Shape", 0.f, 127.f, 64.f, 0) \
	X(OSC1_PW, "Osc 1 PW", 0.f, 127.f, 0.f, 0) \
	X(OSC2_SHAPE, "Osc 2 Shape", 0.f, 127.f, 64.f, 0) \
	X(OSC2_PW, "Osc 2 PW", 0.f, 127.f, 0.f, 0) \
	X(OSC2_SEMI, "Osc 2 Semitone", -48.f, 48.f, 0.f, 1) \
	X(OSC2_DETUNE, "Osc 2 Detune", 0.f, 127.f, 0.f, 0) \
	X(FM_AMOUNT, "FM Amount", 0.f, 127.f, 0.f, 0) \
	X(SYNC, "Sync", 0.f, 1.f, 0.f, 1) \
	/* --- 2: mixer --- */ \
	X(OSC_BAL, "Osc Balance", -64.f, 63.f, -64.f, 0) \
	X(SUB_OSC, "Sub Osc", 0.f, 127.f, 0.f, 0) \
	X(OSC_VOL, "Osc Volume", -64.f, 63.f, 0.f, 0) \
	X(NOISE_VOL, "Noise Volume", 0.f, 127.f, 0.f, 0) \
	X(RING_MOD, "Ring Mod", 0.f, 127.f, 0.f, 0) \
	X(NOISE_COLOR, "Noise Color", -64.f, 63.f, 0.f, 0) \
	X(SUB_SHAPE, "Sub Shape", 0.f, 1.f, 0.f, 1) \
	X(PHASE_INIT, "Phase Init", 0.f, 127.f, 0.f, 1) \
	/* --- 3: filters --- */ \
	X(CUTOFF, "Cutoff", 0.f, 127.f, 127.f, 0) \
	X(RESONANCE, "Resonance", 0.f, 127.f, 0.f, 0) \
	X(ENV_AMOUNT, "Env Amount", 0.f, 127.f, 0.f, 0) \
	X(KEY_FOLLOW, "Key Follow", -64.f, 63.f, 0.f, 0) \
	X(FILTER_BAL, "Filter Balance", -64.f, 63.f, 0.f, 0) \
	X(CUTOFF2, "Cutoff 2", -64.f, 63.f, 0.f, 0) \
	X(SAT_CURVE, "Saturation", 0.f, 14.f, 0.f, 1) \
	X(PUNCH, "Punch", 0.f, 127.f, 0.f, 0) \
	/* --- 4: filter envelope and modes --- */ \
	X(FLT_ATTACK, "Flt Attack", 0.f, 127.f, 0.f, 0) \
	X(FLT_DECAY, "Flt Decay", 0.f, 127.f, 64.f, 0) \
	X(FLT_SUSTAIN, "Flt Sustain", 0.f, 127.f, 0.f, 0) \
	X(FLT_TIME, "Flt Time", -64.f, 63.f, 0.f, 0) \
	X(FLT_RELEASE, "Flt Release", 0.f, 127.f, 16.f, 0) \
	X(FILT1_MODE, "Filter 1 Mode", 0.f, 3.f, 0.f, 1) \
	X(FILT2_MODE, "Filter 2 Mode", 0.f, 3.f, 0.f, 1) \
	X(ROUTING, "Filter Routing", 0.f, 3.f, 0.f, 1) \
	/* --- 5: amplifier --- */ \
	X(AMP_ATTACK, "Amp Attack", 0.f, 127.f, 0.f, 0) \
	X(AMP_DECAY, "Amp Decay", 0.f, 127.f, 64.f, 0) \
	X(AMP_SUSTAIN, "Amp Sustain", 0.f, 127.f, 127.f, 0) \
	X(AMP_TIME, "Amp Time", -64.f, 63.f, 0.f, 0) \
	X(AMP_RELEASE, "Amp Release", 0.f, 127.f, 10.f, 0) \
	X(PATCH_VOL, "Patch Volume", 0.f, 127.f, 100.f, 0) \
	X(PANORAMA, "Panorama", -64.f, 63.f, 0.f, 0) \
	X(MASTER_VOL, "Master Volume", 0.f, 127.f, 127.f, 0) \
	/* --- 6: the second filter --- */ \
	X(FILT_SELECT, "Filter Select", 0.f, 1.f, 0.f, 1) \
	X(RESONANCE2, "Resonance 2", 0.f, 127.f, 0.f, 0) \
	X(ENV_AMOUNT2, "Env Amount 2", 0.f, 127.f, 0.f, 0) \
	X(KEY_FOLLOW2, "Key Follow 2", -64.f, 63.f, 0.f, 0) \
	X(ENV_POL1, "Env Polarity 1", 0.f, 1.f, 1.f, 1) \
	X(ENV_POL2, "Env Polarity 2", 0.f, 1.f, 1.f, 1) \
	X(CUTOFF_LINK, "Cutoff Link", 0.f, 1.f, 1.f, 1) \
	X(KEY_BASE, "Keyfollow Base", 0.f, 127.f, 36.f, 1) \
	/* --- 7: oscillator menu --- */ \
	X(OSC1_WAVE, "Osc 1 Wave", 0.f, 7.f, 0.f, 1) \
	X(OSC1_SEMI, "Osc 1 Semitone", -48.f, 48.f, 0.f, 1) \
	X(OSC2_WAVE, "Osc 2 Wave", 0.f, 7.f, 0.f, 1) \
	X(FM_MODE, "FM Mode", 0.f, 3.f, 0.f, 1) \
	X(FENV_PITCH, "FltEnv>Pitch", -64.f, 63.f, 0.f, 0) \
	X(FENV_FM, "FltEnv>FM", -64.f, 63.f, 0.f, 0) \
	X(OSC3_MODE, "Osc 3 Mode", 0.f, 11.f, 0.f, 1) \
	X(OSC3_VOL, "Osc 3 Volume", 0.f, 127.f, 64.f, 0) \
	/* --- 8: oscillator 3, keys, unison --- */ \
	X(OSC3_SEMI, "Osc 3 Semitone", -48.f, 48.f, 0.f, 1) \
	X(OSC3_DETUNE, "Osc 3 Detune", 0.f, 127.f, 0.f, 0) \
	X(KEY_MODE, "Key Mode", 0.f, 4.f, 0.f, 1) \
	X(PORTAMENTO, "Portamento", 0.f, 127.f, 0.f, 0) \
	X(UNISON_MODE, "Unison Mode", 0.f, 15.f, 0.f, 1) \
	X(UNISON_DETUNE, "Unison Detune", 0.f, 127.f, 48.f, 0) \
	X(UNISON_SPREAD, "Unison Spread", 0.f, 127.f, 127.f, 0) \
	X(TRANSPOSE, "Transpose", -2.f, 2.f, 0.f, 1) \
	/* --- 9: LFO 1 --- */ \
	X(LFO1_RATE, "LFO 1 Rate", 0.f, 127.f, 64.f, 0) \
	X(LFO1_SHAPE, "LFO 1 Shape", 0.f, 5.f, 1.f, 1) \
	X(LFO1_ENV_MODE, "LFO 1 Env Mode", 0.f, 1.f, 0.f, 1) \
	X(LFO1_TRIG, "LFO 1 Trig Phase", 0.f, 127.f, 0.f, 1) \
	X(LFO1_OSC1, "LFO 1>Osc 1", -64.f, 63.f, 0.f, 0) \
	X(LFO1_OSC2, "LFO 1>Osc 2", -64.f, 63.f, 0.f, 0) \
	X(LFO1_PW, "LFO 1>PW", -64.f, 63.f, 0.f, 0) \
	X(LFO1_RESO, "LFO 1>Reso", -64.f, 63.f, 0.f, 0) \
	/* --- 10: LFO 2 --- */ \
	X(LFO2_RATE, "LFO 2 Rate", 0.f, 127.f, 64.f, 0) \
	X(LFO2_SHAPE, "LFO 2 Shape", 0.f, 5.f, 1.f, 1) \
	X(LFO2_ENV_MODE, "LFO 2 Env Mode", 0.f, 1.f, 0.f, 1) \
	X(LFO2_TRIG, "LFO 2 Trig Phase", 0.f, 127.f, 0.f, 1) \
	X(LFO2_SHAPE12, "LFO 2>Shape", -64.f, 63.f, 0.f, 0) \
	X(LFO2_FILT1, "LFO 2>Filter 1", -64.f, 63.f, 0.f, 0) \
	X(LFO2_FILT2, "LFO 2>Filter 2", -64.f, 63.f, 0.f, 0) \
	X(LFO2_PAN, "LFO 2>Pan", -64.f, 63.f, 0.f, 0) \
	/* --- 11: velocity and modulation wheel --- */ \
	X(VEL_VOL, "Velocity>Volume", -64.f, 63.f, 0.f, 0) \
	X(VEL_FILT, "Velocity>Flt Env", -64.f, 63.f, 0.f, 0) \
	X(MOD_DEST, "ModWheel Dest", 0.f, 10.f, 0.f, 1) \
	X(MOD_AMOUNT, "ModWheel Amount", -64.f, 63.f, 0.f, 0)

enum ParamId {
#define X(id, name, lo, hi, def, steps) P_##id,
	VIRUSB_PARAMS(X)
#undef X
	P_COUNT
};

struct ParamInfo {
	const char* key;   // the name of the id, as in the enum
	const char* name;  // what Rack and a controller show
	float min, max, def;
	bool steps;        // a switch: whole numbers only
};

static const ParamInfo kParams[P_COUNT] = {
#define X(id, name, lo, hi, def, steps) {#id, name, lo, hi, def, steps != 0},
	VIRUSB_PARAMS(X)
#undef X
};

inline int whole(float v) {
	return (int) std::lround(v);
}

/** The panel as the module opens: every parameter at its default. */
inline void defaultParams(float* v) {
	for (int i = 0; i < P_COUNT; i++)
		v[i] = kParams[i].def;
}

/** The sound a set of parameter values makes. `v` has P_COUNT values. */
inline void patchFromParams(const float* v, Patch& p) {
	p.osc1Shape = v[P_OSC1_SHAPE];
	p.osc1Pw = v[P_OSC1_PW];
	p.osc1Wave = whole(v[P_OSC1_WAVE]);
	p.osc1Semi = (float) whole(v[P_OSC1_SEMI]);
	p.osc2Shape = v[P_OSC2_SHAPE];
	p.osc2Pw = v[P_OSC2_PW];
	p.osc2Wave = whole(v[P_OSC2_WAVE]);
	p.osc2Semi = (float) whole(v[P_OSC2_SEMI]);
	p.osc2Detune = v[P_OSC2_DETUNE];
	p.sync = v[P_SYNC] > 0.5f;
	p.fmAmount = v[P_FM_AMOUNT];
	p.fmMode = whole(v[P_FM_MODE]);
	p.fenvPitch = v[P_FENV_PITCH];
	p.fenvFm = v[P_FENV_FM];
	p.osc3Mode = whole(v[P_OSC3_MODE]);
	p.osc3Volume = v[P_OSC3_VOL];
	p.osc3Semi = (float) whole(v[P_OSC3_SEMI]);
	p.osc3Detune = v[P_OSC3_DETUNE];
	p.phaseInit = (float) whole(v[P_PHASE_INIT]);
	p.subTriangle = v[P_SUB_SHAPE] > 0.5f;

	p.oscBalance = v[P_OSC_BAL];
	p.subLevel = v[P_SUB_OSC];
	p.oscVolume = v[P_OSC_VOL];
	p.noiseLevel = v[P_NOISE_VOL];
	p.noiseColor = v[P_NOISE_COLOR];
	p.ringLevel = v[P_RING_MOD];

	p.cutoff = v[P_CUTOFF];
	p.cutoff2 = v[P_CUTOFF2];
	p.cutoffLink = v[P_CUTOFF_LINK] > 0.5f;
	// RESONANCE, ENV AMOUNT and KEY FOLLOW exist once per filter; on the
	// machine the three knobs write to Filter 1, to Filter 2 or to both,
	// according to the two SELECT buttons [Manual p.116]. A knob of Rack is
	// one parameter: with FILT 1 and FILT 2 both selected the knobs of the
	// panel set both filters, with FILT 1 alone they set Filter 1 and the
	// three small knobs of the strip set Filter 2.
	bool both = v[P_FILT_SELECT] < 0.5f;
	p.resonance[0] = v[P_RESONANCE];
	p.envAmount[0] = v[P_ENV_AMOUNT];
	p.keyFollow[0] = v[P_KEY_FOLLOW];
	p.resonance[1] = both ? v[P_RESONANCE] : v[P_RESONANCE2];
	p.envAmount[1] = both ? v[P_ENV_AMOUNT] : v[P_ENV_AMOUNT2];
	p.keyFollow[1] = both ? v[P_KEY_FOLLOW] : v[P_KEY_FOLLOW2];
	// 0: negative, 1: positive [Manual p.265].
	p.envNegative[0] = v[P_ENV_POL1] < 0.5f;
	p.envNegative[1] = v[P_ENV_POL2] < 0.5f;
	p.keyBase = (float) whole(v[P_KEY_BASE]);
	p.balance = v[P_FILTER_BAL];
	p.mode[0] = whole(v[P_FILT1_MODE]);
	p.mode[1] = whole(v[P_FILT2_MODE]);
	p.routing = whole(v[P_ROUTING]);
	p.satCurve = whole(v[P_SAT_CURVE]);

	p.filterEnv.attack = v[P_FLT_ATTACK];
	p.filterEnv.decay = v[P_FLT_DECAY];
	p.filterEnv.sustain = v[P_FLT_SUSTAIN];
	p.filterEnv.time = v[P_FLT_TIME];
	p.filterEnv.release = v[P_FLT_RELEASE];
	p.ampEnv.attack = v[P_AMP_ATTACK];
	p.ampEnv.decay = v[P_AMP_DECAY];
	p.ampEnv.sustain = v[P_AMP_SUSTAIN];
	p.ampEnv.time = v[P_AMP_TIME];
	p.ampEnv.release = v[P_AMP_RELEASE];
	p.punch = v[P_PUNCH];

	p.lfoRate[0] = v[P_LFO1_RATE];
	p.lfoShape[0] = whole(v[P_LFO1_SHAPE]);
	p.lfoEnvMode[0] = v[P_LFO1_ENV_MODE] > 0.5f;
	p.lfoTrig[0] = (float) whole(v[P_LFO1_TRIG]);
	p.lfo1Osc1 = v[P_LFO1_OSC1];
	p.lfo1Osc2 = v[P_LFO1_OSC2];
	p.lfo1Pw = v[P_LFO1_PW];
	p.lfo1Reso = v[P_LFO1_RESO];
	p.lfoRate[1] = v[P_LFO2_RATE];
	p.lfoShape[1] = whole(v[P_LFO2_SHAPE]);
	p.lfoEnvMode[1] = v[P_LFO2_ENV_MODE] > 0.5f;
	p.lfoTrig[1] = (float) whole(v[P_LFO2_TRIG]);
	p.lfo2Shape = v[P_LFO2_SHAPE12];
	p.lfo2Filter1 = v[P_LFO2_FILT1];
	p.lfo2Filter2 = v[P_LFO2_FILT2];
	p.lfo2Pan = v[P_LFO2_PAN];

	p.keyMode = whole(v[P_KEY_MODE]);
	p.portamento = v[P_PORTAMENTO];
	// 0: off, 1: twin, 2..15: three to sixteen voices [Manual p.262].
	p.unison = whole(v[P_UNISON_MODE]) + 1;
	p.unisonDetune = v[P_UNISON_DETUNE];
	p.unisonSpread = v[P_UNISON_SPREAD];
	p.transpose = whole(v[P_TRANSPOSE]);
	p.patchVolume = v[P_PATCH_VOL];
	p.panorama = v[P_PANORAMA];
	p.masterVolume = v[P_MASTER_VOL];
	p.velVolume = v[P_VEL_VOL];
	p.velFilter = v[P_VEL_FILT];
	p.modDest = whole(v[P_MOD_DEST]);
	p.modAmount = v[P_MOD_AMOUNT];
}

}  // namespace virusb
