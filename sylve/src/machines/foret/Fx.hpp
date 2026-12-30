#pragma once
// FORÊT — step 2: what a track does after its voice, and the master bus.
// Pure C++17, no Rack dependency, nothing allocated on the audio thread (the
// echo's lines are allocated by Engine's constructor).
//
// Nothing here is a new filter or a new effect: each stage is one that runs in
// another machine of the plugin, fed the way that machine feeds it.
//
// A track (TrackChain), after its voice, in this order:
//   DRIVE    virusb::Saturation, the Virus's SOFT curve (as RACINE's drive),
//            a gain before it, the peak of a full-scale hit kept.
//            (2026-11-23, lot v1 drives) Or one of the hard types of
//            core/Drive.hpp (HARD, RECTIFY, DIGITAL, SHAPER, FUZZ, FOLD, TUBE,
//            STACK: AMPLI encoder 8, TYPE), the track's DRIVE their amount, their
//            level compensated; SOFT (the default, every patch of before) is
//            the curve of before, to the sample.
//   FILTER   OFF; LP / HP / BP 12 dB and LP / HP 24 dB: r1000::Svf (lib/Master.hpp,
//            the TR-1000's filter, two in a row for 24 dB); MS-20:
//            racine::Ms20Filter (the KORG35 cell of the MS-20 replica) at 2x
//            (RACINE: 4x) with the Minimoog's decimator, the loop of
//            racine::BodyFilter;
//            SEM: racine::SemFilter (the SEM's state-variable filter, its
//            diode limiter). The cutoff moves with the filter envelope (AD,
//            bipolar), the velocity, TUNE (Key), the LFO and the pressure.
//            Appended 2026-11-02 (the kinds before sound as they did):
//            NOTCH: the same r1000::Svf, low + high; LADDER, 303, WASP:
//            racine::LadderFilter, tb303::DiodeLadder (fed as
//            racine::DiodeFilter feeds it), racine::CmosFilter, at 2x as the
//            MS-20; POLIVOKS: racine::PolivoksFilter (its own oversampler);
//            COMB: a comb with feedback tuned to the cutoff, RESO its
//            feedback; VOWEL: three band passes on the formants of
//            housefx::kVowels, the cutoff walking A E I O U, RESO sharpening.
//            (lot2012 restes) Appended: JUPITER, PROPHET, POLYSIX, ODYSSEY,
//            LOPASS G, FORMANT, BANDPASS, BELGRAD: RACINE's bodies as the
//            insert FILTER+ plays them (core::OwnFilter, mono, its levels
//            matched and its RESO held under the bodies' own whistle).
//   DESTROY  bits (virusb SAT_BITREDUCER) then crush (SAT_RATEREDUCER)
//   EQ       a low shelf at 200 Hz and a high shelf at 4 kHz, +/-15 dB
//   AMP      attack, hold, decay over the voice (it can only shorten it: Hold
//            at 100 % = the voice as it is), velocity > level
// And on the voice itself: a pitch envelope (P.ENV, P.TIME), the LFO and the
// pressure on TUNE (Controls::pitch, which every circuit follows), DECAY (read
// at the strike), CTRL 1, CTRL 2.
// The coefficients move every kControlBlock samples; the amp envelope and the
// audio run at every sample. At their defaults every stage is left out: a
// track sounds as in step 1, sample for sample.
//
// The master bus (MasterBus): the echo (r1000::Delay) and the reverb
// (r1000::Reverb, both of lib/Master.hpp) that the tracks send to, a tone on
// what goes in, their returns ducked by the side chain if asked (FX Duck);
// then the glue (the compressor of r1000::MasterFx) and the tape
// (virusb::Saturation SOFT and a low pass). The echo and the reverb run only
// while something is sent or their tails ring.
#include "Pattern.hpp"
#include "../racine/Filters.hpp"
#include "../virus/Filter.hpp"
#include "../insert/house/Filters.hpp"
#include "../../core/Dyn.hpp"
#include "../SpaceDetail.hpp"
#include "../../core/Analog.hpp"
#include "../../core/Halfband.hpp"
#include "../../core/Drive.hpp"  // (v1 drives) the types of drive
#include "../../core/OwnFilter.hpp"  // (lot2012 restes) RACINE's bodies, FILTER+'s cells
#include "Dirt.hpp"  // (29/12) the place of the drive, the fold

#include <cmath>
#include <cstdint>

namespace foret {
static_assert(core::drive::kTypes == 9, "LK_DTYPE's range (Params.hpp) is the types'");  // (lot 1512, verrous)

constexpr int kControlBlock = 8;
/// The longest echo, in seconds (a half note at 60 bpm).
constexpr float kEchoSeconds = 2.f;

/// A step-2 value of 0..1 around a centre: -1..+1.
inline float bipolar(float v) { return 2.f * v - 1.f; }

/// The level a SOFT saturation gives a full-scale input, after a gain `in`.
inline float softPeak(const virusb::SatControl& c, float in) {
	virusb::Saturation probe;
	virusb::SatControl plain = c;
	plain.setAnalog(false, 0.f);  // the curve itself (2026-11-05)
	float y = std::fabs(probe.process(in, plain));
	return y > 1e-6f ? y : 1.f;
}

// --- the LFO -----------------------------------------------------------------------
struct Lfo {
	float phase = 0.f;       // 0..1
	float start = 0.f;       // the phase of the last trig
	float travelled = 0.f;   // since the last trig (ONE, HALF stop on it)
	float held = 0.f;        // HOLD: the value at the last trig
	float sh = 0.f, from = 0.f, to = 0.f;
	bool running = true;
	float since = 0.f;       // seconds since the last trig, for the fade
	uint32_t rng = 0x2545F491u;

