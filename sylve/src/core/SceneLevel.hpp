#pragma once
// (r4, live) THE LEVEL OF A SCENE KEPT BY GEN AND MUTATE. Pure C++17, no Rack
// dependency (tests/test_r4_scene_level.cpp).
//
// A liver plays scene after scene and varies them as he goes: GEN, MUTATE,
// back to the anchor. Each of these rewrites the notes or the steps of the
// scene that plays, and the scene came out louder or softer than it was: in an
// hour of simulated set (tests/test_r4_live_set.cpp) the scenes of FORÊT had
// drifted up to 11 dB RMS apart, and every jump of more than 6 dB between two
// bars fell on a change of scene. The character is the pattern's and the
// sound's; the level is the liver's: it should stay where he left it.
//
// The machine estimates the energy of what the scene plays (its own way: the
// hits of a drum machine by what each track gives a hit, the notes of a
// melodic machine by their length and velocity) before and after the gesture;
// the scene's trim takes the difference back, at most kStepDb a gesture and
// kRangeDb in all (a gesture that empties a scene is not made up for). The
// machine multiplies its mix by gain(scene) (smoothed as its master is), so
// the trim follows the scene: another scene has its own. Undo, scene copy and
// clear go with the machine's state (db[] is plain data). A patch of before
// has no trims: 0 dB everywhere, the sound of before to the sample.
// Text in the patch: write() / read(), one number a scene in dB.
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace core {

struct SceneLevel {
	static constexpr int kMax = 32;  // (patterns32) a machine keeps 32 scenes
	static constexpr float kStepDb = 6.f;   // a gesture moves the trim by this much at most
	static constexpr float kRangeDb = 6.f;  // a scene's trim stays within +-
	static constexpr float kDeadDb = 0.25f; // a change smaller than this is not worth a move
	/// The share of the estimated change taken back: an estimate adds the
	/// hits, and dense hits cut each other's tails (FORÊT's estimate read 1.3 to
	/// 1.5 times what the output did: tests/test_r4_scene_level.cpp).
	float amount = 0.7f;
	float db[kMax] = {};

	static float gainOfDb(float d) { return d == 0.f ? 1.f : std::pow(10.f, d / 20.f); }
	float gain(int s) const { return s >= 0 && s < kMax ? gainOfDb(db[s]) : 1.f; }
	/// A GEN / MUTATE changed the energy of scene `s` (any unit, the same
	/// before and after) from `before` to `after`: its trim takes it back. A
	/// side not known (<= 0, or not finite: an empty scene, a machine that never
	/// played) moves nothing. Returns the change in dB.
	float keep(int s, double before, double after) {
		if (s < 0 || s >= kMax || !(before > 0.0) || !(after > 0.0) || !std::isfinite(before) || !std::isfinite(after))
			return 0.f;
		float d = amount * static_cast<float>(10.0 * std::log10(before / after));
		d = d < -kStepDb ? -kStepDb : (d > kStepDb ? kStepDb : d);
		if (std::fabs(d) < kDeadDb)
			return 0.f;
		float n = db[s] + d;
		n = n < -kRangeDb ? -kRangeDb : (n > kRangeDb ? kRangeDb : n);
		float moved = n - db[s];
		db[s] = n;
		return moved;
	}
	void clear(int s) {
		if (s >= 0 && s < kMax)
			db[s] = 0.f;
	}
	void clearAll() {
		for (float& d : db)
			d = 0.f;
	}
	void copy(int from, int to) {
		if (from >= 0 && from < kMax && to >= 0 && to < kMax)
			db[to] = db[from];
	}
	bool any() const {
		for (float d : db)
			if (d != 0.f)
				return true;
		return false;
	}
	/// "0 1.5 -2 ..." (`n` scenes), for the patch.
	void write(char* out, size_t size, int n) const {
		size_t at = 0;
		if (size)
			out[0] = 0;
		for (int s = 0; s < n && s < kMax && at + 1 < size; s++) {
			int w = std::snprintf(out + at, size - at, s ? " %.3g" : "%.3g", static_cast<double>(db[s]));
			if (w < 0)
				break;
			at += static_cast<size_t>(w);
		}
	}
	/// And back; what is missing or not a number stays 0 dB.
	void read(const char* text) {
		clearAll();
		if (!text)
			return;
		const char* p = text;
		for (int s = 0; s < kMax && *p; s++) {
			char* end = nullptr;
			double v = std::strtod(p, &end);
			if (end == p)
				break;
			if (std::isfinite(v))
				db[s] = static_cast<float>(v < -kRangeDb ? -kRangeDb : (v > kRangeDb ? kRangeDb : v));
			p = end;
		}
	}
};

}  // namespace core
