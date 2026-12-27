#pragma once
// (lot 2412, moteurs) MIST: grains out of what is playing, a cloud whose shape,
// order and echo are played; after Mutable Instruments Clouds and Beads.
// GRAINS (sons3/Grains.hpp) already has size, density, pitch, spray, hold and
// reverse. What is here and not there: DENSITY from a clock through silence to
// chance, the SHAPE of the grain from a gate to a bell and then to a blur, the
// cloud fed back to its own memory, its reverb, grains up to 4 s.
//
// The laws marked (C) are those of Clouds' firmware, rewritten:
//   Copyright 2014 Emilie Gillet (emilie.o.gillet@gmail.com)
//   Permission is hereby granted, free of charge, to any person obtaining a copy
//   of this software and associated documentation files (the "Software"), to deal
//   in the Software without restriction, including without limitation the rights
//   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//   copies of the Software, and to permit persons to whom the Software is
//   furnished to do so, subject to the following conditions:
//   The above copyright notice and this permission notice shall be included in
//   all copies or substantial portions of the Software.
//   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
//   SOFTWARE.
// Sources: ref/moteurs/clouds_beads/SOURCES.md. The rest is (est.).
#include "Parts.hpp"

namespace ins25 {

constexpr const char* kLabelsFreeze[] = {"LIVE", "FROZEN"};

struct MistFx {
	static constexpr int kGrains = 32;
	static constexpr float kMemory = 5.f, kLevel = 0.62f;
	struct Grain {
		double at = 0.0;
		float step = 1.f, ph = 0.f, inc = 0.f, gl = 0.f, gr = 0.f, slope = 0.f, bell = 0.f;
		bool on = false;
	};
	Ring ring;
	Grain grain[kGrains];
	Line blur[2][4];
	SmallVerb verb;
	Rng rng;
	float sr = 48000.f, norm = 1.f, fbL = 0.f, fbR = 0.f, hpL = 0.f, hpR = 0.f, live = 1.f, hpC = 0.f, blurAt = 0.f, room = 0.f, lagC = 0.f, wait = 0.f, side = 1.f;
	float many = 0.f, fbG = 0.f, len = 4800.f;
	bool regular = false;
	int count = 0, playing = 0;
	static constexpr float kBlur[4] = {0.0031f, 0.0047f, 0.0067f, 0.0101f};

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		ring.prepare(kMemory + 0.1f, sr);
		for (int c = 0; c < 2; c++)
			for (int i = 0; i < 4; i++)
				blur[c][i].prepare(static_cast<int>(kBlur[i] * (c ? 1.07f : 1.f) * sr) + 3);
		verb.setSampleRate(sr);
		lagC = 1.f / (0.02f * sr);
		reset();
	}
	sons4::Fed fed;
	void reset() {
		ring.clear();
		for (Grain& g : grain)
			g.on = false;
		for (auto& a : blur)
			for (Line& l : a)
				l.clear();
		verb.reset();
		fbL = fbR = hpL = hpR = wait = blurAt = room = 0.f;
		live = norm = 1.f;
		fed.reset();
		count = playing = 0;
	}
	void sow(const float* q) {
		for (Grain& g : grain)
			if (!g.on) {
				const float step = std::exp2((std::round(480.f * clamp01(q[2])) * 0.1f - 24.f) / 12.f);
				const double last = static_cast<double>(ring.w) - 4.0, first = static_cast<double>(ring.w - ring.size()) + 8.0;
				// It must end inside the memory: not ahead of the writing, not on what it erases.
				const double reach = static_cast<double>(len) * step, moves = live > 0.5f ? len : 0.0;
				double back = static_cast<double>(clamp01(q[3])) * (static_cast<double>(kMemory) * sr - std::max(reach, static_cast<double>(len)) - 64.0);
				back = std::max({back, reach - moves, 0.0});
				g.at = std::max(last - back - 1.0, first + moves);
				if (g.at < 0.0 && ring.w < ring.size())
					g.at = std::max(g.at, first);
				g.step = step;
				g.ph = 0.f;
				g.inc = 1.f / len;
				// (C) shape: a gate whose edges soften to a triangle, then to a bell.
				const float w = std::min(1.f, clamp01(q[4]) / 0.75f);
				g.slope = std::min(0.5f / (std::min(w, 0.5f) + 0.01f), 0.25f * len / (0.0015f * sr));
				g.slope = std::max(g.slope, 1.f);
				g.bell = std::max(0.f, 2.f * w - 1.f);
				const float pan = 0.5f + 0.4f * rng.bi();
				g.gl = std::sqrt(1.f - pan) * 1.41421f;
				g.gr = std::sqrt(pan) * 1.41421f;
				g.on = true;
				return;
			}
	}
	/// q: DENSITY, SIZE, PITCH, POS, SHAPE, FEEDBK, SPACE, FREEZE.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		if ((count++ & 15) == 0) {
			// (C) nothing at noon, regular to the left, by chance to the right; the cube.
			const float d = clamp01(q[0]);
			const float over = d < 0.47f ? (0.47f - d) * 2.12f : (d > 0.53f ? (d - 0.53f) * 2.12f : 0.f);
			many = over * over * over * kGrains;
			regular = d < 0.5f;
			len = 0.03f * std::exp2(7.06f * clamp01(q[1])) * sr;  // 30 ms .. 4 s
			hpC = 6.2831853f * (20.f + 100.f * q[5] * q[5]) / sr;  // (C)
			playing = 0;
			for (const Grain& g : grain)
				playing += g.on;
		}
		const bool frozen = fed.ok(l, r, static_cast<int>(sr), sr) && q[7] > 0.5f;
		live += ((frozen ? 0.f : 1.f) - live) * lagC;
		fbG += (clamp01(q[5]) * live - fbG) * lagC;
		if (!frozen || live > 0.01f) {
			// The memory: what plays, and the cloud itself (held, its lows taken out).
			hpL += hpC * (fbL - hpL);
			hpR += hpC * (fbR - hpR);
			ring.put(l * live + fbG * 5.f * holdL(0.2f * (fbL - hpL)), r * live + fbG * 5.f * holdL(0.2f * (fbR - hpR)));
		}
		if (many > 0.02f) {
			if (regular) {
				wait += many / len;  // (C) one each SIZE / number
				if (wait >= 1.f) {
					wait -= std::floor(wait);
					sow(q);
				}
			}
			else if (rng.uni() < many / len)
				sow(q);
		}
		float a = 0.f, b = 0.f;
		for (Grain& g : grain) {
			if (!g.on)
				continue;
			float x, y;
			ring.read(g.at, x, y);
			g.at += static_cast<double>(g.step);
			if (g.step > 0.f && g.at > static_cast<double>(ring.w) - 3.0) {  // the writing stopped under it: back again
				g.at = static_cast<double>(ring.w) - 3.0;
				g.step = -g.step;
			}
			const float tri = 1.f - std::fabs(2.f * g.ph - 1.f);
			float e = std::min(1.f, tri * g.slope);
			e += g.bell * (e * e * (3.f - 2.f * e) - e);
			g.ph += g.inc;
			if (g.ph >= 1.f)
				g.on = false;
			a += e * g.gl * x;
			b += e * g.gr * y;
		}
		const float nTo = playing > 2 ? 1.f / std::sqrt(static_cast<float>(playing - 1)) : 1.f;  // (C)
		norm += (nTo - norm) * lagC * 0.5f;
		a *= norm;
		b *= norm;
		// (C) the last quarter of SHAPE: a blur.
		const float bTo = std::max(0.f, clamp01(q[4]) - 0.75f) * 4.f;
		blurAt += (bTo - blurAt) * lagC;
		if (blurAt > 0.0005f) {
			float x = a, y = b;
			for (int i = 0; i < 4; i++) {
				x = blur[0][i].allpass(x, kBlur[i] * sr, 0.625f);
				y = blur[1][i].allpass(y, kBlur[i] * 1.07f * sr, 0.625f);
			}
			a += blurAt * (x - a);
			b += blurAt * (y - b);
		}
		fbL = a;
		fbR = b;
		room += (clamp01(q[6]) - room) * lagC;
		if (room > 0.0005f) {
			float x, y;
			verb.process(a, b, 0.35f + 0.6f * room, 0.7f, x, y);
			const float m = 0.6f * room;
			a += m * (1.2f * x - 0.6f * a);
			b += m * (1.2f * y - 0.6f * b);
		}
		l = kLevel * 1.5f * a;
		r = kLevel * 1.5f * b;
	}
	static float holdL(float x) { return ins24::holdLoop(x); }
};

}  // namespace ins25
