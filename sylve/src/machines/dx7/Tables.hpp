// The lookup tables of the DX7: those of its two sound chips and those of its
// firmware. Free of <rack.hpp>.
//
// Sources, quoted in the comments of src/dsp by their short name (the files
// are in ref/, see ref/SOURCES.md):
//   [Shirriff 1..6] Ken Shirriff's six articles on the YM21280 "OPS" operator
//       chip, read from die photographs: the chip as a whole (1), the
//       exponential ROM and shifter (2), the log-sine ROM (3), the algorithm
//       ROM and the modulation circuit (4), the output circuitry (5), the
//       control registers (6).
//   [TechAn] Yamaha, "DX7 Technical Analysis", 1984: the register map of the
//       YM21290 "EGS" envelope chip with the weight of every bit (p. 58-63),
//       the clocks (p. 27), the timing charts (p. 52-54).
//   [Service] Yamaha DX7/DX9 service manual: block diagrams and descriptions
//       of the EGS and of the OPS (p. 13-20), 49.096 kHz sampling.
//   [Circuit] DX7 overall circuit diagram: the sample and hold, the output
//       filter (IC53, IC54, IC56) and their component values.
//   [Manual] DX7 owner's manual: what every parameter and every button does,
//       the MIDI data format.
//   [SysEx] "DX7 Data Format", E. Macpherson, 1993 (voice parameter numbers
//       and the packed 128-byte format), same content as [Manual] p. 30-32.
//   [ROM] ajxs, annotated disassembly of the DX7 firmware v1.8,
//       https://github.com/ajxs/yamaha_dx7_rom_disassembly (not copied into
//       ref/: it derives from Yamaha's firmware). It documents what the main
//       CPU computes before it writes to the two chips: the arithmetic and
//       the small conversion tables below. Routine names are given so the
//       place can be found.
//   [msfa] Raph Levien, music-synthesizer-for-android (Apache-2.0): the wiki
//       pages Dx7Envelope and Dx7Hardware (measurements of a DX7: the
//       stepping of the envelope, its attack law, its level scale) and the
//       source in ref/msfa.
//   [Dexed] Pascal Gauthier, Dexed (GPL-3.0), ref/dexed: measurements that
//       msfa does not have (detune, amplitude modulation sensitivity, the
//       time of an envelope segment between two equal levels).
// The EGS chip has not been opened by anyone: what happens inside it is known
// from [TechAn] (its registers) and from the measurements of [msfa] and
// [Dexed] (its outputs). Whatever is not from a source is marked "(est.)".
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace fm7 {

static constexpr double kPi = 3.14159265358979323846;

// The master crystal is 9.4265 MHz [TechAn p.27, Circuit]. The OPS runs at
// half of it and takes 96 clocks for the 6 operators of the 16 voices:
// 9.4265 MHz / 192 = 49096 Hz [Service p.16, Shirriff 5].
static constexpr double kCrystal = 9426500.0;
static constexpr double kNativeRate = kCrystal / 192.0;
// The main CPU (crystal / 8) is interrupted every 3140 of its clocks [ROM
// HANDLER_OCF, SYSTEM_TICK_PERIOD]: 375.26 Hz, 785/6 samples. The LFO, the
// modulation sources and the pitch envelope are computed there.
static constexpr int kTickSamplesNum = 785, kTickSamplesDen = 6;

static constexpr int kVoices = 16;
static constexpr int kOps = 6;

inline int clampi(int x, int lo, int hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

// --- Algorithm ROM [Shirriff 4, footnote 5] ---------------------------------
// One entry for each operator of each algorithm, here as five decimal digits
// "S A C D M":
//   S  SEL: where the modulation of the NEXT operator comes from (operators
//      are computed from 6 down to 1, and 6 again after 1):
//        0 none, 1 this operator, 2 the adder (memory register + this
//        operator), 3 the memory register, 4 the feedback register, 5 the
//        mean of the last two values of the feedback register, scaled by the
//        feedback level (self-feedback)
//   A  FREN: load this operator into the feedback register
//   C, D  MREN: 10 hold the memory register, 01 load this operator into it,
//      11 add this operator to it
//   M  COM of the NEXT operator: the number of carriers minus one when it is
//      a carrier, 0 when it is a modulator
// Order in a row: operator 6, 5, 4, 3, 2, 1.
static const int kAlgorithmRom[32][6] = {
	{11000, 10000, 10001, 10, 10101, 50110},   // 1
	{10000, 10000, 10001, 50010, 11101, 110},  // 2
	{11000, 10001, 10, 10100, 10101, 50110},   // 3
	{10000, 10001, 1010, 10100, 10101, 50110}, // 4
	{11002, 10, 10102, 110, 10102, 50110},     // 5
	{10002, 1010, 10102, 110, 10102, 50110},   // 6
	{11000, 10, 20111, 10, 10101, 50110},      // 7
	{10000, 50010, 21111, 10, 10101, 110},     // 8
	{10000, 10, 20111, 50010, 11101, 110},     // 9
	{10, 20111, 50010, 11100, 10101, 110},     // 10
	{1010, 20111, 10, 10100, 10101, 50110},    // 11
	{10, 110, 20111, 50010, 11101, 110},       // 12
	{1010, 110, 20111, 10, 10101, 50110},      // 13
	{1010, 20110, 10001, 10, 10101, 50110},    // 14
	{10, 20110, 10001, 50010, 11101, 110},     // 15
	{11000, 10, 10100, 110, 20110, 50010},     // 16
	{10000, 10, 10100, 50110, 21110, 10},      // 17
	{10000, 10000, 50010, 1110, 20110, 10},    // 18
	{11002, 40012, 110, 10100, 10102, 50110},  // 19
	{10, 20112, 50010, 11102, 40112, 110},     // 20
	{10013, 30013, 50110, 11103, 40113, 110},  // 21
	{11003, 40013, 40113, 110, 10103, 50110},  // 22
	{11003, 40013, 110, 10103, 113, 50110},    // 23
	{11004, 40014, 40114, 114, 114, 50110},    // 24
	{11004, 40014, 114, 114, 114, 50110},      // 25
	{1010, 20112, 10, 10102, 112, 50110},      // 26
	{10, 20112, 50010, 11102, 112, 110},       // 27
	{50010, 11100, 10102, 110, 10102, 112},    // 28
	{11003, 10, 10103, 113, 113, 50110},       // 29
	{50010, 11100, 10103, 113, 113, 113},      // 30
	{11004, 14, 114, 114, 114, 50110},         // 31
	{1015, 115, 115, 115, 115, 50115},         // 32
};

// The logarithm of the number of carriers, taken off the level of each
// carrier so that all the algorithms are as loud [Shirriff 4, footnote 8]:
// six-bit values with three fractional bits, 01.000 01.101 10.000 10.011
// 10.101, here in 1/1024 of an octave.
static const int kComLog[6] = {0, 1024, 1664, 2048, 2432, 2688};

// --- Firmware tables [ROM] --------------------------------------------------
// TABLE_LOG: the attenuation of a level 0-99, in steps of 0.75 dB. Above 19
// it is 99 - level; the first twenty are the ones measured by [msfa] ("The
// exact lookup table for values 0..19", wiki Dx7Envelope), which the ROM
// confirms.
static const uint8_t kLevelLut[20] = {0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46};
inline int levelAttenuation(int level) {
	level = clampi(level, 0, 99);
	return level >= 20 ? 99 - level : 127 - kLevelLut[level];
}

// TABLE_OP_FREQ_COARSE: 4096 * log2(coarse), coarse 0 being 0.5. (Not quite
// the rounded logarithm for 5, 7, 13, 17, 19, 23 and 25: the ROM values.)
static const uint16_t kCoarseLog[32] = {
	0xF000, 0x0000, 0x1000, 0x195C, 0x2000, 0x2528, 0x295C, 0x2CEC, 0x3000, 0x32B8, 0x3528,
	0x375A, 0x395C, 0x3B34, 0x3CEC, 0x3E84, 0x4000, 0x4168, 0x42B8, 0x43F8, 0x4528, 0x4648,
	0x475A, 0x4860, 0x495C, 0x4A4C, 0x4B34, 0x4C14, 0x4CEC, 0x4DBA, 0x4E84, 0x4F44,
};
// TABLE_OP_FREQ_FIXED: 1, 10, 100, 1000 Hz, 4096 * log2(10) apart.
static const uint16_t kFixedLog[4] = {0x0000, 0x3526, 0x6A4C, 0x9F74};

// TABLE_MIDI_VEL: a MIDI velocity (>> 2) to the time between the two contacts
// of a key, which is what the keyboard of the DX7 measures: 0 is the hardest.
static const uint8_t kMidiVelocity[32] = {110, 100, 90, 85, 80, 75, 70, 65, 58, 54, 50, 46, 42, 38, 34, 30,
	28, 26, 24, 22, 20, 18, 16, 14, 12, 10, 8, 6, 4, 2, 1, 0};
// TABLE_OP_VOLUME_VELOCITY_SCALE: that time (>> 2) to an attenuation.
static const uint8_t kVelocityScale[32] = {0, 4, 12, 21, 30, 40, 46, 52, 58, 64, 70, 76, 82, 88, 94, 100,
	103, 106, 109, 112, 114, 116, 118, 120, 122, 124, 126, 128, 130, 131, 132, 133};

// TABLE_KBD_SCALING_CURVE_EXP and _LIN: 36 entries each, indexed by the
// distance from the break point in groups of three keys. The firmware reads
// up to three bytes past their end for extreme break points: those bytes (the
// start of the next table in the ROM) are appended here.
static const uint8_t kScalingExp[39] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 14, 16, 19, 23, 28, 33, 39, 47, 57,
	67, 80, 95, 113, 134, 160, 190, 224, 255, 255, 255, 255, 255, 255, 255, 255, 0, 8, 16};
static const uint8_t kScalingLin[39] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120, 128, 136,
	144, 152, 160, 168, 178, 184, 192, 200, 208, 216, 224, 232, 240, 248, 255, 255, 255, 255, 127, 122, 118};

