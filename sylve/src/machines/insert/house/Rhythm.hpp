#pragma once
// The rhythm effects of the insert (2026-11-02): GATE (a trance gate), PUMP
// (the side-chain pump without a side chain), REPEAT (a beat repeat). All
// three read the tempo and the beat from the TempoClock (Common.hpp): on
// Push Core's clock when it runs, they land on its beat. Free of <rack.hpp>.
#include "Common.hpp"

#include <vector>

namespace housefx {

// --- GATE --------------------------------------------------------------------------------
/// Sixteen steps a pattern, the first step the highest bit.
constexpr const char* kLabelsGatePattern[] = {"ALL", "HALF", "OFFBEAT", "3-3-2", "CLAVE", "TRANCE1", "TRANCE2",
                                              "SKIP", "GALLOP", "STUTTER", "BUILD", "DOTTED", "SPARSE", "RANDOM"};
constexpr int kGatePatterns = 14;
constexpr uint16_t kGateBits[kGatePatterns] = {0xFFFF, 0xAAAA, 0x5555, 0x9292, 0x9228, 0xB6DB, 0xEEAD,
                                              0xDDDD, 0xBBBB, 0xF0A8, 0x88AF, 0x9249, 0x8084, 0};
constexpr const char* kLabelsGateRate[] = {"1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4"};
constexpr float kGateRateBeats[6] = {0.125f, 1.f / 6.f, 0.25f, 1.f / 3.f, 0.5f, 1.f};

/// The sound chopped by a pattern of sixteen steps at RATE: each step that is
/// on opens the gate for LENGTH of the step; DEPTH is how far it closes, SMOOTH
/// how soft its edges are (0.5 to 20 ms). RANDOM throws each step anew.
struct Gate {
	float gain = 1.f, sr = 48000.f, coef = 1.f, atSmooth = -1.f;
	int64_t lastStep = -1;
	bool randomOn = true;
	Noise rng;
	void setSampleRate(float rate) {
		sr = rate;
		atSmooth = -1.f;
	}
	void reset() {
		gain = 1.f;
		lastStep = -1;
	}
	/// The gain now (0..1). q: PATTERN, RATE, DEPTH, LENGTH, SMOOTH.
	float process(const float* q, const TempoClock& clock) {
		if (q[4] != atSmooth) {
			atSmooth = q[4];
			coef = lagCoef(expMap(q[4], 0.0005f, 0.02f), sr);
		}
		float stepBeats = kGateRateBeats[pos(q[1], 6)];
		double s = clock.beats / stepBeats;
		int64_t step = static_cast<int64_t>(std::floor(s));
		float inStep = static_cast<float>(s - std::floor(s));
		int pat = pos(q[0], kGatePatterns);
		if (step != lastStep) {
			lastStep = step;
			randomOn = rng.uniform() < 0.6f;
		}
		int i = static_cast<int>(((step % 16) + 16) % 16);
		bool on = pat == kGatePatterns - 1 ? randomOn : ((kGateBits[pat] >> (15 - i)) & 1) != 0;
		bool open = on && inStep < 0.05f + 0.95f * q[3];
		float target = open ? 1.f : 1.f - q[2];
		gain += coef * (target - gain);
		return gain;
	}
};

// --- PUMP -----------------------------------------------------------------------------------
constexpr const char* kLabelsPumpRate[] = {"1/16", "1/8", "1/4", "1/2", "1 BAR"};
constexpr float kPumpBeats[5] = {0.25f, 0.5f, 1.f, 2.f, 4.f};

/// The pump of a kick in a compressor's side chain, from the tempo: at each
/// RATE the level drops by DEPTH and comes back over RELEASE of the cycle,
/// along CURVE (left: back at once then slow, right: slow then at once);
/// OFFSET moves the dip off the beat.
struct Pump {
	float gain = 1.f, coef = 1.f;
	void setSampleRate(float sr) { coef = lagCoef(0.001f, sr); }
	void reset() { gain = 1.f; }
	/// The gain now. q: RATE, DEPTH, RELEASE, CURVE, OFFSET.
	float process(const float* q, const TempoClock& clock) {
		float ph = clock.phase(kPumpBeats[pos(q[0], 5)], -q[4]);
		float rel = 0.1f + 0.9f * q[2];
		float x = std::min(1.f, ph / rel);
		float shape = std::pow(x, std::exp2(3.f * bipolar(q[3])));
		float target = 1.f - q[1] * (1.f - shape);
		gain += coef * (target - gain);
		return gain;
	}
};

// --- REPEAT ---------------------------------------------------------------------------------
constexpr const char* kLabelsGrid[] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/64"};
constexpr float kGridBeats[7] = {1.f, 0.5f, 1.f / 3.f, 0.25f, 1.f / 6.f, 0.125f, 0.0625f};
constexpr const char* kLabelsInterval[] = {"1/4", "1/2", "1 BAR", "2 BARS", "4 BARS"};
constexpr float kIntervalBeats[5] = {1.f, 2.f, 4.f, 8.f, 16.f};

/// A beat repeat: once every INTERVAL (if CHANCE says so), from OFFSET on, a
/// slice of GRID is taken as it plays and then played again and again until
/// GATE of the interval is over; each repeat DECAY quieter and PITCH lower
/// (read slower, as a sampler would). The slice is at most a second long
/// (a quarter note at 60 bpm): the line is made with the insert's big engines.
struct Repeat {
	std::vector<float> buf[2];
	int size = 0;
	float sr = 48000.f;
	bool active = false, inRegion = false;
	int64_t lastCycle = INT64_MIN;
	int n = 0, len = 1;
	Noise rng;

