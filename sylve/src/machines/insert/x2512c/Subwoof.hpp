#pragma once
// (lot 2512c, effets) SUBWOOF: an octave under what is there; after the dbx 120, the box of
// the discos. PITCH and SHIFTER move the whole sound; an equalizer lifts what exists:
// here the bottom is counted, one wave in two turned over, and two bands of it kept.
//
// Its manual (ref/moteurs/dbx120/SOURCES.md): 26-36 Hz and 36-56 Hz made from 54-110 Hz,
// each its level, from the shape of the original wave; a boost of the lows beside.
// (est.): the slopes, the hysteresis. RANGE x2 (108-220 Hz: a bass line's), DRIVE and
// KEEP: the house's.
#include "Common.hpp"

namespace ins28 {
constexpr const char* kLabelsRange[] = {"KICK", "BASS"};

struct SubwoofFx {
	float sr = 48000.f, sign = 1.f, turn = 1.f, env = 0.f, kTurn = 0.1f, dcK = 0.f;
	int tick = 0, range = -1;
	bool up = false;
	Knobs<6> k;
	sons4::Biquad band[4], lo[3], hi[3], boost[2], cut[2];
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		kTurn = std::min(1.f, 1.f / (0.0004f * sr));
		reset();
	}
	void reset() {
		for (sons4::Biquad* b : {&band[0], &band[1], &band[2], &band[3], &lo[0], &lo[1], &lo[2], &hi[0], &hi[1], &hi[2], &boost[0], &boost[1], &cut[0], &cut[1]})
			b->reset();
		sign = turn = 1.f;
		env = 0.f;
		up = false;
		tick = 0;
		range = -1;
		k.reset();
	}
	/// q: SUB LO, SUB HI, DRIVE, BOOST, KEEP, RANGE.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		k.run(q, sr);
		if (--tick <= 0) {
			tick = 32;
			const int now = pos(q[5], 2);
			if (now != range) {
				range = now;
				const float m = now ? 2.f : 1.f;
				for (int i = 0; i < 2; i++) {
					band[i].set(sons4::Biquad::HP, 46.f * m, 0.7f, sr);
					band[2 + i].set(sons4::Biquad::LP, 118.f * m, 0.7f, sr);
				}
				lo[0].set(sons4::Biquad::HP, 23.f * m, 0.9f, sr);
				lo[1].set(sons4::Biquad::LP, 37.f * m, 0.8f, sr);
				lo[2].set(sons4::Biquad::LP, 40.f * m, 0.8f, sr);
				hi[0].set(sons4::Biquad::HP, 35.f * m, 0.9f, sr);
				hi[1].set(sons4::Biquad::LP, 58.f * m, 0.8f, sr);
				hi[2].set(sons4::Biquad::LP, 62.f * m, 0.8f, sr);
			}
			for (int i = 0; i < 2; i++) {
				boost[i].setGain(sons4::Biquad::PEAK, 62.f, 0.7f, 12.f * k[3], sr);
				cut[i].set(sons4::Biquad::HP, expMap(1.f - k[4], 8.f, 260.f), 0.7f, sr);
			}
		}
		float x = 0.5f * (l + r);
		for (sons4::Biquad& b : band)
			x = b.process(x);
		// One wave in two the other way up. It turns where the wave is at nothing.
		const float a = std::fabs(x);
		env += (a > env ? 200.f : 6.f) / sr * (a - env);
		const float gate = 0.25f * env + 0.002f;
		if (!up && x > gate) {
			up = true;
			sign = -sign;
		}
		else if (up && x < -gate)
			up = false;
		turn += kTurn * (sign - turn);
		const float half = turn * a;  // the half-waves all on one side, then turned: the octave under
		float s = lo[2].process(lo[1].process(lo[0].process(half))) * 3.4f * k[0] + hi[2].process(hi[1].process(hi[0].process(half))) * 2.8f * k[1];
		const float dr = 1.f + 5.f * k[2] * k[2];
		s = k[2] < 0.004f ? s : 5.f * std::tanh(0.2f * dr * s) / std::sqrt(dr);
		l = sons4::knee12(cut[0].process(boost[0].process(l)) + s);
		r = sons4::knee12(cut[1].process(boost[1].process(r)) + s);
	}
};
}  // namespace ins28
