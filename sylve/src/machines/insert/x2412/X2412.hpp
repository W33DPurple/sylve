#pragma once
// (lot 2412, moteurs) Two reverbs more in the family Reverbs, appended after REV
// DLY (core/Insert.hpp; the keys are what is saved):
//   ERBE      after the Make Noise / soundhack Erbe-Verb (ErbeVerb.hpp)
//   SPACE ST  after the Ursa Major Space Station SST-282 (SpaceStation.hpp)
// The dry plus AMOUNT of the reverb, as the other reverbs of the family. Core's
// buses play the same two (core/SharedFx.hpp). Each is made on the UI thread
// when first wanted (sons4::Lazy). Free of <rack.hpp>.
#include "../sons4/Kit4.hpp"
#include "SpaceStation.hpp"

namespace ins24 {

enum Place { P_ERBE, P_STATION, kX24Fx };
constexpr const char* kLabelsReverse[] = {"FORWARD", "REVERSE"};
constexpr const char* kLabelsLoop[] = {"REVERB", "ECHO"};

struct ErbeFx {
	Erbe e;
	ErbeSet s;
	void setSampleRate(float rate) { e.setSampleRate(rate); }
	void reset() { e.reset(); }
	int latency() const { return 0; }
	/// q: SIZE, DECAY, ABSORB, DEPTH, AMOUNT, PRE-DLY, SPEED, REVERSE.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		s.size = q[0];
		s.decay = q[1];
		s.absorb = q[2];
		s.depth = q[3];
		s.pre = q[5];
		s.speed = q[6];
		s.reverse = q[7] > 0.5f;
		float a = 0.f, b = 0.f;
		e.process(s, l, r, a, b);
		const float g = kErbeLevel * clamp01(q[4]);
		l += g * a;
		r += g * b;
	}
};
struct StationFx {
	Station e;
	StationSet s;
	void setSampleRate(float rate) { e.setSampleRate(rate); }
	void reset() { e.reset(); }
	int latency() const { return 0; }
	/// q: PROGRAM, DECAY, ECHO, MOTION, AMOUNT, LOW, HIGH, LOOP.
	void process(float& l, float& r, const float* q, bool, const sons4::Ctx&) {
		s.pattern = sons4::pos(q[0], kStationPatterns);
		s.decay = q[1];
		s.echo = q[2];
		s.motion = q[3];
		s.low = q[5];
		s.high = q[6];
		s.mode = q[7];
		float a = 0.f, b = 0.f;
		e.process(s, l, r, a, b);
		const float g = kStationLevel * clamp01(q[4]);
		l += g * a;
		r += g * b;
	}
};

struct InsertFx {
	sons4::Lazy<ErbeFx> erbe;
	sons4::Lazy<StationFx> station;
	template <class F>
	void each(F f) {
		f(P_ERBE, erbe);
		f(P_STATION, station);
	}
	void serviceUi(int chosen, int asked, float sr) {
		each([&](int p, auto& z) { z.service(chosen == p || asked == p, sr); });
	}
	bool ready(int p) { return p == P_ERBE ? erbe.take() : p == P_STATION ? station.take() : true; }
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
	int latency(int) const { return 0; }
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		each([&](int k, auto& z) {
			if (k == p && z.audio)
				z.audio->process(l, r, q, mono, c);
		});
	}
};
/// Seconds of nothing in and nothing out before it may sleep: the pre-delay and a wall, the line.
inline float idleSeconds(int p) { return p == P_ERBE ? 1.3f : 0.3f; }
inline float allow(int) { return 2.f; }

}  // namespace ins24

/// The two entries of core::kInsertSpecs.
#define X2412_INSERT_SPECS                                                                                            \
	{"ERBE", "ERBE", "Erbe Verb (every dimension continuous: SIZE, DECAY past 100 %, ABSORB, DEPTH)", IFAM_REVERB, 8, \
	 {{"SIZE", "SIZE", 0.6f, 0, nullptr},                                                                             \
	  {"DECAY", "DECAY", 0.72f, 0, nullptr},                                                                          \
	  {"ABSORB", "ABSORB", 0.45f, 0, nullptr},                                                                        \
	  {"DEPTH", "DEPTH", 0.4f, 0, kInsertBipolar},                                                                    \
	  {"AMOUNT", "AMOUNT", 0.3f, 0, nullptr},                                                                         \
	  {"PREDLY", "PRE-DLY", 0.05f, 0, nullptr},                                                                       \
	  {"SPEED", "SPEED", 0.4f, 0, nullptr},                                                                           \
	  {"REVERSE", "REVERSE", 0.f, 2, ins24::kLabelsReverse}},                                                         \
	 {0, 1, 2, 3, 4}},                                                                                                \
	{"SPACEST", "SPACE ST", "Space Station (one line of 255 ms, 15 taps that move, 8 heard)", IFAM_REVERB, 8,         \
	 {{"PROGRAM", "PROGRAM", 10.f, ins24::kStationPatterns, ins24::kStationNames},                                    \
	  {"DECAY", "DECAY", 0.6f, 0, nullptr},                                                                           \
	  {"ECHO", "ECHO", 0.7f, 0, nullptr},                                                                             \
	  {"MOTION", "MOTION", 0.4f, 0, nullptr},                                                                         \
	  {"AMOUNT", "AMOUNT", 0.32f, 0, nullptr},                                                                         \
	  {"LOW", "LOW DCY", 0.6f, 0, nullptr},                                                                           \
	  {"HIGH", "HI DCY", 0.5f, 0, nullptr},                                                                           \
	  {"LOOP", "LOOP", 0.f, 2, ins24::kLabelsLoop}},                                                                  \
	 {0, 1, 2, 3, 4}}
