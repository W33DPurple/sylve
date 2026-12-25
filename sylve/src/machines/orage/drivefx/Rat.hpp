// ProCo RAT: the audio path, stage by stage. No <rack.hpp>.
//
// Sources:
//   [ES]   ElectroSmash, "ProCo Rat Analysis": the schematic with its
//          parts list, and the corner frequencies worked out stage by stage.
//          ref/electrosmash_rat.txt (the page, from the Wayback Machine) and
//          ref/electrosmash_rat_schematic.jpg. Every value marked [ES] below
//          was read on that schematic.
//   [DS]   National Semiconductor, "LM108/LM208/LM308 Operational
//          Amplifiers", TL/H/7758, December 1994: the table of electrical
//          characteristics (p. 2) and the "Typical Performance
//          Characteristics LM308" (p. 5). ref/lm308_datasheet.pdf; the
//          curves used here are enlarged in ref/lm308_*.png and the figures
//          read off them are in ref/SOURCES_rat.md.
//   [Yeh09] D. Yeh, Stanford thesis, 2009: the diode parameters and the
//          equation of a diode clipper to ground (3.15). yeh_thesis.pdf
//
// The signal path of the pedal:
//   input coupling -> LM308 non-inverting amplifier (DISTORTION in its
//   feedback) -> 4.7 uF, 1 k -> two diodes to ground -> FILTER (a passive
//   low-pass) -> JFET follower -> VOLUME.
#pragma once
#include "Common.hpp"

namespace drivefx {

struct Rat {
	// --- Input ------------------------------------------------------------------
	// C1 22 nF into R2 1 M (to the 4.5 V bias): 1 / (2 pi 1e6 22e-9) = 7.2 Hz
	// [ES]. R3 1 k and C2 1 nF after it only keep radio out (159 kHz, 0.07 dB
	// down at 20 kHz) and are left out.
	static constexpr double kInputHp = 7.2;

	// --- Amplifier --------------------------------------------------------------
	// Feedback: the DISTORTION pot (100 k, audio taper) in parallel with
	// C4 = 100 pF. [ES]
	static constexpr double kDistPot = 100e3;
	static constexpr double kC4 = 100e-12;
	// Two legs from the - input to ground, [ES]:
	//   R4 47 ohm + C5 2.2 uF: open below 1 / (2 pi 47 2.2e-6) = 1539 Hz
	//   R5 560 ohm + C6 4.7 uF: open below 1 / (2 pi 560 4.7e-6) = 60 Hz
	// Gain with DISTORTION at full: 1 + 100e3 / (47 || 560) = 2307 (67 dB)
	// above 1.5 kHz, 1 + 100e3 / 560 = 180 (45 dB) between 60 Hz and 1.5 kHz,
	// 1 below 60 Hz. At the minimum the pot is a short and the gain is 1.
	static constexpr double kR4 = 47.0, kC5 = 2.2e-6;
	static constexpr double kR5 = 560.0, kC6 = 4.7e-6;
	// The LM308 with its 30 pF compensation capacitor (C3) [ES]. It is slow,
	// and that is the voice of the pedal: its gain-bandwidth product caps the
	// gain it can give at a frequency (gain x frequency <= GBW: at 67 dB the
	// stage is already rolling off at 0.45e6 / 2307 = 195 Hz), and its slew
	// rate turns the edges of what it clips into ramps.
	//
	// Gain-bandwidth product: [DS] p. 5, "Open Loop Frequency Response", the
	// curve for Cf = 30 pF. It goes through 92 dB at 10 Hz, 72 dB at 100 Hz,
	// 52 dB at 1 kHz and 32 dB at 10 kHz: 0.41 MHz at the bottom of the audio
	// band, 0.50 MHz at the top, 0.45 MHz in the middle (the drawn line is a
	// little less steep than 20 dB per decade). This is less than half of the
	// "1 MHz" one remembers for this op amp: [ES] marks 67 dB at "500 Hz" on
	// the same curve, at what is the 250 Hz position of its axis, and says in
	// its text "at 10 kHz the gain will be no more than 30 dB", which is this
	// curve (33 dB) and not 1 MHz (40 dB).
	static constexpr double kGbw = 0.45e6;  // Hz
	// Gain at 0 Hz: [DS] p. 2, "Large Signal Voltage Gain", LM308, typical
	// 300 V/mV (the guaranteed minimum is 25 V/mV). At 67 dB it costs under
	// 0.1 dB; it is there so that the open loop is the one of the curve.
	static constexpr double kOpenLoopGain = 300e3;
	// Slew rate: [DS] p. 5, "Voltage Follower Pulse Response", Cf = 30 pF.
	// The output takes 21.5 us to fall from +3.2 V to -2.9 V and 29.9 us to
	// climb from -2.8 V to +3.2 V: 0.28 V/us on the way down, 0.20 V/us on
	// the way up. The "0.3 V/us" usually quoted is the faster edge alone.
	// (Typical curves of a part measured on +/-15 V; none is published for
	// the pedal itself. The same page's "Large Signal Frequency Response"
	// gives 0.11 to 0.16 V/us for an undistorted sine, a stricter criterion.)
	static constexpr double kSlewUp = 0.20e6;  // V/s
	static constexpr double kSlewDown = 0.28e6;  // V/s
	// Swing of the LM308 around the 4.5 V bias on a 9 V supply: [DS] p. 2,
	// "Output Voltage Swing" +/-14 V typical on +/-15 V into 10 k, that is
	// 1 V short of each rail; taken to be the same on 9 V. (est.: the data
	// sheet gives no figure for so low a supply, and its "Output Swing" curve
	// shows a current limit at 5.7 mA, which is not modelled: the stage asks
	// for 3 mA into the diodes plus what the feedback legs take.)
	static constexpr double kRail = 3.5;

