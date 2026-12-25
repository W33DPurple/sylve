// The EFFECTS section of the Polysix, from the schematic of the KLM-368 board
// [SM p.8] and its adjustment procedure [SM p.22-23, 5 (5)]. The instrument
// is monophonic from here on: one signal comes in, one goes out.
//
// Three bucket-brigade lines, MN3004 (IC1, IC2, IC3): 512 buckets each, so a
// delay of 512 / (2 f) = 256 / f for a clock f. The bucket-brigade model is the
// one of the Juno-106 replica (same author), with 256 held samples per line.
//
// Around the lines:
//   - a compander, NE571 (IC7, IC8): one half compresses 2:1 what goes into
//     the lines, the other half expands what comes out. The level comes back
//     as it was and the hiss of the lines goes down with the sound; only that
//     second effect is modelled (the noise put into the buckets follows the
//     square root of the level);
//   - in front, one filter for the three lines: two Sallen-Key stages around
//     emitter followers (Q13, Q25: R70 = R71 ~ 12k, C53 0.0012 uF, C52 680 pF,
//     and R73 = R74 12k, C54, C55): f = 1 / (2 pi R sqrt(C1 C2)) = 14.7 kHz,
//     Q = sqrt(C1 / C2) / 2 = 0.66;
//   - behind each line, R49 and R50 (2.2k) add its two outputs into C29
//     0.0022 uF (66 kHz, left out), then the same two Sallen-Key stages (Q10,
//     Q9: R45 = R46 = R42 = R43 = 12k, C30 and C27 0.0012 uF, C28 and C25
//     680 pF).
//
// The clock of each line is a current-controlled oscillator (Q3/Q4, Q7/Q8,
// Q11/Q12 and a 4013): its frequency follows the sum of the currents sent to
// it, so the modulation is linear in frequency. The schematic prints the three
// ranges next to the mode outputs, "CH 120k ~ 60 kHz, PH 500k ~ 100 kHz, EN
// 100k ~ 30 kHz", and the adjustment procedure the clock periods:
//   - ENSEMBLE, INTENSITY 10: longest period 30 us (VR1, VR2, VR3); INTENSITY
//     0: shortest period 4 to 8 us;
//   - PHASE, SPEED 0: 8 to 12 us down to 1.5 to 3 us; SPEED 10: 2.5 to 3.5 us
//     down to 1 to 2 us (the knob also shifts the clocks, through IC19b,
//     -0.4 * (15 V + knob voltage) = -4 to -8 V);
//   - CHORUS, SPEED 0: 16 to 22 us down to 8 to 12 us.
// The middle of each bracket is used. What the knob does to the chorus range
// at other speeds is not given: it is left where it is at 0 (est.).
//
// Modulation:
//   - CHORUS and PHASE: one triangle (IC18a integrator, C77 0.1 uF, and IC16b
//     comparator). Its control voltage Vc is printed: 0.17 to 13.8 V
//     (IC19a: 1.4167 * v + 6.25 for the -4.29 to +5.36 V of the knob). The
//     integrator gets Vc through R138 430k with half of Vc on its other input
//     (R139 = R137 = 220k), and Q23 pulls R198 220k to ground to turn round:
//     Vc / 860k one way, Vc / 901k the other, on 0.1 uF. The comparator turns
//     round on (out - 15 V) / 3 (R169 = R135 = R136 = 220k, R136 taken to
//     ground, est.), a swing of 9 V. Period = 9 V * 0.1 uF * (860k + 901k) /
//     Vc: 0.11 Hz at 0, 8.9 Hz at 10, linear in the knob;
//   - ENSEMBLE: two three-phase oscillators, each a ring of three inverters
//     of IC22 (14069) wired as leaky integrators. A ring of three turns where
//     each stage lags by 60 degrees, f = tan(60) / (2 pi Rf C): R206-R208 10M
//     and C88-C90 0.15 uF, 0.18 Hz; R200-R204 3.3M and C85-C87 0.022 uF,
//     3.8 Hz. Each line takes one phase of each, the slow one through 100k
//     (R218-R220) and the fast one through 1.2M (R221-R223): twelve to one.
//
// Mixing (IC12, IC13, then one FET per mode: Q18, Q19, Q20, and Q15 for OFF):
//   - OFF: the signal as it came;
//   - CHORUS: the signal through C62 0.033 uF and R100 100k (gain 1, 48 Hz
//     high-pass) plus line 3 through C60 0.033 uF and R91 150k (0.67, 32 Hz),
//     R98 100k in the feedback. [SM p.23 (6)] notes that "the CHORUS waveform
//     is not as full" as the others: those capacitors;
//   - PHASE: the signal (R99 100k) plus line 3 (R102 75k: 1.33), R101 100k;
//   - ENSEMBLE: the three lines (R85, R86, R87 100k, R94 100k), no dry signal.
// Each FET is driven through 4.7M and 0.01 uF (R93, C63...): a mode fades in
// and out in 47 ms.
//
// After the mixer, IC15 (LM13600) is a two-pole low-pass that follows the
// treble of the sound, to hide the hiss of the lines when nothing covers it:
// "1.2 mA: fc = 20 kHz" is printed on its control current. IC11 amplifies the
// top of the spectrum (C71 0.015 uF, R109 1k: above 10.6 kHz, up to R106 / R109
// = 330 times), a diode rectifies it into C40 1 uF (charged through R89 2.2k:
// 2.2 ms, emptied by R88 100k: 0.1 s). At rest the filter keeps the current of
// R125 1M (14 uA: 240 Hz). The sensitivity between the two is not worked out
// (est.). In OFF the filter is held open (Q27).
#pragma once
#include "Voice.hpp"

