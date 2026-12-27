#pragma once
// (lot 2412, moteurs 2) RESONA, an engine of BRUME: a resonator for each note held,
// struck on the note and on the tempo, breathed on, or excited by the layer's
// SOURCE (another column, another machine). The resonators are Mutable
// Instruments' Rings, (c) Emilie Gillet, MIT licence: moteurs/Resona.hpp has the
// notice; ref/moteurs/resona/SOURCES.md says what each part comes from.
#include "../moteurs/Resona.hpp"
#include "Memo.hpp"

namespace brume {
namespace resona {

enum ResonaN { RE_MODEL, RE_STRUCT, RE_DAMP, RE_BREATH, RE_STRIKE, RE_WIDE, RE_COUNT };
constexpr const char* kStrikeSteps = "NOTE|4 BARS|2 BARS|BAR|HALF|BEAT|8TH";
constexpr int kV = 8;
/// Towards the level of the neighbours (measured by tests/moteurs/resona.cpp).
constexpr float kLevel[moteurs::rings::kModels] = {1.8f, 0.8f, 2.2f, 1.5f, 0.64f};

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

struct Pad {
	moteurs::rings::Voice v[kV];
	bool on[kV] = {}, live[kV] = {};
	long at = -1;     // the strike last given
	int turn = 0;     // the notes struck one after the other when the tempo strikes
	Memo bent;        // (corr3) the PITCH target and the pitch envelope
	float sr = 48000.f;
	void setSampleRate(float rate) {
		sr = rate;
		for (auto& x : v)
			x.setSampleRate(rate);
		reset();
	}
	void reset() {
		for (int i = 0; i < kV; i++) {
			v[i].reset();
			on[i] = live[i] = false;
		}
		at = -1;
		turn = 0;
	}
	template <class In>
	void process(const In& in, float& l, float& r) {
		l = r = 0.f;
		const float* n = in.native;
		moteurs::rings::Setting s;
		s.model = static_cast<int>(n[RE_MODEL] + 0.5f);
		s.model = s.model < 0 ? 0 : (s.model >= moteurs::rings::kModels ? moteurs::rings::kModels - 1 : s.model);
		s.structure = clamp01(n[RE_STRUCT]);
		s.damping = clamp01(n[RE_DAMP]);
		s.breath = clamp01(n[RE_BREATH]);
		s.brightness = clamp01(in.timbre);
		s.position = clamp01(in.position);
		s.tonicHz = in.rootHz;
		s.modes = 24;  // eight notes at once: the first twenty-four modes
		// The tempo's strike: one note of the chord each time, from the lowest pad up.
		static const float kEvery[7] = {0.f, 16.f, 8.f, 4.f, 2.f, 1.f, 0.5f};
		int st = static_cast<int>(n[RE_STRIKE] + 0.5f);
		st = st < 0 ? 0 : (st > 6 ? 6 : st);
		int struck = -1;
		if (st > 0) {
			const long now = static_cast<long>(std::floor(in.beat / kEvery[st]));
			if (now != at && at >= 0)
				for (int k = 0; k < kV && struck < 0; k++) {
					const int i = (turn + k) % kV;
					if (in.v[i].on)
						struck = i;
				}
			at = now;
			if (struck >= 0)
				turn = (struck + 1) % kV;
		}
		else
			at = -1;
		const float src = in.srcOn ? (in.srcL + in.srcR) * in.feed : 0.f;
		const float wide = clamp01(n[RE_WIDE]);
		const float pitch = in.pitchCents == 0.f ? 1.f : bent.exp2(in.pitchCents / 1200.f);
		for (int i = 0; i < kV; i++) {
			const auto& x = in.v[i];
			const bool rise = x.on && !on[i];
			on[i] = x.on;
			if (x.amp <= 0.f && !x.on) {
				if (live[i]) {
					v[i].reset();
					live[i] = false;
				}
				continue;
			}
			live[i] = true;
			if (rise)
				v[i].hit(0.9f);
			else if (i == struck)
				v[i].hit(0.7f);
			float a = 0.f, b = 0.f;
			v[i].process(x.hz * pitch, s, src, a, b);
			// (corr3) the level of the model heard: the old one until its duck ends
			const float g = kLevel[v[i].duck.now] * x.amp, mid = (a - b) * g, side = (a + b) * g * wide * (i & 1 ? -1.f : 1.f);
			l += mid + side;
			r += mid - side;
		}
	}
};

}  // namespace resona
}  // namespace brume
