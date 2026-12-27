#pragma once
// (2026-12-25, moteurs 5) FM DAC: the four operators of the YM2612 (Mega Drive) and what the
// chip does after them. Its phase has 10 bits, a sample is made every 144 clocks (53 267 Hz)
// and held; the discrete chip's converter has 9 bits and a gap round zero (the "ladder
// effect"): a sound that dies falls into it and buzzes instead of fading.
//   ALGO    the eight algorithms, 1 to 8
//   INDEX   the depth of the operators that modulate
//   FEEDBK  operator 1 on itself
//   RATIO   the multiples of operators 1, 2 and 3; the fourth is the note
//   DECAY   how long the modulators last
//   SSG     their envelope goes round instead (SSG-EG), as fast as DECAY says
//   DAC     the converter: 14 bits, to the 9 bits and their gap at 0.6, and beyond
// Sources: ref/moteurs/fmdac/SOURCES.md. (est.): one depth and one decay for the three
// modulators, the list of ratios, the detune of 1 and 3 (a third of a hertz), what DAC does
// over 0.6 (the chip has no more).
#include "Common.hpp"

namespace puces {

struct FmDac {
	enum { ALGO, INDEX, FEED, RATIO, DECAY, SSG, DAC };
	static constexpr const char* kAlgos = "1|2|3|4|5|6|7|8";
	static constexpr int kSets = 12;
	static constexpr const char* kRatios = "1 1 1|2 1 1|1 2 1|3 1 2|4 1 1|5 1 3|1 3 7|7 1 2|8 1 4|3 2 3|14 1 1|9 2 5";
	static constexpr const char* kLoops = "OFF|DOWN|TRI|UP";
	static constexpr float kRate = 53267.f;
	struct Sine {
		float v[1024];
		Sine() {
			for (int i = 0; i < 1024; i++)  // 14 bits with the sign
				v[i] = std::floor(static_cast<float>(std::sin(6.283185307179586 * (i + 0.5) / 1024.0)) * 8191.f + 0.5f) / 8191.f;
		}
		static const Sine& get() {
			static const Sine s;
			return s;
		}
	};
	const float* sn = Sine::get().v;
	Edge e;
	Dc dc;
	float ph[4] = {}, inc[4] = {}, clock = 0.f, rate = 1.f;
	float index = 0.f, feed = 0.f, env = 1.f, envC = 0.9f, turn = 0.f, turnInc = 0.f, dac = 0.f, bits = 8192.f, gap = 0.f;
	float f1 = 0.f, f2 = 0.f, cur = 0.f, depth = 0.f;
	float decayOf = -1.f;  // the last Mod Dec worked out
	int algo = 0, loop = 0;
	bool fresh = true;

	void reset() {
		e.reset();
		dc.reset();
		for (float& p : ph)
			p = 0.f;
		clock = turn = f1 = f2 = cur = 0.f;
		env = 1.f;
		fresh = true;
	}
	void slow(const In& a) {
		static constexpr float kSet[kSets][3] = {{1, 1, 1}, {2, 1, 1}, {1, 2, 1}, {3, 1, 2}, {4, 1, 1}, {5, 1, 3}, {1, 3, 7}, {7, 1, 2}, {8, 1, 4}, {3, 2, 3}, {14, 1, 1}, {9, 2, 5}};
		algo = pos(a.q[ALGO], 7);
		loop = pos(a.q[SSG], 3);
		const float* r = kSet[pos(a.q[RATIO], kSets - 1)];
		const float hz = a.hz / kRate;
		inc[0] = clamp(hz * r[0] + 0.33f / kRate, 0.f, 0.5f);
		inc[1] = clamp(hz * r[1], 0.f, 0.5f);
		inc[2] = clamp(hz * r[2] - 0.33f / kRate, 0.f, 0.5f);
		inc[3] = clamp(hz, 0.f, 0.5f);
		rate = kRate / a.sr;
		const float x = clamp01(a.q[INDEX] + 0.6f * a.tone);
		// deep at the bottom, less at the top: what an operator's key scaling is used for
		const float keep = a.hz > 523.f ? std::sqrt(523.f / a.hz) : 1.f;
		index = 1.6f * x * x * keep;  // cycles
		feed = 0.32f * a.q[FEED] * a.q[FEED] * keep;
		if (a.q[DECAY] != decayOf) {
			decayOf = a.q[DECAY];
			const float secs = 0.004f * std::pow(1500.f, clamp01(a.q[DECAY]));
			envC = a.q[DECAY] > 0.995f ? 1.f : std::exp(-3.f / (secs * kRate));
			turnInc = 1.f / (secs * kRate);
		}
		dac = clamp01(a.q[DAC]);
		// 0: 14 bits. 0.6: the chip, 9 bits (256 a side) and 4 of them each side of zero. 1: 6 bits, a wider gap
		bits = dac < 0.6f ? exp2(13.f - 5.f * dac / 0.6f) : exp2(8.f - 3.f * (dac - 0.6f) / 0.4f);
		gap = dac < 0.6f ? 4.f / 256.f * dac / 0.6f : (4.f + 20.f * (dac - 0.6f) / 0.4f) / 256.f;
		dc.setSampleRate(a.sr);
	}
	float op(int i, float mod) const {
		const float p = ph[i] + mod;
		return sn[static_cast<int>((p - std::floor(p)) * 1024.f) & 1023];
	}
	void tick(float a) {
		float m = env;
		if (loop == 0)
			env = envC >= 1.f ? 1.f : env * envC;
		else {
			turn += turnInc;
			turn -= std::floor(turn);
			m = loop == 1 ? 1.f - turn : (loop == 3 ? turn : (turn < 0.5f ? 1.f - 2.f * turn : 2.f * turn - 1.f));
			m *= m;  // in dB on the chip
		}
		depth = fresh ? index * m : depth + 0.05f * (index * m - depth);
		fresh = false;
		const float d = depth;
		const float o1 = op(0, feed * (f1 + f2));
		f2 = f1;
		f1 = o1;
		float y;
		switch (algo) {
			case 0: y = op(3, d * op(2, d * op(1, d * o1))); break;
			case 1: y = op(3, d * op(2, 0.6f * d * (o1 + op(1, 0.f)))); break;
			case 2: y = op(3, 0.6f * d * (o1 + op(2, d * op(1, 0.f)))); break;
			case 3: y = op(3, 0.6f * d * (op(1, d * o1) + op(2, 0.f))); break;
			case 4: y = 0.6f * (op(1, d * o1) + op(3, d * op(2, 0.f))); break;
			case 5: y = 0.42f * (op(1, d * o1) + op(2, d * o1) + op(3, d * o1)); break;
			case 6: y = 0.42f * (op(1, d * o1) + op(2, 0.f) + op(3, 0.f)); break;
			default: y = 0.34f * (m * o1 + op(1, 0.f) + op(2, 0.f) + op(3, 0.f)); break;
		}
		for (int i = 0; i < 4; i++) {
			ph[i] += inc[i];
			ph[i] -= ph[i] >= 1.f ? 1.f : 0.f;
		}
		// the converter, with the level the note has now
		const float lv = a > 0.004f ? a : 0.004f;
		const float n = std::floor(y * lv * bits) / bits;
		cur = (n + (n >= 0.f ? gap : -gap)) / lv;
	}
	float next(float a) {
		clock += rate;
		while (clock >= 1.f) {
			clock -= 1.f;
			const float was = cur;
			tick(a);
			e.step(cur - was, clock / rate);
		}
		return dc.process(e.out(cur));
	}
};

}  // namespace puces
