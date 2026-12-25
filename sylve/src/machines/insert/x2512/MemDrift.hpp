#pragma once
// (lot 2512, effets) MEMDRIFT: a memory that drifts; after Cosmos (SOMA). Four
// lines whose lengths never agree and never stand still, each handing part of
// what it holds to the next: a phrase comes back in another order, for minutes.
// No clock at all. GRAINS and MIST cut, the echoes repeat; this one does neither.
//
// The maker's texts (ref/moteurs/cosmos/SOURCES.md): recorded into a network of
// several delay lines, moved by slow oscillators, "constant recombinations"; the
// SUPPRESSOR, by which arriving sounds push the recorded ones out; a limiter
// that holds the overload. (est.): four lines, the ratios, the walks, the turn.
#include "WearLoop.hpp"

namespace ins26 {

struct MemDriftFx {
	static constexpr float kMemory = 5.3f;
	static constexpr float kRatio[4] = {1.f, 0.8347f, 0.6911f, 0.5439f};
	Ring ring[2];  // lines 0 and 1, lines 2 and 3
	Rng rng;
	float sr = 48000.f, lagC = 0.f, walk[4] = {}, mid[4] = {}, to[4] = {}, lp[4] = {}, hp[4] = {}, inEnv = 0.f, base = -1.f, g = 0.f, live = 1.f, level = 0.f, turnS = 0.f, turnC = 1.f, damp = 0.5f, slow = 0.f, drift = 0.f, angle = 0.f, want = 0.f;
	int next[4] = {}, count = 0;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		for (Ring& r : ring)
			r.prepare(kMemory, sr);
		lagC = 1.f / (0.02f * sr);
		reset();
	}
	void reset() {
		for (Ring& r : ring)
			r.clear();
		for (int i = 0; i < 4; i++) {
			walk[i] = mid[i] = to[i] = lp[i] = hp[i] = 0.f;
			next[i] = 0;
		}
		inEnv = g = level = slow = drift = angle = 0.f;
		base = -1.f;
		live = 1.f;
		count = 0;
	}
	static float seconds(float v) { return 0.15f * std::exp2(4.9f * clamp01(v)); }  // 0.15 .. 4.5 s
	/// q: TIME, MEMORY, DRIFT, CROSS, YIELD, TONE, LEVEL, HOLD.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		const bool hold = q[7] > 0.5f;
		if ((count++ & 15) == 0) {
			want = seconds(q[0]) * sr;
			const float a = angle += (0.7853982f * clamp01(q[3]) - angle) * std::min(1.f, 16.f * lagC);
			if (base < 0.f)
				base = want;
			turnS = std::sin(a);
			turnC = std::cos(a);
			damp = 1.f - std::exp(-6.2831853f * std::min(900.f * std::exp2(4.3f * clamp01(q[5])), 0.45f * sr) / sr);
			slow = 16.f / (1.1f * sr);
			for (int i = 0; i < 4; i++) {
				if ((next[i] -= 16) <= 0) {  // somewhere else, in 1.5 to 6 s
					next[i] = static_cast<int>((1.5f + 4.5f * rng.uni()) * sr);
					to[i] = rng.bi();
				}
				mid[i] += slow * (to[i] - mid[i]);
			}
		}
		// TIME bends it, as a tape: two and a half times as fast at most
		base += clampf((want - base) * (1.f / (0.35f * sr)), -1.5f, 1.5f);
		drift += (clamp01(q[2]) * std::min(0.06f * sr, 0.12f * base) - drift) * (1.f / (0.3f * sr));  // 60 ms: under a semitone as it goes
		live += ((hold ? 0.f : 1.f) - live) * lagC;
		float y[4];
		for (int i = 0; i < 4; i++) {
			walk[i] += (slow / 16.f) * (mid[i] - walk[i]);
			const float t = clampf(base * kRatio[i] + drift * walk[i], 8.f, static_cast<float>(ring[0].size()) - 16.f);
			y[i] = ring[i >> 1].cubic(static_cast<double>(ring[i >> 1].w) - static_cast<double>(t), i & 1);
		}
		const float in = std::max(std::fabs(l), std::fabs(r));
		inEnv += (in - inEnv) * (in > inEnv ? 0.01f : 1.f / (0.25f * sr));
		// YIELD: while something arrives, what is kept goes.
		const float give = 1.f - 0.9f * clamp01(q[4]) * std::min(1.f, inEnv * 0.35f) * live;
		const float m = clamp01(q[1]);
		g += ((hold ? 1.f : m * (2.f - m)) - g) * lagC;
		// CROSS: an exact turn (nothing gained, nothing lost), each line to the next.
		const float a0 = turnC * y[0] + turnS * y[1], a1 = turnC * y[1] - turnS * y[0], a2 = turnC * y[2] + turnS * y[3], a3 = turnC * y[3] - turnS * y[2];
		const float b[4] = {turnC * a0 + turnS * a2, turnC * a1 + turnS * a3, turnC * a2 - turnS * a0, turnC * a3 - turnS * a1};
		const float send[4] = {l, r, 0.7f * r, 0.7f * l};
		float w[4];
		for (int i = 0; i < 4; i++) {
			lp[i] += damp * (b[i] - lp[i]);
			hp[i] += (6.2831853f * 25.f / sr) * (lp[i] - hp[i]);
			// HOLD: neither the filter nor the give: all of it stays.
			const float x = b[i] + live * (lp[i] - hp[i] - b[i]);
			w[i] = live * send[i] + 5.f * ins24::holdLoop(0.2f * g * give * x);
		}
		ring[0].put(w[0], w[1]);
		ring[1].put(w[2], w[3]);
		level += (0.9f * clamp01(q[6]) - level) * lagC;
		l += level * (y[0] + 0.8f * y[2]);
		r += level * (y[1] + 0.8f * y[3]);
	}
};

}  // namespace ins26
