#pragma once
// (lot 1512 effets) Five inserts more, appended after FILTER+ (core/Insert.hpp:
// the numbers saved before do not move; the keys are saved anyway), each in the
// family where the hand looks for it (encoder 1 walks the catalogue family by
// family: core::insertWalk):
//   Filters    MORPH     FILTER+'s sister: LP > BP > HP on ONE encoder (MORPH),
//                        continuous, its level held along the way; 12 or 24 dB,
//                        ENV, a sine on the tempo, DRIVE (FILTER+ has eight
//                        settings, the most an insert has: the morph is here)
//   Mix Tools  SPLIT     the attack and the body of each hit apart: two levels,
//                        PUNCH (a drive on the attack only), TONE (a low pass on
//                        the body only), LISTEN (both / the attack / the body)
//   Dynamics   DYN EQ    a bell that moves only above a threshold (RANGE: cut or
//                        boost, as far as the band goes over THRESH)
//   Lo-Fi      EXCITER   new harmonics over FREQ, added to the sound (AMOUNT),
//                        odd to even (CHAR), at twice the rate
//   Sync Delays REV DLY  a reverse delay: the last 1/8 .. 2 bars played backwards,
//                        in time with Core, its repeats darker (TONE)
// Each is made on the UI thread the first time it is wanted (sons4::Lazy) and
// kept until the insert goes; until then the insert stays dry (a frame).
// Free of <rack.hpp>; nothing allocates in process(). Tests:
// tests/test_lot1512_effets_inserts.cpp.
#include "../sons4/Kit4.hpp"
#include "../../../core/Halfband.hpp"

#include <vector>

