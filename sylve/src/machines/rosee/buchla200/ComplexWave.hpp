// Model 259 Programmable Complex Waveform Generator, after its schematics
// (Buchla & Associates, drawings B2590-1A to 4A, rev 11/78, from Magnus
// Danielson's archive: ref/Buchla_2590_*_200.jpg), the 1981 user guide
// (ref/259_userguide_1981.pdf), Dave Brown's measurements
// (modularsynthesis.com, ref/ms_buchla259_259cwg.txt) and, for the timbre
// circuit, F. Esqueda, H. Pontynen, V. Valimaki, J. Parker, "Virtual analog
// Buchla 259 wavefolder", DAFx-17 (2017): equation and table numbers below are
// those of that paper.
//
// Two oscillators:
//   modulation oscillator: triangle core, two ranges, three waveshapes;
//   principal oscillator: triangle core shaped into a sine, a square, and the
//     "final" output: the sine through symmetry, timbre (the wavefolder),
//     order and the amplitude modulator.
// The modulation oscillator reaches the principal one through three switches
// (amplitude, pitch, timbre) and one depth, the modulation index.
//
// Both oscillators and the folder run four times faster than the host and are
// brought back through a FIR low-pass (the oscillator pair and the decimator
// are those of the Easel replica, EASEL/src/dsp/Easel.hpp, same author, GPL).
// Squares and sawtooths are band-limited (polyBLEP); the folder, which is made
// of straight segments, is anti-aliased with its antiderivative.
//
// What is estimated is tagged "(est.)".
#pragma once
#include "../SinExact.hpp"  // (v10) the sine of the library, to the bit, ten times faster
#include "Common.hpp"
#include <array>

namespace b259 {

using b200::clampf;
using b200::kPi;
using b200::sanitize;

static constexpr int kOversample = 4;

enum Range { RANGE_LOW, RANGE_HIGH, RANGE_AUTOTUNE };
enum Shape { SHAPE_SAW, SHAPE_SQUARE, SHAPE_TRIANGLE };

// ---------------------------------------------------------------------------
// Scales
// ---------------------------------------------------------------------------
// The coarse knobs are printed in octaves of A: 27.5 Hz to 7040 Hz, eight
// octaves (measured on a rebuilt unit: 29 Hz to 9.8 kHz with 440 Hz set in
// the middle). In its low range the modulation oscillator is printed .25 to
// 64 Hz: 110 times lower, "six octaves plus a tritone" (user guide).
static constexpr float kLowestHigh = 27.5f;
static constexpr float kLowestLow = 0.25f;
static constexpr float kOctaves = 8.f;
/** "The fine tuning pot has a range of about a fifth" (user guide): 3.5
semitones each way. */
static constexpr float kFineOctaves = 3.5f / 12.f;
/** The "c.v. in" jack with its inverting attenuator: R106 100k into the
summing amplifier where the keyboard input comes through R113 150k
(B2590-2A): at full it is worth 1.5 times the keyboard input. The keyboard
input is 1 V per octave here (1.2 or 2.4 V on the hardware). */
static constexpr float kCvOctavesPerVolt = 1.5f;
/** The "f.m. in" jack and the pitch modulation switch reach the reference
side of the exponential pair (R125 249k, R126 10k, C16 and C16A, B2590-2A),
as on the 208: the modulation is LINEAR and AC coupled. Depths (est.): the
frequency swings by its own value for 5 V at the jack with its knob full, and
for the modulation oscillator with the index full. */
static constexpr float kFmJackVolts = 5.f;
static constexpr float kFmIndexMax = 1.f;
/** Corner of the AC coupling of "f.m. in" (est.: C16A 2.2 uF into 249k is
0.3 Hz; 1 Hz keeps a DC offset from sitting there for long). */
static constexpr float kFmCoupling = 1.f;
/** Phase lock: how far from its turning point (in parts of a cycle) the
oscillator still lets a pulse pull it there. The knob "gain" of the phase lock
input opens it up to a quarter; the switch between the two oscillators uses a
fixed tenth (est.: the lock circuit of B2590-1A and 2A was not traced). */
static constexpr float kLockWindowMax = 0.25f;
static constexpr float kLockWindowInternal = 0.10f;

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

/** Frequency of an oscillator. `knob` and `fine` are 0..1, `octaves` what the
voltage inputs add. */
inline float frequency(float lowest, float knob, float fine, float octaves) {
	float oct = kOctaves * clampf(knob, 0.f, 1.f) + kFineOctaves * (2.f * clampf(fine, 0.f, 1.f) - 1.f) + clampf(octaves, -24.f, 24.f);
	return lowest * std::exp2(clampf(oct, -16.f, 12.f));
}

// ---------------------------------------------------------------------------
// The timbre circuit (B2590-3A; paper, section 2)
// ---------------------------------------------------------------------------
// Five "deadband" cells in parallel with a direct path. Each cell is an
// inverting amplifier (CA3160 on +/-6 V) whose input node stays at 0 V until
// its output reaches a rail, at |Vin| = Vs R1 / R2 (equation 8); beyond, the
// node follows the input with the slope R2 R3 / (R1 R3 + R2 R3 + R1 R2)
// (equation 9). Table 1, which is the drawing:
//   cell  R1            R2          R3           threshold
//   1     R238 10k      100k        R240 100k    0.60 V
//   2     R234 49.9k    100k        R236 43.2k   2.99 V
//   3     R230 91k      100k        R232 56k     5.46 V
//   4     R226 30k      100k        R228 68k     1.80 V
//   5     R222 68k      100k        R224 33k     4.08 V
// Cells 4, 5 and the direct path (R220 240k) go through an inverter (24.9k,
// R242 24.9k); all are summed by an amplifier with R245 1.2 M and C24 100 pF
// around it (equations 10 and 11): a gain of 1.2 M / 240k = 5 on the direct
// path, and a low-pass at 1 / (2 pi 1.2 M 100 pF) = 1.33 kHz.

struct Folder {
	static constexpr double kVs = 6.0;
	static constexpr float kCutoff = 1326.f;

