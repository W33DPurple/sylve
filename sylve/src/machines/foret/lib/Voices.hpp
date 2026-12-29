// The sixteen analog drum circuits of the machine: ten from the TR-808 and
// six from the TR-909. Free of <rack.hpp>.
//
// Each voice follows the structure of its circuit (a trigger pulse striking
// bridged-T resonators, square-wave banks through band-pass filters, noise
// through VCAs, triangle VCOs through diode shapers...). The figures come from
// the component values of the schematics, read on the scans kept in ref/:
//   [SN8]  Roland TR-808 Service Notes (1st ed., June 1981; 2nd printing 1982):
//          p.9 main board voices (BD SD LT MT HT RS CP), p.13 voicing board
//          (CB CY OH CH), p.5-6 circuit descriptions, p.14 the "typical and
//          variable" chart
//   [SN9]  Roland TR-909 Service Notes (1st ed., June 1984): p.11 voicing
//          board, p.5 circuit descriptions, p.7 change information, p.9
//          waveforms
//   [W]    K. Werner, J. Abel, J. Smith: TR-808 bass drum (DAFx-14) and cymbal
//          (ICMC 2014) models; K. Werner's thesis (Stanford 2016), table 2.2
//          and appendix C (bridged-T values of every 808 voice)
//   [D9]   drum9, a TR-909 emulation: only for the few timings the schematic
//          does not give (trigger pulse widths)
//
// Formulas used throughout:
//   Bridged-T in an op-amp feedback loop (R1 across the two capacitors, R2
//   from their junction to ground):
//       f0 = 1 / (2 pi sqrt(R1 R2 C1 C2))
//       Q  = sqrt(R1 / R2) sqrt(C1 C2) / (C1 + C2)
//       ring time constant  tau = Q / (pi f0) = 2 R1 C1 C2 / (C1 + C2)
//   Sallen-Key high-pass, equal capacitors C, Ra from their junction to the
//   follower output, Rb from the input of the follower to ground:
//       fc = 1 / (2 pi C sqrt(Ra Rb)),  Q = sqrt(Rb / Ra) / 2
//   909 triangle VCO (integrator R C fed with +/-Vcv, comparator with
//   hysteresis Vth):  f = Vcv / (4 Vth R C)
//
// Values marked (est.) are not on the schematics: they depend on things the
// service notes do not give (op-amp saturation voltage, diode and transistor
// curves, trimmer positions, the accent voltage) and were chosen by judgement.
//
// Every voice takes four controls in 0..1 (tune, decay and two voice-specific
// ones) and returns a signal of about +/-1 at full velocity.
//
// Controls::pitch is what the TUNE control voltage of the patch bay adds, in
// octaves: it multiplies the frequency the tuning sets in each circuit (the
// resonators, the oscillator bank, the resting voltage of the 909 VCOs, the
// filter of the clap), so every voice follows 1 V/oct. At zero the factor is
// exactly 1 and the voice is what it was before the bay existed.
#pragma once
#include "Master.hpp"

#include <cmath>
#include <cstdint>

namespace r1000 {

inline float lerp(float a, float b, float t) {
	return a + (b - a) * t;
}

/** Exponential mapping of a 0..1 control between two positive values. */
inline float expo(float lo, float hi, float t) {
	return lo * std::pow(hi / lo, t);
}

/** Tune control, 0..1, as a frequency ratio: +/- `semitones` around 0.5. */
inline float tuneRatio(float tune, float semitones) {
	return std::exp2((tune - 0.5f) * 2.f * semitones / 12.f);
}

/** tan(pi f / fs) for the Svf, kept below Nyquist. */
inline float svfG(float hz, float sampleRate) {
	return std::tan(kPi * std::min(hz, 0.45f * sampleRate) / sampleRate);
}

/** Further controls of the instruments of the library (Instruments.hpp). */
static constexpr int kExtras = 6;

struct Controls {
	float tune = 0.5f, decay = 0.5f, c1 = 0.5f, c2 = 0.5f;
	float pitch = 0.f;  // octaves added to the tuning (TUNE CV)
	// (2026-11-18, fix2) The part of c1 that is the pad's pressure (c1 = the
	// knob + this): the shakers and the brush keep going while the hand presses.
	float press = 0.f;
	float x[kExtras] = {0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
	// (lot1512 liste, 17) SYNC STRETCH: how fast the sample's time runs (Core's tempo over
	// the sample's), its pitch kept; 0 = off (the sample read as ever).
	float timeScale = 0.f;
	// (29/12) The voices made from the 808's kick (Variants.hpp: FOREST K, DUB KICK, SUB 808) keep the strike it
	// had before it was set on recordings: soft and round, 8 dB less from 200 Hz to 1 kHz in the first 20 ms.
	bool round = false;
	// (2026-11-05, son) pitchRatio() of the last pitch: the voices ask for it
	// at every sample, and with Core's "Analog character" every hit has one.
	mutable float ratioAt = 0.f, ratioOf = 1.f;
};

/** Controls::pitch as a frequency ratio; exactly 1 when there is none. */
inline float pitchRatio(const Controls& c) {
	if (c.pitch == 0.f)
		return 1.f;
	if (c.pitch != c.ratioAt) {
		c.ratioAt = c.pitch;
		c.ratioOf = std::exp2(c.pitch);
	}
	return c.ratioOf;
}

/** (lot 0812E voix) exp2() costs far more than the rest of a step, and what it is
asked often stands still (a pitch voltage): the last result is kept until its
argument moves. Only the CALL is kept, the argument is worked out as before.
The same call on the same float: the sound to the bit. The first call always
computes (NaN differs from everything). Not used inside the r1000 voices: there,
under -funsafe-math-optimizations, any kept call changed how the compiler
rounded the code around it, and the sound moved (-72 dB measured). */
struct Keep {
	float a = __builtin_nanf(""), v = 0.f;
	__attribute__((always_inline)) float exp2(float x) {
		if (x != a) {
			a = x;
			v = std::exp2(x);
		}
		return v;
	}
};

struct Noise {
	uint32_t state = 0x1F123BB5u;
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return (state >> 8) * (2.f / 16777216.f) - 1.f;
	}
};

/** The trigger: a 1 ms pulse whose height carries the accent [SN8 p.4]. */
struct Pulse {
	float left = 0.f, height = 0.f;
	void fire(float velocity, float seconds = 0.001f) {
		left = seconds;
		height = 0.3f + 0.7f * velocity;
	}
	float step(float dt) {
		if (left <= 0.f)
			return 0.f;
		left -= dt;
		return height;
	}
};

/** A bridged-T network rings like a two-pole band-pass struck by the pulse.
The output is scaled so that a 1 ms pulse gives a ring of about +/-1 whatever
the frequency. */
struct BridgedT {
	Svf f;
	float step(float pulse, float hz, float q, float sampleRate) {
		return step(pulse, hz, q, sampleRate, 1.f);
	}
	/** `drift` is how far the pitch voltage has moved the frequency since the
	strike (a ratio, see StruckPitch). The scaling belongs to the strike: it is
	worked out for the frequency the network would have without that move, so
	that a voltage bending a ringing note changes its pitch and not its level. */
	float step(float pulse, float hz, float q, float sampleRate, float drift) {
		hz = std::min(hz, 0.45f * sampleRate);
		float g = std::tan(kPi * hz / sampleRate);
		f.step(pulse, g, 1.f / std::max(q, 0.5f));
		float drive = std::min(2.f * kPi * (hz * drift) * 0.001f, 1.6f);
		return f.band / drive;
	}
	/** Q that gives the time constant `tau` (seconds) at `hz`. */
	static float qFor(float hz, float tau) {
		return kPi * hz * tau;
	}
};

/** The pitch voltage a voice was struck with, against the one it has now.
While the trigger pulse lasts the highest ratio met is kept, so that a voltage
racing during the strike cannot leave the network scaled for a frequency far
below the one that was struck. */
struct StruckPitch {
	float ratio = 1.f;
	bool fresh = false;
	void strike() {
		fresh = true;
	}
	/** Struck ratio over present ratio: exactly 1 with no voltage. */
	float drift(float now, float pulse) {
		if (fresh) {
			ratio = now;
			fresh = false;
		}
		else if (pulse != 0.f && now > ratio) {
			ratio = now;
		}
		return ratio / now;
	}
};

struct OnePole {
	float y = 0.f;
	float lp(float x, float hz, float sampleRate) {
		y += (x - y) * std::min(1.f, 2.f * kPi * hz / sampleRate);
		return y;
	}
	float hp(float x, float hz, float sampleRate) {
		return x - lp(x, hz, sampleRate);
	}
};

inline float polyBlep(float t, float dt) {
	if (t < dt) {
		t /= dt;
		return t + t - t * t - 1.f;
	}
	if (t > 1.f - dt) {
		t = (t - 1.f) / dt;
		return t * t + t + t + 1.f;
	}
	return 0.f;
}

struct Square {
	float phase = 0.f;
	float step(float hz, float sampleRate) {
		float dt = std::min(hz / sampleRate, 0.45f);
		phase += dt;
		if (phase >= 1.f)
			phase -= 1.f;
		float half = phase + 0.5f;
		if (half >= 1.f)
			half -= 1.f;
		return (phase < 0.5f ? 1.f : -1.f) + polyBlep(phase, dt) - polyBlep(half, dt);
	}
};

/** The six Schmitt-trigger oscillators (HD14584) shared by the 808 hats and
cymbal: nominal frequencies of [W, cymbal paper]; the last two are trimmed at
the factory to periods of 1.25 ms and 1.85 ms (TM2, TM1) [SN8 p.13]. */
struct MetalBank {
	Square osc[6];
	float step(float ratio, float sampleRate) {
		static const float hz[6] = {205.3f, 369.6f, 304.4f, 522.7f, 800.f, 540.f};
		float sum = 0.f;
		for (int i = 0; i < 6; i++)
			sum += osc[i].step(hz[i] * ratio, sampleRate);
		return sum * (1.f / 6.f);
	}
};

/** (28/12, analog) The "swing type" VCA of the metal circuits [SN8 p.6]: one transistor
whose collector only swings between nothing and the envelope, "used to generate
metallic sound", its output "having many high harmonic components". It was a plain
product here, and the hats had nothing left above 10 kHz: 20 dB too little at
16 kHz against recordings of the machines (Ableton's core library, fifteen hits). Drive and
bias are fitted on their third-octave spectra (est.); two points a sample, against folding. */
struct SwingVca {
	float drive = 4.5f, bias = 1.2f, rest = 0.854054f, last = 0.f;
	SwingVca() {}
	SwingVca(float d, float b) : drive(d), bias(b), rest(curve(b)) {}
	static float curve(float x) {
		x = std::min(3.f, std::max(-3.f, x));
		return x * (27.f + x * x) / (27.f + 9.f * x * x);
	}
	/// The metal once clipped; the envelope is the collector's supply: it multiplies the result.
	float step(float x) {
		float y = 0.5f * (curve(drive * 0.5f * (x + last) + bias) + curve(drive * x + bias)) - rest;
		last = x;
		return y;
	}
};

/** The gain of a VCA that is full before its envelope is: it holds, then follows it
(28/12, on the closed hats of the 808 and the 606: 50, 85 and 122 ms to -20, -40 and
-60 dB with the 15.5 ms of 0.47 uF into 33k; recorded: 50, 82-90 and 122-142 ms). */
inline float fullGain(float env, float full) {
	return env * (1.f + full) / (1.f + full * env);
}

/** The gain of a VCA that lets go at `cut` of its envelope. */
inline float cutGain(float env, float cut) {
	return std::max(0.f, env - cut) / (1.f - cut);
}

/** Two antiparallel silicon diodes to ground, fed by a source `vs` through
`rs` (the Thevenin equivalent of the series resistor and of the load):
    (vs - v) / rs = 2 Is sinh(v / nVt)
solved once into a table. The 909 uses this as its triangle-to-sine shaper
and as the clipper of its rim shot. Diode: 1SS133, taken with the usual
small-signal switching-diode figures Is = 2.52 nA, n = 1.752 (est.: the
service notes give no curve). */
struct DiodeClip {
	static constexpr int kSize = 1024;
	float table[kSize + 2];
	float vmax, peak;

