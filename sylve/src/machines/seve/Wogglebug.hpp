#pragma once
// (lot 2412, moteurs) WOGGLE: a bundle of random voltages that chase each
// other, a source for SEVE; after the Wogglebug of Make Noise (Grant Richter,
// from the Buchla 265). Sources.hpp plugs it (T_WOGGLE). Pure, nothing
// allocated; called once a tick of any length up to 5 ms, or each sample.
//
// The manual (ref/moteurs/wogglebug/SOURCES.md): a clock; STEPPED, a value held
// at each beat of it, that EGO/ID gathers; SMOOTH, the same through a lag that
// SPEED and CHAOS set; WOGGLE, steps whose edges ring, chasing the two; BURST,
// gates by chance on the clock; INFLUENCE of another signal; DISTURB: pressed,
// a new value now; held, everything stands. (est.): every law and constant.
#include <cmath>
#include <cstdint>

namespace seve {

enum WoggleOut { WO_STEPPED, WO_SMOOTH, WO_WOGGLE, WO_BURST, WO_RING, WO_COUNT };
constexpr const char* kWoggleOuts[WO_COUNT] = {"STEPPED", "SMOOTH", "WOGGLE", "BURST", "RING"};
struct WoggleSet {
	float hz = 2.f;          // the clock, when `clock` never comes: 1/60 .. 200 Hz
	float chaos = 0.4f;      // 0 the smooth one arrives late .. 1 at once, nervous
	float ego = 0.f;         // 0 any value .. 1 all near one another
	float woggle = 0.5f;     // how fast it chases: 0.3 .. 60 Hz
	float influence = 0.f;   // -1 .. 1: how much `with` moves it
	bool outside = false;    // the clock is `clock` (SEVE's), not its own
};

struct Wogglebug {
	float out[WO_COUNT] = {0.5f, 0.5f, 0.5f, 0.f, 0.f};  // each 0..1
	uint32_t rng = 0x265B0C1Au;
	float phase = 0.f, rate = 2.f, v = 0.f, burst = 0.f, p1 = 0.f, p2 = 0.f;
	bool held = false, was = false;
	void seed(uint32_t s) { rng = s ? s : 1u; }
	void reset() {
		out[0] = out[1] = out[2] = 0.5f;
		out[3] = out[4] = 0.f;
		phase = v = burst = p1 = p2 = 0.f;
		held = was = false;
	}
	float uni() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(rng >> 8) * (1.f / 16777216.f);
	}
	/// `dt` seconds since the last call; `clock` true on SEVE's step; `with` 0..1 the influence.
	void tick(const WoggleSet& s, float dt, bool clock = false, float with = 0.5f, bool disturb = false) {
		const bool press = disturb && !was;
		was = disturb;
		if (disturb && !press)
			return;  // held: all stands
		const float pull = s.influence * (with - 0.5f);
		rate = s.hz * std::exp2(2.f * pull);
		bool beat = press || (s.outside && clock);
		if (!s.outside) {
			phase += rate * dt;
			if (phase >= 1.f) {
				phase -= std::floor(phase);
				beat = true;
			}
		}
		if (beat) {
			// EGO: the draw is gathered round where it already is (ID: anywhere).
			const float e = s.ego < 0.f ? 0.f : (s.ego > 1.f ? 1.f : s.ego), x = uni();
			const float near = out[0] + 0.12f * (2.f * x - 1.f);
			float y = x + e * (near - x) + 0.5f * pull;
			y = y < 0.f ? -y : (y > 1.f ? 2.f - y : y);
			out[0] = y < 0.f ? 0.f : (y > 1.f ? 1.f : y);
			burst = uni() < 0.25f + 0.5f * out[1] ? 0.35f + 0.5f * out[2] : 0.f;  // the part of the beat it is open
			since = 0.f;
		}
		since += dt * (s.outside ? 1.f / period(clock, dt) : rate);
		out[3] = burst > 0.f && since < burst ? 1.f : 0.f;
		// SMOOTH: two lags in a row, from three beats long to a twentieth of one.
		const float c = s.chaos < 0.f ? 0.f : (s.chaos > 1.f ? 1.f : s.chaos);
		const float beatLen = s.outside ? per : 1.f / (rate > 1e-3f ? rate : 1e-3f);
		const float a = 1.f - std::exp(-dt / (0.8f * beatLen * std::exp2(-6.f * c) + 1e-5f));
		mid += a * (out[0] - mid);
		out[1] += a * (mid - out[1]);
		// WOGGLE: a weight on a spring, pulled by one or the other.
		const float hz = 0.3f * std::exp2(7.64f * s.woggle), w = 6.2831853f * (hz * dt < 0.12f ? hz : 0.12f / dt);
		const float to = out[WO_STEPPED] * (1.f - c * 0.5f) + 0.5f * c * out[1];
		// Exact turn of the spring over dt: it rings (damping 0.18) and never blows up.
		const float z = 0.18f, wd = w * std::sqrt(1.f - z * z), d = std::exp(-z * w * dt), cs = std::cos(wd * dt), sn = std::sin(wd * dt);
		const float x0 = pos - to, v0 = v;
		pos = to + d * (x0 * cs + (v0 + z * w * x0) / wd * sn);
		v = d * (v0 * cs - (z * w * v0 + w * w * x0) / wd * sn);
		const float over = pos < 0.f ? -pos : (pos > 1.f ? 2.f - pos : pos);
		out[2] = over < 0.f ? 0.f : (over > 1.f ? 1.f : over);
		// The two oscillators the voltages move, and their ring (two pulses: alike or not).
		p1 += dt * hz * std::exp2(2.f * out[1] - 1.f);
		p2 += dt * hz * std::exp2(2.f * out[2] - 1.f);
		p1 -= std::floor(p1);
		p2 -= std::floor(p2);
		out[4] = (p1 < 0.5f) != (p2 < 0.5f) ? 1.f : 0.f;
	}

private:
	float since = 1.f, mid = 0.5f, pos = 0.5f, per = 0.5f, gap = 0.f;
	/// The time between two beats of the clock outside.
	float period(bool clock, float dt) {
		gap += dt;
		if (clock) {
			if (gap > 0.002f && gap < 60.f)
				per = gap;
			gap = 0.f;
		}
		return per;
	}
};

}  // namespace seve
