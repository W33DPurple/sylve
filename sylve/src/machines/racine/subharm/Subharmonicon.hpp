// Subharmonicon engine: two VCOs with two subharmonic oscillators each, two
// four-step sequencers, four rhythm generators, mixer, ladder filter, two
// attack/decay envelopes, VCA and the 32-point patchbay. Free of <rack.hpp> so
// it can be tested and rendered with the host compiler.
//
// Source for every behaviour, unless a comment says otherwise: Moog
// Subharmonicon User's Manual (ref/manual.pdf, printed page numbers quoted as
// "p. N"). Whatever the manual does not publish is marked "(est.)".
//
// Voltages follow the Rack conventions and the ranges of the manual's patchbay
// table: audio +/-5 V (10 V peak to peak), pitch 1 V/oct, envelopes 0..8 V,
// sequencer CVs -5..+5 V, clock 0..10 V, sequencer clocks and trigger 0..5 V.
#pragma once
#include "Ladder.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace subh {

static constexpr float kPi = 3.14159265358979f;
// Both VCO FREQ knobs run from middle C (262 Hz) to the highest C of a piano
// (4186 Hz): four octaves (p. 18).
static constexpr float kFreqC4 = 261.6256f;
static constexpr float kVcoOctaves = 4.f;
// "The sequencers cannot internally modulate the frequency of the VCOs any
// higher than 10k Hz (approximately)" (p. 28).
static constexpr float kInternalMaxHz = 10000.f;
static constexpr int kSteps = 4;
static constexpr int kRhythms = 4;
static constexpr int kMaxDiv = 16;
// Envelope outputs and the VCA input are 0..8 V (p. 33, 35).
static constexpr float kEnvVolts = 8.f;
// Full VCF EG AMT sweeps the cutoff by this many octaves. (est.)
static constexpr float kEgOctaves = 8.f;
static constexpr float kCutoffMin = 20.f, kCutoffMax = 20000.f;  // p. 23

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

// ---------------------------------------------------------------------------
// Quantizer (p. 17, 21)
// ---------------------------------------------------------------------------

enum Quantize { Q_OFF, Q_12ET, Q_8ET, Q_12JI, Q_8JI, Q_COUNT };

/** Number of steps per octave of a scale: 12, or 7 notes plus the octave for
the scales the panel calls "8". */
inline int scaleSize(int mode) {
	return (mode == Q_8ET || mode == Q_8JI) ? 7 : 12;
}

/** Frequency ratio of degree `i` (0..scaleSize, the last one being the octave).
- 12-ET: 2^(i/12). 8-ET: the major scale taken from it.
- 8-JI: the just major scale printed in the manual, p. 17:
  1/1 9/8 5/4 4/3 3/2 5/3 15/8 2/1.
- 12-JI: the same seven ratios, completed by the usual five-limit chromatic
  degrees 16/15, 6/5, 45/32, 8/5 and 9/5; Moog does not publish these five. (est.) */
inline double scaleRatio(int mode, int i) {
	static const int major[8] = {0, 2, 4, 5, 7, 9, 11, 12};
	static const double just[13] = {1.0, 16.0 / 15, 9.0 / 8, 6.0 / 5, 5.0 / 4, 4.0 / 3, 45.0 / 32, 3.0 / 2, 8.0 / 5, 5.0 / 3,
		9.0 / 5, 15.0 / 8, 2.0};
	switch (mode) {
		case Q_8ET: return std::exp2(major[i] / 12.0);
		case Q_12JI: return just[i];
		case Q_8JI: return just[major[i]];
		default: return std::exp2(i / 12.0);
	}
}

/** The scales as octave fractions, computed once. */
struct ScaleTables {
	float oct[Q_COUNT][13] = {};
	ScaleTables() {
		for (int m = Q_12ET; m < Q_COUNT; m++)
			for (int i = 0; i <= scaleSize(m); i++)
				oct[m][i] = (float) std::log2(scaleRatio(m, i));
	}
};

inline const ScaleTables& scaleTables() {
	static const ScaleTables t;
	return t;
}

