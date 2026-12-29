// The TB-303 voice: VCO (saw, or the square derived from it), the diode ladder
// filter, the main envelope generator, the VCA envelope, the accent circuit
// and the slide. Free of <rack.hpp> so it can be rendered and tested with the
// host compiler.
//
// Sources, quoted in the comments below by their short name:
//   [Stinchcombe] Tim Stinchcombe, "Diode Ladder Filters",
//       https://www.timstinchcombe.co.uk/index.php?pge=diode
//       (transfer function of the ladder with the halved bottom capacitor,
//       and the coupling capacitors of the feedback loop)
//   [Whittle] Robin Whittle, "Devil Fish" user manual, which describes the
//       stock TB-303 before listing what the modification changes,
//       http://www.firstpr.com.au/rwi/dfish/Devil-Fish-Manual.pdf
//   [Open303] Robin Schmidt's open source emulation, whose constants were
//       fitted to recordings of a real unit,
//       https://github.com/maddanio/open303 (Source/DSPCode/rosic_Open303.*,
//       rosic_TeeBeeFilter.h, rosic_MipMappedWaveTable.cpp)
//   [Manual] Roland TB-303 owner's manual (specifications, CV table).
// Whatever is not from one of them is marked "(est.)".
//
// Voltages follow the Rack conventions: audio is +/-5 V nominal, pitch is
// 1 V/oct with 0 V = C4.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "Board.hpp"

namespace tb303 {

static constexpr float kPi = 3.14159265358979f;
static constexpr float kFreqC4 = 261.6256f;

// Cutoff knob: resonant frequency with the envelope at rest, measured on a
// real unit [Open303, calculateEnvModScalerAndOffset: c0 and c1].
static constexpr float kCutoffLow = 313.8f, kCutoffHigh = 2394.4f;
// Main envelope decay: 200 ms to 2 s on the Decay knob, 200 ms on every
// accented note whatever the knob says [Whittle]. The voice of before takes
// them for a time constant, about twice too long; the board (Board.hpp) for
// what they are, the time down to a tenth.
static constexpr float kDecayMin = 0.2f, kDecayMax = 2.f, kAccentDecay = 0.2f;
// The envelope's capacitor (1 uF) empties through DECAY: 68k is the shortest,
// down to a tenth in 0.2 s; the resistance that goes with a second.
static constexpr float kOhmsPerSecond = 340e3f;
// The board's tap before the VCA, volts (est.).
static constexpr float kTapFilter = 2.5f;
// VCA envelope: a slow fixed decay while the gate is held [Open303: 1230 ms].
static constexpr float kVcaDecay = 1.23f;
// The VCA is opened and closed through a 200 Hz lowpass [Open303,
// ampDeClicker]; it gives the 3 ms attack and the few ms of release that
// [Whittle] measures on the hardware.
static constexpr float kDeclickHz = 200.f;
// Slide: the pitch CV goes through an RC lag, 100 k [Whittle] into 0.22 uF
// (est.), a 22 ms time constant: the note has arrived within 7 % after the
// "60 ms" quoted by [Whittle] and [Open303], whatever the interval.
static constexpr float kSlideTau = 0.022f;
// Accent sweep circuit: the envelope of an accented note reaches the cutoff
// through a lag whose time constant follows the second gang of the Resonance
// pot, into C13 (1 uF) [Whittle]. Resonance at zero: a direct pulse. Resonance
// at full: a 100 ms lag (est.), slow enough for the charge left on C13 to add
// up from one accent to the next.
static constexpr float kSweepTau = 0.1f;
// Feedback at full Resonance. The ladder oscillates at 17 (see DiodeLadder);
// [Open303] maps the knob to 0..17, and the highpass of the loop keeps the
// real gain just under it: a stock TB-303 does not self-oscillate [Whittle].
static constexpr float kMaxFeedback = 17.f;
// Volts for a unit signal at unit VCA gain (est.). The ladder takes a lot of
// level away (its first pole sits far below the resonance), so this is large:
// the factory pattern peaks around 4 V, full accents with resonance reach
// the soft limit of the output.
static constexpr float kLevel = 3.5f;

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

/** Inputs come from arbitrary cables: keep NaN and runaway voltages out. */
inline float sane(float v) {
	return std::isfinite(v) ? clampf(v, -12.f, 12.f) : 0.f;
}

/** 1 - exp(-dt / tau), recomputed only when tau changes. */
struct LagCoef {
	float tau = -1.f, dt = -1.f, k = 1.f;
	float get(float newTau, float newDt) {
		if (newTau != tau || newDt != dt) {
			tau = newTau;
			dt = newDt;
			k = tau > 1e-5f ? 1.f - std::exp(-dt / tau) : 1.f;
		}
		return k;
	}
};

/** One-pole filter (trapezoidal), giving the lowpass, highpass or allpass output. */
struct OnePole {
	float g = 0.f, z = 0.f;
	void set(float hz, float sampleRate) {
		float t = std::tan(kPi * clampf(hz / sampleRate, 1e-6f, 0.49f));
		g = t / (1.f + t);
	}
	void reset() {
		z = 0.f;
	}
	float lowpass(float x) {
		float v = (x - z) * g;
		float lp = z + v;
		z = lp + v;
		return lp;
	}
	float highpass(float x) {
		return x - lowpass(x);
	}
	float allpass(float x) {
		return 2.f * lowpass(x) - x;
	}
};

// ---------------------------------------------------------------------------
// Diode ladder
// ---------------------------------------------------------------------------

/** The TB-303 filter. Four capacitors hang on a ladder of diodes; unlike the
transistor ladder the stages are not buffered from each other, so each one
loads its neighbours, and the bottom capacitor is half the others. With w the
rate of one stage, the small-signal circuit is

	y1' = 2 w (y0 - y1 + y2)      (half capacitor: twice as fast)
	y2' =   w (y1 - 2 y2 + y3)
	y3' =   w (y2 - 2 y3 + y4)
	y4' =   w (y3 - 2 y4)

which gives, with x = s / (2 w), y0 / y4 = 8 x^4 + 32 x^3 + 40 x^2 + 16 x + 1:
the transfer function H_tb of [Stinchcombe]. Its phase reaches -180 degrees at
x = j / sqrt(2), where the gain is 1/17: the loop oscillates at sqrt(2) w with
a feedback of 17.

The feedback y0 = in - k * y4 goes through coupling capacitors. [Stinchcombe]
gives the poles they add; the two that matter in the audio band are highpasses
at 578.1 and 97.5 rad/s (92 Hz and 15.5 Hz). They are why the resonance fades
when the cutoff is low and why the bass does not disappear at high resonance.
The remaining ones (below 7 Hz) are left out.

The four equations are integrated with the trapezoidal rule and solved
together with the feedback, without a one-sample delay in the loop; what is
fed back is soft-clipped as in [Open303], which is what bounds the resonance.
The diodes themselves are taken as linear. */
struct DiodeLadder {
	float sampleRate = 176400.f;
	float s1 = 0.f, s2 = 0.f, s3 = 0.f, s4 = 0.f;  // integrator states
	OnePole hpA, hpB;                               // coupling capacitors of the loop
	float g = 0.01f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
	float i1 = 1.f, i2 = 1.f, i3 = 1.f, i4 = 1.f;
	float y4 = 0.f;
	bool loopHighpass = true;

