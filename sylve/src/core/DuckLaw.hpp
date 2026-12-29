#pragma once
// (lot22) DUCK, one law for the whole rack: the same knob digs as deep on every machine, on FORET's
// tracks and returns, on ORAGE's master and on the channels of Core, and nothing clicks.
//
//   DEPTH   the knob is in decibels: 10 % -0.6, 25 % -2.7, 50 % -8, 75 % -15.2, 100 % -24 dB at the
//           top of the dip (the law of Core's strip since 2026-11-17). It was the part taken away on
//           most machines (50 % = -6, 90 % = -20, 100 % = a hole): the last tenth had it all.
//   EDGE    the dip goes down along three poles of 0.4 ms (90 % of the way in 2 ms): the envelopes
//           jumped, or came with one pole of 0.5 ms, and a held bass ticked under the kick.
//
// Pure C++17, no Rack, nothing allocated. At 0 the gain is 1, to the bit.
#include <cmath>

namespace core {

/// What the top of the dip takes, in dB (<= 0), of a knob 0..1.
inline float duckDb(float knob) {
	return knob > 0.f ? -24.f * std::pow(knob > 1.f ? 1.f : knob, 1.58f) : 0.f;
}
/// The same as a part of the sound, 0..1.
inline float duckDepth(float knob) { return knob > 0.f ? 1.f - std::pow(10.f, duckDb(knob) / 20.f) : 0.f; }
/// The knob that takes the part `depth` away (what a machine wrote when its knob was that part).
inline float duckKnobOf(float depth) {
	if (!(depth > 0.f))
		return 0.f;
	const float db = depth < 0.9369f ? -20.f * std::log10(1.f - depth) : 24.f;
	return std::pow(db / 24.f, 1.f / 1.58f);
}

/// The gain of a duck, one sample at a time: `env` is its envelope, 0..1 (1 = the top of the dip).
struct DuckGain {
	float of(float knob, float env, float sampleRate) {
		if (knob != knob_ || sampleRate != sr_)
			set(knob, sampleRate);
		if (depth_ != want_) {  // the knob turned: no step in the middle of a dip
			depth_ += turn_ * (want_ - depth_);
			if (std::fabs(want_ - depth_) < 1e-4f)
				depth_ = want_;
		}
		a_ += edge_ * (env - a_);
		b_ += edge_ * (a_ - b_);
		c_ += edge_ * (b_ - c_);
		if (env <= 0.f && c_ < 1e-6f)
			a_ = b_ = c_ = 0.f;
		return 1.f - depth_ * c_;
	}
	/// What the last gain took away, 0..1.
	float taken() const { return depth_ * c_; }
	void reset() { a_ = b_ = c_ = 0.f; }

private:
	void set(float knob, float sampleRate) {
		if (sampleRate != sr_) {
			sr_ = sampleRate;
			edge_ = 1.f - std::exp(-1.f / (0.0004f * sampleRate));
			turn_ = 1.f - std::exp(-1.f / (0.005f * sampleRate));
		}
		want_ = duckDepth(knob);
		if (knob_ < 0.f)
			depth_ = want_;
		knob_ = knob;
	}
	float knob_ = -1.f, want_ = 0.f, depth_ = 0.f;
	float a_ = 0.f, b_ = 0.f, c_ = 0.f;
	float sr_ = 0.f, edge_ = 1.f, turn_ = 1.f;
};

}  // namespace core
