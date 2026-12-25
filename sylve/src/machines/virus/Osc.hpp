// Virus B: the oscillators. Free of <rack.hpp>.
//
// What the manual says of them [Manual p.34-40, p.104-112]:
//   - SHAPE goes from a "wave" (far left) through the sawtooth (centre) to
//     the pulse (far right), "infinitely variable";
//   - WAVE SEL / PW sets the pulse width, 50 % at the far left and 0 % at the
//     far right, where "the wave no longer oscillates";
//   - the waves are 64 spectral waveshapes held in ROM, of which number 1 is
//     a sine and number 2 a triangle;
//   - oscillator 2 can be synchronised to oscillator 1 and frequency
//     modulated by it; oscillator 3 has neither;
//   - the sub-oscillator is a square or a triangle one octave below
//     oscillator 1.
// How the DSP makes these waveforms is not documented. Here they are built
// from a phase counter with two-sample polynomial corrections of every step
// (est.), which is where the one sample of delay comes from.
//
// THE WAVES ARE NOT THE ORIGINALS. The 62 waves after the triangle are ROM
// content of the Virus and are not reproduced: the wave selector offers the
// sine, the triangle and six additive waves written for this module, named
// "Own 3" to "Own 8" wherever they appear.
#pragma once
#include "Common.hpp"

namespace virusb {

// ---------------------------------------------------------------------------
// Waves
// ---------------------------------------------------------------------------

static constexpr int kWaves = 8;        // sine, triangle, six of our own
static constexpr int kWaveLevels = 6;   // 32, 16, 8, 4, 2, 1 harmonics
static constexpr int kWaveSize = 2048;
static constexpr int kWaveHarmonics = 32;

/** The harmonics of one wave: amplitude of harmonic n in h[n - 1], all in
sine phase so that every wave rises through zero where the sine does. */
struct WaveSpec {
	float h[kWaveHarmonics];
};

/** Band-limited tables of the eight waves, built once. Level L holds the
harmonics up to 32 >> L. */
struct WaveTables {
	float data[kWaves][kWaveLevels][kWaveSize + 1];

	WaveTables() {
		WaveSpec specs[kWaves] = {};
		// 1: sine, 2: triangle [Manual p.104].
		specs[0].h[0] = 1.f;
		for (int n = 1; n <= kWaveHarmonics; n += 2)
			specs[1].h[n - 1] = ((n / 2) % 2 ? -1.f : 1.f) / (float) (n * n);
		// --- Our own, NOT the waves of the Virus --------------------------------
		// Own 3: drawbars, the first harmonics of an organ.
		const float own3[8] = {1.f, 0.6f, 0.4f, 0.3f, 0.f, 0.2f, 0.f, 0.15f};
		for (int n = 0; n < 8; n++)
			specs[2].h[n] = own3[n];
		// Own 4: hollow, odd harmonics that stop at the ninth.
		for (int n = 1; n <= 9; n += 2)
			specs[3].h[n - 1] = 1.f / n;
		// Own 5: a formant, sixteen harmonics with a hump on the sixth.
		for (int n = 1; n <= 16; n++) {
			float d = (n - 6) / 2.5f;
			specs[4].h[n - 1] = 0.25f / n + 0.8f * std::exp(-d * d);
		}
		// Own 6: fundamental, octave and twelfth, a fifth mixed in.
		specs[5].h[0] = 1.f;
		specs[5].h[1] = 0.5f;
		specs[5].h[2] = 0.8f;
		// Own 7: sparse and glassy.
		const int own7[5] = {1, 4, 7, 11, 16};
		for (int i = 0; i < 5; i++)
			specs[6].h[own7[i] - 1] = 1.f / (1.f + 0.6f * i);
		// Own 8: a sawtooth rounded off, 1 / n squared.
		for (int n = 1; n <= 12; n++)
			specs[7].h[n - 1] = 1.f / (float) (n * n);

		for (int w = 0; w < kWaves; w++) {
			float peak = 0.f;
			for (int level = 0; level < kWaveLevels; level++) {
				int top = kWaveHarmonics >> level;
				float* t = data[w][level];
				for (int i = 0; i <= kWaveSize; i++) {
					double phase = 2.0 * 3.14159265358979323846 * i / kWaveSize, acc = 0.0;
					for (int n = 1; n <= top; n++)
						if (specs[w].h[n - 1] != 0.f)
							acc += specs[w].h[n - 1] * std::sin(n * phase);
					t[i] = (float) acc;
					if (level == 0)
						peak = std::max(peak, std::fabs(t[i]));
				}
			}
			// Every wave peaks at 1, like the sawtooth.
			for (int level = 0; level < kWaveLevels; level++)
				for (int i = 0; i <= kWaveSize; i++)
					data[w][level][i] /= peak;
		}
	}

