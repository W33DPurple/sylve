#pragma once
// SPORE: the table of the controls. Pure C++17, no Rack header.
//
// The Rack module configures one param per entry, with the same id; the
// engine, the surface, the Device pages, the factory patches, the tests and the
// render tool read the same table, so that an id means the same control
// everywhere. Ids are in saved patches: add at the end, never move.
//
// A patch holds two sounds, A and B, of 32 controls each, in the same order,
// then 17 controls that belong to the whole machine, then (added later, at the
// end) the LFO of each sound, six controls for A then six for B:
//
//   sound A   0-7  FILTER  Cutoff Reso EnvAmt Decay Accent Drive SubLvl Glide
//             8-15 BODY    Family Tone1 Tone2 Filter KeyTrk Snap Octave PhaseRst
//            16-23 AMP     Attack ADecay Sustain Release FAttack FSustn Vel>Acc BodyLvl
//            24-31 SUB     SubWave SubOct SubGlide X-Over DrvPos Tune Press Level
//   sound B  32-63         the same, 32 further
//   machine  64-71 OUTPUT  Energy Volume Glue SC Depth SC Rel EchoSnd EchoTim EchoFbk
//            72-79 PLAY    Priority Legato PressTo Roll RollFig Gate Transp Mutate
//            80            Morph: the bars a scene change glides over (0 = a jump)
//   LFO A    81-86 LFO     Rate Sync Wave Dest Depth Retrig
//   LFO B    87-92         the same for B
//   clock    93    OUTPUT  Rate: the clock of SPORE against Core's (core/Rate.hpp)
//
// A sound is therefore 38 controls: its 32 and the six of its LFO. soundId()
// gives the id of control `local` (0..37) of a sound. The Device pages of the
// surface (PushSpore.hpp) show the sound edited: A or B, the In / Out buttons.
//
// ENERGY (id 64, M_MORPH) is the morph from sound A to sound B: the touch strip.
// (2026-10-26) Shown "A<>B", the dose of the two sounds ("A70 B30"); its key
// stays MORPH, its id 64: a patch of before loads the same.
//
// The first eight controls of a sound are the eight a bass player rides most:
// they are the first page of the encoders, for the sound being edited (A or B).
#include "../../core/FastMath.hpp"  // (r4 perf)
#include "../../core/Rate.hpp"
#include "../../core/Drive.hpp"  // (v2-spore) the types of the DIRT

