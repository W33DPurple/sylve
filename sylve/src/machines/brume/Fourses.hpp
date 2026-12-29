#pragma once
// BRUME (lot 2512, circuits): FOURSES, four slopes stacked in one tube, each
// bounced by its neighbours; after the Fourses of Peter Blasser (Ciat-Lonbarde,
// Ieaskul F. Mobenthey). Pure C++17, nothing allocated, nothing locked.
//
// Documented (ref/moteurs/fourses/SOURCES.md): four bounds / bounce oscillators
// "stacked on top of each other so that their bounds are mutual", four balls in a
// tube just wide enough; a triangle oscillator = a slope and a test of its bounds;
// closely tuned they give a chaotic fuzz.
// (est.): the floor and the ceiling of the tube, the speeds, the pulse of each
// bounce, how the four are heard.
// Ours: BOUNCE from walls of their own (four plain triangles) to each other's, and
// LOCK, that puts the four back in place every 1, 2, 4 .. turns of the note held:
// the figure is as mad inside, the note stays the note. FREE = the circuit.
#include "../../core/MoteurParts.hpp"

namespace brume {
namespace fourses {

enum FoursesN { FO_RATES, FO_BOUNCE, FO_LOCK, FO_PULSE, FO_DRIFT, FO_WIDE, FO_COUNT };
constexpr int kLocks = 6;
constexpr const char* kLockSteps = "1|2|4|8|16|FREE";
constexpr int kV = 8, kTick = 16;

struct Fourses {
	struct Tube {
		float x[4], d[4], r[4] = {}, turn = 0.f, drift[4] = {}, even = 1.f, note = 0.f;
		core::mot::Edge l, h;
		core::mot::Dc dcl, dch;
		bool live = false;
		void place() {
			for (int i = 0; i < 4; i++) {
				x[i] = 0.25f * static_cast<float>(i) + 0.001f;  // each at the foot of its quarter, going up
				d[i] = 1.f;
			}
		}
	};
	Tube tube[kV];
	float sr = 48000.f, bounce = 0.7f, pulse = 0.2f, dBounce = 0.f, dPulse = 0.f, tl[4] = {}, tr[4] = {};
	int count = 0;
	uint32_t rng = 0xF00E5u;
	void setSampleRate(float rate) {
		sr = rate;
		for (Tube& t : tube) {
			t.dcl.setSampleRate(rate);
			t.dch.setSampleRate(rate);
		}
		reset();
	}
	void rest(Tube& t) {
		t.live = false;
		t.l.reset();
		t.h.reset();
		t.dcl.reset();
		t.dch.reset();
		t.turn = 0.f;
		t.place();
	}
	void reset() {
		for (Tube& t : tube)
			rest(t);
		count = 0;
	}
	float bi() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(static_cast<int32_t>(rng)) * (1.f / 2147483648.f);
	}
	template <class In>
	void tick(const In& in, bool first) {
		using core::mot::clamp;
		const float* n = in.native;
		const float rates = clamp(n[FO_RATES], 0.f, 1.f), drift = clamp(n[FO_DRIFT], 0.f, 1.f), wide = clamp(n[FO_WIDE], 0.f, 1.f);
		dBounce = (clamp(n[FO_BOUNCE], 0.f, 1.f) - bounce) * (first ? 1.f : 0.1f) / kTick;
		dPulse = (clamp(n[FO_PULSE], 0.f, 1.f) - pulse) * (first ? 1.f : 0.1f) / kTick;
		// TIMBRE: all four faster, up to three octaves; POSITION: which are heard.
		const float speed = core::mot::exp2(3.f * clamp(in.timbre, 0.f, 1.f)), at = 3.f * clamp(in.position, 0.f, 1.f);
		for (int i = 0; i < 4; i++) {
			const float w = 0.25f + 0.75f / (1.f + 2.f * (static_cast<float>(i) - at) * (static_cast<float>(i) - at));
			const float pan = (i & 1 ? 0.7f : -0.7f) * wide * (i < 2 ? 1.f : -0.6f);
			tl[i] += (w * (1.f - pan) - tl[i]) * (first ? 1.f : 0.1f);
			tr[i] += (w * (1.f + pan) - tr[i]) * (first ? 1.f : 0.1f);
		}
		for (int v = 0; v < kV; v++) {
			Tube& t = tube[v];
			if (in.v[v].amp <= 0.f) {
				if (t.live)
					rest(t);
				continue;
			}
			t.live = true;
			const float hz = in.v[v].hz * (in.pitchCents == 0.f ? 1.f : core::mot::exp2(in.pitchCents / 1200.f));
			t.note = clamp(hz / sr, 0.f, 0.4f);
			t.even = core::mot::exp2(-0.15f * clamp(std::log2(std::fmax(hz, 8.f) / 261.6256f), -4.f, 4.f));
			for (int i = 0; i < 4; i++) {
				t.drift[i] += (bi() - t.drift[i]) * 0.004f;
				// 1 : 1 : 1 : 1 at the bottom of RATES, 1 : 2.5 : 4 : 5.5 at the top; the first is the note at TIMBRE 0
				const float ratio = 1.f + 1.5f * rates * static_cast<float>(i);
				t.r[i] = clamp(0.5f * t.note * speed * ratio * (1.f + 1.2f * drift * t.drift[i]), 0.f, 0.11f);
			}
		}
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		if (in.sampleRate != sr)
			setSampleRate(in.sampleRate);
		if (count == 0)
			tick(in, tl[0] == 0.f && tr[0] == 0.f);
		count = count + 1 >= kTick ? 0 : count + 1;
		bounce = std::fmin(bounce + dBounce, 1.f);
		pulse += dPulse;
		const int lock = static_cast<int>(core::mot::clamp(in.native[FO_LOCK] + 0.5f, 0.f, kLocks - 0.5f));
		const float every = lock >= kLocks - 1 ? 1e9f : static_cast<float>(1 << lock);
		const float tri = 5.2f * (1.f - 0.6f * pulse), sq = 0.42f * pulse;
		l = r = 0.f;
		for (int v = 0; v < kV; v++) {
			Tube& t = tube[v];
			if (!t.live)
				continue;
			float jl = 0.f, jr = 0.f;  // the jumps of this sample (their moment: half a sample back, est.)
			for (int i = 0; i < 4; i++)
				t.x[i] += t.d[i] * t.r[i];
			for (int i = 0; i < 4; i++) {
				const float foot = 0.25f * static_cast<float>(i);
				const float lo = i ? foot + bounce * (t.x[i - 1] - foot) : 0.f;
				const float hi = i < 3 ? foot + 0.25f + bounce * (t.x[i + 1] - foot - 0.25f) : 1.f;
				const float was = t.d[i];
				if (t.x[i] >= hi) {
					t.d[i] = -1.f;
					t.x[i] = std::fmax(2.f * hi - t.x[i], std::fmin(lo, hi));
				}
				else if (t.x[i] <= lo) {
					t.d[i] = 1.f;
					t.x[i] = std::fmin(2.f * lo - t.x[i], hi);
				}
				// (lot 27) In the tube, always: BOUNCE at 100 % landed a rounding over 1 and the four pushed one
				// another out of it, further at every bounce (Hive: 80 V in the layer).
				t.x[i] = core::mot::clamp(t.x[i], 0.f, 1.f);
				if (t.d[i] != was) {
					const float a = sq * (t.d[i] - was);
					jl += a * tl[i];
					jr += a * tr[i];
				}
			}
			t.turn += t.note;
			float xb = 0.5f;
			const bool back = t.turn >= every;
			if (back) {
				t.turn = std::fmin(t.turn - every, 1.f);
				xb = t.note > 0.f ? core::mot::clamp(t.turn / t.note, 0.f, 1.f) : 0.f;
				float wasX[4], wasD[4];
				for (int i = 0; i < 4; i++) {
					wasX[i] = t.x[i];
					wasD[i] = t.d[i];
				}
				t.place();
				for (int i = 0; i < 4; i++) {
					t.x[i] += t.r[i] * xb;
					const float a = tri * (t.x[i] - wasX[i]) + sq * (t.d[i] - wasD[i]);
					jl += a * tl[i];
					jr += a * tr[i];
				}
			}
			if (jl != 0.f || jr != 0.f) {
				t.l.step(jl, xb);
				t.h.step(jr, xb);
			}
			float yl = 0.f, yr = 0.f;
			for (int i = 0; i < 4; i++) {
				const float a = tri * (t.x[i] - 0.125f - 0.25f * static_cast<float>(i)) + sq * t.d[i];
				yl += a * tl[i];
				yr += a * tr[i];
			}
			const float g = in.v[v].amp * t.even * kLevel;
			l += g * t.dcl.process(t.l.out(yl));
			r += g * t.dch.process(t.h.out(yr));
		}
	}
	static constexpr float kLevel = 0.5f;
};

}  // namespace fourses
}  // namespace brume