	/** The table of a wave whose harmonics stay under half the sample rate
	for a phase step of `dt`. */
	const float* pick(int wave, float dt) const {
		wave = wave < 0 ? 0 : (wave >= kWaves ? kWaves - 1 : wave);
		int level = 0;
		while (level < kWaveLevels - 1 && (kWaveHarmonics >> level) * dt > 0.45f)
			level++;
		return data[wave][level];
	}
};

inline const WaveTables& waveTables() {
	static const WaveTables tables;
	return tables;
}

inline float waveAt(const float* table, float phase) {
	float x = phase * kWaveSize;
	int i = (int) x;
	i = i < 0 ? 0 : (i >= kWaveSize ? kWaveSize - 1 : i);
	return table[i] + (x - i) * (table[i + 1] - table[i]);
}

inline float frac(float x) {
	return x - std::floor(x);
}

// The phase counts cycles, 0..1, and every waveform rises through zero at 0:
// the sine, the triangle, the sawtooth (whose step is therefore at 0.5) and
// the square. They have to agree: turning SHAPE from the sawtooth to the sine
// mixes "the overtones out of the signal until you can only hear the root
// note" [Manual p.36], which a sine and a sawtooth of opposite phases would
// not do. Which way the sawtooth runs is not documented: rising (est.).
inline float sawAt(float phase) {
	return 2.f * frac(phase + 0.5f) - 1.f;
}
/** A triangle in phase with the sine: 0 at 0, 1 at a quarter. */
inline float triAt(float phase) {
	return 4.f * std::fabs(frac(phase + 0.75f) - 0.5f) - 1.f;
}

/** What an oscillator plays: set from SHAPE and WAVE SEL / PW. */
struct OscShape {
	float wave = 0.f;    // level of the wave
	float saw = 1.f;     // level of the sawtooth
	float pulse = 0.f;   // level of a second sawtooth, subtracted
	float width = 0.5f;  // how far ahead the second one runs, in cycles
	int table = 0;       // which wave

	/** SHAPE 0..127 with the sawtooth at 64, pulse width 0..127 [Manual
	p.104]. "What you get are three sources, crossfaded by the Shape knob: at
	12 o'clock there's a static sawtooth; at the maximum anticlockwise setting
	there's a wavetable oscillator; and at the other extreme there's a pulse
	oscillator" [SOS]. Left of the centre the wave and the sawtooth are
	crossfaded. Right of it a second sawtooth, `width` of a cycle ahead, is
	subtracted more and more, which is the same thing as a crossfade from the
	sawtooth to a pulse that is high for `width` of the cycle. Both crossfades
	are linear (est.). */
	void set(float shape, float pulseWidth, int waveNumber) {
		table = waveNumber;
		shape = clampf(shape, 0.f, 127.f);
		if (shape <= 64.f) {
			saw = shape / 64.f;
			wave = 1.f - saw;
			pulse = 0.f;
		}
		else {
			wave = 0.f;
			saw = 1.f;
			pulse = (shape - 64.f) / 63.f;
		}
		// 50 % at the far left, 0 % at the far right.
		width = 0.5f * (1.f - clampf(pulseWidth, 0.f, 127.f) / 127.f);
	}
};

/** One oscillator. Its output is one sample late: a step in the waveform is
smoothed over the sample before it and the sample after it. */
struct Osc {
	float phase = 0.f;
	float pending = 0.f;     // the last sample, still open to a correction
	bool wrapped = false;    // the phase went round during the last sample
	float wrapAlpha = 0.f;   // how long before the end of it, in samples
	const float* table = nullptr;

	/** Starts the cycle at `startPhase`. `clear` forgets the sample that was
	still waiting: for a voice that was silent, so that every note begins the
	same. */
	void reset(float startPhase, bool clear) {
		phase = frac(startPhase);
		wrapped = false;
		if (clear)
			pending = 0.f;
	}

	float naive(const OscShape& s) const {
		float v = s.saw * sawAt(phase);
		if (s.pulse != 0.f)
			v -= s.pulse * sawAt(phase + s.width);
		if (s.wave != 0.f && table)
			v += s.wave * waveAt(table, phase);
		return v;
	}

	/** A step of `height` that happened `alpha` samples before the current
	sample: what it adds to that sample (returned) and to the one before. */
	float step(float height, float alpha) {
		pending += height * 0.5f * alpha * alpha;
		float b = 1.f - alpha;
		return -height * 0.5f * b * b;
	}

