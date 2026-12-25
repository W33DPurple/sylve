#pragma once
// (lot 2412, moteurs) MACRO B: the Braids macro-oscillator, as one engine with a MODEL
// dial of nineteen. Ported from 96 kHz fixed point to C++17 / float at the
// host's rate from github.com/pichenettes/eurorack (braids/, master branch read
// 2026-12), whose notice follows. The names of the maker and of the module are not
// used on the panel (the repository's README asks it).
//
// Copyright 2012 Emilie Gillet.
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
// Of its 47 shapes those that no engine here plays already (left out: the VA
// morphs, syncs and stacks, folds, plain FM, wavetables, plucked string, drums, granular cloud, swarm, which are SWARM of MACRO):
//   CSAW      the notch at the start of the saw        (RenderCSaw)
//   BUZZ      band-limited pulses, two detuned         (RenderBuzz)
//   RING X3   three sines multiplied, overdriven       (RenderTripleRingMod)
//   COMB      a saw in a tuned comb                    (RenderSawComb + RenderComb)
//   TOY       bits bent in a circuit-bent toy          (RenderToy)
//   Z LOW/Z BAND  the Casio way to a filter            (RenderDigitalFilter)
//   VOWEL     three formants and a consonant           (RenderVowel)
//   BOWED/BLOWN/FLUTED  waveguides, after STK          (RenderBowed, -Blown, -Fluted)
//   TWIN PK   noise in two resonators                  (RenderTwinPeaksNoise)
//   CLK NOIS  a random loop clocked by the note        (RenderClockedNoise)
//   QPSK      a modem's modulation                     (RenderDigitalModulation)
// and since the second pass (lot 2412 moteurs 3), after those fourteen:
//   Z PEAK/Z HIGH  the same way, a peak and a high-pass (RenderDigitalFilter)
//   CHAOS FM  FM whose carrier bends its modulator's speed (RenderChaoticFeedbackFm)
//   BELL      eleven struck partials                   (RenderStruckBell)
//   MORSE     a keyed tone in the static of a radio    (RenderQuestionMark; the
//             message is ours, not the module's)
// TIMBRE and COLOR are the module's; BITS and RATE its own two settings.
//
// Changed: waves are formulas (no tables), lengths and poles follow the rate,
// 8-bit delay lines are floats, VOWEL's two lower formants are plain sines (the
// module's have sixteen steps), the waveguides are tuned (measured, tests/moteurs).
// (est.) BELL: COLOR's first half goes from a bell in tune (hum, prime, tierce, quint,
// nominal at -12 0 3 7 12 semitones) to the module's partials, its second half is the
// module's own travel; MORSE: the key is rounded over 2 ms, the static wanders in
// bounds; CHAOS FM runs at twice the rate.
#include <cstring>

#include "Outils.hpp"

