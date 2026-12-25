#pragma once
// The insert's Dynamics family (2026-11-05, sound batch): COMP, EQ, LIMIT,
// small pieces of the house next to the replicas' engines of core/Insert.hpp.
// Pure C++17, no Rack, nothing allocated (tests/test_son_core.cpp,
// tests/test_insert*.cpp).
//
//   COMP    core::dyn::Glue (core/Dyn.hpp): THRESH, RATIO, ATTACK, RELEASE
//           (its top: AUTO), KNEE, SC HP, MAKEUP. The insert's MIX is its
//           dry / wet (the parallel compression).
//   EQ      three bands, the musical kind: a low shelf, a bell, a high shelf
//           (RBJ biquads), each with its gain (+/- 15 dB) and frequency, the
//           bell its width.
//   LIMIT   a peak limiter that looks 1.5 ms ahead (the insert delays its dry
//           side as much, so MIX does not comb): DRIVE into it, CEILING,
//           RELEASE; a last soft clip above the ceiling catches what is left.
// Levels: volts; 0 dB = 5 V, the machines' nominal level. What comes out of
// COMP and EQ is kept under 12 V (a soft ceiling from 10 V up).
#include "Dyn.hpp"

#include <cmath>
#include <cstdint>

namespace core {
namespace insdyn {

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
/// Identity under 10 V, then a soft knee to 12 V at most.
inline float safety(float x) {
	float a = std::fabs(x);
	if (a <= 10.f)
		return x;
	float y = 10.f + 2.f * std::tanh((a - 10.f) * 0.5f);
	return x < 0.f ? -y : y;
}
inline int pos(float v, int n) {
	int i = static_cast<int>(std::lround(v));
	return i < 0 ? 0 : (i >= n ? n - 1 : i);
}

// --- COMP ------------------------------------------------------------------------------
constexpr int kCompRatios = 7;
constexpr float kCompRatioList[kCompRatios] = {1.5f, 2.f, 3.f, 4.f, 6.f, 10.f, 20.f};
constexpr const char* kLabelsCompRatio[kCompRatios] = {"1.5:1", "2:1", "3:1", "4:1", "6:1", "10:1", "20:1"};
constexpr int kCompScHps = 6;
constexpr float kCompScHpList[kCompScHps] = {0.f, 40.f, 60.f, 90.f, 120.f, 150.f};
constexpr const char* kLabelsCompScHp[kCompScHps] = {"OFF", "40 HZ", "60 HZ", "90 HZ", "120 HZ", "150 HZ"};
/// The settings as the insert keeps them (0..1 or a position) to the glue's.
inline dyn::GlueSet compSet(const float* q) {
	dyn::GlueSet g;
	g.thresholdDb = -40.f + 40.f * clampf(q[0], 0.f, 1.f);
	g.ratio = kCompRatioList[pos(q[1], kCompRatios)];
	g.attackMs = 0.1f * std::pow(1000.f, clampf(q[2], 0.f, 1.f));  // 0.1 .. 100 ms
	float rel = clampf(q[3], 0.f, 1.f);
	g.autoRelease = rel >= 0.995f ? 1.f : 0.f;
	g.releaseMs = 20.f * std::pow(75.f, rel);  // 20 .. 1500 ms
	g.kneeDb = 18.f * clampf(q[4], 0.f, 1.f);
	g.scHpHz = kCompScHpList[pos(q[5], kCompScHps)];
	g.makeupDb = 24.f * clampf(q[6], 0.f, 1.f);
	g.mix = 1.f;
	return g;
}
struct Comp {
	dyn::Glue glue;
	// (corr console, A4) MAKEUP (up to +24 dB) drove the safety (10 V, a soft
	// clip at the rate): a full sine came out squared (-25 dB of folding). What
	// the makeup would push over 9 V is held there by a gain that follows the
	// peaks (at once up, 150 ms down, glided 1 ms); under 9 V, untouched.
	float env = 0.f, rg = 1.f, rel = 0.9999f, att = 0.02f;
	void setSampleRate(float sr) {
		glue.setSampleRate(sr);
		sr = sr > 1000.f ? sr : 48000.f;
		rel = std::exp(-1.f / (0.15f * sr));
		att = 1.f - std::exp(-1.f / (0.001f * sr));
	}
	void reset() {
		glue.reset();
		env = 0.f;
		rg = 1.f;
	}
	void process(const float* q, float l, float r, float& ol, float& orr) {
		dyn::GlueSet g = compSet(q);
		glue.process(g, l, r);
		float a = std::max(std::fabs(l), std::fabs(r));
		env = a > env ? a : env * rel;
		float want = env > 9.f ? 9.f / env : 1.f;
		rg += (want < rg ? att : 10.f * (1.f - rel)) * (want - rg);
		if (rg > 0.99995f && want >= 1.f)
			rg = 1.f;
		if (rg < 1.f) {
			l *= rg;
			r *= rg;
		}
		ol = safety(l);
		orr = safety(r);
	}
};

// --- EQ --------------------------------------------------------------------------------
struct Biquad {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float z1[2] = {}, z2[2] = {};
	float process(int c, float x) {
		float y = b0 * x + z1[c];
		z1[c] = b1 * x - a1 * y + z2[c];
		z2[c] = b2 * x - a2 * y;
		return y;
	}
	void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0.f; }
	/// RBJ: 0 low shelf, 1 bell, 2 high shelf.
	void set(int kind, float hz, float db, float q, float sr) {
		float A = std::pow(10.f, db / 40.f);
		float w = 2.f * 3.14159265f * clampf(hz, 10.f, 0.45f * sr) / sr;
		float cw = std::cos(w), sw = std::sin(w);
		float a0;
		if (kind == 1) {
			float alpha = sw / (2.f * q);
			a0 = 1.f + alpha / A;
			b0 = (1.f + alpha * A) / a0;
			b1 = -2.f * cw / a0;
			b2 = (1.f - alpha * A) / a0;
			a1 = -2.f * cw / a0;
			a2 = (1.f - alpha / A) / a0;
			return;
		}
		// a shelf slope of 1; (lot1512 effets) another Q: the EQ's SLOPE (0.707 = as before, to the bit)
		float alpha = q == 0.707f ? sw / 2.f * std::sqrt(2.f) : sw / (2.f * q);
		float s = 2.f * std::sqrt(A) * alpha;
		if (kind == 0) {
			a0 = (A + 1.f) + (A - 1.f) * cw + s;
			b0 = A * ((A + 1.f) - (A - 1.f) * cw + s) / a0;
			b1 = 2.f * A * ((A - 1.f) - (A + 1.f) * cw) / a0;
			b2 = A * ((A + 1.f) - (A - 1.f) * cw - s) / a0;
			a1 = -2.f * ((A - 1.f) + (A + 1.f) * cw) / a0;
			a2 = ((A + 1.f) + (A - 1.f) * cw - s) / a0;
		}
		else {
			a0 = (A + 1.f) - (A - 1.f) * cw + s;
			b0 = A * ((A + 1.f) + (A - 1.f) * cw + s) / a0;
			b1 = -2.f * A * ((A - 1.f) + (A + 1.f) * cw) / a0;
			b2 = A * ((A + 1.f) + (A - 1.f) * cw - s) / a0;
			a1 = 2.f * ((A - 1.f) - (A + 1.f) * cw) / a0;
			a2 = ((A + 1.f) - (A - 1.f) * cw - s) / a0;
		}
	}
};
inline float eqGainDb(float v) { return 30.f * (clampf(v, 0.f, 1.f) - 0.5f); }  // bipolar: -15 .. +15 dB
inline float eqLowHz(float v) { return 30.f * std::pow(500.f / 30.f, clampf(v, 0.f, 1.f)); }
inline float eqMidHz(float v) { return 150.f * std::pow(8000.f / 150.f, clampf(v, 0.f, 1.f)); }
inline float eqQ(float v) { return 0.3f * std::pow(4.f / 0.3f, clampf(v, 0.f, 1.f)); }
inline float eqHighHz(float v) { return 1500.f * std::pow(16000.f / 1500.f, clampf(v, 0.f, 1.f)); }
/// (lot1512 effets) The shelves' slope (their Q): 0.35 (gentle, wide) .. 1.4 (steep, a
/// small bump past the corner); the default gives 0.707, the shelves of before.
constexpr float kEqSlopeDef = 0.5f;
inline float eqShelfQ(float v) {
	if (v == kEqSlopeDef)
		return 0.707f;  // to the bit: the patches of before
	return 0.35f * std::pow(4.f, clampf(v, 0.f, 1.f));
}
struct Eq {
	Biquad band[3];
	float sr = 48000.f;
	float seen[8] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f};  // (lot1512 effets) + SLOPE
	void setSampleRate(float rate) {
		sr = rate;
		for (float& s : seen)
			s = -1.f;
		reset();
	}
	void reset() {
		for (Biquad& b : band)
			b.reset();
	}
	void process(const float* q, float l, float r, float& ol, float& orr) {
		// (lot1512 effets) a jump of a setting (scene, Undo, GEN) slides in 20 ms full scale
		// instead of stepping the coefficients (a tick of +6.9 dB on HIGH, finale_effets zip);
		// the first value and the value reached are taken exactly (the patches of before, to the bit).
		bool moved = false;
		const float step = 1.f / (0.02f * sr);
		for (int k = 0; k < 8; k++)
			if (q[k] != seen[k]) {
				float d = q[k] - seen[k];
				seen[k] = (seen[k] < 0.f || std::fabs(d) <= step) ? q[k] : seen[k] + (d > 0.f ? step : -step);
				moved = true;
			}
		if (moved) {
			const float* v = seen;
			const float sq = eqShelfQ(v[7]);  // (lot1512 effets) SLOPE: 0.707 at its default (as before)
			band[0].set(0, eqLowHz(v[1]), eqGainDb(v[0]), sq, sr);
			band[1].set(1, eqMidHz(v[3]), eqGainDb(v[2]), eqQ(v[4]), sr);
			band[2].set(2, eqHighHz(v[6]), eqGainDb(v[5]), sq, sr);
		}
		float x[2] = {l, r};
		for (int c = 0; c < 2; c++)
			for (Biquad& b : band)
				x[c] = b.process(c, x[c]);
		ol = safety(x[0]);
		orr = safety(x[1]);
	}
};

