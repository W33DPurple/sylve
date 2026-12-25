// The engine of Belgrad (Xaoc Devices, "Model of 1976"): a dual peak
// multimode state-variable filter. Two analog state-variable cores, detuned
// symmetrically around one cutoff by SPAN, are combined in series or in
// parallel in ten ways chosen by MODE; one RESO sets the resonance of both and
// BALANCE moves it from one core to the other; the TITO switch couples the
// cores' outputs back into their own cutoffs (SM) or each other's (XM). Free
// of <rack.hpp>: the tests and the renders build it with the host compiler.
//
// Sources (ref/SOURCES.md):
//   [Manual] the operator's manual, rev. 1976/1.5 (xaocdevices.com), and
//            rev. 1976/1.0 (the same text, the drawings of the responses
//            larger); "fig. N" are its figures
//   [Spec]   the technical specification table on page 6 of rev. 1.5
// No schematic of Belgrad is published and no measurement was found: the
// structure follows the manual's descriptions and response plots, and every
// number the manual does not give is an estimate, marked "(est.)". The module
// is analog (all-analog, "dual core filter design" [Manual]); this is a model
// of its documented behaviour, not of its circuit.
//
// What is documented and followed:
//   - two state-variable cores whose inputs and outputs are combined in
//     serial and parallel configurations; ten responses, from lowpass on the
//     left of MODE to highpass on the right, described one by one with their
//     slopes [Manual pp. 4-5, figs.];
//   - FREQ: centre frequency of both cores, approx. 4 Hz to 28 kHz; V/OCT and
//     FM (through its illuminated slider) [Manual] [Spec];
//   - SPAN: both cores detuned symmetrically around the centre, "deliberately
//     non-linear" knob, the distance between the peaks "from zero up to
//     nearly eight octaves"; a bipolar CV through an illuminated attenuator
//     [Manual];
//   - RESO: overall resonance, knob plus a 0 to 8 V CV; self-oscillation
//     "with the RESO knob set around 8 (depending on the mode and other
//     settings)", one or two sine waves, tracking V/OCT; beyond, the
//     nonlinearities of the feedback paths saturate and distort the waveform
//     [Manual];
//   - BALANCE: the emphasis of the two peaks, from domination of the lower
//     through symmetry to domination of the higher, with a -5 to +5 V CV
//     [Manual, fig. 2];
//   - TITO: "internal coupling topology which applies double nonlinear
//     audio-rate modulation to the filter cores", neutral, up for
//     self-modulation (SM), down for cross-modulation (XM) [Manual, fig. 3];
//   - LEVEL: the input amplitude "up to some degree of input overdrive";
//     input 0 to 20 Vpp (10 Vpp recommended), output 0 to 20 Vpp [Manual]
//     [Spec].
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace belgrad {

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
QPAS/src/dsp/Qpas.hpp of this repository.) */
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

/** FREQ: "approximate range of 4Hz to 28kHz" [Manual]. Exponential over the
travel (est.: the law; an exponential converter is what V/OCT tracking
implies), so 12.77 octaves on the dial. */
constexpr float kMinHz = 4.f;
constexpr float kMaxHz = 28000.f;
constexpr float kC4 = 261.6256f;
const float kFreqOctaves = std::log2(kMaxHz / kMinHz);

inline float freqOctavesFromC4(float knob) {
	return std::log2(kMinHz / kC4) + kFreqOctaves * knob;
}

/** The FREQ position of C4 (0.472, a little before noon): the module starts
there, so that a self-oscillating Belgrad plays in tune with the rack. */
inline float freqKnobFor(float hz) {
	return std::log2(hz / kMinHz) / kFreqOctaves;
}

/** V/OCT: 1 V per octave [Manual], exact here (the hardware is "expected to
track about five octaves" when trimmed). FM: through its slider; the scale
is not documented, 1 V/oct with the slider at the top (est.). FINE, on the
strip added for Rack: +/-1 semitone. */
constexpr float kFmOctavesPerVolt = 1.f;
constexpr float kFineOctaves = 1.f / 12.f;

/** SPAN: the distance between the two peaks "from zero up to nearly eight
octaves", by a "deliberately non-linear" knob [Manual]. The law is not
published (est.): 7.8 octaves times the position to the power 1.5, so the
first half of the travel holds the formant distances (SPAN 2 to 4 gives 0.7
to 2 octaves, the range of the manual's vowel tip: "SPAN set between 2 and
4" [Manual]) and the second half the wide responses. The CV is bipolar,
-5 to +5 V [Manual] (the specification table accepts +/-10 V [Spec]),
scaled by its slider: 5 V with the slider at the top moves the whole travel
(est.). The sum is held inside the travel (est.). */
constexpr float kSpanMaxOctaves = 7.8f;
constexpr float kSpanLawPower = 1.5f;
constexpr float kSpanCvFullVolts = 5.f;

