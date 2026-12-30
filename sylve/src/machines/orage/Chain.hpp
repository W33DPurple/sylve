#pragma once
// ORAGE — the chain: the 48 effects, each around an engine of ours or a few
// lines of its own, in six stages (one a family) in a fixed order, then the
// intensity macro, the space, the limiter. Pure C++17, no Rack header.
//
// The borrowed engines are copies, unchanged, of the replicas' own plugins
// (see ../README.txt); an effect only gives them their knobs and mixes what
// they give with the dry signal by its amount:
//   LP, HP, SMILE, WAH   qpas::Channel        (QPAS, Make Noise)
//   SCREAM               polivcf::Engine x 2  (Black Polivoks VCF)
//   PHASER               p90::Engine          (MXR Phase 90, EFFECTS)
//   DRIVE                drivefx::Screamer x2 (Tube Screamer, DRIVEFX)
//   FUZZ                 drivefx::Rat x 2     (ProCo RAT, DRIVEFX)
//   GLITCH               databender::Engine   (Data Bender)
//   DUB                  re201::Engine        (Roland RE-201 Space Echo)
//   SPRING               re201::SpringLine x3 (its spring tank)
//   REVERB, FREEZE, SHIMMER, WASH, ROOM  lex224::Engine (Lexicon 224)
// With an amount of 1 and a mix of 1 an effect gives exactly what its engine
// gives (tests/test_orage.cpp checks it sample for sample).
//
// Nothing here allocates once setSampleRate() has run.
#include "../../core/FastMath.hpp"  // (r4 perf) round / lround without the library call (to the bit)
#include "Fx.hpp"
#include "../../core/Shared.hpp"  // (lot2012 mesure) core::meter: GAP and the gater in the rack's bar
#include "Params.hpp"
#include "databender/Engine.hpp"
#include "drivefx/Rat.hpp"
#include "drivefx/Screamer.hpp"
#include "effects/Phaser.hpp"
#include "lexicon224/Reverb224.hpp"
#include "../racine/polivoks/Polivoks.hpp"  // one copy of the Polivoks (racine/polivoks)
#include "qpas/Qpas.hpp"
#include "spaceecho/SpaceEcho.hpp"
#include "../clairiere/Strip.hpp"  // the isolator of Core's console: KILL LO / MID / HI
#include "OldBar.hpp"  // (lot 6, effets) the bar before, under a kill
#include "../insert/sons3/Spectral.hpp"  // (lot 6, effets) FREEZE at SPECTRUM
#include "Risers2.hpp"  // (SONS4) SHEPARD, WHOOSH, SIREN
#include "Risers3.hpp"  // (lot 23) NOISE UP, PITCH UP, ROLL, REVCYM, IMPACT in layers

#include <cstring>  // (corr console, A7) memset
#include <memory>

namespace orage {

/// What the chain is told about time at each sample.
struct Clock {
	float sr = 48000.f;
	float spt = 1000.f;      // samples per tick (24 ppqn)
	float swing = 0.f;
	bool swing8 = false;     // (lot2012 orage2) Core's swing in eighths (Shift + SWING)
	bool tickNow = false;    // a tick starts at this sample
	int64_t tick = 0;        // the last tick that started
	double pos = 0.0;        // ticks, with the fraction since the last one
	int root = 0;            // of Core's mood, 0 = C
	float sc = 0.f;          // the SC/CLK jack
	bool scConnected = false;
	float scBus = 0.f;       // the side-chain bus (core/Sidechain.hpp): the kick's envelope, 0..1
	bool busLive = false;    // somebody publishes on it
	const int* degrees = nullptr;  // (lot 9) Core's scale, semitones over the root (COMB in the scale)
	int degreeCount = 0;
};

/// The order of the six stages (G_ORDER).
constexpr int kOrder[kOrders][kFamilies] = {
	{F_FILTER, F_CUT, F_REPEAT, F_DESTROY, F_RISER, F_SPACE},
	{F_REPEAT, F_FILTER, F_CUT, F_DESTROY, F_RISER, F_SPACE},
	{F_FILTER, F_CUT, F_REPEAT, F_RISER, F_SPACE, F_DESTROY},
};

/// The repeat rates in ticks.
constexpr int kRptTicks[4] = {24, 12, 6, 3};
constexpr int kStutterTicks[5] = {24, 12, 6, 3, 2};

/// A riser, an impact, a sub drop: a voice of its own.
struct RiserVoice {
	bool on = false;
	bool external = false;    // a rack transition gives the progress
	double start = 0.0, land = 1.0;  // ticks
	int64_t startTick = 0;
	float ext = 0.f;          // progress from outside
	float t = 0.f;            // seconds since the start (one-shots)
	float fade = 1.f;         // the landing: 1 -> 0 over the last 2 ms
	float phase[4] = {};
	Saw saw[3];
	Svf f[2], f2[2];
	Noise n1{0x9E3779B9u}, n2{0x7F4A7C15u};
	bool stopping = false;    // let go: out over 3 ms
	float gain = 1.f;         // a one-shot: how loud (a transition's amount)
	float hit = 0.f;          // ROLL: the envelope of the last hit
	float hitTone = 0.f;
	RiserExtra x;             // (SONS4) SHEPARD, WHOOSH, SIREN (Risers2.hpp)
	RiserLayers y;            // (lot 23) the layers of the others (Risers3.hpp)
	// (2026-11-18, fix2) REVCYM: siren or cymbal is fixed when the voice starts
	// (a KIND turned through CYMBAL while the siren is held no longer kills it);
	// sirenKind: the last siren KIND seen, played while the switch is on CYMBAL.
	bool siren = false;
	int sirenKind = 1;
	float progress(const Clock& c) const {
		if (external)
			return clampf(ext, 0.f, 1.f);
		double len = land - start;
		return len > 0.0 ? clampf(static_cast<float>((c.pos - start) / len), 0.f, 1.f) : 1.f;
	}
};

struct SpaceTail {
	float peak = 0.f;
	int quiet = 0;  // samples below the threshold
};

struct Chain {
	// --- what the surface sets -------------------------------------------------
	const float* knob = nullptr;     // the module's params (P_COUNT)
	float amount[kEffects] = {};     // 0..1, this sample
	// (corr console, A7) SCREAM's filter at the release (see the stage)
	static constexpr int kScrRing = 512;
	float scrRing[kScrRing] = {};
	int scrW = 0;
	float scrA = 0.f;
	bool scrFrozen = false;
	// (lot2012 orage) VOWEL's formants at the release, as SCREAM's filter
	float vowRing[kScrRing] = {};
	int vowW = 0;
	float vowA = 0.f;
	bool vowFrozen = false;
	bool famOn[kFamilies] = {true, true, true, true, true, true};
	float macro = 0.f;               // the intensity of the strip with nothing held
	int repeatOwner = -1;            // the repeat effect that has the buffer
	int rollTicks = 0;               // > 0: Repeat held, a roll at that rate (the repeat buffer)
	float rollAmount = 0.f;          // its envelope
	bool freezeGrab = false;         // FREEZE: its input is open
	// (2026-11-05, live) COLOR: the DJ filter of Note's encoder 6, -1 (low-pass)
	// .. +1 (high-pass); 0 = the wire (the stage does not run). ceilingMax: an
	// ECORCE follows ORAGE on Core's master (MasterInsert::ownerPost): it does
	// the limiting, ORAGE's ceiling goes to its top and the soft knee is off.
	float color = 0.f;
	bool ceilingMax = false;
	// (2026-11-12, final) ORAGE is Core's master insert: SEND is not heard there
	// (only what ORAGE adds would leave the set silent).
	bool noSend = false;
	// (2026-11-05, son) The character of the five 224s (FX 5/5), as the surface
	// reads G_LEX_BASS, G_LEX_DIFF, G_LEX_MOD (their rest: the sound of before).
	float lexBass = 0.5f, lexDiff = kLexDiffRest;
	int lexMod = 2;
	// --- state -------------------------------------------------------------------
	bool running[kEffects] = {};
	// (v6 textures) SCREAM and FUZZ came in at once (their wet's edges a click on a
	// held chord): their mix fades in over kWetIn seconds after they start
	// (autoLevel on: off, the engines bit for bit).
	float wetIn[kEffects] = {};
	static constexpr float kWetIn = 0.012f;
	float sr = 48000.f;

	// Engines (the big ones on the heap, made once).
	qpas::Channel qLp, qHp, qSmile, qWah;
	qpas::Channel qColor;  // (2026-11-05) COLOR, the same QPAS as LP and HP
	bool colorOn = false;
	polivcf::Engine scream[2];
	p90::Engine phaser;
	drivefx::Screamer drive[2];
	drivefx::Rat fuzz[2];
	std::unique_ptr<databender::Engine> glitch;
	std::unique_ptr<re201::Engine> dub;
	std::unique_ptr<re201::SpringLine> springs[3];
	std::unique_ptr<lex224::Engine> rvb, frz, shm, wash, room;

