#pragma once
// (lot 2512b, effets) NONLIN: a burst of reverb with an end, after the AMS RMX16's
// NONLIN, REVERSE and IMAGE programs. GATED (insert and bus) opens a 224 by what
// comes in; here nothing is opened: every sound carries its own burst, so a roll
// lays bursts over one another and none is ever cut by the next.
//
// The maker's manual (ref/moteurs/rmx16/SOURCES.md): the sound hardly decays for
// a time (DECAY), then dies very rapidly; REVERSE builds up, then stops; IMAGE:
// the same, going from one side to the other, a few ms to 0.6 s; pre-delay to
// 300 ms; a high filter; bandwidth 18 kHz. (est.): the inside is not published;
// here all-passes and 12 to 96 taps a side, their places and signs drawn once.
// Played as an insert (X2512b.hpp) and by Core's buses (core/SharedFx.hpp).
#include "../x2412b/Parts.hpp"

namespace ins27 {
using ins25::Line;
using ins25::Ring;
using ins25::Rng;
using sons4::clamp01;
using sons4::expMap;

struct NonLinSet {
	float time = 0.6f, shape = 0.55f, density = 0.8f, tone = 0.7f, pre = 0.f, image = 0.f, low = 0.3f;
};
constexpr float kNonLinLevel = 0.7f;  // on a bus: PLATE's level (measured: drums, bass, chords)

struct NonLin {
	static constexpr int kMax = 96, kDif = 3;
	static constexpr float kLongest = 1.f, kPre = 0.3f;
	static constexpr float kAp[kDif] = {0.00113f, 0.00237f, 0.00419f};
	struct Taps {
		int n = 0;
		int at[2][kMax] = {};
		float g[2][kMax] = {};
	} set[2];
	Ring ring;
	Line ap[2][kDif];
	float place[2][kMax], sign[2][kMax];  // drawn once
	float sr = 48000.f, dif = 0.f, difTo = 0.f, lp[2][2] = {}, hp[2] = {}, lpC = 1.f, hpC = 0.f, lpTo = 1.f, hpTo = 0.f, fade = 1.f;
	float was[5] = {-1.f, -1.f, -1.f, -1.f, -1.f};
	int now = 0, count = 0;
	NonLin() {
		Rng r;
		for (int c = 0; c < 2; c++)
			for (int i = 0; i < kMax; i++) {
				place[c][i] = r.uni();
				sign[c][i] = r.bi() < 0.f ? -1.f : 1.f;
			}
	}
	static float seconds(float v) { return expMap(v, 0.04f, kLongest); }
	static float tailSeconds(const NonLinSet& s) { return seconds(s.time) + kPre * clamp01(s.pre) + 0.1f; }
	void prepare(float top) {
		ring.prepare(kLongest + kPre + 0.02f, top);
		for (auto& side : ap)
			for (int i = 0; i < kDif; i++)
				side[i].prepare(static_cast<int>(kAp[i] * 1.2f * top) + 4);
	}
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		prepare(sr);
		reset();
	}
	void reset() {
		ring.clear();
		for (auto& side : ap)
			for (Line& l : side)
				l.clear();
		for (int c = 0; c < 2; c++)
			lp[c][0] = lp[c][1] = hp[c] = 0.f;
		for (float& w : was)
			w = -1.f;
		fade = 1.f;
		count = 0;
		dif = -1.f;
	}
	void lay(Taps& t, const NonLinSet& s) {
		const float d = clamp01(s.density), len = seconds(s.time) * sr, pre = kPre * clamp01(s.pre) * sr, b = sons4::bip(s.shape), im = clamp01(s.image);
		t.n = 12 + static_cast<int>(84.f * d + 0.5f);
		for (int c = 0; c < 2; c++) {
			float e = 0.f;
			for (int i = 0; i < t.n; i++) {
				const float u = (static_cast<float>(i) + place[c][i]) / static_cast<float>(t.n);
				// Falling, or rising: 52 dB from one end to the other at most.
				const float k = std::exp(-6.f * std::fabs(b) * (b < 0.f ? 1.f - u : u));
				e += k * k;
				const float a = 1.5707963f * u, pan = c ? std::sin(a) : std::cos(a);
				t.at[c][i] = 1 + static_cast<int>(pre + u * len);
				t.g[c][i] = sign[c][i] * k * (1.f - im + im * 1.4142136f * pan);
			}
			const float n = 1.f / std::sqrt(e);
			for (int i = 0; i < t.n; i++)
				t.g[c][i] *= n;
		}
	}
	float heard(const Taps& t, int c) const {
		const uint32_t w = static_cast<uint32_t>(ring.w), m = ring.mask;
		const float* d = ring.d.data() + c;
		const float* o = ring.d.data() + 1 - c;
		float y = 0.f;
		int i = 0;
		// Three taps in four from their own side, one from the other.
		for (; i + 3 < t.n; i += 4)
			y += t.g[c][i] * d[2u * ((w - static_cast<uint32_t>(t.at[c][i])) & m)] + t.g[c][i + 1] * d[2u * ((w - static_cast<uint32_t>(t.at[c][i + 1])) & m)] +
			     t.g[c][i + 2] * d[2u * ((w - static_cast<uint32_t>(t.at[c][i + 2])) & m)] + t.g[c][i + 3] * o[2u * ((w - static_cast<uint32_t>(t.at[c][i + 3])) & m)];
		for (; i < t.n; i++)
			y += t.g[c][i] * d[2u * ((w - static_cast<uint32_t>(t.at[c][i])) & m)];
		return y;
	}
	/// The burst alone.
	void process(const NonLinSet& s, float l, float r, float& ol, float& orr) {
		if ((count++ & 31) == 0) {
			difTo = 0.68f * clamp01(s.density);
			lpTo = 1.f - std::exp(-6.2831853f * std::min(expMap(s.tone, 900.f, 18000.f), 0.45f * sr) / sr);
			hpTo = 1.f - std::exp(-6.2831853f * expMap(s.low, 20.f, 900.f) / sr);
			const float to[5] = {s.time, s.shape, s.density, s.pre, s.image};
			bool moved = false;
			for (int k = 0; k < 5; k++)
				moved = moved || std::fabs(to[k] - was[k]) > 0.002f;
			if (moved && fade >= 1.f) {
				const bool first = was[0] < 0.f;
				for (int k = 0; k < 5; k++)
					was[k] = to[k];
				now ^= 1;
				lay(set[now], s);
				fade = first ? 1.f : 0.f;
			}
		}
		if (dif < 0.f)
			dif = difTo, lpC = lpTo, hpC = hpTo;
		lpC += (lpTo - lpC) * (100.f / sr);
		hpC += (hpTo - hpC) * (100.f / sr);
		dif += (difTo - dif) * (50.f / sr);
		float x[2] = {l, r};
		for (int c = 0; c < 2; c++)
			for (int i = 0; i < kDif; i++)
				x[c] = ap[c][i].allpass(x[c], kAp[i] * (c ? 1.13f : 1.f) * sr, dif);
		ring.put(x[0], x[1]);
		float y[2] = {heard(set[now], 0), heard(set[now], 1)};
		if (fade < 1.f) {
			const float k = fade * fade * (3.f - 2.f * fade);
			for (int c = 0; c < 2; c++)
				y[c] = k * y[c] + (1.f - k) * heard(set[now ^ 1], c);
			fade = std::min(1.f, fade + 1.f / (0.03f * sr));
		}
		for (int c = 0; c < 2; c++) {
			lp[c][0] += lpC * (y[c] - lp[c][0]);
			lp[c][1] += lpC * (lp[c][0] - lp[c][1]);
			hp[c] += hpC * (lp[c][1] - hp[c]);
			y[c] = lp[c][1] - hp[c];
		}
		ol = y[0];
		orr = y[1];
	}
};

}  // namespace ins27
