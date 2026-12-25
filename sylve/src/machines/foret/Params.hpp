#pragma once
// FORÊT — the table of the module's Rack params. Pure C++17.
//
// One block of thirteen params per track, in an order where consecutive ids
// make pages of eight: the first eight are what one turns most (TUNE, DECAY,
// CTRL 1, CTRL 2, the two first extra controls, LEVEL, PAN), the next five the
// rest of the sound (VOICE, the four further extra controls). Then the global
// ones. src/instruments/Foret.cpp configures exactly this table; the ids are in
// saved patches: a later step appends its params after P_COUNT (new blocks per
// track for the effects, the sample and modal layers, the sends), it never
// moves these. Step 2 appended a block of TF_COUNT per track (pitch envelope,
// filter, amp, drive and destroy, sends, duck, EQ, choke, retrig, LFO,
// pressure: TrackFx) and the machine's block (master bus, side chain:
// MachineParam); kParams counts them all.
#include "../../core/Words.hpp"  // (corr surface) the words of the display
#include "Library.hpp"

namespace foret {

constexpr int kTracks = 8;

enum TrackParam {
	TP_TUNE, TP_DECAY, TP_C1, TP_C2, TP_X1, TP_X2, TP_LEVEL, TP_PAN,
	TP_VOICE, TP_X3, TP_X4, TP_X5, TP_X6,
	TP_COUNT
};
constexpr int trackParam(int track, int k) { return track * TP_COUNT + k; }
constexpr int paramTrack(int id) { return id >= 0 && id < kTracks * TP_COUNT ? id / TP_COUNT : -1; }
constexpr int paramKind(int id) { return id >= 0 && id < kTracks * TP_COUNT ? id % TP_COUNT : -1; }

enum GlobalParam {
	P_MASTER = kTracks * TP_COUNT,  // the mix, unity at 0.8
	P_MORPH,                        // MORPH: bars over which a new scene takes over (0 = at once)
	P_ENERGY,                       // the touch strip: 0 calm .. 0.5 as written .. 1 peak (ghosts, FILL)
	P_RATE,                         // RATE: the clock of FORET against Core's (core/Rate.hpp), NORMAL = 4
	P_COUNT
};

/// The library control (0 TUNE, 1 DECAY, 2 CTRL 1, 3 CTRL 2, 4.. the extras)
/// of a track param, -1 for LEVEL, PAN and VOICE.
constexpr int libControl(int k) {
	return k <= TP_X2 ? k : k >= TP_X3 && k <= TP_X6 ? 6 + (k - TP_X3) : -1;
}
/// And back: the track param of library control `i`.
constexpr int controlParam(int i) { return i <= 5 ? i : TP_X3 + (i - 6); }

// --- step 2: the sound of a track after its voice ---------------------------------
// A block of TF_COUNT params per track, after P_COUNT (the ids above never
// move), in the order of the Device pages (the tabs of the charter): SOURCE
// (the voice's own controls, then a pitch envelope for every voice), FILTRE,
// AMPLI, FX, MOD. Then the machine's own (the master bus, the side chain).
// The defaults are the sound of step 1: a patch saved before them plays
// exactly as it did (no filter, the amp free, nothing sent, no LFO, the
// pressure on CTRL 1 at 0.4).
enum TrackFx {
	TF_PENV, TF_PTIME,                                                          // SOURCE: pitch envelope
	TF_FTYPE, TF_CUTOFF, TF_RESO, TF_FENV, TF_FATK, TF_FDEC, TF_VELF, TF_KEY,   // FILTRE
	TF_ATK, TF_HOLD, TF_DEC, TF_VELA, TF_DRIVE, TF_BITS, TF_CRUSH,              // AMPLI
	TF_ECHO, TF_VERB, TF_DUCK, TF_LOW, TF_HIGH, TF_CHOKE, TF_RETRIG, TF_RLEN,   // FX
	TF_LSPEED, TF_LSYNC, TF_LWAVE, TF_LDEST, TF_LDEPTH, TF_LFADE, TF_LMODE, TF_LPHASE,  // MOD: the LFO
	TF_PDEST, TF_PAMT,                                                          // MOD: the pressure
	TF_COUNT
};
/// The sound of a track: its thirteen params of step 1 (TrackParam), then
/// the step-2 block (TP_COUNT + TrackFx). A lock names one by this index.
constexpr int kSoundParams = TP_COUNT + TF_COUNT;
constexpr int soundFx(int k) { return TP_COUNT + k; }
/// A p-lock can hold any sound param of a track (by its index above).
constexpr int kLockParams = kSoundParams;

struct ParamDef {
	const char* key;    // the name in the patch (locks are saved by name)
	const char* name;   // for Rack's menu
	float min, max, def;
	bool stepped;
};

inline const ParamDef& trackParamDef(int k) {
	static const ParamDef table[TP_COUNT] = {
		{"tune", "TUNE", 0.f, 1.f, 0.5f, false},
		{"decay", "DECAY", 0.f, 1.f, 0.5f, false},
		{"ctrl1", "CTRL 1", 0.f, 1.f, 0.5f, false},
		{"ctrl2", "CTRL 2", 0.f, 1.f, 0.5f, false},
		{"x1", "EXTRA 1", 0.f, 1.f, 0.5f, false},
		{"x2", "EXTRA 2", 0.f, 1.f, 0.5f, false},
		{"level", "LEVEL", 0.f, 1.f, 0.8f, false},
		{"pan", "PAN", 0.f, 1.f, 0.5f, false},
		{"voice", "VOICE", 0.f, static_cast<float>(kAllVoices - 1), 0.f, true},  // (2026-11-04) up to SAMPLE; (ultime) then the Basimilus
		{"x3", "EXTRA 3", 0.f, 1.f, 0.5f, false},
		{"x4", "EXTRA 4", 0.f, 1.f, 0.5f, false},
		{"x5", "EXTRA 5", 0.f, 1.f, 0.5f, false},
		{"x6", "EXTRA 6", 0.f, 1.f, 0.5f, false},
	};
	return table[k < 0 ? 0 : (k >= TP_COUNT ? TP_COUNT - 1 : k)];
}
inline int trackParamByKey(const char* key) {
	if (!key)
		return -1;
	for (int k = 0; k < TP_COUNT; k++)
		if (!std::strcmp(trackParamDef(k).key, key))
			return k;
	return -1;
}

/// The name of a sound param for the voice a track plays: the library's own
/// label for a control ("" where the voice has no such control), and LEVEL,
/// PAN, VOICE.
inline const char* paramLabel(int k, int voice) {
	if (k == TP_LEVEL)
		return "LEVEL";
	if (k == TP_PAN)
		return "PAN";
	if (k == TP_VOICE)
		return "VOICE";
	int i = libControl(k);
	return i < 0 ? "" : infoOf(voiceInstrument(voice)).label[i];
}

// --- step 2: the ids, the table, the machine's block ----------------------------------
constexpr int kFxBase = P_COUNT;
/// The Rack param of step-2 control `k` (TrackFx) of `track`.
constexpr int fxParam(int track, int k) { return kFxBase + track * TF_COUNT + k; }

/// The machine's own step-2 params, after the eight blocks: the master bus
/// (the echo and the reverb that the tracks send to, the glue, the tape) and
/// the side chain (which track ducks the others, how fast it lets go).
enum MachineParam {
	M_ECHO_TIME = kFxBase + kTracks * TF_COUNT,  // in notes of FORET's time: 1/32 .. 1/2
	M_ECHO_FBK, M_ECHO_TONE, M_ECHO_LEVEL,
	M_VERB_SIZE, M_VERB_TONE, M_VERB_LEVEL,
	M_FX_DUCK,      // the side chain on the echo and reverb returns
	M_GLUE, M_TAPE,
	M_SC_TRACK,     // the track whose hits make the side chain (0 = track 1, the kick)
	M_SC_RELEASE,
	kParams         // the module's params in all
};
constexpr int kMachineFirst = M_ECHO_TIME;
constexpr int kMachineCount = kParams - kMachineFirst;

/// The Rack param of sound param `s` (an index of kSoundParams) of `track`.
constexpr int soundParam(int track, int s) { return s < TP_COUNT ? trackParam(track, s) : fxParam(track, s - TP_COUNT); }
/// The track of a Rack param that is a sound param, -1 otherwise.
constexpr int soundTrack(int id) {
	return id >= 0 && id < kTracks * TP_COUNT ? id / TP_COUNT
	     : id >= kFxBase && id < kMachineFirst ? (id - kFxBase) / TF_COUNT : -1;
}
/// The sound index of a Rack param that is a sound param, -1 otherwise.
constexpr int soundIndex(int id) {
	return id >= 0 && id < kTracks * TP_COUNT ? id % TP_COUNT
	     : id >= kFxBase && id < kMachineFirst ? TP_COUNT + (id - kFxBase) % TF_COUNT : -1;
}

/// How a step-2 value reads (as core::DeviceKind: the pages show it so).
enum FxShow : uint8_t { SHOW_PERCENT, SHOW_BIPOLAR, SHOW_SWITCH };

struct FxDef {
	ParamDef d;
	const char* label;  // on the Push, eight characters at most
	uint8_t show;
	const char* steps;  // SHOW_SWITCH: the positions, '|' between them
};

// Saved by number: new kinds at the end (2026-11-02: NOTCH .. VOWEL, Fx.hpp;
// lot2012 restes: JUPITER .. BELGRAD, RACINE's bodies through core::OwnFilter).
constexpr const char* kFilterSteps = "OFF|LP 12|HP 12|BP|LP 24|HP 24|MS-20|SEM|NOTCH|LADDER|303|POLIVOKS|WASP|COMB|VOWEL"
                                     "|JUPITER|PROPHET|POLYSIX|ODYSSEY|LOPASS G|FORMANT|BANDPASS|BELGRAD"
                                     "|SCREAM|SYNTHI|MORPH|COMB-";  // (corrfiltres)
enum FilterKind {
	FK_OFF, FK_LP, FK_HP, FK_BP, FK_LP24, FK_HP24, FK_MS20, FK_SEM,
	FK_NOTCH, FK_LADDER, FK_DIODE, FK_POLIVOKS, FK_WASP, FK_COMB, FK_VOWEL,
	FK_JUPITER, FK_PROPHET, FK_POLYSIX, FK_ODYSSEY, FK_LPG, FK_FORMANT, FK_BANDPASS, FK_BELGRAD,
	FK_SCREAM, FK_SYNTHI, FK_MORPH, FK_COMBM,  // (corrfiltres)
	kFilterKinds
};
/// The kinds of before lot2012 restes: a MOD on the type keeps their span (core::modOldSpan).
constexpr int kFilterKindsOld = FK_VOWEL + 1;
/// A kind past VOWEL: one of RACINE's bodies (FILTER+'s cell, core::OwnFilter).
constexpr bool filterIsBody(int k) { return k >= FK_JUPITER && k <= FK_MORPH; }
constexpr const char* kChokeSteps = "AUTO|OFF|1|2|3|4";
enum ChokeKind { CHOKE_AUTO, CHOKE_OFF, CHOKE_GROUP1 };
constexpr const char* kRetrigSteps = "OFF|1/32|1/16T|1/16|1/8T|1/8|1/4";
constexpr int kRetrigTicks[7] = {0, 3, 4, 6, 8, 12, 24};
constexpr const char* kSyncSteps = "FREE|1/16|1/8|1/4|1/2|1 BAR|2 BARS|4 BARS";
constexpr int kSyncTicks[8] = {0, 6, 12, 24, 48, 96, 192, 384};
constexpr const char* kWaveSteps = "SINE|TRI|SAW|RAMP|SQUARE|S&H|SMOOTH";
enum LfoWave { LW_SINE, LW_TRI, LW_SAW, LW_RAMP, LW_SQUARE, LW_SH, LW_SMOOTH, kLfoWaves };
constexpr const char* kDestSteps = "TUNE|DECAY|CTRL 1|CTRL 2|CUTOFF|RESO|DRIVE|PAN|LEVEL|ECHO|REVERB";
enum LfoDest { LD_TUNE, LD_DECAY, LD_C1, LD_C2, LD_CUTOFF, LD_RESO, LD_DRIVE, LD_PAN, LD_LEVEL, LD_ECHO, LD_VERB, kLfoDests };
constexpr const char* kModeSteps = "FREE|TRIG|HOLD|ONE|HALF";
enum LfoMode { LM_FREE, LM_TRIG, LM_HOLD, LM_ONE, LM_HALF, kLfoModes };
constexpr const char* kPressSteps = "CTRL 1|CUTOFF|DECAY|TUNE|DRIVE";
enum PressDest { PD_C1, PD_CUTOFF, PD_DECAY, PD_TUNE, PD_DRIVE, kPressDests };
constexpr const char* kEchoSteps = "1/32|1/16|1/16D|1/8T|1/8|1/8D|1/4|1/4D|1/2";
constexpr int kEchoTicks[9] = {3, 6, 9, 8, 12, 18, 24, 36, 48};
constexpr const char* kScSteps = "TRACK 1|TRACK 2|TRACK 3|TRACK 4|TRACK 5|TRACK 6|TRACK 7|TRACK 8";  // (corr surface, B4) the duck's source in a word, as KICK / AUTO elsewhere (was "1")

inline const FxDef& fxDef(int k) {
	static const FxDef table[TF_COUNT] = {
		{{"penv", "P.ENV (pitch envelope)", 0.f, 1.f, 0.5f, false}, "P.Env", SHOW_BIPOLAR, nullptr},
		{{"ptime", "P.TIME", 0.f, 1.f, 0.3f, false}, "P.Time", SHOW_PERCENT, nullptr},
		{{"ftype", "FILTRE", 0.f, kFilterKinds - 1.f, 0.f, true}, "Filter", SHOW_SWITCH, kFilterSteps},
		{{"cutoff", "CUTOFF", 0.f, 1.f, 1.f, false}, "Cutoff", SHOW_PERCENT, nullptr},
		{{"reso", "RESO", 0.f, 1.f, 0.f, false}, "Reso", SHOW_PERCENT, nullptr},
		{{"fenv", "F.ENV (filter envelope)", 0.f, 1.f, 0.5f, false}, core::words::kEnvAmt, SHOW_BIPOLAR, nullptr},
		{{"fatk", "F.ATTACK", 0.f, 1.f, 0.f, false}, "F.Atk", SHOW_PERCENT, nullptr},
		{{"fdec", "F.DECAY", 0.f, 1.f, 0.4f, false}, core::words::kFDecay, SHOW_PERCENT, nullptr},
		{{"velf", "VEL > CUTOFF", 0.f, 1.f, 0.f, false}, "Vel>F", SHOW_PERCENT, nullptr},
		{{"key", "KEY (the cutoff follows TUNE)", 0.f, 1.f, 0.f, false}, "Key", SHOW_PERCENT, nullptr},
		{{"atk", "ATTACK", 0.f, 1.f, 0.f, false}, "Attack", SHOW_PERCENT, nullptr},
		{{"hold", "HOLD (100 % = the voice rings freely)", 0.f, 1.f, 1.f, false}, "Hold", SHOW_PERCENT, nullptr},
		{{"dec", "DECAY (ampli)", 0.f, 1.f, 0.5f, false}, "Decay", SHOW_PERCENT, nullptr},
		{{"vela", "VEL > LEVEL", 0.f, 1.f, 0.f, false}, "Vel>Amp", SHOW_PERCENT, nullptr},
		{{"drive", "DRIVE", 0.f, 1.f, 0.f, false}, "Drive", SHOW_PERCENT, nullptr},
		{{"bits", "BITS (destroy)", 0.f, 1.f, 0.f, false}, "Bits", SHOW_PERCENT, nullptr},
		{{"crush", "CRUSH (sample rate)", 0.f, 1.f, 0.f, false}, "Crush", SHOW_PERCENT, nullptr},
		// (dekel vue) FORET's own echo and reverb (MACHINE 2/6), not Core's: "Own".
		{{"echo", "ECHO SEND (FORET)", 0.f, 1.f, 0.f, false}, core::words::kOwnEcho, SHOW_PERCENT, nullptr},
		{{"verb", "REVERB SEND (FORET)", 0.f, 1.f, 0.f, false}, "Own Rvb", SHOW_PERCENT, nullptr},
		{{"duck", "DUCK (kick side-chain)", 0.f, 1.f, 0.f, false}, "Duck", SHOW_PERCENT, nullptr},
		{{"low", "EQ GRAVE", 0.f, 1.f, 0.5f, false}, "Low", SHOW_BIPOLAR, nullptr},
		{{"high", "EQ AIGU", 0.f, 1.f, 0.5f, false}, "High", SHOW_BIPOLAR, nullptr},
		{{"choke", "GROUPE DE CHOKE", 0.f, 5.f, 0.f, true}, "Choke", SHOW_SWITCH, kChokeSteps},
		{{"retrig", "RETRIG", 0.f, 6.f, 0.f, true}, "Retrig", SHOW_SWITCH, kRetrigSteps},
		{{"rlen", "RETRIG LENGTH", 0.f, 1.f, 0.25f, false}, "R.Len", SHOW_PERCENT, nullptr},
		{{"lspeed", "LFO SPEED", 0.f, 1.f, 0.5f, false}, core::words::kLfoRate, SHOW_PERCENT, nullptr},
		{{"lsync", "LFO SYNC", 0.f, 7.f, 0.f, true}, "Sync", SHOW_SWITCH, kSyncSteps},
		{{"lwave", "LFO WAVE", 0.f, kLfoWaves - 1.f, 0.f, true}, "Wave", SHOW_SWITCH, kWaveSteps},
		{{"ldest", "LFO DEST", 0.f, kLfoDests - 1.f, static_cast<float>(LD_CUTOFF), true}, "Dest", SHOW_SWITCH, kDestSteps},
		{{"ldepth", "LFO DEPTH", 0.f, 1.f, 0.5f, false}, "Depth", SHOW_BIPOLAR, nullptr},
		{{"lfade", "LFO FADE (- = in, + = out)", 0.f, 1.f, 0.5f, false}, "Fade", SHOW_BIPOLAR, nullptr},
		{{"lmode", "LFO MODE", 0.f, kLfoModes - 1.f, 0.f, true}, "Mode", SHOW_SWITCH, kModeSteps},
		{{"lphase", "LFO PHASE", 0.f, 1.f, 0.f, false}, "Phase", SHOW_PERCENT, nullptr},
		{{"pdest", "PRESSION >", 0.f, kPressDests - 1.f, 0.f, true}, core::words::kPressTo, SHOW_SWITCH, kPressSteps},
		{{"pamt", "PRESSION, PROFONDEUR", 0.f, 1.f, 0.4f, false}, core::words::kPress, SHOW_PERCENT, nullptr},
	};
	return table[k < 0 ? 0 : (k >= TF_COUNT ? TF_COUNT - 1 : k)];
}

inline const FxDef& machineDef(int id) {
	static const FxDef table[kMachineCount] = {
		{{"etime", "ECHO TIME", 0.f, 8.f, 5.f, true}, core::words::kEchoTim, SHOW_SWITCH, kEchoSteps},
		{{"efbk", "ECHO FEEDBACK", 0.f, 1.f, 0.4f, false}, core::words::kEchoFbk, SHOW_PERCENT, nullptr},
		{{"etone", "ECHO TONE", 0.f, 1.f, 0.5f, false}, "E.Tone", SHOW_BIPOLAR, nullptr},
		{{"elevel", "ECHO RETURN", 0.f, 1.f, 0.8f, false}, core::words::kEchoRet, SHOW_PERCENT, nullptr},
		{{"vsize", "REVERB SIZE", 0.f, 1.f, 0.5f, false}, "R.Size", SHOW_PERCENT, nullptr},
		{{"vtone", "REVERB TONE", 0.f, 1.f, 0.5f, false}, "R.Tone", SHOW_BIPOLAR, nullptr},
		{{"vlevel", "REVERB RETURN", 0.f, 1.f, 0.8f, false}, core::words::kRvbRet, SHOW_PERCENT, nullptr},
		{{"fxduck", "DUCK OF THE RETURNS", 0.f, 1.f, 0.f, false}, "FX Duck", SHOW_PERCENT, nullptr},
		{{"glue", "GLUE (bus compressor)", 0.f, 1.f, 0.f, false}, "Glue", SHOW_PERCENT, nullptr},
		{{"tape", "TAPE (bus saturation)", 0.f, 1.f, 0.f, false}, "Tape", SHOW_PERCENT, nullptr},
		{{"sctrack", "SIDE-CHAIN: SOURCE TRACK", 0.f, 7.f, 0.f, true}, "SC Trk", SHOW_SWITCH, kScSteps},
		{{"screl", "SIDE-CHAIN : RELACHE", 0.f, 1.f, 0.4f, false}, "SC Rel", SHOW_PERCENT, nullptr},
	};
	int i = id - kMachineFirst;
	return table[i < 0 ? 0 : (i >= kMachineCount ? kMachineCount - 1 : i)];
}

/// The definition of sound param `s` (kSoundParams), for locks and the encoders.
inline const ParamDef& soundParamDef(int s) { return s < TP_COUNT ? trackParamDef(s) : fxDef(s - TP_COUNT).d; }
/// A sound param by the key it is saved with, -1 if none.
inline int soundParamByKey(const char* key) {
	int k = trackParamByKey(key);
	if (k >= 0 || !key)
		return k;
	for (int i = 0; i < TF_COUNT; i++)
		if (!std::strcmp(fxDef(i).d.key, key))
			return TP_COUNT + i;
	return -1;
}
// --- (ultime, 2026-11-13) the locks of a step beyond the sound params ----------------
// A step can also lock its track's SEND A and SEND B to Core (Dynamics.hpp,
// no Rack params: the dub throw on one step) and the track's insert: its
// dose (MIX) and its five main settings (encoders 4-8 of TRK INSERT, the
// effect's own: core::InsertSpec::main). Their ids come after the sound
// params (kLockParams stays the size of an alternate sound, which carries
// none of them); saved by key ("senda", "insdose", "ins4" .. "ins8"): a
// step of before has none, a patch of before reads as it did.
// (lot 0812D, verrous, G3) Then SLOT B of the insert the same: its dose (MIX
// of B) and its five main settings ("insbdose", "insb4" .. "insb8").
enum LockExtra { LK_SENDA = kSoundParams, LK_SENDB, LK_INSDOSE, LK_INS4, LK_INS8 = LK_INS4 + 4,
	LK_INSBDOSE, LK_INSB4, LK_INSB8 = LK_INSB4 + 4,
	LK_DTYPE,  // (lot 1512, verrous) the TYPE of the track's DRIVE (core::drive::Type, "dtype"): a switch, it never slides
	kLockIds };
static_assert(kLockIds <= 64, "a hit keeps its locks in a 64-bit mask");
inline bool isInsertLock(int k) { return (k >= LK_INSDOSE && k <= LK_INS8) || (k >= LK_INSBDOSE && k <= LK_INSB8); }
inline bool isInsertLockB(int k) { return k >= LK_INSBDOSE && k <= LK_INSB8; }
/// The definition of lock `k`: a sound param's, or one of the extras (0..1).
inline const ParamDef& lockParamDef(int k) {
	// (dekel vue) SEND A / SEND B named after where they go: Core's REVERB and ECHO (keys unchanged).
	static const ParamDef extra[kLockIds - kSoundParams] = {
		{"senda", "REVERB", 0.f, 1.f, 0.f, false}, {"sendb", "ECHO", 0.f, 1.f, 0.f, false}, {"insdose", "INS DOSE", 0.f, 1.f, 1.f, false},
		{"ins4", "INS 4", 0.f, 1.f, 0.5f, false},  {"ins5", "INS 5", 0.f, 1.f, 0.5f, false},  {"ins6", "INS 6", 0.f, 1.f, 0.5f, false},
		{"ins7", "INS 7", 0.f, 1.f, 0.5f, false},  {"ins8", "INS 8", 0.f, 1.f, 0.5f, false},
		{"insbdose", "B DOSE", 0.f, 1.f, 1.f, false}, {"insb4", "B INS 4", 0.f, 1.f, 0.5f, false}, {"insb5", "B INS 5", 0.f, 1.f, 0.5f, false},
		{"insb6", "B INS 6", 0.f, 1.f, 0.5f, false},  {"insb7", "B INS 7", 0.f, 1.f, 0.5f, false}, {"insb8", "B INS 8", 0.f, 1.f, 0.5f, false},
		{"dtype", "DRV TYPE", 0.f, 8.f, 0.f, true},  // (lot 1512, verrous) core::drive::kTypes - 1 (Fx.hpp checks it)
	};
	return k >= kSoundParams && k < kLockIds ? extra[k - kSoundParams] : soundParamDef(k);
}
/// A lock by its key (a sound param's or an extra's), -1 if none.
inline int lockParamByKey(const char* key) {
	int k = soundParamByKey(key);
	if (k >= 0 || !key)
		return k;
	for (int i = kSoundParams; i < kLockIds; i++)
		if (!std::strcmp(lockParamDef(i).key, key))
			return i;
	return -1;
}

// --- (2026-11-05, son) the detail of the echo and the reverb of the bus --------------
// MACHINE 6/6 ECHO+RVB (the surface's page, no Rack param: the ids of the
// params and of the MOD amounts do not move). Knobs 0..1, read by the laws
// of spacefx (src/machines/SpaceDetail.hpp), the same names and order on
// every machine: the echo's, then the reverb's. At their rest (kSpaceRest)
// the bus sounds as before: an old patch, a kit, the bank leave them there.
enum SpaceDetailCtl { SD_HICUT, SD_LOCUT, SD_PING, SD_PRE, SD_DAMP, kSpaceDetails };
constexpr float kSpaceRest[kSpaceDetails] = {0.646241f, 0.f, 0.f, 0.f, 0.580482f};  // 6 kHz, off, 0, 0 ms, 5 kHz
constexpr const char* kSpaceNames[kSpaceDetails] = {"Ec HiCut", "EcLoCut", "Ec Ping", "Rv Pre", "Rv Damp"};
constexpr const char* kSpaceKeys[kSpaceDetails] = {"hicut", "locut", "ping", "pre", "damp"};

/// The default of every Rack param (the module's configParam, the kits' start).
inline float paramDefault(int id) {
	if (id < 0 || id >= kParams)
		return 0.f;
	if (id >= kMachineFirst)
		return machineDef(id).d.def;
	int s = soundIndex(id);
	if (s >= 0)
		return soundParamDef(s).def;
	switch (id) {
		case P_MASTER: return 0.8f;
		case P_ENERGY: return 0.5f;
		case P_RATE: return 4.f;  // core::RATE_NORMAL
		default: return 0.f;
	}
}
/// The name of a sound param on the Push: the voice's own for a control
/// (paramLabel), the step-2 label otherwise.
inline const char* soundLabel(int s, int voice) { return s < TP_COUNT ? paramLabel(s, voice) : fxDef(s - TP_COUNT).label; }

/// LEVEL as a gain: a fader law, unity at 0.8, +3.9 dB at the top.
inline float levelGain(float level) {
	float g = level / 0.8f;
	return g * g;
}

constexpr int kMorphBarsMax = 16;
/// ENERGY above this: the FILL conditions are true.
constexpr float kFillEnergy = 0.9f;

/// Volts of the library's full scale (+/-1 at full velocity) on a track output.
constexpr float kTrackVolts = 5.f;

}  // namespace foret
