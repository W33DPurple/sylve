#pragma once
// (2026-12-25, lot 2412 moteurs 4) What BOWED rubs besides its strings: five
// instruments whose sound is made by friction on something that is not a
// violin's string (BODY, after BASS: a patch of before keeps its body).
//   GLASS     the glass armonica, a wet finger on the rim of a glass
//   SAW       the musical saw, bowed at its sweet spot
//   WATERPH   the waterphone's bronze rods on their bowl of water
//   DAXO      the daxophone: a wooden tongue, bowed, that almost speaks
//   INTONA    Russolo's intonarumori: a cranked wheel on a string, a drum skin, a horn
//
// THE MODEL. Each voice is a set of modes (damped rotations) pushed together by
// one friction force: the bow's hair, the finger, the wheel takes them along while
// it sticks and lets go past a speed (F falls when the slip grows: the falling
// part of the curve feeds the vibration, McIntyre, Schumacher and Woodhouse
// 1983). The force is bounded, the modes are lossy: nothing can run away. A
// weak push on a slow-dying mode gives a near sine that grows and rings (glass,
// saw); a strong one on harmonic modes gives the stick-slip saw (daxophone,
// wheel). Sources: ref/moteurs/frottes/SOURCES.md; numbers marked est. are ours.
// Pure C++17, nothing allocated, no code taken from elsewhere.
#include "Waveguide.hpp"

