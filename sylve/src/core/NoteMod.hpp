#pragma once
// (parnote) MODULATION PER NOTE: each voice its own envelope, LFO, velocity, pitch,
// pressure and draw, the six sources MSRC_NENV..MSRC_NRND of a route (ModIn.hpp).
// Their settings are the machine's (NoteMod, page MOD:NOTE); their state is here.
//
// An engine keeps one NoteVoices: start() where a voice takes a note, offKey() where a
// key is let go, tick() every few samples, value() where a voice reads a source. What
// is not in `mask` is not computed. Nothing is allocated.
//
// A voice STOLEN while it sounds starts its own envelope and LFO from their beginning,
// but what it gives goes from the old note's value to the new one's in 4 ms: no click,
// and nothing of the old note after that. A voice at rest starts at its value at once.
#include "ModIn.hpp"

#include <cmath>
#include <cstdint>

namespace core {

struct NoteVoices {
	static constexpr int kVoices = 32;
	static constexpr float kJoin = 0.004f;    // a stolen voice: from the old value to the new, seconds
	static constexpr float kSmooth = 0.002f;  // the steps of a square, of a pad's pressure
	float out[kNoteSources][kVoices] = {};
	int newest = 0;  // the voice started last (the display)

	const NoteMod* set = nullptr;    // the machine's settings (nullptr: the defaults)
	const float* press = nullptr;    // the pressure of each key, 0..1 (128), nullptr = none

	float value(int i, int source) const { return out[source - MSRC_NENV][i]; }
	/// Where it goes: the new note's own, the join of a stolen voice not heard in it (what a
	/// strike takes once, ROSEE).
	float target(int i, int source) const { return st[i].raw[source - MSRC_NENV]; }
	/// The pressure of voice `i` when it is the machine's to say (ROSEE: a pad is a voice).
	void pressVoice(int i, float x) {
		own = true;
		st[i].press = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
	}

