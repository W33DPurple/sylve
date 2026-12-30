#pragma once
#include "../../core/StepOffset.hpp"
// LIANE: the table of its controls. Pure C++17, no Rack header: the module
// (src/instruments/Liane.cpp) configures its Rack params from it, the surface
// (PushLiane.hpp) and the tests read the same table.
//
// Four lianes (a block of LP_COUNT each), then the machine (the clock, CHAOS,
// the voice of its own, the sends, ENERGY). Ids are in saved patches: add at
// the end, never move.
#include "../../core/DuckUnder.hpp"
#include "../../core/Device.hpp"
#include "../../core/Drive.hpp"
#include "../../core/OwnFilter.hpp"  // (lot2012 filtres) the filter's MODEL
#include "../../core/SoundShape.hpp"  // (29/12) the release, the filter's own sustain, the fold
#include "../../core/VelVol.hpp"  // (lot 27) VEL>VOL
#include "../seve/Muse.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>

namespace liane {

constexpr int kLanes = 4;
constexpr int kSteps = 8;
/// (patterns32) the patterns, one per rack scene, A1-D8 (core/ScenePages.hpp).
constexpr int kScenes = 32;
constexpr int kDivMax = 16;

/// Where a liane plays (core/LianeBus.hpp for FORET and ROSEE; the note link
/// of the synths for the others; CV = only its jacks).
// (corr flux F14, analyse finale G44) EPINE (a pad of its first row) and GRAINE
// (a slot) after CV, by core/LianeBus.hpp as FORET and ROSEE (the saved
// numbers of before do not move; the Target encoder turns past CV to them).
// (corr2 flux F7, X10, G32) POLLEN and SOURCE after GRAINE, by the note link
// of the synths as CANOPEE (their notes: the cloud, the source played).
enum Target { TG_OWN, TG_FORET, TG_RACINE, TG_CANOPEE, TG_ROSEE, TG_BRUME, TG_SPORE, TG_FRICHE, TG_CV, TG_EPINE, TG_GRAINE, TG_POLLEN, TG_SOURCE, TG_COUNT };
constexpr const char* kTargetNames[TG_COUNT] = {"OWN", "FORET", "RACINE", "CANOPEE", "ROSEE", "BRUME", "SPORE", "FRICHE", "CV", "EPINE", "GRAINE", "POLLEN", "SOURCE"};
constexpr const char* kTargetShort[TG_COUNT] = {"OWN", "FOR", "RAC", "CAN", "ROS", "BRU", "SPO", "FRI", "CV", "EPI", "GRA", "POL", "SRC"};
constexpr const char* kTargetSteps = "OWN|FORET|RACINE|CANOPEE|ROSEE|BRUME|SPORE|FRICHE|CV|EPINE|GRAINE|POLLEN|SOURCE";
/// The Push name of the machine a target plays (Instrument::pushName), nullptr = none.
constexpr const char* kTargetPush[TG_COUNT] = {nullptr, "FORET", "Racine", "Canopee", "Rosee", "Brume", "Spore", "Friche", nullptr, "Epine", "Graine", "Pollen", "Source"};
static_assert(TG_SOURCE == 12, "corr2 flux F7: the targets of before keep their saved numbers");
/// A target that takes a lane (FORET: a track, ROSEE: a voice; EPINE: a pad, GRAINE: a slot).
inline bool targetHasLane(int t) { return t == TG_FORET || t == TG_ROSEE || t == TG_EPINE || t == TG_GRAINE; }
/// A target played through the note link of a synth.
inline bool targetLinked(int t) {
	return t == TG_RACINE || t == TG_CANOPEE || t == TG_BRUME || t == TG_SPORE || t == TG_FRICHE || t == TG_POLLEN || t == TG_SOURCE;  // (corr2 flux F7)
}

/// How a step's number reads: a degree of Core's scale, a subharmonic 1/n
/// (the Subharmonicon), or the root (drums: the pitch does not matter).
// (lot 2512, circuits) MUSE: the eight steps are the eight sliders of ../seve/Muse.hpp
// (1-4 what makes the note, 5-8 what feeds its register); the bits are still the rhythm.
enum Mode { MD_SCALE, MD_SUB, MD_FIX, MD_MUSE, MD_COUNT };
constexpr const char* kModeSteps = "SCALE|SUB|FIX|MUSE";
/// The places of a slider a step's number -7..14 stands for.
constexpr uint8_t kMuseTap[22] = {0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16, 18, 21, 25, 30, 35, 38, 39};
inline int museTapOf(int n) { return kMuseTap[n < -7 ? 0 : (n > 14 ? 21 : n + 7)]; }
/// The number nearest to a place.
inline int museNumberOf(int tap) {
	int best = 0;
	for (int i = 1; i < 22; i++)
		if (std::abs(kMuseTap[i] - tap) < std::abs(kMuseTap[best] - tap))
			best = i;
	return best - 7;
}
/// The base pulse (RATE): ticks of Core (24 a quarter note).
enum Rate { RT_4, RT_8, RT_16, RT_32, RT_8T, RT_16T, RT_COUNT };
constexpr const char* kRateSteps = "1/4|1/8|1/16|1/32|1/8T|1/16T";
constexpr int kRateTicks[RT_COUNT] = {24, 12, 6, 3, 8, 4};
constexpr const char* kWaveSteps = "SQUARE|PWM|SAW";

enum LaneParam {
	LP_DIV, LP_SHIFT, LP_LEN, LP_DENS, LP_OCT, LP_MODE, LP_GATE, LP_VEL,
	LP_TARGET, LP_LANE, LP_BITS, LP_MUTE,
	LP_S1, LP_S8 = LP_S1 + kSteps - 1,
	LP_COUNT
};
constexpr int laneParam(int lane, int k) { return lane * LP_COUNT + k; }
/// Liane `l` aims at target `t` (what std::lround answers for a value never negative, without
/// its call: asked at every sample).
inline bool aimsAt(const float* v, int l, int t) {
	const float d = v[laneParam(l, LP_TARGET)] - static_cast<float>(t);
	return d >= -0.5f && d < 0.5f;
}
constexpr int stepParam(int lane, int s) { return lane * LP_COUNT + LP_S1 + s; }
constexpr int laneOf(int id) { return id >= 0 && id < kLanes * LP_COUNT ? id / LP_COUNT : -1; }
constexpr int laneKind(int id) { return id >= 0 && id < kLanes * LP_COUNT ? id % LP_COUNT : -1; }
constexpr int kStepMin = -7, kStepMax = 14;

enum Param {
	P_RATE = kLanes * LP_COUNT, P_RESET, P_CHAOS, P_TRANSPOSE,
	// the voice of its own (the Subharmonicon's): SOURCE
	P_WAVE, P_SUB1, P_SUB2, P_INTERVAL, P_SUBMIX, P_GLIDE,
	// FILTRE
	P_CUTOFF, P_RESO, P_FENV, P_FATK, P_FDEC,
	// AMPLI
	P_ATK, P_DEC, P_DRIVE, P_DTYPE, P_LEVEL,
	// FX: Core's buses
	P_SENDA, P_SENDB, P_SENDC, P_SENDD,
	// MOD: ENERGY and what it moves
	P_ENERGY, P_NRG_DENS, P_NRG_CHAOS,
	// (lot 0312) CUIVRE, VOIX 2/2: a layer of CS-80 brass (Brass.hpp), off by
	// default. In Rack these ids come after the MOD amounts (Liane.cpp).
	P_BRASS, P_BR_LEVEL, P_BR_BRILL, P_BR_SWELL, P_BR_ATTACK, P_BR_DETUNE, P_BR_CHORUS, P_BR_CHORD,
	// (lot 0612) ENVOIS PAR LIANE: each liane's dose of the machine's sends
	// A-D (P_LSEND + lane * 4 + bus), 100 % by default (the sends of before).
	// In Rack these ids come after CUIVRE's (Liane.cpp).
	P_LSEND,
	// (lot2012 filtres) The voice's filter MODEL (core/OwnFilter.hpp): SUBH = the
	// Subharmonicon's ladder of before, else a cell of FILTER+ at the same cutoff
	// and RESO. In Rack this id comes after ENVOIS PAR LIANE's (Liane.cpp).
	P_FMODEL = P_LSEND + kLanes * 4,
	// (lot2012 liane) RATE PAR LIANE: each liane's own base pulse (P_LRATE +
	// lane), 0 = MACH (the machine's RATE, as before), else 1/4 .. 1/16T. In
	// Rack these ids come after the filter's MODEL (Liane.cpp).
	P_LRATE,
	P_DUCK = P_LRATE + kLanes, P_DUCKREL,  // (corrlis) under the kick
	// (lot 2512, machines) LINK, a liane (P_LINK + lane): what it takes from the liane before
	// it; and what a GEN draws. In Rack these ids come after DUCK's (Liane.cpp).
	P_LINK, P_GENWHAT = P_LINK + kLanes,
	// (lot 27) The life of a note and of a line: SUSTAIN (where both envelopes of the OWN
	// voice fall while the step is held), VEL>VOL (the force in its level and its filter),
	// ACCENT (the beats over the steps between, on every target), PHRASE (the bars after
	// which the lines answer). In Rack these ids come after GENWHAT's (Liane.cpp).
	// TRIM: the level of the sound itself, in dB (a GEN of the sound sets it: Probe, Engine.hpp).
	P_SUSTAIN, P_VELVOL, P_ACCENT, P_PHRASE, P_TRIM,
	// (29/12) What the OWN voice lacked (core/SoundShape.hpp's words and texts): RELEASE of its volume
	// (0 = its decay, as before), the filter's own SUSTAIN (under 0 = the volume's, as before) and
	// RELEASE, the DRIVE before or after the filter, a FOLD. In Rack after TRIM.
	P_REL, P_FSUS, P_FREL, P_DPLACE, P_FOLD, P_FSYM, P_FLEVEL, P_FVEL, P_FPLACE, P_FTYPE,
	P_COUNT
};
/// The params of before CUIVRE: their Rack ids are their numbers.
constexpr int P_COUNT_V1 = P_BRASS;
/// (lot 0612) The params of before ENVOIS PAR LIANE (CUIVRE's end).
constexpr int P_COUNT_V2 = P_LSEND;
/// (lot2012 filtres) The params of before the filter's MODEL (ENVOIS PAR LIANE's end).
constexpr int P_COUNT_V3 = P_FMODEL;
/// (lot2012 liane) The params of before RATE PAR LIANE (the filter's MODEL's end).
constexpr int P_COUNT_V4 = P_LRATE;
/// ... and before DUCK (corrlis).
constexpr int P_COUNT_V5 = P_DUCK;
/// ... and before LINK (lot 2512, machines).
constexpr int P_COUNT_V6 = P_LINK;
/// ... and before SUSTAIN (lot 27).
constexpr int P_COUNT_V7 = P_SUSTAIN;
/// (29/12) What P_REL and the ones after it are in core/SoundShape.hpp.
constexpr int kShapeOf[P_COUNT - P_REL] = {core::shape::SH_REL,    core::shape::SH_FSUS, core::shape::SH_FREL,   core::shape::SH_DPLACE, core::shape::SH_FOLD,
                                           core::shape::SH_FSYM, core::shape::SH_FLEVEL, core::shape::SH_FVEL, core::shape::SH_FPLACE, core::shape::SH_FTYPE};
constexpr float kFilterSusSame = -0.05f;  // P_FSUS: at the bottom, the volume's Sustain
/// LINK: a liane hears the one before it (1 hears 4). Its hits: WITH = only when both
/// strike, GAPS = only when the other does not, BAR 1/2, 2/2, 4/4 = its bars of every two or
/// four. Its notes: TUNE = the other's tune at its own pace (a canon by prolation), MIRROR =
/// that tune upside down, ADD = its own numbers over the note the other stands on, PASS (lot 6, effets) = the note
/// the other held just before (a shift register: a note goes down from liane to liane, each
/// at its own pace). The other
/// counts even muted: a muted liane is a hidden clock.
enum Link { LN_FREE, LN_WITH, LN_GAPS, LN_BAR12, LN_BAR22, LN_BAR44, LN_TUNE, LN_MIRROR, LN_ADD, LN_PASS, LN_COUNT };
constexpr const char* kLinkSteps = "FREE|WITH|GAPS|BAR 1/2|BAR 2/2|BAR 4/4|TUNE|MIRROR|ADD|PASS";
inline int linkOf(const float* v, int lane) {
	const int k = static_cast<int>(std::lround(v[P_LINK + lane]));
	return k < 0 || k >= LN_COUNT ? static_cast<int>(LN_FREE) : k;
}
/// What GEN and MUTATE draw: the lines, the sound of the voice of its own, both.
enum GenWhat { GW_LINES, GW_SOUND, GW_ALL, GW_COUNT };
constexpr const char* kGenWhatSteps = "LINES|SOUND|ALL";
/// (lot 27) PHRASE's steps: OFF = the eight steps as written, turn after turn (as before).
enum PhraseLen { PH_OFF, PH_2, PH_4, PH_8, PH_COUNT };
constexpr const char* kPhraseSteps = "OFF|2 BARS|4 BARS|8 BARS";
inline int phraseBars(const float* v) {
	const int k = static_cast<int>(std::lround(v[P_PHRASE]));
	return k <= PH_OFF || k >= PH_COUNT ? 0 : 1 << k;
}
/// (lot2012 liane) RATE PAR LIANE's steps: MACH = the machine's RATE, then kRateSteps.
constexpr const char* kLaneRateSteps = "MACH|1/4|1/8|1/16|1/32|1/8T|1/16T";
/// (lot2012 liane) The RATE liane `lane` plays at (Rate), from the machine's and its own.
inline int laneRate(const float* v, int lane) {
	int own = static_cast<int>(std::lround(v[P_LRATE + lane]));
	int r = own > 0 ? own - 1 : static_cast<int>(std::lround(v[P_RATE]));
	return r < 0 ? 0 : (r >= RT_COUNT ? RT_COUNT - 1 : r);
}
/// (lot2012 filtres) MODEL's steps: the voice's own ladder first.
constexpr const char* kFilterModelSteps = "SUBH|" OWN_FILTER_TAIL;
/// (lot 0612) Liane `lane`'s dose of the machine's send `bus` (0..3 = A..D).
constexpr int laneSendParam(int lane, int bus) { return P_LSEND + lane * 4 + bus; }
/// (lot 0612) The liane of a dose of ENVOIS PAR LIANE (-1: another param).
constexpr int laneOfSend(int id) { return id >= P_LSEND && id < P_COUNT_V3 ? (id - P_LSEND) / 4 : -1; }
/// CUIVRE's chords on the degree the lianes give (Brass.hpp).
enum BrassChord { BC_FIFTH, BC_TRIAD, BC_SEVENTH, BC_SUS4, BC_COUNT };
constexpr const char* kBrassChordSteps = "5TH|TRIAD|7TH|SUS4";

/// How a value reads on the display.
enum Unit : uint8_t { U_PCT, U_SWITCH, U_INT, U_SEMI, U_BIP, U_STEP, U_BITS, U_DIV, U_SEC, U_DB };

struct ParamDef {
	char name[28];      // the Rack param's name
	char shortName[9];  // eight characters at most, over its encoder
	float min, max, def;
	Unit unit;
	const char* steps;  // U_SWITCH: the positions, '|' between them
};

/// The defaults of the four lianes: the dividers of a polyrhythm (eighths,
/// dotted eighths, quarters, a liane of 7) and their notes, every step off.
/// (02/12, the owner: "init et defaut doivent etre vides") A new LIANE, or one
/// initialized, is silent as every ultimate machine: a GEN, or a tap on a step,
/// makes it play (the old default lit 0xFF 0xB6 0xFF 0x55). A patch keeps its
/// own steps (Rack saves the values of the panel).
constexpr int kDefDiv[kLanes] = {2, 3, 4, 7};
constexpr int kDefOct[kLanes] = {-1, 0, -2, 0};
constexpr int kDefStep[kLanes][kSteps] = {
	{0, 0, 7, 0, 3, 0, 5, 7},
	{4, 2, 0, 9, 7, 4, 2, 11},
	{0, 0, -3, 0, 0, 4, 0, -2},
	{7, 9, 11, 14, 12, 9, 7, 4},
};
constexpr int kDefBits[kLanes] = {0, 0, 0, 0};

inline const ParamDef& param(int id) {
	struct Table {
		ParamDef d[P_COUNT];
		Table() {
			auto set = [this](int i, const char* name, const char* sh, float lo, float hi, float def, Unit u, const char* steps = nullptr) {
				ParamDef& p = d[i];
				std::snprintf(p.name, sizeof(p.name), "%s", name);
				std::snprintf(p.shortName, sizeof(p.shortName), "%s", sh);
				p.min = lo;
				p.max = hi;
				p.def = def;
				p.unit = u;
				p.steps = steps;
			};
			char n[28];
			for (int l = 0; l < kLanes; l++) {
				auto L = [&](int k, const char* name, const char* sh, float lo, float hi, float def, Unit u, const char* steps = nullptr) {
					std::snprintf(n, sizeof(n), "Liane %d %s", l + 1, name);
					set(laneParam(l, k), n, sh, lo, hi, def, u, steps);
				};
				L(LP_DIV, "division", "Div", 1.f, kDivMax, static_cast<float>(kDefDiv[l]), U_DIV);
				L(LP_SHIFT, "shift", "Shift", 0.f, kDivMax - 1, 0.f, U_INT);
				L(LP_LEN, "length", "Length", 1.f, kSteps, kSteps, U_INT);
				L(LP_DENS, "density", "Density", 0.f, 1.f, 1.f, U_PCT);
				L(LP_OCT, "octave", "Octave", -3.f, 3.f, static_cast<float>(kDefOct[l]), U_INT);
				L(LP_MODE, "mode", "Mode", 0.f, MD_COUNT - 1, MD_SCALE, U_SWITCH, kModeSteps);
				L(LP_GATE, "gate length", "Gate", 0.f, 1.f, 0.5f, U_PCT);
				L(LP_VEL, "velocity", "Velocity", 0.f, 1.f, 0.8f, U_PCT);
				L(LP_TARGET, "target", "Target", 0.f, TG_COUNT - 1, TG_OWN, U_SWITCH, kTargetSteps);
				L(LP_LANE, "track / voice", "Lane", 1.f, 8.f, static_cast<float>(l + 1), U_INT);
				L(LP_BITS, "steps on", "Bits", 0.f, 255.f, static_cast<float>(kDefBits[l]), U_BITS);
				L(LP_MUTE, "mute", "Mute", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON");
				for (int s = 0; s < kSteps; s++) {
					char sh[9];
					std::snprintf(n, sizeof(n), "Liane %d step %d", l + 1, s + 1);
					std::snprintf(sh, sizeof(sh), "Step %d", s + 1);
					set(stepParam(l, s), n, sh, kStepMin, kStepMax, static_cast<float>(kDefStep[l][s]), U_STEP);
				}
			}
			set(P_RATE, "Rate (the base pulse)", "Rate", 0.f, RT_COUNT - 1, RT_16, U_SWITCH, kRateSteps);
			set(P_RESET, "Reset (bars, 0 = free)", "Reset", 0.f, 16.f, 0.f, U_INT);
			set(P_CHAOS, "Chaos", "Chaos", 0.f, 1.f, 0.f, U_PCT);
			set(P_TRANSPOSE, "Transpose", "Transp", -12.f, 12.f, 0.f, U_SEMI);
			set(P_WAVE, "Wave", "Wave", 0.f, 2.f, 2.f, U_SWITCH, kWaveSteps);
			set(P_SUB1, "Sub 1 (divides the VCO)", "Sub 1", 1.f, 16.f, 2.f, U_DIV);
			set(P_SUB2, "Sub 2 (divides the VCO)", "Sub 2", 1.f, 16.f, 3.f, U_DIV);
			set(P_INTERVAL, "Interval of the second VCO", "Intrval", 0.f, 24.f, 7.f, U_SEMI);
			set(P_SUBMIX, "VCOs / subharmonics", "SubMix", 0.f, 1.f, 0.4f, U_PCT);
			set(P_GLIDE, "Glide", "Glide", 0.f, 1.f, 0.f, U_PCT);
			set(P_CUTOFF, "Cutoff", "Cutoff", 0.f, 1.f, 0.55f, U_PCT);
			set(P_RESO, "Resonance", "Reso", 0.f, 1.f, 0.25f, U_PCT);
			set(P_FENV, "Filter envelope", core::words::kEnvAmt, -1.f, 1.f, 0.45f, U_BIP);
			set(P_FATK, "Filter attack", "F.Atk", 0.f, 1.f, 0.02f, U_PCT);
			set(P_FDEC, "Filter decay", core::words::kFDecay, 0.f, 1.f, 0.35f, U_PCT);
			set(P_ATK, "Attack", "Attack", 0.f, 1.f, 0.01f, U_PCT);
			set(P_DEC, "Decay", "Decay", 0.f, 1.f, 0.4f, U_PCT);
			set(P_DRIVE, "Drive", "Drive", 0.f, 1.f, 0.f, U_PCT);
			set(P_DTYPE, "Drive type", "Type", 0.f, core::drive::kTypes - 1, 0.f, U_SWITCH, core::drive::kTypeSteps);
			set(P_LEVEL, "Master level", "Master", 0.f, 1.f, 0.7f, U_PCT);
			set(P_SENDA, "Send A (Core's bus A)", core::words::kReverb, 0.f, 1.f, 0.f, U_PCT);
			set(P_SENDB, "Send B (Core's bus B)", core::words::kEcho, 0.f, 1.f, 0.f, U_PCT);
			set(P_SENDC, "Send C (Core's bus C)", core::words::kGrains, 0.f, 1.f, 0.f, U_PCT);
			set(P_SENDD, "Send D (Core's bus D)", core::words::kShimmer, 0.f, 1.f, 0.f, U_PCT);
			set(P_ENERGY, "Energy (the strip)", "Energy", 0.f, 1.f, 0.5f, U_PCT);
			set(P_NRG_DENS, "Energy > density", "Nrg>Den", 0.f, 1.f, 0.8f, U_PCT);
			set(P_NRG_CHAOS, "Energy > chaos", "Nrg>Cha", 0.f, 1.f, 0.6f, U_PCT);
			set(P_BRASS, "Brass (CS-80 brass layer)", "Brass", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON");
			set(P_BR_LEVEL, "Brass level", "Level", 0.f, 1.f, 0.6f, U_PCT);
			set(P_BR_BRILL, "Brass brilliance", "Brill", 0.f, 1.f, 0.5f, U_PCT);
			set(P_BR_SWELL, "Brass swell (the pads' pressure)", "Swell", 0.f, 1.f, 0.7f, U_PCT);
			set(P_BR_ATTACK, "Brass attack", "Attack", 0.f, 1.f, 0.55f, U_PCT);
			set(P_BR_DETUNE, "Brass detune (channel II)", "Detune", 0.f, 1.f, 0.35f, U_PCT);
			set(P_BR_CHORUS, "Brass chorus", "Chorus", 0.f, 1.f, 0.4f, U_PCT);
			set(P_BR_CHORD, "Brass chord", "Chord", 0.f, BC_COUNT - 1, BC_TRIAD, U_SWITCH, kBrassChordSteps);
			for (int l = 0; l < kLanes; l++)  // (lot 0612) ENVOIS PAR LIANE
				for (int b = 0; b < 4; b++) {
					char sh[9];
					std::snprintf(n, sizeof(n), "Liane %d send %c (x machine)", l + 1, 'A' + b);
					std::snprintf(sh, sizeof(sh), "Send %c", 'A' + b);
					set(laneSendParam(l, b), n, sh, 0.f, 1.f, 1.f, U_PCT);
				}
			set(P_FMODEL, "Filter model (SUBH = the voice's own ladder)", "Model", 0.f, core::kOwnFilters - 1.f, 0.f, U_SWITCH, kFilterModelSteps);  // (lot2012 filtres)
			for (int l = 0; l < kLanes; l++) {  // (lot2012 liane) RATE PAR LIANE
				std::snprintf(n, sizeof(n), "Liane %d rate (MACH = RATE)", l + 1);
				set(P_LRATE + l, n, "L.Rate", 0.f, RT_COUNT, 0.f, U_SWITCH, kLaneRateSteps);
			}
			set(P_DUCK, "Duck under the kick: depth", "Depth", 0.f, 1.f, 0.f, U_PCT);
			set(P_DUCKREL, "Duck: release", "Release", 0.f, 1.f, core::kDuckUnderRelease, U_SEC);
			for (int l = 0; l < kLanes; l++) {  // (lot 2512, machines)
				std::snprintf(n, sizeof(n), "Liane %d link to liane %d", l + 1, l ? l : kLanes);
				set(P_LINK + l, n, "Link", 0.f, LN_COUNT - 1, LN_FREE, U_SWITCH, kLinkSteps);
			}
			set(P_GENWHAT, "GEN draws", "Target", 0.f, GW_COUNT - 1, GW_LINES, U_SWITCH, kGenWhatSteps);
			// (lot 27) their defaults are the machine of before; a new LIANE starts elsewhere (freshValues)
			set(P_SUSTAIN, "Sustain (a step held)", "Sustain", 0.f, 1.f, 1.f, U_PCT);
			set(P_VELVOL, "Vel>Vol (force > level)", "Vel>Vol", 0.f, 1.f, 0.f, U_PCT);
			set(P_ACCENT, "Accent of the beats", "Accent", 0.f, 1.f, 0.f, U_PCT);
			set(P_PHRASE, "Phrase (the lines answer)", "Phrase", 0.f, PH_COUNT - 1, PH_OFF, U_SWITCH, kPhraseSteps);
			set(P_TRIM, "Trim (the sound's level)", "Trim", -12.f, 12.f, 0.f, U_DB);
			// (29/12) at their defaults: the voice of before
			set(P_REL, "Release (0 = the decay)", "Release", 0.f, 1.f, 0.f, U_PCT);
			set(P_FSUS, "Filter sustain", "F.Sus", kFilterSusSame, 1.f, kFilterSusSame, U_PCT);
			set(P_FREL, "Filter release", "F.Rel", 0.f, 1.f, 0.f, U_PCT);
			set(P_DPLACE, "Drive: its place", "DrvPos", 0.f, 1.f, 1.f, U_SWITCH, core::shape::kPlaceSteps);
			set(P_FOLD, "Fold", "Fold", 0.f, 1.f, 0.f, U_PCT);
			set(P_FSYM, "Fold: symmetry", "Symm", -1.f, 1.f, 0.f, U_BIP);
			set(P_FLEVEL, "Fold follows the level", "FoldEnv", -1.f, 1.f, 0.f, U_BIP);
			set(P_FVEL, "Fold follows the force", "FoldVel", 0.f, 1.f, 0.f, U_PCT);
			set(P_FPLACE, "Fold: its place", "FoldPos", 0.f, 1.f, 1.f, U_SWITCH, core::shape::kPlaceSteps);
			set(P_FTYPE, "Fold: its type", "FoldTyp", 0.f, core::drive::FO_COUNT - 1, 0.f, U_SWITCH, core::drive::kFoldTypeSteps);
		}
	};
	static const Table t;
	return t.d[id < 0 ? 0 : (id >= P_COUNT ? P_COUNT - 1 : id)];
}

inline bool stepped(int id) {
	const ParamDef& d = param(id);
	return d.unit != U_PCT && d.unit != U_BIP && d.unit != U_SEC && d.unit != U_DB;  // (corrmod) DUCK Release went by whole steps: 0 or 1
}

inline float clampParam(int id, float v) {
	const ParamDef& d = param(id);
	if (!std::isfinite(v))
		v = d.def;
	if (stepped(id))
		v = std::round(v);
	return v < d.min ? d.min : (v > d.max ? d.max : v);
}

/// The key of a control (the patch's "live", MOD's targets, the editor).
inline void controlKey(int id, char* out, size_t size) {
	static const char* const lane[LP_COUNT] = {"DIV", "SHIFT", "LEN", "DENS", "OCT", "MODE", "GATE", "VEL", "TARGET", "LANE",
	                                           "BITS", "MUTE", "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8"};
	static const char* const glob[P_COUNT_V2 - P_RATE] = {"RATE", "RESET", "CHAOS", "TRANSPOSE", "WAVE", "SUB1", "SUB2", "INTERVAL", "SUBMIX",
	                                                   "GLIDE", "CUTOFF", "RESO", "FENV", "FATK", "FDEC", "ATK", "DEC", "DRIVE", "DTYPE",
	                                                   "LEVEL", "SENDA", "SENDB", "SENDC", "SENDD", "ENERGY", "NRG_DENS", "NRG_CHAOS",
	                                                   "BRASS", "BR_LEVEL", "BR_BRILL", "BR_SWELL", "BR_ATTACK", "BR_DETUNE", "BR_CHORUS", "BR_CHORD"};
	if (id >= 0 && id < P_RATE)
		std::snprintf(out, size, "%d_%s", laneOf(id) + 1, lane[laneKind(id)]);
	else if (id >= P_RATE && id < P_COUNT_V2)
		std::snprintf(out, size, "%s", glob[id - P_RATE]);
	else if (laneOfSend(id) >= 0)  // (lot 0612) "1_SENDA": the liane's own, as its other keys
		std::snprintf(out, size, "%d_SEND%c", laneOfSend(id) + 1, 'A' + (id - P_LSEND) % 4);
	else if (id == P_FMODEL)  // (lot2012 filtres)
		std::snprintf(out, size, "FMODEL");
	else if (id == P_DUCK || id == P_DUCKREL)  // (corrlis)
		std::snprintf(out, size, id == P_DUCK ? "DUCK" : "DUCKREL");
	else if (id >= P_LINK && id < P_GENWHAT)  // (lot 2512, machines)
		std::snprintf(out, size, "%d_LINK", id - P_LINK + 1);
	else if (id == P_GENWHAT)
		std::snprintf(out, size, "GENWHAT");
	else if (id >= P_SUSTAIN && id <= P_TRIM) {  // (lot 27)
		static const char* const late[5] = {"SUSTAIN", "VELVOL", "ACCENT", "PHRASE", "TRIM"};
		std::snprintf(out, size, "%s", late[id - P_SUSTAIN]);
	}
	else if (id >= P_REL && id < P_COUNT)  // (29/12)
		std::snprintf(out, size, "%s", core::shape::kDefs[kShapeOf[id - P_REL]].key);
	else if (id >= P_LRATE && id < P_DUCK)  // (lot2012 liane) "1_RATE": the liane's own
		std::snprintf(out, size, "%d_RATE", id - P_LRATE + 1);
	else if (size)
		out[0] = 0;
}

/// A degree of a scale (its semitones in ascending order) to semitones from its root.
inline int degreeSemis(const int* semis, int size, int degree) {
	if (size <= 0)
		return 0;
	int o = degree >= 0 ? degree / size : -((-degree + size - 1) / size);
	int k = degree - o * size;
	return semis[k] + 12 * o;
}

inline void valueText(int id, float v, char* out, size_t size) {
	const ParamDef& d = param(id);
	int n = static_cast<int>(std::lround(v));
	if (id == P_FSUS && v < 0.f) {  // (29/12)
		std::snprintf(out, size, "AS AMP");
		return;
	}
	if (id == P_REL || id == P_FREL) {
		if (v <= 0.f)
			std::snprintf(out, size, "DECAY");
		else
			core::shape::text(core::shape::SH_REL, v, out, size);
		return;
	}
	switch (d.unit) {
		case U_PCT: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_BIP: std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_DB: std::snprintf(out, size, "%+.1fdB", static_cast<double>(v)); break;
		case U_SEMI: std::snprintf(out, size, "%+dst", n); break;
		case U_SEC: std::snprintf(out, size, "%dms", static_cast<int>(std::lround(core::duckUnderSeconds(v) * 1000.f))); break;  // (corrlis)
		case U_DIV: std::snprintf(out, size, "/%d", n); break;
		case U_BITS: {
			char b[kSteps + 1];
			for (int s = 0; s < kSteps; s++)
				b[s] = (n >> s) & 1 ? 'x' : '.';
			b[kSteps] = 0;
			std::snprintf(out, size, "%s", b);
			break;
		}
		case U_STEP: {
			int l = laneOf(id);
			(void) l;
			std::snprintf(out, size, "%+d", n);
			break;
		}
		case U_SWITCH: {
			char buf[24];
			if (d.steps && core::deviceStepName(d.steps, n - static_cast<int>(d.min), buf, sizeof(buf)))
				std::snprintf(out, size, "%s", buf);
			else
				std::snprintf(out, size, "%d", n);
			break;
		}
		default: std::snprintf(out, size, "%d", n); break;
	}
}
/// A step's number as the liane's MODE reads it: "+3" (a degree), "1/4" (SUB), "root" (FIX).
inline void stepText(int mode, int v, char* out, size_t size) {
	if (mode == MD_SUB)
		std::snprintf(out, size, "1/%d", v < 0 ? 1 : (v + 1 > 16 ? 16 : v + 1));
	else if (mode == MD_FIX)
		std::snprintf(out, size, "root");
	else if (mode == MD_MUSE)
		std::snprintf(out, size, "%s", muse::kTapNames[museTapOf(v)]);
	else
		std::snprintf(out, size, "%+d", v);
}

struct Settings {
	float v[P_COUNT];
	Settings() { defaults(); }
	void defaults() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = param(i).def;
	}
	/// (lot 27) What a NEW LIANE (or one initialized) starts from, over the defaults (which are
	/// what a patch of before, that has none of these, keeps): the force is heard.
	void fresh() {
		defaults();
		v[P_VELVOL] = core::velvol::kFreshLead;
	}
	int step(int id) const { return static_cast<int>(std::lround(v[id])); }
	bool on(int id) const { return v[id] > 0.5f; }
	int lane(int l, int k) const { return step(laneParam(l, k)); }
	bool bit(int l, int s) const { return (lane(l, LP_BITS) >> s) & 1; }
};

// --- (lot 0612) the locks of the steps (p-locks, as RACINE's) ---------------------------------
/// A step held (rows 5-8) + an encoder = that step keeps its own value of
/// the control (PushLiane.hpp). The controls a step can lock: the machine's
/// sends (they follow the OWN voice's newest note), its liane's GATE and
/// VELOCITY (its hit, whatever it plays), and the OWN voice's filter and amp.
/// (lot 0712) Then the insert's (ENVOIS 2/3 INSERT, as RACINE's): its MIX
/// (encoder 2) and encoders 4-8, whatever the effect chosen, the value 0..1
/// over the range of the setting the effect has there (no param: -1).
enum LockKind { LK_SENDA, LK_SENDB, LK_SENDC, LK_SENDD, LK_GATE, LK_VEL, LK_CUTOFF, LK_RESO, LK_FENV, LK_DEC, LK_DRIVE,
	LK_INSMIX, LK_INS4, LK_INS5, LK_INS6, LK_INS7, LK_INS8, LK_COUNT };
/// The keys in the patch ("locks", "sceneLocks"): never renamed. (lot 0712)
/// The insert's are RACINE's ("INS_DOSE", "INS_MAIN4".."INS_MAIN8").
constexpr const char* kLockKeys[LK_COUNT] = {"SENDA", "SENDB", "SENDC", "SENDD", "GATE", "VEL", "CUTOFF", "RESO", "FENV", "DEC", "DRIVE",
                                             "INS_DOSE", "INS_MAIN4", "INS_MAIN5", "INS_MAIN6", "INS_MAIN7", "INS_MAIN8"};
/// (lot 0712) A lock of the insert (MIX or encoders 4-8): no param, 0..1.
constexpr bool lockIsInsert(int k) { return k >= LK_INSMIX && k < LK_COUNT; }
/// (lot 0712) The insert's lock of encoder 4-8 (`m` 0..4); m = -1: its MIX.
constexpr int insLockKind(int m) { return m < 0 ? LK_INSMIX : LK_INS4 + m; }
/// (lot 0712) The bits of the insert's locks in a step's mask.
constexpr uint32_t kInsLockMask = ((1u << LK_COUNT) - 1u) & ~((1u << LK_INSMIX) - 1u);
/// The param a lock of liane `lane` stands for.
inline int lockParam(int k, int lane) {
	static const int glob[LK_COUNT] = {P_SENDA, P_SENDB, P_SENDC, P_SENDD, -1, -1, P_CUTOFF, P_RESO, P_FENV, P_DEC, P_DRIVE, -1, -1, -1, -1, -1, -1};
	if (k == LK_GATE)
		return laneParam(lane, LP_GATE);
	if (k == LK_VEL)
		return laneParam(lane, LP_VEL);
	return k >= 0 && k < LK_COUNT ? glob[k] : -1;
}
/// The lock of param `id` on a step of liane `lane` (-1: not lockable there).
inline int lockKindOf(int id, int lane) {
	if (id < 0)
		return -1;
	for (int k = 0; k < LK_COUNT; k++)
		if (lockParam(k, lane) == id)
			return k;
	return -1;
}
/// (lot 0712) A lock's value kept in its range: the control's, 0..1 for the insert's.
inline float lockClamp(int k, int lane, float v) {
	if (lockIsInsert(k))
		return !(v > 0.f) ? 0.f : (v > 1.f ? 1.f : v);
	return clampParam(lockParam(k, lane), v);
}
/// The locks of the 32 steps (a plain struct: the Undo and the patterns copy it whole).
static_assert(LK_COUNT <= 32, "a step's mask is 32 bits");
struct StepLocks {
	uint32_t mask[kLanes][kSteps] = {};  // (lot 0712) 32 bits: the insert's locks after the 11 of before
	float val[kLanes][kSteps][LK_COUNT] = {};
	// (lot 0812F, glisse, G2) bit s: step s of liane l slides its locks to
	// the next step that plays (step held + Accent); saved as "SLIDE=1".
	uint8_t glide[kLanes] = {};
	bool glides(int l, int s) const { return (glide[l] >> s) & 1; }
	void setGlide(int l, int s, bool on) { glide[l] = static_cast<uint8_t>(on ? glide[l] | (1u << s) : glide[l] & ~(1u << s)); }
	bool has(int l, int s, int k) const { return (mask[l][s] >> k) & 1; }
	bool any(int l, int s) const { return mask[l][s] != 0; }
	bool any() const {
		for (int l = 0; l < kLanes; l++)
			for (int s = 0; s < kSteps; s++)
				if (mask[l][s])
					return true;
		return false;
	}
	/// The lock's value, or `otherwise`.
	static float play(int id, float base, float v) {
		return core::nativePlay(base, v, param(id).min, param(id).max);
	}
	float get(int l, int s, int k, float otherwise) const {
		if (!has(l, s, k)) return otherwise;
		return lockIsInsert(k) ? val[l][s][k] : play(lockParam(k, l), otherwise, val[l][s][k]);
	}
	void set(int l, int s, int k, float v) {
		mask[l][s] = mask[l][s] | (1u << k);
		val[l][s][k] = v;
	}
	void clear(int l, int s, int k) {
		mask[l][s] = mask[l][s] & ~(1u << k);
		val[l][s][k] = 0.f;
	}
	void clearAll() { *this = StepLocks(); }
	bool operator==(const StepLocks& o) const {
		for (int l = 0; l < kLanes; l++)
			if (glide[l] != o.glide[l])  // (lot 0812F)
				return false;
		for (int l = 0; l < kLanes; l++)
			for (int s = 0; s < kSteps; s++) {
				if (mask[l][s] != o.mask[l][s])
					return false;
				for (int k = 0; k < LK_COUNT; k++)
					if (has(l, s, k) && val[l][s][k] != o.val[l][s][k])
						return false;
			}
		return true;
	}
	bool operator!=(const StepLocks& o) const { return !(*this == o); }
};

/// What a GEN of a style lent (RATE, a SHIFT, POLY's SUB) over the hand's: the
/// next GEN of a style without its own gives the hand's back, unless the hand
/// turned it since. HI-TECH left 1/32 for every style after it. Each pattern has its own.
struct GenRateLoan {
	int hand = -1;   // the RATE before the loan (-1: no loan)
	int wrote = -1;  // the RATE the loan wrote
	int shift[kLanes] = {-1, -1, -1, -1}, shiftWrote[kLanes] = {-1, -1, -1, -1};  // the same for SHIFT
	bool sub[kLanes] = {};  // POLY turned this SCALE liane to SUB
	bool any() const {
		bool a = hand >= 0;
		for (int l = 0; l < kLanes; l++)
			a = a || shift[l] >= 0 || sub[l];
		return a;
	}
};

struct Scene {
	bool used = false;
	char name[9] = {};
	float v[P_COUNT] = {};
	StepLocks locks;  // (lot 0612) the pattern's locks ("sceneLocks" in the patch)
	GenRateLoan loan;  // what its GEN lent ("genLoan")
};

}  // namespace liane