namespace ins15 {

using sons4::clamp01;
using sons4::clampf;
using sons4::kPi;

enum Place { P_MORPH, P_SPLIT, P_DYNEQ, P_EXCITER, P_REVDLY, kX15Fx };

constexpr const char* kLabelsSlope[] = {"12 DB", "24 DB"};
constexpr const char* kLabelsSync8[] = {"1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
constexpr float kSync8Beats[8] = {0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f, 16.f, 32.f};
constexpr const char* kLabelsSplitListen[] = {"BOTH", "ATTACK", "BODY"};
// (lot2012 effets2) SPLIT's PART FX: an effect on one of the two parts (A the
// attack, B the body); OFF: the SPLIT of before.
constexpr const char* kLabelsSplitPartFx[] = {"OFF", "A DRIVE", "A FILTER", "A ECHO", "B DRIVE", "B FILTER", "B ECHO"};
constexpr const char* kLabelsOffOn[] = {"OFF", "ON"};
constexpr const char* kLabelsRevTime[] = {"1/8", "1/4", "1/2", "3/4", "1 BAR", "2 BARS"};
constexpr float kRevBeats[6] = {0.5f, 1.f, 2.f, 3.f, 4.f, 8.f};

/// A softer tanh (rational, |x| < 3), odd, slope 1 at 0.
inline float softSat(float x) {
	x = clampf(x, -3.f, 3.f);
	float x2 = x * x;
	return x * (27.f + x2) / (27.f + 9.f * x2);
}

/// The plain state-variable cell (trapezoidal, Zavalishin / Simper), all three outputs.
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float lp = 0.f, bp = 0.f, hp = 0.f;
	void reset() { ic1 = ic2 = lp = bp = hp = 0.f; }
	void run(float x, float g, float k) {
		float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		lp = v2;
		bp = v1;
		hp = x - k * v1 - v2;
		if (!std::isfinite(ic1) || !std::isfinite(ic2))
			reset();
	}
};

// --- MORPH ---------------------------------------------------------------------------------
enum MorphKnob { MO_CUTOFF, MO_RESO, MO_MORPH, MO_SLOPE, MO_ENV, MO_RATE, MO_DEPTH, MO_DRIVE, kMorphKnobs };
/// The weights of LP, BP (normalised: 1 at its peak) and HP at MORPH `m` (0 LP,
/// 0.5 BP, 1 HP): a crossfade of the numerators of one cell (no jump: the same
/// state plays all three).
inline void morphWeights(float m, float& wl, float& wb, float& wh) {
	m = clamp01(m);
	if (m < 0.5f) {
		float t = 2.f * m;
		wl = 1.f - t;
		wb = t;
		wh = 0.f;
	}
	else {
		float t = 2.f * m - 1.f;
		wl = 0.f;
		wb = 1.f - t;
		wh = t;
	}
}
/// The level the way loses (the band pass is thinner than LP and HP on a full
/// sound, and the crossfades hollow it near the corner), given back, dB, so the
/// level goes in a straight line from LP's to HP's: [slope][RESO 0, .25, .5, .75, 1]
/// [MORPH 0, .05 .. 1], measured on pink noise at CUTOFF 0.6 (tools/lot1512_effets_probe.cpp
/// `morphtab`), held between -12 and +9 dB (a narrow band at full RESO stays thin).
constexpr float kMorphComp[2][5][21] = {
#include "MorphComp.inc"
};
inline float morphCompDb(int slope, float reso, float m) {
	float rx = clamp01(reso) * 4.f, mx = clamp01(m) * 20.f;
	int r0 = std::min(3, static_cast<int>(rx)), m0 = std::min(19, static_cast<int>(mx));
	float fr = rx - r0, fm = mx - m0;
	const float(*t)[21] = kMorphComp[slope ? 1 : 0];
	float a = t[r0][m0] + fm * (t[r0][m0 + 1] - t[r0][m0]);
	float b = t[r0 + 1][m0] + fm * (t[r0 + 1][m0 + 1] - t[r0 + 1][m0]);
	return a + fr * (b - a);
}
inline float morphK(float reso) { return 1.4142136f - 1.36f * clamp01(reso); }

struct Morph {
	float sr = 48000.f;
	Svf c[2][2];  // [side][stage]
	float env = 0.f, envA = 0.f, envR = 0.f;
	float g = 0.f, gHz = -1.f;
	float wl = 1.f, wb = 0.f, wh = 0.f, wSeen = -1.f, rSeen = -1.f, comp = 1.f;
	bool twoSeen = false;
	bool raw = false;  // (the probe) no give-back
	int tick = 0;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		envA = 1.f - std::exp(-1.f / (0.003f * sr));
		envR = 1.f - std::exp(-1.f / (0.12f * sr));
		reset();
	}
	void reset() {
		for (auto& s : c)
			for (Svf& v : s)
				v.reset();
		env = 0.f;
		gHz = -1.f;
		tick = 0;
	}
	int latency() const { return 0; }
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& ctx) {
		float a = 0.5f * (std::fabs(l) + std::fabs(r));
		env += (a > env ? envA : envR) * (a - env);
		float e = std::min(1.f, env / 5.f);
		float wave = 0.f;
		if (q[MO_DEPTH] > 0.f) {
			double cyc = kSync8Beats[sons4::pos(q[MO_RATE], 8)];
			double ph = ctx.beats / cyc;
			wave = std::sin(2.f * kPi * static_cast<float>(ph - std::floor(ph)));
		}
		float oct = 10.f * q[MO_CUTOFF] + 6.f * (2.f * q[MO_ENV] - 1.f) * e + 3.f * q[MO_DEPTH] * wave;
		float hz = 20.f * std::exp2(clampf(oct, -1.f, 10.2f));
		hz = std::min(hz, 0.45f * sr);
		// the coefficient every 4 samples (the sweep is slower than that), at once on a jump
		if (gHz < 0.f || (++tick & 3) == 0 || std::fabs(hz - gHz) > 0.25f * gHz) {
			gHz = hz;
			g = std::tan(kPi * hz / sr);
		}
		const bool two = sons4::pos(q[MO_SLOPE], 2) == 1;
		if (q[MO_MORPH] != wSeen || q[MO_RESO] != rSeen || two != twoSeen) {
			wSeen = q[MO_MORPH];
			rSeen = q[MO_RESO];
			twoSeen = two;
			morphWeights(wSeen, wl, wb, wh);
			comp = raw ? 1.f : sons4::dbToGain(morphCompDb(two ? 1 : 0, rSeen, wSeen));
		}
		const float k1 = two ? 1.847759f : morphK(q[MO_RESO]);
		const float k2 = 0.765367f - 0.745f * clamp01(q[MO_RESO]);
		const float dr = q[MO_DRIVE];
		auto side = [&](Svf* s, float x) {
			if (dr > 0.f) {
				float d = 1.f + 4.f * dr * dr;
				x = 5.f * softSat(x * d / 5.f) / (1.f + 0.6f * dr);
			}
			s[0].run(x, g, k1);
			float y = wl * s[0].lp + wb * k1 * s[0].bp + wh * s[0].hp;
			if (two) {  // 24 dB: LP 24 > BP (12 a side, as a 24 dB filter's band pass) > HP 24:
				s[1].run(y, g, k2);  // the second cell's LP, then nothing, then its HP
				y = wl * s[1].lp + wb * y + wh * s[1].hp;
			}
			return comp * y;
		};
		float ol = side(c[0], l);
		float orr = mono ? ol : side(c[1], r);
		l = std::isfinite(ol) ? ol : 0.f;
		r = std::isfinite(orr) ? orr : 0.f;
	}
};