	// Of its own.
	Line comb[2];
	OnePole combDamp[2];
	Svf vowel[2][3];
	int vowelCount = 0;
	// (lot 9, orage2) Cmb Tune: the note in the scale (glided over 8 ms: no step), the third and
	// the fifth of its chord. Phs Flng: two copies of the tape, one that drifts away and comes
	// back over the other. Rev Kind SCRUB: two grains. Ts Kind VINYL: the needle. Spr Hit.
	Line comb2[2][2];
	OnePole comb2Damp[2][2];
	float combSt[3] = {-1.f, -1.f, -1.f}, combGlide = 0.01f;
	bool combChord = false;
	Line flange[2];
	float flangePh = 0.f;
	bool flangeOn = false;
	struct Grain {
		double at = 0.0, dir = 1.0;
		float age = 1.f;
	} grain[2];
	int grainNext = 0, grainLeft = 0, scrubIn = 0;
	bool scrubOn = false;
	OnePole stopTone[2];
	float springA = 0.f, springHit = 0.f;
	Noise knock{0x3C6EF35Fu};
	// KILL LO / MID / HI: the isolator of Core's console (clairiere::Isolator,
	// two Linkwitz-Riley crossovers whose bands add up to an all-pass: a kill
	// is a real kill). It comes in over 10 ms when a kill starts and goes out
	// over 10 ms when the last one has stopped: no kill = the input untouched.
	clairiere::Isolator iso;
	int isoCount = 0;
	float isoFade = 0.f;  // 0 = dry (not run), 1 = the isolator
	OldBar old;  // (lot 6, effets) KL / KM / KH Old
	int oldTaken = 0;  // the Old whose length it holds
	// (lot 6, effets) FREEZE at SPECTRUM: the insert SPECTRAL's engine, held; its share, its release.
	std::unique_ptr<sons3::Spectral> spec;
	bool specFrz = false, specOn = false, lexOn = true;
	float specDose = 0.f, specRel = 0.f;
	OnePole specTone[2][2];
	Svf close1[2], close2[2];
	OnePole monoLp;
	float pumpDown = 1.f, pumpUp = 1.f;
	Glide pumpGain, gapGain, gateGain, silenceGain;
	float ringPh = 0.f;  // (lot 2512, machines) DOWNSMP's RING; ROOM's GATE
	float kickFast = 0.f, kickSlow = 0.f, kickHeld = 0.f, kickIn = 0.f;  // (lot 23) PUMP: a kick in what enters
	OnePole kickLp;
	float gateFast = 0.f, gateSlow = 0.f, gateHeld = 0.f, gateLen = 1.f, roomGate = 0.f;
	float scEnv = 0.f;
	// The repeat buffer: what enters the repeat stage, always written.
	std::vector<float> ringL, ringR;
	int64_t ringMask = 0, w = 0;
	struct Repeat {
		bool armed = false, playing = false;
		int owner = -1, rate = 6;
		int64_t sliceStart = 0, startTick = 0;
		double readPos = 0.0, fadeFrom = 0.0;
		int fadeLeft = 0, count = 0;
		float gate = 1.f;
		double lastDue = 0.0;
		// (2026-11-19, reana3) SHUFFLE of the four RPT pads (their third
		// control, empty before: 0 = the repeat of before, sample for sample).
		// home = the first slice; rev = this slice read backwards; sliceLen
		// its samples; fadeDir the way the slice crossfaded out was read.
		int64_t home = 0;
		bool rev = false;
		double sliceLen = 0.0, fadeDir = 1.0;
		float stutG = 1.f;  // (corr2 console, A16) STUTTER's level as its slices shorten, glided
		// Another repeat takes over: the dose heard last, what is left of it, the old one going out.
		float last = 0.f, carry = 0.f;
		bool leaving = false;
	} rep;
	Noise shuf{0x5EED1E5u};  // (reana3) the draws of SHUFFLE
	double gaterDue = 0.0;
	int gaterStep = 0;
	// Destroy
	float holdL = 0.f, holdR = 0.f, dsPhase = 0.f;
	float crushPeak = 0.f, crushUp = 0.01f, crushDown = 1e-5f;  // (lot 23) CRUSH's full scale
	static float crushBits(float knob) { return lerpf(4.6f, 1.f, knob); }
	static float radioBits(float knob) { return lerpf(9.f, 2.5f, knob); }
	Line wow[2];
	float wowPhase = 0.f, flutPhase = 0.f;
	// (2026-11-05, son) The dry of DRIVE, FUZZ and WOW waits for their wet (the
	// oversamplers of the pedals: 34 samples at 4x, 31 at 2x; WOW: its 8 ms):
	// a pad dosed by the velocity mixed two copies apart, a comb (a flanger on
	// every press). The alignment comes in over 3 ms when the effect starts and
	// goes out over 3 ms after it (the stage runs until then): no jump.
	DryAlign alignDrive[2], alignFuzz[2], alignWow[2];
	int pedalLatency = 34;
	Noise crackle{0xC0FFEEu};
	float crackEnv = 0.f, crackFall = 0.7f, crackPan = 0.5f;
	OnePole wowLp[2], crackHp;
	std::vector<float> stopL, stopR;
	int64_t stopMask = 0, stopW = 0;
	double stopRead = 0.0;
	float stopT = 0.f;
	Svf radio[2];
	LowKeep keepWah, keepVowel, keepRadio;  // (lot 0812B basse) the low band of the dry kept under them
	LowKeep keepDrive, keepFuzz, keepPump;  // (lot 23) DRIVE and FUZZ took 5 to 6 dB off the kick, PUMP struck it itself
	// (lot 0812F finitions) LOW KEEP taken off (Select + the pad): a bit per
	// effect, kLowKeepFx's order (WAH, VOWEL, RADIO, DRIVE, FUZZ, PUMP); 0 = kept on all six.
	uint8_t lowKeepOff = 0;
	static constexpr float kPedalKeepHz = 150.f;  // the pedals turn the phase of what is left there
	static constexpr int kLowKeeps = 6;
	static constexpr int kLowKeepFx[kLowKeeps] = {E_WAH, E_VOWEL, E_RADIO, E_DRIVE, E_FUZZ, E_PUMP};
	/// The bit of `fx` in lowKeepOff, -1 = an effect without LOW KEEP.
	static int lowKeepBit(int fx) {
		for (int b = 0; b < kLowKeeps; b++)
			if (kLowKeepFx[b] == fx)
				return b;
		return -1;
	}
	bool lowKept(int fx) const {
		const int b = lowKeepBit(fx);
		return b >= 0 && !((lowKeepOff >> b) & 1u);
	}
	/// LOW KEEP of `fx` on or off; put back on, its filters start from silence.
	void setLowKeep(int fx, bool on) {
		const int b = lowKeepBit(fx);
		if (b < 0)
			return;
		if (on && ((lowKeepOff >> b) & 1u))
		{
			LowKeep* const keeps[kLowKeeps] = {&keepWah, &keepVowel, &keepRadio, &keepDrive, &keepFuzz, &keepPump};
			keeps[b]->reset();
		}
		lowKeepOff = static_cast<uint8_t>(on ? lowKeepOff & ~(1u << b) : lowKeepOff | (1u << b));
	}
	Noise hiss{0x51A5u};
	int glitchClock = 0;
	// Risers
	RiserVoice voice[8];  // E_NOISEUP .. E_REVCYM
	uint32_t riserSeed = 0x9E3779B9u;
	Svf sweep1[2], sweep2[2];
	DcBlock riserDc[2];
	// (2026-11-19, reana3) The Screamer's clipping is asymmetric: DRIVE held at
	// 100 % put 0.37 V of DC on the master (0.16 V at its default). Its wet goes
	// through a DC blocker (10 Hz) before the mix.
	DcBlock driveDc[2];
	DcBlock combDc[2];  // (reana3) the comb's loop gives the lows (and DC) 1 / (1 - fdbk): out before its level is taken back
	// Space
	EchoLine dlyL, dlyR;
	Glide dlyTime;
	Svf sendHp[5];  // (lot 23) what DELAY, SHIMMER, SPRING, ROOM (left, right) are sent: over 150 Hz (SHIMMER 220)
	static constexpr float kSpringLow = 600.f, kSpringHigh = 9000.f;
	OnePole dlyTone[2];
	// (2026-11-05, son) A high-pass in the loop: the lows no longer pile up at a
	// high feedback (the taps are read in Hermite: no dulling while the time glides).
	OnePole dlyLow[2];
	Shifter shifter;
	float shmFb = 0.f;
	Svf washHp[2];
	OnePole springTone[2];
	int dubClock = 0;
	SpaceTail tail[kPerFamily];
	// (2026-11-17, fix) TAILS and UNLATCH empty the space effect by effect: its
	// return fades (TAILS 30 ms, UNLATCH 1.5 s), then the effect is cleared
	// (start()) whether or not its dose has fallen yet (a dose let go by
	// UNLATCH takes longer than 30 ms: TAILS at the same instant left it on).
	float tailFade[kPerFamily] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
	float tailStep[kPerFamily] = {};  // > 0: fading
	// (2026-11-17, fix) The guard of SHIMMER's loop: the rms of the plate's
	// output; above kShmGuard the octave fed back is ridden down.
	float shmEnv = 0.f;
	float dubEnv = 0.f;  // (2026-11-18, fix2) DUB's loop guard
	float rackDim = 0.f, rackDimS = 0.f, rackDimK = 0.001f;  // (fix2) the rack's ENERGY under 0
	static constexpr float kRackDimMax = 0.292f;  // -3 dB
	// (2026-11-17, fix) DRIVE, FUZZ, SCREAM held: their wet brought back near
	// the level of the dry (the drive kept, not the jump of volume).
	// The two are heard through a first-order pre-emphasis (the top lifted as
	// the ear and LUFS weigh it: a resonance is louder than its volts say).
#ifndef AUTOGAIN_MIN
#define AUTOGAIN_MIN 0.03125f
#endif
	struct AutoGain {
		float eD = 0.f, eW = 0.f, pD = 0.f, pW = 0.f;
		// (2026-11-18, fix2) kAgMin 1/32 (was 1/8, -18 dB: SCREAM at its
		// default asked for more and stayed +6.8 dB over the dry).
		static constexpr float kAgMin = AUTOGAIN_MIN;
		// (lot 23) From its start, the mean of all it has heard until that is 250 ms long: right
		// from the first milliseconds. (It started from nothing at the pace of 250 ms, or for SCREAM
		// and FUZZ kept what the first 20 ms said: the first beat came out 2 to 6 dB too loud.)
		static constexpr float kFirst = 0.004f;
		float run = kFirst;
		float pre = 0.6f;  // what it leaves out of the lows; the repeats hear them (a kick said 32 times)
		void reset() {
			eD = eW = pD = pW = 0.f;
			run = kFirst;
		}
		/// The gain for the wet, from the dry and the wet of this sample.
		/// (lot 23) `share` of the difference taken back (all of it: the resonances, the repeats).
		float step(float dl, float dr, float wl, float wr, float k, float share = kAutoGainShare) {
			if (run > k) {
				k = run;
				run = run / (1.f + run);
			}
			float d = 0.5f * (dl + dr), w = 0.5f * (wl + wr);
			float hd = d - pre * pD, hw = w - pre * pW;
			pD = d;
			pW = w;
			eD += (hd * hd - eD) * k;
			eW += (hw * hw - eW) * k;
			// (lot 0812E) core/FastMathD.hpp: the library's float, 75 -> 10 ns
			float g = fastd::powF((eD + 1e-6f) / (eW + 1e-6f), 0.5f * share);
			return g < kAgMin ? kAgMin : (g > 4.f ? 4.f : g);
		}
	};
#ifndef ORAGE_SHM_FB_MAX
#define ORAGE_SHM_FB_MAX 0.6f
#endif
	/// (2026-11-17, fix) The octave fed back at Shm Fdbk 100 %, by Shm Time:
	/// 0.6 (as before) up to Shm Time 60 % (its default), then less as the plate
	/// grows longer. Measured latched, every other setting at full, nothing fed:
	/// 0.6 died out at Shm Time 60 % and ran away at 80 %; 0.4 died out at 80 %,
	/// hung at 90 % and ran away at 100 %; 0.25 died out at 100 % (-77 dBFS in 40 s).
	static float shmFbMax(float time) {
		static const float kAt[4] = {0.6f, 0.8f, 0.9f, 1.f};
		static const float kFb[4] = {ORAGE_SHM_FB_MAX, 0.36f, 0.3f, 0.22f};
		if (time <= kAt[0])
			return kFb[0];
		for (int i = 1; i < 4; i++)
			if (time <= kAt[i])
				return kFb[i - 1] + (kFb[i] - kFb[i - 1]) * (time - kAt[i - 1]) / (kAt[i] - kAt[i - 1]);
		return kFb[3];
	}
#ifndef ORAGE_DUB_MAX
#define ORAGE_DUB_MAX 0.22f  // measured: 0.25 fell 9 dB in 40 s with nothing fed, 0.24 18 dB (0.27: rose); (fix2) 0.22: -60 dBFS in 33 s
#endif
	static constexpr float kShmGuard = 1.5f;              // V rms of the plate
	static constexpr float kShmFbClamp = 2.f;
	static constexpr float kDubMax = ORAGE_DUB_MAX;       // INTENSITY of DUB's RE-201 at the top
#ifndef ORAGE_SCREAM_LOW_DB
#define ORAGE_SCREAM_LOW_DB 9.f
#endif
	static constexpr float kScreamLow = ORAGE_SCREAM_LOW_DB * 0.11512925f;  // dB -> ln
#ifndef ORAGE_MACRO_MAKEUP_DB
#define ORAGE_MACRO_MAKEUP_DB 3.5f
#endif
	static constexpr float kMacroMakeup = ORAGE_MACRO_MAKEUP_DB * 0.11512925f;  // dB -> ln
#ifndef ORAGE_DUB_GUARD
#define ORAGE_DUB_GUARD 0.5f
#endif
	static constexpr float kDubGuard = ORAGE_DUB_GUARD;   // V rms in DUB's loop
#ifndef ORAGE_COLOR_LPQ
#define ORAGE_COLOR_LPQ 0.1f
#endif
	static constexpr float kColorLpQ = ORAGE_COLOR_LPQ;
	// (lot2012 orage2) Levels measured held alone against the dry (a drum loop
	// and a pad at 2 V RMS, dose 50 and 100 %), brought within 1.5 dB of it
	// (autoLevel only: the engines bit for bit without it).
#ifndef ORAGE_SCR_MAKEUP
#define ORAGE_SCR_MAKEUP 1.28f  // SCREAM -2.6 dB: +2.1 dB on its wet
#endif
#ifndef ORAGE_VOW_WET
#define ORAGE_VOW_WET 0.6f  // VOWEL -2.5 dB: its formants 0.5 -> 0.6
#endif
#ifndef ORAGE_SML_TRIM
#define ORAGE_SML_TRIM 0.86f
#endif
#ifndef ORAGE_RADIO_MAKEUP
#define ORAGE_RADIO_MAKEUP 0.95f  // RADIO -3.3 dB at 100 % (reviewed; here -0.6 to +0.8): +0.5 dB after its auto gain
#endif
#ifndef ORAGE_WAH_TRIM
#define ORAGE_WAH_TRIM 0.68f  // WAH: its auto gain brings the band to the dry, the low end kept comes on top: -2.5 dB
#endif
#ifndef ORAGE_PHS_MAKEUP
#define ORAGE_PHS_MAKEUP 1.06f  // PHASE 90: what its auto gain leaves (-0.6 to -1.2 dB): +0.5 dB
#endif
#ifndef ORAGE_SPACE_DUCK
#define ORAGE_SPACE_DUCK 0.25f  // REVERB / DUB / FREEZE held: the dry down by 25 % x dose
#endif
#ifndef ORAGE_RVB_PAD
#define ORAGE_RVB_PAD 0.8f  // REVERB +2.6 dB at 100 %: the pad's send (not TENSION's)
#endif
#ifndef ORAGE_DUB_TRIM
#define ORAGE_DUB_TRIM 0.8f  // DUB +3.0 dB
#endif
#ifndef ORAGE_SPEC_TRIM
#define ORAGE_SPEC_TRIM 0.9f  // (lot 6, effets) FREEZE at SPECTRUM: 3.0 dB under what plays, held still (the hall of 1/8: 5.7 under at 3 s, 9.8 at 6 s)
#endif
#ifndef ORAGE_FRZ_TRIM
#define ORAGE_FRZ_TRIM 0.85f  // FREEZE +2.1 dB
#endif
#ifndef ORAGE_SPR_HIT
#define ORAGE_SPR_HIT 3.f  // (lot 9) Spr Hit: volts into the tank
#endif
	static constexpr float kAutoGainShare = 0.85f;  // 85 % of the difference taken back (24 dB -> 3.6 dB)
	AutoGain agDrive, agFuzz, agScream, agLp;
	AutoGain agComb;   // (2026-11-19, reana3) COMB held: -7.0 dB at its default, -13.6 at 100 %
	AutoGain agRadio;  // (2026-11-19, reana3) RADIO held: -12.2 dB at its default, -14.4 at 100 %
	// (lot2012 orage2) PHASE 90 held: -2.0 dB at 50 %, -3.8 at 100 % (its notches);
	// WAH: -2.4 dB at 50 %, +2.5 at 100 % (the band swept further up). Both back
	// near the dry, as COMB.
	AutoGain agPhaser, agWah;
	// (lot 23) RPT and STUTTER: a slice with the kick said 8 to 32 times a bar came out 2 to 6 dB
	// over the music. HP and SMILE: their resonance, 5 dB over the dry at the top of its knob.
	AutoGain agRpt, agHp, agSmile;
	// (v6) TENSION 0 -> 1 still took 6 dB off a mix with a kick (its high-pass up to
	// 320 Hz): a slow catch-up of what it takes away, up to +4 dB at the top
	// (+4 dB x TENSION), never down: raising the tension no longer lowers ORAGE.
	AutoGain agMacro;
	static constexpr float kMacroCatchDb = 4.f;
	bool autoLevel = true;  // false: the borrowed engines bit for bit (tests)
	float agK = 0.f;
	// Macro
	Svf macroHp[2];
	Limiter limiter;
	float macroSend[2] = {};
	// What the panel shows: the riser's progress.
	float riserShown = 0.f;
	// What PUMP takes away now, 0..1 (CV OUT "PMP/DUCK"): nothing heard.
	float pumpShown = 0.f;

	Chain() {
		glitch = std::make_unique<databender::Engine>();
		dub = std::make_unique<re201::Engine>();
		for (auto& s : springs)
			s = std::make_unique<re201::SpringLine>();
		rvb = std::make_unique<lex224::Engine>();
		frz = std::make_unique<lex224::Engine>();
		shm = std::make_unique<lex224::Engine>();
		wash = std::make_unique<lex224::Engine>();
		room = std::make_unique<lex224::Engine>();
		spec = std::make_unique<sons3::Spectral>();
		setSampleRate(48000.f);
	}

	/// Sizes every buffer: never call it while a sample is processed.
	void setSampleRate(float rate) {
		sr = rate;
		qLp.setSampleRate(sr);
		qHp.setSampleRate(sr);
		qSmile.setSampleRate(sr);
		qWah.setSampleRate(sr);
		qColor.setSampleRate(sr);
		for (auto& s : scream)
			s.setSampleRate(sr);
		phaser.setSampleRate(sr);
		for (int c = 0; c < 2; c++) {
			drive[c].setSampleRate(sr);
			fuzz[c].setSampleRate(sr);
			pedalLatency = drivefx::Oversampler::factorFor(sr) == 4 ? 34 : 31;
			comb[c].alloc(static_cast<int>(sr / 20.f));
			for (auto& more : comb2)
				more[c].alloc(static_cast<int>(sr / 20.f));
			flange[c].alloc(static_cast<int>(0.012f * sr));
			wow[c].alloc(static_cast<int>(0.05f * sr));
			alignDrive[c].alloc(64, sr);
			alignFuzz[c].alloc(64, sr);
			alignWow[c].alloc(static_cast<int>(0.008f * sr) + 8, sr);
			dlyLow[c].set(110.f, sr);
			riserDc[c].set(sr);
			driveDc[c].set(sr);  // (reana3)
			combDc[c].set(sr);
		}
		glitch->setSampleRate(sr);
		dub->setSampleRate(sr);
		for (int i = 0; i < 3; i++)
			springs[i]->configure(re201::kSpringTime[i], sr, 0x1234567u + 0x1111111u * i);
		for (lex224::Engine* e : {rvb.get(), frz.get(), shm.get(), wash.get(), room.get()})
			e->setSampleRate(sr);
		old.setSampleRate(sr);
		spec->setSampleRate(sr);
		int64_t n = 1;
		while (n < static_cast<int64_t>(8.f * sr))
			n <<= 1;
		ringL.assign(static_cast<size_t>(n), 0.f);
		ringR.assign(static_cast<size_t>(n), 0.f);
		ringMask = n - 1;
		stopL.assign(static_cast<size_t>(n), 0.f);
		stopR.assign(static_cast<size_t>(n), 0.f);
		stopMask = n - 1;
		dlyL.alloc(static_cast<int>(3.f * sr));
		dlyR.alloc(static_cast<int>(3.f * sr));
		shifter.alloc(sr);
		monoLp.set(150.f, sr);
		crackHp.set(800.f, sr);
		keepDrive.hz = keepFuzz.hz = kPedalKeepHz;
		agRpt.pre = 0.1f;
		pumpGain.set(0.005f, sr);
		pumpDown = pumpGain.a;
		pumpGain.set(0.001f, sr);
		pumpUp = pumpGain.a;
		kickLp.set(120.f, sr);
		gapGain.set(0.002f, sr);
		gateGain.set(0.0015f, sr);
		silenceGain.set(0.001f, sr);
		dlyTime.set(0.05f, sr);
		for (int i = 0; i < 5; i++)
			sendHp[i].set(i == 1 ? 220.f : 150.f, 0.7071f, sr);
		limiter.set(sr);
		agK = 1.f - std::exp(-1.f / (0.25f * sr));
		combGlide = 1.f - std::exp(-1.f / (0.008f * sr));
		crushUp = 1.f - std::exp(-1.f / (0.01f * sr));
		crushDown = 1.f - std::exp(-1.f / (1.5f * sr));
		rackDimK = 1.f - std::exp(-1.f / (0.05f * sr));
		reset();
	}

	/// Silence everywhere, nothing running.
	void reset() {
		for (int e = 0; e < kEffects; e++)
			running[e] = false;
		for (RiserVoice& v : voice)
			v.on = false;
		limiter.reset();
		rep = Repeat();
		for (int i = 0; i < kPerFamily; i++) {
			tailFade[i] = 1.f;
			tailStep[i] = 0.f;
		}
	}
	/// (2026-11-12, final) BYPASS reached: nothing left that would come back
	/// when it goes off (tails, a roll, a riser, the kills fading). Every effect
	/// starts clean the next time it is played (start()).
	void empty() {
		reset();
		isoFade = 0.f;
		old.reset();
		rollAmount = 0.f;
		colorOn = false;  // COLOR's filter starts clean too
		for (SpaceTail& t : tail)
			t = SpaceTail();
	}

	float k(int effect, int control) const { return knob ? knob[fxParam(effect, control)] : kFx[effect].p[control].def; }
	int ks(int effect, int control) const { return static_cast<int>(core::fast::lroundExact(k(effect, control))); }
	float g(int id) const { return knob ? knob[id] : paramRange(id).def; }
	float famLev[kFamilies] = {};  // the level heard: over 5 ms to the one asked (a family muted, in solo, dosed on the pads)
	bool famLevSet = false;        // false: the chain was a wire, no glide
	float level(int family) {
		const float to = famOn[family] ? g(G_LEVEL + family) : 0.f;
		float& v = famLev[family];
		if (v != to) {
			const float step = 200.f / sr;
			v = v < to ? std::min(to, v + step) : std::max(to, v - step);
		}
		return v;
	}
	bool sendOnly() const { return !noSend && g(G_SEND) > 0.5f; }

	/// Something is running: the chain must process (otherwise it is a wire).
	bool active() const {
		if (macro > 0.f || limiter.gain < 1.f || rollAmount > 0.f || rep.playing || isoFade > 0.f || color != 0.f)
			return true;
		if (alignDrive[0].live || alignFuzz[0].live || alignWow[0].live)
			return true;
		for (int e = 0; e < kEffects; e++)
			if (running[e] || amount[e] > 0.f)
				return true;
		return false;
	}

	/// The input of the repeat stage when the chain is a wire, so that REVERSE
	/// finds the last beat the moment it is pressed.
	void idle(float l, float r) {
		famLevSet = false;
		writeRing(l, r);
		old.idle(l, r);
	}
	void writeRing(float l, float r) {
		ringL[static_cast<size_t>(w & ringMask)] = l;
		ringR[static_cast<size_t>(w & ringMask)] = r;
		w++;
	}
	float ringAt(const std::vector<float>& b, double abs) const {
		int64_t i = static_cast<int64_t>(std::floor(abs));
		float f = static_cast<float>(abs - static_cast<double>(i));
		float a = b[static_cast<size_t>(i & ringMask)], c = b[static_cast<size_t>((i + 1) & ringMask)];
		return a + (c - a) * f;
	}

