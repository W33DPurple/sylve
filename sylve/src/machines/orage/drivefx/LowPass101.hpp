// Moog moogerfooger MF-101 Lowpass Filter: a Moog ladder with its DRIVE, an
// envelope follower that opens it, and a MIX. No <rack.hpp>.
//
// Sources (in ref/):
//   [Man]  "Understanding and using your moogerfooger MF-101 Lowpass Filter",
//          Moog Music (text in manualsnet_mf101.txt): the ranges of the
//          knobs, what the switches and the lights do, the pedal inputs.
//   [Huo]  A. Huovilainen, "Non-linear digital implementation of the Moog
//          ladder filter", Proc. DAFx-04: the model of the ladder.
//          huovilainen_dafx04.pdf
//   [DAV]  S. D'Angelo, V. Valimaki, "An improved virtual analog model of the
//          Moog ladder filter", ICASSP 2013 (the authors' code:
//          MoogLadders_ImprovedModel.h): the same ladder, used here to check
//          where the stages saturate.
// Moog never published the schematic of the MF-101: the time constants of the
// envelope follower, the gain range of DRIVE and the place where the 2-pole
// output is taken are not documented and are marked (est.).
#pragma once
#include "Common.hpp"

namespace drivefx {

/** The ladder: four one-pole stages, each a differential pair of transistors
that saturates as tanh, and a feedback from the last to the first.

This is the Ladder of the Subharmonicon replica (same author), itself [Huo]:
the loop runs twice per call and the feedback is taken from the average of
the last two outputs (half a sample of delay, which keeps the resonance in
tune). The two polynomials that correct the cutoff and the resonance against
the sample rate are those of Victor Lazzarini's implementation of the paper
(Csound "moogladder"). Added here: the output of the second stage, for the
2-POLE position. */
struct Ladder {
	// Where the stages saturate, for signals normalised to +/-1. In the
	// circuit this is 1 / (2 Vt) with the signal in volts across a pair
	// ([Huo] eq. (10), [DAV]); the level at which the MF-101 drives its ladder
	// is not published, so the figure is set by ear and by one fact of [Man]:
	// with the LEVEL light yellow the sound is clean, in the red it is
	// overdriven. (est.)
	static constexpr double kThermal = 0.30;

	double stage[4] = {};
	double stageTanh[3] = {};
	double delay[6] = {};
	double sampleRate = 96000.0;
	double out2 = 0.0, out4 = 0.0;
	// (lot 0812E inserts, CPU) The corrections for a cutoff, kept while it
	// stays (an exp and two polynomials, twice a sample): the same numbers.
	double tuneHz = -1.0, tuneSr = 0.0, tuneAt = 0.0, acrAt = 0.0;

	void setSampleRate(double sr) {
		sampleRate = sr;
	}

	void reset() {
		for (double& v : stage)
			v = 0.0;
		for (double& v : stageTanh)
			v = 0.0;
		for (double& v : delay)
			v = 0.0;
		out2 = out4 = 0.0;
	}

	/** `resonance` 0..1.25; the loop oscillates on its own from 1. The
	outputs are left in out4 (24 dB per octave) and out2 (12 dB per octave). */
	void process(double in, double cutoffHz, double resonance) {
		if (cutoffHz != tuneHz || sampleRate != tuneSr) {
			tuneHz = cutoffHz;
			tuneSr = sampleRate;
			double fc = cutoffHz / sampleRate;
			if (fc > 0.4)
				fc = 0.4;
			if (fc < 1e-5)
				fc = 1e-5;
			double f = fc * 0.5;  // the loop below runs at twice the rate
			double fc2 = fc * fc;
			double fc3 = fc2 * fc;
			double fcr = 1.8730 * fc3 + 0.4955 * fc2 - 0.6490 * fc + 0.9988;
			acrAt = -3.9364 * fc2 + 1.8409 * fc + 0.9968;
			// (lot 0812E) exp in double from core/FastMathD.hpp (the same to 1e-15)
			tuneAt = (1.0 - fastd::expd(-2.0 * kPi * f * fcr)) / kThermal;
		}
		const double tune = tuneAt, acr = acrAt;
		double res4 = 4.0 * resonance * acr;

		double second = 0.0;
		for (int j = 0; j < 2; j++) {
			double input = in - res4 * delay[5];
			delay[0] = stage[0] = delay[0] + tune * (std::tanh(input * kThermal) - stageTanh[0]);
			for (int k = 1; k < 4; k++) {
				input = stage[k - 1];
				stageTanh[k - 1] = std::tanh(input * kThermal);
				stage[k] = delay[k] + tune * (stageTanh[k - 1] - (k != 3 ? stageTanh[k] : std::tanh(delay[k] * kThermal)));
				delay[k] = stage[k];
			}
			delay[5] = (stage[3] + delay[4]) * 0.5;
			delay[4] = stage[3];
			second += 0.5 * stage[1];
		}
		out4 = delay[5];
		out2 = second;
		// A filter must never hand a NaN to the rest of the patch.
		if (!std::isfinite(out4) || !std::isfinite(out2))
			reset();
	}
};

struct LowPass101 {
	struct Params {
		double cutoff = 0.5;  // rotations, 0..1
		double resonance = 0.0;
		double mix = 1.0;
		double drive = 1.0 / 3.0;
		double amount = 0.0;
		bool fourPole = true;
		bool fast = false;
		bool on = true;
	};
	struct Inputs {
		double audio = 0.0;  // Rack volts
		double cutoffCv = 0.0, resonanceCv = 0.0, amountCv = 0.0, mixCv = 0.0;
	};
	struct Outputs {
		double audio = 0.0;
		double envOut = 0.0;  // volts
		double env = 0.0;  // 0..1, the ENV light
		double level = 0.0;  // peak after DRIVE, in the units of kLevel* below
	};

