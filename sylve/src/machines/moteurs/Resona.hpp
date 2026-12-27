#pragma once
// (lot 2412, moteurs) RESONA: the resonator of Rings, four of its models, and
// the bowed bank of Elements. One
// voice: something shakes it (a strike, a breath of noise, an outside signal), it
// answers at the note. Ported to C++17 / float / one sample at a time from
// github.com/pichenettes/eurorack (rings/dsp, master branch read 2026-12), whose
// notice follows. The names of the maker and of the module are not used on the
// panel (the repository's README asks it).
//
// Copyright 2015 Emilie Gillet.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
//   MODAL   up to 60 modes, STRUCTURE stretches them        (resonator.cc)
//   SYMPA   strings in sympathy, STRUCTURE their intervals  (part.cc, string.cc)
//   STRING  one string, STRUCTURE from curved bridge to stiff (string.cc)
//   FM      a two-operator voice struck by the exciter      (fm_voice.cc)
//   BOWED   (lot 2412, moteurs 3) the same bank, its first eight modes each in a loop
//           of delay as long as its period, all driven by one bow: glass and bells
//           held by friction. From Elements, same author, same licence
//           (elements/dsp/resonator.cc and .h: Copyright 2014 Emilie Gillet)
// STRUCTURE, BRIGHTNESS, DAMPING, POSITION are the module's.
//
// Changed: a breath (steady noise through the module's excitation filter) is added
// for held notes (est.: the module expects an outside sound); the FM model's
// follower is a plain one; four strings in SYMPA (the module: 8 to 2 as its
// polyphony goes); the limiter is a soft clip.
#include <cstring>

#include "Outils.hpp"

