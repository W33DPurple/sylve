#pragma once
// SPORE: the two bands, the two sounds and the morph, the output stage. Pure
// C++17, no Rack header.
//
//   SUB    a sine (Sub Wave turns it into a triangle), one voice, its phase
//          set back to zero at every new note (a click-free start: what was
//          sounding is faded out in a millisecond and a half), never driven,
//          with its own level, octave (0 / -1) and glide. Its envelope is
//          the amplitude contour of the sound (modeld::Contour).
//   BODY   the character voice (Bodies.hpp), driven as hard as wanted.
//   The crossover is a Linkwitz-Riley of the eighth order (two fourth-order
//   Butterworths in a row on each side, r1000::Svf sections): the body loses
//   everything under it, the SUB everything over it, and the two add up to
//   the input with its phase turned (an all-pass). Below the crossover the
//   output is the SUB alone, the same on both sides.
//
// Two sounds, A and B. The morph goes from A to B: when the two have the same
// family one body plays the controls in between (a switch takes B's position
// past the middle), when they differ the two bodies play, each its own sound,
// crossfaded at equal power; only A runs at the A end, only B at the B end.
// The SUB's controls are always in between.
//
// DUO (2026-11-02): A and B each play a line of their own (two note streams,
// the second handed in as `playB`). Each body plays its own sound on its own
// notes, each line has its own SUB (the second sub runs only then), and the
// morph is the balance of the two lines: the middle = both in full, the A end
// = A's line alone, the B end = B's. Without `playB`: as before, sample for
// sample.
//
// Each sound has an LFO (SPORE's own, Lfo below): a sine, a triangle, a
// falling saw, a square or a random step, free (0.05 to 20 Hz) or on Core's
// tempo (four bars to a sixteenth, on the bar while the clock runs), from
// where it is or from the start of each note, onto the cutoff, the pitch,
// TONE 1 (the width of SQUARE: PWM), the drive or the level. Each body hears
// the LFO of its own sound; a body that plays the morph of one family, and the
// SUB, hear the two in between. The pressure is dosed by the PRESS of the
// sound that plays (of the two in between in a morph).
//
// The output stage: the side chain (a cable into SC IN, or FORET's kick later:
// In::sidechainInternal) ducks both bands; the glue compressor holds the mix
// together; the echo send takes the body (above the crossover) into the
// JP-8000's delay (jp8000::Delay, the only echo in PushRack: a clean digital
// one, no tape), whose repeats come back on the two sides, and out of the
// SEND jack for an external echo.
//
// A band taken out on its own jack (2026-10-27, as FORET's tracks: In::subOut,
// In::bodyOut, set when the SUB or BODY jack is cabled) leaves the mix right
// after the side chain: the glue, the insert PRE, the echo send (and so the
// SEND jack), the volume's mix and the insert POST all take the other band
// only; the band's own jack carries exactly what it did. Both cabled: the mix
// is silent but for the echo's tail. Neither: as before, sample for sample.
#include "Bodies.hpp"
#include "../../core/ExportRelease.hpp"
#include "../../core/SepFade.hpp"  // (v1 coherence) an own jack fades in / out of the mix
#include "Son.hpp"
#include "Cry.hpp"  // (v2-spore) the cry, the dirt, the space
#include "../jp8000/Effects.hpp"
#include "../tr1000/Master.hpp"
#include "../../core/Insert.hpp"
#include "../../core/VelVol.hpp"  // (lot 24) VEL>VOL

#include <atomic>