	float random() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return static_cast<float>(rng >> 8) * (2.f / 16777216.f) - 1.f;
	}
	void newCycle() {
		from = to;
		to = random();
		sh = random();
	}
	float wave(int w) const {
		float p = phase;
		switch (w) {
			case LW_TRI: return p < 0.5f ? 4.f * p - 1.f : 3.f - 4.f * p;
			case LW_SAW: return 1.f - 2.f * p;
			case LW_RAMP: return 2.f * p - 1.f;
			case LW_SQUARE: return p < 0.5f ? 1.f : -1.f;
			case LW_SH: return sh;
			case LW_SMOOTH: {
				float s = p * p * (3.f - 2.f * p);
				return from + (to - from) * s;
			}
			default: return lib::fastSin(p);
		}
	}
	/// A hit: TRIG, ONE and HALF start again from the phase; HOLD keeps the
	/// value the LFO has; the fade starts again in every mode.
	void trig(int mode, int w, float phase0) {
		since = 0.f;
		if (mode == LM_HOLD) {
			held = wave(w);
			return;
		}
		if (mode == LM_FREE)
			return;
		phase = phase0 - std::floor(phase0);
		start = phase;
		travelled = 0.f;
		running = true;
		newCycle();
	}
	/// One control block: `inc` of a cycle, or `locked` >= 0, the phase the
	/// transport puts a synced free LFO on.
	void advance(float inc, int mode, float locked, float dt) {
		since += dt;
		if (locked >= 0.f && mode == LM_FREE) {
			if (locked < phase)
				newCycle();
			phase = locked;
			return;
		}
		if (!running)
			return;
		phase += inc;
		travelled += inc;
		if ((mode == LM_ONE && travelled >= 1.f) || (mode == LM_HALF && travelled >= 0.5f)) {
			// Stopped on the end of its course: one cycle, or half of one.
			running = false;
			phase = start + (mode == LM_ONE ? 0.99999f : 0.5f);
			phase -= std::floor(phase);
			return;
		}
		while (phase >= 1.f) {
			phase -= 1.f;
			newCycle();
		}
	}
	/// What the LFO gives now (before its depth).
	float value(int mode, int w) const { return mode == LM_HOLD ? held : wave(w); }
	/// The fade: below the centre the LFO comes in over up to 4 s after a hit,
	/// above it goes out.
	float fade(float f) const {
		float a = bipolar(f);
		if (std::fabs(a) < 1e-3f)
			return 1.f;
		float t = std::fabs(a) * 4.f;
		float x = since / t;
		return a < 0.f ? (x < 1.f ? x : 1.f) : (x < 1.f ? 1.f - x : 0.f);
	}
};

// --- a track after its voice -----------------------------------------------------------
enum AmpStage : uint8_t { AMP_ATTACK, AMP_HOLD, AMP_DECAY };

