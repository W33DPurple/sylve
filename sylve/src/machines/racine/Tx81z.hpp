#pragma once
// RACINE (2026-12-24, lot 2412 moteurs): TX81Z, the four operators of the Yamaha
// TX81Z (core/Fm4op.hpp: the sources) as a body: the FM bass of the raves. The
// thirty-odd settings of the instrument on eight controls (this choice: est.):
//   TONE 1 Ratio    operator 1's (the one that feeds itself), 0.5 to 15
//   TONE 2 Index    how far the modulators turn the carriers (in algorithm 8,
//                   where none does: the level of operators 1 to 3)
//   Algo 1-8, Wave C (the carriers'), Wave M (the modulators'), Feedbk,
//   Ratio 3 (operator 3's), Env>Idx (the filter contour on the index)
// Operators 2 and 4 are on the note, 2 a hair above (the chip's detune).
#include "../../core/Fm4op.hpp"

namespace racine {

struct Tx81zSource {
	core::fm4::Voice v;
	core::mot::Dc dc;
	float sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		dc.setSampleRate(rate);
	}
	void reset() {
		v.reset();
		dc.reset();
	}
	void start(bool fixed) {
		if (fixed)
			v.start();
	}
	/// Volts. `env` 0..1 the contour that opens the index as far as `envAmt`.
	float process(float hz, float ratio, float index, int algo, int waveC, int waveM, float feedback, int ratio3, float env, float envAmt) {
		using core::mot::clamp;
		const float r1 = core::fm4::ratioOf(static_cast<int>(clamp(ratio, 0.f, 1.f) * 15.999f));
		const float r3 = core::fm4::ratioOf(ratio3);
		const float base = hz / sr;
		const float inc[4] = {clamp(base * r1, 0.f, 0.45f), base * 1.0008f, clamp(base * r3, 0.f, 0.45f), base};
		float d = clamp(index, 0.f, 1.f) * (1.f - envAmt + envAmt * clamp(env, 0.f, 1.3f));
		if (algo < 7)  // the index falls as the note and its ratio climb: the sidebands stay under the rate (est.)
			d = d * d * clamp(0.09f / (base * (r1 > r3 ? r1 : r3) + 1e-6f), 0.05f, 1.f);
		float level[4];
		int w[4];
		for (int i = 0; i < 4; i++) {
			const bool c = core::fm4::Voice::carrier(algo, i);
			level[i] = c && (algo < 7 || i == 3) ? 1.f : d;
			w[i] = c ? waveC : waveM;
		}
		return dc.process(4.6f * v.process(algo, inc, level, w, feedback));
	}
};

}  // namespace racine
