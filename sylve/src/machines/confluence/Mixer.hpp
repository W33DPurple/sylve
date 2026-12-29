#pragma once
// CONFLUENCE, the mixer: a strip a deck and one for the session, the crossfader, what the headphones
// hear. Audio thread, a sample at a time. Pure C++ (tests/moteurs/confluence.cpp).
//
// THE EQUALISER is an isolator: three bands cut by Linkwitz-Riley filters of 24 dB an octave (220 and
// 2500 Hz), each from nothing at all to +6 dB, and their sum is flat. All the strips go through the
// same filters all the time: two decks on the same kick stay in phase, whatever their knobs say.
//
// THE FILTER is one knob: to the left what is above goes, to the right what is below. In the middle
// it is not there.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace confluence {

constexpr int kStrips = 5;  // the four decks, then the session
constexpr int kSession = 4;

/// Two poles, trapezoidal: all its outputs at once.
struct Svf {
	float a = 0.f, b = 0.f;  // its state
	float lp = 0.f, bp = 0.f, hp = 0.f;
	void run(float x, float g, float k) {
		const float d = 1.f / (1.f + g * (g + k));
		hp = (x - (g + k) * a - b) * d;
		const float v = g * hp;
		bp = v + a, a = bp + v;
		const float w = g * bp;
		lp = w + b, b = lp + w;
	}
	void clear() { a = b = lp = bp = hp = 0.f; }
};

/// The knob of a band, 0..1: 0 nothing, 0.5 as it is, 1 +6 dB.
inline float bandGain(float v) {
	if (v <= 0.f) return 0.f;
	if (v >= 0.5f) return std::pow(10.f, (v - 0.5f) * 2.f * 6.f / 20.f);
	const float u = v * 2.f;  // -26 dB half way, then to nothing
	return u * u * (0.2f + 0.8f * u * u * u) / 1.f;
}
/// The fader of a strip, 0..1: 1 as it is, 0.5 about -10 dB, 0 nothing.
inline float faderGain(float v) { return v <= 0.f ? 0.f : v >= 1.f ? 1.f : std::pow(v, 1.7f); }
inline float dbGain(float db) { return std::pow(10.f, db / 20.f); }

enum Side : uint8_t { SIDE_A, SIDE_THRU, SIDE_B };

/// What the crossfader leaves of a side. `x` 0..1 (0: A alone), `curve` 0..1: an even blend, then both full in the middle, then a cut.
inline float crossGain(int side, float x, float curve) {
	if (side == SIDE_THRU) return 1.f;
	const float away = side == SIDE_A ? x : 1.f - x;  // 0 its own end, 1 the other one
	if (away <= 0.f) return 1.f;
	if (away >= 1.f) return 0.f;
	const float even = std::cos(away * 1.57079633f);
	const float full = away <= 0.5f ? 1.f : std::cos((away - 0.5f) * 3.14159265f);
	const float cut = away <= 0.94f ? 1.f : (1.f - away) / 0.06f;
	return curve <= 0.5f ? even + (full - even) * curve * 2.f : full + (cut - full) * (curve - 0.5f) * 2.f;
}

struct Strip {
	// what the hand sets
	float trim = 0.f;     // dB, by hand
	float level = 0.f;    // dB, by the loudness of the piece
	float low = 0.5f, mid = 0.5f, high = 0.5f;
	bool killLow = false, killMid = false, killHigh = false;
	float filter = 0.f;   // -1..1
	float reso = 0.3f;
	float fader = 1.f;
	uint8_t side = SIDE_THRU;
	bool cue = false;     // in the headphones, before the fader

	float peak = 0.f;     // after the fader, falling
	float preL = 0.f, preR = 0.f;  // before the fader: the headphones

