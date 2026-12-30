#pragma once
// FORÊT — the engine: the sequencer, the eight voices and the mixer. Pure
// C++17, no Rack dependency, nothing allocated or locked.
//
// Time is Push Core's: 24 ticks a quarter note, a sixteenth every six ticks,
// the off-beat sixteenths delayed by the global swing as in every instrument
// (machine::stepStarts). A hit is placed in fractions of a tick (micro-timing
// in 1/24 of a step, ratchets dividing the step) and fired on its sample: the
// tick it falls in turns it into a delay in samples, from the length of the
// last tick (or the tempo before the first one).
//
// Each step of each track is decided once, at the first tick where its
// earliest hit can fall (half a step before the step, for a step played early):
// its condition, then its probability. PRE and NEI read the last result of
// the same track and of the track before it.
//
// The voice of a track is layers summed (step 1: the Circuit layer, the
// library voice), then its effect chain (step 2: TrackChain of Fx.hpp: drive,
// filter, destroy, EQ, amp envelope; the pitch envelope, the LFO and the
// pressure on the voice's controls), then LEVEL, the duck, PAN and the two
// sends; the master bus (MasterBus: echo, reverb, glue, tape) before the
// soft clip. Later steps insert the Sample and Modal layers in
// Engine::process() before the chain. (2026-11-02) Each track may have an
// insert of the house between its chain and LEVEL (Engine::trackIns).
//
// The side chain: each hit of the track M_SC_TRACK (track 1, the kick, by
// default) raises Engine::kickEnv to its velocity in about a millisecond,
// which then falls over SC Rel (sidechain()). A track's Duck lowers it by
// that much; FX Duck lowers the returns. It is published (Surface::
// kickEnvelope()) for the machines that will duck under FORET's kick.
//
// TUNE in Core's key (Scale.hpp, 27/10/2026): a track whose bit is set in
// scaleMask reads its TUNE (the param, a lock, its alternate sound) as a
// degree of `key` and plays the free TUNE of that degree's note
// (TrackVoice::scaleTune, kept until the value, the voice, the key or GLIDE
// moves); a MOD jack on TUNE (params - base) is added after, freely, as the
// pitch envelope, the LFO and the pressure (Controls::pitch) are. No bit set:
// TUNE is read as it always was, to the sample.
#include "Fx.hpp"
#include "../../core/ExportRelease.hpp"
#include "../../core/SepFade.hpp"  // (v1 coherence) an own jack fades in / out of the mix
#include "Dynamics.hpp"
#include "../../core/Insert.hpp"
#include "../../core/Doze.hpp"  // (r4 perf) a track asleep in silence
#include "../../core/InsertMod.hpp"  // (2026-11-13, ultime v2_a) the master insert's main settings as MOD targets
#include "Pattern.hpp"
#include "VoiceLevels.hpp"  // (lot 25) the level of each voice, VEL>TONE
#include "Scale.hpp"
#include "../../core/BassLink.hpp"  // (lot1512 son, 4) K.BASS: the kick on the bass's note
#include "../../core/Feel.hpp"  // (2026-11-17, SONS3 jeu) HUMAN
#include "../../core/Tuning.hpp"  // (2026-11-17, SONS3 jeu) TUNING
#include "../../core/PlayDir.hpp"  // (reanalyse 4, manques) DIRECTION
#include "../LevelMatch.hpp"  // (r4) the K weighting of what a hit gives
#include "Layers.hpp"  // (v3 couches) the SAMPLE and MODAL layers of a track

#include <cmath>
#include <cstdint>

namespace foret {

static_assert(DI_COUNT == core::InsertState::kDirtVals, "(29/12) the drive's place and the fold of a track (Dirt.hpp) fill the insert state's room");

/// (reana3) Stopped, a resonance above this falls to it over this long (Engine::control).
constexpr float kStopQuenchReso = 0.6f;  // (0.8 + DRIVE: LADDER still sang 1 s after)
constexpr float kStopQuenchSeconds = 0.25f;

constexpr int kTicksPerStep = 6;
constexpr int kTicksPerBar = 96;  // (lot2012 mesure) 16 steps: FORET's patterns, AUTO FILL, barSamples (step 2); the bar line is core::meter
constexpr int kScope = 96;          // points of the waveform of a track on the panel
constexpr int kScopeBlock = 48;     // samples a point

/// (lot1512 liste, 18) Hold in musical time: its six lengths (in beats) and their names.
constexpr int kHoldSyncSteps = 6;
constexpr float kHoldSyncBeats[kHoldSyncSteps] = {0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f};
constexpr const char* kHoldSyncNames[kHoldSyncSteps] = {"1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars"};
inline int holdSyncIndex(float hold) {
	int i = static_cast<int>(hold * kHoldSyncSteps);
	return i < 0 ? 0 : (i >= kHoldSyncSteps ? kHoldSyncSteps - 1 : i);
}
inline float holdSyncBeats(float hold) { return kHoldSyncBeats[holdSyncIndex(hold)]; }

/// What the engine needs from Push Core at each call.
struct Clock {
	bool running = false;
	float swing = 0.f;  // 0..1
	float bpm = 120.f;
};

/// Where the locks of a hit come from.
enum LockFrom : uint8_t { FROM_NONE, FROM_STEP, FROM_ALT };

/// A small fixed queue.
template <typename T, int N>
struct FixedList {
	T item[N];
	int count = 0;
	uint32_t lost = 0;  // (final) what did not fit (a hit lost): counted, no longer silent
	bool push(const T& t) {
		if (count >= N) {
			lost++;
			return false;
		}
		item[count++] = t;
		return true;
	}
	void removeAt(int i) {
		item[i] = item[--count];
	}
	void clear() { count = 0; }
};

/// (ultime, 2026-11-13) What MOD can move beyond the Rack params: each
/// track's SEND A and SEND B to Core, its insert's dose and five main
/// settings. The surface writes them after the params in what plays
/// (PushForet.hpp: `played`, kParams + these) and hands them to the engine
/// (Engine::ext) while a jack or a route acts; null = the state itself.
/// (2026-11-13, ultime v2_a) then the main settings of the master bus's insert
/// (MST INSERT, every effect: core/InsertMod.hpp's table, XV_BUS + its place).
/// (lot 0812F, insertb) then each track's SLOT B: its dose and five main
/// settings, at the end (refs and lanes of before do not move).
enum ModExt { XV_SENDA = 0, XV_SENDB = XV_SENDA + kTracks, XV_DOSE = XV_SENDB + kTracks, XV_INS = XV_DOSE + kTracks,
	XV_BUS = XV_INS + kTracks * core::kInsertMain, XV_DOSEB = XV_BUS + core::kInsertModCount, XV_INSB = XV_DOSEB + kTracks,
	kModExt = XV_INSB + kTracks * core::kInsertMain };

/// One track's sound: the layers, the effect chain, then the level and the pan.
struct TrackVoice {
	CircuitLayer circuit;
	// (lot1512 son, 4) K.BASS: the kick's TUNE for this hit, on the note of RACINE's line
	// (core::kickHzForBass), latched at the hit; -1 = none (the TUNE as ever).
	float bassTune = -1.f;
	// (v3 couches) The SAMPLE and MODAL layers (Layers.hpp), struck with the
	// circuit; their values are the track insert's (core::InsertState::lay).
	SampleVoice sampleLayer;
	ModalLayer modal;
	TrackChain fx;                  // step 2: what comes after the layers
	// (2026-11-19, r4 perf) The voice and its chain asleep after 1 s of silence
	// with no hit (core/Doze.hpp; a hit wakes it on its sample, a probe every 0.1 s).
	core::Doze doze;
	bool dozeHit = false;
	lib::Controls controls;       // what the voice plays now (base + locks + pressure)
	uint64_t lockMask = 0;        // locks of the hit that sounds (a bit a sound param): they hold until the next hit
	int movingCount = 0;
	Lock moving[kStepLocks];
	float lock[kPatternLockIds] = {};    // (ultime) the sound params, then the sends and the insert (LockExtra)
	float velocity = 0.f;
	float mute = 1.f;             // the gain of the mute, ramped
	float meter = 0.f;            // peak, falls by itself
	float flash = 0.f;            // seconds left of the trigger light
	float scopePeak = 0.f;
	int scopeCount = 0;
	float pressure = 0.f;         // a pad held in Play: added to CTRL 1
	// TUNE in Core's key (Scale.hpp): the free TUNE of the last degree read,
	// and what it was computed for.
	float scaleIn = -1.f, scaleC2 = -1.f, scaleTune = 0.5f;
	int scaleInst = -1;
	uint32_t scaleStamp = 0;
	// (2026-11-05, son) Core's "Analog character": each hit a little apart
	// from the one before (its pitch, its decay, its level, its noise), as
	// the circuits of a real machine never strike twice the same.
	core::AnalogRng hitRng;
	bool hitSeeded = false;
	float hitPitch = 0.f, hitDecay = 0.f, hitGain = 1.f;
	float rollPitch = 0.f;  // (v2 styles rythme) JEU: the octaves a hand roll's hits have climbed (0 on any other hit)
	// (lot 0812D, verrous, G2) The locks of a step that slide (Step::glide):
	// `slideMask` the locks moving from slideFrom to slideTo (or, a bit of
	// slideFree, to the control's own value) over slideLen samples.
	uint64_t slideMask = 0, slideFree = 0;
	float slideFrom[kPatternLockIds] = {}, slideTo[kPatternLockIds] = {};
	double slideAge = 0.0, slideLen = 0.0;
	int16_t slidePat = -1, slideStep = -1;

	/// Sound param `k` (kSoundParams) of this track: the lock of the hit, or the param.
	float value(const float* params, int track, int k) const {
		return ((lockMask >> k) & 1ull) ? lock[k] : params[soundParam(track, k)];
	}
};

struct Engine {
	Pattern patterns[kPatterns];
	int current = 0;            // the pattern that plays
	int queued = -1;            // the one that takes over on the next bar
	int64_t origin16 = 0;       // the sixteenth the playing pattern started on
	int64_t switchAt16 = -1;    // the sixteenth the queued one starts on (-1: none)
	bool fill = false;          // ENERGY at its top: the FILL conditions are true
	/// (2026-11-18, fix2) ENERGY moves the mix too: +-2 dB from its middle
	/// (the strip, the rack's, a transition's), FILL held as ENERGY 0.85. The
	/// hits it adds or thins hardly moved the loudness (the kick makes it:
	/// +0.0 LU from the bottom to the top on ELECTRO, TRAP, DUBTECH). At 0.5: 1.
	static constexpr float kEnergyDb = 4.f;
	float energyTilt() const {
		float e = fillHand ? std::max(energy, 0.85f) : energy;
		e = e < 0.f ? 0.f : (e > 1.f ? 1.f : e);
		if (e != tiltAt) {
			tiltAt = e;
			tiltGain = e == 0.5f ? 1.f : std::pow(10.f, kEnergyDb * (e - 0.5f) / 20.f);
		}
		return tiltGain;
	}
	mutable float tiltAt = 0.5f, tiltGain = 1.f;
	bool fillHand = false;      // FILL held (Clip's row): true for every track, an OFF one too
	/// (lot2012 foret2) AUTO FILL (AutoFill.hpp): the fill of bar `bar` of the scene, drawn by
	/// the surface before it plays. A place with a velocity plays that hit instead of the
	/// step; a bit of `mute` silences the step there. bar -1: none.
	/// (lot2012 mesure2) `len`: the bar's sixteenths (the rack's meter: 12 in 3/4, 24 in 12/8).
	static constexpr int kFillMax = 24;
	struct FillPlan {
		int64_t bar = -1;
		int len = 16;
		uint8_t vel[kTracks][kFillMax] = {};
		uint8_t ratch[kTracks][kFillMax] = {};
		uint8_t shape[kTracks][kFillMax] = {};
		uint32_t mute[kTracks] = {};
	};
	/// (lot2012 mesure2) THE RACK'S METER (core/Meter.hpp), set by the surface each tick:
	/// a bar is `barSteps` sixteenths, counted from the sixteenth `barOrigin16`. 4/4
	/// from 0: the bar of sixteen of before.
	int barSteps = 16;
	int64_t barOrigin16 = 0;
	/// On the bar line `bar16` of a meter that is not 4/4 from 0: a pattern whose first
	/// step no longer falls on the bar line (the meter changed under it) starts there
	/// again; a pattern of other bars (16 steps in 3/4) then turns against them, as
	/// asked (a polymeter). Called before the steps of that bar are decided.
	void meterAnchor(int64_t bar16) {
		if (switchAt16 >= 0 || bar16 <= origin16 || barSteps < 1)
			return;
		if ((bar16 - origin16) % barSteps != 0)
			origin16 = bar16;
	}
	FillPlan fillPlan;
	float energy = 0.5f;        // the touch strip: below 0.5 the soft steps thin out, above it ghosts come
	int morphBars = 0;          // MORPH: a new scene takes over in this many bars (0 = at once)
	// A rack transition (Surface::transition()): what FORET plays in it. All
	// neutral when there is none.
	int roll = 1;               // BUILD: every track but the kick at least this many hits a step
	bool rollKick = false;      // (lot 1212 jointures) BUILD: the kick rolls too (the hard and mental styles)
	bool cut = false;           // CUT: the last beat before the downbeat is silent
	uint8_t dropMask = 0;       // BREAKDOWN: these tracks are out
	uint8_t songDrop = 0;       // (lot 1212 jointures) SENTIER's section: the kick out (core/SongLink.hpp vary)
	float decayAdd = 0.f;       // BREAKDOWN: the tails open
	/// (corrjeu) ALL TRACKS (Track held + an encoder): an offset on that control of the
	/// eight tracks, added to what each one plays (its param or its lock), -1 .. 1.
	/// The params and the locks do not move. It glides (about 10 ms).
	enum AllControl { AL_CUTOFF, AL_RESO, AL_DECAY, AL_DRIVE, AL_ECHO, AL_VERB, AL_SENDA, AL_SENDB, AL_COUNT };
	float all[AL_COUNT] = {};
	float allNow[AL_COUNT] = {};
	bool allUsed() const {
		for (float v : all)
			if (v != 0.f)
				return true;
		return false;
	}
	void allGlide() {
		const float a = std::min(1.f, 100.f * kControlBlock / sampleRate);
		for (int k = 0; k < AL_COUNT; k++)
			if (allNow[k] != all[k]) {
				allNow[k] += (all[k] - allNow[k]) * a;
				if (std::fabs(allNow[k] - all[k]) < 1e-3f)
					allNow[k] = all[k];
			}
	}
	// A scene morph: while it lasts, each step comes from the scene that left
	// with a chance that falls from 1 to 0 over the morph.
	int morphFrom = -1;
	int64_t morphOrigin = 0, morphStart16 = 0, morphLen16 = 0;
	bool mute[kTracks] = {};
	float partOut[kTracks] = {};  // (lot1512 sounddesign) each track's sound this sample (volts, before its insert and pan)
	// (corr rythme, C14, A1) With muteTail: the tracks cut dry (Mute held + the
	// button twice), closed in 5 ms as a mute was before; heard again, cleared.
	bool muteDry[kTracks] = {};
	// (corr2 rythme, R1) Core's musical mute of the machine (Instrument::notesOff):
	// no new hit (the sequencer, a roll, LIANE, the hand), what rings rings on.
	bool notesOff = false;
	// (corr2 rythme, R3, U8) The dry cut of the machine (dryCutAll): the echo and
	// the reverb returns close in 5 ms and are emptied, the voices' tails choked;
	// they open again (from empty, 5 ms) once emptied. Every track cut dry by its
	// own gesture closes them too, until one is heard again.
	bool returnsCut = false;
	bool returnsAllDry = false;  // every track muted dry (computed at each sample)
	bool dryShutWas = false;     // (lot1512 niveaux, R3) the last sample's dry cut
	float dryOut = 1.f;          // (lot1512 niveaux, R3) the output's fade while cut dry (1: untouched)
	float dryHold = 0.f;         // (lot1512 niveaux, R3) seconds the machine's dry cut keeps the output shut
	void dryCutAll() {
		returnsCut = true;
		for (int t = 0; t < kTracks; t++)
			voice[t].fx.startChoke();
	}
	uint8_t solo = 0;           // a bit per track
	// (2026-11-02) A scene of Session says "nothing": the sequencer decides no
	// step (the clock still runs, the tails ring out, a hand still plays).
	bool resting = false;