#include "../../core/Families.hpp"  // (2026-12-24, familles)

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace spore {

// --- the families of the body -------------------------------------------------
enum Family : int {
	F_SUB808,   // hip-hop, trap: the TR-808 bass drum circuit, tuned and held
	F_ACID,     // TB-303: the whole voice of the Bass Line replica
	F_MOOG,     // funk, house: the whole Model D of the Minimoog replica
	F_REESE,    // DnB, dubstep: the Super Saw of the JP-8000 replica, detuned
	F_FM,       // techno, electro: two operators of the DX7 replica
	F_DUB,      // dub, ambient: the whole Taurus of the Taurus replica
	F_PLUCKED,  // jazz, organic: the physical model of the Plonk replica
	F_ROLLING,  // psytrance, techno: the formant oscillator of the Mangrove replica
	// The plain oscillators (added at the end: the values above are in patches).
	F_SAW,        // a sawtooth, or two detuned: the VCO of the SH-101 replica
	F_SQUARE,     // a pulse, its width modulated (PWM), and the sub square: the SH-101's VCO
	F_TRI,        // a triangle folded, or a sine: the shaped oscillators of the JP-8000
	F_SYNC,       // an oscillator synced to another: the two VCOs of the Prophet-5
	F_SUPERSAW,   // the Super Saw of the JP-8000 and its second oscillator an octave down
	F_WAVETABLE,  // the wave memory of the PPG Wave 2.2 replica, one wave of a table at a time
	// 2026-11-02, after them (the numbers saved in patches keep their family):
	F_SINE,       // a pure sine, its second harmonic and a sine an octave up added by hand
	F_BASIC,      // one plain oscillator, eight classic waves on one knob, and a second one detuned
	// 2026-11-02, the second page of the pads (Shift):
	F_CZ,         // phase distortion: the waves of the CZ-101's chip (uPD933), DCW opened by the filter contour
	F_WEST,       // west coast: the complex oscillator of the Easel, its sine folded and frequency-modulated
	F_XMOD,       // cross modulation: VCO-2 of the ARP 2600 into the exponential FM of VCO-1, kept on the note
	// 2026-11-13 (ultime), after them: the monosynths of the house (Bodies.hpp).
	F_MS20,       // the two VCOs of the MS-20 replica (FAM INIT: its Korg35)
	F_SEM,        // the two VCOs of the SEM replica, the second synced at the top (FAM INIT: its SVF)
	F_ODYSSEY,    // the two VCOs of the Odyssey, VCO 2 synced to VCO 1 (FAM INIT: its 4075)
	F_PROONE,     // oscillators A and B of the Pro-One, A synced to B (FAM INIT: the CEM3320)
	F_SH101,      // the whole voice of the SH-101 replica: VCO, sub, IR3109, envelope
	F_MONOPOLY,   // the four VCOs of the Mono/Poly in MONO, spread (FAM INIT: the SSM2044)
	F_ARP2600,    // the three VCOs of the ARP 2600 (FAM INIT: the ladder, as its 4012)
	// 2026-11-13 (ultime v2_a), after them: the drum voice of the Basimilus Iteritas Alter.
	F_BASIMILUS,  // its six modes struck at each note, tuned to it (Bodies.hpp BasimilusSource)
	// (r1, after them) two replicas of the house that had no machine yet.
	F_SUBHARM,    // the Subharmonicon: a VCO and its two subharmonics (1/1 .. 1/16), locked
	F_DPO,        // the DPO: two triangle-core VCOs, B into A's FM, A folded (struck at each note)
	// (2026-11-17, SONS3) after them: SPORE's own modern wavetable bass (Neuro.hpp).
	F_NEURO,      // generated tables, the position swept, a multiband distortion (the low band clean)
	// (2026-11-18, SONS4 textures) after them (at the merge: after NEURO of SONS3).
	F_BASSGTR,    // the electric bass and the double bass: a plucked string of SPORE's own (BassGtr.hpp)
	// (v2-spore, 23/11) SPORE's own sources, after RACINE's (Sources.hpp): the lead that screams.
	F_CMOS,       // the Wasp's CMOS oscillators: its saw and its 5 V pulse, the second loop detuned, hard and dirty
	F_HYPER,      // a stack of seven Virus oscillators (its saw, its pulse, its wave tables), the HyperSaw
	F_FMHOT,      // two operators, the modulator fed back into itself (the DX7's feedback, pushed into noise)
	F_RING,       // two oscillators ring-modulated, a sample & hold stepping the second (the ARP 2600's ring and S/H)
	F_TRAUTO,     // a Trautonium: a sawtooth and its subharmonics (1/2 .. 1/8) through a nasal formant
	F_ONDES,      // the Ondes Martenot: sine, "creux", "nasillard" and the metallic timbre, the ribbon's vibrato
	F_SYNTHI,     // the Synthi AKS: three oscillators cross-modulated, into chaos
	F_CHAOS,      // (lot 0312) Rossler, Chua, the logistic map on the note (core/Chaos.hpp)
	F_PULSAR,     // (lot 0312) pulsar / VOSIM: a formant pulse a period, the lead that sings (core/Pulsar.hpp)
	// (lot 0312, petits) after them: RACINE's two of the Virus and the Wasp, ported
	// (racine/RfBodies.hpp, used as it is), and the bytebeat (Bytebeat.hpp).
	F_VIRUS,      // the oscillators of the Virus B replica: SHAPE, osc 2 synced / FM, PUNCH (RACINE's VIRUS)
	F_WASP,       // the two CMOS oscillators of the Wasp replica, its dividers, its noise register (RACINE's WASP)
	F_BYTEBEAT,   // one-line formulas of 8-bit integers (viznut, 2011), the note in them, their rhythm on the tempo
	// (lot0312) after them: the theremin, played on the touch strip (Sources.hpp).
	F_THEREMIN,   // two RF oscillators beating (RCA, Etherwave): a near sine that fills with harmonics
	// (lot 0412 rares2) after it: RACINE's three rare ones, ported (racine/RareBodies.hpp, used as they are).
	F_POLIVOKS,   // the Formanta Polivoks: two generators, five waves, cross-mod, into its filter driven (RACINE's)
	F_KOBOL,      // the RSF Kobol: two VCOs whose wave is a knob (RACINE's)
	F_XPANDER,    // the Oberheim Xpander: two VCOs, its filter of fifteen modes, its whole matrix (RACINE's)
	// (lot1512 ondebasse) after them: ONDE, the wavetable synthesizer of CANOPEE as a body (onde/OndeBass.hpp, RACINE's ONDE)
	F_ONDE,
	// (2026-12-24, lot 2412 moteurs) after them:
	F_BENJOLIN,  // Rob Hordijk's Benjolin: two oscillators, a shift register that sends its pattern back to their pitch (core/Benjolin.hpp)
	F_SYRINX,  // the Synton Syrinx: two VCOs, a low-pass and two peaks wired four ways, its own filters (racine/Syrinx.hpp)
	F_SID,  // the MOS 6581 of the Commodore 64: three voices, sync, ring, its own filter that saturates (racine/Sid.hpp)
	F_OSCAR,  // the OSCar: waves drawn by their harmonics, two notes, two filters whose cutoffs part (racine/Oscar.hpp)
	// (2026-12-24, lot 2412 moteurs, the basses of the second list) after them:
	F_DEVIL,       // the TB-303 as Robin Whittle's Devil Fish opens it (tb303/Voice.hpp, DevilFish)
	F_MONOMACH,    // the Elektron Monomachine: eleven of its machines, one engine (racine/Monomachine.hpp)
	F_MOTHER32,    // the Moog Mother-32: one VCO, the noise, the ladder in low or high-pass, its own filter (racine/Mother32.hpp)
	F_SUB37,       // the Moog Sub 37: two VCOs, the sub, the ladder in four slopes and its MultiDrive (racine/Sub37.hpp)
	F_MICROBRUTE,  // the Arturia MicroBrute: Metalizer, Ultrasaw, the Steiner-Parker, the Brute Factor (racine/MicroBrute.hpp)
	// (2026-12-24, lot 2412 moteurs 2) after them: the digital and complex oscillators of src/machines/moteurs
	F_MACRO,  // Mutable Plaits, the ten models no other engine had (moteurs/Plaits.hpp)
	F_MACROB,  // Mutable Braids, fourteen of its models, the bits and the rate of its converter (moteurs/Braids.hpp)
	F_LOQUEL,  // Noise Engineering Loquelic Iteritas: VOSIM, summation synthesis, phase modulation (moteurs/Loquelic.hpp)
	F_MANIS,  // Noise Engineering Manis Iteritas: saws and their modes, folded and bashed (moteurs/Manis.hpp)
	F_CURSUS,  // Noise Engineering Cursus Iteritas: a spectrum of Fourier, Daubechies or Walsh functions (moteurs/Cursus.hpp)
	F_HERTZ,  // the Hertz Donut: two oscillators, through-zero FM, a discontinuous shaper (moteurs/Hertz.hpp)
	F_PISTON,  // the Piston Honda: a cube of 8 x 8 x 8 waves, two oscillators in it (moteurs/Piston.hpp)
	F_SHIFTER,  // the Shapeshifter: two wavetable oscillators combined eleven ways, chords (moteurs/Shifter.hpp)
	F_CLUSTER,  // (lot 2412 moteurs 3) the Ensemble Oscillator: sixteen sines on the notes of a scale (moteurs/Cluster.hpp)
	// (lot 2512, circuits) after them (moteurs/Blippoo.hpp, Punk.hpp, Lpc.hpp, Sam.hpp):
	F_BLIPPOO,  // the Blippoo Box: two oscillators, two runglers, S&H, that strike a resonator of two peaks
	F_PUNK,     // the Atari Punk Console: a timer that starts a one-shot, its undertones
	F_SPELL,    // the talking toy: linear prediction, ten poles, the codes bent
	F_MOUTH,    // the computer's mouth of 1982: three waves and four bits
	// (2026-12-25, lot 2412 moteurs 4) after them:
	F_TRAVELER,  // the Korg 700S: a low-pass and a high-pass that travel together, two chorus waves (racine/Traveler.hpp)
	F_CS30,      // the Yamaha CS-30: two filters of three modes side by side, each its contour (racine/Cs30.hpp)
	// (2026-12-25, lot 2412 moteurs 5) after them:
	F_BUZZER,  // the YM2149: its hardware envelope as an oscillator (moteurs/puces/Buzzer.hpp)
	F_FMDAC,  // the YM2612: four operators and a 9-bit converter (moteurs/puces/FmDac.hpp)
	F_RASP,  // the POKEY: shift registers for a wave, a latch for a high-pass (moteurs/puces/Rasp.hpp)
	F_CHAIN,  // the wave-bending functions of VAST (moteurs/puces/Chain.hpp)
	F_ONEBIT,  // the ZX Spectrum's beeper (moteurs/puces/OneBit.hpp)
	F_GENDY,  // Xenakis's stochastic synthesis (moteurs/puces/Gendy.hpp)
	// (2026-12-27, 1.3) after them:
	F_BOARD,  // the TB-303 from its circuit, in four models (tb303/Board.hpp)
	F_COUNT
};
constexpr const char* kFamilySteps =
	"SUB 808|ACID|MOOG|REESE|FM|TAURUS|PLONK|MANGROVE|SAW|SQUARE|TRI|SYNC|SUPERSAW|PPG|SINE|BASIC|CZ PD|EASEL|X-MOD"
	"|MS-20|SEM|ODYSSEY|PRO-ONE|SH-101|MONOPOLY|2600|BASIMIL|SUBHARM|DPO"
	"|NEURO"  // (SONS3)
	"|BASS GTR"  // (SONS4)
	"|CMOS|HYPER|FM HOT|RING|TRAUTO|ONDES|SYNTHI"  // (v2-spore)
	"|CHAOS|PULSAR"  // (lot 0312)
	"|VIRUS|WASP|BYTEBEAT"  // (lot 0312 petits)
	"|THEREMIN"  // (lot 0312 theremine)
	"|POLIVOKS|KOBOL|XPANDER"  // (lot 0412 rares2)
	"|ONDE"  // (lot1512 ondebasse)
	"|BENJOLIN|SYRINX|SID|OSCAR"  // (lot 2412 moteurs)
	"|DEVIL|MONOMACH|MOTHER32|SUB 37|MBRUTE"  // (lot 2412 basses)
	"|MACRO|MACRO B|LOQUEL|MANIS|CURSUS|HERTZ|PISTON|SHIFTER"  // (lot 2412 moteurs 2)
	"|CLUSTER"  // (lot 2412 moteurs 3)
	"|BLIPPOO|PUNK|SPELL|MOUTH"  // (lot 2512, circuits)
	"|TRAVELER|CS-30"  // (2026-12-25, moteurs 4)
	"|BUZZER|FM DAC|RASP|CHAIN|1 BIT|GENDY"  // (2026-12-25, moteurs 5) BUZZER FM DAC RASP CHAIN 1 BIT GENDY
	"|TB-303";  // (1.3)
/// (2026-12-24, familles) The engines by GROUPS, as the encoder walks them (core/Families.hpp): a turn = the
/// next of the group, then the next group; Shift + a turn = the next / previous group. The numbers saved do not
/// move. A new engine takes a `case` in its group, or nothing compiles.
constexpr const char* kBodyGroups[] = {"LEAD", "ACID", "ANALOG", "OSC", "FM", "WAVES", "VOICE", "PHYSICAL", "CHAOS", "SUB"};
constexpr uint8_t bodyGroupOf(int f) {
	switch (f) {
		case F_REESE: case F_SYNC: case F_SUPERSAW: case F_CMOS: case F_HYPER:
			return 0;  // LEAD
		case F_ACID: case F_SH101: case F_MS20: case F_WASP: case F_DEVIL: case F_MANIS: case F_BOARD:
			return 1;  // ACID
		case F_MOOG: case F_SEM: case F_ODYSSEY: case F_PROONE: case F_MONOPOLY: case F_ARP2600: case F_POLIVOKS: case F_KOBOL: case F_XPANDER: case F_SYRINX: case F_OSCAR: case F_MOTHER32: case F_SUB37: case F_MICROBRUTE: case F_TRAVELER: case F_CS30:
			return 2;  // ANALOG
		case F_SAW: case F_SQUARE: case F_TRI: case F_SINE: case F_BASIC:
			return 3;  // OSC
		case F_FM: case F_CZ: case F_WEST: case F_XMOD: case F_DPO: case F_FMHOT: case F_RING: case F_HERTZ: case F_FMDAC:
			return 4;  // FM
		case F_WAVETABLE: case F_NEURO: case F_VIRUS: case F_ONDE: case F_SID: case F_MONOMACH: case F_PISTON: case F_SHIFTER: case F_CLUSTER: case F_BUZZER: case F_RASP: case F_CHAIN: case F_ONEBIT:
			return 5;  // WAVES
		case F_ROLLING: case F_SUBHARM: case F_TRAUTO: case F_ONDES: case F_PULSAR: case F_THEREMIN: case F_SPELL: case F_MOUTH:
			return 6;  // VOICE
		case F_PLUCKED: case F_BASIMILUS: case F_BASSGTR:
			return 7;  // PHYSICAL
		case F_SYNTHI: case F_CHAOS: case F_BYTEBEAT: case F_BENJOLIN: case F_MACRO: case F_MACROB: case F_LOQUEL: case F_CURSUS: case F_BLIPPOO: case F_PUNK: case F_GENDY:
			return 8;  // CHAOS
		case F_SUB808: case F_DUB:
			return 9;  // SUB
		default: return core::families::NO_FAMILY;
	}
}
constexpr auto kBodyTable = core::families::tableOf<F_COUNT>(bodyGroupOf, kBodyGroups);
static_assert(kBodyTable.complete(), "an engine without a group (bodyGroupOf)");
/// (lot 2412 moteurs) The families of before: a MOD jack or a route keeps its span (core/ModSpan.hpp).
constexpr int kFamiliesOld = F_ONDE + 1;
/// Six characters, for the tight places of the display.
constexpr const char* kFamilyShort[] = {"SUB808", "ACID", "MOOG", "REESE", "FM", "TAURUS", "PLONK", "MANGRV",
	"SAW", "SQUARE", "TRI", "SYNC", "SUPSAW", "PPG", "SINE", "BASIC", "CZ", "EASEL", "XMOD",
	"MS-20", "SEM", "ODYSSY", "PROONE", "SH-101", "MONOPL", "2600", "BIA", "SUBHRM", "DPO",
	"NEURO",  // (SONS3)
	"BASGTR",  // (SONS4)
	"CMOS", "HYPER", "FM HOT", "RING", "TRAUTO", "ONDES", "SYNTHI",  // (v2-spore)
	"CHAOS", "PULSAR",  // (lot 0312)
	"VIRUS", "WASP", "BYTBT",  // (lot 0312)
	"THEREM",  // (lot0312)
	"POLIVK", "KOBOL", "XPANDR",  // (lot 0412 rares2)
	"ONDE",  // (lot1512 ondebasse)
	"BENJO", "SYRINX", "SID", "OSCAR",  // (lot 2412 moteurs)
	"DEVIL", "MONOMC", "MOTH32", "SUB 37", "MBRUTE",  // (lot 2412 basses)
	"MACRO", "MACROB", "LOQUEL", "MANIS", "CURSUS", "HERTZ", "PISTON", "SHIFTR",  // (lot 2412 moteurs 2)
	"CLUSTR",  // (lot 2412 moteurs 3)
	"BLIPPO", "PUNK", "SPELL", "MOUTH",  // (lot 2512, circuits)
	"TRAVLR", "CS-30",
	"BUZZER", "FM DAC", "RASP", "CHAIN", "1 BIT", "GENDY",  // (2026-12-25, moteurs 5) BUZZER FM DAC RASP CHAIN 1 BIT GENDY
	"TB-303"};
static_assert(sizeof(kFamilyShort) / sizeof(kFamilyShort[0]) == F_COUNT, "kFamilyShort: one entry per family (lot 0812D)");
/// What Tone 1 and Tone 2 are on each family (eight characters).
constexpr const char* kTone1Names[] = {"Click", "Wave", "Detune", "Detune", "Ratio", "Beat", "Position", "Formant",
	"Detune", "Width", "Fold", "Sync", "Detune", "Wave", "Harm 2", "Wave", "DCW", "Timbre", "X-Mod",
	"Wave", "Width", "Sync", "Width", "Wave", "Detune", "Detune", "Harm", "Sub 1", "Fold",
	"Position",  // (SONS3)
	"Position",  // (SONS4)
	"Detune", "Spread", "Feedback", "Ratio", "Subharm", "Timbre", "X-Mod",  // (v2-spore)
	"Chaos", "Formant",  // (lot 0312)
	"Shape", "Pitch 2", "Formula",  // (lot 0312)
	"Timbre",  // (lot0312) THEREMIN: the two RF levels, near sine .. rich
	"Wave 1", "Wave", "Width",  // (lot 0412 rares2) POLIVOKS KOBOL XPANDER (RACINE's)
	"Pos",  // (lot1512 ondebasse) ONDE: the three positions together
	"Osc 2", "Peaks", "Width", "Wave",  // (lot 2412 moteurs)
	"Wave", "Timbre", "Wave", "Wave", "Metal",  // (lot 2412 basses)
	"Timbre", "Timbre", "Damp", "Smash", "Center", "Amount", "X", "Shape 1",  // (lot 2412 moteurs 2)
	"Spread",  // (lot 2412 moteurs 3)
	"Rate", "Length", "Clock", "Mouth",  // (lot 2512, circuits)
	"Wave", "Wave",
	"Gate", "Index", "Beat", "Drive", "Width", "Amp",  // (2026-12-25, moteurs 5) BUZZER FM DAC RASP CHAIN 1 BIT GENDY
	"Wave"};
static_assert(sizeof(kTone1Names) / sizeof(kTone1Names[0]) == F_COUNT, "kTone1Names: one entry per family (lot 0812D)");
constexpr const char* kTone2Names[] = {"Satur", "Tuning", "Osc 3", "Mix", "Index", "Osc Mix", "Stiff", "Barrel",
	"Osc 2", "Sub Sqr", "Sine", "Osc B", "Sub Saw", "Table", "Oct Up", "Osc 2", "Wave", "FM Index", "Ratio",
	"VCO 2", "Osc 2", "Osc Mix", "Osc B", "Sub", "Wave", "VCO 3", "Morph", "Sub 2", "FM B>A",
	"Table",  // (SONS3)
	"Pickup",  // (SONS4)
	"Osc 2", "Shape", "Index", "S&H", "Formant", "Vibrato", "Spread",  // (v2-spore)
	"Lock", "Duty",  // (lot 0312)
	"Osc 2", "Osc 2", "Shift",  // (lot 0312)
	"Vibrato",  // (lot0312) THEREMIN: the hand's vibrato
	"Gen 2", "VCO 2", "VCO 2",  // (lot 0412 rares2) POLIVOKS KOBOL XPANDER (RACINE's)
	"Warp",  // (lot1512 ondebasse) ONDE: the three warps together
	"Rungler", "VCO 2", "Voices", "Osc 2",  // (lot 2412 moteurs)
	"Tuning", "Mod", "Noise", "Osc 2", "UltraSaw",  // (lot 2412 basses)
	"Morph", "Color", "Morph", "Saw Mod", "Width", "Break", "Y", "Shape 2",  // (lot 2412 moteurs 2)
	"Warp",  // (lot 2412 moteurs 3)
	"Rungler", "Punk 2", "Bend", "Throat",  // (lot 2512, circuits)
	"Osc 2", "Osc 2",
	"Sync", "DAC", "Chan 2", "Blend", "Phaser", "Time",  // (2026-12-25, moteurs 5) BUZZER FM DAC RASP CHAIN 1 BIT GENDY
	"Tuning"};
static_assert(sizeof(kTone2Names) / sizeof(kTone2Names[0]) == F_COUNT, "kTone2Names: one entry per family (lot 0812D)");
/// The SOUND view puts the families on two rows of pads, eight a row: the
/// eight of the beginning on the top row, the plain oscillators on the row
/// under it. (2026-11-02) Shift held turns the two rows to the second page:
/// families 16 to 31 (CZ PD, WEST, X-MOD so far).
constexpr int kFamiliesPerRow = 8;
constexpr int kFamiliesPerPage = 2 * kFamiliesPerRow;
/// The families that are a whole voice of a replica: their filter is the
/// voice's own, and the Filter control does not apply to them.
/// (lot 0412 rares2) + XPANDER: its filter of fifteen modes is its own (Bodies.hpp).
constexpr bool wholeVoice(int family) {
	return family == F_ACID || family == F_MOOG || family == F_DUB || family == F_SH101 || family == F_XPANDER ||
	       family == F_BENJOLIN || family == F_SYRINX || family == F_SID || family == F_OSCAR ||
	       family == F_DEVIL || family == F_MOTHER32 || family == F_SUB37 || family == F_MICROBRUTE ||
	       family == F_TRAVELER || family == F_CS30 || family == F_BOARD;  // (lot 2412 moteurs) their filters are theirs
}

/// (29/12) The whole voices whose envelopes are the replica's (ENVELOPE: ITS OWN, or FULL = the contours of the others).
constexpr bool ownEnvelope(int family) {
	return family == F_ACID || family == F_BOARD || family == F_DEVIL || family == F_SH101 || family == F_DUB;
}

// --- the filters the other families go through ---------------------------------
enum FilterType : int {
	FT_DIODE,     // tb303::DiodeLadder, the TB-303's four-pole diode ladder
	FT_LADDER,    // modeld::Ladder, the Minimoog's transistor ladder
	FT_MS20,      // ms20::Korg35, the MS-20's Sallen-Key cell
	FT_POLIVOKS,  // polivcf::Engine, the Polivoks VCF (Erica Black Polivoks)
	FT_SEM,       // sem::Svf, the Oberheim SEM's state-variable filter
	FT_CMOS,      // wasp::Filter, the EDP Wasp's CMOS state-variable filter
	// 2026-11-02, after them (Shift + the filter row on the pads):
	FT_JUPITER,   // jupiter8::Ir3109, the Jupiter-8's four OTA poles
	FT_PROPHET,   // prophet5::Cem3320, the Prophet-5's four poles
	FT_POLYSIX,   // p6::Ssm2044, the Polysix's SSM2044 (its bass thins as it resonates)
	FT_ODYSSEY,   // odyssey::Arp4075, ARP's own four poles, its ceiling at 13 kHz
	FT_LPG,       // easel::LoPassGate, the Buchla low pass gate: a vactrol, slow to let go
	FT_FORMANT,   // ps3100::Resonators, the PS-3100's three peaks: a vowel, no bass
	FT_HP24,      // lead2::Filter HP24, the Nord Lead 2's high-pass (the SUB keeps the bottom)
	FT_BANDPASS,  // lead2::Filter BP, the Nord Lead 2's band-pass
	// (r1) after them: the encoder only (the pads hold fourteen).
	FT_BELGRAD,   // belgrad::Channel, the Belgrad's two state-variable cores: a lowpass and a band-pass peak
	// (v2-spore) after them: ORAGE's SCREAM, the Polivoks pushed (its input hot, its resonance biased up).
	FT_SCREAM,
	// (LOT0312) after them: the diode ladder of the Synthi AKS / VCS3 (synthi/Filter.hpp), 18 dB.
	FT_SYNTHI,
	// (corrfiltres, 24/12, manques § 3) the filters every list missed (racine/ExtraFilters.hpp), by the Filter
	// encoder; saved by number: a new one goes at the end.
	FT_LP12, FT_LP24, FT_HP12, FT_BP12, FT_NOTCH, FT_COMBP, FT_COMBM, FT_VOWEL, FT_MORPH,
	FT_COUNT
};
// (v1 cohérence) The names of FORET's filters and of the insert FILTER for the
// same circuits: 303 (once DIODE), WASP (once CMOS); tests/test_charte.cpp.
constexpr const char* kFilterSteps = "303|LADDER|MS-20|POLIVOKS|SEM|WASP|JUPITER|PROPHET|POLYSIX|ODYSSEY|LOPASS G|FORMANT|HP 24|BANDPASS|BELGRAD|SCREAM|SYNTHI|LP 12|LP 24|HP 12|BP 12|NOTCH|COMB+|COMB-|VOWEL|MORPH";
static_assert(core::families::covers(core::families::kFilterVocab, kFilterSteps), "a filter without a family (core/Families.hpp kFilterWords)");
constexpr const char* kFilterShort[FT_COUNT] = {"303", "LADDER", "MS-20", "POLIVK", "SEM", "WASP",
	"JUPITR", "PROPHT", "POLY6", "ODYSSY", "LPG", "FORMNT", "HP 24", "BP", "BELGRD", "SCREAM", "SYNTHI",
	"LP 12", "LP 24", "HP 12", "BP 12", "NOTCH", "COMB+", "COMB-", "VOWEL", "MORPH"};
/// The filters of before corrfiltres: a step's lock, a MOD jack keep their span (core/GrownSwitch.hpp).
constexpr int kFiltersOld = FT_SYNTHI + 1;
/// The filters on the pad row without Shift (the six of the beginning); the
/// others are under Shift, eight from FT_JUPITER.
constexpr int kFiltersPerPage = 6;
/// (corrfiltres, M1) The body filter of a step of the common list
/// (core::OwnFilterStep, 0 = the machine's own): -1 when there is none.
constexpr int filterOfStep(int step) {
	return step == 1 ? FT_LADDER : step == 2 ? FT_DIODE : step == 3 ? FT_MS20 : step == 4 ? FT_POLIVOKS : step == 5 ? FT_SEM : step == 6 ? FT_CMOS
	     : step >= 7 && step <= 15 ? FT_JUPITER + (step - 7) : step >= 16 && step <= 24 ? FT_LP12 + (step - 16)
	     : step == 25 ? FT_SCREAM : step == 26 ? FT_SYNTHI : -1;
}
/// And back: the step of the common list of a body filter (0 = none).
constexpr int stepOfFilter(int ft) {
	for (int s = 1; s <= 26; s++)
		if (filterOfStep(s) == ft)
			return s;
	return 0;
}
/// The filter a whole voice has inside it, for the display and the panel.
constexpr const char* kOwnFilter[] = {"", "303 DIODE", "MOOG LADDER", "", "", "TAURUS LADDER", "", "",
	"", "", "", "", "", "", "", "", "", "", "",
	"", "", "", "", "101 IR3109", "", "", "", "", "",
	"",  // (SONS3) NEURO (fusion: its entry was missing)
	"",  // (SONS4) BASS GTR
	"", "", "", "", "", "", "",  // (v2-spore)
	"", "",  // (lot 0312) CHAOS PULSAR
	"", "", "",  // (lot 0312) VIRUS WASP BYTEBEAT
	"",  // (lot0312) THEREMIN
	"", "", "XPANDER 15M",  // (lot 0412 rares2) POLIVOKS KOBOL XPANDER
	"",  // (lot1512 ondebasse) ONDE
	"BENJOLIN LP", "SYRINX 3 FLT", "6581", "OSCAR 2x2P",  // (lot 2412 moteurs)
	"DEVIL DIODE", "", "MOTHER LP/HP", "SUB37 LADDER", "STEINER",  // (lot 2412 basses)
	"", "", "", "", "", "", "", "",  // (lot 2412 moteurs 2)
	"",  // (lot 2412 moteurs 3)
	"", "", "", "",  // (lot 2512, circuits)
	"TRAVEL HP+LP", "TWO VCF",
	"", "", "", "", "", "",  // (2026-12-25, moteurs 5) BUZZER FM DAC RASP CHAIN 1 BIT GENDY
	"303 BOARD"};
static_assert(sizeof(kOwnFilter) / sizeof(kOwnFilter[0]) == F_COUNT, "kOwnFilter: one entry per family (lot 0812D)");

// --- controls -------------------------------------------------------------------
enum Kind : uint8_t { K_DIAL, K_BIPOLAR, K_SWITCH, K_NUMBER };

struct Spec {
	const char* key;    // the name of the id, as in the enum
	const char* name;   // the display and Rack: eight characters at most
	float min, max, def;
	uint8_t kind;
	const char* steps;  // K_SWITCH: the names of the positions, '|' between them
};

constexpr int kSoundParams = 32;
constexpr int kMachineParams = 17;
constexpr int kLfoParams = 6;
constexpr int kLfoBase = 2 * kSoundParams + kMachineParams;  // 81: the LFO of A, then that of B
constexpr int kLfoEnd = kLfoBase + 2 * kLfoParams;            // 93: RATE, then the end
// (v2-spore) After RATE: the CRY and the DIRT of each sound (seven for A, then
// seven for B: Cry.hpp), then three controls of the whole machine (the rate of
// the cries, the bitcrush, the space). A step's lock keeps a param id in a
// byte (and the insert's dose after the editor's refs): 111 params at most.
constexpr int kCryParams = 7;
constexpr int kCryBase = kLfoEnd + 1;                          // 94
constexpr int kCryEnd = kCryBase + 2 * kCryParams;             // 108
constexpr int kSporeMachine = 3;
constexpr int kParamCount = kCryEnd + kSporeMachine;           // 111
/// The controls of a sound, its LFO and its CRY included.
constexpr int kSoundControls = kSoundParams + kLfoParams + kCryParams;

// The controls of one sound (offset 0 for A, 32 for B).
enum SoundParam : int {
	S_CUTOFF, S_RESO, S_ENVAMT, S_DECAY, S_ACCENT, S_DRIVE, S_SUBLVL, S_GLIDE,
	S_FAMILY, S_TONE1, S_TONE2, S_FILTER, S_KEYTRK, S_SNAP, S_OCTAVE, S_PHASE,
	S_ATTACK, S_ADECAY, S_SUSTAIN, S_RELEASE, S_FATTACK, S_FSUSTAIN, S_VELACC, S_BODYLVL,
	S_SUBWAVE, S_SUBOCT, S_SUBGLIDE, S_XOVER, S_DRVPOS, S_TUNE, S_PRESS, S_LEVEL,
};
static_assert(S_LEVEL + 1 == kSoundParams, "a sound is 32 controls");
// The LFO of a sound, as its local controls 32..37 (their ids: soundId()).
enum SoundLfo : int { S_LFORATE = kSoundParams, S_LFOSYNC, S_LFOWAVE, S_LFODEST, S_LFODEPTH, S_LFORETRIG };
// (v2-spore) The CRY and the DIRT of a sound, its local controls 38..44 (their ids: soundId()).
enum SoundCry : int { S_CRY = kSoundParams + kLfoParams, S_SCREAM, S_FEEDBACK, S_METAL, S_DIVE, S_DIRT, S_DIRTTYPE };
static_assert(S_DIRTTYPE + 1 == kSoundControls, "a sound, its LFO and its CRY are 45 controls");

// The controls of the machine.
enum MachineParam : int {
	M_MORPH = 2 * kSoundParams, M_VOLUME, M_GLUE, M_SCDEPTH, M_SCREL, M_ECHOSEND, M_ECHOTIME, M_ECHOFB,
	M_PRIORITY, M_LEGATO, M_PRESSTO, M_ROLL, M_ROLLFIG, M_GATE, M_TRANSP, M_MUTATE,
	M_SCENEMORPH,
};
static_assert(M_SCENEMORPH + 1 == kLfoBase, "the machine has 17 controls");
// Added after the LFOs: the clock of SPORE against Core's (core/Rate.hpp).
enum ClockParam : int { M_RATE = kLfoEnd };
static_assert(M_RATE + 1 == kCryBase, "RATE, then the CRY of A and B");
// (v2-spore) The machine's own, after the CRY of the two sounds.
enum SporeMachineParam : int { M_CRYRATE = kCryEnd, M_CRUSH, M_SPACE };
static_assert(M_SPACE + 1 == kParamCount, "SPACE is the last control");

constexpr int soundParam(int sound, int which) { return sound * kSoundParams + which; }
/// The id of control `local` (0..37: the 32 of a sound, then its LFO) of sound 0 (A) or 1 (B).
constexpr int soundId(int sound, int local) {
	return local < kSoundParams ? sound * kSoundParams + local
	       : local < S_CRY      ? kLfoBase + sound * kLfoParams + (local - kSoundParams)
	                            : kCryBase + sound * kCryParams + (local - S_CRY);
}
/// The sound an id belongs to (0 A, 1 B, -1 the machine) and its local index.
constexpr int soundOfId(int id) {
	return id < 0                                ? -1
	       : id < 2 * kSoundParams               ? id / kSoundParams
	       : (id >= kLfoBase && id < kLfoEnd)    ? (id - kLfoBase) / kLfoParams
	       : (id >= kCryBase && id < kCryEnd)    ? (id - kCryBase) / kCryParams
	                                             : -1;
}
constexpr int localOfId(int id) {
	return id < 2 * kSoundParams               ? id % kSoundParams
	       : (id >= kCryBase && id < kCryEnd)  ? S_CRY + (id - kCryBase) % kCryParams
	                                           : kSoundParams + (id - kLfoBase) % kLfoParams;
}
/// Sound `from` copied over sound `to`, its LFO with it.
inline void copySound(float* p, int from, int to) {
	for (int l = 0; l < kSoundControls; l++)
		p[soundId(to, l)] = p[soundId(from, l)];
}

enum Priority : int { PRIO_LAST, PRIO_LOW, PRIO_HIGH };
enum PressTarget : int { PRESS_OFF, PRESS_CUTOFF, PRESS_DRIVE, PRESS_MORPH, PRESS_RESO };
enum RollFigure : int { FIG_ALL, FIG_OFFKICK, FIG_OFFBEAT, FIG_GALLOP, FIG_COUNT };
constexpr const char* kRollFigureSteps = "ALL16TH|OFF KICK|OFF BEAT|GALLOP";
constexpr const char* kRollRateSteps = "1/4|1/4t|1/8|1/8t|1/16|1/16t|1/32|1/32t";
// The LFO.
enum LfoWave : int { LW_SINE, LW_TRI, LW_SAW, LW_SQUARE, LW_SH };
enum LfoDest : int { LD_CUTOFF, LD_PITCH, LD_TONE, LD_DRIVE, LD_LEVEL };
constexpr const char* kLfoWaveSteps = "SINE|TRI|SAW|SQUARE|S&H";
constexpr const char* kLfoDestSteps = "CUTOFF|PITCH|PWM/TONE|DRIVE|LEVEL";
// (2026-11-12, phase finale) The LFO+ of a sound (MOD 4/4, spore::Son, no
// param: the ranges above stay, so the locks and the jacks of a patch of
// before mean the same): INVERT (the wave upside down: a bipolar depth), ONE
// (with Trig NOTE: one cycle from the note, then it stays), FADE (in or out
// over up to 4 s after each note, FORET's law), PHASE (where a cycle starts),
// and a second destination with its own depth (-100..+100 %), among the five
// and RESO, SUB (the SUB's level), A<>B (the dose of the two sounds).
// (corr rythme, C13) FOLD appended: the body's FOLD stage (the value saved keeps its meaning).
enum LfoDest2 : int { LD2_NONE, LD2_CUTOFF, LD2_PITCH, LD2_TONE, LD2_DRIVE, LD2_LEVEL, LD2_RESO, LD2_SUB, LD2_MORPH, LD2_FOLD, LD2_COUNT };
constexpr const char* kLfoDest2Names[LD2_COUNT] = {"none", "CUTOFF", "PITCH", "PWM/TONE", "DRIVE", "LEVEL", "RESO", "SUB", "A<>B", "FOLD"};
/// SYNC: the lengths of a cycle Rate steps through, in quarter notes of Core's
/// tempo, from four bars to a sixteenth.
constexpr int kLfoDivisions = 9;
constexpr float kLfoBeats[kLfoDivisions] = {16.f, 8.f, 4.f, 2.f, 1.f, 2.f / 3.f, 0.5f, 1.f / 3.f, 0.25f};
constexpr const char* kLfoDivisionNames[kLfoDivisions] = {"4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16"};

#define SPORE_SOUND(X, P) \
	X(P##CUTOFF, "Cutoff", 0.f, 1.f, 0.45f, K_DIAL, nullptr) \
	X(P##RESO, "Reso", 0.f, 1.f, 0.3f, K_DIAL, nullptr) \
	X(P##ENVAMT, "Env Amt", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(P##DECAY, "F Decay", 0.f, 1.f, 0.4f, K_DIAL, nullptr) /* (v1) the filter's fall; the sound's: A Decay */ \
	X(P##ACCENT, "Accent", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(P##DRIVE, "Drive", 0.f, 1.f, 0.15f, K_DIAL, nullptr) \
	X(P##SUBLVL, "Sub Lvl", 0.f, 1.f, 0.f, K_DIAL, nullptr) /* (v2-spore) a lead: no SUB */ \
	X(P##GLIDE, "Glide", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(P##FAMILY, "Family", 0.f, static_cast<float>(F_COUNT - 1), static_cast<float>(F_CMOS), K_SWITCH, kFamilySteps) /* (v2-spore) CMOS */ \
	X(P##TONE1, "Tone 1", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(P##TONE2, "Tone 2", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(P##FILTER, "Filter", 0.f, static_cast<float>(FT_COUNT - 1), 2.f, K_SWITCH, kFilterSteps) \
	X(P##KEYTRK, "Key Trk", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(P##SNAP, "Snap", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(P##OCTAVE, "Octave", 0.f, 3.f, 2.f, K_SWITCH, "-2|-1|0|+1") \
	X(P##PHASE, "PhaseRst", 0.f, 1.f, 1.f, K_SWITCH, "OFF|ON") \
	X(P##ATTACK, "Attack", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(P##ADECAY, "A Decay", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(P##SUSTAIN, "Sustain", 0.f, 1.f, 0.8f, K_DIAL, nullptr) \
	X(P##RELEASE, "Release", 0.f, 1.f, 0.15f, K_DIAL, nullptr) \
	X(P##FATTACK, "F Attack", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(P##FSUSTAIN, "F Sustn", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(P##VELACC, "Vel>Acc", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(P##BODYLVL, "BodyLvl", 0.f, 1.f, 0.8f, K_DIAL, nullptr) \
	X(P##SUBWAVE, "Sub Wave", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(P##SUBOCT, "Sub Oct", 0.f, 1.f, 1.f, K_SWITCH, "-1|0") \
	X(P##SUBGLIDE, "SubGlide", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(P##XOVER, "X-Over", 0.f, 1.f, 0.f, K_DIAL, nullptr) /* (v2-spore) the body whole */ \
	X(P##DRVPOS, "Drv Pos", 0.f, 1.f, 0.f, K_SWITCH, "PRE|POST") \
	X(P##TUNE, "Tune", -12.f, 12.f, 0.f, K_NUMBER, nullptr) \
	X(P##PRESS, "Press", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(P##LEVEL, "Level", 0.f, 1.f, 0.8f, K_DIAL, nullptr)

#define SPORE_MACHINE(X) \
	X(MORPH, "A<>B", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(VOLUME, "Master", 0.f, 1.f, 0.8f, K_DIAL, nullptr) \
	X(GLUE, "Glue", 0.f, 1.f, 0.3f, K_DIAL, nullptr) \
	X(SCDEPTH, "Duck", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(SCREL, "DuckRel", 0.f, 1.f, 0.35f, K_DIAL, nullptr) \
	X(ECHOSEND, "OwnEcho", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(ECHOTIME, "EchoTim", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(ECHOFB, "EchoFbk", 0.f, 1.f, 0.45f, K_DIAL, nullptr) \
	X(PRIORITY, "Priority", 0.f, 2.f, 0.f, K_SWITCH, "LAST|LOW|HIGH") \
	X(LEGATO, "Legato", 0.f, 1.f, 1.f, K_SWITCH, "OFF|SLIDE") \
	X(PRESSTO, "Press >", 0.f, 4.f, 1.f, K_SWITCH, "OFF|CUTOFF|DRIVE|MORPH|RESO") \
	X(ROLL, "Roll", 0.f, 7.f, 4.f, K_SWITCH, kRollRateSteps) \
	X(ROLLFIG, "RollFig", 0.f, 3.f, 0.f, K_SWITCH, kRollFigureSteps) \
	X(GATE, "Gate", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(TRANSP, "Transp", -14.f, 14.f, 0.f, K_NUMBER, nullptr) \
	X(MUTATE, "Mutate", 0.f, 1.f, 0.35f, K_DIAL, nullptr) \
	X(SCENEMORPH, "Morph", 0.f, 8.f, 0.f, K_NUMBER, nullptr)

// The LFO of a sound. At Depth 0 (the default) it does nothing: a patch made
// before it existed plays as it did.
#define SPORE_LFO(X, P) \
	X(P##LFORATE, "LFO Rate", 0.f, 1.f, 0.5f, K_DIAL, nullptr) \
	X(P##LFOSYNC, "LFO Sync", 0.f, 1.f, 0.f, K_SWITCH, "FREE|SYNC") \
	X(P##LFOWAVE, "LFO Wave", 0.f, 4.f, 0.f, K_SWITCH, kLfoWaveSteps) \
	X(P##LFODEST, "LFO Dest", 0.f, 4.f, 0.f, K_SWITCH, kLfoDestSteps) \
	X(P##LFODEPTH, "LFODepth", 0.f, 1.f, 0.f, K_DIAL, nullptr) \
	X(P##LFORETRIG, "LFO Trig", 0.f, 1.f, 0.f, K_SWITCH, "FREE|NOTE")

// The clock (added after the LFOs; NORMAL, the default, is the clock of before).
#define SPORE_CLOCK(X) X(RATE, "Rate", 0.f, 7.f, 4.f, K_SWITCH, core::kRateSteps)

// (v2-spore) THE CRY AND THE DIRT of a sound (Cry.hpp). CRY: which cry SCREAM
// pushes (NONE, LARSEN the tuned feedback, SIREN the pitch up and down on the
// tempo, FORMANT the vowels that scream, METAL the resonators struck, DIVE the
// fall of the pitch); FEEDBACK, METAL and DIVE are each a cry of their own,
// whatever CRY is. DIRT: the second drive, after the first (Drive), of the type
// DirtType (core/Drive.hpp, the hard ones of the lot drives).
enum CryType : int { CRY_NONE, CRY_LARSEN, CRY_SIREN, CRY_FORMANT, CRY_METAL, CRY_DIVE, CRY_COUNT };
constexpr const char* kCrySteps = "NONE|LARSEN|SIREN|FORMANT|METAL|DIVE";
constexpr const char* kCryShort[CRY_COUNT] = {"NONE", "LARSEN", "SIREN", "FORMNT", "METAL", "DIVE"};
// CRY RATE: the rate of the siren, the vibrato and the stutter, on Core's tempo.
constexpr int kCryRates = 8;
constexpr float kCryRateBeats[kCryRates] = {4.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f, 1.f / 6.f, 0.125f};
constexpr const char* kCryRateSteps = "1 BAR|1/2|1/4|1/8|1/8T|1/16|1/16T|1/32";
#define SPORE_CRY(X, P) 	X(P##CRY, "Cry", 0.f, static_cast<float>(CRY_COUNT - 1), 1.f, K_SWITCH, kCrySteps) 	X(P##SCREAM, "Scream", 0.f, 1.f, 0.f, K_DIAL, nullptr) 	X(P##FEEDBACK, "Feedback", 0.f, 1.f, 0.f, K_DIAL, nullptr) 	X(P##METAL, "Metal", 0.f, 1.f, 0.f, K_DIAL, nullptr) 	X(P##DIVE, "Dive", 0.f, 1.f, 0.f, K_DIAL, nullptr) 	X(P##DIRT, "Dirt", 0.f, 1.f, 0.f, K_DIAL, nullptr) 	X(P##DIRTTYPE, "DirtTyp", 0.f, 8.f, 1.f, K_SWITCH, core::drive::kTypeSteps)
#define SPORE_MACHINE2(X) 	X(CRYRATE, "CryRate", 0.f, static_cast<float>(kCryRates - 1), 3.f, K_SWITCH, kCryRateSteps) 	X(CRUSH, "Crush", 0.f, 1.f, 0.f, K_DIAL, nullptr) 	X(SPACE, "Space", 0.f, 1.f, 0.15f, K_DIAL, nullptr)

inline const Spec& spec(int id) {
	static const Spec kSpecs[kParamCount] = {
#define X(id, name, lo, hi, def, kind, steps) {#id, name, lo, hi, def, kind, steps},
		SPORE_SOUND(X, A_) SPORE_SOUND(X, B_) SPORE_MACHINE(X) SPORE_LFO(X, A_) SPORE_LFO(X, B_) SPORE_CLOCK(X)
		SPORE_CRY(X, A_) SPORE_CRY(X, B_) SPORE_MACHINE2(X)
#undef X
	};
	return kSpecs[id < 0 ? 0 : (id >= kParamCount ? kParamCount - 1 : id)];
}

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
inline int clampi(int x, int lo, int hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
inline float sane(float v, float limit = 12.f) {
	return std::isfinite(v) ? clampf(v, -limit, limit) : 0.f;
}
/// A control as the engine reads it: a switch or a number takes the nearest position.
inline int position(const float* p, int id) {
	const Spec& s = spec(id);
	return clampi(static_cast<int>(std::lround(p[id])), static_cast<int>(s.min), static_cast<int>(s.max));
}
inline bool stepped(int id) {
	uint8_t k = spec(id).kind;
	return k == K_SWITCH || k == K_NUMBER;
}

/// Every control at its default.
inline void defaults(float* p) {
	for (int i = 0; i < kParamCount; i++)
		p[i] = spec(i).def;
}

// --- what the controls come to ----------------------------------------------------
// Laws of SPORE's own (they are not a replica's): each knob does something
// over its whole travel, and the bass range gets most of it.
/// The crossover between the SUB and the BODY: 60 Hz to 250 Hz.
inline float xoverHz(float x) { return 60.f * std::pow(250.f / 60.f, clampf(x, 0.f, 1.f)); }  // (fusion 6) the library again: the crossover is worked out only when it moves (Engine.hpp), to the bit
/// Glide (the time a slide takes): 40 ms at 0, 1.5 s at the top.
inline float glideSeconds(float x) { return 0.04f * std::pow(1.5f / 0.04f, clampf(x, 0.f, 1.f)); }
/// The glide of the SUB: none at 0, then 10 ms to 1.5 s.
inline float subGlideSeconds(float x) { return x <= 0.005f ? 0.f : 0.01f * std::pow(150.f, clampf(x, 0.f, 1.f)); }
/// The time of the echo: ECHO TIME as a note value (1/16 to 1/2, the dotted
/// values in between), seconds at `bpm`.
inline float echoSeconds(float x, float bpm) {
	static const float kBeats[8] = {0.25f, 0.375f, 0.5f, 0.75f, 1.f, 1.5f, 2.f, 3.f};  // quarter notes
	int i = clampi(static_cast<int>(clampf(x, 0.f, 0.999f) * 8.f), 0, 7);
	float b = bpm > 20.f ? bpm : 120.f;
	return kBeats[i] * 60.f / b;
}
inline const char* echoName(float x) {
	static const char* const kNames[8] = {"1/16", "1/16.", "1/8", "1/8.", "1/4", "1/4.", "1/2", "1/2."};
	return kNames[clampi(static_cast<int>(clampf(x, 0.f, 0.999f) * 8.f), 0, 7)];
}
/// The release of the side chain: 30 ms to 600 ms.
inline float scReleaseSeconds(float x) { return 0.03f * std::pow(20.f, clampf(x, 0.f, 1.f)); }
/// (2026-11-17, crash test) The release at `bpm`: as before up to the
/// default (0.35, 86 ms), then up to a third of a beat (at least that 86 ms,
/// at most the 600 ms of before) at the top.
inline float scReleaseSecondsAt(float x, float bpm) {
	x = clampf(x, 0.f, 1.f);
	constexpr float kKnee = 0.35f;
	if (x <= kKnee || bpm <= 0.f)
		return scReleaseSeconds(x);
	float at = scReleaseSeconds(kKnee);
	float top = std::min(0.6f, std::max(at, 20.f / bpm));  // a third of 60 / bpm
	return at * std::pow(top / at, (x - kKnee) / (1.f - kKnee));
}
/// LFO Rate, free: 0.05 Hz to 20 Hz (1 Hz in the middle).
inline float lfoHz(float x) { return 0.05f * std::pow(400.f, clampf(x, 0.f, 1.f)); }
/// LFO Rate, synced: the division it stands on.
inline int lfoDivision(float x) { return clampi(static_cast<int>(clampf(x, 0.f, 1.f) * (kLfoDivisions - 0.001f)), 0, kLfoDivisions - 1); }

}  // namespace spore
