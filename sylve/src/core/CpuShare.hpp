#pragma once
// (corr flux F22, analyse finale D10) What a module's process() costs, as Session
// says it ("CPU 74% SPORE"): one call in 16 timed by two clock reads. The
// count of before overstated (FORET stopped 6.6 % said for 3.7 % measured by
// bypass, 17 % for 13.8 % in play). It timed the calls 16, 32, 48...: a
// machine's work of every 16 / 32 / 64 / 256 samples (its counters start at 0
// with it) fell in the timed call each time (or never). Now the call timed is
// drawn among 8 to 23 after the last (16 on average): every sample of a
// period has its turn. The cost of a clock read (the least of 256 reads back
// to back; 0 where the clock's step is coarser) comes off each timed call; a
// call held up far longer than a sample (the thread taken away by the system)
// counts as 64 samples (1.3 ms at 48 kHz) at most.
// Pure C++17, no Rack header (tests/test_corr_flux_cpushare.cpp).
#include <algorithm>
#include <chrono>

namespace core {

/// Seconds a steady_clock read adds to an interval timed by two of them.
inline double clockReadCost() {
	static const double cost = [] {
		using C = std::chrono::steady_clock;
		double least = 1.0;
		for (int i = 0; i < 256; i++) {
			const C::time_point a = C::now();
			const C::time_point b = C::now();
			least = std::min(least, std::chrono::duration<double>(b - a).count());
		}
		return least;
	}();
	return cost;
}

struct CpuShareMeter {
	static constexpr float kCoef = 0.01f;     // a timed call's weight (about 0.03 s at 48 kHz, as before)
	static constexpr float kMostSamples = 64.f;  // a call held up by the system: 64 samples (1.3 ms) at most
	double clock = 0.0;  // clockReadCost(), set on the UI thread (the constructor)
	uint32_t left = 16, seed = 0x9E3779B9u;
	/// Before a call: true = time this one (one in 16 on average, never in step).
	bool due() {
		if (--left)
			return false;
		seed = seed * 1664525u + 1013904223u;
		left = 8u + ((seed >> 24) & 15u);
		return true;
	}
	/// The share now (0.3 = 30 % of a core) after a call of `seconds` at `sampleRate`.
	float add(float was, double seconds, float sampleRate) const {
		double s = seconds - clock;
		float x = static_cast<float>((s > 0.0 ? s : 0.0) * sampleRate);
		x = x > kMostSamples ? kMostSamples : x;
		return was + kCoef * (x - was);
	}
};

}  // namespace core
