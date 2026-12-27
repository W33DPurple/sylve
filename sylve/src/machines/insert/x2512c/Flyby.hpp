#pragma once
// (lot 2512c, effets) FLYBY: the sound goes past, on the tempo: its note falls as it
// passes, its level swells, the ground answers it. LESLIE turns in a box, TREMOLO pans a
// level: here the distance alone does everything, from a slow boat to a jet.
//
// A place among Sylve's effects, not a replica. J. O. Smith, S. Serafin and others,
// "Doppler simulation and the Leslie" (DAFx-02; ref/moteurs/doppler/SOURCES.md): the
// Doppler effect is a delay line whose length is the distance. (est.): the paths, the
// air's loss with the distance, the ground's image, how much the level is let fall.
#include "Common.hpp"

namespace ins28 {
constexpr int kFlyEvery = 7;
constexpr const char* kLabelsFlyEvery[kFlyEvery] = {"1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
constexpr const char* kLabelsFlyWay[] = {"L > R", "R > L", "BOTH"};

struct FlybyFx {
	ins25::Line line;
	float sr = 48000.f, pan = 0.f, swell = 1.f, d1 = 0.f, d2 = 0.f;
	bool start = true;
	float vOf = -1.f, vIs = 0.f, nOf = -1.f, nIs = 1.f, wallC = 1.f;  // the last SPEED and NEAR worked out
	Knobs<7> k;
	OnePole air, wall;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		line.prepare(static_cast<int>(1.1f * sr) + 8);
		wallC = poleOf(2600.f, sr);
		reset();
	}
	void reset() {
		line.clear();
		air.z = wall.z = 0.f;
		d1 = d2 = 0.f;
		pan = 0.f;
		swell = 1.f;
		start = true;
		k.reset();
	}
	static float metres(float v) { return expMap(v, 1.f, 40.f); }
	static float perSecond(float v) { return expMap(v, 2.f, 110.f); }
	/// q: EVERY, SPEED, NEAR, GROUND, AIR, SWELL, WAY.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		k.run(q, sr);
		constexpr float every[kFlyEvery] = {0.5f, 1.f, 2.f, 4.f, 8.f, 16.f, 32.f};
		const double len = every[pos(q[0], kFlyEvery)], a = c.beats / len;
		const double p = a - std::floor(a);
		const int64_t lap = static_cast<int64_t>(std::floor(a));
		const int way = pos(q[6], 3);
		const float to = way == 0 ? 1.f : way == 1 ? -1.f : (lap & 1 ? -1.f : 1.f);
		// Nearest in the middle of the lap; at its ends as far one side as the other.
		if (k[1] != vOf)
			vOf = k[1], vIs = perSecond(k[1]);
		if (k[2] != nOf)
			nOf = k[2], nIs = metres(k[2]);
		const float sec = static_cast<float>(len) * 60.f / clampf(c.bpm, 20.f, 400.f), v = vIs, n = nIs;
		float x = v * sec * static_cast<float>(p - 0.5);
		const float reach = 300.f;  // the memory's end, reached softly
		x = x / std::sqrt(1.f + (x * x) / (reach * reach));
		const float dist = std::sqrt(x * x + n * n), low = std::sqrt(dist * dist + 4.f * 1.7f * 1.7f + 12.f);
		constexpr float sound = 343.f;
		const float g1 = (dist - n) / sound * sr + 2.f, g2 = (low - n) / sound * sr + 2.f;
		// The hand on SPEED or NEAR, a jump of the tempo: a slide no faster than half the sound's speed.
		auto follow = [&](float& d, float goal) {
			const float e = goal - d;
			d = start ? goal : d + clampf(e, -0.6f, 0.6f);
		};
		follow(d1, g1);
		follow(d2, g2);
		// Where it stands and how loud, both sliding (8 ms): a lap ends far on one side and the
		// next begins far on the other. The far end keeps a rest of level, -12 dB with SWELL up.
		const float rest = 1.f - 0.75f * k[5], slide = start ? 1.f : 120.f / sr;
		pan += slide * (to * x / dist - pan);
		swell += slide * ((rest + (1.f - rest) * std::pow(n / dist, 1.1f)) * (1.f + 0.6f * k[5]) - swell);
		start = false;
		line.put(0.5f * (l + r));
		const float cap = static_cast<float>(line.cap - 4);
		float y = line.read(std::min(d1, cap));
		const float z = wall.lp(line.read(std::min(d2, cap)), wallC);
		const float dull = k[4] * k[4];
		y = y + 0.75f * k[3] * z * dist / low;
		y = air.lp(y, dull < 1e-4f ? 1.f : std::min(1.f, 1.f / (1.f + 0.5f * dull * (dist / (1.f + dist / 50.f)) * (sr / 48000.f))));
		const float ang = 0.7853982f * (1.f + 0.92f * pan);
		if (mono) {
			l = r = swell * y;
			return;
		}
		l = 1.41421356f * std::cos(ang) * swell * y;
		r = 1.41421356f * std::sin(ang) * swell * y;
	}
};
}  // namespace ins28
