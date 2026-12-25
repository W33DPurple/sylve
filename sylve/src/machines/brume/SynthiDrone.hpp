#pragma once
// (LOT0312) SYNTHI: the EMS Synthi AKS as a BRUME (and FRICHE) engine. The
// whole replica (src/machines/synthi/, a copy of "Desktop/machines vcv/SYNTHI/
// src/dsp", not edited: `make machines-check`; SPORE's family SYNTHI shares
// it): its three oscillators, noise, diode filter, envelope shaper and its
// trapezoid, ring modulator, two springs, two output channels and the 16 x 16
// patchboard of pins between them. Pure C++17, nothing allocated, no Rack
// header.
//
// The column plays it as a drone, a texture or bleeps:
//   * the notes: the first row that sounds tunes oscillator 1 (its FREQUENCY
//     set where the note is: no control voltage), the second oscillator 2;
//     alone, oscillator 2 sits Interval semitones above (a fifth) and Detune
//     cents off. Oscillator 3 runs free (Rate: 0.025 Hz .. 500 Hz, the LFO of
//     the Synthi) or an octave under the note (sub) or on it;
//   * the filter: its FREQUENCY Cutoff octaves above the note (-1 .. +6), its
//     RESPONSE (it rings from 5 on: in tune with the note at whole octaves);
//   * the level: the column's (its pads' envelope and pressure, the louder
//     note) after the output channels, so that BRUME's swell and release
//     shape it; the envelope shaper recycles on its own (Trapez its speed) and
//     only acts where the patch puts it;
//   * TIMBRE and POSITION move the joystick (X, Y), which every patch pins
//     into the filter's frequency (N15) and oscillator 3's (K16): BRUME's
//     modulators and the hand sweep the filter and the LFO;
//   * the layer's SOURCE, when it has one, enters input 1, pinned into the
//     filter (H8).
// The patchboard: a patch of pins (Patch, eight that sound, below) and four
// more pins (Pin 1-4) chosen among holes that make sense musically (kPins).
// X-Mod scales the levels of the rows that modulate (oscillator 3, the
// trapezoid): 0.5 = the patch as written. GEN poses pins, MUTATE moves them
// (genPins, mutatePins): to a neighbouring hole of the list, or one more,
// one less, now and then another patch.
#include "../../core/Quantum.hpp"
#include "../synthi/Synth.hpp"

#include <cmath>
#include <cstdint>

