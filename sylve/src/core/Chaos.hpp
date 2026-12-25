#pragma once
// (lot 0312, moteurs) CHAOS: three chaotic systems played as an oscillator on
// a note. Shared by ROSEE (a SOURCE of a voice), BRUME (an engine) and SPORE
// (a family). Pure C++17, nothing allocated, no Rack header.
//
//   ROSSLER   dx = -y - z, dy = x + a y, dz = b + z (x - c), a = b = 0.2;
//             CHAOS moves c from 2.3 (a plain cycle) through the doublings
//             (c ~ 3.5, 4.2) into the band (5.7) and past it (8.5).
//   CHUA      the double scroll of Chua's circuit (dimensionless):
//             dx = alpha (y - x - f(x)), dy = x - y + z, dz = -beta y, f the
//             diode's three slopes (m0 = -8/7, m1 = -5/7), beta = 28; CHAOS
//             moves alpha from 10.6 (a cycle in one scroll: under ~10 it
//             settles on a point) to 15.8 (the two scrolls). The note is the
//             turn of a scroll; the jumps between the two come under it.
//   LOGISTIC  the logistic map x <- r x (1 - x) stepped twice a period of the
//             note (r = 3.0 .. 4.0: the period doubles at 3.45, 3.54, then
//             noise), read between its steps (linear).
//
// The note: a continuous system is integrated at the speed that makes its
// mean cycle last a period of the note (kPeriod: its cycle in its own time,
// measured); the map steps at twice the note. LOCK (tune lock, dosed): at
// each period of the note the state is pulled toward a point of the
// attractor taken at the strike (LOCK = 1: put back on it, the orbit
// repeats at the note: pitched, its timbre chaotic; 0: free, the pitch only
// in the mean). SMOOTH: two poles from 64 times the note down to the note.
// The systems run at twice the rate and come down through the half-band of
// the house (core/Halfband.hpp): what the corners fold is 70 dB down.
//
// No divergence: every parameter is clamped, the step is cut in sub-steps
// (RK4, h <= 0.04), the state held in a box around the attractor and put back
// on the seed if it leaves it or is not finite (tests/test_lot0312_chaos.cpp:
// every corner of the controls, MUTATE and DICE at random, 1 Hz .. 8 kHz).
#include "Halfband.hpp"

#include <cmath>
#include <cstdint>

namespace core {
namespace chaos {

enum Type { CH_ROSSLER, CH_CHUA, CH_LOGISTIC, CH_COUNT };
constexpr const char* kTypeSteps = "ROSSLER|CHUA|LOGISTIC";
inline int typeOf(float v) {
	int t = static_cast<int>(std::lround(v));
	return t < 0 ? 0 : (t >= CH_COUNT ? CH_COUNT - 1 : t);
}
/// A knob 0..1 to a type (the sources whose controls are all 0..1: ROSEE).
inline int typeOfKnob(float k) {
	int t = static_cast<int>(k * CH_COUNT);
	return t < 0 ? 0 : (t >= CH_COUNT ? CH_COUNT - 1 : t);
}
inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

struct Osc {
	// The mean cycle of each continuous system in its own time units, at
	// CHAOS 0 and 1 (measured with LOCK 0, tests/test_lot0312_chaos.cpp):
	// the speed of integration in between is drawn in a line.
	static constexpr float kPeriodR0 = 5.74f, kPeriodR1 = 5.90f;
	static constexpr float kPeriodC0 = 1.40f, kPeriodC1 = 1.52f;  // Chua: a turn of a scroll
	float sr = 48000.f;
	int type = -1;
	float s[3] = {0.1f, 0.f, 0.f};
	float anchor[3] = {0.1f, 0.f, 0.f};
	float prevMap = 0.5f, map = 0.5f, mapPhase = 0.f;
	double ref = 0.0;  // the phase of the note (the lock's clock)
	float lp1 = 0.f, lp2 = 0.f, dcX = 0.f, dcY = 0.f;
	float ms = kTargetRms * kTargetRms;  // the level's follower (the attractors differ by 12 dB)
	static constexpr float kTargetRms = 0.42f;
	halfband::Down2<halfband::Hb4> down;
	uint32_t seed = 0x5EED1234u;
	int resets = 0;  // how often the state left its box (the tests read it)

