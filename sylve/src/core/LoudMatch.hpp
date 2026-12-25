#pragma once
// (2026-11-19, REANALYSE4 console) LOUD: the rack at the level of a finished
// track through Push Core, without a MindMeld. Pure C++17, no Rack
// (tests/test_r4_console.cpp).
//
// He went through a MixMaster "to sound louder": through Core the rack came
// out 8 to 10 dB lower (faders and Master under 0 dB, no gain after them).
// LOUD is one gesture that brings Core's output to a loudness target:
//
//   Shift + Master (the button)   MATCH: Core listens to its own output for
//                                 kMeasureSeconds (play the loud part), then
//                                 sets its LOUD trim so that this part reads
//                                 TARGET (BS.1770 integrated, ECORCE's meter),
//                                 gliding there in about a second.
//   Master held + Master encoder  TARGET: OFF, -16, -14, -12, -10, -8 LUFS
//                                 (OFF = trim back to 0 dB).
//   Master held                   the line says the target, what plays now
//                                 (short term) and the trim.
//
// The trim is applied at the very end, after ORAGE / ECORCE and the rack's
// makeup, before MASTER+ CEILING; a MATCH that raises the level turns the
// CEILING on (-1 dBTP) if it was off, so that nothing clips. The trim never
// goes beyond -12 / +12 dB; a part too quiet to measure changes nothing.
// A patch of before (no key): trim 0 dB, as it sounded.
// (v10 console) The CEILING turned off after a MATCH that raised: the trim
// that raises is held at 0 dB while it is off (12.5 V, +2.2 dBTP before), and
// comes back with it (trimDb, saved, is kept). A MATCH held by the +12 dB
// limit says so (CAPPED, with the loudness it lands on) instead of DONE.
#include "../machines/ecorce/Loudness.hpp"

#include <cmath>

namespace core {

struct LoudMatch {
	static constexpr int kTargets = 6;
	static constexpr float kMeasureSeconds = 8.f;
	static constexpr float kMaxDb = 12.f;
	static constexpr float kQuietest = -45.f;  // LUFS: under this, nothing is measured
	static constexpr int kDefaultTarget = 4;   // -10 LUFS
	static float targetLufs(int i) {
		static const float kLufs[kTargets] = {0.f, -16.f, -14.f, -12.f, -10.f, -8.f};
		return kLufs[i < 0 ? 0 : (i >= kTargets ? kTargets - 1 : i)];
	}

	enum Result { NONE, DONE, TOO_QUIET, OFF, CAPPED };

	ecorce::Loudness meter;
	int target = kDefaultTarget;
	float trimDb = 0.f;      // saved
	float gain = 1.f;        // the trim now, gliding
	float sr = 0.f, glide = 0.f;
	float left = 0.f;        // seconds of MATCH still to listen to (0: not measuring)
	bool watch = false;      // Master held: the meter runs for the line
	Result result = NONE;    // the last MATCH (read and cleared by Core)
	float measured = ecorce::kNoLoudness;
	float wantDb_ = 0.f, want_ = 1.f;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		meter.setSampleRate(sr);
		glide = 1.f - std::exp(-1.f / (0.3f * sr));
	}
	bool measuring() const { return left > 0.f; }
	/// MATCH: listen from now. TARGET OFF: the trim goes back to 0 dB at once.
	void start() {
		if (target <= 0) {
			trimDb = 0.f;
			result = OFF;
			return;
		}
		meter.reset();  // from this press only (no tail of what played before)
		left = kMeasureSeconds;
	}
	void turnTarget(int delta) {
		target += delta > 0 ? 1 : -1;
		target = target < 0 ? 0 : (target >= kTargets ? kTargets - 1 : target);
		if (target == 0)
			trimDb = 0.f;
	}
	/// What the trim would be for a part that reads `lufs`.
	static float trimFor(float targetLufs, float lufs) {
		float d = targetLufs - lufs;
		return d < -kMaxDb ? -kMaxDb : (d > kMaxDb ? kMaxDb : d);
	}
	/// The loudness a MATCH lands on (the measure plus the trim).
	float landsOn() const { return measured + trimDb; }
	/// (v10) The trim that plays: a trim that raises only under the CEILING.
	float playedDb(bool ceilingOn) const { return ceilingOn || trimDb < 0.f ? trimDb : 0.f; }
	/// (v10) What plays is still raised (the trim glides): the CEILING stays.
	bool raises() const { return gain > 1.001f; }
	/// Core's output, every sample (in volts, 10 V = 0 dBFS), before CEILING;
	/// `ceilingOn`: MASTER+ CEILING is on after it.
	void process(float& l, float& r, float rate, bool ceilingOn = true) {
		if (rate != sr)
			setSampleRate(rate);
		if (measuring() || watch)
			meter.process(l, r);  // before the trim: what the rack gives
		if (measuring()) {
			left -= 1.f / sr;
			if (left <= 0.f) {
				left = 0.f;
				measured = meter.integrated();
				if (measured <= kQuietest)
					result = TOO_QUIET;
				else {
					trimDb = trimFor(targetLufs(target), measured);
					result = targetLufs(target) - measured > kMaxDb ? CAPPED : DONE;
				}
			}
		}
		float played = playedDb(ceilingOn);
		if (played != wantDb_) {  // (the power only when the trim moved)
			wantDb_ = played;
			want_ = std::pow(10.f, played / 20.f);
		}
		float want = want_;
		if (gain != want) {
			gain += glide * (want - gain);
			if (std::fabs(gain - want) < 1e-5f)
				gain = want;
		}
		if (gain != 1.f) {
			l *= gain;
			r *= gain;
		}
	}
};

}  // namespace core
