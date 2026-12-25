#pragma once
// GRAINE, VOICE TAPE: the file as the tapes of a Mellotron M400: one strip a
// key, pulled when the key goes down. Pure C++17, no Rack header
// (tests/moteurs/tape.cpp; ref/moteurs/mellotron/SOURCES.md).
//
// Documented: a tape a key, 7 to 8 seconds, no loop: the note ends when the
// tape does; a pinch roller and a pad a key, each set by hand (a pad too loose
// = a dull note, a roller badly set = a wobble); a spring brings the tape back.
// (est.): every number here: how fast it gets up to speed, how much each key
// strays, the band of the head, how fast the spring is (12 times the tape).
#include <cmath>
#include <cstdint>

namespace tape {

constexpr double kSpring = 12.0;     // times the tape's speed, back
constexpr float kLast = 0.015f;      // the fade at the end of the tape

/// T.SOFT 0..1 -> seconds (time constant of the run-up): 1 to 150 ms.
inline float softOf(float v) { return 0.001f * std::pow(150.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
/// T.LEN 0..1 -> seconds: 0.5 to 10 (8 at 0.925).
inline float lengthOf(float v) { return 0.5f * std::pow(20.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
/// T.TONE 0..1 -> Hz: 1.5 to 18 kHz.
inline float toneOf(float v) { return 1500.f * std::pow(12.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }

struct Key {
	// what this key has of its own, always the same
	float wow = 0.7f, flutter = 7.f, depth = 1.f, detune = 0.f, dull = 0.f, level = 0.f;
	double phase[2] = {};
	void set(uint32_t id) {
		uint32_t h = id * 0x9E3779B1u + 0x7F4A7C15u;
		auto unit = [&h] {
			h ^= h >> 15;
			h *= 0x2C1B3C6Du;
			h ^= h >> 12;
			h *= 0x297A2D39u;
			h ^= h >> 15;
			return static_cast<float>(h >> 8) / 16777216.f;
		};
		wow = 0.4f + 0.9f * unit();
		flutter = 5.f + 5.f * unit();
		depth = 0.5f + unit();
		detune = 2.f * unit() - 1.f;
		dull = unit();
		level = 2.f * unit() - 1.f;
		phase[0] = unit();
		phase[1] = unit();
	}
};

struct Voice {
	Key key;
	double t = 0.0;       // samples since the key went down
	double played = 0.0;  // seconds of tape pulled
	float run = 0.f, runC = 1.f;
	double speed = 1.0;   // what the rate is multiplied by
	float gain = 1.f, toneC = 1.f, lp[4] = {};
	float len = 8.f, amount = 0.3f;
	double wowI = 0.0, fluI = 0.0;

	/// `already` = seconds of tape the spring has not brought back yet.
	void start(uint32_t id, double already) {
		key.set(id);
		t = 0.0;
		played = already;
		run = 0.f;
		lp[0] = lp[1] = lp[2] = lp[3] = 0.f;
	}
	/// The control rate.
	void set(float soft, float wow, float tone, float length, float sr) {
		runC = 1.f - std::exp(-1.f / (softOf(soft) * sr));
		amount = wow;
		len = lengthOf(length);
		const float hz = std::fmin(toneOf(tone) * (1.f - 0.5f * wow * key.dull), 0.4f * sr);
		toneC = 1.f - std::exp(-6.2831853f * hz / sr);
		gain = std::pow(10.f, 0.05f * 2.f * wow * key.level);  // +/- 2 dB at most
		wowI = key.wow / sr;
		fluI = key.flutter / sr;
	}
	/// Before the head moves: the speed of this sample. False: the tape is at its end.
	bool move(double sr) {
		run += (1.f - run) * runC;
		key.phase[0] += wowI;
		key.phase[1] += fluI;
		key.phase[0] -= std::floor(key.phase[0]);
		key.phase[1] -= std::floor(key.phase[1]);
		// Wow up to 1.2 % (20 cents), flutter 0.3 %, 14 cents apart from key to key (est.).
		auto wave = [](double p) {  // a sine, near enough
			const double x = p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p;
			return x * (1.5 - 0.5 * x * x);
		};
		speed = run * (1.0 + amount * (0.012 * key.depth * wave(key.phase[0]) + 0.003 * wave(key.phase[1]) + 0.008 * key.detune));
		t += 1.0;
		played += run / sr;
		return played < len;
	}
	void head(float& l, float& r) {
		// The pad comes on with the speed; the end of the tape in 15 ms.
		const float left = static_cast<float>(len - played) / kLast;
		const float w = gain * run * (left < 1.f ? (left < 0.f ? 0.f : left) : 1.f);
		lp[0] += toneC * (l - lp[0]);
		lp[1] += toneC * (r - lp[1]);
		lp[2] += toneC * (lp[0] - lp[2]);
		lp[3] += toneC * (lp[1] - lp[3]);
		l = lp[2] * w;
		r = lp[3] * w;
	}
};

/// Where the tape of each key is: the spring needs its time.
struct Rack {
	struct Strip {
		int id = -1;
		double played = 0.0;
		int64_t at = 0;
	};
	Strip s[64];
	Strip* of(int id) {
		Strip* old = &s[0];
		for (Strip& x : s) {
			if (x.id == id)
				return &x;
			if (x.id < 0 || (old->id >= 0 && x.at < old->at))
				old = &x;
		}
		*old = Strip();
		old->id = id;
		return old;
	}
	double left(int id, int64_t now, double sr) {
		for (const Strip& x : s)
			if (x.id == id)
				return std::fmax(0.0, x.played - (now - x.at) / sr * kSpring);
		return 0.0;
	}
	void keep(int id, double played, int64_t now) {
		Strip* x = of(id);
		x->played = played;
		x->at = now;
	}
};

}  // namespace tape
