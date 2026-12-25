#pragma once
// (v10 console) MASTER+ CEILING (ECORCE's true-peak limiter) coming into Core's
// output and going out of it. Pure C++17, nothing allocated
// (tests/test_v10_core.cpp).
//
// Before: at the bottom of a 5 ms dip to silence (a small hole heard at each
// turn), and gone at once while the LOUD trim that raises still took its
// 0.3 s to come down: up to 12.5 V during that time. Now: crossfaded over 5 ms
// (never to silence), its look-ahead filled first; going out, it stays while
// `keep` says that what comes in is still raised (LoudMatch::raises()). Off
// and out: the sound as it comes, to the sample.
#include "../machines/ecorce/Ceiling.hpp"

#include <cstddef>
#include <cstdio>

namespace core {

struct CeilingSwitch {
	static constexpr float kFadeSeconds = 0.005f;

	ecorce::TruePeakLimiter lim;
	float sr = 0.f;
	float w = 0.f;      // 0 = out, 1 = the limiter's sound alone
	bool runs = false;  // the limiter hears the sound
	int warm = 0;       // samples before its look-ahead is full

	float reductionDb() const { return lim.reductionDb; }
	/// (lot 0812F finitions) For the Master line of Core: what the ceiling
	/// takes, " CEIL -1.2dB" (a space first), "" when it is off.
	static void said(bool on, float db, char* out, size_t size) {
		if (!size)
			return;
		out[0] = 0;
		if (on)
			std::snprintf(out, size, " CEIL -%.1fdB", static_cast<double>(db < 0.f ? 0.f : db > 99.f ? 99.f : db));
	}
	void process(bool on, bool keep, float ceilVolts, int release, float& l, float& r, float rate) {
		bool want = on || (keep && runs);
		if (!want && !runs)
			return;
		if (rate != sr) {
			sr = rate;
			lim.setSampleRate(rate);
			if (runs)
				warm = lim.latency();
		}
		if (!runs) {
			lim.reset();
			runs = true;
			w = 0.f;
			warm = lim.latency();
		}
		float cl = l, cr = r;
		lim.process(ceilVolts, release, cl, cr);
		float step = 1.f / (kFadeSeconds * sr);
		if (warm > 0) {
			warm--;
			w = 0.f;  // (a new rate emptied it: the sound as it comes meanwhile)
		}
		else
			w = want ? (w + step < 1.f ? w + step : 1.f) : w - step;
		if (w <= 0.f && !want) {
			w = 0.f;
			runs = false;
			lim.reset();
		}
		if (w >= 1.f) {
			l = cl;
			r = cr;
			return;
		}
		// Coming in: what is not limited yet stays inside 10 V.
		auto inside = [](float x) { return x > 10.f ? 10.f : (x < -10.f ? -10.f : x); };
		if (want) {
			l = inside(l);
			r = inside(r);
		}
		l += w * (cl - l);
		r += w * (cr - r);
	}
};

}  // namespace core
