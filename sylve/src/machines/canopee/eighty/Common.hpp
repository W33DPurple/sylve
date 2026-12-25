#pragma once
// (2026-12-25, lot 2412 moteurs 4) What the instruments of EIGHTIES share. Each is one
// voice, without its filter nor its envelopes (Eighties.hpp has them):
//   reset()          a note from rest
//   slow(const In&)  every 16 samples, its settings and the pitch
//   next()           a sample, near +-1
// The one-shots and the loops these machines read from their ROMs are MADE HERE, by a
// sum of partials and of noise: no sample, no factory sound. Pure C++17, no Rack header,
// nothing allocated; the tables once, by the first engine (the UI thread).
#include "../../racine/BasseParts.hpp"

namespace eighty {

using racine::basse::clamp;
using racine::basse::clamp01;
using racine::basse::exp2;
using racine::basse::sat;
using racine::basse::sine;

constexpr int kOwn = 7;  // the settings of an instrument (its page: MODEL and these)

struct In {
	float sr = 48000.f, hz = 261.6256f, inc = 0.005f;  // the note, its cycles a sample
	const float* q = nullptr;                          // its settings, 0..1 or whole positions
	float env = 0.f, lfo = 0.f;                        // the filter's envelope 0..1, the LFO x MOTION -1..1
	float vel = 1.f, bpm = 120.f;
	int key = 60;  // (moteurs 5)
};

constexpr float kRom = 32768.f, kRoot = 261.6256f;  // the rate of the tables, the note they were made at

/// ATTACKS: half a second each, struck once, at C4. LOOPS: a quarter of a second, going round.
constexpr int kAttacks = 8, kAtkSize = 16384, kLoops = 6, kLoopSize = 8192, kOct = 3;
constexpr const char* kAttackSteps = "OFF|BREATH|MALLET|PLUCK|BOW|STEEL|PIPE|CHIME|SPIT";
constexpr const char* kLoopSteps = "BREATH|METAL|GRAVEL|VOWEL|RAIN|HUM";
struct Rom {
	float a[kAttacks][kOct][kAtkSize + 1], l[kLoops][kOct][kLoopSize + 1];
	/// Two samples into one, once an octave up: what is read fast folds little.
	template <int N>
	static void halve(float (&t)[kOct][N], int size, bool round) {
		for (int o = 1; o < kOct; o++) {
			// the same length and rate, a gentle low-pass more at each octave
			for (int i = 0; i < size; i++) {
				const int d = 1 << (o - 1);
				auto at = [&](int k) { return round ? t[o - 1][(k + size) & (size - 1)] : (k < 0 || k >= size ? 0.f : t[o - 1][k]); };
				t[o][i] = 0.0625f * (at(i - 2 * d) + at(i + 2 * d)) + 0.25f * (at(i - d) + at(i + d)) + 0.375f * at(i);
			}
			t[o][size] = round ? t[o][0] : 0.f;
		}
	}
	Rom() {
		racine::basse::Noise n;
		struct Mode {
			float ratio, amp, tau;
		};
		// what rings: its partials (of C4), how long each; what blows: the noise, its band and its time
		struct Hit {
			Mode m[7];
			float noise, hz, q, tau, rise;
		};
		static constexpr Hit kHit[kAttacks] = {
		    {{{1.f, 0.25f, 0.09f}, {2.f, 0.12f, 0.06f}}, 1.0f, 1900.f, 0.9f, 0.11f, 0.012f},                                               // BREATH
		    {{{1.f, 1.f, 0.16f}, {4.f, 0.5f, 0.05f}, {10.f, 0.22f, 0.02f}}, 0.35f, 2600.f, 0.8f, 0.006f, 0.0004f},                          // MALLET
		    {{{1.f, 0.7f, 0.12f}, {2.f, 0.6f, 0.09f}, {3.f, 0.5f, 0.07f}, {4.f, 0.4f, 0.05f}, {5.f, 0.35f, 0.04f}, {7.f, 0.3f, 0.03f}, {9.f, 0.2f, 0.02f}}, 0.5f, 3500.f, 0.7f, 0.004f, 0.0003f},  // PLUCK
		    {{{1.f, 0.5f, 0.2f}, {2.f, 0.4f, 0.16f}, {3.f, 0.35f, 0.14f}, {4.f, 0.25f, 0.12f}, {6.f, 0.2f, 0.08f}}, 0.7f, 2900.f, 1.4f, 0.08f, 0.02f},  // BOW
		    {{{1.f, 0.7f, 0.18f}, {2.f, 0.7f, 0.15f}, {5.f, 0.4f, 0.1f}, {8.f, 0.4f, 0.09f}, {11.f, 0.3f, 0.07f}, {13.f, 0.25f, 0.05f}}, 0.2f, 5200.f, 0.8f, 0.01f, 0.0003f},  // STEEL
		    {{{1.f, 0.3f, 0.07f}, {2.f, 0.8f, 0.04f}, {3.f, 0.3f, 0.03f}}, 0.8f, 1050.f, 2.5f, 0.045f, 0.004f},                              // PIPE (the chiff)
		    {{{1.f, 0.5f, 0.2f}, {2.76f, 0.7f, 0.16f}, {5.4f, 0.55f, 0.12f}, {8.93f, 0.4f, 0.08f}, {13.3f, 0.25f, 0.05f}}, 0.1f, 6000.f, 0.8f, 0.004f, 0.0002f},  // CHIME (a bar)
		    {{{1.f, 0.2f, 0.03f}, {1.5f, 0.25f, 0.03f}}, 1.2f, 3300.f, 1.8f, 0.022f, 0.001f},                                                 // SPIT
		};
		for (int k = 0; k < kAttacks; k++) {
			const Hit& h = kHit[k];
			float bp = 0.f, lp = 0.f, top = 1e-6f;
			const float f = 2.f * std::sin(3.14159265f * h.hz / kRom);
			for (int i = 0; i < kAtkSize; i++) {
				const float t = static_cast<float>(i) / kRom, rise = 1.f - std::exp(-t / h.rise);
				float y = 0.f;
				for (const Mode& m : h.m)
					if (m.amp > 0.f)
						y += m.amp * std::exp(-t / m.tau) * sine(std::fmod(kRoot * m.ratio * t, 1.f));
				lp += f * bp;
				bp += f * (n.next() - lp - bp / h.q);
				y += h.noise * 1.6f * bp * std::exp(-t / h.tau);
				const float left = static_cast<float>(kAtkSize - i) / 2048.f;
				a[k][0][i] = y * rise * (left < 1.f ? left : 1.f);
				top = std::fmax(top, std::fabs(a[k][0][i]));
			}
			for (int i = 0; i < kAtkSize; i++)
				a[k][0][i] /= top;
			a[k][0][kAtkSize] = 0.f;
			halve(a[k], kAtkSize, false);
		}
		// the loops: partials that close on the length (4 Hz apart), phases at random: they go round without a seam
		static float cosine[kLoopSize];
		for (int i = 0; i < kLoopSize; i++)
			cosine[i] = static_cast<float>(std::cos(6.283185307179586 * i / kLoopSize));
		for (int k = 0; k < kLoops; k++) {
			float* t = l[k][0];
			for (int i = 0; i <= kLoopSize; i++)
				t[i] = 0.f;
			auto add = [&](int bin, float amp) {
				const int ph = static_cast<int>((n.next() + 1.f) * 0.5f * (kLoopSize - 1));
				for (int i = 0; i < kLoopSize; i++)
					t[i] += amp * cosine[(static_cast<int64_t>(bin) * i + ph) & (kLoopSize - 1)];
			};
			auto bump = [](float hz, float at, float width) {
				const float d = std::log2(hz / at) / width;
				return std::exp(-d * d);
			};
			if (k == 1)  // METAL: twenty partials that agree on nothing
				for (int j = 0; j < 20; j++)
					add(static_cast<int>(70.f * std::pow(1.171f, static_cast<float>(j)) + 9.f * n.next()), 0.6f + 0.4f * n.next());
			else if (k == 5)  // HUM: the note's own low harmonics, and their neighbours that beat
				for (int h = 1; h <= 12; h++)
					for (int s = -1; s <= 1; s++)
						add(65 * h + s, (s ? 0.45f : 1.f) / static_cast<float>(h));
			else
				for (int b = 12; b < 2300; b += 5 + static_cast<int>(3.f * std::fabs(n.next()))) {
					const float hz = 4.f * static_cast<float>(b);
					float amp = 0.f;
					switch (k) {
						case 0: amp = bump(hz, 1700.f, 1.1f); break;
						case 2: amp = bump(hz, 420.f, 1.3f); break;
						case 3: amp = bump(hz, 640.f, 0.16f) + 0.8f * bump(hz, 1150.f, 0.13f) + 0.4f * bump(hz, 2700.f, 0.12f); break;
						default: amp = bump(hz, 5200.f, 0.8f); break;
					}
					if (amp > 0.01f)
						add(b, amp);
				}
			if (k == 2 || k == 4)  // GRAVEL, RAIN: in grains
				for (int i = 0; i < kLoopSize; i++) {
					const int grain = k == 2 ? 512 : 256;
					const uint32_t h = (static_cast<uint32_t>(i / grain) * 2654435761u) >> 24;
					const float x = static_cast<float>(i % grain) / static_cast<float>(grain);
					t[i] *= (h > 110 ? 1.f : 0.12f) * (1.f - x) * (x < 0.04f ? 25.f * x : 1.f);
				}
			double e = 0.0;
			for (int i = 0; i < kLoopSize; i++)
				e += t[i] * t[i];
			const float g = 0.35f / static_cast<float>(std::sqrt(e / kLoopSize));
			for (int i = 0; i < kLoopSize; i++)
				t[i] = clamp(g * t[i], -1.4f, 1.4f);
			t[kLoopSize] = t[0];
			halve(l[k], kLoopSize, true);
		}
	}
	static const Rom& get() {
		static const Rom r;
		return r;
	}
};

inline int octaveOf(float rate) { return rate < 1.1f ? 0 : (rate < 2.2f ? 1 : 2); }

/// An ATTACK played once, its pitch the note's.
struct Shot {
	const float* t = nullptr;
	float at = 0.f, rate = 0.5f;
	/// `k` 0 none, 1.. kAttacks; from its start.
	void fire(int k) {
		which = k;
		at = 0.f;
		t = nullptr;
	}
	void tune(float hz, float sr) {
		rate = clamp(hz / kRoot * kRom / sr, 0.01f, 12.f);
		t = which > 0 && which <= kAttacks ? Rom::get().a[which - 1][octaveOf(rate)] : nullptr;
	}
	float next() {
		if (!t || at >= static_cast<float>(kAtkSize - 1))
			return 0.f;
		const int i = static_cast<int>(at);
		const float y = t[i] + (at - static_cast<float>(i)) * (t[i + 1] - t[i]);
		at += rate;
		return y;
	}
	int which = 0;
};
/// A LOOP that goes round.
struct Loop {
	const float* t = nullptr;
	float at = 0.f, rate = 0.5f;
	void tune(int k, float hz, float sr) {
		rate = clamp(hz / kRoot * kRom / sr, 0.01f, 12.f);
		t = Rom::get().l[k < 0 ? 0 : (k >= kLoops ? kLoops - 1 : k)][octaveOf(rate)];
	}
	float next() {
		if (!t)
			return 0.f;
		const int i = static_cast<int>(at);
		const float y = t[i] + (at - static_cast<float>(i)) * (t[i + 1] - t[i]);
		at += rate;
		if (at >= static_cast<float>(kLoopSize))
			at -= static_cast<float>(kLoopSize);
		return y;
	}
};

}  // namespace eighty