// TABLE_PITCH_EG_RATE and TABLE_PITCH_EG_LEVEL. (The same numbers are in
// pitchenv.cc of [msfa], Apache-2.0, as pitchenv_rate and pitchenv_tab + 128.)
static const uint8_t kPitchEgRate[100] = {1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11,
	12, 12, 13, 13, 14, 14, 15, 16, 16, 17, 18, 18, 19, 20, 21, 22, 23, 24, 25, 26,
	27, 28, 30, 31, 33, 34, 36, 37, 38, 39, 41, 42, 44, 46, 47, 49, 51, 53, 54, 56,
	58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 79, 82, 85, 88, 91, 94, 98, 102, 106, 110,
	115, 120, 125, 130, 135, 141, 147, 153, 159, 165, 171, 178, 185, 193, 202, 211, 232, 243, 254, 255};
static const uint8_t kPitchEgLevel[100] = {0, 12, 24, 33, 43, 52, 60, 67, 72, 76, 79, 82, 85, 87, 89, 91, 93, 95, 96, 97,
	98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117,
	118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137,
	138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157,
	158, 159, 160, 161, 162, 163, 166, 168, 171, 174, 177, 181, 186, 193, 201, 210, 220, 231, 243, 255};

// TABLE_PITCH_MOD_SENS.
static const uint8_t kPitchModSens[8] = {0, 10, 20, 33, 55, 92, 153, 255};

