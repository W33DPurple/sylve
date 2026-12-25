// Rainmaker: the factory presets of the module. Settings written for it, for
// the owner's music (psytrance delays at 145 BPM, dub echoes, forest
// resonances, drones); not the factory presets of Intellijel, which are not
// reproduced. Each one is a list of the parameters that differ from the blank
// panel (a single tap delay, tap 4 at 120 BPM).
//
// tools/make_presets.cpp writes them as presets/Rainmaker/<NN_name>.vcvm, the
// folder Rack lists in the Preset menu of the module; tests/test_rainmaker.cpp
// checks the files against this list and plays every one of them. The module
// can also copy them into its own preset memory (menu).
//
// Times are those of 145 BPM; a clock at the delay's CLK input replaces them.
#pragma once
#include "../../core/Quantum.hpp"
#include "Panel.hpp"

#include <string>
#include <vector>

namespace rainmaker {

struct PresetValue {
	int id;
	float value;
};

struct PresetDef {
	std::string name;
	std::vector<PresetValue> values;
};

/** A tap, as a preset writes it. */
struct TapSet {
	int tap;  // 1..16
	float level, pan;
	int type = FT_NONE;
	float cut = 1000.f, q = 4.f, pitch = 0.f, detune = 0.f;
};

inline void addTap(std::vector<PresetValue>& v, const TapSet& t) {
	int k = t.tap - 1;
	v.push_back({tapParam(k, TF_LEVEL), t.level});
	v.push_back({tapParam(k, TF_PAN), t.pan});
	v.push_back({tapParam(k, TF_TYPE), (float) t.type});
	v.push_back({tapParam(k, TF_CUT), t.cut});
	v.push_back({tapParam(k, TF_Q), t.q});
	v.push_back({tapParam(k, TF_PITCH), t.pitch});
	v.push_back({tapParam(k, TF_DETUNE), t.detune});
}

/** The level of tap 4 of the blank panel set back to 0, so that a preset
lists only the taps it uses. */
inline void silenceDefault(std::vector<PresetValue>& v) {
	v.push_back({tapParam(3, TF_LEVEL), 0.f});
}

constexpr float kBpm145Ms = 60000.f / 145.f;

inline const std::vector<PresetDef>& factoryPresets() {
	static std::vector<PresetDef> presets;
	static qt::Built built{false};
	if (built)
		return presets;
	const float t145 = beatParam(kBpm145Ms);

	// --- 1. Psytrance sixteenth-note echo --------------------------------
	// The classic 3/16 echo of psytrance, bouncing: tap 3 left, tap 6 right,
	// fed back from tap 3 with ping-pong, the lows cut in the feedback and in
	// the taps so that the kick and the bass stay dry.
	{
		std::vector<PresetValue> v;
		silenceDefault(v);
		v.insert(v.end(), {{P_TIME, t145}, {P_GRID, 3}, {P_DLY_FB, 0.42f}, {P_TONE, 0.66f}, {P_MIX, 0.42f},
			{P_FB_TAP_L, 2}, {P_FB_TAP_R, 2}, {P_PINGPONG, 1}, {P_DLY_GAIN, 11}});
		addTap(v, {3, 15, -6, FT_HP, 260.f, 3.f});
		addTap(v, {6, 12, 6, FT_HP, 420.f, 3.f});
		addTap(v, {9, 8, -3, FT_BP, 1800.f, 3.f});
		presets.push_back({"Psy 16th Echo", v});
	}
	// --- 2. Dub chord echo -------------------------------------------------
	// A dotted-eighth echo that darkens at each repeat: lowpass taps, the
	// feedback lowpassed and slightly detuned, a slow wobble of the time.
	{
		std::vector<PresetValue> v;
		silenceDefault(v);
		v.insert(v.end(), {{P_TIME, t145}, {P_GRID, 3}, {P_DLY_FB, 0.62f}, {P_TONE, 0.30f}, {P_MIX, 0.45f},
			{P_FB_TAP_L, 5}, {P_FB_TAP_R, 5}, {P_PINGPONG, 1}, {P_FB_DET_L, -3}, {P_FB_DET_R, 3},
			{P_TMOD_WAVE, 1}, {P_TMOD_LEVEL, 2}, {P_TMOD_RATE, 0.30f}, {P_DLY_GAIN, 11}});
		addTap(v, {3, 14, -4, FT_LP, 2400.f, 2.f});
		addTap(v, {6, 15, 4, FT_LP, 1600.f, 3.f});
		addTap(v, {12, 10, 0, FT_LP, 900.f, 3.f});
		presets.push_back({"Dub Chord Echo", v});
	}
	// --- 3. Forest metal comb ----------------------------------------------
	// Percussion into the comb (Fibonacci spacing: inharmonic, metallic),
	// ringing, then a few soft echoes in the forest.
	{
		std::vector<PresetValue> v;
		silenceDefault(v);
		v.insert(v.end(), {{P_ROUTING, 1}, {P_CMB_FX, 1}, {P_CPATT, 3}, {P_CTAPS, 24}, {P_CSLOPE, 2},
			{P_CSIZE, 0.36f}, {P_CFB, 0.78f}, {P_CFB_MODE, 0}, {P_CMB_GAIN, 4},
			{P_TIME, t145}, {P_GRID, 3}, {P_DLY_WET, 45}, {P_DLY_FB, 0.30f}, {P_TONE, 0.62f},
			{P_FB_TAP_L, 5}, {P_FB_TAP_R, 6}, {P_MIX, 0.55f}, {P_DLY_GAIN, 10}});
		addTap(v, {3, 12, -5, FT_BP, 2200.f, 6.f});
		addTap(v, {6, 11, 5, FT_BP, 3300.f, 6.f});
		addTap(v, {7, 9, 2, FT_BP, 1500.f, 6.f});
		presets.push_back({"Forest Metal Comb", v});
	}
	// --- 4. Pitched cascade --------------------------------------------------
	// Eight sixteenths climbing a minor arpeggio, each softer and further out.
	{
		std::vector<PresetValue> v;
		silenceDefault(v);
		v.insert(v.end(), {{P_TIME, t145}, {P_GRID, 3}, {P_DLY_FB, 0.25f}, {P_TONE, 0.55f}, {P_MIX, 0.45f},
			{P_FB_TAP_L, 7}, {P_FB_TAP_R, 7}, {P_FB_PITCH_L, 12}, {P_FB_PITCH_R, 12},
			{P_GRAIN_QTY, 1}, {P_GRAIN_SIZE, 3}, {P_DLY_GAIN, 10}});
		const float steps[8] = {3, 7, 10, 12, 15, 19, 22, 24};
		for (int i = 0; i < 8; i++) {
			// above +15 the tap's own shift ends: the rest is the octave of
			// the feedback, which comes back an octave up
			float p = steps[i] > 15.f ? steps[i] - 12.f : steps[i];
			addTap(v, {i + 1, 15.f - i, (i % 2 ? 5.f : -5.f) * (0.3f + 0.1f * i), FT_NONE, 1000.f, 4.f, p});
		}
		presets.push_back({"Pitched Cascade", v});
	}
	// --- 5. Dark resonant drone wash -----------------------------------------
	// Long, low echoes an octave down into a slowly moving comb: a wash
	// under the track.
	{
		std::vector<PresetValue> v;
		silenceDefault(v);
		v.insert(v.end(), {{P_TIME, t145}, {P_GRID, 1}, {P_DLY_FB, 0.5f}, {P_TONE, 0.28f}, {P_MIX, 0.6f},
			{P_FB_TAP_L, 1}, {P_FB_TAP_R, 2}, {P_FB_PITCH_L, -12}, {P_FB_PITCH_R, -12}, {P_FB_DET_R, 5},
			{P_GRAIN_QTY, 2}, {P_GRAIN_SIZE, 5},
			{P_CMB_FX, 1}, {P_CPATT, 7}, {P_CTAPS, 64}, {P_CSLOPE, 3}, {P_CCLK_SRC, 2},
			{P_CSIZE_ENC, combEncParam(27.f)}, {P_CFB, 0.72f}, {P_CFB_MODE, 2},
			{P_SMOD_WAVE, 2}, {P_SMOD_LEVEL, 4}, {P_SMOD_RATE, 0.12f}, {P_CMB_GAIN, 9}, {P_DLY_GAIN, 10}});
		addTap(v, {1, 13, -4, FT_LP, 900.f, 6.f, 0.f, -4.f});
		addTap(v, {2, 13, 4, FT_LP, 700.f, 6.f, -12.f, 4.f});
		addTap(v, {3, 10, 0, FT_BP, 320.f, 9.f, -12.f});
		presets.push_back({"Dark Drone Wash", v});
	}
	// --- 6. Karplus string -----------------------------------------------------
	// The comb as a plucked string tuned by 1V/OCT (0 V = C4); TRIGGER
	// plucks it with a noise ping. With an input, the input excites it.
	{
		std::vector<PresetValue> v;
		silenceDefault(v);
		v.insert(v.end(), {{P_ROUTING, 1}, {P_DLY_FX, 0}, {P_CMB_FX, 1}, {P_CPATT, 0}, {P_CTAPS, 1},
			{P_CSIZE, 0.5f}, {P_CFB, 0.82f}, {P_CFB_MODE, 0}, {P_CMB_GAIN, 7}, {P_MIX, 1.f}, {P_TRIG_MODE, TM_PING}});
		presets.push_back({"Karplus String", v});
	}
	// --- 7. Spectral rain ----------------------------------------------------------
	// Sixteen sixteenths through bandpass filters falling from 4 kHz to
	// 200 Hz, softer as they fall: the spectral delay of the module's name.
	{
		std::vector<PresetValue> v;
		silenceDefault(v);
		v.insert(v.end(), {{P_TIME, t145}, {P_GRID, 3}, {P_DLY_FB, 0.0f}, {P_MIX, 0.5f}, {P_DLY_GAIN, 13}});
		for (int i = 0; i < 16; i++) {
			float cut = std::round(4000.f * std::pow(200.f / 4000.f, i / 15.f));
			addTap(v, {i + 1, 15.f - 0.5f * i, (i % 2 ? 1.f : -1.f) * (2.f + (i % 5)), FT_BP, cut, 9.f});
		}
		presets.push_back({"Spectral Rain", v});
	}
	// --- 8. Reverse swell ----------------------------------------------------------
	// The delay read backwards over a beat, two taps, a long tail.
	{
		std::vector<PresetValue> v;
		silenceDefault(v);
		v.insert(v.end(), {{P_TIME, t145}, {P_GRID, 3}, {P_REVERSE, 1}, {P_DLY_FB, 0.45f}, {P_TONE, 0.45f},
			{P_FB_TAP_L, 3}, {P_FB_TAP_R, 3}, {P_MIX, 0.5f}, {P_DLY_GAIN, 10}});
		addTap(v, {4, 15, -3, FT_LP, 3000.f, 2.f});
		addTap(v, {8, 13, 3, FT_LP, 2000.f, 2.f, 12.f});
		presets.push_back({"Reverse Swell", v});
	}
	built = true;
	return presets;
}

/** The values of a preset: the blank panel, then its own. */
inline void presetParams(const PresetDef& preset, float* v) {
	defaultParams(v);
	for (const PresetValue& pv : preset.values)
		v[pv.id] = pv.value;
}

}  // namespace rainmaker
