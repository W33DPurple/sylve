#pragma once
// RACINE — BASS GTR (2026-11-18, lot SONS4, textures): the electric bass and
// the double bass, a plucked string of RACINE's own. Pure C++17, no Rack
// header; the two buffers are made in the constructor (the UI thread).
//
// (v1 cohérence, 2026-11-23) TWO PLUCKED STRINGS IN THE HOUSE, KEPT ON PURPOSE:
// CANOPEE PLUCK (canopee/Pluck.hpp: guitars, harp, clavinet, harpsichord,
// sitar..., a string per key, chords) and RACINE BASS GTR (racine/BassGtr.hpp:
// the electric bass and the double bass, one string, the line's slides and
// slaps, the bass's own body and pickups). They share the waveguide's idea, not
// their voicing; merging them would change one of the two sounds (the rule of
// the lot: no sound changes). One name each, which says what it plays.
//
// The string is a digital waveguide (Karplus-Strong extended [JOS, "Physical
// Audio Signal Processing", Extended Karplus-Strong]): one delay line closed
// through a two-tap lowpass (the losses, BRIGHT and MUTE), a first-order
// allpass (the stiffness of a wound string: its high partials a little sharp)
// and a Thiran allpass for the fraction of a sample, the whole loop solved at
// the fundamental (in tune whatever the filters delay it by) and its gain set
// from the DECAY time, always under 1: the string cannot run away.
// (At the merge: lot `cordes` writes the same kind of loop for CANOPEE,
// canopee/CordesDsp.hpp StringLoop; one of the two can take the other's.)
//
// What makes it a bass, not a string struck by a mallet (PLUCKED, Plonk):
//   - the attack of the hand, PLAY: FINGER (the flesh: a round pulse of a few
//     ms), PICK (a short pulse and the scrape of the pick), SLAP (the thumb on
//     the last fret, and at a strong velocity the POP: the string pulled and
//     let go), both hitting the frets (the string clipped against them for a
//     moment: the metallic zing);
//   - where it is plucked, TONE 1 POSITION (near the bridge: thin, at the
//     middle: round): a comb on the attack;
//   - where it is heard, TONE 2 PICKUP (ELEC): the magnetic pickup reads the
//     string at one point (a comb: bridge = nasal, neck = round) and its coil
//     resonates (BRIGHT moves it); UPRIGHT: the hollow body instead (three
//     resonances) and the thump of the finger on the wood;
//   - FRET: FRETTED, a slide climbs fret by fret (a click at each), FRETLESS,
//     it glides (and its attack is softer, the "mwah");
//   - MUTE: the palm on the strings, short and dark;
//   - NOISE: the finger leaving the string at the end of a note, the frets.
#include <cmath>
#include <cstdint>
#include <vector>

namespace racine {
namespace bassgtr {

constexpr float kPi = 3.14159265f;
constexpr float kTwoPi = 6.2831853f;

enum Body { BODY_ELEC, BODY_UPRIGHT };
enum Play { PLAY_FINGER, PLAY_PICK, PLAY_SLAP };
enum Fret { FRET_FRETTED, FRET_FRETLESS };
constexpr const char* kBodySteps = "ELEC|UPRIGHT";
constexpr const char* kPlaySteps = "FINGER|PICK|SLAP";
constexpr const char* kFretSteps = "FRETTED|FRETLESS";
/// SLAP: a velocity (accent) from this up is a POP.
constexpr float kPopAccent = 0.6f;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

/// A state-variable filter (Zavalishin's TPT), its three outputs.
struct Svf {
	float ic1 = 0.f, ic2 = 0.f, a1 = 0.f, a2 = 0.f, a3 = 0.f, k = 1.f;
	float lp = 0.f, bp = 0.f;
	void set(float hz, float q, float sr) {
		float g = std::tan(kPi * clampf(hz, 10.f, 0.45f * sr) / sr);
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
	}
	void reset() { ic1 = ic2 = lp = bp = 0.f; }
};

/// A noise that can be read at any sample of an attack (a hash of the index):
/// the comb of the plucking point reads the attack twice, now and earlier.
inline float hashNoise(uint32_t i) {
	i ^= i >> 16;
	i *= 0x7feb352du;
	i ^= i >> 15;
	i *= 0x846ca68bu;
	i ^= i >> 16;
	return (i >> 8) * (2.f / 16777216.f) - 1.f;
}

struct Source {
	// --- the string ---
	std::vector<float> line;
	int mask = 0, w = 0;
	int dInt = 100;
	float frac = 0.5f;         // the Thiran's coefficient
	float apZ = 0.f, apY = 0.f;  // its state
	float dispA = -0.2f, dispX = 0.f, dispY = 0.f;  // the stiffness allpass
	float lossB = 0.2f, lossG = 0.999f, lossX = 0.f;
	float period = 100.f;      // samples, at the pitch heard
	float hzTuned = -1.f;
	int retune = 0;
	// --- the attack ---
	int exT = -1;              // samples since the pluck, -1 = none
	float exLen = 100.f, exAmp = 0.f, exNoise = 0.f, exNoiseLen = 1.f, exDelay = 10.f;
	uint32_t exSeed = 1;
	float exLp = 0.f, exLpA = 0.5f;
	int clipLeft = 0;          // SLAP / POP: the frets clip the string this many samples more
	float clipAt = 1.f;
	int dampLeft = 0;          // a new pluck: the finger stops the old vibration first
	// --- the hand on the neck ---
	float fretPitch = 0.f;     // FRETTED: the fret held (volts), for the click at each fret
	bool fretInit = false;
	float click = 0.f;         // the envelope of a fret click / the finger leaving
	float clickTone = 0.f;
	Svf clickBp;
	uint32_t rng = 0x2545F491u;
	bool gateWas = false;
	// --- what hears it ---
	Svf coil, bodyA, bodyB, bodyC, thumpLp;
	float outLp = 0.f;
	float sr = 48000.f;

