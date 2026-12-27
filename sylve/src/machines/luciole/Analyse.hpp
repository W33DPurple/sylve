#pragma once
// LUCIOLE: what it hears, computed on the audio thread at a minimal cost.
// Pure C++17, no Rack header (tests/test_luciole.cpp drives it with synthetic
// signals).
//
//   bands     sub (< 90 Hz), grave (90-250), medium (250-2500), aigu (> 2.5 k):
//             a crossover of six one-pole lowpasses (two in series a cut),
//             at every sample: twelve multiply-adds;
//   envelopes a fast follower per band (every sample), then at the control
//             rate (one sample in kCtl) a slow one, the level, the brilliance
//             (the centroid of the four bands, 0 = dark, 1 = bright);
//   onsets    KICK on sub + grave, CAISSE on the medium (not within 40 ms of a
//             kick), CHARLEY on the aigu: the fast envelope over the slow one
//             by a ratio that the sensitivity sets, rising, past a refractory
//             time; each a pulse (1, falling) and a count;
//   montee    the energy of the low end goes (a break) while the rest holds
//             or grows: MONTEE rises toward 1; the low end comes back after
//             at least two seconds away: DROP (a pulse, a count), MONTEE to 0.
// Nothing allocated, no lock: the image reads a copy (Look) the module
// publishes (double buffer) and a ring of the mono signal (atomics).
#include "Params.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace luciole {

enum Band { B_SUB, B_GRAVE, B_MEDIUM, B_AIGU, B_COUNT };
constexpr const char* kBandNames[B_COUNT] = {"SUB", "LOW", "MID", "HIGH"};

/// The machines on the rack bus (core::kRackMachines; Luciole.cpp checks it).
constexpr int kMachines = 17;

/// One sample in kCtl runs the control part (48 kHz: 3 kHz).
constexpr int kCtl = 16;

struct OnePole {
	float a = 0.f, z = 0.f;
	void set(float hz, float sr) { a = 1.f - std::exp(-6.2831853f * hz / sr); }
	float run(float x) {
		z += a * (x - z);
		return z;
	}
};

/// A state-variable filter (TPT, Butterworth Q): low and high pass at once.
struct Svf {
	float g = 0.f, k = 1.41421356f, h = 0.f, s1 = 0.f, s2 = 0.f;
	void set(float hz, float sr) {
		g = std::tan(3.14159265f * std::min(hz, sr * 0.45f) / sr);
		h = 1.f / (1.f + g * (g + k));
	}
	void run(float x, float& lp, float& hp) {
		float hpv = (x - s1 * (g + k) - s2) * h;
		float bp = g * hpv + s1;
		s1 = g * hpv + bp;
		float lpv = g * bp + s2;
		s2 = g * bp + lpv;
		lp = lpv;
		hp = hpv;
	}
	float low(float x) {
		float l, hh;
		run(x, l, hh);
		return l;
	}
	float high(float x) {
		float l, hh;
		run(x, l, hh);
		return hh;
	}
};

/// Attack / release follower (coefficients per call).
struct Follower {
	float up = 1.f, down = 0.f, y = 0.f;
	void set(float attackS, float releaseS, float rate) {
		up = attackS <= 0.f ? 1.f : 1.f - std::exp(-1.f / (attackS * rate));
		down = releaseS <= 0.f ? 1.f : 1.f - std::exp(-1.f / (releaseS * rate));
	}
	float run(float x) {
		y += (x > y ? up : down) * (x - y);
		return y;
	}
};

/// An onset detector at the control rate.
struct Onset {
	Follower base;            // the slow envelope it is compared to
	float refractory = 0.1f;  // seconds
	float wait = 0.f;
	float last = 0.f;
	float pulse = 0.f;
	uint32_t count = 0;
	/// `e`: the fast envelope; `ratio`: over the base by that much; `floor`: at least this.
	bool run(float e, float ratio, float floor, float dt) {
		float b = base.run(e);
		bool rising = e > last;
		last = e;
		if (wait > 0.f)
			wait -= dt;
		if (wait <= 0.f && rising && e > b * ratio + floor) {
			wait = refractory;
			pulse = 1.f;
			count++;
			return true;
		}
		return false;
	}
};

