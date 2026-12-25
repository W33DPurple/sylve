#pragma once
// (2026-12-25, lot 2412 moteurs 5) What the computer-sound engines of this folder share:
// CANOPEE's DIGITAL plays them all, RACINE and SPORE some as bodies. Each is one voice,
// without its filter nor its envelopes:
//   reset()          a note from rest
//   slow(const In&)  every 16 samples, its settings and the pitch
//   next(a)          a sample, near +-1; `a` the level of the note now, 0..1: a chip that
//                    counts its volume in steps bends by it (the caller multiplies by a)
// The chips are heard as steps between levels; each step is placed between two samples and
// band-limited (Edge). No ROM, no sample: what is read is computed here. Pure C++17, no Rack
// header, nothing allocated; the tables once, by the first engine (the UI thread).
#include "../../racine/BasseParts.hpp"

namespace puces {

using racine::basse::clamp;
using racine::basse::clamp01;
using racine::basse::Dc;
using racine::basse::Edge;
using racine::basse::exp2;
using racine::basse::Noise;
using racine::basse::sat;
using racine::basse::sine;

constexpr int kOwn = 7;  // the settings of an engine

struct In {
	float sr = 48000.f, hz = 261.6256f, inc = 0.005f;  // the note, its cycles a sample
	const float* q = nullptr;                          // its settings, 0..1 or whole positions
	float tone = 0.f;                                  // an envelope and an LFO on its main setting, -1..1
	float bpm = 120.f;
};

inline int pos(float x, int top) {
	const int i = static_cast<int>(x + 0.5f);
	return i < 0 ? 0 : (i > top ? top : i);
}
/// The smaller of two waits.
inline float sooner(float a, float b) { return a < b ? a : b; }
/// The time to the next whole number of a phase that runs at `inc` a sample.
inline float until(float phase, float inc) { return inc > 1e-9f ? (1.f - phase) / inc : 1e9f; }

/// A volume register: `steps` levels; what the caller's own multiplication then gives.
inline float stepped(float a, float steps) {
	if (a < 1e-4f)
		return 1.f;
	const float q = std::floor(a * steps + 0.5f) / steps;
	return q / a;
}

}  // namespace puces
