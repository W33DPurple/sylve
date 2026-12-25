#pragma once
// (2026-11-18, lot SONS4, agent effets) WIDTH: the stereo image of one
// element (what ECORCE does on the master, here on a track).
//   WIDTH   mid / side: 0 % = mono, 100 % = as it is, 200 % = twice the side;
//   HAAS    one side late, 0 .. 30 ms (the precedence effect: wide, but not
//           mono-safe: the display says it in the doc);
//   SIDE    which side HAAS delays (L, R);
//   MONO <  the side high-passed (Linkwitz-Riley, 24 dB an octave) under 60
//           .. 300 Hz: the bass in the middle (OFF = untouched);
//   DECOR   a decorrelation: the mid through four short all-passes added to
//           the side (a mono sound opens up; the mono sum is unchanged).
// A mono source (preMono) is widened by DECOR and HAAS only: WIDTH has no
// side to work on. The output stays under 12 V (knee).
#include "Kit4.hpp"

#include <vector>

namespace sons4 {

enum WidthKnob { WD_WIDTH, WD_HAAS, WD_SIDE, WD_MONO, WD_DECOR, kWidthKnobs };
constexpr const char* kLabelsSideLR[2] = {"L", "R"};
constexpr int kWidthMonos = 7;
constexpr const char* kLabelsWidthMono[kWidthMonos] = {"OFF", "60 HZ", "90 HZ", "120 HZ", "150 HZ", "200 HZ", "300 HZ"};
constexpr float kWidthMonoHz[kWidthMonos] = {0.f, 60.f, 90.f, 120.f, 150.f, 200.f, 300.f};

struct Width {
	float sr = 48000.f;
	std::vector<float> haas;
	int size = 0, w = 0;
	struct Ap {
		std::vector<float> buf;
		int n = 1, i = 0;
		float g = 0.5f;
		void alloc(int len) {
			n = std::max(1, len);
			buf.assign(static_cast<size_t>(n), 0.f);
			i = 0;
		}
		void reset() {
			std::fill(buf.begin(), buf.end(), 0.f);
			i = 0;
		}
		float process(float x) {
			float d = buf[static_cast<size_t>(i)];
			float v = x + g * d;
			buf[static_cast<size_t>(i)] = v;
			i = i + 1 >= n ? 0 : i + 1;
			return d - g * v;
		}
	} ap[4];
	Lr4 sideHp;
	int monoFor = -1;
	float haasNow = 0.f, aHaas = 0.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		size = static_cast<int>(0.032f * sr) + 8;
		haas.assign(static_cast<size_t>(size), 0.f);
		const float ms[4] = {1.3f, 2.9f, 4.3f, 6.1f};
		for (int k = 0; k < 4; k++)
			ap[k].alloc(static_cast<int>(ms[k] * 0.001f * sr));
		aHaas = lag(0.05f, sr);
		monoFor = -1;
		reset();
	}
	void reset() {
		std::fill(haas.begin(), haas.end(), 0.f);
		w = 0;
		for (Ap& a : ap)
			a.reset();
		sideHp.reset();
		haasNow = 0.f;
	}
	void process(float& l, float& r, const float* q, bool mono) {
		float a = l, b = mono ? l : r;
		float mid = 0.5f * (a + b), side = 0.5f * (a - b);
		side *= 2.f * clamp01(q[WD_WIDTH]);
		float dec = clamp01(q[WD_DECOR]);
		if (dec > 0.f) {
			float x = mid;
			for (Ap& p : ap)
				x = p.process(x);
			side += 0.7f * dec * x;
		}
		else
			for (Ap& p : ap)
				p.process(mid);  // the line keeps the music: DECOR comes in without a gap
		int mo = pos(q[WD_MONO], kWidthMonos);
		if (mo != monoFor) {
			monoFor = mo;
			if (mo > 0)
				sideHp.set(Biquad::HP, kWidthMonoHz[mo], sr);
			sideHp.reset();
		}
		if (mo > 0)
			side = sideHp.process(side);
		a = mid + side;
		b = mid - side;
		// HAAS: one side late (the delay glides: no click when it moves).
		float want = 0.030f * sr * clamp01(q[WD_HAAS]);
		haasNow += aHaas * (want - haasNow);
		bool right = q[WD_SIDE] > 0.5f;
		float late = right ? b : a;
		haas[static_cast<size_t>(w)] = late;
		if (haasNow > 0.05f) {
			float p = static_cast<float>(w) - haasNow;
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
			late = haas[static_cast<size_t>(i)] + f * (haas[static_cast<size_t>(j)] - haas[static_cast<size_t>(i)]);
		}
		w = w + 1 >= size ? 0 : w + 1;
		if (right)
			b = late;
		else
			a = late;
		l = knee12(a);
		r = knee12(b);
	}
};

}  // namespace sons4
