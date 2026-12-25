#pragma once
// (lot 2412, moteurs) Six inserts more, appended after SPACE ST (core/Insert.hpp;
// the keys are what is saved):
//   XONE      the filter of a DJ's table (Xone.hpp), Filters
//   MIST      a cloud of grains (Mist.hpp), Sound Design
//   BLACKHL   the Blackhole (Blackhole.hpp), Reverbs; Core's buses play it too
//   MICROLP   small loops and grains on the clock (Microcosm.hpp), Glitch
//   GENLOSS   a worn cassette (GenLoss.hpp), Tape & Amp
//   ECHOPHN   an echo and a pitch round each other (Echophon.hpp), Sync Delays
// Each is made on the UI thread when first wanted (sons4::Lazy). Free of <rack.hpp>.
#include "Blackhole.hpp"
#include "Echophon.hpp"
#include "GenLoss.hpp"
#include "Microcosm.hpp"
#include "Mist.hpp"
#include "Xone.hpp"

#include <cstdio>

namespace ins25 {

enum Place { P_XONE, P_MIST, P_HOLE, P_MICRO, P_GENLOSS, P_ECHOPHN, kX25Fx };

struct InsertFx {
	sons4::Lazy<XoneFx> xone;
	sons4::Lazy<MistFx> mist;
	sons4::Lazy<HoleFx> hole;
	sons4::Lazy<MicroFx> micro;
	sons4::Lazy<GenLossFx> genloss;
	sons4::Lazy<EchophonFx> echophn;
	template <class F>
	void each(F f) {
		f(P_XONE, xone);
		f(P_MIST, mist);
		f(P_HOLE, hole);
		f(P_MICRO, micro);
		f(P_GENLOSS, genloss);
		f(P_ECHOPHN, echophn);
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
	int latency(int p) const { return p == P_GENLOSS && genloss.audio ? genloss.audio->latency() : 0; }
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		switch (p) {
			case P_XONE: xone.audio->process(l, r, q, mono, c); break;
			case P_MIST: mist.audio->process(l, r, q, mono, c); break;
			case P_HOLE: hole.audio->process(l, r, q, mono, c); break;
			case P_MICRO: micro.audio->process(l, r, q, mono, c); break;
			case P_GENLOSS: genloss.audio->process(l, r, q, mono, c); break;
			case P_ECHOPHN: echophn.audio->process(l, r, q, mono, c); break;
			default: break;
		}
	}
};
/// Seconds of nothing in and nothing out before it may sleep: what a memory may still say.
inline float idleSeconds(int p) {
	switch (p) {
		case P_XONE: return 0.05f;
		case P_MIST: return 9.f;     // a grain of 4 s from 5 s ago
		case P_HOLE: return 5.f;     // the pre-delay and the inverse decay
		case P_MICRO: return 10.f;
		case P_GENLOSS: return 1.5f;
		default: return 6.5f;        // the longest echo
	}
}
inline float allow(int) { return 2.f; }
/// The settings whose value is a size of the world: Hz, semitones, a time. False: a percent will do.
inline bool valueText(int p, int k, float v, char* out, size_t size) {
	if (p == P_XONE && k == 0) {
		const float hz = Xone::hz(v);
		if (v >= 0.9995f || v <= 0.0005f)
			std::snprintf(out, size, "%s", v > 0.5f ? "TOP" : "BOTTOM");
		else
			std::snprintf(out, size, hz < 1000.f ? "%.0f Hz" : "%.1f kHz", static_cast<double>(hz < 1000.f ? hz : 0.001f * hz));
		return true;
	}
	if ((p == P_MIST && k == 2) || (p == P_ECHOPHN && k == 1)) {
		const float st = p == P_MIST ? std::round(480.f * clamp01(v)) * 0.1f - 24.f : EchophonFx::semis(v);
		std::snprintf(out, size, "%+.1fst", static_cast<double>(st));
		return true;
	}
	if (p == P_MIST && k == 1) {
		const float t = 0.03f * std::exp2(7.06f * clamp01(v));
		std::snprintf(out, size, t < 1.f ? "%.0f ms" : "%.1f s", static_cast<double>(t < 1.f ? 1000.f * t : t));
		return true;
	}
	if (p == P_HOLE && k == 2 && v > 0.9f) {
		std::snprintf(out, size, "%s", v > 0.97f ? "FREEZE" : "INFINITE");
		return true;
	}
	return false;
}

}  // namespace ins25