	void setSampleRate(float sr) {
		sampleRate = sr;
		hpA.set(578.1f / (2.f * kPi), sr);
		hpB.set(97.5f / (2.f * kPi), sr);
		setCutoff(1000.f);
	}

	void reset() {
		s1 = s2 = s3 = s4 = y4 = 0.f;
		hpA.reset();
		hpB.reset();
	}

	/** `hz` is the frequency of the resonance. */
	void setCutoff(float hz) {
		hz = clampf(hz, 10.f, std::min(20000.f, 0.4f * sampleRate));
		// Warped so that the resonance, at sqrt(2) times the stage rate, lands on hz.
		g = std::tan(kPi * hz / sampleRate) * 0.70710678f;
		// Elimination of the tridiagonal system, from the input end.
		float d = 1.f + 2.f * g;
		i1 = 1.f / d;
		a1 = 2.f * g * i1;
		i2 = 1.f / (d - g * a1);
		a2 = g * i2;
		i3 = 1.f / (d - g * a2);
		a3 = g * i3;
		i4 = 1.f / (d - g * a3);
	}

	/** Soft clipper of the feedback path [Open303, TeeBeeFilter::shape]. */
	static float shape(float x) {
		x = clampf(x, -1.41421356f, 1.41421356f);
		return x - x * x * x * (1.f / 6.f);
	}
	static float shapeSlope(float x) {
		return std::fabs(x) < 1.41421356f ? 1.f - 0.5f * x * x : 0.f;
	}

