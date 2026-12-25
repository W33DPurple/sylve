// The list of the Rack parameters of the Arbhar, and how a set of their
// values becomes an engine Frame. Free of <rack.hpp>: the module, the tests,
// the renders and the tool that writes the factory presets all read the
// parameters from here, so an id means the same thing everywhere.
//
// Pages of eight for the encoders of a controller:
//   1  the granular knobs: Scan, Spray, Intensity, Length, Pitch, Pitch
//      Deviation, Grain Window, Grain Direction
//   2  Layer, Dry/Wet, Output, Input, Dub, Sense, Hold, and MOD (strip: an
//      offset added to the Mod CV, so that the reverb or the delay can be set
//      without a cable)
//   3  the three buttons, then the strip: Mod target, Follow, Follow speed,
//      Follow loop, loop length from Hold
//   4  the strip: Scan CV in Follow, input mode, phase, analogue emulation,
//      onset mode, Capture CV mode, Capture button mode, accumulative
//   5  the strip: record layer lock, random timing, random amplitude,
//      quantise table, wavetable centre, Strike CV delay, Strike to Pulse,
//      Track and Hold
// The strip holds what the hardware sets with Shift combinations or in its
// preset.txt file [Manual p.57-63]; its defaults are those of the first
// factory configuration, "arbhar Classic" [Manual p.64].
// Ids are in saved patches and in the presets: add at the end, never move.
#pragma once
#include "Engine.hpp"

#include <cmath>