struct TrackChain {
	// What the control block worked out for the voice (added to its controls).
	float pitch = 0.f;           // octaves (Controls::pitch)
	float addDecay = 0.f, addC1 = 0.f, addC2 = 0.f;
	float pressC1 = 0.4f;        // the pressure's depth on CTRL 1 (0 when it goes elsewhere)
	float levelMul = 1.f, panAdd = 0.f, echo = 0.f, verb = 0.f, duck = 0.f;
	// Envelopes.
	float vel = 1.f;             // of the hit that sounds
	float pEnv = 0.f, pCoef = 0.f;
	float fEnv = 0.f, fInc = 1.f, fCoef = 0.f;
	bool fRising = false;
	float amp = 1.f, atkInc = 1.f, decCoef = 0.f, velGain = 1.f;
	float hitGain = 1.f;  // (lot2012 foret2) the gain of the hit itself (a flam's grace hit: -12 dB)
	int holdLeft = 0, holdSamples = 0;
	bool holdFree = true;
	uint8_t stage = AMP_HOLD;
	bool ampOn = false;
	// The filter.
	int kind = FK_OFF;
	lib::Svf a, b;
	racine::Ms20Filter ms20;
	racine::SemFilter sem;
	modeld::Decimator decimator;
	// (2026-11-05, son) Core's "Analog character": the circuits fed and
	// brought back by the shared half-band (core/Halfband.hpp, RACINE's too).
	halfband::Oversampler half;
	int os = 4;
	float last = 0.f;
	float g = 0.f, k = 2.f, hz = 1000.f, reso = 0.f, peak = 0.f;
	// The kinds of 2026-11-02, and what they were tuned for (hz, reso).
	racine::LadderFilter ladder;
	tb303::DiodeLadder diode;
	tb303::OnePole diodeHp;
	racine::PolivoksFilter polivoks;
	racine::CmosFilter wasp;
	static constexpr int kComb = 4096;
	float comb[kComb] = {};
	int combW = 0;
	lib::Svf vowel[3];
	float vg[3] = {}, vk[3] = {1.f, 1.f, 1.f}, vamp[3] = {};
	float kMoog = 0.f, k303 = 0.f, fb303 = 0.f, tunedHz = -1.f, tunedReso = -1.f;
	// (lot2012 restes) The kinds past VOWEL: FILTER+'s cell of that body, mono.
	core::OwnFilter own;
	float ownOct = 0.f;
	// (2026-11-17, crash test) The cells that ring on their own (MS-20, LADDER,
	// POLIVOKS past 80-90 % of RESO): their ring follows the voice. While the
	// voice sounds (what comes in over kTailFloor, held 20 ms) nothing changes;
	// once it is silent the filter's output closes over ~60 ms (-60 dB in 0.4 s),
	// then the cell is emptied and skipped until the next hit (a hit wakes it
	// from rest: no click, the cell starts from zero). A ring while the drums
	// play stays; a whistle with nothing under it no longer sounds for ever.
	static constexpr float kTailFloor = 3e-4f;  // -70 dB of the track's scale
	float inEnv = 0.f, tailGate = 1.f, envRel = 0.f, gateRel = 0.f, gateAtk = 1.f;
	// (2026-11-17) Stop: the filter emptied (flushFilter()): out over 5 ms, emptied, back in 5 ms.
	bool flushing = false;
	float flushGain = 1.f;
	// (2026-11-17) The level of each kind brought together (filterTrim()).
	float trim = 1.f;
	// Drive and destroy.
	virusb::Saturation drive, bits, crush;
	virusb::SatControl driveCtl, bitsCtl, crushCtl;
	float driveIn = 1.f, driveOut = 1.f, driveAt = -1.f, bitsAt = -1.f, crushAt = -1.f;
	bool driveOn = false, bitsOn = false, crushOn = false;
	// (2026-11-23, v1 drives) The TYPE of the drive (core::drive::Type): SOFT
	// runs `drive` above as before; the others run `hard`.
	int driveType = core::drive::DT_SOFT;
	core::drive::Set hardSet;
	core::drive::Stage hard;
	// (lot 1512, verrous) A TYPE locked on a step (LK_DTYPE) changes on a hit:
	// the type of before and the new one crossfade over 4 ms (no click). Only a
	// change a lock makes or ends fades; the others reset as before.
	int fadeType = core::drive::DT_SOFT;
	core::drive::Set fadeSet;
	core::drive::Stage fadeStage;
	int fadeLeft = 0, fadeLen = 1;
	bool typeLocked = false;  // the type that plays is a step's lock
	/// The type goes to `to`, the one of before fading out (hard: its state kept).
	void typeFade(int to, float sr) {
		fadeType = driveType;
		if (driveType != core::drive::DT_SOFT) {
			fadeSet = hardSet;
			fadeStage = hard;
		}
		driveType = to;
		hard.reset();
		fadeLen = fadeLeft = static_cast<int>(0.004f * sr) < 1 ? 1 : static_cast<int>(0.004f * sr);
	}
	float softDrive(float y) {
		bool analog = core::analogOn();
		driveCtl.setAnalog(analog, analog ? core::kAsym : 0.f);
		return drive.process(y * driveIn, driveCtl) * driveOut;
	}
	// (29/12) The drive BEFORE the filter (as ever) or AFTER it, and the FOLD (Dirt.hpp). Its
	// place changed while the track sounds: it leaves the one in 4 ms, then comes in at the other.
	bool driveAfter = false, driveWanted = false;
	float driveDose = 1.f, dryWas = 0.f;  // dryWas: the voice, the sample before
	TrackFold fold;
	/// At each control block (driveOn known).
	void placeDrive(bool after) {
		driveWanted = after;
		if (driveAfter != after && (!driveOn || (std::fabs(dryWas) <= 1e-3f && std::fabs(filtWas) <= 1e-3f))) {  // nothing to hear: at once
			driveAfter = after;
			driveDose = 1.f;
		}
	}
	void moveDrive() {
		const float step = 250.f / (sampleRate > 1000.f ? sampleRate : 48000.f);
		if (driveAfter == driveWanted)
			driveDose = std::min(1.f, driveDose + step);
		else if ((driveDose -= step) <= 0.f) {
			driveDose = 0.f;
			driveAfter = driveWanted;
		}
	}
	/// The track's sound through its drive.
	float driven(float y) {
		if (fadeLeft > 0) {  // (lot 1512, verrous) a locked TYPE taking over: the two crossfade
			const float x = y;
			float yo = !driveOn ? x : fadeType != core::drive::DT_SOFT ? fadeStage.process(x, fadeSet) : softDrive(x);
			float yn = !driveOn ? x : driveType != core::drive::DT_SOFT ? hard.process(x, hardSet) : softDrive(x);
			const float a = 1.f - static_cast<float>(fadeLeft) / static_cast<float>(fadeLen);
			fadeLeft--;
			return yo + a * (yn - yo);
		}
		if (driveOn && driveType != core::drive::DT_SOFT)
			return hard.process(y, hardSet);  // (v1 drives) a hard type
		if (driveOn) {
			// (2026-11-05, son) Core's "Analog character": the curve at twice
			// the rate, with a hint of asymmetry (off: as before, to the sample).
			bool analog = core::analogOn();
			driveCtl.setAnalog(analog, analog ? core::kAsym : 0.f);
			return drive.process(y * driveIn, driveCtl) * driveOut;
		}
		return y;
	}
	/// The drive and the fold at one of their places: before the filter, or after it.
	float dirty(bool after, float y) {
		if (driveAfter == after) {
			if (driveDose >= 1.f)
				y = driven(y);
			else {
				const float w = driven(y);
				y += driveDose * (w - y);
			}
		}
		return fold.process(after ? 1 : 0, y, sampleRate);
	}
	// EQ.
	float lowS = 0.f, highS = 0.f, lowGain = 1.f, highGain = 1.f, lowAt = -1.f, highAt = -1.f, lowCoef = 0.f, highCoef = 0.f;
	bool eqOn = false;
	// Choke: a fade of 5 ms when another track of the group is struck.
	float choke = 1.f;
	bool choking = false;
	// (an2212 moteurs) A hit on a track that still rings: the amp envelope starts
	// again (ATTACK from nothing, HOLD from the top, Vel>Amp, the end of a choke)
	// and the ring was cut or raised in one sample (5.7 V on a long 808). The jump
	// is added back and let go over 1.5 ms; nothing when the gain does not move.
	bool seamHit = false;
	float levelWas = 1.f;  // the track's LEVEL before this hit over the hit's (a lock on LEVEL)
	float seam = 0.f, seamK = 0.f, gainWas = 1.f, rawWas = 0.f;
	// The same for a filter KIND changed while it sounds (4 V in one sample).
	bool kindHit = false;
	float kindSeam = 0.f, kindFrom = 0.f, filtWas = 0.f;
	// Retrig: the voice struck again every `retrigEvery` samples for `retrigTotal`.
	int retrigEvery = 0, retrigIn = 0, retrigLeft = 0, retrigTotal = 0;
	float retrigVel = 0.f;
	Lfo lfo;
	float lfoOut = 0.f;          // the LFO after its depth and fade: -1..1
	float lfoRaw = 0.f;          // (2026-11-05) after its fade, before its depth: the routes of MOD
	int lfoDest = LD_CUTOFF;
	float sampleRate = 0.f;
	// What the coefficients were computed for (the control block recomputes
	// them only when it moves).
	float pTimeAt = -1.f, fDecAt = -1.f, decAt = -1.f, speedAt = -1.f, speedHz = 1.f;
	float octAt = -1e9f, resoAt = -1.f;
	bool quenchOn = false;  // (reana3) set by Engine::stop(), off at the next hit
	float quench = 0.f;  // (reana3) 0 playing .. 1 a quarter of a second after Stop (Engine::control)
	int kindAt = -1;

