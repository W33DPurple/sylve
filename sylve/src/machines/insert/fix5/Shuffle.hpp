#pragma once
// (2026-11-19, FIX5, agent core) SHUFFLE: the sound cut on Core's grid and
// played back out of order, the glitch of IDM, breakcore, jungle edits and
// glitch-hop. It always records what comes in (up to 4 s back); at each slice
// of GRID (1/32 .. 1/4) a CHANCE says if the slice is replaced by one of the
// slices of the last MEMORY (1 beat .. 2 bars), which then may play backwards
// (REVERSE, a chance) or an octave up / down (PITCH, a chance: up repeats the
// slice twice, down plays its first half). GATE shortens what a replaced slice
// plays (a stutter with gaps). LOCK ON: the same choices every bar (the slice
// number of the bar seeds them): a shuffled loop that repeats; OFF: new every
// time. 2 ms edges where a slice is joined: no click. What is not replaced is
// the sound as it came (no latency). Free of <rack.hpp>; allocates only in
// setSampleRate() (the UI thread, or a rate change, as the house's Big).
#include "../sons4/Kit4.hpp"

#include <vector>

namespace fix5 {

enum ShuffleKnob { SH_GRID, SH_CHANCE, SH_REVERSE, SH_PITCH, SH_MEMORY, SH_GATE, SH_LOCK, kShuffleKnobs };
constexpr int kShuffleGrids = 4;
constexpr float kShuffleGridBeats[kShuffleGrids] = {0.125f, 0.25f, 0.5f, 1.f};
constexpr const char* kLabelsShuffleGrid[kShuffleGrids] = {"1/32", "1/16", "1/8", "1/4"};
constexpr int kShuffleMemories = 4;
constexpr float kShuffleMemoryBeats[kShuffleMemories] = {1.f, 2.f, 4.f, 8.f};
constexpr const char* kLabelsShuffleMemory[kShuffleMemories] = {"1 BEAT", "2 BEATS", "1 BAR", "2 BARS"};
constexpr const char* kLabelsShuffleLock[2] = {"OFF", "ON"};
constexpr float kShuffleSeconds = 4.f;  // the memory: 2 bars at 120 BPM

struct Shuffle {
	float sr = 48000.f;
	std::vector<float> buf[2];
	int size = 0;
	int64_t w = 0;              // samples written so far
	int64_t sliceIdx = INT64_MIN;
	int64_t sliceStart = 0;     // the sample the slice began on
	int sliceLen = 1;
	bool replaced = false, rev = false;
	int speed = 0;              // -1 down, 0, +1 up
	int64_t src = 0;            // the source slice's first sample
	float mixNow = 0.f;         // 0 dry .. 1 the replacement (the edges)
	float edgeStep = 0.01f;
	sons4::Noise rng{0x51F15EEDu};

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		size = static_cast<int>(kShuffleSeconds * sr) + 16;
		buf[0].assign(static_cast<size_t>(size), 0.f);
		buf[1].assign(static_cast<size_t>(size), 0.f);
		edgeStep = 1.f / (0.002f * sr);
		reset();
	}
	void reset() {
		for (auto& b : buf)
			std::fill(b.begin(), b.end(), 0.f);
		w = 0;
		sliceIdx = INT64_MIN;
		replaced = false;
		mixNow = 0.f;
	}
	/// Deterministic for a bar's slice when LOCK: a hash of the slice's place.
	static uint32_t hash(uint32_t x) {
		x ^= x >> 16;
		x *= 0x7feb352du;
		x ^= x >> 15;
		x *= 0x846ca68bu;
		x ^= x >> 16;
		return x;
	}
	float read(int c, double at) const {
		// `at` an absolute sample (fractional), within the memory
		int64_t i = static_cast<int64_t>(std::floor(at));
		float f = static_cast<float>(at - static_cast<double>(i));
		int a = static_cast<int>(((i % size) + size) % size);
		int b = a + 1 >= size ? 0 : a + 1;
		const std::vector<float>& v = buf[c];
		return v[static_cast<size_t>(a)] + f * (v[static_cast<size_t>(b)] - v[static_cast<size_t>(a)]);
	}
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		if (!size)
			return;
		const float inL = l, inR = mono ? l : r;
		buf[0][static_cast<size_t>(w % size)] = inL;
		buf[1][static_cast<size_t>(w % size)] = inR;
		float grid = kShuffleGridBeats[sons4::pos(q[SH_GRID], kShuffleGrids)];
		int64_t idx = static_cast<int64_t>(std::floor(c.beats / grid));
		if (idx != sliceIdx) {
			sliceIdx = idx;
			sliceStart = w;
			float bpm = c.bpm > 1.f ? c.bpm : 120.f;
			sliceLen = std::max(32, static_cast<int>(grid * 60.f / bpm * sr));
			int memSlices = static_cast<int>(kShuffleMemoryBeats[sons4::pos(q[SH_MEMORY], kShuffleMemories)] / grid);
			// never further back than the memory holds (a slow tempo)
			memSlices = std::min(memSlices, (size - 2 * sliceLen) / std::max(sliceLen, 1));
			bool lock = q[SH_LOCK] > 0.5f;
			auto roll = [&](uint32_t salt) {
				if (lock) {
					int perBar = std::max(1, static_cast<int>(4.f / grid));
					uint32_t inBar = static_cast<uint32_t>(((idx % perBar) + perBar) % perBar);
					return static_cast<float>(hash(inBar * 2654435761u + salt) & 0xFFFFFF) / 16777216.f;
				}
				return rng.uniform();
			};
			float chance = sons4::clamp01(q[SH_CHANCE]);
			replaced = memSlices >= 1 && w >= static_cast<int64_t>(sliceLen) && roll(1u) < chance;
			if (replaced) {
				int k = 1 + static_cast<int>(roll(2u) * static_cast<float>(memSlices));
				k = std::min(k, memSlices);
				// never before what was recorded
				while (k > 1 && sliceStart - static_cast<int64_t>(k) * sliceLen < 0)
					k--;
				src = sliceStart - static_cast<int64_t>(k) * sliceLen;
				rev = roll(3u) < sons4::clamp01(q[SH_REVERSE]);
				speed = roll(4u) < sons4::clamp01(q[SH_PITCH]) ? (roll(5u) < 0.5f ? 1 : -1) : 0;
			}
		}
		int n = static_cast<int>(w - sliceStart);
		w++;
		// GATE: the part of a replaced slice that plays (100 %: all of it)
		float gate = 0.25f + 0.75f * sons4::clamp01(q[SH_GATE]);
		int playLen = std::max(16, static_cast<int>(gate * static_cast<float>(sliceLen)));
		bool want = replaced && n < sliceLen;
		float target = want ? 1.f : 0.f;
		// the edges: down 2 ms before the slice ends, so the next one starts clean
		if (want && sliceLen - n < static_cast<int>(1.f / edgeStep))
			target = 0.f;
		mixNow += mixNow < target ? std::min(edgeStep, target - mixNow) : -std::min(edgeStep, mixNow - target);
		if (mixNow <= 0.f && !want)
			return;  // the sound as it came
		float ol = 0.f, orr = 0.f;
		if (n < playLen) {
			double p = speed > 0 ? static_cast<double>((2 * n) % sliceLen) : (speed < 0 ? 0.5 * n : static_cast<double>(n));
			double at = rev ? static_cast<double>(sliceLen - 1) - p : p;
			ol = read(0, static_cast<double>(src) + at);
			orr = read(1, static_cast<double>(src) + at);
			// the gate's own edge (2 ms before playLen)
			float e = std::min(1.f, static_cast<float>(playLen - n) * edgeStep);
			ol *= e;
			orr *= e;
		}
		l = inL + mixNow * (ol - inL);
		r = inR + mixNow * (orr - inR);
	}
};

}  // namespace fix5
