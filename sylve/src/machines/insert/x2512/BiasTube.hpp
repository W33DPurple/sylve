#pragma once
// (lot 2512, effets) BIASTUBE: a valve whose working point is a knob; after the
// Culture Vulture of Thermionic Culture. The TUBE of CLIP is one fixed curve,
// the starved FUZZ a transistor. Here BIAS goes from a valve with no current
// (the quiet parts gone, the loud ones spit) through its cleanest point to one
// that is flat on its back; three wirings; and the grid that blocks: a loud
// stroke charges it, and the bias comes back over a tenth of a second (CHOKE).
//
// The manuals (ref/moteurs/culture_vulture/SOURCES.md): BIAS sets the current of
// the valve; T triode, even harmonics; P1 pentode, odd; P2, wired otherwise, far
// harder at a high bias and able to double the frequency; an overdrive of 20 dB;
// a low-pass after it. (est.): every curve, CHOKE, the levels.
#include "../house/Os4.hpp"
#include "WearLoop.hpp"

namespace ins26 {

enum TubeKind { TB_TRIODE, TB_PENT1, TB_PENT2, kTubeKinds };
constexpr const char* kLabelsTube[kTubeKinds] = {"TRIODE", "PENT 1", "PENT 2"};
constexpr const char* kLabelsBoost[] = {"OFF", "+20 dB"};

struct BiasTubeFx {
	housefx::Os4 os[2];
	float sr = 48000.f, lagC = 0.f, gain = 1.f, bias = 0.f, charge[2] = {}, dc[2] = {}, dcX[2] = {}, lp[2][2] = {}, level = 1.f, toneC = 1.f, trim = 1.f, kind = 0.f, choke = 0.f, chokeUp = 0.f, chokeDn = 0.f;
	int count = 0, at = -1;
	float from = 1.f;
	int old = 0;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		lagC = 1.f / (0.01f * sr);
		chokeUp = 1.f / (0.002f * 4.f * sr);
		chokeDn = 1.f / (0.09f * 4.f * sr);
		reset();
	}
	void reset() {
		for (int c = 0; c < 2; c++) {
			os[c].reset();
			charge[c] = dc[c] = dcX[c] = lp[c][0] = lp[c][1] = 0.f;
		}
		count = 0;
		at = -1;
		from = 1.f;
	}
	/// The current for a grid at `v` (0 = cut off, 1 = the middle, 2 = all it has).
	static float soft(float v) {  // above the cut-off, rounded over a tenth
		return 0.5f * (v + std::sqrt(v * v + 0.01f));
	}
	static float plate(int type, float v) {
		const float x = soft(v);
		if (type == TB_TRIODE)  // a long square law that leans over: even harmonics
			return 2.f * x * std::sqrt(x + 0.05f) / (1.f + 0.42f * x * std::sqrt(x + 0.05f));
		if (type == TB_PENT1) {  // a straight piece, two hard knees: odd ones
			const float u = x - 1.f, u2 = u * u;
			return 1.05f + 1.7f * u / std::sqrt(std::sqrt(1.f + 2.2f * u2 * u2)) * 0.95f;
		}
		// PENT 2: past its middle the screen takes the current: the top folds down.
		const float up = x * x / (0.25f + x * x) * 2.2f, y = x > 1.f ? x - 1.f : 0.f;
		return up - 1.9f * y * y / (0.35f + y * y);
	}
	/// q: DRIVE, BIAS, TYPE, CHOKE, BOOST, TONE, LEVEL.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		const int type = sons4::pos(q[2], kTubeKinds);
		if (type != at) {
			old = at < 0 ? type : at;
			from = at < 0 ? 1.f : 0.f;
		}
		const bool first = at < 0;
		at = type;
		from = std::min(1.f, from + lagC);
		const bool boost = q[4] > 0.5f;
		if ((count++ & 15) == 0) {
			const float hz = 1500.f * std::exp2(3.8f * clamp01(q[5]));
			toneC = q[5] >= 0.999f ? 1.f : 1.f - std::exp(-6.2831853f * std::min(hz, 0.45f * sr) / sr);
			const float d = clamp01(q[0]);
			wantGain = 0.12f * std::exp2(5.f * d) * (boost ? 10.f : 1.f);
			// Its level: what the curve gives back at this gain, never the player's hand.
			// (tests/moteurs/x2512.cpp: DRIVE up is a little louder, not 13 dB)
			static const float kEven[6] = {6.5f, 4.3f, 1.5f, -1.4f, -2.4f, -2.4f};
			const int e = static_cast<int>(4.f * d);
			const float even = kEven[e] + (4.f * d - static_cast<float>(e)) * (kEven[e + 1] - kEven[e]) - (boost ? 3.f : 0.f);
			wantTrim = std::pow(10.f, even / 20.f) * 1.55f / (0.35f + std::min(1.f, 2.2f * wantGain)) / (1.f + 0.12f * std::log2(1.f + wantGain));
			// BIAS: 0 cut off well under, the middle clean, 1 saturated.
			const float b = clamp01(q[1]);
			wantBias = b < 0.5f ? 1.f - 2.6f * (0.5f - b) : 1.f + 1.9f * (b - 0.5f);
		}
		if (first) {  // just come: where its knobs are
			gain = wantGain;
			trim = wantTrim;
			bias = wantBias;
			choke = clamp01(q[3]);
			level = 2.f * clamp01(q[6]) * clamp01(q[6]);
		}
		gain += (wantGain - gain) * lagC;
		trim += (wantTrim - trim) * lagC * (wantTrim < trim ? 4.f : 0.3f);  // (down first, up last: BOOST turned never leaps)
		bias += (wantBias - bias) * lagC;
		level += (2.f * clamp01(q[6]) * clamp01(q[6]) - level) * lagC;
		choke += (clamp01(q[3]) - choke) * lagC;
		// What it draws with nothing in: taken off here, so that BIAS and TYPE turned do not thump.
		const float rest = from >= 1.f ? plate(type, bias) : from * plate(type, bias) + (1.f - from) * plate(old, bias);
		float* io[2] = {&l, &r};
		for (int c = 0; c < (mono ? 1 : 2); c++) {
			float u[4];
			os[c].up(0.2f * *io[c], u);
			for (float& x : u) {
				// The grid conducts over 0 V: its capacitor charges, the bias sinks.
				const float v = bias + gain * x - choke * charge[c];
				// (from 0.1 up: at 0.25 a track at 1 V never charged it and CHOKE did nothing)
				const float over = std::max(0.f, gain * x - charge[c] - 0.1f);
				charge[c] += over > 0.f ? chokeUp * std::min(over, 3.f) : -chokeDn * charge[c];
				const float p = plate(type, v);
				x = from >= 1.f ? p : from * p + (1.f - from) * plate(old, v);
				x -= rest;
			}
			float y = os[c].down(u);
			// The output transformer: no direct current.
			dc[c] += (6.2831853f * 14.f / sr) * (y - dc[c]);
			y = 5.f * trim * (y - dc[c]);
			for (float& z : lp[c])
				y = z += toneC * (y - z);
			*io[c] = level * y;
		}
		if (mono)
			r = l;
	}
	static int latency() { return 5; }

private:
	float wantGain = 1.f, wantTrim = 1.f, wantBias = 1.f;
};

}  // namespace ins26
