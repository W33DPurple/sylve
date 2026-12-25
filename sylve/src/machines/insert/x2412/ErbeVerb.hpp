#pragma once
// (lot 2412, moteurs) ERBE: a reverb with no program, every dimension on a
// continuous encoder, after the Make Noise / soundhack Erbe-Verb (Tom Erbe).
// Played by Core's buses (core/SharedFx.hpp) and as an insert (X2412.hpp).
// Free of <rack.hpp>; process() allocates nothing.
//
// What the manual gives (ref/moteurs/erbeverb/SOURCES.md):
//   SIZE     a volume, from a coffin (35 cubic feet) to the heavens (9.3 million
//            cubic feet), without a step
//   PRE-DLY  7 to 500 ms, whatever the size; moved, it bends the pitch
//   DECAY    the gain of the reflections, 0 to 120 %: for ever at 100 %, over it
//            the sound builds up
//   ABSORB   at its left no diffusion and no damping (echoes); at 10 o'clock all
//            of the diffusion, no damping; then the damping up to its right
//   DEPTH    the centre: nothing moves; to the left every wall moves in a cycle
//            (a chorus of many phases); to the right they move at random
//   SPEED    of that motion
//   TILT     lows +12 .. -12 dB against highs -24 .. +24 dB, flat in the middle
//   REVERSE  the pre-delay read backwards, 42 to 500 ms
// (est.), the module's inside is not published: eight delay lines in a loop,
// their lengths from the side of a cube of that volume at 343 m/s, a rotation
// that turns from none (eight echoes) to the full mix with ABSORB (it keeps the
// energy at every angle: nothing gained, nothing lost), the ceiling of the loop.
//
// Held whatever DECAY: each line passes a curve that is a straight line up to
// 3.5 V and never gives more than 7 V, so a gain of 1.2 fills up and stays there;
// before that, over 98 % the gain comes back towards 1 as the loop fills up (its
// level measured over 0.1 s), so it stays a sound and not a square wave; a
// high-pass at 10 Hz in each line keeps the constant part out of it. SIZE and
// PRE-DLY slide the reading points (a tape's bend), they never jump.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ins24 {

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

/// What comes back in a loop (1 = 5 V): straight under 0.7, bent to 1.4 at most
/// (its slope goes on unbroken).
inline float holdLoop(float x) {
	const float a = x < 0.f ? -x : x;
	if (a <= 0.7f)
		return x;
	const float o = a - 0.7f, y = 0.7f + 0.7f * o / (0.7f + o);
	return x < 0.f ? -y : y;
}

/// Their levels: within 2 dB of the PLATE of Core's buses on bursts and on a
/// chord held, at the defaults (tests/moteurs/reverbes.cpp).
constexpr float kErbeLevel = 0.6f, kStationLevel = 0.32f;

struct ErbeSet {
	float size = 0.6f, decay = 0.72f, pre = 0.05f, absorb = 0.45f, depth = 0.5f, speed = 0.3f, tilt = 0.5f;  // 0..1; depth and tilt: 0.5 = none
	bool reverse = false;
};

struct Erbe {
	static constexpr int kL = 8;
	static constexpr float kMaxPre = 0.5f;
	/// The side of the cube, seconds of sound: 35 .. 9.3e6 cubic feet (0.0283168 m3 each).
	static float side(float size) {
		const float v = 35.f * 0.0283168f * std::exp2(18.0195f * clamp01(size));  // log2(9.3e6 / 35)
		return std::cbrt(v) / 343.f;
	}
	static constexpr float kRatio[kL] = {0.571f, 0.673f, 0.761f, 0.853f, 0.967f, 1.091f, 1.213f, 1.373f};
	static float decayGain(float d) { return 1.2f * clamp01(d); }

	std::vector<float> line[kL], pre;
	int cap = 0, preCap = 0, w = 0, pw = 0;
	float sr = 48000.f;
	float lenTo = 100.f, len = -1.f, preLen = -1.f, gain = 0.f, full = 0.f, fullC = 0.f, turnC = 0.7071f, turnS = 0.7071f, dampC = 1.f, turnTo = -1.f, dampTo = 1.f;
	float lp[kL] = {}, hp[kL] = {}, mod[kL] = {}, aim[kL] = {}, moved[kL] = {};
	float hpC = 0.f, tiltL[2] = {}, tiltH[2] = {}, tlG = 1.f, thG = 1.f, tlC = 0.f, thC = 0.f;
	float phase = 0.f, revPh = 0.f, revLen = 0.f, revMix = 0.f;
	int count = 0;
	uint32_t rng = 0xE4BE0001u;

