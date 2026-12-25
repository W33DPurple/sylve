// The factory presets of the module: eleven tones written for it (none is a
// Casio tone, none is transcribed from one). tools/make_presets.cpp writes
// them as Rack presets in presets/Cz101, tools/render.cpp plays them, and the
// tests check them.
//
// Reminders for whoever edits them:
//   - a rate takes the same time on the wave and amplitude envelopes: from
//     level 0 to 99, 3.4 ms at rate 99, and twice as long every 6.7 less
//     (86: 14 ms, 72: 54 ms, 66: 108 ms, 59: 0.22 s, 52: 0.43 s, 46: 0.87 s,
//     39: 1.7 s, 33: 3.5 s, 26: 7 s, 19: 14 s). A step that covers less of
//     the scale takes that much less;
//   - the amplitude is exponential: one level is 0.61 dB (90 is 5.5 dB down,
//     80 is 11.6 dB, 70 is 17.7 dB);
//   - the wave level 99 is the full wave form, 0 a sine; with a resonance
//     wave the level multiplies the frequency of the cosine, by 1 at 0 and
//     by 17 at 99;
//   - a pitch level up to 63 is in 1/16 semitone; 66 is an octave, and 6 more
//     another one. The pitch moves a semitone in 13 ms at rate 50, 4.3 ms at
//     60, 37 ms at 40;
//   - every note starts at the same point of its wave (the machine restarts
//     its oscillators), so a tone whose amplitude has fallen to nothing before
//     the next note repeats exactly.
#pragma once
#include "dsp/Params.hpp"

#include <initializer_list>
#include <vector>

