// The tone generator: one oscillator, twelve dividers for the top octave, then
// a chain of divide-by-two stages for every octave below [SD p.7, master
// oscillator circuit 005.0124 and divider circuits 005.0077 / 78 / 82].
//
// Every C of the instrument therefore comes from the same counter: the
// octaves are locked in phase, and a note that is played again is not a new
// oscillator starting, it is the same tone let through a gate. This is what
// the engine reproduces: twelve phases that never stop, one per note of the
// scale, running at the rate of the lowest octave; the tone `o` octaves above
// is that phase times 2^o, wrapped.
//
// Master oscillator: an LC oscillator (TR2, the "yellow" coil 54, varicap
// BB113 for the TUNING control) feeding an SAA1030. The frequency of that
// oscillator is not written on the sheet; 4.68864 MHz is the figure published
// for the SAA1030 (est.), and the twelve dividers are the integers that give
// the tempered scale from it, to within 0.5 cent (est.: the chip is described
// as switching between two ratios to come closer still). A is 4688640 / 1332
// = 3520 Hz exactly.
//
// Waveform [SD p.7, divider circuits, with the two little drawings beside
// capacitor 34]. The square wave of a divider goes through a capacitor, a
// diode and a divider of resistors (22k + 5k6, 18k across): the capacitor
// passes the edges, the diode keeps the positive ones. What reaches the gate
// of a key is a spike that falls back exponentially during the first half of
// the period, and nothing during the second half, where the diode is blocked:
//     v(t) = exp(-t / tau)   for t < T / 2,   0 after
// The capacitor changes every three or four notes (table "capacitor values
// (divider circuits)": 5n6 for the highest C, 180n for the lowest), so that
// tau / T stays between 0.34 and 0.45 over the five octaves. tau = C * 28.9k:
// the 18k that pulls the divider output up, in series with 18k || 27k6
// (est. for the choice of the edge that goes through the pull-up).
// kShape is that table, from the highest tone down (tools/derive.py).
#pragma once
#include "Common.hpp"

namespace solina {

static constexpr int kKeys = 49;         // C to C, four octaves
static constexpr int kBassKeys = 20;     // C to G: "low-tone selection circuit", key 1 to key 20
static constexpr int kTones = 73;        // tone 0 = C at 32.7 Hz (16' of the lowest key), tone 72 = C at 2093 Hz
static constexpr int kLowestNote = 36;   // MIDI note of the lowest key at 8'
static constexpr double kMasterHz = 4688640.0;
// Dividers for C7 .. B7 (tones 72 and the eleven above, were they built).
static constexpr int kDivider[12] = {2240, 2114, 1996, 1884, 1778, 1678, 1584, 1495, 1411, 1332, 1257, 1187};

// tau / T of the tones 72 down to 12.
static constexpr float kShape[61] = {
	0.339f, 0.388f, 0.366f, 0.346f, 0.394f, 0.372f, 0.351f, 0.404f, 0.381f, 0.360f, 0.339f, 0.384f, 0.363f,
	0.342f, 0.404f, 0.381f, 0.360f, 0.340f, 0.385f, 0.363f, 0.343f, 0.396f, 0.373f, 0.352f, 0.408f, 0.385f,
	0.364f, 0.343f, 0.396f, 0.374f, 0.353f, 0.394f, 0.371f, 0.351f, 0.399f, 0.376f, 0.355f, 0.335f, 0.377f,
	0.356f, 0.408f, 0.385f, 0.363f, 0.414f, 0.391f, 0.449f, 0.424f, 0.400f, 0.378f, 0.357f, 0.404f, 0.381f,
	0.360f, 0.425f, 0.401f, 0.378f, 0.357f, 0.405f, 0.382f, 0.360f, 0.340f,
};

/** exp(-x) for x in 0..8, read from a table: a hundred tones may need it at
every sample. */
struct ExpTable {
	static constexpr int kSize = 1024;
	static constexpr float kRange = 8.f;
	float value[kSize + 2];

