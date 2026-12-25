#pragma once
// (lot 2412, moteurs) MACRO: ten models of the Plaits macro-oscillator, as one
// engine with a MODEL dial. Ported to C++17 / float / one sample at a time from
// github.com/pichenettes/eurorack (plaits/dsp, commit of the master branch read
// 2026-12), whose notice follows. The names of the maker and of the module are not
// used on the panel (the repository's README asks it).
//
// Copyright 2016 Emilie Gillet.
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
// The models kept, and why not the fourteen others: a machine's engine already
// plays them (pair of VA waves, two-operator FM, formant grains, wavetable,
// speech, string, modal, kick, snare, hat, VA + filter,
// six-operator FM, string machine).
//   WSHAPE  slope -> waveshaper -> folder       (waveshaping_engine.cc)
//   HARMO   24 harmonics, bumps on the spectrum (additive_engine.cc)
//   CHORD   four notes, organ to wavetable      (chord_engine.cc)
//   SWARM   eight saws in grains                (swarm_engine.cc)
//   NOISE   two clocked noises, tuned filter    (noise_engine.cc)
//   PARTICL dust through six resonators         (particle_engine.cc)
//   TERRAIN an orbit on five landscapes         (wave_terrain_engine.cc)
//   CHIP    chord of super-squares, NES bass    (chiptune_engine.cc)
//   PHASE   a phase bent by a leaning triangle, synced (phase_distortion_engine.cc)
//   ARP     CHIP clocked: each note played takes the next one of a chord
//           (chiptune_engine.cc, arpeggiator.h)
// TIMBRE, MORPH and HARMO are the module's three macros, AUX leads from its main
// output to its second one.
//
// Changed: the block of 12 samples is a tick of 1/4000 s at any rate; lookup
// tables are computed (formulas of plaits/resources/lookup_tables.py); the
// fifteen waves of CHORD's upper half are drawn by a formula (est., the module's
// are not copied); TERRAIN keeps the five landscapes that are formulas, not the
// three read in the wave banks; CHIP is the module's free mode and ARP its clocked one,
// two models here (the machine's envelope stands for the module's); the steps of PHASE's
// ratio are glided between as its table does, by a formula (est.).
#include "Outils.hpp"