	// --- CUTOFF -----------------------------------------------------------------
	// The scale printed around the knob goes from 20 to 12K, with 250 and 1K
	// on either side of the top; [Man]: "500 Hz when the knob is in
	// mid-position, and 12 kHz when the knob is clockwise". An exponential
	// law from 20 Hz to 12 kHz gives sqrt(20 x 12000) = 490 Hz at the middle.
	static constexpr double kCutoffMin = 20.0, kCutoffMax = 12000.0;
	// [Man], pedal inputs: "A voltage change of about 5 volts at the tip
	// terminal is usually equivalent to turning the corresponding knob
	// through its entire range." For CUTOFF that is log2(12000 / 20) = 9.23
	// octaves in 5 V (1.85 octave per volt, not the volt per octave of a
	// synthesiser).
	static constexpr double kCvForFullTravel = 5.0;
	// [Man], warning about oscillation: with a voltage in CUTOFF the filter
	// can be driven "as high as 40 kHz".
	static constexpr double kCutoffCeiling = 40000.0;
	static constexpr double kCutoffFloor = 5.0;  // (est.)

	// --- ENVELOPE ---------------------------------------------------------------
	// [Man]: with AMOUNT clockwise, "the envelope signal opens and closes the
	// filter as much as five octaves".
	static constexpr double kEnvOctaves = 5.0;
	// The follower: a full-wave rectifier and a smoothing filter. [Man] only
	// says that SMOOTH suits "long, rough envelopes" (guitar chords) and FAST
	// "quick and sharp" sounds (snare drum). Rise and fall times (est.):
	static constexpr double kFastAttack = 0.002, kFastRelease = 0.060;
	static constexpr double kSmoothAttack = 0.020, kSmoothRelease = 0.300;
	// ENV OUT: [Man] gives no figure; the pedal inputs of the other
	// moogerfoogers expect 0 to 5 V, so the envelope at full scale is 5 V.
	// (est.)
	static constexpr double kEnvOutVolts = 5.0;

	// --- DRIVE ------------------------------------------------------------------
	// [Man]: AUDIO IN accepts "from -16 dBm to +4 dBm": 20 dB between the
	// weakest and the strongest source that DRIVE has to bring to the same
	// level. Here: from -10 dB (left) to +20 dB (right), 0 dB at a third of
	// the travel, where 5 V in Rack is the nominal level of the ladder (the
	// LEVEL light turns yellow). (est.)
	static constexpr double kDriveMinDb = -10.0, kDriveMaxDb = 20.0;
	// LEVEL light, peak level after DRIVE (1 = 5 V at 0 dB): off, green,
	// yellow, red. [Man] gives the colours, not the thresholds. (est.)
	static constexpr double kLevelGreen = 0.1, kLevelYellow = 0.5, kLevelRed = 1.5;
	// The amplifier behind DRIVE runs on the 9 V of the pedal and has only so
	// much room: clean up to the level where the light turns red, then
	// rounding off towards a ceiling at twice that. [Man] says of that zone
	// that the sound is overdriven; the curve is not documented. (est.)
	static constexpr double kDriveKnee = 1.5, kDriveCeiling = 3.0;

	// --- RESONANCE --------------------------------------------------------------
	// [Man]: "When RESONANCE is above 8, the filter actually produces its own
	// tone." The loop of the ladder oscillates at 1, so the knob (0..10) is
	// scaled to reach 1 at 8.
	static constexpr double kResonanceAtFull = 10.0 / 8.0;

	double sampleRate = 48000.0;
	Oversampler os;
	Ladder ladder;
	double env = 0.0, levelPeak = 0.0;
	double cutoffHz = 490.0;
	// The straight signal waits for the filtered one: doubling and halving
	// the rate delays the latter by 31 samples (16 on the way up, 15 on the
	// way down, see Halfband), and MIX would comb the two otherwise.
	static constexpr int kDryDelay = 31;
	double dry[32] = {};
	int dryPos = 0;
	// (lot 0812E inserts, CPU) The laws of the knobs and the followers'
	// coefficients, worked out when they move (four pow and two exp a
	// sample): the same numbers.
	double driveAt = -1.0, driveG = 0.0, rotationAt = NAN, rotationHz = 0.0;
	double coefSr = 0.0, peakFall = 0.0, tauAt[2] = {-1.0, -1.0}, tauCoef[2] = {0.0, 0.0};

	LowPass101() {
		setSampleRate(48000.0);
	}

