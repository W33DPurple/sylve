// The engine of Mangrove (Mannequins / Whimsical Raps), the "formant
// oscillator" of the original edition (before the PPM expander of 2023).
// Free of <rack.hpp>: the tests and the renders build it with the host
// compiler.
//
// Sources (ref/SOURCES.md):
//   [Map]    the maker's technical map (block diagram, laws, waveforms,
//            spectrograms, calibration)
//   [Guide]  the user guide of the original edition
//   [Guide2] the user guide of the edition with PPM (only to say what is NOT
//            followed)
//   [Lines]  the llllllll.co thread on the module; the maker (Galapagoose =
//            Trent Gill) answers there. Post numbers are given as #n.
//   [Panel]  the maker's panel artwork (the PITCH legend)
// "(est.)" marks what no source gives and had to be estimated.
//
// The circuit, after the block diagram of [Map]:
//   OSCILLATOR CORE   PITCH + FINE + V/8 (exponential) and FM INPUT through a
//                     VCA set by FM INDEX (linear) set the frequency of a
//                     triangle core; SYNC reverses it. Its square is the
//                     SQUARE output.
//   IMPULSE SHAPER    FORMANT (+ the core frequency in constant wave) sets
//                     the duration of an impulse; BARREL splits it into rise
//                     and fall.
//   IMPULSE GENERATOR each rising edge of the square becomes a narrow
//                     trigger; it starts an AR envelope that rises to +5 V
//                     and falls to -5 V, where it rests. It is deaf while
//                     rising and listens again while falling ([Map]
//                     "Multiphonics").
//   DYNAMICS          an exponential VCA (AIR) feeding a tanh waveshaper
//                     ([Lines] #331), to the FORMANT output.
// The whole voice runs oversampled (about 192 kHz) and is brought back to the
// host rate through a windowed-sinc low-pass, since the impulse has corners
// a few microseconds apart and the waveshaper squares it.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace mangrove {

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

// ---------------------------------------------------------------------------
// The laws of the controls
// ---------------------------------------------------------------------------

/** PITCH. The panel legend [Panel] puts 20, 80, 320, 1k and 5k at 8, 10,
12, 2 and 4 o'clock (between six ticks at 7, 9, 11, 1, 3 and 5 o'clock, read
from the artwork by tools/make_panel.py). A straight line through those five
points in octaves gives 1.958 octaves per 60 degrees, 9.79 octaves over the
300 degrees of the knob, and 303 Hz at noon; the pots are linear voltage
dividers ([Lines] #335) into an exponential converter ([Map]), so the knob is
linear in octaves. Noon is put on C4 (261.63 Hz, 0.21 octave below the fit)
so that the module is in tune with the rack: PITCH and FINE at noon and 0 V at
V/8 play C4, and each volt is an octave. (est.: the fit of the legend; on the
hardware, noon is wherever its owner tunes it.) */
constexpr float kNoonHz = 261.6256f;
constexpr float kPitchOctaves = 9.79f;

/** FINE: "precise pitch control over a one-octave range" ([Map]), centred
(est.: centred at noon, +/-0.5 octave). */
constexpr float kFineOctaves = 1.f;

/** The exponential pitch, in octaves from kNoonHz. V/8 is 1 V/oct [Map];
the maker trims it so that 2 V is four times 0 V ([Map] "Calibration"), so it
is exact here. */
inline float pitchOctaves(float pitch, float fine, float v8) {
	return (pitch - 0.5f) * kPitchOctaves + (fine - 0.5f) * kFineOctaves + v8;
}

/** FM INPUT: linear FM through a VCA whose gain FM INDEX sets: 0 V no FM,
+5 V the full depth, normalled to +5 V ([Map] "Frequency Modulation";
[Guide]). The input is AC-coupled on the original edition ([Map]; [Lines]
#399: "the original used phase-modulation by default", a solder jumper
DC-couples it). Its depth is not documented: the frequency is multiplied by
1 + 0.2 x volts at full index, so a +/-5 V modulator swings it from 0 to
twice (est.). The core is not through-zero on the original edition (the PPM
edition's [Guide2] adds "through-zero"): below zero the core stops (est.). */
constexpr float kFmPerVolt = 0.2f;
constexpr float kFmIndexFullVolts = 5.f;
constexpr float kFmCouplingHz = 2.f;  // (est.) the AC coupling capacitor

