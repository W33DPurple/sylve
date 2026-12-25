#pragma once
// (2026-12-25, moteurs 5) A voice of this folder as a body of RACINE and SPORE: its settings
// read every 16 samples, a new note struck without a click, volts out.
#include "Buzzer.hpp"
#include "Chain.hpp"
#include "FmDac.hpp"
#include "Gendy.hpp"
#include "OneBit.hpp"
#include "Rasp.hpp"

namespace puces {

/// What a new note starts again when the phases go on.
template <class E>
inline void touch(E&) {}
inline void touch(FmDac& e) {
	e.env = 1.f;
	e.turn = 0.f;
}
inline void touch(OneBit& e) { e.sweep = 1.f; }

template <class E>
struct Corps {
	E e;
	float sr = 48000.f, q[kOwn] = {};
	int count = 0;
	void setSampleRate(float rate) {
		sr = rate;
		count = 0;
	}
	void reset() {
		e.reset();
		count = 0;
	}
	/// A new note; `fixed`: its phases from their start, the direct part kept (no thump).
	void start(bool fixed) {
		if (fixed) {
			const Dc dc = e.dc;
			e.reset();
			e.dc = dc;
		}
		touch(e);
		count = 0;
	}
	/// Volts. The seven settings, `tone` what an envelope adds to the main one, `a` the level of the note 0..1.
	float process(float hz, float q0, float q1, float q2, float q3, float q4, float q5, float q6, float tone, float a, float bpm) {
		if (--count <= 0) {
			count = 16;
			const float to[kOwn] = {q0, q1, q2, q3, q4, q5, q6};
			for (int i = 0; i < kOwn; i++)
				q[i] = to[i];
			In in;
			in.sr = sr;
			in.hz = hz;
			in.inc = clamp(hz / sr, 1e-5f, 0.45f);
			in.q = q;
			in.tone = clamp(tone, -1.f, 1.f);
			in.bpm = bpm;
			e.slow(in);
		}
		return 3.6f * e.next(a);
	}
};

}  // namespace puces
