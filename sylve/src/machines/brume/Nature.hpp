#pragma once
// BRUME — NATURE (2026-11-18, lot SONS4, textures): the fourteenth engine, a
// landscape made of nothing but noise and a few sines (procedural, no sample).
// SCENE: wind, rain, sea, fire, storm, stream, birds, night. Pure C++17,
// nothing allocated, no Rack header.
//
// A column of BRUME plays it as its other engines: a pad held = the scene
// sounds, at the level of the loudest note (its swell, its release, the
// pressure); the notes held give the birds their pitches (the rows are in
// Core's mood) and the wind its whistle. TIMBRE moves DENSITY, POSITION the
// TONE, as on the other engines; the atmospheres morph the natives, the
// voyage and GEN move SCENE (a switch: it changes at the morph's middle, the
// two scenes crossfaded over CROSS seconds so that a change is never a cut).
//
//   wind    pink noise in two band-passes per side that wander, gusts on GUST,
//           a whistle (a narrow band on the note held) in the strong gusts
//   rain    drops (short decaying sines, 1.5 to 6 kHz) scattered at DENSITY,
//           over a hiss; SIZE: a fine drizzle .. big drops
//   sea     waves: a slow envelope (6 to 14 s) opening a low-pass on pink
//           noise, the foam (bright noise) at the crest, two shores L / R
//   fire    crackles (clicks of random strength, a power law) and pops, over
//           the breath of the flames (brown noise, low)
//   storm   heavy rain and wind, and the thunder: a crack when it is near
//           (SIZE small), a rumble of several swells that rolls for seconds
//   stream  bubbles (sines that rise in pitch as they die, many a second)
//           over a bright murmur
//   birds   three birds on the notes held, phrases of chirps, glides and
//           trills; one answers another
//   night   crickets (a high sine pulsed in chirps), an owl now and then,
//           the air
#include <cmath>
#include <cstdint>

