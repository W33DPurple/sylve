#pragma once
// (lot2012 rack) GROOVE OF A VOICE: each of Core's 16 channels can swing its
// own way. Pure C++17, no Rack header.
//
//   GROOVE  the template: GLOBAL (Core's SWING, in sixteenths or eighths as
//           Core says), STRAIGHT, MPC 54 / 58 / 62 % (sixteenths), SWING 8
//           (the triplet eighth, 2:1), SHUFFLE (the triplet sixteenth, 67 %)
//   SWING   how much of the template's swing, -100 % (straight) .. +100 %
//           (twice, at most the dotted sixteenth / the triplet eighth)
//   NUDGE   the whole voice early (-) or late (+), in ms, -30 .. +30
//
// Push Core keeps the three per channel (Volume > Device > SENDS, encoders
// 5-7; the XL's ESPACE, plane 2) and publishes them packed, by the Registry's
// cell of the machine on the channel (Registry::groove). 0 = GLOBAL, 0 %,
// 0 ms: the machine plays Core's ticks as before, to the sample.
//
// A machine with a groove plays its own clock: the Instrument warps Core's
// straight position (Transport::beatTicks) inside each beat, the four
// sixteenths of a beat starting at 6k + delay(k) ticks instead of 6k, and
// tells the machine a swing of 0 (it plays its steps straight on that clock).
// Every tick of a sixteenth swung is late by the same time: the step, its
// ratchets and its micro-timing move together; the bar lines do not move
// (a NUDGE moves them by its ms). A pushed voice (NUDGE < 0) runs ahead of
// Core's position: its tick comes early, nothing waits.
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace groove {

enum Tpl : uint8_t { G_GLOBAL, G_STRAIGHT, G_MPC54, G_MPC58, G_MPC62, G_SWING8, G_SHUFFLE, kTpls };
constexpr const char* kTplNames[kTpls] = {"GLOBAL", "STRAIGHT", "MPC 54%", "MPC 58%", "MPC 62%", "SWING 8", "SHUFFLE"};
constexpr int kAmountMax = 100;
constexpr int kNudgeMax = 30;  // ms
constexpr int kPPQN = 24;
constexpr int kStep = kPPQN / 4;  // a sixteenth, in ticks

struct Set {
	uint8_t tpl = G_GLOBAL;
	int8_t amount = 0;  // %
	int8_t nudge = 0;   // ms

	bool neutral() const { return tpl == G_GLOBAL && amount == 0 && nudge == 0; }
	uint32_t pack() const {
		return static_cast<uint32_t>(tpl < kTpls ? tpl : 0) | (static_cast<uint32_t>(static_cast<uint8_t>(amount)) << 8)
		       | (static_cast<uint32_t>(static_cast<uint8_t>(nudge)) << 16);
	}
	static Set unpack(uint32_t v) {
		Set s;
		s.tpl = static_cast<uint8_t>(v & 0xFFu);
		if (s.tpl >= kTpls)
			s.tpl = G_GLOBAL;
		int a = static_cast<int8_t>(static_cast<uint8_t>((v >> 8) & 0xFFu));
		int n = static_cast<int8_t>(static_cast<uint8_t>((v >> 16) & 0xFFu));
		s.amount = static_cast<int8_t>(a < -kAmountMax ? -kAmountMax : (a > kAmountMax ? kAmountMax : a));
		s.nudge = static_cast<int8_t>(n < -kNudgeMax ? -kNudgeMax : (n > kNudgeMax ? kNudgeMax : n));
		return s;
	}
	/// One detent of encoder `which` (0 GROOVE, 1 SWING, 2 NUDGE); `fine`
	/// (Shift): 1 % / 1 ms, else 5 % / 1 ms. True = it moved.
	bool turn(int which, int delta, bool fine) {
		const Set was = *this;
		if (which == 0) {
			int t = static_cast<int>(tpl) + (delta > 0 ? 1 : -1);
			tpl = static_cast<uint8_t>(t < 0 ? 0 : (t >= kTpls ? kTpls - 1 : t));
		}
		else if (which == 1) {
			int a = amount + delta * (fine ? 1 : 5);
			amount = static_cast<int8_t>(a < -kAmountMax ? -kAmountMax : (a > kAmountMax ? kAmountMax : a));
		}
		else {
			int n = nudge + delta;
			nudge = static_cast<int8_t>(n < -kNudgeMax ? -kNudgeMax : (n > kNudgeMax ? kNudgeMax : n));
		}
		return was.pack() != pack();
	}
};

/// The template's swing (0..1, Core's law) and whether it is in eighths,
/// before the amount; GLOBAL = Core's own.
inline void base(int tpl, float coreSwing, bool coreEighths, float& sw, bool& eighths) {
	eighths = false;
	switch (tpl) {
		case G_STRAIGHT: sw = 0.f; break;
		case G_MPC54: sw = 0.16f; break;  // 50 % + 25 % x swing = 54 %
		case G_MPC58: sw = 0.32f; break;
		case G_MPC62: sw = 0.48f; break;
		case G_SWING8: sw = 1.f; eighths = true; break;  // the "and" at 2/3 of the beat
		case G_SHUFFLE: sw = 2.f / 3.f; break;  // the off-beat sixteenth at 2/3 of its pair
		default: sw = coreSwing; eighths = coreEighths; break;
	}
}
/// The swing played (0..1) once the amount is taken.
inline float effSwing(const Set& s, float coreSwing, bool coreEighths, bool& eighths) {
	float sw = 0.f;
	base(s.tpl, coreSwing, coreEighths, sw, eighths);
	sw *= 1.f + static_cast<float>(s.amount) / 100.f;
	return sw < 0.f ? 0.f : (sw > 1.f ? 1.f : sw);
}
/// How late each sixteenth of a beat starts, in ticks (Core's law, the
/// fraction kept: core::swingDelayTicks with FINE SWING).
inline void delays(float sw, bool eighths, float d[4]) {
	d[0] = 0.f;
	if (eighths) {
		d[1] = 0.f;
		d[2] = sw * 4.f;
		d[3] = sw * 2.f;
	}
	else {
		d[1] = d[3] = sw * static_cast<float>(kPPQN / 8);
		d[2] = 0.f;
	}
}
/// Straight position `s` (ticks, fraction included) to the voice's own:
/// sixteenth k of each beat lasts from 6k + d[k] to 6(k+1) + d[k+1] straight.
inline double warp(double s, const float d[4]) {
	const double beat = std::floor(s / kPPQN);
	const double r = s - beat * kPPQN;
	double b[5];
	for (int k = 0; k < 4; k++)
		b[k] = k * kStep + static_cast<double>(d[k]);
	b[4] = kPPQN;
	int k = 3;
	while (k > 0 && r < b[k])
		k--;
	const double span = b[k + 1] - b[k];
	const double in = span > 1e-9 ? (r - b[k]) * kStep / span : 0.0;
	return beat * kPPQN + k * kStep + in;
}
/// The voice's position (ticks, fraction included) at Core's straight
/// position `s`, the tempo `bpm` (for the NUDGE).
inline double position(double s, const Set& g, float coreSwing, bool coreEighths, float bpm) {
	bool e8 = false;
	const float sw = effSwing(g, coreSwing, coreEighths, e8);
	float d[4];
	delays(sw, e8, d);
	const double ticksPerMs = static_cast<double>(bpm) * kPPQN / 60000.0;
	return warp(s - static_cast<double>(g.nudge) * ticksPerMs, d);
}

/// Encoder texts (8 characters).
inline void valueText(const Set& g, int which, char* out, size_t size) {
	if (which == 0)
		std::snprintf(out, size, "%s", kTplNames[g.tpl < kTpls ? g.tpl : 0]);
	else if (which == 1)
		std::snprintf(out, size, g.amount ? "%+d%%" : "0%%", static_cast<int>(g.amount));
	else
		std::snprintf(out, size, g.nudge ? "%+dms" : "0ms", static_cast<int>(g.nudge));
}
constexpr const char* kKnobNames[3] = {"GROOVE", "SWING", "NUDGE"};

}  // namespace groove
