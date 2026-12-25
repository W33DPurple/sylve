#pragma once
// (lot 2512b, effets) ROOM 250: the first digital reverb's way, after the EMT 250
// (Barry Blesser, Karl-Otto Baeder, 1976). The 224, ERBE, BLACKHL are networks
// whose lines feed one another and thicken; here fourteen delays stand side by
// side and never mix: the tail stays open, grainy, and each loop drifts by itself,
// so a held chord turns in it as in a chorus.
//
// The patent, US 4,181,820 (ref/moteurs/emt250/SOURCES.md): a delay before, about
// 15 loops in parallel, some short all-passes, the long ones of 300 ms or more
// with taps; their lengths moved at random; the feedback damped apart in low,
// middle and high; outputs made unlike by delays. (est.): every length, the taps,
// how far and how fast the loops move, the corners (250 Hz, 4 kHz), and three of
// the all-passes put in front. The unit's DELAY, PHASE, CHORUS and ECHO are not
// here: the insert list has them.
#include "NonLin.hpp"

namespace ins27 {

struct Room250Set {
	float decay = 0.5f, low = 0.5f, high = 0.45f, motion = 0.5f, pre = 0.06f, diffuse = 0.45f, tone = 0.6f;
};
constexpr float kRoom250Level = 0.64f;  // on a bus: PLATE's level (measured: drums, bass, chords)

struct Room250 {
	static constexpr int kL = 8, kT = 5, kA = 3, kEvery = 16;
	static constexpr float kPre = 0.2f, kSwing = 0.0024f;
	static constexpr float kLen[kL] = {0.3011f, 0.3137f, 0.3271f, 0.3389f, 0.3529f, 0.3671f, 0.3797f, 0.3931f};
	static constexpr float kAp[kA] = {0.0053f, 0.0089f, 0.0137f};
	Line pre, ap[kA], line[kL];
	float sr = 48000.f, lo[kL] = {}, hi[kL] = {}, g[kL] = {}, gl[kL] = {}, gh[kL] = {}, tapG[kL][kT] = {}, tapF[kL][kT], tapTo[kL][kT] = {}, tOf = -1.f, lowOf = -1.f, highOf = -1.f;
	int tapI[kL][kT] = {};
	double ph[kL][2];
	float mod[kL] = {}, modD[kL] = {}, preAt = -1.f, preTo = 0.f, dif = 0.f, depth = 0.f, depthD = 0.f, level = 1.f, levelTo = 1.f, lp[2] = {}, hp[2] = {}, loC = 0.f, hiC = 0.f, lpC = 1.f, hpC = 0.f;
	int count = 0;
	Room250() {
		Rng r;
		r.s = 0x1976250u;
		for (int i = 0; i < kL; i++)
			for (int t = 0; t < kT; t++)
				tapF[i][t] = (static_cast<float>(t) + 0.15f + 0.7f * r.uni()) / static_cast<float>(kT);
	}
	/// 0.4 to 4.5 s as the levers (est.), then on to the 10 s of SPACE.
	static float seconds(float v) { return expMap(v, 0.4f, 10.f); }
	static float tailSeconds(const Room250Set& s) { return seconds(s.decay) * std::max(1.f, 0.5f * std::exp2(2.f * clamp01(s.low))) + kPre * clamp01(s.pre) + 0.4f; }
	void prepare(float top) {
		pre.prepare(static_cast<int>((kPre + 0.01f) * top) + 8);
		for (int i = 0; i < kA; i++)
			ap[i].prepare(static_cast<int>(kAp[i] * top) + 8);
		for (int i = 0; i < kL; i++)
			line[i].prepare(static_cast<int>((kLen[i] + 2.f * kSwing) * top) + 8);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		prepare(sr);
		auto c = [&](float hz) { return 1.f - std::exp(-6.2831853f * hz / sr); };
		loC = c(250.f);
		hiC = c(4000.f);
		hpC = c(30.f);
		for (int i = 0; i < kL; i++)
			for (int k = 0; k < kT; k++)
				tapI[i][k] = static_cast<int>(tapF[i][k] * kLen[i] * sr);
		reset();
	}
	void reset() {
		pre.clear();
		for (Line& l : ap)
			l.clear();
		for (int i = 0; i < kL; i++) {
			line[i].clear();
			lo[i] = hi[i] = mod[i] = modD[i] = 0.f;
			ph[i][0] = 0.137 * i;
			ph[i][1] = 0.291 * i + 0.4;
		}
		lp[0] = lp[1] = hp[0] = hp[1] = 0.f;
		preAt = -1.f;
		count = 0;
	}
	/// The reverb alone.
	void process(const Room250Set& s, float l, float r, float& ol, float& orr) {
		if ((count++ & (kEvery - 1)) == 0) {
			const bool start = count == 1;
			const float t = seconds(s.decay), tl = t * 0.5f * std::exp2(2.f * clamp01(s.low)), th = t * std::exp2(-3.f * (1.f - clamp01(s.high)));
			// MOTION and DECAY turned: the taps slide there, they do not jump.
			const float want = kSwing * clamp01(s.motion) * sr / 1.5f, next = start ? want : depth + (want - depth) * (0.005f * kEvery * 48000.f / (16.f * sr));
			if (start)
				depth = next;
			depthD = (next - depth) * (1.f / kEvery);
			preTo = std::max(2.f, kPre * clamp01(s.pre) * sr);
			lpC = 1.f - std::exp(-6.2831853f * std::min(expMap(s.tone, 1500.f, 12000.f), 0.45f * sr) / sr);
			const bool turned = start || t != tOf || tl != lowOf || th != highOf;
			tOf = t;
			lowOf = tl;
			highOf = th;
			if (turned) {
				float e = 0.f;
				for (int i = 0; i < kL; i++) {
					g[i] = std::exp(-6.9078f * kLen[i] / t);
					gl[i] = std::exp(-6.9078f * kLen[i] / tl);
					gh[i] = std::exp(-6.9078f * kLen[i] / th);
					e += 1.f / (1.f - g[i] * g[i]);
					for (int k = 0; k < kT; k++)
						tapTo[i][k] = std::exp(-6.9078f * kLen[i] * tapF[i][k] / t);
				}
				// Half of what a longer tail adds is taken back.
				levelTo = 0.32f * std::pow(static_cast<float>(kL) / e, 0.25f);
			}
			const float slide = start ? 1.f : 0.02f * 48000.f / sr;
			for (int i = 0; i < kL; i++) {
				for (int k = 0; k < kT; k++)
					tapG[i][k] += slide * (tapTo[i][k] - tapG[i][k]);
				// Two slow waves a loop, no two alike (the patent draws them; so do the rates here).
				const double by = static_cast<double>(kEvery) / sr;
				ph[i][0] += by * (0.37 + 0.083 * i);
				ph[i][1] += by * (1.13 - 0.071 * i);
				ph[i][0] -= std::floor(ph[i][0]);
				ph[i][1] -= std::floor(ph[i][1]);
				const float to = next * (1.5f + std::sin(6.2831853f * static_cast<float>(ph[i][0])) + 0.5f * std::sin(6.2831853f * static_cast<float>(ph[i][1])));
				if (count == 1)
					mod[i] = to;
				modD[i] = (to - mod[i]) * (1.f / kEvery);
			}
			if (count == 1)
				level = levelTo;
		}
		level += (levelTo - level) * (20.f / sr);
		if (preAt < 0.f)
			preAt = preTo, dif = clamp01(s.diffuse);
		preAt += std::max(-0.25f, std::min(0.25f, (preTo - preAt) * (8.f / sr)));
		dif += (clamp01(s.diffuse) - dif) * (50.f / sr);
		pre.put(0.5f * (l + r));
		float x = pre.read(preAt);
		for (int i = 0; i < kA; i++)
			x = ap[i].allpass(x, kAp[i] * sr, 0.7f * dif);
		float y[2] = {};
		depth += depthD;
		for (int i = 0; i < kL; i++) {
			mod[i] += modD[i];
			const float len = kLen[i] * sr;
			// The taps of a loop move together, every other one the other way: two fractions.
			const float m[2] = {1.f + mod[i], 1.f + std::max(0.f, depth * 3.f - mod[i])};
			const int mi[2] = {static_cast<int>(m[0]), static_cast<int>(m[1])};
			const float mf[2] = {m[0] - static_cast<float>(mi[0]), m[1] - static_cast<float>(mi[1])};
			const float* d = line[i].d.data();
			for (int k = 0; k < kT; k++) {
				int p = line[i].w - tapI[i][k] - mi[k & 1];
				if (p < 0)
					p += line[i].cap;
				const float now = d[p], before = d[p == 0 ? line[i].cap - 1 : p - 1], z = tapG[i][k] * (now + mf[k & 1] * (before - now));
				y[(i + k) & 1] += ((i ^ (k >> 1)) & 1) ? -z : z;
			}
			// (a cubic: what goes round keeps its treble at every rate)
			const float at = len - 1.f + mod[i], f = at - std::floor(at);
			const int a = static_cast<int>(at);
			const float x0 = line[i].read(static_cast<float>(a - 1)), x1 = line[i].read(static_cast<float>(a)), x2 = line[i].read(static_cast<float>(a + 1)), x3 = line[i].read(static_cast<float>(a + 2));
			const float c1 = 0.5f * (x2 - x0), c2 = x0 - 2.5f * x1 + 2.f * x2 - 0.5f * x3, c3 = 0.5f * (x3 - x0) + 1.5f * (x1 - x2);
			const float z = ((c3 * f + c2) * f + c1) * f + x1;
			lo[i] += loC * (z - lo[i]);
			hi[i] += hiC * (z - hi[i]);
			const float back = gl[i] * lo[i] + g[i] * (hi[i] - lo[i]) + gh[i] * (z - hi[i]);
			line[i].put(((i & 2) ? -x : x) + back + 1e-18f);
		}
		for (int c = 0; c < 2; c++) {
			lp[c] += lpC * (level * y[c] - lp[c]);
			hp[c] += hpC * (lp[c] - hp[c]);
		}
		ol = lp[0] - hp[0];
		orr = lp[1] - hp[1];
	}
};

}  // namespace ins27