namespace spore {

/// (lot 24) The sources whose force was not heard in their timbre (tools of the analysis of 28/12:
/// under 1.5 dB of spectrum between velocity 13 and an accent): VEL>VOL opens one of their controls too.
enum VelWhere { VW_NONE, VW_TONE1, VW_TONE2, VW_CUTOFF };
constexpr VelWhere velWhere(int f) {
	switch (f) {
		case F_SINE:      // Harm 2
		case F_SUB808:    // Click
		case F_TRI:       // Fold
		case F_ROLLING:   // Formant
		case F_WEST:      // Timbre
		case F_WAVETABLE: // Wave
		case F_PULSAR:    // Formant
		case F_FMDAC:     // Index
		case F_HERTZ:     // Amount
		case F_SYNTHI:    // X-Mod
		case F_ONDES:     // Timbre
		case F_THEREMIN:  // Timbre
			return VW_TONE1;
		case F_FM:        // Index
		case F_FMHOT:     // Index
		case F_TRAUTO:    // Formant
		case F_CLUSTER:   // Warp
			return VW_TONE2;
		case F_BUZZER:
		case F_DUB:
		case F_CHAOS:
		case F_BLIPPOO:
		case F_SPELL:
		case F_MOUTH:
		case F_CMOS: return VW_CUTOFF;
		default: return VW_NONE;
	}
}

/// The note of the machine at one sample, as the surface decides it (the
/// keys, the sequencer, the roll, a cable, a Chords next door).
struct Play {
	bool gate = false;
	float pitch = -2.f;    // volts, 0 V = C4
	bool trigger = false;  // a new note starts at this sample
	bool slide = false;    // ...into which the last one slides (no new attack)
	float accent = 0.f;    // 0..1: velocity and accent, before Vel>Acc
	bool accented = false; // a step or a key that is an accent
};

struct In {
	float sidechain = 0.f;         // SC IN, volts (audio or an envelope)
	float sidechainInternal = 0.f; // 0..1: for FORET's kick, later (nothing feeds it yet)
	float bpm = 120.f;             // for the echo time and the LFO on the tempo
	float pressure = 0.f;          // 0..1, of the pad that plays
	double beat = -1.0;            // where Core's clock is, in quarter notes since the start (< 0: stopped)
	bool subOut = false;           // the SUB jack is cabled: the low band leaves the mix
	bool bodyOut = false;          // the BODY jack is cabled: the high band leaves the mix and the echo send
	// (2026-11-12) OUTPUT SAFE (SOURCE 2/2, encoder 8): the insert PRE takes the
	// body only and the SUB is added back after it, mono, as late as the
	// insert's own delay. false (a patch of before): the whole mix, as before.
	bool subMono = false;
	// (lot 0812I kickbasse) SUB at 0 as before the lot 0812B: the body through
	// the crossover's 60 Hz high-pass (ACID alone whole). A patch saved before
	// it ("subWhole" absent), to the bit; false: the body whole (lot 0812B).
	bool subZeroOld = false;
	// (2026-11-13, ultime) Core's root (0 = C .. 11; < 0 unknown): SUB KEY ROOT.
	int rootSemi = -1;
	// (v2-spore) The gestures of the top row held (bit g = SporeGesture g, Cry.hpp).
	uint8_t gestures = 0;
	// (lot0312) THEREMIN's volume hand: the pads' pressure as the surface doses
	// it (0..1). 1 = nothing presses, and every family but THEREMIN ignores it.
	float hand = 1.f;
};

/// (2026-11-13) SUB KEY ROOT: the pitch of Core's root `root` (0..11) nearest
/// the note `note` (volts, 0 V = C4), within half an octave.
inline float rootNear(float note, int root) {
	float semis = note * 12.f;
	float k = std::round((semis - static_cast<float>(root)) / 12.f);
	return (static_cast<float>(root) + 12.f * k) / 12.f;
}

struct Out {
	float left = 0.f, right = 0.f;  // the two sides
	float sub = 0.f, body = 0.f;    // each band alone (after the side chain)
	float send = 0.f;               // what goes to an external echo
	float subLevel = 0.f, bodyLevel = 0.f;  // short-term RMS of each band, volts
	float duck = 1.f;               // the gain the side chain leaves
	// (2026-11-12) In::subMono: the SUB's share of left and right (the same on
	// both), after the volume; the insert POST and the sends leave it out.
	// 0 otherwise.
	float subMix = 0.f;
};

/// (2026-11-12) The SUB waiting as long as an insert delays what it treats
/// (core::Insert::dryLag, the look-ahead of COMP and LIMIT): the bands meet
/// again in phase. Fed every sample while OUTPUT is SAFE.
struct SubAlign {
	static constexpr int kMax = 512;  // core::Insert::kDryMax
	float ring[kMax] = {};
	int pos = 0;
	float push(float x, int lag) {
		ring[pos] = x;
		int rd = (pos - (lag < 0 ? 0 : (lag >= kMax ? kMax - 1 : lag))) & (kMax - 1);
		pos = (pos + 1) & (kMax - 1);
		return ring[rd];
	}
	void reset() {
		for (float& v : ring)
			v = 0.f;
		pos = 0;
	}
};

/// (2026-11-12) SPORE's output guard (OUTPUT SAFE): untouched, sample for
/// sample, while both sides stay under kThreshold; over it, the gain drops at
/// once to keep the peak there, holds a little and comes back over 150 ms (no
/// look-ahead: no delay). The two sides together (the image stays). Nothing
/// a bass at its default levels reaches (5 to 6 V of peak): Level and Volume
/// at the top with a loud resonance.
struct OutGuard {
	static constexpr float kThreshold = 10.f;  // volts ((2026-11-17) 8.5 before: SPORE +6 dB)
	// (2026-11-18, fix2) OUTPUT SAFE: 10 V let the crests between the samples
	// out up to +1.2 dBTP (74 patches of 74 over 0 dBTP): 8.5 V there. RAW
	// keeps 10 V (as before: a patch of before plays to the sample as it did).
	static constexpr float kSafeThreshold = 8.5f;
	float limit = kThreshold;
	float gain = 1.f, cRel = 0.f, sr = 0.f;
	float away = 0.f;  // 1 - gain, kept on its own: near 1 a float gain cannot take the small steps
	int hold = 0;
	float l1 = 0.f, l2 = 0.f, r1 = 0.f, r2 = 0.f;  // (v10) the last two samples in (SAFE)
	void setSampleRate(float rate) {
		sr = rate > 1000.f ? rate : 48000.f;
		cRel = 1.f - std::exp(-1.f / (0.15f * sr));
		gain = 1.f;
		away = 0.f;
		hold = 0;
	}
	void process(float& l, float& r) {
		if (sr <= 0.f)
			setSampleRate(48000.f);
		float a = std::max(std::fabs(l), std::fabs(r));
		// (v10) SAFE: the crest between the last sample and this one counts too
		// (a parabola through the last three, half way): with the samples held
		// at 8.5 V the crests between them still reached 10.63 V (+0.5 dBTP,
		// Makeup at +24 dB, v8). RAW (10 V): (pass 2) only while the guard works
		// already (a sample over 10 V, its gain not back yet). The parabola reads up to
		// 3.7 % over the true crest of a saw or a square: on a sound whose samples all
		// stay under 10 V it would change it; those play to the sample, as before.
		{
			float ml = -0.125f * l2 + 0.75f * l1 + 0.375f * l, mr = -0.125f * r2 + 0.75f * r1 + 0.375f * r;
			l2 = l1;
			l1 = l;
			r2 = r1;
			r1 = r;
			if ((limit < kThreshold || gain < 1.f || a > limit) && std::isfinite(ml) && std::isfinite(mr))
				a = std::max(a, std::max(std::fabs(ml), std::fabs(mr)));
		}
		float want = a > limit ? limit / a : 1.f;
		if (want < gain) {
			gain = want;
			away = 1.f - want;
			hold = static_cast<int>(0.01f * sr);
		}
		else if (hold > 0)
			hold--;
		else if (gain < 1.f) {
			// The way left to 1 shrinks on its own (1 - gain recomputed from a
			// float gain near 1 would stall just under it).
			away *= 1.f - cRel;
			if (away < 1e-5f)
				away = 0.f;
			gain = 1.f - away;
			if (a * gain > limit) {
				gain = limit / a;
				away = 1.f - gain;
			}
		}
		if (gain < 1.f) {
			l *= gain;
			r *= gain;
		}
	}
};

/// The SUB band's oscillator.
struct Sub {
	double phase = 0.0;
	float pitch = -2.f;
	bool primed = false;
	float offset = 0.f, last = 0.f;
	float level = 0.f;  // the envelope, 0..1 (CV OUT: AMP ENV)
	modeld::Contour env;
	tb303::LagCoef glideCoef, offsetCoef;  // 1 - exp(-dt / tau), worked out when tau changes
	// (2026-11-13, ultime) SUB+ (Son.hpp SubXSlot): the SUB's own envelope, the
	// pitch drop, the 808's octave; untouched while no SUB+ is set.
	modeld::Contour envOwn;
	float pitchEnv = 0.f, h2 = 0.f;
	tb303::LagCoef pitchCoef, h2Coef;
	Sub() {
		env.peak = modeld::kLoudnessContourPeak;
		envOwn.peak = modeld::kLoudnessContourPeak;
	}
	void setSampleRate(float sr) {
		env.setSampleRate(sr);
		envOwn.setSampleRate(sr);
	}
	void reset() {
		phase = 0.0;
		primed = false;
		offset = last = 0.f;
		env.reset();
		envOwn.reset();
		pitchEnv = h2 = 0.f;
	}
	/// (2026-11-13) The SHAPE of SUB+ other than SINE/TRI: a few harmonics
	/// each (soft), no DC, about the sine's peak.
	static float shapeWave(int shape, double ph, float h2) {
		const double w = 2.0 * 3.14159265358979 * ph;
		switch (shape) {
			case SH_SQUARE: return static_cast<float>(std::tanh(2.5 * std::sin(w)) / std::tanh(2.5));
			case SH_SAW: {
				double y = 0.0;
				for (int n = 1; n <= 5; n++)
					y += std::sin(n * w) / n;
				return static_cast<float>(0.56 * y);
			}
			case SH_PULSE: {
				// 25 %: its first six harmonics, centred.
				double y = 0.0;
				for (int n = 1; n <= 6; n++)
					y += 2.0 / (n * 3.14159265358979) * std::sin(n * 3.14159265358979 * 0.25) * std::cos(n * w - n * 3.14159265358979 * 0.25);
				return static_cast<float>(1.25 * y);
			}
			case SH_808: return static_cast<float>(0.8 * (std::sin(w) + 0.5 * h2 * std::sin(2.0 * w)));
			case SH_FOLD: return static_cast<float>(std::sin(2.2 * std::sin(w)));
			default: return static_cast<float>(std::sin(w));
		}
	}
	static float wave(double ph, float shape) {
		float s = static_cast<float>(std::sin(2.0 * 3.14159265358979 * ph));
		// The triangle in phase with the sine: zero at 0, top at a quarter.
		float t = ph < 0.25 ? static_cast<float>(4.0 * ph) : (ph < 0.75 ? static_cast<float>(2.0 - 4.0 * ph) : static_cast<float>(4.0 * ph - 4.0));
		return s + (t - s) * clampf(shape, 0.f, 1.f);
	}
	/// One sample, volts at full level. `target` the note's pitch, `glide`
	/// seconds (0 = none), `octave` 0 or -1.
	/// (2026-11-13) `x`: the SUB+ of the sound (Son::sub, SX_COUNT values);
	/// nullptr when at its defaults: the lines of before only.
	float process(float target, const Play& p, float shape, float glide, int octave, const float* adsr, float dt, const float* x = nullptr) {
		if (x)
			return processPlus(target, p, shape, glide, octave, adsr, dt, x);
		bool attack = p.trigger && p.gate && !p.slide;
		// A slid note glides (when SubGlide asks for it); any other one is
		// at its pitch at once.
		if (!primed || !p.slide || glide <= 0.f)
			pitch = target;
		else
			pitch += (target - pitch) * glideCoef.get(glide / 3.f, dt);
		primed = true;
		if (attack) {
			// Every new note starts the sine at zero: what was sounding is kept as
			// an offset that dies in a millisecond and a half.
			offset = last;
			phase = 0.0;
		}
		offset -= offset * offsetCoef.get(0.0015f, dt);
		float hz = kC4 * std::exp2(clampf(pitch + static_cast<float>(octave), -7.f, 4.f));
		phase += static_cast<double>(hz * dt);
		if (phase >= 1.0)
			phase -= std::floor(phase);
		float a = env.process(p.gate, attack, adsr[0], p.gate ? adsr[1] : adsr[3], adsr[2], true) / modeld::kLoudnessContourPeak;
		level = a;
		float y = 5.f * wave(phase, shape) * a;
		last = y + offset;
		return last;
	}
	/// (2026-11-13) The same with SUB+ (SHAPE, SUB -2, DRIVE, PITCH and P.TIME,
	/// CLICK, its own envelope).
	float processPlus(float target, const Play& p, float shape, float glide, int octave, const float* adsr, float dt, const float* x) {
		bool attack = p.trigger && p.gate && !p.slide;
		if (!primed || !p.slide || glide <= 0.f)
			pitch = target;
		else
			pitch += (target - pitch) * glideCoef.get(glide / 3.f, dt);
		primed = true;
		if (x[SX_DROP] >= 0.5f)
			octave -= 1;
		if (attack) {
			offset = last;
			phase = 0.25 * static_cast<double>(clampf(x[SX_CLICK], 0.f, 1.f));  // CLICK: up to 90 degrees
			pitchEnv = clampf(x[SX_PITCH], 0.f, 24.f);
			h2 = 1.f;
		}
		offset -= offset * offsetCoef.get(0.0015f, dt);
		float hz = kC4 * std::exp2(clampf(pitch + static_cast<float>(octave) + pitchEnv / 12.f, -7.f, 4.f));
		pitchEnv -= pitchEnv * pitchCoef.get(subPitchSeconds(x[SX_PTIME]), dt);
		h2 -= h2 * h2Coef.get(0.06f, dt);
		phase += static_cast<double>(hz * dt);
		if (phase >= 1.0)
			phase -= std::floor(phase);
		float a = env.process(p.gate, attack, adsr[0], p.gate ? adsr[1] : adsr[3], adsr[2], true) / modeld::kLoudnessContourPeak;
		if (x[SX_DEC] > 0.f)  // its own envelope: it decays whatever the gate
			a = envOwn.process(p.gate, attack, 0.3f * clampf(x[SX_ATK], 0.f, 1.f), 0.05f + 0.85f * clampf(x[SX_DEC], 0.f, 1.f), 0.f, true)
			    / modeld::kLoudnessContourPeak;
		level = a;
		int sh = clampi(static_cast<int>(std::lround(x[SX_SHAPE])), 0, SH_COUNT - 1);
		float w = sh == SH_SINE ? wave(phase, shape) : shapeWave(sh, phase, h2);
		float d = clampf(x[SX_DRIVE], 0.f, 1.f);
		if (d > 0.f) {
			// Soft, its peak kept: harmonics a small speaker hears.
			float k = 1.f + 6.f * d;
			w = std::tanh(k * w) / std::tanh(k);
		}
		float y = 5.f * w * a;
		last = y + offset;
		return last;
	}
};

/// The LFO of a sound: -1..1.
struct Lfo {
	double phase = 0.0;
	double beatWas = -1.0;
	float held = 0.f, out = 0.f;
	uint32_t random = 0x2F6E2B1u;
	tb303::LagCoef smoothCoef;
	float rateWas = -1.f, hzFree = 1.f;  // lfoHz() when Rate moved
	bool fastWas = false;                // (lot 0812D modfm) FAST when it was worked out
	tb303::LagCoef fastCoef;
	bool wanted = false;  // (2026-11-05) a route of MOD uses it: it runs at depth 0 too
	// (2026-11-12) LFO+: seconds since the last note (the fade), ONE's course.
	float since = 0.f;
	double travelled = 0.0;
	bool running = true;
	void reset() {
		phase = 0.0;
		beatWas = -1.0;
		held = out = 0.f;
		since = 0.f;
		travelled = 0.0;
		running = true;
	}
	/// (2026-11-12) FORET's fade (foret::Lfo::fade): below 0 the LFO comes in
	/// over up to 4 s after a note, above 0 it goes out; 0 = always in.
	float fadeGain(float f) const {
		if (std::fabs(f) < 1e-3f)
			return 1.f;
		float x = since / (std::fabs(f) * 4.f);
		return f < 0.f ? (x < 1.f ? x : 1.f) : (x < 1.f ? 1.f - x : 0.f);
	}
	float nextRandom() {
		random ^= random << 13;
		random ^= random >> 17;
		random ^= random << 5;
		return static_cast<float>(static_cast<int32_t>(random)) * (1.f / 2147483648.f);
	}
	static float shape(int wave, double p, float held) {
		switch (wave) {
			case LW_TRI: return p < 0.25 ? static_cast<float>(4.0 * p) : (p < 0.75 ? static_cast<float>(2.0 - 4.0 * p) : static_cast<float>(4.0 * p - 4.0));
			case LW_SAW: return static_cast<float>(1.0 - 2.0 * p);  // falling: the wobble
			case LW_SQUARE: return p < 0.5 ? 1.f : -1.f;
			case LW_SH: return held;
			default: return static_cast<float>(std::sin(2.0 * 3.14159265358979 * p));
		}
	}
	/// One sample. `p`: every control; `snd` the sound (0 A, 1 B); `attack` a
	/// new note starts here.
	/// (2026-11-12) `x`: the LFO+ of this sound (Son::lfo[snd]); all at 0 = as before.
	/// (lot 0812D modfm, G4) `fast`: LFO+ FAST, the free rate x20 (1 .. 400 Hz),
	/// a division a quarter as long (1 bar .. 1/64), the steps of the square
	/// and of the random 50 us long instead of 1 ms (their edges kept at the
	/// audio rate; nothing above a few kHz to fold). Off: as before, to the bit.
	float process(const float* p, int snd, bool attack, const In& in, float dt, const float* x = nullptr, bool fast = false) {
		static const float kNone[LP_COUNT] = {};
		if (!x)
			x = kNone;
		since = attack ? 0.f : since + dt;
		// At depth 0 it is not heard: it stands still and costs nothing.
		bool second = x[LP_DEST2] >= 0.5f && x[LP_DEPTH2] != 0.f;
		if (p[soundId(snd, S_LFODEPTH)] <= 0.f && !wanted && !second) {
			out = 0.f;
			return 0.f;
		}
		int wave = position(p, soundId(snd, S_LFOWAVE));
		bool sync = p[soundId(snd, S_LFOSYNC)] >= 0.5f;
		bool retrig = p[soundId(snd, S_LFORETRIG)] >= 0.5f;
		bool one = retrig && x[LP_ONE] >= 0.5f;
		double start = static_cast<double>(clampf(x[LP_PHASE], 0.f, 1.f));
		float rate = p[soundId(snd, S_LFORATE)];
		bool wrapped = false;
		if (attack && retrig) {
			phase = start;
			wrapped = true;
			travelled = 0.0;
			running = true;
		}
		if (sync && !retrig && in.beat >= 0.0) {
			// On the bar: the phase is where the clock is (PHASE further on).
			double beats = kLfoBeats[lfoDivision(rate)] / (fast ? static_cast<double>(kLfoFastDiv) : 1.0);
			double now = in.beat / beats + start;
			double ph = now - std::floor(now);
			wrapped = wrapped || ph < phase || beatWas < 0.0;
			phase = ph;
			beatWas = in.beat;
		}
		else {
			if (rate != rateWas || fast != fastWas) {
				rateWas = rate;
				fastWas = fast;
				hzFree = lfoHz(rate) * (fast ? kLfoFastHz : 1.f);
			}
			double hz = sync ? (in.bpm > 20.f ? in.bpm : 120.f) / 60.0 / kLfoBeats[lfoDivision(rate)] * (fast ? static_cast<double>(kLfoFastDiv) : 1.0) : hzFree;
			if (running) {
				phase += hz * dt;
				travelled += hz * dt;
			}
			if (one && running && travelled >= 1.0) {
				// ONE: one cycle from the note, then it stays at the end of it.
				running = false;
				phase = start + 0.99999;
				phase -= std::floor(phase);
			}
			else if (phase >= 1.0) {
				phase -= std::floor(phase);
				wrapped = true;
			}
			beatWas = -1.0;
		}
		if (wrapped)
			held = nextRandom();
		float target = shape(wave, phase, held);
		if (x[LP_INVERT] >= 0.5f)
			target = -target;  // INVERT: the wave upside down
		// The steps of the square and of the random a millisecond long: no click.
		out += (target - out) * (fast ? fastCoef.get(0.00005f, dt) : smoothCoef.get(0.001f, dt));
		return x[LP_FADE] != 0.f ? out * fadeGain(x[LP_FADE]) : out;
	}
};

/// What the LFO (value `lfo`) and the pressure do to a sound.
/// (2026-11-12) One destination of the LFO (LfoDest2 numbering) at a signed
/// depth: the laws of the first destination, a negative depth = upside down.
inline void lfoInto(Mods& m, int dest2, float depth, float lfo) {
	float a = std::fabs(depth), s = depth < 0.f ? -lfo : lfo;
	switch (dest2) {
		case LD2_PITCH: m.pitch += 12.f * a * a * s; break;
		case LD2_TONE: m.tone += 0.5f * a * s; break;
		case LD2_DRIVE: m.drive += 0.5f * a * s; break;
		case LD2_LEVEL: m.level *= 1.f - a * (0.5f - 0.5f * s); break;
		case LD2_RESO: m.reso += 0.4f * a * s; break;
		case LD2_SUB: m.sub *= 1.f - a * (0.5f - 0.5f * s); break;
		case LD2_MORPH: m.morph += 0.5f * a * s; break;
		case LD2_CUTOFF: m.cutoff += 0.4f * a * s; break;
		case LD2_FOLD: m.fold += 0.5f * a * s; break;  // (corr rythme, C13)
		default: break;
	}
}
inline Mods soundMods(const float* p, int snd, float lfo, PressTarget press, float pressure, const float* x = nullptr) {
	Mods m;
	float depth = clampf(p[soundId(snd, S_LFODEPTH)], 0.f, 1.f);
	if (depth > 0.f) {
		switch (position(p, soundId(snd, S_LFODEST))) {
			case LD_PITCH: m.pitch = 12.f * depth * depth * lfo; break;  // up to an octave each way
			case LD_TONE: m.tone = 0.5f * depth * lfo; break;
			case LD_DRIVE: m.drive = 0.5f * depth * lfo; break;
			case LD_LEVEL: m.level = 1.f - depth * (0.5f - 0.5f * lfo); break;
			default: m.cutoff = 0.4f * depth * lfo; break;
		}
	}
	// (2026-11-12) LFO+: the second destination.
	if (x && x[LP_DEST2] >= 0.5f && x[LP_DEPTH2] != 0.f)
		lfoInto(m, static_cast<int>(std::lround(x[LP_DEST2])), clampf(x[LP_DEPTH2], -1.f, 1.f), lfo);
	// The pressure, dosed by the PRESS of this sound.
	float pa = pressure * 0.5f * (1.f + p[soundId(snd, S_PRESS)]);
	if (press == PRESS_CUTOFF)
		m.cutoff += 0.45f * pa;
	else if (press == PRESS_DRIVE)
		m.drive += 0.6f * pa;
	else if (press == PRESS_RESO)
		m.reso += 0.4f * pa;
	return m;
}

/// A Linkwitz-Riley crossover of the eighth order.
struct Crossover {
	r1000::Svf low[4], high[4];
	static constexpr float kK1 = 1.847759f, kK2 = 0.765367f;  // the two sections of a fourth-order Butterworth
	void reset() {
		for (int i = 0; i < 4; i++) {
			low[i].clear();
			high[i].clear();
		}
	}
	float g(float hz, float sr) const { return std::tan(3.14159265f * clampf(hz, 10.f, 0.45f * sr) / sr); }
	float lowpass(float x, float gc) {
		for (int i = 0; i < 4; i++) {
			low[i].step(x, gc, i % 2 ? kK2 : kK1);
			x = low[i].low;
		}
		return x;
	}
	float highpass(float x, float gc) {
		for (int i = 0; i < 4; i++) {
			high[i].step(x, gc, i % 2 ? kK2 : kK1);
			x = high[i].high;
		}
		return x;
	}
};

/// (lot1512 ondebasse) ETAGES' second crossover: BASSE (body A) through an LR4
/// low-pass, MID (body B) through its high-pass, at B's X-Over (stageHz); the SUB through
/// the all-pass that pair sums to (an SVF's, Q 0.707), so that the three bands of
/// one signal sum flat with the first crossover (an LR8, Crossover above).
struct StageSplit {
	r1000::Svf lo[2], hi[2], ap;
	static constexpr float kK = 1.4142136f;  // Butterworth's second order (k = 1/Q)
	float g = 0.f, hzAt = -1.f, srAt = -1.f;
	void reset() {
		for (int i = 0; i < 2; i++) {
			lo[i].clear();
			hi[i].clear();
		}
		ap.clear();
	}
	void set(float hz, float sr) {
		if (hz == hzAt && sr == srAt)
			return;
		hzAt = hz;
		srAt = sr;
		g = std::tan(3.14159265f * clampf(hz, 10.f, 0.45f * sr) / sr);
	}
	/// A's low band and B's high band, summed (each by its gain: ETAGES' mute / solo; 1 = the same floats).
	float split(float a, float b, float ga = 1.f, float gb = 1.f) {
		for (int i = 0; i < 2; i++) {
			lo[i].step(a, g, kK);
			a = lo[i].low;
			hi[i].step(b, g, kK);
			b = hi[i].high;
		}
		return a * ga + b * gb;
	}
	/// The SUB in phase with them.
	float align(float x) {
		ap.step(x, g, kK);
		return x - 2.f * kK * ap.band;
	}
};


/// (2026-11-05, son) SPORE's echo: the JP-8000's panning delay
/// (jp8000::Delay, DELAY_PAN_LR: the first echo on the left at the time, the
/// next on the right at twice it, the feedback squared through the line, the
/// time gliding over 50 ms), the same lines of code on a line long enough for
/// every division of the tempo: the replica's line holds 1.3 s, so SPORE
/// clamped its time at 0.6 s (a 1/4. at 120 bpm, a 1/2 and a 1/2. all came out
/// at 0.6 s). Up to 3 s a tap now; at 0.6 s and under, sample for sample the
/// echo of before.
struct LongEcho {
	static constexpr float kMaxSeconds = 3.f;
	std::vector<float> line;
	int size = 0, write = 0;
	float sampleRate = 48000.f;
	float length = -1.f;
	void setSampleRate(float rate) {
		sampleRate = rate;
		size = static_cast<int>(2.f * kMaxSeconds * rate) + 16;
		line.assign(static_cast<size_t>(size), 0.f);
		write = 0;
		length = -1.f;
	}
	void reset() {
		std::fill(line.begin(), line.end(), 0.f);
		length = -1.f;
	}
	float tap(float delay) const {
		float r = static_cast<float>(write) - delay;
		while (r < 0.f)
			r += static_cast<float>(size);
		int i = static_cast<int>(r);
		if (i >= size) {  // (v10) write - delay + size can round to size exactly in float: one past the end
			i -= size;
			r -= static_cast<float>(size);
		}
		float t = r - i;
		int j = i + 1 >= size ? 0 : i + 1;
		return line[static_cast<size_t>(i)] + t * (line[static_cast<size_t>(j)] - line[static_cast<size_t>(i)]);
	}
	/// `seconds` the time of the first echo, `feedback` 0..1 (0.9 at the top).
	void process(float x, float seconds, float feedback, float& left, float& right) {
		if (size == 0)
			return;
		float target = std::max(0.001f, std::min(seconds, kMaxSeconds)) * sampleRate;
		if (length < 0.f)
			length = target;
		length += (target - length) * (1.f - std::exp(-1.f / (0.05f * sampleRate)));
		float fb = 0.9f * clampf(feedback, 0.f, 1.f);
		float first = tap(length);
		float second = tap(2.f * length);
		line[static_cast<size_t>(write)] = x + fb * fb * second;
		left += first;
		right += fb * second;
		if (++write >= size)
			write = 0;
	}
};

/// The glue and the duck (2026-11-05, sound batch): core/Dyn.hpp's GLUE and
/// DUCK, the knobs GLUE, SC Depth and SC Rel their macros, their detail in
/// spore::Son (Son.hpp, FX 4/4 DYN). At the settings of before they sound
/// as SPORE's own glue and duck did (tests/test_son_racine.cpp).
struct Engine {
	float sr = 48000.f, dt = 1.f / 48000.f;
	core::SepFade subFade, bodyFade;  // (v1 coherence) SUB / BODY cabled: the band leaves the mix over 4 ms
	Body body[2];
	const core::ModIn* ondeMod = nullptr;
	// (lot1512 ondebasse) VOICES POLY, as RACINE's (racine/Engine.hpp): three more
	// voices of the first body, the keys held besides the one it plays.
	static constexpr int kPolyExtra = 3;
	std::unique_ptr<Body[]> poly = std::make_unique<Body[]>(2 * kPolyExtra);  // [body][voice]
	Play polyPlay[kPolyExtra];
	bool polyOn = false;
	static constexpr float kPolyGain = 0.7079f;  // -3 dB
	float polyGain = 1.f;
	bool polyRan[2 * kPolyExtra] = {};
	int polyQuiet[2 * kPolyExtra] = {};
	float polyGlided[2 * kPolyExtra] = {}, polyAccent[2 * kPolyExtra] = {};
	float polySnap[2 * kPolyExtra] = {}, polyPitch[2 * kPolyExtra] = {};
	core::AudioFm polyFm[2 * kPolyExtra];
	int polyActive() const {
		int n = 0;
		for (int k = 0; k < kPolyExtra; k++)
			n += polyRan[k] || polyRan[kPolyExtra + k];
		return n;
	}  // (lot1512 ondebasse) the surface's ModIn, for ONDE's links (nullptr: none)
	core::AudioFm fm[2];  // (fm_wt) the FM of each body by another machine
	// (lot 0812D modfm) P.ENV of each body: where its fall is (1 at a new note), its coefficient.
	float penvNow[2] = {0.f, 0.f}, penvTimeAt[2] = {-1.f, -1.f}, penvCoef[2] = {0.f, 0.f};
	const neurotable::Shelf* shelf = nullptr;  // (fm_wt) the player's wavetables (the surface's)
	bool readsTable(const neurotable::Table* t) const { return body[0].readsTable(t) || body[1].readsTable(t); }
	/// (lot2012 atelier4) ATELIER's tables (USER 1-8, DRAWN) for ONDE's bodies: the surface's
	/// (onde::SentShelf, apart from NEURO's `shelf`); nullptr = none, as before.
	const onde::SentShelf* ondeSent = nullptr;
	/// True while an ONDE body reads `t` (the shelf keeps it alive).
	bool ondeReads(const neurotable::Table* t) const {
		for (int b = 0; b < 2; b++)
			if (body[b].ondeOsc.e->reads(t))
				return true;
		for (int k = 0; k < 2 * kPolyExtra; k++)
			if (poly[k].ondeOsc.e->reads(t))
				return true;
		return false;
	}
	float natMixed[kNatMax] = {};  // (r2) the NATIVE offsets in between A and B (one body)
	Lfo lfo[2];
	Sub sub;
	Sub subB;              // DUO: the SUB of B's line
	bool subBRan = false;
	float snapEnvB = 0.f;  // DUO: the SNAP of B's line
	Crossover xover;
	StageSplit stageSplit;  // (lot1512 ondebasse) ETAGES
	bool stagesWas = false;
	/// (lot1512 ondebasse) ETAGES' mute and solo (the surface's), bits 0 SUB, 1 BASSE, 2 MID;
	/// a solo wins over the mutes. Each stage's gain glides over 10 ms (no click).
	uint8_t stageMute = 0, stageSolo = 0;
	float stageG[3] = {1.f, 1.f, 1.f};
	static float stageWant(int k, uint8_t mute, uint8_t solo) {
		return solo ? ((solo >> k) & 1 ? 1.f : 0.f) : ((mute >> k) & 1 ? 0.f : 1.f);
	}
	float xoverAt = -1.f, xoverSr = 0.f, xoverG = 0.f;  // (fusion 6) its coefficient, kept
	GlueSpore glue;
	DuckSpore duck;
	// (2026-11-05) The detail of the glue and the duck (the surface's; none:
	// the knobs' macros, as before).
	const Son* son = nullptr;
	float glueKnobFor = -1.f;
	core::dyn::DuckSet duckSet;
	float duckRelFor = -1.f;
	const Son* duckSonFor = nullptr;
	Son duckSonSeen;
	core::dyn::GlueSet glueSet;
	LongEcho echo;  // (2026-11-05, son) the JP-8000's delay, on a longer line
	Cry cry;        // (v2-spore) the cry, the dirt, the space (Cry.hpp)
	CrySet cryShown;  // (v2-spore) the cry's controls as they played last (the display, the tests)
	float cryPitchShown = 0.f;
	float sendLp = 0.f, sendCoef = 0.f;
	float scEnv = 0.f;
	float morph = 0.f;       // smoothed
	bool primed = false;
	bool ran[2] = {false, false};
	float glided[2] = {-2.f, -2.f};
	float snapEnv = 0.f;
	float rmsSub = 0.f, rmsBody = 0.f;
	// Taps for the CV OUT (core/ModIn.hpp), nothing heard: the LFO as the
	// morph mixes A's and B's (-1..1), the filter envelope of the sound in
	// between (0..1, its own contour: the whole voices keep theirs inside).
	float lfoShown = 0.f, fenvShown = 0.f;
	float lfoRaw[2] = {};  // (2026-11-05) the LFO of A and of B, before their depth
	modeld::Contour cvFenv;
	float mixed[kSoundParams];  // the sound in between, when the two families are the same
	bool sameFamily = true;
	// The insert of the machine (core/Insert.hpp, the surface's), PRE: on the
	// mix after the glue, before the echo; the echo takes what it changed.
	core::Insert* insert = nullptr;

