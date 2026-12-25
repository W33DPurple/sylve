// The two effects the Mod CV input can drive [Manual p.31-32, p.43-46]: the
// stereo reverb and the feedback/delay. The manual describes what the CV does
// (decay "up to infinite", a freeze at +5 V, "shimmering modulation" on the
// negative side, the delay times and feedback levels) but not how the effects
// are built; the structures here are estimates:
//
//   Reverb  eight delay lines (31 to 74 ms) fed back through a Householder
//           matrix with a one-pole damping in each line, read with a slowly
//           moving tap (deeper on the "shimmer" side); a frozen reverb keeps
//           its feedback at exactly one, without damping and without input.
//           The structure follows GRANULAR/src/dsp/Fx.hpp of this repository
//           (same author, same licence), with the modulation and the freeze
//           added.
//   Delay   one line per output, up to 1.1 s, feedback through a gentle low
//           pass (est.: 7 kHz for the echoes, 9 kHz for the Karplus-Strong
//           side, which keeps the 99 % feedback of the manual from ringing for
//           ever).
#pragma once

#include <vector>

#include "Common.hpp"

namespace arbhar {

struct Reverb {
	static constexpr int kLines = 8;
	static constexpr int kSize = 1 << 15;  // 170 ms at 192 kHz
	std::vector<float> buf[kLines];
	float baseLen[kLines] = {};
	float gain[kLines] = {};
	float damp[kLines] = {};
	float lfo[kLines] = {};
	int write = 0;
	float fs = 48000.f;
	float dampCoeff = 0.5f;
	float lastT60 = -1.f;

	Reverb() {
		for (int i = 0; i < kLines; i++)
			buf[i].assign(kSize, 0.f);
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		fs = sr;
		static const float ms[kLines] = {31.3f, 37.9f, 43.1f, 47.7f, 53.9f, 61.1f, 67.3f, 73.9f};
		for (int i = 0; i < kLines; i++) {
			baseLen[i] = ms[i] * 0.001f * fs;
			lfo[i] = 0.13f * i;
		}
		dampCoeff = 1.f - std::exp(-2.f * kPi * std::min(7000.f, 0.4f * fs) / fs);
		lastT60 = -1.f;
	}

	void reset() {
		for (int i = 0; i < kLines; i++) {
			std::fill(buf[i].begin(), buf[i].end(), 0.f);
			damp[i] = 0.f;
		}
	}

	/** `t60` in seconds (ignored when frozen), `freeze`, `shimmer` 0..1 (depth
	of the moving taps). Input l, r; returns the wet signal only. */
	void process(float inL, float inR, float t60, bool freeze, float shimmer, float& wetL, float& wetR) {
		float out[kLines], sum = 0.f;
		float depthMs = 0.25f + 2.75f * clampf(shimmer, 0.f, 1.f);
		if (t60 != lastT60) {
			lastT60 = t60;
			for (int i = 0; i < kLines; i++)
				gain[i] = std::pow(10.f, -3.f * (baseLen[i] / fs) / std::max(0.05f, t60));
		}
		for (int i = 0; i < kLines; i++) {
			// The tap moves slowly (0.2 to 0.9 Hz) round its place.
			lfo[i] += (0.2f + 0.1f * i) / fs;
			lfo[i] -= std::floor(lfo[i]);
			float d = baseLen[i] + depthMs * 0.001f * fs * (0.5f + 0.5f * std::sin(2.f * kPi * lfo[i]));
			float rp = (float) write - d;
			int i0 = (int) std::floor(rp);
			float fr = rp - i0;
			float a = buf[i][i0 & (kSize - 1)], b = buf[i][(i0 + 1) & (kSize - 1)];
			float v = a + fr * (b - a);
			if (freeze)
				out[i] = v;
			else {
				damp[i] += dampCoeff * (v - damp[i]);
				out[i] = damp[i] * gain[i];
			}
			sum += out[i];
		}
		sum *= 2.f / kLines;
		float wl = 0.f, wr = 0.f;
		float inGain = freeze ? 0.f : 0.35f;
		for (int i = 0; i < kLines; i++) {
			float in = (i & 1) ? inR : inL;
			buf[i][write & (kSize - 1)] = finite(inGain * in + out[i] - sum);
			if (i & 1)
				wr += out[i];
			else
				wl += out[i];
		}
		write = (write + 1) & (kSize - 1);
		wetL = 0.5f * wl;
		wetR = 0.5f * wr;
	}
};

struct Delay {
	std::vector<float> buf[2];
	int size = 1;
	int write = 0;
	float fs = 48000.f;
	float lp[2] = {};
	Slew time;

	void setSampleRate(float sr) {
		fs = sr;
		size = 1;
		while (size < (int) (1.15f * fs) + 8)
			size <<= 1;
		for (int c = 0; c < 2; c++)
			buf[c].assign(size, 0.f);
		write = 0;
		time.primed = false;
	}

	void reset() {
		for (int c = 0; c < 2; c++)
			std::fill(buf[c].begin(), buf[c].end(), 0.f);
		lp[0] = lp[1] = 0.f;
	}

	/** Returns the echoes only. The time glides (50 ms) so that a moving CV
	bends the echoes instead of clicking. */
	void process(float inL, float inR, float seconds, float feedback, float cutoffHz, float& wetL, float& wetR) {
		if (buf[0].empty())
			setSampleRate(fs);
		float d = time.run(clampf(seconds * fs, 2.f, (float) size - 4.f), onePoleCoeff(0.05f, fs));
		float a = 1.f - std::exp(-2.f * kPi * std::min(cutoffHz, 0.45f * fs) / fs);
		float in[2] = {inL, inR}, out[2];
		for (int c = 0; c < 2; c++) {
			float rp = (float) write - d;
			int i0 = (int) std::floor(rp);
			float fr = rp - i0;
			float x0 = buf[c][i0 & (size - 1)], x1 = buf[c][(i0 + 1) & (size - 1)];
			float v = x0 + fr * (x1 - x0);
			lp[c] += a * (v - lp[c]);
			out[c] = lp[c];
			buf[c][write] = finite(in[c] + feedback * lp[c]);
		}
		write = (write + 1) & (size - 1);
		wetL = out[0];
		wetR = out[1];
	}
};

}  // namespace arbhar
