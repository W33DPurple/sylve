#pragma once
// (lot 10) ECORCE's precise bands: six, beside the 550B. A bell, a low or a high shelf, a notch; any frequency
// from 20 Hz to 20 kHz, +-12 dB by 0.1, Q 0.3 to 12; on the whole sound, its middle or its sides; each still, or
// dynamic: over a threshold it goes down (a de-esser, a resonance of the lows held) or up by its own depth.
// Pure C++17, nothing allocated.
//
// The sections are not the bilinear ones (squeezed under half the rate: 1 dB off at 10 kHz, measured in
// tests/moteurs/ecorce_mesures.cpp): the poles are those of the analogue circuit sampled (impulse invariance), the
// zeros are solved so that the gain is the analogue one at 0 Hz, at the band's frequency and at a third point.
// The method is published: M. Vicanek, "Matched Second Order Digital Filters" (2016). They run at twice the rate under
// 80 kHz, inside the resampling the 550B has anyway (Chain.hpp): no more delay. Under 0.12 dB off the analogue
// to 16 kHz, at 44.1 and 48 kHz, whatever the settings.
#include "Loudness.hpp"  // Biquad
#include "Tone.hpp"      // rbjBandpass

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ecorce {

enum EqPart { EQ_STEREO, EQ_MID, EQ_SIDE };
enum PeqKind { PQT_OFF, PQT_BELL, PQT_LOW, PQT_HIGH, PQT_NOTCH, PQT_COUNT };
constexpr int kPeqBands = 6;
constexpr double kPeqShelfQ = 2.0;  // a shelf goes no steeper: over it, its two bumps pass its own gain

struct PeqBand {
	int type = PQT_OFF;
	float hz = 1000.f, gain = 0.f, q = 1.f;
	int part = EQ_STEREO;
	float dyn = 0.f, thr = -30.f;  // dB it moves by at most (0 = still), dBFS it moves over
};

/// |H|^2 of the analogue band at `x` times its frequency.
inline double peqAnalog(int kind, double x, double gainDb, double q) {
	const double A = std::pow(10.0, gainDb / 40.0), x2 = x * x;
	auto mag = [x2](double a, double b, double c) {  // |a s^2 + b s + c|^2 at s = jx
		const double re = c - a * x2;
		return re * re + b * b * x2;
	};
	if (kind == PQT_BELL)
		return mag(1.0, A / q, 1.0) / mag(1.0, 1.0 / (A * q), 1.0);
	if (kind == PQT_NOTCH)
		return mag(1.0, 0.0, 1.0) / mag(1.0, 1.0 / q, 1.0);
	const double r = std::sqrt(A) / std::min(q, kPeqShelfQ);
	return kind == PQT_LOW ? A * A * mag(1.0, r, A) / mag(A, r, 1.0) : A * A * mag(A, r, 1.0) / mag(1.0, r, A);
}
inline double peqAnalogDb(int kind, double hz, double f0, double gainDb, double q) {
	return 10.0 * std::log10(std::max(peqAnalog(kind, hz / f0, gainDb, q), 1e-12));
}

/// The three weights of a section's |polynomial|^2 at `w` (radians a sample).
inline void peqPhi(double w, double* p) {
	const double s = std::sin(0.5 * w);
	p[1] = s * s;
	p[0] = 1.0 - p[1];
	p[2] = 4.0 * p[0] * p[1];
}
/// The polynomial whose |.|^2 is c0 p0 + c1 p1 + c2 p2, its roots inside the circle.
inline void peqRoot(const double* c, double* o) {
	const double r0 = std::sqrt(std::max(c[0], 1e-24)), r1 = std::sqrt(std::max(c[1], 1e-24)), w = 0.5 * (r0 + r1);
	o[0] = 0.5 * (w + std::sqrt(std::max(w * w + c[2], 0.0)));
	o[1] = 0.5 * (r0 - r1);
	o[2] = -c[2] / (4.0 * o[0]);
}
/// c0, c1, c2 from its value at 0 Hz and at two other points.
inline void peqSolve(double y0, double w1, double y1, double w2, double y2, double* c) {
	double p[3], q[3];
	peqPhi(w1, p);
	peqPhi(w2, q);
	c[0] = y0;
	const double a = y1 - y0 * p[0], b = y2 - y0 * q[0], det = p[1] * q[2] - p[2] * q[1];
	c[1] = (a * q[2] - p[2] * b) / det;
	c[2] = (p[1] * b - a * q[1]) / det;
}
/// The section of a band at the rate `rate` (twice the machine's under 80 kHz).
inline void peqSection(Biquad& out, int kind, double f0, double gainDb, double q, double rate) {
	constexpr double pi = 3.14159265358979323846;
	f0 = std::min(f0, 0.45 * rate);
	double b[3], a[3];
	const double w0 = 2.0 * pi * f0 / rate;
	// the third point: 20 kHz, or an octave under a band that is up there
	const double f3 = f0 < 9000.0 ? std::min(20000.0, 0.45 * rate) : 0.5 * f0, w3 = 2.0 * pi * f3 / rate;
	if (kind == PQT_NOTCH) {
		b[0] = b[2] = 1.0;
		b[1] = -2.0 * std::cos(w0);
		const double n0 = 2.0 + b[1], n1 = 2.0 - b[1], c[3] = {n0 * n0, n1 * n1, -4.0};
		double p[3], y[3];
		peqPhi(w3, p);
		const double s = std::sin(w0) * w0 / q;  // the slope of the hole itself
		peqSolve(c[0], w3, (c[0] * p[0] + c[1] * p[1] + c[2] * p[2]) / peqAnalog(kind, f3 / f0, 0.0, q), w0, s * s, y);
		peqRoot(y, a);
	}
	else {
		// a cut is the boost turned over (the high shelf the other way round: its poles are then the lower ones)
		const bool over = kind == PQT_HIGH ? gainDb > 0.0 : gainDb < 0.0;
		const double g = over ? -gainDb : gainDb, A = std::pow(10.0, std::fabs(g) / 40.0);
		const double wp = kind == PQT_BELL ? w0 : w0 / std::sqrt(A), z = 0.5 / (kind == PQT_BELL ? A * q : std::min(q, kPeqShelfQ));
		const double e = std::exp(-z * wp);
		a[0] = 1.0;
		a[1] = -2.0 * e * (z < 1.0 ? std::cos(std::sqrt(1.0 - z * z) * wp) : std::cosh(std::sqrt(z * z - 1.0) * wp));
		a[2] = e * e;
		const double s0 = a[0] + a[1] + a[2], s1 = a[0] - a[1] + a[2], c[3] = {s0 * s0, s1 * s1, -4.0 * a[2]};
		double p[3], y[3];
		auto want = [&](double w, double x) {
			peqPhi(w, p);
			return (c[0] * p[0] + c[1] * p[1] + c[2] * p[2]) * peqAnalog(kind, x, g, q);
		};
		const double y3 = want(w3, f3 / f0), yc = want(w0, 1.0);
		peqSolve(c[0] * peqAnalog(kind, 0.0, g, q), w3, y3, w0, yc, y);
		peqRoot(y, b);
		if (over)
			for (int i = 0; i < 3; i++)
				std::swap(a[i], b[i]);
	}
	const double n = 1.0 / a[0];
	out.b0 = b[0] * n, out.b1 = b[1] * n, out.b2 = b[2] * n, out.a1 = a[1] * n, out.a2 = a[2] * n;
}

struct Peq {
	static constexpr int kBlock = 8;            // machine samples between two drawings of a section
	static constexpr float kSlope = 0.75f;      // dB it moves by for a dB over (4:1), to its depth
	static constexpr float kKnee = 4.f;         // dB
	struct Band {
		int type = PQT_OFF, part = EQ_STEREO;   // what is heard: a change goes through 0
		float oct = 0.f, gain = 0.f, lq = 0.f;  // glided: octaves over 20 Hz, dB, octaves of Q
		float move = 0.f, wet = 0.f, want = 0.f, drawn = 0.f;
		double c[5] = {1, 0, 0, 0, 0}, d[5] = {}, s1[2] = {}, s2[2] = {};
		int left = 0;                           // samples of the ramp of c
		Biquad det[2];
		double apX[2] = {}, apY[2] = {}, apC = 0.0;
		float loud = 0.f, up = 1.f, down = 1.f;  // the most of the block (squared), the ballistics
		bool still = false;                     // drawn as it is asked for
	};
	Band band[kPeqBands];
	float sampleRate = 48000.f;
	double rate = 96000.0;
	int ramp = 16, tick = 0;
	float glide = 0.1f, fade = 0.001f;

	void setSampleRate(float sr, bool twice) {
		sampleRate = sr;
		rate = twice ? 2.0 * sr : sr;
		ramp = twice ? 2 * kBlock : kBlock;
		glide = 1.f - std::exp(-static_cast<float>(kBlock) / (0.01f * sr));
		fade = 1.f / static_cast<float>(0.01 * rate);
		reset();
	}
	void reset() {
		for (Band& b : band)
			b = Band();
		tick = 0;
	}
	/// A band is heard, or on its way out.
	bool heard() const {
		for (const Band& b : band)
			if (b.wet > 0.f || b.want > 0.f)
				return true;
		return false;
	}
	/// Once a machine sample, before run(): what is asked for, and the sound as it comes in (what the dynamic bands hear).
	void control(const PeqBand* ask, float l, float r) {
		const bool draw = tick == 0;
		tick = tick + 1 >= kBlock ? 0 : tick + 1;
		for (int k = 0; k < kPeqBands; k++) {
			Band& b = band[k];
			const PeqBand& p = ask[k];
			if (p.type == PQT_OFF && b.wet <= 0.f) {
				b.want = b.move = 0.f;
				b.type = PQT_OFF;
				continue;
			}
			const bool same = p.type == b.type && p.part == b.part;
			b.want = same ? 1.f : 0.f;
			if (!same && b.wet <= 0.f) {  // silent: another kind, or its first
				b.type = p.type, b.part = p.part;
				b.want = 1.f;
				b.oct = octOf(p.hz), b.gain = p.gain, b.lq = std::log2(p.q), b.move = 0.f;
				for (int c = 0; c < 2; c++)
					b.s1[c] = b.s2[c] = b.apX[c] = b.apY[c] = 0.0, b.det[c].reset();
				ears(b);
				b.still = false;
				section(b, true);
			}
			const bool moves = p.dyn != 0.f && p.type != PQT_NOTCH;
			if (moves || b.move != 0.f) {
				const int n = b.part == EQ_STEREO ? 2 : 1;
				const float in[2] = {b.part == EQ_STEREO ? l : 0.5f * (b.part == EQ_MID ? l + r : l - r), r};
				for (int c = 0; c < n; c++) {
					// the band, and the band a quarter of a turn later: their squares together are its level with no ripple
					const double x = b.det[c].process(in[c]), y = b.apC * x + b.apX[c] - b.apC * b.apY[c];
					b.apX[c] = x, b.apY[c] = y;
					b.loud = std::max(b.loud, static_cast<float>(x * x + y * y));
				}
			}
			if (!draw)
				continue;
			// eight samples on: the glides, the level, the section drawn again if something moved
			const float oct = octOf(p.hz), lq = std::log2(p.q);
			if (b.oct != oct) {
				b.oct = near(b.oct + glide * (oct - b.oct), oct, 1e-4f);
				ears(b);
				b.still = false;
			}
			if (b.gain != p.gain || b.lq != lq) {
				const bool q = b.lq != lq;
				b.gain = near(b.gain + glide * (p.gain - b.gain), p.gain, 1e-3f);
				b.lq = near(b.lq + glide * (lq - b.lq), lq, 1e-4f);
				if (q)
					ears(b);
				b.still = false;
			}
			if (moves || b.move != 0.f) {
				float to = 0.f;
				if (moves) {
					const float over = 10.f * std::log10(0.01f * b.loud + 1e-12f) - p.thr, h = 0.5f * kKnee;
					const float m = over >= h ? over : over > -h ? (over + h) * (over + h) / (2.f * kKnee) : 0.f;
					to = std::min(std::fabs(p.dyn), kSlope * m);
					if (p.dyn < 0.f)
						to = -to;
				}
				b.loud = 0.f;
				b.move = near(b.move + (std::fabs(to) > std::fabs(b.move) ? b.up : b.down) * (to - b.move), to, 1e-3f);
				b.still = b.still && std::fabs(b.move - b.drawn) < 0.004f && (b.move != 0.f || b.drawn == 0.f);
			}
			if (!b.still) {
				section(b, false);
				b.still = b.oct == oct && b.gain == p.gain && b.lq == lq;
			}
		}
	}
	/// One sample at the rate of the sections.
	void run(double& l, double& r) {
		for (Band& b : band) {
			if (b.wet <= 0.f && b.want <= 0.f)
				continue;
			if (b.wet != b.want)
				b.wet = b.want > b.wet ? std::min(b.wet + fade, 1.f) : std::max(b.wet - fade, 0.f);
			if (b.left > 0) {
				b.left--;
				for (int i = 0; i < 5; i++)
					b.c[i] += b.d[i];
			}
			const double w = static_cast<double>(b.wet);
			if (b.part == EQ_STEREO) {
				l += w * (step(b, 0, l) - l);
				r += w * (step(b, 1, r) - r);
			}
			else {
				const double x = 0.5 * (b.part == EQ_MID ? l + r : l - r), d = w * (step(b, 0, x) - x);
				l += d;
				r += b.part == EQ_MID ? d : -d;
			}
		}
	}
	/// Both, for a rate that needs no resampling (and the tests).
	void process(const PeqBand* ask, float& l, float& r) {
		control(ask, l, r);
		double a = l, b = r;
		run(a, b);
		l = static_cast<float>(a), r = static_cast<float>(b);
	}
	/// What a dynamic band does now, dB.
	float moved(int k) const { return band[k].move * band[k].wet; }

	static float octOf(float hz) { return std::log2(std::max(hz, 1.f) / 20.f); }
	static float near(float v, float to, float by) { return std::fabs(v - to) < by ? to : v; }

private:
	static double step(Band& b, int ch, double x) {
		const double y = b.c[0] * x + b.s1[ch];
		b.s1[ch] = b.c[1] * x - b.c[3] * y + b.s2[ch];
		b.s2[ch] = b.c[2] * x - b.c[4] * y;
		return y;
	}
	static double hzOf(const Band& b) { return 20.0 * std::exp2(static_cast<double>(b.oct)); }
	void section(Band& b, bool now) {
		Biquad q;
		peqSection(q, b.type, hzOf(b), static_cast<double>(b.gain + b.move), std::exp2(static_cast<double>(b.lq)), rate);
		const double c[5] = {q.b0, q.b1, q.b2, q.a1, q.a2};
		for (int i = 0; i < 5; i++) {
			b.d[i] = (c[i] - b.c[i]) / ramp;
			if (now)
				b.c[i] = c[i];
		}
		b.left = now ? 0 : ramp;
		b.drawn = b.move;
	}
	/// What the band listens to: itself (a bell), all that is under or over it (a shelf); its times follow its frequency (a
	/// kick is not a hiss): a wave and 1.5 ms to come, five waves and 60 ms to go.
	void ears(Band& b) {
		const double hz = std::min(hzOf(b), 0.45 * static_cast<double>(sampleRate));
		if (b.type == PQT_LOW || b.type == PQT_HIGH)
			b.det[0].butterworth(hz, sampleRate, b.type == PQT_HIGH);
		else
			rbjBandpass(b.det[0], hz, std::exp2(static_cast<double>(b.lq)), sampleRate);
		b.det[1].b0 = b.det[0].b0, b.det[1].b1 = b.det[0].b1, b.det[1].b2 = b.det[0].b2, b.det[1].a1 = b.det[0].a1, b.det[1].a2 = b.det[0].a2;
		const double t = std::tan(3.14159265358979323846 * hz / static_cast<double>(sampleRate));
		b.apC = (t - 1.0) / (t + 1.0);
		b.up = 1.f - std::exp(-static_cast<float>(kBlock) / ((0.0015f + 1.f / static_cast<float>(hz)) * sampleRate));
		b.down = 1.f - std::exp(-static_cast<float>(kBlock) / ((0.06f + 5.f / static_cast<float>(hz)) * sampleRate));
	}
};

}  // namespace ecorce