	// The sequencer's own state.
	int64_t nextEval16[kTracks] = {};  // the next sixteenth to decide, per track
	bool lastCond[kTracks] = {};       // PRE: the last result of a conditional step
	int64_t skipOnce16[kTracks];       // a step written by Record while it was heard live
	uint32_t rng = 0x9E3779B9u;
	/// (2026-11-17, SONS3 jeu) HUMAN (core/Feel.hpp): set by the module before
	/// each tick; amount 0 = the hits of before, to the sample. Track 1 (the
	/// kick) is the anchor.
	core::feel::Params feel;
	core::feel::Hit human(int t, int64_t s) const { return core::feel::at(feel, t, s, t == 0 ? core::feel::ROLE_ANCHOR : core::feel::ROLE_ANY); }

	struct Hit {
		int track;
		double at;      // in ticks
		float vel;      // 0..1
		uint8_t from;   // LockFrom
		uint8_t pattern, step;
		// (lot 1412, condverrou) The locks of the step (bit = its place) whose
		// condition failed on this pass, and those of the next step (its slide G2).
		uint8_t lockOff = 0, nextOff = 0;
		float gain = 1.f;  // (lot2012 foret2) the hit's own gain (a flam's grace hit)
	};
	struct Fire {
		int track;
		int delay;      // samples
		float vel;
		uint8_t from, pattern, step;
		uint8_t lockOff = 0, nextOff = 0;  // (lot 1412, condverrou) as Hit's
		float gain = 1.f;  // (lot2012 foret2) as Hit's
	};
	FixedList<Hit, 128> pending;
	FixedList<Fire, 128> fires;

	// Clock.
	int64_t lastTick = -1;
	int samplesSinceTick = 0;
	float samplesPerTick = 1000.f;
	float sampleRate = 48000.f;
	core::SepFade sepFade[kTracks];  // (v1 coherence) a track's own jack: out of the mix over 4 ms
	int64_t stepsPlayed[kTracks] = {};  // hits fired, per track (tests, panel)
	int playingStep[kTracks];           // the step of each track the playhead is on, -1 = stopped
	/// (reanalyse 4, manques) DIRECTION of the steps (core/PlayDir.hpp), the
	/// machine's (Instrument::playDir, set by the module before each sample).
	int dir = core::DIR_FORWARD;
	/// (reanalyse 4) The step of track `tr` (t) read at sixteenth `pos` of its
	/// pattern: its SPEED, then the DIRECTION. "1" and FORWARD: pos % length.
	int stepAt(int t, const Track& tr, int64_t pos) const {
		int len = tr.length < 1 ? 1 : tr.length;
		return core::playDirIndex(dir, tr.speedStep(pos), len, static_cast<uint32_t>(t));
	}

	TrackVoice voice[kTracks];
	/// (r4, live) The trim of the scene that plays (core/SceneLevel.hpp: GEN and
	/// MUTATE keep the scene's level), on the mix as MASTER is. 1 = as before.
	float sceneGain = 1.f;
	/// (r4) What each track gives a hit, as it plays (its output after its
	/// level, squared, over the velocities squared of its hits, both fading
	/// over about eight seconds): the surface's estimate of a pattern's energy.
	double hitE[kTracks] = {}, hitW[kTracks] = {};
	float hitK = 1.f, hitKSr = -1.f;
	levelmatch::KWeight hitKw[kTracks];  // K-weighted, as the ear and LUFS weigh it (the kick's low end counts less)
	/// (r4) The mix before MASTER and the scene's trim, K-weighted: this
	/// sample's energy (mixNow) and its mean over about two seconds (mixE). The
	/// surface hears with them what a GEN / MUTATE really did to the level.
	levelmatch::KWeight mixKl, mixKr;
	double mixNow = 0.0, mixE = 0.0, mixA = 1.0 / 96000.0;
	/// Energy a unit of velocity squared of track `t`, -1 = not heard yet.
	double perHit(int t) const { return hitW[t] > 0.25 ? hitE[t] / hitW[t] : -1.0; }
	/// (2026-11-05) A route of MOD (the gesture) uses the LFO of track t: it
	/// runs even at Depth 0 (lfoRaw), its own Dest still gets depth x it.
	bool lfoWanted[kTracks] = {};
	// The alternate sound of each track (Play mode, the upper pad of a track):
	// locks that a hit of that pad carries.
	uint64_t altMask[kTracks] = {};
	float alt[kTracks][kLockParams] = {};
	// (2026-11-04) SAMPLE: the file each track plays when its voice is SAMPLE
	// (an id of the table, -1 = none: silent), part of the track's sound as its
	// alternate sound is; the table (Samples.hpp; null in a bare engine).
	int16_t sampleId[kTracks];
	const SampleTable* samples = nullptr;
	const SampleData* sampleOf(int t) const { return samples ? samples->get(sampleId[t]) : nullptr; }  // t: a track (0..7)
	// The side chain (sidechain()): 0..1, the velocity of the last hit of the
	// source track, falling over SC Rel.
	float kickEnv = 0.f;
	float scGoal = 0.f, scAttack = 0.f, scRelease = 0.f, scReleaseAt = -1.f;
	bool scRising = false;
	// (2026-11-05, sound batch) The sends to Core's shared effects, the
	// detail of the dynamics (Dynamics.hpp): the tracks' own duck envelopes,
	// their gates, the bus glue's detail. All at rest: the sound of before.
	DynState dyn;
	core::dyn::Duck duckOwn[kTracks];
	core::DuckGain duckLaw[kTracks];  // (lot22) the depth and the edge of the house, on SC Rel's envelope
	core::dyn::Gate gate[kTracks];
	core::dyn::GlueSet glueNow;
	core::dyn::GateSet gateNow[kTracks];  // the settings in their units, worked out once a control block
	core::dyn::DuckSet duckNow[kTracks];
	float dynSr = 0.f;
	float scKey = 0.f;         // the velocity of the side chain's last hit
	int64_t scHitAge = 1 << 30;  // samples since it
	MasterBus bus;
	// (2026-11-05, son) MACHINE 6/6 ECHO+RVB: the detail of the bus's echo and reverb (the surface's).
	float space[kSpaceDetails] = {kSpaceRest[0], kSpaceRest[1], kSpaceRest[2], kSpaceRest[3], kSpaceRest[4]};
	float tickBpm = 120.f;      // the tempo of FORET's time (the echo, the synced LFOs, the retrigs)
	// (lot1512 liste, 18) AMPLI Hold in musical time, a track at a time (Select + the Hold
	// encoder): Hold 0..99 % = 1/16, 1/8, 1/4, 1/2, 1 bar, 2 bars at Core's tempo; 100 %
	// stays the voice free. Off (every patch of before): seconds, as before.
	bool holdSync[16] = {};
	// (lot1512 liste, 17) SYNC: a track's sample read at Core's tempo (varispeed: its pitch
	// follows, as a record sped up), when it has a tempo (SampleData::bpm). Off = as ever.
	bool sampleSync[16] = {};
	// (lot1512 liste, 17) SYNC STRETCH: the track's SYNC keeps the pitch (time-stretch)
	// instead of the varispeed (the default). Saved as a mask (`syncStretch`).
	bool syncStretch[16] = {};
	float stretchNow[16] = {};  // control(): the time speed of each track's sample, 0 = none
	/// Core's tempo over track `t`'s sample's, 0: no SYNC, no tempo.
	float syncSpeed(int t) const {
		if (t < 0 || t >= kTracks || !sampleSync[t])
			return 0.f;
		const SampleData* s = sampleOf(t);
		if (!s || !(s->bpm > 0.f))
			return 0.f;
		return std::max(0.25f, std::min(4.f, std::max(20.f, tickBpm) / s->bpm));
	}
	/// The octaves SYNC adds to track `t`'s sample now (0: off, no tempo, STRETCH).
	float syncOctaves(int t) const {
		const float k = syncStretch[t < 0 || t >= 16 ? 0 : t] ? 0.f : syncSpeed(t);
		return k > 0.f ? std::log2(k) : 0.f;
	}
	int controlCount = 0;       // samples to the next control block
	acoustic::Key key;          // Core's root and mood: the melodic ACOUSTIC voices play in it
	uint32_t keyStamp = 0;      // moves when `key` changes (the tracks in the key compute again)
	uint8_t scaleMask = 0;      // the tracks whose TUNE is a degree of `key` (Scale.hpp; 0 = all free)
	// (lot1512 son, 4) K.BASS (off by default): the side chain's track (the kick) takes, at each
	// hit, the note of RACINE's line (core/BassLink.hpp), 43-62 Hz (its class, else its fifth).
	bool bassFollow = false;
	int bassMidi = -1;  // what RACINE publishes (-1 = nobody)
	const float* base = nullptr;  // the params without the MOD jacks (null: `params`): a jack on TUNE bends a track in the key freely
	float returnMute = 1.f;     // the echo and reverb returns: a CUT silences them too

	// The panel's waveforms: a peak every kScopeBlock samples, a ring per track.
	std::atomic<float> scope[kTracks][kScope];
	std::atomic<int> scopeAt{0};

	Engine() {
		bus.allocate();
		for (Pattern& p : patterns)
			p.clear();
		for (int t = 0; t < kTracks; t++) {
			skipOnce16[t] = -1;
			playingStep[t] = -1;
			sampleId[t] = -1;
			for (int i = 0; i < kScope; i++)
				scope[t][i].store(0.f, std::memory_order_relaxed);
		}
	}

	// --- helpers -----------------------------------------------------------------------
	uint32_t random() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return rng;
	}
	void seed(uint32_t s) { rng = s ? s : 1u; }
	bool audible(int t) const { return !mute[t] && (solo == 0 || ((solo >> t) & 1u)) && !cut && !(((dropMask | songDrop) >> t) & 1u); }
	/// The tick a sixteenth starts on, with the swing (as machine::stepStarts).
	/// (corr genres, E14) Core's law (core::swingTicks): in eighths too.
	static int64_t stepTick(int64_t s, float swing) { return s * kTicksPerStep + core::swingTicks(s, swing); }
	/// (corr genres, E14 / G-2) The tick a step's hits count from: with the swing
	/// in eighths, a step on the fourth sixteenth pulled early (a triplet written
	/// by hand: the JAZZ kit, -8/24) takes no swing of Core on top (it went to
	/// 0.79 of the beat at swing 100 %, past the triplet's 0.67).
	static int64_t hitTick(int64_t s, float swing, float micro) {
		if (micro < 0.f && s % 4 == 3 && core::swingEighths())
			return s * kTicksPerStep;
		return stepTick(s, swing);
	}
	/// (corr2 rythme, R12, E13, contract 3) Where a hit of sixteenth `s` written
	/// `micro` 24ths of a step off lands (ticks, fraction kept): the larger of the
	/// written micro and Core's swing, never their sum. Core in eighths: the "and"
	/// a style wrote late (JAZZ, SWING: + on the third sixteenth, or pulled early
	/// on the fourth) takes Core's law alone, as RACINE and CANOPEE do (one swing
	/// for the section). A micro early elsewhere: as before.
	/// (corr2 fusion, contract 3) Core's delay in WHOLE ticks (core::swingTicks): with FINE
	/// SWING, Core publishes its tick late by the fraction inside a swung sixteenth
	/// (core::swungTick), so FORET, which counts Core's ticks, already gets the fraction;
	/// core::swingDelayTicks here counted it twice (JAZZ "and" at 0.692 of the beat for
	/// Core's 0.658, finale2_genres_ecoute; SWING 0.642 for 0.633).
	static double coreSwing(int64_t s, float swing, bool eighths) { return static_cast<double>(core::swingTicks(s, swing, eighths)); }
	static double hitPlace(int64_t s, float swing, float micro) {
		const double step = static_cast<double>(kTicksPerStep);
		const bool e8 = core::swingEighths();
		if (e8 && micro < 0.f && s % 4 == 3)
			return static_cast<double>(s - 1) * step + coreSwing(s - 1, swing, true);
		if (e8 && micro > 0.f && s % 4 == 2)
			return static_cast<double>(s) * step + coreSwing(s, swing, true);
		const double written = micro * (step / 24.0);
		if (micro > 0.f)
			return static_cast<double>(s) * step + std::max(written, coreSwing(s, swing, e8));
		return static_cast<double>(stepTick(s, swing)) + written;
	}
	/// The pattern a sixteenth belongs to, and the sixteenth it started on.
	int patternFor(int64_t s, int64_t& origin) const {
		if (switchAt16 >= 0 && queued >= 0 && s >= switchAt16) {
			origin = switchAt16;
			return queued;
		}
		origin = origin16;
		return current;
	}
	Track& track(int t) { return patterns[current].track[t]; }

	// --- patterns ------------------------------------------------------------------------
	/// Pattern `p` takes over on the next bar (at once when the clock is stopped).
	void select(int p, const Clock& c) {
		if (p < 0 || p >= kPatterns)
			return;
		if (!c.running || lastTick < 0) {
			current = p;
			queued = -1;
			switchAt16 = -1;
			return;
		}
		if (p == current && switchAt16 < 0)
			return;
		if (p == current) {  // asked back before the bar: nothing changes
			queued = -1;
			switchAt16 = -1;
			return;
		}
		queued = p;
		int64_t now16 = lastTick / kTicksPerStep;
		// (lot2012 mesure2) the next bar line of the rack's meter (4/4 from 0: (now16 / 16 + 1) * 16)
		const int bs = barSteps < 1 ? 16 : barSteps;
		int64_t bar = barOrigin16 + ((now16 - barOrigin16) / bs + 1) * bs;
		// A track may already have decided the first step of that bar (a step
		// played early is decided half a step ahead): then the bar after.
		for (int t = 0; t < kTracks; t++)
			if (nextEval16[t] > bar)
				bar += bs;
		switchAt16 = bar;
	}
	/// A whole-rack scene on the bar line `tick`: pattern `p` plays from its first
	/// step now, whatever was decided ahead.
	void launch(int p, int64_t tick) {
		if (p < 0 || p >= kPatterns)
			return;
		beginMorph(tick / kTicksPerStep);
		current = p;
		queued = -1;
		switchAt16 = -1;
		origin16 = tick / kTicksPerStep;
		for (int i = pending.count - 1; i >= 0; i--)
			if (pending.item[i].at >= static_cast<double>(tick) - kTicksPerStep / 2)
				pending.removeAt(i);
		for (int t = 0; t < kTracks; t++) {
			nextEval16[t] = origin16;
			lastCond[t] = false;
		}
	}

