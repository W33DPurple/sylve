#pragma once
// (r2, brume_recolte_orage) BRUME: a GEN that comes out at the level of the
// factory atmospheres (son.md S4: 24 GEN from -27 to -16 LUFS). Pure C++17,
// nothing allocated (audio thread: the rack's GEN runs there).
//
// Estimating the loudness of a drawn atmosphere from its controls does not
// work (tried: the engines' and sounds' own loudness, LEVEL and the notes
// gave an estimate 8 LU off: the tone, the swell and the space weigh as much).
// So the GEN listens to itself, K-weighted as BS.1770 (core of ECORCE's meter,
// ecorce/Loudness.hpp), and the LEVEL of every layer the GEN drew moves by the
// same ratio so that it lands on kTarget. The balance the GEN drew stays. The
// hand wins: a LEVEL moved, another GEN, MUTATE, a scene called, Undo = no
// correction. A layer KEPT (row 8 of the GEN page) is never touched.
//
// (2026-11-17, fix) It used to wait 4 s, listen 4 s, then glide 1.5 s, within
// 9 dB: a GEN every bar was never corrected (13 dB from one to the next) and
// in the window one plays, 21 dB apart. Now: kSettle s after the sound is
// there, it corrects as it listens (a first estimate after kFirst s, refined
// every kEvery s until kWindow s; the level glides over kGlide s), within
// kMaxUp / kMaxDown dB. What it hears is taken back to the level of before its
// correction (the K-weighted energy divided by the gain it gave).
#include "../../core/KeepText.hpp"
#include "../ecorce/Loudness.hpp"
#include "Params.hpp"

#include <algorithm>
#include <cmath>

namespace brume {

struct GenTrim {
	// (2026-11-18, fix2) It listened 4 s and froze its mean: the pads that
	// swell for longer came out 4 dB apart from one seed to the next 6-14 s
	// after (10.8 dB over the 32 GEN), and a GEN at every bar was corrected
	// only after 2 s. Now: a first estimate after 0.5 + 0.5 s, then it keeps
	// listening for 12 s on a sliding window (kMemory s), so that it follows
	// the swell to its end.
	static constexpr float kSettle = 0.5f;  // s: the first swell of a GEN
	static constexpr float kFirst = 0.5f;   // s listened before the first correction
	static constexpr float kEvery = 0.25f;  // s between two estimates
	static constexpr float kWindow = 12.f;  // s listened in all
	static constexpr float kMemory = 2.f;   // s: the sliding window of what it hears
	// (corr2 melodie, M16) What this GEN listens to: kWindow / kMemory, unless the caller asks
	// for longer after start() (FRICHE's hard drones swell for 20 bars: kLongWindow / kLongMemory).
	static constexpr float kLongWindow = 32.f, kLongMemory = 4.f;
	float window = kWindow, memory = kMemory;
	static constexpr float kGlide = 0.3f;   // s: the correction glides in, as a fader
	static constexpr float kRamp = kGlide;  // (the name of before, for the tests)
	static constexpr float kTarget = -21.f; // LUFS: the factory atmospheres of a new BRUME (RAPPORT_R2)
	float target = kTarget;                  // PAS 2/5 GEN enc 5 (Gen Lvl)
	static constexpr float kMaxUp = 12.f, kMaxDown = 12.f, kDeadband = 1.f;  // dB
	// (lot1512 niveaux, M16) How far up it may go now (dB): kMaxUp, 0 while FRICHE's GEN morphs
	// (the new layers swell in over the morph: what it hears first is quieter than what comes).
	float upDb = kMaxUp;

	enum State { IDLE, SETTLE, MEASURE, RAMP };
	int state = IDLE;
	float t = 0.f, nextAt = 0.f;
	double sum = 0.0;
	long n = 0;
	uint8_t layers = 0;  // the layers it may move (drawn by the GEN, not kept)
	float from[kLayers] = {}, to[kLayers] = {}, set[kLayers] = {};
	float kNow = 1.f, kGoal = 1.f;  // the factor on LEVEL given / aimed at
	float lastDb = 0.f, lastLufs = -99.f;  // what it did (tests, display)
	ecorce::KWeighting kl, kr;
	float sr = 48000.f, glideK = 0.f;

