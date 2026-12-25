#pragma once
// (2026-11-19, REANALYSE4 console) What Push Core's panel needs to draw its
// mixer with faders and VU meters, and to move a fader with the mouse: the
// numbers only, no drawing (the drawing is the panel's: the agent `panneaux`,
// see RAPPORT_FIX6.md "To do at the merge"). Pure C++17, no Rack
// (tests/test_r4_console.cpp).
//
//   the fader    a channel's LEVEL param (0..1, gain = level^2: Core's law,
//                faderGain) along a track; marks at 0, -6, -12, -24 dB and
//                -inf; a drag of the mouse gives the level back.
//   the VU       core::Meter of the channel (peak * 0.2 per volt: 1.0 = 5 V),
//                in dBFS (10 V = 0 dBFS) from kVuFloorDb to kVuTopDb, a peak
//                hold (kHoldSeconds, then kFallDbPerSecond) and a clip lamp
//                (over 0 dBFS, lit kClipSeconds).
//   the pace     the meters move at kRefreshHz at most: the panel redraws
//                its meter layer that often, never its plate (GPU, `perf`).
#include <cmath>

namespace panelmix {

constexpr float kVuFloorDb = -60.f, kVuTopDb = 6.f;
constexpr float kHoldSeconds = 1.5f, kFallDbPerSecond = 20.f, kClipSeconds = 2.f;
constexpr float kRefreshHz = 30.f;
constexpr int kMarks = 5;
constexpr float kMarkDb[kMarks] = {0.f, -6.f, -12.f, -24.f, -200.f};  // the last one: -inf

/// The fader's place on its track (0 = bottom, 1 = top) for a LEVEL param.
inline float faderPos(float level) { return level < 0.f ? 0.f : (level > 1.f ? 1.f : level); }
/// The LEVEL param for a place on the track (the mouse).
inline float levelAt(float pos) { return faderPos(pos); }
/// The LEVEL that gives `db` (Core's law: gain = level^2).
inline float levelForDb(float db) { return db <= -120.f ? 0.f : std::sqrt(std::pow(10.f, db / 20.f)); }
/// The gain of a LEVEL in dB (-inf as -200).
inline float dbOfLevel(float level) {
	float g = level <= 0.f ? 0.f : level * level;
	return g <= 1e-10f ? -200.f : 20.f * std::log10(g);
}

/// A meter's value (core::Meter: peak * 0.2) in dBFS.
inline float vuDb(float meterValue) {
	float volts = meterValue * 5.f;
	return volts <= 1e-6f ? -200.f : 20.f * std::log10(volts / 10.f);
}
/// How much of the VU bar is lit for `db` (0..1, linear in dB).
inline float vuFill(float db) {
	float f = (db - kVuFloorDb) / (kVuTopDb - kVuFloorDb);
	return f < 0.f ? 0.f : (f > 1.f ? 1.f : f);
}
/// The colour zone of a place on the bar: 0 green (under -18), 1 amber (-18..0), 2 red (over 0 dBFS).
inline int vuZone(float db) { return db > 0.f ? 2 : (db > -18.f ? 1 : 0); }

/// A channel's peak hold and clip lamp, on the UI thread (dt: the frame).
struct Hold {
	float peakDb = -200.f, heldFor = 0.f, clipFor = 0.f;
	void step(float db, float dt) {
		if (db >= peakDb) {
			peakDb = db;
			heldFor = 0.f;
		}
		else if ((heldFor += dt) > kHoldSeconds)
			peakDb = std::fmax(db, peakDb - kFallDbPerSecond * dt);
		if (db > 0.f)
			clipFor = kClipSeconds;
		else if (clipFor > 0.f)
			clipFor = std::fmax(0.f, clipFor - dt);
	}
	bool clip() const { return clipFor > 0.f; }
};

/// The pace of the meters: true when the meter layer is due again.
struct Pace {
	float acc = 0.f;
	bool due(float dt) {
		acc += dt;
		if (acc < 1.f / kRefreshHz - 1e-4f)
			return false;
		acc = 0.f;
		return true;
	}
};

// (fusion 6) The panel's fader + VU layer of Push Core (PushCoreWidget's
// MixLayer): what is drawn on each channel row, in half pixels, so the layer
// knows when it has to be painted again (its framebuffer is redrawn only when
// a row changed, and no more than kRefreshHz times a second).

/// Rack's knob drag: KNOB_SENSITIVITY (Knob.cpp) x speed x range per pixel.
constexpr float kKnobSensitivity = 0.0015f;
/// The Knob speed that makes a drag across the track's `widthPx` the full travel.
inline float dragSpeed(float widthPx) { return widthPx > 0.f ? 1.f / (kKnobSensitivity * widthPx) : 1.f; }
/// Where mark `k` sits on a track `widthPx` wide (the fader's dB marks).
inline float markX(int k, float widthPx) { return widthPx * faderPos(levelForDb(kMarkDb[k])); }

/// One row as drawn (half pixels: no redraw for a change the eye cannot see).
struct Row {
	int fill = 0, peak = 0, thumb = 0, zone = 0;
	bool clip = false, lit = false;
	bool operator==(const Row& o) const {
		return fill == o.fill && peak == o.peak && thumb == o.thumb && zone == o.zone && clip == o.clip && lit == o.lit;
	}
	bool operator!=(const Row& o) const { return !(*this == o); }
};
/// The row of a channel: its LEVEL param, its meter (core::Meter value), its hold.
inline Row rowOf(float level, float meterValue, const Hold& hold, float widthPx, bool lit) {
	Row r;
	float db = vuDb(meterValue);
	r.fill = static_cast<int>(vuFill(db) * widthPx * 2.f);
	r.peak = hold.peakDb > kVuFloorDb ? static_cast<int>(vuFill(hold.peakDb) * widthPx * 2.f) : -1;
	r.thumb = static_cast<int>(faderPos(level) * widthPx * 2.f);
	r.zone = vuZone(db);
	r.clip = hold.clip();
	r.lit = lit;
	return r;
}

/// The layer of `N` rows: step it every frame with the values; true = paint again.
template <int N>
struct Layer {
	Row row[N];
	Hold hold[N];
	Pace pace;
	float since = 0.f;
	bool first = true;
	bool step(float dt, const float* level, const float* meterValue, const bool* lit, float widthPx) {
		since += dt;
		if (!pace.due(dt) && !first)
			return false;
		bool changed = first;
		first = false;
		for (int i = 0; i < N; i++) {
			hold[i].step(vuDb(meterValue[i]), since);
			Row r = rowOf(level[i], meterValue[i], hold[i], widthPx, lit[i]);
			if (r != row[i]) {
				row[i] = r;
				changed = true;
			}
		}
		since = 0.f;
		return changed;
	}
};

}  // namespace panelmix