	Source() { setSampleRate(48000.f); }
	/// Sizes the line (the UI thread): 20 Hz at this rate, a power of two.
	void setSampleRate(float rate) {
		sr = rate;
		int need = static_cast<int>(sr / 20.f) + 8;
		int n = 1;
		while (n < need)
			n <<= 1;
		line.assign(static_cast<size_t>(n), 0.f);
		mask = n - 1;
		reset();
	}
	void reset() {
		for (float& v : line)
			v = 0.f;
		w = 0;
		apZ = apY = dispX = dispY = lossX = 0.f;
		exT = -1;
		clipLeft = dampLeft = 0;
		click = 0.f;
		clickBp.reset();
		coil.reset();
		bodyA.reset();
		bodyB.reset();
		bodyC.reset();
		thumpLp.reset();
		outLp = 0.f;
		hzTuned = -1.f;
		fretInit = false;
		gateWas = false;
	}
	float noise() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (rng >> 8) * (2.f / 16777216.f) - 1.f;
	}

	/// Solves the loop at `hz`: the integer delay, the Thiran's fraction and the gain.
	void tune(float hz, float t60, float bright, float stiff) {
		hz = clampf(hz, 20.f, 0.2f * sr);
		hzTuned = hz;
		float w0 = kTwoPi * hz / sr;
		lossB = clampf(0.04f + 0.42f * (1.f - bright), 0.f, 0.5f);
		dispA = -0.45f * clampf(stiff, 0.f, 1.f);
		// Phase delays at the fundamental: the two-tap lowpass, the allpass.
		float dLoss = std::atan2(lossB * std::sin(w0), (1.f - lossB) + lossB * std::cos(w0)) / w0;
		float ap = std::atan2(std::sin(w0), dispA + std::cos(w0)) - std::atan2(dispA * std::sin(w0), 1.f + dispA * std::cos(w0));
		float dDisp = ap / w0;
		period = sr / hz;
		float rest = period - dLoss - dDisp;
		int di = static_cast<int>(std::floor(rest - 0.5f));
		if (di < 2)
			di = 2;
		if (di > mask - 4)
			di = mask - 4;
		float d = rest - static_cast<float>(di);  // 0.5 .. 1.5: the Thiran is flat there
		dInt = di;
		frac = (1.f - d) / (1.f + d);
		// The gain: the fundamental loses 60 dB in t60 seconds.
		float hLoss = std::sqrt((1.f - lossB) * (1.f - lossB) + lossB * lossB + 2.f * lossB * (1.f - lossB) * std::cos(w0));
		float g = std::pow(10.f, -3.f / (clampf(t60, 0.02f, 30.f) * hz)) / std::max(hLoss, 1e-3f);
		lossG = clampf(g, 0.f, 0.99995f);
	}

