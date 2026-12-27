#pragma once
// (lot 6, effets) TENSION: one knob. In the middle, nothing. To the right all of it climbs
// and never gets there (copies an octave apart, each comes in from under as another leaves by
// the top), the lows go, the room opens; to the left it sinks the same way into the dark.
// ORAGE has a TENSION for the whole mix, that only climbs (a high-pass, a drive, REVERB);
// BRUME a SHEPARD that makes its own sound. This one bends what a machine plays, both ways.
//
// The endless scale is Shepard's (1964) and Risset's glide (ref/moteurs/tension/SOURCES.md).
// (est.): three copies, their bell, the filters and the room that go with the knob.
#include "Common.hpp"

namespace ins29 {
constexpr int kTensionRates = 6;
constexpr const char* kLabelsTensionRate[kTensionRates] = {"1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS"};

struct TensionFx {
	Ring m;
	Knobs<5> k;
	Shift voice[3];
	Svf hp[2], lp[2];
	ins25::SmallVerb verb;
	float sr = 48000.f, ph = 0.5f, dir = 0.f;
	int count = 0, quiet = 1 << 30;  // samples of nothing out of the room
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		m.prepare(0.3f, sr);
		verb.setSampleRate(sr);
		reset();
	}
	void reset() {
		m.clear();
		k.reset();
		verb.reset();
		for (Shift& v : voice)
			v.reset();
		for (int e = 0; e < 2; e++) {
			hp[e].reset();
			lp[e].reset();
		}
		ph = 0.5f;
		dir = 0.f;
		count = 0;
		quiet = 1 << 30;
	}
	/// q: TENSION, RATE, THIN, ROOM, KEEP.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		m.put(l, r);
		constexpr float beats[kTensionRates] = {2.f, 4.f, 8.f, 16.f, 32.f, 64.f};
		float x = 2.f * k[0] - 1.f;
		x = std::fabs(x) < 0.012f ? 0.f : x;
		const float amt = std::fabs(x), wet = smooth01(amt * 3.f), slow = 1.f / (0.05f * sr);
		dir += ((x > 0.f ? 1.f : x < 0.f ? -1.f : 0.f) - dir) * std::min(1.f, slow);
		if (amt == 0.f && std::fabs(dir) < 1e-4f) {
			dir = 0.f;
			const int still = static_cast<int>(0.3f * sr);
			if (quiet < still) {  // the room dies away, then stops
				const float zero = 0.f;
				float a, b;
				verb.process(zero, zero, 0.8f, 0.6f, a, b);
				l += k[3] * a;
				r += k[3] * b;
				quiet = std::fabs(a) < 1e-9f && std::fabs(b) < 1e-9f ? quiet + 1 : 0;
				if (quiet >= still)
					verb.reset();
			}
			if (mono)
				r = l = 0.5f * (l + r);
			return;
		}
		quiet = 0;
		if ((count++ & 15) == 0) {
			const float thin = k[2], up = std::max(0.f, x), down = std::max(0.f, -x);
			for (int e = 0; e < 2; e++) {
				hp[e].set(18.f * std::exp2(6.2f * up * thin), 0.707f + 0.7f * up * thin, sr);
				lp[e].set(20000.f * std::exp2(-6.2f * down * thin), 0.707f + 0.5f * down * thin, sr);
			}
		}
		const float span = beats[pos(q[1], kTensionRates)] * 60.f / clampf(c.bpm, 20.f, 400.f) * sr;
		ph += dir / span;
		if (const float turn = std::floor(ph); turn != 0.f) {  // each copy goes on under the next name: its heads with it
			ph -= turn;
			if (turn > 0.f) {
				voice[2] = voice[1];
				voice[1] = voice[0];
				voice[0].reset();
			}
			else {
				voice[0] = voice[1];
				voice[1] = voice[2];
				voice[2].reset();
			}
		}
		// Three copies an octave apart, quiet at both ends of their three octaves.
		float o[2] = {};
		float ratio = std::exp2(ph - 1.5f);
		for (int i = 0; i < 3; i++, ratio *= 2.f) {
			const float u = (static_cast<float>(i) + ph) / 3.f, s = std::sin(sons4::kPi * u), w = s * s;
			float a, b;
			voice[i].read(m, 0.0, ratio, sr, a, b, 0.06f);
			o[0] += w * a;
			o[1] += w * b;
		}
		// (the three bells add up to 1.5; their sounds, not in step, to about their root mean square)
		const float sum = 0.94f, stay = 1.f - wet * (1.f - 0.9f * k[4]);
		float y[2] = {stay * l + wet * sum * o[0], stay * r + wet * sum * o[1]};
		for (int e = 0; e < 2; e++) {
			hp[e].run(y[e]);
			lp[e].run(hp[e].hp + (1.f - clamp01(8.f * amt)) * (y[e] - hp[e].hp));
			const float t = clamp01(8.f * amt);
			y[e] += t * (lp[e].lp - y[e]);
		}
		float a, b;
		const float send = 0.75f * k[3] * wet * amt;
		verb.process(send * y[0], send * y[1], 0.8f, x > 0.f ? 0.8f : 0.4f, a, b);
		// As the lows or the highs go, what is left is brought up: the level is the machine's.
		const float up = 1.f + 0.5f * amt * k[2];
		l = up * y[0] + k[3] * a;
		r = up * y[1] + k[3] * b;
		if (mono)
			r = l = 0.5f * (l + r);
	}
};
}  // namespace ins29
