// The engine of the QPAS (Make Noise, Quad Peak Animation System): a
// stereo-input VCA and four state-variable filter cores, two per side,
// sharing FREQ and Q and spread apart by the RADIATE of their side. Free of
// <rack.hpp>: the tests and the renders build it with the host compiler.
//
// Sources (ref/SOURCES.md):
//   [Manual] the QPAS manual (Make Noise, Tony Rolando and Walker Farrell)
//   [Maker]  the designer's notes on the product page (Tony Rolando)
//   [SOS]    the Sound On Sound review
//   [SL]     the Schneidersladen product text (from Make Noise's dealer notes)
//   [Loopop] the Loopop review page
// No schematic of the QPAS is published, and no measurement of its curves was
// found: the structure follows what these sources say, and every number not
// written there is an estimate, marked "(est.)".
//
// What is documented and followed:
//   - four identical analog state-variable cores, 12 dB/oct, LP, BP and HP
//     taken from each [Manual] [Maker]; a single FREQ and a single Q for the
//     four [Manual]; direct coupled [Manual];
//   - Q "feeds the Band Pass outputs back into the filters' inputs"; "zero"
//     resonance around 9:00, negative resonance (the peaks attenuated) fully
//     counter-clockwise [Manual]; "by design the QPAS will not self
//     oscillate", high Q is "under damped, excitable, and ring[s] by gate or
//     trigger" [Maker] [SOS] [SL]; at high Q "a bit of crunch, depending on
//     the input levels" [SOS];
//   - RADIATE-L and -R each spread the two peaks of their side, fully
//     counter-clockwise the simpler sound with the peaks together [Manual
//     patch "Pings"]; RADIATE "offsets the Left and Right sides from the
//     Center Cutoff Frequency ... while simultaneously moving the two peaks
//     in the associated channel away from each other" [Maker];
//   - the input VCA: exponential, pre-filter, "with gain", a combo pot that
//     attenuates the CV when one is patched [Manual] [Maker];
//   - the !!¡¡ inputs: "Each !!¡¡ input affects two of the peaks, one per
//     pair"; gates, clocks or audio; "accent", "spurious damped
//     oscillations", sidebands at audio rate [Manual] [Maker]; "signals above
//     a certain threshold seem to fire off little frequency pings" [SOS];
//   - Smile Pass: taps of the cores added and subtracted, something "that
//     could not be achieved by mixing the existing LP, BP and HP outputs",
//     keeping the bottom and the top of the spectrum, of relatively constant
//     amplitude whatever the cutoff, close to a peak or a notch, and its two
//     outputs not normalled "to avoid phase cancellation" [Maker] [Manual]
//     [SOS]. Which taps is not published: see smilePass() below (est.).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace qpas {

constexpr double kPi = 3.14159265358979323846;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** What comes from a cable: anything, including NaN. */
inline float sanitize(float v, float limit = 12.f) {
	if (!std::isfinite(v))
		return 0.f;
	return clampf(v, -limit, limit);
}

/** A soft limit, exactly linear up to 3/4 of `limit`, that bends above and
never passes it: an op-amp output running into its supply. (From
THREESISTERS/src/dsp/Sisters.hpp of this repository.) */
inline float rail(float x, float limit) {
	const float knee = 0.75f * limit, room = limit - knee;
	float a = std::fabs(x);
	if (a <= knee)
		return x;
	float y = knee + room * std::tanh((a - knee) / room);
	return x < 0.f ? -y : y;
}

// ---------------------------------------------------------------------------
// The laws of the controls
// ---------------------------------------------------------------------------

/** FREQ. The range is not published (est.): 10.5 octaves over the travel,
linear in octaves (the response is "highly exponential" [Maker]), noon on
C5, so 13.7 Hz to 19.9 kHz. The CV inputs are not documented as 1 V/oct;
the reviewer found "1V/Oct control isn't really possible but you can get
close at some settings" [SOS], which the spreading of the peaks explains.
Here FREQ2 is 1 V/oct, and FREQ1 too with its attenuverter fully clockwise
(est.), so that a sequenced FREQ plays in tune with the rack. */
constexpr float kNoonHz = 523.2511f;
constexpr float kFreqOctaves = 10.5f;
constexpr float kOctavesPerVolt = 1.f;