	void setSampleRate(float rate) { sr = rate > 1000.f ? rate : 1000.f; }
	float uni() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed >> 8) * (1.f / 16777216.f);
	}
	/// A point near the attractor of `t` (a seed a little different each time).
	void seedState(int t) {
		if (t == CH_CHUA) {
			s[0] = 0.7f + 0.1f * uni();
			s[1] = 0.f;
			s[2] = -0.5f;
		}
		else if (t == CH_LOGISTIC) {
			s[0] = 0.3f + 0.4f * uni();
			s[1] = s[2] = 0.f;
			prevMap = map = s[0];
		}
		else {
			s[0] = 1.f + uni();
			s[1] = 1.f;
			s[2] = 0.5f;
		}
	}
	void reset() {
		type = -1;
		lp1 = lp2 = dcX = dcY = 0.f;
		ms = kTargetRms * kTargetRms;
		down.reset();
		ref = 0.0;
		mapPhase = 0.f;
	}
	/// A new note: a fresh point of the attractor (`chaos` its shape) is the lock's anchor.
	void start(int t, float chaos) {
		t = t < 0 ? 0 : (t >= CH_COUNT ? CH_COUNT - 1 : t);
		type = t;
		seedState(t);
		// Onto the attractor: a few hundred steps in its own time.
		for (int k = 0; k < 400; k++)
			step(t, chaos, 0.05f);
		if (!inBox(t))
			seedState(t);
		for (int k = 0; k < 3; k++)
			anchor[k] = s[k];
		ref = 0.0;
		mapPhase = 0.f;
	}

	// --- the systems -----------------------------------------------------------------
	static void deriv(int t, float c, const float* x, float* d) {
		if (t == CH_CHUA) {
			const float m0 = -8.f / 7.f, m1 = -5.f / 7.f;
			float f = m1 * x[0] + 0.5f * (m0 - m1) * (std::fabs(x[0] + 1.f) - std::fabs(x[0] - 1.f));
			d[0] = c * (x[1] - x[0] - f);
			d[1] = x[0] - x[1] + x[2];
			d[2] = -28.f * x[1];
		}
		else {  // ROSSLER
			d[0] = -x[1] - x[2];
			d[1] = x[0] + 0.2f * x[1];
			d[2] = 0.2f + x[2] * (x[0] - c);
		}
	}
	static float paramOf(int t, float chaos) {
		chaos = clampf(chaos, 0.f, 1.f);
		if (t == CH_CHUA)
			return 10.6f + 5.2f * chaos;  // alpha 10.6 .. 15.8
		if (t == CH_LOGISTIC)
			return 3.2f + 0.799f * chaos;  // r 3.2 (two values, the note) .. 3.999
		return 2.3f + 6.2f * chaos;        // c 2.3 .. 8.5
	}
	bool inBox(int t) const {
		for (int k = 0; k < 3; k++)
			if (!(s[k] == s[k]))
				return false;
		if (t == CH_CHUA)
			return std::fabs(s[0]) < 4.f && std::fabs(s[1]) < 1.5f && std::fabs(s[2]) < 7.f;
		if (t == CH_LOGISTIC)
			return s[0] > 0.f && s[0] < 1.f;
		return std::fabs(s[0]) < 40.f && std::fabs(s[1]) < 40.f && s[2] > -1.f && s[2] < 120.f;  // (at c = 8.5: |x| 17, z 47)
	}
	/// RK4 over `h` of the system's time, in sub-steps of at most 0.04.
	void step(int t, float chaos, float h) {
		if (t == CH_LOGISTIC) {
			float r = paramOf(t, chaos);
			s[0] = r * s[0] * (1.f - s[0]);
			return;
		}
		float c = paramOf(t, chaos);
		int n = static_cast<int>(h * 25.f) + 1;
		n = n > 16 ? 16 : n;
		float dt = h / static_cast<float>(n);
		for (int i = 0; i < n; i++) {
			float k1[3], k2[3], k3[3], k4[3], y[3];
			deriv(t, c, s, k1);
			for (int k = 0; k < 3; k++)
				y[k] = s[k] + 0.5f * dt * k1[k];
			deriv(t, c, y, k2);
			for (int k = 0; k < 3; k++)
				y[k] = s[k] + 0.5f * dt * k2[k];
			deriv(t, c, y, k3);
			for (int k = 0; k < 3; k++)
				y[k] = s[k] + dt * k3[k];
			deriv(t, c, y, k4);
			for (int k = 0; k < 3; k++)
				s[k] += dt * (k1[k] + 2.f * k2[k] + 2.f * k3[k] + k4[k]) * (1.f / 6.f);
		}
	}
	/// The output of the state, about -1..1 whatever CHAOS (the attractors grow with it:
	/// Rossler's x swings about 1.9 c, Chua's 0.7 in one scroll, 2.2 over the two).
	static float out(int t, const float* x, float chaos) {
		if (t == CH_CHUA)
			return x[0] / (0.75f + 1.5f * chaos * chaos);
		return x[0] / (1.9f * paramOf(t, chaos));
	}