	Engine() {
		cvFenv.peak = modeld::kFilterContourPeak;
		setSampleRate(48000.f);
	}

	/// Allocates (the echo's line): call it from the constructor of the module
	/// and from onSampleRateChange, not from the audio loop.
	void setSampleRate(float rate) {
		sr = rate;
		dt = 1.f / rate;
		body[0].setSampleRate(rate);
		for (int k = 0; k < 2 * kPolyExtra; k++)  // (lot1512 ondebasse)
			poly[k].setSampleRate(rate);
		body[1].setSampleRate(rate);
		sub.setSampleRate(rate);
		subB.setSampleRate(rate);
		cvFenv.setSampleRate(rate);
		echo.setSampleRate(rate);
		cry.setSampleRate(rate);
		glue.setSampleRate(rate);
		duck.setSampleRate(rate);
		sendCoef = 1.f - std::exp(-2.f * 3.14159265f * 2500.f / rate);
		reset();
	}
	void reset() {
		for (int k = 0; k < 2 * kPolyExtra; k++) {  // (lot1512 ondebasse)
			poly[k].reset();
			polyRan[k] = false;
		}
		body[0].reset();
		body[1].reset();
		fm[0].reset();
		penvNow[0] = penvNow[1] = 0.f;  // (lot 0812D modfm)
		fm[1].reset();
		lfo[0].reset();
		lfo[1].reset();
		sub.reset();
		subB.reset();
		subBRan = false;
		snapEnvB = 0.f;
		cvFenv.reset();
		xover.reset();
		echo.reset();
		cry.reset();
		sendLp = scEnv = 0.f;
		duck.reset();
		ran[0] = ran[1] = false;
		vel[0] = vel[1] = subVel[0] = subVel[1] = core::velvol::Follower();  // (lot 24)
		primed = false;
		snapEnv = 0.f;
		levelPrimed = dualWas = stackWas = stagesWas = false;
		stageSplit.reset();  // (lot1512 ondebasse)
		rumbleCut.reset();  // (lot 0812B basse)
		subAlignPre.reset();
		morphLfo = 0.f;
	}

