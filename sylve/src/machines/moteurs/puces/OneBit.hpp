#pragma once
// (2026-12-25, moteurs 5) 1 BIT: the beeper of the ZX Spectrum: a wire that is up or down,
// nothing between. Several notes through it are a trick of the program:
//   MODE    PIN  each note a thin pulse, the wire up while any of them is ("pin pulse", PFM):
//                WIDTH is its volume and its brightness at once
//           XOR  the notes toggle the same wire: they ring against each other
//           TURN the wire given to each note in turn, very fast ("interleaved")
//   CHORD   what the notes are
//   WIDTH   of the pulses
//   SWEEP   the width falls after the attack: the only envelope a wire has
//   PHASER  a second pulse on the same note, XORed, sliding along it ("Phaser" engines)
//   DETUNE  the notes of the chord apart
//   SPEAKER the little loudspeaker: none, to a tin box round 2 kHz
// Sources: ref/moteurs/onebit/SOURCES.md. (est.): the times of SWEEP, the box's two resonances.
#include "Common.hpp"

namespace puces {

struct OneBit {
	enum { MODE, CHORD, WIDTH, SWEEP, PHASER, DETUNE, SPEAKER };
	static constexpr const char* kModes = "PIN|XOR|TURN";
	static constexpr const char* kChords = "UNI|OCT|5TH|SUS|MIN|MAJ|MIN7";
	static constexpr int kNotes = 4;
	Edge e;
	Dc dc;
	float ph[kNotes + 1] = {}, inc[kNotes + 1] = {}, w = 0.3f, cur = 0.f, sweep = 1.f, sweepC = 1.f, amount = 0.f, wide = 0.3f, turn = 0.f, turnInc = 0.f;
	float gBox = 0.1f, b1 = 0.f, b2 = 0.f, c1 = 0.f, c2 = 0.f, gTin = 0.2f, box = 0.f, gain = 1.f, lp = 0.f;
	float wi[kNotes + 1] = {};  // PIN: a pulse lasts as long whatever its note; the others: a part of its cycle
	float srOf = -1.f;  // the rate its constants were worked out for
	int mode = 0, notes = 1, who = 0;
	bool up[kNotes + 1] = {}, phaser = false, fresh = true;

