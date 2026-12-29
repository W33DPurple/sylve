#pragma once
// (2026-12-25, lot 2412 moteurs 4) MEMORY: a voice of the Memorymoog (1982). Documented
// (ref/moteurs/memorymoog/SOURCES.md): three oscillators a voice (saw, triangle, pulse),
// their mixer into a ladder filter that distorts when the three are up; the third one can
// go slow, off the mixer, and modulate its own voice (the pitch and the width of the two
// others, the filter), at the audio rate too. Est.: the depths, the head of the ladder,
// LOW at 0.7 Hz and a little apart from voice to voice, the detunings.
#include "Common.hpp"

namespace eighty {

struct Memory {
	enum { WAVE, DETUNE, OSC3, DRIVE, V_FREQ, V_WIDTH, V_FILT };
	racine::basse::Osc a, b, c;
	float slowPh = 0.f, incSlow = 0.f, inc[3] = {}, saw = 1.f, tri = 0.f, pul = 0.f, drive = 1.f, vf = 0.f, vw = 0.f, vc = 0.f, width = 0.5f;
	float third = 1.f, mod = 0.f, bend = 0.f;  // bend: octaves for the filter, this sample
	bool low = false;
	// The third oscillator on the note moves the pitch, the width and the filter in step with it:
	// up to 1 V of direct current (tests/moteurs/memory_continu.cpp). Taken off after the ladder, as
	// far as it modulates; not at all with LOW or with the three at 0.
	racine::basse::Dc dc;
	float dcOff = 0.f;
	float s[4] = {};
	void reset() {
		a.reset();
		b.reset(0.37f);
		c.reset(0.71f);
		s[0] = s[1] = s[2] = s[3] = 0.f;
		mod = bend = 0.f;
		dc.reset();
	}
	/// (lot 26) The three oscillators never stop: a note finds them where they are.
	void free(float x, float y, float z) {
		a.reset(x);
		b.reset(y);
		c.reset(z);
		slowPh = x;
	}
	void slow(const In& in) {
		static constexpr float kThird[7] = {0.f, -24.f, -12.f, 0.f, 7.f, 12.f, 19.f};
		const int w = static_cast<int>(in.q[WAVE] + 0.5f), o = static_cast<int>(in.q[OSC3] + 0.5f);
		saw = w == 0 ? 1.f : (w == 2 ? 0.65f : 0.f);
		pul = w == 1 ? -0.9f : (w == 2 ? -0.6f : 0.f);
		tri = w == 3 ? 1.5f : 0.f;
		low = o == 0;
		const float cents = 0.22f * in.q[DETUNE] * in.q[DETUNE] + 0.015f;  // semitones
		inc[0] = clamp(in.inc * exp2(-0.5f * cents / 12.f), 0.f, 0.4f);
		inc[1] = clamp(in.inc * exp2(0.5f * cents / 12.f), 0.f, 0.4f);
		inc[2] = clamp(in.inc * exp2(kThird[o > 6 ? 6 : o] / 12.f), 0.f, 0.4f);
		incSlow = 0.7f * (1.f + 0.13f * sine(in.hz * 0.0137f)) * exp2(3.f * in.lfo) / in.sr;
		third = low ? 0.f : 1.f;
		drive = 0.8f + 3.2f * in.q[DRIVE] * in.q[DRIVE];
		vf = low ? 0.03f * in.q[V_FREQ] * in.q[V_FREQ] : 0.85f * in.q[V_FREQ] * in.q[V_FREQ];
		vw = 0.44f * in.q[V_WIDTH];
		vc = (low ? 2.5f : 3.f) * in.q[V_FILT];
		dc.setSampleRate(in.sr);
		dcOff = low ? 0.f : clamp(20.f * (in.q[V_FREQ] + in.q[V_WIDTH] + in.q[V_FILT]), 0.f, 1.f);
	}
	float next() {
		// one sample late; around its middle, so that the pitch stays the note
		const float w = clamp(width + vw * mod, 0.04f, 0.96f), k = 1.f + vf * mod;
		const float x = a.process(inc[0] * k, saw, tri, pul, w) + b.process(inc[1] * k, saw, tri, pul, w);
		float y = x;
		if (low) {
			slowPh += incSlow;
			slowPh -= slowPh >= 1.f ? 1.f : 0.f;
			mod = racine::basse::triangle(slowPh);
		}
		else {
			y += third * c.process(inc[2], saw, tri, pul, 0.5f);
			mod = racine::basse::triangle(c.t);
		}
		bend = vc * mod;
		return 0.42f * y;
	}
	/// Its own filter: the ladder, driven; g = tan(pi f / sr), k 0..4.
	float ladder(float x, float g, float k) {
		const float G = g / (1.f + g), A = 1.f / (1.f + g);
		const float S = A * (s[3] + G * (s[2] + G * (s[1] + G * s[0])));
		float u = (drive * x - k * S) / (1.f + k * G * G * G * G);
		u = 1.3f * sat(u * (1.f / 1.3f));
		for (int i = 0; i < 4; i++) {
			const float v = (u - s[i]) * G, y = v + s[i];
			s[i] = y + v;
			u = i == 1 ? 1.6f * sat(y * (1.f / 1.6f)) : y;
		}
		u *= (1.f + 0.4f * k) / (0.55f + 0.45f * drive);
		return u + dcOff * (dc.process(u) - u);
	}
};

}  // namespace eighty
