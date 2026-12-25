// Black Polivoks VCF: the list of the Rack parameters. Free of <rack.hpp>:
// the module, the renders, the tests and the tool that writes the factory
// presets all read the parameters from here, so an id means the same thing
// everywhere.
//
// One page of eight for a controller: the five knobs of the panel, the BP/LP
// switch, then the strip's FINE. Ids are in saved patches and in the presets:
// add at the end, never move.
#pragma once
#include "Polivoks.hpp"

namespace polivcf {

// X(id, name, minimum, maximum, default, steps)   steps: 1 = a switch
#define POLIVCF_PARAMS(X) \
	/* --- the panel --- */ \
	X(CUTOFF, "Cutoff", 0.f, 1.f, 0.5f, 0) \
	X(RESONANCE, "Resonance", 0.f, 1.f, 0.f, 0) \
	X(IN_LEVEL, "In level", 0.f, 1.f, 1.f, 0) \
	X(CV1_LEVEL, "CV1 level", 0.f, 1.f, 0.f, 0) \
	X(CV2_LEVEL, "CV2 level", 0.f, 1.f, 0.f, 0) \
	X(MODE, "Mode", 0.f, 1.f, 0.f, 1) \
	/* --- the strip (added for Rack) --- */ \
	X(FINE, "Fine", -1.f, 1.f, 0.f, 0)

enum ParamId {
#define X(id, name, lo, hi, def, steps) P_##id,
	POLIVCF_PARAMS(X)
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
	POLIVCF_PARAMS(X)
#undef X
};

/** The panel as the module opens: every parameter at its default. CUTOFF at
mid travel (about 1.3 kHz), RESONANCE at 0, IN LEVEL full (the input buffer
at gain 1), the CV knobs at 0, LP. */
inline void defaultParams(float* v) {
	for (int i = 0; i < P_COUNT; i++)
		v[i] = kParams[i].def;
}

/** The engine's settings from a set of parameter values (`v` has P_COUNT
values). MODE: 0 = LP (the switch down, as printed), 1 = BP. */
inline void paramsFromValues(const float* v, Params& p) {
	p.cutoff = v[P_CUTOFF];
	p.resonance = v[P_RESONANCE];
	p.inLevel = v[P_IN_LEVEL];
	p.cv1Level = v[P_CV1_LEVEL];
	p.cv2Level = v[P_CV2_LEVEL];
	p.bandPass = v[P_MODE] > 0.5f;
	p.fine = v[P_FINE];
}

}  // namespace polivcf
