#pragma once
// (2026-11-19, FIX5, agent core: reanalysis 3) Three inserts the inventory of
// SONS4 (MANQUES.md) still listed as missing, appended after the Sync Delays
// in two families (core/Insert.hpp):
//   Fuzz & Gate  FUZZ      Big Muff, Fuzz Face, Octavia, a starved fuzz (Fuzz.hpp)
//                HARDGATE  a noise gate / expander: gated reverbs, clean gaps (HardGate.hpp)
//   Glitch       SHUFFLE   the slices of the grid replayed out of order (Shuffle.hpp)
// Each is made on the UI thread the first time it is wanted (as SONS4's) and
// kept until the insert goes; until then the insert stays dry (a frame). One
// object holds the three, so that core::Insert names them in a few lines. Their
// settings: the macro FIX5_INSERT_SPECS at the end (keys saved by text).
// Free of <rack.hpp>.
#include "Fuzz.hpp"
#include "HardGate.hpp"
#include "Shuffle.hpp"

namespace fix5 {

enum InsertPlace { F5_FUZZ, F5_HARDGATE, F5_SHUFFLE, kF5Fx };

struct InsertFx {
	sons4::Lazy<Fuzz> fuzz;
	sons4::Lazy<HardGate> gate;
	sons4::Lazy<Shuffle> shuffle;

	template <class F>
	void each(F f) {
		f(F5_FUZZ, fuzz);
		f(F5_HARDGATE, gate);
		f(F5_SHUFFLE, shuffle);
	}
	void serviceUi(int chosen, int asked, float sr) {
		each([&](int p, auto& z) { z.service(chosen == p || asked == p, sr); });
	}
	bool ready(int p) {
		bool ok = true;
		each([&](int q, auto& z) {
			if (q == p)
				ok = z.take();
		});
		return ok;
	}
	void setSampleRate(float sr) {
		each([&](int, auto& z) {
			if (z.audio)
				z.audio->setSampleRate(sr);
		});
	}
	void reset(int p) {
		each([&](int q, auto& z) {
			if ((q == p || p < 0) && z.audio)
				z.audio->reset();
		});
	}
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		switch (p) {
			case F5_FUZZ:
				if (fuzz.audio)
					fuzz.audio->process(l, r, q, mono);
				break;
			case F5_HARDGATE:
				if (gate.audio)
					gate.audio->process(l, r, q, mono);
				break;
			case F5_SHUFFLE:
				if (shuffle.audio)
					shuffle.audio->process(l, r, q, mono, c);
				break;
			default: break;
		}
	}
};

/// Seconds of nothing in and out before place `p` may sleep: SHUFFLE plays
/// back its memory (4 s); the others at once.
inline float idleSeconds(int p) { return p == F5_SHUFFLE ? kShuffleSeconds + 0.2f : 0.05f; }
/// How far over what comes in the wet side may go: FUZZ +9 dB as the 808 (a
/// fuzz is louder than what feeds it), SHUFFLE never held (what came, at its
/// level), HARDGATE unity at most.
inline float allow(int p) { return p == F5_FUZZ ? 2.818f : (p == F5_SHUFFLE ? 0.f : 2.f); }

}  // namespace fix5

/// The three entries of core::kInsertSpecs (expanded there, after SONS4's).
#define FIX5_INSERT_SPECS                                                                                       \
	{"FUZZ", "FUZZ", "Fuzz (Big Muff, Fuzz Face, Octavia, starved)", IFAM_FUZZGATE, 5,                          \
	 {{"MODEL", "MODEL", 0.f, fix5::kFuzzModels, fix5::kLabelsFuzzModel},                                       \
	  {"FUZZ", "FUZZ", 0.6f, 0, nullptr},                                                                       \
	  {"TONE", "TONE", 0.5f, 0, nullptr},                                                                       \
	  {"BIAS", "BIAS", 0.f, 0, nullptr},                                                                        \
	  {"LEVEL", "LEVEL", 0.75f, 0, nullptr}},                                                                   \
	 {0, 1, 2, 3, 4}},                                                                                          \
	{"HARDGATE", "HARDGATE", "Noise Gate / Expander (hold, range: gated sounds)", IFAM_FUZZGATE, 6,              \
	 {{"THRESH", "THRESH", 0.5f, 0, nullptr},                                                                   \
	  {"RANGE", "RANGE", 1.f, 0, nullptr},                                                                      \
	  {"ATTACK", "ATTACK", 0.25f, 0, nullptr},                                                                  \
	  {"HOLD", "HOLD", 0.1f, 0, nullptr},                                                                       \
	  {"RELEASE", "RELEASE", 0.4f, 0, nullptr},                                                                 \
	  {"SCHP", "SC HP", 0.f, fix5::kGateScHps, fix5::kLabelsGateScHp}},                                         \
	 {0, 1, 3, 4, 2}},                                                                                          \
	{"SHUFFLE", "SHUFFLE", "Shuffle (slices replayed out of order)", IFAM_GLITCH, 7,                            \
	 {{"GRID", "GRID", 1.f, fix5::kShuffleGrids, fix5::kLabelsShuffleGrid},                                     \
	  {"CHANCE", "CHANCE", 0.4f, 0, nullptr},                                                                   \
	  {"REVERSE", "REVERSE", 0.25f, 0, nullptr},                                                                \
	  {"PITCH", "PITCH", 0.1f, 0, nullptr},                                                                     \
	  {"MEMORY", "MEMORY", 2.f, fix5::kShuffleMemories, fix5::kLabelsShuffleMemory},                            \
	  {"GATE", "GATE", 1.f, 0, nullptr},                                                                        \
	  {"LOCK", "LOCK", 0.f, 2, fix5::kLabelsShuffleLock}},                                                      \
	 {0, 1, 2, 3, 4}}