	// --- Clipper and FILTER -----------------------------------------------------
	// C7 4.7 uF and R6 1 k [ES] from the amplifier to the diodes D1, D2
	// (1N914 [ES]), which go to ground.
	static constexpr double kC7 = 4.7e-6, kR6 = 1e3;
	// FILTER: R7 1.5 k + the pot (100 k, audio taper) into C8 3.3 nF, all
	// [ES]: a low-pass at 1 / (2 pi (1.5e3 + P) 3.3e-9), from 32.2 kHz
	// (P = 0, knob to the left) down to 475 Hz (P = 100 k).
	static constexpr double kR7 = 1.5e3, kFilterPot = 100e3, kC8 = 3.3e-9;
	// After it [ES]: C9 22 nF into R8 1 M (7.2 Hz again, and a load ten
	// times lighter than the FILTER network at its heaviest, left out of
	// it), the 2N5458 source follower on R9 10 k, then C10 1 uF into the
	// VOLUME pot, 100 k audio: 1 / (2 pi 100e3 1e-6) = 1.6 Hz. The follower
	// is taken as a gain of 1. (est.: a real one gives about 0.9, depending
	// on the transistor; nothing published measures it on this pedal.)
	static constexpr double kFollowerHp = 7.2;
	static constexpr double kOutputHp = 1.6;

	double sampleRate = 48000.0, T = 1.0 / 192000.0;
	Oversampler os;
	OnePole inputHp, followerHp, outputHp;
	// The state at the previous step: the voltage of every capacitor, the
	// current of those that are stepped with the trapezoidal rule, and the
	// output of the op amp.
	double vC4 = 0.0, vo = 0.0;
	double vC5 = 0.0, iC5 = 0.0, vC6 = 0.0, iC6 = 0.0;
	double vC7 = 0.0, iC7 = 0.0, vC8 = 0.0, iC8 = 0.0;
	// (lot 0812E inserts, CPU) What only the knobs and the rate decide, worked
	// out when they move instead of four times a sample: the same expressions,
	// the same numbers (an exp and three pow a sample were 1/4 of the cost).
	struct Step {
		double rd = -1.0, T = 0.0;
		double k5 = 0.0, k6 = 0.0, g4 = 0.0, g5 = 0.0, gc = 0.0, sum = 0.0, a = 0.0, loop = 0.0, decay = 0.0;
	} st;
	struct Clip {
		double rf = -1.0, T = 0.0;
		double k7 = 0.0, k8 = 0.0, r6 = 0.0, rt = 0.0, r = 0.0;
	} cl;
	double vdLast = 0.0;  // the diodes' voltage at the step before (lot 0812E)
	double distAt = -1.0, distR = 0.0, filterAt = -1.0, filterR = 0.0, volumeAt = -1.0, volumeG = 0.0;

	Rat() {
		setSampleRate(48000.0);
	}

	void setSampleRate(double sr) {
		sampleRate = sr;
		os.setFactor(Oversampler::factorFor(sr));
		T = 1.0 / (sr * os.factor);
		inputHp.setCorner(kInputHp, sr);
		followerHp.setCorner(kFollowerHp, sr);
		outputHp.setCorner(kOutputHp, sr);
		reset();
	}

	void reset() {
		os.reset();
		inputHp.reset();
		followerHp.reset();
		outputHp.reset();
		vC4 = vo = 0.0;
		vC5 = iC5 = vC6 = iC6 = 0.0;
		vC7 = iC7 = vC8 = iC8 = 0.0;
		vdLast = 0.0;
	}

	static double distResistance(double distortion) {
		// Never quite a short: the equations below divide by it.
		return std::max(1.0, kDistPot * audioTaper(distortion));
	}

	static double filterResistance(double filter) {
		return kR7 + kFilterPot * audioTaper(filter);
	}

