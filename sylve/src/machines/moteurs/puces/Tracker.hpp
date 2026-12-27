#pragma once
// (2026-12-25, moteurs 5) TRACKER: a voice of the Amiga's Paula played by a tracker. A short
// sample of 8 bits is read at a speed that IS the note, each value held until the next (no
// interpolation: the images above the note's own rate stay), the volume in 64 steps, then the
// machine's analogue filters.
//   SAMPLE  twelve, made here by program at 8 bits: chords sampled whole, as the records did
//   RATE    how finely it was sampled: 128, 64, 32 or 16 values a cycle
//   START   where the note enters it (9xx) and where the loop lies: MOTION and ENV>TONE move it
//   LOOP    how many cycles go round (OFF: played once)
//   ARP     0xy: three notes, one a tick
//   RETRIG  E9x: the sample again every so many ticks
//   FILTER  RAW, A500 (one pole at 4.9 kHz), LED (two more at 3.3 kHz), GAUSS (the four-point
//           curve of the Super Nintendo's S-DSP instead of the held values)
// A tick is the trackers': 50 a second at 125 BPM, so 2.5 / BPM seconds.
// Sources: ref/moteurs/tracker/SOURCES.md. (est.): every sample, RATE's four, GAUSS as a
// cubic B-spline.
#include "Common.hpp"