	float process(float in, float k) {
		// Each y is "state part + gain * y0" once the lower stages are eliminated.
		float b1 = s1 * i1;
		float b2 = (s2 + g * b1) * i2;
		float b3 = (s3 + g * b2) * i3;
		float beta = (s4 + g * b3) * i4;
		float c1 = a1;
		float c2 = g * c1 * i2;
		float c3 = g * c2 * i3;
		float alpha = g * c3 * i4;

		// The two highpasses of the loop are linear in y4 too: fb = hc * y4 + ho.
		float hc = 1.f, ho = 0.f;
		if (loopHighpass) {
			float mA = 1.f - hpA.g, mB = 1.f - hpB.g;
			hc = mA * mB;
			ho = -(hpA.z * mA + hpB.z) * mB;
		}

		// y4 = beta + alpha * (in - k * shape(fb(y4))): one unknown, a monotonic
		// function, a few Newton steps from the previous output.
		float y = y4;
		for (int i = 0; i < 4; i++) {
			float u = hc * y + ho;
			float f = y - beta - alpha * (in - k * shape(u));
			float slope = 1.f + alpha * k * hc * shapeSlope(u);
			y -= f / slope;
		}
		y4 = y;
		float y0 = in - k * shape(hc * y + ho);
		float y3 = a3 * y4 + b3 + c3 * y0;
		float y2 = a2 * y3 + b2 + c2 * y0;
		float y1 = a1 * y2 + b1 + c1 * y0;
		s1 = 2.f * y1 - s1;
		s2 = 2.f * y2 - s2;
		s3 = 2.f * y3 - s3;
		s4 = 2.f * y4 - s4;
		if (loopHighpass)
			hpB.highpass(hpA.highpass(y4));
		return y4;
	}
};

// ---------------------------------------------------------------------------
// Decimation
// ---------------------------------------------------------------------------

/** Eighth-order Butterworth lowpass, run at the oversampled rate before
keeping one sample out of N. */
struct Decimator {
	struct Biquad {
		float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
		float z1 = 0.f, z2 = 0.f;
		float process(float x) {
			float y = b0 * x + z1;
			z1 = b1 * x - a1 * y + z2;
			z2 = b2 * x - a2 * y;
			return y;
		}
	};
	Biquad stages[4];

	void set(float hz, float sampleRate) {
		static const float q[4] = {0.50979558f, 0.60134489f, 0.89997622f, 2.56291545f};
		float w = 2.f * kPi * hz / sampleRate;
		float cs = std::cos(w), sn = std::sin(w);
		for (int i = 0; i < 4; i++) {
			float alpha = sn / (2.f * q[i]);
			float norm = 1.f / (1.f + alpha);
			Biquad& s = stages[i];
			s.b0 = s.b2 = (1.f - cs) * 0.5f * norm;
			s.b1 = (1.f - cs) * norm;
			s.a1 = -2.f * cs * norm;
			s.a2 = (1.f - alpha) * norm;
		}
	}
	void reset() {
		for (Biquad& s : stages)
			s.z1 = s.z2 = 0.f;
	}
	float process(float x) {
		for (Biquad& s : stages)
			x = s.process(x);
		return x;
	}
};

// ---------------------------------------------------------------------------
// Voice
// ---------------------------------------------------------------------------

/** (2026-12-24, lot 2412 moteurs) The Devil Fish of Robin Whittle: what his
modification adds to the machine or widens [Whittle, "New and Changed Controls"
and "New Functionality"]. Read only when VoiceParams::devil is set: without it
the voice is the stock one, sample for sample.
What the manual gives: the ranges of Overdrive (none to 66.6 times), of the two
MEG decays (30 ms to 3 s), of the VEG decay (16 ms to 3 s, then a sustain), the
three sweep speeds and the switch that takes the accent sweep away, the
feedback doubled, the tracking LINEAR in hertz (2.7 kHz a volt at most, no
change at 2 V of the 303's CV), the filter FM fed by the VCA after the muffler,
Env Mod three times as wide and down to nothing, Cut Off up to 5 kHz, 32 Hz
down by 1 dB only. (est.): the curves of the pots, the size of the sweep's lags,
the bend of the overdriven ladder, the muffler's thresholds and its corner. */
struct DevilFish {
	enum Sweep { NORMAL, FAST, SLOW, OFF };
	enum Muffler { M_OFF, M_SOFT, M_HARD };
	float overdrive = 1.f;    // times the stock level of the VCO, 0 .. 66.6
	float decay = 0.6f;       // seconds: the MEG of a note without an accent
	float vegDecay = kVcaDecay, vegSustain = 0.f;
	int sweep = NORMAL;
	bool hiReso = false;      // twice the feedback: it sings
	float tracking = 0.f;     // hertz a volt, 0 .. 2700
	float filterFm = 0.f;     // octaves for 5 V out of the VCA
	int muffler = M_OFF;
};

struct VoiceParams {
	float tune = 0.f;        // octaves; the knob spans +/-500 cents [Manual]
	float cutoff = 0.5f;     // the six knobs, 0..1
	float resonance = 0.5f;
	float envMod = 0.5f;
	float decay = 0.5f;
	float accent = 0.5f;
	float volume = 0.75f;    // 0..1
	float wave = 0.f;        // the waveform switch of the rear panel: 0 the saw, 1 the square
	// (29/12) A host's knob in the place of the switch: between the two, both at once. The square is cut out of the end
	// of the ramp, its fundamental against the saw's: half a cycle later the two add up, and the bass stays all the way.
	bool morph = false;
	// Two dials of the modern copies (the TD-3-MO's ACCENT DECAY and SOFT ATTACK),
	// at the machine's own values: the voice of before, sample for sample.
	float accentDecay = kAccentDecay;  // seconds
	float softAttack = 0.f;            // seconds; the notes without an accent
	bool devil = false;                // the Devil Fish: false = the stock machine
	int model = MODEL_CLASSIC;         // the stock machine: CLASSIC (the voice before 1.3), or one of the board's (Board.hpp)
	DevilFish df;
};

struct VoiceInputs {
	float pitch = -2.f;    // 1 V/oct, 0 V = C4
	bool gate = false;
	bool trigger = false;  // a new note although the gate did not fall
	bool accent = false;
	bool slide = false;    // the lag is in the pitch path
	// Patch points the hardware lacks. As constructed, nothing is patched and
	// the voice is the stock one, sample for sample.
	float fm = 0.f;          // 1 V/oct, added to the pitch after the slide lag
	bool sync = false;       // the VCO ramp restarts at this sample
	float filterIn = 0.f;    // audio added to the VCO at the filter input, 5 V = VCO level
	float vcaCv = 10.f;      // linear gain after the envelopes, 10 V = unity
	float filterEnv = 0.f;   // 0..10 V, replaces the main envelope on the cutoff...
	bool filterEnvOn = false;  // ...when this is set
	float vcaEnvIn = 0.f;    // 0..10 V, replaces gate and envelopes on the VCA...
	bool vcaEnvOn = false;   // ...when this is set
	// (29/12) A host's own envelope in the place of the VCA's decay and of the gate, 0..1: unlike vcaEnvIn the
	// main envelope and the accent still push the VCA, so that an accented note stays one.
	float ampEnv = 0.f;
	bool ampEnvOn = false;
	float cutoffOct = 0.f;   // octaves added to the cutoff (a host's key tracking)
	// (lot 0812) A host's drive between the oscillators and the filter (RACINE
	// and SPORE's Drv Pos PRE), at the rate of the voice, 1.0 = the VCO's peak (5 V).
	// None (as constructed): the stock voice, sample for sample.
	float (*preFilter)(void* ctx, float x) = nullptr;
	void* preCtx = nullptr;
	// (lot 0812D modfm) The Devil Fish's filter FM: the VCO (+-1 = its 5 V)
	// moves the cutoff by this many octaves, at the rate of the voice. 0 (as
	// constructed): the stock voice, sample for sample.
	float filterFm = 0.f;
};

struct Voice {
	float sampleRate = 48000.f, dt = 1.f / 48000.f;
	int oversample = 4;
	float osRate = 192000.f;

