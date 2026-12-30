#pragma once
// (2026-11-05, son) The echo and the reverb of FORÊT and CANOPÉE with their
// settings reachable. Both machines used the TR-1000 replica's master section
// (tr1000/Master.hpp, r1000::Delay and r1000::Reverb; FORÊT's copy in
// foret/lib/Master.hpp), whose damping is fixed in the code: a low-pass at
// 6 kHz in the echo's loop, at 5 kHz in each line of the reverb, no pre-delay.
// The replica's files stay as they are (machines-check): these are the same
// lines of code, written again here with the settings as arguments.
//
// At their rest (EchoDetail{}, ReverbDetail{}) they give exactly, sample for
// sample, what the replica's Delay and Reverb give (tests/test_son_fx_space.cpp):
// an old patch sounds as before.
//
//   EchoDetail   hiCutHz   the low-pass in the loop (6 kHz: as before), 1-16 kHz
//                loCutHz   a high-pass in the loop (0 = none: as before), up to 1 kHz:
//                          the lows no longer pile up at a high feedback
//                pingPong  0 = each side feeds itself (as before), 1 = the sound
//                          enters on the left, which feeds the right and back
//   ReverbDetail preMs     the time before the reverb (0 = none: as before), up to 250 ms
//                dampHz    the low-pass of each line (5 kHz: as before), 1-16 kHz:
//                          a dark or a bright tail
// Nothing allocates after the constructor (the pre-delay line is sized for 250 ms
// at 192 kHz once).
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace spacefx {

constexpr float kPi = 3.14159265358979f;

struct EchoDetail {
	float hiCutHz = 6000.f;
	float loCutHz = 0.f;
	float pingPong = 0.f;
};
struct ReverbDetail {
	float preMs = 0.f;
	float dampHz = 5000.f;
};
constexpr float kPreMaxMs = 250.f;

// The knobs of the detail pages (0..1) and what they mean, shared so that both
// machines show the same names and the same laws.
/// HiCut: 1 kHz .. 16 kHz, exponential; 6 kHz at kHiCutRest.
inline float hiCutHz(float k) { return 1000.f * std::pow(16.f, std::min(1.f, std::max(0.f, k))); }
constexpr float kHiCutRest = 0.646241f;  // log16(6)
/// LoCut: 0 (off) at 0, then 20 Hz .. 1 kHz.
inline float loCutHz(float k) { return k <= 0.005f ? 0.f : 20.f * std::pow(50.f, std::min(1.f, std::max(0.f, k))); }
/// Damp: 1 kHz .. 16 kHz; 5 kHz at kDampRest.
inline float dampHz(float k) { return hiCutHz(k); }
constexpr float kDampRest = 0.580482f;  // log16(5)
/// Pre-delay: 0 .. 250 ms, squared (fine at the bottom).
inline float preMs(float k) { k = std::min(1.f, std::max(0.f, k)); return kPreMaxMs * k * k; }

/// r1000::Delay with its settings.
struct Delay {
	std::vector<float> left, right;
	int pos = 0;
	float lpL = 0.f, lpR = 0.f;
	float hpL = 0.f, hpR = 0.f;
	float smoothed = 0.f;
	int span = 0;  // optional shorter ring for legacy delay times

	/** Allocates: call from the constructor, not from the audio thread. */
	void allocate(int maxSamples) {
		left.assign(maxSamples, 0.f);
		right.assign(maxSamples, 0.f);
	}

	void clear() {
		std::fill(left.begin(), left.end(), 0.f);
		std::fill(right.begin(), right.end(), 0.f);
		lpL = lpR = 0.f;
		hpL = hpR = 0.f;
	}

	void step(float inL, float inR, float seconds, float feedback, float sampleRate, float& outL, float& outR, const EchoDetail& d = EchoDetail()) {
		int size = span ? span : (int) left.size();
		float target = std::min(seconds * sampleRate, size - 2.f);
		if (smoothed == 0.f)
			smoothed = target;
		// A slow glide when the time knob moves, as a tape delay would.
		smoothed += (target - smoothed) * std::min(1.f, 4.f / sampleRate);

		float read = pos - smoothed;
		if (read < 0.f)
			read += size;
		if (read >= size)  // (fusion 6) a read just under 0 wraps to size in float: past the end (a stray read)
			read -= size;
		int i = (int) read;
		float frac = read - i;
		int j = i + 1 < size ? i + 1 : 0;
		outL = left[i] + (left[j] - left[i]) * frac;
		outR = right[i] + (right[j] - right[i]) * frac;

		float damp = std::min(1.f, 2.f * kPi * d.hiCutHz / sampleRate);
		lpL += (outL - lpL) * damp;
		lpR += (outR - lpR) * damp;
		float backL = lpL, backR = lpR;
		if (d.loCutHz > 0.f) {
			float a = 1.f - std::exp(-2.f * kPi * d.loCutHz / sampleRate);
			hpL += (backL - hpL) * a;
			hpR += (backR - hpR) * a;
			backL -= hpL;
			backR -= hpR;
		}
		if (d.pingPong > 0.f) {
			float p = std::min(1.f, d.pingPong);
			float xl = backL + (backR - backL) * p, xr = backR + (backL - backR) * p;
			backL = xl;
			backR = xr;
			// (30/12) The sound comes in on the left alone, as in the echo of Core (SharedFx.hpp): two
			// equal sides that only cross stay equal, and a centred sound never moved.
			const float mono = 0.5f * (inL + inR);
			inL += (mono - inL) * p;
			inR -= inR * p;
		}
		left[pos] = inL + feedback * backL;
		right[pos] = inR + feedback * backR;
		pos = pos + 1 < size ? pos + 1 : 0;
	}
};

/** r1000::Reverb with its settings: feedback delay network of eight lines
(Householder mixing), with a low-pass in each line so the top decays faster
than the bottom; a pre-delay before it. */
struct Reverb {
	static constexpr int kLines = 8;
	static constexpr int kMax = 1 << 15;
	std::array<std::array<float, kMax>, kLines> buf{};
	std::array<int, kLines> length{};
	std::array<float, kLines> damp{};
	std::array<float, kLines> gain{};
	float gainT60 = 0.f, gainRate = 0.f;
	int pos = 0;
	std::vector<float> pre;
	int prePos = 0;

	Reverb() { pre.assign(static_cast<size_t>(kPreMaxMs * 0.001f * 192000.f) + 8, 0.f); }

	void setSampleRate(float sampleRate) {
		static const float ms[kLines] = {29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 73.3f};
		for (int i = 0; i < kLines; i++)
			length[i] = std::max(8, std::min(kMax - 1, (int) (ms[i] * 0.001f * sampleRate)));
	}

	void clear() {
		for (auto& b : buf)
			b.fill(0.f);
		damp.fill(0.f);
		std::fill(pre.begin(), pre.end(), 0.f);
	}

	void step(float in, float t60, float sampleRate, float& outL, float& outR, const ReverbDetail& d = ReverbDetail()) {
		if (d.preMs > 0.f) {
			int n = (int) pre.size();
			int delay = std::min(n - 1, std::max(1, (int) std::lround(std::min(d.preMs, kPreMaxMs) * 0.001f * sampleRate)));
			pre[prePos] = in;
			int rd = prePos - delay;
			if (rd < 0)
				rd += n;
			in = pre[rd];
			prePos = prePos + 1 < n ? prePos + 1 : 0;
		}
		const int mask = kMax - 1;
		float v[kLines];
		float sum = 0.f;
		float dampCoef = std::min(1.f, 2.f * kPi * d.dampHz / sampleRate);
		if (t60 != gainT60 || sampleRate != gainRate) {
			// Each line loses what its own length calls for to reach -60 dB at t60.
			for (int i = 0; i < kLines; i++)
				gain[i] = std::pow(10.f, -3.f * length[i] / (t60 * sampleRate));
			gainT60 = t60;
			gainRate = sampleRate;
		}
		for (int i = 0; i < kLines; i++) {
			float y = buf[i][(pos - length[i]) & mask];
			damp[i] += (y - damp[i]) * dampCoef;
			v[i] = damp[i] * gain[i];
			sum += v[i];
		}
		outL = v[0] + v[2] + v[4] + v[6];
		outR = v[1] + v[3] + v[5] + v[7];
		float mix = sum * (2.f / kLines);
		for (int i = 0; i < kLines; i++)
			buf[i][pos & mask] = in + v[i] - mix;
		pos = (pos + 1) & mask;
	}
};

}  // namespace spacefx
