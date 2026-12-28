#pragma once
// ÉPINE (lot 16): what a sound does while it lasts. Three lines DRAWN along it (its pitch, its
// tone, its level: up to eight points, each segment bent) and two MOVERS (a wave, random values,
// eight steps of one's own) that turn one of its settings, their rate climbing if wanted.
//
// All of it rests until its depth is turned: the depths are knobs of the pad (Params.hpp), so
// MOD, LIVE, the macros, the automation and the locks of the steps reach them; the drawings are
// kept with the sound. Pure C++17, nothing allocated.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace epine {

// --- the lines drawn ---------------------------------------------------------------------------
constexpr int kDrawPts = 8;
enum DrawOf { DR_PITCH, DR_TONE, DR_LEVEL, DR_COUNT };
constexpr const char* kDrawNames[DR_COUNT] = {"PITCH", "TONE", "LEVEL"};
/// How long a line lasts: the sound itself, or a division of the tempo, again and again.
constexpr const char* kDrawCycles = "ONCE|1 BAR|1/2|1/4|1/8|1/8T|1/16|1/16T|1/32";
constexpr int kDrawCycleN = 9;
constexpr float kDrawBeats[kDrawCycleN] = {0.f, 4.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f, 1.f / 6.f, 0.125f};

struct Drawn {
	uint8_t n = 2;      // points, 2..8: the first stays at 0, the last at 255
	uint8_t cycle = 0;  // of kDrawCycles
	uint8_t x[kDrawPts] = {0, 255};
	int8_t y[kDrawPts] = {};     // -100..100; a LEVEL 0..100
	int8_t bend[kDrawPts] = {};  // of the segment that starts there, -100..100

	bool same(const Drawn& o) const {
		return n == o.n && cycle == o.cycle && !std::memcmp(x, o.x, n) && !std::memcmp(y, o.y, n) && !std::memcmp(bend, o.bend, n);
	}
	/// Kept in order and in range, whatever was read or drawn.
	void clamp(bool level) {
		auto in = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
		n = static_cast<uint8_t>(in(n, 2, kDrawPts));
		cycle = static_cast<uint8_t>(in(cycle, 0, kDrawCycleN - 1));
		x[0] = 0;
		for (int i = 1; i < n; i++)
			x[i] = static_cast<uint8_t>(in(x[i], x[i - 1], 255));
		x[n - 1] = 255;
		for (int i = 0; i < n; i++) {
			y[i] = static_cast<int8_t>(in(y[i], level ? 0 : -100, 100));
			bend[i] = static_cast<int8_t>(in(bend[i], -100, 100));
		}
		for (int i = n; i < kDrawPts; i++)
			x[i] = 0, y[i] = 0, bend[i] = 0;
	}
	/// Its value at `u` 0..1 along it: -1..1.
	float at(float u) const {
		const float px = (u < 0.f ? 0.f : (u > 1.f ? 1.f : u)) * 255.f;
		int i = 0;
		while (i < n - 2 && px >= static_cast<float>(x[i + 1]))
			i++;
		const float a = x[i], w = static_cast<float>(x[i + 1]) - a;
		float t = w > 0.f ? (px - a) / w : 1.f;
		if (bend[i] != 0) {  // the same bend is the same arc, up or down
			const float k = -0.06f * static_cast<float>(bend[i]);
			t = std::expm1(k * t) / std::expm1(k);
		}
		return 0.01f * (static_cast<float>(y[i]) + (static_cast<float>(y[i + 1]) - static_cast<float>(y[i])) * t);
	}
	/// A point at `px` (0..255): its place, or -1 (full, or on another).
	int add(int px, int py) {
		if (n >= kDrawPts || px <= 0 || px >= 255)
			return -1;
		int i = 1;
		while (i < n && x[i] < px)
			i++;
		if (i < n - 1 && x[i] == px)
			return -1;
		for (int j = n; j > i; j--)
			x[j] = x[j - 1], y[j] = y[j - 1], bend[j] = bend[j - 1];
		x[i] = static_cast<uint8_t>(px);
		y[i] = static_cast<int8_t>(py);
		bend[i] = 0;
		n++;
		return i;
	}
	bool remove(int i) {
		if (i <= 0 || i >= n - 1)
			return false;
		for (int j = i; j < n - 1; j++)
			x[j] = x[j + 1], y[j] = y[j + 1], bend[j] = bend[j + 1];
		n--;
		x[n] = 0, y[n] = 0, bend[n] = 0;
		return true;
	}
	/// Point `i` put at (px, py), between its neighbours.
	void put(int i, int px, int py, bool level) {
		if (i < 0 || i >= n)
			return;
		const int lo = i ? x[i - 1] : 0, hi = i < n - 1 ? x[i + 1] : 255;
		x[i] = static_cast<uint8_t>(i == 0 ? 0 : i == n - 1 ? 255 : (px < lo ? lo : (px > hi ? hi : px)));
		const int bottom = level ? 0 : -100;
		y[i] = static_cast<int8_t>(py < bottom ? bottom : (py > 100 ? 100 : py));
	}
};

