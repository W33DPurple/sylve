#pragma once
// (lot 2412, moteurs) A cube of 8 x 8 x 8 waves, all drawn by formulas (est.: the
// modules that read such cubes hold waves of their own; none is copied). Shared by
// PISTON (its X, Y, Z) and SHIFTER (its banks: Z; its shapes: X).
//   Z 0 BASIC  sine, triangle, saw, square; Y leans them
//     1 HARMON a fundamental and two harmonics that climb
//     2 FM     two sines, X the ratio, Y the depth
//     3 SYNC   a saw run faster than its period
//     4 FORMANT a sine burst that dies in the period
//     5 FOLD   a sine folded over
//     6 BITS   a counter and its own bits
//     7 DICE   spectra thrown at random (always the same ones)
// Each wave: 64 harmonics at most, 256 points, no direct part, one loudness; two
// thinner copies (16 and 4 harmonics) for the high notes.
#include <vector>

#include "Outils.hpp"

namespace moteurs {
namespace ondes {

constexpr int kSide = 8, kPoints = 256, kThin = 3;
constexpr int kHarm[kThin] = {64, 16, 4};
constexpr const char* kBankSteps = "BASIC|HARMON|FM|SYNC|FORMANT|FOLD|BITS|DICE";

struct Cube {
	std::vector<float> d;  // [z][y][x][thin][point]
	const float* wave(int x, int y, int z, int thin) const { return d.data() + (((z * kSide + y) * kSide + x) * kThin + thin) * kPoints; }
	static double draw(int x, int y, int z, double p, Rng& r) {
		const double pi2 = 6.283185307179586, s = std::sin(pi2 * p);
		switch (z) {
			case 0: {
				const double e = 0.5 - 0.055 * y, q = p < e ? 0.5 * p / e : 0.5 + 0.5 * (p - e) / (1. - e);
				const double w[4] = {std::sin(pi2 * q), 4. * std::fabs(std::fmod(q + 0.75, 1.) - 0.5) - 1., 2. * std::fmod(q + 0.5, 1.) - 1., q < 0.5 ? 1. : -1.};
				const double a = x * 3. / 7.;
				const int i = std::min(2, int(a));
				return w[i] + (w[i + 1] - w[i]) * (a - i);
			}
			case 1: return s + (0.35 + 0.09 * y) * std::sin(pi2 * p * (x + 2)) + 0.07 * y * std::sin(pi2 * p * (2 * x + 3));
			case 2: return std::sin(pi2 * p + (0.4 + 0.45 * y) * std::sin(pi2 * p * (x + 1)));
			case 3: return (2. * std::fmod(p * (1. + 0.71 * x), 1.) - 1.) * std::pow(1. - p, y / 3.5);
			case 4: return std::sin(pi2 * p * (1 + x)) * std::exp(-p * (0.5 + y)) * (1. - p);
			case 5: return std::sin(1.5707963 * (1. + 0.9 * x) * s + 0.22 * y);
			case 6: {
				const int k = int(p * 256.) & 255;
				return ((k ^ ((k * (x + 1)) >> (y >> 1)) ^ (y * 9)) & 255) / 127.5 - 1.;
			}
			default: return r.bi();
		}
	}
	Cube() : d(size_t(kSide * kSide * kSide * kThin) * kPoints) {
		std::vector<float> cs(kPoints), sn(kPoints);
		for (int i = 0; i < kPoints; i++) {
			cs[i] = float(std::cos(6.283185307179586 * i / kPoints));
			sn[i] = float(std::sin(6.283185307179586 * i / kPoints));
		}
		Rng rng;
		rng.s = 0x51D7A11u;
		std::vector<float> w(kPoints), o(kPoints);
		for (int z = 0; z < kSide; z++)
			for (int y = 0; y < kSide; y++)
				for (int x = 0; x < kSide; x++) {
					float a[65] = {}, b[65] = {};
					if (z == 7) {
						for (int h = 1; h <= 4 + 8 * x; h++) {
							const float u = rng.uni(), g = h == 1 ? 1.f : u * u * u * 2.f / std::pow(float(h), 0.15f + 0.11f * (7 - y));
							const float t = h == 1 ? 0.f : rng.uni() * 6.2831853f;
							a[h] = g * std::sin(t);
							b[h] = g * std::cos(t);
						}
					}
					else {
						for (int i = 0; i < kPoints; i++) {  // two points a step: the corners fall between
							w[i] = float(0.5 * (draw(x, y, z, (i + 0.25) / kPoints, rng) + draw(x, y, z, (i + 0.75) / kPoints, rng)));
						}
						for (int h = 1; h <= 64; h++)
							for (int i = 0; i < kPoints; i++) {
								a[h] += w[i] * cs[(h * i) & 255] * (2.f / kPoints);
								b[h] += w[i] * sn[(h * i) & 255] * (2.f / kPoints);
							}
					}
					// every wave turned until its fundamental is a sine from nought: two of
					// them mix without eating each other
					const double phi = std::atan2(a[1], b[1]), size = std::hypot(a[1], b[1]);
					if (size > 0.05)
						for (int h = 1; h <= 64; h++) {
							const double c = std::cos(h * phi), s = std::sin(h * phi), u = a[h], v = b[h];
							a[h] = float(u * c - v * s);
							b[h] = float(v * c + u * s);
						}
					float norm = 1.f;
					for (int t = 0; t < kThin; t++) {
						std::fill(o.begin(), o.end(), 0.f);
						for (int h = 1; h <= kHarm[t]; h++) {
							const float e = h > kHarm[t] * 3 / 4 ? 0.6f : 1.f;  // a softer edge: less ringing
							for (int i = 0; i < kPoints; i++)
								o[i] += e * (a[h] * cs[(h * i) & 255] + b[h] * sn[(h * i) & 255]);
						}
						if (t == 0) {
							float p = 0.f, q = 0.f;
							for (float v : o) {
								p = std::max(p, std::fabs(v));
								q += v * v;
							}
							norm = 1.f / std::max(p * 0.95f, 1.6f * std::sqrt(q / kPoints));
						}
						float* dst = d.data() + (((z * kSide + y) * kSide + x) * kThin + t) * kPoints;
						for (int i = 0; i < kPoints; i++)
							dst[i] = o[i] * norm;
					}
				}
	}
};
inline const Cube& cube() {
	static const Cube c;
	return c;
}
/// Draws the cube (some tens of milliseconds): once, out of the audio thread.
inline void warm() { (void)cube(); }

/// The wave of the moment: read at a slow tick, led from the last one to the next.
struct Morph {
	alignas(32) float t[2][kPoints + 1] = {};
	int cur = 0;
	float at = 1.f, step = 1.f;
	float kx = -9.f, ky = 0.f, kz = 0.f, kf = 0.f;
	void reset() {
		kx = -9.f;
		at = 1.f;
	}
	/// x, y, z 0..7; `f` the note against the rate; `inv` the tick's inverse.
	void aim(float x, float y, float z, float f, float inv, bool now) {
		// which thickness: the last harmonic under 0.45 of the rate, a crossfade on the way
		const float room = 0.45f / std::max(f, 1e-6f);
		float th = room >= 64.f ? 0.f : (room >= 16.f ? (64.f - room) / 48.f : (room >= 4.f ? 1.f + (16.f - room) / 12.f : 2.f));
		th = std::floor(th * 16.f) / 16.f;
		step = inv;
		if (x == kx && y == ky && z == kz && th == kf) {
			if (at < 1.f) {  // settle on the same wave
				cur ^= 1;
				std::copy(t[cur ^ 1], t[cur ^ 1] + kPoints + 1, t[cur]);
				at = 1.f;
			}
			return;
		}
		kx = x, ky = y, kz = z, kf = th;
		cur ^= 1;
		float* o = t[cur];
		std::fill(o, o + kPoints + 1, 0.f);
		const Cube& c = cube();
		const int xi = std::min(6, static_cast<int>(x)), yi = std::min(6, static_cast<int>(y)), zi = std::min(6, static_cast<int>(z)), ti = std::min(kThin - 2, static_cast<int>(th));
		for (int k = 0; k < 16; k++) {
			const float g = (k & 1 ? x - xi : 1.f - x + xi) * (k & 2 ? y - yi : 1.f - y + yi) * (k & 4 ? z - zi : 1.f - z + zi) * (k & 8 ? th - ti : 1.f - th + ti);
			if (g < 1e-4f)
				continue;
			const float* w = c.wave(xi + (k & 1), yi + (k >> 1 & 1), zi + (k >> 2 & 1), ti + (k >> 3 & 1));
			for (int i = 0; i < kPoints; i++)
				o[i] += g * w[i];
		}
		// between two waves too, one loudness (the rule of the waves themselves)
		float p = 1e-3f, q = 0.f;
		for (int i = 0; i < kPoints; i++) {
			p = std::max(p, std::fabs(o[i]));
			q += o[i] * o[i];
		}
		const float n = 1.f / std::max(p * 0.95f, 1.6f * std::sqrt(q / kPoints));
		for (int i = 0; i < kPoints; i++)
			o[i] *= n;
		o[kPoints] = o[0];
		at = now ? 1.f : 0.f;
	}
	void tick() { at = std::min(1.f, at + step); }
	/// p 0..1
	float read(float p) const {
		const float x = p * kPoints;
		const int i = std::min(kPoints - 1, static_cast<int>(x));
		const float f = x - i;
		const float *a = t[cur ^ 1], *b = t[cur];
		const float u = a[i] + (a[i + 1] - a[i]) * f, v = b[i] + (b[i + 1] - b[i]) * f;
		return u + (v - u) * at;
	}
};

}  // namespace ondes
}  // namespace moteurs