inline float freqOctaves(float knob) {
	return (knob - 0.5f) * kFreqOctaves;
}

/** Make Noise CV inputs take 0 to 8 V for a full sweep (est.: the house
convention, e.g. MATHS and the Optomix; the QPAS manual gives no range).
Q, RADIATE and LEVEL CVs use it. */
constexpr float kFullCvVolts = 8.f;

/** RADIATE. Fully counter-clockwise the two peaks of the side sit on FREQ
[Manual]; clockwise, peak A goes down and peak B goes up, B faster, so that
the side's centre leaves FREQ while its peaks part [Maker]. The amounts are
not published (est.): fully clockwise A is 1 octave under FREQ and B 2
octaves over it, a ratio of 8 between the peaks, wide enough for the first
two formants of a vowel ("primitive formants" [Maker]). The CV adds through
its attenuverter; the sum may leave the knob's range a little, and below
zero the peaks cross (est.). */
constexpr float kRadiateDown = 1.f;
constexpr float kRadiateUp = 2.f;

inline float radiatePosition(float knob, float att, float cv) {
	return clampf(knob + att * cv / kFullCvVolts, -0.5f, 1.5f);
}

/** Q. The knob plus its CV through the attenuverter, clamped to the travel
of the knob: whatever the CV, the cores never oscillate [Maker]. */
inline float qPosition(float knob, float att, float cv) {
	return clampf(knob + att * cv / kFullCvVolts, 0.f, 1.f);
}

/** The damping k = 1/Q of each core for a position of Q. [Manual]: "zero"
resonance around 9:00, that is 1/5 of the 300-degree travel; taken as the
flat Butterworth point, k = sqrt 2 (est.). Counter-clockwise of it,
"negative resonance": the damping grows to 5 at the stop, where the LP and
HP outputs are 14 dB down at the cutoff and the band-pass is wide and low
(est.). Clockwise, the damping falls exponentially to 1/40 (Q = 40) at the
stop: under-damped and ringing [Maker], never oscillating (est.: the value;
a 100 Hz ping then rings for about a quarter of a second, a 1 kHz ping for
25 ms). The reviewer's "creamy sweet spot in the first 40 percent" [SOS]
falls under Q = 2.3 with this law. */
constexpr float kZeroQPosition = 0.2f;
constexpr float kZeroDamping = 1.41421356f;
constexpr float kNegDamping = 5.f;
constexpr float kMinDamping = 1.f / 40.f;

inline float damping(float q) {
	if (q <= kZeroQPosition)
		return kZeroDamping * std::pow(kNegDamping / kZeroDamping, 1.f - q / kZeroQPosition);
	return kZeroDamping * std::pow(kMinDamping / kZeroDamping, (q - kZeroQPosition) / (1.f - kZeroQPosition));
}

/** LEVEL, the exponential VCA before the cores [Manual] [Maker]. The combo
pot: unpatched, the knob is the level; patched, it scales the CV, 8 V being
the full level (est.). The response is exponential [Manual]: 60 dB over the
travel, +6 dB at the stop ("pre-filter with gain" [Maker]), so unity at
0.9 of the travel; a short fade under 5 % closes it completely (est.: the
range and the gain). */
constexpr float kLevelRangeDb = 60.f;
constexpr float kLevelMaxGain = 2.f;
constexpr float kUnityLevel = 1.f - 20.f * 0.30103f / kLevelRangeDb;  // 0.9

inline float levelControl(float knob, bool cvPatched, float cv) {
	return cvPatched ? knob * clampf(cv / kFullCvVolts, 0.f, 1.f) : knob;
}

inline float levelGain(float c) {
	if (c <= 0.f)
		return 0.f;
	float g = kLevelMaxGain * std::pow(10.f, -kLevelRangeDb * (1.f - c) / 20.f);
	return c < 0.05f ? g * c / 0.05f : g;
}

// ---------------------------------------------------------------------------
// The !!¡¡ inputs
// ---------------------------------------------------------------------------