namespace puces {

struct Tracker {
	enum { SAMPLE, RATE, START, LOOP, ARP, RETRIG, FILTER };
	enum { S_SAW, S_STRINGS, S_CHOIR, S_BASS, S_ORGAN, S_BELL, S_MINOR, S_MAJOR, S_STAB, S_BRASS, S_PULSE, S_HIT, S_COUNT };
	static constexpr const char* kSamples = "SAW|STRINGS|CHOIR|BASS|ORGAN|BELL|MINOR|MAJOR|STAB|BRASS|PULSE|HIT";
	static constexpr const char* kRates = "128|64|32|16";
	static constexpr const char* kLoops = "OFF|64|16|8|4|2|1";
	static constexpr const char* kArps = "OFF|OCT|5TH|MIN|MAJ|SUS|MIN7";
	static constexpr const char* kRetrigs = "OFF|1|2|3|4|6|8";
	static constexpr const char* kFilters = "RAW|A500|LED|GAUSS";
	static constexpr int kCycle = 128, kCycles = 128, kSize = kCycle * kCycles;  // a cycle, and how many: the second half goes round
	struct Bank {
		int8_t v[S_COUNT][kSize];
		Bank() {
			static float x[kSize], wave[kSize / 2];
			for (int i = 0; i < kSize / 2; i++)
				wave[i] = static_cast<float>(std::sin(6.283185307179586 * i / (kSize / 2)));
			Noise n;
			for (int s = 0; s < S_COUNT; s++) {
				for (float& y : x)
					y = 0.f;
				// a partial of `k` 64ths of the note: every one closes on 64 cycles
				auto add = [&](int k, float amp, float tau, float rise) {
					if (k <= 0 || k > 60 * 64)
						return;
					const int ph = static_cast<int>((n.next() + 1.f) * 4000.f) * (s == S_SAW || s == S_PULSE || s == S_BASS ? 0 : 1);
					for (int i = 0; i < kSize; i++) {
						const float t = static_cast<float>(i) / kCycle;  // cycles
						float g = tau > 0.f ? std::exp(-t / tau) : 1.f;
						if (rise > 0.f && t < rise)
							g *= t / rise;
						x[i] += amp * g * wave[(static_cast<int64_t>(k) * i + ph) & (kSize / 2 - 1)];
					}
				};
				auto formant = [](float hz, float at, float w) {
					const float d = std::log2(hz / at) / w;
					return std::exp(-d * d);
				};
				switch (s) {
					case S_SAW:
						for (int h = 1; h < 48; h++)
							add(64 * h, 0.6f / static_cast<float>(h), 0.f, 0.f);
						break;
					case S_STRINGS:
						for (int h = 1; h < 30; h++)
							for (int d : {-1, 0, 1})
								if (h > 1 || d == 0)  // the note itself in tune: a 64th of it is 27 cents
									add(64 * h + d * (h < 4 ? 1 : (h < 9 ? 2 : 3)), 0.35f / static_cast<float>(h), 0.f, 5.f);
						break;
					case S_CHOIR:
						for (int h = 1; h < 40; h++) {
							const float hz = 130.8f * static_cast<float>(h), a = formant(hz, 620.f, 0.35f) + 0.7f * formant(hz, 1150.f, 0.25f) + 0.35f * formant(hz, 2700.f, 0.2f);
							for (int d : {-1, 1})
								add(64 * h + (h > 1 ? d : 0), 0.5f * a + (h == 1 ? 0.25f : 0.f), 0.f, 4.f);
						}
						break;
					case S_BASS:
						for (int h = 1; h < 24; h++) {
							add(64 * h, 0.7f / static_cast<float>(h), h < 3 ? 0.f : 60.f / static_cast<float>(h), 0.f);
							add(64 * h, 0.18f / static_cast<float>(h * h), 0.f, 0.f);
						}
						break;
					case S_ORGAN:
						for (int h : {1, 2, 3, 4, 6, 8})
							add(64 * h, h == 1 ? 0.6f : 0.4f, 0.f, 0.f);
						add(64 * 12, 0.5f, 1.5f, 0.f);
						break;
					case S_BELL:
						add(64, 0.7f, 90.f, 0.f), add(129, 0.35f, 60.f, 0.f), add(177, 0.5f, 45.f, 0.f), add(346, 0.45f, 25.f, 0.f), add(572, 0.3f, 14.f, 0.f), add(841, 0.2f, 8.f, 0.f);
						break;
					case S_MINOR: case S_MAJOR: case S_STAB: {
						static constexpr int kChord[3][4] = {{64, 76, 96, 128}, {64, 81, 96, 128}, {64, 76, 96, 114}};
						for (int c : kChord[s - S_MINOR])
							for (int h = 1; h < 22; h++)
								add(c * h + (h > 2 ? h & 1 : 0), 0.3f / static_cast<float>(h), s == S_STAB ? 26.f / std::sqrt(static_cast<float>(h)) : 0.f, s == S_STAB ? 0.f : 1.5f);
						break;
					}
					case S_BRASS:
						for (int h = 1; h < 34; h++)
							for (int d : {0, 1})
								add(64 * h + (h < 2 ? 0 : (h & 1 ? d : -d)), 0.45f / std::pow(static_cast<float>(h), 0.8f), 0.f, 1.f + 0.5f * static_cast<float>(h));
						break;
					case S_PULSE:
						for (int h = 1; h < 48; h++)
							add(64 * h, 0.8f * std::sin(3.14159265f * 0.18f * static_cast<float>(h)) / static_cast<float>(h), 0.f, 0.f);
						break;
					default: {  // HIT: an orchestra's: the octaves, and a noise that dies
						for (int c : {32, 64, 96, 128})
							for (int h = 1; h < 20; h++)
								add(c * h + (h > 3 ? h % 3 : 0), 0.28f / static_cast<float>(h), 30.f / std::sqrt(static_cast<float>(h)), 0.f);
						float lp = 0.f;
						for (int i = 0; i < kSize; i++) {
							lp += 0.3f * (n.next() - lp);
							x[i] += 1.6f * lp * std::exp(-static_cast<float>(i) / (6.f * kCycle));
						}
						break;
					}
				}
				float top = 1e-6f;
				for (float y : x)
					top = std::fmax(top, std::fabs(y));
				for (int i = 0; i < kSize; i++)
					v[s][i] = static_cast<int8_t>(std::lround(clamp(127.f * x[i] / top, -127.f, 127.f)));
			}
		}
		static const Bank& get() {
			static const Bank b;
			return b;
		}
	};
	/// The level of each sample, evened (tests/moteurs/digital.cpp).
	static float even(int s) {
		static constexpr float k[S_COUNT] = {1.1f, 1.5f, 1.5f, 1.2f, 0.9f, 1.3f, 1.4f, 1.4f, 1.6f, 1.2f, 0.9f, 1.6f};
		return k[s];
	}
	const Bank* bank = &Bank::get();
	const int8_t* t = nullptr;
	Edge e;
	Dc dc;
	double at = 0.0;                       // values of the table
	float rate = 0.1f, cur = 0.f, vol = 1.f, arpT = 0.f, arpInc = 0.f, base = 0.1f, gain = 1.f, cut = 0.f;
	float g1 = 0.3f, a1 = 0.3f, s0 = 0.f, s1 = 0.f, s2 = 0.f, scan = 0.f;
	float srOf = -1.f;  // the rate its filters were worked out for
	int stepBy = 1, loopLen = 0, loopAt = kSize / 2, arp = 0, arpN = 0, retrig = 0, ticks = 0, filter = 0, sample = -1;
	bool fresh = true;