// --- SPLIT ---------------------------------------------------------------------------------
enum SplitKnob { SP_ATTACK, SP_BODY, SP_SPEED, SP_FOCUS, SP_TONE, SP_PUNCH, SP_LISTEN, SP_PARTFX, kSplitKnobs };
/// (lot2012 effets2) PART FX: the effect (0 none, 1 DRIVE, 2 FILTER, 3 ECHO)
/// and the part it treats (true: the attack).
inline int splitPartFx(float v, bool& attack) {
	const int p = sons4::pos(v, 7);
	attack = p >= 1 && p <= 3;
	return p == 0 ? 0 : (p - 1) % 3 + 1;
}
/// The short echo of PART FX: 70 ms, two or three repeats (its line: 85 ms at 192 kHz).
constexpr int kSplitEchoLen = 16384;
/// ATTACK / BODY: -18 .. +18 dB, 0 dB at the middle.
inline float splitDb(float v) { return 36.f * (clamp01(v) - 0.5f); }
struct Split {
	float sr = 48000.f;
	float fast = 0.f, slow = 0.f, m = 0.f;
	float aFast = 0.f, aSlow = 0.f, aFall = 0.f, aM = 0.f, aGain = 0.f, speedSeen = -1.f;
	float gA = 1.f, gB = 1.f, tone[2] = {0.f, 0.f}, toneC = 1.f, toneSeen = -1.f;
	// (lot2012 effets2) PART FX: a band pass at 1.2 kHz (FILTER), the echo's line
	// (made with the insert, on the UI thread: nothing allocated here).
	Svf pfSvf[2];
	float pfG = 0.f;
	std::vector<float> pfBuf[2] = {std::vector<float>(kSplitEchoLen, 0.f), std::vector<float>(kSplitEchoLen, 0.f)};
	int pfW = 0, pfLen = 3360;
	float pfLp[2] = {0.f, 0.f}, pfLpC = 0.5f;
	/// One part through PART FX `fx`, channel `c`.
	float partFx(int fx, float v, int c) {
		switch (fx) {
			case 1: return 2.5f * softSat(0.6f * v);  // DRIVE: x1.5 at the bottom, its crests held near 2.5 V
			case 2:                                    // FILTER: a band pass, its loss given back
				pfSvf[c].run(v, pfG, 0.7f);
				return 3.f * pfSvf[c].bp;
			default: {                                 // ECHO: the part, then its repeats, darker
				std::vector<float>& b = pfBuf[c];
				int rd = pfW - pfLen;
				if (rd < 0)
					rd += kSplitEchoLen;
				float e = b[static_cast<size_t>(rd)];
				pfLp[c] += pfLpC * (e - pfLp[c]);
				b[static_cast<size_t>(pfW)] = v + 0.4f * pfLp[c];
				return v + 0.7f * pfLp[c];
			}
		}
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		aM = 1.f - std::exp(-1.f / (0.0003f * sr));
		aGain = 1.f - std::exp(-1.f / (0.01f * sr));
		speedSeen = toneSeen = -1.f;
		pfG = std::tan(kPi * 1200.f / sr);  // (lot2012 effets2) PART FX
		pfLen = std::min(kSplitEchoLen - 1, static_cast<int>(0.07f * sr));
		pfLpC = 1.f - std::exp(-2.f * kPi * 3000.f / sr);
		reset();
	}
	void reset() {
		fast = slow = m = 0.f;
		tone[0] = tone[1] = 0.f;
		for (int c = 0; c < 2; c++) {  // (lot2012 effets2)
			pfSvf[c].reset();
			std::fill(pfBuf[c].begin(), pfBuf[c].end(), 0.f);
			pfLp[c] = 0.f;
		}
		pfW = 0;
	}
	int latency() const { return 0; }
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		if (q[SP_SPEED] != speedSeen) {  // SPEED: slow (long attacks) .. fast (clicks)
			speedSeen = q[SP_SPEED];
			float s = clamp01(speedSeen);
			aFast = 1.f - std::exp(-1.f / ((0.0015f - 0.0012f * s) * sr));
			aSlow = 1.f - std::exp(-1.f / ((0.060f - 0.045f * s) * sr));
			aFall = 1.f - std::exp(-1.f / ((0.120f - 0.080f * s) * sr));
		}
		if (q[SP_TONE] != toneSeen) {  // TONE: the body's low pass, open at 1 (exactly)
			toneSeen = q[SP_TONE];
			float t = clamp01(toneSeen);
			toneC = t >= 0.999f ? 1.f : 1.f - std::exp(-2.f * kPi * (250.f * std::pow(80.f, t)) / sr);
		}
		float x = std::max(std::fabs(l), std::fabs(r));
		fast += (x > fast ? aFast : aFall) * (x - fast);
		slow += (x > slow ? aSlow : aFall) * (x - slow);
		float a = fast > 1e-6f ? (fast - slow) / fast : 0.f;
		a = clamp01(a * (1.f + 4.f * clamp01(q[SP_FOCUS])));
		m += aM * (a - m);
		const int listen = sons4::pos(q[SP_LISTEN], 3);
		const float ta = listen == 2 ? 0.f : sons4::dbToGain(splitDb(q[SP_ATTACK]));
		const float tb = listen == 1 ? 0.f : sons4::dbToGain(splitDb(q[SP_BODY]));
		gA += aGain * (ta - gA);
		gB += aGain * (tb - gB);
		const float punch = q[SP_PUNCH];
		bool pfAtk = false;
		const int pf = splitPartFx(q[SP_PARTFX], pfAtk);  // (lot2012 effets2) 0: as before
		auto side = [&](float v, float& lp, int c) {
			float atk = v * m, body = v - atk;
			// PUNCH: the attack part pushed by its own envelope (a gain, never a curve on
			// the wave: the softSat of before folded, -16.7 dB on a 2489 Hz sine at TOP)
			if (punch > 0.f)
				atk *= 1.f + 2.f * punch * m;
			lp += toneC * (body - lp);
			if (pf == 0)
				return gA * atk + gB * lp;
			if (pfAtk)
				return gA * partFx(pf, atk, c) + gB * lp;
			return gA * atk + gB * partFx(pf, lp, c);
		};
		float ol = side(l, tone[0], 0);
		float orr = mono ? ol : side(r, tone[1], 1);
		if (pf == 3 && ++pfW >= kSplitEchoLen)  // (lot2012 effets2) the echo's line moves on
			pfW = 0;
		l = ol;
		r = orr;
	}
};