/** What a !!¡¡ input does is "intentionally mysterious" [Maker]. The sources
give its effects, not its circuit: gates "accent particular moments in time
or even cause spurious damped oscillations", audio "create[s] sidebands"
or "decimate[s] the peaks with quasi aliasing, resulting in low digital
tech crunch" [Maker]; "above a certain threshold" signals "fire off little
frequency pings" [SOS]. Built here from those effects (est., all of it):
  - a comparator (on above 1.5 V, off under 0.7 V) whose rising edge drops
    a short pulse into the input of its two cores: the ping, ringing at
    their cutoffs with the decay Q sets;
  - while the comparator is on, its cores are accented: a third of an
    octave higher and their damping halved. At audio rate this hard
    switching gives the crunchy sidebands;
  - the signal itself also moves the cutoff of its cores, 0.15 octave per
    volt, for the smooth sidebands of audio-rate FM.
The left !!¡¡ acts on peak A of both sides, the right one on peak B ("one
per pair" [Manual]). */
constexpr float kBangOn = 1.5f, kBangOff = 0.7f;
constexpr float kPingVolts = 6.f;
constexpr float kPingSeconds = 0.0003f;
constexpr float kAccentOctaves = 1.f / 3.f;
constexpr float kAccentDamping = 0.5f;
constexpr float kBangFmOctavesPerVolt = 0.15f;

struct Bang {
	bool high = false;
	int pulse = 0;  // samples of ping left

	void reset() {
		high = false;
		pulse = 0;
	}

	/** Advances one sample; returns the ping voltage to add to the cores. */
	float process(float v, int pulseSamples) {
		if (!high && v > kBangOn) {
			high = true;
			pulse = pulseSamples;
		}
		else if (high && v < kBangOff)
			high = false;
		if (pulse > 0) {
			pulse--;
			return kPingVolts;
		}
		return 0.f;
	}
};

// ---------------------------------------------------------------------------
// One filter core
// ---------------------------------------------------------------------------

/** A 2-pole state-variable filter (LP, BP and HP from one input), with the
trapezoidal integration of A. Simper (Cytomic, "Linear Trapezoidal
Integrated SVF", 2013), written from the equations, as in
THREESISTERS/src/dsp/Sisters.hpp of this repository.

The analog core runs into its supplies when a loud input meets a high Q
("crunch, depending on the input levels" [SOS]): here the two integrator
states are softly railed at 10 V (est.), which flattens the top of a big
resonance and lowers the effective Q while it lasts, and cannot make the
filter unstable. Below that the core is linear ("clean resonance"
[Maker]). */
constexpr float kStateVolts = 10.f;

struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float lp = 0.f, bp = 0.f, hp = 0.f;

	void reset() {
		ic1 = ic2 = lp = bp = hp = 0.f;
	}

	/** `g` is tan(pi f / fs), `k` the damping. */
	void process(float x, float g, float k) {
		float a1 = 1.f / (1.f + g * (g + k));
		float a2 = g * a1;
		float a3 = g * a2;
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = rail(2.f * v1 - ic1, kStateVolts);
		ic2 = rail(2.f * v2 - ic2, kStateVolts);
		bp = v1;
		lp = v2;
		hp = x - k * v1 - v2;
	}
};

// ---------------------------------------------------------------------------
// The module
// ---------------------------------------------------------------------------

/** The panel's controls as the knobs read: 0..1, the attenuverters -1..1. */
struct Controls {
	float freq = 0.5f;
	float q = kZeroQPosition;
	float radiateL = 0.f, radiateR = 0.f;
	float level = kUnityLevel;
	float freq1Att = 0.f, qAtt = 0.f, radiateLAtt = 0.f, radiateRAtt = 0.f;
};

/** The voltages at the jacks, and which of the normalled ones are patched
[Manual]: R IN is normalled to L(MONO) IN, the RADIATE-R CV to the
RADIATE-L CV; LEVEL CV switches the combo pot to an attenuator. */
struct Inputs {
	float inL = 0.f, inR = 0.f;
	bool inRPatched = false;
	float level = 0.f;
	bool levelPatched = false;
	float freq1 = 0.f, freq2 = 0.f;
	float radiateL = 0.f, radiateR = 0.f;
	bool radiateRPatched = false;
	float q = 0.f;
	float bangL = 0.f, bangR = 0.f;
};

