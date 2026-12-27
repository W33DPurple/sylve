#pragma once
// ECORCE: the table of its controls and the eight factory masters. Pure C++17,
// no Rack header: the module (src/instruments/Ecorce.cpp) configures its Rack
// params from it, the surface and the tests read the same table.
//
// Ids are in saved patches: add at the end, never move.
#include "../../core/Device.hpp"
#include "../studiofx/CutFilter.hpp"
#include "../studiofx/Equalizer550.hpp"
#include "../studiofx/Leveler.hpp"
#include "../studiofx/Limiter2254.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace ecorce {

// (patterns32, 2026-11-22) the masters, one per rack scene, A1-D8
// (core/ScenePages.hpp); the factory fills A1-A8, B-D are empty.
constexpr int kScenes = 32;

/// Full scale: Rack's audio interface (VCV Audio) plays +-10 V as +-1, so
/// 0 dBFS is a peak of 10 V. Every dBFS, dBTP and LUFS of ECORCE counts from it.
constexpr float kFullScaleVolts = 10.f;

enum Param {
	// SOURCE
	P_INPUT, P_WIDTH, P_BALANCE, P_MONOBASS,
	// FILTRE: the Altec 9067B
	P_CUT_IN, P_CUT_LO, P_CUT_HI,
	// AMPLI: the glue, the LA-2A
	P_GLUE_IN, P_GLUE_PEAK, P_GLUE_GAIN, P_GLUE_MODE, P_GLUE_EMPH, P_GLUE_MIX,
	// FX: the API 550B
	P_EQ_IN, P_EQ_F1, P_EQ_G1, P_EQ_F2, P_EQ_G2, P_EQ_F3, P_EQ_G3, P_EQ_F4, P_EQ_G4, P_EQ_LOSHELF, P_EQ_HISHELF,
	// MOD: ENERGY and what it moves
	P_ENERGY, P_NRG_GLUE, P_NRG_AIR, P_NRG_DRIVE, P_NRG_WIDTH,
	// MACHINE: the Neve 2254 limiter, the safety ceiling, the loudness target
	P_LIM_IN, P_DRIVE, P_LIM_LEVEL, P_LIM_REC, P_SAFE, P_CEIL, P_TARGET, P_OUT, P_MATCH,
	// (2026-11-05, the sound batch) the glue's side chain high-pass (GLUE);
	// the last stage when Safety is on (LIMIT 3/3 CEILING, Ceiling.hpp): its
	// kind (the old soft ceiling at 1x, or the look-ahead true-peak limiter),
	// its release, and the 4x clipper in front of it.
	P_GLUE_SCHP, P_CEIL_TYPE, P_CEIL_REL, P_CLIP,
	// (2026-11-18, lot SONS4) GLUE 2/2 MULTI: the multiband compressor of the
	// insert MULTIBAND (machines/insert/sons4/Multiband.hpp) between the glue
	// and the limiter; out by default (every patch of before: as it was).
	P_MB_IN, P_MB_DEPTH, P_MB_TIME, P_MB_STYLE, P_MB_LOX, P_MB_HIX, P_MB_LOW, P_MB_HIGH,
	// (lot2012 console2) GLUE 3/3 BUS: the VCA bus compressor (an SSL G-Bus's
	// law) that GLUE MODE "VCA" puts in the LA-2A's place: threshold, ratio,
	// attack, release (auto = program dependent).
	P_BUS_THR, P_BUS_RATIO, P_BUS_ATK, P_BUS_REL,
	// (lot2012 console2) INPUT: the width of the lows and of the highs (the
	// side split at two crossovers; the mids keep WIDTH). WidHi over the side
	// is the M/S EQ's air on the sides.
	P_WID_LO, P_WID_HI, P_WID_LOX, P_WID_HIX,
	// (lot2012 console2) EQ 2/2: the dynamic EQ, one band that only dips when
	// it shouts (the 3-5 kHz of a lead): its frequency, threshold, depth (0 = out).
	P_DEQ_FREQ, P_DEQ_THR, P_DEQ_DEPTH,
	// (lot2012 console2) LIMIT 3/3: the circuit PUSH drives into the 2254.
	P_DRV_TYPE,
	// (lot 9) EQ 2/2: what the four bands work on (the whole, its middle, its
	// sides). MATCH (Tone.hpp): how much of the correction towards the reference,
	// then its nine bands (dB at 100 %), which the MATCH button writes: no page
	// shows them, they are kept with the master.
	P_EQ_MS, P_RM_AMT,
	P_RM_B1, P_RM_B2, P_RM_B3, P_RM_B4, P_RM_B5, P_RM_B6, P_RM_B7, P_RM_B8, P_RM_B9,
	// (lot 10) LIMIT 3/3: how far the two sides are held back together by the new ceilings (Finish.hpp).
	P_CEIL_LINK,
	// (lot 10) EQ 3/8 to 8/8: the six precise bands (Peq.hpp), kPqFields a band: peqParam().
	P_PQ1,
	P_COUNT = P_PQ1 + 6 * 7
};
/// (lot 10) What a precise band is set by.
enum PqField { PQ_TYPE, PQ_FREQ, PQ_GAIN, PQ_Q, PQ_PART, PQ_DYN, PQ_THR, kPqFields };
constexpr int peqParam(int band, int field) { return P_PQ1 + kPqFields * band + field; }
static_assert(peqParam(5, PQ_THR) + 1 == P_COUNT, "the precise bands are the last");
/// The ceilings (P_CEIL_TYPE): the two of before, then those of Finish.hpp.
enum CeilType { CT_SOFT, CT_TRUE, CT_CLEAN, CT_PUNCH, CT_LOUD, CT_SAFE };

