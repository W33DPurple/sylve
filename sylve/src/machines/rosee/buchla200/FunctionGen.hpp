// Model 281 Quad Function Generator, after its schematic (Buchla & Associates,
// drawing B2810 "model 281A", revised 10/15/78, from Magnus Danielson's
// archive: ref/Buchla_2810_1_200.jpg; Dave Brown's corrected copy is
// ref/281_final_mods.pdf) and Dave Brown's measurements (modularsynthesis.com,
// ref/ms_buchla281_281_qfg.txt, ref/ms281_*.jpg). Component numbers are those
// of the top section of the drawing; the three others are the same.
//
// One generator:
//   - C1 .18 uF sits around IC1 (pins 5-7): an integrator. IC4 (CA3080) feeds
//     it a current that is either +Iabc or -Iabc, since IC1 (pins 1-3, gain
//     R23 470k / R24 10k) drives it hard one way or the other. The output is
//     therefore made of STRAIGHT ramps, up to 10 V and back to 0 V, with
//     sharp corners (the scope shots agree).
//   - Iabc comes from Q1 (AD821, a matched pair fed through R12 4.7k): one
//     side gets a fixed voltage (R13, trimmer R14), the other the voltage of
//     the attack or of the decay control, chosen by IC2 (CD4016) according to
//     the direction. A pair shares its current as 1 / (1 + exp(v / VT)), so
//     the time of a ramp is
//         T = Tmin (1 + exp((Vc - V0) / E))
//     Vc: the pot (R106 10k from +15 V to 0, R108 47k from +15 V to its
//       wiper) plus the control voltage, each through 49.9k (R107, R109) into
//       R9 1k: divided by 51.9;
//     E = 26 mV x 51.9 = 1.34 V: the time doubles every 0.93 V;
//     V0: the trimmer, set so that the knob at maximum gives 10 s (Dave
//       Brown's calibration, and the "10" of the panel);
//     Tmin = 1 ms, the ".001" of the panel (est.: C1 x 10 V / Tmin = 1.8 mA,
//       the most a CA3080 can take; with these numbers the knob at minimum
//       gives 1.14 ms. One rebuilt unit did not go beyond 160 Hz, 3 ms a
//       ramp).
//   - a comparator (IC1 pins 8-10) ends the attack at 10 V; at the end of the
//     decay C2 .05 uF and Q3 send a pulse (measured: 15 V, 150 us).
//
// The mode switch chooses what starts the attack:
//   cycle: its own end-of-decay pulse (it loops), and the pulse input;
//   transient: the rise of the pulse input; the length of the pulse is ignored;
//   sustained: the same, and the output stays at 10 V while the input is high.
//
// Quadrature (one switch for A-B, one for C-D), from the 1981 user guide and
// the scope shots: when the first reaches its peak the second is triggered,
// whatever its mode; the first waits at the top until the second arrives;
// the second waits at the top while the first comes down. Two trapezoids a
// quarter of a turn apart.
//
// The two mixers at the bottom: an analog "or" (the larger of the two) of A
// and of B through its attenuator, and the same for C and D
// (ref/ms281_281_quadrature-sum.jpg: the mix stays on the attenuated B while
// A is under it).
#pragma once
#include "Common.hpp"

namespace b281 {

using b200::clampf;
using b200::sanitize;

enum Mode { MODE_CYCLE, MODE_TRANSIENT, MODE_SUSTAINED };
enum Stage { IDLE, ATTACK, HOLD, DECAY };

static constexpr float kPeak = 10.f;
static constexpr float kTmin = 1e-3f;
/** Volts at the control for a time e times longer: 25.85 mV x 49.9k over
(1k // 49.9k // 49.9k). */
static constexpr float kEfold = 1.3416f;
/** Calibration: 10 s with 15 V at the wiper. */
static const float kV0 = 15.f - kEfold * std::log(10.f / kTmin - 1.f);

/** Voltage at the wiper of a time pot, 0 to 15 V: 10k between +15 V and 0,
47k from +15 V to the wiper, 49.9k from the wiper to (nearly) 0. */
inline float wiperVolts(float knob) {
	knob = clampf(knob, 0.f, 1.f);
	float up = 1.f / 47.f, down = 1.f / 49.9f;
	if (knob >= 1.f)
		return 15.f;
	if (knob <= 0.f)
		return 0.f;
	up += 1.f / (10.f * (1.f - knob));
	down += 1.f / (10.f * knob);
	return 15.f * up / (up + down);
}

/** Time of a ramp, in seconds. A higher control voltage is slower. Nothing
on the drawing stops it going on beyond 10 s; it is held under 1000 s (est.). */
inline float rampTime(float knob, float cv) {
	float x = (wiperVolts(knob) + cv - kV0) / kEfold;
	if (x > 14.f)
		return 1000.f;
	return std::min(kTmin * (1.f + std::exp(x)), 1000.f);
}

struct Generator {
	// Double: a ramp of several minutes moves by less than a float can count.
	double out = 0.0;
	Stage stage = IDLE;
	b200::PulseInput trig;
	b200::PulseOutput pulse;
	bool peaked = false;   // reached 10 V on this sample

