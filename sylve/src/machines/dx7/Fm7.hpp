// FM 7: the whole instrument. `Core` is the digital machine at its own
// sampling rate (49096 Hz): the firmware routines that run on the timer of the
// main CPU, the envelope chip and the operator chip, for 16 voices. `Engine`
// puts the analogue output stage after it and brings the result to the rate of
// the host. Free of <rack.hpp>. Sources: see Tables.hpp.
#pragma once
#include "Egs.hpp"
#include "Ops.hpp"

#include <complex>
#include <vector>

namespace fm7 {

/** The modulation sources of the FUNCTION mode. */
enum Source {
	SRC_WHEEL,
	SRC_FOOT,
	SRC_BREATH,
	SRC_AFTER,
	SRC_COUNT
};
enum Assign {
	ASSIGN_PITCH = 1,
	ASSIGN_AMPLITUDE = 2,
	ASSIGN_EG_BIAS = 4,
};

/** What the FUNCTION mode sets: not part of a voice [Manual, "Function
mode"]. */
struct Function {
	uint8_t masterTune = 128;         // 0-255, 128 in the middle: +/-75 cents
	uint8_t bendRange = 2;            // semitones, 0-12
	uint8_t range[SRC_COUNT] = {};    // 0-99
	uint8_t assign[SRC_COUNT] = {};   // Assign bits
	// (lot 0812D repliques) Functions 2, 5, 6 and 7 of the panel, shown inactive
	// before: POLY / MONO, PORTAMENTO MODE (poly: RETAIN / FOLLOW, the same
	// here, there is no sustain pedal; mono: FINGERED / FULL TIME), GLISSANDO,
	// PORTAMENTO TIME 0-99. All at 0: the engine as it always was.
	uint8_t mono = 0, portaMode = 0, glissando = 0, portaTime = 0;
};

/// (lot 0812D repliques) The portamento: a constant rate (the time grows with
/// the interval), from 2 ms to about 5 s an octave over PORTA TIME 1-99 (est.:
/// the firmware's table is not reproduced). In 1/4096 octave per tick of the
/// firmware (375.26 Hz).
inline int portaStep(int time) {
	if (time <= 0)
		return 1 << 20;
	double secondsPerOctave = 0.002 * std::pow(2500.0, (time - 1) / 98.0);
	int st = (int) std::lround(4096.0 / (secondsPerOctave * 375.26));
	return st < 1 ? 1 : st;
}

struct Core {
	struct Voice {
		Envelope env[kOps];
		OpsVoice ops;
		uint8_t total[kOps] = {255, 255, 255, 255, 255, 255};
		int8_t rateDelta[kOps] = {};
		uint32_t increment[kOps] = {};
		double detune[kOps] = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
		int level[kOps] = {};
		int key = 60, velocity = 100;
		int keyLog = 0;
		int fine = 0;                       // pitch offset, 4096 to the octave
		int voiceLog = 0, detuneLog = -1;
		int pitchEg = kPitchEgCentre;       // M_VOICE_PITCH_EG_CURR_LEVEL
		uint8_t pitchStage = 5;             // 0-2 running, 3 held, 4 released, 5 over
		bool gate = false, active = false, freqDirty = true;
		int glide = 0;                      // (lot 0812D) the portamento still to go, 1/4096 octave
	};
	// (lot 0812D repliques) The pitch of the last note (keyLog + fine), where
	// the next one glides from; legatoNext: the next noteOn is a legato key of
	// MONO (FINGERED glides only then).
	int lastPitch = -1;
	bool legatoNext = false;

	Patch patch;
	Function fn;
	OpRegisters reg[kOps];
	AlgStep alg[kOps];
	Voice voice[kVoices];

	// The state of the firmware.
	uint16_t lfoPhase = 0, lfoDelay = 0;
	uint16_t lfoIncrement = 990, lfoDelayIncrement = 4864;
	uint8_t lfoFade = 0, lfoRandom = 0;
	int8_t lfoValue = 0;
	uint8_t pitchDepth = 0, ampDepth = 0, pitchSens = 0;
	uint8_t input[SRC_COUNT] = {};  // the controllers, 0-255
	float bend = 0.f;               // -1..1
	int ampMod = 0;                 // AMOD register, 8 bits
	int pitchMod = 0;               // PMOD register, 12 bits signed, 1024 to the octave
	int ampAttenuation[kOps] = {};
	uint32_t counter = 0;           // the sample clock of the envelopes
	int tickPhase = 0;
	bool pitchEgTurn = false, upperHalf = false;

