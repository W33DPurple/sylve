#pragma once
// (lot 2412, moteurs) SHIFTER: two wavetable oscillators through a combination of
// their bits, a folder and a resonator, after the Shapeshifter (Intellijel /
// Cylonix), written from its manual (ref/moteurs/shifter/SOURCES.md).
//
// Documented:
//   banks of eight waves, a smooth passage from one to the next (SHAPE 1, SHAPE 2);
//   the eight combinations: OSC1 the first alone, RING the product, MIN the lower,
//   PONG the first when over nought else the second when under else nought, INLV bits
//   taken by turns, AND, XOR, GLCH each bit set when both are set and cleared when
//   both are clear, a rise of the second bit pushing the phases by 1/4 and 1/8;
//   16 bits; RATIO of the second oscillator, held on intervals (QUANT);
//   ECHO a delay of one period of the second oscillator, its feedback and its share
//   growing together, a hold at the end; FOLD after it, a wave folder.
// (est.): the waves (formulas, Ondes.hpp: eight banks, not 128), the folder's curve,
// the list of intervals. (lot 2412 moteurs 3) CHORD, documented too: the first
// oscillator in eight copies on the intervals of a chord (fifteen of the manual's 64),
// a small detuning in hertz between them, then the drive that saturates their sum; the
// detuning's amount is ours (est.). Three combinations more, after those of the Warps
// (warps/dsp/modulator.cc of github.com/pichenettes/eurorack, Copyright 2014 Emilie
// Gillet, MIT licence, the notice of Plaits.hpp): FOLDED the two folded together, DIODE a
// diode ring, COMPAR comparisons led from one to the next. FOLD, there, is their amount
// (from a fifth of it), not the folder. Not kept: vocoder, presets, percussion (the
// machines have their own), the clock of 25 MHz (here four times the rate).
#include <cstring>

#include "Ondes.hpp"