	/// A riser starts: its landing on the downbeat `land` (ticks).
	void startRiser(int e, double startPos, double land, int64_t startTick) {
		RiserVoice& v = voice[e - E_NOISEUP];
		v = RiserVoice();
		riserSeed = riserSeed * 1664525u + 1013904223u;  // (lot 23) no two hits on the same noise
		v.n1 = Noise(riserSeed);
		v.n2 = Noise(riserSeed ^ 0x7F4A7C15u);
		v.on = true;
		v.start = startPos;
		v.land = land;
		v.startTick = startTick;
		if (siren(e)) {
			v.siren = true;
			v.sirenKind = ks(E_REVCYM, 3);
		}
		for (int c = 0; c < 2; c++) {
			v.f[c].reset();
			v.f2[c].reset();
		}
		running[e] = true;
		if (e == E_SWEEP)
			for (int c = 0; c < 2; c++) {
				sweep1[c].reset();
				sweep2[c].reset();
			}
	}
	/// A rack transition drives a riser by its progress.
	/// (r4, live) A riser the hand started runs on to its own downbeat: the
	/// transition leaves it alone (it used to start it again from the bottom,
	/// a jump in the middle of the rise, and its landing then cut it).
	void driveRiser(int e, float progress, const Clock& c) {
		RiserVoice& v = voice[e - E_NOISEUP];
		if (v.on && !v.external && !v.stopping)
			return;  // the hand's
		if (!v.on || !v.external) {
			startRiser(e, c.pos, c.pos + 1.0, c.tick);
			v.external = true;
		}
		v.ext = progress;
	}
	/// Out over 3 ms (no click), whatever it was doing.
	void stopRiser(int e) {
		RiserVoice& v = voice[e - E_NOISEUP];
		if (v.on)
			v.stopping = true;
	}
	bool riserOn(int e) const { return voice[e - E_NOISEUP].on; }
	/// The tails of the space stop now (30 ms).
	void cutTails() { fadeTails(~0u, 0.03f); }
	/// (2026-11-17, fix) The spaces of `mask` (bit i = E_REVERB + i) fade out
	/// over `seconds`, then are emptied; a faster fade asked meanwhile wins.
	void fadeTails(unsigned mask, float seconds) {
		float step = 1.f / std::max(1.f, seconds * sr);
		for (int i = 0; i < kPerFamily; i++)
			if (((mask >> i) & 1u) && running[E_REVERB + i] && step > tailStep[i])
				tailStep[i] = step;
	}
	bool tailsFading() const {
		for (float s : tailStep)
			if (s > 0.f)
				return true;
		return false;
	}

	// =========================================================================
	void process(float& l, float& r, const Clock& c) {
		float inL = l, inR = r;
		if (!famLevSet) {
			for (int f = 0; f < kFamilies; f++)
				famLev[f] = famOn[f] ? g(G_LEVEL + f) : 0.f;
			famLevSet = true;
		}
		colorStage(l, r);
		int order = clampi(static_cast<int>(core::fast::lroundExact(g(G_ORDER))), 0, kOrders - 1);
		for (int s = 0; s < kFamilies; s++) {
			switch (kOrder[order][s]) {
				case F_FILTER: filters(l, r, c); break;
				case F_CUT: cuts(l, r, c); break;
				case F_REPEAT: repeats(l, r, c); break;
				case F_DESTROY: destroy(l, r, c); break;
				case F_RISER: risers(l, r, c); break;
				case F_SPACE:
					macroStage(l, r);
					space(l, r, c);
					break;
				default: break;
			}
		}
		(void) inL;
		(void) inR;
		float ceiling = ceilingMax ? ceilingVolts(1.f) : ceilingVolts(g(G_CEILING));
		if (!ceilingMax) {
			l = softKnee(l, ceiling);
			r = softKnee(r, ceiling);
		}
		limiter.process(l, r, ceiling);
	}
	/// (2026-11-05) The last 3 dB under the ceiling bend softly (tanh): nothing
	/// changes below, a peak arrives rounded instead of grabbed in one sample.
	/// The hard limiter after it stays the net (and catches a NaN).
	static float softKnee(float x, float ceiling) {
		float knee = 0.7079f * ceiling, a = std::fabs(x);
		if (!(a > knee))
			return x;
		float room = ceiling - knee;
		float y = knee + room * std::tanh((a - knee) / room);
		return x < 0.f ? -y : y;
	}
	/// (2026-11-05) COLOR before the families: a low-pass closing to the left,
	/// a high-pass opening to the right (the QPAS of LP and HP), at 0 nothing runs.
	void colorStage(float& l, float& r) {
		if (color == 0.f) {
			colorOn = false;
			return;
		}
		if (!colorOn) {
			qColor.reset();
			colorOn = true;
		}
		float a = std::min(1.f, std::fabs(color));
		qpas::Controls ctl;
		ctl.freq = color < 0.f ? lerpf(1.f, 0.18f, std::pow(a, 0.7f)) : lerpf(0.f, 0.85f, std::pow(a, 0.7f));
		// (2026-11-17, fix) Less resonance on the low-pass side: full left, the bump
		// of its resonance on the lows made the master 3.8 dB louder than centre.
		// (2026-11-18, fix2) The high-pass side's resonance leaves over the last
		// fifth: its bump in the highs made 100 % louder than 90 % (-5.5 / -9.1 dB).
		float hpQ = 0.3f * std::min(1.f, (1.f - a) * 5.f);
		ctl.q = lerpf(qpas::kZeroQPosition, qpas::kZeroQPosition + (color < 0.f ? kColorLpQ : hpQ), a);
		ctl.level = qpas::kUnityLevel;
		qpas::Outputs o;
		qpasRun(qColor, ctl, l, r, o);
		float wgt = std::min(1.f, a * 8.f);
		l = mixIn(l, color < 0.f ? o.lp[0] : o.hp[0], wgt);
		r = mixIn(r, color < 0.f ? o.lp[1] : o.hp[1], wgt);
	}
	static int clampi(int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); }

	/// An effect with nothing to say any more stops; one coming in starts clean.
	bool engage(int e) {
		if (amount[e] > 0.f && !running[e]) {
			start(e);
			running[e] = true;
		}
		else if (amount[e] <= 0.f && running[e] && familyOf(e) != F_SPACE && familyOf(e) != F_RISER)
			running[e] = false;
		return running[e];
	}
	void start(int e) {
		if (e == E_SCREAM) {  // (corr console, A7) its filter's memory of the amount, from nothing
			std::memset(scrRing, 0, sizeof(scrRing));
			scrW = 0;
			scrA = 0.f;
			scrFrozen = false;
		}
		if (e >= E_REVERB && e < E_REVERB + kPerFamily) {
			tailFade[e - E_REVERB] = 1.f;
			tailStep[e - E_REVERB] = 0.f;
		}
		switch (e) {
			case E_LP: qLp.reset(); agLp.reset(); break;
			case E_HP: qHp.reset(); agHp.reset(); break;
			case E_SMILE: qSmile.reset(); agSmile.reset(); break;
			case E_WAH: qWah.reset(); keepWah.reset(); agWah.reset(); break;
			case E_SCREAM: scream[0].reset(); scream[1].reset(); agScream.reset(); wetIn[E_SCREAM] = 0.f; break;
			case E_PHASER: phaser.reset(); agPhaser.reset(); flangeOn = false; break;
			case E_COMB: combSt[0] = -1.f; combChord = false; comb[0].clear(); comb[1].clear(); combDamp[0].reset(); combDamp[1].reset(); agComb.reset(); combDc[0].reset(); combDc[1].reset(); break;
			case E_VOWEL:
				for (auto& ch : vowel)
					for (Svf& f : ch)
						f.reset();
				vowelCount = 0;
				keepVowel.reset();
				std::memset(vowRing, 0, sizeof(vowRing));  // (lot2012 orage)
				vowW = 0;
				vowA = 0.f;
				vowFrozen = false;
				break;
			case E_KILLLO: case E_KILLMID: case E_KILLHI:
				if (isoFade <= 0.f)
					iso.reset();  // (still fading out: it goes on, no click)
				isoCount = 0;
				break;
			case E_CLOSE:
				for (int i = 0; i < 2; i++) {
					close1[i].reset();
					close2[i].reset();
				}
				break;
			case E_SILENCE: silenceGain.v = 1.f; break;
			case E_GAP: gapGain.v = 1.f; break;
			case E_PUMP: pumpGain.v = 1.f; keepPump.reset(); kickFast = kickSlow = kickHeld = kickIn = 0.f; break;
			case E_GATER: gateGain.v = 1.f; break;
			case E_DRIVE: keepDrive.reset(); drive[0].reset(); drive[1].reset(); agDrive.reset(); driveDc[0].reset(); driveDc[1].reset(); break;
			case E_FUZZ: keepFuzz.reset(); fuzz[0].reset(); fuzz[1].reset(); agFuzz.reset(); wetIn[E_FUZZ] = 0.f; break;
			case E_CRUSH:  // its full scale: the peak of the last half second
				crushPeak = 0.f;
				for (int64_t n = static_cast<int64_t>(0.5f * sr); n > 0; n--)
					crushPeak = std::max(crushPeak, std::fabs(ringL[static_cast<size_t>((w - n) & ringMask)]));
				crushPeak *= 0.85f;
				break;
			case E_GLITCH: glitch->reset(); armGlitch(); break;
			case E_WOW:  // read 8 ms back: the lines begin with what has just played (the ring), not with a hole
				for (int ch = 0; ch < 2; ch++) {
					const std::vector<float>& ring = ch ? ringR : ringL;
					DryAlign& dry = alignWow[ch];
					const bool fresh = !dry.live;
					if (fresh) {
						dry.live = true;
						dry.mix = 0.f;
					}
					for (int n = static_cast<int>(0.014f * sr); n > 1; n--) {
						const float x = ring[static_cast<size_t>((w - n) & ringMask)];
						wow[ch].push(x);
						if (fresh) {
							dry.buf[static_cast<size_t>(dry.w)] = x;
							dry.w = (dry.w + 1) & dry.mask;
						}
					}
				}
				break;
			case E_TAPESTOP: stopRead = static_cast<double>(stopW); stopT = 0.f; stopTone[0].reset(); stopTone[1].reset(); break;
			case E_RADIO: radio[0].reset(); radio[1].reset(); agRadio.reset(); keepRadio.reset(); break;
			case E_REVERB: rvb->reset(); tail[0] = SpaceTail(); break;
			case E_DELAY:
				sendHp[0].reset();
				dlyL.clear();
				dlyR.clear();
				dlyTone[0].reset();
				dlyTone[1].reset();
				dlyLow[0].reset();
				dlyLow[1].reset();
				tail[1] = SpaceTail();
				break;
			case E_DUB: dub->reset(); dubEnv = 0.f; tail[2] = SpaceTail(); break;
			case E_FREEZE:
				frz->reset();
				tail[3] = SpaceTail();
				specFrz = ks(E_FREEZE, 0) == 3;  // (lot 6, effets)
				lexOn = !specFrz;
				specOn = false;
				if (specFrz)
					specStart();
				break;
			case E_SHIMMER: sendHp[1].reset(); shm->reset(); shifter.reset(); shmFb = 0.f; shmEnv = 0.f; tail[4] = SpaceTail(); break;
			case E_SPRING:
				for (auto& s : springs)
					s->clear();
				sendHp[2].reset();
				springA = springHit = 0.f;
				tail[5] = SpaceTail();
				break;
			case E_WASH: wash->reset(); washHp[0].reset(); washHp[1].reset(); tail[6] = SpaceTail(); break;
			case E_ROOM: sendHp[3].reset(); sendHp[4].reset(); room->reset(); tail[7] = SpaceTail(); gateFast = gateSlow = gateHeld = roomGate = 0.f; gateLen = 1.f; break;
			default: break;
		}
	}
	void armGlitch() {
		glitch->st.clockExt = true;
		glitch->st.bendOn = true;
		glitch->st.breakOn = true;
		glitch->st.micro = false;
		glitchClock = 0;
	}
	static float mixIn(float dry, float wet, float w) { return w >= 1.f ? wet : (w <= 0.f ? dry : dry + (wet - dry) * w); }