namespace moteurs {
namespace rings {

enum Model { MODAL, SYMPA, STRING, FM, BOWED, kModels };
constexpr int kModelsOld = 4;  // those the draws of before know
constexpr const char* kModelSteps = "MODAL|SYMPA|STRING|FM|BOWED";

inline float stiffness(float g) {  // resources/lookup_tables.py
	if (g < 0.25f)
		return -(0.25f - g) * 0.25f;
	if (g < 0.3f)
		return 0.f;
	if (g < 0.9f)
		return 0.01f * std::pow(10.f, (g - 0.3f) / 0.6f * 2.005f) - 0.01f;
	g = (g - 0.9f) * 10.f;
	return 1.5f - 0.5f * std::cos(g * g * 3.14159265f);
}
/// The FM ratios, in semitones, each with a flat of its own (same script).
struct Ratios {
	float t[130];
	int n = 0;
	Ratios() {
		const double s2 = std::sqrt(2.), pi = 3.14159265358979323846, b = std::pow(2., 16 / 1200.);
		const double r[23] = {0.5, 0.5 * b, s2 / 2, pi / 4, 1., b, s2, pi / 2, 1.75, 2., 2 * b, 2.25, 2.75, 2 * s2, 3., pi, std::sqrt(3.) * 2, 4., s2 * 3, pi * 1.5, 5., s2 * 4, 8.};
		double s[130];
		for (double x : r)
			for (int k = 0; k < 3; k++)
				s[n++] = 12. * std::log2(x);
		while (n < 128) {
			int gap = 0;
			for (int i = 1; i + 1 < n; i++)
				if (s[i + 1] - s[i] > s[gap + 1] - s[gap] + 1e-9)
					gap = i;
			for (int i = n; i > gap + 1; i--)
				s[i] = s[i - 1];
			s[gap + 1] = 0.5 * (s[gap] + s[gap + 2]);
			n++;
		}
		s[128] = s[127];
		for (int i = 0; i <= 128; i++)
			t[i] = float(s[i]);
	}
};
inline const Ratios& ratios() {
	static const Ratios r;
	return r;
}
inline void warm() { (void)ratios(); }

struct Line {
	static constexpr int kSize = 4096;
	float b[kSize] = {};
	int w = 0;
	void clear() { std::memset(b, 0, sizeof b); }
	void write(float x) {
		b[w] = x;
		w = (w - 1) & (kSize - 1);
	}
	float at(int i) const { return b[(w + i) & (kSize - 1)]; }
	float read(float d) const {
		const int i = static_cast<int>(d);
		const float a = at(i);
		return a + (at(i + 1) - a) * (d - i);
	}
	float hermite(float d) const {
		const int i = static_cast<int>(d);
		const float f = d - i, m = at(i - 1), x = at(i), y = at(i + 1), z = at(i + 2);
		const float c = 0.5f * (y - m), v = x - y, p = c + v, a = p + v + 0.5f * (z - x);
		return (((a * f) - (p + a)) * f + c) * f + x;
	}
	float allpass(float s, float d, float k) {
		const float r = read(d), x = s + k * r;
		write(x);
		return r - x * k;
	}
};

struct StringLoop {
	Line line, stretch;
	Ramp dl, pos, disp, comp, back;
	float x1 = 0.f, x2 = 0.f, damp = 0.f, bri = 0.f, noise = 0.f, noiseK = 0.f, bridge = 0.f, dcx = 0.f, dcy = 0.f, dcK = 0.999f, aux = 0.f;
	Svf iir;
	// What the heavy sums below were last made of: they are made again only when it moves.
	float backOf = 1e9f, backIs = 0.f, tone[4] = {-1.f, 0.f, 0.f, 0.f}, lag = 1.f;
	void clear() {
		line.clear();
		stretch.clear();
		x1 = x2 = noise = bridge = dcx = dcy = aux = 0.f;
		iir.reset();
		dl.snap(0.f);
	}
	void control(float f, float dispersion, float brightness, float damping, float position, float sr, float inv) {
		const float d = clampf(1.f / f, 4.f, Line::kSize - 6.f);
		const float cp = 0.5f - 0.98f * std::fabs(position - 0.5f);
		if (dl.v <= 0.f) {
			dl.snap(d);
			pos.snap(cp);
			disp.snap(dispersion);
		}
		dl.to(d, inv);
		pos.to(cp, inv);
		disp.to(dispersion, inv);
		{	// (est.) what the all-pass takes from the loop at the fundamental, given back:
			// the module's string goes up to a third of a semitone sharp with STRUCT
			if (dispersion != backOf) {
				backOf = dispersion;
				const float di = std::max(dispersion, 0.f), k = -0.618f * di / (0.15f + di), th = 6.2831853f * di * (2.f - di) * 0.475f;
				backIs = -std::atan2(k * std::sin(th), 1.f - k * std::cos(th)) / 3.14159265f;
			}
			const float b = backIs;
			if (comp.v == 0.f)
				back.snap(b);
			back.to(b, inv);
		}
		if (f != tone[0] || brightness != tone[1] || damping != tone[2] || sr != tone[3]) {
			tone[0] = f;
			tone[1] = brightness;
			tone[2] = damping;
			tone[3] = sr;
			const float lf = damping * (2.f - damping), rt = 0.07f * pow2(lf * 8.f) * sr;
			damp = pow2(std::max(-10.f * d / rt, -10.5f));
			bri = brightness * brightness;
			noiseK = pow2((brightness - 1.f) * 4.f);
			float cut = std::min(24.f + damping * damping * 48.f + bri * 24.f, 84.f), df = std::min(f * pow2(cut / 12.f), 0.499f);
			if (damping >= 0.95f) {
				const float inf = 20.f * (damping - 0.95f);
				damp += inf * (1.f - damp);
				bri += inf * (1.f - bri);
				df += inf * (0.4999f - df);
				cut += inf * (128.f - cut);
			}
			iir.set(df, 0.5f);
			// the filter's own lag, from where it really stands (the module: from where it is asked)
			lag = 1.f - std::atan(std::tan(3.14159265f * std::min(f, 0.25f)) / std::tan(3.14159265f * df)) / 3.14159265f;
		}
		const float c = lag;
		if (comp.v == 0.f)
			comp.snap(c);
		comp.to(c, inv);
		dcK = 1.f - 20.f / sr;
	}
	float step(float in, bool dispersive, Rng& rng) {
		float d = dl.next();
		const float comb = d * pos.next();
		d = d * comp.next() - 1.f;
		float s;
		const float di = disp.next(), give = back.next();
		if (dispersive) {
			noise += noiseK * (rng.bi() / (0.2f + noiseK) - noise);
			const float sp = di <= 0.f ? 0.f : di * (2.f - di) * 0.475f;
			float na = di > 0.75f ? 4.f * (di - 0.75f) : 0.f, bc = di < 0.f ? -di : 0.f;
			const float ac = bc;
			na *= na * 0.025f;
			bc *= bc * 0.01f;
			d = clampf(d * (1.f + noise * na - bridge * bc), 3.f, Line::kSize - 4.f);
			const float ad = d * sp, md = std::min(d - ad + d * give, Line::kSize - 4.f);
			if (ad >= 4.f && md >= 4.f)
				s = stretch.allpass(line.hermite(md), ad, -0.618f * di / (0.15f + std::fabs(di)));
			else
				s = line.hermite(d);
			const float y = s - dcx + dcK * dcy;
			dcx = s;
			dcy = y;
			s += ac * (y - s);
			const float v = std::fabs(s) - 0.025f;
			bridge = clampf((std::fabs(v) + v) * (s > 0.f ? 1.f : -1.5f), -8.f, 8.f);
		}
		else
			s = line.hermite(d);
		s += in;
		const float y = damp * ((1.f + bri) * 0.5f * x1 + (1.f - bri) * 0.25f * (s + x2));
		x2 = x1;
		x1 = s;
		iir.step(y);
		s = std::fabs(iir.lp) < 1e-15f ? 0.f : clampf(iir.lp, -8.f, 8.f);
		line.write(s);
		aux = line.read(std::max(1.f, comb));
		return s;
	}
};

/// The noise burst that plucks (plucker.h).
struct Plucker {
	Svf svf;
	float comb[256] = {}, period = 1.f, gain = 0.f;
	int w = 0, left = 0;
	void clear() {
		std::memset(comb, 0, sizeof comb);
		svf.reset();
		left = 0;
	}
	void hit(float f, float cutoff, float position) {
		float p = (position * 0.9f + 0.05f) / f;
		left = static_cast<int>(p);
		while (p >= 254.f)
			p *= 0.5f;
		period = p;
		gain = (1.f - position) * 0.8f;
		svf.set(std::min(cutoff, 0.499f), 1.f);
	}
	float step(Rng& rng) {
		float in = 0.f;
		if (left > 0) {
			in = rng.bi();
			left--;
		}
		const int i = static_cast<int>(period);
		const float a = comb[(w + i) & 255], b = comb[(w + i + 1) & 255], o = in + gain * (a + (b - a) * (period - i));
		comb[w] = std::fabs(o) < 1e-15f ? 0.f : o;
		w = (w - 1) & 255;
		svf.step(o);
		return svf.lp;
	}
};

struct Setting {
	int model = MODAL;
	float structure = 0.25f, brightness = 0.5f, damping = 0.5f, position = 0.3f;
	float breath = 0.f;   ///< steady noise, 0..1; BOWED: how strongly the bow pulls
	float tonicHz = 130.81f;  ///< SYMPA: the string that never moves
	int modes = 32;
};

struct Voice {
	static constexpr int kModes = 64, kStrings = 4;
	float sr = 48000.f, isr = 1.f / 48000.f;
	int tick = 12, left = 0;
	Duck duck;
	Rng rng;
	Svf exc;
	float strike = 0.f, inGain = 1.f, fNow = 0.f, cutNow = 0.1f;
	// MODAL: a bank in columns, for the compiler's vectors
	alignas(32) float g[kModes] = {}, r[kModes] = {}, h[kModes] = {}, s1[kModes] = {}, s2[kModes] = {}, am[kModes] = {}, ad[kModes] = {};
	int live = 0;
	float setKey[5] = {-1.f, 0.f, 0.f, 0.f, 0.f};
	// SYMPA, STRING
	StringLoop str[kStrings];
	Plucker pluck;
	float lfo[kStrings] = {}, sym = 0.f, dcx = 0.f, dcy = 0.f;
	// FM
	Ramp cf, mf, bright, fb;
	float cp = 0.f, mp = 0.f, prev = 0.f, aEnv = 0.f, bEnv = 0.f, aDec = 0.f, bDec = 0.f, envAmt = 1.f, amount = 0.f, gain = 0.f, foll = 0.f;
	float breathNow = 0.f, hitHold = 0.f;
	// BOWED: the loops of the first modes, their filters; the bow's pull, what it gives
	static constexpr int kBowed = 8, kLoop = 2048;
	float loop[kBowed][kLoop] = {}, loopLen[kBowed] = {}, br[kBowed] = {}, bh[kBowed] = {}, b1[kBowed] = {}, b2[kBowed] = {};
	int loopAt = 0, bowed = 0;
	float pull = 0.f, bowOut = 0.f, breathTo = 0.f, bowUp = 1.f, bowOf = -1.f;
	bool loopUsed = false;