	void setSampleRate(float sr) {
		if (sr == sampleRate || sr <= 0.f)
			return;
		sampleRate = sr;
		pTimeAt = fDecAt = decAt = -1.f;
		kindAt = -1;
		// The MS-20 cell runs at 4x in RACINE; for eight drum tracks, 2x (its
		// Newton solve is the dearest thing here: see RAPPORT.md).
		os = std::min(2, racine::oversamplingFor(sr));
		ms20.setSampleRate(sr, os);
		sem.setSampleRate(sr);
		ladder.setSampleRate(sr, os);
		diode.setSampleRate(sr * static_cast<float>(os));
		diodeHp.set(44.486f, sr * static_cast<float>(os));
		polivoks.setSampleRate(sr);
		wasp.setSampleRate(sr, os);
		own.bandTrimmed = true;
		own.setSampleRate(sr);
		decimator.design(0.42 / os);
		lowCoef = 1.f - std::exp(-2.f * lib::kPi * 200.f / sr);
		highCoef = 1.f - std::exp(-2.f * lib::kPi * 4000.f / sr);
		envRel = std::exp(-1.f / (0.02f * sr));
		seamK = std::exp(-1.f / (0.0015f * sr));
		gateRel = std::exp(-1.f / (0.06f * sr));
		gateAtk = 1.f - std::exp(-1.f / (0.0005f * sr));
		resetFilter();
	}
	void resetFilter() {
		a.clear();
		b.clear();
		ms20.reset();
		sem.reset();
		decimator.design(0.42 / os);
		half.setFactor(os);
		last = 0.f;
		ladder.reset();
		diode.reset();
		diodeHp.reset();
		polivoks.reset();
		wasp.reset();
		std::fill(comb, comb + kComb, 0.f);
		combW = 0;
		for (lib::Svf& v : vowel)
			v.clear();
		tunedHz = tunedReso = -1.f;
		own.restart();
	}
	/// (lot2012 restes) The step of core::OwnFilter for a body kind (0: none).
	static int ownStep(int k2) {
		static const int8_t t[FK_MORPH - FK_JUPITER + 1] = {core::OF_JUPITER, core::OF_PROPHET, core::OF_POLYSIX, core::OF_ODYSSEY, core::OF_LPG, core::OF_FORMANT,
		                                                       core::OF_BANDPASS, core::OF_BELGRAD, core::OF_SCREAM, core::OF_SYNTHI, core::OF_MORPH};
		return filterIsBody(k2) ? t[k2 - FK_JUPITER] : 0;
	}
	/// The kinds of 2026-11-02: their own coefficients, when hz or reso moved.
	void retune() {
		tunedHz = hz;
		tunedReso = reso;
		switch (kind) {
			case FK_LADDER: kMoog = modeld::emphasisK(reso); break;
			case FK_DIODE:
				fb303 = racine::DiodeFilter::feedback(reso);
				k303 = tb303::kMaxFeedback * fb303;
				diode.setCutoff(std::min(std::max(hz, 10.f), std::min(20000.f, 0.4f * sampleRate * static_cast<float>(os))));
				break;
			case FK_VOWEL: {
				// The cutoff's ten octaves walk A E I O U; RESO narrows the formants.
				float v = std::min(1.f, std::max(0.f, std::log2(hz / 20.f) / 10.f)) * 4.f;
				int i = std::min(3, static_cast<int>(v));
				float t = v - static_cast<float>(i);
				float sharp = 0.5f + 2.5f * reso;
				for (int n = 0; n < 3; n++) {
					const housefx::Formant &a2 = housefx::kVowels[i], &b2 = housefx::kVowels[i + 1];
					float f = a2.hz[n] * std::pow(b2.hz[n] / a2.hz[n], t);
					float bw = a2.bw[n] + (b2.bw[n] - a2.bw[n]) * t;
					vamp[n] = a2.amp[n] + (b2.amp[n] - a2.amp[n]) * t;
					vg[n] = std::tan(lib::kPi * std::min(f, 0.45f * sampleRate) / sampleRate);
					vk[n] = std::min(2.f, std::max(0.02f, bw / f / sharp));
				}
				break;
			}
			default: break;
		}
	}
	void chooseFilter(int k2) {
		if (k2 == kind)
			return;
		kind = k2;
		kindHit = true;
		resetFilter();
		own.jump(ownStep(k2));
		inEnv = 0.f;
		tailGate = 1.f;
	}
	/// (2026-11-17, crash test) The level of each kind brought together: the
	/// circuits' own gains differed by up to 17.5 LU at equal settings (FOREST,
	/// cutoff 50 %, RESO 40 %). dB measured on FOREST against the filter off
	/// (tools/crash_rythme_foret.cpp ftypes): the passband losses of WASP,
	/// 303, LADDER (with RESO, as the Moog's) and VOWEL made up, POLIVOKS
	/// brought down (more as its own whistle comes, past RESO 50 %); a high
	/// pass or a band pass made up as it takes the low end (nothing when open).
	static float filterTrim(int k2, float reso, float hz) {
		float db = 0.f;
		switch (k2) {
			case FK_MS20: db = 1.2f; break;
			case FK_LADDER: db = reso <= 0.4f ? 9.25f * reso : std::max(0.f, 3.7f * (0.7f - reso) / 0.3f); break;
			case FK_DIODE: db = 6.f + 22.f * std::min(reso, 0.4f); break;
			case FK_POLIVOKS: db = -2.3f - (reso > 0.5f ? std::min(1.f, (reso - 0.5f) / 0.3f) * 7.7f : 0.f); break;
			case FK_WASP: db = 6.5f; break;
			case FK_VOWEL: db = 7.f + 10.f * reso; break;
			case FK_BP: db = 6.5f; break;
			case FK_JUPITER:
			case FK_PROPHET:
			case FK_POLYSIX:
			case FK_ODYSSEY:
			case FK_LPG:
			case FK_FORMANT:
			case FK_BANDPASS:
			case FK_BELGRAD: {
				// (lot2012 restes) Measured on FOREST at cutoff 50 % (build/tmp/rf.cpp
				// ftypes): at RESO 0 and 40 % LADDER's level, at 80 % the low passes'
				// (LADDER whistles there); straight lines between, held past 80 %.
				static const float t[FK_BELGRAD - FK_JUPITER + 1][3] = {
				    {-3.4f, 0.3f, 3.2f}, {-5.2f, -0.3f, 3.3f}, {-4.1f, 0.7f, 6.f}, {-4.6f, 0.1f, 3.6f},  // JUPITER .. ODYSSEY
				    {-0.4f, 0.2f, 1.3f}, {9.9f, 12.5f, 12.6f}, {6.1f, 12.f, 15.f}, {0.f, 0.f, 0.f}};    // LOPASS G .. BELGRAD
				const float* d = t[k2 - FK_JUPITER];
				float x = std::min(2.f, std::max(0.f, reso * 2.5f));
				int i = std::min(1, static_cast<int>(x));
				db = d[i] + (d[i + 1] - d[i]) * (x - static_cast<float>(i));
				break;
			}
			case FK_HP:
			case FK_HP24: {
				float oct = std::log2(std::max(20.f, hz) / 20.f);
				db = (k2 == FK_HP ? 6.f : 7.f) * std::min(1.f, std::max(0.f, (oct - 1.f) / 4.f));
				break;
			}
			default: break;
		}
		return std::pow(10.f, db / 20.f);
	}
	static bool ringsAlone(int k2) { return k2 == FK_MS20 || k2 == FK_LADDER || k2 == FK_POLIVOKS; }
	/// (2026-11-17) Stop: the filter's ring goes (5 ms out, emptied, 5 ms back).
	void flushFilter() {
		if (kind != FK_OFF)
			flushing = true;
	}