/// How a value reads on the display.
enum Unit : uint8_t { U_DB, U_PCT, U_SWITCH, U_DBFS, U_LUFS, U_WIDTH, U_BAL, U_OCT, U_Q };  // (lot 10) U_OCT: octaves over 20 Hz; U_Q: octaves over a Q of 1

struct ParamDef {
	const char* name;       // the Rack param's name
	const char* shortName;  // eight characters at most, over its encoder
	float min, max, def;
	Unit unit;
	const char* steps;      // U_SWITCH: the positions, '|' between them
};

/// (lot 10) A frequency (20 Hz to 20 kHz) and a Q (0.3 to 12) as their knobs count them: in octaves.
inline float hzOfKnob(float v) { return 20.f * std::exp2(v); }
inline float knobOfHz(float hz) { return std::log2(hz / 20.f); }
inline float qOfKnob(float v) { return std::exp2(v); }
inline float knobOfQ(float q) { return std::log2(q); }
constexpr float kOctMax = 9.9657843f, kLqMin = -1.7369656f, kLqMax = 3.5849625f;

inline const ParamDef& param(int id) {
	static const ParamDef kTable[P_COUNT] = {
		{"Input gain", "Input", -12.f, 12.f, 0.f, U_DB, nullptr},
		{"Stereo width", "Width", 0.f, 2.f, 1.f, U_WIDTH, nullptr},
		{"Balance", "Balance", -1.f, 1.f, 0.f, U_BAL, nullptr},
		{"Bass in mono below", "MonoBass", 0.f, 5.f, 0.f, U_SWITCH, "off|60 Hz|90 Hz|120 Hz|150 Hz|200 Hz"},
		{"Cut filter (9067B) in", "Cut", 0.f, 1.f, 1.f, U_SWITCH, "out|in"},
		{"Low cut (9067B LO FREQ CUT OFF)", "LoCut", 0.f, 10.f, 0.f, U_SWITCH, "off|70 Hz|100 Hz|150 Hz|250 Hz|500 Hz|1 kHz|2 kHz|3 kHz|5 kHz|7.5 kHz"},
		{"High cut (9067B HI FREQ CUT OFF)", "HiCut", 0.f, 10.f, 10.f, U_SWITCH, "250 Hz|500 Hz|1 kHz|2 kHz|3 kHz|4 kHz|5 kHz|6 kHz|8 kHz|10 kHz|off"},
		{"Glue (LA-2A) in", "Glue", 0.f, 1.f, 1.f, U_SWITCH, "out|in"},
		{"Glue peak reduction", "PeakRed", 0.f, 1.f, 0.25f, U_PCT, nullptr},
		{"Glue gain (make-up)", "GlueGain", -6.f, 18.f, 0.f, U_DB, nullptr},
		{"Glue mode", "Glue Md", 0.f, 2.f, 0.f, U_SWITCH, "comp|limit|VCA"},  // (corr2 surface, S14) 7 at most (was "compress"); (lot2012 console2) VCA: GLUE 3/3 BUS
		{"Glue emphasis (R37)", "Emphasis", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Glue mix (parallel)", "GlueMix", 0.f, 1.f, 1.f, U_PCT, nullptr},
		{"Equalizer (550B) in", "EQ", 0.f, 1.f, 1.f, U_SWITCH, "out|in"},
		{"EQ low frequency", "LowFreq", 0.f, 6.f, 3.f, U_SWITCH, "30 Hz|40 Hz|50 Hz|100 Hz|200 Hz|300 Hz|400 Hz"},
		{"EQ low gain", "LowGain", 0.f, 10.f, 5.f, U_SWITCH, "-12 dB|-9 dB|-6 dB|-4 dB|-2 dB|0 dB|+2 dB|+4 dB|+6 dB|+9 dB|+12 dB"},
		{"EQ low-mid frequency", "LMFreq", 0.f, 6.f, 3.f, U_SWITCH, "75 Hz|150 Hz|180 Hz|240 Hz|500 Hz|700 Hz|1 kHz"},
		{"EQ low-mid gain", "LMGain", 0.f, 10.f, 5.f, U_SWITCH, "-12 dB|-9 dB|-6 dB|-4 dB|-2 dB|0 dB|+2 dB|+4 dB|+6 dB|+9 dB|+12 dB"},
		{"EQ high-mid frequency", "HMFreq", 0.f, 6.f, 3.f, U_SWITCH, "800 Hz|1.5 kHz|3 kHz|5 kHz|8 kHz|10 kHz|12.5 kHz"},
		{"EQ high-mid gain", "HMGain", 0.f, 10.f, 5.f, U_SWITCH, "-12 dB|-9 dB|-6 dB|-4 dB|-2 dB|0 dB|+2 dB|+4 dB|+6 dB|+9 dB|+12 dB"},
		{"EQ high frequency", "HighFreq", 0.f, 6.f, 3.f, U_SWITCH, "2.5 kHz|5 kHz|7 kHz|10 kHz|12.5 kHz|15 kHz|20 kHz"},
		{"EQ high gain", "HighGain", 0.f, 10.f, 5.f, U_SWITCH, "-12 dB|-9 dB|-6 dB|-4 dB|-2 dB|0 dB|+2 dB|+4 dB|+6 dB|+9 dB|+12 dB"},
		{"EQ low band shape", "LoShape", 0.f, 1.f, 0.f, U_SWITCH, "peak|shelf"},
		{"EQ high band shape", "HiShape", 0.f, 1.f, 0.f, U_SWITCH, "peak|shelf"},
		{"Energy (the touch strip)", core::words::kEnergy, 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Energy to glue", ">Glue", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"Energy to air (EQ high gain)", ">Air", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"Energy to push (into the limiter)", ">Push", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"Energy to width", ">Width", 0.f, 1.f, 0.3f, U_PCT, nullptr},
		{"Limiter (2254) in", "Limiter", 0.f, 1.f, 1.f, U_SWITCH, "out|in"},
		{"Push into the limiter (louder, not dirtier)", "Push", 0.f, 12.f, 0.f, U_DB, nullptr},
		{"Limit level (2254)", "LimLevel", 0.f, 16.f, 10.f, U_DBFS, nullptr},
		{"Limiter recovery", "Recover", 0.f, 3.f, 3.f, U_SWITCH, "100 ms|200 ms|800 ms|auto"},
		{"Safety ceiling", "Safety", 0.f, 1.f, 1.f, U_SWITCH, "off|on"},
		{"Ceiling", "Ceiling", -6.f, 0.f, -1.f, U_DBFS, nullptr},
		{"Loudness target", "Target", -23.f, -6.f, -14.f, U_LUFS, nullptr},
		{"Output gain", "Output", -12.f, 6.f, 0.f, U_DB, nullptr},
		{"A/B at equal loudness", "A/BMatch", 0.f, 1.f, 1.f, U_SWITCH, "off|on"},
		{"Glue side chain high-pass", "SC HP", 0.f, 4.f, 0.f, U_SWITCH, "off|60 Hz|90 Hz|120 Hz|150 Hz"},
		{"Ceiling type", "CeilType", 0.f, 5.f, 1.f, U_SWITCH, "soft 1x|true pk|clean|punch|loud|safe"},  // (lot 10) from clean on: Finish.hpp
		{"Ceiling release", "CeilRel", 0.f, 4.f, 4.f, U_SWITCH, "10 ms|30 ms|100 ms|300 ms|auto"},
		{"Clipper (4x) into the ceiling", "Clip", 0.f, 6.f, 0.f, U_DB, nullptr},
		{"Multiband (MULTI) in", "Multi", 0.f, 1.f, 0.f, U_SWITCH, "out|in"},
		{"Multiband depth", "MbDepth", 0.f, 1.f, 0.3f, U_PCT, nullptr},
		{"Multiband time", "MbTime", 0.f, 1.f, 0.5f, U_PCT, nullptr},
		{"Multiband style (down / both / up)", "MbStyle", -1.f, 1.f, -0.5f, U_PCT, nullptr},
		{"Multiband low crossover", "MbLoX", 0.f, 4.f, 2.f, U_SWITCH, "80 Hz|120 Hz|180 Hz|250 Hz|350 Hz"},
		{"Multiband high crossover", "MbHiX", 0.f, 3.f, 1.f, U_SWITCH, "1.5 kHz|2.5 kHz|4 kHz|6 kHz"},
		{"Multiband low band level", "MbLow", -6.f, 6.f, 0.f, U_DB, nullptr},
		{"Multiband high band level", "MbHigh", -6.f, 6.f, 0.f, U_DB, nullptr},
		// (lot2012 console2)
		{"Bus compressor threshold (GLUE MODE VCA)", "BusThr", -30.f, 0.f, -12.f, U_DBFS, nullptr},
		{"Bus compressor ratio", "Ratio", 0.f, 2.f, 1.f, U_SWITCH, "2:1|4:1|10:1"},
		{"Bus compressor attack", "Attack", 0.f, 5.f, 3.f, U_SWITCH, "0.1ms|0.3ms|1ms|3ms|10ms|30ms"},
		{"Bus compressor release", "Release", 0.f, 4.f, 4.f, U_SWITCH, "0.1s|0.3s|0.6s|1.2s|auto"},
		{"Width of the lows", "WidLow", 0.f, 2.f, 1.f, U_WIDTH, nullptr},
		{"Width of the highs (air on the sides)", "WidHigh", 0.f, 2.f, 1.f, U_WIDTH, nullptr},
		{"Width low crossover", "WidLoX", 0.f, 3.f, 1.f, U_SWITCH, "120 Hz|200 Hz|300 Hz|500 Hz"},
		{"Width high crossover", "WidHiX", 0.f, 4.f, 1.f, U_SWITCH, "2.5kHz|4 kHz|6 kHz|8 kHz|10kHz"},
		{"Dynamic EQ frequency", "DynFreq", 0.f, 4.f, 2.f, U_SWITCH, "2 kHz|3 kHz|4 kHz|5 kHz|6.5kHz"},
		{"Dynamic EQ threshold", "DynThr", -40.f, 0.f, -24.f, U_DBFS, nullptr},
		{"Dynamic EQ depth (0 = out)", "DynDepth", 0.f, 9.f, 0.f, U_DB, nullptr},
		{"Drive circuit into the limiter", "Circuit", 0.f, 5.f, 0.f, U_SWITCH, "clean|tube|tape|clip|iron|air"},
		// (lot 9)
		{"EQ on the whole, the middle or the sides", "EQ M/S", 0.f, 2.f, 0.f, U_SWITCH, "stereo|mid|sides"},
		{"Match the tone of the reference", "RefMatch", 0.f, 1.f, 0.f, U_PCT, nullptr},
		{"Match, sub (45 Hz)", "MatchSub", -4.f, 4.f, 0.f, U_DB, nullptr},
		{"Match, 90 Hz", "Match90", -4.f, 4.f, 0.f, U_DB, nullptr},
		{"Match, 180 Hz", "Match180", -4.f, 4.f, 0.f, U_DB, nullptr},
		{"Match, 355 Hz", "Match355", -4.f, 4.f, 0.f, U_DB, nullptr},
		{"Match, 710 Hz", "Match710", -4.f, 4.f, 0.f, U_DB, nullptr},
		{"Match, 1.4 kHz", "Match1k4", -4.f, 4.f, 0.f, U_DB, nullptr},
		{"Match, 2.8 kHz", "Match2k8", -4.f, 4.f, 0.f, U_DB, nullptr},
		{"Match, 5.6 kHz", "Match5k6", -4.f, 4.f, 0.f, U_DB, nullptr},
		{"Match, air (11.2 kHz)", "MatchAir", -4.f, 4.f, 0.f, U_DB, nullptr},
		// (lot 10)
		{"Ceiling link of the two sides", "CeilLink", 0.f, 1.f, 1.f, U_PCT, nullptr},
#define PQ_BAND(n, oct) \
	{"Precise band " n " type", "P" n " Type", 0.f, 4.f, 0.f, U_SWITCH, "off|bell|loshelf|hishelf|notch"}, \
	{"Precise band " n " frequency", "P" n " Freq", 0.f, kOctMax, oct, U_OCT, nullptr}, \
	{"Precise band " n " gain", "P" n " Gain", -12.f, 12.f, 0.f, U_DB, nullptr}, \
	{"Precise band " n " Q", "P" n " Q", kLqMin, kLqMax, 0.f, U_Q, nullptr}, \
	{"Precise band " n " part", "P" n " Part", 0.f, 2.f, 0.f, U_SWITCH, "stereo|mid|sides"}, \
	{"Precise band " n " dynamic depth (0 = still)", "P" n " Dyn", -12.f, 12.f, 0.f, U_DB, nullptr}, \
	{"Precise band " n " dynamic threshold", "P" n " Thr", -60.f, 0.f, -30.f, U_DBFS, nullptr}
		PQ_BAND("1", 1.5849625f),  // 60 Hz
		PQ_BAND("2", 3.3219281f),  // 200 Hz
		PQ_BAND("3", 4.9068906f),  // 600 Hz
		PQ_BAND("4", 6.9657843f),  // 2.5 kHz
		PQ_BAND("5", 8.2288187f),  // 6 kHz
		PQ_BAND("6", 9.2288187f),  // 12 kHz
#undef PQ_BAND
	};
	return kTable[id >= 0 && id < P_COUNT ? id : 0];
}
inline bool stepped(int id) {
	const ParamDef& d = param(id);
	return d.unit == U_SWITCH || id == P_LIM_LEVEL;
}

inline float dbToGain(float db) { return std::pow(10.f, db / 20.f); }
/// The limit level of the 2254 (a switch of half decibels, +4 to +12 dBu) in
/// dBFS of this machine: +4 dBu is 5 V, -6 dBFS; +12 dBu is about +2 dBFS.
inline float limitDbfs(int step) { return 20.f * std::log10(sfx::voltsOfDbu(n2254::limitDbu(step)) / kFullScaleVolts); }

/// The value of control `id` in eight characters.
inline void valueText(int id, float v, char* out, size_t size) {
	const ParamDef& d = param(id);
	switch (d.unit) {
		case U_DB: std::snprintf(out, size, "%+.1fdB", static_cast<double>(v)); break;
		case U_PCT: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_DBFS:
			std::snprintf(out, size, "%.1fdBFS", static_cast<double>(id == P_LIM_LEVEL ? limitDbfs(static_cast<int>(std::lround(v))) : v));
			if (std::strlen(out) > 7)  // (corr2 surface, S14) 7 at most: off the slot ("-1dBFS", was "-1.0dBFS")
				std::snprintf(out, size, "%.0fdBFS", static_cast<double>(id == P_LIM_LEVEL ? limitDbfs(static_cast<int>(std::lround(v))) : v));
			break;
		case U_LUFS: std::snprintf(out, size, "%dLUFS", static_cast<int>(std::lround(v))); break;
		case U_WIDTH: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_BAL:
			if (std::fabs(v) < 0.005f)
				std::snprintf(out, size, "C");
			else
				std::snprintf(out, size, "%s%d", v < 0.f ? "L" : "R", static_cast<int>(std::lround(std::fabs(v) * 100.f)));
			break;
		case U_OCT: {
			const double hz = static_cast<double>(hzOfKnob(v));
			std::snprintf(out, size, hz < 99.95 ? "%.1fHz" : hz < 999.5 ? "%.0fHz" : hz < 9995.0 ? "%.2fkHz" : "%.1fkHz", hz < 999.5 ? hz : 0.001 * hz);
			break;
		}
		case U_Q: std::snprintf(out, size, qOfKnob(v) < 9.995f ? "%.2f" : "%.1f", static_cast<double>(qOfKnob(v))); break;
		default:
			if (!core::deviceStepName(d.steps, static_cast<int>(std::lround(v - d.min)), out, size))
				std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
			break;
	}
}

/// A set of controls: what a scene, the bank and Undo hold.
struct Settings {
	float v[P_COUNT];
	Settings() { defaults(); }
	void defaults() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = param(i).def;
	}
	int step(int id) const { return static_cast<int>(std::lround(v[id])); }
	bool on(int id) const { return v[id] > 0.5f; }
};

/// One master on a scene button.
struct Scene {
	bool used = false;
	char name[9] = {};
	float v[P_COUNT] = {};
};

// --- the eight factory masters ---------------------------------------------------------
struct Preset {
	const char* name;
	struct Set {
		int id;
		float v;
	} set[24];
};
constexpr int kPresetCount = 8;
/// What each master changes from the defaults (the rest: the table's default).
/// LIM LEVEL steps: 8 = -2.0 dBFS, 10 = -1.0, 11 = -0.5. DRIVE and INPUT are
/// set so that a mix of about -21 LUFS (peaks near 4.3 V: Push Core's master
/// with a few machines) comes out near the master's TARGET (measured on a
/// synthetic 145 BPM mix; to be checked on real mixes, by ear).
/// (2026-11-05) CLUB, PSY LOUD and DUB: the glue's side chain high-passed at
/// 90 Hz (the kick no longer pumps it); the masters a patch holds keep theirs.
/// (2026-11-17, crash test) The rack of the seven machines comes in at -14 to
/// -18 LUFS, not -21: CLUB came out at -8.3 for its -11 (INPUT +4 -> -2 dB:
/// -11.6 measured), PSY LOUD as loud (INPUT +8 -> +4). Their LoCut at 70 Hz
/// took the kick's weight (sub -8.4 -> -15.1 dB): off, the DC blocker of
/// Chain.hpp removes the DC instead. The masters of a patch saved before
/// follow (factoryUpdate()).
/// (2026-11-19, FIX5) The four masters FIX2 left at INPUT 0 (calibrated for a
/// rack at -21.5 LUFS) came out 3 to 5 dB over their TARGET on a rack at -16 to
/// -18 (tools/fix5_core_probe.cpp ecal: CHILL -11.1 / -12.7 for -16): their
/// INPUT lowered so they land as CLUB does (FIX2's measure on the real rack,
/// about 1 dB over): STREAM, CHILL, DUB, LIVESAFE.
constexpr const char* kFix5Names[4] = {"STREAM", "CHILL", "DUB", "LIVESAFE"};
/// (lot 9) On the two racks of four machines below they still came out 0.4 to 4.6 dB over it, VINYL (0 before)
/// 2.0 to 4.4: 1 to 3 dB lower. A master stored in a session keeps its own.
constexpr float kFix5Input[4] = {-4.f, -5.f, -4.f, -4.f};
/// (lot 9) PSY LOUD and the GENs made from it: INPUT +1 (+4 before). On two racks of four machines (HOUSE at
/// -14.8 LUFS, FULL-ON at -16.4) its limiter held back 11 to 12 dB, 16 at the kicks, and it came out no louder
/// than CLUB: the mix moved with the kick (1.8 dB) for nothing.
constexpr float kPsyLoudInput = 1.f;
inline const Preset& preset(int i) {
	static const Preset kPresets[kPresetCount] = {
		{"CLUB", {{P_EQ_LOSHELF, 1}, {P_EQ_F1, 2}, {P_EQ_G1, 6}, {P_EQ_HISHELF, 1}, {P_EQ_F4, 3}, {P_EQ_G4, 6},
		          {P_GLUE_PEAK, 0.35f}, {P_DRIVE, 12}, {P_INPUT, -2}, {P_LIM_LEVEL, 10}, {P_CEIL, -1.f}, {P_TARGET, -11}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {-1, 0}}},
		{"STREAM", {{P_EQ_HISHELF, 1}, {P_EQ_F4, 4}, {P_EQ_G4, 6}, {P_GLUE_PEAK, 0.3f}, {P_DRIVE, 7.5f}, {P_LIM_LEVEL, 10},
		            {P_CEIL, -1.f}, {P_TARGET, -14}, {P_MONOBASS, 2}, {P_INPUT, kFix5Input[0]}, {-1, 0}}},
		{"CHILL", {{P_GLUE_PEAK, 0.25f}, {P_GLUE_EMPH, 0.3f}, {P_EQ_F2, 3}, {P_EQ_G2, 4}, {P_EQ_HISHELF, 1}, {P_EQ_F4, 4},
		           {P_EQ_G4, 6}, {P_DRIVE, 7}, {P_LIM_LEVEL, 10}, {P_CEIL, -1.f}, {P_TARGET, -16}, {P_INPUT, kFix5Input[1]}, {-1, 0}}},
		{"PSY LOUD", {{P_GLUE_PEAK, 0.45f}, {P_GLUE_MIX, 0.8f}, {P_EQ_LOSHELF, 1}, {P_EQ_F1, 2}, {P_EQ_G1, 6},
		             {P_EQ_F2, 3}, {P_EQ_G2, 4}, {P_EQ_F3, 2}, {P_EQ_G3, 6}, {P_EQ_HISHELF, 1}, {P_EQ_F4, 5}, {P_EQ_G4, 7},
		             {P_DRIVE, 12}, {P_INPUT, kPsyLoudInput}, {P_LIM_LEVEL, 10}, {P_LIM_REC, 3}, {P_CEIL, -2.f}, {P_TARGET, -11}, {P_WIDTH, 1.1f},
		             {P_MONOBASS, 4}, {P_GLUE_SCHP, 2}, {-1, 0}}},
		{"DUB", {{P_CUT_HI, 8}, {P_EQ_LOSHELF, 1}, {P_EQ_F1, 3}, {P_EQ_G1, 7}, {P_GLUE_PEAK, 0.4f}, {P_DRIVE, 11}, {P_LIM_LEVEL, 10},
		         {P_TARGET, -12}, {P_MONOBASS, 3}, {P_GLUE_SCHP, 2}, {P_INPUT, kFix5Input[2]}, {-1, 0}}},
		{"VINYL", {{P_CUT_LO, 1}, {P_CUT_HI, 9}, {P_GLUE_PEAK, 0.3f}, {P_GLUE_EMPH, 0.5f}, {P_EQ_HISHELF, 1}, {P_EQ_F4, 4},
		           {P_EQ_G4, 4}, {P_DRIVE, 6.5f}, {P_LIM_LEVEL, 8}, {P_CEIL, -2.f}, {P_TARGET, -16}, {P_WIDTH, 0.9f}, {P_MONOBASS, 5}, {P_INPUT, -3}, {-1, 0}}},
		{"LIVESAFE", {{P_GLUE_PEAK, 0.3f}, {P_DRIVE, 8}, {P_LIM_LEVEL, 8}, {P_LIM_REC, 0}, {P_SAFE, 1}, {P_CEIL, -1.f},
		              {P_TARGET, -14}, {P_INPUT, kFix5Input[3]}, {-1, 0}}},
		{"BYPASS", {{P_CUT_IN, 0}, {P_GLUE_IN, 0}, {P_EQ_IN, 0}, {P_LIM_IN, 0}, {P_SAFE, 0}, {P_TARGET, -14}, {-1, 0}}},
	};
	return kPresets[i >= 0 && i < kPresetCount ? i : 0];
}
inline void presetInto(int i, Settings& s) {
	s.defaults();
	const Preset& p = preset(i);
	for (const Preset::Set& x : p.set) {
		if (x.id < 0)
			break;
		s.v[x.id] = x.v;
	}
}
/// (2026-11-17) A master saved before 17/11 under the name of CLUB or PSY
/// LOUD, with the factory's LoCut (70 Hz) and INPUT: today's (LoCut off, the
/// DC blocker; INPUT 6 or 4 dB lower). What the hand changed stays. True when
/// something moved.
inline bool factoryUpdate(const char* name, float* v) {
	float oldIn = 0.f, newIn = 0.f;
	if (!std::strcmp(name, "CLUB"))
		oldIn = 4.f, newIn = -2.f;
	else if (!std::strcmp(name, "PSY LOUD"))
		oldIn = 8.f, newIn = kPsyLoudInput;
	else
		return false;
	if (v[P_CUT_LO] != 1.f)
		return false;
	v[P_CUT_LO] = 0.f;
	if (v[P_INPUT] == oldIn)
		v[P_INPUT] = newIn;
	return true;
}
/// (FIX5) A master saved before 19/11 (ECORCE's line version 1 or 2) under the
/// name of STREAM, CHILL, DUB or LIVESAFE with the factory's INPUT (0 dB):
/// today's. An INPUT moved by hand stays. True when something moved.
inline bool factoryUpdate5(const char* name, float* v) {
	for (int k = 0; k < 4; k++)
		if (!std::strcmp(name, kFix5Names[k])) {
			if (v[P_INPUT] != 0.f)
				return false;
			v[P_INPUT] = kFix5Input[k];
			return true;
		}
	return false;
}
inline void presetScene(int i, Scene& sc) {
	Settings s;
	presetInto(i, s);
	sc.used = true;
	std::snprintf(sc.name, sizeof(sc.name), "%s", preset(i).name);
	for (int k = 0; k < P_COUNT; k++)
		sc.v[k] = s.v[k];
}

}  // namespace ecorce
