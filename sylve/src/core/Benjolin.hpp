#pragma once
// (2026-12-24, lot 2412 moteurs) The BENJOLIN of Rob Hordijk: two oscillators, a
// shift register between them that sends its pattern back to their pitch (the
// "rungler"), and a two-pole filter the second oscillator sweeps. Pure C++17,
// no Rack header, nothing allocated: SPORE plays it as a family; the header is
// made to be used by another machine as it is.
//
// Sources (ref/moteurs/benjolin/SOURCES.md):
//   [H]  Hordijk himself, electro-music.org, post 272636:
//        - triangle cores turning at two thresholds, a triangle and a pulse each;
//        - the rungler: a CMOS shift register clocked by one oscillator, its data
//          the other's pulse XOR the last bit of the register;
//        - the last three stages into a 3-bit converter, eight levels, sent back
//          to both oscillators' frequency;
//        - the filter: two poles, state variable; its input the two triangles
//          compared (a PWM) and a bit of the rungler; swept by oscillator 2's
//          triangle; its input lowered as the resonance goes up; R39 takes the
//          first pole's output back to the frequency (a skewed, richer wave).
//   [M]  macumbista/benjolin (Pd), its README: the panel (O1 FRQ/RUN, O2 FRQ/RUN,
//        FIL FRQ/RES/RUN/SWP), the outputs, the switch that loops the register.
//   No code taken from either. Figures marked (est.) are judgement: the depths of
//   the RUN and SWP controls, the length of the register (eight, that of the CMOS
//   4021 Hordijk names; he says four to eight), oscillator 2's range.
//
// What it adds to Hordijk's: oscillator 1 follows the note (the rungler lifts it
// from there, so that the note stays the bottom of the pattern), and start(true)
// puts phases and register back: the same note plays the same pattern.
#include "MoteurParts.hpp"

namespace core {
namespace benjolin {

enum Out : int { O_PWM, O_TRI, O_PULSE, O_XOR, O_RUN, O_COUNT };
constexpr const char* kOutSteps = "PWM|TRI|PULSE|XOR|RUNGLER";
constexpr int kStages = 8;                // [H] four to eight; the 4021 has eight
constexpr uint8_t kSeedBits = 0x35;       // (est.) the register at start(true)
constexpr float kRun1Octaves = 2.f;       // (est.) RUN at its top, the converter full: pitch of oscillator 1
constexpr float kRun2Octaves = 3.f;       // (est.) the same on oscillator 2
constexpr float kRunFilterOctaves = 4.f;  // (est.)
constexpr float kSweepOctaves = 2.5f;     // (est.) each way

/// Oscillator 2: FREE from 0.5 Hz to 4 kHz, or five octaves under the note to three over it.
inline float clockHz(float rate, bool track, float hz) { return track ? hz * mot::exp2(8.f * rate - 5.f) : 0.5f * mot::exp2(13.f * rate); }

struct Source {
	float sr = 48000.f;
	float t1 = 0.f, t2 = 0.f;
	uint8_t reg = kSeedBits;
	float run = 0.f;    // the converter, 0..1
	float tri1 = -1.f, tri2 = -1.f;
	float pul1 = 1.f;
	float was = 0.f, diffWas = 0.f;
	int outWas = -1;
	mot::Edge edge;
	mot::Dc dc;
	float k1 = 1.f, k2 = 1.f, k1For = -1.f, k2For = -1.f;

	void setSampleRate(float rate) {
		sr = rate;
		dc.setSampleRate(rate);
	}
	static float dac(uint8_t r) {  // the last three stages, the very last the heaviest (est.)
		const int c = ((r >> 7) & 1) * 4 + ((r >> 6) & 1) * 2 + ((r >> 5) & 1);
		return static_cast<float>(c) * (1.f / 7.f);
	}
	void reset() {
		t1 = t2 = 0.f;
		reg = kSeedBits;
		run = dac(reg);
		tri1 = tri2 = -1.f;
		pul1 = 1.f;
		was = diffWas = 0.f;
		outWas = -1;
		edge.reset();
		dc.reset();
		k1For = k2For = -1.f;
	}
	/// A note: `fixed` = the phases and the register from the start (the same pattern each time).
	void start(bool fixed) {
		if (!fixed)
			return;
		t1 = t2 = 0.f;
		reg = kSeedBits;
		run = dac(reg);
	}
	static float triangle(float t) { return t < 0.5f ? 4.f * t - 1.f : 3.f - 4.f * t; }