	double th[5], slope[5];
	double direct = 5.0;
	// State
	double prevV = 0.0, prevG = 0.0;
	float lp = 0.f;

	Folder() {
		const double R1[5] = {10e3, 49.9e3, 91e3, 30e3, 68e3};
		const double R2 = 100e3;
		const double R3[5] = {100e3, 43.2e3, 56e3, 68e3, 33e3};
		const double RF2 = 1.2e6;
		// Cells 1 to 3 enter the summer directly (inverted once), cells 4 and 5
		// through the inverter (inverted twice).
		const double sign[5] = {-1.0, -1.0, -1.0, 1.0, 1.0};
		for (int i = 0; i < 5; i++) {
			th[i] = kVs * R1[i] / R2;
			double node = R2 * R3[i] / (R1[i] * R3[i] + R2 * R3[i] + R1[i] * R2);
			slope[i] = sign[i] * node * RF2 / R3[i];
		}
		direct = RF2 / 240e3;
	}

	/** Output of the summer before its capacitor, for `v` at the cells. */
	double shape(double v) const {
		double av = std::fabs(v);
		double y = direct * av;
		for (int i = 0; i < 5; i++)
			if (av > th[i])
				y += slope[i] * (av - th[i]);
		return v < 0.0 ? -y : y;
	}

	/** Antiderivative of shape(). */
	double integral(double v) const {
		double av = std::fabs(v);
		double g = 0.5 * direct * av * av;
		for (int i = 0; i < 5; i++)
			if (av > th[i])
				g += 0.5 * slope[i] * (av - th[i]) * (av - th[i]);
		return g;
	}

	/** `lpCoef` is the one-pole coefficient of C24 at the rate this is called. */
	float step(float vIn, float lpCoef) {
		double v = vIn;
		double g = integral(v);
		double dv = v - prevV;
		// The mean of shape() between the last input and this one: what a
		// band-limited version of the folded wave would give.
		double y = std::fabs(dv) > 1e-6 ? (g - prevG) / dv : shape(0.5 * (v + prevV));
		prevV = v;
		prevG = g;
		lp += ((float) y - lp) * lpCoef;
		return lp;
	}

	void reset() {
		prevV = prevG = 0.0;
		lp = 0.f;
	}
};

/** Peak of the sine at the cells, in volts, against the timbre control
(0..1). The amplifier in front of them (IC29 with the dual FET Q10/Q11 as its
variable resistor) was not read value by value; the two ends are set by what
the user guide says: "all the way to the left the final output is almost a
sine wave" (0.55 V, just under the first threshold, 0.60 V), and all five
cells in use at the right (6 V, past the last threshold, 5.46 V) (est.). */
inline float timbreDrive(float timbre) {
	return 0.55f + 5.45f * clampf(timbre, 0.f, 1.f);
}

/** FIR low-pass that brings the oversampled signals back to the host rate. */
struct Decimator {
	static constexpr int kTaps = 48;
	std::array<float, kTaps> h{};
	std::array<float, 2 * kTaps> buf{};  // (v10) twice the ring: the last kTaps always in a row
	int pos = 0;