	Core() {
		setPatch(patch);
	}

	// --- Loading a voice [ROM PATCH_ACTIVATE] ---------------------------------

	void setPatch(const Patch& p) {
		patch = p;
		for (int i = 0; i < kOps; i++)
			activateOperator(p.op[i], reg[i]);
		decodeAlgorithm(p.algorithm, alg);
		// PATCH_ACTIVATE_SCALE_LFO_SPEED: 0.06 Hz at 0, 5.7 Hz at 35, 50 Hz at
		// 99 (the increment of a 16-bit phase, 375 times a second).
		int a = p.lfoSpeed == 0 ? 1 : scale99(std::min<int>(p.lfoSpeed, 99));
		int b = (p.lfoSpeed == 0 || a < 160) ? 11 : ((a - 160) >> 2) + 11;
		lfoIncrement = (uint16_t) (a * b);
		// PATCH_ACTIVATE_SCALE_LFO_DELAY.
		int d = 99 - std::min<int>(p.lfoDelay, 99);
		lfoDelayIncrement = (uint16_t) (((d & 15) | 16) << (2 + (d >> 4)));
		pitchDepth = (uint8_t) scale99(std::min<int>(p.lfoPitchDepth, 99));
		ampDepth = (uint8_t) scale99(std::min<int>(p.lfoAmpDepth, 99));
		pitchSens = kPitchModSens[p.pitchModSens & 7];
		// The hardware writes the total level of an operator at key-on only:
		// an edit of the output level is heard from the next note. Here the
		// notes that sound follow at once, so that the level knobs and their
		// automation can be played.
		for (Voice& v : voice) {
			noteLevels(v);
			v.freqDirty = true;
			v.detuneLog = -1;
		}
	}

	void noteLevels(Voice& v) {
		for (int i = 0; i < kOps; i++) {
			v.total[i] = (uint8_t) operatorTotalLevel(reg[i], v.keyLog, v.velocity);
			v.rateDelta[i] = (int8_t) rateScalingDelta(v.keyLog, reg[i].rateScaling);
		}
	}

	// --- Notes [ROM VOICE_ADD, VOICE_REMOVE] ----------------------------------

	/** `key` is a MIDI key (60 is the C in the middle, "C3" for Yamaha),
	`fine` an offset of 1/4096 octave. */
	void noteOn(int index, int key, int velocity, int fine = 0) {
		Voice& v = voice[index];
		v.key = clampi(key + patch.transpose - 24, 0, 127);
		v.velocity = clampi(velocity, 1, 127);
		v.keyLog = keyLogF(v.key);
		v.fine = fine;
		startGlide(v);
		noteLevels(v);
		// The pitch envelope starts from its last level, L4.
		v.pitchEg = kPitchEgLevel[std::min<int>(patch.pitchLevel[3], 99)] << 7;
		v.pitchStage = 0;
		if (patch.lfoDelay != 0) {
			lfoDelay = 0;
			lfoFade = 0;
		}
		if (patch.lfoSync)
			lfoPhase = 0x7FFF;
		// Oscillator key sync: the oscillators begin "at the start of the sine
		// wave cycle each time you play a note" [Manual, quoted in Shirriff 6,
		// with the two bits of the OPS that set and clear it].
		if (patch.oscSync)
			v.ops.sync();
		updateFrequency(v);
		for (int i = 0; i < kOps; i++)
			v.env[i].keyOn(reg[i], v.total[i]);
		v.gate = true;
		v.active = true;
	}

