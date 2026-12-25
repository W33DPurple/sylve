// Virus B: the envelopes and the LFOs. Free of <rack.hpp>.
#pragma once
#include "Common.hpp"

namespace virusb {

// ---------------------------------------------------------------------------
// Envelope
// ---------------------------------------------------------------------------

/** The five knobs of an envelope, as the panel gives them. */
struct EnvKnobs {
	float attack = 0.f;     // 0..127
	float decay = 64.f;     // 0..127
	float sustain = 127.f;  // 0..127
	float time = 0.f;       // -64 (fall) .. 0 (infinite) .. +63 (rise)
	float release = 10.f;   // 0..127
};

/** What they come to at a sample rate: computed when a knob moves, shared by
all the voices. */
struct EnvRates {
	float attack = 1.f;     // level per sample
	float decay = 1.f;      // coefficient of the falling exponential
	float sustain = 1.f;    // level, 0..1
	float time = 0.f;       // coefficient of the sustain slope
	int direction = 0;      // of that slope: -1 falls, 0 holds, +1 rises
	float release = 1.f;

	EnvKnobs knobs;
	float sampleTime = -1.f;

	/** The coefficient that takes a falling segment to its end in `seconds`
	(see kFallOvershoot). */
	static float fall(float seconds, float dt) {
		float tau = std::max(seconds, kFallFloor) / std::log((1.f + kFallOvershoot) / kFallOvershoot);
		return 1.f - std::exp(-dt / tau);
	}

	void set(const EnvKnobs& k, float dt) {
		if (dt == sampleTime && k.attack == knobs.attack && k.decay == knobs.decay && k.sustain == knobs.sustain
			&& k.time == knobs.time && k.release == knobs.release)
			return;
		knobs = k;
		sampleTime = dt;
		attack = dt / std::max(envSeconds(k.attack), kAttackFloor);
		decay = fall(envSeconds(k.decay), dt);
		sustain = clampf(k.sustain / 127.f, 0.f, 1.f);
		release = fall(envSeconds(k.release), dt);
		// TIME: at the centre "the SUSTAIN level remains constant through to
		// the end of the note"; to the left "the level drops off at an
		// increasing rate towards the minimum level", to the right it "rises
		// at an increasing rate to maximum" [Manual p.118]. The further from
		// the centre, the faster: the same law as DECAY, read backwards
		// (est.).
		float t = clampf(k.time, -64.f, 63.f);
		direction = t < -0.5f ? -1 : (t > 0.5f ? 1 : 0);
		time = fall(envSeconds(127.f * (1.f - std::fabs(t) / 64.f)), dt);
	}
};

/** ATTACK, DECAY, SUSTAIN, TIME, RELEASE [Manual p.116-118, p.122]. "Attack
in the Virus is linear, all other segments (Decay, SustainTime, Release) are
slightly concave" [Scarr, glossary]. A new note starts the attack from the
level the envelope is at (est.). */
struct Envelope {
	enum Stage { OFF, ATTACK, DECAY, SUSTAIN, RELEASE };
	int stage = OFF;
	float level = 0.f;
	float from = 0.f;  // the level the current segment started at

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

	/** One step of a segment that goes from `from` to `end`, aiming beyond. */
	bool approach(float end, float coef) {
		float target = end + kFallOvershoot * (end - from);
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
				level += r.attack;
				if (level >= 1.f) {
					level = 1.f;
					stage = DECAY;
					from = 1.f;
				}
				break;
			case DECAY:
				if (approach(r.sustain, r.decay)) {
					stage = SUSTAIN;
					from = level;
				}
				break;
			case SUSTAIN:
				if (r.direction < 0)
					approach(0.f, r.time);
				else if (r.direction > 0)
					approach(1.f, r.time);
				else
					level = from = r.sustain;
				break;
			case RELEASE:
				if (approach(0.f, r.release))
					stage = OFF;
				break;
			default:
				level = 0.f;
				break;
		}
		return level;
	}
};

