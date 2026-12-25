#pragma once
// (2026-11-23, lot v2 moteurs) What the inserts of the lot share (insv2::).
// Volts in and out (+/-5 V a full voice), as every insert of the house.
// Nothing here allocates while a sample is processed. Free of <rack.hpp>.
#include "../house/Common.hpp"
#include "../sons4/Kit4.hpp"  // sons4::Lazy, sons4::Ctx, sons4::nearestInScale
#include "../../../core/FastMathD.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace insv2 {

using housefx::clampf;
using housefx::expMap;
using housefx::bipolar;
using housefx::pos;
constexpr float kPi = housefx::kPi;
constexpr float kTwoPi = housefx::kTwoPi;

inline float dbToGain(float db) { return fastd::powF(10.f, db / 20.f); }
inline float sat(float x, float limit) { return limit * std::tanh(x / limit); }

/// A state-variable filter (TPT), its band-pass normalised to 0 dB at the centre.
struct Svf {
	float ic1 = 0.f, ic2 = 0.f, g = 0.1f, k = 1.f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
	float lp = 0.f, bp = 0.f, hp = 0.f, bpn = 0.f;
	void reset() { ic1 = ic2 = lp = bp = hp = bpn = 0.f; }
	void set(float hz, float q, float sr) {
		hz = clampf(hz, 5.f, 0.45f * sr);
		g = std::tan(kPi * hz / sr);
		k = 1.f / std::max(q, 0.05f);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	void process(float x) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		lp = v2;
		bp = v1;
		bpn = k * v1;
		hp = x - k * v1 - v2;
		if (!std::isfinite(ic1 + ic2))
			reset();
	}
};

/// The wet brought back near the dry (ORAGE's AutoGain: 85 % of the difference,
/// heard through a pre-emphasis): a filter that screams keeps its scream, not
/// the jump of level.
struct AutoGain {
	float eD = 0.f, eW = 0.f, pD = 0.f, pW = 0.f, k = 0.001f;
	void setSampleRate(float sr) { k = 1.f - std::exp(-1.f / (0.15f * sr)); }
	void reset() { eD = eW = pD = pW = 0.f; }
	float step(float dl, float dr, float wl, float wr) {
		float d = 0.5f * (dl + dr), w = 0.5f * (wl + wr);
		float hd = d - 0.6f * pD, hw = w - 0.6f * pW;
		pD = d;
		pW = w;
		eD += (hd * hd - eD) * k;
		eW += (hw * hw - eW) * k;
		// (lot 0812E inserts, CPU) core/FastMathD.hpp: the library's float,
		// 75 -> 10 ns a sample.
		float g = fastd::powF((eD + 1e-6f) / (eW + 1e-6f), 0.5f * 0.85f);
		return g < 0.03125f ? 0.03125f : (g > 4.f ? 4.f : g);
	}
};

/// A delay line of a fixed size (made by setSampleRate, never in process()),
/// read with a fractional delay (linear).
struct Line {
	std::vector<float> buf;
	int mask = 0, w = 0;
	void alloc(int samples) {
		int n = 1;
		while (n < samples + 4)
			n <<= 1;
		buf.assign(static_cast<size_t>(n), 0.f);
		mask = n - 1;
		w = 0;
	}
	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
		w = 0;
	}
	void push(float x) {
		buf[static_cast<size_t>(w)] = x;
		w = (w + 1) & mask;
	}
	/// `d` samples back (1 = the last pushed).
	float tap(float d) const {
		d = clampf(d, 1.f, static_cast<float>(mask - 2));
		int i = static_cast<int>(d);
		float f = d - static_cast<float>(i);
		float a = buf[static_cast<size_t>((w - i) & mask)], b = buf[static_cast<size_t>((w - i - 1) & mask)];
		return a + f * (b - a);
	}
};

/// A beat grid crossed (Core's clock in beats): true at the sample a new cell starts.
struct GridEdge {
	int64_t last = INT64_MIN;
	void reset() { last = INT64_MIN; }
	bool step(double beats, double cell) {
		int64_t n = static_cast<int64_t>(std::floor(beats / std::max(cell, 1e-4)));
		bool edge = n != last;
		last = n;
		return edge;
	}
};

}  // namespace insv2
