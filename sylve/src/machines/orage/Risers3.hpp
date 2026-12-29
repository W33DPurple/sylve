#pragma once
// ORAGE — (lot 23, 2026-12-28) THE BUILD-UPS AND THE HITS IN LAYERS. The pads, their names and
// their controls stay; what each plays is thicker, and moves:
//   NOISE UP   the band of air that climbs, an air over it that opens at the end, and a pulse on
//              the beat that sets in at half way: eighths, sixteenths, thirty-seconds, deeper and
//              deeper (the density that rises, not the level alone)
//   PITCH UP   six saws spread left to right over the sub (there were two), the same pulse, lighter
//   ROLL       a snare: two skins whose pitch falls, wires that differ left and right, accents on
//              the beats and a hand that is never twice the same, shorter as it goes faster
//   REVCYM     a cymbal played backwards: six partials that beat, the treble coming last
//   IMPACT     its kick and its sub on one note, Core's root (they beat 5 Hz apart: a hole every
//              fifth of a second), a crack, and a tail of air that closes over Size
// Pure C++17, nothing allocated; the state lives in the RiserVoice of the pad (Chain.hpp).
#include "Risers2.hpp"

namespace orage {

struct RiserLayers {
	Saw saw[6];
	Svf air[2], wires[2], ring[2];
	OnePole dark[2];
	float metal[6] = {};  // phases, 0..1
	float skin[2] = {};
	float accent = 1.f, bend = 0.f;
	float pulse = 1.f;    // glided: no click
	int hits = 0;
};

/// The pulse of a build-up at progress `p`, on the grid of the beat (`pos` in ticks: every build-up
/// lands on a bar line). Nothing over the first half, then each division opens and falls back, by
/// `depth` at the end.
inline float buildPulse(RiserLayers& x, double pos, float p, float depth, float sr) {
	float to = 1.f;
	if (p > 0.5f) {
		const double rate = p < 0.75f ? 12.0 : p < 0.9f ? 6.0 : 3.0;
		const float ph = static_cast<float>(pos / rate - std::floor(pos / rate));
		to = 1.f - depth * smoothstep((p - 0.5f) / 0.4f) * smoothstep(ph * 1.25f) * (1.f - smoothstep((p - 0.975f) / 0.012f));  // open again into the 1
	}
	x.pulse += (to - x.pulse) * std::min(1.f, 1.f / (0.0015f * sr));
	return x.pulse;
}

/// NOISE UP's air: the noise over 5 kHz, opened over the last third.
inline float airSample(Svf& f, float n, float p, float sr) {
	f.set(5000.f + 4000.f * p, 0.7f, sr);
	f.process(n);
	return f.hp * 0.55f * p * p * p;
}

/// PITCH UP: six saws around `hz`, `det` semitones to the outer ones, three a side.
inline void sawsSample(RiserLayers& x, float hz, float det, float sr, float& yl, float& yr) {
	static constexpr float kAt[6] = {-1.f, 0.25f, 0.6f, 1.f, -0.2f, -0.65f};
	static constexpr float kPhase[6] = {0.13f, 0.71f, 0.37f, 0.59f, 0.05f, 0.83f};
	if (x.hits == 0) {
		x.hits = 1;
		for (int i = 0; i < 6; i++)
			x.saw[i].phase = kPhase[i];
	}
	float y[2] = {};
	for (int i = 0; i < 6; i++)
		y[i / 3] += x.saw[i].step(hz * (1.f + 0.05776f * det * kAt[i]), sr);  // 0.05776 = ln 2 / 12
	yl = 0.6f * y[0];
	yr = 0.6f * y[1];
}

/// ROLL: a hit of the snare starts. `strong` on a beat.
inline void snareHit(RiserLayers& x, bool strong, Noise& n) {
	x.accent = (strong ? 1.f : 0.72f) * (1.f + 0.12f * n.white());
	x.bend = 1.f + 0.02f * n.white();
	x.skin[0] = x.skin[1] = 0.f;
	x.hits++;
}
/// One sample of it, `env` the envelope of the hit (1 -> 0), `pitch` the rise of the roll (1 .. 2),
/// `tone` 0..1 the wires, white noise `n1`, `n2`.
inline void snareSample(RiserLayers& x, float env, float pitch, float tone, float n1, float n2, float sr, float& yl, float& yr) {
	const float hz = 185.f * pitch * x.bend * (1.f + 0.55f * env * env * env * env);  // the skin falls to its pitch
	x.skin[0] += hz / sr;
	x.skin[1] += 1.593f * hz / sr;
	x.skin[0] -= std::floor(x.skin[0]);
	x.skin[1] -= std::floor(x.skin[1]);
	const float body = (0.62f * fastSin01(x.skin[0]) + 0.3f * fastSin01(x.skin[1])) * env * env;
	const float fc = expMap(tone, 1700.f, 5200.f);
	for (int ch = 0; ch < 2; ch++) {
		x.wires[ch].set(fc, 0.75f, sr);
		x.wires[ch].process(ch ? 0.35f * n1 + n2 : n1 + 0.35f * n2);
		(ch ? yr : yl) = (body + (0.75f * x.wires[ch].bp + 0.4f * x.wires[ch].hp) * env) * x.accent;
	}
}

/// REVCYM: a cymbal backwards at progress `p`, before its swell.
inline void cymbalSample(RiserLayers& x, float p, float tone, float n1, float n2, float sr, float& yl, float& yr) {
	static constexpr float kHz[6] = {2127.f, 3041.f, 4177.f, 5413.f, 6893.f, 8543.f};
	float s[6];
	for (int i = 0; i < 6; i++) {
		x.metal[i] += kHz[i] / sr;
		x.metal[i] -= std::floor(x.metal[i]);
		s[i] = fastSin01(x.metal[i]);
	}
	const float a = s[0] * s[3] + 0.8f * s[2] * s[4] + 0.5f * s[5], b = s[1] * s[4] + 0.8f * s[0] * s[5] + 0.5f * s[3];
	const float low = expMap(tone, 1200.f, 6000.f), top = expMap(p, 2500.f, 17000.f);  // the treble of a cymbal goes first: backwards it comes last
	for (int ch = 0; ch < 2; ch++) {
		x.ring[ch].set(low, 0.6f, sr);
		x.dark[ch].set(top, sr);
		x.ring[ch].process(0.75f * (ch ? n2 : n1) + 0.65f * (ch ? b : a));
		(ch ? yr : yl) = x.dark[ch].lp(x.ring[ch].hp);
	}
}

/// The root of the rack where a sub is felt and heard, 36 .. 69 Hz.
inline float subHz(int root) {
	const float hz = 32.7032f * std::exp2(static_cast<float>(root) / 12.f);
	return hz < 36.f ? 2.f * hz : hz;
}

/// One sample of IMPACT, `t` seconds after it, before its level: the kick that falls on the root,
/// the sub that stays on it, the crack, the tail of air.
inline void impactSample(RiserLayers& x, float (&phase)[4], float t, float size, float tone, float sub, int root, float n1, float n2, float sr, float& yl, float& yr) {
	const float hz = subHz(root);
	phase[0] += (hz + 130.f * std::exp(-t / 0.035f)) / sr;
	phase[0] -= std::floor(phase[0]);
	const float s = fastSin01(phase[0]);
	// one oscillator: the kick is its beginning, the sub what stays of it
	const float low = s * (0.85f * std::exp(-t / (0.3f * size)) + 0.6f * sub * std::exp(-t / (1.1f * size)));
	const float crack = expMap(tone, 1500.f, 11000.f);
	const float open = 220.f + (crack - 220.f) * std::exp(-t / (0.45f * size));
	const float air = 0.3f * std::exp(-t / (0.75f * size)) + 1.3f * std::exp(-t / 0.045f);
	for (int ch = 0; ch < 2; ch++) {
		x.air[ch].set(open, 0.7f, sr);
		x.air[ch].process(ch ? 0.25f * n1 + n2 : n1 + 0.25f * n2);
		(ch ? yr : yl) = std::tanh(1.25f * (low + x.air[ch].lp * air)) / 1.1f;
	}
}

}  // namespace orage
