// The chorus of the Juno-106, from the jack board schematic [SN p.15] and the
// MN3009 data sheet (ref/docs/MN3009.pdf).
//
// The dry signal always goes to the two output amplifiers (IC6: R71 and R73,
// 47k, against R70 and R67, 100k). Switching the chorus on closes two FETs
// (Tr11, Tr12) that add to each output its own delayed copy through 39k (R72,
// R74): the dry sound does not drop, the instrument gets louder.
//
// The delayed copies:
//   - one anti-alias filter for both lines: two Sallen-Key stages around
//     emitter followers, Tr13 (R89 = R88 = 22k, C33 820 pF, C31 680 pF:
//     9.69 kHz, Q 0.55) and Tr14 (R92 = R93 = 22k, C34 1800 pF, C32 270 pF:
//     10.38 kHz, Q 1.29), with f = 1 / (2 pi R sqrt(C1 C2)) and
//     Q = sqrt(C1 / C2) / 2;
//   - at the input of each line, R122 10k and C52 2200 pF: 7.23 kHz;
//   - the line, an MN3009 (IC8, IC10): 256 buckets, clocked between 10 and
//     200 kHz, delay = 256 / (2 f). It samples the signal once per clock
//     period and its two outputs, added by R118 and R119 (3.3k), give one
//     step per period: a 128-sample shift register at the clock rate;
//   - the same two Sallen-Key stages again (Tr15, Tr16 and Tr17, Tr18);
//   - gain against the dry signal: 47k / 39k = 1.205, times the divider of
//     the line output, 47k / (47k + 3.3k / 2) = 0.966, times the 0 dB typical
//     insertion loss of the MN3009: 1.164.
//
// The clocks are two transistor oscillators (Tr19 to Tr23, C53 150 pF, and
// their twins) feeding MN3101 drivers. One LFO sweeps both: a Schmitt trigger
// and an integrator (IC1, a TL062), the triangle (TP4) going to one clock and
// its inverse (IC2a, TP3) to the other, which is what spreads the sound
// between the two outputs.
//   - the triangle turns round at R7 / R6 = 33k / 47k = 0.702 of the swing S
//     of the trigger;
//   - the integrator (C3 0.1 uF) is fed through R5 1M and R8 2.2M, with R4
//     680k from their junction to ground through the FET Tr1, which has R3
//     2.2M across it;
//   - chorus I, FET closed: the current is 0.405 S / (405k + 2.2M) =
//     S / 6.43M, a period of 4 * 0.702 * 6.43M * 0.1 uF = 1.807 s, 0.553 Hz;
//   - chorus II, FET open (R4 + R3 = 2.88M): S / 3.96M, 1.113 s, 0.898 Hz.
//   The capacitor is a 10 % part; the instruments measured sit a little lower
//   ([Analysis], Juno-60: 0.513 and 0.863 Hz).
// Both modes sweep the same distance: the triangle has the same height.
//
// What the schematic does not give without simulating the clock oscillator is
// the range of the clock. The delays are therefore those measured on a
// Juno-60 by [Analysis] (Chorus/README.md): left 1.54 to 5.15 ms, right 1.51
// to 5.40 ms, i.e. clocks of 83 to 25 kHz and 85 to 24 kHz. Mode I+II does
// not exist on a Juno-106, whose two buttons exclude each other [FW ic29
// $015B: one bit for on, one for the rate]; it is kept here as the Juno-60
// plays it: 9.75 Hz, left 3.22 to 3.56 ms, right 3.28 to 3.65 ms, in phase.
//
// The hiss: the MN3009 adds 0.2 mV RMS of noise to a signal that may reach
// 1.5 V RMS (data sheet). One sawtooth is taken to be about 0.17 V RMS at
// the line (est.: 6 V peak to peak at the voice output as for the
// calibration sine [SN p.19, 6], a tenth of it after the voice mixer, R3 33k
// against R1 3.3k), so the noise is 59 dB under one voice.
#pragma once
#include "Voice.hpp"

