// The Fold circuit of VCO B.
//
// Make Noise does not publish the DPO schematic and no analysis of its folder
// was found (ref/SOURCES.md, "Looked for and not found"). What the manual
// says [Manual p.12-13]: the Sine "is the classic waveform that would feed a
// wave folder, as utilized in both the Buchla 259 and the Buchla Music Easel
// Timbre circuits"; "the first 30 % of the parameter value acts as a VCA ...
// Then after about 30 %, the Fold circuit reaches its first threshold and from
// this point on is nothing like a VCA"; fed a symmetrical sine, "increasing the
// Fold parameter beyond 30 % results in the continuous introduction of lower
// order harmonics"; the Final output is "Max 10Vpp" [p.7].
//
// The folding stage used here is therefore the Buchla 259 timbre circuit the
// manual names (est.: that the DPO's folder has its transfer curve), as
// analysed by F. Esqueda, H. Pontynen, V. Valimaki, J. Parker, "Virtual
// analog Buchla 259 wavefolder", DAFx-17 [Esqueda] (equations and Table 1 of
// that paper): five "deadband" cells in parallel with a direct path, each an
// inverting amplifier on +/-6 V whose input node stays at 0 V until its
// output reaches a rail, at |Vin| = Vs R1 / R2 (eq. 8), and beyond follows the
// input with the slope R2 R3 / (R1 R3 + R2 R3 + R1 R2) (eq. 9):
//   cell  R1      R2     R3       threshold
//   1     10k     100k   100k     0.60 V
//   2     49.9k   100k   43.2k    2.99 V
//   3     91k     100k   56k      5.46 V
//   4     30k     100k   68k      1.80 V
//   5     68k     100k   33k      4.08 V
// Cells 4, 5 and the direct path (240k) go through an inverter; all are
// summed with 1.2 M of feedback (gain 5 on the direct path).
// The code is that of BUCHLA200/src/dsp/ComplexWave.hpp (b259::Folder) of
// this repository, same author, GPL-3.0-or-later, with one change: the 259's
// 100 pF across the summer (a 1.33 kHz low-pass, eqs. 10-11) is a part of the
// 259, not documented for the DPO, whose Final output the manual describes
// as rich in "higher order harmonics" with Spike and Glitched Triangle; it is
// left out (est.).
//
// Anti-aliasing: the transfer is made of straight segments; it is integrated
// once (first-order antiderivative anti-aliasing) and runs four times faster
// than the host.
#pragma once
#include <cmath>

namespace dpo {

struct Folder {
	static constexpr double kVs = 6.0;

	double th[5], slope[5];
	double direct = 5.0;
	double prevV = 0.0, prevG = 0.0;

	Folder() {
		const double R1[5] = {10e3, 49.9e3, 91e3, 30e3, 68e3};
		const double R2 = 100e3;
		const double R3[5] = {100e3, 43.2e3, 56e3, 68e3, 33e3};
		const double RF2 = 1.2e6;
		// Cells 1 to 3 enter the summer inverted once, cells 4 and 5 twice.
		const double sign[5] = {-1.0, -1.0, -1.0, 1.0, 1.0};
		for (int i = 0; i < 5; i++) {
			th[i] = kVs * R1[i] / R2;
			double node = R2 * R3[i] / (R1[i] * R3[i] + R2 * R3[i] + R1[i] * R2);
			slope[i] = sign[i] * node * RF2 / R3[i];
		}
		direct = RF2 / 240e3;
	}

	/** The transfer curve: output of the summer for `v` volts at the cells. */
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

	/** One oversampled step: the mean of shape() between the last input and
	this one. */
	float step(float vIn) {
		double v = vIn;
		double g = integral(v);
		double dv = v - prevV;
		double y = std::fabs(dv) > 1e-6 ? (g - prevG) / dv : shape(0.5 * (v + prevV));
		prevV = v;
		prevG = g;
		return (float) y;
	}

	void reset() {
		prevV = prevG = 0.0;
	}
};

/** The first threshold of the folder (cell 1), volts. */
static constexpr float kFoldThreshold = 0.6f;

}  // namespace dpo
