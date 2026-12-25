#pragma once
// BRUME (lot 2412, moteurs): DRONECMD, two square or triangle oscillators
// through an overdriven band-pass that two LFOs locked together sweep; after
// the Grendel Drone Commander of Eric Archer (Rare Waves). Pure C++17, nothing
// allocated, nothing locked.
//
// What the notices give (ref/moteurs/drone_commander/SOURCES.md):
//   * two oscillators, square or triangle each, a crossfader between them;
//   * LFO 1: SHAPE from a click to a ramp, either way round;
//   * LFO 2, PULSE: a square held by a phase-locked loop at 2, 4, 8 or 16 times
//     the first; it takes a moment to lock;
//   * a band-pass (no low-pass: the sound is thin when it is high), overdriven;
//     its low range oscillates by itself and climbs the harmonics in steps.
// Here the oscillators play the notes held, the first LFO the clock of Core.
// (est.): one range of 40 Hz to 6 kHz, the Q, the curves, the lock in 0.5 s.
#include <cmath>
#include <cstdint>

namespace brume {
namespace dronecmd {

enum CmdN { DC_WAVE, DC_OSC2, DC_BEAT, DC_MIX, DC_RATE, DC_SHAPE, DC_DEPTH, DC_PULSE, DC_PDEPTH, DC_RESO, DC_COUNT };
constexpr const char* kWaveSteps = "sq+sq|tri+tri|sq+tri|tri+sq";
constexpr int kRates = 8;
constexpr const char* kRateSteps = "12 bars|6 bars|4 bars|3 bars|2 bars|1 bar|1/2|1/4";
constexpr float kRateBeats[kRates] = {48.f, 24.f, 16.f, 12.f, 8.f, 4.f, 2.f, 1.f};  // each one divides the 48 beats the machine counts
constexpr const char* kPulseSteps = "x2|x4|x8|x16";
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

struct DroneCmd {
	static constexpr int kV = 8, kTick = 16;
	static constexpr float kPi = 3.14159265f;
	struct Voice {
		float p1 = 0.f, p2 = 0.f, d1 = 0.f, d2 = 0.f, ic1 = 0.f, ic2 = 0.f, even = 1.f;
		bool live = false;
	};
	Voice v[kV];
	float sr = 48000.f, cut = -1.f, g = 0.f, dg = 0.f, k = 0.5f, pulse = 0.f, lfoS = 0.f, pulseS = 0.f, mix = 0.5f, dmix = 0.f, drift[2] = {}, w1 = 1.f, w2 = 1.f, depth = 0.f, pdepth = 0.f, last = 0.f;
	int count = 0;
	uint32_t rng = 0xD0C0u;
	void setSampleRate(float rate) {
		sr = rate;
		reset();
	}
	void reset() {
		for (Voice& x : v)
			x = Voice();
		cut = -1.f;
		pulse = lfoS = pulseS = 0.f;
		count = 0;
	}
	float bi() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(static_cast<int32_t>(rng)) * (1.f / 2147483648.f);
	}
	static int step(float x, int n) {
		const int i = static_cast<int>(std::lround(x));
		return i < 0 ? 0 : (i >= n ? n - 1 : i);
	}
	/// SHAPE: the middle a click; to the right it rises like a ramp, to the left it falls like one.
	static float lfo(float ph, float s) {
		const float a = std::fabs(s), w = 0.02f + 0.98f * a, x = s > 0.f ? 1.f - ph : ph;
		return x < w ? 1.f - x / w : 0.f;
	}
	static float blep(float t, float d) {
		if (t < d) {
			t /= d;
			return t + t - t * t - 1.f;
		}
		if (t > 1.f - d) {
			t = (t - 1.f) / d;
			return t * t + t + t + 1.f;
		}
		return 0.f;
	}
	static float wave(float p, float d, float square) {
		const float tri = 1.6f * (4.f * std::fabs(p - 0.5f) - 1.f);  // near the square's level (est.)
		float q = p + 0.5f;
		if (q >= 1.f)
			q -= 1.f;
		const float sq = (p < 0.5f ? 1.f : -1.f) + blep(p, d) - blep(q, d);
		return tri + square * (sq - tri);
	}
	template <class In>
	void tick(const In& in) {
		const float* n = in.native;
		const int kind = step(n[DC_WAVE], 4);
		const float ease = std::fmin(1.f, kTick / (0.012f * sr));
		w1 += ((kind == 0 || kind == 2 ? 1.f : 0.f) - w1) * ease;
		w2 += ((kind == 0 || kind == 3 ? 1.f : 0.f) - w2) * ease;
		depth += (clamp01(n[DC_DEPTH]) - depth) * ease;
		pdepth += (clamp01(n[DC_PDEPTH]) - pdepth) * ease;
		dmix = (clamp01(n[DC_MIX]) - mix) * ease / kTick;
		// The two LFOs: the second is pulled to its place by the first (0.5 s).
		const float len = kRateBeats[step(n[DC_RATE], kRates)], times = static_cast<float>(2 << step(n[DC_PULSE], 4));
		float ph = in.beat / len;
		ph -= std::floor(ph);
		const float hz = std::fmax(in.bpm, 20.f) / 60.f / len;
		float want = ph * times;
		want -= std::floor(want);
		float err = want - pulse;
		err -= std::floor(err + 0.5f);
		pulse += times * hz * kTick / sr + err * std::fmin(1.f, kTick / (0.5f * sr) * 3.f);
		pulse -= std::floor(pulse);
		const float slew = std::fmin(1.f, kTick / (0.0015f * sr));
		lfoS += (lfo(ph, 2.f * clamp01(n[DC_SHAPE]) - 1.f) - lfoS) * slew;
		pulseS += ((pulse < 0.5f ? 1.f : 0.f) - pulseS) * slew;
		const float base = clamp01(in.timbre) + 0.6f * depth * lfoS + 0.35f * pdepth * pulseS + 0.4f * (in.position - 0.5f);
		// The filter follows the notes held a little (40 %), or the low ones are lost under it (est.).
		float sum = 0.f;
		int held = 0;
		for (int i = 0; i < kV; i++)
			if (in.v[i].amp > 0.f) {
				sum += std::log2(std::fmax(in.v[i].hz, 8.f) / 261.6256f);
				held++;
			}
		const float to = clamp01(base + (held ? 0.4f / 7.23f * sum / static_cast<float>(held) : 0.f));
		cut = cut < 0.f ? to : cut + (to - cut) * std::fmin(1.f, kTick / (0.002f * sr));
		const float gTo = std::tan(kPi * std::fmin(40.f * std::exp2(7.23f * cut), 0.4f * sr) / sr);
		dg = (gTo - g) / kTick;
		// RESO: to a filter that sings alone at its top, lower down first as the notice says.
		const float r = clamp01(n[DC_RESO]);
		k += (1.6f * (1.f - r) * (1.f - r) + 0.035f + 0.12f * cut * r - k) * ease;
		const float semis = std::round(n[DC_OSC2]), beat = clamp01(n[DC_BEAT]);
		for (float& d : drift)
			d += (3.f * bi() - d) * 0.02f * kTick / 16.f;
		for (int i = 0; i < kV; i++) {
			Voice& x = v[i];
			if (in.v[i].amp <= 0.f) {
				if (x.live)
					x = Voice();
				continue;
			}
			if (!x.live) {
				x.live = true;
				x.p1 = 0.5f + 0.5f * bi();
				x.p2 = 0.5f + 0.5f * bi();
				x.p1 -= std::floor(x.p1);
				x.p2 -= std::floor(x.p2);
			}
			const float f = in.v[i].hz * std::exp2(in.pitchCents / 1200.f);
			x.d1 = std::fmin(0.45f, f / sr);
			// 1.4 dB less an octave up: the filter passes more of the high notes (measured, against ANS).
			x.even = std::exp2(-0.2326f * std::fmax(-4.f, std::fmin(4.f, std::log2(std::fmax(f, 8.f) / 261.6256f))));
			x.d2 = std::fmin(0.45f, (f * std::exp2((semis + 0.01f * drift[1]) / 12.f) + 5.f * beat * beat) / sr);
		}
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		if (in.sampleRate != sr)
			setSampleRate(in.sampleRate);
		if (count == 0)
			tick(in);
		count = count + 1 >= kTick ? 0 : count + 1;
		g += dg;
		mix += dmix;
		l = r = 0.f;
		const float wide = 0.3f + 0.6f * in.spread, lift = 1.25f + 0.35f * k;  // a wide band is as loud as a narrow one
		for (int i = 0; i < kV; i++) {
			Voice& x = v[i];
			if (!x.live || in.v[i].amp <= 0.f)
				continue;
			const float a = wave(x.p1, x.d1, w1), b = wave(x.p2, x.d2, w2);
			if ((x.p1 += x.d1) >= 1.f)
				x.p1 -= 1.f;
			if ((x.p2 += x.d2) >= 1.f)
				x.p2 -= 1.f;
			const float in1 = (1.f - mix) * a + mix * b;
			// The band-pass: its own level bends it, so it sings without running away.
			const float kk = k + 0.12f * std::fmin(x.ic1 * x.ic1, 60.f);
			const float a1 = 1.f / (1.f + g * (g + kk));
			const float hp = (in1 - (kk + g) * x.ic1 - x.ic2) * a1, v1 = g * hp, bp = v1 + x.ic1;
			x.ic1 = bp + v1;
			const float v2 = g * bp;
			x.ic2 += 2.f * v2;
			const float o = bp * lift, y = 1.6f * o / (1.f + 0.5f * std::fabs(o)) * in.v[i].amp * x.even;
			const float s = ((i & 1) ? -0.25f : 0.25f) * wide;
			l += y * (1.f + s);
			r += y * (1.f - s);
		}
		l *= kLevel;
		r *= kLevel;
	}
	static constexpr float kLevel = 0.55f;
};

}  // namespace dronecmd
}  // namespace brume
