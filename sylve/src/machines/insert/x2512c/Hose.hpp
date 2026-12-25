#pragma once
// (lot 2512c, effets) HOSE: the sound through a garden hose, a loudspeaker at one end and
// a microphone at the other; after the Cooper Time Cube (UREI, 1971). ADT and DUOSHIFT
// double a sound with tape and pitch: here air does it, and the tube's own notes.
//
// Sources (ref/moteurs/timecube/SOURCES.md): coils of tubing 14 and 16 ms long, 30 in a
// row, a microphone capsule at both ends, tuning screws that flatten what stays "wiggly".
// (est.): the losses of the air, the capsules' curve, the ends that send back (ECHOES:
// on the machine they are damped).
#include "Common.hpp"

namespace ins28 {
constexpr const char* kLabelsEnds[] = {"OPEN", "ONE SHUT", "SHUT"};

struct HoseFx {
	float sr = 48000.f, t = 0.f, back = 0.f, kIn = 0.3f, kLoop = 0.3f, sign = 1.f;
	int tick = 0;
	Knobs<7> k;
	struct Tube {
		ins25::Line line;
		OnePole loss, loop, low;
		sons4::Biquad mic[3];
		float run(float x, float t, float back, float kIn, float kLoop, float kLow) {
			line.put(x + back * low.hp(loop.lp(line.read(2.f * t - 1.f), kLoop), kLow));
			float y = loss.lp(line.read(t - 1.f), kIn);
			for (sons4::Biquad& m : mic)
				y = m.process(y);
			return y;
		}
	} tube[2];
	static float seconds(float v) { return expMap(v, 0.0008f, 0.06f); }
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		for (Tube& a : tube)
			a.line.prepare(static_cast<int>(2.f * 0.06f * 8.f / 7.f * sr) + 8);
		reset();
	}
	void reset() {
		for (Tube& a : tube) {
			a.line.clear();
			a.loss.z = a.loop.z = a.low.z = 0.f;
			for (sons4::Biquad& m : a.mic)
				m.reset();
		}
		tick = 0;
		t = 0.f;
		k.reset();
	}
	/// q: LENGTH, SECOND, ECHOES, ENDS, BORE, MOUTH, LEVEL.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		k.run(q, sr);
		const float go = seconds(k[0]) * sr;
		t = t <= 0.f ? go : t + (go - t) * (7.f / sr);
		if (--tick <= 0) {
			tick = 32;
			kIn = poleOf(expMap(k[4], 900.f, 14000.f), sr);
			kLoop = poleOf(expMap(k[4], 700.f, 9000.f), sr);
			const float lo = expMap(k[5], 700.f, 90.f), hi = expMap(k[5], 2400.f, 9000.f);
			for (Tube& a : tube) {
				a.mic[0].set(sons4::Biquad::HP, lo, 1.1f, sr);
				a.mic[1].setGain(sons4::Biquad::PEAK, std::sqrt(lo * hi), 1.4f, 7.f * (1.f - k[5]), sr);
				a.mic[2].set(sons4::Biquad::LP, hi, 1.3f, sr);
			}
		}
		const int e = pos(q[3], 3);
		sign += ((e == 1 ? -1.f : e == 0 ? 0.8f : 1.f) - sign) * (60.f / sr);
		back = 0.96f * std::sqrt(k[2]) * sign;
		const float low = 200.f / sr, x = 0.5f * (l + r);
		const float a = tube[0].run(x, std::max(t, 3.f), back, kIn, kLoop, low);
		const float chain = clamp01(2.f * k[1] - 1.f), own = clamp01(2.f * k[1]);
		const float b = tube[1].run(x + chain * (a - x), std::max(t * 8.f / 7.f, 3.f), back, kIn, kLoop, low);
		const float g = 1.6f * k[6] * (1.f - 0.35f * k[2]);
		if (mono) {
			l = r = x + g * 0.7f * (a + own * b);
			return;
		}
		l += g * a;
		r += g * (a + own * (b - a));
	}
};
}  // namespace ins28
