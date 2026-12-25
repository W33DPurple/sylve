#pragma once
// GRAINE, TEMPO: CYCLIC, the time stretch of the Akai samplers (S950, S1000,
// S3000, S2000): the pitch kept, the time cut in cycles of one fixed length
// that are repeated or skipped. Nothing looks for where the wave matches: that
// is the sound (the metal of a voice stretched ten times), and what TONES
// avoids. Pure C++17, no Rack header, nothing allocated
// (tests/moteurs/cyclic.cpp; ref/moteurs/akai_cyclic/SOURCES.md).
//
//   documented  CYCLIC = "a fixed cycle time"; its length is set by hand, in
//               samples, or found by AUTO; STRETCH 25 % to 2000 %
//               (S2000 manual, p. 165-166; S3000XL manual, p. 147)
//   (est.)      the seam between two cycles: a linear crossfade of CYC.XF of
//               the cycle; the bounds of the length (64 to 8192 samples at
//               44.1 kHz); AUTO = the periods of the note nearest 30 ms
//
// At 100 % and with no transposition each new cycle starts exactly where the
// one before goes on: the file as it is.
#include <cmath>

namespace cyclic {

constexpr float kLenMin = 64.f, kLenMax = 8192.f;  // samples at 44.1 kHz (est.)
constexpr float kRefRate = 44100.f;
constexpr float kAutoSeconds = 0.030f;             // (est.)

/// CYCLE 0..1 -> samples at 44.1 kHz; 0 = AUTO (0 samples).
inline float lengthSamples(float v) {
	return v <= 0.004f ? 0.f : kLenMin * std::pow(kLenMax / kLenMin, v > 1.f ? 1.f : v);
}
/// STRETCH 0..1 -> how many times longer: 0.25 .. 20, 1 at kStretchOne.
constexpr float kStretchOne = 0.316f;
inline float stretchTimes(float v) {
	if (std::fabs(v - kStretchOne) < 0.006f)
		return 1.f;
	v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
	// 0.25 to 1 below the middle mark, 1 to 20 above: 100 % exactly at the mark.
	return v < kStretchOne ? 0.25f * std::pow(4.f, v / kStretchOne) : std::pow(20.f, (v - kStretchOne) / (1.f - kStretchOne));
}
/// The cycle in samples out. `noteHz` = the note as it sounds (0 = not known), for AUTO.
inline double cycleOut(float v, float sr, double noteHz) {
	const float n = lengthSamples(v);
	double len = n > 0.f ? static_cast<double>(n) * sr / kRefRate : static_cast<double>(kAutoSeconds) * sr;
	if (n <= 0.f && noteHz > 20.0) {
		const double per = sr / noteHz;
		len = per * std::fmax(1.0, std::floor(len / per + 0.5));
	}
	return len < 16.0 ? 16.0 : len;
}

struct Shifter {
	double head[2] = {0.0, 0.0};  // the cycle that plays, the one before (fading)
	double age = 0.0, len = 0.0;  // of the cycle that plays
	float xf = 1.f, xfAt = 1.f;   // the seam, samples; how far in it (1 = done)
	bool started = false;

	void reset() { started = false; }
	/// One sample: the time pointer at `at` (frames of the file), read at
	/// `pitch` (signed), cycles of `cycle` samples, seam of `seam` (0..1 of the
	/// cycle); `period` = the wave's, in frames of the file, when AUTO found one
	/// (0 = the cycles start where the time is, as the machine: a tone of their own). `src`: what tones::Shifter reads.
	template <class Src>
	void sample(const Src& src, double at, double pitch, double cycle, float seam, float& l, float& r, double period = 0.0) {
		if (!started) {
			started = true;
			head[0] = at;
			age = 0.0;
			len = cycle;
			xfAt = 1.f;
		}
		else if (age >= len) {
			age -= len;
			head[1] = head[0];
			head[0] = at;
			if (period > 1.0) {  // AUTO (est.): the next cycle starts on the same place of the wave, the pitch stays
				head[0] = head[1] + std::floor((at - head[1]) / period + 0.5) * period;
				if (head[0] < 0.0)
					head[0] += period;
			}
			len = cycle;
			const float s = seam < 0.f ? 0.f : (seam > 1.f ? 1.f : seam);
			// CYC.XF 0..1 = 1 % to 50 % of the cycle, 16 samples at least: no bare step.
			xf = std::fmax(16.f, static_cast<float>(len) * (0.01f + 0.49f * s));
			xfAt = 0.f;
		}
		src.read(head[0], l, r);
		head[0] += pitch;
		age += 1.0;
		if (xfAt < 1.f) {
			float a, b;
			src.read(head[1], a, b);
			head[1] += pitch;
			l = a + (l - a) * xfAt;
			r = b + (r - b) * xfAt;
			xfAt += 1.f / xf;
		}
	}
};

}  // namespace cyclic
