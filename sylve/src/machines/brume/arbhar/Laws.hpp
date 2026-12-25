// The laws of the controls of the Arbhar: how a knob position (0..1, with its
// CV already added) becomes a time, a count, a gain or an interval. The
// documented points are cited from the firmware 2.0 manual
// (ref/Arbhar-Manual-Firmware-2.0-web.pdf, "[Manual p.N]" is its page
// number) or the firmware 1.6 manual (ref/arbhar-Manual-Firmware-1.6.pdf,
// "[Manual 1.6 p.N]"); everything marked (est.) is an estimate: the firmware
// is closed.
//
// A rotary pot turns 300 degrees, from 7:00 to 5:00, so a "clock" position
// is (hours after 7:00) / 10 of the travel: 10:00 = 0.3, 12:00 = 0.5.
#pragma once

#include "Common.hpp"

namespace arbhar {

/** Piecewise exponential through three documented points: (0, a), (0.5, b),
(1, c). The manual says these knobs "follow an exponential distribution" and
gives the ends and the centre; a single exponential cannot go through the
three, so each half is exponential on its own (the travel stays usable). */
inline float threePointExp(float x, float a, float b, float c) {
	x = clampf(x, 0.f, 1.f);
	if (x <= 0.5f)
		return a * std::pow(b / a, x / 0.5f);
	return b * std::pow(c / b, (x - 0.5f) / 0.5f);
}

/** Grain length: "~4ms - 3s ... exponential, at the centre position the grain
duration is 750 milliseconds" [Manual p.21]. */
inline float lengthSeconds(float x) {
	return threePointExp(x, 0.004f, 0.75f, 3.f);
}

/** "Turning the Length Knob fully anticlockwise crossfades into Wavetable
Mode" [Manual p.42]. Where the crossfade starts and ends is not given: fully
wavetable below 2 % of the travel, fully grains above 6 % (est.). */
inline float wavetableMix(float x) {
	return clampf((0.06f - x) / 0.04f, 0.f, 1.f);
}

/** Hold: "5ms - 10 seconds ... exponential, at the centre position the hold
time is ~2.5 seconds" [Manual p.28]. */
inline float holdSeconds(float x) {
	return threePointExp(x, 0.005f, 2.5f, 10.f);
}

/** Intensity [Manual p.18-19]: the most grains at the centre; fewer either
way; synchronous and even to the left, asynchronous (random timing, and
random amplitudes if configured) to the right; "either of its extreme
settings will disable the Continuous Granular Engine".
The count goes from 44 at the centre [Manual p.18: "By default, 44 grains can
be generated polyphonically"] to one grain at the end of the travel, along an
exponential (est.); the last 2.5 % of each end disables the engine (est.).
The grains are clocked by the length [Manual p.18: "the grains are clocked at
the speed set by the Length Knob and the number of simultaneous sounding
grains is controlled by the Intensity Knob"]: a new grain every length / N,
so that N grains overlap (the out-of-phase grains of the Lexer method
[Manual p.71]). */
struct IntensityLaw {
	bool active = false;
	bool random = false;
	float grains = 0.f;  // N, 1..44, not a whole number
};

constexpr float kIntensityDeadZone = 0.025f;  // (est.)
constexpr int kMaxContinuousGrains = 44;       // [Manual p.18]
constexpr int kMaxStrikeGrains = 44;           // [Manual p.20]

inline IntensityLaw intensityLaw(float x) {
	IntensityLaw l;
	x = clampf(x, 0.f, 1.f);
	float side = std::fabs(x - 0.5f);  // 0 at the centre
	float span = 0.5f - kIntensityDeadZone;
	if (side > span)
		return l;  // an extreme: the engine is off
	l.active = true;
	l.random = x > 0.5f;
	float t = side / span;  // 0 at the centre, 1 at the edge of the dead zone
	l.grains = std::pow((float) kMaxContinuousGrains, 1.f - t);
	return l;
}

/** Input level: "If the knob is at its 10:00 position, the signal ... is
approximately set to unity gain. If the knob exceeds the 10:00 position,
arbhar drives the signal through its preamplifier" [Manual p.10]. Below 10:00
a square law to silence; above, up to +24 dB of drive at full (est.). */
inline float inputGain(float x) {
	x = clampf(x, 0.f, 1.f);
	if (x <= 0.3f) {
		float u = x / 0.3f;
		return u * u;
	}
	return std::pow(10.f, (x - 0.3f) / 0.7f * 24.f / 20.f);
}

/** Output level [Manual p.11 says only that it sets the level]: a square law,
unity at 3:00 (0.8 of the travel), +3.9 dB at full (est.). */
inline float outputGain(float x) {
	x = clampf(x, 0.f, 1.f);
	return x * x / 0.64f;
}

/** Dub: the level of what the layer held, mixed under the new recording: 0
replaces, the centre keeps it at half, full keeps it whole [Manual p.28]. */
inline float dubGain(float x) {
	return clampf(x, 0.f, 1.f);
}

/** Dry/Wet: "equal power crossfade" [Manual p.11]. */
inline void dryWetGains(float x, float& dry, float& wet) {
	float t = clampf(x, 0.f, 1.f) * 0.5f * kPi;
	dry = std::cos(t);
	wet = std::sin(t);
}

/** Pitch knob: the centre is the recorded pitch. The range is not given; the
firmware 1.6 Track & Hold display marks +/-5, 12 and 17 semitones
[Manual 1.6 p.21], so the knob spans at least that: +/-24 semitones (est.). */
constexpr float kPitchKnobSemis = 24.f;
inline float pitchKnobSemis(float x) {
	return (clampf(x, 0.f, 1.f) - 0.5f) * 2.f * kPitchKnobSemis;
}

/** The quantised pitch deviation tables: at each of the twelve stages of the
clockwise half, a grain takes the lower interval, no deviation or the upper
one [Manual p.24-25]. CHROMATIC is the default table of the manual;
OCTAVES is the name of the table of three factory presets [Manual p.65-68],
whose content is not printed: octaves, then two octaves (est.). */
enum QuantTable { QUANT_CHROMATIC = 0, QUANT_OCTAVES = 1 };

inline void deviationInterval(int table, int stage, int& down, int& up) {
	static const int chromatic[12][2] = {
		{-2, 1}, {-1, 2}, {-4, 3}, {-3, 4}, {-7, 5}, {-6, 6},
		{-5, 7}, {-9, 8}, {-8, 9}, {-11, 10}, {-10, 11}, {-12, 12},
	};
	stage = clampi(stage, 1, 12);
	if (table == QUANT_OCTAVES) {
		down = stage <= 6 ? -12 : -24;
		up = stage <= 6 ? 12 : 24;
		return;
	}
	down = chromatic[stage - 1][0];
	up = chromatic[stage - 1][1];
}

/** The unquantised deviation of the anticlockwise half: "bipolar unquantized
random pitch deviation" [Manual p.24], up to +/-12 semitones at full, growing
with the square of the travel so that the first part is fine (est.). */
inline float randomDeviationSpan(float x) {
	float u = clampf((0.5f - x) / 0.5f, 0.f, 1.f);
	return 12.f * u * u;
}

/** Which of the twelve quantised stages, or 0 (none, or the unquantised half). */
inline int deviationStage(float x) {
	if (x <= 0.5f + 0.01f)
		return 0;
	return clampi(1 + (int) ((x - 0.51f) / 0.49f * 12.f), 1, 12);
}

/** Follow Mode speed from the Scan knob [Manual p.39, p.61].
  UNIDIRECTIONAL  1/20 at fully anticlockwise to 20x at fully clockwise;
  BIDIRECTIONAL   stalled at the centre, fastest forward fully clockwise,
                  fastest backward fully anticlockwise (the default
                  [Manual p.64]);
  INVERTED        20x at fully anticlockwise to 1/20 at fully clockwise
                  ("The Scan Knob controls from 20x speed (fully
                  anticlockwise) to a 1/20th in speed" [Manual p.39]).
The 1/20 and 20x ends are documented; the exponential between them and the
small stalled zone at the centre of the bidirectional law are estimates
(1x falls near 2:00 there). */
enum FollowSpeedMode { SPEED_UNI = 0, SPEED_BI = 1, SPEED_INV = 2 };

inline float followSpeed(float x, int mode) {
	x = clampf(x, 0.f, 1.f);
	if (mode == SPEED_UNI)
		return std::pow(400.f, x) / 20.f;
	if (mode == SPEED_INV)
		return std::pow(400.f, 1.f - x) / 20.f;
	float d = std::fabs(x - 0.5f);
	if (d < 0.02f)
		return 0.f;
	float mag = std::pow(400.f, (d - 0.02f) / 0.48f) / 20.f;
	return x > 0.5f ? mag : -mag;
}

/** Spray [Manual p.22-23]: grains start to the right of the Scan position,
"biased towards the current Scan Knob position", wrapping round the end of
the layer; at the maximum the start is "completely random throughout the
entire layer". Returns the offset as a fraction of the layer for a uniform
`u`: a range that grows with the square of the knob, and a bias toward the
scan position (a power of `u`) that relaxes to uniform at the maximum (est.). */
inline float sprayOffset(float x, float u) {
	x = clampf(x, 0.f, 1.f);
	if (x <= 0.f)
		return 0.f;
	float range = x * x;
	float bias = 1.f + 2.f * (1.f - x);
	return range * std::pow(u, bias);
}

/** Onset sensitivity [Manual p.27]: the rise of the spectral flux (in dB,
summed over the bands of the analysis) that counts as an attack. Clockwise is
more responsive. From 24 dB fully anticlockwise to 3 dB fully clockwise
(est.). */
inline float onsetThresholdDb(float x) {
	return 24.f * std::pow(3.f / 24.f, clampf(x, 0.f, 1.f));
}

}  // namespace arbhar
