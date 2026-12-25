#pragma once
// BRUME's movement: eight slow modulators, one per layer at first.
//
// Each one is a Batumi of the Drone Tools replica (drones/Batumi.hpp,
// batumi::Engine, unchanged), in its FREE mode, its first channel: SINE is
// that channel's sine output, TRIANGLE, RAMP, SAW and TRAPEZE its ASGN output
// with the jumpers set for that shape; or an øchd (drones/Ochd.hpp,
// ochd::Engine, unchanged) for DRIFT: three of its eight unequal triangles
// mixed (the slowest at the modulator's rate, the next two 2.16 and 5.6 times
// faster), a line that never repeats.
//
// Rates go from 20 minutes to 2 seconds. The Batumi's slider sits at a tenth
// of its travel and its 1 V/octave CV input carries the rest (it reaches
// 3200 s with -5 V); the øchd's knob is set for its slowest LFO. Both are
// run at a sixteenth of the audio rate: the modulators move over seconds and
// minutes, and sixteen engines per sample would be wasted. Deterministic: the
// same patch gives the same curves.
//
// (2026-11-30) A modulator on the tempo (Sync: 1 .. 32 bars) is also on the
// bars while the transport runs, as the synced LFOs of the other machines: its
// cycle starts with Play and its phase is where the clock is. Free ones, and
// DRIFT (it has no cycle), run on by themselves; stopped, all of them do.
#include "drones/Batumi.hpp"
#include "drones/Ochd.hpp"
#include "Params.hpp"

namespace brume {

constexpr int kModDivider = 16;
constexpr float kBatumiSlider = 0.1f;
/// What the Batumi's shapes read ahead of its phase (Lfo::visiblePhase).
constexpr double kBatumiLead = 0.003;

/// The Batumi's frequency with its slider at kBatumiSlider and no CV.
inline double batumiBaseHz() {
	return batumi::pitchToHz(batumi::adcToPitch(batumi::faderAdc(kBatumiSlider), 0.0, 0.0));
}

struct Modulator {
	batumi::Engine lfo;
	ochd::Engine drift;
	float value = 0.f;  // -1..1, what the shape gives now

	void setSampleRate(float sr) {
		lfo.setSampleRate(sr / kModDivider);
		drift.setSampleRate(sr / kModDivider);
	}
	void reset() {
		lfo.reset();
		drift.reset();
		value = 0.f;
	}
	/// One control step (every kModDivider samples). (FINAL) `hzOn` > 0: that
	/// frequency (a modulator on the tempo) instead of the Rate knob's.
	/// `locked` >= 0: the phase (0..1) the transport puts it on (not DRIFT).
	void step(float rateKnob, int shape, double hzOn = 0.0, double locked = -1.0) {
		double hz = hzOn > 0.0 ? hzOn : 1.0 / modPeriodSeconds(rateKnob);
		if (shape == S_DRIFT) {
			// LFO 8 (the slowest) at the rate asked: its top is ochd::topHz()[7].
			double r = hz / ochd::topHz()[7];
			float knob = static_cast<float>(1.0 + std::log2(r) / ochd::kKnobOctaves);
			float out[ochd::kLfos];
			drift.process(knob < 0.f ? 0.f : (knob > 1.f ? 1.f : knob), 0.f, 0.f, out);
			value = (0.5f * out[7] + 0.3f * out[6] + 0.2f * out[5]) / ochd::kPeakVolts;
			return;
		}
		batumi::Controls c;
		c.slider[0] = kBatumiSlider;
		c.cv[0] = static_cast<float>(std::log2(hz / batumiBaseHz()));
		// ASGN: (shapeBits % 4) + 1 = TRAPEZOID, RAMP, SAW, TRIANGLE.
		c.shapeBits = shape == S_TRAPEZE ? 0 : shape == S_RAMP ? 1 : shape == S_SAW ? 2 : 3;
		if (locked >= 0.0) {
			if (lfo.mode != lfo.previousMode) {  // its first step starts its phase again: taken before
				batumi::Outputs first;
				lfo.process(c, first);
			}
			double p = locked - kBatumiLead;  // what the shapes read is `locked`
			lfo.lfo[0].phase = p - std::floor(p);
		}
		else if (hzOn > 0.0 && c.cv[0] > batumi::kCvVolts) {
			// (2026-12-01) Stopped, one bar above 193 bpm: past the five octaves of
			// the CV input. The phase takes what the Batumi's own step lacks.
			double p = lfo.lfo[0].phase + std::fmax(0.0, hz - lfo.lfo[0].freq) * lfo.sampleTime;
			lfo.lfo[0].phase = p - std::floor(p);
		}
		batumi::Outputs o;
		lfo.process(c, o);
		value = (shape == S_SINE ? o.sine[0] : o.asgn[0]) / batumi::kOutVolts;
	}
};

struct Movement {
	Modulator mod[kMods];
	int counter = 0;
	void setSampleRate(float sr) {
		for (Modulator& m : mod)
			m.setSampleRate(sr);
	}
	void reset() {
		for (Modulator& m : mod)
			m.reset();
		counter = 0;
	}
	/// Every sample; the engines step every kModDivider samples. (FINAL)
	/// `sync`: per modulator, 0 = free (its Rate, as before), else an index of
	/// kModSyncBars: one cycle in that many bars of `bpm` (null = all free).
	/// `beat` >= 0: the beats since Play, which the synced ones follow.
	void process(const float* knob, const int* sync = nullptr, float bpm = 120.f, double beat = -1.0) {
		if (--counter > 0)
			return;
		counter = kModDivider;
		for (int m = 0; m < kMods; m++) {
			int s = sync ? sync[m] : 0;
			bool synced = s > 0 && s < kModSyncSteps;
			double hz = synced ? (bpm > 1.f ? bpm : 120.f) / 240.0 / kModSyncBars[s] : 0.0;
			double locked = -1.0;
			if (synced && beat >= 0.0) {
				double cycles = beat / (4.0 * kModSyncBars[s]);
				locked = cycles - std::floor(cycles);
			}
			mod[m].step(knob[pM(m, M_RATE)], static_cast<int>(std::lround(knob[pM(m, M_SHAPE)])), hz, locked);
		}
	}
	/// What modulator m adds, -1..1 times its depth (and its offset).
	float out(int m, const float* knob) const {
		float v = mod[m].value + knob[pM(m, M_OFFSET)];
		v = v < -1.f ? -1.f : (v > 1.f ? 1.f : v);
		return v * knob[pM(m, M_DEPTH)];
	}
};

}  // namespace brume
