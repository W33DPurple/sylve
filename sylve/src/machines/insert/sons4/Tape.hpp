#pragma once
// (2026-11-18, lot SONS4, agent effets) TAPE: a tape machine as an insert.
//   pre-emphasis (a shelf over 2.5 kHz, up to +9 dB with DRIVE) -> the
//   house's soft saturation (core::dyn::Sat, cubic with ADAA, its bias moved a
//   little by the slope of the signal: a light hysteresis, even harmonics) ->
//   de-emphasis (the same shelf down) -> the head bump (a bell at 50 / 80 /
//   120 Hz for 7.5 / 15 / 30 IPS, and its dip an octave above) -> the loss of
//   highs (TONE, lower at the slow speed) -> WOW (0.6 Hz, drifting) and
//   FLUTTER (6.5 Hz) on a short line -> HISS (filtered noise that follows
//   the music and fades out 3 s after it stops: the insert falls silent).
// DRIVE changes the colour, not the loudness: the level after the
// saturation follows the level before it (power over a quarter second,
// -12..+12 dB), as the multiband drive of SONS3 does. BUMP and TONE are an
// EQ and do change it a little.
// Latency: the line of WOW sits at 2 ms (the insert's dry side waits as long).
#include "Kit4.hpp"
#include "../../../core/Dyn.hpp"

#include <vector>

