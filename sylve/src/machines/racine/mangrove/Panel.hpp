// The controls of the module as a table: their order, names, ranges and
// starting positions. The Rack module configures its params from it, and the
// factory presets (tools/make_presets.cpp), the renders and the tests read the
// same table, so that an id means the same control everywhere. Free of
// <rack.hpp>.
//
// The order makes pages of eight encoders:
//   page 1  the hardware: PITCH, FINE, FORMANT, BARREL, AIR, the AIR
//           attenuverter, the constant switch, then PHASE RESET (strip);
//   page 2  the strip's gate envelope: ATTACK, DECAY, SUSTAIN, and AC OUT.
#pragma once
#include "Mangrove.hpp"

namespace mangrove {

enum ParamId {
	PITCH_PARAM,
	FINE_PARAM,
	FORMANT_PARAM,
	BARREL_PARAM,
	AIR_PARAM,
	AIR_AMOUNT_PARAM,
	CONSTANT_PARAM,
	PHASE_RESET_PARAM,
	ATTACK_PARAM,
	DECAY_PARAM,
	SUSTAIN_PARAM,
	AC_OUT_PARAM,
	PARAMS_LEN
};

struct ParamSpec {
	const char* name;  // short: it is what a controller shows
	float min, max, start;
	bool stepped;      // a switch: whole values only
};

// The module opens blank: the knobs at noon (C4, a triangle impulse filling
// 40% of each period, AIR at 10 V peak to peak before the shaper bites), the
// AIR attenuverter at zero, constant wave, PHASE RESET and AC OUT off. The strip's
// envelope only reaches AIR through the attenuverter, so it does nothing
// until that is turned.
static const ParamSpec kParams[PARAMS_LEN] = {
	{"Pitch", 0.f, 1.f, 0.5f, false},
	{"Fine", 0.f, 1.f, 0.5f, false},
	{"Formant", 0.f, 1.f, 0.5f, false},
	{"Barrel", 0.f, 1.f, 0.5f, false},
	{"Air", 0.f, 1.f, 0.5f, false},
	{"Air CV amount", -1.f, 1.f, 0.f, false},
	{"Constant", 0.f, 1.f, (float) CONSTANT_WAVE, true},
	{"Phase reset", 0.f, 1.f, 0.f, true},
	{"Attack", 0.f, 1.f, 0.2f, false},
	{"Decay", 0.f, 1.f, 0.4f, false},
	{"Sustain", 0.f, 1.f, 1.f, false},
	{"AC out", 0.f, 1.f, 0.f, true},
};

/** The table's starting positions, as an array of values by id. */
inline void startValues(float* values) {
	for (int i = 0; i < PARAMS_LEN; i++)
		values[i] = kParams[i].start;
}

/** The engine's controls from an array of values by id. */
inline Controls controlsOf(const float* v) {
	auto knob = [&](int id) { return clampf(v[id], kParams[id].min, kParams[id].max); };
	Controls c;
	c.pitch = knob(PITCH_PARAM);
	c.fine = knob(FINE_PARAM);
	c.formant = knob(FORMANT_PARAM);
	c.barrel = knob(BARREL_PARAM);
	c.air = knob(AIR_PARAM);
	c.airAmount = knob(AIR_AMOUNT_PARAM);
	c.constant = knob(CONSTANT_PARAM) >= 0.5f ? CONSTANT_FORMANT : CONSTANT_WAVE;
	c.phaseReset = knob(PHASE_RESET_PARAM) >= 0.5f;
	c.attack = knob(ATTACK_PARAM);
	c.decay = knob(DECAY_PARAM);
	c.sustain = knob(SUSTAIN_PARAM);
	c.acOut = knob(AC_OUT_PARAM) >= 0.5f;
	return c;
}

/** Knob positions from what they mean (for the presets and the tests). */
inline float pitchKnobFor(float hz) {
	return 0.5f + std::log2(hz / kNoonHz) / kPitchOctaves;
}

/** FORMANT position for an impulse rate in octaves above (constant wave:
the core frequency; constant formant: kNoonHz). */
inline float formantKnobFor(float octaves) {
	return kFormantUnity + octaves / kFormantOctaves;
}

/** FORMANT position, constant formant, for an impulse whose rise and fall
together last 1/hz. */
inline float formantKnobForHz(float hz) {
	return formantKnobFor(std::log2(hz / kNoonHz));
}

inline float attackKnobFor(float seconds) {
	return std::log10(seconds / 0.0005f) / 4.f;
}

inline float decayKnobFor(float seconds) {
	return std::log10(seconds / 0.005f) / 3.30103f;
}

}  // namespace mangrove
