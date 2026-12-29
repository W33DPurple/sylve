#pragma once
// SPORE: its sends to Push Core's shared effects and the detail of its glue
// and its duck (2026-11-05, sound batch). Pure C++17, no Rack header
// (tests/test_son_racine.cpp).
//
//   SEND A / SEND B   FX 1/4, encoders 7 and 8: what SPORE's output sends to
//                     Core's shared reverb (A) and echo (B) (core/SharedFx.hpp,
//                     core::Instrument::shareSends), after the machine, before
//                     Core's fader. 0 by default: a patch of before sends
//                     nothing more.
//   FX 4/4 DYN        the glue and the duck in detail, on core/Dyn.hpp.
//                     Encoder 1 = SHOW: GLUE or DUCK.
//     GLUE  2 THRESH  3 RATIO  4 ATTACK  5 RELEASE (its top: AUTO)  6 SC HP
//           7 MAKEUP  8 MIX. GLUE of FX 1/4 stays: a macro. Until a detail is
//           turned the glue is the macro's (glueMacroSpore: SPORE's law of
//           before, the same sound); a detail turned takes the macro's values
//           and goes on from there (the knob then does nothing); GLUE of FX
//           1/4 turned again = the macro again. The knee stays SPORE's soft
//           6 dB (not on the page: eight encoders).
//     DUCK  2 SOURCE (AUTO = SC IN when cabled, else FORET's kick, as before;
//           KICK = the kick bus even with a cable in SC IN; SC IN = only the
//           cable)  3 DEPTH (= SC Depth of FX 1/4)  4 ATTACK  5 HOLD
//           6 RELEASE (= SC Rel of FX 1/4)  7 CURVE. The defaults are the duck
//           of before (AUTO, 2 ms, no hold, linear).
// Sound: in the Undo, each scene, the bank, the patch ("son": a line of text).
#include "../../core/Dyn.hpp"
#include "Params.hpp"
#include "Natives.hpp"  // (r2)
#include "../racine/XpanderMatrix.hpp"  // (lot 0412 rares2) the matrix of XPANDER (RACINE's)
#include "../onde/OndeBass.hpp"  // (lot1512 ondebasse) the family ONDE's sound
#include "../../core/Drive.hpp"  // (v1 drives) the types of drive
#include "../../core/AudioFm.hpp"  // (fm_wt) FM from another machine
#include "../racine/XMod.hpp"  // (lot2012 basses) X-MOD (RACINE's)
#include "../neurotable/UserTable.hpp"  // (fm_wt) NEURO's wavetables of the player

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace spore {

/// SPORE's glue of before (Engine.hpp until 2026-11-05) as Dyn's settings:
/// `a` 0..1 sets the threshold -2 .. -16 dB, the ratio 1 .. 5 and a make-up
/// of +2.5 dB at the top; soft knee 6 dB, 3 ms / 150 ms.
inline core::dyn::GlueSet glueMacroSpore(float a) {
	a = clampf(a, 0.f, 1.f);
	core::dyn::GlueSet s;
	s.thresholdDb = -2.f - 14.f * a;
	s.ratio = 1.f + 4.f * a;
	// (2026-11-17, crash test) GLUE at the top took 7 LU: the makeup grows
	// with it (as before near the default, +4 dB more at the top).
	s.makeupDb = a > 0.001f ? 2.5f * a + 4.f * a * a * a : 0.f;
	s.attackMs = 3.f;
	s.releaseMs = 150.f;
	s.autoRelease = 0.f;
	s.kneeDb = 6.f;
	s.scHpHz = 0.f;
	s.mix = 1.f;
	return s;
}

/// SPORE's glue on Dyn (2026-11-05): with the macro (GLUE alone) its
/// detector is the one of before, an envelope of the level (3 ms up, 150 ms
/// down) under a 5 ms smoothing of the gain: the same punch on the notes'
/// attacks. Set by hand (FX 4/4 DYN), it is Dyn's GLUE as it is: the hand's
/// ATTACK and RELEASE on the gain, the peak as the key.
struct GlueSpore {
	core::dyn::Glue g;
	float env = 0.f, cUp = 0.f, cDown = 0.f;
	core::dyn::GlueSet run;
	float runFor = -1e9f, quietLin = 0.f, makeupLin = 1.f;
	void setSampleRate(float sr) {
		g.setSampleRate(sr);
		cUp = 1.f - std::exp(-1.f / (0.003f * sr));
		cDown = 1.f - std::exp(-1.f / (0.15f * sr));
		env = 0.f;
	}
	/// The detector alone (GLUE at 0: the sound untouched, the envelope follows).
	void track(float x) {
		float a = std::fabs(x);
		env += (a - env) * (a > env ? cUp : cDown);
	}
	/// (2026-11-12) The gain the last process() gave (1 after track() alone):
	/// SPORE's SAFE output takes the SUB's share of the glued mix by it.
	float lastGain = 1.f;
	float process(float x, const core::dyn::GlueSet& set, bool hand) {
		track(x);
		float l = 1.f, r = 1.f;  // the gain itself, then the sample (x * k, as before)
		if (hand) {
			g.processKeyed(set, l, r, x, x);
			lastGain = l;
			return x * l;
		}
		if (set.thresholdDb != runFor) {
			runFor = set.thresholdDb;
			run = set;
			run.attackMs = run.releaseMs = 5.f;
			// Below the knee and at rest, the gain is the make-up alone: no
			// logarithm, no power (the processor of before).
			quietLin = core::dyn::kNominalVolts * core::dyn::dbToGain(set.thresholdDb - 0.5f * set.kneeDb);
			makeupLin = core::dyn::dbToGain(set.makeupDb);
		}
		if (env < quietLin && g.grDb > -1e-6f) {
			g.grDb = 0.f;
			g.reductionDb = 0.f;
			lastGain = makeupLin;
			return x * makeupLin;
		}
		g.processKeyed(run, l, r, env, env);
		lastGain = l;
		return x * l;
	}
	float grDb() const { return g.grDb; }
};

/// SPORE's duck on Dyn (2026-11-05). (lot22) Its ATTACK is Dyn's: the dip goes
/// down to the top of the hit even when the kick is short (it stopped at -20 dB
/// of 24, following a key that was falling already).
struct DuckSpore {
	core::dyn::Duck d;
	void setSampleRate(float rate) { d.setSampleRate(rate); }
	void reset() { d.reset(); }
	float env() const { return d.env; }
	float process(const core::dyn::DuckSet& set, float key) { return d.process(set, clampf(key, 0.f, 1.f)); }
};

enum DuckSrc { DS_AUTO, DS_KICK, DS_SCIN, DS_COUNT };
constexpr const char* kDuckSrcNames[DS_COUNT] = {"AUTO", "KICK", "SC IN"};

/// (2026-11-12) The LFO+ of a sound (MOD 4/4, Params.hpp LfoDest2): its slots.
enum LfoPlusSlot { LP_FADE, LP_PHASE, LP_INVERT, LP_ONE, LP_DEST2, LP_DEPTH2, LP_COUNT };
constexpr const char* kLfoPlusKeys[LP_COUNT] = {"LFO_FADE", "LFO_PHASE", "LFO_INVERT", "LFO_ONE", "LFO_DEST2", "LFO_DEPTH2"};
constexpr const char* kLfoPlusNames[LP_COUNT] = {"Fade", "Phase", "Invert", "One", "Dest 2", "Depth 2"};
constexpr float kLfoPlusMin[LP_COUNT] = {-1.f, 0.f, 0.f, 0.f, 0.f, -1.f};
constexpr float kLfoPlusMax[LP_COUNT] = {1.f, 1.f, 1.f, 1.f, LD2_COUNT - 1.f, 1.f};
constexpr bool kLfoPlusStepped[LP_COUNT] = {false, false, true, true, true, false};

/// (2026-11-13, ultime) SUB+ (SOURCE 3/3): what the SUB of a sound adds to the
/// sine of before. At their defaults the SUB is the one of before, sample for
/// sample (Engine.hpp's Sub never runs these lines then).
///   SHAPE   SINE/TRI (Sub Wave, as before), SQUARE, SAW, PULSE (25 %), 808
///           (the sine and its octave, dying in 60 ms), FOLD: all soft, a few
///           harmonics (a sub is heard on big speakers first)
///   SUB -2  one octave further down (with Sub Oct -1: two under the note)
///   DRIVE   a soft saturation of the SUB alone, its peak kept
///   PITCH   semitones the SUB starts above its note (0..24), falling back over
///   P.TIME  5 ms .. 500 ms: the 808's drop
///   CLICK   where the cycle starts at a new note: 0 (as before) .. 90 degrees
///   SUB ATK the attack of the SUB's own envelope
///   SUB DEC 0 = FOLLOW (the amplitude envelope of the sound, as before),
///           above = the SUB's own envelope, decaying 10 ms .. 10 s whatever
///           the gate: a long 808 under a short body
enum SubXSlot { SX_SHAPE, SX_DROP, SX_DRIVE, SX_PITCH, SX_PTIME, SX_CLICK, SX_ATK, SX_DEC, SX_COUNT };
enum SubShape { SH_SINE, SH_SQUARE, SH_SAW, SH_PULSE, SH_808, SH_FOLD, SH_COUNT };
constexpr const char* kSubShapeNames[SH_COUNT] = {"SINE/TRI", "SQUARE", "SAW", "PULSE", "808", "FOLD"};
constexpr const char* kSubXKeys[SX_COUNT] = {"SUB_SHAPE", "SUB_DROP", "SUB_DRIVE", "SUB_PITCH", "SUB_PTIME", "SUB_CLICK", "SUB_ATK", "SUB_DEC"};
constexpr const char* kSubXNames[SX_COUNT] = {"Shape", "Sub -2", "SubDrive", "SubPtch", "P.Time", "Click", "Sub Atk", "Sub Dec"};
constexpr float kSubXMin[SX_COUNT] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
constexpr float kSubXMax[SX_COUNT] = {SH_COUNT - 1.f, 1.f, 1.f, 24.f, 1.f, 1.f, 1.f, 1.f};
constexpr float kSubXDef[SX_COUNT] = {0.f, 0.f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0.f};
constexpr bool kSubXStepped[SX_COUNT] = {true, true, false, false, false, false, false, false};
/// (2026-11-13) LAYER (PAS 4/6 CHAIN, encoder 7): MORPH = as before (A<>B a
/// morph); STACK = the two bodies at once on the same note, A<>B their balance.
/// (lot1512 ondebasse) ETAGES, as RACINE's (racine/Son.hpp): SUB, BASSE (A), MID (B).
enum LayerMode { LY_MORPH, LY_STACK, LY_COUNT, LY_STAGES = LY_COUNT };
constexpr int kLayerModes = 3;
constexpr const char* kLayerNames[kLayerModes] = {"MORPH", "STACK", "STAGES"};
/// ETAGES' second crossover (BASSE / MID): sound B's X-Over, 150 Hz to 800 Hz
/// (its default 0.4: 293 Hz); sound A's X-Over is the first (SUB / BASSE), as ever.
inline float stageHz(float xover) { return 150.f * std::pow(800.f / 150.f, xover < 0.f ? 0.f : (xover > 1.f ? 1.f : xover)); }
/// (2026-11-13) SUB KEY (PAS 4/6 CHAIN, encoder 8): NOTE = the SUB on the note
/// (as before); ROOT = the SUB on Core's root, nearest the note, the body on the line.
enum SubKey { SK_NOTE, SK_ROOT, SK_COUNT };
constexpr const char* kSubKeyNames[SK_COUNT] = {"NOTE", "ROOT"};

/// (2026-12-02, lot fm_wt) FM of the BODY by the sound of another machine
/// (core/AudioFm.hpp), SOURCE's page FM: the machine (core::FmFrom, OFF by
/// default), the amount (0 by default), the modulator's low pass (1 = open).
/// The SUB never takes it.
enum FmSlot { FS_FROM, FS_AMT, FS_TONE, FS_COUNT };
constexpr const char* kFmNames[FS_COUNT] = {"FM From", "FM Amt", "FM Tone"};
constexpr float kFmDef[FS_COUNT] = {0.f, 0.f, 1.f};
/// (lot 0812D modfm, ANALYSE_0712 G4 G5 G8) What came after, each of A [0] and
/// B [1] (Son::fmx), on SOURCE:FM encoders 4-8 and LFO+ encoder 7. At their
/// defaults nothing runs: the sound of before, to the bit.
///   RATIO   FM RATIO (core::kFmRatioNames): SOUND = the machine's sound
///           modulates (as before); 1/2 .. 7 = a sine at that ratio of the note,
///           the machine's envelope opening it (harmonic, in the scale)
///   NORM    SOUND only: the source taken at its own RMS (50 % = 50 % whatever
///           its level); OFF = as before
///   F.FM    the filter's cutoff moved at the audio rate by what goes in it
///           (the oscillator): the 303 (filter or family ACID) and LADDER;
///           octaves per 5 V: 3 x F.FM
///   P.ENV   the body's pitch at a new note, +-36 semitones (FORET's law and
///   P.TIME  name), falling to nothing in 5 ms .. 1.28 s (-60 dB)
///   FAST    the LFO x20 (FREE 1 .. 400 Hz), on the tempo 1 bar .. 1/64
// (corr rythme, C13, G12) Then the body's FOLD stage (core::drive::Fold), appended:
// FOLD (the amount), SYMMETRY, its PLACE (PRE: between the source and the
// filter, west coast; POST: after the filter), what the filter's envelope and
// the velocity / accent add to FOLD. All at 0: no fold, the body of before to
// the bit (the stage does not run). Saved as the others ("fxa6=0.4000"),
// FILTRE 2/2 FOLD on the Push; the LFO's DEST 2 has FOLD (LD2_FOLD).
enum FmxSlot { FX_RATIO, FX_NORM, FX_FFM, FX_PENV, FX_PTIME, FX_FAST, FX_FOLD, FX_FSYM, FX_FPOST, FX_FENV, FX_FVEL,
              FX_XMODE, FX_XAMT, FX_XRATIO,  // (lot2012 basses) X-MOD (XMod.hpp), appended
              FX_VVOL,  // (lot 24) VEL>VOL (core/VelVol.hpp), appended
              // (29/12) A whole voice (a 303, a Moog, a SID...) taken apart, appended: ENVELOPE (0 = its own, 1 = the
              // whole ADSR of the filter and of the volume), FILTER (0 = its own, 1 = the one of the Filter list), KEY TRACK
              // on a filter that had none (0 = as it was, 1 = Key Trk plays), and the TYPE of the fold (core::drive::FoldType).
              // All at 0: the sound of before to the bit. Saved as the others ("fxa15=1.0000").
              FX_OWNE, FX_OWNF, FX_OWNK, FX_FTYPE,
              FX_COUNT };
constexpr int kOwSlots = FX_COUNT - FX_OWNE;
constexpr int kFoldSlots = FX_XMODE - FX_FOLD;
// (lot2012 basses) Then X-MOD (XMod.hpp): MODE (OFF / AM / RING / SYNC), AMOUNT, RATIO
// (AM, RING: nine harmonic places; SYNC: 1 .. 8). MODE OFF: the body of before, to the
// bit. SOURCE 8/8 X-MOD on the Push; saved as the others ("fxa11=2.0000").
constexpr int kXmSlots = FX_VVOL - FX_XMODE;
constexpr bool fmxIsXm(int k) { return k >= FX_XMODE && k < FX_VVOL; }
// (lot 24) Then VEL>VOL: the level of a note by its force (core/VelVol.hpp), the body's and the
// SUB's. 0 (absent from a patch): no level moves, the sound of before to the bit. AMP 2/4 FILTER
// ENV encoder 5 on the Push; saved as the others ("fxa14=0.3500").
constexpr bool fmxIsFold(int k) { return k >= FX_FOLD && k < FX_XMODE; }
constexpr const char* kFmxNames[FX_COUNT] = {"FMRatio", "FM Norm", "F.FM", "P.ENV", "P.TIME", "Fast", "Fold", "Symm", "Place", "Fld Env", "Fld Vel", "X-Mod", "X Amt", "X Ratio", "Vel>Vol", "Envelope", "OwnFilt", "Key On", "FoldType"};
constexpr float kFmxMin[FX_COUNT] = {0.f, 0.f, 0.f, -1.f, 0.f, 0.f, 0.f, -1.f, 0.f, -1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
constexpr float kFmxMax[FX_COUNT] = {core::kFmRatios - 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 3.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, core::drive::FO_COUNT - 1.f};
constexpr float kFmxDef[FX_COUNT] = {0.f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.5f, 0.f, 0.f, 0.f, 0.f, 0.f};
constexpr bool kFmxStepped[FX_COUNT] = {true, true, false, false, false, true, false, false, true, false, false, true, false, false, false, true, true, true, true};
/// P.TIME as seconds to -60 dB (FORET's: 0.005 x 2^(8 x P.TIME)).
inline float penvSeconds(float t) { return 0.005f * std::exp2(8.f * clampf(t, 0.f, 1.f)); }
/// LFO+ FAST: what the free rate is multiplied by, what a division is divided by.
constexpr float kLfoFastHz = 20.f, kLfoFastDiv = 4.f;
constexpr const char* kLfoFastDivisionNames[kLfoDivisions] = {"1 bar", "1/2", "1/4", "1/8", "1/16", "1/16T", "1/32", "1/32T", "1/64"};
/// TABLE SRC: FACTORY, USER 1 .. USER 8.
constexpr int kTableSrcs = 1 + neurotable::kSlots;
inline void tableSrcText(int v, char* out, size_t size) {
	if (v >= 1 && v < kTableSrcs)
		std::snprintf(out, size, "USER %d", v);
	else
		std::snprintf(out, size, "FACTORY");
}
/// This machine in the list of sources: it cannot choose itself.
constexpr int kFmSelf = core::FMF_SPORE;

struct Son {
	float sendA = 0.f, sendB = 0.f;  // 0..1
	float glueHand = 0.f;            // 1: `glue` is the hand's; 0: the macro's (GLUE)
	core::dyn::GlueSet glue = glueMacroSpore(0.3f);
	float duckSource = 0.f;          // DuckSrc
	float duckAttackMs = 2.f, duckHoldMs = 0.f, duckCurve = 0.f;
	// (2026-11-12) The LFO+ of sound A [0] and B [1]: all at 0 = the LFO of
	// before, sample for sample (written in the patch only when not at 0).
	float lfo[2][LP_COUNT] = {};
	float lfoPlus(int snd, int slot) const { return lfo[snd & 1][slot < 0 || slot >= LP_COUNT ? 0 : slot]; }
	// (2026-11-13, ultime) SUB+ of A [0] and B [1] (written only when off their
	// defaults), LAYER and SUB KEY (written only when on).
	float sub[2][SX_COUNT] = {{0.f, 0.f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0.f}};
	float layer = 0.f;   // LayerMode
	float subKey = 0.f;  // SubKey
	float subX(int snd, int slot) const { return sub[snd & 1][slot < 0 || slot >= SX_COUNT ? 0 : slot]; }
	// (r2) The NATIVE settings of A [0] and B [1]: offsets from the family's own
	// values (Natives.hpp), all 0 = the sound of before (written only when not 0).
	float nat[2][kNatMax] = {};
	// (2026-11-20, volume2) SEND C, SEND D: to Core's buses C and D (FX 4/4 DYN,
	// SHOW SENDS); written only when not 0.
	float sendC = 0.f, sendD = 0.f;
	// (2026-11-23, lot v1 drives) The TYPE of the DRIVE of A [0] and B [1]
	// (core/Drive.hpp, AMPLI encoder 8 with Drv Pos: "HARD>F"): 0 = SOFT, the
	// curve of before. Written only when not SOFT ("dta=HARD").
	float drvType[2] = {0.f, 0.f};
	// (v10) What the level match adds past a Level of 1 (dB, 0 = none: every patch
	// of before): a filter or a family chosen by the hand can come out 20 dB under
	// the one before, Level alone has 2 to 4 dB left. Written only when not 0 ("tr").
	float trimDb = 0.f;
	static constexpr float kTrimMaxDb = 24.f;
	// (lot 0812B basse) 1: the whole voice (body and SUB) two octaves down, at
	// RACINE's register: a bass style's sound drawn by GEN (SPORE's notes are two
	// octaves over RACINE's lines). 0 = every patch of before, the factory's
	// leads. Written only when 1 ("rg=1").
	float bassReg = 0.f;
	int driveType(int snd) const { return core::drive::clampType(static_cast<int>(std::lround(drvType[snd & 1]))); }
	// (2026-12-02, lot fm_wt) FM of A [0] and B [1]. Written only when off their
	// defaults, the machine by its key ("fma=CANOPEE fna=0.5000 fta=0.7000").
	float fm[2][FS_COUNT] = {{0.f, 0.f, 1.f}, {0.f, 0.f, 1.f}};
	int fmFrom(int snd) const {
		const float v = fm[snd & 1][FS_FROM];
		return core::fmFromSafe(v >= 0.f && v < 256.f ? static_cast<int>(std::lround(v)) : 0, kFmSelf);
	}
	// (2026-12-02, lot fm_wt) TABLE SRC of A [0] and B [1]: NEURO's table, 0 =
	// FACTORY (by TONE 2), 1..8 = USER 1..8 of this machine (neurotable::Shelf).
	// Written only when not FACTORY ("tba=3"). A slot added later goes after.
	float table[2] = {0.f, 0.f};
	int tableSrc(int snd) const {
		const float v = table[snd & 1];
		return v >= 0.5f && v < kTableSrcs - 0.5f ? static_cast<int>(std::lround(v)) : 0;
	}
	// (2026-12-04, lot 0412 rares2) The MATRIX of the XPANDER family of A [0]
	// and B [1] (racine/XpanderMatrix.hpp, as RACINE's Son keeps it): each code
	// an offset from racine::xpm::defaults, all 0 = no slot sounds. Written
	// only when not 0 ("xma12=-2048": sound A, code 12).
	float xpm[2][racine::xpm::kCodes] = {};
	// (lot1512 ondebasse) The sound of the family ONDE of A [0] and B [1], as RACINE's
	// (offsets from onde::bass::bodyDefaults(), all 0 = the init; "oda12=", "oka125=KEY").
	float ond[2][onde::P_COUNT] = {};
	void xpmCodes(int snd, float* c) const {
		racine::xpm::defaults(c);
		for (int k = 0; k < racine::xpm::kCodes; k++)
			c[k] += xpm[snd & 1][k];
	}
	void xpmSet(int snd, const float* c) {
		float d[racine::xpm::kCodes];
		racine::xpm::defaults(d);
		for (int k = 0; k < racine::xpm::kCodes; k++)
			xpm[snd & 1][k] = c[k] - d[k];
	}
	// (lot 0812D modfm) FM RATIO, FM NORM, F.FM, P.ENV, P.TIME, FAST of A [0]
	// and B [1]. Written only when off their defaults ("fxa3=0.5000").
	float fmx[2][FX_COUNT] = {{0.f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.5f, 0.f, 0.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 0.f, 0.4f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.5f, 0.f, 0.f, 0.f, 0.f, 0.f}};
	/// (corr rythme, C13) The FOLD stage of sound `snd` can sound (FOLD, or something that adds to it).
	bool foldSet(int snd) const { return fmx[snd & 1][FX_FOLD] > 0.f || fmx[snd & 1][FX_FENV] != 0.f || fmx[snd & 1][FX_FVEL] > 0.f; }
	float fmxOf(int snd, int slot) const { return fmx[snd & 1][slot < 0 || slot >= FX_COUNT ? 0 : slot]; }
	bool lfoFast(int snd) const { return fmx[snd & 1][FX_FAST] >= 0.5f; }
	/// The SUB+ of sound `snd` at its defaults: the SUB of before.
	bool subPlain(int snd) const {
		for (int k = 0; k < SX_COUNT; k++)
			if (sub[snd & 1][k] != kSubXDef[k])
				return false;
		return true;
	}

	bool operator==(const Son& o) const { return std::memcmp(this, &o, sizeof(Son)) == 0; }
	bool operator!=(const Son& o) const { return !(*this == o); }
	/// The glue that plays at a GLUE of `knob`.
	core::dyn::GlueSet glueAt(float knob) const { return glueHand > 0.5f ? glue : glueMacroSpore(knob); }
	/// (scReleaseSeconds is a power: the engine keeps the set while SC Rel stays.)
	core::dyn::DuckSet duckAt(float depth, float rel) const {
		core::dyn::DuckSet d;
		d.depth = clampf(depth, 0.f, 1.f);
		d.attackMs = duckAttackMs;
		d.holdMs = duckHoldMs;
		d.releaseMs = scReleaseSeconds(rel) * 1000.f;
		d.curve = duckCurve;
		d.source = duckSource;
		return d;
	}

	/// The patch: "sa=0.00000 sb=..." (every value).
	void write(char* out, size_t size) const {
		int n = std::snprintf(out, size, "sa=%.5f sb=%.5f gh=%.0f gt=%.4f gr=%.4f ga=%.4f gl=%.4f gu=%.0f gk=%.4f gs=%.4f gm=%.4f gx=%.5f "
		                      "ds=%.0f da=%.4f dh=%.4f dc=%.5f",
		                      sendA, sendB, glueHand, glue.thresholdDb, glue.ratio, glue.attackMs, glue.releaseMs, glue.autoRelease,
		                      glue.kneeDb, glue.scHpHz, glue.makeupDb, glue.mix, duckSource, duckAttackMs, duckHoldMs, duckCurve);
		// (2026-11-12) The LFO+ that is not at 0 ("lfa0=0.5": sound A, slot 0).
		for (int s = 0; s < 2; s++)
			for (int k = 0; k < LP_COUNT; k++)
				if (lfo[s][k] != 0.f && n > 0 && static_cast<size_t>(n) < size)
					n += std::snprintf(out + n, size - static_cast<size_t>(n), " lf%c%d=%.4f", s ? 'b' : 'a', k, lfo[s][k]);
		// (2026-11-13) SUB+ off its defaults ("sxa3=12": sound A, PITCH), LAYER, SUB KEY.
		for (int s = 0; s < 2; s++)
			for (int k = 0; k < SX_COUNT; k++)
				if (sub[s][k] != kSubXDef[k] && n > 0 && static_cast<size_t>(n) < size)
					n += std::snprintf(out + n, size - static_cast<size_t>(n), " sx%c%d=%.4f", s ? 'b' : 'a', k, sub[s][k]);
		if (layer != 0.f && n > 0 && static_cast<size_t>(n) < size)
			n += std::snprintf(out + n, size - static_cast<size_t>(n), " ly=%.0f", layer);
		if (subKey != 0.f && n > 0 && static_cast<size_t>(n) < size)
			n += std::snprintf(out + n, size - static_cast<size_t>(n), " sk=%.0f", subKey);
		// (r2) The NATIVE offsets that are not 0 ("nta2=0.25": sound A, native 3).
		for (int s = 0; s < 2; s++)
			for (int k = 0; k < kNatMax; k++)
				if (nat[s][k] != 0.f && n > 0 && static_cast<size_t>(n) < size)
					n += std::snprintf(out + n, size - static_cast<size_t>(n), " nt%c%d=%.5f", s ? 'b' : 'a', k, nat[s][k]);
		if (sendC != 0.f && n > 0 && static_cast<size_t>(n) < size)  // (volume2)
			n += std::snprintf(out + n, size - static_cast<size_t>(n), " sc=%.5f", sendC);
		if (sendD != 0.f && n > 0 && static_cast<size_t>(n) < size)
			n += std::snprintf(out + n, size - static_cast<size_t>(n), " sd=%.5f", sendD);
		if (trimDb != 0.f && n > 0 && static_cast<size_t>(n) < size)  // (v10)
			n += std::snprintf(out + n, size - static_cast<size_t>(n), " tr=%.3f", trimDb);
		if (bassReg != 0.f && n > 0 && static_cast<size_t>(n) < size)  // (lot 0812B basse)
			n += std::snprintf(out + n, size - static_cast<size_t>(n), " rg=%.0f", bassReg);
		for (int s = 0; s < 2; s++)  // (v1 drives) the drive's TYPE, by key
			if (driveType(s) != core::drive::DT_SOFT && n > 0 && static_cast<size_t>(n) < size)
				n += std::snprintf(out + n, size - static_cast<size_t>(n), " dt%c=%s", s ? 'b' : 'a', core::drive::kTypeKeys[driveType(s)]);
		for (int s = 0; s < 2; s++)  // (fm_wt) NEURO's table
			if (tableSrc(s) && n > 0 && static_cast<size_t>(n) < size)
				n += std::snprintf(out + n, size - static_cast<size_t>(n), " tb%c=%d", s ? 'b' : 'a', tableSrc(s));
		for (int s = 0; s < 2; s++)  // (lot 0412 rares2) the matrix of XPANDER
			for (int k = 0; k < racine::xpm::kCodes; k++)
				if (xpm[s][k] != 0.f && n > 0 && static_cast<size_t>(n) < size)
					n += std::snprintf(out + n, size - static_cast<size_t>(n), " xm%c%d=%.0f", s ? 'b' : 'a', k, xpm[s][k]);
		for (int s = 0; s < 2; s++) {  // (fm_wt) FM from another machine
			if (fmFrom(s) != core::FMF_OFF && n > 0 && static_cast<size_t>(n) < size)
				n += std::snprintf(out + n, size - static_cast<size_t>(n), " fm%c=%s", s ? 'b' : 'a', core::kFmFromKeys[fmFrom(s)]);
			if (fm[s][FS_AMT] != kFmDef[FS_AMT] && n > 0 && static_cast<size_t>(n) < size)
				n += std::snprintf(out + n, size - static_cast<size_t>(n), " fn%c=%.5f", s ? 'b' : 'a', fm[s][FS_AMT]);
			if (fm[s][FS_TONE] != kFmDef[FS_TONE] && n > 0 && static_cast<size_t>(n) < size)
				n += std::snprintf(out + n, size - static_cast<size_t>(n), " ft%c=%.5f", s ? 'b' : 'a', fm[s][FS_TONE]);
		}
		for (int s = 0; s < 2; s++)  // (lot 0812D modfm) RATIO .. FAST off their defaults
			for (int k = 0; k < FX_COUNT; k++)
				if (fmx[s][k] != kFmxDef[k] && n > 0 && static_cast<size_t>(n) < size)
					n += std::snprintf(out + n, size - static_cast<size_t>(n), " fx%c%d=%.4f", s ? 'b' : 'a', k, fmx[s][k]);
		for (int s = 0; s < 2; s++)  // (lot1512 ondebasse) the sound of ONDE
			n = onde::bass::write(ond[s], s ? 'b' : 'a', out, size, n);
	}
	/// Back (empty or absent: the defaults, the sound of before); every value clamped.
	void read(const char* text) {
		*this = Son();
		if (!text)
			return;
		const char* c = text;
		while (*c) {
			while (*c == ' ')
				c++;
			const char* start = c;
			while (*c && *c != ' ')
				c++;
			char tok[32];
			size_t len = static_cast<size_t>(c - start);
			if (!len || len >= sizeof(tok))
				continue;
			std::memcpy(tok, start, len);
			tok[len] = 0;
			char* eq = std::strchr(tok, '=');
			if (!eq)
				continue;
			*eq = 0;
			float v = static_cast<float>(std::atof(eq + 1));
			if (!std::isfinite(v))
				continue;
			if (onde::bass::read(tok, eq + 1, ond[0], ond[1]))  // (lot1512 ondebasse)
				continue;
			struct K {
				const char* k;
				float* p;
				float lo, hi;
			};
			const K keys[] = {{"sa", &sendA, 0.f, 1.f},           {"sb", &sendB, 0.f, 1.f},
			                  {"gh", &glueHand, 0.f, 1.f},         {"gt", &glue.thresholdDb, -40.f, 0.f},
			                  {"gr", &glue.ratio, 1.f, 20.f},      {"ga", &glue.attackMs, 0.1f, 100.f},
			                  {"gl", &glue.releaseMs, 20.f, 1500.f}, {"gu", &glue.autoRelease, 0.f, 1.f},
			                  {"gk", &glue.kneeDb, 0.f, 18.f},     {"gs", &glue.scHpHz, 0.f, 300.f},
			                  {"gm", &glue.makeupDb, 0.f, 24.f},   {"gx", &glue.mix, 0.f, 1.f},
			                  {"ds", &duckSource, 0.f, DS_COUNT - 1.f}, {"da", &duckAttackMs, 0.f, 50.f},
			                  {"dh", &duckHoldMs, 0.f, 500.f},     {"dc", &duckCurve, 0.f, 1.f},
			                  {"sc", &sendC, 0.f, 1.f},            {"sd", &sendD, 0.f, 1.f},  // (volume2)
			                  {"tr", &trimDb, 0.f, kTrimMaxDb},  // (v10)
			                  {"rg", &bassReg, 0.f, 1.f}};  // (lot 0812B basse)
			for (const K& k : keys)
				if (!std::strcmp(tok, k.k))
					*k.p = clampf(v, k.lo, k.hi);
			// (2026-11-12) The LFO+: "lfa0".."lfb5".
			if (tok[0] == 'l' && tok[1] == 'f' && (tok[2] == 'a' || tok[2] == 'b') && tok[3] >= '0' && tok[3] < '0' + LP_COUNT && !tok[4]) {
				int k = tok[3] - '0';
				float x = clampf(v, kLfoPlusMin[k], kLfoPlusMax[k]);
				lfo[tok[2] == 'b' ? 1 : 0][k] = kLfoPlusStepped[k] ? static_cast<float>(std::lround(x)) : x;
			}
			// (2026-11-13) SUB+: "sxa0".."sxb7"; LAYER "ly", SUB KEY "sk".
			if (tok[0] == 's' && tok[1] == 'x' && (tok[2] == 'a' || tok[2] == 'b') && tok[3] >= '0' && tok[3] < '0' + SX_COUNT && !tok[4]) {
				int k = tok[3] - '0';
				float x = clampf(v, kSubXMin[k], kSubXMax[k]);
				sub[tok[2] == 'b' ? 1 : 0][k] = kSubXStepped[k] ? static_cast<float>(std::lround(x)) : x;
			}
			if (tok[0] == 'd' && tok[1] == 't' && (tok[2] == 'a' || tok[2] == 'b') && !tok[3])  // (v1 drives) "dta=HARD"
				drvType[tok[2] == 'b' ? 1 : 0] = static_cast<float>(core::drive::typeByKey(eq + 1));
			if (tok[0] == 't' && tok[1] == 'b' && (tok[2] == 'a' || tok[2] == 'b') && !tok[3])  // (fm_wt) "tba=3"
				table[tok[2] == 'b' ? 1 : 0] = v >= 0.5f && v < kTableSrcs - 0.5f ? static_cast<float>(std::lround(v)) : 0.f;
			if (tok[0] == 'f' && (tok[2] == 'a' || tok[2] == 'b') && !tok[3]) {  // (fm_wt) "fma=CANOPEE fna=0.5 fta=0.7"
				float* to = fm[tok[2] == 'b' ? 1 : 0];
				if (tok[1] == 'm')
					to[FS_FROM] = static_cast<float>(core::fmFromSafe(core::fmFromByKey(eq + 1), kFmSelf));
				else if (tok[1] == 'n')
					to[FS_AMT] = clampf(v, 0.f, 1.f);
				else if (tok[1] == 't')
					to[FS_TONE] = clampf(v, 0.f, 1.f);
			}
			// (lot 0812D modfm) "fxa0".."fxb5"; (corr rythme, C13) the FOLD's "fxa6".."fxb10".
			if (tok[0] == 'f' && tok[1] == 'x' && (tok[2] == 'a' || tok[2] == 'b') && tok[3] >= '0' && tok[3] <= '9' &&
			    (!tok[4] || (tok[4] >= '0' && tok[4] <= '9' && !tok[5])) && (tok[3] - '0') * (tok[4] ? 10 : 1) + (tok[4] ? tok[4] - '0' : 0) < FX_COUNT) {
				int k = (tok[3] - '0') * (tok[4] ? 10 : 1) + (tok[4] ? tok[4] - '0' : 0);
				float x = clampf(v, kFmxMin[k], kFmxMax[k]);
				fmx[tok[2] == 'b' ? 1 : 0][k] = kFmxStepped[k] ? static_cast<float>(std::lround(x)) : x;
			}
			if (!std::strcmp(tok, "ly"))
				layer = static_cast<float>(clampi(static_cast<int>(std::lround(v)), 0, kLayerModes - 1));  // (lot1512 ondebasse) ETAGES
			if (!std::strcmp(tok, "sk"))
				subKey = static_cast<float>(clampi(static_cast<int>(std::lround(v)), 0, SK_COUNT - 1));
			// (lot 0412 rares2) the matrix: "xma0".."xmb39" (an integer code's offset).
			if (tok[0] == 'x' && tok[1] == 'm' && (tok[2] == 'a' || tok[2] == 'b') && tok[3] >= '0' && tok[3] <= '9') {
				int k = std::atoi(tok + 3);
				if (k >= 0 && k < racine::xpm::kCodes && std::fabs(v) < 16777216.f)
					xpm[tok[2] == 'b' ? 1 : 0][k] = static_cast<float>(std::lround(v));
			}
			// (r2) NATIVE: "nta0".."ntb5".
			if (tok[0] == 'n' && tok[1] == 't' && (tok[2] == 'a' || tok[2] == 'b') && tok[3] >= '0' && tok[3] < '0' + kNatMax && !tok[4])
				nat[tok[2] == 'b' ? 1 : 0][tok[3] - '0'] = clampf(v, -1.f, 1.f);
		}
		glueHand = glueHand > 0.5f ? 1.f : 0.f;
		glue.autoRelease = glue.autoRelease > 0.5f ? 1.f : 0.f;
		duckSource = static_cast<float>(std::lround(duckSource));
	}
};

// --- the settings as the Push and the panel turn them -------------------------------------
/// The settings (the editor's refs from kSonRef, in this order). DEPTH and
/// RELEASE of the duck are the params SC Depth and SC Rel.
enum SonSlot {
	SN_SENDA, SN_SENDB, SN_SHOW,
	SN_THRESH, SN_RATIO, SN_ATTACK, SN_RELEASE, SN_SCHP, SN_MAKEUP, SN_MIX,
	SN_DSOURCE, SN_DATTACK, SN_DHOLD, SN_DCURVE,
	SN_SENDC, SN_SENDD,  // (2026-11-20, volume2) Core's buses C and D
	SN_COUNT,
	SN_DDEPTH = 100, SN_DRELEASE = 101,  // the params, on the DUCK view
};
constexpr const char* kSonKeys[SN_COUNT] = {"SON_SENDA", "SON_SENDB", "SON_SHOW", "GLUE_THRESH", "GLUE_RATIO", "GLUE_ATTACK",
	"GLUE_RELEASE", "GLUE_SCHP", "GLUE_MAKEUP", "GLUE_MIX", "DUCK_SOURCE", "DUCK_ATTACK", "DUCK_HOLD", "DUCK_CURVE", "SON_SENDC", "SON_SENDD"};
// (dekel vue) Send A / Send B are named after where they go: Core's REVERB and ECHO.
constexpr const char* kSonNames[SN_COUNT] = {"REVERB", "ECHO", "Show", "Thresh", "Ratio", "Attack", "Release", "SC HP",
	"Makeup", "Mix", "Source", "Attack", "Hold", "Curve", "GRAINS", "SHIMMER"};
constexpr float kSonMin[SN_COUNT] = {0.f, 0.f, 0.f, -40.f, 1.f, 0.1f, 20.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
/// RELEASE past 1500 ms = AUTO (the panel: 1550).
constexpr float kSonMax[SN_COUNT] = {1.f, 1.f, 2.f, 0.f, 20.f, 100.f, 1550.f, 300.f, 24.f, 1.f, DS_COUNT - 1.f, 50.f, 500.f, 1.f, 1.f, 1.f};
constexpr bool kSonStepped[SN_COUNT] = {false, false, true, false, false, false, false, false, false, false, true, false, false, false, false, false};
enum DynShow { SHOW_GLUE, SHOW_DUCK, SHOW_SENDS };  // (volume2) SENDS: SEND C, SEND D
/// FX 4/4 DYN: what encoder `enc` turns with SHOW at `show`.
inline int dynSlot(int show, int enc) {
	static const int kGlue[8] = {SN_SHOW, SN_THRESH, SN_RATIO, SN_ATTACK, SN_RELEASE, SN_SCHP, SN_MAKEUP, SN_MIX};
	static const int kDuck[8] = {SN_SHOW, SN_DSOURCE, SN_DDEPTH, SN_DATTACK, SN_DHOLD, SN_DRELEASE, SN_DCURVE, -1};
	static const int kSends[8] = {SN_SHOW, SN_SENDC, SN_SENDD, -1, -1, -1, -1, -1};
	return enc < 0 || enc > 7 ? -1 : (show == SHOW_SENDS ? kSends[enc] : show == SHOW_DUCK ? kDuck[enc] : kGlue[enc]);
}

/// (2026-11-13, ultime) FX 5/5 SEND/DUCK, the page of every machine: SEND A,
/// SEND B, SOURCE, DEPTH, ATTACK, HOLD, RELEASE, CURVE (the same settings as
/// FX 1/4 encoders 7-8 and DYN's DUCK view: nothing new is saved).
inline int sendDuckSlot(int enc) {
	static const int kSlots[8] = {SN_SENDA, SN_SENDB, SN_DSOURCE, SN_DDEPTH, SN_DATTACK, SN_DHOLD, SN_DRELEASE, SN_DCURVE};
	return enc < 0 || enc > 7 ? -1 : kSlots[enc];
}

/// The value of a slot (glue: as it plays at GLUE `knob`).
inline float sonValue(const Son& s, int slot, float knob, int show) {
	core::dyn::GlueSet g = s.glueAt(knob);
	switch (slot) {
		case SN_SENDA: return s.sendA;
		case SN_SENDB: return s.sendB;
		case SN_SHOW: return static_cast<float>(show);
		case SN_THRESH: return g.thresholdDb;
		case SN_RATIO: return g.ratio;
		case SN_ATTACK: return g.attackMs;
		case SN_RELEASE: return g.autoRelease > 0.5f ? 1550.f : g.releaseMs;
		case SN_SCHP: return g.scHpHz;
		case SN_MAKEUP: return g.makeupDb;
		case SN_MIX: return g.mix;
		case SN_DSOURCE: return s.duckSource;
		case SN_DATTACK: return s.duckAttackMs;
		case SN_DHOLD: return s.duckHoldMs;
		case SN_DCURVE: return s.duckCurve;
		case SN_SENDC: return s.sendC;
		case SN_SENDD: return s.sendD;
		default: return 0.f;
	}
}
inline bool isGlueSlot(int slot) { return slot >= SN_THRESH && slot <= SN_MIX; }
/// A slot set to `v` (its units). A glue setting takes the macro's values
/// first (the glue becomes the hand's). True when something moved.
inline bool sonSet(Son& s, int slot, float v, float knob) {
	if (slot < 0 || slot >= SN_COUNT || slot == SN_SHOW || !std::isfinite(v))
		return false;
	Son was = s;
	v = clampf(v, kSonMin[slot], kSonMax[slot]);
	if (kSonStepped[slot])
		v = static_cast<float>(std::lround(v));
	if (isGlueSlot(slot) && s.glueHand < 0.5f) {
		s.glue = glueMacroSpore(knob);
		s.glueHand = 1.f;
	}
	switch (slot) {
		case SN_SENDA: s.sendA = v; break;
		case SN_SENDB: s.sendB = v; break;
		case SN_THRESH: s.glue.thresholdDb = v; break;
		case SN_RATIO: s.glue.ratio = v; break;
		case SN_ATTACK: s.glue.attackMs = v; break;
		case SN_RELEASE:
			s.glue.autoRelease = v > 1500.f ? 1.f : 0.f;
			s.glue.releaseMs = std::min(v, 1500.f);
			break;
		case SN_SCHP: s.glue.scHpHz = v < 20.f ? 0.f : v; break;
		case SN_MAKEUP: s.glue.makeupDb = v; break;
		case SN_MIX: s.glue.mix = v; break;
		case SN_DSOURCE: s.duckSource = v; break;
		case SN_DATTACK: s.duckAttackMs = v; break;
		case SN_DHOLD: s.duckHoldMs = v; break;
		case SN_DCURVE: s.duckCurve = v; break;
		case SN_SENDC: s.sendC = v; break;
		case SN_SENDD: s.sendD = v; break;
		default: break;
	}
	return s != was;
}
/// One detent of an encoder on a slot (Shift: finer). True when it moved.
inline bool sonTurn(Son& s, int slot, int delta, bool fine, float knob) {
	if (slot < 0 || slot >= SN_COUNT || delta == 0)
		return false;
	float v = sonValue(s, slot, knob, 0);
	float d = static_cast<float>(delta) * (fine ? 0.2f : 1.f);
	switch (slot) {
		case SN_SENDA: case SN_SENDB: case SN_MIX: case SN_DCURVE: case SN_SENDC: case SN_SENDD: v += 0.02f * d * (fine ? 0.5f : 1.f); break;
		case SN_THRESH: v += 0.5f * d; break;
		case SN_RATIO: v *= std::pow(1.06f, d); break;
		case SN_ATTACK: v *= std::pow(1.12f, d); break;
		case SN_RELEASE: v = v > 1500.f ? (delta < 0 ? 1500.f : v) : (v >= 1500.f && delta > 0 ? 1550.f : v * std::pow(1.06f, d)); break;
		case SN_SCHP: v = v < 20.f ? (delta > 0 ? 20.f : 0.f) : v * std::pow(1.08f, d); break;
		case SN_MAKEUP: v += 0.25f * d; break;
		case SN_DSOURCE: v += delta > 0 ? 1.f : -1.f; break;
		case SN_DATTACK: v = v < 0.1f ? (delta > 0 ? 0.1f : 0.f) : v * std::pow(1.15f, d); break;
		case SN_DHOLD: v += 5.f * d; break;
		default: return false;
	}
	if (slot == SN_SCHP && v < 20.f && delta < 0)
		v = 0.f;
	if (slot == SN_DATTACK && v < 0.1f && delta < 0)
		v = 0.f;
	return sonSet(s, slot, v, knob);
}
/// The value as the display writes it, 8 characters at most.
inline void sonText(int slot, float v, char* out, size_t size) {
	switch (slot) {
		case SN_SENDA: case SN_SENDB: case SN_MIX: case SN_DCURVE: case SN_SENDC: case SN_SENDD:
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
			return;
		case SN_SHOW: std::snprintf(out, size, "%s", v >= 1.5f ? "SENDS" : v >= 0.5f ? "DUCK" : "GLUE"); return;
		case SN_THRESH: std::snprintf(out, size, "%.1fdB", static_cast<double>(v)); return;
		case SN_RATIO: std::snprintf(out, size, "%.1f:1", static_cast<double>(v)); return;
		case SN_ATTACK: case SN_DATTACK:
			std::snprintf(out, size, v < 10.f ? "%.1fms" : "%.0fms", static_cast<double>(v));
			return;
		case SN_RELEASE:
			if (v > 1500.f)
				std::snprintf(out, size, "AUTO");
			else
				std::snprintf(out, size, "%.0fms", static_cast<double>(v));
			return;
		case SN_SCHP:
			if (v < 20.f)
				std::snprintf(out, size, "off");
			else
				std::snprintf(out, size, "%.0fHz", static_cast<double>(v));
			return;
		case SN_MAKEUP: std::snprintf(out, size, "+%.1fdB", static_cast<double>(v)); return;
		case SN_DSOURCE: std::snprintf(out, size, "%s", kDuckSrcNames[clampi(static_cast<int>(std::lround(v)), 0, DS_COUNT - 1)]); return;
		case SN_DHOLD: std::snprintf(out, size, "%.0fms", static_cast<double>(v)); return;
		default: std::snprintf(out, size, "%s", ""); return;
	}
}

// --- (2026-11-12) the LFO+ (MOD 4/4) ------------------------------------------------------------
/// Slot `slot` of sound `snd` set to `v` (clamped, stepped). True when it moved.
inline bool lfoPlusSet(Son& s, int snd, int slot, float v) {
	if (slot < 0 || slot >= LP_COUNT || !std::isfinite(v))
		return false;
	float x = clampf(v, kLfoPlusMin[slot], kLfoPlusMax[slot]);
	if (kLfoPlusStepped[slot])
		x = static_cast<float>(std::lround(x));
	float& at = s.lfo[snd & 1][slot];
	if (at == x)
		return false;
	at = x;
	return true;
}
/// One detent (Shift: finer). A switch: a position a turn.
inline bool lfoPlusTurn(Son& s, int snd, int slot, int delta, bool fine) {
	if (slot < 0 || slot >= LP_COUNT || delta == 0)
		return false;
	float v = s.lfoPlus(snd, slot);
	if (kLfoPlusStepped[slot])
		v += delta > 0 ? 1.f : -1.f;
	else
		v += (kLfoPlusMax[slot] - kLfoPlusMin[slot]) * 0.01f * static_cast<float>(delta) * (fine ? 0.2f : 1.f);
	return lfoPlusSet(s, snd, slot, v);
}
/// As the display writes it: "in 1.2s" / "out 0.8s" / "off", "90deg", "on", "A<>B", "-40%".
inline void lfoPlusText(int slot, float v, char* out, size_t size) {
	switch (slot) {
		case LP_FADE:
			if (std::fabs(v) < 1e-3f)
				std::snprintf(out, size, "off");
			else
				std::snprintf(out, size, "%s %.1fs", v < 0.f ? "in" : "out", static_cast<double>(std::fabs(v) * 4.f));
			return;
		case LP_PHASE: std::snprintf(out, size, "%ddeg", static_cast<int>(std::lround(v * 360.f))); return;
		case LP_INVERT:
		case LP_ONE: std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off"); return;
		case LP_DEST2: std::snprintf(out, size, "%s", kLfoDest2Names[clampi(static_cast<int>(std::lround(v)), 0, LD2_COUNT - 1)]); return;
		case LP_DEPTH2: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); return;
		default: std::snprintf(out, size, "%s", ""); return;
	}
}

// --- (2026-12-02, lot fm_wt) FM from another machine (SOURCE's page FM) ---------------------
inline bool fmSet(Son& s, int snd, int slot, float v) {
	if (slot < 0 || slot >= FS_COUNT || !std::isfinite(v))
		return false;
	float x = slot == FS_FROM ? static_cast<float>(core::fmFromSafe(static_cast<int>(std::lround(clampf(v, 0.f, 255.f))), kFmSelf)) : clampf(v, 0.f, 1.f);
	float& at = s.fm[snd & 1][slot];
	if (at == x)
		return false;
	at = x;
	return true;
}
/// The value after one detent (Shift: finer); FROM: a machine a turn, itself left out.
inline float fmTurned(int slot, float v, int delta, bool fine) {
	if (slot == FS_FROM)
		return static_cast<float>(core::fmFromTurn(static_cast<int>(std::lround(clampf(v, 0.f, 255.f))), delta, kFmSelf));
	return clampf(v + 0.01f * static_cast<float>(delta) * (fine ? 0.2f : 1.f), 0.f, 1.f);
}
/// "CANOPEE", "50%", "1.2kHz", "open".
inline void fmText(int slot, float v, char* out, size_t size) {
	if (slot == FS_FROM)
		std::snprintf(out, size, "%s", core::kFmFromNames[core::fmFromSafe(static_cast<int>(std::lround(clampf(v, 0.f, 255.f))), kFmSelf)]);
	else if (slot == FS_TONE && v >= 0.999f)
		std::snprintf(out, size, "open");
	else if (slot == FS_TONE) {
		const float hz = core::fmToneHz(v);
		std::snprintf(out, size, hz < 1000.f ? "%.0fHz" : "%.1fkHz", static_cast<double>(hz < 1000.f ? hz : hz / 1000.f));
	}
	else
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(clampf(v, 0.f, 1.f) * 100.f)));
}

