#pragma once
// SPORE (réitération 2, P1): the NATIVE settings of each family. Pure C++17.
//
// A family is a replica's engine (or SPORE's adapter around it) of which
// the main controls (FILTRE, AMPLI, TONE 1 / TONE 2) reach only a part. Its
// NATIVE settings are up to kNatMax more of that engine's own controls that the
// adapter held fixed until now: the Minimoog's three waves and oscillator 3,
// the DX7's feedback and ratios, Plonk's object, tone, inharmonicity and
// noise, the Taurus' oscillator B and range, the SH-101's noise, sub and
// trigger, the Basimilus' spread, fold and mode... (Bodies.hpp reads them).
//
// Each sound keeps OFFSETS (spore::Son::nat, -1..1 of the setting's travel),
// not values: 0 is the family's own value, the one the adapter always used,
// so that a sound or a patch of before (no "nt" in its text) plays the same,
// sample for sample, and a FAMILY turned leaves no foreign value behind (each
// family reads its offsets from its own default). Shown, locked, aimed by the
// jacks and recorded as their value; the offset is what is stored.
#include "../moteurs/puces/Corps.hpp"  // (2026-12-25, moteurs 5) the names of their steps
#include "Params.hpp"
#include "../../instruments/SlowEnv.hpp"  // (lot 0812H, modules) SLOW of ACID: the seconds of its times
#include "../../core/Pulsar.hpp"  // (lot 0312) PULSAR: the names of its switches
// (lot 2412 moteurs 2) the names of their switches
#include "../moteurs/Plaits.hpp"
#include "../moteurs/Braids.hpp"
#include "../moteurs/Loquelic.hpp"
#include "../moteurs/Manis.hpp"
#include "../moteurs/Cursus.hpp"
#include "../moteurs/Hertz.hpp"
#include "../moteurs/Piston.hpp"
#include "../moteurs/Shifter.hpp"
#include "../moteurs/Cluster.hpp"  // (lot 2412 moteurs 3)
#include "../moteurs/Punk.hpp"
#include "../moteurs/Paroles.hpp"

#include "../racine/Monomachine.hpp"  // (lot 2412 basses) its models' names