	// --- FILTERS ---------------------------------------------------------------
	void qpasRun(qpas::Channel& q, const qpas::Controls& ctl, float l, float r, qpas::Outputs& o) {
		qpas::Inputs in;
		in.inL = l;
		in.inR = r;
		in.inRPatched = true;
		q.process(ctl, in, o);
	}
	void filters(float& l, float& r, const Clock& c) {
		float lv = level(F_FILTER);
		if (lv <= 0.f) {
			for (int e = E_LP; e <= E_WAH; e++)
				running[e] = false;
			return;
		}
		qpas::Outputs o;
		if (engage(E_LP)) {
			float a = amount[E_LP];
			qpas::Controls ctl;
			ctl.freq = lerpf(1.f, lerpf(0.75f, 0.2f, k(E_LP, 0)), std::pow(a, 0.7f));
			ctl.q = lerpf(qpas::kZeroQPosition, qpas::kZeroQPosition + 0.7f * k(E_LP, 1), a);
			ctl.level = qpas::kUnityLevel + 0.1f * k(E_LP, 2);
			// (lot 23) Drive: the wave bent before the filter (the level alone was taken back by the
			// auto gain: the knob did nothing).
			const float dr = autoLevel ? k(E_LP, 2) * k(E_LP, 2) * a : 0.f, push = 1.f + 5.f * dr, in = std::min(1.f, 4.f * dr);
			const float xl = dr > 0.f ? l + in * (soft(push * l, 5.f) / std::sqrt(push) - l) : l;
			const float xr = dr > 0.f ? r + in * (soft(push * r, 5.f) / std::sqrt(push) - r) : r;
			qpasRun(qLp, ctl, xl, xr, o);
			if (autoLevel) {  // (2026-11-17, fix) its resonance: +7.9 dB at 100 %
				float ag = agLp.step(l, r, o.lp[0], o.lp[1], agK);
				o.lp[0] *= ag;
				o.lp[1] *= ag;
			}
			float wgt = k(E_LP, 3) * std::min(1.f, a * 4.f) * lv;
			l = mixIn(l, o.lp[0], wgt);
			r = mixIn(r, o.lp[1], wgt);
		}
		if (engage(E_HP)) {
			float a = amount[E_HP];
			qpas::Controls ctl;
			ctl.freq = lerpf(0.f, lerpf(0.45f, 0.85f, k(E_HP, 0)), std::pow(a, 0.7f));
			ctl.q = lerpf(qpas::kZeroQPosition, qpas::kZeroQPosition + 0.7f * k(E_HP, 1), a);
			ctl.level = qpas::kUnityLevel + 0.1f * k(E_HP, 2);
			qpasRun(qHp, ctl, l, r, o);
			if (autoLevel) {  // (lot 23) its resonance, never louder than what came in
				float ag = std::min(1.f, agHp.step(l, r, o.hp[0], o.hp[1], agK));
				o.hp[0] *= ag;
				o.hp[1] *= ag;
			}
			float wgt = k(E_HP, 3) * std::min(1.f, a * 4.f) * lv;
			l = mixIn(l, o.hp[0], wgt);
			r = mixIn(r, o.hp[1], wgt);
		}
		if (engage(E_SCREAM)) {
			float a = amount[E_SCREAM];
			// (corr console, A7) At the release the cut opened back to 0.95 while
			// the resonance still rang: a sweep up, +20.5 dB of highs (119 mV) in
			// 27 ms. The filter now takes the amount's highest over the last
			// 10.7 ms (rising and held: the amount itself, to the bit), and a fall
			// of 30 % within that time (a pad let go; an LFO on the amount falls
			// far slower) freezes the cut and the resonance where they were: only
			// the mix comes down. Free again at 0 or when the amount climbs back.
			float old = scrRing[scrW];
			scrRing[scrW] = a;
			scrW = (scrW + 1) & (kScrRing - 1);
			if (scrFrozen) {
				if (a >= scrA)
					scrFrozen = false;
			}
			else if (old > 0.05f && a < 0.7f * old)
				scrFrozen = true;
			if (!scrFrozen)
				scrA = std::max(a, old);
			polivcf::Params p;
			p.cutoff = lerpf(0.95f, 0.1f + 0.7f * k(E_SCREAM, 0), scrA);
			p.resonance = scrA * k(E_SCREAM, 1);
			p.inLevel = 0.6f + 0.4f * k(E_SCREAM, 2);
			polivcf::Inputs il, ir;
			il.in = l;
			ir.in = r;
			float ol = scream[0].process(p, il);
			scream[1].takeKnobsFrom(scream[0]);  // (lot 0812E) the same knobs: worked out once
			float orr = scream[1].process(p, ir);
			if (autoLevel) {  // (2026-11-17, fix) +10.8 dB at its default
				float ag = agScream.step(l, r, ol, orr, agK, 1.f);  // (lot 23) all of it: 8.8 dB over the dry with Scr Cut at 75 %
				// (2026-11-18, fix2) What the auto gain misses when the cut sits
				// low with its resonance (held at its default: +6.8 dB over the
				// dry, at 100 % +3.3): down by kScreamLowDb x (1 - Scr Cut) x reso.
				ag *= fastd::expF(-kScreamLow * (1.f - k(E_SCREAM, 0)) * p.resonance);
				ag *= ORAGE_SCR_MAKEUP * (1.f - 0.27f * p.resonance * p.resonance * a);  // (lot2012 orage2); (lot 23) +3.8 dB at 100 %
				ol *= ag;
				orr *= ag;
			}
			wetIn[E_SCREAM] = std::min(1.f, wetIn[E_SCREAM] + 1.f / (kWetIn * sr));
			float wgt = k(E_SCREAM, 3) * std::min(1.f, a * 4.f) * lv * (autoLevel ? wetIn[E_SCREAM] : 1.f);  // (v6) autoLevel off: the engine bit for bit
			l = mixIn(l, ol, wgt);
			r = mixIn(r, orr, wgt);
		}
		if (engage(E_COMB)) {
			float a = amount[E_COMB];
			float semis = 48.f + static_cast<float>(c.root) + 24.f * (k(E_COMB, 0) - 0.5f);
			// (lot 9) Cmb Tune: the note in Core's scale, or its chord (a third, a fifth of it).
			const int tune = c.degreeCount > 0 ? clampi(static_cast<int>(core::fast::lroundExact(g(G_COMB_TUNE))), 0, 2) : 0;
			float dMore[2] = {};
			if (tune > 0) {
				const int n = c.degreeCount, deg = nearestDegree(c, semis - 48.f - static_cast<float>(c.root));
				const int third = n > 8 ? 4 : 2, fifth = n > 8 ? 7 : 4;
				const bool fresh = combSt[0] < 0.f;
				if (tune == 2 && !combChord)
					for (int v = 0; v < 2; v++)
						for (int ch = 0; ch < 2; ch++) {
							comb2[v][ch].clear();
							comb2Damp[v][ch].reset();
						}
				combChord = tune == 2;
				const float to[3] = {degreeSemis(c, deg), degreeSemis(c, deg + third), degreeSemis(c, deg + fifth)};
				for (int v = 0; v < 3; v++) {
					const float at = 48.f + static_cast<float>(c.root) + to[v];
					combSt[v] = fresh ? at : combSt[v] + (at - combSt[v]) * combGlide;
				}
				semis = combSt[0];
				for (int v = 0; v < 2 && combChord; v++)
					dMore[v] = sr / (440.f * std::exp2((combSt[v + 1] - 69.f) / 12.f));
			}
			else {
				combSt[0] = -1.f;
				combChord = false;
			}
			float hz = 440.f * std::exp2((semis - 69.f) / 12.f);
			float d = sr / hz;
			// (lot 23) The dose comes sooner (at 100 % as before): pressed as it comes (60 %), it rang
			// half as long and half as loud at once, 13 dB under the master.
			const float sooner = 1.f - (1.f - a) * (1.f - a);
			float fb = 0.97f * k(E_COMB, 1) * sooner;
			float wet[2];
			for (int ch = 0; ch < 2; ch++) {
				combDamp[ch].set(expMap(1.f - k(E_COMB, 2), 1500.f, 16000.f), sr);
				float x = ch ? r : l;
				float y = x + fb * combDamp[ch].lp(comb[ch].tap(d));
				y = soft(y, 12.f);
				comb[ch].push(y);
				if (combChord) {
					for (int v = 0; v < 2; v++) {
						comb2Damp[v][ch].set(expMap(1.f - k(E_COMB, 2), 1500.f, 16000.f), sr);
						const float z = soft(x + fb * comb2Damp[v][ch].lp(comb2[v][ch].tap(dMore[v])), 12.f);
						comb2[v][ch].push(z);
						y += z;
					}
					y *= 0.58f;
				}
				wet[ch] = combDc[ch].process(y * (1.f - 0.8f * fb));
			}
			// (2026-11-19, reana3) The comb rings only on its own harmonics: on a
			// mix it fell 7 to 14 dB under the dry. Back near it, as DRIVE / SCREAM.
			if (autoLevel) {
				float ag = agComb.step(l, r, wet[0], wet[1], agK);
				wet[0] *= ag;
				wet[1] *= ag;
			}
			float wgt = k(E_COMB, 3) * sooner * lv;
			l = mixIn(l, wet[0], wgt);
			r = mixIn(r, wet[1], wgt);
		}
		if (engage(E_PHASER)) {
			float a = amount[E_PHASER];
			p90::Params p;
			p.speed = k(E_PHASER, 0);
			p.block = ks(E_PHASER, 1) == 1;
			p.effect = true;
			p90::Inputs in;
			in.audio[0] = l;
			in.audio[1] = r;
			in.second = true;
			p90::Outputs po;
			phaser.process(p, in, po);
			float wgt = k(E_PHASER, 3) * a * lv;
			// (lot 0812B basse) The pedal's mixer inverts (effects/Phaser.hpp):
			// mixed half and half with the dry, its low end (in phase there, the
			// stages pass it) cancelled the dry's: -10 dB at 60 Hz at 50 %. Put
			// back in phase before the mix: the notches stay, the bass stays.
			float pl = -po.audio[0], pr = -po.audio[1];
			const float flng = k(E_PHASER, 2);
			if (flng > 0.f) {
				float fl, fr;
				tapeFlange(l, r, fl, fr);
				pl = mixIn(pl, fl, flng);
				pr = mixIn(pr, fr, flng);
			}
			else
				flangeOn = false;
			if (autoLevel) {  // (lot2012 orage2) -3.8 dB at 100 %: back near the dry
				float ag = agPhaser.step(l, r, pl, pr, agK) * ORAGE_PHS_MAKEUP;
				pl *= ag;
				pr *= ag;
			}
			l = mixIn(l, pl, wgt);
			r = mixIn(r, pr, wgt);
		}
		if (engage(E_VOWEL)) {
			float a = amount[E_VOWEL];
			static const float kForm[5][3] = {{800.f, 1150.f, 2900.f}, {350.f, 2000.f, 2800.f}, {270.f, 2140.f, 2950.f},
			                                  {450.f, 800.f, 2830.f}, {325.f, 700.f, 2700.f}};
			static const float kGain[3] = {1.f, 0.5f, 0.3f};
			// (lot2012 orage) At the release the formants swept from the vowel of
			// 100 % back to the vowel of 0 % while the wet stayed full (27 ms):
			// a "wow" on every let-go (+7.9 dB sample step). As SCREAM: the
			// position takes the amount's highest over the last 10.7 ms (rising
			// and held: the amount itself), a fall of 30 % within that time
			// freezes it; only the mix comes down.
			float vOld = vowRing[vowW];
			vowRing[vowW] = a;
			vowW = (vowW + 1) & (kScrRing - 1);
			if (vowFrozen) {
				if (a >= vowA)
					vowFrozen = false;
			}
			else if (vOld > 0.05f && a < 0.7f * vOld)
				vowFrozen = true;
			if (!vowFrozen)
				vowA = std::max(a, vOld);
			if (vowelCount-- <= 0) {
				vowelCount = 16;
				float pos = 4.f * lerpf(k(E_VOWEL, 0), k(E_VOWEL, 1), vowA);
				int i = std::min(3, static_cast<int>(pos));
				float f = pos - i;
				float q = 2.f + 6.f * k(E_VOWEL, 2);
				for (int n = 0; n < 3; n++) {
					float hz = lerpf(kForm[i][n], kForm[i + 1][n], f);
					vowel[0][n].set(hz, q, sr);
					vowel[1][n].set(hz, q, sr);
				}
			}
			float wgt = k(E_VOWEL, 3) * std::min(1.f, a * 4.f) * lv;
			const float dryL = l, dryR = r;
			for (int ch = 0; ch < 2; ch++) {
				float x = ch ? r : l, y = 0.f;
				for (int n = 0; n < 3; n++) {
					vowel[ch][n].process(x);
					y += vowel[ch][n].bp * kGain[n];
				}
				(ch ? r : l) = mixIn(x, (autoLevel ? ORAGE_VOW_WET : 0.5f) * y, wgt);  // (lot2012 orage2)
			}
			if (!(lowKeepOff & 2u))  // (lot 0812F finitions) Select + pad takes it off
				keepVowel.apply(dryL, dryR, l, r, sr, std::min(1.f, a * 10.f));  // (lot 0812B basse) the kick and the bass stay
		}
		if (engage(E_SMILE)) {
			float a = amount[E_SMILE];
			qpas::Controls ctl;
			ctl.freq = k(E_SMILE, 0);
			ctl.q = lerpf(qpas::kZeroQPosition, qpas::kZeroQPosition + 0.75f * k(E_SMILE, 1), a);
			ctl.radiateL = ctl.radiateR = a * k(E_SMILE, 2);
			qpasRun(qSmile, ctl, l, r, o);
			float wgt = k(E_SMILE, 3) * std::min(1.f, a * 4.f) * lv;
			const float sg = autoLevel ? agSmile.step(l, r, o.sp[0], o.sp[1], agK) * ORAGE_SML_TRIM : 0.6f;  // (lot 23) held near the dry wherever its peaks stand
			l = mixIn(l, sg * o.sp[0], wgt);
			r = mixIn(r, sg * o.sp[1], wgt);
		}
		if (engage(E_WAH)) {
			float a = amount[E_WAH];
			static const int kRate[5] = {6, 12, 24, 48, 96};
			int rate = kRate[clampi(ks(E_WAH, 0), 0, 4)];
			double ph = std::fmod(c.pos, static_cast<double>(rate)) / rate;
			qpas::Controls ctl;
			ctl.freq = 0.52f + 0.3f * k(E_WAH, 1) * a * std::sin(kTwoPi * static_cast<float>(ph));
			ctl.q = 0.35f + 0.55f * k(E_WAH, 2);
			qpasRun(qWah, ctl, l, r, o);
			float wgt = k(E_WAH, 3) * std::min(1.f, a * 4.f) * lv;
			const float dryL = l, dryR = r;
			float wl = 0.9f * o.bp[0], wr = 0.9f * o.bp[1];
			if (autoLevel) {  // (lot2012 orage2) from -2.4 dB (50 %) to +2.5 (100 %): held near the dry
				float ag = agWah.step(l, r, wl, wr, agK) * ORAGE_WAH_TRIM;
				wl *= ag;
				wr *= ag;
			}
			l = mixIn(l, wl, wgt);
			r = mixIn(r, wr, wgt);
			if (!(lowKeepOff & 1u))  // (lot 0812F finitions) Select + pad takes it off
				keepWah.apply(dryL, dryR, l, r, sr, std::min(1.f, a * 10.f));  // (lot 0812B basse) the kick and the bass stay
		}
	}

	/// (lot 9, orage2) The degree of Core's scale nearest `semis` over the root (they go on past
	/// the octave), and where a degree is.
	static int nearestDegree(const Clock& c, float semis) {
		const int oct = static_cast<int>(std::floor(semis / 12.f));
		int best = 0;
		float far = 1e9f;
		for (int i = 0; i <= c.degreeCount; i++) {
			const float d = std::fabs(degreeSemis(c, oct * c.degreeCount + i) - semis);
			if (d < far)
				far = d, best = i;
		}
		return oct * c.degreeCount + best;
	}
	static float degreeSemis(const Clock& c, int deg) {
		int oct = deg / c.degreeCount, i = deg % c.degreeCount;
		if (i < 0)
			i += c.degreeCount, oct--;
		return static_cast<float>(12 * oct + c.degrees[i]);
	}
	/// (lot 9, orage2) Two machines play the same tape, one drifts (up to 6 ms) and comes back
	/// over the other: the jet, Phs Spd its turns (20 s .. half a second), the right a little after.
	void tapeFlange(float l, float r, float& fl, float& fr) {
		if (!flangeOn) {  // the lines begin with what has just played, not with a hole
			for (int n = static_cast<int>(0.01f * sr); n > 1; n--) {
				flange[0].push(ringL[static_cast<size_t>((w - n) & ringMask)]);
				flange[1].push(ringR[static_cast<size_t>((w - n) & ringMask)]);
			}
			flangeOn = true;
			flangePh = 0.25f;
		}
		flangePh += expMap(k(E_PHASER, 0), 0.05f, 2.f) / sr;
		flangePh -= std::floor(flangePh);
		flange[0].push(l);
		flange[1].push(r);
		for (int ch = 0; ch < 2; ch++) {
			const float ph = flangePh + (ch ? 0.95f : 0.f);
			const float s = 0.5f - 0.5f * fastSin01(ph + 0.25f - std::floor(ph + 0.25f));
			(ch ? fr : fl) = 0.6f * (flange[ch].tap(2.f) + flange[ch].tapHermite(2.f + 0.006f * sr * s * s));
		}
	}

	// --- CUTS ------------------------------------------------------------------------
	void cuts(float& l, float& r, const Clock& c) {
		float lv = level(F_CUT);
		pumpShown = 0.f;
		if (lv <= 0.f) {
			for (int e = E_KILLLO; e <= E_GAP; e++)
				running[e] = false;
			isoFade = 0.f;
			old.idle(l, r);
			return;
		}
		bool kl = engage(E_KILLLO), km = engage(E_KILLMID), kh = engage(E_KILLHI);
		bool killing = kl || km || kh;
		if (killing && isoFade <= 0.f) {
			iso.reset();
			isoCount = 0;
		}
		isoFade = killing ? std::min(1.f, isoFade + 1.f / (0.01f * sr)) : std::max(0.f, isoFade - 1.f / (0.01f * sr));
		// (lot 6, effets) A band cut with Old on: the bar before is held (the first band says how long).
		int oldBars = 0;
		for (int b = 0; b < 3 && !oldBars; b++)
			if (running[E_KILLLO + b])
				oldBars = ks(E_KILLLO + b, 1);
		// Another length asked while one is held: the old one goes out (7 ms), then it is taken.
		const bool other = old.held && oldBars > 0 && oldBars != oldTaken;
		if (oldBars > 0 && (!old.held || (other && old.give[0] < 0.01f && old.give[1] < 0.01f && old.give[2] < 0.01f))) {
			oldTaken = oldBars;
			old.hold(static_cast<double>(1 << (clampi(oldBars, 1, 3) - 1)) * core::meter::current().ticksPerBar() * c.spt);
			isoCount = 0;
		}
		else if (isoFade <= 0.f)
			old.held = false;
		float ol, orr;
		old.step(l, r, ol, orr);
		if (isoFade > 0.f) {
			if (isoCount-- <= 0) {
				isoCount = 32;
				iso.set(expMap(k(E_KILLLO, 0), 60.f, 600.f), expMap(k(E_KILLHI, 0), 1500.f, 10000.f), sr);
				if (old.held)
					old.iso.set(expMap(k(E_KILLLO, 0), 60.f, 600.f), expMap(k(E_KILLHI, 0), 1500.f, 10000.f), sr);
			}
			// What is left of each band (1 = all of it, 0 = killed).
			const float left[3] = {1.f - clampf(lv * amount[E_KILLLO] * k(E_KILLLO, 3), 0.f, 1.f),
			                       1.f - clampf(lv * amount[E_KILLMID] * k(E_KILLMID, 3), 0.f, 1.f),
			                       1.f - clampf(lv * amount[E_KILLHI] * k(E_KILLHI, 3), 0.f, 1.f)};
			float il = iso.process(0, l, left), ir = iso.process(1, r, left);
			l += isoFade * (il - l);
			r += isoFade * (ir - r);
			if (old.held) {
				for (int b = 0; b < 3; b++)
					old.give[b] += ((ks(E_KILLLO + b, 1) > 0 && (oldBars <= 0 || oldBars == oldTaken) ? (1.f - left[b]) * old.worn(k(E_KILLLO + b, 2)) : 0.f) - old.give[b]) * std::min(1.f, 1.f / (0.0015f * sr));
				l += isoFade * old.iso.process(0, ol, old.give);
				r += isoFade * old.iso.process(1, orr, old.give);
			}
		}
		if (engage(E_CLOSE)) {
			float a = amount[E_CLOSE];
			float hz = 20000.f * std::pow(expMap(k(E_CLOSE, 0), 80.f, 2000.f) / 20000.f, a);
			float q = 0.707f + 2.f * k(E_CLOSE, 1) * a;
			float wgt = k(E_CLOSE, 3) * std::min(1.f, a * 6.f) * lv;
			for (int ch = 0; ch < 2; ch++) {
				close1[ch].set(hz, q, sr);
				close2[ch].set(hz, 0.707f, sr);
				float x = ch ? r : l;
				close1[ch].process(x);
				close2[ch].process(close1[ch].lp);
				(ch ? r : l) = mixIn(x, close2[ch].lp, wgt);
			}
		}
		if (engage(E_MONO)) {
			float a = amount[E_MONO] * k(E_MONO, 3) * lv;
			float m = 0.5f * (l + r), s = 0.5f * (l - r);
			if (k(E_MONO, 0) >= 0.99f)
				s *= 1.f - a;
			else {
				monoLp.set(expMap(k(E_MONO, 0), 80.f, 1500.f), sr);
				s -= a * monoLp.lp(s);
			}
			l = m + s;
			r = m - s;
		}
		if (engage(E_PUMP)) {
			float a = amount[E_PUMP] * k(E_PUMP, 3) * lv;
			static const int kRate[3] = {12, 24, 48};
			int rate = kRate[clampi(ks(E_PUMP, 0), 0, 2)];
			float duck;
			int src = ks(E_PUMP, 2);
			if ((src == 1 && c.scConnected) || (src == 2 && c.busLive)) {
				// SC IN (volts), or BUS: the kick's envelope, 0..1 already.
				float x = src == 1 ? std::fabs(c.sc) : 5.f * clampf(c.scBus, 0.f, 1.f);
				float rel = 1.f - std::exp(-1.f / ((0.03f + 0.3f * k(E_PUMP, 1)) * sr));
				scEnv = x > scEnv ? x : scEnv + (x - scEnv) * rel;
				duck = clampf(scEnv / 5.f, 0.f, 1.f);
			}
			else {
				float ph = static_cast<float>(std::fmod(c.pos, static_cast<double>(rate)) / rate);
				duck = std::exp(-ph * lerpf(14.f, 3.f, k(E_PUMP, 1)));
			}
			// (lot 23) Down over 5 ms (1 before): the crack of the kick goes through. Up over 1.
			const float to = 1.f - a * duck;
			pumpGain.a = to < pumpGain.v ? pumpDown : pumpUp;
			float gain = pumpGain.step(to);
			pumpShown = clampf(1.f - gain, 0.f, 1.f);
			const float dryL = l, dryR = r;
			l *= gain;
			r *= gain;
			// (lot 23) The kick is in the same master: struck by its own pump it lost 10 dB of its
			// attack. A kick heard (a jump under 120 Hz) keeps its low end; a bass or a pad pumps whole.
			if (lowKept(E_PUMP)) {
				const float x = std::fabs(kickLp.lp(0.5f * (dryL + dryR)));
				kickFast += (x - kickFast) * (x > kickFast ? 0.01f : 0.0008f) * 48000.f / sr;
				kickSlow += (x - kickSlow) * 0.00012f * 48000.f / sr;
				if (kickFast > 1.7f * kickSlow + 0.2f)
					kickHeld = 0.12f * sr;
				kickHeld = std::max(0.f, kickHeld - 1.f);
				kickIn += ((kickHeld > 0.f ? 1.f : 0.f) - kickIn) * (kickHeld > 0.f ? 0.01f : 0.0006f) * 48000.f / sr;
				keepPump.apply(dryL, dryR, l, r, sr, kickIn);
			}
		}
		if (engage(E_GAP)) {
			float a = amount[E_GAP] * k(E_GAP, 3) * lv;
			// (lot2012 mesure step 2) Places in the bar of the rack's meter, not in a
			// whole note: the last beat; the even beats (4/4: 2 and 4, 3/4: 2, 6/8: its
			// second dotted beat); the off-beat eighths (6/8, 12/8: the middle eighth
			// of each beat, a shuffle); the last eighth. 4/4: the places of before.
			const core::meter::State ms = core::meter::current();
			const core::meter::Def& md = core::meter::def(ms.id);
			const double tpb = static_cast<double>(ms.ticksPerBar());
			double t = std::fmod(c.pos - static_cast<double>(ms.origin), tpb);
			bool in = false;
			switch (clampi(ks(E_GAP, 0), 0, 3)) {
				case 0: in = t >= static_cast<double>(md.beatAt[md.beats - 1] * kStep); break;
				case 1: {
					int b = 0;
					for (int q = 1; q < md.beats; q++)
						if (t >= static_cast<double>(md.beatAt[q] * kStep))
							b = q;
					in = (b & 1) != 0;
					break;
				}
				case 2:
					if (ms.id == core::meter::M68 || ms.id == core::meter::M128) {
						const double ib = std::fmod(t, 36.0);
						in = ib >= 12.0 && ib < 24.0;
					}
					else
						in = std::fmod(t, 24.0) >= 12.0;
					break;
				default: in = t >= tpb - 12.0; break;
			}
			gapGain.set(0.0005f + 0.02f * k(E_GAP, 1), sr);
			float gain = gapGain.step(in ? 1.f - a : 1.f);
			l *= gain;
			r *= gain;
		}
		if (engage(E_SILENCE)) {
			float a = amount[E_SILENCE] * k(E_SILENCE, 3) * lv;
			l *= 1.f - a;
			r *= 1.f - a;
		}
	}