	/// The scene that plays now leaves at sixteenth `at`: it morphs out over MORPH.
	void beginMorph(int64_t at) {
		morphFrom = morphBars > 0 ? current : -1;
		morphOrigin = origin16;
		morphStart16 = at;
		morphLen16 = static_cast<int64_t>(morphBars) * (barSteps < 1 ? 16 : barSteps);  // (lot2012 mesure2) bars of the meter
	}
	/// How far a morph has gone at sixteenth `s`: 0..1, 1 = over (or none).
	float morphAt(int64_t s) const {
		if (morphFrom < 0 || morphLen16 <= 0 || s >= morphStart16 + morphLen16)
			return 1.f;
		return s < morphStart16 ? 0.f : static_cast<float>(s - morphStart16) / static_cast<float>(morphLen16);
	}

	// --- the clock ---------------------------------------------------------------------
	void reset() {
		morphFrom = -1;
		origin16 = 0;
		if (queued >= 0) {
			current = queued;
			queued = -1;
		}
		switchAt16 = -1;
		pending.clear();
		fires.clear();
		lastTick = -1;
		for (int t = 0; t < kTracks; t++) {
			nextEval16[t] = 0;
			lastCond[t] = false;
			skipOnce16[t] = -1;
			playingStep[t] = -1;
		}
	}
	/// (2026-11-17, crash test) Stop: the rings of the track filters and the
	/// tails of the inserts (each track's, the master bus's) go, faded over
	/// 5 ms (core::Insert::flush, TrackChain::flushFilter). The voices' own
	/// tails and the machine's echo and reverb ring on.
	void flushTails(bool stop = false) {
		for (int t = 0; t < kTracks; t++) {
			voice[t].fx.flushFilter();
			trackIns[t].flush(stop);
		}
		ins.flush(stop);
	}
	/// (2026-11-18, fix2) Stop again, the clock stopped (Core's TAILS EMPTIED):
	/// the filters and the inserts as flushTails(), the voices' own tails
	/// choked (5 ms, as a choke group), the echo and the reverb faded over
	/// 10 ms then emptied. ORCHESTRA's gong at -35 dBFS 6 s after Stop before.
	void flushAll() {
		flushTails();
		for (int t = 0; t < kTracks; t++)
			voice[t].fx.startChoke();
		busFlush = 1.f;
	}
	float busFlush = 0.f;  // (fix2) > 0: the returns fading before they are emptied
	void stop() {
		pending.clear();
		fires.clear();
		lastTick = -1;
		const bool release = core::exportRelease.load(std::memory_order_relaxed);
		for (int t = 0; t < kTracks; t++) {
			playingStep[t] = -1;
			if (!release) voice[t].fx.startChoke();  // 5 ms, leaving the returns alone
			voice[t].fx.quenchOn = true;  // (reana3) what sounds now: its resonance quenched
		}
	}

	/// Where the transport is now, in ticks (between two ticks too).
	double position() const {
		if (lastTick < 0)
			return 0.0;
		double into = static_cast<double>(samplesSinceTick) / static_cast<double>(std::max(1.f, samplesPerTick));
		return static_cast<double>(lastTick) + (into < 0.999 ? into : 0.999);
	}

	/// One 24 ppqn tick of Push Core: decides the steps whose first hit can fall
	/// here, and gives the hits of this tick their sample.
	void onTick(int64_t tick, const Clock& c) {
		tickBpm = std::max(20.f, c.bpm);
		// The length of a tick in samples: the last one, or the tempo.
		if (lastTick >= 0 && tick == lastTick + 1 && samplesSinceTick > 0)
			samplesPerTick = static_cast<float>(samplesSinceTick);
		else
			samplesPerTick = sampleRate * 60.f / (std::max(20.f, c.bpm) * 24.f);
		bool jumped = lastTick < 0 || tick != lastTick + 1;
		lastTick = tick;
		samplesSinceTick = 0;
		int64_t now16 = tick / kTicksPerStep;
		// The transport went back (Play starts from bar 1): the pattern starts
		// again from there.
		if (jumped && origin16 > now16)
			origin16 = 0;
		if (jumped)
			for (int t = 0; t < kTracks; t++)
				if (nextEval16[t] < now16 - 1 || nextEval16[t] > now16 + 2)
					nextEval16[t] = now16 > 0 ? now16 : 0;

		// The queued pattern starts on its bar.
		if (switchAt16 >= 0 && queued >= 0 && tick >= switchAt16 * kTicksPerStep) {
			beginMorph(switchAt16);
			current = queued;
			origin16 = switchAt16;
			queued = -1;
			switchAt16 = -1;
		}

		// The playhead of each track.
		for (int t = 0; t < kTracks; t++) {
			int64_t origin;
			int p = patternFor(now16, origin);
			playingStep[t] = now16 >= origin && !resting ? stepAt(t, patterns[p].track[t], now16 - origin) : -1;
		}

		evalTick = tick;
		for (int t = 0; t < kTracks; t++)
			while (earliestTick(t, nextEval16[t], c.swing) <= tick) {
				if (resting)
					nextEval16[t]++;  // silent: the step passes undecided
				else
					decide(t, nextEval16[t]++, c);
			}

		for (int i = pending.count - 1; i >= 0; i--) {
			const Hit& h = pending.item[i];
			if (h.at >= static_cast<double>(tick + 1))
				continue;
			double into = h.at - static_cast<double>(tick);
			Fire f;
			f.track = h.track;
			f.delay = into > 0.0 ? static_cast<int>(into * samplesPerTick + 0.5) : 0;
			f.vel = h.vel;
			f.gain = h.gain;  // (lot2012 foret2)
			f.from = h.from;
			f.pattern = h.pattern;
			f.step = h.step;
			f.lockOff = h.lockOff;  // (lot 1412, condverrou)
			f.nextOff = h.nextOff;
			fires.push(f);
			pending.removeAt(i);
		}
	}

	/// The tick on which the step of sixteenth `s` is decided: its own, or the
	/// tick its first hit falls in when it is played early (half a step ahead
	/// at most). A step is decided as late as it can be, so that FILL, a
	/// pattern change and an edit reach it until it plays.
	int64_t earliestTick(int t, int64_t s, float swing) const {
		int64_t at = stepTick(s, swing);
		int64_t origin;
		int p = patternFor(s, origin);
		if (s < origin)
			return at;
		const Track& tr = patterns[p].track[t];
		if (tr.speed != kSpeedNormal)
			return at;  // (reanalyse 4) a track at another SPEED: decided on its sixteenth
		const Step& st = tr.steps[stepAt(t, tr, s - origin)];
		// (lot 1512, verrous) a MICRO lock earlier than the step: decided by it (its condition is not known yet)
		const float written = st.on ? static_cast<float>(st.nlocks ? st.earliestMicro() : st.micro) : 0.f;
		float micro = st.on ? written + (feel.on() ? human(t, s).micro24 : 0.f) : 0.f;  // (SONS3 jeu) HUMAN early too
		if (micro < 0.f)  // (corr2 rythme, R12) hitPlace: Core's swing or the micro, never both
			at = static_cast<int64_t>(std::floor(hitPlace(s, swing, written) + (micro - written) * (kTicksPerStep / 24.0)));
		if (st.on && st.roll == core::RS_FLAM)  // (lot2012 foret2) its grace hit, kFlamSec before it
			at = std::min(at, static_cast<int64_t>(std::floor(hitPlace(s, swing, written) + std::min(0.f, micro - written) * (kTicksPerStep / 24.0) - flamTicks())));
		return at;
	}

	/// The result of condition `cond` for track `t` on pass `loop` (`f`: FILL
	/// for that track - an OFF track hears FILL held only).
	/// (lot 0812D, verrous, G3) core's list, the same on every machine.
	int64_t evalTick = 0;  // (corrjeu) the tick the steps are decided on (up to a sixteenth before them)
	bool condition(int cond, int t, int64_t loop, bool f) const {
		return core::trigCondPasses(cond, loop, f, lastCond[t], t > 0 && lastCond[t - 1]);
	}
	/// (lot 0812D, verrous, G7) What the dice of each track decided, step by step.
	core::DiceMemo dice[kTracks];
	int dicePat[kTracks] = {-1, -1, -1, -1, -1, -1, -1, -1};  // the pattern they were noted in
	// (lot 1412, condverrou) What the conditions of the locks decided the last
	// time each step was decided (FREEZE writes it): a bit a place of a lock,
	// `lockSeen` = decided (in the pattern `dicePat`).
	uint8_t lockSeen[kTracks][kSteps] = {}, lockPlayed[kTracks][kSteps] = {};
	uint8_t hitLockOff = 0, hitNextOff = 0;  // the masks pushHits() gives the hits of a step
	/// The locks of `st` whose condition fails on pass `loop` (a bit a place):
	/// the step's list, the same pass counter, FILL, PRE and NEI as its own
	/// condition (`pre`, `nei`: as they were before the step decided).
	static uint8_t locksOff(const Step& st, int64_t loop, bool fill, bool pre, bool nei) {
		uint8_t off = 0;
		for (int i = 0; i < st.nlocks && i < 8; i++)
			if (st.lock[i].cond != COND_NONE && !core::trigCondPasses(st.lock[i].cond, loop, fill, pre, nei))
				off = static_cast<uint8_t>(off | (1u << i));
		return off;
	}

	/// Step of sixteenth `s` for track `t`: does it play, and when.
	void decide(int t, int64_t s, const Clock& c) {
		int64_t origin;
		int p = patternFor(s, origin);
		// A morph: the scene that left still plays some of the steps.
		float m = morphAt(s);
		if (m < 1.f && s >= morphStart16 && static_cast<float>(random() % 10000u) >= m * 10000.f) {
			p = morphFrom;
			origin = morphOrigin;
		}
		if (s < origin)
			return;
		const Track& tr = patterns[p].track[t];
		int len = tr.length < 1 ? 1 : tr.length;
		int64_t pos = s - origin;
		// (lot2012 foret2) AUTO FILL: its hits, its rests, over the bar it fills
		if (fillPlan.bar >= 0 && pos / fillPlan.len == fillPlan.bar) {
			const int at = static_cast<int>(pos % fillPlan.len);
			if (fillPlan.vel[t][at]) {
				pushHits(t, s, c, 0, fillPlan.ratch[t][at], fillPlan.vel[t][at] / 127.f, FROM_NONE, p, stepAt(t, tr, pos), static_cast<double>(kTicksPerStep),
				         fillPlan.shape[t][at]);
				return;
			}
			if ((fillPlan.mute[t] >> at) & 1u)
				return;
		}
		int sp = tr.speed < kTrackSpeeds ? tr.speed : kSpeedNormal;
		if (sp == kSpeedNormal) {
			decideStep(t, s, c, p, tr, len, pos, 0, static_cast<double>(kTicksPerStep));
			return;
		}
		// (reanalyse 4, manques) A track at another SPEED: the steps of it that
		// start in this sixteenth, each at its place in it (24ths of a step).
		int num = kSpeedNum[sp], den = kSpeedDen[sp];
		int64_t j0 = (pos * num + den - 1) / den, j1 = ((pos + 1) * num + den - 1) / den;
		double stepTicks = static_cast<double>(kTicksPerStep) * den / num;
		for (int64_t j = j0; j < j1; j++) {
			int into = static_cast<int>(j * den * 24 / num - pos * 24);
			decideStep(t, s, c, p, tr, len, j, into, stepTicks);
		}
	}
	/// (reanalyse 4) Step count `k` of track `t` (its sixteenth `s`): does it
	/// play, and when. `into`: its place in the sixteenth (24ths), `stepTicks`:
	/// the length of a step of the track. At "1": k = the sixteenth, 0, 6.
	void decideStep(int t, int64_t s, const Clock& c, int p, const Track& tr, int len, int64_t pos, int into, double stepTicks) {
		int idx = core::playDirIndex(dir, pos, len, static_cast<uint32_t>(t));
		int64_t loop = pos / len;
		const Step& st = tr.steps[idx];
		// ENERGY, as the track's mode says (Track::emode): an OFF track ignores
		// it, FILL included (only FILL held reaches it).
		int mode = tr.emode;
		bool thin = mode == EM_THIN || mode == EM_BOTH, ghost = mode == EM_GHOST || mode == EM_BOTH;
		bool fillHere = mode == EM_OFF ? fillHand : fill;
		// The Euclid at this moment: ENERGY (EUCLID) and FILL (FILL+) move its
		// pulses; as many as written = the steps as written.
		bool on = st.on != 0, added = false;
		if (tr.pulses) {
			int now = tr.pulsesNow(tr.energyPulses(energy), fillHere);
			if (now != tr.pulses) {
				on = tr.euclidOn(len, now, idx);
				added = on && !st.on;
			}
		}
		if (!on) {
			if (!ghost || energy <= 0.55f || idx >= len || skipOnce16[t] == s)
				return;
			// ENERGY above the middle: ghost notes on the empty sixteenths, more
			// of them towards the top. A track of before: the dice of before
			// (never on the first track); now: dealt by the track and the bar,
			// so that the same ENERGY plays the same ghosts again.
			bool hit = tr.legacy ? t > 0 && static_cast<float>(random() % 10000u) < (energy - 0.55f) * 4000.f
			                     : static_cast<float>(ghostDice(t, pos / 16, idx) % 10000u) < (energy - 0.55f) * 4000.f;
			if (hit)  // (2026-11-17) the ghosts a little louder towards the top (40 at the middle, 64 at the top)
				pushHits(t, s, c, into, 1, (40.f + 53.f * (energy - 0.55f)) / 127.f, FROM_NONE, p, idx, stepTicks);
			return;
		}
		if (skipOnce16[t] == s) {  // Record wrote it while it was heard
			skipOnce16[t] = -1;
			return;
		}
		if (added) {
			// A hit the Euclid adds (EUCLID, FILL+) on an empty step: plain, at
			// the page's velocity, with its probability.
			if (tr.eprob < 100 && static_cast<int>(random() % 100u) >= tr.eprob)
				return;
			int ratchet = (t > 0 || rollKick) && roll > 1 ? roll : 1;
			pushHits(t, s, c, into, ratchet, tr.euclidVel(idx, 100) / 127.f, FROM_NONE, p, idx, stepTicks);
			return;
		}
		// (lot 1412, condverrou) The conditions of the locks: the same pass, FILL,
		// PRE and NEI as the step's (PRE: the result before this step's own).
		const bool preNow = lastCond[t], neiNow = t > 0 && lastCond[t - 1];
		core::lapIs(static_cast<int64_t>(len * stepTicks + 0.5), s * kTicksPerStep - evalTick);  // (corrjeu) LAST
		const uint8_t off = st.nlocks ? locksOff(st, loop, fillHere, preNow, neiNow) : 0;
		bool lockConds = false;
		for (int i = 0; i < st.nlocks; i++)
			lockConds = lockConds || st.lock[i].cond != COND_NONE;
		bool play = condition(st.cond, t, loop, fillHere);
		if (play && st.prob < 100)
			play = static_cast<int>(random() % 100u) < st.prob;
		// The page EUCLIDE: the probability of the Euclid's hits.
		if (play && tr.pulses && tr.eprob < 100)
			play = static_cast<int>(random() % 100u) < tr.eprob;
		if (st.conditional() && !condReadsOthers(st.cond))
			lastCond[t] = play;
		if (st.conditional() && p == current) {  // (lot 0812D, verrous, G7) FREEZE writes it
			if (dicePat[t] != p) {
				dice[t].clear();
				dicePat[t] = p;
			}
			dice[t].note(loop, idx, play);
		}
		if (lockConds && p == current && idx < kSteps) {  // (lot 1412, condverrou) FREEZE writes it
			if (dicePat[t] != p) {
				dice[t].clear();
				std::memset(lockSeen[t], 0, sizeof(lockSeen[t]));
				dicePat[t] = p;
			}
			uint8_t seen = 0;
			for (int i = 0; i < st.nlocks; i++)
				seen = static_cast<uint8_t>(seen | (st.lock[i].cond != COND_NONE ? 1u << i : 0u));
			lockSeen[t][idx] = seen;
			lockPlayed[t][idx] = static_cast<uint8_t>(seen & ~off);
		}
		// (lot 1412, condverrou) RATCH and VEL as locks: the step's on the passes
		// of their condition (a lock off: the step's own, as written).
		int stVel = st.vel, stRatch = st.ratchet, stMicro = st.micro;
		for (int i = 0; i < st.nlocks; i++)
			if (pseudoLock(st.lock[i].id) && !((off >> i) & 1u)) {
				if (st.lock[i].id == kLockRatch)
					stRatch = Step::pseudoRatch(st.lock[i].value);
				else if (st.lock[i].id == kLockMicro)  // (lot 1512, verrous)
					stMicro = Step::pseudoMicro(st.lock[i].value);
				else
					stVel = Step::pseudoVel(st.lock[i].value);
			}
		int vel = tr.euclidVel(idx, stVel);
		// ENERGY below the middle: only the stronger steps (at 0, 110 and up).
		if (play && thin && energy < 0.5f && vel < static_cast<int>((0.5f - energy) * 220.f))
			play = false;
		// (2026-11-17, crash test) A track written all in accents (ELECTRO,
		// TRAP, DUBTECH...) had nothing to thin: below the middle its strong
		// steps off the beat go too, up to half of them at the bottom (dealt
		// by the track and the bar: the same ENERGY, the same steps).
		if (play && thin && energy < 0.45f && idx % 4 != 0 &&
		    static_cast<float>(ghostDice(t, pos / 16, idx + 61) % 10000u) < (0.45f - energy) * 11111.f)
			play = false;
		if (!play)
			return;
		int ratchet = (t > 0 || rollKick) && roll > stRatch ? roll : stRatch;
		// (2026-11-17, crash test) The top half added nearly nothing: past 70 %
		// some played steps of the ghost tracks double (a ratchet of 2), up to
		// a third of them at the top.
		if (ghost && t > 0 && ratchet <= 1 && energy > 0.7f &&
		    static_cast<float>(ghostDice(t, pos / 16, idx + 97) % 10000u) < (energy - 0.7f) * 11111.f)
			ratchet = 2;
		hitLockOff = off;
		if (st.glide) {  // (lot 1412, condverrou) the next step's locks, on its pass
			const Step& nx = tr.steps[(idx + 1) % len];
			hitNextOff = nx.nlocks ? locksOff(nx, idx + 1 >= len ? loop + 1 : loop, fillHere, lastCond[t], neiNow) : 0;
		}
		pushHits(t, s, c, stMicro + into, ratchet, vel / 127.f, st.locked() || st.glide ? FROM_STEP : FROM_NONE, p, idx, stepTicks, st.roll);
		hitLockOff = hitNextOff = 0;
	}
	/// The dice of the ghosts: track `t`, bar `bar` of the pattern (a phrase of
	/// four that comes back), step `idx`. No state: the same every pass.
	static uint32_t ghostDice(int t, int64_t bar, int idx) {
		uint32_t h = 0x9E3779B9u ^ (static_cast<uint32_t>(t) * 0x85EBCA6Bu) ^ (static_cast<uint32_t>(bar & 3) * 0xC2B2AE35u) ^ (static_cast<uint32_t>(idx) * 0x27D4EB2Fu);
		h ^= h >> 16;
		h *= 0x7FEB352Du;
		h ^= h >> 15;
		h *= 0x846CA68Bu;
		h ^= h >> 16;
		return h;
	}

