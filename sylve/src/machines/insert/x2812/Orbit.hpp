#pragma once
// (lot 2812, effets) 3D: the sound at a place around the head, for headphones first: beside, behind, above,
// near or far, standing or going round on the tempo. FLYBY goes past in front and LESLIE turns in a box:
// here each ear hears its own version, late, dull, coloured, as a head makes them.
//
// A place among Sylve's effects, not a replica. C. P. Brown and R. O. Duda, "A Structural Model for Binaural
// Sound Synthesis", IEEE Trans. Speech and Audio Processing 6(5), 1998: the shadow of a rigid ball (one zero,
// one pole, for an angle from the ear), the time around it, five echoes of the ear's folds that move with the
// height. (est.): the levels evened out (a front that sounds as the dry one does), the near field, the air,
// the back a little duller, the paths, the room.
#include "../x2612/Common.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ins30 {
using ins25::Ring;
using ins28::Knobs;
using ins28::OnePole;
using ins28::poleOf;
using sons4::clamp01;
using sons4::clampf;
using sons4::pos;

constexpr int kOrbitRates = 9, kOrbitPaths = 6;
constexpr const char* kLabelsOrbitRate[kOrbitRates] = {"STILL", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS"};
constexpr const char* kLabelsOrbitPath[kOrbitPaths] = {"CIRCLE", "BACK", "SWING", "EIGHT", "SPIRAL", "JUMP"};

struct OrbitFx {
	static constexpr float kPi = 3.14159265f, kHead = 0.0875f, kSound = 343.f;
	static constexpr int kEvery = 16;  // samples between two places worked out
	/// What one ear hears of one side of the sound: worked out at each place, slid to in between.
	struct Path {
		float d = 0.f, a = 1.f, g = 0.f, fold = 0.f;  // samples late, the highs against the lows, the level, the folds' own angle
		float dIs = 0.f, aIs = 1.f, gIs = 0.f, fIs = 0.f, x1 = 0.f, y1 = 0.f;
	};
	ins25::Line line[2];
	Path path[2][2];  // side of the sound, ear
	OnePole low[2][2], air[2], back[2], damp[4];
	std::vector<float> tail[4];
	size_t at[4] = {};
	float sr = 48000.f, bassC = 0.f, airC = 1.f, airIs = 1.f, rear = 0.f, rearIs = 0.f, high = 0.f, highIs = 0.f, shB = 0.f, shA = 0.f, backC = 0.f, dampC = 0.f;
	int n = 0;
	bool start = true;
	Knobs<8> k;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		for (auto& m : line)
			m.prepare(static_cast<int>(0.05f * sr) + 64);
		static const float kLen[4] = {0.0297f, 0.0371f, 0.0411f, 0.0533f};
		for (int i = 0; i < 4; i++)
			tail[i].assign(static_cast<size_t>(kLen[i] * sr) + 1, 0.f);
		bassC = poleOf(130.f, sr);
		backC = poleOf(3200.f, sr);
		dampC = poleOf(5200.f, sr);
		// The ball: (1 + a s / 2w) / (1 + s / 2w), w = the sound's speed over its radius.
		const float w = 2.f * kSound / kHead / (2.f * sr);
		shB = 1.f / w;  // of a: H = ((1 + a c) + (1 - a c) z) / ((1 + c) + (1 - c) z), c = 1 / w
		shA = 1.f / (1.f + shB);
		reset();
	}
	void reset() {
		for (int s = 0; s < 2; s++) {
			line[s].clear();
			air[s].z = back[s].z = 0.f;
			for (int e = 0; e < 2; e++)
				path[s][e] = Path(), low[s][e].z = 0.f;
		}
		for (int i = 0; i < 4; i++)
			std::fill(tail[i].begin(), tail[i].end(), 0.f), at[i] = 0, damp[i].z = 0.f;
		n = 0;
		start = true;
		k.reset();
	}
	static float metres(float v) { return sons4::expMap(v, 0.25f, 14.f); }
	/// Degrees: 0 in front, 90 at the right, 180 behind.
	static float degrees(float v) { return 360.f * (clamp01(v) - 0.5f); }
	static float height(float v) { return 180.f * (clamp01(v) - 0.5f); }
	static float shadow(float cosIn) {  // the highs at an angle from the ear, against the lows
		const float th = std::acos(clampf(cosIn, -1.f, 1.f));
		return 1.05f + 0.95f * std::cos(th * 1.2f);  // darkest at 150 degrees
	}
	static uint32_t dice(int64_t i) {
		uint32_t x = static_cast<uint32_t>(i) * 2654435761u + 0x9E3779B9u;
		x ^= x >> 15;
		x *= 0x85EBCA6Bu;
		return x ^ (x >> 13);
	}
	/// Where it is, from the tempo: the same bar, the same place.
	void place(const float* q, const sons4::Ctx& c, float& az, float& el, float& dist) const {
		az = degrees(k[0]) * kPi / 180.f;
		el = height(k[1]) * kPi / 180.f;
		dist = metres(k[2]);
		const int rate = pos(q[3], kOrbitRates);
		if (!rate)
			return;
		constexpr float every[kOrbitRates] = {1.f, 0.5f, 1.f, 2.f, 4.f, 8.f, 16.f, 32.f, 64.f};
		const double a = c.beats / every[rate];
		const float p = static_cast<float>(a - std::floor(a)), t = 2.f * kPi * p;
		switch (pos(q[4], kOrbitPaths)) {
			case 0: az += t; break;
			case 1: az -= t; break;
			case 2: az += 1.75f * std::sin(t); break;
			case 3:  // before and behind in turn, its middle through the head's front
				az += 1.9f * std::sin(t);
				dist *= 1.f + 0.8f * std::sin(2.f * t);
				break;
			case 4:  // up and round, four turns a lap, then down
				az += 4.f * t;
				el += 1.2f * std::sin(0.5f * t) - 0.3f;
				break;
			default: {  // a new place at each time, never the side of before
				const int64_t i = static_cast<int64_t>(std::floor(a));
				const uint32_t x = dice(i);
				const float side = i & 1 ? 1.f : -1.f;
				az += side * (0.35f + 2.4f * static_cast<float>(x & 1023) / 1023.f);
				el += 0.9f * (static_cast<float>((x >> 10) & 1023) / 1023.f - 0.4f);
				dist *= 0.7f + 0.9f * static_cast<float>((x >> 20) & 1023) / 1023.f;
				break;
			}
		}
	}
	void work(const float* q, const sons4::Ctx& c) {
		float az, el, dist;
		place(q, c, az, el, dist);
		el = clampf(el, -1.5f, 1.5f);
		dist = clampf(dist, 0.2f, 20.f);
		const float open = 1.2f * k[5];  // the two sides of the sound, that far apart
		const float behind = -std::cos(az) * std::cos(el);
		rear = clamp01(behind) * 0.55f;
		high = el;
		const float loud = std::min(1.4f, std::pow(2.f / (0.5f + dist), 0.7f));
		airC = poleOf(20000.f / (1.f + 0.12f * dist + 0.012f * dist * dist), sr);
		for (int s = 0; s < 2; s++) {
			const float a = az + (s ? open : -open), x = std::sin(a) * std::cos(el);  // x: towards the right ear
			float hi[2];
			for (int e = 0; e < 2; e++) {
				const float cs = e ? x : -x;
				hi[e] = shadow(cs);
				Path& p = path[s][e];
				const float th = std::acos(clampf(cs, -1.f, 1.f)), around = kHead / kSound * sr;
				p.d = around * (1.f + (th < 0.5f * kPi ? -std::cos(th) : th - 0.5f * kPi)) + 3.f;
				p.g = 0.5f * loud * dist / std::sqrt(dist * dist + kHead * kHead - 2.f * dist * kHead * cs);
				p.fold = std::fabs(std::cos(0.5f * a));
			}
			// The highs of the two ears together as loud as in front, for the better part.
			constexpr float front = 0.756f;  // shadow(0): straight ahead
			const float even = std::pow(front / std::sqrt(0.5f * (hi[0] * hi[0] + hi[1] * hi[1])), 0.7f) / front;
			for (int e = 0; e < 2; e++)
				path[s][e].a = hi[e] * even;
		}
	}
	/// q: TURN, HEIGHT, FAR, RATE, PATH, SIZE, ROOM, BASS.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		if (n-- <= 0)
			n = kEvery - 1, work(q, c);
		const float slide = start ? 1.f : 260.f / sr;
		airIs += slide * (airC - airIs);
		rearIs += slide * (rear - rearIs);
		highIs += slide * (high - highIs);
		const float in[2] = {l, r};
		const bool keep = q[7] > 0.5f;
		float bass = 0.f, room = 0.f;
		for (int s = 0; s < 2; s++) {
			float x = in[s];
			if (keep) {  // under 130 Hz: in the middle, on both ears at once
				const float b = low[s][1].lp(low[s][0].lp(x, bassC), bassC);
				x -= b;
				bass += 0.5f * b;
			}
			x = air[s].lp(x, airIs);
			x -= rearIs * (x - back[s].lp(x, backC));
			room += 0.5f * x;
			line[s].put(x);
		}
		// Five echoes of the ear's folds: their times go with the height.
		constexpr float fr[5] = {0.5f, -1.f, 0.5f, -0.25f, 0.25f}, fa[5] = {1.f, 5.f, 5.f, 5.f, 5.f}, fb[5] = {2.f, 4.f, 7.f, 11.f, 13.f}, fd[5] = {1.f, 0.5f, 0.5f, 0.5f, 0.5f};
		float fs[5];
		for (int i = 0; i < 5; i++)
			fs[i] = fa[i] * std::sin(fd[i] * (0.5f * kPi - highIs));
		const float unit = sr / 44100.f, step = start ? 1e9f : 0.09f;
		float out[2] = {0.f, 0.f};
		for (int s = 0; s < 2; s++)
			for (int e = 0; e < 2; e++) {
				Path& p = path[s][e];
				p.dIs += clampf(p.d - p.dIs, -step, step);  // its note bends a little as it goes round, as it should
				p.aIs += slide * (p.a - p.aIs);
				p.gIs += slide * (p.g - p.gIs);
				p.fIs += slide * (p.fold - p.fIs);
				float x = line[s].read(p.dIs);
				for (int i = 0; i < 5; i++)
					x += 0.45f * fr[i] * line[s].read(p.dIs + unit * (p.fIs * fs[i] + fb[i]));
				const float y = shA * ((1.f + p.aIs * shB) * x + (1.f - p.aIs * shB) * p.x1 - (1.f - shB) * p.y1);
				p.x1 = x;
				p.y1 = std::fabs(y) < 1e-18f ? 0.f : y;
				out[e] += p.gIs * y;
			}
		start = false;
		// The room: the same wherever it is, so what is far drowns in it.
		const float size = k[6];
		if (size > 0.002f) {
			float v[4], sum = 0.f;
			for (int i = 0; i < 4; i++)
				v[i] = damp[i].lp(tail[i][at[i]], dampC), sum += v[i];
			const float g = 0.55f + 0.36f * size;
			for (int i = 0; i < 4; i++) {
				tail[i][at[i]] = 0.5f * room + g * (v[i] - 0.5f * sum) + 1e-20f;
				at[i] = at[i] + 1 >= tail[i].size() ? 0 : at[i] + 1;
			}
			const float w = 0.55f * size;
			out[0] += w * (v[0] - v[2] + 0.4f * v[3]);
			out[1] += w * (v[1] - v[3] + 0.4f * v[2]);
		}
		// Two paths of a half each: a sound that is the same on both sides comes back at its own level.
		l = out[0] + bass;
		r = out[1] + bass;
		if (mono)
			l = r = 0.5f * (l + r);
	}
};
}  // namespace ins30
