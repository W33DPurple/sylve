#pragma once
// (lot 6, effets) SWEEPSYN: every note starts a synth. A sub, an octave and a square made
// from what plays, a filter that leaves one place and arrives at another at each note
// whatever its level, an attack that can be wiped out: a bass bows, a drum breathes.
// AUTOWAH and SHERMAN follow the level (a soft note opens less); PLL and SUBWOOF make an
// octave and have no sweep (tests/moteurs/x2612_voisins.cpp).
//
// After the Micro Synth of Electro-Harmonix; its manual (ref/moteurs/sweepsyn/SOURCES.md):
// four voices "completely independent"; the sub and the octave "only track single notes";
// ATTACK DELAY "can completely remove the initial attack"; the sweep goes from START to STOP
// at RATE, STOP is "the resting frequency", equal they make no sweep; TRIGGER too high, "the
// filter may stutter". (est.): the way the voices are made, every range, one BLEND in place
// of four faders.
#include "Common.hpp"

namespace ins29 {
constexpr int kSynVoices = 8;
constexpr const char* kLabelsSynVoice[kSynVoices] = {"ALL", "SUB", "OCTAVE", "SQUARE", "SUB+OCT", "SUB+SQR", "OCT+SQR", "NONE"};

struct SweepSynFx {
	Knobs<8> k;
	OnePole low[2], up, dc, dcs;
	Svf f1[2], f2[2];
	float sr = 48000.f, hi = 0.f, lo = 0.f, body = 0.f, fast = 0.f, slow = 0.f, top = 0.f, at = 1.f, sweep = 1.f, vca = 1.f, hz = 500.f, ease[4] = {};
	float kp = 0.f, ku = 0.f, k30 = 0.f, k20 = 0.f, ratio = 2.f, ta = 0.f, step = 0.f, fa = 500.f, span = 0.f;  // the laws of the knobs, every 8 samples
	int wait = 0, count = 0;
	bool set = false, flip = false;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		kp = poleOf(320.f, sr);
		ku = poleOf(900.f, sr);
		k30 = poleOf(30.f, sr);
		k20 = poleOf(20.f, sr);
		reset();
	}
	void reset() {
		k.reset();
		for (int e = 0; e < 2; e++) {
			low[e] = OnePole();
			f1[e].reset();
			f2[e].reset();
		}
		up = dc = dcs = OnePole();
		hi = lo = body = fast = slow = top = 0.f;
		at = sweep = vca = 1.f;
		hz = 500.f;
		for (float& x : ease)
			x = 0.f;
		wait = count = 0;
		set = flip = false;
	}
	static float freq(float v) { return expMap(v, 60.f, 9000.f); }
	static float attack(float v) { return v < 0.01f ? 0.f : expMap(v, 0.01f, 1.2f); }
	static float rate(float v) { return expMap(v, 0.02f, 4.f); }
	/// q: VOICE, BLEND, ATTACK, START, STOP, RATE, RESO, TRIG.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		k.run(q, sr);
		if ((count & 7) == 0) {
			ratio = expMap(1.f - k[7], 1.12f, 4.f);
			ta = attack(k[2]);
			step = 1.f / (rate(k[5]) * sr);
			fa = freq(k[3]);
			span = std::log2(freq(k[4]) / fa);
		}
		const float x = 0.5f * (l + r), a = std::max(std::fabs(l), std::fabs(r));
		// A note: the level jumps over its own of just before.
		fast = a > fast ? fast + (a - fast) * std::min(1.f, 1.f / (0.0008f * sr)) : fast * (1.f - 1.f / (0.02f * sr));
		slow += (fast - slow) * std::min(1.f, 1.f / ((fast > slow ? 0.03f : 0.05f) * sr));
		top = std::max(fast, top * (1.f - 1.f / (4.f * sr)));
		if (wait > 0)
			wait--;
		else if (fast > slow * ratio + 0.002f && fast > 0.04f * top) {
			wait = static_cast<int>(0.07f * sr);
			at = 0.f;
			sweep = 0.f;
		}
		// Its period: the lows, their crest and their trough one after the other.
		const float y = low[1].lp(low[0].lp(x, kp), kp), fall = 1.f - 1.f / (0.06f * sr);
		hi = std::max(y, hi * fall);
		lo = std::min(y, lo * fall);
		if (!set && y > 0.6f * hi && hi > 0.004f) {
			set = true;
			flip = !flip;
		}
		else if (set && y < 0.6f * lo)
			set = false;
		body += (std::fabs(x) - body) * std::min(1.f, 1.f / (0.012f * sr));
		// The voices, about as loud as what made them.
		const int v = pos(q[0], kSynVoices);
		constexpr float give[kSynVoices][3] = {{1.f, 0.7f, 0.6f}, {1.5f, 0.f, 0.f}, {0.f, 1.5f, 0.f}, {0.f, 0.f, 1.2f}, {1.2f, 1.f, 0.f}, {1.2f, 0.f, 0.8f}, {0.f, 1.f, 0.9f}, {0.f, 0.f, 0.f}};
		const float ks = std::min(1.f, 1.f / (0.004f * sr));
		for (int i = 0; i < 3; i++)
			ease[i] += ks * (give[v][i] - ease[i]);
		const float turn = flip ? 1.f : -1.f;
		ease[3] += std::min(1.f, 1.f / (0.0004f * sr)) * (turn - ease[3]);
		const float sub = 2.f * y * ease[3];
		const float oct = 2.6f * dc.hp(std::fabs(up.lp(x, ku)), k30);
		const float sqr = 1.6f * body * dcs.hp(std::tanh(9.f * y / std::max(0.02f, 0.5f * (hi - lo))), k20);
		const float made = ease[0] * sub + ease[1] * oct + ease[2] * sqr;
		// The attack wiped out, then the filter on its way.
		at = std::min(1.f, at + 1.f / (std::max(ta, 0.001f) * sr));
		const float wantV = ta <= 0.f ? 1.f : at * at * (3.f - 2.f * at);
		vca += (wantV - vca) * std::min(1.f, 1.f / (0.002f * sr));
		sweep = std::min(1.f, sweep + step);
		const float go = 1.f - (1.f - sweep) * (1.f - sweep), want = fa * std::exp2(span * go);
		hz += (want - hz) * std::min(1.f, 1.f / (0.0025f * sr));
		if ((count++ & 7) == 0)
			for (int e = 0; e < 2; e++) {
				f1[e].set(hz, 0.62f, sr);
				f2[e].set(hz, 0.7f + 7.f * k[6] * k[6], sr);
			}
		float* side[2] = {&l, &r};
		const float in = 1.f - 0.75f * k[1], out = 1.25f / (1.f + 0.5f * k[6]);
		for (int e = 0; e < 2; e++) {
			const float z = in * *side[e] + k[1] * made;
			f1[e].run(z);
			f2[e].run(6.f * std::tanh(f1[e].lp / 6.f));
			*side[e] = sons4::knee12(out * vca * f2[e].lp);
		}
		if (mono)
			r = l;
	}
};
}  // namespace ins29
