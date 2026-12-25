// JP 8000: the filter of a voice, the envelopes and the LFOs. Free of
// <rack.hpp>.
//
// What is documented of the filter [Manual p.59-61]: three types, HPF, BPF and
// LPF; a slope of -12 or -24 dB per octave; a resonance that ends in
// oscillation; a key follow whose slopes are printed. What is not: the
// structure of the digital filter and every curve. Each pair of poles is a
// state-variable filter with its integrators solved without a one-sample delay
// [Zavalishin]; the -24 dB filter is two of them in a row, the first one with
// the resonance and the second one flat (est.).
#pragma once
#include "Common.hpp"

namespace jp8000 {

// In the order of the LEDs of the panel [Service p.2], which is also the
// order of the MIDI implementation [Manual p.123].
enum FilterType { FILTER_HPF, FILTER_BPF, FILTER_LPF, FILTER_TYPES };

/** tan(pi f / fs) for a cutoff frequency, kept under the Nyquist frequency. */
inline float filterG(float hz, float sampleTime) {
	float f = clampf(hz, 8.f, 21000.f) * sampleTime;
	return std::tan(kPi * std::min(f, 0.45f));
}

// Under zero the damping makes the filter feed itself. What stops the
// oscillation from growing: when what resonates goes above 0.9 of an
// oscillator, the damping rises with the square of the excess. The oscillation
// settles a little above the level of one oscillator. This only acts where
// the resonance is high, above a Q of 10, more and more as the damping goes
// to zero: under that the filter is linear (est., all of it).
static constexpr float kDampingKnee = 0.9f;
static constexpr float kDampingGrowth = 4.f;
static constexpr float kDampingBelow = 0.1f;

/** Two poles. `k` is 1 / Q. */
struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float band = 0.f;  // the band-pass output one sample ago

	void reset() {
		ic1 = ic2 = band = 0.f;
	}

	float process(float x, float g, float k, int type, float flat) {
		float over = std::fabs(band) - kDampingKnee;
		if (over > 0.f && k < kDampingBelow)
			k += std::min(1.f - k / kDampingBelow, 1.5f) * kDampingGrowth * over * over;
		float a1 = 1.f / (1.f + g * (g + k));
		float a2 = g * a1;
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + g * a2 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		band = clampf(v1, -8.f, 8.f);
		switch (type) {
			case FILTER_LPF: return v2;
			case FILTER_HPF: return x - k * v1 - v2;
			// The band-pass at the level it has without resonance: the
			// resonance raises its peak, as it does in the two other types.
			default: return flat * v1;
		}
	}
};

/** The filter of a voice: two poles, or four with the -24 dB button. */
struct Filter {
	Svf a, b;

	void reset() {
		a.reset();
		b.reset();
	}

	// The flat second section of the -24 dB filter: Q 0.707.
	static constexpr float kFlatK = 1.4142136f;
	// A band-pass filter of Q 0.5 passes its centre at half level: this
	// brings it back (est.: the level of the BPF is not documented).
	static constexpr float kBandGain = 2.f;

	float process(float x, float g, float k, int type, bool fourPoles) {
		float y = a.process(x, g, k, type, kBandGain);
		if (fourPoles)
			y = b.process(y, g, kFlatK, type, kFlatK);
		return y;
	}
};

// ---------------------------------------------------------------------------
// Envelopes
// ---------------------------------------------------------------------------

/** A falling segment: the coefficient that takes it to its end in `seconds`
(see kFallOvershoot). */
inline float fallCoef(float seconds, float dt) {
	float tau = std::max(seconds, 0.0005f) / std::log((1.f + kFallOvershoot) / kFallOvershoot);
	return 1.f - std::exp(-dt / tau);
}
/** The same for the attack, which aims above its end (see kAttackOvershoot). */
inline float attackCoef(float seconds, float dt) {
	float tau = std::max(seconds, 0.0002f) / std::log((1.f + kAttackOvershoot) / kAttackOvershoot);
	return 1.f - std::exp(-dt / tau);
}

/** The four sliders of an envelope as rates: computed when a slider moves. */
struct EnvRates {
	float attack = 1.f, decay = 1.f, sustain = 1.f, release = 1.f;

	void set(float a, float d, float s, float r, float dt) {
		attack = attackCoef(attackSeconds(a), dt);
		decay = fallCoef(fallSeconds(d), dt);
		sustain = unit(s);
		release = fallCoef(fallSeconds(r), dt);
	}
};

