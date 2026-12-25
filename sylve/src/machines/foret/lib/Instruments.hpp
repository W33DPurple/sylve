// The instrument library: what a track can play besides its own circuit.
// Free of <rack.hpp>.
//
// On the TR-1000 every track chooses its sound generator; this file is that
// choice for the replica. Everything is a circuit model or a synthesis voice:
// no samples.
//   TR-808   the ten circuits of Voices.hpp, the mid tom and the three congas
//            (the tom circuit with other capacitors), the claves (the upper
//            network of the rim shot) and the maracas
//   TR-909   the six analog circuits of Voices.hpp and the mid tom. The 909's
//            hi-hats, crash and ride are 6-bit samples in ROM, not circuits:
//            they are not here.
//   CR-78    its fourteen voices, and
//   TR-606   its seven: written again from the models of the sibling plugin
//            RHYTHMBOXES (src/dsp/Cr78.hpp, Tr606.hpp, Common.hpp of
//            2025-2026), whose component values, formulas and "est." marks are
//            carried over; what is new here is that TUNE and DECAY (and one
//            more control where the voice has something to balance) act on
//            them, which neither machine offers.
//   SYNTH    two voices that are no machine's circuit, for range: a
//            two-operator FM percussion voice and a tone-plus-noise drum
//            synthesizer.
//
// Every instrument takes the ten controls of a Controls (TUNE, DECAY, CTRL 1,
// CTRL 2 and six more, all 0..1) and names those it uses. TUNE follows 1 V/oct
// (Controls::pitch) on all of them.
//
// Sources of the figures, besides those of Voices.hpp:
//   [SN8 chart]  TR-808 Service Notes p.14, "typical and variable" chart:
//                LC 165 / 185 / 220 Hz, 180 ms; MC 250 / 280 / 310 Hz, 100 ms;
//                HC 370 / 400 / 455 Hz, 80 ms; MT 120 / 135 / 160 Hz, 130 ms;
//                LT 200 ms, HT 100 ms; CL 2500 Hz, 25 ms
//   [SN78]       Roland CR-78 Service Notes (June 1979), through RHYTHMBOXES
//   [SN6]        Roland TR-606 Service Notes, through RHYTHMBOXES
#pragma once
#include "Voices.hpp"