/** Nearest note of the scale. `octaves` is a pitch in octaves (or volts)
measured from a C, which is the 1/1 of the just scales: the bottom of the VCO
FREQ knobs is a C, and so is the centre of the STEP knobs. */
inline float quantize(float octaves, int mode) {
	if (mode <= Q_OFF || mode >= Q_COUNT)
		return octaves;
	const float* t = scaleTables().oct[mode];
	int n = scaleSize(mode);
	float base = std::floor(octaves);
	float frac = octaves - base;
	int best = 0;
	float bestDist = 2.f;
	for (int i = 0; i <= n; i++) {
		float d = std::fabs(frac - t[i]);
		if (d < bestDist) {
			bestDist = d;
			best = i;
		}
	}
	return base + t[best];
}

/** Integer chosen by a SUB FREQ or RHYTHM knob: 1 fully clockwise, 16 fully
counter-clockwise, sixteen equal zones (p. 18, 30; the MIDI table p. 42 cuts
the range in sixteen equal zones the same way). */
inline int divisor(float position) {
	int zone = (int) std::floor(clampf(position, 0.f, 1.f) * 16.f);
	return kMaxDiv - std::min(zone, kMaxDiv - 1);
}

// ---------------------------------------------------------------------------
// Oscillators
// ---------------------------------------------------------------------------

/** Two-sample polynomial band-limited step (Valimaki and Huovilainen,
"Antialiasing oscillators in subtractive synthesis", IEEE Signal Processing
Magazine 24(2), 2007). `t` is the phase, `dt` the phase increment. */
inline float polyBlep(float t, float dt) {
	if (dt <= 0.f)
		return 0.f;
	if (t < dt) {
		t /= dt;
		return t + t - t * t - 1.f;
	}
	if (t > 1.f - dt) {
		t = (t - 1.f) / dt;
		return t * t + t + t + 1.f;
	}
	return 0.f;
}

inline float sawWave(float phase, float dt) {
	return 2.f * phase - 1.f - polyBlep(phase, dt);
}

inline float pulseWave(float phase, float dt, float width) {
	float fall = phase + 1.f - width;
	if (fall >= 1.f)
		fall -= 1.f;
	return (phase < width ? 1.f : -1.f) + polyBlep(phase, dt) - polyBlep(fall, dt);
}

enum Wave { WAVE_SQUARE, WAVE_PWM, WAVE_SAW };  // switch up, middle, down

/** One VCO and its two subharmonic oscillators.

A subharmonic is the VCO divided by an integer: its cycle lasts exactly N
cycles of the VCO and starts with one of them, so the ratio is exact and the
phases stay locked, as with a divider chain. Moog does not publish the
circuit; counting VCO cycles is the simplest structure with these two
properties. (est.) */
struct Voice {
	double phase = 0.0;
	int count[2] = {0, 0};  // VCO cycles elapsed in the current cycle of each sub

	void reset() {
		phase = 0.0;
		count[0] = count[1] = 0;
	}

	/** `dt` is the VCO phase increment. Outputs are +/-1. */
	void process(float dt, const int div[2], int wave, bool pwmOn, float pwmCv, float out[3]) {
		phase += dt;
		if (phase >= 1.0) {
			phase -= std::floor(phase);
			count[0]++;
			count[1]++;
		}
		float ph = (float) phase;
		float subPhase[2], subDt[2];
		for (int k = 0; k < 2; k++) {
			if (count[k] >= div[k])
				count[k] = 0;
			subPhase[k] = (float) ((count[k] + phase) / div[k]);
			subDt[k] = dt / div[k];
		}

		// Width of the pulses. The PWM jack sweeps 1 % to 99 % over -5..+5 V
		// (p. 32). Without a cable the square is symmetrical, except in the
		// middle position of the switch where the sawtooth of SUB 1 (10 V peak
		// to peak, so the full sweep) is normalled to the PWM of the VCO.
		float width = 0.5f;
		if (pwmOn)
			width = clampf(0.5f + 0.098f * pwmCv, 0.01f, 0.99f);
		else if (wave == WAVE_PWM)
			width = clampf(0.5f + 0.49f * (2.f * subPhase[0] - 1.f), 0.01f, 0.99f);

		out[0] = wave == WAVE_SAW ? sawWave(ph, dt) : pulseWave(ph, dt, width);
		for (int k = 0; k < 2; k++) {
			// Only the up position gives square subs; a cable in the PWM jack
			// then sets their width too (p. 32).
			if (wave == WAVE_SQUARE)
				out[1 + k] = pulseWave(subPhase[k], subDt[k], pwmOn ? width : 0.5f);
			else
				out[1 + k] = sawWave(subPhase[k], subDt[k]);
		}
	}
};