	/// A hit (or a retrig of it): the envelopes start again.
	void strike(float velocity) {
		vel = velocity;
		seamHit = true;
		pEnv = 1.f;
		fEnv = 0.f;
		fRising = true;
		choke = 1.f;
		choking = false;
		if (atkInc >= 1.f) {
			amp = 1.f;
			stage = AMP_HOLD;
		}
		else {
			amp = 0.f;
			stage = AMP_ATTACK;
		}
		holdLeft = holdSamples;
	}
	void startChoke() { choking = true; }

	/// One sample of the track's sound after its voice.
	float process(float y) {
		if (driveAfter != driveWanted || driveDose < 1.f)  // (29/12) the drive changes its place
			moveDrive();
		dryWas = y;
		y = dirty(false, y);
		const bool selfOsc = ringsAlone(kind);
		bool rest = false;
		if (selfOsc) {
			float ain = std::fabs(y);
			inEnv = ain > inEnv ? ain : inEnv * envRel;
			rest = tailGate <= 0.f && inEnv <= kTailFloor;  // emptied, nothing in: skipped
		}
		if (rest)
			y = 0.f;
		else switch (kind) {
			case FK_LP: a.step(y, g, k); y = a.low; break;
			case FK_HP: a.step(y, g, k); y = a.high; break;
			case FK_BP: a.step(y, g, k); y = a.band; break;
			case FK_LP24: a.step(y, g, k); b.step(a.low, g, k); y = b.low; break;
			// Two identical peaks gave Q squared (40 dB at full resonance).
			// Preserve both stages through 70% (k = 0.67). Ease the second
			// back to unity Q while the first reaches Q = 4.
			case FK_HP24:
				a.step(y, g, k + 0.5f * std::max(0.f, 0.4f - k));
				b.step(a.high, g, k + (0.9f / 0.57f) * std::max(0.f, 0.67f - k));
				y = b.high;
				break;
			case FK_MS20: {
				// As racine::BodyFilter: straight lines between the host samples,
				// the cell at os times the rate, the decimator back.
				float x = 5.f * y, out = 0.f;
				bool hb = core::analogOn();
				float buf[4] = {};
				if (hb)
					half.up(x, buf);
				for (int i = 1; i <= os; i++) {
					float u = hb ? buf[i - 1] : last + (x - last) * (static_cast<float>(i) / static_cast<float>(os));
					float v = ms20.step(u, hz, peak);
					if (hb)
						buf[i - 1] = v;
					else
						out = os > 1 ? decimator.process(v) : v;
				}
				if (hb)
					out = half.down(buf);
				last = x;
				y = 0.2f * out;
				break;
			}
			case FK_SEM: y = 0.2f * sem.process(5.f * y, hz, reso); break;
			case FK_NOTCH: a.step(y, g, k); y = a.low + a.high; break;
			case FK_LADDER:
			case FK_DIODE:
			case FK_WASP: {
				// The circuits at os times the rate, as the MS-20 above.
				if (hz != tunedHz || reso != tunedReso)
					retune();
				float x = 5.f * y, out = 0.f;
				bool hb = core::analogOn();
				float buf[4] = {};
				if (hb)
					half.up(x, buf);
				for (int i = 1; i <= os; i++) {
					float u = hb ? buf[i - 1] : last + (x - last) * (static_cast<float>(i) / static_cast<float>(os));
					float v;
					if (kind == FK_LADDER)
						v = ladder.step(u, hz, kMoog);
					else if (kind == FK_DIODE)
						v = 5.f * (1.f + fb303) * diode.process(diodeHp.highpass(u * 0.2f), k303);
					else
						v = wasp.step(u, hz, reso);
					if (hb)
						buf[i - 1] = v;
					else
						out = os > 1 ? decimator.process(v) : v;
				}
				if (hb)
					out = half.down(buf);
				last = x;
				y = 0.2f * out;
				break;
			}
			case FK_POLIVOKS: y = 0.2f * polivoks.process(5.f * y, hz, reso); break;
			case FK_COMB:
			case FK_COMBM: {  // (corrfiltres) its echo turned over: the odd harmonics
				// Tuned to the cutoff (its period at most kComb samples), RESO its feedback.
				float d = std::min(static_cast<float>(kComb - 2), std::max(1.f, sampleRate / hz));
				float p = static_cast<float>(combW) - d;
				int i = static_cast<int>(std::floor(p));
				float fr = p - static_cast<float>(i);
				float back = comb[i & (kComb - 1)] + fr * (comb[(i + 1) & (kComb - 1)] - comb[i & (kComb - 1)]);
				float fbk = 0.4f + 0.58f * reso;
				float out = y + (kind == FK_COMBM ? -fbk : fbk) * back;
				comb[combW] = 1.6f * std::tanh(out * (1.f / 1.6f));
				combW = (combW + 1) & (kComb - 1);
				y = (1.f - 0.5f * fbk) * out;
				break;
			}
			case FK_JUPITER:
			case FK_PROPHET:
			case FK_POLYSIX:
			case FK_ODYSSEY:
			case FK_LPG:
			case FK_FORMANT:
			case FK_BANDPASS:
			case FK_BELGRAD:
			case FK_SCREAM:
			case FK_SYNTHI:
			case FK_MORPH: {
				// (lot2012 restes) At the scale of an insert (5 V), as the other circuits.
				if (hz != tunedHz) {
					tunedHz = hz;
					ownOct = std::log2(hz * (1.f / 20.f));
				}
				float l = 5.f * y, r = l;
				own.plus(l, r, ownOct, reso, true);
				y = 0.2f * l;
				break;
			}
			case FK_VOWEL: {
				if (hz != tunedHz || reso != tunedReso)
					retune();
				float out = 0.f;
				for (int n = 0; n < 3; n++) {
					// The band pass peaks at 1 / k: brought back to the formant's level.
					vowel[n].step(y, vg[n], vk[n]);
					out += vamp[n] * vk[n] * vowel[n].band;
				}
				y = 2.f * out;
				break;
			}
			default: break;
		}
		if (selfOsc && !rest) {
			if (inEnv > kTailFloor)
				tailGate = tailGate <= 0.f ? 1.f : tailGate + (1.f - tailGate) * gateAtk;
			else {
				tailGate *= gateRel;
				if (tailGate < 1e-4f) {
					tailGate = 0.f;
					resetFilter();
				}
			}
			y *= tailGate;
		}
		if (kind != FK_OFF) {
			y *= trim;
			if (flushing) {
				flushGain -= 200.f / sampleRate;
				if (flushGain <= 0.f) {
					flushGain = 0.f;
					flushing = false;
					resetFilter();
				}
			}
			else if (flushGain < 1.f)
				flushGain = std::min(1.f, flushGain + 200.f / sampleRate);
			if (flushGain < 1.f)
				y *= flushGain;
		}
		if (kind != FK_OFF && !std::isfinite(y)) {
			resetFilter();
			y = 0.f;
		}
		if (kindHit) {
			kindHit = false;
			kindFrom = filtWas;
			kindSeam = std::fabs(filtWas) > 1e-3f ? 1.f : 0.f;
		}
		if (kindSeam > 0.f) {  // from where the old one stood to the new one, 4 ms (the new one's own start too)
			y += kindSeam * kindSeam * (3.f - 2.f * kindSeam) * (kindFrom - y);
			kindSeam -= 250.f / sampleRate;
		}
		filtWas = y;
		y = dirty(true, y);  // (29/12)
		if (bitsOn)
			y = bits.process(y, bitsCtl);
		if (crushOn)
			y = crush.process(y, crushCtl);
		if (eqOn) {
			lowS += lowCoef * (y - lowS);
			highS += highCoef * (y - highS);
			y += (lowGain - 1.f) * lowS + (highGain - 1.f) * (y - highS);
		}
		const float raw = y;
		if (ampOn) {
			switch (stage) {
				case AMP_ATTACK:
					amp += atkInc;
					if (amp >= 1.f) {
						amp = 1.f;
						stage = AMP_HOLD;
					}
					break;
				case AMP_HOLD:
					if (!holdFree && --holdLeft <= 0)
						stage = AMP_DECAY;
					break;
				default: amp *= decCoef; break;
			}
			y *= amp;
		}
		y *= velGain;
		if (choking) {
			choke -= 200.f / sampleRate;
			if (choke <= 0.f)
				choke = 0.f;
			y *= choke;
		}
		const float gain = (ampOn ? amp : 1.f) * velGain * (choking ? choke : 1.f);
		if (seamHit) {
			seamHit = false;
			// The voice rings on under the new gain, or it started again: the nearer.
			const float was = gainWas * levelWas;
			if (gain != was)
				seam += was * rawWas - (std::fabs(raw) < std::fabs(raw - rawWas) ? 0.f : gain * rawWas);
			levelWas = 1.f;
		}
		gainWas = gain;
		rawWas = raw;
		if (seam != 0.f) {
			y += seam;
			seam = std::fabs(seam) > 1e-5f ? seam * seamK : 0.f;
		}
		return y;
	}
};