namespace r1000 {

static constexpr int kControls = 4 + kExtras;

/** When the engine reads a ControlCv, control by control and circuit by circuit
(bits of a mask; a set bit = read once, when the voice is struck).

TUNE is always followed: in every circuit the tuning is a resistance or a
voltage that acts for as long as the note sounds, and a pitch voltage that
arrives a sample after its trigger is not lost.
DECAY is always read at the strike: a hit keeps the length it was struck with.
The 909 bass drum and snare compute their envelopes from the time since the
trigger, so a length that moved under them would make the level jump; the
other circuits would follow without a click, but both layers of a track have
to agree, and a tail that bends because the next value came is not what one
expects of a drum.
CTRL 1 and CTRL 2 depend on what they are in the circuit: levels, balances and
filter frequencies are followed; what shapes the strike itself (the length of
a pitch envelope, the depth of a pitch drop, the spacing of the claps, the
length of the 909 snare's noise) is read at the strike. */
enum CvRead : unsigned {
	READ_DECAY = 1, READ_C1 = 2, READ_C2 = 4, READ_X = 8,  // READ_X << i: x[i]
};

/** Control number `i` of a Controls: 0 TUNE, 1 DECAY, 2 CTRL 1, 3 CTRL 2, then x[]. */
inline float& controlRef(Controls& c, int i) {
	return i == 0 ? c.tune : i == 1 ? c.decay : i == 2 ? c.c1 : i == 3 ? c.c2 : c.x[i - 4];
}

/** What DECAY does to a time constant the circuit fixes: x0.4 to x2.5, x1 at
the middle of the knob (as the 808 toms of Voices.hpp). */
inline float stretch(float decay) {
	return expo(0.4f, 2.5f, decay);
}

/** exp(-dt / tau). */
inline float fall(float dt, float tau) {
	return std::exp(-dt / tau);
}

/** pow(), exp() and tan() cost far more than the rest of a voice: a value that
depends on controls is kept until one of them (or the sample rate) changes.
With steady knobs it is computed once; under a moving voltage, every sample. */
struct Kept {
	float a = -1e30f, b = -1e30f, c = -1e30f, value = 0.f;
	template <typename F>
	float get(float x, float y, float z, F f) {
		if (x != a || y != b || z != c) {
			a = x;
			b = y;
			c = z;
			value = f();
		}
		return value;
	}
};

/** The tuning of a library voice as a ratio: `semitones` either way on the
TUNE knob, times the pitch voltage. */
struct KeptRatio {
	Kept k;
	float get(const Controls& c, float semitones) {
		return k.get(c.tune, c.pitch, semitones, [&]() { return tuneRatio(c.tune, semitones) * pitchRatio(c); });
	}
};

/** What an envelope is multiplied by at each sample for a time constant of
`tau` seconds at the middle of DECAY (stretch()). */
struct KeptFall {
	Kept k;
	float get(float decay, float tau, float sampleRate) {
		return k.get(decay, tau, sampleRate, [&]() { return fall(1.f / sampleRate, tau * stretch(decay)); });
	}
};

/** tan(pi f / fs), kept. */
struct KeptG {
	Kept k;
	float get(float hz, float sampleRate) {
		return k.get(hz, sampleRate, 0.f, [&]() { return svfG(hz, sampleRate); });
	}
};

/** sin(2 pi x) for the synthesis voices: x is reduced to -0.5..0.5 and a
polynomial does the rest (error under 1e-4 of full scale: -80 dB). */
inline float fastSin(float turns) {
	float x = turns - std::floor(turns + 0.5f);
	// Fold onto -0.25..0.25, where the series is short.
	if (x > 0.25f)
		x = 0.5f - x;
	else if (x < -0.25f)
		x = -0.5f - x;
	float u = 2.f * kPi * x, u2 = u * u;
	return u * (1.f + u2 * (-1.f / 6.f + u2 * (1.f / 120.f + u2 * (-1.f / 5040.f + u2 * (1.f / 362880.f)))));
}

/** 2^x for the pitch envelopes (error under 3e-5: a twentieth of a cent). */
inline float fastExp2(float x) {
	float whole = std::floor(x);
	float f = (x - whole) * 0.69314718f;
	float e = 1.f + f * (1.f + f * (0.5f + f * (1.f / 6.f + f * (1.f / 24.f + f * (1.f / 120.f + f * (1.f / 720.f))))));
	return std::ldexp(e, (int) whole);
}

/** tanh for the drive of the drum synthesizer (error under 1e-3). */
inline float fastTanh(float x) {
	if (x > 4.97f)
		return 1.f;
	if (x < -4.97f)
		return -1.f;
	float x2 = x * x;
	return x * (135135.f + x2 * (17325.f + x2 * (378.f + x2))) / (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
}

// ---------------------------------------------------------------------------
// TR-808, what Voices.hpp does not have
// ---------------------------------------------------------------------------

/** Claves [SN8 p.9 and p.6, chart].
The upper network of the rim shot (IC20) without C118: R308 820k, R312 1k,
C119 = C117 2.2 nF: f0 = 1/(2 pi sqrt(820k x 1k) x 2.2n) = 2526 Hz (chart:
2500). "Being wired for high Q" [SN8 p.6]: R313 closes a second feedback path
whose value was not read on the scan; the Q is set from the chart's 25 ms,
taken as 2.3 time constants as elsewhere: tau = 10.9 ms, Q = pi f0 tau = 86
(est.). */
struct Claves808 {
	Pulse pulse;
	BridgedT res;
	StruckPitch struck;
	KeptRatio ratio;
	Kept length;

	void trigger(float velocity) {
		struck.strike();
		pulse.fire(velocity);
	}
	float step(const Controls& c, float sampleRate) {
		float p = pulse.step(1.f / sampleRate);
		float hz = 2526.f * ratio.get(c, 6.f);
		float q = BridgedT::qFor(hz, 0.0109f * length.get(c.decay, 0.f, 0.f, [&]() { return stretch(c.decay); }));
		return res.step(p, hz, q, sampleRate, struck.drift(pitchRatio(c), p));
	}
};

/** Maracas [SN8 p.6]: "White noise is gated by Q65 and supplied to the same
buffer IC19 as for the CP sound generator through the filter Q68. Envelope for
MA sound generator is generated by Q66 and Q67."
That is all the service notes say, and this corner of the schematic was not
read: the filter is taken as a second-order high-pass at 5 kHz (Q 0.7), the
envelope as a 3 ms swell and a 11 ms fall. All four figures are est. */
struct Maracas808 {
	Noise noise;
	Svf filter;
	OnePole swell;
	float env = 0.f;
	KeptRatio ratio;
	KeptFall decay;
	KeptG g;

	void trigger(float velocity) {
		env = 0.3f + 0.7f * velocity;
	}
	float step(const Controls& c, float sampleRate) {
		env *= decay.get(c.decay, 0.011f, sampleRate);
		if (env < 1e-5f && std::fabs(swell.y) < 1e-5f)
			return 0.f;
		filter.step(noise.next(), g.get(5000.f * ratio.get(c, 6.f), sampleRate), 1.f / 0.7f);
		return filter.high * swell.lp(env, 53.f, sampleRate);
	}
};

// ---------------------------------------------------------------------------
// CR-78 (after RHYTHMBOXES/src/dsp/Cr78.hpp)
// ---------------------------------------------------------------------------

/** The one-transistor drums and the LC tanks of the CR-78: a resonator struck
through 0.027 uF and a diode, a pulse of half a period at most (est.). The
service notes give the frequency and the decay time (to a tenth: tau = t / 2.3)
the factory adjusts each voice to [SN78 leaf n14]:
    bass drum  62.5 Hz, 100 ms     rim shot  1480 Hz, 5 ms
    claves     2630 Hz, 18 ms      hi bongo   600 Hz, 40 ms
    low bongo   400 Hz, 40 ms      low conga  208 Hz, 150 ms
    snare drum  340 Hz, 60 ms */
struct Ring78 {
	float hz0 = 100.f, toTenth = 0.1f;
	Pulse pulse;
	BridgedT res;
	StruckPitch struck;
	KeptRatio ratio;
	Kept length;

	void trigger(float velocity) {
		struck.strike();
		pulse.fire(velocity, std::min(0.001f, 0.5f / hz0));
	}
	float step(const Controls& c, float sampleRate) {
		float p = pulse.step(1.f / sampleRate);
		float hz = hz0 * ratio.get(c, 6.f);
		float q = BridgedT::qFor(hz, toTenth / 2.3026f * length.get(c.decay, 0.f, 0.f, [&]() { return stretch(c.decay); }));
		return res.step(p, hz, q, sampleRate, struck.drift(pitchRatio(c), p));
	}
};

/** Snare [SN78 n12 "SD"]: the 340 Hz drum, and the noise through the VCA Q506
(C514 0.018 uF emptied by R511 1.5M: 27 ms), a low-pass at 10.5 kHz (R514 2.7k,
C516 5.6 nF) and a high-pass at 6.4 kHz (C517 250 pF, R515 100k). The drawing
of the waveform puts the snares at 0.75 of the drum: that is c1 = 0.5. */
struct Snare78 {
	Ring78 drum;
	Noise noise;
	OnePole lp, hp;
	float env = 0.f;
	KeptFall decay;

	Snare78() {
		drum.hz0 = 340.f;
		drum.toTenth = 0.060f;
	}
	void trigger(float velocity) {
		drum.trigger(velocity);
		env = std::max(env, 0.3f + 0.7f * velocity);
	}
	float step(const Controls& c, float sampleRate) {
		env *= decay.get(c.decay, 0.027f, sampleRate);
		float n = hp.hp(lp.lp(noise.next(), 10500.f, sampleRate), 6400.f, sampleRate);
		return 0.8f * drum.step(c, sampleRate) + 4.4f * c.c1 * n * env;
	}
};

/** Cymbal, hi-hat and maracas [SN78 n12]: one noise source through the tank
L3 45 mH / C521 6.8 nF, f0 = 1/(2 pi sqrt(45m x 6.8n)) = 9.1 kHz (Q 3, est.:
it depends on the coil), and one envelope each:
    hi-hat   C525 0.018 uF, R537 1.5M: 27 ms
    maracas  C527 8.2 nF, R542 1M: 8.2 ms, swelling in (3 ms, est.)
    cymbal   C519 8.2 nF with R529 470k (3.9 ms, the stroke) and C520 0.12 uF
             behind D512 for the tail: 350 ms / 2.3 = 152 ms */
struct Noise78 {
	enum Kind { HAT, CYMBAL, MARACAS };
	int kind = HAT;
	Noise noise;
	Svf tank;
	OnePole swell;
	float env = 0.f, stroke = 0.f;
	KeptRatio ratio;
	KeptFall decay, strokeFall;
	KeptG g;

	void trigger(float velocity) {
		env = std::max(env, 0.3f + 0.7f * velocity);
		stroke = env;
	}
	float step(const Controls& c, float sampleRate) {
		if (env < 1e-6f && stroke < 1e-6f && std::fabs(swell.y) < 1e-6f)
			return 0.f;
		tank.step(noise.next(), g.get(9098.f * ratio.get(c, 6.f), sampleRate), 1.f / 3.f);
		float n = tank.band;
		if (kind == CYMBAL) {
			env *= decay.get(c.decay, 0.152f, sampleRate);
			stroke *= strokeFall.get(0.5f, 0.0039f, sampleRate);
			return n * (0.7f * env + 0.5f * stroke);
		}
		if (kind == MARACAS) {
			env *= decay.get(c.decay, 0.0082f, sampleRate);
			return 2.2f * n * swell.lp(env, 53.f, sampleRate);
		}
		env *= decay.get(c.decay, 0.027f, sampleRate);
		return n * env;
	}
};

/** Cowbell [SN78 n12 "CB"]: two oscillators that never stop, 800 Hz (VR67)
and 555 Hz (VR68), into the VCA Q511 (the table's 60 ms / 2.3 = 26 ms), whose
load is L7 45 mH with C550 0.47 uF: 1.09 kHz, heavily damped (Q 1, est.). The
slight clipping of the oscillators is est. */
struct Cowbell78 {
	float phaseA = 0.f, phaseB = 0.f, env = 0.f;
	Svf tank;
	KeptRatio tuning;
	KeptFall decay;
	KeptG g;

	void trigger(float velocity) {
		env = std::max(env, 0.3f + 0.7f * velocity);
	}
	float step(const Controls& c, float sampleRate) {
		float ratio = tuning.get(c, 6.f);
		phaseA += std::min(800.f * ratio / sampleRate, 0.45f);
		phaseB += std::min(555.f * ratio / sampleRate, 0.45f);
		phaseA -= std::floor(phaseA);
		phaseB -= std::floor(phaseB);
		env *= decay.get(c.decay, 0.026f, sampleRate);
		float x = 0.f;
		if (env > 1e-5f)
			x = fastTanh(1.5f * fastSin(phaseA)) + fastTanh(1.5f * fastSin(phaseB));
		tank.step(0.5f * x * env, g.get(1094.f * ratio, sampleRate), 1.f);
		return tank.band;
	}
};

/** Tambourine [SN78 n12 "TB"]: noise through the VCA Q509 into the tank L5 /
C538 0.033 uF; L5 cannot be read: with the 45 mH of the other coils, 4.1 kHz
(est.), Q 4 (est.). Envelope: the table's 220 ms / 2.3 = 96 ms. */
struct Tambourine78 {
	Noise noise;
	Svf tank;
	float env = 0.f;
	KeptRatio ratio;
	KeptFall decay;
	KeptG g;

	void trigger(float velocity) {
		env = std::max(env, 0.3f + 0.7f * velocity);
	}
	float step(const Controls& c, float sampleRate) {
		env *= decay.get(c.decay, 0.096f, sampleRate);
		if (env < 1e-6f)
			return 0.f;
		tank.step(noise.next(), g.get(4130.f * ratio.get(c, 6.f), sampleRate), 1.f / 4.f);
		return tank.band * env;
	}
};

/** Guiro [SN78 n12 "GU"]: an astable (125 Hz, pulled down to 77 Hz while the
long scrape lasts) chops the noise that goes through the tank L4 45 mH / C532
15 nF, 6.1 kHz (Q 4, est.). The machine has a short and a long scrape (70 and
200 ms, est.): c1 goes from the one to the other, and the pull with it. C531
0.022 uF rounds the edges of the chopping (600 Hz). */
struct Guiro78 {
	Noise noise;
	Svf tank;
	OnePole edge;
	float time = 1.f, phase = 0.f, level = 0.f;
	KeptRatio ratio;
	Kept span;
	KeptG g;

	void trigger(float velocity) {
		time = 0.f;
		phase = 0.f;
		level = 0.3f + 0.7f * velocity;
	}
	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float length = span.get(c.c1, c.decay, 0.f, [&]() { return lerp(0.07f, 0.2f, c.c1) * stretch(c.decay); });
		float gate = 0.f;
		if (time < length) {
			float hz = lerp(125.f, lerp(125.f, 77.f, c.c1), time / length);
			phase += hz * dt;
			phase -= std::floor(phase);
			gate = phase < 0.5f ? level : 0.f;
			time += dt;
		}
		else if (std::fabs(edge.y) < 1e-5f) {
			return 0.f;
		}
		tank.step(noise.next(), g.get(6126.f * ratio.get(c, 6.f), sampleRate), 1.f / 4.f);
		return tank.band * edge.lp(gate, 600.f, sampleRate);
	}
};

/** Metallic beat [SN78 n12 "MB"]: three CMOS oscillators, 6170 Hz (VR64), 5620
Hz (VR65) and 4080 Hz (VR66), into the VCA Q510 whose load is L6 45 mH / C542
18 nF: 5.6 kHz (Q 4, est.). Envelope: 50 ms / 2.3 = 22 ms. */
struct MetalBeat78 {
	Square osc[3];
	Svf tank;
	float env = 0.f;
	KeptRatio tuning;
	KeptFall decay;
	KeptG g;

