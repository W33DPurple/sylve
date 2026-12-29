#pragma once
// CLAIRIÈRE — (lot22) the channel's EQ boosts and its FILTER, continuous.
//
// They were the API 550B (five steps of boost) and the 9067B (ten steps of cut-off each way):
// stepped units, right for a studio and wrong under a hand that sweeps. Measured on a slow turn
// of the encoder: jumps of 2.8 to 6.3 dB (EQ) and 5.4 to 8.7 dB (FILTER), and nothing at all
// between two steps. The two units stay as they are in ÉCORCE and among the inserts; here the
// same corners, moved without a step, and no oversampling: no latency (it was 63 and 38 samples).
//
//   EQ      LO a shelf at 100 Hz, MID a bell at 1 kHz (narrower as it goes up, as the 550B's),
//           HI a shelf at 10 kHz, 0 .. +12 dB straight along the travel. At 0 dB a band is the
//           input itself, to the bit: nothing to fade in.
//   FILTER  18 dB an octave, flat to its corner (Butterworth), as the 9067B; left LP, right HP;
//           the corners of the unit every tenth of the travel, a straight line in octaves between
//           two. It opens from 20 kHz (LP) and 25 Hz (HP): it comes in without being heard.
//
// The state variable filter in its trapezoidal form (A. Simper, "Linear Trap Optimised SVF",
// Cytomic, 2013): its corner can move at every sample. The knob glides along two poles of 6 ms,
// the coefficients follow it every 4 samples, only while it moves. Pure C++17, nothing allocated.
#include <cmath>

