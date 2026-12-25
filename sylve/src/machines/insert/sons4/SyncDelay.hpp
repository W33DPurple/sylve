#pragma once
// (2026-11-18, lot SONS4, agent effets) SYNC DLY: the ECHO of Core's send B
// (core::sfx::Echo, its tape echo, unchanged: no new DSP) as an insert, on
// Core's tempo: TIME (1/32 .. 1 BAR, triplets, dotted), FEEDBACK, LOW CUT and
// HIGH CUT in the loop, WOW, PING PONG, MODE (TAPE, BBD, DIGITAL), and ECHO:
// the repeats' level over the sound (the insert's MIX still fades the whole).
// FEEDBACK is bounded at 92 %, less for a long time (Kit4.hpp feedbackCap:
// the repeats 80 dB down within 30 s) here (the send's goes past 100 % and lets the
// tape hold it): an insert's echo always dies away on its own.
// Its tape (4.5 s a side) is made on the UI thread when first chosen.
#include "Kit4.hpp"
#include "../../../core/SharedFx.hpp"

namespace sons4 {

enum SyncKnob { SD_TIME, SD_FEEDBACK, SD_LOWCUT, SD_HIGHCUT, SD_WOW, SD_PINGPONG, SD_MODE, SD_ECHO, kSyncKnobs };

struct SyncDelay {
	core::sfx::Echo echo;
	core::sfx::EchoSet set;
	void setSampleRate(float sr) {
		echo.setSampleRate(sr);
		set.engine = core::sfx::EC_ECHO;
		set.on = 1.f;
	}
	void reset() { echo.resetEngine(core::sfx::EC_ECHO); }
	void process(float& l, float& r, const float* q, bool mono, const Ctx& c) {
		set.time = static_cast<float>(pos(q[SD_TIME], core::sfx::kEchoTimes));
		set.feedback = clamp01(q[SD_FEEDBACK]) * feedbackCap(core::sfx::echoSeconds(set, c.bpm), 0.92f);
		set.lowCut = clamp01(q[SD_LOWCUT]);
		set.highCut = clamp01(q[SD_HIGHCUT]);
		set.wow = clamp01(q[SD_WOW]);
		set.pingPong = clamp01(q[SD_PINGPONG]);
		set.mode = static_cast<float>(pos(q[SD_MODE], core::sfx::kEchoModes));
		float a = l, b = mono ? l : r, el = 0.f, er = 0.f;
		echo.process(set, c.bpm, a, b, el, er);
		float g = clamp01(q[SD_ECHO]);
		if (!std::isfinite(el) || !std::isfinite(er)) {
			reset();
			el = er = 0.f;
		}
		l = knee12(a + g * el);
		r = knee12(b + g * er);
	}
};

}  // namespace sons4