/** FORMANT. The knob sets the impulse duration exponentially (an impulse
rate, in octaves). [Map]: "+/-5V equating to a 50% sweep of the knob" for
the FORMANT jack, so 0.05 of the travel per volt. On the original edition
"1:1 happened with FORMANT around 10:00" in constant wave ([Lines] #527, the
maker): there the impulse lasts exactly one period of the core. The range of
the knob is not documented; the maker says the PPM edition made it "more
sensitive than the original (not by a huge amount)" so that it matches the
range of FREQ: the original is taken as 8 octaves over the travel, against
9.8 for PITCH (est.). The jack may push it a quarter of the travel beyond the
knob's ends (est.). */
constexpr float kFormantOctaves = 8.f;
constexpr float kFormantUnity = 1.f / 3.f;  // 10:00
constexpr float kFormantPerVolt = 0.05f;

/** BARREL: the share of the impulse given to the rise. "At minimum (CCW),
the rise time is 100% of the total envelope duration while the fall-time is
0%"; noon is a triangle; CW the rise is 0% ([Map] "Barrel"). Linear in the
knob (est.). "Even at the extreme utone position of BARREL the impulse
generator never releases to its resting state immediately" ([Map]
"Multiphonics"): neither segment goes below 2% of the impulse (est.). The
jack: "about 42% of the panel range from a +/-5V signal" on the original
([Lines] #513, the maker, correcting the [Map], which says full range). */
constexpr float kBarrelPerVolt = 0.042f;
constexpr float kMinShare = 0.02f;

inline float riseShare(float barrel) {
	return kMinShare + (1.f - 2.f * kMinShare) * (1.f - clampf(barrel, 0.f, 1.f));
}

/** No segment of the impulse is faster than an op-amp can slew 10 V
(est.: 5 us). */
constexpr float kMinSegmentSeconds = 5e-6f;
/** The longest impulse (est.). */
constexpr float kMaxImpulseSeconds = 20.f;

/** AIR. The knob opens an exponential VCA: "-60dB" fully counter-clockwise,
"10V peak-to-peak signal at noon", then a sine-shaping overdrive ([Map]
"Dynamics"; [Lines] #331: "an exponential VCA feeding a tanh-waveshaper").
The shaper is out = A tanh(0.7 D x / 5 V), with A = 5 V / tanh(0.7) so that
the +/-5 V impulse gives +/-5 V at noon (D = 1). At noon the triangle is only
slightly rounded (8% harmonic distortion against 12% for a triangle): the
shaping "starts around noon, below which is just volume" ([Lines] #527).
Below noon the drive D is exponential in the knob, from the -60 dB of the
[Map] at 0 to 0 dB at noon. Above noon it rises more slowly: +6.1 dB at 2:00,
where the shaper turns the triangle into its closest sine (1.3% distortion,
tanh(1.42 x)), as the maker sets AIR "@2:00" for "the closest to a sinewave"
([Lines] 6015 #6); +23 dB fully clockwise, where the wave is "squaring off
... with strong odd-harmonics" ([Map]). (est.: the knee 0.7 and the curve
above noon, chosen to meet those descriptions; the [Map] also says the shape
approaches a sine "around 9:00", which disagrees with both of the maker's
posts and is not followed.) */
constexpr float kAirShaperVolts = 5.f;
constexpr float kAirKnee = 0.7f;
const float kAirOutVolts = 5.f / std::tanh(kAirKnee);

inline float airDriveDb(float air) {
	// -60 dB at the output: the small-signal gain of the shaper is
	// 0.7 A / 5 V = 1.165 (+1.3 dB), so the drive is 1.3 dB lower.
	const float floorDb = -60.f - 20.f * std::log10(kAirKnee * kAirOutVolts / kAirShaperVolts);
	if (air <= 0.f)
		return floorDb;
	if (air <= 0.5f)
		return floorDb * (1.f - 2.f * air);
	float u = (air - 0.5f) / 0.5f;
	return 15.95f * u + 7.05f * u * u;
}

