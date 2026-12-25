#pragma once
// (lot 2512, effets) Six inserts more, appended after ECHOPHN (core/Insert.hpp;
// the keys are what is saved):
//   STRETCH   the sound of now slowed, not lowered (Stretch.hpp), Sound Design
//   WEARLOOP  layers on the clock that wear, played wrong (WearLoop.hpp), Glitch
//   MEMDRIFT  four lines that drift (MemDrift.hpp), Sync Delays
//   TARECHO   a black chip echo (TarEcho.hpp), Sync Delays
//   DUOSHIFT  two pitches, two echoes (DuoShift.hpp), Pitch
//   BIASTUBE  a valve, its bias a knob (BiasTube.hpp), Clip & Shape
// Each is made on the UI thread when first wanted (sons4::Lazy). Free of <rack.hpp>.
#include "BiasTube.hpp"
#include "DuoShift.hpp"
#include "MemDrift.hpp"
#include "Stretch.hpp"
#include "TarEcho.hpp"
#include "WearLoop.hpp"

#include <cstdio>

namespace ins26 {

enum Place { P_STRETCH, P_WEARLOOP, P_MEMDRIFT, P_TARECHO, P_DUOSHIFT, P_BIASTUBE, kX26Fx };

struct InsertFx {
	sons4::Lazy<StretchFx> stretch;
	sons4::Lazy<WearLoopFx> loop;
	sons4::Lazy<MemDriftFx> drift;
	sons4::Lazy<TarEchoFx> tar;
	sons4::Lazy<DuoShiftFx> duo;
	sons4::Lazy<BiasTubeFx> tube;
	template <class F>
	void each(F f) {
		f(P_STRETCH, stretch);
		f(P_WEARLOOP, loop);
		f(P_MEMDRIFT, drift);
		f(P_TARECHO, tar);
		f(P_DUOSHIFT, duo);
		f(P_BIASTUBE, tube);
	}
	void serviceUi(int chosen, int asked, float sr) {
		each([&](int p, auto& z) { z.service(chosen == p || asked == p, sr); });
	}
	bool ready(int p) {
		bool ok = true;
		each([&](int k, auto& z) {
			if (k == p)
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
		each([&](int k, auto& z) {
			if ((k == p || p < 0) && z.audio)
				z.audio->reset();
		});
	}
	int latency(int p) const { return p == P_BIASTUBE ? BiasTubeFx::latency() : 0; }
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		switch (p) {
			case P_STRETCH: stretch.audio->process(l, r, q, mono, c); break;
			case P_WEARLOOP: loop.audio->process(l, r, q, mono, c); break;
			case P_MEMDRIFT: drift.audio->process(l, r, q, mono, c); break;
			case P_TARECHO: tar.audio->process(l, r, q, mono, c); break;
			case P_DUOSHIFT: duo.audio->process(l, r, q, mono, c); break;
			case P_BIASTUBE: tube.audio->process(l, r, q, mono, c); break;
			default: break;
		}
	}
};
/// Seconds of nothing in and nothing out before it may sleep: what a memory may still say.
inline float idleSeconds(int p) {
	switch (p) {
		case P_STRETCH: return 10.5f;
		case P_WEARLOOP: return 5.6f;
		case P_MEMDRIFT: return 5.f;
		case P_TARECHO: return 2.f;
		case P_DUOSHIFT: return 5.3f;
		default: return 0.15f;  // the grid lets go
	}
}
/// How far over what comes in the guard lets it go: +6 dB; WEARLOOP never held (its
/// layers are what came in, and HOLD goes on when nothing does).
inline float allow(int p) { return p == P_WEARLOOP ? 0.f : 2.f; }
/// The settings whose value is a size of the world. False: a percent will do.
inline bool valueText(int p, int k, float v, char* out, size_t size) {
	auto time = [&](float t) {
		std::snprintf(out, size, t < 1.f ? "%.0f ms" : "%.2f s", static_cast<double>(t < 1.f ? 1000.f * t : t));
		return true;
	};
	if (p == P_STRETCH && k == 0) {
		const float s = StretchFx::speedOf(v);
		if (s <= 0.f)
			std::snprintf(out, size, "STILL");
		else
			std::snprintf(out, size, s > 0.095f ? "x%.2f" : "x%.3f", static_cast<double>(s));
		return true;
	}
	if (p == P_STRETCH && k == 2) {
		std::snprintf(out, size, "%+.1fst", static_cast<double>(StretchFx::semis(v)));
		return true;
	}
	if (p == P_DUOSHIFT && k < 2) {
		const float s = DuoShiftFx::semis(v);
		if (std::fabs(s) <= 0.5f)
			std::snprintf(out, size, "%+.0f ct", static_cast<double>(100.f * s));
		else
			std::snprintf(out, size, "%+.0f st", static_cast<double>(s));
		return true;
	}
	if (p == P_MEMDRIFT && k == 0)
		return time(MemDriftFx::seconds(v));
	if (p == P_TARECHO && k == 0)
		return time(TarEchoFx::seconds(v));
	return false;
}

}  // namespace ins26

/// The six entries of core::kInsertSpecs.
#define X2512_INSERT_SPECS                                                                                                     \
	{"STRETCH", "STRETCH", "Slows what plays, its pitch kept (each EVERY starts from now; SMEAR = a pad; FREEZE = a drone)", IFAM_DESIGN, 8, \
	 {{"SPEED", "SPEED", 0.6667f, 0, nullptr},                                                                                \
	  {"EVERY", "EVERY", 2.f, ins26::kEverySteps, ins26::kLabelsEvery},                                                       \
	  {"PITCH", "PITCH", 0.5f, 0, kInsertBipolar},                                                                            \
	  {"SIZE", "SIZE", 0.45f, 0, nullptr},                                                                                    \
	  {"ALGO", "ALGO", 0.f, 2, ins26::kLabelsStretch},                                                                        \
	  {"QUALITY", "QUALITY", 0.f, ins26::kQualities, ins26::kLabelsQuality},                                                  \
	  {"SPREAD", "SPREAD", 0.35f, 0, nullptr},                                                                                \
	  {"FREEZE", "FREEZE", 0.f, 2, ins26::kLabelsStill}},                                                                     \
	 {0, 1, 2, 4, 7}},                                                                                                        \
	{"WEARLOOP", "WEARLOOP", "Loop on the clock, layer over layer, that wears (TRICK plays eighths of it wrong, and records it)", IFAM_GLITCH, 8, \
	 {{"LENGTH", "LENGTH", 3.f, ins26::kLoopLens, ins26::kLabelsLoopLen},                                                      \
	  {"KEEP", "KEEP", 0.72f, 0, nullptr},                                                                                    \
	  {"WEAR", "WEAR", 0.3f, 0, nullptr},                                                                                     \
	  {"TRICK", "TRICK", 4.f, ins26::kTricks, ins26::kLabelsTrick},                                                           \
	  {"AMOUNT", "AMOUNT", 0.3f, 0, nullptr},                                                                                 \
	  {"TONE", "TONE", 0.8f, 0, nullptr},                                                                                     \
	  {"LEVEL", "LEVEL", 0.6f, 0, nullptr},                                                                                   \
	  {"HOLD", "HOLD", 0.f, 2, ins26::kLabelsKeepIt}},                                                                        \
	 {1, 2, 3, 4, 7}},                                                                                                        \
	{"MEMDRIFT", "MEMDRIFT", "Drifting memory (four lines that never agree; YIELD: the new pushes the old out)", IFAM_DELAYS, 8, \
	 {{"TIME", "TIME", 0.62f, 0, nullptr},                                                                                    \
	  {"MEMORY", "MEMORY", 0.6f, 0, nullptr},                                                                                 \
	  {"DRIFT", "DRIFT", 0.35f, 0, nullptr},                                                                                  \
	  {"CROSS", "CROSS", 0.5f, 0, nullptr},                                                                                   \
	  {"YIELD", "YIELD", 0.25f, 0, nullptr},                                                                                  \
	  {"TONE", "TONE", 0.6f, 0, nullptr},                                                                                     \
	  {"LEVEL", "LEVEL", 0.6f, 0, nullptr},                                                                                   \
	  {"HOLD", "HOLD", 0.f, 2, ins26::kLabelsKeepIt}},                                                                        \
	 {0, 1, 2, 3, 7}},                                                                                                        \
	{"TARECHO", "TARECHO", "Black chip echo (longer = darker, dirtier; three taps; GROWL: it bends its own clock)", IFAM_DELAYS, 8, \
	 {{"TIME", "TIME", 0.62f, 0, nullptr},                                                                                    \
	  {"DECAY", "DECAY", 0.45f, 0, nullptr},                                                                                  \
	  {"TAPS", "TAPS", 0.5f, 0, nullptr},                                                                                     \
	  {"GROWL", "GROWL", 0.2f, 0, nullptr},                                                                                   \
	  {"GRIT", "GRIT", 0.35f, 0, nullptr},                                                                                    \
	  {"FILTER", "FILTER", 0.7f, 0, nullptr},                                                                                 \
	  {"RESO", "RESO", 0.3f, 0, nullptr},                                                                                     \
	  {"LEVEL", "LEVEL", 0.5f, 0, nullptr}},                                                                                  \
	 {0, 1, 3, 4, 5}},                                                                                                        \
	{"DUOSHIFT", "DUOSHIFT", "Two pitch echoes (cents: a wide doubler; semitones + FEEDBK: one side climbs, one falls)", IFAM_PITCH, 8, \
	 {{"PITCHL", "PITCH L", 0.56f, 0, kInsertBipolar},                                                                        \
	  {"PITCHR", "PITCH R", 0.44f, 0, kInsertBipolar},                                                                        \
	  {"TIME", "TIME", 1.f, ins26::kDuoTimes, ins26::kLabelsDuoTime},                                                         \
	  {"TILT", "TILT", 0.5f, 0, nullptr},                                                                                     \
	  {"FEEDBACK", "FEEDBK", 0.3f, 0, nullptr},                                                                                \
	  {"CROSS", "CROSS", 0.f, 0, nullptr},                                                                                    \
	  {"TONE", "TONE", 0.85f, 0, nullptr},                                                                                    \
	  {"LEVEL", "LEVEL", 0.65f, 0, nullptr}},                                                                                 \
	 {0, 1, 2, 4, 5}},                                                                                                        \
	{"BIASTUBE", "BIASTUBE", "Valve with its BIAS on a knob (starved < clean > flat out; CHOKE: loud strokes shut it)", IFAM_CLIP, 7, \
	 {{"DRIVE", "DRIVE", 0.6f, 0, nullptr},                                                                                   \
	  {"BIAS", "BIAS", 0.34f, 0, nullptr},                                                                                    \
	  {"TYPE", "TYPE", 0.f, ins26::kTubeKinds, ins26::kLabelsTube},                                                           \
	  {"CHOKE", "CHOKE", 0.3f, 0, nullptr},                                                                                   \
	  {"BOOST", "BOOST", 0.f, 2, ins26::kLabelsBoost},                                                                        \
	  {"TONE", "TONE", 0.75f, 0, nullptr},                                                                                    \
	  {"LEVEL", "LEVEL", 0.6f, 0, nullptr}},                                                                                \
	 {0, 1, 2, 3, 5}}