struct Analyser {
	float sr = 48000.f;
	float gain = 1.f;     // linear (P_GAIN)
	float smooth = 0.35f; // P_SMOOTH: the release of the envelopes
	float sens = 0.5f;    // P_ONSET
	// The crossover: each edge two Butterworth sections (24 dB / octave), the bands split
	// in a chain (the high part of an edge goes on to the next one).
	Svf e90, e90l, e90h, e250, e250l, e250h, e2k5, e2k5l, e2k5h;
	Follower fast[B_COUNT];
	Follower slow[B_COUNT];
	Follower lev, levSlow;
	Onset kick, snare, hat;
	int ctl = 0;
	float acc[B_COUNT] = {};  // the fast envelopes summed over a control period (their mean)
	// The outputs (control rate), 0..~1.
	float band[B_COUNT] = {}, bandSlow[B_COUNT] = {};
	float level = 0.f, centroid = 0.f;
	float build = 0.f, drop = 0.f;
	uint32_t drops = 0;
	float sinceKick = 1.f;
	float snareWait = 0.f;  // a snare heard, waiting to be sure it is not a kick
	float snareRef = 0.f, accMed = 0.f;
	// MONTEE / DROP.
	Follower lowS, lowRef, restS;
	float awayTime = 0.f;
	float hush = 0.f;  // seconds of silence while the low is away
	float back = 0.f;  // (corr3) seconds the low is back, too weak for a DROP
	bool away = false;