namespace sons4 {

enum TapeKnob { TP_DRIVE, TP_TONE, TP_BUMP, TP_WOW, TP_FLUTTER, TP_HISS, TP_SPEED, TP_BIAS, kTapeKnobs };
constexpr int kTapeSpeeds = 3;
constexpr const char* kLabelsTapeSpeed[kTapeSpeeds] = {"7.5 IPS", "15 IPS", "30 IPS"};
constexpr float kTapeBumpHz[kTapeSpeeds] = {50.f, 80.f, 120.f};
constexpr float kTapeTopHz[kTapeSpeeds] = {12000.f, 18000.f, 20000.f};
constexpr float kTapeLineSeconds = 0.002f;

struct Tape {
	float sr = 48000.f;
	core::dyn::Sat sat[2];
	Biquad pre[2], de[2], bump[2], dip[2], top1[2], top2[2], hissHp, hissLp;
	std::vector<float> line[2];
	int size = 0, w = 0;
	float wowPh = 0.f, flutPh = 0.f, drift = 0.f, driftTo = 0.f;
	float slope[2] = {0.f, 0.f}, last[2] = {0.f, 0.f};
	float pin = 0.f, pout = 0.f, gain = 1.f, aPow = 0.f, env = 0.f, aEnv = 0.f, quiet = 0.f;
	int driftLeft = 0;
	Noise rng{0x51A9E7u};
	float driveFor = -1.f, toneFor = -1.f, bumpFor = -1.f;
	int speedFor = -1;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		size = static_cast<int>(0.006f * sr) + 8;
		for (auto& b : line)
			b.assign(static_cast<size_t>(size), 0.f);
		aPow = lag(0.25f, sr);
		aEnv = lag(0.05f, sr);
		hissHp.set(Biquad::HP, 900.f, 0.7f, sr);
		hissLp.set(Biquad::LP, 11000.f, 0.7f, sr);
		driveFor = toneFor = bumpFor = -1.f;
		speedFor = -1;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			sat[c].reset();
			pre[c].reset();
			de[c].reset();
			bump[c].reset();
			dip[c].reset();
			top1[c].reset();
			top2[c].reset();
			std::fill(line[c].begin(), line[c].end(), 0.f);
			slope[c] = last[c] = 0.f;
		}
		hissHp.reset();
		hissLp.reset();
		w = 0;
		wowPh = flutPh = drift = driftTo = 0.f;
		driftLeft = 0;
		pin = pout = env = 0.f;
		gain = 1.f;
		// (FIX2) emptied (Stop, TAILS, a swap): the hiss stays gone until the music
		// comes back (it was 0: 3 s of hiss again after each flush)
		quiet = 3.f;
	}
	static int latency(float sr) { return static_cast<int>(std::lround(kTapeLineSeconds * sr)); }
	float read(int c, float d) const {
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
	void process(float& l, float& r, const float* q, bool mono) {
		const int sp = pos(q[TP_SPEED], kTapeSpeeds);
		const float drive = clamp01(q[TP_DRIVE]);
		if (drive != driveFor || sp != speedFor) {
			driveFor = drive;
			for (int c = 0; c < 2; c++) {
				pre[c].setGain(Biquad::HSHELF, 2500.f, 0.6f, 9.f * drive, sr);
				de[c].setGain(Biquad::HSHELF, 2500.f, 0.6f, -9.f * drive, sr);
			}
		}
		const float bmp = clamp01(q[TP_BUMP]);
		if (bmp != bumpFor || sp != speedFor) {
			bumpFor = bmp;
			for (int c = 0; c < 2; c++) {
				bump[c].setGain(Biquad::PEAK, kTapeBumpHz[sp], 1.1f, 5.f * bmp, sr);
				dip[c].setGain(Biquad::PEAK, 2.2f * kTapeBumpHz[sp], 1.4f, -2.f * bmp, sr);
			}
		}
		const float tone = clamp01(q[TP_TONE]);
		if (tone != toneFor || sp != speedFor) {
			toneFor = tone;
			float hz = expMap(tone, 2500.f, kTapeTopHz[sp]);
			for (int c = 0; c < 2; c++) {
				top1[c].set(Biquad::LP, hz, 0.54f, sr);
				top2[c].set(Biquad::LP, hz, 1.31f, sr);
			}
		}
		speedFor = sp;
		const float d = 0.04f * std::pow(16.f, drive);  // 0.04 (all but clean) .. 0.64 (hard)
		const float hyst = 0.12f * clamp01(q[TP_BIAS]);
		const float bias0 = 0.04f + 0.1f * clamp01(q[TP_BIAS]);
		float in[2] = {l, mono ? l : r}, y[2];
		const int sides = mono ? 1 : 2;
		float pIn = 0.f, pOut = 0.f;
		for (int c = 0; c < sides; c++) {
			float x = pre[c].process(in[c]);
			slope[c] += 0.05f * ((x - last[c]) - slope[c]);
			last[c] = x;
			float b = bias0 + hyst * std::tanh(slope[c] * 8.f);
			float s = sat[c].process(x, d, b);
			s = de[c].process(s);
			pIn += in[c] * in[c];
			pOut += s * s;
			y[c] = s;
		}
		// The colour, not the loudness (the bias's offset out first: a DC block in the bump).
		pin += aPow * (pIn - pin);
		pout += aPow * (pOut - pout);
		if (pin > 1e-6f) {
			float want = std::sqrt((pin + 1e-9f) / (pout + 1e-9f));
			want = clampf(want, 0.25f, 4.f);
			gain += aPow * 4.f * (want - gain);
		}
		// WOW and FLUTTER: the delay around 2 ms.
		const float wow = clamp01(q[TP_WOW]), flut = clamp01(q[TP_FLUTTER]);
		if (--driftLeft <= 0) {
			driftLeft = static_cast<int>(0.4f * sr);
			driftTo = rng.next();
		}
		drift += 2e-5f * (driftTo - drift);
		wowPh += 0.6f / sr;
		wowPh -= std::floor(wowPh);
		flutPh += (6.5f + 0.8f * drift) / sr;
		flutPh -= std::floor(flutPh);
		float dly = kTapeLineSeconds * sr *
		            (1.f + 0.85f * wow * wow * (0.7f * std::sin(kTwoPi * wowPh) + 0.3f * drift) + 0.05f * flut * std::sin(kTwoPi * flutPh));
		dly = clampf(dly, 2.f, static_cast<float>(size - 3));
		// HISS: follows the music, gone 3 s after it stops.
		float lvl = std::sqrt(pIn / static_cast<float>(sides));
		env += aEnv * (lvl - env);
		quiet = lvl > 1e-3f ? 0.f : quiet + 1.f / sr;
		float hissAmt = clamp01(q[TP_HISS]);
		float hissG = hissAmt * hissAmt * 0.03f * (quiet < 3.f ? 1.f - quiet / 3.f : 0.f);
		float hiss = 0.f;
		if (hissG > 0.f)
			hiss = hissLp.process(hissHp.process(rng.next())) * hissG;
		for (int c = 0; c < sides; c++) {
			float s = y[c] * gain;
			s = dip[c].process(bump[c].process(s));
			s = top2[c].process(top1[c].process(s));
			line[c][static_cast<size_t>(w)] = s;
		}
		for (int c = 0; c < sides; c++)
			y[c] = knee12(read(c, dly) + (c ? -hiss : hiss));
		w = w + 1 >= size ? 0 : w + 1;
		l = y[0];
		r = mono ? y[0] : y[1];
	}
};

}  // namespace sons4
