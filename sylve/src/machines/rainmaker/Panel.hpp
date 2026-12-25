// Rainmaker: the list of the Rack parameters, the laws that turn their values
// into times, gains and frequencies, and the lists of the menus. Free of
// <rack.hpp>: the module, the renders, the tests and the tool that writes the
// factory presets all read the parameters from here, so an id means the same
// thing everywhere.
//
// The menu values keep the ranges the display of the hardware shows where the
// manual gives them [Manual p.7-25]: LEVEL 0..15, PAN 7L..7R, CUT 0..4095, Q
// 0..15, PITCH -16..+15, DETUNE -32..+31, SLIP -16..+15, #TAPS 1..64, GROOVE
// AMT 0..100, mod LEVEL 0..15. Where the manual gives no range, the value is
// marked (est.).
//
// The order is that of the pages of eight a controller shows:
//   1 the eight large knobs of the panel     2 delay time, grid, groove, gain
//   3 feedback taps, slip, pitch, ping-pong  4 comb pattern, taps, size, gain
//   5 the two modulation LFOs and the grains
//   6 FX ON / MUTE of both sections, reverse, freeze, trigger mode, routing
//   7 input mode, MOD A / B destinations, randomize, preset #, fine mod levels
//   8 the nine small attenuators (IN L on page 7)
//   9..24 one page per tap: Mute, Level, Pan, Cut, Q, Type, Pitch, Detune
// Ids are in saved patches and in the presets: add at the end, never move.
#pragma once
#include "../../core/Quantum.hpp"
#include <cmath>
#include <cstdio>
#include <string>

#include "Patterns.hpp"

