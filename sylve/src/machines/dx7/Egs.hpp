// The envelope side of the DX7: what the main CPU makes of a voice before it
// writes to the EGS chip (YM21290), and what that chip sends to the operator
// chip for each of the 96 operators: a 12-bit level and a 14-bit frequency.
// Free of <rack.hpp>. Sources: see Tables.hpp.
#pragma once
#include "Patch.hpp"

namespace fm7 {

// --- The firmware: from a voice to the registers of the EGS ------------------

/** PATCH_ACTIVATE_SCALE_VALUE [ROM]: 0-99 to 0-255, the high byte of
value * 660. */
inline int scale99(int value) {
	return (value * 660) >> 8;
}

/** VOICE_CONVERT_NOTE_TO_LOG_FREQ [ROM]: a key number to the logarithm of its
frequency, a 14-bit number left aligned in 16 bits, 4096 to the octave. Three
keys make a quarter of an octave: the high byte counts 4 for every 3 keys and
its two low bits (0, 1 or 2 keys) are repeated three times below it, which
is those two bits times 1/3 to within 1/256. So a key is 85 or 86 units of
1/1024 octave instead of 85.33: the second and third keys of each group of
three are 0.4 and 0.8 cent flat. */
inline int keyLogF(int key) {
	key = clampi(key, 0, 127);
	if (key == 0)
		return 0;
	int k = key - 1;
	int high = k + k / 3;
	return (high << 8) | ((high & 3) * 0x54);
}

// The voice frequency written to the EGS is the key, plus the pitch envelope
// (0x4000 at its centre), minus 0x1BA8, plus the master tune (0x100 at its
// centre) [ROM VOICE_ADD_LOAD_FREQ_TO_EGS]. With the 0x232C of the ratio 1.00
// that puts the A above middle C (key 69) at 10443 / 1024 octaves: 440.1 Hz.
static constexpr int kVoiceFreqOffset = 0x1BA8;
static constexpr int kPitchEgCentre = 0x4000;
static constexpr int kMasterTuneCentre = 0x100;
static constexpr int kRatioFreqOffset = 0x232C;
// A fixed frequency of 1 Hz: 0x16AC, 1.417 octaves, since a logarithm of 17
// octaves is the sampling rate [ROM PATCH_ACTIVATE_OPERATOR_PITCH].
static constexpr int kFixedFreqOffset = 0x16AC;

/** The frequency register of an operator [ROM PATCH_ACTIVATE_OPERATOR_PITCH,
TechAn p.59]: 14 bits left aligned, bit 0 set for a fixed frequency. */
inline int operatorFreqRegister(const OpPatch& o) {
	if (o.fixed)
		return ((kFixedFreqOffset + kFixedLog[o.coarse & 3] + o.fine * 136) & 0xFFFF) | 1;
	return ((kRatioFreqOffset + kCoarseLog[o.coarse & 31] + tables().fineLog[std::min<int>(o.fine, 99)]) & 0xFFFF) & ~1;
}

/** What the firmware keeps or writes for one operator when a voice is loaded
or edited. */
struct OpRegisters {
	uint8_t rate[4] = {};    // 6 bits each [TechAn p.59]
	uint8_t level[4] = {};   // 6 bits each, an attenuation [TechAn p.60]
	int freq = 0;            // RF, see operatorFreqRegister
	uint8_t detune = 7;      // as in the voice, 0-14
	uint8_t rateScaling = 0, ampModSens = 0;  // 3 + 2 bits [TechAn p.63]
	bool fixed = false, on = true;
	// M_OPERATOR_KEYBOARD_SCALING_LEVEL_CURVE: the level of the operator for
	// each group of three keys, output level and keyboard scaling together.
	uint8_t curve[43] = {};
	// M_PATCH_OP_SENS: velocity sensitivity as an offset and a multiplier.
	uint8_t sensBase = 15, sensMul = 0;
};

/** PATCH_ACTIVATE_OPERATOR_* [ROM]. */
inline void activateOperator(const OpPatch& o, OpRegisters& r) {
	for (int i = 0; i < 4; i++) {
		// "multiplied by 164, and then shifted >> 8".
		r.rate[i] = (uint8_t) ((std::min<int>(o.rate[i], 99) * 164) >> 8);
		r.level[i] = (uint8_t) (levelAttenuation(o.level[i]) >> 1);
	}
	r.freq = operatorFreqRegister(o);
	r.fixed = o.fixed != 0;
	r.detune = o.detune;
	r.rateScaling = o.rateScaling & 7;
	r.ampModSens = o.ampModSens & 3;
	r.on = o.on != 0;
	// Velocity sensitivity: the multiplier is 32 times the setting, the
	// offset 15 minus twice the setting.
	r.sensMul = (uint8_t) ((o.velocitySens & 7) * 32);
	r.sensBase = (uint8_t) (15 - 2 * (o.velocitySens & 7));

	// Keyboard level scaling [ROM PATCH_ACTIVATE_OPERATOR_KBD_SCALING_LEVEL].
	// The break point is counted from A-1, the 21st key; like the curve it is
	// in groups of three keys.
	int breakGroup = (keyLogF(std::min<int>(o.breakPoint, 99) + 20) >> 8) >> 2;
	int depthLeft = scale99(std::min<int>(o.leftDepth, 99));
	int depthRight = scale99(std::min<int>(o.rightDepth, 99));
	auto linear = [](int curve) { return curve == 0 || curve == 3; };
	auto positive = [](int curve) { return (curve & 2) != 0; };
	const uint8_t* tableLeft = linear(o.leftCurve) ? kScalingLin : kScalingExp;
	const uint8_t* tableRight = linear(o.rightCurve) ? kScalingLin : kScalingExp;
	int level = levelAttenuation(o.outputLevel);
	for (int i = 43; i >= 1; i--) {
		bool right = i > breakGroup;
		int distance = right ? i - breakGroup : breakGroup - i;
		const uint8_t* table = right ? tableRight : tableLeft;
		int scaling = (table[std::min(distance, 38)] * (right ? depthRight : depthLeft)) >> 8;
		if (scaling > 127)
			scaling = 127;
		int a;
		if (positive(right ? o.rightCurve : o.leftCurve))
			a = std::max(level - scaling, 0);
		else
			a = std::min(level + scaling, 127);
		r.curve[i - 1] = (uint8_t) (a << 1);
	}
}

/** VOICE_ADD_LOAD_OPERATOR_DATA_TO_EGS [ROM]: the total level register of an
operator for one note, an attenuation in steps of 0.375 dB [TechAn p.61].
`keyLog` is the logarithm of the key (keyLogF), `velocity` a MIDI velocity.
The least it can be is 4. An operator switched off gets 255. */
inline int operatorTotalLevel(const OpRegisters& r, int keyLog, int velocity) {
	if (!r.on)
		return 255;
	int time = kMidiVelocity[clampi(velocity, 0, 127) >> 2];
	int volume = ((r.sensMul * kVelocityScale[time >> 2]) >> 8) + r.sensBase;
	int total = r.curve[std::min((keyLog >> 8) >> 2, 42)] + std::min(volume, 255);
	return clampi(total, 4, 255);
}

// --- The EGS chip ------------------------------------------------------------
// Its level output is a 12-bit logarithm, 256 steps to the octave (0.0235 dB)
// [msfa Dx7Hardware; TechAn: total level 0.375 dB = 16 steps, segment levels
// 1.5 dB = 64 steps]. The level a segment heads for is
//   4080 - 16 * total level - 64 * segment level, not below 16.
// (That is the scale of [msfa]: with output level 99, segment level 99 and no
// velocity sensitivity the total level register is 15 and the level 3840,
// the "full scale" of their measurements, 15 octaves above nothing. Their
// formula 64 * level + 32 * output level - 4256 is the same thing.)
static constexpr int kEnvFull = 4080;
static constexpr int kEnvFloor = 16;
// "Level immediately rises to 39.98 dB (1700 steps) above the minimum level"
// when an attack starts [msfa Dx7Envelope].
static constexpr int kEnvJump = 1716;
// A segment between two equal levels still takes time: the time a decay of
// about 480 steps would take at its rate. This fits the table that [Dexed]
// measured on two TF1 modules (env.cc, "statics": 40 s at rate 0, 5 s at 20,
// 0.5 s at 40, 10 ms at 76); the chip's reason for it is not known (est.).
// The first segment towards a level of 0 lasts a twentieth of that [Dexed].
static constexpr int kEnvStaticSteps = 480;

/** The clock of the envelopes [msfa Dx7Envelope, "Hardware", and the model in
ref/msfa_wiki_env.html]: at rate 0 a level moves one step every 4096 samples,
and every 4 more of the 6-bit rate double that. The two low bits of the rate
choose how many of 8 clocks act: 4, 5, 6 or 7. From rate 48 on the clock is
the sample and the step is doubled instead. `counter` counts samples. */
inline bool envelopeClock(uint32_t counter, int rate) {
	static const uint8_t pattern[4] = {0xAA, 0xEA, 0xEE, 0xFE};  // 01010101, 01010111, 01110111, 01111111
	int shift = (rate >> 2) - 11;
	if (shift < 0) {
		uint32_t mask = (1u << -shift) - 1;
		if ((counter & mask) != mask)
			return false;
		counter >>= -shift;
	}
	return (pattern[rate & 3] >> (counter & 7)) & 1;
}
inline int envelopeStep(int rate) {
	return 1 << std::max((rate >> 2) - 11, 0);
}

/** Keyboard rate scaling: what is added to the 6-bit rates for a key. [msfa]
measured (sensitivity * x) >> 3 with x = key / 3 - 7 between 0 and 31, which
is the top of the voice frequency the firmware writes, minus 16; [Dexed] adds
the two exceptions. How the chip gets there is not known (est.). */
inline int rateScalingDelta(int keyLog, int sensitivity) {
	int x = clampi(((keyLog + kPitchEgCentre - kVoiceFreqOffset + kMasterTuneCentre) >> 10) - 16, 0, 31);
	int delta = (sensitivity * x) >> 3;
	int rem = x & 7;
	if (sensitivity == 3 && rem == 3)
		delta -= 1;
	else if (sensitivity == 7 && rem > 0 && rem < 4)
		delta += 1;
	return delta;
}

/** One of the 96 envelope generators. */
struct Envelope {
	enum { IDLE = 4 };
	int level = 0;      // 12 bits
	int stage = IDLE;   // 0, 1, 2: towards L1, L2, L3; 3: towards L4
	bool down = false;
	int hold = 0;       // steps left of a segment between equal levels

