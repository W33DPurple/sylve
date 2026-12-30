// Wave 2.2: one voice. Two digital oscillators read the wave memory; their
// words go to one eight-bit D/A converter, then to the analog part of the
// voice board: the SSM2044 low-pass filter and half a CEM3360 amplifier. The
// control program (the 6809 of the I/O board) computes the envelopes and the
// modulations a few hundred times a second and writes them to the oscillator
// board and, through three D/A converters and one sample-and-hold per voice,
// to the filter and the amplifier. Free of <rack.hpp>.
//
// Sources: those of Waves.hpp, and
//   [DS]  Solid State Micro Technology, "SSM 2044", 1981, and [DS2] Sound
//         Semiconductor, "SSI2144", 2018, and [PT] US patent 4,404,529: kept
//         with the Poly 6 of this repository (POLYSIX/ref/docs), whose model
//         of the chip is reused here.
// The voice board of the Wave 2.2 is drawn on [SM22 p.23] ("PCB OF4 ANALOG")
// and its control voltage part on [SM22 p.24] and [SM23 p.34] ("OF 4 C.V.
// Processors").
#pragma once
#include "Patch.hpp"
#include "../../core/Halfband.hpp"
#include <limits>

namespace wave22 {

// ---------------------------------------------------------------------------
// From the oscillators to the filter [SM22 p.23]
// ---------------------------------------------------------------------------

// One AD558 per voice (IC47, IC48) takes its eight bits from the "sound RAM
// data" lines when its enable line is pulsed. There is no adder on those
// lines, on this board or on the oscillator board [SM23 p.26]: the words of
// the oscillator and of the sub-oscillator reach the converter in turn, and
// the filter behind it, which stops far below their alternation, leaves their
// mean. With the sub-oscillator off, its turn is taken to carry the middle of
// the scale, so one oscillator alone is half the swing (est.).
//
// The AD558 is wired for 0 to 10 V (its select pin to ground, +12 V supply).
// C19 2.2 uF and R90 68k lead to pin 1 of the SSM2044, R91 220 ohm from there
// to ground: 1 / 310, so a wave that uses the whole eight bits is +/-16 mV at
// the pin. The input of the chip is a differential pair, i = tanh(v / 2 VT)
// with 2 VT = 52 mV ([PT]; [DS2] gives the input as nominally +/-20 mV,
// clipping at +/-50 mV: see POLYSIX/ref/docs/SOURCES_filter.md): 16 / 52.
static constexpr float kInputDrive = 0.309f;
// The same chip as in the Poly 6 (POLYSIX/src/dsp/Voice.hpp, where these two
// figures are derived from [DS], [DS2] and [PT]).
static constexpr float kQCellDrive = 2.43f;
static constexpr float kOutputClip = 0.97f, kOutputKnee = 0.15f;
// C19 against R90 + R91: 1.06 Hz. Behind the filter, Ca27 1 uF against R105
// 47k: 3.4 Hz.
static constexpr float kInputHighpassHz = 1.06f, kOutputHighpassHz = 3.39f;

// ---------------------------------------------------------------------------
// The control voltages [SM23 p.18, p.34; SM22 p.23]
// ---------------------------------------------------------------------------

// Three AD558 on the I/O board, one for the amplifiers, one for the filters,
// one for the resonances: eight bits each. Each voice has a switch (4066), a
// 33 nF capacitor and a follower per voltage. Behind the follower, the
// amplifier and filter voltages go through R 2.2k, then 330k and 100k that
// two more switches can each short, into a second 33 nF: a lag that the
// control program sets, voice by voice, to one of four time constants. The
// resonance has none.
static const float kLagSeconds[4] = {72.6e-6f, 3.37e-3f, 10.96e-3f, 14.26e-3f};
/** Which lag the program chooses is in the firmware. Here: none for a step
that must be heard as a step (an attack of zero), and the longer the slower
the envelope moves (est.). */
inline int lagFor(float seconds) {
	return seconds <= 0.f ? 0 : (seconds < 0.05f ? 1 : (seconds < 0.3f ? 2 : 3));
}

// Filter. The voltage of the converter reaches pin 13 through R95 39k against
// R94 2k2 (and R96, R97), 1 / 19; the pin moves the cutoff by 18 mV per
// octave [DS]. The full scale of that converter is set by a 1k resistor on
// its select pin and is not derivable from the drawing: with the nominal
// 2.56 V the 256 steps would cover 7.4 octaves. The manual wants more: at 0
// "man hört nichts mehr", at 63 "werden keine Obertöne unterdrückt"
// [OM p.17]. Ten octaves are taken, 47 cents per step (est.). The trimmer of
// each voice (Ra113) places that range; it is set here so that the top is
// 22 kHz (est.). That frequency is where each of the four poles is 3 dB
// down: the filter as a whole is 3 dB down at 0.43 times it.
static constexpr float kCutoffLowHz = 21.5f, kCutoffOctaves = 10.f;
static constexpr float kFilterStepsPerSemitone = 255.f / (12.f * kCutoffOctaves);
// The VCF jack of the rear panel comes in through R96 100k: 2.2k / 102k per
// volt at the pin, 1.17 octave per volt. Its direction is taken upwards (est.).
static constexpr float kVcfInOctavesPerVolt = 1.17f;
// Resonance. The Q pin is a diode drop in series with 900 ohm [DS]: nothing
// flows under 0.7 V. The trimmer of each voice (Ra112) is set "so that the
// filter resonance is directly before self-oscillation" [SM23 p.3; the same
// sentence, typed, in SM22 p.3]: the filter of the Wave does not oscillate. How far below is "directly before"
// is not said: a feedback of 3.85 where 4 oscillates (est.). The full scale of
// the converter is taken at its nominal 2.56 V (est.).
static constexpr float kMaxFeedback = 3.85f, kQPinVolts = 0.7f, kCvFullScale = 2.56f;

/** Feedback of the filter for the resonance converter, 0..255. EMPHASIS has
16 steps [OM p.31]; the program is taken to send 17 per step (est.), so the
first four steps stay under the diode and do nothing. */
inline float filterFeedback(int dac) {
	float volts = dac * (kCvFullScale / 255.f) - kQPinVolts;
	return volts > 0.f ? kMaxFeedback * volts / (kCvFullScale - kQPinVolts) : 0.f;
}

// Amplifier: the CEM3360 has its Vo and Ve pins joined, its linear control
// [SM22 p.23]: the gain follows the converter, 256 levels.

// Level. 16 mV at the pin of the filter is 128 uA at its output [DS2: 20 mV
// give 160 uA], 6 V behind R107 47k, and the amplifier, 47k in and 47k out,
// keeps it: a voice whose two oscillators use the whole eight bits leaves the
// board at +/-6 V, one oscillator alone at +/-3 V. The gains of the output
// matrix and of MASTER VOLUME on the mother board were not read: the module
// gives +/-5 V for one oscillator at the default of MASTER VOLUME.
static constexpr float kVoiceVolts = 10.f;

// ---------------------------------------------------------------------------
// From the rate of the oscillators to that of the host
// ---------------------------------------------------------------------------

/** The words of the converter come at 195 kHz and the analog part is computed
at the rate of the host: a windowed sinc, as in the FM 7 of this repository
(DX7/src/dsp/Fm7.hpp). The staircase of the converter keeps everything that
the host rate can carry, images and aliases included; what is above goes, as
it does in the ear. */
struct Kernel {
	static constexpr int kTaps = 96, kPhases = 32;
	std::vector<float> rows;  // (kPhases + 1) rows of kTaps