	// --- REPEATS -------------------------------------------------------------------
	/// (lot 9, orage2) The feel of a repeat (REPEAT 5/5): 0 straight, 1 triplet, 2 dotted.
	int feelOf(int e) const {
		const int p = feelParam(e);
		return p < 0 ? 0 : clampi(static_cast<int>(core::fast::lroundExact(g(p))), 0, 2);
	}
	/// The rate of the repeat that owns the buffer, at this tick.
	int repeatRate(int owner, int64_t tick) const {
		if (owner < 0)
			return rollTicks > 0 ? rollTicks : 6;
		switch (owner) {
			case E_RPT4: {
				// (lot2012 mesure) In 6/8 and 12/8 the beat is a dotted quarter: RPT 1/4
				// repeats the beat (36 ticks); 1/8, 1/16, 1/32 divide it already.
				const int m = core::meter::id();
				return feelTicks(m == core::meter::M68 || m == core::meter::M128 ? 3 * kRptTicks[E_RPT8 - E_RPT4] : kRptTicks[0], feelOf(owner));
			}
			case E_RPT8: case E_RPT16: case E_RPT32: return feelTicks(kRptTicks[owner - E_RPT4], feelOf(owner));
			case E_STUTTER: {
				int from = clampi(ks(E_STUTTER, 0), 0, 2), to = 2 + clampi(ks(E_STUTTER, 1), 0, 2);
				static const int kTime[3] = {48, 96, 192};
				int64_t held = tick - rep.startTick;
				int span = to - from + 1;
				int idx = from + static_cast<int>(held * span / kTime[clampi(ks(E_STUTTER, 2), 0, 2)]);
				return feelTicks(kStutterTicks[clampi(idx, from, to)], feelOf(owner));
			}
			case E_REVERSE: {
				static const int kLen[4] = {12, 24, 48, 96};
				return kLen[clampi(ks(E_REVERSE, 0), 0, 3)];
			}
			case E_HALF: {
				static const int kLen[3] = {48, 96, 192};
				return kLen[clampi(ks(E_HALF, 1), 0, 2)];
			}
			default: return 6;
		}
	}
	/// Is the grid of the repeat at this tick? The rates of a sixteenth and a
	/// thirty-second follow the swing; a stutter counts from where it started.
	bool repeatDue(int owner, int64_t tick, float swing, int rate, bool swing8 = false) const {
		const bool on = rep.playing && rep.owner == owner;
		if (owner == E_STUTTER && on)
			return (tick - rep.startTick) % rate == 0;
		if (owner == E_HALF)  // on the next beat, not the next bar (a pad lit and mute); then its own length
			return on ? (tick - rep.startTick) % rate == 0 : tick % kPPQN == 0;
		if (rate == 36 || feelOf(owner) > 0)  // (lot2012 mesure) a dotted beat, counted from the rack's bar line (lot 9: a triplet, a dotted rate too)
			return core::meter::tickInBar(tick) % rate == 0;
		return placeDue(tick, swing, rate, swing8);
	}
	/// A place of the grid, with Core's swing in sixteenths or in eighths.
	static bool placeDue(int64_t tick, float swing, int rate, bool swing8) {
		if (swing8 && swing > 0.f && (rate == 2 * kStep || rate == kStep || rate == kStep / 2))
			return eighthsDue(tick, swing, rate);
		return gridDue(tick, swing, rate);
	}
	/// Where the place due at `tick` stands without that swing (eighths).
	static int64_t eighthsHome(int64_t tick, float swing) {
		const int64_t six = tick / kStep;
		if (static_cast<int>(tick % kStep) == eighthsLate(six, swing))
			return six * kStep;
		for (int64_t s = six - 1; s <= six; s++)
			if (s >= 0 && tick == (s * kStep + eighthsLate(s, swing) + (s + 1) * kStep + eighthsLate(s + 1, swing)) / 2)
				return s * kStep + kStep / 2;
		return tick;
	}
	/// The four RPT and Repeat's roll: one slice, said at another rate.
	static bool sameSlice(int owner) { return owner < 0 || (owner >= E_RPT4 && owner <= E_RPT32); }
	/// (lot2012 orage2) Core's swing in eighths (JAZZ, SWING): the "and" of each
	/// beat late (the third sixteenth by swing x 4 ticks, the fourth by x 2, as
	/// core::swingTicks). RPT 1/8 stayed straight under it; now the eighths, the
	/// sixteenths and the thirty-seconds (the middle of two sixteenths) follow.
	static int eighthsLate(int64_t sixteenth, float swing) {
		int64_t q = sixteenth % 4;
		return q == 2 ? static_cast<int>(swing * 4.f) : (q == 3 ? static_cast<int>(swing * 2.f) : 0);
	}
	static bool eighthsDue(int64_t tick, float swing, int rate) {
		int64_t six = tick / kStep;
		int phase = static_cast<int>(tick % kStep);
		int start = eighthsLate(six, swing);
		if (rate == 2 * kStep)
			return six % 2 == 0 && phase == start;
		if (phase == start)
			return true;
		if (rate != kStep / 2)
			return false;
		// the middle of two sixteenths, in ticks from the start (it may fall in the next one)
		for (int64_t s = six - 1; s <= six; s++) {
			int64_t a = s * kStep + eighthsLate(s, swing), b = (s + 1) * kStep + eighthsLate(s + 1, swing);
			if (s >= 0 && tick == (a + b) / 2)
				return true;
		}
		return false;
	}
	void repeats(float& l, float& r, const Clock& c) {
		writeRing(l, r);
		int64_t now = w - 1;  // the sample just written
		float lv = level(F_REPEAT);
		int owner = repeatOwner;
		float a = owner >= 0 ? amount[owner] : rollAmount;
		// Another repeat takes the buffer while one plays. RPT to RPT (and Repeat's roll): the
		// slice goes on, its rate changes at the next place. The others: at their place at once,
		// or the slice goes out in 4 ms (it was cut in one sample).
		double was = -1.0;
		if (rep.playing && owner != rep.owner && a > 0.f && lv > 0.f) {
			if (!rep.leaving)
				rep.carry = rep.last;
			rep.leaving = true;
			if (sameSlice(owner) && sameSlice(rep.owner) && !(rep.rev && owner < 0)) {
				if (rep.owner < 0)
					rep.home = rep.sliceStart;
				rep.owner = owner;
				rep.leaving = false;
			}
			else if (c.tickNow && repeatDue(owner, c.tick, c.swing, repeatRate(owner, c.tick), c.swing8))
				was = readIndex(rep.readPos);
			else if (rep.carry > 0.f) {
				owner = rep.owner;
				a = rep.carry;
				rep.carry -= 250.f / sr;
			}
		}
		else
			rep.leaving = false;
		const double wasDir = rep.owner == E_REVERSE || rep.rev ? -1.0 : 1.0;
		for (int e = E_RPT4; e <= E_HALF; e++)
			running[e] = e == owner && a > 0.f && lv > 0.f;
		if (lv > 0.f && a > 0.f) {
			if (owner != rep.owner || (!rep.armed && !rep.playing)) {
				const float carry = was >= 0.0 ? rep.carry : 0.f;
				rep = Repeat();
				rep.owner = owner;
				rep.armed = true;
				rep.carry = carry;
			}
			if (rep.carry > 0.f && !rep.leaving) {  // the dose of the one before, until the new one is up
				a = std::max(a, rep.carry);
				rep.carry -= 50.f / sr;
			}
			if (c.tickNow) {
				int rate = repeatRate(owner, c.tick);
				if (repeatDue(owner, c.tick, c.swing, rate, c.swing8)) {
					bool first = rep.armed;
					if (!first) {
						rep.fadeFrom = readIndex(rep.readPos);
						rep.fadeDir = owner == E_REVERSE || rep.rev ? -1.0 : 1.0;
						rep.fadeLeft = 48;
						rep.count++;
					}
					else if (was >= 0.0) {  // out of the slice of the one before
						rep.fadeFrom = was;
						rep.fadeDir = wasDir;
						rep.fadeLeft = 48;
					}
					rep.armed = false;
					rep.playing = true;
					rep.rate = rate;
					rep.readPos = 0.0;
					// Each repeat opens again. (2026-11-19, reana3) Through the gate's
					// own glide (about 1 ms), not at once: a gate shortened by the
					// pressure had closed to 0, and the slice came back with a jump (up
					// to 3 V on a mix). A gate left open (1) is untouched.
					rep.lastDue = c.pos;
					// A beat repeat keeps its first slice; the others take a fresh one.
					if (first || owner == E_REVERSE || owner == E_HALF) {
						rep.sliceStart = now;
						if (first) {
							rep.startTick = c.tick;
							agRpt.reset();
						}
					}
					if (owner >= E_RPT4 && owner <= E_RPT32)
						shuffleSlice(owner, first, now, rate * static_cast<double>(c.spt));
				}
			}
			if (rep.playing) {
				double idx = readIndex(rep.readPos);
				float yl = ringAt(ringL, idx), yr = ringAt(ringR, idx);
				if (owner == E_REVERSE && ks(E_REVERSE, 1) == 1) {  // (lot 9)
					scrub(static_cast<double>(rep.rate) * c.spt, now, yl, yr);
					rep.fadeLeft = 0;
				}
				else
					scrubOn = false;
				if (rep.fadeLeft > 0) {
					float f = rep.fadeLeft / 48.f;
					yl = yl * (1.f - f) + ringAt(ringL, rep.fadeFrom) * f;
					yr = yr * (1.f - f) + ringAt(ringR, rep.fadeFrom) * f;
					rep.fadeFrom += rep.fadeDir;
					rep.fadeLeft--;
				}
				float gain = 1.f, mix = 1.f;
				const bool heldLevel = autoLevel && (owner < 0 || owner <= E_STUTTER);
				if (heldLevel) {  // (lot 23) never louder than the music that goes on under it
					const float ag = std::min(1.f, agRpt.step(l, r, yl, yr, agK, 1.f));
					yl *= ag;
					yr *= ag;
				}
				if (owner >= E_RPT4 && owner <= E_RPT32) {
					double slice = rep.rate * c.spt;
					float open = k(owner, 0) >= 0.999f || rep.readPos < k(owner, 0) * slice ? 1.f : 0.f;
					rep.gate += (open - rep.gate) * 0.02f;
					// (v6 textures) Fade at its top swallowed everything (1/16 -17.5 dB,
					// 1/32 -22.6 dB over a hold): the fall stops at -9 dB x Fade.
					float fall = std::pow(1.f - 0.3f * k(owner, 1), static_cast<float>(rep.count));
					float floorG = 1.f - 0.6452f * k(owner, 1);
					gain = rep.gate * (fall > floorG ? fall : floorG);
					mix = k(owner, 3);
				}
				else if (owner >= 0)
					mix = k(owner, 3);
				if (owner == E_STUTTER && !heldLevel) {
					// (corr2 console, A16, U17) The first slice (its kick) said 16 to 24
					// times a bar came out +6.2 dB over the dry: the slices under 6.5 ticks are
					// brought down (sqrt of rate / 6.5, -6 dB at most), glided
					// over ~10 ms: held +2 dB.
					float want = std::sqrt(static_cast<float>(rep.rate) / 6.5f);
					want = want > 1.f ? 1.f : (want < 0.5f ? 0.5f : want);
					rep.stutG += (want - rep.stutG) * 0.002f;
					gain *= rep.stutG;
				}
				float wgt = mix * a * lv;
				rep.last = a;
				l = mixIn(l, yl * gain, wgt);
				r = mixIn(r, yr * gain, wgt);
				rep.readPos += 1.0;
			}
		}
		else if (rep.armed || rep.playing) {
			rep = Repeat();
			scrubOn = false;
		}
		if (engage(E_GATER)) {
			float ga = amount[E_GATER] * k(E_GATER, 3) * lv;
			static const int kRate[3] = {12, 6, 3};
			const int feel = feelOf(E_GATER);  // (lot 9)
			int rate = feelTicks(kRate[clampi(ks(E_GATER, 0), 0, 2)], feel);
			const int patt = clampi(ks(E_GATER, 2), 0, 5);
			if (c.tickNow && (feel ? core::meter::tickInBar(c.tick) % rate == 0 : placeDue(c.tick, c.swing, rate, c.swing8))) {
				gaterDue = c.pos;
				const int64_t home = !feel && c.swing8 && c.swing > 0.f ? eighthsHome(c.tick, c.swing) : c.tick;  // its place, not the swing's delay
				gaterStep = static_cast<int>(core::meter::tickInBar(home) / rate);  // (lot2012 mesure) its pattern from the rack's bar line
				const int steps = core::meter::ticksPerBar() / rate;
				if (patt == 5 && steps <= 8 && (core::meter::barIndex(home) & 1))  // CLAVE in eighths: two bars long
					gaterStep += steps;
			}
			float ph = static_cast<float>((c.pos - gaterDue) / rate);
			bool open = ph < lerpf(0.1f, 0.9f, k(E_GATER, 1));
			if (patt == 1)
				open = open && ((0xB6B6u >> (gaterStep & 15)) & 1u);
			else if (patt == 2)
				open = open && (gaterStep & 1);
			else if (patt > 2) {  // (lot 2512, machines) 3-3-2, GALLOP, CLAVE
				static constexpr uint32_t kMore[3] = {0x4949u, 0xDDDDu, 0x1449u};
				open = open && ((kMore[patt - 3] >> (gaterStep & 15)) & 1u);
			}
			float gain = gateGain.step(open ? 1.f : 1.f - ga);
			l *= gain;
			r *= gain;
		}
	}
	/// (lot 9, orage2) REVERSE at SCRUB: a hand on the tape goes back over the last slice and
	/// comes again to its end, once a slice; heard in grains of 70 ms (the pitch stays, the way
	/// changes), Rev Sprd throws them about the slice.
	void scrub(double len, int64_t now, float& yl, float& yr) {
		const int size = std::max(64, static_cast<int>(0.07f * sr));
		auto spawn = [&](Grain& gr, float age) {
			const double ph = std::min(1.0, rep.readPos / std::max(1.0, len));
			const double head = len * (0.5 + 0.5 * std::cos(kTwoPi * static_cast<float>(ph)));
			gr.dir = ph < 0.5 ? -1.0 : 1.0;
			gr.at = static_cast<double>(rep.sliceStart) - len + head + len * k(E_REVERSE, 2) * (shuf.uni() - 0.5f);
			gr.at = std::min(gr.at, static_cast<double>(now) - (gr.dir > 0.0 ? size + 2.0 : 2.0));
			gr.age = age;
		};
		if (!scrubOn) {
			scrubOn = true;
			spawn(grain[0], 0.f);
			grain[1].age = 1.f;
			grainNext = 1;
			grainLeft = scrubIn = size / 2;  // the sound that plays goes out under the first grain
		}
		else if (--grainLeft <= 0) {
			spawn(grain[grainNext], 0.f);
			grainNext ^= 1;
			grainLeft = size / 2;
		}
		yl = yr = 0.f;
		if (scrubIn > 0) {
			scrubIn--;
			const float dry = 0.5f - 0.5f * fastSin01(grain[0].age + 0.75f - std::floor(grain[0].age + 0.75f));
			yl = dry * ringAt(ringL, static_cast<double>(now));
			yr = dry * ringAt(ringR, static_cast<double>(now));
		}
		for (Grain& gr : grain) {
			if (gr.age >= 1.f)
				continue;
			const float w1 = 0.5f + 0.5f * fastSin01(gr.age + 0.75f - std::floor(gr.age + 0.75f));
			yl += w1 * ringAt(ringL, gr.at);
			yr += w1 * ringAt(ringR, gr.at);
			gr.at += gr.dir;
			gr.age += 1.f / static_cast<float>(size);
		}
	}
	/// (2026-11-19, reana3) SHUFFLE (the RPT pads' third control, the house's
	/// beat shuffler): each repeat after the first is, by that chance, another
	/// slice of the same length taken from the last bar of the music (what
	/// enters the repeat stage, the ring), and a third of those read backwards;
	/// otherwise the first slice, as before. At 0 nothing is drawn.
	void shuffleSlice(int owner, bool first, int64_t now, double sliceLen) {
		rep.sliceLen = sliceLen;
		if (first) {
			rep.home = rep.sliceStart;
			rep.rev = false;
			return;
		}
		float chance = clampf(k(owner, 2), 0.f, 1.f);
		rep.rev = false;
		rep.sliceStart = rep.home;
		if (chance <= 0.f || shuf.uni() >= chance)
			return;
		int slices = core::meter::ticksPerBar() / std::max(1, rep.rate);  // the last bar of the rack's meter
		int64_t room = (ringMask + 1) / 2;  // never read where the ring is being written
		int64_t len = static_cast<int64_t>(sliceLen) + 1;
		if (len * slices > room)
			slices = static_cast<int>(std::max<int64_t>(1, room / len));
		int back = 1 + std::min(slices - 1, static_cast<int>(shuf.uni() * slices));
		rep.sliceStart = now - static_cast<int64_t>(back * sliceLen);
		rep.rev = shuf.uni() < 0.33f;
	}
	double readIndex(double readPos) const {
		if (rep.rev && rep.owner >= E_RPT4 && rep.owner <= E_RPT32)
			return static_cast<double>(rep.sliceStart) + std::max(0.0, rep.sliceLen - 1.0 - readPos);
		switch (rep.owner) {
			case E_REVERSE: return static_cast<double>(rep.sliceStart) - 1.0 - readPos;
			case E_HALF: return static_cast<double>(rep.sliceStart) + readPos * (ks(E_HALF, 0) == 1 ? 0.25 : 0.5);
			default: return static_cast<double>(rep.sliceStart) + readPos;
		}
	}

