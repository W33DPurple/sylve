#pragma once
// (2026-12-24, lot 2412 moteurs) The four operators of the Yamaha TX81Z (chip
// YM2414 "OPZ", 1987): eight ways to wire them and EIGHT WAVES an operator can
// be, where the DX7 has only the sine. Shared by RACINE's TX81Z family
// (racine/Tx81z.hpp) and CANOPEE's (canopee/Tx81z.hpp). Pure C++17, no table.
//
// Sources (ref/moteurs/tx81z/SOURCES.md):
//   [Y] aaronsgiles/ymfm, src/ymfm_opz.cpp, BSD 3-clause, (c) 2021 Aaron Giles:
//       read for what each wave is (a sine; a sine squared that keeps its sign;
//       then those two cut to their first half, doubled in it, doubled and made
//       positive; its author says the squared one is a reading of the manual's
//       pictures), that the ratios carry four bits of fraction, that a multiple of 0
//       is a half, and that detune is a small shift. Nothing of its code is
//       copied: the waves below are written as formulas.
//   [W] Wikipedia, YM2414: eight channels, four operators, eight waves.
//   [T] the eight algorithms: those of Yamaha's four-operator chips (YM2151 manual).
// (est.): that a modulator at its top turns its carrier by 2.5 cycles here (the
// chip goes to 4: past 2.5 it is noise), the feedback's top.
#include "MoteurParts.hpp"

namespace core {
namespace fm4 {

constexpr const char* kWaveSteps = "W1|W2|W3|W4|W5|W6|W7|W8";
constexpr const char* kAlgoSteps = "1|2|3|4|5|6|7|8";

/// sin(2 pi p) within 0.02 %, any p.
inline float sine(float p) {
	p -= std::floor(p + 0.5f);  // -0.5 .. 0.5
	const float q = p < -0.25f ? -0.5f - p : (p > 0.25f ? 0.5f - p : p);
	const float x = 6.28318531f * q, x2 = x * x;
	return x * (1.f + x2 * (-0.16666667f + x2 * (0.0083328f + x2 * -0.00019515f)));
}
/// One of the eight waves at phase `p` (cycles). [Y]
inline float wave(int w, float p) {
	if (w <= 1) {
		const float s = sine(p);
		return w ? s * std::fabs(s) : s;
	}
	p -= std::floor(p);
	if (p >= 0.5f)
		return 0.f;  // W3 to W8 say nothing in the second half
	const float s = sine(w >= 4 ? 2.f * p : p);
	switch (w) {
		case 2: return s;                    // half a sine
		case 3: return s * s;                // half a squared one (positive there)
		case 4: return s;                    // a whole sine in the first half
		case 5: return s * std::fabs(s);
		case 6: return std::fabs(s);         // two bumps
		default: return s * s;               // two squared bumps
	}
}

/// The ratios the first control walks: the chip's multiples, the half first. [Y]
constexpr int kRatios = 16;
inline float ratioOf(int i) { return i <= 0 ? 0.5f : static_cast<float>(i > 15 ? 15 : i); }

struct Voice {
	float p[4] = {};
	float fb1 = 0.f, fb2 = 0.f;  // operator 1's last two samples
	void reset() {
		p[0] = p[1] = p[2] = p[3] = 0.f;
		fb1 = fb2 = 0.f;
	}
	void start() { reset(); }
	/// One sample, about +-1. `inc[4]` cycles a sample, `level[4]` 0..1 (a modulator's: its
	/// index over kDepth), `w[4]` the waves, `feedback` 0..1 on operator 1.
	static constexpr float kDepth = 2.5f, kFeedback = 0.42f;
	float process(int algo, const float* inc, const float* level, const int* w, float feedback) {
		for (int i = 0; i < 4; i++) {
			p[i] += inc[i];
			p[i] -= std::floor(p[i]);
		}
		const float raw = wave(w[0], p[0] + kFeedback * feedback * 0.5f * (fb1 + fb2)), o1 = level[0] * raw;
		fb2 = fb1;
		fb1 = raw;  // before its level (est.; the chip takes it after): the control stays heard at a low index
		const float D = kDepth;
		float o2, o3, o4;
		switch (algo) {  // [T]
			case 0:  // 1 > 2 > 3 > 4
				o2 = level[1] * wave(w[1], p[1] + D * o1);
				o3 = level[2] * wave(w[2], p[2] + D * o2);
				return level[3] * wave(w[3], p[3] + D * o3);
			case 1:  // 1 + 2 > 3 > 4
				o2 = level[1] * wave(w[1], p[1]);
				o3 = level[2] * wave(w[2], p[2] + D * (o1 + o2));
				return level[3] * wave(w[3], p[3] + D * o3);
			case 2:  // 1 + (2 > 3) > 4
				o2 = level[1] * wave(w[1], p[1]);
				o3 = level[2] * wave(w[2], p[2] + D * o2);
				return level[3] * wave(w[3], p[3] + D * (o1 + o3));
			case 3:  // (1 > 2) + 3 > 4
				o2 = level[1] * wave(w[1], p[1] + D * o1);
				o3 = level[2] * wave(w[2], p[2]);
				return level[3] * wave(w[3], p[3] + D * (o2 + o3));
			case 4:  // 1 > 2, 3 > 4
				o2 = level[1] * wave(w[1], p[1] + D * o1);
				o3 = level[2] * wave(w[2], p[2]);
				o4 = level[3] * wave(w[3], p[3] + D * o3);
				return 0.7f * (o2 + o4);
			case 5:  // 1 > 2, 3, 4
				o2 = level[1] * wave(w[1], p[1] + D * o1);
				o3 = level[2] * wave(w[2], p[2] + D * o1);
				o4 = level[3] * wave(w[3], p[3] + D * o1);
				return 0.57f * (o2 + o3 + o4);
			case 6:  // 1 > 2, 3, 4 alone
				o2 = level[1] * wave(w[1], p[1] + D * o1);
				return 0.57f * (o2 + level[2] * wave(w[2], p[2]) + level[3] * wave(w[3], p[3]));
			default:  // all four side by side
				return 0.5f * (o1 + level[1] * wave(w[1], p[1]) + level[2] * wave(w[2], p[2]) + level[3] * wave(w[3], p[3]));
		}
	}
	/// Is operator `i` heard (a carrier) in `algo`?
	static bool carrier(int algo, int i) {
		static constexpr uint8_t kMask[8] = {0x8, 0x8, 0x8, 0x8, 0xA, 0xE, 0xE, 0xF};
		return (kMask[algo & 7] >> i) & 1;
	}
};

}  // namespace fm4
}  // namespace core