// --- the master bus ----------------------------------------------------------------------
struct MasterBus {
	// (2026-11-05, son) lib::Delay and lib::Reverb with their settings
	// (SpaceDetail.hpp: the same code, identical at rest), set by setDetail().
	spacefx::Delay echo;
	spacefx::Reverb verb;
	spacefx::EchoDetail echoDetail;
	spacefx::ReverbDetail verbDetail;
	float detailAt[kSpaceDetails] = {-1.f, -1.f, -1.f, -1.f, -1.f};
	lib::MasterFx glue;
	/// (2026-11-05, sound batch) The glue's detail (foret/Dynamics.hpp): set,
	/// core::dyn's glue in place of the one-knob compressor; null = as before.
	const core::dyn::GlueSet* glueDetail = nullptr;
	core::dyn::Glue glueDyn;
	float glueDynSr = 0.f;
	float glueMkAt = -1.f, glueMk = 1.f;  // (lot 0812E voix) GLUE's make-up, kept
	core::DuckGain duckLaw;               // (lot22) FX Duck
	virusb::Saturation tapeL, tapeR;
	virusb::SatControl tapeCtl;
	float tapeAt = -1.f, tapeIn = 1.f, tapeOut = 1.f, tapeLp = 1.f, tapeL1 = 0.f, tapeR1 = 0.f;
	float eToneAt = -2.f, eCoef = 1.f, vToneAt = -2.f, vCoef = 1.f;
	bool eHigh = false, vHigh = false;
	float eL1 = 0.f, eR1 = 0.f, v1 = 0.f;
	float sampleRate = 0.f;
	bool echoRun = false, verbRun = false;
	int echoIdle = 0, verbIdle = 0;
	float lastEchoL = 0.f, lastEchoR = 0.f;  // the returns of the last sample (tests, meters)
	float lastVerbL = 0.f, lastVerbR = 0.f;