	void trigger(float velocity) {
		env = std::max(env, 0.3f + 0.7f * velocity);
	}
	float step(const Controls& c, float sampleRate) {
		float ratio = tuning.get(c, 6.f);
		env *= decay.get(c.decay, 0.022f, sampleRate);
		float x = osc[0].step(6170.f * ratio, sampleRate) + osc[1].step(5620.f * ratio, sampleRate) + osc[2].step(4080.f * ratio, sampleRate);
		tank.step(x * (1.f / 3.f) * env, g.get(5592.f * ratio, sampleRate), 1.f / 4.f);
		return tank.band;
	}
};

// ---------------------------------------------------------------------------
// TR-606 (after RHYTHMBOXES/src/dsp/Tr606.hpp)
// ---------------------------------------------------------------------------

/** Bass drum [SN6 p.5]: two bridged-T around IC5, struck together.
  IC5a: R59 680k, C20 = C19 0.056 uF, R58 3.3k: 60.0 Hz, Q 7.2, tau 38 ms
  IC5b: R61 560k, C24 = C23 0.015 uF, R66 12k: 129.4 Hz, Q 3.4, tau 8.4 ms
The first is the body, the second the thump of the attack; their balance is
est. (0.55 of the body at c1 = 0.5). */
struct Bd606 {
	Pulse pulse;
	BridgedT body, thump;
	StruckPitch struck;
	KeptRatio tuning;
	Kept span;

	void trigger(float velocity) {
		struck.strike();
		pulse.fire(velocity);
	}
	float step(const Controls& c, float sampleRate) {
		float p = pulse.step(1.f / sampleRate);
		float ratio = tuning.get(c, 6.f);
		float length = span.get(c.decay, 0.f, 0.f, [&]() { return stretch(c.decay); });
		float drift = struck.drift(pitchRatio(c), p);
		float a = body.step(p, 60.f * ratio, 7.2f * length, sampleRate, drift);
		float b = thump.step(p, 129.4f * ratio, 3.4f * length, sampleRate, drift);
		return a + 1.1f * c.c1 * b;
	}
};

/** The "attack" transistor of the 606 snare and toms: it shorts the larger
resistor of the leg of the bridged-T, so the note starts higher. 6 ms for a
soft hit to 14 ms with accent, then 3 ms to let go: est. */
struct AttackBend606 {
	float time = 1.f, hold = 0.f;
	void trigger(float velocity) {
		time = 0.f;
		hold = 0.006f + 0.008f * velocity;
	}
	float step(float dt) {
		if (time < 1.f)
			time += dt;
		if (time < hold)
			return 1.f;
		return time - hold < 0.04f ? std::exp(-(time - hold) / 0.003f) : 0.f;
	}
};

/** Snare [SN6 p.5]: bridged-T around IC10a, R112 820k, C33 = C32 0.027 uF,
leg R107 330 + R115 680 with Q17 shorting R115: 205 Hz at rest, 358 Hz in the
attack, tau = 820k x 27n = 22 ms. Noise into the VCA Q30 (0.47u x 42k + 0.056u
x 15k = 20.6 ms), then the Sallen-Key high-pass of Q32: 2.67 kHz, Q 0.75. The
balance of drum and snares is est. (c1 = 0.5). */
struct Sd606 {
	Pulse pulse;
	BridgedT drum;
	AttackBend606 bend;
	Svf noiseHp;
	Noise noise;
	StruckPitch struck;
	float noiseEnv = 0.f;
	KeptRatio tuning;
	Kept span;
	KeptFall decay;
	KeptG g;

