#pragma once
// (2026-12-01) Push Core's CLOCK input: 1/16 pulses, and what they make of
// Core's position. Pure C++17, no Rack dependency (tests/test_core_clock.cpp);
// PushCore::processClock hands it the edges and the time.
//
// The first pulse, or the first after a silence of more than 2 s, starts the
// count again at bar 1: Core must then send a Reset (PushCore::restartClock),
// or the machines, still far ahead, wait in silence for the tick to come back
// to where they were (Core ran on by itself while the clock was away).

namespace core {

struct ExtClock {
	static constexpr double kLostSeconds = 2.0;
	bool on = false;
	double lastPulse = -10.0;
	double interval = 0.125;  // seconds per 16th, smoothed
	double boundary = 0.0;    // the beat of the last pulse

	/// A pulse at `now` (seconds). True = the count starts again at 0: a Reset
	/// is due. Else Core's beat is `boundary`.
	bool pulse(double now) {
		double dt = now - lastPulse;
		lastPulse = now;
		if (!on || dt > kLostSeconds) {
			on = true;
			boundary = 0.0;
			return true;
		}
		interval = 0.8 * interval + 0.2 * dt;
		boundary += 0.25;
		return false;
	}
	/// Every sample: no pulse for 2 s = the clock is gone, Core runs by itself.
	void watch(double now) {
		if (on && now - lastPulse > kLostSeconds)
			on = false;
	}
	double bpm() const { return 15.0 / interval; }
	/// Core never passes the next pulse.
	double beatLimit() const { return boundary + 0.25 - 1e-4; }
};

}  // namespace core