	/// (lot 0812D repliques) The portamento of a note that starts on `v`: from
	/// the last note's pitch, when PORTA TIME is not 0 (MONO FINGERED: legato
	/// keys only). Nothing at all with PORTA TIME 0.
	void startGlide(Voice& v) {
		int to = v.keyLog + v.fine;
		bool want = fn.portaTime > 0 && lastPitch >= 0 && (!fn.mono || fn.portaMode || legatoNext);
		int from = lastPitch;
		// A voice still gliding: from where it is heard.
		v.glide = want ? from - to : 0;
		lastPitch = to;
		legatoNext = false;
	}
	/// (lot 0812D repliques) MONO, a legato key: the voice sounding takes the
	/// new pitch without starting its envelopes again (est.: the hardware's
	/// single trigger), gliding as startGlide says.
	void legatoTo(int index, int key, int fine = 0) {
		Voice& v = voice[index];
		int heard = v.keyLog + v.fine + v.glide;
		v.key = clampi(key + patch.transpose - 24, 0, 127);
		v.keyLog = keyLogF(v.key);
		v.fine = fine;
		lastPitch = heard;
		legatoNext = true;
		startGlide(v);
		v.freqDirty = true;
	}

	void noteOff(int index) {
		Voice& v = voice[index];
		if (!v.gate)
			return;
		v.gate = false;
		v.pitchStage = 4;
		for (int i = 0; i < kOps; i++)
			v.env[i].keyOff(reg[i], v.total[i]);
	}

	/** Moves the pitch of a sounding voice (a slide of the pitch voltage). */
	void setFine(int index, int fine) {
		Voice& v = voice[index];
		if (v.fine != fine) {
			v.fine = fine;
			v.freqDirty = true;
		}
	}

	void updateFrequency(Voice& v) {
		v.freqDirty = false;
		// VOICE_ADD_LOAD_FREQ_TO_EGS.
		int f = v.keyLog + v.pitchEg - kVoiceFreqOffset;
		if (f < 0)
			f = 0;
		f += (fn.masterTune << 1) + v.fine;
		if (v.glide) {  // (lot 0812D repliques) PORTAMENTO; GLISSANDO: in semitones
			int g = v.glide;
			if (fn.glissando)
				g = (int) std::lround(g * 12.0 / 4096.0) * 4096 / 12;
			f += g;
			if (f < 0)
				f = 0;
		}
		v.voiceLog = clampi(f >> 2, 0, 16383);
		// The detune factor moves slowly with the pitch: it is computed again
		// every 16 units (19 cents).
		if ((v.voiceLog >> 4) != v.detuneLog) {
			v.detuneLog = v.voiceLog >> 4;
			for (int i = 0; i < kOps; i++)
				v.detune[i] = detuneFactor(reg[i], v.voiceLog);
		}
		for (int i = 0; i < kOps; i++) {
			uint32_t inc = expFrequency(operatorLogFreq(reg[i], v.voiceLog, pitchMod));
			if (v.detune[i] != 1.0)
				inc = (uint32_t) std::lround(inc * v.detune[i]);
			v.increment[i] = std::min<uint32_t>(inc, 0x3FFFFF);
		}
	}

	// --- The timer interrupt, 375 times a second [ROM HANDLER_OCF] -------------

	/** LFO_GET_AMPLITUDE. */
	void lfoTick() {
		uint32_t d = (uint32_t) lfoDelay + lfoDelayIncrement;
		if (d > 0xFFFF) {
			// The delay is over: the depth fades in.
			lfoFade = (uint8_t) std::min(lfoFade + std::max(lfoDelayIncrement >> 8, 1), 255);
			d = 0xFFFF;
		}
		lfoDelay = (uint16_t) d;
		uint16_t before = lfoPhase;
		lfoPhase = (uint16_t) (lfoPhase + lfoIncrement);
		bool wrapped = !(before & 0x8000) && (lfoPhase & 0x8000);
		uint8_t high = (uint8_t) (lfoPhase >> 8);
		uint8_t a;
		switch (patch.lfoWave) {
			case 0: {  // triangle
				a = (uint8_t) (lfoPhase >> 7);
				if (lfoPhase & 0x8000)
					a = (uint8_t) ~a;
				a = (uint8_t) (a + 128);
				break;
			}
			case 1: a = (uint8_t) ~high; break;                    // saw down
			case 2: a = high; break;                               // saw up
			case 3: a = (lfoPhase & 0x8000) ? 0x80 : 0x7F; break;  // square
			case 4: {  // sine: a quarter wave of 64 steps
				uint8_t n = high & 63;
				if (high & 64)
					n ^= 63;
				a = tables().lfoSin[n];
				if (high & 0x80)
					a = (uint8_t) ~a;
				break;
			}
			default:  // sample and hold: a new value each cycle
				if (wrapped)
					lfoRandom = (uint8_t) (lfoRandom * 179 + 0x11);
				a = lfoRandom;
				break;
		}
		lfoValue = (int8_t) a;
	}