/** A, D, S, R of the filter and of the amplifier [Manual p.61-62]: "A: The
time from when the note is played until the maximum ... is reached; D: The
time until [it] reaches a steady level; S: The level at which [it] will remain
steady; R: The time from when the note is released until the sound
disappears". A new note starts the attack from the level the envelope is at
(est.). */
struct Envelope {
	enum Stage { OFF, ATTACK, DECAY, SUSTAIN, RELEASE };
	int stage = OFF;
	float level = 0.f;
	float from = 0.f;  // the level the current fall started at

	void reset() {
		stage = OFF;
		level = 0.f;
	}

	void gateOn() {
		stage = ATTACK;
	}

	void gateOff() {
		if (stage != OFF && stage != RELEASE) {
			stage = RELEASE;
			from = level;
		}
	}

	/** One step of a fall from `from` to `end`, aiming a little beyond. */
	bool fall(float end, float coef) {
		float target = end - kFallOvershoot * (from - end);
		level += coef * (target - level);
		if ((from >= end && level <= end) || (from < end && level >= end)) {
			level = end;
			return true;
		}
		return false;
	}

	float process(const EnvRates& r) {
		switch (stage) {
			case ATTACK:
				level += r.attack * (1.f + kAttackOvershoot - level);
				if (level >= 1.f) {
					level = 1.f;
					stage = DECAY;
					from = 1.f;
				}
				break;
			case DECAY:
				if (fall(r.sustain, r.decay)) {
					stage = SUSTAIN;
					from = level;
				}
				break;
			case SUSTAIN:
				// The slider can move while the note is held.
				level = r.sustain;
				break;
			case RELEASE:
				if (fall(0.f, r.release))
					stage = OFF;
				break;
			default:
				level = 0.f;
				break;
		}
		return level;
	}
};

/** The envelope of OSC COMMON: A and D only. "A: The time from when the key
is pressed until the maximum pitch change is reached. D: The time from when
the maximum pitch change is reached until normal pitch is reached" [Manual
p.59]. It does not wait for the key to come up. */
struct PitchEnvelope {
	enum Stage { OFF, ATTACK, DECAY };
	int stage = OFF;
	float level = 0.f;

	void reset() {
		stage = OFF;
		level = 0.f;
	}

	void gateOn() {
		stage = ATTACK;
	}

	/** Advances by one control block. */
	float process(float attack, float decay) {
		if (stage == ATTACK) {
			level += attack * (1.f + kAttackOvershoot - level);
			if (level >= 1.f) {
				level = 1.f;
				stage = DECAY;
			}
		}
		else if (stage == DECAY) {
			level += decay * (-kFallOvershoot - level);
			if (level <= 0.f) {
				level = 0.f;
				stage = OFF;
			}
		}
		return level;
	}
};

// ---------------------------------------------------------------------------
// LFOs
// ---------------------------------------------------------------------------

// The waveforms of LFO 1, in the order of the LEDs [Service p.2] and of the
// MIDI implementation [Manual p.123].
enum LfoWave { LFO_TRIANGLE, LFO_SAW, LFO_SQUARE, LFO_SAMPLE_HOLD, LFO_WAVES };

/** One LFO for the whole patch (est.: whether each voice has its own is not
documented; the automatic panning, which is behind the effects [Manual p.65],
needs one that all the voices share). */
struct Lfo {
	float phase = 0.f;
	float value = 0.f;  // -1..1
	float held = 0.f;
	Noise random;

	void restart() {
		phase = 0.f;
		random.seed(0x1F2E3D4Cu);
		held = random.next();
	}

	/** "Sawtooth wave: When the sound reaches its minimum setting, it will
	then return to the maximum, and then begin to fall again"; "Square wave:
	The sound will alternate between two settings"; "Sample and hold: The sound
	will switch randomly between various settings" [Manual p.63]. The triangle
	starts at zero and rises, the square starts high (est.). */
	void process(float hz, float seconds, int wave) {
		phase += hz * seconds;
		if (phase >= 1.f) {
			phase -= std::floor(phase);
			held = random.next();
		}
		switch (wave) {
			case LFO_TRIANGLE: value = phase < 0.25f ? 4.f * phase : (phase < 0.75f ? 2.f - 4.f * phase : 4.f * phase - 4.f); break;
			case LFO_SAW: value = 1.f - 2.f * phase; break;
			case LFO_SQUARE: value = phase < 0.5f ? 1.f : -1.f; break;
			default: value = held; break;
		}
	}
};

}  // namespace jp8000
