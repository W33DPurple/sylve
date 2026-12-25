// The ring modulator, the reverberation unit, the input amplifiers and the
// output channels of the Synthi AKS. Free of <rack.hpp>. See Common.hpp for
// the sources.
#pragma once
#include "Common.hpp"
#include "Spring.hpp"

namespace synthi {

// --- ring modulator ------------------------------------------------------------------
// [Handbook p.15]: "An advanced design with high input rejection. Manual
// control of output level. Input level 1.5 V p-p max. Output 6 V p-p max.
// Rejection -50 dB at 1.5 V input. Matrix: 13, E, F." [Handbook p.41]: it
// "will break through (in fact signals will go straight through to the
// output, usually distorted) if the signal is larger than about 1.5 V p-p".
// Model: each input linear to 0.72 V and rounded off at 0.9 V, the product
// scaled so that two inputs of 0.75 V give 3 V peak, -50 dB of each input
// leaking through, and what each input has above its knee passed straight on
// (est.: half of it).
static constexpr float kRingInPeak = 0.75f;
static constexpr float kRingGain = 3.f / (kRingInPeak * kRingInPeak);
static constexpr float kRingLeak = 0.00316f;  // -50 dB
static constexpr float kRingBreak = 0.5f;     // (est.)

inline float ringModulate(float a, float b) {
	a = sanitize(a);
	b = sanitize(b);
	float ca = softLimit(a, 1.2f * kRingInPeak);
	float cb = softLimit(b, 1.2f * kRingInPeak);
	float out = kRingGain * ca * cb + kRingLeak * (a + b) + kRingBreak * ((a - ca) + (b - cb));
	return softLimit(out, 3.f);
}

// --- reverberation unit -------------------------------------------------------------
// [Handbook p.16]: "A double spring device with delays of 25 ms and 30 ms.
// Manual controls for mix and level. Max reverb time 2 s. Output 5 V p-p max.
// Control: reverberation -2 V for 0 %, +2 V for 100 % mix. Matrix: 14, G, M."
// [Handbook p.39]: the two delays "are slightly different so that the echoes
// do not reinforce one another"; "it should not be overloaded".
// Each spring rings 2 s to -60 dB: one pass round its loop loses
// 10^(-3 Td / 2 s), shared between the loop gain and the four taps of the
// loop delay (which add up to 1.21). The mix
// is the dial plus a quarter per volt of column M (est.: the handbook gives the
// two ends of the control, not where the dial puts them); the drive is rounded
// at 2.5 V; the level of the pickup was set so that a burst of noise leaves
// as much energy in the tail as it had (est.).
static constexpr float kSpringTd[2] = {0.025f, 0.030f};
static constexpr float kReverbSeconds = 2.f;
static constexpr float kSpringPickup = 0.85f;  // (est., tests)
// The four taps of SpringLine's loop: 0.1 x 0.1 + 0.1 + 0.1 + 1.
static constexpr float kTapSum = 1.21f;
// The taps do not all come back at once: dividing by their sum loses too
// much; measured, the tail is at -60 dB after 2 s with the time stretched by
// this (tests).
static constexpr float kTapStretch = 1.35f;

struct ReverbUnit {
	SpringLine spring[2];
	Pole driveAc, pickupAc;
	float gDrive = 0.f, gPickup = 0.f;
	bool idle = true;