namespace brume {
namespace nature {

constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = 6.2831853f;

enum Scene { SC_WIND, SC_RAIN, SC_SEA, SC_FIRE, SC_STORM, SC_STREAM, SC_BIRDS, SC_NIGHT, SC_COUNT };
constexpr const char* kSceneSteps = "wind|rain|sea|fire|storm|stream|birds|night";

inline float clamp01(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }

struct Rng {
	uint32_t s = 0x9E3779B9u;
	float white() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return (s >> 8) * (2.f / 16777216.f) - 1.f;
	}
	float uni() { return 0.5f * (white() + 1.f); }
};

/// Pink noise (Paul Kellet's economy filter), about the level of white.
struct Pink {
	float b0 = 0.f, b1 = 0.f, b2 = 0.f;
	float step(float w) {
		b0 = 0.99765f * b0 + w * 0.0990460f;
		b1 = 0.96300f * b1 + w * 0.2965164f;
		b2 = 0.57000f * b2 + w * 1.0526913f;
		return 0.28f * (b0 + b1 + b2 + w * 0.1848f);
	}
};

/// A TPT state-variable filter.
struct Svf {
	float ic1 = 0.f, ic2 = 0.f, a1 = 0.f, a2 = 0.f, a3 = 0.f, k = 1.f, lp = 0.f, bp = 0.f, hp = 0.f;
	void set(float hz, float q, float sr) {
		float g = std::tan(kPi * (hz < 10.f ? 10.f : (hz > 0.45f * sr ? 0.45f * sr : hz)) / sr);
		k = 1.f / q;
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	void process(float x) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		lp = v2;
		bp = v1;
		hp = x - k * v1 - v2;
	}
	void reset() { ic1 = ic2 = lp = bp = hp = 0.f; }
};

/// A slow random walk 0..1 (a value that wanders toward new targets).
struct Wander {
	float v = 0.5f, target = 0.5f, rate = 0.3f;
	float step(Rng& r, float hz, float sr) {
		if (r.uni() < hz / sr)
			target = r.uni();
		v += (target - v) * (kTwoPi * rate * hz / sr);
		return v;
	}
};

/// A short tone event: a decaying sine whose pitch glides (a drop, a bubble, a chirp, a pop).
struct Ping {
	float ph = 0.f, hz = 1000.f, glide = 1.f, amp = 0.f, decay = 0.999f, pan = 0.f;
	bool on() const { return amp > 1e-4f; }
	float step(float sr) {
		ph += hz / sr;
		ph -= std::floor(ph);
		hz *= glide;
		float y = amp * std::sin(kTwoPi * ph);
		amp *= decay;
		return y;
	}
};

constexpr int kPings = 24;

// (2026-11-18, fix2) The scenes' trims (dB): 14.8 dB from storm to fire
// before (one layer, 3 notes); storm down (its thunder stays over by its
// peaks), fire up, the others within 3 dB of the FM / Solina mean.
#ifndef NATURE_DB
#define NATURE_DB 5.5f, 17.5f, 9.5f, 12.f, -3.f, 13.f, 11.f, 19.f
#endif
constexpr float kSceneTrim[8] = {NATURE_DB};

/// What the natives are, in their order (Natives.hpp natureTable).
enum NatureN { NA_SCENE, NA_DENSITY, NA_SIZE, NA_GUST, NA_TONE, NA_WIDE, NA_CROSS, NA_COUNT };

/// One scene running.
struct Voice {
	Rng rng;
	Pink pink[2];
	float brown[2] = {};
	Svf f1[2], f2[2], f3[2];
	Wander w1[2], w2[2], gust;
	Ping ping[kPings];
	int next = 0;
	// sea / thunder / birds / night state
	float wavePh[2] = {0.f, 0.43f}, wavePer[2] = {9.f, 11.f};
	float thunderT = -1.f, thunderLen = 4.f, thunderNear = 0.f, thunderPan = 0.f, thunderWait = 6.f;
	float swell[3] = {}, swellAt[3] = {};
	struct Bird {
		float ph = 0.f, hz = 2000.f, target = 2000.f, amp = 0.f, env = 0.f;
		float noteT = 0.f, noteLen = 0.1f, gap = 0.f, trill = 0.f, trillPh = 0.f, glide = 0.f, pan = 0.f;
		int notesLeft = 0;
		float rest = 1.f;
	} bird[3];
	int singing = -1;
	float cricketPh[3] = {}, cricketGate[3] = {}, cricketT[3] = {0.f, 0.11f, 0.23f};
	float owlT = -1.f, owlWait = 7.f, owlPh = 0.f;
	int clicks = 0;
	float clickAmp = 0.f, clickPan = 0.f;
	float gmod = 1.f;  // (fix2) GUST's level on the scenes other than wind
	Svf clickF;
	explicit Voice(uint32_t seed = 1) { rng.s = seed ? seed : 1; }

	void reset(uint32_t seed) {
		*this = Voice(seed);
	}
	/// A free ping (the quietest one if all ring).
	Ping& take() {
		int best = 0;
		float low = 1e9f;
		for (int i = 0; i < kPings; i++) {
			int k = (next + i) % kPings;
			if (!ping[k].on()) {
				next = (k + 1) % kPings;
				return ping[k];
			}
			if (ping[k].amp < low) {
				low = ping[k].amp;
				best = k;
			}
		}
		return ping[best];
	}
	void pings(float sr, float wide, float& l, float& r) {
		for (Ping& p : ping)
			if (p.on()) {
				float y = p.step(sr);
				float pan = p.pan * wide;
				l += y * (1.f - pan);
				r += y * (1.f + pan);
			}
	}
	float pan(float wide) { return wide * rng.white(); }