/** The eight outputs, [0] left and [1] right, before the normalling of the
left outputs (see normalLeft). */
struct Outputs {
	float lp[2] = {0.f, 0.f};
	float bp[2] = {0.f, 0.f};
	float hp[2] = {0.f, 0.f};
	float sp[2] = {0.f, 0.f};
};

/** The outputs of a filter type are normalled [Manual]: with nothing in the
right jack, the left one carries all four peaks; with a cable in the right
jack the left carries the two left peaks. The mix of four is the average of
the two sides, so the level stays (est.). Smile Pass is not normalled. */
inline float normalLeft(float left, float right, bool rightPatched) {
	return rightPatched ? left : 0.5f * (left + right);
}

/** Smile Pass, from the cores of one side (est.: the taps are not
published; the maker "experimented with adding and subtracting different
combinations of taps" [Maker]). The low-pass of the lower core minus the
high-pass of the upper core:
  - the bottom of the spectrum passes through the one and the top through
    the other, whatever the cutoff, so the level stays nearly constant
    through a sweep [Manual] and neither end is lost [Maker];
  - between the two cutoffs both taps are nearly negative real (each is
    past its own cutoff), so the difference cancels where they are equal,
    at the geometric middle: a notch between two resonant shoulders (about
    -20 dB at 70 % of Q, deeper as Q rises), the "notch" of [SOS], which
    moves like a phaser's when RADIATE or FREQ move (a consequence of the
    estimate; dealers' texts seen in a search called it phaser-like, none
    saved);
  - with RADIATE at zero the two cores coincide and LP - HP is
    (1 - s^2)/(s^2 + k s + 1): flat at both ends with a peak of 2/k at
    FREQ. A peak with the peaks together, a notch with them apart: "close
    to a peak or notch filter depending on how you use it" [SOS].
The top of the spectrum comes out inverted against the bottom, which is
why summing it with another output cancels ("to avoid phase cancellation"
the SP outputs are not normalled [Manual]). One core's low-pass and
another's high-pass cannot be made from the LP, BP and HP outputs, which sum
the cores [Maker]. When a CV pushes RADIATE below zero the cores cross, and
the taps follow the order of the cutoffs: the topology changes with the
frequencies [Manual]. */
inline float smilePass(const Svf& a, float gA, const Svf& b, float gB) {
	return gA <= gB ? a.lp - b.hp : b.lp - a.hp;
}

/** Output stage: rails of the op-amps (est.: +/-12 V supplies). */
constexpr float kRailVolts = 11.f;
/** The input stage clips softly when the VCA's gain overdrives it (est.). */
constexpr float kInputRailVolts = 11.f;

/** One channel of the module: four cores, two !!¡¡ detectors. */
struct Channel {
	Svf la, lb, ra, rb;
	Bang bangL, bangR;
	float sampleRate = 48000.f;
	float maxHz = 0.45f * 48000.f;
	int pulseSamples = 14;
	// The knobs, smoothed so that a stepped controller (an encoder of the
	// Push) does not click (est.: 2 ms).
	Controls s;
	float smooth = 0.f;
	bool primed = false;

	void setSampleRate(float sr) {
		sampleRate = sr;
		maxHz = 0.45f * sr;
		smooth = 1.f - std::exp(-1.f / (0.002f * sr));
		pulseSamples = std::max(1, (int) std::lround(kPingSeconds * sr));
	}

	void reset() {
		la.reset();
		lb.reset();
		ra.reset();
		rb.reset();
		bangL.reset();
		bangR.reset();
		primed = false;
	}

	/** tan(pi f / fs) for a cutoff in octaves from kNoonHz. */
	float coefficient(float octaves) {
		float hz = kNoonHz * std::exp2(clampf(octaves, -14.f, 8.f));
		hz = clampf(hz, 1.f, maxHz);
		return std::tan((float) kPi * hz / sampleRate);
	}