	struct Ear {
		Svf l1, l2, h1, h2;      // at the first cut
		Svf m1, m2, t1, t2;      // at the second one
		Svf c1;                  // the lows through the second cut, all of them: the phase of the others
		Svf f1, f2;              // the filter: its low-pass side, its high-pass side
		void clear() { for (Svf* s : {&l1, &l2, &h1, &h2, &m1, &m2, &t1, &t2, &c1, &f1, &f2}) s->clear(); }
	} ear[2];
	float rate = 48000.f, g1 = 0.f, g2 = 0.f;
	float gl = 1.f, gm = 1.f, gh = 1.f, gain = 1.f, fade = 1.f;  // as they are now, following
	// (lot 30) Each side of the filter has its own: one filter that changed from low-pass to high-pass
	// while it was fully in jumped, its cutoff still at the other end (a click at -24 dBFS).
	float wetL = 0.f, fgL = 0.f, wetH = 0.f, fgH = 0.f, fk = 1.4f, slow = 0.f;
	float toL = 1.f, toM = 1.f, toH = 1.f, toG = 1.f, toF = 1.f, toWetL = 0.f, toFgL = 0.1f, toWetH = 0.f, toFgH = 0.1f;
	int count = 0;

	void setRate(float r) {
		rate = r;
		g1 = std::tan(3.14159265f * 220.f / r), g2 = std::tan(3.14159265f * 2500.f / r);
		slow = 1.f - std::exp(-1.f / (0.004f * r));
		for (Ear& e : ear) e.clear();
	}
	/// `cross`: what the crossfader leaves of it.
	void aims(float cross) {
		toL = killLow ? 0.f : bandGain(low), toM = killMid ? 0.f : bandGain(mid), toH = killHigh ? 0.f : bandGain(high);
		toG = dbGain(trim + level), toF = faderGain(fader) * cross;
		const float f = std::max(-1.f, std::min(1.f, filter)), a = std::fabs(f);
		const bool on = a > 0.02f, below = f < 0.f;
		toWetL = on && below ? 1.f : 0.f, toWetH = on && !below ? 1.f : 0.f;
		if (on) {
			const float u = (a - 0.02f) / 0.98f;
			const float hz = below ? 20000.f * std::pow(70.f / 20000.f, u) : 25.f * std::pow(9000.f / 25.f, u);
			(below ? toFgL : toFgH) = std::tan(3.14159265f * std::min(0.45f, hz / rate));
		}
		fk = 1.414f - 1.15f * std::max(0.f, std::min(1.f, reso));
	}
	void process(float& l, float& r, float cross) {
		if (--count <= 0) count = 16, aims(cross);
		gl += slow * (toL - gl), gm += slow * (toM - gm), gh += slow * (toH - gh);
		gain += slow * (toG - gain), fade += slow * (toF - fade);
		wetL += slow * (toWetL - wetL), fgL += slow * (toFgL - fgL), wetH += slow * (toWetH - wetH), fgH += slow * (toFgH - fgH);
		constexpr float k = 1.41421356f;
		float x[2] = {l * gain, r * gain};
		for (int c = 0; c < 2; c++) {
			Ear& e = ear[c];
			e.l1.run(x[c], g1, k), e.l2.run(e.l1.lp, g1, k);
			e.h1.run(x[c], g1, k), e.h2.run(e.h1.hp, g1, k);
			e.m1.run(e.h2.hp, g2, k), e.m2.run(e.m1.lp, g2, k);
			e.t1.run(e.h2.hp, g2, k), e.t2.run(e.t1.hp, g2, k);
			e.c1.run(e.l2.lp, g2, k);
			const float lows = e.c1.lp - k * e.c1.bp + e.c1.hp;  // what the two halves of the second cut make together
			float y = gl * lows + gm * e.m2.lp + gh * e.t2.hp;
			if (wetL > 1e-4f || toWetL > 0.f) e.f1.run(y, fgL, fk), y += wetL * (e.f1.lp - y);
			else e.f1.clear();
			if (wetH > 1e-4f || toWetH > 0.f) e.f2.run(y, fgH, fk), y += wetH * (e.f2.hp - y);
			else e.f2.clear();
			x[c] = y;
		}
		preL = x[0], preR = x[1];
		l = x[0] * fade, r = x[1] * fade;
		const float m = std::max(std::fabs(l), std::fabs(r));
		peak = m > peak ? m : peak * 0.99985f + 1e-20f;
	}
};

}  // namespace confluence
