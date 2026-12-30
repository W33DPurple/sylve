// Basimilus Iteritas Alter: the voice. Free of <rack.hpp>.
//
// The firmware is closed. This is a clone of behaviour built from what Noise
// Engineering publishes (files in ref/, listed in ref/SOURCES.md):
//   [Alter]   the manual of the Alter (ref/bia_alter_manual_de.txt; the site
//             serves it in German here, the English text is the same as
//             [Alia] for every control)
//   [Alia]    the manual of its successor, which "functions and sounds almost
//             identical to original Basimilus Iteritas Alter"
//             (ref/bia_alia_manual.txt)
//   [BI]      the manual of the 2015 Basimilus Iteritas (ref/bi_original_
//             manual.pdf), with the designer's notes
//   [Plugin]  the manual of the desktop plugin (ref/bi_plugin_manual.txt)
//   [Diagram] the synthesis diagram of the Alter manual
//             (ref/bia_synthesis_diagram.png)
// Each law below says which of these it follows; `(est.)` marks what the
// documents do not give and had to be chosen.
//
// The chain [Alter, Diagram]: six tonal oscillators and one noise oscillator,
// each with its own exponential envelope (ATTACK, DECAY, HARM) -> sum ->
// the ATTACK envelope on the sum -> the "infinifolder" -> a last envelope
// derived from the six oscillator envelopes -> out.
//
// Variable sample rate [Alter, BI]: the hardware runs at a rate that is a
// multiple of the fundamental, so that aliases land on harmonics of the drum.
// Here the voice is computed at an internal rate f1 * 2^m, chosen in
// [kInternalLo, 2 kInternalLo) (est.: the documents give no figure), so that
// one period of oscillator 1 is exactly 2^m internal samples [BI: "a period
// of 65536 samples ... decimated by a different amount depending on the
// octave"]. The internal stream is then low-passed (8th-order Butterworth at
// 0.45 of the host rate) and read at the host rate.
#pragma once
#include "BiaCommon.hpp"  // (FORET copy: Common.hpp of BASIMILUS/src/dsp, renamed; nothing else changed)