namespace cz101 {

struct Preset {
	const char* file;  // name in Rack's preset menu, after the "NN_"
	Tone tone;
};

struct Step {
	int rate, level;
};

/** An envelope from its steps; the last one given is the end point. `sustain`
is the number of the step that holds, 0 if none. */
inline EnvData envelope(std::initializer_list<Step> steps, int sustain) {
	EnvData e;
	int i = 0;
	for (const Step& s : steps) {
		e.rate[i] = (uint8_t) s.rate;
		e.level[i] = (uint8_t) s.level;
		i++;
	}
	e.end = (uint8_t) i;
	e.sustain = (uint8_t) sustain;
	return e;
}

inline void detune(Tone& t, bool down, int octave, int note, int fine) {
	t.detuneDown = down;
	t.detuneOctave = (uint8_t) octave;
	t.detuneNote = (uint8_t) note;
	t.detuneFine = (uint8_t) fine;
}

inline void vibrato(Tone& t, int wave, int delay, int rate, int depth) {
	t.vibratoWave = (uint8_t) wave;
	t.vibratoDelay = (uint8_t) delay;
	t.vibratoRate = (uint8_t) rate;
	t.vibratoDepth = (uint8_t) depth;
}

/** Tight and dry: the sawtooth opens fully at once and closes in 57 ms to a
dull level; the amplitude is shut 23 ms after the key. One line: eight
notes. */
inline Tone rollingBassSaw() {
	Tone t;
	LineData& a = t.line[0];
	a.first = 1;
	a.env[ENV_DCW] = envelope({{99, 99}, {70, 14}, {70, 0}}, 2);
	a.env[ENV_DCA] = envelope({{99, 99}, {55, 88}, {80, 0}}, 2);
	return t;
}

/** The resonance wave under its sawtooth window: the cosine starts eleven
times the pitch of the note and falls to three times in 22 ms, the "wow" of a
filter that closes. */
inline Tone rollingBassResonance() {
	Tone t;
	LineData& a = t.line[0];
	a.first = 6;
	a.env[ENV_DCW] = envelope({{99, 62}, {74, 14}, {70, 0}}, 2);
	a.env[ENV_DCA] = envelope({{99, 99}, {55, 90}, {80, 0}}, 2);
	return t;
}

/** Two lines: a sawtooth, and a square an octave above multiplied by it (ring
modulation). The product stays on the harmonics of the note, since the second
line is an octave away, and growls while its wave closes. Both oscillators
restart with the note: every note is the same. */
inline Tone rollingBassRing() {
	Tone t;
	t.lineSelect = LINE_1_2;
	t.ring = 1;
	detune(t, false, 1, 0, 0);
	LineData& a = t.line[0];
	a.first = 1;
	a.env[ENV_DCW] = envelope({{99, 88}, {68, 18}, {70, 0}}, 2);
	a.env[ENV_DCA] = envelope({{99, 92}, {55, 84}, {80, 0}}, 2);
	LineData& b = t.line[1];
	b.first = 2;
	b.env[ENV_DCW] = envelope({{99, 75}, {64, 6}, {70, 0}}, 2);
	b.env[ENV_DCA] = envelope({{99, 90}, {60, 72}, {80, 0}}, 2);
	return t;
}

/** Long and hollow: a soft square that opens in a tenth of a second and
closes over two, on a near-sine one octave below (line 2' detuned down an
octave). Half a second of release. */
inline Tone deepLongBassHollow() {
	Tone t;
	t.lineSelect = LINE_1_2;
	detune(t, true, 1, 0, 0);
	LineData& a = t.line[0];
	a.first = 2;
	a.env[ENV_DCW] = envelope({{60, 48}, {28, 18}, {45, 0}}, 2);
	a.env[ENV_DCA] = envelope({{85, 88}, {30, 80}, {52, 0}}, 2);
	LineData& b = t.line[1];
	b.first = 1;
	b.env[ENV_DCW] = envelope({{70, 14}, {50, 0}}, 1);
	b.env[ENV_DCA] = envelope({{80, 99}, {50, 0}}, 1);
	return t;
}

/** A sine-like sub, and above it, 13 dB lower, the resonance wave under its
triangle window, whose cosine wanders up and down the harmonics for some
twelve seconds before it settles. */
inline Tone deepLongBassSweep() {
	Tone t;
	t.lineSelect = LINE_1_2;
	LineData& a = t.line[0];
	a.first = 1;
	a.env[ENV_DCW] = envelope({{99, 10}, {50, 0}}, 1);
	a.env[ENV_DCA] = envelope({{90, 99}, {48, 0}}, 1);
	LineData& b = t.line[1];
	b.first = 7;
	b.env[ENV_DCW] = envelope({{35, 70}, {22, 12}, {24, 55}, {22, 8}, {40, 0}}, 4);
	b.env[ENV_DCA] = envelope({{60, 78}, {48, 0}}, 1);
	return t;
}

/** A bell of glass: two near-sines, the second 17.3 semitones above (2.72
times the frequency) and multiplied by the first, which gives partials at 1.72
and 3.72 times the note. No sustain point: it rings and dies, the partials
first, and faster on high notes (amplitude key follow). */
inline Tone glassBell() {
	Tone t;
	t.lineSelect = LINE_1_2;
	t.ring = 1;
	detune(t, false, 1, 5, 20);
	LineData& a = t.line[0];
	a.first = 1;
	a.dcaFollow = 4;
	a.env[ENV_DCW] = envelope({{99, 8}, {45, 0}}, 0);
	a.env[ENV_DCA] = envelope({{99, 99}, {34, 0}}, 0);
	LineData& b = t.line[1];
	b.first = 1;
	b.dcaFollow = 4;
	b.env[ENV_DCW] = envelope({{99, 18}, {50, 0}}, 0);
	b.env[ENV_DCA] = envelope({{99, 99}, {40, 0}}, 0);
	return t;
}

/** A hollow organ: a rounded square and the same an octave above (line 1'),
on and off with the key, rounder towards the top of the keyboard (wave key
follow), with a slight vibrato that comes in after half a second. */
inline Tone hollowOrgan() {
	Tone t;
	t.lineSelect = LINE_1_1;
	detune(t, false, 1, 0, 2);
	vibrato(t, 1, 45, 62, 6);
	LineData& a = t.line[0];
	a.first = 2;
	a.dcwFollow = 3;
	a.env[ENV_DCW] = envelope({{99, 38}, {60, 0}}, 1);
	a.env[ENV_DCA] = envelope({{95, 79}, {75, 0}}, 1);
	return t;
}

/** Metal and noise: a pulse, and beside it a resonance wave whose pitch the
noise throws 32 semitones up at random 5000 times a second, while its own
pitch envelope falls 20 semitones. */
inline Tone metalNoise() {
	Tone t;
	t.lineSelect = LINE_1_2;
	t.noise = 1;
	detune(t, false, 0, 7, 30);
	LineData& a = t.line[0];
	a.first = 3;
	a.env[ENV_DCW] = envelope({{99, 90}, {50, 30}, {50, 0}}, 2);
	a.env[ENV_DCA] = envelope({{99, 80}, {60, 60}, {55, 0}}, 2);
	LineData& b = t.line[1];
	b.first = 8;
	b.env[ENV_DCO] = envelope({{99, 70}, {42, 0}, {50, 0}}, 2);
	b.env[ENV_DCW] = envelope({{99, 99}, {45, 20}, {40, 70}, {45, 0}}, 3);
	b.env[ENV_DCA] = envelope({{99, 99}, {50, 80}, {50, 0}}, 2);
	return t;
}

/** A pad that does not stand still: the wave envelopes of the two lines walk
through six and five slow steps of different lengths, about seventeen seconds
before they hold. A sawtooth and, slightly detuned, the resonance under its
triangle window. Slow attack, two seconds of release; like the organ, set a
little low so that a chord of four notes stays within 12 V. */
inline Tone evolvingPad() {
	Tone t;
	t.lineSelect = LINE_1_2;
	detune(t, false, 0, 0, 5);
	vibrato(t, 1, 60, 50, 4);
	LineData& a = t.line[0];
	a.first = 1;
	a.env[ENV_DCW] = envelope({{30, 55}, {24, 25}, {26, 70}, {22, 30}, {25, 60}, {22, 35}, {35, 0}}, 6);
	a.env[ENV_DCA] = envelope({{46, 85}, {38, 0}}, 1);
	LineData& b = t.line[1];
	b.first = 7;
	b.env[ENV_DCW] = envelope({{26, 40}, {22, 75}, {24, 20}, {20, 65}, {24, 30}, {35, 0}}, 5);
	b.env[ENV_DCA] = envelope({{42, 78}, {36, 0}}, 1);
	return t;
}

/** A zap: the pitch starts 40 semitones up and falls back in a fifth of a
second, on the resonance wave while it closes. No sustain point. */
inline Tone laserZap() {
	Tone t;
	LineData& a = t.line[0];
	a.first = 6;
	a.env[ENV_DCO] = envelope({{99, 80}, {58, 0}}, 0);
	a.env[ENV_DCW] = envelope({{99, 85}, {55, 20}, {55, 0}}, 0);
	a.env[ENV_DCA] = envelope({{99, 99}, {56, 0}}, 0);
	return t;
}

/** A lead: the saw-pulse wave twice, 12 cents apart (line 1'), bright at the
attack, duller as it holds and towards the top of the keyboard, with a delayed
vibrato. */
inline Tone sawPulseLead() {
	Tone t;
	t.lineSelect = LINE_1_1;
	detune(t, false, 0, 0, 8);
	vibrato(t, 1, 50, 63, 12);
	LineData& a = t.line[0];
	a.first = 5;
	a.dcwFollow = 4;
	a.env[ENV_DCW] = envelope({{99, 85}, {50, 55}, {60, 0}}, 2);
	a.env[ENV_DCA] = envelope({{99, 92}, {70, 0}}, 1);
	return t;
}

inline std::vector<Preset> factoryPresets() {
	return {
		{"01_Rolling bass 1 saw", rollingBassSaw()},
		{"02_Rolling bass 2 resonance", rollingBassResonance()},
		{"03_Rolling bass 3 ring", rollingBassRing()},
		{"04_Deep long bass hollow", deepLongBassHollow()},
		{"05_Deep long bass sweep", deepLongBassSweep()},
		{"06_Glass bell", glassBell()},
		{"07_Hollow organ", hollowOrgan()},
		{"08_Metal noise", metalNoise()},
		{"09_Evolving pad", evolvingPad()},
		{"10_Laser zap", laserZap()},
		{"11_Saw pulse lead", sawPulseLead()},
	};
}

}  // namespace cz101