	Decimator() {
		const float fc = 0.45f / kOversample;  // cycles per oversampled sample
		float sum = 0.f;
		for (int i = 0; i < kTaps; i++) {
			float n = i - (kTaps - 1) * 0.5f;
			float sinc = n == 0.f ? 2.f * fc : std::sin(2.f * kPi * fc * n) / (kPi * n);
			float w = 0.42f - 0.5f * std::cos(2.f * kPi * i / (kTaps - 1)) + 0.08f * std::cos(4.f * kPi * i / (kTaps - 1));
			h[i] = sinc * w;
			sum += h[i];
		}
		for (float& c : h)
			c /= sum;
	}
	void reset() {
		buf.fill(0.f);
	}
	void push(float x) {
		buf[pos] = buf[pos + kTaps] = x;
		if (++pos >= kTaps)
			pos = 0;
	}
	/// (2026-11-20, perf) The same sum in the same order as before (taps 0..47
	/// over buf[pos..] then buf[..pos)), without a modulo at each tap; kept
	/// scalar (novector) so that the floats add up exactly as they did.
	float read() const {
		float y = 0.f;
#pragma GCC novector
		for (int i = 0; i < kTaps; i++)
			y += h[i] * buf[pos + i];
		return y;
	}
};

// ---------------------------------------------------------------------------
// The module
// ---------------------------------------------------------------------------

struct Params {
	// Modulation oscillator
	float modFrequency = 0.5f;   // 0..1
	float modFine = 0.5f;        // 0..1
	float modFm = 0.f;           // 0..1, the knob of "f.m. in"
	float modCv = 0.f;           // -1..1, the inverting attenuator of "c.v. in"
	int range = RANGE_HIGH;
	int shape = SHAPE_TRIANGLE;
	// What it does to the principal oscillator
	bool phaseLock = false, amplitudeMod = false, pitchMod = false, timbreMod = false;
	float index = 0.f;           // 0..1
	float indexCv = 0.f;         // -1..1
	// Principal oscillator
	float frequency = 0.5f;
	float fine = 0.5f;
	float fm = 0.f;
	float cv = 0.f;
	float lockGain = 0.f;        // 0..1
	float timbre = 0.f;          // 0..1
	float timbreCv = 0.f;        // -1..1
	float symmetry = 1.f;        // 0 even .. 1 odd
	float order = 0.5f;          // 0 low .. 1 high
};

struct Inputs {
	float modFm = 0.f, modCv = 0.f, modKeyboard = 0.f;
	float indexCv = 0.f;
	float fm = 0.f, cv = 0.f, keyboard = 0.f;
	float lock = 0.f;
	float timbreCv = 0.f, symmetryCv = 0.f, orderCv = 0.f;
};

struct Outputs {
	float modTriangle = 0.f;   // audio, +/-5 V
	float modCv = 0.f;         // 0..10 V
	float modSignal = 0.f;     // audio, +/-5 V
	float sine = 0.f, square = 0.f, final = 0.f;
	float symmetryLight = 0.f, orderLight = 0.f;
};

struct Engine {
	float sampleRate = 48000.f;
	float osRate = 48000.f * kOversample;
	// Oscillators
	float modPhase = 0.f, phase = 0.f;
	float modSquare = 1.f;
	b200::PulseInput lockIn;
	// AC coupling of the f.m. inputs
	// (double: at 192 kHz a float stops short of a steady voltage)
	double fmZ = 0.0, modFmZ = 0.0, fmCoef = 0.0;
	float finalDc = 0.f, dcCoef = 0.f;
	// Controls moved by hand step sixty times a second: smoothed.
	float timbreS = 0.f, indexS = 0.f, symmetryS = 1.f, orderS = 0.5f, smoothCoef = 1.f;
	Folder folder;
	float folderCoef = 1.f;
	/** Level of the unfolded sine at timbre 0, to bring the folder's output
	back to the level of the sine. */
	float folderUnity = 1.f;
	Decimator decSquare, decFinal, decMod;
	/// (v10, ROSEE perf) Only `final` is wanted (ROSEE reads nothing else): the
	/// square and the modulation signal are not filtered back (two FIR of 48
	/// taps a sample); `final` is computed exactly as before.
	bool finalOnly = false;
	/// (v10) frequency() again only when what it reads moved (two exp2 a sample).
	struct HzOf {
		float lowest = -1.f, knob = 0.f, fine = 0.f, oct = 0.f, hz = 0.f;
		float get(float l, float k, float f, float o) {
			if (l != lowest || k != knob || f != fine || o != oct) {
				lowest = l;
				knob = k;
				fine = f;
				oct = o;
				hz = frequency(l, k, f, o);
			}
			return hz;
		}
	} modHzOf, hzOf;

