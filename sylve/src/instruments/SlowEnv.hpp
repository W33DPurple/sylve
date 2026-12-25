#pragma once
// Slow Acid: the envelope. Pure C++17, no Rack dependency
// (tests/test_slowacid.cpp).
//
// What a TB-303 lacks for slow lines: its filter envelope only falls, in two
// seconds at most. This one RISES for as long as the note lasts (10 ms to
// 30 s), stays up, and falls when the gate does. A note that comes before it
// is back down (a tie, a slide, a note after a short rest) goes on from where
// the envelope is: a tied phrase opens in one move, and with a long fall a
// line of short notes opens a little more at each of them. CLOSE turns it
// over: open at rest, closing while the note lasts, a decay as long as wanted.
#include <cmath>

namespace slowacid {

constexpr float kTimeMin = 0.01f, kTimeMax = 30.f;  // seconds, RISE and FALL
constexpr float kVcaAttack = 0.004f;                 // seconds: the VCA opens without a click

/// A time knob (0 to 1) in seconds.
inline float seconds(float knob) {
	knob = knob < 0.f ? 0.f : (knob > 1.f ? 1.f : knob);
	return kTimeMin * std::pow(kTimeMax / kTimeMin, knob);
}

struct Settings {
	float rise = 2.f;     // seconds from closed to open, while the gate is up
	float fall = 1.f;     // seconds from open to closed, once it is down
	float shape = 0.f;    // -1 = quick then slow, 0 = a straight line, +1 = slow then quick
	bool closes = false;  // CLOSE: the envelope upside down
};

struct Envelope {
	float phase = 0.f;  // 0..1, a straight line in time
	float vca = 0.f;    // 0..1: up with the gate, down in the fall time
	float out = 0.f;    // 0..1, after the shape and the direction

	void reset() { phase = vca = out = 0.f; }

	/// The curve of SHAPE: 0 and 1 stay where they are.
	static float curve(float x, float shape) {
		if (x <= 0.f)
			return 0.f;
		if (x >= 1.f)
			return 1.f;
		if (shape == 0.f)
			return x;
		return std::pow(x, shape > 0.f ? 1.f + 3.f * shape : 1.f / (1.f - 3.f * shape));
	}

	/// One sample. Returns `out`.
	float process(bool gate, const Settings& s, float dt) {
		float rise = s.rise < kTimeMin ? kTimeMin : s.rise;
		float fall = s.fall < kTimeMin ? kTimeMin : s.fall;
		if (gate) {
			phase += dt / rise;
			vca += dt / kVcaAttack;
		}
		else {
			phase -= dt / fall;
			vca -= dt / fall;
		}
		phase = phase < 0.f ? 0.f : (phase > 1.f ? 1.f : phase);
		vca = vca < 0.f ? 0.f : (vca > 1.f ? 1.f : vca);
		float shaped = curve(phase, s.shape);
		out = s.closes ? 1.f - shaped : shaped;
		return out;
	}

	/// The VCA of the machine when the adapter has it (VCA on SLOW): the note
	/// holds while the gate is up and dies away in the fall time, the end of the
	/// fade rounded.
	float vcaOut() const { return vca * vca; }
};

}  // namespace slowacid