	void reset() {
		e.reset();
		dc.reset();
		cur = s0 = s1 = s2 = 0.f;
		arpT = 0.f;
		arpN = ticks = 0;
		fresh = true;
	}
	void enter() { at = kCycle * static_cast<int>(0.45f * scan * kCycles); }
	void slow(const In& a) {
		static constexpr int kLen[7] = {0, 64, 16, 8, 4, 2, 1};
		static constexpr int kRe[7] = {0, 1, 2, 3, 4, 6, 8};
		sample = pos(a.q[SAMPLE], S_COUNT - 1);
		t = bank->v[sample];
		gain = even(sample);
		scan = clamp01(a.q[START]);
		// the values a cycle, less when the note would ask Paula for more than 32 000 a second
		stepBy = 1 << pos(a.q[RATE], 3);
		while (stepBy < 64 && a.hz * kCycle / static_cast<float>(stepBy) > 32000.f)
			stepBy <<= 1;
		base = a.hz * kCycle / static_cast<float>(stepBy) / a.sr;
		loopLen = kLen[pos(a.q[LOOP], 6)] * kCycle;
		if (loopLen) {  // it lies in the half that goes round, on whole cycles
			const float where = clamp01(scan + 0.5f * a.tone);
			loopAt = kSize / 2 + kCycle * static_cast<int>(where * static_cast<float>((kSize / 2 - loopLen) / kCycle) + 0.5f);
		}
		arp = pos(a.q[ARP], 6);
		retrig = kRe[pos(a.q[RETRIG], 6)];
		arpInc = clamp(a.bpm, 30.f, 300.f) * 0.4f / a.sr;
		filter = pos(a.q[FILTER], 3);
		if (a.sr != srOf) {
			srOf = a.sr;
			a1 = 1.f - std::exp(-6.2831853f * 4900.f / a.sr);
			g1 = racine::basse::warp(3275.f, a.sr);
		}
		tuneNow();
		if (fresh) {
			fresh = false;
			enter();
			cur = value();
			e.prev = 0.f;
		}
		dc.setSampleRate(a.sr);
	}
	void tuneNow() {
		static constexpr float kStep[7][3] = {{0, 0, 0}, {0, 12, 0}, {0, 7, 12}, {0, 3, 7}, {0, 4, 7}, {0, 5, 7}, {3, 7, 10}};
		const float s = kStep[arp][arpN];
		rate = s == 0.f ? base : base * exp2(s / 12.f);
	}
	int index(int64_t i) const {
		if (i < 0)
			return -1;
		if (loopLen && i >= loopAt + loopLen)
			i = loopAt + (i - loopAt) % loopLen;
		return i < kSize ? static_cast<int>(i) : -1;
	}
	float value() const {
		const int i = index(static_cast<int64_t>(at));
		return i < 0 ? 0.f : static_cast<float>(t[i]) * (1.f / 127.f);
	}
	/// Four values round the place, by the curve of a B-spline: soft at the top.
	float gauss(float f) const {
		const int64_t i = static_cast<int64_t>(at);
		float y[4];
		for (int k = 0; k < 4; k++) {
			const int j = index(i + static_cast<int64_t>(k - 1) * stepBy);
			y[k] = j < 0 ? 0.f : static_cast<float>(t[j]) * (1.f / 127.f);
		}
		const float g = 1.f - f, f2 = f * f, f3 = f2 * f;
		return (g * g * g * y[0] + (3.f * f3 - 6.f * f2 + 4.f) * y[1] + (-3.f * f3 + 3.f * f2 + 3.f * f + 1.f) * y[2] + f3 * y[3]) * (1.f / 6.f);
	}
	void onTick() {
		if (retrig && ++ticks >= retrig) {
			ticks = 0;
			enter();
		}
		if (arp) {
			arpN = arpN >= (arp == 1 ? 1 : 2) ? 0 : arpN + 1;
			tuneNow();
		}
	}
	float next(float a) {
		arpT += arpInc;
		if (arpT >= 1.f) {
			arpT -= 1.f;
			onTick();
		}
		cut += rate;
		while (cut >= 1.f) {
			cut -= 1.f;
			at += stepBy;
			if (loopLen && at >= loopAt + loopLen)
				at = loopAt + std::fmod(at - loopAt, static_cast<double>(loopLen));
			else if (at > kSize + 8)
				at = kSize + 8;
			const float y = value();
			e.step(y - cur, rate > 0.f ? cut / rate : 0.f);
			cur = y;
		}
		float y = e.out(cur);
		if (filter == 3)
			y = 1.15f * gauss(cut);
		else if (filter > 0) {
			s0 += a1 * (y - s0);
			y = s0;
			if (filter == 2) {  // two poles, Butterworth
				constexpr float k = 1.41421356f;
				const float hp = (y - (k + g1) * s1 - s2) / (1.f + g1 * (k + g1)), bp = g1 * hp + s1, lp = g1 * bp + s2;
				s1 = g1 * hp + bp;
				s2 = g1 * bp + lp;
				y = lp;
			}
		}
		vol += 0.05f * (stepped(a, 64.f) - vol);
		return gain * vol * dc.process(y);
	}
};
/// A new note while the voice still rings (Corps.hpp has the others): the sample from its place when it ends
/// (LOOP off, or it dies), the ones that go round go on.
inline void touch(Tracker& e) {
	if (e.loopLen && e.sample != Tracker::S_BASS && e.sample != Tracker::S_BELL && e.sample != Tracker::S_STAB && e.sample != Tracker::S_HIT)
		return;
	e.enter();
	e.arpN = e.ticks = 0;
}

}  // namespace puces