inline float spanPosition(float knob, float att, float cv) {
	return clampf(knob + att * cv / kSpanCvFullVolts, 0.f, 1.f);
}

inline float spanOctaves(float position) {
	return kSpanMaxOctaves * std::pow(clampf(position, 0.f, 1.f), kSpanLawPower);
}

/** RESO: knob plus a 0 to 8 V CV [Manual]; 8 V moves the whole travel
(est.). The drive rho of the resonance feedback grows linearly with the
position and reaches the oscillation threshold (rho = 1) at 8 of the dial
("RESO knob set around 8" [Manual]). A CV may push past the top of the
knob, up to 12 on the dial (est.). */
constexpr float kResoThreshold = 0.8f;
constexpr float kResoCvFullVolts = 8.f;

inline float resoPosition(float knob, float cv) {
	return clampf(knob + cv / kResoCvFullVolts, 0.f, 1.2f);
}

inline float resoDrive(float position) {
	return position / kResoThreshold;
}

/** BALANCE: -1 (the lower peak dominates) to +1 (the higher one), knob plus
a -5 to +5 V CV [Manual]; 5 V moves half the travel, from the centre to a
stop (est.). It moves resonance from one core to the other: the dominating
core's drive is raised by 20 % and the other's lowered as much (est.: fig. 2
shows one peak rising some 15 dB above the symmetric pair while the other
falls). So the dominating peak reaches self-oscillation earlier, at 6.7 on
the RESO dial: "depending on ... other settings" [Manual]. */
constexpr float kBalanceDepth = 0.2f;
constexpr float kBalanceCvFullVolts = 5.f;

inline float balanceAmount(float knob, float cv) {
	return clampf(2.f * (knob - 0.5f) + cv / kBalanceCvFullVolts, -1.f, 1.f);
}

/** LEVEL: the input gain, "up to some degree of input overdrive" [Manual].
Quadratic, unity at 6 on the dial and +8.9 dB at 10 (est.). The input
amplifier is linear up to 7.5 V and saturates softly to 10 V (est.: the
input takes 20 Vpp [Spec]; 10 Vpp, the recommended level, passes clean at
unity and starts to clip from LEVEL 7). */
constexpr float kUnityLevel = 0.6f;
constexpr float kInputRailVolts = 10.f;

inline float levelGain(float knob) {
	float k = std::max(0.f, knob) / kUnityLevel;
	return k * k;
}

/** Output: 0 to 20 Vpp [Spec], so a rail at 10 V. */
constexpr float kOutputRailVolts = 10.f;

// ---------------------------------------------------------------------------
// The ten responses
// ---------------------------------------------------------------------------

/** MODE, from the leftmost position [Manual pp. 4-5]. Core A is the lower
one (centre minus half the span), core B the higher one. */
enum Mode {
	MODE_LL,  // 1 double slope lowpass
	MODE_LB,  // 2 lowpass + bandpass
	MODE_NL,  // 3 lowpass with a notch in the passband
	MODE_NN,  // 4 double notch
	MODE_LH,  // 5 lowpass + highpass (band rejection)
	MODE_BB,  // 6 double bandpass
	MODE_HL,  // 7 bandpass (highpass into lowpass)
	MODE_HN,  // 8 highpass with a notch in the passband
	MODE_BH,  // 9 bandpass + highpass
	MODE_HH,  // 10 double slope highpass
	MODES_LEN
};

/** TITO, top to bottom as the lever goes [Manual]. */
enum Tito { TITO_SM, TITO_OFF, TITO_XM };

// ---------------------------------------------------------------------------
// One filter core
// ---------------------------------------------------------------------------

/** Damping of a core with RESO at zero: Q = 0.62 (est.; fig. 2's lowest
curve, a broad hump without a peak, and the near-flat bandpass of HL at
high span). */
constexpr float kK0 = 1.6f;

/** The resonance feedback path saturates [Manual: "the nonlinearities
inherent in the feedback paths of the filter cores"]: the feedback that
cancels the damping is k0 * rho * Vs * tanh(bp / Vs). For small signals the
damping is k0 (1 - rho), Q rises without limit as rho reaches 1 and the core
oscillates beyond; the tanh then holds the sine at the amplitude where the
mean feedback balances the damping (measured: 5.0 V peak at RESO 9, 6.3 V at 10 with
BALANCE in the middle, mode HL), and pushing further squares the wave off: "more
saturated and distorted" [Manual]. Vs = 3 V (est.). */
constexpr float kFeedbackSatVolts = 3.f;

