#pragma once
// (lot 2412, moteurs) BLACKHL: a reverb larger than a place, after the
// Blackhole of Eventide. A type of Core's buses (core/SharedFx.hpp) and an
// insert. Pure, nothing allocated in process().
//
// What the guides give (ref/moteurs/blackhole/SOURCES.md):
//   GRAVITY  to the right a regular decay, from very dense to very long; to the
//            left the inverse decay, near a reverse reverb
//   SIZE     very small to very large
//   PRE-DLY  0 to 2000 ms
//   LOW, HIGH  shelves of the tail at 350 Hz and 2000 Hz
//   MOTION   the modulation of the tail; it stops in Infinite and Freeze
//   FEEDBK   around the whole reverb, then INFINITE (the tail stays, the sound
//            still enters), then FREEZE (nothing enters)
// (est.), the inside is not published: six all-passes, eight lines in a loop
// mixed by a Hadamard matrix, 32 taps whose weight rises for the inverse decay,
// every length and range. ERBE is a room whose walls move and VALHALLA a hall;
// this one swells, and never has early echoes.
#include "Parts.hpp"

namespace ins25 {

constexpr float kHoleLevel = 0.7f;  // by the 224's plate and ERBE on a chord
struct HoleSet {
	float gravity = 0.72f, size = 0.6f, feedback = 0.f, motion = 0.35f, pre = 0.f, low = 0.5f, high = 0.5f;  // 0..1, 0.5 = flat / the turn
};

struct Hole {
	static constexpr int kL = 8, kTaps = 32, kEvery = 16;
	static constexpr float kMaxPre = 2.f, kWave = 3.f;
	static constexpr float kLen[kL] = {0.0817f, 0.0973f, 0.1129f, 0.1291f, 0.1453f, 0.1637f, 0.1811f, 0.1999f};
	static constexpr float kDif[6] = {0.0071f, 0.0113f, 0.0173f, 0.0239f, 0.0331f, 0.0457f};
	Line dif[2][6], line[kL], pre, wave[2];
	float sr = 48000.f, lp[kL] = {}, hp[kL] = {}, mod[kL] = {}, aim[kL] = {}, step[kL] = {}, scale = -1.f, scaleTo = 1.f, preAt = -1.f, g = 0.f, gTo = 0.f, inv = -1.f, invTo = 0.f, open = 1.f, openTo = 1.f, fb = 0.f, fbTo = 0.f, loop[2] = {}, sL[2] = {}, sH[2] = {}, lowG = 1.f, highG = 1.f, damp = 0.6f;
	float tapAt[kTaps] = {}, tapG[kTaps] = {}, tapD[kTaps] = {}, tapGD[kTaps] = {}, turned = 0.f, loC = 0.f, hiC = 0.f, hpC = 0.f, full = 0.f;
	int count = 0;
	bool sliding = false;
	Rng rng;