namespace bia {

enum Mode { SKIN = 0, LIQUID = 1, METAL = 2 };
enum Range { BASS = 0, ALTO = 1, TREBLE = 2 };

constexpr int kOscs = 6;
constexpr double kC4 = 261.6255653005986;  // 0 V in Rack, A4 = 440 Hz
constexpr double kInternalLo = 96000.0;     // (est.) lowest internal rate
constexpr float kOutVolts = 5.f;            // peak of a full hit (Rack level; [BI] gives +-9 V)

/** What the panel and the jacks ask of one voice, after the CVs have been
added to the knobs (Panel.hpp). Knobs are 0..1 as on the panel. */
struct Controls {
	float pitch = 0.f;   // octaves: knob + V/oct
	float spread = 0.f;
	float harm = 0.f;
	float morph = 0.f;
	float fold = 0.f;
	float attack = 0.5f;
	float decay = 0.5f;
	int mode = SKIN;
	int range = BASS;
};

// ---------------------------------------------------------------------------
// The laws of the controls
// ---------------------------------------------------------------------------

/** Frequency of oscillator 1 before the pitch envelope of LIQUID.
"Each switch position offsets the pitch by two octaves" [Alia]. ALTO is
Rack's standard (0 V = C4), so BASS puts 0 V on C2 and TREBLE on C6 (est.:
where the hardware's 0 V sits is not documented). */
inline double baseHz(float pitchOct, int range) {
	double hz = kC4 * std::pow(2.0, (double) pitchOct + 2.0 * (range - ALTO));
	return hz < 8.0 ? 8.0 : (hz > 16000.0 ? 16000.0 : hz);
}

/** Frequency ratio of oscillator k (0..5) to oscillator 1. SPREAD "adjusts
the intervals between the drum modes from the harmonic series to the prime
series" [BI]; both ends are integer ratios, which is why "spread fully CW or
fully CCW" give a strong harmonic structure [Alter, BI]. The harmonic end
1..6, the prime end 1,3,5,7,11,13 and the straight line between them are
(est.). */
inline double spreadRatio(int k, float spread) {
	static const double harmonic[kOscs] = {1, 2, 3, 4, 5, 6};
	static const double prime[kOscs] = {1, 3, 5, 7, 11, 13};
	return harmonic[k] + (double) spread * (prime[k] - harmonic[k]);
}

/** HARM [Alter, Alia, BI]: "Fully left the tone produced is a single
harmonic tone. From there to the first quarter a second tone fades in. The
remaining turning extends first the decays then the amplitudes of the other
four harmonics." The shape is documented; the numbers are (est.): before
their decays are extended the four upper modes ring at 6 % of the decay
time and 30 % of full level ("modal power that decays quickly" [BI]); the
decays grow from 1/4 to 5/8 of the travel, the amplitudes from 5/8 to the
end. `amp` is the level of each mode, `dec` its decay as a fraction of
DECAY. */
inline void harmLaw(float h, float amp[kOscs], float dec[kOscs]) {
	h = clampf(h, 0.f, 1.f);
	amp[0] = 1.f;
	dec[0] = 1.f;
	amp[1] = clampf(h / 0.25f, 0.f, 1.f);
	dec[1] = 0.8f;  // (est.)
	float fadeIn = clampf((h - 0.25f) / 0.04f, 0.f, 1.f);
	float uDecay = clampf((h - 0.25f) / 0.375f, 0.f, 1.f);
	float uAmp = clampf((h - 0.625f) / 0.375f, 0.f, 1.f);
	for (int k = 2; k < kOscs; k++) {
		float longest = 0.9f - 0.08f * (k - 2);   // higher modes a little shorter (est.)
		dec[k] = 0.06f + (longest - 0.06f) * uDecay;
		amp[k] = fadeIn * (0.3f + 0.7f * uAmp);
	}
}

/** DECAY: time for oscillator 1's envelope to fall by 60 dB, 10 ms to 8 s,
exponential in the knob (est.: the manuals give no times; the long end is
set for the long kicks the owner asked for). */
inline double decaySeconds(float d) {
	return 0.010 * std::pow(800.0, (double) clampf(d, 0.f, 1.f));
}

/** ATTACK right of centre "slows the attack" [Alter]: a linear rise from
0 at dead centre to 0.5 ms just right of it, and 0.5 s fully right (est.). */
inline double attackSeconds(float a) {
	if (a <= 0.5f)
		return 0.0;
	return 0.0005 * std::pow(1000.0, (double) (a - 0.5f) / 0.5);
}

/** ATTACK left of centre: "noise is added" [Alter]. Level of the noise
burst relative to a full hit, 0 at centre to 1 fully left (est.). */
inline float noiseLevel(float a) {
	return a >= 0.5f ? 0.f : (0.5f - a) / 0.5f;
}

/** Decay of the noise burst, longer as ATTACK goes left ("the noise
envelope is also affected by the Attack knob" [Alter]): 3 to 60 ms time
constant (est.). */
inline double noiseTau(float a) {
	return 0.003 * std::pow(20.0, (double) noiseLevel(a));
}

/** FOLD [Alter]: "for the first 3/4 of the range this sets the threshold of
the folder"; in the top quarter "a pulse train based on the signal is mixed
in". Threshold 1 (no folding of a full-scale signal) down to 1/16 at 3/4
(est.), exponential. */
inline float foldThreshold(float f) {
	f = clampf(f, 0.f, 1.f);
	float u = f >= 0.75f ? 1.f : f / 0.75f;
	return std::pow(1.f / 16.f, u);
}
inline float foldPulse(float f) {
	return clampf((f - 0.75f) / 0.25f, 0.f, 1.f);
}

/** The waveform of every oscillator: MORPH "blends through sine, triangle,
saw, and square continuously" [Alter]. All four rise through zero at phase
0; the crossfade between neighbours is linear (est.). */
inline double morphWave(double p, float morph) {
	float m = clampf(morph, 0.f, 1.f) * 3.f;
	int seg = m >= 3.f ? 2 : (int) m;
	double fr = m - seg;
	auto wave = [p](int w) -> double {
		switch (w) {
			case 0: return sin2pi(p);
			case 1: return p < 0.25 ? 4.0 * p : (p < 0.75 ? 2.0 - 4.0 * p : 4.0 * p - 4.0);
			case 2: return p < 0.5 ? 2.0 * p : 2.0 * p - 2.0;
			default: return p < 0.5 ? 1.0 : -1.0;
		}
	};
	if (fr <= 0.0)
		return wave(seg);
	return (1.0 - fr) * wave(seg) + fr * wave(seg + 1);
}

/** The folder [Alter]: "threshold-reflection ... with amplitude compensation
and the ability to dynamically add more fold stages". Reflecting at +-T as
many times as needed is the same as folding into a triangle; dividing by T
is the compensation (a full-scale input stays full scale). */
inline double reflectFold(double x, double t) {
	double u = x / t;
	if (u >= -1.0 && u <= 1.0)
		return u;
	double v = std::fmod(u + 1.0, 4.0);
	if (v < 0.0)
		v += 4.0;
	return v < 2.0 ? v - 1.0 : 3.0 - v;
}

// LIQUID: "six-oscillator additive with pitch envelope" [Alia]. Depth and
// time are not documented (est.): the pitch starts two octaves up and falls
// exponentially, with a time constant of 3 % of the decay time, 3 to 40 ms
// (a long note is in tune within a cent after a quarter of a second).
constexpr double kLiquidOctaves = 2.0;
inline double liquidTau(float d) {
	double t = 0.03 * decaySeconds(d);
	return t < 0.003 ? 0.003 : (t > 0.04 ? 0.04 : t);
}

// METAL: "a pair of 3-operator phase-modulated oscillators" [Alia, Plugin]
// (the diagram of the Alter manual draws one chain of five Lin FM links; the
// text of the later manuals is followed). Oscillators 3 -> 2 -> 1 and
// 6 -> 5 -> 4; 1 and 4 are heard. The depth, half a cycle for a modulator at
// full level, is (est.).
constexpr double kMetalIndex = 0.5;

// The "pop" of dead centre [Alter]: the oscillators start at the top of
// their cycle, so the onset is a step (est.: the documents name the sound,
// not how it is made).
constexpr double kStartPhase = 0.25;

// The pulse train of the top quarter of FOLD: a pulse at each local maximum
// and minimum of the folded signal, falling with a 0.2 ms time constant
// [Alter: "an exponentially decaying pulse at the local minima and maxima"];
// the time constant is (est.).
constexpr double kPulseTau = 0.0002;

// ---------------------------------------------------------------------------
// The voice
// ---------------------------------------------------------------------------
struct Engine {
	// Oscillators and envelopes, at the internal rate
	double phase[kOscs] = {};
	double env[kOscs] = {};
	double noiseEnv = 0.0;
	double attackEnv = 1.0;
	uint32_t lcg = 22222u;
	double pulse = 0.0;
	double prevY[2] = {};
	double pitchEnv = 0.0;  // LIQUID, in octaves above the base pitch
	bool active = false;