// ---------------------------------------------------------------------------
// LFO
// ---------------------------------------------------------------------------

// The shapes of LFO 1 and 2, in the order of the parameter [Manual p.95,
// p.261]. The panel has four LEDs for the first four and one for WAVE, which
// opens the list of the others: of the 64 found there the stepped and the
// smooth random are here, the 62 cyclic ones (made from the oscillator waves
// of the ROM) are not.
enum LfoShape { LFO_SINE, LFO_TRIANGLE, LFO_SAW, LFO_PULSE, LFO_SH, LFO_SG, LFO_SHAPES };

/** One LFO of one voice ("each of the voices involved is assigned a dedicated
LFO", the POLY mode [Manual p.98]). It is stepped at the control rate. */
struct Lfo {
	float phase = 0.f;
	float value = 0.f;  // -1..1, or 0..1 in ENV MODE
	float held = 0.f, next = 0.f;
	bool done = false;  // ENV MODE: the one cycle is over
	Noise random;

	/** The start of a note. TRIGGER PHASE: 0 lets the LFO run free, 1..127
	start it at 0..360 degrees of its cycle [Manual p.98]. In ENV MODE the LFO
	"cycles once only following the start of the note", and with S&H it "is
	assigned a new random value with each new note" [Manual p.96]. */
	void trigger(float trigPhase, bool envMode) {
		if (trigPhase >= 0.5f) {
			phase = frac01((trigPhase - 1.f) / 126.f);
			// (lot 0412) A cycle started again: the random shapes take their next
			// step there, as at the end of a cycle (est.). Before, notes closer than
			// one period held the S&H on one value for good (Forest Squelch at 16ths:
			// its band pass stuck where the first step threw it, 10 dB from one bar to
			// the next, a CANOPEE GEN of GOA 6 LU over the others).
			if (!envMode) {
				held = next;
				next = random.next();
			}
		}
		else if (envMode)
			phase = 0.f;
		if (envMode) {
			done = false;
			held = next;
			next = random.next();
		}
	}

	static float frac01(float x) {
		x -= std::floor(x);
		return x >= 1.f ? 0.f : x;
	}

	/** Where the waves start is not in the manual. [Scarr p.81] finds that a
	note started at phase 0 begins "at the bottom of the wave", and [Scarr p.44]
	that a sawtooth in ENV MODE with a positive amount gives "a simple linear
	drop":
	the sine and the triangle start at their lowest point, the sawtooth falls.
	The pulse starts high (est.). */
	static float wave(int shape, float p) {
		switch (shape) {
			case LFO_SINE: return -std::cos(2.f * kPi * p);
			case LFO_TRIANGLE: return 1.f - 4.f * std::fabs(p - 0.5f);
			case LFO_SAW: return 1.f - 2.f * p;
			default: return p < 0.5f ? 1.f : -1.f;
		}
	}

	/** Advances by `seconds` at `hz`. */
	void process(float hz, float seconds, int shape, bool envMode) {
		if (envMode && done) {
			// The end of the one cycle, where the unipolar wave is back at 0.
			value = shape >= LFO_SH ? 0.5f * (held + 1.f) : 0.f;
			return;
		}
		phase += hz * seconds;
		if (phase >= 1.f) {
			if (envMode) {
				phase = 0.f;
				done = true;
				value = shape >= LFO_SH ? 0.5f * (held + 1.f) : 0.f;
				return;
			}
			phase -= std::floor(phase);
			held = next;
			next = random.next();
		}
		float v;
		if (shape == LFO_SH)
			v = held;
		else if (shape == LFO_SG)
			v = held + (next - held) * phase;
		else
			v = wave(shape, phase);
		// "the response of the LFO shifts from bipolar to unipolar"
		value = envMode ? 0.5f * (v + 1.f) : v;
	}
};

}  // namespace virusb
