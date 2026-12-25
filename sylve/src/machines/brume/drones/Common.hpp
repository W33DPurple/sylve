// What the three engines share. Nothing here knows about Rack.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace dt {

constexpr double kPi = 3.14159265358979323846;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
inline double clampd(double x, double lo, double hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}
inline int clampi(int x, int lo, int hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What comes from a cable: anything, including NaN. */
inline float sanitize(float v, float limit = 12.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** x - floor(x): the phase of an oscillator, in [0, 1). For |x| below 1e15
(no call to the library: this runs for every sample of every oscillator). */
inline double wrap01(double x) {
	double r = x - (double) (long long) x;
	if (r < 0.0)
		r += 1.0;
	return r >= 1.0 ? 0.0 : r;
}

/** sin(2 * pi * x) for x in [0, 1), to 1e-11: the phase is folded onto a
quarter of a cycle and the series is summed up to its 15th power. */
inline double sin2pi(double x) {
	double y = x - 0.5;   // sin(2 pi x) = -sin(2 pi y), y in [-0.5, 0.5)
	if (y > 0.25)
		y = 0.5 - y;
	else if (y < -0.25)
		y = -0.5 - y;
	double z = 2.0 * kPi * y;
	double z2 = z * z;
	double p = -1.0 / 1307674368000.0;
	p = p * z2 + 1.0 / 6227020800.0;
	p = p * z2 - 1.0 / 39916800.0;
	p = p * z2 + 1.0 / 362880.0;
	p = p * z2 - 1.0 / 5040.0;
	p = p * z2 + 1.0 / 120.0;
	p = p * z2 - 1.0 / 6.0;
	p = p * z2 + 1.0;
	return -z * p;
}

/** n modulo m, never negative. */
inline long long pmod(long long n, long long m) {
	long long r = n % m;
	return r < 0 ? r + m : r;
}

/** A value written by the menus (the thread of the window) and read by the
audio thread, or the reverse. */
template <typename T>
struct Shared {
	std::atomic<T> v;
	Shared(T x = T()) : v(x) {}
	Shared(const Shared& o) : v(o.get()) {}
	Shared& operator=(const Shared& o) {
		set(o.get());
		return *this;
	}
	T get() const {
		return v.load(std::memory_order_relaxed);
	}
	void set(T x) {
		v.store(x, std::memory_order_relaxed);
	}
	operator T() const {
		return get();
	}
	Shared& operator=(T x) {
		set(x);
		return *this;
	}
};

/** A gate input with two thresholds: goes high above `high`, low below
`low`. `rose` is true during the sample of the rising edge. */
struct Schmitt {
	bool state = false;
	bool rose = false;

	void reset() {
		state = false;
		rose = false;
	}
	bool process(float v, float low, float high) {
		rose = false;
		if (!state && v >= high) {
			state = true;
			rose = true;
		}
		else if (state && v <= low)
			state = false;
		return rose;
	}
};

}  // namespace dt