	// VCO
	float phase = 0.f;
	float cv = -2.f;  // pitch after the slide lag: this is what CV OUT carries
	bool cvValid = false;
	// Octaves added to the VCO by the host (PushRack's analog drift). 0 here:
	// as the replica.
	float drift = 0.f;
	// Envelopes
	bool gate = false;
	float meg = 0.f;     // main envelope generator, 0..1
	float vcaEnv = 0.f;  // 0..1
	float sweep = 0.f;   // voltage on C13
	float amp = 0.f;
	LagCoef megCoef, vcaCoef, sweepCoef, slideCoef;
	OnePole declickA, declickB;
	LagCoef softCoef;
	float softLevel = 0.f;
	// Signal path
	OnePole preHighpass, postHighpass, postAllpass;
	DiodeLadder filter;
	Decimator decimator;
	Decimator tapDecimator;  // for the VCO tap; not in the signal path

	// (lot 2412 moteurs) The Devil Fish: its fast sweep, its bass, its muffler.
	float sweepFast = 0.f, muffled = 0.f;
	LagCoef sweepFastCoef;
	OnePole wideHighpass, mufflerLow;

	// (2026-12-27) The stock machine: its circuit (Board.hpp).
	Board board;
	Decimator filterDecimator;  // for the tap before the VCA
	float rateNow = -1.f, ampsNow = 0.f;
	float decayAt = -1.f, decayOhms = 68e3f;
	int modelNow = MODEL_REAL;

	// Read by the tests and by the module.
	float lastHz = 0.f, lastCutoff = 0.f;
	// Taps, read-only on the signal path, in volts: the VCO before the filter
	// (5 V peak) and the filter before the VCA.
	float tapVco = 0.f, tapFilter = 0.f;

