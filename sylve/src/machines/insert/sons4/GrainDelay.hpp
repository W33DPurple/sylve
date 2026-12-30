#pragma once
// (2026-11-18, lot SONS4, agent effets) GRAIN DLY: a delay read by grains.
// The sound (and what feeds back) runs through a line of 3 s; grains of SIZE
// (20 .. 300 ms, Hann windows) are read TIME behind (a note of Core's tempo,
// 1/16 .. 1 BAR), SPRAY around it, DENSITY of them overlapping (1 .. 8),
// each at PITCH (-12 .. +24 semitones, or SCALE: each grain a degree of
// Core's scale, under or over: the delay plays arpeggios in the key), some
// backwards (REVERSE: their chance), spread left and right. FEEDBACK (0 ..
// 90 %, through a soft limit and a low pass at 7 kHz) sends the grains back
// into the line: at +12 a shimmer that climbs, at 0 a cloud that thickens;
// it always dies away (the loop's gain stays under 0.9). LEVEL: the grains
// over the sound.
// The lot SONS3's GRAINS (machines/insert/sons3/Grains.hpp) is a live cloud
// of the last 2.5 s, without a time on the tempo and without feedback: the
// two are kept apart (to compare at the merge, the grain laws are close).
// Allocates in setSampleRate() only.
#include "Kit4.hpp"

#include <vector>

