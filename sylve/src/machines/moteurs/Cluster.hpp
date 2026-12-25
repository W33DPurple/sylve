#pragma once
// (lot 2412, moteurs 3) CLUSTER: sixteen sines laid on the notes of a scale, all bent by
// one waveshaper and one phase shaper, after the Ensemble Oscillator (4ms). Written from
// its manual and from what its source shows of the laws (github.com/4ms/enosc,
// Copyright (c) 2020 Matthias Puech and Dan Green, BSD 2-clause licence, whose notice is
// in ref/moteurs/cluster/SOURCES.md). The names of the maker and of the module are not shown.
//
// Documented:
//   SPREAD the distance from one oscillator to the next, nought = all on the note; each
//   sounds the two notes of the scale around its place, one led into the other (it never
//   glides), the crossfade kept short so that the notes are easy to find;
//   DETUNE after the scale: +, -, ... each a fifth further than the last, the first none;
//   BALANCE the lowest sixteen times over the next, all equal, or the highest;
//   CROSS FM of the lowest on all the others, or of the highest on all the others;
//   TWIST: RAMP a feedback on the phase, PULSAR the period squeezed (up to 64 times)
//   with a rest after it, CRUSH the bits of the phase folded on themselves;
//   WARP: FOLD a wavefolder of six folds, CHEB Chebyshev's polynomials 1 to 12, SEGMENT
//   eight broken lines; each thinner as its oscillator climbs.
// (est.): the laws are floats at the machine's rate (the module: fixed point at 48 kHz),
// CHEB is the sine of a multiple (the same thing on a sine), the loudness is held
// constant, the depth of CROSS FM, SPREAD's curve, and the list: six scales of its
// manual, the others by their own formula.
#include "Outils.hpp"