	/// (2026-11-17, crash test) E.Fbk: as before up to 70 % (every kit sits
	/// under it), gentler above: 20 s of tail at the top before, about 6 now.
	static float echoFbkLaw(float k) {
		k = k < 0.f ? 0.f : (k > 1.f ? 1.f : k);
		return k <= 0.7f ? k : 0.7f + 0.6f * (k - 0.7f);
	}
	/// Allocates: from a constructor, never from the audio thread.
	void allocate(float rate = 48000.f) {
		const int n = static_cast<int>(kEchoSeconds * std::max(8000.f, rate)) + 4;
		if (int(echo.left.size()) == n) return;
		echo = {};
		echo.allocate(n);
	}
	void setSampleRate(float sr) {
		if (sr == sampleRate || sr <= 0.f)
			return;
		sampleRate = sr;
		verb.setSampleRate(sr);
		eToneAt = vToneAt = -2.f;
		tapeAt = -1.f;
	}
	/// (2026-11-05, son) MACHINE 6/6 ECHO+RVB: the knobs (kSpaceDetails, 0..1) to the settings.
	void setDetail(const float* k) {
		if (!k)
			return;
		bool same = true;
		for (int i = 0; i < kSpaceDetails; i++)
			same = same && k[i] == detailAt[i];
		if (same)
			return;
		for (int i = 0; i < kSpaceDetails; i++)
			detailAt[i] = k[i];
		echoDetail.hiCutHz = spacefx::hiCutHz(k[SD_HICUT]);
		echoDetail.loCutHz = spacefx::loCutHz(k[SD_LOCUT]);
		echoDetail.pingPong = std::min(1.f, std::max(0.f, k[SD_PING]));
		verbDetail.preMs = spacefx::preMs(k[SD_PRE]);
		verbDetail.dampHz = spacefx::dampHz(k[SD_DAMP]);
		// At rest exactly the replica's numbers (the laws give 5999.99 Hz).
		if (k[SD_HICUT] == kSpaceRest[SD_HICUT])
			echoDetail.hiCutHz = 6000.f;
		if (k[SD_DAMP] == kSpaceRest[SD_DAMP])
			verbDetail.dampHz = 5000.f;
	}
	/// A tone: below the centre a low pass from 20 kHz down, above it a high pass from 20 Hz up.
	static void tone(float t, float sr, float& coef, bool& high) {
		float a = bipolar(t);
		high = a > 0.f;
		float hz = high ? 20.f * std::exp2(7.f * a) : 20000.f * std::exp2(8.f * a);
		coef = 1.f - std::exp(-2.f * lib::kPi * std::min(hz, 0.45f * sr) / sr);
	}
	static float toned(float x, float& s, float coef, bool high) {
		s += coef * (x - s);
		return high ? x - s : s;
	}