	static double bessel(double x) {
		double sum = 1.0, term = 1.0;
		for (int k = 1; k < 30; k++) {
			term *= (x / (2.0 * k)) * (x / (2.0 * k));
			sum += term;
		}
		return sum;
	}

	/** `cutoff` is in cycles per oscillator sample. */
	void design(double cutoff) {
		rows.assign((size_t) (kPhases + 1) * kTaps, 0.f);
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
				rows[(size_t) p * kTaps + j] = (float) (row[j] / sum);
		}
	}
};

// ---------------------------------------------------------------------------
// The parts of a voice
// ---------------------------------------------------------------------------

/** The SSM2044, taken from the Poly 6 of this repository (POLYSIX/src/dsp/
Voice.hpp, struct Ssm2044, where the equations are derived from the patent and
the data sheets): an input pair, three one-pole stages, the output stage that
undoes the squeeze of the input pair, and the resonance, a third pair fed by
the Q current. In units of 2 VT, with a = kInputDrive, b = kQCellDrive and
q b = k (4 at oscillation):
    y0 = tanh(a x - q tanh(b w)),   y1, y2, y3 = three one-poles of y0,
    dw/dt = wc (y3 - tanh(w)),      out = clip(w) / a.
Trapezoidal stages, the loop solved without a one-sample delay by Newton's
method between two bounds. Only the drive differs: the Wave feeds the chip
with 16 mV where the Polysix gives it 28. */
struct Ssm2044 {
	float z1 = 0.f, z2 = 0.f, z3 = 0.f, z4 = 0.f;

