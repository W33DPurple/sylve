#pragma once
// (2026-12-25, lot 2412 moteurs 3) What the instruments of RARITIES share. Each is one
// voice, without its filter nor its envelope (Rarities.hpp has them):
//   reset()          a note from rest
//   slow(const In&)  every 16 samples, its settings and the pitch
//   next()           a sample, near +-1
// Pure C++17, no Rack header, nothing allocated.
#include "../../../core/MoteurParts.hpp"

namespace rare {

using core::mot::clamp;

constexpr int kOwn = 7;  // the settings of an instrument (its page: MODEL and these)

struct In {
	float sr = 48000.f, inc = 0.005f;  // cycles a sample
	const float* q = nullptr;          // its settings, 0..1 or whole positions
	float env = 0.f, lfo = 0.f;        // the filter's envelope 0..1, the LFO x MOTION -1..1
	float vel = 1.f;
	float t = 0.f;            // (moteurs 5) seconds, one clock for all the notes, round at 64
	int key = 60, from = 60;  // the note, the one before it
	float disc = 0.f, discHz = 0.f;  // (corr3) OPTI: where Turn left the disc, in turns; its speed
};

inline float clamp01(float x) { return clamp(x, 0.f, 1.f); }
/// sin(2 pi ph), within 0.1 %.
inline float sine(float ph) {
	ph -= std::floor(ph);
	const float x = ph < 0.5f ? 2.f * ph : 2.f * ph - 2.f, y = 4.f * x * (1.f - std::fabs(x));
	return 0.225f * (y * std::fabs(y) - y) + y;
}
struct Noise {
	uint32_t s = 0x2545F491u;
	float next() {
		s ^= s << 13, s ^= s >> 17, s ^= s << 5;
		return static_cast<float>(static_cast<int32_t>(s)) * (1.f / 2147483648.f);
	}
};
/// A one-pole: lp(x), or x - lp(x) for the high side.
struct Pole {
	float y = 0.f, c = 1.f;
	void set(float hz, float sr) { c = 1.f - std::exp(-6.2831853f * clamp(hz, 1.f, 0.45f * sr) / sr); }
	float lp(float x) { return y += c * (x - y); }
};

}  // namespace rare