namespace clairiere {
namespace sweep {

constexpr int kEvery = 4;            // samples between two coefficients while a knob moves
constexpr float kGlideSeconds = 0.006f;
constexpr float kBoostDb = 12.f;     // the top of a boost
constexpr float kBandHz[3] = {100.f, 1000.f, 10000.f};

/// The boost of an EQ knob right of its middle, dB.
inline float boostDb(float v) { return v > 0.f ? kBoostDb * (v > 1.f ? 1.f : v) : 0.f; }

// The corners at 0, 0.1 .. 1 of the travel (the 9067B's switches from 0.1 on).
constexpr float kLpHz[11] = {20000.f, 10000.f, 8000.f, 6000.f, 5000.f, 4000.f, 3000.f, 2000.f, 1000.f, 500.f, 250.f};
constexpr float kHpHz[11] = {25.f, 70.f, 100.f, 150.f, 250.f, 500.f, 1000.f, 2000.f, 3000.f, 5000.f, 7500.f};
/// The corner of a bipolar FILTER knob, Hz (< 0 = the low-pass's, > 0 = the high-pass's).
inline float filterHz(float v) {
	const float* t = v < 0.f ? kLpHz : kHpHz;
	float x = 10.f * std::fabs(v);
	x = x > 10.f ? 10.f : x;
	int i = static_cast<int>(x);
	i = i > 9 ? 9 : i;
	return t[i] * std::pow(t[i + 1] / t[i], x - static_cast<float>(i));
}

struct Coefs {
	float a1 = 1.f, a2 = 0.f, a3 = 0.f, m0 = 1.f, m1 = 0.f, m2 = 0.f;
	void set(float g, float k) {
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
};
struct State {
	float s1 = 0.f, s2 = 0.f;
	float process(const Coefs& c, float x) {
		const float v3 = x - s2;
		const float v1 = c.a1 * s1 + c.a2 * v3;
		const float v2 = s2 + c.a2 * s1 + c.a3 * v3;
		s1 = 2.f * v1 - s1;
		s2 = 2.f * v2 - s2;
		return c.m0 * x + c.m1 * v1 + c.m2 * v2;
	}
	void reset() { s1 = s2 = 0.f; }
};
/// tan(pi f / sr), the corner kept under the top of the sample rate.
inline float warp(float hz, float sr) {
	const float top = 0.46f * sr;
	return std::tan(3.14159265f * (hz > top ? top : hz) / sr);
}

/// A knob that glides (two poles: no corner at the start); step() says when the coefficients follow.
struct Glide {
	float now = 0.f, first = 0.f, k = 0.02f;
	void set(float sr) { k = 1.f - std::exp(-static_cast<float>(kEvery) / (kGlideSeconds * sr)); }
	bool step(float want) {
		if (now == want && first == want)
			return false;
		first += k * (want - first);
		now += k * (first - now);
		if (std::fabs(want - now) < 1e-4f && std::fabs(want - first) < 1e-4f)
			now = first = want;
		return true;
	}
	void rest() { now = first = 0.f; }
};

/// The boosts of the three bands, stereo.
struct Boost {
	Coefs c[3];
	State s[3][2];
	Glide db[3];  // in dB / 12: the travel of the knob
	float g[3] = {}, sr = 48000.f;
	int tick = 0;
	bool on = false;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		for (int b = 0; b < 3; b++) {
			g[b] = warp(kBandHz[b], sr);
			db[b].set(sr);
			db[b].rest();
			s[b][0].reset();
			s[b][1].reset();
		}
		on = false;
	}
	void design(int b) {
		const float d = boostDb(db[b].now);
		Coefs& x = c[b];
		const float A = std::pow(10.f, d / 40.f);
		if (b == 0) {
			x.set(g[0] / std::sqrt(A), 1.4142f);
			x.m0 = 1.f;
			x.m1 = 1.4142f * (A - 1.f);
			x.m2 = A * A - 1.f;
		}
		else if (b == 1) {
			const float k = 1.f / ((0.55f + 0.055f * d) * A);
			x.set(g[1], k);
			x.m0 = 1.f;
			x.m1 = k * (A * A - 1.f);
			x.m2 = 0.f;
		}
		else {
			x.set(g[2] * std::sqrt(A), 1.4142f);
			x.m0 = A * A;
			x.m1 = 1.4142f * (1.f - A) * A;
			x.m2 = 1.f - A * A;
		}
	}
	/// `want`: each band's boost, 0..1 of its travel. False: nothing ran, the sample is untouched.
	bool process(const float* want, float& l, float& r) {
		const bool ask = want[0] > 0.f || want[1] > 0.f || want[2] > 0.f;
		if (!on) {
			if (!ask)
				return false;
			on = true;
			tick = 0;
			for (int b = 0; b < 3; b++) {
				s[b][0].reset();
				s[b][1].reset();
				design(b);
			}
		}
		if (tick-- <= 0) {
			tick = kEvery - 1;
			bool still = true;
			for (int b = 0; b < 3; b++) {
				if (db[b].step(want[b]))
					design(b);
				still = still && db[b].now == 0.f;
			}
			if (still && !ask) {  // flat again: the input itself, to the bit
				on = false;
				return false;
			}
		}
		for (int b = 0; b < 3; b++)
			if (db[b].now > 0.f) {
				l = s[b][0].process(c[b], l);
				r = s[b][1].process(c[b], r);
			}
			else {
				s[b][0].reset();
				s[b][1].reset();
			}
		return true;
	}
};

/// One side of FILTER (a low-pass or a high-pass), stereo: a pole and a pair at Q = 1.
struct Side {
	bool high = false, on = false;
	Glide at;  // 0..1 of its half of the travel
	Coefs c;
	State s[2];
	float p = 0.f, z[2] = {}, wet = 0.f, wetStep = 0.002f, sr = 48000.f;
	int tick = 0;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		at.set(sr);
		wetStep = 1.f / (0.01f * sr);
		at.rest();
		wet = 0.f;
		on = false;
	}
	void design() {
		const float g = warp(filterHz(high ? at.now : -at.now), sr);
		p = g / (1.f + g);
		c.set(g, 1.f);
		c.m0 = high ? 1.f : 0.f;
		c.m1 = high ? -1.f : 0.f;
		c.m2 = high ? -1.f : 1.f;
	}
	bool process(float want, float& l, float& r) {
		if (!on) {
			if (!(want > 0.f))
				return false;
			on = true;
			tick = 0;
			for (int i = 0; i < 2; i++) {
				s[i].reset();
				z[i] = 0.f;
			}
			design();
		}
		if (tick-- <= 0) {
			tick = kEvery - 1;
			if (at.step(want))
				design();
		}
		// Wide open, the filter leaves (and enters) by a fade of 10 ms.
		const bool stay = want > 0.f || at.now > 0.f;
		wet = stay ? (wet + wetStep > 1.f ? 1.f : wet + wetStep) : wet - wetStep;
		if (wet <= 0.f) {
			wet = 0.f;
			on = false;
			return false;
		}
		float* io[2] = {&l, &r};
		for (int i = 0; i < 2; i++) {
			const float x = *io[i];
			const float v = (x - z[i]) * p, lp = v + z[i];
			z[i] = lp + v;
			const float y = s[i].process(c, high ? x - lp : lp);
			*io[i] = wet >= 1.f ? y : x + wet * (y - x);
		}
		return true;
	}
};

struct Filter {
	Side lp, hp;
	Filter() { hp.high = true; }
	void setSampleRate(float sr) {
		lp.setSampleRate(sr);
		hp.setSampleRate(sr);
	}
	bool on() const { return lp.on || hp.on; }
	void process(float v, float& l, float& r) {
		if (v < 0.f || lp.on)
			lp.process(v < 0.f ? (v < -1.f ? 1.f : -v) : 0.f, l, r);
		if (v > 0.f || hp.on)
			hp.process(v > 0.f ? (v > 1.f ? 1.f : v) : 0.f, l, r);
	}
};

}  // namespace sweep
}  // namespace clairiere