	/** MOD_PROCESS_INPUT_SOURCES, MOD_AMP_LOAD_TO_EGS, MOD_PITCH_LOAD_TO_EGS. */
	void modulationTick() {
		int pitchTotal = 0, ampTotal = 0, biasInput = 0, biasRange = 0;
		for (int s = 0; s < SRC_COUNT; s++) {
			int range = scale99(std::min<int>(fn.range[s], 99));
			int scaled = (range * input[s]) >> 8;
			if (fn.assign[s] & ASSIGN_PITCH)
				pitchTotal += scaled;
			if (fn.assign[s] & ASSIGN_AMPLITUDE)
				ampTotal += scaled;
			if (fn.assign[s] & ASSIGN_EG_BIAS) {
				biasInput += scaled;
				biasRange += range;
			}
		}
		// EG bias: the range is taken off the level, and the controller gives
		// it back.
		int bias = 255 - std::min(std::min(biasInput, 255) + 255 - std::min(biasRange, 255), 255);

		// Amplitude: a linear depth, turned into an attenuation by a table.
		int a = std::min(((lfoFade * ampDepth) >> 8) + std::min(ampTotal, 255), 255);
		a = std::min(a, 255 - bias);
		a = (a * (127 - lfoValue)) >> 8;
		a = std::min(a + bias, 255);
		ampMod = tables().ampMod[255 - a];
		for (int i = 0; i < kOps; i++)
			ampAttenuation[i] = ampModAttenuation(ampMod, reg[i].ampModSens);

		// Pitch: LFO value times sensitivity, times the depth (LFO depth after
		// its delay, plus the controllers), halved, plus the pitch bend.
		int depth = std::min(std::min(pitchTotal, 255) + ((lfoFade * pitchDepth) >> 8), 255);
		int v = lfoValue >= 0 ? (lfoValue * pitchSens) >> 8 : -((-lfoValue * pitchSens) >> 8);
		int m = (v >= 0 ? v * depth : -(-v * depth)) >> 1;
		// The bender: its range in semitones (the table of the firmware and
		// the STEP function are not reproduced) (est.).
		m += (int) std::lround(bend * fn.bendRange * 16384.f / 12.f);
		int mod = clampi(m >> 4, -2048, 2047);
		if (mod != pitchMod) {
			pitchMod = mod;
			for (Voice& x : voice)
				x.freqDirty = true;
		}
	}

	/** PITCH_EG_PROCESS: every other interrupt. */
	void pitchEgTick() {
		for (Voice& v : voice) {
			if (v.pitchStage == 3 || v.pitchStage == 5)
				continue;
			int segment = std::min<int>(v.pitchStage, 3);
			int step = kPitchEgRate[std::min<int>(patch.pitchRate[segment], 99)];
			int next = kPitchEgLevel[std::min<int>(patch.pitchLevel[segment], 99)] << 7;
			bool finished;
			if (v.pitchEg == next) {
				finished = true;
			}
			else if (v.pitchEg < next) {
				v.pitchEg += step;
				finished = (v.pitchEg >> 8) >= (next >> 8);
			}
			else {
				v.pitchEg -= step;
				finished = v.pitchEg < 0 || (v.pitchEg >> 8) <= (next >> 8);
			}
			if (finished) {
				v.pitchEg = next;
				v.pitchStage = (uint8_t) (v.pitchStage + 1);
			}
		}
	}