	// --- the scenes ------------------------------------------------------------------
	/// `den` DENSITY, `size` SIZE, `gst` GUST, `tone` TONE 0..1; `hz[]` the notes held (n of them).
	void process(int scene, float den, float size, float gst, float tone, float wide, const float* hz, int n, float sr, float& l, float& r) {
		l = r = 0.f;
		// (2026-11-18, fix2) GUST on every scene (it moved the wind only): the
		// squalls of the rain, the swell of the sea, the wind fanning the fire,
		// the surges of the stream, the breeze under the birds and the night.
		// gmod: 1 at GUST 0; at 1 a wandering level (about the same mean,
		// from a lull at 0.3 to the gusts at 2.9).
		if (scene != SC_WIND) {
			float g = gust.step(rng, 0.2f + 0.4f * gst, sr);
			gmod = (1.f - gst) + gst * (0.3f + 2.6f * g * g);
		}
		else
			gmod = 1.f;
		float w[2] = {rng.white(), rng.white()};
		float pk[2] = {pink[0].step(w[0]), pink[1].step(w[1])};
		for (int c = 0; c < 2; c++) {
			brown[c] = 0.995f * brown[c] + 0.06f * w[c];
		}
		switch (scene) {
			case SC_WIND: wind(den, gst, tone, wide, hz, n, pk, sr, l, r, 1.f); break;
			case SC_RAIN: rain(den, size, tone, wide, pk, sr, l, r, 1.f); break;
			case SC_SEA: sea(den, size, tone, wide, pk, w, sr, l, r); break;
			case SC_FIRE: fire(den, size, tone, wide, w, sr, l, r); break;
			case SC_STORM:
				rain(0.6f + 0.4f * den, 0.6f + 0.4f * size, tone, wide, pk, sr, l, r, 0.8f);
				wind(0.7f, 0.5f + 0.5f * gst, tone * 0.8f, wide, hz, 0, pk, sr, l, r, 0.55f);
				thunder(den, size, wide, sr, l, r);
				break;
			case SC_STREAM: stream(den, size, tone, wide, pk, sr, l, r); break;
			case SC_BIRDS: birds(den, size, tone, wide, hz, n, pk, sr, l, r); break;
			default: night(den, size, tone, wide, pk, sr, l, r); break;
		}
	}

	void wind(float den, float gst, float tone, float wide, const float* hz, int n, const float* pk, float sr, float& l, float& r, float lv) {
		float g = gust.step(rng, 0.25f + 0.5f * gst, sr);
		float strength = (1.f - gst) * 0.55f + gst * (0.15f + 1.1f * g * g);
		float base = 220.f * std::exp2(2.5f * tone);
		float y[2];
		for (int c = 0; c < 2; c++) {
			float a = w1[c].step(rng, 0.15f, sr), b = w2[c].step(rng, 0.4f, sr);
			f1[c].set(base * (0.6f + 1.2f * a) * (0.8f + 0.5f * strength), 1.5f + 3.f * den, sr);
			f2[c].set(base * 2.7f * (0.6f + 1.f * b) * (0.8f + 0.5f * strength), 2.5f + 4.f * den, sr);
			f1[c].process(pk[c]);
			f2[c].process(pk[c]);
			y[c] = (1.3f * f1[c].bp + 0.8f * f2[c].bp) * strength;
			// The whistle: a narrow band on the note held (else high), in the strong gusts.
			float wh = n > 0 ? hz[0] * 2.f : base * 4.f;
			f3[c].set(wh * (0.9f + 0.25f * g), 22.f, sr);
			f3[c].process(pk[c]);
			y[c] += 3.f * f3[c].bp * clamp01(strength - 0.55f) * den;
		}
		float m = 0.5f * (y[0] + y[1]);
		l += lv * 2.2f * (m + wide * (y[0] - m));
		r += lv * 2.2f * (m + wide * (y[1] - m));
	}

	void rain(float den, float size, float tone, float wide, const float* pk, float sr, float& l, float& r, float lv) {
		float rate = (40.f + 1800.f * den * den) * gmod;
		if (rng.uni() < rate / sr) {
			Ping& p = take();
			float big = size * rng.uni();
			p.hz = (1500.f + 4500.f * rng.uni()) * (1.2f - 0.6f * big) * std::exp2(tone - 0.5f);
			p.glide = 1.f + (0.4f + 1.5f * rng.uni()) / sr;  // a drop rises a little as its bubble closes
			p.amp = lv * (0.08f + 0.5f * big) * (0.3f + 0.7f * rng.uni());
			p.decay = std::exp(-1.f / ((0.002f + 0.006f * big) * sr));
			p.pan = pan(1.f);
		}
		pings(sr, wide, l, r);
		for (int c = 0; c < 2; c++) {
			f1[c].set(2500.f * std::exp2(tone - 0.5f), 0.6f, sr);
			f1[c].process(pk[c]);
			float hiss = f1[c].hp * (0.25f + 0.6f * den) * lv * gmod;
			(c ? r : l) += hiss;
		}
	}