// --- (lot 0812D modfm) RATIO, NORM, F.FM, P.ENV, P.TIME, FAST ---------------------------------
inline bool fmxSet(Son& s, int snd, int slot, float v) {
	if (slot < 0 || slot >= FX_COUNT || !std::isfinite(v))
		return false;
	float x = clampf(v, kFmxMin[slot], kFmxMax[slot]);
	if (kFmxStepped[slot])
		x = static_cast<float>(std::lround(x));
	float& at = s.fmx[snd & 1][slot];
	if (at == x)
		return false;
	at = x;
	return true;
}
/// The value after one detent (Shift: finer): a switch a position.
inline float fmxTurned(int slot, float v, int delta, bool fine) {
	slot = clampi(slot, 0, FX_COUNT - 1);
	if (kFmxStepped[slot])
		return clampf(std::round(v) + (delta > 0 ? 1.f : -1.f), kFmxMin[slot], kFmxMax[slot]);
	return clampf(v + (kFmxMax[slot] - kFmxMin[slot]) * 0.01f * static_cast<float>(delta) * (fine ? 0.2f : 1.f), kFmxMin[slot], kFmxMax[slot]);
}
/// "SOUND", "3/2", "on", "45%", "+12st", "80ms", "x20".
inline void fmxText(int slot, float v, char* out, size_t size) {
	switch (slot) {
		case FX_RATIO: std::snprintf(out, size, "%s", core::kFmRatioNames[clampi(static_cast<int>(std::lround(v)), 0, core::kFmRatios - 1)]); return;
		case FX_NORM: std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off"); return;
		case FX_FFM: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(clampf(v, 0.f, 1.f) * 100.f))); return;
		case FX_PENV: {
			const float st = 36.f * clampf(v, -1.f, 1.f);
			if (std::fabs(st) < 0.05f)
				std::snprintf(out, size, "off");
			else
				std::snprintf(out, size, std::fabs(st) < 10.f ? "%+.1fst" : "%+.0fst", static_cast<double>(st));
			return;
		}
		case FX_PTIME: {
			const float t = penvSeconds(v);
			std::snprintf(out, size, t < 1.f ? "%.0fms" : "%.2fs", static_cast<double>(t < 1.f ? t * 1000.f : t));
			return;
		}
		case FX_FAST: std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off"); return;
		// (corr rythme, C13) FOLD
		case FX_FOLD:
		case FX_VVOL:  // (lot 24)
		case FX_FVEL: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(clampf(v, 0.f, 1.f) * 100.f))); return;
		case FX_FSYM:
		case FX_FENV: std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(clampf(v, -1.f, 1.f) * 100.f))); return;
		case FX_FPOST: std::snprintf(out, size, "%s", v >= 0.5f ? "POST" : "PRE"); return;
		// (29/12) a whole voice taken apart, the type of the fold
		case FX_OWNE: std::snprintf(out, size, "%s", v >= 0.5f ? "FULL" : "ITS OWN"); return;
		case FX_OWNF: std::snprintf(out, size, "%s", v >= 0.5f ? "LIST" : "ITS OWN"); return;
		case FX_OWNK: std::snprintf(out, size, "%s", v >= 0.5f ? "on" : "off"); return;
		case FX_FTYPE: std::snprintf(out, size, "%s", core::drive::kFoldTypeNames[core::drive::foldTypeOf(v)]); return;
		case FX_XMODE: std::snprintf(out, size, "%s", racine::xmod::kModeNames[racine::xmod::clampMode(v)]); return;  // (lot2012 basses)
		case FX_XAMT: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(clampf(v, 0.f, 1.f) * 100.f))); return;
		case FX_XRATIO: racine::xmod::ratioText(racine::xmod::XM_AM, v, out, size); return;  // SYNC: xmodRatioText
		default: std::snprintf(out, size, "%s", ""); return;
	}
}

