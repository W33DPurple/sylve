// What the circuits of the Model 2600 share: constants, the laws of the slide
// potentiometers, small filters, the random source. Free of <rack.hpp> so the
// engine can be rendered and tested with the host compiler.
//
// Sources, quoted in the comments of src/dsp by their short name (the files
// are under ref/, listed in ref/SOURCES.md):
//   [Service] ARP Instruments, "Models 2600-2606 Service Manual", document
//       90021, new edition of September 1977: circuit descriptions (section
//       2), calibrations (section 3), the schematics of boards 1 to 5 (section
//       7, quoted as [Board 1] ... [Board 5]) and the drawing "2600 slide pot
//       value locations" ([Pots])
//   [Manual] J. Michmerhuizen, "The ARP Synthesizer Series 2600 Owner's
//       Manual" (1971), section 4, the reference chapter with the levels
//   [3620] ARP Instruments, "Model 3620 Keyboard Service Manual", document
//       9000400 (1977): specifications 1.2, functions 1.3, circuits 2
//   [4012], [4072], [4019], [4020], [4022], [4027]: the schematics of the
//       encapsulated submodules, from till.com/arptech
//   [SOS] G. Reid, "ARP Odyssey", Sound On Sound: the two filters compared
// Whatever is not from one of them is marked "(est.)".
//
// Voltages are those of the machine, one for one: 1 V/octave, envelopes and
// gates of +10 V, sawtooth and pulse waves from 0 to +10 V, sine and triangle
// from -5 to +5 V. Only the LEFT and RIGHT OUTPUT jacks are scaled (Synth.hpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace model2600 {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;
/** kT/q at 27 degrees. */
static constexpr float kVt = 0.02585f;
/** What an operational amplifier on +/-15 V can put out. */
static constexpr float kRail = 13.f;
/** A gate is a gate above 2 V (est.; the machine's own gates are +10 V). */
static constexpr float kGateVolts = 2.f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What a jack may bring: anything. Not-a-number and infinities become 0. */
inline float sanitize(float v, float limit = 15.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** tanh, by its continued fraction cut at the seventh order: within 2e-4 up
to 4.5, where it is taken as 1 (as in MINIMOOG/src/dsp/Voice.hpp). */
inline float tanhFast(float x) {
	if (x > 4.5f)
		return 1.f;
	if (x < -4.5f)
		return -1.f;
	float x2 = x * x;
	return x * (135135.f + x2 * (17325.f + x2 * (378.f + x2)))
		/ (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
}

/** An amplifier that reaches its rails: linear to nine tenths of them, then
rounded (est.: the shape of the knee of an LM301 is not documented). */
inline float railClip(float v, float rail = kRail) {
	float knee = 0.9f * rail, room = rail - knee;
	if (v > knee)
		return knee + room * tanhFast((v - knee) / room);
	if (v < -knee)
		return -knee + room * tanhFast((v + knee) / room);
	return v;
}

// --- Slide potentiometers [Pots] ---------------------------------------------
// The drawing gives the law of each of the 57 sliders: 30 are "100K LIN", 21
// "100K AUD", 6 "1 MEG AUD". It does not give the curve of the audio law: the
// usual one has 15 % of the track under the wiper at half travel; that figure
// and the smooth curve through it are (est.).
static constexpr float kTaperBase = 32.1f;  // (sqrt(b) - 1) / (b - 1) = 0.15

/** Fraction of the track of an audio pot under the wiper. */
inline float taperA(float x) {
	return (std::pow(kTaperBase, clampf(x, 0.f, 1.f)) - 1.f) / (kTaperBase - 1.f);
}

/** A pot used as an attenuator and loaded by what follows it: `a` is the
fraction of the track under the wiper, `ratio` the load over the whole track
(a 100k pot into a 100k summing resistor: 1). */
inline float loaded(float a, float ratio) {
	a = clampf(a, 0.f, 1.f);
	return a * ratio / (ratio + a * (1.f - a));
}

/** A function of a slider, recomputed only when the slider moves. */
struct Cached {
	float x = -1e9f, y = 0.f;
	template <typename F>
	float get(float newX, F f) {
		if (newX != x) {
			x = newX;
			y = f(x);
		}
		return y;
	}
};

/** One resistor and one capacitor. */
struct Pole {
	float y = 0.f;
	float low(float x, float g) {
		y += g * (x - y);
		return y;
	}
	float high(float x, float g) {
		y += g * (x - y);
		return x - y;
	}
};

/** Share of the way a first-order circuit of time constant `tau` goes in one
sample. */
inline float poleGain(float tau, float sampleTime) {
	return tau > 1e-9f ? 1.f - std::exp(-sampleTime / tau) : 1.f;
}
inline float poleGainHz(float hz, float sampleTime) {
	return 1.f - std::exp(-2.f * kPi * hz * sampleTime);
}

/** The random source behind the noise transistor: xorshift, and a normal
law from the sum of four uniform draws (variance 1). */
struct Random {
	uint32_t state = 0x2545F491u;

	void seed(uint32_t s) {
		state = s ? s : 1u;
	}
	float uniform() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (state >> 8) * (2.f / 16777216.f) - 1.f;
	}
	float normal() {
		// Four uniforms on [-1, 1]: variance 4/3; scaled to 1.
		return (uniform() + uniform() + uniform() + uniform()) * 0.8660254f;
	}
};

/** A comparator that fires once when its input rises through `high` and is
ready again under `low`. */
struct Edge {
	bool state = false;
	bool rise(float v, float low, float high) {
		if (!state && v >= high) {
			state = true;
			return true;
		}
		if (state && v <= low)
			state = false;
		return false;
	}
};

}  // namespace model2600