	Voice() { (void)ratios(); }
	void setSampleRate(float s) {
		sr = s;
		isr = 1.f / s;
		tick = std::max(1, static_cast<int>(s / 2000.f + 0.5f));
		bowOf = -1.f;
		duck.setSampleRate(s);
		reset();
	}
	void clear() {
		std::memset(s1, 0, sizeof s1);
		std::memset(s2, 0, sizeof s2);
		for (StringLoop& x : str)
			x.clear();
		pluck.clear();
		if (loopUsed)
			std::memset(loop, 0, sizeof loop);
		loopUsed = false;
		std::memset(b1, 0, sizeof b1);
		std::memset(b2, 0, sizeof b2);
		pull = bowOut = 0.f;
		exc.reset();
		strike = sym = dcx = dcy = prev = aEnv = bEnv = gain = amount = foll = hitHold = 0.f;
		setKey[0] = -1.f;
		left = 0;
	}
	void reset() {
		cf.snap(0.f);
		cp = mp = 0.f;
		clear();
	}
	/// Struck, `force` 0..1.
	void hit(float force) { strike = std::max(strike, force); }

	void control(float hz, const Setting& p) {
		const float inv = 1.f / tick, f = clampf(hz * isr, 5.f * isr, 0.24f);
		const float cut = p.brightness * (2.f - p.brightness);
		fNow = f;
		cutNow = std::min(f * pow2((cut - 0.5f) * 8.f), 0.45f);
		exc.set(cutNow, 1.5f);
		// (est.) the darker the filter, the more air: BREATH stays about as loud from note to note
		// (est.) under a quarter of its strength the bow holds no mode: BREATH starts there; up high it is thinner
		breathTo = std::min(1.f, 20.f * p.breath) * (0.28f + 0.72f * p.breath);
		if (f != bowOf) {
			bowOf = f;
			bowUp = clampf(std::pow(f * sr / 262.f, 0.33f), 0.6f, 2.5f);
		}
		breathNow = p.breath == 0.f ? 0.f : p.breath * p.breath * 0.25f * clampf(std::pow(0.1f / cutNow, 0.35f), 0.7f, 8.f);
		switch (duck.now) {
			case MODAL:
			case BOWED: {
				const float key[5] = {f, p.structure, p.brightness, p.damping, static_cast<float>(p.modes)};
				// the pick-up along the bar: cosines of its place (cosine_oscillator.h)
				const float two = 2.f * std::cos(6.28318531f * p.position);
				float c0 = 0.5f * two, c1 = 1.f;
				const int n = std::max(4, std::min(kModes, p.modes));
				for (int i = 0; i < n; i++) {
					const float a = 0.5f + 0.5f * c1;
					ad[i] = (a - am[i]) * inv;
					const float x = two * c1 - c0;
					c0 = c1;
					c1 = x;
				}
				bool same = true;
				for (int i = 0; i < 5; i++)
					same &= key[i] == setKey[i];
				if (same)
					break;
				std::copy(key, key + 5, setKey);
				float st = stiffness(p.structure), harm = f, stretch = 1.f, q = 500.f * std::pow(10.f, 4.f * std::min(p.damping, 1.f)) * sr / 48000.f;
				float ba = 1.f - p.structure;
				ba *= ba;
				ba *= ba;
				ba *= ba;
				const float b2 = p.brightness * p.brightness, b = b2 * (1.f - 0.2f * ba);
				float loss = b * (2.f - b) * 0.85f + 0.15f;
				const float rate = p.structure * (2.f - p.structure) * 0.1f;
				live = 0;
				for (int i = 0; i < n; i++) {
					float pf = harm * stretch;
					if (pf >= 0.49f)
						pf = 0.49f;
					else
						live = i + 1;
					const float ff = pf * pf;
					g[i] = pf * (3.14159265f + ff * (10.1080f + 55.786f * ff));
					r[i] = 1.f / (1.f + pf * q);
					h[i] = 1.f / (1.f + r[i] * g[i] + g[i] * g[i]);
					stretch += st;
					st *= st < 0.f ? 0.93f : 0.98f;
					loss += rate * (1.f - loss);
					harm += f;
					q *= loss;
				}
				bowed = std::min(live, static_cast<int>(kBowed));
				for (int i = 0; i < bowed; i++) {  // 1500 at the module's 32 kHz
					const float pf = std::max(std::atan(g[i]) / 3.14159265f, 1e-5f);
					br[i] = 1.f / (1.f + pf * 1500.f * sr / 32000.f);
					bh[i] = 1.f / (1.f + br[i] * g[i] + g[i] * g[i]);
					float d = 1.f / pf;
					while (d > kLoop - 3.f)
						d *= 0.5f;
					loopLen[i] = std::max(d, 2.f);
				}
				live = std::min(n, (live + 7) & ~7);
				for (int i = 0; i < n; i++)
					if (i >= live)
						s1[i] = s2[i] = 0.f;
				break;
			}
			case SYMPA:
			case STRING: {
				const float st = p.structure;
				const float di = st < 0.24f ? (st - 0.24f) * 4.166f : (st > 0.26f ? (st - 0.26f) * 1.35135f : 0.f);
				const int n = duck.now == SYMPA ? kStrings : 1;
				float notes[kStrings];
				notes[0] = f;
				if (n > 1) {
					const float note = 12.f * std::log2(f * sr / 440.f), ton = 12.f * std::log2(std::max(p.tonicHz, 8.f) / 440.f);
					const float list[9] = {ton, note - 12.f, note - 7.01955f, note, note + 7.01955f, note + 12.f, note + 19.01955f, note + 24.f, note + 24.f};
					const int detuned = (n - 1) >> 1, first = n - detuned;
					static constexpr float cents[4] = {0.013f, 0.011f, 0.007f, 0.017f};
					float par = st;
					for (int i = 0; i < first; i++) {
						float at = 3.f;
						if (i) {
							at = par * 7.f;
							par += (1.f - par) * 0.2f;
						}
						const int k = std::min(7, static_cast<int>(at));
						float fr = at - k;  // squash: most of the way is on a note
						const bool up = fr >= 0.5f;
						fr = up ? 2.f - 2.f * fr : 2.f * fr;
						fr *= fr;
						fr *= fr;
						fr *= fr;
						fr *= fr;
						fr = up ? 1.f - 0.5f * fr : 0.5f * fr;
						const float nn = mixf(list[k], list[k + 1], fr);
						notes[i] = std::min(440.f * pow2(nn / 12.f) * isr, 0.24f);
						if (i + first < n)
							notes[i + first] = std::min(440.f * pow2((nn + cents[i & 3]) / 12.f) * isr, 0.24f);
					}
				}
				inGain = 1.f / std::sqrt(2.f * n);
				static constexpr float rate[kStrings] = {0.5f, 0.4f, 0.35f, 0.23f};
				for (int i = 0; i < n; i++) {
					lfo[i] = wrap01(lfo[i] + rate[i] * tick * isr);
					float b = p.brightness, d = p.damping, ps = p.position;
					if (i) {
						b *= 2.f - b;
						b *= 2.f - b;
						d = 0.7f + p.damping * 0.27f;
						ps += sin1(lfo[i] + 0.25f) * (0.5f - std::fabs(0.5f - p.position)) * 0.9f;
					}
					const float x = static_cast<float>(i) / n;
					str[i].control(notes[i], di, b, d + x * (0.95f - d), clampf(ps, 0.08f, 0.92f), sr, inv);
				}
				break;
			}
			default: {
				const float at = std::min(p.structure, 1.f) * 128.f;
				const int i = std::min(127, static_cast<int>(at));
				const float ra = pow2(mixf(ratios().t[i], ratios().t[i + 1], at - i) / 12.f), m = std::min(f * ra, 0.45f);
				if (cf.v <= 0.f) {
					cf.snap(f);
					mf.snap(m);
					bright.snap(p.brightness);
					fb.snap(0.f);
				}
				cf.to(f, inv);
				mf.to(m, inv);
				bright.to(p.brightness, inv);
				fb.to((p.position - 0.5f) * 2.f, inv);
				envAmt = p.damping < 0.9f ? 1.f : (1.f - p.damping) * 10.f;
				aDec = 1.f - std::exp(-6.9078f / (0.1f * pow2(p.damping * 8.f) * sr));
				bDec = 1.f - std::exp(-6.9078f / (0.1f * pow2(p.damping * 7.f) * sr));
				break;
			}
		}
	}
	/// One sample. `in`: an outside signal (about +-1). Gives the two pick-ups, about +-1.
	void process(float hz, const Setting& p, float in, float& out, float& aux) {
		if (duck.tick(p.model))
			clear();
		if (left-- <= 0) {
			control(hz, p);
			left = tick - 1;
		}
		out = aux = 0.f;
		// (est.) the hair's grain: a little of BREATH's noise; the pull glides over 30 ms
		float x = in + breathNow * (duck.now == BOWED ? 0.25f : 1.f) * rng.bi();
		const float hitNow = strike;
		strike = 0.f;
		switch (duck.now) {
			case MODAL:
			case BOWED: {
				if (hitNow > 0.f)
					x += hitNow * 0.25f * pow2(cutNow * cutNow * 2.f) / cutNow;
				exc.step(x);
				const float u = exc.lp * 0.125f;
				alignas(32) float y[kModes];
				const int n = live;
				for (int i = 0; i < n; i++) {
					const float hp = (u - (r[i] + g[i]) * s1[i] - s2[i]) * h[i], bp = g[i] * hp + s1[i], lp = g[i] * bp + s2[i];
					s1[i] = g[i] * hp + bp;
					s2[i] = g[i] * bp + lp;
					am[i] += ad[i];
					y[i] = am[i] * bp;
				}
				for (int i = 0; i + 1 < n; i += 2) {
					out += y[i];
					aux += y[i + 1];
				}
				if (duck.now == BOWED) {
					loopUsed = true;
					pull += 33.f * isr * (breathTo - pull);
					float sum = 0.f;
					const float push = u + bowOut;
					for (int i = 0; i < bowed; i++) {
						const int k = static_cast<int>(loopLen[i]);
						const float a = loop[i][(loopAt + k) & (kLoop - 1)], c = loop[i][(loopAt + k + 1) & (kLoop - 1)];
						const float s = 0.99f * (a + (c - a) * (loopLen[i] - k));
						sum += s;
						const float hp = (push + s - (br[i] + g[i]) * b1[i] - b2[i]) * bh[i], bp = g[i] * hp + b1[i], lp = g[i] * bp + b2[i];
						b1[i] = g[i] * hp + bp;
						b2[i] = g[i] * bp + lp;
						const float o = clampf(bp * br[i], -4.f, 4.f);
						loop[i][loopAt] = std::fabs(o) < 1e-15f ? 0.f : o;
						(i & 1 ? aux : out) += 8.f * bowUp * o * am[i];
					}
					loopAt = (loopAt - 1) & (kLoop - 1);
					// BowTable: the hair holds while the speeds are close, slips when they part
					const float dv = 0.13f * pull - sum;
					float fr = std::fabs(dv * 6.f) + 0.75f;
					fr *= fr;
					fr *= fr;
					bowOut = dv * clampf(0.25f / fr, 0.0025f, 0.245f);
				}
				break;
			}
			case SYMPA:
			case STRING: {
				if (hitNow > 0.f)
					pluck.hit(fNow, cutNow * 8.f, p.position);
				exc.step(x * inGain);
				x = exc.lp + pluck.step(rng);
				const float y = x - dcx + (1.f - 63.f * isr) * dcy;
				dcx = x;
				dcy = y;
				const bool one = duck.now == STRING;
				out = str[0].step(y, true, rng);
				aux = str[0].aux;
				if (!one) {
					const float s = (0.2f / kStrings) * (out - aux);
					for (int i = 1; i < kStrings; i++) {
						out += str[i].step(s, true, rng);
						aux += str[i].aux;
					}
				}
				break;
			}
			default: {
				foll += (std::fabs(x) > foll ? 160.f : 8.f) * 6.28f * isr * (std::fabs(x) - foll);
				float ae = std::min(1.f, foll * 2.f), be = ae;
				if (hitNow > 0.f)
					ae = be = hitNow, aEnv = std::max(aEnv, 0.02f);
				hitHold = hitNow > 0.f ? hitNow : hitHold * (1.f - 1000.f * isr);
				ae = be = std::max(ae, hitHold);
				aEnv += (ae > aEnv ? 0.05f : aDec) * (ae - aEnv);
				bEnv += (be > bEnv ? 0.01f : bDec) * (be - bEnv);
				float b = bright.next();
				b *= b;
				const float lo = b < 0.5f ? 0.f : 2.f * b - 1.f, hi = b < 0.5f ? 2.f * b : 1.f, e = 0.5f + envAmt * (bEnv - 0.5f);
				const float want = (lo + hi * e) * 2.f, sl = 0.005f + hi * 0.015f;
				amount += clampf(want - amount, -sl, sl);
				const float fbk = fb.next(), pf = fbk < 0.f ? 0.5f * fbk * fbk : 0.f, mfb = fbk > 0.f ? 0.25f * fbk * fbk : 0.f;
				mp = wrap01(mp + mf.next() * (1.f + prev * pf));
				cp = wrap01(cp + cf.next());
				const float m = sin1(mp + mfb * prev), c = sin1(cp + amount * m);
				prev += 0.1f * (c - prev);
				const float gn = 1.f + envAmt * (aEnv - 1.f);
				gain += (0.005f + 0.045f * std::min(amount, 2.f)) * (gn - gain);
				out = (c + 0.5f * m) * gain;
				aux = -0.5f * m * gain;
				break;
			}
		}
		const float k = duck.g * kGain[duck.now];
		out = softClip(out * k);
		aux = softClip(aux * k);
	}
	/// part.cc, model_gains_ (est. for the balance of the strikes).
	static constexpr float kGain[kModels] = {1.4f, 1.f, 1.9f, 0.8f, 1.4f};
};

}  // namespace rings
}  // namespace moteurs