/// The shapes to start from.
struct DrawForm {
	const char* name;
	Drawn d;
};
constexpr int kDrawForms = 10;
inline const DrawForm& drawForm(int of, int i) {
	// {points, cycle, {x}, {y}, {bend}}; a bend over 0 moves at once and settles, under 0 waits and leaps
	static const DrawForm move[kDrawForms] = {
		{"FALL", {2, 0, {0, 255}, {100, 0}, {60, 0}}},
		{"RISE", {2, 0, {0, 255}, {-100, 0}, {60, 0}}},
		{"HILL", {3, 0, {0, 80, 255}, {0, 100, 0}, {50, 40, 0}}},
		{"DIP", {3, 0, {0, 80, 255}, {0, -100, 0}, {50, 40, 0}}},
		{"TWICE", {4, 0, {0, 110, 112, 255}, {100, 0, 100, 0}, {60, 0, 60, 0}}},
		{"STAIRS", {8, 0, {0, 63, 64, 127, 128, 191, 192, 255}, {100, 100, 66, 66, 33, 33, 0, 0}, {}}},
		{"ZIGZAG", {8, 0, {0, 36, 73, 109, 146, 182, 219, 255}, {100, -60, 80, -40, 50, -20, 20, 0}, {}}},
		{"BOUNCE", {7, 0, {0, 90, 125, 160, 190, 215, 255}, {100, 0, 60, 0, 30, 0, 0}, {-50, 50, -50, 50, -50, 0, 0}}},
		{"WOW", {3, 0, {0, 110, 255}, {-100, 100, -70}, {-30, 40, 0}}},
		{"LEAP", {3, 0, {0, 170, 255}, {0, 0, 100}, {0, -60, 0}}},
	};
	static const DrawForm level[kDrawForms] = {
		{"DECAY", {2, 0, {0, 255}, {100, 0}, {60, 0}}},
		{"SWELL", {3, 0, {0, 225, 255}, {0, 100, 0}, {-50, 0, 0}}},
		{"HOLD", {4, 0, {0, 3, 225, 255}, {0, 100, 100, 0}, {}}},
		{"HIT+TAIL", {4, 0, {0, 30, 120, 255}, {100, 35, 30, 0}, {70, 0, 20, 0}}},
		{"HILL", {3, 0, {0, 100, 255}, {0, 100, 0}, {40, -40, 0}}},
		{"TWO HITS", {4, 0, {0, 118, 120, 255}, {100, 0, 80, 0}, {65, 0, 65, 0}}},
		{"GATE", {8, 0, {0, 40, 42, 84, 86, 128, 130, 255}, {100, 100, 0, 0, 100, 100, 0, 0}, {}}},
		{"PUMP", {4, 0, {0, 8, 150, 255}, {100, 10, 100, 0}, {0, -40, 40, 0}}},
		{"BOUNCE", {8, 0, {0, 84, 86, 140, 142, 185, 187, 255}, {100, 0, 75, 0, 55, 0, 40, 0}, {60, 0, 60, 0, 60, 0, 60, 0}}},
		{"REVERSE", {3, 0, {0, 250, 255}, {0, 100, 0}, {-75, 0, 0}}},
	};
	const int k = i < 0 ? 0 : (i >= kDrawForms ? kDrawForms - 1 : i);
	return of == DR_LEVEL ? level[k] : move[k];
}
/// Which of the forms `d` is, its cycle apart: -1 = drawn by hand.
inline int drawFormOf(int of, const Drawn& d) {
	for (int i = 0; i < kDrawForms; i++) {
		Drawn f = drawForm(of, i).d;
		f.cycle = d.cycle;
		if (f.same(d))
			return i;
	}
	return -1;
}
/// A new sound's: FALL, FALL, DECAY.
inline Drawn drawRest(int of) { return drawForm(of, 0).d; }

// --- the movers ----------------------------------------------------------------------------------
constexpr int kMovers = 2, kMoveSteps = 8;
enum MoveWave { MW_SINE, MW_TRI, MW_UP, MW_DOWN, MW_SQUARE, MW_RANDOM, MW_DRIFT, MW_STEPS, MW_COUNT };
constexpr const char* kMoveWaves = "SINE|TRIANGLE|RAMP UP|RAMP DN|SQUARE|RANDOM|DRIFT|STEPS";
enum MoveTo { MT_PITCH, MT_TONE, MT_LEVEL, MT_PAN, MT_SHAPE, MT_RESO, MT_FM, MT_NOISE, MT_CRUSH, MT_FXA, MT_FXB, MT_FXMIX, MT_COUNT };
constexpr const char* kMoveTos = "PITCH|TONE|LEVEL|PAN|SHAPE|RESO|FM|NOISE|CRUSH|FX 1|FX 2|FX MIX";
/// The rates: ten divisions of the tempo, then forty in Hz (0.25 to 215, a quarter of an octave each).
constexpr int kMoveSync = 10, kMoveRates = 50;
constexpr const char* kMoveSyncNames = "1 BAR|1/2|1/4|1/8|1/8T|1/16|1/16T|1/32|1/32T|1/64";
constexpr float kMoveBeats[kMoveSync] = {4.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f, 1.f / 6.f, 0.125f, 1.f / 12.f, 1.f / 16.f};

