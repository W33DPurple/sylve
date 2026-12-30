#pragma once
// (lot 0312, moteurs) BRUME's CHAOS: the attractors of core/Chaos.hpp (Rossler,
// Chua, the logistic map) on the notes held, four at most. A drone that never
// plays the same turn twice and still sits on the note (LOCK).
//
//   Attract  ROSSLER | CHUA | LOGISTIC
//   Chaos    a plain cycle .. the full band (TIMBRE moves it too)
//   Lock     free (the pitch in the mean) .. put back on the note every period
//   Smooth   raw .. two poles at the note (POSITION moves it too)
//   Drift    CHAOS wandering slowly by itself (a walk of a few seconds)
//   Sub      a sine an octave under (the drone's floor)
//   Drive    a soft fold of the sum
//   Detune   the voices a few cents apart and a second attractor beside each
//            (its own seed), left and right
#include "../../core/Chaos.hpp"

#include <cmath>

namespace brume {
namespace chaosdrone {

enum ChaosN { CD_ATTRACT, CD_CHAOS, CD_LOCK, CD_SMOOTH, CD_DRIFT, CD_SUB, CD_DRIVE, CD_DETUNE, CD_COUNT };

struct ChaosDrone {
	static constexpr int kV = 4;
	core::chaos::Osc osc[kV][2];  // a pair per voice: left and right (Detune parts them)
	float subPh[kV] = {};
	int row[kV] = {-1, -1, -1, -1};
	float walk = 0.f, walkTo = 0.f;
	int walkCount = 0;
	uint32_t seed = 0xC4A05u;
	float sr = 48000.f;

	ChaosDrone() {
		for (int i = 0; i < kV; i++) {
			osc[i][0].seed = 0x1234567u + 7919u * static_cast<uint32_t>(i);
			osc[i][1].seed = 0x7654321u + 104729u * static_cast<uint32_t>(i);
		}
	}
	void setSampleRate(float rate) {
		sr = rate;
		for (auto& p : osc)
			for (auto& o : p)
				o.setSampleRate(rate);
	}
	void reset() {
		for (int i = 0; i < kV; i++) {
			osc[i][0].reset();
			osc[i][1].reset();
			subPh[i] = 0.f;
			row[i] = -1;
		}
		walk = walkTo = 0.f;
		walkCount = 0;
	}
	float uni() {
		seed = seed * 1664525u + 1013904223u;
		return static_cast<float>(seed >> 8) * (1.f / 16777216.f);
	}
	static float fold(float x) { return x / std::sqrt(1.f + x * x); }
	static float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

	template <class In>  // brume::LayerIn (Layers.hpp includes this file through Natives.hpp)
	void process(const In& in, float& l, float& r) {
		l = r = 0.f;
		if (in.sampleRate != sr)
			setSampleRate(in.sampleRate);
		const float* n = in.native;
		int rows[kV];
		int count = 0;
		for (int k = 0; k < 8 && count < kV; k++)
			if (in.v[k].amp > 0.f)
				rows[count++] = k;
		int type = core::chaos::typeOf(n[CD_ATTRACT]);
		// Drift: CHAOS walks toward a new point every 2..6 s, slowly.
		if (--walkCount <= 0) {
			walkTo = 2.f * uni() - 1.f;
			walkCount = static_cast<int>((2.f + 4.f * uni()) * sr);
		}
		walk += (walkTo - walk) * (1.f / (1.5f * sr));
		float chaos = clamp01(n[CD_CHAOS] + (in.timbre - 0.5f) * 0.8f + 0.35f * clamp01(n[CD_DRIFT]) * walk);
		float lock = clamp01(n[CD_LOCK]);
		float smooth = clamp01(n[CD_SMOOTH] + (in.position - 0.5f) * 0.8f);
		float sub = clamp01(n[CD_SUB]);
		float drive = clamp01(n[CD_DRIVE]);
		float detune = clamp01(n[CD_DETUNE]);
		float pitch = std::exp2(in.pitchCents / 1200.f);
		for (int i = 0; i < kV; i++) {
			if (i >= count) {
				row[i] = -1;
				continue;
			}
			const auto& vi = in.v[rows[i]];
			if (row[i] != rows[i]) {  // a new note in this place: a fresh point of the attractor
				row[i] = rows[i];
				osc[i][0].start(type, chaos);
				osc[i][1].start(type, chaos);
			}
			float hz = vi.hz * pitch;
			float cents = detune * (6.f + 2.f * static_cast<float>(i));
			float a = osc[i][0].process(hz * std::exp2(-cents / 1200.f), type, chaos, lock, smooth);
			float b = detune > 0.001f ? osc[i][1].process(hz * std::exp2(cents / 1200.f), type, chaos, lock, smooth) : a;
			subPh[i] += 0.5f * hz / sr;
			subPh[i] -= std::floor(subPh[i]);
			float s = sub * 0.9f * std::sin(6.2831853f * subPh[i]);
			float pan = in.rowSpread * ((rows[i] & 1) ? 0.6f : -0.6f);
			// the two attractors of the pair apart by Detune, the voice placed by Spread
			float yl = (a * (1.f - 0.5f * detune) + b * 0.5f * detune + s) * vi.amp;
			float yr = (b * (1.f - 0.5f * detune) + a * 0.5f * detune + s) * vi.amp;
			l += yl * (1.f - pan);
			r += yr * (1.f + pan);
		}
		const float pre = 1.f + 4.f * drive, g = 1.3f;  // (-4 dB: Additive -4.8 dB on two notes)
		if (drive > 0.001f) {
			l = fold(l * pre) / fold(pre) * (1.f + drive);
			r = fold(r * pre) / fold(pre) * (1.f + drive);
		}
		l *= g;
		r *= g;
		if (!(std::fabs(l) < 30.f && std::fabs(r) < 30.f)) {  // never measured: start over
			reset();
			l = r = 0.f;
		}
	}
};

}  // namespace chaosdrone
}  // namespace brume