	// --- DESTROY ----------------------------------------------------------------------
	void destroy(float& l, float& r, const Clock& c) {
		float lv = level(F_DESTROY);
		// The tape stop's buffer is always written, as the repeats' is.
		stopL[static_cast<size_t>(stopW & stopMask)] = l;
		stopR[static_cast<size_t>(stopW & stopMask)] = r;
		stopW++;
		if (lv <= 0.f) {
			for (int e = E_CRUSH; e <= E_RADIO; e++)
				running[e] = false;
			return;
		}
		if (engage(E_CRUSH)) {
			float a = amount[E_CRUSH];
			// (lot 23) The bits count from the peaks of the music, not from 10 V: at its start (7 bits
			// of 20 V) what it added was 22 dB under the master at 100 %, nothing to hear. 3.5 bits now.
			const float peak = std::max(std::fabs(l), std::fabs(r));
			crushPeak += (peak - crushPeak) * (peak > crushPeak ? crushUp : crushDown);
			const float sooner = 1.f - (1.f - a) * (1.f - a);
			float bits = lerpf(10.f, crushBits(k(E_CRUSH, 0)), sooner);
			float step = 2.f * clampf(crushPeak, 0.25f, 10.f) / std::exp2(bits);
			float wgt = k(E_CRUSH, 3) * std::min(1.f, a * 4.f) * lv;
			const float fold = k(E_CRUSH, 1);
			float yl = step * core::fast::roundExact(l / step), yr = step * core::fast::roundExact(r / step);
			if (fold > 0.f) {  // (lot 2512, machines) FOLD: the wave turned back on itself, up to five times
				const float f = fold * a, push = 0.3141593f * (1.f + 5.f * f), back = 1.9f + 1.3f * (1.f - f) * (1.f - f) * (1.f - f), in = std::min(1.f, 8.f * f);
				yl += (back * std::sin(push * yl) - yl) * in;
				yr += (back * std::sin(push * yr) - yr) * in;
			}
			l = mixIn(l, yl, wgt);
			r = mixIn(r, yr, wgt);
		}
		if (engage(E_DOWNSMP)) {
			float a = amount[E_DOWNSMP];
			float hz = sr * std::pow(expMap(k(E_DOWNSMP, 0), 12000.f, 500.f) / sr, a);
			dsPhase += hz / sr;
			if (dsPhase >= 1.f) {
				dsPhase -= std::floor(dsPhase);
				holdL = l;
				holdR = r;
			}
			float wgt = k(E_DOWNSMP, 3) * std::min(1.f, a * 4.f) * lv;
			float yl = holdL, yr = holdR;
			const float ring = k(E_DOWNSMP, 1);
			if (ring > 0.f) {  // (lot 2512, machines) RING: a sine on Core's root, NOTE two octaves either side
				ringPh += 440.f * std::exp2((60.f + static_cast<float>(c.root) + 48.f * (k(E_DOWNSMP, 2) - 0.5f) - 69.f) / 12.f) / sr;
				ringPh -= std::floor(ringPh);
				const float w = 1.f + ring * (1.41f * std::sin(kTwoPi * ringPh) - 1.f);
				yl *= w;
				yr *= w;
			}
			l = mixIn(l, yl, wgt);
			r = mixIn(r, yr, wgt);
		}
		if (engage(E_DRIVE) || alignDrive[0].live) {
			bool on = running[E_DRIVE];
			float a = amount[E_DRIVE];
			float ol = on ? static_cast<float>(drive[0].process(l, k(E_DRIVE, 0), k(E_DRIVE, 1), k(E_DRIVE, 2), true)) : 0.f;
			float orr = on ? static_cast<float>(drive[1].process(r, k(E_DRIVE, 0), k(E_DRIVE, 1), k(E_DRIVE, 2), true)) : 0.f;
			if (on && autoLevel) {  // (reana3) its DC out (autoLevel off: the engine bit for bit, the tests)
				ol = driveDc[0].process(ol);
				orr = driveDc[1].process(orr);
			}
			if (on && autoLevel) {  // (2026-11-17, fix) -8 dB at its default, +16.5 dB at 100 %: back near the dry
				float ag = agDrive.step(l, r, ol, orr, agK);
				ol *= ag;
				orr *= ag;
			}
			float wgt = on ? k(E_DRIVE, 3) * a * lv : 0.f;
			const float dryL = alignDrive[0].process(l, pedalLatency, on), dryR = alignDrive[1].process(r, pedalLatency, on);
			l = mixIn(dryL, ol, wgt);
			r = mixIn(dryR, orr, wgt);
			if (on && lowKept(E_DRIVE))
				keepDrive.apply(dryL, dryR, l, r, sr, std::min(1.f, a * 10.f));
		}
		if (engage(E_FUZZ) || alignFuzz[0].live) {
			bool on = running[E_FUZZ];
			float a = amount[E_FUZZ];
			float ol = on ? static_cast<float>(fuzz[0].process(l, k(E_FUZZ, 0), k(E_FUZZ, 1), k(E_FUZZ, 2), true)) : 0.f;
			float orr = on ? static_cast<float>(fuzz[1].process(r, k(E_FUZZ, 0), k(E_FUZZ, 1), k(E_FUZZ, 2), true)) : 0.f;
			if (on && autoLevel) {  // (2026-11-17, fix) +15.4 dB at 100 %
				float ag = agFuzz.step(l, r, ol, orr, agK) * (1.f - 0.25f * a * a * a);  // (lot 23) +3.2 dB at 100 %, held
				ol *= ag;
				orr *= ag;
			}
			wetIn[E_FUZZ] = std::min(1.f, wetIn[E_FUZZ] + 1.f / (kWetIn * sr));
			float wgt = on ? k(E_FUZZ, 3) * a * lv * (autoLevel ? wetIn[E_FUZZ] : 1.f) : 0.f;
			const float dryL = alignFuzz[0].process(l, pedalLatency, on), dryR = alignFuzz[1].process(r, pedalLatency, on);
			l = mixIn(dryL, ol, wgt);
			r = mixIn(dryR, orr, wgt);
			if (on && lowKept(E_FUZZ))
				keepFuzz.apply(dryL, dryR, l, r, sr, std::min(1.f, a * 10.f));
		}
		const bool glitchNew = !running[E_GLITCH];
		if (engage(E_GLITCH)) {
			float a = amount[E_GLITCH];
			static const int kDiv[4] = {6, 12, 24, 48};
			int div = kDiv[clampi(ks(E_GLITCH, 0), 0, 3)];
			if (glitchNew) {  // it begins on what has just played (the ring), not on an empty memory
				const double period = div * static_cast<double>(c.spt);
				const int64_t n = std::min<int64_t>(static_cast<int64_t>(period) + 8, ringMask);
				glitch->prime(n, period, [&](int64_t i, float& x, float& y) {
					const size_t j = static_cast<size_t>((w - n + i) & ringMask);
					x = 0.5f * ringL[j];
					y = 0.5f * ringR[j];
				});
			}
			if (c.tickNow && c.tick % div == 0)
				glitchClock = static_cast<int>(0.002f * sr);
			databender::Frame f;
			f.time = 0.5f;  // external clock x1
			f.bend = k(E_GLITCH, 1);
			f.brk = k(E_GLITCH, 2);
			f.mix = 1.f;
			f.clock = glitchClock > 0 ? 5.f : 0.f;
			if (glitchClock > 0)
				glitchClock--;
			// The Data Bender takes 10 Vpp: the master goes in at half its level.
			f.inL = 0.5f * l;
			f.inR = 0.5f * r;
			f.inRConnected = true;
			float ol = 0.f, orr = 0.f;
			glitch->process(f, ol, orr);
			float wgt = k(E_GLITCH, 3) * a * lv;
			// (lot2012 orage2) The cut-up is another sound than the dry: crossed
			// half and half they fell 3.3 dB. Both raised by the power they lose.
			float gn = autoLevel && wgt > 0.f && wgt < 1.f ? 1.f / std::sqrt((1.f - wgt) * (1.f - wgt) + wgt * wgt) : 1.f;
			l = gn * mixIn(l, 2.f * ol, wgt);
			r = gn * mixIn(r, 2.f * orr, wgt);
		}
		if (engage(E_WOW) || alignWow[0].live) {
			bool on = running[E_WOW];
			float a = amount[E_WOW];
			wowPhase += 0.55f / sr;
			flutPhase += 7.3f / sr;
			wowPhase -= std::floor(wowPhase);
			flutPhase -= std::floor(flutPhase);
			float crack = 0.f;
			// (lot 23) Many small ticks, a few that jump, long or short, left or right (they were all
			// three samples and 0.1 V, under any music: Wow Crak did nothing).
			if (crackle.uni() < (3.f + 40.f * k(E_WOW, 2)) * a / sr) {
				const float u = crackle.uni();
				crackEnv = (0.12f + 0.88f * u * u * u) * (crackle.white() > 0.f ? 1.f : -1.f);
				crackFall = std::pow(0.72f + 0.24f * crackle.uni(), 48000.f / sr);
				crackPan = crackle.uni();
			}
			crack = crackHp.hp(crackEnv) * 3.f * k(E_WOW, 2);
			crackEnv *= crackFall;
			float wgt = on ? k(E_WOW, 3) * std::min(1.f, a * 3.f) * lv : 0.f;
			for (int ch = 0; ch < 2; ch++) {
				float off = ch ? 0.25f : 0.f;
				const float deep = k(E_WOW, 0) * (2.5f + 4.5f * k(E_WOW, 0)) * 0.001f;  // (lot 23) 7 ms at the top (4 before)
				float d = 0.008f * sr + a * (deep * sr * std::sin(kTwoPi * (wowPhase + off))
				                             + 0.0006f * sr * k(E_WOW, 1) * std::sin(kTwoPi * (flutPhase + off)));
				float x = ch ? r : l;
				wow[ch].push(x);
				wowLp[ch].set(lerpf(16000.f, 4000.f, a), sr);
				// (2026-11-05, son) The tape at its level (it was halved: -6 dB at
				// full), the crackle as loud as before; the dry waits its 8 ms.
				float y = wowLp[ch].lp(wow[ch].tapHermite(d)) + (ch ? crackPan : 1.f - crackPan) * crack;
				(ch ? r : l) = mixIn(alignWow[ch].process(x, static_cast<int>(core::fast::lroundExact(0.008f * sr)), on), y, wgt);
			}
		}
		if (engage(E_TAPESTOP)) {
			float a = amount[E_TAPESTOP];
			static const int kTicks[4] = {24, 48, 96, 192};
			float total = kTicks[clampi(ks(E_TAPESTOP, 0), 0, 3)] * c.spt;
			stopT += 1.f;
			float x = clampf(stopT / std::max(total, 1.f), 0.f, 1.f);
			const int kind = clampi(ks(E_TAPESTOP, 2), 0, 4);
			float speed;
			if (kind == 0)
				speed = 1.f - std::pow(x, lerpf(0.5f, 2.f, k(E_TAPESTOP, 1)));
			else if (kind == 1)  // (lot 2512, machines) SPIN UP: the motor starts
				speed = std::pow(x, lerpf(0.5f, 2.f, k(E_TAPESTOP, 1)));
			else if (kind == 3) {  // (lot 9) VINYL: the motor cut, the platter runs down on a hole off its centre
				const float run = std::pow(1.f - x, lerpf(0.7f, 2.4f, k(E_TAPESTOP, 1)));
				speed = run * (1.f + 0.05f * (1.f - run) * std::sin(kTwoPi * 1.1f * stopT / sr));
			}
			else if (kind == 4) {  // BACKSPIN: the hand throws the record back (2 to 5 times its speed), it dies out
				const float pull = 0.1f, back = lerpf(2.f, 5.f, k(E_TAPESTOP, 1));
				speed = x < pull ? lerpf(1.f, -back, smoothstep(x / pull)) : -back * std::pow(1.f - (x - pull) / (1.f - pull), 1.7f);
			}
			else {  // YOYO: late by a bump that comes back to nothing at each Time; CURVE = how deep
				const float ph = stopT / std::max(total, 1.f);
				speed = 1.f - lerpf(0.3f, 0.97f, k(E_TAPESTOP, 1)) * std::sin(kTwoPi * (ph - std::floor(ph)));
			}
			float yl = 0.f, yr = 0.f;
			if (speed != 0.f) {
				stopRead += speed;
				double latest = static_cast<double>(stopW - 1);
				if (stopRead > latest)
					stopRead = latest;
				stopRead = std::max(stopRead, static_cast<double>(stopW - stopMask + 2));
				int64_t i = static_cast<int64_t>(std::floor(stopRead));
				float f = static_cast<float>(stopRead - static_cast<double>(i));
				if (kind == 4) {  // the past: the repeats' buffer, written even when the chain is a wire
					const double at = static_cast<double>(w) - (static_cast<double>(stopW) - stopRead);
					yl = ringAt(ringL, at);
					yr = ringAt(ringR, at);
				}
				else {
					yl = stopL[static_cast<size_t>(i & stopMask)] * (1.f - f) + stopL[static_cast<size_t>((i + 1) & stopMask)] * f;
					yr = stopR[static_cast<size_t>(i & stopMask)] * (1.f - f) + stopR[static_cast<size_t>((i + 1) & stopMask)] * f;
				}
				yl *= std::min(1.f, std::fabs(speed) * 8.f);
				yr *= std::min(1.f, std::fabs(speed) * 8.f);
			}
			if (kind == 3) {  // the needle: the highs go with the speed
				const float hz = 18000.f * std::pow(clampf(speed, 0.02f, 1.f), 1.4f);
				stopTone[0].set(hz, sr);
				stopTone[1].set(hz, sr);
				yl = stopTone[0].lp(yl);
				yr = stopTone[1].lp(yr);
			}
			float wgt = k(E_TAPESTOP, 3) * a * lv;
			l = mixIn(l, yl, wgt);
			r = mixIn(r, yr, wgt);
		}
		if (engage(E_RADIO)) {
			float a = amount[E_RADIO];
			float hz = expMap(k(E_RADIO, 0), 500.f, 3000.f);
			// (lot 23) The dose goes on past 33 % (all of it was there): a narrower band, a bit less.
			const float far = a - 0.6f, tight = 1.3f * std::exp2(2.f * far);
			float step = 12.f / std::exp2(radioBits(k(E_RADIO, 2)) - 2.f * far);
			float wgt = k(E_RADIO, 3) * std::min(1.f, a * 3.f) * lv;
			float n = hiss.white() * k(E_RADIO, 1) * (0.25f + 0.9f * k(E_RADIO, 1));  // (lot 23) up to 13 dB more: it was not heard
			float wet[2];
			for (int ch = 0; ch < 2; ch++) {
				radio[ch].set(hz, tight, sr);
				float x = ch ? r : l;
				radio[ch].process(x + n);
				float y = soft(2.f * radio[ch].bp, 6.f);
				y = step * core::fast::roundExact(y / step);
				wet[ch] = 0.5f * y;
			}
			// (2026-11-19, reana3) The narrow band left a hole of 12 dB in the
			// master: the wet back near the dry (the band and the grit kept).
			if (autoLevel) {
				float ag = agRadio.step(l, r, wet[0], wet[1], agK) * ORAGE_RADIO_MAKEUP * (1.f - 0.6f * std::max(0.f, far));  // (lot2012 orage2) makeup
				wet[0] *= ag;
				wet[1] *= ag;
			}
			const float dryL = l, dryR = r;
			l = mixIn(l, wet[0], wgt);
			r = mixIn(r, wet[1], wgt);
			if (!(lowKeepOff & 4u))  // (lot 0812F finitions) Select + pad takes it off
				keepRadio.apply(dryL, dryR, l, r, sr, std::min(1.f, a * 10.f));  // (lot 0812B basse) the kick and the bass stay
		}
	}