/// (lot2012 basses) X-MOD's RATIO as mode `mode` of sound `snd` plays it ("x3/2", "x2.37").
inline void xmodRatioText(const Son& s, int snd, float v, char* out, size_t size) {
	racine::xmod::ratioText(racine::xmod::clampMode(s.fmx[snd & 1][FX_XMODE]), v, out, size);
}

// --- (2026-11-13, ultime) SUB+ (SOURCE 3/3) ----------------------------------------------------
inline bool subXSet(Son& s, int snd, int slot, float v) {
	if (slot < 0 || slot >= SX_COUNT || !std::isfinite(v))
		return false;
	float x = clampf(v, kSubXMin[slot], kSubXMax[slot]);
	if (kSubXStepped[slot])
		x = static_cast<float>(std::lround(x));
	float& at = s.sub[snd & 1][slot];
	if (at == x)
		return false;
	at = x;
	return true;
}
/// One detent (Shift: finer). PITCH a semitone a detent (Shift: a tenth).
inline bool subXTurn(Son& s, int snd, int slot, int delta, bool fine) {
	if (slot < 0 || slot >= SX_COUNT || delta == 0)
		return false;
	float v = s.subX(snd, slot);
	if (kSubXStepped[slot])
		v += delta > 0 ? 1.f : -1.f;
	else if (slot == SX_PITCH)
		v += static_cast<float>(delta) * (fine ? 0.1f : 1.f);
	else
		v += 0.01f * static_cast<float>(delta) * (fine ? 0.2f : 1.f);
	return subXSet(s, snd, slot, v);
}
/// P.TIME as seconds: 5 ms .. 500 ms.
inline float subPitchSeconds(float x) { return 0.005f * std::pow(100.f, clampf(x, 0.f, 1.f)); }
/// "SAW", "on", "40%", "+12st", "35ms", "45deg", "FOLLOW".
inline void subXText(int slot, float v, char* out, size_t size) {
	switch (slot) {
		case SX_SHAPE: std::snprintf(out, size, "%s", kSubShapeNames[clampi(static_cast<int>(std::lround(v)), 0, SH_COUNT - 1)]); return;
		case SX_DROP: std::snprintf(out, size, "%s", v >= 0.5f ? "-1 oct" : "off"); return;
		case SX_PITCH: std::snprintf(out, size, v < 0.05f ? "off" : "+%.1fst", static_cast<double>(v)); return;
		case SX_PTIME: {
			float ms = subPitchSeconds(v) * 1000.f;
			std::snprintf(out, size, ms < 10.f ? "%.1fms" : "%.0fms", static_cast<double>(ms));
			return;
		}
		case SX_CLICK: std::snprintf(out, size, "%ddeg", static_cast<int>(std::lround(v * 90.f))); return;
		case SX_DEC:
			if (v <= 0.f) {
				std::snprintf(out, size, "FOLLOW");
				return;
			}
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
			return;
		default: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); return;
	}
}

