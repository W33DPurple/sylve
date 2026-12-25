#pragma once
// WAVE 3 (2026-11-05), zone SCENES: a rack scene carries a key and a tempo.
// Pure C++17, no Rack dependency, nothing allocated (tests/test_scenes_v3.cpp).
//
//   SceneMood   what a rack scene asks of the whole rack when it lands: a key
//               (KEEP, or a root and a mood) and a tempo (KEEP, or a BPM) with
//               the RAMP that goes there (at once, or over 1 ... 32 bars).
//               KEEP everywhere by default: a scene of an old patch changes
//               neither the key nor the tempo. Part of session::SceneMap (its
//               Undo, Duplicate + scene + scene, Delete + scene, the patch:
//               "sceneMoods").
//   TempoRamp   the tempo glides tick by tick from where it was to the scene's
//               BPM over its RAMP (a tick is a 96th of a bar whatever the tempo:
//               a ramp of 16 bars lasts 16 bars). The hand on Tempo, Tap, an
//               external clock or Stop end it.
//   MoodPage    Push Core's page "KEY & TEMPO" of a scene: on the Session page,
//               a scene button held + Scales. Encoder 1 ROOT, 2 MOOD, 3 TEMPO,
//               4 RAMP; Delete held + an encoder (touch or turn) = back to KEEP.
//               The edits are the scenes' (Push Core keeps them in their Undo).
//
// When a scene lands (session::ChainRunner::landings: on the bar line with
// EVERYBODY ON THE BAR or a running clock, at once otherwise), Push Core writes
// its key (Scales' Undo keeps the key before) and starts its tempo ramp.
#include "Shared.hpp"
#include "../theory/Theory.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>

namespace scenemood {

constexpr int kKeep = -1;
constexpr float kBpmMin = 20.f, kBpmMax = 300.f;  // Push Core's Tempo param
constexpr int kRampCount = 7;
/// The lengths of a RAMP, in bars (0 = the tempo jumps on the bar).
inline int rampBars(int i) {
	static const int kBars[kRampCount] = {0, 1, 2, 4, 8, 16, 32};
	return kBars[i < 0 ? 0 : (i >= kRampCount ? kRampCount - 1 : i)];
}
inline void rampText(int i, char* out, size_t size) {
	int b = rampBars(i);
	if (b == 0)
		std::snprintf(out, size, "at once");
	else
		std::snprintf(out, size, "%d bar%s", b, b == 1 ? "" : "s");
}

struct SceneMood {
	int8_t root = kKeep;  // -1 = KEEP the key, else 0 (C) .. 11
	int8_t mood = 0;      // theory::mood(), read only when root >= 0
	uint8_t ramp = 0;     // index of rampBars(), read only with a tempo
	float bpm = 0.f;      // <= 0 = KEEP the tempo
	int8_t meter = kKeep; // (lot2012 mesure3) -1 = KEEP the rack's meter, else core::meter::Id

	bool keepsKey() const { return root < 0; }
	bool keepsTempo() const { return !(bpm > 0.f); }
	bool keepsMeter() const { return meter < 0; }
	/// Nothing asked: the scene changes neither key nor tempo (nor meter).
	bool isDefault() const { return keepsKey() && keepsTempo() && keepsMeter(); }
	/// Whatever came from a file, within bounds.
	void sanitize() {
		if (root < kKeep || root > 11)
			root = kKeep;
		if (mood < 0 || mood >= theory::kMoodCount)
			mood = 0;
		if (ramp >= kRampCount)
			ramp = kRampCount - 1;
		if (meter < kKeep || meter >= core::meter::kCount)
			meter = kKeep;
		if (!(bpm > 0.f) || !std::isfinite(bpm))
			bpm = 0.f;
		else
			bpm = bpm < kBpmMin ? kBpmMin : (bpm > kBpmMax ? kBpmMax : bpm);
	}
	bool operator==(const SceneMood& o) const {
		return root == o.root && (root < 0 || mood == o.mood) && bpm == o.bpm && ramp == o.ramp && meter == o.meter;
	}
	bool operator!=(const SceneMood& o) const { return !(*this == o); }
};

/// "keep" / "F# Dreamy".
inline void keyText(const SceneMood& m, char* out, size_t size) {
	if (m.keepsKey())
		std::snprintf(out, size, "keep");
	else
		std::snprintf(out, size, "%s %s", theory::noteName(m.root), theory::mood(m.mood).name);
}
/// "keep" / "140.0" / "140.0/8b" (with its ramp).
inline void tempoText(const SceneMood& m, char* out, size_t size) {
	if (m.keepsTempo())
		std::snprintf(out, size, "keep");
	else if (rampBars(m.ramp) > 0)
		std::snprintf(out, size, "%.1f/%db", static_cast<double>(m.bpm), rampBars(m.ramp));
	else
		std::snprintf(out, size, "%.1f", static_cast<double>(m.bpm));
}

// --- the tempo ramp ------------------------------------------------------------------
struct TempoRamp {
	bool active = false;
	float from = 0.f, to = 0.f;
	int64_t start = 0, length = 0;  // ticks