	/// One sample, about +-4.5 V. `rate` 0..1 oscillator 2 (clockHz), `run1` / `run2`
	/// 0..1 the rungler on each oscillator, `loop`: the register turns round.
	float process(float hz, float rate, float run1, float run2, int out, bool loop, bool track) {
		const float a1 = kRun1Octaves * run1 * run, a2 = kRun2Octaves * run2 * run;
		if (a1 != k1For) {
			k1For = a1;
			k1 = mot::exp2(a1);
		}
		if (a2 != k2For) {
			k2For = a2;
			k2 = mot::exp2(a2);
		}
		const float inc1 = mot::clamp(hz * k1 / sr, 0.f, 0.4f);
		const float inc2 = mot::clamp(clockHz(rate, track, hz) * k2 / sr, 1e-7f, 0.4f);
		float x = 0.f;  // when the last logic edge came
		// oscillator 1
		t1 += inc1;
		if (t1 >= 1.f) {
			t1 -= 1.f;
			x = t1 / inc1;
		}
		else if (t1 >= 0.5f && t1 - inc1 < 0.5f)
			x = (t1 - 0.5f) / inc1;
		pul1 = t1 < 0.5f ? 1.f : -1.f;
		tri1 = triangle(t1);
		// oscillator 2, its rising edge the clock
		t2 += inc2;
		if (t2 >= 1.f) {
			t2 -= 1.f;
			const uint8_t last = (reg >> (kStages - 1)) & 1u;
			const uint8_t in = loop ? last : static_cast<uint8_t>((pul1 > 0.f ? 1u : 0u) ^ last);
			reg = static_cast<uint8_t>((reg << 1) | in);
			run = dac(reg);
			x = t2 / inc2;
		}
		tri2 = triangle(t2);
		// what goes out
		float v;
		switch (out) {
			case O_TRI: v = tri1; break;
			case O_PULSE: v = pul1; break;
			case O_XOR: v = (reg >> (kStages - 1)) & 1u ? -pul1 : pul1; break;
			case O_RUN: v = 2.f * run - 1.f; break;
			default: {
				const float d = tri1 - tri2;
				v = d >= 0.f ? 1.f : -1.f;
				if ((d >= 0.f) != (diffWas >= 0.f) && d != diffWas)
					x = d / (d - diffWas);
				diffWas = d;
				break;
			}
		}
		if (out != outWas) {
			outWas = out;
			x = 1.f;
		}
		else if (out != O_TRI && v != was)
			edge.step(v - was, x);
		was = v;
		float y = edge.out(v);
		if (out != O_RUN)
			y += 0.15f * (run - 0.5f);  // [H] a bit of the rungler in the filter's input (its share est.)
		return 4.5f * dc.process(y);
	}
};

/// Its filter: two poles, low-pass; swept by oscillator 2 and by the rungler.
struct Filter {
	mot::Svf f;
	void reset() { f.reset(); }
	/// `x` volts, `hz` the cutoff, `reso` / `sweep` / `runF` 0..1.
	float process(float x, float hz, float reso, float sweep, float runF, const Source& o) {
		// [H] R39: the first pole's output on the frequency (its depth est.)
		const float oct = kSweepOctaves * sweep * o.tri2 + kRunFilterOctaves * runF * o.run + 0.035f * mot::clamp(f.bp, -10.f, 10.f);
		reso = mot::clamp(reso, 0.f, 1.f);
		const float k = 2.f - 1.95f * reso;
		f.step(x * (1.f - 0.55f * reso), mot::warp(hz * mot::exp2(oct), o.sr), k);  // [H] the input lowered by the resonance (how much: est.)
		f.bound(9.f);
		if (!std::isfinite(f.s1 + f.s2))
			f.reset();
		return f.lp;
	}
};

}  // namespace benjolin
}  // namespace core