// --- (corr rythme, C13, G12) GEN and MUTATE draw the FOLD stage -----------------------------
/// The styles whose GEN and MUTATE draw FOLD (the dark psy, the neuro of DNB,
/// the techno and the hard ones, FREE); a NEURO body drawn in any style too.
inline bool genFoldStyle(const char* name) {
	static const char* const kFold[] = {"DARKPSY", "DKPSY BS", "DNB", "TECHNO", "TEKNO", "HARDTEK", "HARDTECH", "HRDTECHN", "INDUS", "FREE"};
	if (!name)
		return false;
	for (const char* k : kFold)
		if (!std::strcmp(name, k))
			return true;
	return false;
}
/// FOLD drawn into `fmx` (its FOLD slots at their defaults: the caller reset
/// them): about half of the draws, a fold that stays a bass (FOLD 12 .. 50 %,
/// PRE three times in four), now and then shaped by the envelope or the
/// velocity. `u`: dice 0..1. The level: GEN's match evens it as it plays.
template <class U>
void genFoldDraw(float* fmx, U u, bool sure = false) {
	if (!sure && u() >= 0.5f)
		return;
	fmx[FX_FOLD] = 0.12f + 0.38f * u();
	fmx[FX_FSYM] = u() < 0.5f ? 0.f : 0.6f * (2.f * u() - 1.f);
	fmx[FX_FPOST] = u() < 0.25f ? 1.f : 0.f;
	fmx[FX_FENV] = u() < 0.5f ? 0.4f * u() : 0.f;
	fmx[FX_FVEL] = u() < 0.4f ? 0.3f * u() : 0.f;
}
/// MUTATE (`amount` 0..1): a fold that plays nudged; none: one drawn now and then.
template <class U>
void genFoldMutate(float* fmx, float amount, U u) {
	amount = clampf(amount, 0.f, 1.f);
	const bool on = fmx[FX_FOLD] > 0.f || fmx[FX_FENV] != 0.f || fmx[FX_FVEL] > 0.f;
	if (!on) {
		if (u() < 0.25f * amount)
			genFoldDraw(fmx, u, true);
		return;
	}
	fmx[FX_FOLD] = clampf(fmx[FX_FOLD] + 0.2f * amount * (2.f * u() - 1.f), 0.02f, 0.7f);
	fmx[FX_FSYM] = clampf(fmx[FX_FSYM] + 0.2f * amount * (2.f * u() - 1.f), -1.f, 1.f);
}

}  // namespace spore
