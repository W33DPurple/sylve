#pragma once
// ONDE (lot1512 atelier): RACINE's fifteen filter circuits as ONDE's filters
// F_MODEL .. F_LP24 - 1. The machine that wants them holds one OndeModels (about
// 0.6 MB: a racine::BodyFilter for each voice, filter and channel) and hands it
// to the engine (Engine::models); a host that hands nothing plays those types
// through the LADDER (Onde.hpp, Engine::model). Pure C++17, no Rack header.
//
// Built on the UI thread (the constructor allocates); run() is the audio
// thread's and allocates nothing. A change of circuit on a slot starts the new
// cell from rest: the last output of the cell before fades out under it in
// 3 ms, so the change makes no click.
// (lot2012 lisiere) A voice whose two channels say the same (one unison voice, no
// spread) runs its circuit once: the right channel is the left one's until it differs.
#include "Onde.hpp"
#include "OndePair.hpp"
#include <memory>

namespace onde {

/// (corrfiltres) RACINE's list went on (the clean cells, NOTCH, the combs...): ONDE has its own of those.
constexpr int kCircuits = F_LP24 - F_MODEL;
static_assert(kCircuits == racine::FT_SYNTHI + 1, "ONDE's model filters follow racine::FilterType");

/// The level of each circuit brought to ONDE's LADDER (0.78 V RMS, a chord of
/// three saws, cutoff 0.78, reso 0.6: measured, tools/lot1512_atelier_models.cpp;
/// the high-pass and the band-pass measured at cutoff 0.4).
constexpr float kModelTrim[kCircuits] = {4.95f, 2.17f, 0.84f, 0.95f, 0.70f, 1.59f, 1.70f, 2.79f,
                                                3.5f, 2.44f, 0.71f, 2.5f, 2.6f, 4.0f, 0.70f, 1.0f, 1.0f};

/// (corrfiltres) SYNTHI in ONDE: its RESO keeps the passband and adds its ring, where the other
/// circuits lose theirs: 4.5 dB over them at RESO 0.15, 7 at 0.5, 11 from 0.8 (12 sounds, three
/// cutoffs, the mean level). Brought back by RESO; ONDE only, it was at its level elsewhere.
inline float modelGain(int type, float reso) {
	if (type != racine::FT_SYNTHI)
		return kModelTrim[type];
	static constexpr float kAt[6] = {1.f, 0.56f, 0.46f, 0.36f, 0.27f, 0.25f};  // RESO 0, 0.2 .. 1
	const float x = 5.f * racine::clampf(reso, 0.f, 1.f);
	const int i = x >= 4.f ? 4 : static_cast<int>(x);
	return kAt[i] + (x - static_cast<float>(i)) * (kAt[i + 1] - kAt[i]);
}

struct OndeModels final : FilterModels {
	static constexpr int kSlots = 4;  // filter 1 L, R, filter 2 L, R
	struct Slot {
		racine::BodyFilter bf;
		float hold = 0.f;  // the output of the circuit before, fading
		float fade = 0.f;  // 1 at the change, down to 0
		float out = 0.f;
		bool twin = false;  // right channel: its cell stands where the left one's does
		float inX = 0.f, inHz = 0.f, inReso = 0.f, said = 0.f;  // left channel: its last sample
		CircuitPair::Light light;
		float right = 0.f;                                      // MONO: what the right channel sent last
		bool one = false;                                       // MONO taken by this voice
		int ran = 0;                                            // ... and how many since its reset (2: more)
	};
	std::unique_ptr<Slot[]> slot;
	float fadeStep = 1.f / 144.f;
	/// (LISIERE's ECO) A voice that starts runs its circuits once for its two channels,
	/// on their middle: half the work, the voice loses the width of its unison.
	bool mono = false;

	OndeModels() : slot(new Slot[kVoices * kSlots]) {}

