#pragma once
// (lot 2512c, effets) TIMEBEND: the last bar as a record under a hand that never misses:
// half speed, a brake, a rewind, a scratch, a staircase, always back on the beat. VINYL
// stops when told, GLITCH and REPEAT cut slices: here a curve of the place read, drawn
// over a length of the tempo.
//
// A place among Sylve's effects, not a replica. Image-Line's manual of Gross Beat
// (ref/moteurs/timebend/SOURCES.md): a buffer of the last bars, an envelope that says
// where in it one reads. (est.): the nine curves, all drawn here.
#include "Common.hpp"

namespace ins28 {
constexpr int kBends = 9;
constexpr const char* kLabelsBend[kBends] = {"HALF", "QUARTER", "BRAKE", "LAUNCH", "REWIND", "SCRATCH", "STAIRS", "ROLL", "WOBBLE"};
constexpr int kBendLens = 5, kBendEvery = 5;
constexpr const char* kLabelsBendLen[kBendLens] = {"1/4", "1/2", "1 BAR", "2 BARS", "4 BARS"};
constexpr const char* kLabelsBendEvery[kBendEvery] = {"ALWAYS", "1 IN 2", "1 IN 4", "1 IN 8", "LAST HALF"};

struct TimeBendFx {
	ins25::Ring m;
	float sr = 48000.f, fade = 0.f, gain = 1.f, slow = 1.f, slowTo = 1.f, deep = 0.f, last[2] = {}, pop[2] = {};
	double off = 0.0, ghost = 0.0;  // seconds behind
	int seg = -1;
	int64_t lap = -1;
	bool on = false, start = true;
	Knobs<6> k;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		m.prepare(10.f, sr);
		reset();
	}
	void reset() {
		m.clear();
		fade = 0.f;
		gain = slow = slowTo = 1.f;
		last[0] = last[1] = pop[0] = pop[1] = 0.f;
		off = ghost = 0.0;
		seg = -1;
		lap = -1;
		on = false;
		start = true;
		k.reset();
	}
	/// How far behind one reads at `x` (0..1) of the length, in lengths; `s` the piece of the
	/// curve (another piece = a jump), `g` the level.
	static float curve(int kind, float x, float d, int& s, float& g) {
		s = 0;
		g = 1.f;
		auto part = [&](int n) { s = std::min(n - 1, static_cast<int>(x * static_cast<float>(n))); };
		switch (kind) {
			case 0: return 0.5f * d * x;
			case 1: return 0.75f * d * x;
			case 2: {  // the last half: slower, to nothing
				const float u = 2.f * x - 1.f;
				if (u <= 0.f)
					return 0.f;
				g = u > 0.92f ? (1.f - u) / 0.08f : 1.f;
				return 0.5f * d * 0.5f * u * u;
			}
			case 3: {  // from a stop, faster than the music until it has caught it
				const float u = x < 0.75f ? 1.f - x / 0.75f : 0.f;
				return 0.375f * d * u * u;
			}
			case 4: {  // the last quarter backwards
				const float u = x - 0.75f;
				if (u <= 0.f)
					return 0.f;
				return u * (1.f + d);
			}
			case 5: {  // the hand: there and back, faster and faster
				const float u = 1.f - std::cos(6.2831853f * (x + x * x) * 1.5f);
				return 0.09f * d * u;
			}
			case 6: {  // eight steps; the later ones play an earlier one again
				constexpr float back[8] = {0.f, 1.f, 2.f, 1.f, 0.f, 3.f, 1.f, 5.f};
				part(8);
				return d < 0.02f ? 0.f : 0.125f * back[s] * (d < 0.5f && (s & 1) == 0 ? 0.f : 1.f);
			}
			case 7: {  // repeats, shorter and shorter; DEPTH: from the last quarter, half, three quarters on
				const float b = d < 0.34f ? 0.75f : d < 0.67f ? 0.5f : 0.25f;
				if (x < b || d < 0.02f)
					return 0.f;
				const float at = x < 0.75f ? b : x < 0.875f ? 0.75f : 0.875f, len = (x < 0.75f ? 0.125f : x < 0.875f ? 0.0625f : 0.03125f);
				const int i = static_cast<int>((x - at) / len);
				s = 1 + i + (x < 0.75f ? 0 : x < 0.875f ? 10 : 20);
				return (x - b) - (x - at - static_cast<float>(i) * len);
			}
			default: return 0.01f * d * (1.f - std::cos(6.2831853f * 8.f * x));
		}
	}
	/// q: CURVE, LENGTH, DEPTH, EVERY, CHANCE, SMOOTH.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		constexpr float lens[kBendLens] = {1.f, 2.f, 4.f, 8.f, 16.f};
		const int kind = pos(q[0], kBends), every = pos(q[3], kBendEvery);
		const float beat = 60.f / clampf(c.bpm, 20.f, 400.f);
		const double len = lens[pos(q[1], kBendLens)], a = c.beats / len;
		const int64_t now = static_cast<int64_t>(std::floor(a));
		const float x = static_cast<float>(a - std::floor(a));
		if (now != lap) {
			lap = now;
			// The same lap of the music draws the same way.
			uint32_t h = static_cast<uint32_t>(now) * 2654435761u + 0x9E3779B9u;
			h ^= h >> 16;
			h *= 2246822519u;
			h ^= h >> 13;
			const int64_t i = now & 7;
			on = every == 0 || (every == 1 && (i & 1) == 1) || (every == 2 && (i & 3) == 3) || (every == 3 && i == 7) || (every == 4 && i >= 4);
			on = on && static_cast<float>(h >> 8) / 16777216.f < q[4] + 0.0001f;
		}
		// Another DEPTH is another place: taken in one step, between two fades.
		const bool other = std::fabs(q[2] - deep) > 0.004f && fade <= 0.f;
		if (start || other)
			deep = clamp01(q[2]);
		int s = 0;
		float g = 1.f, d = 0.f;
		if (on)
			d = curve(kind, x, deep, s, g);
		const int piece = !on ? -1 : (static_cast<int>(now & 1) << 8) + (kind << 9) + s;
		m.put(l, r);
		double want = static_cast<double>(d) * len * beat;
		want = want < 0.0 ? 0.0 : std::min(want, 9.8);
		// A fade is shorter than the shortest piece (1/32 of the length).
		const float xf = std::min(0.002f + 0.05f * k[5] * k[5], 0.0125f * static_cast<float>(len) * beat);
		bool cut = false;
		if (piece != seg || other || std::fabs(want - off) * sr > 40.0) {
			if (!start && std::fabs(want - off) > 1e-4) {
				cut = fade > 0.f;
				ghost = off;
				fade = 1.f;
			}
			seg = piece;
		}
		// (mot5 son) A needle hears the speed, not the place: held still, the groove gave 1.1 V of direct current.
		if (!start && std::fabs(want - off) * sr <= 40.0)
			slowTo = std::min(1.f, static_cast<float>(std::fabs(1.0 - (want - off) * sr)) / 0.22f);
		start = false;
		off = want;
		const double at = static_cast<double>(m.w) - 3.0;
		float o[2] = {m.cubic(at - off * sr, 0), m.cubic(at - off * sr, 1)};
		if (fade > 0.f) {
			const float f = fade * fade * (3.f - 2.f * fade);
			for (int e = 0; e < 2; e++)
				o[e] += f * (m.cubic(at - ghost * sr, e) - o[e]);
			fade -= 1.f / (xf * sr);
			if (fade < 0.f)
				fade = 0.f;
		}
		// Two jumps at once (another CURVE in the middle of a fade): the step that is left goes in 2 ms.
		for (int e = 0; e < 2; e++) {
			if (cut)
				pop[e] = last[e] - o[e];
			o[e] += pop[e];
			pop[e] *= 1.f - std::min(1.f, 500.f / sr);
			if (std::fabs(pop[e]) < 1e-9f)
				pop[e] = 0.f;
			last[e] = o[e];
		}
		gain += (g - gain) * std::min(1.f, 500.f / sr);
		slow += (slowTo - slow) * std::min(1.f, 1500.f / sr);
		l = gain * slow * o[0];
		r = gain * slow * o[1];
		if (mono)
			r = l = 0.5f * (l + r);
	}
};
}  // namespace ins28
