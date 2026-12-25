// (fusion 6) FORET's copy of tr1000/Master.hpp: this line makes the two differ, so #pragma once never takes one for the other.
// Master section: the "analog FX" block (overdriven state-variable filter and
// drive), the delay and the reverb. Free of <rack.hpp>.
//
// None of this is modelled on Roland's circuits, which are not published:
// these are standard structures set up with the hardware's parameter list.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace r1000 {

static constexpr float kPi = 3.14159265358979f;

// Same order as the hardware's FLT TYPE parameter.
enum FilterType { FILTER_HPF12, FILTER_LPF12, FILTER_HPF24, FILTER_LPF24, FILTER_BPF12 };

/** Trapezoidal state-variable filter (two poles). */
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float low = 0.f, band = 0.f, high = 0.f;

	void step(float x, float g, float k) {
		float a1 = 1.f / (1.f + g * (g + k));
		float a2 = g * a1;
		float a3 = g * a2;
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		low = v2;
		band = v1;
		high = x - k * v1 - v2;
	}
	void clear() {
		ic1 = ic2 = low = band = high = 0.f;
	}
};

/** One channel of the analog FX: input gain into a soft clipper, the filter,
then the drive. Signals are in volts (+/-5 V nominal). */
struct AnalogFx {
	Svf a, b;

	float step(float x, float cutoffHz, float reso, int type, float inGain, float drive, float sampleRate) {
		// Filter input gain: above unity the filter is overdriven.
		x = 5.f * std::tanh(x * inGain * 0.2f);

		float g = std::tan(kPi * std::min(cutoffHz, 0.45f * sampleRate) / sampleRate);
		float k = 2.f - 1.9f * reso;  // Q from 0.5 to 10
		a.step(x, g, k);
		float y;
		switch (type) {
			case FILTER_HPF12: y = a.high; break;
			case FILTER_LPF12: y = a.low; break;
			case FILTER_BPF12: y = a.band; break;
			case FILTER_HPF24:
				b.step(a.high, g, k);
				y = b.high;
				break;
			default:
				b.step(a.low, g, k);
				y = b.low;
				break;
		}

		// Drive: more gain into a slightly asymmetric clipper, level kept
		// roughly constant.
		if (drive > 0.f) {
			float gain = 1.f + 15.f * drive * drive;
			float v = y * gain * 0.2f;
			float clipped = std::tanh(v + 0.15f * drive) - std::tanh(0.15f * drive);
			y = 5.f * clipped / std::sqrt(gain);
			y *= 1.f + drive;
		}
		return y;
	}
};

// The master effects kept from the hardware's MFX list, in its order.
enum MfxType { MFX_CRUSHER, MFX_FILTER_DRIVE, MFX_ISOLATOR, MFX_COMPRESSOR, MFX_COUNT };

/** Master FX: one effect on the stereo mix, with three controls (0..1).
  CRUSHER       BALANCE, SAMPLE, FILTER
  FILTER+DRIVE  CUTOFF, RESO, DRIVE
  ISOLATOR      LOW, MID, HIGH
  COMPRESSOR    THRESHOLD, RATIO, GAIN
Signals are in volts (+/-5 V nominal). */
struct MasterFx {
	AnalogFx filterL, filterR;
	// Crusher
	float crushPhase = 1.f, heldL = 0.f, heldR = 0.f, preL = 0.f, preR = 0.f;
	// Isolator: two fourth-order crossovers per channel
	struct Split {
		Svf low1, low2, high1, high2;
		/** Linkwitz-Riley: `low` and `high` add up to an all-pass of the input. */
		void step(float x, float g, float& low, float& high) {
			const float k = 1.41421f;
			low1.step(x, g, k);
			low2.step(low1.low, g, k);
			high1.step(x, g, k);
			high2.step(high1.high, g, k);
			low = low2.low;
			high = high2.high;
		}
		void clear() {
			low1.clear();
			low2.clear();
			high1.clear();
			high2.clear();
		}
	};
	Split split[2][2];  // [channel][crossover]
	// Compressor
	float envelope = 0.f;
	float reduction = 1.f;  // gain applied by the compressor, for the tests
	// (lot 0812E voix) What the compressor's exp() and pow() gave, kept while
	// their arguments stand (NaN: the first sample computes).
	float compTime[2] = {__builtin_nanf(""), __builtin_nanf("")};
	float compSr[2] = {0.f, 0.f}, compE[2] = {0.f, 0.f};
	float compC1 = __builtin_nanf(""), compThr = 1.f;
	float compC3 = __builtin_nanf(""), compMake = 1.f;