	void firmwareTick() {
		pitchEgTurn = !pitchEgTurn;
		lfoTick();
		modulationTick();
		if (pitchEgTurn)
			pitchEgTick();
		// PORTA_PROCESS writes the frequency of eight voices at each
		// interrupt, the other eight at the next.
		upperHalf = !upperHalf;
		for (int i = 0; i < kVoices / 2; i++)
			voice[i + (upperHalf ? kVoices / 2 : 0)].freqDirty = true;
		// (lot 0812D repliques) The portamento goes on.
		int step = portaStep(fn.portaTime);
		for (Voice& v : voice)
			if (v.glide) {
				v.glide = v.glide > 0 ? std::max(v.glide - step, 0) : std::min(v.glide + step, 0);
				v.freqDirty = true;
			}
		// A voice whose six envelopes rest below the level where an operator
		// gives anything is left alone until its next note.
		for (Voice& v : voice) {
			if (!v.active || v.gate)
				continue;
			bool quiet = v.ops.memory == 0 && v.ops.feedback[0] == 0 && v.ops.feedback[1] == 0;
			for (int i = 0; i < kOps && quiet; i++)
				quiet = v.env[i].stage == Envelope::IDLE && v.env[i].level < 512;
			if (quiet)
				v.active = false;
		}
	}

	// --- One sample -------------------------------------------------------------

	/** The sum of the 16 voices as the DAC gives them: 8192 is one carrier at
	the full level of a voice. */
	int tick() {
		tickPhase += kTickSamplesDen;
		if (tickPhase >= kTickSamplesNum) {
			tickPhase -= kTickSamplesNum;
			firmwareTick();
		}
		int sum = 0;
		for (Voice& v : voice) {
			if (v.freqDirty)
				updateFrequency(v);
			if (!v.active) {
				// The oscillators run on, as the manual says of a voice without
				// key sync [quoted in Shirriff 6].
				for (int i = 0; i < kOps; i++)
					v.ops.phase[i] = (v.ops.phase[i] + v.increment[i]) & 0x7FFFFF;
				continue;
			}
			for (int i = 0; i < kOps; i++) {
				v.env[i].step(counter, reg[i], v.total[i], v.rateDelta[i]);
				v.level[i] = std::max(v.env[i].level - ampAttenuation[i], 0);
			}
			sum += dacValue(runVoice(v.ops, alg, patch.feedback & 7, v.level, v.increment));
		}
		counter++;
		return sum;
	}
};

// --- The output stage [Circuit] ---------------------------------------------
// The DAC is shared in time by the 16 voices: each one is on its output for
// two of the 16 slots of a sample (two sample and holds in turn, IC53), a
// pulse of an eighth of the period. Their sum (IC56) goes through a low-pass
// filter of five poles:
//   IC54 2/2  3.3k, 8.2 nF to ground, 3.3k, 15 nF from the output, 3.3k,
//             1 nF to ground: 1 / (1 + s (a1 + 3 a3) + 2 s^2 a3 (a1 + a2)
//             + s^3 a1 a2 a3) with a = R C. A real pole at 6.8 kHz and a pair
//             at 11.6 kHz, Q 1.0.
//   IC54 1/2  1.2k, 1.2k, 68 nF from the output, 1 nF to ground: a pair at
//             16.1 kHz, Q 4.1.
// Together: flat to 16 kHz, -14 dB at 20 kHz, -26 dB at half the sampling
// rate, -50 dB at 39 kHz.
//
// The pulses are taken as impulses (their width costs 0.02 dB at 16 kHz), and
// the response of the filter to an impulse is the sum of five decaying
// exponentials, one for each pole: so its output is known exactly at any
// instant, here at four per sample of the machine. What the real output has
// above half the sampling rate, the images that the filter leaves, is in
// there too, and is removed with everything else above the reach of the host
// when the signal is brought to its rate. Not reproduced, because not
// documented: the mismatch of the resistors of the scaler and the settling
// of the DAC, to which the grain of the real machine is often attributed.

struct OutputFilter {
	static constexpr int kOversample = 4;
	double realHz = 0, pair1Hz = 0, pair1Q = 0, pair2Hz = 0, pair2Q = 0;
	// The real pole and one of each pair: pole, weight in the output, step of a
	// quarter sample, and state.
	std::complex<double> pole[3], weight[3], step[3], state[3];