	/// Allocates: never on the audio thread.
	void setSampleRate(float rate) {
		sr = rate;
		size = static_cast<int>(rate) + 8;
		buf[0].assign(static_cast<size_t>(size), 0.f);
		buf[1].assign(static_cast<size_t>(size), 0.f);
		reset();
	}
	void reset() {
		active = inRegion = false;
		lastCycle = INT64_MIN;
		n = 0;
	}
	/// q: GRID, INTERVAL, OFFSET, GATE, CHANCE, DECAY, PITCH.
	void process(float& l, float& r, const float* q, const TempoClock& clock) {
		if (!size)
			return;
		float interval = kIntervalBeats[pos(q[1], 5)];
		float grid = std::min(kGridBeats[pos(q[0], 7)], interval);
		double c = clock.beats / interval;
		int64_t cycle = static_cast<int64_t>(std::floor(c));
		float at = static_cast<float>(c - std::floor(c)) * interval;  // beats into the interval
		if (cycle != lastCycle) {
			lastCycle = cycle;
			active = rng.uniform() < q[4] || q[4] >= 0.999f;
		}
		// OFFSET on the grid; GATE at least one slice and two of them to be heard.
		float start = std::floor(q[2] * interval / grid + 1e-4f) * grid;
		start = std::min(start, interval - grid);
		float length = std::max(2.f * grid, q[3] * interval);
		bool in = active && at >= start && at < start + length;
		if (in && !inRegion) {
			n = 0;
			len = std::max(16, std::min(size - 2, static_cast<int>(clock.seconds(grid) * sr)));
		}
		inRegion = in;
		if (!in)
			return;
		if (n < len) {
			// The slice, taken as it plays.
			buf[0][static_cast<size_t>(n)] = l;
			buf[1][static_cast<size_t>(n)] = r;
			n++;
			return;
		}
		int k = n - len;
		int again = k / len + 1;
		int within = k % len;
		n++;
		if (n > 1000000000)
			n = len;
		// PITCH: up to an octave lower at each repeat, four octaves at most.
		float speed = std::exp2(-std::min(4.f, q[6] * static_cast<float>(again)));
		float p = static_cast<float>(within) * speed;
		int i = static_cast<int>(p);
		float f = p - static_cast<float>(i);
		int j = std::min(i + 1, len - 1);
		float gain = std::pow(1.f - 0.9f * q[5], static_cast<float>(again));
		// 2 ms edges on each repeat: no click where the slice is joined.
		float edge = 0.002f * sr;
		float w = std::min(1.f, std::min(static_cast<float>(within) / edge, static_cast<float>(len - within) / edge));
		gain *= w;
		l = gain * (buf[0][static_cast<size_t>(i)] + f * (buf[0][static_cast<size_t>(j)] - buf[0][static_cast<size_t>(i)]));
		r = gain * (buf[1][static_cast<size_t>(i)] + f * (buf[1][static_cast<size_t>(j)] - buf[1][static_cast<size_t>(i)]));
	}
};

}  // namespace housefx