	void clear() {
		filterL.a.clear();
		filterL.b.clear();
		filterR.a.clear();
		filterR.b.clear();
		for (auto& channel : split)
			for (Split& x : channel)
				x.clear();
		crushPhase = 1.f;
		heldL = heldR = preL = preR = 0.f;
		envelope = 0.f;
		reduction = 1.f;
	}

	/** Gain of an isolator band: silence at 0, unity at 0.75, +12.3 dB at 1. */
	static float bandGain(float c) {
		return 4.12f * std::pow(std::min(std::max(c, 0.f), 1.f), 4.92f);
	}

	void step(float& l, float& r, int type, float c1, float c2, float c3, float sampleRate) {
		switch (type) {
			case MFX_CRUSHER: {
				// FILTER: a low-pass before the resampling, 200 Hz to 20 kHz.
				float hz = std::min(200.f * std::pow(100.f, c3), 0.45f * sampleRate);
				float a = 1.f - std::exp(-2.f * kPi * hz / sampleRate);
				preL += (l - preL) * a;
				preR += (r - preR) * a;
				// SAMPLE: the sampling rate falls from 44.1 kHz to 345 Hz, and
				// the word length from 16 to 6 bits.
				float rate = 44100.f * std::exp2(-7.f * c2);
				crushPhase += rate / sampleRate;
				if (crushPhase >= 1.f) {
					crushPhase -= std::floor(crushPhase);
					float levels = std::exp2(15.f - 10.f * c2);
					heldL = std::round(preL * 0.1f * levels) / levels * 10.f;
					heldR = std::round(preR * 0.1f * levels) / levels * 10.f;
				}
				l = l * (1.f - c1) + heldL * c1;
				r = r * (1.f - c1) + heldR * c1;
				break;
			}
			case MFX_FILTER_DRIVE: {
				float hz = 20.f * std::pow(800.f, c1);  // 20 Hz to 16 kHz
				l = filterL.step(l, hz, c2, FILTER_LPF24, 1.f, c3, sampleRate);
				r = filterR.step(r, hz, c2, FILTER_LPF24, 1.f, c3, sampleRate);
				break;
			}
			case MFX_ISOLATOR: {
				// Three bands split at 250 Hz and 4 kHz (24 dB per octave).
				float gl = std::tan(kPi * 250.f / sampleRate);
				float gh = std::tan(kPi * std::min(4000.f, 0.45f * sampleRate) / sampleRate);
				float gain[3] = {bandGain(c1), bandGain(c2), bandGain(c3)};
				float* io[2] = {&l, &r};
				for (int ch = 0; ch < 2; ch++) {
					float low, rest, mid, high;
					split[ch][0].step(*io[ch], gl, low, rest);
					split[ch][1].step(rest, gh, mid, high);
					*io[ch] = gain[0] * low + gain[1] * mid + gain[2] * high;
				}
				break;
			}
			case MFX_COMPRESSOR: {
				// THRESHOLD 0 to -40 dB (0 dB = 5 V), RATIO 1:1 to 1:inf, GAIN 0 to +18 dB.
				// Attack 5 ms, release 150 ms.
				float level = std::max(std::fabs(l), std::fabs(r)) * 0.2f;
				// (lot 0812E voix) The two exp() of the times, the threshold and the
				// gain kept while the knobs and the rate stand (the same floats).
				float time = level > envelope ? 0.005f : 0.150f;
				const int slot = level > envelope ? 0 : 1;
				if (time != compTime[slot] || sampleRate != compSr[slot]) {
					compTime[slot] = time;
					compSr[slot] = sampleRate;
					compE[slot] = std::exp(-1.f / (time * sampleRate));
				}
				envelope += (level - envelope) * (1.f - compE[slot]);
				if (c1 != compC1) {
					compC1 = c1;
					compThr = std::pow(10.f, -2.f * c1);
				}
				float threshold = compThr;
				float slope = std::min(std::max(c2, 0.f), 1.f);
				reduction = envelope > threshold ? std::pow(envelope / threshold, -slope) : 1.f;
				if (c3 != compC3) {
					compC3 = c3;
					compMake = std::pow(10.f, 0.9f * c3);
				}
				float gain = reduction * compMake;
				l *= gain;
				r *= gain;
				break;
			}
		}
	}
};

