// The operator chip of the DX7 (YM21280, "OPS"): 96 phase accumulators, a
// log-sine ROM, an exponential ROM and the circuit that chains six operators
// into one of 32 algorithms. Free of <rack.hpp>. Sources: see Tables.hpp.
//
// The numbers, all from [Shirriff]:
//   phase            23 bits; its top 12 bits address the sine: 2 bits of
//                    quadrant and 10 bits into the quarter-wave ROM
//   log-sine         14 bits, 1024 to the octave, an attenuation
//   level            12 bits from the EGS, 256 to the octave; the logarithm
//                    of the number of carriers is taken off it (COM)
//   operator output  15 bits, two's complement
//   voice output     15 bits, the sum of its carriers, sent to the DAC as a
//                    12-bit mantissa and a shift of 0 to 3 bits
// How these are lined up is not written anywhere, and is deduced (est.):
//   - The level is put on the 14-bit scale by two bits to the left (both
//     have the octave as their unit). With the level 3840 that [msfa] calls
//     full scale, a carrier then peaks at 8192, half of the 15 bits: velocity
//     can still raise it.
//   - An operator output is added to the 12-bit sine address unit for unit.
//     Full scale is then 2 turns of phase each way, a modulation index of
//     4 pi = 12.6, which is what [msfa] and [Dexed] were calibrated to on the
//     hardware (and the 13.1 of the usual DX7 tables).
//   - Feedback: the sum of the last two outputs shifted right by 9 minus the
//     feedback level, 7 being the most [msfa fm_core.cc, measured; Shirriff 1:
//     "a shift of 0 to 6 bits"]; no feedback at level 0.
//   - The negative half of the sine is the negated positive half (two's
//     complement; a plain inversion of the bits would differ by one unit).
#pragma once
#include "Tables.hpp"

namespace fm7 {

/** One entry of the algorithm ROM, decoded. */
struct AlgStep {
	uint8_t sel = 0;        // modulation of the next operator
	uint8_t loadFeedback = 0;
	uint8_t hold = 0, add = 0;  // memory register: C and D
	uint8_t com = 0;        // carriers minus one for the next operator, if a carrier
};

/** The six steps of an algorithm (0-31), in the order the chip runs them:
operator 6 first. */
inline void decodeAlgorithm(int algorithm, AlgStep* steps) {
	for (int i = 0; i < kOps; i++) {
		int e = kAlgorithmRom[algorithm & 31][i];
		steps[i].sel = (uint8_t) (e / 10000);
		steps[i].loadFeedback = (uint8_t) (e / 1000 % 10);
		steps[i].hold = (uint8_t) (e / 100 % 10);
		steps[i].add = (uint8_t) (e / 10 % 10);
		steps[i].com = (uint8_t) (e % 10);
	}
}

/** The sine ROM and the exponential: `index` is the 12-bit phase (more bits
are ignored), `level` the logarithm of the amplitude with ten fractional
bits. */
inline int operatorOutput(uint32_t index, int level) {
	const Tables& t = tables();
	uint32_t n = index & 1023;
	if (index & 1024)
		n ^= 1023;  // second and fourth quarters run backwards
	int x = level - t.logSin[n];
	if (x < 2048)
		return 0;  // nothing is left after the shift
	int magnitude = (int) (((uint32_t) t.exp2[x & 1023] << (x >> 10)) >> 13);
	return (index & 2048) ? -magnitude : magnitude;
}

/** What the chip keeps for a voice. */
struct OpsVoice {
	uint32_t phase[kOps] = {};  // 23 bits; [0] is operator 1
	int feedback[2] = {};       // F register: the last two values
	int memory = 0;             // M register
	int modulation = 0;         // of operator 6, chosen by the step of operator 1

	void sync() {
		for (int i = 0; i < kOps; i++)
			phase[i] = 0;
	}
};

/** One sample of one voice [Shirriff 4]. `level` and `increment` are indexed
by operator, [0] being operator 1: the 12-bit levels and the 22-bit phase
increments. Returns the 15-bit output. */
inline int runVoice(OpsVoice& v, const AlgStep* alg, int feedbackLevel, const int* level, const uint32_t* increment) {
	int mod = v.modulation;
	for (int i = 0; i < kOps; i++) {
		int op = kOps - 1 - i;
		// COM is in the step that precedes the operator.
		int com = alg[(i + kOps - 1) % kOps].com;
		int out = operatorOutput((v.phase[op] >> 11) + (uint32_t) mod, (level[op] << 2) - kComLog[com]);
		v.phase[op] = (v.phase[op] + increment[op]) & 0x7FFFFF;

		const AlgStep& s = alg[i];
		int stored = v.memory;
		int sum = (s.hold ? stored : 0) + (s.add ? out : 0);
		if (s.loadFeedback) {
			v.feedback[1] = v.feedback[0];
			v.feedback[0] = out;
		}
		switch (s.sel) {
			case 1: mod = out; break;
			case 2: mod = sum; break;
			case 3: mod = stored; break;
			case 4: mod = v.feedback[0]; break;
			case 5: mod = feedbackLevel > 0 ? (v.feedback[0] + v.feedback[1]) >> (9 - feedbackLevel) : 0; break;
			default: mod = 0; break;
		}
		v.memory = sum;
	}
	v.modulation = mod;
	return v.memory;
}

/** The output of a voice as it leaves the chip and comes back from the DAC
[Shirriff 5]: 12 bits and a shift. With 5 leading zeros (or ones) the value
is shifted left by 3 and nothing is lost; with 4, by 2, and the last bit is
dropped; with 3, by 1; otherwise the three last bits are dropped. The scaler
after the DAC (R-2R ladder, IC41) divides by the same power of two. */
inline int dacValue(int value) {
	value = clampi(value, -16384, 16383);
	int magnitude = value < 0 ? ~value : value;
	int drop = magnitude < 1024 ? 0 : (magnitude < 2048 ? 1 : (magnitude < 4096 ? 2 : 3));
	return (value >> drop) * (1 << drop);
}

}  // namespace fm7