	/// (lot2012 foret2) kFlamSec in ticks at the tempo heard.
	double flamTicks() const { return samplesPerTick > 1.f ? core::kFlamSec * sampleRate / samplesPerTick : 1.0; }
	void pushHits(int t, int64_t s, const Clock& c, int micro, int ratchet, float vel, uint8_t from, int p, int idx,
	              double stepTicks = static_cast<double>(kTicksPerStep), int shape = core::RS_FLAT) {
		Step st;
		st.micro = static_cast<int8_t>(micro);
		st.ratchet = static_cast<uint8_t>(ratchet);
		double base = hitPlace(s, c.swing, st.micro);  // (corr2 rythme, R12) the larger of the micro and Core's swing
		if (feel.on()) {  // (2026-11-17, SONS3 jeu) HUMAN: the player's place and weight
			core::feel::Hit hh = human(t, s);
			base += hh.micro24 * (kTicksPerStep / 24.0);
			vel = std::min(1.f, vel * hh.vel);
		}
		int r = st.ratchet < 1 ? 1 : st.ratchet;
		if (shape == core::RS_FLAM) {  // (lot2012 foret2) the grace hit, then the step's as FLAT
			Hit h;
			h.track = t;
			h.at = std::max(base - flamTicks(), static_cast<double>(lastTick));
			h.vel = vel;
			h.gain = core::kFlamVel;  // -12 dB on the track's gain (its velocity law would take 2 dB)
			h.from = from;
			h.pattern = static_cast<uint8_t>(p);
			h.step = static_cast<uint8_t>(idx);
			h.lockOff = hitLockOff;
			h.nextOff = hitNextOff;
			pending.push(h);
			shape = core::RS_FLAT;
		}
		for (int k = 0; k < r; k++) {
			Hit h;
			h.track = t;
			// (reanalyse 4) a step of the track's SPEED; (lot 0812D, verrous, G6)
			// the roll's shape: its pace and its velocity curve (FLAT: as before).
			h.at = shape == core::RS_FLAT ? base + k * stepTicks / r : base + core::rollAt(shape, k, r) * stepTicks;

			if (h.at < static_cast<double>(lastTick))
				h.at = static_cast<double>(lastTick);
			h.vel = shape == core::RS_FLAT ? vel : vel * core::rollVel(shape, k, r);
			h.from = from;
			h.pattern = static_cast<uint8_t>(p);
			h.step = static_cast<uint8_t>(idx);
			h.lockOff = hitLockOff;  // (lot 1412, condverrou)
			h.nextOff = hitNextOff;
			pending.push(h);
		}
	}

	// --- (v2 styles rythme) JEU: the hand roll ------------------------------------------
	// A track pad held in Note rolls (Surface::jeu): the voice struck again and
	// again, its rate continuous from 1/4 to 1/64 (RATE), sped up or slowed down
	// as long as it is held (RAMP: up to two octaves of rate a bar, between 1/2
	// and 1/128), a pitch step each hit (PITCH: +-3 semitones, the climb held
	// within +-3 octaves), each hit softer (DECAY). The pad's pressure, when
	// there is some, is the velocity. Sample-exact, the clock running or not;
	// nothing allocated.
	struct HandRoll {
		bool on = false;
		bool alt = false;
		float vel = 1.f;
		float rate = 0.f, ramp = 0.5f, pitch = 0.5f, decay = 0.f;  // the settings, 0..1 (rate 0 = off)
		double left = 0.0;  // samples to the next hit
		double held = 0.0;  // samples since the roll started
		float acc = 0.f;    // the octaves climbed
		float gain = 1.f;   // what DECAY left of the velocity
	};
	HandRoll hroll[kTracks];
	/// The division a roll plays (4 = 1/4 .. 64 = 1/64) at RATE `rate` (0..1),
	/// RAMP `ramp` (0.5 = steady), `bars` after it started.
	static float rollDivision(float rate, float ramp, double bars) {
		float div = 4.f * std::exp2(4.f * clampF(rate, 0.f, 1.f));
		float r = 2.f * (clampF(ramp, 0.f, 1.f) - 0.5f);  // -1..1
		if (r != 0.f)
			div *= std::exp2(r * 2.f * static_cast<float>(std::min(bars, 8.0)));
		return clampF(div, 2.f, 128.f);
	}
	/// Samples between two hits of track `t`'s roll now.
	double rollPeriod(const HandRoll& hr) const {
		double whole = static_cast<double>(tempoTick()) * 96.0;  // a bar of 4/4 (96 ticks)
		return std::max(1.0, whole / rollDivision(hr.rate, hr.ramp, hr.held / whole));
	}
	/// The pad of track `t` held with a RATE: the roll starts (its first
	/// repeat one period after the hit of the pad).
	void rollStart(int t, float vel, bool alt, float rate, float ramp, float pitch, float decay) {
		if (t < 0 || t >= kTracks)
			return;
		HandRoll& hr = hroll[t];
		hr.on = rate > 0.f;
		hr.alt = alt;
		hr.vel = vel;
		hr.rate = rate;
		hr.ramp = ramp;
		hr.pitch = pitch;
		hr.decay = decay;
		hr.held = 0.0;
		hr.acc = 0.f;
		hr.gain = 1.f;
		hr.left = rollPeriod(hr);
	}
	/// The settings moved while it rolls (an encoder of JEU).
	void rollSet(int t, float rate, float ramp, float pitch, float decay) {
		if (t < 0 || t >= kTracks)
			return;
		HandRoll& hr = hroll[t];
		hr.rate = rate;
		hr.ramp = ramp;
		hr.pitch = pitch;
		hr.decay = decay;
		if (rate <= 0.f)
			hr.on = false;
	}
	void rollStop(int t) {
		if (t >= 0 && t < kTracks)
			hroll[t].on = false;
	}
	bool rolling(int t) const { return t >= 0 && t < kTracks && hroll[t].on; }
	/// One sample of the rolls (process(), after the hits of the sample).
	void rollRun(const float* params, float* hit) {
		for (int t = 0; t < kTracks; t++) {
			HandRoll& hr = hroll[t];
			if (!hr.on)
				continue;
			hr.held += 1.0;
			if ((hr.left -= 1.0) > 0.0)
				continue;
			hr.left += rollPeriod(hr);
			hr.acc = clampF(hr.acc + (hr.pitch - 0.5f) * 0.5f, -3.f, 3.f);  // 0.5 octave = 6 semitones at the ends: +-3
			hr.gain *= 1.f - 0.35f * clampF(hr.decay, 0.f, 1.f);
			float base = voice[t].pressure > 0.f ? std::max(0.08f, voice[t].pressure) : hr.vel;
			float vel = base * hr.gain;
			if (vel < 0.01f)
				continue;
			Fire f;
			f.track = t;
			f.delay = 0;
			f.vel = vel;
			f.from = hr.alt ? FROM_ALT : FROM_NONE;
			f.pattern = 0;
			f.step = 0;
			if (strike(f, params)) {
				hit[t] = std::max(hit[t], 0.01f + vel);
				voice[t].rollPitch = hr.acc;
				// (v10) A roll of the kick (the side chain's track) faster than
				// 1/16: each octave of rate 2.2 dB under, the hits pile up (RATE
				// and RAMP at their top: +7.9 LU over the kit). The others stay
				// within 1.5 LU as they are.
				if (t == scTrack(params)) {
					const float div = rollDivision(hr.rate, hr.ramp, hr.held / (static_cast<double>(tempoTick()) * 96.0));
					if (div > 16.f)
						voice[t].hitGain *= std::pow(10.f, -2.2f * std::log2(div / 16.f) / 20.f);
				}
			}
		}
	}

	/// A hit by hand: now (the next sample).
	void hitNow(int t, float vel, bool alt) {
		Fire f;
		f.track = t;
		f.delay = 0;
		f.vel = vel;
		f.from = alt ? FROM_ALT : FROM_NONE;
		f.pattern = 0;
		f.step = 0;
		fires.push(f);
	}

	// --- sound ---------------------------------------------------------------------------
	/// Samples of a tick of FORET's time, from its tempo.
	float tempoTick() const { return 60.f * sampleRate / (tickBpm * 24.f); }
	int scTrack(const float* params) const { return clampInt(std::lround(params[M_SC_TRACK]), 0, kTracks - 1); }
	int chokeOf(int t, const float* params) const {
		return clampInt(std::lround(voice[t].value(params, t, soundFx(TF_CHOKE))), 0, 5);
	}
	/// The side chain now: 0..1 (the velocity of the last hit of the source
	/// track, then its release).
	float sidechain() const { return kickEnv; }

	// --- (lot 0812D, verrous, G2) the slide of the locks ---------------------------------
	/// The value lock `k` of track `t` has with no lock on it (the control's own).
	float lockOwn(int t, int k, const float* params) const {
		if (k < kSoundParams)
			return params[soundParam(t, k)];
		if (k == LK_SENDA || k == LK_SENDB)
			return dyn.t[t][k == LK_SENDA ? DS_SENDA : DS_SENDB];
		const core::InsertState& is = trackIns[t].s;
		if (k == LK_INSDOSE)
			return is.mix;
		if (k == LK_FOLD)
			return is.dirt[DI_FOLD];
		if (k == LK_INSBDOSE)
			return is.mix2;
		const bool b = k >= LK_INSB4;
		const int fx = b ? is.fx2 : is.fx, n = k - (b ? LK_INSB4 : LK_INS4);
		if (fx == core::IFX_NONE || n < 0 || n >= core::kInsertMain)
			return 0.f;
		const int m = core::insertSpec(fx).main[n];
		return m >= 0 && m < core::insertSpec(fx).count ? is.p[fx][m] : 0.f;
	}
	/// Step `step` of pattern `pat` struck on track `t` with its locks sliding:
	/// to the next step's (the next one of the track's length; off or with no
	/// lock of that control: to the control's own value), until it starts.
	void slideStart(int t, int pat, int step, const float* params, uint8_t off = 0, uint8_t nextOff = 0) {
		TrackVoice& v = voice[t];
		const Track& tr = patterns[pat].track[t];
		const Step& st = tr.steps[step];
		const int len = tr.length < 1 ? 1 : tr.length;
		const Step& nx = tr.steps[(step + 1) % len];
		uint64_t mask = 0, freeMask = 0;
		auto add = [&](int k, float from) {
			if (k < 0 || k >= kPatternLockIds || patternLockDef(k).stepped || k == LK_DTYPE || ((mask >> k) & 1ull))  // (lot 1512, verrous) a TYPE never slides
				return;
			mask |= 1ull << k;
			v.slideFrom[k] = from;
			int j = nx.on ? nx.lockAt(k) : -1;
			if (j >= 0 && !((nextOff >> j) & 1u))  // (lot 1412, condverrou) a failed lock of the next step: as none
				v.slideTo[k] = nx.lock[j].value;
			else
				freeMask |= 1ull << k;
		};
		// (lot 1412, condverrou) A lock whose condition fails is as none (`off`,
		// `nextOff`: the masks of the step and of the next one).
		for (int i = 0; i < st.nlocks; i++)
			if (!((off >> i) & 1u))
				add(st.lock[i].id, st.lock[i].value);
		if (nx.on)
			for (int i = 0; i < nx.nlocks; i++)
				if (!((nextOff >> i) & 1u))
					add(nx.lock[i].id, core::nativeOffset(nx.lock[i].value) ? -64.f : lockOwn(t, nx.lock[i].id, params));
		const int sp = tr.speed < kTrackSpeeds ? tr.speed : kSpeedNormal;
		v.slideMask = mask;
		v.slideFree = freeMask;
		v.slideAge = 0.0;
		v.slideLen = std::max(1.0, static_cast<double>(tempoTick()) * kTicksPerStep * kSpeedDen[sp] / kSpeedNum[sp]);
		v.slidePat = static_cast<int16_t>(pat);
		v.slideStep = static_cast<int16_t>(step);
		slideApply(t, params);
	}
	/// The sliding locks of track `t` where they are now (each control block).
	void slideApply(int t, const float* params) {
		TrackVoice& v = voice[t];
		if (!v.slideMask)
			return;
		const float ph = core::stepPhase(v.slideAge, v.slideLen);
		for (int k = 0; k < kPatternLockIds; k++) {
			if (!((v.slideMask >> k) & 1ull))
				continue;
			const float to = ((v.slideFree >> k) & 1ull) ? lockOwn(t, k, params) : v.slideTo[k];
			const float base = lockOwn(t, k, params);
			v.lock[k] = core::lockSlideAt(stepLockPlayed(k, base, v.slideFrom[k]), stepLockPlayed(k, base, to), ph);
			v.lockMask |= 1ull << k;
		}
	}

