// The engine of Three Sisters (Mannequins / Whimsical Raps): three filter
// blocks, LOW, CENTRE and HIGH, each made of two state-variable filters in
// series, tied together by FREQ, SPAN and QUALITY. Free of <rack.hpp>: the
// tests and the renders build it with the host compiler.
//
// Sources (ref/SOURCES.md):
//   [Map]   the maker's technical map (block diagrams, laws, spectrograms)
//   [Guide] the user guide of the first edition
//   [Demo]  the maker's Desmos demo linked from the map (the FREQ/SPAN laws)
//   [Lines] the llllllll.co thread on the module, with the maker's answers
//   [Mix]   the maker's excerpt of the ALL OUT schematic (llllllll.co)
//   [Panel] the FREQ legend of the front panel (16, 100, 600, 3k, 16k)
// "(est.)" marks what no source gives and had to be estimated.
//
// What is followed, block by block ([Map], "LOW / HIGH / CENTRE Filter
// Block" and their diagrams):
//   LOW     in = LOW IN + ALL IN; SVF1 at CF_LOW; its LP feeds SVF2 at
//           CF_LOW; crossover takes SVF2 LP (24 dB/oct low-pass), formant
//           takes SVF2 HP (12 dB/oct band-pass). The !Q VCA adds SVF1 HP.
//   HIGH    the mirror: SVF1 HP feeds SVF2 at CF_HIGH; crossover takes SVF2
//           HP, formant SVF2 LP. The !Q VCA adds SVF1 LP.
//   CENTRE  SVF1 HP feeds SVF2 LP always; crossover puts SVF1 at CF_LOW and
//           SVF2 at CF_HIGH, formant puts both at CF_CENTRE. The !Q VCA adds
//           SVF1 LP + SVF2 HP.
//   ALL OUT the sum of the three outputs at unity ([Mix]: 30k in, 30k
//           feedback), clipping near +/-11.5 V ([Mix], the maker).
// QUALITY drives the resonance of all six SVFs at once ([Map] diagrams).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sisters {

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
never passes it: an op-amp output running into its supply. */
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

/** FREQ. The pots are 10k linear ([Lines] #277, the maker) and the input is
1 V/oct ([Map]), so the knob is linear in octaves. The panel legend puts 16,
100, 600, 3k and 16k at 8, 10, 12, 2 and 4 o'clock [Panel]: a straight line
through those five points in octaves gives 2.485 octaves per 60 degrees
(12.4 octaves over the 300 degrees of the knob, 7 Hz to 40 kHz) and 540 Hz at
noon. Noon is put on C5 (523.25 Hz, 0.05 octave from the fit) so that the
module is in tune with the rack: with FREQ at noon and 0 V at V/8, a
self-oscillating LOW plays C5, and each volt is an octave. (est.: the fit of
the legend; the knob of a real unit is wherever its owner tuned it.) */
constexpr float kNoonHz = 523.2511f;
constexpr float kFreqOctaves = 12.425f;

/** The cutoff of FREQ alone, in octaves from kNoonHz. */
inline float freqOctaves(float knob) {
	return (knob - 0.5f) * kFreqOctaves;
}

/** SPAN. [Demo]: the SPAN knob, as a voltage from -5 to +5 V, gives
s = (span+5)/10*6 - 1.5 in the units where the FREQ knob covers 8; CF_LOW =
FREQ - s, CF_HIGH = FREQ + s ([Map] "FREQ and SPAN"). LOW and HIGH therefore
cross at a quarter of the travel, about 9:30, as owners measured ([Lines]:
"the low and high basically align with center at about 9:30"; [Map]: "when
SPAN is CCW of 10:00" the CENTRE band closes). With the FREQ knob covering
12.4 octaves, one unit is 1.553 octaves: SPAN goes from -2.3 octaves (LOW and
HIGH crossed: "the two outliers pass through the CENTRE and slightly
overlap", [Guide]) to +7.0 octaves each side. The SPAN jack adds to the knob
as a voltage ([Map]: "The FREQ and SPAN CV jacks are added to the
corresponding knobs"), 0.93 octave per volt. (est.: the [Demo] is drawn to
illustrate, its ratio of ranges is taken as the module's; the ratio agrees
with the [Map] SPAN spectrogram, where the full SPAN sweep moves HIGH by
about 0.6 of what the full FREQ sweep moves LOW.) */
constexpr float kSpanUnitOctaves = kFreqOctaves / 8.f;