	OutputFilter() {
		// Third-order stage: the roots of its cubic.
		const double r = 3300.0, a1 = r * 8.2e-9, a2 = r * 15e-9, a3 = r * 1e-9;
		const double k1 = a1 + 3.0 * a3, k2 = 2.0 * a3 * (a1 + a2), k3 = a1 * a2 * a3;
		double p = -1.0 / k1;  // the real root, by Newton's method
		for (int i = 0; i < 50; i++) {
			double f = 1.0 + p * (k1 + p * (k2 + p * k3));
			double df = k1 + p * (2.0 * k2 + 3.0 * p * k3);
			p -= f / df;
		}
		// 1 + k1 s + k2 s^2 + k3 s^3 = (1 - s / p) (1 + b s + c s^2).
		double c = -k3 * p, b = k1 + 1.0 / p;
		realHz = -p / (2.0 * kPi);
		pair1Hz = 1.0 / std::sqrt(c) / (2.0 * kPi);
		pair1Q = std::sqrt(c) / b;
		// Second-order stage, unity gain Sallen-Key.
		const double r2 = 1200.0, c1 = 68e-9, c2 = 1e-9;
		pair2Hz = 1.0 / (r2 * std::sqrt(c1 * c2)) / (2.0 * kPi);
		pair2Q = std::sqrt(c1 * c2) / (2.0 * c2);

		auto pairPole = [](double hz, double q) {
			double w = 2.0 * kPi * hz;
			return std::complex<double>(-w / (2.0 * q), w * std::sqrt(1.0 - 1.0 / (4.0 * q * q)));
		};
		pole[0] = p;
		pole[1] = pairPole(pair1Hz, pair1Q);
		pole[2] = pairPole(pair2Hz, pair2Q);
		// H(s) = K / product of (s - pole), K making it 1 at s = 0; the weight of
		// a pole is K over the product of its distances to the four others.
		const std::complex<double> all[5] = {pole[0], pole[1], std::conj(pole[1]), pole[2], std::conj(pole[2])};
		std::complex<double> gain = 1.0;
		for (const std::complex<double>& q : all)
			gain *= -q;
		const int index[3] = {0, 1, 3};
		const double period = 1.0 / kNativeRate;
		for (int k = 0; k < 3; k++) {
			std::complex<double> product = 1.0;
			for (int n = 0; n < 5; n++)
				if (n != index[k])
					product *= all[index[k]] - all[n];
			// An impulse of one sample period; a pair counts twice.
			weight[k] = gain / product * period * (k == 0 ? 1.0 : 2.0);
			step[k] = std::exp(pole[k] * (period / kOversample));
		}
	}
	/** One sample of the machine in, kOversample samples out. */
	void process(double x, float* out) {
		for (int i = 0; i < kOversample; i++) {
			double y = 0.0;
			for (int k = 0; k < 3; k++) {
				state[k] *= step[k];
				if (i == 0)
					state[k] += x;
				y += (weight[k] * state[k]).real();
			}
			out[i] = (float) y;
		}
	}
	void reset() {
		for (int k = 0; k < 3; k++)
			state[k] = 0.0;
	}
};

/** From four times the rate of the machine to the rate of the host: 160 taps
of a sinc under a Kaiser window, 64 positions between two samples and a
straight line between two positions. */
struct Resampler {
	static constexpr int kTaps = 160, kPhases = 64;
	std::vector<float> kernel;  // (kPhases + 1) rows of kTaps
	float history[kTaps * 2] = {};
	int head = 0;

	static double bessel(double x) {
		double sum = 1.0, term = 1.0;
		for (int k = 1; k < 30; k++) {
			term *= (x / (2.0 * k)) * (x / (2.0 * k));
			sum += term;
		}
		return sum;
	}

