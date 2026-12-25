// Ibanez TS808 Tube Screamer: the audio path, stage by stage. No <rack.hpp>.
//
// Sources (in ref/):
//   [Yeh07]  D. Yeh, J. Abel, J. O. Smith, "Simplified, physically-informed
//            models of distortion and overdrive guitar effects pedals",
//            Proc. DAFx-07, section 4 (the overdrive pedal): the schematic
//            values of figures 14 and 15, the differential equation (22) of
//            the clipping stage and the transfer function (24) of the tone
//            stage. yeh07_dafx_distortion.pdf
//   [Yeh09]  D. Yeh, Stanford thesis, 2009: the diode parameters.
//            yeh_thesis.pdf
//   [Keen]   R. G. Keen, "The Technology of the Tube Screamer" (the reference
//            [14] of [Yeh07]): the same values, the 720 Hz corner, the gain
//            range, the pots. geofex_tstech.html
// ElectroSmash's "Tube Screamer Analysis" could not be downloaded when this
// was written (its domain no longer resolved); the values below are those of
// [Yeh07] and [Keen], which describe the same schematic.
//
// The signal path of the pedal:
//   input buffer (emitter follower) -> clipping amplifier (1/2 JRC4558, diodes
//   in the feedback) -> 1 k / 0.22 uF low-pass -> active tone control (the
//   other half) -> LEVEL -> output buffer.
#pragma once
#include "Common.hpp"

namespace drivefx {

struct Screamer {
	// --- Input buffer and coupling --------------------------------------------
	// 0.02 uF into the 510 k bias resistor of the first transistor:
	// 1 / (2 pi 510e3 0.02e-6) = 15.6 Hz. [Yeh07 4.1: fc2 = 15.6 Hz; Keen: 510 k]
	static constexpr double kInputHp = 15.6;
	// 1 uF into the 10 k that biases the + input of the clipping amplifier:
	// 1 / (2 pi 10e3 1e-6) = 15.9 Hz. [Yeh07 fig. 14 and 4.1: fc1 = 15.9 Hz]
	static constexpr double kCouplingHp = 15.9;

	// --- Clipping amplifier ---------------------------------------------------
	// Non-inverting. From the - input to ground: R1 = 4.7 k in series with
	// Cz = 0.047 uF; in the feedback: R2 = 51 k + the 500 k OVERDRIVE pot,
	// Cc = 51 pF and the two diodes head to tail, all in parallel.
	// [Yeh07 fig. 14, eq. (20)-(22); Keen]
	static constexpr double kR1 = 4.7e3;
	static constexpr double kCz = 0.047e-6;  // with R1: 1 / (2 pi R1 Cz) = 720 Hz
	static constexpr double kR2Fixed = 51e3;
	static constexpr double kR2Pot = 500e3;
	static constexpr double kCc = 51e-12;
	// Gain above 720 Hz, before the diodes conduct: 1 + R2 / R1, from
	// 1 + 51 / 4.7 = 11.9 (21.5 dB) to 1 + 551 / 4.7 = 118 (41.5 dB). Below
	// 720 Hz Cz opens the ground leg and the gain falls to 1: the bass is not
	// distorted, which is the sound of the pedal.
	//
	// What the JRC4558 can swing around its 4.5 V bias on a 9 V battery. The
	// diodes keep the output within Vi +/- 0.7 V, so this is only reached by
	// inputs no instrument gives. (est.)
	static constexpr double kRail = 3.3;

	// --- Tone stage -------------------------------------------------------------
	// [Yeh07 fig. 15 and eq. (24)]
	static constexpr double kRs = 1e3;  // series resistor after the clipper
	static constexpr double kCs = 0.22e-6;  // to ground: 1 / (2 pi 1e3 0.22e-6) = 723 Hz
	static constexpr double kRi = 10e3;  // bias of the + input, loads Rs
	static constexpr double kRf = 1e3;  // feedback of the tone amplifier
	static constexpr double kTonePot = 20e3;  // from the + to the - input
	static constexpr double kRzTone = 220.0;  // wiper to ground through 220 ohm
	static constexpr double kCzTone = 0.22e-6;  // and 0.22 uF: 3.2 kHz

	double sampleRate = 48000.0, T = 1.0 / 192000.0;
	Oversampler os;
	OnePole inputHp, couplingHp;
	// Clipping stage: the voltage of Cz, the current in R1 and the voltage V
	// across the feedback network at the previous step.
	double vCz = 0.0, lastIn = 0.0, v = 0.0;
	// Tone stage: a biquad (transposed direct form II).
	double b0 = 0.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0, z1 = 0.0, z2 = 0.0;
	double toneSet = -1.0;
	// (lot 0812E inserts, CPU) The two pots' laws (a pow each, every sample)
	// and the clipping stage's constants, worked out when they move: the same
	// expressions, the same numbers.
	double driveAt = -1.0, driveR = 0.0, levelAt = -1.0, levelG = 0.0;
	double clipR2 = -1.0, clipT = 0.0, clipK = 0.0, clipKR = 0.0, clipX = 0.0, clipR = 0.0, clipA = 0.0;

	Screamer() {
		setSampleRate(48000.0);
	}

	void setSampleRate(double sr) {
		sampleRate = sr;
		os.setFactor(Oversampler::factorFor(sr));
		T = 1.0 / (sr * os.factor);
		inputHp.setCorner(kInputHp, sr);
		couplingHp.setCorner(kCouplingHp, sr);
		toneSet = -1.0;
		reset();
	}