namespace spore {

constexpr int kNatMax = 6;

struct NativeInfo {
	const char* name;  // eight characters at most
	float lo, hi, def;
	bool stepped;
	const char* steps;  // stepped: the names, '|' between (nullptr: the number)
	bool draw = true;   // GEN SOUND and MUTATE move it (false: a level, which the level fit of GEN does not see)
	bool secs = false;  // (lot 0812H, modules) a time 0..1 shown in seconds (slowacid::seconds: 10 ms .. 30 s)
	int old = 0;  // (lot 2412 moteurs 3) a list grown at its end: how many it had when sounds were first saved on it (natSpan)
	bool semis = false;  // (relecture) half tones without steps: shown to the hundredth, "+0.07st"
};

struct FamilyNatives {
	int count;
	NativeInfo n[kNatMax];
};

constexpr const char* kMoogWaveSteps = "TRI|SHARK|SAW|SQUARE|WIDE|NARROW";
constexpr const char* kMoogRangeSteps = "LO|32'|16'|8'|4'|2'";

/// The natives of each family (Family order).
constexpr FamilyNatives kFamilyNatives[] = {
	// SUB 808: the 808 bass drum's TONE (held at its middle), the saturation's gain.
	{2, {{"Tone", 0.f, 1.f, 0.5f, false, nullptr}, {"Sat Gain", 1.f, 8.f, 4.f, false, nullptr, false}}},
	// ACID: the 303's VOLUME (its VCA into the output stage); its six knobs are the main ones.
	// (lot 0812H, modules) then SLOW, the module Slow Acid's envelope that RISES
	// while the note lasts (OFF = the 303's own, as before): RISE (rises, then
	// falls when the gate does), CLOSE (upside down: open at rest), the same
	// with the VCA held by it; its RISE and FALL times, its CURVE.
	// (relecture) then ACC DEC, as RACINE's: how long an accented note's envelope takes (50 ms .. 2 s).
	{6,
	 {{"Volume", 0.f, 1.f, 0.75f, false, nullptr, false},
	  {"Slow", 0.f, 4.f, 0.f, true, "OFF|RISE|CLOSE|RISE VCA|CLS VCA", false},
	  {"Rise", 0.f, 1.f, 0.66f, false, nullptr, false, true},
	  {"Fall", 0.f, 1.f, 0.58f, false, nullptr, false, true},
	  {"Curve", -1.f, 1.f, 0.f, false, nullptr, false},
	  {"Acc Dec", 0.f, 1.f, 0.3758f, false, nullptr, false}}},
	// MOOG: the Model D's oscillator bank.
	{6,
	 {{"Osc1 Wav", 0.f, 5.f, 2.f, true, kMoogWaveSteps},
	  {"Osc2 Wav", 0.f, 5.f, 2.f, true, kMoogWaveSteps},
	  {"Osc3 Wav", 0.f, 5.f, 3.f, true, kMoogWaveSteps},
	  {"Osc3 Rng", 0.f, 5.f, 2.f, true, kMoogRangeSteps},
	  {"Osc3 Frq", -1.f, 1.f, 0.f, false, nullptr},
	  {"Noise", 0.f, 1.f, 0.f, false, nullptr}}},
	// REESE: the Super Saw alone (its two knobs are TONE 1 / TONE 2).
	{0, {}},
	// FM: the DX7 voice of two operators (its feedback is operator 6's, off here: not a native).
	{5,
	 {{"Mod Det", 0.f, 14.f, 7.f, true, nullptr},
	  {"Car Crs", 0.f, 7.f, 1.f, true, nullptr, false},
	  {"Mod Fine", 0.f, 99.f, 0.f, true, nullptr},
	  {"Vel Sens", 0.f, 7.f, 3.f, true, nullptr},
	  {"Car Rel", 0.f, 99.f, 45.f, true, nullptr}}},
	// DUB: the Taurus' VARIABLE preset.
	{6,
	 {{"Osc B", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Range", 0.f, 2.f, 0.f, true, "LO|MED|HI", false},
	  {"Pedal", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Loudness", 0.f, 1.f, 1.f, false, nullptr, false},
	  {"Tune", 0.f, 1.f, 0.5f, false, nullptr},
	  // (lot 2412 basses) MINITAUR, what the Taurus' heir adds (oscillator A, B): OFF = the Taurus as before;
	  // Osc B is then its VCO 2 FREQ, -12 to +12 semitones, and PhaseRst its Note Sync.
	  {"Minitaur", 0.f, 5.f, 0.f, true, "OFF|SAW SQR|SQR SAW|SQR SQR|SYNC|SYNC SQR", false}}},
	// PLUCKED: Plonk's object and exciter.
	{6,
	 {{"Object", 0.f, 5.f, 0.f, true, "STRING|BEAM|MARIMBA|DRUM|MEMBRANE|PLATE"},
	  {"R Tone", 0.f, 127.f, 40.f, true, nullptr},
	  {"Inharm", -64.f, 63.f, 0.f, true, nullptr},
	  {"Noise", 0.f, 127.f, 0.f, true, nullptr},
	  {"Low Cut", 0.f, 127.f, 0.f, true, nullptr},
	  {"P.Env", -64.f, 63.f, 0.f, true, nullptr}}},
	// ROLLING: Mangrove's AIR and its CONSTANT switch.
	{3,
	 {{"Air", 0.f, 1.f, 0.62f, false, nullptr},
	  {"Air Amt", 0.f, 1.f, 0.f, false, nullptr},
	  {"Constant", 0.f, 1.f, 0.f, true, "WAVE|FORMANT"}}},
	// SAW: how far TONE 1 detunes (cents at its top).
	{1, {{"Det Max", 0.f, 100.f, 50.f, false, nullptr}}},
	// SQUARE: how narrow TONE 1 takes the pulse.
	{1, {{"PW Max", 0.f, 0.49f, 0.45f, false, nullptr}}},
	// TRI: the level of oscillator 2 (the sine) at the top of TONE 2.
	{1, {{"Sine Lvl", 0.f, 1.f, 0.8f, false, nullptr, false}}},
	// SYNC: the octaves of the sync sweep at the top of TONE 1.
	{1, {{"Sync Oct", 0.f, 5.f, 3.f, false, nullptr}}},
	// SUPERSAW: the Super Saw's MIX (the six side sawtooths).
	{1, {{"SS Mix", 0.f, 127.f, 100.f, false, nullptr}}},
	{0, {}},  // WAVETABLE
	{0, {}},  // SINE
	// BASIC: oscillator 2's detune (cents).
	{1, {{"Detune", 0.f, 30.f, 8.f, false, nullptr}}},
	{0, {}},  // CZ PD
	// WEST: the modulation oscillator's ratio to the note.
	{1, {{"Mod Rat", 0.5f, 4.f, 1.f, false, nullptr}}},
	{0, {}},  // X-MOD
	// MS-20: VCO 2's detune (ratio - 1).
	{1, {{"VCO2 Det", 0.f, 0.03f, 0.0046f, false, nullptr}}},
	// SEM: oscillator 2's detune below the sync.
	{1, {{"Osc2 Det", 0.f, 0.03f, 0.0041f, false, nullptr}}},
	// ODYSSEY: the octaves of VCO 2's sync sweep.
	{1, {{"Sync Oct", 0.f, 4.f, 2.f, false, nullptr}}},
	// PRO-ONE: oscillator B's octave under the note.
	{1, {{"B Octave", 0.f, 2.f, 1.f, true, "-2|-1|0"}}},
	// SH-101: the voice's noise, sub mode and range.
	{3,
	 {{"Noise", 0.f, 1.f, 0.f, false, nullptr},
	  {"Sub Mode", 0.f, 2.f, 0.f, true, "1 OCT|2 OCT|2 PULSE"},
	  {"Range", 0.f, 3.f, 1.f, true, "16'|8'|4'|2'", false}}},
	// MONO/POLY: the spread at the top of TONE 1.
	{1, {{"Spread", 0.f, 0.05f, 0.012f, false, nullptr}}},
	// 2600: VCO 2's level, the detune at the top of TONE 1.
	{2, {{"VCO2 Lvl", 0.f, 1.f, 0.7f, false, nullptr, false}, {"Det Max", 0.f, 0.05f, 0.01f, false, nullptr}}},
	// BASIMILUS: its SPREAD, FOLD and MODE.
	{3,
	 {{"Spread", 0.f, 1.f, 0.f, false, nullptr},
	  {"Fold", 0.f, 1.f, 0.f, false, nullptr},
	  {"Mode", 0.f, 2.f, 0.f, true, "SKIN|LIQUID|METAL"}}},
	// SUBHARM: the mixer (VCO, the two subs) and the wave of the three.
	{3,
	 {{"VCO Lvl", 0.f, 1.f, 0.6f, false, nullptr, false},
	  {"Sub Lvl", 0.f, 1.f, 0.5f, false, nullptr, false},
	  {"Wave", 0.f, 2.f, 2.f, true, "SQUARE|PWM|SAW"}}},
	// DPO: SHAPE, VCO B's FINE (octaves: the ratio of B into A), ANGLE.
	{3,
	 {{"Shape", 0.f, 1.f, 0.5f, false, nullptr},
	  {"B Fine", -0.1f, 0.1f, 0.f, false, nullptr},
	  {"Angle", -1.f, 1.f, 0.f, false, nullptr}}},
	// (SONS3) NEURO: what moves the position, the warp, the multiband distortion.
	{6,
	 {{"Env>Pos", -1.f, 1.f, 0.f, false, nullptr},
	  {"Cut>Pos", 0.f, 1.f, 0.35f, false, nullptr},
	  {"Warp", 0.f, 1.f, 0.f, false, nullptr},
	  {"Dist Mid", 0.f, 1.f, 0.45f, false, nullptr},
	  {"Dist Hi", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Lo Split", 60.f, 400.f, 150.f, false, nullptr}}},
	// (SONS4) BASS GTR: the instrument, the hand, the neck, the palm, the noises, the strings.
	{6,
	 {{"Body", 0.f, 1.f, 0.f, true, "ELEC|UPRIGHT"},
	  {"Play", 0.f, 2.f, 0.f, true, "FINGER|PICK|SLAP"},
	  {"Fret", 0.f, 1.f, 0.f, true, "FRETTED|FRETLESS"},
	  {"Mute", 0.f, 1.f, 0.f, false, nullptr},
	  {"Noise", 0.f, 1.f, 0.4f, false, nullptr},
	  {"Bright", 0.f, 1.f, 0.5f, false, nullptr}}},
	// (v2-spore) SPORE's sources (Sources.hpp).
	// CMOS: the width of the Wasp's pulse (its WIDTH pot), its noise register.
	{2, {{"Pulse W", 0.f, 1.f, 0.6f, false, nullptr}, {"Noise", 0.f, 1.f, 0.f, false, nullptr}}},
	// HYPER: how many oscillators in the stack, the sub an octave under.
	{2, {{"Voices", 3.f, 9.f, 7.f, true, nullptr}, {"Sub", 0.f, 1.f, 0.f, false, nullptr}}},
	// FM HOT: the modulator's ratio (0.5, 1 .. 7), the carrier's own feedback.
	{2, {{"Mod Rat", 0.f, 7.f, 2.f, true, "0.5|1|2|3|4|5|6|7"}, {"Car Fbk", 0.f, 1.f, 0.f, false, nullptr}}},
	// RING: the clock of the sample & hold (on the second oscillator's cycles), the noise into it.
	{2, {{"S&H Div", 1.f, 16.f, 4.f, true, nullptr}, {"Noise", 0.f, 1.f, 0.f, false, nullptr}}},
	// TRAUTO: the second subharmonic (its divisor), its level.
	{2, {{"Sub 2", 2.f, 8.f, 3.f, true, nullptr}, {"Mix 2", 0.f, 1.f, 0.4f, false, nullptr}}},
	// ONDES: the ribbon's vibrato rate, the "palme" (the gong speaker's ring).
	{2, {{"Vib Rate", 3.f, 8.f, 5.5f, false, nullptr}, {"Palme", 0.f, 1.f, 0.f, false, nullptr}}},
	// SYNTHI: the third oscillator's level, the chaos (the loop closed back on the first);
	// (LOT0312, after them) the patch of pins (srcs::kSynthiPatch), the ring modulator's
	// level, the springs' mix, the speed of the trapezoid.
	{6,
	 {{"Osc 3", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Chaos", 0.f, 1.f, 0.f, false, nullptr},
	  {"Patch", 0.f, 7.f, 0.f, true, "X-MOD|RING|BLEEP|DRONE|NOISE|CHAOS|TRAPEZ|RUN"},
	  {"Ring", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Spring", 0.f, 1.f, 0.f, false, nullptr},
	  {"Trapez", 0.f, 1.f, 0.4f, false, nullptr}}},
	// (lot 0312) CHAOS: the system (Rossler, Chua, the logistic map), the smoothing.
	{2, {{"Attract", 0.f, 2.f, 0.f, true, "ROSSLER|CHUA|LOGISTIC"}, {"Smooth", 0.f, 1.f, 0.3f, false, nullptr}}},
	// (lot 0312) PULSAR: as RACINE's (racine/Natives.hpp); the formant FIXED for a voice.
	{6,
	 {{"Mode", 0.f, 1.f, 0.f, true, core::pulsar::kModeSteps},
	  {"Formant", 0.f, 1.f, 1.f, true, core::pulsar::kTrackSteps},
	  {"Window", 0.f, 3.f, 1.f, true, core::pulsar::kWindowSteps},
	  {"Mask", 0.f, 1.f, 0.f, false, nullptr},
	  {"Decay", 0.f, 1.f, 0.4f, false, nullptr},
	  {"Env>Fmt", 0.f, 1.f, 0.3f, false, nullptr}}},
	// (lot 0312) VIRUS, ported from RACINE (its natives as they are there):
	// oscillator 2 (its semitones, its detune, synced, the FM from oscillator 1),
	// the PUNCH of the amplifier, the wave at the left of SHAPE.
	{6,
	 {{"Semi 2", -12.f, 12.f, 0.f, true, nullptr, false},
	  {"Detune", 0.f, 1.f, 0.15f, false, nullptr},
	  {"Sync", 0.f, 1.f, 0.f, true, "OFF|ON"},
	  {"FM Amt", 0.f, 1.f, 0.f, false, nullptr},
	  {"Punch", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Wave", 0.f, 7.f, 1.f, true, "SINE|TRI|ORGAN|HOLLOW|FORMANT|FIFTH|GLASS|SOFT"}}},
	// (lot 0312) WASP, ported from RACINE: the two waveform switches, the pulse's
	// WIDTH, the footage of oscillator 2 against oscillator 1's, the noise, the dividers.
	{6,
	 {{"Wave 1", 0.f, 1.f, 1.f, true, "SAW|PULSE"},
	  {"Wave 2", 0.f, 2.f, 1.f, true, "SAW|SQUARE|OFF"},
	  {"Width", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Foot 2", 0.f, 2.f, 1.f, true, "16'|8'|4'"},
	  {"Noise", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Tuning", 0.f, 1.f, 0.f, true, "WASP|EQUAL"}}},
	// (lot 0312) BYTEBEAT (Bytebeat.hpp): the operator of the formula, the byte
	// flipped, the rhythm against the beat, the DAC's bits, its smoothing.
	{5,
	 {{"Op", 0.f, 4.f, 0.f, true, "OWN|AND|OR|XOR|ADD"},
	  {"Flip", 0.f, 1.f, 0.f, true, "OFF|ON"},
	  {"Rate", 0.f, 4.f, 2.f, true, "1/4|1/2|1|2|4"},
	  {"Bits", 1.f, 8.f, 8.f, true, nullptr},
	  {"Smooth", 0.f, 1.f, 0.35f, false, nullptr}}},
	// (lot0312) THEREMIN: the hand's vibrato (its rate, how late it comes), the
	// tone filter; then what the surface reads (PushSpore.hpp): the octaves the
	// touch strip spans, how hard the pitch is drawn to Core's scale (LIBRE ..
	// CALE), how much the pads' pressure is the volume. Those three are the
	// player's: GEN and MUTATE leave them.
	{6,
	 {{"Vib Rate", 3.f, 8.f, 5.5f, false, nullptr},
	  {"Vib Wait", 0.f, 1.5f, 0.35f, false, nullptr},
	  {"Formant", 0.f, 1.f, 0.4f, false, nullptr},
	  {"Range", 1.f, 3.f, 2.f, true, "1 OCT|2 OCT|3 OCT", false},
	  {"Snap", 0.f, 4.f, 0.f, true, "FREE|SOFT|HALF|FIRM|CALE", false},
	  {"Hand", 0.f, 1.f, 0.85f, false, nullptr, false}}},
	// (lot 0412 rares2) POLIVOKS, KOBOL, XPANDER, ported from RACINE (its natives
	// as they are there: a sound copied keeps its meaning).
	{6,
	 {{"Wave 2", 0.f, 4.f, 1.f, true, "TRI|SAW|SQUARE|PULSE 1|PULSE 2"},
	  {"Foot 2", 0.f, 4.f, 2.f, true, "32'|16'|8'|4'|2'"},
	  {"Tune 2", -1.f, 1.f, 0.1f, false, nullptr},
	  {"X-Mod", 0.f, 1.f, 0.f, false, nullptr},
	  {"Noise", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Mix Lvl", 0.f, 1.f, 0.5f, false, nullptr, false}}},
	{6,
	 {{"Wave 2", -0.5f, 0.5f, 0.f, false, nullptr},
	  {"Semi 2", -12.f, 12.f, 0.f, true, nullptr, false},
	  {"Detune", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Sync", 0.f, 1.f, 0.f, true, "OFF|ON"},
	  {"Env>Wave", 0.f, 1.f, 0.35f, false, nullptr},
	  {"Noise", 0.f, 1.f, 0.f, false, nullptr, false}}},
	{6,
	 {{"Mode", 0.f, 14.f, 3.f, true, "LP 1|LP 2|LP 3|LP 4|HP 1|HP 2|HP 3|BP 2|BP 4|NOTCH|PHASE|HP2+LP1|HP3+LP1|NOT+LP1|PHS+LP1", false},
	  {"Wave 1", 0.f, 6.f, 0.f, true, "SAW|PULSE|TRI|SAW+PLS|SAW+TRI|TRI+PLS|ALL"},
	  {"Wave 2", 0.f, 7.f, 0.f, true, "SAW|PULSE|TRI|SAW+PLS|SAW+TRI|TRI+PLS|ALL|NOISE"},
	  {"Detune", 0.f, 1.f, 0.25f, false, nullptr},
	  {"Sync", 0.f, 1.f, 0.f, true, "OFF|ON"},
	  {"FM", 0.f, 1.f, 0.f, false, nullptr}}},
	// (lot1512 ondebasse) ONDE, as RACINE's: the levels of its mix (onde::bass::Level).
	{6,
	 {{"Osc 1", 0.f, 1.f, 0.8f, false, nullptr, false},
	  {"Osc 2", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Osc 3", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Sub", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Noise", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"MixFold", 0.f, 1.f, 0.f, false, nullptr, false}}},
	// (lot 2412 moteurs) BENJOLIN (core/Benjolin.hpp): the rungler on oscillator 2 and on the filter, the
	// filter swept by oscillator 2, what is heard, the register looped, oscillator 2 free or on the note.
	{6,
	 {{"Run 2", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Run Filt", 0.f, 1.f, 0.25f, false, nullptr},
	  {"Sweep", 0.f, 1.f, 0.2f, false, nullptr},
	  {"Out", 0.f, 4.f, 0.f, true, "PWM|TRI|PULSE|XOR|RUNGLER"},
	  {"Loop", 0.f, 1.f, 0.f, true, "OFF|ON"},
	  {"Clock", 0.f, 1.f, 0.f, true, "FREE|NOTE"}}},
	// (lot 2412 moteurs) SYRINX (racine/Syrinx.hpp): the wiring of the three filters, the two peaks apart, their
	// resonance, the VCOs' wave, VCO 2's interval, the ring (up) or the noise (down).
	{6,
	 {{"Wire", 0.f, 3.f, 1.f, true, "A SERIE|B PARAL|C RING|D SPLIT", false},
	  {"Peak Gap", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Peak Q", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Wave", 0.f, 5.f, 1.f, true, "TRI|SAW|SQUARE|PULSE|SYN SAW|SYN PLS"},
	  {"Detune", 0.f, 1.f, 0.25f, false, nullptr},
	  {"Ring/Noi", -1.f, 1.f, 0.25f, false, nullptr, false}}},
	// (lot 2412 moteurs) SID (racine/Sid.hpp): the wave, voice 3 on voice 1 (sync, ring), voice 3's interval,
	// the response of its filter, the arpeggio at 50 steps a second, how hard the filter is hit.
	{6,
	 {{"Wave", 0.f, 5.f, 2.f, true, "SAW|TRI|PULSE|NOISE|SAW+PLS|TRI+SAW"},
	  {"Mod", 0.f, 3.f, 0.f, true, "OFF|SYNC|RING|SYN+RNG"},
	  {"Voice 3", -24.f, 24.f, -12.f, true, nullptr, false},
	  {"Filter", 0.f, 3.f, 0.f, true, "LP|BP|HP|NOTCH", false},
	  {"Arp", 0.f, 6.f, 0.f, true, "OFF|OCT|FIFTH|MAJOR|MINOR|SUS|2 OCT", false},
	  {"Grit", 0.f, 1.f, 0.3f, false, nullptr}}},
	// (lot 2412 moteurs) OSCAR (racine/Oscar.hpp): the two filters' response, their cutoffs parted, the
	// overdrive, the second note, oscillator 2's detune, the PWM.
	{6,
	 {{"Mode", 0.f, 2.f, 0.f, true, "LP|BP|HP", false},
	  {"Separat", 0.f, 1.f, 0.15f, false, nullptr},
	  {"Overdrv", 0.f, 1.f, 0.25f, false, nullptr},
	  {"Duo", -24.f, 24.f, 0.f, true, nullptr, false},
	  {"Detune", 0.f, 1.f, 0.3f, false, nullptr},
	  {"PWM", 0.f, 1.f, 0.f, false, nullptr}}},
	// (lot 2412 basses) DEVIL (tb303/Voice.hpp DevilFish): the VCO into the filter (a quarter = the 303's own), the
	// speed of the accent's sweep, the accent's decay, the muffler, the feedback doubled, the VCA back into the cutoff.
	// KEY TRK is its Filter Tracking (linear, still two octaves under C4), A DECAY its VEG decay then sustain.
	{6,
	 {{"Overdrv", 0.f, 1.f, 0.35f, false, nullptr, false},
	  {"Sweep", 0.f, 3.f, 0.f, true, "NORMAL|FAST|SLOW|OFF"},
	  {"Acc Dec", 0.f, 1.f, 0.41f, false, nullptr},
	  {"Muffler", 0.f, 2.f, 0.f, true, "OFF|SOFT|HARD", false},
	  {"HiReso", 0.f, 1.f, 0.f, true, "OFF|ON", false},
	  {"Filt FM", 0.f, 1.f, 0.f, false, nullptr}}},
	// (lot 2412 basses) MONOMACH (racine/Monomachine.hpp): its machine, then what each does with them:
	// SAW, PULSE, DDRW a detune and the subs; ENS the chord and its level; SID the wave and ring / sync; FM the
	// fine ratio and the second modulator; VO-6 the whisper and the consonant; the sweep; the bits.
	{5,
	 {{"Model", 0.f, 10.f, 0.f, true, racine::kMonoModelSteps, false},
	  {"Width", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Extra", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Motion", 0.f, 1.f, 0.15f, false, nullptr},
	  {"Bits", 0.f, 1.f, 0.f, false, nullptr, false}}},
	// (lot 2412 basses) MOTHER32 (racine/Mother32.hpp): its filter's response, the width, its LFO on the pitch
	// and on the width, its output patched back into its input.
	{6,
	 {{"VCF", 0.f, 1.f, 0.f, true, "LP|HP", false},
	  {"Width", 0.f, 1.f, 0.2f, false, nullptr},
	  {"LFO Rate", 0.f, 1.f, 0.35f, false, nullptr},
	  {"LFO>Frq", -1.f, 1.f, 0.f, false, nullptr, false},
	  {"LFO>PW", -1.f, 1.f, 0.3f, false, nullptr},
	  {"Feedbk", 0.f, 1.f, 0.f, false, nullptr, false}}},
	// (lot 2412 basses) SUB 37 (racine/Sub37.hpp): MultiDrive, dB an octave, VCO 2 in semitones, its hard sync,
	// the square an octave down, the mixer's feedback.
	{6,
	 {{"MultiDrv", 0.f, 1.f, 0.25f, false, nullptr},
	  {"Slope", 0.f, 3.f, 3.f, true, "6 DB|12 DB|18 DB|24 DB", false},
	  {"Osc2 Frq", -7.f, 7.f, 0.07f, false, nullptr, false, false, 0, true},
	  {"Sync", 0.f, 1.f, 0.f, true, "OFF|ON"},
	  {"Sub", 0.f, 1.f, 0.35f, false, nullptr},
	  {"Feedbk", 0.f, 1.f, 0.f, false, nullptr, false}}},
	// (lot 2412 basses) MBRUTE (racine/MicroBrute.hpp): the Steiner-Parker's response, the Brute Factor, the VCO
	// under the Overtone, the Overtone's place (an octave down to a fifth up), the pulse.
	{6,
	 {{"Mode", 0.f, 3.f, 0.f, true, "LP|BP|HP|NOTCH", false},
	  {"Brute", 0.f, 1.f, 0.15f, false, nullptr, false},
	  {"Mix", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Overtone", 0.f, 1.f, 0.4f, false, nullptr},
	  {"Sub>5th", 0.f, 1.f, 0.f, false, nullptr},
	  {"Width", 0.f, 1.f, 0.2f, false, nullptr}}},
	// (lot 2412 moteurs 2) MACRO (moteurs/Plaits.hpp): the model, HARMONICS, the module's AUX output, the filter contour on TIMBRE and MORPH.
	{5,
	 {{"Model", 0.f, static_cast<float>(moteurs::plaits::kModels - 1), 0.f, true, moteurs::plaits::kModelSteps, true, false, 8},
	  {"Harmo", 0.f, 1.f, 0.4f, false, nullptr},
	  {"Aux", 0.f, 1.f, 0.f, false, nullptr},
	  {"Env>Tim", -1.f, 1.f, 0.25f, false, nullptr},
	  {"Env>Mor", -1.f, 1.f, 0.f, false, nullptr}}},
	// (lot 2412 moteurs 2) MACRO B (moteurs/Braids.hpp): the model, the bits and the rate of the converter, the filter contour on TIMBRE and COLOR.
	{5,
	 {{"Model", 0.f, static_cast<float>(moteurs::braids::kModels - 1), 0.f, true, moteurs::braids::kModelSteps, true, false, 14},
	  {"Bits", 0.f, 6.f, 0.f, true, moteurs::braids::kBitSteps},
	  {"Rate", 0.f, 6.f, 0.f, true, moteurs::braids::kRateSteps},
	  {"Env>Tim", -1.f, 1.f, 0.25f, false, nullptr},
	  {"Env>Col", -1.f, 1.f, 0.f, false, nullptr}}},
	// (lot 2412 moteurs 2) LOQUEL (moteurs/Loquelic.hpp): the algorithm, oscillator A against the note in semitones, the
	// modulation of A by B, the fold, the sync, the filter contour on DAMP.
	{6,
	 {{"Algo", 0.f, 2.f, 0.f, true, moteurs::loquelic::kAlgoSteps},
	  {"Pitch A", -24.f, 36.f, 12.f, true, nullptr, false},
	  {"Mod", 0.f, 1.f, 0.2f, false, nullptr},
	  {"Fold", 0.f, 1.f, 0.1f, false, nullptr},
	  {"Sync", 0.f, 2.f, 0.f, true, moteurs::loquelic::kSyncSteps},
	  {"Env>Dmp", -1.f, 1.f, 0.2f, false, nullptr}}},
	// (lot 2412 moteurs 2) MANIS (moteurs/Manis.hpp): the mode, PROFUNDITY, BASH (the noise, the drift), the decay, the low-pass gate.
	{5,
	 {{"Mode", 0.f, 2.f, 0.f, true, moteurs::manis::kModeSteps},
	  {"Profund", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Bash", -1.f, 1.f, 0.f, false, nullptr},
	  {"Decay", 0.f, 1.f, 1.f, false, nullptr},
	  {"LPF", 0.f, 1.f, 1.f, false, nullptr}}},
	// (lot 2412 moteurs 2) CURSUS (moteurs/Cursus.hpp): the functions, the STRUCTURE and the TILT of the spectrum, EDGE, the fold, the filter contour on CENTER.
	{6,
	 {{"Set", 0.f, 2.f, 0.f, true, moteurs::cursus::kSetSteps},
	  {"Struct", -1.f, 1.f, 0.f, false, nullptr},
	  {"Tilt", -1.f, 1.f, -0.3f, false, nullptr},
	  {"Edge", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Fold", 0.f, 1.f, 0.f, false, nullptr},
	  {"Env>Cen", -1.f, 1.f, 0.2f, false, nullptr}}},
	// (lot 2412 moteurs 2) HERTZ (moteurs/Hertz.hpp): where the modulator goes, its pitch against the note, the shaper, the wave, the filter contour on AMOUNT.
	{5,
	 {{"Dest", 0.f, 3.f, 0.f, true, moteurs::hertz::kDestSteps},
	  {"Mod Pit", -24.f, 36.f, 12.f, true, nullptr, false},
	  {"Shaper", 0.f, 2.f, 0.f, true, moteurs::hertz::kShaperSteps},
	  {"Wave", 0.f, 2.f, 0.f, true, moteurs::hertz::kWaveSteps},
	  {"Env>Amt", -1.f, 1.f, 0.25f, false, nullptr}}},
	// (lot 2412 moteurs 2) PISTON (moteurs/Piston.hpp): the third axis, oscillator 2 and its interval, the unison, the drive, the filter contour on X.
	{6,
	 {{"Z", 0.f, 1.f, 0.f, false, nullptr},
	  {"Osc 2", 0.f, 1.f, 0.f, false, nullptr},
	  {"Pitch 2", -24.f, 24.f, 7.f, true, nullptr, false},
	  {"Unison", 0.f, 1.f, 0.f, false, nullptr},
	  {"Drive", 0.f, 1.f, 0.f, false, nullptr},
	  {"Env>X", -1.f, 1.f, 0.2f, false, nullptr}}},
	// (lot 2412 moteurs 2) SHIFTER (moteurs/Shifter.hpp): how the two are combined, the bank of waves, oscillator 2's ratio, the fold, the echo.
	// (lot 2412 moteurs 3) and the chord of oscillator 1.
	{6,
	 {{"Combo", 0.f, static_cast<float>(moteurs::shifter::kCombos - 1), 1.f, true, moteurs::shifter::kComboSteps, true, false, 8},
	  {"Bank", 0.f, 7.f, 0.f, true, moteurs::ondes::kBankSteps},
	  {"Ratio", 0.f, 15.f, 9.f, true, moteurs::shifter::kRatioSteps, false},
	  {"Fold", 0.f, 1.f, 0.f, false, nullptr},
	  {"Echo", 0.f, 1.f, 0.f, false, nullptr},
	  {"Chord", 0.f, static_cast<float>(moteurs::shifter::kChords - 1), 0.f, true, moteurs::shifter::kChordSteps, false}}},
	// (lot 2412 moteurs 3) CLUSTER (moteurs/Cluster.hpp): the scale, the balance from the lowest to the highest, the FM of the
	// lowest (right) or of the highest (left) on the others, the twist of the phase, the pair of shapers, the detuning.
	{6,
	 {{"Scale", 0.f, static_cast<float>(moteurs::cluster::kScales - 1), 0.f, true, moteurs::cluster::kScaleSteps, false},
	  {"Balance", -1.f, 1.f, -0.5f, false, nullptr},
	  {"Cross", -1.f, 1.f, 0.f, false, nullptr, false},
	  {"Twist", 0.f, 1.f, 0.f, false, nullptr},
	  {"Shape", 0.f, static_cast<float>(moteurs::cluster::kShapes - 1), 0.f, true, moteurs::cluster::kShapeSteps},
	  {"Detune", 0.f, 1.f, 0.2f, false, nullptr, false}}},
	// (lot 2512, circuits) BLIPPOO (moteurs/Blippoo.hpp): the two peaks as harmonics of the note (the second GAP above
	// the first), the second oscillator over the first, a triangle on the other's pitch, the resonator on itself, the
	// runglers that make the peaks leap from harmonic to harmonic.
	{6,
	 {{"Peak", 1.f, 8.f, 2.f, true, nullptr, false},
	  {"Gap", 1.f, 8.f, 3.f, true, nullptr, false},
	  {"Rate 2", 0.f, 1.f, 0.4f, false, nullptr},
	  {"Sweep", 0.f, 1.f, 0.2f, false, nullptr},
	  {"Twist", 0.f, 1.f, 0.15f, false, nullptr},
	  {"Leap", 0.f, 1.f, 0.f, false, nullptr}}},
	// (lot 2512, circuits) PUNK (moteurs/Punk.hpp): the first timer over the note, the undertones kept, the second
	// console in semitones, the filter contour on LENGTH, the little speaker.
	{5,
	 {{"Top", 0.f, 4.f, 2.f, true, moteurs::punk::kTopSteps, false},
	  {"Steps", 0.f, 2.f, 1.f, true, moteurs::punk::kStepSteps, false},
	  {"Detune", -12.f, 12.f, 0.1f, false, nullptr, false, false, 0, true},
	  {"Env>Len", -1.f, 1.f, 0.1f, false, nullptr},
	  {"Speaker", 0.f, 1.f, 0.3f, false, nullptr}}},
	// (lot 2512, circuits) SPELL (moteurs/Lpc.hpp): the words, how a note reads them, their speed, the bits taken from the codes.
	{6,
	 {{"Phrase", 0.f, 15.f, 7.f, true, voix::kPhraseSteps},
	  {"Read", 0.f, 4.f, 0.f, true, moteurs::paroles::kReadSteps, false},
	  {"Speed", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Rough", 0.f, 3.f, 0.f, true, nullptr},
	  {"Breath", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Buzz", 0.f, 1.f, 0.5f, false, nullptr}}},
	// (lot 2512, circuits) MOUTH (moteurs/Sam.hpp): the words, how a note reads them, their speed, the bits, the wrong numbers.
	{6,
	 {{"Phrase", 0.f, 15.f, 6.f, true, voix::kPhraseSteps},
	  {"Read", 0.f, 4.f, 0.f, true, moteurs::paroles::kReadSteps, false},
	  {"Speed", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Bits", 1.f, 6.f, 4.f, true, nullptr, false},
	  {"Bend", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Breath", 0.f, 1.f, 0.f, false, nullptr, false}}},
	// (2026-12-25, moteurs 4) TRAVELER (racine/Traveler.hpp): the high-pass that follows the cutoff, oscillator 2 in
	// semitones, the ring, the noise, the slide into the note, the speed of the two chorus waves.
	{6,
	 {{"HiPass", 0.f, 1.f, 0.35f, false, nullptr},
	  {"Osc2 Frq", -12.f, 12.f, 0.f, false, nullptr, false, false, 0, true},
	  {"Ring", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Noise", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Bend", 0.f, 1.f, 0.f, false, nullptr, false},
	  {"Speed", 0.f, 1.f, 0.35f, false, nullptr}}},
	// (2026-12-25, moteurs 4) CS-30 (racine/Cs30.hpp): what goes into the second filter (both oscillators, oscillator 2
	// alone, the first filter), the mode of each, the second one's place in octaves, the contour on it either way, the ring.
	{6,
	 {{"Route", 0.f, 2.f, 1.f, true, "PAR|SPLIT|SERIES"},
	  {"Mode 1", 0.f, 2.f, 0.f, true, "LP|BP|HP", false},
	  {"Mode 2", 0.f, 2.f, 1.f, true, "LP|BP|HP", false},
	  {"Gap", -4.f, 4.f, 2.4f, false, nullptr, false},
	  {"Env 2", -1.f, 1.f, -0.7f, false, nullptr},
	  {"Ring", 0.f, 1.f, 0.f, false, nullptr, false}}},
	// (2026-12-25, moteurs 5) BUZZER: the ramp of the envelope, the square over it in semitones, how far their
	// periods are apart, the timer's width, the contour on SYNC, the noise.
	{6,
	 {{"Shape", 0.f, 2.f, 0.f, true, puces::Buzzer::kShapes},
	  {"Square", 0.f, 5.f, 1.f, true, puces::Buzzer::kSquares, false},
	  {"Beat", 0.f, 1.f, 0.3f, false, nullptr},
	  {"PWM", 0.f, 1.f, 0.f, false, nullptr},
	  {"Env>Syn", -1.f, 1.f, 0.f, false, nullptr, false},
	  {"Noise", 0.f, 1.f, 0.f, false, nullptr, false}}},
	// (2026-12-25, moteurs 5) FM DAC: the algorithm, the multiples of the three modulators, the feedback, how long
	// the modulators last, their looped envelope (SSG-EG), the contour on INDEX.
	{6,
	 {{"Algo", 0.f, 7.f, 2.f, true, puces::FmDac::kAlgos},
	  {"Ratio", 0.f, 11.f, 0.f, true, puces::FmDac::kRatios, false},
	  {"Feedbk", 0.f, 1.f, 0.55f, false, nullptr},
	  {"Mod Dec", 0.f, 1.f, 0.7f, false, nullptr},
	  {"SSG", 0.f, 3.f, 0.f, true, puces::FmDac::kLoops, false},
	  {"Env>Idx", -1.f, 1.f, 0.2f, false, nullptr}}},
	// (2026-12-25, moteurs 5) RASP: the registers, their pattern, the high-pass (a latch, XORed), the second
	// channel's interval, the bend of the sum, the contour on the latch's phase.
	{6,
	 {{"Shape", 0.f, 6.f, 1.f, true, puces::Rasp::kShapes, false},
	  {"Cycle", 0.f, 2.f, 0.f, true, puces::Rasp::kCycles},
	  {"HiPass", 0.f, 5.f, 1.f, true, puces::Rasp::kHigh, false},
	  {"Interval", 0.f, 5.f, 1.f, true, puces::Rasp::kIntervals, false},
	  {"Crush", 0.f, 1.f, 0.3f, false, nullptr},
	  {"Env>Pha", -1.f, 1.f, 0.3f, false, nullptr}}},
	// (2026-12-25, moteurs 5) CHAIN: which functions, the wave they bend, a low-pass before them, the second
	// wave's multiple, the push off the middle, the contour on DRIVE.
	{6,
	 {{"Algo", 0.f, 7.f, 4.f, true, puces::Chain::kAlgos},
	  {"Source", 0.f, 5.f, 2.f, true, puces::Chain::kSources},
	  {"Damp", 0.f, 1.f, 0.25f, false, nullptr},
	  {"Ratio", 0.f, 7.f, 1.f, true, puces::Chain::kRatios, false},
	  {"Offset", 0.f, 1.f, 0.1f, false, nullptr},
	  {"Env>Drv", -1.f, 1.f, 0.3f, false, nullptr}}},
	// (2026-12-25, moteurs 5) 1 BIT: how the notes share the wire, which notes, the width that falls after the
	// attack, the notes apart, the little loudspeaker, the contour on WIDTH.
	{6,
	 {{"Mode", 0.f, 2.f, 0.f, true, puces::OneBit::kModes},
	  {"Chord", 0.f, 6.f, 1.f, true, puces::OneBit::kChords, false},
	  {"Sweep", 0.f, 1.f, 0.4f, false, nullptr},
	  {"Detune", 0.f, 1.f, 0.3f, false, nullptr, false},
	  {"Speaker", 0.f, 1.f, 0.f, false, nullptr},
	  {"Env>Wid", -1.f, 1.f, 0.2f, false, nullptr}}},
	// (2026-12-25, moteurs 5) GENDY: how many points, the law of their steps, steps a second, what joins them, the
	// period kept to the note, the contour on AMP.
	{6,
	 {{"Points", 0.f, 1.f, 0.6f, false, nullptr},
	  {"Law", 0.f, 4.f, 1.f, true, puces::Gendy::kLaws},
	  {"Speed", 0.f, 1.f, 0.45f, false, nullptr},
	  {"Smooth", 0.f, 1.f, 0.5f, false, nullptr},
	  {"Lock", 0.f, 1.f, 1.f, false, nullptr, false},
	  {"Env>Amp", -1.f, 1.f, 0.2f, false, nullptr}}},
	// (1.3) TB-303 (tb303/Board.hpp): which one plays (LONG for long notes, DEEP opens lower and keeps the bass, WILD
	// is driven and its accents pile up), then VOLUME, SLOW, RISE, FALL and ACC DEC as ACID's.
	{6,
	 {{"Model", 0.f, 3.f, 0.f, true, "REAL|LONG|DEEP|WILD"},
	  {"Volume", 0.f, 1.f, 0.75f, false, nullptr, false},
	  {"Slow", 0.f, 4.f, 0.f, true, "OFF|RISE|CLOSE|RISE VCA|CLS VCA", false},
	  {"Rise", 0.f, 1.f, 0.66f, false, nullptr, false, true},
	  {"Fall", 0.f, 1.f, 0.58f, false, nullptr, false, true},
	  {"Acc Dec", 0.f, 1.f, 0.3758f, false, nullptr, false}}},
};
static_assert(sizeof(kFamilyNatives) / sizeof(kFamilyNatives[0]) == F_COUNT, "kFamilyNatives: one entry per family (lot 0812D)");

inline int natCount(int family) { return kFamilyNatives[clampi(family, 0, F_COUNT - 1)].count; }
inline const NativeInfo& natInfo(int family, int k) {
	static const NativeInfo none = {"", 0.f, 1.f, 0.f, false, nullptr};
	const FamilyNatives& f = kFamilyNatives[clampi(family, 0, F_COUNT - 1)];
	return k >= 0 && k < f.count ? f.n[k] : none;
}
/// (lot 2412 moteurs 3) The travel an offset is a share of: the list's of before when it
/// has grown, so that a sound saved keeps its choice. The new ones are the offsets that
/// fall under the first choice (once held there): one under = the first new one.
inline float natSpan(const NativeInfo& n) { return n.old > 0 ? static_cast<float>(n.old - 1) : n.hi - n.lo; }
/// The value native `k` of `family` plays at offset `off` (-1..1 of its travel; 0 = its default, exactly).
inline float natValue(int family, int k, float off) {
	const NativeInfo& n = natInfo(family, k);
	if (off == 0.f)
		return n.def;
	float v = n.def + off * natSpan(n);
	if (n.old > 0)
		return std::min(n.hi, v < n.lo - 0.5f ? n.lo + static_cast<float>(n.old - 1 + std::lround(n.lo - v)) : clampf(static_cast<float>(std::lround(v)), n.lo, n.lo + natSpan(n)));
	v = clampf(v, n.lo, n.hi);
	return n.stepped ? static_cast<float>(std::lround(v)) : v;
}
/// The offset that plays value `v`.
inline float natOffset(int family, int k, float v) {
	const NativeInfo& n = natInfo(family, k);
	if (n.hi <= n.lo)
		return 0.f;
	v = clampf(v, n.lo, n.hi);
	if (n.old > 0 && v > n.lo + natSpan(n))
		v = 2.f * n.lo + natSpan(n) - v;
	return clampf((v - n.def) / natSpan(n), -1.f, 1.f);
}
/// (lot 2412 accord) The natives that tune an oscillator to the note: MUTATE leaves them where the hand put
/// them, GEN draws an interval (tunedDraw), never a place between two.
inline bool natTunes(int family, int k) {
	return (family == F_DUB && (k == 0 || k == 4)) || (family == F_MOOG && k == 4) || (family == F_DPO && k == 1) || (family == F_POLIVOKS && (k == 2 || k == 3)) || (family == F_SYRINX && k == 4) || (family == F_SYNTHI && k == 1);
}
/// What GEN plays there for the die `a`: the TAURUS' Osc B in unison, a fifth or an octave over oscillator A
/// (taurus::oscBRatio = 1, 1.5, 2; its own middle is 6 semitones up); the others at their default, on the note
/// (the TAURUS' Tune, the Model D's Osc3 Frq, the DPO's B Fine, the POLIVOKS' X-Mod, which sharpens generator 1,
/// the SYNTHI's Chaos, which does as much).
/// (relecture) The SYRINX' Detune and the POLIVOKS' Tune 2 beat by 5 to 20 cents.
inline float tunedDraw(int family, int k, float a) {
	if (family == F_SYRINX)
		return natOffset(family, k, std::cbrt((0.05f + 0.15f * a) / 10.f));  // semitones = 10 x Detune cubed (Syrinx.hpp)
	if (family == F_POLIVOKS && k == 2)
		return natOffset(family, k, 0.05f + 0.15f * a);
	return family == F_DUB && k == 0 ? natOffset(family, k, a < 0.6f ? 0.1053f : (a < 0.75f ? 0.5597f : 0.8938f)) : 0.f;
}
/// (2026-12-26) The offset native `k` starts from: the TAURUS' Osc B never touched is in unison with
/// oscillator A. Its slider has no place of the factory's, and the middle it was given is 6 semitones up:
/// every TAURUS opened by the hand or by Browse was out of key. The Minitaur's middle is the unison: as it is.
inline float natBase(int family, int k, const float* off) {
	return family == F_DUB && k == 0 && off[0] == 0.f && off[5] == 0.f ? natOffset(F_DUB, 0, 0.1053f) : off[k];
}
/// (r2) GEN SOUND: the natives of a family drawn around its own values with
/// `next()` (a die 0..1): a dial within a quarter of its travel either way,
/// a switch moved one time in three; the levels stay (NativeInfo::draw).
template <class Dice>
inline void drawNatives(float* off, int family, Dice&& next) {
	for (int k = 0; k < kNatMax; k++)
		off[k] = 0.f;
	for (int k = 0; k < natCount(family); k++) {
		const NativeInfo& n = natInfo(family, k);
		if (!n.draw)
			continue;
		float a = next(), b = next();
		// (the SYRINX on a SYN wave: Detune is the sweep of the sync, it tunes nothing)
		if (natTunes(family, k) && !(family == F_SYRINX && natValue(family, 3, off[3]) >= 3.5f))
			off[k] = tunedDraw(family, k, a);
		else if (n.stepped)
			off[k] = a < 0.33f ? natOffset(family, k, n.lo + std::floor(b * (natSpan(n) + 0.999f))) : 0.f;
		else
			off[k] = clampf((a - 0.5f) * 0.5f, -1.f, 1.f);
	}
}
/// MUTATE of the sound: the dials moved by up to `amount` x 0.15 of their travel (`r` -1..1).
inline float natMutated(int family, int k, float off, float r, float amount) {
	const NativeInfo& n = natInfo(family, k);
	if (family == F_BYTEBEAT && n.stepped && n.draw && (k == 0 || k == 1) && k < natCount(family)) {
		// (lot 0312) BYTEBEAT's OP and FLIP: thrown a step where the die falls far
		// (|r| over 1 - 0.4 x amount: none at 0, two in five at 1), as MUTATE
		// changes a formula's operators; the other switches stay.
		if (std::fabs(r) <= 1.f - 0.4f * clampf(amount, 0.f, 1.f))
			return off;
		int steps = static_cast<int>(n.hi - n.lo) + 1;
		int v = static_cast<int>(std::lround(natValue(family, k, off) - n.lo));
		v = (v + (r > 0.f ? 1 : steps - 1)) % steps;
		return natOffset(family, k, n.lo + static_cast<float>(v));
	}
	if (!n.draw || n.stepped || k >= natCount(family) || natTunes(family, k))
		return off;
	const float span = n.hi - n.lo;
	if (span <= 0.f)
		return off;
	return clampf(off + r * 0.15f * clampf(amount, 0.f, 1.f), std::max(-1.f, (n.lo - n.def) / span), std::min(1.f, (n.hi - n.def) / span));
}
/// As the display writes it.
inline void natText(int family, int k, float v, char* out, size_t size) {
	const NativeInfo& n = natInfo(family, k);
	if (n.stepped && n.steps) {
		int want = static_cast<int>(std::lround(v - n.lo));
		const char* s = n.steps;
		for (int i = 0; i < want && s; i++) {
			s = std::strchr(s, '|');
			if (s)
				s++;
		}
		if (s) {
			const char* e = std::strchr(s, '|');
			size_t len = e ? static_cast<size_t>(e - s) : std::strlen(s);
			std::snprintf(out, size, "%.*s", static_cast<int>(len), s);
			return;
		}
	}
	if (n.secs) {  // (lot 0812H, modules)
		const float sec = slowacid::seconds(v);
		if (sec < 1.f)
			std::snprintf(out, size, "%dms", static_cast<int>(sec * 1000.f + 0.5f));
		else
			std::snprintf(out, size, "%.1fs", static_cast<double>(sec));
		return;
	}
	if (n.stepped)
		std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
	else if (n.hi - n.lo <= 0.06f)
		std::snprintf(out, size, "%.2f%%", static_cast<double>(v * 100.f));
	else if (n.semis)
		std::snprintf(out, size, "%+.2fst", static_cast<double>(v));
	else if (n.hi - n.lo > 10.f)
		std::snprintf(out, size, "%.0f", static_cast<double>(v));
	else
		std::snprintf(out, size, "%.2f", static_cast<double>(v));
}

}  // namespace spore
