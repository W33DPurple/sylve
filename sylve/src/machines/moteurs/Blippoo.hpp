#pragma once
// (lot 2512, circuits) BLIPPOO: a chaotic core that strikes a resonator of two
// peaks, after the Blippoo Box of Rob Hordijk, written from his article
// (Leonardo Music Journal 19, 2009; ref/moteurs/blippoo/SOURCES.md).
//
// Documented [H]:
//   two triangle oscillators, about 20 octaves, 12 kHz at the top;
//   two runglers: a short shift register each, its data the square of one
//   oscillator, its clock the square of the other, three bits into a converter;
//   a pulse whenever the two triangles are equal; it samples their value, which
//   speeds both oscillators up or down; "sweep" = a triangle on the other's pitch;
//   the resonator: two 3-pole low-passes in parallel, near oscillation, the second
//   taken from the first ("twin peak"); the same pulses strike it; the runglers
//   move it; the output of the second pole goes back to the frequency.
// BENJOLIN (core/Benjolin.hpp) is its small brother: one rungler, an ordinary
// filter. What is heard here is the resonator, rung.
// (est.): every depth, the eight stages, k = 7.7, the width of a pulse (a seventh
// of a turn of the peak it strikes).
// Ours: the peaks stand on HARMONICS of the note, so that the chaos moves the
// rhythm and the colour and the note stays the note (a strike waits for the next
// turn of the note, but at the top of `chaos`); the two oscillators start
// from the note, up to eight octaves under it.
#include "Outils.hpp"