	/// The attack of the hand: its pulse at sample `t` of the pluck (analytic,
	/// so that the comb of the plucking point can read it `exDelay` earlier).
	float attackAt(float t) const {
		if (t < 0.f)
			return 0.f;
		float y = 0.f;
		if (t < exLen)
			y += exAmp * (0.5f - 0.5f * std::cos(kTwoPi * t / exLen));
		if (exNoise > 0.f && t < exNoiseLen)
			y += exNoise * hashNoise(exSeed + static_cast<uint32_t>(t)) * (1.f - t / exNoiseLen);
		return y;
	}

	/// One sample. `pitch` volts (0 V = C4) as RACINE plays it (the glide, the
	/// bend, the LFO), `glided` the note after the glide alone, `target` the
	/// note's own (the frets count from it), `pluck` a new attack (not a slide).
	float process(float pitch, float glided, float target, bool gate, bool pluck, float accent, float decayKnob, float position, float pickup,
	              int body, int play, int fret, float mute, float noiseAmt, float bright) {
		const bool upright = body == BODY_UPRIGHT;
		// --- the hand on the neck: FRETTED climbs fret by fret ---
		float heard = pitch;
		if (fret == FRET_FRETTED) {
			float q = target + std::round((glided - target) * 12.f) / 12.f;
			if (!fretInit || pluck) {
				fretPitch = q;
				fretInit = true;
			}
			else if (std::fabs(q - fretPitch) > 0.5f / 12.f) {
				fretPitch = q;
				click = std::max(click, 0.35f * noiseAmt);  // the finger over a fret
				clickTone = 2500.f;
			}
			heard = fretPitch + (pitch - glided);  // the glide by frets; what the LFO, the bend, the snap add stays
		}
		float hz = 261.6256f * std::exp2(clampf(heard, -6.f, 4.f));
		// --- the loop, solved again when the pitch or the settings move ---
		float t60 = (upright ? 0.35f : 0.6f) * std::exp2(4.f * clampf(decayKnob, 0.f, 1.f));
		t60 *= 1.f - 0.88f * clampf(mute, 0.f, 1.f);
		if (!gate)
			t60 = std::min(t60, 0.09f);  // the hand lifts: the string stops
		if (dampLeft > 0) {
			t60 = std::min(0.015f, 3.75f * period / sr);  // the finger meets the string before it plucks it: (lot 24) 16 dB, in one turn of the string at most
			dampLeft--;
		}
		float br = clampf(bright, 0.f, 1.f) * (1.f - 0.7f * clampf(mute, 0.f, 1.f)) * (upright ? 0.55f : 1.f);
		if (--retune <= 0 || std::fabs(hz - hzTuned) > 0.002f * hz || dampLeft == 1) {
			tune(hz, t60, br, upright ? 0.25f : 0.6f);
			retune = 16;
		}
		// --- a pluck ---
		if (pluck) {
			exT = 0;
			float a = clampf(accent, 0.f, 1.f);
			float ms = sr / 1000.f;
			exSeed = static_cast<uint32_t>(rng);
			bool pop = play == PLAY_SLAP && a >= kPopAccent;
			switch (play) {
				case PLAY_PICK:
					exLen = 0.45f * ms;
					exAmp = 0.9f + 0.4f * a;
					exNoise = 0.25f;
					exNoiseLen = 2.5f * ms;
					exLpA = 1.f;
					clipLeft = 0;
					break;
				case PLAY_SLAP:
					exLen = (pop ? 0.3f : 0.7f) * ms;
					exAmp = (pop ? 1.6f : 1.35f) + 0.4f * a;
					exNoise = pop ? 0.5f : 0.35f;
					exNoiseLen = (pop ? 1.2f : 1.8f) * ms;
					exLpA = 1.f;
					clipLeft = static_cast<int>((pop ? 0.05f : 0.08f) * sr);
					clipAt = pop ? 0.45f : 0.55f;
					break;
				default:  // FINGER (FRETLESS: rounder still)
					exLen = (3.6f - 1.6f * a + (fret == FRET_FRETLESS ? 1.f : 0.f)) * ms;
					exAmp = 0.75f + 0.45f * a;
					exNoise = 0.f;
					exNoiseLen = 1.f;
					exLpA = 1.f - std::exp(-kTwoPi * (1400.f + 2600.f * a) / sr);
					clipLeft = 0;
					break;
			}
			if (upright) {  // the double bass: the finger always, wider, the wood knocks
				exLen = std::max(exLen, 2.5f * ms);
				exLpA = std::min(exLpA, 1.f - std::exp(-kTwoPi * (700.f + 1200.f * a) / sr));
			}
			exAmp *= 0.6f + 0.4f * a;
			// (lot 24) High up the neck the finger is no longer than the string's turn: its 2 to 3.6 ms had
			// nothing left to give at A4 (-10 dB), A5 (-30), A6 (-40).
			exLen = std::min(exLen, 0.7f * sr / std::max(hz, 20.f));
			// Where it is plucked: from near the bridge (thin) to the middle (round).
			exDelay = (0.04f + 0.4f * clampf(position, 0.f, 1.f)) * period;
			dampLeft = std::max(2, static_cast<int>(std::min(0.004f * sr, 0.95f * sr / std::max(hz, 20.f))));  // (lot 24) one turn at most: past it, it damped the new pluck
			fretPitch = fret == FRET_FRETTED ? target + std::round((glided - target) * 12.f) / 12.f : fretPitch;
		}
		float ex = 0.f;
		if (exT >= 0) {
			float t = static_cast<float>(exT);
			ex = attackAt(t) - attackAt(t - exDelay);
			exLp += exLpA * (ex - exLp);
			ex = exLp;
			exT++;
			if (static_cast<float>(exT) > std::max(exLen, exNoiseLen) + exDelay + 4.f) {
				exT = -1;
				exLp = 0.f;
			}
		}
		// --- the finger leaving the string ---
		if (gateWas && !gate) {
			click = std::max(click, 0.25f * noiseAmt);
			clickTone = 1800.f;
		}
		gateWas = gate;
		// --- the loop ---
		float x = line[static_cast<size_t>((w - dInt) & mask)];
		// Thiran: the fraction of a sample.
		float yf = frac * x + apZ - frac * apY;
		apZ = x;
		apY = yf;
		// The losses (two taps), then the stiffness.
		float yl = lossG * ((1.f - lossB) * yf + lossB * lossX);
		lossX = yf;
		float yd = dispA * yl + dispX - dispA * dispY;
		dispX = yl;
		dispY = yd;
		float v = yd + ex;
		// SLAP, POP: the string hits the frets for a moment (only takes energy away).
		if (clipLeft > 0) {
			clipLeft--;
			float th = clipAt * std::max(0.3f, exAmp);
			if (v > th)
				v = th + 0.25f * (v - th);
			else if (v < -th)
				v = -th + 0.25f * (v + th);
		}
		if (!std::isfinite(v))
			v = 0.f;
		line[static_cast<size_t>(w & mask)] = v;
		w++;
		// --- what hears it ---
		float y;
		if (!upright) {
			// The magnetic pickup: the string read at one point (the comb), its coil.
			float pu = 0.05f + 0.25f * clampf(pickup, 0.f, 1.f);
			float dp = pu * period;
			int di = static_cast<int>(dp);
			float f = dp - static_cast<float>(di);
			float a0 = line[static_cast<size_t>((w - 1 - di) & mask)], a1 = line[static_cast<size_t>((w - 2 - di) & mask)];
			float past = a0 + (a1 - a0) * f;
			float comb = (v - past) / std::pow(2.f * std::sin(kPi * pu), 0.7f);
			coil.set(2000.f + 3000.f * br, 1.1f + 0.6f * br, sr);
			coil.process(comb);
			y = coil.lp;
		}
		else {
			// The hollow body: three resonances under the string, the thump of the finger.
			bodyA.set(98.f, 3.f, sr);
			bodyB.set(205.f, 2.5f, sr);
			bodyC.set(480.f, 2.f, sr);
			bodyA.process(v);
			bodyB.process(v);
			bodyC.process(v);
			thumpLp.set(260.f, 0.8f, sr);
			thumpLp.process(ex);
			float raw = 0.55f * v + 1.1f * bodyA.bp + 0.8f * bodyB.bp + 0.4f * bodyC.bp + 2.2f * thumpLp.lp;
			outLp += (1.f - std::exp(-kTwoPi * 2600.f / sr)) * (raw - outLp);
			y = outLp;
		}
		// The fret clicks and the finger off the string.
		if (click > 1e-4f) {
			clickBp.set(clickTone, 1.4f, sr);
			clickBp.process(noise() * click);
			y += clickBp.bp;
			click *= std::exp(-1.f / (0.012f * sr));
		}
		return y;
	}
};

}  // namespace bassgtr
}  // namespace racine