	/// The memory for rates up to `top` (never on the audio thread).
	void prepare(float top) {
		const int need = static_cast<int>((side(1.f) * kRatio[kL - 1] + 0.012f) * top) + 16;
		const int needPre = static_cast<int>(2.f * kMaxPre * top) + 64;
		if (need > cap) {
			cap = need;
			for (auto& l : line)
				l.assign(static_cast<size_t>(cap), 0.f);
		}
		if (needPre > preCap) {
			preCap = needPre;
			pre.assign(static_cast<size_t>(preCap), 0.f);
		}
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		prepare(sr);
		hpC = 1.f - std::exp(-6.2831853f * 10.f / sr);
		fullC = 1.f / (0.1f * sr);
		tlC = 1.f - std::exp(-6.2831853f * 250.f / sr);
		thC = 1.f - std::exp(-6.2831853f * 2500.f / sr);
		reset();
	}
	void reset() {
		for (auto& l : line)
			std::fill(l.begin(), l.end(), 0.f);
		std::fill(pre.begin(), pre.end(), 0.f);
		w = pw = 0;
		len = preLen = turnTo = -1.f;
		for (int i = 0; i < kL; i++)
			lp[i] = hp[i] = mod[i] = aim[i] = moved[i] = 0.f;
		tiltL[0] = tiltL[1] = tiltH[0] = tiltH[1] = 0.f;
		phase = revPh = revMix = full = 0.f;
		count = 0;
	}
	float bi() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(static_cast<int32_t>(rng)) * (1.f / 2147483648.f);
	}
	/// Seconds the tail takes to fall 60 dB at these settings (0: never).
	static float tailSeconds(const ErbeSet& p) {
		const float g = decayGain(p.decay);
		return g >= 0.985f ? 0.f : 60.f / (-20.f * std::log10(std::max(g, 0.01f))) * side(p.size) + 1.f;
	}
	static float cubic(const std::vector<float>& b, int cap, int w, float d) {
		const int i = static_cast<int>(d);
		const float f = d - static_cast<float>(i);
		int a = w - i;
		if (a < 0)
			a += cap;
		const int p = a + 1 >= cap ? a + 1 - cap : a + 1, q = a - 1 < 0 ? a - 1 + cap : a - 1, r = a - 2 < 0 ? a - 2 + cap : a - 2;
		const float x0 = b[static_cast<size_t>(p)], x1 = b[static_cast<size_t>(a)], x2 = b[static_cast<size_t>(q)], x3 = b[static_cast<size_t>(r)];
		const float c1 = 0.5f * (x2 - x0), c2 = x0 - 2.5f * x1 + 2.f * x2 - 0.5f * x3, c3 = 0.5f * (x3 - x0) + 1.5f * (x1 - x2);
		return ((c3 * f + c2) * f + c1) * f + x1;
	}
	/// The reverb alone (no dry), volts in and out (5 V the nominal level).
	void process(const ErbeSet& p, float l, float r, float& ol, float& orr) {
		if ((count++ & 15) == 0)
			control(p);
		// SIZE: the walls slide, never faster than a fifth up or an octave down.
		const float want = lenTo;
		if (len < 0.f)
			len = want;
		const float slew = 1.f / (0.12f * sr);
		len += std::min(std::max((want - len) * slew, -0.35f), 0.35f);
		// PRE-DLY, forwards or backwards.
		const float preWant = (0.007f + 0.493f * clamp01(p.pre)) * sr;
		if (preLen < 0.f)
			preLen = preWant;
		preLen += std::min(std::max((preWant - preLen) * slew, -0.5f), 0.5f);
		pre[static_cast<size_t>(pw)] = 0.1f * (l + r);
		revMix += ((p.reverse ? 1.f : 0.f) - revMix) * (1.f / (0.03f * sr));
		float x = 0.f;
		if (revMix < 0.999f)
			x = (1.f - revMix) * cubic(pre, preCap, pw, std::max(preLen, 2.f));
		if (revMix > 0.001f) {
			// Two readers going back, half a window apart, each under a sin^2 (they add to 1).
			if (revLen <= 0.f)
				revLen = std::max(preWant, 0.042f * sr);
			float y = 0.f;
			for (int k = 0; k < 2; k++) {
				float h = revPh + 0.5f * static_cast<float>(k);
				h -= std::floor(h);
				const float win = 0.5f - 0.5f * std::cos(6.2831853f * h);
				y += win * cubic(pre, preCap, pw, std::min(2.f * h * revLen + 2.f, static_cast<float>(preCap - 4)));
			}
			x += revMix * y;
			revPh += 1.f / revLen;
			if (revPh >= 1.f) {  // a new length where one of the readers is shut
				revPh -= 1.f;
				revLen = std::max(preWant, 0.042f * sr);
			}
		}
		if (++pw >= preCap)
			pw = 0;
		gain += (decayGain(p.decay) - gain) * (1.f / (0.02f * sr));
		// The eight walls.
		float s[kL];
		const float top = static_cast<float>(cap - 4);
		for (int i = 0; i < kL; i++) {
			mod[i] += moved[i];
			s[i] = cubic(line[i], cap, w, std::min(std::max(len * kRatio[i] + mod[i], 2.f), top));
		}
		ol = 0.5f * (s[0] - s[2] + s[4] - s[6] + 0.5f * (s[1] + s[5]));
		orr = 0.5f * (s[1] - s[3] + s[5] - s[7] + 0.5f * (s[0] + s[4]));
		float e = 0.f;
		for (float v : s)
			e += v * v;
		full += fullC * (0.125f * e - full);
		float g = gain;
		if (g > 0.98f) {  // full at 0.35 (1.75 V RMS a line)
			const float room = std::max(1.f - full * (1.f / (0.35f * 0.35f)), -1.f);
			if (g > 1.f)
				g = 1.f + (g - 1.f) * std::max(room, 0.f);
			if (room < 0.f)
				g = std::max(0.98f, g + 0.02f * room);
		}
		turnRow(s, 1);
		turnRow(s, 2);
		turnRow(s, 4);
		static const float kIn[kL] = {1.f, 1.f, -1.f, 1.f, 1.f, -1.f, 1.f, -1.f};
		for (int i = 0; i < kL; i++) {
			lp[i] += dampC * (s[i] - lp[i]);
			hp[i] += hpC * (lp[i] - hp[i]);
			line[i][static_cast<size_t>(w)] = holdLoop(g * (lp[i] - hp[i])) + 0.35f * kIn[i] * x;
		}
		if (++w >= cap)
			w = 0;
		// TILT, on what is heard only.
		float* out[2] = {&ol, &orr};
		for (int c = 0; c < 2; c++) {
			float& y = *out[c];
			tiltL[c] += tlC * (y - tiltL[c]);
			tiltH[c] += thC * (y - tiltH[c]);
			y = 5.f * (tlG * tiltL[c] + (tiltH[c] - tiltL[c]) + thG * (y - tiltH[c]));
		}
	}