namespace moteurs {
namespace shifter {

enum Combo { C_OSC1, C_RING, C_MIN, C_PONG, C_INLV, C_AND, C_XOR, C_GLCH, C_FOLDED, C_DIODE, C_COMPAR, kCombos };
constexpr const char* kComboSteps = "OSC1|RING|MIN|PONG|INLV|AND|XOR|GLCH|FOLDED|DIODE|COMPAR";
constexpr const char* kRatioSteps = "1/4|1/3|1/2|2/3|3/4|1|5/4|4/3|3/2|2|3|4|5|7|8|16";
constexpr int kRatios = 16;
constexpr float kRatio[kRatios] = {0.25f, 1.f / 3.f, 0.5f, 2.f / 3.f, 0.75f, 1.f, 1.25f, 4.f / 3.f, 1.5f, 2.f, 3.f, 4.f, 5.f, 7.f, 8.f, 16.f};

/// CHORD, eight intervals in semitones each (the manual's table).
constexpr int kChords = 16;
constexpr const char* kChordSteps = "OFF|UNISON|OCTAVE|SUB OCT|FIFTH|SUS|MINOR|MAJOR|MIN 7|MAJ 7|DOM 7|MIN 9|MAJ 9|DIM|AUG|WIDE";
constexpr float kChord[kChords][8] = {{0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 12, 12, 12, 12}, {0, 0, 0, 0, -12, -12, 12, 12},
                                      {0, 0, 0, 0, 7, 7, 7, 7}, {0, 5, 7, 0, 5, 7, 5, 7}, {0, 3, 7, 0, 3, 7, 0, 3}, {0, 4, 7, 0, 4, 7, 0, 4},
                                      {0, 3, 7, 10, 0, 3, 7, 10}, {0, 4, 7, 11, 0, 4, 7, 11}, {0, 4, 7, 10, 0, 4, 7, 10}, {0, 3, 7, 10, 14, 14, 7, 10},
                                      {0, 4, 7, 11, 14, 14, 7, 11}, {0, 3, 6, 0, 3, 6, 0, 6}, {0, 4, 8, 0, 4, 8, 0, 8}, {0, 12, 14, 17, 7, 24, -12, 7}};
/// (est.) the detuning of each copy in hertz; the first is the note itself.
constexpr float kApart[8] = {0.f, 0.61f, -0.53f, 0.29f, -0.83f, 0.97f, -0.37f, 0.71f};

constexpr float kOutGain[kCombos] = {1.f, 2.1f, 1.15f, 1.1f, 1.f, 1.1f, 1.f, 1.f, 1.1f, 1.f, 1.35f};
/// The banks whose waves are thin, brought near the others (measured).
constexpr float kBankGain[8] = {1.f, 1.f, 1.f, 1.6f, 1.55f, 1.f, 1.1f, 1.15f};

struct Source {
	static constexpr int kLine = 8192;
	float sr = 48000.f, isr = 1.f / 48000.f, k = 0.01f;
	Duck duck;
	DcBlock dc, dcIn;
	Down4 dn;
	ondes::Morph w1, w2;
	float a = 0.f, b = 0.f, sm[2] = {}, bankG = 1.f, len = 100.f, ratio = 1.f;
	uint32_t held = 0;
	float line[kLine] = {};
	int w = 0, left = 0, tick = 64;
	bool fresh = true;
	float ch[8] = {}, chR[8] = {}, many = 0.f;
	int chordAt = 0;
	Source() { (void)ondes::cube(); }
	void setSampleRate(float s) {
		sr = s;
		isr = 1.f / s;
		k = 1.f - std::exp(-1.f / (0.002f * s));
		tick = std::max(1, static_cast<int>(s / 750.f + 0.5f));
		duck.setSampleRate(s);
		dc.setSampleRate(s);
		dcIn.setSampleRate(s);
		reset();
	}
	void reset() {
		a = b = 0.f;
		held = 0;
		std::memset(line, 0, sizeof line);
		w1.reset();
		w2.reset();
		dn.reset();
		dc.reset();
		dcIn.reset();
		fresh = true;
		left = 0;
	}
	void start(bool sync) {
		if (sync) {
			a = b = 0.f;
			std::fill(ch, ch + 8, 0.f);
		}
	}
	/// The diode of modulator.cc (after J. Parker, DAFx-11).
	static float diode(float x) {
		const float d = 2.f * std::max(0.f, std::fabs(x) - 0.667f);
		return 0.0432477f * d * d * (x > 0.f ? 1.f : -1.f);
	}
	/// atan, within 0.005.
	static float arc(float x) {
		const float a = std::fabs(x), t = a > 1.f ? 1.f / a : a, y = t / (1.f + 0.28f * t * t);
		return std::copysign(a > 1.f ? 1.5707963f - y : y, x);
	}
	static float folded(float x, float y, float k) {
		const float s = 0.427f * (x + y + 0.25f * x * y) * (0.02f + k), u = 8.f * s / (1.f + std::fabs(8.f * s)), w = pow2(-11.54f * u * u);
		return 0.8f * (sin1(4.f * u) * w + arc(3.f * u) * (1.f - w));
	}
	static float compared(float x, float y, float k) {
		const float ax = std::fabs(x), ay = std::fabs(y), s[4] = {std::min(x, y), y > 0.05f ? y : x, ax > ay ? x : y, ax > ay ? ax : -ay}, p = k * 2.995f;
		const int i = static_cast<int>(p);
		return mixf(s[i], s[i + 1], p - i);
	}
	/// One sample, about +-4 V. shape1, shape2, fold, echo 0..1; bank 0..7; ratio a step;
	/// chord a step of kChordSteps (0 = the one oscillator).
	float process(float hz, float shape1, float shape2, int combo, int bank, int ratioStep, float fold, float echo, int chord = 0) {
		duck.tick(combo);
		const float want[2] = {clampf(fold, 0.f, 1.f), clampf(echo, 0.f, 1.f)};
		for (int i = 0; i < 2; i++)
			sm[i] = fresh ? want[i] : sm[i] + k * (want[i] - sm[i]);
		const float bg = kBankGain[std::max(0, std::min(7, bank))];
		bankG = fresh ? bg : bankG + k * (bg - bankG);
		const bool own = duck.now >= C_FOLDED;
		if (left-- <= 0) {
			left = tick - 1;
			chord = std::max(0, std::min(kChords - 1, chord));
			if (chord)
				chordAt = chord;
			ratio = kRatio[std::max(0, std::min(kRatios - 1, ratioStep))];
			// 0.25: the rate here is four times the output's, and the bits need room
			w1.aim(clampf(shape1, 0.f, 1.f) * 7.f, 2.f, static_cast<float>(bank), hz * isr * (chord ? 1.f : 0.5f), 1.f / tick, fresh);
			w2.aim(clampf(shape2, 0.f, 1.f) * 7.f, 2.f, static_cast<float>(bank), hz * ratio * isr * 0.5f, 1.f / tick, fresh);
			for (int i = 0; i < 8; i++)
				chR[i] = std::min((hz * pow2(kChord[chordAt][i] / 12.f) + kApart[i] * (chordAt == 1 ? 2.5f : 1.f)) * isr, 0.45f) * 0.25f;
		}
		const float to = chord ? 1.f : 0.f;
		many = fresh ? to : many + k * (to - many);
		if (!chord && many < 1e-4f)
			many = 0.f;
		const float f = std::min(hz * isr, 0.25f) * 0.25f, f2 = std::min(hz * ratio * isr, 0.45f) * 0.25f;
		w1.tick();
		w2.tick();
		for (int q = 0; q < 4; q++) {
			a += f;
			b += f2;
			if (a >= 1.f)
				a -= 1.f;
			if (b >= 1.f)
				b -= 1.f;
			float x = w1.read(a);
			if (many > 0.f) {
				float s = 0.f;
				for (int i = 0; i < 8; i++) {
					ch[i] += chR[i];
					if (ch[i] >= 1.f)
						ch[i] -= 1.f;
					s += w1.read(ch[i]);
				}
				x = mixf(x, softClip(0.45f * s), many);
			}
			const float y = duck.now == C_OSC1 ? 0.f : w2.read(duck.now == C_XOR ? wrap01(b + 0.25f) : b);  // XOR of two waves alike: a quarter apart, or it is silent
			float o = x;
			switch (duck.now) {
				case C_OSC1: break;
				case C_RING: o = x * y; break;
				case C_MIN: o = std::min(x, y); break;
				case C_FOLDED: o = folded(x, y, 0.2f + 0.8f * sm[0]); break;
				case C_DIODE: o = softClip((diode(x + 2.f * y) + diode(x - 2.f * y)) * (4.f + 24.f * sm[0])); break;
				case C_COMPAR: o = compared(x, y, sm[0]); break;
				case C_PONG: o = x > 0.f ? x : (y < 0.f ? y : 0.f); break;
				default: {
					// two's complement, as the module's words
					const uint32_t u = static_cast<uint32_t>(static_cast<int32_t>(clampf(x, -1.f, 1.f) * 32767.f)) & 0xFFFFu;
					const uint32_t v = static_cast<uint32_t>(static_cast<int32_t>(clampf(y, -1.f, 1.f) * 32767.f)) & 0xFFFFu;
					uint32_t r;
					if (duck.now == C_INLV)
						r = (u & 0xAAAAu) | (v & 0x5555u);
					else if (duck.now == C_AND)
						r = u & v;
					else if (duck.now == C_XOR)
						r = u ^ v;
					else {
						r = (held | (u & v)) & (u | v);
						if ((r & 0x4000u) && !(held & 0x4000u)) {
							a = wrap01(a + 0.25f);
							b = wrap01(b + 0.125f);
						}
						held = r;
					}
					o = static_cast<float>(static_cast<int16_t>(r)) * (1.f / 32768.f);
					break;
				}
			}
			dn.push(o);
		}
		float y = dcIn.process(dn.out() * kOutGain[duck.now] * bankG) * duck.g;
		// ECHO: one period of the second oscillator round again
		const float period = clampf(1.f / std::max(hz * ratio * isr, 1e-5f), 2.f, kLine - 4.f);
		len += (fresh ? 1.f : 6.f * isr * 30.f) * (period - len);
		fresh = false;
		const float e = sm[1];
		if (e > 0.0005f) {
			const int i = static_cast<int>(len);
			const float t0 = line[(w - i) & (kLine - 1)], t1 = line[(w - i - 1) & (kLine - 1)], t = t0 + (t1 - t0) * (len - i);
			const float fb = e * (2.f - e) * 0.99f;
			line[w] = softClip(y * std::sqrt(1.f - fb * fb) * 1.2f + fb * t);
			y = y * (1.f - 0.5f * std::min(1.f, 1.6f * e)) + t * 1.3f * std::min(1.f, 1.6f * e);
		}
		else
			line[w] = 0.f;
		w = (w + 1) & (kLine - 1);
		// FOLD: a gain, then a sine that takes the crests back
		if (sm[0] > 0.f && !own) {
			const float g = 1.f + 6.f * sm[0], s = std::min(1.f, 8.f * sm[0]);
			y = mixf(y, sin1(0.22f * g * y), s);
		}
		return dc.process(y) * 4.f;
	}
};

}  // namespace shifter
}  // namespace moteurs