namespace moteurs {
namespace braids {

enum Model { CSAW, BUZZ, RING3, COMB, TOY, ZLOW, ZBAND, VOWEL, BOWED, BLOWN, FLUTED, TWIN, CLOCKED, QPSK, ZPEAK, ZHIGH, CHAOS, BELL, MORSE, kModels };
constexpr const char* kModelSteps = "CSAW|BUZZ|RING X3|COMB|TOY|Z LOW|Z BAND|VOWEL|BOWED|BLOWN|FLUTED|TWIN PK|CLK NOIS|QPSK|Z PEAK|Z HIGH|CHAOS FM|BELL|MORSE";
constexpr const char* kBitSteps = "16|12|8|6|4|3|2";
constexpr const char* kRateSteps = "96K|48K|32K|24K|16K|8K|4K";
constexpr int kBits[7] = {16, 12, 8, 6, 4, 3, 2};
constexpr float kRates[7] = {96000.f, 48000.f, 32000.f, 24000.f, 16000.f, 8000.f, 4000.f};

/// Towards the level of a 4 V saw (measured by tests/moteurs/braids.cpp).
constexpr float kOutGain[kModels] = {1.25f, 1.35f, 3.8f, 1.05f, 1.f, 1.45f, 1.5f, 1.6f, 4.8f, 1.9f, 1.2f, 2.7f, 1.2f, 0.82f, 1.75f, 1.5f, 0.75f, 2.3f, 2.f};

struct Phoneme {
	float f[3], a[3];
};
constexpr Phoneme kVowels[9] = {{{27, 40, 89}, {15, 13, 1}}, {{18, 51, 62}, {13, 12, 6}}, {{15, 69, 93}, {14, 12, 7}}, {{10, 84, 110}, {13, 10, 8}}, {{23, 44, 87}, {15, 12, 1}},
                                {{13, 29, 80}, {13, 8, 0}}, {{6, 46, 81}, {12, 3, 0}}, {{9, 51, 95}, {15, 3, 0}}, {{6, 73, 99}, {7, 3, 14}}};
constexpr Phoneme kConsonants[8] = {{{6, 54, 121}, {9, 9, 0}}, {{18, 50, 51}, {12, 10, 5}}, {{11, 24, 70}, {13, 8, 0}}, {{15, 69, 74}, {14, 12, 7}},
                                    {{16, 37, 111}, {14, 8, 1}}, {{18, 51, 62}, {14, 12, 6}}, {{6, 26, 81}, {5, 5, 5}}, {{6, 73, 99}, {7, 10, 14}}};

/// BELL: the partials in semitones from the note, the module's (kBellPartials / 128) and
/// a tuned bell's (est.); their strengths; what is left of each after 1/4000 s, long and short.
constexpr int kBells = 11;
constexpr float kBellNote[kBells] = {-10.031f, -10.023f, -1.4375f, -1.4297f, 3.0078f, 9.1797f, 12.f, 17.445f, 19.016f, 22.922f, 24.297f};
constexpr float kBellTuned[kBells] = {-12.f, -11.99f, 0.f, 0.01f, 3.f, 7.f, 12.f, 17.f, 19.f, 22.92f, 24.f};
constexpr float kBellAmp[kBells] = {8192.f, 5488.f, 8192.f, 14745.f, 21872.f, 13680.f, 11960.f, 10895.f, 10895.f, 6144.f, 10895.f};
constexpr float kBellLong[kBells] = {3.f, 3.f, 3.f, 4.f, 5.f, 5.f, 6.f, 7.f, 9.f, 13.f, 17.f};  // 65536 - the module's
constexpr float kBellShort[kBells] = {228.f, 253.f, 350.f, 413.f, 697.f, 647.f, 904.f, 1127.f, 1498.f, 2234.f, 2961.f};
/// MORSE: what it sends, over and over (S I G N A L).
constexpr const char* kMorse = "... .. --. -. .- .-.. ";

/// ws_moderate_overdrive: tanh(2x), full scale kept.
inline float overdrive(float x) { return softClip(2.f * x) * 1.0373f; }
/// A band-limited pulse of `n` harmonics (a real number: the last one fades in).
inline float pulse(float ph, float n) {
	n = std::max(n, 1.f);
	const int k = static_cast<int>(n);
	const float d = -sin1(0.5f * ph);  // sign turned with the numerator's
	auto one = [&](int h) {
		const float m = 2.f * h + 1.f;
		const float y = std::fabs(d) < 1e-4f ? 1.f : -sin1(0.5f * m * ph) / (m * d);
		return (y - 1.f / m) / (1.f - 1.f / m);
	};
	const float a = one(k);
	return a + (one(k + 1) - a) * (n - k);
}

struct Source {
	static constexpr int kLine = 16384;
	float sr = 48000.f, isr = 1.f / 48000.f;
	int tick = 12, left = 0;
	Duck duck;
	Rng rng;
	DcBlock dc;
	Ramp f, t, c;
	float ph = 0.f, ph2 = 0.f, m1 = 0.f, m2 = 0.f, fm = 0.f, fm2 = 0.f;
	float nxt = 0.f, depth = 0.f;
	bool high = false, pol = false;
	float saw = 0.f, sawN = 0.f, held = 0.f, hold = 0.f, integ = 0.f;
	float bufA[kLine] = {}, bufB[kLine] = {};
	int w = 0;
	float lift = 1.f, lenA = 1.f, lenB = 1.f, res = 0.f, pitchLp = 0.f;
	float lp = 0.f, y0 = 0.f, y1 = 0.f, x0 = 0.f, age = 0.f, coef = 0.f;
	float k1 = 0.f, k2 = 0.f, k3 = 0.f, k4 = 0.f, k5 = 0.f;
	int consonant = 0, which = 0;
	float fo[3] = {}, fi[3] = {}, fa[3] = {};
	Svf z[2];
	float zg[2] = {}, drive = 1.f;
	uint32_t seed = 1, loop = 1;
	int stepAt = 0, stepsN = 8, quant = 2;
	int symbol = 0, data = 0, filt = 0;
	float crush = 0.f, crushAt = 0.f;
	float bellPh[kBells] = {}, bellFr[kBells] = {}, bellAm[kBells] = {}, bellK[kBells] = {};
	float key = 0.f, unit = 0.f, unitN = 1.f, fog = 0.5f;
	int sent = 0;
	bool down = true;

