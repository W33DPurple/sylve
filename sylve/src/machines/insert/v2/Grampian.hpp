#pragma once
// (lot2012 reverbes) GRAMPIAN 636 of the inserts (machines/insert/v2/Reverbs.hpp),
// in a header of its own so that Core's send buses play the same engine
// (core/SharedFx.hpp, TYPE GRAMPIAN) without the insert's other reverbs.
#include "Common.hpp"
#include "../../easel/Spring.hpp"

namespace insv2 {

/// GRAMPIAN 636: the preamp (an asymmetric germanium stage: even harmonics,
/// soft then hard) and two springs.
constexpr const char* kLabelsGrampDry[] = {"CLEAN", "DRIVEN"};
constexpr const char* kLabelsSize3[] = {"SHORT", "MEDIUM", "LONG"};
struct Grampian {
	easel::SpringLine a, b;
	housefx::OnePole tone[2], dc[2];
	float sr = 48000.f, atTone = -1.f;
	int size = -1;
	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		size = -1;
		atTone = -1.f;
		configure(1);
		dc[0].set(15.f, sr);
		dc[1].set(15.f, sr);
		reset();
	}
	void configure(int sz) {
		if (sz == size)
			return;
		size = sz;
		static const float kScale[3] = {0.7f, 1.f, 1.5f};
		a.configure(0.029f * kScale[sz], sr, 0x2468ACEu);
		b.configure(0.037f * kScale[sz], sr, 0x13579BDu);
	}
	void reset() {
		a.clear();
		b.clear();
		for (int c = 0; c < 2; c++) {
			tone[c].reset();
			dc[c].reset();
		}
	}
	int latency() const { return 0; }
	/// The preamp on `x` volts, `d` 0..1.
	static float pre(float x, float d) {
		float k = 0.15f + 1.2f * d * d;
		const float bias = 0.25f;
		float y = std::tanh(k * x + bias) - std::tanh(bias);
		// Unity for a small signal at a low drive; the saturated stage brought up to about 4 V.
		return y * std::max(1.f / (0.94f * k), 3.3f);
	}
	/// q: DRIVE, REVERB, TONE, SIZE, DRY.
	void process(float& l, float& r, const float* q, bool mono, const sons4::Ctx&) {
		configure(pos(q[3], 3));
		if (q[2] != atTone) {
			atTone = q[2];
			tone[0].set(expMap(q[2], 800.f, 7000.f), sr);
			tone[1].set(expMap(q[2], 800.f, 7000.f), sr);
		}
		float d = clampf(q[0], 0.f, 1.f);
		float pl = dc[0].hp(pre(l, d));
		float pr = mono ? pl : dc[1].hp(pre(r, d));
		float in = 0.5f * (pl + pr);
		float wa = a.step(in), wb = b.step(in);
		float g = 0.95f * clampf(q[1], 0.f, 1.f);
		bool driven = pos(q[4], 2) == 1;
		float dl = driven ? pl : l, dr = driven ? pr : r;
		l = dl + g * tone[0].lp(wa + 0.35f * wb);
		r = (mono ? dl : dr) + g * tone[1].lp(wb + 0.35f * wa);
	}
};

}  // namespace insv2