	// --- RISERS ---------------------------------------------------------------------
	static float barsOf(int position) { return static_cast<float>(1 << clampi(position, 0, 4)); }
	void risers(float& l, float& r, const Clock& c) {
		float lv = level(F_RISER);
		float addL = 0.f, addR = 0.f;
		riserShown = 0.f;
		for (int i = 0; i < 8; i++) {
			int e = E_NOISEUP + i;
			RiserVoice& v = voice[i];
			if (!v.on) {
				running[e] = false;
				continue;
			}
			running[e] = true;
			float a = amount[e] * lv;
			bool oneShot = e == E_IMPACT || e == E_SUBDROP;
			if (!oneShot && amount[e] <= 0.f && !v.external && v.t > 0.005f) {
				v.on = false;
				continue;
			}
			if (v.stopping) {
				v.fade -= 1.f / (0.003f * sr);
				if (v.fade <= 0.f) {
					v.on = false;
					continue;
				}
			}
			float p = v.progress(c);
			if (!oneShot && e != E_DOWNLIFT && !v.siren)
				riserShown = std::max(riserShown, p);
			// The landing: the last 2 ms fade, so that the riser ends on the downbeat.
			bool lands = e != E_DOWNLIFT && !oneShot && !v.siren;
			if (lands && !v.external) {
				double left = (v.land - c.pos) * c.spt;  // samples to the downbeat
				float target = left <= 0.0 ? 0.f : clampf(static_cast<float>(left / (0.002 * sr)), 0.f, 1.f);
				v.fade = std::min(v.fade, target);
				if (left <= 0.0) {
					v.on = false;
					continue;
				}
			}
			if (e == E_DOWNLIFT && p >= 1.f) {
				v.on = false;
				continue;
			}
			float yl = 0.f, yr = 0.f;
			switch (e) {
				case E_NOISEUP: {
					float wdt = k(e, 3);
					float n1 = v.n1.white(), n2 = v.n2.white();
					float top = expMap(k(e, 1), 3000.f, 15000.f);
					float hz = expMap(p, 220.f, top);
					// (lot 23) The band is narrow while it is low: its level given back there (the first
					// half of the rise was 20 to 44 dB under the music, silent).
					float amp = 2.5f * k(e, 2) * std::pow(p, 1.35f) * std::pow(top / hz, 0.4f) * a * buildPulse(v.y, c.pos, p, 0.6f, sr);
					for (int ch = 0; ch < 2; ch++) {
						v.f[ch].set(hz, 0.8f + 2.f * p, sr);
						float x = ch ? lerpf(n1, n2, 0.5f + 0.5f * wdt) : lerpf(n1, n2, 0.5f - 0.5f * wdt);
						v.f[ch].process(x);
						// (lot 23) The air over the band comes with the rise (whole from the start, it hissed at
						// 12 kHz first and got darker as it climbed).
						(ch ? yr : yl) = (v.f[ch].bp + (0.03f + 0.3f * p) * v.f[ch].hp + airSample(v.y.air[ch], x, p, sr)) * amp;
					}
					break;
				}
				case E_PITCHUP: {
					if (ks(e, 1) == kPitchUpShepard) {  // (SONS4) SHEPARD
						shepardSample(v.x, p, 1.f + barsOf(ks(e, 0)), c.root, 0.3f * k(e, 3), sr, yl, yr);
						float amp = 1.9f * k(e, 2) * (0.25f + 0.75f * std::pow(p, 1.2f)) * a;
						yl *= amp;
						yr *= amp;
						break;
					}
					float base = 440.f * std::exp2((48.f + c.root - 69.f) / 12.f);
					float oct = 1.f + clampi(ks(e, 1), 0, 2);
					float hz = base * std::exp2(oct * p * p);
					float det = 0.3f * k(e, 3);
					float s2 = v.saw[2].step(hz * 0.5f, sr);
					float cut = std::min(hz * (2.f + 14.f * p), 0.4f * sr);
					float amp = 2.4f * k(e, 2) * (0.15f + 0.85f * std::pow(p, 1.2f)) * a * buildPulse(v.y, c.pos, p, 0.35f, sr);
					sawsSample(v.y, hz, det, sr, yl, yr);
					v.f[0].set(cut, 0.9f, sr);
					v.f[1].set(cut, 0.9f, sr);
					v.f[0].process(yl + 0.6f * s2);
					v.f[1].process(yr + 0.6f * s2);
					yl = v.f[0].lp * amp;
					yr = v.f[1].lp * amp;
					break;
				}
				case E_SWEEP: {
					// (lot 23) The dose says how high it climbs (30, 60 and 100 % were the same): 60 % as before, 100 % three times.
					const float top = clampf(expMap(k(e, 1), 800.f, 8000.f) * std::exp2(4.f * (std::min(1.f, a) - 0.6f)), 200.f, 14000.f);
					float hz = expMap(p, 20.f, top);
					float q = 0.707f + 3.f * k(e, 2) * p;
					float wgt = k(e, 3) * std::min(1.f, a * 4.f) * v.fade;
					for (int ch = 0; ch < 2; ch++) {
						sweep1[ch].set(hz, q, sr);
						sweep2[ch].set(hz, 0.707f, sr);
						float x = ch ? r : l;
						sweep1[ch].process(x);
						sweep2[ch].process(sweep1[ch].hp);
						(ch ? r : l) = mixIn(x, sweep2[ch].hp, wgt);
					}
					break;
				}
				case E_IMPACT: {
					float size = lerpf(0.3f, 2.5f, k(e, 0));
					float t = v.t;
					if (t > 6.f * size) {
						v.on = false;
						break;
					}
					float n1 = v.n1.white(), n2 = v.n2.white();
					impactSample(v.y, v.phase, t, size, k(e, 1), k(e, 3), c.root, n1, n2, sr, yl, yr);
					float amp = 3.4f * k(e, 2) * clampf(t / 0.0005f, 0.f, 1.f) * lv * v.gain;
					yl *= amp;
					yr *= amp;
					break;
				}
				case E_SUBDROP: {
					static const float kLen[3] = {48.f, 96.f, 192.f};
					float len = kLen[clampi(ks(e, 0), 0, 2)] * c.spt / sr;
					float t = v.t;
					if (t >= len) {
						v.on = false;
						break;
					}
					float x = t / len;
					float hz = expMap(x, expMap(k(e, 1), 50.f, 160.f), 28.f);
					v.phase[0] += hz / sr;
					v.phase[0] -= std::floor(v.phase[0]);
					float atk = clampf(t / 0.002f, 0.f, 1.f);
					float drv = 1.f + 3.f * k(e, 3);
					float s = std::tanh(std::sin(kTwoPi * v.phase[0]) * drv) / std::tanh(drv);
					float y = s * 3.5f * k(e, 2) * std::pow(1.f - x, 1.5f) * atk * lv * v.gain;
					yl = yr = y;
					break;
				}
				case E_DOWNLIFT: {
					if (ks(e, 3) == DLK_SHEPARD) {  // (SONS4) the Shepard falling
						shepardSample(v.x, p, -(1.f + barsOf(ks(e, 0))), c.root, 0.f, sr, yl, yr);
						float amp = 1.1f * k(e, 2) * std::pow(1.f - p, 0.8f) * clampf(v.t / 0.005f, 0.f, 1.f) * a;
						yl *= amp;
						yr *= amp;
						break;
					}
					if (ks(e, 3) == DLK_WHOOSH) {  // (SONS4) a passage left to right
						whooshSample(v.x, p, k(e, 1), v.n1.white(), v.n2.white(), sr, yl, yr);
						float amp = 2.2f * k(e, 2) * a;
						yl *= amp;
						yr *= amp;
						break;
					}
					if (ks(e, 3) == DLK_REESE) {  // (lot 9) three saws that beat, an octave down, closing
						const float base = 440.f * std::exp2((36.f + static_cast<float>(c.root) - 69.f) / 12.f - p);
						const float s0 = v.saw[0].step(base * 0.9883f, sr), s1 = v.saw[1].step(base * 1.0125f, sr), s2 = v.saw[2].step(base * 1.0021f, sr);
						const float cut = expMap(1.f - p, 90.f, expMap(k(e, 1), 400.f, 6000.f));
						const float amp = 2.f * k(e, 2) * std::pow(1.f - p, 0.4f) * clampf(v.t / 0.006f, 0.f, 1.f) * a;
						v.f[0].set(cut, 1.2f, sr);
						v.f[1].set(cut, 1.2f, sr);
						v.f[0].process(s0 + 0.8f * s2);
						v.f[1].process(s1 + 0.8f * s2);
						yl = v.f[0].lp * amp;
						yr = v.f[1].lp * amp;
						break;
					}
					float hz = expMap(1.f - p, 200.f, expMap(k(e, 1), 4000.f, 14000.f));
					// (v6 textures) its noise comes in over 15 ms (5 before: a click on a held chord)
					float amp = 2.5f * k(e, 2) * std::pow(1.f - p, 1.5f) * clampf(v.t / 0.015f, 0.f, 1.f) * a;
					v.f[0].set(hz, 0.9f, sr);
					v.f[1].set(hz, 0.9f, sr);
					v.f[0].process(v.n1.white());
					v.f[1].process(v.n2.white());
					yl = v.f[0].lp * amp;
					yr = v.f[1].lp * amp;
					break;
				}
				case E_ROLL: {
					int rate = p < 0.25f ? 24 : p < 0.5f ? 12 : p < 0.75f ? 6 : 3;
					if (c.tickNow && c.tick >= v.startTick && (static_cast<int64_t>(std::llround(v.land)) - c.tick) % rate == 0) {  // on the grid of its landing, not of the press
						v.hit = 1.f;
						snareHit(v.y, c.tick % kPPQN == 0, v.n2);
					}
					v.hit *= std::exp(-1.f / ((rate <= 3 ? 0.032f : rate <= 6 ? 0.045f : 0.06f) * sr));
					float n1 = v.n1.white(), n2 = v.n2.white();
					snareSample(v.y, v.hit, 1.f + k(e, 3) * p, k(e, 1) + 0.35f * p * (1.f - k(e, 1)), n1, n2, sr, yl, yr);
					float amp = 4.8f * k(e, 2) * (0.25f + 0.75f * p) * a;
					yl *= amp;
					yr *= amp;
					break;
				}
				case E_REVCYM: {
					if (v.siren) {  // (SONS4) the dub siren, held
						double per = kSirenTicks[clampi(ks(e, 0), 0, 4)];
						double ph = (c.pos - v.start) / per;
						if (siren(e))
							v.sirenKind = ks(e, 3);
						float y = sirenSample(v.x, static_cast<float>(ph - std::floor(ph)), v.sirenKind, k(e, 1), sr, 2.f * g(G_SIREN_BEND) * amount[e]);
						yl = yr = y * 0.9f * k(e, 2) * clampf(v.t / 0.005f, 0.f, 1.f) * a;
						break;
					}
					float n1 = v.n1.white(), n2 = v.n2.white();
					cymbalSample(v.y, p, k(e, 1), n1, n2, sr, yl, yr);
					float amp = 2.5f * k(e, 2) * p * p * p * a;
					yl *= amp;
					yr *= amp;
					break;
				}
				default: break;
			}
			v.t += 1.f / sr;
			addL += yl * v.fade;
			addR += yr * v.fade;
		}
		if (addL != 0.f || addR != 0.f || anyRiserOn()) {
			l += riserDc[0].process(addL);
			r += riserDc[1].process(addR);
		}
	}
	/// (SONS4) REVCYM is the dub siren (Risers2.hpp): held, it does not land.
	bool siren(int e) const { return e == E_REVCYM && ks(E_REVCYM, 3) >= RCK_SIREN_UP; }
	/// (2026-11-18, fix2) The REVCYM voice that sounds is a siren (fixed at its start).
	bool sirenVoice(int e) const { return e == E_REVCYM && voice[e - E_NOISEUP].on && voice[e - E_NOISEUP].siren; }
	bool anyRiserOn() const {
		for (const RiserVoice& v : voice)
			if (v.on)
				return true;
		return false;
	}

	// --- the intensity macro (the strip with nothing held) ------------------------------
	void macroStage(float& l, float& r) {
		macroSend[0] = macroSend[1] = 0.f;
		float m = macro;
		if (m <= 0.f) {
			agMacro.reset();
			return;
		}
		const float inL = l, inR = r;
		// (2026-11-17, fix) In m (was m * m: 32 Hz at half travel, the first half did nothing).
		float hz = 15.f * core::fast::pow(320.f / 15.f, clampf(m, 0.f, 1.f));  // (r4 perf) expMap, fast
		float d = 0.4f * m;
		float drive = 1.f + 2.5f * m;
		float makeup = core::fast::exp(kMacroMakeup * m);  // (r4 perf)
		for (int ch = 0; ch < 2; ch++) {
			macroHp[ch].set(hz, 0.707f, sr);
			float x = ch ? r : l;
			macroHp[ch].process(x);
			float y = macroHp[ch].hp;
			y = (1.f - d) * y + d * soft(y * drive, 5.f) / std::sqrt(drive);
			macroSend[ch] = 0.35f * m * y;
			// (2026-11-18, fix2) The level the high-pass and the drive take away
			// given back (-1.7 dB at half, -2.8 at the top): the TENSION
			// brightens without lowering ORAGE (the rack's ENERGY raised BRUME and
			// ORAGE took it back: 1.5 dB of travel for the whole strip).
			(ch ? r : l) = y * makeup;
		}
		if (autoLevel) {  // (v6) the catch-up (autoLevel off: the stage as before, the tests)
			float cg = agMacro.step(inL, inR, l, r, agK);
			float top = core::fast::exp(kMacroCatchDb * 0.11512925f * m);
			cg = cg < 1.f ? 1.f : (cg > top ? top : cg);
			l *= cg;
			r *= cg;
		}
		// (lot 23) Its first quarter is the crossfade from the dry, as the effects': let go quickly on the 1 it stepped
		// (0.2 to 0.9 V: the high-pass was still turning when the stage stopped).
		if (m < 0.25f) {
			l = inL + 4.f * m * (l - inL);
			r = inR + 4.f * m * (r - inR);
		}
	}

