// The parameters of the module: their numbers, names and ranges, and the way
// to and from a tone. Free of <rack.hpp>: the Rack module, the preset tool
// (tools/make_presets.cpp) and the tests share this one list, so the numbers
// in a preset file are those of the module.
//
// The numbers are laid out in pages of eight, for the eight encoders of a
// controller: the tone as a whole, the vibrato and the wave forms, then for
// each line its key follow and envelope points, and for each of its three
// envelopes a page of eight rates and a page of eight levels.
#pragma once
#include "Cz.hpp"

#include <cstdio>
#include <string>

namespace cz101 {

/** The keys of the panel, from left to right [Manual, pp. 5-11]. */
enum Button {
	// EFFECT
	B_BEND_RANGE,
	B_VIBRATO_ON,
	B_PORTAMENTO_TIME,
	B_PORTAMENTO_ON,
	B_SOLO,
	B_TONE_MIX,
	B_TRANSPOSE,
	// PROGRAMMER
	B_PRESET,
	B_INTERNAL,
	B_CARTRIDGE,
	B_COMPARE,
	B_TONE,           // 8 tone selectors
	B_SELECT = B_TONE + 8,
	B_WRITE,
	B_MIDI,
	// DATA ENTRY
	B_VALUE_DOWN,
	B_VALUE_UP,
	B_CURSOR_LEFT,
	B_CURSOR_RIGHT,
	// PARAMETER
	B_STEP_DOWN,
	B_STEP_UP,
	B_SUSTAIN,
	B_END,
	B_INITIALIZE,
	B_VIBRATO,
	B_OCTAVE,
	B_LINE,           // 6 per line: WAVE FORM, DCO ENV, DCW KEY FOLLOW, DCW ENV, DCA KEY FOLLOW, DCA ENV
	B_DETUNE = B_LINE + 12,
	B_LINE_SELECT,
	B_RING,
	B_NOISE,
	B_TUNE_DOWN,
	B_TUNE_UP,
	B_COUNT
};

enum ParamId {
	// Page 1: the tone as a whole.
	PARAM_LINE_SELECT,
	PARAM_OCTAVE,
	PARAM_DETUNE_SIGN,
	PARAM_DETUNE_OCTAVE,
	PARAM_DETUNE_NOTE,
	PARAM_DETUNE_FINE,
	PARAM_RING,
	PARAM_NOISE,
	// Page 2: the vibrato and the wave forms.
	PARAM_VIBRATO_WAVE,
	PARAM_VIBRATO_DELAY,
	PARAM_VIBRATO_RATE,
	PARAM_VIBRATO_DEPTH,
	PARAM_WAVE,       // 4: line 1 first, second; line 2 first, second
	// Pages 3 and 4, one per line: DCW key follow, DCA key follow, then the
	// sustain point and the end point of the DCO, DCW and DCA envelopes.
	PARAM_LINE = 16,
	// Pages 5 to 16: for line 1 then line 2, for DCO, DCW then DCA, eight
	// rates then eight levels.
	PARAM_ENV = 32,
	VOICE_PARAMS = 128,  // what a tone is made of
	// Page 17: the EFFECT section, the tuning and the volume.
	PARAM_BEND_RANGE = VOICE_PARAMS,
	PARAM_PORTAMENTO_TIME,
	PARAM_PORTAMENTO_ON,
	PARAM_VIBRATO_ON,
	PARAM_SOLO,
	PARAM_TRANSPOSE,
	PARAM_MASTER_TUNE,
	PARAM_VOLUME,
	// What Rack adds, and the wheel.
	PARAM_VELOCITY_AMP,
	PARAM_VELOCITY_WAVE,
	PARAM_BEND,
	PARAM_BUTTON,     // B_COUNT
	PARAMS_TOTAL = PARAM_BUTTON + B_COUNT
};

inline int waveParam(int line, int second) {
	return PARAM_WAVE + 2 * line + second;
}
/** `kind` is ENV_DCW or ENV_DCA. */
inline int followParam(int line, int kind) {
	return PARAM_LINE + 8 * line + (kind == ENV_DCA ? 1 : 0);
}
inline int sustainParam(int line, int kind) {
	return PARAM_LINE + 8 * line + 2 + 2 * kind;
}
inline int endParam(int line, int kind) {
	return sustainParam(line, kind) + 1;
}
inline int rateParam(int line, int kind, int step) {
	return PARAM_ENV + 48 * line + 16 * kind + step;
}
inline int levelParam(int line, int kind, int step) {
	return rateParam(line, kind, step) + 8;
}

struct ParamSpec {
	std::string name;
	float min = 0.f, max = 1.f, def = 0.f;
	bool integer = true;
};

/** A tone as the values of the parameters 0 to VOICE_PARAMS - 1: what the
display shows. */
inline void toneToValues(const Tone& t, float* values) {
	values[PARAM_LINE_SELECT] = t.lineSelect;
	values[PARAM_OCTAVE] = t.octave;
	values[PARAM_DETUNE_SIGN] = t.detuneDown;
	values[PARAM_DETUNE_OCTAVE] = t.detuneOctave;
	values[PARAM_DETUNE_NOTE] = t.detuneNote;
	values[PARAM_DETUNE_FINE] = t.detuneFine;
	values[PARAM_RING] = t.ring;
	values[PARAM_NOISE] = t.noise;
	values[PARAM_VIBRATO_WAVE] = t.vibratoWave;
	values[PARAM_VIBRATO_DELAY] = t.vibratoDelay;
	values[PARAM_VIBRATO_RATE] = t.vibratoRate;
	values[PARAM_VIBRATO_DEPTH] = t.vibratoDepth;
	for (int l = 0; l < 2; l++) {
		const LineData& d = t.line[l];
		values[waveParam(l, 0)] = d.first;
		values[waveParam(l, 1)] = d.second;
		values[followParam(l, ENV_DCW)] = d.dcwFollow;
		values[followParam(l, ENV_DCA)] = d.dcaFollow;
		for (int kind = 0; kind < 3; kind++) {
			values[sustainParam(l, kind)] = d.env[kind].sustain;
			values[endParam(l, kind)] = d.env[kind].end;
			for (int i = 0; i < kSteps; i++) {
				values[rateParam(l, kind, i)] = d.env[kind].rate[i];
				values[levelParam(l, kind, i)] = d.env[kind].level[i];
			}
		}
	}
}

inline void valuesToTone(const float* values, Tone& t) {
	auto get = [&](int id, int lo, int hi) { return clampi((int) std::lround(values[id]), lo, hi); };
	t.lineSelect = (uint8_t) get(PARAM_LINE_SELECT, 0, 3);
	t.octave = (int8_t) get(PARAM_OCTAVE, -1, 1);
	t.detuneDown = (uint8_t) get(PARAM_DETUNE_SIGN, 0, 1);
	t.detuneOctave = (uint8_t) get(PARAM_DETUNE_OCTAVE, 0, 3);
	t.detuneNote = (uint8_t) get(PARAM_DETUNE_NOTE, 0, 11);
	t.detuneFine = (uint8_t) get(PARAM_DETUNE_FINE, 0, 60);
	t.ring = (uint8_t) get(PARAM_RING, 0, 1);
	t.noise = (uint8_t) get(PARAM_NOISE, 0, 1);
	t.vibratoWave = (uint8_t) get(PARAM_VIBRATO_WAVE, 1, 4);
	t.vibratoDelay = (uint8_t) get(PARAM_VIBRATO_DELAY, 0, 99);
	t.vibratoRate = (uint8_t) get(PARAM_VIBRATO_RATE, 0, 99);
	t.vibratoDepth = (uint8_t) get(PARAM_VIBRATO_DEPTH, 0, 99);
	for (int l = 0; l < 2; l++) {
		LineData& d = t.line[l];
		d.first = (uint8_t) get(waveParam(l, 0), 1, 8);
		d.second = (uint8_t) get(waveParam(l, 1), 0, 8);
		d.dcwFollow = (uint8_t) get(followParam(l, ENV_DCW), 0, 9);
		d.dcaFollow = (uint8_t) get(followParam(l, ENV_DCA), 0, 9);
		for (int kind = 0; kind < 3; kind++) {
			d.env[kind].sustain = (uint8_t) get(sustainParam(l, kind), 0, 8);
			d.env[kind].end = (uint8_t) get(endParam(l, kind), 1, 8);
			for (int i = 0; i < kSteps; i++) {
				d.env[kind].rate[i] = (uint8_t) get(rateParam(l, kind, i), 0, 99);
				d.env[kind].level[i] = (uint8_t) get(levelParam(l, kind, i), 0, 99);
			}
		}
	}
}

/** The EFFECT section and the added controls from the values of all the
parameters. */
inline void valuesToSettings(const float* values, Settings& s) {
	auto get = [&](int id, int lo, int hi) { return clampi((int) std::lround(values[id]), lo, hi); };
	s.bendRange = get(PARAM_BEND_RANGE, 0, 12);
	s.portamentoTime = get(PARAM_PORTAMENTO_TIME, 0, 99);
	s.portamentoOn = get(PARAM_PORTAMENTO_ON, 0, 1) != 0;
	s.vibratoOn = get(PARAM_VIBRATO_ON, 0, 1) != 0;
	s.solo = get(PARAM_SOLO, 0, 1) != 0;
	s.transpose = get(PARAM_TRANSPOSE, -5, 6);
	s.masterTune = get(PARAM_MASTER_TUNE, -64, 63);
	s.velocityAmp = clampf(values[PARAM_VELOCITY_AMP], 0.f, 1.f);
	s.velocityWave = clampf(values[PARAM_VELOCITY_WAVE], 0.f, 1.f);
}

inline ParamSpec paramSpec(int id) {
	static const char* const kinds[3] = {"DCO", "DCW", "DCA"};
	static const char* const buttons[B_COUNT] = {"Bend range", "Vibrato on/off", "Portamento time", "Portamento on/off", "Solo",
		"Tone mix", "Key transpose", "Preset", "Internal", "Cartridge", "Compare / Recall", "Tone 1 / 9", "Tone 2 / 10",
		"Tone 3 / 11", "Tone 4 / 12", "Tone 5 / 13", "Tone 6 / 14", "Tone 7 / 15", "Tone 8 / 16", "Select", "Write", "MIDI",
		"Value down / Save", "Value up / Load", "Cursor left", "Cursor right", "Env step down", "Env step up", "Env point sustain",
		"Env point end", "Initialize", "Vibrato", "Octave", "DCO 1 wave form", "DCO 1 envelope", "DCW 1 key follow",
		"DCW 1 envelope", "DCA 1 key follow", "DCA 1 envelope", "DCO 2 wave form", "DCO 2 envelope", "DCW 2 key follow",
		"DCW 2 envelope", "DCA 2 key follow", "DCA 2 envelope", "Detune", "Line select", "Ring modulation", "Noise modulation",
		"Master tune down", "Master tune up"};
	ParamSpec s;
	char buffer[64];
	if (id < VOICE_PARAMS) {
		float defaults[VOICE_PARAMS];
		toneToValues(Tone(), defaults);
		s.def = defaults[id];
	}
	if (id >= PARAM_ENV && id < VOICE_PARAMS) {
		int n = id - PARAM_ENV, line = n / 48, kind = n % 48 / 16, level = n % 16 / 8, step = n % 8;
		std::snprintf(buffer, sizeof(buffer), "%s %d %s %d", kinds[kind], line + 1, level ? "level" : "rate", step + 1);
		s.name = buffer;
		s.max = 99.f;
		return s;
	}
	if (id >= PARAM_LINE && id < PARAM_ENV) {
		int line = (id - PARAM_LINE) / 8, which = (id - PARAM_LINE) % 8;
		if (which < 2) {
			std::snprintf(buffer, sizeof(buffer), "%s %d key follow", which ? "DCA" : "DCW", line + 1);
			s.max = 9.f;
		}
		else if (which % 2 == 0) {
			std::snprintf(buffer, sizeof(buffer), "%s %d sustain point", kinds[(which - 2) / 2], line + 1);
			s.max = 8.f;
		}
		else {
			std::snprintf(buffer, sizeof(buffer), "%s %d end point", kinds[(which - 2) / 2], line + 1);
			s.min = 1.f;
			s.max = 8.f;
		}
		s.name = buffer;
		return s;
	}
	if (id >= PARAM_WAVE && id < PARAM_LINE) {
		int line = (id - PARAM_WAVE) / 2, second = (id - PARAM_WAVE) % 2;
		std::snprintf(buffer, sizeof(buffer), "DCO %d wave form %s", line + 1, second ? "second" : "first");
		s.name = buffer;
		s.min = second ? 0.f : 1.f;
		s.max = 8.f;
		return s;
	}
	if (id >= PARAM_BUTTON && id < PARAMS_TOTAL) {
		s.name = std::string(buttons[id - PARAM_BUTTON]) + " (key)";
		return s;
	}
	switch (id) {
		case PARAM_LINE_SELECT: s.name = "Line select"; s.max = 3.f; break;
		case PARAM_OCTAVE: s.name = "Octave"; s.min = -1.f; s.max = 1.f; break;
		case PARAM_DETUNE_SIGN: s.name = "Detune direction"; break;
		case PARAM_DETUNE_OCTAVE: s.name = "Detune octave"; s.max = 3.f; break;
		case PARAM_DETUNE_NOTE: s.name = "Detune note"; s.max = 11.f; break;
		case PARAM_DETUNE_FINE: s.name = "Detune fine"; s.max = 60.f; break;
		case PARAM_RING: s.name = "Ring modulation"; break;
		case PARAM_NOISE: s.name = "Noise modulation"; break;
		case PARAM_VIBRATO_WAVE: s.name = "Vibrato wave"; s.min = 1.f; s.max = 4.f; break;
		case PARAM_VIBRATO_DELAY: s.name = "Vibrato delay"; s.max = 99.f; break;
		case PARAM_VIBRATO_RATE: s.name = "Vibrato rate"; s.max = 99.f; break;
		case PARAM_VIBRATO_DEPTH: s.name = "Vibrato depth"; s.max = 99.f; break;
		case PARAM_BEND_RANGE: s.name = "Bend range"; s.max = 12.f; s.def = 2.f; break;
		case PARAM_PORTAMENTO_TIME: s.name = "Portamento time"; s.max = 99.f; break;
		case PARAM_PORTAMENTO_ON: s.name = "Portamento"; break;
		case PARAM_VIBRATO_ON: s.name = "Vibrato"; s.def = 1.f; break;
		case PARAM_SOLO: s.name = "Solo"; break;
		case PARAM_TRANSPOSE: s.name = "Key transpose"; s.min = -5.f; s.max = 6.f; break;
		case PARAM_MASTER_TUNE: s.name = "Master tune"; s.min = -64.f; s.max = 63.f; break;
		case PARAM_VOLUME: s.name = "Volume"; s.def = kVolumeDefault; s.integer = false; break;
		case PARAM_VELOCITY_AMP: s.name = "Velocity to amplitude"; s.integer = false; break;
		case PARAM_VELOCITY_WAVE: s.name = "Velocity to wave"; s.integer = false; break;
		case PARAM_BEND: s.name = "Pitch bend wheel"; s.min = -1.f; s.integer = false; break;
		default: break;
	}
	return s;
}

}  // namespace cz101
