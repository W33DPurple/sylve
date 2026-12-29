#pragma once
// DUCK under the kick, for the machines that had none (lot2412 corrlis: EPINE,
// LIANE, ATELIER, LISIERE). The law is GRAINE's: the side-chain bus read at each
// sample (core/Sidechain.hpp), up at once, down over Release; the depth and the edge
// are the house's (core/DuckLaw.hpp). At depth 0 nothing is computed and nothing moves.
#include "DuckLaw.hpp"
#include <cmath>

namespace core {

/// Release 0..1 -> seconds, 20 ms .. 2 s (GRAINE's).
inline float duckUnderSeconds(float v) { return 0.02f * std::pow(100.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
constexpr float kDuckUnderRelease = 0.4f;  // its default, 126 ms

struct DuckUnder {
	float env = 0.f;
	/// The bus's envelope `sc` (0..1) into this one's. The release's law only when it moved.
	void follow(float sc, float release, float sampleRate) {
		if (release != rel_ || sampleRate != sr_) {
			rel_ = release;
			sr_ = sampleRate;
			coef_ = std::exp(-1.f / (duckUnderSeconds(release) * sampleRate));
		}
		env = sc > env ? sc : env * coef_;
		if (env < 1e-6f)
			env = 0.f;
	}
	/// After follow(), once a sample.
	float gain(float depth) { return law_.of(depth, env, sr_); }
	/// What the last gain took away, 0..1.
	float taken() const { return law_.taken(); }

private:
	DuckGain law_;
	float rel_ = -1.f, sr_ = 0.f, coef_ = 0.f;
};

}  // namespace core