/** The tables that a formula gives: computed once. */
struct Tables {
	// [Shirriff 3]: for a 10-bit input n, the angle is (n + 0.5) / 1024 of a
	// quarter turn and the ROM holds -log2(sin) as the integer
	// int(y * 1024 + 0.5002), on 14 bits.
	uint16_t logSin[1024];
	// [Shirriff 2, footnote 2]: round(2^(n / 1024) * 2048), 12 bits with the
	// leading one.
	uint16_t exp2[1024];
	// TABLE_OP_FREQ_FINE [ROM]: floor(4096 * log2(1 + fine / 100)).
	uint16_t fineLog[100];
	// TABLE_AMP_MOD [ROM]: a linear gain n / 256 as an attenuation in 1/32 of
	// an octave, floor(-32 * log2(n / 256)), 255 for 0 and 1.
	uint8_t ampMod[256];
	// TABLE_LFO_SIN [ROM]: a quarter of a sine, round(127 * sin) at the
	// middle of each of 64 steps.
	uint8_t lfoSin[64];

	Tables() {
		for (int n = 0; n < 1024; n++) {
			double y = -std::log2(std::sin((n + 0.5) / 1024.0 * kPi / 2.0));
			logSin[n] = (uint16_t) (int) (y * 1024.0 + 0.5002);
			exp2[n] = (uint16_t) std::lround(std::exp2(n / 1024.0) * 2048.0);
		}
		for (int f = 0; f < 100; f++)
			fineLog[f] = (uint16_t) std::floor(4096.0 * std::log2(1.0 + f / 100.0) + 1e-9);
		ampMod[0] = ampMod[1] = 255;
		for (int n = 2; n < 256; n++)
			ampMod[n] = (uint8_t) std::floor(-32.0 * std::log2(n / 256.0) + 1e-9);
		for (int i = 0; i < 64; i++)
			lfoSin[i] = (uint8_t) std::lround(127.0 * std::sin((i + 0.5) / 64.0 * kPi / 2.0));
	}
};

inline const Tables& tables() {
	static const Tables t;
	return t;
}

/** The exponential circuit of the OPS [Shirriff 2]: a 14-bit logarithm, four
bits of octave and ten of fraction, to a linear value. The ROM value is
shifted left by the octave, then the result is cut to 22 bits for a frequency
and to 14 bits for a signal. */
inline uint32_t expFrequency(int logValue) {
	logValue = clampi(logValue, 0, 16383);
	return ((uint32_t) tables().exp2[logValue & 1023] << (logValue >> 10)) >> 5;
}
inline int expSignal(int logValue) {
	return (int) (((uint32_t) tables().exp2[logValue & 1023] << (logValue >> 10)) >> 13);
}

/** Frequency of an operator for the logarithm that the EGS sends, with ten
fractional bits: the phase accumulator has 23 bits [Shirriff 1]. A logarithm
of 16 would be half the sampling rate. */
inline double hzOfIncrement(uint32_t increment) {
	return increment * kNativeRate / 8388608.0;
}

}  // namespace fm7