namespace juno {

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

static constexpr float kSallenKeyHz[2] = {9688.f, 10377.f};
static constexpr float kSallenKeyQ[2] = {0.549f, 1.291f};
static constexpr float kBbdInputHz = 7234.f;
static constexpr int kBbdStages = 256;
static constexpr float kChorusWet = 1.164f;
// 0.2 mV against 0.17 V RMS, for a sawtooth of amplitude 1 (0.577 RMS), as a
// uniform noise put into each bucket: about 0.0007 RMS once filtered.
static constexpr float kBbdNoise = 0.0017f;

/** One MN3009 with its reconstruction filter. The input is taken at each
clock edge, wherever it falls between two samples of the host, and comes out
128 edges later as a step; each step is laid on the two samples around it with
a two-sample polynomial, as the edges of the DCO are, so that the staircase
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
			post[i].setLowpass(kSallenKeyHz[i], kSallenKeyQ[i], sr);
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
	clock frequency over the sample rate, `hiss` how much of the noise (1: the MN3009's). */
	float process(float x, float previous, float rate, float hiss = 1.f) {
		float before = 0.f, now = 0.f;
		clock += rate;
		while (clock >= 1.f) {
			clock -= 1.f;
			// The edge fell `t` samples ago.
			float t = clampf(clock / rate, 0.f, 1.f);
			float in = x + (previous - x) * t + kBbdNoise * hiss * noise();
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

struct Chorus {
	struct Mode {
		float hz, minL, maxL, minR, maxR, sign;
	};
	static const Mode& modeOf(int mode) {
		static const Mode modes[4] = {
			{0.553f, 0.00154f, 0.00515f, 0.00151f, 0.0054f, -1.f},  // off: mode I, silent
			{0.553f, 0.00154f, 0.00515f, 0.00151f, 0.0054f, -1.f},
			{0.898f, 0.00154f, 0.00515f, 0.00151f, 0.0054f, -1.f},
			{9.75f, 0.00322f, 0.00356f, 0.00328f, 0.00365f, 1.f},
		};
		return modes[mode & 3];
	}

	float sampleRate = 48000.f;
	OnePole input;
	Biquad pre[2];
	BbdLine lineL, lineR;
	float previous = 0.f;             // the filtered input one sample ago
	float lfo = 0.f;                  // triangle, -1..1
	float direction = 1.f;
	float wet = 0.f;                  // 0 = off, 1 = on, slewed to avoid clicks
	// Centre and half-width of each delay, in seconds, slewed between modes.
	float centreL = 0.0033f, depthL = 0.f, centreR = 0.0033f, depthR = 0.f;
	float wetCoef = 1.f, moveCoef = 1.f;
	int mode = 0;
	bool running = false;
	// What multiplies the rate of the LFO: the CHORUS RATE cable of Rack. 1 is
	// the instrument.
	float speed = 1.f;
	// (lot 26) `rests`: the hiss goes (0.3 s) once nothing comes in; false, the instrument's: it never stops.
	bool rests = false;
	float heard = 0.f, hiss = 1.f;

	void setSampleRate(float sr) {
		sampleRate = sr;
		input.set(kBbdInputHz, sr);
		for (int i = 0; i < 2; i++)
			pre[i].setLowpass(kSallenKeyHz[i], kSallenKeyQ[i], sr);
		lineL.setSampleRate(sr);
		lineR.setSampleRate(sr);
		wetCoef = lagCoef(0.005f, 1.f / sr);
		moveCoef = lagCoef(0.03f, 1.f / sr);
		reset();
	}

	void clearLines() {
		input.reset();
		pre[0].reset();
		pre[1].reset();
		lineL.reset(0x2545F491u);
		lineR.reset(0x9E3779B9u);
		previous = 0.f;
	}

	void reset() {
		clearLines();
		lfo = 0.f;
		direction = 1.f;
		wet = mode ? 1.f : 0.f;
		running = mode != 0;
		const Mode& m = modeOf(mode);
		centreL = 0.5f * (m.minL + m.maxL);
		depthL = 0.5f * (m.maxL - m.minL);
		centreR = 0.5f * (m.minR + m.maxR);
		depthR = 0.5f * (m.maxR - m.minR) * m.sign;
	}

	/** 0 off, 1 = I, 2 = II, 3 = I+II. */
	void setMode(int newMode) {
		mode = newMode & 3;
	}

	/** Delay of each line right now, in seconds. */
	float delayLeft() const {
		return centreL + lfo * depthL;
	}
	float delayRight() const {
		return centreR + lfo * depthR;
	}
	/** Clock of a line for a delay: 256 / (2 delay). */
	static float clockHz(float delaySeconds) {
		return 0.5f * kBbdStages / delaySeconds;
	}

	void process(float in, float& left, float& right) {
		const Mode& m = modeOf(mode);
		wet += ((mode ? 1.f : 0.f) - wet) * wetCoef;
		centreL += (0.5f * (m.minL + m.maxL) - centreL) * moveCoef;
		depthL += (0.5f * (m.maxL - m.minL) - depthL) * moveCoef;
		centreR += (0.5f * (m.minR + m.maxR) - centreR) * moveCoef;
		depthR += (0.5f * (m.maxR - m.minR) * m.sign - depthR) * moveCoef;

		lfo += direction * 4.f * m.hz / sampleRate * speed;
		if (lfo > 1.f) {
			lfo = 2.f - lfo;
			direction = -1.f;
		}
		else if (lfo < -1.f) {
			lfo = -2.f - lfo;
			direction = 1.f;
		}

		if (mode == 0 && wet < 1e-4f) {
			// The FETs are open: nothing of the lines reaches the outputs.
			if (running) {
				clearLines();
				running = false;
			}
			wet = 0.f;
			left = right = in;
			return;
		}
		running = true;
		if (rests) {
			heard = std::max(std::fabs(in), heard * 0.9998f);
			hiss += ((heard > 1e-3f ? 1.f : 0.f) - hiss) * (heard > 1e-3f ? 0.02f : 0.0001f);
		}

		float x = pre[1].process(pre[0].process(input.lowpass(in)));
		float rateL = clockHz(std::max(delayLeft(), 0.0005f)) / sampleRate;
		float rateR = clockHz(std::max(delayRight(), 0.0005f)) / sampleRate;
		float gain = kChorusWet * wet;
		left = in + gain * lineL.process(x, previous, rateL, hiss);
		right = in + gain * lineR.process(x, previous, rateR, hiss);
		previous = x;
	}
};

}  // namespace juno
