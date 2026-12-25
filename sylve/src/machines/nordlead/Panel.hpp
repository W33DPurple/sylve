// The parameters of the module, one for each knob and switch of the panel and
// for what Rack adds: their numbers, names and ranges, and how they become a
// sound of the engine. Free of <rack.hpp>: the module, the tests, the renders
// and the tool that writes the factory presets all read the same table, so a
// preset cannot name a parameter that does not exist.
//
// The order is the order in which a controller with eight knobs per page will
// show them: oscillators, filter, envelopes, modulation, LFO 2 and voices,
// controllers, then what is not on the panel of the machine.
#pragma once
#include "Lead.hpp"

namespace lead2 {

enum ParamId {
	// --- Oscillators [Manual p.37-41]
	P_OSC1_WAVE,
	P_OSC2_WAVE,
	P_SEMITONES,
	P_FINE_TUNE,
	P_FM_AMOUNT,
	P_PULSE_WIDTH,
	P_MIX,
	P_SYNC,
	// --- Filter [Manual p.42-47]
	P_FILTER_TYPE,
	P_FREQUENCY,
	P_RESONANCE,
	P_ENV_AMOUNT,
	P_KBD_TRACK,
	P_VELOCITY,
	P_DISTORTION,
	P_OSC2_KBD,
	// --- Envelopes of the filter and of the amplifier
	P_F_ATTACK,
	P_F_DECAY,
	P_F_SUSTAIN,
	P_F_RELEASE,
	P_A_ATTACK,
	P_A_DECAY,
	P_A_SUSTAIN,
	P_A_RELEASE,
	// --- Modulation envelope and LFO 1 [Manual p.47-53]
	P_M_ATTACK,
	P_M_DECAY,
	P_M_AMOUNT,
	P_M_DEST,
	P_LFO1_RATE,
	P_LFO1_AMOUNT,
	P_LFO1_WAVE,
	P_LFO1_DEST,
	// --- LFO 2 / arpeggiator, voices [Manual p.49-56]
	P_LFO2_RATE,
	P_LFO2_AMOUNT,
	P_LFO2_DEST,
	P_ARP,
	P_ARP_MODE,
	P_VOICE_MODE,
	P_UNISON,
	P_PORTAMENTO,
	// --- The rest of the panel
	P_AUTO,
	P_OCT_SHIFT,
	P_WHEEL_DEST,
	P_GAIN,
	P_MASTER,
	P_WHEEL,
	P_BEND,
	// --- Added for Rack
	P_PHASE_RESET,
	// --- The System menu of the machine [Manual p.59-68], which has no knob
	P_UNISON_DETUNE,
	P_BEND_RANGE,
	P_TUNE,
	P_OUT_MODE,
	// --- Velocity/morph: the range of each of the 25 knobs [Manual p.25-28],
	// in the order of the patch dump [Manual p.98]
	P_MORPH,
	P_MORPH_LAST = P_MORPH + K_COUNT - 1,
	P_COUNT
};

struct ParamInfo {
	const char* name;
	float min, max, initial;
	bool stepped;  // whole numbers only
};

/** The table. The initial values are a blank sound: one sawtooth, the filter
open, an organ envelope, nothing modulated. MASTER LEVEL opens at 7, where one
voice gives +/-2.5 V and a chord stays under the 10 V of a Rack output; at the
top one voice gives +/-5 V. */
inline const ParamInfo& paramInfo(int id) {
	static const ParamInfo panel[P_MORPH] = {
		{"Osc 1 wave", 0.f, 3.f, 2.f, true},
		{"Osc 2 wave", 0.f, 3.f, 1.f, true},
		{"Osc 2 semitones", -60.f, 60.f, 0.f, true},
		{"Osc 2 fine tune", -1.f, 1.f, 0.f, false},
		{"FM amount", 0.f, 1.f, 0.f, false},
		{"Pulse width", 0.f, 1.f, 0.f, false},
		{"Osc mix", 0.f, 1.f, 0.f, false},
		{"Sync / Ring mod", 0.f, 3.f, 0.f, true},
		{"Filter type", 0.f, 4.f, 1.f, true},
		{"Filter frequency", 0.f, 1.f, 1.f, false},
		{"Filter resonance", 0.f, 1.f, 0.f, false},
		{"Filter env amount", 0.f, 1.f, 0.f, false},
		{"Filter kbd track", 0.f, 3.f, 0.f, true},
		{"Filter velocity", 0.f, 1.f, 0.f, true},
		{"Filter distortion", 0.f, 1.f, 0.f, true},
		{"Osc 2 kbd track", 0.f, 1.f, 1.f, true},
		{"Filter attack", 0.f, 1.f, 0.f, false},
		{"Filter decay", 0.f, 1.f, 0.f, false},
		{"Filter sustain", 0.f, 1.f, 1.f, false},
		{"Filter release", 0.f, 1.f, 0.f, false},
		{"Amp attack", 0.f, 1.f, 0.f, false},
		{"Amp decay", 0.f, 1.f, 0.f, false},
		{"Amp sustain", 0.f, 1.f, 1.f, false},
		{"Amp release", 0.f, 1.f, 0.f, false},
		{"Mod env attack", 0.f, 1.f, 0.f, false},
		{"Mod env decay", 0.f, 1.f, 0.f, false},
		{"Mod env amount", -1.f, 1.f, 0.f, false},
		{"Mod env dest", 0.f, 3.f, 0.f, true},
		{"LFO 1 rate", 0.f, 1.f, 0.5f, false},
		{"LFO 1 amount", 0.f, 1.f, 0.f, false},
		{"LFO 1 wave", 0.f, 4.f, 2.f, true},
		{"LFO 1 dest", 0.f, 4.f, 1.f, true},
		{"LFO 2 / Arp rate", 0.f, 1.f, 0.5f, false},
		{"LFO 2 amt / Arp range", 0.f, 1.f, 0.f, false},
		{"LFO 2 dest", 0.f, 3.f, 0.f, true},
		{"Arp", 0.f, 2.f, 0.f, true},
		{"Arp mode", 0.f, 4.f, 0.f, true},
		{"Voice mode", 0.f, 2.f, 0.f, true},
		{"Unison", 0.f, 1.f, 0.f, true},
		{"Portamento", 0.f, 1.f, 0.f, false},
		{"Portamento auto", 0.f, 1.f, 0.f, true},
		{"Oct shift", -2.f, 2.f, 0.f, true},
		{"Mod wheel dest", 0.f, 4.f, 1.f, true},
		{"Amp gain", 0.f, 1.f, 1.f, false},
		{"Master level", 0.f, 1.f, 0.7f, false},
		{"Mod wheel", 0.f, 1.f, 0.f, false},
		{"Pitch bend", -1.f, 1.f, 0.f, false},
		{"Phase reset", 0.f, 1.f, 0.f, true},
		{"Unison detune", 1.f, 9.f, 4.f, true},
		{"Pitch bend range", 0.f, 8.f, 1.f, true},
		{"Master tune", -99.f, 99.f, 0.f, false},
		{"Out mode", 0.f, 2.f, 0.f, true},
	};
	static const char* const morphName[K_COUNT] = {
		"Morph: osc 2 semitones", "Morph: osc 2 fine tune", "Morph: osc mix", "Morph: filter frequency",
		"Morph: filter resonance", "Morph: filter env amount", "Morph: pulse width", "Morph: FM amount",
		"Morph: filter attack", "Morph: filter decay", "Morph: filter sustain", "Morph: filter release",
		"Morph: amp attack", "Morph: amp decay", "Morph: amp sustain", "Morph: amp release",
		"Morph: portamento", "Morph: amp gain", "Morph: mod env attack", "Morph: mod env decay",
		"Morph: mod env amount", "Morph: LFO 1 rate", "Morph: LFO 1 amount", "Morph: LFO 2 rate",
		"Morph: LFO 2 amt / Arp range",
	};
	struct Table {
		ParamInfo info[P_COUNT];
		Table() {
			for (int i = 0; i < P_MORPH; i++)
				info[i] = panel[i];
			for (int k = 0; k < K_COUNT; k++)
				info[P_MORPH + k] = ParamInfo{morphName[k], -1.f, 1.f, 0.f, false};
		}
	};
	static const Table table;
	return table.info[std::min(std::max(id, 0), (int) P_COUNT - 1)];
}

/** The parameter behind each of the 25 knobs of a sound. */
inline int knobParam(int k) {
	static const int map[K_COUNT] = {
		P_SEMITONES, P_FINE_TUNE, P_MIX, P_FREQUENCY, P_RESONANCE, P_ENV_AMOUNT, P_PULSE_WIDTH, P_FM_AMOUNT,
		P_F_ATTACK, P_F_DECAY, P_F_SUSTAIN, P_F_RELEASE, P_A_ATTACK, P_A_DECAY, P_A_SUSTAIN, P_A_RELEASE,
		P_PORTAMENTO, P_GAIN, P_M_ATTACK, P_M_DECAY, P_M_AMOUNT, P_LFO1_RATE, P_LFO1_AMOUNT, P_LFO2_RATE,
		P_LFO2_AMOUNT,
	};
	return map[k];
}

/** A parameter kept within its range, whole if it is a switch. */
inline float paramValue(int id, float v) {
	const ParamInfo& info = paramInfo(id);
	if (!std::isfinite(v))
		v = info.initial;
	v = clampf(v, info.min, info.max);
	return info.stepped ? std::round(v) : v;
}

/** The panel as it is when the module opens. */
inline void initialValues(float* values) {
	for (int i = 0; i < P_COUNT; i++)
		values[i] = paramInfo(i).initial;
}

/** The values of the parameters, as the sound and the controls of the engine.
The positions of a switch are numbered in the order of its lights from the top
of the panel, or in the order in which the manual lists them when two lights
together make one more position [Manual p.37-55]. */
inline void readPanel(const float* values, Patch& p, Controls& c) {
	auto v = [&](int id) { return paramValue(id, values[id]); };
	auto i = [&](int id) { return (int) v(id); };
	for (int k = 0; k < K_COUNT; k++) {
		int id = knobParam(k);
		const ParamInfo& info = paramInfo(id);
		// Every knob as its travel, 0..1.
		p.knob[k] = (v(id) - info.min) / (info.max - info.min);
		p.morph[k] = v(P_MORPH + k);
	}
	static const int wave1[4] = {SINE, TRIANGLE, SAW, PULSE};
	static const int wave2[4] = {TRIANGLE, SAW, PULSE, NOISE};
	p.osc1Wave = wave1[i(P_OSC1_WAVE)];
	p.osc2Wave = wave2[i(P_OSC2_WAVE)];
	// One button, two lights: off, SYNC, RING MOD, both [Manual p.40-41].
	p.sync = i(P_SYNC) & 1;
	p.ring = i(P_SYNC) & 2;
	p.osc2Kbd = i(P_OSC2_KBD);
	// In the order of the manual [p.43-44]: LP 12, LP 24, HP 24, BP (the HP
	// and LP 24 lights together), NOTCH + LP (LP 12 and LP 24 together).
	p.filterType = i(P_FILTER_TYPE);
	p.kbdTrack = i(P_KBD_TRACK);
	p.velocity = i(P_VELOCITY);
	p.distortion = i(P_DISTORTION);
	p.lfo1Wave = i(P_LFO1_WAVE);
	p.lfo1Dest = i(P_LFO1_DEST);
	// OSC 1+2, AMP, FILTER, and no light: LFO 2 does nothing, as it does on
	// the machine after the arpeggiator until its button is pressed [p.49].
	p.lfo2Dest = i(P_LFO2_DEST);
	p.arp = i(P_ARP);
	// In the order of the manual [p.49]: UP, DOWN, UP/DOWN (both lights), RND
	// (the two upper lights), ECHO (the top light).
	p.arpMode = i(P_ARP_MODE);
	// Off, FM, PW (two lights), OSC 2.
	p.modEnvDest = i(P_M_DEST);
	p.voiceMode = i(P_VOICE_MODE);
	p.unison = i(P_UNISON);
	p.autoPortamento = i(P_AUTO);
	p.octave = i(P_OCT_SHIFT);
	// MORPH, LFO 1 (two lights), OSC 2, FM (two lights), FILTER.
	p.wheelDest = i(P_WHEEL_DEST);
	c.master = v(P_MASTER);
	c.wheel = v(P_WHEEL);
	c.bend = v(P_BEND);
	c.phaseReset = i(P_PHASE_RESET);
	c.unisonDetune = i(P_UNISON_DETUNE);
	c.bendRange = i(P_BEND_RANGE);
	c.tune = v(P_TUNE);
	c.outMode = i(P_OUT_MODE);
}

}  // namespace lead2
