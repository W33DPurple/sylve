#pragma once
// (lot 2412, moteurs) MANIS: six saws and their ruin, after the Manis Iteritas
// (Noise Engineering), written from its manual (ref/moteurs/manis/SOURCES.md).
//
// Documented:
//   S  six oscillators added; L the same under a pitch envelope; M two chains of
//      three oscillators in phase modulation, then two saws of the same pitch
//      summed (between a saw and a square); saws only;
//   SAW MOD   frac((2 s + 1) x), x the oscillator's value;
//   PROFUND   more oscillators out of phase, and a rate shaken at random until the
//             pitch blurs;
//   SMASH     a modulus in place of a folder;
//   BASH      the envelope into SMASH, PROFUNDITY and the filter, both ways;
//   LPF       two two-pole filters without resonance, that follow the pitch;
//   DECAY     a pop, then longer, at the end the envelope leaves the level alone.
// (est.): the six are the harmonics 1 to 6 at 1/n, the higher the sooner gone (as in
// a modal voice); the pitch envelope is an octave over 45 ms; the depths of M; the
// blur is 35 cents at most; every range. Not kept: the module's sample rate tied to
// the note; here four times the rate and a filter.
#include "Outils.hpp"

namespace moteurs {
namespace manis {

enum Mode { S, L, M, kModes };
constexpr const char* kModeSteps = "S|L|M";
constexpr int kPartials = 6, kCopies = 3;

constexpr float kOutGain[kModes] = {1.f, 1.f, 1.f};

struct Source {
	float sr = 48000.f, isr = 1.f / 48000.f, k = 0.01f;
	Duck duck;
	DcBlock dc;
	Down4 dn;
	Rng rng;
	Svf lp[2];
	float ph[kCopies] = {}, drift[kCopies] = {}, aim[kCopies] = {}, inc[kCopies] = {}, lvl[kCopies] = {1.f, 0.f, 0.f};
	float env[kPartials] = {}, dec[kPartials] = {}, bash = 0.f, bashDec = 0.f, sweep = 0.f, sweepDec = 0.f;
	float sm[5] = {}, smashNow = 1.f, sawNow = 1.f, norm = 1.f, wet = 0.f;
	float decayOf = -1.f;  // the last Decay worked out
	bool fresh = true;
	int left = 0, wander = 0;
	void setSampleRate(float s) {
		sr = s;
		isr = 1.f / s;
		k = 1.f - std::exp(-1.f / (0.002f * s));
		sweepDec = std::exp(-isr / 0.045f);
		decayOf = -1.f;
		duck.setSampleRate(s);
		dc.setSampleRate(s);
		reset();
	}
	void reset() {
		rng = Rng();
		for (int i = 0; i < kCopies; i++) {
			ph[i] = i / static_cast<float>(kCopies);
			drift[i] = aim[i] = 0.f;
		}
		std::fill(env, env + kPartials, 1.f);
		bash = sweep = 0.f;
		dn.reset();
		dc.reset();
		lp[0].reset();
		lp[1].reset();
		fresh = true;
		left = wander = 0;
	}
	/// A note begins. `sync`: the saws from their foot (the module: always, when it runs free).
	void start(bool sync) {
		std::fill(env, env + kPartials, 1.f);
		bash = sweep = 1.f;
		left = 0;
		if (sync)
			for (int i = 0; i < kCopies; i++)
				ph[i] = i / static_cast<float>(kCopies);
	}
	/// One sample, about +-4 V. All 0..1 but `bashAmt` (-1..1).
	float process(float hz, int mode, float smash, float sawMod, float prof, float bashAmt, float decay, float lpf) {
		duck.tick(mode);
		const float want[5] = {clampf(smash, 0.f, 1.f), clampf(sawMod, 0.f, 1.f), clampf(prof, 0.f, 1.f), clampf(bashAmt, -1.f, 1.f), clampf(lpf, 0.f, 1.f)};
		for (int i = 0; i < 5; i++)
			sm[i] = fresh ? want[i] : sm[i] + k * (want[i] - sm[i]);
		fresh = false;
		if (left-- <= 0) {
			left = 7;
			const float b = bash * sm[3];
			const float p = clampf(sm[2] + 0.5f * b, 0.f, 1.f), s = clampf(sm[0] + 0.7f * b, 0.f, 1.f), f = clampf(sm[4] + 0.8f * b, 0.f, 1.f);
			smashNow = 1.f + 9.f * s * s;
			sawNow = 1.f + 2.f * sm[1];
			lvl[1] = std::min(1.f, 2.f * p);
			lvl[2] = clampf(2.f * p - 1.f, 0.f, 1.f);
			norm = 1.f / std::sqrt(1.f + lvl[1] * lvl[1] + lvl[2] * lvl[2]);
			if (--wander <= 0) {
				wander = static_cast<int>(sr / 8.f / 90.f);
				for (float& x : aim)
					x = rng.bi();
			}
			const float pitch = duck.now == L ? sweep : 0.f;
			for (int i = 0; i < kCopies; i++) {
				drift[i] += 0.05f * (aim[i] - drift[i]);
				// the copies lean apart (their mean on the note), the blur over it
				inc[i] = std::min(hz * pow2(pitch + p * (drift[i] * 35.f + (i == 1 ? 6.f : (i == 2 ? -6.f : 0.f))) / 1200.f) * isr, 0.2f) * 0.25f;
			}
			const float cut = std::min(hz * pow2(f * 9.f - 0.5f), 0.45f * sr);
			lp[0].set(cut * isr, 0.7f);
			lp[1].set(cut * isr, 0.7f);
			wet += (f > 0.985f ? -0.02f : 0.02f);
			wet = clampf(wet, 0.f, 1.f);
			if (decay != decayOf) {
				decayOf = decay;
				const float t = 0.03f * pow2(decay * 8.f);  // 30 ms .. 8 s
				for (int i = 0; i < kPartials; i++)
					dec[i] = decay > 0.97f ? 1.f : std::exp(-isr * (1.f + 0.6f * i) / t);
				bashDec = std::exp(-isr / std::min(t, 0.6f));
			}
		}
		bash *= bashDec;
		sweep *= sweepDec;
		static constexpr float amp[kPartials] = {1.f, 1.f / 2, 1.f / 3, 1.f / 4, 1.f / 5, 1.f / 6};
		alignas(32) float g[8] = {};
		for (int i = 0; i < kPartials; i++) {
			env[i] *= dec[i];
			g[i] = env[i] * amp[i];
		}
		auto saw = [](float p) { return 2.f * wrap01(p) - 1.f; };
		auto ruin = [&](float x) { return 2.f * wrap01(0.5f * sawNow * x + 0.5f) - 1.f; };  // -1..1 folded over by modulus
		for (int q = 0; q < 4; q++) {
			float y = 0.f;
			for (int c = 0; c < kCopies; c++) {
				ph[c] += inc[c];
				if (ph[c] >= 1.f)
					ph[c] -= 1.f;
				if (lvl[c] <= 0.f)
					continue;
				float x = 0.f;
				if (duck.now != M) {
					static constexpr float nth[8] = {1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 0.f, 0.f};
					for (int i = 0; i < 8; i++) {  // the six partials (eight places: one vector); all is positive here
						const float s = ph[c] * nth[i], v = sawNow * (s - static_cast<float>(static_cast<int32_t>(s)) - 0.5f) + 4.5f;
						x += g[i] * (2.f * (v - static_cast<float>(static_cast<int32_t>(v))) - 1.f);
					}
					x *= 0.8f;
				}
				else {
					// two chains, on the harmonics 1 2 3 and 1 4 5; each ends in two saws half apart
					const float a = saw(ph[c] * 2.f + 0.25f * g[2] * 3.f * saw(ph[c] * 3.f)), b = saw(ph[c] * 4.f + 0.2f * g[4] * 5.f * saw(ph[c] * 5.f));
					const float p1 = ph[c] + 0.2f * g[1] * 2.f * a, p2 = ph[c] + 0.15f * g[3] * 4.f * b;
					x = 0.6f * env[0] * (ruin(saw(p1)) - 0.5f * saw(p1 + 0.5f)) + 0.4f * env[1] * (ruin(saw(p2)) - 0.5f * saw(p2 + 0.5f));
				}
				y += x * lvl[c];
			}
			y *= norm;
			// SMASH: what passes the rails comes in by the other side
			dn.push(2.f * wrap01(0.5f * smashNow * y * 0.9f + 0.5f) - 1.f);
		}
		float y = dn.out();
		lp[0].step(y);
		lp[1].step(lp[0].lp);
		y = mixf(y, lp[1].lp, wet);
		return dc.process(y * kOutGain[duck.now]) * 4.f * duck.g;
	}
};

}  // namespace manis
}  // namespace moteurs
