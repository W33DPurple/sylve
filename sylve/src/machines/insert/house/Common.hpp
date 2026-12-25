#pragma once
// The house effects of the insert (core/Insert.hpp), 2026-11-02: what they
// share. Free of <rack.hpp> (tests/test_insert_house.cpp).
//
// Unlike insert/modfx/ these are not copies of a replica's engine: each one is
// a small piece of the house around engines that already run elsewhere in the
// plugin (the filters of RACINE, the Virus's filter and saturation, the
// Juno-106's chorus, the String Ensemble's, the Easel's springs, Data Bender's
// vinyl), plus what no replica has (a gate, a pump, a beat repeat, a shifter).
// Signals are Rack volts (+/-5 V a full voice), in and out. Nothing here
// allocates while a sample is processed: the buffers are sized by
// setSampleRate().
#include "../../../core/FastMathD.hpp"  // (lot 0812E) expF: the library's float, faster
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace housefx {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 2.f * kPi;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
/// 0..1 -> f0 .. f1, exponentially.
inline float expMap(float x, float f0, float f1) { return f0 * std::pow(f1 / f0, clampf(x, 0.f, 1.f)); }
/// A setting of 0..1 around its centre: -1..+1.
inline float bipolar(float v) { return 2.f * v - 1.f; }
/// A switch's position, as the state keeps it (a float).
inline int pos(float v, int n) {
	int i = static_cast<int>(std::lround(v));
	return i < 0 ? 0 : (i >= n ? n - 1 : i);
}
/// Coefficient of a one-pole lag of time constant `seconds`.
inline float lagCoef(float seconds, float sr) { return 1.f - fastd::expF(-1.f / (std::max(seconds, 1e-5f) * sr)); }

/// Cheap white noise, uniform in -1..1.
struct Noise {
	uint32_t state = 0x2545F491u;
	float next() {
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return static_cast<float>(static_cast<int32_t>(state)) * (1.f / 2147483648.f);
	}
	float uniform() { return 0.5f * next() + 0.5f; }
};

// --- tempo ------------------------------------------------------------------------------
/// The divisions of the synced settings, in quarter notes (one beat). The
/// same lists on every effect: the hand learns them once.
constexpr const char* kLabelsSync[] = {"1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
constexpr float kSyncBeats[8] = {0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f, 16.f, 32.f};
constexpr int kSyncCount = 8;

/// Where the music is, in beats: Push Core's clock when it runs (its tick,
/// 24 a beat, with the samples between two ticks counted at the tempo), a
/// clock of its own at the same tempo when it is stopped. Every synced effect
/// reads its phase from here, so a gate or a pump lands on the beat.
struct TempoClock {
	double beats = 0.0;
	int64_t lastTick = INT64_MIN;
	float bpm = 120.f;

	void reset() {
		beats = 0.0;
		lastTick = INT64_MIN;
	}
	/// One sample. `tick`: Core's (24 a beat), read only when `running`.
	void step(bool running, int64_t tick, float tempo, float sr) {
		bpm = tempo > 1.f && tempo < 1000.f ? tempo : 120.f;
		double inc = bpm / (60.0 * sr);
		if (running) {
			if (tick != lastTick) {
				// On Core's tick: exactly where it says.
				lastTick = tick;
				beats = static_cast<double>(tick) / 24.0;
				return;
			}
			// Between two ticks, never beyond the next one.
			double cap = static_cast<double>(tick + 1) / 24.0;
			beats = std::min(beats + inc, cap - 1e-9);
			return;
		}
		lastTick = INT64_MIN;
		beats += inc;
		if (beats > 1e9)
			beats = 0.0;
	}
	/// The phase 0..1 in a cycle of `cycleBeats`, moved by `offset` (0..1).
	float phase(float cycleBeats, float offset = 0.f) const {
		double p = beats / std::max(1e-3f, cycleBeats) + offset;
		return static_cast<float>(p - std::floor(p));
	}
	/// Seconds of `b` beats at the tempo.
	float seconds(float b) const { return b * 60.f / bpm; }
};

// --- the LFO shapes -----------------------------------------------------------------------
constexpr const char* kLabelsWave[] = {"SINE", "TRI", "SAW", "RAMP", "SQUARE", "S&H"};
enum Wave { W_SINE, W_TRI, W_SAW, W_RAMP, W_SQUARE, W_SH, kWaves };

/// A synced LFO: its phase from the clock; S&H takes a new value at each turn.
struct SyncLfo {
	float last = 0.f, held = 0.f;
	Noise rng;
	void reset() { last = held = 0.f; }
	/// -1..1.
	float value(float phase, int wave) {
		if (phase < last)
			held = rng.next();
		last = phase;
		switch (wave) {
			case W_TRI: return phase < 0.5f ? 4.f * phase - 1.f : 3.f - 4.f * phase;
			case W_SAW: return 1.f - 2.f * phase;
			case W_RAMP: return 2.f * phase - 1.f;
			case W_SQUARE: return phase < 0.5f ? 1.f : -1.f;
			case W_SH: return held;
			default: return std::sin(kTwoPi * phase);
		}
	}
};

// --- small filters ---------------------------------------------------------------------------
/// One pole, its integrator solved without a delay [Zavalishin].
struct OnePole {
	float s = 0.f, G = 1.f;
	void set(float hz, float sr) {
		float g = std::tan(kPi * clampf(hz, 1.f, 0.45f * sr) / sr);
		G = g / (1.f + g);
	}
	float lp(float x) {
		float v = (x - s) * G;
		float y = v + s;
		s = y + v;
		return y;
	}
	float hp(float x) { return x - lp(x); }
	void reset() { s = 0.f; }
};

/// What follows a signal's level (volts, peak): fast up, slower down.
struct Follower {
	float env = 0.f, up = 1.f, down = 1.f;
	void set(float attackS, float releaseS, float sr) {
		up = lagCoef(attackS, sr);
		down = lagCoef(releaseS, sr);
	}
	float process(float x) {
		float a = std::fabs(x);
		env += (a > env ? up : down) * (a - env);
		return env;
	}
	void reset() { env = 0.f; }
};

/// A line of a fixed size (a power of two), read between samples.
template <int N>
struct FixedLine {
	static_assert((N & (N - 1)) == 0, "a power of two");
	float buf[N] = {};
	int w = 0;
	void reset() {
		std::fill(buf, buf + N, 0.f);
		w = 0;
	}
	void push(float x) {
		buf[w] = x;
		w = (w + 1) & (N - 1);
	}
	/// `d` samples ago (1 = the last one pushed), 1 .. N - 2.
	float read(float d) const {
		d = clampf(d, 1.f, static_cast<float>(N - 2));
		float p = static_cast<float>(w) - d;
		int i = static_cast<int>(std::floor(p));
		float f = p - static_cast<float>(i);
		float a = buf[i & (N - 1)], b = buf[(i + 1) & (N - 1)];
		return a + (b - a) * f;
	}
};

/// A 90 degree pair over the audio band: two chains of four all-passes (the
/// coefficients of O. Niemitalo's "Hilbert transform" IIR design), the second
/// a sample late. re and im are the two halves of an analytic signal from
/// about 20 Hz to 20 kHz at 44.1 or 48 kHz.
struct Hilbert {
	struct Ap {
		float a = 0.f, x1 = 0.f, x2 = 0.f, y1 = 0.f, y2 = 0.f;
		float process(float x) {
			float y = a * (x + y2) - x2;
			x2 = x1;
			x1 = x;
			y2 = y1;
			y1 = y;
			return y;
		}
	};
	Ap re[4], im[4];
	float imDelay = 0.f;
	Hilbert() {
		static const float ka[4] = {0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f};
		static const float kb[4] = {0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f};
		for (int i = 0; i < 4; i++) {
			re[i].a = ka[i] * ka[i];
			im[i].a = kb[i] * kb[i];
		}
	}
	void reset() {
		for (int i = 0; i < 4; i++) {
			re[i].x1 = re[i].x2 = re[i].y1 = re[i].y2 = 0.f;
			im[i].x1 = im[i].x2 = im[i].y1 = im[i].y2 = 0.f;
		}
		imDelay = 0.f;
	}
	void process(float x, float& outRe, float& outIm) {
		float a = x, b = x;
		for (int i = 0; i < 4; i++) {
			a = re[i].process(a);
			b = im[i].process(b);
		}
		outRe = imDelay;  // the first chain a sample late, as in the design
		imDelay = a;
		outIm = b;
	}
};

/// A soft ceiling for what feeds back (volts).
inline float softLimit(float x, float ceiling) { return ceiling * std::tanh(x / ceiling); }

}  // namespace housefx