	void reset() {
		z1 = z2 = z3 = z4 = 0.f;
	}

	/** tanh for |x| < 3, flat beyond. */
	static float sat(float x) {
		x = clampf(x, -3.f, 3.f);
		float x2 = x * x;
		return x * (27.f + x2) / (27.f + 9.f * x2);
	}
	static float satSlope(float x) {
		if (std::fabs(x) >= 3.f)
			return 0.f;
		float x2 = x * x;
		float d = 27.f + 9.f * x2;
		return ((27.f + 3.f * x2) * d - x * (27.f + x2) * 18.f * x) / (d * d);
	}
	static float clip(float w) {
		float m = std::fabs(w);
		if (m <= kOutputClip - kOutputKnee)
			return w;
		float over = std::min(m, kOutputClip + kOutputKnee) - (kOutputClip - kOutputKnee);
		float y = kOutputClip - kOutputKnee + over - over * over * (0.25f / kOutputKnee);
		return w < 0.f ? -y : y;
	}

	/** `g` is tan(pi * fc / sampleRate), `k` the feedback (4 = oscillation). */
	float process(float in, float g, float k) {
		const float drive = kQCellDrive;
		float b = 1.f / (1.f + g);
		float a = g * b;
		float s3 = b * (a * a * z1 + a * z2 + z3);
		float ga3 = g * a * a * a;
		float x = in * kInputDrive;
		float q = k * (1.f / drive);

		float c = g * s3 + z4;
		float span = g + ga3;
		float lo = c - span, hi = c + span;
		float w = clampf((ga3 * x + c) / (1.f + g + ga3 * k), lo, hi);
		for (int i = 0; i < 3; i++) {
			float v = x - q * sat(drive * w);
			float f = w + g * sat(w) - ga3 * sat(v) - c;
			if (f > 0.f)
				hi = w;
			else
				lo = w;
			float next = w - f / (1.f + g * satSlope(w) + ga3 * k * satSlope(v) * satSlope(drive * w));
			w = (next >= lo && next <= hi) ? next : 0.5f * (lo + hi);
		}
		float u = sat(x - q * sat(drive * w));

		float v = (u - z1) * a;
		float y1 = v + z1;
		z1 = y1 + v;
		v = (y1 - z2) * a;
		float y2 = v + z2;
		z2 = y2 + v;
		v = (y2 - z3) * a;
		float y3 = v + z3;
		z3 = y3 + v;
		v = g * (y3 - sat(w));
		float w4 = v + z4;
		z4 = w4 + v;
		return clip(w4) * (1.f / kInputDrive);
	}
};

/** ADSR 1 and ADSR 2, as the program steps them: once per control period.
The level is 0..1. The rise is a straight line; the falls go a fraction of
the way at each step (est.). */
struct Adsr {
	enum Stage { IDLE, ATTACK, DECAY, RELEASE };
	Stage stage = IDLE;
	float level = 0.f;
	bool held = false;