	void sea(float den, float size, float tone, float wide, const float* pk, const float* w, float sr, float& l, float& r) {
		for (int c = 0; c < 2; c++) {
			wavePh[c] += 1.f / (wavePer[c] * sr);
			if (wavePh[c] >= 1.f) {
				wavePh[c] -= 1.f;
				wavePer[c] = (6.f + 8.f * rng.uni()) * (1.2f - 0.5f * den);
			}
			float x = wavePh[c];
			// The wave: it rises (0.55 of the cycle), breaks, and draws back.
			float env = x < 0.55f ? std::pow(x / 0.55f, 2.f) : std::exp(-(x - 0.55f) * 7.f);
			float crest = x >= 0.55f ? std::exp(-(x - 0.55f) * 14.f) : 0.f;
			f1[c].set(120.f + 2600.f * env * (0.5f + tone), 0.7f, sr);
			f1[c].process(pk[c]);
			f2[c].set(3500.f * std::exp2(tone - 0.5f), 0.7f, sr);
			f2[c].process(w[c]);
			float y = (1.6f * f1[c].lp * (0.15f + env) + 0.7f * f2[c].hp * crest * (0.4f + size)) * 1.5f * gmod;
			(c ? r : l) += y;
		}
		float m = 0.5f * (l + r);
		l = m + wide * (l - m);
		r = m + wide * (r - m);
	}

	void fire(float den, float size, float tone, float wide, const float* w, float sr, float& l, float& r) {
		// The crackles: clicks, their strength a power law (many small, few loud).
		float rate = (6.f + 70.f * den) * gmod;
		if (clicks <= 0 && rng.uni() < rate / sr) {
			float u = rng.uni();
			clickAmp = 0.15f + 1.6f * u * u * u * u;
			clicks = 1 + static_cast<int>(rng.uni() * 0.0008f * sr);
			clickPan = pan(1.f);
		}
		float c = 0.f;
		if (clicks > 0) {
			c = clickAmp * rng.white();
			clicks--;
		}
		clickF.set(2500.f * std::exp2(tone - 0.5f), 0.7f, sr);
		clickF.process(c);
		float cr = clickF.hp;
		// The pops: a resin bubble bursting, low and short.
		if (rng.uni() < (0.5f + 4.f * den) * size / sr) {
			Ping& p = take();
			p.hz = 250.f + 500.f * rng.uni();
			p.glide = 1.f - 3.f / sr;
			p.amp = 0.3f + 0.5f * rng.uni();
			p.decay = std::exp(-1.f / (0.012f * sr));
			p.pan = pan(1.f);
		}
		pings(sr, wide, l, r);
		// The flames: brown noise breathing.
		float breath = 0.6f + 0.4f * w1[0].step(rng, 0.5f, sr);
		for (int k = 0; k < 2; k++) {
			f1[k].set(180.f + 200.f * tone, 0.7f, sr);
			f1[k].process(brown[k]);
			(k ? r : l) += 2.5f * f1[k].lp * breath * (0.4f + 0.6f * size) * gmod;
		}
		l += cr * (1.f - clickPan * wide);
		r += cr * (1.f + clickPan * wide);
		(void)w;
	}

	void thunder(float den, float size, float wide, float sr, float& l, float& r) {
		if (thunderT < 0.f) {
			thunderWait -= 1.f / sr;
			if (thunderWait <= 0.f) {
				thunderT = 0.f;
				thunderLen = 3.f + 6.f * rng.uni();
				thunderNear = clamp01(1.f - size + 0.3f * rng.white());
				thunderPan = rng.white();
				for (int k = 0; k < 3; k++) {
					swellAt[k] = (0.1f + 0.6f * rng.uni()) * thunderLen;
					swell[k] = 0.4f + 0.6f * rng.uni();
				}
			}
			return;
		}
		thunderT += 1.f / sr;
		float t = thunderT;
		if (t > thunderLen) {
			thunderT = -1.f;
			thunderWait = (25.f - 18.f * den) * (0.5f + rng.uni());
			return;
		}
		float env = std::exp(-t / (0.3f * thunderLen)) * 0.5f;
		for (int k = 0; k < 3; k++) {
			float d = (t - swellAt[k]) / (0.25f * thunderLen);
			env += swell[k] * 0.6f * std::exp(-d * d);
		}
		env *= clamp01(t / 0.03f) * clamp01((thunderLen - t) / 0.5f);
		float crack = thunderNear * std::exp(-t / 0.12f) * clamp01(t / 0.004f);
		float y[2];
		for (int c = 0; c < 2; c++) {
			f3[c].set(90.f + 260.f * thunderNear, 0.7f, sr);
			f3[c].process(brown[c] * 6.f);
			y[c] = 3.5f * f3[c].lp * env + 1.5f * crack * rng.white();
		}
		float p = thunderPan * wide;
		l += y[0] * (1.f - 0.6f * p);
		r += y[1] * (1.f + 0.6f * p);
	}

