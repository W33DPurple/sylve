// The sources of control voltage: the two modulation generators, the noise,
// the sample and hold, the modulation VCA, the general envelope generator and
// the two voltage processors.
#pragma once
#include "Common.hpp"

namespace ps3100 {

// --- MODULATION GENERATOR 1 [Sch p7, KLM-63, X-1219] -----------------------------
// A sawtooth oscillator (C302 0.1 uF charged by an antilog pair Q301, emptied
// by Q303/Q304) from which the other waveforms are cut: IC33 turns the
// sawtooth over, D307/D308 and IC34 fold it into a triangle, a comparator
// makes the rectangle. Each output leaves through 1k over 2.2k: "5 V p-p" on
// the panel.
//   "The PS-3100 is able to generate signals from below 0.1Hz to above 1kHz"
// [Manual 1-9]: 0.1 Hz to 1 kHz here, four decades for the ten of the knob.
// The FREQ jack reaches the same converter through R302 100k over R343 1.8k,
// 17.7 mV per volt: one octave per volt.
//   The six positions, clockwise [Manual33, photograph of the panel]: TRI,
// SAW I, SAW II, REC, PINK NOISE, WHITE NOISE. Which sawtooth falls and which
// rises is not legible: SAW I falls here (est.), as on the other Korgs of
// those years.
enum Mg1Wave { MG1_TRI, MG1_SAW_DOWN, MG1_SAW_UP, MG1_REC, MG1_PINK, MG1_WHITE };

static constexpr float kMgVolts = 2.5f;

inline float mg1Hz(float knob) {
	return 0.1f * std::pow(10.f, 4.f * clampf(knob, 0.f, 1.f));
}

// Noise [Sch p7]: a transistor junction (Q307, "Noise"), two gain stages; the
// pink output is the white one through a network of four RC branches around
// IC31. Levels are trimmed by nothing: taken so that both fill the 5 V p-p of
// the other waveforms most of the time (est.).
struct NoiseSource {
	Noise rng;
	float b0 = 0.f, b1 = 0.f, b2 = 0.f;
	float white = 0.f, pink = 0.f;

	void reset() {
		rng.seed(0x51A7C3u);
		b0 = b1 = b2 = 0.f;
	}
	void step() {
		// The sum of three uniform numbers: close to a bell curve.
		float w = (rng.next() + rng.next() + rng.next()) * (1.f / 1.7f);
		white = clampf(w * 1.6f, -1.2f, 1.2f) * kMgVolts;
		// Three leaky integrators, -3 dB/octave over the audio band (the
		// usual economical pink filter).
		b0 = 0.99765f * b0 + w * 0.0990460f;
		b1 = 0.96300f * b1 + w * 0.2965164f;
		b2 = 0.57000f * b2 + w * 1.0526913f;
		pink = clampf((b0 + b1 + b2 + w * 0.1848f) * 0.42f, -1.2f, 1.2f) * kMgVolts;
	}
};

struct Mg1 {
	float phase = 0.f;
	float sampleRate = 48000.f;