/** AIR CV: through the grey attenuverter and added to the knob ([Map]); its
scale is not documented: 10 V with the attenuverter fully clockwise covers
the whole travel (est.). The sum may run a fifth of the travel past the
clockwise end (est.). */
constexpr float kAirPerVolt = 0.1f;
constexpr float kAirMax = 1.2f;

/** SYNC: AC-coupled, "soft-reset" of the core, linked to Wikipedia's
"reversing sync" ([Map] "Sync"): each rising edge reverses the direction of
the triangle core. Coupling and threshold are not documented (est.). */
constexpr float kSyncCouplingHz = 10.f;
constexpr float kSyncHigh = 1.f, kSyncLow = 0.25f;

/** SQUARE: its level is not documented: +/-5 V (est.). */
constexpr float kSquareVolts = 5.f;

/** The impulse: "rises to +5v, then falls to -5v where it rests until the
next trigger" ([Map] "Impulse Generator"). */
constexpr float kImpulseVolts = 5.f;

/** Analog uncertainty: "there are regions of instability at each undertone
transition" and "the further down the undertone series you travel, the less
stable things become" ([Map]). The impulse duration wanders by a slow random
0.15% (est.), which is what makes those thresholds fuzzy. */
constexpr float kDurationWander = 0.0015f;

// ---------------------------------------------------------------------------
// The gate envelope of the strip (added for Rack, not on the hardware)
// ---------------------------------------------------------------------------

/** ATTACK 0.5 ms to 5 s, DECAY (also the release) 5 ms to 10 s, both
exponential in the knob; SUSTAIN 0 to 1. The envelope gives 0 to 10 V, as
the envelopes of Rack. */
inline float attackSeconds(float k) {
	return 0.0005f * std::pow(10.f, 4.f * clampf(k, 0.f, 1.f));
}

inline float decaySeconds(float k) {
	return 0.005f * std::pow(10.f, 3.30103f * clampf(k, 0.f, 1.f));
}

constexpr float kEnvVolts = 10.f;

/** AC OUT (strip): the corner of its high-pass. */
constexpr float kAcOutHz = 5.f;

/** An analog ADSR whose release is its decay: the attack charges toward
130% of the top along an RC curve and turns at the top; the decay and the
release fall along RC curves that reach 1% of their distance in the time of
the knob. */
struct GateEnvelope {
	enum Stage { IDLE, ATTACK, DECAY, RELEASE };
	Stage stage = IDLE;
	float level = 0.f;  // 0..1

	void reset() {
		stage = IDLE;
		level = 0.f;
	}

	void gate(bool on) {
		if (on)
			stage = ATTACK;
		else if (stage != IDLE)
			stage = RELEASE;
	}

	float process(float dt, float attack, float decay, float sustain) {
		switch (stage) {
			case ATTACK: {
				// From 0 the curve toward 1.3 reaches 1 in `attack` seconds.
				float k = 1.f - std::exp(-dt * std::log(1.3f / 0.3f) / std::max(attack, 1e-5f));
				level += (1.3f - level) * k;
				if (level >= 1.f) {
					level = 1.f;
					stage = DECAY;
				}
			} break;
			case DECAY: {
				float k = 1.f - std::exp(-dt * std::log(100.f) / std::max(decay, 1e-4f));
				level += (sustain - level) * k;
			} break;
			case RELEASE: {
				float k = 1.f - std::exp(-dt * std::log(100.f) / std::max(decay, 1e-4f));
				level -= level * k;
				if (level < 1e-6f) {
					level = 0.f;
					stage = IDLE;
				}
			} break;
			default:
				break;
		}
		return level;
	}
};

// ---------------------------------------------------------------------------
// Oversampling
// ---------------------------------------------------------------------------

/** The internal rate: the host rate times a whole factor, at least about
176 kHz (4 at 44.1 and 48 kHz, 2 at 96 kHz, 1 at 192 kHz). */
inline int oversampling(float sampleRate) {
	int n = (int) std::ceil(176000.f / sampleRate - 1e-3f);
	return std::max(1, std::min(n, 16));
}

