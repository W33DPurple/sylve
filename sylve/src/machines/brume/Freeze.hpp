#pragma once
// BRUME's Freeze: the last four seconds of the drone, held as a grain cloud.
//
// The dry mix of the eight layers runs through a ring of four seconds all the
// time. Freeze stops the ring: what it holds is the frozen sound, and twelve
// grains (Hann windows of FREEZE GRAIN, 50 to 800 ms, at random places of the
// last two seconds, a few cents apart, alternately left and right) play it as
// a new layer. It comes in over a second and a half; Freeze again lets it go
// over FREEZE RELEASE (1 to 60 s), and the ring records again once it is
// silent. Written here: Arbhar holds one cloud and it is the Grains layer's.
// Nothing is allocated after setSampleRate().
#include "../../core/FastMath.hpp"  // (r4 perf)
#include "Memo.hpp"
#include <cmath>
#include <cstdint>
#include <vector>

namespace brume {

struct Freeze {
	Memo mGain;  // (corrlis)
	static constexpr float kSeconds = 4.f;
	static constexpr int kGrains = 12;
	std::vector<float> ring;
	int frames = 0, w = 0;
	float sr = 48000.f;
	bool frozen = false;    // the ring holds still
	bool held = false;      // the cloud is wanted
	float gain = 0.f;
	struct Grain {
		double pos = 0.0;
		float rate = 1.f, age = 0.f, len = 1.f, pan = 0.f;
		bool on = false;
	} g[kGrains];
	float nextIn = 0.f;
	uint32_t rng = 0xF0A3B5C1u;

	void setSampleRate(float rate) {
		sr = rate;
		frames = static_cast<int>(kSeconds * rate);
		ring.assign(static_cast<size_t>(frames) * 2, 0.f);
		w = 0;
	}
	float uni() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (rng >> 8) * (1.f / 16777216.f);
	}
	void press() {
		if (!held) {
			held = true;
			frozen = true;
		}
		else
			held = false;
	}
	bool active() const { return held || gain > 1e-5f; }

	/// One sample: `inL/R` the dry mix (recorded while not frozen).
	void process(float inL, float inR, float grainSeconds, float releaseSeconds, float& outL, float& outR) {
		outL = outR = 0.f;
		if (frames <= 0)
			return;
		if (!frozen) {
			size_t k = static_cast<size_t>(w) * 2;
			ring[k] = inL;
			ring[k + 1] = inR;
			w = w + 1 >= frames ? 0 : w + 1;
		}
		float target = held ? 1.f : 0.f;
		float tau = held ? 1.5f / 5.f : releaseSeconds / 5.f;
		gain += (target - gain) * mGain.of(-1.f / (tau * sr), [](float z) { return 1.f - core::fast::exp(z); });  // (r4 perf); (corrlis) kept
		if (!held && gain < 1e-5f) {
			gain = 0.f;
			frozen = false;
			for (Grain& gr : g)
				gr.on = false;
			return;
		}
		// A new grain every length / 6: six overlap.
		float len = grainSeconds * sr;
		nextIn -= 1.f;
		if (nextIn <= 0.f) {
			nextIn += len / 6.f * (0.6f + 0.8f * uni());
			for (Grain& gr : g)
				if (!gr.on) {
					gr.on = true;
					gr.age = 0.f;
					gr.len = len;
					// Somewhere in the last two seconds before the freeze.
					gr.pos = w - (0.1f + 1.9f * uni()) * sr - len;
					while (gr.pos < 0.0)
						gr.pos += frames;
					gr.rate = std::exp2((uni() - 0.5f) * 0.08f / 12.f);  // +/- 4 cents
					gr.pan = uni() * 2.f - 1.f;
					break;
				}
		}
		const float norm = 0.5f;  // six Hann grains overlap: about unity
		for (Grain& gr : g) {
			if (!gr.on)
				continue;
			float ph = gr.age / gr.len;
			float win = 0.5f - 0.5f * std::cos(6.2831853f * ph);
			int i0 = static_cast<int>(gr.pos);
			float t = static_cast<float>(gr.pos - i0);
			int i1 = i0 + 1 >= frames ? 0 : i0 + 1;
			float l = ring[static_cast<size_t>(i0) * 2] + t * (ring[static_cast<size_t>(i1) * 2] - ring[static_cast<size_t>(i0) * 2]);
			float r = ring[static_cast<size_t>(i0) * 2 + 1] + t * (ring[static_cast<size_t>(i1) * 2 + 1] - ring[static_cast<size_t>(i0) * 2 + 1]);
			float m = 0.5f * (l + r);
			float pl = 0.5f - 0.5f * gr.pan, pr = 0.5f + 0.5f * gr.pan;
			outL += win * norm * (0.5f * l + m * pl);
			outR += win * norm * (0.5f * r + m * pr);
			gr.pos += gr.rate;
			if (gr.pos >= frames)
				gr.pos -= frames;
			gr.age += 1.f;
			if (gr.age >= gr.len)
				gr.on = false;
		}
		outL *= gain;
		outR *= gain;
	}
};

}  // namespace brume
