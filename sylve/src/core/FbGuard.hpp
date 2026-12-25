#pragma once
// (2026-11-17, lot CORRECTIFS, crash test) The feedbacks of the echoes and the
// resonances of the filters of the house, held just under where they run away
// on their own. The replicas self-oscillate as the hardware does (a DM-2 past
// INTENSITY 0.6, a Space Echo past 0.5, a Memory Man past 0.7, a ladder past
// RESONANCE 0.8): at the top of their travel, with nothing played any more,
// they rang for ever (crash test: -4 dBFS 8 s after, +5 dBFS on Core's DM-2).
//
// The knob keeps its whole travel and its value (the patch is unchanged): up
// to `knee` it is what it was, sample for sample (the defaults are under it);
// from there to the top it reaches `cap` instead of 1, a long echo or a
// whistling filter that dies away by itself. The caps were measured with every
// other setting at the top as well (tools/fix_insert_probe.cpp):
//   effect          setting      runs away from   cap   (tail at the top, after the notes)
//   Memory Man      FEEDBACK     0.70             0.66  -60 dB in about 30 s
//   DM-2            INTENSITY    0.58             0.55  -60 dB in about 4 s
//   Space Echo      INTENSITY    0.50             0.47  -55 dB (its hiss) in about 4 s
//   LP 101          RESONANCE    0.80             0.76
//   ladder, Polivoks (FILTER) RESONANCE 0.78     0.74
//   MS-20 (FILTER)  RESONANCE    0.90             0.85  (FIX2, any cutoff, DRIVE up)
//   Mimeophon       REPEATS      0.82 (unity)     0.72  (HALO and COLOR at the top add to it)
//   Core's ECHO     FEEDBACK     1.00             0.97  (its knob goes to 110 %)

#include <cmath>

namespace core {
namespace fbguard {

/// The knob `v` (0..`top`) with its last part, from `knee`, brought down to `cap`.
inline float knee(float v, float kneeAt, float cap, float top = 1.f) {
	if (!(v > kneeAt))
		return v;
	if (v > top)
		v = top;
	return kneeAt + (v - kneeAt) * (cap - kneeAt) / (top - kneeAt);
}

constexpr float kMemoryKnee = 0.35f, kMemoryCap = 0.66f;    // memoryman FEEDBACK
constexpr float kDm2Knee = 0.35f, kDm2Cap = 0.55f;          // dm2 INTENSITY (Core's default 0.35)
constexpr float kSpaceKnee = 0.35f, kSpaceCap = 0.47f;      // re201 INTENSITY (Core's default 0.35)
constexpr float kLp101Knee = 0.5f, kLp101Cap = 0.76f;       // drivefx::LowPass101 RESONANCE
constexpr float kLadderKnee = 0.5f, kLadderCap = 0.74f;     // FILTER's ladder and Polivoks RESONANCE
constexpr float kMs20Knee = 0.5f, kMs20Cap = 0.85f;         // (FIX2) FILTER's MS-20 RESONANCE: rings for ever from 0.90
constexpr float kMimeoKnee = 0.5f, kMimeoCap = 0.72f;       // mimeo REPEATS
constexpr float kEchoKnee = 0.8f, kEchoCap = 0.97f, kEchoTop = 1.1f;  // Core's ECHO FEEDBACK

inline float memoryFeedback(float v) { return knee(v, kMemoryKnee, kMemoryCap); }
inline float dm2Intensity(float v) { return knee(v, kDm2Knee, kDm2Cap); }
inline float spaceIntensity(float v) { return knee(v, kSpaceKnee, kSpaceCap); }
/// (FIX2, re-analysis: MODE 4, 8, 9, 10, 11 rang for ever at the default 0.30)
/// The Space Echo's INTENSITY for a MODE that plays `heads` heads in series:
/// their signals add up, the loop runs away at 0.50 / heads. The cap is the
/// one-head cap shared by the heads; up to 70 % of it nothing changes.
inline float spaceIntensity(float v, int heads) {
	if (heads <= 1)
		return spaceIntensity(v);
	float cap = kSpaceCap / static_cast<float>(heads);
	return knee(v, 0.7f * cap, cap);
}
inline float lp101Resonance(float v) { return knee(v, kLp101Knee, kLp101Cap); }
inline float ladderResonance(float v) { return knee(v, kLadderKnee, kLadderCap); }
inline float ms20Resonance(float v) { return knee(v, kMs20Knee, kMs20Cap); }
inline float mimeoRepeats(float v) { return knee(v, kMimeoKnee, kMimeoCap); }
inline float echoFeedback(float v) { return knee(v, kEchoKnee, kEchoCap, kEchoTop); }
/// (v10 console) Core's SHIMMER: its loop (0.6 x SHIMMER x the reverb's out)
/// was held only by a +-8 V clamp (+5.4 dB, 7.8 V at its top): from 0.6 its
/// last part reaches 0.85 (0.51 of loop gain at the top). Under 0.6, as before.
constexpr float kShimmerKnee = 0.6f, kShimmerCap = 0.85f;
inline float shimmerAmount(float v) { return knee(v, kShimmerKnee, kShimmerCap); }

/// (2026-11-17) Untouched under 6 V, then bent towards 10 V: a return that
/// would leave Rack's range (Core's DM-2, its echo x 2.5: 18 V at the top).
inline float softTop(float x) {
	float a = x < 0.f ? -x : x;
	if (a <= 6.f)
		return x;
	float over = a - 6.f;
	float y = 6.f + over / (1.f + over * 0.25f);
	return x < 0.f ? -y : y;
}

/// (FIX2, re-analysis: RAT 18.4 V, SEM 18.3 V, SHIFTER 14.8 V, 808 14.4 V, SPRING
/// 14.1 V at the top) The ceiling of every insert's wet side: untouched under
/// 8 V, then bent softly towards 10 V (Rack's range); never over it.
inline float softCeiling(float x) {
	float a = x < 0.f ? -x : x;
	if (a <= 8.f)
		return x;
	float y = 8.f + 2.f * std::tanh((a - 8.f) * 0.5f);
	return x < 0.f ? -y : y;
}

}  // namespace fbguard
}  // namespace core