	/// The memory for rates up to `top` (never on the audio thread).
	void prepare(float top) {
		pre.prepare(static_cast<int>(kMaxPre * top) + 8);
		for (int c = 0; c < 2; c++) {
			wave[c].prepare(static_cast<int>(kWave * top) + 8);
			for (int i = 0; i < 6; i++)
				dif[c][i].prepare(static_cast<int>(kDif[i] * (c ? 1.09f : 1.f) * top) + 8);
		}
		for (int i = 0; i < kL; i++)
			line[i].prepare(static_cast<int>((kLen[i] * 2.f + 0.01f) * top) + 8);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		prepare(sr);
		loC = 1.f - std::exp(-6.2831853f * 350.f / sr);
		hiC = 1.f - std::exp(-6.2831853f * 2000.f / sr);
		hpC = 1.f - std::exp(-6.2831853f * 15.f / sr);
		reset();
	}
	void reset() {
		pre.clear();
		for (int c = 0; c < 2; c++) {
			wave[c].clear();
			for (Line& l : dif[c])
				l.clear();
			loop[c] = sL[c] = sH[c] = 0.f;
		}
		for (int i = 0; i < kL; i++) {
			line[i].clear();
			lp[i] = hp[i] = mod[i] = aim[i] = step[i] = 0.f;
		}
		scale = preAt = inv = -1.f;
		g = fb = full = turned = 0.f;
		for (int i = 0; i < kTaps; i++)
			tapAt[i] = tapG[i] = tapD[i] = tapGD[i] = 0.f;
		sliding = false;
		open = 1.f;
		count = 0;
	}
	static bool infinite(const HoleSet& p) { return p.feedback > 0.9f; }
	static bool frozen(const HoleSet& p) { return p.feedback > 0.97f; }
	/// The time a regular decay takes to fall 60 dB, s.
	static float rt(const HoleSet& p) {
		const float x = clamp01(2.f * p.gravity - 1.f);
		return 0.6f * std::exp2(6.06f * x);  // 0.6 .. 40 s
	}
	static float scaleOf(const HoleSet& p) { return 0.1f * std::exp2(4.32f * clamp01(p.size)); }  // x0.1 .. x2
	/// Seconds the tail takes to fall 60 dB (0: never).
	static float tailSeconds(const HoleSet& p) {
		if (infinite(p) || p.feedback > 0.8f)
			return 0.f;
		const float one = p.gravity >= 0.5f ? rt(p) : kWave;
		return 2.f + one * (1.f + 3.f * p.feedback);
	}
	/// The reverb alone, volts.
	void process(const HoleSet& p, float l, float r, float& ol, float& orr) {
		if (count == 0)
			control(p);
		count = count + 1 >= kEvery ? 0 : count + 1;
		const float ease = 1.f / (0.03f * sr);
		scale += clampf((scaleTo - scale) / (0.15f * sr), -4e-6f, 4e-6f);
		preAt += clampf((clamp01(p.pre) * kMaxPre * sr + 1.f - preAt) * (1.f / (0.1f * sr)), -0.5f, 0.5f);
		open += (openTo - open) * ease;
		g += (gTo - g) * ease;
		inv += (invTo - inv) * ease;
		fb += (fbTo - fb) * ease;
		pre.put(0.1f * open * (l + r));
		const float x = preAt > 1.5f ? pre.read(preAt) : 0.1f * open * (l + r);
		const float side = 0.1f * open * (l - r);
		// Round the whole, the inverse decay may gain more than it loses: a level it does not pass.
		turned += (0.5f * (loop[0] * loop[0] + loop[1] * loop[1]) - turned) * 1e-4f;
		const float back = turned > 0.1f ? fb * std::sqrt(0.1f / turned) : fb;
		float in[2] = {x + 0.5f * side + back * loop[0], x - 0.5f * side + back * loop[1]};
		for (int c = 0; c < 2; c++)
			for (int i = 0; i < 6; i++)
				in[c] = dif[c][i].allpass(in[c], std::max(3.f, kDif[i] * (c ? 1.09f : 1.f) * std::min(1.f, scale) * sr), 0.66f);
		// The regular decay.
		float s[kL];
		for (int i = 0; i < kL; i++) {
			mod[i] += step[i];
			s[i] = line[i].read(std::max(2.f, kLen[i] * scale * sr + mod[i]));
		}
		float y[2] = {0.6f * (s[0] - s[3] + s[4] - s[7]), 0.6f * (s[1] - s[2] + s[5] - s[6])};
		float e = 0.f;
		for (int i = 0; i < kL; i++) {
			lp[i] += damp * (s[i] - lp[i]);
			hp[i] += hpC * (lp[i] - hp[i]);
			s[i] = lp[i] - hp[i];
			e += s[i] * s[i];
		}
		full += (0.125f * e - full) * 1e-4f;
		for (int h = 1; h < kL; h <<= 1)
			for (int i = 0; i < kL; i++)
				if (!(i & h)) {
					const float a = s[i], b = s[i + h];
					s[i] = 0.70710678f * (a + b);
					s[i + h] = 0.70710678f * (a - b);
				}
		// Infinite: what enters must find room (the tail gives way as it fills up).
		const float room = full > 0.12f ? std::max(0.97f, 1.f - 0.1f * (full - 0.12f)) : 1.f;
		for (int i = 0; i < kL; i++)
			line[i].put(ins24::holdLoop(g * room * s[i] + 0.3f * (1.f - inv) * in[i & 1]));
		// The inverse decay: taps that grow, and then nothing.
		wave[0].put(in[0]);  // always written: no old sound when GRAVITY comes back to the left
		wave[1].put(in[1]);
		if (inv > 0.001f) {
			if (sliding)
				for (int i = 0; i < kTaps; i++) {
					tapAt[i] += tapD[i];
					tapG[i] += tapGD[i];
				}
			float a = 0.f, b = 0.f;
			for (int i = 0; i < kTaps; i += 2) {
				a += tapG[i] * wave[0].read(tapAt[i]);
				b += tapG[i + 1] * wave[1].read(tapAt[i + 1]);
			}
			y[0] += inv * a;
			y[1] += inv * b;
		}
		loop[0] = ins24::holdLoop(y[1]);
		loop[1] = ins24::holdLoop(y[0]);
		float* out[2] = {&ol, &orr};
		for (int c = 0; c < 2; c++) {
			sL[c] += loC * (y[c] - sL[c]);
			sH[c] += hiC * (y[c] - sH[c]);
			*out[c] = 5.f * (lowG * sL[c] + (sH[c] - sL[c]) + highG * (y[c] - sH[c]));
		}
	}

private:
	void control(const HoleSet& p) {
		scaleTo = scaleOf(p);
		if (scale < 0.f)
			scale = scaleTo;
		if (preAt < 0.f)
			preAt = clamp01(p.pre) * kMaxPre * sr + 1.f;
		invTo = p.gravity < 0.5f ? 1.f : 0.f;
		if (inv < 0.f)
			inv = invTo;
		const bool hold = infinite(p);
		openTo = frozen(p) ? 0.f : 1.f;
		// Held for ever, the lines hold what is there whatever GRAVITY; the way in stays the same.
		const float mean = 0.139f * scaleTo;
		gTo = hold ? 1.f : (p.gravity < 0.5f ? 0.f : std::pow(10.f, -3.f * mean / rt(p)));
		fbTo = hold ? (p.gravity < 0.5f ? 0.93f : 0.f) : 0.62f * clamp01(p.feedback / 0.9f) * (p.gravity < 0.5f ? 1.4f : 1.f);
		const float dTo = hold ? 1.f : 1.f - std::exp(-6.2831853f * std::min(9000.f, 0.4f * sr) / sr);
		damp += (dTo - damp) * 0.02f;
		const float k = std::min(1.f, kEvery / (0.03f * sr));
		lowG += (std::pow(10.f, 1.2f * (clamp01(p.low) - 0.5f)) - lowG) * k;
		highG += (std::pow(10.f, 1.2f * (clamp01(p.high) - 0.5f)) - highG) * k;
		const float m = hold ? 0.f : clamp01(p.motion), hz = 0.15f * std::exp2(4.f * m), reach = 0.0035f * m * m * sr * std::min(1.f, scale);
		for (int i = 0; i < kL; i++) {
			if (rng.uni() < kEvery * hz / sr)
				aim[i] = rng.bi();
			const float to = hold ? mod[i] : reach * aim[i];
			step[i] = clampf((to - mod[i]) * std::min(1.f, kEvery * 6.f * hz / sr) / kEvery, -0.01f, 0.01f);
		}
		if (inv > 0.001f || invTo > 0.f) {
			// To the left end: later and steeper. From 0.15 s to 2.9 s with SIZE.
			const float deep = clamp01(1.f - 2.f * p.gravity), span = std::min(kWave - 0.05f, 0.15f * std::exp2(4.27f * clamp01(p.size))) * sr;
			bool moves = false;
			for (int i = 0; i < kTaps; i++) {
				const float u = (static_cast<float>(i) + 0.5f + 0.35f * std::sin(7.7f * static_cast<float>(i * i))) / kTaps;
				const float to = 2.f + span * u;
				const float w = std::pow(u, 0.5f + 3.f * deep) * (((i >> 1) * 5 + (i & 1)) % 3 == 1 ? -1.f : 1.f);
				const float gain = 0.36f * w * std::sqrt(1.f + 1.f * (0.5f + 3.f * deep));
				if (tapAt[i] <= 0.f) {
					tapAt[i] = to;
					tapG[i] = gain;
				}
				tapD[i] = clampf((to - tapAt[i]) * k / kEvery, -0.45f, 0.45f);
				tapGD[i] = (gain - tapG[i]) * k / kEvery;
				moves = moves || std::fabs(to - tapAt[i]) > 0.01f || std::fabs(gain - tapG[i]) > 1e-4f;
			}
			sliding = moves;
		}
	}
};

struct HoleFx {
	Hole e;
	HoleSet s;
	void setSampleRate(float rate) { e.setSampleRate(rate); }
	void reset() { e.reset(); }
	/// q: GRAVITY, SIZE, FEEDBK, MOTION, AMOUNT, PRE-DLY, LOW, HIGH.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		s.gravity = q[0];
		s.size = q[1];
		s.feedback = q[2];
		s.motion = q[3];
		s.pre = q[5];
		s.low = q[6];
		s.high = q[7];
		float a = 0.f, b = 0.f;
		e.process(s, l, r, a, b);
		const float g = kHoleLevel * clamp01(q[4]);
		l += g * a;
		r += g * b;
	}
};

}  // namespace ins25