	ExpTable() {
		for (int i = 0; i < kSize + 2; i++)
			value[i] = std::exp(-kRange * i / kSize);
	}
	float operator()(float x) const {
		if (!(x < kRange))
			return 0.f;
		float p = x * (kSize / kRange);
		int i = (int) p;
		return value[i] + (value[i + 1] - value[i]) * (p - i);
	}
};

inline const ExpTable& expTable() {
	static const ExpTable table;
	return table;
}

/** What a step of height 1 at phase 0 leaves on the two samples around it once
it is band-limited (two-sample polynomial). `t` is the phase, `dt` its
increment. */
inline float blep(float t, float dt) {
	if (t < dt) {
		float x = t / dt;
		return x + x - x * x - 1.f;
	}
	if (t > 1.f - dt) {
		float x = (t - 1.f) / dt;
		return x * x + x + x + 1.f;
	}
	return 0.f;
}

struct ToneGenerator {
	double master[12] = {};   // phase of the lowest octave of each note of the scale
	double step[12] = {};     // its increment per sample
	float toneDt[kTones] = {};
	float invShape[kTones] = {};
	float halfLevel[kTones] = {};   // what is left of the spike when the diode blocks
	float sampleRate = 48000.f;
	float tuning = 0.f;

	ToneGenerator() {
		setSampleRate(48000.f);
		reset();
	}

	void reset() {
		// The dividers wake up in any state: the twelve notes are not in phase
		// with one another. Fixed values, so that a render is repeatable.
		uint32_t s = 0x1234ABCDu;
		for (int i = 0; i < 12; i++) {
			s = s * 1664525u + 1013904223u;
			master[i] = (s >> 8) * (1.0 / 16777216.0);
		}
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		setTuning(tuning);
	}

	/** Hz of a tone with the TUNING control in the middle. */
	static double toneHz(int tone) {
		return kMasterHz / kDivider[tone % 12] / (double) (1 << (6 - tone / 12));
	}

	/** `semitones` away from A = 440 Hz: the varicap of the master oscillator
	moves the twelve notes together. */
	void setTuning(float semitones) {
		tuning = semitones;
		double ratio = std::exp2((double) semitones / 12.0);
		for (int pc = 0; pc < 12; pc++)
			step[pc] = toneHz(pc) * ratio / sampleRate;
		for (int t = 0; t < kTones; t++) {
			toneDt[t] = (float) (step[t % 12] * (double) (1 << (t / 12)));
			float shape = t >= 12 ? kShape[72 - t] : kShape[60];
			invShape[t] = 1.f / shape;
			halfLevel[t] = std::exp(-0.5f / shape);
		}
	}

	/** The same for a pitch that moves all the time (the PITCH cable of Rack):
	only what depends on the pitch is worked out again. */
	void retune(float semitones) {
		tuning = semitones;
		double ratio = std::exp2((double) semitones / 12.0);
		for (int pc = 0; pc < 12; pc++)
			step[pc] = toneHz(pc) * ratio / sampleRate;
		for (int t = 0; t < kTones; t++)
			toneDt[t] = (float) (step[t % 12] * (double) (1 << (t / 12)));
	}

	void advance() {
		for (int pc = 0; pc < 12; pc++) {
			master[pc] += step[pc];
			if (master[pc] >= 1.0)
				master[pc] -= 1.0;
		}
	}

	/** Phase of a tone, 0..1. */
	float phase(int tone) const {
		double p = master[tone % 12] * (double) (1 << (tone / 12));
		return (float) (p - (double) (int64_t) p);
	}

	/** The spike of the "sawtooth circuits", band-limited. */
	float wave(int tone) const {
		float ph = phase(tone), dt = toneDt[tone];
		float v = ph < 0.5f ? expTable()(ph * invShape[tone]) : 0.f;
		// Up by 1 at the start of the period, down by what is left at its middle.
		v += 0.5f * blep(ph, dt);
		float half = ph + 0.5f;
		if (half >= 1.f)
			half -= 1.f;
		v -= 0.5f * halfLevel[tone] * blep(half, dt);
		return v;
	}

	/** The spike of the bass register: the same edge through a small capacitor
	(`tau` seconds), gone long before the next one. */
	float pulse(int tone, float tau) const {
		float ph = phase(tone), dt = toneDt[tone];
		float v = expTable()(ph / (tau * dt * sampleRate));
		return v + 0.5f * blep(ph, dt);
	}
};

}  // namespace solina