/** The integrators of an analog core cannot swing past their supplies:
their states are softly railed at 11 V (est.). */
constexpr float kStateRailVolts = 11.f;

/** A 2-pole state-variable core with the trapezoidal integration of A. Simper
(Cytomic, "Linear Trapezoidal Integrated SVF", 2013), written from the
equations as in QPAS/src/dsp/Qpas.hpp of this repository. The nonlinear
feedback is solved by its secant: the tanh is replaced, for the sample, by
the straight line through the origin and the band-pass value (predicted by a
first solve from the previous one), so the
loop stays implicit (no extra delay: the tuning and the stability of the
linear filter are kept) while its gain falls with the level. */
struct Core {
	float ic1 = 0.f, ic2 = 0.f;
	float lp = 0.f, bp = 0.f, hp = 0.f, notch = 0.f;

	void reset() {
		ic1 = ic2 = lp = bp = hp = notch = 0.f;
	}

	/** `g` is tan(pi f / fs), `rho` the drive of the resonance. */
	static float secant(float v) {
		float u = v / kFeedbackSatVolts;
		return std::fabs(u) < 1e-4f ? 1.f : std::tanh(u) / u;
	}

	void process(float x, float g, float rho) {
		float v3 = x - ic2;
		// A first solve with the secant of the previous band-pass predicts
		// this sample's; the second solve uses the secant of the prediction.
		float k = kK0 * (1.f - rho * secant(bp));
		float a1 = 1.f / (1.f + g * (g + k));
		float v1 = a1 * ic1 + g * a1 * v3;
		k = kK0 * (1.f - rho * secant(v1));
		a1 = 1.f / (1.f + g * (g + k));
		float a2 = g * a1;
		float a3 = g * a2;
		v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = rail(2.f * v1 - ic1, kStateRailVolts);
		ic2 = rail(2.f * v2 - ic2, kStateRailVolts);
		bp = v1;
		lp = v2;
		hp = x - k * v1 - v2;
		notch = x - k * v1;  // lp + hp
	}
};

// ---------------------------------------------------------------------------
// TITO
// ---------------------------------------------------------------------------

/** "Double nonlinear audio-rate modulation" [Manual]: the resonance feedback
of a core (its band-pass times its drive rho), through a tanh, moves a cutoff
through the exponential converter (two nonlinearities). SM: each core is
modulated by its own feedback, which bends its own waveform ("radical and
textured"); XM: each by the other's, which makes sidebands between the two
peaks ("warbly and chirpy") [Manual, fig. 3]. Taking the feedback signal,
which RESO scales, rather than the output is an estimate: it makes TITO act
little with the resonance down and most "at high positions of the RESO
knob", as the manual says. The depth is not published (est.): up to 1.5
octaves, half of it reached at 2.2 V of feedback. */
constexpr float kTitoOctaves = 1.5f;
constexpr float kTitoVolts = 4.f;

inline float titoShape(float v) {
	return kTitoOctaves * std::tanh(v / kTitoVolts);
}

// ---------------------------------------------------------------------------
// Oversampling
// ---------------------------------------------------------------------------

/** A half-band low-pass (windowed sinc, Kaiser window) that doubles or halves
the sample rate. Adapted from DRIVEFX/src/dsp/Common.hpp of this repository
(same owner, GPL-3.0-or-later), in single precision. `P` is the number of
non-zero taps on each side of the middle one. */
template <int P>
struct Halfband {
	static constexpr int M = 2 * P - 1;
	float tap[P] = {};
	float up[4 * P] = {};
	float down[4 * (M + 1)] = {};
	int upPos = 0, downPos = 0;

	Halfband() {
		const double beta = 8.0;  // stop band about 80 dB down
		double sum = 0.5;
		double t[P];
		for (int i = 0; i < P; i++) {
			int k = 2 * i + 1;
			double x = (double) k / (M + 1);
			double w = bessel(beta * std::sqrt(1.0 - x * x)) / bessel(beta);
			t[i] = std::sin(kPi * k / 2.0) / (kPi * k) * w;
			sum += 2.0 * t[i];
		}
		for (int i = 0; i < P; i++)
			tap[i] = (float) (t[i] * 0.5 / (sum - 0.5));
	}

	static double bessel(double x) {
		double sum = 1.0, term = 1.0;
		for (int k = 1; k < 32; k++) {
			term *= (x / (2.0 * k)) * (x / (2.0 * k));
			sum += term;
		}
		return sum;
	}