	void reset() {
		stage = IDLE;
		level = 0.f;
		held = false;
	}

	/** `finish`: the key is let go during the rise and the rise goes on to
	its peak before the release (ADSR 2 with an attack above 52, [OM p.18]). */
	void gate(bool on, bool finish = false) {
		held = on;
		if (on)
			stage = ATTACK;
		else if (stage != IDLE && !(stage == ATTACK && finish))
			stage = RELEASE;
	}

	float step(float attack, float decay, float sustain, float release) {
		switch (stage) {
			case ATTACK:
				level = attack > 0.f ? level + kControlPeriod / attack : 1.f;
				if (level >= 1.f) {
					level = 1.f;
					stage = held ? DECAY : RELEASE;
				}
				break;
			case DECAY:
				level += (sustain - level) * decay;
				break;
			case RELEASE:
				level -= level * release;
				if (level < 1.f / 512.f) {
					level = 0.f;
					stage = IDLE;
				}
				break;
			default:
				break;
		}
		return level;
	}
};

/** AD 3: up, then down, whatever the key does (est.). */
struct Ad {
	enum Stage { IDLE, ATTACK, DECAY };
	Stage stage = IDLE;
	float level = 0.f;

	void reset() {
		stage = IDLE;
		level = 0.f;
	}
	void trigger() {
		stage = ATTACK;
	}
	float step(float attack, float decay) {
		if (stage == ATTACK) {
			level = attack > 0.f ? level + kControlPeriod / attack : 1.f;
			if (level >= 1.f) {
				level = 1.f;
				stage = DECAY;
			}
		}
		else if (stage == DECAY) {
			level -= level * decay;
			if (level < 1.f / 512.f) {
				level = 0.f;
				stage = IDLE;
			}
		}
		return level;
	}
};

/** What the eight voices share, filled by the engine. */
struct Shared {
	const Patch* patch = nullptr;
	const Wave* lower = nullptr;  // the 64 waves of the table
	const Wave* upper = nullptr;  // the 64 waves of the upper table
	const Kernel* kernel = nullptr;
	float sampleRate = 48000.f;
	double ratio = 4.0;           // oscillator samples per sample of the host
	float lag[4] = {1.f, 1.f, 1.f, 1.f};
	float highpassIn = 0.f, highpassOut = 0.f;
	// What the program derives from the patch once for all the voices.
	float attack1 = 0.f, decay1 = 1.f, sustain1 = 0.f, release1 = 1.f;
	float attack2 = 0.f, decay2 = 1.f, sustain2 = 1.f, release2 = 1.f;
	float attack3 = 0.f, decay3 = 1.f;
	float delay = 0.f;
	// The LFO and the hands of the player.
	float lfo = 0.f;      // -1..1
	float wheel = 0.f;    // 0..1
	float touch = 0.f;    // 0..1
	float bend = 0.f;     // -1..1
	float wavesIn = 0.f;  // 0..1: the WAVES jack of the strip
	float vcfIn = 0.f;    // volts: the VCF jack
	// (2026-11-05, PushRack "Analog character") Set by the host, off here
	// (the replica, to the sample): the filters at twice the rate (the shared
	// half-band of core/Halfband.hpp around them).
	bool filter2x = false;
};