namespace brume {
namespace synthidrone {

enum SynthiN {
	SY_PATCH, SY_XMOD, SY_RATE, SY_CUTOFF, SY_RESP, SY_TRAP, SY_SPRING, SY_STICKX,
	SY_STICKY, SY_PIN1, SY_PIN2, SY_PIN3, SY_PIN4, SY_OSC3, SY_INTVL, SY_DETUNE,
	SY_SHAPE, SY_COLOUR,
	SY_COUNT
};
constexpr int kFreePins = 4;
// (LOT0412 grille) The patchboard by hand (the MATRIX page of the Push): hidden
// natives after the eighteen shown, saved with them (a patch of before: 0 =
// no pin moved by hand, the sound of before). SY_MPATCH: the patch the hand's
// pins were set on, + 1 (0: none); they count only while that patch is
// chosen (another patch = that one as written; back = the hand's pins again).
// SY_MATRIX: 32 numbers, row r's columns A-H at SY_MATRIX + 2r, I-P at
// SY_MATRIX + 2r + 1, three bits a hole (HoleCode): 8^8 - 1 = 16777215, a
// float holds it exactly (and "%.9g" writes it so).
constexpr int SY_MPATCH = SY_COUNT;
constexpr int SY_MATRIX = SY_COUNT + 1;
constexpr int kMatrixWords = 32;
constexpr int SY_ALL = SY_MATRIX + kMatrixWords;
constexpr float kMatrixWordMax = 16777215.f;
/// What the hand did to a hole: left it as the patch has it, emptied it, or put a pin there.
enum HoleCode { HC_PATCH, HC_NONE, HC_WHITE, HC_RED, HC_GREEN, HC_COUNT };
enum PatchId { PT_DRONE, PT_XMOD, PT_RING, PT_BLEEP, PT_WIND, PT_CHAOS, PT_TRAPEZ, PT_RUN, PT_COUNT };
constexpr const char* kPatchSteps = "DRONE|XMOD|RING|BLEEP|WIND|CHAOS|TRAPEZ|RUN";
constexpr const char* kOsc3Steps = "free|sub|note";

/// A pin: a hole of the patchboard (column A..P = 0..15, row 1..16 = 0..15) and its colour.
struct Pin {
	uint8_t col, row, kind;
};
constexpr uint8_t W = synthi::PIN_WHITE, G = synthi::PIN_GREEN;
/// Hole "H7" (column letter, row number as printed on the machine).
constexpr Pin P(char c, int r, uint8_t k = W) { return {static_cast<uint8_t>(c - 'A'), static_cast<uint8_t>(r - 1), k}; }

/// A patch: the dials of the devices it uses (0..10, the machine's) and its pins.
struct PatchDef {
	float o1Shape, o1Sine, o1Ramp;
	float o2Shape, o2Sq, o2Tri;
	float o3Shape, o3Sq, o3Tri, o3Bias;  // o3Bias: added to the Rate's dial (RUN: fast)
	float noise, filter, respBias, ring, envSig, trap, rev;
	float att, on, dec, off;  // the trapezoid's dials at Trapez 0.5
	float trim;               // its level against the others (measured, tests/test_synthi_brume.cpp)
	Pin pin[12];
	int count;
};
// clang-format off
constexpr PatchDef kPatch[PT_COUNT] = {
	// DRONE: the two oscillators held in the filter, oscillator 3 slow on its
	// frequency (and a hair on oscillator 1: the two beat), the trapezoid
	// breathing in it a little, the springs on channel 2.
	{4.f, 7.f, 2.f,  5.f, 0.f, 7.f,  5.f, 0.f, 3.f, 0.f,  0.f, 7.f, 0.f, 0.f, 0.f, 4.f, 7.f,  6.f, 3.f, 6.f, 5.f,  1.f,
	 {P('H', 3), P('H', 4), P('A', 10), P('G', 10), P('C', 14), P('N', 6), P('N', 11, G), P('I', 6, G)}, 8},
	// XMOD: oscillator 1 into oscillator 2's frequency (audio FM), 2 back into 1 (green).
	{5.f, 7.f, 0.f,  6.f, 6.f, 3.f,  5.f, 0.f, 2.f, 0.f,  0.f, 7.f, 0.f, 0.f, 0.f, 3.f, 6.f,  6.f, 3.f, 6.f, 5.f,  0.85f,
	 {P('J', 3), P('I', 4, G), P('H', 3), P('H', 4), P('A', 10), P('G', 10), P('C', 14), P('N', 6)}, 8},
	// RING: oscillators 1 and 2 into the ring modulator (a bell between the
	// notes), the ring into the filter and the springs.
	{5.f, 8.f, 0.f,  5.f, 0.f, 8.f,  5.f, 0.f, 2.5f, 0.f,  0.f, 6.f, 0.f, 7.f, 0.f, 3.f, 7.f,  6.f, 3.f, 6.f, 5.f,  1.05f,
	 {P('E', 3), P('F', 4), P('H', 13), P('A', 10), P('G', 13), P('C', 14), P('N', 6), P('I', 6, G)}, 8},
	// BLEEP: oscillator 3's square jumps the two by octaves, the envelope
	// shaper recycles fast on them (the bleeps), through the filter.
	{5.f, 0.f, 7.f,  6.f, 6.f, 0.f,  5.f, 1.6f, 0.f, 0.f,  0.f, 7.f, 0.5f, 0.f, 8.f, 3.f, 7.f,  0.f, 0.5f, 3.f, 3.f,  1.6f,
	 {P('I', 5), P('J', 5), P('D', 3), P('D', 4), P('H', 12), P('A', 10), P('G', 10), P('C', 14), P('N', 11, G)}, 9},
	// WIND: the noise in the filter ringing on the note, oscillator 3 sweeping
	// it slowly, a little of oscillator 1 under it, the springs breathing.
	{5.f, 2.f, 0.f,  5.f, 0.f, 0.f,  5.f, 0.f, 4.f, 0.f,  6.f, 7.f, 2.5f, 0.f, 0.f, 5.f, 7.f,  7.f, 2.f, 7.f, 6.f,  0.7f,
	 {P('H', 7), P('H', 3), P('A', 10), P('G', 10), P('C', 14), P('N', 6), P('N', 11, G), P('M', 6)}, 8},
	// CHAOS: the three oscillators in a loop (1 into 2, 2 into 3, 3 into 1),
	// the filter back into oscillator 1, the ring of 2 and 3 on channel 2.
	{7.f, 6.f, 0.f,  8.f, 5.f, 3.f,  3.f, 3.f, 0.f, 0.f,  0.f, 6.f, 0.f, 6.f, 0.f, 3.f, 6.f,  6.f, 3.f, 6.f, 5.f,  1.f,
	 {P('J', 3), P('K', 4), P('I', 5, G), P('I', 10, G), P('H', 3), P('H', 4), P('A', 10), P('E', 4), P('F', 5), P('C', 13), P('G', 13), P('C', 14)}, 12},
	// TRAPEZ: the trapezoid cycling slowly into the filter and channel 1's level (it pumps).
	{5.f, 5.f, 5.f,  3.f, 0.f, 6.f,  5.f, 0.f, 0.f, 0.f,  0.f, 7.f, 0.f, 0.f, 0.f, 1.5f, 6.f,  7.f, 2.f, 7.f, 6.f,  1.6f,
	 {P('H', 3), P('H', 4), P('A', 10), P('G', 10), P('C', 14), P('N', 11), P('O', 11)}, 7},
	// RUN: oscillator 3 fast into the two (the trill of "On the Run").
	{5.f, 0.f, 7.f,  5.f, 5.f, 0.f,  5.f, 0.f, 1.f, 3.f,  0.f, 7.f, 0.f, 0.f, 0.f, 3.f, 6.f,  6.f, 3.f, 6.f, 5.f,  0.85f,
	 {P('I', 6), P('J', 6, G), P('H', 3), P('H', 4), P('A', 10), P('G', 10), P('C', 14), P('N', 11, G)}, 8},
};
// clang-format on

/// The holes Pin 1-4 take (0 = none): a pin from a row that modulates into a
/// frequency, a level, the mix of the springs, or an audio row into a device.
/// Grouped by row, so that one place further is often the same source to
/// another destination. Their names: source > destination, F1 F2 F3 the
/// oscillators' frequencies, Ff the filter's, Flt its input, Lv1 Lv2 the
/// channels' levels, Mix the springs' mix, Rg1 Rg2 the ring's inputs; g a
/// green pin (attenuating). `suits`: the patches GEN draws it for (bits of PatchId).
struct FreePin {
	const char* name;
	Pin pin;
	uint8_t suits;
};
constexpr uint8_t kAll = 0xFF;
constexpr uint8_t B(int p) { return static_cast<uint8_t>(1u << p); }
constexpr FreePin kPins[] = {
	{"--", {0, 0, 0}, 0},
	{"O3T>F1g", P('I', 6, G), kAll},                                   // vibrato
	{"O3T>F2g", P('J', 6, G), kAll},
	{"O3T>Ff", P('N', 6), kAll},                                     // the filter swept
	{"O3T>Mix", P('M', 6), kAll},                                     // the springs breathing
	{"O3T>Dec", P('L', 6), B(PT_BLEEP) | B(PT_TRAPEZ)},
	{"O3T>Lv1", P('O', 6), B(PT_DRONE) | B(PT_WIND) | B(PT_RING)},   // tremolo
	{"O3T>Rg2", P('F', 6), B(PT_RING) | B(PT_CHAOS)},
	{"O3S>F1g", P('I', 5, G), B(PT_BLEEP) | B(PT_CHAOS) | B(PT_RUN)},  // trill
	{"O3S>F2g", P('J', 5, G), B(PT_BLEEP) | B(PT_CHAOS) | B(PT_RUN)},
	{"O3S>Ff", P('N', 5), B(PT_BLEEP) | B(PT_RUN) | B(PT_TRAPEZ)},
	{"O3S>Lv2", P('P', 5), B(PT_BLEEP) | B(PT_RUN)},                 // channel 2 gated
	{"O3S>Flt", P('H', 5), B(PT_CHAOS) | B(PT_XMOD)},                // its buzz in the filter
	{"Trp>Ff", P('N', 11), B(PT_DRONE) | B(PT_WIND) | B(PT_TRAPEZ)},
	{"Trp>Ffg", P('N', 11, G), kAll},
	{"Trp>F1g", P('I', 11, G), B(PT_BLEEP) | B(PT_XMOD) | B(PT_TRAPEZ)},  // the swoop
	{"Trp>F2g", P('J', 11, G), B(PT_BLEEP) | B(PT_XMOD) | B(PT_TRAPEZ)},
	{"Trp>F3", P('K', 11), kAll},                                     // the LFO speeds up
	{"Trp>Lv1", P('O', 11), B(PT_DRONE) | B(PT_TRAPEZ) | B(PT_WIND)}, // it pumps
	{"Trp>Lv2", P('P', 11), kAll},
	{"Trp>Mix", P('M', 11), kAll},
	{"Nz>Ffg", P('N', 7, G), kAll},                                  // the filter wanders
	{"Nz>F3", P('K', 7), kAll},                                       // the LFO wanders
	{"Nz>F1g", P('I', 7, G), B(PT_CHAOS) | B(PT_WIND)},              // rough
	{"Nz>Flt", P('H', 7), B(PT_DRONE) | B(PT_WIND) | B(PT_TRAPEZ)},
	{"Nz>Rg1", P('E', 7), B(PT_RING) | B(PT_WIND)},
	{"Nz>Rev", P('G', 7), B(PT_WIND) | B(PT_DRONE)},
	{"Nz>Env", P('D', 7), B(PT_BLEEP)},                               // bursts
	{"O1>F2", P('J', 3), B(PT_XMOD) | B(PT_CHAOS) | B(PT_RING)},     // FM
	{"O1>F2g", P('J', 3, G), kAll},
	{"O1>F3g", P('K', 3, G), B(PT_CHAOS) | B(PT_XMOD)},
	{"O1>Rg1", P('E', 3), B(PT_RING) | B(PT_XMOD)},
	{"O1>Rev", P('G', 3), kAll},
	{"O2>F1g", P('I', 4, G), kAll},
	{"O2>Rg2", P('F', 4), B(PT_RING) | B(PT_XMOD)},
	{"O2>Flt", P('H', 4), B(PT_WIND) | B(PT_TRAPEZ)},
	{"Flt>F1g", P('I', 10, G), B(PT_CHAOS) | B(PT_XMOD)},
	{"Flt>Ffg", P('N', 10, G), B(PT_CHAOS) | B(PT_WIND)},
	{"Flt>Rg1", P('E', 10), B(PT_RING) | B(PT_CHAOS)},
	{"Rg>Flt", P('H', 13), B(PT_RING) | B(PT_CHAOS) | B(PT_XMOD)},
	{"Rg>Ch2", P('C', 13), B(PT_RING) | B(PT_CHAOS)},
	{"Rg>Rev", P('G', 13), kAll},
	{"Rg>Env", P('D', 13), B(PT_BLEEP) | B(PT_RING)},
	{"Rev>F1g", P('I', 14, G), B(PT_CHAOS) | B(PT_WIND)},            // the springs into the pitch
	{"Rev>Flt", P('H', 14), B(PT_DRONE) | B(PT_WIND)},
	{"Env>Rev", P('G', 12), B(PT_BLEEP)},
};
constexpr int kPinCount = static_cast<int>(sizeof(kPins) / sizeof(kPins[0]));
/// The names of the holes for the encoder (built once, from kPins).
inline const char* pinSteps() {
	static char s[kPinCount * 10] = {};
	static qt::Built built{false};
	if (!built) {
		int n = 0;
		for (int i = 0; i < kPinCount; i++) {
			if (i)
				s[n++] = '|';
			for (const char* c = kPins[i].name; *c && n < static_cast<int>(sizeof(s)) - 2; c++)
				s[n++] = *c;
		}
		s[n] = 0;
		built = true;
	}
	return s;
}
inline int pinOf(float v) {
	int i = static_cast<int>(std::lround(v));
	return i < 0 ? 0 : (i >= kPinCount ? kPinCount - 1 : i);
}
inline int patchOf(float v) {
	int i = static_cast<int>(std::lround(v));
	return i < 0 ? 0 : (i >= PT_COUNT ? PT_COUNT - 1 : i);
}

// --- (LOT0412 grille) the hand's pins: a hole's code, the patchboard as it plays ---------
inline int holeWord(int row, int col) { return SY_MATRIX + 2 * row + (col >= 8 ? 1 : 0); }
inline uint32_t wordBits(float w) {
	if (!(w > 0.f))  // 0, a negative, not a number: nothing
		return 0u;
	return w >= kMatrixWordMax ? 16777215u : static_cast<uint32_t>(w);
}
/// What the hand did to hole (row, col): HoleCode (HC_PATCH: nothing).
inline int holeCode(const float* nat, int row, int col) {
	if (row < 0 || row >= synthi::ROWS || col < 0 || col >= synthi::COLS)
		return HC_PATCH;
	int c = static_cast<int>((wordBits(nat[holeWord(row, col)]) >> (3 * (col & 7))) & 7u);
	return c < HC_COUNT ? c : HC_PATCH;
}
inline void setHoleCode(float* nat, int row, int col, int code) {
	if (row < 0 || row >= synthi::ROWS || col < 0 || col >= synthi::COLS)
		return;
	float& w = nat[holeWord(row, col)];
	const int sh = 3 * (col & 7);
	uint32_t v = (wordBits(w) & ~(7u << sh)) | (static_cast<uint32_t>(code >= 0 && code < HC_COUNT ? code : HC_PATCH) << sh);
	w = static_cast<float>(v);
}
/// The pin a code puts (HC_PATCH: -1, the patch's).
inline int pinOfCode(int code) {
	return code == HC_NONE ? synthi::PIN_NONE : code == HC_WHITE ? synthi::PIN_WHITE : code == HC_RED ? synthi::PIN_RED : code == HC_GREEN ? synthi::PIN_GREEN : -1;
}
inline int codeOfPin(int pin) {
	return pin == synthi::PIN_WHITE ? HC_WHITE : pin == synthi::PIN_RED ? HC_RED : pin == synthi::PIN_GREEN ? HC_GREEN : HC_NONE;
}
/// The patch the hand's pins belong to (-1: none).
inline int handPatch(const float* nat) {
	float m = nat[SY_MPATCH];
	return m >= 0.5f && m < PT_COUNT + 0.5f ? static_cast<int>(std::lround(m)) - 1 : -1;
}
/// Any pin moved by hand (for whichever patch).
inline bool anyHand(const float* nat) {
	for (int w = 0; w < kMatrixWords; w++)
		if (wordBits(nat[SY_MATRIX + w]))
			return true;
	return false;
}
/// The hand's pins play: some, and on the patch chosen.
inline bool handCounts(const float* nat) {
	int m = handPatch(nat);
	return m >= 0 && m == static_cast<int>(std::lround(nat[SY_PATCH] < 0.f ? 0.f : (nat[SY_PATCH] > PT_COUNT - 1.f ? PT_COUNT - 1.f : nat[SY_PATCH]))) && anyHand(nat);
}
inline void clearHand(float* nat) {
	nat[SY_MPATCH] = 0.f;
	for (int w = 0; w < kMatrixWords; w++)
		nat[SY_MATRIX + w] = 0.f;
}

/// The names the Push says for a hole (the EMS's words, Handbook p.14-17):
/// the sources (rows 1-16), the destinations (columns A-P), and the short ones
/// of line 4 (eight characters, the column letter first).
constexpr const char* kHoleRowNames[synthi::ROWS] = {"Ch 1 out", "Ch 2 out", "Osc 1", "Osc 2", "Osc 3 sq", "Osc 3 tri", "Noise", "Input 1",
	"Input 2", "Filter", "Trapezoid", "Env", "Ring", "Reverb", "Joystick X", "Joystick Y"};
constexpr const char* kHoleColNames[synthi::COLS] = {"Ch 1", "Meter", "Ch 2", "Env in", "Ring in 1", "Ring in 2", "Reverb in", "Filter in",
	"Osc 1 freq", "Osc 2 freq", "Osc 3 freq", "Decay", "Rev mix", "Filter freq", "Ch 1 level", "Ch 2 level"};
constexpr const char* kHoleColShort[synthi::COLS] = {"A:Ch1", "B:Meter", "C:Ch2", "D:Env", "E:Ring1", "F:Ring2", "G:Revrb", "H:Filtr",
	"I:Osc1F", "J:Osc2F", "K:Osc3F", "L:Decay", "M:RvMix", "N:FiltF", "O:Ch1Lv", "P:Ch2Lv"};
/// The families of the sources, a hue each on the pads.
enum SourceFamily { SF_OUT, SF_OSC, SF_LFO, SF_NOISE, SF_INPUT, SF_DEVICE, SF_ENV, SF_STICK, SF_COUNT };
inline int sourceFamily(int row) {
	static const uint8_t f[synthi::ROWS] = {SF_OUT, SF_OUT, SF_OSC, SF_OSC, SF_LFO, SF_LFO, SF_NOISE, SF_INPUT,
		SF_INPUT, SF_DEVICE, SF_ENV, SF_ENV, SF_DEVICE, SF_DEVICE, SF_STICK, SF_STICK};
	return row >= 0 && row < synthi::ROWS ? static_cast<int>(f[row]) : static_cast<int>(SF_OUT);
}
/// The name of a pin, as the Push says it.
inline const char* pinName(int pin) {
	return pin == synthi::PIN_WHITE ? "white" : pin == synthi::PIN_RED ? "red" : pin == synthi::PIN_GREEN ? "green" : "--";
}

inline float c01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline float cl(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float softC(float x) {  // unity at 0, +-1 from +-3 (as indus::soft)
	if (x > 3.f)
		return 1.f;
	if (x < -3.f)
		return -1.f;
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}

/// The patchboard before the hand: patch `patch`'s pins, the free pins
/// (`pins`, kPins indices), the joystick (TIMBRE, POSITION) and the layer's
/// SOURCE (`src`). `m[row][col]` = synthi::Pin.
inline void basePins(int patch, const int* pins, bool src, uint8_t (*m)[synthi::COLS]) {
	for (int r = 0; r < synthi::ROWS; r++)
		for (int c = 0; c < synthi::COLS; c++)
			m[r][c] = synthi::PIN_NONE;
	const PatchDef& d = kPatch[patch < 0 ? 0 : (patch >= PT_COUNT ? PT_COUNT - 1 : patch)];
	for (int i = 0; i < d.count; i++)
		m[d.pin[i].row][d.pin[i].col] = d.pin[i].kind;
	for (int k = 0; k < kFreePins; k++)
		if (pins[k] > 0 && pins[k] < kPinCount)
			m[kPins[pins[k]].pin.row][kPins[pins[k]].pin.col] = kPins[pins[k]].pin.kind;
	m[synthi::R_STICK_X][synthi::C_FILT_FREQ] = W;
	m[synthi::R_STICK_Y][synthi::C_OSC3] = W;
	if (src)
		m[synthi::R_IN1][synthi::C_FILTER] = W;
}
/// (LOT0412 grille) The patchboard as it plays, from a layer's natives: the
/// base, then the hand's pins when they count (handCounts). The surface draws
/// the pads from it; Synthi::build poses the same.
inline void composePins(const float* nat, bool src, uint8_t (*m)[synthi::COLS], uint8_t (*base)[synthi::COLS] = nullptr) {
	int pins[kFreePins];
	for (int k = 0; k < kFreePins; k++)
		pins[k] = pinOf(nat[SY_PIN1 + k]);
	basePins(patchOf(nat[SY_PATCH]), pins, src, m);
	if (base)
		for (int r = 0; r < synthi::ROWS; r++)
			for (int c = 0; c < synthi::COLS; c++)
				base[r][c] = m[r][c];
	if (!handCounts(nat))
		return;
	for (int r = 0; r < synthi::ROWS; r++)
		for (int c = 0; c < synthi::COLS; c++) {
			int p = pinOfCode(holeCode(nat, r, c));
			if (p >= 0)
				m[r][c] = static_cast<uint8_t>(p);
		}
}
/// (LOT0412 grille) The hand puts pin `pin` (synthi::Pin, PIN_NONE = takes it
/// out) in hole (row, col) of a layer's natives: the code that says it (none
/// where the patch has that already); the hand's pins of another patch go.
inline void handSet(float* nat, bool src, int row, int col, int pin) {
	int patch = patchOf(nat[SY_PATCH]);
	if (handPatch(nat) != patch)
		clearHand(nat);
	nat[SY_MPATCH] = static_cast<float>(patch + 1);
	uint8_t base[synthi::ROWS][synthi::COLS], m[synthi::ROWS][synthi::COLS];
	composePins(nat, src, m, base);
	setHoleCode(nat, row, col, base[row][col] == pin ? HC_PATCH : codeOfPin(pin));
	if (!anyHand(nat))
		nat[SY_MPATCH] = 0.f;  // all back as the patch has them: no hand
}

struct Synthi {
	/// The level of the machine (Rack volts at its outputs) in BRUME's: the
	/// patches at their defaults where the other engines sit (tests).
	static constexpr float kLevel = 0.3f;
	static constexpr float kCrest = 2.45f;
	synthi::Engine eng;
	synthi::Params p;
	synthi::Inputs si;
	synthi::Outputs so;
	float sr = 48000.f;
	float amp = 0.f;
	float hzA = 130.81f, hzB = 0.f;
	// What the pins were built from (rebuilt only when one moves).
	int builtPatch = -1, builtPins[kFreePins] = {-1, -1, -1, -1};
	bool builtSrc = false;
	// (LOT0412 grille) The hand's pins built (only when they count).
	bool builtHand = false;
	float builtWords[kMatrixWords] = {};
	uint16_t handRows = 0;  // the rows the hand put a pin on (their levels lifted)
	// The dials of the notes, worked out again only when a note moves.
	float memoA = -1.f, memoB = -1.f, dialA = 5.f, dialB = 5.f;
	static constexpr int kCtl = 8;
	int ctl = 0;
	const PatchDef* cur = &kPatch[0];
	uint32_t guarded = 0;  // (LOT0412 grille) samples not a number, started again (tests)
	// (LOT0412 grille) The ride of a board by hand: a loop of pins can hold the
	// output at the crest (a square, +7 dB over the loudest patch); its power,
	// followed (up in 5 ms, down in 300 ms), is brought back to kRideRms (the
	// loudest patches' level): the gain down at once, up again in half a
	// second. Only with pins by hand (a patch of before: never, the sound of
	// before to the sample).
	static constexpr float kRideRms = 0.79f;  // volts RMS, -2 dB (the patches: -8.7 .. -2.7 dB)
	float ride = 1.f, rideP = 0.f, rideUp = 1.f, rideDown = 1.f, rideBack = 1.f;

	Synthi() {
		p.ch2Mode = 0;
		p.kbdRealtime = false;
		p.pinLoading = true;
		p.input1 = 7.f;
		p.stickRangeX = p.stickRangeY = 4.f;
	}
	void setSampleRate(float rate) {
		sr = rate;
		eng.setSampleRate(rate);
		const float r = rate > 0.f ? rate : 48000.f;
		rideUp = 1.f - std::exp(-1.f / (0.005f * r));
		rideDown = 1.f - std::exp(-1.f / (0.3f * r));
		rideBack = static_cast<float>(kCtl) / (0.5f * r);
	}
	void reset() {
		eng.reset();
		amp = 0.f;
		ctl = 0;
	}
	void build(int patch, const int* pins, bool src) {
		synthi::Matrix& m = eng.matrix;
		m.clear();
		const PatchDef& d = kPatch[patch];
		for (int i = 0; i < d.count; i++)
			m.set(d.pin[i].row, d.pin[i].col, d.pin[i].kind);
		for (int k = 0; k < kFreePins; k++)
			if (pins[k] > 0)
				m.set(kPins[pins[k]].pin.row, kPins[pins[k]].pin.col, kPins[pins[k]].pin.kind);
		m.set(synthi::R_STICK_X, synthi::C_FILT_FREQ, W);  // the joystick: TIMBRE, POSITION
		m.set(synthi::R_STICK_Y, synthi::C_OSC3, W);
		if (src)
			m.set(synthi::R_IN1, synthi::C_FILTER, W);  // the layer's SOURCE into the filter
		builtPatch = patch;
		for (int k = 0; k < kFreePins; k++)
			builtPins[k] = pins[k];
		builtSrc = src;
		builtHand = false;
	}
	/// (LOT0412 grille) Then the hand's pins, where it put or took one out.
	void buildHand(const float* nat) {
		synthi::Matrix& m = eng.matrix;
		handRows = 0;
		for (int r = 0; r < synthi::ROWS; r++)
			for (int c = 0; c < synthi::COLS; c++) {
				int p = pinOfCode(holeCode(nat, r, c));
				if (p >= 0)
					m.set(r, c, p);
				if (p > 0)
					handRows = static_cast<uint16_t>(handRows | (1u << r));
			}
		builtHand = true;
		for (int w = 0; w < kMatrixWords; w++)
			builtWords[w] = nat[SY_MATRIX + w];
	}
	bool handMoved(const float* nat, bool hand) const {
		if (hand != builtHand)
			return true;
		if (!hand)
			return false;
		for (int w = 0; w < kMatrixWords; w++)
			if (nat[SY_MATRIX + w] != builtWords[w])
				return true;
		return false;
	}
	/// The level a row a pin takes sounds at, even where the patch left it at 0.
	void liftRow(int row, float x) {
		switch (row) {
			case synthi::R_OSC1: lift(p.osc1Sine, 5.f); break;
			case synthi::R_OSC2: lift(p.osc2Tri, 5.f); break;
			case synthi::R_OSC3_SQ: lift(p.osc3Square, 1.6f * x); break;
			case synthi::R_OSC3_TRI: lift(p.osc3Tri, 2.5f * x); break;
			case synthi::R_NOISE: lift(p.noiseLevel, 4.f); break;
			case synthi::R_FILTER: lift(p.filterLevel, 5.f); break;
			case synthi::R_TRAPEZOID: lift(p.envTrapezoid, 2.f * x); break;
			case synthi::R_ENV: lift(p.envSignal, 6.f); break;
			case synthi::R_RING: lift(p.ringLevel, 5.f); break;
			case synthi::R_REVERB: lift(p.reverbLevel, 5.f); break;
			default: break;
		}
	}
	/// A row a free pin takes sounds even where the patch left its level at 0.
	static void lift(float& lvl, float to) { lvl = lvl < to ? to : lvl; }

	/// The dials and the pins for the notes and the natives (every kCtl samples).
	template <class In>
	void control(const In& in, const int* rows, int count) {
		const float* n = in.native;
		float bend = std::exp2(in.pitchCents * (1.f / 1200.f));
		if (count > 0)
			hzA = in.v[rows[0]].hz * bend;
		if (count > 1)
			hzB = in.v[rows[1]].hz * bend;
		else
			hzB = hzA * std::exp2((cl(n[SY_INTVL], -12.f, 24.f) + 0.25f * c01(n[SY_DETUNE])) * (1.f / 12.f));

		int patch = patchOf(n[SY_PATCH]);
		const PatchDef& d = kPatch[patch];
		cur = &d;
		int pins[kFreePins];
		bool moved = patch != builtPatch || in.srcOn != builtSrc;
		for (int k = 0; k < kFreePins; k++) {
			pins[k] = pinOf(n[SY_PIN1 + k]);
			moved = moved || pins[k] != builtPins[k];
		}
		const bool hand = handCounts(n);  // (LOT0412 grille)
		if (moved || handMoved(n, hand)) {
			build(patch, pins, in.srcOn);
			if (hand)
				buildHand(n);
		}

		// The dials.
		float x = 2.f * c01(n[SY_XMOD]);
		float shape = cl(n[SY_SHAPE], -1.f, 1.f) * 4.f;
		p.osc1Shape = cl(d.o1Shape + shape, 0.f, 10.f);
		p.osc1Sine = d.o1Sine;
		p.osc1Ramp = d.o1Ramp;
		p.osc2Shape = cl(d.o2Shape + shape, 0.f, 10.f);
		p.osc2Square = d.o2Sq;
		p.osc2Tri = d.o2Tri;
		p.osc3Shape = d.o3Shape;
		p.osc3Square = cl(d.o3Sq * x, 0.f, 10.f);
		p.osc3Tri = cl(d.o3Tri * x, 0.f, 10.f);
		p.noiseLevel = d.noise;
		p.noiseColour = 10.f * c01(n[SY_COLOUR]);
		p.filterLevel = d.filter;
		p.ringLevel = d.ring;
		p.envSignal = d.envSig;
		p.envTrapezoid = cl(d.trap * x, 0.f, 10.f);
		p.reverbLevel = d.rev;
		p.reverbMix = 10.f * c01(n[SY_SPRING]);
		for (int k = 0; k < kFreePins; k++) {
			if (pins[k] <= 0)
				continue;
			liftRow(kPins[pins[k]].pin.row, x);
		}
		// (LOT0412 grille) A row the hand pinned somewhere sounds too.
		if (hand)
			for (int r = 0; r < synthi::ROWS; r++)
				if ((handRows >> r) & 1)
					liftRow(r, x);
		// The trapezoid: Trapez 0 slow (a cycle of seconds), 1 fast (a flutter).
		float tz = (0.5f - c01(n[SY_TRAP])) * 8.f;
		p.envAttack = cl(d.att + tz, 0.f, 10.f);
		p.envOn = cl(d.on + 0.4f * tz, 0.f, 10.f);
		p.envDecay = cl(d.dec + tz, 0.f, 10.f);
		p.envOff = cl(d.off + tz, 0.f, 9.4f);  // never at "off": it recycles
		// The oscillators on the notes (no control voltage: in tune).
		if (hzA != memoA) {
			memoA = hzA;
			dialA = synthi::osc12DialFor(cl(hzA, 1.f, 10000.f));
		}
		if (hzB != memoB) {
			memoB = hzB;
			dialB = synthi::osc12DialFor(cl(hzB, 1.f, 10000.f));
		}
		p.osc1Freq = dialA;
		p.osc2Freq = dialB;
		int o3 = static_cast<int>(std::lround(n[SY_OSC3]));
		float rate = 10.f * c01(n[SY_RATE]) + d.o3Bias;
		if (o3 >= 1) {  // on the note, or an octave under it
			float hz3 = hzA * (o3 == 1 ? 0.5f : 1.f);
			rate = 10.f * std::log2(cl(hz3, synthi::kOsc3LowHz, synthi::kOsc3HighHz) / synthi::kOsc3LowHz) /
			       std::log2(synthi::kOsc3HighHz / synthi::kOsc3LowHz);
		}
		p.osc3Freq = cl(rate, 0.f, 10.f);
		// The filter: Cutoff octaves above the note, RESPONSE (rings from 5).
		float fc = hzA * std::exp2(-1.f + 7.f * c01(n[SY_CUTOFF]));
		p.filterFreq = cl(5.f + std::log2(fc / synthi::kFilterCentreHz) / synthi::kFilterOctPerDiv, 0.f, 10.f);
		p.filterResponse = cl(7.5f * c01(n[SY_RESP]) + d.respBias, 0.f, 10.f);
		// The joystick: its natives, moved by TIMBRE and POSITION.
		p.stickX = cl(cl(n[SY_STICKX], -1.f, 1.f) + 2.f * (in.timbre - 0.5f), -1.f, 1.f);
		p.stickY = cl(cl(n[SY_STICKY], -1.f, 1.f) + 2.f * (in.position - 0.5f), -1.f, 1.f);
		// The output channels: channel 1 left, channel 2 right as the spread opens.
		p.ch1Level = 8.5f;
		p.ch2Level = 8.f;
		p.ch1Pan = 5.f - 4.f * c01(in.spread);
		p.ch2Pan = 5.f + 4.f * c01(in.spread);
	}

	template <class In>
	void process(const In& in, float& l, float& r) {
		if (in.sampleRate != sr)
			setSampleRate(in.sampleRate);
		// The notes: the first two rows that sound, the louder sets the level.
		int rows[2] = {-1, -1}, count = 0;
		float target = 0.f;
		for (int i = 0; i < 8; i++)
			if (in.v[i].amp > 0.f) {
				if (count < 2)
					rows[count++] = i;
				target = in.v[i].amp > target ? in.v[i].amp : target;
			}
		target = c01(target);
		amp += (target - amp) * (target > amp ? 0.02f : 0.004f);  // no click (the column's own envelope shapes it)
		if (target <= 0.f && amp < 1e-5f) {
			amp = 0.f;
			l = r = 0.f;
			return;  // silent: nothing run
		}
		if (--ctl <= 0) {  // the dials at the control rate (every kCtl samples: CPU)
			ctl = kCtl;
			control(in, rows, count);
		}
		si.in1 = in.srcOn ? 2.5f * (in.srcL + in.srcR) * in.feed : 0.f;
		eng.process(p, si, so);
		// (LOT0412 grille) A loop of pins the hand made (an output back into
		// itself, the filter into its own frequency): the replica limits its
		// stages, but a sample that is not a number starts it again (silent
		// for that sample) rather than reach the mix.
		if (!std::isfinite(so.left) || !std::isfinite(so.right)) {
			eng.reset();
			so.left = so.right = 0.f;
			guarded++;
		}
		float g = kLevel * cur->trim * amp;
		if (builtHand) {  // (LOT0412 grille) the ride (above)
			const float xl = so.left * g, xr = so.right * g;
			const float pw = 0.5f * (xl * xl + xr * xr);
			rideP += (pw - rideP) * (pw > rideP ? rideUp : rideDown);
			if (ctl == kCtl) {  // at the control rate
				const float want = rideP > kRideRms * kRideRms ? std::sqrt(kRideRms * kRideRms / rideP) : 1.f;
				ride += want < ride ? (want - ride) * 0.5f : std::fmin(want - ride, rideBack);
			}
			g *= ride;
		}
		else {
			ride = 1.f;
			rideP = 0.f;
		}
		l = kCrest * softC(so.left * g * (1.f / kCrest));
		r = kCrest * softC(so.right * g * (1.f / kCrest));
	}
};

// --- GEN and MUTATE: pins that sound -----------------------------------------------------
/// GEN: patch `patch` (-1: the one the sound set) and up to three pins drawn among
/// the holes that suit it (`R`: gen::Rng or any with chance / below / uni).
template <class R>
inline void genPins(R& g, float* nat, int patch) {
	if (patch >= 0)
		nat[SY_PATCH] = static_cast<float>(patch % PT_COUNT);
	int pt = patchOf(nat[SY_PATCH]);
	int want = g.below(4);  // 0 .. 3 pins
	for (int k = 0; k < kFreePins; k++)
		nat[SY_PIN1 + k] = 0.f;
	for (int k = 0; k < want; k++) {
		for (int tries = 0; tries < 12; tries++) {
			int i = 1 + g.below(kPinCount - 1);
			if (!(kPins[i].suits & B(pt)))
				continue;
			bool dup = false;
			for (int j = 0; j < k; j++)
				dup = dup || pinOf(nat[SY_PIN1 + j]) == i;
			if (dup)
				continue;
			nat[SY_PIN1 + k] = static_cast<float>(i);
			break;
		}
	}
	nat[SY_XMOD] = cl(0.3f + 0.4f * g.uni(), 0.f, 1.f);
	nat[SY_RATE] = cl(nat[SY_RATE] + 0.2f * (g.uni() - 0.5f), 0.f, 1.f);
	nat[SY_TRAP] = cl(nat[SY_TRAP] + 0.3f * (g.uni() - 0.5f), 0.f, 1.f);
}
/// MUTATE: one pin moves to a hole one or two places away in the list (the same
/// source, another destination, mostly), or one is posed, or taken out; far
/// (amount over 0.7), now and then another patch. True when a pin moved.
template <class R>
inline bool mutatePins(R& g, const float* anchor, float* nat, float amount) {
	if (!g.chance(0.25f + 0.5f * amount))
		return false;
	int k = g.below(kFreePins);
	int was = pinOf(anchor[SY_PIN1 + k]);
	int pt = patchOf(anchor[SY_PATCH]);
	if (amount > 0.7f && g.chance(0.25f)) {
		nat[SY_PATCH] = static_cast<float>((pt + 1 + g.below(PT_COUNT - 1)) % PT_COUNT);
		return true;
	}
	if (was == 0) {
		for (int tries = 0; tries < 12; tries++) {
			int i = 1 + g.below(kPinCount - 1);
			if (kPins[i].suits & B(pt)) {
				nat[SY_PIN1 + k] = static_cast<float>(i);
				return true;
			}
		}
		return false;
	}
	if (g.chance(0.2f)) {
		nat[SY_PIN1 + k] = 0.f;
		return true;
	}
	int step = 1 + g.below(2);
	int to = was + (g.chance(0.5f) ? step : -step);
	to = to < 1 ? 1 + (1 - to) : (to >= kPinCount ? kPinCount - 1 - (to - (kPinCount - 1)) : to);
	nat[SY_PIN1 + k] = static_cast<float>(to < 1 ? 1 : to);
	return true;
}

}  // namespace synthidrone
}  // namespace brume
