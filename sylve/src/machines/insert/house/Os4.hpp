#pragma once
// (corr console, A4, 14/12) Four times the rate when the drive is high: the
// distortions of the inserts (AMP, MB DRIVE, CLIP, GTR AMP) run their curve at
// twice the rate, which is enough up to half their gain; over it what folds
// back above Nyquist comes up (-24 .. -38 dB at the top, finale_effets alias).
// Os4Switch says which path runs: the 2x path of before (to the bit) while the
// knob stays at half or under, the 4x path over it (on over 0.5, off under 0.45),
// and both for 10 ms at a change, crossfaded (the 4x path's state cleared as it
// comes in: no old sound). Nothing more runs at rest. Pure C++17.
#include "../../../core/Halfband.hpp"

namespace housefx {

struct Os4Switch {
	static constexpr float kOn = 0.5f, kOff = 0.45f;
	float x = 0.f, step = 1.f / 480.f;  // 0: the 2x path, 1: the 4x path
	bool hi = false;
	void setSampleRate(float sr) { step = 1.f / (0.01f * (sr > 1000.f ? sr : 48000.f)); }
	void reset() {
		x = hi ? 1.f : 0.f;
	}
	/// Once a sample, the knob (0..1). True when the path that was idle starts
	/// now (its state to clear: `startedHi` says which).
	bool update(float knob, bool& startedHi) {
		bool was2 = x <= 0.f, was4 = x >= 1.f;
		if (!hi && knob > kOn)
			hi = true;
		else if (hi && knob < kOff)
			hi = false;
		if (hi && x < 1.f)
			x = x + step >= 1.f ? 1.f : x + step;
		else if (!hi && x > 0.f)
			x = x - step <= 0.f ? 0.f : x - step;
		startedHi = hi;
		return (hi && was2 && x > 0.f) || (!hi && was4 && x < 1.f);
	}
	bool run2() const { return x < 1.f; }
	bool run4() const { return x > 0.f; }
	float mix(float a2, float a4) const { return x <= 0.f ? a2 : (x >= 1.f ? a4 : a2 + (a4 - a2) * x); }
};

/// Four times up and down (the house's half-bands: Hb8, then Hb4 for the
/// second octave). Each stage is ONE filter that sees every sample of its rate
/// in order (halfband::Oversampler's 4x gives the second octave's samples to two
/// filters in turn, each seeing every other pair: images come back at -45 dB,
/// measured; not used here).
struct Os4 {
	halfband::Up2<halfband::Hb8> up1;
	halfband::Up2<halfband::Hb4> up2;
	halfband::Down2<halfband::Hb4> down2;
	halfband::Down2<halfband::Hb8> down1;
	void reset() {
		up1.reset();
		up2.reset();
		down2.reset();
		down1.reset();
	}
	void up(float x, float* out4) {
		float a, b;
		up1.process(x, a, b);
		up2.process(a, out4[0], out4[1]);
		up2.process(b, out4[2], out4[3]);
	}
	float down(const float* in4) {
		float a = down2.process(in4[0], in4[1]);
		float b = down2.process(in4[2], in4[3]);
		return down1.process(a, b);
	}
};

}  // namespace housefx
