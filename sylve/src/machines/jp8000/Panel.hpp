// JP 8000: the list of the Rack parameters, and how a set of their values
// becomes a sound. Free of <rack.hpp>: the module, the renders, the tests and
// the tool that writes the factory presets all read the parameters from here,
// so an id means the same thing everywhere.
//
// The values are those the machine shows and sends: 0..127, or -64..+63 for
// the bipolar parameters [Manual p.123-124, the parameter address map]. A
// knob of Rack is continuous where the machine has 128 steps.
//
// The order is that of the pages of eight a controller will show:
//   1 oscillator 1 and the mix     2 oscillator 2 and the pitch   3 filter
//   4 the two envelopes            5 amplifier and LFO 1          6 LFO 2 and keyboard
//   7 effects                      8 arpeggiator and volume       9 bender, velocity, ribbon
// Ids are in saved patches and in the presets: add at the end, never move.
#pragma once
#include "Jp8000.hpp"

namespace jp8000 {

// X(id, name, minimum, maximum, default, steps)   steps: 1 = a switch
#define JP8000_PARAMS(X) \
	/* --- 1: oscillator 1 and the mix --- */ \
	X(OSC1_WAVE, "Osc 1 Waveform", 0.f, 6.f, 0.f, 1) \
	X(OSC1_CTRL1, "Osc 1 Control 1", 0.f, 127.f, 0.f, 0) \
	X(OSC1_CTRL2, "Osc 1 Control 2", 0.f, 127.f, 0.f, 0) \
	X(OSC_BALANCE, "Osc Balance", -64.f, 63.f, -64.f, 0) \
	X(XMOD, "X-Mod Depth", 0.f, 127.f, 0.f, 0) \
	X(RING, "Ring Mod", 0.f, 1.f, 0.f, 1) \
	X(OSC2_WAVE, "Osc 2 Waveform", 0.f, 2.f, 1.f, 1) \
	X(OSC2_SYNC, "Osc 2 Sync", 0.f, 1.f, 0.f, 1) \
	/* --- 2: oscillator 2 and the pitch --- */ \
	X(OSC2_RANGE, "Osc 2 Range", -25.f, 25.f, 0.f, 1) \
	X(OSC2_FINE, "Osc 2 Fine/Wide", -50.f, 50.f, 0.f, 0) \
	X(OSC2_CTRL1, "Osc 2 Pulse Width", 0.f, 127.f, 0.f, 0) \
	X(OSC2_CTRL2, "Osc 2 PWM Depth", 0.f, 127.f, 0.f, 0) \
	X(OSC_LFO1, "Osc LFO 1 Depth", -64.f, 63.f, 0.f, 0) \
	X(OSC_ENV, "Osc Env Depth", -64.f, 63.f, 0.f, 0) \
	X(OSC_ENV_A, "Osc Env Attack", 0.f, 127.f, 0.f, 0) \
	X(OSC_ENV_D, "Osc Env Decay", 0.f, 127.f, 40.f, 0) \
	/* --- 3: filter --- */ \
	X(CUTOFF, "Cutoff Freq", 0.f, 127.f, 127.f, 0) \
	X(RESONANCE, "Resonance", 0.f, 127.f, 0.f, 0) \
	X(KEY_FOLLOW, "Key Follow", -64.f, 63.f, 0.f, 0) \
	X(FLT_ENV, "Filter Env Depth", -64.f, 63.f, 0.f, 0) \
	X(FLT_LFO1, "Filter LFO 1 Depth", -64.f, 63.f, 0.f, 0) \
	X(FLT_TYPE, "Filter Type", 0.f, 2.f, 2.f, 1) \
	X(FLT_SLOPE, "Filter Slope", 0.f, 1.f, 0.f, 1) \
	X(MOD_DEST, "LFO 1 & Env Dest", 0.f, 2.f, 0.f, 1) \
	/* --- 4: the two envelopes --- */ \
	X(FLT_A, "Filter Attack", 0.f, 127.f, 0.f, 0) \
	X(FLT_D, "Filter Decay", 0.f, 127.f, 64.f, 0) \
	X(FLT_S, "Filter Sustain", 0.f, 127.f, 127.f, 0) \
	X(FLT_R, "Filter Release", 0.f, 127.f, 20.f, 0) \
	X(AMP_A, "Amp Attack", 0.f, 127.f, 0.f, 0) \
	X(AMP_D, "Amp Decay", 0.f, 127.f, 64.f, 0) \
	X(AMP_S, "Amp Sustain", 0.f, 127.f, 127.f, 0) \
	X(AMP_R, "Amp Release", 0.f, 127.f, 20.f, 0) \
	/* --- 5: amplifier and LFO 1 --- */ \
	X(AMP_LEVEL, "Amp Level", 0.f, 127.f, 100.f, 0) \
	X(AMP_LFO1, "Amp LFO 1 Depth / Pan", -64.f, 63.f, 0.f, 0) \
	X(PAN_MODE, "Auto / Manual Pan", 0.f, 2.f, 0.f, 1) \
	X(LFO1_WAVE, "LFO 1 Waveform", 0.f, 3.f, 0.f, 1) \
	X(LFO1_RATE, "LFO 1 Rate", 0.f, 127.f, 80.f, 0) \
	X(LFO1_FADE, "LFO 1 Fade", 0.f, 127.f, 0.f, 0) \
	X(LFO2_RATE, "LFO 2 Rate", 0.f, 127.f, 90.f, 0) \
	X(LFO2_SELECT, "LFO 2 Depth Select", 0.f, 2.f, 0.f, 1) \
	/* --- 6: LFO 2 and keyboard --- */ \
	X(LFO2_PITCH, "LFO 2 Pitch Depth", -64.f, 63.f, 0.f, 0) \
	X(LFO2_FILTER, "LFO 2 Filter Depth", -64.f, 63.f, 0.f, 0) \
	X(LFO2_AMP, "LFO 2 Amp Depth", -64.f, 63.f, 0.f, 0) \
	X(PORTA_TIME, "Portamento Time", 0.f, 127.f, 40.f, 0) \
	X(PORTAMENTO, "Portamento", 0.f, 1.f, 0.f, 1) \
	X(MONO, "Mono / Legato", 0.f, 2.f, 0.f, 1) \
	X(OSC_SHIFT, "Osc Shift", -2.f, 2.f, 0.f, 1) \
	X(VELOCITY, "Velocity", 0.f, 1.f, 0.f, 1) \
	/* --- 7: effects --- */ \
	X(BASS, "Bass", -64.f, 63.f, 0.f, 0) \
	X(TREBLE, "Treble", -64.f, 63.f, 0.f, 0) \
	X(CHORUS_LEVEL, "Chorus Level", 0.f, 127.f, 0.f, 0) \
	X(CHORUS_TYPE, "Chorus Type", 0.f, 11.f, 0.f, 1) \
	X(DELAY_TIME, "Delay Time", 0.f, 127.f, 64.f, 0) \
	X(DELAY_FEEDBACK, "Delay Feedback", 0.f, 127.f, 40.f, 0) \
	X(DELAY_LEVEL, "Delay Level", 0.f, 127.f, 0.f, 0) \
	X(DELAY_TYPE, "Delay Type", 0.f, 4.f, 0.f, 1) \
	/* --- 8: arpeggiator and volume --- */ \
	X(ARP_ON, "Arpeggiator", 0.f, 1.f, 0.f, 1) \
	X(ARP_MODE, "Arp Mode", 0.f, 3.f, 0.f, 1) \
	X(ARP_RANGE, "Arp Range", 0.f, 3.f, 0.f, 1) \
	X(ARP_HOLD, "Arp Hold", 0.f, 1.f, 0.f, 1) \
	X(TEMPO, "Tempo", 0.f, 1.f, 0.5f, 0) \
	X(ARP_BEAT, "Arp Beat Pattern", 0.f, 5.f, 4.f, 1) \
	X(ARP_GATE, "Arp Gate", 5.f, 100.f, 50.f, 0) \
	X(VOLUME, "Volume", 0.f, 127.f, 100.f, 0) \
	/* --- 9: bender, velocity, ribbon, and what Rack adds --- */ \
	X(BEND_UP, "Bend Range Up", 0.f, 24.f, 2.f, 1) \
	X(BEND_DOWN, "Bend Range Down", 0.f, 24.f, 2.f, 1) \
	X(VEL_LEVEL, "Velocity>Level", -127.f, 127.f, 0.f, 0) \
	X(VEL_CUTOFF, "Velocity>Cutoff", -127.f, 127.f, 0.f, 0) \
	X(VEL_ENV, "Velocity>Filter Env", -127.f, 127.f, 0.f, 0) \
	X(RIBBON_DEST, "Ribbon Dest", 0.f, 13.f, 0.f, 1) \
	X(RIBBON_AMOUNT, "Ribbon Amount", -127.f, 127.f, 0.f, 0) \
	X(PHASE_RESET, "Phase Reset", 0.f, 1.f, 0.f, 1)

enum ParamId {
#define X(id, name, lo, hi, def, steps) P_##id,
	JP8000_PARAMS(X)
#undef X
	P_COUNT
};

struct ParamInfo {
	const char* key;   // the name of the id, as in the enum
	const char* name;  // what Rack and a controller show
	float min, max, def;
	bool steps;        // a switch: whole numbers only
};

static constexpr ParamInfo kParams[P_COUNT] = {
#define X(id, name, lo, hi, def, steps) {#id, name, lo, hi, def, steps != 0},
	JP8000_PARAMS(X)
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

// What the ribbon controller moves. On the machine it can move every slider
// and knob at once, each by its own width, and the pitch by the bend range
// [Manual p.66-67]; the module has one input, one destination and one width.
enum RibbonDest {
	RIBBON_OFF,
	RIBBON_PITCH,
	RIBBON_CUTOFF,
	RIBBON_RESONANCE,
	RIBBON_OSC1_CTRL1,
	RIBBON_OSC1_CTRL2,
	RIBBON_OSC_BALANCE,
	RIBBON_XMOD,
	RIBBON_OSC2_FINE,
	RIBBON_FLT_ENV,
	RIBBON_LFO1_RATE,
	RIBBON_AMP_LEVEL,
	RIBBON_CHORUS_LEVEL,
	RIBBON_DELAY_LEVEL,
	RIBBON_DESTS
};

/** The parameter a ribbon destination moves, or -1. */
inline int ribbonParam(int dest) {
	static const int params[RIBBON_DESTS] = {
		-1, -1, P_CUTOFF, P_RESONANCE, P_OSC1_CTRL1, P_OSC1_CTRL2, P_OSC_BALANCE, P_XMOD,
		P_OSC2_FINE, P_FLT_ENV, P_LFO1_RATE, P_AMP_LEVEL, P_CHORUS_LEVEL, P_DELAY_LEVEL,
	};
	return dest < 0 || dest >= RIBBON_DESTS ? -1 : params[dest];
}

/** The ribbon moves its destination: `ribbon` is its voltage, 0 V where the
finger is in the middle (or off it), +5 V at the right end, -5 V at the left
end. The amount is "the range over which the parameter will change when you
move your finger from the center to the right edge", in the steps of the
parameter [Manual p.66, p.123]. Returns what the ribbon adds to the bender, in
volts of the BEND input (the amount, here, is a share of the bend range). */
inline float applyRibbon(float* v, float ribbon) {
	float x = clampf(sane(ribbon) / 5.f, -1.f, 1.f);
	int dest = whole(v[P_RIBBON_DEST]);
	if (dest == RIBBON_PITCH)
		return 5.f * x * clampf(v[P_RIBBON_AMOUNT] / 127.f, -1.f, 1.f);
	int id = ribbonParam(dest);
	if (id >= 0)
		v[id] = clampf(v[id] + v[P_RIBBON_AMOUNT] * x, kParams[id].min, kParams[id].max);
	return 0.f;
}

/** The sound a set of parameter values makes. `v` has P_COUNT values. */
inline void patchFromParams(const float* v, Patch& p) {
	p.osc1Wave = whole(v[P_OSC1_WAVE]);
	p.osc1Ctrl1 = v[P_OSC1_CTRL1];
	p.osc1Ctrl2 = v[P_OSC1_CTRL2];
	p.osc2Wave = whole(v[P_OSC2_WAVE]);
	p.sync = v[P_OSC2_SYNC] > 0.5f;
	p.osc2Range = whole(v[P_OSC2_RANGE]);
	p.osc2Fine = v[P_OSC2_FINE];
	p.osc2Ctrl1 = v[P_OSC2_CTRL1];
	p.osc2Ctrl2 = v[P_OSC2_CTRL2];

	p.oscBalance = v[P_OSC_BALANCE];
	p.ring = v[P_RING] > 0.5f;
	p.xmod = v[P_XMOD];
	p.modDest = whole(v[P_MOD_DEST]);
	p.oscLfo1 = v[P_OSC_LFO1];
	p.oscEnv = v[P_OSC_ENV];
	p.oscEnvAttack = v[P_OSC_ENV_A];
	p.oscEnvDecay = v[P_OSC_ENV_D];

	p.filterType = whole(v[P_FLT_TYPE]);
	p.fourPoles = v[P_FLT_SLOPE] > 0.5f;
	p.cutoff = v[P_CUTOFF];
	p.resonance = v[P_RESONANCE];
	p.keyFollow = v[P_KEY_FOLLOW];
	p.filterLfo1 = v[P_FLT_LFO1];
	p.filterEnv = v[P_FLT_ENV];
	p.filterA = v[P_FLT_A];
	p.filterD = v[P_FLT_D];
	p.filterS = v[P_FLT_S];
	p.filterR = v[P_FLT_R];

	p.level = v[P_AMP_LEVEL];
	p.panMode = whole(v[P_PAN_MODE]);
	p.ampLfo1 = v[P_AMP_LFO1];
	p.ampA = v[P_AMP_A];
	p.ampD = v[P_AMP_D];
	p.ampS = v[P_AMP_S];
	p.ampR = v[P_AMP_R];

	p.lfo1Wave = whole(v[P_LFO1_WAVE]);
	p.lfo1Rate = v[P_LFO1_RATE];
	p.lfo1Fade = v[P_LFO1_FADE];
	p.lfo2Rate = v[P_LFO2_RATE];
	// DEPTH SELECT only says which of the three depths the DEPTH knob of the
	// panel shows: "When the Modulation lever is moved, the pitch, brightness,
	// and volume will be modified simultaneously" [Manual p.73].
	p.lfo2Pitch = v[P_LFO2_PITCH];
	p.lfo2Filter = v[P_LFO2_FILTER];
	p.lfo2Amp = v[P_LFO2_AMP];

	p.bass = v[P_BASS];
	p.treble = v[P_TREBLE];
	p.chorusType = whole(v[P_CHORUS_TYPE]);
	p.chorusLevel = v[P_CHORUS_LEVEL];
	p.delayType = whole(v[P_DELAY_TYPE]);
	p.delayTime = v[P_DELAY_TIME];
	p.delayFeedback = v[P_DELAY_FEEDBACK];
	p.delayLevel = v[P_DELAY_LEVEL];

	p.bendUp = (float) whole(v[P_BEND_UP]);
	p.bendDown = (float) whole(v[P_BEND_DOWN]);
	p.portamento = v[P_PORTAMENTO] > 0.5f;
	p.portamentoTime = v[P_PORTA_TIME];
	p.mono = whole(v[P_MONO]);
	p.oscShift = whole(v[P_OSC_SHIFT]);
	p.velocityOn = v[P_VELOCITY] > 0.5f;
	p.velLevel = v[P_VEL_LEVEL];
	p.velCutoff = v[P_VEL_CUTOFF];
	p.velEnv = v[P_VEL_ENV];

	p.arpOn = v[P_ARP_ON] > 0.5f;
	p.arpMode = whole(v[P_ARP_MODE]);
	p.arpRange = whole(v[P_ARP_RANGE]) + 1;
	p.arpHold = v[P_ARP_HOLD] > 0.5f;
	p.tempo = tempoBpm(v[P_TEMPO]);
	p.arpBeat = whole(v[P_ARP_BEAT]);
	p.arpGate = v[P_ARP_GATE];

	p.volume = v[P_VOLUME];
	p.phaseReset = v[P_PHASE_RESET] > 0.5f;
}

}  // namespace jp8000