// ---------------------------------------------------------------------------
// Envelope
// ---------------------------------------------------------------------------

/** Attack/decay envelope (p. 24-25). A trigger runs the attack then the decay;
a gate holds the top until it ends. A trigger arriving during the attack is
ignored, which the manual stresses as a peculiarity of the instrument. */
struct Envelope {
	enum Stage { DECAY, ATTACK, HOLD };
	int stage = DECAY;
	float level = 0.f;
	bool lastGate = false;

	void reset() {
		stage = DECAY;
		level = 0.f;
		lastGate = false;
	}

	/** Times in seconds, `dt` the sample period. Returns 0..1. */
	float process(bool trigger, bool gate, float attack, float decay, float dt) {
		if ((trigger || (gate && !lastGate)) && stage != ATTACK)
			stage = ATTACK;
		lastGate = gate;

		if (stage == ATTACK) {
			// Capacitor charging toward a level above the threshold, as analog
			// envelopes do; the knob value is the time to reach the top. (est.)
			const float target = 1.3f;
			float tau = attack / 1.4663f;  // ln(1.3 / 0.3)
			level += (target - level) * (1.f - std::exp(-dt / tau));
			if (level >= 1.f) {
				level = 1.f;
				stage = gate ? HOLD : DECAY;
			}
		}
		else if (stage == HOLD) {
			level = 1.f;
			if (!gate)
				stage = DECAY;
		}
		else {
			// Exponential discharge; the knob value is the time to fall to 1 %. (est.)
			level *= std::exp(-dt * 4.605f / decay);
			if (level < 1e-5f)
				level = 0.f;
		}
		return level;
	}
};

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

/** Schmitt trigger for gates and clocks: on above 2 V, off below 1 V. (est.) */
struct Schmitt {
	bool high = false;
	/** Returns true on the rising edge. */
	bool process(float v) {
		if (!high && v >= 2.f) {
			high = true;
			return true;
		}
		if (high && v <= 1.f)
			high = false;
		return false;
	}
};

/** Halves the sample rate: 31-tap windowed-sinc low-pass at a quarter of the
oversampled rate, then one sample out of two. */
struct Decimator {
	static constexpr int kTaps = 31;

	struct Kernel {
		float h[kTaps];
		Kernel() {
			double sum = 0.0;
			for (int i = 0; i < kTaps; i++) {
				double n = i - (kTaps - 1) / 2.0;
				double sinc = n == 0.0 ? 0.5 : std::sin(0.5 * kPi * n) / (kPi * n);
				double w = 0.42 - 0.5 * std::cos(2.0 * kPi * i / (kTaps - 1)) + 0.08 * std::cos(4.0 * kPi * i / (kTaps - 1));
				h[i] = (float) (sinc * w);
				sum += h[i];
			}
			for (int i = 0; i < kTaps; i++)
				h[i] = (float) (h[i] / sum);
		}
	};

	float buf[32] = {};
	int pos = 0;

	void reset() {
		for (float& v : buf)
			v = 0.f;
	}

	void push(float x) {
		buf[pos] = x;
		pos = (pos + 1) & 31;
	}

	float read() const {
		static const Kernel kernel;
		float acc = 0.f;
		for (int i = 0; i < kTaps; i++)
			acc += kernel.h[i] * buf[(pos - 1 - i) & 31];
		return acc;
	}
};

// ---------------------------------------------------------------------------
// Panel and patchbay
// ---------------------------------------------------------------------------

enum EgMode { EG_OFF, EG_ON, EG_HELD };

