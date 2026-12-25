// The envelope shaper of the Synthi AKS: a programmed amplifier and its
// trapezoid. Free of <rack.hpp>. See Common.hpp for the sources.
//
// [Handbook p.16]: "A programmed variable-gain amplifier for envelope
// control. Manual controls for attack, on, decay and off times, signal output
// level and control output ("trapezoid") level. There is also a recycle
// ("attack") button by the Joystick. Timing: Attack 2 ms - 1 s, On 0 - 2.5 s,
// Decay 3 ms - 15 s, Off 10 ms - 5 s + "off" position to inhibit recycling.
// Signal output 5 V p-p max. Control output +/- 3 V DC. Control: decay time
// 0.4 V/octave. Matrix: 11, 12, D, L."
// [Handbook p.22-23, Fig. II-3]: the cycle ATTACK, ON, DECAY, OFF repeats on
// its own; with OFF at its end stop it waits for the ATTACK button. The level
// of the sound is drawn in decibels, straight lines from 0 to -60 dB: the
// gain follows the trapezoid exponentially. The red lamp is lit during
// ATTACK and ON.
// [Handbook p.29]: +2 V in column L lengthens the longest decay by about 50 %,
// to 25 s. [Handbook p.33, Exp. 9(g)]: "the Trapezoid output is inverted":
// a pin from row 11 to an output channel's level (O, P) makes that channel
// quiet while the shaper's own output is loud.
//
// What is estimated: the dial laws (exponential from end to end; ON as the
// square of the dial, so that 0 is 0); 60 dB from the top of the trapezoid to
// its foot, then silence; the trapezoid goes from 0 V (OFF) to -3 V (ON) at
// its full LEVEL (the figure's +/- 2 V axis is the shape; the sign is the
// inversion above); a gate held (the keyboard's) keeps the cycle in ON, the
// release starts DECAY (the KS "stores the beginning and end of each note"
// [Handbook p.50]); the input stage clips at 2.5 V.
#pragma once
#include "Common.hpp"

namespace synthi {

static constexpr float kEnvDb = 60.f;          // (est.) [Fig. II-3]
static constexpr float kTrapezoidVolts = 3.f;  // [Handbook p.16]
static constexpr float kDecayVoltsPerOct = 0.4f;
static constexpr float kDecayMax = 25.f;       // [Handbook p.29]

inline float attackSeconds(float dial) {
	return 0.002f * std::pow(500.f, clampf(dial, 0.f, 10.f) / 10.f);
}
inline float onSeconds(float dial) {
	float x = clampf(dial, 0.f, 10.f) / 10.f;
	return 2.5f * x * x;
}
inline float decaySeconds(float dial, float cv = 0.f) {
	float t = 0.003f * std::pow(5000.f, clampf(dial, 0.f, 10.f) / 10.f);
	return std::min(kDecayMax, t * std::exp2(clampf(cv, -12.f, 12.f) / kDecayVoltsPerOct));
}
/** OFF: 10 ms to 5 s over the first 95 % of the dial; the last 5 % is the
"off" position (returns a negative time). */
inline float offSeconds(float dial) {
	if (dial >= 9.5f)
		return -1.f;
	return 0.01f * std::pow(500.f, clampf(dial, 0.f, 9.5f) / 9.5f);
}

struct EnvelopeShaper {
	enum Stage { ATTACK, ON, DECAY, OFF, IDLE };
	int stage = IDLE;
	float level = 0.f;  // the trapezoid, 0..1
	float timer = 0.f;
	bool gateWas = false;
	// The times of the dials, recomputed only when a dial moves.
	float dA = -1.f, dO = -1.f, dD = -1.f, dF = -1.f, dCv = 0.f;
	float tA = 0.002f, tO = 0.f, tD = 0.003f, tF = -1.f;

	void reset() {
		stage = IDLE;
		level = timer = 0.f;
		gateWas = false;
	}
	/** Starts the cycle from where the trapezoid is. */
	void trigger() {
		stage = ATTACK;
		timer = 0.f;
	}
	bool lamp() const {
		return stage == ATTACK || stage == ON;
	}
	/** One sample. `gate` is held while a key is; a rising gate starts the
	cycle. Returns the trapezoid 0..1. */
	float process(float attack, float on, float decay, float off, float decayCv, bool gate, float dt) {
		if (attack != dA)
			tA = attackSeconds(dA = attack);
		if (on != dO)
			tO = onSeconds(dO = on);
		if (decay != dD || decayCv != dCv) {
			dD = decay;
			dCv = decayCv;
			tD = decaySeconds(decay, decayCv);
		}
		if (off != dF)
			tF = offSeconds(dF = off);
		if (gate && !gateWas)
			trigger();
		gateWas = gate;
		switch (stage) {
			case ATTACK:
				level += dt / tA;
				if (level >= 1.f) {
					level = 1.f;
					stage = ON;
					timer = 0.f;
				}
				break;
			case ON:
				timer += dt;
				if (timer >= tO && !gate) {
					stage = DECAY;
					timer = 0.f;
				}
				break;
			case DECAY:
				level -= dt / tD;
				if (level <= 0.f) {
					level = 0.f;
					stage = OFF;
					timer = 0.f;
				}
				break;
			case OFF: {
				timer += dt;
				if (tF < 0.f)
					stage = IDLE;
				else if (timer >= tF)
					trigger();
				break;
			}
			default:
				// Waiting in the "off" position; turned back, the cycle starts.
				if (tF >= 0.f)
					trigger();
				break;
		}
		return level;
	}
	/** The gain of the amplifier for the trapezoid: exponential, 60 dB. */
	static float gainOf(float level) {
		if (level <= 0.f)
			return 0.f;
		return std::exp2((level - 1.f) * kEnvDb / 6.0206f);
	}
};

}  // namespace synthi