// --- DYN EQ --------------------------------------------------------------------------------
enum DynKnob { DQ_FREQ, DQ_Q, DQ_THRESH, DQ_RANGE, DQ_SPEED, DQ_LISTEN, kDynKnobs };
inline float dynHz(float v) { return 60.f * std::pow(200.f, clamp01(v)); }        // 60 Hz .. 12 kHz
inline float dynQ(float v) { return 0.5f * std::pow(16.f, clamp01(v)); }          // 0.5 .. 8
inline float dynThreshDb(float v) { return -48.f + 48.f * clamp01(v); }           // -48 .. 0 dB (5 V = 0)
inline float dynRangeDb(float v) { return 30.f * (clamp01(v) - 0.5f); }           // -15 .. +15 dB
struct DynEq {
	float sr = 48000.f;
	Svf c[2];
	float env = 0.f, G = 1.f, g = 0.f, hzSeen = -1.f;
	float aAtt = 0.f, aRel = 0.f, speedSeen = -1.f, aG = 0.f;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		aG = 1.f - std::exp(-1.f / (0.002f * sr));
		hzSeen = speedSeen = -1.f;
		reset();
	}
	void reset() {
		c[0].reset();
		c[1].reset();
		env = 0.f;
		G = 1.f;
	}
	int latency() const { return 0; }
	/// The gain of the bell (dB) for an envelope `e` (volts) at these settings.
	static float gainDb(float e, const float* q) {
		float over = 20.f * std::log10(std::max(e, 1e-6f) / 5.f) - dynThreshDb(q[DQ_THRESH]);
		float amt = clamp01(over / 12.f);  // all of RANGE 12 dB over the threshold
		return dynRangeDb(q[DQ_RANGE]) * amt;
	}
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		float hz = std::min(dynHz(q[DQ_FREQ]), 0.45f * sr);
		if (hz != hzSeen) {
			hzSeen = hz;
			g = std::tan(kPi * hz / sr);
		}
		if (q[DQ_SPEED] != speedSeen) {
			speedSeen = q[DQ_SPEED];
			float s = clamp01(speedSeen);
			aAtt = 1.f - std::exp(-1.f / ((0.020f - 0.019f * s) * sr));
			aRel = 1.f - std::exp(-1.f / ((0.300f - 0.270f * s) * sr));
		}
		const float k = 1.f / dynQ(q[DQ_Q]);
		c[0].run(l, g, k);
		if (!mono)
			c[1].run(r, g, k);
		const float bl = k * c[0].bp, br = mono ? bl : k * c[1].bp;
		float d = std::max(std::fabs(bl), std::fabs(br));
		env += (d > env ? aAtt : aRel) * (d - env);
		float want = sons4::dbToGain(gainDb(env, q));
		G += aG * (want - G);
		if (sons4::pos(q[DQ_LISTEN], 2) == 1) {
			l = bl;
			r = br;
			return;
		}
		l += (G - 1.f) * bl;
		r = mono ? l : r + (G - 1.f) * br;
	}
};

