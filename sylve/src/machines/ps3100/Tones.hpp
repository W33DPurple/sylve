// The SIGNAL GENERATORS: twelve oscillators, one per note of the scale, and
// the dividers that make every key from them [Sch p11, KLM-64E, X-1208; two
// boards of six notes].
//
// One note of the scale, as drawn:
//   - a capacitor CT charged by a current sink (Q11~16, 62k and the PITCH
//     trimmer in its emitter) and emptied by Q21~26 / Q31~36: a sawtooth. The
//     twelve sinks hang on one control voltage, so the capacitor sets the
//     note [Sch p10, "CT chart": F 1500 + 47 pF ... E 820 pF; 1547 / 820 =
//     1.887 = eleven semitones]. F is the lowest oscillator, E the highest.
//   - an MM5824 (IC1~6), two dividers by 2, 4 and 8. The first is clocked by
//     the oscillator. SCALE closes one to three FET switches (Q41~66: 4', 8',
//     16', each one closing the shorter ones too through D1 and D2) that add
//     its outputs to the sawtooth through R91~96 100k, R101~106 51k and
//     R111~116 24k, the sawtooth itself coming through R151~156 100k: a
//     sawtooth with steps, one, two or three octaves below. The SPAN trimmer
//     (VR21~26) makes the sawtooth as tall as a step.
//   - the second divider is clocked by that stepped sawtooth and gives the
//     three octaves below it. Four output stages, one per octave of the
//     keyboard: the top octave takes the stepped sawtooth as it is, the next
//     adds one divider output (R201 100k, R211 100k), the next two (R221,
//     R231 200k, R241 100k), the lowest three (R251, R261 390k, R271 200k,
//     R281 100k).
// So the octaves of one note are one counter: locked in phase for ever, and a
// low key is a staircase of up to 64 cycles of its oscillator. The resistors
// are not exactly in the ratios 1, 2, 4 (51k for 50k, 24k for 25k, 390k for
// 400k): the steps do not quite meet, by 2 to 4 % of a step, and every low
// note carries a trace of its upper octaves. Both are reproduced here.
//
// Each stage ends in a PNP (Q151~186), its base on the stepped sawtooth, its
// emitter fed from two lines common to all the notes, WFR through 18k and WFD
// through a diode [Sch p9, KLM-63, X-1217 for what drives them]:
//   - sawtooth: WFR at +14.9 V. The transistor is a linear stage.
//   - rectangles and pulse: WFR at 0, WFD at one of three levels (dividers
//     5.6k/5.6k, 3.9k/6.2k, 1.8k/6.8k). The transistor is on while the
//     sawtooth is below WFD: a comparator, and the three levels are the
//     three widths of [Manual 2-3]: 1:1, 1:2, 1:9. The pulse is as tall as
//     WFD: a wider pulse is a taller one.
//   - PWM: WFD follows the PWM voltage; [Manual 2-3] gives 3:7 to 7:3.
//   - triangle: WFR at the level of the TRI ADJ trimmer. How this stage makes
//     a triangle could not be read from the drawing: the sawtooth is folded
//     at its middle here (est.), same frequency.
//
// Where the keyboard sits. [Manual33 1-1]: "When the FINE and COARSE tuning
// knobs are at their center positions also, the pitch of A will be 440Hz",
// without saying which A, and the keyboard is "F ~ E (4 oct) 48 keys" [Manual 7]. On
// 8' the lowest key is taken as F2, 87.3 Hz, which puts A = 440 Hz in the
// third octave (est.). The oscillators then run from F7 to E8, 2794 to
// 5274 Hz.
#pragma once
#include "Common.hpp"