namespace moteurs {
namespace cluster {

constexpr int kScales = 16, kShapes = 9, kOsc = 16;
constexpr const char* kScaleSteps = "OCTAVES|FIFTHS|MAJOR|MINOR|MIN SUS|BLUES|PENTA|CIRCLE|HARMONIC|ODD HARM|WHOLE|SEMITONE|5 TET|7 TET|BOHLEN|CARLOS";
constexpr const char* kShapeSteps = "RMP FOLD|RMP CHEB|RMP SEG|PUL FOLD|PUL CHEB|PUL SEG|CRU FOLD|CRU CHEB|CRU SEG";

/// The notes of a scale in semitones, then its period.
struct Scale {
	float n[16] = {}, period = 12.f;
	int count = 1;
};
struct Tables {
	Scale s[kScales];
	float norm[65];  // what the folder gives at most, 6 x i/64 deep
	static float fold(float x) {
		const float g = 1.f / (1.f + std::fabs(x));
		return g * (x + sin1(2.5464791f * x * g));
	}
	void put(int k, std::initializer_list<float> l, float period) {
		s[k].count = 0;
		for (float x : l)
			s[k].n[s[k].count++] = x;
		s[k].period = period;
	}
	Tables() {
		put(0, {0.f}, 12.f);
		put(1, {0.f, 7.f}, 12.f);
		put(2, {0.f, 4.f, 7.f}, 12.f);
		put(3, {0.f, 3.f, 7.f}, 12.f);
		put(4, {0.f, 3.f, 5.f, 7.f}, 12.f);
		put(5, {0.f, 3.f, 5.f, 10.f}, 12.f);
		put(6, {0.f, 3.f, 5.f, 7.f, 10.f}, 12.f);
		put(7, {0.f}, 7.f);
		s[8].count = s[9].count = 16;
		for (int i = 0; i < 16; i++) {  // the harmonics 1-16, the odd ones 1-31, then the same over the last
			s[8].n[i] = 12.f * std::log2(1.f + i);
			s[9].n[i] = 12.f * std::log2(1.f + 2.f * i);
		}
		s[8].period = 12.f * std::log2(17.f);
		s[9].period = 12.f * std::log2(33.f);
		put(10, {0.f}, 2.f);
		put(11, {0.f}, 1.f);
		put(12, {0.f}, 2.4f);
		put(13, {0.f}, 12.f / 7.f);
		put(14, {0.f}, 19.01955f / 13.f);  // thirteen steps in a twelfth
		put(15, {0.f}, 0.78f);             // 78 cents
		norm[0] = 1.f;
		for (int i = 1; i <= 64; i++) {
			float m = 0.f;
			for (int k = 1; k <= 16 * i; k++)
				m = std::max(m, std::fabs(fold(6.f * k / 1024.f)));
			norm[i] = 1.f / m;
		}
	}
};
inline const Tables& tables() {
	static const Tables t;
	return t;
}
/// Builds the tables; to be called once out of the audio thread.
inline void warm() { (void)tables(); }

constexpr float kLines[8][6] = {{0.f, 0.25f, 0.5f, 0.75f, 1.f, 1.f}, {0.f, 0.33333f, 0.66667f, 1.f, 1.f, 1.f}, {0.f, 0.5f, 1.f, 1.f, 1.f, 1.f}, {0.f, 1.f, 1.f, 1.f, 1.f, 1.f},
                                {0.f, 0.5f, 1.f, 0.5f, 1.f, 1.f}, {0.f, 1.f, 0.f, 0.5f, 1.f, 1.f}, {0.f, 1.f, -1.f, 0.5f, 1.f, 1.f}, {0.f, 1.f, -1.f, 1.f, -1.f, -1.f}};
constexpr float kOutGain[kShapes] = {0.64f, 0.75f, 0.62f, 0.7f, 0.9f, 0.7f, 0.65f, 0.75f, 0.62f};

struct Source {
	static constexpr int N = 2 * kOsc;  // the two notes around each place
	float sr = 48000.f, isr = 1.f / 48000.f;
	int tick = 64, left = 0;
	Duck duck;
	DcBlock dc;
	alignas(32) float ph[N], fr[N], dfr[N], am[N], dam[N], tw[N], wa[N], md[N], lp[N], y[N], g[N];
	alignas(32) float top[N], seg[5][N];  // of the warp in use: the folder's own size; the broken line, a slope at each corner
	float sp = 0.f, bal = 0.f, det = 0.f, xf = 0.f, tws = 0.f, was = 0.f, k = 0.05f;
	bool fresh = true;
	Source() {
		(void)tables();
		reset();
	}
	void setSampleRate(float s) {
		sr = s;
		isr = 1.f / s;
		tick = std::max(1, static_cast<int>(s / 750.f + 0.5f));
		k = 1.f - std::exp(-tick * isr / 0.004f);
		duck.setSampleRate(s);
		dc.setSampleRate(s);
		reset();
	}
	void clear() {
		std::fill(lp, lp + N, 0.f);
		std::fill(y, y + N, 0.f);
		left = 0;
		fresh = true;
	}
	void reset() {
		dc.reset();
		std::fill(ph, ph + N, 0.f);
		std::fill(am, am + N, 0.f);
		std::fill(fr, fr + N, 0.f);
		clear();
	}
	/// A note begins. `sync`: every phase from nought.
	void start(bool sync) {
		if (sync) {
			std::fill(ph, ph + N, 0.f);
			std::fill(lp, lp + N, 0.f);
		}
	}
	static float sq(float x) { return x * x; }
	static float room(float f, float n) { return std::max(0.f, 1.f - n * f); }
	void control(float hz, float spread, float warp, int scale, float balance, float cross, float twist, float detune) {
		const float want[6] = {spread, balance, detune, cross, twist, warp};
		float* now[6] = {&sp, &bal, &det, &xf, &tws, &was};
		for (int i = 0; i < 6; i++)
			*now[i] = fresh ? want[i] : *now[i] + k * (want[i] - *now[i]);
		const Scale& s = tables().s[std::max(0, std::min(kScales - 1, scale))];
		const float inv = 1.f / tick, f = hz * isr, ratio = pow2(4.f * bal * bal * bal), step = 7.5f * sp * (0.35f + 0.65f * sp);
		const int bend = duck.now / 3, form = duck.now % 3;
		float place = 0.f, d = 0.625f * sq(sq(det)), off = 0.f, a = 1.f, power = 0.f;
		// every note's own strength: those that meet on one add up, the others do not
		float notes[N][2];
		int many = 0;
		for (int i = 0; i < kOsc; i++) {
			const int turn = static_cast<int>(place / s.period);
			const float in = place - turn * s.period;
			int j = 0;
			while (j + 1 < s.count && s.n[j + 1] <= in)
				j++;
			const float lo = s.n[j], hi = j + 1 < s.count ? s.n[j + 1] : s.period, to = clampf(((in - lo) / (hi - lo) - 0.25f) * 2.f, 0.f, 1.f);
			const int u = i, v = i + kOsc;
			if (to <= 0.f)
				ph[v] = ph[u];
			if (to >= 1.f)
				ph[u] = ph[v];
			for (int e = 0; e < 2; e++) {
				const int o = e ? v : u;
				const float n = (e ? hi : lo) + turn * s.period, fn = std::min(f * pow2((n + off) / 12.f), 0.49f), amp = a * (e ? to : 1.f - to) * std::max(0.f, 1.f - 4.f * fn * fn);
				if (fresh)
					fr[o] = fn;
				dfr[o] = (fn - fr[o]) * inv;
				g[o] = amp;
				const float r = room(fn, 2.f);
				tw[o] = bend == 0 ? 0.7f * tws * tws * r * r : bend == 1 ? 1.f + (pow2(6.f * tws * tws) - 1.f) * sq(sq(sq(sq(r)))) : 0.5f * tws * tws;
				wa[o] = form == 0 ? std::max(0.004f, 0.9f * was * was * sq(sq(room(fn, 8.f)))) : form == 1 ? was * room(fn, 6.f) : was * room(fn, 4.f) * sq(room(fn, 4.f));
				if (form == 0) {
					const float w = wa[o] * 64.f;
					const int c = std::min(63, static_cast<int>(w));
					top[o] = c ? mixf(tables().norm[c], tables().norm[c + 1], w - c) : 1.f / Tables::fold(6.f * wa[o]);
				}
				else if (form == 2) {
					const float at = wa[o] * 7.f;
					const int c = std::min(6, static_cast<int>(at));
					float n[5];
					for (int q = 0; q < 5; q++)
						n[q] = mixf(kLines[c][q], kLines[c + 1][q], at - c);
					seg[0][o] = n[0];
					for (int q = 0; q < 4; q++)
						seg[q + 1][o] = n[q + 1] - n[q] - (q ? n[q] - n[q - 1] : 0.f);
				}
				md[o] = 0.35f * xf * xf * r * r;
				if (amp > 0.f) {
					int q = 0;
					while (q < many && std::fabs(notes[q][0] - n) > 0.001f)
						q++;
					if (q == many) {
						notes[many][0] = n;
						notes[many++][1] = 0.f;
					}
					notes[q][1] += amp;
					power += amp * amp;
				}
			}
			place += step;
			d *= -1.2f;
			off += d;
			a *= ratio;
			if (a > 1e6f || a < 1e-6f)
				a = clampf(a, 1e-6f, 1e6f);
		}
		float met = 0.f;
		for (int q = 0; q < many; q++)
			met += notes[q][1] * notes[q][1];
		const float beat = std::min(1.f, 8.f * det), size = 1.f / std::sqrt(std::max(1e-12f, mixf(met, power, beat)));
		for (int o = 0; o < N; o++) {
			// a pulse with its rest is thinner: some of it given back (est.)
			const float to = g[o] * size * (bend == 1 ? std::cbrt(tw[o]) : 1.f);
			if (fresh)
				am[o] = to;
			dam[o] = (to - am[o]) * inv;
		}
		fresh = false;
	}
	template <int BEND, int FORM>
	float run() {
		// the lowest (its two notes) speaks to the others, or the highest does
		const int from = xf >= 0.f ? 0 : kOsc - 1;
		const float a0 = std::fabs(am[from]), a1 = std::fabs(am[from + kOsc]);
		const float mod = xf == 0.f ? 0.f : 1.f + (y[from] * a0 + y[from + kOsc] * a1) / std::max(1e-9f, a0 + a1);
		float sum = 0.f;
		for (int o = 0; o < N; o++) {
			fr[o] += dfr[o];
			am[o] += dam[o];
			float p = ph[o] + fr[o];
			p = p >= 1.f ? p - 1.f : p;
			ph[o] = p;
			p += o == from || o == from + kOsc ? 0.f : md[o] * mod;
			p = p >= 1.f ? p - 1.f : p;
			if (BEND == 0)
				p += tw[o] * (1.f + lp[o]);
			else if (BEND == 1)
				p = std::min(p * tw[o], 1.f);
			else {
				const uint32_t x = static_cast<uint32_t>(static_cast<int32_t>(p * 65536.f)) & 0xFFFFu, m = static_cast<uint32_t>(static_cast<int32_t>(tw[o] * 65535.f));
				p = static_cast<float>(static_cast<int32_t>((x ^ ((x * m) >> 16) ^ (m >> 2)) & 0xFFFFu)) * (1.f / 65536.f);
			}
			float s;
			if (FORM == 1) {  // T_n of a sine: a sine n times faster
				const float at = wa[o] * 11.f;
				const int n = std::min(10, static_cast<int>(at));
				const float q = wrap01(p + 0.75f), c = sin1(q * (n + 1.f) + 0.25f), e = sin1(q * (n + 2.f) + 0.25f);
				if (BEND == 0)
					lp[o] += 0.25f * (sin1(p) - lp[o]);
				s = c + (e - c) * (at - n);
			}
			else {
				s = sin1(p);
				if (BEND == 0)
					lp[o] += 0.25f * (s - lp[o]);
				if (FORM == 0) {
					const float x = 6.f * wa[o] * s, h = 1.f / (1.f + std::fabs(x));
					s = h * (x + sin1(2.5464791f * x * h)) * top[o];
				}
				else {
					const float u = std::fabs(s) * 4.f;
					const float v = seg[0][o] + seg[1][o] * u + seg[2][o] * std::max(0.f, u - 1.f) + seg[3][o] * std::max(0.f, u - 2.f) + seg[4][o] * std::max(0.f, u - 3.f);
					s = std::copysign(1.f, s) * v;
				}
			}
			y[o] = s;
			sum += s * am[o];
		}
		return sum;
	}
	/// One sample, about +-4 V. spread, warp, twist, detune 0..1; balance, cross -1..1;
	/// scale a step of kScaleSteps, shape one of kShapeSteps.
	float process(float hz, float spread, float warp, int scale, float balance, float cross, float twist, int shape, float detune) {
		if (duck.tick(shape))
			clear();
		if (left-- <= 0) {
			control(hz, clampf(spread, 0.f, 1.f), clampf(warp, 0.f, 1.f), scale, clampf(balance, -1.f, 1.f), clampf(cross, -1.f, 1.f), clampf(twist, 0.f, 1.f), clampf(detune, 0.f, 1.f));
			left = tick - 1;
		}
		float o = 0.f;
		switch (duck.now) {
			case 0: o = run<0, 0>(); break;
			case 1: o = run<0, 1>(); break;
			case 2: o = run<0, 2>(); break;
			case 3: o = run<1, 0>(); break;
			case 4: o = run<1, 1>(); break;
			case 5: o = run<1, 2>(); break;
			case 6: o = run<2, 0>(); break;
			case 7: o = run<2, 1>(); break;
			default: o = run<2, 2>(); break;
		}
		return 3.f * softClip(0.75f * dc.process(o * kOutGain[duck.now])) * 1.7f * duck.g;
	}
};

}  // namespace cluster
}  // namespace moteurs
