#pragma once
// (lot 6, effets) LASTBAR: an echo that says nothing while the machine plays and goes on with
// its last bar when it falls silent, in time, then gives way at the first note played again.
// Mute a machine, change its pattern, its scene: what it played stays there meanwhile.
// SYNCDLY answers all the time, WEARLOOP lays a loop over what plays until it is let go;
// this one listens (tests/moteurs/x2612_voisins.cpp). WAIT: how long a silence calls it;
// MISSED: at once, when the bar before had a note where nothing comes now. Stop silences it, but for HOLD.
//
// A place among Sylve's effects, not a replica (ref/moteurs/lastbar/SOURCES.md: no source).
#include "Common.hpp"

namespace ins29 {
constexpr int kBarLens = 5, kBarWaits = 5;
constexpr const char* kLabelsBarLen[kBarLens] = {"1/4", "1/2", "1 BAR", "2 BARS", "4 BARS"};
constexpr const char* kLabelsBarWait[kBarWaits] = {"MISSED", "1/8", "1/4", "1/2", "1 BAR"};
constexpr const char* kLabelsBarHold[2] = {"AUTO", "HOLD"};

struct LastBarFx {
	Ring m;
	Knobs<7> k;
	Presence who, then;
	float sr = 48000.f, gain = 0.f, write = 1.f, lp[2] = {}, hp[2] = {};
	int64_t from = 0, to = 0, len = 0, begun = 0;  // the silence that is skipped, the loop's length
	int still = 0;
	bool loop = false, held = false;
	float toneOf = -1.f, kl = 1.f, kh = 0.f;  // the last TONE worked out
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		m.prepare(20.8f, sr);  // four bars twice over, down to 90 BPM
		toneOf = -1.f;
		reset();
	}
	sons4::Fed fed;
	void reset() {
		m.w = 0;  // (at() reads nothing from before it: no need to clear 8 MB at a Stop)
		fed.reset();
		k.reset();
		who.reset();
		then.reset();
		gain = 0.f;
		write = 1.f;
		lp[0] = lp[1] = hp[0] = hp[1] = 0.f;
		from = to = len = begun = 0;
		still = 1 << 30;
		loop = held = false;
	}
	float at(int64_t i, int e) const { return i < 0 ? 0.f : m.d[2u * (static_cast<uint32_t>(i) & m.mask) + static_cast<size_t>(e)]; }
	/// The loop as it stands: a length ago; the silence that called it is stepped over, a
	/// whole number of lengths back, 8 ms from one end to the other.
	void read(float* o) const {
		const int64_t p = m.w - len;
		const bool skip = p >= from && p < to;
		const int64_t turns = skip ? (p - from) / len : 0;
		const float x = skip ? std::min(1.f, static_cast<float>(p - from - turns * len) / (0.008f * sr)) : 0.f;
		for (int e = 0; e < 2; e++) {
			o[e] = at(p - turns * len, e);
			if (skip)
				o[e] += x * (at(p - (turns + 1) * len, e) - o[e]);
		}
	}
	/// q: LENGTH, WAIT, KEEP, YIELD, TONE, LEVEL, HOLD.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		constexpr float lens[kBarLens] = {1.f, 2.f, 4.f, 8.f, 16.f}, waits[kBarWaits] = {0.f, 0.5f, 1.f, 2.f, 4.f};
		const float beat = 60.f / clampf(c.bpm, 20.f, 400.f) * sr;
		const bool plays = who.run(l, r, sr);
		still = plays ? 0 : std::min(still + 1, 1 << 30);
		int64_t n = static_cast<int64_t>(lens[pos(q[0], kBarLens)] * beat + 0.5f);
		const int w = pos(q[1], kBarWaits);
		// A length that does not fit in the memory (a slow tempo) is halved, down to a sixteenth.
		const int64_t room = static_cast<int64_t>(m.size()) - 64;
		while (2 * n + static_cast<int64_t>(waits[w] * beat) > room && 4 * n > static_cast<int64_t>(beat))
			n /= 2;
		const bool hold = fed.ok(l, r, static_cast<int>(n), sr) && q[6] > 0.5f;
		const bool was = then.run(at(m.w - n, 0), at(m.w - n, 1), sr);
		const int wait = w > 0 ? static_cast<int>(waits[w] * beat) : static_cast<int>(0.04f * sr);
		// (Stop is Stop: the transport halted, only HOLD goes on.)
		const bool speak = hold || (c.running && still < (1 << 30) && (loop ? still > 0 : still >= wait && (w > 0 || was)));
		if (speak && (!loop || (hold && !held))) {
			const int64_t gap = hold ? 0 : std::min<int64_t>(still, std::max<int64_t>(0, room - 2 * n));
			if (m.w - gap > n / 4) {  // something was played to say again
				len = n;
				to = m.w;
				from = m.w - gap;
				begun = m.w;
				loop = true;
			}
		}
		if (!speak)
			loop = false;
		held = hold && loop;
		// Down at the first note, or under it, over a length (YIELD at 0).
		gain = loop ? std::min(1.f, gain + 1.f / (0.006f * sr)) : std::max(0.f, gain - 1.f / (0.018f * sr + (1.f - k[3]) * static_cast<float>(len)));
		float o[2] = {};
		if (len > 0 && (loop || gain > 0.f))
			read(o);
		// What stays from one turn to the next, lighter on one side, darker on the other.
		const float t = 2.f * k[4] - 1.f, keep = held || k[2] > 0.995f ? 1.f : std::min(0.95f, k[2]);
		if (k[4] != toneOf) {
			toneOf = k[4];
			kl = poleOf(expMap(1.f - std::max(0.f, -t), 700.f, 20000.f), sr);
			kh = poleOf(expMap(std::max(0.f, t), 12.f, 900.f), sr);
		}
		float back[2];
		for (int e = 0; e < 2; e++) {
			lp[e] += kl * (o[e] - lp[e]);
			hp[e] += kh * (o[e] - hp[e]);
			const float d = held || std::fabs(t) < 0.03f ? o[e] : t < 0.f ? lp[e] : o[e] - hp[e];
			back[e] = keep * d * (loop ? 1.f : gain);
		}
		// Held, what is played over it is heard and not kept; the first 10 ms join the two ends.
		const float x = held ? 1.f - std::min(1.f, static_cast<float>(m.w - begun) / (0.01f * sr)) : 1.f;
		write += ((held ? 0.f : 1.f) - write) * std::min(1.f, 1.f / (0.004f * sr));
		const float in = held ? x : std::max(x * (1.f - write), write), join = held ? 1.f - x : 1.f;
		m.put(in * l + join * back[0], in * r + join * back[1]);
		const float g = gain * 1.25f * k[5];
		l += g * o[0];
		r += g * o[1];
		if (mono)
			r = l = 0.5f * (l + r);
	}
};
}  // namespace ins29