	Analyser() { setSampleRate(48000.f); }
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		for (Svf* f : {&e90, &e90l, &e90h})
			f->set(90.f, sr);
		for (Svf* f : {&e250, &e250l, &e250h})
			f->set(250.f, sr);
		for (Svf* f : {&e2k5, &e2k5l, &e2k5h})
			f->set(2500.f, sr);
		configure();
	}
	/// The followers' times from SMOOTH and the sensitivity (call after a change).
	void configure() {
		const float cr = sr / kCtl;
		const float rel = 0.02f + 0.18f * smooth;  // 20 to 200 ms
		for (int b = 0; b < B_COUNT; b++) {
			fast[b].set(0.0005f, b == B_SUB ? rel * 1.5f : rel, sr);
			slow[b].set(0.25f, 0.8f + smooth, cr);
		}
		lev.set(0.005f, rel, cr);
		levSlow.set(0.4f, 1.5f, cr);
		kick.base.set(0.15f, 0.15f, cr);
		snare.base.set(0.12f, 0.12f, cr);
		hat.base.set(0.06f, 0.06f, cr);
		kick.refractory = 0.12f;
		snare.refractory = 0.1f;
		hat.refractory = 0.07f;  // a 16th at 200 BPM is 75 ms
		lowS.set(0.15f, 0.3f, cr);
		lowRef.set(0.05f, 12.f, cr);  // the low end's usual level: up at once, down slowly
		restS.set(0.3f, 0.6f, cr);
	}
	void setParams(float gainDb, float smoothing, float sensitivity) {
		gain = std::pow(10.f, gainDb / 20.f);
		if (std::fabs(smoothing - smooth) > 1e-4f || std::fabs(sensitivity - sens) > 1e-4f) {
			smooth = smoothing;
			sens = sensitivity;
			configure();
		}
	}
	void reset() {
		const float rate = sr, g = gain, sm = smooth, se = sens;
		*this = Analyser();
		gain = g;
		smooth = sm;
		sens = se;
		setSampleRate(rate);
	}

	/// One sample of the stereo input (volts, +-5 V = full scale).
	/// True: a control period ended (the outputs moved).
	bool process(float l, float r) {
		float x = (l + r) * 0.1f * gain;  // mono, 5 V = 1
		if (!(x > -100.f && x < 100.f))
			x = 0.f;  // NaN or a runaway: nothing
		float lo, hi;
		e90.run(x, lo, hi);
		const float sub = e90l.low(lo), above90 = e90h.high(hi);
		e250.run(above90, lo, hi);
		const float grave = e250l.low(lo), above250 = e250h.high(hi);
		e2k5.run(above250, lo, hi);
		const float med = e2k5l.low(lo), aigu = e2k5h.high(hi);
		acc[B_SUB] += fast[B_SUB].run(std::fabs(sub));
		acc[B_GRAVE] += fast[B_GRAVE].run(std::fabs(grave));
		acc[B_MEDIUM] += fast[B_MEDIUM].run(std::fabs(med));
		accMed += std::fabs(med);
		acc[B_AIGU] += fast[B_AIGU].run(std::fabs(aigu));
		if (++ctl < kCtl)
			return false;
		ctl = 0;
		control();
		return true;
	}
	void control() {
		const float dt = kCtl / sr;
		// The four bands as heard: the highs carry less energy in music (pink), tilted up.
		static const float tilt[B_COUNT] = {1.1f, 1.3f, 2.2f, 4.f};
		float sum = 0.f;
		for (int b = 0; b < B_COUNT; b++) {
			float e = acc[b] * (1.f / kCtl) * tilt[b];
			acc[b] = 0.f;
			band[b] = e;
			bandSlow[b] = slow[b].run(e);
			sum += e;
		}
		level = lev.run(sum * 0.5f);
		levSlow.run(level);
		centroid += 0.02f * (((band[B_GRAVE] + 2.f * band[B_MEDIUM] + 3.f * band[B_AIGU]) / (3.f * sum + 1e-6f)) - centroid);
		// Onsets: the ratio from the sensitivity (more sensitive: a smaller jump).
		const float ratio = 2.3f - 1.0f * sens;
		const float floorK = 0.012f, floorS = 0.01f, floorH = 0.006f;
		sinceKick += dt;
		if (kick.run(band[B_SUB] + band[B_GRAVE], ratio, floorK, dt))
			sinceKick = 0.f;
		// A snare is a jump of the medium WITH noise in the highs (the click and the sweep
		// of a kick have none), and its medium lasts: it waits 20 ms and is heard only if
		// the raw medium (no envelope) still holds a third of it (a hat is gone by then).
		const float medRaw = accMed * (1.f / kCtl);
		accMed = 0.f;
		if (snare.run(band[B_MEDIUM], ratio, floorS, dt)) {
			snare.count--;
			snare.pulse = 0.f;
			if (band[B_AIGU] > 0.8f * band[B_MEDIUM]) {
				snareWait = 0.02f;
				snareRef = medRaw;
			}
		}
		if (snareWait > 0.f) {
			snareWait -= dt;
			if (snareWait <= 0.f && medRaw > 0.35f * snareRef) {
				snare.count++;
				snare.pulse = 1.f;
			}
		}
		hat.run(band[B_AIGU], ratio * 0.9f, floorH, dt);
		const float fall = std::exp(-dt / 0.12f);
		kick.pulse *= fall;
		snare.pulse *= fall;
		hat.pulse *= std::exp(-dt / 0.06f);
		drop *= std::exp(-dt / 0.6f);
		// MONTEE / DROP.
		float low = lowS.run(band[B_SUB] + band[B_GRAVE]);
		// (corr3) While the low is away its usual level waits: run on, it fell to what was left
		// of it, and a DROP came in the middle of a long break.
		const float ref = away ? lowRef.y : lowRef.run(low);
		float rest = restS.run(band[B_MEDIUM] + band[B_AIGU]);
		const bool heard = ref > 0.02f;
		if (heard && low < 0.3f * ref && rest > 0.25f * low + 0.005f) {
			away = true;
			awayTime += dt;
			back = 0.f;
			// Toward 1 in about eight seconds, faster when the rest grows (a riser).
			float push = rest > 0.01f ? 1.f : 0.3f;
			build += dt / 8.f * push * (1.f - build) * 2.f;
			if (build > 1.f)
				build = 1.f;
			if (awayTime > 90.f) {  // (corr3) no break: the music has less low now
				away = false;
				awayTime = 0.f;
				lowRef.y = low;
			}
		}
		else if (away && low > 0.6f * ref) {
			if (awayTime > 2.f) {
				drop = 1.f;
				drops++;
			}
			away = false;
			awayTime = back = 0.f;
			build = 0.f;
		}
		else if (!away)
			build *= std::exp(-dt / 0.5f);
		else if (low >= 0.3f * ref && (back += dt) > 4.f) {  // (corr3) it went on with a lower low: no DROP, the climb over
			away = false;
			awayTime = back = 0.f;
			lowRef.y = low;
		}
		// All silent under a break: a beat or two keeps the climb for its DROP; past 1.5 s it
		// falls, past 4 s the break is over.
		if (away && rest < 0.005f) {
			hush += dt;
			if (hush > 1.5f)
				build *= std::exp(-dt / 0.8f);
			if (hush > 4.f) {
				away = false;
				awayTime = 0.f;
			}
		}
		else
			hush = 0.f;
	}
	/// The value of a source (the matrix's rows), 0..1; `beat` = Core's beats.
	float source(int s, double beat) const {
		auto c = [](float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); };
		switch (s) {
			case SRC_SUB: return c(band[B_SUB] * 2.f);
			case SRC_GRAVE: return c(band[B_GRAVE] * 2.f);
			case SRC_MEDIUM: return c(band[B_MEDIUM] * 2.f);
			case SRC_AIGU: return c(band[B_AIGU] * 2.f);
			case SRC_KICK: return kick.pulse;
			case SRC_CAISSE: return snare.pulse;
			case SRC_CHARLEY: return hat.pulse;
			case SRC_BRILL: return c(centroid * 1.5f);
			case SRC_MONTEE: return c(build);
			case SRC_TEMPS: {
				double f = beat - std::floor(beat);
				return static_cast<float>(1.0 - f) * static_cast<float>(1.0 - f);
			}
			case SRC_DROP: return drop;
			default: return 0.f;
		}
	}
};

