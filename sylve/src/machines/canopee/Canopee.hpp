#pragma once
// CANOPÉE — the instrument without its Push surface: two layers, each an
// engine of the replicas (Hosts.hpp) with two snapshots A and B, the morph,
// the routing of the notes (stack, split, velocity split), the common
// arpeggiator and sequencer, the common effects, the pressure, the undo, the
// patch and the preset files of the hosted instruments.
//
// Layers are called UPPER (0) and LOWER (1); A and B are the two snapshots of
// a layer's sound, which the morph goes between.
//
// The params. Each layer keeps, for its snapshot A and its snapshot B, the
// engine and the values of its params (Snapshot). The host's own `knob` is
// what the engine plays: with B empty it is A; with B on the same engine it is
// A and B interpolated at the morph position (the continuous params; a switch
// takes the side the morph is on, flipping at the middle); with B on another
// engine each host plays its own snapshot and the two are crossfaded at equal
// power. Whatever moves a host's param (its own encoders and lower row, a
// page, the common page, a preset, its panel logic) is written back into the
// snapshot being edited (sync()): the host is never a second truth.
//
// Real time. Everything a layer can switch to is built once, in the
// constructor: a host of each engine per layer (26 surfaces, about 0.8 MB in
// all, plus 2 x 4 MB of effect lines). Switching engine is choosing another
// host and copying a snapshot into it: no allocation, no lock. Only the hosts
// that play run: the A host of each layer that is on, and its B host when the
// morph goes to another engine.
//
// The unified charter (2026-10-25): sixteen levels of Undo over the whole
// machine (core::UndoStack: the sound, the sequence, the scenes), the locks of
// the steps applied to the very params of the hosts (sinkLocks), the duck of
// the side-chain bus, a layer soloed, the bend of a note received with its
// expression, and what the hosts hold that is no param (HostExtras), saved
// with the patch and in the user bank.
//
// The assignable jacks (core/ModIn.hpp, 2026-10-25): what a MOD jack moves
// plays over the locks without being written into the sound (modPass(): the
// params of the hosts as the locks are, the other settings read with their
// offset); `mod.a` is kept by Undo, not by the scenes nor the bank.
//
// A layer taken out on its own jacks (2026-10-27, as FORET's tracks): with
// `layerOut[l]` set (the module sets it when UPPER L/R or LOWER L/R is
// cabled), the layer leaves the main output (and so what Push Core hears):
// its own chorus, echo, reverb and insert are the layer's and stay on its own
// jacks, which carry exactly what they did. The balance then only sets the
// other layer's gain; ENERGY still morphs both. Not saved: the cable decides.
//
// A line per layer, GEN, MUTATE, AUTO STORE (2026-11-03, Lines.hpp): LOWER
// may play a line of its own (seqLo, routed to LOWER only, the sequence then to
// UPPER only: LineSink), a setting of the scene, off = as before; each line
// has the anchor of MUTATE (LineAnchor), in the scenes, the Undo and the
// patch. AUTO STORE (as RACINE): a scene left keeps what it played
// (keepLeaving, in the recall's entry of Undo); on for a new CANOPEE, off for a
// patch saved before it. The dose of each layer's insert (its MIX) is FX
// setting 9 ("InsDose"): a lock, a MOD target, an automation lane, LIVE.
#include "../../core/FmtValue.hpp"  // (corr surface) one way to write a value
#include "../../core/ExportRelease.hpp"
#include "../../core/Words.hpp"  // (corr surface) the words of the display
#include "../../core/Doze.hpp"  // (v10) asleep in silence
#include "../../core/RackNrg.hpp"  // (lot 0812B) the rack's reach of its ENERGY
#include "../../core/Dyn.hpp"
#include "../../core/SepFade.hpp"  // (v1 coherence) an own jack fades in / out of the mix
#include "../../core/HarmonyLink.hpp"
#include "../../core/Insert.hpp"
#include "../../core/OwnFilter.hpp"  // (lot2012 filtres2) the layer's own filter
#include "../../core/LockGlide.hpp"  // (lot 0812F, glisse) the locks that slide
#include "Levels.hpp"  // (crash test) the level of each factory and own sound
#include "../../core/MeloFold.hpp"  // (lot1512 son, 1) the FOLD of a sound
#include "../../core/InsertMod.hpp"  // (ultime v2_b) the insert's main settings: locks, MOD targets
#include "../../core/Live.hpp"
#include "../../core/ModIn.hpp"
#include "../../core/NoteLink.hpp"
#include "../../core/RackXfade.hpp"  // (2026-11-05) wave 4: the rack crossfader
#include "../../core/Rate.hpp"
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"  // (patterns32) 32 scenes, the rack page on the buttons
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#include "Arp.hpp"
#include "Common.hpp"
#include "Fx.hpp"
#include "LayerShape.hpp"  // (29/12) the envelope of the layer's filter, its drive, its fold's place
#include "../orage/Fx.hpp"  // (final) orage::Limiter, the guard of the output
#include "../LevelMatch.hpp"  // (r2, son.md S1) the level of a sound DRAW drew, matched as it plays
#include "Json.hpp"
#include "Library.hpp"
#include "Lines.hpp"
#include "Strum.hpp"  // (SONS4 cordes)
#include "../onde/OndeSend.hpp"  // (lot2012 atelier4) ATELIER's tables (onde::SentShelf)

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

namespace canopee {

constexpr int kLayers = 2;
constexpr int kUpper = 0, kLower = 1;
constexpr const char* kLayerNames[kLayers] = {"UPPER", "LOWER"};
constexpr push::PushColor kLayerHue[kLayers] = {push::PushColor::Turquoise, push::PushColor::Orchid};
// A and B: amber and red, as on RACINE (the same two sounds, the same colours).
constexpr push::PushColor kSnapHue[2] = {push::PushColor::Amber, push::PushColor::Red};
constexpr int kPatchVersion = 1;

enum LayerMode { LM_STACK, LM_SPLIT, LM_VELOCITY, LM_COUNT };
constexpr const char* kModeNames[LM_COUNT] = {"Stack", "Split", "VelSplit"};
/// SON 1 / SON 2 (2026-11-04): at most two sounds, and how they play
/// together. Read from the sound (Canopee::combineOf), nothing more to save.
/// (2026-11-05, live batch) CB_ONE = "1 SON": SON 2 does not play (LOWER off,
/// every note to SON 1); added last so the numbers of before stay, and turned
/// first on the encoders (kCombineOrder).
enum Combine { CB_ENSEMBLE, CB_MORPH, CB_SPLIT, CB_VELSPLIT, CB_ONE, CB_COUNT };
constexpr const char* kCombineNames[CB_COUNT] = {"ENSEMBLE", "MORPH", "SPLIT", "VELSPLIT", "1 SOUND"};
/// The order the encoder turns COMBINE through (2026-11-05): 1 SON first.
constexpr int kCombineOrder[CB_COUNT] = {CB_ONE, CB_ENSEMBLE, CB_MORPH, CB_SPLIT, CB_VELSPLIT};
inline int combineStep(int cb, int d) {
	int at = 0;
	for (int k = 0; k < CB_COUNT; k++)
		if (kCombineOrder[k] == cb)
			at = k;
	at += d > 0 ? 1 : (d < 0 ? -1 : 0);
	at = at < 0 ? 0 : (at >= CB_COUNT ? CB_COUNT - 1 : at);
	return kCombineOrder[at];
}
/// Three letters of COMBINE for the display ("JUNO+PROPH ENS").
constexpr const char* kCombineShort[CB_COUNT] = {"ENS", "MOR", "SPL", "VEL", "one"};
constexpr const char* kSonNames[2] = {"SOUND 1", "SOUND 2"};
/// RACK NRG (2026-11-05, the charter § live 5): what the rack ENERGY of Session
/// does to CANOPEE: nothing (the default), its own ENERGY (the filters open),
/// or the morph SON 1 > SON 2 (as before the live batch).
enum RackNrg { RN_OFF, RN_ENERGY, RN_MORPH, RN_COUNT };
constexpr const char* kRackNrgNames[RN_COUNT] = {"OFF", "ENERGY", "MORPH"};

struct Snapshot {
	int engine = -1;  // -1: empty (a B that is not set)
	float v[kMaxParams] = {};
};

struct LayerSettings {
	bool on = true;
	float level = 1.f;  // 0..1.5
	int octave = 0;     // -3..3
	int transpose = 0;  // -12..12
	// (2026-11-05) The place of the sound in the stereo (-1 left .. +1 right, a
	// balance of its two sides after its effects) and a fine tune in cents
	// (-50..+50, through the bender of its engine: the thirteen alike). 0 = as before.
	float pan = 0.f;
	float fine = 0.f;
	// (r2, son.md S1) The trim of the engine's sound (before the insert, the
	// level and the effects), 1 = none: what GEN's DRAW measured so that a sound
	// drawn plays at the loudness of the others (LevelMatch). "trim" in the
	// sound, written only when set: a sound of before writes and plays as it did.
	float trim = 1.f;
	FxSettings fx;
	core::InsertState ins;  // the layer's insert (core/Insert.hpp): none by default
	// (corr2 melodie, M4) The gain after the insert PRE, 1 = none: where a hard GEN's
	// CLIP makes up what the level rider of the distortions (core/Insert.hpp ride())
	// takes back from its LEVEL. "postTrim" in the sound, written only when set.
	float postTrim = 1.f;
	// (lot1512 son, 1) FOLD (0..1), SYMM (-1..1), F.ENV (-1..1): the fold of the sound (core/MeloFold.hpp),
	// on the engine's sound before the insert; FX:SENDS 5-7. 0: not run, the sound of before to the bit.
	// "fold", "foldSym", "foldEnv" in the sound, written only when set.
	float fold = 0.f, foldSym = 0.f, foldEnv = 0.f;
	// (lot1512 ondebasse) VOICES of the sound (MACHINE 3/3): POLY (0, as before),
	// MONO (one note, the priority's; each new note starts again) or LEGATO (a key
	// over another slides there without a new attack, on the engines of the house:
	// Host::glides). PRIO: LAST, LOW, HIGH. GLIDE: seconds from one note to the
	// next (0 = none; the engines of the house); GL.MODE: always or in legato only.
	// "voice", "prio", "glide", "glideLeg" in the sound only when set.
	int voice = 0;
	int prio = 0;
	float glide = 0.f;
	bool glideLegato = false;
	// (lot2012 filtres2) The layer's own filter (core/OwnFilter.hpp): past the voices of
	// its engine (one filter for the layer: paraphonic), after the FOLD, before the insert. MODEL 0 = OFF (nothing in the path), 1..19 FILTER+'s cells;
	// CUTOFF 0..1 = 20 Hz .. 20.5 kHz, RESO, KEYTRK (the layer's last note, 1 = an octave
	// an octave), ENV (-1..1, the layer's level, FILTER+'s ENV). "lfModel", "lfCut",
	// "lfReso", "lfKey", "lfEnv" in the sound, written only when set: absent = OFF.
	float lfModel = 0.f, lfCut = 0.7f, lfReso = core::kOwnFilterReso, lfKey = 0.f, lfEnv = 0.f;
	// (29/12) Whatever the engine (LayerShape.hpp, core/SoundShape.hpp): an ADSR on that filter and how far
	// it moves the cutoff, a drive (its type, before or after the filter), what the velocity adds to the
	// FOLD and its place. FOLD's type (core::drive::FoldType). By key in the sound ("SHFAMT"...), written
	// only when set: absent = nothing added, the fold before the filter.
	core::shape::Set shape = layerShape();
	float foldType = 0.f;
};

/// (corr3) What Canopee::fxGet() / fxSet() reach of a LayerSettings, for the sample
/// playing: without the settings of the inserts (4 KB a copy, twice a sample).
struct FxPlay {
	struct Dose {
		float mix = 1.f;
	};
	FxSettings fx;
	Dose ins;
	float level = 1.f, pan = 0.f, fine = 0.f, fold = 0.f, foldSym = 0.f, foldEnv = 0.f;
	float lfModel = 0.f, lfCut = 0.f, lfReso = 0.f, lfKey = 0.f, lfEnv = 0.f;
	core::shape::Set shape;
	explicit FxPlay(const LayerSettings& s) : shape(s.shape) {
		fx = s.fx;
		ins.mix = s.ins.mix;
		level = s.level, pan = s.pan, fine = s.fine;
		fold = s.fold, foldSym = s.foldSym, foldEnv = s.foldEnv;
		lfModel = s.lfModel, lfCut = s.lfCut, lfReso = s.lfReso, lfKey = s.lfKey, lfEnv = s.lfEnv;
	}
};

/// A CANOPÉE sound: what a patch saves, what Undo keeps.
struct Sound {
	char name[24] = "Init";
	int category = CAT_PAD;
	int mode = LM_STACK;
	int split = 60;     // a note from here up goes to UPPER (split)
	int velSplit = 90;  // a velocity from here up goes to UPPER (velocity split)
	float balance = 0.f;  // -1 = UPPER alone .. +1 = LOWER alone, both at full in the middle
	LayerSettings layer[kLayers];
	Snapshot a[kLayers], b[kLayers];
	// (2026-11-05) The name of each sound (SON 1, SON 2: the factory sound
	// loaded there), so that the name says both ("Brass + Pad"); "" = none.
	char part[kLayers][16] = {};
	// (2026-11-18, SONS4) STRUM (Strum.hpp): 0 = off, "strum" in the patch only when set.
	int strum = 0;
};

/// Linear gains of the two layers for a balance: both at 1 in the middle.
inline float balanceGain(float balance, int layer) {
	float b = balance < -1.f ? -1.f : (balance > 1.f ? 1.f : balance);
	return layer == kUpper ? (b <= 0.f ? 1.f : 1.f - b) : (b >= 0.f ? 1.f : 1.f + b);
}

struct Layer {
	std::unique_ptr<Host> host[E_COUNT];
	// (FIX2) What the layer gave since PushCanopee's drawWatch reset it: the
	// notes it was sent, the sum of squares of its sound (trim, structure in).
	uint32_t heardNotes = 0;
	double heardSum = 0.0;
	uint32_t heardN = 0;
	// (FIX2) A sound loaded while it plays (Browse): the step its new settings
	// make in the wave is carried away in 2 ms (2 loads in 20 clicked, 0.68 V on
	// a CZ-101, 0.80 V on a Polysix). Nothing is delayed, nothing else touched.
	bool declickArm = false;
	float dkLastL = 0.f, dkLastR = 0.f, dkOffL = 0.f, dkOffR = 0.f;
	float seen[E_COUNT][kMaxParams];  // what CANOPÉE last knew of each host's params
	int8_t sent[128];                 // the note each incoming note was sent as, -1 = none
	uint8_t sentVel[128] = {};
	// (lot1512 ondebasse) VOICES MONO / LEGATO: the keys held (their order, 0 =
	// not held), the key that sounds, the engine's note held for it, the glide
	// (semitones over that note, now and where it goes) and the last pitch heard.
	uint32_t monoOrder[128] = {};
	uint8_t monoVel[128] = {};
	uint32_t monoCount = 0;
	int monoSrc = -1, monoT = -1;
	float glideNow = 0.f, glideTo = 0.f, lastPitch = -1.f;
	Pressure press;
	bool pressDirty = true;
	LayerFx fx;
	// The insert of the layer (core/Insert.hpp): its engines and fades; what it
	// plays is the layer's sound (sound.layer[l].ins), taken every 16 samples.
	// PRE: on the engine's sound, before the level and the layer's chorus,
	// echo and reverb; POST: after them (the layer's own outputs).
	core::Insert ins;
	core::drive::MeloFold mfold;      // (lot1512 son, 1) the sound's FOLD
	core::OwnFilter lfilt;            // (lot2012 filtres2) the layer's own filter (LayerSettings::lfModel)
	int keyNote = 60;                 // (lot2012 filtres2) its last note (KEYTRK)
	LayerShape shape;                 // (29/12) that filter's envelope, the drive, the fold after the filter
	float fade = 1.f;                 // on / off without a click
	float structGain = 1.f;           // (crash test) the chord and the resonance (Canopee::structStep)
	float resoGain = 1.f;             // (v10, pass 2) its resonance part alone: what the match hears
	float dcL = 0.f, dcR = 0.f;       // (crash test) the DC of the layer (Canopee: kDcHz)
	float outL = 0.f, outR = 0.f;     // the last sample (the layer's own outputs)
	// (r2, son.md S1) The trim heard (gliding to sound.layer[l].trim) and the
	// measure of a sound DRAW drew (levelmatch::Matcher), not saved.
	float trimNow = 1.f;
	levelmatch::Matcher match;
	// (corrfiltres, S5) THE LOOK AFTER. The match is over after 2 s of sound: a slow attack whose
	// chords pile up came out 5 to 10 dB over (JUNO of FREE: -9 LUFS). The same ear goes on for 4 s
	// more, three times at most, as long as the level is still 2 dB off; a sound, a level or an
	// effect the hand turned meanwhile ends it: the trim stays where it is.
	levelmatch::Matcher look;
	int looks = 0;
	float lookTrim = 1.f;
	// (2026-12-26) The trim the sound had when a GEN of notes kept it: the match or the look still
	// running may bring it down, not over this (PushCanopee's levelKept). 0: none, a sound just
	// drawn. Not saved.
	float roof = 0.f;
	// (corrfiltres, S5) A layer filter that takes most of the sound (FORMANT: 13 dB on a CZ of
	// FOREST) met the crests' limiter before it: the trim rose 20 dB, the sound 5. What it takes
	// goes to the trim after it; > 0 while the two cross, their product held.
	float shift = 0.f;
	uint32_t lookKey = 0;
	int lookRekey = 0;  // (corrlis) samples before the key of a look read from a patch is taken
	static constexpr int kLooks = 3;
	static constexpr float kLookDb = 2.f;
	// (lot2012 niveaux2) While CHANT's link plays this layer: its loudness of late, after the
	// trim (what the hand hears), the level CHANT's instrument must come out at. Off: not run.
	bool recentOn = false;
	levelmatch::Recent recent;
	// (lot2012 premiere) Blocks the render of a sound just drawn gave its match (PushCanopee's
	// firstLevelTake): its first blocks of its own still glide in 40 ms. 0: none, as before.
	int firstSeed = 0;
	bool firstFast = false;  // a render's level taken, none of the sound's own blocks yet: 10 ms
	// (lot2012 niveaux3) The gain of the layer's crest limiter (1 = at rest): see kLayerCrest.
	float crestG = 1.f;
	// (v6) A CLIP a hard GEN put on the sound: when the match ends short of its
	// target (the crests of stabs held it), the CLIP's LEVEL makes up the rest
	// (from 0.6, at most kClipLiftMax). False: nothing (every other sound).
	bool clipLift = false;
	double clipEin = 0.0, clipEout = 0.0;  // the energy into and out of the insert PRE while it is measured
	// (v10) K-weighted, over the last second (the gain of the match settled): by
	// plain energy the CLIP of a low stab (HARDTEK) came out 3 dB under the other
	// GEN and that of a voice (SOURCE's TRIBE) 5 dB over.
	levelmatch::KWeight clipK[4];
	double clipFade = 1.0;
	// (corrfiltres, M1) What the layer's own filter takes away (or adds), while the match
	// measures: it comes after the match's ear, which believed the sound right.
	levelmatch::KWeight filtK[4];
	double filtEin = 0.0, filtEout = 0.0;
	float filtGain() const {
		if (!(filtEin > 1e-9))
			return 1.f;
		const double g = std::sqrt(filtEout / filtEin);
		return static_cast<float>(g < 0.1 ? 0.1 : (g > 3.0 ? 3.0 : g));
	}
	// (v10, pass 2) Then what comes out of the CLIP itself, measured as any sound
	// (the estimate above left HRDTECHN 2.8 dB over): its LEVEL corrected once.
	levelmatch::Matcher clipMatch;
	// (lot1512 niveaux, M9) CANOPEE's hard GEN: the CLIP's make-up heard from the match's first block
	// (0.4 s), as a gain after the insert, instead of at its end (1.1 s): the first bar of TEKNO and
	// HARDTEK sat 2 to 6 LU under. The landing then takes over (earlyTrim back to 1, gliding): what
	// it lands on is as before. False / 1: nothing (every other sound, every patch).
	bool clipEarly = false;
	float earlyTrim = 1.f, earlyNow = 1.f;
	int earlyBlocks = 0;
	// (corr2 melodie, M4) The rider's gain on the CLIP while it is measured (summed, counted),
	// the post trim heard (gliding to sound.layer[l].postTrim).
	double rideSum = 0.0;
	uint32_t rideN = 0;
	float postNow = 1.f;
	float morphShown = -1.f;          // the morph position the host was last set at
	// (2026-11-05, sound batch) Its Duck (core/Dyn.hpp), the level of the other
	// sound when that keys it, and what it sends to Core's shared FX this sample.
	core::dyn::Duck duck;
	core::dyn::KeyFollower duckKey;
	float sendA[2] = {}, sendB[2] = {};
	float sendC[2] = {}, sendD[2] = {};  // (v1 coherence) buses C, D
	// (final) Engines this layer left, still run unheard until their voices
	// have rung off (-1 = none): a host that is not processed keeps its voices
	// frozen in their release, and they came back as a ghost tail on return.
	static constexpr int kDrains = 2;
	int drain[kDrains] = {-1, -1};
	int drainLeft[kDrains] = {}, drainQuiet[kDrains] = {};
	// (corr3) The same for a layer muted or off: its voices and its effects run unheard until they are silent.
	int tailLeft = 0, tailQuiet = 0;
	Layer() {
		for (int e = 0; e < E_COUNT; e++) {
			host[e] = makeHost(e);
			host[e]->copyTo(seen[e]);
		}
		std::memset(sent, -1, sizeof(sent));
	}
};

struct Canopee : NoteSink {
	voix::Mine mine;  // (lot 21) MY 1 .. MY 8: the phrases written by hand, for SPEAK, VOCODER and HARMO (Lyrics.hpp)
	Sound sound;
	Layer layer[kLayers];
	Library library;
	Arp arp;
	Seq seq;
	// A line per layer (2026-11-03, Lines.hpp): LOWER's own line (its notes,
	// its length; the step, the gate and Play are the sequence's), what the
	// lines are, and the anchor of MUTATE of each (0 = UPPER's sequence, 1 =
	// LOWER's line). `lines.kind` LN_ONE = as before: one sequence, both layers.
	Seq seqLo;
	// (lot1512 liste) S1 Line CH+MEL (UP_BOTH): SON 1's second line, the MELODY, on SON 1's
	// own sound (upSink); the sequence keeps the CHORDS. Off (CHORDS, MELODY): silent, as before.
	Seq seqMel;
	bool editMel = false;  // Clip edits the MELODY line (the arrows of Clip; not saved: a view)
	LineAnchor melAnchor;  // the MELODY's anchor of MUTATE (Delete + New back to it), as each line's
	LineSettings lines;
	bool melTwo() const { return lines.up == UP_BOTH; }
	LineAnchor anchor[kLayers];
	// (2026-12-10) The leash of DRIFT (core/DriftLeash.hpp, PAS 6/6 CHAIN encoders
	// 3-4): indexes of kLeashPercent and kHomeEvery, 0 = OFF. The machine's, not a
	// scene's: in the Undo and the patch ("driftLeash", "homeEvery").
	int leash = 0, homeEvery = 0;
	// (lot 0812B, C3) CANOPEE FOLLOWS THE KEY: the key the lines (the sequence,
	// LOWER's line, the anchors) are written in, and Core's last seen. When
	// Core's key changes (Scales, a scene's KEY), the notes are moved into the
	// new one (retuneNote); a scene keeps the key it was stored in and comes
	// back moved into the key of the moment. -1 = not known (a patch of
	// before, a scene of before): taken as it is, nothing moved.
	int keyRoot = -1, keyMood = -1;
	int keyDrift = 0;  // the semitones the lines moved since written: kept within +- 7
	int keyNowRoot = -1, keyNowMood = -1;
	// (clavier) Samples left after a patch is read in which another key than its lines' is not
	// followed: Core has not given its own yet, and a note off the mood does not come back from
	// a scale and back (E in C minor: F).
	int keyHold = 0;
	/// Core's key now (each tick, each event): the lines follow it.
	void followKey(int root, int mood) {
		if (mood < 0 || mood >= theory::kMoodCount)
			return;  // a scale out of the list (a test's own): nothing followed
		if (keyHold > 0) {
			if (theory::floorMod(root, 12) != keyRoot || mood != keyMood)
				return;
			keyHold = 0;
		}
		keyNowRoot = theory::floorMod(root, 12);
		keyNowMood = mood;
		retuneToNow();
	}
	void retuneToNow() {
		if (keyNowRoot < 0 || keyNowMood < 0)
			return;
		if (keyRoot < 0 || keyMood < 0) {
			keyRoot = keyNowRoot;
			keyMood = keyNowMood;
			keyDrift = 0;
			return;
		}
		if (keyRoot == keyNowRoot && keyMood == keyNowMood)
			return;
		int shift = theory::floorMod(keyNowRoot - keyRoot, 12);
		if (shift > 6)
			shift -= 12;
		if (keyDrift + shift > 7)
			shift -= 12;
		else if (keyDrift + shift < -7)
			shift += 12;
		const theory::Scale& from = theory::mood(keyMood);
		const theory::Scale& to = theory::mood(keyNowMood);
		// (corr3) A line MUTATE wrote stays known as its own (LineAnchor::out): Delete + New still finds the anchor.
		auto tuned = [&](Seq& q, LineAnchor& a) {
			const bool out = a.set && a.out == lineHash(q.step, q.length);
			retuneSteps(q.step, Seq::kSteps, from, keyRoot, to, keyNowRoot, shift);
			if (a.set)
				retuneSteps(a.step, Seq::kSteps, from, keyRoot, to, keyNowRoot, shift);
			if (out)
				a.out = lineHash(q.step, q.length);
		};
		tuned(seq, anchor[0]);
		tuned(seqLo, anchor[1]);
		tuned(seqMel, melAnchor);  // (lot1512 liste)
		keyDrift += shift;
		keyRoot = keyNowRoot;
		keyMood = keyNowMood;
	}
	/// What a line plays into: the router, with the layers it may reach
	/// (UPPER's sequence UPPER only, LOWER's line LOWER only, its locks not
	/// played: the locks are the sequence's).
	struct LineSink : NoteSink {
		Canopee* c = nullptr;
		uint8_t mask = 3;
		bool locks = true;
		void sinkOn(int note, int velocity) override { c->sinkOnMask(note, velocity, mask); }
		void sinkOff(int note) override { c->sinkOff(note); }
		void sinkLate(float ticks) override { c->sinkLate(ticks); }  // (FIX2) HUMAN
		void sinkLocks(const core::LockList<8>* l) override {
			if (locks)
				c->sinkLocks(l);
		}
		void sinkGlide(const core::LockList<8>* next, int ticks) override {  // (lot 0812F)
			if (locks)
				c->sinkGlide(next, ticks);
		}
	};
	LineSink upSink, loSink;
	/// (lot1512 liste) SON 1's MELODY line (CH+MEL): into SON 1's sound, as upSink; its
	/// steps' locks only when it has some (a step of the melody without locks leaves the
	/// CHORDS' locks playing on the shared sound).
	struct MelSink : LineSink {
		bool had = false;
		void sinkOn(int note, int velocity) override { c->sinkOnMask(note, velocity, mask, true); }
		void sinkOff(int note) override { c->sinkOffFrom(note, true); }
		void sinkLocks(const core::LockList<8>* l) override {
			if (l && l->count() > 0) {
				c->sinkLocks(l);
				had = true;
			}
			else if (had) {
				c->sinkLocks(nullptr);
				had = false;
			}
		}
		void sinkGlide(const core::LockList<8>* next, int ticks) override {
			if (next && next->count() > 0)
				c->sinkGlide(next, ticks);
		}
	} melSink;
	StrumQueue strumQ;  // (SONS4) the chord's notes held back a moment (Strum.hpp)
	/// What the sequence plays into: both layers (as before), or UPPER alone
	/// when LOWER has a line of its own.
	NoteSink& seqSink() { return lines.duo() ? static_cast<NoteSink&>(upSink) : static_cast<NoteSink&>(*this); }
	/// The line Clip, Record and the panel edit: the sequence, or LOWER's line
	/// when LOWER has one and is the layer edited.
	bool editsLower() const { return lines.duo() && focus == kLower; }
	/// (lot1512 liste) Clip edits SON 1's MELODY line (CH+MEL, the arrows of Clip).
	bool editsMel() const { return melTwo() && editMel && !editsLower(); }
	Seq& editLine() {
		Seq& r = editsLower() ? seqLo : editsMel() ? seqMel : seq;
		r.record = seq.record;  // Record is the sequence's: the line edited follows it
		return r;
	}
	const Seq& editLine() const { return editsLower() ? seqLo : editsMel() ? seqMel : seq; }
	// (lot 2012, record) Set by the surface: a pad replayed by Core's note loop is
	// not recorded (recordMute); clock stopped, only Clip step-records (recStepOk).
	bool recordMute = false, recStepOk = true;
	// AUTO STORE (2026-11-03, as RACINE): a scene left keeps what it played.
	// Off here (the machine of before, its tests); the module turns it on for a
	// new CANOPEE, and a patch saved before it loads with it off.
	bool autoStore = false;
	float sampleRate = 48000.f;
	float bpm = 120.f;

	// The morph, 0 = A .. 1 = B, for both layers. The strip sets the target,
	// the position follows it in a few milliseconds.
	float morph = 0.f, morphTarget = 0.f;
	// What the pages edit: the layer, and which snapshot of it.
	int focus = kUpper;
	bool editB = false;

	// The notes coming in (pads, the clip-on, the arpeggiator, the sequencer).
	uint8_t refs[128] = {};
	uint8_t velOf[128] = {};  // (réanalyse 4) the velocity a note started with (a Keybed layer reads it)
	uint8_t route[128] = {};  // bit n: layer n got it
	uint8_t aims[128] = {};   // (corr3) who holds it: bit n = a line, for layer n; kAimHand = the router (the hand, the arpeggio)
	static constexpr uint8_t kAimHand = 0x80;
	bool arpParked = false, dryParked = false;
	float transportGain = 1.f;
	uint8_t parked[128] = {};
	uint8_t held[128] = {};   // under the hand (before the arpeggiator)
	uint8_t heldVel[128] = {};
	float pressure[128] = {};  // per note, from the pads (poly aftertouch)
	float channelPressure = 0.f;

	// CANOPÉE's own clock while Core is stopped (the arpeggiator still plays).
	double freePhase = 0.0;
	int64_t freeTick = 0;
	bool wasRunning = false;
	int syncCount = 0;

	// A layer soloed (Track, the console), -1 = none. Not saved.
	int solo = -1;
	// (2026-11-05, the charter § live 10) A sound muted while it plays: Track's
	// pad of row 1, Shift + its button of Track's row, Mute held + it; apart
	// from COMBINE (1 SON is the choice of one sound, a mute is a gesture).
	// Saved with the patch ("mute"), not in the scenes nor the Undo.
	bool mute[kLayers] = {};
	// The side-chain bus (core/Sidechain.hpp), 0..1, set by the module at
	// every sample: each layer's Duck (FX) takes that much off.
	float sidechain = 0.f;
	// (2026-11-05) What the layers send to Core's shared reverb (A) and echo (B),
	// in volts as left / right; the module hands it to Core (shareSends).
	float sendAL = 0.f, sendAR = 0.f, sendBL = 0.f, sendBR = 0.f;
	float sendCL = 0.f, sendCR = 0.f, sendDL = 0.f, sendDR = 0.f;  // (v1 coherence) buses C, D
	// The MORPH CV of the module, 0..1, added to the strip.
	float morphCv = 0.f;
	// The bend of a note received with its expression (a CHANT, a ROSEE next
	// door), in semitones, kept as it came (not rounded): the benders of the
	// engines that play take it.
	float linkBend = 0.f;
	// The notes a link (a Chords, a CHANT next door) holds: not published as
	// CANOPEE's harmony (CHANT would follow its own melody).
	uint8_t linkHeld[128] = {};

	// The library position the browser stands on, -1 = none.
	int loaded = -1;
	// What the sound was loaded from (the browser's mark).
	int ownSounds = 0;

	// Each engine as its instrument opens: what a snapshot starts from.
	float opening[E_COUNT][kMaxParams];
	// The CZ-101's memories as it opens (a patch writes them only when changed).
	uint8_t czOpening[32][128] = {};

	Canopee() {
		core::drive::compTable();  // (29/12) made here, not at the first DRIVE on the audio thread
		for (int e = 0; e < E_COUNT; e++)
			hostOf(kUpper, e).copyTo(opening[e]);
		{
			HostExtras x;
			hostOf(kUpper, E_CZ101).extrasTo(x);
			std::memcpy(czOpening, x.czBytes, sizeof(czOpening));
		}

		for (int l = 0; l < kLayers; l++)  // (lot 1412, analyse liens) ONDE reads the machine's common sources
			static_cast<OndeHost&>(hostOf(l, E_ONDE)).mod = &mod;
		for (int l = 0; l < kLayers; l++)  // (lot 21)
			for (int e = 0; e < E_COUNT; e++)
				hostOf(l, e).lyrics(&mine);
		sound = initSound();
		upSink.c = loSink.c = melSink.c = this;
		upSink.mask = 1;
		melSink.mask = 1;  // (lot1512 liste)
		loSink.mask = 2;
		loSink.locks = false;
		layer[kLower].fade = 0.f;
		setSampleRate(48000.f);
	}
	/// The sound CANOPÉE opens on: the Juno-106 as it opens on UPPER, LOWER off
	/// (the Prophet-5 waiting there).
	Sound initSound() const {
		Sound s;
		s.a[kUpper].engine = E_JUNO;
		std::memcpy(s.a[kUpper].v, opening[E_JUNO], sizeof(s.a[kUpper].v));
		s.a[kLower].engine = E_PROPHET5;
		std::memcpy(s.a[kLower].v, opening[E_PROPHET5], sizeof(s.a[kLower].v));
		s.layer[kLower].on = false;
		return s;
	}
	/// (2026-11-05, the charter § live 9) A new CANOPEE, Initialize: no sound at
	/// all. The engines wait as initSound() has them (SON 1 the Juno-106), both
	/// sounds off: it plays nothing, and the display says how to fill it
	/// (Browse = a sound, Device > SOURCE = an engine, both turn SON 1 on).
	Sound emptySound() const {
		Sound s = initSound();
		s.layer[kUpper].on = false;
		std::snprintf(s.name, sizeof(s.name), "%s", "EMPTY");
		return s;
	}
	/// No sound plays (a new CANOPEE, both sounds off).
	bool empty() const { return !sound.layer[kUpper].on && !sound.layer[kLower].on; }
	/// A note comes to an empty CANOPEE (a key, a step, another machine): SOUND 1 plays it, on the engine the
	/// panel shows. It stayed silent until COMBINE had been turned away and back.
	void firstNote() {
		if (!empty())
			return;
		stopGlides();
		sound.layer[kUpper].on = true;
		named();
	}
	/// No longer EMPTY: the name of the engine that plays.
	void named() {
		if (std::strcmp(sound.name, "EMPTY") == 0)
			std::snprintf(sound.name, sizeof(sound.name), "%s", sonInfo(0).tag);
	}

	// --- hosts -----------------------------------------------------------------------
	Host& hostOf(int l, int e) { return *layer[l].host[e]; }
	const Host& hostOf(int l, int e) const { return *layer[l].host[e]; }
	Host& hostA(int l) { return hostOf(l, sound.a[l].engine); }
	const Host& hostA(int l) const { return hostOf(l, sound.a[l].engine); }
	bool sameEngineB(int l) const { return sound.b[l].engine >= 0 && sound.b[l].engine == sound.a[l].engine; }
	bool otherEngineB(int l) const { return sound.b[l].engine >= 0 && sound.b[l].engine != sound.a[l].engine; }
	/// The B host, when it is another engine than A's.
	Host* hostB(int l) { return otherEngineB(l) ? layer[l].host[sound.b[l].engine].get() : nullptr; }
	bool hasB(int l) const { return sound.b[l].engine >= 0; }
	/// The snapshot the pages of a layer edit.
	int editSnap(int l) const { return editB && hasB(l) ? 1 : 0; }
	/// The solo in effect, -1 = none: that of a layer off (1 SOUND, MORPH) silences nothing.
	int soloOn() const { return solo >= 0 && sound.layer[solo].on ? solo : -1; }
	/// A layer sounds (on, and not silenced by the other one's solo).
	bool heard(int l) const { return sound.layer[l].on && !mute[l] && (soloOn() < 0 || solo == l); }
	/// Engine `e` plays in layer `l` (its A host, or its B host).
	bool plays(int l, int e) const { return sound.a[l].engine == e || (otherEngineB(l) && sound.b[l].engine == e); }
	Snapshot& snap(int l, int which) { return which ? sound.b[l] : sound.a[l]; }
	const Snapshot& snap(int l, int which) const { return which ? sound.b[l] : sound.a[l]; }
	/// The host the pages of the focused layer show.
	Host& edited() { return hostOf(focus, snap(focus, editSnap(focus)).engine); }
	const Host& edited() const { return hostOf(focus, snap(focus, editSnap(focus)).engine); }
	int editedEngine(int l) const { return snap(l, editSnap(l)).engine; }
	// (2026-12-25, instruments) What a sound is, as it is shown: the engine and its MODEL (Instruments.inl).
	// Read in the snapshot, the truth: a lock or a link that moves MODEL does not rename the sound.
	int instrumentIn(int l, int which) const {
		const Snapshot& s = snap(l, which);
		const int e = s.engine < 0 || s.engine >= E_COUNT ? 0 : s.engine, p = hostOf(l, e).modelParam();
		return kInstruments.find(e, p < 0 ? -1 : static_cast<int>(s.v[p] + 0.5f));
	}
	int editedInstrument(int l) const { return instrumentIn(l, editSnap(l)); }
	const InstrumentInfo& editedInfo(int l) const { return instrumentAt(editedInstrument(l)); }
	/// Of layer `l`, for engine `e`: what plays when it is that engine's, else what its host was left on.
	const InstrumentInfo& infoOn(int l, int e) const {
		for (int which = 0; which < 2; which++)
			if (snap(l, which).engine == e)
				return instrumentAt(instrumentIn(l, which));
		const Host& h = hostOf(l, e);
		const int p = h.modelParam();
		return instrumentAt(kInstruments.find(e, p < 0 ? -1 : static_cast<int>(h.get(p) + 0.5f)));
	}
	/// The name of a target of the links as this machine plays now: a setting the instruments of a host
	/// share says the one that plays ("NOVA Cutoff"). False: the table's name is the right one.
	bool targetName(const core::ModTarget& m, char* out, size_t size) const {
		const LockTarget t = lockTarget(m.ref);
		if (t.kind != LK_NATIVE || t.layer < 0 || t.layer >= kLayers || t.engine < 0 || t.engine >= E_COUNT)
			return false;
		const Host& h = hostOf(t.layer, t.engine);
		const char* own = std::strchr(m.name, ' ');
		if (h.modelParam() < 0 || h.paramModel(t.index) >= 0 || !own)
			return false;
		std::snprintf(out, size, "%s%s", infoOn(t.layer, t.engine).tag, own);
		return true;
	}
	/// Of a factory sound.
	const InstrumentInfo& infoOfSound(int e, int index) const { return instrumentAt(kInstruments.find(e, hostOf(0, e).presetModel(index))); }
	/// The first factory sound made for instrument `i`, -1 = none.
	int firstSoundOf(int i) const {
		const int e = instrumentAt(i).engine;
		const Host& h = hostOf(0, e);
		for (int k = 0; h.modelParam() >= 0 && k < h.presets(); k++)
			if (kInstruments.find(e, h.presetModel(k)) == i)
				return k;
		return -1;
	}

	void setSampleRate(float sr) {
		sampleRate = sr;
		guard.set(sr);
		guard.reset();
		envAttack = 1.f - std::exp(-1.f / (0.002f * sr));
		envRelease = 1.f - std::exp(-1.f / (0.08f * sr));
		for (Layer& L : layer) {
			for (auto& h : L.host)
				h->setSampleRate(sr);
			L.fx.setSampleRate(sr);
			L.match.setRate(sr);  // (r2)
			L.recent.setRate(sr);  // (lot2012 niveaux2)
			L.look.setRate(sr);    // (corrfiltres, S5)
			L.clipMatch.setRate(sr);  // (v10)
			for (levelmatch::KWeight& k : L.filtK)  // (corrfiltres)
				k.setRate(sr);
			for (levelmatch::KWeight& k : L.clipK)  // (v10)
				k.setRate(sr);
			L.clipFade = 1.0 - 1.0 / (sr > 1000.f ? sr : 48000.f);
			L.ins.setSampleRate(sr);
			L.lfilt.setSampleRate(sr);  // (lot2012 filtres2)
			L.duck.setSampleRate(sr);
			L.duckKey.setSampleRate(sr);
		}
	}

	// --- params and snapshots ---------------------------------------------------------
	/// The host's params into the snapshots they belong to (see the top).
	void sync(int l) {
		Layer& L = layer[l];
		Host& a = hostA(l);
		float* seenA = L.seen[a.engine];
		bool same = sameEngineB(l);
		int target = same ? editSnap(l) : 0;
		bool morphMoved = false;
		for (int p = 0; p < a.count; p++) {
			float v = a.get(p);
			if (v == seenA[p])
				continue;
			float moved = v - seenA[p];
			seenA[p] = v;
			if (a.sound(p)) {
				if (same) {
					// A and B on one engine: the host holds the morph between
					// them, not the edited sound. The turn goes to the edited
					// snapshot only (its value + the move), so that A is not
					// pulled towards B (nor B towards A) when the morph is not
					// at an end.
					float& x = snap(l, target).v[p];
					x += moved;
					x = x < a.lo[p] ? a.lo[p] : (x > a.hi[p] ? a.hi[p] : x);
					if (a.stepped(p))
						x = std::round(x);
					glideHand(l, target == 1, p, x);
					morphMoved = true;
				}
				else {
					snap(l, target).v[p] = v;
					glideHand(l, target == 1, p, v);
				}
			}
		}
		if (Host* b = hostB(l)) {
			float* seenB = L.seen[b->engine];
			for (int p = 0; p < b->count; p++) {
				float v = b->get(p);
				if (v != seenB[p]) {
					seenB[p] = v;
					if (b->sound(p)) {
						sound.b[l].v[p] = v;
						glideHand(l, true, p, v);
					}
				}
			}
		}
		if (morphMoved)
			L.morphShown = -1.f;  // the interpolation is set again from the snapshots
	}
	/// (corr3) A param turned while a scene glides in: the hand has it, to the end of the glide too.
	void glideHand(int l, bool inB, int p, float v) {
		Glide& g = glide[l];
		if (!g.on || !g.params)
			return;
		(inB ? g.fromB : g.fromA).v[p] = v;
		(inB ? g.toB : g.toA).v[p] = v;
	}
	/// The same for setting `k` of the layer (fxGet), written in sound.layer[l] already.
	void glideHandFx(int l, int k) {
		Glide& g = glide[l];
		if (!g.on || !g.params)
			return;
		const float v = fxGet(sound.layer[l], k);
		fxSet(g.fromS, k, v);
		fxSet(g.toS, k, v);
	}
	/// (29/12) And setting `i` of core/SoundShape.hpp (-1: the type of FOLD).
	void glideHandShape(int l, int i) {
		Glide& g = glide[l];
		if (!g.on || !g.params)
			return;
		if (i < 0)
			g.fromS.foldType = g.toS.foldType = sound.layer[l].foldType;
		else
			g.fromS.shape.v[i] = g.toS.shape.v[i] = sound.layer[l].shape.v[i];
	}
	/// (29/12) A hand on a setting of the layer's filter while its MODEL is OFF: the plain low-pass takes it,
	/// so that the setting is heard. True: it did (the same entry of Undo).
	bool filterWake(int l) {
		LayerSettings& s = sound.layer[l];
		if (core::ownFilterModel(s.lfModel) != 0)
			return false;
		s.lfModel = static_cast<float>(core::OF_CLEAN24);
		glideHandFx(l, kFxLfModel);
		return true;
	}
	/// (29/12) A hand on setting `i` of core/SoundShape.hpp (-1: the type of FOLD), away from its rest: what it
	/// needs to be heard comes with it. A stage of the filter's envelope gives it a reach and a filter, a
	/// type chosen with DRIVE or FOLD at 0 turns that one up.
	void shapeWake(int l, int i) {
		LayerSettings& s = sound.layer[l];
		auto dose = [&](int at, float v) {
			if (s.shape.v[at] != 0.f)
				return;
			s.shape.v[at] = v;
			glideHandShape(l, at);
		};
		if (i >= core::shape::SH_FAMT && i <= core::shape::SH_FREL) {
			if (i != core::shape::SH_FAMT)
				dose(core::shape::SH_FAMT, 0.4f);
			filterWake(l);
		}
		else if (i == core::shape::SH_DTYPE)
			dose(core::shape::SH_DRIVE, 0.35f);
		else if (i < 0 && s.fold <= 0.f && s.foldEnv == 0.f && s.shape.v[core::shape::SH_FVEL] <= 0.f) {
			s.fold = 0.35f;
			glideHandFx(l, kFxFold);
		}
	}
	/// And setting `k` of the sends and Duck (sdGet).
	void glideHandSd(int l, int k) {
		Glide& g = glide[l];
		if (!g.on || !g.params)
			return;
		const float v = sdGet(sound.layer[l].fx, k);
		sdSet(g.fromS.fx, k, v);
		sdSet(g.toS.fx, k, v);
	}
	/// What param `p` of engine `e` is in layer `l` without the locks: its
	/// snapshot (the morph between A and B on one engine).
	float baseOf(int l, int e, int p) const {
		if (e == sound.a[l].engine)
			return baseValue(l, p);
		return sound.b[l].v[p];
	}
	void syncAll() {
		for (int l = 0; l < kLayers; l++)
			sync(l);
	}
	/// The snapshots into the hosts (after a sound was loaded or Undo).
	void applyLayer(int l) {
		Layer& L = layer[l];
		Host& a = hostA(l);
		a.copyFrom(sound.a[l].v);
		a.copyTo(L.seen[a.engine]);
		if (Host* b = hostB(l)) {
			b->copyFrom(sound.b[l].v);
			b->copyTo(L.seen[b->engine]);
		}
		L.morphShown = -1.f;
		applyMorph(l);
		lockDirty = true;
	}
	/// The same engine on A and B: the host at the morph position.
	void applyMorph(int l) {
		Layer& L = layer[l];
		if (!sameEngineB(l) || L.morphShown == morph)
			return;
		Host& h = hostA(l);
		const float* A = sound.a[l].v;
		const float* B = sound.b[l].v;
		float m = morph;
		float* seen = L.seen[h.engine];
		for (int p = 0; p < h.count; p++) {
			if (!h.sound(p))
				continue;
			float v = h.stepped(p) ? (m < 0.5f ? A[p] : B[p]) : A[p] + (B[p] - A[p]) * m;
			if (m <= 0.f)
				v = A[p];
			else if (m >= 1.f)
				v = B[p];
			h.set(p, v);
			seen[p] = h.get(p);
		}
		L.morphShown = m;
		lockDirty = true;
	}

	// --- engines, layers ------------------------------------------------------------
	/// Every note a layer's hosts hold, let go.
	/// What the HOLD of its engines keeps, after their notes were let go: it would come back with the next note.
	void dropHeld(int l) {
		hostA(l).dropHeld();
		if (Host* b = hostB(l))
			b->dropHeld();
	}
	void silenceLayer(int l) {
		Layer& L = layer[l];
		hostA(l).releaseNotes();
		if (Host* b = hostB(l))
			b->releaseNotes();
		std::memset(L.sent, -1, sizeof(L.sent));
		L.pressDirty = true;
		monoForget(l);  // (lot1512 ondebasse)
	}
	/// The notes the layer holds now, sent again (to a new engine).
	void resend(int l, Host& h) {
		Layer& L = layer[l];
		for (int n = 0; n < 128; n++)
			if (L.sent[n] >= 0)
				h.noteOn(L.sent[n], L.sentVel[n] ? L.sentVel[n] : 100);
	}
	// --- (final) the level ---------------------------------------------------------------
	/// The guard of the main output (orage::Limiter): untouched below it.
	static constexpr float kGuardCeiling = 9.f;
	orage::Limiter guard;
	bool guardOff = false;  // the measures of the tools and tests only (the raw sum)
	/// Two sounds heard together (ENSEMBLE, SPLIT and VELSPLIT across a chord)
	/// each at -3 dB: a sound added keeps the level of one, as two uncorrelated
	/// sounds sum (+3 dB over one before: +6 dB for one sound twice). Off for a
	/// patch of before (its level as it was); the module turns it on for a new
	/// CANOPEE (the patch "ensembleComp", absent = off).
	static constexpr float kEnsembleComp = 0.70710678f;
	bool ensembleComp = false;
	/// (corr2 melodie, M12) The Duck's release a sound left at its default (1 ms: the duck
	/// followed the kick's own envelope, a pump that snaps back): 150 ms on a new CANOPEE,
	/// POLLEN, SOURCE ("duckRelDef" in the patch); absent = 1 ms, the duck of before.
	static constexpr float kDuckRelNew = 150.f;
	float duckRelDefault = 1.f;
	float duckRelOf(float ms) const { return ms == 1.f ? duckRelDefault : ms; }
	/// (corr2 melodie, M11) Master: the gain of the machine's output (both sounds, their
	/// jacks and sends), 0..1.5, on a new module ("masterOut" in the patch). Off (a patch of
	/// before): MACHINE encoder 1 is the Level of the sound edited, as before.
	bool masterOut = false;
	float master = 1.f, masterNow = 1.f;
	static constexpr float kMasterMax = 1.5f;

	// --- (crash test, 17/11) the gains of the structure ------------------------------------
	static constexpr float kMachineTrim = 0.5623413f;  // -5 dB (rapport sortie: CANOPEE -5)
	static constexpr float kDcHz = 5.f;
	// ENERGY's level: the loudness with ENERGY at rest (refMs) and now (curMs).
	static constexpr float kNrgRiseDb = 3.f, kNrgBoostMaxDb = 3.f;
	float nrgRefMs = 0.f, nrgCurMs = 0.f, nrgRefT = 0.f, nrgGain = 1.f;
	bool nrgOff = false;  // the tools only: the raw level along ENERGY
	// The tests of the hosting only (the samples of each instrument, exactly):
	// none of the gains of the structure (machine, DC, chord, resonance, ENERGY).
	bool structOff = false;
	/// How far ENERGY is from rest, 0..1: the morph of two sounds and the strip of one going up.
	float energyAway() const {
		float m = morph;
		float e = energyPlayed();
		float a = m + (e > 0.f ? e : 0.f);
		return a > 1.f ? 1.f : a;
	}
	/// (FIX2) A new sound: ENERGY's reference is its own again. It was kept from the
	/// sound before, so after a loud sound the next one was lifted up to +3 dB
	/// with ENERGY up (Moss Bells after a louder Spore Pluck: 9 V at the guard).
	void nrgRestart() {
		nrgRefMs = 0.f;
		nrgRefT = 0.f;
		nrgGain = 1.f;
	}
	void outStage(float& left, float& right) {
		if (structOff || nrgOff)
			return;
		const float dt = 1.f / sampleRate;
		const float un = nrgGain > 1e-3f && masterNow > 1e-3f ? 1.f / (kMachineTrim * nrgGain * masterNow) : 0.f;  // the mix before these gains (corr2 melodie, M11: and the Master)
		float ms = 0.5f * (left * left + right * right) * un * un;
		if (!std::isfinite(ms))
			ms = 0.f;
		nrgCurMs += (ms - nrgCurMs) * (dt / (ms > nrgCurMs ? 0.3f : 1.f));
		const float away = energyAway();
		float want = nrgGain;
		if (away < 0.03f) {
			if (ms > 1e-8f) {
				nrgRefMs += (ms - nrgRefMs) * (dt / (nrgRefT + dt < 3.f ? nrgRefT + dt : 3.f));
				nrgRefT += dt;
			}
			want = 1.f;
		}
		else if (nrgRefT > 1.f && nrgRefMs > 1e-8f && nrgCurMs > 0.1f * nrgRefMs) {
			// Between the sound at rest and kNrgRiseDb over it at the top.
			float hi = nrgRefMs * std::pow(10.f, 0.1f * kNrgRiseDb * away);
			float lo = nrgRefMs;
			float g2 = 1.f;
			if (nrgCurMs > hi)
				g2 = hi / nrgCurMs;
			else if (nrgCurMs < lo)
				g2 = lo / nrgCurMs;
			const float gmax = std::pow(10.f, 0.1f * kNrgBoostMaxDb);
			g2 = g2 > gmax ? gmax : g2;
			want = std::sqrt(g2);  // the followers hear the sound before this gain
		}
		nrgGain += (want - nrgGain) * (dt / (want < nrgGain ? 0.1f : 0.6f));
		if (std::fabs(nrgGain - 1.f) < 1e-5f && want == 1.f)
			nrgGain = 1.f;
	}
	/// (29/12) The envelope of the layer's filter, its drive and the place of its fold (LayerShape.hpp), every
	/// `n` samples: the settings as they play (the locks of the step, the jacks), the keys held.
	void shapeStep(int l, int n) {
		Layer& L = layer[l];
		L.shape.play = sound.layer[l].shape;
		constexpr uint32_t kBits = (1u << kFxShAmt) | (1u << kFxShDec) | (1u << kFxDrive);
		if ((fxLockMask[l] | modFxMask[l]) & kBits)
			for (int k = kFxShAmt; k <= kFxDrive; k++)
				L.shape.play.v[shapeOfFx(k)] = fxPlayed(l, k);
		bool held = false;
		if (L.shape.play.filterMoves())
			for (int i = 0; i < 128 && !held; i++)
				held = L.sent[i] >= 0;
		L.shape.step(held, sampleRate, n);
	}
	/// The structure's gain of each layer, every `n` samples: the notes it holds, its resonance.
	static constexpr float kResoCutDb = 14.f;  // at the top of the common Reso (from half way, squared)
	void structStep(int n) {
		const float k = 1.f - std::exp(-static_cast<float>(n) / (0.03f * sampleRate));
		for (int l = 0; l < kLayers; l++) {
			Layer& L = layer[l];
			int held = 0;
			for (int i = 0; i < 128; i++)
				held += L.sent[i] >= 0 ? 1 : 0;
			float want = held > 4 && !structOff ? std::pow(4.f / static_cast<float>(held), 0.25f) : 1.f;
			float reso = 1.f;
			const Host& h = hostA(l);
			const Slot& rs = kCommon[h.engine].slot[C_RESO];
			if (rs.count > 0 && !structOff && !h.stepped(rs.t[0].param)) {
				float r = h.norm(rs.t[0].param);
				if (rs.t[0].invert)
					r = 1.f - r;
				if (r > 0.5f) {
					float x = (r - 0.5f) / 0.5f;
					reso = std::pow(10.f, -kResoCutDb * x * x / 20.f);
					want *= reso;
				}
			}
			L.resoGain += (reso - L.resoGain) * k;
			L.structGain += (want - L.structGain) * k;
			if (std::fabs(L.structGain - want) < 1e-5f)
				L.structGain = want;
		}
	}

	// --- (final) ALL OFF (Shift + Delete): everything cut ------------------------------------
	// Every note let go (the hand, the latch, the arpeggio, the sequence: as
	// allNotesOff; the sequence stopped), the whole output faded out in 20 ms, then the layers'
	// echoes and reverbs emptied once (a gesture asked for, not a send moved:
	// the one place the lines are cleared on the audio thread). The engines
	// ring off unheard; the output comes back with the next note (5 ms), or by
	// itself once they are silent (Canopy, Deep Drone hold for seconds).
	// (crash test, 17/11) The inserts emptied with the layers' effects: a RE-201
	// or a MEMORY at the top of its feedback went on unheard under ALL OFF and
	// came back with the next note. (fusion) Core's common flush,
	// core::Insert::flush() (fix-core): out, emptied, back in, no click.
	/// (v6) The match of a hard GEN's sound ended (it measures before the insert):
	/// what the CLIP took away and what the ceiling of the crests held back, made
	/// up by the CLIP's LEVEL (+1 dB of the sound for each 0.5 dB of LEVEL,
	/// measured: 0.6 -> 0.8 = +5 dB).
	static constexpr float kClipLiftMax = 1.f, kClipLiftMin = 0.4f;
	static double clipKE(float a, float b) { return static_cast<double>(a) * a + static_cast<double>(b) * b; }
	/// (v10, pass 2) The CLIP's LEVEL by `db`: 24 dB over its travel (insert/house/Clip.hpp).
	void clipLevelMove(int l, float db) {
		core::InsertState& ins = sound.layer[l].ins;
		if (ins.fx != core::IFX_CLIP && ins.fx2 != core::IFX_CLIP)
			return;  // the hand took it off meanwhile
		float& q = ins.p[core::IFX_CLIP][3];
		// (corr2 melodie, M4) The rider of the distortions (core/Insert.hpp ride(), corr console
		// A4) holds the CLIP's crests under 7.5 V: what its LEVEL gave over that, it took back,
		// and the match never got there (TEKNO, HARDTEK, HRDTECHN 3-4 LU under the others). The
		// LEVEL is brought down by what the rider took (its mean gain while measured), the post
		// trim (after the insert) makes up that and what the match still asks.
		Layer& L = layer[l];
		float rideDb = 0.f;
		if (L.rideN > 0) {
			const double g = L.rideSum / static_cast<double>(L.rideN);
			rideDb = g > 1e-3 ? static_cast<float>(-20.0 * std::log10(g)) : 60.f;
		}
		L.rideSum = 0.0;
		L.rideN = 0;
		float& post = sound.layer[l].postTrim;
		if (rideDb > kRideHeardDb || (post > 1.f && db > 0.f)) {
			const float down = rideDb > kRideHeardDb ? rideDb : 0.f;
			const float was = q;
			const float to = q - down / 24.f;
			q = to < kClipLiftMin ? kClipLiftMin : to;
			const float postDb = 20.f * std::log10(post) + (was - q) * 24.f + db;
			const float g = std::pow(10.f, postDb / 20.f);
			post = g < 1.f ? 1.f : (g > kPostTrimMax ? kPostTrimMax : g);
			clipLevelWas[l] = q;
			return;
		}
		const float to = q + db / 24.f;
		q = to > kClipLiftMax ? kClipLiftMax : (to < kClipLiftMin ? kClipLiftMin : to);
		clipLevelWas[l] = q;
	}
	/// (lot2012 niveaux3) The crest a sound's own (its trim in, before the level and the
	/// machine's -5 dB: 7.9 V at the output, under the guard) is held at by the layer's limiter
	/// (crestG): the match of a GEN may then lift a sound of sharp crests past it
	/// (PushCanopee kCrestRoom), where it used to stop 4 to 8 LU short and draw another sound.
	static constexpr float kLayerCrest = 14.f;
	bool clipOn(int l) const {
		const core::InsertState& is = sound.layer[l].ins;
		return is.fx == core::IFX_CLIP || is.fx2 == core::IFX_CLIP;
	}
	static constexpr float kRideHeardDb = 0.3f;  // (corr2 melodie, M4) under it the rider is not counted
	static constexpr float kPostTrimMax = 5.0118723f;  // +14 dB (TEKNO #4, a Prophet-5: +9 left it 5 LU short)
	float clipLevelWas[kLayers] = {-1.f, -1.f};  // what it was put at: the hand's turn stops the check
	void clipLiftLand(int l) {
		Layer& L = layer[l];
		L.clipLift = false;
		const double ein = L.clipEin, eout = L.clipEout;
		L.clipEin = L.clipEout = 0.0;
		float m = L.match.measured();
		if (m <= -100.f || !(L.match.want > 0.f) || !(ein > 1e-9) || !(eout > 1e-12))
			return;
		float shortBy = L.match.target - (m + 20.f * std::log10(L.match.want));
		shortBy = (shortBy > 0.f ? shortBy : 0.f) + static_cast<float>(10.0 * std::log10(ein / eout));
		clipLevelMove(l, std::fabs(shortBy) > 0.5f ? shortBy : 0.f);
		L.clipMatch.start(L.match.target, 1.f);  // (v10, pass 2) and checked on what comes out
	}
	/// (lot1512 niveaux, M9) What clipLiftLand would make up now (the same reckoning), heard at once
	/// after the insert.
	void clipEarlyStep(int l) {
		Layer& L = layer[l];
		L.earlyBlocks = L.match.blocks;
		const double ein = L.clipEin, eout = L.clipEout;
		const float m = L.match.measured();
		if (m <= -100.f || !(L.match.want > 0.f) || !(ein > 1e-9) || !(eout > 1e-12))
			return;
		float shortBy = L.match.target - (m + 20.f * std::log10(L.match.want));
		shortBy = (shortBy > 0.f ? shortBy : 0.f) + static_cast<float>(10.0 * std::log10(ein / eout));
		shortBy = shortBy < 0.f ? 0.f : (shortBy > 20.f ? 20.f : shortBy);
		L.earlyTrim = std::pow(10.f, shortBy / 20.f);
	}
	/// The landing as before; the CLIP's LEVEL moves at once: the early gain gives back what it
	/// added the same instant, then glides to 1 as the post trim glides in.
	void clipEarlyLand(int l) {
		Layer& L = layer[l];
		const core::InsertState& is = sound.layer[l].ins;
		const bool has = is.fx == core::IFX_CLIP || is.fx2 == core::IFX_CLIP;
		const float q0 = has ? is.p[core::IFX_CLIP][3] : 0.f;
		clipLiftLand(l);
		const float q1 = has ? sound.layer[l].ins.p[core::IFX_CLIP][3] : 0.f;
		const float qq0 = q0 < 0.f ? 0.f : (q0 > 1.f ? 1.f : q0), qq1 = q1 < 0.f ? 0.f : (q1 > 1.f ? 1.f : q1);
		L.earlyNow /= std::pow(10.f, 24.f * (qq1 - qq0) / 20.f);
		L.earlyTrim = 1.f;
		L.clipEarly = false;
	}
	bool hushing = false;
	float hushGain = 1.f;
	int hushQuiet = 0;
	bool hushCleared = false;
	void hush(bool playsOn = false) {  // (lot36) playsOn: the sequence goes on
		allNotesOff();
		for (int l = 0; l < kLayers; l++) {
			silenceLayer(l);  // what an engine holds that no key counts any more
			dropHeld(l);
		}
		if (!playsOn)
			seq.playing = false;  // the sequence stops too (Play / SEQ start it again)
		hushing = true;
		hushQuiet = 0;
		hushCleared = false;
	}
	void hushStep(float& left, float& right) {
		float raw = std::fabs(left) + std::fabs(right);
		float want = hushing ? 0.f : 1.f;
		float k = 1.f - std::exp(-1.f / ((hushing ? 0.02f : 0.005f) * 0.2f * sampleRate));
		hushGain += (want - hushGain) * k;
		if (std::fabs(hushGain - want) < 1e-5f)
			hushGain = want;
		if (hushing && hushGain == 0.f) {
			if (!hushCleared) {
				hushCleared = true;
				for (Layer& L : layer) {
					L.fx.clear();
					L.ins.flush();  // (crash test, fusion) the inserts' echoes and filters too
				}
			}
			hushQuiet = raw < 1e-4f ? hushQuiet + 1 : 0;
			if (hushQuiet > static_cast<int>(0.1f * sampleRate)) {
				hushing = false;
				hushGain = 1.f;  // silent: nothing to fade in
			}
		}
		left *= hushGain;
		right *= hushGain;
		sendAL *= hushGain;
		sendAR *= hushGain;
		sendBL *= hushGain;
		sendBR *= hushGain;
		sendCL *= hushGain;
		sendCR *= hushGain;
		sendDL *= hushGain;
		sendDR *= hushGain;
	}

	// --- (final) an engine left fades out, then rings off unheard ------------------------
	static constexpr float kEngineFadeSeconds = 0.05f;  // the rack crossfader's 50 ms
	static constexpr float kDrainSeconds = 8.f;         // a drone that never stops is left there
	/// Engine `e` of layer `l` was left: it runs unheard until it is silent.
	void startDrain(int l, int e) {
		Layer& L = layer[l];
		if (e < 0 || e >= E_COUNT || plays(l, e))
			return;
		int slot = 0;
		for (int k = 0; k < Layer::kDrains; k++) {
			if (L.drain[k] == e) {
				slot = k;
				break;
			}
			if (L.drain[k] < 0)
				slot = k;
		}
		L.drain[slot] = e;
		L.drainLeft[slot] = static_cast<int>(kDrainSeconds * sampleRate);
		L.drainQuiet[slot] = 0;
	}
	/// One sample of the engines a layer drains (their sound is not heard).
	void drainStep(int l, const Context& c) {
		Layer& L = layer[l];
		for (int k = 0; k < Layer::kDrains; k++) {
			int e = L.drain[k];
			if (e < 0)
				continue;
			if (plays(l, e) || (glide[l].on && glide[l].outgoing == e)) {
				L.drain[k] = -1;  // it plays again: it is processed as such
				continue;
			}
			Pressure none;
			float dl = 0.f, dr = 0.f;
			hostOf(l, e).process(c, none, dl, dr);
			bool quiet = std::fabs(dl) < 1e-4f && std::fabs(dr) < 1e-4f;
			L.drainQuiet[k] = quiet ? L.drainQuiet[k] + 1 : 0;
			if (--L.drainLeft[k] <= 0 || L.drainQuiet[k] > static_cast<int>(0.1f * sampleRate))
				L.drain[k] = -1;
		}
	}
	/// How loud engine `e` sounds in layer `l` now, as a gain on its output
	/// (the layer's level and fade, its side of a MORPH between two engines).
	float engineGain(int l, int e) const {
		if (e < 0 || !heard(l) || layer[l].fade <= 0.f)
			return 0.f;
		// Silent (nothing held, no tail): nothing to fade, the change is exact.
		if (std::fabs(layer[l].outL) + std::fabs(layer[l].outR) < 1e-6f && hostOf(l, e).gated() == 0)
			return 0.f;
		float w = 1.f;
		if (otherEngineB(l)) {
			float m = morph <= 0.f ? 0.f : (morph >= 1.f ? 1.f : morph);
			if (e == sound.a[l].engine)
				w = m >= 1.f ? 0.f : std::cos(m * 1.5707963f);
			else if (e == sound.b[l].engine)
				w = m <= 0.f ? 0.f : std::sin(m * 1.5707963f);
		}
		// (corr3) with the sound's own level (DRAW's trims, the chord's): it leaves from where it was heard
		return layer[l].fade * sound.layer[l].level * w * layer[l].trimNow * layer[l].postNow * layer[l].structGain;
	}
	/// Layer `l` left engine `old`, which sounded at `gain`: the old one fades
	/// out over 50 ms (its notes let go already, they ring off as they fade),
	/// the engines that play now fade in: the glide of a scene of another
	/// engine (Glide::outgoing), as the rack crossfader does it. Then the old
	/// one drains. Nothing to fade (silent, or still playing): nothing done.
	void engineFade(int l, int old, float gain) {
		if (old < 0 || plays(l, old))
			return;
		if (gain <= 0.f || sampleRate <= 0.f) {
			startDrain(l, old);
			return;
		}
		Glide& g = glide[l];
		if (g.on && g.outgoing >= 0 && g.outgoing != old)
			startDrain(l, g.outgoing);
		g.on = true;
		g.params = false;
		g.t = 0.f;
		g.rate = 1.f / (kEngineFadeSeconds * sampleRate);
		g.outgoing = old;
		g.outGain = gain;
		g.fromS = sound.layer[l];
		g.fromS.level = gain;  // glideStep: outGain = fromS.level * (1 - t)
		g.toS = sound.layer[l];
		g.toA = sound.a[l];
		g.toB = sound.b[l];
		balanceFrom = balanceTo = sound.balance;
		layer[l].fade = 0.f;
		for (int k = 0; k < Layer::kDrains; k++)
			if (layer[l].drain[k] == old)
				layer[l].drain[k] = -1;
	}

	/// Snapshot `which` of a layer on engine `e`: the engine as its host is now
	/// (as its instrument opens, or as it was left). Held notes go on there.
	/// (final) The engine left fades out over 50 ms instead of a cut.
	void setEngine(int l, int which, int e, bool keepUndo = true) {
		if (e < 0 || e >= E_COUNT)
			return;
		syncAll();
		Snapshot& s = snap(l, which);
		if (s.engine == e)
			return;
		oldCommon[l] = false;  // (lot 7) a sound chosen now
		if (keepUndo) {
			char what[40];
			std::snprintf(what, sizeof(what), "%s %c engine", kLayerNames[l], which ? 'B' : 'A');
			keep(what);
		}
		stopGlides();  // a scene gliding in would put its engines back at its end (2026-11-04 fix)
		const int left = s.engine;
		const float leftGain = engineGain(l, left);
		Layer& L = layer[l];
		// The hosts that play now let their notes go; the new one takes them.
		int8_t sentWas[128];
		std::memcpy(sentWas, L.sent, sizeof(sentWas));
		hostA(l).releaseNotes();
		if (Host* b = hostB(l))
			b->releaseNotes();
		if (left >= 0)
			hostOf(l, left).dropHeld();
		s.engine = e;
		sound.layer[l].trim = 1.f;  // (r2) another engine: no trim (DRAW measures its own)
		L.match.stop();
		L.look.stop();
		Host& h = hostOf(l, e);
		if (which == 1 && e == sound.a[l].engine)
			for (int p = 0; p < kMaxParams; p++)
				s.v[p] = sound.a[l].v[p];  // B on A's engine starts where A is
		else
			h.copyTo(s.v);
		applyLayer(l);
		std::memcpy(L.sent, sentWas, sizeof(sentWas));
		resend(l, hostA(l));
		if (Host* b = hostB(l))
			resend(l, *b);
		L.pressDirty = true;
		engineFade(l, left, leftGain);
	}
	/// (2026-12-25, instruments) Instrument `i` of the list into snapshot `which`, as setEngine: the engine,
	/// and when its host was on another MODEL, the first factory sound of that instrument (`sound`, -1 =
	/// the host as it was left). One entry of Undo. The caller edits (l, which).
	bool setInstrument(int l, int which, int i, bool keepUndo = true, int* sound_ = nullptr) {
		if (sound_)
			*sound_ = -1;
		if (i < 0 || i >= kInstrumentCount || instrumentIn(l, which) == i)
			return false;
		const InstrumentInfo& info = instrumentAt(i);
		if (keepUndo) {
			char what[40];
			std::snprintf(what, sizeof(what), "%s %s", kLayerNames[l], info.label);
			keep(what);
		}
		const bool changed = snap(l, which).engine != info.engine;
		setEngine(l, which, info.engine, false);
		if (instrumentIn(l, which) == i)
			return true;
		const int k = firstSoundOf(i);
		if (k >= 0)
			loadFactory(l, info.engine, k, false, changed);
		if (sound_)
			*sound_ = k;
		return true;
	}
	/// B emptied: the layer is its A again.
	void clearB(int l) {
		if (!hasB(l))
			return;
		keep("B cleared");
		stopGlides();
		Layer& L = layer[l];
		int8_t sentWas[128];
		std::memcpy(sentWas, L.sent, sizeof(sentWas));
		const int left = otherEngineB(l) ? sound.b[l].engine : -1;
		const float leftGain = engineGain(l, left);
		if (Host* b = hostB(l)) {
			b->releaseNotes();
			b->dropHeld();
		}
		sound.b[l].engine = -1;
		editB = false;
		applyLayer(l);
		std::memcpy(L.sent, sentWas, sizeof(sentWas));
		engineFade(l, left, leftGain);  // (final) B fades out over 50 ms
	}
	/// A copied into B (`toB`), or B into A.
	void copySnap(int l, bool toB) {
		syncAll();
		keep(toB ? "A copied to B" : "B copied to A");
		stopGlides();
		int8_t sentWas[128];
		std::memcpy(sentWas, layer[l].sent, sizeof(sentWas));
		silenceLayer(l);
		if (toB)
			sound.b[l] = sound.a[l];
		else if (hasB(l))
			sound.a[l] = sound.b[l];
		applyLayer(l);
		std::memcpy(layer[l].sent, sentWas, sizeof(sentWas));
		resend(l, hostA(l));
		if (Host* b = hostB(l))
			resend(l, *b);
	}
	void setLayerOn(int l, bool on) {
		if (sound.layer[l].on == on)
			return;
		keep(on ? "layer on" : "layer off");
		stopGlides();  // the end of a glide would set the scene's on / off again
		sound.layer[l].on = on;
		if (!on)
			silenceLayer(l);
	}
	/// A layer soloed (the other one silent), or none (-1): Track, the console.
	void setSolo(int l) {
		solo = l < 0 || l >= kLayers ? -1 : l;
		for (int k = 0; k < kLayers; k++)
			if (!heard(k))
				silenceLayer(k);
		reroute();
	}
	/// (2026-11-05) A sound muted or back (the layer it plays on; SON 2 of a
	/// MORPH is UPPER's B: no mute of its own, the caller says so). Its notes
	/// are let go, they come back with the next ones (a 4 ms fade either way).
	void setMute(int l, bool on) {
		if (l < 0 || l >= kLayers || mute[l] == on)
			return;
		mute[l] = on;
		if (on)
			silenceLayer(l);
		else
			reroute();
	}
	/// The layers swapped, or UPPER copied onto LOWER.
	void swapLayers() {
		keep("layers swapped");
		stopGlides();
		for (int l = 0; l < kLayers; l++)
			silenceLayer(l);
		LayerSettings s = sound.layer[0];
		sound.layer[0] = sound.layer[1];
		sound.layer[1] = s;
		Snapshot t = sound.a[0];
		sound.a[0] = sound.a[1];
		sound.a[1] = t;
		t = sound.b[0];
		sound.b[0] = sound.b[1];
		sound.b[1] = t;
		for (int l = 0; l < kLayers; l++)
			applyLayer(l);
	}
	void copyUpperToLower() {
		keep("UPPER copied to LOWER");
		stopGlides();
		silenceLayer(kLower);
		sound.layer[kLower] = sound.layer[kUpper];
		sound.a[kLower] = sound.a[kUpper];
		sound.b[kLower] = sound.b[kUpper];
		applyLayer(kLower);
	}

	// --- SON 1 / SON 2 (2026-11-04) -------------------------------------------------------
	// At most two sounds, laid on the layers and snapshots of before: SON 1 is
	// UPPER's A; SON 2 is UPPER's B when COMBINE is MORPH (LOWER rests), LOWER's
	// A otherwise (ENSEMBLE: both play every note; SPLIT: the notes under the
	// split point; VELSPLIT: the soft ones). COMBINE is read from the sound, so
	// the scenes, Undo, the bank and the patch carry it without a new field;
	// "combine" is written in a sound's JSON only to tell a sound of before
	// (tidy() then brings it to two sounds).
	static int combineOf(const Sound& s) {
		if (s.b[kUpper].engine >= 0)
			return CB_MORPH;
		// (2026-11-05) 1 SON: every note to SON 1, SON 2 off. A sound of before
		// with LOWER off in ENSEMBLE reads so (it sounded so); a SPLIT or a
		// VELSPLIT with LOWER off stays what it was (its notes of SON 2 silent).
		if (s.mode == LM_STACK && !s.layer[kLower].on)
			return CB_ONE;
		return s.mode == LM_SPLIT ? CB_SPLIT : (s.mode == LM_VELOCITY ? CB_VELSPLIT : CB_ENSEMBLE);
	}
	/// Two sounds play together (ENSEMBLE, SPLIT, VELSPLIT, MORPH).
	bool twoSounds() const { return combine() != CB_ONE; }
	int combine() const { return combineOf(sound); }
	/// The layer and the snapshot of SON `s` (0 = SON 1, 1 = SON 2).
	int sonLayer(int s) const { return s == 1 && combine() != CB_MORPH ? kLower : kUpper; }
	int sonSnap(int s) const { return s == 1 && combine() == CB_MORPH ? 1 : 0; }
	/// The engine of SON `s`.
	int sonEngine(int s) const { return snap(sonLayer(s), sonSnap(s)).engine; }
	int sonInstrument(int s) const { return instrumentIn(sonLayer(s), sonSnap(s)); }
	const InstrumentInfo& sonInfo(int s) const { return instrumentAt(sonInstrument(s)); }
	/// The sound the pages edit (In = SON 1, Out = SON 2).
	int sonEdited() const { return combine() == CB_MORPH ? (editB ? 1 : 0) : (focus == kLower ? 1 : 0); }
	void editSon(int s) {
		focus = sonLayer(s);
		editB = sonSnap(s) == 1;
	}
	/// SON 2 edited on LOWER while the sound became a MORPH (a scene, a load):
	/// it is UPPER's B now.
	/// The sound the Push edits, while the panel's editor edits the other one
	/// for a moment (pushcanopee::Surface::SonScope): what Undo keeps. -1 = none.
	int keptFocus = -1;
	bool keptEditB = false;
	bool fixEdit() {
		if (focus != kLower || combine() != CB_MORPH)
			return false;
		focus = kUpper;
		editB = true;
		return true;
	}
	/// (2026-11-04 fix) In MORPH, one line: LOWER rests, a line of its own
	/// would never play nor be edited (Left / Right in Clip would switch the
	/// sound edited instead). A sound, a scene, an Undo or a patch read into
	/// MORPH with a line per layer: back to one line, as setCombine does
	/// (LOWER's steps stay, for a COMBINE out of MORPH and LINES again).
	bool fixLines() {
		if (!lines.duo() || combine() != CB_MORPH)
			return false;
		seqLo.stop(loSink);
		lines.kind = LN_ONE;
		return true;
	}
	/// A sound of before (up to four: two layers, A and B each) brought to two:
	/// a layer that morphs (UPPER first) = MORPH, LOWER resting; otherwise the
	/// layers' A as they were (ENSEMBLE, SPLIT, VELSPLIT), the B's dropped.
	/// UPPER off and LOWER morphing: the layers swapped first.
	/// (2026-11-04 fix) Returns how many sounds that played were dropped (0:
	/// none); the patch keeps the sound as it was (Canopee.cpp, "legacy").
	static int tidy(Sound& s) {
		const int was = soundsHeard(s);
		bool uB = s.layer[kUpper].on && s.b[kUpper].engine >= 0;
		bool lB = s.layer[kLower].on && s.b[kLower].engine >= 0;
		if (!uB && lB && !s.layer[kUpper].on) {
			LayerSettings t = s.layer[kUpper];
			s.layer[kUpper] = s.layer[kLower];
			s.layer[kLower] = t;
			Snapshot x = s.a[kUpper];
			s.a[kUpper] = s.a[kLower];
			s.a[kLower] = x;
			x = s.b[kUpper];
			s.b[kUpper] = s.b[kLower];
			s.b[kLower] = x;
			uB = true;
		}
		if (uB) {
			s.layer[kLower].on = false;
			s.mode = LM_STACK;  // every note to the one layer that plays
		}
		else
			s.b[kUpper].engine = -1;
		s.b[kLower].engine = -1;
		const int now = soundsHeard(s);
		return was > now ? was - now : 0;
	}
	/// The sounds a sound plays: each layer on, its A and its B.
	static int soundsHeard(const Sound& s) {
		int n = 0;
		for (int l = 0; l < kLayers; l++)
			if (s.layer[l].on)
				n += s.b[l].engine >= 0 ? 2 : 1;
		return n;
	}
	/// What a host holds that is no param, from a layer's engine to the other
	/// layer's (SON 2 moving between LOWER and UPPER's B). Built once.
	std::unique_ptr<HostExtras> extrasMove = std::make_unique<HostExtras>();
	void moveExtras(int from, int to, int e) {
		if (e < 0 || e >= E_COUNT || from == to)
			return;
		hostOf(from, e).extrasTo(*extrasMove);
		hostOf(to, e).extrasFrom(*extrasMove);
	}
	/// COMBINE set (one entry of Undo): SON 1 and SON 2 stay the same sounds.
	/// To MORPH, SON 2 (LOWER's A) becomes UPPER's B and LOWER rests (a line of
	/// LOWER's own goes back to one line); from MORPH, UPPER's B becomes
	/// LOWER's A again, LOWER on, with the settings it had (its effects, level).
	void setCombine(int cb, bool keepUndo = true) {
		cb = cb < 0 ? 0 : (cb >= CB_COUNT ? CB_COUNT - 1 : cb);
		syncAll();
		int was = combine();
		if (cb == was)
			return;
		if (keepUndo)
			keep("COMBINE");
		stopGlides();  // a scene gliding in would bring its own layers back at its end (2026-11-04 fix)
		int s = sonEdited();
		for (int l = 0; l < kLayers; l++)
			silenceLayer(l);
		if (cb == CB_MORPH) {
			int e = sound.a[kLower].engine;
			if (e != sound.a[kUpper].engine)
				moveExtras(kLower, kUpper, e);
			sound.b[kUpper] = sound.a[kLower];
			sound.b[kLower].engine = -1;
			sound.layer[kLower].on = false;
			sound.mode = LM_STACK;
			if (lines.duo()) {
				seqLo.stop(loSink);
				lines.kind = LN_ONE;
			}
		}
		else {
			if (was == CB_MORPH) {
				int e = sound.b[kUpper].engine;
				if (e != sound.a[kUpper].engine)
					moveExtras(kUpper, kLower, e);
				sound.a[kLower] = sound.b[kUpper];
				sound.b[kUpper].engine = -1;
				sound.b[kLower].engine = -1;
				sound.layer[kLower].on = true;
			}
			sound.mode = cb == CB_SPLIT ? LM_SPLIT : (cb == CB_VELSPLIT ? LM_VELOCITY : LM_STACK);
			// (2026-11-04 fix) SPLIT / VELSPLIT give SON 2 notes of its own (under
			// the split, the soft ones): off, they were silent. It goes on.
			// (2026-11-05) ENSEMBLE too (two sounds), and 1 SON = SON 2 off.
			sound.layer[kLower].on = cb != CB_ONE;
		}
		sound.layer[kUpper].on = true;  // (2026-11-05) SON 1 always plays (an empty CANOPEE gets its sound)
		named();
		for (int l = 0; l < kLayers; l++)
			applyLayer(l);
		for (int n = 0; n < 128; n++)
			route[n] = 0;
		reroute();  // the notes held, to the sounds as they play now
		editSon(s);
	}
	/// SON `from` copied onto SON `to` (Shift + In / Out, one entry of Undo):
	/// the engine and its params; between the layers also the octave, the
	/// semitones, the effects and the insert (the level and on / off stay).
	void copySon(int from, int to) {
		if (from == to || from < 0 || from > 1 || to < 0 || to > 1)
			return;
		syncAll();
		if (combine() == CB_MORPH) {
			copySnap(kUpper, to == 1);
			std::memcpy(sound.part[to], sound.part[from], sizeof(sound.part[to]));
			nameParts();
			return;
		}
		keep(to == 1 ? "SOUND 1 copied onto SOUND 2" : "SOUND 2 copied onto SOUND 1");
		stopGlides();
		int lf = sonLayer(from), lt = sonLayer(to);
		int8_t sentWas[128];
		std::memcpy(sentWas, layer[lt].sent, sizeof(sentWas));
		silenceLayer(lt);
		LayerSettings keepL = sound.layer[lt];
		sound.layer[lt] = sound.layer[lf];
		// (2026-11-04 fix) The sound copied is heard: a SON off goes on (its level stays).
		sound.layer[lt].on = true;
		sound.layer[lt].level = keepL.level;
		sound.a[lt] = sound.a[lf];
		sound.b[lt].engine = -1;
		moveExtras(lf, lt, sound.a[lf].engine);
		applyLayer(lt);
		std::memcpy(layer[lt].sent, sentWas, sizeof(sentWas));
		resend(lt, hostA(lt));
		std::memcpy(sound.part[to], sound.part[from], sizeof(sound.part[to]));
		nameParts();
	}
#ifdef PUSHRACK_APP
	/// (app) SON 1 and SON 2 change places, every setting with them (one entry of Undo). As copySon: the notes held
	/// go on in the sound that comes. Which of the two layers is on stays (1 SON: the one that rested is heard).
	void swapSons() {
		syncAll();
		keep("SOUND 1 and SOUND 2 exchanged");
		stopGlides();
		const bool morphed = combine() == CB_MORPH;
		int8_t sentWas[kLayers][128];
		for (int l = 0; l < kLayers; l++) {
			std::memcpy(sentWas[l], layer[l].sent, sizeof(sentWas[l]));
			silenceLayer(l);
		}
		if (morphed)
			std::swap(sound.a[kUpper], sound.b[kUpper]);
		else {
			const int up = sound.a[kUpper].engine, lo = sound.a[kLower].engine;
			if (up == lo) {
				hostOf(kUpper, up).extrasTo(*extrasMove);
				hostOf(kLower, up).extrasTo(*extrasBack);
				hostOf(kLower, up).extrasFrom(*extrasMove);
				hostOf(kUpper, up).extrasFrom(*extrasBack);
			}
			else {
				moveExtras(kUpper, kLower, up);
				moveExtras(kLower, kUpper, lo);
			}
			std::swap(sound.layer[kUpper], sound.layer[kLower]);
			std::swap(sound.layer[kUpper].on, sound.layer[kLower].on);
			std::swap(sound.a[kUpper], sound.a[kLower]);
			std::swap(oldCommon[kUpper], oldCommon[kLower]);
		}
		for (int l = 0; l < kLayers; l++) {
			applyLayer(l);
			std::memcpy(layer[l].sent, sentWas[l], sizeof(sentWas[l]));
			resend(l, hostA(l));
			if (Host* b = hostB(l))
				resend(l, *b);
		}
		std::swap(sound.part[0], sound.part[1]);
		nameParts();
	}
	std::unique_ptr<HostExtras> extrasBack = std::make_unique<HostExtras>();
#endif
	/// (2026-11-05) The name of the sound from its two parts: "Brass + Pad"
	/// with two sounds, "Brass" with one; nothing named = the name stays.
	void nameParts() {
		const char* p1 = sound.part[0];
		const char* p2 = sound.part[1];
		if (!p1[0] && !p2[0])
			return;
		auto nameOf = [&](int son, const char* p) { return p[0] ? p : sonInfo(son).tag; };
		if (combine() == CB_ONE)
			std::snprintf(sound.name, sizeof(sound.name), "%s", nameOf(0, p1));
		else
			std::snprintf(sound.name, sizeof(sound.name), "%.11s + %.9s", nameOf(0, p1), nameOf(1, p2));
	}

	// --- sounds ------------------------------------------------------------------------
	/// A factory sound of an engine into the edited snapshot of a layer, by its
	/// instrument's own recall.
	void loadFactory(int l, int engine, int index, bool keepUndo = true, bool engineJustChanged = false) {
		if (engine < 0 || engine >= E_COUNT || index < 0 || index >= hostOf(l, engine).presets())
			return;
		char name[16];
		hostOf(l, engine).presetName(index, name, sizeof(name));
		char what[40];
		std::snprintf(what, sizeof(what), "%s %s", infoOfSound(engine, index).label, name);
		if (keepUndo)
			keep(what);
		// setInstrument already stopped the scene glide and started the
		// outgoing engine's fade. Don't cut it on the first model preset.
		if (!engineJustChanged)
			stopGlides();
		int which = editSnap(l);
		setEngine(l, which, engine, false);
		oldCommon[l] = false;  // (lot 7) a sound chosen now, on the same engine too
		// (r2) a factory sound: its own level; (crash test, 17/11) brought into the
		// band of the others (Levels.hpp). B keeps the layer's trim (A's).
		if (which == 0)
			sound.layer[l].trim = factoryTrim(engine, index);
		layer[l].match.stop();
		layer[l].look.stop();
		Host& h = hostOf(l, engine);
		h.loadPreset(index);
		h.envToRest();  // (lot 19) a factory sound: without the envelope CANOPEE adds
		nrgRestart();  // (FIX2)
		layer[l].declickArm = true;  // (FIX2) the step of the new settings carried away
		// What the recall moved belongs to that snapshot.
		const bool wasB = editB;
		editB = which == 1;
		sync(l);
		editB = wasB;
		wakeLayer(l);
		std::snprintf(sound.name, sizeof(sound.name), "%s", name);
		// (2026-11-05) The part of the sound it went to: the name says both.
		std::snprintf(sound.part[l == kLower || which == 1 ? 1 : 0], sizeof(sound.part[0]), "%s", name);
		nameParts();
		sound.category = categoryOf(engine, index);
		applyMorph(l);
	}
	/// (lot2012 atelier2) A sound of ATELIER (onde::SendBus: ONDE's params, `name`)
	/// into the edited snapshot of the focused layer, on ONDE (the engine set if
	/// it is another): one entry of Undo, then held as a sound set by the hand
	/// (the snapshot: the patch, the scenes). What CANOPEE's ONDE does not hold
	/// (RACINE's circuits, the GEN tables, ATELIER's effects and options) plays
	/// as its fallback (LADDER, ANALOG, none). The audio thread's: nothing allocated.
	void ondeReceive(const float* v, const char* name) {
		ondeReceiveSound(v, name);
	}
	// (lot2012 atelier4) The files of USER 1-8 and the drawing of DRAWN the sound of
	// ATELIER plays: both layers' ONDE play them (its own shelf: the machine has no
	// other). One set for the machine: in the patch ("ondeSent") and the Undo, not
	// in the scenes. ondeTablesTick(): the audio thread, every 256 samples.
	onde::SentShelf ondeSent;
	onde::SentTables ondeSentNow, ondeIn;
	void ondeSentTo(const onde::SentTables& t) {
		if (ondeSentNow.same(t))
			return;
		ondeSentNow = t;
		ondeSent.post(ondeSentNow);
	}
	void ondeTablesTick() {
		ondeSent.tick([this](const neurotable::Table* t) {
			for (int l = 0; l < kLayers; l++)
				if (static_cast<const OndeHost&>(hostOf(l, E_ONDE)).e->reads(t))
					return true;
			return false;
		});
		for (int l = 0; l < kLayers; l++)
			onde::SentShelf::give(&ondeSent, *static_cast<OndeHost&>(hostOf(l, E_ONDE)).e);
	}
	void ondeReceiveSound(const float* v, const char* name) {
		const int l = focus;
		char what[40];
		std::snprintf(what, sizeof(what), "ONDE %.15s", name);
		keep(what);
		stopGlides();
		const int which = editSnap(l);
		setEngine(l, which, E_ONDE, false);
		if (which == 0)
			sound.layer[l].trim = 1.f;  // ATELIER's level (its GEN matched it to ONDE's)
		layer[l].match.stop();
		layer[l].look.stop();
		Host& h = hostOf(l, E_ONDE);
		for (int p = 0; p < onde::P_COUNT && p < h.count; p++)
			if (!onde::keptParam(p))
				h.set(p, v[p]);
		nrgRestart();
		layer[l].declickArm = true;
		const bool wasB = editB;
		editB = which == 1;
		sync(l);
		editB = wasB;
		wakeLayer(l);
		std::snprintf(sound.name, sizeof(sound.name), "%s", name);
		std::snprintf(sound.part[l == kLower || which == 1 ? 1 : 0], sizeof(sound.part[0]), "%s", name);
		nameParts();
		applyMorph(l);
	}
	/// (ergo) INIT: what goes to its neutral on each engine besides its filter and its
	/// envelope: its LFOs' depths, its drift, unison, glide, noise, effects. By the names of
	/// its own pages (tools/check_ergo.cpp: each one found), '|' between them.
	static const char* dryNames(int e) {
		switch (e) {
			case E_JUNO: return "DCO LFO|VCF LFO|Noise|Chorus|Portamnt|PortaOn|Env Pol|Bend LFO";
			case E_PROPHET5: return "Noise|Sync|Unison|Glide|ModWhl|PM FEnv|PM OscB|W>Freq A|W>FrqB|W>PW A|W>PW B|W>Filter|P>FrqA|P>PW A|P>Filter";
			case E_JUPITER8: return "CrossMod|Sync|VCO LFO|VCO Env|VCF LFO|VCA LFO|Porta|HPF|Arp Mode|Hold";
			case E_PPG: return "Env>Wav|Env3>Osc|Env3>Sb|Env3Atk|ModWheel|Detune";
			case E_DX7: return "PM Depth|AM Dpth|ModWheel|PortTim|Gliss";
			case E_POLYSIX: return "MG Level|Effects|MG Wheel";
			case E_SOLINA: return "";
			case E_VIRUS: return "FM Amt|Sync|Noise|Ring Mod|Satur|Punch|Reso 2|Env Amt2|Env>Ptch|Env>FM|Porta|Unison|Uni Det|Uni Sprd|>Osc 1|>Osc 2|>PW|>Reso|>Shape|>Filt 1|>Filt 2|>Pan";
			case E_JP8000: return "X-Mod|Ring|Osc LFO1|Osc Env|Flt LFO1|LFO1Pan|LFO2Ptch|LFO2Flt|LFO2 Amp|Porta|Mono|Chorus|Dly Lvl|Arp|ArpHold|Bass|Treble";
			case E_CZ101: return "Ring|Noise|Vibrato|Porta|Solo";
			case E_PS3100: return "ResoInt|Reso MG2|AM On|Ensemble|FM On|FcM On|VCA1 On|VCA2 On|Hold|Drift";
			case E_MONOPOLY: return "Noise|Porta|Effects|X-Mod|Freq Mod|PWM Int|MG1 Int|MG1 Whl|Arpeggio|Hold";
			case E_NORDLEAD: return "FM Amt|Sync|Distort|M Amount|M Dest|LFO1Amt|L2Range|Arp|Unison|Porta|Wheel|UniDetun";
			case E_TINE: case E_REED: return "Drive|Trem Dp";
			case E_ORGAN: return "Perc|Vib/Ch|Drive|Leak";
			case E_CHOIR: return "Detune|Vibrato|Motion";
			case E_CHIP: return "Duty Mod|Arp|Vib Dep|Sweep|Crush|Rate|Mono|Glide";
			case E_HOOVER: return "Detune|PWM|Chorus|Dive|Glide|Mono|Drive";
			case E_BOWED: return "Vibrato";
			case E_WINDS: return "Vibrato|Glide";
			case E_PIANO: return "Prepare";
			case E_PLUCK: return "Slide|Ornament";
			case E_MALLET: return "Trem Dp|Buzz";
			case E_DRONES: return "Musette|Motion|Pump";
			case E_VECTOR: return "Motion|Mot Dpth|Detune";
			case E_ADDITIVE: return "Shimmer|Drift|Spec Env|Sweep|Stretch|Morph";
			case E_POLYSEM: return "PWM|Vibrato|Sync|BP|Mode|Drift|Unison|Glide";
			case E_CS80: return "I PWM|II PWM|IL|Noise|VelBrill|I HPF|II HPF|I ResH|II ResH|Reso|Vib Dpth|Porta|PBend|Ring|Tremolo|Sub VCF|Sub VCA";
			case E_GRAINS: return "Spray|Jitter|Octave|Reverse|Drift|Scan";
			case E_VOCODER: return "Human|Ensemble";
			case E_SPEAK: return "Lo-Fi|Bits|Glide|Whisper";
			case E_HARMO: return "Detune|Glide";
			case E_TERRAIN: return "Rotate|Chaos|Drift|Fold|Env Size";
			case E_TX81Z: return "Vibrato|Detune";  // (lot 2412 moteurs)
			case E_FARFISA: return "Vibrato|Perc|Sour|Drive";
			case E_RARE: return "Vibrato|Motion|Chorus|FM|Sweep|Ring|Siren|Tremolo|Waver|Wobble|Wah|Slide|Wow|Dust|Splice";
			case E_SCANNED: return "Vibrato|Stir|Hit|Width";  // (lot 2412 moteurs 3)
			case E_EIGHTY: return "Vibrato|Motion|Chorus|Ring|Lo-Fi|V>Pitch|V>Width|V>Filt|Hits|Growl|Flange";
			case E_DIGITAL: return "Vibrato|Motion|Env>Tone|Chorus|Arp|Retrig|Chan 2|Crush|Sync|PWM|Noise|Write|FM|Sweep|Phaser|Speaker|Offset";
			default: return "";  // ONDE: dryValue; it opens with one saw, no link, no effect
		}
	}
	static bool dryNamed(const char* list, const char* name) {
		const size_t n = std::strlen(name);
		for (const char* p = list; n && *p;) {
			const char* q = std::strchr(p, '|');
			const size_t len = q ? static_cast<size_t>(q - p) : std::strlen(p);
			if (len == n && !std::strncmp(p, name, n))
				return true;
			p += len + (q ? 1 : 0);
		}
		return false;
	}
	/// What of an engine is its instrument or its material, not its sound: INIT leaves it
	/// (the winds' instrument, the bow's body, what GRAINS eats, the phrase said).
	static bool dryKeeps(int e, int p) {
		switch (e) {
			case E_PIANO: return p == cordes::piano::PP_MODEL;
			case E_PLUCK: return p == cordes::pluck::PL_MODEL;
			case E_MALLET: return p == cordes::mallet::MP_MODEL;
			case E_DRONES: return p == drones::P_MODEL;
			case E_WINDS: return p == winds::P_MODEL;
			case E_RARE: return p == rare::P_MODEL;
			case E_EIGHTY: return p == eighty::P_MODEL;
			case E_DIGITAL: return p == digital::P_MODEL;
			case E_BOWED: return p == bowed::P_BODY;
			case E_REED: return p == keys::EPP_TYPE;  // (2026-12-25)
			case E_CHOIR: return p == choir::P_TYPE;
			case E_GRAINS: return p == pollen::P_FROM || p == pollen::P_SEED || p == pollen::P_FREEZE || p == pollen::P_INGAIN || p == pollen::P_POS;
			case E_SPEAK: return p == srcvox::speak::P_PHRASE || p == srcvox::speak::P_WORD || p == srcvox::speak::P_MODE;
			case E_VOCODER: return p == srcvox::vocod::P_MOD || p == srcvox::vocod::P_CARRIER || p == srcvox::vocod::P_PHRASE;
			case E_HARMO: return p == srcvox::harmo::P_FROM || p == srcvox::harmo::P_INGAIN || p == srcvox::harmo::P_PHRASE;
			default: return false;
		}
	}
	/// The bare value of param `p`: the engine as it opens (`opening`), then the filter open
	/// and still, the envelope a gate, and dryNames() at rest. An engine of a struck, blown
	/// or bowed thing has no filter of its own: its common page is its touch, left as it opens.
	static float dryValue(const Host& h, const float* open, int p) {
		const int e = h.engine;
		if (e == E_ONDE) {  // as ATELIER's INIT: a saw, no filter, the envelope a gate
			if (p == onde::filtP(0, onde::FP_TYPE))
				return static_cast<float>(onde::F_OFF);
			if (p == onde::filtP(0, onde::FP_ENVAMT) || p == onde::envP(0, 0))
				return h.lo[p] < 0.f ? 0.f : h.lo[p];
			return p == onde::envP(0, 2) ? h.hi[p] : open[p];
		}
		const bool touch = e == E_TINE || e == E_REED || e == E_ORGAN || e == E_CHOIR || e == E_BOWED || e == E_WINDS || e == E_PIANO
			|| e == E_PLUCK || e == E_MALLET || e == E_DRONES || e == E_DX7 || e == E_CZ101 || e == E_SOLINA || e == E_SPEAK
			|| e == E_TX81Z || e == E_FARFISA || e == E_SCANNED;  // (lot 2412 moteurs)
		if (!touch) {
			for (int k : {C_CUTOFF, C_RESO, C_ENVAMT, C_ATTACK, C_SUSTAIN}) {
				if (e == E_ADDITIVE && k < C_ATTACK)
					continue;  // its Cutoff is the slope of its partials
				const Slot& s = kCommon[e].slot[k];
				for (int i = 0; i < s.count; i++)
					if (s.t[i].param == p) {
						const bool top = (k == C_CUTOFF || k == C_SUSTAIN) != s.t[i].invert;
						return top ? h.hi[p] : (h.lo[p] < 0.f ? 0.f : h.lo[p]);
					}
			}
			const Slot& rel = kCommon[e].slot[C_RELEASE];
			for (int i = 0; i < rel.count; i++)
				if (rel.t[i].param == p && !h.stepped(p))  // short: the key let go, the note ends
					return std::fmin(open[p], h.lo[p] + 0.3f * (h.hi[p] - h.lo[p]));
		}
		const char* list = dryNames(e);
		const core::DeviceMap& m = h.pages();
		for (int g = 0; list[0] && g < m.count; g++)
			for (const core::DeviceControl& c : m.pages[g].control)
				if (c.param >= 0 && h.pageParam(c.param) == p && c.name && dryNamed(list, c.name))
					return h.lo[p] < 0.f && h.hi[p] > 0.f ? 0.f : (c.kind == core::DEV_BIPOLAR ? 0.5f * (h.lo[p] + h.hi[p]) : h.lo[p]);
		return open[p];
	}
	/// (ergo) INIT (Delete + Browse): the sound edited (the layer in focus, its snapshot) keeps
	/// its engine, its level, its octave; the engine as it opens, bare (dryValue): filter open,
	/// no resonance nor envelope on it, no LFO, effect or drift of its own. No effect, insert,
	/// fold, layer filter, send, glide; POLY. Editing A, the snapshot B goes too. The locks
	/// of that sound leave the steps (its notes stay). One entry of Undo.
	void soundInit() {
		const int l = focus, which = editSnap(l), e = snap(l, which).engine;
		if (e < 0)
			return;
		char what[40];
		std::snprintf(what, sizeof(what), "%s INIT", instrumentAt(instrumentIn(l, which)).label);
		keep(what);
		stopGlides();
		if (which == 0) {
			const bool was = keepMuted;
			keepMuted = true;  // the same entry
			clearB(l);
			keepMuted = was;
		}
		locksAside();
		auto dry = [&](StepLocks& q) {
			for (int i = 0; i < StepLocks::kMax; i++) {
				const LockTarget t = lockTarget(q.id[i]);
				if (q.id[i] >= 0 && t.kind != LK_NONE && t.layer == l && !(t.kind == LK_FX && t.index == 8))  // Level stays
					q.remove(q.id[i]);
			}
		};
		for (Seq* q : {&seq, &seqLo, &seqMel})
			for (int i = 0; i < Seq::kSteps; i++)
				dry(q->step[i].locks);
		dry(lockOn);
		setVoice(l, 0);
		LayerSettings& s = sound.layer[l];
		LayerSettings d;
		d.on = s.on;
		d.level = s.level > 0.1f ? s.level : 1.f;
		d.octave = s.octave;
		d.transpose = s.transpose;
		s = d;
		matchDrop();
		Host& h = hostOf(l, e);
		for (int p = 0; p < h.count; p++)
			if (h.sound(p) && !dryKeeps(e, p))
				snap(l, which).v[p] = dryValue(h, opening[e], p);
		applyLayer(l);
		nrgRestart();
		layer[l].declickArm = true;
		wakeLayer(l);
		std::snprintf(sound.part[l == kLower || which == 1 ? 1 : 0], sizeof(sound.part[0]), "INIT %.10s", instrumentAt(instrumentIn(l, which)).tag);
		std::snprintf(sound.name, sizeof(sound.name), "INIT %s", instrumentAt(instrumentIn(l, which)).tag);
		nameParts();
		locksBack();
	}
	/// (crash test, 17/11) A sound of before (no trim): an own sound (by its
	/// name) or a factory sound (by the name of its part and the engine of its
	/// layer) gets the level a new one gets (Levels.hpp). A trim already set
	/// (GEN's DRAW, a sound saved since) is left alone.
	void retrofitTrim() {
		// (FIX2) An own sound saved with the trim of before (Levels.hpp
		// kOwnTrimDb10Before, exactly): the new one, as its owner asked.
		{
			float was = ownTrimBefore(sound.name), now = ownTrim(sound.name);
			if (was > 0.f && was != now && std::fabs(sound.layer[kUpper].trim - was) < 1e-4f && std::fabs(sound.layer[kLower].trim - was) < 1e-4f) {
				sound.layer[kUpper].trim = sound.layer[kLower].trim = now;
				return;
			}
		}
		// (lot 0812B, niveaux) A rolling bass saved with its trim of before (exactly,
		// Levels.hpp kTrimMoves0812B): the new one, so that it plays in the band of
		// the others as a fresh one does.
		for (int l = 0; l < kLayers; l++) {
			const char* part = sound.part[l == kLower ? 1 : 0];
			int e = sound.a[l].engine;
			if (!part[0] || e < 0 || e >= E_COUNT)
				continue;
			const Host& h = hostOf(l, e);
			char nm[16];
			for (int i = 0, n = h.presets(); i < n && i < kLevelMax; i++) {
				h.presetName(i, nm, sizeof(nm));
				if (std::strncmp(nm, part, sizeof(nm)) != 0)
					continue;
				float was = factoryTrimBefore(e, i);
				if (was > 0.f && std::fabs(sound.layer[l].trim - was) < 1e-4f)
					sound.layer[l].trim = factoryTrim(e, i);
				break;
			}
		}
		if (sound.layer[kUpper].trim != 1.f || sound.layer[kLower].trim != 1.f)
			return;
		float own = ownTrim(sound.name);
		if (own > 0.f) {
			sound.layer[kUpper].trim = sound.layer[kLower].trim = own;
			return;
		}
		for (int l = 0; l < kLayers; l++) {
			const char* part = sound.part[l == kLower ? 1 : 0];
			int e = sound.a[l].engine;
			if (!part[0] || e < 0 || e >= E_COUNT)
				continue;
			const Host& h = hostOf(l, e);
			char nm[16];
			for (int i = 0, n = h.presets(); i < n && i < kLevelMax; i++) {
				h.presetName(i, nm, sizeof(nm));
				if (std::strncmp(nm, part, sizeof(nm)) == 0) {
					sound.layer[l].trim = factoryTrim(e, i);
					break;
				}
			}
		}
	}
	/// A sound or an engine given to layer `l`: it plays (an empty CANOPEE gets
	/// SON 1), except SON 2 in 1 SON (2026-11-05: prepared, not heard; COMBINE
	/// brings it in).
	void wakeLayer(int l) {
		if (!sound.layer[l].on && !(l == kLower && combine() == CB_ONE))
			setLayerOn(l, true), named();
	}
	static int categoryOf(int engine, int index) {
		const FactoryTags& t = kFactoryTags[engine];
		return index >= 0 && index < t.count ? static_cast<int>(t.cat[index]) : static_cast<int>(CAT_PAD);
	}
	/// A whole sound (a CANOPÉE patch, a patch file): both layers.
	/// (an2212 robot) The level of a GEN is measured while it plays (match, clipMatch) and written into the
	/// layer's trim for some seconds: another sound put in its place meanwhile (a set, Browse, a scene, Undo)
	/// got the trim of the one measured. It stops when the sound goes; the same sound (but its trim): it goes on.
	/// (corrfiltres, S5) What the hand can turn on layer `l`, as a number: its settings but the trim, its engines.
	uint32_t handKey(int l) const {
		LayerSettings s = sound.layer[l];
		s.trim = s.postTrim = 1.f;
		uint32_t k = 2166136261u;
		auto add = [&k](const void* p, size_t n) {
			const uint8_t* b = static_cast<const uint8_t*>(p);
			for (size_t i = 0; i < n; i++)
				k = (k ^ b[i]) * 16777619u;
		};
		add(&s, sizeof(s));
		add(&sound.a[l], sizeof(sound.a[l]));
		add(&sound.b[l], sizeof(sound.b[l]));
		return k;
	}
	void lookStart(int l) {
		Layer& L = layer[l];
		const float ceiling = L.match.ceiling, skip = L.match.peakSkip;
		L.look.start(L.match.target, sound.layer[l].trim);
		L.look.ceiling = ceiling;
		L.look.peakSkip = skip;
		L.look.doneBlocks = levelmatch::Matcher::kBlocksMax;
		L.lookTrim = sound.layer[l].trim;
		L.lookRekey = 0;
		if (L.looks == 0)
			L.lookKey = handKey(l);
	}
	/// (corrlis) The level of a GEN still measured when the patch is saved (the match, the look
	/// after it, the CLIP's make-up) goes on once the patch's sound is in place (levelLoad).
	bool levelBusy(int l) const {
		const Layer& L = layer[l];
		return L.match.active || L.clipMatch.active || (L.look.active && (L.lookRekey > 0 || handKey(l) == L.lookKey) && sound.layer[l].trim == L.lookTrim);
	}
	template <typename A>
	void levelKeep(A& a) {
		for (int l = 0; l < kLayers; l++) {
			Layer& L = layer[l];
			bool busy = levelBusy(l);
			a(busy);
			if (!busy)
				continue;
			L.match.keep(a);
			L.look.keep(a);
			L.clipMatch.keep(a);
			a(L.looks), a(L.lookTrim), a(L.firstSeed), a(L.firstFast), a(L.filtEin), a(L.filtEout);
			a(L.clipLift), a(L.clipEarly), a(L.clipEin), a(L.clipEout), a(L.earlyTrim), a(L.earlyBlocks);
			a(L.rideSum), a(L.rideN), a(clipLevelWas[l]);
		}
	}
	std::string levelSave() {
		core::KeepOut o;
		if (levelBusy(kUpper) || levelBusy(kLower))
			levelKeep(o);
		return o.text;
	}
	void levelLoad(const char* text) {
		core::KeepIn in(text);
		levelKeep(in);
		if (!in.whole()) {
			matchDrop();
			return;
		}
		for (int l = 0; l < kLayers; l++) {
			Layer& L = layer[l];
			L.shift = 0.f;
			L.lookRekey = 0;
			if (L.look.active) {  // its own key once the sound is wholly in place, 50 ms
				L.lookRekey = 1 + static_cast<int>(0.05f * sampleRate);
				if (!core::keptValue(sound.layer[l].trim, L.lookTrim))
					L.look.stop();
			}
			if (L.clipMatch.active && !core::keptValue(sound.layer[l].ins.p[core::IFX_CLIP][3], clipLevelWas[l]))
				L.clipMatch.stop();
		}
	}
	void lookFeed(int l, float x, float y) {
		Layer& L = layer[l];
		if (L.lookRekey > 0 && --L.lookRekey == 0)  // (corrlis)
			L.lookKey = handKey(l);
		const int was = L.look.seen;
		const bool done = L.look.feed(x, y);
		if (L.look.seen == was)
			return;  // each 100 ms
		if (sound.layer[l].trim != L.lookTrim || (L.lookRekey <= 0 && handKey(l) != L.lookKey)) {
			L.look.stop();
			return;
		}
		if (L.look.blocks <= 0)
			return;
		const float want = L.roof > 0.f && L.look.want > L.roof ? L.roof : L.look.want;  // (2026-12-26)
		const float off = 20.f * std::log10(want / L.lookTrim);
		// Down as soon as a second says so, up once the whole look does.
		const bool move = (off < -Layer::kLookDb && L.look.blocks >= 10) || (done && off > Layer::kLookDb);
		if (move)
			sound.layer[l].trim = L.lookTrim = want;
		if (done && ++L.looks < Layer::kLooks)  // all of them: a quiet phrase first said nothing of the loud one
			lookStart(l);
	}
	bool sameButTrim(const Sound& o) const {
		Sound t = o;
		for (int l = 0; l < kLayers; l++)
			t.layer[l].trim = sound.layer[l].trim;
		return std::memcmp(&t, &sound, sizeof(Sound)) == 0;
	}
	void matchDrop() {
		for (Layer& L : layer) {
			L.match.stop();
			L.look.stop();
			L.clipMatch.stop();
			L.clipLift = L.clipEarly = false;
			L.earlyTrim = 1.f;
			L.roof = 0.f;
		}
	}
	// A whole sound can remove both layers, including their effects. Carry
	// only the step at the output, so a new strike keeps its full amplitude.
	float lastMixL = 0.f, lastMixR = 0.f, mixStepL = 0.f, mixStepR = 0.f, mixTail = 0.f;
	bool replaceMix = false;
	void loadSound(const Sound& s, const char* what = "sound") {
		replaceMix = std::fabs(lastMixL) + std::fabs(lastMixR) > 1e-5f;
		mixTail = 0.f;
		keep(what);
		matchDrop();
		stopGlides();  // the end of a glide would pull the scene back over it (2026-11-04 fix)
		int leftA[kLayers], leftB[kLayers];
		for (int l = 0; l < kLayers; l++) {
			leftA[l] = sound.a[l].engine;
			leftB[l] = otherEngineB(l) ? sound.b[l].engine : -1;
			silenceLayer(l);
		}
		sound = s;
		retrofitTrim();
		nrgRestart();  // (FIX2) the level of ENERGY measured again on this sound
		// (final) The engines left ring off unheard (no ghost tail when they come back).
		for (int l = 0; l < kLayers; l++) {
			startDrain(l, leftA[l]);
			startDrain(l, leftB[l]);
		}
		for (int l = 0; l < kLayers; l++) {
			if (sound.a[l].engine < 0 || sound.a[l].engine >= E_COUNT) {
				sound.a[l].engine = E_JUNO;
				std::memcpy(sound.a[l].v, opening[E_JUNO], sizeof(sound.a[l].v));
			}
			if (sound.b[l].engine >= E_COUNT)
				sound.b[l].engine = -1;
			layer[l].fade = sound.layer[l].on ? 1.f : 0.f;
			applyLayer(l);
			layer[l].dkOffL = layer[l].dkOffR = 0.f;  // (FIX2) the layers were silenced: no step to carry
			layer[l].dkLastL = layer[l].dkLastR = 0.f;
		}
		editB = false;
		fixLines();
	}

	// --- notes ---------------------------------------------------------------------------
	/// Which layers a note goes to.
	uint8_t routeOf(int note, int velocity) const {
		uint8_t m = 0;
		switch (sound.mode) {
			case LM_SPLIT: m = note >= modInt(sound.split, modSplit, 12, 108) ? 1 : 2; break;
			case LM_VELOCITY: m = velocity >= modInt(sound.velSplit, modVelSplit, 2, 127) ? 1 : 2; break;
			default: m = 3; break;
		}
		for (int l = 0; l < kLayers; l++)
			if (!heard(l))
				m = static_cast<uint8_t>(m & ~(1u << l));
		return m;
	}
	/// (lot1512 ondebasse) The engine's note of key `note` on layer `l` (-1: out of range).
	int layerNote(int l, int note) const {
		const LayerSettings& s = sound.layer[l];
		int t = note + 12 * modInt(s.octave, modOct[l], -3, 3) + modInt(s.transpose, modSemi[l], -12, 12);
		return t < 0 || t > 127 ? -1 : t;
	}
	/// (lot1512 ondebasse) Both engines of the layer glide (bendSet up to two octaves).
	bool layerGlides(int l) {
		Host* b = hostB(l);
		return hostA(l).glides() && (!b || b->glides());
	}
	/// (lot1512 ondebasse) The key the priority gives the voice, -1: none held.
	int monoWinner(int l) const {
		const Layer& L = layer[l];
		const int prio = sound.layer[l].prio;
		int w = -1;
		for (int n = 0; n < 128; n++) {
			if (!L.monoOrder[n])
				continue;
			if (w < 0 || (prio == 0 && L.monoOrder[n] > L.monoOrder[w]) || (prio == 2 && n > w))
				w = n;  // LAST: the latest; HIGH: the highest (LOW: the first found, the lowest)
		}
		return w;
	}
	/// (lot1512 ondebasse) Key `src` (engine's note `t`) on the one voice of layer `l`.
	void monoPlay(int l, int src, int t, int velocity) {
		Layer& L = layer[l];
		const LayerSettings& s = sound.layer[l];
		const bool overlap = L.monoT >= 0;
		const bool glides = layerGlides(l);
		const float pitchNow = overlap ? static_cast<float>(L.monoT) + L.glideNow : L.lastPitch;
		if (overlap && L.monoSrc >= 0)
			L.sent[L.monoSrc] = -1;
		if (s.voice == 2 && overlap && glides && std::abs(t - L.monoT) <= 24) {
			// LEGATO: the note held goes on, its pitch moves (no new attack).
			L.glideTo = static_cast<float>(t - L.monoT);
			if (s.glide <= 0.f)
				L.glideNow = L.glideTo;
		}
		else {
			if (s.voice == 2 && overlap && !glides) {
				// LEGATO on a replica: the new note before the old one ends.
				hostA(l).noteOn(t, velocity);
				if (Host* b = hostB(l))
					b->noteOn(t, velocity);
				if (t != L.monoT) {
					hostA(l).noteOff(L.monoT);
					if (Host* b = hostB(l))
						b->noteOff(L.monoT);
				}
			}
			else {
				if (overlap) {
					hostA(l).noteOff(L.monoT);
					if (Host* b = hostB(l))
						b->noteOff(L.monoT);
				}
				hostA(l).noteOn(t, velocity);
				if (Host* b = hostB(l))
					b->noteOn(t, velocity);
			}
			const bool slide = glides && s.glide > 0.f && pitchNow >= 0.f && (!s.glideLegato || overlap) && std::fabs(pitchNow - static_cast<float>(t)) <= 24.f;
			L.glideNow = slide ? pitchNow - static_cast<float>(t) : 0.f;
			L.glideTo = 0.f;
			L.monoT = t;
			L.shape.strike(velocity);  // (29/12)
		}
		L.monoSrc = src;
		L.keyNote = L.monoT;  // (lot2012 filtres2) KEYTRK
		L.sent[src] = static_cast<int8_t>(L.monoT);
		L.sentVel[src] = static_cast<uint8_t>(velocity);
		L.pressDirty = true;
		applyBend(l, false);
	}
	void monoOn(int l, int note, int velocity) {
		Layer& L = layer[l];
		const int t = layerNote(l, note);
		if (t < 0)
			return;
		L.monoOrder[note] = ++L.monoCount;
		L.monoVel[note] = static_cast<uint8_t>(velocity);
		if (monoWinner(l) == note)
			monoPlay(l, note, t, velocity);
	}
	void monoOff(int l, int note) {
		Layer& L = layer[l];
		if (!L.monoOrder[note])
			return;
		L.monoOrder[note] = 0;
		if (note != L.monoSrc)
			return;
		const int w = monoWinner(l);
		const int t = w >= 0 ? layerNote(l, w) : -1;
		if (t >= 0) {
			monoPlay(l, w, t, L.monoVel[w] ? L.monoVel[w] : 100);  // back to a key still held
			return;
		}
		if (L.monoT >= 0) {
			hostA(l).noteOff(L.monoT);
			if (Host* b = hostB(l))
				b->noteOff(L.monoT);
			L.lastPitch = static_cast<float>(L.monoT) + L.glideNow;
		}
		L.sent[note] = -1;
		L.monoSrc = L.monoT = -1;
		L.pressDirty = true;
	}
	void monoForget(int l) {
		Layer& L = layer[l];
		std::memset(L.monoOrder, 0, sizeof(L.monoOrder));
		L.monoSrc = L.monoT = -1;
		L.glideNow = L.glideTo = 0.f;
	}
	/// (lot1512 ondebasse) VOICES turned while notes play: what the layer holds let go first.
	void setVoice(int l, int v) {
		v = v < 0 ? 0 : (v > 2 ? 2 : v);
		if (v == sound.layer[l].voice)
			return;
		silenceLayer(l);
		sound.layer[l].voice = v;
	}
	/// (lot1512 ondebasse) The glide of the layers in MONO / LEGATO, every 16 samples.
	void monoGlideStep(int samples) {
		for (int l = 0; l < kLayers; l++) {
			Layer& L = layer[l];
			if (L.glideNow == L.glideTo)
				continue;
			const float secs = sound.layer[l].glide;
			if (secs <= 0.f)
				L.glideNow = L.glideTo;
			else {
				const float k = 1.f - std::exp(-static_cast<float>(samples) / (secs / 3.f * sampleRate));
				L.glideNow += (L.glideTo - L.glideNow) * k;
				if (std::fabs(L.glideTo - L.glideNow) < 1e-3f)
					L.glideNow = L.glideTo;
			}
		}
	}

	void layerOn(int l, int note, int velocity) {
		Layer& L = layer[l];
		L.heardNotes++;  // (FIX2) drawWatch
		if (sound.layer[l].voice != 0) {  // (lot1512 ondebasse) MONO / LEGATO
			monoOn(l, note, velocity);
			return;
		}
		const LayerSettings& s = sound.layer[l];
		int t = note + 12 * modInt(s.octave, modOct[l], -3, 3) + modInt(s.transpose, modSemi[l], -12, 12);
		if (t < 0 || t > 127)
			return;
		L.sent[note] = static_cast<int8_t>(t);
		L.sentVel[note] = static_cast<uint8_t>(velocity);
		L.keyNote = t;  // (lot2012 filtres2) KEYTRK
		L.shape.strike(velocity);  // (29/12)
		hostA(l).noteOn(t, velocity);
		if (Host* b = hostB(l))
			b->noteOn(t, velocity);
		L.pressDirty = true;
	}
	void layerOff(int l, int note) {
		Layer& L = layer[l];
		// (lot1512 ondebasse) MONO / LEGATO; a note given in POLY (VOICES turned by a
		// scene, an Undo while it was held) ends as it was given.
		if (sound.layer[l].voice != 0 && (L.monoOrder[note] || L.sent[note] < 0)) {
			monoOff(l, note);
			return;
		}
		if (L.monoOrder[note] || note == L.monoSrc) {  // a key of MONO let go in POLY
			L.monoOrder[note] = 0;
			if (note == L.monoSrc)
				L.monoSrc = L.monoT = -1;
		}
		int t = L.sent[note];
		if (t < 0)
			return;
		L.sent[note] = -1;
		hostA(l).noteOff(t);
		if (Host* b = hostB(l))
			b->noteOff(t);
		L.pressDirty = true;
	}
	/// (FIX2) HUMAN: the next notes held back `ticks` of Core's tick (StrumQueue::late).
	void sinkLate(float ticks) override {
		float spt = sampleRate * 60.f / ((bpm > 20.f ? bpm : 20.f) * static_cast<float>(core::kPPQN));
		strumQ.late = ticks > 0.f ? static_cast<int32_t>(ticks * spt + 0.5f) : 0;
	}
	// The router: after the arpeggiator and the sequencer.
	void sinkOn(int note, int velocity) override {
		dryParked = false;
		if (note < 0 || note > 127)
			return;
		if (notesOff) {  // (corr2 melodie, M1) muted: no new note
			behindVel[note] = static_cast<uint8_t>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity));
			behindAny = true;
			return;
		}
		if (strumQ.take(sound.strum, note, velocity, 0))  // (SONS4) STRUM
			return;
		hushing = false;  // (final) after ALL OFF, the next note brings the output back
		firstNote();
		uint8_t m = routeOf(note, velocity);
		if (refs[note]++ > 0) {  // (corr3) a line holds it on the other sound: the ones that lack it, as sinkOnMask
			aims[note] = static_cast<uint8_t>(aims[note] | kAimHand);
			const uint8_t add = static_cast<uint8_t>(m & ~route[note]);
			for (int l = 0; l < kLayers; l++)
				if (add & (1u << l))
					layerOn(l, note, velocity);
			route[note] = static_cast<uint8_t>(route[note] | add);
			return;
		}
		notesOn++;
		lastNote = note;
		lastVel = velocity;
		velOf[note] = static_cast<uint8_t>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity));
		aims[note] = kAimHand;
		route[note] = m;
		for (int l = 0; l < kLayers; l++)
			if (m & (1u << l))
				layerOn(l, note, velocity);
	}
	/// A note of a line (LineSink): to the layers of `mask` that are heard. A
	/// note sounding already (the hand, the other line) gets the layers it lacked.
	/// (lot1512 liste) `mel`: from SON 1's MELODY line (CH+MEL), told apart in the strum's queue.
	void sinkOnMask(int note, int velocity, uint8_t mask, bool mel = false) {
		if (note < 0 || note > 127)
			return;
		if (notesOff) {  // (corr2 melodie, M1) muted: no new note
			behindVel[note] = static_cast<uint8_t>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity));
			behindAny = true;
			return;
		}
		if (mask != 0 && strumQ.take(sound.strum, note, velocity, mask, mel))  // (SONS4) STRUM
			return;
		hushing = false;  // (final) ALL OFF ends with a note
		if (mask != 0)
			firstNote();
		uint8_t m = 0;
		for (int l = 0; l < kLayers; l++)
			if ((mask & (1u << l)) && heard(l))
				m = static_cast<uint8_t>(m | (1u << l));
		if (refs[note]++ > 0) {
			aims[note] = static_cast<uint8_t>(aims[note] | mask);
			uint8_t add = static_cast<uint8_t>(m & ~route[note]);
			for (int l = 0; l < kLayers; l++)
				if (add & (1u << l))
					layerOn(l, note, velocity);
			route[note] = static_cast<uint8_t>(route[note] | add);
			return;
		}
		notesOn++;
		lastNote = note;
		lastVel = velocity;
		velOf[note] = static_cast<uint8_t>(velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity));
		aims[note] = mask;
		route[note] = m;
		for (int l = 0; l < kLayers; l++)
			if (m & (1u << l))
				layerOn(l, note, velocity);
	}
	void sinkOff(int note) override { sinkOffFrom(note, false); }
	/// (lot1512 liste) A note let go; `mel`: by SON 1's MELODY line. The same note held by
	/// the chords and the melody (refs 2) sounds on until both let it go.
	void sinkOffFrom(int note, bool mel) {
		if (note >= 0 && note <= 127 && strumQ.cancel(note, mel))  // (SONS4) let go before it sounded
			return;
		if (note < 0 || note > 127 || refs[note] == 0)
			return;
		if (--refs[note] > 0)
			return;
		if (notesOn > 0)
			notesOn--;
		for (int l = 0; l < kLayers; l++)
			if (route[note] & (1u << l))
				layerOff(l, note);
		route[note] = 0;
	}
	/// A note played (a pad, the clip-on, a loop): through the arpeggiator when
	/// it is on, into the sequencer when it records. `tick`: Core's.
	/// A note of a link (a Chords, a CHANT next door): played as the pads'
	/// (velocity kept), and not published as CANOPEE's harmony.
	/// (ultime) `fromSeq`: a note of a sequencer next door (CHANT's melody lane):
	/// with ARP<LINK off it goes past the arpeggio, the split's hand and Record.
	void playLinked(int note, int velocity, bool running, int64_t tick, bool fromSeq = false) {
		if (note < 0 || note > 127)
			return;
		linkHeld[note]++;
		if (linkDirect || (fromSeq && !arpLink)) {
			// (final) Past the arpeggio and Record, to the sound aimed at.
			velocity = velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity);
			linkDirectHeld[note]++;
			if (linkSon < 0)
				sinkOn(note, velocity);
			else
				sinkOnMask(note, velocity, static_cast<uint8_t>(1u << sonLayer(linkSon)));
			return;
		}
		play(note, velocity, running, tick);
	}
	void stopLinked(int note, bool running) {
		if (note < 0 || note > 127 || linkHeld[note] == 0)
			return;
		linkHeld[note]--;
		if (linkDirectHeld[note] > 0) {
			linkDirectHeld[note]--;
			sinkOff(note);
			return;
		}
		stop(note, running);
	}
	// --- (final) the entry of a CHANT next door (its call at the merge) -----------------
	// By default (-1, false) nothing changes: its notes are the pads' (through
	// the arpeggio, the split and Record) and its twin tabs turn the sound
	// edited (In / Out). setLinkEntry(son, direct):
	//   son     0 = SON 1, 1 = SON 2: the twin tabs (and their locks) turn that
	//           sound, whatever In / Out edits; with `direct`, the notes go to
	//           that sound alone (SON 2 of a MORPH is UPPER's B: UPPER);
	//   direct  the notes go past the arpeggio and Record of CANOPEE (straight
	//           to the router: both sounds as COMBINE has them when son = -1).
	// Not saved (the caller says it again; a CHANT that goes away: -1, false).
	int linkSon = -1;
	bool linkDirect = false;
	/// (ultime) ARP<LINK (PAS ARP, encoder 7): the notes of a CHANT next door go
	/// through the arpeggio, the split and Record as the pads' (ON: a patch of
	/// before, key "arpLink" absent) or straight to the sounds (OFF: a new CANOPEE).
	bool arpLink = true;
	uint8_t linkDirectHeld[128] = {};
	void setLinkEntry(int son, bool direct) {
		linkSon = son < 0 || son > 1 ? -1 : son;
		linkDirect = direct;
	}
	/// The layer the twin tabs of a link turn: the sound aimed at, or the one edited.
	int linkLayer() const { return linkSon >= 0 ? sonLayer(linkSon) : focus; }
	/// The bend of the notes of a link, in semitones (not rounded): the benders
	/// of the engines that play, over two semitones each way (their usual range).
	static constexpr float kLinkBendRange = 2.f;
	void bend(float semis) {
		if (semis == linkBend)
			return;
		linkBend = semis;
		for (int l = 0; l < kLayers; l++)
			applyBend(l, true);
	}
	/// (2026-11-05) The bend each layer's engines are at: the link's and the
	/// sound's Fine (cents, a lock or a MOD jack over it), through the bender of
	/// the engine (the Solina and the PS-3100 have none: Fine does nothing there).
	/// `force`: sent even when it did not change (the strip's bender let go).
	float bentAt[kLayers] = {};
	float bentGlide[kLayers] = {};  // (lot1512 ondebasse) the glide the engines were last sent
	int bentA[kLayers] = {-1, -1}, bentB[kLayers] = {-1, -1};
	float finePlayed(int l) const {
		float f = sound.layer[l].fine;
		if (fxLockMask[l] & (1u << kFxFine))
			f = fxLockValue[l][kFxFine];
		if (modFxMask[l] & (1u << kFxFine))
			f += modFx[l][kFxFine];
		return f < -50.f ? -50.f : (f > 50.f ? 50.f : f);
	}
	void applyBend(int l, bool force) {
		// (lot1512 sounddesign) + the pitch envelope of MOD:PITCH (0 at rest: as before), within the benders' +-2 st
		const float pe = mod.penvSemisNow();
		float want = pe == 0.f ? (linkBend + 0.01f * finePlayed(l)) / kLinkBendRange : (linkBend + 0.01f * finePlayed(l) + pe) / kLinkBendRange;
		int ea = sound.a[l].engine;
		int eb = otherEngineB(l) ? sound.b[l].engine : -1;
		if (layer[l].glideNow != 0.f || bentGlide[l] != 0.f) {
			// (lot1512 ondebasse) GLIDE / LEGATO of a sound in MONO: on the bend of the
			// engines of the house, over the link's and Fine (as far as they went).
			const float g = layer[l].glideNow;
			if (!force && want == bentAt[l] && g == bentGlide[l] && ea == bentA[l] && eb == bentB[l])
				return;
			bentAt[l] = want;
			bentGlide[l] = g;
			bentA[l] = ea;
			bentB[l] = eb;
			auto send = [&](Host& h) {
				const float reach = h.linkReach();
				const float a = want < -reach ? -reach : (want > reach ? reach : want);
				h.bendSet(h.glides() ? a + g / kLinkBendRange : a);
			};
			send(hostA(l));
			if (Host* b = hostB(l))
				send(*b);
			return;
		}
		if (!force && want == bentAt[l] && ea == bentA[l] && eb == bentB[l])
			return;
		bool was = bentAt[l] != 0.f;
		bentAt[l] = want;
		bentA[l] = ea;
		bentB[l] = eb;
		if (!force && want == 0.f && !was)
			return;  // nothing bent, nothing to bend (an engine changed with no Fine: as before)
		hostA(l).bendSet(want);
		if (Host* b = hostB(l))
			b->bendSet(want);
	}
	/// The notes of a link (a Chords, a CHANT, a ROSEE next door: the module's
	/// takeNotes), every sample: keys as the pads' with their velocity, the bend
	/// of the channel that bends most (not rounded: a vibrato or a glide is no
	/// new note), the pressure of each key (core::NoteKeys::feedExpressive).
	core::NoteKeys linkKeys;
	int linkNote[core::kLinkVoices] = {};
	float linkBends[core::kLinkVoices] = {};
	/// (ultime) `seqChannels`: the first channels of the frame are a sequencer's
	/// (CHANT's melody lane, core::mergeLanes puts it first), 0 = none.
	void takeLink(bool driven, const core::NoteFrame& f, bool running, int64_t tick, int seqChannels = 0) {
		linkKeys.feedExpressive(
			driven, f,
			[&](int ch, int n, float vel) {
				int v = vel > 0.f ? static_cast<int>(std::lround(vel * 127.f)) : 100;
				v = v < 1 ? 1 : (v > 127 ? 127 : v);
				linkNote[ch] = 60 + n;
				linkBends[ch] = 0.f;
				playLinked(60 + n, v, running, tick, ch < seqChannels);
			},
			[&](int ch, int n) {
				linkBends[ch] = 0.f;
				stopLinked(60 + n, running);
			},
			[&](int ch, float semis) { linkBends[ch] = semis; },
			[&](int ch, float amount) { setPressure(linkNote[ch], amount); });
		float most = 0.f;
		for (int ch = 0; ch < core::kLinkVoices; ch++)
			if (std::fabs(linkBends[ch]) > std::fabs(most))
				most = linkBends[ch];
		if (driven || linkBend != 0.f)
			bend(driven ? most : 0.f);
	}
	/// The chord it plays now, for the harmony bus (CHANT follows it).
	core::HarmonyFrame harmony() const {
		float volts[16] = {};
		int n = chordVolts(volts, 16);
		// (corr3) Asked at each sample: the roots are looked for when the notes, the step
		// or the line change (and every 64 samples: a step edited while it plays).
		bool same = n == toldCount;
		for (int i = 0; i < n && same; i++)
			same = volts[i] == toldVolts[i];
		if (!same) {
			told = core::chordFrame(volts, n);  // (lot 0812B, A15) the true root, not the lowest note
			toldCount = n;
			for (int i = 0; i < n; i++)
				toldVolts[i] = volts[i];
		}
		if (!same || seq.at != toldAt || scene != toldScene || seq.length != toldLength || seq.playing != toldPlaying || ++toldWait >= 64) {
			toldAt = seq.at;
			toldScene = scene;
			toldLength = seq.length;
			toldPlaying = seq.playing;
			toldWait = 0;
			told.nextRootPc = nextRootPc(told.mask);  // (corr2 melodie, M20)
		}
		return told;
	}
	mutable core::HarmonyFrame told;
	mutable float toldVolts[16] = {};
	mutable int toldCount = -1, toldAt = -1, toldScene = -1, toldLength = -1, toldWait = 0;
	mutable bool toldPlaying = false;
	/// (corr2 melodie, M20, contract 4) The root of the next chord of the sequence that plays
	/// (the first step after the one playing whose chord, two notes or more, is not `now`):
	/// what a bass of the rack can lean to a bar ahead. -1: not playing, no chords written.
	/// The same chord all along: its own root (known).
	int nextRootPc(uint16_t now) const {
		if (!seq.playing || seq.at < 0 || seq.length <= 0)
			return -1;
		int sameRoot = -1;
		for (int k = 1; k <= seq.length; k++) {
			const Seq::Step& s = seq.step[(seq.at + k) % seq.length];
			if (s.count < 2)
				continue;
			uint16_t m = 0;
			int low = 128;
			for (int j = 0; j < s.count && j < Seq::kNotes; j++)
				if (s.note[j] >= 0) {
					m = static_cast<uint16_t>(m | (1u << (s.note[j] % 12)));
					low = s.note[j] < low ? s.note[j] : low;
				}
			if (!m || low > 127)
				continue;
			if (m != (now & 0xFFFu))
				return core::rootOfMask(m, low % 12);
			if (sameRoot < 0)
				sameRoot = core::rootOfMask(m, low % 12);
		}
		return sameRoot;
	}
	/// The notes CANOPEE plays as a chord, for CHANT (core::HarmonyFrame::fromPitches):
	/// what the hand holds (the pads, the cable; not a link's) and what the
	/// sequence plays, in volts (0 V = C4). Returns how many.
	int chordVolts(float* volts, int room) const {
		int n = 0;
		bool seen[128] = {};
		for (int note = 0; note < 128 && n < room; note++)
			if (held[note] > linkHeld[note]) {
				seen[note] = true;
				volts[n++] = static_cast<float>(note - 60) / 12.f;
			}
		for (int i = 0; i < seq.soundingCount && n < room; i++) {
			int note = seq.sounding[i];
			if (note >= 0 && note < 128 && !seen[note]) {
				seen[note] = true;
				volts[n++] = static_cast<float>(note - 60) / 12.f;
			}
		}
		return n;
	}
	void play(int note, int velocity, bool running, int64_t tick) {
		if (note < 0 || note > 127)
			return;
		velocity = velocity < 1 ? 1 : (velocity > 127 ? 127 : velocity);
		arpParked = false;
		if (held[note]++ == 0)
			heldVel[note] = static_cast<uint8_t>(velocity);
		// (lot 2012, record) The pads of an old note loop of Core are not written
		// (the loop plays them already); clock stopped, only Clip step-records.
		if (!recordMute && (running || recStepOk)) {
			Seq& line = editLine();
			line.recSlides = sound.layer[focus].voice != 0;  // (lot2012 canopee2) MONO / LEGATO: a legato take writes slides
			line.recordOn(note, velocity, running, tick);
			if (running && line.record && !seq.playing)
				seq.playing = true;  // a take is heard from its second round on, as steps written by hand
		}
		if (arp.on)
			arp.press(note, velocity);
		else
			sinkOn(note, velocity);
	}
	void stop(int note, bool running) {
		if (note < 0 || note > 127 || held[note] == 0)
			return;
		held[note]--;
		if (held[note] == 0 && running && !recordMute && seq.record)
			editLine().recordRelease(note, seq.lastTick);  // (lot 2012, record) its length
		if (held[note] == 0 && rollOff[note]) {
			rollOff[note] = false;  // the roll had let it go already
			if (!arp.on) {
				editLine().recordOff(running);
				setPressure(note, 0.f);
				return;
			}
		}
		editLine().recordOff(running);
		if (parked[note] > held[note])
			--parked[note];
		else if (arp.on)
			arp.release(note);
		else
			sinkOff(note);
		if (held[note] == 0)
			setPressure(note, 0.f);
	}
	/// The arpeggiator on or off: what the hand holds goes on, the other way.
	void setArp(bool on) {
		if (arp.on == on)
			return;
		for (auto& n : parked) n = 0;
		arpParked = false;
		if (on) {
			for (int n = 0; n < 128; n++)
				for (int k = held[n]; k > 0; k--)
					sinkOff(n);
			arp.on = true;
			arp.clear();
			for (int n = 0; n < 128; n++)
				if (held[n])
					arp.press(n, heldVel[n]);
		}
		else {
			arp.stop(*this);
			arp.on = false;
			arp.clear();
			for (int n = 0; n < 128; n++)
				for (int k = held[n]; k > 0; k--)
					sinkOn(n, heldVel[n]);
		}
	}
	/// Everything let go: the hand, the arpeggio, the sequence.
	void allNotesOff() {
		std::memset(behindVel, 0, sizeof(behindVel));  // (lot6)
		behindAny = false;
		strumQ.clear();  // (SONS4)
		arp.stop(*this);
		arp.clear();
		seq.stop(*this);
		seqLo.stop(loSink);
		seqMel.stop(melSink);  // (lot1512 liste)
		std::memset(held, 0, sizeof(held));
		std::memset(parked, 0, sizeof(parked));
		std::memset(rollOff, 0, sizeof(rollOff));  // (corr3) the roll has let nothing go
		std::memset(linkHeld, 0, sizeof(linkHeld));
		std::memset(linkDirectHeld, 0, sizeof(linkDirectHeld));  // (final)
		for (int n = 0; n < 128; n++) {
			while (refs[n] > 0)
				sinkOff(n);
			pressure[n] = 0.f;
		}
		channelPressure = 0.f;
	}

	// --- pressure ---------------------------------------------------------------------
	void setPressure(int note, float p) {
		if (note < 0 || note > 127)
			return;
		pressure[note] = p < 0.f ? 0.f : (p > 1.f ? 1.f : p);
		for (Layer& L : layer)
			L.pressDirty = true;
	}
	/// Channel pressure (the fallback): every note held.
	void setChannelPressure(float p) {
		channelPressure = p < 0.f ? 0.f : (p > 1.f ? 1.f : p);
		for (Layer& L : layer)
			L.pressDirty = true;
	}
	void buildPressure(int l) {
		Layer& L = layer[l];
		if (!L.pressDirty)
			return;
		L.pressDirty = false;
		std::memset(L.press.note, 0, sizeof(L.press.note));
		float most = channelPressure;
		for (int n = 0; n < 128; n++) {
			if (L.sent[n] < 0)
				continue;
			float p = pressure[n] > channelPressure ? pressure[n] : channelPressure;
			L.press.note[static_cast<int>(L.sent[n])] = p;
			most = p > most ? p : most;
		}
		// Notes of the arpeggio or the sequence are not the pads': the hardest
		// pad held still presses them.
		for (int n = 0; n < 128; n++)
			if (held[n] && pressure[n] > most)
				most = pressure[n];
		L.press.most = most;
	}

	// --- clock ---------------------------------------------------------------------------
	// RATE (core/Rate.hpp): CANOPEE's own time, Core's at one of the eight rates
	// of its tempo. The arpeggiator, the sequence, the roll and the engines it
	// hosts count its ticks; a scene still lands on Core's bar, with its RATE.
	core::RateClock rateClock;
	int rateKnob = core::RATE_NORMAL;  // what the RATE control asks for (the module's RATE param)
	/// A tick of Core's clock (24 ppqn), while it runs.
	void onTick(int64_t tick, const Context& c) {
		if (c.scale)
			followKey(c.root, static_cast<int>(c.scale - &theory::mood(0)));  // (lot 0812B, C3)
		// Out of a silence on the bar (2026-11-02): with its scene, or as it was.
		if (wakeTo >= 0 && core::meter::isBarLine(tick)) {
			int w = wakeTo;
			wakeTo = -1;
			resting = false;
			if (w < kScenes)
				launchSceneOnBar(w, tick, c);
		}
		// A scene waiting for the bar takes it, before the bar is played.
		if (sceneQueued >= 0 && core::meter::isBarLine(tick)) {
			bool quiet = queuedQuiet;  // (2026-11-05) a reload: its entry of Undo is kept
			queuedQuiet = false;
			launchSceneOnBar(sceneQueued, tick, c, !quiet);
		}
		// The chain (2026-11-04): no sequence playing, a pass is a bar of Core.
		if (!seq.playing && core::meter::isBarLine(tick)) {
			int n = chainEdge();
			if (n >= 0)
				launchSceneOnBar(n, tick, c, false);  // (2026-11-04) no entry of Undo
		}
		rateClock.ask(rateKnob, c.running);
		rateClock.onCoreTick(tick, [&](int64_t t) { machineTick(t, c); });
	}
	/// Scene `i` from the bar line `tick` of Core (its own wait, or Session's
	/// EVERYBODY ON THE BAR): its RATE, CANOPEE's clock starting a bar there.
	void launchSceneOnBar(int i, int64_t tick, const Context& c, bool kept = true) {
		if (!sceneUsed(i)) {
			if (i >= 0 && i < kScenes)
				resting = false;  // an empty scene of Session ends a silence: as it was (2026-11-02)
			return;
		}
		if (scenes[i].rate >= 0)
			rateKnob = scenes[i].rate;
		rateClock.ask(rateKnob, c.running);
		rateClock.realign(tick, [&](int64_t t) { machineTick(t, c); });
		launchScene(i, kept);
	}
	/// The tick of CANOPEE's own time last played (Core's at NORMAL), for Record.
	int64_t machineNow(int64_t coreTick) const { return rateClock.now() >= 0 ? rateClock.now() : coreTick; }
	/// (2026-12-10) Called at the first tick of each round of the sequence (its
	/// length at its Step, in CANOPEE's own time), before that step plays: the
	/// surface's auto-MUTATE. A plain pointer: nothing allocated, null = none.
	void (*roundHook)(void* arg, int64_t tick, int64_t span) = nullptr;
	void* roundHookArg = nullptr;
	/// A tick of CANOPEE's own time.
	void machineTick(int64_t tick, const Context& c) {
		lockTickS.tick();  // (lot 0812F, glisse) how long a tick lasts
		arp.swing = seq.swing = seqLo.swing = seqMel.swing = c.swing;  // (final) Core's swing on the arpeggio and the sequence
		seq.swingMax = seqLo.swingMax = seqMel.swingMax = masterOut;  // (corr2 melodie, M14) a new module (its "masterOut"): the larger, not the sum
		rollTick(tick);
		// The chain (2026-11-04): the sequence playing, a pass is one round of
		// it (its length at its Step, in CANOPEE's own time); the next scene
		// comes in on that tick, before its first step plays.
		if (!resting && seq.playing) {
			int64_t span = static_cast<int64_t>(seq.stepTicks()) * seq.len();
			// (2026-11-04) Whole rounds only: a scene come in mid-round does not
			// count its first, partial one (Times = Times whole rounds).
			if (tick < chainFrom)
				chainFrom = tick;  // the transport back to its start
			if (span > 0 && tick >= 0 && Seq::meterTick(tick) % span == 0 && (chainFresh || tick - chainFrom >= span)) {
				int n = chainEdge();
				if (n >= 0)
					launchScene(n, false);  // (2026-11-04) no entry of Undo
			}
		}
		if (chainFresh)
			chainFrom = tick;
		chainFresh = false;
		// (2026-12-10) A round of the sequence starts: the surface's auto-MUTATE
		// counts it (and may vary the line before its first step plays).
		if (!resting && seq.playing && roundHook) {
			int64_t span = static_cast<int64_t>(seq.stepTicks()) * seq.len();
			if (span > 0 && tick >= 0 && Seq::meterTick(tick) % span == 0)  // (lot2012 mesure2b)
				roundHook(roundHookArg, tick, span);
		}
		if (!resting) {  // silent: the arpeggio and the sequence wait
			arp.onTick(tick, *this);
			seq.onTick(tick, seqSink());
			lowerTick(tick);
			melTick(tick);  // (lot1512 liste)
			if (behindAny && !notesOff && tick % machine::kTicksPerStep == 0)
				behindIn(tick);  // (lot6)
		}
		for (int l = 0; l < kLayers; l++) {
			if (!sound.layer[l].on)
				continue;
			hostA(l).tick(tick, c);
			if (Host* b = hostB(l))
				b->tick(tick, c);
		}
	}
	/// LOWER's line, on the sequence's tick: its step, gate and Play are the
	/// sequence's; no line of its own = its notes let go.
	void lowerTick(int64_t tick) {
		if (!lines.duo()) {
			if (seqLo.soundingCount > 0 || seqLo.lastPos >= 0)
				seqLo.stop(loSink);
			return;
		}
		seqLo.rate = seq.rate;
		seqLo.gate = seq.gate;
		seqLo.gateRef = seq.gateRef;  // (v10)
		seqLo.gateMod = seq.gateMod;
		if (seqLo.playing && !seq.playing)
			seqLo.stop(loSink);
		seqLo.playing = seq.playing;
		// (ultime) Track, column 7: SON 2's line muted goes on in time, unheard.
		if (loMute != loMuteWas) {
			seqLo.release(loMuteWas ? static_cast<NoteSink&>(muteSink) : static_cast<NoteSink&>(loSink));
			loMuteWas = loMute;
		}
		seqLo.onTick(tick, loMute ? static_cast<NoteSink&>(muteSink) : static_cast<NoteSink&>(loSink));
	}
	/// (lot1512 liste) SON 1's MELODY line (CH+MEL), on the sequence's tick, into SON 1's
	/// sound alone: its step, gate and Play are the sequence's; off = its notes let go.
	void melTick(int64_t tick) {
		if (!melTwo()) {
			if (seqMel.soundingCount > 0 || seqMel.lastPos >= 0)
				seqMel.stop(melSink);
			return;
		}
		seqMel.rate = seq.rate;
		seqMel.gate = seq.gate;
		seqMel.gateRef = seq.gateRef;
		seqMel.gateMod = seq.gateMod;
		if (seqMel.playing && !seq.playing)
			seqMel.stop(melSink);
		seqMel.playing = seq.playing;
		seqMel.onTick(tick, melSink);
	}
	/// (ultime) SON 2's line muted (Track, column 7; not saved: a live gesture).
	bool loMute = false, loMuteWas = false;
	struct MuteSink : NoteSink {
		void sinkOn(int, int) override {}
		void sinkOff(int) override {}
	} muteSink;
	void onTransportReset() {
		chainStart(scene);
		rateClock.stop();
		arp.stop(*this);
		seq.stop(*this);
		seqLo.stop(loSink);
		seqMel.stop(melSink);  // (lot1512 liste)
		freeTick = 0;
		freePhase = 0.0;
		for (int l = 0; l < kLayers; l++) {
			hostA(l).transportReset();
			if (Host* b = hostB(l))
				b->transportReset();
		}
	}

	/// (corr3) At Stop, at PANIC (Host::hush).
	void hushHosts(bool all) {
		for (int l = 0; l < kLayers; l++) {
			hostA(l).hush(all);
			if (Host* b = hostB(l))
				b->hush(all);
		}
	}

	// --- audio ---------------------------------------------------------------------------
	/// A layer whose own jacks are cabled: out of (left, right). Set by the
	/// module before each sample; false = in the mix, as before.
	bool layerOut[kLayers] = {};
	core::SepFade sepFade[kLayers];  // (v1 coherence) a layer's own jacks: out of the mix over 4 ms
	/// One sample: (left, right) is the main output; each layer's own is in
	/// layer[l].outL / outR.
	bool engineFrozen = false;  // (freeze, 22/11) set by the module at each sample
	/// (v10) CANOPEE asleep at rest (process()): nothing over 8 mV (-62 dBFS) for
	/// 5 s; what is left (the hiss of the Juno's own chorus: 3 to 5 mV for ever, it
	/// is in her opening sound) fades out over the last second. A tail still
	/// falling is far under that after 4 s at -62 dBFS.
	static constexpr float kDozeFloor = 8e-3f, kDozeHold = 5.f, kDozeFade = 1.f;
	core::Doze doze = [] {
		core::Doze d;
		d.floor = kDozeFloor;
		d.holdSeconds = kDozeHold;
		return d;
	}();
	void process(const Context& c, float& left, float& right) {
		// Core stopped: the arpeggiator runs on CANOPÉE's own clock, at Core's tempo.
		if (c.running)
			rateClock.onSample(sampleRate, bpm, [&](int64_t t) { machineTick(t, c); });
		if (!c.running) {
			if (wasRunning) {
				seq.stop(*this);
				seqLo.stop(loSink);
				seqMel.stop(melSink);  // (lot1512 liste)
				arp.stop(*this);
				arpParked = true;
				dryParked = !core::exportRelease.load(std::memory_order_relaxed);
				if (!arp.on) for (int n = 0; n < 128; ++n) {
					parked[n] = rollOff[n] ? 0 : held[n];
					for (int k = 0; k < parked[n]; ++k) sinkOff(n);
				}
				hushHosts(false);
				chainStart(scene);  // the chain counts again from the next Play (2026-11-04)
			}
			rateClock.stop();
			rateClock.ask(rateKnob, false);
			if (wakeTo >= 0) {  // stopped: out of the silence at once
				int w = wakeTo;
				wakeTo = -1;
				resting = false;
				if (w < kScenes)
					launchScene(w);
			}
			freePhase += static_cast<double>(bpm) * core::rateSpeed(rateKnob) / 60.0 * 24.0 / static_cast<double>(sampleRate);
			arp.swing = c.swing;  // (final)
			while (freePhase >= 1.0) {
				freePhase -= 1.0;
				if (resting || arpParked)
					freeTick++;
				else
					arp.onTick(freeTick++, *this);
			}
		}
		if (!wasRunning && c.running) {
			arpParked = false;
			for (int n = 0; n < 128; ++n) {
				if (!arp.on) for (int k = 0; k < parked[n] && k < held[n]; ++k)
					sinkOn(n, heldVel[n]);
				parked[n] = 0;
			}
		}
		if (c.running) dryParked = false;
		transportGain = dryParked ? std::fmax(0.f, transportGain - 50.f / sampleRate) : std::fmin(1.f, transportGain + 50.f / sampleRate);
		wasRunning = c.running;
		lockTickS.sample();  // (lot 0812F, glisse)
		lockGlide.advance(1.0);
		// (SONS4) STRUM: the chord that came this sample, a voice at a time.
		strumQ.step(sound.strum, sampleRate, [this](int n, int v, uint8_t m) { m ? sinkOnMask(n, v, m) : sinkOn(n, v); });
		// The morph follows the strip (and the rack energy) in about 5 ms.
		float target = energy();
		if (morph != target) {
			float k = 1.f - std::exp(-1.f / (0.005f * sampleRate));
			morph += (target - morph) * k;
			if (std::fabs(target - morph) < 1e-4f)
				morph = target;
		}
		if (++syncCount >= 32) {
			syncCount = 0;
			syncAll();
		}
		if (++glideCount >= 16) {
			if (!c.running) {  // (corr3) the wave sequences, the trackers' arps: the tempo of the session, stopped too
				const float free = bpm * static_cast<float>(core::rateSpeed(rateKnob));
				for (int l = 0; l < kLayers; l++) {
					hostA(l).freeBpm = free;
					if (Host* b = hostB(l))
						b->freeBpm = free;
				}
			}
			structStep(16);
			glideCount = 0;
			glideStep(16);
			monoGlideStep(16);  // (lot1512 ondebasse) VOICES MONO / LEGATO
			for (int l = 0; l < kLayers; l++)
				applyMorph(l);  // (corr3) every 16 samples (it was every one), under the locks and the jacks
			if (transKind != 0 || transApplied || energyPlayed() != 0.f)
				transitionApply();
			// What the morph, a glide or a transition wrote over a lock: the lock again.
			if (lockDirty) {
				lockDirty = false;
				if (lockOn.count() > 0)
					locksBack();
			}
			if (lockGlide.on && !locksOff)
				lockGlideApply();  // (lot 0812F, glisse) the locks as they slide
			// The MOD jacks over what plays (the locks too).
			modPass();
			for (int l = 0; l < kLayers; l++)
				shapeStep(l, 16);  // (29/12)
			// (2026-11-05) Fine: the bend of each layer's engines.
			for (int l = 0; l < kLayers; l++)
				applyBend(l, false);
			// The inserts: what the sound says (an edit, a scene, an Undo), the
			// dose as a lock or a MOD jack plays it (2026-11-03).
			for (int l = 0; l < kLayers; l++) {
				const core::InsertState& want = sound.layer[l].ins;
				if ((fxLockMask[l] | modFxMask[l]) & (1u << kFxInsDose)) {
					float dose = fxPlayed(l, kFxInsDose);
					if (layer[l].ins.s.fx != want.fx || layer[l].ins.s.pos != want.pos || layer[l].ins.s.mix != dose ||
					    layer[l].ins.s.fx2 != want.fx2 || layer[l].ins.s.mix2 != want.mix2 || layer[l].ins.s.edit != want.edit ||  // (v2) SLOT B
					    std::memcmp(layer[l].ins.s.p, want.p, sizeof(want.p)) != 0) {
						layer[l].ins.s = want;
						layer[l].ins.s.mix = dose;
					}
				}
				else if (layer[l].ins.s != want || layer[l].ins.s.edit != want.edit)  // (v2) the slot shown too
					layer[l].ins.s = want;
				layer[l].ins.publish();
			}
		}
		undo.advance(1.f / sampleRate);
		// CUT: the hard drop of the last beat, with 2 ms edges.
		if (cutGain != cutWant) {
			float k = 1.f - std::exp(-1.f / (0.002f * sampleRate));
			cutGain += (cutWant - cutGain) * k;
			if (std::fabs(cutGain - cutWant) < 1e-5f)
				cutGain = cutWant;
		}
		left = right = 0.f;
		sendAL = sendAR = sendBL = sendBR = 0.f;
		sendCL = sendCR = sendDL = sendDR = 0.f;
		// (freeze, 22/11) FROZEN (core/MachineFreeze.hpp): the engines and the
		// effects not computed (the module plays its tape); the sequence, the
		// arpeggiator and the glides above go on.
		if (engineFrozen) {
			lastMixL = lastMixR = mixTail = 0.f;
			replaceMix = false;
			for (int l = 0; l < kLayers; l++)
				layer[l].outL = layer[l].outR = 0.f;
			return;
		}
		// (v10, v8 perf point 5) Asleep in silence (core/Doze.hpp): the clock
		// stopped, no key held, nothing measured, the output (and the sends)
		// under kDozeFloor for kDozeHold. In the owner's rack CANOPEE cost 10.6 % of
		// a core stopped (0.7 % in the host): what it gave out at rest stayed near
		// -92 dBFS rms (-81 peak), over the floor of the other machines. A key, the
		// clock, a probe every 0.1 s (a drone that starts by itself) wakes it.
		{
			const bool busy = c.running || gated(kUpper) > 0 || gated(kLower) > 0 || layer[kUpper].match.active || layer[kLower].match.active ||
			                  hushing || cutGain != cutWant || layer[kUpper].fx.emptying(sound.layer[kUpper].fx) ||
			                  layer[kLower].fx.emptying(sound.layer[kLower].fx);
			if (!doze.run(busy, 1.f / sampleRate)) {
				lastMixL = lastMixR = mixTail = 0.f;
				replaceMix = false;
				for (int l = 0; l < kLayers; l++)
					layer[l].outL = layer[l].outR = 0.f;
				return;
			}
		}
		// (corr2 melodie, M11) the output's Master glided (150 ms); 1 on a patch of before
		levelmatch::glide(masterNow, masterOut ? (master < 0.f ? 0.f : (master > kMasterMax ? kMasterMax : master)) : 1.f, sampleRate);
		const bool balanced = heard(kUpper) && heard(kLower) && combine() != CB_MORPH;
		for (int l = 0; l < kLayers; l++) {
			Layer& L = layer[l];
			const LayerSettings& s = sound.layer[l];
			Glide& gl = glide[l];
			float want = heard(l) ? 1.f : 0.f;
			bool crossing = gl.on && !gl.params;  // the glide sets the fade
			if (L.fade != want && !crossing) {
				L.fade += (want - L.fade) * (1.f - std::exp(-1.f / (0.004f * sampleRate)));
				if (std::fabs(L.fade - want) < 1e-5f) {
					L.fade = want;
					L.tailLeft = want == 0.f ? static_cast<int>(kDrainSeconds * sampleRate) : 0;
					L.tailQuiet = 0;
				}
			}
			// (final) The engines it left, ringing off unheard.
			if (L.drain[0] >= 0 || L.drain[1] >= 0)
				drainStep(l, c);
			// The engine a scene took away, fading out.
			float ol = 0.f, orr = 0.f;
			if (crossing && gl.outgoing >= 0) {
				Pressure none;
				hostOf(l, gl.outgoing).process(c, none, ol, orr);
				ol *= gl.outGain;
				orr *= gl.outGain;
			}
			const bool unheard = L.fade == 0.f && !(crossing && gl.outgoing >= 0);
			if (unheard && (L.tailLeft <= 0 || crossing || L.match.active || L.look.active || L.clipMatch.active || L.clipLift)) {
				L.outL = L.outR = 0.f;
				continue;
			}
			if (L.morphShown < 0.f)  // (corr3) moving, it is set with the glides
				applyMorph(l);
			buildPressure(l);
			float al = 0.f, ar = 0.f;
			hostA(l).process(c, L.press, al, ar);
			if (Host* b = hostB(l)) {
				float bl = 0.f, br = 0.f;
				b->process(c, L.press, bl, br);
				if (morph > 0.f) {
					float ga = std::cos(morph * 1.5707963f), gb = std::sin(morph * 1.5707963f);
					if (morph >= 1.f) {
						ga = 0.f;
						gb = 1.f;
					}
					al = ga * al + gb * bl;
					ar = ga * ar + gb * br;
				}
			}
			// (r2, son.md S1) The trim of a sound DRAW drew: measured as it plays
			// (LevelMatch), then the sound's own. 1 (every sound of before): untouched.
			if (L.match.active) {
				// (v10, pass 2) With the cut of the resonance in: it comes after the trim,
				// up to -14 dB, and the sounds with a high Reso (A27, Gospel Full) landed
				// that much under the others, the match thinking them right.
				const float preset = clipOn(l) ? 1.f : s.postTrim;  // (corrfiltres, S5) what GEN gave a thin filter
				const float fg = (s.lfModel != 0.f ? L.filtGain() : 1.f) * preset;  // (corrfiltres, M1) the last samples' (the filter is after)
				bool done = L.match.feed(al * L.resoGain * fg, ar * L.resoGain * fg);
				if (L.roof > 0.f && L.match.want > L.roof)  // (2026-12-26)
					L.match.want = L.roof;
				sound.layer[l].trim = L.match.want;
				if (done && !L.clipLift && L.match.blocks > 0) {  // (corrfiltres, S5)
					const float lost = fg / preset;
					if (s.lfModel != 0.f && (lost < 0.7f || preset != 1.f) && !clipOn(l)) {
						const float post = std::fmax(1.f, std::fmin(1.f / lost, kPostTrimMax));
						sound.layer[l].postTrim = post;
						sound.layer[l].trim = L.match.want * preset / post;
						L.roof *= preset / post;
						L.shift = L.trimNow * L.postNow;
					}
					L.looks = 0;
					lookStart(l);
				}
				if (L.clipEarly && L.clipLift && !done && L.match.blocks != L.earlyBlocks)
					clipEarlyStep(l);  // (lot1512 niveaux, M9)
				if (done && L.clipLift) {
					if (L.clipEarly)
						clipEarlyLand(l);
					else
						clipLiftLand(l);
				}
			}
			else if (L.look.active)
{
				const float fg = L.resoGain * s.postTrim * (s.lfModel != 0.f ? L.filtGain() : 1.f);
				lookFeed(l, al * fg, ar * fg);
			}
			// (lot2012 niveaux3) A GEN's first blocks heard in 40 ms (the first note), then 150 ms.
			// (lot2012 premiere) The level a render found (firstSeed: the blocks it gave the match) lands in
			// 10 ms when the first note had begun (the start of its attack); the first blocks of its own in 40.
			levelmatch::glide(L.trimNow, sound.layer[l].trim, sampleRate,
			                  L.firstFast && L.match.blocks == L.firstSeed ? 0.01f
			                  : L.match.active && L.match.quick && L.match.blocks <= 2 + L.firstSeed ? 0.04f : 0.15f);
			if (L.shift > 0.f) {  // (corrfiltres, S5)
				L.trimNow = L.shift / L.postNow;
				if (std::fabs(L.postNow - sound.layer[l].postTrim) < 0.01f * L.postNow)
					L.shift = 0.f;
			}
			if (L.trimNow != 1.f) {
				al *= L.trimNow;
				ar *= L.trimNow;
			}
			// (lot2012 niveaux3) The crests of a sound lifted to its level held at kLayerCrest:
			// at once down, back over 80 ms (envRelease). Not before a CLIP (its drive is the
			// sound). Under kLayerCrest exactly nothing (crestG stays 1). With the cut of the
			// resonance in, as the match hears it.
			{
				const float a = std::fmax(std::fabs(al), std::fabs(ar)) * L.resoGain;
				if (a * L.crestG > kLayerCrest && !clipOn(l))
					L.crestG = kLayerCrest / a;
				else if (L.crestG != 1.f) {
					L.crestG += (1.f - L.crestG) * envRelease;
					if (L.crestG > 0.99999f)
						L.crestG = 1.f;
				}
				if (L.crestG != 1.f) {
					al *= L.crestG;
					ar *= L.crestG;
				}
			}
			if (L.recentOn)  // (lot2012 niveaux2) a meter: the sound is not touched
				L.recent.feed(al * L.resoGain, ar * L.resoGain);
			// (crash test, 17/11) The structure's gains: the chord (beyond four notes,
			// -1.5 dB each time the notes double: nine notes on two sounds reached
			// 26 V into the guard) and the resonance (the common Reso at its top
			// lifted a sound by +14 to +18 dB). 1 below both: untouched.
			if (L.structGain != 1.f) {
				al *= L.structGain;
				ar *= L.structGain;
			}
			// The DC of the engines out (Sync Morph left 0.5 V of it), before the
			// insert, the level and the effects.
			if (!structOff) {
				const float dc = 2.f * 3.14159265f * kDcHz / sampleRate;
				L.dcL += (al - L.dcL) * dc;
				L.dcR += (ar - L.dcR) * dc;
				if (!std::isfinite(L.dcL) || !std::isfinite(L.dcR))
					L.dcL = L.dcR = 0.f;
				al -= L.dcL;
				ar -= L.dcR;
			}
			if (L.declickArm) {  // (FIX2) a sound loaded: the step it made, carried away
				L.declickArm = false;
				L.dkOffL = L.dkLastL - al;
				L.dkOffR = L.dkLastR - ar;
			}
			if (L.dkOffL != 0.f || L.dkOffR != 0.f) {
				al += L.dkOffL;
				ar += L.dkOffR;
				const float k = 1.f - 500.f / sampleRate;  // 2 ms
				L.dkOffL *= k;
				L.dkOffR *= k;
				if (std::fabs(L.dkOffL) + std::fabs(L.dkOffR) < 1e-6f || !std::isfinite(L.dkOffL + L.dkOffR))
					L.dkOffL = L.dkOffR = 0.f;
			}
			L.dkLastL = al;
			L.dkLastR = ar;
			if (L.heardN < 0x7FFFFFFFu) {  // (FIX2) drawWatch
				L.heardSum += 0.5 * (static_cast<double>(al) * al + static_cast<double>(ar) * ar);
				L.heardN++;
			}
			L.shape.driven(0, al, ar, sampleRate);  // (29/12) DRIVE before the filter (none: not run)
			float foldA = 0.f, foldS = 0.f, foldE = 0.f;  // (29/12) the FOLD that plays after the filter
			{  // (lot1512 son, 1) FOLD, on the engine's sound (nothing set: not run, the sound of before)
				float fa = s.fold, fs = s.foldSym, fe = s.foldEnv;
				if (fxLockMask[l] || modFxMask[l]) {
					FxPlay t(s);
					for (int k = kFxFold; k <= kFxFoldEnv; k++) {
						if (fxLockMask[l] & (1u << k))
							fxSet(t, k, fxLockValue[l][k]);
						if (modFxMask[l] & (1u << k))
							fxSet(t, k, fxGet(t, k) + modFx[l][k]);
					}
					fa = t.fold;
					fs = t.foldSym;
					fe = t.foldEnv;
				}
				if (s.shape.v[core::shape::SH_FVEL] > 0.f)  // (29/12) a harder hit folds more
					fa = core::drive::clamp01(fa + s.shape.v[core::shape::SH_FVEL] * L.shape.vel);
				if (s.shape.v[core::shape::SH_FPLACE] >= 0.5f) {
					foldA = fa;
					foldS = fs;
					foldE = fe;
					fa = fe = 0.f;  // this one fades out, the other fades in
				}
				if (L.mfold.active(fa, fe)) {
					L.mfold.setType(core::drive::foldTypeOf(s.foldType));
					L.mfold.process(al, ar, fa, fs, fe, sampleRate);
				}
			}
			{  // (lot2012 filtres2) The layer's own filter: OFF (every sound of before) = not run.
				float fv[kFxLfEnv - kFxLfModel + 1] = {s.lfModel, s.lfCut, s.lfReso, s.lfKey, s.lfEnv};
				constexpr uint32_t kLfBits = ((1u << (kFxLfEnv + 1)) - 1u) & ~((1u << kFxLfModel) - 1u);
				if ((fxLockMask[l] | modFxMask[l]) & kLfBits) {
					FxPlay t(s);
					for (int k = kFxLfModel; k <= kFxLfEnv; k++) {
						fxSet(t, k, fv[k - kFxLfModel]);
						if (fxLockMask[l] & (1u << k))
							fxSet(t, k, fxLockValue[l][k]);
						if (modFxMask[l] & (1u << k))
							fxSet(t, k, fxGet(t, k) + modFx[l][k]);
						fv[k - kFxLfModel] = fxGet(t, k);
					}
				}
				core::OwnFilter& lf = L.lfilt;
				const float swing = L.shape.octaves(sampleRate);  // (29/12) its envelope
				lf.step(core::ownFilterModel(fv[0]));
				if (lf.needPlus()) {
					float pl = al, pr = ar;
					if (L.match.active || L.look.active)  // (corrfiltres, M1)
						L.filtEin = L.filtEin * L.clipFade + clipKE(L.filtK[0].process(0.1f * al), L.filtK[1].process(0.1f * ar));
					lf.plus(pl, pr, 10.f * fv[1] + fv[3] * static_cast<float>(L.keyNote - 60) * (1.f / 12.f) + swing, fv[2], false, fv[4]);
					lf.blend(al, ar, pl, pr);  // fading to / from OFF: the dry sound
					if (L.match.active || L.look.active)
						L.filtEout = L.filtEout * L.clipFade + clipKE(L.filtK[2].process(0.1f * al), L.filtK[3].process(0.1f * ar));
				}
			}
			L.shape.driven(1, al, ar, sampleRate);  // (29/12) DRIVE, then FOLD, after the filter
			if (L.shape.foldAfter.active(foldA, foldE)) {
				L.shape.foldAfter.setType(core::drive::foldTypeOf(s.foldType));
				L.shape.foldAfter.process(al, ar, foldA, foldS, foldE, sampleRate);
			}
			// The insert, PRE: on the engine's sound (none: untouched).
			insPlay(l);  // (ultime v2_b) its main settings as the locks and jacks play them
			if (L.clipLift)  // (v6) what the CLIP takes away, while the match measures
				L.clipEin = L.clipEin * L.clipFade + clipKE(L.clipK[0].process(0.1f * al), L.clipK[1].process(0.1f * ar));
			al *= transportGain;
			ar *= transportGain;
			L.ins.pre(al, ar);
			if (L.clipLift || L.clipMatch.active) {  // (corr2 melodie, M4) the rider's gain on the CLIP, while measured
				const core::InsertState& is = sound.layer[l].ins;
				const core::Insert* slot = is.fx == core::IFX_CLIP ? &L.ins : (is.fx2 == core::IFX_CLIP ? L.ins.chain : nullptr);
				if (slot) {
					L.rideSum += slot->rideG;
					L.rideN++;
				}
			}
			levelmatch::glide(L.postNow, sound.layer[l].postTrim, sampleRate);  // (corr2 melodie, M4) 1: untouched
			if (L.postNow != 1.f) {
				al *= L.postNow;
				ar *= L.postNow;
			}
			if (L.clipMatch.active) {  // (v10, pass 2) the sound as the CLIP gives it
				if (sound.layer[l].ins.p[core::IFX_CLIP][3] != clipLevelWas[l])
					L.clipMatch.stop();  // the hand
				else if (L.clipMatch.feed(al, ar) && L.clipMatch.blocks > 0)
					clipLevelMove(l, 20.f * std::log10(L.clipMatch.want));
			}
			if (L.clipLift)
				L.clipEout = L.clipEout * L.clipFade + clipKE(L.clipK[2].process(0.1f * al), L.clipK[3].process(0.1f * ar));
			if (L.earlyNow != 1.f || L.earlyTrim != 1.f) {  // (lot1512 niveaux, M9) 1: untouched (after what the CLIP's measures hear)
				levelmatch::glide(L.earlyNow, L.earlyTrim, sampleRate);
				al *= L.earlyNow;
				ar *= L.earlyNow;
			}
			// The locks of the step playing (FX and Level), over the layer's own.
			FxSettings lockedFx = s.fx;
			float level = s.level;
			float pan = s.pan;  // (2026-11-05) the place of the sound
			if (fxLockMask[l] || modFxMask[l]) {
				FxPlay t(s);
				for (int k = 0; k < kFxLockAll; k++)
					if (fxLockMask[l] & (1u << k))
						fxSet(t, k, fxLockValue[l][k]);
				for (int k = 0; k < kFxLockAll; k++)
					if (modFxMask[l] & (1u << k))
						fxSet(t, k, fxGet(t, k) + modFx[l][k]);  // a MOD jack, over the lock
				lockedFx = t.fx;
				level = t.level;
				pan = t.pan;
			}
			const FxSettings& fxNow = lockedFx;
			const float before = std::fabs(al) + std::fabs(ar);  // the voices, before the layer's fade
			float g = level * L.fade;
			// Duck (2026-11-05: core::dyn::Duck, its detail on FX 4/4): the kick of
			// the side-chain bus, or the other sound. Depth 0: exactly 1.
			{
				const Layer& O = layer[l == kUpper ? kLower : kUpper];
				float key = fxNow.duckSource == 1 ? L.duckKey.process(O.outL, O.outR) : sidechain;
				core::dyn::DuckSet ds = duckSetOf(fxNow);
				ds.releaseMs = duckRelOf(ds.releaseMs);  // (corr2 melodie, M12)
				g *= L.duck.process(ds, key);
			}
			if (transKind == 3 && l == kLower)
				g *= 1.f - 0.8f * transProgress;  // BREAKDOWN: the lower layer thins out
			if (g != 1.f) {
				al *= g;
				ar *= g;
			}
			al += ol;
			ar += orr;
			// (2026-11-05) The sends to Core's shared reverb / echo, where the
			// layer's own sends are taken (after its level and Duck).
			L.sendA[0] = fxNow.sendA * al;
			L.sendA[1] = fxNow.sendA * ar;
			L.sendB[0] = fxNow.sendB * al;
			L.sendB[1] = fxNow.sendB * ar;
			L.sendC[0] = fxNow.sendC * al;  // (v1 coherence)
			L.sendC[1] = fxNow.sendC * ar;
			L.sendD[0] = fxNow.sendD * al;
			L.sendD[1] = fxNow.sendD * ar;
			if (transKind == 1 || transKind == 3) {
				// BUILD: more echo; BREAKDOWN: the space opens. Not saved.
				FxSettings fx = fxNow;
				float p = transProgress;
				if (transKind == 1)
					fx.echo = fx.echo + (0.45f - fx.echo) * p * (fx.echo < 0.45f ? 1.f : 0.f);
				else {
					fx.reverb = fx.reverb + (0.7f - fx.reverb) * p * (fx.reverb < 0.7f ? 1.f : 0.f);
					fx.decay = fx.decay < 10.f ? fx.decay + (10.f - fx.decay) * p : fx.decay;
				}
				L.fx.process(al, ar, fx, bpm);
			}
			else if (fxNow.any() || L.fx.ringing())  // (final) a tail rings off after its send went to 0
				L.fx.process(al, ar, fxNow, bpm);
			// The insert, POST: after the layer's effects (it also moves its fades).
			L.ins.post(al, ar);
			if (unheard) {  // (corr3) muted: the old chord ends here, not when the sound comes back
				L.tailQuiet = before + std::fabs(al) + std::fabs(ar) < 2e-4f ? L.tailQuiet + 1 : 0;
				if (--L.tailLeft <= 0 || L.tailQuiet > static_cast<int>(0.1f * sampleRate))
					L.tailLeft = 0;
				L.outL = L.outR = 0.f;
				continue;
			}
			// (2026-11-05) Pan: a balance of the two sides (a mono sound moves, a
			// stereo one leans), after its effects, before the balance of the two.
			if (pan != 0.f) {
				float p = pan < -1.f ? -1.f : (pan > 1.f ? 1.f : pan);
				al *= p > 0.f ? 1.f - p : 1.f;
				ar *= p < 0.f ? 1.f + p : 1.f;
			}
			// (crash test, 17/11) The machine's level and the level along
			// ENERGY (outStage measures it on the mix): on each layer, so that its
			// own jacks and the mix stay one sound.
			if (!structOff) {
				const float gk = kMachineTrim * nrgGain * masterNow;  // (corr2 melodie, M11) masterNow: 1 but on a new module's Master
				al *= gk;
				ar *= gk;
				L.sendA[0] *= gk;
				L.sendA[1] *= gk;
				L.sendB[0] *= gk;
				L.sendB[1] *= gk;
				L.sendC[0] *= gk;
				L.sendC[1] *= gk;
				L.sendD[0] *= gk;
				L.sendD[1] *= gk;
			}
			L.outL = al;
			L.outR = ar;
			const float sepW = sepFade[l].step(layerOut[l], sampleRate);  // (v1 coherence) 1 = no cable, as before
			if (sepW <= 0.f)
				continue;  // on its own jacks only
			// (2026-11-04 fix) The balance only between two sounds heard on two
			// layers: in MORPH (one layer carries both) or with a SON off or
			// soloed away, the one that plays stays at full.
			float bg = balanced ? balanceGain(sound.balance + modBalance, l) : 1.f;
			if (balanced && ensembleComp)
				bg *= kEnsembleComp;  // (final) a new CANOPEE: two sounds are not 6 dB over one
			bg *= sepW;  // (v1 coherence) x 1 with no cable
			left += bg * al;
			right += bg * ar;
			sendAL += bg * L.sendA[0];
			sendAR += bg * L.sendA[1];
			sendBL += bg * L.sendB[0];
			sendBR += bg * L.sendB[1];
			sendCL += bg * L.sendC[0];
			sendCR += bg * L.sendC[1];
			sendDL += bg * L.sendD[0];
			sendDR += bg * L.sendD[1];
		}
		if (cutGain != 1.f) {
			left *= cutGain;
			right *= cutGain;
			sendAL *= cutGain;
			sendAR *= cutGain;
			sendBL *= cutGain;
			sendBR *= cutGain;
			sendCL *= cutGain;
			sendCR *= cutGain;
			sendDL *= cutGain;
			sendDR *= cutGain;
		}
		// (final) The guard of the output: below kGuardCeiling exactly nothing
		// (an old patch that stays under it sounds the same, sample for sample);
		// above, the gain falls at once to the ceiling and comes back over 120 ms
		// (ORAGE's safety limiter, no latency). A chord of nine notes on two
		// engines reached 11 V. A sample that is not a number gives silence.
		// (crash test, 17/11) The level of the machine: -5 dB (CANOPEE's pads sat
		// at the level of FORET and masked it), the DC taken out (Sync Morph left
		// 0.5 V of it), the level along ENERGY held between the sound at rest and
		// +3 dB over it. Every patch, old ones too.
		outStage(left, right);
		if (hushing || hushGain != 1.f)
			hushStep(left, right);
		if (replaceMix) {
			replaceMix = false;
			mixStepL = lastMixL - left;
			mixStepR = lastMixR - right;
			mixTail = 1.f;
		}
		if (mixTail > 0.f) {
			left += mixStepL * mixTail;
			right += mixStepR * mixTail;
			mixTail -= 250.f / sampleRate;
		}
		if (!guardOff)
			guard.process(left, right, kGuardCeiling);
		{  // (v10) what it gave out, for its sleep (the sends too: Core's reverb hears them)
			float m = std::fmax(std::fabs(left), std::fabs(right));
			m = std::fmax(m, std::fmax(std::fmax(std::fabs(sendAL), std::fabs(sendAR)), std::fmax(std::fabs(sendBL), std::fabs(sendBR))));
			m = std::fmax(m, std::fmax(std::fmax(std::fabs(sendCL), std::fabs(sendCR)), std::fmax(std::fabs(sendDL), std::fabs(sendDR))));
			doze.heard(m, 1.f / sampleRate);
			const float into = doze.quietFor - (kDozeHold - kDozeFade);
			if (into > 0.f) {  // the hiss out before it sleeps (a probe asleep gives out nothing)
				const float g = into >= kDozeFade ? 0.f : 1.f - into / kDozeFade;
				for (float* x : {&left, &right, &sendAL, &sendAR, &sendBL, &sendBR, &sendCL, &sendCR, &sendDL, &sendDR})
					*x *= g;
			}
		}
		lastMixL = left;
		lastMixR = right;
		// How loud each layer is (CV OUT "UP ENV" / "LO ENV"): a follower, 0..1 for 5 V.
		for (int l = 0; l < kLayers; l++) {
			float x = 0.1f * (std::fabs(layer[l].outL) + std::fabs(layer[l].outR));
			x = std::isfinite(x) ? (x > 1.f ? 1.f : x) : 0.f;
			envFollow[l] += (x - envFollow[l]) * (x > envFollow[l] ? envAttack : envRelease);
			mod.src.part[l] = 0.5f * (layer[l].outL + layer[l].outR);  // (lot1512 sounddesign) AMP from SON 1 / SON 2
		}
		mod.src.partCount = kLayers;
		mod.src.partNames = kFollowPartNames;
	}
	static constexpr const char* kFollowPartNames[kLayers] = {"SOUND 1", "SOUND 2"};  // (lot1512 sounddesign)

	/// Voices sounding in a layer (its A host, its B host).
	int gated(int l) const {
		int n = hostA(l).gated();
		if (otherEngineB(l))
			n += hostOf(l, sound.b[l].engine).gated();
		return n;
	}

	// --- scenes ---------------------------------------------------------------------------
	// The eight scene buttons (and Push Session's rows): a sound with its phrase,
	// the arpeggiator's settings and the sequence. A scene called arrives on the
	// next bar (Core's EVERYBODY ON THE BAR; at once with the clock stopped, or
	// with Shift), then glides over MORPH time: a layer that keeps its engines
	// moves its params from one sound to the other (switches at the middle); a
	// layer that changes engine crossfades, the old engine fading out while its
	// notes ring off.
	struct Scene {
		bool used = false;
		Sound sound;
		bool arpOn = false, arpLatch = false;
		int arpMode = ARP_UP, arpRate = 3, arpOctaves = 1;
		float arpGate = 0.5f;
		int arpPat = 0;  // (lot2012 arp) the motif (arp::patStep), 0 = every step
		Seq::Step steps[Seq::kSteps];
		int seqLength = 16, seqRate = 3;
		float seqGate = 0.6f;
		bool seqPlaying = false;
		int rate = -1;  // the RATE it was stored with (core/Rate.hpp), -1 = none: it keeps the machine's
		// A line per layer (2026-11-03): what the lines are, LOWER's own line,
		// the anchors of MUTATE. A scene of before: one line, no anchor.
		LineSettings lines;
		Seq::Step loSteps[Seq::kSteps];
		int loLength = 16;
		Seq::Step melSteps[Seq::kSteps];  // (lot1512 liste) SON 1's MELODY line (CH+MEL)
		int melLength = 16;
		LineAnchor melAnchor;
		LineAnchor anchor[kLayers];
		int keyRoot = -1, keyMood = -1;  // (lot 0812B, C3) the key its lines are in, -1 = not known
	};
	// (patterns32, 2026-11-22) one per rack scene, A1-D8 (core/ScenePages.hpp).
	static constexpr int kScenes = 32;
	Scene scenes[kScenes];
	// (2026-11-05, the charter § live 2) Each scene as it was stored by hand
	// (held, the panel, a copy), apart from what AUTO STORE keeps in `scenes`:
	// Select + scene reloads it. In the Undo and the patch ("sceneHand").
	Scene hand[kScenes];
	int scene = -1;       // the one playing (called or stored last)
	int sceneQueued = -1; // waiting for the bar
	bool queuedQuiet = false;  // (2026-11-05) the scene waiting is a reload: its entry of Undo is kept already
	int noKeep = -1;           // (2026-11-05) a reload of the scene playing: AUTO STORE does not keep it over
	// THE CHAIN OF THE SCENES (2026-11-04, core/SceneChain.hpp, RACINE's
	// gesture): a scene held + another = the first goes to the second by
	// itself after its passes; Device > PAS 5/5 CHAIN, Next and Times. A pass
	// is one round of the sequence (UPPER's line: its Length at its Step, in
	// CANOPEE's own time, RATE included) while it plays, else one bar of Core
	// (a scene of the arpeggio or the hand alone). LOWER's own line does not
	// count: it follows the sequence's Play and Step. The scene that follows
	// comes in as a recall does (AUTO STORE keeps the scene left) but with no
	// entry of Undo (2026-11-04: a long chain filled the Undo in a minute; the
	// Undo takes back gestures); a scene asked by hand, waiting for its bar,
	// wins. The table is the machine's (the patch "sceneChain", the Undo), not
	// a scene's: a store, AUTO STORE leave it.
	core::SceneChain<kScenes> chain;
	/// A recall just happened: the boundary it landed on starts a pass, it
	/// does not end one (cleared at the next tick of CANOPEE's time).
	bool chainFresh = true;
	int64_t chainFrom = 0;  // the tick of CANOPEE's time the scene came in on (whole rounds from it)
	void chainStart(int i) {
		chain.start(i);
		chainFresh = true;
	}
	/// (corrjeu) LAST: the ticks of CANOPEE's time left before the chain brings another scene, 0 = none.
	int64_t chainLeft() const {
		const int passes = chain.passesLeft();
		const int64_t span = static_cast<int64_t>(seq.stepTicks()) * seq.len(), t = rateClock.now();
		if (passes <= 0 || resting || !seq.playing || chain.playing != scene || !sceneUsed(chain.goesTo()) || span <= 0 || t < 0)
			return 0;
		const int64_t left = span - ((Seq::meterTick(t) % span) + span) % span;
		return left + span * (passes - (t + left - chainFrom < span ? 0 : 1));
	}
	/// A boundary of a pass: the scene the chain goes to now, -1 = none (the
	/// recall's own boundary, a scene waiting for the bar, a silence).
	int chainEdge() {
		if (chainFresh || resting || sceneQueued >= 0 || wakeTo >= 0 || scene < 0)
			return -1;
		if (chain.playing != scene)
			chain.start(scene);  // stored or undone into another scene: it counts from here
		int n = chain.passEnded();
		return n >= 0 && n != scene && sceneUsed(n) ? n : -1;
	}
	int morphTime = 1;    // index in kMorphBars
	static constexpr int kMorphTimes = 7;
	static constexpr float kMorphBars[kMorphTimes] = {0.f, 0.25f, 0.5f, 1.f, 2.f, 4.f, 8.f};
	static constexpr const char* kMorphNames[kMorphTimes] = {"jump", "1/4 bar", "1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars"};

	// A glide in progress, per layer.
	struct Glide {
		bool on = false;
		bool params = false;  // the same engines: the params move
		float t = 0.f, rate = 0.f;  // 0..1, per sample
		Snapshot fromA, fromB, toA, toB;
		LayerSettings fromS, toS;
		int outgoing = -1;    // the engine fading out (another engine came)
		float outGain = 0.f;
	} glide[kLayers];
	float balanceFrom = 0.f, balanceTo = 0.f;
	int glideCount = 0;
	/// (2026-11-04 fix) The glide of a scene given up where it stands: a
	/// gesture that replaces the sound or its layers (COMBINE, a sound loaded,
	/// a copy, an engine, a layer on / off) wins; otherwise the end of the
	/// glide wrote the scene's layers back over it (three sounds playing, a B
	/// host keeping its notes, a sound loaded pulled back to the scene).
	void stopGlides() {
		for (int l = 0; l < kLayers; l++) {
			if (glide[l].on && glide[l].outgoing >= 0)
				startDrain(l, glide[l].outgoing);  // (final) it rings off unheard
			glide[l].on = false;
			glide[l].outgoing = -1;
		}
		glideCount = 0;
	}

	bool sceneUsed(int i) const { return i >= 0 && i < kScenes && scenes[i].used; }
	uint32_t scenesUsed() const {
		uint32_t m = 0;
		for (int i = 0; i < kScenes; i++)
			m |= scenes[i].used ? 1u << i : 0u;
		return m;
	}
	/// (2026-12-01, core/SceneHold.hpp) Scene `i` holds something (the sound,
	/// the arpeggio and the two lines go together: `used`; its hand copy too),
	/// or a chain starts there. Edited = the scene that plays (`scene`, -1 none).
	bool sceneFilled(int i) const { return i >= 0 && i < kScenes && (scenes[i].used || hand[i].used || chain.chained(i)); }
	bool holdStores(int i) const { return core::sceneHoldStores(i == scene, sceneFilled(i)); }
	/// What plays now into scene `i`.
	void storeScene(int i) {
		if (i < 0 || i >= kScenes)
			return;
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s stored", session::sceneTag(i));
		keep(what);
		fillScene(scenes[i]);
		hand[i] = scenes[i];  // (2026-11-05) stored by hand: what Select + scene reloads
		if (scene != i)
			chainStart(i);  // the scene playing is now this one: its passes from here (2026-11-04)
		scene = i;
	}
#ifdef PUSHRACK_APP
	// --- ALL SCENES (core/AllScenes.hpp): the settings of a scene's sound -----------------------
	Sound allKept;
	core::AllMark allMark;
	void allTake() {
		syncAll();
		allKept = sound;
	}
	const Sound& allNow() {
		syncAll();
		return sound;
	}
	int allScene() const { return scene; }
	template <class T>
	void allCapture(T& st) { capture(st); }
	float* allAt(int) { return nullptr; }  // the panel's own params (morph, amounts, RATE) are not a scene's
	template <class F>
	void allEach(F f) {
		for (int i = 0; i < kScenes; i++)
			if (scenes[i].used)
				f(scenes[i].sound);
		// MORPH on its way: it ends on the scene as it is now, not as it was.
		for (int l = 0; l < kLayers && sceneUsed(scene); l++) {
			Glide& g = glide[l];
			const Sound& s = scenes[scene].sound;
			if (!g.on || !g.params || s.a[l].engine != g.toA.engine || s.b[l].engine != g.toB.engine)
				continue;
			g.toA = s.a[l];
			g.toB = s.b[l];
			g.toS = s.layer[l];
			balanceTo = s.balance;
		}
	}
	/// Not the arpeggio nor the lines. What an engine names itself: the scenes where the sound plays that engine.
	template <class M>
	void allVisit(M& m) {
		m.set([](auto& s) -> auto& { return s.mode; }, 0.f, LM_COUNT - 1.f, true);
		m.set([](auto& s) -> auto& { return s.split; }, 12.f, 108.f);
		m.set([](auto& s) -> auto& { return s.velSplit; }, 2.f, 127.f);
		m.set([](auto& s) -> auto& { return s.balance; }, -1.f, 1.f);
		m.set([](auto& s) -> auto& { return s.strum; }, 0.f, 0.f, true);
		m.set([](auto& s) -> auto& { return s.category; }, 0.f, 0.f, true);
		m.raw([](auto& s) -> auto& { return s.name; });
		for (int l = 0; l < kLayers; l++) {
			auto snapshot = [&](auto get) {
				m.family([get](auto& s) -> auto& { return get(s).engine; }, [&](auto& q) {
					const int e = get(q.now).engine;
					if (e < 0 || e >= E_COUNT)
						return;
					Host& h = hostOf(l, e);
					for (int p = 0; p < h.count; p++)
						if (h.sound(p))
							q.set([get, p](auto& s) -> auto& { return get(s).v[p]; }, h.lo[p], h.hi[p], h.stepped(p));
				});
			};
			snapshot([l](auto& s) -> auto& { return s.a[l]; });
			snapshot([l](auto& s) -> auto& { return s.b[l]; });
			m.raw([l](auto& s) -> auto& { return s.part[l]; });
#define ALL_SET(field, ...) m.set([l](auto& s) -> auto& { return s.layer[l].field; }, __VA_ARGS__)
			ALL_SET(on, 0.f, 1.f, true);
			ALL_SET(level, 0.f, 1.5f);
			ALL_SET(octave, -3.f, 3.f);
			ALL_SET(transpose, -12.f, 12.f);
			ALL_SET(pan, -1.f, 1.f);
			ALL_SET(fine, -50.f, 50.f);
			ALL_SET(trim, 0.f, 0.f, true);
			ALL_SET(postTrim, 0.f, 0.f, true);
			ALL_SET(fold, 0.f, 1.f);
			ALL_SET(foldSym, -1.f, 1.f);
			ALL_SET(foldEnv, -1.f, 1.f);
			ALL_SET(voice, 0.f, 0.f, true);
			ALL_SET(prio, 0.f, 0.f, true);
			ALL_SET(glide, 0.f, 2.f);
			ALL_SET(glideLegato, 0.f, 1.f, true);
			ALL_SET(lfModel, 0.f, 0.f, true);
			ALL_SET(lfCut, 0.f, 1.f);
			ALL_SET(lfReso, 0.f, 1.f);
			ALL_SET(lfKey, 0.f, 1.f);
			ALL_SET(lfEnv, -1.f, 1.f);
			for (int i : kLayerShape)  // (29/12)
				m.set([l, i](auto& s) -> auto& { return s.layer[l].shape.v[i]; }, core::shape::kDefs[i].min, core::shape::kDefs[i].max, core::shape::isSwitch(i));
			ALL_SET(foldType, 0.f, 0.f, true);
			ALL_SET(fx.chorus, 0.f, 1.f);
			ALL_SET(fx.chorusMode, 0.f, 0.f, true);
			ALL_SET(fx.echo, 0.f, 1.f);
			ALL_SET(fx.echoTime, 0.f, 0.f, true);
			ALL_SET(fx.feedback, 0.f, 0.9f);
			ALL_SET(fx.reverb, 0.f, 1.f);
			ALL_SET(fx.decay, 0.5f, 20.f);
			ALL_SET(fx.duck, 0.f, 1.f);
			ALL_SET(fx.sendA, 0.f, 1.f);
			ALL_SET(fx.sendB, 0.f, 1.f);
			ALL_SET(fx.sendC, 0.f, 1.f);
			ALL_SET(fx.sendD, 0.f, 1.f);
			ALL_SET(fx.duckSource, 0.f, 1.f, true);
			ALL_SET(fx.duckAttack, 0.f, 50.f);
			ALL_SET(fx.duckHold, 0.f, 500.f);
			ALL_SET(fx.duckRelease, 1.f, 2000.f);
			ALL_SET(fx.duckCurve, 0.f, 1.f);
			ALL_SET(fx.echoHiCut, 0.f, 1.f);
			ALL_SET(fx.echoLoCut, 0.f, 1.f);
			ALL_SET(fx.echoPing, 0.f, 1.f);
			ALL_SET(fx.reverbPre, 0.f, 1.f);
			ALL_SET(fx.reverbDamp, 0.f, 1.f);
#undef ALL_SET
			core::allInsert(m, [l](auto& s) -> auto& { return s.layer[l].ins; });
		}
	}
#endif
	/// What plays now, into a scene (store, AUTO STORE).
	void fillScene(Scene& s) {
		s.used = true;
		s.sound = sound;
		s.arpOn = arp.on;
		s.arpLatch = arp.latch;
		s.arpMode = arp.mode;
		s.arpRate = arp.rate;
		s.arpOctaves = arp.octaves;
		s.arpGate = arp.gate;
		s.arpPat = arp.pat;  // (lot2012 arp)
		for (int k = 0; k < Seq::kSteps; k++)
			s.steps[k] = seq.step[k];
		s.seqLength = seq.length;
		s.seqRate = seq.rate;
		s.seqGate = seq.gate;
		s.seqPlaying = seq.playing;
		s.rate = rateKnob;
		s.lines = lines;
		for (int k = 0; k < Seq::kSteps; k++)
			s.loSteps[k] = seqLo.step[k];
		s.loLength = seqLo.length;
		for (int k = 0; k < Seq::kSteps; k++)  // (lot1512 liste)
			s.melSteps[k] = seqMel.step[k];
		s.melLength = seqMel.length;
		s.melAnchor = melAnchor;
		for (int l = 0; l < kLayers; l++)
			s.anchor[l] = anchor[l];
		s.keyRoot = keyRoot;  // (lot 0812B, C3)
		s.keyMood = keyMood;
	}
	/// AUTO STORE: what plays, into the scene that plays (the one being left),
	/// as storeScene does, without an entry of Undo of its own (the recall's
	/// takes both back). A layer gliding in (MORPH time): where it was going,
	/// the sound the player was hearing the scene become.
	void keepLeaving() {
		if (scene < 0 || scene >= kScenes)
			return;
		Scene& s = scenes[scene];
		fillScene(s);
		bool any = false;
		for (int l = 0; l < kLayers; l++) {
			const Glide& g = glide[l];
			if (!g.on)
				continue;
			any = true;
			if (g.params) {
				s.sound.a[l] = g.toA;
				s.sound.b[l] = g.toB;
			}
			s.sound.layer[l] = g.toS;
		}
		if (any)
			s.sound.balance = balanceTo;
		// (2026-11-05) wave 4: the rack crossfader took the scene that comes:
		// the scene left keeps what it played before the hand slid it.
		if (xfTaken && xfTakenFrom == scene)
			s.sound = xfFrom;
	}
	/// AUTO STORE on or off (Device > MACHINE 2/2, the panel's editor): one entry of Undo.
	void setAutoStore(bool on) {
		if (on == autoStore)
			return;
		keep(on ? "AUTO STORE on" : "AUTO STORE off");
		autoStore = on;
	}
	/// As the patch says it: 1 on, 0 off, -1 absent = a patch saved before it,
	/// off, so that its scenes play as they were saved.
	void patchAutoStore(int saved) { autoStore = saved > 0; }
	/// The chain of a patch ("sceneChain", 2026-11-04): nullptr (a patch of
	/// before) = nothing chains; and its text to save ("" = nothing chains).
	void patchChain(const char* text) {
		chain.fromText(text, core::kChainPassesMax);
		chainStart(scene);
	}
	void chainToText(char* out, size_t size) const { chain.toText(out, size); }
	void clearScene(int i) {
		if (i < 0 || i >= kScenes)
			return;
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s cleared", session::sceneTag(i));
		keep(what);
		scenes[i].used = false;
		hand[i].used = false;
		chain.unlink(i);  // cleared: it chains to nothing (2026-11-04)
		if (scene == i)
			scene = -1;
		if (sceneQueued == i)
			sceneQueued = -1;
	}
	/// (lot36) Scene `i` = the sound that plays, its sequence on and without a note.
	void blankScene(int i) {
		if (i < 0 || i >= kScenes)
			return;
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s: new", session::sceneTag(i));
		keep(what);
		Scene& s = scenes[i];
		fillScene(s);
		for (int k = 0; k < Seq::kSteps; k++)
			s.steps[k] = s.loSteps[k] = s.melSteps[k] = Seq::Step();
		s.melAnchor.set = false;
		for (LineAnchor& a : s.anchor)
			a.set = false;
		s.arpLatch = false;
		s.seqPlaying = true;
		hand[i] = s;
		chain.unlink(i);
	}
	void copyScene(int from, int to) {
		if (!sceneUsed(from) || to < 0 || to >= kScenes || from == to)
			return;
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s copied", session::sceneTag(to));
		keep(what);
		scenes[to] = scenes[from];
		hand[to] = scenes[from];  // (2026-11-05) a copy is a gesture of the hand
		chain.link[to] = chain.link[from];  // the copy goes where the scene went (as RACINE's patterns)
	}
#ifdef PUSHRACK_APP
	/// (29/12) What is written or generated on a new machine is its scene A1, as on the others: the song has a block to put,
	/// the scenes a place to come back to.
	void firstScene() {
		if (scene >= 0 || resting || scenesUsed())
			return;
		fillScene(scenes[0]);
		hand[0] = scenes[0];
		chainStart(0);
		scene = 0;
	}
	/// (29/12) The scene that plays copied as it is heard, the notes just written too: copyScene() takes it as it was stored.
	void copyPlaying(int to) {
		if (scene < 0 || to < 0 || to >= kScenes || scene == to)
			return;
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s copied", session::sceneTag(to));
		keep(what);
		fillScene(scenes[to]);
		hand[to] = scenes[to];
		chain.link[to] = chain.link[scene];
	}
#endif
	/// The chain (2026-11-04): scene `from` held + scene `to` = `from` goes to
	/// `to` after its passes; the same pair again = off. One entry of Undo.
	bool chainScenes(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes)
			return false;
		char what[32];
		std::snprintf(what, sizeof(what), "chain of scene %s", session::sceneTag(from));
		keep(what);
		return chain.toggle(from, to);
	}
	/// Next (-1 none) and Times of scene `s` (Device > PAS CHAIN, the panel):
	/// the caller keeps the Undo (a gesture). True = changed.
	bool setChain(int s, int next, int times) { return chain.set(s, next, times, core::kChainPassesMax); }
	/// A scene asked for: on the next bar while Core runs (unless `now`), at
	/// once when it is stopped.
	void callScene(int i, bool running, bool now) {
		if (!sceneUsed(i))
			return;
		queuedQuiet = false;
		noKeep = -1;
		if (running && !now)
			sceneQueued = i;
		else
			launchScene(i);
	}
	/// (2026-11-05, the charter § live 2) Select + scene: scene `i` as it was
	/// stored by hand (what AUTO STORE kept since dropped), called as a tap
	/// calls it (the next bar while Core runs; `now` = at once). One entry of
	/// Undo. False = nothing stored by hand there (nothing done).
	bool reloadScene(int i, bool running, bool now) {
		if (i < 0 || i >= kScenes || !hand[i].used)
			return false;
		char what[32];
		std::snprintf(what, sizeof(what), "scene %s reloaded", session::sceneTag(i));
		keep(what);
		scenes[i] = hand[i];
		noKeep = i;  // the scene playing reloaded: AUTO STORE does not keep what it played over it
		if (running && !now) {
			sceneQueued = i;
			queuedQuiet = true;
		}
		else
			launchScene(i, false);
		return true;
	}

	// --- silent (2026-11-02): a scene of Session says "nothing" ---------------------------
	// The arpeggio and the sequence stop (their notes go into their release,
	// the hand and a Chords next door still play). A scene called ends it on
	// Core's next bar (at once with the clock stopped): the sequence back in
	// step with Core's bar. Not saved.
	bool resting = false;
	int wakeTo = -1;  // ends the silence on the bar: a scene, kScenes = as it was; -1 = none
	void rest() {
		wakeTo = -1;
		if (resting)
			return;
		resting = true;
		sceneQueued = -1;
		arp.stop(*this);
		seq.stop(*this);
		seqLo.stop(loSink);
		seqMel.stop(melSink);  // (lot1512 liste)
	}
	/// Session's pattern `i`: the scene's own rule; silent, an empty scene
	/// still ends the silence (as it was).
	void sessionScene(int i, bool running) {
		if (!resting || sceneUsed(i)) {
			callScene(i, running, false);
			return;
		}
		if (i < 0 || i >= kScenes)
			return;
		if (running)
			wakeTo = kScenes;
		else
			resting = false;
	}
	int sceneWaiting() const { return wakeTo >= 0 && wakeTo < kScenes ? wakeTo : sceneQueued; }
	/// The notes held, sent again as they are now routed (after a sound changed).
	void reroute() {
		for (int n = 0; n < 128; n++) {
			if (refs[n] == 0)
				continue;
			// (corr3) A note of a line goes back to the sound it plays only, as hard as it was played.
			int vel = held[n] && heldVel[n] ? heldVel[n] : (velOf[n] ? velOf[n] : 100);
			uint8_t m = aims[n] & kAimHand ? routeOf(n, vel) : 0;
			for (int l = 0; l < kLayers; l++)
				if ((aims[n] & (1u << l)) && heard(l))
					m = static_cast<uint8_t>(m | (1u << l));
			for (int l = 0; l < kLayers; l++)
				if ((m & (1u << l)) && layer[l].sent[n] < 0)
					layerOn(l, n, vel);
			route[n] = m;
		}
	}
	/// The scene, now (on the bar line, or the clock stopped).
	void launchScene(int i, bool kept = true) {
		core::tempLeave();  // (corrjeu) TEMP
		if (!sceneUsed(i))
			return;
		if (xfActive()) {  // launched with the crossfader between the two
			if (i != scene)
				rackXfadeEnd(core::XF_DROP);
			xfPattern = -1;
		}
		if (xfTaken && xfDropAt >= 0 && xfDropAt != static_cast<int64_t>(undo.serial))
			xfTaken = false;  // an edit since: what plays is the scene's own
		if (kept) {
			char what[32];
			std::snprintf(what, sizeof(what), "scene %s recalled", session::sceneTag(i));
			keep(what);  // a recall is taken back by Undo (the charter)
		}
		if (autoStore && !(noKeep >= 0 && noKeep == scene))
			keepLeaving();  // AUTO STORE: the scene left keeps what it played (the same entry of Undo)
		xfTaken = false;  // (2026-11-05) wave 4: the crossfader's TAKE is used (or AUTO STORE is off)
		noKeep = -1;
		sceneQueued = -1;
		queuedQuiet = false;
		scene = i;
		chainStart(i);  // its passes from here (2026-11-04)
		resting = false;  // a scene ends a silence (2026-11-02)
		wakeTo = -1;
		syncAll();
		const Scene& s = scenes[i];
		if (s.rate >= 0)
			rateKnob = s.rate;  // stopped or Shift: at once (running, it waits for Core's bar)
		float seconds = kMorphBars[morphTime < 0 ? 0 : morphTime % kMorphTimes] * 4.f * 60.f / (bpm > 20.f ? bpm : 120.f);
		float samples = seconds * sampleRate;
		// The phrase: at once, on the bar.
		arp.stop(*this);
		seq.stop(*this);
		seqLo.stop(loSink);
		seqMel.stop(melSink);  // (lot1512 liste)
		setArp(s.arpOn);
		arp.latch = s.arpLatch;
		arp.mode = s.arpMode;
		arp.rate = s.arpRate;
		arp.octaves = s.arpOctaves;
		arp.gate = s.arpGate;
		arp.pat = s.arpPat;  // (lot2012 arp)
		for (int k = 0; k < Seq::kSteps; k++)
			seq.step[k] = s.steps[k];
		seq.length = s.seqLength;
		seq.rate = s.seqRate;
		seq.gate = s.seqGate;
		seq.playing = s.seqPlaying;
		lines = s.lines;
		for (int k = 0; k < Seq::kSteps; k++)
			seqLo.step[k] = s.loSteps[k];
		seqLo.length = s.loLength;
		for (int k = 0; k < Seq::kSteps; k++)  // (lot1512 liste)
			seqMel.step[k] = s.melSteps[k];
		seqMel.length = s.melLength;
		melAnchor = s.melAnchor;
		for (int l = 0; l < kLayers; l++)
			anchor[l] = s.anchor[l];
		keyRoot = s.keyRoot;  // (lot 0812B, C3) the scene's lines, moved into the key of the moment
		keyMood = s.keyMood;
		keyDrift = 0;
		retuneToNow();
		if (!sameButTrim(s.sound))
			matchDrop();
		if (samples < 1.f) {
			// No glide: the sound changes at once; what the hand holds goes on.
			// (final) An engine the scene takes away fades out over 50 ms (it
			// was cut at the sample), the one it brings fades in.
			int leftA[kLayers], leftB[kLayers];
			float leftGain[kLayers];
			for (int l = 0; l < kLayers; l++) {
				leftA[l] = sound.a[l].engine;
				leftB[l] = otherEngineB(l) ? sound.b[l].engine : -1;
				leftGain[l] = engineGain(l, leftA[l]);
				if (glide[l].on && glide[l].outgoing >= 0)
					startDrain(l, glide[l].outgoing);
				glide[l].outgoing = -1;
				silenceLayer(l);
				glide[l].on = false;
			}
			Sound next = s.sound;
			sound = next;
			for (int l = 0; l < kLayers; l++) {
				layer[l].fade = sound.layer[l].on ? 1.f : layer[l].fade;
				applyLayer(l);
				engineFade(l, leftA[l], leftGain[l]);
				startDrain(l, leftB[l]);
			}
			reroute();
			fixLines();
			return;
		}
		balanceFrom = sound.balance;
		balanceTo = s.sound.balance;
		sound.mode = s.sound.mode;
		sound.split = s.sound.split;
		sound.velSplit = s.sound.velSplit;
		sound.category = s.sound.category;
		std::snprintf(sound.name, sizeof(sound.name), "%s", s.sound.name);
		sound.strum = s.sound.strum;
		std::memcpy(sound.part, s.sound.part, sizeof(sound.part));
		glideCount = 0;
		for (int l = 0; l < kLayers; l++) {
			Glide& g = glide[l];
			const LayerSettings& to = s.sound.layer[l];
			if (g.on && g.outgoing >= 0)
				startDrain(l, g.outgoing);  // (corr3) the glide before was not over
			g.on = true;
			g.t = 0.f;
			g.rate = 1.f / samples;
			g.fromS = sound.layer[l];
			g.toS = to;
			g.outgoing = -1;
			bool same = sound.a[l].engine == s.sound.a[l].engine && sound.b[l].engine == s.sound.b[l].engine;
			g.params = same && sound.layer[l].on && to.on;
			if (g.params) {
				g.fromA = sound.a[l];
				g.fromB = sound.b[l];
				g.toA = s.sound.a[l];
				g.toB = s.sound.b[l];
				continue;
			}
			// Another engine: the old one fades out, its notes let go; the new
			// one takes what is held, fading in.
			int old = sound.layer[l].on ? sound.a[l].engine : -1;
			if (old == s.sound.a[l].engine || old == s.sound.b[l].engine)
				old = -1;
			if (sound.layer[l].on && old < 0) {
				// Its engine stays (the layer goes off, or only B changes): no fade from
				// silence, as without a glide; the ramp of the layer (4 ms) takes it out.
				const int left = otherEngineB(l) ? sound.b[l].engine : -1;
				silenceLayer(l);
				g.on = false;
				sound.a[l] = s.sound.a[l];
				sound.b[l] = s.sound.b[l];
				sound.layer[l] = to;
				applyLayer(l);
				startDrain(l, left);
				layer[l].declickArm = to.on;
				continue;
			}
			const float leftGain = engineGain(l, old);  // (corr3) as it was heard (a sound muted: 0)
			const int leftB = otherEngineB(l) ? sound.b[l].engine : -1;
			if (Host* b = hostB(l))
				b->releaseNotes();
			if (old >= 0) {
				hostOf(l, old).releaseNotes();
				hostOf(l, old).dropHeld();
				g.outgoing = old;
				g.outGain = g.fromS.level = leftGain;  // glideStep: outGain = fromS.level * (1 - t)
			}
			else
				hostA(l).releaseNotes();
			std::memset(layer[l].sent, -1, sizeof(layer[l].sent));
			sound.a[l] = s.sound.a[l];
			sound.b[l] = s.sound.b[l];
			sound.layer[l] = to;
			applyLayer(l);
			startDrain(l, leftB);  // (corr3) it rings off unheard
			layer[l].fade = 0.f;  // fades in at the layer's own speed... over the glide below
		}
		if (!glide[kUpper].on && !glide[kLower].on)
			sound.balance = balanceTo;
		reroute();
		fixLines();
	}
	/// The glides, every 16 samples.
	void glideStep(int samples) {
		bool any = false;
		for (int l = 0; l < kLayers; l++) {
			Glide& g = glide[l];
			if (!g.on)
				continue;
			if (g.params && (sound.a[l].engine != g.toA.engine || sound.b[l].engine != g.toB.engine)) {
				// (2026-11-04 fix) The layer changed engines under the glide
				// (stopGlides() missed a path): it stays as it is now.
				g.on = false;
				continue;
			}
			any = true;
			g.t += g.rate * static_cast<float>(samples);
			float t = g.t >= 1.f ? 1.f : g.t;
			if (g.params) {
				const Host& h = hostA(l);
				for (int p = 0; p < h.count; p++) {
					if (!h.sound(p))
						continue;
					bool st = h.stepped(p);
					float a = g.fromA.v[p], b = g.toA.v[p];
					sound.a[l].v[p] = st ? (t < 0.5f ? a : b) : a + (b - a) * t;
					if (sound.b[l].engine >= 0) {
						a = g.fromB.v[p];
						b = g.toB.v[p];
						sound.b[l].v[p] = st ? (t < 0.5f ? a : b) : a + (b - a) * t;
					}
				}
				Host& ha = hostA(l);
				ha.copyFrom(sound.a[l].v);
				ha.copyTo(layer[l].seen[ha.engine]);
				if (Host* hb = hostB(l)) {
					hb->copyFrom(sound.b[l].v);
					hb->copyTo(layer[l].seen[hb->engine]);
				}
				layer[l].morphShown = -1.f;
				lockDirty = true;
				LayerSettings& s = sound.layer[l];
				auto lerp = [&](float a, float b) { return a + (b - a) * t; };
				s.level = lerp(g.fromS.level, g.toS.level);
				s.fx.chorus = lerp(g.fromS.fx.chorus, g.toS.fx.chorus);
				s.fx.echo = lerp(g.fromS.fx.echo, g.toS.fx.echo);
				s.fx.reverb = lerp(g.fromS.fx.reverb, g.toS.fx.reverb);
				s.fx.feedback = lerp(g.fromS.fx.feedback, g.toS.fx.feedback);
				s.fx.decay = lerp(g.fromS.fx.decay, g.toS.fx.decay);
				s.fx.echoHiCut = lerp(g.fromS.fx.echoHiCut, g.toS.fx.echoHiCut);  // (2026-11-05, son)
				s.fx.echoLoCut = lerp(g.fromS.fx.echoLoCut, g.toS.fx.echoLoCut);
				s.fx.echoPing = lerp(g.fromS.fx.echoPing, g.toS.fx.echoPing);
				s.fx.reverbPre = lerp(g.fromS.fx.reverbPre, g.toS.fx.reverbPre);
				s.fx.reverbDamp = lerp(g.fromS.fx.reverbDamp, g.toS.fx.reverbDamp);
				s.fx.duck = lerp(g.fromS.fx.duck, g.toS.fx.duck);  // (corr3) they jumped at the end
				s.fx.sendA = lerp(g.fromS.fx.sendA, g.toS.fx.sendA);
				s.fx.sendB = lerp(g.fromS.fx.sendB, g.toS.fx.sendB);
				s.fx.sendC = lerp(g.fromS.fx.sendC, g.toS.fx.sendC);
				s.fx.sendD = lerp(g.fromS.fx.sendD, g.toS.fx.sendD);
				s.fold = lerp(g.fromS.fold, g.toS.fold);
				s.foldSym = lerp(g.fromS.foldSym, g.toS.foldSym);
				s.foldEnv = lerp(g.fromS.foldEnv, g.toS.foldEnv);
				s.pan = lerp(g.fromS.pan, g.toS.pan);  // (2026-11-05)
				s.fine = lerp(g.fromS.fine, g.toS.fine);
				s.lfCut = lerp(g.fromS.lfCut, g.toS.lfCut);  // (lot2012 filtres2) the layer's filter
				s.lfReso = lerp(g.fromS.lfReso, g.toS.lfReso);
				s.lfKey = lerp(g.fromS.lfKey, g.toS.lfKey);
				s.lfEnv = lerp(g.fromS.lfEnv, g.toS.lfEnv);
				for (int i : kLayerShape)  // (29/12)
					if (!core::shape::isSwitch(i))
						s.shape.v[i] = lerp(g.fromS.shape.v[i], g.toS.shape.v[i]);
				if (t >= 0.5f) {
					for (int i : kLayerShape)
						if (core::shape::isSwitch(i))
							s.shape.v[i] = g.toS.shape.v[i];
					s.foldType = g.toS.foldType;
					s.lfModel = g.toS.lfModel;  // (lot2012 filtres2) its MODEL half way (15 ms between them)
					s.fx.chorusMode = g.toS.fx.chorusMode;
					s.fx.echoTime = g.toS.fx.echoTime;
					s.ins = g.toS.ins;  // the scene's insert, half way (a change fades over 5 ms)
					s.octave = g.toS.octave;
					s.transpose = g.toS.transpose;
				}
				if (t >= 1.f) {
					sound.a[l] = g.toA;
					sound.b[l] = g.toB;
					sound.layer[l] = g.toS;
					applyLayer(l);
				}
			}
			else {
				// The new engine fades in, the old one out. (final) A layer
				// muted or soloed away stays silent (it sounded through the glide).
				layer[l].fade = heard(l) ? t : 0.f;
				if (g.outgoing >= 0)
					g.outGain = g.fromS.level * (1.f - t);
			}
			if (t >= 1.f) {
				g.on = false;
				if (g.outgoing >= 0)
					startDrain(l, g.outgoing);  // (final) faded out: it rings off unheard
				g.outgoing = -1;
				if (!g.params)
					layer[l].fade = heard(l) ? 1.f : 0.f;
			}
		}
		if (any) {
			float t = glide[0].on ? glide[0].t : (glide[1].on ? glide[1].t : 1.f);
			t = t > 1.f ? 1.f : t;
			sound.balance = balanceFrom + (balanceTo - balanceFrom) * t;
		}
	}
	/// How far the glide of the scene has gone, -1 = none.
	float glideProgress() const {
		for (const Glide& g : glide)
			if (g.on)
				return g.t > 1.f ? 1.f : g.t;
		return -1.f;
	}

	// --- (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp) ----------------
	// Session, Shift + the strip: the hand slides CANOPEE's sound from what it
	// played when the hand came (xfFrom) to the sound of scene B, as a scene's
	// glide does over MORPH time, the hand being the time. A layer that keeps
	// its engines (A and B) moves its params (the switches at half way) and
	// its level, effects, pan and fine; a layer on another engine changes at
	// half way, the old engine fading out over 50 ms while its notes ring off
	// (as a scene of another engine comes in). The balance glides; COMBINE,
	// the split, the name, a layer on / off, octave, chorus mode, echo time
	// and the insert change at half way. The phrase (the arpeggiator, the
	// sequence, the lines) and RATE come with the scene when it is taken.
	Sound xfFrom;               // what played when the hand came
	int xfPattern = -1;         // the scene it goes to, -1 = not crossfading
	float xfX = 0.f;
	bool xfSide[kLayers] = {};  // a layer on another engine: on B's side (half way passed)
	bool xfHalf = false;        // the switches on B's side
	bool xfTaken = false;       // TAKE, DROP: the scene left keeps xfFrom (AUTO STORE, keepLeaving)
	int xfTakenFrom = -1;
	int64_t xfDropAt = -1;      // DROP: the serial of Undo then, -1 = TAKE
	bool xfActive() const { return xfPattern >= 0; }
	/// A layer that keeps its engines between what played and B: its params glide.
	static bool xfGlides(const Sound& a, const Sound& b, int l) {
		return a.a[l].engine == b.a[l].engine && a.b[l].engine == b.b[l].engine;
	}
	static float xfMix(float a, float b, float t) { return t <= 0.f ? a : (t >= 1.f ? b : a + (b - a) * t); }
	/// Layer `l` takes sound `to`'s engines now: the old engine fades out over
	/// 50 ms, its notes let go; the new one takes what is held, fading in.
	void xfSwap(int l, const Sound& to) {
		Glide& g = glide[l];
		int old = sound.layer[l].on ? sound.a[l].engine : -1;
		if (old == to.a[l].engine || old == to.b[l].engine)
			old = -1;
		const float leftGain = engineGain(l, old);  // (corr3) as it was heard
		const int leftB = otherEngineB(l) ? sound.b[l].engine : -1;
		if (Host* b = hostB(l))
			b->releaseNotes();
		if (g.on && g.outgoing >= 0)
			startDrain(l, g.outgoing);
		g.outgoing = -1;
		if (old >= 0) {
			hostOf(l, old).releaseNotes();
			hostOf(l, old).dropHeld();
			g.outgoing = old;
			g.outGain = leftGain;
		}
		else
			hostA(l).releaseNotes();
		std::memset(layer[l].sent, -1, sizeof(layer[l].sent));
		g.fromS = sound.layer[l];
		g.fromS.level = leftGain;  // glideStep: outGain = fromS.level * (1 - t)
		sound.a[l] = g.toA = to.a[l];
		sound.b[l] = g.toB = to.b[l];
		sound.layer[l] = g.toS = to.layer[l];
		applyLayer(l);
		startDrain(l, leftB);  // (corr3) it rings off unheard
		g.on = true;
		g.params = false;
		g.t = 0.f;
		g.rate = 1.f / (0.05f * sampleRate);
		layer[l].fade = 0.f;
	}
	/// Audio thread: the hand at `x` between what played (0) and scene `p`'s
	/// sound (1). True = an engine changed (the surface's pages follow).
	bool rackXfade(int p, float x) {
		if (!sceneUsed(p)) {
			if (xfActive())
				return rackXfade(xfPattern, 0.f);  // B asks nothing of CANOPEE: back where it was
			return false;
		}
		if (!xfActive()) {
			syncAll();
			stopGlides();  // the hand has the sound
			xfFrom = sound;
			xfSide[0] = xfSide[1] = false;
			xfHalf = false;
		}
		xfPattern = p;
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		xfX = x;
		const Sound& A = xfFrom;
		const Sound& B = scenes[p].sound;
		bool half = x >= 0.5f;
		bool swapped = false, routed = half != xfHalf;
		xfHalf = half;
		for (int l = 0; l < kLayers; l++) {
			if (!xfGlides(A, B, l)) {
				if (half != xfSide[l]) {
					xfSwap(l, half ? B : A);
					xfSide[l] = half;
					swapped = routed = true;
				}
				continue;
			}
			if (xfSide[l]) {  // another B had another engine there: back on A's first
				xfSwap(l, A);
				xfSide[l] = false;
				swapped = routed = true;
			}
			glide[l].on = false;
			const Host& h = hostA(l);
			for (int k = 0; k < h.count; k++) {
				if (!h.sound(k))
					continue;
				sound.a[l].v[k] = h.stepped(k) ? (half ? B.a[l].v[k] : A.a[l].v[k]) : xfMix(A.a[l].v[k], B.a[l].v[k], x);
			}
			if (sound.b[l].engine >= 0) {
				const Host& hb = hostOf(l, sound.b[l].engine);
				for (int k = 0; k < hb.count; k++) {
					if (!hb.sound(k))
						continue;
					sound.b[l].v[k] = hb.stepped(k) ? (half ? B.b[l].v[k] : A.b[l].v[k]) : xfMix(A.b[l].v[k], B.b[l].v[k], x);
				}
			}
			Host& ha = hostA(l);
			ha.copyFrom(sound.a[l].v);
			ha.copyTo(layer[l].seen[ha.engine]);
			if (Host* hb = hostB(l)) {
				hb->copyFrom(sound.b[l].v);
				hb->copyTo(layer[l].seen[hb->engine]);
			}
			layer[l].morphShown = -1.f;
			// The settings: the switches on the side of half way, the rest glides.
			const LayerSettings& fa = A.layer[l];
			const LayerSettings& fb = B.layer[l];
			LayerSettings s = half ? fb : fa;
			s.level = xfMix(fa.level, fb.level, x);
			s.pan = xfMix(fa.pan, fb.pan, x);
			s.fine = xfMix(fa.fine, fb.fine, x);
			s.fx.chorus = xfMix(fa.fx.chorus, fb.fx.chorus, x);
			s.fx.echo = xfMix(fa.fx.echo, fb.fx.echo, x);
			s.fx.feedback = xfMix(fa.fx.feedback, fb.fx.feedback, x);
			s.fx.reverb = xfMix(fa.fx.reverb, fb.fx.reverb, x);
			s.fx.decay = xfMix(fa.fx.decay, fb.fx.decay, x);
			s.fx.duck = xfMix(fa.fx.duck, fb.fx.duck, x);
			s.fx.sendA = xfMix(fa.fx.sendA, fb.fx.sendA, x);
			s.fx.sendB = xfMix(fa.fx.sendB, fb.fx.sendB, x);
			s.fx.sendC = xfMix(fa.fx.sendC, fb.fx.sendC, x);  // (v1 coherence)
			s.fx.sendD = xfMix(fa.fx.sendD, fb.fx.sendD, x);
			s.fx.echoHiCut = xfMix(fa.fx.echoHiCut, fb.fx.echoHiCut, x);
			s.fx.echoLoCut = xfMix(fa.fx.echoLoCut, fb.fx.echoLoCut, x);
			s.fx.echoPing = xfMix(fa.fx.echoPing, fb.fx.echoPing, x);
			s.fx.reverbPre = xfMix(fa.fx.reverbPre, fb.fx.reverbPre, x);
			s.fx.reverbDamp = xfMix(fa.fx.reverbDamp, fb.fx.reverbDamp, x);
			s.lfCut = xfMix(fa.lfCut, fb.lfCut, x);  // (lot2012 filtres2) its MODEL: the side of half way
			s.lfReso = xfMix(fa.lfReso, fb.lfReso, x);
			s.lfKey = xfMix(fa.lfKey, fb.lfKey, x);
			s.lfEnv = xfMix(fa.lfEnv, fb.lfEnv, x);
			for (int i : kLayerShape)  // (29/12)
				if (!core::shape::isSwitch(i))
					s.shape.v[i] = xfMix(fa.shape.v[i], fb.shape.v[i], x);
			sound.layer[l] = s;
		}
		lockDirty = true;
		sound.balance = balanceFrom = balanceTo = xfMix(A.balance, B.balance, x);
		const Sound& side = half ? B : A;
		sound.mode = side.mode;
		sound.split = side.split;
		sound.velSplit = side.velSplit;
		sound.category = side.category;
		std::memcpy(sound.name, side.name, sizeof(sound.name));
		std::memcpy(sound.part, side.part, sizeof(sound.part));
		sound.strum = side.strum;
		if (routed)
			reroute();
		return swapped;
	}
	/// Audio thread: it ends, core::XF_TAKE (the scene comes, as a tap: its
	/// sound stays, the scene left will keep xfFrom), XF_BACK (what played
	/// back) or XF_DROP (as it is). True = an engine changed.
	bool rackXfadeEnd(int how) {
		if (!xfActive())
			return false;
		bool swapped = false;
		if (how == core::XF_BACK)
			swapped = rackXfade(xfPattern, 0.f);
		else if (how == core::XF_TAKE) {
			swapped = rackXfade(xfPattern, 1.f);
			xfTaken = scene != xfPattern;  // already there: nothing to keep
			xfTakenFrom = scene;
			xfDropAt = -1;
		}
		else {  // DROP: what is heard stays, the scene left keeps what played before the slide
			xfTaken = scene != xfPattern;
			xfTakenFrom = scene;
			xfDropAt = static_cast<int64_t>(undo.serial);
		}
		xfPattern = -1;
		return swapped;
	}

	// --- undo: sixteen levels over the whole machine (core/Undo.hpp) --------------------
	// Everything a gesture can change: the sound (both layers, A and B), the
	// scenes, the sequence and the arpeggiator's settings, which layer and
	// snapshot are edited. A gesture of an encoder is one entry (keepGesture).
	struct State {
		int routeLfo = 0;  // (jeu, 25/12) the LFO of the routes of MOD (ModLfo::pack())
		int play = 0;      // the setting of playing this entry is about (the surface's PlayKind: Latch, a mute...), 0 = none: elsewhere it stays the hand's
		float playValue = 0.f;
		Sound sound;
		Scene scenes[kScenes];
		Scene hand[kScenes];  // (2026-11-05) as stored by hand
		Seq::Step steps[Seq::kSteps];
		int seqLength = 16, seqRate = 3;
		float seqGate = 0.6f;
		bool seqPlaying = false;
		bool arpOn = false, arpLatch = false;
		int arpMode = 0, arpRate = 3, arpOctaves = 1;
		float arpGate = 0.5f;
		int arpPat = 0;  // (lot2012 arp)
		int scene = -1, focus = 0, morphTime = 1, rateKnob = 3;
		bool editB = false;
		core::ModAssign mod;  // the targets of the jacks (Undo takes a change back)
		core::LiveAssign live;  // the LIVE page (core/Live.hpp): the same as the jacks
		// A line per layer, the anchors of MUTATE, AUTO STORE (2026-11-03).
		LineSettings lines;
		Seq::Step loSteps[Seq::kSteps];
		int loLength = 16;
		Seq::Step melSteps[Seq::kSteps];  // (lot1512 liste) SON 1's MELODY line (CH+MEL)
		int melLength = 16;
		LineAnchor melAnchor;
		LineAnchor anchor[kLayers];
		bool autoStore = false;
		int leash = 0, homeEvery = 0;  // (2026-12-10) the leash of DRIFT
		core::ChainLink chain[kScenes];  // the chain of the scenes (2026-11-04)
		int keyRoot = -1, keyMood = -1, keyDrift = 0;  // (lot 0812B, C3)
		onde::SentTables ondeSent;  // (lot2012 atelier4) ATELIER's tables (USER 1-8, DRAWN)
		int soundAt[kLayers] = {-1, -1};
		HostPlay hosts[kLayers];  // the engines' own buttons (HOLD, UNISON, the chord kept, the pressure)
	};
	/// The factory sound each layer stands on (SOURCE, Sound), -1 = none: its name goes back with Undo.
	int soundAt[kLayers] = {-1, -1};
	core::UndoStack<State> undo;
	State scratch;  // the state now, while an Undo swaps it (too big for the stack)
	core::ModLfo* routeLfo = nullptr;  // the surface's: its three knobs of MOD have their Undo
	int playNext = 0;                  // the next entry kept is about this setting of playing
	float (*playGet)(void* surface, int kind) = nullptr;  // (with roundHookArg)
	void (*playSet)(void* surface, int kind, float v) = nullptr;
	void capture(State& st) const {
		st.routeLfo = routeLfo ? routeLfo->pack() : 0;
		st.playValue = st.play && playGet ? playGet(roundHookArg, st.play) : 0.f;  // `play` is the entry's own: said before
		st.sound = sound;
		for (int i = 0; i < kScenes; i++) {
			st.scenes[i] = scenes[i];
			st.hand[i] = hand[i];
		}
		for (int k = 0; k < Seq::kSteps; k++)
			st.steps[k] = seq.step[k];
		st.seqLength = seq.length;
		st.seqRate = seq.rate;
		st.seqGate = seq.gate;
		st.seqPlaying = seq.playing;
		st.arpOn = arp.on;
		st.arpLatch = arp.latch;
		st.arpMode = arp.mode;
		st.arpRate = arp.rate;
		st.arpOctaves = arp.octaves;
		st.arpGate = arp.gate;
		st.arpPat = arp.pat;  // (lot2012 arp)
		st.scene = scene;
		st.focus = keptFocus >= 0 ? keptFocus : focus;  // the panel's editor edits a sound for a moment (2026-11-04)
		st.morphTime = morphTime;
		st.rateKnob = rateKnob;
		st.editB = keptFocus >= 0 ? keptEditB : editB;
		st.mod = mod.a;
		st.live = liveSet.a;
		st.lines = lines;
		for (int k = 0; k < Seq::kSteps; k++)
			st.loSteps[k] = seqLo.step[k];
		st.loLength = seqLo.length;
		for (int k = 0; k < Seq::kSteps; k++)  // (lot1512 liste)
			st.melSteps[k] = seqMel.step[k];
		st.melLength = seqMel.length;
		st.melAnchor = melAnchor;
		for (int l = 0; l < kLayers; l++)
			st.anchor[l] = anchor[l];
		st.autoStore = autoStore;
		st.leash = leash;  // (2026-12-10)
		st.homeEvery = homeEvery;
		st.keyRoot = keyRoot;  // (lot 0812B, C3)
		st.keyMood = keyMood;
		st.keyDrift = keyDrift;
		for (int i = 0; i < kScenes; i++)
			st.chain[i] = chain.link[i];
		st.ondeSent = ondeSentNow;  // (lot2012 atelier4)
		for (int l = 0; l < kLayers; l++)
			st.soundAt[l] = soundAt[l];
		for (int l = 0; l < kLayers; l++)
			for (int e : kPlayHosts)
				hostOf(l, e).playTo(st.hosts[l]);
	}
	static constexpr int kPlayHosts[5] = {E_JUPITER8, E_POLYSIX, E_JP8000, E_MONOPOLY, E_NORDLEAD};
	void restore(const State& st) {
		for (int l = 0; l < kLayers; l++)
			soundAt[l] = st.soundAt[l];
		if (routeLfo && routeLfo->pack() != st.routeLfo)
			routeLfo->unpack(st.routeLfo);
		if (st.play && playSet)
			playSet(roundHookArg, st.play, st.playValue);
		bool soundChanged = std::memcmp(&st.sound, &sound, sizeof(Sound)) != 0;
		if (soundChanged && (layer[kUpper].match.active || layer[kLower].match.active || layer[kUpper].look.active || layer[kLower].look.active) && sameButTrim(st.sound))
			soundChanged = false;  // (an2212 robot) only the level a GEN is measuring moved since
		if (soundChanged) {
			matchDrop();
			int left[kLayers][3];  // (corr3) the engines Undo leaves ring off unheard, as loadSound's
			for (int l = 0; l < kLayers; l++) {
				left[l][0] = sound.a[l].engine;
				left[l][1] = otherEngineB(l) ? sound.b[l].engine : -1;
				left[l][2] = glide[l].on ? glide[l].outgoing : -1;
				silenceLayer(l);
				glide[l].on = false;
				glide[l].outgoing = -1;
			}
			sound = st.sound;
			for (int l = 0; l < kLayers; l++) {
				layer[l].fade = heard(l) ? 1.f : 0.f;
				applyLayer(l);
				for (int e : left[l])
					startDrain(l, e);
			}
			reroute();
		}
		for (int i = 0; i < kScenes; i++) {
			scenes[i] = st.scenes[i];
			hand[i] = st.hand[i];
		}
		for (int k = 0; k < Seq::kSteps; k++)
			seq.step[k] = st.steps[k];
		seq.length = st.seqLength;
		seq.rate = st.seqRate;
		seq.gate = st.seqGate;
		if (seq.playing && !st.seqPlaying)
			seq.stop(*this);
		seq.playing = st.seqPlaying;
		if (arp.on != st.arpOn)
			setArp(st.arpOn);
		arp.latch = st.arpLatch;
		arp.mode = st.arpMode;
		arp.rate = st.arpRate;
		arp.octaves = st.arpOctaves;
		arp.gate = st.arpGate;
		arp.pat = st.arpPat;  // (lot2012 arp)
		if (scene != st.scene)
			chainStart(st.scene);
		scene = st.scene;
		sceneQueued = -1;
		for (int i = 0; i < kScenes; i++)
			chain.link[i] = st.chain[i];
		focus = st.focus;
		morphTime = st.morphTime;
		rateKnob = st.rateKnob;
		editB = st.editB;
		mod.a = st.mod;
		liveSet.a = st.live;
		if (lines.duo() && !st.lines.duo())
			seqLo.stop(loSink);
		if (lines.up == UP_BOTH && st.lines.up != UP_BOTH)  // (lot1512 liste)
			seqMel.stop(melSink);
		lines = st.lines;
		for (int k = 0; k < Seq::kSteps; k++)
			seqLo.step[k] = st.loSteps[k];
		seqLo.length = st.loLength;
		for (int k = 0; k < Seq::kSteps; k++)  // (lot1512 liste)
			seqMel.step[k] = st.melSteps[k];
		seqMel.length = st.melLength;
		melAnchor = st.melAnchor;
		fixLines();  // (2026-11-04 fix) MORPH: one line
		for (int l = 0; l < kLayers; l++)
			anchor[l] = st.anchor[l];
		autoStore = st.autoStore;
		leash = st.leash;  // (2026-12-10)
		homeEvery = st.homeEvery;
		keyRoot = st.keyRoot;  // (lot 0812B, C3) the lines of then, into the key of now
		keyMood = st.keyMood;
		keyDrift = st.keyDrift;
		ondeSentTo(st.ondeSent);  // (lot2012 atelier4)
		for (int l = 0; l < kLayers; l++)
			for (int e : kPlayHosts)
				hostOf(l, e).playFrom(st.hosts[l]);
		retuneToNow();
	}
	/// Before a gesture that changes the machine: one entry of the sixteen.
	/// (2026-12-10) True while the surface lands an automatic GEN / MUTATE (GEN IN,
	/// MUTATE IN, auto-MUTATE) that joins the entry of Undo of the one before it.
	bool keepMuted = false;
	void keep(const char* what) {
		const int play = playNext;
		playNext = 0;
		if (keepMuted)
			return;
		syncAll();
		locksAside();  // the sound as the snapshots have it, not as a lock plays it
		if (State* st = undo.keep("%s", what)) {
			st->play = play;
			capture(*st);
		}
		locksBack();
	}
	/// Before a turn of an encoder: one entry for the whole gesture (`id`: the
	/// encoder and what it turns).
	void keepGesture(int id, const char* what) {
		const int play = playNext;
		playNext = 0;
		if (keepMuted)
			return;
		syncAll();
		if (State* st = undo.keepGesture(id, "%s", what)) {
			st->play = play;
			capture(*st);
		}
	}
	/// Undo, or Redo (Shift + Undo): "UNDO 3/16 : scene 2 recalled" in `msg`.
	bool undoPress(bool redo, char* msg, size_t size) {
		syncAll();
		scratch.play = undo.entry[(undo.first + undo.count + (redo ? 0 : undo.kLevels - 1)) % undo.kLevels].state.play;  // the entry about to be swapped: the other way too
		capture(scratch);
		bool ok = redo ? undo.redo(scratch, msg, size) : undo.undo(scratch, msg, size);
		if (ok)
			restore(scratch);
		return ok;
	}

	// --- the locks of the steps (p-locks, the charter § 3) ------------------------------
	// A lock is an id of CANOPEE and a value 0..1 over the range of what it locks:
	//   native  a param of an engine in a layer (its first page, its Device
	//           pages, the Detune): set on that host while the step plays;
	//   common  a control of the common page (FILTRE, AMPLI, MOD) for the engine
	//           it was set on: its targets move together, as the page moves them;
	//   fx      a setting of the layer's FX tab, or its Level.
	// Applied when a step of the sequence plays (sinkLocks), put back to the
	// snapshots when the next step has not that lock or the sequence stops.
	// Nothing is written into the sound: the snapshots stay the truth.
	static constexpr int kLockCommon = 10000, kLockFx = 12000;
	static constexpr int kFxLockCount = 17;  // the eight of the FX tab, then Level, then the insert's dose (2026-11-03), Pan, Fine (2026-11-05), then the detail of the echo and the reverb (2026-11-05, son)
	static constexpr int kFxInsDose = 9;     // the MIX of the layer's insert (core/Insert.hpp): AMPLI 6, FX:INSERT 2
	static constexpr int kFxLevel = 8;       // (parnote) the layer's Level
	static constexpr int kFxPan = 10;        // (2026-11-05) the place of the sound: AMPLI 7, Track
	static constexpr int kFxFine = 11;       // (2026-11-05) its fine tune in cents: AMPLI 8, Track
	// (2026-11-05, son) FX 4/x ECHO+RVB: the echo's HiCut, LoCut, Ping, the reverb's Pre, Damp (knobs 0..1).
	static constexpr int kFxEcHiCut = 12, kFxEcLoCut = 13, kFxEcPing = 14, kFxRvPre = 15, kFxRvDamp = 16;
	static constexpr int kFxBefore = 12;  // the settings of before (the ids of their jacks, lanes, cells never move)
	// (final) FX SEND/DUCK, encoders 1-2: the sends to Core's shared reverb (A)
	// and echo (B), locks ("U_FX17", "U_FX18") and MOD targets as the others.
	// After the seventeen (kFxLockCount, the cells of the editor: theirs stay
	// the SEND/DUCK cells), so no id of before moves.
	static constexpr int kFxSendA = 17, kFxSendB = 18;
	/// (v1 coherence) SEND C / SEND D to Core's buses C and D (FX 5/6 SENDS A-D), after them.
	static constexpr int kFxSendC = 19, kFxSendD = 20;
	/// (lot1512 son, 1) FOLD, SYMM, F.ENV of the sound (FX 5/6 SENDS, encoders 5-7), after them.
	static constexpr int kFxFold = 21, kFxFoldSym = 22, kFxFoldEnv = 23;
	/// (lot2012 filtres2) The layer's own filter (FILTRE's last page): MODEL, CUTOFF, RESO, KEYTRK, ENV, after them.
	static constexpr int kFxLfModel = 24, kFxLfCut = 25, kFxLfReso = 26, kFxLfKey = 27, kFxLfEnv = 28;
	/// (29/12) What core/SoundShape.hpp gives the layer: F.AMT and F.DEC of its filter's envelope, DRIVE, after them. The last bits.
	static constexpr int kFxShAmt = 29, kFxShDec = 30, kFxDrive = 31;
	static constexpr int kFxLockAll = 32;
	static constexpr int shapeOfFx(int k) { return k == kFxShAmt ? core::shape::SH_FAMT : k == kFxShDec ? core::shape::SH_FDEC : core::shape::SH_DRIVE; }
	static_assert(kFxLockAll <= 32, "the FX locks and MOD offsets are bits of a uint32_t");
	/// The setting encoder `enc` of ECHO+RVB turns, -1 = none (1-4 the echo, 5-8 the reverb).
	static int fxDetailOf(int enc) {
		static const int kAt[8] = {kFxEcHiCut, kFxEcLoCut, kFxEcPing, -1, kFxRvPre, kFxRvDamp, -1, -1};
		return enc >= 0 && enc < 8 ? kAt[enc] : -1;
	}
	// (fusion, 18/11) The native locks: l * 5000 + e * kMaxParams + p held 16
	// engines (0-15, the replicas and the keyboards: those ids never move, an
	// old patch reloads the same). The engines from 16 on (CHOIR, CHIP, HOOVER,
	// BOWED, WINDS, PIANO, PLUCK, MALLET...) take a range of their own that no
	// other kind of id uses (common 10000, FX 12000, insert 12200-13999, MOD
	// layer 20000, machine 30000): kLockNativeHi + l * 3000 + (e - 16) *
	// kMaxParams + p, 14000-19999, nine engines more (E_COUNT <= 25). The locks
	// are saved by their key ("U_Choir_3"), never by number.
	static constexpr int kNativeLoEngines = 16, kLockNativeHi = 14000, kLockNativeHiLayer = 3000;
	static constexpr int kNativeHiEngines = kLockNativeHiLayer / kMaxParams;
	static_assert(kLockNativeHi + kLayers * kLockNativeHiLayer <= 20000, "CANOPEE: the native locks under the MOD layer refs");
	// (2026-11-23, lot v2 moteurs) The engines from 25 on (VECTOR, ADDITIVE, POLY
	// SEM, CS-80...) take a third range, between the MOD layer refs (20000-20299:
	// three elements of 100) and the machine's (30000): kLockNativeHi2 + l * 3000 +
	// (e - 25) * kMaxParams + p, 21000-26999, nine engines more (E_COUNT <= 34).
	// The ids of the two ranges of before never move.
	static constexpr int kNativeHi2First = kNativeLoEngines + kNativeHiEngines, kLockNativeHi2 = 21000;
	static_assert(kLockNativeHi2 + kLayers * kLockNativeHiLayer <= 27000, "CANOPEE: the third range under the fourth");
	// (lot 1412, ONDE) The engines from 34 on (ONDE...) take a fourth range, the
	// last room under the machine's MOD refs: kLockNativeHi3 + l * 1500 + (e - 34)
	// * kMaxParams + p, 27000-29999, four engines more (E_COUNT <= 38). The ids
	// of the three ranges of before never move.
	static constexpr int kNativeHi3First = kNativeHi2First + kNativeHiEngines, kLockNativeHi3 = 27000, kLockNativeHi3Layer = 1500;
	static constexpr int kNativeHi3Engines = kLockNativeHi3Layer / kMaxParams;
	// (2026-12-25, moteurs 4) The engines from 38 on take a fifth range, between the machine's
	// MOD refs (30000 + MM_*, under 80) and the sequencer's two pseudo locks (32000, 32001: an
	// id is saved in 16 bits): kLockNativeHi4 + l * 960 + (e - 38) * kMaxParams + p, 30080-31999,
	// three engines more (E_COUNT <= 41). isNativeRef() is asked before `ref >= kModMachineRef`.
	static constexpr int kNativeHi4First = kNativeHi3First + kNativeHi3Engines, kLockNativeHi4 = 30080, kLockNativeHi4Layer = 960;
	static constexpr int kNativeHi4Engines = kLockNativeHi4Layer / kMaxParams;
	static_assert(E_COUNT <= kNativeHi4First + kNativeHi4Engines, "CANOPEE: more engines than native lock ids");
	static_assert(kLockNativeHi4 + kLayers * kLockNativeHi4Layer <= kLockRatch, "CANOPEE: the native locks under the pseudo locks of the steps");
	static_assert(kLockNativeHi3 + kLayers * kLockNativeHi3Layer <= 30000, "CANOPEE: the native locks under the machine's MOD refs");
	static int nativeLock(int l, int e, int p) {
		if (e < kNativeLoEngines)
			return l * 5000 + e * kMaxParams + p;
		if (e >= kNativeHi4First)
			return kLockNativeHi4 + l * kLockNativeHi4Layer + (e - kNativeHi4First) * kMaxParams + p;
		if (e >= kNativeHi3First)
			return kLockNativeHi3 + l * kLockNativeHi3Layer + (e - kNativeHi3First) * kMaxParams + p;
		if (e >= kNativeHi2First)
			return kLockNativeHi2 + l * kLockNativeHiLayer + (e - kNativeHi2First) * kMaxParams + p;
		return kLockNativeHi + l * kLockNativeHiLayer + (e - kNativeLoEngines) * kMaxParams + p;
	}
	/// (v2 moteurs) True: `id` is in the third range of native locks.
	static bool isNativeHi2(int id) { return id >= kLockNativeHi2 && id < kLockNativeHi2 + kLayers * kLockNativeHiLayer; }
	/// (lot 1412) True: `id` is in the fourth range of native locks.
	static bool isNativeHi3(int id) { return id >= kLockNativeHi3 && id < kLockNativeHi3 + kLayers * kLockNativeHi3Layer; }
	/// (2026-12-25) True: `id` is in the fifth range of native locks.
	static bool isNativeHi4(int id) { return id >= kLockNativeHi4 && id < kLockNativeHi4 + kLayers * kLockNativeHi4Layer; }
	/// True: `id` is a native lock (any range).
	static bool isNativeRef(int id) {
		return (id >= 0 && id < kLockCommon) || (id >= kLockNativeHi && id < kLockNativeHi + kLayers * kLockNativeHiLayer) || isNativeHi2(id) ||
		       isNativeHi3(id) || isNativeHi4(id);
	}
	static int commonLock(int l, int e, int slot) { return kLockCommon + l * 1000 + e * C_COUNT + slot; }
	static int fxLock(int l, int k) { return kLockFx + l * 100 + k; }
	// (2026-11-13, ultime v2_b) The main settings of the layer's insert (core/
	// InsertMod.hpp): a lock and a MOD target each, id = kLockIns + layer * 900 +
	// the place of the common table (effect * 5 + its main slot); key "U_INS_FILTER_1".
	static constexpr int kLockIns = 12200, kLockInsLayer = 900;
	static_assert(core::kInsertModCount <= kLockInsLayer && kLockIns + kLayers * kLockInsLayer <= kLockNativeHi, "CANOPEE: every insert has its lock ids");
	static int insLock(int l, int place) { return kLockIns + l * kLockInsLayer + place; }
	static bool isInsRef(int id) { return id >= kLockIns && id < kLockIns + kLayers * kLockInsLayer; }
	enum LockKind { LK_NONE, LK_NATIVE, LK_COMMON, LK_FX, LK_INS };
	struct LockTarget {
		int kind = LK_NONE, layer = 0, engine = 0, index = 0;
	};
	static LockTarget lockTarget(int id) {
		LockTarget t;
		if (id < 0)
			return t;
		if (isNativeHi4(id)) {  // (2026-12-25) engines 38+
			int r = id - kLockNativeHi4;
			t.layer = r / kLockNativeHi4Layer;
			r %= kLockNativeHi4Layer;
			t.engine = kNativeHi4First + r / kMaxParams;
			t.index = r % kMaxParams;
			t.kind = r / kMaxParams < kNativeHi4Engines && t.engine < E_COUNT ? LK_NATIVE : LK_NONE;
			return t;
		}
		if (isNativeHi3(id)) {  // (lot 1412) engines 34+
			int r = id - kLockNativeHi3;
			t.layer = r / kLockNativeHi3Layer;
			r %= kLockNativeHi3Layer;
			t.engine = kNativeHi3First + r / kMaxParams;
			t.index = r % kMaxParams;
			t.kind = r / kMaxParams < kNativeHi3Engines && t.engine < E_COUNT ? LK_NATIVE : LK_NONE;
			return t;
		}
		if (isNativeHi2(id)) {  // (v2 moteurs) engines 25+
			int r = id - kLockNativeHi2;
			t.layer = r / kLockNativeHiLayer;
			r %= kLockNativeHiLayer;
			t.engine = kNativeHi2First + r / kMaxParams;
			t.index = r % kMaxParams;
			t.kind = r / kMaxParams < kNativeHiEngines && t.engine < E_COUNT ? LK_NATIVE : LK_NONE;
			return t;
		}
		if (id < kLockCommon) {
			t.layer = id / 5000;
			int r = id % 5000;
			t.engine = r / kMaxParams;
			t.index = r % kMaxParams;
			t.kind = t.layer < kLayers && t.engine < E_COUNT ? LK_NATIVE : LK_NONE;
		}
		else if (id >= kLockNativeHi && id < kLockNativeHi + kLayers * kLockNativeHiLayer) {  // (fusion) engines 16+
			int r = id - kLockNativeHi;
			t.layer = r / kLockNativeHiLayer;
			r %= kLockNativeHiLayer;
			t.engine = kNativeLoEngines + r / kMaxParams;
			t.index = r % kMaxParams;
			t.kind = r / kMaxParams < kNativeHiEngines && t.engine < E_COUNT ? LK_NATIVE : LK_NONE;
		}
		else if (id < kLockFx) {
			int r = id - kLockCommon;
			t.layer = r / 1000;
			r %= 1000;
			t.engine = r / C_COUNT;
			t.index = r % C_COUNT;
			t.kind = t.layer < kLayers && t.engine < E_COUNT ? LK_COMMON : LK_NONE;
		}
		else if (id >= kLockIns) {  // (ultime v2_b) the insert's main settings
			int r = id - kLockIns;
			t.layer = r / kLockInsLayer;
			t.index = r % kLockInsLayer;
			int fx, k;
			t.kind = t.layer < kLayers && core::insertModAt(t.index, fx, k) ? LK_INS : LK_NONE;
		}
		else {
			int r = id - kLockFx;
			t.layer = r / 100;
			t.index = r % 100;
			t.kind = t.layer < kLayers && t.index < kFxLockAll ? LK_FX : LK_NONE;
		}
		return t;
	}
	// (2026-11-05, sound batch) FX 4/4 SEND/DUCK: the sends to Core's shared
	// FX and the Duck's detail, as numbers (the encoders, the panel's editor).
	static constexpr int kSendDuckCount = 8, kSdDepth = 3;
	// (dekel vue) Send A / Send B named after where they go: Core's REVERB and ECHO.
	static constexpr const char* kSendDuckNames[kSendDuckCount] = {"REVERB", "ECHO", "DuckSrc", "Duck", "Attack", "Hold", "DuckRel", "Curve"};
	static constexpr const char* kSendDuckKeys[kSendDuckCount] = {"sendA", "sendB", "duckSource", "duck", "duckAttack", "duckHold", "duckRelease", "duckCurve"};
	static void sdRange(int k, float& lo, float& hi, bool& stepped) {
		static const float kLo[kSendDuckCount] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f};
		static const float kHi[kSendDuckCount] = {1.f, 1.f, 1.f, 1.f, 50.f, 500.f, 2000.f, 1.f};
		int i = k < 0 ? 0 : (k >= kSendDuckCount ? kSendDuckCount - 1 : k);
		lo = kLo[i];
		hi = kHi[i];
		stepped = i == 2;
	}
	static float sdGet(const FxSettings& f, int k) {
		switch (k) {
			case 0: return f.sendA;
			case 1: return f.sendB;
			case 2: return static_cast<float>(f.duckSource);
			case 3: return f.duck;
			case 4: return f.duckAttack;
			case 5: return f.duckHold;
			case 6: return f.duckRelease;
			default: return f.duckCurve;
		}
	}
	static void sdSet(FxSettings& f, int k, float v) {
		float lo, hi;
		bool st;
		sdRange(k, lo, hi, st);
		v = !std::isfinite(v) ? lo : (v < lo ? lo : (v > hi ? hi : v));
		if (st)
			v = std::round(v);
		switch (k) {
			case 0: f.sendA = v; break;
			case 1: f.sendB = v; break;
			case 2: f.duckSource = static_cast<int>(v); break;
			case 3: f.duck = v; break;
			case 4: f.duckAttack = v; break;
			case 5: f.duckHold = v; break;
			case 6: f.duckRelease = v; break;
			default: f.duckCurve = v; break;
		}
	}
	/// An encoder event: the times on a log travel (fine near 0, long at the top).
	static void sdTurn(FxSettings& f, int k, int delta, bool fine) {
		float lo, hi;
		bool st;
		sdRange(k, lo, hi, st);
		float v = sdGet(f, k);
		if (st)
			v += delta > 0 ? 1.f : -1.f;
		else if (k >= 4 && k <= 6) {
			float x = std::log1p(v - lo) / std::log1p(hi - lo);
			x += 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
			x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
			v = lo + std::expm1(x * std::log1p(hi - lo));
		}
		else
			v += (hi - lo) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		sdSet(f, k, v);
	}
	static void sdText(int k, float v, char* out, size_t size) {
		if (k == 2)
			std::snprintf(out, size, "%s", v >= 0.5f ? "OTHER" : "KICK");
		else if (k >= 4 && k <= 6)  // (corr surface, B4) the common formatter: the page SEND/DUCK reads the same on every machine
			core::fmtValue(core::FMT_MS, v, out, size);
		else
			core::fmtValue(core::FMT_PCT, v, out, size);  // the depth "0%" (was "off"), as every machine
	}
	static core::dyn::DuckSet duckSetOf(const FxSettings& f) {
		core::dyn::DuckSet d;
		d.depth = f.duck;
		d.attackMs = f.duckAttack;
		d.holdMs = f.duckHold;
		d.releaseMs = f.duckRelease;
		d.curve = f.duckCurve;
		d.source = static_cast<float>(f.duckSource);
		return d;
	}
	// The FX tab and Level as numbers (the encoders, the locks, the automation).
	// (dekel vue) The sound's own echo and reverb (Fx.hpp) are "Own"; Core's are REVERB / ECHO (once Send A / B).
	static constexpr const char* kFxNames[kFxLockAll] = {"Chorus", "ChoMode", core::words::kOwnEcho, core::words::kEchoTim, core::words::kEchoFbk, "Own Rvb", "Decay", "Duck", "Level", "InsDose", "Pan", "Fine",
	                                                       "Ec HiCut", "EcLoCut", "Ec Ping", "Rv Pre", "Rv Damp", "REVERB", "ECHO", "GRAINS", "SHIMMER", "FOLD", "SYMM", "F.ENV",
	                                                       "Model", "Cutoff", "Reso", "KeyTrk", "Env", "F.Amt", "F.Dec", "Drive"};
	static void fxRange(int k, float& lo, float& hi, bool& stepped) {
		static const float kLo[kFxLockAll] = {0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.5f, 0.f, 0.f, 0.f, -1.f, -50.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, -1.f, -1.f,
		                                        0.f, 0.f, 0.f, 0.f, -1.f, -1.f, 0.f, 0.f};
		static const float kHi[kFxLockAll] = {1.f, 3.f, 1.f, static_cast<float>(kEchoTimes - 1), 0.9f, 1.f, 20.f, 1.f, 1.5f, 1.f, 1.f, 50.f,
		                                        1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f,
		                                        static_cast<float>(core::kOwnFilters - 1), 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
		int i = k < 0 ? 0 : (k >= kFxLockAll ? kFxLockAll - 1 : k);
		lo = kLo[i];
		hi = kHi[i];
		stepped = i == 1 || i == 3 || i == kFxLfModel;
	}
	template <class Settings>  // LayerSettings, FxPlay
	static float fxGet(const Settings& s, int k) {
		switch (k) {
			case 0: return s.fx.chorus;
			case 1: return static_cast<float>(s.fx.chorusMode);
			case 2: return s.fx.echo;
			case 3: return static_cast<float>(s.fx.echoTime);
			case 4: return s.fx.feedback;
			case 5: return s.fx.reverb;
			case 6: return s.fx.decay;
			case 7: return s.fx.duck;
			case kFxInsDose: return s.ins.mix;
			case kFxPan: return s.pan;
			case kFxFine: return s.fine;
			case kFxEcHiCut: return s.fx.echoHiCut;
			case kFxEcLoCut: return s.fx.echoLoCut;
			case kFxEcPing: return s.fx.echoPing;
			case kFxRvPre: return s.fx.reverbPre;
			case kFxRvDamp: return s.fx.reverbDamp;
			case kFxSendA: return s.fx.sendA;  // (final)
			case kFxSendB: return s.fx.sendB;
			case kFxSendC: return s.fx.sendC;  // (v1 coherence)
			case kFxSendD: return s.fx.sendD;
			case kFxFold: return s.fold;  // (lot1512 son, 1)
			case kFxFoldSym: return s.foldSym;
			case kFxFoldEnv: return s.foldEnv;
			case kFxLfModel: return s.lfModel;  // (lot2012 filtres2)
			case kFxLfCut: return s.lfCut;
			case kFxLfReso: return s.lfReso;
			case kFxLfKey: return s.lfKey;
			case kFxLfEnv: return s.lfEnv;
			case kFxShAmt:  // (29/12)
			case kFxShDec:
			case kFxDrive: return s.shape.v[shapeOfFx(k)];
			default: return s.level;
		}
	}
	template <class Settings>
	static void fxSet(Settings& s, int k, float v) {
		float lo, hi;
		bool st;
		fxRange(k, lo, hi, st);
		v = v < lo ? lo : (v > hi ? hi : v);
		if (st)
			v = std::round(v);
		switch (k) {
			case 0: s.fx.chorus = v; break;
			case 1: s.fx.chorusMode = static_cast<int>(v); break;
			case 2: s.fx.echo = v; break;
			case 3: s.fx.echoTime = static_cast<int>(v); break;
			case 4: s.fx.feedback = v; break;
			case 5: s.fx.reverb = v; break;
			case 6: s.fx.decay = v; break;
			case 7: s.fx.duck = v; break;
			case kFxInsDose: s.ins.mix = v; break;
			case kFxPan: s.pan = v; break;
			case kFxFine: s.fine = v; break;
			case kFxEcHiCut: s.fx.echoHiCut = v; break;
			case kFxEcLoCut: s.fx.echoLoCut = v; break;
			case kFxEcPing: s.fx.echoPing = v; break;
			case kFxRvPre: s.fx.reverbPre = v; break;
			case kFxRvDamp: s.fx.reverbDamp = v; break;
			case kFxSendA: s.fx.sendA = v; break;  // (final)
			case kFxSendB: s.fx.sendB = v; break;
			case kFxSendC: s.fx.sendC = v; break;  // (v1 coherence)
			case kFxSendD: s.fx.sendD = v; break;
			case kFxFold: s.fold = v; break;  // (lot1512 son, 1)
			case kFxFoldSym: s.foldSym = v; break;
			case kFxFoldEnv: s.foldEnv = v; break;
			case kFxLfModel: s.lfModel = v; break;  // (lot2012 filtres2)
			case kFxLfCut: s.lfCut = v; break;
			case kFxLfReso: s.lfReso = v; break;
			case kFxLfKey: s.lfKey = v; break;
			case kFxLfEnv: s.lfEnv = v; break;
			case kFxShAmt:  // (29/12)
			case kFxShDec:
			case kFxDrive: s.shape.v[shapeOfFx(k)] = v; break;
			default: s.level = v; break;
		}
	}
	static float fxNorm(const LayerSettings& s, int k) {
		if (k == kFxLfModel)  // (corrfiltres) the twenty models of before keep their place
			return core::grownNorm(core::ownFilterModel(s.lfModel), core::kOwnFiltersOld);
		float lo, hi;
		bool st;
		fxRange(k, lo, hi, st);
		return hi > lo ? (fxGet(s, k) - lo) / (hi - lo) : 0.f;
	}
	static void fxSetNorm(LayerSettings& s, int k, float n) {
		if (k == kFxLfModel) {
			s.lfModel = static_cast<float>(core::grownIndex(n < 0.f ? 0.f : (n > 1.f ? 1.f : n), core::kOwnFiltersOld, core::kOwnFilters));
			return;
		}
		float lo, hi;
		bool st;
		fxRange(k, lo, hi, st);
		fxSet(s, k, lo + (hi - lo) * (n < 0.f ? 0.f : (n > 1.f ? 1.f : n)));
	}

	StepLocks lockOn;                                // the locks playing now
	uint32_t fxLockMask[kLayers] = {};               // FX / Level locked, bit k (2026-11-05, son: 17 of them)
	float fxLockValue[kLayers][kFxLockAll] = {};   // their values (the setting's own unit)
	bool lockDirty = false;                          // a lock was written over: apply again
	bool locksOff = false;                           // set aside for an edit or an Undo

	/// What a lock is as text, for the patch ("U_Juno_12", "L_DX7_C3", "U_FX7").
	static const char* lockKey(int id, char* buf, size_t size) {
		LockTarget t = lockTarget(id);
		const char lay = t.layer == kUpper ? 'U' : 'L';
		switch (t.kind) {
			case LK_NATIVE: std::snprintf(buf, size, "%c_%s_%d", lay, kEngines[t.engine].slug, t.index); break;
			case LK_COMMON:
				if (t.index == C_SUSTAIN && sustainMoved(t.engine))  // (29/12) "C5" was another setting there
					std::snprintf(buf, size, "%c_%s_S", lay, kEngines[t.engine].slug);
				else
					std::snprintf(buf, size, "%c_%s_C%d", lay, kEngines[t.engine].slug, t.index);
				break;
			case LK_FX: std::snprintf(buf, size, "%c_FX%d", lay, t.index); break;
			case LK_INS: {  // (ultime v2_b) "U_INS_FILTER_1": the common table's key
				int fx, k;
				core::insertModAt(t.index, fx, k);
				char pre[3] = {lay, '_', 0};
				core::insertModKey(fx, k, pre, buf, size);
				break;
			}
			default: return nullptr;
		}
		return buf;
	}
	/// And back: the id of a key, -1 = unknown (skipped: a later version's patch still loads).
	static int lockOfKey(const char* key) {
		if (!key || (key[0] != 'U' && key[0] != 'L') || key[1] != '_')
			return -1;
		int l = key[0] == 'U' ? kUpper : kLower;
		const char* r = key + 2;
		if (!std::strncmp(r, "FX", 2)) {
			int k = std::atoi(r + 2);
			return k >= 0 && k < kFxLockAll ? fxLock(l, k) : -1;
		}
		if (!std::strncmp(r, "INS_", 4)) {  // (ultime v2_b)
			for (int n = 0; n < core::kInsertModCount; n++) {
				int fx, k;
				if (!core::insertModAt(n, fx, k))
					continue;
				char own[24];
				core::insertModKey(fx, k, "", own, sizeof(own));
				if (!std::strcmp(own, r))
					return insLock(l, n);
			}
			return -1;
		}
		const char* us = std::strchr(r, '_');
		if (!us)
			return -1;
		std::string slug(r, static_cast<size_t>(us - r));
		int e = -1;
		for (int i = 0; i < E_COUNT; i++)
			if (slug == kEngines[i].slug)
				e = i;
		if (e < 0)
			return -1;
		const char* n = us + 1;
		if (n[0] == 'C') {
			int slot = std::atoi(n + 1);
			if (slot == C_SUSTAIN && sustainMoved(e))  // (29/12) a lock of before: what it turned then
				return nativeLock(l, e, sustainBefore(e));
			return slot >= 0 && slot < C_COUNT ? commonLock(l, e, slot) : -1;
		}
		if (n[0] == 'S')  // (29/12)
			return sustainMoved(e) ? commonLock(l, e, C_SUSTAIN) : -1;
		int p = std::atoi(n);
		return p >= 0 && p < kMaxParams ? nativeLock(l, e, p) : -1;
	}
	// --- (lot 7) the slots of the common page that follow the sound (LiveSlots.hpp) ------
	/// Layer `l` is a sound saved before the lot 7: the routes, the lanes and ENERGY aimed at a
	/// slot its engine had not then (commonNew) still move nothing there, as the session was
	/// heard. Over once a hand goes to one of these slots, to ENERGY, aims a route at them or
	/// changes the engine. A bit a lot: 1 = the slots of the lot 7, 2 = those of the envelope
	/// CANOPEE adds (lot 19).
	uint8_t oldCommon[kLayers] = {};
	static uint8_t oldBit(int e, int slot) { return commonAdded(e, slot) ? 2 : 1; }
	/// A hand on slot `slot` of layer `l`: it plays from now on.
	void commonHand(int l, int e, int slot) {
		if (commonNew(e, slot))
			oldCommon[l] = static_cast<uint8_t>(oldCommon[l] & ~oldBit(e, slot));
	}
	/// Slot `slot` of engine `e` moves under a route, a lane, a transition, ENERGY.
	bool commonPlays(int l, int e, int slot) const { return commonMapped(e, slot) && !(commonNew(e, slot) && (oldCommon[l] & oldBit(e, slot))); }
	/// The layer's own filter takes Cutoff / Reso: its MODEL is not OFF and engine `e` has no filter
	/// (the Cutoff of the CZ-101 is its DCW, the DX7's its modulators: their own pages then).
	bool layerFilterTakes(int l, int e, int slot) const {
		return (slot == C_CUTOFF || slot == C_RESO) && core::ownFilterModel(sound.layer[l].lfModel) != 0 &&
		       (!commonMapped(e, slot) || e == E_DX7 || e == E_CZ101);
	}
	/// The locks on live slots now, by layer and engine (the CZ-101, the DX7). Several slots of the
	/// CZ-101 share the levels of its DCW: their moves add up from the sound, in any order.
	struct LiveLocks {
		uint32_t on = 0;        // by slot
		uint32_t moved[2] = {};  // what they moved last, by place in liveScope(): levels, times
		float v[C_COUNT] = {};
	} liveLocks[kLayers][2];
	static constexpr int liveAt(int e) { return e == E_DX7 ? 1 : 0; }
	void liveLocksPlay(int l, int e, bool times) {
		Host& h = hostOf(l, e);
		LiveLocks& k = liveLocks[l][liveAt(e)];
		uint32_t moved = 0;
		auto base = [&](int p) { return baseOf(l, e, p); };
		int id[kLiveScopeMax], n = 0;
		float to[kLiveScopeMax];
		liveScope(e, times, [&](int p) {
			if (n < kLiveScopeMax) {
				id[n] = p;
				to[n++] = base(p);
			}
		});
		for (int slot = 0; slot < C_COUNT; slot++) {
			if (!((k.on >> slot) & 1u) || !commonLive(e, slot) || liveTimes(slot) != times)
				continue;
			LiveSlot s;
			liveSlot(e, slot, base, s);
			const float d = core::hasOffset(k.v[slot]) ? k.v[slot] - 3.f : k.v[slot] - s.shown;
			for (int i = 0; i < s.count; i++)
				for (int j = 0; j < n; j++)
					if (id[j] == s.t[i].param) {
						to[j] += d * s.t[i].way * (h.hi[id[j]] - h.lo[id[j]]);
						moved |= 1u << j;
						break;
					}
		}
		float* seen = layer[l].seen[e];
		for (int j = 0; j < n; j++)
			if (((moved | k.moved[times]) >> j) & 1u) {  // the others keep what a lock of their own put there
				h.set(id[j], to[j]);
				seen[id[j]] = h.get(id[j]);
			}
		k.moved[times] = moved;
		h.heldFollow();
	}
	/// What a hand is turning: the shape its slot had when it came to it, so that a turn to the
	/// stop and back gives the sound back and no rounding adds up. Not saved; another hand, a
	/// sound, an Undo on these params: a new gesture.
	struct LiveHand {
		int engine = -1, which = 0;
		LiveSlot from;
		float base[LiveSlot::kMax] = {}, wrote[LiveSlot::kMax] = {};
		float at = 0.f;
	} liveHand[kLayers][C_COUNT];
	/// Live slot `slot` of the sound layer `l` edits, by hand or by a lane: to `v` (0..1), or by `v` from
	/// where it is (`by`). Between locksAside() and sync(l), as any edit of a host. False: nothing to
	/// move in this sound.
	bool liveMove(int l, int slot, float v, bool by) {
		const int e = editedEngine(l), which = editSnap(l);
		Host& h = hostOf(l, e);
		const float* x = snap(l, which).v;
		LiveHand& m = liveHand[l][slot];
		LiveSlot now;
		liveSlot(e, slot, [x](int p) { return x[p]; }, now);
		commonHand(l, e, slot);
		if (now.count == 0)
			return false;
		bool same = m.engine == e && m.which == which && m.from.sameParams(now);
		for (int k = 0; k < now.count && same; k++)
			same = x[now.t[k].param] == m.wrote[k];
		if (!same) {
			m.engine = e;
			m.which = which;
			m.from = now;
			m.at = now.shown;
			for (int k = 0; k < now.count; k++)
				m.base[k] = x[now.t[k].param];
		}
		const float want = by ? m.at + v : v;
		m.at = want < 0.f ? 0.f : (want > 1.f ? 1.f : want);
		const float d = m.at - m.from.shown;
		for (int k = 0; k < m.from.count; k++) {
			const int p = m.from.t[k].param;
			float to = m.base[k] + d * m.from.t[k].way * (h.hi[p] - h.lo[p]);
			to = to < h.lo[p] ? h.lo[p] : (to > h.hi[p] ? h.hi[p] : to);
			if (h.stepped(p))
				to = std::round(to);
			m.wrote[k] = to;
			// Start at the edited end, so the blend cannot clip a full turn.
			if (sameEngineB(l)) {
				layer[l].seen[e][p] = x[p];
				layer[l].morphShown = -1.f;
			}
			h.set(p, to);
		}
		h.heldFollow();
		return true;
	}
	/// Slot `slot` of snapshot `which` of layer `l` has nothing to move: written "--".
	bool commonEmpty(int l, int which, int slot) const {
		const Snapshot& s = snap(l, which);
		if (s.engine < 0 || s.engine >= E_COUNT || !commonMapped(s.engine, slot))
			return true;
		if (!commonLive(s.engine, slot))
			return false;
		LiveSlot v;
		liveSlot(s.engine, slot, [&s](int p) { return s.v[p]; }, v);
		return v.count == 0;
	}
	/// Where slot `slot` of host `h` plays now (0..1), the locks and the jacks in it.
	static float commonPlayed(const Host& h, int slot) {
		if (commonLive(h.engine, slot)) {
			LiveSlot v;
			liveSlot(h.engine, slot, [&h](int p) { return h.get(p); }, v);
			return v.shown;
		}
		const Slot& s = kCommon[h.engine].slot[slot];
		if (s.count == 0)
			return 0.f;
		const float n = h.norm(s.t[0].param);
		return s.t[0].invert ? 1.f - n : n;
	}
	/// A hand on ENERGY: it opens and closes every sound (oldCommon).
	void energyHand(float v) {
		energyOwn = v;
		for (uint8_t& old : oldCommon)
			old = 0;
	}
	/// The value 0..1 a lock would start from on this step: what plays now.
	float lockStart(int id) const {
		return lockBaseIn(id, sound, [this](int l, int e, int p) { return baseOf(l, e, p); });
	}
	template <class Base>
	float lockBaseIn(int id, const Sound& preset, Base base) const {
		LockTarget t = lockTarget(id);
		switch (t.kind) {
			case LK_NATIVE: {
				const Host& h = hostOf(t.layer, t.engine);
				return h.lockNorm(t.index, base(t.layer, t.engine, t.index));
			}
			case LK_COMMON: {
				if (commonLive(t.engine, t.index)) {  // (lot 7)
					LiveSlot s;
					liveSlot(t.engine, t.index, [&](int p) { return base(t.layer, t.engine, p); }, s);
					return s.shown;
				}
				const Slot& s = kCommon[t.engine].slot[t.index];
				if (s.count == 0)
					return 0.f;
				const Host& h = hostOf(t.layer, t.engine);
				int p = s.t[0].param;
				float lo = h.lo[p], hi = h.hi[p];
				float n = hi > lo ? (base(t.layer, t.engine, p) - lo) / (hi - lo) : 0.f;
				return s.t[0].invert ? 1.f - n : n;
			}
			case LK_FX: return fxNorm(preset.layer[t.layer], t.index);
			case LK_INS: {  // (ultime v2_b) the setting as the sound holds it
				int fx, k;
				core::insertModAt(t.index, fx, k);
				float lo, hi;
				bool st;
				core::insertModRange(preset.layer[t.layer].ins, fx, k, lo, hi, st);
				return hi > lo ? (preset.layer[t.layer].ins.p[fx][k] - lo) / (hi - lo) : 0.f;
			}
			default: return 0.f;
		}
	}
	// Migrate only if the stored float returns the identical value. A line
	// with slides needs its original interpolation, including rounding.
	void importStepLocks(Seq::Step* line, const Sound& preset, float amount) const {
		for (int i = 0; i < Seq::kSteps; ++i)
			if (line[i].glide) return;
		auto base = [&](int l, int e, int p) {
			const auto& a = preset.a[l];
			const auto& b = preset.b[l];
			if (a.engine != e) return b.v[p];
			if (b.engine != e) return a.v[p];
			return hostOf(l, e).stepped(p) ? (amount < 0.5f ? a.v[p] : b.v[p]) : a.v[p] + (b.v[p] - a.v[p]) * amount;
		};
		for (int i = 0; i < Seq::kSteps; ++i) {
			auto& locks = line[i].locks;
			for (int j = 0; j < StepLocks::kMax; ++j) {
				const int id = locks.id[j];
				if (id < 0 || core::hasOffset(locks.value[j])) continue;
				const auto t = lockTarget(id);
				if (t.kind == LK_NONE || t.kind == LK_INS || lockJumps(id)) continue;
				if ((t.kind == LK_NATIVE || t.kind == LK_COMMON) &&
				    preset.a[t.layer].engine != t.engine && preset.b[t.layer].engine != t.engine) continue;
				const float x = lockBaseIn(id, preset, base);
				const float stored = core::stepStore(x, locks.value[j]);
				if (core::stepPlay(x, stored) == locks.value[j]) locks.value[j] = stored;
			}
		}
	}
	float stepStored(int id, float v) const { return core::stepStore(lockStart(id), v, lockJumps(id)); }
	float stepPlayed(int id, float v) const { return core::hasOffset(v) ? core::stepPlay(lockStart(id), v) : v; }
	void lockApply(int id, float v, bool on) {
		LockTarget t = lockTarget(id);
		if (t.kind != LK_COMMON) v = stepPlayed(id, v);
		switch (t.kind) {
			case LK_NATIVE: {
				if (!plays(t.layer, t.engine))
					return;
				Host& h = hostOf(t.layer, t.engine);
				int p = t.index;
				if (!h.sound(p))
					return;
				h.set(p, on ? h.lockValue(p, v) : baseOf(t.layer, t.engine, p));
				layer[t.layer].seen[t.engine][p] = h.get(p);
				break;
			}
			case LK_COMMON: {
				if (commonLive(t.engine, t.index)) {  // (lot 7) all those of the engine together
					LiveLocks& k = liveLocks[t.layer][liveAt(t.engine)];
					const uint32_t bit = 1u << t.index;
					k.on = on ? k.on | bit : k.on & ~bit;
					k.v[t.index] = v;
					if (plays(t.layer, t.engine))
						liveLocksPlay(t.layer, t.engine, liveTimes(t.index));
					return;
				}
				if (!plays(t.layer, t.engine))
					return;
				Host& h = hostOf(t.layer, t.engine);
				const Slot& s = kCommon[t.engine].slot[t.index];
				if (s.count == 0)
					return;
				// Clamp each target independently, even when the first is at its limit.
				auto baseNorm = [&](int p) {
					float lo = h.lo[p], hi = h.hi[p];
					return hi > lo ? (baseOf(t.layer, t.engine, p) - lo) / (hi - lo) : 0.f;
				};
				float want = s.t[0].invert ? 1.f - v : v;
				float d = core::hasOffset(v) ? (s.t[0].invert ? 3.f - v : v - 3.f) : want - baseNorm(s.t[0].param);
				for (int k = 0; k < s.count; k++) {
					int p = s.t[k].param;
					if (on)
						h.setNorm(p, baseNorm(p) + (s.t[k].invert == s.t[0].invert ? d : -d));
					else
						h.set(p, baseOf(t.layer, t.engine, p));
					layer[t.layer].seen[t.engine][p] = h.get(p);
				}
				break;
			}
			case LK_FX: {
				uint32_t bit = 1u << t.index;
				if (on) {
					LayerSettings tmp = sound.layer[t.layer];
					fxSetNorm(tmp, t.index, v);
					fxLockValue[t.layer][t.index] = fxGet(tmp, t.index);
					fxLockMask[t.layer] |= bit;
				}
				else
					fxLockMask[t.layer] &= ~bit;
				break;
			}
			case LK_INS: {  // (ultime v2_b) played by insPlay() each sample, nothing written
				if (on) {
					int fx, k;
					core::insertModAt(t.index, fx, k);
					float lo, hi;
					bool st;
					core::insertModRange(sound.layer[t.layer].ins, fx, k, lo, hi, st);
					float x = lo + (hi - lo) * (v < 0.f ? 0.f : (v > 1.f ? 1.f : v));
					insLockValue[t.layer][t.index] = st ? std::round(x) : x;
				}
				insLockOn[t.layer][t.index] = on;
				break;
			}
			default: break;
		}
	}
	// (ultime v2_b) The insert's main settings as the locks and the MOD jacks play
	// them (by place of core/InsertMod.hpp); nothing set = Insert::play never called.
	float insLockValue[kLayers][core::kInsertModCount] = {};
	bool insLockOn[kLayers][core::kInsertModCount] = {};
	float insMod[kLayers][core::kInsertModCount] = {};
	bool insModOn[kLayers][core::kInsertModCount] = {};
	/// Setting at place `n` of layer `l`'s insert as it plays (the lock, the jacks), in its units.
	float insPlayed(int l, int n) const {
		int fx, k;
		if (!core::insertModAt(n, fx, k))
			return 0.f;
		float v = insLockOn[l][n] ? insLockValue[l][n] : sound.layer[l].ins.p[fx][k];
		if (insModOn[l][n]) {
			float lo, hi;
			bool st;
			core::insertModRange(sound.layer[l].ins, fx, k, lo, hi, st);
			v += insMod[l][n];
			v = v < lo ? lo : (v > hi ? hi : v);
			if (st)
				v = std::round(v);
		}
		return v;
	}
	/// Each sample, before the layer's insert: what its locks and jacks play of
	/// the effect chosen (Insert::play: this sample only).
	void insPlay(int l) {
		core::Insert& ins = layer[l].ins;
		if (ins.s.fx == core::IFX_NONE)
			return;
		for (int m = 0; m < core::kInsertMain; m++) {
			int n = ins.s.fx * core::kInsertMain + m, fx, k;
			if ((insLockOn[l][n] || insModOn[l][n]) && core::insertModAt(n, fx, k))
				ins.play(fx, k, insPlayed(l, n));
		}
	}
	/// A step plays with these locks (the sequence, NoteSink): what the step
	/// before locked and this one does not goes back, this one's are set.
	void sinkLocks(const core::LockList<8>* locks) override {
		lockGlideEnd(locks);  // (lot 0812F, glisse) a slide of the step before ends
		for (int i = 0; i < StepLocks::kMax; i++) {
			int id = lockOn.id[i];
			if (id >= 0 && (!locks || !locks->has(id)))
				lockApply(id, 0.f, false);
		}
		lockOn.clear();
		if (locks)
			lockOn = *locks;
		if (!locksOff)
			for (int i = 0; i < StepLocks::kMax; i++)
				if (lockOn.id[i] >= 0)
					lockApply(lockOn.id[i], lockOn.value[i], true);
	}
	/// The locks playing, set aside (the hosts as the snapshots have them),
	/// for an edit of the sound or an Undo; locksBack() puts them again.
	void locksAside() {
		// (2026-11-05) The filters a transition or CANOPEE's ENERGY opened, back
		// to the snapshots first: an edit gets the sound, not the rise (it comes
		// back at the next pass).
		if (transApplied) {
			int rs = arp.rateShift;
			transitionRestore();
			arp.rateShift = rs;
		}
		modAside();  // the MOD jacks first: they play over the locks
		for (int i = 0; i < StepLocks::kMax; i++)
			if (lockOn.id[i] >= 0)
				lockApply(lockOn.id[i], 0.f, false);
		lockGlideEnd(nullptr);  // (lot 0812F) what a slide put on goes too
		locksOff = true;
	}
	// --- (lot 0812F, glisse, G2) the locks that slide ------------------------------------
	// A step that slides (Seq::Step::glide) takes its locks (lockOn) to the next
	// step's (lockNext) over its length, every 16 samples (lockApply). A lock
	// the next step has and this one not slides from the sound's value.
	core::GlideClock lockGlide;    // in samples
	core::TickSamples lockTickS;   // a tick of CANOPEE's clock in samples (measured)
	StepLocks lockNext;
	/// The step that just played slides to `next` over `ticks` (nullptr: not).
	void sinkGlide(const core::LockList<8>* next, int ticks) override {
		if (!next || ticks <= 0) {
			lockGlide.stop();
			return;
		}
		double tickS = lockTickS.last > 0.0 ? lockTickS.last
		                                    : static_cast<double>(sampleRate) * 60.0 / ((bpm > 1.f ? bpm : 120.f) * 24.0 * core::rateSpeed(rateKnob));
		lockNext = *next;
		lockGlide.start(tickS * ticks);
	}
	/// A setting that never slides (a switch, a number of steps).
	bool lockJumps(int id) const {
		LockTarget t = lockTarget(id);
		switch (t.kind) {
			case LK_NATIVE: return hostOf(t.layer, t.engine).stepped(t.index);
			case LK_COMMON: {
				if (commonLive(t.engine, t.index))
					return false;  // (lot 7) steps of 1 in 99
				const Slot& s = kCommon[t.engine].slot[t.index];
				return s.count == 0 || hostOf(t.layer, t.engine).stepped(s.t[0].param);
			}
			case LK_FX: {
				float lo, hi;
				bool st = false;
				fxRange(t.index, lo, hi, st);
				return st;
			}
			case LK_INS: {
				int fx, k;
				core::insertModAt(t.index, fx, k);
				float lo, hi;
				bool st = true;
				core::insertModRange(sound.layer[t.layer].ins, fx, k, lo, hi, st);
				return st;
			}
			default: return true;
		}
	}
	void lockGlideApply() {
		core::glideLocks(lockOn, lockNext, lockGlide.phase(), [this](int id) { return lockStart(id); }, [this](int id) { return lockJumps(id); },
		                 [this](int id, float v) { lockApply(id, v, true); });
	}
	/// The slide stops: what it put on that neither the step before nor `keep`
	/// (the step that plays now) locks goes back to the sound.
	void lockGlideEnd(const core::LockList<8>* keep) {
		if (!lockGlide.on)
			return;
		lockGlide.stop();
		for (int i = 0; i < StepLocks::kMax; i++) {
			int id = lockNext.id[i];
			if (id >= 0 && !lockOn.has(id) && (!keep || !keep->has(id)))
				lockApply(id, 0.f, false);
		}
	}
	void locksBack() {
		locksOff = false;
		for (int i = 0; i < StepLocks::kMax; i++)
			if (lockOn.id[i] >= 0)
				lockApply(lockOn.id[i], lockOn.value[i], true);
		modOff = false;
		modPass();
	}

	// --- the assignable jacks (core/ModIn.hpp) ------------------------------------------
	// What a MOD jack aims at is a `ref` of CANOPEE's, as a lock is an id:
	//   native   a param of an engine in a layer: the lock's own id
	//            (nativeLock), saved by the lock's key ("U_Juno_6"); it moves
	//            only while that engine plays in that layer, as a lock;
	//   layer    kModLayerRef + element * 100 + k, the element UPPER (0), LOWER
	//            (1) or the sound edited (2, "*": the layer LAYER chose, and for
	//            the common page its snapshot In / Out chose); k = a slot of the
	//            common page (0-7: its engine's own params, as the page moves
	//            them), MK_FX + the FX tab and Level, MK_OCTAVE, MK_SEMI,
	//            MK_DETUNE (the engine's master tune, A and B);
	//   machine  kModMachineRef + MM_*: balance, ENERGY, the split points, the
	//            Gate of the sequence and of the arpeggiator.
	// The surface (PushCanopee.hpp) hands each jack's ref and offset (`modHit`,
	// in the units of its ModTarget: a native and a common slot over 0..1, the
	// others in their own) at every sample; modPass() puts them where they play,
	// every 16 samples: into the params of the hosts (as a lock, `seen` kept so
	// that the snapshots never get them, and taken back before the next pass),
	// and into offsets the audio reads (FX, Level, octave, balance...). Nothing
	// is written into the sound, the scenes or the bank.
	static constexpr int kModLayerRef = 20000, kModMachineRef = 30000;  // (2026-12-25) under kLockNativeHi4
	static constexpr int kModEdited = 2;  // the element "*": the sound edited
	// (2026-11-05, son) MK_FX + the twelve settings of before, then OCTAVE,
	// SEMI, DETUNE where they were; the detail of the echo and the reverb after
	// them (MK_FX2 + k - kFxBefore). mkOfFx / fxOfMk go from one to the other.
	enum ModLayerK { MK_FX = 10, MK_OCTAVE = MK_FX + kFxBefore, MK_SEMI, MK_DETUNE, MK_FX2 };
	static constexpr int mkOfFx(int k) { return k < kFxBefore ? MK_FX + k : MK_FX2 + k - kFxBefore; }
	static constexpr int fxOfMk(int mk) {
		return mk >= MK_FX && mk < MK_FX + kFxBefore ? mk - MK_FX : (mk >= MK_FX2 && mk < MK_FX2 + kFxLockAll - kFxBefore ? mk - MK_FX2 + kFxBefore : -1);
	}
	enum ModMachineK { MM_BALANCE, MM_ENERGY, MM_SPLIT, MM_VELSPLIT, MM_SEQGATE, MM_ARPGATE, MM_COUNT };
	static int modLayerRef(int el, int k) { return kModLayerRef + el * 100 + k; }
	static int modMachineRef(int k) { return kModMachineRef + k; }
	/// (v2 moteurs) Elements 0-2 of 100 refs each: under the third range of native locks (21000).
	static bool modIsLayer(int ref) { return ref >= kModLayerRef && ref < kModLayerRef + 1000; }

	core::ModIn mod;  // the jacks: mod.a is what is assigned (Undo), the rest is the cables
	core::Live liveSet;  // the LIVE page of the surface (core/Live.hpp): liveSet.a in the Undo
	struct ModHit {
		int ref = -1;        // the target, -1 = the jack does nothing now
		float offset = 0.f;  // in the units of its ModTarget
		// (corr2 onde, O15, U43) a route of VEL / ENV: its source (-1 = none, a jack,
		// another source), curve and depth (of its target's units at a source of 1),
		// for an engine that takes it voice by voice (Host::voiceParam).
		int src = -1;
		int curve = 0;
		float depth = 0.f;
	};
	/// The four jacks, then (2026-11-05) the routes of MOD (the gesture).
	static constexpr int kModHits = core::kModIns + core::kModRoutes;
	ModHit modHit[kModHits];
	// The params of the hosts the last pass moved, taken back at the next one
	// (unless something else wrote them since: a lock, the morph, an edit).
	struct ModWrite {
		int layer, engine, param;
		float under, written;
		float raw;  // (corrmod, M11) the sum before the param's range: +100 % and -100 % cancel in any order
	};
	static constexpr int kModWritesMax = 256;  // 4 jacks x 2 hosts x 6 targets; (lot 7) x 32 on the CZ-101
	ModWrite modWrites[kModWritesMax];
	int modWriteCount = 0;
	bool modOff = false;  // set aside (an edit of the sound, an Undo kept)
	// The offsets the audio reads (the settings that are no param of a host).
	float modFx[kLayers][kFxLockAll] = {};
	uint32_t modFxMask[kLayers] = {};
	float modOct[kLayers] = {}, modSemi[kLayers] = {};
	float modBalance = 0.f, modEnergy = 0.f, modSplit = 0.f, modVelSplit = 0.f;
	// For the CV OUT: the notes to the layers (after the arpeggiator and the
	// sequence), each layer's loudness.
	int notesOn = 0, lastNote = 60, lastVel = 100;
	// (corr2 melodie, M1) The musical mute (COMMUN contract 1): set by the module from
	// Instrument::notesOff while Core mutes it musically: no NEW note (the pads, the
	// lines, the arpeggio, a link, the cable); the note-offs pass, the releases play.
	bool notesOff = false;
	// (lot6) The velocity of the notes started meanwhile: those a line still holds for a sixteenth
	// or more at the first sixteenth heard after the unmute start there (a chord of four bars
	// came back only with the next one).
	uint8_t behindVel[128] = {};
	bool behindAny = false;
	/// Only a note not counted yet: one that sounded since before the mute, struck by another
	/// line or the hand meanwhile, was counted twice, let go once, and never ended.
	void behindIn(int64_t tick) {
		int due[128] = {};  // who holds each note now
		for (const Seq* q : {&seq, &seqLo, &seqMel})
			for (int i = 0; i < q->soundingCount; i++)
				if (q->sounding[i] >= 0 && q->sounding[i] < 128)
					due[q->sounding[i]]++;
		for (int n = 0; n < 128; n++)
			due[n] += linkDirectHeld[n] + (arp.on ? 0 : held[n]);
		auto line = [&](Seq& q, NoteSink& sink) {
			for (int i = 0; i < q.soundingCount; i++) {
				const int n = q.sounding[i];
				if (n >= 0 && n < 128 && behindVel[n] && refs[n] < due[n] && q.soundOff[i] - tick >= machine::kTicksPerStep)
					sink.sinkOn(n, behindVel[n]);
			}
		};
		line(seq, seqSink());
		if (!loMute)
			line(seqLo, loSink);
		line(seqMel, melSink);
		std::memset(behindVel, 0, sizeof(behindVel));
		behindAny = false;
	}
	float envFollow[kLayers] = {};
	float envAttack = 0.f, envRelease = 0.f;

	/// An integer setting with a MOD offset, in its range.
	static int modInt(int v, float offset, int lo, int hi) {
		int x = v + static_cast<int>(std::lround(offset));
		return x < lo ? lo : (x > hi ? hi : x);
	}
	/// The layer of a layer ref ("*": the layer edited), -1 = none. (2026-11-04
	/// fix) S2 in MORPH: UPPER, whose B is SON 2 (LOWER rests).
	int modLayerOf(int ref) const {
		if (!modIsLayer(ref))
			return -1;
		int el = (ref - kModLayerRef) / 100;
		if (el == kLower && combine() == CB_MORPH)
			return kUpper;
		return el == kModEdited ? focus : (el < kLayers ? el : -1);
	}
	/// A layer ref of S2 while COMBINE is MORPH: SON 2 is UPPER's B (2026-11-04 fix).
	bool modSonB(int ref) const { return modIsLayer(ref) && (ref - kModLayerRef) / 100 == kLower && combine() == CB_MORPH; }
	/// (lot1512 liste) The engine a layer ref plays on now (-1: not a layer ref).
	int modRefEngine(int ref) const {
		const int l = modLayerOf(ref);
		if (l < 0)
			return -1;
		if (modSonB(ref))
			return sound.b[kUpper].engine >= 0 ? sound.b[kUpper].engine : sound.a[kUpper].engine;
		return sound.a[l].engine;
	}
	/// (lot1512 liste) A slot of the common page (Cutoff, Reso, Env Amt...) aimed at on a
	/// layer whose engine has nothing there (the DX7 has no filter): the slot; -1 = it does
	/// something (or is no common slot). A MOD or a CV there moved nothing, silently.
	int modRefDeadSlot(int ref) const {
		if (!modIsLayer(ref))
			return -1;
		const int k = (ref - kModLayerRef) % 100;
		const int e = modRefEngine(ref);
		// (lot2012 niveaux3) Cutoff / Reso taken by the layer's own filter (its MODEL not OFF,
		// as modApply): they do something (a LADDER moved 38 dB by a CV said "DX7: no filter").
		const int l = modLayerOf(ref);
		if ((k == C_CUTOFF || k == C_RESO) && l >= 0 && l < kLayers && core::ownFilterModel(sound.layer[l].lfModel) != 0)
			return -1;
		return l >= 0 && l < kLayers && k >= 0 && k < C_COUNT && e >= 0 && e < E_COUNT && !commonPlays(l, e, k) ? k : -1;
	}
	/// The host of SON 2 in MORPH (UPPER's B: its own host, or A's on the same engine).
	Host& sonBHost() { return hostOf(kUpper, sound.b[kUpper].engine >= 0 ? sound.b[kUpper].engine : sound.a[kUpper].engine); }
	const Host& sonBHost() const { return hostOf(kUpper, sound.b[kUpper].engine >= 0 ? sound.b[kUpper].engine : sound.a[kUpper].engine); }
	/// Where a param of engine `e` keyed on layer `l` plays, -1 = nowhere. (2026-11-04
	/// fix) Keyed on LOWER (SON 2 before MORPH) while COMBINE is MORPH: UPPER, when
	/// it is SON 2's engine (UPPER's B); nowhere otherwise (LOWER rests).
	int nativeLayer(int l, int e) const {
		if (l < 0 || l >= kLayers || e < 0 || e >= E_COUNT)
			return -1;
		if (l == kLower && combine() == CB_MORPH)
			return sound.b[kUpper].engine == e ? kUpper : -1;  // LOWER rests: SON 2's engine, or nowhere
		return plays(l, e) ? l : -1;
	}
	// (corr2 onde, O15, U43) The hit of the pass being placed when it is a route of
	// VEL / ENV (nullptr otherwise), the sign of the target (an inverted slot of the
	// common page), and the hosts that took routes voice by voice (let go at the next pass).
	const ModHit* voiceHit = nullptr;
	float voiceSign = 1.f;
	struct VoiceTook {
		int layer, engine;
	};
	static constexpr int kVoiceTookMax = 16;
	VoiceTook voiceTook[kVoiceTookMax];
	int voiceTookCount = 0;
	/// Host `e` of layer `l` takes param `p` voice by voice from the hit placed now.
	bool voiceTake(int l, int e, Host& h, int p) {
		if (!voiceHit || !(core::noteSource(voiceHit->src) ? h.noteParam(p) : h.voiceParam(p)))
			return false;
		bool seen = false;
		for (int i = 0; i < voiceTookCount && !seen; i++)
			seen = voiceTook[i].layer == l && voiceTook[i].engine == e;
		if (!seen) {
			if (voiceTookCount >= kVoiceTookMax)
				return false;
			voiceTook[voiceTookCount++] = VoiceTook{l, e};
			using MS = core::ModSources;
			const int a = mod.src.attack, d = mod.src.decay;
			h.noteMod = &mod.src.note1;  // (parnote)
			h.noteBpm = bpm;
			h.noteShow = &mod.src.now[core::MSRC_NENV];
			h.voiceRoutesBegin(MS::kAttack[a < 0 ? 0 : (a >= MS::kTimes ? MS::kTimes - 1 : a)], MS::kDecay[d < 0 ? 0 : (d >= MS::kTimes ? MS::kTimes - 1 : d)]);
		}
		h.voiceRoute(p, voiceHit->src, voiceHit->curve, voiceSign * voiceHit->depth);
		if (voiceMovedCount < kVoiceMovedMax)  // (lot1512 son, 10) the display's '~' for it
			voiceMoved[voiceMovedCount++] = VoiceMoved{static_cast<int16_t>(l), static_cast<int16_t>(e), static_cast<int16_t>(p)};
		return true;
	}
	// (lot1512 son, 10) The params a route of VEL / ENV took voice by voice: the pass being built,
	// and the last whole pass (what modMoves shows: the '~' lights for them too).
	struct VoiceMoved {
		int16_t layer = -1, engine = -1, param = -1;
	};
	static constexpr int kVoiceMovedMax = 16;
	VoiceMoved voiceMoved[kVoiceMovedMax], voiceShown[kVoiceMovedMax];
	int voiceMovedCount = 0, voiceShownCount = 0;
	/// Param `p` of engine `e` in layer `l` moved by `n` of its travel (0..1).
	void modWrite(int l, int e, int p, float n) {
		Host& h = hostOf(l, e);
		if (!h.sound(p))
			return;
		if (voiceTake(l, e, h, p))  // (corr2 onde, O15) each voice its own VEL / ENV
			return;
		if (n == 0.f)
			return;
		// (moteurs 5) a MODEL whose list grew: a jack or a link goes over the entries of before, as it did
		// (core/ModSpan.hpp), unless the sound itself stands on one added since.
		float span = h.hi[p] - h.lo[p], top = h.hi[p];
		if (h.grown(p)) {
			span = static_cast<float>(h.stepsBefore(p) - 1);
			top = baseOf(l, e, p) <= h.lo[p] + span + 1e-3f ? h.lo[p] + span : h.hi[p];
		}
		for (int i = 0; i < modWriteCount; i++) {
			ModWrite& w = modWrites[i];
			if (w.layer == l && w.engine == e && w.param == p) {
				w.raw += n * span;
				h.set(p, w.raw < top ? w.raw : top);
				w.written = h.get(p);
				layer[l].seen[e][p] = w.written;
				return;
			}
		}
		if (modWriteCount >= kModWritesMax)
			return;
		ModWrite& w = modWrites[modWriteCount++];
		w.layer = l;
		w.engine = e;
		w.param = p;
		w.under = h.get(p);
		w.raw = w.under + n * span;
		h.set(p, w.raw < top ? w.raw : top);
		w.written = h.get(p);
		layer[l].seen[e][p] = w.written;
	}
	/// The params the last pass moved, back to what they were under it.
	void modUnwrite() {
		for (int i = 0; i < modWriteCount; i++) {
			const ModWrite& w = modWrites[i];
			Host& h = hostOf(w.layer, w.engine);
			if (h.get(w.param) != w.written)
				continue;  // written since (a lock, the morph): that is what plays now
			h.set(w.param, w.under);
			layer[w.layer].seen[w.engine][w.param] = h.get(w.param);
		}
		modWriteCount = 0;
	}
	/// A slot of the common page moved on host `h` of layer `l`, as the page
	/// moves it (each target by the first one's move, an inverted one the other way).
	void modCommon(int l, const Host& h, int slot, float n) {
		if (!commonPlays(l, h.engine, slot))
			return;
		if (commonLive(h.engine, slot)) {  // (lot 7)
			if (n == 0.f)
				return;
			LiveSlot live;
			liveSlot(h.engine, slot, [&h](int p) { return h.get(p); }, live);
			for (int k = 0; k < live.count; k++)
				modWrite(l, h.engine, live.t[k].param, n * live.t[k].way);
			hostOf(l, h.engine).heldFollow();
			return;
		}
		const Slot& s = kCommon[h.engine].slot[slot];
		for (int k = 0; k < s.count; k++) {
			voiceSign = s.t[k].invert ? -1.f : 1.f;  // (corr2 onde, O15)
			modWrite(l, h.engine, s.t[k].param, s.t[k].invert ? -n : n);
		}
		voiceSign = 1.f;
	}
	/// (parnote) What a setting of a layer that is no param of an engine is for a voice: the
	/// ownpoly::VoiceTarget and its unit (semitones, a part of the loudness, -1..1) for one of
	/// the setting's; -1 = none.
	int noteTarget(int l, int k, float& unit) const {
		unit = 1.f;
		if (k == MK_SEMI)
			return ownpoly::VP_PITCH;
		if (k == MK_OCTAVE)
			return unit = 12.f, ownpoly::VP_PITCH;
		if (k == mkOfFx(kFxFine))
			return unit = 0.01f, ownpoly::VP_PITCH;
		if (k == mkOfFx(kFxPan))
			return ownpoly::VP_PAN;
		if (k == mkOfFx(kFxLevel)) {
			const float lv = fxPlayed(l, kFxLevel);
			return unit = 1.f / (lv > 0.05f ? lv : 0.05f), ownpoly::VP_GAIN;
		}
		return -1;
	}
	/// (parnote) A source PER NOTE does something on `ref` now: an engine that plays there reads
	/// it voice by voice (the same roads as modPass()).
	bool noteRefTakes(int ref) const {
		if (ref < 0)
			return false;
		if (isNativeRef(ref)) {
			const LockTarget t = lockTarget(ref);
			const int nl = t.kind == LK_NATIVE ? nativeLayer(t.layer, t.engine) : -1;
			if (nl < 0)
				return false;
			const Host& h = hostOf(nl, t.engine);
			return h.sound(t.index) && h.noteParam(t.index);
		}
		const int l = modLayerOf(ref);
		if (l < 0 || ref >= kModMachineRef)
			return false;
		const int k = (ref - kModLayerRef) % 100;
		const bool edited = (ref - kModLayerRef) / 100 == kModEdited, sonB = modSonB(ref);
		auto takes = [&](const Host& h) {
			float unit;
			const int v = k < C_COUNT || k == MK_DETUNE ? -1 : noteTarget(l, k, unit);
			if (v >= 0)
				return h.noteParam(v);
			if (k == MK_DETUNE)
				return kCommon[h.engine].detune >= 0 && h.noteParam(kCommon[h.engine].detune);
			if (k >= C_COUNT)
				return false;
			const Slot& s = kCommon[h.engine].slot[k];
			for (int i = 0; i < s.count; i++)
				if (h.sound(s.t[i].param) && h.noteParam(s.t[i].param))
					return true;
			return false;
		};
		if (edited && k < C_COUNT)
			return takes(hostOf(l, editedEngine(l)));
		if (sonB)
			return takes(sonBHost());
		const Host* b = const_cast<Canopee*>(this)->hostB(l);
		return takes(hostA(l)) || (b && takes(*b));
	}
	/// Every 16 samples: the jacks where they play.
	void modPass() {
		modUnwrite();
		// (corr2 onde, O15) the routes voice by voice of the pass before let go
		for (int i = 0; i < voiceTookCount; i++)
			hostOf(voiceTook[i].layer, voiceTook[i].engine).voiceRoutesBegin(0.005f, 0.3f);
		if (voiceTookCount > 0)
			for (int k = 0; k < core::kNoteSources; k++)  // (parnote) the display: 0 when no note's is read
				if (!mod.anyRoute(core::MSRC_NENV + k))
					mod.src.now[core::MSRC_NENV + k] = 0.f;
		voiceTookCount = 0;
		for (int i = 0; i < voiceMovedCount; i++)  // (lot1512 son, 10)
			voiceShown[i] = voiceMoved[i];
		voiceShownCount = voiceMovedCount;
		voiceMovedCount = 0;
		voiceHit = nullptr;
		for (int l = 0; l < kLayers; l++) {
			modFxMask[l] = 0;
			modOct[l] = modSemi[l] = 0.f;
		}
		modBalance = modEnergy = modSplit = modVelSplit = 0.f;
		arp.gateMod = seq.gateMod = 0.f;
		std::memset(insModOn, 0, sizeof(insModOn));  // (ultime v2_b)
		if (modOff)
			return;
		for (int s = 0; s < kModHits; s++) {
			int ref = modHit[s].ref;
			float n = modHit[s].offset;
			// (corr2 onde, O15) a route of VEL / ENV on an engine's param or a slot of
			// the common page goes on at 0 too (the voices hold their own values)
			voiceHit = modHit[s].src >= 0 && (isNativeRef(ref) || (modIsLayer(ref) && (ref - kModLayerRef) % 100 < C_COUNT)) ? &modHit[s] : nullptr;
			if (modHit[s].src >= 0 && core::noteSource(modHit[s].src)) {  // (parnote) voice by voice, or nothing
				if (ref >= 0)
					notePass(modHit[s]);
				continue;
			}
			if (ref < 0 || (n == 0.f && !voiceHit))
				continue;
			if (isInsRef(ref)) {  // (ultime v2_b) a main setting of a layer's insert
				LockTarget t = lockTarget(ref);
				if (t.kind == LK_INS) {
					insMod[t.layer][t.index] = (insModOn[t.layer][t.index] ? insMod[t.layer][t.index] : 0.f) + n;
					insModOn[t.layer][t.index] = true;
				}
				continue;
			}
			if (isNativeRef(ref)) {  // (fusion) both ranges
				LockTarget t = lockTarget(ref);
				int nl = t.kind == LK_NATIVE ? nativeLayer(t.layer, t.engine) : -1;
				if (nl >= 0)
					modWrite(nl, t.engine, t.index, n);
				continue;
			}
			if (ref >= kModMachineRef) {
				switch (ref - kModMachineRef) {
					case MM_BALANCE: modBalance += n; break;
					case MM_ENERGY: modEnergy += n; break;
					case MM_SPLIT: modSplit += n; break;
					case MM_VELSPLIT: modVelSplit += n; break;
					case MM_SEQGATE: seq.gateMod += n; break;
					case MM_ARPGATE: arp.gateMod += n; break;
					default: break;
				}
				continue;
			}
			int l = modLayerOf(ref);
			if (l < 0)
				continue;
			int k = (ref - kModLayerRef) % 100;
			bool edited = (ref - kModLayerRef) / 100 == kModEdited;
			bool sonB = modSonB(ref);  // S2 in MORPH: UPPER's B alone
			if (k < C_COUNT) {
				// (lot2012 filtres2) Cutoff / Reso of an engine with no filter (DX7...): the
				// layer's own filter takes them while its MODEL is not OFF (else nothing, as before).
				if (layerFilterTakes(l, edited ? editedEngine(l) : (sonB ? sonBHost().engine : hostA(l).engine), k)) {
					const int f = k == C_CUTOFF ? kFxLfCut : kFxLfReso;
					const uint32_t bit = 1u << f;
					modFx[l][f] = ((modFxMask[l] & bit) ? modFx[l][f] : 0.f) + n;
					modFxMask[l] |= bit;
					continue;
				}
				// "*": the host the pages edit; UPPER / LOWER: the layer as it
				// sounds, its A host and its B host on another engine.
				if (edited)
					modCommon(l, hostOf(l, editedEngine(l)), k, n);
				else if (sonB)
					modCommon(l, sonBHost(), k, n);
				else {
					modCommon(l, hostA(l), k, n);
					if (Host* b = hostB(l))
						modCommon(l, *b, k, n);
				}
			}
			else if (fxOfMk(k) >= 0) {
				int f = fxOfMk(k);
				uint32_t bit = 1u << f;
				modFx[l][f] = ((modFxMask[l] & bit) ? modFx[l][f] : 0.f) + n;
				modFxMask[l] |= bit;
			}
			else if (k == MK_OCTAVE)
				modOct[l] += n;
			else if (k == MK_SEMI)
				modSemi[l] += n;
			else if (k == MK_DETUNE && sonB) {
				int d = kCommon[sonBHost().engine].detune;
				if (d >= 0)
					modWrite(l, sonBHost().engine, d, n);
			}
			else if (k == MK_DETUNE) {
				int a = kCommon[sound.a[l].engine].detune;
				if (a >= 0)
					modWrite(l, sound.a[l].engine, a, n);
				if (Host* b = hostB(l)) {
					int d = kCommon[b->engine].detune;
					if (d >= 0)
						modWrite(l, b->engine, d, n);
				}
			}
		}
		voiceHit = nullptr;
	}
	/// (parnote) A route of a source PER NOTE, handed to the engines that play its target.
	void notePass(const ModHit& hit) {
		const int ref = hit.ref;
		voiceHit = &hit;
		if (isNativeRef(ref)) {
			const LockTarget t = lockTarget(ref);
			const int nl = t.kind == LK_NATIVE ? nativeLayer(t.layer, t.engine) : -1;
			if (nl >= 0)
				modWrite(nl, t.engine, t.index, 0.f);
		}
		else if (modIsLayer(ref)) {
			const int l = modLayerOf(ref), k = (ref - kModLayerRef) % 100;
			const bool edited = (ref - kModLayerRef) / 100 == kModEdited;
			float unit = 1.f;
			const int v = l < 0 || k < C_COUNT || k == MK_DETUNE ? -1 : noteTarget(l, k, unit);
			ModHit own = hit;
			own.depth *= unit;
			auto on = [&](Host& h) {
				if (v >= 0) {
					voiceHit = &own;
					voiceTake(l, h.engine, h, v);
				}
				else if (k < C_COUNT)
					modCommon(l, h, k, 0.f);
				else if (k == MK_DETUNE && kCommon[h.engine].detune >= 0)
					modWrite(l, h.engine, kCommon[h.engine].detune, 0.f);
			};
			if (l >= 0) {
				if (edited && k < C_COUNT)
					on(hostOf(l, editedEngine(l)));
				else if (modSonB(ref))
					on(sonBHost());
				else {
					on(hostA(l));
					if (Host* b = hostB(l))
						on(*b);
				}
			}
		}
		voiceHit = nullptr;
	}
	/// The jacks set aside: the hosts as the locks have them (an edit of the
	/// sound, Undo); locksBack() puts them again.
	void modAside() {
		modUnwrite();
		modOff = true;
	}
	/// A param of a host the jacks move now (the display's '~').
	bool modMoves(int l, int e, int p) const {
		for (int i = 0; i < modWriteCount; i++)
			if (modWrites[i].layer == l && modWrites[i].engine == e && modWrites[i].param == p)
				return true;
		for (int i = 0; i < voiceShownCount && i < kVoiceMovedMax; i++)  // (lot1512 son, 10) voice by voice
			if (voiceShown[i].layer == l && voiceShown[i].engine == e && voiceShown[i].param == p)
				return true;
		return false;
	}
	/// A setting that is no param of a host (FX, octave, balance...) a jack moves
	/// now ("*" is the layer edited).
	bool modMovesSetting(int ref) const {
		for (int s = 0; s < kModHits; s++) {
			int r = modHit[s].ref;
			if (r < 0 || modHit[s].offset == 0.f)
				continue;
			if (r == ref)
				return true;
			if (modIsLayer(r) && modIsLayer(ref) && modLayerOf(r) == modLayerOf(ref) && (r - kModLayerRef) % 100 == (ref - kModLayerRef) % 100)
				return true;
		}
		return false;
	}
	/// FX setting `k` of layer `l` as it plays (the lock, the jacks).
	float fxPlayed(int l, int k) const {
		FxPlay t(sound.layer[l]);
		if (fxLockMask[l] & (1u << k))
			fxSet(t, k, fxLockValue[l][k]);
		if (modFxMask[l] & (1u << k))
			fxSet(t, k, fxGet(t, k) + modFx[l][k]);
		return fxGet(t, k);
	}
	/// What `ref` is as it plays, in the units of its ModTarget (a CV OUT that
	/// gives a setting).
	float modValue(int ref) const {
		if (ref < 0)
			return 0.f;
		if (isNativeRef(ref)) {  // (fusion) both ranges
			LockTarget t = lockTarget(ref);
			if (t.kind != LK_NATIVE)
				return 0.f;
			int nl = nativeLayer(t.layer, t.engine);
			return hostOf(nl >= 0 ? nl : t.layer, t.engine).norm(t.index);
		}
		if (isInsRef(ref)) {  // (ultime v2_b)
			LockTarget t = lockTarget(ref);
			return t.kind == LK_INS ? insPlayed(t.layer, t.index) : 0.f;
		}
		if (ref >= kModMachineRef) {
			auto clampf = [](float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); };
			switch (ref - kModMachineRef) {
				case MM_BALANCE: return clampf(sound.balance + modBalance, -1.f, 1.f);
				case MM_ENERGY: return energy();
				case MM_SPLIT: return static_cast<float>(modInt(sound.split, modSplit, 12, 108));
				case MM_VELSPLIT: return static_cast<float>(modInt(sound.velSplit, modVelSplit, 2, 127));
				case MM_SEQGATE: return seq.gatePlayed();
				case MM_ARPGATE: return arp.gatePlayed();
				default: return 0.f;
			}
		}
		int l = modLayerOf(ref);
		if (l < 0)
			return 0.f;
		int k = (ref - kModLayerRef) % 100;
		if (k < C_COUNT) {
			const Host& h = (ref - kModLayerRef) / 100 == kModEdited ? hostOf(l, editedEngine(l)) : (modSonB(ref) ? sonBHost() : hostA(l));
			return commonPlayed(h, k);
		}
		if (fxOfMk(k) >= 0)
			return fxPlayed(l, fxOfMk(k));
		if (k == MK_OCTAVE)
			return static_cast<float>(modInt(sound.layer[l].octave, modOct[l], -3, 3));
		if (k == MK_SEMI)
			return static_cast<float>(modInt(sound.layer[l].transpose, modSemi[l], -12, 12));
		if (k == MK_DETUNE) {
			const Host& h = modSonB(ref) ? sonBHost() : hostA(l);
			int d = kCommon[h.engine].detune;
			return d >= 0 ? h.norm(d) : 0.5f;
		}
		return 0.f;
	}

	// --- what the hosts hold that is no param (HostExtras) -----------------------------
	/// Every engine of layer `l`, out (each fills its own fields).
	void extrasOf(int l, HostExtras& x) const {
		for (int e = 0; e < E_COUNT; e++)
			hostOf(l, e).extrasTo(x);
	}
	/// And in (the audio thread: a patch, a sound of the bank).
	void applyExtras(int l, const HostExtras& x) {
		for (int e = 0; e < E_COUNT; e++)
			hostOf(l, e).extrasFrom(x);
	}


	// --- rack transitions and rack energy (Push Session; charte_transitions.md) --------
	// 1 BUILD: the arpeggiator hurries (one rate faster from half way, two in the
	//          last quarter), the filters rise (the common Cutoff of each layer, up
	//          to a third of its travel), the echo grows;
	// 2 CUT:   everything plays to the last beat, which is silent (a hard drop
	//          with 2 ms edges), and the new scene lands on the downbeat;
	// 3 BREAKDOWN: the filters open wide, the LOWER layer thins out to a fifth,
	//          the reverb opens into a long space;
	// 4 FADE:  nothing of CANOPÉE's own: its scene glides over MORPH time.
	// Nothing is written into a sound: the filters are put back from the
	// snapshots when the transition ends (kind 0), the rest is applied on the fly.
	int transKind = 0;
	float transProgress = 0.f;
	bool transApplied = false;
	int64_t transTicks = 0;      // Core ticks since it began
	float cutGain = 1.f, cutWant = 1.f;
	float energyOffset = 0.f;
	// (2026-11-05, the charter § live 5) RACK NRG (MACHINE 2/2): what the rack
	// ENERGY does here, OFF by default (it pushed the morph before: MORPH).
	// CANOPEE's own ENERGY (the strip in 1 SON, MACHINE 2/2 Energy): -1..+1,
	// the filters of both sounds closed .. opened (a third of their travel), 0 = as set.
	int rackNrg = RN_OFF;
	float energyOwn = 0.f;
	/// The morph the machine plays: the strip (MORPH), the rack's offset (RACK NRG MORPH), the MORPH CV.
	float energy() const {
		float e = morphTarget + (core::reachMode(rackNrg, RN_OFF, RN_ENERGY) == RN_MORPH ? energyOffset : 0.f) + morphCv + modEnergy;
		return e < 0.f ? 0.f : (e > 1.f ? 1.f : e);
	}
	/// CANOPEE's ENERGY as it plays: its own and the rack's (RACK NRG ENERGY), -1..+1.
	float energyPlayed() const {
		float e = energyOwn + (core::reachMode(rackNrg, RN_OFF, RN_ENERGY) == RN_ENERGY ? energyOffset : 0.f);  // (lot 0812B) the rack's ALL
		return e < -1.f ? -1.f : (e > 1.f ? 1.f : e);
	}
	void rackEnergy(float offset) { energyOffset = offset < -1.f ? -1.f : (offset > 1.f ? 1.f : offset); }
	/// Called once per Core tick while a transition waits, then with kind 0.
	void transition(int kind, float progress) {
		progress = progress < 0.f ? 0.f : (progress > 1.f ? 1.f : progress);
		if (kind != transKind) {
			transTicks = 0;
			if (transKind != 0 && kind != 0)
				transitionRestore();
		}
		else
			transTicks++;
		transKind = kind < 0 || kind > 4 ? 0 : kind;
		transProgress = transKind ? progress : 0.f;
		// The arpeggiator, hurried by a BUILD.
		arp.rateShift = transKind == 1 ? (progress >= 0.75f ? 2 : progress >= 0.5f ? 1 : 0) : 0;
		// CUT: the last beat before the downbeat is silent. Its length is found
		// from how fast the progress goes (the waiting bars are Core's).
		cutWant = 1.f;
		if (transKind == 2 && progress > 0.f && progress < 1.f && transTicks > 0) {
			float total = static_cast<float>(transTicks) / progress;
			float left = total - static_cast<float>(transTicks);
			if (left <= static_cast<float>(core::kPPQN))
				cutWant = 0.f;
		}
		if (transKind == 0) {
			transitionRestore();
			cutWant = cutGain = 1.f;
		}
	}
	/// What the filters are without the transition: the snapshots (and the
	/// morph between them).
	float baseValue(int l, int p) const {
		const float* A = sound.a[l].v;
		if (!sameEngineB(l))
			return A[p];
		const float* B = sound.b[l].v;
		const Host& h = hostA(l);
		return h.stepped(p) ? (morph < 0.5f ? A[p] : B[p]) : A[p] + (B[p] - A[p]) * morph;
	}
	static constexpr float kEnergyClose = 0.5f, kEnergyOpen = 0.5f;
	/// (FIX2) The strip at 0 in 1 SON still silenced two engines whose filter
	/// shuts in the lower third (Prophet-5 -46 dB, Virus -65 dB against -34 for
	/// the Juno): ENERGY down stops at the cut-off where they still speak
	/// (normalized travel of the filter; 0 = half of the setting as before).
	static float energyFloor(int engine) {
		switch (engine) {
			case E_PROPHET5: return 0.25f;
			case E_VIRUS: return 0.30f;
			default: return 0.f;
		}
	}
	void transitionApply() {
		float rise = transKind == 1 ? 0.33f * transProgress * transProgress : transKind == 3 ? 0.5f * transProgress : 0.f;
		// (2026-11-05) CANOPEE's ENERGY: the filters open or close. (crash test,
		// 17/11) Relative to where the sound sits: down, the cut-off closes to half
		// of its own setting at most (it was 0.33 of the whole travel: the lower
		// half of the strip silenced a Prophet-5 or a Virus); up, it opens half of
		// what is left above it (a Juno already high no longer hits the stop
		// at 60 %).
		const float e = energyPlayed();
		if (rise == 0.f && e == 0.f && !transApplied)
			return;
		auto moved = [&](float base, float lo, float hi, float floor) {
			float span = hi - lo;
			if (!(span > 0.f))
				return base + rise * span;
			float x = (base - lo) / span + rise;
			x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
			if (e < 0.f) {
				// (FIX2) never under the engine's floor (a sound set under it stays where it is)
				float closed = x * (1.f + kEnergyClose * e);
				float f = x < floor ? x : floor;
				x = closed < f ? f : closed;
			}
			else
				x = x + e * kEnergyOpen * (1.f - x);
			return lo + x * span;
		};
		// (lot 7) The brightness of the CZ-101 and the DX7, moved as one control.
		auto live = [&](int l, Host& h) {
			if (!commonPlays(l, h.engine, C_CUTOFF))
				return;
			auto base = [&](int p) { return baseOf(l, h.engine, p); };
			LiveSlot s;
			liveSlot(h.engine, C_CUTOFF, base, s);
			if (s.count == 0)
				return;
			const float d = moved(s.shown, 0.f, 1.f, 0.f) - s.shown;
			float* seen = layer[l].seen[h.engine];
			for (int k = 0; k < s.count; k++) {
				const int p = s.t[k].param;
				h.set(p, base(p) + d * s.t[k].way * (h.hi[p] - h.lo[p]));
				seen[p] = h.get(p);
			}
			h.heldFollow();
		};
		for (int l = 0; l < kLayers; l++) {
			Host& h = hostA(l);
			if (commonLive(h.engine, C_CUTOFF))
				live(l, h);
			const Slot& s = kCommon[h.engine].slot[C_CUTOFF];
			for (int k = 0; k < s.count; k++) {
				int p = s.t[k].param;
				h.set(p, moved(baseValue(l, p), h.lo[p], h.hi[p], energyFloor(h.engine)));
				layer[l].seen[h.engine][p] = h.get(p);
			}
			// The B host of another engine rises too (2026-10-25): the whole layer opens.
			if (Host* b = hostB(l)) {
				if (commonLive(b->engine, C_CUTOFF))
					live(l, *b);
				const Slot& sb = kCommon[b->engine].slot[C_CUTOFF];
				for (int k = 0; k < sb.count; k++) {
					int p = sb.t[k].param;
					b->set(p, moved(sound.b[l].v[p], b->lo[p], b->hi[p], energyFloor(b->engine)));
					layer[l].seen[b->engine][p] = b->get(p);
				}
			}
		}
		transApplied = rise != 0.f || e != 0.f;
		lockDirty = true;
	}
	void transitionRestore() {
		if (!transApplied)
			return;
		auto live = [&](int l, Host& h) {  // (lot 7) all the levels: what was moved may not be what would be now
			if (!commonPlays(l, h.engine, C_CUTOFF))
				return;
			float* seen = layer[l].seen[h.engine];
			liveScope(h.engine, false, [&](int p) {
				h.set(p, baseOf(l, h.engine, p));
				seen[p] = h.get(p);
			});
			h.heldFollow();
		};
		for (int l = 0; l < kLayers; l++) {
			Host& h = hostA(l);
			if (commonLive(h.engine, C_CUTOFF))
				live(l, h);
			const Slot& s = kCommon[h.engine].slot[C_CUTOFF];
			for (int k = 0; k < s.count; k++) {
				int p = s.t[k].param;
				h.set(p, baseValue(l, p));
				layer[l].seen[h.engine][p] = h.get(p);
			}
			if (Host* b = hostB(l)) {
				if (commonLive(b->engine, C_CUTOFF))
					live(l, *b);
				const Slot& sb = kCommon[b->engine].slot[C_CUTOFF];
				for (int k = 0; k < sb.count; k++) {
					int p = sb.t[k].param;
					b->set(p, sound.b[l].v[p]);
					layer[l].seen[b->engine][p] = b->get(p);
				}
			}
		}
		transApplied = false;
		arp.rateShift = 0;
		lockDirty = true;
	}


	// --- roll (Repeat held) -----------------------------------------------------------
	// The keys held are struck again on Core's clock, half a step long, as the
	// Virus B and Drums do; the scene buttons are its rate while Repeat is held.
	bool roll = false;
	int rollRate = 4;  // index in core::kRepeatRateTicks: 1/16
	bool rollOff[128] = {};
	void setRoll(bool on) {
		if (roll == on)
			return;
		roll = on;
		if (!on)
			for (int n = 0; n < 128; n++)
				if (rollOff[n]) {
					rollOff[n] = false;
					if (held[n] && !arp.on)
						sinkOn(n, heldVel[n]);
				}
	}
	void rollTick(int64_t tick) {
		if (!roll || arp.on)
			return;
		int rate = core::kRepeatRateTicks[rollRate < 0 ? 0 : rollRate % push::kSceneButtons];
		int phase = static_cast<int>(tick % rate);
		if (phase == 0) {
			for (int n = 0; n < 128; n++) {
				if (!held[n])
					continue;
				if (!rollOff[n])
					sinkOff(n);
				rollOff[n] = false;
				sinkOn(n, heldVel[n]);
			}
		}
		else if (phase == rate / 2) {
			for (int n = 0; n < 128; n++)
				if (held[n] && !rollOff[n]) {
					sinkOff(n);
					rollOff[n] = true;
				}
		}
	}

	// --- FILL (2026-11-05, the charter § live 4) -----------------------------------------
	// Shift + Accent held at the Push, the 8th button of Note's row held, the
	// rack FILL of Session (onRackFill): while one of them holds it, the
	// sequence strikes each of its steps twice (and plays its unsure ones),
	// the arpeggio goes one rate faster, and the chords the hand holds with
	// neither roll at 1/16. Nothing is written; let go = as it was.
	bool fillHand = false, fillRack = false;
	bool fillRoll = false;  // the roll FILL started (not the player's Repeat)
	bool filling() const { return fillHand || fillRack; }
	void fillApply() {
		bool on = filling();
		seq.fill = on;
		seqLo.fill = on;
		seqMel.fill = on;  // (lot1512 liste)
		arp.fillShift = on ? 1 : 0;
		bool rollWant = on && !arp.on && !seq.playing;
		if (rollWant && !roll) {
			rollRate = rollRate < 0 ? 4 : rollRate;
			fillRoll = true;
			setRoll(true);
		}
		else if (!rollWant && fillRoll) {
			fillRoll = false;
			setRoll(false);
		}
	}
	void setFill(bool hand, bool on) {
		(hand ? fillHand : fillRack) = on;
		fillApply();
	}

	// --- files -------------------------------------------------------------------------
	static int engineOfSlug(const std::string& slug) {
		for (int e = 0; e < E_COUNT; e++)
			if (slug == kEngines[e].slug)
				return e;
		return -1;
	}
	static void writeSnap(json::Writer& w, const Snapshot& s, const Host& h) {
		w.raw("{");
		w.key("engine");
		w.str(kEngines[s.engine].slug);
		w.raw(",");
		w.key("params");
		w.raw("[");
		bool first = true;
		for (int p = 0; p < h.count; p++) {
			if (!h.sound(p) || h.envRests(p, s.v[p]))  // (lot 19) the added envelope: only what it does
				continue;
			if (!first)
				w.raw(",");
			first = false;
			w.raw("[");
			w.integer(p);
			w.raw(",");
			w.num(s.v[p]);
			w.raw("]");
		}
		w.raw("]");
		h.writeKeys(w, s.v);  // (corr2 onde, O1) ONDE: its links' sources by key
		w.raw("}");
	}
	/// The sound as JSON text (the patch, versioned).
	std::string soundToJson(const Sound& s) const {
		json::Writer w;
		w.raw("{");
		w.key("version");
		w.integer(kPatchVersion);
		w.raw(",");
		w.key("name");
		w.str(s.name);
		w.raw(",");
		w.key("category");
		w.str(kCategoryNames[s.category < 0 || s.category >= CAT_COUNT ? 0 : s.category]);
		w.raw(",");
		w.key("mode");
		w.integer(s.mode);
		w.raw(",");
		w.key("split");
		w.integer(s.split);
		w.raw(",");
		w.key("velSplit");
		w.integer(s.velSplit);
		w.raw(",");
		w.key("balance");
		w.num(s.balance);
		w.raw(",");
		if (s.strum > 0) {  // (SONS4) STRUM, only when set
			w.key("strum");
			w.integer(s.strum);
			w.raw(",");
		}
		w.key("combine");  // 2026-11-04, SON 1 / SON 2: read from the rest, written to tell a sound of before
		w.integer(combineOf(s));
		w.raw(",");
		if (s.part[0][0] || s.part[1][0]) {  // (2026-11-05) the name of each sound
			w.key("parts");
			w.raw("[");
			w.str(s.part[0]);
			w.raw(",");
			w.str(s.part[1]);
			w.raw("],");
		}
		w.key("layers");
		w.raw("[");
		for (int l = 0; l < kLayers; l++) {
			const LayerSettings& L = s.layer[l];
			if (l)
				w.raw(",");
			w.raw("{");
			w.key("on");
			w.boolean(L.on);
			w.raw(",");
			w.key("level");
			w.num(L.level);
			w.raw(",");
			w.key("octave");
			w.integer(L.octave);
			w.raw(",");
			w.key("transpose");
			w.integer(L.transpose);
			w.raw(",");
			if (L.pan != 0.f || L.fine != 0.f) {  // (2026-11-05) only when set: a sound of before writes as it did
				w.key("pan");
				w.num(L.pan);
				w.raw(",");
				w.key("fine");
				w.num(L.fine);
				w.raw(",");
			}
			if (L.trim != 1.f) {  // (r2) only when set: a sound of before writes as it did
				w.key("trim");
				w.num(L.trim);
				w.raw(",");
			}
			if (L.postTrim != 1.f) {  // (corr2 melodie, M4) only when set
				w.key("postTrim");
				w.num(L.postTrim);
				w.raw(",");
			}
			if (L.fold != 0.f || L.foldSym != 0.f || L.foldEnv != 0.f) {  // (lot1512 son, 1) only when set
				w.key("fold");
				w.num(L.fold);
				w.raw(",");
				w.key("foldSym");
				w.num(L.foldSym);
				w.raw(",");
				w.key("foldEnv");
				w.num(L.foldEnv);
				w.raw(",");
			}
			if (L.lfModel != 0.f || L.lfCut != 0.7f || L.lfReso != core::kOwnFilterReso || L.lfKey != 0.f || L.lfEnv != 0.f) {  // (lot2012 filtres2) only when set
				const char* const kK[5] = {"lfModel", "lfCut", "lfReso", "lfKey", "lfEnv"};
				for (int k = 0; k < 5; k++) {
					w.key(kK[k]);
					w.num(fxGet(L, kFxLfModel + k));
					w.raw(",");
				}
			}
			for (int i : kLayerShape)  // (29/12) only what is set, by key; the type of the drive by its name
				if (layerShapeSet(L.shape, i)) {
					w.key(core::shape::kDefs[i].key);
					if (i == core::shape::SH_DTYPE)
						w.str(core::drive::kTypeKeys[core::drive::clampType(static_cast<int>(L.shape.v[i]))]);
					else
						w.num(L.shape.v[i]);
					w.raw(",");
				}
			if (core::drive::foldTypeOf(L.foldType) != core::drive::FO_TRIANGLE) {
				w.key("foldType");
				w.str(core::drive::kFoldTypeNames[core::drive::foldTypeOf(L.foldType)]);
				w.raw(",");
			}
			if (L.voice != 0 || L.prio != 0 || L.glide != 0.f || L.glideLegato) {  // (lot1512 ondebasse) only when set
				w.key("voice");
				w.integer(L.voice);
				w.raw(",");
				w.key("prio");
				w.integer(L.prio);
				w.raw(",");
				w.key("glide");
				w.num(L.glide);
				w.raw(",");
				w.key("glideLeg");
				w.boolean(L.glideLegato);
				w.raw(",");
			}
			w.key("fx");
			w.raw("{");
			w.key("chorus");
			w.num(L.fx.chorus);
			w.raw(",");
			w.key("chorusMode");
			w.integer(L.fx.chorusMode);
			w.raw(",");
			w.key("echo");
			w.num(L.fx.echo);
			w.raw(",");
			w.key("echoTime");
			w.integer(L.fx.echoTime);
			w.raw(",");
			w.key("feedback");
			w.num(L.fx.feedback);
			w.raw(",");
			w.key("reverb");
			w.num(L.fx.reverb);
			w.raw(",");
			w.key("decay");
			w.num(L.fx.decay);
			w.raw(",");
			w.key("duck");
			w.num(L.fx.duck);
			{  // (2026-11-05) FX 4/4 SEND/DUCK, only what is not at its default
				const FxSettings d;
				for (int k = 0; k < kSendDuckCount; k++)
					if (k != kSdDepth && sdGet(L.fx, k) != sdGet(d, k)) {
						w.raw(",");
						w.key(kSendDuckKeys[k]);
						w.num(sdGet(L.fx, k));
					}
				if (L.fx.sendC != 0.f) {  // (v1 coherence) absent: nothing sent to C, D
					w.raw(",");
					w.key("sendC");
					w.num(L.fx.sendC);
				}
				if (L.fx.sendD != 0.f) {
					w.raw(",");
					w.key("sendD");
					w.num(L.fx.sendD);
				}
			}
			// (2026-11-05, son) The detail of the echo and the reverb.
			w.raw(",");
			w.key("echoHiCut");
			w.num(L.fx.echoHiCut);
			w.raw(",");
			w.key("echoLoCut");
			w.num(L.fx.echoLoCut);
			w.raw(",");
			w.key("echoPing");
			w.num(L.fx.echoPing);
			w.raw(",");
			w.key("reverbPre");
			w.num(L.fx.reverbPre);
			w.raw(",");
			w.key("reverbDamp");
			w.num(L.fx.reverbDamp);
			w.raw("},");
			{
				char ins[core::kInsertTextMax];
				L.ins.write(ins, sizeof(ins));
				w.key("insert");  // core/Insert.hpp, by key
				w.str(ins);
				w.raw(",");
			}
			w.key("a");
			writeSnap(w, s.a[l], hostOf(l, s.a[l].engine < 0 ? 0 : s.a[l].engine));
			w.raw(",");
			w.key("b");
			if (s.b[l].engine >= 0)
				writeSnap(w, s.b[l], hostOf(l, s.b[l].engine));
			else
				w.raw("null");
			w.raw("}");
		}
		w.raw("]}");
		return w.out;
	}
	bool readSnap(const json::Value* v, int l, Snapshot& s) const {
		s.engine = -1;
		if (!v || v->type != json::Value::Object)
			return false;
		int e = engineOfSlug(v->str("engine", ""));
		if (e < 0)
			return false;
		s.engine = e;
		// What the file does not name stays as the engine opens.
		std::memcpy(s.v, opening[e], sizeof(s.v));
		const json::Value* ps = v->get("params");
		if (ps && ps->type == json::Value::Array)
			for (const json::Value& pv : ps->a)
				if (pv.type == json::Value::Array && pv.a.size() == 2) {
					int id = static_cast<int>(pv.a[0].n);
					if (id >= 0 && id < kMaxParams)
						s.v[id] = static_cast<float>(pv.a[1].n);
				}
		hostOf(l, e).readKeys(*v, s.v);  // (corr2 onde, O1) ONDE: its links' sources by key
		return true;
	}
	/// A sound from its JSON text; false when the text is not one. `dropped`:
	/// how many sounds a sound of before (up to four) lost to the two (tidy()).
	bool soundFromJson(const std::string& text, Sound& s, int* dropped = nullptr) const {
		json::Value v;
		if (!json::parse(text, v) || v.type != json::Value::Object)
			return false;
		return soundFromValue(v, s, dropped);
	}
	bool soundFromValue(const json::Value& v, Sound& s, int* dropped = nullptr) const {
		if (dropped)
			*dropped = 0;
		if (v.type != json::Value::Object)
			return false;
		s = Sound();
		std::snprintf(s.name, sizeof(s.name), "%s", v.str("name", "Init").c_str());
		std::string cat = v.str("category", "PAD");
		for (int c = 0; c < CAT_COUNT; c++)
			if (cat == kCategoryNames[c])
				s.category = c;
		s.mode = static_cast<int>(v.num("mode", 0));
		s.mode = s.mode < 0 || s.mode >= LM_COUNT ? 0 : s.mode;
		s.split = static_cast<int>(v.num("split", 60));
		s.velSplit = static_cast<int>(v.num("velSplit", 90));
		s.balance = static_cast<float>(v.num("balance", 0));
		s.strum = strumClamp(static_cast<int>(v.num("strum", 0)));  // (SONS4) absent: off
		const json::Value* ls = v.get("layers");
		if (!ls || ls->type != json::Value::Array)
			return false;
		for (int l = 0; l < kLayers && l < static_cast<int>(ls->a.size()); l++) {
			const json::Value& L = ls->a[l];
			LayerSettings& o = s.layer[l];
			o.on = L.flag("on", true);
			o.level = static_cast<float>(L.num("level", 1));
			o.octave = static_cast<int>(L.num("octave", 0));
			o.transpose = static_cast<int>(L.num("transpose", 0));
			o.pan = static_cast<float>(L.num("pan", 0));    // (2026-11-05) absent: centre
			o.fine = static_cast<float>(L.num("fine", 0));  // absent: in tune
			o.pan = o.pan < -1.f ? -1.f : (o.pan > 1.f ? 1.f : o.pan);
			o.fine = o.fine < -50.f ? -50.f : (o.fine > 50.f ? 50.f : o.fine);
			o.postTrim = static_cast<float>(L.num("postTrim", 1));  // (corr2 melodie, M4) absent: none
			o.postTrim = std::isfinite(o.postTrim) ? (o.postTrim < 0.25f ? 0.25f : (o.postTrim > 5.0118723f ? 5.0118723f : o.postTrim)) : 1.f;
			{  // (lot1512 son, 1) absent: no fold
				auto cl = [](double v, float lo, float hi) {
					const float f = static_cast<float>(v);
					return std::isfinite(f) ? (f < lo ? lo : (f > hi ? hi : f)) : 0.f;
				};
				o.fold = cl(L.num("fold", 0), 0.f, 1.f);
				o.foldSym = cl(L.num("foldSym", 0), -1.f, 1.f);
				o.foldEnv = cl(L.num("foldEnv", 0), -1.f, 1.f);
			}
			{  // (lot2012 filtres2) the layer's own filter; absent: OFF
				const double kD[5] = {0.0, 0.7, core::kOwnFilterReso, 0.0, 0.0};
				const char* const kK[5] = {"lfModel", "lfCut", "lfReso", "lfKey", "lfEnv"};
				for (int k = 0; k < 5; k++) {
					const float v = static_cast<float>(L.num(kK[k], kD[k]));
					fxSet(o, kFxLfModel + k, std::isfinite(v) ? v : static_cast<float>(kD[k]));
				}
			}
			for (int i : kLayerShape) {  // (29/12) absent: nothing added (s is a Sound just made)
				if (i == core::shape::SH_DTYPE)
					o.shape.v[i] = static_cast<float>(core::drive::typeByKey(L.str(core::shape::kDefs[i].key, core::drive::kTypeKeys[0]).c_str()));
				else
					o.shape.v[i] = core::shape::clampCtl(i, static_cast<float>(L.num(core::shape::kDefs[i].key, o.shape.v[i])));
			}
			{
				const std::string type = L.str("foldType", core::drive::kFoldTypeNames[0]);
				for (int i = 0; i < core::drive::FO_COUNT; i++)
					if (type == core::drive::kFoldTypeNames[i])
						o.foldType = static_cast<float>(i);
			}
			o.voice = static_cast<int>(L.num("voice", 0));  // (lot1512 ondebasse) absent: POLY
			o.voice = o.voice < 0 || o.voice > 2 ? 0 : o.voice;
			o.prio = static_cast<int>(L.num("prio", 0));
			o.prio = o.prio < 0 || o.prio > 2 ? 0 : o.prio;
			o.glide = static_cast<float>(L.num("glide", 0));
			o.glide = std::isfinite(o.glide) ? (o.glide < 0.f ? 0.f : (o.glide > 2.f ? 2.f : o.glide)) : 0.f;
			o.glideLegato = L.flag("glideLeg", false);
			o.trim = static_cast<float>(L.num("trim", 1));  // (r2) absent: no trim
			o.trim = std::isfinite(o.trim) ? (o.trim < levelmatch::Matcher::kGainMin ? levelmatch::Matcher::kGainMin
			                                  : (o.trim > levelmatch::Matcher::kGainMax ? levelmatch::Matcher::kGainMax : o.trim))
			                               : 1.f;
			if (const json::Value* f = L.get("fx")) {
				o.fx.chorus = static_cast<float>(f->num("chorus", 0));
				o.fx.chorusMode = static_cast<int>(f->num("chorusMode", 1));
				o.fx.echo = static_cast<float>(f->num("echo", 0));
				o.fx.echoTime = static_cast<int>(f->num("echoTime", 2));
				o.fx.feedback = static_cast<float>(f->num("feedback", 0.45));
				o.fx.reverb = static_cast<float>(f->num("reverb", 0));
				o.fx.decay = static_cast<float>(f->num("decay", 4));
				o.fx.duck = static_cast<float>(f->num("duck", 0));  // before 2026-10-25: none
				// (2026-11-05) absent: no send, the duck of before
				for (int k = 0; k < kSendDuckCount; k++)
					if (k != kSdDepth)
						sdSet(o.fx, k, static_cast<float>(f->num(kSendDuckKeys[k], sdGet(FxSettings(), k))));
				{  // (v1 coherence) the buses C and D: absent = 0
					double sc = f->num("sendC", 0), sd = f->num("sendD", 0);
					o.fx.sendC = static_cast<float>(sc < 0.0 ? 0.0 : (sc > 1.0 ? 1.0 : sc));
					o.fx.sendD = static_cast<float>(sd < 0.0 ? 0.0 : (sd > 1.0 ? 1.0 : sd));
				}
				// (2026-11-05, son) A sound of before has none: at rest.
				auto unit = [](double v) { return static_cast<float>(v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v)); };
				o.fx.echoHiCut = unit(f->num("echoHiCut", spacefx::kHiCutRest));
				o.fx.echoLoCut = unit(f->num("echoLoCut", 0));
				o.fx.echoPing = unit(f->num("echoPing", 0));
				o.fx.reverbPre = unit(f->num("reverbPre", 0));
				o.fx.reverbDamp = unit(f->num("reverbDamp", spacefx::kDampRest));
			}
			o.ins.read(L.str("insert", "").c_str());  // a sound from before the insert: none
			if (!readSnap(L.get("a"), l, s.a[l]))
				s.a[l].engine = E_JUNO, std::memcpy(s.a[l].v, opening[E_JUNO], sizeof(s.a[l].v));
			readSnap(L.get("b"), l, s.b[l]);
		}
		if (const json::Value* pa = v.get("parts"))  // (2026-11-05)
			if (pa->type == json::Value::Array)
				for (int k = 0; k < kLayers && k < static_cast<int>(pa->a.size()); k++)
					if (pa->a[k].type == json::Value::String)
						std::snprintf(s.part[k], sizeof(s.part[k]), "%s", pa->a[k].s.c_str());
		if (!v.get("combine")) {
			int lost = tidy(s);  // a sound of before: up to four sounds, brought to two
			if (dropped)
				*dropped = lost;
		}
		return true;
	}

	// --- what the hosts hold that is no param, as text ---------------------------------
	static void hexOut(json::Writer& w, const uint8_t* b, size_t n) {
		static const char kHex[] = "0123456789abcdef";
		std::string s;
		s.resize(2 * n);
		for (size_t i = 0; i < n; i++) {
			s[2 * i] = kHex[b[i] >> 4];
			s[2 * i + 1] = kHex[b[i] & 15];
		}
		w.str(s.c_str());
	}
	static bool hexIn(const json::Value* v, uint8_t* b, size_t n) {
		if (!v || v->type != json::Value::String || v->s.size() < 2 * n)
			return false;
		auto nib = [](char c) { return c >= '0' && c <= '9' ? c - '0' : (c >= 'a' && c <= 'f' ? c - 'a' + 10 : (c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0)); };
		for (size_t i = 0; i < n; i++)
			b[i] = static_cast<uint8_t>(nib(v->s[2 * i]) << 4 | nib(v->s[2 * i + 1]));
		return true;
	}
	/// A layer's HostExtras as a JSON object: only what differs from an engine
	/// as it opens is written (the PPG's table once loaded, the CZ's memories
	/// once changed), so a patch stays small.
	std::string extrasToJson(const HostExtras& x) const {
		json::Writer w;
		w.raw("{");
		w.key("p6");
		w.raw("{");
		w.key("mode");
		w.integer(x.p6Mode);
		w.raw(",");
		w.key("hold");
		w.boolean(x.p6Hold);
		w.raw(",");
		w.key("arp");
		w.boolean(x.p6Arp);
		w.raw(",");
		w.key("chord");
		w.raw("[");
		for (int v = 0; v < x.p6ChordSize && v < 6; v++) {
			if (v)
				w.raw(",");
			w.num(x.p6Chord[v]);
		}
		w.raw("]},");
		w.key("mp");
		w.raw("[");
		for (int i = 0; i < 4; i++) {
			if (i)
				w.raw(",");
			w.num(x.mpOn[i] ? x.mpOffset[i] : -99.0);  // -99: that VCO out of the chord
		}
		w.raw("],");
		w.key("jp8Pressure");
		w.boolean(x.jp8Pressure);
		w.raw(",");
		w.key("jp8Arp");
		w.integer(x.jp8ArpKept);
		w.raw(",");
		w.key("jp8kPressure");
		w.boolean(x.jp8kPressure);
		w.raw(",");
		w.key("nlPressure");
		w.boolean(x.nlPressure);
		w.raw(",");
		w.key("virusWheel");
		w.num(x.virusWheel);
		w.raw(",");
		w.key("jp8kLever");
		w.num(x.jp8kLever);
		w.raw(",");
		w.key("czVibrato");
		w.num(x.czVibrato);
		w.raw(",");
		w.key("solinaPedal");
		w.num(x.solinaPedal);
		w.raw(",");
		w.key("junoLever");
		w.num(x.junoLever);
		w.raw(",");
		w.key("jp8Pad");
		w.num(x.jp8Pad);
		if (x.ppgLoaded) {
			w.raw(",");
			w.key("ppgLower");
			hexOut(w, &x.ppgLower[0][0], sizeof(x.ppgLower));
			if (x.ppgHasUpper) {
				w.raw(",");
				w.key("ppgUpper");
				hexOut(w, &x.ppgUpper[0][0], sizeof(x.ppgUpper));
			}
		}
		if (x.czMemory && std::memcmp(x.czBytes, czOpening, sizeof(czOpening)) != 0) {
			w.raw(",");
			w.key("czMemory");
			hexOut(w, &x.czBytes[0][0], sizeof(x.czBytes));
		}
		w.raw("}");
		return w.out;
	}
	/// And back: what the object does not name stays as `x` has it (the hosts
	/// as they are, read with extrasOf() first).
	bool extrasFromJson(const json::Value* v, HostExtras& x) const {
		if (!v || v->type != json::Value::Object)
			return false;
		if (const json::Value* p = v->get("p6")) {
			x.p6Mode = static_cast<int>(p->num("mode", x.p6Mode));
			x.p6Hold = p->flag("hold", x.p6Hold);
			x.p6Arp = p->flag("arp", x.p6Arp);
			if (const json::Value* c = p->get("chord"))
				if (c->type == json::Value::Array && !c->a.empty()) {
					x.p6ChordSize = static_cast<int>(c->a.size() > 6 ? 6 : c->a.size());
					for (int i = 0; i < 6; i++)
						x.p6Chord[i] = i < x.p6ChordSize ? static_cast<float>(c->a[static_cast<size_t>(i)].n) : 0.f;
				}
		}
		if (const json::Value* m = v->get("mp"))
			if (m->type == json::Value::Array && m->a.size() >= 4)
				for (int i = 0; i < 4; i++) {
					double o = m->a[static_cast<size_t>(i)].n;
					x.mpOn[i] = o > -98.0;
					x.mpOffset[i] = x.mpOn[i] ? static_cast<float>(o) : 0.f;
				}
		x.jp8Pressure = v->flag("jp8Pressure", x.jp8Pressure);
		x.jp8ArpKept = static_cast<int>(v->num("jp8Arp", x.jp8ArpKept));
		x.jp8kPressure = v->flag("jp8kPressure", x.jp8kPressure);
		x.nlPressure = v->flag("nlPressure", x.nlPressure);
		x.virusWheel = static_cast<float>(v->num("virusWheel", x.virusWheel));
		x.jp8kLever = static_cast<float>(v->num("jp8kLever", x.jp8kLever));
		x.czVibrato = static_cast<float>(v->num("czVibrato", x.czVibrato));
		x.solinaPedal = static_cast<float>(v->num("solinaPedal", x.solinaPedal));
		x.junoLever = static_cast<float>(v->num("junoLever", x.junoLever));
		x.jp8Pad = static_cast<float>(v->num("jp8Pad", x.jp8Pad));
		if (hexIn(v->get("ppgLower"), &x.ppgLower[0][0], sizeof(x.ppgLower))) {
			x.ppgLoaded = true;
			x.ppgHasUpper = hexIn(v->get("ppgUpper"), &x.ppgUpper[0][0], sizeof(x.ppgUpper));
		}
		else
			x.ppgLoaded = x.ppgHasUpper = false;
		if (hexIn(v->get("czMemory"), &x.czBytes[0][0], sizeof(x.czBytes)))
			x.czMemory = true;
		return true;
	}

	// --- the user bank (User, core/UserBank.hpp): a sound with its extras --------------
	struct UserSound {
		Sound sound;
		HostExtras extras[kLayers];
		// (lot 1212 jointures, ANALYSE_1212 sources M8) the motif too: the steps of
		// the sequence, its length, rate and gate (a sound saved before: none, the
		// sequence playing stays).
		bool hasSeq = false;
		Seq::Step steps[Seq::kSteps];
		int seqLength = 16, seqRate = 3;
		float seqGate = 0.6f;
		int keyRoot = -1, keyMood = -1;  // (corr3) the key its steps are in, -1 = not known (saved before)
	};
	/// The sound now into `u` (the audio thread, User pressed).
	void userCapture(UserSound& u) {
		syncAll();
		locksAside();
		u.sound = sound;
		locksBack();
		for (int l = 0; l < kLayers; l++)
			extrasOf(l, u.extras[l]);
		u.hasSeq = true;  // (lot 1212 jointures) the motif
		for (int k = 0; k < Seq::kSteps; k++)
			u.steps[k] = seq.step[k];
		u.seqLength = seq.length;
		u.seqRate = seq.rate;
		u.seqGate = seq.gate;
		u.keyRoot = keyRoot;
		u.keyMood = keyMood;
	}
	/// A sound of the bank in place of the one now (the audio thread); Undo takes it back.
	void userApply(const UserSound& u) {
		loadSound(u.sound, "user sound loaded");  // (its Undo holds the steps too: the state of the machine)
		for (int l = 0; l < kLayers; l++)
			applyExtras(l, u.extras[l]);
		if (u.hasSeq) {  // (lot 1212 jointures) the motif saved with it
			for (int k = 0; k < Seq::kSteps; k++)
				seq.step[k] = u.steps[k];
			seq.length = u.seqLength;
			seq.rate = u.seqRate;
			seq.gate = u.seqGate;
			if (u.keyRoot >= 0 && u.keyMood >= 0 && keyRoot >= 0 && keyMood >= 0 && (u.keyRoot != keyRoot || u.keyMood != keyMood)) {
				int shift = theory::floorMod(keyRoot - u.keyRoot, 12);  // (corr3) into the key of the lines, by the shortest way
				if (shift > 6)
					shift -= 12;
				retuneSteps(seq.step, Seq::kSteps, theory::mood(u.keyMood), u.keyRoot, theory::mood(keyMood), keyRoot, shift);
			}
		}
	}
	std::string userToJson(const UserSound& u) const {
		json::Writer w;
		w.raw("{");
		w.key("machine");
		w.str("Canopee");
		w.raw(",");
		w.key("version");
		w.integer(kPatchVersion);
		w.raw(",");
		w.key("sound");
		w.raw(soundToJson(u.sound).c_str());
		w.raw(",");
		w.key("extras");
		w.raw("[");
		for (int l = 0; l < kLayers; l++) {
			if (l)
				w.raw(",");
			w.raw(extrasToJson(u.extras[l]).c_str());
		}
		w.raw("]");
		if (u.hasSeq) {  // (lot 1212 jointures) the motif
			w.raw(",");
			w.key("seq");
			w.raw("{");
			w.key("length");
			w.integer(u.seqLength);
			w.raw(",");
			w.key("rate");
			w.integer(u.seqRate);
			w.raw(",");
			w.key("gate");
			w.num(u.seqGate);
			w.raw(",");
			if (u.keyRoot >= 0 && u.keyMood >= 0) {
				w.key("keyRoot");
				w.integer(u.keyRoot);
				w.raw(",");
				w.key("keyMood");
				w.integer(u.keyMood);
				w.raw(",");
			}
			w.key("steps");
			w.raw("[");
			for (int k = 0, n = Seq::savedCount(u.steps); k < n; k++) {
				if (k)
					w.raw(",");
				w.raw(stepToJson(u.steps[k]).c_str());
			}
			w.raw("]}");
		}
		w.raw("}");
		return w.out;
	}
	/// False: not a sound of CANOPEE's bank. `u.extras` start as the hosts are.
	bool userFromJson(const std::string& text, UserSound& u) const {
		json::Value v;
		if (!json::parse(text, v) || v.type != json::Value::Object || v.str("machine", "") != "Canopee")
			return false;
		const json::Value* s = v.get("sound");
		if (!s)
			return false;
		if (!soundFromValue(*s, u.sound))
			return false;
		for (int l = 0; l < kLayers; l++) {
			extrasOf(l, u.extras[l]);
			const json::Value* x = v.get("extras");
			if (x && x->type == json::Value::Array && static_cast<int>(x->a.size()) > l)
				extrasFromJson(&x->a[static_cast<size_t>(l)], u.extras[l]);
		}
		const json::Value* q = v.get("seq");  // (lot 1212 jointures) absent (a sound of before): no motif
		u.hasSeq = q && q->type == json::Value::Object;
		if (u.hasSeq) {
			int len = static_cast<int>(q->num("length", 16));
			u.seqLength = len < 1 ? 1 : (len > Seq::kSteps ? Seq::kSteps : len);
			u.seqRate = static_cast<int>(q->num("rate", 3));
			float g = static_cast<float>(q->num("gate", 0.6));
			u.seqGate = g < 0.05f ? 0.05f : (g > 1.f ? 1.f : g);
			u.keyRoot = static_cast<int>(q->num("keyRoot", -1));  // absent: the steps as they are
			u.keyMood = static_cast<int>(q->num("keyMood", -1));
			if (u.keyRoot < 0 || u.keyRoot > 11 || u.keyMood < 0 || u.keyMood >= theory::kMoodCount)
				u.keyRoot = u.keyMood = -1;
			const json::Value* st = q->get("steps");
			for (int k = 0; k < Seq::kSteps; k++)
				stepFromValue(st && st->type == json::Value::Array && k < static_cast<int>(st->a.size()) ? &st->a[static_cast<size_t>(k)] : nullptr, u.steps[k]);
		}
		return true;
	}

	// --- a step of the sequence as JSON (the patch; Canopee.cpp hands it to jansson) ---
	/// Its notes and velocity (as before), then what the grammar of the steps
	/// added, written only when it is not the default, and its locks by key.
	static std::string stepToJson(const Seq::Step& s) {
		json::Writer w;
		w.raw("{");
		w.key("notes");
		w.raw("[");
		for (int k = 0; k < s.count; k++) {
			if (k)
				w.raw(",");
			w.integer(s.note[k]);
		}
		w.raw("],");
		w.key("vel");
		w.integer(s.vel);
		auto add = [&](const char* key, int v, int def) {
			if (v == def)
				return;
			w.raw(",");
			w.key(key);
			w.integer(v);
		};
		add("gate", s.gate, 0);
		add("prob", s.prob, 100);
		add("cond", s.cond, 0);
		add("micro", s.micro, 0);
		add("ratch", s.ratch, 1);
		add("slide", s.slide, 0);
		add("tie", s.tie, 0);
		add("accent", s.accent, 0);
		add("glide", s.glide, 0);  // (lot 0812F, glisse) written only when set
		if (s.locks.count() > 0) {
			int ids[StepLocks::kMax];
			float values[StepLocks::kMax];
			for (int i = 0; i < StepLocks::kMax; i++) {
				ids[i] = s.locks.id[i];
				values[i] = s.locks.value[i];
			}
			std::string text;
			char key[48];
			core::writeLocks(text, ids, values, StepLocks::kMax, [&](int id) { return stepLockKey(id, key, sizeof(key)); });
			w.raw(",");
			w.key("locks");
			w.str(text.c_str());
			// (lot 1512, verrous) The conditions of the locks, by key, only when one
			// is set ("lockCond": "U_FX3=1"; absent = every lock always, as before).
			if (s.locks.anyCond()) {
				float conds[StepLocks::kMax];
				for (int i = 0; i < StepLocks::kMax; i++) {
					ids[i] = s.locks.cond[i] ? s.locks.id[i] : -1;
					conds[i] = static_cast<float>(s.locks.cond[i]);
				}
				std::string ct;
				core::writeLocks(ct, ids, conds, StepLocks::kMax, [&](int id) { return stepLockKey(id, key, sizeof(key)); });
				w.raw(",");
				w.key("lockCond");
				w.str(ct.c_str());
			}
		}
		w.raw("}");
		return w.out;
	}
	/// And back. An array alone is a step of a scene saved before 2026-10-25 (its notes).
	static void stepFromValue(const json::Value* v, Seq::Step& s) {
		s = Seq::Step();
		if (!v)
			return;
		const json::Value* notes = v->type == json::Value::Array ? v : v->get("notes");
		if (notes && notes->type == json::Value::Array)
			for (const json::Value& n : notes->a) {
				int note = static_cast<int>(n.n);
				if (s.count < Seq::kNotes && note >= 0 && note <= 127)
					s.note[s.count++] = static_cast<int8_t>(note);
			}
		if (v->type != json::Value::Object)
			return;
		auto integer = [&](const char* key, int def, int lo, int hi) {
			int x = static_cast<int>(v->num(key, def));
			return x < lo ? lo : (x > hi ? hi : x);
		};
		s.vel = static_cast<uint8_t>(integer("vel", 100, 1, 127));
		s.gate = static_cast<uint8_t>(integer("gate", 0, 0, 100));
		s.prob = static_cast<uint8_t>(integer("prob", 100, 0, 100));
		s.cond = static_cast<uint8_t>(integer("cond", 0, 0, kConds - 1));
		s.micro = static_cast<int8_t>(integer("micro", 0, -Seq::kMicroMax, Seq::kMicroMax));
		s.ratch = static_cast<uint8_t>(integer("ratch", 1, 1, Seq::kRatchMax));
		s.slide = static_cast<uint8_t>(integer("slide", 0, 0, 1));
		s.tie = static_cast<uint8_t>(integer("tie", 0, 0, 1));  // with notes: a chord over a long one (2026-11-04)
		s.accent = static_cast<uint8_t>(integer("accent", 0, 0, 1));
		s.glide = static_cast<uint8_t>(integer("glide", 0, 0, 1));  // (lot 0812F) absent: 0, as before
		std::string locks = v->str("locks", "");
		if (!locks.empty())
			core::readLocks(locks.c_str(), [](const char* key) { return stepLockOfKey(key); }, [&](int id, float value) { s.locks.set(id, value); });
		std::string conds = v->str("lockCond", "");  // (lot 1512, verrous) after the locks
		if (!conds.empty())
			core::readLocks(conds.c_str(), [](const char* key) { return stepLockOfKey(key); }, [&](int id, float value) {
				const int i = s.locks.find(id);
				const int c = static_cast<int>(std::lround(value));
				if (i >= 0)
					s.locks.cond[i] = static_cast<uint8_t>(c < 0 ? 0 : (c >= kConds ? 0 : c));
			});
	}
	/// (lot 1512, verrous) A step's lock as text: a setting's key, or the pseudo
	/// locks RATCH / VEL ("STEP_RATCH", "STEP_VEL": an older CANOPEE skips them).
	static const char* stepLockKey(int id, char* buf, size_t size) {
		return id == kLockRatch ? "STEP_RATCH" : id == kLockVel ? "STEP_VEL" : lockKey(id, buf, size);
	}
	static int stepLockOfKey(const char* key) {
		return !std::strcmp(key, "STEP_RATCH") ? kLockRatch : !std::strcmp(key, "STEP_VEL") ? kLockVel : lockOfKey(key);
	}

	// --- a line per layer and the anchors, as JSON (2026-11-03; Canopee.cpp hands it to jansson) ---
	/// {"kind", "style", "mutate", "loLength", "up" (2026-12-10, only when not
	/// CHORDS), "lo": [steps] (only when LOWER's
	/// line has a note), "anchors": [{"length", "out", "steps"} or null] (only
	/// when one is set)}. A patch of before has none: one line, no anchor.
	/// (lot1512 liste) CH+MEL: "melLength", "mel": [steps] (only then).
	static std::string linesToJson(const LineSettings& ls, const Seq::Step* lo, int loLength, const LineAnchor* an, const Seq::Step* mel = nullptr,
	                               int melLength = 16, const LineAnchor* melAn = nullptr) {
		auto anchorJson = [](json::Writer& w, const LineAnchor& a) {
			w.raw("{");
			w.key("length");
			w.integer(a.length);
			w.raw(",");
			w.key("out");
			char hash[16];
			std::snprintf(hash, sizeof(hash), "%u", static_cast<unsigned>(a.out));
			w.raw(hash);
			w.raw(",");
			w.key("steps");
			stepsJson(w, a.step, [](const Seq::Step& st) { return stepToJson(st); });
			w.raw("}");
		};
		json::Writer w;
		w.raw("{");
		w.key("kind");
		w.integer(ls.kind);
		w.raw(",");
		w.key("style");
		w.integer(ls.style);
		w.raw(",");
		w.key("mutate");
		w.num(ls.mutate);
		w.raw(",");
		w.key("loLength");
		w.integer(loLength);
		if (ls.up != UP_CHORDS) {  // (2026-12-10) only when set: the patches of before stay as they were, character for character
			w.raw(",");
			w.key("up");
			w.integer(ls.up);
		}
		if (ls.up == UP_BOTH && mel) {  // (lot1512 liste) SON 1's MELODY line
			w.raw(",");
			w.key("melLength");
			w.integer(melLength);
			w.raw(",");
			w.key("mel");
			stepsJson(w, mel, [](const Seq::Step& st) { return stepToJson(st); });
			if (melAn && melAn->set) {  // its anchor of MUTATE
				w.raw(",");
				w.key("melAnchor");
				anchorJson(w, *melAn);
			}
		}
		if (ls.jazz) {  // (lot1512 son, 6) only when on (a new CANOPEE): a patch of before writes as it did
			w.raw(",");
			w.key("jazzV");
			w.integer(1);
		}
		bool any = false;
		for (int k = 0; k < Seq::kSteps; k++)
			any = any || !lo[k].empty() || lo[k].locks.count() > 0;
		if (any) {
			w.raw(",");
			w.key("lo");
			stepsJson(w, lo, [](const Seq::Step& st) { return stepToJson(st); });
		}
		if (an[0].set || an[1].set) {
			w.raw(",");
			w.key("anchors");
			w.raw("[");
			for (int l = 0; l < kLayers; l++) {
				if (l)
					w.raw(",");
				if (!an[l].set) {
					w.raw("null");
					continue;
				}
				w.raw("{");
				w.key("length");
				w.integer(an[l].length);
				w.raw(",");
				w.key("out");
				char hash[16];
				std::snprintf(hash, sizeof(hash), "%u", static_cast<unsigned>(an[l].out));
				w.raw(hash);
				w.raw(",");
				w.key("steps");
				stepsJson(w, an[l].step, [](const Seq::Step& st) { return stepToJson(st); });
				w.raw("}");
			}
			w.raw("]");
		}
		w.raw("}");
		return w.out;
	}
	static bool linesFromJson(const std::string& text, LineSettings& ls, Seq::Step* lo, int& loLength, LineAnchor* an) {
		json::Value v;
		if (!json::parse(text, v) || v.type != json::Value::Object)
			return false;
		linesFromValue(v, ls, lo, loLength, an);
		return true;
	}
	static void anchorFromValue(const json::Value* a, LineAnchor& an) {
		an = LineAnchor();
		if (!a || a->type != json::Value::Object)
			return;
		an.set = true;
		int al = static_cast<int>(a->num("length", 16));
		an.length = al < 1 ? 1 : (al > Seq::kSteps ? Seq::kSteps : al);
		an.out = static_cast<uint32_t>(a->num("out", 0));
		const json::Value* as = a->get("steps");
		for (int k = 0; k < Seq::kSteps; k++)
			stepFromValue(as && as->type == json::Value::Array && k < static_cast<int>(as->a.size()) ? &as->a[static_cast<size_t>(k)] : nullptr, an.step[k]);
	}
	static void linesFromValue(const json::Value& v, LineSettings& ls, Seq::Step* lo, int& loLength, LineAnchor* an, Seq::Step* mel = nullptr,
	                           int* melLength = nullptr, LineAnchor* melAn = nullptr) {
		ls = LineSettings();
		int kind = static_cast<int>(v.num("kind", 0));
		ls.kind = static_cast<uint8_t>(kind < 0 || kind >= LN_COUNT ? 0 : kind);
		int style = static_cast<int>(v.num("style", 0));
		ls.style = static_cast<uint8_t>(style < 0 || style >= GS_COUNT ? 0 : style);
		float m = static_cast<float>(v.num("mutate", 0.35));
		ls.mutate = m < 0.f ? 0.f : (m > 1.f ? 1.f : m);
		int up = static_cast<int>(v.num("up", 0));  // (2026-12-10) none: CHORDS, as before
		ls.up = static_cast<uint8_t>(up < 0 || up >= UP_COUNT ? UP_CHORDS : up);
		ls.jazz = v.num("jazzV", 0) != 0;  // (lot1512 son, 6) absent, a patch of before: off
		int len = static_cast<int>(v.num("loLength", 16));
		loLength = len < 1 ? 1 : (len > Seq::kSteps ? Seq::kSteps : len);
		const json::Value* steps = v.get("lo");
		for (int k = 0; k < Seq::kSteps; k++)
			stepFromValue(steps && steps->type == json::Value::Array && k < static_cast<int>(steps->a.size()) ? &steps->a[static_cast<size_t>(k)] : nullptr, lo[k]);
		if (mel && melLength) {  // (lot1512 liste) absent: an empty MELODY line of 16 steps
			int ml = static_cast<int>(v.num("melLength", 16));
			*melLength = ml < 1 ? 1 : (ml > Seq::kSteps ? Seq::kSteps : ml);
			const json::Value* ms = v.get("mel");
			for (int k = 0; k < Seq::kSteps; k++)
				stepFromValue(ms && ms->type == json::Value::Array && k < static_cast<int>(ms->a.size()) ? &ms->a[static_cast<size_t>(k)] : nullptr, mel[k]);
		}
		if (melAn)
			anchorFromValue(v.get("melAnchor"), *melAn);
		const json::Value* anchors = v.get("anchors");
		for (int l = 0; l < kLayers; l++) {
			an[l] = LineAnchor();
			const json::Value* a = anchors && anchors->type == json::Value::Array && l < static_cast<int>(anchors->a.size()) ? &anchors->a[static_cast<size_t>(l)] : nullptr;
			if (!a || a->type != json::Value::Object)
				continue;
			an[l].set = true;
			int al = static_cast<int>(a->num("length", 16));
			an[l].length = al < 1 ? 1 : (al > Seq::kSteps ? Seq::kSteps : al);
			an[l].out = static_cast<uint32_t>(a->num("out", 0));
			const json::Value* as = a->get("steps");
			for (int k = 0; k < Seq::kSteps; k++)
				stepFromValue(as && as->type == json::Value::Array && k < static_cast<int>(as->a.size()) ? &as->a[static_cast<size_t>(k)] : nullptr, an[l].step[k]);
		}
	}

	/// A snapshot as a preset file of its own instrument (.vcvm): Rack loads it

	/// onto that module from its context menu, as one of its own.
	std::string exportPreset(int l, int which, const char* version = "2.0.0") const {
		const Snapshot& s = snap(l, which);
		const Host& h = hostOf(l, s.engine);
		json::Writer w;
		w.raw("{");
		w.key("plugin");
		w.str("PushRack");
		w.raw(",");
		w.key("model");
		w.str(kEngines[s.engine].slug);
		w.raw(",");
		w.key("version");
		w.str(version);
		w.raw(",");
		w.key("params");
		w.raw("[");
		bool first = true;
		for (int p = 0; p < h.count; p++) {
			if (!h.sound(p) || h.envRests(p, s.v[p]))  // (lot 19) the added envelope: only what it does
				continue;
			if (!first)
				w.raw(",");
			first = false;
			w.raw("{");
			w.key("value");
			w.num(s.v[p]);
			w.raw(",");
			w.key("id");
			w.integer(p);
			w.raw("}");
		}
		w.raw("]}");
		return w.out;
	}
	/// A preset file of a hosted instrument (.vcvm, or a CANOPÉE layer exported,
	/// or what Rack's Copy puts on the clipboard for that module) read: its
	/// engine, and the values it names (NAN = not named). Off the audio thread.
	bool parsePreset(const std::string& text, int& engine, float* values) const {
		json::Value v;
		if (!json::parse(text, v) || v.type != json::Value::Object)
			return false;
		engine = engineOfSlug(v.str("model", ""));
		const json::Value* ps = v.get("params");
		if (engine < 0 || !ps || ps->type != json::Value::Array)
			return false;
		for (int p = 0; p < kMaxParams; p++)
			values[p] = NAN;
		for (const json::Value& pv : ps->a) {
			int id = static_cast<int>(pv.num("id", -1));
			if (id >= 0 && id < kMaxParams)
				values[id] = static_cast<float>(pv.num("value", 0));
		}
		return true;
	}
	/// Those values into the edited snapshot of a layer, on that engine. What
	/// the file does not name (and what is no setting) stays as it was.
	void applyPreset(int l, int engine, const float* values) {
		if (engine < 0 || engine >= E_COUNT)
			return;
		char what[40];
		std::snprintf(what, sizeof(what), "%s preset imported", kEngines[engine].label);
		keep(what);
		stopGlides();
		int which = editSnap(l);
		setEngine(l, which, engine, false);
		oldCommon[l] = false;  // (lot 7) a sound chosen now, on the same engine too
		Snapshot& s = snap(l, which);
		const Host& h = hostOf(l, engine);
		for (int p = 0; p < h.count; p++)
			if (h.sound(p) && std::isfinite(values[p]))
				s.v[p] = values[p];
			else if (h.envParam(p))
				s.v[p] = envRest(engine, p - kEnvId);  // (lot 19) a file that does not name it: at rest
		if (!sound.layer[l].on)
			setLayerOn(l, true);
		applyLayer(l);
		layer[l].declickArm = true;
	}
	bool importPreset(int l, const std::string& text) {
		float values[kMaxParams];
		int engine = -1;
		if (!parsePreset(text, engine, values))
			return false;
		applyPreset(l, engine, values);
		return true;
	}
};

}  // namespace canopee