	DiodeClip(float rs, float vmaxVolts) : vmax(vmaxVolts) {
		const double is = 2.52e-9, nvt = 1.752 * 0.02585;
		for (int i = 0; i < kSize + 2; i++) {
			double vs = (double) vmax * i / kSize;
			double lo = 0.0, hi = std::min(vs, 1.0);
			for (int k = 0; k < 48; k++) {
				double v = 0.5 * (lo + hi);
				if ((vs - v) / rs > 2.0 * is * std::sinh(v / nvt))
					lo = v;
				else
					hi = v;
			}
			table[i] = (float) (0.5 * (lo + hi));
		}
		peak = table[kSize];
	}

	/** Diode voltage for a source voltage `vs` (volts). */
	float volts(float vs) const {
		float a = std::fabs(vs) * (kSize / vmax);
		if (!(a >= 0.f))
			a = 0.f;
		a = std::min(a, (float) kSize);
		int i = (int) a;
		float v = table[i] + (table[i + 1] - table[i]) * (a - i);
		return vs < 0.f ? -v : v;
	}
	/** x in -1..1 is the source swing; the result is normalised to +/-1. */
	float shape(float x) const {
		return volts(x * vmax) / peak;
	}
};

// (29/12) FORET_ANALOG_2912: a second fitting of five circuits (808 kick, 808 toms and congas, 909 kick, 909 snare,
// 606 toms), on the waveforms of recordings and not on their octaves. NOT DEFINED ANYWHERE: written while no compiler
// could run, its levels not measured yet. Without it every voice is the one of before, to the bit. Once compiled, scored
// and brought back to the level of before, the switch and the old lines go.

// ---------------------------------------------------------------------------
// TR-808
// ---------------------------------------------------------------------------

/** Bass drum [SN8 p.9, W].
Bridged-T around IC12: R167 1M across C41 = C42 15 nF, R165 47k + R166 6.8k
= 53.8k to ground -> f0 = 1/(2 pi sqrt(1M x 53.8k) x 15n) = 45.7 Hz; with
R161 and R170 loading the junction [W] finds 49.5 Hz (the chart says 56 Hz).
While the trigger lasts Q43 shorts R165: only R166 6.8k is left, the frequency
is multiplied by sqrt(53.8k / 6.8k) = 2.81. "The ON period of Q43 is
determined by R156 and C38 and equals 4 ms" [SN8 p.5]; the note then sags a
few percent as it dies [W]. Decay (VR6 500k in the feedback) changes Q only,
2.3 to 84 [W], extended here towards the endless release the TR-1000 allows.
c1 = tone: R171 220 + (VR5 10k // R172 10k) into C45 0.1 uF, a low-pass from
1/(2 pi 5.22k 0.1u) = 305 Hz to 1/(2 pi 220 0.1u) = 7.2 kHz.
c2 = attack (click level). */
struct Bd808 {
	Pulse pulse;
	BridgedT body;
	OnePole tone;
#ifdef FORET_ANALOG_2912
	OnePole direct, round;
#endif
	float time = 1.f, sigh = 0.f, loud = 1.f;
	StruckPitch struck;

	void trigger(float velocity) {
		pulse.fire(velocity);
		time = 0.f;
		sigh = 1.f;
		struck.strike();
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float p = pulse.step(dt);
		if (c.round)
			return soft(c, p, dt, sampleRate);
#ifdef FORET_ANALOG_2912
		float attack = time < 0.00295f ? 1.f : std::exp(-(time - 0.00295f) / 0.00293f);
#else
		float attack = time < 0.004f ? 1.f : std::exp(-(time - 0.004f) / 0.0015f);
#endif
		if (time < 1.f)
			time += dt;
		// (28/12) The fall, half a cycle at a time, on four recordings: 128 Hz at 3.7 ms, 64 at 9.5, 58 at 18, 51 to 55 at 37, 47 to 52 at 57.
		// It was 90 at 5 ms and 51 at once after it.
#ifdef FORET_ANALOG_2912
		sigh *= std::exp(-dt / 0.0106f);
		float hz = 49.5f * tuneRatio(c.tune, 6.f) * (1.f + 1.606f * attack + 0.372f * sigh) * pitchRatio(c);
#else
		sigh *= std::exp(-dt / 0.0236f);
		float hz = 49.5f * tuneRatio(c.tune, 6.f) * (1.f + 1.81f * attack + 0.194f * sigh) * pitchRatio(c);
#endif
		// DECAY: the machine's own from 0 (t60 110 ms, 130 recorded) to 0.6 (1.6 s); its middle, 0.92 s, in the middle; longer after.
		float q = c.decay < 0.5f ? expo(2.6f, 20.f, 2.f * c.decay) : expo(20.f, 300.f, 2.f * c.decay - 1.f);
#ifdef FORET_ANALOG_2912
		// The bridge is struck by the first third of a millisecond of the pulse, with the same area (est.: its edge, through C40);
		// the pulse itself comes out beside the note. Fitted on the waveform, 40 ms, of three recordings (TONE 1, 5, 11).
		const float edge = time <= 0.000334f ? p * (0.001f / 0.000334f) : 0.f;
		float y = round.lp(body.step(edge, hz, q, sampleRate, struck.drift(pitchRatio(c), p)), 2619.f, sampleRate);
		loud += (1.f + 1.5f * attack - loud) * (1.f - std::exp(-dt / 0.0002f));
		float click = tone.lp(p, expo(413.f, 7300.f, c.c1), sampleRate);
		// ATTACK: the recorded click in the middle, the end of before (3.04) at the end.
		const float level = c.c2 < 0.5f ? 0.684f * c.c2 : expo(0.342f, 3.04f, 2.f * c.c2 - 1.f);
		return 0.9f * loud * y + level * click - 0.346f * direct.lp(p, 5580.f, sampleRate);
#else
		float y = body.step(p, hz, q, sampleRate, struck.drift(pitchRatio(c), p));
		// The strike, on twelve recordings (TONE 1, 5, 11): the first half-wave as loud as the rest of the note (ours had 0.4 of it),
		// the click 8 to 12 dB above ours from 500 Hz to 8 kHz.
		loud += (1.f + 0.917f * attack - loud) * (1.f - std::exp(-dt / 0.0002f));
		float click = tone.lp(p, expo(413.f, 7300.f, c.c1), sampleRate);
		return 0.9f * loud * y + 3.04f * c.c2 * click;
#endif
	}
	/// Controls::round: the circuit of before 28/12.
	float soft(const Controls& c, float p, float dt, float sampleRate) {
		float attack = time < 0.004f ? 1.f : std::exp(-(time - 0.004f) / 0.0005f);
		if (time < 1.f)
			time += dt;
		sigh *= std::exp(-dt / 0.1f);
		loud = 1.f;
		float hz = 49.5f * tuneRatio(c.tune, 6.f) * (1.f + 1.81f * attack) * (1.f + 0.04f * sigh) * pitchRatio(c);
		float y = body.step(p, hz, expo(2.3f, 300.f, c.decay), sampleRate, struck.drift(pitchRatio(c), p));
		float click = tone.lp(p, expo(305.f, 7200.f, c.c1), sampleRate);
		return 0.9f * y + 0.7f * c.c2 * click;
	}
};

/** Snare [SN8 p.9].
Two bridged-T (IC14). The schematic carries a "portion changed" note that
moves both: C58 27n -> 56n, C61 6.8n -> 15n (R191 8.2k -> 10k, R200 -> 0).
  low:  R197 820k, R196 680, C58 56n, C59 27n
        f0 = 1/(2 pi sqrt(820k x 680) sqrt(56n x 27n)) = 173 Hz
        Q = sqrt(820k/680) x 38.9n / 83n = 16.3      (tau 30 ms)
  high: R198 1M, R195 2.2k, C60 6.8n, C61 15n
        f0 = 1/(2 pi sqrt(1M x 2.2k) sqrt(6.8n x 15n)) = 336 Hz
        Q = sqrt(1M/2.2k) x 10.1n / 21.8n = 9.9      (tau 9.4 ms)
The original values (27n/27n and 6.8n/6.8n) give 250 Hz, Q 17.4 and 499 Hz,
Q 10.7: that is the 238 / 476 Hz of the chart on p.14, an early machine. The
revised ones are the 808 snare everybody knows.
Noise: white noise on the base of Q48 (a "swing type" VCA whose collector is
fed by the snappy envelope), then C66 = C67 1.8 nF, R201 22k to the emitter of
Q49 and R202 47k to ground: a second-order Sallen-Key HIGH-PASS,
        fc = 1/(2 pi 1.8n sqrt(22k x 47k)) = 2.75 kHz, Q = sqrt(47/22)/2 = 0.73
Its envelope is C51 0.47 uF emptied through R184 15k + R185 15k (C52 0.1 uF
in the middle): 0.47u x 30k + 0.1u x 15k = 15.6 ms.
c1 = tone (VR8, balance of the two resonators), c2 = snappy (noise level). */
struct Sd808 {
	Pulse pulse;
	BridgedT low, high;
	Svf noiseFilter;
	OnePole dull;
	Noise noise;
	float noiseEnv = 0.f;
	StruckPitch struck;