namespace bowed {
namespace rub {

using namespace phys;

constexpr int kModes = 10;
enum Kind { GLASS, SAW, WATER, DAXO, INTONA, COUNT };

struct Def {
	int modes;
	bool harmonic;         // the modes are 1, 2, 3...: `ratio` unused
	float ratio[5];
	float out[5];          // what is heard of each (harmonic: k^-out[0])
	float feed[5];         // how much the friction feeds each (harmonic: all 1)
	float grow;            // the push: per second (inharmonic) or x the note's Hz (harmonic)
	float t60, slope;      // T60 (s) at C4 of the first mode; per octave up x 2^-slope
	float alpha;           // a mode n times higher dies n^alpha faster
	float force;           // how much of the friction itself is heard
	float vib, vibRate;    // the vibrato's depth and speed against the strings'
	float peak[3][3];      // the body: Hz, Q, gain
	float level;           // calibrated (tests/moteurs/acoustique.cpp)
};
constexpr Def kDefs[COUNT] = {
	// GLASS: modes near n^2 [Rossing 1994: a wineglass vibrates as a bell; rubbed, (2,0) and
	// its harmonics]; the four ratios est. from the thin ring, (n^2 - 1)-like.
	{4, false, {1.f, 2.32f, 4.25f, 6.63f, 0.f}, {1.f, 0.22f, 0.1f, 0.05f, 0.f}, {1.f, 0.12f, 0.06f, 0.03f, 0.f}, 70.f, 3.f, 0.5f, 0.6f, 0.05f, 0.6f, 0.9f,
	 {{620.f, 1.2f, 0.25f}, {1900.f, 1.5f, 0.2f}, {4200.f, 1.5f, 0.15f}}, 1.9f},
	// SAW: one mode trapped at the S curve's inflection, nearly pure, ringing for seconds
	// [Scott & Woodhouse; Shankar, Bryde, Mahadevan 2022]; the next ones weak (est.).
	{3, false, {1.f, 2.71f, 5.2f, 0.f, 0.f}, {1.f, 0.05f, 0.02f, 0.f, 0.f}, {1.f, 0.05f, 0.02f, 0.f, 0.f}, 55.f, 4.f, 0.4f, 0.5f, 0.03f, 1.6f, 1.05f,
	 {{900.f, 0.8f, 0.2f}, {2600.f, 1.2f, 0.12f}, {5200.f, 1.5f, 0.1f}}, 3.5f},
	// WATER: rods clamped at one end, 1 : 6.27 : 17.5 [Euler-Bernoulli], with the rods round them
	// answering through the bowl (2.76, 4.1: est.); bowing elsewhere on a rod brings an overtone out [Waters].
	{5, false, {1.f, 2.76f, 4.1f, 6.27f, 17.55f}, {1.f, 0.5f, 0.35f, 0.4f, 0.15f}, {1.f, 0.3f, 0.2f, 0.3f, 0.1f}, 50.f, 6.f, 0.3f, 0.35f, 0.06f, 0.5f, 0.35f,
	 {{310.f, 3.f, 0.7f}, {840.f, 4.f, 0.5f}, {2300.f, 3.f, 0.4f}}, 1.5f},
	// DAXO: the tongue held in the slip-stick, wood, a throat that the dax moves.
	{9, true, {}, {0.7f, 0.f, 0.f, 0.f, 0.f}, {}, 1.6f, 0.14f, 0.5f, 0.35f, 0.12f, 1.6f, 1.f,
	 {{420.f, 2.f, 0.6f}, {1150.f, 2.5f, 0.6f}, {2700.f, 2.f, 0.35f}}, 2.1f},
	// INTONA: string, drum skin, horn [Serafin & De Goetzen 2005].
	{10, true, {}, {0.45f, 0.f, 0.f, 0.f, 0.f}, {}, 2.2f, 0.35f, 0.4f, 0.3f, 0.1f, 0.5f, 0.8f,
	 {{190.f, 1.8f, 0.9f}, {520.f, 2.2f, 0.8f}, {1500.f, 1.4f, 0.6f}}, 1.f},
};

/// One player's modes.
struct Modes {
	float re[kModes] = {}, im[kModes] = {}, c[kModes] = {}, s[kModes] = {}, r[kModes] = {}, amp[kModes] = {}, push[kModes] = {}, feed[kModes] = {};
	int n = 0;
	int stale = 0;         // the losses and the levels: every 8th tuning, or when the ring changes
	float ringWas = -1.f;
	float second = 0.f;  // inharmonic: the second harmonic of the first mode, heard
	float detune = 0.f, pan = 0.f;
	Vibrato vib;
	void clear() {
		for (int k = 0; k < kModes; k++)
			re[k] = im[k] = 0.f;
		stale = 0;
	}
};

struct Voice {
	Modes m[3];
	Biquad throat[2];
	float throatGain = 0.f;
	float wheel = 0.f;     // INTONA: the notch under the string
	float water = 0.f;     // WATER: where it slops
	float forceLp = 0.f;
	void clear() {
		for (Modes& x : m)
			x.clear();
		throat[0].reset();
		throat[1].reset();
		wheel = forceLp = 0.f;
	}
};

/// What the modes are for a note at `f`, a ring of `t60` seconds (`brightness`, `pos` 0..1).
inline void tune(Modes& x, const Def& d, float f, float t60, float bright, float pos, float water, float sr) {
	const float top = 0.42f * sr;
	if (x.n < d.modes && f * (d.harmonic ? static_cast<float>(x.n + 1) : d.ratio[x.n]) <= top)
		x.stale = 0;  // a mode comes back under Nyquist: its losses with it
	int n = 0;
	const float w1 = kTwoPi * f / sr;
	const float c1 = std::cos(w1), s1 = std::sin(w1);
	float ck = 1.f, sk = 0.f;
	const bool losses = --x.stale < 0 || t60 != x.ringWas;
	if (losses) {
		x.stale = 7;
		x.ringWas = t60;
		t60 *= std::exp2(-d.slope * std::log2(f / 261.63f));
	}
	const float tilt = 1.3f - 1.f * bright;  // BRIGHT: how fast the high modes die and fade
	const float per = d.harmonic ? d.grow * f / sr : d.grow / sr;
	float sum = 0.f;
	for (int k = 0; k < d.modes; k++) {
		const float ratio = d.harmonic ? static_cast<float>(k + 1) : d.ratio[k] * (k ? 1.f + water * 0.02f * static_cast<float>(k & 1 ? 1 : -1) : 1.f);
		if (f * ratio > top)
			break;
		if (d.harmonic) {
			const float c = ck * c1 - sk * s1;
			sk = sk * c1 + ck * s1;
			ck = c;
			x.c[k] = ck;
			x.s[k] = sk;
		}
		else {
			const float w = w1 * ratio;
			x.c[k] = k ? std::cos(w) : c1;
			x.s[k] = k ? std::sin(w) : s1;
		}
		const float lg = losses ? std::log2(ratio) : 0.f;
		if (losses)
			x.r[k] = std::exp(-6.9078f / (t60 * std::exp2(-lg * d.alpha * 2.f * tilt) * sr));
		x.c[k] *= x.r[k];
		x.s[k] *= x.r[k];
		if (d.harmonic) {
			// Where it is rubbed is a comb on the harmonics, never on the first.
			if (losses)
				x.amp[k] = std::exp2(-lg * (d.out[0] + 1.2f * (tilt - 0.8f)));
			else {
				x.push[k] = x.feed[k] * per;
				sum += x.push[k];
				n++;
				continue;
			}
			const float node = k ? 0.35f + 0.65f * std::fabs(std::sin(kPi * ratio * (0.07f + 0.36f * pos))) : 1.f;
			x.feed[k] = node;
			x.push[k] = per * node;
		}
		else {
			x.push[k] = per * d.feed[k] * (k ? 0.35f + 1.3f * pos : 1.f);
			if (losses)
				x.amp[k] = d.out[k] * (k ? std::exp2(1.6f * (bright - 0.5f)) * (0.4f + 1.2f * pos) : 1.f);
		}
		sum += x.push[k];
		n++;
	}
	// A glass, a blade, a rod rubbed sing their mode and its harmonics [Rossing]: POSITION brings them.
	x.second = d.harmonic ? 0.f : 0.5f * pos * (0.5f + bright);
	const float most = 0.2f;  // the explicit friction stays a friction
	if (sum > most)
		for (int k = 0; k < n; k++)
			x.push[k] *= most / sum;
	for (int k = n; k < x.n; k++)
		x.re[k] = x.im[k] = 0.f;
	x.n = n;
}

/// One sample of a player's modes under a bow at speed `vb` pressed by `fe` (0: lifted).
inline float step(Modes& x, float vb, float fe, float grain, float& force) {
	float v = 0.f;
	for (int k = 0; k < x.n; k++) {
		const float re = x.c[k] * x.re[k] - x.s[k] * x.im[k];
		x.im[k] = x.s[k] * x.re[k] + x.c[k] * x.im[k];
		x.re[k] = re;
		v += re;
	}
	force = 0.f;
	if (fe > 1e-5f) {
		const float q = (vb * (1.f + grain) - v) / (0.45f * vb);
		force = fe * vb * 2.f * q / (1.f + q * q);
		for (int k = 0; k < x.n; k++)
			x.re[k] += x.push[k] * force;
	}
	float y = 0.f;
	for (int k = 0; k < x.n; k++)
		y += x.amp[k] * x.im[k];
	if (x.second > 0.f)
		y += x.second * 2.f * x.re[0] * x.im[0] / (vb > 0.05f ? vb + 0.2f * std::fabs(x.re[0]) : 0.05f);
	return y;
}

}  // namespace rub
}  // namespace bowed