inline float spanOctaves(float knob, float cv) {
	float volts = knob * 10.f - 5.f + cv;
	return ((volts + 5.f) / 10.f * 6.f - 1.5f) * kSpanUnitOctaves;
}

/** FM: the jack through the grey attenuverter, added to FREQ ([Map]). Its
depth is not documented: 1 V/oct with the attenuverter fully clockwise,
inverted fully counter-clockwise (est.). */
constexpr float kFmOctavesPerVolt = 1.f;

/** QUALITY: the knob plus its jack, where +/-5 V sweeps the whole travel
when the knob is at noon ([Map] "QUALITY: Resonance"). Returns 0..1. */
inline float qualityPosition(float knob, float cv) {
	return clampf(knob + cv / 10.f, 0.f, 1.f);
}

/** Damping of each SVF (2/Q; 1/Q is the gain of BP at the cutoff) for a
QUALITY position. At and below noon the resonance is at its minimum ([Map]:
"With QUALITY at noon, resonance is at its minimum"); that minimum is taken
as Q = 0.707 (est.: two Butterworth sections in series make the Linkwitz-
Riley pair a "crossover" is named after; the [Map] Bode plots show no peak
at noon). Clockwise the damping falls and reaches zero a little before
3 o'clock, where the filters "go into self-oscillation" ([Map]: "When
QUALITY reaches approximately 3 o'clock"); beyond, it is negative, and the
oscillation grows until the limiter of Svf holds it (est.: the curve
between noon and 3 o'clock). */
constexpr float kMinDamping = 1.41421356f;
constexpr float kOscPosition = 0.79f;  // 2:50 on the knob
constexpr float kMaxNegDamping = 0.1f;

inline float damping(float q) {
	if (q <= 0.5f)
		return kMinDamping;
	if (q < kOscPosition) {
		float u = 1.f - (q - 0.5f) / (kOscPosition - 0.5f);
		return kMinDamping * u;  // linear: the two sections of a block multiply their peaks
	}
	return -kMaxNegDamping * (q - kOscPosition) / (1.f - kOscPosition);
}

/** The !Q VCAs: the counter-clockwise half of QUALITY opens them from noon
(closed) to fully counter-clockwise ([Map] "QUALITY: Dry/Wet Mixing and
Notch Filters"). Fully counter-clockwise "the entire spectrum of white noise
is passed" ([Map] QUALITY sweep), so the complement comes back at unity
there (est.: the law in between, linear in the knob). */
inline float antiQuality(float q) {
	return q >= 0.5f ? 0.f : (0.5f - q) * 2.f;
}

// ---------------------------------------------------------------------------
// One state-variable filter
// ---------------------------------------------------------------------------

/** A 2-pole state-variable filter (LP, BP, HP from one input), integrated
with the trapezoidal rule so that its cutoff is exact at every frequency
(the "TPT" or zero-delay form of A. Simper, Cytomic, "Linear Trapezoidal
Integrated SVF", 2013; written here from the equations).

The analog SVFs of the module are built with 2164 VCAs as the integrators'
gain cells ([Mix]: the maker warns of blowing "all the 2164 chips"); a 2164
stage is clean, so the filter is linear at ordinary levels. Two things are
not linear:
  - the amplitude of self-oscillation must settle somewhere. Here the
    damping grows with the square of the band-pass level once it passes a
    knee (a van der Pol limiter: ordinary levels are left alone): with
    negative damping the oscillation grows until the average damping is
    back to zero, which holds a nearly clean sine at the cutoff, in tune
    (the damping, not the gain of an integrator, is what changes, so the
    pitch does not move); the [Map] gives "3 sine-waves at 10 V
    peak-to-peak" for the three outputs (est.: the mechanism; the level is
    documented). The damping is that of the band-pass of the sample being
    solved (the implicit equation is solved by Newton's method), which
    keeps it stable and level up to Nyquist;
  - a loud input at a high Q runs into the same term, which lowers the
    resonance: the level-dependent squash owners describe ([Lines] #202,
    "frequency dependent clipping with high amplitude input signals")
    (est.). */
/** The limiter: how fast the damping grows past the knee, and its ceiling;
the states never pass the op-amp swing (est.). */
constexpr float kLimiterDrive = 2.f;
constexpr float kMaxDamping = 4.f;
constexpr float kStateVolts = 13.f;

struct Svf {
	float ic1 = 0.f, ic2 = 0.f;
	float bp = 0.f;
	float lp = 0.f, hp = 0.f;