	void trigger(float velocity) {
		pulse.fire(velocity);
		// The noise answers the accent more than the body does.
		noiseEnv = 0.2f + 0.8f * velocity * velocity;
		struck.strike();
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float p = pulse.step(dt);
		float ratio = tuneRatio(c.tune, 6.f) * pitchRatio(c);
		float length = expo(0.5f, 2.f, c.decay);
		float drift = struck.drift(pitchRatio(c), p);
		float a = low.step(p, 173.4f * ratio, 16.3f * length, sampleRate, drift);
		float b = high.step(p, 336.3f * ratio, 9.9f * length, sampleRate, drift);
		noiseEnv *= std::exp(-dt / (0.0156f * length));
		noiseFilter.step(noise.next(), svfG(2750.f, sampleRate), 1.f / 0.73f);
		// (28/12) A slope after the high-pass (est.: Q49 and the output), on fifteen recordings (TONE 1, 5, 11 by SNAPPY): the
		// noise was 11 dB short at 2 and 4 kHz and 10 dB too much at 16; 5.2 -> 2.7 dB.
		float snap = dull.lp(noiseFilter.high, 1000.f, sampleRate) * noiseEnv;
		return 0.8f * lerp(a, b, 0.15f + 0.7f * c.c1) + 3.6f * c.c2 * snap;
	}
};

/** Tom [SN8 p.9, W appendix C], low tom given, the others in brackets.
Bridged-T around IC15: R228 820k across C76 56 nF and C77 + C78 = 59 nF
[mid: C89+C90 35.2n, C91+C92 39n; high: C103 27n, C104+C105 27.6n]. The leg
to ground is R231 1k in series with the tuning pot VR11 500 ohm, bypassed by
two germanium diodes D80/D81 (1S188FM):
  diodes off (the note has died down): R2 = 1.5k to 1k
        f0 = 1/(2 pi sqrt(820k x R2) x 57.5n) = 79 to 97 Hz   (chart: 80-100)
        [mid 127-155, chart 120-160; high 166-204, chart 165-220]
  diodes fully on: R2 = 500 to 333 ohm [W], the frequency x sqrt(3) = 1.73
"While the oscillation is large in amplitude it is on a higher frequency due
to conduction of D80 and D81" [SN8 p.6]: that is the pitch drop. Its actual
depth depends on the germanium diodes' curve; x1.06 to x1.24 with accent and
25 ms are est., well inside the x1.73 the circuit allows.
The second half of IC15 feeds the output back, inverted, through R230 820k:
the damping becomes 1/(R228 C76), so tau = 2 x 820k x 56n = 92 ms
[high: 2 x 820k x 27n = 44 ms].
Pink noise through Q52, whose bias is C72 39 nF emptied by R218 2.2M (86 ms),
then R222 22k into C75 18 nF: low-pass at 1/(2 pi 22k 18n) = 402 Hz
[high: C102 10 nF, 723 Hz].
c1 = color (noise level), c2 = bend (depth of the pitch drop). (28/12) The noise was 13 to 20 dB too loud and
one pole too bright against a recording of each tom (4 kHz at -24 dB, -46 there): the pink of the source is a
second pole at 230 Hz, `skinGain` its level with COLOR in the middle, fitted on each; COLOR goes on to the level of before. */
struct Tom808 {
	float lowHz = 80.f, highHz = 100.f, tau = 0.092f, noiseHz = 402.f, skinGain = 0.27f;
	Pulse pulse;
	BridgedT body;
	OnePole noiseFilter, pink, tap;
#ifdef FORET_ANALOG_2912
	OnePole sag, round;
	float hit = 1.f;
#endif
	Noise noise;
	float bend = 0.f, bendDepth = 0.f, noiseEnv = 0.f;
	StruckPitch struck;

	void trigger(float velocity) {
		struck.strike();
#ifdef FORET_ANALOG_2912
		pulse.fire(velocity);
		hit = 0.f;
		bend = 1.f;
#else
		pulse.fire(velocity);
		bend = 1.f;
#endif
		bendDepth = 0.06f + 0.18f * velocity;  // (est.)
		noiseEnv = velocity;
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float p = pulse.step(dt);
#ifdef FORET_ANALOG_2912
		bend *= std::exp(-dt / 0.00834f);
#else
		bend *= std::exp(-dt / 0.025f);
#endif
		noiseEnv *= std::exp(-dt / 0.086f);
		float base = lerp(lowHz, highHz, c.tune) * pitchRatio(c);
		float hz = base * (1.f + 2.f * c.c2 * bendDepth * bend);
		float q = BridgedT::qFor(base, tau * expo(0.4f, 2.5f, c.decay));
#ifdef FORET_ANALOG_2912
		// As the kick: struck by the edge of the pulse (0.37 ms), on the waveform, 30 ms, of a recording of each of the six.
		const float edge = hit < 0.000367f ? p * (0.001f / 0.000367f) : 0.f;
		if (hit < 1.f)
			hit += dt;
		float y = round.lp(body.step(edge, hz, q, sampleRate, struck.drift(pitchRatio(c), p)), 2776.f, sampleRate);
		const float beside = -0.109f * sag.hp(tap.lp(p, 2746.f, sampleRate), 708.f, sampleRate);
#else
		float y = body.step(p, hz, q, sampleRate, struck.drift(pitchRatio(c), p));
#endif
		float skin = pink.lp(noiseFilter.lp(noise.next(), noiseHz, sampleRate), 230.f, sampleRate) * noiseEnv;
		// (28/12) The trigger's pulse comes through beside the note: without it the first 5 ms were 9 to 14 dB short from 1 to
		// 4 kHz on seven recordings of the six (now within 3.5 dB of them, all octaves).
#ifdef FORET_ANALOG_2912
		return 0.9f * y + beside + (c.c1 < 0.5f ? 2.f * c.c1 * skinGain : expo(skinGain, 2.5f, 2.f * c.c1 - 1.f)) * skin;
#else
		return 0.9f * y + 0.45f * tap.lp(p, 1500.f, sampleRate) + (c.c1 < 0.5f ? 2.f * c.c1 * skinGain : expo(skinGain, 2.5f, 2.f * c.c1 - 1.f)) * skin;
#endif
	}
};

/** Rim shot [SN8 p.9].
  low  (IC21): R316 1M, R315 5.6k, C116 = C115 4.7 nF
        f0 = 1/(2 pi sqrt(1M x 5.6k) x 4.7n) = 453 Hz, Q = sqrt(1M/5.6k)/2 = 6.7
  high (IC20): R308 820k, R312 1k, C119 = C117 2.2 nF with C118 2.2 nF added
        in the rim shot position: f0 = 1/(2 pi sqrt(820k x 1k) x 3.1n) = 1.79 kHz
        (chart: 1667 Hz; eighteen recordings: 1750 to 1830, 1815 here), Q = sqrt(820) x 3.11n / 6.6n = 13.5
Both into Q62, a VCA "intended to provide many high harmonics" [SN8 p.6], cut
by the envelope of R107 / C24. c1 = tone (balance). (28/12) The VCA is the machine's transistor (SwingVca), driven
until the harmonics are those of a recording (5 to 10 kHz at -16 to -21 dB; a tanh left them at -34 to -46), the
high ring first, the gate 15 ms: 12, 17 and 27 ms to -20, -40 and -60 dB recorded (the median of eighteen), 12, 17 and
17 here. */
struct Rim808 {
	Pulse pulse;
	BridgedT low, high;
	SwingVca vca{20.f, 1.29f};
	Svf hp;
	float gate = 0.f, fade = 0.f;
	StruckPitch struck;

