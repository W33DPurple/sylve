// JP 8000: the two oscillators of a voice, computed at 44.1 kHz. Free of
// <rack.hpp>.
//
// What the manual says of them [Manual p.55-59]:
//   - OSC 1 has seven waveforms, each with two controls of its own: SUPER SAW
//     (DETUNE, MIX), TRIANGLE MOD (OFFSET, LFO 1 DEPTH), NOISE (CUTOFF FREQ,
//     RESONANCE), FEEDBACK OSC (HARMONICS, FEEDBACK AMOUNT), the square (PW,
//     PWM DEPTH), the sawtooth and the triangle (SHAPE, LFO 1 DEPTH);
//   - OSC 2 has the square, the sawtooth and the triangle, a RANGE and a
//     FINE/WIDE tuning, and SYNC: "each time the OSC 1 waveform returns to the
//     beginning of its period, OSC 2 will also be forcibly reset";
//   - RING "multiples the OSC 1 and OSC 2 waveforms" and its output takes the
//     place of OSC 2 in front of OSC BALANCE; X-MOD is "when OSC 2 modify the
//     frequency of OSC 1" [Manual p.59, diagram].
// The Super Saw is documented by measurements and has its own file. For all
// the other waveforms the only documents are a sentence and three or four
// oscilloscope drawings each: what follows is written to give those drawings,
// and is marked (est.) wherever the drawings do not decide.
//
// The steps of the square, of the sawtooth and of the wrapped triangle are
// smoothed over the sample before them and the sample after them (est.: how
// the machine computes these waveforms is not documented; only the sawtooths
// of the Super Saw are known to be plain ramps [Szabo]). That is where the one
// sample of delay of these oscillators comes from.
#pragma once
#include "SuperSaw.hpp"

namespace jp8000 {

// The waveforms, in the order of the LEDs of the panel [Service p.2]. The
// MIDI implementation numbers those of OSC 2 "PULSE, TRI, SAW" [Manual p.123]:
// the Rack parameter follows the panel.
enum Osc1Wave { W1_SUPER_SAW, W1_TRIANGLE_MOD, W1_NOISE, W1_FEEDBACK, W1_SQUARE, W1_SAW, W1_TRIANGLE, W1_COUNT };
enum Osc2Wave { W2_SQUARE, W2_SAW, W2_TRIANGLE, W2_COUNT };
enum Shape { SHAPE_SQUARE, SHAPE_SAW, SHAPE_TRIANGLE, SHAPE_TRIANGLE_MOD };

// The phase counts cycles, 0..1. At 0 the sawtooth has just dropped, the
// square has just risen and the triangle is at its top: that is where SYNC
// sends oscillator 2 ("the beginning of its period").
inline float triangleAt(double phase) {
	return 4.f * std::fabs((float) phase - 0.5f) - 1.f;
}

// Where an oscillator starts when PHASE RESET (added for Rack) is on: where
// its wave rises through zero, so that a note does not begin with a step; the
// square has no such place and starts with its high half.
inline double startPhase(int shape) {
	switch (shape) {
		case SHAPE_SAW: return 0.5;
		case SHAPE_SQUARE: return 0.0;
		default: return 0.75;
	}
}

/** What a square, a sawtooth or a triangle plays: set at the control rate. */
struct ShapeControl {
	int shape = SHAPE_SAW;
	float width = 0.5f;                       // square: the part of the cycle it is high
	float sawRamp = 1.f, sawSine = 0.f;       // sawtooth: the ramp, and sin(2 pi phase)
	float tri = 1.f, thin = 0.f, fold = 0.f;  // triangle: three shapes mixed
	float gain = 2.1f;                        // triangle mod: see Common.hpp

