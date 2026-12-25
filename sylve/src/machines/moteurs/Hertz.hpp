#pragma once
// (lot 2412, moteurs) HERTZ: a primary oscillator bent by a second one and broken
// by a digital waveshaper, after the Hertz Donut (Industrial Music Electronics, ex
// The Harvestman), written from the panel guide of the mark II and the maker's text
// on the mark III (ref/moteurs/hertz/SOURCES.md).
//
// Documented:
//   the modulation oscillator goes to one of four places: the frequency, through
//   zero; the shaper's amount at audio rate (timbre); its own tracking or phase; the
//   amplitude of the primary; the modulator follows the primary or is free;
//   DISCONTINUITY, three shapers: XOR (unique to the module), a discontinuous table,
//   a smoother harmonic table; primary out as sine, triangle or saw; mark III: two
//   sine operators over the primary, phase distortion beside the FM.
// (est.): every range; the XOR is the sample against itself shifted by the amount;
// the two tables are a wrap and a sine folder; the second operator runs an octave
// over the first and enters in the upper half of the amount.
#include "Outils.hpp"

namespace moteurs {
namespace hertz {

enum Dest { D_FM, D_PHASE, D_TIMBRE, D_AM, kDests };
constexpr const char* kDestSteps = "TZ FM|PHASE|TIMBRE|AM";
enum Shaper { S_SMOOTH, S_BREAK, S_XOR, kShapers };
constexpr const char* kShaperSteps = "SMOOTH|BREAK|XOR";
constexpr const char* kWaveSteps = "SINE|TRI|SAW";

struct Source {
	float isr = 1.f / 48000.f, k = 0.01f;
	Duck duck;  // the shaper, the place and the wave in one number
	DcBlock dc;
	Down4 dn;
	float a = 0.f, m = 0.f, sm[3] = {};
	bool fresh = true;
	int left = 0;
	float ratio = 1.f;
	void setSampleRate(float s) {
		isr = 1.f / s;
		k = 1.f - std::exp(-1.f / (0.002f * s));
		duck.setSampleRate(s);
		dc.setSampleRate(s);
		reset();
	}
	void reset() {
		a = m = 0.f;
		dn.reset();
		dc.reset();
		fresh = true;
		left = 0;
	}
	void start(bool sync) {
		if (sync)
			a = m = 0.f;
	}
	/// One sample, about +-4 V. `amount`, `broken` 0..1, `modPitch` semitones from the note.
	float process(float hz, float amount, float broken, int dest, float modPitch, int shaper, int wave) {
		duck.tick(dest + 4 * shaper + 16 * wave);
		const float want[3] = {clampf(amount, 0.f, 1.f), clampf(broken, 0.f, 1.f), modPitch};
		for (int i = 0; i < 3; i++)
			sm[i] = fresh ? want[i] : sm[i] + k * (want[i] - sm[i]);
		fresh = false;
		if (left-- <= 0) {
			left = 7;
			ratio = pow2(sm[2] / 12.f);
		}
		const int de = duck.now & 3, sh = duck.now >> 2 & 3, wv = duck.now >> 4;
		const float f = std::min(hz * isr, 0.25f) * 0.25f, fm = std::min(hz * ratio * isr, 0.45f) * 0.25f;
		const float I = sm[0], two = std::max(0.f, 2.f * I - 1.f);
		const float depth = I * I * 8.f;
		for (int q = 0; q < 4; q++) {
			m += fm;
			if (m >= 1.f)
				m -= 1.f;
			const float mod = sin1(m) + two * 0.7f * sin1(2.f * m);
			// through zero: the pitch stays, the modulator's mean is nought
			a = wrap01(a + f * (de == D_FM ? 1.f + depth * mod : 1.f));
			float p = a;
			if (de == D_PHASE)
				p = wrap01(p + 0.12f * depth * mod);
			float x = wv == 0 ? sin1(p) : (wv == 1 ? 4.f * std::fabs(wrap01(p + 0.75f) - 0.5f) - 1.f : 2.f * wrap01(p + 0.5f) - 1.f);
			float d = sm[1];
			if (de == D_TIMBRE)
				d = clampf(d + 0.6f * I * mod, 0.f, 1.2f);
			switch (sh) {
				case S_SMOOTH: x = sin1(0.25f * x * (1.f + 5.f * d)); break;
				case S_BREAK: x = 2.f * wrap01(0.5f * x * (0.98f + 6.f * d) + 0.5f) - 1.f; break;
				default: {
					// on the size, the sign kept: the note stays the note
					const int32_t v = static_cast<int32_t>(std::min(std::fabs(x), 1.f) * 32767.f);
					const float r = static_cast<float>((v ^ static_cast<int32_t>(static_cast<float>(v) * d * 1.5f)) & 0x7FFF) * (1.f / 32768.f);
					x = x < 0.f ? -r : r;
					break;
				}
			}
			if (de == D_AM)
				x *= mixf(1.f, 0.5f + 0.5f * mod, std::min(1.f, 1.5f * I));
			dn.push(clampf(x, -2.f, 2.f));
		}
		return dc.process(dn.out()) * 4.f * duck.g * kOutGain[sh];
	}
	static constexpr float kOutGain[kShapers] = {1.f, 1.f, 1.f};
};

}  // namespace hertz
}  // namespace moteurs