	void reset() {
		e.reset();
		dc.reset();
		static constexpr float kAt[kNotes + 1] = {0.f, 0.29f, 0.61f, 0.83f, 0.13f};
		for (int i = 0; i <= kNotes; i++)
			ph[i] = kAt[i];
		sweep = 1.f;
		b1 = b2 = c1 = c2 = lp = turn = 0.f;
		who = 0;
		cur = 0.f;
		fresh = true;
	}
	void slow(const In& a) {
		static constexpr float kStep[7][3] = {{0, 0, 0}, {12, 0, 0}, {7, 12, 0}, {5, 7, 12}, {3, 7, 12}, {4, 7, 12}, {3, 7, 10}};
		static constexpr int kCount[7] = {2, 2, 3, 4, 4, 4, 4};
		mode = pos(a.q[MODE], 2);
		const int c = pos(a.q[CHORD], 6);
		notes = kCount[c];
		const float det = 0.35f * a.q[DETUNE] * a.q[DETUNE];
		inc[0] = clamp(a.inc, 0.f, 0.45f);
		for (int i = 1; i < notes; i++)
			inc[i] = clamp(a.inc * exp2((kStep[c][i - 1] + det * (i & 1 ? 1.f : -1.4f)) / 12.f), 0.f, 0.45f);
		if (c == 0 && a.q[DETUNE] < 0.005f)
			notes = 1;
		phaser = a.q[PHASER] > 0.005f;
		inc[kNotes] = clamp(a.inc + 4.f * a.q[PHASER] * a.q[PHASER] / a.sr, 0.f, 0.45f);
		amount = clamp01(a.q[SWEEP]);
		if (a.sr != srOf) {
			srOf = a.sr;
			sweepC = std::exp(-16.f / (0.15f * a.sr));
			gBox = racine::basse::warp(1900.f, a.sr);
			gTin = racine::basse::warp(4300.f, a.sr);
		}
		sweep = fresh ? 1.f : sweep * sweepC;
		const float x = clamp01(a.q[WIDTH] + 0.6f * a.tone);
		w = 0.5f * exp2(-6.f * (1.f - x));          // 1/128 of the cycle to a square
		w = w + (0.5f - w) * amount * sweep * 0.9f;  // the attack opens it
		for (int i = 0; i <= kNotes; i++)
			wi[i] = mode == 0 && i < notes ? clamp(w * inc[i] / inc[0], 0.002f, 0.5f) : w;
		if (fresh) {
			fresh = false;
			for (int i = 0; i <= kNotes; i++)
				up[i] = ph[i] < wi[i];
			cur = value();
			e.prev = cur;
			dc.x1 = cur;
		}
		turnInc = clamp(21000.f / a.sr, 0.f, 0.9f);
		box = clamp01(a.q[SPEAKER]);
		// a thin pulse weighs little: brought up, not all the way (that is its volume)
		gain = 0.9f / std::sqrt(0.16f + 1.7f * w);
		dc.setSampleRate(a.sr);
	}
	float value() const {
		bool y;
		if (mode == 0) {
			y = false;
			for (int i = 0; i < notes; i++)
				y = y || up[i];
		}
		else if (mode == 1) {
			y = false;
			for (int i = 0; i < notes; i++)
				y = y != up[i];
		}
		else
			y = up[who < notes ? who : 0];
		if (phaser)
			y = y != up[kNotes];
		return y ? 1.f : 0.f;
	}
	float next(float) {
		float left = 1.f;
		const bool inTurn = mode == 2 && notes > 1;
		if (!inTurn)
			turn = 0.f;  // it counts in TURN only: from there on, not from the start of the note
		for (int guard = 0; guard < 32; guard++) {
			float d = inTurn ? until(turn, turnInc) : 1e9f;
			int k = -1;
			for (int i = 0; i <= kNotes; i++) {
				if (i >= notes && (i < kNotes || !phaser))
					continue;
				const float x = ph[i] < wi[i] ? (wi[i] - ph[i]) / (inc[i] + 1e-9f) : until(ph[i], inc[i]);
				if (x < d) {
					d = x;
					k = i;
				}
			}
			if (d >= left)
				break;
			left -= d;
			for (int i = 0; i <= kNotes; i++)
				if (i != k)
					ph[i] += inc[i] * d;
			turn += inTurn ? turnInc * d : 0.f;
			if (k < 0) {
				turn = 0.f;
				who = who + 1 < notes ? who + 1 : 0;
			}
			else {
				ph[k] = ph[k] < wi[k] ? wi[k] : 0.f;
				for (int i = 0; i <= kNotes; i++)
					up[i] = ph[i] < wi[i];
			}
			const float y = value();
			if (y != cur) {
				e.step(y - cur, left);
				cur = y;
			}
		}
		for (int i = 0; i <= kNotes; i++) {
			ph[i] += inc[i] * left;
			if (ph[i] >= 1.f)
				ph[i] -= 1.f;
		}
		turn += inTurn ? turnInc * left : 0.f;
		float y = gain * dc.process(e.out(cur));
		if (box > 0.f) {  // two resonances, and no bass
			auto band = [](float x, float g, float k, float& s1, float& s2) {
				const float hp = (x - (k + g) * s1 - s2) / (1.f + g * (k + g)), bp = g * hp + s1, l = g * bp + s2;
				s1 = g * hp + bp;
				s2 = g * bp + l;
				return bp;
			};
			const float t = 1.5f * band(y, gBox, 0.45f, b1, b2) + 0.9f * band(y, gTin, 0.35f, c1, c2);
			y += box * (t - 0.9f * y);
		}
		return y;
	}
};

}  // namespace puces