namespace arbhar {

// X(id, name, minimum, maximum, default, steps)   steps: 1 = whole numbers
#define ARBHAR_PARAMS(X) \
	/* --- 1: the granular knobs --- */ \
	X(SCAN, "Scan", 0.f, 1.f, 0.f, 0) \
	X(SPRAY, "Spray", 0.f, 1.f, 0.f, 0) \
	X(INTENSITY, "Intensity", 0.f, 1.f, 0.5f, 0) \
	X(LENGTH, "Length", 0.f, 1.f, 0.5f, 0) \
	X(PITCH, "Pitch", 0.f, 1.f, 0.5f, 0) \
	X(PITCH_DEV, "Pitch Deviation", 0.f, 1.f, 0.5f, 0) \
	X(WINDOW, "Grain Window", 0.f, 1.f, 0.5f, 0) \
	X(DIRECTION, "Grain Direction", 0.f, 1.f, 0.f, 0) \
	/* --- 2: layers, levels, capture, analysis --- */ \
	X(LAYER, "Layer", 0.f, 6.f, 0.f, 1) \
	X(DRY_WET, "Dry/Wet", 0.f, 1.f, 0.5f, 0) \
	X(OUT_LEVEL, "Output Level", 0.f, 1.f, 0.8f, 0) \
	X(IN_LEVEL, "Input Level", 0.f, 1.f, 0.3f, 0) \
	X(DUB, "Dub", 0.f, 1.f, 0.f, 0) \
	X(SENSE, "Sense", 0.f, 1.f, 0.5f, 0) \
	X(HOLD, "Hold", 0.f, 1.f, 0.5f, 0) \
	X(MOD, "Mod", -5.f, 5.f, 0.f, 0) \
	/* --- 3: buttons, Mod target, Follow --- */ \
	X(CAPTURE, "Capture", 0.f, 1.f, 0.f, 1) \
	X(STRIKE, "Strike", 0.f, 1.f, 0.f, 1) \
	X(SHIFT, "Shift", 0.f, 1.f, 0.f, 1) \
	X(MOD_TARGET, "Mod CV target", 0.f, 3.f, 2.f, 1) \
	X(FOLLOW, "Follow Mode", 0.f, 1.f, 0.f, 1) \
	X(FOLLOW_SPEED, "Follow speed control", 0.f, 2.f, 1.f, 1) \
	X(FOLLOW_LOOP, "Follow loop", 0.f, 1.f, 1.f, 1) \
	X(LOOP_HOLD, "Follow loop length from Hold", 0.f, 1.f, 1.f, 1) \
	/* --- 4: inputs, onset, capture modes --- */ \
	X(SCAN_CV_FOLLOW, "Scan CV in Follow", 0.f, 2.f, 1.f, 1) \
	X(INPUT_MODE, "Input mode", 0.f, 1.f, 0.f, 1) \
	X(PHASE, "Phase switch", 0.f, 1.f, 0.f, 1) \
	X(ANALOG_EMU, "Analogue emulation", 0.f, 1.f, 1.f, 1) \
	X(ONSET_MODE, "Onset mode", 0.f, 5.f, 0.f, 1) \
	X(CAPTURE_CV_MODE, "Capture CV mode", 0.f, 2.f, 0.f, 1) \
	X(CAPTURE_BTN_MODE, "Capture button mode", 0.f, 1.f, 0.f, 1) \
	X(ACCUMULATIVE, "Accumulative capture", 0.f, 1.f, 0.f, 1) \
	/* --- 5: more configuration --- */ \
	X(REC_LAYER, "Record layer lock", 0.f, 6.f, 0.f, 1) \
	X(RANDOM_TIMING, "Random timing", 0.f, 1.f, 1.f, 1) \
	X(RANDOM_AMP, "Random amplitude", 0.f, 1.f, 0.f, 1) \
	X(QUANT_TABLE, "Quantise table", 0.f, 1.f, 0.f, 1) \
	X(WT_TUNE, "Wavetable centre", -24.f, 24.f, 0.f, 1) \
	X(STRIKE_DELAY, "Strike CV delay", 0.f, 50.f, 10.f, 1) \
	X(STRIKE_TRIG, "Strike to Pulse", 0.f, 1.f, 0.f, 1) \
	X(TRACK_HOLD, "Track and Hold", 0.f, 1.f, 0.f, 1)

enum ParamId {
#define X(id, name, lo, hi, def, steps) P_##id,
	ARBHAR_PARAMS(X)
#undef X
	P_COUNT
};

struct ParamInfo {
	const char* key;   // the name of the id, as in the enum
	const char* name;  // what Rack and a controller show
	float min, max, def;
	bool steps;        // whole numbers only
};

static const ParamInfo kParams[P_COUNT] = {
#define X(id, name, lo, hi, def, steps) {#id, name, lo, hi, def, steps != 0},
	ARBHAR_PARAMS(X)
#undef X
};

/** The panel as the module opens: every parameter at its default. */
inline void defaultParams(float* v) {
	for (int i = 0; i < P_COUNT; i++)
		v[i] = kParams[i].def;
}

inline int whole(float v) {
	return (int) std::lround(v);
}

/** The knobs, buttons and switches of a set of parameter values, into a
Frame (the jacks are filled by the caller). */
inline void frameFromParams(const float* v, Frame& f) {
	f.scan = v[P_SCAN];
	f.spray = v[P_SPRAY];
	f.intensity = v[P_INTENSITY];
	f.length = v[P_LENGTH];
	f.pitch = v[P_PITCH];
	f.pitchDev = v[P_PITCH_DEV];
	f.window = v[P_WINDOW];
	f.direction = v[P_DIRECTION];
	f.layer = whole(v[P_LAYER]);
	f.dryWet = v[P_DRY_WET];
	f.outLevel = v[P_OUT_LEVEL];
	f.inLevel = v[P_IN_LEVEL];
	f.dub = v[P_DUB];
	f.sense = v[P_SENSE];
	f.hold = v[P_HOLD];
	f.modOffset = v[P_MOD];
	f.capture = v[P_CAPTURE] > 0.5f;
	f.strike = v[P_STRIKE] > 0.5f;
	f.shift = v[P_SHIFT] > 0.5f;
	f.modTarget = whole(v[P_MOD_TARGET]);
	f.follow = v[P_FOLLOW] > 0.5f;
	f.followSpeed = whole(v[P_FOLLOW_SPEED]);
	f.followLoop = v[P_FOLLOW_LOOP] > 0.5f;
	f.loopHold = v[P_LOOP_HOLD] > 0.5f;
	f.followScanCv = whole(v[P_SCAN_CV_FOLLOW]);
	f.stereoInput = v[P_INPUT_MODE] > 0.5f;
	f.phaseCorrected = v[P_PHASE] > 0.5f;
	f.analogEmulation = v[P_ANALOG_EMU] > 0.5f;
	f.onsetMode = whole(v[P_ONSET_MODE]);
	f.capCvMode = whole(v[P_CAPTURE_CV_MODE]);
	f.capButtonMode = whole(v[P_CAPTURE_BTN_MODE]);
	f.accumulative = v[P_ACCUMULATIVE] > 0.5f;
	f.recLayer = whole(v[P_REC_LAYER]);
	f.randomTiming = v[P_RANDOM_TIMING] > 0.5f;
	f.randomAmp = v[P_RANDOM_AMP] > 0.5f;
	f.quantTable = whole(v[P_QUANT_TABLE]);
	f.wtSemis = (float) whole(v[P_WT_TUNE]);
	f.strikeDelayMs = (float) whole(v[P_STRIKE_DELAY]);
	f.strikeToTrig = v[P_STRIKE_TRIG] > 0.5f;
	f.trackHold = v[P_TRACK_HOLD] > 0.5f;
}

}  // namespace arbhar