/// (corr flux F18, T54) The ten values LUCIOLE publishes on the rack bus
/// (core::RackMod::publishLuciole, order core::LucioleValue: KICK, CAISSE,
/// CHARLEY, SUB, GRAVE, MEDIUM, AIGU, BRILL, MONTEE, DROP), 0..1 as its CVs.
inline void rackValues(const Analyser& a, float* out) {
	out[0] = a.kick.pulse;
	out[1] = a.snare.pulse;
	out[2] = a.hat.pulse;
	out[3] = a.band[B_SUB] * 2.f;
	out[4] = a.band[B_GRAVE] * 2.f;
	out[5] = a.band[B_MEDIUM] * 2.f;
	out[6] = a.band[B_AIGU] * 2.f;
	out[7] = a.centroid * 1.5f;
	out[8] = a.build;
	out[9] = a.drop;
}

/// (lot mot5) The machine followed, from what it publishes (its sound on the voice
/// bus, its line): a level, its hits. Audio thread; no lock.
struct LinkHear {
	Follower fast;
	Onset hit;
	float sr = 0.f, level = 0.f, acc = 0.f, note = 0.f;
	int ctl = 0;
	bool on = false, noteOn = false;
	uint16_t serial = 0;
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		fast.set(0.001f, 0.09f, sr);
		hit.base.set(0.10f, 0.12f, sr / kCtl);
		hit.refractory = 0.09f;
	}
	/// One sample: `x` its sound (volts, mono), `heard` false = the machine is not there.
	/// `told`: its strikes are known (FORET's kick, a line): its level alone is read here.
	void sound(float x, bool heard, bool told = false) {
		on = heard;
		acc += fast.run(std::isfinite(x) ? std::fabs(x) * 0.2f : 0.f);
		if (++ctl < kCtl)
			return;
		ctl = 0;
		const float e = acc * (1.f / kCtl), dt = kCtl / sr;
		acc = 0.f;
		level = e;
		if (told)
			hit.base.run(e), hit.last = e;
		else
			hit.run(e, 1.7f, 0.02f, dt);
		hit.pulse *= std::exp(-dt / 0.12f);
	}
	/// Its line now: a new note strikes (a legato line has no jump of level).
	void line(float volts, bool gate, uint16_t ser, bool strikes = true) {
		if (gate && std::isfinite(volts)) {
			note = volts * 12.f;
			if (strikes && (!noteOn || (ser && ser != serial))) {
				hit.pulse = 1.f;
				hit.count++;
			}
		}
		serial = ser;
		noteOn = gate;
	}
	void rest() {
		level = 0.f;
		on = noteOn = false;
		hit.pulse = 0.f;
	}
};

