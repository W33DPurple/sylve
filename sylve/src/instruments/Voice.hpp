#pragma once
// Small DSP building blocks for the built-in voices. Everything is
// allocation-free and cheap; the goal is "sounds fine on its own", not a
// flagship synth — CV outputs exist so users can replace these voices.
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace voice {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 2.f * kPi;
constexpr float kFreqC4 = 261.6256f;

inline float voltsToFreq(float volts) {
	return kFreqC4 * std::exp2(volts);
}
inline float semitoneToVolts(int semi) {
	return semi / 12.f;
}
inline float clamp01(float v) {
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}
inline float lerp(float a, float b, float t) {
	return a + (b - a) * t;
}
inline float softClip(float x) {
	return x < -1.f ? -0.6667f : (x > 1.f ? 0.6667f : x - x * x * x / 3.f);
}

/// Deterministic per-module random generator (xorshift32).
struct Rng {
	uint32_t state = 0x9E3779B9u;
	void seed(uint32_t s) { state = s ? s : 0x9E3779B9u; }
	uint32_t next() {
		uint32_t x = state;
		x ^= x << 13;
		x ^= x >> 17;
		x ^= x << 5;
		state = x;
		return x;
	}
	float uniform() { return (next() >> 8) * (1.f / 16777216.f); }  // [0,1)
	int below(int n) { return n <= 0 ? 0 : static_cast<int>(uniform() * n); }
	bool chance(float p) { return uniform() < p; }
};

/// Exponential decay envelope: 1 -> 0.
struct Decay {
	float value = 0.f;
	void trigger(float level = 1.f) { value = level; }
	float process(float sampleTime, float seconds) {
		if (value <= 0.f)
			return 0.f;
		float k = std::exp(-sampleTime / std::max(seconds, 1e-3f) * 6.9f);  // -60 dB at `seconds`
		value *= k;
		if (value < 1e-4f)
			value = 0.f;
		return value;
	}
	bool active() const { return value > 0.f; }
};

/// Linear-attack / exponential-release ADSR driven by a gate.
struct Adsr {
	float value = 0.f;
	bool gate = false;
	void setGate(bool g) { gate = g; }
	float process(float sampleTime, float attack, float decay, float sustain, float release) {
		if (gate) {
			float target = sustain;
			if (value < 1.f && rising_) {
				value += sampleTime / std::max(attack, 1e-3f);
				if (value >= 1.f) {
					value = 1.f;
					rising_ = false;
				}
			}
			else {
				rising_ = false;
				float k = std::exp(-sampleTime / std::max(decay, 1e-3f) * 4.f);
				value = target + (value - target) * k;
			}
		}
		else {
			rising_ = true;
			float k = std::exp(-sampleTime / std::max(release, 1e-3f) * 4.f);
			value *= k;
			if (value < 1e-4f)
				value = 0.f;
		}
		return value;
	}
	bool active() const { return gate || value > 0.f; }

private:
	bool rising_ = true;
};

/// Phase accumulator with polyBLEP saw / square, plus sine and triangle.
struct Osc {
	float phase = 0.f;
	float dphase = 0.f;
	void setFreq(float hz, float sampleRate) { dphase = std::min(hz / sampleRate, 0.45f); }
	void step() {
		phase += dphase;
		if (phase >= 1.f)
			phase -= 1.f;
	}
	static float blep(float t, float dt) {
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
	float saw() const { return 2.f * phase - 1.f - blep(phase, dphase); }
	float sine() const { return std::sin(kTwoPi * phase); }
	float tri() const { return 4.f * std::fabs(phase - 0.5f) - 1.f; }
	float square() const {
		float v = phase < 0.5f ? 1.f : -1.f;
		v += blep(phase, dphase);
		float t = phase + 0.5f;
		if (t >= 1.f)
			t -= 1.f;
		v -= blep(t, dphase);
		return v;
	}
};

/// Chamberlin state-variable filter (lowpass / bandpass / highpass).
struct Svf {
	float low = 0.f, band = 0.f, high = 0.f;
	float f = 0.1f, q = 1.f;
	void set(float cutoffHz, float resonance, float sampleRate) {
		float c = std::min(cutoffHz, sampleRate * 0.22f);
		f = 2.f * std::sin(kPi * c / sampleRate);
		q = 2.f - 1.9f * clamp01(resonance);
	}
	void process(float in) {
		// Two passes for stability at high cutoffs.
		for (int i = 0; i < 2; i++) {
			low += f * 0.5f * band;
			high = in - low - q * band;
			band += f * 0.5f * high;
		}
	}
	void reset() { low = band = high = 0.f; }
};

/// One-pole lowpass.
struct OnePole {
	float y = 0.f;
	float process(float x, float coeff) {
		y += coeff * (x - y);
		return y;
	}
};

/// Fast tanh-like saturation (odd, bounded to about +-1).
inline float saturate(float x) {
	x = std::clamp(x, -3.f, 3.f);
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}

/// DC blocker (one-pole highpass around 10 Hz at any sample rate).
struct DcBlock {
	float x1 = 0.f, y1 = 0.f;
	float process(float x, float sampleRate) {
		float r = 1.f - kTwoPi * 10.f / std::max(sampleRate, 8000.f);
		y1 = x - x1 + r * y1;
		x1 = x;
		return y1;
	}
	void reset() { x1 = y1 = 0.f; }
};

/// Two-pole resonant bandpass (constant-peak biquad).
struct Resonator {
	float b0 = 0.f, a1 = 0.f, a2 = 0.f;
	float z1 = 0.f, z2 = 0.f;
	void set(float hz, float q, float sampleRate) {
		float w = kTwoPi * std::clamp(hz, 20.f, sampleRate * 0.45f) / sampleRate;
		float r = std::exp(-w / (2.f * std::max(q, 0.1f)));
		a1 = -2.f * r * std::cos(w);
		a2 = r * r;
		b0 = (1.f - r) * std::sqrt(1.f + r * r - 2.f * r * std::cos(2.f * w)) * 2.f;
	}
	float process(float x) {
		float y = b0 * x - a1 * z1 - a2 * z2;
		z2 = z1;
		z1 = y;
		return y;
	}
	void reset() { z1 = z2 = 0.f; }
};

/// Karplus-Strong pluck with a fractional delay (in tune up high), a
/// pluck-position comb on the exciter and a one-pole damping loop.
struct Pluck {
	static constexpr int kMax = 4096;
	float buf[kMax] = {};
	int w = 0;
	float delay = 100.f;
	float damp = 0.5f;
	float last = 0.f;
	float body = 0.f;
	Resonator bodyRes;
	bool active = false;
	int silent = 0;

	float readAt(float d) const {
		float rp = static_cast<float>(w) - d;
		while (rp < 0.f)
			rp += kMax;
		int i = static_cast<int>(rp);
		if (i >= kMax) {  // (v10) w - d + kMax can round to kMax exactly in float: one past the end
			i -= kMax;
			rp -= kMax;
		}
		float t = rp - i;
		int j = i + 1 >= kMax ? 0 : i + 1;
		return buf[i] * (1.f - t) + buf[j] * t;
	}

	void trigger(float hz, float sampleRate, float brightness, Rng& rng) {
		hz = std::clamp(hz, 25.f, sampleRate * 0.2f);
		damp = 0.3f + 0.65f * clamp01(brightness);
		// Loop delay compensated for the one-pole (~(1-damp)/damp samples)
		// and the linear interpolation (~0.5 sample).
		delay = std::max(2.f, sampleRate / hz - (1.f - damp) / damp - 0.5f);
		int n = std::min(kMax - 1, static_cast<int>(delay) + 1);
		// Exciter: noise, lowpassed by the brightness, then a comb that
		// mimics plucking a third of the way along the string.
		float k = 0.12f + 0.88f * clamp01(brightness);
		float y = 0.f;
		float burst[kMax];
		for (int i = 0; i < n; i++) {
			y += k * ((rng.uniform() * 2.f - 1.f) - y);
			burst[i] = y;
		}
		int pos = std::max(1, n / 3);
		for (int i = 0; i < n; i++)
			burst[i] -= 0.6f * burst[(i + n - pos) % n];
		std::fill(buf, buf + kMax, 0.f);
		for (int i = 0; i < n; i++)
			buf[i] = burst[i];
		w = n % kMax;
		last = 0.f;
		bodyRes.set(hz * 2.f, 4.f, sampleRate);
		bodyRes.reset();
		body = 1.f;
		silent = 0;
		active = true;
	}

	float process(float decay) {
		if (!active)
			return 0.f;
		float y = readAt(delay);
		last += damp * (y - last);
		buf[w] = last * decay;
		w = w + 1 >= kMax ? 0 : w + 1;
		// A touch of body resonance on the attack.
		body *= 0.9995f;
		float out = y + bodyRes.process(y) * 0.25f * body;
		if (std::fabs(out) < 1e-5f) {
			if (++silent > 2000)
				active = false;
		}
		else
			silent = 0;
		return out;
	}
};

/// Two detuned saws and a sub square through a soft drive and the SVF:
/// the "pad / lead" voice of Chords and Generative.
struct SubtractiveVoice {
	Osc a, b, sub;
	Svf filter;
	float lfoPhase = 0.f;
	void reset(float phaseSeed) {
		a.phase = phaseSeed;
		b.phase = 1.f - phaseSeed;
		sub.phase = 0.f;
		filter.reset();
	}
	/// detune 0..1 (cents-ish spread), subLevel 0..1, drive 0..1.
	float process(float sampleRate, float hz, float detune, float subLevel, float cutoffHz, float reso, float drive) {
		lfoPhase += 0.23f / sampleRate;
		if (lfoPhase >= 1.f)
			lfoPhase -= 1.f;
		float drift = 1.f + 0.0012f * std::sin(kTwoPi * lfoPhase);
		float d = 1.f + 0.002f + 0.01f * detune;
		a.setFreq(hz * d * drift, sampleRate);
		b.setFreq(hz / d, sampleRate);
		sub.setFreq(hz * 0.5f, sampleRate);
		a.step();
		b.step();
		sub.step();
		float raw = (a.saw() + b.saw()) * 0.5f + sub.square() * 0.4f * subLevel;
		raw = saturate(raw * (1.f + 1.5f * drive)) / (1.f + 0.6f * drive);
		filter.set(cutoffHz, reso, sampleRate);
		filter.process(raw);
		return filter.low;
	}
};

/// Equal-power pan: returns (left, right) gains for pan in -1..1.
inline void panGains(float pan, float& l, float& r) {
	float a = (std::clamp(pan, -1.f, 1.f) + 1.f) * 0.25f * kPi;
	l = std::cos(a);
	r = std::sin(a);
}

}  // namespace voice