namespace moteurs {
namespace blippoo {

constexpr float kK = 7.7f, kC = 1.9747f;       // the loop, its cube root
constexpr float kTurn = 0.8660254f * kC;       // a peak over the corner of its poles

/// Three equal poles in a loop, struck.
struct Peak {
	float s1 = 0.f, s2 = 0.f, s3 = 0.f, two = 0.f;
	void reset() { s1 = s2 = s3 = two = 0.f; }
	float step(float x, float g) {
		const float b = 1.f / (1.f + g), G = g * b;
		float u = (x - kK * b * (s3 + G * (s2 + G * s1))) / (1.f + kK * G * G * G);
		u = 30.f * softClip(u * (1.f / 30.f));
		float v = (u - s1) * G, y = v + s1;
		s1 = y + v;
		v = (y - s2) * G;
		y = v + s2;
		s2 = y + v;
		two = y;
		v = (y - s3) * G;
		y = v + s3;
		s3 = y + v;
		return y;
	}
};

struct Source {
	float sr = 48000.f, isr = 1.f / 48000.f, k2 = 0.01f, kSlow = 0.0001f, fall = 0.9999f;
	float t1 = 0.f, t2 = 0.13f, tri1 = 0.f, tri2 = 0.f, held = 0.f, run1 = 0.f, run2 = 0.f;
	uint8_t r1 = 0x35, r2 = 0x5A;
	bool above = false;
	float left[2] = {}, f[2] = {}, sm[6] = {}, rate = 0.f, loud = 0.f, inc1 = 0.f, inc2 = 0.f, g[2] = {}, was[2] = {};
	float gOf[2] = {-1.f, -1.f};  // the place each filter was last worked out for
	int tick = 0;
	bool fresh = true, owed = false;
	float turn = 0.f;
	Peak p[2];
	DcBlock dc;
	void setSampleRate(float s) {
		sr = s;
		isr = 1.f / s;
		k2 = 1.f - std::exp(-1.f / (0.002f * s));
		kSlow = 1.f - std::exp(-1.f / (0.05f * s));
		fall = std::exp(-1.f / (0.35f * s));
		dc.setSampleRate(s);
		gOf[0] = gOf[1] = -1.f;
		reset();
	}
	void reset() {
		start(true);
		p[0].reset();
		p[1].reset();
		dc.reset();
		rate = loud = 0.f;
		fresh = true;
		tick = 0;
	}
	void start(bool sync) {
		if (sync) {
			t1 = 0.f;
			t2 = 0.13f;
			r1 = 0x35;
			r2 = 0x5A;
			held = 0.f;
			run1 = dac(r1);
			run2 = dac(r2);
			above = false;
		}
		left[0] = left[1] = 1.f;  // the note strikes it
		turn = 0.f;
		owed = false;
	}
	static float dac(uint8_t r) { return static_cast<float>(((r >> 7) & 1) * 4 + ((r >> 6) & 1) * 2 + ((r >> 5) & 1)) * (1.f / 7.f); }
	/// One sample, about +-4 V. `speed`, `chaos`, `ratio`, `sweep`, `twist`, `leap` 0..1; `h1`, `h2` harmonics.
	float process(float hz, float speed, float chaos, int h1, int h2, float ratio, float sweep, float twist, float leap) {
		const float want[6] = {clampf(speed, 0.f, 1.f), clampf(chaos, 0.f, 1.f), ratio, sweep, twist, leap};
		for (int i = 0; i < 6; i++)
			sm[i] = fresh ? want[i] : sm[i] + k2 * (want[i] - sm[i]);
		if (tick-- <= 0) {
			tick = 3;
			const float base = hz * isr * pow2(8.f * (sm[0] - 1.f)), c = sm[1];
			inc1 = clampf(base * pow2(c * (3.f * (run1 - 0.5f) + 1.2f * held) + 2.f * sm[3] * tri2), 1e-7f, 0.25f);
			inc2 = clampf(base * pow2(1.6f * sm[2] + c * (3.f * (run2 - 0.5f) + 1.2f * held) + 2.f * sm[3] * tri1), 1e-7f, 0.25f);
			int a = h1 + static_cast<int>(sm[5] * 7.f * run1 + 0.5f), b = h2 + static_cast<int>(sm[5] * 7.f * run2 + 0.5f);
			if (a == b)  // alike, the two cancel out [H]
				b++;
			float low = 0.f;
			const float to[2] = {static_cast<float>(a) * hz, static_cast<float>(b) * hz};
			for (int i = 0; i < 2; i++) {
				float x = to[i];
				while (x > 0.19f * sr)
					x *= 0.5f;
				if (i == 1 && std::fabs(x - low) < 0.01f * x)  // folded onto the first, they would cancel out
					x *= 0.5f;
				low = x;
				f[i] = fresh ? x : f[i] + std::min(1.f, 4.f * k2) * (x - f[i]);
				if (f[i] != gOf[i]) {
					gOf[i] = f[i];
					g[i] = std::tan(3.14159265f * f[i] * isr) * (1.f / kTurn);
				}
			}
			fresh = false;
		}
		t1 += inc1;
		t2 += inc2;
		const bool up1 = t1 >= 1.f, up2 = t2 >= 1.f;
		t1 -= up1 ? 1.f : 0.f;
		t2 -= up2 ? 1.f : 0.f;
		if (up2) {
			r1 = static_cast<uint8_t>(r1 << 1 | (t1 < 0.5f ? 1 : 0));
			run1 = dac(r1);
		}
		if (up1) {
			r2 = static_cast<uint8_t>(r2 << 1 | (t2 < 0.5f ? 1 : 0));
			run2 = dac(r2);
		}
		tri1 = t1 < 0.5f ? 4.f * t1 - 1.f : 3.f - 4.f * t1;
		tri2 = t2 < 0.5f ? 4.f * t2 - 1.f : 3.f - 4.f * t2;
		const bool now = tri1 > tri2;
		if (now != above) {
			above = now;
			held = tri1;
			owed = true;
			rate += kSlow * sr;
		}
		// ours: under 0.8 of `chaos` a strike waits for the next turn of the note, so that the rings, twenty turns
		// long, add up in phase and the peaks sound where they stand; above, it falls when it falls, as in the box
		turn += hz * isr * (sm[0] > 0.72f ? 2.f : 1.f);  // fast, twice a turn
		const bool round = turn >= 1.f;
		if (round)
			turn -= std::floor(turn);
		if (owed && (round || sm[1] > 0.8f)) {
			owed = false;
			left[0] = left[1] = 1.f;
		}
		rate -= kSlow * rate;
		// a pulse a seventh of a turn long; closer together, they are smaller
		float y[2];
		for (int i = 0; i < 2; i++) {
			const float d = 7.f * f[i] * isr, w = std::min(left[i], d) / d;
			left[i] = std::max(0.f, left[i] - d);
			const float many = 9.f * rate / f[i];
			const float bent = clampf(1.f + 0.5f * sm[4] * softClip(0.7f * was[i]), 0.4f, 1.8f);
			y[i] = p[i].step(11.f * w / (1.f + many), std::min(g[i] * bent, 3.f));
			was[i] = p[i].two;
		}
		float o = dc.process(y[0] - y[1]);
		if (!std::isfinite(o)) {
			reset();
			return 0.f;
		}
		loud = std::max(std::fabs(o), loud * fall);
		o *= 4.6f / std::max(loud, 0.5f);
		return 4.6f * softClip(o * (1.f / 4.6f));
	}
};

}  // namespace blippoo
}  // namespace moteurs