/// What the image reads at each frame: the module publishes it from the audio
/// thread (about 190 times a second), the UI thread copies the front one.
struct Look {
	float v[P_COUNT] = {};
	float band[B_COUNT] = {}, bandSlow[B_COUNT] = {};
	float kick = 0.f, snare = 0.f, hat = 0.f;
	uint32_t kicks = 0, snares = 0, hats = 0, drops = 0;
	float centroid = 0.f, build = 0.f, drop = 0.f, level = 0.f;
	double beat = 0.0;  // Core's beats (24 ticks), between ticks too
	// (corr3) The same in the rack's meter: where in the bar (0..1) and in its beat, the quarter
	// notes since the bar line, the number of the bar.
	float barPhase = 0.f, beatPhase = 0.f;
	double barBeat = 0.0, barNumber = 0.0;
	float bpm = 120.f;
	bool running = false;
	int root = 0;
	uint32_t keyRgb = 0x40C040;  // the colour of Core's scale (its pad colour)
	bool minor = false;
	float ev[EV_COUNT] = {};
	float energy = 0.5f;
	float rackEnergy = 0.f;
	uint32_t serial = 0;
	bool listening = false;  // a signal comes in (jacks or Core)
	// (lot mot5) The other machines: every envelope of the rack bus; the machine followed
	// (its level, its hits, its note in semitones over C4 and its gate).
	float mach[kMachines] = {};
	float link = 0.f, note = 0.f, strike = 0.f;
	uint32_t linkHits = 0;
	bool noteOn = false, linkOn = false;
	int picture = 0;  // (lot 12) the one that plays, 0.. (the hand's, or as NextOn goes)
};

/// The signal for the image (the spectrum, the beam of SCOPE), left and right:
/// written every other sample on the audio thread, read on the UI thread.
/// Atomics, relaxed: a frame may mix two moments, never a torn float.
struct ScopeRing {
	static constexpr int kSize = 4096;
	std::atomic<float> l[kSize], r[kSize];
	std::atomic<uint32_t> pos{0};
	int half = 0;
	ScopeRing() {
		for (int i = 0; i < kSize; i++) {
			l[i].store(0.f, std::memory_order_relaxed);
			r[i].store(0.f, std::memory_order_relaxed);
		}
	}
	void write(float left, float right) {
		if (++half < 2)
			return;
		half = 0;
		const uint32_t p = pos.load(std::memory_order_relaxed), at = p & (kSize - 1);
		l[at].store(left, std::memory_order_relaxed);
		r[at].store(right, std::memory_order_relaxed);
		pos.store(p + 1, std::memory_order_release);
	}
	/// The last `n` samples (oldest first), at most kSize / 2 (the writer goes on meanwhile).
	void read(float* left, float* right, int n) const {
		const uint32_t p = pos.load(std::memory_order_acquire);
		for (int i = 0; i < n; i++) {
			const uint32_t at = (p - static_cast<uint32_t>(n) + static_cast<uint32_t>(i)) & (kSize - 1);
			left[i] = l[at].load(std::memory_order_relaxed);
			right[i] = r[at].load(std::memory_order_relaxed);
		}
	}
};

}  // namespace luciole