	/** SHAPE of the sawtooth, 0..1. "When the slider is at either end of its
	range, the sound will have a strong fundamental ... When the slider is in
	the center position, the sound will be thin, as though an HPF were applied
	to it" [Manual p.56]. The four drawings beside that text: at the bottom a
	sawtooth with rounded shoulders, a quarter of the way up a plain sawtooth,
	in the middle small waves between the steps, at the top nearly a sine. They
	are what a sawtooth gives when its fundamental alone is raised, left alone,
	removed, and inverted while the rest fades: the fundamental times 1.8 at
	the bottom, 1 at 0.3, 0 at 0.5 and -1.6 at the top, the harmonics whole up
	to the middle and down to 0.15 at the top (est. for the four numbers and
	for the straight lines between). */
	void setSaw(float p) {
		shape = SHAPE_SAW;
		float fundamental, harmonics = 1.f;
		if (p <= 0.3f)
			fundamental = 1.8f - 0.8f * p / 0.3f;
		else if (p <= 0.5f)
			fundamental = 1.f - (p - 0.3f) / 0.2f;
		else {
			float u = (p - 0.5f) / 0.5f;
			fundamental = -1.6f * u;
			harmonics = 1.f - 0.85f * u;
		}
		// The fundamental of the ramp 2 phase - 1 is -(2 / pi) sin(2 pi phase).
		sawRamp = harmonics;
		sawSine = -(2.f / kPi) * (fundamental - harmonics);
	}

	/** SHAPE of the triangle, 0..1. "As the slider is raised, the waveform
	will be modified more greatly, producing a sound with more overtones"
	[Manual p.56]. The three drawings: a triangle at the bottom; in the middle
	a small wave with a sharp point up and a sharp point down where the corners
	of the triangle were; at the top three humps per cycle, the middle one
	pointed, and a pointed dip between cycles. Here: the triangle; the triangle
	without its fundamental, three times louder; the triangle folded by a sine,
	sin(1.3 pi triangle), which has exactly those humps and points (est.: the
	drawings fix the look of the three waves, not how they are made nor what is
	between them). */
	void setTriangle(float p) {
		shape = SHAPE_TRIANGLE;
		if (p <= 0.5f) {
			tri = 1.f - 2.f * p;
			thin = 2.f * p;
			fold = 0.f;
		}
		else {
			tri = 0.f;
			thin = 2.f - 2.f * p;
			fold = 2.f * p - 1.f;
		}
	}

	void setSquare(float newWidth) {
		shape = SHAPE_SQUARE;
		width = newWidth;
	}

	/** TRIANGLE MOD: "a modification of a triangle wave, with a large number
	of overtones. Since there is much energy in the overtones and little in the
	fundamental, the result is similar to applying an HPF [...] to a square wave"
	[Manual p.55]. Its three drawings are a triangle taller than the range,
	whose top comes back in at the bottom and whose bottom comes back in at the
	top, as a number that overflows does: `newGain` is how tall. */
	void setTriangleMod(float newGain) {
		shape = SHAPE_TRIANGLE_MOD;
		gain = newGain;
	}
};

struct ShapeOsc {
	double phase = 0.0;
	float pending = 0.f;    // the last sample, still open to a correction
	bool wrapped = false;   // the phase went round during the last sample
	float wrapAlpha = 0.f;  // how long before the end of it, in samples
	float lastTall = 0.f;   // triangle mod: the tall triangle one sample ago

	void reset(double start, bool clear) {
		phase = start;
		wrapped = false;
		lastTall = 0.f;
		if (clear)
			pending = 0.f;
	}

	float naive(const ShapeControl& s) const {
		switch (s.shape) {
			case SHAPE_SQUARE:
				return phase < s.width ? 1.f : -1.f;
			case SHAPE_SAW:
				return s.sawRamp * (float) (2.0 * phase - 1.0) + (s.sawSine != 0.f ? s.sawSine * std::sin(2.f * kPi * (float) phase) : 0.f);
			case SHAPE_TRIANGLE: {
				float t = triangleAt(phase), y = s.tri * t;
				if (s.thin != 0.f)
					y += s.thin * 3.f * (t - (8.f / (kPi * kPi)) * std::cos(2.f * kPi * (float) phase));
				if (s.fold != 0.f)
					y += s.fold * std::sin(1.3f * kPi * t);
				return y;
			}
			default: {
				float u = s.gain * triangleAt(phase);
				return u - 2.f * std::floor(0.5f * (u + 1.f));
			}
		}
	}