// --- EXCITER -------------------------------------------------------------------------------
enum ExcKnob { EX_FREQ, EX_AMOUNT, EX_DRIVE, EX_CHAR, kExcKnobs };
inline float excHz(float v) { return 1500.f * std::pow(10000.f / 1500.f, clamp01(v)); }  // 1.5 .. 10 kHz
struct Exciter {
	float sr = 48000.f;
	sons4::Biquad hp1[2], hp2[2];
	halfband::Up2<halfband::Hb8> up[2];
	halfband::Down2<halfband::Hb8> down[2];
	float hzSeen = -1.f;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		hzSeen = -1.f;
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			hp1[c].reset();
			hp2[c].reset();
			up[c].reset();
			down[c].reset();
		}
	}
	int latency() const { return 0; }  // the dry is not late: only what is added is
	/// What the curve adds to `u` (its harmonics alone: the straight part, its
	/// slope at the bias `slope`, taken out, so what is added is new, never a
	/// late copy of the highs: no comb with the dry).
	static float residue(float u, float d, float bias, float slope) {
		return (softSat(d * u + bias) - softSat(bias)) / d - slope * u;
	}
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		float hz = excHz(q[EX_FREQ]);
		if (hz != hzSeen) {
			hzSeen = hz;
			for (int c = 0; c < 2; c++) {
				hp1[c].set(sons4::Biquad::HP, hz, 0.707f, sr);
				hp2[c].set(sons4::Biquad::HP, hz * 0.7f, 0.707f, sr);
			}
		}
		const float d = 1.f + 9.f * clamp01(q[EX_DRIVE]);
		const float bias = 0.6f * clamp01(q[EX_CHAR]);  // CHAR: 0 odd (symmetric) .. 1 even (one side bent)
		const float slope = (softSat(bias + 1e-3f) - softSat(bias - 1e-3f)) / 2e-3f;
		const float amt = 2.5f * clamp01(q[EX_AMOUNT]);
		auto side = [&](int c, float x) {
			float h = hp1[c].process(x) * 0.2f;  // into the curve's range (5 V = 1)
			float u0, u1;
			up[c].process(h, u0, u1);
			float e = down[c].process(residue(u0, d, bias, slope), residue(u1, d, bias, slope));
			e = hp2[c].process(e * 5.f);
			return x + amt * e;
		};
		float ol = side(0, l);
		float orr = mono ? ol : side(1, r);
		l = ol;
		r = orr;
	}
};