	// The variable internal rate and the way back to the host rate
	int octaveShift = 13;    // m: 2^m internal samples per period of oscillator 1
	double internalRate = 0.0;
	Biquad aa[4];
	double designedFor = 0.0;  // internal rate the low pass was designed for
	double tPrev = 0.0, tCur = 0.0;  // times of the last two internal samples, relative to now
	double yPrev = 0.0, yCur = 0.0;

	// Last values, for the lights and the tests
	float lastEnvelope = 0.f;

	// (r4 perf) The laws of the controls, kept while their inputs stay the same.
	struct Laws {
		double liquidMul = 0.0;
		float amp[kOscs] = {}, dec[kOscs] = {};
		double fsI = 0.0, dtI = 0.0, envMul[kOscs] = {}, noiseMul = 0.0, attackStep = 0.0, inc[kOscs] = {};
		double ampSum = 0.0, carrierSum = 0.0, t = 0.0, pulseMix = 0.0, pulseMul = 0.0;
		float nLevel = 0.f;
		// (corr genres, G-15) what the controls alone give (not LIQUID's pitch
		// envelope, which moves every sample): kept apart, the same numbers
		double base = 0.0, t60 = 0.0, noiseTau = 0.0, ta = 0.0, spread[kOscs] = {};
	} L;
	Controls lawKey;
	double lawPitchEnv = 0.0, lawHostRate = 0.0, lawInternalRate = -1.0;
	bool lawsValid = false;

	void reset() {
		*this = Engine();
	}

	/** A hit: STRIKE / TRIG or the HIT button. Everything restarts, so two
	hits with the same settings give the same samples (est.: the hardware's
	behaviour on a retrigger is not documented; a digital voice that restarts
	its tables is the simplest reading). */
	void trigger(const Controls& c) {
		for (int k = 0; k < kOscs; k++) {
			phase[k] = kStartPhase;
			env[k] = 1.0;
		}
		noiseEnv = 1.0;
		attackEnv = attackSeconds(c.attack) > 0.0 ? 0.0 : 1.0;
		lcg = 22222u;
		pulse = 0.0;
		prevY[0] = prevY[1] = 0.0;
		pitchEnv = c.mode == LIQUID ? kLiquidOctaves : 0.0;
		active = true;
	}

