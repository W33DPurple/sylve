// The parameters of the module, one for each slider, knob and switch of the
// panel and for what Rack adds: their numbers, names and ranges, and how they
// become a sound of the engine. Free of <rack.hpp>: the module, the tests, the
// renders and the tool that writes the factory presets all read the same
// table, so a preset cannot name a parameter that does not exist.
//
// The order is the order in which a controller with eight knobs per page will
// show them: the two VCOs, the modulator and the mixer, the filter, the two
// envelopes, the LFO, the assigner and the arpeggio, the bender section, then
// what is not on the panel of the machine.
#pragma once
#include "Jupiter.hpp"

namespace jupiter8 {

enum ParamId {
	// --- Page 1: VCO-1, VCO-2 [Manual p.15-16]
	P_VCO1_RANGE,
	P_VCO1_WAVE,
	P_CROSS_MOD,
	P_VCO2_RANGE,
	P_VCO2_FINE,
	P_VCO2_WAVE,
	P_SYNC,
	P_VCO2_LOW,
	// --- Page 2: VCO modulator, mixer, HPF, VCA [Manual p.17-20]
	P_VCO_LFO,
	P_VCO_ENV,
	P_FREQ_MOD,
	P_PWM,
	P_PWM_MODE,
	P_SOURCE_MIX,
	P_HPF,
	P_VCA_LEVEL,
	// --- Page 3: VCF [Manual p.19-20]
	P_CUTOFF,
	P_RESONANCE,
	P_SLOPE,
	P_VCF_ENV,
	P_VCF_ENV_SEL,
	P_VCF_LFO,
	P_KEY_FOLLOW,
	P_VCA_LFO,
	// --- Page 4: the two envelopes [Manual p.20-21]
	P_A1,
	P_D1,
	P_S1,
	P_R1,
	P_A2,
	P_D2,
	P_S2,
	P_R2,
	// --- Page 5: switches of the envelopes, LFO, portamento
	P_ENV1_KEY,
	P_ENV1_POLARITY,
	P_ENV2_KEY,
	P_LFO_RATE,
	P_LFO_DELAY,
	P_LFO_WAVE,
	P_PORTAMENTO,
	P_PORTA_MODE,
	// --- Page 6: assigner, arpeggio, volume [Manual p.12-13]
	P_ASSIGN,
	P_HOLD,
	P_ARP_MODE,
	P_ARP_RANGE,
	P_ARP_RATE,
	P_ARP_CLOCK,
	P_VOLUME,
	P_MASTER_TUNE,
	// --- Page 7: bender section [Manual p.14]
	P_BEND_VCO,
	P_BEND_VCF,
	P_PAD_VCO,
	P_PAD_VCF,
	P_RISE_TIME,
	P_BEND_VCO1_SW,
	P_BEND_VCO2_SW,
	P_BEND_VCF_SW,
	// --- Page 8: the rest of the bender section, then what Rack adds
	P_PAD_VCO_SW,
	P_PAD_VCF_SW,
	P_PAD,
	P_BENDER,
	P_BALANCE,
	P_PHASE_RESET,
	P_OUT_SPREAD,
	P_VOICE_SPREAD,
	// --- A button, not a setting
	P_TUNE,
	P_COUNT
};

struct ParamInfo {
	const char* name;
	float min, max, initial;
	bool stepped;  // whole numbers only
};

/** The table. The initial values are a blank sound: VCO-1 alone, a sawtooth at
8', both filters open, an organ envelope, nothing modulated. VOLUME opens at
7, where one voice gives +/-2.5 V. */
inline const ParamInfo& paramInfo(int id) {
	static const ParamInfo table[P_COUNT] = {
		{"VCO-1 range", 0.f, 3.f, 1.f, true},
		{"VCO-1 waveform", 0.f, 3.f, 1.f, true},
		{"Cross mod", 0.f, 1.f, 0.f, false},
		{"VCO-2 range", 0.f, 36.f, 12.f, true},
		{"VCO-2 fine tune", -1.f, 1.f, 0.f, false},
		{"VCO-2 waveform", 0.f, 3.f, 1.f, true},
		{"VCO-2 sync", 0.f, 1.f, 0.f, true},
		{"VCO-2 low freq", 0.f, 1.f, 0.f, true},

		{"VCO LFO mod", 0.f, 1.f, 0.f, false},
		{"VCO ENV-1 mod", 0.f, 1.f, 0.f, false},
		{"Freq mod to", 0.f, 2.f, 1.f, true},
		{"Pulse width mod", 0.f, 1.f, 0.f, false},
		{"PWM mode", 0.f, 2.f, 1.f, true},
		{"Source mix", 0.f, 1.f, 0.f, false},
		{"HPF cutoff", 0.f, 1.f, 0.f, false},
		{"VCA level", 0.f, 1.f, kLevelNominal, false},

		{"VCF cutoff", 0.f, 1.f, 1.f, false},
		{"VCF resonance", 0.f, 1.f, 0.f, false},
		{"VCF slope", 0.f, 1.f, 1.f, true},
		{"VCF env mod", 0.f, 1.f, 0.f, false},
		{"VCF env select", 0.f, 1.f, 0.f, true},
		{"VCF LFO mod", 0.f, 1.f, 0.f, false},
		{"VCF key follow", 0.f, 1.f, 0.f, false},
		{"VCA LFO mod", 0.f, 3.f, 0.f, true},

		{"ENV-1 attack", 0.f, 1.f, 0.f, false},
		{"ENV-1 decay", 0.f, 1.f, 0.f, false},
		{"ENV-1 sustain", 0.f, 1.f, 1.f, false},
		{"ENV-1 release", 0.f, 1.f, 0.f, false},
		{"ENV-2 attack", 0.f, 1.f, 0.f, false},
		{"ENV-2 decay", 0.f, 1.f, 0.f, false},
		{"ENV-2 sustain", 0.f, 1.f, 1.f, false},
		{"ENV-2 release", 0.f, 1.f, 0.f, false},

		{"ENV-1 key follow", 0.f, 1.f, 0.f, true},
		{"ENV-1 polarity", 0.f, 1.f, 0.f, true},
		{"ENV-2 key follow", 0.f, 1.f, 0.f, true},
		{"LFO rate", 0.f, 1.f, 0.5f, false},
		{"LFO delay time", 0.f, 1.f, 0.f, false},
		{"LFO waveform", 0.f, 3.f, 0.f, true},
		{"Portamento", 0.f, 1.f, 0.f, false},
		{"Portamento mode", 0.f, 2.f, 1.f, true},

		{"Assign mode", 0.f, 3.f, 2.f, true},
		{"Hold", 0.f, 1.f, 0.f, true},
		{"Arpeggio mode", 0.f, 4.f, 0.f, true},
		{"Arpeggio range", 1.f, 4.f, 1.f, true},
		{"Arpeggio rate", 0.f, 1.f, 0.5f, false},
		{"Arpeggio clock", 0.f, 1.f, 0.f, true},
		{"Volume", 0.f, 1.f, 0.7f, false},
		{"Master tune", -1.f, 1.f, 0.f, false},

		{"Bend: VCO", 0.f, 1.f, 0.125f, false},
		{"Bend: VCF", 0.f, 1.f, 0.f, false},
		{"LFO mod: VCO", 0.f, 1.f, 0.2f, false},
		{"LFO mod: VCF", 0.f, 1.f, 0.f, false},
		{"LFO mod rise time", 0.f, 1.f, 0.f, false},
		{"VCO-1 bend", 0.f, 1.f, 1.f, true},
		{"VCO-2 bend", 0.f, 1.f, 1.f, true},
		{"VCF bend", 0.f, 1.f, 0.f, true},

		{"VCO LFO mod switch", 0.f, 1.f, 1.f, true},
		{"VCF LFO mod switch", 0.f, 1.f, 0.f, true},
		{"LFO modulation pad", 0.f, 1.f, 0.f, true},
		{"Bender", -1.f, 1.f, 0.f, false},
		{"Balance", 0.f, 1.f, 0.5f, false},
		{"Phase reset", 0.f, 1.f, 0.f, true},
		{"Output spread", 0.f, 1.f, 0.f, true},
		{"Voice spread", 0.f, 4.f, 1.f, false},

		{"Tune", 0.f, 1.f, 0.f, true},
	};
	return table[std::min(std::max(id, 0), (int) P_COUNT - 1)];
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
The positions of a switch are numbered from the top of the panel down, those
of a rotary selector clockwise [Manual p.8]. */
inline void readPanel(const float* values, Patch& p, Controls& c) {
	auto v = [&](int id) { return paramValue(id, values[id]); };
	auto i = [&](int id) { return (int) v(id); };
	p.range1 = i(P_VCO1_RANGE);        // 16', 8', 4', 2'
	p.wave1 = i(P_VCO1_WAVE);          // triangle, sawtooth, pulse, square
	p.crossMod = v(P_CROSS_MOD);
	p.range2 = i(P_VCO2_RANGE);        // "quantized so that the pitch will change in half steps" [Manual p.16]
	p.fine2 = v(P_VCO2_FINE);
	p.wave2 = i(P_VCO2_WAVE);          // sine, sawtooth, pulse, noise
	p.sync = i(P_SYNC);
	p.low2 = i(P_VCO2_LOW);
	p.vcoLfo = v(P_VCO_LFO);
	p.vcoEnv = v(P_VCO_ENV);
	p.freqMod = i(P_FREQ_MOD);         // VCO-1, BOTH, VCO-2
	p.pwm = v(P_PWM);
	p.pwmMode = i(P_PWM_MODE);         // LFO, MANUAL, ENV-1
	p.sourceMix = v(P_SOURCE_MIX);
	p.hpf = v(P_HPF);
	p.vcaLevel = v(P_VCA_LEVEL);
	p.cutoff = v(P_CUTOFF);
	p.resonance = v(P_RESONANCE);
	p.slope24 = i(P_SLOPE);            // -12 dB/oct above, -24 dB/oct below
	p.vcfEnv = v(P_VCF_ENV);
	p.vcfEnv2 = i(P_VCF_ENV_SEL);      // ENV-1 above, ENV-2 below
	p.vcfLfo = v(P_VCF_LFO);
	p.keyFollow = v(P_KEY_FOLLOW);
	p.vcaLfo = i(P_VCA_LFO);
	for (int e = 0; e < 2; e++) {
		p.a[e] = v(P_A1 + 4 * e);
		p.d[e] = v(P_D1 + 4 * e);
		p.s[e] = v(P_S1 + 4 * e);
		p.r[e] = v(P_R1 + 4 * e);
	}
	p.envKeyFollow[0] = i(P_ENV1_KEY);
	p.invert1 = i(P_ENV1_POLARITY);
	p.envKeyFollow[1] = i(P_ENV2_KEY);
	p.lfoRate = v(P_LFO_RATE);
	p.lfoDelay = v(P_LFO_DELAY);
	p.lfoWave = i(P_LFO_WAVE);         // sine, sawtooth, square, random

	c.portamento = v(P_PORTAMENTO);
	c.portaMode = i(P_PORTA_MODE);     // UPPER ONLY, OFF, ON
	c.assign = i(P_ASSIGN);            // SOLO, UNISON, POLY 1, POLY 2
	c.hold = i(P_HOLD);
	c.arpMode = i(P_ARP_MODE);         // off, UP, DOWN, U&D, RANDOM
	c.arpRange = i(P_ARP_RANGE);
	c.arpRate = v(P_ARP_RATE);
	c.arpExternal = i(P_ARP_CLOCK);    // INT, EXT
	c.volume = v(P_VOLUME);
	c.masterTune = v(P_MASTER_TUNE);
	c.bendVco = v(P_BEND_VCO);
	c.bendVcf = v(P_BEND_VCF);
	c.padVco = v(P_PAD_VCO);
	c.padVcf = v(P_PAD_VCF);
	c.riseTime = v(P_RISE_TIME);
	c.bendVco1 = i(P_BEND_VCO1_SW);
	c.bendVco2 = i(P_BEND_VCO2_SW);
	c.bendVcfOn = i(P_BEND_VCF_SW);
	c.padVcoOn = i(P_PAD_VCO_SW);
	c.padVcfOn = i(P_PAD_VCF_SW);
	c.pad = i(P_PAD);
	c.bender = v(P_BENDER);
	c.balance = v(P_BALANCE);
	c.phaseReset = i(P_PHASE_RESET);
	c.spreadOut = i(P_OUT_SPREAD);
	c.voiceSpread = v(P_VOICE_SPREAD);
	c.tune = i(P_TUNE);
}

}  // namespace jupiter8