// --- REV DLY -------------------------------------------------------------------------------
enum RevKnob { RV_TIME, RV_FEEDBACK, RV_TONE, RV_BLEND, kRevKnobs };
constexpr float kRevMaxSeconds = 2.f;  // a window at most (2 bars at 120 BPM = 4 s: held at 2 s)
struct RevDelay {
	float sr = 48000.f;
	std::vector<float> buf[2];
	int n = 0, w = 0;
	struct Head {
		int len = 0, ph = 0;
	} head[2];
	float lp[2] = {0.f, 0.f}, toneC = 1.f, toneSeen = -1.f, last[2] = {0.f, 0.f};
	float dc[2] = {0.f, 0.f}, aDc = 0.f;  // the wet's DC blocker (10 Hz): the feedback lifted the DC x6.7
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		aDc = 1.f - std::exp(-2.f * kPi * 10.f / sr);
		n = static_cast<int>(2.f * kRevMaxSeconds * sr) + 64;
		for (auto& b : buf)
			b.assign(static_cast<size_t>(n), 0.f);
		toneSeen = -1.f;
		reset();
	}
	void reset() {
		for (auto& b : buf)
			std::fill(b.begin(), b.end(), 0.f);
		w = 0;
		head[0] = Head{};
		head[1] = Head{};
		lp[0] = lp[1] = last[0] = last[1] = dc[0] = dc[1] = 0.f;
	}
	int latency() const { return 0; }
	int windowLen(const float* q, float bpm) const {
		float b = bpm > 1.f ? bpm : 120.f;
		int len = static_cast<int>(kRevBeats[sons4::pos(q[RV_TIME], 6)] * 60.f / b * sr);
		int top = static_cast<int>(kRevMaxSeconds * sr);
		return len < 64 ? 64 : (len > top ? top : len);
	}
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& ctx) {
		if (n <= 0)
			return;
		if (q[RV_TONE] != toneSeen) {
			toneSeen = q[RV_TONE];
			float t = clamp01(toneSeen);
			toneC = t >= 0.999f ? 1.f : 1.f - std::exp(-2.f * kPi * (500.f * std::pow(36.f, t)) / sr);
		}
		const int L = windowLen(q, ctx.bpm);
		// the two heads, half a window apart, each its window (sin^2: they add to 1)
		if (head[0].len == 0) {
			head[0].len = head[1].len = L;
			head[0].ph = 0;
			head[1].ph = L / 2;
		}
		float wet[2] = {0.f, 0.f};
		for (Head& h : head) {
			float x = static_cast<float>(h.ph) / static_cast<float>(h.len);
			float s = std::sin(kPi * x);
			float win = s * s;
			int at = w - 1 - 2 * h.ph;
			while (at < 0)
				at += n;
			for (int c = 0; c < (mono ? 1 : 2); c++)
				wet[c] += win * buf[c][static_cast<size_t>(at)];
			if (++h.ph >= h.len) {  // a new window: the length of now (TIME, the tempo)
				h.ph = 0;
				h.len = L;
			}
		}
		if (mono)
			wet[1] = wet[0];
		const float fb = 0.85f * clamp01(q[RV_FEEDBACK]);
		const float in[2] = {l, mono ? l : r};
		for (int c = 0; c < 2; c++) {
			lp[c] += toneC * (wet[c] - lp[c]);
			dc[c] += aDc * (lp[c] - dc[c]);
			last[c] = lp[c] - dc[c];
			if (c == 0 || !mono)
				buf[c][static_cast<size_t>(w)] = in[c] + fb * 5.f * softSat(last[c] / 5.f);
		}
		if (++w >= n)
			w = 0;
		const float b = clamp01(q[RV_BLEND]);
		// dry and the reversed echoes, the sum held near the dry's level
		const float gd = 1.f - 0.15f * b, gw = 0.8f * b;
		l = gd * in[0] + gw * last[0];
		r = mono ? l : gd * in[1] + gw * last[1];
	}
};