	void follow(const Controls& c) {
		if (!primed) {
			s = c;
			primed = true;
			return;
		}
		auto f = [&](float& v, float to) { v += (to - v) * smooth; };
		f(s.freq, c.freq);
		f(s.q, c.q);
		f(s.radiateL, c.radiateL);
		f(s.radiateR, c.radiateR);
		f(s.level, c.level);
		f(s.freq1Att, c.freq1Att);
		f(s.qAtt, c.qAtt);
		f(s.radiateLAtt, c.radiateLAtt);
		f(s.radiateRAtt, c.radiateRAtt);
	}

	void process(const Controls& c, const Inputs& in, Outputs& out) {
		follow(c);

		// Cutoff: FREQ + FREQ1 through its attenuverter + FREQ2 [Manual].
		float centre = freqOctaves(s.freq) + s.freq1Att * sanitize(in.freq1) * kOctavesPerVolt + sanitize(in.freq2) * kOctavesPerVolt;
		// RADIATE: the right CV jack is normalled to the left one [Manual].
		float cvL = sanitize(in.radiateL);
		float cvR = in.radiateRPatched ? sanitize(in.radiateR) : cvL;
		float rL = radiatePosition(s.radiateL, s.radiateLAtt, cvL);
		float rR = radiatePosition(s.radiateR, s.radiateRAtt, cvR);
		float k = damping(qPosition(s.q, s.qAtt, sanitize(in.q)));

		// !!¡¡: left on the A peaks, right on the B peaks.
		float bL = sanitize(in.bangL), bR = sanitize(in.bangR);
		float pingA = bangL.process(bL, pulseSamples);
		float pingB = bangR.process(bR, pulseSamples);
		float modA = bL * kBangFmOctavesPerVolt + (bangL.high ? kAccentOctaves : 0.f);
		float modB = bR * kBangFmOctavesPerVolt + (bangR.high ? kAccentOctaves : 0.f);
		float kA = bangL.high ? k * kAccentDamping : k;
		float kB = bangR.high ? k * kAccentDamping : k;

		float gLA = coefficient(centre - kRadiateDown * rL + modA);
		float gLB = coefficient(centre + kRadiateUp * rL + modB);
		float gRA = coefficient(centre - kRadiateDown * rR + modA);
		float gRB = coefficient(centre + kRadiateUp * rR + modB);

		// The VCA before the cores; R IN normalled to L(MONO) IN [Manual].
		float gain = levelGain(levelControl(s.level, in.levelPatched, sanitize(in.level)));
		float xL = sanitize(in.inL);
		float xR = in.inRPatched ? sanitize(in.inR) : xL;
		xL = rail(gain * xL, kInputRailVolts);
		xR = rail(gain * xR, kInputRailVolts);

		la.process(xL + pingA, gLA, kA);
		lb.process(xL + pingB, gLB, kB);
		ra.process(xR + pingA, gRA, kA);
		rb.process(xR + pingB, gRB, kB);

		// Each output of a pair carries two peaks [Manual], averaged so
		// that the pass band stays at unity (est.).
		out.lp[0] = rail(0.5f * (la.lp + lb.lp), kRailVolts);
		out.lp[1] = rail(0.5f * (ra.lp + rb.lp), kRailVolts);
		out.bp[0] = rail(0.5f * (la.bp + lb.bp), kRailVolts);
		out.bp[1] = rail(0.5f * (ra.bp + rb.bp), kRailVolts);
		out.hp[0] = rail(0.5f * (la.hp + lb.hp), kRailVolts);
		out.hp[1] = rail(0.5f * (ra.hp + rb.hp), kRailVolts);
		out.sp[0] = rail(smilePass(la, gLA, lb, gLB), kRailVolts);
		out.sp[1] = rail(smilePass(ra, gRA, rb, gRB), kRailVolts);

		if (!std::isfinite(out.lp[0] + out.lp[1] + out.hp[0] + out.hp[1])) {
			reset();
			out = Outputs();
		}
	}
};

}  // namespace qpas