	/** `cutoff` is in cycles per input sample. */
	void design(double cutoff) {
		kernel.assign((size_t) (kPhases + 1) * kTaps, 0.f);
		const double beta = 8.0, half = kTaps / 2;
		for (int p = 0; p <= kPhases; p++) {
			double sum = 0.0, row[kTaps];
			for (int j = 0; j < kTaps; j++) {
				double t = j - half + (double) p / kPhases;
				double x = 2.0 * cutoff * t;
				double sinc = std::fabs(x) < 1e-9 ? 1.0 : std::sin(kPi * x) / (kPi * x);
				double u = t / half;
				double window = std::fabs(u) >= 1.0 ? 0.0 : bessel(beta * std::sqrt(1.0 - u * u)) / bessel(beta);
				row[j] = sinc * window;
				sum += row[j];
			}
			for (int j = 0; j < kTaps; j++)
				kernel[(size_t) p * kTaps + j] = (float) (row[j] / sum);
		}
	}
	void push(float x) {
		head = (head + kTaps - 1) % kTaps;
		history[head] = history[head + kTaps] = x;
	}
	/** The signal `position` (0..1) of a sample after the centre of the
	window. */
	float read(double position) const {
		double f = position * kPhases;
		int p = std::min((int) f, kPhases - 1);
		float mix = (float) (f - p);
		const float* a = &kernel[(size_t) p * kTaps];
		const float* b = a + kTaps;
		const float* h = history + head;
		float sum = 0.f;
		for (int j = 0; j < kTaps; j++)
			sum += h[j] * (a[j] + (b[j] - a[j]) * mix);
		return sum;
	}
};

// --- The instrument seen from the host ---------------------------------------

/** The position of the VOLUME slider where the INIT VOICE gives +/-5 V: one
carrier of an algorithm that has two, half of the full level of a voice. An
algorithm with one carrier, or two carriers together, reach 10 V. The law of
the slider is a square (est.). */
static constexpr float kVolumeDefault = 0.75f;
static constexpr float kVoltsPerUnit = 5.f / 4096.f;

struct Controls {
	float volume = kVolumeDefault;
	float source[SRC_COUNT] = {};  // 0..1
	float bend = 0.f;              // -1..1
};

/** The pitch, gate and velocity cables: channel n plays voice n. */
struct CvIn {
	int channels = 0;
	float pitch[kVoices] = {};     // 1 V/oct, 0 V = C4 (key 60)
	float gate[kVoices] = {};
	float velocity[kVoices] = {};  // 0-10 V
	bool velocityOn = false;
};

struct Engine {
	Core core;
	OutputFilter filter;
	Resampler resampler;
	double ratio = 1.0, position = 0.0;
	float pending[OutputFilter::kOversample] = {};
	int pendingIndex = 0;
	bool cvGate[kVoices] = {};
	int cvKey[kVoices] = {};
	// The keys of the panel: the voice each one took, -1 if none.
	int8_t keyVoice[128];
	bool keyOwned[kVoices] = {};
	int nextVoice = 0;
	// (lot 0812D repliques) MONO: the keys held, the last on top, and the one
	// voice they play (-1 = none sounding).
	int8_t monoKeys[16];
	int8_t monoVel[16];
	int monoCount = 0, monoVoice = -1;

	Engine() {
		std::fill(keyVoice, keyVoice + 128, (int8_t) -1);
		setSampleRate(48000.f);
	}

	void setSampleRate(float rate) {
		// Samples of the filter per sample of the host.
		ratio = OutputFilter::kOversample * kNativeRate / rate;
		// Just under the lower of the two half rates.
		resampler.design(0.46 * std::min(1.0, 1.0 / ratio));
		filter.reset();
		position = 0.0;
		pendingIndex = 0;
	}

	void setPatch(const Patch& p) {
		core.setPatch(p);
	}

	/** Velocity when nothing says otherwise. */
	static constexpr int kDefaultVelocity = 100;