	/// True: the track was struck (it is heard).
	bool strike(const Fire& f, const float* params) {
		int t = f.track;
		TrackVoice& v = voice[t];
		if ((muteTail && !audible(t)) || notesOff) {  // (corr2 rythme, R1) Core's musical mute too
			// (final) The tail rings on with the locks of its own hit: a muted
			// step leaves them (the ghost kick reads the plain VOICE).
			stepsPlayed[t]++;
			if (ghostKick && t == scTrack(params) && !cut && !(((dropMask | songDrop) >> t) & 1u) &&
			    !isNone(voiceInstrument(static_cast<int>(std::lround(params[soundParam(t, TP_VOICE)])))))
				sidechainHit(f.vel < 0.f ? 0.f : (f.vel > 1.f ? 1.f : f.vel));
			return false;
		}
		v.lockMask = 0;
		v.movingCount = 0;
		v.rollPitch = 0.f;  // (v2 styles rythme) a hand roll sets its own after the strike
		const bool sameSlide = f.from == FROM_STEP && v.slideMask && f.pattern == v.slidePat && f.step == v.slideStep && v.slideAge < v.slideLen;
		if (!sameSlide)
			v.slideMask = v.slideFree = 0;
		if (f.from == FROM_STEP) {
			const Step& st = patterns[f.pattern].track[t].steps[f.step];
			for (int i = 0; i < st.nlocks; i++) {
				int k = st.lock[i].id;
				if (k < kPatternLockIds && !((f.lockOff >> i) & 1u)) {  // (lot 1412, condverrou) its condition failed: the track's value
					if (core::nativeOffset(st.lock[i].value))
						v.moving[v.movingCount++] = st.lock[i];
					v.lock[k] = stepLockPlayed(k, lockOwn(t, k, params), st.lock[i].value);
					v.lockMask |= 1ull << k;
				}
			}
			if (sameSlide)
				slideApply(t, params);  // (lot 0812D) a ratchet's next hit: the slide goes on
			else if (st.glide)
				slideStart(t, f.pattern, f.step, params, f.lockOff, f.nextOff);
		}
		else if (f.from == FROM_ALT) {
			v.lockMask = altMask[t];
			for (int k = 0; k < kLockParams; k++)
				v.lock[k] = alt[t][k];
		}
		stepsPlayed[t]++;
		float vel = f.vel < 0.f ? 0.f : (f.vel > 1.f ? 1.f : f.vel);
		if (!audible(t)) {
			// (final) The ghost kick: the side chain's track only muted (its
			// mute, or another's solo; not a CUT nor a drop) keys the side chain
			// as if it played; its voice stays silent.
			if (ghostKick && t == scTrack(params) && !cut && !(((dropMask | songDrop) >> t) & 1u) &&
			    !isNone(voiceInstrument(static_cast<int>(std::lround(v.value(params, t, TP_VOICE))))))
				sidechainHit(vel);
			return false;
		}
		int inst = voiceInstrument(static_cast<int>(std::lround(v.value(params, t, TP_VOICE))));
		if (isNone(inst))
			return false;  // NONE: the track plays nothing (a lock may give it a voice on one step)
		v.fx.hitGain = f.gain;  // (lot2012 foret2) a flam's grace hit, then 1 again
		sound(t, inst, vel, params);
		// RETRIG: the voice again every 1/32 .. 1/4 for R.Len (1 to 16 steps), fading.
		TrackChain& fx = v.fx;
		int r = clampInt(std::lround(v.value(params, t, soundFx(TF_RETRIG))), 0, 6);
		if (r > 0) {
			float spt = tempoTick();
			fx.retrigEvery = std::max(1, static_cast<int>(kRetrigTicks[r] * spt));
			fx.retrigTotal = std::max(1, static_cast<int>((1.f + 15.f * v.value(params, t, soundFx(TF_RLEN))) * kTicksPerStep * spt));
			// The sample of the hit counts down once already (process()).
			fx.retrigLeft = fx.retrigTotal + 1;
			fx.retrigIn = fx.retrigEvery + 1;
			fx.retrigVel = vel;
		}
		else
			fx.retrigLeft = 0;
		return true;
	}
	/// Track `t` sounds `inst` at `vel`: the chokes, the voice, its envelopes,
	/// its LFO, the side chain.
	void sound(int t, int inst, float vel, const float* params) {
		TrackVoice& v = voice[t];
		v.dozeHit = true;  // (r4 perf) awake for this hit
		v.bassTune = -1.f;  // (lot1512 son, 4) K.BASS: the kick on the bass's note
		if (bassFollow && bassMidi >= 0 && t == scTrack(params)) {
			const scale::Pitch p = scale::pitchOf(inst);
			if (p.pitched()) {
				const float c2 = p.law == scale::LAW_GE ? v.value(params, t, TP_C2) : 0.f;
				v.bassTune = scale::tuneAt(p, core::kickHzForBass(bassMidi), key, c2);
			}
		}
		int group = chokeOf(t, params);
		const SampleData* smp = isSample(inst) ? sampleOf(t) : nullptr;
		if (group == CHOKE_AUTO) {
			// As the machines: a closed hat chokes the open hats of the other tracks
			// (2026-11-04: a sample of the CH family too, an OH sample is choked).
			if (isClosedHat(inst) || (smp && smp->hat == variant::H_CLOSED))
				for (int o = 0; o < kTracks; o++)
					if (o != t && chokeOf(o, params) == CHOKE_AUTO && voice[o].circuit.openHat())
						voice[o].circuit.choke();
		}
		else if (group >= CHOKE_GROUP1)
			for (int o = 0; o < kTracks; o++)
				if (o != t && chokeOf(o, params) == group)
					voice[o].fx.startChoke();
		v.velocity = vel;
		v.flash = 0.06f;
		hitW[t] += static_cast<double>(vel) * vel;  // (r4) SceneLevel's estimate
		// (final) The hit takes its LEVEL and PAN at once (a lock is a step, not a glide).
		const float levelBefore = levelNow[t];
		if (voiceTrims)  // (lot 25) with the voice it strikes
			trimNow[t] = voiceTrimGain(static_cast<int>(std::lround(v.value(params, t, TP_VOICE))));
		levelNow[t] = levelGain(v.value(params, t, TP_LEVEL)) * trimNow[t];
		if (levelNow[t] != levelBefore)  // (an2212 moteurs) what rings does not jump with it (Fx.hpp, the seam)
			v.fx.levelWas = levelNow[t] > 1e-3f ? std::min(4.f, levelBefore / levelNow[t]) : 1.f;
		panNow[t] = v.value(params, t, TP_PAN);
		v.circuit.nextSample = smp;
		if (core::analogOn()) {
			// +/-0.3 % of pitch, +/-1.2 % of the DECAY knob (about +/-3 % of
			// the time), +/-0.3 dB; the noise of the circuits from a seed of
			// this track and this hit.
			if (!v.hitSeeded) {
				v.hitRng.seed(0x464F5245u + 977u * static_cast<uint32_t>(t));
				v.hitSeeded = true;
			}
			v.hitPitch = 0.0043f * v.hitRng.uniform();
			v.hitDecay = 0.012f * v.hitRng.uniform();
			v.hitGain = 1.f + 0.035f * v.hitRng.uniform();
			v.circuit.voice.noiseSeed = v.hitRng.s | 1u;
		}
		else {
			v.hitPitch = v.hitDecay = 0.f;
			v.hitGain = 1.f;
			v.circuit.voice.noiseSeed = 0;
		}
		if (const float vt = velToneOf(t, inst); vt > 0.f || tone[t].on) {  // (lot 25) VEL>TONE
			const int fam = voiceSoundFamily(static_cast<int>(std::lround(v.value(params, t, TP_VOICE))));
			tone[t].strike(vel, vt, fam, sampleRate);
			if (vt > 0.f) {
				if (!v.hitSeeded) {
					v.hitRng.seed(0x464F5245u + 977u * static_cast<uint32_t>(t));
					v.hitSeeded = true;
				}
				const float a = std::min(1.f, vt / kVelToneNew);
				const bool note = fam == SF_KICK || fam == SF_BASS || fam == SF_TONAL;  // a note stays in tune
				v.hitPitch += (note ? 0.003f : 0.012f) * a * v.hitRng.uniform();  // +-0.2 %, +-0.8 %
				v.hitDecay += 0.01f * a * v.hitRng.uniform();
			}
		}
		v.circuit.strike(inst, vel, key);
		strikeLayers(t, vel);  // (v3 couches)
		v.fx.strike(vel);
		v.fx.lfo.trig(clampInt(std::lround(v.value(params, t, soundFx(TF_LMODE))), 0, kLfoModes - 1),
		              clampInt(std::lround(v.value(params, t, soundFx(TF_LWAVE))), 0, kLfoWaves - 1),
		              v.value(params, t, soundFx(TF_LPHASE)));
		control(t, params, false);
		if (t == scTrack(params))
			sidechainHit(vel);
	}
	/// (v3 couches) The SAMPLE and MODAL layers of track `t` struck with its
	/// circuit (nothing when their levels are 0: the track of before).
	void strikeLayers(int t, float vel) {
		const float* L = trackIns[t].s.lay;
		TrackVoice& v = voice[t];
		if (L[LY_SLEVEL] > 0.f)
			v.sampleLayer.strike(layerSample(t), vel);
		if (L[LY_MLEVEL] > 0.f)
			v.modal.strike(vel, L, v.fx.pitch, sampleRate);
	}
	/// The file the SAMPLE layer of track `t` plays: OWN = the track's sample
	/// (null when it has none: silent), else a sound of the bank.
	const SampleData* layerSample(int t) const {
		int pick = static_cast<int>(std::lround(trackIns[t].s.lay[LY_SPICK]));
		return pick <= 0 ? sampleOf(t) : factoryLayers().get(pick - 1);
	}
	/// A hit of the side chain's track at `vel`: the envelope rises to it.
	void sidechainHit(float vel) {
		scGoal = std::max(vel, scRising ? scGoal : 0.f);
		scRising = true;
		scKey = scGoal;
		scHitAge = 0;
	}

