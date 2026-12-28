#pragma once
// ÉPINE (lot 16): the machine's other spaces. The one of before (ORIG, Space in Sounds.hpp) is
// four lines: on a click or a zap each echo is heard apart, a small metal box. These are eight
// lines crossed all into all (a Hadamard matrix), behind four all-passes a side that make a
// cloud of each hit, four of the lines breathing so that no note of the tail stays (J.-M. Jot's
// network; M. Schroeder's all-passes). Written here; no other code taken.
//
//   ROOM   small, short, close       PLATE  bright and dense at once, no walls
//   HALL   wide, 18 ms away          CAVE   far, dark, very long
//   BLOOM  it opens after the hit
//
// Pure C++17, sized by setSampleRate(), nothing allocated after. SIZE, DECAY, DAMP, WIDTH: the
// four of ORIG.
#include "PadFx.hpp"

#include <cmath>

namespace epine {

struct Halls {
	static constexpr int kLines = 8, kDiff = 4, kKinds = 5;
	struct Kind {
		float ms[kLines];
		float ap[kDiff];           // ms, the left's; the right's a little longer
		float diff;                // the all-passes' gain
		float pre;                 // ms
		float t60lo, t60hi;        // seconds, DECAY 0 .. 1
		float brightHi, brightLo;  // Hz, DAMP 0 .. 1
		float lowCut;              // Hz
		float breath;              // ms
		float early;               // the first walls, before the lines answer
		float level;               // the five as loud under a noise that is held
	};
	static const Kind& kindOf(int k) {
		static const Kind t[kKinds] = {
			{{11.3f, 13.1f, 15.7f, 17.9f, 20.3f, 22.9f, 25.7f, 28.1f}, {1.9f, 2.9f, 4.3f, 6.1f}, 0.6f, 2.f, 0.15f, 1.6f, 14000.f, 2200.f, 90.f, 0.10f, 0.f, 1.f},
			{{23.1f, 26.3f, 29.9f, 33.1f, 36.7f, 40.3f, 43.9f, 47.3f}, {2.7f, 4.1f, 6.7f, 9.7f}, 0.7f, 0.f, 0.4f, 5.f, 17000.f, 3000.f, 140.f, 0.22f, 0.f, 0.78f},
			{{41.3f, 47.9f, 55.1f, 61.7f, 69.1f, 77.3f, 86.9f, 96.7f}, {4.7f, 7.3f, 11.9f, 17.3f}, 0.65f, 18.f, 0.8f, 9.f, 11000.f, 1800.f, 70.f, 0.35f, 0.3f, 0.78f},
			{{61.1f, 71.9f, 83.3f, 95.3f, 107.9f, 121.3f, 134.9f, 148.7f}, {8.3f, 13.9f, 21.1f, 30.7f}, 0.68f, 24.f, 2.f, 22.f, 5500.f, 700.f, 45.f, 0.6f, 0.2f, 1.f},
			{{53.3f, 60.7f, 71.3f, 80.9f, 91.7f, 103.1f, 115.3f, 127.1f}, {29.3f, 41.9f, 57.7f, 79.1f}, 0.74f, 0.f, 1.5f, 16.f, 12000.f, 1500.f, 110.f, 0.55f, 0.f, 0.92f},
		};
		return t[k < 0 ? 0 : (k >= kKinds ? kKinds - 1 : k)];
	}