	/// The pitch of a body: the note, the octave and the tune of its sound.
	static float soundPitch(const float* s, float note) {
		return note + static_cast<float>(position(s, S_OCTAVE) - 2) + std::lround(clampf(s[S_TUNE], -12.f, 12.f)) / 12.f;
	}
	/// A sound between A and B. Switches and numbers jump at the middle.
	static void between(const float* a, const float* b, float m, float* out) {
		for (int i = 0; i < kSoundParams; i++) {
			if (stepped(i))
				out[i] = m < 0.5f ? a[i] : b[i];
			else
				out[i] = a[i] + (b[i] - a[i]) * m;
		}
	}

	/// One sample. `knob`: the 93 controls as they play (the panel, the
	/// automation, the locks of the step). `playB`: DUO, the notes of B's own
	/// line (nullptr: one line, the morph blends A and B).
	Out process(const float* knob, const Play& play, const In& in, const Play* playB = nullptr) {
		const bool dual = playB != nullptr;
		const float* A = knob;
		const float* B = knob + kSoundParams;
		PressTarget press = static_cast<PressTarget>(position(knob, M_PRESSTO));
		float pressure = clampf(in.pressure, 0.f, 1.f);

		// The morph, smoothed so that a step of the strip or of an encoder
		// does not click (5 ms).
		// (2026-11-12) LFO+ onto A<>B: the last sample's (0 when none aims at it).
		float target = clampf(knob[M_MORPH] + (press == PRESS_MORPH ? pressure * (1.f - knob[M_MORPH]) : 0.f) + morphLfo, 0.f, 1.f);
		if (!primed) {
			morph = target;
			primed = true;
		}
		morph += (target - morph) * morphCoef.get(0.005f, dt);
		if (std::fabs(target - morph) < 1e-5f)
			morph = target;
		float m = morph;

		int famA = position(A, S_FAMILY), famB = position(B, S_FAMILY);
		sameFamily = famA == famB;
		between(A, B, m, mixed);

		// The two LFOs and the pressure: what each sound gets.
		bool attack = play.trigger && play.gate && !play.slide;
		bool attackB = dual ? playB->trigger && playB->gate && !playB->slide : attack;
		// (2026-11-12) The LFO+ of each sound (Son, MOD 4/4; none: as before).
		const float* plusA = son ? son->lfo[0] : nullptr;
		const float* plusB = son ? son->lfo[1] : nullptr;
		float lfoA = lfo[0].process(knob, 0, attack, in, dt, plusA, son && son->lfoFast(0));
		float lfoB = lfo[1].process(knob, 1, attackB, in, dt, plusB, son && son->lfoFast(1));
		Mods modsA = soundMods(knob, 0, lfoA, press, pressure, plusA);
		Mods modsB = soundMods(knob, 1, lfoB, press, pressure, plusB);
		Mods modsMixed = Mods::between(modsA, modsB, m);
		morphLfo = modsMixed.morph;
		lfoShown = lfoA + (lfoB - lfoA) * m;
		lfoRaw[0] = lfoA;  // (2026-11-05) the routes of MOD
		lfoRaw[1] = lfoB;
		fenvShown = cvFenv.process(play.gate, attack, mixed[S_FATTACK], mixed[S_DECAY], mixed[S_FSUSTAIN], true) / modeld::kFilterContourPeak;

		// (v2-spore) The cry's controls, A and B in between (a switch: the nearer).
		CrySet cs;
		{
			auto dial = [&](int local) {
				float a = knob[soundId(0, local)], b = knob[soundId(1, local)];
				return a + (b - a) * m;
			};
			int near = m < 0.5f ? 0 : 1;
			cs.cry = position(knob, soundId(near, S_CRY));
			cs.scream = clampf(dial(S_SCREAM), 0.f, 1.f);
			cs.feedback = clampf(dial(S_FEEDBACK), 0.f, 1.f);
			cs.metal = clampf(dial(S_METAL), 0.f, 1.f);
			cs.dive = clampf(dial(S_DIVE), 0.f, 1.f);
			cs.dirt = clampf(dial(S_DIRT), 0.f, 1.f);
			cs.dirtType = position(knob, soundId(near, S_DIRTTYPE));
			cs.rate = position(knob, M_CRYRATE);
			cs.crush = clampf(knob[M_CRUSH], 0.f, 1.f);
			cs.space = clampf(knob[M_SPACE], 0.f, 1.f);
			cs.pressure = pressure;
			cs.gestures = in.gestures;
			cs.bpm = in.bpm;
			cs.beat = in.beat;
		}
		cry.gestures(in.gestures);
		const float cryPitch = cry.pitchOffset(cs, attack);
		cryShown = cs;
		cryPitchShown = cryPitch;

		// SNAP: a few semitones above the note at the attack, back in 4 ms.
		if (play.trigger && play.gate && !play.slide)
			snapEnv = 1.f;
		else
			snapEnv -= snapEnv * snapCoef.get(0.004f, dt);
		if (dual) {
			if (attackB)
				snapEnvB = 1.f;
			else
				snapEnvB -= snapEnvB * snapCoef.get(0.004f, dt);
		}

		// The bodies.
		float y = 0.f;
		float yb[2] = {0.f, 0.f};  // (lot1512 ondebasse) each body's, summed below (ETAGES: in bands)
		// (2026-11-13, ultime) STACK (Son::layer): one line, the two bodies at once,
		// each its own sound and level, A<>B their balance (DUO's law).
		const Son& sx = son ? *son : sonDefault();
		const bool stack = !dual && sx.layer >= 0.5f;
		// (lot1512 ondebasse) ETAGES: STACK's two bodies, in bands; with DUO (DISSOCIABLE) the
		// MID (B) plays B's line, the SUB and the BASSE A's.
		const bool stages = sx.layer >= 1.5f;
		if (stages)
			for (int k = 0; k < 3; k++) {
				const float want = stageWant(k, stageMute, stageSolo);
				if (!stagesWas)
					stageG[k] = want;
				stageG[k] += (want - stageG[k]) * std::min(1.f, 100.f * dt);
				if (std::fabs(want - stageG[k]) < 1e-5f)
					stageG[k] = want;
			}
		// One line: the same family = one body in between. DUO: each body its own.
		bool oneBody = sameFamily && !dual && !stack;
		const float* sounds[2] = {oneBody ? mixed : A, B};
		const Mods* modsOf[2] = {oneBody ? &modsMixed : &modsA, &modsB};
		// (r2) The NATIVE offsets of each body: its sound's, or in between A and B
		// when one body plays the two (all 0: nothing moves, the sound of before).
		if (oneBody) {
			for (int k = 0; k < kNatMax; k++)
				natMixed[k] = sx.nat[0][k] + (sx.nat[1][k] - sx.nat[0][k]) * m;
			body[0].natOff = natMixed;
		}
		else
			body[0].natOff = sx.nat[0];
		body[1].natOff = sx.nat[1];
		// (lot 0412 rares2) The matrix of XPANDER: each body its sound's; one body in
		// between A and B takes the nearer's (a matrix does not morph). The pressure.
		body[0].xpmOff = sx.xpm[oneBody && m >= 0.5f ? 1 : 0];
		body[1].xpmOff = sx.xpm[1];
		// (lot1512 ondebasse) The sound of ONDE: each body its sound's, one body in between the nearer's.
		body[0].ondeOff = sx.ond[oneBody && m >= 0.5f ? 1 : 0];
		body[1].ondeOff = sx.ond[1];
		body[0].ondeOsc.mod = body[1].ondeOsc.mod = ondeMod;  // (lot1512 ondebasse) the machine's sources to ONDE's links
		body[0].press = body[1].press = clampf(in.pressure, 0.f, 1.f);
		// (2026-11-23, v1 drives) The TYPE of each body's drive: its sound's; one
		// body in between A and B takes the type of the nearer (a type does not morph).
		body[0].driveType = sx.driveType(oneBody && m >= 0.5f ? 1 : 0);
		body[1].driveType = sx.driveType(1);
		const Play* plays[2] = {&play, dual ? playB : &play};
		const float* snaps[2] = {&snapEnv, dual ? &snapEnvB : &snapEnv};
		// DUO: the balance of the two lines, each sound at its own level.
		float lineLevel[2] = {1.f, 1.f};
		float weight[2];
		// (2026-11-12) Level (of the sound in between, or of each DUO line) and
		// Volume smoothed over 5 ms: a turn, a lock, a scene no longer step on a
		// held note. At rest they are the knobs exactly (a patch sounds the same).
		const float lc = levelCoef.get(0.005f, dt);
		auto smooth = [&](float& now, float target) {
			if (!levelPrimed)
				now = target;
			now += (target - now) * lc;
			if (std::fabs(target - now) < 1e-6f)
				now = target;
			return now;
		};
		if (dual) {
			weight[0] = std::min(1.f, 2.f * (1.f - m));
			weight[1] = std::min(1.f, 2.f * m);
			if (stages)
				weight[0] = weight[1] = 1.f;  // (lot1512 ondebasse) ETAGES DISSOCIABLE: each stage at its own Level
			if (!dualWas) {  // DUO turned on: its lines start at their levels
				levelLine[0] = clampf(A[S_LEVEL], 0.f, 1.f);
				levelLine[1] = clampf(B[S_LEVEL], 0.f, 1.f);
			}
			lineLevel[0] = smooth(levelLine[0], clampf(A[S_LEVEL], 0.f, 1.f));
			lineLevel[1] = smooth(levelLine[1], clampf(B[S_LEVEL], 0.f, 1.f));
		}
		else if (stack) {
			// (r1, S2) An equal-power law (-3 dB each in the middle): the two
			// bodies at full there peaked 4 to 6 dB over one (BIA Kick 15 V). The
			// ends are one body alone, as before. STACK came on 13/11: no patch
			// of before has it.
			weight[0] = std::cos(m * 1.5707963f);
			weight[1] = std::sin(m * 1.5707963f);
			if (stages)
				weight[0] = weight[1] = 1.f;  // (lot1512 ondebasse) ETAGES: each stage at its own Level
			if (!stackWas) {  // STACK turned on: the bodies start at their levels
				levelLine[0] = clampf(A[S_LEVEL], 0.f, 1.f);
				levelLine[1] = clampf(B[S_LEVEL], 0.f, 1.f);
			}
			lineLevel[0] = smooth(levelLine[0], clampf(A[S_LEVEL], 0.f, 1.f));
			lineLevel[1] = smooth(levelLine[1], clampf(B[S_LEVEL], 0.f, 1.f));
		}
		else if (sameFamily) {
			weight[0] = 1.f;
			weight[1] = 0.f;
		}
		else {
			weight[0] = std::cos(m * 1.5707963f);
			weight[1] = std::sin(m * 1.5707963f);
		}
		// (2026-12-02, lot fm_wt) FM: each body its sound's; the one body that
		// plays A to B: the amount and the tone in between, the machine of the
		// nearer (one side OFF: the other's machine, an amount of 0 on that side).
		float fmOf[2][FS_COUNT];
		int fmFrom[2] = {sx.fmFrom(0), sx.fmFrom(1)};
		std::memcpy(fmOf, sx.fm, sizeof(fmOf));
		if (oneBody && (fmFrom[0] != core::FMF_OFF || fmFrom[1] != core::FMF_OFF)) {
			const float amtA = fmFrom[0] ? fmOf[0][FS_AMT] : 0.f, amtB = fmFrom[1] ? fmOf[1][FS_AMT] : 0.f;
			const float toneA = fmFrom[0] ? fmOf[0][FS_TONE] : fmOf[1][FS_TONE], toneB = fmFrom[1] ? fmOf[1][FS_TONE] : fmOf[0][FS_TONE];
			fmOf[0][FS_AMT] = amtA + (amtB - amtA) * m;
			fmOf[0][FS_TONE] = toneA + (toneB - toneA) * m;
			fmFrom[0] = !fmFrom[0] || (fmFrom[1] && m >= 0.5f) ? fmFrom[1] : fmFrom[0];
		}
		// (lot 0812D modfm) RATIO .. P.TIME: each body its sound's; the one body
		// that plays A to B: in between (a switch: the nearer's).
		float fxOf[2][FX_COUNT];
		std::memcpy(fxOf, sx.fmx, sizeof(fxOf));
		if (oneBody)
			for (int k = 0; k < FX_COUNT; k++)
				fxOf[0][k] = kFmxStepped[k] ? sx.fmx[m >= 0.5f ? 1 : 0][k] : sx.fmx[0][k] + (sx.fmx[1][k] - sx.fmx[0][k]) * m;
		// Each key has its own pitch attack and FM history. Only the time coefficient is shared.
		auto pitchAttack = [&](int b, NoteIn& n, float& amount) {
			// (lot 0812D modfm, G5) P.ENV: the body's pitch at a new note (SNAP's
			// way into every family), falling to nothing over P.TIME; a slide
			// does not start it. At 0: nothing runs.
			if (fxOf[b][FX_PENV] == 0.f)
				amount = 0.f;
			else {
				if (n.trigger && !n.slide && n.gate)
					amount = 1.f;
				else if (amount > 1e-6f) {
					if (fxOf[b][FX_PTIME] != penvTimeAt[b]) {
						penvTimeAt[b] = fxOf[b][FX_PTIME];
						penvCoef[b] = std::exp(-dt * 6.9f / penvSeconds(penvTimeAt[b]));
					}
					amount *= penvCoef[b];
				}
				else
					amount = 0.f;
				n.snap += 36.f * clampf(fxOf[b][FX_PENV], -1.f, 1.f) * amount;
			}
		};
		auto audioFm = [&](int b, const float* s, const NoteIn& n, core::AudioFm& mod) {
			const int from = fmFamily(static_cast<int>(std::lround(s[S_FAMILY]))) ? fmFrom[b] : static_cast<int>(core::FMF_OFF);
			if ((from == core::FMF_OFF || fmOf[b][FS_AMT] <= 0.f) && mod.idle())
				return 1.f;
			const float pitch = n.glided + (fxOf[b][FX_RATIO] >= 0.5f ? n.snap / 12.f : 0.f);
			return mod.process(from, fmOf[b][FS_AMT], fmOf[b][FS_TONE], kC4 * std::exp2(clampf(pitch, -6.f, 6.f)), sr,
			                   core::fmRatio(fxOf[b][FX_RATIO]), fxOf[b][FX_NORM] >= 0.5f);
		};
		for (int b = 0; b < 2; b++) {
			bool runs = weight[b] > 1e-4f;
			if (!runs) {
				if (ran[b])
					fm[b].reset();
				if (ran[b])
					body[b].reset();
				ran[b] = false;
				continue;
			}
			const float* s = sounds[b];
			const Play& pl = *plays[b];
			NoteIn n;
			n.pitch = soundPitch(s, pl.pitch) + cryPitch;  // (v2-spore) DIVE, SIREN, OCT+
			float glide = glideSeconds(s[S_GLIDE]);
			// (lot0312) THEREMIN glides through every move of the pitch that is no
			// new attack (the strip's hand: 13 ms at GLIDE 0, the strip's steps smoothed).
			const bool thereminGlides = std::lround(s[S_FAMILY]) == F_THEREMIN && !pl.trigger;
			if (!ran[b] || (pl.trigger && !pl.slide))
				glided[b] = n.pitch;
			else if (pl.slide || thereminGlides)
				glided[b] += (n.pitch - glided[b]) * glideCoef[b].get(glide / 3.f, dt);
			else
				glided[b] = n.pitch;
			n.glided = glided[b];
			n.gate = pl.gate;
			// A body taken up while a note is held starts that note.
			n.trigger = pl.trigger || (!ran[b] && pl.gate);
			n.slide = pl.slide && ran[b];
			// (2026-11-23, clic) The accent the body plays: the target at once on an
			// attack, a body that starts or a rise; a fall (the note ended: the
			// target drops to 0) glides over about 5 ms, so the gain and the cutoff
			// no longer step at the gate's fall (the click 874097e took away by
			// keeping the accent through the whole rest, which made the tails louder).
			float accentTo = clampf(pl.accented ? 1.f : pl.accent * s[S_VELACC] * 1.6f - 0.3f * s[S_VELACC], 0.f, 1.f);
			if (!ran[b] || (pl.trigger && !pl.slide) || accentTo >= accentNow[b])
				accentNow[b] = accentTo;
			else
				accentNow[b] += (accentTo - accentNow[b]) * accentCoef[b].get(0.005f, dt);
			n.accent = accentNow[b];
			n.snap = 24.f * clampf(s[S_SNAP], 0.f, 1.f) * *snaps[b];
			pitchAttack(b, n, penvNow[b]);
			// (lot 0812D modfm, G5) F.FM: octaves per 5 V of the cutoff (303, LADDER, ACID).
			body[b].ffmOct = 3.f * clampf(fxOf[b][FX_FFM], 0.f, 1.f);
			body[b].foldFrom(fxOf[b][FX_FOLD], fxOf[b][FX_FSYM], fxOf[b][FX_FPOST], fxOf[b][FX_FENV], fxOf[b][FX_FVEL]);  // (corr rythme, C13)
			body[b].ownFrom(fxOf[b][FX_OWNE], fxOf[b][FX_OWNF], fxOf[b][FX_OWNK], fxOf[b][FX_FTYPE]);  // (29/12)
			body[b].xmodFrom(fxOf[b][FX_XMODE], fxOf[b][FX_XAMT], fxOf[b][FX_XRATIO]);  // (lot2012 basses)
			const bool starts = !ran[b];  // (lot 24)
			ran[b] = true;
			body[b].userTable = shelf ? shelf->at(sx.tableSrc(oneBody && m >= 0.5f ? 1 : b) - 1) : nullptr;  // (fm_wt) the nearer's
			onde::SentShelf::give(ondeSent, *body[b].ondeOsc.e);  // (lot2012 atelier4)
			body[b].bpm = in.bpm;  // (lot 0312) BYTEBEAT's rhythm on Core's clock
			body[b].beat = in.beat;
			body[b].fmMul = audioFm(b, s, n, fm[b]);
			body[b].hand = in.hand;  // (lot0312) THEREMIN's volume hand
			yb[b] += (b == 1 && dual ? 1.f : polyGain) * weight[b] * lineLevel[b] * struck(body[b], vel[b], s, n, *modsOf[b], fxOf[b][FX_VVOL], pl.accent, starts);  // (lot 24) VEL>VOL
		}
		// (lot1512 ondebasse) VOICES POLY, as RACINE's: the other keys held, on voices of the first body.
		if (polyOn || polyActive() > 0 || polyGain != 1.f) {
			const float to = polyOn ? kPolyGain : 1.f;
			polyGain += (to - polyGain) * std::min(1.f, 100.f * dt);
			if (std::fabs(to - polyGain) < 1e-4f)
				polyGain = to;
			// Each body that plays the keys' line (both but in DUO: B is B's line):
			// in STACK and ETAGES BASSE and MID follow the chord (the SUB, the note).
			for (int bb = 0; bb < 2; bb++) {
			const bool runs = weight[bb] > 1e-4f && !(bb == 1 && dual);
			for (int k = 0; k < kPolyExtra; k++) {
				Body& pb = poly[bb * kPolyExtra + k];
				const int v = bb * kPolyExtra + k;
				const Play& pl = polyPlay[k];
				const bool wants = runs && polyOn && (pl.gate || polyRan[v]);
				if (!wants) {
					if (polyRan[v])
						pb.reset();
					polyRan[v] = false;
					continue;
				}
				const float* s = sounds[bb];
				NoteIn n;
				n.pitch = soundPitch(s, pl.pitch) + cryPitch;
				if (!polyRan[v] || (pl.trigger && !pl.slide))
					polyGlided[v] = n.pitch;
				else
					polyGlided[v] += (n.pitch - polyGlided[v]) * glideCoef[bb].get(glideSeconds(s[S_GLIDE]) / 3.f, dt);
				n.glided = polyGlided[v];
				n.gate = pl.gate;
				n.trigger = pl.trigger || (!polyRan[v] && pl.gate);
				n.slide = pl.slide && polyRan[v];
				const float accentTo = clampf(pl.accented ? 1.f : pl.accent * s[S_VELACC] * 1.6f - 0.3f * s[S_VELACC], 0.f, 1.f);
				if (!polyRan[v] || n.trigger || accentTo >= polyAccent[v])
					polyAccent[v] = accentTo;
				else
					polyAccent[v] += (accentTo - polyAccent[v]) * accentCoef[bb].get(0.005f, dt);
				n.accent = polyAccent[v];
				if (!polyRan[v]) {
					polyFm[v].reset();
					polyPitch[v] = polySnap[v] = 0.f;
				}
				if (n.trigger && n.gate && !n.slide)
					polySnap[v] = 1.f;
				else
					polySnap[v] -= polySnap[v] * snapCoef.get(0.004f, dt);
				n.snap = 24.f * clampf(s[S_SNAP], 0.f, 1.f) * polySnap[v];
				pitchAttack(bb, n, polyPitch[v]);
				pb.natOff = body[bb].natOff;
				pb.xpmOff = body[bb].xpmOff;
				pb.ondeOff = body[bb].ondeOff;
				pb.ondeOsc.mod = ondeMod;
				pb.bpm = body[bb].bpm;
				pb.beat = body[bb].beat;
				pb.press = body[bb].press;
				pb.hand = body[bb].hand;
				pb.driveType = body[bb].driveType;
				pb.userTable = body[bb].userTable;
				onde::SentShelf::give(ondeSent, *pb.ondeOsc.e);  // (lot2012 atelier4)
				pb.ffmOct = body[bb].ffmOct;
				pb.foldFrom(fxOf[bb][FX_FOLD], fxOf[bb][FX_FSYM], fxOf[bb][FX_FPOST], fxOf[bb][FX_FENV], fxOf[bb][FX_FVEL]);
				pb.ownFrom(fxOf[bb][FX_OWNE], fxOf[bb][FX_OWNF], fxOf[bb][FX_OWNK], fxOf[bb][FX_FTYPE]);
				pb.xmodFrom(fxOf[bb][FX_XMODE], fxOf[bb][FX_XAMT], fxOf[bb][FX_XRATIO]);  // (lot2012 basses)
				pb.fmMul = audioFm(bb, s, n, polyFm[v]);
				const bool starts = !polyRan[v];  // (lot 24)
				polyRan[v] = true;
				yb[bb] += polyGain * weight[bb] * lineLevel[bb] * struck(pb, polyVel[v], s, n, *modsOf[bb], fxOf[bb][FX_VVOL], pl.accent, starts);
				// The end of its release: a voice let go and under -80 dB for 50 ms stops (its
				// sound: ACID, DEVIL, MOOG, SH-101 and TAURUS do not say their envelope).
				if (!pl.gate && std::fabs(pb.out) < 5e-4f) {
					if (++polyQuiet[v] > static_cast<int>(0.05f * sr)) {
						pb.reset();
						polyRan[v] = false;
					}
				}
				else
					polyQuiet[v] = 0;
			}
			}
		}
		// (lot1512 ondebasse) ETAGES: BASSE (A) under B's X-Over, MID (B) above;
		// otherwise the two bodies summed as ever (the same floats).
		if (stages) {
			if (!stagesWas)
				stageSplit.reset();
			stageSplit.set(stageHz(B[S_XOVER]), sr);
			y = stageSplit.split(yb[0], yb[1], stageG[1], stageG[2]);
		}
		else
			y = yb[0] + yb[1];

		// (v2-spore) THE CRY and THE DIRT, on what the bodies played.
		y = cry.process(y, soundPitch(mixed, play.pitch) + cryPitch, play.gate, cs);

		// (2026-11-17, crash test) Stop (flushTails()): the bodies' filters and
		// rings go: out over 5 ms, emptied, back in 5 ms (the SUB and the echo ring on).
		if (bodyFlush && (play.gate || play.trigger)) {
			if (play.trigger)
				bodyFlush = false;  // a note again: nothing to empty
		}
		else if (bodyFlush) {  // a held (latched) note waits until it is let go
			bodyGain -= 200.f * dt;
			if (bodyGain <= 0.f) {
				bodyGain = 0.f;
				bodyFlush = false;
				body[0].reset();
				body[1].reset();
			}
		}
		else if (bodyGain < 1.f)
			bodyGain = std::min(1.f, bodyGain + 200.f * dt);
		if (bodyGain < 1.f)
			y *= bodyGain;
		// (2026-11-18, fix2) After Stop the SUB's release ends within 2 s (with
		// Release at the top it rang 20 s and more: -22 to -35 dBFS at 20 s);
		// Stop again (allFlush) empties it, the echo with it, in 10 ms.
		if (subFlush && play.trigger) {
			subFlush = false;  // a note again
			subGain = 1.f;
		}
		else if (subFlush && !play.gate) {
			subGain -= (allFlush ? 100.f : subFadeRate) * dt;
			if (subGain <= 0.f) {
				subGain = 1.f;
				subFlush = false;
				sub.reset();
				subB.reset();
				if (allFlush) {
					echo.reset();
					cry.reset();  // (v2-spore) the larsen and the space with it
					sendLp = 0.f;
					echoTail = 0;
				}
				allFlush = false;
			}
		}

		// The SUB: always in between, on the note itself (the octave and the
		// tune of a sound move its body only). DUO: the first SUB is A's line,
		// with A's own controls.
		const float* s = mixed;
		const float* sa = dual || stages ? A : mixed;  // (lot1512 ondebasse) ETAGES: the SUB is A's, with A's controls
		const Mods& ma = dual || stages ? modsA : modsMixed;
		// (2026-11-13, ultime) SUB KEY ROOT: the SUB on Core's root, nearest the note.
		const bool rootKey = sx.subKey >= 0.5f && in.rootSemi >= 0;
		float subNote = rootKey ? rootNear(play.pitch, in.rootSemi) : play.pitch;
		float subPitch = subNote + ma.pitch / 12.f;
		float adsr[4] = {sa[S_ATTACK], sa[S_ADECAY], sa[S_SUSTAIN], sa[S_RELEASE]};
		int octave = sa[S_SUBOCT] < 0.5f ? -1 : 0;
		// (2026-11-13) SUB+: A's and B's in between (DUO: A's), none at their defaults.
		const float* xa = nullptr;
		float xMixed[SX_COUNT];
		if (dual)
			xa = sx.subPlain(0) ? nullptr : sx.sub[0];
		else if (!sx.subPlain(0) || !sx.subPlain(1)) {
			for (int k = 0; k < SX_COUNT; k++)
				xMixed[k] = kSubXStepped[k] ? (m < 0.5f ? sx.sub[0][k] : sx.sub[1][k]) : sx.sub[0][k] + (sx.sub[1][k] - sx.sub[0][k]) * m;
			xa = xMixed;
		}
		float subRaw = sub.process(subPitch, play, sa[S_SUBWAVE], subGlideSeconds(sa[S_SUBGLIDE]), octave, adsr, dt, xa);
		float subBand = subRaw * clampf(sa[S_SUBLVL], 0.f, 1.f) * clampf(ma.level, 0.f, 1.f);
		{  // (lot 24) VEL>VOL: the SUB as the body it carries
			const float* vv0 = sx.fmx[0];
			const float amount = dual || stages ? vv0[FX_VVOL] : vv0[FX_VVOL] + (sx.fmx[1][FX_VVOL] - vv0[FX_VVOL]) * m;
			const float g = subVel[0].process(amount, play.accent, play.trigger, play.trigger && sub.level < 0.01f, play.slide, dt);
			if (g != 1.f)
				subBand *= g;
		}
		if (ma.sub != 1.f)
			subBand *= clampf(ma.sub, 0.f, 1.f);  // (2026-11-12) LFO+ onto SUB
		if (stages)
			subBand = stageSplit.align(subBand) * stageG[0];  // (lot1512 ondebasse) ETAGES: in phase with BASSE / MID, at its own SUB level
		else if (stack)
			subBand *= smooth(levelMixed, clampf(s[S_LEVEL], 0.f, 1.f));  // STACK: the SUB at the Level in between
		if (dual && !stages) {  // (lot1512 ondebasse) ETAGES DISSOCIABLE: one SUB, A's line
			// DUO: B's line its own SUB, with B's controls; each weighed as its body.
			if (!subBRan)
				subB.reset();
			subBRan = true;
			float adsrB[4] = {B[S_ATTACK], B[S_ADECAY], B[S_SUSTAIN], B[S_RELEASE]};
			float noteB = rootKey ? rootNear(playB->pitch, in.rootSemi) : playB->pitch;
			float subRawB = subB.process(noteB + modsB.pitch / 12.f, *playB, B[S_SUBWAVE], subGlideSeconds(B[S_SUBGLIDE]),
			                             B[S_SUBOCT] < 0.5f ? -1 : 0, adsrB, dt, sx.subPlain(1) ? nullptr : sx.sub[1]);
			subRawB *= subVel[1].process(sx.fmx[1][FX_VVOL], playB->accent, playB->trigger, playB->trigger && subB.level < 0.01f, playB->slide, dt);  // (lot 24)
			subBand = weight[0] * lineLevel[0] * subBand
			          + weight[1] * lineLevel[1] * subRawB * clampf(B[S_SUBLVL], 0.f, 1.f) * clampf(modsB.level, 0.f, 1.f) * clampf(modsB.sub, 0.f, 1.f);
		}
		else if (subBRan) {
			subB.reset();
			subBRan = false;
		}

		// The crossover.
		// (fusion 6) Worked out only when XOVER or the rate moves (a pow and a
		// tan at every sample before; perf's approximate pow changed the sound).
		const float xoverKnob = stages ? A[S_XOVER] : s[S_XOVER];  // (lot1512 ondebasse) ETAGES: A's (the SUB's stage)
		if (xoverKnob != xoverAt || sr != xoverSr) {
			xoverAt = xoverKnob;
			xoverSr = sr;
			xoverG = xover.g(xoverHz(xoverAt), sr);
		}
		float gc = xoverG;
		if (subGain < 1.f)
			subBand *= subGain;  // (fix2) the SUB out after Stop
		float low = xover.lowpass(subBand, gc);
		float high = xover.highpass(y, gc);
		// (2026-11-22) ACID alone with its SUB at 0: the 303 whole, its low end
		// kept (the crossover took it off for a SUB that does not play). Faded
		// over 20 ms when it comes or goes; a SUB up: as before.
		// (lot 0812B basse) Every body with its SUB at 0: the crossover's 60 Hz
		// high-pass (LR8) took -9.5 dB off a low A (55 Hz) of a body that plays
		// alone (ONDES, TRAUTO, CHAOS, a bass with no SUB). The body whole now,
		// under a gentle 28 Hz high-pass (12 dB/oct) against the rumble; ACID
		// alone as before (whole, to the bit).
		{
			float subKnob = stages ? A[S_SUBLVL] : dual || stack ? std::max(A[S_SUBLVL], B[S_SUBLVL]) : s[S_SUBLVL];
			bool acidOnly = (weight[0] <= 1e-4f || body[0].family == F_ACID || body[0].family == F_DEVIL || body[0].family == F_BOARD) && (weight[1] <= 1e-4f || body[1].family == F_ACID || body[1].family == F_DEVIL || body[1].family == F_BOARD);
			float want = subKnob < 0.001f && (!in.subZeroOld || acidOnly) ? 1.f : 0.f;  // (lot 0812I kickbasse) subZeroOld: ACID alone, as before
			if (!levelPrimed)
				fullLow = want;
			fullLow += (want - fullLow) * fullLowCoef.get(0.02f, dt);
			if (std::fabs(want - fullLow) < 1e-5f)
				fullLow = want;
			if (want > 0.5f)
				fullLowAcid = acidOnly;  // what the body whole is for (its fade out too: ACID's as before)
			if (fullLow > 0.f) {
				float whole = fullLowAcid ? y : rumbleCut.process(y, sr);
				high += fullLow * (whole - high);
			}
			else
				rumbleCut.reset();
		}

		// The side chain: the envelope of what comes in, and the gain it leaves.
		float sc = std::max(std::fabs(sane(in.sidechain)) * 0.2f, clampf(in.sidechainInternal, 0.f, 1.f));
		// (2026-11-05) core/Dyn.hpp's DUCK: SC Depth and SC Rel, and the
		// detail of FX 4/4 DYN (2 ms, no hold, linear by default: as before).
		const Son& sn = son ? *son : sonDefault();
		if (knob[M_SCREL] != duckRelFor || &sn != duckSonFor || std::memcmp(&duckSonSeen, &sn, sizeof(Son)) != 0) {
			duckRelFor = knob[M_SCREL];
			duckSonFor = &sn;
			duckSonSeen = sn;
			duckSet = sn.duckAt(knob[M_SCDEPTH], knob[M_SCREL]);
			duckBpmFor = -1.f;
		}
		// (2026-11-17, crash test) SC Rel past its default no longer longer
		// than a third of a beat at the tempo (at 600 ms the bass never came
		// back between two kicks: 13 dB under, all the time).
		if (in.bpm != duckBpmFor) {
			duckBpmFor = in.bpm;
			duckSet.releaseMs = scReleaseSecondsAt(knob[M_SCREL], in.bpm) * 1000.f;
		}
		duckSet.depth = knob[M_SCDEPTH];  // (lot22) the law of the house (core/DuckLaw.hpp), a pow only when it moves
		float duckGain = duck.process(duckSet, sc);
		scEnv = duck.env();
		low *= duckGain;
		high *= duckGain;

		// DUO: each line's level is in its weight already.
		// (2026-11-13) STACK: each body's level in its weight, the SUB's above.
		float level = (dual || stack ? 1.f : smooth(levelMixed, clampf(s[S_LEVEL], 0.f, 1.f))) * 1.25f;
		if (dual)
			levelMixed = clampf(s[S_LEVEL], 0.f, 1.f);  // one line again: from there
		// (2026-11-17, crash test "sortie") SPORE +6 dB at its output: it sat
		// 4.4 dB under FORET and could not be heard under the kick. Every patch,
		// an old one too (the knobs keep their values); the guard holds 10 V.
		float volume = smooth(volumeNow, clampf(knob[M_VOLUME], 0.f, 1.f)) * 1.25f * kOutGain;
		if (sn.trimDb != trimDbFor) {  // (v10) the level match past a Level of 1
			trimDbFor = sn.trimDb;
			trimWant = sn.trimDb == 0.f ? 1.f : std::pow(10.f, sn.trimDb / 20.f);
		}
		if (smooth(trimNow, trimWant) != 1.f)
			volume *= trimNow;
		levelPrimed = true;
		dualWas = dual;
		stackWas = stack;
		stagesWas = stages;
		// A band on its own jack leaves the mix here, before the glue.
		// (v1 coherence) over 4 ms: x 1 with no cable (the sound of before).
		float mixLow = low * subFade.step(in.subOut, sr), mixHigh = high * bodyFade.step(in.bodyOut, sr);
		// The glue (core/Dyn.hpp): GLUE's macro, or the hand's detail.
		if (sn.glueHand > 0.5f) {
			glueSet = sn.glue;
			glueKnobFor = -1.f;
		}
		else if (knob[M_GLUE] != glueKnobFor) {
			glueKnobFor = knob[M_GLUE];
			glueSet = glueMacroSpore(knob[M_GLUE]);
		}
		float mix = (mixLow + mixHigh) * level;
		if (sn.glueHand > 0.5f || knob[M_GLUE] > 0.001f || glue.grDb() < -1e-6f)
			mix = glue.process(mix, glueSet, sn.glueHand > 0.5f);
		else {
			glue.track(mix);  // GLUE at 0: the sound untouched, the detector follows (as before)
			glue.lastGain = 1.f;
		}
		// The insert, PRE: the mono mix becomes its two sides (none: the mix).
		float mixL = mix, mixR = mix;
		bool inserted = insert && insert->preActive();
		// (2026-11-12) OUTPUT SAFE: the SUB's share of the glued mix (the glue
		// is one gain on both bands), kept out of the insert and added back
		// after it, as late as the insert delays (SubAlign): the SUB stays mono
		// whatever the effect. Without an insert PRE: the same sum as before.
		float subShare = 0.f, treated = 0.f, treatedOut = 0.f;
		if (in.subMono) {
			subShare = mixLow * level * glue.lastGain;
			float late = subAlignPre.push(subShare, inserted ? insert->dryLag : 0);
			if (inserted) {
				treated = mix - subShare;
				insert->preMono(treated, mixL, mixR);
				treatedOut = 0.5f * (mixL + mixR);
				mixL += late;
				mixR += late;
				subShare = late;
			}
		}
		else if (inserted)
			insert->preMono(mix, mixL, mixR);

		// The echo: the body above the crossover, a little darker, into the
		// JP-8000's delay (ping-pong, its first echo on the left). With an
		// insert PRE it also takes what the insert changed.
		float sendAmount = clampf(knob[M_ECHOSEND], 0.f, 1.f);
		float bodyIn = mixHigh * level;
		if (inserted)
			bodyIn += in.subMono ? treatedOut - treated : 0.5f * (mixL + mixR) - mix;
		sendLp += (bodyIn * sendAmount - sendLp) * sendCoef;
		float el = 0.f, er = 0.f;
		if (sendAmount > 0.f || std::fabs(sendLp) > 1e-6f || echoTail > 0) {
			// (2026-11-05, son) The division of the tempo as it is: no clamp at 0.6 s.
			float seconds = echoSeconds(knob[M_ECHOTIME], in.bpm);
			echo.process(sendLp, seconds, echoFbLaw(knob[M_ECHOFB]), el, er);
			echoTail = sendAmount > 0.f ? static_cast<int>(sr * 8.f) : echoTail - 1;
		}

		// (v2-spore) THE SPACE: SPORE's own reverb, after the echo.
		float rl = 0.f, rr = 0.f;
		cry.space(0.5f * (mixL + mixR) + 0.5f * (el + er), cs.space, rl, rr);

		Out o;
		if (allFlush) {  // (fix2) Stop again: the echo goes with the SUB
			el *= subGain;
			er *= subGain;
			rl *= subGain;
			rr *= subGain;
		}
		o.left = (mixL + el + rl) * volume;
		o.right = (mixR + er + rr) * volume;
		o.sub = low * level * volume;
		o.body = high * level * volume;
		o.send = sendLp * volume;
		o.duck = duckGain;
		o.subMix = in.subMono ? subShare * volume : 0.f;
		float rc = rmsCoef.get(0.05f, dt);
		rmsSub += (o.sub * o.sub - rmsSub) * rc;
		rmsBody += (o.body * o.body - rmsBody) * rc;
		o.subLevel = std::sqrt(std::max(rmsSub, 0.f));
		o.bodyLevel = std::sqrt(std::max(rmsBody, 0.f));
		if (!std::isfinite(o.left) || !std::isfinite(o.right)) {
			reset();
			o = Out();
		}
		return o;
	}