namespace moteurs {
namespace plaits {

enum Model { WSHAPE, HARMO, CHORD, SWARM, NOISE, PARTICLE, TERRAIN, CHIP, PHASE, ARP, kModels };
constexpr const char* kModelSteps = "WSHAPE|HARMO|CHORD|SWARM|NOISE|PARTICL|TERRAIN|CHIP|PHASE|ARP";

/// Tables of resources/lookup_tables.py and the chord waves. Built once, by warm().
struct Tables {
	static constexpr int kWs = 128, kFold = 512, kWave = 256, kWaves = 15;
	float shape[6][2 * kWs + 1];
	float fold[kFold + 4], fold2[kFold + 4];
	float wave[kWaves + 1][kWave + 1];
	Tables() {
		const double pi = 3.14159265358979323846;
		const double scale = std::atan(8.);
		for (int i = 0; i <= kWs; i++) {
			const double x = double(i) / kWs;
			const double fade = std::min(1., 4. - 4. * x);
			double y[6];
			y[0] = std::acos(std::max(-1., std::min(1., std::tan(scale * (1. - 2. * x)) / 8.))) / pi;
			y[1] = std::acos(1. - 2. * x) / pi;
			y[2] = x;
			y[3] = (1. - std::cos(pi * x * 1.5)) * (1. - std::cos(pi * fade)) / 4.5;
			y[4] = y[5] = std::sin(pi * x * 1.5);
			for (int k = 0; k < 6; k++) {
				shape[k][kWs + i] = float(y[k]);
				shape[k][kWs - i] = float(-y[k]);
			}
		}
		double m1 = 0, m2 = 0;
		double a[kFold + 4], b[kFold + 4];
		for (int i = 0; i < kFold + 4; i++) {
			const double x = std::min(i, kFold + 2) / (kFold / 2.) - 1.;
			const double w = std::pow(std::exp(-x * x * 4.), 2.);
			a[i] = std::sin(8. * pi * x) * w + std::atan(3. * x) * (1. - w);
			m1 = std::max(m1, std::fabs(a[i]));
			// the four stages of a hardware folder (deadband() of the script)
			auto dead = [](double v, double in, double load) {
				const double fb = 150e3, sat = 10.47;
				const double o = std::max(-sat, std::min(sat, -fb / in * v));
				return (v * fb * load + o * in * load) / (fb * load + in * load + in * fb);
			};
			const double v = x * 12.;
			const double s45 = -33. / 71.4 * dead(v, 30e3, 71.4e3) - dead(v, 68e3, 33e3) - 33. / 240. * v;
			const double o = -1.5 * dead(v, 10e3, 100e3) - 150. / 44.2 * dead(v, 49.9e3, 44.2e3) - 150. / 18. * dead(v, 91e3, 18e3) - 150. / 33. * s45;
			b[i] = 0.7 * o / (0.3 + std::fabs(o));
			m2 = std::max(m2, b[i]);
		}
		for (int i = 0; i < kFold + 4; i++) {
			fold[i] = float(a[i] / m1);
			fold2[i] = float(b[i] / m2);
		}
		for (int w = 0; w <= kWaves; w++) {  // (est.) a sine, then a bump that climbs sixteen harmonics
			const double c = std::min(w, kWaves - 1) * (3.6 / (kWaves - 1));
			double top = 0, t[kWave];
			for (int i = 0; i < kWave; i++) {
				t[i] = 0;
				for (int k = 1; k <= 16; k++) {
					const double d = (std::log2(double(k)) - c) / 0.55;
					t[i] += (std::exp(-0.5 * d * d) + (k == 1 ? 0.35 : 0.)) * std::sin(2 * pi * k * i / kWave + k * k * 0.2);
				}
				top = std::max(top, std::fabs(t[i]));
			}
			for (int i = 0; i <= kWave; i++)
				wave[w][i] = float(t[i % kWave] / top);
		}
	}
};
inline const Tables& tables() {
	static const Tables t;
	return t;
}
/// Builds the tables; to be called once out of the audio thread.
inline void warm() { (void)tables(); }

inline float hermite(const float* t, float x) {
	const int i = static_cast<int>(x);
	const float f = x - i;
	const float a = t[i - 1], b = t[i], c = t[i + 1], d = t[i + 2];
	const float p = 0.5f * (c - a), v = b - c, w = p + v, q = w + v + 0.5f * (d - b);
	return (((q * f) - (w + q)) * f + p) * f + b;
}

/// The band-limited slope of oscillator.h (0 -> 1 in pw, back in 1 - pw), as -1..1.
struct Slope {
	float ph = 0.5f, nxt = 0.f;
	bool high = true;
	float step(float f, float pw) {
		f = clampf(f, 1e-6f, 0.25f);
		pw = clampf(pw, 2.f * f, 1.f - 2.f * f);
		float now = nxt;
		nxt = 0.f;
		ph += f;
		const float up = 1.f / pw, dn = 1.f / (1.f - pw), k = (up + dn) * f;
		if (high != (ph >= pw) && ph >= pw) {
			const float t = std::min(1.f, (ph - pw) / f);
			now -= k * blampThis(t);
			nxt -= k * blampNext(t);
			high = true;
		}
		if (ph >= 1.f) {
			ph -= 1.f;
			const float t = ph / f;
			now += k * blampThis(t);
			nxt += k * blampNext(t);
			high = false;
		}
		nxt += high ? 1.f - (ph - pw) * dn : ph * up;
		return 2.f * now - 1.f;
	}
};
struct BlepSaw {
	float ph = 0.f, nxt = 0.f;
	float step(float f) {
		f = std::min(f, 0.25f);
		float now = nxt;
		nxt = 0.f;
		ph += f;
		if (ph >= 1.f) {
			ph -= 1.f;
			const float t = ph / f;
			now -= blepThis(t);
			nxt -= blepNext(t);
		}
		nxt += ph;
		return 2.f * now - 1.f;
	}
};
/// string_synth_oscillator.h: four octaves of saws on one phase.
struct Divide {
	float ph = 0.f, nxt = 0.f;
	int seg = 0;
	Ramp g[4], f;
	void aim(float hz, const float* reg, float gain, float inv) {
		hz *= 8.f;
		int shift = 0;
		while (hz > 0.5f) {
			shift += 2;
			hz *= 0.5f;
		}
		float r[7] = {};
		if (shift < 8)
			for (int i = shift; i < 7; i++)
				r[i] = reg[i - shift];
		else
			hz = 0.1f;
		f.to(hz, f.v > 0.f ? inv : 1.f);
		if (std::fabs(hz - f.v) > 0.3f * hz)  // an octave turned over: no glide
			f.snap(hz);
		g[0].to((r[0] + 2.f * r[1]) * gain, inv);
		g[1].to((r[2] - r[1] + 2.f * r[3]) * gain, inv);
		g[2].to((r[4] - r[3] + 2.f * r[5]) * gain, inv);
		g[3].to((r[6] - r[5]) * gain, inv);
	}
	float step() {
		float now = nxt;
		nxt = 0.f;
		const float fr = f.next(), g8 = g[0].next(), g4 = g[1].next(), g2 = g[2].next(), g1 = g[3].next();
		ph += fr;
		int ns = static_cast<int>(ph);
		if (ns != seg) {
			float d = 0.f;
			if (ns >= 8) {
				ph -= 8.f;
				ns -= 8;
				d -= g8;
			}
			if ((ns & 3) == 0)
				d -= g4;
			if ((ns & 1) == 0)
				d -= g2;
			d -= g1;
			const float t = std::min(1.f, (ph - ns) / fr);
			now += blepThis(t) * d;
			nxt += blepNext(t) * d;
		}
		seg = ns;
		nxt += (ph - 4.f) * g8 * 0.125f + (ph - (seg & 4) - 2.f) * g4 * 0.25f + (ph - (seg & 6) - 1.f) * g2 * 0.5f + (ph - (seg & 7) - 0.5f) * g1;
		return 2.f * now;
	}
};
/// super_square_oscillator.h: a square synced by its fundamental.
struct SuperSquare {
	float mp = 0.f, sp = 0.f, nxt = 0.f;
	bool high = false;
	float step(float mf, float shape) {
		float f = mf * (shape < 0.5f ? 0.51f + 0.98f * shape : 1.f + 16.f * (shape - 0.5f) * (shape - 0.5f));
		mf = std::min(mf, 0.25f);
		f = std::min(f, 0.25f);
		bool reset = false, during = false;
		float rt = 0.f, now = nxt;
		nxt = 0.f;
		mp += mf;
		if (mp >= 1.f) {
			mp -= 1.f;
			rt = mp / mf;
			float at = sp + (1.f - rt) * f;
			reset = true;
			if (at >= 1.f) {
				at -= 1.f;
				during = true;
			}
			if (!high && at >= 0.5f)
				during = true;
			const float v = at < 0.5f ? 0.f : 1.f;
			now -= v * blepThis(rt);
			nxt -= v * blepNext(rt);
		}
		sp += f;
		while (during || !reset) {
			if (!high) {
				if (sp < 0.5f)
					break;
				const float t = std::min(1.f, (sp - 0.5f) / f);
				now += blepThis(t);
				nxt += blepNext(t);
				high = true;
			}
			if (sp < 1.f)
				break;
			sp -= 1.f;
			const float t = std::min(1.f, sp / f);
			now -= blepThis(t);
			nxt -= blepNext(t);
			high = false;
		}
		if (reset) {
			sp = rt * f;
			high = false;
		}
		nxt += sp < 0.5f ? 0.f : 1.f;
		return 2.f * now - 1.f;
	}
};
/// nes_triangle_oscillator.h, 32 steps, fading to a plain triangle up high.
struct NesTri {
	float ph = 0.f, nxt = 0.f;
	int at = 0;
	bool up = true;
	float step(float f) {
		f = std::min(f, 0.25f);
		constexpr float n = 32.f, scale = 4.f / 30.f;
		ph += f;
		const float tri = clampf((f - 0.5f / n) * 2.f * n, 0.f, 1.f), nes = 1.f - tri, tg = tri * 2.f / scale;
		float now = nxt;
		nxt = 0.f;
		if (up && ph >= 0.5f) {
			const float d = 4.f * f * tg, t = std::min(1.f, (ph - 0.5f) / f);
			now -= blampThis(t) * d;
			nxt -= blampNext(t) * d;
			up = false;
		}
		int s = static_cast<int>(ph * n);
		if (s != at) {
			bool wrap = false;
			if (s >= 32) {
				ph -= 1.f;
				s -= 32;
				wrap = true;
			}
			const float d = (s == 0 || s == 16) ? 0.f : (s < 16 ? nes : -nes);
			if (d != 0.f) {
				const float t = std::min(1.f, (ph * n - s) / (f * n));
				now += blepThis(t) * d;
				nxt += blepNext(t) * d;
			}
			if (wrap) {
				const float e = 4.f * f * tg, t = ph / f;
				now += blampThis(t) * e;
				nxt += blampNext(t) * e;
				up = true;
			}
		}
		at = s;
		nxt += nes * static_cast<float>(at < 16 ? at : 31 - at) + tg * (ph < 0.5f ? 2.f * ph : 2.f - 2.f * ph);
		return now * scale - 1.f;
	}
};
/// clocked_noise.h
struct ClockNoise {
	float ph = 0.f, s = 0.f, nxt = 0.f;
	float step(float f, Rng& r) {
		f = clampf(f, 0.f, 1.f);
		float now = nxt;
		nxt = 0.f;
		const float raw = r.bi(), amt = clampf(4.f * (f - 0.25f), 0.f, 1.f);
		ph += f;
		if (ph >= 1.f) {
			ph -= 1.f;
			const float t = std::min(1.f, ph / std::max(f, 1e-9f)), d = raw - s;
			now += d * blepThis(t);
			nxt += d * blepNext(t);
			s = raw;
		}
		nxt += s;
		return now + amt * (raw - now);
	}
};
/// fx/diffuser.h: the reverb PARTICL melts into, its lengths following the rate.
struct Diffuser {
	static constexpr int kSize = 16384;
	float b[kSize] = {};
	float rate = 1.f, lp = 0.f, lfo = 0.f;
	int w = 0;
	void setSampleRate(float sr) { rate = std::min(sr / 48000.f, 1.98f); }
	void reset() {
		std::fill(b, b + kSize, 0.f);
		lp = 0.f;
	}
	float read(float at) const {
		const int i = static_cast<int>(at);
		const float f = at - i, x = b[(w + i) & (kSize - 1)];
		return x + (b[(w + i + 1) & (kSize - 1)] - x) * f;
	}
	float ap(float in, float base, float len, float k) {
		const float tail = b[(w + static_cast<int>((base + len) * rate)) & (kSize - 1)];
		in += k * tail;
		b[(w + static_cast<int>(base * rate)) & (kSize - 1)] = in;
		return tail - k * in;
	}
	float process(float in, float amount, float rt) {
		if (--w < 0)
			w = kSize - 1;
		lfo += 0.3f / (48000.f * rate);
		if (lfo >= 1.f)
			lfo -= 1.f;
		const float c = sin1(lfo + 0.25f);
		float a = ap(in, 0.f, 125.f, 0.625f);
		a = ap(a, 127.f, 179.f, 0.625f);
		a = ap(a, 308.f, 268.f, 0.625f);
		{  // the fourth all-pass breathes
			const float tail = read((578.f + 400.f + 43.f * c) * rate);
			a += 0.625f * tail;
			b[(w + static_cast<int>(578.f * rate)) & (kSize - 1)] = a;
			a = tail - 0.625f * a;
		}
		a += rt * read((4689.f + 3070.f + 340.f * c) * rate);
		lp += 0.75f * (a - lp);
		if (std::fabs(lp) < 1e-15f)
			lp = 0.f;
		a = ap(lp, 1023.f, 1652.f, -0.625f);
		a = ap(a, 2677.f, 2009.f, 0.625f);
		b[(w + static_cast<int>(4689.f * rate)) & (kSize - 1)] = a;
		return in + amount * (a * 2.f - in);
	}
};

/// variable_shape_oscillator.h, its triangle alone, as a phase for a sine: a phasor plus
/// `amt` times the slave, which is synced by the phasor (`sync`) or runs free.
struct Bend {
	float mp = 0.f, sp = 0.f, nxt = 0.f;
	bool high = false;
	float step(float mf, float sf, float pw, bool sync, float amt) {
		pw = sf >= 0.25f ? 0.5f : clampf(pw, 2.f * sf, 1.f - 2.f * sf);
		const float up = 1.f / pw, dn = 1.f / (1.f - pw), k = (up + dn) * sf;
		auto at = [&](float p) { return p < pw ? p * up : 1.f - (p - pw) * dn; };
		bool reset = false, during = false;
		float rt = 0.f, now = nxt;
		nxt = 0.f;
		mp += mf;
		if (mp >= 1.f) {
			mp -= 1.f;
			if (sync) {
				rt = mp / mf;
				float p = sp + (1.f - rt) * sf;
				reset = true;
				if (p >= 1.f) {
					p -= 1.f;
					during = true;
				}
				during = during || (!high && p >= pw);
				const float v = at(p);
				now -= v * blepThis(rt);
				nxt -= v * blepNext(rt);
			}
		}
		sp += sf;
		while (during || !reset) {
			if (!high) {
				if (sp < pw)
					break;
				const float t = clampf((sp - pw) / sf, 0.f, 1.f);
				now -= k * blampThis(t);
				nxt -= k * blampNext(t);
				high = true;
			}
			if (sp < 1.f)
				break;
			sp -= 1.f;
			const float t = clampf(sp / sf, 0.f, 1.f);
			now += k * blampThis(t);
			nxt += k * blampNext(t);
			high = false;
		}
		if (reset) {
			sp = rt * sf;
			high = false;
		}
		nxt += at(sp);
		float p = mp;
		if (sync) {
			const float w = 4.f * (1.f - mp) * mp, p2 = p * p;
			now *= w * (2.f - w);
			p += (p2 * p2 - p) * std::fabs(pw - 0.5f) * 2.f;
		}
		return p + amt * now;
	}
};
/// PHASE's ratios (lookup_tables.py, fm_frequency_ratios), a rest on each and a glide between.
inline float bendRatio(float h) {
	static constexpr float r[23] = {0.5f, 0.50464f, 0.70711f, 0.7854f, 1.f, 1.00928f, 1.41421f, 1.5708f, 1.75f, 2.f, 2.01857f, 2.25f,
	                                2.75f, 2.82843f, 3.f, 3.14159f, 3.4641f, 4.f, 4.24264f, 4.71239f, 5.f, 5.65685f, 8.f};
	const float x = clampf(h, 0.f, 1.f) * 22.f + 0.3f;
	const int i = std::min(22, static_cast<int>(x)), j = std::min(22, i + 1);
	return r[i] + (r[j] - r[i]) * clampf((x - i - 0.6f) * 2.5f, 0.f, 1.f);
}

/// chord_bank.cc: eleven chords, played in twenty inversions.
constexpr int kChords = 11, kVoices = 5;
constexpr float kChordNotes[kChords][4] = {{0.f, 0.01f, 11.99f, 12.f}, {0.f, 7.f, 7.01f, 12.f}, {0.f, 5.f, 7.f, 12.f}, {0.f, 3.f, 7.f, 12.f}, {0.f, 3.f, 7.f, 10.f}, {0.f, 3.f, 10.f, 14.f},
                                           {0.f, 3.f, 10.f, 17.f}, {0.f, 2.f, 9.f, 16.f}, {0.f, 4.f, 11.f, 14.f}, {0.f, 4.f, 7.f, 11.f}, {0.f, 4.f, 7.f, 12.f}};
constexpr float kReg[8][7] = {{0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f}, {1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f}, {0.5f, 0.f, 0.5f, 0.f, 0.f, 0.f, 0.f}, {0.33f, 0.f, 0.33f, 0.f, 0.33f, 0.f, 0.f},
                              {0.33f, 0.f, 0.f, 0.33f, 0.f, 0.33f, 0.f}, {0.5f, 0.f, 0.f, 0.f, 0.f, 0.5f, 0.f}, {0.f, 0.5f, 0.f, 0.f, 0.f, 0.5f, 0.f}, {0.f, 0.1f, 0.1f, 0.f, 0.2f, 0.6f, 0.f}};

/// What brings each model to the level of a plain saw of 4 V (measured by
/// tests/moteurs/plaits.cpp), main output then second.
constexpr float kOutGain[kModels][2] = {{1.15f, 1.15f}, {1.3f, 1.3f}, {1.75f, 1.7f}, {3.8f, 3.2f}, {1.5f, 1.05f}, {7.5f, 3.8f}, {0.85f, 0.85f}, {1.35f, 0.9f}, {0.64f, 0.7f}, {0.62f, 0.9f}};

struct Source {
	float sr = 48000.f, isr = 1.f / 48000.f;
	int tick = 12, left = 0;
	Duck duck;
	Rng rng;
	DcBlock dc;
	Ramp f0, pTimbre, pMorph, pHarmo, a, b, c;
	// WSHAPE
	Slope sl, tri;
	// HARMO
	float amp[24] = {}, org[12] = {}, ph = 0.f;
	Ramp ha[24], ho[12];
	// CHORD, CHIP
	float wph[kVoices] = {};
	int chord = 0;
	Divide dd[kVoices];
	Ramp cf[kVoices], ca[kVoices], cd[kVoices];
	int auxMask = 0;
	SuperSquare sq[kVoices];
	NesTri bass;
	// PHASE, ARP
	Bend tied, loose;
	int pat = 0, arpNote = 0, arpOct = 0, arpDir = 1;
	bool struck = false;
	float arpR = 1.f, arpB = 1.f;
	// SWARM
	struct Grain {
		float from = 0.f, span = 1.f, ph = 1.f, fm = 0.f, amp = 0.5f, k = 0.f, was = 0.f, sine = 0.f;
		BlepSaw saw;
		Ramp f, g;
	} gr[8];
	bool burst = false, fire = false;
	// NOISE, PARTICL
	ClockNoise cn[2];
	Svf flt[6], post;
	float pre[6] = {}, dens = 0.f;
	bool fresh[6] = {};
	float spread = 0.f, q = 1.f, diff = 0.f;
	Diffuser df;