struct Voice {
	// The oscillator board: [0] the oscillator, [1] the sub-oscillator.
	uint32_t phase[2] = {0, 0};
	int inc[2] = {0, 0};
	int wave[2] = {63, 63};  // 0..127: the table, then the upper table
	bool subOn = false;
	// The engine owns both banks for the lifetime of the voice. Latch their
	// addresses at the control clock, including changes of WAVETABLE.
	const uint8_t* current[2] = {};
	const uint8_t* previous[2] = {};
	static constexpr int kFade = int(kOscRate * 0.001 + 0.5);
	int fade = 0;
	// The clocks of this voice.
	double position = 0.0;
	int untilControl = 0;
	float history[2 * Kernel::kTaps] = {};
	int head = 0;
	// The converters, and what the capacitors hold behind them.
	int dacFilter = 0, dacAmp = 0, dacRes = 0;
	int lagFilter = 1, lagAmp = 1;
	float cvFilter = 0.f, cvAmp = 0.f;
	// (lot 0812E voix) the cutoff's exp2() and tan(), kept while it stands
	float fcOctAt = std::numeric_limits<float>::quiet_NaN(), fcRatio = 1.f;
	float gFcAt = std::numeric_limits<float>::quiet_NaN(), gSrAt = 0.f, gNow = 0.f;
	int gFor = 0;
	// The analog part.
	Ssm2044 vcf;
	halfband::Up2<> vcfUp;       // Shared::filter2x
	halfband::Down2<> vcfDown;
	float hpIn = 0.f, hpOut = 0.f;
	// The control program.
	Adsr env1, env2;
	Ad env3;
	float delayLevel = 0.f;
	float modOsc = 0.f, modSub = 0.f;  // semitones the program adds to each pitch
	float pitch = 0.f;                 // volts of the key
	float velocity = 1.f;
	int number = 0;
	bool gate = false;
	bool active = false;
	bool settle = false;               // PHASE RESET: the capacitors start settled
	float out = 0.f;

	void reset(int index) {
		number = index;
		// The memories of the phases hold anything when the power comes on.
		phase[0] = (0x3A7F1u * (uint32_t) (2 * index + 1)) & kPhaseMask;
		phase[1] = (0x5C2B3u * (uint32_t) (2 * index + 2)) & kPhaseMask;
		position = 0.0;
		quiet();
		untilControl = kControlSamples * index / kVoices;
		gate = active = settle = false;
		pitch = 0.f;
		velocity = 1.f;
		out = 0.f;
	}

	/** Everything that remembers the note before. */
	void quiet() {
		untilControl = 0;
		current[0] = current[1] = nullptr;
		fade = 0;
		std::fill(history, history + 2 * Kernel::kTaps, 0.f);
		head = 0;
		vcf.reset();
		vcfUp.reset();
		vcfDown.reset();
		hpIn = hpOut = 0.f;
		cvFilter = cvAmp = 0.f;
		dacFilter = dacAmp = 0;
		env1.reset();
		env2.reset();
		env3.reset();
		delayLevel = 0.f;
	}

	void noteOn(float volts, float vel, const Shared& s) {
		pitch = volts;
		velocity = vel;
		if (!active) {
			current[0] = current[1] = nullptr;
			fade = 0;
		}
		if (s.patch->phaseReset) {
			// PHASE RESET, added for Rack: the note starts from nothing, the
			// two oscillators at the beginning of their wave.
			quiet();
			phase[0] = phase[1] = 0;
			position = 0.0;
			settle = true;
		}
		gate = active = true;
		delayLevel = 0.f;
		env1.gate(true);
		env2.gate(true);
		env3.trigger();
		// The program serves the new key at once (est.: on the machine it
		// waits for its turn, a few milliseconds).
		untilControl = 0;
	}

	void noteOff(const Shared& s) {
		gate = false;
		env1.gate(false);
		// "eine Zahl größer als 52, so tritt eine Automatik in Kraft, die auch
		// nach dem Loslassen einer Taste die Lautstärke anschwellen läßt"
		// [OM p.18].
		env2.gate(false, s.patch->a2 > 52);
	}

	/** The key under a held gate: the frequency words follow at once. */
	void setPitch(float volts, const Shared& s) {
		if (volts != pitch) {
			pitch = volts;
			tune(s);
		}
	}

	/** Number of the key for the keyboard modulations: 0 is the lowest C of
	the 61 keys, 33 is the A of TTUNE [OM p.23; ref/seib_wavesim.txt: "MIDI-key
	(69) is the middle A on the wave Keyboard"], which puts key 0 at -2 V. */
	int key() const {
		return clampi((int) std::lround((pitch + 2.f) * 12.f), 0, 60);
	}

