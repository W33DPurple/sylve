#pragma once
// GRAINE, VOICE DISC: the file as a record under a hand. A hit plays one
// gesture on the tempo (the moves of RECOLTE's scratch, recolte/Scratch.hpp,
// then the stop of the motor, the backspin, the start); the strip or D.HAND
// moves the record itself. Pure C++17, no Rack header, nothing allocated
// (tests/moteurs/hiphop.cpp; ref/moteurs/scratch/SOURCES.md).
//
// Documented: what each move is (baby: fader open; chirp: shut at the turns;
// transformer: cut by clicks; flare: clicks inside each way, the turn heard);
// a direct-drive motor gets to speed in 0.7 s. (est.): every curve and number
// here. A stopped record is silent: the level follows the speed under 8 % of
// the record's own (a needle hears the groove's speed), so nothing is held.
#include <cmath>
#include <cstdint>

#include "../recolte/Scratch.hpp"

namespace disc {

enum Move { DM_HAND, DM_BABY, DM_CHIRP, DM_STAB, DM_TEAR, DM_FLARE, DM_TRANSFORM, DM_SCRIBBLE, DM_STOP, DM_SPIN, DM_START, DM_DICE, DM_COUNT };
constexpr const char* kMoveSteps = "HAND|BABY|CHIRP|STAB|TEAR|FLARE|TRANSFRM|SCRIBBLE|TAPESTOP|BACKSPIN|START|DICE";
constexpr int kTimes = 6;
constexpr const char* kTimeSteps = "1/16|1/8|1/4|1/2|1 BAR|2 BARS";
constexpr float kTimeBeats[kTimes] = {0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f};
/// D.FADER: over the move's own fader. TURNS = shut where the record turns; the others cut on Core's clock.
enum Fader { DF_OPEN, DF_TURNS, DF_8, DF_8T, DF_16, DF_16T, DF_32, DF_COUNT };
constexpr const char* kFaderSteps = "OPEN|TURNS|1/8|1/8T|1/16|1/16T|1/32";
constexpr int kFaderTicks[DF_COUNT] = {0, 0, 12, 8, 6, 4, 3};
constexpr double kStrip = 1.0;  // seconds of record under the whole strip, D.SPAN in the middle
constexpr double kHand = 4.0;   // the same for the whole course of D.HAND
constexpr double kStill = 0.08; // of the record's speed: under it the level falls

inline float unit01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
/// D.SPAN 0..1 -> times the natural span: 1/4 to 4.
inline float spanOf(float v) { return 0.25f * std::pow(16.f, unit01(v)); }
/// D.WEIGHT 0..1 -> seconds: 1 to 60 ms, how late the record follows the hand.
inline float weightOf(float v) { return 0.001f * std::pow(60.f, unit01(v)); }

struct Voice {
	int move = DM_BABY, now = DM_BABY, fader = DF_OPEN;
	bool hand = false;    // the hand holds the record: the move waits
	bool own = false;     // the hand's own hit: no move under it, ends once still
	double u = 0.0;       // the gesture's phase
	double run = 0.0;     // frames gone by, the moves that follow the motor
	double span = 0.0;    // frames, taken when the gesture starts
	double strip = 0.0, base = 0.0;  // seconds, the finger's; where it was when it landed
	double place = 0.0;   // seconds, D.HAND's (and MOD's)
	double s1 = 0.0, s2 = 0.0, p1 = 0.0, p2 = 0.0;  // smoothed: the move, the place
	double at = 0.0;      // where the needle is, frames from the start of the region
	double step = 0.0;    // how far it goes this sample, signed
	float level = 0.f, gate = 1.f;
	float scale = 1.f, weight = 0.005f, curve = 1.f;
	double still = 0.0;   // seconds without a move
	bool first = true, over = false;
	uint32_t dice = 1u;