struct Params {
	// Oscillators. Knobs are 0..1 over their travel.
	float vcoFreq[2] = {0.f, 0.f};  // four octaves up from middle C
	float subFreq[2][2] = {{1.f, 1.f}, {1.f, 1.f}};  // 1 = unison, 0 = divide by 16
	int wave[2] = {WAVE_SAW, WAVE_SAW};
	int quantize = Q_OFF;
	float fineTune = 0.f;  // cents, +/-50 (p. 41)
	// Mixer: VCO 1, its SUB 1 and SUB 2, VCO 2, its SUB 1 and SUB 2.
	float level[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
	// Filter and amplifier
	float cutoff = 1.f;        // 0..1 over 20 Hz .. 20 kHz
	float resonance = 0.f;     // 0..1
	float vcfEgAmount = 0.f;   // -1..+1, nothing at the centre
	float volume = 0.5f;       // 0..1
	// Envelopes, in seconds
	float vcfAttack = 0.001f, vcfDecay = 0.3f;
	float vcaAttack = 0.001f, vcaDecay = 0.3f;
	// Sequencers
	float step[2][kSteps] = {};       // -1..+1, nothing at the centre
	bool assignOsc[2] = {false, false};
	bool assignSub[2][2] = {{false, false}, {false, false}};
	int seqOct = 2;                   // 5, 2 or 1: range of the STEP knobs in octaves
	bool seqOutQuantized = true;      // SEQ jacks follow QUANTIZE (default, p. 21)
	bool seqOutFullRange = false;     // SEQ jacks always +/-5 V (QUANTIZE/SEQ OCT held, p. 28)
	// Rhythm generators
	float rhythm[kRhythms] = {1.f, 1.f, 1.f, 1.f};  // 1 = tempo, 0 = tempo / 16
	bool rhythmSeq[kRhythms][2] = {};               // drives sequencer 1, sequencer 2
	bool xorLogic = false;                          // MIDI CC 113 (p. 44); OR by default
	// Tempo and transport
	float tempoHz = 2.f;  // clock pulses per second, 0.333 .. 50 (p. 25)
	int egMode = EG_ON;
};

struct Inputs {
	// Patchbay inputs, in volts, and whether a cable is plugged where it matters.
	float vco[2] = {0.f, 0.f};
	bool vco2On = false;  // unpatched, VCO 2 follows the VCO 1 jack (p. 31)
	float sub[2] = {0.f, 0.f};
	float pwm[2] = {0.f, 0.f};
	bool pwmOn[2] = {false, false};
	float vca = 0.f;
	float cutoff = 0.f;
	float play = 0.f;
	float reset = 0.f;
	float trigger = 0.f;
	float rhythm[kRhythms] = {0.f, 0.f, 0.f, 0.f};
	float clock = 0.f;
	bool clockOn = false;
	// Buttons. PLAY and NEXT are events (true for one sample), RESET and
	// TRIGGER are levels (true while held).
	bool playPressed = false;
	bool nextPressed = false;
	bool resetHeld = false;
	bool triggerHeld = false;
	// MIDI IN: notes are an offset from C4 added to both VCOs, clock arrives
	// at 4 pulses per quarter note and overrides everything else (p. 25, 42).
	float midiPitch = 0.f;  // octaves
	bool midiGate = false;
	bool midiClockOn = false;
	bool midiClockPulse = false;
};

struct Outputs {
	float vca = 0.f;
	float vco[2] = {0.f, 0.f};
	float sub[2][2] = {{0.f, 0.f}, {0.f, 0.f}};
	float vcaEg = 0.f, vcfEg = 0.f;
	float seq[2] = {0.f, 0.f};
	float seqClk[2] = {0.f, 0.f};
	float clock = 0.f;
	float trigger = 0.f;
	// For the panel lights and the tests.
	int step[2] = {0, 0};
	bool playing = false;
	int div[2][2] = {{1, 1}, {1, 1}};
	int rhythmDiv[kRhythms] = {1, 1, 1, 1};
	float vcoHz[2] = {0.f, 0.f};
	float cutoffHz = 0.f;
};

// ---------------------------------------------------------------------------
// Engine
// ---------------------------------------------------------------------------

struct Engine {
	float sampleRate = 48000.f;
	int oversample = 2;
	float dt = 1.f / 48000.f;

	Voice voice[2];
	Ladder ladder;
	Envelope vcfEnv, vcaEnv;
	Decimator decim[7];

	// Transport
	bool playing = false;
	int step[2] = {0, 0};
	// After a reset the first pulse sounds step 1 instead of leaving it. (est.)
	bool fresh[2] = {true, true};
	int counter[kRhythms] = {0, 0, 0, 0};
	float clockPhase = 1.f;
	float sinceTick = 0.f;
	bool ticked = false;       // a clock pulse has been seen since PLAY
	float midiTimer = 0.f;     // MIDI clock has no width: one is made for it
	bool seqClkLatch[2] = {false, false};
	float trigTimer = 0.f;
	Schmitt playIn, resetIn, trigIn, clockIn;
	bool lastReset = false, lastTrigButton = false;
	uint32_t noise = 0x12345678u;