// --- LIMIT -----------------------------------------------------------------------------
constexpr float kLookSeconds = 0.0015f;
inline float limitCeilingVolts(float v) { return 5.f * std::pow(10.f, (-18.f + 24.f * clampf(v, 0.f, 1.f)) / 20.f); }  // -18 .. +6 dB
inline float limitDriveDb(float v) { return 24.f * clampf(v, 0.f, 1.f); }
inline float limitReleaseMs(float v) { return 10.f * std::pow(100.f, clampf(v, 0.f, 1.f)); }  // 10 .. 1000 ms
struct Limit {
	static constexpr int kMax = 512;  // the look-ahead at 192 kHz fits
	float buf[2][kMax] = {};
	float need[kMax] = {};  // the gain each sample of the window asks
	int w = 0, look = 72;
	float g = 1.f, sr = 48000.f, cAtt = 0.1f;
	void setSampleRate(float rate) {
		sr = rate;
		look = static_cast<int>(std::lround(kLookSeconds * sr));
		look = look < 1 ? 1 : (look >= kMax ? kMax - 1 : look);
		cAtt = 1.f - std::exp(-3.f / static_cast<float>(look));
		reset();
	}
	void reset() {
		for (auto& c : buf)
			for (float& x : c)
				x = 0.f;
		for (float& x : need)
			x = 1.f;
		g = 1.f;
	}
	int latency() const { return look; }
	void process(const float* q, float l, float r, float& ol, float& orr) {
		float drive = std::pow(10.f, limitDriveDb(q[0]) / 20.f);
		float ceil = limitCeilingVolts(q[1]);
		float cRel = 1.f - std::exp(-1.f / (limitReleaseMs(q[2]) * 0.001f * sr));
		l *= drive;
		r *= drive;
		float a = std::fabs(l) > std::fabs(r) ? std::fabs(l) : std::fabs(r);
		buf[0][w] = l;
		buf[1][w] = r;
		need[w] = a > ceil ? ceil / a : 1.f;
		// The least gain asked over the window (it is short: a plain scan).
		float want = 1.f;
		for (int i = 0; i <= look; i++) {
			float n = need[(w - i) & (kMax - 1)];
			want = n < want ? n : want;
		}
		g += (want < g ? cAtt : cRel) * (want - g);
		int rd = (w - look) & (kMax - 1);
		float yl = buf[0][rd] * g, yr = buf[1][rd] * g;
		w = (w + 1) & (kMax - 1);
		// What is left over the ceiling: a soft clip.
		auto soft = [ceil](float x) {
			float k = 0.9f * ceil, ax = std::fabs(x);
			if (ax <= k)
				return x;
			float y = k + (ceil - k) * std::tanh((ax - k) / (ceil - k));
			return x < 0.f ? -y : y;
		};
		ol = soft(yl);
		orr = soft(yr);
	}
};

}  // namespace insdyn
}  // namespace core
