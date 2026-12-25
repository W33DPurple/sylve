#pragma once
// (2026-11-17, lot SONS3, agent effets) GRAINS: the sound resampled live into
// grains. The last 2.5 s run through a ring all the time; grains of SIZE (20
// .. 500 ms, Hann windows) are read from it at random places up to SPRAY (1 s)
// back, DENSITY of them a second (2 .. 60; SYNC: one on each 1/32 .. 1/4 of
// Core's clock instead), each at PITCH (-12 .. +12 semitones), some of them
// backwards (REVERSE: their chance), spread left and right (SPREAD). HOLD
// stops the ring: the grains play the sound held, as long as it is held (a
// pad of the steps, the MOD, an LFO hold it as the encoder does). Their level
// follows how many overlap: the cloud stays at the level of the sound.
// BRUME's freeze is BRUME's own and holds its drone; BOUNCE replays attacks:
// a cloud of grains on any machine was missing.
// Free of <rack.hpp>; allocates in setSampleRate() only.
#include "MultiDrive.hpp"  // sons3Knee

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace sons3 {

enum GrainKnob { GK_SIZE, GK_DENSITY, GK_PITCH, GK_SPRAY, GK_HOLD, GK_REVERSE, GK_SPREAD, GK_SYNC, kGrainKnobs };
constexpr int kPitchSteps = 25;
constexpr const char* kLabelsPitch25[kPitchSteps] = {"-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4",
                                                     "-3",  "-2",  "-1",  "0",  "+1", "+2", "+3", "+4", "+5",
                                                     "+6",  "+7",  "+8",  "+9", "+10", "+11", "+12"};
constexpr int kGrainSyncs = 5;
constexpr const char* kLabelsGrainSync[kGrainSyncs] = {"FREE", "1/32", "1/16", "1/8", "1/4"};
constexpr float kGrainSyncBeats[kGrainSyncs] = {0.f, 0.125f, 0.25f, 0.5f, 1.f};

struct Grains {
	static constexpr int kVoices = 24;
	struct Voice {
		bool on = false, rev = false;
		double start = 0.0;  // ring position of the grain's first sample
		float rate = 1.f;
		int len = 1, age = 0;
		float gl = 1.f, gr = 1.f;
	};
	std::vector<float> ring[2];
	int size = 0, w = 0;
	int filled = 0;  // (FIX2) samples written since the last reset (HOLD waits for enough)
	float sr = 48000.f;
	Voice v[kVoices];
	float untilNext = 0.f;
	double lastSlot = -1.0;
	uint32_t rng = 0x6A09E667u;

	/// Allocates: never on the audio thread.
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		size = static_cast<int>(2.5f * sr) + 16;
		for (auto& r : ring)
			r.assign(static_cast<size_t>(size), 0.f);
		reset();
	}
	void reset() {
		for (auto& r : ring)
			std::fill(r.begin(), r.end(), 0.f);
		w = 0;
		filled = 0;
		for (auto& x : v)
			x = Voice();
		untilNext = 0.f;
		lastSlot = -1.0;
	}
	float uni() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(rng >> 8) * (1.f / 16777216.f);
	}
	static float sizeSec(float v) { return 0.02f * std::pow(25.f, std::min(std::max(v, 0.f), 1.f)); }
	static float density(float v) { return 2.f * std::pow(30.f, std::min(std::max(v, 0.f), 1.f)); }

	void spawn(const float* q) {
		int slot = -1;
		for (int i = 0; i < kVoices; i++)
			if (!v[i].on) {
				slot = i;
				break;
			}
		if (slot < 0)
			return;
		Voice& g = v[slot];
		int st = std::min(std::max(static_cast<int>(std::lround(q[GK_PITCH])), 0), kPitchSteps - 1) - 12;
		g.rate = std::exp2(static_cast<float>(st) / 12.f);
		g.len = std::max(16, static_cast<int>(sizeSec(q[GK_SIZE]) * sr));
		g.rev = uni() < std::min(std::max(q[GK_REVERSE], 0.f), 1.f);
		float need = static_cast<float>(g.len) * g.rate + 64.f;  // what the grain reads, behind the write
		float spray = std::min(std::max(q[GK_SPRAY], 0.f), 1.f) * sr * uni();
		float back = std::min(need + spray, static_cast<float>(size) - 64.f);
		g.start = static_cast<double>(w) - back;
		while (g.start < 0.0)
			g.start += size;
		float sp = std::min(std::max(q[GK_SPREAD], 0.f), 1.f) * (2.f * uni() - 1.f);
		g.gl = std::sqrt(1.f - sp);
		g.gr = std::sqrt(1.f + sp);
		g.age = 0;
		g.on = true;
	}
	/// `beats` Core's clock (housefx::TempoClock::beats).
	void process(float& l, float& r, const float* q, double beats) {
		if (size <= 0)
			return;
		bool hold = q[GK_HOLD] > 0.5f;
		// (FIX2, re-analysis: a patch saved with HOLD on came back silent, it held an
		// empty ring) HOLD stops the ring only once it holds what the grains read:
		// their length at their pitch and SPRAY back.
		if (hold && filled < size) {
			int st = std::min(std::max(static_cast<int>(std::lround(q[GK_PITCH])), 0), kPitchSteps - 1) - 12;
			float need = sizeSec(q[GK_SIZE]) * sr * std::exp2(static_cast<float>(st) / 12.f) + std::min(std::max(q[GK_SPRAY], 0.f), 1.f) * sr + 64.f;
			if (static_cast<float>(filled) < std::min(need, static_cast<float>(size) - 64.f))
				hold = false;
		}
		if (!hold) {
			ring[0][static_cast<size_t>(w)] = l;
			ring[1][static_cast<size_t>(w)] = r;
			w = w + 1 >= size ? 0 : w + 1;
			if (filled < size)
				filled++;
		}
		int sync = std::min(std::max(static_cast<int>(std::lround(q[GK_SYNC])), 0), kGrainSyncs - 1);
		float sz = sizeSec(q[GK_SIZE]);
		float overlap;
		if (sync == 0) {
			float d = density(q[GK_DENSITY]);
			untilNext -= 1.f;
			if (untilNext <= 0.f) {
				spawn(q);
				untilNext = sr / d * (0.7f + 0.6f * uni());
			}
			overlap = d * sz;
		}
		else {
			double slot = std::floor(beats / kGrainSyncBeats[sync]);
			if (slot != lastSlot) {
				lastSlot = slot;
				spawn(q);
			}
			overlap = sz / std::max(1e-3f, kGrainSyncBeats[sync] * 0.5f);  // at 120 bpm
		}
		// (FIX2, re-analysis: SIZE or DENSITY at 0, SYNC 1/4: -6 to -8 dB) grains that
		// leave gaps between them are brought up to the cloud's level (up to +8 dB).
		float norm = 1.f / std::sqrt(0.375f * std::max(0.15f, std::min(1.f, overlap)) * std::max(1.f, overlap));
		float ol = 0.f, orr = 0.f;
		for (Voice& g : v) {
			if (!g.on)
				continue;
			float ph = static_cast<float>(g.age) / static_cast<float>(g.len);
			float win = 0.5f - 0.5f * std::cos(6.2831853f * ph);
			double off = static_cast<double>(g.rev ? g.len - g.age : g.age) * g.rate;
			double p = g.start + off;
			while (p >= size)
				p -= size;
			int i0 = static_cast<int>(p);
			float f = static_cast<float>(p - i0);
			int i1 = i0 + 1 >= size ? 0 : i0 + 1;
			float a = ring[0][static_cast<size_t>(i0)] + f * (ring[0][static_cast<size_t>(i1)] - ring[0][static_cast<size_t>(i0)]);
			float b = ring[1][static_cast<size_t>(i0)] + f * (ring[1][static_cast<size_t>(i1)] - ring[1][static_cast<size_t>(i0)]);
			ol += a * win * g.gl;
			orr += b * win * g.gr;
			if (++g.age >= g.len)
				g.on = false;
		}
		l = sons3Knee(ol * norm);
		r = sons3Knee(orr * norm);
	}
};

}  // namespace sons3