// --- the five, as core::Insert holds them --------------------------------------------------
struct InsertFx {
	sons4::Lazy<Morph> morph;
	sons4::Lazy<Split> split;
	sons4::Lazy<DynEq> dyneq;
	sons4::Lazy<Exciter> exciter;
	sons4::Lazy<RevDelay> revdly;

	template <class F>
	void each(F f) {
		f(P_MORPH, morph);
		f(P_SPLIT, split);
		f(P_DYNEQ, dyneq);
		f(P_EXCITER, exciter);
		f(P_REVDLY, revdly);
	}
	/// UI thread: makes what is chosen (by the insert's slot A, the menu).
	void serviceUi(int chosen, int asked, float sr) {
		each([&](int p, auto& z) { z.service(chosen == p || asked == p, sr); });
	}
	bool ready(int p) {
		bool ok = true;
		each([&](int k, auto& z) {
			if (k == p)
				ok = z.take();
		});
		return ok;
	}
	void setSampleRate(float sr) {
		each([&](int, auto& z) {
			if (z.audio)
				z.audio->setSampleRate(sr);
		});
	}
	void reset(int p) {
		each([&](int k, auto& z) {
			if ((k == p || p < 0) && z.audio)
				z.audio->reset();
		});
	}
	int latency(int p) {
		int v = 0;
		each([&](int k, auto& z) {
			if (k == p && z.audio)
				v = z.audio->latency();
		});
		return v;
	}
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		each([&](int k, auto& z) {
			if (k == p && z.audio)
				z.audio->process(l, r, q, mono, c);
		});
	}
};

/// Seconds of nothing in and nothing out before place `p` may sleep: REV DLY
/// longer than two windows (what it keeps plays later, backwards).
inline float idleSeconds(int p) { return p == P_REVDLY ? 2.f * kRevMaxSeconds + 0.2f : 0.05f; }
/// How far over what comes in the wet side may go (core::insertAllow): DYN EQ and
/// SPLIT never held (a boost is what they are for, as the EQ); +6 dB else.
inline float allow(int p) { return p == P_DYNEQ || p == P_SPLIT ? 0.f : 2.f; }

}  // namespace ins15