	Engine() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		dt = 1.f / sampleRate;
		// Twice the rate up to 96 kHz: the pulse-width modulation by a
		// sawtooth and the saturating filter both make partials above the
		// audio band.
		oversample = sampleRate < 100000.f ? 2 : 1;
		ladder.setSampleRate(sampleRate * oversample);
		for (Decimator& d : decim)
			d.reset();
	}

	void reset() {
		voice[0].reset();
		voice[1].reset();
		ladder.reset();
		vcfEnv.reset();
		vcaEnv.reset();
		for (Decimator& d : decim)
			d.reset();
		playing = false;
		resetTransport();
		clockPhase = 1.f;
		ticked = false;
		midiTimer = trigTimer = 0.f;
		seqClkLatch[0] = seqClkLatch[1] = false;
	}

	/** RESET: sequencers back to step 1, rhythm generators back to their
	starting point, where they all fire together on the next clock (p. 29). */
	void resetTransport() {
		step[0] = step[1] = 0;
		fresh[0] = fresh[1] = true;
		for (int& c : counter)
			c = 0;
	}

	void setPlaying(bool on) {
		if (on && !playing) {
			clockPhase = 1.f;  // the first pulse comes at once (est.)
			ticked = false;
		}
		playing = on;
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		// ---- Transport ----------------------------------------------------
		// PLAY jack: rising edge starts, falling edge stops; the button
		// toggles whatever the jack left (p. 34).
		bool wasHigh = playIn.high;
		bool playRise = playIn.process(sane(in.play));
		if (playRise)
			setPlaying(true);
		else if (wasHigh && !playIn.high)
			setPlaying(false);
		if (in.playPressed)
			setPlaying(!playing);

		// RESET button and jack are combined; held, they freeze the
		// sequencers on their step while the rhythms keep firing the
		// envelopes (p. 29, 35).
		resetIn.process(sane(in.reset));
		bool resetHeld = in.resetHeld || resetIn.high;
		if (resetHeld && !lastReset)
			resetTransport();
		lastReset = resetHeld;

		// Clock: MIDI overrides the CLOCK jack, which overrides TEMPO (p. 25).
		// PLAY stops the rhythm generators and the CLOCK output (p. 28).
		bool extEdge = clockIn.process(sane(in.clock));
		bool tick = false;
		sinceTick += dt;
		if (playing) {
			if (in.midiClockOn)
				tick = in.midiClockPulse;
			else if (in.clockOn)
				tick = extEdge;
			else {
				clockPhase += clampf(p.tempoHz, 0.01f, 1000.f) * dt;
				if (clockPhase >= 1.f) {
					clockPhase -= std::floor(clockPhase);
					tick = true;
				}
			}
		}

		bool seqTrigger = false;
		if (tick) {
			// MIDI clock: a pulse of half the last interval. (est.)
			midiTimer = sinceTick < 2.f ? clampf(sinceTick * 0.5f, 0.001f, 0.25f) : 0.005f;
			sinceTick = 0.f;
			ticked = true;

			// Each generator fires once every N clock pulses (p. 30).
			bool fire[kRhythms];
			for (int i = 0; i < kRhythms; i++) {
				int n = divisor(p.rhythm[i] + 0.1f * sane(in.rhythm[i]));
				out.rhythmDiv[i] = n;
				fire[i] = counter[i] == 0;
				if (++counter[i] >= n)
					counter[i] = 0;
			}
			for (int s = 0; s < 2; s++) {
				int hits = 0;
				for (int i = 0; i < kRhythms; i++)
					if (fire[i] && p.rhythmSeq[i][s])
						hits++;
				// OR: pulses that coincide make one step. XOR: they cancel,
				// only a pulse that comes alone advances (p. 44).
				bool advance = p.xorLogic ? hits == 1 : hits > 0;
				if (!advance)
					continue;
				seqClkLatch[s] = true;
				if (p.egMode == EG_ON)
					seqTrigger = true;
				if (resetHeld)
					continue;
				if (fresh[s])
					fresh[s] = false;
				else
					step[s] = (step[s] + 1) % kSteps;
			}
		}
		else {
			for (int i = 0; i < kRhythms; i++)
				out.rhythmDiv[i] = divisor(p.rhythm[i] + 0.1f * sane(in.rhythm[i]));
		}

		// NEXT advances both sequencers and does not fire the envelopes (p. 29).
		if (in.nextPressed) {
			for (int s = 0; s < 2; s++) {
				step[s] = (step[s] + 1) % kSteps;
				fresh[s] = false;
			}
		}

		// ---- Envelopes ----------------------------------------------------
		// TRIGGER button: a trigger when EG is on, a gate when EG is off,
		// nothing when the envelopes are already held (p. 28-29).
		bool buttonEdge = in.triggerHeld && !lastTrigButton;
		lastTrigButton = in.triggerHeld;
		bool jackEdge = trigIn.process(sane(in.trigger));
		bool manual = (buttonEdge && p.egMode != EG_HELD) || jackEdge;
		bool trigger = seqTrigger || manual;
		bool gate = p.egMode == EG_HELD || (p.egMode == EG_OFF && in.triggerHeld) || trigIn.high || in.midiGate;
		if (trigger)
			trigTimer = 0.001f;  // "0V to +5V Pulse; 1 millisecond" (p. 37)

		float vcfEg = vcfEnv.process(trigger, gate, std::max(p.vcfAttack, 1e-4f), std::max(p.vcfDecay, 1e-4f), dt);
		float vcaEg = vcaEnv.process(trigger, gate, std::max(p.vcaAttack, 1e-4f), std::max(p.vcaDecay, 1e-4f), dt);

		// ---- Sequencers to pitch and divisors --------------------------------
		const float internalMax = std::log2(kInternalMaxHz / kFreqC4);
		const float tune = clampf(p.fineTune, -50.f, 50.f) / 1200.f + (std::isfinite(in.midiPitch) ? clampf(in.midiPitch, -6.f, 6.f) : 0.f);
		int seqOct = p.seqOct == 5 ? 5 : (p.seqOct == 1 ? 1 : 2);
		int div[2][2];
		float inc[2];
		for (int v = 0; v < 2; v++) {
			float stepValue = clampf(p.step[v][step[v]], -1.f, 1.f);
			float seqVolts = stepValue * seqOct;

			// Knob and step are summed, then put on the scale: the manual says
			// both follow QUANTIZE but not where the rounding is done. (est.)
			float pitch = clampf(p.vcoFreq[v], 0.f, 1.f) * kVcoOctaves;
			if (p.assignOsc[v])
				pitch += seqVolts;
			pitch = quantize(pitch, p.quantize);
			pitch = std::min(pitch, internalMax);
			// The CV jack is added after, unquantized; VCO 2 hears the VCO 1
			// jack when its own is empty (p. 31).
			float cv = sane(v == 1 && in.vco2On ? in.vco[1] : in.vco[0]);
			pitch += clampf(cv, -5.f, 5.f) + tune;
			float hz = clampf(kFreqC4 * std::exp2(pitch), 0.01f, std::min(20000.f, 0.45f * sampleRate));
			out.vcoHz[v] = hz;
			inc[v] = hz / (sampleRate * oversample);

			// SUB FREQ: the knob picks 1..16; -5..+5 V at the SUB jack covers
			// the whole range from the centre of the knob (p. 31), that is a
			// tenth of the travel per volt. An assigned sequencer acts through
			// the same scale, its +/-5 V being the +/-5 octave setting. (est.)
			float subCv = 0.1f * clampf(sane(in.sub[v]), -5.f, 5.f);
			for (int k = 0; k < 2; k++) {
				float pos = p.subFreq[v][k] + subCv;
				if (p.assignSub[v][k])
					pos += 0.1f * seqVolts;
				div[v][k] = divisor(pos);
				out.div[v][k] = div[v][k];
			}

			// SEQ jacks: the step alone, on the scale and in the range chosen,
			// unless either was uncoupled by holding its button (p. 21, 28).
			float jack = stepValue * (p.seqOutFullRange ? 5 : seqOct);
			if (p.seqOutQuantized)
				jack = quantize(jack, p.quantize);
			out.seq[v] = clampf(jack, -5.f, 5.f);
			out.step[v] = step[v];
		}

		// ---- Filter and amplifier control ------------------------------------
		// CUTOFF jack: 1 V/oct, "+/-5 octaves" for +/-5 V (p. 34).
		float cutoffOct = clampf(p.cutoff, 0.f, 1.f) * std::log2(kCutoffMax / kCutoffMin)
			+ clampf(p.vcfEgAmount, -1.f, 1.f) * vcfEg * kEgOctaves
			+ clampf(sane(in.cutoff), -5.f, 5.f);
		float cutoffHz = clampf(kCutoffMin * std::exp2(clampf(cutoffOct, -4.f, 12.f)), 5.f, 22000.f);
		out.cutoffHz = cutoffHz;
		// Full RESONANCE is just past the point where the loop sings (p. 23). (est.)
		float resonance = clampf(p.resonance, 0.f, 1.f) * 1.08f;
		// VCA: its jack (0..8 V) is summed with the envelope (p. 33).
		float gain = clampf(vcaEg + clampf(sane(in.vca), 0.f, kEnvVolts) / kEnvVolts, 0.f, 2.f);
		// VOLUME: audio taper. (est.)
		float volume = clampf(p.volume, 0.f, 1.f);
		volume *= volume;

		// ---- Audio -----------------------------------------------------------
		float osc[2][3];
		float vcaOut = 0.f;
		for (int o = 0; o < oversample; o++) {
			float mix = 0.f;
			for (int v = 0; v < 2; v++) {
				voice[v].process(inc[v], div[v], p.wave[v], in.pwmOn[v], clampf(sane(in.pwm[v]), -5.f, 5.f), osc[v]);
				for (int k = 0; k < 3; k++)
					mix += clampf(p.level[v * 3 + k], 0.f, 1.f) * osc[v][k];
			}
			// Mixer: clean at moderate levels, "warm distortion" when the
			// sources are near maximum (p. 21): a soft clip with unity gain for
			// small signals; its knee is not published. (est.)
			mix = 2.f * std::tanh(0.5f * mix);
			// A whisper of noise lets the resonance start singing on its own.
			noise = noise * 1664525u + 1013904223u;
			mix += ((int32_t) noise) * (1e-5f / 2147483648.f);

			float filtered = ladder.process(mix, cutoffHz, resonance);
			// 5 V per unit: one source at full level leaves at about +/-5 V.
			vcaOut = clampf(filtered * 5.f * gain * volume, -10.f, 10.f);

			if (oversample > 1) {
				decim[0].push(vcaOut);
				for (int v = 0; v < 2; v++)
					for (int k = 0; k < 3; k++)
						decim[1 + v * 3 + k].push(osc[v][k]);
			}
		}
		if (oversample > 1) {
			vcaOut = decim[0].read();
			for (int v = 0; v < 2; v++)
				for (int k = 0; k < 3; k++)
					osc[v][k] = decim[1 + v * 3 + k].read();
		}

		// ---- Patchbay outputs --------------------------------------------------
		out.vca = vcaOut;
		for (int v = 0; v < 2; v++) {
			out.vco[v] = 5.f * osc[v][0];
			out.sub[v][0] = 5.f * osc[v][1];
			out.sub[v][1] = 5.f * osc[v][2];
		}
		out.vcaEg = kEnvVolts * vcaEg;
		out.vcfEg = kEnvVolts * vcfEg;

		// The CLOCK output "reflects the current clock source" and only runs
		// while playing (p. 37): the first half of each period of the internal
		// clock (est.), or the external pulse itself. A sequencer clock is the
		// same pulse, let through when its rhythm generators fire.
		bool clockGate = false;
		if (playing && ticked) {
			if (in.midiClockOn)
				clockGate = midiTimer > 0.f;
			else if (in.clockOn)
				clockGate = clockIn.high;
			else
				clockGate = clockPhase < 0.5f;
		}
		out.clock = clockGate ? 10.f : 0.f;
		for (int s = 0; s < 2; s++) {
			if (!clockGate)
				seqClkLatch[s] = false;
			out.seqClk[s] = seqClkLatch[s] ? 5.f : 0.f;
		}
		out.trigger = trigTimer > 0.f ? 5.f : 0.f;
		midiTimer = std::max(0.f, midiTimer - dt);
		trigTimer = std::max(0.f, trigTimer - dt);
		out.playing = playing;
	}
};

}  // namespace subh