	void trigger(float velocity) {
		struck.strike();
		pulse.fire(velocity);
		bend.trigger(velocity);
		noiseEnv = 0.3f + 0.7f * velocity;
	}
	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float p = pulse.step(dt);
		float length = span.get(c.decay, 0.f, 0.f, [&]() { return stretch(c.decay); });
		float hz = lerp(204.8f, 358.3f, bend.step(dt)) * tuning.get(c, 6.f);
		float y = drum.step(p, hz, BridgedT::qFor(hz, 0.0221f * length), sampleRate, struck.drift(pitchRatio(c), p));
		noiseEnv *= decay.get(c.decay, 0.0206f, sampleRate);
		noiseHp.step(noise.next() * noiseEnv, g.get(2666.f, sampleRate), 1.f / 0.75f);
		return 0.75f * y + 1.8f * c.c1 * noiseHp.high;
	}
};

/** Low and high tom [SN6 p.5]:
  low:  R324 + R325 2M, C304 = C305 0.027 uF, leg 180 + 820: 132 Hz, tau 54 ms,
        attack x2.36
  high: R335 + R336 2M, C310 = C311 0.018 uF, leg 100 + 820: 206 Hz, tau 36 ms,
        attack x3.03
Half of the jump is kept (est.). Noise: the Sallen-Key low-pass of Q309, 273
Hz, Q 0.74, into the VCA Q310 (C313 0.068 uF, R338 1M: 68 ms); its level is
est. (c1 = 0.5). */
struct Tom606 {
	float hz0 = 131.8f, tau = 0.054f, jump = 2.36f;
	Pulse pulse;
	BridgedT body;
	AttackBend606 bend;
	Svf noiseLp;
	Noise noise;
	StruckPitch struck;
	float noiseEnv = 0.f;
	KeptRatio tuning;
	Kept span;
	KeptFall decay;
	KeptG g;

	void trigger(float velocity) {
		struck.strike();
		pulse.fire(velocity);
		bend.trigger(velocity);
		noiseEnv = std::max(noiseEnv, 0.3f + 0.7f * velocity);
	}
	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float p = pulse.step(dt);
		float length = span.get(c.decay, 0.f, 0.f, [&]() { return stretch(c.decay); });
		float hz = hz0 * (1.f + 0.5f * (jump - 1.f) * bend.step(dt)) * tuning.get(c, 6.f);
		float y = body.step(p, hz, BridgedT::qFor(hz, tau * length), sampleRate, struck.drift(pitchRatio(c), p));
		noiseEnv *= decay.get(c.decay, 0.068f, sampleRate);
		noiseLp.step(noise.next(), g.get(273.f, sampleRate), 1.f / 0.74f);
		return y + 1.4f * c.c1 * noiseLp.low * noiseEnv;
	}
};

/** The six Schmitt-trigger oscillators of IC16 [SN6 p.5]: 2.05 / (R C) (est.:
the thresholds are not given) gives 414, 436, 621, 244, 305 and 363 Hz. Then
the two band-passes of IC15, to the part those of the 808: 3.45 kHz and 7.12
kHz, Q 6.05. */
struct Metal606 {
	Square osc[6];
	Svf low, high;
	KeptG gLow, gHigh;
	void step(float ratio, float sampleRate, bool both) {
		static const float hz[6] = {
			2.05f / (330e3f * 15e-9f), 2.05f / (470e3f * 10e-9f), 2.05f / (330e3f * 10e-9f),
			2.05f / (560e3f * 15e-9f), 2.05f / (560e3f * 12e-9f), 2.05f / (470e3f * 12e-9f),
		};
		float sum = 0.f;
		for (int i = 0; i < 6; i++)
			sum += osc[i].step(hz[i] * ratio, sampleRate);
		sum *= 1.f / 6.f;
		if (both)
			low.step(sum, gLow.get(3454.f, sampleRate), 1.f / 6.05f);
		high.step(sum, gHigh.get(7117.f, sampleRate), 1.f / 6.05f);
	}
};

/** A "swing" VCA transistor of the 606: it lets go at two diode drops, 1.2 V
of the 14 V or so it starts with (est.). */
inline float swingGain606(float env) {
	return std::max(0.f, env - 0.085f) * (1.f / 0.915f);
}

/** Cymbal [SN6 p.5]. Low band: 3.45 kHz into the VCA Q39, the high-pass of
Q40 (2.18 kHz, Q 0.75) and a low-pass at 3.2 kHz; its envelope is the slow one
(about 1.3 s, est.), its attack rounded by R185 33k into C61 2.2 uF (73 ms).
High band: 7.12 kHz into the VCA Q38, then the high-pass of IC12b (8.5 kHz, Q
1); its envelope is the strike: C47 1 uF shares its charge with C48 2.2 uF
through R165 68k, then both empty through 55k (176 ms), with a part of the slow
envelope. The balance of the two bands (c1) and that part are est. */
struct Cymbal606 {
	Metal606 metal;
	Svf lowHp, highHp;
	OnePole lowLp, swell;
	float slow = 0.f, v47 = 0.f, v48 = 0.f;
	KeptRatio tuning;
	Kept span;
	KeptFall decay;
	KeptG gLow, gHigh;

	void trigger(float velocity) {
		slow = v47 = 0.3f + 0.7f * velocity;
	}
	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float length = span.get(c.decay, 0.f, 0.f, [&]() { return stretch(c.decay); });
		metal.step(tuning.get(c, 7.f), sampleRate, true);
		slow *= decay.get(c.decay, 1.3f, sampleRate);
		float share = (v47 - v48) / 68e3f;
		v47 -= dt * (share + v47 / (55e3f * length)) / 1e-6f;
		v48 += dt * (share - v48 / (55e3f * length)) / 2.2e-6f;
		float body = swingGain606(swell.lp(slow, 1.f / (2.f * kPi * 0.073f), sampleRate));
		float strike = swingGain606(v47 + 0.3f * slow);
		lowHp.step(metal.low.band * body, gLow.get(2181.f, sampleRate), 1.f / 0.75f);
		float low = lowLp.lp(lowHp.high, 3200.f, sampleRate);
		highHp.step(metal.high.band * strike, gHigh.get(8495.f, sampleRate), 1.f);
		return 2.6f * (1.f - c.c1) * low + 4.4f * c.c1 * highHp.high;
	}
};

/** Open and closed hi-hat [SN6 p.5]: the 7.12 kHz band into the VCA Q37, then
the high-pass of IC12a (8.5 kHz, Q 1).
Closed: C42 0.47 uF emptied through R134 33k: 15.5 ms.
Open: C45 1 uF emptied by R167 1M and the base of Q36 (about 0.77 s, est.); on
the machine the tempo clock and the closed hat then empty it through R137 100k
(100 ms). Here there is no clock in the voice: DECAY sets how long the open
hat rings (0.1 s to 0.77 s), and the closed hat of the track before it damps
it in 100 ms, as on the machine. */
struct Hat606 {
	bool open = false;
	Metal606 metal;
	Svf hp;
	float env = 0.f;
	bool shut = false;
	KeptRatio tuning;
	Kept decay;
	KeptG g;

	void trigger(float velocity) {
		env = 0.3f + 0.7f * velocity;
		shut = false;
	}
	void choke() {
		shut = true;
	}
	float step(const Controls& c, float sampleRate) {
		env *= decay.get(c.decay, sampleRate, shut ? 1.f : 0.f, [&]() {
			float tau = open ? (shut ? 0.1f : expo(0.1f, 0.77f, c.decay)) : 0.0155f * stretch(c.decay);
			return fall(1.f / sampleRate, tau);
		});
		metal.step(tuning.get(c, 7.f), sampleRate, false);
		hp.step(metal.high.band * swingGain606(env), g.get(8495.f, sampleRate), 1.f);
		return 3.f * hp.high;
	}
};