	/// One sample at `hz`: `type` (CH_*), CHAOS, LOCK, SMOOTH 0..1. RMS about 0.4, within +-1.25.
	float process(float hz, int t, float chaos, float lock, float smooth) {
		t = t < 0 ? 0 : (t >= CH_COUNT ? CH_COUNT - 1 : t);
		if (t != type)
			start(t, chaos);
		hz = clampf(hz, 1.f, 0.2f * sr);
		chaos = clampf(chaos, 0.f, 1.f);
		lock = clampf(lock, 0.f, 1.f);
		const float sr2 = 2.f * sr;
		float y2[2];
		for (int o = 0; o < 2; o++) {
			// The lock's clock: at each period of the note, the state pulled toward the anchor.
			ref += static_cast<double>(hz / sr2);
			bool wrap = ref >= 1.0;
			if (wrap)
				ref -= 1.0;
			float y;
			if (t == CH_LOGISTIC) {
				mapPhase += 2.f * hz / sr2;
				while (mapPhase >= 1.f) {
					mapPhase -= 1.f;
					prevMap = map;
					step(t, chaos, 0.f);
					map = s[0];
				}
				if (wrap && lock > 0.f) {
					s[0] += lock * (anchor[0] - s[0]);
					map = s[0];
				}
				y = 2.f * (prevMap + (map - prevMap) * mapPhase) - 1.f;
			}
			else {
				float period = t == CH_CHUA ? kPeriodC0 + (kPeriodC1 - kPeriodC0) * chaos : kPeriodR0 + (kPeriodR1 - kPeriodR0) * chaos;
				step(t, chaos, clampf(hz * period / sr2, 0.f, 0.64f));
				if (wrap && lock > 0.f)
					for (int k = 0; k < 3; k++)
						s[k] += lock * (anchor[k] - s[k]);
				y = out(t, s, chaos);
			}
			if (!inBox(t)) {
				resets++;
				seedState(t);
				y = 0.f;
			}
			y2[o] = y;
		}
		float y = down.process(y2[0], y2[1]);
		// SMOOTH: two poles, 64 times the note down to the note.
		float fc = hz * std::exp2(6.f * (1.f - clampf(smooth, 0.f, 1.f)));
		fc = fc > 0.45f * sr ? 0.45f * sr : fc;
		float a = 1.f - std::exp(-6.2831853f * fc / sr);
		lp1 += a * (y - lp1);
		lp2 += a * (lp1 - lp2);
		// The attractors are not centred (Rossler's x leans, the map sits at 0.6): no DC out.
		float o = lp2 - dcX + 0.9985f * dcY;
		dcX = lp2;
		dcY = o + 1e-20f;
		if (!(o == o) || o > 8.f || o < -8.f) {
			lp1 = lp2 = dcX = dcY = 0.f;
			o = 0.f;
		}
		// One level whatever the attractor and its CHAOS: a slow follower (150 ms) and a gain
		// held within x0.5 .. x4, then the crests rounded under 1.25 (a soft knee).
		ms += (o * o - ms) * (1.f / (0.15f * sr));
		float g = kTargetRms / std::sqrt(ms + 1e-9f);
		g = g < 0.5f ? 0.5f : (g > 4.f ? 4.f : g);
		o *= g;
		return o / std::sqrt(1.f + 0.64f * o * o);
	}
};

}  // namespace chaos
}  // namespace core