	void stream(float den, float size, float tone, float wide, const float* pk, float sr, float& l, float& r) {
		float rate = (30.f + 400.f * den) * gmod;
		if (rng.uni() < rate / sr) {
			Ping& p = take();
			float big = size * rng.uni();
			p.hz = (500.f + 1500.f * rng.uni()) * (1.3f - 0.8f * big) * std::exp2(tone - 0.5f);
			p.glide = 1.f + (6.f + 14.f * rng.uni()) / sr;  // a bubble rises as it dies (Minnaert)
			p.amp = (0.1f + 0.35f * rng.uni()) * (0.5f + big);
			p.decay = std::exp(-1.f / ((0.006f + 0.02f * big) * sr));
			p.pan = pan(1.f);
		}
		pings(sr, wide, l, r);
		for (int c = 0; c < 2; c++) {
			f1[c].set(1600.f * std::exp2(tone - 0.5f) * (0.8f + 0.4f * w1[c].step(rng, 1.5f, sr)), 1.2f, sr);
			f1[c].process(pk[c]);
			(c ? r : l) += 0.9f * f1[c].bp * (0.4f + 0.6f * den) * gmod;
		}
	}

	void birds(float den, float size, float tone, float wide, const float* hz, int n, const float* pk, float sr, float& l, float& r) {
		const float dt = 1.f / sr;
		for (int b = 0; b < 3; b++) {
			Bird& B = bird[b];
			if (B.notesLeft <= 0) {
				// Resting: the next bird starts when the one singing stops (an answer).
				B.rest -= dt;
				if (B.rest <= 0.f && singing < 0) {
					singing = b;
					B.notesLeft = 3 + static_cast<int>(rng.uni() * 6.f);
					B.pan = (b - 1) * 0.7f + 0.2f * rng.white();
					B.trill = rng.uni() < 0.35f ? 18.f + 22.f * rng.uni() : 0.f;
					B.gap = 0.f;
					B.noteT = 1e9f;
				}
				if (B.env < 1e-4f)
					continue;
			}
			// A note of the phrase: a pitch of the notes held, two to four octaves up.
			if (B.notesLeft > 0 && B.noteT > B.noteLen + B.gap) {
				B.noteT = 0.f;
				B.noteLen = 0.04f + 0.14f * rng.uni() * (0.5f + size);
				B.gap = 0.02f + 0.08f * rng.uni();
				float base = n > 0 ? hz[static_cast<int>(rng.uni() * n) % n] : 440.f * std::exp2(static_cast<float>(static_cast<int>(rng.uni() * 7.f)) / 7.f);
				float oct = std::exp2(static_cast<float>(2 + static_cast<int>(rng.uni() * 2.f)) + 2.f * (tone - 0.5f));
				B.target = std::fmin(base * oct, 7000.f);
				while (B.target < 1500.f)
					B.target *= 2.f;
				B.hz = B.target * (rng.uni() < 0.5f ? 0.8f : 1.2f);  // a glide into it, up or down
				B.glide = 1.f - std::exp(-dt / (0.015f + 0.03f * rng.uni()));
				B.notesLeft--;
				if (B.notesLeft == 0) {
					singing = -1;
					B.rest = (1.5f + 4.f * rng.uni()) * (1.3f - den);
				}
			}
			B.noteT += dt;
			float gate = B.noteT < B.noteLen ? 1.f : 0.f;
			B.env += (gate - B.env) * (1.f - std::exp(-dt / 0.004f));
			B.hz += (B.target - B.hz) * B.glide;
			B.ph += B.hz * dt;
			B.ph -= std::floor(B.ph);
			float am = 1.f;
			if (B.trill > 0.f) {
				B.trillPh += B.trill * dt;
				B.trillPh -= std::floor(B.trillPh);
				am = 0.5f + 0.5f * std::sin(kTwoPi * B.trillPh);
			}
			float y = 0.55f * std::sin(kTwoPi * B.ph) * B.env * am;
			float p = B.pan * wide;
			l += y * (1.f - p);
			r += y * (1.f + p);
		}
		// The air under them: a little wind, far (fix2: TONE and GUST move it too).
		for (int c = 0; c < 2; c++) {
			f1[c].set(250.f * std::exp2(2.f * tone), 0.8f, sr);
			f1[c].process(pk[c]);
			(c ? r : l) += 0.25f * f1[c].bp * gmod;
		}
	}

