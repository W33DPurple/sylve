#pragma once
// ROSÉE: the sound of one voice, a West Coast sculptor. Pure C++17.
//
// Borrowed, unchanged (copies in the folders next to this file, see
// ../README.txt):
//   buchla200/ComplexWave.hpp  the complex oscillator: b259::Engine, the Model
//                              259 replica (principal and modulation
//                              oscillators, FM / timbre / AM, the wavefolder,
//                              symmetry, order), run as it is, one per voice;
//   buchla200/LoPassGate.hpp   the low pass gate: b292::LoPassGate, one gate of
//                              the 292 replica (vactrol and filter of Parker
//                              and D'Angelo), in its three modes;
//   buchla200/FunctionGen.hpp  what opens the gate: b281::Generator, one
//                              generator of the 281 replica (straight ramps);
//   plonk/Plonk.hpp            the body: plonk::Engine, the Plonk replica
//                              (mallet, noise and up to 64 modes), one per
//                              voice, its own two voices and fading tails.
// Written here, because nothing modelled them yet: the water drop (a sine
// whose pitch rises, after van den Doel), the noise burst and the grains.
//
// A voice is monophonic with a tail pool: one oscillator, the newest strike's;
// the gates of the strikes before it ring on (Tails, 0 to 3 of them). A strike over the limit
// fades the oldest out in 3 ms on a spare slot: nothing is cut, nothing is
// allocated.
#include "Params.hpp"
#include "buchla200/ComplexWave.hpp"
#include "buchla200/FunctionGen.hpp"
#include "buchla200/LoPassGate.hpp"
#include "../racine/plonk/Plonk.hpp"  // one copy of the Plonk engine (racine/plonk)
#include "Sources.hpp"  // (ULTIME) the other sources of a voice
#include "Dew.hpp"  // (lot14) the second drops, gates and bodies, the place of a strike
#include "../../core/VelVol.hpp"  // (lot 30) the force of a strike and its level

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace rosee {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 2.f * kPi;
constexpr float kFreqC4 = 261.6255653f;
/// The frequency knob of the 259 at which its keyboard input at 0 V is C4:
/// 27.5 Hz x 2^(8 k) = 261.63 Hz.
constexpr float kOscKnobC4 = 0.40625f;

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

/// Deterministic random numbers (xorshift32): every brain and every grain
/// draws from its own, seeded.
struct Rng {
	uint32_t s = 0x9E3779B9u;
	void seed(uint32_t v) { s = v ? v : 0x9E3779B9u; }
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uniform() { return (next() >> 8) * (1.f / 16777216.f); }
	float bipolar() { return 2.f * uniform() - 1.f; }
	int below(int n) { return n <= 0 ? 0 : static_cast<int>(uniform() * n) % n; }
	bool chance(float p) { return uniform() < p; }
};

// ---------------------------------------------------------------------------
// The water drop. K. van den Doel, "Physically based models for liquid
// sounds", ACM TAP 2005: a bubble formed by a drop rings at its Minnaert
// frequency f0 = 3 / r (r in metres), damped by d = 0.13 / r + 0.0072 r^-1.5,
// and its pitch rises as it reaches the surface: f(t) = f0 (1 + sigma t),
// sigma = xi d. Rise is xi (0 to 1.5); DropSize stretches the damping two
// octaves each way around the physical value. The onset is a 0.5 ms ramp (no
// click); the pitch is held under 0.42 of the sample rate and faded out
// before it gets there (no aliasing); a sine has no DC.
struct Drop {
	bool on = false;
	double phase = 0.0;
	float t = 0.f, f0 = 1000.f, sigma = 0.f, env = 0.f, envMul = 1.f, amp = 0.f, ramp = 0.f, rampInc = 1.f;

	static float damping(float hz) {
		float r = 3.f / clampf(hz, 40.f, 20000.f);
		return 0.13f / r + 0.0072f / (r * std::sqrt(r));
	}
	void start(float hz, float level, float size, float rise, float sampleRate) {
		f0 = clampf(hz, 40.f, 0.4f * sampleRate);
		float d = damping(f0) * std::exp2((0.5f - clampf(size, 0.f, 1.f)) * 4.f);
		sigma = 1.5f * clampf(rise, 0.f, 1.f) * d;
		envMul = std::exp(-d / sampleRate);
		env = 1.f;
		amp = level;
		t = 0.f;
		phase = 0.0;
		ramp = 0.f;
		rampInc = 1.f / (0.0005f * sampleRate);
		on = level > 0.f;
	}
	float process(float dt, float sampleRate) {
		if (!on)
			return 0.f;
		float f = f0 * (1.f + sigma * t);
		f = f > 4.f * f0 ? 4.f * f0 : f;
		float nyq = 0.42f * sampleRate;
		float fade = f < 0.32f * sampleRate ? 1.f : clampf((nyq - f) / (0.1f * sampleRate), 0.f, 1.f);
		phase += static_cast<double>(f * dt);
		if (phase >= 1.0)
			phase -= 1.0;
		t += dt;
		ramp = ramp + rampInc > 1.f ? 1.f : ramp + rampInc;
		env *= envMul;
		if ((env < 1e-4f && ramp >= 1.f) || (fade <= 0.f && t > 0.01f)) {
			on = false;
			return 0.f;
		}
		return amp * env * ramp * fade * sinExact(kTwoPi * static_cast<float>(phase));
	}
};

/// A burst of noise through a two-pole low pass: the breath of the strike.
struct NoiseBurst {
	bool on = false;
	float env = 0.f, envMul = 1.f, ramp = 0.f, rampInc = 1.f, amp = 0.f;
	float g = 0.5f, s1 = 0.f, s2 = 0.f;
	Rng rng;
	void start(float level, float tone, float decay, float sampleRate, uint32_t seed) {
		amp = level;
		on = level > 0.f;
		float seconds = 0.005f * std::exp2(clampf(decay, 0.f, 1.f) * 9.3f);  // 5 ms .. 3 s
		envMul = std::exp(-6.9f / (seconds * sampleRate));
		env = 1.f;
		ramp = 0.f;
		rampInc = 1.f / (0.0005f * sampleRate);
		float hz = 150.f * std::exp2(clampf(tone, 0.f, 1.f) * 6.8f);  // 150 Hz .. 16 kHz
		hz = clampf(hz, 20.f, 0.45f * sampleRate);
		float w = std::tan(kPi * hz / sampleRate);
		g = w / (1.f + w);
		rng.seed(seed);
	}
	float process() {
		if (!on)
			return 0.f;
		float x = rng.bipolar();
		// Two one-pole low passes in series (TPT form): stable at any cut-off.
		float v1 = (x - s1) * g;
		float y1 = v1 + s1;
		s1 = y1 + v1;
		float v2 = (y1 - s2) * g;
		float y2 = v2 + s2;
		s2 = y2 + v2;
		ramp = ramp + rampInc > 1.f ? 1.f : ramp + rampInc;
		env *= envMul;
		if (env < 1e-4f) {
			on = false;
			s1 = s2 = 0.f;
			return 0.f;
		}
		return amp * env * ramp * y2;
	}
};

/// A cloud of short sine grains around the note: crickets, glitter, the
/// splash of a landing. Four grains at once at most, each in a sin^2 window
/// (no click), each below 0.4 of the sample rate (no aliasing).
struct Grains {
	static constexpr int kMax = 4;
	struct Grain {
		bool on = false;
		float phase = 0.f, inc = 0.f, pos = 0.f, posInc = 0.f, amp = 0.f;
	} g[kMax];
	bool on = false;
	float cloud = 0.f, cloudMul = 1.f, amp = 0.f, hz = 1000.f, perSample = 0.f, sizeSamples = 100.f;
	float sampleRate = 48000.f;
	Rng rng;
	void start(float noteHz, float level, float rate, float size, float decay, float sr, uint32_t seed) {
		sampleRate = sr;
		amp = level;
		on = level > 0.f;
		hz = noteHz * 2.f;
		perSample = 5.f * std::exp2(clampf(rate, 0.f, 1.f) * 6.3f) / sr;  // 5 .. 400 grains per second
		sizeSamples = 0.002f * std::exp2(clampf(size, 0.f, 1.f) * 5.3f) * sr;  // 2 .. 80 ms
		float seconds = 0.03f * std::exp2(clampf(decay, 0.f, 1.f) * 7.f);       // the cloud: 30 ms .. 4 s
		cloudMul = std::exp(-6.9f / (seconds * sr));
		cloud = 1.f;
		rng.seed(seed);
		for (Grain& k : g)
			k.on = false;  // those of a strike cut short here would go on from the middle
		// The first grain at once: a cloud is heard when it is struck.
		spawn();
	}
	void spawn() {
		for (Grain& k : g)
			if (!k.on) {
				float f = hz * std::exp2(rng.bipolar() * 0.5f);
				if (f > 0.4f * sampleRate)
					f = 0.4f * sampleRate * (0.6f + 0.4f * rng.uniform());
				k.on = true;
				k.phase = 0.f;
				k.inc = f / sampleRate;
				k.pos = 0.f;
				k.posInc = 1.f / (sizeSamples * (0.6f + 0.8f * rng.uniform()));
				k.amp = 0.5f + 0.5f * rng.uniform();
				return;
			}
	}
	float process() {
		if (!on)
			return 0.f;
		if (rng.uniform() < perSample * cloud)
			spawn();
		float y = 0.f;
		bool any = false;
		for (Grain& k : g) {
			if (!k.on)
				continue;
			any = true;
			float w = sinExact(kPi * k.pos);
			y += k.amp * w * w * sinExact(kTwoPi * k.phase);
			k.phase += k.inc;
			if (k.phase >= 1.f)
				k.phase -= 1.f;
			k.pos += k.posInc;
			if (k.pos >= 1.f)
				k.on = false;
		}
		cloud *= cloudMul;
		if (cloud < 1e-3f && !any)
			on = false;
		return amp * cloud * y;
	}
};

// ---------------------------------------------------------------------------
// A strike: what a brain or a pad asks of a voice.
// ---------------------------------------------------------------------------
struct Event {
	float semis = 0.f;   // pitch, semitones from C4, already in the key
	float vel = 0.8f;    // 0..1
	float dur = 0.1f;    // seconds: the gate, and how long OPEN holds
	int8_t row = 0;      // where it shows on the column (0 = bottom)
	float timbre = 0.f;  // offset (a stage's MOD), -1..1
	float grains = 0.f;  // extra grains (the splash of a landing), 0..1
	bool strike = true;  // false: the pitch moves, the gate is not struck
	int8_t stage = -1;   // the stage of Steps it comes from (its locks), -1 = none
	bool tie = false;    // a tie of Steps: the note before goes on, the gate stays up
	int8_t note = -1;    // (clavier) the MIDI note a keyboard plays as it is, -1 = the degree's
	float tied = 0.f;    // seconds the ties written after it add (how long OPEN holds)
};

/// The settings a strike plays with, read from the voice's controls when it
/// is struck and kept until it has rung out: a control that moves changes the
/// next strike, never one that rings (no click).
struct Settings {
	float hz = kFreqC4, semis = 0.f, vel = 0.8f, dur = 0.1f;
	// Complex oscillator
	float osc = 0.8f, ratio = 2.f, index = 0.f, timbre = 0.f, symmetry = 1.f, order = 0.5f;
	int modDest = MOD_FM, modShape = b259::SHAPE_TRIANGLE;
	// Gate
	int lpg = LPG_BLOP;
	float strike = 0.8f, attack = 0.001f, decay = 0.05f, hold = 0.f, drive = 1.f;
	// Air
	float drop = 0.f, rise = 0.3f, dsize = 0.5f, noise = 0.f, ntone = 0.6f, ndecay = 0.3f;
	float grains = 0.f, grate = 0.4f, gsize = 0.4f, gdecay = 0.4f;
	float force = 1.f;  // (lot 30) the level its force gives it (Sculptor::hit), 1 = none
};

/// Reads the voice's controls (`k`: the VP_COUNT values of the voice) into the
/// settings of a strike of `e`.
inline Settings settingsOf(const float* k, const Event& e, float timbreOffset = 0.f) {
	Settings s;
	s.semis = e.semis;
	s.hz = kFreqC4 * std::exp2(s.semis / 12.f);
	float velo = clampf(k[V_VELO], 0.f, 1.f);
	s.vel = 1.f - velo + velo * clampf(e.vel, 0.f, 1.f);
	s.dur = e.dur;
	s.osc = clampf(k[V_OSC], 0.f, 1.f);
	s.ratio = std::exp2(clampf(k[V_RATIO], 0.f, 1.f) * 5.f - 2.f);
	s.index = clampf(k[V_INDEX], 0.f, 1.f);
	s.timbre = clampf(k[V_TIMBRE] + 0.5f * e.timbre + timbreOffset, 0.f, 1.f);
	s.symmetry = clampf(k[V_SYMMETRY], 0.f, 1.f);
	s.order = clampf(k[V_ORDER], 0.f, 1.f);
	s.modDest = clampi(static_cast<int>(std::lround(k[V_MODDEST])), 0, MOD_COUNT - 1);
	s.modShape = clampi(static_cast<int>(std::lround(k[V_MODSHAPE])), 0, 2);
	s.lpg = clampi(static_cast<int>(std::lround(k[V_LPG])), 0, LPG_COUNT - 1);
	s.strike = clampf(k[V_STRIKE], 0.f, 1.f);
	float decay = clampf(k[V_DECAY], 0.f, 1.f), attack = clampf(k[V_ATTACK], 0.f, 1.f);
	switch (s.lpg) {
		case LPG_BLOP:
			// The vactrol rings by itself: the function only pings it.
			s.attack = 0.0005f + 0.02f * attack * attack;
			s.decay = 0.002f + 0.5f * decay * decay * decay;
			s.hold = 0.f;
			break;
		case LPG_PLUCK:
			s.attack = 0.0005f + 0.5f * attack * attack;
			s.decay = 0.03f * std::exp2(decay * 7.7f);
			s.hold = 0.f;
			break;
		default:
			s.attack = 0.002f + 2.f * attack * attack;
			s.decay = 0.05f * std::exp2(decay * 7.f);
			s.hold = (std::max(0.f, e.dur) + e.tied) * clampf(k[V_HOLD], 0.f, 1.f) * 2.f;
			break;
	}
	s.drive = 0.5f + 1.5f * clampf(k[V_DRIVE], 0.f, 1.f);
	s.drop = clampf(k[V_DROP], 0.f, 1.f);
	s.rise = k[V_RISE];
	s.dsize = k[V_DSIZE];
	s.noise = clampf(k[V_NOISE], 0.f, 1.f);
	s.ntone = k[V_NTONE];
	s.ndecay = k[V_NDECAY];
	s.grains = clampf(k[V_GRAINS] + e.grains, 0.f, 1.f);
	s.grate = clampf(k[V_GRATE] + 0.5f * e.grains, 0.f, 1.f);
	s.gsize = k[V_GSIZE];
	s.gdecay = clampf(0.3f + 0.7f * decay, 0.f, 1.f);
	return s;
}

/// One strike: the complex oscillator and the noise through the low pass gate
/// opened by the function, the drop and the grains beside it.
struct RingEnvelope {
	float rise = 1.f, step = 0.f, gain = 1.f, fall = 1.f;
	void start(float attack, float length, float sr) {
		rise = attack > 0.f ? 0.f : 1.f;
		step = 1.f / std::fmax(1.f, sr * attack);
		gain = 1.f;
		fall = std::exp(80.f * std::fmin(0.f, length) / sr);
	}
	float tick() {
		rise = std::fmin(1.f, rise + step);
		gain *= fall;
		return rise * gain;
	}
};

struct Strike {
	RingEnvelope water;
	b292::LoPassGate gate;
	b281::Generator fn;
	Drop drop;
	NoiseBurst noise;
	Grains grains;
	Settings set;
	bool active = false;
	bool fire = false;
	bool fading = false;
	uint32_t serial = 0;
	float fadeGain = 1.f, fadeStep = 0.f;
	float holdLeft = 0.f;
	float level = 0.f;  // follower of the output
	float quiet = 0.f;  // seconds below the threshold
	float gated = 0.f;  // (v1-rosee) what the gate gave this sample (before the drop and the grains)
	int lpgMode = b292::MODE_COMBO;
	// (lot14) The second set (Dew.hpp): not run at its defaults.
	dew::Drips drips;
	dew::Glow glow;
	dew::Bongo bongo;
	dew::Vca vca;
	dew::Spot spot;
	int gateModel = dew::GM_292;
	float gateAmt = 0.5f;
	float dripSide = 0.f;  // what its drops give to the left and take from the right

	void start(const Settings& s, uint32_t n, float sr, uint32_t seed, const dew::Set& d = dew::Set()) {
		// A slot taken back from a strike that was fading: its gate starts
		// dark again (the charge of the old filter would be heard as a click).
		gate.reset();
		fn.reset();
		set = s;
		active = true;
		fire = true;
		fading = false;
		fadeGain = 1.f;
		serial = n;
		holdLeft = s.hold;
		quiet = 0.f;
		level = 1.f;
		lpgMode = s.lpg == LPG_BLOP ? b292::MODE_COMBO : (s.lpg == LPG_PLUCK ? b292::MODE_LOPASS : b292::MODE_GATE);
		drop.start(s.hz, d.drop == dew::DM_BUBBLE ? s.drop * s.vel : 0.f, s.dsize, s.rise, sr);
		drips.start(d.drop, s.hz, s.drop * s.vel, s.dsize, s.rise, 1.f, sr, seed * 1103515245u + 12345u);
		dripSide = 0.f;
		gateModel = d.gate;
		gateAmt = d.gateAmt;
		if (gateModel == dew::GM_GLOW)
			glow.reset();
		else if (gateModel == dew::GM_BONGO) {
			bongo.reset();
			bongo.strike(s.strike * s.vel, gateAmt);
		}
		else if (gateModel == dew::GM_VCA)
			vca.a = 0.f;
		noise.start(s.noise, s.ntone, s.ndecay, sr, seed);
		grains.start(s.hz, s.grains * s.vel * 0.6f, s.grate, s.gsize, s.gdecay, sr, seed * 2654435761u + 1u);
	}

	/// Out in 3 ms (stolen by a newer strike).
	void fadeOut(float sr) {
		if (!active || fading)
			return;
		fading = true;
		fadeStep = 1.f / (0.003f * sr);
	}

	/// `osc`: the voice's complex oscillator this sample (units of 5 V); `heat`:
	/// what the gates of the voice remember (GLOW).
	float process(float osc, float sr, float dt, float heat = 0.f) {
		float x = osc * set.osc;
		x += noise.process();
		x *= set.drive;
		bool hold = false;
		if (fn.stage == b281::HOLD && holdLeft > 0.f) {
			holdLeft -= dt;
			hold = true;
		}
		fn.step(fire, hold, false, set.attack, set.decay, dt);
		fire = false;
		float control = static_cast<float>(fn.out) * 0.1f * set.strike * set.vel;
		float y;
		if (gateModel == dew::GM_292)
			y = gate.step(x, control, lpgMode, sr);
		else if (gateModel == dew::GM_GLOW) {
			gate.vac = glow.step(control, heat, gateAmt, dt);
			y = lpgMode == b292::MODE_GATE ? x * dew::lit(gate.vac) : gate.stepLit(x, gate.vac, lpgMode, sr);
			y *= 1.f / (1.f + 0.6f * gateAmt);  // it stays open longer: no louder than the 292 for it
		}
		else if (gateModel == dew::GM_VCA) {
			gate.vac = vca.step(control, dt, lpgMode != b292::MODE_GATE);
			y = 1.25f * x * gate.vac;
		}
		else {
			y = bongo.step(x, control, set.hz, gateAmt, sr, dt);
			gate.vac = bongo.open;  // how far it is from closed, for the end of the strike
		}
		if (!std::isfinite(y)) {
			gate.reset();
			y = 0.f;
		}
		gated = y;
		const float wet = water.tick();
		y += wet * drop.process(dt, sr) + grains.process();
		if (drips.on) {
			dripSide = 0.f;
			y += wet * drips.process(dripSide);
			dripSide *= fadeGain * wet;
		}
		else
			dripSide = 0.f;
		if (set.force != 1.f) {  // (lot 30)
			y *= set.force;
			gated *= set.force;
			dripSide *= set.force;
		}
		if (fading) {
			fadeGain -= fadeStep;
			if (fadeGain <= 0.f) {
				fadeGain = 0.f;
				active = false;
			}
			y *= fadeGain;
		}
		// Rung out: the function is done, the gate is dark and nothing is heard.
		float a = std::fabs(y);
		level = a > level ? a : level * 0.999f;
		if (fn.stage == b281::IDLE && !drop.on && !drips.on && !grains.on && !noise.on && level < 2e-4f && gate.vac < 0.1f) {
			quiet += dt;
			if (quiet > 0.02f)
				active = false;
		}
		else
			quiet = 0.f;
		return y;
	}
};

// ---------------------------------------------------------------------------
// The body: Plonk, struck with the voice.
// ---------------------------------------------------------------------------
/// Each body type is a Plonk object with a tone and an inharmonicity of its own.
struct BodyRecipe {
	int type;
	float tone, inharm, penv, penvDecay;
};
constexpr BodyRecipe kBodies[BODY_COUNT] = {
	{plonk::MARIMBA, 30.f, 0.f, 0.f, 40.f},    // wood: the high partials die first
	{plonk::PLATE, 100.f, 6.f, 0.f, 40.f},     // metal
	{plonk::BEAM, 112.f, 14.f, 0.f, 40.f},     // glass: bright, spread partials
	{plonk::DRUMHEAD, 55.f, 0.f, -6.f, 30.f},  // skin: a slight drop of pitch
	{plonk::MEMBRANE, 64.f, -8.f, 22.f, 45.f}, // water: the pitch rises as it rings
	{plonk::STRING, 64.f, 0.f, 0.f, 40.f},     // string
};
constexpr const char* kBodyNames[BODY_COUNT] = {"wood", "metal", "glass", "skin", "water", "string"};

/// The panel of the Plonk replica for the voice's BODY controls.
inline void bodyPanel(const float* k, float* p) {
	plonk::defaultParams(p);
	int t = clampi(static_cast<int>(std::lround(k[V_BTYPE])), 0, BODY_COUNT - 1);
	const BodyRecipe& r = kBodies[t];
	p[plonk::P_R_TYPE] = static_cast<float>(r.type);
	p[plonk::P_R_DECAY] = std::round(clampf(k[V_BDECAY], 0.f, 1.f) * 127.f);
	p[plonk::P_R_POSITION] = std::round(clampf(k[V_BPOS], 0.f, 1.f) * 127.f);
	p[plonk::P_R_TONE] = std::round(clampf(r.tone + (k[V_BTONE] - 0.5f) * 80.f, 0.f, 127.f));
	p[plonk::P_R_INHARM] = std::round(clampf(r.inharm + (k[V_BINHARM] - 0.5f) * 96.f, -64.f, 63.f));
	p[plonk::P_R_PENV_AMT] = r.penv;
	p[plonk::P_R_PENV_DECAY] = r.penvDecay;
	// A 0.63 ms contact all but cancels the upper beam and marimba
	// modes near C4. Shorten it on the bars, keeping both endpoints.
	float hard = clampf(k[V_BHARD], 0.f, 1.f);
	if (t == BODY_GLASS || t == BODY_WOOD)
		hard += (t == BODY_GLASS ? 0.92f : 0.68f) * hard * (1.f - hard);
	p[plonk::P_STIFFNESS] = std::round(hard * 127.f);
	p[plonk::P_MIX] = std::round(clampf(k[V_BNOISE], 0.f, 1.f) * 127.f);
	p[plonk::P_N_DECAY] = 30.f;
	p[plonk::P_POLYPHONY] = 2.f;
	p[plonk::P_VEL_MODE] = 1.f;  // dynamics: the strength follows the velocity
	p[plonk::P_DECAY] = 1.f;
}

// ---------------------------------------------------------------------------
// A voice
// ---------------------------------------------------------------------------
/// The panel of the 259 for a strike: C4 at 0 V on its keyboard input, the
/// modulation oscillator following the same keyboard at the ratio.
inline void oscPanel(const Settings& s, b259::Params& op, b259::Inputs& oi) {
	op = b259::Params();
	op.frequency = kOscKnobC4;
	op.fine = 0.5f;
	op.modFrequency = clampf(kOscKnobC4 + std::log2(s.ratio) / b259::kOctaves, 0.f, 1.f);
	op.modFine = 0.5f;
	op.range = b259::RANGE_HIGH;
	op.shape = s.modShape;
	op.pitchMod = s.modDest == MOD_FM || s.modDest == MOD_FM_TIMBRE;
	op.timbreMod = s.modDest == MOD_TIMBRE || s.modDest == MOD_FM_TIMBRE;
	op.amplitudeMod = s.modDest == MOD_AM;
	op.index = s.index;
	op.timbre = s.timbre;
	op.symmetry = s.symmetry;
	op.order = s.order;
	oi = b259::Inputs();
	oi.keyboard = s.semis / 12.f;
	oi.modKeyboard = oi.keyboard;
}

/// A voice: ONE complex oscillator (the voice is monophonic, as an Easel is:
/// the newest strike sets its pitch and its panel), and a pool of strikes, each
/// with its own low pass gate, function, noise, drop and grains: the gates of
/// the strikes before ring on under the new one (the tails), the drops and
/// grains of each keep their own pitch.
struct Voice {
	static constexpr int kSlots = 5;  // the newest, three tails and one fading out
	Strike slot[kSlots];
	b259::Engine osc;
	b259::Params op;
	b259::Inputs oi;
	bool oscLive = false;
	float lastOsc = 0.f;  // what the oscillator gave this sample (the tests)
	plonk::Engine body;
	float bodyParams[plonk::P_COUNT];
	plonk::Controls bodyIn;
	plonk::Outputs bodyOut;
	bool bodyTrig = false;
	bool bodyLive = false;
	float bodyLevel = 0.f;  // the BODY control, followed live (a mix level)
	RingEnvelope resonance;
	float ringGain = 1.f, neutralDecay = 0.4f, neutralHold = 0.5f;
	float bodyGain = 0.f;   // and smoothed: a move of BODY never clicks
	float sampleRate = 48000.f;
	uint32_t serial = 0;
	uint32_t seed = 1;
	int newest = -1;
	// (ULTIME) The source of the next strike (the surface sets it: the voice's,
	// a lock, a MOD jack) and that of the newest strike, which plays. OS_259:
	// the code of before, untouched.
	int source = OS_259;
	int srcNow = OS_259;
	SourceBank src;
	float lyraFx[3] = {0.f, 0.f, 0.f};  // (lot 0412) LYRA: Delay, Dist, Hyper of its strikes (the surface sets them; LyraSource.hpp)
	// (r1, son S1) The level of another source matched to the 259's with the
	// voice's controls and the note: for the first 50 ms of each strike (four
	// periods for a low note, 150 ms at most) the 259 is run beside the source,
	// set as it would play, and the source is scaled to its RMS. A fixed gain
	// per source (Sources.hpp) was right on one voice only (+4 to +17 dB on the
	// others). The gain glides (~7 ms): no click. The 259 itself untouched.
	float srcGain = 1.f, srcGainTo = 1.f;
	float srcGains[OS_COUNT] = {};  // the last one measured of each source (0 = not yet): taken at once when the source changes
	// (2026-12-26) RESONA's strike is a burst of noise 4 to 8 dB over the string it
	// starts, and the match above, on the RMS of its lows, lifts it with the rest:
	// peaks at the ceiling of the output for a sound of -28 LUFS. What is over the
	// 259's own peak by more than 3 dB is held at 4 to 1, a gain and not a curve (at
	// once, back in 15 ms): the string under it is not touched.
	float srcTop = 1.f, matchTop = 0.f, tameGain = 1.f;
	float tame(float x) {
		const float a = std::fabs(x), want = a > srcTop ? (srcTop + 0.25f * (a - srcTop)) / a : 1.f;
		tameGain = want < tameGain ? want : tameGain + (want - tameGain) * std::min(1.f, 1.f / (0.015f * sampleRate));
		return x * tameGain;
	}
	// (v1-rosee) EXT: the sound from elsewhere (volts), handed by the surface at
	// each sample; how much of what passes the gate excites the body (the
	// resonator, tuned to the note: the synth through the resonators), fixed at
	// the strike (0 for every other source: the voice of before).
	float extIn = 0.f;
	float bodyExcite = 0.f;
	float extDry = 1.f;  // EXT: Osc, the level of the gated sound itself (its gate is fed at full)
	/// The gate's sound into the body's partials, per unit of Excite: measured so
	/// that a sine on the note at Excite 100 % rings the body about as loud as a
	/// strike of its mallet (tests/test_v1_rosee.cpp).
	static constexpr float kExciteGain = 0.12f;
	// (r2, P1) The filter after the voice (a state variable filter, TPT): its
	// type (VoiceFilter: OFF = the voice of before, untouched), cutoff and
	// resonance as 0..1, set by the surface at each block and at a strike.
	int filt = 0;
	float fCut = 0.7f, fRes = 0.2f;
	float fCutSet = -1.f, fResSet = -1.f, fA1 = 0.f, fA2 = 0.f, fA3 = 0.f, fK = 1.f, fIc1 = 0.f, fIc2 = 0.f;
	// The weights of dry, LP, BP, HP: gliding (~5 ms) to the type chosen, so a
	// change of type (on, off, another) never clicks.
	float fW[VF_COUNT] = {1.f, 0.f, 0.f, 0.f};
	bool filterIdle() const { return filt == VF_OFF && fW[VF_OFF] >= 1.f; }
	// (lot2012 filtres3) The filter's MODEL (VX_MODEL): 0 = the filter above,
	// as before; a model = FILTER+'s cell in its place (core::OwnFilter: 15 ms
	// between them), mono, at the same cutoff and resonance, whatever the type.
	int fModel = 0;
	core::OwnFilter own;
	/// (29/12) The drive and the fold of the voice (the surface's: it runs them after the filter), what
	/// is asked of them now, their full scale: here, those that sit before the filter. nullptr: none.
	core::shape::Dirt* dirt = nullptr;
	const core::shape::Set* shape = nullptr;
	float dirtScale = 0.5f;
	float ownSr = -1.f, ownTop = 10.f;
	void filterSet(int type, float cut, float res, int model = 0) {
		fModel = model < 0 ? 0 : (model >= core::kOwnFilters ? core::kOwnFilters - 1 : model);
		filt = type < 0 ? 0 : (type >= VF_COUNT ? VF_COUNT - 1 : type);
		fCut = clampf(cut, 0.f, 1.f);
		fRes = clampf(res, 0.f, 1.f);
	}
	float fKSr = -1.f, fKCoef = 0.f;  // (r4 perf) the glide's coefficient, once per rate (to the bit)
	float filter(float x) {
		if (fKSr != sampleRate) {
			fKSr = sampleRate;
			fKCoef = 1.f - std::exp(-1.f / (0.005f * sampleRate));
		}
		const float k = fKCoef;
		for (int i = 0; i < VF_COUNT; i++) {
			float want = i == filt ? 1.f : 0.f;
			fW[i] += (want - fW[i]) * k;
			if (std::fabs(fW[i] - want) < 1e-4f)
				fW[i] = want;
		}
		if (fCut != fCutSet || fRes != fResSet) {
			fCutSet = fCut;
			fResSet = fRes;
			float hz = std::min(30.f * std::exp2(fCut * 9.2f), 0.45f * sampleRate);
			float g = std::tan(3.14159265f * hz / sampleRate);
			const float q = 0.5f + fRes * fRes * 19.5f;
			fK = 1.f / q;
			// (crash test, 17/11) The level held as the resonance climbs: +12 dB at
			// Reso 1 half way up the cutoff. Up to Reso 0.3 (Q 2.25, the default
			// 0.2 among them) untouched; above, the filtered sound by sqrt(2.25 / Q).
			fComp = q > kQKnee ? std::sqrt(kQKnee / q) : 1.f;
			fA1 = 1.f / (1.f + g * (g + fK));
			fA2 = g * fA1;
			fA3 = g * fA2;
		}
		float v3 = x - fIc2;
		float v1 = fA1 * fIc1 + fA2 * v3;
		float v2 = fIc2 + fA2 * fIc1 + fA3 * v3;
		fIc1 = 2.f * v1 - fIc1;
		fIc2 = 2.f * v2 - fIc2;
		if (!std::isfinite(fIc1) || !std::isfinite(fIc2)) {
			fIc1 = fIc2 = 0.f;
			return 0.f;
		}
		return fW[VF_OFF] * x + fComp * (fW[VF_LP] * v2 + fW[VF_BP] * v1 + fW[VF_HP] * (x - fK * v1 - v2));
	}
	static constexpr float kQKnee = 2.255f;
	float fComp = 1.f;
	int matchLeft = 0;
	int matchSkip = 0;
	int matchWin = 0;  // the samples measured of that window, its skip left out
	void matchDone() {
		if (matchSrc > 1e-12) {
			srcGainTo = clampf(static_cast<float>(std::sqrt(match259 / matchSrc)), 0.05f, 16.f);
			if (srcNow >= 0 && srcNow < OS_COUNT)
				srcGains[srcNow] = srcGainTo;
		}
		if (matchTop > 0.01f)
			srcTop = 1.4f * matchTop;
	}
	double matchSrc = 0.0, match259 = 0.0;
	float matchLpS = 0.f, matchLp2 = 0.f, matchCoef = 0.1f;  // both through a gentle low pass (~1.5 kHz) first: the gate after them is one

	Voice() {
		osc.finalOnly = true;  // (v10 perf) the voice reads only its final output
		plonk::defaultParams(bodyParams);
		bodyIn.params = bodyParams;
	}
	void setSampleRate(float sr) {
		sampleRate = sr;
		osc.setSampleRate(sr);
		body.setSampleRate(sr);
		src.setSampleRate(sr);
		own.setSampleRate(sr);  // (lot2012 filtres3)
		chimes.setSampleRate(sr);  // (lot14)
		wideLine.setSampleRate(sr);
		spotK = 1.f / (0.012f * sr);  // what moves of a place glides over 12 ms
	}
	/// (lot2012 filtres3) The voice (units of 5 V) onto the volts FILTER+'s cells
	/// are made for, and their level back to the filter above's: kOwnOut puts
	/// LADDER at cutoff 0.7, Reso 0.2 on the LP's level (build/tmp/rf.cpp).
	static constexpr float kOwnIn = 5.f;
	static constexpr float kOwnOut = 1.f / 5.f;
	// --- (lot14) The second set of the voice (Dew.hpp) ---------------------------
	/// Set by the surface: the models and Gate Amt are taken at the strike, the
	/// width is heard live.
	dew::Set dewSet;
	dew::Chimes chimes;        // the tuned bodies
	dew::Heat heat;            // what its gates remember
	dew::Wide wideLine;        // the width of what has none
	dew::Dice dewDice;         // its own dice: those of before draw as before
	dew::Spot bodySpot;        // where the Plonk body stands (the newest strike's place)
	dew::Spot bankSpot[dew::Chimes::kBanks];
	/// The two sides are apart: process() leaves them in outL, outR (else both are
	/// what it returns), and what a far strike gives the reverb in roomL, roomR.
	bool wide = false;
	float outL = 0.f, outR = 0.f, roomL = 0.f, roomR = 0.f;
	float widthNow = 0.f, spotK = 0.002f, panAt = 0.f;
	float strikePlace = 0.f, strikeFar = 0.f;  // the newest strike's (the panel)
	float fIc1R = 0.f, fIc2R = 0.f;            // the right side of the filter above
	/// The chimes against the six Plonk bodies at the same BODY: their peaks 2 dB lower, some
	/// 6 dB more over time (they ring for seconds; tests/moteurs/rosee_lieux.cpp levels).
	static constexpr float kChimesGain = 0.32f;

	/// Each strike a little different: its strength, its tone, its length, a few cents.
	void varyStrike(Settings& s) {
		const float v = dewSet.vary;
		s.semis += 0.14f * v * dewDice.middle();
		s.hz = kFreqC4 * std::exp2(s.semis / 12.f);
		s.vel = clampf(s.vel * (1.f - 0.55f * v * dewDice.uniform()), 0.f, 1.f);
		s.timbre = clampf(s.timbre + 0.22f * v * dewDice.middle(), 0.f, 1.f);
		s.decay *= std::exp2(1.1f * v * dewDice.middle());
		s.dsize = clampf(s.dsize + 0.35f * v * dewDice.middle(), 0.f, 1.f);
		s.ntone = clampf(s.ntone + 0.2f * v * dewDice.middle(), 0.f, 1.f);
	}
	/// A strike of the tuned bodies, with the voice's BODY controls.
	void strikeChimes(const float* k, const Settings& s, float semis, float strength, const dew::Spot& spot) {
		dew::Hit h;
		h.model = clampi(dewSet.body, dew::BM_BOWL, dew::BM_COUNT - 1);
		h.hz = kFreqC4 * std::exp2((semis + bodyTune) / 12.f);  // its note, not the one Vary moved
		h.vel = std::min(1.f, s.vel * strength * s.force);
		h.decay = clampf(k[V_BDECAY], 0.f, 1.f);
		h.pos = clampf(k[V_BPOS], 0.f, 1.f);
		h.tone = clampf(k[V_BTONE], 0.f, 1.f);
		h.inharm = clampf(k[V_BINHARM], 0.f, 1.f);
		h.hard = clampf(k[V_BHARD], 0.f, 1.f);
		h.noise = clampf(k[V_BNOISE], 0.f, 1.f);
		if (dewSet.vary > 0.f) {
			h.pos = clampf(h.pos + 0.4f * dewSet.vary * dewDice.middle(), 0.f, 1.f);
			h.hard = clampf(h.hard + 0.3f * dewSet.vary * dewDice.middle(), 0.f, 1.f);
		}
		if (!bodyLive && !chimes.on)
			bodyGain = clampf(k[V_BODY], 0.f, 1.f);  // nothing rings: BODY at once, the first strike whole
		const bool again = chimes.strike(h);
		bankSpot[chimes.newest].as(spot, again);
	}
	/// Once a control block, `pan` the voice's own (-1 .. 1), `seconds` since the last one.
	void dewBlock(float pan, float seconds) {
		if (heat.h > 1e-4f)
			heat.rest(seconds);
		else
			heat.h = 0.f;
		panAt = pan;
		dewPlaces();
	}
	/// Where each sound of the voice goes, and whether its two sides are apart.
	void dewPlaces() {
		const float pan = panAt;
		bool want = dewSet.stereo() || widthNow > 1e-4f;
		// A strike that stands aside keeps its place until it has rung out.
		for (Strike& s : slot)
			if (s.active) {
				s.spot.aim(pan);
				want = want || s.spot.aside();
			}
		if (bodyLive) {
			bodySpot.aim(pan);
			want = want || bodySpot.aside();
		}
		for (int i = 0; i < dew::Chimes::kBanks; i++)
			if (chimes.bank[i].on) {
				bankSpot[i].aim(pan);
				want = want || bankSpot[i].aside();
			}
		if (!want)
			widthNow = 0.f;
		if (want && !wide) {  // the right side starts as the left one is: no click
			fIc1R = fIc1;
			fIc2R = fIc2;
			if constexpr (std::is_trivially_copyable<housefx::PlusCell>::value)
				if (own.needPlus()) {
					own.fp.f[1] = own.fp.f[0];
					own.fp.g[1] = own.fp.g[0];
				}
		}
		wide = want;
	}
	/// The filter() above on two sides (its weights and its coefficients moved once).
	void filter2(float& l, float& r) {
		const float x = r;
		l = filter(l);
		const float v3 = x - fIc2R;
		const float v1 = fA1 * fIc1R + fA2 * v3;
		const float v2 = fIc2R + fA2 * fIc1R + fA3 * v3;
		fIc1R = 2.f * v1 - fIc1R;
		fIc2R = 2.f * v2 - fIc2R;
		if (!std::isfinite(fIc1R) || !std::isfinite(fIc2R)) {
			fIc1R = fIc2R = 0.f;
			r = 0.f;
			return;
		}
		r = fW[VF_OFF] * x + fComp * (fW[VF_LP] * v2 + fW[VF_BP] * v1 + fW[VF_HP] * (x - fK * v1 - v2));
	}
	/// filterModel() below on two sides.
	void filterModel2(float& l, float& r) {
		own.step(fModel);
		float yl = l, yr = r;
		if (own.needOwn()) {
			if (own.ownFresh())
				fIc1 = fIc2 = fIc1R = fIc2R = 0.f;
			if (!filterIdle())
				filter2(yl, yr);
		}
		if (ownSr != sampleRate) {
			ownSr = sampleRate;
			ownTop = std::log2(0.45f * sampleRate / 20.f);
		}
		const float oct = std::min(fCut * 9.2f + 0.5849625f, ownTop);
		float pl = kOwnIn * l, pr = kOwnIn * r;
		own.plus(pl, pr, oct, fRes, false);
		own.blend(yl, yr, pl * kOwnOut, pr * kOwnOut);
		l = yl;
		r = yr;
	}
	/// The strikes and the bodies on two sides (`x`: the source, this sample). What it
	/// returns is their middle.
	float processWide(float x, float dt) {
		widthNow += (dewSet.width - widthNow) * spotK;
		float l = 0.f, r = 0.f, rl = 0.f, rr = 0.f, plain = 0.f, excite = 0.f;
		// One sound at its place: `v` its middle, `d` its difference.
		auto put = [&](dew::Spot& p, float v, float d) {
			p.glide(spotK);
			const float a = p.air(v), e = p.now.nigh * d;
			l += p.now.l * (a + e);
			r += p.now.r * (a - e);
			rl += p.now.room * p.now.l * v;
			rr += p.now.room * p.now.r * v;
			return a;
		};
		const bool ext = srcNow == OS_EXT && oscLive;
		for (Strike& s : slot)
			if (s.active) {
				float v = s.process(x, sampleRate, dt, heat.h);
				if (ext) {
					v -= s.gated * (1.f - extDry);
					excite += s.gated * bodyExcite;
				}
				plain += put(s.spot, v, widthNow * s.dripSide);
			}
		if (bodyLive)
			plain += put(bodySpot, bodyStep(excite), 0.f);
		if (chimes.on) {
			chimes.feeding = ext;
			const float g = ringGain * kChimesGain * bodyMixStep();
			const bool lone = chimes.plain();
			chimes.each(kChimesExcite * excite, [&](int i, float v, float d) {
				const float a = put(bankSpot[i], g * v, g * 0.8f * widthNow * d);
				if (lone)
					plain += a;
			});
		}
		if (widthNow > 1e-4f) {
			const float d = 0.6f * widthNow * wideLine.process(plain);
			l += d;
			r -= d;
		}
		if (dirt && shape)  // (29/12)
			dirt->before(l, r, *shape, sampleRate, dirtScale);
		if (fModel != 0 || own.needPlus())
			filterModel2(l, r);
		else if (!filterIdle())
			filter2(l, r);
		outL = l;
		outR = r;
		roomL = rl;
		roomR = rr;
		return 0.5f * (l + r);
	}
	static constexpr float kChimesExcite = 1.7f;

	/// The voice's filter, its model or the one it always had.
	float filterModel(float y) {
		own.step(fModel);
		float yo = y;
		if (own.needOwn()) {
			if (own.ownFresh())
				fIc1 = fIc2 = 0.f;  // back from a model: nothing of long ago
			if (!filterIdle())
				yo = filter(y);
		}
		// The filter above's cutoff (30 Hz * 2^(9.2 Cut), at most 0.45 of the rate) as
		// FilterPlus's octaves over 20 Hz, without a log a sample.
		if (ownSr != sampleRate) {
			ownSr = sampleRate;
			ownTop = std::log2(0.45f * sampleRate / 20.f);
		}
		float oct = std::min(fCut * 9.2f + 0.5849625f, ownTop);  // log2(30 / 20) = 0.585
		float pl = kOwnIn * y, pr = pl, yr = yo;
		own.plus(pl, pr, oct, fRes, true);
		own.blend(yo, yr, pl * kOwnOut, pr);
		return yo;
	}
	int sounding() const {
		int n = 0;
		for (const Strike& s : slot)
			n += s.active && !s.fading;
		return n;
	}
	bool active() const {
		if (bodyLive || chimes.on)
			return true;
		for (const Strike& s : slot)
			if (s.active)
				return true;
		return false;
	}

	/// A strike, with the voice's controls `k`. `tails`: how many earlier
	/// strikes may ring on under it.
	void strike(const float* k, const Event& e, float timbreOffset = 0.f) {
		Settings s = settingsOf(k, e, timbreOffset);
		// At the starting sound's decay and hold the resonators keep their
		// native lengths. Above that, extend the resonators themselves.
		const float length = k[V_DECAY] - neutralDecay + 0.6f * (k[V_HOLD] - neutralHold);
		const float attack = 0.32f * k[V_ATTACK] * k[V_ATTACK];
		float panel[VP_COUNT];
		if (length > 0.f) {
			std::copy(k, k + VP_COUNT, panel);
			panel[V_BDECAY] = std::fmin(1.f, k[V_BDECAY] + 0.65f * length);
			s.dsize = std::fmin(1.f, s.dsize + length);
			k = panel;
		}
		if (hit >= 0.f)  // (lot 30)
			s.force = core::velvol::gain(core::velvol::kFreshLead * std::min(1.f, std::max(0.f, k[V_VELO]) / 0.7f), hit);
		dewDice.seed((serial + 1u) * 2654435761u ^ seed);
		if (dewSet.vary > 0.f)  // (lot14)
			varyStrike(s);
		// (lot2012 rosee3) MONO + Glide: the new strike starts from the pitch the
		// voice had (a strike still sounding) and slides there (glideTo() below).
		const bool slideIn = mono && glideMs > 0.f && canLegato();
		const float slideFrom = gSemis;
		int limit = mono ? 1 : 1 + std::min(clampi(static_cast<int>(std::lround(k[V_TAILS])), 0, 3), tailCap);  // (lot2012 rosee2) MONO / LEGATO: one
		// Over the limit: the oldest that still sound fade out.
		while (sounding() >= limit) {
			int oldest = -1;
			for (int i = 0; i < kSlots; i++)
				if (slot[i].active && !slot[i].fading && (oldest < 0 || slot[i].serial < slot[oldest].serial))
					oldest = i;
			if (oldest < 0)
				break;
			slot[oldest].fadeOut(sampleRate);
		}
		int free = -1;
		for (int i = 0; i < kSlots && free < 0; i++)
			if (!slot[i].active)
				free = i;
		if (free < 0) {
			// Every slot busy (strikes faster than a fade): the quietest fading one.
			for (int i = 0; i < kSlots; i++)
				if (slot[i].fading && (free < 0 || slot[i].fadeGain < slot[free].fadeGain))
					free = i;
			if (free < 0)
				free = 0;
		}
		seed = seed * 1664525u + 1013904223u;
		slot[free].start(s, ++serial, sampleRate, seed, dewSet);
		slot[free].water.start(attack, length, sampleRate);
		newest = free;
		slot[free].spot.land(dewSet.scatter, dewSet.distance, dewDice, sampleRate);  // (lot14)
		strikePlace = slot[free].spot.x;
		strikeFar = slot[free].spot.away;
		if (dewSet.gate == dew::GM_GLOW)
			heat.strike(s.strike * s.vel);
		bodyExcite = 0.f;
		gliding = false;
		gSemis = s.semis;
		bodyTune = std::round(k[V_BTUNE]);
		if (s.osc > 0.f || source == OS_EXT) {
			if (source == OS_259 || source < 0 || source >= OS_COUNT) {
				oscPanel(s, op, oi);
				srcNow = OS_259;
			}
			else {
				// (ULTIME) another source: the same OSC controls turn it.
				// DPO struck fast never reached the end of its window: 10 ms measured are enough
				if (srcNow == OS_DPO && matchLeft > 0 && matchSkip == 0 && matchWin - matchLeft >= static_cast<int>(0.01f * sampleRate))
					matchDone();
				// The first strike of another source came out at the level of the one before.
				if (source != srcNow && source >= 0 && source < OS_COUNT && srcGains[source] > 0.f)
					srcGain = srcGainTo = srcGains[source];
				// The previous drum's RMS match can bury the next attack.
				// Return to the first hit's gain until this hit has a match.
				// Slew on repeats while the bridged T is still ringing.
				if (source == OS_808) {
					srcGainTo = 0.76f;
					if (source != srcNow)
						srcGain = srcGainTo;
				}
				SourceSet ss;
				ss.kind = source;
				ss.semis = s.semis;
				ss.vel = s.vel;
				ss.ratio = clampf(k[V_RATIO], 0.f, 1.f);
				ss.index = s.index;
				ss.timbre = s.timbre;
				ss.symmetry = s.symmetry;
				ss.order = s.order;
				src.start(ss);
				srcNow = source;
				if (source == OS_EXT) {
					// (v1-rosee) What comes in is what the player sent: no match.
					matchLeft = 0;
					srcGainTo = srcGain = 1.f;
					bodyExcite = s.timbre;
					extDry = s.osc;
					slot[free].set.osc = 1.f;
				}
			}
			if (source != OS_259 && source >= 0 && source < OS_COUNT && source != OS_EXT) {
				oscPanel(s, op, oi);  // (r1, S1) the 259 as it would play, measured beside
				float hz = racine::kC4 * std::exp2(s.semis / 12.f);
				int win = static_cast<int>(std::max(0.05f * sampleRate, 4.f * sampleRate / std::max(hz, 1.f)));
				matchWin = matchLeft = std::min(win, static_cast<int>(0.15f * sampleRate));
				// (v1-rosee) DPO: the strike of its vactrol doubles its first ~50 ms;
				// measured on them, it came out 7 to 20 dB under the 259 after them
				// (from one voice to the next): the match starts 60 ms in.
				matchSkip = source == OS_DPO ? static_cast<int>(0.06f * sampleRate) : 0;
				matchLeft += matchSkip;
				// Its fundamental is weak under its folded partials (12 dB under the
				// 259's at 400 Hz on voice 4 with the same 1.5 kHz level): the gate,
				// closing, keeps the lows, and DPO came out 7 to 19 dB under. Matched
				// on its lows (400 Hz) instead.
				matchSrc = match259 = 0.0;
				matchTop = 0.f;
				matchLpS = matchLp2 = 0.f;
				matchCoef = 1.f - std::exp(-6.2831853f * (source == OS_DPO ? 700.f : 1500.f) / sampleRate);
			}
			oscLive = true;
		}
		// The body.
		float bodyMix = clampf(k[V_BODY], 0.f, 1.f);
		if (bodyMix > 0.f) {
			resonance.start(attack, length, sampleRate);
			if (!bodyLive && !chimes.on) bodyGain = bodyMix;
		}
		if (bodyMix > 0.f && dewSet.body != dew::BM_PLONK) {  // (lot14) a tuned body
			strikeChimes(k, s, e.semis, srcNow == OS_EXT && source == OS_EXT ? s.index : 1.f, slot[free].spot);
		}
		else if (bodyMix > 0.f) {
			bodySpot.as(slot[free].spot, bodyLive);  // (lot14)
			bodyPanel(k, bodyParams);
			// A repeated pitch damps its previous mallet, even on hit two.
			for (auto& v : body.voices)
				if (v.active && std::fabs(v.semis - (s.semis + bodyTune)) < 0.05f)
					v.choking = true;
			bodyIn.pitchCv = (s.semis + std::round(k[V_BTUNE])) / 12.f;
			bodyIn.vel = 5.f * std::min(1.f, s.vel * s.force);
			// Match the extra energy of the shorter glass mallet at mid travel.
			if (bodyParams[plonk::P_R_TYPE] == plonk::BEAM)
				bodyIn.vel *= 1.f - 0.52f * k[V_BHARD] * (1.f - k[V_BHARD]) * (1.f - k[V_BNOISE]);
			if (srcNow == OS_EXT && source == OS_EXT)
				bodyIn.vel *= s.index;  // (v1-rosee) EXT: its mallet as far as Mallet (Mod Indx) says
			bodyIn.velPatched = true;
			bodyTrig = true;
			bodyLive = true;
		}
		bodyLevel = bodyMix;
		if (wide || dewSet.stereo())  // (lot14) before its first sample
			dewPlaces();
		if (slideIn && slideFrom != s.semis) {
			pitchTo(slideFrom);
			glideTo(s.semis);
		}
	}
	/// (lot2012 rosee2) VOICES MONO or LEGATO (the surface sets it at each
	/// strike): one strike sounds, the one before fades out (3 ms). POLY: Tails.
	bool mono = false;
	/// (lot 30) The force of the next strike, before the weather, on a ROSEE whose Velocity sets the level
	/// too (Fin::velVol): 45 % of VEL>VOL at the Velocity of a new voice (70 %). < 0: a patch of before.
	/// The vactrol takes a soft strike nearly to the top: a PLUCK of 40 came 1 dB under one of 127.
	float hit = -1.f;
	/// (lot2012 rosee2) LEGATO: a strike still rings (not fading) to take the note.
	bool canLegato() const { return newest >= 0 && slot[newest].active && !slot[newest].fading; }
	/// (lot2012 rosee2) LEGATO: the note `e` without a new strike: the gate, the
	/// function, the body ring on; (lot2012 rosee3) the voice goes to the new
	/// pitch, every source (ADDITIVE, REED, RING, BIA too) and the body with it:
	/// at once (Glide 0) or sliding over Glide ms.
	void legato(const float* k, const Event& e, float timbreOffset = 0.f) {
		Settings s = settingsOf(k, e, timbreOffset);
		// At the starting sound's decay and hold the resonators keep their
		// native lengths. Above that, extend the resonators themselves.
		const float length = k[V_DECAY] - neutralDecay + 0.6f * (k[V_HOLD] - neutralHold);
		const float attack = 0.32f * k[V_ATTACK] * k[V_ATTACK];
		float panel[VP_COUNT];
		if (length > 0.f) {
			std::copy(k, k + VP_COUNT, panel);
			panel[V_BDECAY] = std::fmin(1.f, k[V_BDECAY] + 0.65f * length);
			s.dsize = std::fmin(1.f, s.dsize + length);
			k = panel;
		}
		if (glideMs > 0.f && s.semis != gSemis)
			glideTo(s.semis);
		else {
			gliding = false;
			pitchTo(s.semis);
		}
	}
	// --- (lot2012 rosee3) GLIDE ---------------------------------------------------
	/// The glide of MONO / LEGATO, ms (the surface sets it at each strike; 0 = a jump).
	float glideMs = 0.f;
	/// The pitch the voice plays now (semitones from C4), where it slides to, the
	/// step a sample (linear in semitones: there in exactly Glide ms).
	float gSemis = 0.f, gTarget = 0.f, gStep = 0.f;
	bool gliding = false;
	int gTick = 0;
	float bodyTune = 0.f;  // the body's TUNE taken at the strike (semitones)
	static constexpr int kGlideEvery = 8;  // the sources retuned every 8 samples while it slides
	void glideTo(float semis) {
		gTarget = semis;
		const float n = std::max(1.f, 0.001f * glideMs * sampleRate);
		gStep = (gTarget - gSemis) / n;
		gliding = true;
		gTick = 0;
	}
	/// The voice's pitch to `semis` now: the 259 (and the one measured beside a
	/// source), the source of the newest strike, the newest strike's own, the body.
	void pitchTo(float semis) {
		gSemis = semis;
		oi.keyboard = semis / 12.f;
		oi.modKeyboard = oi.keyboard;
		src.set.semis = semis;
		const float hz = racine::kC4 * std::exp2(semis / 12.f);
		switch (srcNow) {
			case OS_ADDITIVE:
				src.additive.hz = hz;
				src.additive.block = 1;  // its partials at the next sample
				break;
			case OS_REED:
				src.reed.hz = hz;
				src.reed.pipe.tune(hz, src.reed.sr, src.reed.voicing);
				break;
			case OS_RING: src.ring.hz = hz; break;
			case OS_BIA:
				src.biaC = src.bia.controls(semis / 12.f, src.set.timbre, 1.f - srcClamp(src.set.symmetry, 0.f, 1.f), src.set.order, src.set.vel, 0.f,
				                            srcClamp(src.set.index, 0.f, 1.f), SourceBank::biaModeOf(src.set.ratio));
				break;
			default: break;  // the others read src.set.semis at each sample
		}
		if (newest >= 0) {
			slot[newest].set.semis = semis;
			slot[newest].set.hz = kFreqC4 * std::exp2(semis / 12.f);
		}
		if (bodyLive) {
			// The body's pitch is taken while its trigger is high (Plonk): held here.
			bodyIn.pitchCv = (semis + bodyTune) / 12.f;
			body.heldCv = bodyIn.pitchCv;
		}
		if (chimes.on)  // (lot14)
			chimes.glide(kFreqC4 * std::exp2((semis + bodyTune) / 12.f));
	}
	void glideStep() {
		float next = gSemis + gStep;
		if ((gStep >= 0.f && next >= gTarget) || (gStep < 0.f && next <= gTarget)) {
			gliding = false;
			pitchTo(gTarget);
			return;
		}
		gSemis = next;
		if (++gTick >= kGlideEvery) {
			gTick = 0;
			pitchTo(next);
		}
		else {  // the 259 and the sources that read their pitch each sample: every sample
			oi.keyboard = next / 12.f;
			oi.modKeyboard = oi.keyboard;
			src.set.semis = next;
		}
	}
	/// (v10, the load governor of the surface) The Tails a strike may keep, at
	/// most (3 = the voice's own setting, as before; 0 = the newest alone).
	int tailCap = 3;
	/// The strikes over 1 + `cap` that still sound fade out (oldest first, 3 ms).
	void capTails(int cap) {
		tailCap = clampi(cap, 0, 3);
		while (sounding() > 1 + tailCap) {
			int oldest = -1;
			for (int i = 0; i < kSlots; i++)
				if (slot[i].active && !slot[i].fading && (oldest < 0 || slot[i].serial < slot[oldest].serial))
					oldest = i;
			if (oldest < 0)
				break;
			slot[oldest].fadeOut(sampleRate);
		}
	}
	/// (v10) What the voice costs now, in units of about one strike: each strike
	/// (its grains and its drop more), the oscillator, the body (measured with
	/// tools/v10_rosee_cost.cpp: every control at its top cost 117 % of a core).
	float load() const {
		float l = 0.f;
		for (const Strike& s : slot)
			if (s.active)
				l += 1.f + (s.grains.on ? 1.5f : 0.f) + (s.drop.on ? 0.3f : 0.f) + (s.drips.on ? 0.6f : 0.f);
		return l + (bodyLive ? 1.f : 0.f) + 0.3f * static_cast<float>(chimes.ringing());
	}
	/// The controls moved (a block of the control rate): the live mix level.
	void follow(const float* k) { bodyLevel = clampf(k[V_BODY], 0.f, 1.f); }

	/// BODY as it plays, gliding (once a sample: by the Plonk body when it rings).
	float bodyMixStep() {
		if (!bodyLive)
			bodyGain += (bodyLevel - bodyGain) * 0.002f;
		return bodyGain;
	}
	/// One sample of the Plonk body, `excite` what EXT feeds it.
	float bodyStep(float excite) {
		bodyIn.trig = bodyTrig ? 10.f : 0.f;
		bodyTrig = false;
		body.process(bodyIn, bodyOut);
		if (excite != 0.f && body.newest >= 0) {
			// Into the partials of the newest strike of the body, as its own
			// noise feeds them (Plonk's gn: a partial's share): heard from the
			// next sample, tuned to the note.
			plonk::Voice& bv = body.voices[body.newest];
			if (bv.active && !bv.choking) {
				float e = kExciteGain * excite;
				for (int k = 0; k < bv.nModes; k++)
					bv.zr[k] += e * bv.g[k] * bv.gn[k];
			}
		}
		bodyGain += (bodyLevel - bodyGain) * 0.002f;
		bool any = false;
		for (const plonk::Voice& v : body.voices)
			any = any || v.active;
		bodyLive = any;
		return ringGain * 0.2f * bodyOut.out * bodyGain;
	}

	/// One sample, in units of 5 V.
	float process() {
		float dt = 1.f / sampleRate;
		if (bodyLive || chimes.on) ringGain = resonance.tick();
		float y = 0.f;
		if (gliding)
			glideStep();  // (lot2012 rosee3)
		// The oscillator runs while a strike with it still sounds.
		float x = 0.f;
		if (oscLive) {
			bool any = false;
			for (const Strike& s : slot)
				any = any || (s.active && s.set.osc > 0.f);
			oscLive = any;
			if (any && srcNow == OS_259) {
				b259::Outputs oo;
				if (src.penvOct != 0.f) {  // (lot1512 sounddesign) P ENV on the 259's keyboard, this sample
					const float k = oi.keyboard, mk = oi.modKeyboard;
					oi.keyboard += src.penvOct;
					oi.modKeyboard += src.penvOct;
					osc.process(op, oi, oo);
					oi.keyboard = k;
					oi.modKeyboard = mk;
				}
				else
					osc.process(op, oi, oo);
				x = 0.2f * oo.final;
				lastOsc = x;
			}
			else if (any) {
				if (srcNow == OS_EXT)
					src.ext = extIn;  // (v1-rosee)
				float raw = 0.2f * src.process();  // (ULTIME) units of 5 V, as the 259's
				if (matchLeft > 0) {  // (r1, S1)
					b259::Outputs oo;
					osc.process(op, oi, oo);
					float ref = 0.2f * oo.final;
					const float a = matchCoef;
					matchLp2 += (ref - matchLp2) * a;
					matchLpS += (raw - matchLpS) * a;
					if (matchSkip > 0)
						matchSkip--;  // (v1-rosee) DPO: its strike not measured
					else {
						matchTop = std::max(matchTop, std::fabs(ref));
						match259 += static_cast<double>(matchLp2) * matchLp2;
						matchSrc += static_cast<double>(matchLpS) * matchLpS;
					}
					if (--matchLeft == 0)
						matchDone();
				}
				srcGain += (srcGainTo - srcGain) * 0.003f;
				x = raw * srcGain;
				if (srcNow == OS_RESONA)
					x = tame(x);
				lastOsc = x;
			}
		}
		if (wide)  // (lot14) its two sides apart; else all as before
			return processWide(x, dt);
		for (Strike& s : slot)
			if (s.active)
				y += s.process(x, sampleRate, dt, heat.h);
		// (v1-rosee) EXT: the gates are fed at full; Osc sets what is heard of
		// them, Excite what rings the body.
		float excite = 0.f;
		if (srcNow == OS_EXT && oscLive) {
			float g = 0.f;
			for (const Strike& s : slot)
				if (s.active)
					g += s.gated;
			y -= g * (1.f - extDry);
			excite = g * bodyExcite;
		}
		if (bodyLive)
			y += bodyStep(excite);
		if (chimes.on) {  // (lot14)
			chimes.feeding = srcNow == OS_EXT && oscLive;
			const float g = ringGain * kChimesGain * bodyMixStep();
			chimes.each(kChimesExcite * excite, [&](int, float v, float) { y += g * v; });
		}
		if (dirt && shape) {  // (29/12)
			float side = y;
			dirt->before(y, side, *shape, sampleRate, dirtScale);
		}
		if (fModel != 0 || own.needPlus())
			y = filterModel(y);  // (lot2012 filtres3) a MODEL (or leaving one)
		else if (!filterIdle())
			y = filter(y);  // (r2, P1) the voice's filter (OFF: nothing, the voice of before)
		return y;
	}
};

}  // namespace rosee