private:
	void turnRow(float* s, int step) const {
		for (int i = 0; i < kL; i++)
			if (!(i & step)) {
				const float a = s[i], b = s[i + step];
				s[i] = turnC * a + turnS * b;
				s[i + step] = turnC * b - turnS * a;
			}
	}
	/// Every 16 samples: the angle of the mix, the damping, the walls' motion.
	void control(const ErbeSet& p) {
		lenTo = side(p.size) * sr;
		const float a = clamp01(p.absorb);
		const float dif = std::min(a / 0.33f, 1.f);  // 10 o'clock is a third of the travel
		const float damp = std::max(0.f, (a - 0.33f) / 0.67f);
		const float ang = 0.78539816f * dif, hz = 20000.f * std::exp2(-5.3f * damp);
		const float dc = damp <= 0.f ? 1.f : 1.f - std::exp(-6.2831853f * std::min(hz, 0.45f * sr) / sr);
		if (turnTo < 0.f) {
			turnTo = ang;
			dampC = dc;
		}
		const float k = std::min(1.f, 16.f / (0.03f * sr));
		turnTo += (ang - turnTo) * k;
		dampC += (dc - dampC) * k;
		turnC = std::cos(turnTo);
		turnS = std::sin(turnTo);
		// The level kept as it tilts (est.): 7 dB off with the lows up, 16 dB with the highs.
		const float tt = 2.f * clamp01(p.tilt) - 1.f, even = tt < 0.f ? 7.f * tt : -16.f * tt;
		const float tl = std::pow(10.f, (-12.f * tt + even) / 20.f), th = std::pow(10.f, (24.f * tt + even) / 20.f);
		tlG += (tl - tlG) * k;
		thG += (th - thG) * k;
		const float d = 2.f * clamp01(p.depth) - 1.f;
		const float hzMod = 0.05f * std::exp2(7.f * clamp01(p.speed));  // 0.05 .. 6.4 Hz (est.)
		phase += 16.f * hzMod / sr;
		phase -= std::floor(phase);
		// The motion's reach: up to 4 ms, less in a small room (a third of a wall), less when fast.
		const float reach = std::min(0.004f * sr, 0.3f * len * kRatio[0]) * d * d / (1.f + 0.35f * hzMod);
		for (int i = 0; i < kL; i++) {
			float to = 0.f;
			if (d < -0.02f)
				to = reach * std::sin(6.2831853f * (phase + static_cast<float>(i) / kL));
			else if (d > 0.02f) {
				if (bi() > 1.f - 2.f * 16.f * 2.f * hzMod / sr)
					aim[i] = bi();
				to = reach * aim[i];
			}
			const float glide = d > 0.02f ? std::min(1.f, 16.f * 12.f * hzMod / sr) : k;
			moved[i] = (to - mod[i]) * glide / 16.f;
		}
	}
};

}  // namespace ins24
