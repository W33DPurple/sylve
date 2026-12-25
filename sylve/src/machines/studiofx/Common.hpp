// What the two engines share: the level convention, small filters, the law of
// a logarithmic potentiometer, the ballistics of a VU meter and a two-times
// oversampler. Nothing here knows about Rack.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sfx {

static constexpr float kPi = 3.14159265358979f;

// Level convention of the plugin: a sine of 5 V peak in Rack (the 10 V
// peak-to-peak of an oscillator) stands for the nominal operating level of
// the studio, +4 dBu (1.228 V RMS). So 0 dBu is 5 V / 10^(4/20) = 3.155 V
// peak, and +10 dBm, where both manuals give their distortion, is 9.98 V.
static constexpr float kNominalVolts = 5.f;
static constexpr float kNominalDbu = 4.f;

/** Peak volts in Rack of a sine at `dbu`. */
inline float voltsOfDbu(float dbu) {
	return kNominalVolts * std::pow(10.f, (dbu - kNominalDbu) / 20.f);
}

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

/** Resistance law of an "audio" (logarithmic) potentiometer, 0..1 -> 0..1.
The Allen-Bradley type J pots of both units are of the "A" taper, whose data
sheet gives 10 % of the resistance at half rotation; the exponential that goes
through 0, 10 % and 100 % has a base of 81. The exact curve of a real pot is
made of two or three straight segments: the base is the documented point, the
shape between the points is (est.). */
inline float audioTaper(float x) {
	x = clampf(x, 0.f, 1.f);
	return (std::pow(81.f, x) - 1.f) / 80.f;
}

/** Soft ceiling of an amplifier with a lot of feedback: straight for a long
way, then a sharp knee. y = x / (1 + (x / limit)^6)^(1/6): unity slope at
zero, tends to +/-limit, and for small signals y = x (1 - (x / limit)^6 / 6),
so at half the ceiling the gain is only 0.03 dB down. The exponent 6 is
(est.); it is written out so that no pow() runs per sample. */
inline float softCeiling(float x, float limit) {
	float r = x / limit;
	float r2 = r * r;
	float r6 = r2 * r2 * r2;
	if (r6 < 1e-9f)
		return x;
	return x / std::cbrt(std::sqrt(1.f + r6));
}

/** First-order high-pass used where a transformer or a coupling capacitor
removes the direct component. */
struct DcBlock {
	float a = 0.f, x1 = 0.f, y1 = 0.f;
	void set(float hz, float sampleRate) {
		a = std::exp(-2.f * kPi * hz / sampleRate);
	}
	void reset() {
		x1 = y1 = 0.f;
	}
	float process(float x) {
		float y = x - x1 + a * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

/** The needle of a VU meter (ASA C16.5-1942: it reaches 99 % of a step in
0.3 s and overshoots by 1 to 1.5 %). A second-order system slightly under
critical damping does that: natural frequency 2.1 Hz, damping 0.81. The meter
shows the rectified average of the signal. */
struct VuNeedle {
	float pos = 0.f, vel = 0.f;
	void reset(float p = 0.f) {
		pos = p;
		vel = 0.f;
	}
	/** `target` and the result are in the same unit (a fraction of the
	scale). */
	float process(float target, float sampleTime) {
		const float w = 2.f * kPi * 2.1f, zeta = 0.81f;
		// Semi-implicit Euler: stable for any step shorter than 1 / w.
		float dt = std::min(sampleTime, 0.02f);
		vel += dt * (w * w * (target - pos) - 2.f * zeta * w * vel);
		pos += dt * vel;
		return pos;
	}
};

/** Twice the sample rate and back, with a half-band filter of 8 * Half - 1
taps (Kaiser window, about 80 dB of rejection). Half the taps of a half-band
filter are zero and the centre one is 1/2, which is what the two loops below
use. Half = 8 (63 taps) is flat to 0.42 of the lower rate; Half = 4 (31 taps)
is enough for a second stage, where the signal is already twice oversampled.
The round trip delays by 8 * Half - 2 samples of the higher rate. Half must
be a power of two. */
template <int Half>
struct Halfband2x {
	static constexpr int kEven = 4 * Half;           // taps 0, 2, 4 ...
	static constexpr int kCentre = 4 * Half - 1;
	static constexpr int kDownMask = 8 * Half - 1;
	float even[kEven] = {};
	float upHist[kEven] = {};          // input history, lower rate
	float downHist[8 * Half] = {};     // history at the higher rate
	int upPos = 0, downPos = 0;

	Halfband2x() {
		const double beta = 8.0, pi = 3.14159265358979323846;
		auto bessel = [](double x) {
			double sum = 1.0, term = 1.0;
			for (int k = 1; k < 40; k++) {
				term *= (x / (2.0 * k)) * (x / (2.0 * k));
				sum += term;
			}
			return sum;
		};
		double sum = 0.0;
		double taps[kEven];
		for (int j = 0; j < kEven; j++) {
			double n = 2 * j - kCentre;
			double ideal = std::sin(0.5 * pi * n) / (pi * n);
			double r = n / kCentre;
			taps[j] = ideal * bessel(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / bessel(beta);
			sum += taps[j];
		}
		// The gain at 0 Hz must be exactly one: centre tap 1/2, the rest 1/2.
		for (int j = 0; j < kEven; j++)
			even[j] = (float) (taps[j] * 0.5 / sum);
	}

	void reset() {
		for (float& v : upHist)
			v = 0.f;
		for (float& v : downHist)
			v = 0.f;
		upPos = downPos = 0;
	}

	/** One sample in, two samples out (the first is the earlier). */
	void up(float x, float& a, float& b) {
		upPos = (upPos + 1) & (kEven - 1);
		upHist[upPos] = x;
		// Zero-stuffed input times two: the even output samples see the even
		// taps, the odd ones only the centre tap, a pure delay.
		float acc = 0.f;
		for (int j = 0; j < kEven; j++)
			acc += even[j] * upHist[(upPos - j) & (kEven - 1)];
		a = 2.f * acc;
		b = upHist[(upPos - (2 * Half - 1)) & (kEven - 1)];
	}

	/** Two samples in, one sample out. */
	float down(float a, float b) {
		downPos = (downPos + 1) & kDownMask;
		downHist[downPos] = a;
		downPos = (downPos + 1) & kDownMask;
		downHist[downPos] = b;
		float acc = 0.5f * downHist[(downPos - kCentre) & kDownMask];
		for (int j = 0; j < kEven; j++)
			acc += even[j] * downHist[(downPos - 2 * j) & kDownMask];
		return acc;
	}
};

}  // namespace sfx
