#pragma once
// FORÊT — the voices made from the library's own circuits (2026-11-03, "plus
// de sons"). Pure C++17, no Rack dependency (tests/test_foret_variants.cpp).
//
// Each one is a voice of the library (lib/Instruments.hpp) or of the ACOUSTIC
// family played with a character of its own, so that it is another sound and
// not the same voice with its knobs elsewhere:
//   - its controls set where the character wants them: a FREE control is the
//     track's knob around the character's value (the knob at 0.5, where every
//     voice starts, gives the character; 0 and 1 half the travel below and
//     above), a FIXED one is the character's and is not shown (the voice has
//     fewer controls, its pages say "--" there);
//   - an octave shift of the pitch (on top of TUNE, as the TUNE jack does);
//   - after the circuit: a high-pass and a low-pass (12 dB, Q 0.7), a gate (an
//     exponential fade from the strike: a closed hat out of a cymbal), a soft
//     drive, a gain that brings it to the level of the others.
// The circuit itself is the library's, unchanged (CircuitLayer, Library.hpp,
// runs it with the mapped controls and shapes what comes out).
//
// They come after NONE in the VOICE list (Library.hpp): the voices of before
// keep their numbers, an old patch sounds as it did. Their order here is
// their number: new ones go at the end.
#include <cmath>
#include <cstdint>