/** A windowed-sinc (Blackman) low-pass at 0.45 of the host rate, 16 taps per
factor, applied at the internal rate and read once per host sample. */
struct Decimator {
	int factor = 1;
	std::vector<float> taps;
	std::vector<float> ring;
	int pos = 0;

	void setFactor(int n) {
		factor = n;
		int len = n == 1 ? 1 : 16 * n;
		taps.assign(len, 0.f);
		ring.assign(2 * len, 0.f);
		pos = 0;
		if (n == 1) {
			taps[0] = 1.f;
			return;
		}
		double fc = 0.45 / n;  // of the internal rate
		double sum = 0.;
		for (int i = 0; i < len; i++) {
			double m = i - (len - 1) / 2.0;
			double sinc = m == 0. ? 2. * fc : std::sin(2. * kPi * fc * m) / (kPi * m);
			double w = 0.42 - 0.5 * std::cos(2. * kPi * i / (len - 1)) + 0.08 * std::cos(4. * kPi * i / (len - 1));
			taps[i] = (float) (sinc * w);
			sum += sinc * w;
		}
		for (float& t : taps)
			t = (float) (t / sum);
	}

	void reset() {
		fill(0.f);
	}

	void fill(float x) {
		std::fill(ring.begin(), ring.end(), x);
	}

	void push(float x) {
		int len = (int) taps.size();
		ring[pos] = x;
		ring[pos + len] = x;
		pos = pos + 1 == len ? 0 : pos + 1;
	}

	float read() const {
		int len = (int) taps.size();
		const float* r = &ring[pos];  // oldest first
		float acc = 0.f;
		for (int i = 0; i < len; i++)
			acc += taps[i] * r[i];
		return acc;
	}
};

// ---------------------------------------------------------------------------
// One voice
// ---------------------------------------------------------------------------

enum Constant { CONSTANT_WAVE = 0, CONSTANT_FORMANT = 1 };

/** The panel, as positions 0..1 (the attenuverter -1..1). */
struct Controls {
	float pitch = 0.5f, fine = 0.5f;
	float formant = 0.5f, barrel = 0.5f;
	float air = 0.5f, airAmount = 0.f;
	int constant = CONSTANT_WAVE;
	bool phaseReset = false;
	float attack = 0.2f, decay = 0.4f, sustain = 1.f;
	bool acOut = false;
};

/** The jacks, in volts. */
struct Inputs {
	float v8 = 0.f;
	float fm = 0.f;
	float fmIndex = kFmIndexFullVolts;  // normalled to +5 V
	float sync = 0.f;
	float formant = 0.f;
	float barrel = 0.f;
	float air = 0.f;
	bool airPatched = false;  // else the gate envelope is normalled in
	float gate = 0.f;
};

struct Outputs {
	float square = 0.f;
	float formant = 0.f;
	float envelope = 0.f;  // the gate envelope, volts (for the tests)
};

struct Channel {
	float sampleRate = 48000.f;
	int factor = 4;
	float dtInt = 1.f / 192000.f;
	Decimator decSquare, decFormant;

	// Oscillator core: phase 0..1, rising half first (square high).
	double phase = 0.0;
	// Impulse generator
	enum Segment { REST, RISE, FALL };
	Segment segment = REST;
	float level = -kImpulseVolts;
	// Couplings and edges
	float fmLp = 0.f, syncLp = 0.f, outLp = 0.f;
	bool syncHigh = false;
	bool gateHigh = false;
	int noteOnPending = 0;
	GateEnvelope env;
	// Knob smoothing (a stepped encoder must not click): 2 ms (est.)
	float smooth = 0.f;
	float fmCoef = 0.f, syncCoef = 0.f, outCoef = 0.f;
	float attackAt = -1.f, decayAt = -1.f, airAt = -1.f;
	float attackTime = 0.f, decayTime = 0.f, airDrive = 0.f;
	bool primed = false;
	Controls s;
	// Values at the end of the previous host sample, for interpolation
	float lastHz = kNoonHz, lastRate = kNoonHz, lastShare = 0.5f, lastDrive = 1.f;
	float lastU = 0.f;  // the shaper's last input
	// (corr genres, G-15) logCosh of the last input, kept: one log1p and one
	// exp a sample, no longer two (the same double: the same bits)
	float lcU = 0.f;
	double lcV = 0.0;
	bool lcSet = false;
	// Slow random wander of the impulse duration
	uint32_t seed = 0x2468ACE1u, seedAtStart = 0x2468ACE1u;
	float wander = 0.f;

