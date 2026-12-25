#pragma once
// The modulation of CANOPEE read voice by voice (once in OwnPoly.hpp): the sources VEL and
// ENV of a note (corr2 onde), the sources PER NOTE (parnote, core/NoteMod.hpp). For the
// engines of voices; no Rack header, nothing allocated.
#include "../../core/ModIn.hpp"  // (corr2 onde, O15) MSRC_VEL / MSRC_ENV, routeCurved
#include "../../core/NoteMod.hpp"

#include <cmath>
#include <cstdint>

namespace ownpoly {

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

/// (corr2 onde, O15, U43) The routes of CANOPEE's MOD whose source is the note's
/// own (VEL, ENV), voice by voice: each voice its velocity from its note-on (no
/// lag: the layer's VEL took 6.9 ms and one velocity for a whole chord), its ENV
/// (MOD:ENV's attack and decay) from its own note. CANOPEE hands the routes each
/// pass of MOD (Host::voiceRoute); none = nothing computed, the engine as before.
/// An engine that has one: `ownpoly::VoiceMod vm;`, vm.start(i, velocity) where a
/// voice starts, vm.tick(seconds) in its slow pass, vm.offset(i, p) where its
/// voice reads param p (in the param's units: depth x its travel), and
/// `static bool voiceParam(int p)` (the params its voices read that way).
/// (parnote) What the voices take over the engine's params: the pitch (semitones), the
/// loudness (a part of it: +1 = twice), the place (-1 left .. +1 right).
enum VoiceTarget { VP_PITCH = 20000, VP_GAIN, VP_PAN };
struct VoiceMod {
	static constexpr int kVoices = 16, kRoutes = core::kModRoutes;
	struct Route {
		int16_t p = -1;
		uint8_t src = 0, curve = 0;
		float depth = 0.f;  // of the travel at a source of 1
	};
	Route route[kRoutes];
	int count = 0;
	bool anyEnv = false;
	float vel[kVoices] = {}, env[kVoices] = {};
	uint8_t stage[kVoices] = {};  // ENV: 0 rest, 1 attack, 2 decay
	float attack = 0.005f, decay = 0.3f;
	// (parnote) The sources PER NOTE: their state a voice, the ones a route reads (bits),
	// the key of the note being struck (the host's), what moves the loudness.
	core::NoteVoices nv;
	uint32_t noteMask = 0;
	int noteKey = -1;
	float bpm = 120.f;
	float* show = nullptr;  // the six values of the last note, for the display
	bool ampOn = false;
	float ampTo[kVoices], ampNow[kVoices];
	VoiceMod() {
		for (int i = 0; i < kVoices; i++)
			ampTo[i] = ampNow[i] = 1.f;
	}
	void note(const core::NoteMod* s, float tempo, float* shown) {
		nv.set = s;
		bpm = tempo;
		show = shown;
	}
	void begin(float a, float d) {
		noteMask = 0;
		count = 0;
		anyEnv = false;
		attack = a > 1e-4f ? a : 1e-4f;
		decay = d > 1e-3f ? d : 1e-3f;
	}
	void add(int p, int src, int curve, float depth, float travel) {
		for (int i = 0; i < count; i++)
			if (route[i].p == p && route[i].src == src && route[i].curve == curve) {
				route[i].depth += depth * travel;
				return;
			}
		if (count >= kRoutes)
			return;
		Route& r = route[count++];
		r.p = static_cast<int16_t>(p);
		r.src = static_cast<uint8_t>(src);
		r.curve = static_cast<uint8_t>(curve);
		r.depth = depth * travel;
		anyEnv = anyEnv || src == core::MSRC_ENV;
		if (core::noteSource(src))
			noteMask |= 1u << (src - core::MSRC_NENV);
	}
	/// (parnote) An engine whose voices keep no other state of it: tick() and amps() in one,
	/// nothing without a route.
	void run(float dt) {
		if (count <= 0) {
			ampOn = false;
			return;
		}
		tick(dt);
		amps();
	}
	/// Voice `i` starts at `velocity` (1-127): its VEL taken, its ENV again from
	/// where it is (as the layer's ENV: no click).
	/// (parnote) `sounding`: the voice is stolen while it is heard; `key`: its note (-1:
	/// the one the host strikes).
	void start(int i, int velocity, bool sounding = true, int key = -1) {
		if (i < 0 || i >= kVoices)
			return;
		vel[i] = clamp01(static_cast<float>(velocity) / 127.f);
		stage[i] = 1;
		nv.start(i, vel[i], key >= 0 ? key : noteKey, sounding);
		if (!sounding) {
			ampTo[i] = ampOf(i);
			ampNow[i] = ampTo[i];
		}
	}
	/// `dt` seconds later: each voice's ENV (only while a route reads it).
	void tick(float dt) {
		if (noteMask) {  // (parnote)
			nv.tick(dt, bpm, noteMask);
			for (int k = 0; show && k < core::kNoteSources; k++)
				show[k] = nv.out[k][nv.newest];
		}
		if (!anyEnv)
			return;
		const float up = dt / attack, down = std::exp(-dt * 6.9f / decay);  // -60 dB over the decay
		for (int i = 0; i < kVoices; i++) {
			if (stage[i] == 1) {
				env[i] += up;
				if (env[i] >= 1.f) {
					env[i] = 1.f;
					stage[i] = 2;
				}
			}
			else if (stage[i] == 2) {
				env[i] *= down;
				if (env[i] < 1e-4f) {
					env[i] = 0.f;
					stage[i] = 0;
				}
			}
		}
	}
	/// What the routes add to param `p` for voice `i`, in the param's units.
	float offset(int i, int p) const {
		float o = 0.f;
		for (int k = 0; k < count; k++)
			if (route[k].p == p) {
				float x = core::noteSource(route[k].src) ? nv.value(i, route[k].src) : (route[k].src == core::MSRC_ENV ? env[i] : vel[i]);
				if (route[k].curve != core::RC_LIN)
					x = core::routeCurved(x, route[k].curve);
				o += x * route[k].depth;
			}
		return o;
	}
	/// (parnote) The place of voice `i`, `pan` (-1..1) being its own.
	float pan(int i, float pan) const { return on(VP_PAN) ? clampf(pan + offset(i, VP_PAN), -1.f, 1.f) : pan; }
	// --- (parnote) what every engine of voices can give, over its own params ---------------
	/// The semitones the routes add to voice `i`: PITCH, and the engine's TUNE (`tune`, in
	/// semitones; -1 = none).
	float semis(int i, int tune = -1) const { return offset(i, VP_PITCH) + (tune >= 0 ? offset(i, tune) : 0.f); }
	/// After tick(): each voice's loudness, from VP_GAIN and the engine's level param (`lv`
	/// its value; -1 = the engine reads its level itself).
	void amps(int levelId = -1, float lv = 1.f) {
		levelId_ = levelId;
		lv_ = lv;
		ampOn = on(VP_GAIN) || (levelId >= 0 && on(levelId));
		for (int i = 0; i < kVoices; i++)
			ampTo[i] = ampOn ? ampOf(i) : 1.f;
	}
	/// A sample of it (a glide of 20 samples: no steps heard).
	float amp(int i) {
		ampNow[i] += 0.05f * (ampTo[i] - ampNow[i]);
		return ampNow[i];
	}
	int levelId_ = -1;
	float lv_ = 1.f;
	float ampOf(int i) const {
		if (!ampOn)
			return 1.f;
		float g = clampf(1.f + offset(i, VP_GAIN), 0.f, 4.f);
		if (levelId_ >= 0 && lv_ > 1e-4f)
			g *= clamp01(lv_ + offset(i, levelId_)) / lv_;
		return g;
	}
	/// A route of the pass aims at `p`.
	bool on(int p) const {
		for (int k = 0; k < count; k++)
			if (route[k].p == p)
				return true;
		return false;
	}
};

}  // namespace ownpoly
