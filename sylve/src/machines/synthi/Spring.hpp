// The reverberation unit. This file is ARP2600/src/dsp/Spring.hpp of this
// repository (itself EASEL/src/dsp/Spring.hpp; GPL-3.0-or-later, same
// author), with three changes: the namespace; the loop gain is a member set
// by configure() (the Synthi's springs are longer and ring longer than the
// published default); the buffers are sized for the Synthi's two springs up
// to 192 kHz (25 and 30 ms: 8192 samples of loop, a stretch of 32 at most),
// so that the tank fits in an instrument that holds several of them. What the
// documents of the Synthi say of its unit is in Modules.hpp.
//
// One spring of the reverb tank, after the parametric model of V. Valimaki,
// J. Parker and J. Abel, "Parametric Spring Reverberation Effect", JAES 58
// (2010), as described in Parker, EURASIP JASP 2011, and Gamper, Parker,
// Valimaki, DAFx-11.
//
// A wave travelling along a spring is dispersive: low frequencies arrive
// first, which is the "drip" of each echo. The model is a feedback delay loop
// (one echo every Td) containing a DC blocker and a cascade of 100 stretched
// all-pass filters that bend each echo into a chirp below the transition
// frequency fc. The loop delay has two extra taps (pre-echo and ripple).
//
// Left out, and why:
//   - the second loop for the chirps above fc: it is mixed 60 dB below the
//     first one in the paper;
//   - the equalising resonator: its published values could not be checked.
// The paper's 10th-order elliptic low-pass at 4750 Hz is replaced by a
// Chebyshev type I of the same order, ripple and cutoff, whose poles have a
// closed form at any sample rate.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace synthi {

struct SpringLine {
	static constexpr int kSections = 100;
	static constexpr int kMaxStretch = 32;
	static constexpr int kMaxDelay = 1 << 13;
	static constexpr int kBiquads = 5;

	// Published defaults
	static constexpr float kA1 = 0.75f;        // all-pass coefficient, shape of the chirp
	static constexpr float kEcho = 0.1f;       // pre-echo tap gain
	static constexpr float kRipple = 0.1f;     // ripple tap gain
	static constexpr float kNoisePole = 0.93f; // low-pass of the delay modulation

	// Cascade of stretched all-pass filters: each has a delay of k1 samples
	// followed by a first-order all-pass for the fractional part.
	std::array<float, kSections * kMaxStretch> apDelay{};
	std::array<float, kSections> apFrac{};
	int apPos = 0;
	int k1 = 4;
	float a2 = 0.f;

	// Loop delay
	std::array<float, kMaxDelay> line{};
	int writePos = 0;
	float length = 1000.f, echoLength = 200.f, rippleLength = 5.f;
	float modDepth = 0.f;
	float feedback = 0.f;
	float loopGain = 0.8f;  // g_lf of the paper (0.8), subtracted; set by configure()

	// DC blocker
	float dcCoef = 0.99f, dcIn = 0.f, dcOut = 0.f;

	// Delay modulation
	uint32_t rng = 1;
	float noise = 0.f;

	// Output low-pass
	struct Biquad {
		float b0 = 0.f, a1 = 0.f, a2 = 0.f;  // numerator is b0 (1 + z^-1)^2
		float z1 = 0.f, z2 = 0.f;
	};
	std::array<Biquad, kBiquads> lowpass{};

