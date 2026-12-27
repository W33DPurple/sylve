#pragma once
// (lot 2512, effets) WEARLOOP: a loop on the clock that keeps what is played,
// layer over layer, and wears; after Blooper and Mood (Chase Bliss). RECOLTE
// records takes, SYNC DLY and the tape echoes die away: here nothing leaves
// unless KEEP lets it, and each turn may be played wrong, the mistake recorded.
//
// The manual (ref/moteurs/blooper/SOURCES.md): Additive mode, "if you hear them,
// the recording can too"; Repeats, how fast the layers fade; Stability: wow,
// flutter, noise, filtering, the loop worn a little more each time; the modifiers
// Stepped Speed, Dropper, Scrambler, Stutter, reverse. (est.): eighths of the loop
// drawn one by one, all amounts, the old layers that give way to the new.
#include "Stretch.hpp"

namespace ins26 {

constexpr int kLoopLens = 6;
constexpr const char* kLabelsLoopLen[kLoopLens] = {"1/4", "1/2", "3/4", "1 BAR", "6/4", "2 BARS"};
constexpr float kLoopBeats[kLoopLens] = {1.f, 2.f, 3.f, 4.f, 6.f, 8.f};
enum Trick { TK_NONE, TK_OCTDN, TK_OCTUP, TK_REVERSE, TK_SHUFFLE, TK_STUTTER, TK_DROPS, kTricks };
constexpr const char* kLabelsTrick[kTricks] = {"NONE", "OCT DN", "OCT UP", "REVERSE", "SHUFFLE", "STUTTER", "DROPS"};
constexpr const char* kLabelsKeepIt[] = {"LAYER", "HOLD"};

struct WearLoopFx {
	static constexpr float kMemory = 10.5f;
	struct Tap {
		double at = 0.0;
		float step = 1.f, gain = 1.f;
	};
	Ring ring;
	Rng rng;
	Tap now, before;
	float sr = 48000.f, lagC = 0.f, fade = 1.f, live = 1.f, keep = 0.f, inEnv = 0.f, loopEnv = 0.f, lp[2] = {}, hp[2] = {}, tone[2] = {}, wow = 0.f, flut = 0.f, dampC = 1.f, toneC = 1.f, level = 1.f;
	double len = 0.0;
	/// (mot5 son) What plays against what the loop says, half a second of it: a bar played again
	/// lands on itself in phase, layer after layer (+7.5 LU on a bass that repeats).
	float xy = 0.f, xx = 0.f, yy = 0.f, meanC = 0.f;
	/// The same half second of what the loop adds, and of it against what plays: the two together
	/// stay within 3 dB of what plays (a bass whose notes the loop holds: +5 LU).
	float xw = 0.f, ww = 0.f;
	int slice = -1, stutter = 0, stutterLen = 0, count = 0;
	bool plain = true;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		ring.prepare(kMemory, sr);
		lagC = 1.f / (0.02f * sr);
		meanC = 1.f / (0.5f * sr);
		reset();
	}
	sons4::Fed fed;
	void reset() {
		ring.clear();
		fed.reset();
		now = before = Tap();
		fade = live = level = 1.f;
		keep = inEnv = loopEnv = wow = flut = 0.f;
		xy = xx = yy = xw = ww = 0.f;
		for (int c = 0; c < 2; c++)
			lp[c] = hp[c] = tone[c] = 0.f;
		len = 0.0;
		slice = -1;
		stutter = stutterLen = count = 0;
		plain = true;
	}
	void go(double at, float step, float gain) {
		before = now;
		now = {at, step, gain};
		fade = 0.f;
	}
	/// q: LENGTH, KEEP, WEAR, TRICK, AMOUNT, TONE, LEVEL, HOLD.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx& c) {
		const float wear = clamp01(q[2]), beats = kLoopBeats[sons4::pos(q[0], kLoopLens)];
		if ((count++ & 15) == 0) {
			dampC = 1.f - std::exp(-6.2831853f * std::min(20000.f * std::exp2(-3.f * wear), 0.45f * sr) / sr);
			toneC = 1.f - std::exp(-6.2831853f * std::min(500.f * std::exp2(5.4f * clamp01(q[5])), 0.45f * sr) / sr);
			double want = static_cast<double>(beats) * 60.0 / std::max(c.bpm, 20.f) * sr;
			while (2.0 * want > static_cast<double>(ring.size()) - 0.1 * sr)
				want *= 0.5;
			want = std::max(std::floor(want + 0.5), 0.05 * sr);
			if (std::fabs(want - len) > 1.0 && std::fabs(want - len) < 0.02 * len) {
				// The tempo slides: the head follows, the turn that plays goes on (one 5 ms fade at a time).
				if (fade >= 1.f) {
					go(now.at + len - want, now.step, now.gain);
					len = want;
				}
			}
			else if (std::fabs(want - len) > 1.0) {
				len = want;
				go(static_cast<double>(ring.w) - len, 1.f, 1.f);
				plain = true;
				slice = -1;
			}
		}
		const bool hold = fed.ok(l, r, static_cast<int>(len), sr) && q[7] > 0.5f;
		live += ((hold ? 0.f : 1.f) - live) * lagC;
		// An eighth of the loop begins: played as it is, or not.
		const double turn = c.beats / static_cast<double>(beats);
		const int s = static_cast<int>(8.0 * (turn - std::floor(turn)));
		if (s != slice) {
			const bool first = slice < 0;
			slice = s;
			const int trick = sons4::pos(q[3], kTricks);
			const double cut = len / 8.0, home = static_cast<double>(ring.w) - len;
			stutterLen = 0;
			if (!first && trick != TK_NONE && rng.chance(clamp01(q[4]))) {
				plain = false;
				switch (trick) {
					case TK_OCTDN: go(home, 0.5f, 1.f); break;
					case TK_OCTUP: go(home, 2.f, 1.f); break;
					case TK_REVERSE: go(home + cut, -1.f, 1.f); break;
					case TK_SHUFFLE: go(home - cut * static_cast<double>(1 + rng.below(7)), 1.f, 1.f); break;
					case TK_STUTTER:
						stutterLen = static_cast<int>(cut / static_cast<double>(2 << rng.below(2)));
						stutter = stutterLen;
						go(home, 1.f, 1.f);
						break;
					default: go(home, 1.f, 0.f); break;
				}
			}
			else if (!plain) {
				plain = true;
				go(home, 1.f, 1.f);
			}
		}
		if (stutterLen > 0 && --stutter <= 0) {
			stutter = stutterLen;
			go(now.at - static_cast<double>(stutterLen), 1.f, 1.f);
		}
		// Wow and flutter: the tape's place, never its length.
		float bend = 0.f;
		if (wear > 0.f) {
			wow += 0.55f / sr;
			wow -= std::floor(wow);
			flut += 5.3f / sr;
			flut -= std::floor(flut);
			bend = wear * sr * (0.0011f * std::sin(6.2831853f * wow) + 0.00006f * std::sin(6.2831853f * flut));
		}
		float y[2];
		const double last = static_cast<double>(ring.w) - 3.0;
		fade = std::min(1.f, fade + 1.f / (0.005f * sr));
		for (int k = 0; k < 2; k++) {
			y[k] = now.gain * ring.cubic(std::min(now.at - bend, last), k);
			if (fade < 1.f)
				y[k] = fade * y[k] + (1.f - fade) * before.gain * ring.cubic(std::min(before.at - bend, last), k);
		}
		now.at += now.step;
		before.at += before.step;
		const float in = std::max(std::fabs(l), std::fabs(r)) * live, out = std::max(std::fabs(y[0]), std::fabs(y[1]));
		inEnv += (in - inEnv) * (in > inEnv ? 0.01f : 1.f / (0.2f * sr));
		loopEnv += (out - loopEnv) * (out > loopEnv ? 0.01f : 1.f / (0.2f * sr));
		// The new layer pushes the old ones back as the loop fills: it never piles up.
		const float k = clamp01(q[1]), give = 0.3f * std::min(1.f, 0.25f * inEnv) * std::min(1.f, 0.2f * loopEnv);
		keep += ((hold || k > 0.985f ? 1.f : k) - keep) * lagC;
		const float round = keep * (1.f - give);
		xy += (l * y[0] + r * y[1] - xy) * meanC;
		xx += (l * l + r * r - xx) * meanC;
		yy += (y[0] * y[0] + y[1] * y[1] - yy) * meanC;
		// same: 1 = the loop says what plays, 0 = something else (the layers then add as they did);
		// have: how much of what plays it holds already, no need to write it twice.
		const float same = xy > 0.f ? std::min(1.f, xy * xy / (xx * yy + 1e-6f)) : 0.f, have = xy > 0.f ? same * std::min(1.f, xy / (xx + 1e-3f)) : 0.f;
		const float hum = 0.0006f * wear * std::min(1.f, loopEnv);
		float w[2];
		const float dry[2] = {l, r};
		for (int i = 0; i < 2; i++) {
			float x = y[i];
			if (wear > 0.f) {
				lp[i] += dampC * (x - lp[i]);
				x = lp[i] + hum * rng.bi();
			}
			hp[i] += (6.2831853f * 12.f / sr) * (x - hp[i]);
			w[i] = live * (1.f - round * have) * dry[i] + 5.f * ins24::holdLoop(0.2f * round * (x - hp[i]));
		}
		ring.put(w[0], w[1]);
		level += (1.2f * clamp01(q[6]) - level) * lagC;
		float wet[2];
		for (int i = 0; i < 2; i++) {
			tone[i] += toneC * (y[i] - tone[i]);
			wet[i] = level * (1.f - 0.75f * same) * tone[i];
		}
		xw += (dry[0] * wet[0] + dry[1] * wet[1] - xw) * meanC;
		ww += (wet[0] * wet[0] + wet[1] * wet[1] - ww) * meanC;
		// held, or nothing played over it: the loop at its own level.
		float room = 1.f;
		if (xx + 2.f * xw + ww > 2.f * xx) {
			const float w2 = ww + 1e-6f, fit = (std::sqrt(std::max(0.f, xw * xw + w2 * xx)) - xw) / w2;
			room = 1.f - live * clamp01((xx / w2 - 0.05f) / 0.15f) * (1.f - clamp01(fit));
		}
		l = dry[0] + room * wet[0];
		r = dry[1] + room * wet[1];
	}
};

}  // namespace ins26