	void tune(const Shared& s) {
		const Patch& p = *s.patch;
		// 0 V is C4, nine semitones under the A that TTUNE names.
		float semitones = pitch * 12.f - 9.f + (float) p.semit[number];
		double hz = p.ttune * std::exp2((semitones + modOsc) / 12.0);
		inc[0] = increment(hz);
		hz = p.ttune * std::exp2((semitones + modSub + kDetuneSemitones[p.detu & 7]) / 12.0);
		inc[1] = increment(hz);
		if (p.detu >= 1 && p.detu <= 4)
			inc[1] = std::min(kMaxIncrement, inc[1] + (inc[1] >> (10 - p.detu)));
	}

	/** One turn of the control program for this voice. */
	void control(const Shared& s) {
		const Patch& p = *s.patch;
		// A rise of zero is a step, and is left a step (see lagFor).
		bool struck1 = env1.stage == Adsr::ATTACK && s.attack1 <= 0.f;
		bool struck2 = env2.stage == Adsr::ATTACK && s.attack2 <= 0.f;
		float e1 = env1.step(s.attack1, s.decay1, s.sustain1, s.release1);
		float e2 = env2.step(s.attack2, s.decay2, s.sustain2, s.release2);
		float e3 = env3.step(s.attack3, s.decay3);
		delayLevel = s.delay > 0.f ? std::min(1.f, delayLevel + kControlPeriod / s.delay) : 1.f;
		// "Mit dem TOUCH-Sensor erreichen Sie bei vollem Tastendruck die vom
		// Modulationsrad eingestellte Tiefe ... Bei Einsatz des TOUCH-Sensors
		// hat die DELAY-Einstellung keine Funktion" [OM p.27].
		float depth = s.wheel * (p.tm ? s.touch : delayLevel);
		int k = key();
		bool bendPitch = p.bd == BEND_PITCH || p.bd == BEND_PITCH_FILTER || p.bd == BEND_PITCH_WAVES;
		bool bendFilter = p.bd == BEND_FILTER || p.bd == BEND_PITCH_FILTER || p.bd == BEND_FILTER_WAVES;
		bool bendWaves = p.bd == BEND_WAVES || p.bd == BEND_PITCH_WAVES || p.bd == BEND_FILTER_WAVES;

		// --- Pitch: bender, vibrato, envelope 3 [OM p.22-23, p.27] ---------
		float bend = s.bend * kBendSemitones[p.bi & 3];
		float vibrato = s.lfo * depth * kVibratoSemitones;
		float sweep = e3 * env3Semitones(p.env3Att);
		modOsc = (bendPitch ? bend : 0.f) + (p.mo ? vibrato : 0.f) + (p.eo ? sweep : 0.f);
		modSub = (bendPitch || p.bd == BEND_SUB ? bend : 0.f) + (p.ms ? vibrato : 0.f) + (p.es ? sweep : 0.f);
		tune(s);

		// --- Waves [OM p.19-22] ----------------------------------------------
		// ENVELOPE 1 - WAVES "zeigt immer die Anzahl der aufgerufenen Wellen":
		// 32 steps. The place in the table is a whole number: the waves follow
		// one another in steps.
		int travel = (int) (e1 * (float) (steps32(p.env1Waves) * 2 + (p.env1Waves >= 62 ? 1 : 0)));
		travel += (int) (k * kKeyWaves[p.kw & 7]);
		if (p.mw)
			travel += (int) ((0.5f + 0.5f * s.lfo) * depth * kLfoWaves);
		if (p.tw)
			travel += (int) (s.touch * kTouchWaves);
		if (bendWaves)
			travel += (int) std::lround(s.bend * kBendWaves);
		travel += (int) std::lround(s.wavesIn * 63.f);
		int base = p.uw ? kTableWaves : 0;
		// Past wave 63 the course goes on in the upper table, and from the
		// upper table back into the lower one [OM p.20, p.22]: seven bits.
		int main = p.wavesOsc + travel;
		wave[0] = (base + main) & 127;
		subOn = p.sw != SUB_OFF;
		int sub = p.wavesSub;
		if (p.sw == SUB_PARALLEL)
			sub += main;
		else if (p.sw == SUB_ENV3)
			sub += (int) (e3 * (float) (steps16(p.env3Att) * 4));
		wave[1] = (base + sub) & 127;
		// Keep the discrete addresses and phase. Bridge only the DAC change,
		// for less than a fifth of a control period.
		auto address = [&](int i) {
			return i < kTableWaves ? s.lower[i] : s.upper[i - kTableWaves];
		};
		const uint8_t* mainWave = address(wave[0]);
		const uint8_t* subWave = subOn ? address(wave[1]) : nullptr;
		if (current[0] != mainWave || current[1] != subWave) {
			previous[0] = current[0];
			previous[1] = current[1];
			fade = current[0] ? kFade : 0;
			current[0] = mainWave;
			current[1] = subWave;
		}

		// --- Filter: 256 steps [OM p.17, p.30] -------------------------------
		float f = 4.f * p.cutoff + e1 * (float) steps32(p.env1Vcf) * (255.f / 31.f);
		f += (float) (int) (k * kKeyFilter[p.kf & 7] * kFilterStepsPerSemitone);
		if (p.mf)
			f += s.lfo * depth * kLfoFilterSteps;
		if (p.tf)
			f += s.touch * kTouchFilterSteps;
		if (p.vf)
			f += velocity * kVelocityFilterSteps;
		if (bendFilter)
			f += s.bend * kBendFilterSteps;
		dacFilter = clampi((int) f, 0, 255);
		dacRes = steps16(p.emphasis) * 17;
		lagFilter = struck1 ? 0 : (steps32(p.env1Vcf) == 0 ? 1 : lagFor(segment(env1, s.attack1, p.d1, p.r1)));

		// --- Loudness: 256 steps [OM p.18, p.30] -----------------------------
		// ENVELOPE 2 - LOUDN. has 32 steps. KL: 4 is no influence; below, the
		// top of the keyboard is louder and the bottom softer, above, the
		// other way round; for it "muß der Regler ENVELOPE 2- LOUDN. unter der
		// Maximalstellung stehen": the keyboard adds to the knob, which
		// cannot go above its top. 12 of its 31 steps at the ends (est.).
		float loud = (float) steps32(p.env2Loud) + (4 - p.kl) * (k - 30) * (12.f / (4.f * 30.f));
		float a = e2 * clampf(loud, 0.f, 31.f) / 31.f;
		if (p.vl)
			a *= 0.15f + 0.85f * velocity;
		if (p.tl)
			a *= 0.2f + 0.8f * s.touch;
		if (p.ml)
			a *= 1.f - kTremoloDepth * (0.5f - 0.5f * s.lfo);
		dacAmp = clampi((int) (a * 255.f), 0, 255);
		lagAmp = struck2 ? 0 : lagFor(segment(env2, s.attack2, p.d2, p.r2));
	}