	Voice() {
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		dt = 1.f / sampleRate;
		// The filter and the oscillator run at 176.4 kHz or more.
		oversample = sampleRate < 60000.f ? 4 : (sampleRate < 120000.f ? 2 : 1);
		osRate = sampleRate * oversample;
		filter.setSampleRate(osRate);
		decimator.set(std::min(20000.f, 0.45f * sampleRate), osRate);
		tapDecimator.set(std::min(20000.f, 0.45f * sampleRate), osRate);
		filterDecimator.set(std::min(20000.f, 0.45f * sampleRate), osRate);
		board.setRates(sampleRate, osRate);
		// Coupling capacitors before and after the filter, and the phase shift
		// of the output stage [Open303: 44.486 Hz, 24.167 Hz, 14.008 Hz]. Its
		// notch at 7.5 Hz is left out.
		preHighpass.set(44.486f, osRate);
		wideHighpass.set(16.f, osRate);     // (est.) the bass the stock machine's coupling takes off, given back
		mufflerLow.set(250.f, sampleRate);  // (est.)
		postHighpass.set(24.167f, sampleRate);
		postAllpass.set(14.008f, sampleRate);
		declickA.set(kDeclickHz, sampleRate);
		declickB.set(kDeclickHz, sampleRate);
		reset();
	}

	void reset() {
		phase = 0.f;
		cvValid = false;
		gate = false;
		meg = vcaEnv = sweep = amp = 0.f;
		tapVco = tapFilter = 0.f;
		filter.reset();
		decimator.reset();
		tapDecimator.reset();
		filterDecimator.reset();
		board.reset();
		rateNow = waveNow = -1.f;
		ampsNow = 0.f;
		preHighpass.reset();
		postHighpass.reset();
		postAllpass.reset();
		declickA.reset();
		softLevel = 0.f;
		declickB.reset();
		sweepFast = muffled = 0.f;
		wideHighpass.reset();
		mufflerLow.reset();
	}

	/** Correction of a downward step of 2 at phase 0 (polyBLEP). */
	static float blep(float t, float inc) {
		if (t < inc) {
			t /= inc;
			return t + t - t * t - 1.f;
		}
		if (t > 1.f - inc) {
			t = (t - 1.f) / inc;
			return t * t + t + t + 1.f;
		}
		return 0.f;
	}

	/** One sample of the VCO, at the oversampled rate. The saw of the 303 is
	a falling ramp. The square is cut out of the same saw by one transistor:
	[Open303] models it as tanh(70 * saw + 4.37) (36.9 dB of gain and an
	offset), which gives a duty cycle a little off 50 % and one edge that is
	not quite vertical. */
	float oscillator(float inc, float wave, bool morph) {
		phase += inc;
		if (phase >= 1.f)
			phase -= 1.f;
		float saw = 2.f * phase - 1.f;  // rising, steps down at phase 0
		float step = blep(phase, inc);
		if (wave <= 0.f)
			return -(saw - step);
		const float late = morph ? halfLater(phase) : phase;
		const float square = std::tanh(70.f * (2.f * late - 1.f) + 4.37f) - blep(late, inc);
		return wave >= 1.f ? square : (wave - 1.f) * (saw - step) + wave * square;
	}
	static float halfLater(float t) { return t < 0.5f ? t + 0.5f : t - 0.5f; }
	/** The knob on its way, 10 ms from end to end: no click. The switch goes at once. */
	float waveOf(const VoiceParams& p) {
		const float to = clampf(p.wave, 0.f, 1.f);
		waveNow = !p.morph || waveNow < 0.f ? to : waveNow + clampf(to - waveNow, -100.f * dt, 100.f * dt);
		return waveNow;
	}
	float waveNow = -1.f;

	/** One sample of audio, in volts: the board's circuit, the Devil Fish, or the voice of before. */
	float process(const VoiceParams& p, const VoiceInputs& in) {
		return p.devil ? run<true>(p, in) : p.model == MODEL_CLASSIC ? run<false>(p, in) : stock(p, in);
	}

