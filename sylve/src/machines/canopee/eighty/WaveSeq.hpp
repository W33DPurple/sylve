#pragma once
// (2026-12-25, lot 2412 moteurs 4) WAVE SEQ: the wave sequences of the Korg Wavestation
// (1990): a note is a row of steps, each its wave, its length, its pitch, its level and
// its crossfade into the next, on the clock. Documented (ref/moteurs/wavestation/SOURCES.md).
// Est.: the rows, drawn here by their number (SEQ: no factory sequence), the waves (the
// sixteen of VECTOR, made by the program, and our attacks), a row that starts with the note.
#include "../Vector.hpp"
#include "Common.hpp"

namespace eighty {

struct WaveSeq {
	enum { SEQ, RATE, STEPS, XFADE, JUMPS, GAPS, HITS };
	static constexpr const char* kRates = "1/32|1/16T|1/16|1/8T|1/8|1/4|1/2|1 BAR";
	static float beats(int i) {
		static constexpr float k[8] = {0.125f, 1.f / 6.f, 0.25f, 1.f / 3.f, 0.5f, 1.f, 2.f, 4.f};
		return k[i < 0 ? 0 : (i > 7 ? 7 : i)];
	}
	struct Player {
		const float* t = nullptr;
		float ph = 0.f, ratio = 1.f, level = 0.f, inc = 0.f;
		int wave = 0;
	} now, old;
	Shot shot;
	float at = 0.f, step = 0.f, len = 1.f, fade = 1.f, fadeC = 0.01f, hit = 0.f;
	int place = -1;
	bool fresh = true;
	void reset() {
		now = old = Player();
		at = 0.f, len = 1.f, fade = 1.f;
		place = -1;
		fresh = true;
	}
	void strike() {  // while it rings: the row from its first step, faded in from the one that plays
		place = -1;
		at = 0.f;
		fresh = true;
	}
	static uint32_t dice(int seq, int i, int k) {
		uint32_t h = static_cast<uint32_t>(seq * 73 + 11) * 2654435761u ^ static_cast<uint32_t>(i * 19 + k * 131 + 7) * 2246822519u;
		h ^= h >> 15;
		h *= 2246822519u;
		return h ^ (h >> 13);
	}
	static float uni(uint32_t h) { return static_cast<float>(h >> 8) * (1.f / 16777216.f); }
	const float* q = nullptr;
	void tune(Player& p, float base) {
		p.inc = clamp(base * p.ratio, 0.f, 0.45f);
		p.t = vecsyn::bank().t[p.wave][vecsyn::mipOf(p.inc)];
	}
	void go(float base) {
		static constexpr float kJump[8] = {12.f, 12.f, -12.f, 7.f, 19.f, 24.f, -12.f, 12.f};
		const int seq = static_cast<int>(q[SEQ] + 0.5f), n = static_cast<int>(q[STEPS] + 0.5f);
		place = place + 1 >= n ? 0 : place + 1;
		old = now;
		now.wave = static_cast<int>(dice(seq, place, 0) % static_cast<uint32_t>(vecsyn::kWaves));
		now.ratio = uni(dice(seq, place, 1)) < 0.85f * q[JUMPS] && place > 0 ? exp2(kJump[dice(seq, place, 2) & 7] / 12.f) : 1.f;
		const float gap = uni(dice(seq, place, 3));
		now.level = place > 0 && gap < 0.75f * q[GAPS] ? 0.f : 1.f - 0.5f * q[GAPS] * uni(dice(seq, place, 4));
		len = uni(dice(seq, place, 5)) < 0.2f ? 2.f : 1.f;
		tune(now, base);
		fade = old.t ? 0.f : 1.f;
		if (uni(dice(seq, place, 6)) < q[HITS] || (place == 0 && q[HITS] > 0.02f))
			shot.fire(1 + static_cast<int>(dice(seq, place, 7) % kAttacks));
	}
	float base = 0.f;
	void slow(const In& in) {
		q = in.q;
		base = in.inc;
		const float seconds = beats(static_cast<int>(q[RATE] + 0.5f) ) * 60.f / clamp(in.bpm, 20.f, 400.f);
		step = 1.f / (seconds * in.sr);
		fadeC = 1.f / (in.sr * std::fmax(0.003f, 0.95f * q[XFADE] * seconds));
		if (fresh)
			go(base);
		fresh = false;
		tune(now, base);
		if (old.t)
			tune(old, base);
		shot.tune(in.hz * now.ratio, in.sr);
		hit = 1.1f * q[HITS];
	}
	static float read(Player& p) {
		if (!p.t || p.level <= 0.f)
			return 0.f;
		const float x = p.ph * vecsyn::kTable;
		const int i = static_cast<int>(x);
		const float y = p.t[i] + (x - static_cast<float>(i)) * (p.t[i + 1] - p.t[i]);
		p.ph += p.inc;
		p.ph -= p.ph >= 1.f ? 1.f : 0.f;
		return p.level * y;
	}
	float next() {
		at += step;
		if (at >= len) {
			at -= len;
			go(base);
		}
		float y;
		if (fade < 1.f) {
			y = fade * read(now) + (1.f - fade) * read(old);
			fade += fadeC;
		}
		else
			y = read(now);
		return y + hit * shot.next();
	}
};

}  // namespace eighty
