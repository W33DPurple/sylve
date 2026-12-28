#pragma once
// ÉPINE (lot 16): DRIVE without what it folded back. The tanh of before, sample by sample, puts
// in a high note at 60 % what it cannot hold beside its harmonics (22 dB under them, measured:
// tests/moteurs/epine_sons.cpp alias). Here twice the samples (a half-band filter of 23 points)
// and between two of them the mean of the curve, not its ends (J. Parker, V. Zavalishin, E. Le
// Bivic, DAFx 2016). A pad made since has it (Sound::clean); one of before keeps its own.
// 11 samples late.
#include <cmath>

namespace epine {

struct CleanDrive {
	static constexpr int kTaps = 12;  // the points of the filter that are not 0, its middle apart
	float x[kTaps] = {}, a[kTaps] = {}, b[8] = {};
	float was = 0.f, area = 0.f, bend = 0.f;
	int w = 0, bw = 0;
	void reset() { *this = CleanDrive(); }
	/// The filter, and tanh with its integral (ln cosh) every 1/32: read by a cubic, right to 1e-7, a
	/// tenth of what exp and log cost. Built by setSampleRate, not on the audio thread.
	struct Tables {
		static constexpr int kPer = 32, kTo = 10;
		float h[kTaps], sum[kPer * kTo + 2], tan[kPer * kTo + 2];
		Tables() {
			double all = 0.0, v[kTaps];
			for (int i = 0; i < kTaps; i++) {
				const double t = 2 * i - 11, u = t / 12.0;
				v[i] = std::sin(1.5707963267948966 * t) / (3.141592653589793 * t) * (0.42 + 0.5 * std::cos(3.141592653589793 * u) + 0.08 * std::cos(6.283185307179586 * u));
				all += v[i];
			}
			for (int i = 0; i < kTaps; i++)
				h[i] = static_cast<float>(0.5 * v[i] / all);
			for (int i = 0; i < kPer * kTo + 2; i++) {
				const double x = static_cast<double>(i) / kPer;
				sum[i] = static_cast<float>(x + std::log1p(std::exp(-2.0 * x)) - 0.6931471805599453);
				tan[i] = static_cast<float>(std::tanh(x));
			}
		}
	};
	static const Tables& tables() {
		static const Tables t;
		return t;
	}
	/// The integral of tanh at `v`, and tanh there.
	static float integral(const Tables& t, float v, float& slope) {
		const float m = std::fabs(v), x = m * Tables::kPer;
		if (x >= static_cast<float>(Tables::kPer * Tables::kTo)) {
			slope = v < 0.f ? -1.f : 1.f;
			return m - 0.69314718f;
		}
		const int i = static_cast<int>(x);
		constexpr float step = 1.f / Tables::kPer;
		const float f = x - static_cast<float>(i), a = t.sum[i], b = t.sum[i + 1], da = step * t.tan[i], db = step * t.tan[i + 1];
		const float c2 = 3.f * (b - a) - 2.f * da - db, c3 = 2.f * (a - b) + da + db;
		slope = t.tan[i] + (t.tan[i + 1] - t.tan[i]) * f;
		if (v < 0.f)
			slope = -slope;
		return ((c3 * f + c2) * f + da) * f + a;
	}
	float curve(const Tables& t, float v) {
		float slope;
		const float d = v - was, now = integral(t, v, slope);
		const float y = std::fabs(d) > 0.02f ? (now - area) / d : 0.5f * (slope + bend);
		was = v;
		area = now;
		bend = slope;
		return y;
	}
	/// tanh(gain * in).
	float process(float in, float gain) {
		const Tables& t = tables();
		const float* h = t.h;
		x[w] = in;
		float up = 0.f;
		for (int i = 0, j = w; i < kTaps; i++, j = j ? j - 1 : kTaps - 1)
			up += h[i] * x[j];
		a[w] = curve(t, gain * 2.f * up);
		b[bw] = curve(t, gain * x[w >= 5 ? w - 5 : w - 5 + kTaps]);
		float y = 0.5f * b[(bw - 6) & 7];
		for (int i = 0, j = w; i < kTaps; i++, j = j ? j - 1 : kTaps - 1)
			y += h[i] * a[j];
		w = w + 1 < kTaps ? w + 1 : 0;
		bw = (bw + 1) & 7;
		return y;
	}
};

/// Two points a sample (half a sample before, then the sample) into one: what would fold is taken
/// off first. 11 samples late.
struct Halve {
	float a[CleanDrive::kTaps] = {}, b[8] = {};
	int w = 0, bw = 0;
	void reset() { *this = Halve(); }
	float next(float before, float now) {
		const float* h = CleanDrive::tables().h;
		a[w] = before;
		b[bw] = now;
		float y = 0.5f * b[(bw - 6) & 7];
		for (int i = 0, j = w; i < CleanDrive::kTaps; i++, j = j ? j - 1 : CleanDrive::kTaps - 1)
			y += h[i] * a[j];
		w = w + 1 < CleanDrive::kTaps ? w + 1 : 0;
		bw = (bw + 1) & 7;
		return y;
	}
};

}  // namespace epine