	void reset() {
		ic1 = ic2 = bp = lp = hp = 0.f;
	}

	/** `g` is tan(pi f / fs), `k` the damping, `knee2` 1/(knee level)^2 of
	the limiter. */
	void process(float x, float g, float k, float knee2) {
		float v3 = x - ic2;
		// The band-pass of this sample solves
		//   v (1 + g^2 + g kk(v)) = ic1 + g v3,  kk(v) = k + drive (v^2/knee^2 - 1)+
		// a cubic above the knee: Newton from the linear solution.
		float rhs = ic1 + g * v3;
		float base = 1.f + g * g;
		float v = rhs / (base + g * k);
		if (v * v * knee2 > 1.f) {
			for (int it = 0; it < 4; it++) {
				float over = v * v * knee2 - 1.f;
				float kv = over > 0.f ? k + kLimiterDrive * over : k;
				float f = v * (base + g * kv) - rhs;
				float df = base + g * kv + (over > 0.f ? 2.f * g * kLimiterDrive * v * v * knee2 : 0.f);
				v -= f / df;
			}
		}
		float over = v * v * knee2 - 1.f;
		float kk = over > 0.f ? std::min(k + kLimiterDrive * over, kMaxDamping) : k;
		float a1 = 1.f / (1.f + g * (g + kk));
		float a2 = g * a1;
		float a3 = g * a2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = clampf(2.f * v1 - ic1, -kStateVolts, kStateVolts);
		ic2 = clampf(2.f * v2 - ic2, -kStateVolts, kStateVolts);
		bp = v1;
		lp = v2;
		hp = x - kk * v1 - v2;
	}
};

// ---------------------------------------------------------------------------
// The module
// ---------------------------------------------------------------------------

enum Mode { MODE_CROSSOVER = 0, MODE_FORMANT = 1 };

/** The panel's controls, as the knobs read: 0..1, the attenuverter -1..1. */
struct Controls {
	float freq = 0.5f;
	float fm = 0.f;
	float span = 0.5f;
	float quality = 0.5f;
	int mode = MODE_CROSSOVER;
};

/** The voltages at the eight input jacks (0 V when unpatched: no input of
the module is normalled to anything; ALL IN is added to the three block
inputs [Map]). */
struct Inputs {
	float v8 = 0.f, fm = 0.f, span = 0.f, quality = 0.f;
	float low = 0.f, centre = 0.f, high = 0.f, all = 0.f;
};

struct Outputs {
	float low = 0.f, centre = 0.f, high = 0.f, all = 0.f;
};

/** Self-oscillation: the peak of each block output with QUALITY fully
clockwise should be about 5 V ([Map]: "3 sine-waves at 10 V peak-to-peak").
With the knee of every SVF's limiter at 3.2 V, the tests measure 4.7 to
4.8 V at the low-pass and band-pass outputs (crossover LOW, formant CENTRE
and HIGH) and 6.4 to 7 V at the outputs taken from a high-pass (crossover
HIGH and CENTRE, formant LOW), which lift the limiter's harmonics (est.: the
knee; the level is documented). */
constexpr float kKnee1 = 3.2f;   // first SVF of a block
constexpr float kKnee2 = 3.2f;   // second SVF of a block
/** Op-amp rails: the ALL OUT summer clips "not before +/-11.5ish" ([Mix],
the maker). The block inputs and outputs are given the same limit (est.). */
constexpr float kRailVolts = 11.5f;
/** See the pitch correction in Channel::process. */
constexpr float kPitchPull = 1.17f;
/** The noise of the circuit, which lets the filters start oscillating from
silence (est.: about -110 dB under 5 V). */
constexpr float kNoiseVolts = 2e-5f;

/** One channel of the module: six SVFs. */
struct Channel {
	Svf low1, low2, centre1, centre2, high1, high2;
	float sampleRate = 48000.f;
	float maxHz = 0.45f * 48000.f;
	uint32_t seed = 0x2468ACE1u;
	// The knobs, smoothed so that a stepped controller (an encoder of the
	// Push) does not click (est.: 2 ms).
	float sFreq = 0.5f, sSpan = 0.5f, sQuality = 0.5f, sFm = 0.f;
	float smooth = 0.f;
	bool primed = false;
	float lastCentreOct = 0.f, lastSpanOct = 0.f;
	bool coefficientsValid = false;
	float gLow = 0.f, gHigh = 0.f, gCentre = 0.f;