namespace ps3100 {

static constexpr int kKeys = 48;
static constexpr int kNotes = 12;         // 0 = F ... 11 = E, as on the boards
static constexpr int kLowestMidi = 41;    // F2: the lowest key on 8' (est.)
static constexpr float kFreqF7 = 2793.826f;

// WAVE FORM, clockwise [Manual33, photograph of the PSU-3301 panel].
enum Wave { WAVE_TRI, WAVE_SAW, WAVE_REC_WIDE, WAVE_REC_NARROW, WAVE_PULSE, WAVE_PWM };

// Conductances into the SCALE node, the sawtooth being 1 (100k).
static constexpr float kScaleStep[3] = {1.f, 100.f / 51.f, 100.f / 24.f};
// The same for the lowest octave stage (390k, 390k, 200k, 100k).
static constexpr float kOctaveStep[3] = {1.f, 390.f / 200.f, 390.f / 100.f};

// The fraction of the cycle during which the transistor conducts [Manual 2-3]
// and how tall the pulse is against the sawtooth, peak to peak. The height
// follows WFD (0.50, 0.61, 0.79 of the supply [Sch p9]) against a sawtooth of
// about 10 V on 18k into the same load (est. for the sawtooth: its amplitude
// is a trimmer).
static constexpr float kDuty[3] = {0.5f, 2.f / 3.f, 0.9f};
inline float pulseHeight(float duty) {
	return 0.54f + 0.9f * (duty - 0.5f);
}
// PWM: 50 % at rest, 30 to 70 % with MG2 at full intensity [Manual 2-3]; MG2
// is +/-2.74 V [Sch p8].
static constexpr float kPwmPerVolt = 0.2f / 2.74f;

/** Where a key takes its tone. */
struct Tap {
	int note;    // 0..11
	int octave;  // dividers of the output stage: 0 for the top octave of keys, 3 for the lowest
};
inline Tap tapOfKey(int key) {
	return {key % 12, 3 - key / 12};
}

struct ToneGenerator {
	// Cycles of each oscillator, 0..64: the whole part is the state of the
	// six dividers, the fraction is where the sawtooth is.
	double count[kNotes] = {};
	double inc[kNotes] = {};
	bool wrapped[kNotes] = {};
	float frac[kNotes] = {}, fracBefore[kNotes] = {};
	int whole[kNotes] = {}, wholeBefore[kNotes] = {};
	int scale = 2;  // dividers closed by SCALE: 0 = 2', 3 = 16'
	float sampleRate = 48000.f;

	ToneGenerator() {
		start();
	}

	/** Power on: the oscillators and the dividers wake up anywhere. Fixed
	values, so that a render is repeatable. */
	void start() {
		uint32_t s = 0x1234ABCDu;
		for (int i = 0; i < kNotes; i++) {
			s = s * 1664525u + 1013904223u;
			count[i] = (s >> 8) * (64.0 / 16777216.0);
			wrapped[i] = false;
			whole[i] = wholeBefore[i] = (int) count[i];
			frac[i] = fracBefore[i] = (float) (count[i] - whole[i]);
		}
	}

	/** PHASE RESET: every capacitor empty, every divider at zero. */
	void restart() {
		for (int i = 0; i < kNotes; i++) {
			count[i] = 0.0;
			wrapped[i] = false;
			whole[i] = wholeBefore[i] = 0;
			frac[i] = fracBefore[i] = 0.f;
		}
	}

	/** Hz of an oscillator with every tuning control at its centre. */
	static float noteHz(int note) {
		return kFreqF7 * std::exp2(note / 12.f);
	}

	/** Hz of a key on a SCALE (0 = 2' ... 3 = 16'), everything centred. */
	static float keyHz(int key, int scaleDividers) {
		Tap t = tapOfKey(key);
		return noteHz(t.note) / (float) (1 << (scaleDividers + t.octave));
	}

	/** One sample. `ratio[i]` is what the tuning controls and the modulation
	make of oscillator i (1 = in tune). */
	// (corr melodie, M17, [cpu] #2) inc[i] kept while its ratio and the rate stay: the
	// same double, without twelve exp2 a sample.
	float incRatio[kNotes] = {}, incRate[kNotes] = {};
	void advance(const float* ratio) {
		for (int i = 0; i < kNotes; i++) {
			if (ratio[i] != incRatio[i] || sampleRate != incRate[i] || inc[i] == 0.0) {
				incRatio[i] = ratio[i];
				incRate[i] = sampleRate;
				inc[i] = std::min(0.45, (double) noteHz(i) * ratio[i] / sampleRate);
			}
			wholeBefore[i] = whole[i];
			fracBefore[i] = frac[i];
			double c = count[i] + inc[i];
			if (c >= 64.0)
				c -= 64.0;
			count[i] = c;
			whole[i] = (int) c;
			frac[i] = (float) (c - whole[i]);
			wrapped[i] = whole[i] != wholeBefore[i];
		}
	}