	void reset() {
		phase = 0.f;
	}
	/** Volts of the chosen waveform. `freqVolts`: the FREQ jack. */
	float step(int wave, float knob, float freqVolts, const NoiseSource& noise) {
		float hz = clampf(mg1Hz(knob) * std::exp2(freqVolts), 0.005f, 0.45f * sampleRate);
		phase += hz / sampleRate;
		if (phase >= 1.f)
			phase -= 1.f;
		switch (wave) {
			case MG1_TRI:
				return kMgVolts * (1.f - 4.f * std::fabs(phase - 0.5f));
			case MG1_SAW_DOWN:
				return kMgVolts * (1.f - 2.f * phase);
			case MG1_SAW_UP:
				return kMgVolts * (2.f * phase - 1.f);
			case MG1_REC:
				return phase < 0.5f ? kMgVolts : -kMgVolts;
			case MG1_PINK:
				return noise.pink;
			default:
				return noise.white;
		}
	}
	bool led() const {
		return phase < 0.5f;
	}
};

// --- MODULATION GENERATOR 2 [Sch p8, KLM-63, X-1218] -------------------------------
// An integrator (R213 1M, C201 0.022 uF) and a Schmitt trigger (R217 51k
// against R218 100k: it turns at +/-4.56 V for an output of +/-13.5 V). The
// FREQ knob is the voltage that is integrated, 0 to 10 V through R211 15k,
// with R212 1M from the supply so that it never stops: 1.245 Hz per volt,
// 0.27 Hz at 0 and 12 Hz at 10. "Its frequency is variable between less than
// 0.3Hz and more than 10Hz. The output waveform is a triangle wave" [Manual
// 1-12]. Out through 1k over 1.5k: +/-2.74 V.
static constexpr float kMg2Min = 0.27f, kMg2Max = 12.f;
static constexpr float kMg2Volts = 2.74f;

inline float mg2Hz(float knob) {
	return kMg2Min + (kMg2Max - kMg2Min) * clampf(knob, 0.f, 1.f);
}

struct Mg2 {
	float phase = 0.f;
	float sampleRate = 48000.f;

	void reset() {
		phase = 0.f;
	}
	float step(float knob) {
		phase += mg2Hz(knob) / sampleRate;
		if (phase >= 1.f)
			phase -= 1.f;
		return kMg2Volts * (1.f - 4.f * std::fabs(phase - 0.5f));
	}
	bool led() const {
		return phase < 0.5f;
	}
};

// --- SAMPLE AND HOLD [Sch p17, KLM-76, X-1220] ----------------------------------------
// A clock (Q1/Q2 on C6 0.1 uF, fed by an antilog pair) closes a FET (Q7) for
// an instant onto a 0.1 uF capacitor read by a CA3140. The input is the
// S/H IN jack, and MG1 when nothing is plugged there [Manual 2-4].
//   The note beside the CLOCK FREQ pot on the sheet gives one frequency for
// one position and is not legible enough to trust. Taken (est.): 0.2 Hz at 0,
// eight octaves, 51 Hz at 10.
//   SYNCHRO loops SYNC OUT, a comparator on the input signal, back to the
// clock: "if the input signal is cyclic, this switch will synchronize the
// sampling rate with the input signal so that the stepped output signal will
// repeat itself in regular cycles"; with noise "both the pitch variations and
// the clock frequency will become random" [Manual33 1-9]. Here the clock
// restarts each time the input rises through zero (est. for the level).
inline float shClockHz(float knob) {
	return 0.2f * std::exp2(8.f * clampf(knob, 0.f, 1.f));
}

struct SampleHold {
	float phase = 0.f, held = 0.f, last = 0.f;
	float flash = 0.f;
	float sampleRate = 48000.f;