	void trigger(float velocity) {
		struck.strike();
		pulse.fire(velocity);
		gate = 1.f;
		fade = 1.f;
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float p = pulse.step(dt);
		float ratio = tuneRatio(c.tune, 6.f) * pitchRatio(c);
		float drift = struck.drift(pitchRatio(c), p);
		float ring = c.decay > 0.5f ? expo(1.f, 6.f, 2.f * c.decay - 1.f) : 1.f;
		float a = low.step(p, 453.f * ratio, 6.7f * ring, sampleRate, drift);
		float b = high.step(p, 1815.f * ratio, 13.5f * ring, sampleRate, drift);
		// DECAY: the gate alone up to the middle; over it the two rings too, they were dead before the gate was.
		gate -= dt / expo(0.0049f, 0.0438f, c.decay);
		if (gate <= 0.f)
			fade *= std::exp(-dt / 0.0005f);
		hp.step(vca.step(lerp(a, b, 0.4f + 0.73f * c.c1)) * fade, svfG(495.f, sampleRate), 1.f / 0.7f);
		return hp.high * (c.decay > 0.5f ? expo(1.f, 0.56f, 2.f * c.decay - 1.f) : 1.f);
	}
};

/** Hand clap, both machines: the 909 took the 808 circuit over almost part
for part [SN8 p.9 and p.6, SN9 p.11].

Filter: white noise enters the junction of a bridged-T (two 4.7 nF).
  808 (IC21): R334 100k across, R333 10k to ground, input R332 27k with C127
        1.8 nF across it:  f0 = 1/(2 pi sqrt(100k x (10k // 27k)) x 4.7n)
        = 1254 Hz;  damping (C127 + C128 + C129)/(R334 C128 C129) -> Q = 1.55;
        C127 adds a zero at 1/(2 pi 27k 1.8n) = 3.27 kHz (the top stays open).
        Before serial 010600: R332 22k, R346 1k.
  909 (IC26b): R207 150k, R209 10k, input R208 47k:
        f0 = 1/(2 pi sqrt(150k x 8.25k) x 4.7n) = 963 Hz, Q = sqrt(150k/8.25k)/2
        = 2.13
Then two VCAs in parallel.

The "sawtooth" VCA (BA662). Its output reaches the level amplifier through a
small capacitor, a first-order high-pass: 808 C150 1 nF + R378 100k = 1.59 kHz,
909 C58 1 nF against R237 82k = 1.94 kHz. Its envelope generator is a quad
comparator AN6912:
  the window: R350/R229 1M into C140/C62 27 nF from -15 V up to the -5 V tap
        of three 4.7k: 1M x 27n x ln 3 = 29.7 ms ("pulses of 30 ms" [SN8 p.6];
        the 808 scan prints C140 as .0027, which cannot give 30 ms: flagged)
  the ramp: C144/C65 0.47 uF recharged to -15 V by Q73/Q40, emptied by R365/
        R220 82k // (R368 470k + R371 15k) = 70k -> 33 ms, and recharged each
        time it reaches the tap 5.6k/(2.7k + 5.6k) x 15 V = 10.1 V:
        33 ms x ln(15 / 10.1) = 13.0 ms (13.7 ms with the drop of D71)
  so the claps fall at 0, 13.3 and 26.6 ms, the end of the window forces a
  fourth one at 29.7 ms "in the middle of the third", then the ramp runs free.
  R368/R224 470k and R371/R238 15k bring 3.1 % of the ramp to one base of a
  differential pair (Q71-Q72 / Q38) that turns it into the BA662 control
  current: 31 mV per volt against Vt = 25.85 mV, a factor e^1.2 per volt, about
  -40 dB over one ramp. The offset trimmer (TM3 / TM) sets where the top of the
  ramp sits on that curve (est.).

The "reverberation" VCA (808 Q70, 909 Q37) has a plain two-stage envelope:
  808: C139 18 nF -> R348 1M -> C138 47 nF -> R349 1M -> base: modes of 12 ms
       (rise) and 71 ms (fall); the chart gives 100 ms. Its collector (R363
       10k) carries C146 18 nF: a low-pass at 884 Hz (that corner of the scan
       is crowded: reading to be confirmed)
  909: C59 0.1 uF -> R233 470k -> C61 0.1 uF -> R234 470k -> base: 18 ms and
       123 ms; the signal is first low-passed by R204 1k / C57 0.47 uF (339 Hz)
The balance of the two VCAs is est. (28/12) On two recordings of each machine: the 808's top was open by 10 dB
too much at 12 kHz (the zero of C127 counts for 0.05 here), the tail of the 909 6 dB too loud.
c1 = size (spacing of the claps). */
struct Clap {
	bool is909 = false;
	Noise noise;
	Svf filter;
	OnePole burstHp, reverbLp;
	float time = 5.f, velocity = 0.f;
	float v1 = 0.f, v2 = 0.f;

	void trigger(float v) {
		time = 0.f;
		velocity = v;
		v1 = 1.f;
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		if (time > 4.f)
			return 0.f;
		float size = expo(0.5f, 1.8f, c.c1);
		float spacing = 0.0133f * size, window = 0.0297f * size;

		// The ramp since its last recharge, then the exponential converter.
		float since = time >= window ? time - window : time - std::floor(time / spacing) * spacing;
		float ramp = 15.f * std::exp(-since / (0.033f * size));
		float burst = 1.368f / (1.f + std::exp((15.f - ramp) * 1.196f - 1.f));

		// The reverberation envelope: two RC stages emptied into a base.
		float rate = dt / expo(0.4f, 3.f, c.decay);
		float a = is909 ? 1.f / (470e3f * 0.1e-6f) : 1.f / (1e6f * 18e-9f);
		float b = is909 ? 1.f / (470e3f * 0.1e-6f) : 1.f / (1e6f * 47e-9f);
		float flow = v1 - v2;
		v1 -= rate * a * flow;
		v2 += rate * b * (flow - std::max(0.f, v2 - 0.04f));
		float tail = std::max(0.f, v2 - 0.04f) * (is909 ? 0.63f : 2.f);
		time += dt;

		float hz = (is909 ? 963.f : 1254.f) * tuneRatio(c.tune, 6.f) * pitchRatio(c);
		filter.step(noise.next(), svfG(hz, sampleRate), 1.f / (is909 ? 2.13f : 1.55f));
		float x = filter.band;
		if (!is909)
			x += 0.05f * filter.high;
		float y = burstHp.hp(x, is909 ? 1940.f : 1590.f, sampleRate) * burst;
		y += tail * reverbLp.lp(x, is909 ? 339.f : 884.f, sampleRate);
		return 1.6f * velocity * y;
	}
};

/** (28/12) The last third of DECAY on a closed hat: up to three times as long. The whole knob made 11 ms to 44 ms:
nothing seemed to turn. Under 0.7: as before. */
inline float hatLonger(float decay) {
	return decay <= 0.7f ? 1.f : std::pow(3.f, (decay - 0.7f) / 0.3f);
}

/** Closed and open hi-hat [SN8 p.13].
The six squares go through the band-pass of IC3b (bridged-T R59 82k, R58 560,
C15 = C16 3.3 nF): f0 = 1/(2 pi sqrt(82k x 560) x 3.3n) = 7.1 kHz,
Q = sqrt(82k/560)/2 = 6.05; then a swing VCA (Q27 open, Q30 closed) and a
Sallen-Key high-pass:
  open   (Q26): C66 = C68 1.5 nF, R147 2.7k, R146 68k
         fc = 1/(2 pi 1.5n sqrt(2.7k x 68k)) = 7.83 kHz, Q = sqrt(68/2.7)/2 = 2.5
  closed (Q31): C72 = C73 1 nF, R153 2.7k, R155 68k -> 11.75 kHz, Q 2.5
Decay: the closed hat's own network is C63 0.47 uF into R142 33k (15.5 ms), its VCA
full at first (fullGain); the open one's pot goes from the chart's 90 ms to 0.93 s [SN8
p.14 says 600 ms; the longest of 31 recordings lasts 0.93 s], and its VCA lets go at a quarter of the
charge: it holds, then stops short, as recorded (28/12). The closed hat chokes the open one
(Q23, R173). c1 = tone (band-pass frequency; not on the 808), Tune is not on it either. */
struct Hat808 {
	bool open = false;
	MetalBank bank;
	Svf band, high, soft, edge;
	SwingVca vca;
	float env = 0.f, strike = 0.f;
	bool choked = false;