// ---------------------------------------------------------------------------
// Synthesis: no machine's circuit
// ---------------------------------------------------------------------------

/** Two-operator FM percussion: a sine carrier whose phase is moved by a sine
modulator.
  TUNE      carrier, 27.5 Hz to 880 Hz over the knob (five octaves)
  DECAY     amplitude, 20 ms to 4 s (time constant)
  c1        INDEX: depth of the modulation, up to 10 radians (squared law)
  c2        RATIO: modulator / carrier, 0.25 to 8
  x[0]      P.DEPTH: the pitch envelope, up to four octaves above the note
  x[1]      P.TIME: its time constant, 3 ms to 500 ms
  x[2]      FEEDBACK: the modulator on its own phase, up to 1.5 radians
  x[3]      I.DECAY: time constant of the index, 5 ms to 2 s (a short one is a
            click of harmonics on a pure tail)
The trigger starts both phases at zero, as the 909's VCOs. */
struct FmDrum {
	float phaseC = 0.f, phaseM = 0.f, back = 0.f;
	float amp = 0.f, indexEnv = 0.f, pitchEnv = 0.f, level = 0.f;
	Kept base, ratio, ampFall, pitchFall, indexFall;

	void trigger(float velocity) {
		phaseC = phaseM = back = 0.f;
		amp = indexEnv = pitchEnv = 1.f;
		level = 0.3f + 0.7f * velocity;
	}
	float step(const Controls& c, float sampleRate) {
		if (amp < 1e-5f)
			return 0.f;
		float dt = 1.f / sampleRate;
		float hz = base.get(c.tune, c.pitch, 0.f, [&]() { return 27.5f * std::exp2(5.f * c.tune) * pitchRatio(c); });
		if (pitchEnv > 1e-4f && c.x[0] > 0.f)
			hz *= fastExp2(4.f * c.x[0] * pitchEnv);
		float r = ratio.get(c.c2, 0.f, 0.f, [&]() { return expo(0.25f, 8.f, c.c2); });
		amp *= ampFall.get(c.decay, sampleRate, 0.f, [&]() { return fall(dt, expo(0.02f, 4.f, c.decay)); });
		pitchEnv *= pitchFall.get(c.x[1], sampleRate, 0.f, [&]() { return fall(dt, expo(0.003f, 0.5f, c.x[1])); });
		indexEnv *= indexFall.get(c.x[3], sampleRate, 0.f, [&]() { return fall(dt, expo(0.005f, 2.f, c.x[3])); });
		phaseM += std::min(hz * r * dt, 0.45f);
		phaseM -= std::floor(phaseM);
		float m = fastSin(phaseM + (1.5f / (2.f * kPi)) * c.x[2] * back);
		back = 0.5f * (back + m);
		phaseC += std::min(hz * dt, 0.45f);
		phaseC -= std::floor(phaseC);
		float y = fastSin(phaseC + (10.f / (2.f * kPi)) * c.c1 * c.c1 * indexEnv * m);
		return level * amp * y;
	}
};

/** Tone-plus-noise drum synthesizer: the deep voice of a modular drum module.
  TUNE      oscillator (a sine), 20 Hz to 640 Hz over the knob
  DECAY     of the tone, 20 ms to 4 s
  c1        BEND: the pitch envelope, up to four octaves above the note
  c2        NOISE: level of the noise
  x[0]      B.TIME: time constant of the bend, 3 ms to 500 ms
  x[1]      DRIVE: the sine into a soft clipper, up to x21, level kept
  x[2]      TONE: low-pass on the driven tone, 150 Hz to 20 kHz
  x[3]      N.COLOR: the noise from dark (low-passed at 300 Hz) to bright
            (high-passed at 8 kHz)
  x[4]      N.DECAY: of the noise, 5 ms to 2 s
  x[5]      SNAP: a 0.5 ms click at the strike
The sum goes through a soft clipper. */
struct DrumSynth {
	float phase = 0.f, amp = 0.f, bend = 0.f, noiseEnv = 0.f, level = 0.f, time = 1.f;
	Noise noise;
	Svf tone, colour;
	OnePole snap;
	Kept base, ampFall, bendFall, noiseFall, gain, toneG, colourG;

	void trigger(float velocity) {
		phase = 0.f;
		amp = bend = noiseEnv = 1.f;
		level = 0.3f + 0.7f * velocity;
		time = 0.f;
	}
	float step(const Controls& c, float sampleRate) {
		if (amp < 1e-5f && noiseEnv < 1e-5f && time > 0.05f)
			return 0.f;
		float dt = 1.f / sampleRate;
		float hz = base.get(c.tune, c.pitch, 0.f, [&]() { return 20.f * std::exp2(5.f * c.tune) * pitchRatio(c); });
		if (bend > 1e-4f && c.c1 > 0.f)
			hz *= fastExp2(4.f * c.c1 * bend);
		amp *= ampFall.get(c.decay, sampleRate, 0.f, [&]() { return fall(dt, expo(0.02f, 4.f, c.decay)); });
		bend *= bendFall.get(c.x[0], sampleRate, 0.f, [&]() { return fall(dt, expo(0.003f, 0.5f, c.x[0])); });
		noiseEnv *= noiseFall.get(c.x[4], sampleRate, 0.f, [&]() { return fall(dt, expo(0.005f, 2.f, c.x[4])); });
		phase += std::min(hz * dt, 0.45f);
		phase -= std::floor(phase);
		float drive = 1.f + 20.f * c.x[1] * c.x[1];
		float norm = gain.get(c.x[1], 0.f, 0.f, [&]() { return 1.f / std::tanh(drive); });
		float x = fastTanh(drive * fastSin(phase)) * norm;
		tone.step(x * amp, toneG.get(c.x[2], sampleRate, 0.f, [&]() { return svfG(expo(150.f, 20000.f, c.x[2]), sampleRate); }), 1.4f);
		float y = tone.low;
		if (c.c2 > 0.f && noiseEnv >= 1e-5f) {
			colour.step(noise.next(), colourG.get(c.x[3], sampleRate, 0.f, [&]() { return svfG(expo(300.f, 8000.f, c.x[3]), sampleRate); }), 1.4f);
			y += 0.8f * c.c2 * lerp(colour.low, colour.high, c.x[3]) * noiseEnv;
		}
		if (time < 0.05f) {
			y += 1.2f * c.x[5] * snap.lp(time < 0.0005f ? 1.f : 0.f, 6000.f, sampleRate);
			time += dt;
		}
		// Tone, noise and click together go through a soft clipper, as the
		// output stage of such a module would: the sum cannot run away.
		return level * 1.25f * fastTanh(0.8f * y);
	}
};

// ---------------------------------------------------------------------------
// The library
// ---------------------------------------------------------------------------

enum Instrument {
	INST_TRACK,  // the track's own circuits, as before the library existed
	I808_BD, I808_SD, I808_LT, I808_MT, I808_HT, I808_LC, I808_MC, I808_HC, I808_RS, I808_CL,
	I808_CP, I808_MA, I808_CB, I808_CY, I808_OH, I808_CH,
	I909_BD, I909_SD, I909_LT, I909_MT, I909_HT, I909_RS, I909_CP,
	I78_BD, I78_SD, I78_RS, I78_HB, I78_LB, I78_LC, I78_CL, I78_CB, I78_MA, I78_TB, I78_GU, I78_MB, I78_CY, I78_HH,
	I606_BD, I606_SD, I606_LT, I606_HT, I606_CY, I606_OH, I606_CH,
	ISYN_FM, ISYN_DRUM,
	kInstruments
};
// The numbers above are saved in patches: new instruments go at the end.