/// The six entries of core::kInsertSpecs.
#define X2412B_INSERT_SPECS                                                                                                    \
	{"XONE", "XONE", "DJ filter (LPF, BPF, HPF, notch, phase; RESO mild to wild; fully open it is not there)", IFAM_FILTER, 5, \
	 {{"FREQ", "FREQ", 1.f, 0, nullptr},                                                                                      \
	  {"RESO", "RESO", 0.5f, 0, nullptr},                                                                                     \
	  {"TYPE", "TYPE", 0.f, ins25::XT_COUNT, ins25::kLabelsXone},                                                             \
	  {"LFO", "LFO", 0.f, 0, nullptr},                                                                                        \
	  {"RATE", "RATE", 4.f, ins25::kXoneRates, ins25::kLabelsXoneRate}},                                                      \
	 {0, 1, 2, 3, 4}},                                                                                                        \
	{"MIST", "MIST", "Cloud of grains (DENSITY regular < none > by chance, SHAPE gate to blur, fed back)", IFAM_DESIGN, 8,      \
	 {{"DENSITY", "DENSITY", 0.78f, 0, kInsertBipolar},                                                                        \
	  {"SIZE", "SIZE", 0.3f, 0, nullptr},                                                                                     \
	  {"PITCH", "PITCH", 0.5f, 0, kInsertBipolar},                                                                            \
	  {"POS", "POSITION", 0.05f, 0, nullptr},                                                                                 \
	  {"SHAPE", "SHAPE", 0.55f, 0, nullptr},                                                                                  \
	  {"FEEDBACK", "FEEDBK", 0.2f, 0, nullptr},                                                                                 \
	  {"SPACE", "SPACE", 0.25f, 0, nullptr},                                                                                  \
	  {"FREEZE", "FREEZE", 0.f, 2, ins25::kLabelsFreeze}},                                                                    \
	 {0, 1, 2, 4, 7}},                                                                                                        \
	{"BLACKHL", "BLACKHL", "Black hole reverb (GRAVITY inverse < > regular, FEEDBK then infinite, then frozen)", IFAM_REVERB, 8, \
	 {{"GRAVITY", "GRAVITY", 0.72f, 0, kInsertBipolar},                                                                        \
	  {"SIZE", "SIZE", 0.6f, 0, nullptr},                                                                                     \
	  {"FEEDBACK", "FEEDBK", 0.f, 0, nullptr},                                                                                  \
	  {"MOTION", "MOTION", 0.35f, 0, nullptr},                                                                                \
	  {"AMOUNT", "AMOUNT", 0.3f, 0, nullptr},                                                                                 \
	  {"PREDLY", "PRE-DLY", 0.f, 0, nullptr},                                                                                 \
	  {"LOW", "LOW", 0.5f, 0, kInsertBipolar},                                                                                \
	  {"HIGH", "HIGH", 0.5f, 0, kInsertBipolar}},                                                                             \
	 {0, 1, 2, 3, 4}},                                                                                                        \
	{"MICROLP", "MICROLP", "Micro loops on the clock (17 ways: mosaic, haze, tunnel, sub drone, strum, arp...)", IFAM_GLITCH, 8, \
	 {{"EFFECT", "EFFECT", 0.f, ins25::MC_COUNT, ins25::kLabelsMicro},                                                         \
	  {"ACTIVITY", "ACTIVITY", 0.55f, 0, nullptr},                                                                            \
	  {"REPEATS", "REPEATS", 0.35f, 0, nullptr},                                                                              \
	  {"TIME", "TIME", 1.f, ins25::kMicroTimes, ins25::kLabelsMicroTime},                                                     \
	  {"FILTER", "FILTER", 1.f, 0, nullptr},                                                                                  \
	  {"SHAPE", "SHAPE", 0.5f, 0, kInsertBipolar},                                                                            \
	  {"SPACE", "SPACE", 0.2f, 0, nullptr},                                                                                   \
	  {"HOLD", "HOLD", 0.f, 2, ins25::kLabelsHold}},                                                                          \
	 {0, 1, 2, 3, 7}},                                                                                                        \
	{"GENLOSS", "GENLOSS", "Worn cassette (MODEL the machine, FAILURE holes and snags, STOP)", IFAM_TAPEAMP, 8,                 \
	 {{"MODEL", "MODEL", 1.f, ins25::kDecks, ins25::kLabelsDeck},                                                              \
	  {"WOW", "WOW", 0.3f, 0, nullptr},                                                                                       \
	  {"FLUTTER", "FLUTTER", 0.25f, 0, nullptr},                                                                              \
	  {"SATUR", "SATURATE", 0.35f, 0, nullptr},                                                                               \
	  {"FAILURE", "FAILURE", 0.3f, 0, nullptr},                                                                               \
	  {"NOISE", "NOISE", 0.25f, 0, nullptr},                                                                                  \
	  {"SPREAD", "SPREAD", 0.4f, 0, nullptr},                                                                                 \
	  {"STOP", "STOP", 0.f, 2, ins25::kLabelsStop}},                                                                          \
	 {0, 1, 3, 4, 7}},                                                                                                        \
	{"ECHOPHN", "ECHOPHN", "Echo and pitch (FEEDBK < spiral: each turn moved again | > echo; FREEZE, still played)", IFAM_DELAYS, 6, \
	 {{"TIME", "TIME", 7.f, ins25::kEchoTimes, ins25::kLabelsEchoTime},                                                        \
	  {"PITCH", "PITCH", 0.5f, 0, kInsertBipolar},                                                                            \
	  {"FEEDBACK", "FEEDBK", 0.7f, 0, kInsertBipolar},                                                                          \
	  {"HEADS", "HEADS", 0.4f, 0, nullptr},                                                                                   \
	  {"TONE", "TONE", 0.75f, 0, nullptr},                                                                                    \
	  {"FREEZE", "FREEZE", 0.f, 2, ins25::kLabelsEchoFreeze}},                                                                \
	 {0, 1, 2, 3, 5}}