	/** The stepped sawtooth of a tap, 0..1, for a state of the dividers and a
	place in the cycle of the oscillator. `slope` is how much it rises per
	cycle of the oscillator. */
	float stair(int q, float f, int octave, float& slope) const {
		float x = f, sum = 1.f;
		for (int j = 0; j < scale; j++) {
			x += ((q >> j) & 1) * kScaleStep[j];
			sum += kScaleStep[j];
		}
		x /= sum;
		slope = 1.f / sum;
		if (octave == 0)
			return x;
		int r = q >> scale;
		float total = 1.f;
		if (octave == 3) {
			for (int j = 0; j < 3; j++) {
				x += ((r >> j) & 1) * kOctaveStep[j];
				total += kOctaveStep[j];
			}
		}
		else {
			// 100k and 100k; 200k, 200k and 100k: exact.
			for (int j = 0; j < octave; j++) {
				x += ((r >> j) & 1) * (float) (1 << j);
				total += (float) (1 << j);
			}
		}
		slope /= total;
		return x / total;
	}
};

/** The output stage of one key: the stepped sawtooth through its PNP, with
the corners that fall between two samples spread over them. It runs one
sample late, the price of spreading a corner over the sample before it. */
struct KeyTone {
	float held = 0.f;

	void reset() {
		held = 0.f;
	}

	static float shape(int wave, float y, float duty, float height) {
		switch (wave) {
			case WAVE_SAW:
				return 2.f * y - 1.f;
			case WAVE_TRI:
				return 2.f * std::fabs(2.f * y - 1.f) - 1.f;
			default:
				// On below the threshold; the mean is taken out, as the
				// coupling capacitor after the filter does.
				return 2.f * height * ((y < duty ? 1.f : 0.f) - duty);
		}
	}
	static float shapeSlope(int wave, float y) {
		if (wave == WAVE_SAW)
			return 2.f;
		if (wave == WAVE_TRI)
			return y < 0.5f ? -4.f : 4.f;
		return 0.f;
	}

	/** One sample. `duty` only matters to the pulses. */
	float process(const ToneGenerator& g, Tap tap, int wave, float duty) {
		int i = tap.note;
		float height = pulseHeight(duty);
		float inc = (float) g.inc[i];
		float slope;
		float y = g.stair(g.whole[i], g.frac[i], tap.octave, slope);
		float now = shape(wave, y, duty, height);
		float before = 0.f, after = 0.f;

		// A corner inside a ramp: the comparator switching off, or the fold of
		// the triangle. `f0`..`f1` is the part of a cycle run through, `ahead`
		// what was run after it.
		auto ramp = [&](int q, float f0, float f1, float ahead) {
			if (wave == WAVE_SAW)
				return;
			float level = wave == WAVE_TRI ? 0.5f : duty;
			float s;
			float y0 = g.stair(q, f0, tap.octave, s);
			float y1 = y0 + s * (f1 - f0);
			if (!(y0 < level && level <= y1))
				return;
			float at = f0 + (level - y0) / s;
			float d = clampf((f1 - at + ahead) / inc, 1e-4f, 1.f);
			if (wave == WAVE_TRI) {
				float turn = 8.f * s * inc;
				before += turn * blampBefore(d);
				after += turn * blampAfter(d);
			}
			else {
				float step = -2.f * height;
				before += step * blepBefore(d);
				after += step * blepAfter(d);
			}
		};

		if (g.wrapped[i]) {
			// The oscillator has reset: the stair jumps (to its foot once in
			// 2^n cycles, by the error of a resistor otherwise).
			float s0, s1;
			float yEnd = g.stair(g.wholeBefore[i], 1.f, tap.octave, s0);
			float yStart = g.stair(g.whole[i], 0.f, tap.octave, s1);
			float d = clampf(g.frac[i] / inc, 1e-4f, 1.f);
			float step = shape(wave, yStart, duty, height) - shape(wave, yEnd, duty, height);
			before += step * blepBefore(d);
			after += step * blepAfter(d);
			float turn = (shapeSlope(wave, yStart) * s1 - shapeSlope(wave, yEnd) * s0) * inc;
			before += turn * blampBefore(d);
			after += turn * blampAfter(d);
			ramp(g.wholeBefore[i], g.fracBefore[i], 1.f, g.frac[i]);
			ramp(g.whole[i], 0.f, g.frac[i], 0.f);
		}
		else
			ramp(g.whole[i], g.fracBefore[i], g.frac[i], 0.f);

		float out = held + before;
		held = now + after;
		return out;
	}
};

}  // namespace ps3100