	void setSampleRate(float sr) {
		for (int i = 0; i < 2; i++)
			spring[i].configure(kSpringTd[i], sr, i ? 0x7654321u : 0x1234567u, std::pow(10.f, -3.f * kSpringTd[i] / (kTapStretch * kReverbSeconds)) / kTapSum);
		// The transducers keep the lows out (est.: 150 Hz in, 70 Hz out, as
		// the tanks of the time).
		gDrive = poleGainHz(150.f, 1.f / sr);
		gPickup = poleGainHz(70.f, 1.f / sr);
		idle = true;
	}
	void clear() {
		spring[0].clear();
		spring[1].clear();
		driveAc = pickupAc = Pole();
		idle = true;
	}
	/** The wet signal of the two springs for `in` (column G). */
	float wet(float in) {
		float drive = driveAc.high(softLimit(sanitize(in), 2.5f), gDrive);
		idle = false;
		return pickupAc.high(kSpringPickup * (spring[0].step(drive) + spring[1].step(drive)), gPickup);
	}
};

/** The mix of the reverberation: the MIX dial 0..10 and the volts of M. */
inline float reverbMix(float dial, float cv) {
	return clampf(clampf(dial, 0.f, 10.f) / 10.f + clampf(cv, -10.f, 10.f) * 0.25f, 0.f, 1.f);
}

// --- input amplifiers -----------------------------------------------------------
// [Handbook p.13, 17]: two channels, line 2.5 V p-p or microphone 5 mV,
// LEVEL; rows 8 and 9. [Hinton]: "a discrete transistor op amp with a gain of
// x2 or x200, or x1 with the 100k resistors in the keyboard umbilical cable",
// the LEVEL pot after it. [Handbook p.51]: the keyboard is tuned with INPUT
// LEVEL 1 at 7. A Rack line input (+/- 5 V) enters as 2.5 V p-p would: at
// LEVEL 7 it leaves at 1 V peak, the level of an oscillator (est.); the
// keyboard voltage leaves at its own value at LEVEL 7 (the KS spread
// trimmer is set there, [Handbook p.51]).
inline float inputLevel(float dial) {
	return clampf(dial, 0.f, 10.f) / 7.f;
}
static constexpr float kLineIn = 0.2f;  // (est.)

// --- output channels ------------------------------------------------------------
// [Handbook p.17, Fig. III-5]: two channels, LEVEL, FILTER (a tone control,
// flat at 5), PAN; their output to the matrix (rows 1, 2) after LEVEL;
// "2 V p-p into 600 ohms signal panned", "+/- 5 V DC unpanned"; level
// controlled from columns O and P ("15 dB/V average": the scan reads
// "15dbly"). Signal inputs A (channel 1) and C (channel 2) [Handbook p.22,
// 29: A3, C10, C4]. [Handbook p.33, Exp. 9(g)]: the trapezoid (negative) at O
// makes channel 1 quiet while the shaper is loud: a positive volt is louder.
// The LEVEL law is 40 dB of audio taper (est.), the control adds 15 dB a volt
// and the whole stops at +12 dB over the dial at 10 (est.); the FILTER is a
// first-order low-pass down to 500 Hz under 5, a high-pass up to 2 kHz over
// it (est.); the PAN is linear (est.); the signal outputs round off at 1 V
// (2 V p-p) [Handbook p.13].
static constexpr float kLevelDbPerVolt = 15.f;
static constexpr float kSignalOutPeak = 1.f;

inline float channelLevelGain(float dial, float cv) {
	float x = clampf(dial, 0.f, 10.f) / 10.f;
	if (x <= 0.f)
		return 0.f;
	float g = (std::pow(100.f, x) - 1.f) / 99.f;
	g *= std::pow(10.f, clampf(cv, -12.f, 12.f) * kLevelDbPerVolt / 20.f);
	return std::min(g, 4.f);
}

struct OutputChannel {
	Pole lp, hp;
	float gLp = 1.f, gHp = 0.f, lastTone = -1.f, sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		lastTone = -1.f;
		reset();
	}
	void reset() {
		lp = hp = Pole();
	}
	/** The channel's signal to the matrix (its row) for the volts of its
	input column, its LEVEL, FILTER and the volts of its control column. */
	float process(float in, float level, float tone, float cv) {
		if (tone != lastTone) {
			lastTone = tone;
			float t = clampf(tone, 0.f, 10.f);
			float lpHz = t < 5.f ? 500.f * std::pow(40.f, t / 5.f) : 20000.f;
			float hpHz = t > 5.f ? 10.f * std::pow(200.f, (t - 5.f) / 5.f) : 5.f;
			gLp = poleGainHz(std::min(lpHz, 0.45f * sr), 1.f / sr);
			gHp = poleGainHz(hpHz, 1.f / sr);
		}
		float y = sanitize(in) * channelLevelGain(level, cv);
		y = lp.low(y, gLp);
		return softLimit(hp.high(y, gHp), 5.f);
	}
};

}  // namespace synthi
