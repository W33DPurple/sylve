// Easel engine: every section of the instrument, free of <rack.hpp> so it can
// be rendered and tested with the host compiler (see tools/render.cpp).
//
// Voltages follow the Rack conventions: audio is +/-5 V, control voltages are
// 0..10 V, pulses are 0 or 10 V, pitch is 1 V/oct with 0 V = C4.
#pragma once
#include "../../core/FastMathD.hpp"  // (corrlis) per sample: the library's floats without its x87
#include "LoPassGate.hpp"
#include "Spring.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace easel {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;
static constexpr int kSteps = 5;
static constexpr int kOversample = 4;
// Level of the tank return: at full Reverb the tail is about as loud as the dry sound.
static constexpr float kSpringGain = 0.3f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

inline float lerp(float a, float b, float t) {
	return a + (b - a) * t;
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

// Switch positions, top to bottom on the panel.
enum SeqTrig { SEQ_KEY, SEQ_PULSER, SEQ_OFF };
enum Source { SRC_KEY, SRC_PULSER, SRC_SEQ };
enum EnvMode { ENV_SUSTAINED, ENV_TRANSIENT, ENV_SELF };
enum PulserMode { PULSER_FREE, PULSER_KEY, PULSER_SEQ };
enum ModWave { WAVE_SAW, WAVE_SQUARE, WAVE_TRIANGLE };
enum ModType { MOD_BAL_EXT, MOD_AM, MOD_FM };
enum OscShape { SHAPE_SPIKE, SHAPE_SQUARE, SHAPE_TRIANGLE };
enum Gate2Source { G2_PREAMP, G2_MOD_OSC, G2_GATE1 };

struct Params {
	// Sequential voltage source
	float step[kSteps] = {0.f, 0.f, 0.f, 0.f, 0.f};  // 0..1
	int stages = 5;                                    // 3..5
	bool stepPulse[kSteps] = {true, true, true, true, true};  // stages that emit a pulse
	int seqTrig = SEQ_PULSER;
	// Envelope generator (times in seconds)
	float attack = 0.005f, sustain = 0.1f, decay = 0.4f;
	int envTrig = SRC_KEY;
	int envMode = ENV_SUSTAINED;
	// Pulser
	float period = 0.5f;   // seconds
	float periodCv = 0.f;  // 0..1
	int pulserMode = PULSER_FREE;
	bool pulserSustained = false;  // long pulses (half a period) instead of 5 ms ones
	// Random voltage
	int randTrig = SRC_PULSER;
	// Modulation oscillator
	float modHz = kFreqC4;  // slider, range and fine tune together
	float modFmDepth = 0.f;  // level of the audio-rate "f.m. in" jack
	float modFreqCv = 0.f;
	float modDepth = 0.f, modDepthCv = 0.f;
	int modWave = WAVE_TRIANGLE;
	bool modKeyboard = false;
	int modType = MOD_FM;
	// Complex oscillator
	float pitch = 0.f;  // octaves around C4, fine tune included
	float pitchCv = 0.f;
	float pitchPolarity = 1.f;  // +1 or -1: sign of the pitch CV input
	float timbre = 0.f, timbreCv = 0.f;
	float shape = 0.f, shapeCv = 0.f;
	int oscShape = SHAPE_SQUARE;
	bool oscKeyboard = true;
	// Dual lo pass gate
	float gate1Level = 0.f, gate1Cv = 1.f;
	float gate2Level = 0.f, gate2Cv = 0.f;
	int gate1Mode = GATE_COMBO, gate2Mode = GATE_COMBO;
	int gate2Source = G2_MOD_OSC;
	// Preamp and output
	float preampGain = 1.f;  // linear
	float chA = 0.8f, chB = 0.8f, reverb = 0.f, master = 0.8f;
};

struct Inputs {
	float voct = 0.f, gate = 0.f;
	float ext = 0.f, inv = 0.f;
	bool extOn = false;  // unpatched, the preamp hears white noise (208C)
	float trigSeq = 0.f, trigEnv = 0.f, trigPulser = 0.f, trigRandom = 0.f;
	bool trigSeqOn = false, trigEnvOn = false, trigPulserOn = false, trigRandomOn = false;
	float periodCv = 0.f, modFreqCv = 0.f, modDepthCv = 0.f;
	float modFm = 0.f;  // 1 V/oct, straight into the mod oscillator ("m.o.freq")
	float modFmAudio = 0.f;  // linear FM of the mod oscillator ("f.m. in")
	bool pulserOne = false;  // the "one" button: a single cycle
	bool seqReset = false;   // the next sequencer pulse lands on stage 1
	// Replaces the complex oscillator at the input of gate 1 when patched.
	float gate1In = 0.f;
	bool gate1InOn = false;
	float pitchCv = 0.f, timbreCv = 0.f, shapeCv = 0.f;
	// The two gate CV inputs are normalled to the envelope when unpatched.
	float gate1Cv = 0.f, gate2Cv = 0.f;
	bool gate1CvOn = false, gate2CvOn = false;
};

struct Outputs {
	float seqCv = 0.f, seqPulse = 0.f;
	float env = 0.f;
	float ramp = 0.f, pulse = 0.f;
	float randA = 0.f, randB = 0.f, randC = 0.f, randD = 0.f;
	float modOsc = 0.f, osc = 0.f;
	float gate1 = 0.f, gate2 = 0.f;
	float preamp = 0.f, detector = 0.f, inv = 0.f;
	float left = 0.f, right = 0.f;
	float monitor = 0.f;  // the mix before the master volume
	// For the panel lights.
	int stage = 0;
	float gate1Open = 0.f, gate2Open = 0.f;
};

// ---------------------------------------------------------------------------
// Small building blocks
// ---------------------------------------------------------------------------

/** Schmitt trigger: rises at 1 V, falls back at 0.1 V. */
struct Edge {
	bool high = false;
	bool rise(float v) {
		if (!high && v >= 1.f) {
			high = true;
			return true;
		}
		if (high && v <= 0.1f)
			high = false;
		return false;
	}
};

/** One-pole smoother for parameters moved by hand (the UI steps at 60 Hz). */
struct Smooth {
	float y = 0.f;
	bool primed = false;
	float step(float x, float coef) {
		if (!primed) {
			y = x;
			primed = true;
		}
		y += (x - y) * coef;
		return y;
	}
};

inline float polyBlep(float t, float dt) {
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

// ---------------------------------------------------------------------------
// Figures read on the 208 schematics (ref/magnus: Buchla drawings B2080-1A to
// 12A, ref/ms_mb_late.pdf: motherboard B2080-13/14). "est." marks what is NOT
// on a drawing: a datasheet typical, a calibration against a scope photo, or
// a plain assumption.
// ---------------------------------------------------------------------------

// --- Timbre circuit, card 9 (B2080-9A) ---
// The sine (4 V p-p from card 8, so 2 V peak) is divided by R17 68k / R19 and
// amplified by 1 + R20 / (R21 || Q6), Q6 being a 2N4341 JFET used as a
// variable resistor under the Timbre voltage.
// R19 is drawn "33K" but only 3.3k gives a clean sine at Timbre 0 (D. Brown,
// modularsynthesis.com, reads it 3K3 too): 2 V * 3.3 / 71.3 = 92.6 mV.
// JFET off: gain 1 + 33k / 6.8k = 5.85 -> 0.542 V peak, under the first
// threshold: the sine passes unfolded.
static constexpr float kTimbreDriveMin = 0.542f;
// JFET on: gain 1 + 33k / (6.8k || rds) with rds(on) about 330 ohms (est.,
// 2N4341 datasheet typical, Vp / 2 Idss) = 105 -> 9.7 V peak, past the fifth
// threshold. The gain is taken linear in the Timbre control (est.: the
// conductance of a JFET in its triode region is linear in Vgs).
static constexpr float kTimbreDriveMax = 9.7f;
// --- Waveshape, card 8 (B2080-8A) ---
// The timbre signal arrives through R45 4.7k on the output amplifier, the
// selected wave through the vactrol VT1: a resistive mix that never reaches
// 100 %. With the vactrol at about 300 ohms (est.) 4.7k / 5.0k = 0.94 of the
// wave and 6 % of the timbre signal are left at full Waveshape. The law of
// the knob in between is not on the drawing: taken linear (est.).
static constexpr float kShapeMax = 0.94f;
// Levels measured by D. Brown on an original 208 (scope photos in ref/):
// sine 4.72 V p-p, triangle 4.68, square 4.16.
static constexpr float kTriangleLevel = 1.f;
static constexpr float kSquareLevel = 0.9f;
// The "spike" is the square differentiated by C4 910 pF (+ C5 470 pF) into
// the trimmer R55 47k: a negative exponential pulse of fixed duration, 47k *
// 1.38 nF = 65 us at most (est.: trimmer position), D4 clipping the other
// edge down to a small positive bump. On the scope photo it is clipped beyond
// 2.3 times the sine peak: 2.5 (est.), bump 0.2 (photo).
static constexpr float kSpikeTau = 65e-6f;
static constexpr float kSpikeDepth = 2.5f;
static constexpr float kSpikeBump = 0.2f;
// --- Frequency modulation, cards 5, 6 and 7 (B2080-5A, 6A, 7A) ---
// FM IN goes through R32 68k and C5 56 uF into the REFERENCE current of the
// exponential converter (R27 330k from +15 V into a node held at 0.69 V by
// R30 6.8M / R31 330k: 43.4 uA). The modulation is therefore LINEAR, 100 %
// of the frequency for 43.4 uA * 68k = 2.95 V at the pin.
// The modulation oscillator delivers 7.5 V p-p (note on 6A), through the
// index vactrol VT5 into R45 22k || 68k = 16.6k: with the vactrol at about
// 2.5k (est.) 3.75 V * 16.6 / 19.1 / 2.95 V = 1.1 times the frequency.
static constexpr float kFmMax = 1.1f;
// Law of the index: the manual gives +/-25 Hz around 440 Hz at 2 on the
// slider (0.057). A power law through that point and the maximum:
// log(0.057 / 1.1) / log(0.2) = 1.84.
static constexpr float kFmLaw = 1.84f;
// --- Preamp, card 10 (B2080-10A) ---
// Non-inverting, R6 62k (|| R5 2.2M) over R3 6.8k; the gain switch hangs R4
// 3.3k either on the output through 15k, on nothing, or on ground:
// 1 + 14.0k / 6.8k = 3.06, 1 + 60.3k / 6.8k = 9.87, 1 + 60.3k / 2.22k = 28.1.
// The low position is unity here (a Rack signal is already at line level):
// the ratios are kept.
static constexpr float kPreampGain[3] = {1.f, 9.87f / 3.06f, 28.1f / 3.06f};
// Envelope detector, same card: full-wave peak detector (D1, D2) charging C3
// 1 uF through R8 / R12 470 ohms (0.47 ms), discharged by R13 100k (100 ms),
// smoothed by R14 470k and C4 0.1 uF (47 ms), then a gain of 1 + R16 / R15
// = 2. The 0.5 V lost in the diodes is left out.
static constexpr float kDetectorAttack = 470.f * 1e-6f;
static constexpr float kDetectorRelease = 100e3f * 1e-6f;
static constexpr float kDetectorSmooth = 470e3f * 0.1e-6f;
static constexpr float kDetectorGain = 2.f;

inline float fmDeviation(float index) {
	return index <= 0.f ? 0.f : kFmMax * std::pow(index, kFmLaw);
}

/** The timbre circuit of card 9 (B2080-9A): five "diodeless deadband" cells
around RC4136 op-amps, as in the 259 but with the 208's own values.

Each cell is an inverting amplifier (Rin, feedback R27/32/34/42/44 = 150k)
whose summing node feeds the output summer through Rout. While the op-amp is
in its linear range the node stays at 0 V and nothing reaches the summer;
once the op-amp saturates (|v| > Vsat Rin / 150k) the node follows the input
with the slope Gin / (Gin + Gfb + Gout).

  cell  Rin          Rout                          threshold  to the output
  1     R25 10k      R26 100k                      0.93 V     -1.29 per volt
  4     R37 30k      R38 75k || R43 1.5M = 71.4k   2.80 V     +1.30
  2     R28 49.9k    R29 49.9k || R33 390k = 44.2k 4.66 V     -1.38
  5     R41 68k      R45 33k                       6.35 V     +1.29
  3     R31 91k      R35 18k                       8.49 V     -1.25
  direct path R46 240k into the 150k summer:                  +0.625

Cells 4, 5 and the direct path go through the inverter R39 / R40 (49.9k), the
others straight into the summer R30 150k: the slope alternates between about
+0.63 and -0.66, the zigzag of the folded wave.
Vsat = 14 V (est.: RC4136 on +/-15 V, datasheet typical, the value A.
Lanterman uses for this circuit). R35 "18K" is hard to read; it is the value
that keeps the last slope in line with the others.

Two anti-parallel 1N457 across R30 round the peaks off: the drawing notes
0.8 V p-p at the output. Their law is calibrated on that note (est.): the
first peak, 0.58 V without them, comes out near 0.4 V.

C3 47 pF across R30 is the only low-pass: 1 / (2 pi 150k 47 pF) = 22.6 kHz,
where the 259 has 1.33 kHz. The piecewise-linear part is anti-aliased with
its antiderivative (first-order ADAA). */
struct Folder {
	static constexpr double kVsat = 14.0;
	static constexpr float kCutoff = 22.6e3f;
	// R30 * 2 Is (Is = 1.7e-10 A) and n Vt of the diodes (est., see above)
	static constexpr float kDiodeK = 5.2e-5f;
	static constexpr float kDiodeVt = 0.0452f;

	double th[5], slope[5];
	double direct = 0.0;
	float unity = 1.f;
	// State
	double prevV = 0.0, prevG = 0.0;
	float lp = 0.f;

	Folder() {
		const double Rfb = 150e3, Rsum = 150e3;
		const double Rin[5] = {10e3, 30e3, 49.9e3, 68e3, 91e3};
		const double Rout[5] = {100e3, par(75e3, 1.5e6), par(49.9e3, 390e3), 33e3, 18e3};
		const double sign[5] = {-1.0, 1.0, -1.0, 1.0, -1.0};
		for (int i = 0; i < 5; i++) {
			th[i] = kVsat * Rin[i] / Rfb;
			double node = (1.0 / Rin[i]) / (1.0 / Rin[i] + 1.0 / Rfb + 1.0 / Rout[i]);
			slope[i] = sign[i] * node * Rsum / Rout[i];
		}
		direct = Rsum / 240e3;
		unity = diodes((float) (direct * kTimbreDriveMin));
	}

	static double par(double a, double b) {
		return a * b / (a + b);
	}

	/** Output of the summer without its diodes, for `v` at the cell inputs. */
	double shape(double v) const {
		double av = std::fabs(v);
		double y = direct * av;
		for (int i = 0; i < 5; i++)
			if (av > th[i])
				y += slope[i] * (av - th[i]);
		return v < 0.0 ? -y : y;
	}

	/** Antiderivative of shape(). */
	double integral(double v) const {
		double av = std::fabs(v);
		double g = 0.5 * direct * av * av;
		for (int i = 0; i < 5; i++)
			if (av > th[i])
				g += 0.5 * slope[i] * (av - th[i]) * (av - th[i]);
		return g;
	}

	/** R30 with the two diodes across it: solves y + K sinh(y / Vt) = x. */
	static float diodes(float x) {
		float ax = std::fabs(x);
		// Both bounds are above the root: Newton comes down without overshoot.
		float y = std::min(ax, kDiodeVt * (float) fastd::asinhd(ax / kDiodeK));
		for (int i = 0; i < 4; i++) {
			float e = fastd::expF(y / kDiodeVt);
			float sh = 0.5f * (e - 1.f / e), ch = 0.5f * (e + 1.f / e);
			y -= (y + kDiodeK * sh - ax) / (1.f + kDiodeK / kDiodeVt * ch);
		}
		return x < 0.f ? -y : y;
	}

	/** `v` in volts at the cell inputs; returns the output with the unfolded
	sine of Timbre 0 at +/-1. `lpCoef` is the one-pole coefficient of C3. */
	float step(float vIn, float lpCoef) {
		// The amplifier in front of the cells saturates too.
		double v = std::min(std::max((double) vIn, -kVsat), kVsat);
		double g = integral(v);
		double dv = v - prevV;
		double y = std::fabs(dv) > 1e-6 ? (g - prevG) / dv : shape(0.5 * (v + prevV));
		prevV = v;
		prevG = g;
		lp += (diodes((float) y) - lp) * lpCoef;
		return lp / unity;
	}

	void reset() {
		prevV = prevG = 0.0;
		lp = 0.f;
	}
};

/** Drive of the reverb tank, card 12 (B2080-12A): an LM380 puts a VOLTAGE on
the input coil through C2 390 uF. The tank is a short two-spring 1BC2E (BOM of
the 208 clone, samodular.com): input coil 150 ohms at 1 kHz for 26 ohms DC
(est.: Accutronics data for the "B" coil), so 23.5 mH. The current in the
coil, which is what moves the springs, falls above 26 / (2 pi 23.5 mH) =
176 Hz: the dull reverb of the 208. R30 100k with C16 470 pF in front of the
LM380 lifts the top again from 1 / (2 pi 100k 470 pF) = 3.4 kHz.
The gain is set to unity at 400 Hz (est.), to keep the level of the tail. */
struct TankDrive {
	static constexpr float kCoil = 176.f;
	static constexpr float kLift = 3386.f;
	static constexpr float kMakeup = 2.47f;
	float coef = 0.f, lp = 0.f;

	void configure(float sampleRate) {
		coef = 1.f - std::exp(-2.f * kPi * kCoil / sampleRate);
		lp = 0.f;
	}
	float step(float x) {
		lp += (x - lp) * coef;
		// (1 + s / wz) / (1 + s / wc) = low-pass + (wc / wz) high-pass
		return kMakeup * (lp + (kCoil / kLift) * (x - lp));
	}
};

/** FIR low-pass that brings the oversampled oscillators back to the engine rate. */
struct Decimator {
	static constexpr int kTaps = 48;
	std::array<float, kTaps> h{};
	// (2026-11-18, fix2, CPU) Each sample written twice: the read runs over
	// kTaps contiguous values, without a modulo per tap (the same sums in the
	// same order: bit for bit the output of before).
	std::array<float, 2 * kTaps> buf{};
	int pos = 0;

	Decimator() {
		const float fc = 0.45f / kOversample;  // cycles per oversampled sample
		float sum = 0.f;
		for (int i = 0; i < kTaps; i++) {
			float n = i - (kTaps - 1) * 0.5f;
			float sinc = n == 0.f ? 2.f * fc : std::sin(2.f * kPi * fc * n) / (kPi * n);
			float w = 0.42f - 0.5f * std::cos(2.f * kPi * i / (kTaps - 1))
				+ 0.08f * std::cos(4.f * kPi * i / (kTaps - 1));
			h[i] = sinc * w;
			sum += h[i];
		}
		for (float& c : h)
			c /= sum;
	}

	void push(float x) {
		buf[pos] = x;
		buf[pos + kTaps] = x;
		pos = pos + 1 < kTaps ? pos + 1 : 0;
	}

	float read() const {
		float y = 0.f;
		const float* b = buf.data() + pos;
		for (int i = 0; i < kTaps; i++)
			y += h[i] * b[i];
		return y;
	}
};

// ---------------------------------------------------------------------------
// Control sources
// ---------------------------------------------------------------------------

struct Pulser {
	float phase = 1.f;  // 0..1 while the ramp falls, 1 = at rest
	float pulseLeft = 0.f;
	bool fired = false;

	void step(float dt, float period, bool trigger, bool freeRun, bool sustained = false) {
		fired = false;
		if (phase < 1.f) {
			phase += dt / period;
			if (phase >= 1.f)
				phase = 1.f;
		}
		if (trigger || (freeRun && phase >= 1.f)) {
			phase = 0.f;
			pulseLeft = sustained ? period * 0.5f : std::min(0.005f, period * 0.5f);
			fired = true;
		}
		else if (pulseLeft > 0.f) {
			pulseLeft -= dt;
		}
	}

	float ramp() const {
		return phase < 1.f ? 10.f * (1.f - phase) : 0.f;
	}
	bool pulseHigh() const {
		return pulseLeft > 0.f;
	}
};

struct Sequencer {
	int stage = -1;  // -1 until the first pulse, which lands on stage 1
	float pulseLeft = 0.f;
	bool fired = false;

	void step(float dt, int stages, bool trigger) {
		fired = false;
		if (trigger) {
			stage = (stage + 1) % stages;
			pulseLeft = 0.005f;
			fired = true;
		}
		else if (pulseLeft > 0.f) {
			pulseLeft -= dt;
		}
		if (stage >= stages)
			stage = 0;
	}

	int current() const {
		return stage < 0 ? 0 : stage;
	}
	bool pulseHigh() const {
		return pulseLeft > 0.f;
	}
};

struct Envelope {
	enum Stage { IDLE, ATTACK, HOLD, DECAY };
	Stage stage = IDLE;
	float level = 0.f;
	float holdLeft = 0.f;

	/** Linear attack, hold, linear decay. Card 3 (B2080-3A) is an integrator
	(C2 0.22 uF) fed with a constant current between two comparators ("+2 V
	thres", "+10 V thres"): both slopes are straight lines, as on D. Brown's
	scope photos of an original 208 (ref/ms_pulser_eg-adr.jpg). `decay` is the
	time from the top to zero. */
	float step(float dt, float attack, float sustain, float decay, int mode, bool rise, bool gateHigh) {
		if (rise)
			stage = ATTACK;
		switch (stage) {
			case IDLE:
				if (mode == ENV_SELF)
					stage = ATTACK;
				break;
			case ATTACK:
				level += dt / attack;
				if (level >= 1.f) {
					level = 1.f;
					stage = HOLD;
					holdLeft = sustain;
				}
				break;
			case HOLD:
				if (mode == ENV_SUSTAINED) {
					if (!gateHigh)
						stage = DECAY;
				}
				else {
					holdLeft -= dt;
					if (holdLeft <= 0.f)
						stage = DECAY;
				}
				break;
			case DECAY:
				level -= dt / decay;
				if (level <= 0.f) {
					level = 0.f;
					stage = IDLE;
				}
				break;
		}
		return level;
	}
};

struct Random {
	uint32_t state = 0x9E3779B9u;
	float a = 0.f, b = 0.f, c = 0.f, d = 0.f;

	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (state >> 8) * (1.f / 16777216.f);
	}
	void draw() {
		a = 10.f * next();
		b = 10.f * next();
		c = 10.f * next();
		d = 10.f * next();
	}
};

// ---------------------------------------------------------------------------
// Sound
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// The instrument
// ---------------------------------------------------------------------------

struct Engine {
	float sampleRate = 48000.f;

	Edge keyEdge, seqEdge, envEdge, pulserEdge, randomEdge;
	Pulser pulser;
	Sequencer seq;
	Envelope env;
	Random random, noise;
	bool seqFiredPrev = false;

	float phaseOsc = 0.f, phaseMod = 0.f;
	Folder folder;
	float spikeNeg = 0.f, spikePos = 0.f;
	TankDrive tankDrive;
	float detectorOut = 0.f;
	Decimator decOsc, decMod;
	LoPassGate gate1, gate2;
	float gate1Prev = 0.f;
	// Two springs of different lengths, as in a two-spring tank.
	SpringLine springA, springB;
	bool reverbIdle = true;
	float detector = 0.f;
	Smooth sTimbre, sShape, sDepth, sChA, sChB, sReverb, sMaster;
	float smoothCoef = 0.01f;

	void setSampleRate(float sr) {
		sampleRate = std::max(8000.f, sr);
		springA.configure(0.033f, sampleRate, 0x1234567u);
		springB.configure(0.041f, sampleRate, 0x7654321u);
		reverbIdle = true;
		tankDrive.configure(sampleRate);
		smoothCoef = 1.f - std::exp(-1.f / (0.005f * sampleRate));
	}

	/** Back to silence. Member by member: the springs are too big for a
	temporary on the audio thread's stack. */
	void reset() {
		keyEdge = seqEdge = envEdge = pulserEdge = randomEdge = Edge();
		pulser = Pulser();
		seq = Sequencer();
		env = Envelope();
		random.a = random.b = random.c = random.d = 0.f;
		seqFiredPrev = false;
		phaseOsc = phaseMod = 0.f;
		folder.reset();
		spikeNeg = spikePos = 0.f;
		tankDrive.lp = 0.f;
		detectorOut = 0.f;
		decOsc.buf.fill(0.f);
		decMod.buf.fill(0.f);
		gate1 = gate2 = LoPassGate();
		gate1Prev = 0.f;
		springA.clear();
		springB.clear();
		reverbIdle = true;
		detector = 0.f;
		sTimbre = sShape = sDepth = sChA = sChB = sReverb = sMaster = Smooth();
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		const float dt = 1.f / sampleRate;

		// --- Keyboard -------------------------------------------------------
		bool keyRise = keyEdge.rise(in.gate);
		bool keyHigh = keyEdge.high;
		float voct = sane(in.voct);

		// --- Pulser ---------------------------------------------------------
		// Reads the sequencer pulse of the previous sample: the two can
		// trigger each other, one of them has to wait.
		bool pulserTrig;
		if (in.trigPulserOn)
			pulserTrig = pulserEdge.rise(in.trigPulser);
		else if (p.pulserMode == PULSER_KEY)
			pulserTrig = keyRise;
		else if (p.pulserMode == PULSER_SEQ)
			pulserTrig = seqFiredPrev;
		else
			pulserTrig = false;
		// The slider sets the longest period, the CV shortens it.
		float period = p.period * fastd::exp2F(-p.periodCv * sane(in.periodCv) * 0.4f);
		period = clampf(period, 0.001f, 60.f);
		pulser.step(dt, period, pulserTrig || in.pulserOne, p.pulserMode == PULSER_FREE && !in.trigPulserOn, p.pulserSustained);

		// --- Sequencer ------------------------------------------------------
		bool seqTrig;
		if (in.trigSeqOn)
			seqTrig = seqEdge.rise(in.trigSeq);
		else if (p.seqTrig == SEQ_KEY)
			seqTrig = keyRise;
		else if (p.seqTrig == SEQ_PULSER)
			seqTrig = pulser.fired;
		else
			seqTrig = false;
		if (in.seqReset)
			seq.stage = -1;
		seq.step(dt, clampi(p.stages, 3, kSteps), seqTrig);
		if (seq.fired && !p.stepPulse[seq.current()]) {
			// A stage whose pulse switch is off advances silently.
			seq.fired = false;
			seq.pulseLeft = 0.f;
		}
		seqFiredPrev = seq.fired;

		// --- Random ---------------------------------------------------------
		bool randomTrig;
		if (in.trigRandomOn)
			randomTrig = randomEdge.rise(in.trigRandom);
		else
			randomTrig = sourceRise(p.randTrig, keyRise);
		if (randomTrig)
			random.draw();

		// --- Envelope -------------------------------------------------------
		bool envRise, envHigh;
		if (in.trigEnvOn) {
			envRise = envEdge.rise(in.trigEnv);
			envHigh = envEdge.high;
		}
		else {
			envRise = sourceRise(p.envTrig, keyRise);
			envHigh = p.envTrig == SRC_KEY ? keyHigh
				: p.envTrig == SRC_PULSER ? pulser.pulseHigh() : seq.pulseHigh();
		}
		float envLevel = env.step(dt, p.attack, p.sustain, p.decay, p.envMode, envRise, envHigh);
		float envV = 10.f * envLevel;

		// --- Preamp, envelope detector, inverter ------------------------------
		float ext = in.extOn ? sane(in.ext) : 10.f * noise.next() - 5.f;
		float pre = 10.f * fastd::tanhF(ext * p.preampGain * 0.1f);
		// Card 10: full-wave peak detector, then R14 / C4 (see kDetector*).
		float rect = std::fabs(pre);
		float detTau = rect > detector ? kDetectorAttack : kDetectorRelease;
		detector += (rect - detector) * dt / (detTau + dt);
		detectorOut += (detector - detectorOut) * dt / (kDetectorSmooth + dt);

		// --- Oscillators (oversampled) ----------------------------------------
		float timbre = sTimbre.step(clampf(p.timbre + p.timbreCv * sane(in.timbreCv) * 0.1f, 0.f, 1.f), smoothCoef);
		float shape = sShape.step(clampf(p.shape + p.shapeCv * sane(in.shapeCv) * 0.1f, 0.f, 1.f), smoothCoef);
		float depth = sDepth.step(clampf(p.modDepth + p.modDepthCv * sane(in.modDepthCv) * 0.1f, 0.f, 1.f), smoothCoef);

		float octOsc = p.pitch + (p.oscKeyboard ? voct : 0.f) + p.pitchPolarity * p.pitchCv * sane(in.pitchCv);
		float octMod = (p.modKeyboard ? voct : 0.f) + p.modFreqCv * sane(in.modFreqCv) + sane(in.modFm);
		const float osRate = sampleRate * kOversample;
		float dOsc = clampf(kFreqC4 * fastd::exp2F(octOsc), 0.f, 20000.f) / osRate;
		float fmIn = std::max(0.f, 1.f + p.modFmDepth * sane(in.modFmAudio) * 0.2f);
		float dMod = clampf(p.modHz * fastd::exp2F(octMod) * fmIn, 0.f, 20000.f) / osRate;
		// C3 across the summer of the timbre circuit.
		float foldLp = 1.f - fastd::expF(-2.f * kPi * Folder::kCutoff / osRate);
		float foldDrive = lerp(kTimbreDriveMin, kTimbreDriveMax, timbre);
		float fm = p.modType == MOD_FM ? fmDeviation(depth) : 0.f;
		float spikeDecay = fastd::expF(-1.f / (kSpikeTau * osRate));
		float mix = kShapeMax * shape;

		for (int i = 0; i < kOversample; i++) {
			// Modulation oscillator
			phaseMod += dMod;
			if (phaseMod >= 1.f)
				phaseMod -= 1.f;
			float mod;
			if (p.modWave == WAVE_SAW)
				mod = 2.f * phaseMod - 1.f - polyBlep(phaseMod, dMod);
			else if (p.modWave == WAVE_SQUARE)
				mod = (phaseMod < 0.5f ? 1.f : -1.f) + polyBlep(phaseMod, dMod) - polyBlep(wrap(phaseMod + 0.5f), dMod);
			else
				mod = 4.f * std::fabs(phaseMod - 0.5f) - 1.f;

			// Complex oscillator
			// Linear FM: the modulation is added to the reference current of
			// the exponential converter (card 7). That current cannot change
			// sign: the oscillator stops when the modulation exceeds 100 %.
			float d = std::min(dOsc * std::max(0.f, 1.f + fm * mod), 0.45f);
			phaseOsc += d;
			if (phaseOsc >= 1.f)
				phaseOsc -= 1.f;
			// Card 9 is a triangle oscillator; the sine is shaped from the
			// triangle (card 8, Q1) and feeds the timbre circuit only.
			float sine = std::sin(2.f * kPi * phaseOsc);
			float folded = folder.step(sine * foldDrive, foldLp);
			// The comparator that turns the triangle around makes the square:
			// its edges sit on the peaks of the triangle, a quarter of a
			// period away from the zero crossings of the sine. Which edge
			// gives the spike is not known: taken on the low peak.
			float pLow = wrap(phaseOsc + 0.25f);   // 0 at the low peak
			float pHigh = wrap(phaseOsc + 0.75f);  // 0 at the high peak
			spikeNeg *= spikeDecay;
			spikePos *= spikeDecay;
			if (d > 0.f && pLow < d)
				spikeNeg += fastd::powF(spikeDecay, pLow / d);
			if (d > 0.f && pHigh < d)
				spikePos += fastd::powF(spikeDecay, pHigh / d);
			float wave;
			if (p.oscShape == SHAPE_SPIKE) {
				float neg = spikeNeg + 0.5f * polyBlep(pLow, d);
				float pos = spikePos + 0.5f * polyBlep(pHigh, d);
				// AC coupled: the mean of the two pulses is taken out.
				wave = kSpikeBump * pos - kSpikeDepth * neg + (kSpikeDepth - kSpikeBump) * kSpikeTau * d * osRate;
			}
			else if (p.oscShape == SHAPE_SQUARE)
				wave = kSquareLevel * ((pLow < 0.5f ? 1.f : -1.f) + polyBlep(pLow, d) - polyBlep(pHigh, d));
			else
				wave = kTriangleLevel * (1.f - 4.f * std::fabs(wrap(phaseOsc + 0.25f) - 0.5f));
			// Card 8: resistive mix of the timbre signal (R45) and the wave (VT1).
			float osc = folded + (wave - folded) * mix;
			// Card 5: the balanced modulator always runs at 100 % and gives
			// -(1 + mod) times the signal; the index crossfades from the dry
			// signal to it (vactrols VT6, VT7). Ring modulation sits at mid
			// course, where the two carriers cancel; at the top the signal is
			// fully amplitude modulated and twice as large ("4.5 -> 9.0 V
			// p-p" on B2080-5A, measured by D. Brown on the cards).
			// The law of the index is taken linear (est.).
			if (p.modType == MOD_AM)
				osc *= 1.f - 2.f * depth - depth * mod;

			decOsc.push(osc);
			decMod.push(mod);
		}
		float oscV = 5.f * decOsc.read();
		float modV = 5.f * decMod.read();

		// --- Lo pass gates ----------------------------------------------------
		float cv1 = in.gate1CvOn ? sane(in.gate1Cv) : envV;
		float cv2 = in.gate2CvOn ? sane(in.gate2Cv) : envV;
		float g1 = gate1.step(in.gate1InOn ? sane(in.gate1In) : oscV, p.gate1Level + p.gate1Cv * cv1 * 0.1f, p.gate1Mode, sampleRate);
		// "Balanced external": the same modulator (see the oscillators above)
		// works on the preamp signal on its way to gate 2.
		float preToGate = p.modType == MOD_BAL_EXT ? pre * (1.f - 2.f * depth - depth * modV * 0.2f) : pre;
		float src2 = p.gate2Source == G2_MOD_OSC ? modV : p.gate2Source == G2_PREAMP ? preToGate : gate1Prev;
		float g2 = gate2.step(src2, p.gate2Level + p.gate2Cv * cv2 * 0.1f, p.gate2Mode, sampleRate);
		gate1Prev = g1;

		// --- Output -----------------------------------------------------------
		// Channel and master sliders are at unity at 0.8, with some headroom above.
		float dry = 1.25f * (g1 * sChA.step(p.chA, smoothCoef) + g2 * sChB.step(p.chB, smoothCoef));
		// The tank is only driven while the reverb slider is up: its 200
		// all-pass sections are the most expensive part of the instrument.
		float wet = sReverb.step(p.reverb, smoothCoef);
		float wetA = 0.f, wetB = 0.f;
		if (p.reverb > 0.f || wet > 1e-4f) {
			float drive = tankDrive.step(dry);
			wetA = kSpringGain * springA.step(drive);
			wetB = kSpringGain * springB.step(drive);
			reverbIdle = false;
		}
		else if (!reverbIdle) {
			springA.clear();
			springB.clear();
			tankDrive.lp = 0.f;
			reverbIdle = true;
		}
		float master = 1.25f * sMaster.step(p.master, smoothCoef);

		out.seqCv = 10.f * p.step[seq.current()];
		out.seqPulse = seq.pulseHigh() ? 10.f : 0.f;
		out.env = envV;
		out.ramp = pulser.ramp();
		out.pulse = pulser.pulseHigh() ? 10.f : 0.f;
		out.randA = random.a;
		out.randB = random.b;
		out.randC = random.c;
		out.randD = random.d;
		out.modOsc = modV;
		out.osc = oscV;
		out.gate1 = g1;
		out.gate2 = g2;
		out.preamp = pre;
		out.detector = std::min(10.f, kDetectorGain * detectorOut);
		out.inv = 10.f - sane(in.inv);
		out.monitor = dry + wet * 0.5f * (wetA + wetB);
		out.left = (dry + wet * (0.75f * wetA + 0.25f * wetB)) * master;
		out.right = (dry + wet * (0.25f * wetA + 0.75f * wetB)) * master;
		out.stage = seq.current();
		out.gate1Open = gate1.vac;
		out.gate2Open = gate2.vac;
	}

private:
	static int clampi(int x, int lo, int hi) {
		return x < lo ? lo : (x > hi ? hi : x);
	}
	static float wrap(float t) {
		return t >= 1.f ? t - 1.f : t;
	}
	bool sourceRise(int source, bool keyRise) const {
		return source == SRC_KEY ? keyRise : source == SRC_PULSER ? pulser.fired : seq.fired;
	}
};

}  // namespace easel