	bool motor() const { return now == DM_STOP || now == DM_START; }
	int pick() {
		if (move != DM_DICE)
			return move;
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		return DM_BABY + static_cast<int>(dice % static_cast<uint32_t>(DM_SCRIBBLE - DM_BABY + 1));
	}
	void start(int m, bool byHand, uint32_t seed) {
		move = m < 0 || m >= DM_COUNT ? DM_BABY : m;
		dice = seed | 1u;
		own = byHand;
		hand = false;
		now = own ? DM_HAND : pick();
		u = run = strip = base = still = s1 = s2 = 0.0;
		span = 0.0;
		gate = 1.f;
		level = now == DM_STOP ? 1.f : 0.f;
		first = true;
		over = false;
	}
	void set(float spanKnob, float weightKnob, int faderAt, double placeSeconds) {
		scale = spanOf(spanKnob);
		weight = weightOf(weightKnob);
		curve = 0.5f + 2.f * unit01(weightKnob);
		fader = faderAt < 0 || faderAt >= DF_COUNT ? DF_OPEN : faderAt;
		place = placeSeconds * scale;
	}
	/// One sample. `rate` = frames a sample at the record's own speed, `fileRate`
	/// frames a second, `len` the region, `samples` the gesture's length, `tick`
	/// Core's clock, `repeat` the gesture again. False once the gesture is over
	/// (the caller fades out; the needle goes on resting).
	bool run1(double rate, double fileRate, double len, double samples, double tick, bool repeat, float sr) {
		if (samples < 16.0)
			samples = 16.0;
		if (span <= 0.0) {
			span = recolte::kScratchSpan * scale * samples * rate;
			if (span > 0.9 * len)
				span = 0.9 * len;
		}
		const bool held = hand || own;
		double want = 0.0;
		float g = 1.f;
		const double k = u < 1.0 ? u : 1.0;
		if (now >= DM_BABY && now <= DM_SCRIBBLE) {
			double p = 0.0;
			recolte::scratchShape(now - DM_BABY, k, p, g);
			want = p * span;
		}
		else if (now == DM_SPIN)
			want = span * std::pow(1.0 - k, 1.5 + curve);
		else if (motor()) {
			if (!held && !over)
				run += rate * (now == DM_START ? std::pow(k, static_cast<double>(curve)) : std::pow(1.0 - k, static_cast<double>(curve)));
			want = run;
		}
		if (held)  // the hand has the fader too
			g = 1.f;
		const double c = 1.0 / (1.0 + weight * sr), ch = 1.0 / (1.0 + std::fmax(0.012, static_cast<double>(weight)) * sr);
		const double goal = (place + strip * scale) * fileRate;
		if (first) {
			p1 = p2 = goal;
			s1 = s2 = now == DM_SPIN ? want : 0.0;
		}
		p1 += (goal - p1) * ch;
		p2 += (p1 - p2) * ch;
		if (motor() || now == DM_SPIN)
			s2 = s1 = want;  // the motor's own curve: D.WEIGHT bends it
		else {
			s1 += (want - s1) * c;
			s2 += (s1 - s2) * c;
		}
		double to = s2 + p2;
		to = to < 0.0 ? 0.0 : (to > len - 1.0 ? len - 1.0 : to);
		if (first)
			at = to;
		step = to - at;
		first = false;
		const double speed = std::fabs(step) / (rate > 1e-9 ? rate : 1e-9);
		float lv = static_cast<float>(speed < kStill ? speed / kStill : 1.0);
		if (fader == DF_TURNS && !motor())
			g *= recolte::scratchSmooth(static_cast<float>((speed - 0.35) / 0.4));
		else if (fader >= DF_8) {
			const double t = tick / kFaderTicks[fader];
			g *= t - std::floor(t) < 0.5 ? 1.f : 0.f;
		}
		const float edge = 1.f / (1.f + 0.001f * sr);  // the fader's edge, 1 ms (as RECOLTE's)
		level += (lv - level) * edge;
		gate += (g - gate) * edge;
		if (level < 1e-5f)  // at rest: nothing at all (no denormal number either)
			level = 0.f;
		if (gate < 1e-5f)
			gate = 0.f;
		still = speed < 0.02 ? still + 1.0 / sr : 0.0;
		if (held || over)
			return !over;
		u += 1.0 / samples;
		const bool played = now == DM_START ? at >= len - 1.0 - 0.002 * fileRate : u >= 1.0;
		if (played) {
			if (!repeat || now == DM_HAND) {
				over = now != DM_HAND;
				return !over;
			}
			const bool leap = motor() || now == DM_SPIN;
			u = now == DM_START ? 0.0 : u - std::floor(u);
			now = pick();
			run = 0.0;
			span = 0.0;
			if (leap) {  // the record put back at its place: from silence
				first = true;
				level = gate = 0.f;
			}
		}
		return true;
	}
	/// The needle has read: it moves on.
	void moved() { at += step; }
	float gain() const { return level * gate; }
};

}  // namespace disc