	/** The amplifier, one step at the oversampled rate.

	The LM308 is modelled as what its compensation makes of it: one pole,
	dVo/dt = 2 pi GBW (V+ - V- - Vo / A0), an integrator of the difference
	between its inputs that levels off at the gain A0 of the op amp at 0 Hz.
	Its rate cannot exceed the slew rate, which is not the same in the two
	directions, and its output stops at the rails. The feedback network gives
	V- from Vo.

	Once its capacitors are replaced by their discrete equivalents (a
	resistance and a source that carries their charge), the network is
	resistive within a step and V- = a Vo + b. The two large capacitors of
	the ground legs are slow and take the trapezoidal rule, which is exact
	enough to put the 60 Hz and 1539 Hz corners where they belong; C4 against
	47 ohm (5 ns) would ring with it and takes backward Euler. The loop of
	the op amp is stiffer still at low gain (it settles in a fraction of a
	microsecond): its equation dVo/dt = wt (Vin - (a + 1 / A0) Vo - b) is
	solved exactly over the step, an exponential towards
	(Vin - b) / (a + 1 / A0), which is right both when the step is long and
	when it is short against the loop. */
	void stepFor(double rd) {
		st.rd = rd;
		st.T = T;
		st.k5 = T / (2.0 * kC5), st.k6 = T / (2.0 * kC6);
		st.g4 = 1.0 / (kR4 + st.k5), st.g5 = 1.0 / (kR5 + st.k6);
		st.gc = kC4 / T;
		double gf = 1.0 / rd + st.gc;
		st.sum = gf + st.g4 + st.g5;
		st.a = gf / st.sum;
		st.loop = st.a + 1.0 / kOpenLoopGain;
		st.decay = std::exp(-2.0 * kPi * kGbw * T * st.loop);
	}

	double amplifier(double vin, double rd) {
		if (rd != st.rd || T != st.T)
			stepFor(rd);
		const double k5 = st.k5, k6 = st.k6, g4 = st.g4, g5 = st.g5, gc = st.gc, sum = st.sum, a = st.a, loop = st.loop;
		double e5 = vC5 + k5 * iC5, e6 = vC6 + k6 * iC6;
		// Currents at the - input: (Vo - V-) gf - gc vC4 = g4 (V- - e5) + g5 (V- - e6)
		double b = (g4 * e5 + g5 * e6 - gc * vC4) / sum;
		double settled = (vin - b) / loop;
		double next = settled + (vo - settled) * st.decay;
		// Slew rate, then the rails. Both only hold the output back, and V-
		// follows from whatever the output managed to do.
		next = clampd(next, vo - kSlewDown * T, vo + kSlewUp * T);
		vo = clampd(next, -kRail, kRail);
		double vm = a * vo + b;
		double i5 = g4 * (vm - e5), i6 = g5 * (vm - e6);
		vC5 += k5 * (i5 + iC5);
		vC6 += k6 * (i6 + iC6);
		iC5 = i5;
		iC6 = i6;
		vC4 = vo - vm;
		return vo;
	}

	/** C7 and R6, the diodes to ground, and the FILTER that loads them, one
	step. Each capacitor is in series with a resistor of 1 k or more, so
	nothing here is stiff and both take the trapezoidal rule. The diodes then
	see two sources through two resistances, that is one source through one
	resistance: the equation of diodePair() ([Yeh09] eq. (3.15), solved for
	the voltage of the diodes instead of being integrated). */
	double clipper(double v, double rFilter) {
		if (rFilter != cl.rf || T != cl.T) {
			cl.rf = rFilter;
			cl.T = T;
			cl.k7 = T / (2.0 * kC7), cl.k8 = T / (2.0 * kC8);
			cl.r6 = kR6 + cl.k7, cl.rt = rFilter + cl.k8;
			cl.r = cl.r6 * cl.rt / (cl.r6 + cl.rt);
		}
		const double k7 = cl.k7, k8 = cl.k8, r6 = cl.r6, rt = cl.rt, r = cl.r;
		double e7 = v - (vC7 + k7 * iC7), e8 = vC8 + k8 * iC8;
		double vd = diodePairFrom((e7 / r6 + e8 / rt) * r, r, vdLast, true);
		vdLast = vd;
		double i7 = (e7 - vd) / r6, i8 = (vd - e8) / rt;
		vC7 += k7 * (i7 + iC7);
		vC8 += k8 * (i8 + iC8);
		iC7 = i7;
		iC8 = i8;
		return vC8;
	}

	/** `in` and the result are Rack volts; the knobs are rotations 0..1.
	FILTER works as on the pedal: to the right it cuts more treble. Bypassed
	(a true bypass on the hardware), the input goes straight to the output. */
	double process(double in, double distortion, double filter, double volume, bool on) {
		in = sanitise(in);
		double vi = inputHp.highpass(in * kVoltsPerRackVolt);
		if (distortion != distAt) {
			distAt = distortion;
			distR = distResistance(distortion);
		}
		if (filter != filterAt) {
			filterAt = filter;
			filterR = filterResistance(filter);
		}
		double rd = distR, rf = filterR;
		double buf[4];
		os.up(vi, buf);
		for (int i = 0; i < os.factor; i++)
			buf[i] = clipper(amplifier(buf[i], rd), rf);
		double wet = os.down(buf);
		if (!std::isfinite(wet)) {
			reset();
			wet = 0.0;
		}
		// C9 into R8, then C10 into the VOLUME pot.
		wet = outputHp.highpass(followerHp.highpass(wet));
		if (volume != volumeAt) {
			volumeAt = volume;
			volumeG = audioTaper(volume);
		}
		wet *= volumeG / kVoltsPerRackVolt;
		return on ? wet : in;
	}
};

}  // namespace drivefx