	void trigger(float velocity) {
		env = 1.f;
		strike = 0.3f + 0.7f * velocity;
		choked = false;
	}
	void choke() {
		choked = true;
	}

	// (corr rythme, C17, G68) What the step worked out from the controls, kept
	// while they stand still (the decay's factor, the two filters' g):
	// pow, exp and tan at every sample were most of a
	// hat's cost. The same expressions, worked out when their inputs move.
	float decAt = __builtin_nanf(""), srAt = 0.f, mulAt = 1.f;
	bool chokedAt = false;
	float c1At = __builtin_nanf(""), gBand = 0.f, gHigh = 0.f, gSoft = 0.f, gEdge = 0.f, dark = 0.f, bright = 0.f;
	float tuneAt = __builtin_nanf("");
	float step(const Controls& c, float sampleRate) {
		// (corr rythme, C17) No stop when rung out: its filters still ring a little, and a patch of
		// before (echo, reverb, bus) moved with it (test_foret step2, energy, scale: not to the bit).
		if (c.decay != decAt || choked != chokedAt || sampleRate != srAt) {
			float dt = 1.f / sampleRate;
			float tau = open ? lerp(0.063f, 0.65f, c.decay) : 0.0155f * expo(0.5f, 2.f, c.decay) * hatLonger(c.decay);
			mulAt = std::exp(-dt / (choked ? 0.003f : tau));
			decAt = c.decay;
			chokedAt = choked;
		}
		// (28/12) Both filters go with Tune: they stood still, so that the six squares moved under them and the
		// hat kept its colour (its centre 1 % over the whole knob). In the middle: as before, to the bit.
		if (c.c1 != c1At || c.tune != tuneAt || sampleRate != srAt) {
			const float r = tuneRatio(c.tune, 7.f);
			gBand = svfG(expo(5000.f, 10000.f, 0.5f) * r, sampleRate);
			// (28/12) TONE moved the band, as TUNE does: the hat did not go darker under the middle (the VCA makes the top
			// again), the closed one went darker over it (centre 10.5, 11.9, 10.9 kHz), and TUNE gave nearly the same thing.
			// The band stands still now and TONE turns the slope: down, the metal from before the high-pass comes through and the
			// top softens; up, the top alone. 8.1, 11.9, 14.7 kHz closed, 6.9, 7.7, 12.7 open. In the middle: as before.
			const float move = std::exp2(0.757f * (c.c1 - 0.5f));
			gHigh = svfG(std::min((open ? 7830.f : 11750.f) * r, 14000.f) * move, sampleRate);  // no higher: nothing is left above
			dark = std::max(0.f, 1.f - 2.f * c.c1);
			bright = std::max(0.f, 2.f * c.c1 - 1.f);
			gSoft = svfG(6000.f, sampleRate);
			gEdge = svfG(12000.f, sampleRate);
			c1At = c.c1;
			tuneAt = c.tune;
			srAt = sampleRate;
		}
		env *= mulAt;
		float metal = bank.step(tuneRatio(c.tune, 7.f) * pitchRatio(c), sampleRate);  // not kept: see Keep, a kept ratio moved the sound
		band.step(metal, gBand, 1.f / 6.05f);
		const float gain = open ? 0.744f * cutGain(env, 0.24f) : 1.275f * fullGain(env, 1.7f);  // the level of before
		const float clipped = vca.step(band.band) * gain * strike;
		high.step(clipped, gHigh, 1.f / 2.5f);
		float y = high.high;
		if (dark > 0.f) {
			soft.step(y, gSoft, 2.f);
			y += 0.5f * dark * (soft.low - y) + 0.45f * dark * dark * clipped;
		}
		else if (bright > 0.f) {
			edge.step(y, gEdge, 2.f);
			y = (1.f - 0.7f * bright) * y + 3.f * bright * edge.high;
		}
		return y;
	}
};

/** Cymbal [SN8 p.13, W].
The six squares through both band-passes of IC3:
  IC3a: R57 82k, R56 560, C13 = C14 6.8 nF -> 3.45 kHz, Q 6.05
  IC3b: R59 82k, R58 560, C15 = C16 3.3 nF -> 7.1 kHz, Q 6.05
each with its own VCA and envelope, the top one fading first; then
  low band  (Q25): C48 = C59 1.5 nF, R124 22k, R127 82k
            fc = 1/(2 pi 1.5n sqrt(22k x 82k)) = 2.5 kHz, Q = sqrt(82/22)/2 = 0.97
  high band (IC5b, gain 1 + R114 39k / R115 39k = 2): C51 = C52 1 nF, R113 =
            R107 18k -> 8.84 kHz, Q = 1/(3 - 2) = 1
Three envelopes [SN8 p.6]: the low band and the high one follow DECAY, a third branch (Q16,
IC5a) is the strike, short whatever the knob. (28/12) It was folded into the high band and the
low band led from the first sample: against sixteen recordings of the machine (four TONE by four
DECAY) the third-octaves were 12 dB off, 3 dB with these levels and times, fitted on them.
c1 = tone (VR4: less of the two long bands), decay 0.7 to 2.8 s in all. */
struct Cymbal808 {
	MetalBank bank;
	Svf lowBand, highBand, highPass, lowPass;
	SwingVca vcaLow, vcaHigh;
	float envLow = 0.f, envHigh = 0.f, envHit = 0.f, strike = 0.f;

	void trigger(float velocity) {
		envLow = envHigh = envHit = 1.f;
		strike = 0.3f + 0.7f * velocity;
	}

	// (corr rythme, C17, G68) As Hat808's: the factors kept while their inputs stand still.
	float decAt = __builtin_nanf(""), srAt = 0.f, mulLow = 1.f, mulHigh = 1.f, mulHit = 1.f;
	float c1At = __builtin_nanf(""), gainLow = 0.f, gainHigh = 0.f, gainHit = 0.f;
	float g3450 = 0.f, g7100 = 0.f, g8840 = 0.f, g2500 = 0.f;
	float tuneAt = __builtin_nanf("");
	float step(const Controls& c, float sampleRate) {
		// (corr rythme, C17) No stop when rung out, as Hat808's (the sound of before to the bit).
		if (c.decay != decAt || sampleRate != srAt) {
			float dt = 1.f / sampleRate;
			float tau = expo(1.39f, 5.43f, c.decay);  // the VCAs let go at 0.6 of it: 0.7 to 2.8 s
			mulLow = std::exp(-dt / tau);
			mulHigh = std::exp(-dt / (0.43f * tau));
			mulHit = std::exp(-dt / 0.08f);
			decAt = c.decay;
		}
		if (c.tune != tuneAt || sampleRate != srAt) {  // (28/12) its filters go with Tune, as Hat808's
			const float r = tuneRatio(c.tune, 7.f);
			g3450 = svfG(3450.f * r, sampleRate);
			g7100 = svfG(7100.f * r, sampleRate);
			g8840 = svfG(8840.f * r, sampleRate);
			g2500 = svfG(2500.f * r, sampleRate);
			tuneAt = c.tune;
			srAt = sampleRate;
		}
		if (c.c1 != c1At) {
			gainLow = expo(0.197f, 0.0343f, c.c1);
			gainHigh = expo(0.407f, 0.0716f, c.c1);
			gainHit = expo(1.274f, 0.7244f, c.c1);
			c1At = c.c1;
		}
		envLow *= mulLow;
		envHigh *= mulHigh;
		envHit *= mulHit;
		float metal = bank.step(tuneRatio(c.tune, 7.f) * pitchRatio(c), sampleRate);  // not kept: see Keep, a kept ratio moved the sound
		lowBand.step(metal, g3450, 1.f / 6.05f);
		highBand.step(metal, g7100, 1.f / 6.05f);
		highPass.step(vcaHigh.step(highBand.band) * (gainHigh * cutGain(envHigh, 0.6f) + gainHit * envHit), g8840, 1.f);
		lowPass.step(vcaLow.step(lowBand.band) * gainLow * cutGain(envLow, 0.6f), g2500, 1.f / 0.97f);
		return 1.05f * strike * (lowPass.high + highPass.high);
	}
};

/** Cowbell [SN8 p.13 and p.6].
Two squares trimmed to periods of 1.85 ms and 1.25 ms (540 and 800 Hz), each
through its swing VCA (Q15, Q14), then R26 / R27 10k and C30 / C31 2.2 nF into
the band-pass of IC2b: a multiple-feedback stage with R25 470k from the output
to the inverting input, C29 3.3 nF from the output to the junction, C28 10 nF
from the junction to the input and R24 2.2k from the junction to ground:
        f0 = 1/(2 pi sqrt(470k x 2.2k x 3.3n x 10n)) = 862 Hz
        Q  = sqrt(470k/2.2k) x sqrt(3.3n x 10n) / 13.3n = 6.3
That settles the disputed centre: neither 1.1 nor 2.6 kHz, the filter sits
just above the upper oscillator and is narrow.
Envelope: C9 0.47 uF charged by the trigger, emptied by the two VCAs (R28 //
R29 = 50k); "a series of R82 and C34 connected in parallel with C9 forms an
envelope having abrupt level decay at the initial trailing edge" [SN8 p.6]:
C9 first shares its charge with C34 1 uF through R82 33k
(33k x 0.32 uF = 10.6 ms, down to 0.47/1.47 = 32 %), then both empty together
(50k x 1.47 uF = 73 ms; the chart's 50 ms is where the VCAs let go). The
VCAs' cut-off level is est.
c1 = detune of the upper oscillator (TM2). (28/12) The VCA is the machine's transistor (SwingVca), the band wider
than the drawing's and higher (1020 Hz, Q 3.5; it was 862, 6.3), the cut-off 5 %: twenty recordings, 106, 312 and 502 ms to -20,
-40 and -60 dB, 125, 277 and 302 here, 67, 145 and 157 before. Their two notes are at 832 and 557 Hz (812 to 848 and 557 to 565
on two units), not at the chart's 800 and 540. */
struct Cowbell808 {
	Square a, b;
	SwingVca vca{10.8f, 0.272f};
	Svf filter;
	float v9 = 0.f, v34 = 0.f;