	/** A key of the panel (MIDI number). Takes the next voice that no cable
	and no other key holds. */
	void keyDown(int key, int velocity, int cvChannels) {
		key = clampi(key, 0, 127);
		if (core.fn.mono) {
			monoDown(key, velocity, cvChannels);
			return;
		}
		if (monoVoice >= 0 || monoCount > 0)
			monoReset();  // MONO was turned off
		if (keyVoice[key] >= 0)
			return;
		for (int n = 0; n < kVoices; n++) {
			int i = (nextVoice + n) % kVoices;
			if (i < cvChannels || keyOwned[i])
				continue;
			nextVoice = (i + 1) % kVoices;
			keyVoice[key] = (int8_t) i;
			keyOwned[i] = true;
			core.noteOn(i, key, velocity);
			return;
		}
	}
	/// (lot 0812D repliques) MONO: one voice, the last key held sounds; a key
	/// while another is held is legato (Core::legatoTo), letting go goes back
	/// to the key under it.
	void monoDown(int key, int velocity, int cvChannels) {
		for (int k = 0; k < monoCount; k++)
			if (monoKeys[k] == key)
				return;
		if (monoCount == 16) {
			for (int k = 1; k < 16; k++) {
				monoKeys[k - 1] = monoKeys[k];
				monoVel[k - 1] = monoVel[k];
			}
			monoCount--;
		}
		monoKeys[monoCount] = (int8_t) key;
		monoVel[monoCount] = (int8_t) clampi(velocity, 1, 127);
		monoCount++;
		if (monoVoice >= 0 && core.voice[monoVoice].gate && keyOwned[monoVoice]) {
			core.legatoTo(monoVoice, key);
			return;
		}
		int v = cvChannels < kVoices ? cvChannels : kVoices - 1;
		monoVoice = v;
		if (keyOwned[v])
			for (int k = 0; k < 128; k++)
				if (keyVoice[k] == v)
					keyVoice[k] = -1;
		keyOwned[v] = true;
		core.noteOn(v, key, velocity);
	}
	void monoUp(int key) {
		int at = -1;
		for (int k = 0; k < monoCount; k++)
			if (monoKeys[k] == key)
				at = k;
		if (at < 0)
			return;
		bool top = at == monoCount - 1;
		for (int k = at + 1; k < monoCount; k++) {
			monoKeys[k - 1] = monoKeys[k];
			monoVel[k - 1] = monoVel[k];
		}
		monoCount--;
		if (!top || monoVoice < 0 || !keyOwned[monoVoice])
			return;
		if (monoCount > 0)
			core.legatoTo(monoVoice, monoKeys[monoCount - 1]);
		else {
			keyOwned[monoVoice] = false;
			core.noteOff(monoVoice);
		}
	}
	/// MONO turned off or on: what the keys held were doing ends.
	void monoReset() {
		if (monoVoice >= 0 && keyOwned[monoVoice]) {
			keyOwned[monoVoice] = false;
			core.noteOff(monoVoice);
		}
		monoCount = 0;
		monoVoice = -1;
	}

	void keyUp(int key) {
		key = clampi(key, 0, 127);
		if (monoCount > 0 || monoVoice >= 0) {
			monoUp(key);
			if (keyVoice[key] < 0)
				return;
		}
		int i = keyVoice[key];
		if (i < 0)
			return;
		keyVoice[key] = -1;
		keyOwned[i] = false;
		core.noteOff(i);
	}

	void readCables(const CvIn& in) {
		for (int i = 0; i < kVoices; i++) {
			bool high = i < in.channels && in.gate[i] >= 1.f;
			if (!high) {
				if (cvGate[i]) {
					cvGate[i] = false;
					core.noteOff(i);
				}
				continue;
			}
			float semitones = in.pitch[i] * 12.f + 60.f;
			if (!cvGate[i]) {
				cvGate[i] = true;
				cvKey[i] = clampi((int) std::lround(semitones), 0, 127);
				int velocity = in.velocityOn ? clampi((int) std::lround(in.velocity[i] * 12.7f), 1, 127) : kDefaultVelocity;
				// A key held on this voice from the panel gives way.
				if (keyOwned[i]) {
					for (int k = 0; k < 128; k++)
						if (keyVoice[k] == i)
							keyVoice[k] = -1;
					keyOwned[i] = false;
				}
				core.noteOn(i, cvKey[i], velocity, (int) std::lround((semitones - cvKey[i]) * 4096.f / 12.f));
			}
			else {
				// The voltage moves under a held gate: the pitch follows, in
				// steps of the 14-bit frequency (1.2 cent).
				core.setFine(i, (int) std::lround((semitones - cvKey[i]) * 4096.f / 12.f));
			}
		}
	}

	/** One sample of the host. Returns volts. */
	float process(const Controls& c, const CvIn& in) {
		for (int s = 0; s < SRC_COUNT; s++)
			core.input[s] = (uint8_t) clampi((int) std::lround(c.source[s] * 255.f), 0, 255);
		core.bend = clampf(c.bend, -1.f, 1.f);
		readCables(in);
		position += ratio;
		while (position >= 1.0) {
			position -= 1.0;
			if (pendingIndex == 0)
				filter.process(core.tick(), pending);
			resampler.push(pending[pendingIndex]);
			pendingIndex = (pendingIndex + 1) % OutputFilter::kOversample;
		}
		float v = clampf(c.volume, 0.f, 1.f) / kVolumeDefault;
		return resampler.read(position) * kVoltsPerUnit * v * v;
	}
};

}  // namespace fm7
