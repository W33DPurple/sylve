#pragma once
// ROSÉE: the table of its parameters. Pure C++17, no Rack header.
//
// Every control of the eight voices and of the shared space is a Rack param of
// the module (src/instruments/Rosee.cpp), with the ids of this table: voice v,
// control c is v * VP_COUNT + c; the global controls follow the eight voices.
// The order of a voice's controls is that of its pages of eight: the first
// eight are the encoders of the Push (MAIN), the others are the Device pages
// (core/Device.hpp) SOURCE, GATE, BODY, AIR, the four brains and MIX.
// Ids are saved in patches: add at the end of a group only, never move.
#include "../../core/Words.hpp"  // (corr surface) the words of the display
#include "../../core/VoiceBus.hpp"
#include "../../core/OwnFilter.hpp"  // (lot2012 filtres3) the voice's filter MODEL
#include "../../core/SoundShape.hpp"  // (29/12) the envelopes, the drive and the fold a voice had not

#include "../../core/Families.hpp"  // (2026-12-24, familles)

#include <cstdint>
#include <cstring>

namespace rosee {

constexpr int kVoices = 8;
constexpr int kStagesMax = 32;  // 16 before 2026-10-25 (the patches of then load: PushRosee.hpp, load())
constexpr int kStageLocks = 8;  // locks a stage holds (the charter: eight a step)

enum Brain : uint8_t { B_STEPS, B_UNCERT, B_RAIN, B_FIREFLY,
                       B_CELLS, B_PARROT,  // (lot 2512, machines) saved by number: at the end
                       B_COUNT };
constexpr const char* kBrainNames[B_COUNT] = {"STEPS", "UNCERT", "RAIN", "FIREFLY", "CELLS", "PARROT"};
constexpr const char* kBrainCodes[B_COUNT] = {"St", "Un", "Rn", "Fy", "Ce", "Pa"};

enum LpgMode : uint8_t { LPG_BLOP, LPG_PLUCK, LPG_OPEN, LPG_COUNT };
enum BodyType : uint8_t { BODY_WOOD, BODY_METAL, BODY_GLASS, BODY_SKIN, BODY_WATER, BODY_STRING, BODY_COUNT };
enum ModDest : uint8_t { MOD_FM, MOD_TIMBRE, MOD_AM, MOD_FM_TIMBRE, MOD_COUNT };
enum StepDir : uint8_t { DIR_FWD, DIR_BACK, DIR_PING, DIR_RANDOM, DIR_COUNT };
enum PitchSource : uint8_t { SRC_STORED, SRC_FLUCT, SRC_DRIFT, SRC_BITS, SRC_COUNT };

/// How a control reads (the kinds of core::Device, repeated here so that this
/// table needs nothing else).
enum Kind : uint8_t { K_DIAL, K_BIPOLAR, K_PERCENT, K_SWITCH, K_NUMBER };

struct ParamDef {
	const char* name;   // <= 8 characters: the display and the Device pages
	const char* label;  // the Rack tooltip
	float min, max, def;
	uint8_t kind;
	const char* steps;  // K_SWITCH: "A|B|C" from the lowest value
};

enum VoiceParam {
	// MAIN: the eight encoders of the selected voice.
	V_DENSITY, V_OCTAVE, V_TIMBRE, V_DECAY, V_BODY, V_DROP, V_GRID, V_SPACE,
	// SOURCE: the complex oscillator (the Buchla 259 replica).
	V_OSC, V_TUNE, V_RATIO, V_INDEX, V_MODDEST, V_MODSHAPE, V_SYMMETRY, V_ORDER,
	// GATE: the low pass gate (the 292 replica) and its function (the 281).
	V_LPG, V_STRIKE, V_ATTACK, V_VELO, V_HOLD, V_TAILS, V_DRIVE,
	// BODY: the physical resonator (the Plonk replica).
	V_BTYPE, V_BDECAY, V_BPOS, V_BTONE, V_BINHARM, V_BHARD, V_BNOISE, V_BTUNE,
	// AIR: the drop, the noise, the grains.
	V_RISE, V_DSIZE, V_NOISE, V_NTONE, V_NDECAY, V_GRAINS, V_GRATE, V_GSIZE,
	// STEPS brain.
	V_SLEN, V_SRATE, V_SDIR, V_SGATE, V_STRANS, V_SSPREAD,
	// UNCERTAINTY brain.
	V_UMUTATE, V_UBITS, V_USRC, V_URANGE, V_UFLUCT, V_URATE,
	// RAIN brain.
	V_RRATE, V_RGRAV, V_RBOUNCE, V_RLEAVES, V_RSPLASH, V_RSPREAD,
	// FIREFLIES brain.
	V_FRATE, V_FCOUPLE, V_FDETUNE, V_FCOUNT, V_FSTARTLE,
	// MIX.
	V_LEVEL, V_PAN, V_ECHO, V_BRAIN,
	VP_COUNT
};

/// (lot 2512, machines) CELLS and PARROT play with the controls the other brains leave asleep
/// (a voice has one brain): no new id in the patches, but names of their own (brainDef()).
constexpr ParamDef kCellsDefs[5] = {
	{"Rate", "Cells: cells per second in free time", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Width", "Cells: how many cells in a line (a generation lasts as many units)", 2.f, 16.f, 8.f, K_NUMBER, nullptr},
	{"Rule", "Cells: the rule that makes the next line (30 wild, 54 braids, 110 gliders, 150 lace)", 0.f, 3.f, 0.f, K_SWITCH, "R30|R54|R110|R150"},
	{"Range", "Cells: range (degrees)", 1.f, 14.f, 7.f, K_NUMBER, nullptr},
	{"Flip", "Cells: chance a cell flips when a line is born", 0.f, 1.f, 0.2f, K_PERCENT, nullptr},
};
constexpr ParamDef kParrotDefs[6] = {
	{"Listen", "Parrot: whom it repeats (the voice on its left, on its right, all, the hand)", 0.f, 3.f, 0.f, K_SWITCH, "LEFT|RIGHT|ALL|HAND"},
	{"Delay", "Parrot: how long it waits (units: sixteenths on the grid)", 2.f, 16.f, 8.f, K_NUMBER, nullptr},
	{"Transp", "Parrot: transpose (degrees)", -7.f, 7.f, 0.f, K_NUMBER, nullptr},
	{"Times", "Parrot: how many times it says it", 1.f, 3.f, 2.f, K_NUMBER, nullptr},
	{"Vary", "Parrot: chance of a neighbouring note", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Rate", "Parrot: units per second in free time", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
};
constexpr ParamDef kVoiceParams[VP_COUNT] = {
	{"Density", "Density: how much the brain plays", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Octave", "Octave", -3.f, 3.f, 0.f, K_NUMBER, nullptr},
	{"Timbre", "Timbre: the wavefolder of the complex oscillator", 0.f, 1.f, 0.25f, K_PERCENT, nullptr},
	{"Decay", "Decay of the low pass gate", 0.f, 1.f, 0.4f, K_PERCENT, nullptr},
	{"Body", "Body: level of the physical resonator", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Drop", "Drop: level of the water drop", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Grid", "Grid: free time (0) to locked on Core's 1/16 (100 %)", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Space", "Space: send to the reverb", 0.f, 1.f, 0.3f, K_PERCENT, nullptr},

	{"Osc", "Level of the complex oscillator", 0.f, 1.f, 0.8f, K_PERCENT, nullptr},
	{"Tune", "Tune (degrees of the key: it stays in the key)", -7.f, 7.f, 0.f, K_NUMBER, nullptr},
	{"ModRat", "Modulation oscillator: ratio to the note (1/4 to 8)", 0.f, 1.f, 0.6f, K_DIAL, nullptr},
	{"ModIndx", "Modulation index", 0.f, 1.f, 0.15f, K_PERCENT, nullptr},
	{"ModDest", "What the modulation oscillator moves", 0.f, 3.f, 0.f, K_SWITCH, "FM|TIMBRE|AM|FM+TIMB"},
	{"ModShape", "Shape of the modulation oscillator", 0.f, 2.f, 2.f, K_SWITCH, "SAW|SQUARE|TRI"},
	{"Symmtry", "Symmetry (even to odd)", 0.f, 1.f, 1.f, K_PERCENT, nullptr},
	{"Order", "Order (low to high)", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},

	{"LPG Mode", "Low pass gate: blop (vactrol ping), pluck, open", 0.f, 2.f, 0.f, K_SWITCH, "BLOP|PLUCK|OPEN"},
	{"Strike", "How far a strike opens the gate", 0.f, 1.f, 0.8f, K_PERCENT, nullptr},
	{"Attack", "Attack of the gate's function", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Velocity", "Velocity sensitivity", 0.f, 1.f, 0.7f, K_PERCENT, nullptr},
	{"Hold", "Open mode: how long the gate stays open", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Tails", "Tails: how many strikes ring on under the new one", 0.f, 3.f, 2.f, K_NUMBER, nullptr},
	{"Drive", "Level into the gate", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},

	{"BodyType", "Body: wood, metal, glass, skin, water, string", 0.f, 5.f, 0.f, K_SWITCH, "WOOD|METAL|GLASS|SKIN|WATER|STRING"},
	{"B Decay", "Body decay", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"B Pos", "Body: where it is struck", 0.f, 1.f, 0.25f, K_PERCENT, nullptr},
	{"B Tone", "Body tone (dark to bright partials)", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"B Inharm", "Body inharmonicity", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"B Hard", "Body: hardness of the mallet", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"B Noise", "Body: mallet to noise", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"B Tune", "Body tune (semitones)", -24.f, 24.f, 0.f, K_NUMBER, nullptr},

	{"Rise", "Drop: how fast its pitch rises", 0.f, 1.f, 0.3f, K_PERCENT, nullptr},
	{"DropSz", "Drop size (small and short to big and long)", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Noise", "Noise level into the gate", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"NoisTon", "Noise colour", 0.f, 1.f, 0.6f, K_PERCENT, nullptr},
	{"NoiseDec", "Noise decay", 0.f, 1.f, 0.3f, K_PERCENT, nullptr},
	{"Grains", "Grains level", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"GrainRat", "Grains per second", 0.f, 1.f, 0.4f, K_PERCENT, nullptr},
	{"GrainSiz", "Grain size", 0.f, 1.f, 0.4f, K_PERCENT, nullptr},

	{"Length", "Steps: number of stages", 1.f, 32.f, 8.f, K_NUMBER, nullptr},
	{"Rate", "Steps: stages per second in free time", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Dir", "Steps: direction", 0.f, 3.f, 0.f, K_SWITCH, "FWD|BACK|PING|RANDOM"},
	{"Gate", "Steps: gate length", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Transp", "Steps: transpose (degrees)", -7.f, 7.f, 0.f, K_NUMBER, nullptr},
	{"Spread", "Steps: chance of a neighbouring note", 0.f, 1.f, 0.f, K_PERCENT, nullptr},

	{"Mutate", "Uncertainty: chance a bit flips (0 = locked loop)", 0.f, 1.f, 0.2f, K_PERCENT, nullptr},
	{"Bits", "Uncertainty: length of the loop of bits", 2.f, 16.f, 8.f, K_NUMBER, nullptr},
	{"PitchSrc", "Uncertainty: where the pitch comes from", 0.f, 3.f, 0.f, K_SWITCH, "STORED|FLUCT|DRIFT|BITS"},
	{"Range", "Uncertainty: range (degrees)", 1.f, 14.f, 7.f, K_NUMBER, nullptr},
	{"Fluct", "Uncertainty: speed of the fluctuating voltage", 0.f, 1.f, 0.3f, K_PERCENT, nullptr},
	{"Rate", "Uncertainty: steps per second in free time", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},

	{"Drops", "Rain: how many drops", 0.f, 1.f, 0.4f, K_PERCENT, nullptr},
	{"Gravity", "Rain: gravity (slow to fast falls)", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Bounce", "Rain: bounce", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Leaves", "Rain: leaves the drops land on before the ground", 0.f, 1.f, 0.4f, K_PERCENT, nullptr},
	{"Splash", "Rain: splash", 0.f, 1.f, 0.3f, K_PERCENT, nullptr},
	{"Spread", "Rain: pitch spread of a landing", 0.f, 1.f, 0.2f, K_PERCENT, nullptr},

	{"Rate", "Fireflies: how often they blink", 0.f, 1.f, 0.4f, K_PERCENT, nullptr},
	{"Coupling", "Fireflies: coupling (free to in sync)", 0.f, 1.f, 0.3f, K_PERCENT, nullptr},
	{"Detune", "Fireflies: how different their own rates are", 0.f, 1.f, 0.3f, K_PERCENT, nullptr},
	{"Flies", "Fireflies in this column", 1.f, 3.f, 3.f, K_NUMBER, nullptr},
	{"Startle", "Fireflies: how much a strike startles them", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},

	{"Level", "Level", 0.f, 1.f, 0.7f, K_PERCENT, nullptr},
	{"Pan", "Pan", -1.f, 1.f, 0.f, K_BIPOLAR, nullptr},
	{core::words::kOwnEcho, "Send to ROSEE's own echo (not Core's)", 0.f, 1.f, 0.2f, K_PERCENT, nullptr},  // (dekel vue) "Own"
	{"Brain", "Brain: steps, uncertainty, rain, fireflies, cells, parrot", 0.f, B_COUNT - 1.f, 0.f, K_SWITCH, "STEPS|UNCERT|RAIN|FIREFLY|CELLS|PARROT"},
};
/// (lot 2512, machines) Control `p` of a voice as its brain names it.
constexpr const ParamDef& brainDef(int brain, int p) {
	if (brain == B_CELLS)
		switch (p) {
			case V_URATE: return kCellsDefs[0];
			case V_UBITS: return kCellsDefs[1];
			case V_USRC: return kCellsDefs[2];
			case V_URANGE: return kCellsDefs[3];
			case V_UMUTATE: return kCellsDefs[4];
			default: break;
		}
	if (brain == B_PARROT)
		switch (p) {
			case V_USRC: return kParrotDefs[0];
			case V_UBITS: return kParrotDefs[1];
			case V_STRANS: return kParrotDefs[2];
			case V_FCOUNT: return kParrotDefs[3];
			case V_SSPREAD: return kParrotDefs[4];
			case V_URATE: return kParrotDefs[5];
			default: break;
		}
	return kVoiceParams[p];
}

/// A stable key for each control of a voice (the locks of the stages are
/// saved by key: the charter). Never renamed.
constexpr const char* kVoiceKeys[VP_COUNT] = {
	"DENSITY", "OCTAVE", "TIMBRE", "DECAY", "BODY", "DROP", "GRID", "SPACE",
	"OSC", "TUNE", "MODRATIO", "MODINDEX", "MODDEST", "MODSHAPE", "SYMMETRY", "ORDER",
	"LPG", "STRIKE", "ATTACK", "VELO", "HOLD", "TAILS", "DRIVE",
	"BTYPE", "BDECAY", "BPOS", "BTONE", "BINHARM", "BHARD", "BNOISE", "BTUNE",
	"RISE", "DSIZE", "NOISE", "NTONE", "NDECAY", "GRAINS", "GRATE", "GSIZE",
	"SLEN", "SRATE", "SDIR", "SGATE", "STRANS", "SSPREAD",
	"UMUTATE", "UBITS", "USRC", "URANGE", "UFLUCT", "URATE",
	"RRATE", "RGRAV", "RBOUNCE", "RLEAVES", "RSPLASH", "RSPREAD",
	"FRATE", "FCOUPLE", "FDETUNE", "FCOUNT", "FSTARTLE",
	"LEVEL", "PAN", "ECHO", "BRAIN",
};
inline int voiceKey(const char* key) {
	for (int i = 0; i < VP_COUNT; i++) {
		const char* a = kVoiceKeys[i];
		const char* b = key;
		while (*a && *a == *b) {
			a++;
			b++;
		}
		if (!*a && !*b)
			return i;
	}
	return -1;
}

enum GlobalParam {
	G_WEATHER, G_GRID, G_MORPH, G_CATCH, G_DAY, G_DAYLEN, G_DAYDEPTH, G_MASTER,
	G_ECHO_ZONE, G_ECHO_RATE, G_ECHO_REPEATS, G_ECHO_COLOR, G_ECHO_HALO, G_ECHO_LEVEL, G_ECHO_SYNC,
	G_VERB_PROGRAM, G_VERB_DECAY, G_VERB_PREDELAY, G_VERB_TONE, G_VERB_DIFF, G_VERB_LEVEL,
	G_COUNT
};

constexpr ParamDef kGlobalParams[G_COUNT] = {
	{"Energy", "Energy, the weather: dew, drizzle, rain, downpour, storm (the touch strip)", 0.f, 1.f, 0.3f, K_PERCENT, nullptr},
	{"Grid all", "Grid of every voice: free time to locked on Core", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"MORPH", "Morph: bars a climate takes to arrive (0 = jump)", 0.f, 16.f, 4.f, K_NUMBER, nullptr},
	{"Catch", "Catch: how many bars Record freezes", 0.f, 2.f, 1.f, K_SWITCH, "1 BAR|2 BARS|4 BARS"},
	{"DayNite", "Day and night: the slow drift of the whole scene", 0.f, 1.f, 0.f, K_SWITCH, "OFF|ON"},
	{"Day Len", "Length of a day (1 to 30 minutes)", 0.f, 1.f, 0.3f, K_DIAL, nullptr},
	{"DayDpth", "How much the day and the night move the scene", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Master", "Master level", 0.f, 1.5f, 0.84f, K_PERCENT, nullptr},  // 2026-10-27: 1.25 (+4 dB); (FINAL) 0.84 for a new module (-3.5 dB: its peaks touched 10 V); a patch keeps its own
	{"Zone", "Echo: zone (Mimeophon)", 0.f, 7.f, 4.f, K_NUMBER, nullptr},
	{core::words::kEchoTim, "Echo: rate", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{core::words::kEchoFbk, "Echo: repeats", 0.f, 1.f, 0.4f, K_PERCENT, nullptr},
	{"Color", "Echo: colour", 0.f, 1.f, 0.6f, K_PERCENT, nullptr},
	{"Halo", "Echo: halo", 0.f, 1.f, 0.4f, K_PERCENT, nullptr},
	{core::words::kEchoRet, "Echo: return level", 0.f, 1.f, 0.7f, K_PERCENT, nullptr},
	{"Sync", "Echo: on Core's beat", 0.f, 1.f, 1.f, K_SWITCH, "OFF|ON"},
	{"Program", "Reverb program (Lexicon 224)", 0.f, 7.f, 2.f, K_SWITCH, "SMHALL B|VOCPLATE|LGHALL B|CHAMBER|PERCPLAT|SMHALL A|ROOM A|CD PLATE"},
	{"RvDecay", "Reverb decay", 0.f, 1.f, 0.6f, K_PERCENT, nullptr},
	{"Predelay", "Reverb pre-delay", 0.f, 1.f, 0.2f, K_PERCENT, nullptr},
	{"Rv Tone", "Reverb treble", 0.f, 1.f, 0.6f, K_PERCENT, nullptr},
	{"Diffusn", "Reverb diffusion", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{core::words::kRvbRet, "Reverb: return level", 0.f, 1.f, 0.7f, K_PERCENT, nullptr},
};

/// (FINAL) The Master a new ROSEE had before (the old start of the tests keeps it).
constexpr float kMasterBefore = 1.25f;

constexpr int kGlobalBase = kVoices * VP_COUNT;
constexpr int kParamCount = kGlobalBase + G_COUNT;

/// The controls added with the unified charter (2026-10-25): Rack params after
/// RATE (which is kParamCount), in this order, never moved. They are the
/// player's, not a climate's (a climate does not change them).
enum ExtParam { E_PRESSTO, E_PRESSAMT, E_VELTO, E_DUCK, E_DUCKREL, E_LINK, E_COUNT };
/// Where the pressure of a pad goes (MOD): BUSY = the brain plays more (what
/// it always did), or a control of the voice, or nothing.
enum PressTo : uint8_t { PT_BUSY, PT_TIMBRE, PT_DECAY, PT_BODY, PT_DROP, PT_SPACE, PT_ECHO, PT_OFF, PT_COUNT };
/// What the velocity of a pad does besides the level of the strike (always).
enum VelTo : uint8_t { VT_LEVEL, VT_TIMBRE, VT_DECAY, VT_COUNT };
/// Which notes go to the synth next door with no cable (core/NoteLink.hpp).
enum LinkTo : uint8_t { LK_OFF, LK_V1, LK_ALL = LK_V1 + kVoices, LK_COUNT };
constexpr ParamDef kExtParams[E_COUNT] = {
	{core::words::kPressTo, "Pressure of a pad: busier brain, or a control of the voice", 0.f, PT_COUNT - 1.f, PT_BUSY, K_SWITCH, "BUSY|TIMBRE|DECAY|BODY|DROP|SPACE|ECHO|OFF"},
	{core::words::kPress, "How far the pressure goes", 0.f, 1.f, 1.f, K_PERCENT, nullptr},
	{"Vel to", "Velocity of a pad: the level of the strike, and the timbre or the decay too", 0.f, VT_COUNT - 1.f, VT_LEVEL, K_SWITCH, "LEVEL|+TIMBRE|+DECAY"},
	{"Duck", "Duck: the side-chain bus (FORET's kick) lowers ROSEE by this much", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"DuckRel", "Duck release", 0.f, 1.f, 0.35f, K_PERCENT, nullptr},
	{"Link", "Notes to the synth next door with no cable: off, one voice, or all eight", 0.f, LK_COUNT - 1.f, LK_OFF, K_SWITCH, "OFF|V1|V2|V3|V4|V5|V6|V7|V8|ALL"},
};
/// The Rack id of extra control `e` (RATE is kParamCount).
constexpr int extId(int e) { return kParamCount + 1 + e; }

// (2026-11-05, son) The space's settings that were fixed in the code, now on
// FX 2/3 ECHO and FX 3/3 VERB: the Mimeophon's HOLD and PING PONG (its own
// switches, never wired before), the bass time of the 224 against its mid
// time (1.3x, as before) and how much of the echo goes into the reverb (30 %,
// as before). Rack params after the MOD amounts (PushRosee.hpp spxId: the ids
// before them never move); the player's, as the charter's (a climate does not
// hold them). At their rest: the sound of before.
enum SpaceExtra { SX_HOLD, SX_PING, SX_VBASS, SX_ECHOVERB, SX_COUNT };
constexpr ParamDef kSpaceParams[SX_COUNT] = {
	{"Ec Hold", "Echo: HOLD (the Mimeophon holds what it has, repeats forever)", 0.f, 1.f, 0.f, K_SWITCH, "OFF|ON"},
	{"Ec Ping", "Echo: PING PONG (the repeats cross from side to side)", 0.f, 1.f, 0.f, K_SWITCH, "OFF|ON"},
	{"Rv Bass", "Reverb: bass time against the mid time (x0.5 to x2.5; x1.3 as before)", 0.5f, 2.5f, 1.3f, K_DIAL, nullptr},
	{"Ec>Rv", "Echo into the reverb (30 % as before)", 0.f, 1.f, 0.3f, K_PERCENT, nullptr},
};
/// The space's settings as the engine takes them (Space::set).
struct SpaceExtras {
	bool hold = false, ping = false;
	float bassRatio = 1.3f, echoToVerb = 0.3f;
};

// (ULTIME, 2026-11-13) The SOURCE of a voice: what feeds its gate, its body
// and its air are kept. 259 (the default: the sound of before, to the
// sample), then light sources borrowed from RACINE's adapters (Sources.hpp).
// Saved by value (the patch's " U", a climate's sources): add at the end only.
// (r1, modulation.md n. 10) + SUPERSAW (the JP-8000's), CZ (the CZ-101's phase
// distortion), SYNC (the Prophet-5's hard sync), NOISE (noise tuned to the note).
// (2026-11-19, réanalyse 3) + ADDITIVE (BRUME's partials), REED (the free reed of
// CANOPEE's DRONES: harmonium .. shruti box, pipes, didgeridoo): MoreSources.hpp.
// (v1-rosee, 2026-11-23) + DPO (the Make Noise DPO replica, RACINE's adapter),
// BIA (the Basimilus Iteritas Alter, FORET's copy), RING (two oscillators in a
// ring modulator, a Lorenz attractor bending them), EXT (a sound from
// elsewhere: the EXT jack or a machine of the rack, no cable; the brain opens
// the gate on it, the body rings it on the note): Sources.hpp, MoreSources.hpp.
enum OscSource : uint8_t { OS_259, OS_FM, OS_FORMANT, OS_808, OS_SINE, OS_WAVE, OS_SUPERSAW, OS_CZ, OS_SYNC, OS_NOISE, OS_ADDITIVE, OS_REED,
                           OS_DPO, OS_BIA, OS_RING, OS_EXT,
                           OS_CHAOS,  // (lot 0312) Rossler, Chua, the logistic map on the note (core/Chaos.hpp)
                           OS_LYRA,   // (lot 0312 croise) the Lyra-8's voices, crossed in FM by pairs (LyraSource.hpp)
                           OS_ONDE,   // (lot 1412) an oscillator of ONDE: its tables, its fold (machines/onde/OndeSingle.hpp)
                           OS_RESONA, // (lot 2412 moteurs 2) a resonator struck: modes, strings, FM (Mutable Rings: moteurs/Resona.hpp)
                           OS_COUNT };
constexpr const char* kSourceNames[OS_COUNT] = {"259", "FM 2OP", "FORMANT", "808", "SINE", "PPG", "SUPERSAW", "CZ", "SYNC", "NOISE", "ADDITIVE", "DRONES",
                                                "DPO", "BIA", "RING", "EXT", "CHAOS", "LYRA", "ONDE", "RESONA"};
/// (2026-12-24, familles) The engines by GROUPS, as the encoder walks them (core/Families.hpp): a turn = the
/// next of the group, then the next group; Shift + a turn = the next / previous group. The numbers saved do not
/// move. A new engine takes a `case` in its group, or nothing compiles.
constexpr const char* kSourceGroups[] = {"WAVES", "FM", "BODIES", "NOISE EX"};
constexpr uint8_t sourceGroupOf(int f) {
	switch (f) {
		case OS_259: case OS_SINE: case OS_WAVE: case OS_SUPERSAW: case OS_SYNC: case OS_ONDE:
			return 0;  // WAVES
		case OS_FM: case OS_CZ: case OS_DPO: case OS_RING: case OS_LYRA:
			return 1;  // FM
		case OS_808: case OS_FORMANT: case OS_ADDITIVE: case OS_REED: case OS_BIA: case OS_RESONA:
			return 2;  // BODIES
		case OS_NOISE: case OS_CHAOS: case OS_EXT:
			return 3;  // NOISE EX
		default: return core::families::NO_FAMILY;
	}
}
constexpr auto kSourceTable = core::families::tableOf<OS_COUNT>(sourceGroupOf, kSourceGroups);
static_assert(kSourceTable.complete(), "an engine without a group (sourceGroupOf)");
/// (v1-rosee) The sources a draw of chance (GEN, ? SON, a re-roll) may give: all
/// but EXT (it is silent until a sound comes from elsewhere).
constexpr bool sourceDrawable(int s) { return s >= 0 && s < OS_COUNT && s != OS_EXT; }

// (ULTIME) The controls of a voice beyond the table that a stage can lock
// (VP_COUNT cannot grow): its SOURCE, its SEND A and SEND B to Push Core.
// Lock ids VP_COUNT + LX_*, saved by key as the others ("3:SENDA=0.8").
enum LockExtra { LX_SOURCE, LX_SENDA, LX_SENDB, LX_COUNT };
constexpr int kLockIds = VP_COUNT + LX_COUNT;
constexpr ParamDef kLockExtra[LX_COUNT] = {
	{"Source", "Source of the voice: the 259, FM 2-op, formant, 808, sine, PPG wave, supersaw, CZ, sync, tuned noise, additive, reed, DPO, BIA, ring and chaos, an external sound, the attractors (CHAOS), the Lyra-8 (LYRA), a wavetable of ONDE folded (ONDE), a struck resonator (RESONA)", 0.f,
	 OS_COUNT - 1.f, 0.f, K_SWITCH, "259|FM 2OP|FORMANT|808|SINE|PPG|SUPERSAW|CZ|SYNC|NOISE|ADDITIVE|REED|DPO|BIA|RING|EXT|CHAOS|LYRA|ONDE|RESONA"},
	// (dekel vue) named after where they go (once Send A / Send B); keys unchanged.
	{"REVERB", "REVERB: the voice to Push Core's shared reverb (once Send A)", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"ECHO", "ECHO: the voice to Push Core's shared echo (once Send B)", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
};
constexpr const char* kLockExtraKeys[LX_COUNT] = {"SOURCE", "SENDA", "SENDB"};
// (r2, modulation.md D9) Locks of the insert on a stage: its MIX and setting k
// (0..7) of the effect chosen (the INSERT page's encoders, INSERT 2's), held by
// the stage until the voice's next strike (the insert is the machine's: the
// last voice struck with such a lock wins). Ids after LockExtra (kLockIds
// keeps its meaning: the voice's own), saved by key ("3:INS2=0.4").
enum LockIns { LI_MIX, LI_SET0, LI_COUNT = LI_SET0 + 8 };
constexpr int kLockInsBase = kLockIds;
constexpr int kLockIdsAll = kLockIds + LI_COUNT;
constexpr bool isInsLock(int id) { return id >= kLockInsBase && id < kLockIdsAll; }
constexpr ParamDef kLockInsDef[LI_COUNT] = {
	{"InsMIX", "Insert: MIX on this stage", 0.f, 1.f, 1.f, K_PERCENT, nullptr},
	{"Ins 1", "Insert: setting 1 on this stage", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Ins 2", "Insert: setting 2 on this stage", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Ins 3", "Insert: setting 3 on this stage", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Ins 4", "Insert: setting 4 on this stage", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Ins 5", "Insert: setting 5 on this stage", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Ins 6", "Insert: setting 6 on this stage", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Ins 7", "Insert: setting 7 on this stage", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Ins 8", "Insert: setting 8 on this stage", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
};
constexpr const char* kLockInsKeys[LI_COUNT] = {"INSMIX", "INS1", "INS2", "INS3", "INS4", "INS5", "INS6", "INS7", "INS8"};

// (r2, P1, modulation.md n. 7 / 10) The settings of a voice beyond the table
// (VP_COUNT cannot grow): each SOURCE keeps its OWN four (Own 1-4: kOwnMap says
// which control of the voice each one takes the place of, and its name in that
// source), and a FILTER after the voice (OFF, LP, BP, HP; its cutoff, its
// resonance). An own setting at -1 follows the voice's control (the sound of
// before); the filter OFF is the voice of before.
// (lot2012 filtres3) + MODEL, last: ORIG = the filter above (its type, OFF
// included), to the bit; 1..19 = FILTER+'s cells (core/OwnFilter.hpp) in its
// place at the same cutoff and resonance, whatever the type (each cell plays its
// own mode). A setting apart: the type's list and its locks read as before.
// (lot2012 rosee2) + VOICES (Shift + FILTRE encoder 6, Tails): POLY = the voice of
// before (its Tails), MONO = one strike, each note strikes again, LEGATO = one
// strike, a note over the gate of the last one moves its pitch, no new strike;
// + FOLD, SYMM, F.ENV (FX SENDS A-D encoders 5-7, as CANOPEE): the fold of the
// voice (core/MeloFold.hpp), after its filter. All at 0: not run, to the bit.
// (lot2012 rosee3) + GLIDE (Shift + FILTRE encoder 5, Hold): MONO / LEGATO, the
// pitch slides from the note before to the new one over Glide ms (0 = a jump).
enum VoiceExtra { VX_OWN0, VX_OWN1, VX_OWN2, VX_OWN3, VX_FILT, VX_CUT, VX_RES, VX_MODEL, VX_VMODE, VX_FOLD, VX_FSYM, VX_FENV, VX_GLIDE,
	// (lot14) the second drops, gates and bodies, the place of each strike (Dew.hpp), in the order of DewSet
	VX_DEW, VX_COUNT = VX_DEW + 8 };
/// (lot14) VoiceX::dew.
enum DewSet { DS_DROP, DS_GATE, DS_AMT, DS_BODY, DS_WIDTH, DS_SCATTER, DS_DISTANCE, DS_VARY, DS_COUNT };
static_assert(VX_COUNT == VX_DEW + DS_COUNT, "the settings of Dew.hpp, last of the voice's extra ones");
enum VoiceMode { VM_POLY, VM_MONO, VM_LEGATO, VM_COUNT };
/// The steps of MODEL: the voice's own filter, then FILTER+'s nineteen.
constexpr const char* kVxModelSteps = "ORIG|" OWN_FILTER_TAIL;
enum VoiceFilter { VF_OFF, VF_LP, VF_BP, VF_HP, VF_COUNT };
constexpr ParamDef kVxDefs[VX_COUNT] = {
	{"Own 1", "The source's own setting 1", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Own 2", "The source's own setting 2", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Own 3", "The source's own setting 3", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Own 4", "The source's own setting 4", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"Filter", "Filter after the voice: off, low pass, band pass, high pass", 0.f, 3.f, 0.f, K_SWITCH, "OFF|LP|BP|HP"},
	{"Cutoff", "Cutoff of the voice's filter (30 Hz .. 17 kHz)", 0.f, 1.f, 0.7f, K_PERCENT, nullptr},
	{"Reso", "Resonance of the voice's filter", 0.f, 1.f, 0.2f, K_PERCENT, nullptr},
	{"Model", "Model of the voice's filter (ORIG = its own)", 0.f, core::kOwnFilters - 1.f, 0.f, K_SWITCH, kVxModelSteps},  // (lot2012 filtres3)
	{"Voices", "Voice mode: poly (its tails), mono, legato", 0.f, VM_COUNT - 1.f, 0.f, K_SWITCH, "POLY|MONO|LEGATO"},  // (lot2012 rosee2)
	{"Fold", "Fold of the voice (0 = none)", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Symm", "Symmetry of the fold (the even harmonics)", -1.f, 1.f, 0.f, K_BIPOLAR, nullptr},
	{"F.Env", "The fold follows the voice's level", -1.f, 1.f, 0.f, K_BIPOLAR, nullptr},
	{"Glide", "Glide of MONO / LEGATO, ms (0 = the pitch jumps)", 0.f, 500.f, 0.f, K_DIAL, nullptr},  // (lot2012 rosee3)
	// (lot14) A kind of drop, of gate or of body more goes to the end of its list, never between.
	{"DropKind", "What falls: one bubble; an impact and its bubbles; a bottle that fills; a brook; rain on a leaf", 0.f, 4.f, 0.f, K_SWITCH, "BUBBLE|PLOP|GLUG|RILL|LEAF"},
	{"GateKind", "The gate: the 292, GLOW (it remembers the strikes), BONGO (it rings on the note), VCA (no low pass)", 0.f, 3.f, 0.f, K_SWITCH, "292|GLOW|BONGO|VCA"},
	{"GateAmt", "GLOW: how much the gate remembers; BONGO: how long it rings", 0.f, 1.f, 0.5f, K_PERCENT, nullptr},
	{"BodyKind", "The body: Plonk's (BodyType), or a tuned one", 0.f, 7.f, 0.f, K_SWITCH, "PLONK|BOWL|HANDPAN|BELL|GONG|KALIMBA|CUP|BAMBOO"},
	{"Width", "How wide the voice is (0 = a point)", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Scatter", "Each strike lands somewhere else, left or right of Pan", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Distance", "How far the strikes may fall: quieter, duller, more reverb", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
	{"Vary", "Each strike a little different: strength, tone, length, a few cents", 0.f, 1.f, 0.f, K_PERCENT, nullptr},
};
constexpr const char* kVxKeys[VX_COUNT] = {"OWN1", "OWN2", "OWN3", "OWN4", "FILT", "CUT", "RES", "MODEL", "VMODE", "VFOLD", "VFSYM", "VFENV", "VGLIDE",
	"DROPK", "GATEK", "GATEA", "BODYK", "WIDTH", "SCATTER", "DISTANCE", "VARY"};
/// (29/12) The settings of VoiceX::shape a voice of ROSEE shows (its gate has a Hold, its fold an amount, a symmetry and a follower already).
constexpr int kShapeOf[] = {core::shape::SH_FAMT, core::shape::SH_FATK, core::shape::SH_FDEC, core::shape::SH_FSUS, core::shape::SH_FREL, core::shape::SH_ATK,
                            core::shape::SH_DEC, core::shape::SH_SUS, core::shape::SH_REL, core::shape::SH_DRIVE, core::shape::SH_DTYPE, core::shape::SH_DPLACE,
                            core::shape::SH_FVEL, core::shape::SH_FPLACE, core::shape::SH_FTYPE};
constexpr int kShapeCount = static_cast<int>(sizeof(kShapeOf) / sizeof(int));
// Append to the lock list, keeping the panel's original VoiceExtra tables intact.
constexpr int VX_BANK = VX_COUNT + kShapeCount;
constexpr int kVxTotal = VX_BANK + 11;
constexpr const char* bankKeys[] = {"MAINROW","ATLEVEL","ATM1","ATM2","ATM3","ATM4","ATM5","ATM6","ATM7","ATM8","ATWET"};
constexpr ParamDef bankDefs[] = {
	{"Source","Main source",0.f,51.f,0.f,K_NUMBER,nullptr},
	{"Atelier","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
	{"Sound M1","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
	{"Sound M2","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
	{"Sound M3","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
	{"Sound M4","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
	{"Sound M5","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
	{"Sound M6","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
	{"Sound M7","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
	{"Sound M8","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
	{"FX Mix","Atelier",0.f,1.f,0.f,K_PERCENT,nullptr},
};
constexpr int shapeX(int i) {
	for (int k = 0; k < kShapeCount; ++k)
		if (kShapeOf[k] == i)
			return VX_COUNT + k;
	return -1;
}
inline const ParamDef& vxDef(int x) {
	if (x >= VX_BANK) return bankDefs[x - VX_BANK];
	if (x < VX_COUNT)
		return kVxDefs[x];
	struct ShapeDefs {
		ParamDef defs[kShapeCount];
		constexpr ShapeDefs() : defs{} {
			for (int k = 0; k < kShapeCount; ++k) {
				const auto& d = core::shape::kDefs[kShapeOf[k]];
				defs[k] = {d.name, d.hint, d.min, d.max, d.def, d.steps ? K_SWITCH : d.min < 0.f ? K_BIPOLAR : K_PERCENT, d.steps};
			}
		}
	};
	static constexpr ShapeDefs shapes{};
	return shapes.defs[x - VX_COUNT];
}
constexpr const char* vxKey(int x) {
	if (x >= VX_BANK) return bankKeys[x - VX_BANK];
	return x < VX_COUNT ? kVxKeys[x] : core::shape::kDefs[kShapeOf[x - VX_COUNT]].key;
}
/// Lock ids of the voice's extra settings, after the insert's ("3:CUT=0.4").
constexpr int kLockVxBase = kLockIdsAll;
// Preserve the two fixed pseudo-lock ids, including on old patterns.
constexpr int kLockRatch = 120, kLockVel = 121;
constexpr int vxLockId(int x) { return kLockVxBase + x + (kLockVxBase+x >= kLockRatch ? 2 : 0); }
constexpr int lockX(int id) { return id-kLockVxBase-(id > kLockVel ? 2 : 0); }
constexpr int kLockIdsR2 = vxLockId(kVxTotal-1)+1;
static_assert(kLockIdsR2 <= 128, "signed stage lock");
constexpr bool isVxLock(int id) { return id >= kLockVxBase && id < kLockIdsR2 && id != kLockRatch && id != kLockVel; }
/// What each source's own four set: the voice's control they replace (-1 none)
/// and their name in that source (Sources.hpp says what each control does).
struct OwnMap {
	int8_t param[4];
	const char* name[4];
};
constexpr OwnMap kOwnMap[OS_COUNT] = {
	{{V_TIMBRE, V_RATIO, V_INDEX, V_SYMMETRY}, {"Fold", "ModRat", "ModIndx", "Symmtry"}},  // 259
	{{V_RATIO, V_INDEX, V_ORDER, V_SYMMETRY}, {"Ratio", "Index", "Decay", "Sustain"}},           // FM 2OP
	{{V_TIMBRE, V_SYMMETRY, -1, -1}, {"Formant", "Barrel", "", ""}},                              // FORMANT
	{{V_ORDER, V_INDEX, V_TIMBRE, -1}, {"Ring", "Click", "Drive", ""}},                            // 808
	{{V_TIMBRE, V_INDEX, -1, -1}, {"2nd Harm", "Octave", "", ""}},                                // SINE
	{{V_TIMBRE, V_RATIO, -1, -1}, {"Wave", "Table", "", ""}},                                     // PPG
	{{V_TIMBRE, V_INDEX, -1, -1}, {"Detune", "Sub", "", ""}},                                     // SUPERSAW
	{{V_TIMBRE, V_RATIO, -1, -1}, {"DCW", "Wave", "", ""}},                                       // CZ
	{{V_TIMBRE, V_INDEX, -1, -1}, {"Sync", "Master", "", ""}},                                    // SYNC
	{{V_TIMBRE, V_INDEX, -1, -1}, {"Narrow", "Plain", "", ""}},                                   // NOISE
	{{V_TIMBRE, V_RATIO, V_INDEX, V_SYMMETRY}, {"Slope", "Morph", "Stretch", "Even"}},           // (r3) ADDITIVE
	{{V_TIMBRE, V_RATIO, V_INDEX, V_SYMMETRY}, {"Blow", "Reed", "Musette", "Drone"}},            // (r3) REED
	{{V_TIMBRE, V_INDEX, V_RATIO, V_SYMMETRY}, {"Fold", "FM B>A", "B Ratio", "Shape"}},          // (v1-rosee) DPO
	{{V_TIMBRE, V_SYMMETRY, V_INDEX, V_RATIO}, {"Harm", "Morph", "Fold", "Mode"}},               // BIA
	{{V_TIMBRE, V_RATIO, V_INDEX, V_ORDER}, {"Chaos", "Ratio", "Ring", "Speed"}},                // RING
	{{V_RATIO, V_TIMBRE, V_INDEX, V_SYMMETRY}, {"From", "Excite", "Mallet", "Input"}},           // EXT
	{{V_TIMBRE, V_RATIO, V_INDEX, V_SYMMETRY}, {"Chaos", "Attract", "Lock", "Smooth"}},          // (lot 0312) CHAOS
	{{V_TIMBRE, V_INDEX, V_ORDER, V_SYMMETRY}, {"Sharp", "Mod", "Loop", "Tail"}},               // (LOT0312) LYRA
	{{V_TIMBRE, V_RATIO, V_INDEX, V_SYMMETRY}, {"Position", "Table", "Fold", "Symmtry"}},       // (lot 1412) ONDE
	{{V_TIMBRE, V_RATIO, V_INDEX, V_SYMMETRY}, {"Bright", "Model", "Breath", "Struct"}},        // (lot 2412 moteurs 2) RESONA
};
/// (v1-rosee) Where EXT takes its sound (its own setting From, 0..1 over these
/// places; -1, following, = AUTO): AUTO = the EXT jack when it is cabled, else
/// CANOPEE; IN = the EXT jack; a machine of the rack by name (the voice bus,
/// core/VoiceBus.hpp, its main outputs, cabled or not; VOX = ORAGE's VOX IN);
/// SLOT n = the instrument of slot n of the Push (what it hands to Core when
/// its own outputs are not cabled: a synth CHANT plays, as RECOLTE's sources).
// (v2-spore, 23/11) SPORE after the sixteen slots: its own value sits between
// VOX and SLOT 1 on the grid of before (9.5 / 25), where no From of before
// can be, so that every From saved keeps its place (the grid stays 25 steps).
enum ExtFrom : uint8_t { EF_AUTO, EF_IN, EF_FORET, EF_RACINE, EF_CANOPEE, EF_CHANT, EF_BRUME, EF_ORAGE, EF_RECOLTE, EF_VOX, EF_SLOT1,
	EF_SPORE = EF_SLOT1 + 16, EF_COUNT };
constexpr const char* kExtFromNames[EF_SLOT1] = {"AUTO", "IN", "FORET", "RACINE", "CANOPEE", "CHANT", "BRUME", "ORAGE", "RECOLTE", "VOX"};
constexpr int kExtFromGrid = 25;                     // the steps of the setting From (EF_SLOT1 + 15 of them, as before)
constexpr float kExtSporeValue = 9.5f / kExtFromGrid;  // (v2-spore) between VOX and SLOT 1
/// The place of an own setting From (-1 = AUTO).
inline int extFromOf(float own) {
	if (own < 0.f)
		return EF_AUTO;
	if (std::fabs(own - kExtSporeValue) < 0.25f / kExtFromGrid)
		return EF_SPORE;
	int i = static_cast<int>(own * kExtFromGrid + 0.5f);
	return i < 0 ? 0 : (i > kExtFromGrid ? kExtFromGrid : i);
}
inline float extFromValue(int place) {
	if (place == EF_SPORE)
		return kExtSporeValue;
	return static_cast<float>(place < 0 ? 0 : (place > kExtFromGrid ? kExtFromGrid : place)) / kExtFromGrid;
}
/// (v2-spore) The place one detent from `place` (`dir` +1 / -1), in the order
/// the hand walks them: ... VOX, SPORE, SLOT 1 ... SLOT 16.
inline int extFromStep(int place, int dir) {
	static const int8_t kOrder[EF_COUNT] = {EF_AUTO, EF_IN, EF_FORET, EF_RACINE, EF_CANOPEE, EF_CHANT, EF_BRUME, EF_ORAGE, EF_RECOLTE, EF_VOX, EF_SPORE,
	                                         EF_SLOT1, EF_SLOT1 + 1, EF_SLOT1 + 2, EF_SLOT1 + 3, EF_SLOT1 + 4, EF_SLOT1 + 5, EF_SLOT1 + 6, EF_SLOT1 + 7,
	                                         EF_SLOT1 + 8, EF_SLOT1 + 9, EF_SLOT1 + 10, EF_SLOT1 + 11, EF_SLOT1 + 12, EF_SLOT1 + 13, EF_SLOT1 + 14, EF_SLOT1 + 15};
	int at = 0;
	for (int i = 0; i < EF_COUNT; i++)
		if (kOrder[i] == place)
			at = i;
	at += dir > 0 ? 1 : -1;
	return kOrder[at < 0 ? 0 : (at >= EF_COUNT ? EF_COUNT - 1 : at)];
}
/// A place that is a machine of the rack heard on the voice bus.
inline bool extBusPlace(int place) { return (place >= EF_FORET && place < EF_SLOT1) || place == EF_SPORE; }
/// The voice bus's cell of a place (core::VoiceCell order: FORET RACINE CANOPEE CHANT ROSEE BRUME ORAGE RECOLTE SPORE VOX), -1 = none.
inline int extBusCell(int place) {
	// (v2-spore) VOX was cell 9; (v6 console) FRICHE, POLLEN, SOURCE, LIANE came
	// after SPORE: VOX is the voice bus's VB_VOX, by name (core/VoiceBus.hpp).
	static const int8_t kCell[EF_SLOT1] = {-1, -1, core::VB_FORET, core::VB_RACINE, core::VB_CANOPEE, core::VB_CHANT, core::VB_BRUME, core::VB_ORAGE, core::VB_RECOLTE, core::VB_VOX};
	if (place == EF_SPORE)
		return core::VB_SPORE;
	return place >= 0 && place < EF_SLOT1 ? kCell[place] : -1;
}

/// (v1-rosee) What the OSC controls of a voice do in each source, for the names
/// the pages SOURCE SON and OSC show (the 259's own names elsewhere): Timbre,
/// ModRatio, Mod Indx, Symmetry, Order, Osc, Mod Dest, ModShape. "" = this
/// source does not hear it (the page says "--"); nullptr = the table's name.
enum SrcCtl { SC_TIMBRE, SC_RATIO, SC_INDEX, SC_SYMMETRY, SC_ORDER, SC_OSC, SC_MODDEST, SC_MODSHAPE, SC_COUNT };
constexpr int8_t kSrcCtlParam[SC_COUNT] = {V_TIMBRE, V_RATIO, V_INDEX, V_SYMMETRY, V_ORDER, V_OSC, V_MODDEST, V_MODSHAPE};
constexpr const char* kSrcCtlNames[OS_COUNT][SC_COUNT] = {
	{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr},  // 259: the table's
	{"Index+", "Ratio", "Index", "Sustain", "Decay", nullptr, "", ""},       // FM 2OP
	{"Formant", "", "", "Barrel", "", nullptr, "", ""},                      // FORMANT
	{"Drive", "", "Click", "", "Ring", nullptr, "", ""},                     // 808
	{"2nd Harm", "", "Octave", "", "", nullptr, "", ""},                     // SINE
	{"Wave", "Table", "", "", "", nullptr, "", ""},                          // PPG
	{"Detune", "", "Sub", "", "", nullptr, "", ""},                          // SUPERSAW
	{"DCW", "Wave", "", "", "", nullptr, "", ""},                            // CZ
	{"Sync", "", "Master", "", "", nullptr, "", ""},                         // SYNC
	{"Narrow", "", "Plain", "", "", nullptr, "", ""},                        // NOISE
	{"Slope", "Morph", "Stretch", "Even", "", nullptr, "", ""},              // ADDITIVE
	{"Blow", "Reed", "Musette", "Drone", "", nullptr, "", ""},               // REED
	{"Fold", "B Ratio", "FM B>A", "Shape", "Angle", nullptr, "", ""},        // DPO
	{"Harm", "Mode", "Fold", "Morph", "Decay", nullptr, "", ""},             // BIA
	{"Chaos", "Ratio", "Ring", "Shape", "Speed", nullptr, "", ""},           // RING
	{"Excite", "From", "Mallet", "Input", "", "Dry", "", ""},                // EXT
	{"Chaos", "Attract", "Lock", "Smooth", "", nullptr, "", ""},             // (lot 0312) CHAOS
	{"Sharp", "Delay", "Mod", "Tail", "Loop", nullptr, "Dist", "Hyper"},     // (LOT0312) LYRA; (lot 0412) Delay, Dist, Hyper: VoiceX::lyra
	{"Position", "Table", "Fold", "Symmtry", "Detune", nullptr, "", ""},     // (lot 1412) ONDE
	{"Bright", "Model", "Breath", "Struct", "Damping", nullptr, "", ""},     // (lot 2412 moteurs 2) RESONA
};
/// (lot 0412) LYRA's own Delay, Dist and Hyper (LyraSource.hpp) sit on the
/// voice's ModRatio, ModDest and ModShape, which LYRA does not hear: which of
/// the three control `param` is (-1 = none). Their values are VoiceX::lyra, not
/// the voice's controls (-1 = off: the sound of before).
enum LyraFx { LF_DELAY, LF_DIST, LF_HYPER, LF_COUNT };
inline int lyraFxOf(int param) { return param == V_RATIO ? LF_DELAY : param == V_MODDEST ? LF_DIST : param == V_MODSHAPE ? LF_HYPER : -1; }
/// The name control `param` of a voice has in source `src`: nullptr = the
/// table's, "" = not heard by that source.
inline const char* srcCtlName(int src, int param) {
	if (src <= OS_259 || src >= OS_COUNT)
		return nullptr;
	for (int i = 0; i < SC_COUNT; i++)
		if (kSrcCtlParam[i] == param)
			return kSrcCtlNames[src][i];
	return nullptr;
}

/// The extra settings of one voice (State, Climate): each source's own four
/// (-1 = follows the voice's control), the filter.
// Appended settings, stored as sparse triples with source -3. Zero = legacy mix.
enum MainRow { STRUCK = OS_COUNT, WATER = STRUCK + 8, RISE = WATER + 5, BURST, CLOUD, RECEIVED };
enum BankCtl { MAIN, BANK, AMOUNT, MAC, WET = MAC + 8, CHAIN, BANK_CTLS = CHAIN + 6 * 10 };
constexpr int kReceived = 16;
static_assert(RECEIVED+kReceived == 1+static_cast<int>(bankDefs[0].max), "Source rows and stage range");
struct VoiceX {
	float bank[BANK_CTLS] = {};
	float own[OS_COUNT][4];
	float filt = 0.f, cut = 0.7f, res = 0.2f;
	float model = 0.f;  // (lot2012 filtres3) VX_MODEL, 0 = ORIG
	float vmode = 0.f;  // (lot2012 rosee2) VX_VMODE, 0 = POLY
	float fold = 0.f, fsym = 0.f, fenv = 0.f;  // (lot2012 rosee2) VX_FOLD, VX_FSYM, VX_FENV
	float glide = 0.f;  // (lot2012 rosee3) VX_GLIDE, ms, 0 = a jump
	// (lot 0412) LYRA's Delay, Dist, Hyper (LyraFx), -1 = off. Saved among the own
	// settings as source OS_LYRA, k = 4 + LyraFx (a reader of before skips them).
	float lyra[LF_COUNT] = {-1.f, -1.f, -1.f};
	// (lot2012 rosee5) The table ATELIER sent this voice's ONDE (RoseeSent.hpp): [0] its type
	// (0 none: the Table of before; SentType), [1] its key (a file, a drawing in the machine's
	// SentPool; a table of the bank), [2..5] GEN's KIND SEED A B. Saved as source -1, k 6..11.
	float sent[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
	// (lot14) VX_DEW and after (DewSet). Saved as source -1, k 12..19, only when not at rest.
	float dew[DS_COUNT] = {0.f, 0.f, 0.5f, 0.f, 0.f, 0.f, 0.f, 0.f};
	// (29/12) The envelope of its filter, the one over its volume, its drive, what its fold lacked (its
	// amount, symmetry and follower stay the three above). Saved as source -2, k = shape::Ctl.
	core::shape::Set shape;
	VoiceX() {
		for (auto& s : own)
			for (float& f : s)
				f = -1.f;
	}
	bool plain() const {
		for (float f : bank)
			if (f != 0.f) return false;
		if (filt != 0.f || cut != 0.7f || res != 0.2f || model != 0.f || vmode != 0.f || fold != 0.f || fsym != 0.f || fenv != 0.f || glide != 0.f)
			return false;
		if (sent[0] != 0.f)  // (lot2012 rosee5)
			return false;
		for (int i = 0; i < DS_COUNT; i++)  // (lot14)
			if (dew[i] != kVxDefs[VX_DEW + i].def)
				return false;
		if (!shape.plain())  // (29/12)
			return false;
		for (float f : lyra)
			if (f >= 0.f)
				return false;
		for (auto& s : own)
			for (float f : s)
				if (f >= 0.f)
					return false;
		return true;
	}
};
/// The definition of a lock id (a control of the table or one of LockExtra).
inline const ParamDef& lockDef(int id) {
	if (id >= VP_COUNT && id < kLockIds)
		return kLockExtra[id - VP_COUNT];
	if (isInsLock(id))
		return kLockInsDef[id - kLockInsBase];  // (r2)
	if (isVxLock(id))
		return vxDef(lockX(id));  // (r2, P1)
	return kVoiceParams[id < 0 ? 0 : (id >= VP_COUNT ? VP_COUNT - 1 : id)];
}
inline const char* lockKey(int id) {
	if (id >= VP_COUNT && id < kLockIds)
		return kLockExtraKeys[id - VP_COUNT];
	if (isInsLock(id))
		return kLockInsKeys[id - kLockInsBase];  // (r2)
	if (isVxLock(id))
		return vxKey(lockX(id));  // (r2, P1)
	return kVoiceKeys[id < 0 ? 0 : (id >= VP_COUNT ? VP_COUNT - 1 : id)];
}
/// A lock's key back to its id (the table's keys, then LockExtra's), -1 unknown.
inline int lockKeyOf(const char* key) {
	int i = voiceKey(key);
	if (i >= 0)
		return i;
	for (int x = 0; x < LI_COUNT; x++)  // (r2) the insert's
		if (std::strcmp(key, kLockInsKeys[x]) == 0)
			return kLockInsBase + x;
	for (int x = 0; x < kVxTotal; x++)  // (r2, P1) the voice's extra settings
		if (std::strcmp(key, vxKey(x)) == 0)
			return vxLockId(x);
	for (int x = 0; x < LX_COUNT; x++) {
		const char* a = kLockExtraKeys[x];
		const char* b = key;
		while (*a && *a == *b) {
			a++;
			b++;
		}
		if (!*a && !*b)
			return VP_COUNT + x;
	}
	return -1;
}

// (r1, M4) The lock of a switch whose list grows at its end (SOURCE: sources
// are added after PPG) keeps its INDEX in the stage's byte, not its place on
// the travel: a lock written today names the same source when the list is
// longer. The others keep 0..255 over their travel. (No patch held a SOURCE
// lock before this encoding: the ultime batch that made it was not released.)
inline bool lockByIndex(int id) { return id == VP_COUNT + LX_SOURCE || id == vxLockId(VX_BANK); }
/// The stage's byte of lock `id` as 0..1 of the control's travel (what the
/// display and the strike read: d.min + (d.max - d.min) * u).
inline float lockU(int id, uint8_t b) {
	if (id == kLockVxBase + VX_MODEL)  // (corrfiltres) the twenty models of before keep their byte
		return static_cast<float>(core::grownIndex(b / 255.f, core::kOwnFiltersOld, core::kOwnFilters)) / (core::kOwnFilters - 1.f);
	if (!lockByIndex(id))
		return b / 255.f;
	const ParamDef& d = lockDef(id);
	float span = d.max - d.min > 0.f ? d.max - d.min : 1.f;
	float i = static_cast<float>(b) > span ? span : static_cast<float>(b);
	return i / span;
}
/// 0..1 of the travel into what Stage::setLock takes (its byte / 255).
inline float lockStore(int id, float u) {
	if (id == kLockVxBase + VX_MODEL)
		return core::grownNorm(core::ownFilterModel(u * (core::kOwnFilters - 1.f)), core::kOwnFiltersOld);
	if (!lockByIndex(id))
		return u;
	const ParamDef& d = lockDef(id);
	u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
	return static_cast<float>(static_cast<int>(u * (d.max - d.min) + 0.5f)) / 255.f;
}

constexpr int vp(int voice, int param) { return voice * VP_COUNT + param; }
constexpr int gp(int param) { return kGlobalBase + param; }

/// The definition of any param of the module.
inline const ParamDef& paramDef(int id) {
	if (id > kParamCount && id <= kParamCount + E_COUNT)
		return kExtParams[id - kParamCount - 1];
	if (id >= kParamCount || id < 0)
		return kGlobalParams[G_COUNT - 1];  // not a control of the table (RATE: PushRosee.hpp's defOf)
	return id >= kGlobalBase ? kGlobalParams[id - kGlobalBase] : kVoiceParams[id % VP_COUNT];
}
inline bool stepped(const ParamDef& d) { return d.kind == K_SWITCH || d.kind == K_NUMBER; }

/// What a climate holds of the global controls: the weather, the grid of all
/// and the whole space. The morph time, the catch length, the day and night
/// and the master are the player's, not the climate's.
inline bool inClimate(int g) {
	return g == G_WEATHER || g == G_GRID || (g >= G_ECHO_ZONE && g <= G_VERB_LEVEL);
}

/// The hue of each voice on the pads and on the panel (indices of the Push 1
/// palette): dawn blues, wet greens, a pearl orchid.
constexpr uint8_t kVoiceHue[kVoices] = {37, 33, 29, 25, 21, 17, 41, 49};

}  // namespace rosee