	/// A control block of track `t`: what moves the coefficients (locks,
	/// envelopes, LFO, pressure). `advance`: the block's time passes (false
	/// on a hit, which only sets things again).
	void control(int t, const float* params, bool advance) {
		TrackVoice& v = voice[t];
		TrackChain& f = v.fx;
		float sr = sampleRate;
		f.setSampleRate(sr);
		auto P = [&](int k) { return v.value(params, t, soundFx(k)); };
		float dt = advance ? kControlBlock / sr : 0.f;

		// The LFO.
		float depth = bipolar(P(TF_LDEPTH));
		int mode = clampInt(std::lround(P(TF_LMODE)), 0, kLfoModes - 1);
		int wave = clampInt(std::lround(P(TF_LWAVE)), 0, kLfoWaves - 1);
		int dest = clampInt(std::lround(P(TF_LDEST)), 0, kLfoDests - 1);
		float lfo = 0.f;
		if (std::fabs(depth) > 1e-4f || lfoWanted[t]) {
			int sync = clampInt(std::lround(P(TF_LSYNC)), 0, 7);
			float inc, locked = -1.f;
			if (sync == 0) {
				float sp = P(TF_LSPEED);
				if (sp != f.speedAt) {
					f.speedAt = sp;
					f.speedHz = 0.05f * std::exp2(9.f * sp);
				}
				inc = f.speedHz * dt;
			}
			else {
				float ticks = static_cast<float>(kSyncTicks[sync]);
				inc = dt * sr / (ticks * tempoTick());
				if (mode == LM_FREE && lastTick >= 0) {
					double ph = position() / ticks + P(TF_LPHASE);
					locked = static_cast<float>(ph - std::floor(ph));
				}
			}
			if (advance)
				f.lfo.advance(inc, mode, locked, dt);
			f.lfoRaw = f.lfo.fade(P(TF_LFADE)) * f.lfo.value(mode, wave);
			lfo = depth * f.lfoRaw;
		}
		else {
			f.lfo.since += dt;
			f.lfoRaw = 0.f;
		}
		f.lfoOut = lfo;
		f.lfoDest = dest;

		// The pressure (on CTRL 1, the step-1 law, it is applied at each sample).
		int pdest = clampInt(std::lround(P(TF_PDEST)), 0, kPressDests - 1);
		// A voice with no CTRL 1 (most of the CR-78, the 606's hats...): the
		// pressure goes to its DECAY instead, so that no pad is without effect.
		if (pdest == PD_C1 && !infoOf(v.circuit.instrument()).label[libControl(TP_C1)][0])
			pdest = PD_DECAY;
		float pp = v.pressure * P(TF_PAMT);

		// The pitch envelope, and what goes to the voice.
		float penv = 3.f * bipolar(P(TF_PENV));
		if (advance && f.pEnv > 1e-6f) {
			if (penv == 0.f)
				f.pEnv = 0.f;  // nothing to bend: the envelope is not followed
			else {
				float pt = P(TF_PTIME);
				if (pt != f.pTimeAt) {
					f.pTimeAt = pt;
					f.pCoef = std::exp(-dt * 6.9f / (0.005f * std::exp2(8.f * pt)));
				}
				f.pEnv *= f.pCoef;
			}
		}
		float pitch = 0.f;
		if (penv != 0.f && f.pEnv > 1e-6f)
			pitch += penv * f.pEnv;
		if (dest == LD_TUNE)
			pitch += lfo;
		if (pdest == PD_TUNE)
			pitch += pp;
		if (v.circuit.instrument() == kSampleInstrument) {  // (lot1512 liste, 17) SYNC
			pitch += syncOctaves(t);
			stretchNow[t] = syncStretch[t] ? syncSpeed(t) : 0.f;
		}
		else
			stretchNow[t] = 0.f;
		f.pitch = pitch;
		f.addDecay = (dest == LD_DECAY ? 0.5f * lfo : 0.f) + (pdest == PD_DECAY ? pp : 0.f) + allNow[AL_DECAY];
		f.addC1 = dest == LD_C1 ? 0.5f * lfo : 0.f;
		f.addC2 = dest == LD_C2 ? 0.5f * lfo : 0.f;
		f.pressC1 = pdest == PD_C1 ? P(TF_PAMT) : 0.f;

		// The filter envelope (AD), then the filter.
		if (advance) {
			if (f.fRising) {
				float atk = P(TF_FATK);
				atk *= atk;
				f.fEnv = atk < 1e-4f ? 1.f : f.fEnv + dt / atk;
				if (f.fEnv >= 1.f) {
					f.fEnv = 1.f;
					f.fRising = false;
				}
			}
			else if (f.fEnv > 1e-6f) {
				float fd = P(TF_FDEC);
				if (fd != f.fDecAt) {
					f.fDecAt = fd;
					f.fCoef = std::exp(-dt * 6.9f / (0.01f * std::exp2(9.f * fd)));
				}
				f.fEnv *= f.fCoef;
			}
		}
		int kind = clampInt(std::lround(P(TF_FTYPE)), 0, kFilterKinds - 1);
		// (corrjeu) ALL TRACKS closes a track with no filter too: a low pass, open at 0.
		const bool allClose = kind == FK_OFF && allNow[AL_CUTOFF] < 0.f;
		if (allClose)
			kind = FK_LP;
		f.chooseFilter(kind);
		if (kind != FK_OFF) {
			float key = P(TF_KEY);
			float oct = 10.f * P(TF_CUTOFF) + 8.f * bipolar(P(TF_FENV)) * f.fEnv + 4.f * P(TF_VELF) * (f.vel - 1.f);
			if (allClose) {  // its own filter settings are not heard with the filter off: not here either
				key = 0.f;
				oct = 10.f;
			}
			if (allNow[AL_CUTOFF] != 0.f)
				oct += 10.f * allNow[AL_CUTOFF];
			if (key > 0.f)
				oct += key * (4.f * ((((scaleMask >> t) & 1u) ? v.controls.tune : v.value(params, t, TP_TUNE)) - 0.5f) + pitch);
			if (dest == LD_CUTOFF)
				oct += 5.f * lfo;
			if (pdest == PD_CUTOFF)
				oct += 5.f * pp;
			float reso = clampF((allClose ? 0.f : P(TF_RESO)) + (dest == LD_RESO ? 0.5f * lfo : 0.f) + allNow[AL_RESO], 0.f, 1.f);
			// (reana3) Stopped: a resonance that sings by itself (MS-20, LADDER,
			// POLIVOKS) is brought down to 0.6 over a quarter of a
			// second, so it no longer sounds 1-2 s at -10 dBFS after Stop; the
			// knob is untouched, Play gives it back at once, and a pad struck
			// after the Stop plays it whole (a hit: advance false).
			if (!advance)
				f.quenchOn = false;
			f.quench = lastTick < 0 && f.quenchOn ? std::min(1.f, f.quench + dt / kStopQuenchSeconds) : 0.f;
			if (reso > kStopQuenchReso && f.quench > 0.f)
				reso += (kStopQuenchReso - reso) * f.quench;
			if (oct != f.octAt || reso != f.resoAt || kind != f.kindAt) {  // the coefficients, when they move
				f.octAt = oct;
				f.resoAt = reso;
				f.kindAt = kind;
				float hz = 20.f * std::exp2(oct);
				hz = hz < 20.f ? 20.f : (hz > 0.45f * sr ? 0.45f * sr : hz);
				f.hz = hz;
				f.reso = reso;
				f.trim = TrackChain::filterTrim(kind, reso, hz);  // (2026-11-17) the kinds at one level
				if (kind == FK_MS20)
					f.peak = ms20::peakFeedback(reso);
				else if (kind != FK_SEM) {
					f.g = std::tan(lib::kPi * hz / sr);
					f.k = 2.f - 1.9f * reso;
					// (2026-11-17, crash test) NOTCH: a wider notch (no kit uses it; it
					// was too thin for a drum: Cutoff did nothing).
					if (kind == FK_NOTCH)
						f.k = 6.f - 5.f * reso;
				}
			}
		}

		// Drive and destroy.
		float drive = P(TF_DRIVE) + allNow[AL_DRIVE];
		if (dest == LD_DRIVE)
			drive += 0.5f * lfo;
		if (pdest == PD_DRIVE)
			drive += pp;
		drive = clampF(drive, 0.f, 1.f);
		f.driveOn = drive > 1e-4f;
		// (2026-11-23, v1 drives) The TYPE rides in the track's insert state
		// (core::InsertState::drive: wherever the track's insert goes, it goes).
		int dtype = core::drive::clampType(trackIns[t].s.drive);
		// (lot 1512, verrous) A step's lock of the TYPE (LK_DTYPE), on its hit:
		// a change it makes or ends crossfades (TrackChain::typeFade).
		const bool typeLock = (v.lockMask >> LK_DTYPE) & 1ull;
		if (typeLock)
			dtype = core::drive::clampType(static_cast<int>(std::lround(v.lock[LK_DTYPE])));
		if (dtype != f.driveType) {
			// (an2212 moteurs) Turned by the hand while it sounds, it jumped (5 V): the same fade.
			if (typeLock || f.typeLocked || std::fabs(f.filtWas) > 1e-3f)
				f.typeFade(dtype, sr);
			else {
				f.driveType = dtype;
				f.hard.reset();  // a new curve starts clean (no click from the old state)
			}
		}
		f.typeLocked = typeLock;
		if (f.driveOn && dtype != core::drive::DT_SOFT)
			f.hardSet.set(dtype, drive, sr);
		else if (f.driveOn && drive != f.driveAt) {
			f.driveAt = drive;
			f.driveCtl.set(virusb::SAT_SOFT, drive, 100.f, 1.f / sr);
			f.driveIn = 1.f + 5.f * drive * drive;
			// (v10) The peak kept is not the level kept: +7.4 LU at the top on a
			// kick. Past 70 % (the most a factory kit has) the knob adds colour,
			// not level; nothing changes up to there.
			f.driveOut = (drive > 0.7f ? std::pow(10.f, -20.f * (drive - 0.7f) / 20.f) : 1.f) / softPeak(f.driveCtl, f.driveIn);
		}
		f.placeDrive(trackIns[t].s.dirt[DI_DPLACE] >= 0.5f);  // (29/12)
		const float* dirt = trackIns[t].s.dirt;
		f.fold.set(dirt, f.vel, (v.lockMask >> LK_FOLD) & 1ull ? v.lock[LK_FOLD] : dirt[DI_FOLD]);
		float bits = P(TF_BITS);
		f.bitsOn = bits > 1e-4f;
		if (f.bitsOn && bits != f.bitsAt) {
			f.bitsAt = bits;
			// (2026-11-17, crash test) 60 % of the travel did nothing (the
			// reducer is heard from 0.75 up): as before to 30 % (the kits sit
			// there), then the audible part spread from 40 % to the top.
			float b = bits <= 0.3f ? bits : bits <= 0.45f ? 0.3f + (bits - 0.3f) * (0.4f / 0.15f) : 0.7f + (bits - 0.45f) * (0.3f / 0.55f);
			f.bitsCtl.set(virusb::SAT_BITREDUCER, 0.2f + 0.73f * b, 100.f, 1.f / sr);
		}
		float crush = P(TF_CRUSH);
		f.crushOn = crush > 1e-4f;
		if (f.crushOn && crush != f.crushAt) {
			f.crushAt = crush;
			f.crushCtl.set(virusb::SAT_RATEREDUCER, crush, 100.f, 1.f / sr);
		}

		// EQ.
		float lo = P(TF_LOW), hi = P(TF_HIGH);
		f.eqOn = std::fabs(lo - 0.5f) > 1e-3f || std::fabs(hi - 0.5f) > 1e-3f;
		if (f.eqOn && (lo != f.lowAt || hi != f.highAt)) {
			f.lowAt = lo;
			f.highAt = hi;
			f.lowGain = std::pow(10.f, 0.75f * bipolar(lo));
			f.highGain = std::pow(10.f, 0.75f * bipolar(hi));
		}

		// The amp envelope.
		float atk = P(TF_ATK), hold = P(TF_HOLD);
		float atkSeconds = 0.5f * atk * atk;
		f.atkInc = atkSeconds * sr < 1.f ? 1.f : 1.f / (atkSeconds * sr);
		f.holdFree = hold >= 0.995f;
		f.holdSamples = static_cast<int>(2.f * hold * hold * sr);
		if (t >= 0 && t < 16 && holdSync[t] && !f.holdFree)  // (lot1512 liste, 18)
			f.holdSamples = static_cast<int>(holdSyncBeats(hold) * 60.f / std::max(20.f, tickBpm) * sr);
		f.ampOn = !(f.atkInc >= 1.f && f.holdFree);
		float dec = P(TF_DEC);
		if (allNow[AL_DECAY] != 0.f)
			dec = clampF(dec + allNow[AL_DECAY], 0.f, 1.f);
		if (f.ampOn && dec != f.decAt) {
			f.decAt = dec;
			f.decCoef = std::exp(-6.9f / (0.02f * std::exp2(8.f * dec) * sr));
		}
		f.velGain = (1.f - P(TF_VELA) * (1.f - f.vel)) * f.hitGain;  // (lot2012 foret2) hitGain: 1 but a flam's grace

		// Level, pan, sends, duck.
		f.levelMul = dest == LD_LEVEL ? std::max(0.f, 1.f + lfo) : 1.f;
		f.panAdd = dest == LD_PAN ? 0.5f * lfo : 0.f;
		f.echo = clampF(P(TF_ECHO) + (dest == LD_ECHO ? 0.5f * lfo : 0.f) + allNow[AL_ECHO], 0.f, 1.f);
		f.verb = clampF(P(TF_VERB) + (dest == LD_VERB ? 0.5f * lfo : 0.f) + allNow[AL_VERB], 0.f, 1.f);
		f.duck = P(TF_DUCK);
	}

	/// The TUNE track `t` plays when it is in the key: the free TUNE of the
	/// note of its degree (the lock of the hit, or the param without the
	/// jacks), then what a MOD jack adds, freely.
	float scaleTune(int t, const float* params) {
		TrackVoice& v = voice[t];
		int id = trackParam(t, TP_TUNE);
		bool locked = (v.lockMask >> TP_TUNE) & 1ull;
		const float* b = base ? base : params;
		float raw = locked ? v.lock[TP_TUNE] : b[id];
		float jack = locked ? 0.f : params[id] - b[id];
		int inst = v.circuit.instrument();
		scale::Pitch p = scale::pitchOf(inst);
		if (!p.pitched())
			return clampF(raw + jack, 0.f, 1.f);
		float c2 = p.readsC2() ? v.value(params, t, TP_C2) : 0.f;
		uint32_t stamp = keyStamp + core::tuning::live().generation.load(std::memory_order_relaxed) * 0x10001u;  // (SONS3 jeu) a tuning moves it too
		if (raw != v.scaleIn || inst != v.scaleInst || stamp != v.scaleStamp || c2 != v.scaleC2) {
			v.scaleIn = raw;
			v.scaleInst = inst;
			v.scaleStamp = stamp;
			v.scaleC2 = c2;
			v.scaleTune = scale::freeTune(p, raw, key, c2);
		}
		return clampF(v.scaleTune + jack, 0.f, 1.f);
	}

	struct Out {
		float left = 0.f, right = 0.f;
		float track[kTracks] = {};   // each track after its level, before the pan
		float trackK[kTracks] = {};  // 0.1 of it K-weighted (hitKw), for GenLevel
		float hit[kTracks] = {};     // velocity on the sample a track is struck
		// (2026-11-05) What the tracks send to Core's shared reverb (A) and echo (B), volts.
		float sendAL = 0.f, sendAR = 0.f, sendBL = 0.f, sendBR = 0.f;
		float sendCL = 0.f, sendCR = 0.f, sendDL = 0.f, sendDR = 0.f;  // (2026-11-20, volume2) buses C, D
	};

	/// The insert of the master bus (core/Insert.hpp): one for the machine. Its
	/// state is the surface's sound: in the Undo, the scenes, the bank's kits.
	core::Insert ins;
	/// The insert of each track (2026-11-02): the same house insert, after the
	/// track's chain (its EQ, its amp envelope), before LEVEL, the duck, PAN
	/// and the sends; the track's own output takes it too. Mono in; a stereo
	/// effect makes the track stereo and PAN a balance. None chosen (every
	/// patch and kit of before): the track as it was, to the sample, nothing
	/// run. One place only (no PRE / POST). The small engines are made with
	/// the machine (about 150 kB a track); the Space Echo and the house's Big
	/// only when chosen, on the UI thread (serviceTrackInserts()).
	core::Insert trackIns[kTracks];
	/// (ultime) The ModExt values as MOD plays them (null: the state: the sends of
	/// `dyn`, the inserts' own). A lock of the hit wins over both.
	const float* ext = nullptr;
	/// UI thread, at each frame (the panel; a test's frame): the Space Echo
	/// and the Big of the track inserts that want them.
	void serviceTrackInserts() {
		for (core::Insert& i : trackIns)
			i.serviceUi();
	}