	/// Voice `i` takes `key` at `vel` (0..1); `sounding`: it was still heard.
	void start(int i, float vel, int key, bool sounding) {
		if (i < 0 || i >= kVoices)
			return;
		const NoteMod& s = settings();
		State& v = st[i];
		v.key = key;
		v.gate = true;
		v.stage = 1;
		v.env = 0.f;
		v.fade = s.fade > 0 ? 0.f : 1.f;
		v.held = draw();
		v.from = draw();
		v.ph = s.phase >= 4 ? 0.5f + 0.5f * draw() : 0.25f * static_cast<float>(s.phase);
		v.ph -= std::floor(v.ph);
		v.lfo = shape(s.shape, v);
		if (!own)
			v.press = pressOf(key);
		const float raw[kNoteSources] = {0.f, v.lfo * v.fade, vel < 0.f ? 0.f : (vel > 1.f ? 1.f : vel), keyValue(key), v.press, draw()};
		v.join = sounding ? 1.f : 0.f;
		for (int k = 0; k < kNoteSources; k++) {
			v.raw[k] = raw[k];
			v.jump[k] = sounding ? out[k][i] - raw[k] : 0.f;
			out[k][i] = raw[k] + v.jump[k];
		}
		newest = i;
		used = i >= used ? i + 1 : used;
	}
	void off(int i) {
		if (i >= 0 && i < kVoices && st[i].gate) {
			st[i].gate = false;
			st[i].stage = 3;
		}
	}
	/// Voice `i`, still held, goes on to `key` (back to the key held before).
	void rekey(int i, int key) {
		if (i < 0 || i >= kVoices)
			return;
		st[i].key = key;
		st[i].raw[3] = keyValue(key);
		st[i].gate = true;
		if (st[i].stage == 3 || st[i].stage == 0)
			st[i].stage = 2;
	}
	void offKey(int key) {
		for (int i = 0; i < used; i++)
			if (st[i].key == key)
				off(i);
	}
	void allOff() {
		for (int i = 0; i < used; i++)
			off(i);
	}
	/// `dt` seconds later, for the sources of `mask` (bit k: MSRC_NENV + k).
	void tick(float dt, float bpm, uint32_t mask) {
		const NoteMod& s = settings();
		if (dt != dt_ || s.packEnv() != env_) {
			dt_ = dt;
			env_ = s.packEnv();
			up_ = dt / ModSources::kAttack[s.attack];
			down_ = 1.f - std::exp(-dt * 6.9f / ModSources::kDecay[s.decay]);  // -60 dB over the time
			rel_ = std::exp(-dt * 6.9f / ModSources::kDecay[s.release]);
			smooth_ = 1.f - std::exp(-dt / kSmooth);
		}
		const double beats = ModLfo::kRateBeats[s.rate];
		const float inc = dt * static_cast<float>(beats > 0.0 ? (bpm > 1.f ? bpm : 120.f) / 60.0 / beats : -beats);
		const float rise = s.fade > 0 ? dt / NoteMod::kFadeS[s.fade] : 1.f;
		const float sus = 0.01f * static_cast<float>(s.sustain);
		const bool steps = s.shape == ModLfo::SH_SQUARE || s.shape == ModLfo::SH_RAMP || s.shape == ModLfo::SH_RANDOM;
		for (int i = 0; i < used; i++) {
			State& v = st[i];
			if (mask & 1u) {
				if (v.stage == 1) {
					v.env += up_;
					if (v.env >= 1.f) {
						v.env = 1.f;
						v.stage = 2;
					}
				}
				else if (v.stage == 2)
					v.env += down_ * (sus - v.env);
				else if (v.stage == 3) {
					v.env *= rel_;
					if (v.env < 1e-4f) {
						v.env = 0.f;
						v.stage = 0;
					}
				}
				v.raw[0] = v.env;
			}
			if (mask & 2u) {
				v.ph += inc;
				if (v.ph >= 1.f) {
					v.ph -= std::floor(v.ph);
					v.from = v.held;
					v.held = draw();
				}
				const float x = shape(s.shape, v);
				v.lfo = steps ? v.lfo + smooth_ * (x - v.lfo) : x;
				v.fade = v.fade + rise > 1.f ? 1.f : v.fade + rise;
				v.raw[1] = v.lfo * v.fade;
			}
			if (mask & 16u) {
				if (!own)
					v.press += smooth_ * (pressOf(v.key) - v.press);
				v.raw[4] = v.press;
			}
			if (v.join > 0.f)
				v.join = v.join - dt / kJoin > 0.f ? v.join - dt / kJoin : 0.f;
			for (int k = 0; k < kNoteSources; k++)
				out[k][i] = v.join > 0.f ? v.raw[k] + v.jump[k] * v.join : v.raw[k];
		}
	}

private:
	struct State {
		int key = -1;
		bool gate = false;
		uint8_t stage = 0;  // 0 rest, 1 attack, 2 decay / sustain, 3 release
		float env = 0.f, ph = 0.f, lfo = 0.f, fade = 1.f, held = 0.f, from = 0.f, press = 0.f;
		float join = 0.f;
		float raw[kNoteSources] = {}, jump[kNoteSources] = {};
	};
	State st[kVoices];
	bool own = false;  // pressVoice()
	int used = 0;  // the voices that took a note, from 0
	uint32_t seed = 0x6C8E9CF5u;
	float dt_ = -1.f, up_ = 1.f, down_ = 1.f, rel_ = 0.f, smooth_ = 1.f;
	int env_ = -1;

	const NoteMod& settings() const {
		static const NoteMod kDefault;
		return set ? *set : kDefault;
	}
	float draw() {
		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;
		return static_cast<float>(seed % 20001u) / 10000.f - 1.f;
	}
	float pressOf(int key) const { return press && key >= 0 && key < 128 ? press[key] : 0.f; }
	/// 0 at C4, +1 five octaves up (as NOTE).
	static float keyValue(int key) {
		const float x = static_cast<float>(key - 60) / 60.f;
		return key < 0 ? 0.f : (x < -1.f ? -1.f : (x > 1.f ? 1.f : x));
	}
	static float shape(int kind, const State& v) {
		const float p = v.ph;
		switch (kind) {
			case ModLfo::SH_TRI: return p < 0.25f ? 4.f * p : (p < 0.75f ? 2.f - 4.f * p : 4.f * p - 4.f);
			case ModLfo::SH_RAMP: return 2.f * p - 1.f;
			case ModLfo::SH_SQUARE: return p < 0.5f ? 1.f : -1.f;
			case ModLfo::SH_RANDOM: return v.held;
			case ModLfo::SH_SMOOTH: return v.from + (v.held - v.from) * p * p * (3.f - 2.f * p);
			default: return std::sin(6.2831853f * p);
		}
	}
};

}  // namespace core
