#pragma once
// (2026-12-25, lot 2412 moteurs 3) VAL TONE: the Casio VL-1. Documented, measured on the
// instrument (ref/moteurs/vl1/SOURCES.md): every voice is a wave of one bit (a pulse of
// 70 % for the piano, a square an octave up for the fantasy, five pulses for the violin, a
// square for the flute, two and three pulses an octave down for the guitars, 12 % an
// octave down for the English horn); the envelope climbs by eleven steps; the electro
// sounds are those waves with the pitch swept; a low pass at the output. Est.: where the
// pulses of the violin and the guitars fall (written here on 32 places), the sweep.
#include "Common.hpp"

namespace rare {

struct VlTone {
	enum { WAVE, OCTAVE, SOFT, STEPS, SIREN, SPEED, TREM };
	static constexpr int kWaves = 7;
	float ph = 0.f, inc = 0.005f, sweep = 0.f, trem = 1.f, tremNow = 1.f, steps = 11.f, mean = 0.f, norm = 1.f;
	uint32_t bits = 0xFFFF0000u;
	int at = 0;
	core::mot::Edge edge;
	Pole soft, soft2;
	void reset() {
		ph = 0.f;
		at = 0;
		sweep = 0.f;
		edge.reset();
		soft.y = soft2.y = 0.f;
	}
	static int ones(uint32_t b) {
		int n = 0;
		for (; b; b &= b - 1)
			n++;
		return n;
	}
	void slow(const In& in) {
		static constexpr uint32_t kBits[kWaves] = {
			0x003FFFFFu,  // piano: 22 of 32, 69 %
			0x00FF00FFu,  // fantasy: the square, an octave up
			0x1C71C71Du,  // violin: five pulses
			0x0000FFFFu,  // flute: the square
			0x00070FFFu,  // guitar 1: two unequal pulses
			0x03030FFFu,  // guitar 2: three
			0x0000000Fu,  // English horn: 12 %
		};
		static constexpr float kOct[kWaves] = {1.f, 1.f, 1.f, 1.f, 0.5f, 0.5f, 0.5f};
		const int w = static_cast<int>(clamp(in.q[WAVE] + 0.5f, 0.f, kWaves - 1.f));
		if (bits != kBits[w])
			bits = kBits[w];
		const float duty = ones(bits) / 32.f;
		mean = 2.f * duty - 1.f;
		norm = 0.6f / std::sqrt(1.f - mean * mean);
		// the sweep of the electro sounds: a triangle, up to an octave each way
		sweep += 0.8f * core::mot::exp2(4.8f * in.q[SPEED]) * 16.f / in.sr;
		sweep -= std::floor(sweep);
		const float tri = 1.f - 4.f * std::fabs(sweep - 0.5f);
		inc = clamp(in.inc * kOct[w] * core::mot::exp2(std::floor(in.q[OCTAVE] + 0.5f) - 1.f + in.q[SIREN] * in.q[SIREN] * tri), 0.f, 0.4f);
		trem = 1.f - in.q[TREM] * (sweep < 0.5f ? 0.f : 0.85f);
		steps = core::mot::exp2(5.f - 3.4f * in.q[STEPS]);  // 32 .. 3; 11 at 45 %
		const float hz = 16000.f * core::mot::exp2(-5.f * clamp01(in.q[SOFT] + 0.4f * in.lfo));
		soft.set(hz, in.sr);
		soft2.set(hz, in.sr);
	}
	/// The envelope as the chip has it, in steps.
	float shape(float env) const { return std::ceil(env * steps - 0.02f) / steps; }
	float next() {
		ph += inc;
		ph -= std::floor(ph);
		const float pos = ph * 32.f;
		int to = static_cast<int>(pos) & 31;
		for (int n = 0; at != to && n < 14; n++) {  // each place it went past
			const int nx = (at + 1) & 31;
			const int a = (bits >> at) & 1u, b = (bits >> nx) & 1u;
			if (a != b) {
				float past = pos - static_cast<float>(nx);
				if (past < 0.f)
					past += 32.f;
				edge.step(b ? 2.f : -2.f, past / (inc * 32.f + 1e-9f));
			}
			at = nx;
		}
		at = to;
		tremNow += 0.01f * (trem - tremNow);
		const float y = edge.out((bits >> at) & 1u ? 1.f : -1.f) - mean;
		return norm * tremNow * soft2.lp(soft.lp(y));
	}
};

}  // namespace rare