	/** A step of `height` that happened `alpha` samples before the current
	sample: what it adds to that sample (returned) and to the one before. */
	float step(float height, float alpha) {
		alpha = clampf(alpha, 0.f, 1.f);
		pending += height * 0.5f * alpha * alpha;
		float b = 1.f - alpha;
		return -height * 0.5f * b * b;
	}

	/** Moves the phase forward by `amount` (of a step of `inc` per sample),
	which ends `alphaEnd` samples before the current sample, and corrects the
	steps of the square and of the sawtooth on the way. */
	float travel(double amount, float alphaEnd, double inc, const ShapeControl& s) {
		if (amount <= 0.0 || inc <= 0.0)
			return 0.f;
		float correction = 0.f;
		double before = phase, after = phase + amount;
		if (s.shape == SHAPE_SQUARE && before < s.width && after >= s.width)
			correction += step(-2.f, alphaEnd + (float) ((after - s.width) / inc));
		if (after >= 1.0) {
			after -= 1.0;
			wrapped = true;
			wrapAlpha = clampf(alphaEnd + (float) (after / inc), 0.f, 1.f);
			if (s.shape == SHAPE_SQUARE) {
				correction += step(2.f, wrapAlpha);
				if (after >= s.width)
					correction += step(-2.f, alphaEnd + (float) ((after - s.width) / inc));
			}
			else if (s.shape == SHAPE_SAW) {
				correction += step(-2.f * s.sawRamp, wrapAlpha);
			}
		}
		phase = after;
		return correction;
	}

	/** Moves the phase without making a sound: the master of SYNC when
	oscillator 1 plays the Super Saw or the noise. */
	void advance(double inc) {
		wrapped = false;
		double p = phase + inc;
		if (p >= 1.0) {
			p -= 1.0;
			wrapped = true;
			wrapAlpha = inc > 0.0 ? clampf((float) (p / inc), 0.f, 1.f) : 0.f;
		}
		else if (p < 0.0) {
			p += 1.0;
		}
		phase = p;
	}

	/** One sample, the phase moving by `inc` (-0.5 to 0.5: the cross
	modulation can take it backwards, where nothing is corrected). */
	float process(double inc, const ShapeControl& s) {
		wrapped = false;
		float correction = 0.f;
		if (inc >= 0.0) {
			correction = travel(inc, 0.f, inc, s);
		}
		else {
			double p = phase + inc;
			phase = p < 0.0 ? p + 1.0 : p;
		}
		if (s.shape == SHAPE_TRIANGLE_MOD) {
			// The tall triangle went through an edge of the range between the
			// last sample and this one: the wave jumped by the whole range.
			float tall = s.gain * triangleAt(phase);
			float n0 = std::floor(0.5f * (lastTall + 1.f)), n1 = std::floor(0.5f * (tall + 1.f));
			if (n0 != n1 && tall != lastTall) {
				float edge = 2.f * std::max(n0, n1) - 1.f;
				correction += step(-2.f * (n1 - n0), (tall - edge) / (tall - lastTall));
			}
			lastTall = tall;
		}
		float out = pending;
		pending = naive(s) + correction;
		return out;
	}

	/** One sample of a synchronised oscillator: `alpha` samples before the
	end of this sample its master went round and it starts its cycle again. The
	jump of the waveform is corrected like the others. */
	float processSync(double inc, const ShapeControl& s, float alpha) {
		wrapped = false;
		alpha = clampf(alpha, 0.f, 1.f);
		float correction = travel(inc * (1.f - alpha), alpha, inc, s);
		float before = naive(s);
		phase = 0.0;
		correction += step(naive(s) - before, alpha);
		correction += travel(inc * alpha, 0.f, inc, s);
		float out = pending;
		pending = naive(s) + correction;
		return out;
	}
};

/** NOISE: "By applying a [low pass filter] to noise, many different 'colors' of
noise can be produced"; raising CUTOFF FREQ gives "more high frequency
components, and at the same time the volume will also increase"; RESONANCE
gives "a greater sense of pitch. If the slider is raised all the way, a sine
wave will result" [Manual p.55-56]. White noise through a two-pole low-pass
filter whose Q goes from 0.5 to 500 over the slider (est.); on its last three
steps the filter comes to feed itself, and the noise only starts a sine that
holds its level. The output is divided by the fourth root of the Q, so that
the ringing filter is about as loud as the open noise (est.). */
struct NoiseOsc {
	Noise white;
	float ic1 = 0.f, ic2 = 0.f;
	float band = 0.f;  // the band-pass output one sample ago