	/// After the master bus (MasterBus, before the master level): a soft clip
	/// at 10 V, so that eight tracks cannot run away.
	static float masterBus(float x) { return 10.f * lib::fastTanh(0.1f * x); }
	/// (reana3) A lower ceiling (8.9 V) was tried against GEN SOUND's +1.3 dBTP:
	/// it made them worse on the knee (+1.6), they are the drawn voices' own
	/// crests between the samples (BITS, CRUSH), not the bus's: left at 10 V.
	static constexpr float kBusCeiling = 10.f;
	/// (final) The bus's clip with a linear zone (kKneeVolts): untouched
	/// below, then a tanh from there to the same 10 V ceiling (slope 1 at the
	/// knee, no corner). A new FORET's; a patch of before keeps masterBus().
	static constexpr float kKneeVolts = 6.f;
	static float kneeClip(float x) {
		float a = std::fabs(x);
		if (a <= kKneeVolts)
			return x;
		constexpr float room = kBusCeiling - kKneeVolts;
		float y = kKneeVolts + room * lib::fastTanh((a - kKneeVolts) / room);
		return x < 0.f ? -y : y;
	}
	/// (final) True: the bus clips with kneeClip() (a new FORET), false: the
	/// tanh of before (a patch saved before it; Surface::finalSet).
	bool clipKnee = false;
	/// (final) True: the side chain track muted (its own mute, or another
	/// track's solo) still raises kickEnv on its steps: the rack keeps
	/// pumping in a break. A new FORET's; a patch of before: off.
	bool ghostKick = false;
	/// (final) True: a track muted by its mute (or another's solo) lets its
	/// tail ring and its sends with it; only new hits are silent. A CUT and a
	/// drop still close in 0.5 / 5 ms. Off by default (a choice in the menu).
	bool muteTail = false;
	/// (final) LEVEL, PAN and MASTER as they move: 5 ms, as the mute
	/// (a hit of the track takes its own at once: a lock of LEVEL is a step).
	float levelNow[kTracks] = {}, panNow[kTracks] = {};
	/// (lot 25) VoiceLevels.hpp: true, the level of each voice brought to its family's (a new FORET);
	/// false, as they were (a patch saved before). VEL>TONE: a dose a track, -1 = nobody set it:
	/// kVelToneNew in a new FORET but on the circuits of the 808 and the 606 (their accent is a
	/// level, no more), 0 in a patch saved before.
	bool voiceTrims = false, velToneNew = false;
	float trimNow[kTracks] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
	float velTone[kTracks] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f};
	VelTone tone[kTracks];
	static bool velToneFlat(int inst) {
		if (isNone(inst))
			return true;
		if (isPerc(inst) || isBia(inst) || isSample(inst))
			return false;
		const int b = baseInstrument(inst);
		return (b >= lib::I808_BD && b < lib::I909_BD) || (b >= lib::I606_BD && b < lib::ISYN_FM);
	}
	float velToneOf(int t, int inst) const {
		return velTone[t] >= 0.f ? velTone[t] : velToneNew && !velToneFlat(inst) ? kVelToneNew : 0.f;
	}
	float masterNow = 0.f;
	bool smoothStarted = false;
	static float smooth(float& now, float target, float a) {
		float d = target - now;
		if (std::fabs(d) < 1e-4f)  // the last 0.01 %: there (a float step of 1e-4 x the coefficient would no longer move it)
			now = target;
		else
			now += d * a;
		return now;
	}
	/// (2026-11-05, son) The same curve at twice the rate (core::Clip2x),
	/// with Core's "Analog character".
	core::Clip2x clipL, clipR;
	/// (final) kneeClip() at twice the rate, as Clip2x does the tanh.
	struct KneeClip2x {
		halfband::Up2<> up;
		halfband::Down2<> down;
		float process(float x) {
			if (!std::isfinite(x)) {
				up.reset();
				down.reset();
				return 0.f;
			}
			float a, b;
			up.process(x, a, b);
			float y = down.process(kneeClip(a), kneeClip(b));
			return y > 10.f ? 10.f : (y < -10.f ? -10.f : y);
		}
	};
	KneeClip2x kneeL, kneeR;
	/// (v10) THE SOFT CEILING of FORET's output: untouched, sample for sample,
	/// while the crests stay under kLimit, the ones BETWEEN the samples too (a
	/// four point estimate of the middle of the last two intervals: the bus's clip
	/// holds 10 V on the samples, the signal rebuilt went to +2.6 dBTP). Over
	/// it the gain of both sides drops at once, holds 13 ms (half a period of
	/// 40 Hz) and comes back over 20 ms. No look-ahead: no delay, FORET stays
	/// where it was in time. (pass 2, tools/v10_rythme_ceiling.cpp) 10 and 80 ms
	/// took 41 % of the time of a HARDTEK set, and a steady low tone let go
	/// between its crests (-44 dB of distortion at 50 Hz); a crest that asks for
	/// kAgain of what is taken keeps it held: 16 % of the time, -147 dB, the same
	/// true peaks. What a crest between the samples comes to depends on the
	/// samples AFTER it: with white, full band hits (BREAKS) some still pass
	/// 0 dBTP, and even an exact detector, always late, does no better.
	struct SoftCeiling {
		static constexpr float kLimit = 8.5f;  // volts (RACINE's OUTPUT SAFE; 9.2: DUBSTEP still at +0.9 dBTP)
		bool enabled = true;  // false: the code of before (the tests' old takes)
		float hl[3] = {}, hr[3] = {};
		static constexpr float kHold = 0.013f, kRelease = 0.02f, kAgain = 0.8f;
		static constexpr float kNear = kLimit / 1.25f;  // a middle is at most 1.25 times its four samples
		float away = 0.f, cRel = 0.f, sr = 0.f;
		int hold = 0, holdLen = 0, quiet = 0;
		static float mid(const float* h, float x) {  // the middle of the interval before the last
			float m = 0.5625f * (h[0] + h[1]) - 0.0625f * (x + h[2]);
			return m < 0.f ? -m : m;
		}
		static float edge(const float* h, float x) {  // the middle of the last one (its two samples and the slope)
			float m = 0.375f * x + 0.75f * h[0] - 0.125f * h[1];
			return m < 0.f ? -m : m;
		}
		void process(float& l, float& r, float rate) {
			if (!enabled)
				return;
			if (rate != sr) {
				sr = rate;
				cRel = 1.f - std::exp(-1.f / (kRelease * sr));
				holdLen = static_cast<int>(kHold * sr);
			}
			if (!std::isfinite(l) || !std::isfinite(r)) {
				hl[0] = hl[1] = hl[2] = hr[0] = hr[1] = hr[2] = 0.f;
				return;
			}
			float a = std::max(std::fabs(l), std::fabs(r));
			if (a >= kNear)
				quiet = 0;
			else if (quiet < 4)
				quiet++;
			if (quiet < 4)  // one of the four samples may make a middle over the limit
				a = std::max(a, std::max(std::max(mid(hl, l), mid(hr, r)), std::max(edge(hl, l), edge(hr, r))));
			hl[2] = hl[1];
			hl[1] = hl[0];
			hl[0] = l;
			hr[2] = hr[1];
			hr[1] = hr[0];
			hr[0] = r;
			const float want = a > kLimit ? 1.f - kLimit / a : 0.f;
			if (want > away) {
				away = want;
				hold = holdLen;
			}
			else if (want > 0.f && want >= kAgain * away)
				hold = holdLen;
			else if (hold > 0)
				hold--;
			else if (away > 0.f) {
				away *= 1.f - cRel;
				if (away < 1e-5f)
					away = 0.f;
				if (away < want)
					away = want;
			}
			if (away > 0.f) {
				l *= 1.f - away;
				r *= 1.f - away;
			}
		}
	};
	SoftCeiling ceiling;
	/// (2026-11-17) The air shelf (+4 dB over ~7 kHz) and the DC blocker of the output.
	static constexpr float kAirGain = 0.5849f;  // 10^(4/20) - 1
	float shelfL = 0.f, shelfR = 0.f, dcL = 0.f, dcR = 0.f, shelfA = 0.f, dcA = 0.f, shelfSr = 0.f;

	/// One sample. `params` are the module's params (kParams); `individual`: a
	/// track whose own output is patched leaves the mix.
	Out process(const float* params, const bool* individual, bool voiceOn = true) {
		Out out;
		samplesSinceTick++;
		float dt = 1.f / sampleRate;
		for (int i = fires.count - 1; i >= 0; i--) {
			Fire& f = fires.item[i];
			if (f.delay > 0) {
				f.delay--;
				continue;
			}
			if (strike(f, params))
				out.hit[f.track] = std::max(out.hit[f.track], 0.01f + f.vel);
			fires.removeAt(i);
		}
		rollRun(params, out.hit);  // (v2 styles rythme) JEU: the hand rolls
		// (final) LEVEL, PAN, MASTER glide over 5 ms (the first sample: where they are).
		float glideA = std::min(1.f, 200.f * dt);
		if (!smoothStarted) {
			smoothStarted = true;
			masterNow = levelGain(params[P_MASTER]) * energyTilt() * sceneGain;
			for (int t = 0; t < kTracks; t++) {
				trimNow[t] = voiceTrims ? voiceTrimGain(static_cast<int>(std::lround(voice[t].value(params, t, TP_VOICE)))) : 1.f;
				levelNow[t] = levelGain(voice[t].value(params, t, TP_LEVEL)) * trimNow[t];
				panNow[t] = voice[t].value(params, t, TP_PAN);
			}
		}
		float master = smooth(masterNow, levelGain(params[P_MASTER]) * energyTilt() * sceneGain, glideA);
		bool scopeTick = false;
		bool block = controlCount <= 0;
		controlCount = block ? kControlBlock - 1 : controlCount - 1;
		if (block)
			allGlide();  // (corrjeu) ALL TRACKS
		if (block) {  // (r4) what a hit gives fades over about eight seconds
			if (hitKSr != sampleRate) {
				hitKSr = sampleRate;
				hitK = std::exp(-static_cast<float>(kControlBlock) / (8.f * sampleRate));
				for (levelmatch::KWeight& w : hitKw)
					w.setRate(sampleRate);
				mixKl.setRate(sampleRate);
				mixKr.setRate(sampleRate);
				mixA = 1.0 / (2.0 * sampleRate);
			}
			for (int t = 0; t < kTracks; t++) {
				hitE[t] *= hitK;
				hitW[t] *= hitK;
			}
		}
		// The side chain: up to the goal in about a millisecond, then the release.
		if (block) {
			float rel = params[M_SC_RELEASE];
			if (rel != scReleaseAt) {
				scReleaseAt = rel;
				scRelease = std::exp(-1.f / (0.05f * std::exp2(4.f * rel) * sampleRate));
				scAttack = 1.f - std::exp(-1.f / (0.0005f * sampleRate));
			}
		}
		if (scRising) {
			kickEnv += (scGoal - kickEnv) * scAttack;
			if (kickEnv >= scGoal - 1e-3f) {
				kickEnv = scGoal;
				scRising = false;
			}
		}
		else
			kickEnv *= scRelease;
		int scFrom = scTrack(params);
		// (2026-11-05) The detail of the dynamics: at the rate of the machine.
		if (dynSr != sampleRate) {
			dynSr = sampleRate;
			for (int t = 0; t < kTracks; t++) {
				duckOwn[t].setSampleRate(sampleRate);
				gate[t].setSampleRate(sampleRate);
			}
		}
		if (scHitAge < (1 << 30))
			scHitAge++;
		if (block) {
			for (int t = 0; t < kTracks; t++) {
				if (dyn.gateOn(t) || gate[t].g < 1.f)
					gateNow[t] = dyn.gateSet(t);
				if (dyn.duckOwn[t])
					duckNow[t] = dyn.duckSet(t, 0.f);
			}
		}
		if (dyn.glueOwn && (block || !bus.glueDetail))
			glueNow = dyn.glueSet();
		bus.glueDetail = dyn.glueOwn ? &glueNow : nullptr;
		float echoL = 0.f, echoR = 0.f, verbL = 0.f, verbR = 0.f;
		for (int t = 0; t < kTracks; t++) {
			TrackVoice& v = voice[t];
			TrackChain& fx = v.fx;
			// RETRIG: the voice again, fading over R.Len.
			if (fx.retrigLeft > 0) {
				fx.retrigLeft--;
				if (--fx.retrigIn <= 0) {
					fx.retrigIn = fx.retrigEvery;
					float fade = 1.f - 0.75f * (1.f - static_cast<float>(fx.retrigLeft) / static_cast<float>(fx.retrigTotal));
					if (audible(t)) {
						sound(t, v.circuit.instrument(), fx.retrigVel * fade, params);
						out.hit[t] = std::max(out.hit[t], 0.01f + fx.retrigVel * fade);
					}
				}
			}
			if (block && v.lockMask)
				for (int i = 0; i < v.movingCount; ++i) {
					const int k = v.moving[i].id;
					if (((v.lockMask & ~v.slideMask) >> k) & 1ull)
						v.lock[k] = stepLockPlayed(k, lockOwn(t, k, params), v.moving[i].value);
				}
			if (v.slideMask) {  // (lot 0812D, verrous, G2) the locks slide, a control block at a time
				v.slideAge += 1.0;
				if (block)
					slideApply(t, params);
			}
			if (block)
				control(t, params, true);
			// (r4 perf) asleep: the voice and its chain give silence, not computed.
			bool hit = v.dozeHit;
			v.dozeHit = false;
			float y = 0.f;
			if (v.doze.run(hit || v.pressure > 0.f || fx.retrigLeft > 0, dt)) {
				lib::Controls& c = v.controls;
				c.timeScale = stretchNow[t];  // (lot1512 liste, 17)
				c.tune = v.value(params, t, TP_TUNE);
				if ((scaleMask >> t) & 1u)
					c.tune = scaleTune(t, params);
				if (v.bassTune >= 0.f)
					c.tune = v.bassTune;  // (lot1512 son, 4) K.BASS
				c.decay = v.value(params, t, TP_DECAY);
				if (decayAdd > 0.f)
					c.decay = std::min(1.f, c.decay + decayAdd);
				c.c1 = v.value(params, t, TP_C1);
				c.c2 = v.value(params, t, TP_C2);
				c.x[0] = v.value(params, t, TP_X1);
				c.x[1] = v.value(params, t, TP_X2);
				c.x[2] = v.value(params, t, TP_X3);
				c.x[3] = v.value(params, t, TP_X4);
				c.x[4] = v.value(params, t, TP_X5);
				c.x[5] = v.value(params, t, TP_X6);
				if (fx.addDecay != 0.f)
					c.decay = clampF(c.decay + fx.addDecay, 0.f, 1.f);
				if (fx.addC1 != 0.f)
					c.c1 = clampF(c.c1 + fx.addC1, 0.f, 1.f);
				if (fx.addC2 != 0.f)
					c.c2 = clampF(c.c2 + fx.addC2, 0.f, 1.f);
				c.press = 0.f;
				if (v.pressure > 0.f && fx.pressC1 > 0.f) {
					c.press = fx.pressC1 * v.pressure;
					c.c1 = std::min(1.f, c.c1 + c.press);  // step 1: 0.4, the default of P.Amt
				}
				c.pitch = fx.pitch + v.hitPitch + v.rollPitch;
				if (v.hitDecay != 0.f)
					c.decay = clampF(c.decay + v.hitDecay, 0.f, 1.f);
				// (r2, relecture) What rings: is the track still that voice? (a scene, a kit, VOICE: a
				// tail keeps the controls it was struck with, it does not take the new sound's)
				const float voiceNow = v.value(params, t, TP_VOICE);
				if (voiceNow != v.circuit.voiceAt) {
					v.circuit.voiceAt = voiceNow;
					v.circuit.left = v.circuit.struck >= 0 && voiceInstrument(static_cast<int>(std::lround(voiceNow))) != v.circuit.struck;
				}
				y = v.circuit.step(c, sampleRate);
				// (v3 couches) The layers summed, then the effects. At rest (C.LEVEL 1,
				// nothing struck on the others) the circuit as it was, to the sample.
				{
					const float* L = trackIns[t].s.lay;
					if (L[LY_CLEVEL] != 1.f)
						y *= L[LY_CLEVEL];
					if (v.sampleLayer.active)
						y += L[LY_SLEVEL] * v.sampleLayer.step(L[LY_STUNE], L[LY_SDECAY], 0.f, 0.5f, 1.f, 0.f, c.pitch, sampleRate, true);
					if (v.modal.active)
						y += L[LY_MLEVEL] * v.modal.step();
				}
				if (tone[t].on)
					y = tone[t].process(y);  // (lot 25) VEL>TONE
				y = fx.process(y);
				v.doze.heard(std::fabs(kTrackVolts * y), dt);
			}
			if (!mute[t])
				muteDry[t] = false;  // (corr rythme, C14)
			float target = audible(t) || (muteTail && !muteDry[t] && !cut && !(((dropMask | songDrop) >> t) & 1u)) ? 1.f : 0.f;
			// 5 ms; a CUT closes in half a millisecond.
			v.mute += (target - v.mute) * std::min(1.f, (cut ? 2000.f : 200.f) * dt);
			if (block)  // (lot 25)
				trimNow[t] = voiceTrims ? voiceTrimGain(static_cast<int>(std::lround(v.value(params, t, TP_VOICE)))) : 1.f;
			float level = smooth(levelNow[t], levelGain(v.value(params, t, TP_LEVEL)) * trimNow[t], glideA) * v.mute * fx.levelMul * v.hitGain;
			float panGlided = smooth(panNow[t], v.value(params, t, TP_PAN), glideA);
			if (fx.duck > 0.f && t != scFrom) {
				if (dyn.duckOwn[t]) {
					// (2026-11-05) The track's own envelope: the hit keys it for
					// three of its attacks, then HOLD, RELEASE, CURVE.
					core::dyn::DuckSet& ds = duckNow[t];
					ds.depth = fx.duck;
					float keyLen = std::max(1.f, 3.f * ds.attackMs * 0.001f * sampleRate);
					float key = static_cast<float>(scHitAge) < keyLen ? scKey : 0.f;
					level *= duckOwn[t].process(ds, key);
				}
				else
					level *= duckLaw[t].of(fx.duck, kickEnv, sampleRate);
			}
			// (2026-11-05) The track's GATE, keyed by its own sound (OFF: nothing run).
			if (dyn.gateOn(t) || gate[t].g < 1.f) {
				float key = kTrackVolts * y;
				level *= gate[t].gain(gateNow[t], key, key);
			}
			float s = voiceOn ? kTrackVolts * level * y : 0.f;
			partOut[t] = s;  // (lot1512 sounddesign) the track's sound, for the followers (AMP from KICK...)
			float sR = s;  // the right side: the same, unless the track's insert widens it
			core::Insert& ti = trackIns[t];
			bool stereo = ti.sounding();
			// (ultime) The insert's dose and main settings as a lock of the hit or
			// MOD plays them, for this sample (put back after: the state stays).
			const uint64_t insLocks = v.lockMask & (((1ull << (LK_INS8 + 1)) - 1ull) & ~((1ull << LK_INSDOSE) - 1ull));
			const bool insPlay = stereo && ti.s.fx != core::IFX_NONE && (ext || insLocks);
			float insMixWas = 0.f, insPWas[core::kInsertMain] = {};
			int insMain[core::kInsertMain] = {-1, -1, -1, -1, -1};
			// (lot 0812D, verrous, G3) SLOT B's dose and main settings locked by
			// the hit, the same way (put back after). The same effect in A and B
			// shares its settings: B's lock then wins.
			const uint64_t insBLocks = v.lockMask & (((1ull << (LK_INSB8 + 1)) - 1ull) & ~((1ull << LK_INSBDOSE) - 1ull));
			// (lot 0812F, insertb) and MOD on B (ext: XV_DOSEB, XV_INSB), as on A.
			const bool insBPlay = stereo && ti.s.fx2 != core::IFX_NONE && (ext || insBLocks);
			float insMix2Was = 0.f, insBPWas[core::kInsertMain] = {};
			int insBMain[core::kInsertMain] = {-1, -1, -1, -1, -1};
			if (insPlay) {
				const core::InsertSpec& sp = core::insertSpec(ti.s.fx);
				insMixWas = ti.s.mix;
				if (ext)
					ti.s.mix = clampF(ext[XV_DOSE + t], 0.f, 1.f);
				if ((v.lockMask >> LK_INSDOSE) & 1ull)
					ti.s.mix = clampF(v.lock[LK_INSDOSE], 0.f, 1.f);
				for (int n = 0; n < core::kInsertMain; n++) {
					int m = sp.main[n];
					if (m < 0 || m >= sp.count || sp.p[m].steps)
						continue;  // a switch is never moved so
					insMain[n] = m;
					insPWas[n] = ti.s.p[ti.s.fx][m];
					if (ext)
						ti.s.p[ti.s.fx][m] = clampF(ext[XV_INS + t * core::kInsertMain + n], 0.f, 1.f);
					if ((v.lockMask >> (LK_INS4 + n)) & 1ull)
						ti.s.p[ti.s.fx][m] = clampF(v.lock[LK_INS4 + n], 0.f, 1.f);
				}
			}
			if (insBPlay) {
				const core::InsertSpec& sp = core::insertSpec(ti.s.fx2);
				insMix2Was = ti.s.mix2;
				if (ext)
					ti.s.mix2 = clampF(ext[XV_DOSEB + t], 0.f, 1.f);
				if ((v.lockMask >> LK_INSBDOSE) & 1ull)
					ti.s.mix2 = clampF(v.lock[LK_INSBDOSE], 0.f, 1.f);
				for (int n = 0; n < core::kInsertMain; n++) {
					int m = sp.main[n];
					const bool locked = (v.lockMask >> (LK_INSB4 + n)) & 1ull;
					if (m < 0 || m >= sp.count || sp.p[m].steps || (!locked && !ext))
						continue;
					insBMain[n] = m;
					insBPWas[n] = ti.s.p[ti.s.fx2][m];
					if (ext) {
						// The same effect in A and B shares the setting: B's MOD
						// only where it moves it (else A's MOD stays).
						float was = ti.s.p[ti.s.fx2][m];
						for (int a = 0; a < core::kInsertMain; a++)
							if (insMain[a] == m && ti.s.fx == ti.s.fx2)
								was = insPWas[a];
						float eb = clampF(ext[XV_INSB + t * core::kInsertMain + n], 0.f, 1.f);
						if (eb != was)
							ti.s.p[ti.s.fx2][m] = eb;
					}
					if (locked)
						ti.s.p[ti.s.fx2][m] = clampF(v.lock[LK_INSB4 + n], 0.f, 1.f);
				}
			}
			if (stereo) {
				// The track's insert, on the track before its level (the level,
				// the duck and a mute do not move what a drive hears), in volts.
				float l, r;
				if (insLocks | insBLocks)  // SLIDE OFF: the insert told these are locks
					ti.lockedA = insLocks != 0, ti.lockedB = insBLocks != 0;
				ti.preMono(voiceOn ? kTrackVolts * y : 0.f, l, r);
				ti.post(l, r);
				s = level * l;
				sR = level * r;
				if (!std::isfinite(sR))
					sR = 0.f;
			}
			if (insBPlay) {  // (lot 0812D) B first: A's put back last, as it was before both
				ti.s.mix2 = insMix2Was;
				for (int n = core::kInsertMain - 1; n >= 0; n--)
					if (insBMain[n] >= 0)
						ti.s.p[ti.s.fx2][insBMain[n]] = insBPWas[n];
			}
			if (insPlay) {
				ti.s.mix = insMixWas;
				for (int n = 0; n < core::kInsertMain; n++)
					if (insMain[n] >= 0)
						ti.s.p[ti.s.fx][insMain[n]] = insPWas[n];
			}
			if (!std::isfinite(s))
				s = 0.f;
			// The track's own output is mono: the two sides of a stereo insert, summed.
			out.track[t] = stereo ? 0.5f * (s + sR) : s;
			{  // (r4)
				float k = out.trackK[t] = hitKw[t].process(0.1f * out.track[t]);
				hitE[t] += static_cast<double>(k) * k;
			}
			float a = stereo ? std::max(std::fabs(s), std::fabs(sR)) : std::fabs(s);
			v.meter = a > v.meter ? a : v.meter * 0.9995f;
			if (v.flash > 0.f)
				v.flash -= dt;
			v.scopePeak = std::max(v.scopePeak, a);
			const float sepW = sepFade[t].step(individual && individual[t], sampleRate);  // (v1 coherence) 1 = no cable, as before
			if (sepW > 0.f) {
				s *= sepW;
				sR *= sepW;
				float pan = panGlided;
				if (fx.panAdd != 0.f)
					pan = clampF(pan + fx.panAdd, 0.f, 1.f);
				// A mono track: the pan. A stereo one (its insert): the same law
				// on its two sides, a balance.
				float gl = std::min(1.f, 2.f * (1.f - pan)), gr = std::min(1.f, 2.f * pan);
				out.left += s * gl;
				out.right += sR * gr;
				// The sends, after the level and the pan.
				if (fx.echo > 0.f) {
					echoL += s * gl * fx.echo;
					echoR += sR * gr * fx.echo;
				}
				if (fx.verb > 0.f) {
					verbL += s * gl * fx.verb;
					verbR += sR * gr * fx.verb;
				}
				// (2026-11-05) To Core's shared reverb (A) and echo (B), the same place.
				float sa = dyn.t[t][DS_SENDA], sb = dyn.t[t][DS_SENDB];
				if (ext) {  // (ultime) MOD on the sends
					sa = clampF(ext[XV_SENDA + t], 0.f, 1.f);
					sb = clampF(ext[XV_SENDB + t], 0.f, 1.f);
				}
				if ((v.lockMask >> LK_SENDA) & 1ull)  // (ultime) a step's throw
					sa = clampF(v.lock[LK_SENDA], 0.f, 1.f);
				if ((v.lockMask >> LK_SENDB) & 1ull)
					sb = clampF(v.lock[LK_SENDB], 0.f, 1.f);
				if (allNow[AL_SENDA] != 0.f)  // (corrjeu) ALL TRACKS
					sa = clampF(sa + allNow[AL_SENDA], 0.f, 1.f);
				if (allNow[AL_SENDB] != 0.f)
					sb = clampF(sb + allNow[AL_SENDB], 0.f, 1.f);
				if (sa > 0.f) {
					out.sendAL += s * gl * sa;
					out.sendAR += sR * gr * sa;
				}
				if (sb > 0.f) {
					out.sendBL += s * gl * sb;
					out.sendBR += sR * gr * sb;
				}
				// (2026-11-20, volume2) SEND C, SEND D (FX 4/4 DYN, section SENDS).
				float sc = dyn.t[t][DS_SENDC], sd = dyn.t[t][DS_SENDD];
				if (sc > 0.f) {
					out.sendCL += s * gl * sc;
					out.sendCR += sR * gr * sc;
				}
				if (sd > 0.f) {
					out.sendDL += s * gl * sd;
					out.sendDR += sR * gr * sd;
				}
			}
		}
		if (++voice[0].scopeCount >= kScopeBlock) {
			voice[0].scopeCount = 0;
			scopeTick = true;
		}
		if (scopeTick) {
			int at = (scopeAt.load(std::memory_order_relaxed) + 1) % kScope;
			for (int t = 0; t < kTracks; t++) {
				scope[t][at].store(voice[t].scopePeak, std::memory_order_relaxed);
				voice[t].scopePeak = 0.f;
			}
			scopeAt.store(at, std::memory_order_relaxed);
		}
		bus.setSampleRate(sampleRate);
		// (corr2 rythme, R3, U8) every track cut dry, or the machine's dry cut: 5 ms.
		{
			bool allDry = true;
			for (int t = 0; t < kTracks && allDry; t++)
				allDry = mute[t] && muteDry[t];
			returnsAllDry = allDry;
		}
		const bool retShut = cut || returnsCut || returnsAllDry;
		// (lot1512 niveaux, R3) The machine cut dry (every track, or dryCutAll for 100 ms):
		// the master stage's own tail goes too (dryOut, at the end).
		if (returnsCut)
			dryHold = 0.1f;
		else if (dryHold > 0.f)
			dryHold -= dt;
		const bool dryShut = returnsAllDry || dryHold > 0.f;
		dryShutWas = dryShut;
		returnMute += ((retShut ? 0.f : 1.f) - returnMute) * std::min(1.f, (cut ? 2000.f : 200.f) * dt);
		if ((returnsCut || returnsAllDry) && returnMute < 1e-4f) {
			if (bus.echoRun || bus.verbRun) {  // closed: emptied, nothing old comes back
				bus.echo.clear();
				bus.verb.clear();
				bus.echoRun = bus.verbRun = false;
			}
			returnsCut = false;  // (the machine's cut: open again, from empty)
		}
		// The insert, PRE: on the dry sum, before the bus (the sends go to the
		// echo and the reverb as they are, in parallel; the glue and the tape
		// take the insert's sound).
		// (2026-11-13, ultime v2_a) MOD on the master insert's main settings, this
		// sample (Insert::play; nothing moved there: nothing).
		if (ext)
			core::insertModPlay(ins, ext, XV_BUS);
		ins.pre(out.left, out.right);
		bus.setDetail(space);
		float returns = returnMute;
		if (busFlush > 0.f) {  // (fix2) flushAll(): 10 ms out, emptied, back
			busFlush -= 100.f * dt;
			if (busFlush <= 0.f) {
				busFlush = 0.f;
				bus.echo.clear();
				bus.verb.clear();
				bus.echoRun = bus.verbRun = false;
			}
			returns *= busFlush;
		}
		bus.process(out.left, out.right, echoL, echoR, verbL, verbR, kickEnv, params, tickBpm, returns);
		// (2026-11-17, crash test "sortie") The air FORET lacked: +4 dB over
		// ~7 kHz (a first-order shelf), before the bus's clip.
		if (shelfSr != sampleRate) {
			shelfSr = sampleRate;
			shelfA = 1.f - std::exp(-2.f * lib::kPi * 7000.f / sampleRate);
			dcA = 1.f - std::exp(-2.f * lib::kPi * 10.f / sampleRate);
		}
		shelfL += shelfA * (out.left - shelfL);
		shelfR += shelfA * (out.right - shelfR);
		out.left += kAirGain * (out.left - shelfL);
		out.right += kAirGain * (out.right - shelfR);
		// (2026-11-17, crash test) No DC out of FORET (up to 0.15 V on some
		// kits and GEN): a 10 Hz high pass before the clip (the clip keeps its
		// 10 V), one estimate for both sides (the mid: no side added); a CUT
		// takes it away with the returns (returnMute): its silence stays silence.
		if (returnMute >= 0.999f)
			dcL += dcA * (0.5f * (out.left + out.right) - dcL);
		dcR = dcL * returnMute;
		out.left -= dcR;
		out.right -= dcR;
		if (!std::isfinite(dcL + dcR + shelfL + shelfR))
			dcL = dcR = shelfL = shelfR = 0.f;
		{  // (r4) what the mix gives before MASTER and the trim
			float a = mixKl.process(0.1f * out.left), b = mixKr.process(0.1f * out.right);
			mixNow = static_cast<double>(a) * a + static_cast<double>(b) * b;
			mixE += (mixNow - mixE) * mixA;
		}
		if (clipKnee) {  // (final) a linear zone to kKneeVolts, then the same ceiling
			if (core::analogOn()) {
				out.left = kneeL.process(out.left * master);
				out.right = kneeR.process(out.right * master);
			}
			else {
				out.left = kneeClip(out.left * master);
				out.right = kneeClip(out.right * master);
			}
		}
		else if (core::analogOn()) {
			out.left = 10.f * clipL.process(0.1f * out.left * master);
			out.right = 10.f * clipR.process(0.1f * out.right * master);
		}
		else {
			out.left = masterBus(out.left * master);
			out.right = masterBus(out.right * master);
		}
		// The sends to Core under MASTER too, as the mix they come from.
		out.sendAL *= master;
		out.sendAR *= master;
		out.sendBL *= master;
		out.sendBR *= master;
		out.sendCL *= master;  // (volume2)
		out.sendCR *= master;
		out.sendDL *= master;
		out.sendDR *= master;
		// The insert, POST: at the very end (it also moves its fades).
		ins.post(out.left, out.right);
		ceiling.process(out.left, out.right, sampleRate);  // (v10)
		// (lot1512 niveaux, R3) The machine cut dry: what the master stage still gives (Core's
		// analog character: JAZZ fell 2.7 dB each 10 ms, 130 ms to -60 dB, 40 ms without it)
		// fades out with the returns, 5 ms; back in 5 ms. 1 the rest of the time: untouched.
		if (dryShut || dryOut < 1.f) {
			dryOut += ((dryShut ? 0.f : 1.f) - dryOut) * std::min(1.f, 200.f * dt);
			if (dryOut > 0.9999f && !dryShut)
				dryOut = 1.f;
			out.left *= dryOut;
			out.right *= dryOut;
		}
		return out;
	}
};

}  // namespace foret