	/// The returns into `l` / `r` (volts), then the glue and the tape. `eL/eR`,
	/// `vL/vR`: what the tracks send; `sc`: the side chain (0..1); `bpm`: the
	/// tempo of FORET's time, for the echo; `returns`: a gain on both returns
	/// (a CUT of the rack's transitions closes them).
	void process(float& l, float& r, float eL, float eR, float vL, float vR, float sc, const float* params, float bpm, float returns = 1.f) {
		float sr = sampleRate > 0.f ? sampleRate : 48000.f;
		float duck = duckLaw.of(params[M_FX_DUCK], sc, sr) * returns;
		bool eIn = eL != 0.f || eR != 0.f;
		if (eIn) {
			echoRun = true;
			echoIdle = 0;
		}
		if (echoRun) {
			float t = params[M_ECHO_TONE];
			if (t != eToneAt) {
				eToneAt = t;
				tone(t, sr, eCoef, eHigh);
			}
			int i = clampInt(std::lround(params[M_ECHO_TIME]), 0, 8);
			float seconds = std::min(kEchoSeconds, kEchoTicks[i] * 60.f / (std::max(20.f, bpm) * 24.f));
			float oL, oR;
			echo.step(toned(eL, eL1, eCoef, eHigh), toned(eR, eR1, eCoef, eHigh), seconds, 0.95f * echoFbkLaw(params[M_ECHO_FBK]), sr, oL, oR, echoDetail);
			float g = params[M_ECHO_LEVEL] * duck;
			lastEchoL = oL * g;
			lastEchoR = oR * g;
			l += lastEchoL;
			r += lastEchoR;
			if (!eIn && std::fabs(oL) + std::fabs(oR) < 1e-4f) {
				if (++echoIdle > static_cast<int>((kEchoSeconds + 0.1f) * sr))
					echoRun = false;
			}
			else
				echoIdle = 0;
		}
		bool vIn = vL != 0.f || vR != 0.f;
		if (vIn) {
			verbRun = true;
			verbIdle = 0;
		}
		if (verbRun) {
			float t = params[M_VERB_TONE];
			if (t != vToneAt) {
				vToneAt = t;
				tone(t, sr, vCoef, vHigh);
			}
			float t60 = 0.3f * std::exp2(5.f * params[M_VERB_SIZE]);
			float oL, oR;
			verb.step(toned(0.5f * (vL + vR), v1, vCoef, vHigh), t60, sr, oL, oR, verbDetail);
			float g = 0.5f * params[M_VERB_LEVEL] * duck;
			lastVerbL = oL * g;
			lastVerbR = oR * g;
			l += lastVerbL;
			r += lastVerbR;
			if (!vIn && std::fabs(oL) + std::fabs(oR) < 1e-4f) {
				if (++verbIdle > static_cast<int>(0.5f * sr))
					verbRun = false;
			}
			else
				verbIdle = 0;
		}
		float gl = params[M_GLUE];
		if (glueDetail) {
			if (glueDynSr != sr) {
				glueDynSr = sr;
				glueDyn.setSampleRate(sr);
			}
			glueDyn.process(*glueDetail, l, r);
		}
		else if (gl > 0.f) {
			glue.step(l, r, lib::MFX_COMPRESSOR, 0.5f * gl, 0.75f * gl, 0.3f * gl, sr);
			// (2026-11-17, crash test) Past 30 % the knob took the level down
			// (-6.5 LU from 30 % to the top): made up there, nothing below.
			if (gl > 0.3f) {
				if (gl != glueMkAt) {  // (lot 0812E voix) once per move of GLUE
					glueMkAt = gl;
					glueMk = std::pow(10.f, 6.5f * (gl - 0.3f) / 0.7f / 20.f);
				}
				const float mk = glueMk;
				l *= mk;
				r *= mk;
			}
		}
		float tp = params[M_TAPE];
		if (tp > 0.f) {
			if (tp != tapeAt) {
				tapeAt = tp;
				tapeCtl.set(virusb::SAT_SOFT, tp, 100.f, 1.f / sr);
				tapeIn = 1.f + 2.f * tp;
				// (v10) Past 60 % (the most a factory kit has) colour, not level
				// (+6.2 LU at the top before).
				tapeOut = (tp > 0.6f ? std::pow(10.f, -8.f * (tp - 0.6f) / 20.f) : 1.f) / softPeak(tapeCtl, tapeIn);
				tapeLp = 1.f - std::exp(-2.f * lib::kPi * std::min(20000.f * std::exp2(-1.3f * tp), 0.45f * sr) / sr);
			}
			// The bus in volts, the curve in units of 5 V. (2026-11-05, son)
			// Core's "Analog character": the curve at twice the rate, a hint of
			// asymmetry.
			bool analog = core::analogOn();
			tapeCtl.setAnalog(analog, analog ? core::kAsym : 0.f);
			float yl = 5.f * tapeL.process(0.2f * l * tapeIn, tapeCtl) * tapeOut;
			float yr = 5.f * tapeR.process(0.2f * r * tapeIn, tapeCtl) * tapeOut;
			tapeL1 += tapeLp * (yl - tapeL1);
			tapeR1 += tapeLp * (yr - tapeR1);
			l = tapeL1;
			r = tapeR1;
		}
	}
};

}  // namespace foret