	void clear() {
		ic1 = ic2 = band = 0.f;
	}

	static constexpr float kSelfStart = 124.f;  // where the filter starts to feed itself
	static constexpr float kSelfGrowth = 0.0035f;

	/** 1 / Q for RESONANCE 0..127. */
	static float damping(float resonance) {
		float v = clampf(resonance, 0.f, 127.f);
		if (v >= kSelfStart)
			return 0.002f - 0.022f * (v - kSelfStart) / (127.f - kSelfStart);
		return 2.f * std::pow(0.001f, v / kSelfStart);
	}

	/** What the output is multiplied by. */
	static float level(float k) {
		return std::sqrt(std::sqrt(0.5f * std::max(k, 0.002f)));
	}

	float process(float g, float k, float norm) {
		// The damping rises with the square of what rings: that is what holds
		// the sine at its level, 0.6 of an oscillator once divided.
		k += kSelfGrowth * band * band;
		float a1 = 1.f / (1.f + g * (g + k));
		float a2 = g * a1;
		float v3 = white.next() - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + g * a2 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		band = clampf(v1, -16.f, 16.f);
		return 1.5f * std::tanh(norm * v2 * (1.f / 1.5f));
	}
};

/** FEEDBACK OSC: "This sound is similar to electric guitar feedback ...
FEEDBACK AMOUNT: Adjust the amount of feedback to adjust the level of the
harmonics. HARMONICS: Vary the sound of the harmonics" [Manual p.56]. Nothing
else is documented: this is an instrument of its own that answers that
description, not the algorithm of the machine (est., all of it).

A sawtooth at the pitch of the note excites a loop one period long: a delay
line, a band-pass filter of Q 3 tuned to the harmonic HARMONICS points at, a
saturation, and back. Below the gain where the loop sustains itself it adds a
formant to the sawtooth; above it the loop howls on the harmonic nearest to
HARMONICS and jumps to the next one as the slider moves, as a guitar in front
of its amplifier does. */
struct FeedbackOsc {
	static constexpr int kSize = 4096;  // a period down to 11 Hz
	float line[kSize] = {};
	int write = 0;
	float ic1 = 0.f, ic2 = 0.f;

	void clear() {
		for (float& x : line)
			x = 0.f;
		write = 0;
		ic1 = ic2 = 0.f;
	}

	static constexpr float kK = 1.f / 3.f;  // 1 / Q of the band-pass filter

	/** The length of the loop in samples for a note of `inc` cycles per
	sample, howling on harmonic `harmonic` (a real number: the nearest whole
	one is tuned), and the coefficient of the filter. The filter turns the
	phase of what goes round unless the harmonic is exactly at its centre: the
	delay is shortened or lengthened by that much, so that the howl is in tune
	with the sawtooth. */
	static void tune(double inc, float harmonic, float& delay, float& g) {
		const double pi = 3.14159265358979323846;
		inc = std::max(inc, 1.0 / (kSize - 8));
		double centre = std::min(harmonic * inc, 0.45);
		g = (float) std::tan(pi * centre);
		double n = std::max(1.0, std::floor(harmonic + 0.5));
		double w = std::tan(pi * std::min(n * inc, 0.49)) / g;
		double turn = std::atan((1.0 - w * w) / (kK * w));
		delay = (float) ((1.0 + turn / (2.0 * pi * n)) / inc);
	}

