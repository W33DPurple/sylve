#pragma once
// (2026-11-18, lot SONS4, agent effets) CRUSH's MODEL: the character of the
// samplers of hip-hop, jungle and lo-fi, on the insert CRUSH (house/Color.hpp)
// when MODEL is not FREE (FREE, the default and every patch of before: CRUSH
// as it was, sample for sample: this code does not run).
//   SP1200  12 bits at 26.04 kHz, NO filter before the converter (the
//           aliasing is the sound), its output filter (SSM2044-like, a
//           resonant 4-pole low pass near 11 kHz);
//   MPC60   12 bits stored at 40 kHz, its converter's soft curve (a touch of
//           compression), a gentle output filter at 16 kHz;
//   S950    12 bits at 31.25 kHz, steep filters on both sides (12 kHz);
//   8-BIT   8 bits at 22.05 kHz, the early samplers and the consoles, 8 kHz.
//   LM-1    (moteurs) 8 bits companded (core/MuLaw.hpp: mu = 255), the Linn LM-1 / LinnDrum:
//           fine steps on a quiet sound, coarse ones on a loud one; RATE = its clock (28 kHz
//           at the default, 7.9 to 48: how the machine tunes a drum), held steps, no filter
//           after (ref/moteurs/linndrum/SOURCES.md).
// DRIVE still drives the converter (a hot input clips as the real ones do),
// TONE still darkens the output (under the model's own filter); BITS and RATE
// are the model's. The level stays at the sound's.
#include "../../../core/MuLaw.hpp"
#include "Kit4.hpp"

namespace sons4 {

constexpr int kVintageModels = 6;
constexpr const char* kLabelsVintage[kVintageModels] = {"FREE", "SP1200", "MPC60", "S950", "8-BIT", "LM-1"};

struct Vintage {
	float sr = 48000.f;
	struct Side {
		Biquad in1, in2, out1, out2, tone;
		float held = 0.f;
		void reset() {
			for (Biquad* b : {&in1, &in2, &out1, &out2, &tone})
				b->reset();
			held = 0.f;
		}
	} side[2];
	double phase = 0.0;
	int modelFor = -1;
	float clockFor = 28000.f, clockKnob = 0.3f;  // LM-1
	float toneFor = -1.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		modelFor = -1;
		toneFor = -1.f;
		reset();
	}
	void reset() {
		side[0].reset();
		side[1].reset();
		phase = 0.0;
	}
	static float rateOf(int m) {
		static const float hz[kVintageModels] = {48000.f, 26040.f, 40000.f, 31250.f, 22050.f, 28000.f};
		return hz[m];
	}
	static int bitsOf(int m) { return m == 4 ? 8 : 12; }
	void configure(int m, float tone, float rate) {
		if (m == 5 && rate != clockKnob) {
			clockKnob = rate;
			clockFor = 28000.f * std::exp2((0.3f - rate) * 2.6f);
			if (modelFor == 5)  // the filter in front follows, nothing reset
				for (Side& s : side) {
					s.in1.set(Biquad::LP, std::min(0.45f * clockFor, 0.45f * sr), 0.54f, sr);
					s.in2.set(Biquad::LP, std::min(0.45f * clockFor, 0.45f * sr), 1.31f, sr);
				}
		}
		if (m != modelFor) {
			modelFor = m;
			for (Side& s : side) {
				float inHz = m == 5 ? std::min(0.45f * clockFor, 0.45f * sr) : m == 3 ? 12000.f : (m == 2 ? 18000.f : 9000.f);
				s.in1.set(Biquad::LP, inHz, 0.54f, sr);
				s.in2.set(Biquad::LP, inHz, 1.31f, sr);
				float outHz = m == 1 ? 11000.f : (m == 2 ? 16000.f : (m == 3 ? 12000.f : 8000.f));
				s.out1.set(Biquad::LP, outHz, m == 1 ? 0.9f : 0.54f, sr);
				s.out2.set(Biquad::LP, outHz, m == 1 ? 1.6f : 1.31f, sr);
				s.reset();
			}
		}
		if (tone != toneFor) {
			toneFor = tone;
			for (Side& s : side)
				s.tone.set(Biquad::LP, expMap(tone, 1000.f, 20000.f), 0.6f, sr);
		}
	}
	/// q: CRUSH's BITS, RATE, DRIVE, TONE, MODEL (1..5 here).
	void process(float& l, float& r, const float* q, bool mono) {
		const int m = pos(q[4], kVintageModels);
		configure(m, clamp01(q[3]), clamp01(q[1]));
		const float step = 1.f / std::exp2(static_cast<float>(bitsOf(m) - 1));
		const float drive = 1.f + 3.f * clamp01(q[2]);
		const float inc = std::min(1.f, (m == 5 ? clockFor : rateOf(m)) / sr);
		phase += inc;
		bool take = phase >= 1.0;
		if (take)
			phase -= std::floor(phase);
		float in[2] = {l, mono ? l : r};
		for (int c = 0; c < (mono ? 1 : 2); c++) {
			Side& s = side[c];
			float x = in[c] * 0.1f * drive;  // 10 V = the converter's full scale (Rack's)
			if (m != 1)                      // the SP1200 has no filter in front
				x = s.in2.process(s.in1.process(x));
			if (m == 5) {  // the step where it falls between two samples
				const float was = s.held;
				if (take)
					s.held = mulaw::code(clampf(x, -1.f, 1.f));
				x = take ? was + (s.held - was) * std::min(1.f, static_cast<float>(phase) / inc) : s.held;
				in[c] = knee12(10.f * s.tone.process(x) / drive * (drive > 1.f ? 1.f + 0.25f * (drive - 1.f) : 1.f));
				continue;
			}
			if (take) {
				float v = clampf(x, -1.f, 1.f);
				if (m == 2)
					v = std::tanh(1.3f * v) / 1.3f;  // the MPC60's soft converter
				s.held = std::round(v / step) * step;
			}
			float y = s.out2.process(s.out1.process(s.held));
			y = s.tone.process(y);
			in[c] = knee12(10.f * y / drive * (drive > 1.f ? 1.f + 0.25f * (drive - 1.f) : 1.f));
		}
		l = in[0];
		r = mono ? in[0] : in[1];
	}
};

}  // namespace sons4