	void setSampleRate(float sr) {
		for (int i = 0; i < kVoices * kSlots; i++) {
			// All slots start from the same 30 ms of WASP at rest.
			slot[i].bf.setSampleRate(sr, i ? &slot[0].bf.cmos : nullptr);
			slot[i].hold = slot[i].fade = slot[i].out = 0.f;
			slot[i].twin = slot[i].one = false;
		}
		fadeStep = 1.f / std::max(1.f, 0.003f * sr);
	}

	float run(int voice, int s, int type, float x, float hz, float reso) override {
		Slot& c = slot[voice * kSlots + s];
		if (s & 1) {  // Engine asks the right channel just after the left one
			Slot& left = slot[voice * kSlots + s - 1];
			if (left.one) {
				left.right = x;
				return left.said;
			}
			if (c.twin && x == left.inX && hz == left.inHz && reso == left.inReso && type == left.bf.type)
				return left.said;
			if (c.twin) {  // they part: from the left one's cell
				c.twin = false;
				if (left.ran > 1) {
					c.bf = left.bf;
					c.hold = left.hold;
					c.fade = left.fade;
					c.out = left.out;
					return left.said;
				}
			}
			return cell(c, type, x, hz, reso);
		}
		if (c.one)  // the right channel a sample late: nothing heard under 10 kHz
			x = 0.5f * (x + (c.ran ? c.right : x));
		c.inX = x;
		c.inHz = hz;
		c.inReso = reso;
		c.ran = c.ran < 2 ? c.ran + 1 : 2;
		return c.said = cell(c, type, x, hz, reso);
	}
	void run2(int voice, int s, int type, float xl, float xr, float hzL, float hzR, float reso, float& yl, float& yr) override {
		Slot &a = slot[voice * kSlots + s], &b = slot[voice * kSlots + s + 1];
		// The same on both channels (or MONO): once. A circuit just chosen, a fade: one by one.
		if (!a.one && a.bf.type == type && b.bf.type == type && a.fade <= 0.f && b.fade <= 0.f && CircuitPair::can(type) &&
		    (!b.twin || xl != xr || hzL != hzR) && !(b.twin && a.ran)) {
			float l, r;
			if (CircuitPair::run(a.bf, b.bf, a.light, xl, xr, racine::clampf(hzL, 20.f, 20000.f), racine::clampf(hzR, 20.f, 20000.f), reso, l, r)) {
				b.twin = false;
				a.ran = 2;
				const float gain = modelGain(type, reso);
				a.out = gain * l;
				b.out = gain * r;
				yl = a.out;
				yr = b.out;
				return;
			}
		}
		yl = run(voice, s, type, xl, hzL, reso);
		yr = run(voice, s + 1, type, xr, hzR, reso);
	}
	float cell(Slot& c, int type, float x, float hz, float reso) {
		if (type != c.bf.type) {
			c.hold = c.out;
			c.fade = 1.f;
			c.bf.choose(type);
		}
		float y = modelGain(type < 0 ? 0 : (type >= kCircuits ? kCircuits - 1 : type), reso) *
		          c.bf.process(x, racine::clampf(hz, 20.f, 20000.f), reso);
		if (!std::isfinite(y)) {
			c.bf.reset();
			y = 0.f;
		}
		c.out = y;
		if (c.fade > 0.f) {
			y = y * (1.f - c.fade) + c.hold * c.fade;
			c.fade -= fadeStep;
		}
		return y;
	}

	/// A voice that was silent starts: its cells from rest (no tail of the note before).
	void reset(int voice) override {
		for (int s = 0; s < kSlots; s++) {
			Slot& c = slot[voice * kSlots + s];
			if (s & 1)
				c.bf.choose(slot[voice * kSlots + s - 1].bf.type);
			c.bf.reset();
			c.hold = c.fade = c.out = 0.f;
			c.ran = 0;
			c.right = 0.f;
			c.one = mono;
			c.twin = s & 1;
		}
	}
};

}  // namespace onde
