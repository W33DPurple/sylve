// PS-3100: what every part of the engine shares. Free of <rack.hpp>.
//
// Sources, quoted in the comments of src/dsp by their short name (the files
// are under ref/, see ref/SOURCES.md):
//   [Sch pN]  "PS-3100/3300" factory schematics, ref/PS3100_schematics.pdf,
//       page N of the PDF counted from 0, with the board (KLM-..) and the
//       drawing number (X-12..) of the sheet. Component references (R102,
//       C501~512...) are those of the sheet named.
//   [Manual]  PS-3100 owner's manual as transcribed on Ben Ward's Korg pages,
//       ref/owners_manual/ (section numbers are the manual's).
//   [Manual33] PS-3300 owner's manual, ref/Korg_PS3300owner.pdf: the PSU-3301
//       unit of a PS-3300 is the sound part of a PS-3100 (same boards, same
//       schematics), and this manual says a few things the other does not.
//   [SOS]     Sound On Sound, February 2001, ref/SOS_2001_korg_ps3100.html.
// Whatever is not from one of them is marked "(est.)".
//
// No service manual with an adjustment procedure was found: the schematics
// give the circuits and their component values, not the voltages the trimmers
// are set for. Where a range depends on a trimmer, the figure of the owner's
// manual is used when there is one, an estimate otherwise.
//
// Voltages. Analog control voltages keep the volts of the machine, which are
// printed on its panel: -5 to +5 V, 0 to +5 V, 5 V peak to peak. What the
// machine does with a contact to ground (the inputs and outputs marked with
// the ground symbol: triggers, the release switch) is a positive gate here,
// high above 1 V and 10 V at the outputs. Pitch comes in as 1 V/oct, audio
// goes out at +/-5 V for one key.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ps3100 {

static constexpr float kPi = 3.14159265358979f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** A contact to ground on the machine: a gate here. */
inline bool high(float v) {
	return v > 1.f;
}

/** tan(x) for 0 <= x < 1.45, to one part in ten thousand: every sounding key
needs one at every sample. */
inline float fastTan(float x) {
	float x2 = x * x;
	return x * (945.f + x2 * (x2 - 105.f)) / (945.f + x2 * (15.f * x2 - 420.f));
}

/** 2^x for -60 < x < 60, to five parts in a million. */
inline float fastExp2(float x) {
	float whole = std::floor(x);
	float f = x - whole;
	float p = 1.f + f * (0.693147f + f * (0.240227f + f * (0.0555041f + f * (0.00961813f + f * 0.00133336f))));
	uint32_t bits = (uint32_t) ((int) whole + 127) << 23;
	float scale;
	std::memcpy(&scale, &bits, sizeof(scale));
	return p * scale;
}

// --- Band-limited corners -------------------------------------------------
// A step or a change of slope that falls between two samples is spread over
// those two samples (two-point polynomial). `d` is how long ago it happened,
// in samples, 0 < d <= 1.

/** Step of height 1: what to add to the sample before it. */
inline float blepBefore(float d) {
	return 0.5f * d * d;
}
/** Step of height 1: what to add to the sample after it. */
inline float blepAfter(float d) {
	float u = 1.f - d;
	return -0.5f * u * u;
}
/** Slope rising by 1 per sample: what to add to the sample before it. */
inline float blampBefore(float d) {
	return d * d * d * (1.f / 6.f);
}
/** Slope rising by 1 per sample: what to add to the sample after it. */
inline float blampAfter(float d) {
	float u = 1.f - d;
	return u * u * u * (1.f / 6.f);
}

/** One resistor and one capacitor. */
struct OnePole {
	float y = 0.f, a = 1.f;

	void setCutoff(float hz, float sampleRate) {
		a = 1.f - std::exp(-2.f * kPi * hz / sampleRate);
	}
	void setTau(float seconds, float sampleRate) {
		a = 1.f - std::exp(-1.f / std::max(1e-6f, seconds * sampleRate));
	}
	float lowpass(float x) {
		y += a * (x - y);
		return y;
	}
	float highpass(float x) {
		y += a * (x - y);
		return x - y;
	}
};

/** Two poles, state variable form, solved without a delay in the loop
(trapezoidal integrators): stable at any cutoff, and its coefficients can move
at every sample. */
struct StateVariable {
	float s1 = 0.f, s2 = 0.f;
	float low = 0.f, band = 0.f, high = 0.f;

	void reset() {
		s1 = s2 = low = band = high = 0.f;
	}
	/** g = tan(pi f / rate), k = 1 / Q. */
	void step(float x, float g, float k) {
		float h = 1.f / (1.f + g * (g + k));
		high = (x - (g + k) * s1 - s2) * h;
		band = g * high + s1;
		low = g * band + s2;
		s1 = g * high + band;
		s2 = g * band + low;
	}
};

/** White noise, the same at every run. */
struct Noise {
	uint32_t state = 0x2F6E2B1u;

	void seed(uint32_t s) {
		state = s ? s : 1u;
	}
	/** -1 .. 1, uniform. */
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (float) (int32_t) state * (1.f / 2147483648.f);
	}
};

}  // namespace ps3100