namespace p6 {

/** Second-order low-pass. */
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float z1 = 0.f, z2 = 0.f;

	void setLowpass(float hz, float q, float sampleRate) {
		float w = 2.f * kPi * clampf(hz / sampleRate, 1e-5f, 0.45f);
		float cs = std::cos(w), alpha = std::sin(w) / (2.f * q);
		float norm = 1.f / (1.f + alpha);
		b0 = b2 = 0.5f * (1.f - cs) * norm;
		b1 = (1.f - cs) * norm;
		a1 = -2.f * cs * norm;
		a2 = (1.f - alpha) * norm;
	}
	void reset() {
		z1 = z2 = 0.f;
	}
	float process(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
};

static constexpr float kSallenKeyHz = 14680.f, kSallenKeyQ = 0.664f;
static constexpr int kBbdStages = 512;
// The MN3004 adds a noise of the order of 0.2 mV RMS to a signal that may
// reach about 1.5 V RMS (the figures of the MN3009 data sheet, same family,
// used for the Juno-106; est. here). As a uniform noise put into each bucket,
// for a sawtooth of amplitude 1:
static constexpr float kBbdNoise = 0.0017f;
// Level at which the compander is at unity (est.): one voice.
static constexpr float kCompanderNominal = 0.3f;
// The rectifier of the NE571 (C56-C59 3.3 uF on its internal 10k): 33 ms.
static constexpr float kCompanderTau = 0.033f;

static constexpr float kFxLfoMinHz = 0.11f, kFxLfoMaxHz = 8.9f;
static constexpr float kEnsembleSlowHz = 0.184f, kEnsembleFastHz = 3.8f;
static constexpr float kEnsembleFastShare = 1.f / 13.f;
static constexpr float kChorusDry = 1.f, kChorusWet = 100.f / 150.f;
static constexpr float kChorusDryHz = 48.2f, kChorusWetHz = 32.2f;
static constexpr float kPhaseDry = 1.f, kPhaseWet = 100.f / 75.f;
static constexpr float kModeFade = 0.047f;
static constexpr float kTrackerHz = 10610.f, kTrackerAttack = 0.0022f, kTrackerRelease = 0.1f;
static constexpr float kTrackerRestHz = 240.f, kTrackerOpenHz = 20000.f;
// Treble that opens the filter fully, for a sawtooth of amplitude 1 (est.).
static constexpr float kTrackerFull = 0.002f;

/** One MN3004 with its reconstruction filter. The input is taken at each
clock edge, wherever it falls between two samples of the host, and comes out
256 edges later as a step; each step is laid on the two samples around it with
a two-sample polynomial, as the edges of the VCO are, so that the staircase
does not alias more than the real one does. */
struct BbdLine {
	static constexpr int kHeld = kBbdStages / 2;
	float bucket[kHeld] = {};
	int pos = 0;
	float clock = 0.f;      // phase of the clock, in periods
	float held = 0.f;       // the step on the output
	float last = 0.f;       // the sample being built
	uint32_t noiseState = 1;
	Biquad post[2];

	void setSampleRate(float sr) {
		for (int i = 0; i < 2; i++)
			post[i].setLowpass(kSallenKeyHz, kSallenKeyQ, sr);
	}

	void reset(uint32_t seed) {
		for (float& b : bucket)
			b = 0.f;
		pos = 0;
		clock = 0.f;
		held = last = 0.f;
		noiseState = seed;
		post[0].reset();
		post[1].reset();
	}

	float noise() {
		noiseState ^= noiseState << 13;
		noiseState ^= noiseState >> 17;
		noiseState ^= noiseState << 5;
		return (float) (int32_t) noiseState * (1.f / 2147483648.f);
	}

