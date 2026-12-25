// Plonk: the list of the Rack parameters, the laws that turn their values
// into times and frequencies, and the lists of the X, Y and MOD destinations.
// Free of <rack.hpp>: the module, the renders, the tests and the tool that
// writes the factory presets all read the parameters from here, so an id means
// the same thing everywhere.
//
// The menu parameters keep the values the display of the hardware shows where
// the manual gives them: 0..127, -64..+63 for Inharmonicity and Pitch Envelope
// Amount [Manual p.16-17], -20..+40 dB for Output Gain, 0..60 dB for Saturation,
// off / 10 bits .. 1 bit for the Bitcrusher [Manual p.22]. Where the manual
// gives no range, 0..127 like its neighbours (est.).
//
// The order is that of the pages of eight a controller shows:
//   1 the front panel     2 exciter: mallet, noise envelope, lowpass
//   3 noise lowpass/highpass, object type and decay
//   4 object, polyphony, pitch menu, output gain
//   5 config, X and Y      6 MOD, Preset Step, Morph, gate delay
// Ids are in saved patches and in the presets: add at the end, never move.
#pragma once
#include <cmath>
#include <cstdio>
#include <string>

namespace plonk {

// X(id, name, minimum, maximum, default, steps)   steps: 1 = whole numbers
#define PLONK_PARAMS(X) \
	/* --- 1: the knobs of the front panel --- */ \
	X(PITCH, "Pitch", -1.f, 1.f, 0.f, 0) \
	X(DECAY, "Decay", 0.f, 1.f, 1.f, 0) \
	X(XKNOB, "X", -1.f, 1.f, 0.f, 0) \
	X(YKNOB, "Y", -1.f, 1.f, 0.f, 0) \
	X(X_ATT, "X CV amount", -1.f, 1.f, 1.f, 0) \
	X(MOD_ATT, "MOD CV amount", -1.f, 1.f, 1.f, 0) \
	X(DECAY_ATT, "Decay CV amount", -1.f, 1.f, 1.f, 0) \
	X(Y_ATT, "Y CV amount", -1.f, 1.f, 1.f, 0) \
	/* --- 2: exciter --- */ \
	X(MIX, "Mallet:Noise", 0.f, 127.f, 0.f, 1) \
	X(STIFFNESS, "M Stiffness", 0.f, 127.f, 64.f, 1) \
	X(N_ATTACK, "N Attack", 0.f, 127.f, 0.f, 1) \
	X(N_DECAY, "N Decay", 0.f, 127.f, 40.f, 1) \
	X(N_DENSITY, "N Density", 0.f, 127.f, 127.f, 1) \
	X(N_ENV_TYPE, "N Env Type", 0.f, 1.f, 0.f, 1) \
	X(N_LP_CUT, "N LP Cutoff", 0.f, 127.f, 127.f, 1) \
	X(N_LP_ENV, "N LP Env", -64.f, 63.f, 0.f, 1) \
	/* --- 3: noise filters, object --- */ \
	X(N_LP_Q, "N LP Q", 0.f, 127.f, 0.f, 1) \
	X(N_HP_CUT, "N HP Cutoff", 0.f, 127.f, 0.f, 1) \
	X(N_HP_ENV, "N HP Env", -64.f, 63.f, 0.f, 1) \
	X(N_HP_Q, "N HP Q", 0.f, 127.f, 0.f, 1) \
	X(R_TYPE, "R Type", 0.f, 5.f, 0.f, 1) \
	X(R_DECAY, "R Decay", 0.f, 127.f, 64.f, 1) \
	X(R_POSITION, "R Position", 0.f, 127.f, 32.f, 1) \
	X(R_TONE, "R Tone", 0.f, 127.f, 64.f, 1) \
	/* --- 4: object, polyphony, pitch menu, gain --- */ \
	X(R_INHARM, "R Inharmonic", -64.f, 63.f, 0.f, 1) \
	X(R_LOWCUT, "R Low Cut", 0.f, 127.f, 0.f, 1) \
	X(R_PENV_AMT, "R PEnv Amt", -64.f, 63.f, 0.f, 1) \
	X(R_PENV_DECAY, "R PEnv Decay", 0.f, 127.f, 40.f, 1) \
	X(POLYPHONY, "Polyphony", 1.f, 2.f, 2.f, 1) \
	X(OCTAVE, "Octave", 0.f, 8.f, 4.f, 1) \
	X(QUANTIZE, "Quantize", 0.f, 1.f, 0.f, 1) \
	X(OUT_GAIN, "Output Gain", -20.f, 40.f, 0.f, 1) \
	/* --- 5: config, X and Y --- */ \
	X(SATURATION, "Saturation", 0.f, 60.f, 0.f, 1) \
	X(BITCRUSH, "Bitcrusher", 0.f, 10.f, 0.f, 1) \
	X(VEL_MODE, "VEL Mode", 0.f, 2.f, 0.f, 1) \
	X(X_DEST, "X Dest", 0.f, 19.f, 12.f, 1) \
	X(X_DEPTH, "X Depth", 0.f, 3.f, 1.f, 1) \
	X(Y_DEST, "Y Dest", 0.f, 19.f, 13.f, 1) \
	X(Y_DEPTH, "Y Depth", 0.f, 3.f, 1.f, 1) \
	X(MOD_DEST, "MOD Dest", 0.f, 25.f, 21.f, 1) \
	/* --- 6: MOD, Preset Step, Morph, global --- */ \
	X(MOD_DEPTH, "MOD Depth", 0.f, 3.f, 1.f, 1) \
	X(PST_A, "Pst A", 1.f, 128.f, 1.f, 1) \
	X(PST_B, "Pst B", 1.f, 128.f, 4.f, 1) \
	X(MORPH_TO, "Morph To", 1.f, 128.f, 2.f, 1) \
	X(GATE_DELAY, "Gate Delay", 0.f, 10.f, 0.f, 1)

enum ParamId {
#define X(id, name, lo, hi, def, steps) P_##id,
	PLONK_PARAMS(X)
#undef X
	P_COUNT
};

struct ParamInfo {
	const char* key;   // the name of the id, as in the enum
	const char* name;  // what Rack, the display and a controller show
	float min, max, def;
	bool steps;        // whole numbers only
};

static const ParamInfo kParams[P_COUNT] = {
#define X(id, name, lo, hi, def, steps) {#id, name, lo, hi, def, steps != 0},
	PLONK_PARAMS(X)
#undef X
};

inline int whole(float v) {
	return (int) std::lround(v);
}

inline float clampf(float v, float lo, float hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

/** The panel as the module opens: every parameter at its default. */
inline void defaultParams(float* v) {
	for (int i = 0; i < P_COUNT; i++)
		v[i] = kParams[i].def;
}

/** The parameters a preset of the hardware stores and Preset Step, Morph and
Randomize replace: those of the EXCITER and OBJECT menus [Manual p.20-21]. */
inline bool isSoundParam(int id) {
	return id >= P_MIX && id <= P_POLYPHONY;
}

// ---------------------------------------------------------------------------
// The destinations of X, Y and MOD [Manual p.18-19]. A Target is what a
// voice holds in machine values; the lists say which targets each input can
// reach, in the order of the menus.
// ---------------------------------------------------------------------------
enum Target {
	T_MIX, T_STIFF, T_NATK, T_NDEC, T_NDENS, T_LPCUT, T_LPENV, T_LPQ, T_HPCUT, T_HPENV, T_HPQ,
	T_RDECAY, T_RPOS, T_RTONE, T_RINH, T_PENVAMT, T_PENVDEC, T_SAT, T_BITS, T_RPITCH,
	T_COUNT
};

/** The parameter behind each target (R Pitch has none: it is an offset). */
static const int kTargetParam[T_COUNT] = {
	P_MIX, P_STIFFNESS, P_N_ATTACK, P_N_DECAY, P_N_DENSITY, P_N_LP_CUT, P_N_LP_ENV, P_N_LP_Q, P_N_HP_CUT, P_N_HP_ENV, P_N_HP_Q,
	P_R_DECAY, P_R_POSITION, P_R_TONE, P_R_INHARM, P_R_PENV_AMT, P_R_PENV_DECAY, P_SATURATION, P_BITCRUSH, -1,
};

static const char* const kTargetNames[T_COUNT] = {
	"Mallet:Noise", "M Stiffness", "N Attack", "N Decay", "N Density", "N LP Cutoff", "N LP Env", "N LP Q",
	"N HP Cutoff", "N HP Env", "N HP Q", "R Decay", "R Position", "R Tone", "R Inharmonic", "R PEnv Amt",
	"R PEnv Decay", "Saturation", "Bitcrusher", "R Pitch",
};

/** X and Y: the list of the manual [p.18], R Pitch added at its end (the
changelog of firmware 1.1 adds it to the X, Y and MOD lists [Manual p.28];
the list of p.18 was not updated). */
constexpr int kXYDestCount = 20;
static const int kXYDest[kXYDestCount] = {
	T_MIX, T_STIFF, T_NATK, T_NDEC, T_NDENS, T_LPCUT, T_LPENV, T_LPQ, T_HPCUT, T_HPENV, T_HPQ,
	T_RDECAY, T_RPOS, T_RTONE, T_RINH, T_PENVAMT, T_PENVDEC, T_SAT, T_BITS, T_RPITCH,
};

/** MOD: the special functions first, then the parameters [Manual p.19]. */
enum ModSpecial { M_CHOKE_BOTH = 100, M_CHOKE_RES, M_CHOKE_NOISE, M_PRESET_STEP, M_RANDOMIZE, M_MORPH };
constexpr int kModDestCount = 26;
static const int kModDest[kModDestCount] = {
	M_CHOKE_BOTH, M_CHOKE_RES, M_CHOKE_NOISE, M_PRESET_STEP, T_MIX, M_RANDOMIZE, M_MORPH,
	T_STIFF, T_NATK, T_NDEC, T_NDENS, T_LPCUT, T_LPENV, T_LPQ, T_HPCUT, T_HPENV, T_HPQ,
	T_RDECAY, T_RPOS, T_RTONE, T_RINH, T_RPITCH, T_PENVAMT, T_PENVDEC, T_SAT, T_BITS,
};

inline const char* modDestName(int index) {
	int d = kModDest[index < 0 ? 0 : (index >= kModDestCount ? kModDestCount - 1 : index)];
	switch (d) {
		case M_CHOKE_BOTH: return "Choke Both";
		case M_CHOKE_RES: return "Choke Res";
		case M_CHOKE_NOISE: return "Choke Noise";
		case M_PRESET_STEP: return "Preset Step";
		case M_RANDOMIZE: return "Randomize";
		case M_MORPH: return "Morph";
		default: return kTargetNames[d];
	}
}

/** DEPTH: "LOW (+/-16), MEDIUM (+/-32), HIGH (+/-64) and FULL (+/-128)"
[Manual p.18]: the offset at the full range of the control. */
inline float depthUnits(int depth) {
	static const float units[4] = {16.f, 32.f, 64.f, 128.f};
	return units[depth < 0 ? 0 : (depth > 3 ? 3 : depth)];
}

/** R Pitch: semitones per unit of offset (est.: half a semitone, so that LOW
reaches +/-8 semitones and FULL +/-64). */
constexpr float kPitchUnitSemitones = 0.5f;

static const char* const kTypeNames[6] = {"String", "Beam", "Marimba", "Drumhead", "Membrane", "Plate"};
static const char* const kVelModeNames[3] = {"accent", "dynamics", "volume"};
static const char* const kDepthNames[4] = {"LOW", "MEDIUM", "HIGH", "FULL"};

// ---------------------------------------------------------------------------
// The laws. The manual gives the meaning of each parameter but not its
// curve: the times and frequencies below are estimates (est.), chosen so that
// each knob does something over its whole travel.
// ---------------------------------------------------------------------------

/** R Decay: time for the first partial to fall by 60 dB, 10 ms .. 30 s (est.). */
inline float decaySeconds(float d) {
	return 0.01f * std::pow(3000.f, clampf(d, 0.f, 127.f) / 127.f);
}

/** R Tone: the exponent of the decay of a partial against its frequency,
-1 .. +1, as Chromaphone's Material [Chromaphone p.45]: at -1 the decay time
is inversely proportional to the frequency (wood), at 0 all partials decay
alike, at +1 the high partials ring longest (glass). The manual of Plonk
gives the same meaning: "lower values may evoke wood ... higher values metal
or glass" [Manual p.17]. The mapping of 0..127 onto -1..+1 is (est.). */
inline float toneExponent(float t) {
	return clampf((t - 64.f) / 64.f, -1.f, 1.f);
}

/** R Inharmonic: "negative values bring the partials closer together,
positive values spread them" [Manual p.17]. The ratio r of each partial
becomes r^e, e from 0.5 at -64 to 2 at +64 (est.). */
inline float inharmExponent(float i) {
	return std::pow(2.f, clampf(i, -64.f, 64.f) / 64.f);
}

/** R Low Cut: a 24 dB/octave low cut [Chromaphone p.45], its corner from the
first partial (1) to the sixteenth harmonic (127) (est.); 0 is off. */
inline float lowCutHarmonic(float l) {
	return l < 0.5f ? 0.f : std::pow(2.f, 4.f * (clampf(l, 1.f, 127.f) - 1.f) / 126.f);
}

/** R PEnv Amt: -64 is one octave down, +63 almost one up [Manual p.17]. */
inline float penvSemitones(float a) {
	return clampf(a, -64.f, 64.f) * 12.f / 64.f;
}

/** R PEnv Decay: the length of the linear pitch envelope, 1 ms .. 4 s (est.). */
inline float penvSeconds(float d) {
	return 0.001f * std::pow(4000.f, clampf(d, 0.f, 127.f) / 127.f);
}

/** M Stiffness: length of the contact of the mallet, 4 ms (soft) .. 0.1 ms
(hard) (est.); stiffer is shorter [Manual p.13; Chromaphone p.42 fig. 23]. */
inline float malletSeconds(float s) {
	return 0.004f * std::pow(0.1f / 4.f, clampf(s, 0.f, 127.f) / 127.f);
}

/** N Attack: 0.2 ms .. 2 s (est.). */
inline float noiseAttackSeconds(float a) {
	return 0.0002f * std::pow(10000.f, clampf(a, 0.f, 127.f) / 127.f);
}

/** N Decay: 2 ms .. 10 s to fall by 60 dB (est.). */
inline float noiseDecaySeconds(float d) {
	return 0.002f * std::pow(5000.f, clampf(d, 0.f, 127.f) / 127.f);
}

/** N Density: clicks per second, 20 .. 48000 (est.): at the top, a new
random value every sample of the 48 kHz hardware, continuous white noise. */
inline float densityHz(float d) {
	return 20.f * std::pow(2400.f, clampf(d, 0.f, 127.f) / 127.f);
}

/** N LP / HP Cutoff: 20 Hz .. 20 kHz (est.). */
inline float cutoffHz(float c) {
	return 20.f * std::pow(1000.f, clampf(c, 0.f, 127.f) / 127.f);
}

/** N LP / HP Q: 0.5 .. 20 (est.). */
inline float filterQ(float q) {
	return 0.5f * std::pow(40.f, clampf(q, 0.f, 127.f) / 127.f);
}

/** N LP / HP Env: octaves the envelope adds to the cutoff at its peak,
+/-8 at +/-64 (est.). */
inline float envOctaves(float e) {
	return clampf(e, -64.f, 64.f) / 8.f;
}

/** Hz of the root note of an octave: octave 4 is C4, 261.63 Hz, so that the
module is in tune with Rack (0 V = C4) at its default settings. The range of
the hardware's Octave setting is not given (est.: 0 .. 8). */
constexpr float kFreqC4 = 261.6255653f;

/** What the display and Rack show for a value. */
inline std::string formatValue(int id, float v) {
	char buf[48];
	int w = whole(v);
	switch (id) {
		case P_PITCH:
			std::snprintf(buf, sizeof buf, "%+.2f st", 24.f * v);
			break;
		case P_DECAY:
			std::snprintf(buf, sizeof buf, "%.0f %%", 100.f * v);
			break;
		case P_XKNOB:
		case P_YKNOB:
		case P_X_ATT:
		case P_MOD_ATT:
		case P_DECAY_ATT:
		case P_Y_ATT:
			std::snprintf(buf, sizeof buf, "%+.0f %%", 100.f * v);
			break;
		case P_MIX:
			std::snprintf(buf, sizeof buf, "%d:%d", (int) std::lround(100.f * (127 - w) / 127.f), (int) std::lround(100.f * w / 127.f));
			break;
		case P_N_ENV_TYPE:
			return w ? "AHR" : "AR";
		case P_R_TYPE:
			return kTypeNames[w < 0 ? 0 : (w > 5 ? 5 : w)];
		case P_POLYPHONY:
			std::snprintf(buf, sizeof buf, "%d", w);
			break;
		case P_OCTAVE:
			std::snprintf(buf, sizeof buf, "C%d", w);
			break;
		case P_QUANTIZE:
			return w ? "on" : "off";
		case P_OUT_GAIN:
		case P_SATURATION:
			std::snprintf(buf, sizeof buf, "%+d dB", w);
			if (id == P_SATURATION && w == 0)
				return "off";
			break;
		case P_BITCRUSH:
			if (w <= 0)
				return "off";
			std::snprintf(buf, sizeof buf, "%d bit", 11 - w);
			break;
		case P_VEL_MODE:
			return kVelModeNames[w < 0 ? 0 : (w > 2 ? 2 : w)];
		case P_X_DEST:
		case P_Y_DEST:
			return kTargetNames[kXYDest[w < 0 ? 0 : (w >= kXYDestCount ? kXYDestCount - 1 : w)]];
		case P_MOD_DEST:
			return modDestName(w);
		case P_X_DEPTH:
		case P_Y_DEPTH:
		case P_MOD_DEPTH:
			return kDepthNames[w < 0 ? 0 : (w > 3 ? 3 : w)];
		case P_GATE_DELAY:
			std::snprintf(buf, sizeof buf, "%d ms", w);
			break;
		default:
			std::snprintf(buf, sizeof buf, "%d", w);
			break;
	}
	return buf;
}

/** The time or frequency behind a menu value, for the tooltip of Rack. */
inline std::string formatLaw(int id, float v) {
	char buf[48];
	auto t = [&](float s) {
		if (s < 1.f)
			std::snprintf(buf, sizeof buf, "%.3g ms", 1000.f * s);
		else
			std::snprintf(buf, sizeof buf, "%.3g s", s);
		return std::string(buf);
	};
	auto hz = [&](float f) {
		if (f < 1000.f)
			std::snprintf(buf, sizeof buf, "%.3g Hz", f);
		else
			std::snprintf(buf, sizeof buf, "%.3g kHz", f / 1000.f);
		return std::string(buf);
	};
	switch (id) {
		case P_R_DECAY: return t(decaySeconds(v));
		case P_R_PENV_DECAY: return t(penvSeconds(v));
		case P_STIFFNESS: return t(malletSeconds(v));
		case P_N_ATTACK: return t(noiseAttackSeconds(v));
		case P_N_DECAY: return t(noiseDecaySeconds(v));
		case P_N_DENSITY: return hz(densityHz(v));
		case P_N_LP_CUT:
		case P_N_HP_CUT: return hz(cutoffHz(v));
		case P_N_LP_Q:
		case P_N_HP_Q:
			std::snprintf(buf, sizeof buf, "Q %.2g", filterQ(v));
			return buf;
		case P_N_LP_ENV:
		case P_N_HP_ENV:
			std::snprintf(buf, sizeof buf, "%+.1f oct", envOctaves(v));
			return buf;
		case P_R_TONE:
			std::snprintf(buf, sizeof buf, "decay ~ f^%+.2f", toneExponent(v));
			return buf;
		case P_R_INHARM:
			std::snprintf(buf, sizeof buf, "ratios^%.2f", inharmExponent(v));
			return buf;
		case P_R_LOWCUT: {
			float h = lowCutHarmonic(v);
			if (h <= 0.f)
				return "off";
			std::snprintf(buf, sizeof buf, "at %.2g x the pitch", h);
			return buf;
		}
		case P_R_PENV_AMT:
			std::snprintf(buf, sizeof buf, "%+.1f st", penvSemitones(v));
			return buf;
		default: return "";
	}
}

}  // namespace plonk