	/** `td` is the time between two echoes of this spring, in seconds. */
	void configure(float td, float sampleRate, uint32_t seed, float gain = 0.8f) {
		loopGain = gain;
		const float pi = 3.14159265358979f;
		rng = seed ? seed : 1;

		// Stretch factor K = fs / (2 fc), split into k1 whole samples and a
		// fractional all-pass covering 1 + the remainder.
		float fc = std::min(4300.f, sampleRate / 6.f);
		float K = std::min(sampleRate / (2.f * fc), (float) kMaxStretch);
		k1 = std::max(1, (int) std::lround(K) - 1);
		float d = K - k1;
		a2 = (1.f - d) / (1.f + d);

		// Loop delay: Td minus the group delay of the cascade at DC.
		float cascadeDelay = K * kSections * (1.f - kA1) / (1.f + kA1);
		length = std::max(64.f, td * sampleRate - cascadeDelay);
		echoLength = std::round(length / 5.f);
		rippleLength = std::round(K);  // 2 K N_ripple with N_ripple = 0.5
		modDepth = 8.f * sampleRate / 44100.f;
		length = std::min(length, kMaxDelay - modDepth - 4.f);

		dcCoef = std::tan(pi / 4.f - pi * 40.f / sampleRate);

		// Chebyshev I, order 10, 1 dB ripple, 4750 Hz, by bilinear transform.
		const int order = 2 * kBiquads;
		const double eps = std::sqrt(std::pow(10.0, 0.1) - 1.0);
		const double a = std::asinh(1.0 / eps) / order;
		const double c = 2.0 * sampleRate;
		const double cutoff = std::min(4750.0, 0.4 * sampleRate);
		const double omega = c * std::tan(3.14159265358979 * cutoff / sampleRate);
		for (int i = 0; i < kBiquads; i++) {
			double theta = 3.14159265358979 * (2 * i + 1) / (2.0 * order);
			double re = -std::sinh(a) * std::sin(theta) * omega;
			double im = std::cosh(a) * std::cos(theta) * omega;
			double A = re * re + im * im;
			double B = -2.0 * re;
			double a0 = c * c + B * c + A;
			lowpass[i].b0 = (float) (A / a0);
			lowpass[i].a1 = (float) (2.0 * (A - c * c) / a0);
			lowpass[i].a2 = (float) ((c * c - B * c + A) / a0);
		}
		clear();
	}

	void clear() {
		apDelay.fill(0.f);
		apFrac.fill(0.f);
		line.fill(0.f);
		feedback = dcIn = dcOut = noise = 0.f;
		for (Biquad& b : lowpass)
			b.z1 = b.z2 = 0.f;
	}

	float tap(float delay) const {
		float pos = writePos - delay;
		int i = (int) std::floor(pos);
		float frac = pos - i;
		const int mask = kMaxDelay - 1;
		return line[i & mask] + (line[(i + 1) & mask] - line[i & mask]) * frac;
	}

	float step(float x) {
		// Loop input and DC blocker
		float in = x + loopGain * feedback;
		float y = 0.5f * (1.f + dcCoef) * (in - dcIn) + dcCoef * dcOut;
		dcIn = in;
		dcOut = y;

		// Dispersion
		for (int j = 0; j < kSections; j++) {
			float& slot = apDelay[j * kMaxStretch + apPos];
			float u = slot;
			float w = a2 * u + apFrac[j];
			apFrac[j] = u - a2 * w;
			float v = y - kA1 * w;
			y = kA1 * v + w;
			slot = v;
		}
		apPos = (apPos + 1) % k1;

		// Loop delay, its length wandering a little as a real spring's does
		line[writePos] = y;
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		float white = (rng >> 8) * (2.f / 16777216.f) - 1.f;
		noise = (1.f - kNoisePole) * white + kNoisePole * noise;
		float base = length + modDepth * noise - echoLength - rippleLength;
		feedback = kEcho * kRipple * tap(base) + kEcho * tap(base + rippleLength)
			+ kRipple * tap(base + echoLength) + tap(base + echoLength + rippleLength);
		writePos = (writePos + 1) & (kMaxDelay - 1);

		// Nothing above the transition frequency leaves the spring
		for (Biquad& b : lowpass) {
			float out = b.b0 * y + b.z1;
			b.z1 = 2.f * b.b0 * y - b.a1 * out + b.z2;
			b.z2 = b.b0 * y - b.a2 * out;
			y = out;
		}
		return y;
	}
};

}  // namespace synthi