	int echoTail = 0;
	float duckBpmFor = -1.f;
	bool bodyFlush = false;
	float bodyGain = 1.f;
	bool subFlush = false, allFlush = false;  // (fix2)
	float subGain = 1.f;
	float subFadeRate = 50.f;
	/// (2026-11-17, crash test) Stop: the bodies' filters emptied (5 ms out, back
	/// in 5 ms). Fade the SUB in 20 ms live, keep its release for a song.
	void flushTails() {
		bodyFlush = true;
		subFlush = true;
		subFadeRate = core::exportRelease.load(std::memory_order_relaxed) ? 0.5f : 50.f;
	}
	/// (2026-11-18, fix2) Stop again, the clock stopped (Core's TAILS EMPTIED):
	/// the bodies, the SUB and the echo out in 10 ms.
	void flushAll() {
		bodyFlush = subFlush = allFlush = true;
	}
	/// (2026-11-17) The output's gain (+6 dB, the crash test "sortie").
	// (v2-spore) a lead: 0 dB (RACINE's +6 dB were to be heard under the kick).
	static constexpr float kOutGain = 1.f;
	/// (2026-11-17, crash test) Echo Fbk: as before up to its default (0.45),
	/// then gentler to the top (0.89 of the old travel: 15 s of tail at the
	/// top, now about half; it still dies by itself).
	static float echoFbLaw(float k) {
		k = clampf(k, 0.f, 1.f);
		return k <= 0.45f ? k : 0.45f + 0.8f * (k - 0.45f);
	}
	tb303::LagCoef morphCoef, snapCoef, glideCoef[2], rmsCoef;
	// (2026-11-23, clic) Each body's accent, its fall smoothed (5 ms): no step of
	// the gain (1 + 0.6 accent) nor of the cutoff when a note ends.
	// (lot 24) VEL>VOL: each body's, each voice's, the SUB's of A's line and of B's.
	core::velvol::Follower vel[2], subVel[2], polyVel[2 * kPolyExtra];
	/// One sample of a body, its level (and its timbre: velWhere) by the force of the note it plays.
	float struck(Body& bd, core::velvol::Follower& v, const float* s, const NoteIn& n, const Mods& m, float amount, float force, bool starts) {
		const float g = v.process(amount, n.gate || n.trigger ? force : core::velvol::kPlain, n.trigger, starts || (n.trigger && std::fabs(bd.out) < 1e-3f), n.slide, dt);
		if (v.tone == 0.f)
			return g == 1.f ? bd.process(s, n, m) : g * bd.process(s, n, m);
		switch (velWhere(static_cast<int>(std::lround(s[S_FAMILY])))) {
			case VW_TONE1: {
				Mods mv = m;
				mv.tone += v.tone;
				return g * bd.process(s, n, mv);
			}
			case VW_CUTOFF: {
				Mods mv = m;
				mv.cutoff += 0.5f * v.tone;
				return g * bd.process(s, n, mv);
			}
			case VW_TONE2: {
				float sv[kSoundParams];
				std::memcpy(sv, s, sizeof(sv));
				sv[S_TONE2] = clampf(sv[S_TONE2] + v.tone, 0.f, 1.f);
				return g * bd.process(sv, n, m);
			}
			default: return g * bd.process(s, n, m);
		}
	}
	tb303::LagCoef accentCoef[2];
	float accentNow[2] = {0.f, 0.f};
	// (2026-11-12) Level and Volume smoothed; the SUB's wait for the insert PRE.
	tb303::LagCoef levelCoef;
	tb303::LagCoef fullLowCoef;  // (2026-11-22) ACID whole: 0 = through the crossover, 1 = the 303's low end kept
	float fullLow = 0.f;
	bool fullLowAcid = false;  // (lot 0812B basse) the body whole for ACID alone (no high-pass), else under the 28 Hz one
	/// (lot 0812B basse) The body whole (SUB at 0): a 28 Hz high-pass, 12 dB/oct
	/// (TPT state variable, Butterworth), against the rumble only.
	struct RumbleCut {
		float ic1 = 0.f, ic2 = 0.f, srFor = -1.f, a1 = 0.f, a2 = 0.f, a3 = 0.f;
		static constexpr float kK = 1.41421356f;
		void reset() { ic1 = ic2 = 0.f; }
		float process(float x, float rate) {
			if (rate != srFor) {
				srFor = rate;
				float g = std::tan(3.14159265f * 28.f / rate);
				a1 = 1.f / (1.f + g * (g + kK));
				a2 = g * a1;
				a3 = g * a2;
			}
			float v3 = x - ic2;
			float v1 = a1 * ic1 + a2 * v3;
			float v2 = ic2 + a2 * ic1 + a3 * v3;
			ic1 = 2.f * v1 - ic1;
			ic2 = 2.f * v2 - ic2;
			if (!std::isfinite(ic1 + ic2)) {
				reset();
				return 0.f;
			}
			return x - kK * v1 - v2;
		}
	} rumbleCut;
	bool levelPrimed = false, dualWas = false;
	bool stackWas = false;  // (2026-11-13) STACK
	float levelLine[2] = {0.f, 0.f}, levelMixed = 0.f, volumeNow = 0.f;
	float trimDbFor = 0.f, trimWant = 1.f, trimNow = 1.f;  // (v10) Son::trimDb as a gain
	SubAlign subAlignPre;
	float morphLfo = 0.f;  // (2026-11-12) LFO+ onto A<>B, from the sample before
	static const Son& sonDefault() {
		static const Son s;
		return s;
	}
};

}  // namespace spore