	float sr = 48000.f, dt = 1.f / 48000.f;
	PadFx::Ring line[kLines], ap[2][kDiff], pre[2];
	float lp[kLines] = {}, hp[kLines] = {}, gain[kLines] = {}, len[kLines] = {};
	float gainTo[kLines] = {}, lenTo[kLines] = {}, gainStep[kLines] = {}, lenStep[kLines] = {};  // slid from a look at the settings to the next
	bool slides = false;
	float turn = 0.f;
	float sizeNow = 0.f, dampA = 1.f, cutA = 0.f;
	float for_[4] = {-1.f, -1.f, -1.f, -1.f};  // what gain, len, dampA were worked out for
	int kind = 0, tick = 0;
	float sway[4] = {}, swayStep[4] = {};

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		dt = 1.f / sr;
		for (PadFx::Ring& l : line)
			l.make(static_cast<int>(0.2265f * sr));  // CAVE's longest at SIZE 1, and its breath
		for (auto& side : ap)
			for (PadFx::Ring& a : side)
				a.make(static_cast<int>(0.084f * sr));
		for (PadFx::Ring& p : pre)
			p.make(static_cast<int>(0.042f * sr));
		rest();
	}
	void rest() {
		for (PadFx::Ring& l : line)
			l.rest();
		for (auto& side : ap)
			for (PadFx::Ring& a : side)
				a.rest();
		for (PadFx::Ring& p : pre)
			p.rest();
		for (int i = 0; i < kLines; i++)
			lp[i] = hp[i] = 0.f;
		for_[0] = -1.f;
		sizeNow = 0.f;
		tick = 0;
	}
	/// `k` 0..4 (ROOM..BLOOM); the settings 0..1.
	void process(int k, float inL, float inR, float size, float decay, float damp, float& outL, float& outR) {
		const Kind& K = kindOf(k);
		kind = k;
		if (--tick <= 0) {  // every 16 samples: the breath, the settings
			tick = 16;
			const bool first = sizeNow <= 0.f;
			const float to = 0.6f + 0.9f * fx01(size);
			sizeNow = sizeNow <= 0.f || std::fabs(to - sizeNow) < 1e-5f ? to : sizeNow + (to - sizeNow) * 0.008f;
			if (for_[0] != static_cast<float>(k) || for_[1] != sizeNow || for_[2] != decay || for_[3] != damp) {
				for_[0] = static_cast<float>(k), for_[1] = sizeNow, for_[2] = decay, for_[3] = damp;
				const float t60 = K.t60lo * std::pow(K.t60hi / K.t60lo, fx01(decay));
				for (int i = 0; i < kLines; i++) {
					const float whole = K.ms[i] * 0.001f * sr * sizeNow;
					lenTo[i] = i & 1 || sizeNow != to ? whole : std::floor(whole);  // at rest, those that do not breathe read a sample as it is
					gainTo[i] = std::pow(10.f, -3.f * whole * dt / t60);
				}
				dampA = 1.f - std::exp(-6.2831853f * std::fmin(K.brightHi * std::pow(K.brightLo / K.brightHi, fx01(damp)), 0.45f * sr) * dt);
				cutA = 1.f - std::exp(-6.2831853f * K.lowCut * dt);
			}
			slides = false;
			for (int i = 0; i < kLines; i++) {
				if (first)
					len[i] = lenTo[i], gain[i] = gainTo[i];
				lenStep[i] = (lenTo[i] - len[i]) / 16.f, gainStep[i] = (gainTo[i] - gain[i]) / 16.f;
				slides = slides || lenStep[i] != 0.f || gainStep[i] != 0.f;
			}
			turn += 16.f * dt * 0.31f;
			turn -= std::floor(turn);
			static constexpr float kRate[4] = {1.f, 2.f, 1.f, 3.f}, kAt[4] = {0.f, 0.37f, 0.61f, 0.13f};
			for (int i = 0; i < 4; i++) {
				const float v = K.breath * 0.001f * sr * std::sin(6.2831853f * (kRate[i] * turn + kAt[i]));
				swayStep[i] = (v - sway[i]) / 16.f;
			}
		}
		float x[2] = {inL, inR};
		for (int c = 0; c < 2; c++) {
			const int d = static_cast<int>(K.pre * 0.001f * sr);
			pre[c].push(x[c]);
			if (d > 0)
				x[c] = pre[c].at(d);
			for (int i = 0; i < kDiff; i++) {
				PadFx::Ring& a = ap[c][i];
				const float o = a.at(static_cast<int>(K.ap[i] * (c ? 1.053f : 1.f) * 0.001f * sr) + 1);
				const float v = x[c] - K.diff * o;
				a.push(v);
				x[c] = o + K.diff * v;
			}
		}
		if (slides) {
			const bool there = tick == 1;  // the last of the sixteen: exactly
			for (int i = 0; i < kLines; i++) {
				len[i] = there ? lenTo[i] : len[i] + lenStep[i];
				gain[i] = there ? gainTo[i] : gain[i] + gainStep[i];
			}
		}
		float v[kLines];
		for (int i = 0; i < kLines; i++) {
			float o;
			if (i & 1) {  // four breathe
				const int b = i >> 1;
				sway[b] += swayStep[b];
				o = smooth(line[i], len[i] + sway[b]);
			}
			else
				o = slides ? smooth(line[i], len[i]) : line[i].at(static_cast<int>(len[i]));
			lp[i] += (o - lp[i]) * dampA;
			hp[i] += (lp[i] - hp[i]) * cutA;
			v[i] = (lp[i] - hp[i]) * gain[i];
		}
		outL = K.level * (0.5f * (v[0] - v[2] + v[4] - v[6] + v[1] - v[5]) + K.early * x[0]);
		outR = K.level * (0.5f * (v[1] - v[3] + v[5] - v[7] + v[0] - v[4]) + K.early * x[1]);
		for (int half = 1; half < kLines; half <<= 1)  // the Hadamard matrix, in three passes
			for (int i = 0; i < kLines; i += half << 1)
				for (int j = i; j < i + half; j++) {
					const float a = v[j], b = v[j + half];
					v[j] = a + b;
					v[j + half] = a - b;
				}
		for (int i = 0; i < kLines; i++)
			line[i].push(0.35355339f * v[i] + (i & 1 ? x[1] : x[0]) * (i & 2 ? -0.5f : 0.5f));
	}
	/// Four points: the highs of a line that breathes stay.
	static float smooth(const PadFx::Ring& r, float d) {
		const int i = static_cast<int>(d);
		const float t = d - static_cast<float>(i);
		const float y0 = r.at(i - 1), y1 = r.at(i), y2 = r.at(i + 1), y3 = r.at(i + 2);
		const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
		return ((c3 * t + c2) * t + c1) * t + y1;
	}
};

}  // namespace epine
