// What the three engines share: small filters, the bucket-brigade line and the
// NE570 compander. Nothing here knows about Rack.
//
// The bucket-brigade line is the one of the Juno-106 replica (JUNO106/src/dsp/
// Chorus.hpp, same author, GPL): a shift register that moves at the clock
// rate, wherever the clock edges fall between two samples of the host, and
// whose output steps are laid band-limited on the samples around them.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cfx {

static constexpr float kPi = 3.14159265358979f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What comes from a cable: anything, including NaN. */
inline float sanitize(float v, float limit = 50.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** Coefficient of a one-pole lag of time constant `seconds`. */
inline float lagCoef(float seconds, float sampleTime) {
	return 1.f - std::exp(-sampleTime / std::max(seconds, 1e-6f));
}

struct OnePole {
	float a = 1.f, z = 0.f;
	void set(float hz, float sampleRate) {
		a = 1.f - std::exp(-2.f * kPi * std::min(hz / sampleRate, 0.45f));
	}
	void reset() {
		z = 0.f;
	}
	float lowpass(float x) {
		z += a * (x - z);
		return z;
	}
	float highpass(float x) {
		return x - lowpass(x);
	}
};

/** Second-order low-pass (bilinear). */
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

/** First-order shelf (1 + s / wz) / (1 + s / wp): the pre-emphasis of a
compander when the zero is below the pole, its de-emphasis when they are
swapped. The two are then exact inverses of each other, as the two networks of
the circuit are. */
struct Shelf {
	float b0 = 1.f, b1 = 0.f, a1 = 0.f;
	float x1 = 0.f, y1 = 0.f;

	void set(float zeroHz, float poleHz, float sampleRate) {
		float cz = 1.f / std::tan(kPi * std::min(zeroHz / sampleRate, 0.49f));
		float cp = 1.f / std::tan(kPi * std::min(poleHz / sampleRate, 0.49f));
		b0 = (1.f + cz) / (1.f + cp);
		b1 = (1.f - cz) / (1.f + cp);
		a1 = (1.f - cp) / (1.f + cp);
	}
	void reset() {
		x1 = y1 = 0.f;
	}
	float process(float x) {
		float y = b0 * x + b1 * x1 - a1 * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

/** One bucket-brigade device of `Stages` buckets (a power of two). It samples
its input once per clock period and its two outputs, added, give one step per
period: a shift register of Stages / 2 samples at the clock rate, so the delay
is Stages / (2 f). The memory is in the object: nothing is allocated while
playing, and its size does not depend on the sample rate of the host.

The input is taken at each clock edge, wherever it falls between two samples
of the host, and comes out Stages / 2 edges later as a step; each step is laid
on the two samples around it with a two-sample polynomial, so that the
staircase does not alias more than the real one does. Changing the clock moves
what is already in the buckets faster or slower: the pitch glides, as it does
on the hardware. */
template <int Stages>
struct BbdLine {
	static constexpr int kHeld = Stages / 2;
	float bucket[kHeld] = {};
	int pos = 0;
	float clock = 0.f;      // phase of the clock, in periods
	float held = 0.f;       // the step on the output
	float last = 0.f;       // the sample being built
	float previous = 0.f;   // the input one sample ago
	float noiseAmount = 0.f;
	uint32_t noiseState = 1;

	void reset(uint32_t seed) {
		for (float& b : bucket)
			b = 0.f;
		pos = 0;
		clock = 0.f;
		held = last = previous = 0.f;
		noiseState = seed ? seed : 1;
	}

	float noise() {
		noiseState ^= noiseState << 13;
		noiseState ^= noiseState >> 17;
		noiseState ^= noiseState << 5;
		return (float) (int32_t) noiseState * (1.f / 2147483648.f);
	}

	/** `rate` is the clock frequency over the sample rate. */
	float process(float x, float rate) {
		rate = clampf(rate, 1e-4f, 8.f);
		float before = 0.f, now = 0.f;
		clock += rate;
		while (clock >= 1.f) {
			clock -= 1.f;
			// The edge fell `t` samples ago.
			float t = clampf(clock / rate, 0.f, 1.f);
			float in = x + (previous - x) * t + noiseAmount * noise();
			float out = bucket[pos];
			bucket[pos] = in;
			pos = (pos + 1) & (kHeld - 1);
			float step = out - held;
			held = out;
			before += step * 0.5f * t * t;
			now -= step * 0.5f * (1.f - t) * (1.f - t);
		}
		previous = x;
		float y = last + before;
		last = held + now;
		return y;
	}
};

/** One half of a NE570, used as a compressor before a delay line or as an
expander after it (Signetics data sheet, "basic compressor" and "basic
expander"). The chip rectifies a signal, averages it with its internal 10 k
and the capacitor on its CRECT pin, and makes the gain of a cell proportional
to that average.
  - expander: the cell is in the signal path, gain = average of the input
    over the reference: the level, in dB, is doubled;
  - compressor: the cell is in the feedback of the amplifier and the
    rectifier looks at the output, gain = reference over the average of the
    output: the level, in dB, is halved.
The reference is the level at which both gains are one: 0 dBm, 0.775 V RMS,
whose rectified average is 0.775 * 2 sqrt(2) / pi = 0.698 V. */
struct Ne570 {
	static constexpr float kReference = 0.698f;
	// The compressor cannot have an infinite gain in silence: the resistors
	// that set the operating point of its amplifier (and its own noise) limit
	// it. 40 dB (est.).
	static constexpr float kMaxGain = 100.f;
	float env = 0.f;
	float coef = 1.f;

	/** `capacitor` is the one on the CRECT pin, in farads. */
	void set(float capacitor, float sampleRate) {
		coef = lagCoef(10e3f * capacitor, 1.f / sampleRate);
	}
	void reset() {
		env = 0.f;
	}
	float compress(float x) {
		float gain = std::min(kReference / std::max(env, 1e-6f), kMaxGain);
		float y = x * gain;
		env += coef * (std::fabs(y) - env);
		return y;
	}
	float expand(float x) {
		env += coef * (std::fabs(x) - env);
		return x * env * (1.f / kReference);
	}
};

/** What a bucket-brigade device does to a signal that is too large: it
flattens it, softly. */
inline float bbdSaturate(float x, float limit) {
	return limit * std::tanh(x / limit);
}

}  // namespace cfx