struct InstrumentInfo {
	const char* name;
	const char* family;
	// Names of TUNE, DECAY, CTRL 1, CTRL 2 and the six further controls; ""
	// where the instrument has no such control.
	const char* label[kControls];
	float init[kControls];
	// Which controls are read at the strike when a voltage moves them (CvRead).
	unsigned read;
	// Gain that brings the voice to the level of the others.
	float trim;
};

inline const InstrumentInfo& instrumentInfo(int instrument) {
#define R1000_HALF 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f
	static const InstrumentInfo table[kInstruments] = {
		{"TRACK CIRCUIT", "TR-1000", {"TUNE", "DECAY", "CTRL 1", "CTRL 2", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 1.f},
		{"808 BASS DRUM", "TR-808", {"TUNE", "DECAY", "TONE", "ATTACK", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.60f},
		{"808 SNARE", "TR-808", {"TUNE", "DECAY", "TONE", "SNAPPY", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 1.07f},
		{"808 LOW TOM", "TR-808", {"TUNE", "DECAY", "COLOR", "BEND", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C2, 0.88f},
		{"808 MID TOM", "TR-808", {"TUNE", "DECAY", "COLOR", "BEND", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C2, 1.00f},
		{"808 HI TOM", "TR-808", {"TUNE", "DECAY", "COLOR", "BEND", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C2, 0.91f},
		{"808 LOW CONGA", "TR-808", {"TUNE", "DECAY", "NOISE", "BEND", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.f, 0.5f, R1000_HALF}, READ_DECAY | READ_C2, 1.24f},
		{"808 MID CONGA", "TR-808", {"TUNE", "DECAY", "NOISE", "BEND", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.f, 0.5f, R1000_HALF}, READ_DECAY | READ_C2, 1.05f},
		{"808 HI CONGA", "TR-808", {"TUNE", "DECAY", "NOISE", "BEND", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.f, 0.5f, R1000_HALF}, READ_DECAY | READ_C2, 0.95f},
		{"808 RIM SHOT", "TR-808", {"TUNE", "DECAY", "TONE", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.83f},
		{"808 CLAVES", "TR-808", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.77f},
		{"808 HAND CLAP", "TR-808", {"TUNE", "DECAY", "SIZE", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C1, 0.98f},
		{"808 MARACAS", "TR-808", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 1.f},
		{"808 COWBELL", "TR-808", {"TUNE", "DECAY", "DETUNE", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.76f},
		{"808 CYMBAL", "TR-808", {"TUNE", "DECAY", "TONE", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.67f},
		{"808 OPEN HAT", "TR-808", {"TUNE", "DECAY", "TONE", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.20f},
		{"808 CLOSED HAT", "TR-808", {"TUNE", "DECAY", "TONE", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.52f},
		{"909 BASS DRUM", "TR-909", {"TUNE", "DECAY", "P.TIME", "ATTACK", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C1, 1.02f},
		{"909 SNARE", "TR-909", {"TUNE", "DECAY", "TONE", "SNAPPY", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C1, 0.55f},
		{"909 LOW TOM", "TR-909", {"TUNE", "DECAY", "COLOR", "BEND", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C2, 0.95f},
		{"909 MID TOM", "TR-909", {"TUNE", "DECAY", "COLOR", "BEND", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C2, 0.90f},
		{"909 HI TOM", "TR-909", {"TUNE", "DECAY", "COLOR", "BEND", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C2, 0.85f},
		{"909 RIM SHOT", "TR-909", {"TUNE", "DECAY", "TONE", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.52f},
		{"909 HAND CLAP", "TR-909", {"TUNE", "DECAY", "SIZE", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY | READ_C1, 2.28f},
		{"78 BASS DRUM", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 1.f},
		{"78 SNARE", "CR-78", {"TUNE", "DECAY", "SNAPPY", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.82f},
		{"78 RIM SHOT", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.79f},
		{"78 HI BONGO", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.84f},
		{"78 LOW BONGO", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.90f},
		{"78 LOW CONGA", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 1.f},
		{"78 CLAVES", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.76f},
		{"78 COWBELL", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 1.26f},
		{"78 MARACAS", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.34f},
		{"78 TAMBOURINE", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.46f},
		{"78 GUIRO", "CR-78", {"TUNE", "DECAY", "LENGTH", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.f, 0.5f, R1000_HALF}, READ_DECAY | READ_C1, 0.37f},
		{"78 METAL BEAT", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.26f},
		{"78 CYMBAL", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.45f},
		{"78 HI-HAT", "CR-78", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.41f},
		{"606 BASS DRUM", "TR-606", {"TUNE", "DECAY", "ATTACK", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.91f},
		{"606 SNARE", "TR-606", {"TUNE", "DECAY", "SNAPPY", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.60f},
		{"606 LOW TOM", "TR-606", {"TUNE", "DECAY", "COLOR", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 1.f},
		{"606 HI TOM", "TR-606", {"TUNE", "DECAY", "COLOR", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 1.f},
		{"606 CYMBAL", "TR-606", {"TUNE", "DECAY", "TONE", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.61f},
		{"606 OPEN HAT", "TR-606", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.51f},
		{"606 CLOSED HAT", "TR-606", {"TUNE", "DECAY", "", "", "", "", "", "", "", ""}, {0.5f, 0.5f, 0.5f, 0.5f, R1000_HALF}, READ_DECAY, 0.46f},
		{"FM DRUM", "SYNTH", {"TUNE", "DECAY", "INDEX", "RATIO", "P.DEPTH", "P.TIME", "FEEDBACK", "I.DECAY", "", ""}, {0.2f, 0.45f, 0.4f, 0.55f, 0.35f, 0.3f, 0.f, 0.3f, 0.5f, 0.5f}, READ_DECAY, 0.85f},
		{"DRUM SYNTH", "SYNTH", {"TUNE", "DECAY", "BEND", "NOISE", "B.TIME", "DRIVE", "TONE", "N.COLOR", "N.DECAY", "SNAP"}, {0.28f, 0.45f, 0.4f, 0.f, 0.3f, 0.2f, 0.8f, 0.6f, 0.35f, 0.3f}, READ_DECAY, 0.80f},
	};
#undef R1000_HALF
	return table[instrument >= 0 && instrument < kInstruments ? instrument : 0];
}

inline const char* instrumentName(int instrument) {
	return instrumentInfo(instrument).name;
}

/** How many of the ten controls the instrument uses. */
inline int instrumentControls(int instrument) {
	const InstrumentInfo& info = instrumentInfo(instrument);
	int n = 0;
	for (int i = 0; i < kControls; i++)
		n += info.label[i][0] != 0;
	return n;
}

/** One voice of the library: any instrument, one at a time. Changing the
instrument while the last one still sounds fades it out in 3 ms first, and the
strike that asked for the change waits for the end of that fade: no click.
Nothing is allocated: every circuit has its place in the struct. */
struct LibVoice {
	int kind = INST_TRACK;   // the instrument loaded (INST_TRACK: none)
	int next = INST_TRACK;
	float pending = 0.f;     // velocity of the strike waiting for the fade
	float fade = 1.f, recent = 0.f, trim = 1.f;
	bool fading = false;
	Controls last;

	Bd808 bd808;
	Sd808 sd808;
	Tom808 tom808;
	Rim808 rim808;
	Claves808 claves808;
	Clap clap;
	Maracas808 maracas808;
	Cowbell808 cowbell808;
	Cymbal808 cymbal808;
	Hat808 hat808;
	Bd909 bd909;
	Sd909 sd909;
	Tom909 tom909;
	Rim909 rim909;
	Ring78 ring78;
	Snare78 snare78;
	Noise78 noise78;
	Cowbell78 cowbell78;
	Tambourine78 tambourine78;
	Guiro78 guiro78;
	MetalBeat78 metal78;
	Bd606 bd606;
	Sd606 sd606;
	Tom606 tom606;
	Cymbal606 cymbal606;
	Hat606 hat606;
	FmDrum fm;
	DrumSynth synth;
	/// (2026-11-05, son) Not 0: the noise of the circuits starts from this
	/// seed at each hit (FORET gives each track and each hit its own, with
	/// Core's "Analog character"), instead of the one seed of every Noise.
	uint32_t noiseSeed = 0;

	/** The instrument is struck. */
	void strike(int instrument, float velocity) {
		if (instrument <= INST_TRACK || instrument >= kInstruments)
			return;
		if (instrument == kind && !fading) {
			// (an2212 moteurs) The 808's kick is a filter with no ceiling: a roll in step with its note piled up
			// to 30 V (137 V at DECAY 100 %). What rings counts for one hit at most (5 V).
			if (kind == I808_BD && recent > 1.f) {
				const float k = 1.f / recent;
				bd808.body.f.ic1 *= k;
				bd808.body.f.ic2 *= k;
			}
			trigger(velocity);
		}
		else if (kind == INST_TRACK || recent < 1e-3f) {
			load(instrument);
			trigger(velocity);
		}
		else {
			next = instrument;
			pending = velocity;
			fading = true;
		}
	}

	/** The closed hat of the track before chokes an open hat. */
	void choke() {
		if (kind == I808_OH)
			hat808.choke();
		else if (kind == I606_OH)
			hat606.choke();
	}

	/** One sample, trim included. `current`: the track still has this
	instrument, and `c` are its controls. Otherwise the knobs now belong to
	another instrument: the voice rings out with the controls it last had. */
	float step(const Controls& c, float sampleRate, bool current) {
		if (kind == INST_TRACK)
			return 0.f;
		if (current && !fading) {  // (mot5 son) in the fade, `c` belongs to the instrument that waits
			// (lot 0812E voix) The copy brought the track's pitchRatio() memory,
			// never filled (the voice asks `last`): exp2() at every sample under a
			// pitch voltage (Core's analog character). The one `last` filled is
			// kept when it is for the same pitch (the same value, to the bit).
			const float keptAt = last.ratioAt, keptOf = last.ratioOf;
			last = c;
			if (last.ratioAt != last.pitch && keptAt == last.pitch) {
				last.ratioAt = keptAt;
				last.ratioOf = keptOf;
			}
		}
		float y = trim * voice(last, sampleRate);
		recent = std::max(std::fabs(y), recent * (1.f - 100.f / sampleRate));
		if (fading) {
			fade -= 1.f / (0.003f * sampleRate);
			if (fade <= 0.f) {
				load(next);
				trigger(pending);
				return 0.f;
			}
			y *= fade;
		}
		return y;
	}

private:
	void load(int instrument) {
		kind = instrument;
		trim = instrumentInfo(instrument).trim;
		fade = 1.f;
		fading = false;
		recent = 0.f;
		switch (instrument) {
			case I808_BD: bd808 = Bd808(); break;
			case I808_SD: sd808 = Sd808(); break;
			case I808_LT:
				tom808 = Tom808();
				break;
			case I808_MT:
				// R2 = 1.5k to 1k with C89 + C90 35.2 nF and C91 + C92 39 nF
				// gives 123 to 150 Hz; the chart's 120 to 160 Hz is used, as
				// for the two other toms. tau = 2 x 820k x 35.2n = 58 ms. The
				// capacitor of the noise low-pass was not read: 15 nF, 482 Hz,
				// between the two others (est.).
				tom808 = Tom808();
				tom808.lowHz = 120.f;
				tom808.highHz = 160.f;
				tom808.tau = 0.0577f;
				tom808.noiseHz = 482.f;
				break;
			case I808_HT:
				tom808 = Tom808();
				tom808.lowHz = 165.f;
				tom808.highHz = 220.f;
				tom808.tau = 0.044f;
				tom808.noiseHz = 723.f;
				break;
			// The congas: the tom circuits with SW8 on the other side ("C77 -
			// frequency, R224 - level" [SN8 p.6]). Frequencies: the chart.
			// Time constants: the tom's, in the ratio of the chart's decay
			// times (180/200, 100/130, 80/100). The switched capacitors were
			// not read. The noise is the low tom's "artificial reverberation":
			// the congas start without it (c1 = 0).
			case I808_LC:
				tom808 = Tom808();
				tom808.lowHz = 165.f;
				tom808.highHz = 220.f;
				tom808.tau = 0.092f * 180.f / 200.f;
				break;
			case I808_MC:
				tom808 = Tom808();
				tom808.lowHz = 250.f;
				tom808.highHz = 310.f;
				tom808.tau = 0.0577f * 100.f / 130.f;
				tom808.noiseHz = 482.f;
				break;
			case I808_HC:
				tom808 = Tom808();
				tom808.lowHz = 370.f;
				tom808.highHz = 455.f;
				tom808.tau = 0.044f * 80.f / 100.f;
				tom808.noiseHz = 723.f;
				break;
			case I808_RS: rim808 = Rim808(); break;
			case I808_CL: claves808 = Claves808(); break;
			case I808_CP:
				clap = Clap();
				break;
			case I808_MA: maracas808 = Maracas808(); break;
			case I808_CB: cowbell808 = Cowbell808(); break;
			case I808_CY: cymbal808 = Cymbal808(); break;
			case I808_OH:
				hat808 = Hat808();
				hat808.open = true;
				break;
			case I808_CH: hat808 = Hat808(); break;
			case I909_BD: bd909 = Bd909(); break;
			case I909_SD: sd909 = Sd909(); break;
			case I909_LT: tom909 = Tom909(); break;
			case I909_MT:
				// C33 27 nF, C32 18 nF, C34 10 nF; ENV1 C36 0.15 uF and ENV3
				// C39 56 nF on 470k; ENV2 C35 = C37 0.47 uF (table of Tom909).
				tom909 = Tom909();
				tom909.gain[0] = vcoGain909(27e-9f);
				tom909.gain[1] = vcoGain909(18e-9f);
				tom909.gain[2] = vcoGain909(10e-9f);
				tom909.tau1 = 0.15e-6f * 470e3f;
				tom909.envCap = 0.47e-6f;
				break;
			case I909_HT:
				tom909 = Tom909();
				tom909.gain[0] = vcoGain909(22e-9f);
				tom909.gain[1] = vcoGain909(15e-9f);
				tom909.gain[2] = vcoGain909(8.2e-9f);
				tom909.tau1 = 0.15e-6f * 470e3f;
				tom909.tau3 = 47e-9f * 470e3f;
				tom909.envCap = 0.47e-6f;
				break;
			case I909_RS: rim909 = Rim909(); break;
			case I909_CP:
				clap = Clap();
				clap.is909 = true;
				break;
			case I78_BD: ring(62.5f, 0.100f); break;
			case I78_RS: ring(1480.f, 0.005f); break;
			case I78_HB: ring(600.f, 0.040f); break;
			case I78_LB: ring(400.f, 0.040f); break;
			case I78_LC: ring(208.f, 0.150f); break;
			case I78_CL: ring(2630.f, 0.018f); break;
			case I78_SD: snare78 = Snare78(); break;
			case I78_CB: cowbell78 = Cowbell78(); break;
			case I78_MA:
				noise78 = Noise78();
				noise78.kind = Noise78::MARACAS;
				break;
			case I78_CY:
				noise78 = Noise78();
				noise78.kind = Noise78::CYMBAL;
				break;
			case I78_HH: noise78 = Noise78(); break;
			case I78_TB: tambourine78 = Tambourine78(); break;
			case I78_GU: guiro78 = Guiro78(); break;
			case I78_MB: metal78 = MetalBeat78(); break;
			case I606_BD: bd606 = Bd606(); break;
			case I606_SD: sd606 = Sd606(); break;
			case I606_LT: tom606 = Tom606(); break;
			case I606_HT:
				tom606 = Tom606();
				tom606.hz0 = 205.6f;
				tom606.tau = 0.036f;
				tom606.jump = 3.03f;
				break;
			case I606_CY: cymbal606 = Cymbal606(); break;
			case I606_OH:
				hat606 = Hat606();
				hat606.open = true;
				break;
			case I606_CH: hat606 = Hat606(); break;
			case ISYN_FM: fm = FmDrum(); break;
			case ISYN_DRUM: synth = DrumSynth(); break;
		}
	}

	void ring(float hz, float toTenth) {
		ring78 = Ring78();
		ring78.hz0 = hz;
		ring78.toTenth = toTenth;
	}

	template <class T>
	static auto seedNoise(T& v, uint32_t s, int) -> decltype(v.noise.state = s, void()) {
		v.noise.state = s;
	}
	template <class T>
	static void seedNoise(T&, uint32_t, long) {}

	void trigger(float velocity) {
		if (noiseSeed) {
			uint32_t s = noiseSeed;
			seedNoise(bd808, s, 0); seedNoise(sd808, s, 0); seedNoise(tom808, s, 0); seedNoise(rim808, s, 0);
			seedNoise(claves808, s, 0); seedNoise(clap, s, 0); seedNoise(maracas808, s, 0); seedNoise(cowbell808, s, 0);
			seedNoise(cymbal808, s, 0); seedNoise(hat808, s, 0); seedNoise(bd909, s, 0); seedNoise(sd909, s, 0);
			seedNoise(tom909, s, 0); seedNoise(rim909, s, 0); seedNoise(ring78, s, 0); seedNoise(snare78, s, 0);
			seedNoise(noise78, s, 0); seedNoise(cowbell78, s, 0); seedNoise(tambourine78, s, 0); seedNoise(guiro78, s, 0);
			seedNoise(metal78, s, 0); seedNoise(bd606, s, 0); seedNoise(sd606, s, 0); seedNoise(tom606, s, 0);
			seedNoise(cymbal606, s, 0); seedNoise(hat606, s, 0); seedNoise(fm, s, 0); seedNoise(synth, s, 0);
		}
		switch (kind) {
			case I808_BD: bd808.trigger(velocity); break;
			case I808_SD: sd808.trigger(velocity); break;
			case I808_LT: case I808_MT: case I808_HT: case I808_LC: case I808_MC: case I808_HC: tom808.trigger(velocity); break;
			case I808_RS: rim808.trigger(velocity); break;
			case I808_CL: claves808.trigger(velocity); break;
			case I808_CP: case I909_CP: clap.trigger(velocity); break;
			case I808_MA: maracas808.trigger(velocity); break;
			case I808_CB: cowbell808.trigger(velocity); break;
			case I808_CY: cymbal808.trigger(velocity); break;
			case I808_OH: case I808_CH: hat808.trigger(velocity); break;
			case I909_BD: bd909.trigger(velocity); break;
			case I909_SD: sd909.trigger(velocity); break;
			case I909_LT: case I909_MT: case I909_HT: tom909.trigger(velocity); break;
			case I909_RS: rim909.trigger(velocity); break;
			case I78_BD: case I78_RS: case I78_HB: case I78_LB: case I78_LC: case I78_CL: ring78.trigger(velocity); break;
			case I78_SD: snare78.trigger(velocity); break;
			case I78_CB: cowbell78.trigger(velocity); break;
			case I78_MA: case I78_CY: case I78_HH: noise78.trigger(velocity); break;
			case I78_TB: tambourine78.trigger(velocity); break;
			case I78_GU: guiro78.trigger(velocity); break;
			case I78_MB: metal78.trigger(velocity); break;
			case I606_BD: bd606.trigger(velocity); break;
			case I606_SD: sd606.trigger(velocity); break;
			case I606_LT: case I606_HT: tom606.trigger(velocity); break;
			case I606_CY: cymbal606.trigger(velocity); break;
			case I606_OH: case I606_CH: hat606.trigger(velocity); break;
			case ISYN_FM: fm.trigger(velocity); break;
			case ISYN_DRUM: synth.trigger(velocity); break;
		}
	}

	float voice(const Controls& c, float sampleRate) {
		switch (kind) {
			case I808_BD: return bd808.step(c, sampleRate);
			case I808_SD: return sd808.step(c, sampleRate);
			case I808_LT: case I808_MT: case I808_HT: case I808_LC: case I808_MC: case I808_HC: return tom808.step(c, sampleRate);
			case I808_RS: return rim808.step(c, sampleRate);
			case I808_CL: return claves808.step(c, sampleRate);
			case I808_CP: case I909_CP: return clap.step(c, sampleRate);
			case I808_MA: return maracas808.step(c, sampleRate);
			case I808_CB: return cowbell808.step(c, sampleRate);
			case I808_CY: return cymbal808.step(c, sampleRate);
			case I808_OH: case I808_CH: return hat808.step(c, sampleRate);
			case I909_BD: return bd909.step(c, sampleRate);
			case I909_SD: return sd909.step(c, sampleRate);
			case I909_LT: case I909_MT: case I909_HT: return tom909.step(c, sampleRate);
			case I909_RS: return rim909.step(c, sampleRate);
			case I78_BD: case I78_RS: case I78_HB: case I78_LB: case I78_LC: case I78_CL: return ring78.step(c, sampleRate);
			case I78_SD: return snare78.step(c, sampleRate);
			case I78_CB: return cowbell78.step(c, sampleRate);
			case I78_MA: case I78_CY: case I78_HH: return noise78.step(c, sampleRate);
			case I78_TB: return tambourine78.step(c, sampleRate);
			case I78_GU: return guiro78.step(c, sampleRate);
			case I78_MB: return metal78.step(c, sampleRate);
			case I606_BD: return bd606.step(c, sampleRate);
			case I606_SD: return sd606.step(c, sampleRate);
			case I606_LT: case I606_HT: return tom606.step(c, sampleRate);
			case I606_CY: return cymbal606.step(c, sampleRate);
			case I606_OH: case I606_CH: return hat606.step(c, sampleRate);
			case ISYN_FM: return fm.step(c, sampleRate);
			case ISYN_DRUM: return synth.step(c, sampleRate);
		}
		return 0.f;
	}
};

}  // namespace r1000
