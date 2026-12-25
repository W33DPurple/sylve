#pragma once
// (lot 2412, moteurs) PISTON: two oscillators in a cube of waves, after the Piston
// Honda mark III (Industrial Music Electronics), written from the maker's text as
// its dealers give it (ref/moteurs/piston/SOURCES.md).
//
// Documented: 512 waves in a cube of 8 x 8 x 8, a control over each axis, smooth
// passage between waves; two oscillators, the second can follow the first; a unison
// detune oscillator for each, four in all; the wave read by a signal as a shaper.
// (est.): the waves (formulas, Ondes.hpp), the width of the unison, the shaper's
// curve (DRIVE, a sine reading the wave further and further). The two oscillators
// read the same place of the cube (the module: a place each).
#include "Ondes.hpp"

namespace moteurs {
namespace piston {

constexpr const char* kStepSteps = "SMOOTH|STEPS";

struct Source {
	float isr = 1.f / 48000.f, k = 0.01f;
	DcBlock dc;
	ondes::Morph wave;
	float ph[4] = {}, sm[4] = {};
	float ratio = 1.f, det = 1.f;
	bool fresh = true;
	int left = 0, tick = 64;
	Source() { (void)ondes::cube(); }
	void setSampleRate(float s) {
		isr = 1.f / s;
		k = 1.f - std::exp(-1.f / (0.002f * s));
		tick = std::max(1, static_cast<int>(s / 750.f + 0.5f));
		dc.setSampleRate(s);
		reset();
	}
	void reset() {
		static constexpr float p0[4] = {0.f, 0.37f, 0.11f, 0.73f};
		std::copy(p0, p0 + 4, ph);
		wave.reset();
		dc.reset();
		fresh = true;
		left = 0;
	}
	void start(bool sync) {
		if (sync) {
			static constexpr float p0[4] = {0.f, 0.37f, 0.11f, 0.73f};
			std::copy(p0, p0 + 4, ph);
		}
	}
	/// One sample, about +-4 V. x, y, z 0..1; `pitch2` semitones; `drive` 0..1.
	float process(float hz, float x, float y, float z, float mix2, float pitch2, float unison, float drive, int steps) {
		const float want[4] = {clampf(mix2, 0.f, 1.f), pitch2, clampf(unison, 0.f, 1.f), clampf(drive, 0.f, 1.f)};
		for (int i = 0; i < 4; i++)
			sm[i] = fresh ? want[i] : sm[i] + k * (want[i] - sm[i]);
		if (left-- <= 0) {
			left = tick - 1;
			float p[3] = {clampf(x, 0.f, 1.f) * 7.f, clampf(y, 0.f, 1.f) * 7.f, clampf(z, 0.f, 1.f) * 7.f};
			if (steps)
				for (float& v : p)
					v = std::floor(v + 0.5f);
			wave.aim(p[0], p[1], p[2], hz * isr * (1.f + 2.f * sm[3]), 1.f / tick, fresh);
			ratio = pow2(sm[1] / 12.f);
			det = pow2(sm[2] * sm[2] * 40.f / 1200.f);
		}
		fresh = false;
		wave.tick();
		const float f = std::min(hz * isr, 0.45f), f2 = std::min(f * ratio, 0.45f), u = std::min(1.f, 4.f * sm[2]);
		const float inc[4] = {f * det, f / det, f2 * det, f2 / det};
		const float lv[4] = {1.f, u, 1.f, u};
		float o[4];
		for (int i = 0; i < 4; i++) {
			ph[i] += inc[i];
			if (ph[i] >= 1.f)
				ph[i] -= 1.f;
			float p = ph[i];
			if (sm[3] > 0.001f)  // the wave as a shaper: a sine reads it
				p = wrap01(p + sm[3] * 0.5f * sin1(p));
			o[i] = (i > 1 && sm[0] <= 0.f) || lv[i] <= 0.f ? 0.f : wave.read(p) * lv[i];
		}
		const float n = 1.f / std::sqrt(1.f + u * u);
		const float y0 = (o[0] + o[1]) * n, y1 = (o[2] + o[3]) * n, g = sm[0];
		return clampf(dc.process((y0 + y1 * g) / std::sqrt(1.f + g * g)), -2.f, 2.f) * 4.f;
	}
};

}  // namespace piston
}  // namespace moteurs