	void setSampleRate(float s) {
		sr = s;
		isr = 1.f / s;
		tick = std::max(1, static_cast<int>(s / 4000.f + 0.5f));
		duck.setSampleRate(s);
		dc.setSampleRate(s);
		reset();
	}
	void clear() {
		std::memset(bufA, 0, sizeof bufA);
		std::memset(bufB, 0, sizeof bufB);
		lp = y0 = y1 = x0 = age = 0.f;
		integ = 0.f;
		z[0].reset();
		z[1].reset();
		pitchLp = 0.f;
		left = 0;
		consonant = 0;
		symbol = 0;
		strike();
	}
	/// BELL is struck, MORSE begins its message.
	void strike() {
		for (int i = 0; i < kBells; i++) {
			bellAm[i] = kBellAmp[i] / 131072.f;
			bellPh[i] = 0.f;
		}
		sent = 0;
		unit = 0.f;
		down = true;
		unitN = 1.f;
	}
	void reset() {
		rng = Rng();
		dc.reset();
		ph = ph2 = m1 = m2 = nxt = saw = sawN = held = hold = crush = crushAt = 0.f;
		high = pol = false;
		key = 0.f;
		fog = 0.5f;
		f.snap(0.f);
		seed = loop = 1;
		stepAt = 0;
		clear();
	}
	/// A note begins (the module's strike). `sync`: the phase from nought too.
	void start(bool sync) {
		consonant = 160;
		which = static_cast<int>(rng.next() >> 29);
		seed = loop = rng.next() | 1u;
		stepAt = 0;
		symbol = 0;
		age = 0.f;
		left = 0;
		strike();
		if (sync)
			ph = ph2 = m1 = m2 = 0.f;
	}
	static float midi(float hz) { return 69.f + 12.f * std::log2(std::max(hz, 1.f) / 440.f); }
	static float hzOf(float n) { return 440.f * pow2((n - 69.f) / 12.f); }
	void control(float hz, float T, float C) {
		const float inv = 1.f / tick, fr = clampf(hz * isr, 1e-6f, 0.25f);
		if (f.v <= 0.f) {
			f.snap(fr);
			t.snap(T);
			c.snap(C);
		}
		f.to(fr, inv);
		t.to(T, inv);
		c.to(C, inv);
		const float r48 = 48000.f * isr;
		switch (duck.now) {
			case RING3:
				fm = std::min(fr * pow2((T - 0.5f) * 64.f / 12.f), 0.45f);
				fm2 = std::min(fr * pow2((C - 0.5f) * 64.f / 12.f), 0.45f);
				break;
			case BUZZ:
				fm = 0.5f / (fr * pow2((1.f - T) * 128.f / 12.f));
				fm2 = pow2(C / 24.f);  // the two lean apart, the note between them (the module: the second alone)
				coef = clampf(std::pow(std::max(fm, 1.f), 0.33f), 1.f, 6.f);  // (est.) a thin train is lifted
				break;
			case COMB: {
				const float n = midi(hz) + (T - 0.5f) * 128.f;
				pitchLp = pitchLp == 0.f ? n : pitchLp + 0.0625f * (n - pitchLp);
				lenA = clampf(sr / hzOf(std::min(pitchLp, 128.f)), 2.f, kLine - 4.f);
				res = overdrive(2.f * C - 1.f) * 0.998f;
				break;
			}
			case ZLOW:
			case ZBAND:
			case ZPEAK:
			case ZHIGH:
				// (est.) TIMBRE's end is the ceiling itself, whatever the note (the module
				// gets there early and stays)
				fm = std::min(hzOf(midi(hz) - 8.f + T * std::max(12.f, std::min(128.f, 136.f - midi(hz)))) * isr, 0.45f);
				break;
			case VOWEL: {
				const float shift = (200.f + C * 512.f) * 0.09155f * isr;
				const float v = std::min(T, 0.9999f) * 8.f;
				const int i = static_cast<int>(v);
				const bool cons = consonant > 0;
				const float lift = pow2(0.9f * std::max(0.f, v - 5.f) / 3.f);  // (est.) the last vowels are faint
				if (cons)
					consonant--;
				for (int k = 0; k < 3; k++) {
					const float fq = cons ? kConsonants[which].f[k] : mixf(kVowels[i].f[k], kVowels[i + 1].f[k], v - i);
					const float am = cons ? kConsonants[which].a[k] : mixf(kVowels[i].a[k], kVowels[i + 1].a[k], v - i);
					fi[k] = std::min(fq * shift, 0.45f);
					const float g = am < 0.5f ? 0.f : lift * std::exp(0.184f * am) * (k < 2 ? 0.0311f : 0.0078f);
					fa[k] += 0.3f * (g - fa[k]);
				}
				coef = cons && which >= 6 ? 0.031f : 0.f;
				break;
			}
			case BOWED: {
				const float p = std::pow(0.55f, r48);
				k1 = p;
				k2 = 0.95f * (1.f - p);
				const float rad = std::pow(0.85f, r48), ang = 0.0664f * r48;
				k3 = 2.f * rad * std::cos(ang);
				k4 = rad * rad;
				k5 = 0.2f * r48 * (1.f - 0.5f * T);
				// up high the bow near the very end finds no note: COLOR's travel starts further there
				const float foot = 0.45f * clampf((midi(hz) - 57.f) / 4.f, 0.f, 1.f), at = foot + (1.f - foot) * C;
				// it sings its octave: over the F of the fifth, the string of the octave below (a short one misses notes)
				const float fl = midi(hz) > 77.5f ? 0.5f * fr : fr;
				const float total = std::max(4.f, 1.f / fl + 0.3f - p / (1.f - p)), b = total * (6.f + at * 63.f) / 256.f;
				lenB = clampf(b, 1.f, kLine - 4.f);
				lenA = clampf(total - b, 1.f, kLine - 4.f);
				coef = (172.f - T * 127.f) / 32.f;
				break;
			}
			case BLOWN:
				lenA = clampf(0.5f / fr - 0.5f, 1.5f, kLine - 4.f);
				lift = pow2(2.f * (0.6f - T));  // (est.) the breath at its least and its most, 17 dB apart, brought together
				k1 = (28000.f - T * 16384.f) / 32768.f * 0.8f * std::sqrt(sr / 96000.f);
				coef = 1.f - std::pow(1.f - std::min(0.7f, 0.4f * pow2((clampf(midi(hz) - 64.f + C * 64.f, 0.f, 127.f) - 69.f) / 12.f)), 2.f * r48);
				break;
			case FLUTED: {
				// a flute has no note under the E of the fourth octave: the pipe that long jumps
				// to its upper ones, sharp; such a note is played an octave or two up, in tune
				float n = midi(hz), fl = fr;
				for (; n < 63.5f; n += 12.f)
					fl = std::min(2.f * fl, 0.25f);
				const float p = 1.f - std::pow(1.f - std::min(0.7f, 0.4f * pow2((clampf(n, 0.f, 127.f) - 69.f) / 12.f)), 2.f * r48);
				coef = p;
				k3 = std::pow(0.99f, 2.f * r48);
				// (measured) what the loop's filters and its jet take from the delay, in periods:
				// midi 36 48 60 72 84 96 by COLOR 0 .25 .5 .75 1
				static constexpr float lag[6][5] = {{0.0666f, 0.1198f, 0.0500f, 0.1223f, 0.1794f}, {0.0101f, 0.1028f, 0.0738f, 0.0955f, 0.1395f},
				                                    {0.0547f, 0.0714f, 0.0453f, 0.0500f, 0.0453f}, {0.0078f, 0.0218f, 0.0429f, 0.0500f, 0.0500f},
				                                    {-0.0084f, 0.0009f, 0.0194f, 0.0288f, 0.0500f}, {-0.0175f, -0.0038f, 0.0148f, 0.0311f, 0.0405f}};
				const float at = clampf((n - 36.f) / 12.f, 0.f, 4.999f), ct = C * 3.999f;
				const int li = static_cast<int>(at), ci = static_cast<int>(ct);
				const float lg = mixf(mixf(lag[li][ci], lag[li][ci + 1], ct - ci), mixf(lag[li + 1][ci], lag[li + 1][ci + 1], ct - ci), at - li);
				const float total = (2.f + lg) / fl;
				lenB = clampf(total * (58.f + C * 18.f) / 256.f, 1.f, kLine - 4.f);
				lenA = clampf(total - lenB, 1.f, kLine - 4.f);
				k1 = (2100.f - T * 2048.f) / 4096.f;
				break;
			}
			case TWIN: {
				const float bw = -std::log((65240.f + T * 255.f) / 65536.f) * 48000.f / 3.14159f;
				const float h2 = hzOf(clampf(midi(hz) + (C - 0.5f) * 128.f, 12.f, 128.f));
				for (int i = 0; i < 2; i++) {
					const float h = std::min(i ? h2 : hz, 0.45f * sr), q = std::max(0.5f, h / bw);
					z[i].set(h * isr, q);
					zg[i] = 1.f / std::sqrt((0.5f + q) * 40.f * h * isr);
				}
				drive = 0.25f * (2.f - T);
				break;
			}
			case CLOCKED: {
				// (est.) loops of whole octaves and fifths under the note, which is 8 steps
				// (the module: from 2 steps, a thin sound, to millions, wherever that falls)
				static constexpr int loops[9] = {128, 96, 64, 48, 32, 24, 16, 12, 8};
				stepsN = loops[std::min(8, static_cast<int>(T * 8.f + 0.5f))];
				quant = std::max(2, 1 + static_cast<int>(C * 31.99f));
				break;
			}
			case CHAOS:
				fm = std::min(fr * pow2((C - 0.5f) * 128.f / 12.f), 0.9f);
				break;
			case BELL: {
				const float to = std::min(1.f, 2.f * C), apart = 2.f * std::max(0.f, 2.f * C - 1.f), bal = (1.f - T) * (1.f - T);
				for (int i = 0; i < kBells; i++) {
					if (bellAm[i] < 1e-7f)
						bellAm[i] = 0.f;
					bellFr[i] = std::min(fr * pow2((mixf(kBellTuned[i], kBellNote[i], to) + (i & 1 ? apart : -apart)) / 12.f), 0.5f);
					bellK[i] = T > 0.976f ? 1.f : pow2(-1.442695f * mixf(kBellLong[i], kBellShort[i], bal) / 65536.f * 4000.f * isr);
				}
				break;
			}
			case MORSE:
				fm = 96000.f * isr / (3600.f + 8192.f * (1.f - T));  // units of the code a sample
				coef = 1.f - std::exp(-isr / 0.002f);
				res = 0.001f * std::sqrt(96000.f * isr);
				break;
			case QPSK:
				fm = std::min(fr * pow2((-12.f - 32.f * (1.f - T)) / 12.f), 0.25f);
				break;
			default: break;
		}
	}
	float tap(const float* b, float len) const {
		const int i = static_cast<int>(len);
		const float a = b[(w - i) & (kLine - 1)], e = b[(w - i - 1) & (kLine - 1)];
		return a + (e - a) * (len - i);
	}
	float plainSaw(float fr) {
		float now = sawN;
		sawN = 0.f;
		ph += fr;
		if (ph >= 1.f) {
			ph -= 1.f;
			const float u = ph / fr;
			now -= blepThis(u);
			sawN -= blepNext(u);
		}
		sawN += ph;
		return 2.f * now - 1.f;
	}
	float shape(float fr, float T, float C) {
		switch (duck.now) {
			case CSAW: {
				const float pw = std::min(std::max(T * 0.375f, 8.f * fr), 0.9f);
				float now = nxt;
				nxt = 0.f;
				ph += fr;
				bool wrap = ph >= 1.f;
				if (wrap)
					ph -= 1.f;
				if (!high && (ph >= pw || wrap)) {
					const float u = clampf((ph - pw) / fr, 0.f, 1.f), d = ph - depth;
					now += d * blepThis(u);
					nxt += d * blepNext(u);
					high = true;
				}
				if (high && wrap) {
					depth = C * 0.5f - 0.125f;
					const float u = ph / fr, d = depth - 1.f;
					now += d * blepThis(u);
					nxt += d * blepNext(u);
					high = false;
				}
				nxt += high ? ph : depth;
				return (now - 0.5f + 0.0625f * (1.f - C)) * 1.625f;
			}
			case BUZZ: {
				ph += fr / fm2;
				if (ph >= 1.f)
					ph -= 1.f;
				ph2 += fr * fm2;
				if (ph2 >= 1.f)
					ph2 -= 1.f;
				return 0.5f * coef * (pulse(ph, fm) + pulse(ph2, fm * 0.94f));
			}
			case RING3: {
				ph = wrap01(ph + fr);
				m1 = wrap01(m1 + fm);
				m2 = wrap01(m2 + fm2);
				return overdrive(0.25f * sin1(ph) * sin1(m1 + 0.75f) * sin1(m2 + 0.75f));
			}
			case COMB: {
				const float in = plainSaw(fr), d = tap(bufA, lenA);
				bufA[w] = clampf(d * res + 0.5f * in, -1.f, 1.f);
				w = (w + 1) & (kLine - 1);
				return clampf(0.5f * in + d, -1.f, 1.f);
			}
			case TOY: {
				const float every = std::max(1.f, 512.f * (1.f - T)) / 384000.f * sr * 4.f;
				float s = 0.f;
				static constexpr float fir[4] = {0.18665f, 0.26147f, 0.29041f, 0.26147f};
				for (float k : fir) {
					ph += 0.25f * fr;
					if (ph >= 1.f)
						ph -= 1.f;
					hold += 1.f;
					if (hold >= every) {
						const uint32_t x = static_cast<uint32_t>(C * 127.f), p = static_cast<uint32_t>(ph * 256.f) & 255u;
						held = static_cast<float>((((p ^ (x << 1)) & ~x & 255u) + (x >> 1)) & 255u) / 128.f - 1.f;
						hold = std::fmod(hold, every);
					}
					s += k * held;
				}
				return s;
			}
			case ZLOW:
			case ZBAND:
			case ZPEAK:
			case ZHIGH: {
				const bool band = duck.now == ZBAND || duck.now == ZHIGH, peak = duck.now == ZPEAK, late = peak || duck.now == ZHIGH;
				const float was = ph;
				ph += fr;
				m1 += fm;
				m2 += fm;
				if (ph >= 1.f) {
					ph -= 1.f;
					m1 = late ? 0.5f : (band ? 0.25f : 0.f);
				}
				if ((was < 0.5f) != (ph < 0.5f)) {
					pol = !pol;
					m2 = late ? 0.5f : 0.25f;
				}
				m1 = wrap01(m1);
				m2 = wrap01(m2);
				// the module's sine starts at its foot: -cos
				const float ca = -sin1(m1 + 0.25f), sq = -sin1(m2 + 0.25f), win = C < 0.5f ? 1.f - ph : (ph < 0.5f ? 2.f * ph : 2.f - 2.f * ph);
				const float pu = sq * (1.f - wrap01(2.f * ph)) * (pol ? -1.f : 1.f);
				integ = clampf(integ * (1.f - 0.02f * fr) + pu * 4.f * fm, -1.f, 1.f);
				const float a = band ? ca * win : win * (ca + 1.f) - 1.f, b = band ? pu : (peak ? 0.5f * (pu + integ) : integ);
				return mixf(a, b, C < 0.5f ? 2.f * C : 2.f - 2.f * C);
			}
			case CHAOS: {
				float s = 0.f;
				for (int k = 0; k < 2; k++) {
					ph = wrap01(ph + 0.5f * fr);
					y0 = sin1(wrap01(ph + 1.f - 0.5f * T * sin1(m1 + 0.25f)) + 0.75f);
					m1 = wrap01(m1 + 0.5f * fm * (129.f + 64.f * y0) / 256.f);
					s += 0.5f * y0;
				}
				return s;
			}
			case BELL: {
				float s = 0.f;
				for (int i = 0; i < kBells; i++) {
					const float p = bellPh[i] + bellFr[i];
					bellPh[i] = p >= 1.f ? p - 1.f : p;
					bellAm[i] *= bellK[i];
					s += bellAm[i] * sin1(bellPh[i]);
				}
				return clampf(s, -1.f, 1.f);
			}
			case MORSE: {
				unit += fm;
				if (unit >= unitN) {
					unit -= unitN;
					if (down) {  // the key up: one unit, three between two letters
						down = false;
						unitN = kMorse[++sent] == ' ' ? 3.f : 1.f;
						if (kMorse[sent] == ' ' && !kMorse[++sent]) {
							sent = 0;
							unitN = 7.f;
						}
					}
					else {
						down = true;
						unitN = kMorse[sent] == '-' ? 3.f : 1.f;
					}
				}
				key += coef * ((down ? 1.f : 0.f) - key);
				ph += fr;
				if (ph >= 1.f)
					ph -= 1.f;
				const float si = sin1(ph);
				fog = clampf(fog + rng.bi() * res, -1.f, 1.f);
				const float st = std::max(0.03125f + 0.125f * C, std::fabs(fog) * 0.49f * C);
				const float y = clampf(0.75f * key * si + rng.bi() * st * si, -1.f, 1.f);
				return clampf(y + 2.f * y * y * C, -1.f, 1.f);
			}
			case VOWEL: {
				ph += fr;
				bool r = ph >= 1.f;
				if (r)
					ph -= 1.f;
				if (coef > 0.f)
					r = wrap01(ph + 1.f + coef * rng.bi()) < fr;
				float s = 0.f;
				for (int k = 0; k < 3; k++) {
					fo[k] = r ? 0.f : wrap01(fo[k] + fi[k]);
					s += fa[k] * (k < 2 ? sin1(fo[k]) : (fo[k] < 0.5f ? 1.f : -1.f));
				}
				return overdrive(s * (1.f - ph));
			}
			case BOWED: {
				const float br = tap(bufB, lenB), nut = -tap(bufA, lenA);
				lp = br * k2 + lp * k1;
				const float bow = age < 0.025f ? age * 8.f : std::max(0.16f, 0.2f - (age - 0.025f) * 8.f);
				age = std::min(age + isr, 1.f);
				const float dv = bow - (nut - lp), a = std::fabs(dv) * coef + 0.75f, a2 = a * a, nv = dv * std::min(1.f, 1.f / (a2 * a2));
				bufA[w] = clampf(nv - lp, -2.f, 2.f);
				bufB[w] = clampf(nv + nut, -2.f, 2.f);
				w = (w + 1) & (kLine - 1);
				const float y = br * k5 + y0 * k3 - y1 * k4, o = y - y1;
				y1 = y0;
				y0 = y;
				return clampf(o, -1.f, 1.f);
			}
			case BLOWN: {
				const float br = 0.8f + k1 * rng.bi(), d = 0.5f * tap(bufA, lenA), pd = -0.95f * (d + lp) - br;
				lp = d;
				const float o = clampf(pd * clampf(0.7f - 0.3f * pd, -1.f, 1.f) + br, -1.f, 1.f);
				bufA[w] = o;
				w = (w + 1) & (kLine - 1);
				y0 += coef * (o - y0);
				return y0 * lift;
			}
			case FLUTED: {
				const float bore = tap(bufA, lenA), jet = tap(bufB, lenB);
				float br = 1.3f * (age < 0.0017f ? age / 0.0017f : std::max(0.8f, 1.f - (age - 0.0017f) * 60.f));
				age = std::min(age + isr, 1.f);
				br += k1 * rng.bi() * br;
				lp += coef * (-bore - lp);
				y0 = k3 * y0 + lp - x0;
				x0 = lp;
				bufB[w] = clampf(br - 0.5f * y0, -2.f, 2.f);
				const float j = clampf(jet, 0.f, 2.f);
				bufA[w] = clampf(std::min(1.f, j * j * j - j) + 0.5f * y0, -2.f, 2.f);
				w = (w + 1) & (kLine - 1);
				return clampf(0.5f * bore, -1.f, 1.f);
			}
			case TWIN: {
				const float n = rng.bi();
				z[0].step(n * zg[0]);
				z[1].step(n * zg[1]);
				return overdrive((z[0].bp + z[1].bp) * drive);
			}
			case CLOCKED: {
				float k = fr * 8.f;
				while (k > 0.5f)
					k *= 0.5f;
				float now = nxt;
				nxt = 0.f;
				ph += k;
				if (ph >= 1.f) {
					ph -= 1.f;
					if (++stepAt >= stepsN) {
						stepAt = 0;
						loop = seed;
					}
					loop = loop * 1664525u + 1013904223u;
					const int s = static_cast<int>((loop >> 16) * static_cast<uint32_t>(quant) >> 16);
					const float v = (2.f * s + 1.f) / quant - 1.f, d = v - held, u = ph / k;
					now += d * blepThis(u);
					nxt += d * blepNext(u);
					held = v;
				}
				nxt += held;
				return now;
			}
			default: {
				ph += fr;
				if (ph >= 1.f)
					ph -= 1.f;
				m1 += fm;
				if (m1 >= 1.f) {
					m1 -= 1.f;
					symbol++;
					if (!(symbol & 3)) {
						if (symbol >= 64 + 4 * 256)
							symbol = 0;
						if (symbol < 32)
							data = 0;
						else if (symbol < 48)
							data = 0x99;
						else if (symbol < 64)
							data = 0xcc;
						else {
							filt = (filt * 3 + static_cast<int>(C * 32767.f)) >> 2;
							data = (filt >> 7) & 255;
						}
					}
					else
						data >>= 2;
				}
				static constexpr float Q[4] = {1.f, -1.f, -1.f, 1.f}, I[4] = {1.f, 1.f, -1.f, -1.f};
				// the symbols' corners are rounded over a few samples (the module: 96 kHz, bare)
				x0 += 0.35f * (Q[data & 3] - x0);
				y1 += 0.35f * (I[data & 3] - y1);
				return 0.705f * (x0 * sin1(ph + 0.25f) + y1 * sin1(ph));
			}
		}
	}
	/// One sample, about +-4 V. `bits`, `rate`: steps of kBits, kRates.
	float process(float hz, int model, float timbre, float color, int bits, int rate) {
		if (duck.tick(model))
			clear();
		if (left-- <= 0) {
			control(hz, clampf(timbre, 0.f, 1.f), clampf(color, 0.f, 1.f));
			left = tick - 1;
		}
		const float fr = f.next(), T = t.next(), C = c.next();
		float y = clampf(shape(fr, T, C) * kOutGain[duck.now], -2.f, 2.f);
		if (rate > 0 && kRates[rate] < sr) {
			crushAt += kRates[rate] * isr;
			if (crushAt >= 1.f) {
				crushAt -= 1.f;
				crush = y;
			}
			y = crush;
		}
		if (bits > 0) {
			const float q = static_cast<float>(1 << (kBits[bits] - 1));
			y = std::floor(y * q + 0.5f) / q;
		}
		return dc.process(y) * 4.f * duck.g;
	}
};

}  // namespace braids
}  // namespace moteurs
