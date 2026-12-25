// HALO: the diffusion around the repeats. Free of <rack.hpp>.
//
// What is documented:
//   - "HALO is a diffusion matrix which is inserted into the feedback path, it
//     gives the character of a reverb embedded in the delay." [Erbe]
//   - "Halo adds stereo depth and space to the echoes ... adding a smear of
//     excess sound around the edges of the Repeats." "The Color parameter
//     controls the timbre of the Halo. As the Halo control increases toward
//     max, the halos get wider and denser, and are eventually injected into
//     the feedback paths along with the Repeats for further manipulation."
//     [Manual p.12]
//   - Halo sends some of each input to the opposite output [Manual p.9].
// What is estimated (est.): the structure and every number. The diffusion
// matrix is read here as four short all-passes per side with a rotation that
// mixes the sides (a lossless network: it smears and spreads without gain, so
// it can go back into the feedback paths safely), followed by a four-line
// feedback delay network mixed by a Hadamard matrix (Jot's FDN) whose tail
// goes to the output only. HALO makes the lines longer (wider), the
// all-passes, the crossing and the decay stronger (denser); the tail is
// damped by a low pass that follows the COLOR. How much is injected into the
// feedback paths is set by Engine.hpp.
#pragma once
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846  // not in strict C++17 on MinGW
#endif
#include <vector>

namespace mimeo {

/** A delay line of fixed capacity, read with linear interpolation. */
struct ShortLine {
	std::vector<float> buf;
	int mask = 0, w = 0;

	void init(int minLength) {
		int n = 1;
		while (n < minLength + 4)
			n <<= 1;
		buf.assign(n, 0.f);
		mask = n - 1;
		w = 0;
	}

	float read(float d) const {
		d = std::max(1.f, std::min(d, float(mask - 2)));
		int i = int(d);
		float f = d - i;
		float a = buf[(w - i) & mask], b = buf[(w - i - 1) & mask];
		return a + f * (b - a);
	}

	void write(float x) {
		w = (w + 1) & mask;
		buf[w] = x;
	}

	void clear() {
		std::fill(buf.begin(), buf.end(), 0.f);
	}
};

struct Allpass {
	ShortLine line;
	float process(float x, float d, float g) {
		float v = line.read(d);
		float u = x + g * v;
		line.write(u);
		return v - g * u;
	}
};

struct Halo {
	float fs = 48000.f;
	static constexpr int kStages = 4;
	Allpass ap[2][kStages];
	ShortLine fdn[4];
	float damp[4] = {};
	float dampA = 0.5f;
	float size = 0.4f, apGain = 0.5f, rotC = 1.f, rotS = 0.f;
	float fb[4] = {}, norm[4] = {};

	// (est.) the lengths in milliseconds, mutually prime-ish.
	static constexpr float kApMs[2][kStages] = {{2.3f, 4.7f, 6.3f, 9.1f}, {2.9f, 5.3f, 7.1f, 8.3f}};
	static constexpr float kLineMs[4] = {29.7f, 37.1f, 43.9f, 53.3f};

	void setSampleRate(float sr) {
		fs = sr;
		for (int c = 0; c < 2; c++)
			for (int j = 0; j < kStages; j++)
				ap[c][j].line.init(int(kApMs[c][j] * 1e-3f * fs * 1.1f));
		for (int i = 0; i < 4; i++)
			fdn[i].init(int(kLineMs[i] * 1e-3f * fs * 1.1f));
		reset();
	}

	void reset() {
		for (int c = 0; c < 2; c++)
			for (int j = 0; j < kStages; j++)
				ap[c][j].line.clear();
		for (int i = 0; i < 4; i++) {
			fdn[i].clear();
			damp[i] = 0.f;
		}
	}

	/** h: HALO 0..1; toneHz: the cut-off of the damping (from COLOR). */
	void set(float h, float toneHz) {
		h = std::max(0.f, std::min(1.f, h));
		size = 0.35f + 0.65f * h;          // wider (est.)
		apGain = 0.3f + 0.4f * h;          // denser (est.)
		float angle = 0.7f * h;            // more of each side in the other (est.)
		rotC = std::cos(angle);
		rotS = std::sin(angle);
		float t60 = 0.25f + 3.0f * h * h;  // seconds (est.)
		for (int i = 0; i < 4; i++) {
			float len = kLineMs[i] * 1e-3f * size;
			fb[i] = std::pow(10.f, -3.f * len / t60);
			// The input of each line is scaled so that the network's energy
			// gain stays near 1 whatever the decay: a long halo is longer,
			// not louder (est.).
			norm[i] = std::sqrt(1.f - fb[i] * fb[i]);
		}
		dampA = 1.f - std::exp(-2.f * float(M_PI) * std::min(toneHz, 0.45f * fs) / fs);
	}

	/** `dl`, `dr`: the diffused repeats, from a lossless network (all-passes
	and a rotation between the sides), which may go back into the feedback
	without adding gain; `tl`, `tr`: the reverberant tail grown from them,
	for the output only. */
	void process(float inL, float inR, float& dl, float& dr, float& tl, float& tr) {
		float xl = inL, xr = inR;
		for (int j = 0; j < kStages; j++) {
			xl = ap[0][j].process(xl, kApMs[0][j] * 1e-3f * fs * size, apGain);
			xr = ap[1][j].process(xr, kApMs[1][j] * 1e-3f * fs * size, apGain);
			if (j == 1) {
				float a = rotC * xl + rotS * xr;
				float b = -rotS * xl + rotC * xr;
				xl = a;
				xr = b;
			}
		}
		dl = xl;
		dr = xr;
		float y[4];
		for (int i = 0; i < 4; i++) {
			y[i] = fdn[i].read(kLineMs[i] * 1e-3f * fs * size);
			damp[i] += dampA * (y[i] - damp[i]);
			y[i] = damp[i];
		}
		// Hadamard 4x4, normalised
		float a = y[0] + y[1], b = y[0] - y[1], c = y[2] + y[3], d = y[2] - y[3];
		float m[4] = {0.5f * (a + c), 0.5f * (b + d), 0.5f * (a - c), 0.5f * (b - d)};
		fdn[0].write(norm[0] * xl + fb[0] * m[0]);
		fdn[1].write(norm[1] * xr + fb[1] * m[1]);
		fdn[2].write(norm[2] * xl + fb[2] * m[2]);
		fdn[3].write(-norm[3] * xr + fb[3] * m[3]);
		tl = 0.8f * (y[0] + y[2] - y[1]);
		tr = 0.8f * (y[1] + y[3] - y[2]);
	}
};

}  // namespace mimeo