	Engine() {
		folderUnity = (float) folder.shape(timbreDrive(0.f));
		setSampleRate(48000.f);
	}

	void setSampleRate(float sr) {
		sampleRate = clampf(sr, 8000.f, 768000.f);
		osRate = sampleRate * kOversample;
		folderCoef = 1.f - std::exp(-2.f * kPi * Folder::kCutoff / osRate);
		fmCoef = 1.0 - std::exp(-2.0 * kPi * kFmCoupling / sampleRate);
		smoothCoef = 1.f - std::exp(-1.f / (0.004f * sampleRate));
		// 5 Hz (est.)
		dcCoef = 1.f - std::exp(-2.f * kPi * 5.f / sampleRate);
	}

	void reset() {
		modPhase = phase = 0.f;
		modSquare = 1.f;
		lockIn.high = false;
		fmZ = modFmZ = 0.0;
		finalDc = 0.f;
		folder.reset();
		decSquare.reset();
		decFinal.reset();
		decMod.reset();
	}

	/** Pulls `ph` to its turning point if it is within `window` of it. */
	static void lock(float& ph, float window) {
		if (ph > 1.f - window || ph < window)
			ph = 0.f;
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		// --- Frequencies, once per host sample ---
		float modLowest = p.range == RANGE_LOW ? kLowestLow : kLowestHigh;
		float modCv = sanitize(in.modKeyboard) + kCvOctavesPerVolt * clampf(p.modCv, -1.f, 1.f) * sanitize(in.modCv);
		float modHz = modHzOf.get(modLowest, p.modFrequency, p.modFine, modCv);
		float cv = sanitize(in.keyboard) + kCvOctavesPerVolt * clampf(p.cv, -1.f, 1.f) * sanitize(in.cv);
		float hz = hzOf.get(kLowestHigh, p.frequency, p.fine, cv);

		// The f.m. jacks: AC coupled, linear.
		float fmIn = sanitize(in.fm), modFmIn = sanitize(in.modFm);
		fmZ += fmCoef * (fmIn - fmZ);
		modFmZ += fmCoef * (modFmIn - modFmZ);
		float fmJack = clampf(p.fm, 0.f, 1.f) * (float) (fmIn - fmZ) / kFmJackVolts;
		float modFmJack = clampf(p.modFm, 0.f, 1.f) * (float) (modFmIn - modFmZ) / kFmJackVolts;
		// Through zero is not possible: the current of the pair cannot reverse.
		modHz = clampf(modHz * std::max(1.f + modFmJack, 0.f), 0.f, 0.45f * osRate);

		timbreS += smoothCoef * (clampf(p.timbre, 0.f, 1.f) - timbreS);
		indexS += smoothCoef * (clampf(p.index, 0.f, 1.f) - indexS);
		symmetryS += smoothCoef * (clampf(p.symmetry, 0.f, 1.f) - symmetryS);
		orderS += smoothCoef * (clampf(p.order, 0.f, 1.f) - orderS);
		float index = clampf(indexS + 0.1f * clampf(p.indexCv, -1.f, 1.f) * sanitize(in.indexCv), 0.f, 1.f);
		float timbre = timbreS + 0.1f * clampf(p.timbreCv, -1.f, 1.f) * sanitize(in.timbreCv);
		// Symmetry and order: the jack is not attenuated, 10 V for the whole knob.
		float symmetry = clampf(symmetryS + 0.1f * sanitize(in.symmetryCv), 0.f, 1.f);
		float order = clampf(orderS + 0.1f * sanitize(in.orderCv), 0.f, 1.f);

		bool lockPulse = lockIn.process(sanitize(in.lock));
		float lockWindow = kLockWindowMax * clampf(p.lockGain, 0.f, 1.f);

		float modDt = modHz / osRate;
		float modOut = 0.f, modTri = 0.f, lastSine = 0.f;
		// (v10) finalOnly: what `final` does not hear is not computed.
		const bool modHeard = !finalOnly || ((p.pitchMod || p.timbreMod || p.amplitudeMod) && index != 0.f);
		for (int k = 0; k < kOversample; k++) {
			// --- Modulation oscillator ---
			modPhase += modDt;
			if (modPhase >= 1.f)
				modPhase -= 1.f;
			if (modHeard) {
			modTri = 1.f - 4.f * std::fabs(modPhase - 0.5f);
			// "The sawtooth output is actually the reverse of what the label
			// shows. It has a short rise time and a long decay."
			float saw = 1.f - 2.f * modPhase + polyBlep(modPhase, modDt);
			float sq = modPhase < 0.5f ? 1.f : -1.f;
			sq += polyBlep(modPhase, modDt);
			float half = modPhase + 0.5f;
			if (half >= 1.f)
				half -= 1.f;
			sq -= polyBlep(half, modDt);
			modOut = p.shape == SHAPE_SAW ? saw : (p.shape == SHAPE_SQUARE ? sq : modTri);
			}

			// --- Principal oscillator ---
			float deviation = fmJack + (p.pitchMod ? kFmIndexMax * index * modOut : 0.f);
			float dt = clampf(hz * std::max(1.f + deviation, 0.f) / osRate, 0.f, 0.45f);
			phase += dt;
			bool wrapped = false;
			if (phase >= 1.f) {
				phase -= 1.f;
				wrapped = true;
			}
			if (k == 0 && lockPulse && lockWindow > 0.f)
				lock(phase, lockWindow);
			// The switch "phase lock": from the principal oscillator to the
			// modulation oscillator.
			if (wrapped && p.phaseLock)
				lock(modPhase, kLockWindowInternal);

			float sine = rosee::sinExact(2.f * kPi * phase);
			float square = 0.f;
			if (!finalOnly) {
				square = phase < 0.5f ? 1.f : -1.f;
				square += polyBlep(phase, dt);
				float h2 = phase + 0.5f;
				if (h2 >= 1.f)
					h2 -= 1.f;
				square -= polyBlep(h2, dt);
			}

			// Symmetry (B2590-3A): a comparator (IC25) and a gate (IC23) turn
			// the sine into its rectified version, which holds the even
			// harmonics only; a vactrol blends it with the sine itself, which
			// gives odd harmonics only once folded. Law of the blend (est.):
			// linear.
			float even = 2.f * std::fabs(sine) - 1.f;
			float source = even + symmetry * (sine - even);
			// Timbre: the level into the folder, moved by the modulation
			// oscillator when its switch is on (half the travel each way at
			// full index, est.).
			float t = timbre + (p.timbreMod ? 0.5f * index * modOut : 0.f);
			float folded = folder.step(timbreDrive(t) * source, folderCoef) / folderUnity;
			// Order (B2590-4A): two vactrols driven by the pair Q12/Q13 cross
			// from the wave before the folder ("low") to the folded one
			// ("high"). Law (est.): linear.
			float final = source + order * (folded - source);
			// Amplitude modulation: complete at full index (est.; on the
			// hardware it depends on a vactrol and goes well beyond).
			if (p.amplitudeMod)
				final *= 1.f - 0.5f * index * (1.f - modOut);

			lastSine = sine;
			decFinal.push(final);
			if (!finalOnly) {
				decSquare.push(square);
				decMod.push(modOut);
			}
		}

		// The sine holds nothing above its own frequency: no need to filter it.
		out.sine = 5.f * lastSine;
		out.square = finalOnly ? 0.f : 5.f * decSquare.read();
		// The outputs are capacitively coupled: the rectified wave of "even"
		// would otherwise sit above zero.
		float final = 5.f * decFinal.read();
		finalDc += dcCoef * (final - finalDc);
		out.final = clampf(final - finalDc, -12.f, 12.f);
		out.modSignal = finalOnly ? 0.f : 5.f * decMod.read();
		out.modTriangle = 5.f * modTri;
		// "The modulation output is a +/-2V output while the CV output is a 0
		// to 10V output" (Dave Brown).
		out.modCv = clampf(5.f + 5.f * modOut, 0.f, 10.f);
		out.symmetryLight = symmetry;
		out.orderLight = order;
	}
};

}  // namespace b259