	void reset() {
		phase = held = last = flash = 0.f;
	}
	float step(float in, float knob, bool synchro) {
		phase += shClockHz(knob) / sampleRate;
		if (synchro && last <= 0.f && in > 0.f)
			phase = 0.f;
		last = in;
		if (phase >= 1.f) {
			phase -= 1.f;
			held = in;
			flash = 0.04f;
		}
		flash = std::max(0.f, flash - 1.f / sampleRate);
		return held;
	}
	bool led() const {
		return flash > 0.f;
	}
};

// --- MODULATION VCA [Sch p8] ---------------------------------------------------------------
// A photocoupler between two amplifiers. Its lamp is driven from the MVCA
// jack, "0V ~ +5V", and from +10 V through 100k when nothing is plugged:
// full level. It carries what the S/H - MG1 switch selects, and its output is
// both the "MG1 OUT" jack and what the three MG1 INT controls and the
// amplitude modulator receive. Gain taken as V / 5 (est.: the law of the
// lamp and of the cell is not known).
inline float mvcaGain(bool plugged, float volts) {
	return plugged ? clampf(volts / 5.f, 0.f, 1.f) : 1.f;
}

// --- GENERAL ENVELOPE GENERATOR [Sch p15, KLM-76, X-1221] ---------------------------------------
// One for the whole instrument: a delay, then an attack, then a release when
// the trigger ends. Each of the three knobs carries on the sheet "max 10
// sec". The same antilog pairs and 1 uF as the envelope of a key: 1 ms to
// 10 s on an exponential law (est. for the short end and for the law).
//   Outputs. The jack that follows the polarity switch gives, on one side, an
// envelope that rises from -5 V to 0 V, on the other one that falls from
// +5 V to 0 V [Sch p23, the block diagram printed on the panel: the two
// levels are written beside each little drawing]. It is the one wired to the
// GEG or EXT INT knobs of the signal generators and of the filters: once the
// attack is over the modulation is back to nothing, whatever the intensity.
// It is also why [Manual 5] lists "the pitch is extremely low" among the
// mistakes: GEG intensity turned up with nothing triggering the envelope.
// The second jack gives 0 to +5 V, and feeds VCA 1.
//   AUTO: "when this switch is on, and a multiple trigger (short switch-type
// trigger) is used, the GEG will automatically follow the delay, attack, and
// release settings" [Manual33 1-10]: the cycle runs to its end whatever the
// length of the trigger.
//   KBD TRIG SELECT [Sch p16, KLM-76, X-1204; Manual 1-13]: OFF, 1 to 5. Every
// key held adds a current to one line and a comparator against a ladder says
// when the number chosen is reached.
inline float gegSeconds(float knob) {
	return 0.001f * std::pow(10.f, 4.f * clampf(knob, 0.f, 1.f));
}

struct Geg {
	enum Stage { IDLE, DELAY, ATTACK, TOP, RELEASE };
	int stage = IDLE;
	float level = 0.f, wait = 0.f;
	bool gate = false;
	float sampleRate = 48000.f;

	void reset() {
		stage = IDLE;
		level = wait = 0.f;
		gate = false;
	}
	/** 0..1. */
	float step(bool trigger, bool automatic, float delay, float attack, float release) {
		if (trigger && !gate) {
			stage = DELAY;
			wait = gegSeconds(delay) <= 0.0011f ? 0.f : gegSeconds(delay);
		}
		gate = trigger;
		float dt = 1.f / sampleRate;
		switch (stage) {
			case DELAY:
				// The level left by the last cycle goes on falling meanwhile.
				level = std::max(0.f, level - dt / gegSeconds(release));
				wait -= dt;
				if (!trigger && !automatic)
					stage = RELEASE;
				else if (wait <= 0.f)
					stage = ATTACK;
				break;
			case ATTACK:
				level += dt / gegSeconds(attack);
				if (level >= 1.f) {
					level = 1.f;
					stage = automatic ? RELEASE : TOP;
				}
				if (!trigger && !automatic)
					stage = RELEASE;
				break;
			case TOP:
				if (!trigger)
					stage = RELEASE;
				break;
			case RELEASE:
				level -= dt / gegSeconds(release);
				if (level <= 0.f) {
					level = 0.f;
					stage = IDLE;
				}
				break;
			default:
				break;
		}
		return level;
	}
};

// --- VOLTAGE PROCESSORS [Sch p19, KLM-76, X-1222] ---------------------------------------------------
// An inverter and a summing amplifier around two pots: "when an external
// input voltage is applied to the VP, the VP output voltage will change
// linearly from the setting of Limiter B to the setting of Limiter A"
// [Manual 1-14, fig. 27], for an input from -5 to +5 V. Without a plug the
// input rests on a divider from the negative supply, -4.97 V: the output is
// the setting of B, "coarse adjustments of VP output voltage may be made with
// Limiter B, while fine adjustments may be made with Limiter A". The knobs
// are marked in volts, -5 to +5.
static constexpr float kVpRest = -4.97f;

inline float voltageProcessor(float in, float a, float b) {
	float t = clampf((in + 5.f) / 10.f, 0.f, 1.f);
	return b + (a - b) * t;
}

}  // namespace ps3100