	void setSampleRate(float s) {
		sr = s > 1000.f ? s : 48000.f;
		kl.setSampleRate(sr);
		kr.setSampleRate(sr);
		glideK = 1.f - std::exp(-1.f / (kGlide * sr));
	}
	/// A GEN of sound: listen, then correct the `mask` layers.
	void start(uint8_t mask) {
		waits = false;
		state = mask ? SETTLE : IDLE;
		layers = mask;
		t = 0.f;
		sum = 0.0;
		n = 0;
		kNow = kGoal = 1.f;
		lastDb = 0.f;
		window = kWindow;  // (corr2 melodie, M16) as before unless asked
		memory = kMemory;
		kl.reset();
		kr.reset();
		if (glideK <= 0.f)
			setSampleRate(sr);
	}
	void stop() { state = IDLE; }
	bool waits = false;  // (corrlis) read from a patch: it waits for the first sound
	template <typename A>
	void keep(A& a) {
		a(window), a(memory), a(target), a(upDb), a(state), a(t), a(nextAt), a(sum), a(n), a(layers);
		a(from), a(to), a(set), a(kNow), a(kGoal), a(lastDb), a(lastLufs);
		if (A::reads) {
			state = state < IDLE || state > RAMP ? IDLE : state;
			waits = true;
			kl.reset();
			kr.reset();
			if (glideK <= 0.f)
				setSampleRate(sr);
		}
	}
	bool busy() const { return state != IDLE; }

	/// Every sample: BRUME's output (volts), its LEVEL knobs (`level(l)` gives
	/// a reference to the knob of layer l). True while it works.
	template <typename Level>
	void tick(float outL, float outR, Level&& level) {
		if (state == IDLE)
			return;
		if (waits) {
			if (!(std::fabs(outL) + std::fabs(outR) > 1e-3f))
				return;
			waits = false;
		}
		float dt = 1.f / sr;
		if (state == SETTLE && t == 0.f)
			for (int l = 0; l < kLayers; l++)
				from[l] = set[l] = level(l);
		// A LEVEL moved by anything else than this: the hand wins.
		for (int l = 0; l < kLayers; l++)
			if (((layers >> l) & 1) && level(l) != set[l]) {
				state = IDLE;
				return;
			}
		t += dt;
		if (state == SETTLE) {
			// The filters run from the start (no step at the window).
			kl.process(outL * 0.1);
			kr.process(outR * 0.1);
			if (t >= kSettle) {
				state = MEASURE;
				t = 0.f;
				nextAt = kFirst;
			}
			return;
		}
		if (state == MEASURE) {
			double a = kl.process(outL * 0.1), b = kr.process(outR * 0.1);
			double g2 = static_cast<double>(kNow) * kNow;  // LEVEL squared is the gain: energy / k^4
			// The mean of the start, then a sliding window of kMemory s.
			n++;
			double w = 1.0 / static_cast<double>(std::min<long>(n, static_cast<long>(memory * sr)));
			sum += ((a * a + b * b) / (g2 * g2) - sum) * w;
			if (t >= nextAt) {
				nextAt += kEvery;
				lastLufs = ecorce::loudnessOf(sum);
				if (lastLufs < -60.f) {  // silent (notes off, Master down): nothing to say
					if (t >= window) {
						state = IDLE;
						lastDb = 0.f;
						return;
					}
				}
				else {
					float db = target - lastLufs;
					db = db > upDb ? upDb : (db < -kMaxDown ? -kMaxDown : db);
					// Inside the deadband: nothing, unless it corrects already (then it
					// keeps refining: no toggling between 0 and 1 dB).
					if (std::fabs(db) < kDeadband && lastDb == 0.f)
						db = 0.f;
					lastDb = db;
					kGoal = std::pow(10.f, db / 40.f);  // the gain is LEVEL squared
				}
				if (t >= window)
					state = RAMP;
			}
		}
		// The glide (while it listens, then to the last estimate).
		kNow += (kGoal - kNow) * glideK;
		bool there = std::fabs(kGoal - kNow) < 1e-3f;
		if (there)
			kNow = kGoal;
		for (int l = 0; l < kLayers; l++)
			if ((layers >> l) & 1) {
				float lo = from[l] < 0.05f ? from[l] : 0.05f;
				float v = from[l] * kNow;
				to[l] = from[l] * kGoal;
				set[l] = v < lo ? lo : (v > 1.f ? 1.f : v);
				level(l) = set[l];
			}
		if (state == RAMP && there) {
			state = IDLE;
			done = true;
		}
	}
	bool done = false;  // the correction just landed (the caller stores it, then clears this)
};

}  // namespace brume