	static int target(const OpRegisters& r, int totalLevel, int segment) {
		return std::max(kEnvFull - 16 * totalLevel - 64 * r.level[segment], kEnvFloor);
	}

	void begin(int newStage, const OpRegisters& r, int totalLevel) {
		stage = newStage;
		hold = 0;
		if (stage >= IDLE)
			return;
		bool toSilence = stage == 0 && r.level[0] == 63;
		if (toSilence)
			hold = kEnvStaticSteps / 20;
		else if (level == target(r, totalLevel, stage))
			hold = kEnvStaticSteps;
	}

	void keyOn(const OpRegisters& r, int totalLevel) {
		down = true;
		begin(0, r, totalLevel);
	}
	void keyOff(const OpRegisters& r, int totalLevel) {
		if (!down)
			return;
		down = false;
		begin(3, r, totalLevel);
	}

	/** True when nothing moves any more. */
	bool resting() const {
		return stage == IDLE || (stage == 3 && down);
	}

	/** One sample. `rateDelta` is the keyboard rate scaling of the note. */
	void step(uint32_t counter, const OpRegisters& r, int totalLevel, int rateDelta) {
		// At rest on L3 (key held) or on L4: nothing to do unless a register
		// was edited meanwhile, then the segment is run again.
		if (stage == 3 && down) {
			if (level == target(r, totalLevel, 2))
				return;
			stage = 2;
		}
		else if (stage == IDLE) {
			if (level == target(r, totalLevel, 3))
				return;
			stage = 3;
		}
		int goal = target(r, totalLevel, stage);
		int rate = std::min(r.rate[stage] + rateDelta, 63);
		if (hold > 0) {
			if (envelopeClock(counter, rate)) {
				hold -= envelopeStep(rate);
				if (hold <= 0)
					begin(stage + 1, r, totalLevel);
			}
			return;
		}
		if (goal > level) {
			// Attack: the step is 2 for the last octave and one more for each
			// octave below, so the level slows down as it rises: close to a
			// straight line in amplitude [msfa].
			if (level < kEnvJump)
				level = kEnvJump;
			if (envelopeClock(counter, rate))
				level += (17 - (level >> 8)) * envelopeStep(rate);
			if (level >= goal) {
				level = goal;
				begin(stage + 1, r, totalLevel);
			}
		}
		else {
			// Decay: a straight line in decibels.
			if (envelopeClock(counter, rate))
				level -= envelopeStep(rate);
			if (level <= goal) {
				level = goal;
				begin(stage + 1, r, totalLevel);
			}
		}
	}
};

/** Speed of a decay in dB per second for a rate 0-99 and a rate scaling
delta: 0.2819 * 2^(q / 4) * (1 + (q mod 4) / 4) [msfa Dx7Envelope]. */
inline double decayDbPerSecond(int rate99, int rateDelta = 0) {
	int q = std::min(((rate99 * 164) >> 8) + rateDelta, 63);
	double stepsPerSample = (4 + (q & 3)) / 8.0 * std::exp2((q >> 2) - 11);
	return stepsPerSample * kNativeRate * 20.0 * std::log10(2.0) / 256.0;
}

// --- Amplitude modulation ----------------------------------------------------
// The AMOD register is an attenuation of 0.188 dB per step for a sensitivity
// of 3, 48 dB at most [TechAn p.63]: 8 steps of the level. The fractions for
// the sensitivities 1 and 2 are those measured by [Dexed] (dx7note.cc,
// ampmodsenstab: "0, 66, 109, 255").
static const int kAmpModSens[4] = {0, 66, 109, 256};
inline int ampModAttenuation(int amod, int sensitivity) {
	return (amod * 8 * kAmpModSens[sensitivity & 3]) >> 8;
}

// --- Frequency ---------------------------------------------------------------

/** The 14-bit logarithm that the EGS sends for an operator: for a ratio, the
voice frequency plus the pitch modulation plus the ratio; for a fixed
frequency the register alone [Service p.14: "data in the frequency buffer is
modulated by the data stored in the detune, pitch modulation and pitch ratio
buffer"]. That fixed operators take no pitch modulation is (est.). `voiceLog`
and `pitchMod` have ten fractional bits. */
inline int operatorLogFreq(const OpRegisters& r, int voiceLog, int pitchMod) {
	if (r.fixed)
		return r.freq >> 2;
	return clampi(voiceLog + pitchMod + (r.freq >> 2), 0, 16383);
}

/** Detune. The chip applies it according to the key [Service p.14: "detune
data according to key scaling"], and its steps are smaller than the last bit
of the logarithm, so it acts after the exponential (est.). The law is the one
[Dexed] measured on a DX7 (dx7note.cc, osc_freq): for a key of frequency f,
each step moves the pitch by 0.0209 * exp(-0.396 * log2 f) / 7 * log2 f
octaves, about 1 cent at 440 Hz and 1.7 cent at 110 Hz; a fixed frequency
moves by 0.0008 octave per step, upwards only. Returns the factor on the
phase increment. */
inline double detuneFactor(const OpRegisters& r, int voiceLog) {
	int steps = (int) r.detune - 7;
	if (steps == 0)
		return 1.0;
	if (r.fixed)
		return steps > 0 ? std::exp2(steps * 13457.0 / 16777216.0) : 1.0;
	double log2Hz = (voiceLog + (kRatioFreqOffset >> 2)) / 1024.0 - 17.0 + std::log2(kNativeRate);
	if (log2Hz <= 0.0)
		return 1.0;
	return std::exp2(0.0209 * std::exp(-0.396 * log2Hz) / 7.0 * log2Hz * steps);
}

}  // namespace fm7