	/// From `fromBpm` to `toBpm` over `bars` bars from tick `tick`. 0 bars:
	/// nothing glides (the caller writes `toBpm`), false.
	bool begin(float fromBpm, float toBpm, int64_t tick, int bars) {
		active = false;
		if (bars <= 0 || fromBpm == toBpm)
			return false;
		from = fromBpm;
		to = toBpm;
		start = tick;
		length = core::meter::bars(bars);
		active = true;
		return true;
	}
	void cancel() { active = false; }
	/// The tempo at `tick`; at the end (or a tick from before the start: the
	/// clock was reset) the ramp is over and the target is returned.
	float at(int64_t tick) {
		if (!active)
			return to;
		if (tick < start || tick >= start + length) {
			active = false;
			return to;
		}
		double x = static_cast<double>(tick - start) / static_cast<double>(length);
		return static_cast<float>(from + (to - from) * x);
	}
};

// --- the KEY & TEMPO page of a scene -------------------------------------------------------
enum MoodEncoder { ME_ROOT = 0, ME_MOOD, ME_TEMPO, ME_RAMP, ME_COUNT };
/// (lot2012 mesure3) Encoder 6 of the page: the scene's METER (encoder 5 is its TUNING).
constexpr int kEncMeter = 5;

struct MoodPage {
	static constexpr int kTurnsPerStep = 2;  // TODO(verify): ROOT / MOOD / RAMP, a step every two detents

	bool open = false;
	int scene = -1;
	int touched = -1;
	int acc[ME_COUNT] = {};

	int meterAcc = 0;
	void start(int n) {
		open = true;
		scene = n;
		touched = -1;
		for (int& a : acc)
			a = 0;
		meterAcc = 0;
	}
	/// (lot2012 mesure3) METER turned `delta` detents: from KEEP the meter that plays
	/// (`curMeter`), then 4/4 ... 7/8, past either end KEEP (the wheel round, as ROOT).
	bool turnMeter(SceneMood& m, int delta, int curMeter) {
		if (delta == 0)
			return false;
		touched = kEncMeter;
		if ((meterAcc > 0 && delta < 0) || (meterAcc < 0 && delta > 0))
			meterAcc = 0;
		meterAcc += delta;
		const int steps = meterAcc / kTurnsPerStep;
		meterAcc -= steps * kTurnsPerStep;
		const int8_t before = m.meter;
		if (m.keepsMeter()) {
			m.meter = static_cast<int8_t>(core::meter::clampId(curMeter));
			meterAcc = 0;
		}
		else if (steps) {
			const int v = m.meter + steps;
			m.meter = static_cast<int8_t>(v < 0 || v >= core::meter::kCount ? kKeep : v);
		}
		return m.meter != before;
	}
	void close() {
		open = false;
		scene = -1;
		touched = -1;
	}

	/// Encoder `enc` turned `delta` detents (`fine`: Shift, the tempo by
	/// 0.1). `curRoot`, `curMood`, `curBpm`: the key and the tempo now (the
	/// first turn from KEEP starts there). True: `m` changed.
	bool turn(SceneMood& m, int enc, int delta, bool fine, int curRoot, int curMood, float curBpm) {
		if (enc < 0 || enc >= ME_COUNT || delta == 0)
			return false;
		touched = enc;
		SceneMood before = m;
		if (enc == ME_TEMPO) {
			if (m.keepsTempo())
				m.bpm = std::round(curBpm * 10.f) / 10.f;
			else
				m.bpm += delta * (fine ? 0.1f : 1.f);
			m.bpm = m.bpm < kBpmMin ? kBpmMin : (m.bpm > kBpmMax ? kBpmMax : m.bpm);
			m.bpm = std::round(m.bpm * 10.f) / 10.f;
			return m != before;
		}
		// The others step every kTurnsPerStep detents, one way at a time.
		int& a = acc[enc];
		if ((a > 0 && delta < 0) || (a < 0 && delta > 0))
			a = 0;
		a += delta;
		int steps = a / kTurnsPerStep;
		a -= steps * kTurnsPerStep;
		bool fromKeep = enc != ME_RAMP && m.keepsKey();
		if (steps == 0 && !fromKeep)
			return false;
		if (fromKeep) {
			// The first turn of ROOT or MOOD from KEEP: the key that plays now.
			m.root = static_cast<int8_t>(((curRoot % 12) + 12) % 12);
			m.mood = static_cast<int8_t>(curMood < 0 ? 0 : (curMood >= theory::kMoodCount ? theory::kMoodCount - 1 : curMood));
			a = 0;
			return true;
		}
		if (enc == ME_ROOT) {
			// C .. B; past either end = KEEP (the wheel round: KEEP, C ... B, KEEP).
			int r = m.root + steps;
			m.root = static_cast<int8_t>(r < 0 || r > 11 ? kKeep : r);
		}
		else if (enc == ME_MOOD) {
			int v = m.mood + steps;
			m.mood = static_cast<int8_t>(v < 0 ? 0 : (v >= theory::kMoodCount ? theory::kMoodCount - 1 : v));
		}
		else {
			int v = m.ramp + steps;
			m.ramp = static_cast<uint8_t>(v < 0 ? 0 : (v >= kRampCount ? kRampCount - 1 : v));
		}
		return m != before;
	}
	/// Delete held + encoder `enc`: back to KEEP (ROOT or MOOD: the key; TEMPO:
	/// the tempo; RAMP: at once). True: `m` changed.
	bool keep(SceneMood& m, int enc) {
		SceneMood before = m;
		if (enc == ME_ROOT || enc == ME_MOOD)
			m.root = kKeep;
		else if (enc == ME_TEMPO)
			m.bpm = 0.f;
		else if (enc == ME_RAMP)
			m.ramp = 0;
		else if (enc == kEncMeter)
			m.meter = kKeep;  // (lot2012 mesure3)
		else
			return false;
		touched = enc;
		return m != before;
	}