	Source() { (void)tables(); }
	void setSampleRate(float s) {
		sr = s;
		isr = 1.f / s;
		tick = std::max(1, static_cast<int>(s / 4000.f + 0.5f));
		duck.setSampleRate(s);
		dc.setSampleRate(s);
		df.setSampleRate(s);
		reset();
	}
	void clear() {
		std::fill(amp, amp + 24, 0.f);
		std::fill(org, org + 12, 0.f);
		for (Ramp& r : ho)
			r.snap(0.f);
		for (Ramp& r : ha)
			r.snap(0.f);
		for (Svf& x : flt)
			x.reset();
		post.reset();
		df.reset();
		for (int i = 0; i < kVoices; i++) {
			ca[i].snap(0.f);
			cd[i].snap(0.f);
			for (Ramp& r : dd[i].g)
				r.snap(0.f);
		}
		left = 0;
	}
	void reset() {
		rng = Rng();
		dc.reset();
		sl = tri = Slope();
		for (int i = 0; i < kVoices; i++) {
			dd[i] = Divide();
			sq[i] = SuperSquare();
			wph[i] = 0.f;
			cf[i].snap(0.f);
		}
		bass = NesTri();
		tied = loose = Bend();
		pat = arpNote = arpOct = 0;
		arpDir = 1;
		arpR = arpB = 1.f;
		struck = false;
		for (Grain& g : gr)
			g = Grain();
		for (ClockNoise& n : cn)
			n = ClockNoise();
		std::fill(pre, pre + 6, 0.f);
		ph = 0.f;
		f0.snap(0.f);
		burst = fire = false;
		clear();
	}
	/// A note begins. `sync`: phases from nought, and SWARM throws a burst.
	void start(bool sync) {
		burst = sync;
		fire = true;
		struck = true;
		left = 0;
		if (sync) {
			ph = 0.f;
			sl = tri = Slope();
			tied = loose = Bend();
		}
	}
	/// arpeggiator.h: the next note. `n` notes of the chord, `range` octaves.
	void clock(int mode, int range, int n) {
		if (n == 1 && range == 1) {
			arpNote = arpOct = 0;
			return;
		}
		if (mode == 3) {
			for (int tries = 0; tries < 16; tries++) {
				const uint32_t w = rng.next();
				const int o = static_cast<int>((w >> 4) % static_cast<uint32_t>(range)), k = static_cast<int>((w >> 20) % static_cast<uint32_t>(n));
				if (o != arpOct || k != arpNote) {
					arpOct = o;
					arpNote = k;
					return;
				}
			}
			return;
		}
		if (mode < 2)
			arpDir = mode ? -1 : 1;
		arpNote += arpDir;
		for (int turns = 0; turns < 4; turns++) {
			if (arpNote >= n || arpNote < 0) {
				arpOct += arpDir;
				arpNote = arpDir > 0 ? 0 : n - 1;
			}
			if (arpOct < range && arpOct >= 0)
				return;
			arpOct = arpDir > 0 ? 0 : range - 1;
			if (mode != 2)
				return;
			arpDir = -arpDir;
			arpNote = arpDir > 0 ? 1 : n - 2;
			arpOct = arpDir > 0 ? 0 : range - 1;
		}
		arpNote = std::max(0, std::min(n - 1, arpNote));
	}
	/// ARP: a note played clocks it. TIMBRE: up, down, both, at random, each over 1, 2 and 4 octaves.
	void arpeggio(float t, float h) {
		setChord(h);
		const float x = t * 12.f - 0.5f;
		if (std::fabs(x - pat) > 0.55f)
			pat = std::max(0, std::min(11, static_cast<int>(x + 0.5f)));
		float r[4];
		int n = 0;
		for (int i = 0; i < 4; i++) {
			const float s = kChordNotes[chord][i];
			r[i] = pow2(s / 12.f);
			while (r[i] > 2.0001f)
				r[i] *= 0.5f;
			n += s != 0.01f && s != 7.01f && s != 11.99f && s != 12.f;
		}
		std::sort(r, r + 4);
		clock(pat / 3, 1 << (pat % 3), n);
		arpB = static_cast<float>(1 << arpOct);
		arpR = r[arpNote] * arpB;
	}
	static float tame(float f, float harm, float order) {
		f *= harm;
		const float m = 0.5f / order, x = clampf(1.f - (f - m) / (0.5f - m), 0.f, 1.f);
		return x * x * x;
	}
	void bumps(float centroid, float slope, float bump, float* am, const int* idx, int n) {
		const float n1 = n - 1.f, margin = (1.f / slope - 1.f) / (1.f + bump), center = centroid * (n1 + margin) - 0.5f * margin;
		float sum = 0.001f;
		for (int i = 0; i < n; i++) {
			const float order = std::fabs(i - center) * slope;
			float g = std::max(0.f, 1.f - order) * 2.f;
			g *= g;
			g *= 1.f + sin1(0.25f + order * bump);
			g *= g;
			g *= g;
			float& x = am[idx ? idx[i] : i];
			x += 0.001f * (g - x);
			sum += x;
		}
		sum = 1.f / sum;
		for (int i = 0; i < n; i++)
			am[idx ? idx[i] : i] *= sum;
	}
	void inversions(float inv, float* ratio, float* am) {
		const float x = std::min(inv, 0.9999f) * 4.f * kVoices;
		const int in = static_cast<int>(x);
		const float fr = x - in;
		const int turns = in / 4, turned = in % 4;
		auxMask = 0;
		for (int i = 0; i < kVoices; i++)
			ratio[i] = 1.f, am[i] = 0.f;
		for (int i = 0; i < 4; i++) {
			const float r = pow2(kChordNotes[chord][i] / 12.f) * 0.25f * static_cast<float>(1 << ((3 + in - i) / 4));
			const int t = (i - turns + 2 * kVoices) % kVoices, p = (t - 1 + kVoices) % kVoices;
			if (i == turned) {
				ratio[t] = r;
				ratio[p] = r * 2.f;
				am[p] = 0.25f * fr;
				am[t] = 0.25f * (1.f - fr);
			}
			else {
				const int v = i < turned ? p : t;
				ratio[v] = r;
				am[v] = 0.25f;
			}
			if (i == 0) {
				if (i >= turned)
					auxMask |= 1 << t;
				if (i <= turned)
					auxMask |= 1 << p;
			}
		}
	}
	void setChord(float h) {
		const float x = h * (kChords - 1);
		if (std::fabs(x - chord) > 0.6f)
			chord = std::max(0, std::min(kChords - 1, static_cast<int>(x + 0.5f)));
	}
	/// The control tick: what a block of the module computes once.
	void control(float hz, float t, float m, float h) {
		const float inv = 1.f / tick, f = clampf(hz * isr, 1e-6f, 0.25f);
		if (f0.v <= 0.f) {  // the first tick after a reset: nothing slides
			f0.snap(f);
			pTimbre.snap(t);
			pMorph.snap(m);
			pHarmo.snap(h);
		}
		f0.to(f, inv);
		pMorph.to(m, inv);
		pHarmo.to(h, inv);
		switch (duck.now) {
			case WSHAPE: {
				const float slope = 3.f + std::fabs(m - 0.5f) * 5.f, sat = tame(f, slope, 16.f);
				const float wg = tame(f, slope * (3.f + std::fabs(h - 0.5f) * 2.f * sat * 5.f), 12.f), o = t * (2.f - t);
				a.to(0.5f + (h - 0.5f) * sat, inv);
				b.to(0.03f + 0.46f * t * wg, inv);
				c.to(o * (2.f - o), inv);
				break;
			}
			case HARMO: {
				static constexpr int organ[8] = {0, 1, 2, 3, 5, 7, 9, 11};
				const float rs = (1.f - 0.6f * h) * m, slope = 0.01f + 1.99f * rs * rs * rs, bp = 16.f * h * h;
				bumps(t, slope, bp, amp, nullptr, 24);
				bumps(t, slope, bp, org, organ, 8);
				for (int i = 0; i < 24; i++)
					ha[i].to(amp[i] * (1.f - 2.f * std::min(0.5f, f * (i + 1))), inv);
				for (int i = 0; i < 12; i++)
					ho[i].to(org[i] * (1.f - 2.f * std::min(0.5f, f * (i + 1))), inv);
				break;
			}
			case CHORD: {
				pTimbre.v += 0.1f * (t - pTimbre.v);
				b.v += 0.1f * (m - b.v);
				const float mo = b.v;
				setChord(h);
				float ratio[kVoices], am[kVoices], reg[7];
				inversions(pTimbre.v, ratio, am);
				const float r = std::max(1.f - mo * 2.15f, 0.f) * 6.999f;
				const int ri = std::min(6, static_cast<int>(r));
				for (int i = 0; i < 7; i++)
					reg[i] = mixf(kReg[ri][i], kReg[ri + 1][i], r - ri);
				a.to(std::max((mo - 0.535f) * 2.15f, 0.f) * (Tables::kWaves - 1.001f), inv);
				static constexpr float fade[kVoices] = {0.55f, 0.47f, 0.49f, 0.51f, 0.53f};
				for (int i = 0; i < kVoices; i++) {
					const float fn = f * 0.998f * ratio[i], w = clampf(50.f * (mo - fade[i]), 0.f, 1.f), g = clampf(4.f - fn * 32.f, 0.f, 1.f);
					cf[i].to(std::min(fn * 1.004f, 0.25f), cf[i].v > 0.f ? inv : 1.f);
					ca[i].to(am[i] * w * g, inv);
					cd[i].to((1.f - w) * g > 0.f ? 1.f : 0.f, 1.f);
					dd[i].aim(fn, reg, am[i] * (1.f - w) * g, inv);
				}
				break;
			}
			case SWARM: {
				const float rate = 440.f * pow2((t * 120.f - 69.f) / 12.f) * isr * 0.025f * tick, sp = h * h * h;
				float size = 0.25f * pow2((1.f - m) * 7.f);
				const float lift = 0.125f * clampf(std::pow(size, 0.25f), 1.f, 2.5f);  // (est.) thin clouds are lifted
				for (int i = 0; i < 8; i++) {
					Grain& g = gr[i];
					bool dice = false;
					if (burst && fire) {
						g.ph = 0.5f;
						g.fm = 16.f;
						dice = true;
					}
					else {
						g.ph += rate * g.fm;
						if (g.ph >= 1.f) {
							g.ph -= static_cast<float>(static_cast<int>(g.ph));
							dice = true;
						}
					}
					if (dice) {
						g.from += g.span;
						g.span = rng.uni() - g.from;
						g.fm = burst ? g.fm * (0.8f + 0.2f * rng.uni()) : 0.5f + 1.5f * rng.uni();
					}
					float want = 1.f;
					if (size >= 1.f)
						want = 0.5f * (sin1(0.5f * clampf((g.ph - 0.5f) * size, -1.f, 1.f) + 1.25f) + 1.f);
					if ((size >= 1.f) != (g.was >= 1.f))
						g.k = 0.5f;
					g.k *= 0.95f;
					g.was = size;
					g.amp += (0.5f - g.k) * (want - g.amp);
					const float rank = (i - 3.f) / 3.f, ex = size < 1.f ? 2.f * (g.from + g.span * g.ph) - 1.f : g.from;
					const float fn = std::min(f * pow2(4.f * ex * sp * rank) * (1.f + rank * (rank + 0.01f) * sp * 0.25f), 0.25f);
					g.f.to(fn, g.f.v > 0.f ? inv : 1.f);
					g.g.to(g.amp * lift, inv);
					size *= 0.97f;
				}
				fire = false;
				break;
			}
			case NOISE: {
				const float low = burst ? -24.f : 0.f, r = pow2(h * 4.f - 2.f);
				const float f1 = std::min(f * r, 0.45f), clk = 440.f * pow2((t * (128.f - low) + low - 69.f) / 12.f) * isr;
				if (fire && burst)
					cn[0].ph = cn[1].ph = 1.f;
				fire = false;
				q = 0.5f * pow2(m * 10.f);
				a.to(std::min(clk, 1.f), inv);
				b.to(std::min(clk * f1 / f, 1.f), inv);
				flt[0].set(f, q);
				flt[1].set(f, q);
				flt[2].set(f1, q);
				// (est.) the clock's own colour taken out of the level: a held noise is loud
				// under its clock and thin above it
				const float ck = std::min(clk, 1.f), xr = 3.14159f * f / ck, even = 3.5f * std::sqrt(ck * (1.f + xr * xr));
				c.to(clampf(even, 0.1f, 3.5f) / std::sqrt((0.5f + q) * 40.f * f), c.v > 0.f ? inv : 1.f);
				break;
			}
			case PARTICLE: {
				// (est.) TIMBRE starts at some 17 grains a second: under that (the module's first
				// half) a note often had none, and was silent
				const float tt = 0.55f + 0.45f * t, d = 440.f * pow2((60.f + tt * tt * 72.f - 69.f) / 12.f) / 48000.f;
				dens = std::min(1.f, d * d / 6.f * 48000.f * isr);
				const float qs = m >= 0.5f ? pow2((m - 0.5f) * 10.f) : 1.f, rd = 4.f * (m - 0.5f) * (m - 0.5f);
				q = 0.5f + qs * qs;
				spread = 4.f * h * h;
				diff = m < 0.5f ? rd : 0.f;
				a.to(1.f - 0.5f * t, inv);  // (est.) a dense rain is no louder than a thin one
				for (int i = 0; i < 6; i++)
					fresh[i] = true;
				post.set(f, 0.5f);
				break;
			}
			case TERRAIN: {
				const float at = std::max(1.f - 8.f * f, 0.f);
				a.to(0.1f + 0.9f * t * at * (2.f - at), inv);
				b.to(1.9f * m - 1.f, inv);
				c.to(std::min(h * 1.05f, 1.f) * 3.999f, inv);
				break;
			}
			case PHASE: {
				const float mf = std::min(0.25f, 0.5f * f * bendRatio(h));
				a.to(mf, inv);
				b.to(0.5f + 0.49f * m, inv);
				c.to(8.f * t * t * (1.f - 3.8f * mf), inv);
				break;
			}
			case ARP:
				if (struck)
					arpeggio(t, h);
				a.to(m * 0.995f, inv);
				break;
			default: {
				setChord(h);
				float ratio[kVoices], am[kVoices];
				inversions(t, ratio, am);
				a.to(m * 0.995f, inv);
				for (int i = 0; i < kVoices; i++) {
					const float fn = std::min(f * ratio[i], 0.25f);
					cf[i].to(fn, cf[i].v > 0.f ? inv : 1.f);
					ca[i].to(i & 1 ? -am[i] : am[i], inv);
				}
				break;
			}
		}
	}
	static float land(int k, float x, float y) {
		switch (k) {
			case 0: {
				const float s = 2.f * sin1(4.f + x * 1.273f);
				return (s / (1.f + std::fabs(s)) - sin1(4.f + y * (x + 1.571f) * 0.637f)) * 0.57f;
			}
			case 1: {
				const float xy = x * y;
				return sin1(4.f + sin1(4.f + (x + y) * 0.637f) / (0.2f + xy * xy) * 0.159f);
			}
			case 2: {
				const float xy = x * y;
				return sin1(4.f + sin1(4.f + 2.387f * xy) / (0.35f + xy * xy) * 0.159f);
			}
			case 3: {
				const float s = (x - 0.25f) * (y + 0.25f);
				return sin1(4.f + x * y / (2.f + std::fabs(5.f * s)) * 6.366f);
			}
			default:
				return sin1(0.159f / (0.17f + std::fabs(y - 0.25f)) + 0.477f / (0.35f + std::fabs((x + 0.5f) * (y + 1.5f))) + 4.f);
		}
	}
	/// One sample, about +-4 V. `aux` 0..1 from the main output to the second.
	float process(float hz, int model, float timbre, float morph, float harmo, float aux) {
		if (duck.tick(model))
			clear();
		if (left-- <= 0) {
			control(hz, clampf(timbre, 0.f, 1.f), clampf(morph, 0.f, 1.f), clampf(harmo, 0.f, 1.f));
			struck = false;
			left = tick - 1;
		}
		const Tables& T = tables();
		const float f = f0.next();
		float o = 0.f, x = 0.f;
		switch (duck.now) {
			case WSHAPE: {
				const float s = sl.step(f, 0.5f + 0.45f * pMorph.next()), t = tri.step(f, 0.5f);
				const float sh = a.next() * 3.9999f;
				const int k = std::max(0, std::min(4, static_cast<int>(sh)));
				const float wi = clampf(127.f * s + 128.f, 0.f, 255.99f);
				const int i = static_cast<int>(wi);
				const float fr = wi - i;
				const float mix = mixf(mixf(T.shape[k][i], T.shape[k][i + 1], fr), mixf(T.shape[k + 1][i], T.shape[k + 1][i + 1], fr), sh - k);
				const float at = clampf(mix * b.next() + 0.5f, 0.f, 0.9999f) * Tables::kFold;
				o = hermite(T.fold + 1, at);
				const float si = sin1(t * 0.25f + 0.5f);
				x = si + (-hermite(T.fold2 + 1, at) - si) * c.next();
				break;
			}
			case HARMO: {
				ph += f;
				if (ph >= 1.f)
					ph -= 1.f;
				const float s1 = sin1(ph), two = 2.f * sin1(ph + 0.25f);
				float p = 0.f, u = s1;
				for (int i = 0; i < 24; i++) {
					o += ha[i].next() * u;
					if (i < 12)
						x += ho[i].next() * u;
					const float n = two * u - p;
					p = u;
					u = n;
				}
				break;
			}
			case CHORD: {
				const float w = std::max(0.f, a.next());
				const int k = std::min(Tables::kWaves - 1, static_cast<int>(w));
				for (int i = 0; i < kVoices; i++) {
					float v = 0.f;
					const float g = ca[i].next();
					wph[i] += cf[i].next();
					if (wph[i] >= 1.f)
						wph[i] -= 1.f;
					if (g > 1e-6f) {
						const float at = wph[i] * Tables::kWave;
						const int j = static_cast<int>(at);
						const float e = at - j;
						v = g * mixf(mixf(T.wave[k][j], T.wave[k][j + 1], e), mixf(T.wave[k + 1][j], T.wave[k + 1][j + 1], e), w - k);
					}
					v += dd[i].step();
					o += v;
					if (auxMask >> i & 1)
						x += v * 3.f;
				}
				break;
			}
			case SWARM:
				for (Grain& g : gr) {
					const float fn = g.f.next(), am = g.g.next();
					o += g.saw.step(fn) * am;
					g.sine += fn;
					if (g.sine >= 1.f)
						g.sine -= 1.f;
					x += sin1(g.sine) * am;
				}
				break;
			case NOISE: {
				const float g = c.next(), md = pHarmo.next(), n1 = cn[0].step(a.next(), rng) * g, n2 = cn[1].step(b.next(), rng) * g;
				flt[0].step(n1);
				flt[1].step(n1);
				flt[2].step(n2);
				o = std::min(1.f - 2.f * md, 0.f) * flt[0].hp + (1.f - 2.f * std::fabs(md - 0.5f)) * flt[0].bp + std::max(1.f - 2.f * md, 0.f) * flt[0].lp;
				x = flt[1].bp + flt[2].bp;
				break;
			}
			case PARTICLE: {
				for (int i = 0; i < 6; i++) {
					float s = 0.f;
					const float u = rng.uni();
					if (u <= dens) {
						s = u / dens;
						if (fresh[i]) {
							const float fn = std::min(pow2(spread * rng.bi()) * f, 0.25f);
							pre[i] = 0.5f / std::sqrt(q * fn * std::sqrt(dens));
							flt[i].set(fn, q);
							fresh[i] = false;
						}
					}
					x += s;
					flt[i].step(pre[i] * s);
					o += flt[i].bp;
				}
				post.step(o);
				o = df.process(post.lp, 0.8f * diff * diff, 0.5f * diff + 0.25f) * a.next();
				break;
			}
			case TERRAIN: {
				const float r = a.next(), of = b.next(), z = std::max(0.f, c.next()), sc = 1.f - std::fabs(of);
				const int k = std::min(3, static_cast<int>(z));
				float ax = 0.f;
				for (int j = 0; j < 2; j++) {
					ph += 0.5f * f;
					if (ph >= 1.f)
						ph -= 1.f;
					const float px = r * sin1(ph) * sc + of, py = r * sin1(ph + 0.25f);
					const float v = mixf(land(k, px, py), land(k + 1, px, py), z - k);
					o += 0.5f * v;
					ax += 0.5f * (py + v);
				}
				x = sin1(1.f + 0.5f * ax);
				break;
			}
			case PHASE: {
				const float mf = a.next(), pw = b.next(), k = c.next();
				for (int j = 0; j < 2; j++) {
					o += 0.5f * sin1(tied.step(0.5f * f, mf, pw, true, k) + 0.25f);
					x += 0.5f * sin1(loose.step(0.5f * f, mf, pw, false, k) + 0.25f);
				}
				break;
			}
			case ARP:
				o = sq[0].step(f * arpR, a.next());
				x = bass.step(0.5f * f * arpB);
				break;
			default: {
				const float s = a.next();
				for (int i = 0; i < kVoices; i++)
					o += sq[i].step(cf[i].next(), s) * ca[i].next();
				x = bass.step(0.5f * f);
				break;
			}
		}
		const float* g = kOutGain[duck.now];
		return clampf(dc.process(mixf(o * g[0], x * g[1], clampf(aux, 0.f, 1.f))), -3.f, 3.f) * 4.f * duck.g;
	}
};

}  // namespace plaits
}  // namespace moteurs