	float process(float exciter, float delay, float g, float amount) {
		float d = clampf(delay, 2.f, kSize - 4.f);
		float r = (float) write - d;
		if (r < 0.f)
			r += kSize;
		int i = (int) r;
		float t = r - i;
		float x = line[i & (kSize - 1)] + t * (line[(i + 1) & (kSize - 1)] - line[i & (kSize - 1)]);
		float a1 = 1.f / (1.f + g * (g + kK));
		float a2 = g * a1;
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + g * a2 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		float y = exciter + amount * std::tanh(2.f * kK * v1);
		line[write] = y;
		write = (write + 1) & (kSize - 1);
		return y;
	}
};

/** What the oscillators of a voice need for a block: set at the control rate
of the voice, read at 44.1 kHz. */
struct OscControl {
	int wave1 = W1_SUPER_SAW;
	double inc1 = 0.0, inc2 = 0.0;  // cycles per sample at kOscRate
	ShapeControl shape1, shape2;
	SuperSawControl superSaw;
	float noiseG = 0.1f, noiseK = 2.f, noiseNorm = 1.f;
	float feedbackDelay = 100.f, feedbackG = 0.1f, feedbackAmount = 0.f;
	float xmod = 0.f;               // depth of the cross modulation, 0 = none
	bool sync = false, ring = false;
	float gain1 = 1.f, gain2 = 0.f; // OSC BALANCE
};

struct OscSection {
	ShapeOsc osc1, osc2;
	SuperSaw superSaw;
	NoiseOsc noise;
	FeedbackOsc feedback;
	float last2 = 0.f;  // the last sample of oscillator 2, for the cross modulation

	/** Free-running oscillators start anywhere. */
	void seed(Noise& random) {
		osc1.phase = random.unit();
		osc2.phase = random.unit();
		superSaw.start(random);
		noise.white.seed((uint32_t) (random.unit() * 4.0e9f) | 1u);
	}

	/** One sample at kOscRate: the mix of the two oscillators. */
	float process(const OscControl& c) {
		// --- Oscillator 1 --------------------------------------------------------
		// "If the OSC1 section [WAVEFORM] is set to SUPER SAW or NOISE, the
		// Cross Modulation effect can not be obtained" [Manual p.58].
		double inc1 = c.inc1;
		bool modulated = c.xmod != 0.f && c.wave1 != W1_SUPER_SAW && c.wave1 != W1_NOISE;
		if (modulated) {
			inc1 *= 1.0 + (double) c.xmod * last2;
			inc1 = inc1 < -0.45 ? -0.45 : (inc1 > 0.45 ? 0.45 : inc1);
		}
		float o1;
		switch (c.wave1) {
			case W1_SUPER_SAW:
				// The master of SYNC is a phase at the pitch of the note (est.).
				osc1.advance(inc1);
				o1 = superSaw.process(c.superSaw);
				break;
			case W1_NOISE:
				osc1.advance(inc1);
				o1 = noise.process(c.noiseG, c.noiseK, c.noiseNorm);
				break;
			case W1_FEEDBACK:
				o1 = 0.7f * feedback.process(0.5f * osc1.process(inc1, c.shape1), c.feedbackDelay, c.feedbackG, c.feedbackAmount);
				break;
			default:
				o1 = osc1.process(inc1, c.shape1);
				break;
		}

		// --- Oscillator 2 --------------------------------------------------------
		float o2 = 0.f;
		if (c.gain2 != 0.f || modulated) {
			o2 = (c.sync && osc1.wrapped) ? osc2.processSync(c.inc2, c.shape2, osc1.wrapAlpha) : osc2.process(c.inc2, c.shape2);
		}
		else {
			// Not heard: it only goes on turning.
			if (c.sync && osc1.wrapped)
				osc2.phase = c.inc2 * osc1.wrapAlpha;
			else
				osc2.advance(c.inc2);
			osc2.pending = 0.f;
		}
		last2 = o2;
		// "Ring Modulator multiples the OSC 1 and OSC 2 waveforms"; its output
		// goes where OSC 2 went [Manual p.58-59].
		return c.gain1 * o1 + c.gain2 * (c.ring ? o1 * o2 : o2);
	}
};

}  // namespace jp8000