	void trigger(float velocity) {
		v9 = 0.3f + 0.7f * velocity;
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float load = 81e3f * expo(0.5f, 4.f, c.decay);
		float share = (v9 - v34) / 33e3f;
		v9 -= dt * (share + v9 / load) / 0.47e-6f;
		v34 += dt * share / 1e-6f;
		float env = cutGain(v9, 0.05f);
		float ratio = tuneRatio(c.tune, 7.f) * pitchRatio(c);
		float detune = std::exp2((c.c1 - 0.5f) * 0.25f);
		float x = 0.5f * (a.step(557.f * ratio, sampleRate) + b.step(832.f * ratio * detune, sampleRate));
		filter.step(vca.step(x) * env, svfG(1020.f * ratio, sampleRate), 1.f / 3.47f);
		return 0.45f * filter.band;
	}
};

// ---------------------------------------------------------------------------
// TR-909
// ---------------------------------------------------------------------------

/** The core of the 909's VCOs: an integrator between two comparator
thresholds. The slopes are given in swings (threshold to zero) per second,
one for each direction: 4 f for a symmetrical triangle. The trigger empties
the integrator's capacitor (Q11, Q44...), so every note starts at zero. */
struct TriCore {
	float x = 0.f, dir = 1.f;
	void reset() {
		x = 0.f;
		dir = 1.f;
	}
	float step(float up, float down, float dt) {
		float limit = 1.5f / dt;
		x += dir > 0.f ? std::min(up, limit) * dt : -std::min(down, limit) * dt;
		if (x > 1.f) {
			x = 2.f - x;
			dir = -1.f;
		}
		else if (x < -1.f) {
			x = -2.f - x;
			dir = 1.f;
		}
		return x;
	}
};

/** Op-amp saturation voltage of the 909's comparators (M5218L on +/-15 V):
+/-14 V is the data sheet's typical swing, not a figure of the service notes
(est.). Every 909 oscillator frequency below is inversely proportional to it. */
constexpr float kSat909 = 14.f;

/** Hz per volt of control voltage for a 909 snare / tom VCO: the comparator
thresholds are Vsat x 100k/(100k + 100k), the integrator is 47k and `farads`:
f = Vcv / (4 x Vsat/2 x 47k x C). */
inline float vcoGain909(float farads) {
	return 1.f / (2.f * kSat909 * 47e3f * farads);
}

/** The 909 shapers: the triangle through 10k into two diodes to ground,
loaded by the divider that feeds the VCA (2.2k + 47, or 1.5k + 47 for the
snare's first VCO). Arguments: Thevenin resistance and open-circuit peak. */
inline const DiodeClip& shaperBd909() {
	// +/-4.48 V x 2.247k / 12.247k = 0.82 V behind 10k // 2.247k = 1.835k
	static const DiodeClip clip(1835.f, 0.821f);
	return clip;
}
inline const DiodeClip& shaperWide909() {
	// +/-7 V x 2.247k / 12.247k = 1.284 V behind 1.835k
	static const DiodeClip clip(1835.f, 1.284f);
	return clip;
}
inline const DiodeClip& shaperSnare909() {
	// +/-7 V x 1.547k / 11.547k = 0.938 V behind 10k // 1.547k = 1.34k
	static const DiodeClip clip(1340.f, 0.938f);
	return clip;
}
inline const DiodeClip& clipRim909() {
	// 12k, 12k, 3.3k and the load 12.68k in parallel = 1.82k
	static const DiodeClip clip(1823.f, 12.f);
	return clip;
}
/// (lot 0812C live, ANALYSE_0712 D5) The four clips built now (a module's
/// constructor, the UI thread), not at the first hit of a voice on the audio
/// thread (a tom after a GEN cost FORET 3.2 ms in one sample).
inline void warmShapers() {
	shaperBd909();
	shaperWide909();
	shaperSnare909();
	clipRim909();
}

/** A VCA transistor whose base is fed from the envelope capacitor through a
resistor. (28/12, analog) It let go at 5 % of the charge, all at once: the kick was 20 dB
down after 72 ms and gone at 115. Nineteen recordings of the machine (Ableton's core library, a pack)
hold, then fall in a straight line to -60 dB: full three times over (fullGain), with the
tau of the parts below, the kick is 0.7 dB from them all along, the snare 1.4 to 2.4. */
inline float vcaGain(float env) {
	return fullGain(env, 3.f);
}

/** Bass drum [SN9 p.11].
VCO: IC12a sums +15 V through R27 1.5M and the pitch envelope through R26
330k, feedback R28 150k: Vcv = 1.5 V + 0.4545 x Venv. IC12b / Q10 flip its
sign, IC13a integrates it (R59 47k, C14 33 nF), IC13b compares with
Vsat x R50 47k / (R49 100k + R50 47k) = 4.48 V:
        f = Vcv / (4 x 4.48 x 47k x 33n) = 36 Hz per volt -> 54 Hz at rest
        (50 Hz with an ideal 15 V swing, the figure of [D9])
Pitch envelope (ENV5): C9 0.33 uF (0.22 uF before serial 381500 [SN9 p.7])
charged through D7 and R21 2.2k to about 13 V (est.: 15 V less Q2 and D7 and
the divider), emptied by R57 22k + VR2 100k (TUNE) in parallel with R26:
        tau = 0.33u x (20.6k to 89k) = 6.8 to 29.4 ms
        top: 1.5 + 0.4545 x 13 = 7.4 V -> 267 Hz
The 2.4 ms it is held is the trigger's width [D9].
Shaper: the triangle through R52 10k into D10 / D11, then R53 2.2k + R43 47.
VCA Q12, envelope ENV1: C8 0.33 uF emptied by (VR5 1M + R58 47k) // R54 470k
(R54 is the base resistor): tau = 0.33u x (42.7k to 324k) = 14 to 107 ms,
83.5 ms with the pot in the middle: -20 dB at 0.30 s, as recorded (0.24 to 0.32 s). DECAY
has it in its middle (28/12), and goes further both ways: 7.5 to 170 ms.
Click: a pulse shaped by Q8 / Q9 plus noise, gated by Q6. On ten recordings
of two machines the note starts at the END of the trigger, 2.4 ms after it, in
one step to its top, and the click rides on it: that is where ours begins
(28/12), its three parts fitted on the four ATTACK recordings (0, 3, 6, 10).
Through R46 x C13 (339 Hz) as before, it was 10 to 17 dB short at 4 and 8 kHz.
ATTACK: the machine's 0 to 10 are 0.28 to 0.78 of ours, its middle in the middle.
c1 = tune (length of the pitch envelope, as on the 909), c2 = attack. */
struct Bd909 {
	TriCore osc;
	Noise noise;
	OnePole breathA, breathB, breathHp;
	float time = 10.f, velocity = 0.f;