	/** `x` and `previous` are the input now and one sample ago, `rate` the
	clock frequency over the sample rate, `hiss` the noise per bucket. */
	float process(float x, float previous, float rate, float hiss) {
		float before = 0.f, now = 0.f;
		clock += rate;
		while (clock >= 1.f) {
			clock -= 1.f;
			// The edge fell `t` samples ago.
			float t = clampf(clock / rate, 0.f, 1.f);
			float in = x + (previous - x) * t + hiss * noise();
			float out = bucket[pos];
			bucket[pos] = in;
			pos = (pos + 1) & (kHeld - 1);
			float step = out - held;
			held = out;
			before += step * 0.5f * t * t;
			now -= step * 0.5f * (1.f - t) * (1.f - t);
		}
		float y = last + before;
		last = held + now;
		return post[1].process(post[0].process(y));
	}
};

/** The two-pole low-pass of IC15 (trapezoidal state-variable filter). */
struct TrackingFilter {
	float s1 = 0.f, s2 = 0.f;
	float g = 1.f;
	void reset() {
		s1 = s2 = 0.f;
	}
	void set(float hz, float sampleRate) {
		g = std::tan(kPi * clampf(hz / sampleRate, 1e-5f, 0.45f));
	}
	float process(float x) {
		const float k = 1.4142f;
		float a1 = 1.f / (1.f + g * (g + k));
		float v1 = a1 * (g * (x - s2) + s1);
		float v2 = s2 + g * v1;
		s1 = 2.f * v1 - s1;
		s2 = 2.f * v2 - s2;
		return v2;
	}
};

struct Effects {
	enum Mode { OFF, CHORUS, PHASE, ENSEMBLE };

	float sampleRate = 48000.f;
	Biquad pre[2];
	BbdLine line[3];
	OnePole chorusDry, chorusWet, treble;
	TrackingFilter tracker;
	float previous = 0.f;             // the filtered input one sample ago
	float lfo = 0.f, direction = 1.f; // triangle, -1..1
	float slow = 0.f, fast = 0.f;     // phases of the two rings, in turns
	float weight[4] = {1.f, 0.f, 0.f, 0.f};
	float lo = 60000.f, hi = 100000.f;  // range of the clock of line 3, slewed
	float level = 0.f;                // what the compander measures
	float trebleLevel = 0.f;
	float trackerHz = kTrackerOpenHz;
	float fadeCoef = 1.f, levelCoef = 1.f, trackerUp = 1.f, trackerDown = 1.f;
	int trackerCount = 0;
	bool running = false;
	// For the tests
	float lfoHz = 0.f;
	float clockHz[3] = {};

	void setSampleRate(float sr) {
		sampleRate = sr;
		float dt = 1.f / sr;
		for (int i = 0; i < 2; i++)
			pre[i].setLowpass(kSallenKeyHz, kSallenKeyQ, sr);
		for (BbdLine& l : line)
			l.setSampleRate(sr);
		chorusDry.set(kChorusDryHz, sr);
		chorusWet.set(kChorusWetHz, sr);
		treble.set(kTrackerHz, sr);
		fadeCoef = lagCoef(kModeFade, dt);
		levelCoef = lagCoef(kCompanderTau, dt);
		trackerUp = lagCoef(kTrackerAttack, dt);
		trackerDown = lagCoef(kTrackerRelease, dt);
		reset();
	}

	void clearLines() {
		pre[0].reset();
		pre[1].reset();
		line[0].reset(0x2545F491u);
		line[1].reset(0x9E3779B9u);
		line[2].reset(0x7F4A7C15u);
		previous = 0.f;
	}

	void reset() {
		clearLines();
		chorusDry.reset();
		chorusWet.reset();
		treble.reset();
		tracker.reset();
		lfo = 0.f;
		direction = 1.f;
		slow = fast = 0.f;
		weight[0] = 1.f;
		weight[1] = weight[2] = weight[3] = 0.f;
		level = trebleLevel = 0.f;
		trackerHz = kTrackerOpenHz;
		trackerCount = 0;
		running = false;
	}

	/** Rate of the triangle for the SPEED knob, 0..1. */
	static float lfoRate(float knob) {
		return kFxLfoMinHz + (kFxLfoMaxHz - kFxLfoMinHz) * clampf(knob, 0.f, 1.f);
	}