	explicit Channel(uint32_t seed_ = 0x2468ACE1u) {
		seed = seedAtStart = seed_ ? seed_ : 1u;
		// Free-running: each voice starts somewhere in its cycle.
		phase = (next() & 0xFFFFFF) / 16777216.0;
		setSampleRate(48000.f);
	}

	uint32_t next() {
		seed = seed * 1664525u + 1013904223u;
		return seed;
	}

	float noise() {
		return ((int32_t) next()) * (1.f / 2147483648.f);
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		factor = oversampling(sr);
		dtInt = 1.f / (sr * factor);
		decSquare.setFactor(factor);
		decFormant.setFactor(factor);
		smooth = 1.f - std::exp(-1.f / (0.002f * sr));
		const float dt = 1.f / sr;
		fmCoef = 1.f - std::exp(-2.f * (float) kPi * kFmCouplingHz * dt);
		syncCoef = 1.f - std::exp(-2.f * (float) kPi * kSyncCouplingHz * dt);
		outCoef = 1.f - std::exp(-2.f * (float) kPi * kAcOutHz * dt);
	}

	void reset() {
		segment = REST;
		level = -kImpulseVolts;
		fmLp = syncLp = outLp = 0.f;
		syncHigh = gateHigh = false;
		noteOnPending = 0;
		env.reset();
		decSquare.reset();
		decFormant.reset();
		primed = false;
		wander = 0.f;
	}

	/** log(cosh(x)), the antiderivative of tanh, without overflow. */
	static double logCosh(double x) {
		double a = std::fabs(x);
		return a + std::log1p(std::exp(-2. * a)) - 0.6931471805599453;
	}

	static float shape(float drive, float x) {
		return kAirOutVolts * std::tanh(kAirKnee * drive * x / kAirShaperVolts);
	}

	/** PHASE RESET: everything that makes two notes differ starts again:
	the core at the start of its cycle, the impulse at rest, the envelope
	at zero, the wander, and the memory of the output filters, filled with
	what the module outputs at rest. */
	void restart(float restDrive) {
		phase = 0.0;
		segment = REST;
		level = -kImpulseVolts;
		env.reset();
		seed = seedAtStart;
		wander = 0.f;
		float rest = shape(restDrive, -kImpulseVolts);
		decSquare.fill(-kSquareVolts);
		decFormant.fill(rest);
		outLp = rest;
		lastDrive = restDrive;
		lastU = kAirKnee * restDrive * -kImpulseVolts / kAirShaperVolts;
		trigger();  // the square rises at phase 0
	}

	/** A narrow trigger: heard at rest or while falling, not while rising. */
	void trigger() {
		if (segment != RISE)
			segment = RISE;
	}

	/** The impulse over `dt` seconds: linear slopes, +10 V in `riseTime`
	up to +5 V, then -10 V in `fallTime` down to -5 V, then rest. */
	void advance(float dt, float riseTime, float fallTime) {
		const float span = 2.f * kImpulseVolts;
		for (int guard = 0; guard < 3 && dt > 0.f; guard++) {
			if (segment == RISE) {
				float toTop = (kImpulseVolts - level) / span * riseTime;
				if (dt < toTop) {
					level += span * dt / riseTime;
					return;
				}
				level = kImpulseVolts;
				dt -= toTop;
				segment = FALL;
			}
			else if (segment == FALL) {
				float toRest = (level + kImpulseVolts) / span * fallTime;
				if (dt < toRest) {
					level -= span * dt / fallTime;
					return;
				}
				level = -kImpulseVolts;
				segment = REST;
				return;
			}
			else {
				return;
			}
		}
	}