struct Mover {
	uint8_t wave = MW_SINE;
	uint8_t to = MT_PITCH;
	uint8_t rate = 3;    // 1/8
	int8_t climb = 0;    // -100..100: four octaves slower .. faster from the strike to the end
	uint8_t start = 0;   // where in its turn the strike finds it, %
	int8_t step[kMoveSteps] = {100, -100, 50, -50, 100, 0, -50, -100};  // STEPS' own values

	bool same(const Mover& o) const {
		return wave == o.wave && to == o.to && rate == o.rate && climb == o.climb && start == o.start && !std::memcmp(step, o.step, sizeof(step));
	}
	void clamp() {
		auto in = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
		wave = static_cast<uint8_t>(in(wave, 0, MW_COUNT - 1));
		to = static_cast<uint8_t>(in(to, 0, MT_COUNT - 1));
		rate = static_cast<uint8_t>(in(rate, 0, kMoveRates - 1));
		climb = static_cast<int8_t>(in(climb, -100, 100));
		start = static_cast<uint8_t>(in(start, 0, 100));
		for (int8_t& s : step)
			s = static_cast<int8_t>(in(s, -100, 100));
	}
	/// RANDOM, DRIFT and STEPS: the rate is a value's, not the turn's.
	bool stepped() const { return wave >= MW_RANDOM; }
};
inline float moveHz(int rate, float bpm) {
	return rate < kMoveSync ? (bpm > 1.f ? bpm : 120.f) / 60.f / kMoveBeats[rate < 0 ? 0 : rate] : 0.25f * std::exp2(0.25f * static_cast<float>(rate - kMoveSync));
}

/// A mover as it runs in a voice.
struct MoverRun {
	double at = 0.0;  // turns (or values) since the strike
	uint32_t dice = 1;
	void strike(const Mover& m, uint32_t seed) {
		at = 0.01 * m.start * (m.stepped() ? kMoveSteps : 1);
		dice = seed | 1u;
	}
	float random(int64_t i) const {
		uint32_t h = dice + static_cast<uint32_t>(i) * 0x9E3779B9u;
		h ^= h >> 16, h *= 0x7FEB352Du, h ^= h >> 15, h *= 0x846CA68Bu, h ^= h >> 16;
		return static_cast<float>(h >> 8) * (2.f / 16777216.f) - 1.f;
	}
	/// Its value now (-1..1), then `dt` seconds on; `p` the progress of the sound.
	float next(const Mover& m, float p, float dt, float bpm) {
		const int64_t whole = static_cast<int64_t>(std::floor(at));
		const float f = static_cast<float>(at - static_cast<double>(whole));
		float v = 0.f;
		switch (m.wave) {
			case MW_SINE: v = std::sin(6.2831853f * f); break;
			case MW_TRI: v = f < 0.25f ? 4.f * f : (f < 0.75f ? 2.f - 4.f * f : 4.f * f - 4.f); break;
			case MW_UP: v = 2.f * f - 1.f; break;
			case MW_DOWN: v = 1.f - 2.f * f; break;
			case MW_SQUARE: v = f < 0.5f ? 1.f : -1.f; break;
			case MW_RANDOM: v = random(whole); break;
			case MW_DRIFT: {
				const float s = f * f * (3.f - 2.f * f), a = random(whole);
				v = a + (random(whole + 1) - a) * s;
				break;
			}
			case MW_STEPS: v = 0.01f * static_cast<float>(m.step[whole & (kMoveSteps - 1)]); break;
			default: break;
		}
		at += static_cast<double>(moveHz(m.rate, bpm) * std::exp2(0.04f * static_cast<float>(m.climb) * p) * dt);
		return v;
	}
};

// --- in words --------------------------------------------------------------------------------------
/// Item `i` of a list "A|B|C".
inline void listName(const char* list, int i, char* out, size_t size) {
	const char* p = list;
	while (i > 0 && *p)
		if (*p++ == '|')
			i--;
	size_t n = 0;
	while (p[n] && p[n] != '|')
		n++;
	std::snprintf(out, size, "%.*s", static_cast<int>(n), p);
}
inline void moveRateText(int rate, char* out, size_t size) {
	if (rate < kMoveSync)
		listName(kMoveSyncNames, rate, out, size);
	else {
		const float hz = moveHz(rate, 120.f);
		std::snprintf(out, size, hz < 10.f ? "%.2fHz" : "%.0fHz", static_cast<double>(hz));
	}
}

}  // namespace epine
