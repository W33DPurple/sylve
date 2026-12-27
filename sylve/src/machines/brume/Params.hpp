#pragma once
// BRUME: the table of its controls. Pure C++17, no Rack header: the module
// (src/instruments/Brume.cpp) configures its Rack params from it, the surface,
// the tests and the render tool read the same table, so that an id means the
// same control everywhere.
//
// Two kinds of controls:
//   * the Rack params (kParamCount): what the encoders turn on the Field,
//     Layers, Movement and Voyage pages, and the global pages of Device. They
//     are automated, saved by Rack, and morphed by the atmospheres.
//   * the native controls of each engine (NativeDef): every knob and switch of
//     the borrowed engine a layer holds. They live in the surface (saved in the
//     patch with it), are shown on the layer's Device pages and morphed by the
//     atmospheres too, but are not Rack params (a layer can hold nine engines:
//     nine panels of up to 69 controls would be 5000 params).
//
// Ids are in saved patches: add at the end, never move.
#include "../../core/Quantum.hpp"
#include "../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "../../core/FastMath.hpp"  // (r4 perf)
#include "../../core/Device.hpp"
#include "../../core/GrownSwitch.hpp"

#include <cmath>
#include <cstdio>

namespace brume {

constexpr int kLayers = 8;
constexpr int kRows = 8;      // pads per column: the notes a layer can hold
constexpr int kMods = 8;
// (patterns32, 2026-11-22) the atmospheres: one per rack scene, A1-D8
// (core/ScenePages.hpp); a patch of before = A1-A8, B-D empty. The voyage
// keeps its eight steps (Rack params that never move), each on any of the 32.
constexpr int kScenes = 32;
constexpr int kVoyageSteps = 8;
constexpr int kNativeMax = 72;
/// (lot 0812B) The last native slot: no engine has a control there; it holds the
/// level (dB) of the starting point the hand called (Sounds.hpp loadSoundByHand).
constexpr int kSoundLevelSlot = kNativeMax - 1;

// --- the engines ---------------------------------------------------------------
// (ultime) Four more at the end (saved as numbers: never moved): the Taurus
// as a drone pedal, two operators of the DX7 as a slow FM pad, the PPG's
// wavetables swept slowly, the Mimeophon holding a capture of the mix (P2).
enum Kind { K_MANGROVE, K_EASEL, K_SOLINA, K_PS3100, K_SMR, K_GRAINS, K_PLONK, K_SISTERS, K_TAPE, K_TAURUS, K_FM, K_WAVE, K_MIMEO,
           K_NATURE,  // (SONS4) a landscape of noise (Nature.hpp)
           K_ADDITIVE,  // (SONS4) up to 48 partials a note (Additive.hpp)
           K_VOX,  // (reana3) the breath and the throat: didgeridoo, overtones, pipes (DroneVox.hpp)
           // (v2 FRICHE) the industrial engines (Indus.hpp), FRICHE's and BRUME's
           K_SUBHARM, K_FEEDBACK, K_METAL, K_SHEPARD, K_RUMBLE, K_HUM, K_LYRA, K_SPECTRAL,
           K_STORM,  // NATURE's engine, a dark storm by default (its own natives)
           K_TANPURA,  // (lot 0312) four strings plucked on the tempo, the jawari (Tanpura.hpp)
           K_CHAOS,    // (lot 0312) Rossler, Chua, the logistic map on the notes (ChaosDrone.hpp)
           K_XPANDER,  // (lot 0312 rares) the Oberheim Xpander: six voices, its filter of fifteen modes, its matrix (Xpander.hpp)
           K_BINAURAL,  // (lot 0312) sine pairs beating between the ears, an isochronic pulse (Binaural.hpp)
           K_SYNTHI,  // (LOT0312) the EMS Synthi AKS, its 16 x 16 patchboard (SynthiDrone.hpp)
           K_BASCHET,  // (lot 2412) the Cristal Baschet: glass rods rubbed, the pressure swells (Baschet.hpp)
           K_SCANNED,  // (lot 2412) scanned synthesis: a slow ring of masses read at the pitch (Scanned.hpp)
           K_ANS,  // (lot 2412) the ANS: a drawn plate of 72 tones an octave, read along (Ans.hpp)
           K_DRONECMD,  // (lot 2412) two oscillators through a singing band-pass, two LFOs locked (DroneCmd.hpp)
           K_RESONA,  // (lot 2412 moteurs 2) a resonator a note: modes, strings, FM (Mutable Rings: ResonaPad.hpp)
           K_FOURSES,  // (lot 2512, circuits) four slopes stacked in a tube, bouncing on each other (Fourses.hpp)
           K_WEIRD,  // (lot 2512, circuits) two squares that hold each other, one that shakes them, a filter that sings (Weird.hpp)
           K_COUNT };
inline const char* kindName(int k) {
	static const char* const n[K_COUNT] = {"Mangrove", "Easel", "Solina", "PS-3100", "SMR", "Grains", "Plonk", "3Sisters", "Tape",
	                                       "Taurus", "FM", "PPG", "Mimeo", "Nature", "Additive", "Drones",
	                                       "Subharm", "Feedback", "Metal", "Shepard", "Rumble", "Hum", "Lyra", "Spectral", "Storm",
	                                       "Tanpura", "Chaos",  // (lot 0312)
	                                       "Xpander",  // (lot 0312 rares)
	                                       "Binaural",  // (lot 0312)
	                                       "Synthi",  // (lot 0312 croise)
	                                       "Baschet",  // (lot 2412)
	                                       "Scanned",  // (lot 2412)
	                                       "ANS",  // (lot 2412)
	                                       "DroneCmd",  // (lot 2412)
	                                       "Resona",
	                                       "Fourses", "Weird"};  // (lot 2412 moteurs 2)
	return k >= 0 && k < K_COUNT ? n[k] : "?";
}
/// What each engine is in BRUME, for the help and the display.
inline const char* kindRole(int k) {
	static const char* const n[K_COUNT] = {"slow oscillators", "complex oscillator", "strings", "resonators",
	                                       "spectral resonator", "grains", "bowed string", "coloured noise", "tape loop",
	                                       "bass pedal", "slow FM", "wavetable", "held echo", "landscape", "partials", "breath drone",
	                                       "subharmonics", "larsen", "sheets and chains", "endless rise", "rolling tail", "mains hum",
	                                       "feedback pairs", "resynthesis", "storm",
	                                       "plucked drone", "attractor",  // (lot 0312)
	                                       "matrix pad",  // (lot 0312 rares)
	                                       "beating sines",  // (lot 0312)
	                                       "patchboard",  // (lot 0312 croise)
	                                       "rubbed glass",  // (lot 2412)
	                                       "scanned string",  // (lot 2412)
	                                       "drawn score",  // (lot 2412)
	                                       "pulsing band-pass",  // (lot 2412)
	                                       "struck resonator",
	                                       "bouncing slopes", "toy circuit"};  // (lot 2412 moteurs 2)
	return k >= 0 && k < K_COUNT ? n[k] : "?";
}
/// The engine of each column when the module opens.
constexpr int kHomeKind[kLayers] = {K_MANGROVE, K_SOLINA, K_PS3100, K_SMR, K_GRAINS, K_PLONK, K_SISTERS, K_TAPE};
/// How many notes of the column an engine plays at once (the pads above that
/// wait their turn: the first pads that came keep their voice).
/// Mangrove and the Easel run oversampled (four times at 48 kHz), Plonk is a
/// bank of 64 resonators per note: 6, 12 and 7 % of a core per note (render
/// tool). Three, two and three notes at most; the pads above wait their turn.
/// (ultime) The Taurus plays one note (the lowest), as its pedalboard; the FM
/// pad four (one DX7 engine each); the wavetable eight.
constexpr int kKindVoices[K_COUNT] = {3, 2, 8, 8, 6, 8, 3, 8, 8, 1, 4, 8, 8, 8, 8, 8,
                                      3, 4, 3, 4, 2, 4, 8, 8, 8,  // (v2 FRICHE) Indus.hpp's caps; STORM: NATURE's  // (reana3) VOX: eight  // (SONS4) NATURE: one scene, the notes its pitches; ADDITIVE: eight
                                      1,   // (lot 0312) TANPURA: one (the lowest note is its SA)
                                      4,   // (lot 0312) CHAOS: four (two attractors each)
                                      6,  // (lot 0312 rares) XPANDER: its six voices
                                      8,   // (lot 0312 petits) BINAURAL: eight carriers
                                      2,  // (lot 0312 croise) SYNTHI: two (the first note osc 1, the second osc 2)
                                      8,  // (lot 2412) BASCHET: eight rods
                                      8,  // (lot 2412)
                                      8,  // (lot 2412)
                                      8,  // (lot 2412) DRONECMD
                                      8,  // (lot 2412 moteurs 2) RESONA
                                      8, 8};  // (lot 2512, circuits) FOURSES, WEIRD
/// (2026-12-24, familles) The engines by GROUPS, as the encoder walks them (core/Families.hpp): a turn = the
/// next of the group, then the next group; Shift + a turn = the next / previous group. The numbers saved do not
/// move. A new engine takes a `case` in its group, or nothing compiles.
constexpr const char* kKindGroups[] = {"ANALOG", "DIGITAL", "PHYSICAL", "DRONES", "SCENES", "TREAT"};  // TREAT: they treat a SOURCE, silent alone
constexpr uint8_t kindGroupOf(int f) {
	switch (f) {
		case K_MANGROVE: case K_EASEL: case K_SOLINA: case K_PS3100: case K_TAURUS: case K_XPANDER: case K_SYNTHI:
			return 0;  // ANALOG
		case K_FM: case K_WAVE: case K_ADDITIVE: case K_SPECTRAL: case K_BINAURAL: case K_SCANNED: case K_ANS:
			return 1;  // DIGITAL
		case K_SMR: case K_PLONK: case K_METAL: case K_TANPURA: case K_BASCHET: case K_RESONA:
			return 2;  // PHYSICAL
		case K_SISTERS: case K_VOX: case K_SUBHARM: case K_FEEDBACK: case K_SHEPARD: case K_LYRA: case K_CHAOS: case K_DRONECMD: case K_FOURSES: case K_WEIRD:
			return 3;  // DRONES
		case K_NATURE: case K_STORM: case K_RUMBLE: case K_HUM:
			return 4;  // SCENES
		case K_GRAINS: case K_TAPE: case K_MIMEO:
			return 5;  // TREAT
		default: return core::families::NO_FAMILY;
	}
}
constexpr auto kKindTable = core::families::tableOf<K_COUNT>(kindGroupOf, kKindGroups);
static_assert(kKindTable.complete(), "an engine without a group (kindGroupOf)");
/// The two engines that hold seconds of audio exist once: one column at a time.
constexpr bool singleton(int k) { return k == K_GRAINS || k == K_TAPE || k == K_MIMEO; }  // (ultime) + the Mimeophon (its memory: 87 s)
/// Engines that play keys of a keyboard (the twelve notes of equal
/// temperament): they cannot bend one note.
constexpr bool keyed(int k) { return k == K_SOLINA || k == K_PS3100; }
/// Engines that transpose what they hold: the root row plays it as it is.
constexpr bool relative(int k) { return k == K_GRAINS || k == K_TAPE || k == K_MIMEO; }

// --- the Rack params -------------------------------------------------------------
// Block A, one per layer: what the encoders turn on the Field page.
enum LayerA { A_LEVEL, A_TIMBRE, A_TONE, A_ATTACK, A_RELEASE, A_SEND, A_MOVE, A_PAN, A_COUNT };
// Block B, one per layer: its setup.
enum LayerB { B_ENGINE, B_OCTAVE, B_MUTE, B_SPREAD, B_SOURCE, B_FEED, B_POSITION, B_BANK, B_COUNT };
// One per modulator.
enum ModP { M_RATE, M_DEPTH, M_SHAPE, M_LAYER, M_TARGETS, M_OFFSET, M_COUNT };
enum Global {
	G_MORPH, G_GLIDE, G_TUNING, G_BREATH, G_ABSORB_SRC, G_ABSORB_GAIN, G_FREEZE_SIZE, G_FREEZE_RELEASE,
	G_REV_DECAY, G_REV_SIZE, G_SHIMMER, G_REV_RETURN, G_ECHO_TIME, G_ECHO_FEEDBACK, G_ECHO_RETURN, G_MASTER,
	G_COUNT
};

constexpr int kABase = 0;
constexpr int kBBase = kABase + kLayers * A_COUNT;   // 64
constexpr int kModBase = kBBase + kLayers * B_COUNT;  // 128
constexpr int kGlobalBase = kModBase + kMods * M_COUNT;  // 176
constexpr int kVoyageOn = kGlobalBase + G_COUNT;     // 192
constexpr int kVoyageDur = kVoyageOn + 1;            // 193..200
constexpr int kVoyageStep = kVoyageDur + kVoyageSteps;    // 201..208
constexpr int kParamCount = kVoyageStep + kVoyageSteps;   // 209
static_assert(kParamCount == 209, "the Rack params of BRUME never move");

constexpr int pA(int layer, int c) { return kABase + layer * A_COUNT + c; }
constexpr int pB(int layer, int c) { return kBBase + layer * B_COUNT + c; }
constexpr int pM(int mod, int c) { return kModBase + mod * M_COUNT + c; }
constexpr int pG(int g) { return kGlobalBase + g; }

// Modulation targets (bits of M_TARGETS).
enum Target { T_LEVEL, T_TIMBRE, T_TONE, T_PAN, T_SEND, T_PITCH, T_POSITION, T_COUNT };
inline const char* targetName(int t) {
	static const char* const n[T_COUNT] = {"LEVEL", "TIMBRE", "TONE", "PAN", "SEND", "PITCH", "POSITN"};
	return t >= 0 && t < T_COUNT ? n[t] : "";
}
enum Shape { S_SINE, S_TRIANGLE, S_RAMP, S_SAW, S_TRAPEZE, S_DRIFT, S_COUNT };

struct ParamDef {
	char name[40];      // Rack's name
	char shortName[9];  // the display, eight characters
	float min, max, def;
	uint8_t kind;       // core::DeviceKind
	const char* steps;  // the positions of a switch
	bool atmos;         // an atmosphere holds it (and morphs it)
	bool stepped;       // whole values
};

/// The layer colours' names (the display, the help).
inline const char* layerHueName(int l) {
	static const char* const n[kLayers] = {"pearl", "slate", "violet", "moss", "mist", "dusk", "sky", "sepia"};
	return n[l & 7];
}

namespace detail {
inline void set(ParamDef& d, const char* name, const char* shortName, float min, float max, float def,
                uint8_t kind = core::DEV_DIAL, const char* steps = nullptr, bool atmos = true) {
	std::snprintf(d.name, sizeof(d.name), "%s", name);
	std::snprintf(d.shortName, sizeof(d.shortName), "%s", shortName);
	d.min = min;
	d.max = max;
	d.def = def;
	d.kind = kind;
	d.steps = steps;
	d.atmos = atmos;
	d.stepped = kind == core::DEV_SWITCH || kind == core::DEV_NUMBER;
}
}  // namespace detail

constexpr const char* kEngineSteps = "Mangrove|Easel|Solina|PS-3100|SMR|Grains|Plonk|3Sisters|Tape|Taurus|FM|PPG|Mimeo|Nature|Additive|Drones"
                                    "|Subharm|Feedback|Metal|Shepard|Rumble|Hum|Lyra|Spectral|Storm"
                                    "|Tanpura|Chaos"  // (lot 0312)
                                    "|Xpander"  // (lot 0312 rares; fusion2: its label was missing)
                                    "|Binaural"  // (lot 0312 petits)
                                    "|Synthi|Baschet|Scanned|ANS|DroneCmd|Resona|Fourses|Weird";  // (lot 0312 croise)
constexpr const char* kShapeSteps = "sine|triangle|ramp|saw|trapeze|drift";
constexpr const char* kModLayerSteps = "L1|L2|L3|L4|L5|L6|L7|L8|all";
constexpr const char* kSourceSteps = "own|L1|L2|L3|L4|L5|L6|L7|L8|absorb";
constexpr const char* kAbsorbSteps =
	"jack|slot1|slot2|slot3|slot4|slot5|slot6|slot7|slot8|slot9|slot10|slot11|slot12|slot13|slot14|slot15|slot16|L1|L2|L3|L4|L5|L6|L7|L8";
/// The sources of Absorb: the jacks, the instrument of a slot of the Push (its
/// audio with no cable), or a layer of BRUME (added 2026-10-25, after the slots).
constexpr int kAbsorbJack = 0, kAbsorbSlot1 = 1, kAbsorbSlots = 16, kAbsorbLayer1 = 17, kAbsorbSources = 25;
constexpr const char* kRevSteps = "SmHallB|VocPlate|LgHallB|Chamber|PercPlt|SmHallA|Room A|CnstPlt";

/// Default pans: the eight layers spread across the stereo field.
constexpr float kHomePan[kLayers] = {0.f, -0.35f, 0.35f, -0.2f, 0.25f, -0.5f, 0.5f, 0.1f};

inline const ParamDef* paramTable() {
	static ParamDef t[kParamCount];
	static qt::Built built{false};
	if (built)
		return t;
	using namespace detail;
	char n[40];
	for (int l = 0; l < kLayers; l++) {
		std::snprintf(n, sizeof(n), "Layer %d level", l + 1);
		set(t[pA(l, A_LEVEL)], n, "Level", 0.f, 1.f, 0.7f);
		std::snprintf(n, sizeof(n), "Layer %d timbre", l + 1);
		set(t[pA(l, A_TIMBRE)], n, "Timbre", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR);
		std::snprintf(n, sizeof(n), "Layer %d tone", l + 1);
		set(t[pA(l, A_TONE)], n, "Tone", 0.f, 1.f, 0.8f);
		std::snprintf(n, sizeof(n), "Layer %d swell time", l + 1);
		set(t[pA(l, A_ATTACK)], n, "Swell", 0.f, 1.f, 0.5f);
		std::snprintf(n, sizeof(n), "Layer %d release", l + 1);
		set(t[pA(l, A_RELEASE)], n, "Release", 0.f, 1.f, 0.55f);
		std::snprintf(n, sizeof(n), "Layer %d space send", l + 1);
		set(t[pA(l, A_SEND)], n, "Space", 0.f, 1.f, 0.35f);
		std::snprintf(n, sizeof(n), "Layer %d movement depth", l + 1);
		set(t[pA(l, A_MOVE)], n, "Move", 0.f, 1.f, 0.4f);
		std::snprintf(n, sizeof(n), "Layer %d pan", l + 1);
		set(t[pA(l, A_PAN)], n, "Pan", -1.f, 1.f, kHomePan[l], core::DEV_BIPOLAR);

		std::snprintf(n, sizeof(n), "Layer %d engine", l + 1);
		set(t[pB(l, B_ENGINE)], n, "Engine", 0.f, (float) (K_COUNT - 1), (float) kHomeKind[l], core::DEV_SWITCH, kEngineSteps);
		std::snprintf(n, sizeof(n), "Layer %d octave", l + 1);
		set(t[pB(l, B_OCTAVE)], n, "Octave", -3.f, 3.f, 0.f, core::DEV_NUMBER);
		std::snprintf(n, sizeof(n), "Layer %d mute", l + 1);
		set(t[pB(l, B_MUTE)], n, "Mute", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on");
		std::snprintf(n, sizeof(n), "Layer %d spread", l + 1);
		set(t[pB(l, B_SPREAD)], n, "Spread", 0.f, 1.f, 0.3f);
		std::snprintf(n, sizeof(n), "Layer %d source", l + 1);
		set(t[pB(l, B_SOURCE)], n, "Source", 0.f, 9.f, 0.f, core::DEV_SWITCH, kSourceSteps);
		std::snprintf(n, sizeof(n), "Layer %d feed", l + 1);
		set(t[pB(l, B_FEED)], n, "Src Lvl", 0.f, 1.f, 0.4f);
		std::snprintf(n, sizeof(n), "Layer %d position", l + 1);
		set(t[pB(l, B_POSITION)], n, "Position", 0.f, 1.f, 0.5f, core::DEV_BIPOLAR);
		std::snprintf(n, sizeof(n), "Layer %d partials", l + 1);
		set(t[pB(l, B_BANK)], n, "Partials", 0.f, 1.f, 0.f, core::DEV_SWITCH, "1-8|9-16");
	}
	for (int m = 0; m < kMods; m++) {
		std::snprintf(n, sizeof(n), "Modulator %d rate", m + 1);
		set(t[pM(m, M_RATE)], n, core::words::kLfoRate, 0.f, 1.f, 0.45f + 0.03f * m);
		std::snprintf(n, sizeof(n), "Modulator %d depth", m + 1);
		set(t[pM(m, M_DEPTH)], n, "Depth", 0.f, 1.f, 0.5f);
		std::snprintf(n, sizeof(n), "Modulator %d shape", m + 1);
		set(t[pM(m, M_SHAPE)], n, "Shape", 0.f, (float) (S_COUNT - 1), (float) (m % 2 ? S_SINE : S_DRIFT), core::DEV_SWITCH, kShapeSteps);
		std::snprintf(n, sizeof(n), "Modulator %d layer", m + 1);
		set(t[pM(m, M_LAYER)], n, "Layer", 0.f, 8.f, (float) m, core::DEV_SWITCH, kModLayerSteps);
		std::snprintf(n, sizeof(n), "Modulator %d targets", m + 1);
		set(t[pM(m, M_TARGETS)], n, "Targets", 0.f, 127.f, (float) ((1 << T_LEVEL) | (1 << T_TONE)), core::DEV_NUMBER);
		std::snprintf(n, sizeof(n), "Modulator %d offset", m + 1);
		set(t[pM(m, M_OFFSET)], n, "Offset", -1.f, 1.f, 0.f, core::DEV_BIPOLAR);
	}
	set(t[pG(G_MORPH)], "Morph time", "MORPH", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, false);
	set(t[pG(G_GLIDE)], "Key glide time", "Glide", 0.f, 1.f, 0.3f, core::DEV_DIAL, nullptr, false);
	set(t[pG(G_TUNING)], "Tuning", "Tuning", 0.f, 1.f, 0.f, core::DEV_SWITCH, "scale|partials");
	set(t[pG(G_BREATH)], "Breath (the strip, ENERGY)", "Breath", 0.f, 1.f, 0.5f, core::DEV_PERCENT, nullptr, false);
	set(t[pG(G_ABSORB_SRC)], "Absorb source", "AbsSrc", 0.f, kAbsorbSources - 1.f, 0.f, core::DEV_SWITCH, kAbsorbSteps, false);
	set(t[pG(G_ABSORB_GAIN)], "Absorb level", "AbsLvl", 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, false);
	set(t[pG(G_FREEZE_SIZE)], "Freeze grain size", "FrzGrain", 0.f, 1.f, 0.5f);
	set(t[pG(G_FREEZE_RELEASE)], "Freeze release", "FrzRel", 0.f, 1.f, 0.5f);
	set(t[pG(G_REV_DECAY)], "Reverb decay (top = infinite)", "Decay", 0.f, 1.f, 0.6f);
	set(t[pG(G_REV_SIZE)], "Reverb program", "Program", 0.f, 7.f, 2.f, core::DEV_SWITCH, kRevSteps);
	set(t[pG(G_SHIMMER)], "Shimmer (octave up)", "Shimmer", 0.f, 1.f, 0.2f);
	set(t[pG(G_REV_RETURN)], "Reverb return", "Own Rvb", 0.f, 1.f, 0.6f);
	set(t[pG(G_ECHO_TIME)], "Tape echo rate", core::words::kEchoTim, 0.f, 1.f, 0.35f);
	set(t[pG(G_ECHO_FEEDBACK)], "Tape echo intensity", core::words::kEchoFbk, 0.f, 1.f, 0.35f);
	set(t[pG(G_ECHO_RETURN)], "Tape echo return", core::words::kEchoRet, 0.f, 1.f, 0.25f);
	set(t[pG(G_MASTER)], "Master volume", "Master", 0.f, 1.f, 1.f, core::DEV_DIAL, nullptr, false);  // 2026-10-27: 1.0 by default (+3 dB, measured too low); a patch keeps its own
	set(t[kVoyageOn], "Voyage", "Voyage", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on", false);
	for (int s = 0; s < kVoyageSteps; s++) {
		std::snprintf(n, sizeof(n), "Voyage step %d length", s + 1);
		char sn[9];
		std::snprintf(sn, sizeof(sn), "Len %d", s + 1);
		set(t[kVoyageDur + s], n, sn, 0.f, 1.f, 0.5f, core::DEV_DIAL, nullptr, false);
		std::snprintf(n, sizeof(n), "Voyage step %d atmosphere", s + 1);
		std::snprintf(sn, sizeof(sn), "Step %d", s + 1);
		set(t[kVoyageStep + s], n, sn, 0.f, static_cast<float>(kScenes), s < 4 ? (float) (s + 1) : 0.f, core::DEV_NUMBER, nullptr, false);  // (patterns32) any of the 32
	}
	built = true;
	return t;
}
inline const ParamDef& param(int id) { return paramTable()[id]; }

// --- the controls added with the unified charter (2026-10-25) ------------------------
// Rack params after the table, in this order, never moved: the player's (an
// atmosphere does not hold them), then eight macros a layer (the first eight
// controls of its engine, as Rack params: automated, mapped).
enum Extra { X_PRESSTO, X_VELTO, X_DUCK, X_DUCKREL, X_NOTEIN, X_COUNT };
/// Where the pressure of a pad goes (MOD): SWELL = the note swells (what it
/// always did), or the layer's tone, timbre, send, or nothing.
enum PressTo { PRESS_SWELL, PRESS_TONE, PRESS_TIMBRE, PRESS_SEND, PRESS_OFF, PRESS_COUNT };
/// What the velocity of a pad does to the note it latches: its level, or the
/// speed of its swell (hard = fast).
enum VelTo { VEL_LEVEL, VEL_SWELL, VEL_COUNT };
constexpr int kExtraBase = kParamCount;                  // 209..213
constexpr int kMacros = 8;
constexpr int kMacroBase = kExtraBase + X_COUNT;         // 214..277
constexpr int kRackParams = kMacroBase + kLayers * kMacros;
constexpr int pX(int x) { return kExtraBase + x; }
constexpr int pMacro(int layer, int i) { return kMacroBase + layer * kMacros + i; }

inline const ParamDef* extraTable() {
	static ParamDef t[X_COUNT];
	static qt::Built built{false};
	if (built)
		return t;
	using namespace detail;
	set(t[X_PRESSTO], "Pressure to (swell, tone, timbre, send, off)", core::words::kPressTo, 0.f, PRESS_COUNT - 1.f, PRESS_SWELL, core::DEV_SWITCH,
	    "SWELL|TONE|TIMBRE|SEND|OFF", false);
	set(t[X_VELTO], "Velocity to (the level or the swell of a note)", "Vel to", 0.f, VEL_COUNT - 1.f, VEL_LEVEL, core::DEV_SWITCH, "LEVEL|SWELL",
	    false);
	set(t[X_DUCK], "Duck: the side-chain bus (FORET's kick) lowers BRUME", "Duck", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr, false);
	set(t[X_DUCKREL], "Duck release", "DuckRel", 0.f, 1.f, 0.35f, core::DEV_PERCENT, nullptr, false);
	set(t[X_NOTEIN], "Notes in (V/OCT + GATE, or a driver next door): the layer that plays them", "Notes in", 0.f, kLayers - 1.f, 1.f,
	    core::DEV_SWITCH, "L1|L2|L3|L4|L5|L6|L7|L8", false);
	built = true;
	return t;
}
inline const ParamDef& extraDef(int x) { return extraTable()[x]; }

// --- laws ------------------------------------------------------------------------
/// Swell (attack) of a note: 50 ms to 30 s.
inline float attackSeconds(float x) { return 0.05f * fastd::powF(600.f, x < 0.f ? 0.f : (x > 1.f ? 1.f : x)); }
/// Release of a note: 100 ms to 60 s.
inline float releaseSeconds(float x) { return 0.1f * fastd::powF(600.f, x < 0.f ? 0.f : (x > 1.f ? 1.f : x)); }
/// Morph time in bars of Core's tempo: 0 = a jump, then a quarter of a bar to 64 bars.
inline float morphBars(float x) { return x <= 0.005f ? 0.f : fastd::exp2F(8.f * x - 2.f); }
/// Key glide: 0 to 30 s.
inline float glideSeconds(float x) { return 30.f * x * x; }
/// A modulator's period: 20 minutes at 0, 2 seconds at 1.
inline float modPeriodSeconds(float x) { return 1200.f * fastd::powF(2.f / 1200.f, x < 0.f ? 0.f : (x > 1.f ? 1.f : x)); }
/// A voyage step: 1 to 64 bars.
inline float voyageBars(float x) { return std::round(fastd::exp2F(6.f * (x < 0.f ? 0.f : (x > 1.f ? 1.f : x)))); }
/// Reverb decay: 1 to 60 s, the top 2 % = infinite.
inline bool reverbInfinite(float x) { return x >= 0.98f; }
inline float reverbSeconds(float x) { return reverbInfinite(x) ? 1e5f : 1.f * fastd::powF(60.f, x / 0.98f); }
/// Freeze grains: 50 to 800 ms; release 1 to 60 s.
inline float freezeGrainSeconds(float x) { return 0.05f * core::fast::pow(16.f, x); }  // (r4 perf) fast: rel. error < 2e-6
inline float freezeReleaseSeconds(float x) { return core::fast::pow(60.f, x); }
// (FINAL) The floor of BRUME (BrumeEngine::Fin): 0 = off, the sound of before.
/// LOW CUT of the whole machine: 20 .. 400 Hz.
inline float lowCutHz(float x) { return x <= 0.005f ? 0.f : 20.f * core::fast::pow(20.f, x > 1.f ? 1.f : x); }
/// BASS MONO: the sides high-passed at 60 .. 250 Hz (below it, mono).
inline float bassMonoHz(float x) { return x <= 0.005f ? 0.f : 60.f * core::fast::pow(250.f / 60.f, x > 1.f ? 1.f : x); }
/// Rv Cut: the sends into the echo and the reverb high-passed at 40 .. 800 Hz.
inline float verbCutHz(float x) { return x <= 0.005f ? 0.f : 40.f * core::fast::pow(20.f, x > 1.f ? 1.f : x); }
/// (FINAL) A modulator on the tempo: free (as before), 1 .. 32 bars a cycle.
constexpr int kModSyncSteps = 7;
constexpr int kModSyncBars[kModSyncSteps] = {0, 1, 2, 4, 8, 16, 32};
constexpr const char* kModSyncNames = "free|1 bar|2 bars|4 bars|8 bars|16 bars|32 bars";
/// (FINAL) RACK NRG: what Session's ENERGY does to BRUME: nothing, or the breath (as before).
// (2026-11-17, fix) SOFT: the breath over a quarter of the rack's ENERGY (+/-
// 0.25), the default of a new BRUME and of a patch saved with the OFF of
// before (it left Session's ENERGY without any effect on the drone).
constexpr const char* kRackNrgNames = "OFF|BREATH|SOFT";
constexpr int kRackNrgModes = 3;
constexpr int kRackNrgSoft = 2;
inline float rackNrgDepth(int mode) { return mode == 1 ? 1.f : mode == kRackNrgSoft ? 0.25f : 0.f; }
// LOW CUT of a new BRUME: 80 Hz. (2026-11-17) 120 Hz was tried (rapport
// sortie: the drone sits in the bass's band): Ombre, an octave down, lost
// 12 dB and its body; the -4 dB of the master is kept, the cut stays at 80 Hz
// (LOW CUT, +ESPACE 1/3 encoder 8, for a rack with drums).
// (2026-11-18, fix2, the owner's choice) 30 Hz: Ombre and Aube keep their
// low end (half of Ombre's energy was under 80 Hz); a patch saved with the
// 80 Hz of before takes the 30 Hz of now (instruments/Brume.cpp).
constexpr float kLowCutFresh = 0.1354f;  // 20 * 20^x = 30 Hz
constexpr float kLowCutOld = 0.4628f;    // 80 Hz, the default of 2026-11-17
/// (2026-11-17, fix) The law of SEND, RevLevel, EchoLvl, Shimmer: as before up
/// to `knee` (the factory atmospheres sit there), then climbing to `top` at
/// the end of the knob (they moved the sound by 0.1 to 3 dB over all their travel).
inline float spaceLaw(float x, float knee, float top) {
	x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	if (x <= knee)
		return x;
	float u = (x - knee) / (1.f - knee);
	return x + (top - 1.f) * u * u;
}

// --- the native controls of the engines ----------------------------------------------
struct NativeDef {
	const char* name;   // eight characters, the display
	float min, max, def;
	uint8_t kind;       // core::DeviceKind
	const char* steps;
	bool shown;         // on a Device page (false: BRUME sets it itself, see `why`)
	int old = 0;        // (lot 2612) a switch whose list grew: its entries of before, 0 = none (core/GrownSwitch.hpp)
};
/// A native control as 0..1 (a macro, a lane), and back: a list that grew keeps the places of its entries of before.
inline float nativeNorm(const NativeDef& d, float v) {
	if (d.old > 0)
		return core::grownNorm(static_cast<int>(std::lround(v - d.min)), d.old);
	const float x = d.max > d.min ? (v - d.min) / (d.max - d.min) : 0.f;
	return x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
}
inline float nativeAt(const NativeDef& d, float x) {
	x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	return d.old > 0 ? d.min + static_cast<float>(core::grownIndex(x, d.old, static_cast<int>(d.max - d.min + 1.5f))) : d.min + (d.max - d.min) * x;
}
struct NativeTable {
	const NativeDef* defs;
	int count;          // the engine's own array (index = the engine's param id)
	const char* hidden; // what BRUME sets itself, and why
};

}  // namespace brume