namespace rainmaker {

// X(id, name, minimum, maximum, default, steps)   steps: 1 = whole numbers
#define RAINMAKER_PARAMS(X) \
	/* --- 1: the large knobs --- */ \
	X(DLY_FB, "Delay Feedback", 0.f, 1.f, 0.f, 0) \
	X(PITCH, "Pitch Shift", 0.f, 1.f, 0.5f, 0) \
	X(TONE, "Feedback Tone", 0.f, 1.f, 0.5f, 0) \
	X(CSIZE, "Comb Size", 0.f, 1.f, 0.5f, 0) \
	X(CFB, "Comb Feedback", 0.f, 1.f, 0.f, 0) \
	X(MODA, "MOD A", 0.f, 1.f, 0.5f, 0) \
	X(MODB, "MOD B", 0.f, 1.f, 0.5f, 0) \
	X(MIX, "Mix", 0.f, 1.f, 0.5f, 0) \
	/* --- 2: delay time --- */ \
	X(TIME, "Time", 0.f, 1.f, 0.6089583f, 0) \
	X(DIV, "Clock Div", 0.f, 15.f, 0.f, 1) \
	X(GRID, "Grid", 0.f, 7.f, 3.f, 1) \
	X(STACK, "Stack", 0.f, 4.f, 0.f, 1) \
	X(GROOVE, "Groove Type", 0.f, 15.f, 0.f, 1) \
	X(GROOVE_AMT, "Groove Amt", 0.f, 100.f, 100.f, 1) \
	X(DLY_WET, "Dly Wet/Dry", 0.f, 100.f, 100.f, 1) \
	X(DLY_GAIN, "Dly Gain", 0.f, 15.f, 10.f, 1) \
	/* --- 3: feedback --- */ \
	X(FB_TAP_L, "FB Tap# L", 0.f, 17.f, 3.f, 1) \
	X(FB_TAP_R, "FB Tap# R", 0.f, 17.f, 3.f, 1) \
	X(SLIP, "FB Slip", -16.f, 15.f, 0.f, 1) \
	X(FB_PITCH_L, "FB Pitch L", -16.f, 15.f, 0.f, 1) \
	X(FB_PITCH_R, "FB Pitch R", -16.f, 15.f, 0.f, 1) \
	X(FB_DET_L, "FB Detune L", -32.f, 31.f, 0.f, 1) \
	X(FB_DET_R, "FB Detune R", -32.f, 31.f, 0.f, 1) \
	X(PINGPONG, "Ping-Pong", 0.f, 1.f, 0.f, 1) \
	/* --- 4: comb --- */ \
	X(CPATT, "Comb Pattern", 0.f, 15.f, 0.f, 1) \
	X(CSLOPE, "Comb Slope", 0.f, 3.f, 0.f, 1) \
	X(CTAPS, "Comb #Taps", 1.f, 64.f, 64.f, 1) \
	X(CFB_MODE, "Comb FB Mode", 0.f, 3.f, 0.f, 1) \
	X(CCLK_SRC, "Comb Clk Src", 0.f, 3.f, 1.f, 1) \
	X(CDIV, "Comb Clk Div", 0.f, 15.f, 0.f, 1) \
	X(CSIZE_ENC, "Comb Size Enc", 0.f, 1.f, 0.5659293f, 0) \
	X(CMB_GAIN, "Cmb Gain", 0.f, 15.f, 10.f, 1) \
	/* --- 5: modulation and grains --- */ \
	X(TMOD_WAVE, "Time Mod Wave", 0.f, 7.f, 0.f, 1) \
	X(TMOD_LEVEL, "Time Mod Level", 0.f, 15.f, 0.f, 1) \
	X(TMOD_RATE, "Time Mod Rate", 0.f, 1.f, 0.4659800f, 0) \
	X(SMOD_WAVE, "Size Mod Wave", 0.f, 7.f, 0.f, 1) \
	X(SMOD_LEVEL, "Size Mod Level", 0.f, 15.f, 0.f, 1) \
	X(SMOD_RATE, "Size Mod Rate", 0.f, 1.f, 0.4659800f, 0) \
	X(GRAIN_QTY, "Grain Qty", 0.f, 3.f, 1.f, 1) \
	X(GRAIN_SIZE, "Grain Size", 0.f, 7.f, 4.f, 1) \
	/* --- 6: performance --- */ \
	X(DLY_FX, "Delay FX On", 0.f, 1.f, 1.f, 1) \
	X(DLY_MUTE, "Delay Mute", 0.f, 1.f, 0.f, 1) \
	X(CMB_FX, "Comb FX On", 0.f, 1.f, 0.f, 1) \
	X(CMB_MUTE, "Comb Mute", 0.f, 1.f, 0.f, 1) \
	X(REVERSE, "Reverse", 0.f, 1.f, 0.f, 1) \
	X(FREEZE, "Freeze", 0.f, 1.f, 0.f, 1) \
	X(TRIG_MODE, "Trigger Mode", 0.f, 15.f, 0.f, 1) \
	X(ROUTING, "Routing", 0.f, 3.f, 0.f, 1) \
	/* --- 7: configuration --- */ \
	X(INPUT_MODE, "Input Mode", 0.f, 2.f, 0.f, 1) \
	X(MODA_DEST, "MOD A Dest", 0.f, 31.f, 0.f, 1) \
	X(MODB_DEST, "MOD B Dest", 0.f, 32.f, 0.f, 1) \
	X(RAND_DEST, "Rand Dest", 0.f, 15.f, 2.f, 1) \
	X(PRESET_NUM, "Preset #", 1.f, 128.f, 1.f, 1) \
	X(TMOD_FINE, "Time Mod /8", 0.f, 1.f, 0.f, 1) \
	X(SMOD_FINE, "Size Mod /8", 0.f, 1.f, 0.f, 1) \
	X(IN_L_ATT, "IN L level", 0.f, 1.f, 0.5f, 0) \
	/* --- 8: attenuators --- */ \
	X(IN_R_ATT, "IN R level", 0.f, 1.f, 0.5f, 0) \
	X(FB_ATT, "Feedback CV amount", 0.f, 1.f, 1.f, 0) \
	X(PITCH_ATT, "Pitch CV amount", 0.f, 1.f, 1.f, 0) \
	X(TONE_ATT, "Tone CV amount", 0.f, 1.f, 1.f, 0) \
	X(SIZE_ATT, "Size CV amount", 0.f, 1.f, 1.f, 0) \
	X(CFB_ATT, "Comb FB CV amount", 0.f, 1.f, 1.f, 0) \
	X(MODA_ATT, "MOD A CV amount", 0.f, 1.f, 1.f, 0) \
	X(MODB_ATT, "MOD B CV amount", 0.f, 1.f, 1.f, 0)

enum GlobalId {
#define X(id, name, lo, hi, def, steps) P_##id,
	RAINMAKER_PARAMS(X)
#undef X
	P_TAP0
};

constexpr int kTaps = 16;
/** The eight values of each tap [Manual p.12-13], in the order of the
TAP EDIT buttons (MUTE, LEVEL, PAN, CUT, Q, TYPE, PITCH SHIFT; DETUNE is the
second press of PITCH SHIFT). */
enum TapField { TF_MUTE, TF_LEVEL, TF_PAN, TF_CUT, TF_Q, TF_TYPE, TF_PITCH, TF_DETUNE, TF_COUNT };
constexpr int P_COUNT = P_TAP0 + kTaps * TF_COUNT;

inline constexpr int tapParam(int tap, int field) {
	return P_TAP0 + tap * TF_COUNT + field;
}

enum FilterType { FT_NONE, FT_LP, FT_BP, FT_HP };

struct ParamInfo {
	std::string key;   // the name of the id
	std::string name;  // what Rack, the display and a controller show
	float min, max, def;
	bool steps;        // whole numbers only
};

inline const ParamInfo* paramTable() {
	static ParamInfo table[P_COUNT];
	static qt::Built built{false};
	if (!built) {
		int i = 0;
#define X(id, name, lo, hi, def, steps) table[i++] = {#id, name, lo, hi, def, steps != 0};
		RAINMAKER_PARAMS(X)
#undef X
		static const char* const keys[TF_COUNT] = {"MUTE", "LEVEL", "PAN", "CUT", "Q", "TYPE", "PITCH", "DETUNE"};
		static const char* const names[TF_COUNT] = {"Mute", "Level", "Pan", "Cut", "Q", "Type", "Pitch", "Detune"};
		static const float lo[TF_COUNT] = {0.f, 0.f, -7.f, 0.f, 0.f, 0.f, -16.f, -32.f};
		static const float hi[TF_COUNT] = {1.f, 15.f, 7.f, 4095.f, 15.f, 3.f, 15.f, 31.f};
		// A blank panel: the single tap delay of the hardware's first preset
		// ("Basic single tap (tap #4) delay with no filtering or pitch
		// shifting, 120bpm" [Manual p.30]). CUT and Q only matter once a
		// filter type is chosen: 1000 Hz and 4 (est.).
		static const float def[TF_COUNT] = {0.f, 0.f, 0.f, 1000.f, 4.f, 0.f, 0.f, 0.f};
		for (int t = 0; t < kTaps; t++)
			for (int f = 0; f < TF_COUNT; f++) {
				char k[24], n[24];
				std::snprintf(k, sizeof k, "T%d_%s", t + 1, keys[f]);
				std::snprintf(n, sizeof n, "Tap %d %s", t + 1, names[f]);
				float d = def[f];
				if (f == TF_LEVEL && t == 3)
					d = 15.f;
				table[tapParam(t, f)] = {k, n, lo[f], hi[f], d, true};
			}
		built = true;
	}
	return table;
}

inline int whole(float v) {
	return (int) std::lround(v);
}

inline float clampf(float v, float lo, float hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

inline int clampi(int v, int lo, int hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

/** The panel as the module opens: every parameter at its default. */
inline void defaultParams(float* v) {
	const ParamInfo* t = paramTable();
	for (int i = 0; i < P_COUNT; i++)
		v[i] = t[i].def;
}

/** The attenuators are not stored in a preset of the hardware ("the
potentiometers with knobs, but not the attenuators" [Manual p.29]). */
inline bool isAttenuator(int id) {
	return id >= P_IN_L_ATT && id <= P_MODB_ATT;
}

// ---------------------------------------------------------------------------
// The lists of the menus
// ---------------------------------------------------------------------------

/** GRID, taps per beat [Manual p.8]. */
static const int kGrid[8] = {1, 2, 3, 4, 6, 8, 12, 16};
/** DIV of both clocks [Manual p.9, p.21]. */
static const int kDiv[16] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256};
/** STACK: taps per stack. The manual gives the idea ("4 stacks of 4") but
not the list (est.: every size that divides 16). */
static const int kStack[5] = {1, 2, 4, 8, 16};
/** GRAIN SIZE in ms [Manual p.9; the 671 ms of the change log p.33]. */
static const float kGrainMs[8] = {5.f, 10.f, 21.f, 42.f, 84.f, 168.f, 336.f, 671.f};
static const char* const kGrainQtyNames[4] = {"1", "2", "4", "1 no env"};
static const char* const kWaveNames[8] = {"OFF", "Sinusoid", "Triangle", "Vibrato 1", "Vibrato 2", "Down Chirp", "Up Chirp", "Random"};
static const char* const kSlopeNames[4] = {"Flat", "Rising", "Falling", "Rise/Fall"};
static const char* const kFbModeNames[4] = {"Guitar", "Sitar", "Clarinet", "Raw"};
static const char* const kClkSrcNames[4] = {"COMB CLK", "COMB SIZE", "Encoder", "DLY CLK/T"};
static const char* const kRoutingNames[4] = {"DLY > CMB", "CMB > DLY", "DLY + CMB", "L:DLY R:CMB"};
static const char* const kInputModeNames[3] = {"STEREO", "MONO L+R", "MONO L"};
static const char* const kTypeNames[4] = {"None", "LP", "BP", "HP"};

/** TRIGGER MODE [Manual p.25-26]. The manual gives the list in two tables;
the order of the menu itself is not given (est.: that of the tables). */
enum TrigMode {
	TM_PING, TM_PULSE, TM_TOGGLE_PINGPONG, TM_GATED_FREEZE, TM_GATED_REVERSE, TM_PRESET_LOAD, TM_CLEAR,
	TM_FREEZE, TM_REVERSE, TM_RANDOMIZE, TM_DLY_MUTE, TM_CMB_MUTE, TM_ALL_MUTE, TM_DLY_BYPASS, TM_CMB_BYPASS, TM_ALL_BYPASS,
};
static const char* const kTrigModeNames[16] = {
	"Ping Input", "Shaped Pulse", "Toggle PingPong", "Gated Freeze", "Gated Reverse", "Preset Load", "Clear Buffer",
	"Freeze", "Reverse", "Randomize", "Delay Mute", "Comb Mute", "All Mute", "Delay Bypass", "Comb Bypass", "All Bypass",
};

/** RAND. destinations [Manual p.7, p.9]. */
enum RandDest {
	RD_GROOVE, RD_MUTES, RD_LEVELS, RD_PANS, RD_CUTS, RD_QS, RD_TYPES, RD_PITCHES, RD_DETUNES,
	RD_ALL_TAPS, RD_ALL_DELAY, RD_TAPS_DELAY, RD_ALL_COMB, RD_DELAY_COMB, RD_ALL, RD_RANDOM,
};
static const char* const kRandNames[16] = {
	"Groove times", "Tap mutes", "Tap levels", "Tap pans", "Tap filter cuts", "Tap filter Qs", "Tap filter types",
	"Tap pitch shifts", "Tap detunes", "All taps", "All delay", "All taps & delay", "All comb", "All delay & comb",
	"All", "Random",
};

/** MOD A / B destinations [Manual p.22-24]; Delay Time, for MOD B only, is
the addition of firmware 1.09 [Manual p.33]. */
enum ModDest {
	MD_NONE, MD_TAP_CUT, MD_TAP3_CUT, MD_TAP4_CUT, MD_TAP_BALANCE, MD_TAP_Q, MD_GRAIN_SIZE,
	MD_FB_DET_L, MD_FB_DET_R, MD_FB_DET_LR, MD_FB_PITCH_L, MD_FB_PITCH_R, MD_FB_PITCH_LR,
	MD_FB_TAP_L, MD_FB_TAP_R, MD_FB_TAP_LR, MD_DMOD_WAVE, MD_DMOD_LEVEL, MD_DMOD_RATE,
	MD_GROOVE_TYPE, MD_GROOVE_AMT, MD_DLY_WET, MD_COMB_DENSITY, MD_COMB_PATTERN,
	MD_CMOD_WAVE, MD_CMOD_LEVEL, MD_CMOD_RATE, MD_STEREO_SPREAD, MD_PRESET, MD_ALL_TAP_PITCH,
	MD_GRID, MD_DLY_DIV, MD_DELAY_TIME, MD_COUNT
};
static const char* const kModDestNames[MD_COUNT] = {
	"None", "Tap Filter cut", "Tap 3 Cut", "Tap 4 Cut", "Tap Balance", "Tap Filter Q", "Grain Size",
	"FB Detune L", "FB Detune R", "FB Detune L&R", "FB Pitch L", "FB Pitch R", "FB Pitch L&R",
	"FB Tap# L", "FB Tap# R", "FB Tap# L&R", "Delay Mod Wave", "Delay Mod Level", "Delay Mod Rate",
	"Groove Type", "Groove Amount", "Delay Wet/Dry", "Comb Density", "Comb Pattern",
	"Comb Mod Wave", "Comb Mod Level", "Comb Mod Rate", "Stereo Spread", "Preset #", "All Tap Pitch",
	"Grid", "Delay CLK DIV", "Delay Time",
};

// ---------------------------------------------------------------------------
// The laws
// ---------------------------------------------------------------------------

/** TIME: the beat time, 1.6 ms .. 20 s on a logarithmic travel (est.: the
manual gives the range of the tap times, "0.1 millisecond up to a maximum of
20 seconds" [Manual p.4], not that of the beat; 1.6 ms is the beat whose
first tap, at GRID 16, falls at 0.1 ms). 120 BPM = 500 ms at 0.609. */
constexpr float kBeatMinMs = 1.6f, kBeatMaxMs = 20000.f;
inline float beatMs(float v) {
	return kBeatMinMs * std::pow(kBeatMaxMs / kBeatMinMs, clampf(v, 0.f, 1.f));
}
inline float beatParam(float ms) {
	return clampf(std::log(ms / kBeatMinMs) / std::log(kBeatMaxMs / kBeatMinMs), 0.f, 1.f);
}

/** Comb SIZE when CLK SRC = Encoder: 0.1 ms .. 20 s ("Comb times range from
0.1 millisecond to 20 seconds" [Intellijel product page]), logarithmic. */
constexpr float kCombMinMs = 0.1f, kCombMaxMs = 20000.f;
inline float combEncMs(float v) {
	return kCombMinMs * std::pow(kCombMaxMs / kCombMinMs, clampf(v, 0.f, 1.f));
}
inline float combEncParam(float ms) {
	return clampf(std::log(ms / kCombMinMs) / std::log(kCombMaxMs / kCombMinMs), 0.f, 1.f);
}

/** Mod RATE: 0.02 .. 20 Hz, logarithmic (est.: the manual shows the rate in
Hz without its range). */
inline float modRateHz(float v) {
	return 0.02f * std::pow(1000.f, clampf(v, 0.f, 1.f));
}

/** Mod LEVEL: "0 (no modulation) to 15 (time modulation of 10 msec in
amplitude)" [Manual p.8, p.19]; divided by 8 in the fine mode of 1.09. */
inline float modLevelMs(float level, bool fine) {
	return clampf(level, 0.f, 15.f) / 15.f * 10.f * (fine ? 0.125f : 1.f);
}

/** Tap LEVEL 0..15: "the corresponding gains increasing exponentially ... A
value of 0 will set the gain to zero" [Manual p.12]. 2.5 dB per step, 15 =
unity (est.). */
inline float levelGain(float l) {
	int i = whole(l);
	if (i <= 0)
		return 0.f;
	return std::pow(10.f, -2.5f * (15 - clampi(i, 0, 15)) / 20.f);
}

/** DLY / CMB GAIN: "For one or two active taps a gain of 8 to 10 is
typical" [Manual p.27]. 0..15, 10 = unity, 2 dB per step, 0 = off (est.). */
inline float sectionGain(float g) {
	int i = whole(g);
	if (i <= 0)
		return 0.f;
	return std::pow(10.f, 2.f * (clampi(i, 0, 15) - 10) / 20.f);
}

/** Tap Q 0..15. The filters "are also capable of self-oscillation"
[Manual p.2]: the damping k = 1/Q of the state-variable filter falls from 2
(Q 0.5) at 0 to 0 (a lossless resonator, which rings for ever) at 15 (est.:
the curve between). */
inline float tapDamping(float q) {
	float x = 1.f - clampf(q, 0.f, 15.f) / 15.f;
	return 2.f * x * x;
}

/** PITCH SHIFT knob: "approximately +/- 2 octaves ... a dead band around
the 12 o'clock position" [Manual p.16]. The dead band is 4 % of the travel
(est.). The knob plus its CV, 0..1, gives semitones. */
inline float globalPitchSemis(float v) {
	float x = (clampf(v, 0.f, 1.f) - 0.5f) * 2.f;  // -1..1
	const float dead = 0.04f;
	if (std::fabs(x) < dead)
		return 0.f;
	x = (x - (x > 0.f ? dead : -dead)) / (1.f - dead);
	return 24.f * x;
}

/** FEEDBACK TONE: "At the 12 o'clock position the filter is flat ...
clockwise ... a highpass effect, with the cutoff frequency increasing ...
counter-clockwise ... a lowpass effect" [Manual p.16]. A first-order filter;
the corners at the ends of the travel are (est.): 150 Hz lowpass fully
counter-clockwise, 4 kHz highpass fully clockwise. Returns the corner in Hz,
negative for the lowpass, 0 for flat. */
inline float toneCorner(float v) {
	float x = (clampf(v, 0.f, 1.f) - 0.5f) * 2.f;
	if (std::fabs(x) < 0.02f)
		return 0.f;
	if (x < 0.f)
		return -20000.f * std::pow(150.f / 20000.f, (-x - 0.02f) / 0.98f);
	return 20.f * std::pow(4000.f / 20.f, (x - 0.02f) / 0.98f);
}

/** DELAY FEEDBACK knob and CV: 0..1.1 of the feedback tap (est.: past 1 the
echoes would grow; the AGC of firmware 1.05 holds them [Manual p.33]). */
inline float delayFeedbackGain(float v) {
	return 1.1f * clampf(v, 0.f, 1.f);
}

/** COMB FEEDBACK knob and CV: 0..1.2. "Don't be afraid to turn up the comb
feedback beyond the point where self-oscillation occurs" [Manual p.20]: the
end of the travel passes 1 (est.: by 20 %). */
inline float combFeedbackGain(float v) {
	return 1.2f * clampf(v, 0.f, 1.f);
}

/** COMB SIZE knob: a transposition of the 1V/OCT input, +/-5 V over its
travel (est.), 0 V at 12 o'clock. "Each 1 volt increase in the 1V/oct signal
will cut the comb size in half" [Manual p.17]. At 0 V the size is that of C4,
so that a self-oscillating comb is in tune with Rack (0 V = C4). */
constexpr float kFreqC4 = 261.6255653f;
inline float combSizeVolts(float knob) {
	return 10.f * (clampf(knob, 0.f, 1.f) - 0.5f);
}

/** The pan law. STEREO: a balance, 0 = both channels at full level, 7L =
the left alone. MONO: a pan, the same at the ends and in the middle, equal
power between (est.: the manual says only that it "acts as a pan control"
[Manual p.12]). */
inline void panGains(float pan, bool stereo, float& l, float& r) {
	float p = clampf(pan, -7.f, 7.f) / 7.f;  // -1 left .. +1 right
	if (stereo) {
		l = p > 0.f ? 1.f - p : 1.f;
		r = p < 0.f ? 1.f + p : 1.f;
	}
	else {
		l = std::sqrt(0.5f * (1.f - p)) * 1.41421356f;
		r = std::sqrt(0.5f * (1.f + p)) * 1.41421356f;
		l = l > 1.f ? 1.f : l;
		r = r > 1.f ? 1.f : r;
	}
}

// ---------------------------------------------------------------------------
// What the display and Rack show for a value
// ---------------------------------------------------------------------------
inline std::string fbTapName(int w) {
	if (w >= 16)
		return w == 16 ? "ALL" : "COMB SIZE";
	char buf[8];
	std::snprintf(buf, sizeof buf, "%d", w + 1);
	return buf;
}

inline std::string formatMs(float ms) {
	char buf[32];
	if (ms < 10.f)
		std::snprintf(buf, sizeof buf, "%.2f ms", ms);
	else if (ms < 1000.f)
		std::snprintf(buf, sizeof buf, "%.1f ms", ms);
	else
		std::snprintf(buf, sizeof buf, "%.3f s", ms / 1000.f);
	return buf;
}

inline std::string formatValue(int id, float v) {
	char buf[48];
	int w = whole(v);
	if (id >= P_TAP0) {
		switch ((id - P_TAP0) % TF_COUNT) {
			case TF_MUTE: return w ? "muted" : "on";
			case TF_PAN:
				if (w == 0)
					return "0";
				std::snprintf(buf, sizeof buf, "%d%s", w < 0 ? -w : w, w < 0 ? "L" : "R");
				return buf;
			case TF_CUT: std::snprintf(buf, sizeof buf, "%d", w); return buf;
			case TF_TYPE: return kTypeNames[clampi(w, 0, 3)];
			case TF_PITCH:
			case TF_DETUNE: std::snprintf(buf, sizeof buf, "%+d", w); return buf;
			default: std::snprintf(buf, sizeof buf, "%d", w); return buf;
		}
	}
	switch (id) {
		case P_DLY_FB:
		case P_CFB:
		case P_MIX:
		case P_TONE:
		case P_CSIZE:
		case P_MODA:
		case P_MODB:
		case P_IN_L_ATT:
		case P_IN_R_ATT:
		case P_FB_ATT:
		case P_PITCH_ATT:
		case P_TONE_ATT:
		case P_SIZE_ATT:
		case P_CFB_ATT:
		case P_MODA_ATT:
		case P_MODB_ATT:
			std::snprintf(buf, sizeof buf, "%.0f %%", 100.f * v);
			return buf;
		case P_PITCH: std::snprintf(buf, sizeof buf, "%+.2f st", globalPitchSemis(v)); return buf;
		case P_TIME: {
			float ms = beatMs(v);
			std::snprintf(buf, sizeof buf, "%s  %.1f BPM", formatMs(ms).c_str(), 60000.f / ms);
			return buf;
		}
		case P_DIV:
		case P_CDIV: std::snprintf(buf, sizeof buf, "/%d", kDiv[clampi(w, 0, 15)]); return buf;
		case P_GRID: std::snprintf(buf, sizeof buf, "%d / beat", kGrid[clampi(w, 0, 7)]); return buf;
		case P_STACK: {
			int s = kStack[clampi(w, 0, 4)];
			std::snprintf(buf, sizeof buf, "%d x %d", 16 / s, s);
			return buf;
		}
		case P_GROOVE: return kGrooveNames[clampi(w, 0, 15)];
		case P_FB_TAP_L:
		case P_FB_TAP_R: return fbTapName(clampi(w, 0, 17));
		case P_SLIP:
		case P_FB_PITCH_L:
		case P_FB_PITCH_R:
		case P_FB_DET_L:
		case P_FB_DET_R: std::snprintf(buf, sizeof buf, "%+d", w); return buf;
		case P_PINGPONG:
		case P_DLY_FX:
		case P_CMB_FX:
		case P_DLY_MUTE:
		case P_CMB_MUTE:
		case P_REVERSE:
		case P_FREEZE:
		case P_TMOD_FINE:
		case P_SMOD_FINE: return w ? "ON" : "OFF";
		case P_CPATT: return kCombPatternNames[clampi(w, 0, 15)];
		case P_CSLOPE: return kSlopeNames[clampi(w, 0, 3)];
		case P_CFB_MODE: return kFbModeNames[clampi(w, 0, 3)];
		case P_CCLK_SRC: return kClkSrcNames[clampi(w, 0, 3)];
		case P_CSIZE_ENC: return formatMs(combEncMs(v));
		case P_TMOD_WAVE:
		case P_SMOD_WAVE: return kWaveNames[clampi(w, 0, 7)];
		case P_TMOD_RATE:
		case P_SMOD_RATE: std::snprintf(buf, sizeof buf, "%.3g Hz", modRateHz(v)); return buf;
		case P_GRAIN_QTY: return kGrainQtyNames[clampi(w, 0, 3)];
		case P_GRAIN_SIZE: std::snprintf(buf, sizeof buf, "%g ms", kGrainMs[clampi(w, 0, 7)]); return buf;
		case P_TRIG_MODE: return kTrigModeNames[clampi(w, 0, 15)];
		case P_ROUTING: return kRoutingNames[clampi(w, 0, 3)];
		case P_INPUT_MODE: return kInputModeNames[clampi(w, 0, 2)];
		case P_MODA_DEST:
		case P_MODB_DEST: return kModDestNames[clampi(w, 0, MD_COUNT - 1)];
		case P_RAND_DEST: return kRandNames[clampi(w, 0, 15)];
		case P_PRESET_NUM: std::snprintf(buf, sizeof buf, "%03d", w); return buf;
		default: std::snprintf(buf, sizeof buf, "%d", w); return buf;
	}
}

}  // namespace rainmaker
