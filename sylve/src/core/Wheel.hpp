#pragma once
// The wheel, counted in notches. A mouse with a notched wheel sends one event a notch (Rack makes it 50, 10 on
// a Mac); an Apple mouse or a trackpad sends dozens of small ones a stroke, then more while it glides. What
// counted a step an event ran away under the fingers there. Here: the first event of a stroke is a step, at
// once, then a step each time the way done adds up to a notch. With a notched wheel nothing changes: every
// event is still one step. Called once an event; 0 = the event is used, but nothing moves yet.
#include <rack.hpp>

#include <cmath>

namespace core {

struct WheelNotches {
#if defined ARCH_MAC
	static constexpr float kWay = 40.f;  // points under the fingers for a step (est., not measured on a Mac)
#else
	static constexpr float kWay = 49.f;  // a notch is 50
#endif
	static constexpr double kPause = 0.15;  // seconds without an event: another stroke
	float way = 0.f;
	double last = -1.0;

	int step(float y, double now) {
		if (y == 0.f || !std::isfinite(y))
			return 0;
		const bool fresh = last < 0.0 || now - last > kPause || now < last;
		last = now;
		if (fresh) {
			way = 0.f;
			return y > 0.f ? 1 : -1;
		}
		if (way * y < 0.f)
			way = 0.f;  // turned back: from here
		way += y;
		if (std::fabs(way) < kWay)
			return 0;
		way = 0.f;
		return y > 0.f ? 1 : -1;
	}
};

inline int wheelNotch(float y) {
	static WheelNotches wheel;  // one mouse, one thread: the window's
	return wheel.step(y, rack::system::getTime());
}

/// The wheel over the step `step` of the grid `grid` (its notes, its velocity). A finger rests on an Apple mouse
/// while it clicks, and slides: a stroke there took a note three octaves away or a velocity to 1, wrote notes on the
/// empty steps it met, and the pen kept the last one, so that what was clicked after it was out of hearing too.
/// Fingers (an event smaller than a notch; any on a Mac): the stroke is for the step it began on, only if there is a
/// note (`has`); nothing within 0.4 s of a click; twice the way for a step, five steps a stroke at most.
/// A wheel with notches off a Mac: as wheelNotch, always.
struct StepWheel {
	static constexpr double kAfterClick = 0.4;
	static constexpr int kMost = 5;
	const void* grid = nullptr;
	int at = -1, done = 0;
	float way = 0.f;
	double last = -1.0;
	int step(const void* g, int s, bool has, float y, double now, double clicked) {
		if (y == 0.f || !std::isfinite(y))
			return 0;
		const bool fresh = last < 0.0 || now - last > WheelNotches::kPause || now < last;
		last = now;
		if (fresh)
			grid = g, at = has && now - clicked > kAfterClick ? s : -1, way = 0.f, done = 0;
		if (now - clicked <= kAfterClick)
			at = -1;  // clicked during the stroke: the rest of it is nothing
		if (at < 0 || g != grid || s != at || done >= kMost)
			return 0;
		if (way * y < 0.f)
			way = 0.f;
		way += y;
		if (std::fabs(way) < 2.f * WheelNotches::kWay)
			return 0;
		way = 0.f, done++;
		return y > 0.f ? 1 : -1;
	}
};
inline int stepNotch(const void* grid, int step, bool has, float y) {
#if !defined ARCH_MAC
	if (std::fabs(y) >= WheelNotches::kWay)
		return wheelNotch(y);
#endif
	static StepWheel wheel;
	return wheel.step(grid, step, has, y, rack::system::getTime(), APP->event->lastClickTime);
}

}  // namespace core