	void night(float den, float size, float tone, float wide, const float* pk, float sr, float& l, float& r) {
		const float dt = 1.f / sr;
		static const float kHz[3] = {4300.f, 4650.f, 3950.f};
		static const float kPan[3] = {-0.7f, 0.6f, 0.1f};
		int crickets = 1 + static_cast<int>(den * 2.99f);
		for (int k = 0; k < crickets; k++) {
			// A chirp of four pulses (30 a second), about three chirps a second.
			cricketT[k] += dt;
			float period = 0.33f + 0.05f * k;
			if (cricketT[k] >= period)
				cricketT[k] -= period;
			float t = cricketT[k];
			float pulse = t < 0.13f ? std::fmax(0.f, std::sin(kTwoPi * 30.f * t)) : 0.f;
			cricketGate[k] += (pulse - cricketGate[k]) * (1.f - std::exp(-dt / 0.002f));
			cricketPh[k] += kHz[k] * std::exp2(0.3f * (tone - 0.5f)) * dt;
			cricketPh[k] -= std::floor(cricketPh[k]);
			float y = 0.3f * std::sin(kTwoPi * cricketPh[k]) * cricketGate[k];
			float p = kPan[k] * wide;
			l += y * (1.f - p);
			r += y * (1.f + p);
		}
		// The owl: two soft hoots, now and then (more often with SIZE).
		if (owlT < 0.f) {
			owlWait -= dt;
			if (owlWait <= 0.f)
				owlT = 0.f;
		}
		else {
			owlT += dt;
			float t = owlT;
			float a = 0.f, f = 380.f;
			if (t < 0.45f)
				a = std::sin(kPi * t / 0.45f);
			else if (t > 0.7f && t < 1.6f) {
				a = std::sin(kPi * (t - 0.7f) / 0.9f);
				f = 380.f - 50.f * (t - 0.7f);
			}
			else if (t >= 1.6f) {
				owlT = -1.f;
				owlWait = (6.f + 12.f * rng.uni()) * (1.5f - size);
			}
			owlPh += f * dt;
			owlPh -= std::floor(owlPh);
			float y = 0.45f * a * a * std::sin(kTwoPi * owlPh);
			l += 0.8f * y;
			r += 0.5f * y;
		}
		for (int c = 0; c < 2; c++) {
			f1[c].set(350.f, 0.7f, sr);
			f1[c].process(pk[c]);
			(c ? r : l) += 0.3f * f1[c].bp * gmod;
		}
	}
};

/// The engine of a column: the scene playing, and the one it leaves (CROSS).
/// (2026-11-18, fix2) A scene asked during a long CROSS is taken at once (it
/// waited for the end of the fade, the scenes in between were skipped): the
/// new one comes in as A, the one coming in goes on as B from where it was,
/// the one leaving goes to C and is faded out over 250 ms. Each voice has its
/// own position x (gain sin(x pi/2)).
struct Layer {
	Voice a{0x1234567u}, b{0x7654321u}, c{0x2468ACEu};
	int sceneA = -1, sceneB = -1, sceneC = -1;
	float cross = 1.f;  // A's position: 1 = A alone
	float xB = 0.f, xC = 0.f;
	float level = 0.f;
	float sr = 48000.f;
	void setSampleRate(float rate) { sr = rate; }
	void reset() {
		a.reset(0x1234567u);
		b.reset(0x7654321u);
		c.reset(0x2468ACEu);
		sceneA = sceneB = sceneC = -1;
		cross = 1.f;
		xB = xC = 0.f;
		level = 0.f;
	}
	/// `amp` the loudest note's level (0 = silent), `hz` the notes held.
	template <class In>
	void process(const In& in, float& l, float& r) {
		sr = in.sampleRate;
		const float* nat = in.native;
		float hz[8];
		int n = 0;
		float amp = 0.f;
		for (int i = 0; i < 8; i++)
			if (in.v[i].amp > 0.f) {
				amp = std::fmax(amp, in.v[i].amp);
				if (in.v[i].on)
					hz[n++] = in.v[i].hz;
			}
		int scene = static_cast<int>(std::lround(nat[NA_SCENE]));
		scene = scene < 0 ? 0 : (scene >= SC_COUNT ? SC_COUNT - 1 : scene);
		if (sceneA < 0)
			sceneA = scene;
		if (scene != sceneA) {
			if (scene == sceneB && xB > 0.f) {
				// Back to the scene leaving: A and B swap, from where they are.
				Voice tmp = b;
				b = a;
				a = tmp;
				sceneB = sceneA;
				sceneA = scene;
				float x = cross;
				cross = xB;
				xB = x;
			}
			else {
				// A new scene: the one leaving to C (out fast), A goes on as B, the new one as A.
				if (xB > 0.f) {
					Voice tmp = c;
					c = b;
					b = tmp;
					sceneC = sceneB;
					xC = xB;
				}
				Voice tmp = b;
				b = a;
				a = tmp;
				sceneB = sceneA;
				xB = cross;
				sceneA = scene;
				cross = 0.f;
			}
		}
		float den = clamp01(nat[NA_DENSITY] + (in.timbre - 0.5f));
		float tone = clamp01(nat[NA_TONE] + (in.position - 0.5f) * 0.6f);
		float size = clamp01(nat[NA_SIZE]), gst = clamp01(nat[NA_GUST]), wide = clamp01(nat[NA_WIDE]);
		// Silent and nothing held: the scene sleeps (no processor spent).
		level += (amp - level) * (1.f - std::exp(-1.f / (0.01f * sr)));
		l = r = 0.f;
		if (level < 1e-5f && amp <= 0.f)
			return;
		// Each scene at the level of BRUME's other engines (the FM pad, the
		// Solina: tests/test_sons4_brume.cpp); the sparse ones (birds, night) a
		// little under, as a landscape is. (2026-11-18, fix2) kSceneTrim,
		// measured again on one layer, 3 notes (reana_espace_brume nature).
		auto gain = [](int sc) { return 0.5f * std::pow(10.f, kSceneTrim[sc < 0 ? 0 : sc] / 20.f); };
		float d = 1.f / (std::fmax(0.05f, nat[NA_CROSS]) * sr);
		float al, ar;
		a.process(sceneA, den, size, gst, tone, wide, hz, n, sr, al, ar);
		float gA = gain(sceneA);
		if (cross < 1.f) {
			gA *= std::sin(0.5f * kPi * cross);
			cross = std::fmin(1.f, cross + d);
		}
		al *= gA;
		ar *= gA;
		if (xB > 0.f) {
			float bl, br;
			b.process(sceneB, den, size, gst, tone, wide, hz, n, sr, bl, br);
			float gb = gain(sceneB) * std::sin(0.5f * kPi * xB);
			al += bl * gb;
			ar += br * gb;
			xB = std::fmax(0.f, xB - d);
		}
		if (xC > 0.f) {
			float cl, cr;
			c.process(sceneC, den, size, gst, tone, wide, hz, n, sr, cl, cr);
			float gc = gain(sceneC) * std::sin(0.5f * kPi * xC);
			al += cl * gc;
			ar += cr * gc;
			xC = std::fmax(0.f, xC - 1.f / (0.25f * sr));
		}
		l = al * level;
		r = ar * level;
		if (!std::isfinite(l) || !std::isfinite(r)) {
			reset();
			l = r = 0.f;
		}
	}
};

}  // namespace nature
}  // namespace brume
