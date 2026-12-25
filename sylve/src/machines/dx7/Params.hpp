// The parameters of the module: their numbers, names and ranges, and the way
// to and from a voice. Free of <rack.hpp>: the Rack module, the preset tool
// (tools/make_presets.cpp) and the tests share this one list, so the numbers
// in a preset file are those of the module.
#pragma once
#include "Fm7.hpp"

#include <cstdio>
#include <string>

namespace fm7 {

/** The parameters of one operator, in the order of the single voice format
[SysEx D], then its on/off switch. */
enum OpParam {
	OP_RATE,          // 4
	OP_LEVEL = 4,     // 4
	OP_BREAK_POINT = 8,
	OP_LEFT_DEPTH,
	OP_RIGHT_DEPTH,
	OP_LEFT_CURVE,
	OP_RIGHT_CURVE,
	OP_RATE_SCALING,
	OP_AMP_MOD_SENS,
	OP_VELOCITY_SENS,
	OP_OUTPUT_LEVEL,
	OP_MODE,
	OP_COARSE,
	OP_FINE,
	OP_DETUNE,
	OP_ON,
	OP_PARAMS
};

/** The buttons of the panel. */
enum Button {
	B_1,              // 32 numbered buttons
	B_STORE = 32,
	B_PROTECT_INTERNAL,
	B_PROTECT_CARTRIDGE,
	B_OPERATOR_SELECT,
	B_EDIT,
	B_MEMORY_INTERNAL,
	B_MEMORY_CARTRIDGE,
	B_FUNCTION,
	B_NO,
	B_YES,
	B_COUNT
};

enum ParamId {
	PARAM_OP = 0,     // OP_PARAMS for operator 1, then operator 2...
	PARAM_ALGORITHM = kOps * OP_PARAMS,
	PARAM_FEEDBACK,
	PARAM_OSC_SYNC,
	PARAM_PITCH_RATE,                        // 4
	PARAM_PITCH_LEVEL = PARAM_PITCH_RATE + 4,  // 4
	PARAM_LFO_SPEED = PARAM_PITCH_LEVEL + 4,
	PARAM_LFO_DELAY,
	PARAM_LFO_PITCH_DEPTH,
	PARAM_LFO_AMP_DEPTH,
	PARAM_LFO_SYNC,
	PARAM_LFO_WAVE,
	PARAM_PITCH_MOD_SENS,
	PARAM_TRANSPOSE,
	VOICE_PARAMS,     // what a voice is made of: 151 parameters
	// The FUNCTION mode.
	PARAM_MASTER_TUNE = VOICE_PARAMS,
	PARAM_BEND_RANGE,
	PARAM_SOURCE_RANGE,                           // 4: wheel, foot, breath, aftertouch
	PARAM_SOURCE_PITCH = PARAM_SOURCE_RANGE + 4,  // 4
	PARAM_SOURCE_AMP = PARAM_SOURCE_PITCH + 4,    // 4
	PARAM_SOURCE_BIAS = PARAM_SOURCE_AMP + 4,     // 4
	// The controls of the panel.
	PARAM_VOLUME = PARAM_SOURCE_BIAS + 4,
	PARAM_DATA,
	PARAM_WHEEL,
	PARAM_BEND,
	PARAM_BUTTON,     // B_COUNT
	// (lot 0812D repliques) FUNCTION 2, 5, 6, 7, after every other id (the old
	// patches keep theirs; absent = 0, the engine as before).
	PARAM_POLY_MONO = PARAM_BUTTON + B_COUNT,
	PARAM_PORTA_MODE,
	PARAM_GLISSANDO,
	PARAM_PORTA_TIME,
	PARAMS_TOTAL
};

inline int opParam(int op, int which) {
	return PARAM_OP + op * OP_PARAMS + which;
}

struct ParamSpec {
	std::string name;
	float min = 0.f, max = 1.f, def = 0.f;
	bool integer = true;
};

inline ParamSpec paramSpec(int id) {
	static const char* const sources[4] = {"Mod wheel", "Foot control", "Breath control", "Aftertouch"};
	static const char* const buttons[10] = {"Store", "Memory protect internal", "Memory protect cartridge",
		"Operator select", "Edit / Compare", "Memory select internal", "Memory select cartridge", "Function", "No / -1 / Off",
		"Yes / +1 / On"};
	const Patch init;
	ParamSpec s;
	char buffer[64];
	if (id < PARAM_ALGORITHM) {
		int op = id / OP_PARAMS, which = id % OP_PARAMS;
		static const char* const names[OP_PARAMS] = {"EG rate 1", "EG rate 2", "EG rate 3", "EG rate 4", "EG level 1",
			"EG level 2", "EG level 3", "EG level 4", "Break point", "Left depth", "Right depth", "Left curve", "Right curve",
			"Rate scaling", "Amp mod sens", "Velocity sens", "Output level", "Osc mode", "Freq coarse", "Freq fine", "Detune",
			"On"};
		std::snprintf(buffer, sizeof(buffer), "Op%d %s", op + 1, names[which]);
		s.name = buffer;
		uint8_t bytes[kVoiceBytes];
		toVoiceBytes(init, bytes);
		if (which == OP_ON) {
			s.max = 1.f;
			s.def = 1.f;
		}
		else {
			s.max = kOpMax[which];
			s.def = bytes[21 * (kOps - 1 - op) + which];
		}
		return s;
	}
	if (id < VOICE_PARAMS) {
		static const char* const names[19] = {"Pitch EG rate 1", "Pitch EG rate 2", "Pitch EG rate 3", "Pitch EG rate 4",
			"Pitch EG level 1", "Pitch EG level 2", "Pitch EG level 3", "Pitch EG level 4", "Algorithm", "Feedback",
			"Osc key sync", "LFO speed", "LFO delay", "LFO pitch depth", "LFO amp depth", "LFO key sync", "LFO wave",
			"Pitch mod sens", "Transpose"};
		// Number in the single voice format, after the operators.
		static const int8_t order[19] = {8, 9, 10, 0, 1, 2, 3, 4, 5, 6, 7, 11, 12, 13, 14, 15, 16, 17, 18};
		int k = order[id - PARAM_ALGORITHM];
		uint8_t bytes[kVoiceBytes];
		toVoiceBytes(init, bytes);
		s.name = names[k];
		s.max = kVoiceMax[k];
		s.def = bytes[126 + k];
		return s;
	}
	if (id == PARAM_MASTER_TUNE) {
		s.name = "Master tune";
		s.max = 255.f;
		s.def = 128.f;
	}
	else if (id == PARAM_BEND_RANGE) {
		s.name = "Pitch bend range";
		s.max = 12.f;
		s.def = 2.f;
	}
	else if (id < PARAM_SOURCE_PITCH) {
		s.name = std::string(sources[id - PARAM_SOURCE_RANGE]) + " range";
		s.max = 99.f;
	}
	else if (id < PARAM_SOURCE_AMP)
		s.name = std::string(sources[id - PARAM_SOURCE_PITCH]) + " to pitch";
	else if (id < PARAM_SOURCE_BIAS)
		s.name = std::string(sources[id - PARAM_SOURCE_AMP]) + " to amplitude";
	else if (id < PARAM_VOLUME)
		s.name = std::string(sources[id - PARAM_SOURCE_BIAS]) + " to EG bias";
	else if (id == PARAM_VOLUME) {
		s.name = "Volume";
		s.def = kVolumeDefault;
		s.integer = false;
	}
	else if (id == PARAM_DATA) {
		s.name = "Data entry";
		s.integer = false;
	}
	else if (id == PARAM_WHEEL) {
		s.name = "Modulation wheel";
		s.integer = false;
	}
	else if (id == PARAM_BEND) {
		s.name = "Pitch bend wheel";
		s.min = -1.f;
		s.integer = false;
	}
	else if (id < PARAM_BUTTON + 32) {
		std::snprintf(buffer, sizeof(buffer), "Button %d", id - PARAM_BUTTON + 1);
		s.name = buffer;
	}
	else if (id < PARAM_BUTTON + B_COUNT)
		s.name = buttons[id - PARAM_BUTTON - 32];
	else if (id == PARAM_POLY_MONO)
		s.name = "Poly / mono";
	else if (id == PARAM_PORTA_MODE)
		s.name = "Portamento mode";
	else if (id == PARAM_GLISSANDO)
		s.name = "Glissando";
	else if (id == PARAM_PORTA_TIME) {
		s.name = "Portamento time";
		s.max = 99.f;
	}
	return s;
}

/** A voice as the values of the parameters 0 to VOICE_PARAMS - 1. */
inline void patchToValues(const Patch& p, float* values) {
	uint8_t bytes[kVoiceBytes];
	toVoiceBytes(p, bytes);
	for (int op = 0; op < kOps; op++) {
		for (int k = 0; k < 21; k++)
			values[opParam(op, k)] = bytes[21 * (kOps - 1 - op) + k];
		values[opParam(op, OP_ON)] = p.op[op].on ? 1.f : 0.f;
	}
	const uint8_t* g = bytes + 126;
	values[PARAM_ALGORITHM] = g[8];
	values[PARAM_FEEDBACK] = g[9];
	values[PARAM_OSC_SYNC] = g[10];
	for (int i = 0; i < 4; i++) {
		values[PARAM_PITCH_RATE + i] = g[i];
		values[PARAM_PITCH_LEVEL + i] = g[4 + i];
	}
	for (int i = 0; i < 8; i++)
		values[PARAM_LFO_SPEED + i] = g[11 + i];
}

inline void valuesToPatch(const float* values, Patch& p) {
	uint8_t bytes[kVoiceBytes];
	toVoiceBytes(p, bytes);  // keeps the name
	auto byte = [](float v) { return (uint8_t) clampi((int) std::lround(v), 0, 127); };
	for (int op = 0; op < kOps; op++)
		for (int k = 0; k < 21; k++)
			bytes[21 * (kOps - 1 - op) + k] = byte(values[opParam(op, k)]);
	uint8_t* g = bytes + 126;
	g[8] = byte(values[PARAM_ALGORITHM]);
	g[9] = byte(values[PARAM_FEEDBACK]);
	g[10] = byte(values[PARAM_OSC_SYNC]);
	for (int i = 0; i < 4; i++) {
		g[i] = byte(values[PARAM_PITCH_RATE + i]);
		g[4 + i] = byte(values[PARAM_PITCH_LEVEL + i]);
	}
	for (int i = 0; i < 8; i++)
		g[11 + i] = byte(values[PARAM_LFO_SPEED + i]);
	fromVoiceBytes(bytes, p);
	for (int op = 0; op < kOps; op++)
		p.op[op].on = values[opParam(op, OP_ON)] >= 0.5f;
}

/** (lot 0812D repliques) POLY / MONO, PORTAMENTO MODE, GLISSANDO and
PORTAMENTO TIME from the values of all the parameters. */
inline void monoPortaFromValues(const float* values, Function& f) {
	auto round = [&](int id, int max) { return (uint8_t) clampi((int) std::lround(values[id]), 0, max); };
	f.mono = round(PARAM_POLY_MONO, 1);
	f.portaMode = round(PARAM_PORTA_MODE, 1);
	f.glissando = round(PARAM_GLISSANDO, 1);
	f.portaTime = round(PARAM_PORTA_TIME, 99);
}

/** The FUNCTION parameters from the values of all the parameters. */
inline void valuesToFunction(const float* values, Function& f) {
	auto round = [&](int id, int max) { return (uint8_t) clampi((int) std::lround(values[id]), 0, max); };
	f.masterTune = round(PARAM_MASTER_TUNE, 255);
	f.bendRange = round(PARAM_BEND_RANGE, 12);
	for (int s = 0; s < SRC_COUNT; s++) {
		f.range[s] = round(PARAM_SOURCE_RANGE + s, 99);
		f.assign[s] = (uint8_t) ((round(PARAM_SOURCE_PITCH + s, 1) ? ASSIGN_PITCH : 0)
			| (round(PARAM_SOURCE_AMP + s, 1) ? ASSIGN_AMPLITUDE : 0) | (round(PARAM_SOURCE_BIAS + s, 1) ? ASSIGN_EG_BIAS : 0));
	}
	monoPortaFromValues(values, f);
}

}  // namespace fm7