	/** The stock machine (Board.hpp). */
	float stock(const VoiceParams& p, const VoiceInputs& in) {
		if (p.model != modelNow) {
			modelNow = p.model;
			board.setParts(partsOf(p.model));
		}
		// --- Gate, envelopes, accent ----------------------------------------
		if (in.gate)  // the accent line holds after the key, until the next note
			board.accent = in.accent;
		const float seconds = board.accent ? p.accentDecay * board.part.accentTime : board.part.decayMin * std::pow(board.part.decayMax / board.part.decayMin, clampf(p.decay, 0.f, 1.f));
		if (seconds != decayAt) {
			decayAt = seconds;
			decayOhms = clampf(seconds, 0.005f, 20.f) * kOhmsPerSecond;
		}
		if (in.trigger || (in.gate && !gate))
			board.strike(decayOhms);
		gate = in.gate;
		const float resKnob = clampf(p.resonance, 0.f, 1.f);
		board.envelopes(gate, decayOhms, p.accent, resKnob);
		meg = board.meg / board.part.megPeak;
		vcaEnv = board.veg;
		sweep = board.sweepWiper;

		// --- Pitch --------------------------------------------------------
		const float target = clampf(sane(in.pitch), -6.f, 6.f);
		if (in.slide && cvValid)
			cv += (target - cv) * slideCoef.get(board.part.slide, dt);
		else
			cv = target;
		cvValid = true;
		const float hz = clampf(kFreqC4 * std::exp2(cv + clampf(p.tune, -1.f, 1.f) + clampf(sane(in.fm), -6.f, 6.f) + drift), 4.f, 8000.f);
		lastHz = hz;
		const float inc = hz / osRate;

		// --- Cutoff -------------------------------------------------------
		// A patched envelope takes the place of the main one here; the accent
		// sweep keeps the internal one.
		const float env = in.filterEnvOn ? clampf(sane(in.filterEnv) * 0.1f, 0.f, 1.f) * board.part.megPeak : board.meg;
		const float cutoff = board.part.cutoffLow * std::exp2(clampf(p.cutoff, 0.f, 1.f) * board.part.cutoffOctaves + board.octaves(p.envMod, env) + clampf(in.cutoffOct, -6.f, 6.f));
		lastCutoff = cutoff;
		const float rateNext = board.rate(cutoff);
		if (rateNow < 0.f)
			rateNow = rateNext;
		const float wiper = Board::resonanceWiper(resKnob);

		// --- VCA's current --------------------------------------------------
		float amps = in.ampEnvOn ? Board::kVegAmps * clampf(in.ampEnv, 0.f, 1.f) + board.iAccentNow * std::min(1.f, 4.f * clampf(in.ampEnv, 0.f, 1.f)) : board.iVca;
		// SOFT ATTACK: it rises through a lag and falls at once; an accent keeps its snap.
		if (p.softAttack > 0.f && !board.accent && amps > softLevel)
			amps = softLevel + (amps - softLevel) * softCoef.get(p.softAttack, dt);
		softLevel = amps;
		if (in.vcaEnvOn)
			amps = 1.2f * Board::kVegAmps * clampf(sane(in.vcaEnvIn) * 0.1f, 0.f, 1.f);
		board.open1 += (amps - board.open1) * board.openK;
		board.open2 += (board.open1 - board.open2) * board.openK;
		const float ampsNext = board.open2 * clampf(sane(in.vcaCv) * 0.1f, 0.f, 1.f);
		amp = board.open2 * (1.f / Board::kVegAmps);

		// --- VCO, filter, VCA -------------------------------------------------
		if (in.sync)  // the ramp restarts, as when the VCO's reset transistor fires early
			phase = 0.f;
		const float ext = sane(in.filterIn) * 0.2f;
		const float turn = 1.f / oversample, rateStep = (rateNext - rateNow) * turn, ampsStep = (ampsNext - ampsNow) * turn;
		const float wave = waveOf(p);
		float out = 0.f, vco = 0.f, filtered = 0.f;
		for (int i = 0; i < oversample; i++) {
			phase += inc;
			if (phase >= 1.f)
				phase -= 1.f;
			const float edge = blep(phase, inc);
			vco = wave < 1.f ? (wave - 1.f) * (2.f * phase - 1.f - edge) : 0.f;
			if (wave > 0.f) {
				const float late = p.morph ? halfLater(phase) : phase;
				vco += wave * board.square(late, inc, hz, p.morph ? blep(late, inc) : edge);
			}
			float x = vco + ext;
			if (in.preFilter)
				x = in.preFilter(in.preCtx, x);
			rateNow += rateStep;
			ampsNow += ampsStep;
			const float r = in.filterFm != 0.f ? board.rate(cutoff * std::exp2(clampf(in.filterFm * vco, -6.f, 6.f))) : rateNow;
			out = board.sound(x, r, wiper, ampsNow, cutoff, filtered);
			if (oversample > 1) {
				out = decimator.process(out);
				vco = tapDecimator.process(vco);
				filtered = filterDecimator.process(filtered);
			}
		}
		rateNow = rateNext;
		ampsNow = ampsNext;
		tapVco = (5.f + 3.f * wave) * vco;  // the square leaves the shaper at 0.6 of the saw; its jack keeps +-5 V
		tapFilter = filtered * kTapFilter;
		const float volume = clampf(p.volume, 0.f, 1.f) * (1.f / 0.75f);
		out *= board.part.out * volume * volume;
		if (!std::isfinite(out)) {
			reset();
			return 0.f;
		}
		return out;
	}