/// The five entries of core::kInsertSpecs (expanded there, after FILTER+).
#define X1512_INSERT_SPECS                                                                                            \
	{"MORPH", "MORPH", "Morph Filter (LP > BP > HP on one encoder, 12 / 24 dB)", IFAM_FILTER, 8,                      \
	 {{"CUTOFF", "CUTOFF", 0.6f, 0, nullptr},                                                                         \
	  {"RESONANCE", "RESO", 0.35f, 0, nullptr},                                                                       \
	  {"MORPH", "MORPH", 0.f, 0, nullptr},                                                                            \
	  {"SLOPE", "SLOPE", 0.f, 2, ins15::kLabelsSlope},                                                                \
	  {"ENV", "ENV", 0.5f, 0, kInsertBipolar},                                                                        \
	  {"RATE", "RATE", 4.f, 8, ins15::kLabelsSync8},                                                                  \
	  {"DEPTH", "DEPTH", 0.f, 0, nullptr},                                                                            \
	  {"DRIVE", "DRIVE", 0.f, 0, nullptr}},                                                                           \
	 {0, 2, 1, 3, 4}},                                                                                                \
	{"SPLIT", "SPLIT", "Transient / Body Split (two levels, PUNCH on the attack, TONE on the body)", IFAM_MIXTOOLS, 8, \
	 {{"ATTACK", "ATTACK", 0.5f, 0, kInsertBipolar},                                                                  \
	  {"BODY", "BODY", 0.5f, 0, kInsertBipolar},                                                                      \
	  {"SPEED", "SPEED", 0.5f, 0, nullptr},                                                                           \
	  {"FOCUS", "FOCUS", 0.4f, 0, nullptr},                                                                           \
	  {"TONE", "TONE", 1.f, 0, nullptr},                                                                              \
	  {"PUNCH", "PUNCH", 0.f, 0, nullptr},                                                                            \
	  {"LISTEN", "LISTEN", 0.f, 3, ins15::kLabelsSplitListen},                                                        \
	  {"PARTFX", "PART FX", 0.f, 7, ins15::kLabelsSplitPartFx}},                                                      \
	 {0, 1, 5, 4, 6}},                                                                                                \
	{"DYNEQ", "DYN EQ", "Dynamic EQ (a bell that moves above a threshold)", IFAM_DYN, 6,                              \
	 {{"FREQ", "FREQ", 0.5f, 0, nullptr},                                                                             \
	  {"Q", "Q", 0.4f, 0, nullptr},                                                                                   \
	  {"THRESH", "THRESH", 0.6f, 0, nullptr},                                                                         \
	  {"RANGE", "RANGE", 0.3f, 0, kInsertBipolar},                                                                    \
	  {"SPEED", "SPEED", 0.5f, 0, nullptr},                                                                           \
	  {"LISTEN", "LISTEN", 0.f, 2, ins15::kLabelsOffOn}},                                                             \
	 {0, 2, 3, 1, 4}},                                                                                                \
	{"EXCITER", "EXCITER", "Exciter (new harmonics over FREQ, odd / even)", IFAM_LOFI, 4,                             \
	 {{"FREQ", "FREQ", 0.4f, 0, nullptr},                                                                             \
	  {"AMOUNT", "AMOUNT", 0.4f, 0, nullptr},                                                                         \
	  {"DRIVE", "DRIVE", 0.4f, 0, nullptr},                                                                           \
	  {"CHAR", "CHAR", 0.5f, 0, nullptr}},                                                                            \
	 {0, 1, 2, 3, -1}},                                                                                               \
	{"REVDLY", "REV DLY", "Reverse Delay (the last 1/8 .. 2 bars backwards, on the tempo)", IFAM_DELAYS, 4,         \
	 {{"TIME", "TIME", 1.f, 6, ins15::kLabelsRevTime},                                                                \
	  {"FEEDBACK", "FEEDBACK", 0.3f, 0, nullptr},                                                                     \
	  {"TONE", "TONE", 0.6f, 0, nullptr},                                                                             \
	  {"BLEND", "BLEND", 0.5f, 0, nullptr}},                                                                          \
	 {0, 1, 2, 3, -1}}
