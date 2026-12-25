#pragma once
// (lot 1212 jointures, ANALYSE_1212 synthèse § 10) DE-ESS, an insert of the
// Dynamics family: the S of a voice (or the fizz of a hat) taken down, the
// rest untouched. Pure C++17, no allocation (tests/test_lot1212_jointures_deess.cpp).
//
// A high-pass band (2nd order, FREQ 3 .. 10 kHz) is watched (1 ms attack,
// 60 ms release); above THRESH the band over FREQ is turned down, by RANGE at
// most (0 .. 18 dB), and only it: the split is in - LP4 (two low-pass stages),
// out = in - (in - LP4) x (1 - gain). Under the threshold the
// output is the input, sample for sample. LISTEN: the band watched, alone (to set FREQ).
// Settings (q, the insert's): 0 FREQ, 1 THRESH (-40 .. -10 dBFS), 2 RANGE,
// 3 LISTEN (a switch OFF / ON).
#include <cmath>

namespace insdeess {

constexpr const char* kLabelsListen[] = {"OFF", "ON"};
constexpr float kFullScale = 10.f;  // volts

inline float freqOf(float q) { return 3000.f * std::pow(10.f / 3.f, q < 0.f ? 0.f : (q > 1.f ? 1.f : q)); }
inline float threshDb(float q) { return -40.f + 30.f * (q < 0.f ? 0.f : (q > 1.f ? 1.f : q)); }
inline float rangeDb(float q) { return 18.f * (q < 0.f ? 0.f : (q > 1.f ? 1.f : q)); }

struct DeEss {
	float sr = 48000.f;
	float ic1[2] = {}, ic2[2] = {};  // the SVF's state, a side
	float lp1[2][2] = {}, lp2[2][2] = {};  // the split's two low-pass stages, a side
	float env = 0.f, gain = 1.f;
	float lastFreq = -1.f, g = 0.f, k = 1.4142f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
	float atk = 0.f, rel = 0.f;
	float reductionDb = 0.f;  // what it takes now (the display)

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		lastFreq = -1.f;
		atk = 1.f - std::exp(-1.f / (0.001f * sr));
		rel = 1.f - std::exp(-1.f / (0.060f * sr));
	}
	void reset() {
		ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0.f;
		for (int c = 0; c < 2; c++)
			lp1[c][0] = lp1[c][1] = lp2[c][0] = lp2[c][1] = 0.f;
		env = 0.f;
		gain = 1.f;
		reductionDb = 0.f;
	}
	float highPass(int c, float x) {
		float v3 = x - ic2[c];
		float v1 = a1 * ic1[c] + a2 * v3;
		float v2 = ic2[c] + a2 * ic1[c] + a3 * v3;
		ic1[c] = 2.f * v1 - ic1[c];
		ic2[c] = 2.f * v2 - ic2[c];
		return x - k * v1 - v2;
	}
	float lowPass(float* s1, float* s2, float x) const {
		float v3 = x - *s2;
		float v1 = a1 * *s1 + a2 * v3;
		float v2 = *s2 + a2 * *s1 + a3 * v3;
		*s1 = 2.f * v1 - *s1;
		*s2 = 2.f * v2 - *s2;
		return v2;
	}
	/// The part of `x` over FREQ (side c): in - LP4.
	float above(int c, float x) {
		float y = lowPass(&lp1[c][0], &lp1[c][1], x);
		y = lowPass(&lp2[c][0], &lp2[c][1], y);
		return x - y;
	}
	void process(float& l, float& r, const float* q) {
		if (atk == 0.f)
			setSampleRate(sr);
		float f = freqOf(q[0]);
		if (f != lastFreq) {
			lastFreq = f;
			float fc = f < 0.45f * sr ? f : 0.45f * sr;
			g = std::tan(3.14159265f * fc / sr);
			a1 = 1.f / (1.f + g * (g + k));
			a2 = g * a1;
			a3 = g * a2;
		}
		float hl = highPass(0, l), hr = highPass(1, r);
		float lvl = std::fmax(std::fabs(hl), std::fabs(hr)) / kFullScale;
		env += (lvl - env) * (lvl > env ? atk : rel);
		float envDb = env > 1e-6f ? 20.f * std::log10(env) : -120.f;
		float over = envDb - threshDb(q[1]);
		float cut = over > 0.f ? over : 0.f;
		float range = rangeDb(q[2]);
		cut = cut > range ? range : cut;
		reductionDb = cut;
		float want = cut > 0.f ? std::pow(10.f, -cut / 20.f) : 1.f;
		gain += (want - gain) * atk;
		float al = above(0, l), ar = above(1, r);  // (runs always: no jump when it starts cutting)
		if (q[3] >= 0.5f) {  // LISTEN: the band watched alone (the high-pass: no low left)
			l = hl;
			r = hr;
			return;
		}
		if (gain < 0.99999f) {
			l -= al * (1.f - gain);
			r -= ar * (1.f - gain);
		}
	}
};

}  // namespace insdeess
