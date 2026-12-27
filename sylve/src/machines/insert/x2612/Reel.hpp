#pragma once
// (lot 6, effets) REEL: the hand on the reel. One knob from backwards through a stop to twice
// the speed, with the weight of a reel behind it, and always back in time on the beat asked.
// TIMEBEND draws nine curves, VINYL stops when told, REVERSE turns a length round: none has
// the knob itself under the fingers (tests/moteurs/x2612_voisins.cpp).
//
// After the Tensor of Red Panda; its manual (ref/moteurs/reel/SOURCES.md): SPEED "smoothly
// changes the playback speed, from forward to reverse. In the middle, the sound is stopped";
// it "will fall behind when slowing down", "tries to find good points to jump back"; Drift:
// no jump, "if playback falls too far behind, it will stop"; time stretching without the
// pitch; RAND: stutters, then repeats, then a shuffle. (est.): the jumps on the tempo's grid
// (the pedal finds its own), the way to +200 %, the weight, the odds of WANDER.
#include "Common.hpp"

namespace ins29 {
constexpr int kReelSnaps = 6;
constexpr const char* kLabelsReelSnap[kReelSnaps] = {"1/8", "1/4", "1/2", "1 BAR", "2 BARS", "DRIFT"};
constexpr const char* kLabelsReelNote[2] = {"BENDS", "KEPT"};

struct ReelFx {
	Ring m;
	Knobs<5> k;
	float sr = 48000.f, speed = 1.f, other = 1.f, fade = 0.f, needle = 1.f, xf = 200.f, stay = 0.f, grain = 0.f, born = 0.f;
	double at[2] = {};  // the two grains of NOTE KEPT: how far behind each was laid
	double off = 0.0, ghost = 0.0, ghostBy = 0.0;  // frames behind; what the fade leaves, and how it moves
	int64_t cell = 0;
	bool start = true, odd = false;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		m.prepare(5.4f, sr);
		reset();
	}
	void reset() {
		m.clear();
		k.reset();
		speed = other = needle = 1.f;
		fade = stay = grain = born = 0.f;
		at[0] = at[1] = 0.0;
		off = ghost = ghostBy = 0.0;
		cell = 0;
		start = true;
		odd = false;
	}
	static constexpr int latency() { return 2; }  // read at w - 3, the newest is at w - 1
	/// -2 .. +2: backwards, stopped in the middle, as it is at three quarters; the last hairs of each rest.
	static float speedOf(float x) {
		const float s = 4.f * clamp01(x) - 2.f;
		for (float n : {-1.f, 0.f, 1.f})
			if (std::fabs(s - n) < 0.03f)
				return n;
		return s;
	}
	/// q: SPEED, SNAP, WEIGHT, WANDER, SMOOTH, NOTE.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		// The tape begins softly: a reel that comes back over its very start does not step.
		born = std::min(1.f, born + 1.f / (0.01f * sr));
		m.put(born * l, born * r);
		constexpr double lens[kReelSnaps] = {0.5, 1.0, 2.0, 4.0, 8.0, 1.0};
		const int snap = pos(q[1], kReelSnaps);
		const bool drift = snap == kReelSnaps - 1;
		const double frames = 60.0 / clampf(c.bpm, 20.f, 400.f) * sr, len = lens[snap] * frames, most = static_cast<double>(m.size()) - 0.3 * sr;
		const int64_t now = static_cast<int64_t>(std::floor(c.beats / lens[snap]));
		const float hand = speedOf(q[0]);
		if (now != cell || start) {
			// WANDER: now and then a length goes at a speed of its own. The same lap, the same odds.
			uint32_t h = static_cast<uint32_t>(now) * 2654435761u + 0x7F4A7C15u;
			h ^= h >> 15;
			h *= 2246822519u;
			h ^= h >> 13;
			constexpr float other8[8] = {-1.f, 0.5f, 2.f, -1.f, 0.5f, 0.f, -0.5f, 1.5f};
			odd = static_cast<float>(h & 0xFFFFu) * (1.f / 65536.f) < 0.8f * k[3];
			other = other8[(h >> 20) & 7u];
			// Back in time: where one must start so as to end the length on what is played then.
			const float s = odd ? other : hand;
			const double lead = s > 1.f ? static_cast<double>(s - 1.f) * len : 0.0;
			if (!start && (!drift || odd || (hand == 1.f && off > 1.0)) && std::fabs(lead - off) > 1.0) {
				ghost = off;
				ghostBy = 1.0 - speed;
				off = std::min(lead, most);
				fade = stay > 0.5f ? 0.f : 1.f;  // (the grains of NOTE KEPT join their own ends)
				xf = std::min((0.003f + 0.06f * k[4] * k[4]) * sr, 0.2f * static_cast<float>(len));
			}
			cell = now;
			start = false;
		}
		const float want = odd ? other : hand;
		speed += (want - speed) * std::min(1.f, 1.f / ((0.0015f + 0.45f * k[2] * k[2] * k[2] + 0.02f * k[2]) * sr));
		if (std::fabs(want - speed) < 1e-4f)
			speed = want;
		off = std::max(0.0, off + 1.0 - static_cast<double>(speed));
		const bool end = off >= most;  // too far behind: the tape has run out, until it is let go
		if (end)
			off = most;
		const double w = static_cast<double>(m.w) - 3.0;
		float o[2] = {m.cubic(w - off, 0), m.cubic(w - off, 1)};
		const bool kept = q[5] > 0.5f && speed != 1.f;
		stay += ((kept ? 1.f : 0.f) - stay) * std::min(1.f, 1.f / (0.006f * sr));
		if (kept || stay > 0.0005f)
			stretch(w, o);
		else
			stay = grain = 0.f;
		// A tape that crawls gives no sound: only its speed is heard.
		const float pull = end ? 0.f : std::min(1.f, std::fabs(speed) / 0.16f);
		needle += ((end ? 0.f : pull + stay * (1.f - pull)) - needle) * std::min(1.f, 1.f / (0.004f * sr));
		if (fade > 0.f) {
			ghost = std::max(0.0, std::min(most, ghost + ghostBy));
			const float f = fade * fade * (3.f - 2.f * fade);
			for (int e = 0; e < 2; e++)
				o[e] += f * (m.cubic(w - ghost, e) - o[e]);
			fade = std::max(0.f, fade - 1.f / xf);
		}
		l = needle * o[0];
		r = needle * o[1];
		if (mono)
			r = l = 0.5f * (l + r);
	}
	/// NOTE KEPT: two grains at the sound's own speed, laid along the tape as it goes, each
	/// where the wave looks like the other's.
	void stretch(double w, float* o) {
		const bool low = grain < 0.5f;
		if (grain == 0.f)
			at[0] = at[1] = off;
		grain += 1.f / (0.06f * sr);
		if (grain >= 1.f) {
			grain = std::max(1e-6f, grain - 1.f);
			at[0] = std::max(0.0, off + Shift::match(m, off, at[1], 0.011f, sr));
		}
		else if (low && grain >= 0.5f)
			at[1] = std::max(0.0, off + Shift::match(m, off, at[0], 0.011f, sr));
		const float s = std::sin(sons4::kPi * grain), g = s * s;
		for (int e = 0; e < 2; e++) {
			const float y = g * m.cubic(w - at[0], e) + (1.f - g) * m.cubic(w - at[1], e);
			o[e] += stay * (y - o[e]);
		}
	}
};
}  // namespace ins29
