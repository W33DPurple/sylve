#pragma once
// (lot 0812H, modules) QUANT of Push Core on the chord that sounds: what the
// module Chords did with its QNT IN / QNT OUT. Pure C++17, no Rack header
// (tests/test_lot0812h_modules_quant.cpp).
//
// Core's QUANT IN / QUANT OUT snaps a melody to the scale (as before, the
// default). With CHORD on (Scales page, encoder 8; Core's menu), it snaps to
// the notes of the chord the rack plays (core::HarmonyBus: CANOPEE, a Chords,
// any machine that publishes its chord; the first one placed when there are
// several); no chord sounding: the scale, as before.
#include "HarmonyLink.hpp"
#include "../theory/Theory.hpp"

#include <cmath>
#include <cstdint>

namespace chordquant {

/// The nearest note of `mask` (bit n: pitch class n, 0 = C) to `volts`
/// (1 V/oct, 0 V = C4), the lower one when two are as near. An empty mask:
/// `volts` as it is.
inline float snap(float volts, uint16_t mask) {
	if ((mask & 0xFFF) == 0 || !std::isfinite(volts))
		return volts;
	const int n = static_cast<int>(std::lround(volts * 12.f));
	auto in = [mask](int semis) { return ((mask >> (((semis % 12) + 12) % 12)) & 1u) != 0; };
	for (int d = 0; d <= 6; d++) {
		if (in(n - d))
			return static_cast<float>(n - d) / 12.f;
		if (in(n + d))
			return static_cast<float>(n + d) / 12.f;
	}
	return volts;
}

/// One voltage through QUANT: on the chord when `chordOn` and a chord sounds
/// (`h`), else on the scale `s` from `root` (theory::quantizeVolts, to the bit
/// as before).
inline float quantize(float volts, const theory::Scale& s, int root, bool chordOn, const core::HarmonyFrame& h) {
	if (chordOn && h.chord && h.any())
		return snap(volts, h.mask);
	return theory::quantizeVolts(s, root, volts);
}

/// (lot1512 liste) QUANT MIX (Scales page encoder 8, past CHORD; the menu): the chord on
/// the beats, the scale between them (the passing notes): CHORD alone made the melody a
/// flat arpeggio. A note takes its way where it starts (the input moves by more than a
/// quarter of a semitone) and keeps it while it holds: a note held across a beat does not
/// jump. On a beat: within a 32nd of it (tick % 24 < 3 or >= 21); the clock stopped: the
/// chord (as CHORD).
enum QuantMode { QM_SCALE, QM_CHORD, QM_MIX, QM_COUNT };
constexpr const char* kQuantModeNames[QM_COUNT] = {"scale", "chord", "mix"};
inline bool onBeat(long long tick, bool running) {
	if (!running)
		return true;
	const int p = static_cast<int>(((tick % 24) + 24) % 24);
	return p < 3 || p >= 21;
}
struct MixHold {
	float in = 1e9f;   // the input the way was taken for
	bool chord = false;
};
/// One voltage through QUANT MIX (`h`: the chord heard, `chordOk`: one sounds).
inline float quantizeMix(float volts, const theory::Scale& s, int root, bool chordOk, const core::HarmonyFrame& h, bool beat, MixHold& hold) {
	if (!(std::fabs(volts - hold.in) < 1.f / 48.f)) {
		hold.in = volts;
		hold.chord = beat;
	}
	if (hold.chord && chordOk)
		return snap(volts, h.mask);
	return theory::quantizeVolts(s, root, volts);
}

}  // namespace chordquant
