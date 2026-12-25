#pragma once
// (lot 2412, moteurs) CURSUS: a wavetable drawn as it plays from orthogonal
// functions, after the Cursus Iteritas (Noise Engineering), written from its manual
// (ref/moteurs/cursus/SOURCES.md).
//
// Documented:
//   32 volumes, a band-pass over them: CENTER the loudest function, WIDTH how many
//   round it, TILT the low or the high side louder, STRUCTURE only the even ones,
//   all, only the odd ones; three sets: Fourier (sines), Daubechies 4 (wavelets),
//   Walsh; the inverse transform gives the wave, normalised; EDGE leads the reading
//   of the table from cubic curves to bare steps; FOLD, a folder; soft clipping.
// (est.): 64 points a table; the bell of the band-pass; which wavelets a volume
// drives (two neighbours of the usual pyramid each); a Hermite cubic (the manual: a
// spline); the folder's shape. Not kept: the module's sample rate tied to the note;
// here four times the rate and a filter, and sines over the top of the band stay out.
#include "Outils.hpp"

namespace moteurs {
namespace cursus {

enum Set { FOURIER, DAUB, WALSH, kSets };
constexpr const char* kSetSteps = "FOURIER|DAUBECH|WALSH";
constexpr int kBands = 32, kPoints = 64;

struct Basis {
	float w[kSets][kBands][kPoints];
	Basis() {
		for (int b = 0; b < kBands; b++)
			for (int i = 0; i < kPoints; i++) {
				w[FOURIER][b][i] = float(std::sin(6.283185307179586 * (b + 1) * i / kPoints));
				// Walsh in the order of its sign changes: the Gray code of the
				// sequency, its bits turned round, against those of the point.
				const int seq = 2 * b + 1, gray = seq ^ (seq >> 1);
				int bits = 0;
				for (int k = 0; k < 6; k++)
					bits ^= (gray >> k & 1) & (i >> (5 - k) & 1);
				w[WALSH][b][i] = bits ? -1.f : 1.f;
			}
		const double r3 = std::sqrt(3.), n = 4. * std::sqrt(2.);
		const double h[4] = {(1 + r3) / n, (3 + r3) / n, (3 - r3) / n, (1 - r3) / n}, g[4] = {h[3], -h[2], h[1], -h[0]};
		for (int b = 0; b < kBands; b++) {
			double c[kPoints] = {};
			c[2 * b + 1] = 1.;
			if (2 * b + 2 < kPoints)
				c[2 * b + 2] = 0.6;
			for (int len = 1; len < kPoints; len *= 2) {  // the pyramid, from the coarse to the fine
				double o[kPoints] = {};
				for (int k = 0; k < len; k++)
					for (int j = 0; j < 4; j++)
						o[(2 * k + j) % (2 * len)] += c[k] * h[j] + c[len + k] * g[j];
				for (int i = 0; i < 2 * len; i++)
					c[i] = o[i];
			}
			for (int i = 0; i < kPoints; i++)
				w[DAUB][b][i] = float(c[i] * 2.);
		}
	}
};
inline const Basis& basis() {
	static const Basis b;
	return b;
}
inline void warm() { (void)basis(); }

struct Source {
	float isr = 1.f / 48000.f;
	Duck duck;
	DcBlock dc;
	Down4 dn;
	float ph = 0.f, edge = 0.f, fold = 1.f;
	alignas(32) float tab[2][kPoints + 4] = {};
	int cur = 0, tick = 64, left = 0;
	float at = 0.f, key[6] = {-9.f}, k = 0.01f;
	bool fresh = true;
	Source() { (void)basis(); }
	void setSampleRate(float s) {
		isr = 1.f / s;
		tick = std::max(1, static_cast<int>(s / 750.f + 0.5f));
		k = 1.f - std::exp(-1.f / (0.002f * s));
		duck.setSampleRate(s);
		dc.setSampleRate(s);
		reset();
	}
	void reset() {
		ph = 0.f;
		dn.reset();
		dc.reset();
		fresh = true;
		left = 0;
		key[0] = -9.f;
	}
	void start(bool sync) {
		if (sync)
			ph = 0.f;
		left = 0;
	}
	void draw(float* t, float f, float center, float width, float structure, float tilt) {
		const Basis& B = basis();
		std::fill(t, t + kPoints + 4, 0.f);
		const float c = 31.f * center * (0.4f + 0.6f * center), w = 0.45f + 31.f * width * width;
		for (int b = 0; b < kBands; b++) {
			const float d = (b - c) / w;
			float g = std::exp(-d * d) * std::max(0.f, 1.f + tilt * clampf(2.f * d, -1.f, 1.f) * 0.98f);
			g *= (b & 1) ? std::min(1.f, 1.f - structure) : std::min(1.f, 1.f + structure);  // b = 0: the first harmonic, odd
			if (duck.now == FOURIER)
				g *= clampf((0.46f - f * (b + 1)) * 20.f, 0.f, 1.f);
			if (g < 1e-4f)
				continue;
			const float* s = B.w[duck.now][b] ;
			for (int i = 0; i < kPoints; i++)
				t[i + 1] += g * s[i];
		}
		float p = 0.f, e = 0.f;
		for (int i = 1; i <= kPoints; i++) {
			p = std::max(p, std::fabs(t[i]));
			e += t[i] * t[i];
		}
		e = std::sqrt(e / kPoints);
		const float n = 1.f / (0.5f * p + 0.85f * e + 0.02f);
		for (int i = 1; i <= kPoints; i++)
			t[i] *= n;
		t[0] = t[kPoints];
		t[kPoints + 1] = t[1];
		t[kPoints + 2] = t[2];
		t[kPoints + 3] = t[3];
	}
	/// One sample, about +-4 V. `structure`, `tilt` -1..1, the others 0..1.
	float process(float hz, int set, float center, float width, float structure, float tilt, float edgeAmt, float foldAmt) {
		duck.tick(set);
		const float f = std::min(hz * isr, 0.25f);
		if (left-- <= 0) {
			left = tick - 1;
			const float now[6] = {clampf(center, 0.f, 1.f), clampf(width, 0.f, 1.f), clampf(structure, -1.f, 1.f), clampf(tilt, -1.f, 1.f), static_cast<float>(duck.now), duck.now == FOURIER ? std::floor(f * 256.f) : 0.f};
			bool same = true;
			for (int i = 0; i < 6; i++)
				same &= now[i] == key[i];
			if (!same || at < 1.f) {
				std::copy(now, now + 6, key);
				cur ^= 1;
				draw(tab[cur], f, now[0], now[1], now[2], now[3]);
				at = fresh ? 1.f : 0.f;
				if (same)
					at = 0.f;
			}
		}
		const float we = clampf(edgeAmt, 0.f, 1.f), wf = pow2(3.f * clampf(foldAmt, 0.f, 1.f));
		edge = fresh ? we : edge + k * (we - edge);
		fold = fresh ? wf : fold + k * (wf - fold);
		fresh = false;
		at = std::min(1.f, at + 1.f / tick);
		const float *A = tab[cur ^ 1], *B = tab[cur];
		for (int q = 0; q < 4; q++) {
			ph += 0.25f * f;
			if (ph >= 1.f)
				ph -= 1.f;
			const float x = ph * kPoints;
			const int i = std::min(kPoints - 1, static_cast<int>(x));
			const float t = x - i;
			float p[4];
			for (int j = 0; j < 4; j++)
				p[j] = A[i + j] + (B[i + j] - A[i + j]) * at;
			const float c = 0.5f * (p[2] - p[0]), v = p[1] - p[2], w = c + v, a = w + v + 0.5f * (p[3] - p[1]);
			const float y = mixf((((a * t) - (w + a)) * t + c) * t + p[1], p[1], edge) * 0.8f * fold;
			// the folder: a triangle, straight under 1, its corners softened
			dn.push(softClip(1.2f * (4.f * std::fabs(wrap01(y * 0.25f + 0.75f) - 0.5f) - 1.f)));
		}
		return dc.process(dn.out()) * 4.f * duck.g * kOutGain[duck.now];
	}
	static constexpr float kOutGain[kSets] = {1.f, 1.f, 1.f};
};

}  // namespace cursus
}  // namespace moteurs
