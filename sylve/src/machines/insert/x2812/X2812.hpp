#pragma once
// (lot 2812, effets) Two inserts more, at the end of the list (core/Insert.hpp; the keys are what is saved):
//   ORBIT3D   the sound at a place around the head, standing or going round (Orbit.hpp), Modulation
//   CLEANUP   a take made clean: hiss, hum, clicks, room (Cleanup.hpp), EQ & Tone
// Each is made on the UI thread when first wanted (sons4::Lazy). Free of <rack.hpp>.
#include "Cleanup.hpp"
#include "Orbit.hpp"

#include <cstdio>

namespace ins30 {

enum Place { P_ORBIT, P_CLEANUP, kX30Fx };
constexpr const char* kLabelsOffOn[2] = {"OFF", "ON"};

struct InsertFx {
	sons4::Lazy<OrbitFx> orbit;
	sons4::Lazy<CleanupFx> cleanup;
	template <class F>
	void each(F f) {
		f(P_ORBIT, orbit);
		f(P_CLEANUP, cleanup);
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
	int latency(int p) const { return p == P_CLEANUP ? CleanupFx::latency() : 0; }
	void process(int p, float& l, float& r, const float* q, bool mono, const sons4::Ctx& c) {
		if (p == P_ORBIT)
			orbit.audio->process(l, r, q, mono, c);
		else if (p == P_CLEANUP)
			cleanup.audio->process(l, r, q, mono, c);
	}
};
/// Seconds of nothing in and nothing out before it may sleep.
inline float idleSeconds(int p) { return p == P_ORBIT ? 1.f : 0.25f; }
inline float allow(int) { return 1.8f; }
inline bool valueText(int p, int k, float v, char* out, size_t size) {
	auto say = [&](const char* form, float x) {
		std::snprintf(out, size, form, static_cast<double>(x));
		return true;
	};
	if (p == P_ORBIT) {
		if (k == 0) {
			const float d = OrbitFx::degrees(v), a = std::fabs(d);
			if (a < 4.f || a > 176.f)
				return std::snprintf(out, size, a < 4.f ? "FRONT" : "BACK") > 0;
			return say(d < 0.f ? "L %.0f" : "R %.0f", a);
		}
		if (k == 1) {
			const float h = OrbitFx::height(v);
			return std::fabs(h) < 2.f ? std::snprintf(out, size, "EARS") > 0 : say(h > 0.f ? "UP %.0f" : "DOWN %.0f", std::fabs(h));
		}
		return k == 2 && say("%.1f m", OrbitFx::metres(v));
	}
	if (p == P_CLEANUP)
		return k == 0 ? say("-%.0f dB", 32.f * sons4::clamp01(v)) : false;
	return false;
}

}  // namespace ins30

/// The two entries of core::kInsertSpecs.
#define X2812_INSERT_SPECS \
	{"ORBIT3D", "3D", "3D: the sound around your head, for headphones (TURN: where, RATE and PATH: it goes round on the tempo)", IFAM_SPACE, 8, {{"TURN", "TURN", 0.68f, 0, kInsertBipolar}, \
	  {"HEIGHT", "HEIGHT", 0.5f, 0, kInsertBipolar}, \
	  {"FAR", "FAR", 0.4f, 0, nullptr}, \
	  {"RATE", "RATE", 5.0f, ins30::kOrbitRates, ins30::kLabelsOrbitRate}, \
	  {"PATH", "PATH", 0.0f, ins30::kOrbitPaths, ins30::kLabelsOrbitPath}, \
	  {"SIZE", "SIZE", 0.3f, 0, nullptr}, \
	  {"ROOM", "ROOM", 0.25f, 0, nullptr}, \
	  {"BASS", "BASS MID", 1.0f, 2, ins30::kLabelsOffOn}}, \
	 {0, 1, 2, 3, 4}}, \
	{"CLEANUP", "CLEANUP", "Cleans a take: hiss, hum, clicks, the room (LISTEN: what is taken away; 25 ms late)", IFAM_MIXTOOLS, 7, {{"HISS", "HISS", 0.5f, 0, nullptr}, \
	  {"SENS", "SENS", 0.5f, 0, kInsertBipolar}, \
	  {"LEARN", "LEARN", 0.0f, 2, ins30::kLabelsLearn}, \
	  {"TAIL", "ROOM", 0.0f, 0, nullptr}, \
	  {"HUM", "HUM", 0.0f, 3, ins30::kLabelsHum}, \
	  {"CLICKS", "CLICKS", 0.0f, 0, nullptr}, \
	  {"LISTEN", "LISTEN", 0.0f, 2, ins30::kLabelsOffOn}}, \
	 {0, 3, 5, 4, 6}}