	void setSampleRate(double sr) {
		sampleRate = sr;
		// The ladder already runs its loop twice per call: called at twice
		// the rate (up to 96 kHz) its tanh work at four times the rate.
		os.setFactor(sr < 100000.0 ? 2 : 1);
		ladder.setSampleRate(sr * os.factor);
		reset();
	}

	void reset() {
		os.reset();
		ladder.reset();
		env = levelPeak = 0.0;
		for (double& v : dry)
			v = 0.0;
	}

	static double driveGain(double drive) {
		double db = kDriveMinDb + (kDriveMaxDb - kDriveMinDb) * clampd(drive, 0.0, 1.0);
		return std::pow(10.0, db / 20.0);
	}

	static double driveStage(double x) {
		double mag = std::fabs(x);
		if (mag <= kDriveKnee)
			return x;
		double room = kDriveCeiling - kDriveKnee;
		double y = kDriveKnee + room * std::tanh((mag - kDriveKnee) / room);
		return x < 0.0 ? -y : y;
	}

	/** Cutoff for a rotation of the knob (which a control voltage may push
	below 0 or above 1). */
	static double cutoffFor(double rotation) {
		return kCutoffMin * std::pow(kCutoffMax / kCutoffMin, rotation);
	}

	/** A pedal input: 5 V move the knob through its whole travel. */
	static double withCv(double knob, double cv) {
		return knob + sanitise(cv) / kCvForFullTravel;
	}

	void process(const Params& p, const Inputs& in, Outputs& out) {
		// 1 = 5 V in Rack at 0 dB of DRIVE. [Man]: "The DRIVE control is
		// always active, even when the MF-101 is in BYPASS mode."
		if (p.drive != driveAt) {
			driveAt = p.drive;
			driveG = driveGain(p.drive);
		}
		double raw = sanitise(in.audio) / 5.0 * driveG;
		double x = driveStage(raw);

		// LEVEL light: a peak meter that falls back in a quarter of a second.
		if (sampleRate != coefSr) {
			coefSr = sampleRate;
			peakFall = std::exp(-1.0 / (0.25 * sampleRate));
			tauAt[0] = tauAt[1] = -1.0;
		}
		levelPeak = std::max(std::fabs(x), levelPeak * peakFall);

		// Envelope follower: it rises faster than it falls, so it sits just
		// under the peaks of the signal. 1 is the nominal level.
		double rect = std::fabs(x);
		double tau = rect > env ? (p.fast ? kFastAttack : kSmoothAttack) : (p.fast ? kFastRelease : kSmoothRelease);
		int ti = rect > env ? 0 : 1;
		if (tau != tauAt[ti]) {
			tauAt[ti] = tau;
			tauCoef[ti] = 1.0 - std::exp(-1.0 / (tau * sampleRate));
		}
		env += (rect - env) * tauCoef[ti];
		// The follower of the hardware runs on a 9 V supply and cannot go on
		// rising with the input. (est.)
		double e = std::min(env, 2.0);

		double amount = clampd(withCv(p.amount, in.amountCv), 0.0, 1.0);
		double rotation = withCv(p.cutoff, in.cutoffCv);
		if (rotation != rotationAt) {
			rotationAt = rotation;
			rotationHz = cutoffFor(rotation);
		}
		// (lot 0812E) 2^x in double from core/FastMathD.hpp, exact at 0 (no envelope)
		double sweep = kEnvOctaves * amount * e;
		double hz = rotationHz * (sweep == 0.0 ? 1.0 : fastd::expd(sweep * 0.69314718055994530942));
		cutoffHz = clampd(hz, kCutoffFloor, std::min(kCutoffCeiling, 0.4 * ladder.sampleRate));
		double resonance = clampd(withCv(p.resonance, in.resonanceCv), 0.0, 1.0) * kResonanceAtFull;
		double mix = clampd(withCv(p.mix, in.mixCv), 0.0, 1.0);

		double buf[4];
		double wet;
		os.up(x, buf);
		for (int i = 0; i < os.factor; i++) {
			ladder.process(buf[i], cutoffHz, resonance);
			// 2-POLE: the output is taken after the second stage of the
			// ladder, the resonance loop still closing around all four. (est.)
			buf[i] = p.fourPole ? ladder.out4 : ladder.out2;
		}
		wet = os.down(buf);
		if (!std::isfinite(wet)) {
			reset();
			wet = 0.0;
		}

		// MIX "crossfades from the straight input signal to the filtered
		// signal" [Man].
		double straight = x;
		if (os.factor == 2) {
			straight = dry[(dryPos + 32 - kDryDelay) & 31];
			dry[dryPos] = x;
			dryPos = (dryPos + 1) & 31;
		}
		// Bypassed, the input at the gain of DRIVE (not held to the ceiling
		// of the drive stage: a bypass in Rack should not colour anything).
		double y = p.on ? straight + mix * (wet - straight) : raw;
		out.audio = 5.0 * y;
		out.env = std::min(e, 1.0);
		out.envOut = kEnvOutVolts * std::min(e, 2.0);
		out.level = levelPeak;
	}
};

}  // namespace drivefx