	template <bool devil>
	float run(const VoiceParams& p, const VoiceInputs& in) {
		// --- Gate and envelopes -------------------------------------------
		// The gate charges both envelopes at once; they decay on their own.
		if (in.trigger || (in.gate && !gate)) {
			meg = 1.f;
			vcaEnv = 1.f;
		}
		gate = in.gate;
		float decay = in.accent ? p.accentDecay : kDecayMin * std::pow(kDecayMax / kDecayMin, clampf(p.decay, 0.f, 1.f));
		if (devil && !in.accent)
			decay = clampf(p.df.decay, 0.01f, 10.f);
		meg -= meg * megCoef.get(decay, dt);
		if (devil)
			vcaEnv -= (vcaEnv - clampf(p.df.vegSustain, 0.f, 1.f)) * vcaCoef.get(clampf(p.df.vegDecay, 0.005f, 10.f), dt);
		else
			vcaEnv -= vcaEnv * vcaCoef.get(kVcaDecay, dt);

		// Resonance knob as heard by the feedback [Open303, setResonance].
		float resKnob = clampf(p.resonance, 0.f, 1.f);
		float res = (1.f - std::exp(-3.f * resKnob)) * 1.0523957f;

		// Accent sweep: the envelope of accented notes, through the lag set by
		// the Resonance pot. C13 also discharges through it between accents.
		float accentAmount = in.accent ? clampf(p.accent, 0.f, 1.f) : 0.f;
		float pulse = in.accent ? meg : 0.f;
		float swept;
		if (!devil || p.df.sweep == DevilFish::NORMAL) {
			sweep += (pulse - sweep) * sweepCoef.get(kSweepTau * resKnob, dt);
			swept = sweep;
		}
		else if (p.df.sweep == DevilFish::OFF) {
			accentAmount = 0.f;
			sweep += (0.f - sweep) * sweepCoef.get(0.01f, dt);
			swept = sweep;
		}
		else if (p.df.sweep == DevilFish::SLOW) {  // longer to rise, twice as high, longer to cool
			sweep += (pulse - sweep) * sweepCoef.get(0.02f + 4.f * kSweepTau * resKnob, dt);
			swept = 2.f * sweep;
		}
		else {  // FAST: straight at the first accent, less at the next ones (the charge is taken off)
			sweepFast += (pulse - sweepFast) * sweepFastCoef.get(0.25f, dt);
			sweep += (std::max(0.f, 1.4f * pulse - 1.6f * sweepFast) - sweep) * sweepCoef.get(0.003f, dt);
			swept = sweep;
		}

		// --- Pitch --------------------------------------------------------
		float target = clampf(sane(in.pitch), -6.f, 6.f);
		if (in.slide && cvValid)
			cv += (target - cv) * slideCoef.get(kSlideTau, dt);
		else
			cv = target;
		cvValid = true;
		float hz = clampf(kFreqC4 * std::exp2(cv + clampf(p.tune, -1.f, 1.f) + clampf(sane(in.fm), -6.f, 6.f) + drift), 4.f, 8000.f);
		lastHz = hz;
		float inc = hz / osRate;

		// --- Cutoff -------------------------------------------------------
		// How far the envelope moves the cutoff, and from how far below the
		// knob it starts, both measured on a real unit as straight lines of
		// the Env Mod and Cut Off knobs [Open303,
		// calculateEnvModScalerAndOffset]. The result is in octaves.
		float c = clampf(p.cutoff, 0.f, 1.f), e = clampf(p.envMod, 0.f, 1.f);
		float scaleLow = 3.773996f * e + 0.736966f;
		float scaleHigh = 4.194549f * e + 0.864345f;
		float scale = scaleLow + (scaleHigh - scaleLow) * c;
		float offset = 0.048293f * c + 0.294391f;
		// A patched envelope takes the place of the main one here; the accent
		// sweep keeps the internal one, which is what charges C13.
		float env = in.filterEnvOn ? clampf(sane(in.filterEnv) * 0.1f, 0.f, 1.f) : meg;
		if (devil)  // three times as wide, and nothing at the bottom
			scale = 3.f * e * e * (4.51f + 0.55f * c);
		float octaves = scale * (env - offset) + accentAmount * swept + clampf(in.cutoffOct, -6.f, 6.f);
		float cutoff = devil ? 0.5f * kCutoffLow * std::pow(4.f * kCutoffHigh / kCutoffLow, c) * std::exp2(std::min(octaves, 8.f))
		                     : kCutoffLow * std::pow(kCutoffHigh / kCutoffLow, c) * std::exp2(octaves);
		if (devil && p.df.tracking != 0.f)  // linear in hertz, still at 2 V (the 303's C, 65.4 Hz: -2 V here)
			cutoff = clampf(cutoff + p.df.tracking * (cv + 2.f), 12.f, 20000.f);
		filter.setCutoff(cutoff);
		lastCutoff = cutoff;
		float k = kMaxFeedback * res;
		if (devil && p.df.hiReso)
			k *= 2.f;
		const float over = devil ? clampf(p.df.overdrive, 0.f, 66.6f) : 1.f;
		const float volumeNow = clampf(p.volume, 0.f, 1.f) * (1.f / 0.75f);
		const float fmDepth = devil ? p.df.filterFm : 0.f;

		// --- VCO, filter ----------------------------------------------------
		// Hard sync: the ramp restarts, as when the reset transistor of the VCO
		// fires early.
		if (in.sync)
			phase = 0.f;
		float ext = sane(in.filterIn) * 0.2f;
		const float wave = waveOf(p);
		float y = 0.f, vco = 0.f;
		for (int i = 0; i < oversample; i++) {
			vco = oscillator(inc, wave, p.morph);
			float x;
			if (devil) {  // the overdriven VCO bends in the first diodes: 3 = three times the stock level
				const float fed = over * wideHighpass.highpass(vco) + ext;
				x = 3.f * std::tanh(fed * (1.f / 3.f));
			}
			else
				x = preHighpass.highpass(vco + ext);
			if (in.preFilter)
				x = in.preFilter(in.preCtx, x);
			if (in.filterFm != 0.f)
				filter.setCutoff(cutoff * std::exp2(clampf(in.filterFm * vco, -6.f, 6.f)));
			if (fmDepth != 0.f)  // the VCA's output back into the cutoff
				filter.setCutoff(cutoff * std::exp2(clampf(fmDepth * (muffled * 0.2f), -5.f, 5.f)));
			y = filter.process(x, k);
			if (fmDepth != 0.f)
				muffled = clampf(y * (1.f + res) * kLevel * amp * volumeNow * volumeNow, -12.f, 12.f);
			if (oversample > 1) {
				y = decimator.process(y);
				vco = tapDecimator.process(vco);
			}
		}
		tapVco = 5.f * vco;
		y = postHighpass.highpass(postAllpass.allpass(y));
		// The level that the resonance takes away is partly given back
		// [Open303, TeeBeeFilter: output gain 1 + r].
		y *= 1.f + res;
		tapFilter = y * kLevel;

		// --- VCA ------------------------------------------------------------
		// The main envelope adds to the VCA, a little on every note and a lot
		// on accented ones [Open303: 0.45 + 4 * accent].
		float level = in.ampEnvOn ? clampf(in.ampEnv, 0.f, 1.f) * (1.f + (0.45f + 4.f * accentAmount) * meg) : gate ? vcaEnv + (0.45f + 4.f * accentAmount) * meg : 0.f;
		// SOFT ATTACK: the VCA's level rises through a lag and falls at once; an accent keeps its snap.
		if (p.softAttack > 0.f && !in.accent && level > softLevel)
			level = softLevel + (level - softLevel) * softCoef.get(p.softAttack, dt);
		softLevel = level;
		if (in.vcaEnvOn)
			level = clampf(sane(in.vcaEnvIn) * 0.1f, 0.f, 1.f);
		amp = declickB.lowpass(declickA.lowpass(level));
		float volume = clampf(p.volume, 0.f, 1.f) * (1.f / 0.75f);
		float out = y * (amp * clampf(sane(in.vcaCv) * 0.1f, 0.f, 1.f)) * kLevel * volume * volume;
		if (devil && over > 1.f)  // big, not deafening: about 6 dB of the drive kept (est.)
			out /= 1.f + 0.35f * std::log2(over) * 0.5f;
		if (devil && p.df.hiReso)  // it sings at several volts: held near the notes (est.)
			out /= 1.f + 14.f * res * res;  // (mot5 son) 2.2 before: +15.8 LU over the switch off
		if (devil && p.df.muffler != DevilFish::M_OFF) {
			// The bass passes, the rest is clipped, softly then nearly square.
			const float low = mufflerLow.lowpass(out), high = out - low;
			const float lim = p.df.muffler == DevilFish::M_SOFT ? 1.6f : 0.6f;
			out = 7.f * std::tanh(low * (1.f / 7.f)) + lim * std::tanh(high / lim);
		}
		if (!std::isfinite(out)) {
			reset();
			return 0.f;
		}
		return out;
	}
};

/** The output stage runs out of headroom smoothly: straight up to about 6 V,
never beyond 11 V (est.). */
inline float outputClip(float v) {
	float q = v * (1.f / 11.f);
	q *= q;
	return v / std::sqrt(std::sqrt(1.f + q * q));
}

}  // namespace tb303