	void reset() {
		out = 0.0;
		stage = IDLE;
		trig.high = false;
		pulse.remaining = 0.f;
		peaked = false;
	}

	/** `fire`: start (or restart) the attack. `hold`: stay at the top. */
	void step(bool fire, bool hold, bool cycle, float attack, float decay, float sampleTime) {
		peaked = false;
		if (fire && (stage == IDLE || stage == DECAY))
			stage = ATTACK;
		if (stage == IDLE && cycle)
			stage = ATTACK;
		switch (stage) {
			case ATTACK:
				out += (double) kPeak / attack * sampleTime;
				if (out >= kPeak) {
					out = kPeak;
					peaked = true;
					stage = HOLD;
				}
				break;
			case HOLD:
				if (!hold)
					stage = DECAY;
				break;
			case DECAY:
				out -= (double) kPeak / decay * sampleTime;
				if (out <= 0.f) {
					out = 0.0;
					stage = IDLE;
					pulse.fire();
				}
				break;
			default:
				break;
		}
	}
};

struct Params {
	float attack[4] = {0.5f, 0.5f, 0.5f, 0.5f};   // 0..1
	float decay[4] = {0.5f, 0.5f, 0.5f, 0.5f};
	int mode[4] = {MODE_CYCLE, MODE_CYCLE, MODE_CYCLE, MODE_CYCLE};
	bool quadrature[2] = {false, false};          // A-B, C-D
	float mix[2] = {1.f, 1.f};                    // level of B, of D
};

struct Inputs {
	float trig[4] = {};
	float attackCv[4] = {};
	float decayCv[4] = {};
};

struct Outputs {
	float out[4] = {};
	float pulse[4] = {};
	float mix[2] = {};
	bool rising[4] = {};   // attack or top: the red lamp
};

/** The time of a ramp, worked out again only when its knob or its control
voltage moves. */
struct RampTime {
	float knob = -1.f, cv = 0.f, seconds = 1.f;

	float get(float newKnob, float newCv) {
		if (newKnob != knob || newCv != cv) {
			knob = newKnob;
			cv = newCv;
			seconds = rampTime(knob, cv);
		}
		return seconds;
	}
};

struct Engine {
	float sampleTime = 1.f / 48000.f;
	Generator gen[4];
	RampTime times[4][2];

	void setSampleRate(float sr) {
		sampleTime = 1.f / clampf(sr, 8000.f, 768000.f);
	}

	void reset() {
		for (Generator& g : gen)
			g.reset();
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		for (int pair = 0; pair < 2; pair++) {
			Generator& first = gen[2 * pair];
			Generator& second = gen[2 * pair + 1];
			bool quad = p.quadrature[pair];
			// The first is stepped before the second: on the sample where it
			// peaks, the second sees it and starts.
			for (int k = 0; k < 2; k++) {
				int i = 2 * pair + k;
				Generator& g = gen[i];
				bool fire = g.trig.process(sanitize(in.trig[i]));
				bool hold = p.mode[i] == MODE_SUSTAINED && g.trig.high;
				if (quad) {
					if (k == 0) {
						// The first waits at the top for the second to arrive.
						hold = hold || second.stage == ATTACK;
					}
					else {
						// The second is started by the peak of the first, and
						// waits while the first is at the top or coming down.
						fire = fire || first.peaked;
						hold = hold || first.stage == HOLD || first.stage == DECAY;
					}
				}
				float attack = times[i][0].get(p.attack[i], sanitize(in.attackCv[i]));
				float decay = times[i][1].get(p.decay[i], sanitize(in.decayCv[i]));
				g.step(fire, hold, p.mode[i] == MODE_CYCLE, attack, decay, sampleTime);
				out.out[i] = (float) g.out;
				out.pulse[i] = g.pulse.process(sampleTime);
				out.rising[i] = g.stage == ATTACK || g.stage == HOLD;
			}
			out.mix[pair] = std::max(out.out[2 * pair], clampf(p.mix[pair], 0.f, 1.f) * out.out[2 * pair + 1]);
		}
	}
};

}  // namespace b281
