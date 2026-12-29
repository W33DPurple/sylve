#pragma once
// A bass that is still there on a small speaker (lot 24). One GEN in six had less than 1 % of its
// power over 200 Hz: nothing left on a phone or a laptop. This listens to what a new sound plays and
// says when it has to be a step brighter; the machine moves its own controls (RACINE: Cutoff, then
// Drive), a little at a time, over the first seconds. Pure C++17, nothing allocated.
//
//   small.start()                       a new sound
//   if (small.on && small.feed(volts))  one step brighter, now (kSteps at most)
#include <cmath>

namespace core {

struct SmallSpeaker {
	static constexpr float kWant = 0.025f;    // -16 dB of the whole power over 200 Hz
	static constexpr float kWindow = 0.3f;    // seconds of sound heard between two looks
	static constexpr int kSteps = 9, kLooks = 14;
	bool on = false;
	int step = 0, look = 0, good = 0;
	float sr = 0.f;
	float b0[2] = {}, b1[2] = {}, a1[2] = {}, a2[2] = {}, z1[2] = {}, z2[2] = {};  // a high-pass, 24 dB an octave
	double all = 0.0, high = 0.0;
	float env = 0.f, envA = 0.f;
	long heard = 0;
	void setRate(float rate) {
		if (rate == sr || rate <= 0.f)
			return;
		sr = rate;
		envA = 1.f - std::exp(-1.f / (0.02f * rate));
		const float w = 2.f * 3.14159265f * 215.f / rate, c = std::cos(w), s = std::sin(w);
		static constexpr float kQ[2] = {0.541196f, 1.306563f};
		for (int k = 0; k < 2; k++) {
			const float al = s / (2.f * kQ[k]), a0 = 1.f + al;
			b0[k] = 0.5f * (1.f + c) / a0;
			b1[k] = -(1.f + c) / a0;
			a1[k] = -2.f * c / a0;
			a2[k] = (1.f - al) / a0;
			z1[k] = z2[k] = 0.f;
		}
	}
	void start() {
		on = true;
		step = look = good = 0;
		clear();
	}
	void stop() { on = false; }
	void clear() {
		all = high = 0.0;
		heard = 0;
	}
	bool feed(float x) {
		float y = x;
		for (int k = 0; k < 2; k++) {
			const float v = b0[k] * y + z1[k];
			z1[k] = b1[k] * y - a1[k] * v + z2[k];
			z2[k] = b0[k] * y - a2[k] * v;
			y = v;
		}
		env += envA * (x * x - env);
		if (env < 0.01f)  // under 0.1 V: a rest, or nothing yet
			return false;
		all += static_cast<double>(x) * x;
		high += static_cast<double>(y) * y;
		if (++heard < static_cast<long>(kWindow * sr))
			return false;
		const bool lost = high < kWant * all;
		clear();
		if (++look >= kLooks || (!lost && ++good >= 4)) {
			on = false;
			return false;
		}
		if (!lost)
			return false;
		good = 0;
		if (++step >= kSteps)
			on = false;
		return true;
	}
};

}  // namespace core