	void trigger(float v) {
		osc.x = 0.1f;
		osc.dir = 1.f;
		time = 0.f;
		velocity = 0.3f + 0.7f * v;
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		if (time > 8.f)
			return 0.f;
		float pitchTau = expo(0.0068f, 0.0294f, c.c1);
		float pitchEnv = std::exp(-time / pitchTau);
#ifdef FORET_ANALOG_2912
		// The resting voltage climbs back: ten recordings go under the note (47 Hz at 130 ms), then up to 55 at 460; ours stayed at
		// 50. As now at 100 ms, where the note is loud; it stops climbing at 0.5 s (est.: they end there).
		const float rise = 1.f + 0.26f * (0.913f - std::exp(-std::min(time, 0.5f) / 1.1f));
		float cv = 1.5f * tuneRatio(c.tune, 6.f) * pitchRatio(c) * rise + 0.4545f * 13.f * pitchEnv;
#else
		float cv = 1.5f * tuneRatio(c.tune, 6.f) * pitchRatio(c) + 0.4545f * 13.f * pitchEnv;
#endif
		float slope = 4.f * cv / (4.f * kSat909 * (47.f / 147.f) * 47e3f * 33e-9f);
#ifdef FORET_ANALOG_2912
		// Off centre (est.: the offsets of IC13 and Q12): the second harmonic at -30 dB, as recorded, -61 before.
		float body = shaperBd909().shape(1.08f * osc.step(slope, slope, dt) - 0.03f) + 0.06f;
#else
		float body = shaperBd909().shape(osc.step(slope, slope, dt));
#endif
		float amp = vcaGain(std::exp(-time / (c.decay < 0.5f ? expo(0.0075f, 0.93f, c.decay) : expo(0.041f, 0.17f, c.decay))));
		// The click: a thump, the step's own edge, a breath of noise.
		float click = 0.f;
		if (time < 0.03f) {
			float air = breathB.lp(breathA.lp(noise.next(), 4232.f, sampleRate), 4232.f, sampleRate);
			air = breathHp.hp(air, 300.f, sampleRate);
#ifdef FORET_ANALOG_2912
			// The edge rings: half a turn at 3.6 kHz, gone in 0.13 ms.
			click = 0.67f * std::exp(-time / 0.0008f) + expo(0.1f, 4.f, c.c2) * std::exp(-time / 0.000125f) * std::sin(2.f * kPi * 3600.f * time)
				+ expo(0.05f, 0.34f, c.c2) * air * std::exp(-time / 0.00162f);
#else
			click = 0.527f * std::exp(-time / 0.00056f) + expo(0.07f, 2.45f, c.c2) * std::exp(-time / 0.000477f) + expo(0.05f, 0.34f, c.c2) * air * std::exp(-time / 0.00162f);
#endif
			click *= 1.f - std::exp(-time / 0.00002f);
			amp *= 1.f - std::exp(-time / 0.00005f);
		}
		time += dt;
		return velocity * (0.9f * body * amp + click);
	}
};

/** Snare [SN9 p.11 and p.5].
Two VCOs sharing one control voltage (IC35a, and IC35b its inverse: they are
the supply rails of the 4069 inverters that feed the integrators):
  TUNE: R287 100k from +15 V, VR6 10k, R284 10k to ground -> 1.25 to 2.5 V
  VCO-1: R261 47k, C69 10 nF  -> 76 Hz/V  -> 95 to 190 Hz
  VCO-2: R264 47k, C71 6.8 nF -> 112 Hz/V -> 140 to 279 Hz (x1.47)
  (comparators IC37a / IC38a: 100k / 100k, thresholds at Vsat/2)
Pitch bend (ENV1): the trigger charges C66 10 nF through D56 and R247 47k to
about 13.3 V (est.); R248 470k and R249 100k bring 100/570 = 17.5 % of it to
the control voltage, and C66 empties through them: tau = 10n x 570k = 5.7 ms.
At the lowest tuning the note starts 2.7 times too high. The 2 ms it is held
is the trigger's width [D9]; "about 20 ms" in all [SN9 p.5].
Shapers: VCO-1 through R283 10k, D65 / D66, then R288 1.5k + R289 47;
VCO-2 through R305 10k, D69 / D70, then R304 2.2k + R303 47 (so 0.69 of the
level of VCO-1). VCAs: Q50 with C83 0.1 uF x R291 220k = 22 ms (ENV3), Q51
with C82 47 nF x R295 220k = 10.3 ms (ENV2).
Noise: a Sallen-Key low-pass (IC40a: R301 = R300 22k, C81 3.3 nF, C84 220 pF):
        fc = 1/(2 pi 22k sqrt(3.3n x 220p)) = 8.5 kHz, Q = sqrt(3.3n/220p)/2 = 1.94
feeding two paths, both summed by IC39b (SNAPPY):
  - as it is, through C80 22 nF and R299 4.7k (high-pass at 1.54 kHz) into
    Q48, envelope ENV4: C67 0.47 uF emptied by (R254 100k + VR7 500k TONE) //
    R297 220k = 32 to 76 ms, held while C68 6.8 nF x R256 1M = 6.8 ms keeps
    Q42 open
  - high-passed again (IC39a: C75 = C76 2.2 nF, R276 6.8k, R277 47k:
    fc = 1/(2 pi 2.2n sqrt(6.8k x 47k)) = 4.05 kHz, Q = sqrt(47/6.8)/2 = 1.31)
    into Q47, open only while the trigger lasts (ENV5, C73 470 pF); its input
    divider R278 2.2k / R279 47 makes it 2.1 times louder than the other.
The decay control is not on the 909: it stretches every envelope here, the
machine's in the middle (a quarter to twice).
c1 = tone (noise length), c2 = snappy (noise level). */
struct Sd909 {
	TriCore osc1, osc2;
	Noise noise;
	Svf lowPass, highPass;
	OnePole coupling;
#ifdef FORET_ANALOG_2912
	OnePole block;
#endif
	float time = 10.f, velocity = 0.f;

	void trigger(float v) {
		osc1.reset();
		osc2.reset();
		time = 0.f;
		velocity = 0.3f + 0.7f * v;
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		if (time > 4.f)
			return 0.f;
		float tune = lerp(1.25f, 2.5f, c.tune) * pitchRatio(c);
#ifdef FORET_ANALOG_2912
		float bend = time < 0.00119f ? 1.f : std::exp(-(time - 0.00119f) / 0.00731f);
		float cv = tune + 0.185f * (13.3f - tune) * bend;
#else
		float bend = time < 0.002f ? 1.f : std::exp(-(time - 0.002f) / 0.0057f);
		float cv = tune + 0.1754f * (13.3f - tune) * bend;
#endif
		float s1 = 4.f * cv * vcoGain909(10e-9f);
#ifdef FORET_ANALOG_2912
		float s2 = 4.f * cv * vcoGain909(6.8e-9f) * 1.019f;  // 1.5 times VCO-1, as recorded
#else
		float s2 = 4.f * cv * vcoGain909(6.8e-9f);
#endif
		float length = c.decay < 0.5f ? expo(0.25f, 4.f, c.decay) : expo(0.5f, 2.f, c.decay);
#ifdef FORET_ANALOG_2912
		// On the waveform, 45 ms, of three recordings (three tunings): both triangles off centre, and the step of the two VCAs as they
		// open, a thump under 60 Hz which was 15 dB short; then the output's coupling at 8 Hz.
		float body = shaperSnare909().shape(osc1.step(s1, s1, dt) + 0.192f) * vcaGain(std::exp(-time / (0.01363f * length)))
			+ 0.293f * shaperWide909().shape(osc2.step(s2, s2, dt) + 0.27f) * vcaGain(std::exp(-time / (0.01723f * length)))
			+ 0.346f * std::exp(-time / 0.0367f);
		body = block.hp(body, 8.2f, sampleRate);

		lowPass.step(noise.next(), svfG(8490.f, sampleRate), 1.f / 1.552f);
#else
		float body = shaperSnare909().shape(osc1.step(s1, s1, dt)) * vcaGain(std::exp(-time / (0.022f * length)))
			+ 0.69f * shaperWide909().shape(osc2.step(s2, s2, dt)) * vcaGain(std::exp(-time / (0.0103f * length)));

		lowPass.step(noise.next(), svfG(8490.f, sampleRate), 1.f / 1.94f);
#endif
		float pot = 100e3f + 500e3f * c.c1;
		float noiseTau = 0.47e-6f * (pot * 220e3f / (pot + 220e3f)) * length;
#ifdef FORET_ANALOG_2912
		float noiseEnv = time < 0.0086f ? 1.f : vcaGain(std::exp(-(time - 0.0086f) / noiseTau));
		float snares = coupling.hp(lowPass.low, 1232.f, sampleRate) * noiseEnv;
#else
		float noiseEnv = time < 0.0068f ? 1.f : vcaGain(std::exp(-(time - 0.0068f) / noiseTau));
		float snares = coupling.hp(lowPass.low, 1540.f, sampleRate) * noiseEnv;
#endif
		highPass.step(lowPass.low, svfG(4050.f, sampleRate), 1.f / 1.31f);
		float shot = time < 0.003f ? highPass.high : 0.f;
		time += dt;
		// (28/12) 0.5 of the shot, 2.1 before: 5 and 9 dB too much at 4 and 8 kHz in the first 5 ms.
#ifdef FORET_ANALOG_2912
		return velocity * (0.7f * body + 0.6f * c.c2 * (snares + 0.352f * shot));
#else
		return velocity * (0.7f * body + 0.6f * c.c2 * (snares + 0.5f * shot));
#endif
	}
};

/** Tom [SN9 p.11], low tom given; mid and high in the table.
Three VCOs on one pair of rails. The positive rail is the TUNE voltage (R113
68k from +15 V, VR10 10k, R112 10k: 1.70 to 3.41 V); the negative one (IC14b)
is the same plus the pitch envelope, so only one slope of the triangles
speeds up: f = 2 / (1/f+ + 1/f-).
              C (47k)     Hz/V    range (Hz)   envelope
  low  VCO-2  C19 33 nF   23.0    39 - 79      ENV2: C21, C23 0.68 uF
       VCO-1  C18 22 nF   34.5    59 - 118     ENV1: C22 0.22 uF x 470k = 103 ms
       VCO-3  C20 12 nF   63.3    108 - 216    ENV3: C25 56 nF x 470k = 26 ms
  mid  VCO-2  C33 27 nF   28.1    48 - 96      ENV2: C35, C37 0.47 uF
       VCO-1  C32 18 nF   42.2    72 - 144     ENV1: C36 0.15 uF x 470k = 71 ms
       VCO-3  C34 10 nF   76.0    130 - 259    ENV3: C39 56 nF x 470k = 26 ms
  high VCO-2  C102 22 nF  34.5    59 - 118     ENV2: C98, C100 0.47 uF
       VCO-1  C97 15 nF   50.7    86 - 173     ENV1: C99 0.15 uF x 470k = 71 ms
       VCO-3  C103 8.2 nF 92.7    158 - 316    ENV3: C106 47 nF x 470k = 22 ms
So the high tom is the low one a fifth up (x1.5), not an octave.
Pitch envelope (ENV4, the accent voltage gated by the trigger, about 12 V at
full accent, est.): C17 47 nF through R61 470k (22 ms, 100k/470k = 21 % of it)
and C16 0.1 uF through R60 2.2M (220 ms, 4.5 %).
Each VCO through 10k and two diodes, then 2.2k + 47 into its VCA. VCO-2, the
fundamental, has the DECAY pot: C21 is charged by the trigger and emptied by
VR11 500k + R111 56k; it fills C23 through R100 100k, and C23 feeds the base
of Q20 through R109 220k (twice the drive of the other two VCAs, 470k): the
fundamental swells in and outlasts the two upper partials.
Noise (shared TOM NOISE circuit, IC27): R190 22k / C161 4.7 nF (1.54 kHz
low-pass), then C51 = C52 4.7 nF, R191 10k, R192 220k (high-pass at
1/(2 pi 4.7n sqrt(10k x 220k)) = 722 Hz, Q = sqrt(22)/2 = 2.35), gated by Q33
for 100k x C54 4.7 nF = 0.47 ms (2.2 nF before serial 426700 [SN9 p.7]) with
a leak through R194, and added into the VCA of VCO-3: it lasts as long as ENV3.
c1 = color (noise), c2 = bend (accent voltage of the pitch envelope). */
struct Tom909 {
	// Hz per volt of VCO-2, VCO-1, VCO-3; ENV1 and ENV3; the two ENV2 capacitors.
	float gain[3] = {vcoGain909(33e-9f), vcoGain909(22e-9f), vcoGain909(12e-9f)};
	float tau1 = 0.22e-6f * 470e3f, tau3 = 56e-9f * 470e3f, envCap = 0.68e-6f;
	TriCore osc[3];
	Noise noise;
	OnePole noiseLp, dull;
	Svf noiseHp;
	float time = 10.f, velocity = 0.f;
	float charge = 0.f, swell = 0.f;