	/// The page, over the Session page. Line 1: whose page; lines 2-3: the four
	/// settings (the one under the hand in [ ]), what happens when it lands.
	void draw(core::Canvas& cv, const char* label, const SceneMood& m) const {
		if (!open)
			return;
		char buf[40];
		for (int l = 0; l < 3; l++)
			cv.setLine(l, "");
		std::snprintf(buf, sizeof(buf), "KEY+TEMPO %s", label ? label : "");
		cv.setBlock(0, 0, buf);
		cv.setBlock(0, 1, "Scales/Note=close");
		cv.setBlock(0, 2, "Delete+enc = keep");
		cv.setBlock(0, 3, "Undo = back");
		static const char* kNames[ME_COUNT] = {"ROOT", "MOOD", "TEMPO", "RAMP"};
		for (int k = 0; k < ME_COUNT; k++) {
			if (k == touched)
				std::snprintf(buf, sizeof(buf), "[%s]", kNames[k]);
			else
				std::snprintf(buf, sizeof(buf), "%s", kNames[k]);
			cv.setColumn(1, k, buf);
		}
		cv.setColumn(2, ME_ROOT, m.keepsKey() ? "keep" : theory::noteName(m.root));
		cv.setColumn(2, ME_MOOD, m.keepsKey() ? "--" : theory::mood(m.mood).name);
		if (m.keepsTempo())
			std::snprintf(buf, sizeof(buf), "keep");
		else
			std::snprintf(buf, sizeof(buf), "%.1f", static_cast<double>(m.bpm));
		cv.setColumn(2, ME_TEMPO, buf);
		if (m.keepsTempo())
			std::snprintf(buf, sizeof(buf), "--");
		else
			rampText(m.ramp, buf, sizeof(buf));
		cv.setColumn(2, ME_RAMP, buf);
		// (lot2012 mesure3) encoder 6 METER; what happens when it lands moves to the last block
		cv.setColumn(1, kEncMeter, touched == kEncMeter ? "[METER]" : "METER");
		cv.setColumn(2, kEncMeter, m.keepsMeter() ? "keep" : core::meter::name(m.meter));
		cv.setBlock(1, 3, "when it lands:");
		cv.setBlock(2, 3, m.isDefault() ? "nothing changes" : m.keepsTempo() ? "on the bar" : "tempo over RAMP");
	}
};

// --- a landing, for Push Core ---------------------------------------------------------------
/// What Push Core does when scene `m` lands at `tick` (`running`: the clock
/// plays). `keyOut`: the key to write (false: keep); `bpmOut`: the tempo to
/// write now (<= 0: none, the ramp starts from `curBpm`).
inline void land(const SceneMood& m, float curBpm, int64_t tick, bool running, TempoRamp& ramp, bool& writeKey,
                 int& root, int& mood, float& bpmNow) {
	writeKey = !m.keepsKey();
	root = m.root;
	mood = m.mood;
	bpmNow = 0.f;
	if (m.keepsTempo())
		return;  // (a ramp under way goes on)
	if (!running || !ramp.begin(curBpm, m.bpm, tick, rampBars(m.ramp))) {
		ramp.cancel();
		bpmNow = m.bpm;
	}
}

}  // namespace scenemood