	void reset() {
		std::fill(up, up + 4 * P, 0.f);
		std::fill(down, down + 4 * (M + 1), 0.f);
	}

	/** One sample in, two out at twice the rate. */
	void upsample(float x, float& first, float& second) {
		const int n = 2 * P;
		upPos = (upPos + n - 1) % n;
		up[upPos] = up[upPos + n] = x;
		const float* h = up + upPos;
		first = h[P];
		float acc = 0.f;
		for (int i = 0; i < P; i++)
			acc += tap[i] * (h[P - 1 - i] + h[P + i]);
		second = 2.f * acc;
	}

	/** Two samples in (the older first), one out at half the rate. */
	float downsample(float first, float second) {
		const int n = 2 * (M + 1);
		downPos = (downPos + n - 1) % n;
		down[downPos] = down[downPos + n] = first;
		downPos = (downPos + n - 1) % n;
		down[downPos] = down[downPos + n] = second;
		const float* h = down + downPos;
		float acc = 0.5f * h[M];
		for (int i = 0; i < P; i++) {
			int k = 2 * i + 1;
			acc += tap[i] * (h[M - k] + h[M + k]);
		}
		return acc;
	}
};

// ---------------------------------------------------------------------------
// The module
// ---------------------------------------------------------------------------

/** The panel's controls as the knobs read (see dsp/Panel.hpp). */
struct Controls {
	float freq = 0.5f;
	float reso = 0.f;
	float span = 0.f;
	float balance = 0.5f;
	int mode = MODE_LL;
	float level = kUnityLevel;
	int tito = TITO_OFF;
	float fmAtt = 0.f;
	float spanAtt = 0.f;
	float fine = 0.f;
};

/** The voltages at the input jacks. */
struct Inputs {
	float in = 0.f;
	float voct = 0.f;
	float fm = 0.f;
	float reso = 0.f;
	float balance = 0.f;
	float span = 0.f;
};

/** The output, and what the illuminated sliders show: the CV each lets
through, in volts. */
struct Outputs {
	float out = 0.f;
	float fmLight = 0.f;
	float spanLight = 0.f;
};

/** One channel of the module: two cores, run at twice the sample rate (up to
96 kHz; at once above) because the saturating feedback, TITO's audio-rate
FM and self-oscillation near the top of the range would otherwise fold
back. */
struct Channel {
	Core a, b;
	Halfband<16> upFilter, downFilter;
	int factor = 2;
	float sampleRate = 48000.f;
	float innerRate = 96000.f;
	float maxHz = 0.45f * 96000.f;
	uint32_t seed = 0x1234567u;
	// The knobs, smoothed so that a stepped controller (an encoder of the
	// Push) does not click (est.: 2 ms).
	Controls s;
	float smooth = 0.f;
	bool primed = false;

	void setSampleRate(float sr) {
		sampleRate = sr;
		factor = sr <= 100000.f ? 2 : 1;
		innerRate = sr * factor;
		maxHz = std::min(0.45f * innerRate, 40000.f);
		smooth = 1.f - std::exp(-1.f / (0.002f * sr));
		reset();
	}

	void reset() {
		a.reset();
		b.reset();
		upFilter.reset();
		downFilter.reset();
		primed = false;
	}

	/** A tiny noise at the cores' inputs (-120 dBV, est.): what starts a
	self-oscillation from silence, as the circuit's own noise does. */
	float noise() {
		seed = seed * 1664525u + 1013904223u;
		return ((float) (seed >> 8) / 8388608.f - 1.f) * 1e-6f;
	}

	float coefficient(float hz) {
		hz = clampf(hz, 1.f, maxHz);
		return std::tan((float) kPi * hz / innerRate);
	}

	void follow(const Controls& c) {
		if (!primed) {
			s = c;
			primed = true;
			return;
		}
		auto f = [&](float& v, float to) { v += (to - v) * smooth; };
		f(s.freq, c.freq);
		f(s.reso, c.reso);
		f(s.span, c.span);
		f(s.balance, c.balance);
		f(s.level, c.level);
		f(s.fmAtt, c.fmAtt);
		f(s.spanAtt, c.spanAtt);
		f(s.fine, c.fine);
		s.mode = c.mode;
		s.tito = c.tito;
	}