namespace foret {
namespace variant {

/// The fine families (Families.hpp SoundFamily, which comes later: the
/// numbers are checked there).
enum Sound : int8_t { V_KICK, V_CLAP, V_SNARE, V_CH, V_OH, V_CYMBAL, V_TOM, V_CONGA, V_RIM, V_CLAVE,
                      V_COWBELL, V_WOOD, V_SHAKER, V_TAMB, V_METAL, V_HAND, V_TONAL, V_BASS, V_FX };
/// A hat for the chokes: a closed one chokes the open ones of the other tracks.
enum Hat : int8_t { H_NO, H_CLOSED, H_OPEN };

/// One voice. `set`: the character's value of each of the ten controls
/// (TUNE, DECAY, CTRL 1, CTRL 2, CTRL 5..10); `fixed`: a bit a control that
/// the knob does not move (hidden). `tuneSpan`: how far the TUNE knob moves
/// TUNE (1 = its whole travel, the others always 1).
struct Def {
	const char* name;      // eight characters at most
	const char* longName;  // the panel, the guide
	int base;              // lib::Instrument (or an ACOUSTIC instrument number)
	int8_t sound;          // Sound
	int8_t hat;            // Hat
	uint16_t fixed;
	float set[10];
	float tuneSpan;
	float octave;          // added to the pitch
	float hp, lp;          // Hz, 0 = none
	float gate;            // seconds (time constant), 0 = none
	float drive;           // 0 = none
	float gain;
	int8_t decayTo = -1;   // the DECAY knob moves this control instead (its own then fixed at `set`), -1 = DECAY itself
};

constexpr uint16_t F(int i) { return static_cast<uint16_t>(1u << i); }
/// Every control past the first two fixed (a voice that shows TUNE and DECAY only).
constexpr uint16_t kOnlyTwo = 0x3FC;

// The circuits, by their numbers in lib::Instrument (Instruments.hpp; checked
// in Library.hpp).
constexpr int B808_BD = 1, B808_SD = 2, B808_CP = 11, B808_MA = 12, B808_CB = 13, B808_CY = 14, B808_OH = 15, B808_CH = 16;
constexpr int B909_BD = 17, B909_SD = 18, B909_LT = 19, B909_RS = 22, B909_CP = 23;
constexpr int B78_BD = 24, B78_SD = 25, B78_MA = 32;
constexpr int B606_CY = 42, B606_OH = 43, B606_CH = 44;
constexpr int BSYN_FM = 45, BSYN_DRUM = 46;

// DRUM SYNTH: TUNE (20 Hz x 2^(5 t)), DECAY, BEND, NOISE, B.TIME, DRIVE, TONE, N.COLOR, N.DECAY, SNAP.
// FM DRUM: TUNE (27.5 Hz x 2^(5 t)), DECAY, INDEX, RATIO, P.DEPTH, P.TIME, FEEDBACK, I.DECAY.
constexpr Def kDefs[] = {
	// --- kicks ---
	// (28/12) TONE of the three 808s and ATTACK of the two 909s are fixed: the click they colour is under the low-pass
	// or the drive (0.4 dB at most for a quarter turn).
	{"PSY KICK", "PSY KICK (drum synth, short, driven)", BSYN_DRUM, V_KICK, H_NO, F(3) | F(4) | F(6) | F(7) | F(8) | F(9),
	 {0.215f, 0.40f, 0.60f, 0.f, 0.20f, 0.50f, 0.50f, 0.5f, 0.10f, 0.60f}, 0.3f, 0.f, 25.f, 0.f, 0.f, 0.f, 1.f},
	{"PSY LONG", "PSY LONG (drum synth, the kick-bass)", BSYN_DRUM, V_KICK, H_NO, F(3) | F(4) | F(6) | F(7) | F(8) | F(9),
	 {0.20f, 0.58f, 0.50f, 0.f, 0.28f, 0.60f, 0.42f, 0.5f, 0.10f, 0.40f}, 0.3f, 0.f, 22.f, 0.f, 0.f, 0.f, 1.f},
	{"FOREST K", "FOREST KICK (808, soft and round)", B808_BD, V_KICK, H_NO, F(2),
	 {0.40f, 0.42f, 0.15f, 0.20f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 0.f, 1800.f, 0.f, 0.f, 1.15f},
	{"RUMBLE K", "RUMBLE KICK (909, long, driven, dark)", B909_BD, V_KICK, H_NO, F(3),
	 {0.30f, 0.50f, 0.50f, 0.50f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, -0.15f, 0.f, 350.f, 0.f, 2.5f, 1.29f},
	{"TEKPUNCH", "TECHNO PUNCH (909, short, hard attack)", B909_BD, V_KICK, H_NO, F(3),
	 {0.55f, 0.21f, 0.25f, 0.90f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 35.f, 0.f, 0.f, 1.2f, 0.967f},
	{"DUB KICK", "DUB KICK (808, low, round)", B808_BD, V_KICK, H_NO, F(2),
	 {0.30f, 0.62f, 0.30f, 0.35f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, -0.1f, 0.f, 700.f, 0.f, 0.f, 0.8f},
	{"FM KICK", "FM KICK (FM drum, pitch drop)", BSYN_FM, V_KICK, H_NO, F(4) | F(5) | F(6) | F(7),
	 {0.12f, 0.38f, 0.30f, 0.45f, 0.55f, 0.15f, 0.10f, 0.12f, 0.5f, 0.5f}, 0.3f, 0.f, 25.f, 0.f, 0.f, 0.f, 1.f},
	{"HARDKICK", "HARD KICK (drum synth, very driven)", BSYN_DRUM, V_KICK, H_NO, F(3) | F(4) | F(6) | F(7) | F(8) | F(9),
	 {0.24f, 0.38f, 0.75f, 0.10f, 0.16f, 0.90f, 0.75f, 0.70f, 0.10f, 0.90f}, 0.3f, 0.f, 30.f, 0.f, 0.f, 0.f, 0.9f},
	{"LOFI K", "LOFI KICK (CR-78, dull, saturated)", B78_BD, V_KICK, H_NO, 0,
	 {0.45f, 0.60f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 30.f, 900.f, 0.f, 1.5f, 1.f},
	{"CLICK K", "CLICK KICK (drum synth, minimal)", BSYN_DRUM, V_KICK, H_NO, F(3) | F(4) | F(6) | F(7) | F(8) | F(9),
	 {0.30f, 0.22f, 1.00f, 0.f, 0.08f, 0.30f, 0.95f, 0.5f, 0.10f, 1.00f}, 0.3f, 0.f, 30.f, 0.f, 0.f, 0.f, 1.f},
	// --- bass ---
	{"SUB 808", "SUB 808 (808 kick, long, low)", B808_BD, V_BASS, H_NO, F(2),
	 {0.35f, 0.97f, 0.10f, 0.10f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, -0.25f, 0.f, 400.f, 0.f, 0.f, 0.75f},
	{"SUB SINE", "SUB SINE (drum synth, a long sine)", BSYN_DRUM, V_BASS, H_NO, F(3) | F(4) | F(6) | F(7) | F(8) | F(9),
	 {0.20f, 0.75f, 0.10f, 0.f, 0.30f, 0.15f, 0.30f, 0.5f, 0.10f, 0.f}, 0.3f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f},
	// --- closed hats ---
	{"TIGHT CH", "TIGHT CH (808 hat, tight, bright)", B808_CH, V_CH, H_CLOSED, 0,
	 {0.75f, 0.20f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 6000.f, 0.f, 0.035f, 0.f, 1.703f},
	{"METAL CH", "METAL CH (808 cymbal, gated)", B808_CY, V_CH, H_CLOSED, 0,
	 {0.80f, 0.f, 0.20f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 3000.f, 0.f, 0.06f, 0.f, 1.756f},
	{"DARK CH", "DARK CH (606 hat, low-passed)", B606_CH, V_CH, H_CLOSED, 0,
	 {0.30f, 0.50f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 0.f, 5500.f, 0.08f, 0.f, 2.30f},
	{"NOISE CH", "NOISE CH (drum synth, white noise)", BSYN_DRUM, V_CH, H_CLOSED, 0x3FF & ~(F(1) | F(7)),
	 {0.f, 0.f, 0.f, 1.f, 0.30f, 0.f, 0.f, 0.95f, 0.15f, 0.f}, 1.f, 0.f, 7000.f, 0.f, 0.f, 0.f, 2.f, 8},
	{"FM HAT", "FM HAT (FM drum, metallic tick)", BSYN_FM, V_CH, H_CLOSED, F(2) | F(3) | F(4) | F(5) | F(6) | F(7),
	 {0.85f, 0.02f, 0.90f, 0.93f, 0.f, 0.30f, 0.70f, 0.30f, 0.5f, 0.5f}, 0.3f, 0.f, 3500.f, 0.f, 0.f, 0.f, 1.2f},
	{"TICK CH", "TICK CH (808 hat, a tick)", B808_CH, V_CH, H_CLOSED, 0,
	 {0.85f, 0.f, 0.60f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 9000.f, 0.f, 0.012f, 0.f, 3.436f},
	// --- open hats ---
	{"DARK OH", "DARK OH (808 open hat, low)", B808_OH, V_OH, H_OPEN, 0,
	 {0.30f, 0.65f, 0.50f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 0.f, 6500.f, 0.f, 0.f, 0.96f},
	{"SIZZ OH", "SIZZLE OH (606 open hat, long)", B606_OH, V_OH, H_OPEN, 0,
	 {0.65f, 0.85f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 7000.f, 0.f, 0.f, 0.f, 1.567f},
	{"METAL OH", "METAL OH (808 cymbal, short)", B808_CY, V_OH, H_OPEN, 0,
	 {0.80f, 0.15f, 0.30f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 3000.f, 0.f, 0.25f, 0.f, 1.718f},
	{"NOISE OH", "NOISE OH (drum synth, noise)", BSYN_DRUM, V_OH, H_OPEN, 0x3FF & ~(F(1) | F(7)),
	 {0.f, 0.f, 0.f, 1.f, 0.30f, 0.f, 0.f, 0.85f, 0.45f, 0.f}, 1.f, 0.f, 5000.f, 0.f, 0.f, 0.f, 1.6f, 8},
	{"PSY OH", "PSY OH (808 open hat, bright, short)", B808_OH, V_OH, H_OPEN, 0,
	 {0.70f, 0.35f, 0.65f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 8000.f, 0.f, 0.f, 0.f, 2.904f},
	// --- snares ---
	{"PSY SNR", "PSY SNARE (909, bright, snappy)", B909_SD, V_SNARE, H_NO, 0,
	 {0.60f, 0.20f, 0.70f, 0.80f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 180.f, 0.f, 0.f, 0.f, 1.09f},
	{"DUB SNR", "DUB SNARE (808, long, soft)", B808_SD, V_SNARE, H_NO, 0,
	 {0.42f, 0.70f, 0.40f, 0.65f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 0.f, 6000.f, 0.f, 0.f, 0.823f},
	{"SYN SNR", "SYNTH SNARE (drum synth, tone and noise)", BSYN_DRUM, V_SNARE, H_NO, F(4) | F(5) | F(6) | F(7) | F(9),
	 {0.47f, 0.18f, 0.35f, 0.90f, 0.12f, 0.30f, 0.60f, 0.60f, 0.40f, 0.60f}, 0.3f, 0.f, 120.f, 0.f, 0.f, 0.f, 1.f},
	{"LOFI SN", "LOFI SNARE (CR-78, dull, saturated)", B78_SD, V_SNARE, H_NO, 0,
	 {0.45f, 0.50f, 0.60f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 0.f, 3500.f, 0.f, 2.f, 1.f},
	// --- claps ---
	{"BIG CLAP", "BIG CLAP (909, wide, long)", B909_CP, V_CLAP, H_NO, 0,
	 {0.45f, 0.75f, 0.80f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 300.f, 0.f, 0.f, 0.f, 1.f},
	{"TIGHT CP", "TIGHT CLAP (808, short, bright)", B808_CP, V_CLAP, H_NO, 0,
	 {0.60f, 0.15f, 0.25f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 900.f, 0.f, 0.f, 0.f, 1.3f},
	{"DARK CP", "DARK CLAP (808, low-passed)", B808_CP, V_CLAP, H_NO, 0,
	 {0.35f, 0.50f, 0.55f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 0.f, 2200.f, 0.f, 0.f, 0.951f},
	// --- toms ---
	{"PSY TOM", "PSY TOM (drum synth, bent)", BSYN_DRUM, V_TOM, H_NO, F(3) | F(4) | F(6) | F(7) | F(8) | F(9),
	 {0.37f, 0.42f, 0.55f, 0.f, 0.32f, 0.35f, 0.60f, 0.5f, 0.10f, 0.30f}, 0.3f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f},
	{"DEEP TOM", "DEEP TOM (909 low tom, an octave down)", B909_LT, V_TOM, H_NO, 0,
	 {0.30f, 0.64f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, -0.5f, 0.f, 0.f, 0.f, 0.f, 1.f},
	{"FM TOM", "FM TOM (FM drum)", BSYN_FM, V_TOM, H_NO, F(4) | F(5) | F(6) | F(7),
	 {0.30f, 0.42f, 0.25f, 0.55f, 0.30f, 0.30f, 0.f, 0.20f, 0.5f, 0.5f}, 0.3f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f},
	// --- cymbals ---
	{"RIDE", "RIDE (808 cymbal, bright, high-passed)", B808_CY, V_CYMBAL, H_NO, 0,
	 {0.62f, 0.55f, 0.75f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 2500.f, 0.f, 0.f, 0.f, 1.195f},
	{"FM RIDE", "FM RIDE (FM drum, bell and wash)", BSYN_FM, V_CYMBAL, H_NO, F(3) | F(4) | F(5) | F(6) | F(7),
	 {0.95f, 0.62f, 0.60f, 0.98f, 0.f, 0.30f, 0.35f, 0.55f, 0.5f, 0.5f}, 0.3f, 0.f, 2000.f, 0.f, 0.f, 0.f, 0.45f},  // (v10) 0.8: -12.4 LUFS, over every kick
	{"DARK CYM", "DARK CYMBAL (606 cymbal, long, low-passed)", B606_CY, V_CYMBAL, H_NO, 0,
	 {0.35f, 1.f, 0.20f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 0.f, 6000.f, 1.4f, 0.f, 1.925f},  // (v10) 1.5: -11.3 LUFS, the loudest sound of the library; (lot 25) a fall of 1.4 s: at 75 % still 3 s after the hit, it never left the mix
	// --- shakers ---
	{"TIGHT SH", "TIGHT SHAKER (808 maracas, gated)", B808_MA, V_SHAKER, H_NO, 0,
	 {0.70f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 4000.f, 0.f, 0.04f, 0.f, 1.5f},
	{"SOFT SH", "SOFT SHAKER (CR-78 maracas, low-passed)", B78_MA, V_SHAKER, H_NO, 0,
	 {0.40f, 0.60f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 0.f, 6000.f, 0.f, 0.f, 2.9f},
	// --- percussion ---
	{"PSY RIM", "PSY RIM (909 rim, high)", B909_RS, V_RIM, H_NO, 0,
	 {0.70f, 0.30f, 0.60f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 1200.f, 0.f, 0.f, 0.f, 1.921f},
	{"FM WOOD", "FM WOOD (FM drum, a log)", BSYN_FM, V_WOOD, H_NO, F(4) | F(5) | F(6) | F(7),
	 {0.75f, 0.10f, 0.35f, 0.75f, 0.10f, 0.10f, 0.f, 0.05f, 0.5f, 0.5f}, 0.3f, 0.f, 200.f, 0.f, 0.f, 0.f, 1.f},
	{"DUB BELL", "DUB BELL (808 cowbell, long, dark)", B808_CB, V_COWBELL, H_NO, 0,
	 {0.40f, 0.70f, 0.50f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 1.f, 0.f, 0.f, 2500.f, 0.f, 0.f, 1.3f},
	{"PSY ZAP", "PSY ZAP (drum synth, a long sweep)", BSYN_DRUM, V_FX, H_NO, F(3) | F(4) | F(6) | F(7) | F(8) | F(9),
	 {0.55f, 0.20f, 1.f, 0.f, 0.50f, 0.40f, 0.80f, 0.5f, 0.10f, 0.f}, 0.3f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f},
};
constexpr int kVariants = sizeof(kDefs) / sizeof(kDefs[0]);

/// How far the TUNE knob moves TUNE: `tuneSpan`, within the travel (the
/// whole knob stays on the circuit's TUNE, never clamped: SCALE's law holds
/// from one end to the other).
constexpr float tuneSpanOf(const Def& d) {
	float room = 2.f * (d.set[0] < 1.f - d.set[0] ? d.set[0] : 1.f - d.set[0]);
	return d.tuneSpan < room ? d.tuneSpan : room;
}
/// A voice with a definite pitch (SCALE can put it in Core's key, Scale.hpp):
/// the kicks, the basses, the toms, congas, wood and claves, TUNE free.
constexpr bool pitchedSound(const Def& d) {
	return !(d.fixed & F(0)) && (d.sound == V_KICK || d.sound == V_BASS || d.sound == V_TOM || d.sound == V_CONGA || d.sound == V_WOOD || d.sound == V_CLAVE);
}

/// The controls of a track as the circuit of voice `d` plays them: a free
/// control is the character's value when its knob is in the middle and the
/// ends of the circuit's at its ends (28/12: it was moved by as much as the
/// knob and stopped at 0 or 1, so half of the travel did nothing where the
/// character is near an end: SUB 808 DECAY, TICK CH TONE), a fixed one the
/// character's; `octave` on the pitch. TUNE keeps its straight law (Scale.hpp).
template <typename Controls>
inline Controls mapped(const Controls& c, const Def& d) {
	auto one = [&](int i, float knob) {
		if (d.decayTo >= 0 && i == 1)
			return d.set[1];  // DECAY moves another control
		if (d.decayTo >= 0 && i == d.decayTo)
			knob = c.decay;
		else if (d.fixed & F(i))
			return d.set[i];
		float v = i == 0 ? d.set[0] + (knob - 0.5f) * tuneSpanOf(d)
			: knob < 0.5f ? d.set[i] * 2.f * knob : d.set[i] + (1.f - d.set[i]) * (2.f * knob - 1.f);
		return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
	};
	Controls m = c;
	m.round = d.base == B808_BD;
	m.tune = one(0, c.tune);
	m.decay = one(1, c.decay);
	m.c1 = one(2, c.c1);
	m.c2 = one(3, c.c2);
	for (int i = 0; i < 6; i++)
		m.x[i] = one(4 + i, c.x[i]);
	m.pitch = c.pitch + d.octave;
	return m;
}

}  // namespace variant
}  // namespace foret