/** Stereo delay with a low-pass in the feedback path. */
struct Delay {
	std::vector<float> left, right;
	int pos = 0;
	float lpL = 0.f, lpR = 0.f;
	float smoothed = 0.f;

	/** Allocates: call from the constructor, not from the audio thread. */
	void allocate(int maxSamples) {
		left.assign(maxSamples, 0.f);
		right.assign(maxSamples, 0.f);
	}

	void clear() {
		std::fill(left.begin(), left.end(), 0.f);
		std::fill(right.begin(), right.end(), 0.f);
		lpL = lpR = 0.f;
	}

	void step(float inL, float inR, float seconds, float feedback, float sampleRate, float& outL, float& outR) {
		int size = (int) left.size();
		float target = std::min(seconds * sampleRate, size - 2.f);
		if (smoothed == 0.f)
			smoothed = target;
		// A slow glide when the time knob moves, as a tape delay would.
		smoothed += (target - smoothed) * std::min(1.f, 4.f / sampleRate);

		float read = pos - smoothed;
		if (read < 0.f)
			read += size;
		if (read >= size)  // (fusion 6) a read just under 0 wraps to size in float: past the end (a stray read)
			read -= size;
		int i = (int) read;
		float frac = read - i;
		int j = i + 1 < size ? i + 1 : 0;
		outL = left[i] + (left[j] - left[i]) * frac;
		outR = right[i] + (right[j] - right[i]) * frac;

		float damp = std::min(1.f, 2.f * kPi * 6000.f / sampleRate);
		lpL += (outL - lpL) * damp;
		lpR += (outR - lpR) * damp;
		left[pos] = inL + feedback * lpL;
		right[pos] = inR + feedback * lpR;
		pos = pos + 1 < size ? pos + 1 : 0;
	}
};

/** Feedback delay network of eight lines (Householder mixing), with a
low-pass in each line so the top decays faster than the bottom. */
struct Reverb {
	static constexpr int kLines = 8;
	static constexpr int kMax = 1 << 15;
	std::array<std::array<float, kMax>, kLines> buf{};
	std::array<int, kLines> length{};
	std::array<float, kLines> damp{};
	std::array<float, kLines> gain{};
	float gainT60 = 0.f, gainRate = 0.f;
	int pos = 0;

	void setSampleRate(float sampleRate) {
		static const float ms[kLines] = {29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 73.3f};
		for (int i = 0; i < kLines; i++)
			length[i] = std::max(8, std::min(kMax - 1, (int) (ms[i] * 0.001f * sampleRate)));
	}

	void clear() {
		for (auto& b : buf)
			b.fill(0.f);
		damp.fill(0.f);
	}

	void step(float in, float t60, float sampleRate, float& outL, float& outR) {
		const int mask = kMax - 1;
		float v[kLines];
		float sum = 0.f;
		float dampCoef = std::min(1.f, 2.f * kPi * 5000.f / sampleRate);
		if (t60 != gainT60 || sampleRate != gainRate) {
			// Each line loses what its own length calls for to reach -60 dB at t60.
			for (int i = 0; i < kLines; i++)
				gain[i] = std::pow(10.f, -3.f * length[i] / (t60 * sampleRate));
			gainT60 = t60;
			gainRate = sampleRate;
		}
		for (int i = 0; i < kLines; i++) {
			float y = buf[i][(pos - length[i]) & mask];
			damp[i] += (y - damp[i]) * dampCoef;
			v[i] = damp[i] * gain[i];
			sum += v[i];
		}
		outL = v[0] + v[2] + v[4] + v[6];
		outR = v[1] + v[3] + v[5] + v[7];
		float mix = sum * (2.f / kLines);
		for (int i = 0; i < kLines; i++)
			buf[i][pos & mask] = in + v[i] - mix;
		pos = (pos + 1) & mask;
	}
};

}  // namespace r1000