	void trigger(float v) {
		for (TriCore& o : osc)
			o.reset();
		time = 0.f;
		velocity = 0.3f + 0.7f * v;
		charge = 1.f;
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		if (time > 6.f)
			return 0.f;
		float plus = lerp(1.705f, 3.409f, c.tune) * pitchRatio(c);
		float accent = 12.f * velocity * 2.f * c.c2;
		float minus = plus + accent * (0.0455f * std::exp(-time / 0.22f) + 0.2128f * std::exp(-time / 0.0221f));

		// ENV2: C21 -> R100 -> C23 -> R109 -> base. (28/12) The pot alone was hardly heard (t60 705, 725, 970 ms on the low
		// tom): under its middle it goes further down than the machine's, and the two fixed envelopes follow it, 0.3 to 2.2
		// times (an extension; 225, 725, 1500 ms). The middle is the machine's, as it was.
		float bleed = c.decay < 0.5f ? 306e3f * expo(0.12f, 1.f, 2.f * c.decay) : 56e3f + 500e3f * c.decay;
		float length = c.decay < 0.5f ? expo(0.3f, 1.f, 2.f * c.decay) : expo(1.f, 2.2f, 2.f * c.decay - 1.f);
		float flow = (charge - swell) / 100e3f;
		charge -= dt * (flow + charge / bleed) / envCap;
		// (28/12) It lets go at 2 % (5 % before: the mid and high toms stopped at 0.39 s, recorded 0.53 to
		// 0.8), the two others follow their envelopes: 1.7 to 3.5 dB from the recordings, 21 before.
		swell += dt * (flow - std::max(0.f, swell - 0.02f) / 220e3f) / envCap;
		float env[3] = {
			(470.f / 220.f) * std::max(0.f, swell - 0.02f),
			std::exp(-time / (tau1 * length)),
			std::exp(-time / (tau3 * length)),
		};

		// (28/12) Six recordings, two machines: the three start 8 dB lower than ours did and are there after some 3 ms;
		// the noise 10 to 16 dB darker over 4 kHz. Their shares and these two set on them: 5.0 -> 1.5 dB from the octaves of
		// 0-5, 5-15, 15-40 and 40-100 ms.
		static const float share[3] = {1.f, 1.56f, 1.13f};
		float y = 0.f;
		for (int i = 0; i < 3; i++) {
			float tri = osc[i].step(4.f * gain[i] * plus, 4.f * gain[i] * minus, dt);
			y += share[i] * env[i] * shaperWide909().shape(tri);
		}
		if (time < 0.03f)
			y *= 1.f - 0.97f * std::exp(-time / 0.00294f);
		noiseHp.step(noiseLp.lp(noise.next(), 1540.f, sampleRate), svfG(722.f, sampleRate), 1.f / 2.35f);
		float skin = dull.lp(noiseHp.high, 2580.f, sampleRate) * (std::exp(-time / tau3) + (time < 0.00047f ? 0.6f : 0.f));
		// COLOR goes on to thirteen times the machine's noise (twice before: 1 dB a quarter turn, not heard).
		float color = c.c1 < 0.5f ? 0.34f * c.c1 : expo(0.17f, 2.2f, 2.f * c.c1 - 1.f);
		time += dt;
		return velocity * (0.36f * y + color * skin);
	}
};

/** Rim shot [SN9 p.11].
Three bridged-T struck by the trigger:
  F1 (IC48a): R407 470k, R394 2.2k, C113 = C112 10 nF  -> 495 Hz, Q 7.3
  F2 (IC49a): R414 330k, R411 2.2k, C116 = C115 27 nF  -> 219 Hz, Q 6.1
  F3 (IC49b): R416 470k, R404 2.2k, C118 = C117 4.7 nF -> 1053 Hz, Q 7.3
The schematic notes their swings: 30, 15 and 30 V peak to peak (periods 2,
4.5 and 1 ms). They meet through R408 12k, R415 12k and R417 3.3k (12k before
serial 415300 [SN9 p.7]) on two diodes to ground (D91 / D92): with volts
through kilohms into 0.6 V the mix is clipped almost square, the 1053 Hz
partial first, then the others as it dies. Then the VCA Q65 (C119 47 nF x
R403 1M = 47 ms, charged from the accent) and a Sallen-Key high-pass (IC50b:
C121 = C122 10 nF, R422 22k, R420 220k): fc = 1/(2 pi 10n sqrt(22k x 220k))
= 229 Hz, Q = sqrt(10)/2 = 1.58.
c1 = tone (balance of F1 and F3); decay stretches the three rings. (28/12) Four recordings have the 1053 Hz ring 6 dB
under the 495, not 4 over: that is R417 at 12k, the first units, and it is the middle of TONE now, the 3.3k its end. The 219
as strong as them (est.: 1.14 from the noted 15 V, 2.28 here), one pole at 6 kHz after the diodes (est.). The spectrum is 2 dB
from theirs, 3.7 before. */
struct Rim909 {
	Pulse pulse;
	BridgedT res[3];
	OnePole dull;
	Svf hp;
	float time = 10.f, velocity = 0.f;
	StruckPitch struck;

	void trigger(float v) {
		struck.strike();
		pulse.fire(1.f, 0.0003f);
		time = 0.f;
		velocity = 0.3f + 0.7f * v;
	}

	float step(const Controls& c, float sampleRate) {
		float dt = 1.f / sampleRate;
		float p = pulse.step(dt) * 3.f;
		float ratio = tuneRatio(c.tune, 6.f) * pitchRatio(c);
		float length = expo(0.5f, 2.f, c.decay);
		float drift = struck.drift(pitchRatio(c), p);
		float f1 = res[0].step(p, 495.f * ratio, 7.3f * length, sampleRate, drift);
		float f2 = res[1].step(p, 219.f * ratio, 6.1f * length, sampleRate, drift);
		float f3 = res[2].step(p, 1053.f * ratio, 7.3f * length, sampleRate, drift);
		// Thevenin source on the diodes: 1.823k x (15 V/12k, 15 V/12k, 15 V/12k; 15 V/3.3k at the end of TONE).
		float third = c.c1 < 0.5f ? expo(0.25f, 1.f, 2.f * c.c1) : expo(1.f, 3.64f, 2.f * c.c1 - 1.f);
		float source = 2.28f * (f1 * lerp(1.5f, 0.5f, c.c1) + f2 + f3 * third);
		float clipped = clipRim909().volts(source) * (1.f / 0.6f);
		float env = vcaGain(std::exp(-time / 0.047f));
		if (time < 10.f)
			time += dt;
		hp.step(dull.lp(clipped, 6000.f, sampleRate) * env * velocity, svfG(229.f, sampleRate), 1.f / 1.58f);
		return hp.high;
	}
};

}  // namespace r1000
