#pragma once
// (lot 19) The volume envelope CANOPEE adds to the engines that have none of their own, or only a
// part of one: a struck string has no Attack and no Sustain, a drone no Decay and no Sustain, the
// tonewheel organ no Attack and no Release. It fills ONLY what is missing: a gain a voice, over the
// sound of the engine, whose own Decay and Release play as they did. Where the engine has a Decay
// and no Sustain, that Decay is the time the added envelope takes to fall to Sustain.
//
// At rest (Attack 0, Sustain at its top, Release 0) it is OFF: nothing is computed, the engine
// sounds to the bit as it did without it. An engine that has one: `ownpoly::AddedEnv<voices> own;`,
// own.start(i, sounding) where voice `i` starts, `if (own.on) y *= own.next(i);` where it plays.
// Its settings come from its host (Host::envHand): before a note, and every few samples.
//
// Pure C++17, no Rack header, nothing allocated.
#include <cmath>
#include <cstdint>

namespace ownpoly {

/// The times of the four settings (0..1 each), in seconds.
inline float addedAttack(float n) { return n <= 0.f ? 0.f : 0.003f * std::pow(2000.f, n > 1.f ? 1.f : n); }     // none, then 3 ms .. 6 s
inline float addedFall(float n) { return 0.03f * std::pow(400.f, n <= 0.f ? 0.f : (n > 1.f ? 1.f : n)); }       // 30 ms .. 12 s, 95 % of the way
inline float addedRelease(float n) { return n <= 0.f ? 0.f : 0.01f * std::pow(800.f, n > 1.f ? 1.f : n); }      // none, then 10 ms .. 8 s

template <int N>
struct AddedEnv {
	enum Stage : uint8_t { AE_DIP, AE_RISE, AE_FALL, AE_DOWN, AE_SHUT };
	static constexpr float kLeast = 0.003f;  // the shortest way from one level to another: no click
	bool on = false;
	float level[N];
	uint8_t stage[N];
	int wait[N];  // samples before the fall (the engine's own Attack goes first)

	AddedEnv() { clear(); }
	/// Nothing added: what sounds, and what will, at the engine's own level.
	void clear() {
		on = false;
		for (int i = 0; i < N; i++) {
			level[i] = 1.f;
			stage[i] = AE_FALL;
			wait[i] = 0;
		}
	}
	/// The settings (0..1), at `rate` calls of next() a second, `calls` of them after the last time.
	void set(float a, float d, float s, float r, float rate, int calls) {
		const bool rest = a <= 0.f && s >= 1.f && r <= 0.f;
		if (rest && !on)
			return;
		if (!(rate > 1000.f))
			rate = 48000.f;
		if (!on || a != attack || d != decay || s != sustain || r != release || rate != rateNow) {
			attack = a, decay = d, release = r, rateNow = rate;
			sustain = s < 0.f ? 0.f : (s > 1.f ? 1.f : s);
			const float up = addedAttack(a), down = addedRelease(r);
			rise = 1.f / ((up > kLeast ? up : kLeast) * rate);
			fall = 1.f - std::exp(-3.f / (addedFall(d) * rate));
			lift = 1.f - std::exp(-1.f / (0.005f * rate));
			dip = 1.f / (kLeast * rate);
			drop = 1.f - std::exp(-4.6f / ((down > kLeast ? down : kLeast) * rate));
		}
		if (!rest) {
			on = true;
			left = static_cast<int>(0.05f * rate);
			return;
		}
		// Back at rest: what sounds goes up to the engine's own level, then nothing is computed.
		left -= calls;
		if (left <= 0)
			clear();
	}
	/// Voice `i` starts. `sounding`: it is still heard (the same key again): from the level it has.
	/// `hold`: samples before it falls to Sustain.
	void start(int i, bool sounding, int hold = 0) {
		if (!on || i < 0 || i >= N)
			return;
		if (!sounding)
			level[i] = attack > 0.f ? 0.f : 1.f;
		stage[i] = level[i] < 1.f ? AE_RISE : AE_FALL;
		wait[i] = hold > 0 ? hold : 0;
	}
	/// Voice `i`, a string that rings, struck again: with an Attack it dips first (3 ms), or the
	/// new strike would be heard at the level of the old one.
	void restrike(int i) {
		start(i, true);
		if (on && attack > 0.f && i >= 0 && i < N)
			stage[i] = AE_DIP;
	}
	/// Voice `i` let go, for an engine whose Release is this one (releases()): down from the level it has.
	void stop(int i) {
		if (on && i >= 0 && i < N)
			stage[i] = AE_DOWN;
	}
	bool releases() const { return on && release > 0.f; }
	bool shut(int i) const { return stage[i] == AE_SHUT; }
	/// A sample of voice `i`.
	float next(int i) {
		float& x = level[i];
		switch (stage[i]) {
			case AE_DIP:
				x -= dip;
				if (x <= 0.f) {
					x = 0.f;
					stage[i] = AE_RISE;
				}
				break;
			case AE_RISE:
				x += rise;
				if (x >= 1.f) {
					x = 1.f;
					stage[i] = AE_FALL;
				}
				break;
			case AE_FALL:
				if (wait[i] > 0)
					wait[i]--;
				else if (x > sustain) {
					x += fall * (sustain - x);
					if (x - sustain < 1e-4f)
						x = sustain;
				}
				else if (x < sustain) {  // Sustain turned up under a note
					x += lift * (sustain - x);
					if (sustain - x < 1e-4f)
						x = sustain;
				}
				break;
			case AE_DOWN:
				x += drop * (-0.01f - x);
				if (x <= 0.f) {
					x = 0.f;
					stage[i] = AE_SHUT;
				}
				break;
			default: x = 0.f; break;
		}
		return x;
	}

private:
	float attack = 0.f, decay = 0.f, sustain = 1.f, release = 0.f, rateNow = 0.f;
	float rise = 1.f, fall = 0.f, lift = 1.f, drop = 1.f, dip = 1.f;
	int left = 0;
};

}  // namespace ownpoly