	/** One host sample. */
	// Formant-only hosts never read the square or its decimator.
	template <bool Square = true>
	void process(const Controls& c, const Inputs& in, Outputs& out) {
		// Knobs, smoothed
		if (!primed) {
			s = c;
			primed = true;
		}
		float k = smooth;
		s.pitch += (c.pitch - s.pitch) * k;
		s.fine += (c.fine - s.fine) * k;
		s.formant += (c.formant - s.formant) * k;
		s.barrel += (c.barrel - s.barrel) * k;
		s.air += (c.air - s.air) * k;
		s.airAmount += (c.airAmount - s.airAmount) * k;
		s.constant = c.constant;
		s.phaseReset = c.phaseReset;
		s.attack = c.attack;
		s.decay = c.decay;
		s.sustain = c.sustain;
		s.acOut = c.acOut;

		float dt = 1.f / sampleRate;

		// Gate (strip): note-ons are acted on one sample late, so that a V/8
		// that settles one sample after its gate is already in place.
		float gate = sanitize(in.gate);
		bool g = gateHigh ? gate > 0.1f : gate >= 1.f;
		if (g && !gateHigh)
			noteOnPending = 2;
		if (!g && gateHigh)
			env.gate(false);
		gateHigh = g;
		if (noteOnPending > 0 && --noteOnPending == 0 && gateHigh) {
			if (s.phaseReset) {
				float restCv = in.airPatched ? sanitize(in.air) : 0.f;
				float restAir = clampf(s.air + s.airAmount * kAirPerVolt * restCv, 0.f, kAirMax);
				restart(std::pow(10.f, airDriveDb(restAir) / 20.f));
			}
			env.gate(true);
		}
		if (attackAt != s.attack || attackAt < 0.f)
			attackTime = attackSeconds(attackAt = s.attack);
		if (decayAt != s.decay || decayAt < 0.f)
			decayTime = decaySeconds(decayAt = s.decay);
		float envLevel = env.process(dt, attackTime, decayTime, clampf(s.sustain, 0.f, 1.f));
		out.envelope = envLevel * kEnvVolts;

		// Pitch: exponential, then linear FM (AC-coupled) through FM INDEX.
		float oct = pitchOctaves(s.pitch, s.fine, sanitize(in.v8));
		float expoHz = kNoonHz * std::exp2(clampf(oct, -14.f, 7.f));
		float fm = sanitize(in.fm);
		fmLp += (fm - fmLp) * fmCoef;
		float fmAc = fm - fmLp;
		float index = clampf(sanitize(in.fmIndex) / kFmIndexFullVolts, 0.f, 1.f);
		float hz = expoHz * (1.f + kFmPerVolt * fmAc * index);
		hz = clampf(hz, 0.f, 0.2f / dtInt);

		// Impulse duration: FORMANT (+ the core frequency in constant wave)
		float formant = clampf(s.formant + kFormantPerVolt * sanitize(in.formant), -0.25f, 1.25f);
		float formantOct = (formant - kFormantUnity) * kFormantOctaves;
		float rate;  // impulses per second if they followed each other
		if (s.constant == CONSTANT_WAVE)
			rate = std::max(hz, 1e-3f) * std::exp2(formantOct);
		else
			rate = kNoonHz * std::exp2(formantOct);
		float share = riseShare(s.barrel + kBarrelPerVolt * sanitize(in.barrel));

		// AIR: knob + attenuverted CV (or the gate envelope, normalled)
		float airCv = in.airPatched ? sanitize(in.air) : envLevel * kEnvVolts;
		float air = clampf(s.air + s.airAmount * kAirPerVolt * airCv, 0.f, kAirMax);
		if (airAt != air)
			airDrive = std::pow(10.f, airDriveDb(airAt = air) / 20.f);
		float drive = airDrive;

		// SYNC: AC-coupled rising edges
		float sync = sanitize(in.sync);
		syncLp += (sync - syncLp) * syncCoef;
		float syncAc = sync - syncLp;
		bool syncEdge = false;
		if (syncHigh) {
			if (syncAc < kSyncLow)
				syncHigh = false;
		}
		else if (syncAc >= kSyncHigh) {
			syncHigh = true;
			syncEdge = true;
		}

		// The oversampled voice
		const int n = factor;
		const float inv = 1.f / n;
		for (int i = 0; i < n; i++) {
			float t = (i + 1) * inv;
			float fHz = lastHz + (hz - lastHz) * t;
			float r = lastRate + (rate - lastRate) * t;
			float sh = lastShare + (share - lastShare) * t;
			float d = lastDrive + (drive - lastDrive) * t;

			// When, within this internal sample, the square rose (-1: not)
			float triggerAt = -1.f;
			if (syncEdge && i == 0) {
				// Reversing sync: the triangle keeps its value and turns.
				bool wasHigh = phase < 0.5;
				phase = 1.0 - phase;
				if (phase >= 1.0)
					phase = 0.0;
				if (!wasHigh && phase < 0.5)
					triggerAt = 0.f;
			}

			// Core
			double inc = (double) fHz * dtInt;
			phase += inc;
			if (phase >= 1.0) {
				phase -= 1.0;
				// the edge, to a fraction of a sample, so that the impulses
				// do not jitter on the grid of the internal rate
				triggerAt = std::max(0.f, dtInt * (float) (1.0 - phase / inc));
			}
			// The square with its two edges smoothed (PolyBLEP), so that it
			// does not alias at the internal rate.
			float sq = phase < 0.5 ? 1.f : -1.f;
			if (Square && inc > 0.0) {
				double p = phase;
				auto blep = [&](double x) -> float {
					// x in units of inc from the edge
					if (x < 0.0 && x > -1.0)
						return (float) (x * x + 2.0 * x + 1.0);
					if (x >= 0.0 && x < 1.0)
						return (float) (2.0 * x - x * x - 1.0);
					return 0.f;
				};
				// rising edge at 0 (and 1), falling at 0.5
				sq += blep(p / inc) + blep((p - 1.0) / inc);
				sq -= blep((p - 0.5) / inc);
			}

			// Wander of the duration: a slow random walk, low-passed
			wander += (noise() - wander) * 0.0005f;
			float duration = clampf(1.f / std::max(r, 1e-4f), 0.f, kMaxImpulseSeconds) * (1.f + kDurationWander * wander * 30.f);
			float riseTime = std::max(duration * sh, kMinSegmentSeconds);
			float fallTime = std::max(duration * (1.f - sh), kMinSegmentSeconds);

			// Impulse generator: the part of the sample before the trigger,
			// the trigger, the part after.
			if (triggerAt >= 0.f) {
				advance(triggerAt, riseTime, fallTime);
				trigger();
				advance(dtInt - triggerAt, riseTime, fallTime);
			}
			else {
				advance(dtInt, riseTime, fallTime);
			}

			// AIR: VCA and tanh shaper, with first-order antiderivative
			// anti-aliasing (the mean of tanh between this sample's input
			// and the last one's), since the shaper squares the impulse.
			float u = kAirKnee * d * level / kAirShaperVolts;
			float du = u - lastU;
			float shaped;
			if (std::fabs(du) > 1e-4f) {
				const double lu = logCosh(u);
				const double ll = lcSet && lcU == lastU ? lcV : logCosh(lastU);
				shaped = kAirOutVolts * (float) ((lu - ll) / du);
				lcU = u, lcV = lu, lcSet = true;
			}
			else
				shaped = kAirOutVolts * std::tanh(0.5f * (u + lastU));
			lastU = u;

			if (Square)
				decSquare.push(sq * kSquareVolts);
			decFormant.push(shaped);
		}
		lastHz = hz;
		lastRate = rate;
		lastShare = share;
		lastDrive = drive;

		out.square = Square ? decSquare.read() : 0.f;
		out.formant = decFormant.read();
		// AC OUT (strip, added for Rack): the FORMANT output through a
		// 5 Hz high-pass, for the DC that the impulse's rest at -5 V leaves
		// ([Map]: "MANGROVE in particular often has a significant
		// DC-offset in its output").
		outLp += (out.formant - outLp) * outCoef;
		if (s.acOut)
			out.formant -= outLp;
	}
};

}  // namespace mangrove
