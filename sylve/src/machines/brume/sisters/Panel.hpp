// The controls of the module as a table: their order, names, ranges and
// starting positions. The Rack module configures its params from it, and the
// factory presets (tools/make_presets.cpp), the renders and the tests read the
// same table, so that an id means the same control everywhere. Free of
// <rack.hpp>.
//
// The order is that of a page of eight encoders: the three big knobs, the FM
// attenuverter, the switch. The hardware has nothing else, and nothing is
// added for Rack.
#pragma once
#include "Sisters.hpp"

namespace sisters {

enum ParamId {
	FREQ_PARAM,
	SPAN_PARAM,
	QUALITY_PARAM,
	FM_PARAM,
	MODE_PARAM,
	PARAMS_LEN
};

struct ParamSpec {
	const char* name;  // short: it is what a controller shows
	float min, max, start;
	bool stepped;      // a switch: whole values only
};

// The module opens blank: the knobs at noon (FREQ on C5, SPAN two octaves and
// a third each side, QUALITY at its non-resonant point with the !Q VCAs
// closed), the FM attenuverter at zero, crossover.
static const ParamSpec kParams[PARAMS_LEN] = {
	{"Freq", 0.f, 1.f, 0.5f, false},
	{"Span", 0.f, 1.f, 0.5f, false},
	{"Quality", 0.f, 1.f, 0.5f, false},
	{"FM amount", -1.f, 1.f, 0.f, false},
	{"Mode", 0.f, 1.f, (float) MODE_CROSSOVER, true},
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
	c.freq = knob(FREQ_PARAM);
	c.span = knob(SPAN_PARAM);
	c.quality = knob(QUALITY_PARAM);
	c.fm = knob(FM_PARAM);
	c.mode = knob(MODE_PARAM) >= 0.5f ? MODE_FORMANT : MODE_CROSSOVER;
	return c;
}

}  // namespace sisters
