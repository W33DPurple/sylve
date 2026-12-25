#pragma once
// (2026-11-19, FIX5, agent core) HARDGATE: a noise gate / expander as an
// insert (the GATE of the inserts is a trance gate on the tempo). The level of
// what comes in (both sides linked, through a high pass on the side chain: SC
// HP) opens the gate above THRESH (-80 .. -10 dBFS, 10 V = 0 dBFS) and closes
// it 4 dB under (hysteresis: no chatter); once open it stays HOLD (0 .. 500 ms)
// after the level fell, then goes down over RELEASE (5 .. 1000 ms) to RANGE
// under (0 .. 80 dB: 80 = shut). ATTACK: 0.1 .. 20 ms to open.
// Uses: the tails of the house's reverbs cut short on a snare (the gated
// reverb of the eighties: the insert in POST after the machine's reverb, HOLD
// 200-300 ms, RELEASE short), a hiss or a hum between the notes, a pad chopped
// by the hits of what plays. Open, it is the sound as it came (unity).
// Free of <rack.hpp>; nothing allocates in process().
#include "../sons4/Kit4.hpp"

namespace fix5 {

enum GateKnob { HG_THRESH, HG_RANGE, HG_ATTACK, HG_HOLD, HG_RELEASE, HG_SCHP, kGateKnobs };
constexpr int kGateScHps = 4;
constexpr float kGateScHpHz[kGateScHps] = {0.f, 60.f, 150.f, 400.f};
constexpr const char* kLabelsGateScHp[kGateScHps] = {"OFF", "60 HZ", "150 HZ", "400 HZ"};

struct HardGate {
	float sr = 48000.f;
	sons4::Biquad hp;
	int hpFor = -1;
	float env = 0.f, gainDb = -80.f, envRel = 0.f;
	bool open = false;
	int holdLeft = 0;

	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		envRel = sons4::lag(0.010f, sr);
		hpFor = -1;
		reset();
	}
	void reset() {
		hp.reset();
		env = 0.f;
		open = false;
		holdLeft = 0;
		gainDb = -80.f;
	}
	/// The gain the gate gives now (dB), for the tests.
	float gainNowDb() const { return gainDb; }
	void process(float& l, float& r, const float* q, bool mono) {
		int h = sons4::pos(q[HG_SCHP], kGateScHps);
		if (h != hpFor) {
			hpFor = h;
			if (h > 0)
				hp.set(sons4::Biquad::HP, kGateScHpHz[h], 0.7071f, sr);
			hp.reset();
		}
		float x = mono ? l : 0.5f * (l + r);
		if (h > 0)
			x = hp.process(x);
		float a = std::fabs(x);
		env = a > env ? a : env + envRel * (a - env);  // peak, 10 ms down
		float lvl = sons4::gainToDb(env * 0.1f);       // dBFS (10 V = 0)
		float thr = -80.f + 70.f * sons4::clamp01(q[HG_THRESH]);
		if (lvl > thr) {
			open = true;
			holdLeft = static_cast<int>(0.5f * sons4::clamp01(q[HG_HOLD]) * sr);
		}
		else if (open && lvl < thr - 4.f) {
			if (holdLeft > 0)
				holdLeft--;
			else
				open = false;
		}
		float range = 80.f * sons4::clamp01(q[HG_RANGE]);
		float want = open ? 0.f : -range;
		// (lot 0812E) powF of core/FastMathD.hpp: the library's floats, faster
		float attS = 0.0001f * fastd::powF(200.f, sons4::clamp01(q[HG_ATTACK]));   // 0.1 .. 20 ms
		float relS = 0.005f * fastd::powF(200.f, sons4::clamp01(q[HG_RELEASE]));  // 5 .. 1000 ms
		// The gain moves in decibels: 80 dB in ATTACK up, in RELEASE down.
		float step = 80.f / ((want > gainDb ? attS : relS) * sr);
		if (want > gainDb)
			gainDb = std::min(want, gainDb + step);
		else
			gainDb = std::max(want, gainDb - step);
		float g = gainDb <= -79.9f ? 0.f : sons4::dbToGain(gainDb);
		l *= g;
		r = mono ? l : r * g;
	}
};

}  // namespace fix5