	// --- SPACE ------------------------------------------------------------------------
	/// Lexicon program settings, quantised so that the network is set again only
	/// when something moved.
	static void lexSet(lex224::Params& p, int program, float seconds, float trebleHz, int predelayMs) {
		p.net.program = program;
		p.net.bassTime = p.net.midTime = core::fast::roundExact(seconds * 20.f) / 20.f;
		p.net.trebleHz = core::fast::roundExact(trebleHz / 50.f) * 50.f;
		p.net.predelayMs = predelayMs;
		p.mix = 1.f;
	}
	/// (2026-11-05, son) The character of the five 224s, FX 5/5: the bass time
	/// against the mid time, the diffusion, the mode enhancement. At their rest
	/// (x1, 21, NORMAL) the network gets exactly what lexSet gave it before.
	void lexCharacter(lex224::Params& p) const {
		float ratio = lexBassRatio(lexBass);
		if (ratio != 1.f)
			p.net.bassTime = core::fast::roundExact(clampf(p.net.midTime * ratio, 0.2f, 100.f) * 20.f) / 20.f;
		p.net.diffusion = lexDiffusion(lexDiff);
		static const int kRate[kLexModSteps] = {2, 1, 2, 2, 6};
		static const int kShift[kLexModSteps] = {1, 1, 1, 4, 6};
		int m = clampi(lexMod, 0, kLexModSteps - 1);
		p.net.modeEnhancement = m > 0;
		p.net.keepTail = true;  // (an2212 moteurs) turned while it rings: the tail stays (it was emptied in one sample)
		p.net.enhanceRate = kRate[m];
		p.net.pitchShift = kShift[m];
	}
	static constexpr float kRvbTimeDefault = 3.4641016f;  // (v10) expMap(0.5, 1, 12): Rvb Time's default
	/// A space effect keeps running while its tail sounds.
	bool spaceRun(int e, float wl, float wr, float threshold) {
		SpaceTail& t = tail[e - E_REVERB];
		float x = std::fabs(wl) + std::fabs(wr);
		t.peak = std::max(x, t.peak * 0.9995f);
		bool fed = amount[e] > 0.f || (e == E_REVERB && macro > 0.f);
		if (fed || t.peak > threshold)
			t.quiet = 0;
		else if (++t.quiet > static_cast<int>(0.3f * sr))
			return false;
		return true;
	}
	void specStart() {
		specOn = true;
		spec->reset();
		specDose = specRel = 0.f;
		for (auto& ch : specTone)
			for (OnePole& p : ch)
				p.reset();
	}
	/// (lot 6, effets) FREEZE at SPECTRUM: the partials of the moment held still, each at its
	/// own frequency (a tone, where the 224's hall is a room that hums), then let die over Frz Rel.
	void spectrum(float l, float r, float a, float lv, float& wetL, float& wetR) {
		constexpr float set[sons3::kSpecKnobs] = {1.f, 0.6f, 0.5f, 0.f, 0.32f, 0.5f, 0.f, 0.f};
		float q[sons3::kSpecKnobs];
		for (int i = 0; i < sons3::kSpecKnobs; i++)
			q[i] = set[i];
		q[sons3::SK_FREEZE] = freezeGrab && specFrz ? 0.f : 1.f;  // it listens for an eighth, then holds
		spec->process(l, r, q);
		if (a > 0.f) {
			specDose += (a - specDose) * std::min(1.f, 1.f / (0.02f * sr));
			specRel += (1.f - specRel) * std::min(1.f, 1.f / (0.02f * sr));
		}
		else
			specRel *= std::exp(-6.9078f / (lerpf(1.f, 8.f, k(E_FREEZE, 2)) * sr));
		const float hz = expMap(k(E_FREEZE, 1), 2000.f, 10000.f), gain = spec->fz * specDose * specRel * k(E_FREEZE, 3) * lv * ORAGE_SPEC_TRIM * tailFade[E_FREEZE - E_REVERB];
		float y[2] = {l, r};
		for (int ch = 0; ch < 2; ch++)
			for (OnePole& p : specTone[ch]) {
				p.set(hz, sr);
				y[ch] = p.lp(y[ch]);
			}
		wetL += gain * y[0];
		wetR += gain * y[1];
		if (a <= 0.f && specRel < 0.0005f && !freezeGrab) {
			specOn = false;
			running[E_FREEZE] = lexOn;
		}
	}
	void space(float& l, float& r, const Clock& c) {
		float lv = level(F_SPACE);
		float dryL = l, dryR = r;
		float wetL = 0.f, wetR = 0.f;
		// (2026-11-17, fix) TAILS / UNLATCH: each space fading is emptied at
		// the end of its fade, dosed or not (it starts clean if still played).
		for (int i = 0; i < kPerFamily; i++) {
			if (tailStep[i] <= 0.f)
				continue;
			tailFade[i] -= tailStep[i];
			if (tailFade[i] <= 0.f) {
				tailFade[i] = 1.f;
				tailStep[i] = 0.f;
				int e = E_REVERB + i;
				start(e);
				if (e == E_DELAY)
					dlyTime.v = 0.f;
				running[e] = amount[e] > 0.f;
				if (running[e])  // still played: it comes back in over the next 30 ms
					tailFade[i] = 0.f, tailStep[i] = -1.f / (0.03f * sr);
			}
		}
		for (int i = 0; i < kPerFamily; i++)
			if (tailStep[i] < 0.f) {
				tailFade[i] -= tailStep[i];
				if (tailFade[i] >= 1.f)
					tailFade[i] = 1.f, tailStep[i] = 0.f;
			}
		float mono = 0.5f * (l + r);
		lex224::Outputs lo;
		auto lexRun = [&](int e, lex224::Engine& eng, lex224::Params& p, float sl, float sr2, float gain) {
			lexCharacter(p);
			lex224::Inputs in;
			in.left = sl;
			in.right = sr2;
			eng.process(p, in, lo);
			gain *= tailFade[e - E_REVERB];
			float yl = lo.out[0] * gain, yr = lo.out[2] * gain;
			wetL += yl;
			wetR += yr;
			if (!spaceRun(e, yl, yr, 1e-4f))
				running[e] = false;
		};
		if (engage(E_REVERB) || macro > 0.f) {
			if (!running[E_REVERB]) {
				start(E_REVERB);
				running[E_REVERB] = true;
			}
			float a = amount[E_REVERB];
			lex224::Params p;
			float rt = expMap(k(E_REVERB, 0), 1.f, 12.f);
			lexSet(p, lex224::LARGE_HALL_B, rt, expMap(k(E_REVERB, 1), 600.f, 14000.f),
			       static_cast<int>(24.f + 120.f * k(E_REVERB, 2)));
			// (v10) A longer time no longer means louder: past its default (3.5 s) the
			// return comes down as the energy a hall holds grows (sqrt of the time;
			// Rvb Time at the top was +6.4 LU, everything at the top +8.3 dB, 8.8 V).
			float rtTrim = rt > kRvbTimeDefault ? std::sqrt(kRvbTimeDefault / rt) : 1.f;
			const float pa = autoLevel ? a * ORAGE_RVB_PAD : a;  // (lot2012 orage2) the pad's send only
			lexRun(E_REVERB, *rvb, p, l * pa + macroSend[0], r * pa + macroSend[1], k(E_REVERB, 3) * lv * rtTrim);
		}
		if (engage(E_DELAY)) {
			float a = amount[E_DELAY];
			static const float kTicks[6] = {6.f, 12.f, 18.f, 24.f, 36.f, 48.f};
			float target = kTicks[clampi(ks(E_DELAY, 0), 0, 5)] * c.spt;
			if (dlyTime.v <= 0.f)
				dlyTime.v = target;
			float d = dlyTime.step(target);
			float fb = 0.9f * k(E_DELAY, 1);
			float hz = expMap(k(E_DELAY, 2), 1500.f, 12000.f);
			dlyTone[0].set(hz, sr);
			dlyTone[1].set(hz, sr);
			// (lot 23) Tone colours each repeat from the first (it was in the loop alone: nothing to hear
			// before the second), and the lows stay with the dry (150 Hz).
			float outL = dlyTone[0].lp(dlyL.tapHermite(d)), outR = dlyTone[1].lp(dlyR.tapHermite(d));
			float backL = outR, backR = outL;
			backL -= dlyLow[1].lp(backL);  // (2026-11-05, son) the high-pass of the loop, 110 Hz
			backR -= dlyLow[0].lp(backR);
			sendHp[0].process(mono * a);
			dlyL.push(soft(sendHp[0].hp + fb * backL, 10.f));
			dlyR.push(soft(fb * backR, 10.f));
			float gain = 1.35f * k(E_DELAY, 3) * lv * tailFade[E_DELAY - E_REVERB];
			wetL += outL * gain;
			wetR += outR * gain;
			if (!spaceRun(E_DELAY, outL, outR, 1e-4f))
				running[E_DELAY] = false;
		}
		else
			dlyTime.v = 0.f;  // the next throw starts at its time, with no glide
		if (engage(E_DUB)) {
			float a = amount[E_DUB];
			static const int kDiv[4] = {12, 18, 24, 36};
			int div = kDiv[clampi(ks(E_DUB, 0), 0, 3)];
			if (c.tickNow && c.tick % div == 0)
				dubClock = static_cast<int>(0.002f * sr);
			re201::Params p;
			p.mode = 9;  // MODE 10: heads 1 and 3, with the springs
			// Two heads in series: the loop reaches 1 near INTENSITY 0.27 without the
			// springs; with them (MODE 10) a little before (crash test: 0.27 rose to
			// -6.8 dBFS in 60 s with nothing fed). (2026-11-17, fix) kDubMax under it:
			// it spins long, it dies out.
			// (lot 23) Dub Ints from one echo to the longest: it stood at the top from half way.
			p.intensity = clampf(0.062f + 0.155f * std::sqrt(k(E_DUB, 1)) + 0.01f * a, 0.f, kDubMax);
			// (2026-11-18, fix2) A guard as SHIMMER's: above kDubGuard V rms in
			// the loop the INTENSITY is ridden down (a siren held in a DUB at
			// 100 %: +16 dB in the loop, then more than 40 s of tail).
			float dubRide = dubEnv > kDubGuard * kDubGuard ? kDubGuard / std::sqrt(dubEnv) : 1.f;
			p.intensity *= dubRide;
			p.echo = 0.8f;
			p.reverb = 0.35f;
			p.bass = lerpf(0.7f, 0.3f, k(E_DUB, 2));
			p.treble = lerpf(0.3f, 0.7f, k(E_DUB, 2));
			p.instrument = 0.5f;
			re201::Inputs in;
			in.instrument = mono * a;
			in.paOn = true;  // a plug in FROM P.A.: the echo alone
			in.clock = dubClock > 0 ? 5.f : 0.f;
			in.clockOn = true;
			if (dubClock > 0)
				dubClock--;
			re201::Outputs o;
			dub->process(p, in, o);
			dubEnv += (o.audio * o.audio - dubEnv) * agK;
			float y = o.audio * k(E_DUB, 3) * lv * tailFade[E_DUB - E_REVERB] * (autoLevel ? ORAGE_DUB_TRIM : 1.f);  // (lot2012 orage2)
			wetL += y;
			wetR += y;
			// (2026-11-17, fix) 0.05 (was 0.02): the hiss of the RE-201 (-66 dBFS,
			// peaks over 0.02) kept a DUB emptied by TAILS running for ever.
			if (!spaceRun(E_DUB, y, y, 0.05f))
				running[E_DUB] = false;
		}
		if (engage(E_FREEZE)) {
			float a = amount[E_FREEZE];
			bool held = a > 0.f;
			// (lot 6, effets) SPECTRUM, or the hall; the one pressed before rings out under the other.
			if (freezeGrab && held) {
				const bool want = ks(E_FREEZE, 0) == 3;
				if (want && !specOn)
					specStart();
				lexOn = lexOn || !want;
				specFrz = want;
			}
			if (specOn)
				spectrum(l, r, specFrz ? a : 0.f, lv, wetL, wetR);
			if (lexOn) {
				held = held && !specFrz;
				if (specFrz)
					a = 0.f;
				lex224::Params p;
				lexSet(p, lex224::SMALL_HALL_B, held ? 70.f : lerpf(1.f, 8.f, k(E_FREEZE, 2)), expMap(k(E_FREEZE, 1), 2000.f, 10000.f), 24);
				float send = freezeGrab ? a : 0.f;
				lexRun(E_FREEZE, *frz, p, l * send, r * send, k(E_FREEZE, 3) * lv * (autoLevel ? ORAGE_FRZ_TRIM : 1.f));  // (lot2012 orage2)
				if (!running[E_FREEZE]) {
					lexOn = false;
					running[E_FREEZE] = specOn;
				}
			}
		}
		if (engage(E_SHIMMER)) {
			float a = amount[E_SHIMMER];
			static const float kRatio[3] = {2.f, 1.5f, 4.f};
			// (2026-11-17, fix) The loop: Shm Fdbk at 100 % fed the octave back at
			// 0.6 (a loop gain over 1 with the 16 s plate: latched, it climbed to
			// the ceiling with nothing fed). Now shmFbMax(Shm Time) at the top (it spins long
			// and dies out) and a guard: above kShmGuard V rms of the plate the
			// octave fed back is ridden down (the tail never grows).
			shmEnv += (shmFb * shmFb - shmEnv) * agK;
			float ride = shmEnv > kShmGuard * kShmGuard ? kShmGuard / std::sqrt(shmEnv) : 1.f;
			sendHp[1].process(mono * a);  // (lot 23) the kick and the bass out of the plate (+3.1 dB under 120 Hz)
			const float sent = sendHp[1].hp;
			float shifted = shifter.process(sent + shmFbMax(k(E_SHIMMER, 0)) * k(E_SHIMMER, 2) * ride * shmFb, kRatio[clampi(ks(E_SHIMMER, 1), 0, 2)]);
			lex224::Params p;
			lexSet(p, lex224::VOCAL_PLATE, expMap(k(E_SHIMMER, 0), 2.f, 16.f), 6000.f, 0);
			float beforeL = wetL, beforeR = wetR;
			float shmGain = 1.4f * k(E_SHIMMER, 3) * lv;
			lexRun(E_SHIMMER, *shm, p, 0.5f * sent + shifted, 0.5f * sent + shifted, shmGain);
			shmFb = 0.5f * ((wetL - beforeL) + (wetR - beforeR)) / std::max(0.05f, shmGain * tailFade[E_SHIMMER - E_REVERB]);
			shmFb = clampf(shmFb, -kShmFbClamp, kShmFbClamp);
		}
		if (engage(E_SPRING)) {
			float a = amount[E_SPRING];
			sendHp[2].process(mono * a);
			float x = 0.2f * sendHp[2].hp;
			const float hit = k(E_SPRING, 1);
			if (hit > 0.f && a > 0.f && springA <= 0.f)  // (lot 9) Spr Hit: the tank knocked as the pad comes down
				springHit = 1.f;
			springA = a;
			if (springHit > 0.f) {
				x += springHit * hit * ORAGE_SPR_HIT * (0.5f + knock.white());
				springHit = springHit < 1e-4f ? 0.f : springHit * 0.995f;
			}
			float s0 = springs[0]->step(x), s1 = springs[1]->step(x), s2 = springs[2]->step(x);
			float hz = expMap(k(E_SPRING, 0), kSpringLow, kSpringHigh);
			springTone[0].set(hz, sr);
			springTone[1].set(hz, sr);
			float gain = 2.f * k(E_SPRING, 3) * lv * tailFade[E_SPRING - E_REVERB];
			float yl = springTone[0].lp(s0 + 0.5f * s1) * gain, yr = springTone[1].lp(s2 + 0.5f * s1) * gain;
			wetL += yl;
			wetR += yr;
			if (!spaceRun(E_SPRING, yl, yr, 1e-4f))
				running[E_SPRING] = false;
		}
		if (engage(E_WASH)) {
			float a = amount[E_WASH];
			float hz = expMap(k(E_WASH, 1), 80.f, 1500.f);
			washHp[0].set(hz, 0.707f, sr);
			washHp[1].set(hz, 0.707f, sr);
			washHp[0].process(l * a);
			washHp[1].process(r * a);
			lex224::Params p;
			lexSet(p, lex224::SMALL_HALL_A, expMap(k(E_WASH, 0), 4.f, 35.f), expMap(k(E_WASH, 2), 1500.f, 9000.f), 60);
			lexRun(E_WASH, *wash, p, washHp[0].hp, washHp[1].hp, k(E_WASH, 3) * lv);
		}
		if (engage(E_ROOM)) {
			float a = amount[E_ROOM];
			lex224::Params p;
			lexSet(p, lex224::ROOM_A, expMap(k(E_ROOM, 0), 0.6f, 2.5f), expMap(k(E_ROOM, 1), 700.f, 14000.f), 24);
			const float gate = k(E_ROOM, 2), beforeL = wetL, beforeR = wetR;
			sendHp[3].process(l * a);
			sendHp[4].process(r * a);
			lexRun(E_ROOM, *room, p, sendHp[3].hp, sendHp[4].hp, 1.35f * k(E_ROOM, 3) * lv);
			if (gate > 0.f) {  // (lot 2512, machines) GATE: a hit opens the room (0.45 s .. 80 ms), then it is cut
				const float x = std::fabs(l) + std::fabs(r);
				gateFast += (x - gateFast) * (x > gateFast ? 0.02f : 0.0008f) * 48000.f / sr;
				gateSlow += (x - gateSlow) * 0.00025f * 48000.f / sr;
				if (gateFast > 1.5f * gateSlow + 0.05f && gateHeld < 0.75f * gateLen) {
					gateLen = expMap(gate, 0.45f, 0.08f) * sr;
					gateHeld = gateLen;
				}
				gateHeld = std::max(0.f, gateHeld - 1.f);
				const float to = gateHeld > 0.f ? 1.f : 1.f - std::min(1.f, 5.f * gate);
				roomGate += (to - roomGate) * (to > roomGate ? 0.02f : 0.002f) * 48000.f / sr;
				wetL = beforeL + (wetL - beforeL) * roomGate;
				wetR = beforeR + (wetR - beforeR) * roomGate;
			}
		}
		if (sendOnly()) {
			l = wetL;
			r = wetR;
		}
		else {
			// (lot2012 orage2) REVERB, DUB, FREEZE held: +2 to +3 dB over the dry
			// at 100 %. The dry steps back as they come in (and their returns trimmed).
			float duck = 1.f;
			if (autoLevel)
				duck = 1.f - ORAGE_SPACE_DUCK * clampf(std::max(std::max(amount[E_REVERB], 0.5f * amount[E_SHIMMER]), std::max(amount[E_DUB], amount[E_FREEZE])), 0.f, 1.f);
			l = dryL * duck + wetL;
			r = dryR * duck + wetR;
		}
	}
};

}  // namespace orage
