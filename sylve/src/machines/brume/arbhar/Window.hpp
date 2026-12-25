// The grain window [Manual p.20]: "If the knob is in the centre position, the
// grain window is set to a Gaussian shape ... Turning the knob anticlockwise
// from the centre position smoothly morphs the grain window to a square shape
// ... Turning the knob clockwise ... smoothly morphs the grain window to a
// descending sawtooth shape".
//
// The three shapes are those of the manual; their exact curves and the way
// one morphs into the next are estimates:
//   Gaussian  exp(-0.5 ((t - 0.5) / 0.17)^2), lifted so that it starts and
//             ends at zero (est.);
//   square    flat, with ramps of 1.5 % of the grain at each end so that the
//             grains do not click (est.);
//   sawtooth  a rise in 1.5 % of the grain, then a straight fall to zero
//             (est.);
//   morph     a crossfade of the curves (est.).
// The shapes are tabulated once: kShapes rows of kPoints points, read with a
// linear interpolation along the grain; a grain takes the row of the knob
// when it starts and keeps it [Manual p.20: the parameters are set at the
// start of each grain].
#pragma once

#include <vector>

#include "Common.hpp"

namespace arbhar {

struct WindowTable {
	static constexpr int kShapes = 65;
	static constexpr int kPoints = 1024;
	std::vector<float> table;   // kShapes rows of kPoints + 1 points
	float meanSquare[kShapes];  // the mean of w^2 of each row (for levelling)

	static float gauss(float t) {
		const float s = 0.17f;
		float e = std::exp(-0.5f * (0.5f / s) * (0.5f / s));
		float g = std::exp(-0.5f * ((t - 0.5f) / s) * ((t - 0.5f) / s));
		return std::max(0.f, (g - e) / (1.f - e));
	}
	static float square(float t) {
		const float r = 0.015f;
		return std::min(1.f, std::min(t / r, (1.f - t) / r));
	}
	static float saw(float t) {
		const float r = 0.015f;
		if (t < r)
			return t / r;
		return std::max(0.f, (1.f - t) / (1.f - r));
	}

	/** The curve of knob position `x` (0 = square, 0.5 = Gaussian, 1 = saw) at
	the fraction `t` of the grain. */
	static float shape(float x, float t) {
		t = clampf(t, 0.f, 1.f);
		if (x < 0.5f) {
			float a = (0.5f - x) / 0.5f;
			return (1.f - a) * gauss(t) + a * square(t);
		}
		float b = (x - 0.5f) / 0.5f;
		return (1.f - b) * gauss(t) + b * saw(t);
	}

	WindowTable() {
		table.resize((size_t) kShapes * (kPoints + 1));
		for (int s = 0; s < kShapes; s++) {
			float x = (float) s / (kShapes - 1);
			double sq = 0.0;
			for (int i = 0; i <= kPoints; i++) {
				float w = shape(x, (float) i / kPoints);
				table[(size_t) s * (kPoints + 1) + i] = w;
				if (i < kPoints)
					sq += (double) w * w;
			}
			meanSquare[s] = (float) (sq / kPoints);
		}
	}

	/** The row nearest the knob position. */
	static int rowOf(float x) {
		return clampi((int) std::lround(clampf(x, 0.f, 1.f) * (kShapes - 1)), 0, kShapes - 1);
	}

	/** The window of row `row` at the fraction `t` (0..1) of the grain. */
	float at(int row, float t) const {
		float p = clampf(t, 0.f, 1.f) * kPoints;
		int i = std::min((int) p, kPoints - 1);
		float f = p - i;
		const float* r = &table[(size_t) row * (kPoints + 1)];
		return r[i] + f * (r[i + 1] - r[i]);
	}
};

}  // namespace arbhar