namespace sons4 {

enum GrainDlyKnob { GD_TIME, GD_SIZE, GD_DENSITY, GD_PITCH, GD_SPRAY, GD_REVERSE, GD_FEEDBACK, GD_LEVEL, kGrainDlyKnobs };
constexpr int kGdTimes = 8;
constexpr const char* kLabelsGdTime[kGdTimes] = {"1/16", "1/8T", "1/8", "1/8D", "1/4", "1/4D", "1/2", "1 BAR"};
constexpr float kGdBeats[kGdTimes] = {0.25f, 1.f / 3.f, 0.5f, 0.75f, 1.f, 1.5f, 2.f, 4.f};
constexpr int kGdPitches = 10;
constexpr const char* kLabelsGdPitch[kGdPitches] = {"-12", "-7", "-5", "0", "+5", "+7", "+12", "+19", "+24", "SCALE"};
constexpr float kGdSemis[kGdPitches] = {-12.f, -7.f, -5.f, 0.f, 5.f, 7.f, 12.f, 19.f, 24.f, 0.f};

struct GrainDelay {
	static constexpr int kGrains = 16;
	static constexpr float kLineSeconds = 3.f;
	float sr = 48000.f;
	std::vector<float> line[2];
	int size = 0;
	int64_t now = 0;
	struct Grain {
		double start = 0.0;
		float t = 0.f, len = 1.f, rate = 1.f, gl = 1.f, gr = 1.f;
		bool rev = false, on = false;
	} g[kGrains];
	float untilNext = 0.f, fbL = 0.f, fbR = 0.f, lpL = 0.f, lpR = 0.f, aLp = 0.f;
	Noise rng{0x7F4A7C15u};

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		size = static_cast<int>(kLineSeconds * sr) + 16;
		for (auto& b : line)
			b.assign(static_cast<size_t>(size), 0.f);
		aLp = 1.f - std::exp(-kTwoPi * 7000.f / sr);
		reset();
	}
	void reset() {
		// now counts consecutive writes from slot zero since this reset.
		for (Grain& x : g)
			x.on = false;
		now = 0;
		untilNext = 0.f;
		fbL = fbR = lpL = lpR = 0.f;
	}
	float at(int c, double t) const {
		double f = std::floor(t);
		int64_t i = static_cast<int64_t>(f);
		float u = static_cast<float>(t - f);
		int64_t a = i % size, b = (i + 1) % size;
		if (a < 0)
			a += size;
		if (b < 0)
			b += size;
		const float* p = line[c].data();
		if (now < size) {
			const float l = a < now ? p[a] : 0.f;
			const float r = b < now ? p[b] : 0.f;
			return l + u * (r - l);
		}
		return p[a] + u * (p[b] - p[a]);
	}
	void spawn(const float* q, const Ctx& c) {
		int slot = -1;
		for (int i = 0; i < kGrains; i++)
			if (!g[i].on) {
				slot = i;
				break;
			}
		if (slot < 0)
			return;
		Grain& n = g[slot];
		n.len = expMap(q[GD_SIZE], 0.02f, 0.3f) * sr;
		int pi = pos(q[GD_PITCH], kGdPitches);
		float semis = kGdSemis[pi];
		if (pi == kGdPitches - 1) {
			// SCALE: a degree of Core's scale, an octave under to an octave over.
			const theory::Scale& s = theory::mood(c.mood);
			int deg = static_cast<int>(std::floor(rng.uniform() * (2.f * s.size + 1.f))) - s.size;
			semis = static_cast<float>(theory::degreeToSemitone(s, deg));
		}
		n.rate = std::exp2(semis / 12.f);
		n.rev = rng.uniform() < clamp01(q[GD_REVERSE]);
		float bpm = c.bpm > 1.f ? c.bpm : 120.f;
		float delay = kGdBeats[pos(q[GD_TIME], kGdTimes)] * 60.f / bpm * sr;
		delay += clamp01(q[GD_SPRAY]) * rng.uniform() * 2.f * n.len;
		// Room to read ahead (a grain up, a grain backwards): never past what is written.
		float need = n.rev ? n.len * n.rate : n.len * std::max(0.f, n.rate - 1.f);
		delay = clampf(delay, need + 64.f, static_cast<float>(size) - n.len * 2.5f - 64.f);
		n.start = static_cast<double>(now) - static_cast<double>(delay);
		n.t = 0.f;
		float pan = 0.6f * rng.next();
		n.gl = std::sqrt(0.5f * (1.f - pan));
		n.gr = std::sqrt(0.5f * (1.f + pan));
		n.on = true;
	}
	void process(float& l, float& r, const float* q, bool mono, const Ctx& c) {
		float a = l, b = mono ? l : r;
		int64_t wi = now % size;
		float bpm0 = c.bpm > 1.f ? c.bpm : 120.f;
		float fb = clamp01(q[GD_FEEDBACK]) * feedbackCap(kGdBeats[pos(q[GD_TIME], kGdTimes)] * 60.f / bpm0, 0.9f);
		line[0][static_cast<size_t>(wi)] = a + fb * softLimit(fbL, 6.f);
		line[1][static_cast<size_t>(wi)] = b + fb * softLimit(fbR, 6.f);
		now++;
		const float density = 1.f + 7.f * clamp01(q[GD_DENSITY]);
		if (untilNext <= 0.f) {
			spawn(q, c);
			float len = expMap(q[GD_SIZE], 0.02f, 0.3f) * sr;
			untilNext = len / density * (0.75f + 0.5f * rng.uniform());
		}
		untilNext -= 1.f;
		float yl = 0.f, yr = 0.f;
		for (Grain& x : g) {
			if (!x.on)
				continue;
			float k = x.t / x.len;
			float wnd = 0.5f - 0.5f * std::cos(kTwoPi * k);
			double off = static_cast<double>((x.rev ? x.len - x.t : x.t) * x.rate);
			float sl = at(0, x.start + off), sr2 = at(1, x.start + off);
			float m = 0.5f * (sl + sr2), sd = 0.5f * (sl - sr2);
			yl += wnd * (m * x.gl * 1.41421356f + sd);
			yr += wnd * (m * x.gr * 1.41421356f - sd);
			x.t += 1.f;
			if (x.t >= x.len)
				x.on = false;
		}
		float norm = 1.f / std::sqrt(0.5f * density + 0.5f);
		yl *= norm;
		yr *= norm;
		lpL += aLp * (yl - lpL);
		lpR += aLp * (yr - lpR);
		// What feeds back: as if the overlapping grains summed in phase (at most
		// DENSITY / 2 of them): the loop's gain stays under the cap.
		float coh = 1.f / std::max(1.f, 0.5f * density * norm);
		fbL = lpL * coh;
		fbR = lpR * coh;
		float lev = clamp01(q[GD_LEVEL]);
		l = knee12(a + lev * yl);
		r = knee12(b + lev * yr);
	}
};

}  // namespace sons4