	/** The mix of the cores for a mode, A fed with x [Manual pp. 4-5]. The
	signs of the parallel sums are chosen so that the phase cancellations the
	manual describes appear: the "audible gap" between the peaks of LB and BH,
	the notch between the two peaks of BB (fig.), and the deep notch at the
	middle of the stop band of LH, which with SPAN at zero turns into a single
	peak (fig.: LP minus HP). */
	float step(int mode, float x, float gA, float gB, float rhoA, float rhoB) {
		switch (mode) {
			case MODE_LL:  // A lowpass into B lowpass: -12 dB/oct between the peaks, -24 above
				a.process(x, gA, rhoA);
				b.process(a.lp, gB, rhoB);
				return b.lp;
			case MODE_LB:  // A lowpass + B bandpass: -6 dB/oct above the higher peak
				a.process(x, gA, rhoA);
				b.process(x, gB, rhoB);
				return a.lp + b.bp;
			case MODE_NL:  // A notch into B lowpass: the notch below the lowpass corner
				a.process(x, gA, rhoA);
				b.process(a.notch, gB, rhoB);
				return b.lp;
			case MODE_NN:  // two 2-pole notches in cascade
				a.process(x, gA, rhoA);
				b.process(a.notch, gB, rhoB);
				return b.notch;
			case MODE_LH:  // A lowpass and B highpass: band rejection
				a.process(x, gA, rhoA);
				b.process(x, gB, rhoB);
				return a.lp - b.hp;
			case MODE_BB:  // two bandpasses: two formants
				a.process(x, gA, rhoA);
				b.process(x, gB, rhoB);
				return a.bp + b.bp;
			case MODE_HL:  // A highpass into B lowpass: a bandpass with a peak at each end
				a.process(x, gA, rhoA);
				b.process(a.hp, gB, rhoB);
				return b.lp;
			case MODE_HN:  // A highpass into B notch: the notch above the highpass corner
				a.process(x, gA, rhoA);
				b.process(a.hp, gB, rhoB);
				return b.notch;
			case MODE_BH:  // A bandpass + B highpass: +6 dB/oct below the lower peak
				a.process(x, gA, rhoA);
				b.process(x, gB, rhoB);
				return a.bp + b.hp;
			default:  // MODE_HH: A highpass into B highpass
				a.process(x, gA, rhoA);
				b.process(a.hp, gB, rhoB);
				return b.hp;
		}
	}

	void process(const Controls& c, const Inputs& in, Outputs& out) {
		follow(c);
		int mode = std::min(std::max(s.mode, 0), MODES_LEN - 1);

		// Centre frequency: FREQ + FINE + V/OCT + FM through its slider.
		float fm = sanitize(in.fm);
		float centre = freqOctavesFromC4(s.freq) + s.fine * kFineOctaves + sanitize(in.voct) + s.fmAtt * fm * kFmOctavesPerVolt;
		float spanCv = sanitize(in.span);
		float half = 0.5f * spanOctaves(spanPosition(s.span, s.spanAtt, spanCv));
		float hzA = kC4 * std::exp2(clampf(centre - half, -8.f, 8.f));
		float hzB = kC4 * std::exp2(clampf(centre + half, -8.f, 8.f));

		float rho = resoDrive(resoPosition(s.reso, sanitize(in.reso)));
		float bal = balanceAmount(s.balance, sanitize(in.balance));
		float rhoA = rho * (1.f - kBalanceDepth * bal);
		float rhoB = rho * (1.f + kBalanceDepth * bal);

		float x = levelGain(s.level) * sanitize(in.in, 20.f);
		float xs[2];
		if (factor == 2)
			upFilter.upsample(x, xs[0], xs[1]);
		else
			xs[0] = x;

		float gA = coefficient(hzA), gB = coefficient(hzB);
		float ys[2] = {0.f, 0.f};
		for (int i = 0; i < factor; i++) {
			float gAi = gA, gBi = gB;
			if (s.tito != TITO_OFF) {
				float modA = titoShape(s.tito == TITO_SM ? rhoA * a.bp : rhoB * b.bp);
				float modB = titoShape(s.tito == TITO_SM ? rhoB * b.bp : rhoA * a.bp);
				gAi = coefficient(hzA * std::exp2(modA));
				gBi = coefficient(hzB * std::exp2(modB));
			}
			float xi = rail(xs[i], kInputRailVolts) + noise();
			ys[i] = step(mode, xi, gAi, gBi, rhoA, rhoB);
		}
		float y = factor == 2 ? downFilter.downsample(ys[0], ys[1]) : ys[0];
		out.out = rail(y, kOutputRailVolts);
		out.fmLight = s.fmAtt * fm;
		out.spanLight = s.spanAtt * spanCv;

		if (!std::isfinite(out.out) || !std::isfinite(a.ic1 + a.ic2 + b.ic1 + b.ic2)) {
			reset();
			out.out = 0.f;
		}
	}
};

}  // namespace belgrad