	/** Lowest and highest clock of a mode for the knob, in Hz: see the top of
	the file. Periods in microseconds, interpolated along the knob. */
	static void clockRange(int mode, float knob, float& low, float& high) {
		knob = clampf(knob, 0.f, 1.f);
		float longest, shortest;
		switch (mode) {
			case PHASE:
				longest = 10.f + (3.f - 10.f) * knob;
				shortest = 2.25f + (1.5f - 2.25f) * knob;
				break;
			case ENSEMBLE:
				// 6 us is the shortest period at 0 and 30 us the longest at
				// 10 [SM]; 10 us at 10 is the "100k" of the schematic; the
				// little that is left of the sweep at 0 (8 us) is est.
				longest = 8.f + (30.f - 8.f) * knob;
				shortest = 6.f + (10.f - 6.f) * knob;
				break;
			default:
				longest = 19.f;
				shortest = 10.f;
				break;
		}
		low = 1e6f / longest;
		high = 1e6f / shortest;
	}

	/** Delay of a line for its clock: 256 / f. */
	static float delayOf(float clock) {
		return 0.5f * kBbdStages / clock;
	}

	float process(float in, int mode, float knob) {
		mode = std::max(0, std::min(3, mode));
		for (int i = 0; i < 4; i++)
			weight[i] += ((i == mode ? 1.f : 0.f) - weight[i]) * fadeCoef;
		float wet = weight[1] + weight[2] + weight[3];

		if (mode == OFF && wet < 1e-4f) {
			// The three FETs are open: nothing of the lines reaches the output.
			if (running) {
				clearLines();
				chorusDry.reset();
				chorusWet.reset();
				tracker.reset();
				trebleLevel = 0.f;
				running = false;
			}
			weight[0] = 1.f;
			weight[1] = weight[2] = weight[3] = 0.f;
			return in;
		}
		running = true;

		// --- Modulation ---
		lfoHz = lfoRate(knob);
		lfo += direction * 4.f * lfoHz / sampleRate;
		if (lfo > 1.f) {
			lfo = 2.f - lfo;
			direction = -1.f;
		}
		else if (lfo < -1.f) {
			lfo = -2.f - lfo;
			direction = 1.f;
		}
		slow += kEnsembleSlowHz / sampleRate;
		if (slow >= 1.f)
			slow -= 1.f;
		fast += kEnsembleFastHz / sampleRate;
		if (fast >= 1.f)
			fast -= 1.f;

		// --- Into the lines ---
		level += (std::fabs(in) - level) * levelCoef;
		float hiss = kBbdNoise * std::sqrt(std::min(1.f, level * (1.f / kCompanderNominal)));
		float x = pre[1].process(pre[0].process(in));

		// Line 3 serves the three modes: its range moves over when the mode
		// changes, the modulation is taken from the mode at once.
		// While a mode fades out the range stays where it was.
		if (mode != OFF) {
			float low, high;
			clockRange(mode, knob, low, high);
			lo += (low - lo) * fadeCoef;
			hi += (high - hi) * fadeCoef;
		}
		float b[3] = {0.f, 0.f, 0.f};
		bool ensemble = weight[3] > 1e-4f || mode == ENSEMBLE;
		for (int i = ensemble ? 0 : 2; i < 3; i++) {
			float m;
			if (mode == ENSEMBLE || (mode == OFF && weight[3] > weight[1] + weight[2])) {
				float turn = (float) i * (1.f / 3.f);
				m = (1.f - kEnsembleFastShare) * std::sin(2.f * kPi * (slow + turn))
					+ kEnsembleFastShare * std::sin(2.f * kPi * (fast + turn));
			}
			else {
				m = lfo;
			}
			clockHz[i] = lo + (hi - lo) * 0.5f * (1.f + m);
			b[i] = line[i].process(x, previous, clockHz[i] / sampleRate, hiss);
		}
		previous = x;

		// --- Out of them ---
		float out = weight[0] * in
			+ weight[1] * (kChorusDry * chorusDry.highpass(in) + kChorusWet * chorusWet.highpass(b[2]))
			+ weight[2] * (kPhaseDry * in + kPhaseWet * b[2])
			+ weight[3] * (b[0] + b[1] + b[2]);

		// --- The filter that follows the treble ---
		float top = std::fabs(treble.highpass(out));
		trebleLevel += (top - trebleLevel) * (top > trebleLevel ? trackerUp : trackerDown);
		if (--trackerCount <= 0) {
			trackerCount = 16;
			float open = std::min(1.f, trebleLevel * (1.f / kTrackerFull));
			// Held open in OFF, and while a mode fades out.
			open = std::max(open, weight[0]);
			trackerHz = kTrackerRestHz + (kTrackerOpenHz - kTrackerRestHz) * open;
			tracker.set(trackerHz, sampleRate);
		}
		return tracker.process(out);
	}
};

}  // namespace p6