	void reset() {
		os.reset();
		inputHp.reset();
		couplingHp.reset();
		vCz = lastIn = v = 0.0;
		z1 = z2 = 0.0;
	}

	/** Gain of the clipping stage above 720 Hz for a rotation of OVERDRIVE,
	diodes off: 1 + R2 / R1. */
	static double driveResistance(double drive) {
		// The taper of the 500 k pot is not given by [Yeh07] or [Keen]; an
		// audio taper spreads the gain evenly over the rotation. (est.)
		return kR2Fixed + kR2Pot * audioTaper(drive);
	}

	/** One step of the clipping stage at the oversampled rate.

	The op amp holds its - input at Vi, so the current drawn by R1 and Cz is
	that of a high-pass, [Yeh07 eq. (20)]:
	    In = (Vi - vCz) / R1,   d vCz / dt = In / Cz.
	That current has to come through the feedback network, whose voltage
	V = Vo - Vi obeys, [Yeh07 eq. (22)]:
	    dV/dt = In / Cc - V / (R2 Cc) - (2 Is / Cc) sinh(V / Vt).
	With the diodes conducting this equation is stiff (51 pF against a few
	hundred ohms: 10 ns), far beyond what an explicit step can follow. The
	linear terms are integrated with the trapezoidal rule and the diode term
	with backward Euler, which damps instead of ringing; what is left to solve
	at each step has the form of diodePair(). */
	double clip(double vi, double r2) {
		if (r2 != clipR2 || T != clipT) {
			clipR2 = r2;
			clipT = T;
			clipK = T / (2.0 * kCz);
			clipKR = kR1 + clipK;
			clipX = T / (2.0 * r2 * kCc);
			clipR = T / (kCc * (1.0 + clipX));
			clipA = 1.0 + clipX;
		}
		// R1, Cz: trapezoidal.
		const double k = clipK;
		double in = (vi - vCz - k * lastIn) / clipKR;
		vCz += k * (in + lastIn);
		double inMean = 0.5 * (in + lastIn);
		lastIn = in;
		// V (1 + x) + (T / Cc) 2 Is sinh(V / Vt) = Vp (1 - x) + (T / Cc) In,
		// with x = T / (2 R2 Cc).
		const double x = clipX, r = clipR;
		double e = (v * (1.0 - x)) / clipA + r * inMean;
		v = diodePairFrom(e, r, v, true);  // (lot 0812E) from the root of the step before
		// [Yeh07 eq. (23)]: Vo = V + Vi. The clean signal is always there
		// under the clipped one.
		return clampd(v + vi, -kRail, kRail);
	}

	/** [Yeh07 eq. (24)] for a rotation `tone` of the pot (1 = treble), turned
	into a biquad by the bilinear transform [Yeh07 eq. (4)-(9)] at the
	oversampled rate, where the warping of the transform is far above the
	corners (723 Hz and 3.2 kHz). */
	void setTone(double tone) {
		// The pot of the TS808 has a special "G" taper; its curve is not in
		// the sources, a linear one is used. (est.)
		tone = clampd(tone, 0.0, 1.0);
		double rl = tone * kTonePot, rr = (1.0 - tone) * kTonePot;
		double par = rl * rr / (rl + rr);
		double y = (rl + rr) * (kRzTone + par);
		double w = y / (rl * kRf + y);
		double x = rr / (rl + rr) / ((kRzTone + par) * kCzTone);
		double wz = 1.0 / (kCzTone * (kRzTone + par));
		double wp = 1.0 / (kCs * (kRs * kRi / (kRs + kRi)));
		double gain = (rl * kRf + y) / (y * kRs * kCs);
		// H(s) = gain (s + w wz) / (s^2 + (wp + wz + x) s + wp wz)
		double c = 2.0 / T;
		double n0 = gain * w * wz, n1 = gain;
		double d0 = wp * wz, d1 = wp + wz + x;
		double a0 = d0 + d1 * c + c * c;
		b0 = (n0 + n1 * c) / a0;
		b1 = 2.0 * n0 / a0;
		b2 = (n0 - n1 * c) / a0;
		a1 = (2.0 * d0 - 2.0 * c * c) / a0;
		a2 = (d0 - d1 * c + c * c) / a0;
		toneSet = tone;
	}

	/** `in` and the result are Rack volts; the three knobs are rotations 0..1.
	With `on` false the pedal is bypassed: on the hardware the signal still
	crosses the two buffers (gain 1); here it goes straight through. */
	double process(double in, double drive, double tone, double level, bool on) {
		in = sanitise(in);
		if (std::fabs(tone - toneSet) > 1e-4)
			setTone(tone);
		double vi = couplingHp.highpass(inputHp.highpass(in * kVoltsPerRackVolt));
		if (drive != driveAt) {
			driveAt = drive;
			driveR = driveResistance(drive);
		}
		double r2 = driveR;
		double buf[4];
		os.up(vi, buf);
		for (int i = 0; i < os.factor; i++) {
			double vo = clip(buf[i], r2);
			double out = b0 * vo + z1;
			z1 = b1 * vo - a1 * out + z2;
			z2 = b2 * vo - a2 * out;
			buf[i] = out;
		}
		double wet = os.down(buf);
		if (!std::isfinite(wet)) {
			reset();
			wet = 0.0;
		}
		// LEVEL: 100 k audio pot, signal on its hot lug, wiper to the output
		// buffer. [Keen]
		if (level != levelAt) {
			levelAt = level;
			levelG = audioTaper(level);
		}
		wet *= levelG / kVoltsPerRackVolt;
		return on ? wet : in;
	}
};

}  // namespace drivefx