	void setSampleRate(float sr) {
		sampleRate = sr;
		maxHz = 0.45f * sr;
		coefficientsValid = false;
		smooth = 1.f - std::exp(-1.f / (0.002f * sr));
	}

	void reset() {
		low1.reset();
		low2.reset();
		centre1.reset();
		centre2.reset();
		high1.reset();
		high2.reset();
		primed = false;
	}

	float noise() {
		seed = seed * 1664525u + 1013904223u;
		return ((int32_t) seed) * (kNoiseVolts / 2147483648.f);
	}

	/** tan(pi f / fs) for a cutoff in octaves from kNoonHz. */
	float coefficient(float octaves) {
		float hz = kNoonHz * std::exp2(clampf(octaves, -14.f, 8.f));
		hz = clampf(hz, 0.05f, maxHz);
		return std::tan((float) kPi * hz / sampleRate);
	}

	void process(const Controls& c, const Inputs& in, Outputs& out) {
		if (!primed) {
			sFreq = c.freq;
			sSpan = c.span;
			sQuality = c.quality;
			sFm = c.fm;
			primed = true;
		}
		sFreq += (c.freq - sFreq) * smooth;
		sSpan += (c.span - sSpan) * smooth;
		sQuality += (c.quality - sQuality) * smooth;
		sFm += (c.fm - sFm) * smooth;

		// The cutoff calculator [Map]: FREQ + V/8 + FM is the centre, SPAN
		// pushes LOW down and HIGH up from it.
		float centreOct = freqOctaves(sFreq) + sanitize(in.v8) + sFm * sanitize(in.fm) * kFmOctavesPerVolt;
		float spanOct = spanOctaves(sSpan, sanitize(in.span));
		float q = qualityPosition(sQuality, sanitize(in.quality));
		float k = damping(q);
		// The limiter lowers the pitch of a self-oscillating filter, by
		// (1.17 k^2) octaves (14 cents fully clockwise, measured by the
		// tests); the cutoffs are raised by as much so that the sines are
		// in tune, as a calibrated module is at the point where it is
		// trimmed ([Guide] trimming procedure: QUALITY at maximum).
		if (k < 0.f)
			centreOct += kPitchPull * k * k;
		float notQ = antiQuality(q);
		// The three tangents are worked out again only when a cutoff moved
		// (with the knobs still and nothing at FREQ, FM and SPAN, never).
		if (!coefficientsValid || centreOct != lastCentreOct || spanOct != lastSpanOct) {
			coefficientsValid = true;
			lastCentreOct = centreOct;
			lastSpanOct = spanOct;
			gLow = coefficient(centreOct - spanOct);
			gHigh = coefficient(centreOct + spanOct);
			gCentre = coefficient(centreOct);
		}
		const float l1 = 1.f / (kKnee1 * kKnee1), l2 = 1.f / (kKnee2 * kKnee2);
		bool crossover = c.mode == MODE_CROSSOVER;

		float all = sanitize(in.all);
		float xLow = rail(sanitize(in.low) + all, kRailVolts) + noise();
		float xCentre = rail(sanitize(in.centre) + all, kRailVolts) + noise();
		float xHigh = rail(sanitize(in.high) + all, kRailVolts) + noise();

		// LOW
		low1.process(xLow, gLow, k, l1);
		low2.process(low1.lp, gLow, k, l2);
		float yLow = (crossover ? low2.lp : low2.hp) + notQ * low1.hp;

		// HIGH
		high1.process(xHigh, gHigh, k, l1);
		high2.process(high1.hp, gHigh, k, l2);
		float yHigh = (crossover ? high2.hp : high2.lp) + notQ * high1.lp;

		// CENTRE
		centre1.process(xCentre, crossover ? gLow : gCentre, k, l1);
		centre2.process(centre1.hp, crossover ? gHigh : gCentre, k, l2);
		float yCentre = centre2.lp + notQ * (centre1.lp + centre2.hp);

		out.low = rail(yLow, kRailVolts);
		out.centre = rail(yCentre, kRailVolts);
		out.high = rail(yHigh, kRailVolts);
		// The ALL OUT summer: unity for each output, its own rails [Mix].
		out.all = rail(out.low + out.centre + out.high, kRailVolts);

		// A filter that blew up (it cannot, but a NaN from outside could
		// get in) starts again rather than staying silent.
		if (!std::isfinite(out.all)) {
			reset();
			out = Outputs();
		}
	}
};

}  // namespace sisters