	/** How long the segment an envelope is in lasts, for the choice of the
	lag. */
	static float segment(const Adsr& env, float attack, int decay, int release) {
		if (env.stage == Adsr::ATTACK)
			return attack;
		return 3.f * decayTau(env.stage == Adsr::DECAY ? decay : release);
	}

	/** One sample of the host. Returns the voice as it leaves its board: 0.5
	at the peaks of one oscillator whose wave uses the whole eight bits, 1
	for two (kVoiceVolts makes volts of it). */
	float process(const Shared& s) {
		if (!active)
			return 0.f;
		// --- The oscillator board, at its own rate -----------------------------
		position += s.ratio;
		int n = (int) position;
		position -= n;
		for (int i = 0; i < n; i++) {
			if (untilControl <= 0) {
				control(s);
				untilControl = kControlSamples;
				if (settle) {
					// The filter is where the program puts it, not on its way.
					cvFilter = (float) dacFilter;
					settle = false;
				}
			}
			untilControl--;
			phase[0] = (phase[0] + (uint32_t) inc[0]) & kPhaseMask;
			phase[1] = (phase[1] + (uint32_t) inc[1]) & kPhaseMask;
			auto read = [&](const uint8_t* const* w) {
				float x = (float) w[0][phase[0] >> kAddressShift] - 127.5f;
				if (w[1])
					x += (float) w[1][phase[1] >> kAddressShift] - 127.5f;
				return x;
			};
			float x = read(current);
			if (fade > 0) {
				x += (read(previous) - x) * (fade * (1.f / kFade));
				--fade;
			}
			head = (head + Kernel::kTaps - 1) % Kernel::kTaps;
			history[head] = history[head + Kernel::kTaps] = x * (1.f / 255.f);
		}
		// --- The converter, as the host rate can carry it ------------------------
		double f = position * Kernel::kPhases;
		int row = std::min((int) f, Kernel::kPhases - 1);
		float mix = (float) (f - row);
		const float* ka = &s.kernel->rows[(size_t) row * Kernel::kTaps];
		const float* kb = ka + Kernel::kTaps;
		const float* h = history + head;
		// Two rows of the kernel and a line between them; four sums each, so
		// that the compiler can keep them in one register.
		float a0 = 0.f, a1 = 0.f, a2 = 0.f, a3 = 0.f, b0 = 0.f, b1 = 0.f, b2 = 0.f, b3 = 0.f;
		for (int j = 0; j < Kernel::kTaps; j += 4) {
			a0 += h[j] * ka[j];
			a1 += h[j + 1] * ka[j + 1];
			a2 += h[j + 2] * ka[j + 2];
			a3 += h[j + 3] * ka[j + 3];
			b0 += h[j] * kb[j];
			b1 += h[j + 1] * kb[j + 1];
			b2 += h[j + 2] * kb[j + 2];
			b3 += h[j + 3] * kb[j + 3];
		}
		float x = (a0 + a1) + (a2 + a3);
		x += ((b0 + b1) + (b2 + b3) - x) * mix;

		// --- The analog part ------------------------------------------------------
		hpIn += (x - hpIn) * s.highpassIn;
		x -= hpIn;
		cvFilter += ((float) dacFilter - cvFilter) * s.lag[lagFilter];
		cvAmp += ((float) dacAmp - cvAmp) * s.lag[lagAmp];
		float octaves = cvFilter * (kCutoffOctaves / 255.f) + s.vcfIn * kVcfInOctavesPerVolt;
		// (lot 0812E voix) exp2() and tan() once per move of the cutoff (its lag
		// settles): the same calls on the same floats.
		const float octC = clampf(octaves, -1.f, 10.6f);
		if (octC != fcOctAt) {
			fcOctAt = octC;
			fcRatio = std::exp2(octC);
		}
		float fc = kCutoffLowHz * fcRatio;
		fc = std::min(fc, 0.45f * s.sampleRate);
		const bool newG = fc != gFcAt || s.sampleRate != gSrAt;
		if (newG) {
			gFcAt = fc;
			gSrAt = s.sampleRate;
		}
		float y;
		if (s.filter2x) {
			float a, b;
			vcfUp.process(x, a, b);
			if (newG || gFor != 2) {
				gFor = 2;
				gNow = std::tan(0.5f * (float) kPi * fc / s.sampleRate);
			}
			float g = gNow, k = filterFeedback(dacRes);
			float ya = vcf.process(a, g, k);
			y = vcfDown.process(ya, vcf.process(b, g, k));
		}
		else {
			if (newG || gFor != 1) {
				gFor = 1;
				gNow = std::tan((float) kPi * fc / s.sampleRate);
			}
			y = vcf.process(x, gNow, filterFeedback(dacRes));
		}
		hpOut += (y - hpOut) * s.highpassOut;
		y -= hpOut;
		out = y * cvAmp * (1.f / 255.f);
		if (!gate && env2.stage == Adsr::IDLE && cvAmp < 0.02f) {
			// Nothing to hear: the voice waits for its next key. Its phases
			// stay where they are.
			active = false;
			out = 0.f;
		}
		return out;
	}
};

}  // namespace wave22
