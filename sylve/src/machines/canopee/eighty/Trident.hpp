#pragma once
// (2026-12-25, moteurs 5) TRIDENT: the brass of the Korg Trident (1980). Documented
// (ref/moteurs/trident/SOURCES.md): sixteen and eight feet of every note, an amplifier each,
// into ONE low-pass (SSM2044) for the whole keyboard, with one envelope; Trigger Select says
// whether a note added to a chord held starts it again (MULTI) or not (SINGLE); a flanger of
// its own. So a chord opens like one instrument. Est.: the shape of the two registers, the
// spread, the flanger's sweep, the cut-off that follows the last note.
#include "Common.hpp"

namespace eighty {

struct Trident {
	enum { LOW16, HIGH8, TRIG, GROWL, SPREAD, FLANGE, FL_RATE };
	racine::basse::Osc a, b, c;
	float inc[3] = {}, g16 = 0.7f, g8 = 0.7f, w = 0.5f;
	void reset() {
		a.reset();
		b.reset(0.41f);
		c.reset(0.77f);
	}
	void free(float x, float y, float z) {  // (lot 26) as MEMORY's
		a.reset(x);
		b.reset(y);
		c.reset(z);
	}
	void slow(const In& in) {
		const float d = 0.16f * in.q[SPREAD] * in.q[SPREAD] + 0.004f;
		inc[0] = clamp(0.5f * in.inc, 0.f, 0.4f);
		inc[1] = clamp(in.inc * exp2(d / 12.f), 0.f, 0.4f);
		inc[2] = clamp(in.inc * exp2(-d / 12.f), 0.f, 0.4f);
		g16 = in.q[LOW16], g8 = in.q[HIGH8];
		w = clamp(0.36f + 0.25f * in.lfo, 0.08f, 0.92f);
	}
	float next() {
		return 0.46f * (g16 * a.process(inc[0], 0.55f, 0.f, 0.5f, w) + g8 * (b.process(inc[1], 0.8f, 0.f, 0.f, 0.5f) + c.process(inc[2], 0.8f, 0.f, 0.f, 0.5f)));
	}
};

/// What the notes share: the envelope and the low-pass, a side each, then the flanger.
struct TridentBox {
	static constexpr int kSize = 2048;  // 10 ms at 192 kHz
	float s[2][4] = {}, buf[2][kSize] = {}, g = 0.1f, gTo = 0.1f, k = 0.f, kTo = 0.f, drive = 1.f, driveTo = 1.f, sr = 48000.f;
	float ph = 0.f, tap = 100.f, tapTo = 100.f, wet = 0.f, wetTo = 0.f, last[2] = {}, note = 60.f, noteTo = 60.f;
	int at = 0;
	void setSampleRate(float rate) {
		sr = rate;
		reset();
	}
	void reset() {
		for (int i = 0; i < 2; i++) {
			s[i][0] = s[i][1] = s[i][2] = s[i][3] = last[i] = 0.f;
			for (float& x : buf[i])
				x = 0.f;
		}
	}
	void set(const float* q, float cutHz, float reso, float dt) {
		gTo = racine::basse::warp(cutHz, sr);
		kTo = 3.9f * reso;
		driveTo = 0.7f + 3.f * q[Trident::GROWL] * q[Trident::GROWL];
		ph += (0.05f * exp2(6.f * q[Trident::FL_RATE])) * dt;
		ph -= std::floor(ph);
		wetTo = q[Trident::FLANGE];
		tapTo = clamp(sr * 0.001f * (0.5f + 4.2f * (0.5f - 0.5f * sine(ph + 0.25f))), 2.f, static_cast<float>(kSize - 4));
	}
	void glide() {
		g += 0.06f * (gTo - g);
		k += 0.06f * (kTo - k);
		drive += 0.01f * (driveTo - drive);
		wet += 0.002f * (wetTo - wet);
		tap += 0.01f * (tapTo - tap);
		at = (at + 1) & (kSize - 1);
	}
	float process(int side, float x) {
		float* z = s[side];
		const float A = 1.f / (1.f + g), G = g * A;
		const float S = A * (z[3] + G * (z[2] + G * (z[1] + G * z[0])));
		float u = (x * drive * (1.f + 0.35f * k) - k * S) / (1.f + k * G * G * G * G);
		u = 1.8f * sat(u * (1.f / 1.8f));
		for (int i = 0; i < 4; i++) {
			const float v = (u - z[i]) * G, y = v + z[i];
			z[i] = y + v;
			u = y;
		}
		u /= 0.6f + 0.4f * drive;
		const float back = side ? tap * 1.13f : tap;
		const int i = static_cast<int>(back);
		const float f = back - static_cast<float>(i);
		buf[side][at] = u + 0.62f * wet * last[side];
		const float p = buf[side][(at - i) & (kSize - 1)], n = buf[side][(at - i - 1) & (kSize - 1)];
		last[side] = p + f * (n - p);
		return u + 0.8f * wet * last[side];
	}
};

}  // namespace eighty