	/** One sample at the host rate, in volts. */
	float process(const Controls& c, double hostRate) {
		double hostDt = 1.0 / hostRate;
		if (!active) {
			lastEnvelope = 0.f;
			return 0.f;
		}
		// --- Per host sample: the laws of the controls
		// (2026-11-19, FORET copy, r4 perf) Worked out again only when a control,
		// the pitch envelope, the host rate or the internal rate moved: some
		// twenty pow / exp per host sample (MinGW's x87 libm) made a BIA voice
		// cost 5 to 10 times another voice. Same inputs, same numbers: to the bit.
		// (corr genres, G-15) Two parts: the laws of the controls (worked out when
		// a control or the host rate moves), then those of the rate (when the
		// pitch envelope or the internal rate moves: LIQUID's every sample). The
		// same operations on the same values as before: the same bits.
		const bool ctlMoved = !lawsValid || c.pitch != lawKey.pitch || c.spread != lawKey.spread || c.harm != lawKey.harm || c.fold != lawKey.fold
		                      || c.attack != lawKey.attack || c.decay != lawKey.decay || c.range != lawKey.range || hostRate != lawHostRate;
		if (ctlMoved) {
			if (!lawsValid || c.decay != lawKey.decay || hostRate != lawHostRate)
				L.liquidMul = std::exp(-hostDt / liquidTau(c.decay));
			harmLaw(c.harm, L.amp, L.dec);
			L.base = baseHz(c.pitch, c.range);
			L.t60 = decaySeconds(c.decay);
			L.noiseTau = noiseTau(c.attack);
			L.nLevel = noiseLevel(c.attack);
			L.ta = attackSeconds(c.attack);
			for (int k = 0; k < kOscs; k++)
				L.spread[k] = spreadRatio(k, c.spread);
			L.ampSum = 0.0;
			for (int k = 0; k < kOscs; k++)
				L.ampSum += L.amp[k];
			L.carrierSum = L.amp[0] + L.amp[3];
			L.t = foldThreshold(c.fold);
			L.pulseMix = foldPulse(c.fold);
		}
		if (ctlMoved || pitchEnv != lawPitchEnv || internalRate != lawInternalRate) {
			double f1 = L.base * std::pow(2.0, pitchEnv);
			if (f1 > 20000.0)
				f1 = 20000.0;
			chooseRate(f1);
			L.fsI = internalRate;
			L.dtI = 1.0 / L.fsI;
			for (int k = 0; k < kOscs; k++)
				L.envMul[k] = std::exp(-6.907755 / (L.t60 * L.dec[k] * L.fsI));
			L.noiseMul = std::exp(-L.dtI / L.noiseTau);
			L.attackStep = L.ta > 0.0 ? L.dtI / L.ta : 1.0;
			for (int k = 0; k < kOscs; k++)
				L.inc[k] = L.spread[k] / (double) (1 << octaveShift);
			L.pulseMul = std::exp(-L.dtI / kPulseTau);
			lawKey = c;
			lawPitchEnv = pitchEnv;
			lawHostRate = hostRate;
			lawInternalRate = internalRate;
			lawsValid = true;
		}
		const float* amp = L.amp;
		const double fsI = L.fsI, dtI = L.dtI;
		const double* envMul = L.envMul;
		const double noiseMul = L.noiseMul;
		const float nLevel = L.nLevel;
		const double attackStep = L.attackStep;
		const double* inc = L.inc;
		const double ampSum = L.ampSum, carrierSum = L.carrierSum, t = L.t, pulseMix = L.pulseMix, pulseMul = L.pulseMul;
		if (std::fabs(fsI - designedFor) > 0.002 * fsI)
			designFilter(fsI, hostRate);

		// --- The internal samples that fall before this host instant
		tPrev -= hostDt;
		tCur -= hostDt;
		double envelope = lastEnvelope;  // (an2212 moteurs) no internal sample in this host one (above 82 kHz): the last one's
		bool moved = false;
		while (tCur < 0.0) {
			moved = true;
			// Oscillators
			double s;
			if (c.mode == METAL) {
				double m3 = amp[2] * env[2] * morphWave(phase[2], c.morph);
				double w2 = morphWave(wrap01(phase[1] + kMetalIndex * m3), c.morph);
				double m2 = amp[1] * env[1] * w2;
				double w1 = morphWave(wrap01(phase[0] + kMetalIndex * m2), c.morph);
				double m6 = amp[5] * env[5] * morphWave(phase[5], c.morph);
				double w5 = morphWave(wrap01(phase[4] + kMetalIndex * m6), c.morph);
				double m5 = amp[4] * env[4] * w5;
				double w4 = morphWave(wrap01(phase[3] + kMetalIndex * m5), c.morph);
				s = (amp[0] * env[0] * w1 + amp[3] * env[3] * w4) / carrierSum;
			}
			else {
				s = 0.0;
				for (int k = 0; k < kOscs; k++)
					if (amp[k] > 0.f)
						s += amp[k] * env[k] * morphWave(phase[k], c.morph);
				s /= ampSum;
			}
			// The envelope "derived from the overall shape of the six
			// oscillator envelopes" [Alter]: their mean, weighted by level.
			double e = 0.0;
			for (int k = 0; k < kOscs; k++)
				e += amp[k] * env[k];
			e /= ampSum;
			envelope = e;
			// Noise: a linear congruential generator [BI], at the internal
			// rate, so its colour follows the pitch as on the hardware
			// ("decimated by octave similar to the waveform oscillators").
			lcg = lcg * 1664525u + 1013904223u;
			double noise = (double) (int32_t) lcg * (1.0 / 2147483648.0);
			s = (s + nLevel * noiseEnv * noise) / (1.0 + 0.5 * nLevel);
			// The ATTACK envelope on the sum [Alter]
			double x = s * attackEnv;
			// The folder, then the pulse train
			double y = c.fold > 0.f ? reflectFold(x, t) : x;
			if (pulseMix > 0.0) {
				if ((prevY[0] - prevY[1]) * (y - prevY[0]) < 0.0)
					pulse = prevY[0] >= 0.0 ? 1.0 : -1.0;
				prevY[1] = prevY[0];
				prevY[0] = y;
				y = (y + pulseMix * pulse) / (1.0 + pulseMix);
				pulse *= pulseMul;
			}
			// The last envelope gives back "the dynamics lost by folding"
			// [Alter]. The folder raised the signal by up to 1/T; scaling by
			// max(E, T) puts the overall shape back where folding flattened
			// it and leaves an unfolded signal untouched (est.: the reading
			// of "re-apply the overall envelope" that keeps FOLD at zero
			// transparent).
			double out = y * (e > t ? e : t);
			// Back to the host rate: low pass at the internal rate
			for (int i = 0; i < 4; i++)
				out = aa[i].process(out);
			tPrev = tCur;
			yPrev = yCur;
			tCur += dtI;
			yCur = out;
			// Advance
			for (int k = 0; k < kOscs; k++) {
				phase[k] = wrap01(phase[k] + inc[k]);
				env[k] *= envMul[k];
			}
			noiseEnv *= noiseMul;
			attackEnv = attackEnv + attackStep >= 1.0 ? 1.0 : attackEnv + attackStep;
		}
		// LIQUID's pitch envelope, at the host rate
		if (pitchEnv > 0.0)
			pitchEnv *= L.liquidMul;
		lastEnvelope = (float) envelope;
		double frac = (0.0 - tPrev) / (tCur - tPrev);
		float result = (float) ((yPrev + frac * (yCur - yPrev)) * kOutVolts);
		// End of the hit: below -100 dB, and the noise burst gone
		// (an2212 moteurs) judged on an internal sample only: at 96 kHz the first host
		// sample without one ended the hit (BIA LIQUID: 7 ms for 445).
		if (moved && envelope < 1e-5 && noiseEnv * nLevel < 1e-5 && attackEnv >= 1.0)
			finish();
		return std::isfinite(result) ? result : 0.f;
	}

	/** The internal rate: f1 times a power of two, kept while it stays
	within 15 % of the window, so that it does not jump back and forth. */
	void chooseRate(double f1) {
		double r = f1 * (double) (1 << octaveShift);
		if (internalRate == 0.0 || r < kInternalLo * 0.85 || r >= 2.0 * kInternalLo * 1.15) {
			int m = (int) std::ceil(std::log2(kInternalLo / f1));
			octaveShift = clampi(m, 1, 24);
			r = f1 * (double) (1 << octaveShift);
		}
		internalRate = r;
	}

	void designFilter(double fsI, double hostRate) {
		double fc = 0.45 * (hostRate < fsI ? hostRate : fsI);
		// Q of the four sections of an 8th-order Butterworth
		static const double q[4] = {0.50979558, 0.60134489, 0.89997622, 2.56291545};
		for (int i = 0; i < 4; i++)
			aa[i].lowpass(fc, fsI, q[i]);
		designedFor = fsI;
	}

	void finish() {
		active = false;
		for (int i = 0; i < 4; i++)
			aa[i].reset();
		tPrev = tCur = 0.0;
		yPrev = yCur = 0.0;
		designedFor = 0.0;
		internalRate = 0.0;
	}
};

}  // namespace bia
