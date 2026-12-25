#pragma once
// (2026-11-18, lot SONS4, agent effets) FLANGER: a short delay that moves,
// added to the sound. Its centre and depth start from the JP-8000's flangers
// (machines/jp8000/Effects.hpp: 2 .. 4 ms, 1.5 .. 3.6 ms of sweep, feedback
// 0.5 .. 0.85, the "jet" at 0.85).
//   MANUAL   where the delay sits: 0.15 .. 8 ms (turned by hand with DEPTH at
//            0: the jet on a break, swept live);
//   DEPTH    how far the LFO moves it (to MANUAL x 0.1 .. x 2);
//   FEEDBACK -95 .. +95 %: hollow under the centre, metallic over it (the
//            loop is bounded and saturates softly: it never runs away);
//   RATE     FREE (SPEED) or a length of Core's tempo, 1/4 .. 8 BARS (the
//            sweep on the bar, from Core's clock);
//   SPEED    FREE's rate, 0.02 .. 5 Hz;
//   MODE     TAPE (two tape decks: the sound and its delayed copy),
//            THRU-ZERO (two lines, one held at MANUAL, the other sweeping
//            through it: the comb passes through zero, the cancellation of
//            the jet), BBD (a darker, slightly noisy bucket brigade);
//   STEREO   the right side's LFO late, 0 .. 180 degrees;
//   TONE     a low pass in the loop (dark .. open).
#include "Kit4.hpp"

#include <vector>

namespace sons4 {

enum FlangerKnob { FL_MANUAL, FL_DEPTH, FL_FEEDBACK, FL_RATE, FL_SPEED, FL_MODE, FL_STEREO, FL_TONE, kFlangerKnobs };
constexpr int kFlangerRates = 7;
constexpr const char* kLabelsFlangerRate[kFlangerRates] = {"FREE", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
constexpr float kFlangerBeats[kFlangerRates] = {0.f, 1.f, 2.f, 4.f, 8.f, 16.f, 32.f};
constexpr int kFlangerModes = 3;
constexpr const char* kLabelsFlangerMode[kFlangerModes] = {"TAPE", "THRU-0", "BBD"};

struct Flanger {
	float sr = 48000.f;
	std::vector<float> line[2];
	int size = 0, w = 0;
	double freePhase = 0.0;
	float fb[2] = {0.f, 0.f}, lp[2] = {0.f, 0.f}, manNow = -1.f;
	Biquad bbd[2];
	Noise rng{0x3C6EF372u};
	float env = 0.f, envFall = 0.9999f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		size = static_cast<int>(0.020f * sr) + 8;
		for (auto& b : line)
			b.assign(static_cast<size_t>(size), 0.f);
		for (Biquad& b : bbd)
			b.set(Biquad::LP, 5500.f, 0.6f, sr);
		envFall = std::exp(-1.f / (0.2f * sr));
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			std::fill(line[c].begin(), line[c].end(), 0.f);
			fb[c] = lp[c] = 0.f;
			bbd[c].reset();
		}
		w = 0;
		freePhase = 0.0;
		manNow = -1.f;
		env = 0.f;
	}
	float tap(int c, float d) const {
		float p = static_cast<float>(w) - d;
		while (p < 0.f)
			p += static_cast<float>(size);
		int i = static_cast<int>(p);
		// (FIX2) w - d + size can round to size exactly in float: one past the end
		if (i >= size) {
			i -= size;
			p -= static_cast<float>(size);
		}
		float f = p - static_cast<float>(i);
		int j = i + 1 >= size ? 0 : i + 1;
		return line[c][static_cast<size_t>(i)] + f * (line[c][static_cast<size_t>(j)] - line[c][static_cast<size_t>(i)]);
	}
	void process(float& l, float& r, const float* q, bool mono, const Ctx& c) {
		const int rate = pos(q[FL_RATE], kFlangerRates), mode = pos(q[FL_MODE], kFlangerModes);
		float ph;
		if (rate == 0) {
			freePhase += static_cast<double>(expMap(q[FL_SPEED], 0.02f, 5.f)) / sr;
			freePhase -= std::floor(freePhase);
			ph = static_cast<float>(freePhase);
		}
		else {
			double p = c.beats / kFlangerBeats[rate];
			ph = static_cast<float>(p - std::floor(p));
		}
		// MANUAL glides (a hand on it sweeps without zipper).
		float man = expMap(q[FL_MANUAL], 0.15f, 8.f) * 0.001f * sr;
		if (manNow < 0.f)
			manNow = man;
		manNow += lag(0.02f, sr) * (man - manNow);
		const float depth = clamp01(q[FL_DEPTH]);
		const float fbk = 0.95f * bip(q[FL_FEEDBACK]);
		const float toneA = 1.f - std::exp(-kTwoPi * expMap(q[FL_TONE], 1500.f, 18000.f) / sr);
		float in[2] = {l, mono ? l : r}, out[2];
		float a = std::max(std::fabs(in[0]), std::fabs(in[1]));
		env = a > env ? a : env * envFall;
		const float hum = clamp01(env * 20.f);
		const int sides = mono ? 1 : 2;
		for (int s = 0; s < sides; s++) {
			float p = s ? ph + 0.5f * clamp01(q[FL_STEREO]) : ph;
			p -= std::floor(p);
			float lfo = 0.5f - 0.5f * std::cos(kTwoPi * p);  // 0..1, a triangle's smooth cousin
			float d;
			if (mode == 1)
				d = manNow * (1.f + depth * 2.f * (lfo - 0.5f) * 1.9f);  // through the fixed one
			else
				d = manNow * (0.1f + 0.9f * (1.f - depth) + depth * 2.f * lfo);
			d = clampf(d, 1.f, static_cast<float>(size - 3));
			float x = in[s] + softLimit(fbk * fb[s], 6.f);
			if (mode == 2)
				x = bbd[s].process(x) + 0.0015f * hum * rng.next();  // its noise only while it plays
			line[s][static_cast<size_t>(w)] = x;
			float wet = tap(s, d);
			lp[s] += toneA * (wet - lp[s]);
			wet = lp[s];
			fb[s] = wet;
			float ref = mode == 1 ? tap(s, std::max(1.f, manNow)) : in[s];
			out[s] = 0.5f * (ref + wet);
		}
		w = w + 1 >= size ? 0 : w + 1;
		l = knee12(out[0]);
		r = knee12(mono ? out[0] : out[1]);
	}
};

}  // namespace sons4