	/** Moves the phase forward by `amount` (of a step of `dt` per sample) that
	ends `alphaEnd` samples before the current sample, and corrects the steps
	of the two sawtooths on the way. Returns what they add to the sample. */
	float travel(float amount, float alphaEnd, float dt, const OscShape& s) {
		float correction = 0.f;
		if (amount > 0.f && dt > 0.f) {
			// The sawtooth falls by 2 at 0.5.
			float d = frac(0.5f - phase);
			if (d <= 0.f)
				d = 1.f;
			if (d <= amount && s.saw != 0.f)
				correction += step(-2.f * s.saw, alphaEnd + (amount - d) / dt);
			// The second one, subtracted, rises by 2 at 0.5 - width.
			if (s.pulse != 0.f) {
				d = frac(0.5f - s.width - phase);
				if (d <= 0.f)
					d = 1.f;
				if (d <= amount)
					correction += step(2.f * s.pulse, alphaEnd + (amount - d) / dt);
			}
			d = 1.f - phase;
			if (d <= amount) {
				wrapped = true;
				wrapAlpha = alphaEnd + (amount - d) / dt;
			}
			phase = frac(phase + amount);
		}
		return correction;
	}

	/** One sample, the phase moving by `dt` (0 to 0.5). */
	float process(float dt, const OscShape& s) {
		wrapped = false;
		table = s.wave != 0.f ? waveTables().pick(s.table, dt) : nullptr;
		float correction = travel(dt, 0.f, dt, s);
		float out = pending;
		pending = naive(s) + correction;
		return out;
	}

	/** One sample of a synchronised oscillator: `alpha` samples before the
	end of this sample its master went round and it starts its cycle again
	[Manual p.105]. The jump of the waveform is corrected like the others. */
	float processSync(float dt, const OscShape& s, float alpha, float startPhase) {
		wrapped = false;
		table = s.wave != 0.f ? waveTables().pick(s.table, dt) : nullptr;
		float correction = travel(dt * (1.f - alpha), alpha, dt, s);
		float before = naive(s);
		phase = frac(startPhase);
		correction += step(naive(s) - before, alpha);
		correction += travel(dt * alpha, 0.f, dt, s);
		float out = pending;
		pending = naive(s) + correction;
		return out;
	}
};

// Where a synchronised oscillator starts again: at the foot of its sawtooth
// (est.).
static constexpr float kSyncPhase = 0.5f;

/** The sub-oscillator: "always operates an octave below Oscillator 1"
[Manual p.39], a square or a triangle [Manual p.111]. It is clocked by the
turns of oscillator 1, as a divider would be (est.); its edges rise with the
zero crossings of oscillator 1 (est.). One sample late, like the others. */
struct SubOsc {
	bool second = false;  // which of the two cycles of oscillator 1 this is
	float pending = 0.f;

	void reset(bool clear) {
		second = false;
		if (clear)
			pending = 0.f;
	}

	float process(const Osc& master, bool triangle) {
		float correction = 0.f;
		if (master.wrapped) {
			// The square steps by 2, down then up; the triangle only turns.
			float height = triangle ? 0.f : (second ? 2.f : -2.f);
			second = !second;
			pending += height * 0.5f * master.wrapAlpha * master.wrapAlpha;
			float b = 1.f - master.wrapAlpha;
			correction = -height * 0.5f * b * b;
		}
		float out = pending;
		if (triangle)
			pending = triAt(0.5f * ((second ? 1.f : 0.f) + master.phase));
		else
			pending = (second ? -1.f : 1.f) + correction;
		return out;
	}
};

/** The noise generator with NOISE COLOR [Manual p.112]: white in the middle,
"lowpass (pink noise, dull and more bass)" to the left, "hipass (bright and
thin noise)" to the right. One pole each way; where it sits is not documented:
from 20 kHz down to 150 Hz, and from 20 Hz up to 8 kHz (est.). */
struct NoiseSource {
	Noise white;
	float low = 0.f;
	float color = 2.f, coef = 1.f;  // a colour that no knob gives: computed at the first sample

	float process(float newColor, float sampleTime) {
		if (newColor != color) {
			color = newColor;
			float c = clampf(color / 64.f, -1.f, 1.f);
			float hz = c < 0.f ? 20000.f * std::pow(150.f / 20000.f, -c) : 20.f * std::pow(400.f, c);
			coef = 1.f - std::exp(-2.f * kPi * std::min(hz * sampleTime, 0.45f));
		}
		float x = white.next();
		low += coef * (x - low);
		if (color < 0.f)
			return low;
		return color > 0.f ? x - low : x;
	}
};

}  // namespace virusb
