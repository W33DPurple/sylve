#pragma once
// Push BRUME — the drone machine, designed for the Push. Pure C++17, no Rack
// header: tests/test_brume.cpp drives it with the host compiler.
//
// Eight layers, one per column of pads (and per encoder, per button of the row
// above the pads). The unified charter of the machines (25/10/2026): the same
// gestures as RACINE, the pilot, and the other machines of eight voices.
//   Note   PLAY   the harmonic field: a pad adds an interval (or a partial) to
//                 its column's drone; tap = it sounds and stays (velocity = its
//                 level, or how fast it swells: Device > AMPLI, Vel to); tap a
//                 note that sounds = it fades over its release, but only a
//                 short tap: hold it or press it and it stays (pressure =
//                 expression, where MOD sends it: the note swells, or the
//                 layer's tone, timbre, send). Encoders: the selected layer
//                 (Level, Timbre, Tone, Swell, Release, Send, Move, Pan);
//                 Shift + encoder n = layer n's control last touched (the
//                 console). Touching an encoder shows it on the pads.
//   Clip   TIME   BRUME has no steps: the common layout, the time above and
//                 what plays below. Row 8 = the eight steps of the voyage (tap
//                 = that step), row 7 = the eight atmospheres (tap = the step
//                 takes it, again = empty), row 6 = the eight modulators (their
//                 bar moving; tap = that one), row 5 = its targets (LEVEL,
//                 TIMBRE, TONE, PAN, SEND, PITCH, POSITION, then ALL layers),
//                 rows 4-1 = the four lowest notes of the field. Row above the
//                 pads: PAGE < > (the step before / after), LEN - + (its length,
//                 halved / doubled), VOYAGE (on / off), FREEZE, OCT - +.
//                 Encoders: the eight lengths of the voyage, or the modulator
//                 tapped (Rate, Depth, Shape, Layer, Offset, Move).
//   Track  MIX    eight columns = the layers: row 1 mute, row 2 solo, rows 3-8
//                 the level (a fader); encoders = the levels, Shift = the sends.
//   Device SOUND  the eight tabs (core/Tabs.hpp) of the selected layer: SOURCE
//                 (1 the engine and its setup, 2 its eight macros, then every
//                 control of the engine, eight a page), FILTRE (tone, timbre),
//                 AMPLI, FX (send, Duck), MOD (its modulator, Move, Press to),
//                 PAS (the voyage: lengths, atmospheres), MACHINE (master, MORPH,
//                 ENERGY, voyage, glide, tuning, Notes in), + = ESPACE (the
//                 reverb and the echo; 2/2 Absorb and Freeze).
// Everywhere: the row above the pads selects a layer (Shift: mute it; Delete:
// its notes go, even under the pedal) in Note and Track; In / Out = the layer
// before / after; the scene buttons are the eight atmospheres (the whole state:
// tap = on the next bar, then the morph; Shift + tap = now; hold = store (an
// empty one or the one that plays, never over another filled one:
// core/SceneHold.hpp);
// Delete + tap = clear; Duplicate + tap = the atmosphere playing copied there;
// Undo takes a recall back); the strip is ENERGY, the breath; Octave -/+ the
// selected layer's octave; Accent = ABSORB (on / off; held + encoder 1 = its
// source: the jacks, the instrument of a slot of the Push, a layer; encoder 2
// = its level; the display names it and says when nothing comes in); Repeat =
// FREEZE (BRUME strikes no notes: no roll here); New = a new chord for the
// selected layer; Record = a capture pass of the tape loop; pedal 1 holds every
// note; User = the atmosphere as it plays into the bank; Undo = sixteen levels,
// Shift + Undo = redo. Notes from outside (V/OCT + GATE, or CHANT / CANOPEE
// next door with no cable) play the layer Notes in names, at their own pitch.
// The assignable jacks (core/ModIn.hpp, the same on the seven machines): MOD
// 1-4, a CV added to the control chosen without moving it: any control of the
// tabs of a layer ("3:TONE") or of the layer chosen ("*:TONE", it follows the
// selection), its eight macros, every native control of each engine ("3:PS
// Cutoff": heard while the layer holds that engine), or the machine's (not the
// engine of a layer: a CV does not swap engines); each with its amount knob
// (-100 ... +100 %, +5 V at 100 % = the whole travel). CV OUT 1-2: the LFO (the
// modulator of the layer chosen), ENERGY (the breath asked), MORPH (an
// atmosphere arriving), BREATH (the breath as it breathes), VOYAGE (how far the
// voyage's step is), LEVEL (the layer chosen), L1..L8 LEVEL, or any control as
// it plays. Device > MOD has three sub-pages: 1/3 the modulator (as before),
// 2/3 CV IN (encoders 1-4 the targets, 5-8 the amounts), 3/3 CV OUT (encoders
// 1-2 the sources, 3-4 their volts); on both the pads of row 8 are LEARN (lit =
// cabled, blinking = learning): tap, then turn any control in any tab (its
// value does not move); again = off; Delete + pad = cleared. A modulated
// control shows its value as it plays with '~', the header says MOD. Saved with
// the patch ("modIn", "cvOut"), not in the atmospheres nor in the bank; Undo
// takes a change of target back. The MOD 1-8 outputs (the modulators) are as
// they were.
// THE LIVE PAGE (core/Live.hpp, the charter § 11, 2026-10-26): the eight
// encoders of PLAY (the selected layer: Level ... Pan) are BRUME's live page.
// Each stays what it was until it is given another control: a finger on the
// encoder, Device, then turn any control of any tab ("LIVE 3 > MACHINE:
// ENERGY"; its value does not move; Note = learn off); Delete + a finger on
// the encoder = back to its own. It turns as its tab turns it ("*" follows
// the selected layer; a native control plays while its layer holds that
// engine, "--" otherwise), Undo takes it back; Shift + encoders stays the
// console. In the patch ("live", by key), not in the atmospheres nor the
// bank. Right-click the module > LIVE = the same; Push Core's console turns them.
// THE INSERT (core/Insert.hpp, 2026-10-25): one effect of the house on the
// sound of the machine (brume::Engine::ins). Device > FX 2/3 INSERT (encoder 1
// = the effect, 2 = MIX, 3 = POSITION, 4-8 = its main settings) and 3/3
// INSERT 2 (all of them); Add Effect opens INSERT when an effect is chosen.
// PRE (the default): on the dry mix, before the space (the sends go to the
// echo and the reverb as they are, in parallel); POST: at the output, after
// the duck. Each atmosphere keeps its insert (it comes half way through the
// morph), the bank too; a factory atmosphere from Browse leaves it. The layer
// outputs stay dry. None = the sound of before, sample for sample.
// THE EDITOR OF THE PANEL (core/Editor.hpp, 2026-10-26, RACINE the pilot):
// everything the Push sets, with the mouse on the panel. Its cells come from
// the same description as the Push's pages (slotAt, which slotOf is) and the
// jacks' keys (describeControl -> editorBuild): every page of the eight tabs
// for each layer (the elements 1-8; SOURCE as long as the engine of the layer
// shown, its macros and native controls named as on the display, rebuilt when
// an engine changes), the machine's controls, the insert and CV IN / CV OUT
// drawn by Core, the views (AMPLI: the swell up to the level and the release;
// MOD: the modulator of the layer). The panel asks (core::EditorLink: a
// value, the insert, an amount, a button of PanelAction: NEW, CLEAR, SOLO, a
// note of the field, ABSORB, FREEZE, TAPE, VOYAGE, PEDAL, a target of a
// modulator, a factory atmosphere, a sound of the engine, SAVE; Undo, a
// scene); takeEditorAsks() does it on the audio thread with the Push's own
// functions, each with its Undo (a drag = one entry); publishEditor() (the
// module, 30 times a second) shows the values, the engines and notes of the
// layers, the page and the layer the Push shows (the panel can follow), the
// buttons lit. The layer the panel shows is its own: it never moves the Push.
// (2026-11-03, wave 1) Five things more:
//   AN INSERT PER LAYER (brume::Engine::layerIns), as FORET's tracks: after
//   the layer's engine and tone, before its level, pan and sends; its LAYER
//   output takes it. Device > FX 4/5 LAYER INSERT and 5/5 LAYER INSERT 2 of
//   the selected layer (the mix's layout; encoder 3 names the layer: one
//   place, no POSITION). FX 1/5 has the two doses (encoder 6 the mix's insert
//   MIX, 7 the layer's): LIVE LEARN, MOD, a lock of the voyage reach them.
//   Add Effect: the layer's when it has one, else the mix's when it has one.
//   Kept with the atmospheres (half way through the morph), the bank, the
//   Undo, the patch ("layerInserts"); none in a factory atmosphere.
//   GEN / MUTATE (Gen.hpp), the house's grammar: New = MUTATE (a variation of
//   the anchor, slow: it glides over MORPH), Shift + New (let go) = GEN in
//   the style of PAS 3/3 GEN, Shift + New + a pad of the bottom row = GEN in
//   that style (DEEP FOREST SHIMMER DUB DARK DAWN CHOIR RISE), Shift + New +
//   a pad of row 2 = one kind (HARMONY = the old New: a new chord for the
//   selected layer, LAYERS, VOYAGE, MOTION, SPACE), Delete + New = back to
//   the anchor. GEN writes into the atmosphere that plays (or the first
//   empty one) and, PAS 3/3 Voyage on, the voyage of that atmosphere with
//   its locks. The anchor: what played before the first MUTATE; any other
//   change (a turn, a note, a scene, GEN, a load) makes the next MUTATE take
//   a new one. In the patch, the Undo.
//   LOCKS ON THE VOYAGE: in Clip, a step of the voyage held (row 8) + an
//   encoder of a Device tab = that control locked on the step ("*" by its
//   name), without Device the selected layer's eight; Delete + step held +
//   encoder = that lock off, Delete + a step = all its locks off. The step
//   reaches its atmosphere with its locks, glided over MORPH.
//   FILTRE: Tone, Timbre, then the filter controls of the layer's engine
//   (PS-3100 Cutoff ... FcM GEG, Plonk's noise filters, the 3 Sisters...).
//   AUTO STORE (MACHINE encoder 8), as RACINE: the atmosphere left keeps what
//   it played (a scene called, the voyage, Browse, the bank); on for a new
//   BRUME, off for a patch saved before it.
// THE LIVE BATCH (2026-11-05, charter "Live rules"):
//   * the atmosphere that plays: a tap = nothing (the display says "S3
//     PLAYING Shift=restart"); Shift + tap = from its start, now: the
//     atmosphere as it was called (its edits since dropped), glided over
//     MORPH, its chain counted from there;
//   * Select + scene = the atmosphere as stored by hand (a hold, GEN, a
//     copy), what AUTO STORE kept since dropped (brume::Engine::hand); one
//     entry of Undo; "S3 RELOADED";
//   * a scene held + encoder 1 = Next, encoder 2 = Bars of its chain, said
//     while held (PAS 5/5 CHAIN stays);
//   * Repeat: a tap = FREEZE on / off (as before), held = only while held;
//   * Mute held + a layer's button = its mute (as Shift + it), Solo held + it
//     = its solo.
// THE PAGES AGAIN (LOT2211, 2026-11-22; the keys and the sound unchanged):
//   AMPLI = how a note plays: Level, Swell, Release, Pan, Mute, Vel to,
//   Press to, RackNrg. MOD 1/3 = the modulator: Rate, Depth, Shape, Layer,
//   Targets, Offset, Move, Sync. FX 1 = the layer's three sends (Space: into
//   BRUME's own space; Reverb, Echo: Core's), Duck, the two returns of the own
//   space (Own Rvb, Own Echo), LInsMIX, InsMIX: no hole. + ESPACE 2/3 DETAIL,
//   3/3 ABSORB (they were the other way). The values in their units: Swell,
//   Release, Glide, Decay, the modulators' period (or bars on the tempo),
//   MORPH and the voyage's lengths in bars, Low Cut / Bass Mono / Rv Cut in
//   hertz, FrzGrain in ms; Targets in words (LEVEL+1); "--" for what the
//   layer's engine does not hear (Source, Src Lvl, Partials).
// THE MATRIX (LOT0412 grille, 2026-12-04): a layer holding the Synthi AKS has
// one sub-page more in SOURCE, its last (Shift + Device from SOURCE 1), the
// MATRIX: the pads are a quarter of its 16 x 16 patchboard, Left / Right the
// quarter; tap = a pin in / out, a pad held + an encoder = its pin, Delete +
// a pad = as the patch (see Surface::matrixPage). The other pages, and every
// other engine, as before.
#include "../../core/GenFresh.hpp"  // (lot 27) GEN not twice the same
#include "../../core/Quantum.hpp"
#include "../../core/FmtValue.hpp"  // (corr surface) one way to write a value
#include "../../core/Words.hpp"  // (corr surface) the words of the display
#include "../../core/Editor.hpp"
#include "../rosee/PushShape.hpp"
#include "../../core/ShapeCells.hpp"  // (29/12) the shape of a layer
#ifdef PUSHRACK_APP
#include "../racine/XpanderMore.hpp"
#endif
#include "../../core/Guide.hpp"
#include "../../core/InsertMod.hpp"
#include "../../core/StylePages.hpp"  // (v2 styles melo) Shift + New + arrows = the pages of styles
#include "../../core/Live.hpp"
#include "../../core/ModIn.hpp"
#include "../../core/MachineFreeze.hpp"  // (lot0212) FREEZE: the loop's length
#include "../../core/SharedFxPage.hpp"  // (dekel vue) the names of REVERB/ECHO/DUCK
#include "../../core/NoteLink.hpp"
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"  // (patterns32) 32 atmospheres, the rack page on the buttons
#include "../../core/StepGrammar.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#include "../Machine.hpp"
#include "BrumeEngine.hpp"
#include "Gen.hpp"
#include "GenLevel.hpp"  // (r2) GEN at the level of the factory atmospheres (GenTrim)
#include "Sounds.hpp"

#include <cstdio>
#include <algorithm>
#include <atomic>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <string>

namespace pushbrume {

using namespace brume;
using push::ButtonColor;
using push::Led;
using push::PushColor;

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

/// The pages, on the buttons Note, Track and Clip (the charter's modes). The
/// numbers are saved: 2 was MOVEMENT and 3 VOYAGE (both are Clip now).
enum Mode { MODE_FIELD, MODE_LAYERS, MODE_TIME, MODE_COUNT };
inline const char* modeName(int m) {
	static const char* const n[MODE_COUNT] = {"NOTE", "TRACK", "CLIP"};
	return n[m >= 0 && m < MODE_COUNT ? m : 0];
}
constexpr float kHoldSeconds = core::kSceneStoreSeconds;  // a scene button held that long stores
/// A pad on a note that sounds: let go sooner than this, and not pressed
/// harder than kTapPressure, the note goes (a short tap); else it stays.
constexpr float kTapSeconds = 0.3f;
constexpr float kTapPressure = 0.25f;
/// A native control of the selected layer's engine on a Device page: this
/// base + layer * 100 + its index (not a Rack param, but the first eight are
/// its macros, which are).
constexpr int kNativeBase = 10000;
/// (2026-11-03) The controls of the surface that are neither Rack params nor
/// native controls, on the pages as this base + their number: the doses of
/// the inserts (the same numbers as the refs of the jacks and of the locks:
/// brume::kRefDose), AUTO STORE, GEN's settings.
constexpr int kSurfBase = kRefDose;
// (2026-11-04) S_PAGE ... S_OCT: PAS 4/4 CLIP, the old row of Clip as encoders
// under the same names (PAGE < > the voyage step, LEN - + its length, VOYAGE,
// FREEZE, OCT - + the selected layer's octave). Nothing saved of their own.
enum SurfCtl { S_INSDOSE, S_LDOSE0, S_AUTOSTORE = S_LDOSE0 + kLayers, S_GENSTYLE, S_GENDENS, S_GENMUT, S_GENVOY,
	S_PAGE, S_LEN, S_VOYAGE, S_FREEZE, S_OCT,
	// (2026-11-04) PAS 5/5 CHAIN (core/SceneChain.hpp): the atmosphere that
	// follows the one that plays, after how many bars. Saved as "sceneChain".
	S_CHNEXT, S_CHBARS,
	// (2026-11-05, sound batch) FX 6/6 SEND/DUCK: each layer's SEND A / SEND B
	// to Push Core's shared reverb / echo, the Duck's source, attack, hold,
	// curve (its depth and release are Duck and DuckRel, as before).
	// brume::Engine::coreFx; saved as "coreFx".
	S_SENDA0, S_SENDB0 = S_SENDA0 + kLayers, S_DKSRC = S_SENDB0 + kLayers, S_DKATK, S_DKHOLD, S_DKCURVE,
	// (2026-11-05, son) +ESPACE 3/3 DETAIL: the 224's pre-delay, tone and
	// diffusion, the tape echo on the tempo and its width (Space.hpp). The
	// machine's (engine.detail): saved as "spaceDetail", in the Undo.
	S_RVPRE, S_RVTONE, S_RVDIFF, S_ECSYNC, S_ECWIDTH,
	// (FINAL) The floor (brume::Engine::Fin): LOW CUT (+ESPACE 1/3, 8), BASS
	// MONO and Rv Cut (+ESPACE 3/3, 7 and 4), RACK NRG (AMPLI 7), each
	// modulator on the tempo (AMPLI 8 for the layer's, Clip encoder 7). Saved
	// as "final", in the Undo.
	S_LOWCUT, S_BASSMONO, S_VERBCUT, S_RACKNRG, S_MSYNC0,
	// (ultime) PAS 2/5 GEN: the Target of GEN and MUTATE (NOTES / SOUND /
	// ALL), the engines GEN draws from (CLASSIC: the nine of before; ALL: the
	// new ones too). Saved in the text ("gtarget").
	S_GENTARGET = S_MSYNC0 + kMods, S_GENPOOL,
	// (r2) PAS 2/5 GEN, encoders 5-6 (they were empty): the level a GEN of
	// sound lands on (OFF = as drawn) and the length of its voyage's steps.
	// Saved in the text ("glevel"; absent: -21 LUFS and the style's lengths).
	S_GENLVL, S_GENBARS,
	// (v1 coherence) FX 6/7 SENDS: each layer's SEND C / SEND D to Core's buses C
	// and D (volume2). brume::Engine::coreFx; saved in "coreFx" (after the 20 of before).
	S_SENDC0, S_SENDD0 = S_SENDC0 + kLayers, S_SENDCDEND = S_SENDD0 + kLayers,
	// (v2 FRICHE) FRICHE's pulse (brume/Friche.hpp, engine.pulse, kept in each
	// atmosphere): the machine's macros (its LIVE page: ROLL GRIT DEPTH METAL
	// MOTION SPACE DARK LEVEL), each layer's gate (its division, its depth,
	// the filter it opens). Saved with the atmospheres ("pulse").
	S_FROLL = S_SENDCDEND, S_FGRIT, S_FLOW, S_FMETAL, S_FMOTION, S_FDARK,
	S_FDIV0, S_FGATE0 = S_FDIV0 + kLayers, S_FFILT0 = S_FGATE0 + kLayers, S_FEND = S_FFILT0 + kLayers,
	// (dekel vue) S_LAYOUT (MACHINE 2/2 SETUP: SIMPLE / EXPERT) is gone with
	// that page: every BRUME is EXPERT ("layout 1" of a patch is read, not kept).
	// (lot 0812C, C7) CHORDS: how the field follows CANOPEE's chord (OFF /
	// ROOT / TONES / PEDAL, engine.chordMode), PAS 4/4 CLIP encoder 8 (it was
	// empty). Saved in the text ("chord"; absent: OFF, a patch of before).
	S_CHORDS = S_FEND + 1,
	// (lot2012 filtres) Each layer's own filter past its Tone (LayerFilt.hpp,
	// engine.filt, kept in each atmosphere): MODEL (TONE = as before) and RESO,
	// the last page of FILTRE. Saved in "lfilt" lines.
	S_FMODEL0, S_FRESO0 = S_FMODEL0 + kLayers, S_FXFM0 = S_FRESO0 + kLayers, S_FENV0 = S_FXFM0 + kLayers, S_FILTEND = S_FENV0 + kLayers,  // (lot2012 restes3) + XFM; (corrfiltres) + ENV
	S_COUNT = S_FILTEND };
static_assert(S_COUNT == kSurfShape0, "shape refs follow the layer filters");
static_assert(S_FMODEL0 == kSurfFiltModel0 && S_FRESO0 == kSurfFiltReso0 && S_FXFM0 == kSurfFiltXfm0 && S_FENV0 == kSurfFiltEnv0, "the engine's locks name the filters as the surface");
/// (lot2012 filtres) A control of a layer's own filter.
constexpr bool isFiltCtl(int n) { return n >= S_FMODEL0 && n < S_FILTEND; }
/// A control of one layer (its dose, its sends): the layer, else -1.
constexpr int surfLayer(int n) {
	if (isLayerShape(n))
		return shapeLayer(n);
	return n >= S_LDOSE0 && n < S_LDOSE0 + kLayers ? n - S_LDOSE0
	     : n >= S_SENDA0 && n < S_SENDA0 + kLayers ? n - S_SENDA0
	     : n >= S_SENDB0 && n < S_SENDB0 + kLayers ? n - S_SENDB0
	     : n >= S_SENDC0 && n < S_SENDC0 + kLayers ? n - S_SENDC0  // (v1 coherence)
	     : n >= S_SENDD0 && n < S_SENDD0 + kLayers ? n - S_SENDD0
	     : n >= S_FDIV0 && n < S_FDIV0 + kLayers ? n - S_FDIV0  // (v6 textures) FRICHE's pulse of the layer
	     : n >= S_FGATE0 && n < S_FGATE0 + kLayers ? n - S_FGATE0
	     : n >= S_FFILT0 && n < S_FFILT0 + kLayers ? n - S_FFILT0
	     : n >= S_FMODEL0 && n < S_FMODEL0 + kLayers ? n - S_FMODEL0  // (lot2012 filtres)
	     : n >= S_FRESO0 && n < S_FRESO0 + kLayers ? n - S_FRESO0
	     : n >= S_FXFM0 && n < S_FXFM0 + kLayers ? n - S_FXFM0  // (lot2012 restes3)
	     : n >= S_FENV0 && n < S_FENV0 + kLayers ? n - S_FENV0  // (corrfiltres)
	     : n >= S_MSYNC0 && n < S_MSYNC0 + kMods ? n - S_MSYNC0 : -1;  // (FINAL) the layer's modulator
}
/// (v2 FRICHE) A control of FRICHE's pulse.
constexpr bool isPulseCtl(int n) { return n >= S_FROLL && n < S_FEND; }
/// A control of +ESPACE 3/3 DETAIL (2026-11-05, son).
constexpr bool isDetailCtl(int n) { return n >= S_RVPRE && n <= S_ECWIDTH; }
/// A control of PAS 4/4 CLIP (2026-11-04).
constexpr bool isClipCtl(int n) { return n >= S_PAGE && n <= S_OCT; }
/// A control of PAS 5/5 CHAIN (2026-11-04).
constexpr bool isChainCtl(int n) { return n == S_CHNEXT || n == S_CHBARS; }
/// The sub-page of PAS that holds CHAIN. (r2) Folded into PAS 4/4 CLIP,
/// encoders 6-7 (they were empty): PAS 5/5 is gone (jeu.md, "replier").
constexpr int kPasChain = 3;

/// The hue of each layer: pearl, slate blue, pale violet, moss, mist, dusk,
/// sky, sepia.
inline PushColor hueOf(int l) {
	static const PushColor h[kLayers] = {PushColor::White, PushColor::Ocean, PushColor::Orchid, PushColor::Lime,
	                                     PushColor::Turquoise, PushColor::Pink, PushColor::Sky, PushColor::Amber};
	return h[l & 7];
}
/// Four steps of brightness of a layer's hue (the pearl is the white scale).
inline PushColor shadeOf(int l, float level) {
	PushColor h = hueOf(l);
	if (level <= 0.f)
		return PushColor::Off;
	if (h == PushColor::White)
		return level > 0.7f ? PushColor::WhiteVerified : level > 0.4f ? PushColor::White : level > 0.15f ? PushColor::Grey : PushColor::DarkGrey;
	return level > 0.7f ? push::light(h) : level > 0.4f ? h : level > 0.15f ? push::dim(h) : push::dark(h);
}

/// What the encoders turn for a modulator (Clip, a modulator tapped).
constexpr int kMoveEncoders = 7;  // (FINAL) + encoder 7: the modulator on the tempo (Sync)
inline int moveParam(int mod, int enc) {
	if (enc < 3)
		return pM(mod, enc == 0 ? M_RATE : enc == 1 ? M_DEPTH : M_SHAPE);
	if (enc == 3)
		return pM(mod, M_LAYER);
	if (enc == 4)
		return pM(mod, M_OFFSET);
	if (enc == 5)
		return pA(mod, A_MOVE);
	if (enc == 6)
		return kSurfBase + S_MSYNC0 + mod;  // (FINAL) the surface's own: no Rack param
	return -1;
}

/// The row above the pads in Clip: PAGE <, PAGE >, LEN -, LEN + (the grammar
/// of every machine, core/StepGrammar.hpp, on the voyage), then BRUME's four.
enum ClipTool { CT_VOYAGE = core::ROW_TOOL1, CT_FREEZE, CT_OCT_DOWN, CT_OCT_UP };
constexpr const char* kClipRowNames[push::kRowButtons] = {"PAGE <", "PAGE >", "LEN -", "LEN +", "VOYAGE", "FREEZE", "OCT -", "OCT +"};
/// Where the pressure goes, in words (the legend).
constexpr const char* kPressWords[PRESS_COUNT] = {"swell", "tone", "timbre", "send", "nothing"};

/// (LOT2211) The sub-pages of + ESPACE: 1 ESPACE, 2 DETAIL, 3 ABSORB (they
/// were ESPACE, ABSORB, DETAIL: the pages are not saved).
constexpr int kPlusDetail = 1, kPlusAbsorb = 2, kPlusPulse = 3;  // (v6) 4/4 PULSE

/// The shown native controls of an engine, in order: how many, and the index
/// of the n-th (its macros are the first eight).
inline int shownCount(int kind) {
	const NativeTable& t = nativeTable(kind);
	int n = 0;
	for (int i = 0; i < t.count; i++)
		n += t.defs[i].shown;
	return n;
}
inline int shownAt(int kind, int n) {
	const NativeTable& t = nativeTable(kind);
	for (int i = 0; i < t.count; i++)
		if (t.defs[i].shown && n-- == 0)
			return i;
	return -1;
}
inline int nativePages(int kind) { return (shownCount(kind) + push::kEncoders - 1) / push::kEncoders; }
/// (LOT0412 grille) An engine whose patchboard the pads show: SOURCE's last
/// sub-page is its MATRIX (the Synthi AKS's 16 x 16, a quarter on the pads).
constexpr bool hasMatrix(int kind) { return kind == K_SYNTHI; }
/// SOURCE's sub-pages: the setup, the native pages (one at least), the MATRIX.
inline int sourcePages(int kind) {
	int pages = nativePages(kind);
	return 1 + (pages < 1 ? 1 : pages) + (hasMatrix(kind) || kind == K_XPANDER ? 1 : 0);  // (lot 0412 rares2) + XPANDER's MATRIX
}

/// (2026-11-03) FILTRE: after BRUME's Tone and Timbre, the filter controls of
/// the engine (its native controls, in this order; -1 ends the list). They
/// stay on SOURCE too (every control of the engine there, as before).
inline const int* filterNatives(int kind) {
	static const int f[K_COUNT][16] = {
		{2, 4, -1},                                    // Mangrove: Formant, Air
		{E_SHAPE, -1},                                 // Easel: Shape (its Timbre is BRUME's Timbre's)
		{-1},                                          // Solina: no filter
		{0, 1, 3, 8, 9, 10, 11, 12, 28, 29, 30, -1},   // PS-3100: Cutoff, Peak, KbdFBal, ResoInt, Reso 1-3, ResoMG2, FcM On / MG1 / GEG
		{R_Q, R_FILTER, R_MODE, -1},                   // SMR: Res Q, Filter, Passes
		{-1},                                          // Grains
		{14, 15, 16, 17, 18, 19, 23, 25, -1},          // Plonk: N LP Cut / Env / Q, N HP Cut / Env / Q, R Tone, R LowCut
		{0, 1, 2, 3, 4, -1},                           // 3 Sisters: Freq, Span, Quality, FM amt, Mode
		{-1},                                          // Tape
		{TA_FILTER, TA_CUTOFF, TA_EMPHASIS, TA_CONTOUR, TA_CATTACK, TA_CDECAY, -1},  // (ultime) Taurus: the foot slider, its ladder
		{FM_INDEX, FM_BRIGHT, FM_SWELL, FM_FEEDBACK, -1},                            // FM: what opens it
		{WV_WAVE, WV_SPAN, WV_GRIT, -1},                                             // Wave: the place in the table
		{MI_COLOR, MI_HALO, -1},                                                     // Mimeo: its COLOR, HALO
		{nature::NA_TONE, nature::NA_SIZE, -1},                                       // (SONS4) Nature: its colour, near / far
		{additive::AD_SLOPE, additive::AD_FORMANT, additive::AD_WIDTH, additive::AD_EVEN, -1},  // (SONS4) Additive: the spectrum
		{vox::VX_VOWEL, vox::VX_BUZZ, vox::VX_OVERTONE, vox::VX_WHISTLE, -1},                     // (reana3) Vox: the tract
		// (v2 FRICHE) the industrial engines
		{indus::SH_CUTOFF, indus::SH_RESO, indus::SH_WAVE, -1},                          // Subharm: its ladder
		{indus::FB_TONE, indus::FB_SQUEAL, indus::FB_HARM, -1},                          // Feedback: the loop's filter
		{indus::MT_BRIGHT, indus::MT_DECAY, indus::MT_SPREAD, -1},                       // Metal: the sheet
		{indus::SP_BRIGHT, indus::SP_WIDTH, -1},                                         // Shepard: the bell
		{indus::RU_DECAY, indus::RU_DRIVE, indus::RU_NOISE, -1},                         // Rumble: the tail
		{indus::HU_TONE, indus::HU_BUZZ, -1},                                            // Hum: the iron
		{indus::LY_SHARP, indus::LY_DRIVE, indus::LY_FM, indus::LY_WET, -1},             // Lyra: the edge (LOT0312: + the delay's mix)
		{indus::SX_TILT, indus::SX_SHARP, indus::SX_BLUR, -1},                           // Spectral: the spectrum
		{nature::NA_TONE, nature::NA_SIZE, -1},                                          // Storm: as Nature
		{tanpura::TP_BRIGHT, tanpura::TP_JAWARI, tanpura::TP_DAMP, -1},                  // (lot 0312) Tanpura: the bridge, the strings
		{chaosdrone::CD_SMOOTH, chaosdrone::CD_CHAOS, chaosdrone::CD_DRIVE, -1},         // (lot 0312) Chaos: the edge
		{xpander::XP_CUTOFF, xpander::XP_RESO, xpander::XP_MODE, xpander::XP_ENVAMT, xpander::XP_ENVATK, xpander::XP_ENVDEC, -1},  // (lot 0312 rares) Xpander: its own
		{binaural::BN_HARM, binaural::BN_NOISE, binaural::BN_SOFT, -1},                  // (lot 0312) Binaural: the octave pair, the bed, the edges
		{synthidrone::SY_CUTOFF, synthidrone::SY_RESP, synthidrone::SY_SPRING, synthidrone::SY_COLOUR, -1},  // (LOT0312) Synthi: its diode filter, the springs
		{baschet::BA_WHISK, baschet::BA_TUNE, baschet::BA_PANEL, -1},  // (lot 2412) Baschet: the whisker, the metal sheet
		{scanned::SC_TENSION, scanned::SC_DAMP, scanned::SC_HAMMER, -1},  // (lot 2412) Scanned: what moves the shape
		{ans::AN_HEIGHT, ans::AN_STROKES, ans::AN_CHORD, -1},  // (lot 2412) ANS: how high, how many, how tied
		{dronecmd::DC_RESO, dronecmd::DC_DEPTH, dronecmd::DC_PDEPTH, -1},  // (lot 2412) DroneCmd: its band-pass and what sweeps it
		{resona::RE_DAMP, resona::RE_STRUCT, -1},  // (lot 2412 moteurs 2) Resona
		{fourses::FO_BOUNCE, fourses::FO_PULSE, -1},  // (lot 2512, circuits) Fourses
		{weird::WE_ODD, weird::WE_GLIDE, -1},  // Weird
	};
	return f[kind >= 0 && kind < K_COUNT ? kind : 0];
}
inline int filterCount(int kind) {
	const int* f = filterNatives(kind);
	int n = 0;
	while (f[n] >= 0)
		n++;
	return n;
}
/// FILTRE's pages: the first holds Tone, Timbre and six of the engine's, the next eight each.
inline int filterPages(int kind) {
	int n = filterCount(kind);
	return 1 + (n > 6 ? (n - 6 + push::kEncoders - 1) / push::kEncoders : 0);
}
/// (lot 7) AMPLI, after the layer's own swell (Attack, Release, Level): the envelopes of the engine, its native
/// controls named so (Taurus: Attack .. Decay, Contour, CntAtk, CntDecay; Xpander: Env...; Solina: Cresc, Sustain;
/// PS-3100: Expand .. Release and its general envelope, GEG; Synthi: Trapez). They stay on SOURCE too.
/// The names are looked at once, for every engine (as the module is built: Brume.cpp).
struct EnvNatives {
	static constexpr int kMax = 2 * push::kEncoders;
	int count = 0;
	int at[kMax] = {};
};
inline const EnvNatives& envNatives(int kind) {
	struct All {
		EnvNatives of[K_COUNT];
	};
	static const All all = [] {
		static const char* const kWords[] = {"Attack", "Atk", "Decay", "Dec", "Sust", "Release", "Env", "Swell",
		                                     "Cresc", "Contour", "Expand", "GEG Dly", "GEG Rel", "Trapez"};
		All made;
		for (int k = 0; k < K_COUNT; k++) {
			const NativeTable& t = nativeTable(k);
			for (int i = 0; i < t.count && made.of[k].count < EnvNatives::kMax; i++) {
				bool env = false;
				for (const char* w : kWords)
					env = env || (t.defs[i].name && std::strstr(t.defs[i].name, w));
				if (env && t.defs[i].shown)
					made.of[k].at[made.of[k].count++] = i;
			}
		}
		return made;
	}();
	return all.of[kind >= 0 && kind < K_COUNT ? kind : 0];
}
/// The n-th one the engine shows, -1 = none.
inline int envNativeAt(int kind, int n) {
	const EnvNatives& e = envNatives(kind);
	return n >= 0 && n < e.count ? e.at[n] : -1;
}
inline int envPages(int kind) { return (envNatives(kind).count + push::kEncoders - 1) / push::kEncoders; }
/// The place of native control `i` among those an engine shows (-1: hidden).
inline int shownIndex(int kind, int i) {
	const NativeTable& t = nativeTable(kind);
	if (i < 0 || i >= t.count || !t.defs[i].shown)
		return -1;
	int n = 0;
	for (int j = 0; j < i; j++)
		n += t.defs[j].shown;
	return n;
}

// --- the assignable jacks (core/ModIn.hpp) -------------------------------------------
/// The amounts of MOD 1-4: Rack params after the macros (ids 278-281).
constexpr int kModAmtId = kRackParams;
/// The refs of the targets: a Rack id (a control of a layer, of the machine,
/// a macro), a native control of an engine of a layer (kNatRef), or one of the
/// layer chosen ("*", kStarRef + its code, resolved at each sample).
constexpr int kNatRef = 100000, kStarRef = 200000;
constexpr int kDriftRef = 96000, kMatrixRef = 97000;
static_assert(kSurfBase + kSurfShape0 + kLayers * core::shape::SH_COUNT <= kDriftRef, "after the layer shapes");
#ifdef PUSHRACK_APP
static_assert(kMatrixRef + kLayers * racine::xpm::kAts <= kNatRef, "before the native controls");
#endif
// (ultime) brume::nativeRef: the first nine engines as saved before, the others in a space of their own.
constexpr int natRef(int layer, int kind, int i) { return nativeRef(layer, kind, i); }
/// The code of a control of a layer, for "*": A 0-7, B 10-17, the modulator
/// 20-25, a macro 30-37, a native control 1000 + kind * 100 + index.
constexpr int kStarB = 10, kStarM = 20, kStarMacro = 30, kStarNative = 1000;
/// (2026-11-03) The code of the layer's insert MIX, for "*".
constexpr int kStarDose = 40;
/// (ultime) The codes of the layer's SEND A / SEND B (FX 6/6), for "*".
constexpr int kStarSendA = 50, kStarSendB = 51;
/// (v6 textures) SEND C / SEND D (FX 6/7, v1 coherence) and FRICHE's gate and filter
/// of the layer (the pulse), for "*": MOD and LIVE targets, after those of before.
constexpr int kStarSendC = 52, kStarSendD = 53, kStarFGate = 54, kStarFFilt = 55;
/// (lot2012 filtres) The layer's own filter: MODEL and RESO (FILTRE's targets, after TONE).
constexpr int kStarFModel = 56, kStarFReso = 57;
constexpr int kStarFXfm = 58, kStarFEnv = 59;
/// (ultime v2) The main settings of the inserts (core/InsertMod.hpp, encoders
/// 4-8 of INSERT): the mix's insert at kInsModRef + place ("INS_FILTER_1"),
/// the layer chosen's at kStarRef + kStarIns + place ("*INS_FILTER_1"),
/// resolved to kInsModRef + (1 + layer) * kInsModStride + place. Saved by key.
constexpr int kInsModRef = 300000, kInsModStride = 1000, kStarIns = 5000;
constexpr int kSlotWidth = core::kInsertParams + 1, kSlotBase = kInsModStride - 2 * kSlotWidth;
static_assert(core::kInsertModCount <= kSlotBase, "slot targets follow effect targets");
static_assert(kMods == core::kModSourcesEvery - core::MSRC_SLOW1, "one slow source per layer");
static_assert(core::kInsertModCount < kInsModStride, "one insert's places fit its stride");
static_assert(kStarRef + kStarIns + core::kInsertModCount < kInsModRef, "the star refs stay under the inserts'");
static_assert(kNatRef == kRefNative, "the jacks and the locks name a native control the same way");
static_assert(kInsModRef == kRefInsLock && kInsModStride == kRefInsStride, "(r2, D9) the jacks and the locks name an insert's setting the same way");
/// Keys of the targets (saved in the patch: never renamed).
constexpr const char* kAKeys[A_COUNT] = {"LEVEL", "TIMBRE", "TONE", "SWELL", "RELEASE", "SEND", "MOVE", "PAN"};
constexpr const char* kBKeys[B_COUNT] = {"ENGINE", "OCTAVE", "MUTE", "SPREAD", "SOURCE", "FEED", "POSITION", "PARTIALS"};
constexpr const char* kMKeys[M_COUNT] = {"MRATE", "MDEPTH", "MSHAPE", "MLAYER", "MTARGETS", "MOFFSET"};
constexpr const char* kGKeys[G_COUNT] = {"MORPH", "GLIDE", "TUNING", "BREATH", "ABSSRC", "ABSLEVEL", "FRZSIZE", "FRZREL",
                                         "REVDECAY", "REVPROG", "SHIMMER", "REVLEVEL", "ECHORATE", "ECHOFDBK", "ECHOLEVEL", "MASTER"};
constexpr const char* kXKeys[X_COUNT] = {"PRESSTO", "VELTO", "DUCK", "DUCKREL", "NOTEIN"};
constexpr const char* kKindKeys[K_COUNT] = {"MANGROVE", "EASEL", "SOLINA", "PS3100", "SMR", "GRAINS", "PLONK", "SISTERS", "TAPE",
                                            "TAURUS", "FM", "WAVE", "MIMEO", "NATURE", "ADDITIVE", "VOX",  // (ultime); (SONS4) NATURE
                                            "SUBHARM", "FEEDBACK", "METAL", "SHEPARD", "RUMBLE", "HUM", "LYRA", "SPECTRAL", "STORM",  // (v2 FRICHE)
                                            "TANPURA", "CHAOS",  // (lot 0312)
                                            "XPANDER",  // (lot 0312 rares)
                                            "BINAURAL",  // (lot 0312 petits)
                                            "SYNTHI",  // (lot 0312 croise)
                                            "BASCHET",  // (lot 2412)
                                            "SCANNED",  // (lot 2412)
                                            "ANS",  // (lot 2412)
                                            "DRONECMD",  // (lot 2412)
                                            "RESONA",
                                            "FOURSES", "WEIRD"};  // (lot 2412 moteurs 2)
constexpr const char* kKindCodes[K_COUNT] = {"Mg", "Es", "So", "PS", "SM", "Gr", "Pk", "3S", "Tp", "Ta", "FM", "PG", "Mi", "Na", "Ad", "Dr",
                                             "Sh", "Fb", "Mt", "Sp", "Ru", "Hu", "Ly", "Sx", "St",
                                             "Tn", "Ch",  // (lot 0312)
                                             "Xp",  // (lot 0312 rares)
                                             "Bn",  // (lot 0312 petits)
                                             "Sy",  // (lot 0312 croise)
                                            "Bc",  // (lot 2412)
                                            "Sc",  // (lot 2412)
                                            "An",  // (lot 2412)
                                            "Dc",  // (lot 2412)
                                            "Re",
                                            "Fs", "Wd"};  // (lot 2412 moteurs 2)
/// BRUME's own CV OUT sources (after OFF, LFO = the modulator of the layer
/// chosen, ENERGY, MORPH).
enum CvNaturalId { CVN_BREATH, CVN_VOYAGE, CVN_LEVEL, CVN_L1, CVN_COUNT = CVN_L1 + kLayers };
inline const core::CvNatural* cvNaturals() {
	static const core::CvNatural n[CVN_COUNT] = {
		{"@BREATH", "BREATH", core::CV_UNI},   // the breath as it breathes (the strip, followed slowly)
		{"@VOYAGE", "VOYAGE", core::CV_UNI},   // how far the voyage's step is (0 V: no voyage)
		{"@LEVEL", "LEVEL", core::CV_UNI},     // the level of the layer chosen (its follower)
		{"@L1LEVEL", "L1 LEVEL", core::CV_UNI}, {"@L2LEVEL", "L2 LEVEL", core::CV_UNI}, {"@L3LEVEL", "L3 LEVEL", core::CV_UNI},
		{"@L4LEVEL", "L4 LEVEL", core::CV_UNI}, {"@L5LEVEL", "L5 LEVEL", core::CV_UNI}, {"@L6LEVEL", "L6 LEVEL", core::CV_UNI},
		{"@L7LEVEL", "L7 LEVEL", core::CV_UNI}, {"@L8LEVEL", "L8 LEVEL", core::CV_UNI},
	};
	return n;
}

/// What a MOD jack can aim at, tab by tab as the Push shows them: for the
/// layer chosen ("*") and each layer ("1".."8") its controls, its eight
/// macros and every native control of each of the nine engines past them
/// ("3:PS ResoInt": heard while the layer holds the PS-3100), then the
/// machine's. Not the engine of a layer (B_ENGINE).
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		static const core::TabSet kShape = {{2, 1, 1, 1, 3, 2, 1, 2}, "SPACE"};
		t.build(kShape, 1, [](int, int, int, core::ModTarget&) { return false; });  // the tabs; each control below
		// Per tab: the layer's controls (codes), then the machine's (Rack ids, < 0 = none).
		struct TabList {
			int tab, page;
			int layer[16];
			int nLayer;
			int machine[20];
			int nMachine;
		};
		auto A = [](int c) { return c; };
		auto B = [](int c) { return kStarB + c; };
		auto M = [](int c) { return kStarM + c; };
		TabList lists[] = {
			{core::TAB_SOURCE, 1, {B(B_OCTAVE), B(B_BANK), B(B_SPREAD), B(B_SOURCE), B(B_FEED), B(B_POSITION), A(A_TIMBRE), kStarMacro + 0, kStarMacro + 1,
			                       kStarMacro + 2, kStarMacro + 3, kStarMacro + 4, kStarMacro + 5, kStarMacro + 6, kStarMacro + 7},
			 15, {}, 0},
			{core::TAB_FILTRE, 3, {A(A_TONE), kStarFModel, kStarFReso}, 3, {}, 0},  // (lot2012 filtres) + the layer's MODEL, RESO
			{core::TAB_AMPLI, 4, {A(A_LEVEL), A(A_ATTACK), A(A_RELEASE), A(A_PAN), B(B_MUTE)}, 5, {pX(X_VELTO)}, 1},
			// (ultime) + SEND A / SEND B of each layer (FX 6/6), after those of before.
			{core::TAB_FX, 5, {A(A_SEND), kStarDose, kStarSendA, kStarSendB, kStarSendC, kStarSendD}, 6, {pX(X_DUCK), pX(X_DUCKREL), pG(G_REV_RETURN), pG(G_ECHO_RETURN), kSurfBase + S_INSDOSE}, 5},
			// (v6 textures) + FRICHE's pulse: each layer's gate and filter, the machine's GRIT LOW METAL MOTION DARK.
			{core::TAB_MOD, 6, {M(M_RATE), M(M_DEPTH), M(M_SHAPE), M(M_LAYER), M(M_TARGETS), M(M_OFFSET), A(A_MOVE), kStarFGate, kStarFFilt}, 9,
			 {pX(X_PRESSTO), kSurfBase + S_FGRIT, kSurfBase + S_FLOW, kSurfBase + S_FMETAL, kSurfBase + S_FMOTION, kSurfBase + S_FDARK}, 6},
			{core::TAB_PAS, 9, {}, 0, {kVoyageDur + 0, kVoyageDur + 1, kVoyageDur + 2, kVoyageDur + 3, kVoyageDur + 4, kVoyageDur + 5, kVoyageDur + 6,
			                           kVoyageDur + 7, kVoyageStep + 0, kVoyageStep + 1, kVoyageStep + 2, kVoyageStep + 3, kVoyageStep + 4,
			                           kVoyageStep + 5, kVoyageStep + 6, kVoyageStep + 7},
			 16},
			{core::TAB_MACHINE, 11, {}, 0, {pG(G_MASTER), pG(G_MORPH), pG(G_BREATH), kVoyageOn, pG(G_GLIDE), pG(G_TUNING), pX(X_NOTEIN)}, 7},
			{core::TAB_PLUS, 12, {}, 0, {pG(G_REV_DECAY), pG(G_REV_SIZE), pG(G_SHIMMER), pG(G_ECHO_TIME), pG(G_ECHO_FEEDBACK), pG(G_ABSORB_SRC),
			                             pG(G_ABSORB_GAIN), pG(G_FREEZE_SIZE), pG(G_FREEZE_RELEASE),
			                             // (ultime) the floor and the detail of the final batch, after those of before
			                             kSurfBase + S_LOWCUT, kSurfBase + S_BASSMONO, kSurfBase + S_VERBCUT, kSurfBase + S_RVPRE, kSurfBase + S_RVTONE,
			                             kSurfBase + S_RVDIFF, kSurfBase + S_ECWIDTH},
			 16},
		};
		for (const TabList& tl : lists) {
			for (int i = 0; i < tl.nMachine; i++) {
				int id = tl.machine[i];
				core::ModTarget m;
				if (id >= kSurfBase) {
					// (2026-11-03) the insert's MIX; (ultime) the floor and the detail (their surfDef keys and names).
					switch (id - kSurfBase) {
						case S_LOWCUT: m.set("LOWCUT", "", "Low Cut", id, 0.f, 1.f, false); break;
						case S_BASSMONO: m.set("BASSMONO", "", "BassMono", id, 0.f, 1.f, false); break;
						case S_VERBCUT: m.set("RV_CUT", "", "Rv Cut", id, 0.f, 1.f, false); break;
						case S_RVPRE: m.set("RV_PRE", "", "Rv Pre", id, 0.f, 1.f, false); break;
						case S_RVTONE: m.set("RV_TONE", "", "Rv Tone", id, 0.f, 1.f, false); break;
						case S_RVDIFF: m.set("RV_DIFF", "", "Rv Diff", id, 0.f, 1.f, false); break;
						case S_ECWIDTH: m.set("EC_WIDTH", "", "EcWidth", id, 0.f, 1.f, false); break;
						// (v6 textures) FRICHE's pulse: the keys of its surface controls (surfDef)
						case S_FGRIT: m.set("FGRIT", "", "Grit", id, 0.f, 1.f, false); break;
						case S_FLOW: m.set("FDEPTH", "", "Depth", id, 0.f, 1.f, false); break;
						case S_FMETAL: m.set("FMETAL", "", "Metal", id, 0.f, 1.f, false); break;
						case S_FMOTION: m.set("FMOTION", "", "Motion", id, 0.f, 1.f, false); break;
						case S_FDARK: m.set("FDARK", "", "Dark", id, 0.f, 1.f, false); break;
						default: m.set("INSDOSE", "", "InsMIX", id, 0.f, 1.f, false); break;
					}
				}
				else if (id >= kExtraBase) {
					const ParamDef& d = extraDef(id - kExtraBase);
					m.set(kXKeys[id - kExtraBase], "", d.shortName, id, d.min, d.max, d.stepped);
				}
				else {
					const ParamDef& d = param(id);
					char key[24];
					if (id >= kVoyageStep)
						std::snprintf(key, sizeof(key), "VOYSTEP%d", id - kVoyageStep + 1);
					else if (id >= kVoyageDur)
						std::snprintf(key, sizeof(key), "VOYLEN%d", id - kVoyageDur + 1);
					else if (id == kVoyageOn)
						std::snprintf(key, sizeof(key), "VOYAGE");
					else
						std::snprintf(key, sizeof(key), "%s", kGKeys[id - kGlobalBase]);
					m.set(key, "", d.shortName, id, d.min, d.max, d.stepped);
				}
				t.add(m, tl.tab, tl.page);
			}
			for (int el = -1; el < kLayers; el++) {
				char pre[4];
				if (el < 0)
					std::snprintf(pre, sizeof(pre), "*");
				else
					std::snprintf(pre, sizeof(pre), "%d", el + 1);
				auto add = [&](int code, const char* keyTail, const char* name, int ref, float lo, float hi, bool step) {
					core::ModTarget m;
					char key[24];
					std::snprintf(key, sizeof(key), "%s_%s", pre, keyTail);
					m.set(key, pre, name, el < 0 ? kStarRef + code : ref, lo, hi, step);
					t.add(m, tl.tab, tl.page);
				};
				for (int i = 0; i < tl.nLayer; i++) {
					int code = tl.layer[i];
					if (code == kStarDose) {  // (2026-11-03) the layer's insert MIX
						add(code, "INSDOSE", "LInsMIX", kSurfBase + S_LDOSE0 + (el < 0 ? 0 : el), 0.f, 1.f, false);
						continue;
					}
					if (code == kStarSendA || code == kStarSendB) {  // (ultime) its sends to Core's shared FX
						bool a = code == kStarSendA;
						// (dekel vue) names: once Send A / B
						add(code, a ? "SENDA" : "SENDB", a ? "Reverb" : "Echo", kSurfBase + (a ? S_SENDA0 : S_SENDB0) + (el < 0 ? 0 : el), 0.f, 1.f, false);
						continue;
					}
					if (code == kStarSendC || code == kStarSendD) {  // (v6 textures)
						bool c3 = code == kStarSendC;
						add(code, c3 ? "SENDC" : "SENDD", c3 ? core::words::kGrains : core::words::kShimmer, kSurfBase + (c3 ? S_SENDC0 : S_SENDD0) + (el < 0 ? 0 : el), 0.f, 1.f, false);
						continue;
					}
					if (code == kStarFGate || code == kStarFFilt) {  // (v6 textures) FRICHE's pulse
						bool gt = code == kStarFGate;
						add(code, gt ? "FGATE" : "FFILT", gt ? "Gate" : "Filt", kSurfBase + (gt ? S_FGATE0 : S_FFILT0) + (el < 0 ? 0 : el), 0.f, 1.f, false);
						continue;
					}
					if (code == kStarFModel || code == kStarFReso) {  // (lot2012 filtres)
						bool md = code == kStarFModel;
						add(code, md ? "FMODEL" : "FRESO", md ? "Model" : "Reso", kSurfBase + (md ? S_FMODEL0 : S_FRESO0) + (el < 0 ? 0 : el), 0.f,
						    md ? core::kOwnFilters - 1.f : 1.f, md);
						continue;
					}
					if (code >= kStarMacro) {
						char k[12], n[12];
						std::snprintf(k, sizeof(k), "MACRO%d", code - kStarMacro + 1);
						std::snprintf(n, sizeof(n), "Macro %d", code - kStarMacro + 1);
						add(code, k, n, pMacro(el < 0 ? 0 : el, code - kStarMacro), 0.f, 1.f, false);
						continue;
					}
					int id = code >= kStarM ? pM(el < 0 ? 0 : el, code - kStarM) : code >= kStarB ? pB(el < 0 ? 0 : el, code - kStarB) : pA(el < 0 ? 0 : el, code);
					const ParamDef& d = param(id);
					const char* k = code >= kStarM ? kMKeys[code - kStarM] : code >= kStarB ? kBKeys[code - kStarB] : kAKeys[code];
					add(code, k, d.shortName, id, d.min, d.max, d.stepped);
				}
				// SOURCE: every native control of each engine past its macros.
				if (tl.tab == core::TAB_SOURCE)
					for (int kd = 0; kd < K_COUNT; kd++) {
						int shown = shownCount(kd);
						for (int n = kMacros; n < shown; n++) {
							int i = shownAt(kd, n);
							const NativeDef& d = nativeTable(kd).defs[i];
							char k[24], nm[12];
							std::snprintf(k, sizeof(k), "N%s_%d", kKindKeys[kd], i);
							std::snprintf(nm, sizeof(nm), "%s %s", kKindCodes[kd], d.name);
							add(kStarNative + kd * 100 + i, k, nm, natRef(el < 0 ? 0 : el, kd, i), d.min, d.max,
							    d.kind == core::DEV_SWITCH || d.kind == core::DEV_NUMBER);
						}
					}
			}
		}
		// (ultime v2) The main settings of the inserts, after everything of before:
		// the mix's ("INS_<fx>_<n>"), the layer chosen's ("*INS_<fx>_<n>").
		core::insertModAdd(t, "", "", kInsModRef, core::TAB_FX, 5);
		core::insertModAdd(t, "*", "*", kStarRef + kStarIns, core::TAB_FX, 5);
		// (r1) Then each layer's by its name ("3INS_<fx>_<n>": a jack stays on
		// layer 3 whatever layer the Push shows), after everything of before.
		for (int l = 0; l < kLayers; l++) {
			char pre[4];
			std::snprintf(pre, sizeof(pre), "%d", l + 1);
			core::insertModAdd(t, pre, pre, kInsModRef + (1 + l) * kInsModStride, core::TAB_FX, 5);
		}
		pushshape::addTargets(t, kSurfBase + kSurfShape0, kLayers, kLayerShape, kLayerShapes, 3, 4);
		// Append only. The page and the editor match these targets by key.
		auto fx = [&](const char* key, const char* pre, const char* name, int ref) {
			core::ModTarget m;
			m.set(key, pre, name, ref, 0.f, 1.f, false);
			t.add(m, core::TAB_FX, 5);
		};
		fx("DUCKATK", "", "Duck Attack", kSurfBase + S_DKATK);
		fx("DUCKHOLD", "", "Duck Hold", kSurfBase + S_DKHOLD);
		fx("DUCKCURVE", "", "Duck Curve", kSurfBase + S_DKCURVE);
		for (int l = -1; l < kLayers; l++) {
			char pre[4] = "*", key[24];
			if (l >= 0) std::snprintf(pre, sizeof(pre), "%d", l + 1);
			core::ModTarget m;
			std::snprintf(key, sizeof(key), "%s_FXFM", pre);
			m.set(key, pre, "XFM", l < 0 ? kStarRef + kStarFXfm : kSurfBase + S_FXFM0 + l, 0.f, 1.f, false);
			t.add(m, core::TAB_FILTRE, 3);
			std::snprintf(key, sizeof(key), "%s_FENV", pre);
			m.set(key, pre, "Filter Env", l < 0 ? kStarRef + kStarFEnv : kSurfBase + S_FENV0 + l, -1.f, 1.f, false);
			t.add(m, core::TAB_FILTRE, 3);
		}
		for (int e = 0; e <= kLayers; e++) {
			char pre[4] = "";
			if (e) std::snprintf(pre, sizeof(pre), "%d", e);
			for (int slot = 0; slot < 2; slot++) {
				int base = kInsModRef + e * kInsModStride + kSlotBase + slot * kSlotWidth;
				char key[24], name[12];
				const int ins = (e ? 1 : 3) + slot;
				for (int k = 0; k < core::kInsertParams; k++) {
					std::snprintf(key, sizeof(key), "%sINS%d_%d", pre, ins, k + 1);
					std::snprintf(name, sizeof(name), "Ins %d P%d", slot + 1, k + 1);
					fx(key, pre, name, base + k);
				}
				if (slot) {  // A already has INSDOSE
					std::snprintf(key, sizeof(key), "%sINS%d_MIX", pre, ins);
					fx(key, pre, "Ins 2 Mix", base + core::kInsertParams);
				}
			}
		}
		for (int l = 0; l < kLayers; l++) {
			char pre[4], key[24];
			std::snprintf(pre, sizeof(pre), "%d", l + 1);
			std::snprintf(key, sizeof(key), "%s_DRIFT", pre);
			core::ModTarget m;
			m.set(key, pre, "Gate Drift", kDriftRef + l, 0.f, 1.f, false);
			t.add(m, core::TAB_MOD, 6);
		}
#ifdef PUSHRACK_APP
		for (int l = 0; l < kLayers; l++) {
			using namespace racine::xpm;
			for (int k = 0; k < kAts; k++) {
				const At a = at(k);
				if (a.f == F_SRC || a.f == F_DST || a.f == F_LAGSRC || a.f == F_SHAPE || a.f == F_SYNC || a.f == F_FAST) continue;
				char pre[4], key[24], name[12];
				std::snprintf(pre, sizeof(pre), "%d", l + 1);
				std::snprintf(key, sizeof(key), "%s_OWN_XPM%d", pre, k);
				const char* group = a.f == F_AMT ? "M" : a.f == F_RATE || a.f == F_DELAY ? "L" : a.f == F_RAMP ? "R" : a.f == F_LAGRATE ? "X" : "E";
				std::snprintf(name, sizeof(name), "%s%d %.6s", group, a.it + 1, kFieldNames[a.f]);
				core::ModTarget m;
				m.set(key, pre, name, kMatrixRef + l * kAts + k, 0.f, float(fieldMax(a.f)), true);
				t.add(m, core::TAB_SOURCE, 1);
			}
		}
#endif
		t.setNaturals(cvNaturals(), CVN_COUNT, true);
		return &t;
	}();
	return *table;
}

// --- the editor of the panel (core/Editor.hpp, the lot "tout au Rack") ---------------
/// What encoder `enc` of flat page `page` of `tabs` turns for layer `l` holding
/// engine `kind`: a Rack id (a control of the layer, of the machine, a macro),
/// kNativeBase + l * 100 + the index of a native control past the macros, or
/// -1 (Surface::slotOf is this for the selected layer).
inline int slotAt(const core::TabSet& tabs, int page, int enc, int l, int kind) {
	int t = tabs.tabOf(page), sub = tabs.subOf(page);
	if (enc < 0 || enc >= push::kEncoders || t < 0 || l < 0 || l >= kLayers)
		return -1;
	switch (t) {
		case core::TAB_SOURCE: {
			if (sub == 0) {
				static const int kSetup[8] = {B_ENGINE, B_OCTAVE, B_BANK, B_SPREAD, B_SOURCE, B_FEED, B_POSITION, -1};
				return enc == 7 ? pA(l, A_TIMBRE) : pB(l, kSetup[enc]);
			}
			int n = (sub - 1) * push::kEncoders + enc;
			int i = shownAt(kind, n);
			if (i < 0)
				return -1;
			return n < kMacros ? pMacro(l, n) : kNativeBase + l * 100 + i;
		}
		case core::TAB_FILTRE: {
			if (sub == filterPages(kind)) {  // (lot2012 filtres) the last page: the layer's own filter
				// (lot2012 restes3) encoder 4: XFM, the layer moved by its neighbour (1<>2, 3<>4...)
				const int kOwn[8] = {kSurfBase + S_FMODEL0 + l, pA(l, A_TONE), kSurfBase + S_FRESO0 + l, kSurfBase + S_FXFM0 + l, kSurfBase + S_FENV0 + l, -1, -1, -1};  // (corrfiltres) 5: ENV
				return kOwn[enc];
			}
			if (sub == 0 && enc < 2)
				return enc == 0 ? pA(l, A_TONE) : pA(l, A_TIMBRE);
			// (2026-11-03) The engine's filter controls: as SOURCE turns them
			// (a macro for the first eight it shows, else the native control).
			int k = sub == 0 ? enc - 2 : 6 + (sub - 1) * push::kEncoders + enc;
			if (k >= filterCount(kind))
				return -1;
			int i = filterNatives(kind)[k], n = shownIndex(kind, i);
			if (n < 0)
				return -1;
			return n < kMacros ? pMacro(l, n) : kNativeBase + l * 100 + i;
		}
		case core::TAB_AMPLI: {
			if (sub > 0) {  // (lot 7) the engine's envelopes, as SOURCE turns them
				const int i = envNativeAt(kind, (sub - 1) * push::kEncoders + enc), n = shownIndex(kind, i);
				return n < 0 ? -1 : n < kMacros ? pMacro(l, n) : kNativeBase + l * 100 + i;
			}
			static const int kAmp[8] = {pA(0, A_LEVEL), pA(0, A_ATTACK), pA(0, A_RELEASE), pA(0, A_PAN), -1, -1, -1, -1};
			if (enc < 4)
				return kAmp[enc] + l * A_COUNT;
			// (LOT2211) How a note plays: 6 Vel to, 7 Press to (it was MOD 1/3's 8),
			// 8 RackNrg; the modulator's Sync (AMPLI 8 before) is on MOD 1/3, 8.
			return enc == 4 ? pB(l, B_MUTE) : enc == 5 ? pX(X_VELTO) : enc == 6 ? pX(X_PRESSTO) : kSurfBase + S_RACKNRG;
		}
		case core::TAB_FX: {
			if (sub == 5) {  // (v1 coherence) FX 6/7 SENDS: the layer's four sends, A B C D (kFxSends)
				const int kS[8] = {kSurfBase + S_SENDA0 + l, kSurfBase + S_SENDB0 + l, kSurfBase + S_SENDC0 + l, kSurfBase + S_SENDD0 + l, -1, -1, -1, -1};
				return kS[enc];
			}
			if (sub == 6) {  // (2026-11-05) FX 7/7 (once 6/6) SEND/DUCK (kFxSendDuck)
				const int kSd[8] = {kSurfBase + S_SENDA0 + l, kSurfBase + S_SENDB0 + l, kSurfBase + S_DKSRC, pX(X_DUCK),
				                    kSurfBase + S_DKATK, kSurfBase + S_DKHOLD, pX(X_DUCKREL), kSurfBase + S_DKCURVE};
				return kSd[enc];
			}
			if (sub > 0)
				return -1;  // INSERT, INSERT 2: the insert (core::Insert); LAYER INSERT, LAYER INSERT 2: the layer's
			// (LOT2211) The layer's three sends first (its own space, Core's
			// REVERB and ECHO, which were only on REVERB/ECHO/DUCK), the duck's
			// depth, the own space's two returns, then the doses: the layer's
			// insert MIX and the mix's. DuckRel stays on REVERB/ECHO/DUCK (with
			// the rest of the duck); encoder 8 is no more a hole.
			const int kFx[8] = {pA(l, A_SEND), kSurfBase + S_SENDA0 + l, kSurfBase + S_SENDB0 + l, pX(X_DUCK), pG(G_REV_RETURN), pG(G_ECHO_RETURN),
			                    kSurfBase + S_LDOSE0 + l, kSurfBase + S_INSDOSE};
			return kFx[enc];
		}
		case core::TAB_MOD: {
			if (sub > 0)
				return -1;  // CV IN, CV OUT: the jacks
			// (LOT2211) 8 = Sync, the modulator on the tempo (it was AMPLI 8; Press to went to AMPLI 7).
			const int kMod[8] = {pM(l, M_RATE), pM(l, M_DEPTH), pM(l, M_SHAPE), pM(l, M_LAYER), pM(l, M_TARGETS), pM(l, M_OFFSET), pA(l, A_MOVE), kSurfBase + S_MSYNC0 + l};
			return kMod[enc];
		}
		case core::TAB_PAS: {
			// (ultime) The common rule of GEN: its page is PAS's second (it was
			// the third; the atmospheres of the voyage take its place): 1 Style,
			// 2 Density, 4 GenVoy (where it was), 3 Engines, 7 Target, 8 Mutate.
			if (sub == 1) {
				const int kGen[8] = {kSurfBase + S_GENSTYLE, kSurfBase + S_GENDENS, kSurfBase + S_GENPOOL, kSurfBase + S_GENVOY, kSurfBase + S_GENLVL, kSurfBase + S_GENBARS,
				                     kSurfBase + S_GENTARGET, kSurfBase + S_GENMUT};
				return kGen[enc];
			}
			if (sub < 3)
				return sub == 0 ? kVoyageDur + enc : kVoyageStep + enc;
			if (sub == 3) {  // (2026-11-04) PAS 4/4 CLIP: the old row of Clip; (r2) 6-7 the CHAIN (Next, Bars)
				const int kClip[8] = {kSurfBase + S_PAGE, kSurfBase + S_LEN, kSurfBase + S_VOYAGE, kSurfBase + S_FREEZE, kSurfBase + S_OCT,
				                      kSurfBase + S_CHNEXT, kSurfBase + S_CHBARS, kSurfBase + S_CHORDS};  // (lot 0812C, C7) 8 CHORDS
				return kClip[enc];
			}
			return -1;
		}
		case core::TAB_MACHINE: {
			const int kMac[8] = {pG(G_MASTER), pG(G_MORPH), pG(G_BREATH), kVoyageOn, pG(G_GLIDE), pG(G_TUNING), pX(X_NOTEIN), kSurfBase + S_AUTOSTORE};
			return kMac[enc];
		}
		default: {
			if (sub == 0) {
				const int kSpace[8] = {pG(G_REV_DECAY), pG(G_REV_SIZE), pG(G_SHIMMER), pG(G_REV_RETURN), pG(G_ECHO_TIME), pG(G_ECHO_FEEDBACK), pG(G_ECHO_RETURN), kSurfBase + S_LOWCUT};  // (FINAL) 8 LOW CUT
				return kSpace[enc];
			}
			// (LOT2211) DETAIL is 2/3 now (the echo on the tempo, BASS MONO: one
			// press after ESPACE), ABSORB / FREEZE 3/3 (Accent held + encoders 1-2
			// reach the Absorb anyway).
			if (sub == kPlusDetail) {  // (2026-11-05, son) +ESPACE DETAIL: the reverb's, then the echo's
				const int kDetail[8] = {kSurfBase + S_RVPRE, kSurfBase + S_RVTONE, kSurfBase + S_RVDIFF, kSurfBase + S_VERBCUT, kSurfBase + S_ECSYNC, kSurfBase + S_ECWIDTH, kSurfBase + S_BASSMONO, -1};  // (FINAL) 4 Rv Cut, 7 BASS MONO
				return kDetail[enc];
			}
			if (sub == kPlusPulse) {  // (v6 textures) +4/4 PULSE: FRICHE's pulse in Device (the layer's gate, then the machine's)
				const int kPulse[8] = {kSurfBase + S_FDIV0 + l, kSurfBase + S_FGATE0 + l, kSurfBase + S_FFILT0 + l, kSurfBase + S_FGRIT,
				                       kSurfBase + S_FLOW, kSurfBase + S_FMETAL, kSurfBase + S_FMOTION, kSurfBase + S_FDARK};
				return kPulse[enc];
			}
			const int kAbs[8] = {pG(G_ABSORB_SRC), pG(G_ABSORB_GAIN), pG(G_FREEZE_SIZE), pG(G_FREEZE_RELEASE), -1, -1, -1, -1};
			return kAbs[enc];
		}
	}
}
/// The tabs of Device, SOURCE as long as the engine `kind` (2 + its pages of
/// native controls past the first: Surface::rebuildTabs).
// (2026-11-03) FX: the sends, INSERT, INSERT 2, LAYER INSERT, LAYER INSERT 2;
// PAS: the lengths, the atmospheres, GEN; FILTRE as long as the engine's filter.
// (2026-11-04) PAS 4/4 CLIP: the old row of Clip.
// (2026-11-04) PAS 5/5 CHAIN: the chain of the atmospheres.
// (r2) PAS 4: CHAIN in CLIP. (dekel vue) MACHINE has one page again: its 2/2
// SETUP held only SIMPLE / EXPERT, gone (every BRUME is EXPERT).
// (v1 coherence) FX 6/7 SENDS (A B C D of the layer) before REVERB/ECHO/DUCK, still the last.
// (v6 textures) + 4/4 PULSE (FRICHE's pulse: it had no place in Device), after the three of before.
constexpr core::TabSet kTabShape = {{2, 1, 1, 7, 3, 4, 1, 4}, "SPACE"};
// (v10) `friche` false (a BRUME): no + 4/4 PULSE. (lot2012 brume2) BRUME has its
// pulse too (Note from KEYS = GATE): + 4/4 PULSE on both; `friche` kept for the callers.
inline core::TabSet tabsFor(int kind, bool friche = true) {
	(void) friche;
	core::TabSet t = kTabShape;
	t.pages[core::TAB_SOURCE] = static_cast<uint8_t>(sourcePages(kind));  // (LOT0412 grille) + MATRIX
	t.pages[core::TAB_FILTRE] = static_cast<uint8_t>(filterPages(kind) + 1);  // (lot2012 filtres) + the layer's own filter
	t.pages[core::TAB_AMPLI] = static_cast<uint8_t>(1 + envPages(kind));  // (lot 7) + the engine's envelopes
	return t;
}
/// FX's sub-pages: 1 INSERT, 2 INSERT 2 (the mix's), 3 LAYER INSERT, 4 LAYER INSERT 2.
constexpr int kFxInsert = 1, kFxLayerInsert = 3;
/// (v1 coherence) FX 6/7 SENDS: the layer's sends to Core's four buses (A B C D).
constexpr int kFxSends = 5;
/// (2026-11-05) FX 7/7 (once 6/6) SEND/DUCK: the layer's sends to Core's shared FX, the Duck in detail.
constexpr int kFxSendDuck = 6;
/// The refs of the editor: the Rack ids (the table, the charter's, the
/// macros), then the native controls past the macros of the engine each layer
/// holds (no Rack param: kEditNative + layer * kNativeMax + index), then what
/// the panel needs to name them: the engine of each layer, the notes it holds.
constexpr int kEditNative = kModAmtId + core::kModIns;
constexpr int kEditKind = kEditNative + kLayers * kNativeMax;
constexpr int kEditNotes = kEditKind + kLayers;
constexpr int kEditSurf = kEditNotes + kLayers;  // (2026-11-03) the surface's controls (SurfCtl)
constexpr int kEditShape = kEditSurf + S_COUNT;  // (29/12) + core::shape::refOf(0, layer, setting): engine.filt.shape
constexpr int kEditRefs = kEditShape + core::shape::refsOf(kLayers);
static_assert(kEditRefs <= core::kEditValuesMax, "the refs of the editor fit");
/// The names of the rows of the field (row 1 = the root), as the help says them.
constexpr const char* kRowNames[kRows] = {"root", "fifth", "octave", "tenth", "twelfth", "fourteenth", "two octaves", "ninth"};

/// What encoder `enc` of page `page` of `tabs` turns for layer `l` holding
/// `kind`, as a target of the jacks and a cell of the editor of the panel: the
/// keys of the ModTable ("3_TONE", "3_MACRO2", "3_NPS3100_12", "VOYLEN4"), the
/// display's name, the ref of the editor. False = nothing there. (B_ENGINE is
/// a cell, "3_ENGINE", but no target: a CV does not swap engines.)
/// (2026-11-03) The surface's own controls (SurfCtl): the display's name, the
/// key, the range, the default, the kind and the positions of a switch.
struct SurfDef {
	const char* key;
	const char* name;
	float min, max, def;
	uint8_t kind;
	const char* steps;
};
constexpr const char* kStyleSteps =
    "DEEP|FOREST|SHIMMER|DUB|DARK|DAWN|CHOIR|RISE|INDUS|TEKNO|HARD|DARKPSY|HITECH|GOA|VOID|FACTORY"
    "|PSYCHILL|AMBIENT|DOWNTMPO|GOA|FULL-ON|TRIBE|DARKPSY|HI-TECH|TRIBE|HARDTEK|HARDCORE|FULL-ON|FOREST|PSYCHILL|AMBIENT|DOWNTMPO"  // (v2 styles melo)
    "|TEKNO|HARDTEK|HRDTECHN|HARDCORE"  // (v4 balayage) BRUME's third page
    "|MENTAL|ACIDCORE"  // (lot 0812F gensons)
    "|TECHNO|FREE"  // (lot 1212 styles)
    "|HOUSE"  // (corr2 melodie, M15)
    "|JAZZ|ORCHESTR";  // (lot2012 liane)
inline SurfDef surfDef(int n) {
	if (isLayerShape(n)) {
		const auto& d = core::shape::kDefs[shapeIndex(n)];
		return {d.key, d.name, d.min, d.max, d.def, d.steps ? core::DEV_SWITCH : d.min < 0.f ? core::DEV_BIPOLAR : core::DEV_PERCENT, d.steps};
	}
	if (n == S_INSDOSE)
		return {"INSDOSE", "InsMIX", 0.f, 1.f, 1.f, core::DEV_PERCENT, nullptr};
	if (n >= S_LDOSE0 && n < S_LDOSE0 + kLayers)
		return {"INSDOSE", "LInsMIX", 0.f, 1.f, 1.f, core::DEV_PERCENT, nullptr};
	if (n >= S_SENDA0 && n < S_SENDA0 + kLayers)  // (2026-11-05)
		return {"SENDA", core::kSendReverbLabel, 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};  // (dekel vue) once Send A
	if (n >= S_SENDB0 && n < S_SENDB0 + kLayers)
		return {"SENDB", core::kSendEchoLabel, 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};  // (dekel vue) once Send B
	if (n >= S_SENDC0 && n < S_SENDC0 + kLayers)  // (v1 coherence) as RACINE's
		return {"SENDC", core::words::kGrains, 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
	if (n >= S_SENDD0 && n < S_SENDD0 + kLayers)
		return {"SENDD", core::words::kShimmer, 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
	if (n >= S_MSYNC0 && n < S_MSYNC0 + kMods)  // (FINAL)
		return {"MODSYNC", "Sync", 0.f, kModSyncSteps - 1.f, 0.f, core::DEV_SWITCH, kModSyncNames};
	// (v2 FRICHE) the pulse
	if (n >= S_FDIV0 && n < S_FDIV0 + kLayers)
		return {"FDIV", "Div", -1.f, indus::DV_COUNT - 1.f, -1.f, core::DEV_SWITCH, friche::kLayerDivSteps};
	if (n >= S_FGATE0 && n < S_FGATE0 + kLayers)
		return {"FGATE", "Gate", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
	if (n >= S_FFILT0 && n < S_FFILT0 + kLayers)
		return {"FFILT", "Filt", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
	if (n >= S_FMODEL0 && n < S_FMODEL0 + kLayers)  // (lot2012 filtres)
		return {"FMODEL", "Model", 0.f, core::kOwnFilters - 1.f, 0.f, core::DEV_SWITCH, core::kOwnFilterSteps};
	if (n >= S_FRESO0 && n < S_FRESO0 + kLayers)
		return {"FRESO", "Reso", 0.f, 1.f, core::kOwnFilterReso, core::DEV_PERCENT, nullptr};
	if (n >= S_FXFM0 && n < S_FXFM0 + kLayers)  // (lot2012 restes3)
		return {"FXFM", "XFM", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
	if (n >= S_FENV0 && n < S_FENV0 + kLayers)  // (corrfiltres)
		return {"FENV", "Env", -1.f, 1.f, 0.f, core::DEV_BIPOLAR, nullptr};
	switch (n) {
		case S_FROLL: return {"FROLL", "Roll", 0.f, indus::DV_COUNT - 1.f, static_cast<float>(indus::DV_16), core::DEV_SWITCH, indus::kDivSteps};
		case S_FGRIT: return {"FGRIT", "Grit", 0.f, 1.f, 0.3f, core::DEV_PERCENT, nullptr};
		case S_FLOW: return {"FDEPTH", "Depth", 0.f, 1.f, 0.3f, core::DEV_PERCENT, nullptr};
		case S_FMETAL: return {"FMETAL", "Metal", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
		case S_FMOTION: return {"FMOTION", "Motion", 0.f, 1.f, 0.4f, core::DEV_PERCENT, nullptr};
		case S_FDARK: return {"FDARK", "Dark", 0.f, 1.f, 0.2f, core::DEV_PERCENT, nullptr};
		default: break;
	}
	switch (n) {
		case S_DKSRC: return {"DUCKSRC", "DuckSrc", 0.f, 0.f, 0.f, core::DEV_SWITCH, "KICK"};
		case S_DKATK: return {"DUCKATK", "Attack", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
		case S_DKHOLD: return {"DUCKHOLD", "Hold", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
		case S_DKCURVE: return {"DUCKCURVE", "Curve", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
		case S_AUTOSTORE: return {"AUTOSTORE", "AutoStor", 0.f, 1.f, 1.f, core::DEV_SWITCH, "off|on"};
		case S_GENSTYLE: return {"GENSTYLE", "Style", 0.f, gen::ST_COUNT - 1.f, 0.f, core::DEV_SWITCH, kStyleSteps};
		case S_GENDENS: return {"GENDENSITY", "Density", 0.f, 1.f, 0.5f, core::DEV_PERCENT, nullptr};
		case S_GENMUT: return {"GENMUTATE", "Mutate", 0.f, 1.f, 0.35f, core::DEV_PERCENT, nullptr};
		// (2026-11-04) PAS 4/4 CLIP.
		case S_PAGE: return {"CLIP_PAGE", "PAGE", 0.f, kVoyageSteps - 1.f, 0.f, core::DEV_NUMBER, nullptr};
		case S_LEN: return {"CLIP_LEN", "LEN", 0.f, 1.f, 0.5f, core::DEV_PERCENT, nullptr};
		case S_VOYAGE: return {"CLIP_VOYAGE", "VOYAGE", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on"};
		case S_FREEZE: return {"CLIP_FREEZE", "FREEZE", 0.f, 1.f, 0.f, core::DEV_SWITCH, "off|on"};
		case S_OCT: return {"CLIP_OCT", "OCT", -3.f, 3.f, 0.f, core::DEV_NUMBER, nullptr};
		// (2026-11-04) PAS 5/5 CHAIN: Next (0 = none, 1..8 = S1..S8), Bars.
		case S_CHNEXT: return {"CHAIN_NEXT", "Next", 0.f, static_cast<float>(kScenes), 0.f, core::DEV_SWITCH, core::kChainNextSteps32};  // (patterns32)
		case S_CHBARS: return {"CHAIN_BARS", "Bars", 1.f, static_cast<float>(core::kChainBarsMax), 1.f, core::DEV_NUMBER, nullptr};
		// (2026-11-05, son) +ESPACE 3/3 DETAIL, the names of every machine.
		case S_RVPRE: return {"RV_PRE", "Rv Pre", 0.f, 1.f, kRvPreRest, core::DEV_DIAL, nullptr};
		case S_RVTONE: return {"RV_TONE", "Rv Tone", 0.f, 1.f, kRvToneRest, core::DEV_DIAL, nullptr};
		case S_RVDIFF: return {"RV_DIFF", "Rv Diff", 0.f, 1.f, kRvDiffRest, core::DEV_DIAL, nullptr};
		case S_ECSYNC: return {"EC_SYNC", "Ec Sync", 0.f, kEcSyncSteps - 1.f, 0.f, core::DEV_SWITCH, kEcSyncNames};
		case S_ECWIDTH: return {"EC_WIDTH", "EcWidth", 0.f, 1.f, 0.f, core::DEV_PERCENT, nullptr};
		// (FINAL) The floor, RACK NRG (the defaults: what a new BRUME has).
		case S_LOWCUT: return {"LOWCUT", "Low Cut", 0.f, 1.f, kLowCutFresh, core::DEV_DIAL, nullptr};
		case S_BASSMONO: return {"BASSMONO", "BassMono", 0.f, 1.f, 0.486f, core::DEV_DIAL, nullptr};
		case S_VERBCUT: return {"RV_CUT", "Rv Cut", 0.f, 1.f, 0.441f, core::DEV_DIAL, nullptr};
		case S_RACKNRG: return {"RACK_NRG", "RackNrg", 0.f, kRackNrgModes - 1.f, static_cast<float>(kRackNrgSoft), core::DEV_SWITCH, kRackNrgNames};
		// (ultime) GEN's Target and its engines.
		case S_GENTARGET: return {"GENTARGET", "Target", 0.f, 2.f, 2.f, core::DEV_SWITCH, "NOTES|SOUND|ALL"};
		case S_GENPOOL: return {"GENPOOL", "Engines", 0.f, 1.f, 1.f, core::DEV_SWITCH, "CLASSIC|ALL"};
		// (r2) the level of a GEN, the length of its voyage's steps
		case S_GENLVL: return {"GENLEVEL", "Gen Lvl", 0.f, 7.f, 4.f, core::DEV_SWITCH, "OFF|-31|-29|-27|-25|-23|-21|-19"};  // (v10) the output's LUFS (was the trim's, 4 dB over: "-21" came out at -24.7)
		case S_GENBARS: return {"GENBARS", "GenBars", 0.f, 4.f, 2.f, core::DEV_SWITCH, "x1/4|x1/2|STYLE|x2|x4"};
		case S_CHORDS: return {"CHORDS", "Chords", 0.f, 3.f, 0.f, core::DEV_SWITCH, "OFF|ROOT|TONES|PEDAL"};  // (lot 0812C, C7)
		default: return {"GENVOYAGE", "GenVoy", 0.f, 1.f, 1.f, core::DEV_SWITCH, "off|on"};
	}
}
inline bool isSurfId(int id) { return id >= kSurfBase && (id < kSurfBase + S_COUNT || isLayerShape(id - kSurfBase)); }

inline bool describeControl(const core::TabSet& tabs, int page, int enc, int l, int kind, core::ModTarget& m) {
	int id = slotAt(tabs, page, enc, l, kind);
	if (id < 0)
		return false;
	char pre[4], key[24];
	std::snprintf(pre, sizeof(pre), "%d", l + 1);
	if (isSurfId(id)) {
		int n = id - kSurfBase;
		SurfDef d = surfDef(n);
		bool layer = surfLayer(n) >= 0;  // (2026-11-05) the sends too
		if (layer)
			std::snprintf(key, sizeof(key), "%s_%s", pre, d.key);
		else
			std::snprintf(key, sizeof(key), "%s", d.key);
		m.set(key, layer ? pre : "", d.name, kEditSurf + n, d.min, d.max, d.kind == core::DEV_SWITCH);
		return true;
	}
	if (id >= kNativeBase) {
		int i = (id - kNativeBase) % 100;
		const NativeDef& d = nativeTable(kind).defs[i];
		std::snprintf(key, sizeof(key), "%s_N%s_%d", pre, kKindKeys[kind], i);
		m.set(key, pre, d.name, kEditNative + l * kNativeMax + i, d.min, d.max, d.kind == core::DEV_SWITCH || d.kind == core::DEV_NUMBER);
		return true;
	}
	if (id >= kMacroBase && id < kRackParams) {
		int n = (id - kMacroBase) % kMacros;
		std::snprintf(key, sizeof(key), "%s_MACRO%d", pre, n + 1);
		m.set(key, pre, nativeTable(kind).defs[shownAt(kind, n)].name, id, 0.f, 1.f, false);  // 0..1 of the control's travel
		return true;
	}
	if (id >= kExtraBase) {
		const ParamDef& d = extraDef(id - kExtraBase);
		m.set(kXKeys[id - kExtraBase], "", d.shortName, id, d.min, d.max, d.stepped);
		return true;
	}
	const ParamDef& d = param(id);
	if (id < kGlobalBase) {
		const char* tail = id < kBBase ? kAKeys[(id - kABase) % A_COUNT] : id < kModBase ? kBKeys[(id - kBBase) % B_COUNT] : kMKeys[(id - kModBase) % M_COUNT];
		std::snprintf(key, sizeof(key), "%s_%s", pre, tail);
		m.set(key, pre, d.shortName, id, d.min, d.max, d.stepped);
		return true;
	}
	if (id >= kVoyageStep)
		std::snprintf(key, sizeof(key), "VOYSTEP%d", id - kVoyageStep + 1);
	else if (id >= kVoyageDur)
		std::snprintf(key, sizeof(key), "VOYLEN%d", id - kVoyageDur + 1);
	else if (id == kVoyageOn)
		std::snprintf(key, sizeof(key), "VOYAGE");
	else
		std::snprintf(key, sizeof(key), "%s", kGKeys[id - kGlobalBase]);
	m.set(key, "", d.shortName, id, d.min, d.max, d.stepped);
	return true;
}
/// The cells of the editor: every page of the eight tabs for each layer (the
/// elements 1-8), from the same description as the Push's pages (slotAt) and
/// the jacks' keys, the display's names; `kinds` = the engine each layer
/// holds (its macros' and native controls' names and pages), `tabs` (kept by
/// the caller: the table points at it) = the tabs of the layer the panel
/// shows (SOURCE as long as its engine: the panel rebuilds when that changes,
/// facade::EditorConfig::key). The insert and the two pages of the jacks are
/// drawn by Core's pieces; the views: the swell of each layer (AMPLI: swell
/// up to its level, release) and its modulator (MOD).
inline void editorBuild(core::EditorTable& t, core::TabSet& tabs, const int* kinds, int shown, bool friche = true) {
	auto kindOf = [&](int l) { return kinds ? clampi(kinds[l], 0, K_COUNT - 1) : kHomeKind[l]; };
	tabs = tabsFor(kindOf(clampi(shown, 0, kLayers - 1)), friche);
	t.build(tabs, kLayers, [&](int page, int enc, int l, core::EditCell& c) {
		int kind = kindOf(l);
		if (!describeControl(tabs, page, enc, l, kind, c.t))
			return false;
		int ref = c.t.ref;
		if (ref == kEditSurf + S_DKSRC)
			c.kind = core::EK_TEXT;  // (2026-11-05) one source here (the kick): shown only
		if (ref >= kEditSurf)
			c.def = surfDef(ref - kEditSurf).def;
		else if (ref >= kEditNative)
			c.def = nativeTable(kind).defs[ref - kEditNative - l * kNativeMax].def;
		else if (ref >= kMacroBase) {
			const NativeDef& d = nativeTable(kind).defs[shownAt(kind, (ref - kMacroBase) % kMacros)];
			c.def = nativeNorm(d, d.def);
		}
		else
			c.def = ref >= kExtraBase ? extraDef(ref - kExtraBase).def : param(ref).def;
		if (ref == pB(l, B_ENGINE))  // (v6 textures) the engine the layer holds (FRICHE showed BRUME's Mangrove)
			c.def = static_cast<float>(kind);
		if (ref == pM(l, M_TARGETS) || (c.t.stepped && c.t.max - c.t.min > 16.f && !(ref < kParamCount && brume::Engine::isEngineParam(ref))))
			c.turned = true;  // a mask of seven targets (the menu TARGETS sets them one by one), a long number
		                  // ((v2 FRICHE) the engine stays a list: 25 of them now)
		return true;
	});
	for (int l = 0; l < kLayers; l++) {
		char n[4];
		std::snprintf(n, sizeof(n), "%d", l + 1);
		t.setElement(l, n);
	}
	t.setPage(tabs.page(core::TAB_FX, 1), core::EP_INSERT, "FX:INSERT");
	t.setPage(tabs.page(core::TAB_FX, 2), core::EP_INSERT2, "FX:INSERT 2");
	t.setPage(tabs.page(core::TAB_FX, kFxLayerInsert), core::EP_INSERT, "FX:LAYER INSERT");  // (2026-11-03) the layer's
	t.setPage(tabs.page(core::TAB_FX, kFxLayerInsert + 1), core::EP_INSERT2, "FX:LAYER INS 2");
	t.setPage(tabs.page(core::TAB_FX, kFxSends), core::EP_CELLS, "FX:SENDS A-D");  // (v1 coherence)
	t.setPage(tabs.page(core::TAB_FX, kFxSendDuck), core::EP_CELLS, "FX:REVERB/ECHO/DUCK");  // (dekel vue) its name
	for (int sub = 1; sub < tabs.pages[core::TAB_AMPLI]; sub++)  // (lot 7)
		t.setPage(tabs.page(core::TAB_AMPLI, sub), core::EP_CELLS, "AMP:MOD ENV");
	t.setPage(tabs.page(core::TAB_MOD, 1), core::EP_CVIN, "MOD:CV IN");
	t.setPage(tabs.page(core::TAB_MOD, 2), core::EP_CVOUT, "MOD:CV OUT");
	if (hasMatrix(kindOf(clampi(shown, 0, kLayers - 1))))  // (LOT0412 grille) the pads of the Push: no cell
		t.setPage(tabs.page(core::TAB_SOURCE, tabs.pages[core::TAB_SOURCE] - 1), core::EP_EMPTY, "SOURCE:MATRIX (pads)");
	for (int l = 0; l < kLayers; l++) {
		t.addView(core::EV_ADSR, tabs.page(core::TAB_AMPLI), l, "SWELL", pA(l, A_ATTACK), -1, pA(l, A_LEVEL), pA(l, A_RELEASE));
		char title[16];
		std::snprintf(title, sizeof(title), "MOD %d", l + 1);
		t.addView(core::EV_LFO, tabs.page(core::TAB_MOD), l, title, pM(l, M_RATE), pM(l, M_SHAPE), pM(l, M_DEPTH));
	}
	for (int l = 0; l < kLayers; l++) {  // (29/12)
		char n[4];
		std::snprintf(n, sizeof(n), "%d", l + 1);
		core::shape::addCells(t, tabs.page(core::TAB_FILTRE), l, n, kEditShape, kLayerShape, kLayerShapes);
	}
	t.linkMods(modTable());
}

/// The buttons of the panel's editor (core::EditorLink::act): what the Push
/// does by a button or a pad on BRUME and no encoder turns. `arg` = the layer
/// the panel shows (its own: the Push's selection does not move). Their state
/// is published (EditorLink::action; a bit a layer for SOLO).
enum PanelAction {
	PA_NEW,         // New: a new chord for the layer
	PA_CLEAR,       // Delete + its button: its notes go (even under the pedal)
	PA_SOLO,        // Track, row 2: the layer alone
	PA_NOTE,        // a pad of the field: row `arg >> 4` of layer `arg & 15` sounds and stays / fades
	PA_ABSORB,      // Accent (a tap): Absorb on / off
	PA_FREEZE,      // Repeat: the drone held as a cloud / let go
	PA_TAPE,        // Record: the tape loop takes one whole loop
	PA_VOYAGE,      // Shift + Clip (Clip: VOYAGE): the voyage on / off
	PA_PEDAL,       // pedal 1: every note held
	PA_TARGET,      // Clip, row 5: target `arg >> 4` of modulator `arg & 15` (7 = ALL layers)
	PA_ATMOS,       // Browse: factory atmosphere `arg`
	PA_SOUND,       // Browse: sound `arg >> 4` of the engine of layer `arg & 15`
	PA_USER_SAVE,   // User: save (the module does it: Surface::userSaveAsked)
	// (2026-11-03)
	PA_MUTATE,      // New: MUTATE; `arg` 0 = every kind, 1 + a kind (gen::Kind) = that one
	PA_GEN,         // Shift + New: GEN; `arg` = a style (gen::Style), else PAS 3/3's
	PA_ANCHOR,      // Delete + New: back to MUTATE's anchor
	PA_VOYLOCKS,    // the locks of voyage step `arg` cleared (Delete + the step); shown: a bit a step that has some
	PA_EMPTY,       // (2026-11-04) the SOUND menu's EMPTY: layer `arg` silent (Surface::layerEmpty)
	PA_TAILS,       // (FINAL) Delete + Repeat: TAILS, the space emptied
	PA_MUTE,        // (souris) Track, row 1: layer `arg` muted / back
	// (app) the list LAYER of its page, on layer `arg`
	PA_NEXT,      // copied onto the next one
	PA_GATENONE,  // its gate emptied: Delete + a pad of GATE
	PA_GATEALL,   // its gate on every layer that plays: Duplicate + a pad of GATE
	PA_COUNT
};

struct Surface {
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet)
	brume::Engine engine;

	// --- FREEZE: what the loop holds (core/MachineFreeze.hpp; lot0212) -----------------
	/// (lot0212) The modulators the four bars must hold too: each one heard (its
	/// Depth, a target, a layer in its reach with MOVE and a level; or a route of
	/// MOD on it: the modulator of the layer aimed at, the selected one's for the
	/// machine's). On the tempo (Sync, 1 .. 32 bars): its bars; free or DRIFT
	/// (a line that never repeats): in Hz.
	void freezeMods(core::FreezeMods& m) const {
		const float* k = engine.knob;
		bool routed[kMods] = {};
		const core::ModTable& t = modTable();
		for (int r = 0; r < core::kModRoutes; r++) {
			if (!mod.routeActive(r) || !t.valid(mod.a.route[r].target))
				continue;
			const int source = mod.a.route[r].source;
			if (core::slowSource(source)) {
				routed[source - core::MSRC_SLOW1] = true;
				continue;
			}
			if (source != core::MSRC_LFO) continue;
			const char* pre = t.t[mod.a.route[r].target].prefix;
			int l = pre[0] >= '1' && pre[0] <= '0' + kLayers && !pre[1] ? pre[0] - '1' : selected;
			routed[l < kMods && l >= 0 ? l : 0] = true;
		}
		for (int i = 0; i < kMods; i++) {
			bool heard = routed[i];
			int targets = static_cast<int>(std::lround(k[pM(i, M_TARGETS)]));
			int at = static_cast<int>(std::lround(k[pM(i, M_LAYER)]));
			if (!heard && k[pM(i, M_DEPTH)] > 0.f && targets != 0)
				for (int l = 0; l < kLayers && !heard; l++)
					heard = (at == 8 || at == l) && k[pA(l, A_MOVE)] > 0.f && k[pA(l, A_LEVEL)] > 0.f;
			if (!heard)
				continue;
			int s = engine.fin.modSync[i];
			int shape = static_cast<int>(std::lround(k[pM(i, M_SHAPE)]));
			if (s > 0 && s < kModSyncSteps && shape != S_DRIFT)
				m.ticks(static_cast<int64_t>(kModSyncBars[s]) * core::kTicksPerWhole);
			else
				m.hz();
		}
	}

	int mode = MODE_FIELD;
	int selected = 0;
	int consoleCtl = A_LEVEL;  // Shift + encoders (Note): the control last touched
	bool shift = false, deleteHeld = false, duplicateHeld = false;
	bool accentHeld = false, accentTurned = false;  // Accent held: Absorb's source on the encoders
	int touched = -1;  // the encoder under a finger
	bool padHeld[push::kPadCount] = {};
	float padFor[push::kPadCount] = {};    // how long it has been held
	float padPress[push::kPadCount] = {};  // the most it was pressed
	bool padWasOn[push::kPadCount] = {};   // its note sounded when it went down
	int lastColumn = 0;
	float sceneHeld[kScenes] = {};
	bool sceneFull[kScenes] = {};  // (2026-12-01) held on another filled scene: nothing stored, nothing at its release
	bool sceneDown[kScenes] = {}, sceneStored[kScenes] = {}, sceneTaken[kScenes] = {};
	int queued = -1;
	bool running = false;
	// (2026-11-04) THE CHAIN (core/SceneChain.hpp): an atmosphere held + another
	// tapped = the first chains to the second; at the end of its bars (a pass
	// = a bar here) BRUME goes there by itself, as a tap on the bar does. In
	// the patch ("sceneChain"), the Undo; not in the atmospheres nor the bank.
	core::SceneChain<kScenes> chain;
	// A hold that stored (half a second) before a second button made it a
	// chain: what that atmosphere was, put back (the held button never stores).
	Atmos storeWas;
	int storeWasScene = -1, storeWasCurrent = -1;
	bool storeWasKept = false;  // (corr3) it had a copy stored by hand
	bool stripTouched = false;
	float stripRest;
	int previous = -1;  // the scene before the morph (its button fades)
	core::Guide guide;
	// Clip (TIME): the voyage step and the modulator the pads chose, and which
	// one the encoders turn (0 = the voyage, 1 = the modulator).
	int voySel = 0, modSel = 0, clipFocus = 0;
	// Device: the eight tabs, SOURCE as long as the selected layer's engine.
	int devPage = 0;
	core::TabNav nav;
	// (dekel vue) SIMPLE / EXPERT (r2) is gone: the Push's tabs and Core read `tabs` (EXPERT).
	core::TabSet tabs = kTabShape;  // FX: the sends, INSERT, INSERT 2, LAYER INSERT, LAYER INSERT 2; MOD: the modulator, CV IN, CV OUT; PAS 3/3 GEN
	int tabsLayer = -1, tabsKind = -1;
	// Absorb: what the module found (the instruments of the slots, a signal).
	char slotName[kAbsorbSlots][9] = {};
	bool absorbOk = true;
	// Notes from outside (V/OCT + GATE, a driver next door): the keys they
	// hold, the layer that plays them.
	core::NoteKeys keys;
	int noteLayer = -1;
	/// (2026-11-03) GEN and MUTATE (Gen.hpp): the settings of PAS 3/3 GEN.
	struct GenSettings {
		int style = gen::ST_DEEP;
		float density = 0.5f;  // GEN: fewer or more layers and notes
		float mutate = 0.35f;  // MUTATE: how far from the anchor
		bool voyage = true;    // GEN writes the voyage of its atmosphere too
		// (ultime) What GEN and MUTATE touch (gen::Target: ALL = as before) and
		// the engines GEN draws from (false = the nine of before; the module
		// gives a new BRUME all of them).
		int target = gen::TG_ALL;
		bool pool = false;
		// (r2) the level a GEN of sound lands on (0 = OFF, 1..7) and the length
		// of its voyage's steps (2 = the style's). (lot 0812I, niveaux) levelLufs()
		// is the trim's target, heard before the master's -4 dB: at the output
		// 1..7 = -31..-19 LUFS, 4 = -25, as Gen Lvl shows (kGenLvlShown). Measured
		// (a_son, 132 GEN, 22 styles): -24.5 median, -25.0 .. -22.9 P10-P90.
		int level = 4, bars = 2;
		int levelLufs() const { return -29 + 2 * level; }
	};
	GenSettings genSet;
	bool newHeld = false, genArmed = false;  // Shift + New held: GEN on release, or a pad first
	/// MUTATE's anchor: the material before the first MUTATE (valid while
	/// `mutated` and nothing called another atmosphere: anchorSerial).
	gen::Material anchor, genBase, genOut;
	bool mutated = false;
	uint32_t anchorSerial = 0;
	uint32_t mutateSeed = 0x2545F491u, genSeed = 0x6A09E667u;
	bool inMutate = false;  // an entry of Undo of MUTATE's own: the anchor stays
	/// Clip: the step of the voyage held (row 8), -1 = none: the encoders lock.
	int voyHeld = -1;
	/// What Undo keeps (sixteen levels, core::UndoStack): the whole machine.
	struct State {
		// (2026-11-03) The layers' inserts, the voyage's locks, AUTO STORE,
		// GEN's settings, MUTATE's anchor.
		core::InsertState layerIns[kLayers];
		VoyLock voyLock[kVoyageSteps][kVoyLocks];
		bool autoStore;
		brume::Engine::SpaceDetail detail;  // (2026-11-05, son) +ESPACE 3/3
		GenSettings gen;
		gen::Material anchor;
		bool mutated;
		float knob[kParamCount];
		float native[kLayers][K_COUNT][kNativeMax];
		uint8_t notes[kLayers];
		uint8_t key[kLayers][kRows];  // (2026-12-01) the KEYS view's
		Atmos scene[kScenes];
		int current;
		int degree;  // CHORDS: the degree the field plays on
		float ext[X_COUNT];
		bool solo[kLayers];
		bool absorb;
		core::ModAssign mod;  // the targets of the jacks (Undo takes a change back)
		core::InsertState ins;  // the insert (the atmospheres keep theirs in scene[])
		core::LiveAssign live;  // the LIVE page (core/Live.hpp): the same as the jacks
		core::SceneChain<kScenes> chain;  // (2026-11-04) the chain of the atmospheres (the table)
		Atmos hand[kScenes];              // (2026-11-05) the atmospheres as stored by hand
		uint32_t handKept;  // (patterns32)
		brume::Engine::CoreFx coreFx;     // (2026-11-05) SEND/DUCK
		brume::Engine::Fin fin;           // (FINAL) the floor, RACK NRG, the modulators on the tempo
		friche::Pulse pulse;              // (v2 FRICHE)
		brume::LayerFilt filt;            // (lot2012 filtres)
		int chordMode;                    // (jeu, 25/12) Chords of PAS:CLIP: an Undo there took another gesture
		brume::Engine::Morph morph;       // (corrlis) the morph on its way: an Undo during it lets it go on
	};
	core::UndoStack<State> undo;
	State scratch;
	uint32_t rng = 0x8F3C1A57u;
	// The bank (User): the atmosphere as it plays.
	Atmos userSnap, userIn;
	// The assignable jacks (core/ModIn.hpp): what is assigned (mod.a, in the
	// Undo, not in the atmospheres nor the bank), the volts at the jacks, the
	// learn gesture. Around each sample of the engine (process()) the controls
	// they aim at are moved by their CV and put back after: the knobs do not
	// move, and with nothing cabled the engine is what it was.
	core::ModIn mod;
	core::CvFrame cvFrame;
	float cvOut[core::kCvOuts] = {};
	float* modPtr[core::kModIns] = {};
	float modWas[core::kModIns] = {}, modPut[core::kModIns] = {};
	// (2026-11-05) The routes of MOD (the gesture), as the jacks.
	float* routePtr[core::kModRoutes] = {};
	float routeWas[core::kModRoutes] = {}, routePut[core::kModRoutes] = {};
	// What the panel draws (UI thread): published at each redraw.
	struct Shown {
		float level[kLayers] = {}, mod[kLayers] = {};
		int kind[kLayers] = {};
		uint8_t notes[kLayers] = {};
		bool muted[kLayers] = {};
		int current = -1, queued = -1, target = -1;
		float morph = 1.f, breath = 0.5f;
		bool absorb = false, freeze = false, voyage = false;
		char atmos[9] = {};
		int voyageStep = -1;
		float voyageLeft = 0.f;
		uint32_t used = 0;  // (patterns32) the 32 atmospheres
	};
	Shown shown[2];
	std::atomic<int> shownFront{0};
	// (2026-10-26) The editor of the panel (core/Editor.hpp): what it asks
	// (takeEditorAsks), what it shows (publishEditor: the module, 30 times a second).
	core::EditorLink editor;
	std::atomic<float> shownModCv[kMods] = {};
	bool userSaveAsked = false;  // the panel's SAVE: the module saves (Instrument's bank)
	// (2026-11-05) The live batch: Mute / Solo held (+ a layer's button), a
	// scene held whose chain the encoders turned, Repeat held (a tap = FREEZE
	// on / off, held = only while held).
	bool muteHeld = false, soloHeld = false;
	bool sceneTurned[kScenes] = {};
	bool repeatDown = false, repeatTurnedOn = false;
	float repeatFor = 0.f;

	// --- (v2 FRICHE) the flavour ---------------------------------------------------------------
	/// FRICHE: the same surface, its engines, pulse, GEN styles, LIVE page,
	/// GATE view and words (set by the module before anything is read).
	bool friche = false;
	const char* machineName() const { return friche ? "FRICHE" : "BRUME"; }
	/// The eight styles of this machine (BRUME: DEEP .. RISE, FRICHE: INDUS .. FACTORY).
	int styleBase() const { return friche ? gen::ST_FRICHE0 : 0; }
	/// (v2 styles melo) Its sixteen: a style of its own stays; one of the other
	/// machine becomes its own at the same place of the same page (the eight of
	/// before did so).
	int styleIn(int s) const {
		s = clampi(s, 0, gen::ST_COUNT - 1);
		if (friche && s >= gen::ST_BRUME3)  // (v4 balayage) BRUME's hard ones: FRICHE's own hard ones
			return gen::fricheTwin(s);
		return gen::isFricheStyle(s) == friche ? s : gen::styleOf(friche, gen::styleIndex(s));
	}
	/// (v4 balayage) How many styles this machine shows (BRUME 20: three pages, FRICHE 16).
	int machineStyles() const { return gen::machineStyles(friche); }
	/// (v2 styles melo) The encoder Style turned from `cur` to `v`: the next (or
	/// the one before) of the machine's sixteen, in the order of its pads.
	int styleTurned(int cur, int v) const {
		v = clampi(v, 0, gen::ST_COUNT - 1);
		if (gen::isFricheStyle(v) == friche || v == cur)  // one of its own (the editor picks it, or the next one is)
			return styleIn(v);
		int i = gen::styleIndex(styleIn(cur)) + (v > cur ? 1 : -1);
		return gen::styleOf(friche, clampi(i, 0, machineStyles() - 1));
	}
	core::StylePager stylePager;  // (v2 styles melo) Shift + New + arrows: the page of styles of row 1
	/// A blank FRICHE atmosphere: its home engines, the pulse on (no gate yet).
	// A held Rumble on the first layer of a new FRICHE was 1.7 dB below 1.7.
	// LEVEL is squared. Keep the factory seeds and the other seven levels as they were.
	static constexpr float kFricheFirstLevel = 0.700f;
	static void fricheDefaults(Atmos& a, bool factorySeed = false) {
		for (int l = 0; l < kLayers; l++) {
			a.param[pB(l, B_ENGINE)] = static_cast<float>(friche::kHomeKind[l]);
			nativeDefaults(friche::kHomeKind[l], a.native[l]);
		}
		if (!factorySeed) a.param[pA(0, A_LEVEL)] = kFricheFirstLevel;
		friche::pulseDefaults(a.pulse);
	}
	/// FRICHE's eight factory atmospheres: one GEN of each style, seeds fixed
	/// (built once, on the module's thread: setFriche()).
	static const Atmos* fricheFactory() {
		static Atmos t[factory::kCount];
		static qt::Built built{false};
		if (built)
			return t;
		static const uint32_t seeds[factory::kCount] = {11u, 23u, 7u, 42u, 5u, 17u, 3u, 29u};
		static const char* const names[factory::kCount] = {"Factory", "Hangar", "Foundry", "Night", "Circuit", "Rust", "Void", "Workshop"};
		// Each brought near BRUME's factory atmospheres (some -7 dB V RMS, measured
		// by tools/render_friche.cpp): dB on every LEVEL of the layers that play.
		static const float trimDb[factory::kCount] = {-3.f, 0.f, -1.f, 0.f, 5.5f, 0.f, 5.f, 6.f};
		static gen::Material base, out;  // a few kB each: static (built once, not on the stack)
		atmosDefaults(base.a);
		fricheDefaults(base.a, true);
		for (int i = 0; i < factory::kCount; i++) {
			gen::generate(out, base, -1, seeds[i], gen::ST_FRICHE0 + i, 0.55f, gen::TG_ALL, true);
			t[i] = out.a;
			t[i].filt = brume::LayerFilt();  // (lot2012 filtres) the factory's sound as before: the Tone (GEN draws filters now)
			std::snprintf(t[i].name, sizeof(t[i].name), "%s", names[i]);
			float k = std::pow(10.f, trimDb[i] / 40.f);  // the gain is LEVEL squared
			for (int l = 0; l < kLayers; l++)
				if (t[i].notes[l])
					t[i].param[pA(l, A_LEVEL)] = std::fmin(1.f, t[i].param[pA(l, A_LEVEL)] * k);
			t[i].used = true;
		}
		built = true;
		return t;
	}
	const Atmos* factoryTable() const { return friche ? fricheFactory() : factory::table(); }
	/// (v9 gen browse, 2026-11-23) GEN's style for factory atmosphere `i`, set
	/// when Browse loads it (the next Shift + New and MUTATE write in it): a
	/// FRICHE's were made by GEN in its first eight styles, one each (exact); a
	/// BRUME's by their names (the nearest of its first page).
	int atmosGenStyle(int i) const {
		i = i < 0 ? 0 : (i >= factory::kCount ? factory::kCount - 1 : i);
		if (friche)
			return gen::ST_FRICHE0 + i;
		static constexpr int kBrume[factory::kCount] = {
			gen::ST_DAWN,     // Aube
			gen::ST_FOREST,   // Sousbois
			gen::ST_DEEP,     // Mycelium
			gen::ST_DUB,      // Lagon
			gen::ST_SHIMMER,  // Nebula: the endless space
			gen::ST_CHOIR,    // Cathedra
			gen::ST_RISE,     // Breakdwn
			gen::ST_DARK,     // Ombre
		};
		return kBrume[i];
	}
	/// The module makes a FRICHE of this surface (its constructor, before a patch is read).
	void setFriche() {
		friche = true;
		fricheFactory();
		genSet.style = gen::ST_FRICHE0;
		startEmpty();
		rebuildTabs();  // (lot2012 brume2) its pages now (its layer 1's engine), not the BRUME it was made as
	}

	Surface() {
		mod.slowLayers = true;
		stripRest = push::stripValue(8192);
		// The module opens on Aube's sound, its notes off: tap scene 1 for the drone.
		const Atmos& aube = factory::table()[0];
		Atmos quiet = aube;
		for (uint8_t& n : quiet.notes)
			n = 0;
		engine.morphTo(quiet, 0.f, -1, false);
		for (int i = 0; i < kParamCount; i++)
			if (!param(i).atmos)
				engine.knob[i] = param(i).def;
		engine.current = -1;
		rebuildTabs();
		modTable();  // built here, not on the audio thread
		editor.showChains(true);  // (2026-11-04) the panel's "Chain to..."
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, APP_LINES, kAppWords, AW_COUNT, kAppHeads, 2);
#endif
	}

	// --- an empty BRUME (2026-11-04, "mets rien par défaut dans BRUME comme dans FORÊT") ---
	/// A new BRUME starts empty: no atmosphere in the eight scenes, every
	/// control an atmosphere holds at its default (the blank atmosphere: each
	/// layer on its home engine, its native controls at their defaults, no
	/// insert), no note held, nothing morphing, the voyage stopped. The module
	/// calls it after Surface() (its constructor, onReset). Surface() itself
	/// still makes the start of before (Aube's sound, its notes off, the
	/// factory atmospheres in the scenes): an old patch is read over that. No
	/// Undo (a start, not a gesture).
	void startEmpty() {
		Atmos blank;
		atmosDefaults(blank);
		if (friche)
			fricheDefaults(blank);  // (v2 FRICHE) its engines, its pulse on
		engine.morphTo(blank, 0.f, -1, true);
		for (int l = 0; l < kLayers; l++)
			engine.clearLayer(l);
		for (int i = 0; i < kParamCount; i++)
			if (!param(i).atmos)
				engine.knob[i] = param(i).def;
		for (Atmos& a : engine.scene)
			a = Atmos();
		engine.current = -1;
		engine.handKept = 0;  // (2026-11-05) nothing stored by hand yet
		engine.voyageStep = -1;
		engine.voyageWas = false;
		engine.voyageLeft = engine.voyageLength = 0.f;
		previous = queued = -1;
	}
	/// Nothing to play yet: no atmosphere stored nor called, no note held.
	/// The display then says how to fill it.
	bool machineEmpty() const {
		if (engine.current >= 0 || engine.morph.active)
			return false;
		for (const Atmos& a : engine.scene)
			if (a.used)
				return false;
		for (int l = 0; l < kLayers; l++)
			if (engine.notesOf(l))
				return false;
		return true;
	}
	/// EMPTY, the first of a layer's sounds (Browse's sounds page, the panel's
	/// SOUND menu): the layer silent. Its notes go (even under the pedal), its
	/// controls (A and B pages) at their defaults, the engine kept (the sounds
	/// listed are that engine's), the engine's native controls at their
	/// defaults, no layer insert. One entry of Undo.
	void layerEmpty(int l) {
		l = clampi(l, 0, kLayers - 1);
		keepF("layer %d EMPTY", l + 1);
		engine.clearLayer(l);
		for (int c = 0; c < A_COUNT; c++) {
			k(pA(l, c)) = param(pA(l, c)).def;
			engine.handMoved(pA(l, c));
		}
		for (int c = 0; c < B_COUNT; c++)
			if (c != B_ENGINE) {
				k(pB(l, c)) = param(pB(l, c)).def;
				engine.handMoved(pB(l, c));
			}
		int kind = engine.layer[l].want;
		nativeDefaults(kind, engine.native[l][kind]);
		engine.handMovedSound(l);  // (corr3) a morph leaves it so
		engine.layerIns[l].s.clear();
		for (brume::LayerFilt* f : {&engine.filt, &engine.morph.filtTo}) {  // (corr3) its filter, its sends to Core and its gate too
			f->model[l] = f->xfm[l] = f->env[l] = 0.f;
			f->shape[l].rest();  // (29/12)
			f->reso[l] = core::kOwnFilterReso;
		}
		for (float* send : {engine.coreFx.sendA, engine.coreFx.sendB, engine.coreFx.sendC, engine.coreFx.sendD})
			send[l] = 0.f;
		for (friche::Pulse* p : {&engine.pulse, &engine.morph.pulseTo}) {
			p->pat[l] = 0;
			p->acc[l] = 0;
			p->div[l] = friche::kDivRoll;
			p->gate[l] = p->filt[l] = p->drift[l] = 0.f;
		}
		guide.say("L%d %.15s: EMPTY (silent)", l + 1, kindName(kind));
	}

#ifdef PUSHRACK_APP
	/// (app) Layer `l` copied onto the next one, all it holds: engine, sound, notes, filter, insert, sends, gate. The mute
	/// of the next one stays. One entry of Undo.
	void layerToNext(int l) {
		const int to = (l + 1) % kLayers, kind = engine.layer[l].want;
		if (!engine.mayTake(to, kind)) {
			guide.say("%.13s: on one layer only", kindName(kind));
			return;
		}
		keepF("layer %d copied to the next", l + 1);
		for (int c = 0; c < A_COUNT; c++) {
			k(pA(to, c)) = kv(pA(l, c));
			engine.handMoved(pA(to, c));
		}
		for (int c = 0; c < B_COUNT; c++)
			if (c != B_ENGINE && c != B_MUTE) {
				k(pB(to, c)) = kv(pB(l, c));
				engine.handMoved(pB(to, c));
			}
		std::memcpy(engine.native[to][kind], engine.native[l][kind], sizeof(engine.native[to][kind]));
		engine.handMovedSound(to);
		if (kind != engine.layer[to].want) {
			k(pB(to, B_ENGINE)) = static_cast<float>(kind);
			engine.handMoved(pB(to, B_ENGINE));
			engine.requestKind(to, kind);
		}
		engine.layerIns[to].s = engine.layerIns[l].s;
		for (brume::LayerFilt* f : {&engine.filt, &engine.morph.filtTo}) {
			f->shape[to] = f->shape[l];  // (29/12)
			f->model[to] = f->model[l];
			f->reso[to] = f->reso[l];
			f->xfm[to] = f->xfm[l];
			f->env[to] = f->env[l];
		}
		for (float* send : {engine.coreFx.sendA, engine.coreFx.sendB, engine.coreFx.sendC, engine.coreFx.sendD})
			send[to] = send[l];
		for (friche::Pulse* p : {&engine.pulse, &engine.morph.pulseTo}) {
			p->pat[to] = p->pat[l];
			p->acc[to] = p->acc[l];
			p->div[to] = p->div[l];
			p->gate[to] = p->gate[l];
			p->filt[to] = p->filt[l];
			p->drift[to] = p->drift[l];
		}
		uint8_t key[kRows];
		for (int r = 0; r < kRows; r++)
			key[r] = engine.voice[l][r].key;
		engine.setNotes(to, engine.notesOf(l), 1.f, 1.f, key);
		guide.say("L%d > L%d (Undo)", l + 1, to + 1);
	}
#endif
	/// (corrjeu, M11) INIT (Delete + Browse): the layer selected keeps its engine, its notes,
	/// its octave, its level and its mute; its other controls and the engine's own at their
	/// defaults, no send, no insert, no route on it. One entry of Undo.
#ifdef PUSHRACK_APP
	void startAgain() {
		pendWhat = PEND_NONE;
		tgAsk = -1;
		keepState("Start again");
		const float master = engine.knob[pG(G_MASTER)];
		const int i = engine.current;
		Atmos blank;
		atmosDefaults(blank);
		if (friche) fricheDefaults(blank);
		engine.morphTo(blank, 0.f, i, true);
		for (int l = 0; l < kLayers; l++) {
			engine.clearLayer(l);
			engine.solo[l] = false;
		}
		engine.coreFx = {};
		engine.knob[pG(G_MASTER)] = master;
		queued = -1;
		wake();
		if (i >= 0) engine.store(i);
	}
#endif
	void soundInit() {
		const int l = clampi(selected, 0, kLayers - 1);
		keepF("layer %d INIT", l + 1);
		for (int c = 0; c < A_COUNT; c++)
			if (c != A_LEVEL) {
				k(pA(l, c)) = c == A_SEND ? 0.f : param(pA(l, c)).def;
				engine.handMoved(pA(l, c));
			}
		for (int c = 0; c < B_COUNT; c++)
			if (c != B_ENGINE && c != B_OCTAVE && c != B_MUTE) {
				k(pB(l, c)) = param(pB(l, c)).def;
				engine.handMoved(pB(l, c));
			}
		const int kind = engine.layer[l].want;
		nativeDefaults(kind, engine.native[l][kind]);
		engine.handMovedSound(l);  // (corr3)
		engine.layerIns[l].s.clear();
		for (brume::LayerFilt* f : {&engine.filt, &engine.morph.filtTo}) {  // (corr3) its filter and its sends to Core too
			f->model[l] = f->xfm[l] = f->env[l] = 0.f;
			f->shape[l].rest();  // (29/12)
			f->reso[l] = core::kOwnFilterReso;
		}
		for (float* send : {engine.coreFx.sendA, engine.coreFx.sendB, engine.coreFx.sendC, engine.coreFx.sendD})
			send[l] = 0.f;
		char pre[4];
		std::snprintf(pre, sizeof(pre), "%d", l + 1);
		if (const int left = mod.initMods(modTable(), pre, true))
			guide.say("INIT L%d  %d MOD still on", l + 1, left);
		else
			guide.say("INIT L%d %.9s: notes kept", l + 1, kindName(kind));
	}

	void setSampleRate(float sr) {
		// (corr2 flux F11, D18) the engine already at this rate (its constructor sets
		// 48000): not made again. ~100 ms each time (DX7 FM, SMR, inserts), twice when
		// Rack adds a BRUME (onAdd, then onSampleRateChange), engine locked.
		if (sr != engine.sr)
			engine.setSampleRate(sr);
		genTrim.setSampleRate(sr);  // (r2)
		liveKl.setSampleRate(sr > 1000.f ? sr : 48000.f);  // (r4)
		liveKr.setSampleRate(sr > 1000.f ? sr : 48000.f);
		liveK = 1.0 / (2.0 * (sr > 1000.f ? sr : 48000.f));
	}
	/// (r4, live) THE LEVEL KEPT BY MUTATE: what BRUME plays, K-weighted over
	/// the last two seconds (the units of GenTrim). A MUTATE, back to the
	/// anchor: GenTrim listens to the variation and brings its LEVELs back to
	/// the loudness heard just before (MUTATE moved it up to 10 dB over a set:
	/// tests/test_r4_rack_level.cpp). Gen Lvl at 0: nothing, as GEN.
	ecorce::KWeighting liveKl, liveKr;
	double liveE = 0.0, liveK = 1.0 / 96000.0;
	bool mutTrim = false;  // the trim at work is a MUTATE's
	void liveListen() {
		constexpr float kBack = 2.2f / Space::kMasterGain;  // as genTrimTick hears it
		double a = liveKl.process(engine.outL * kBack * 0.1), b = liveKr.process(engine.outR * kBack * 0.1);
		liveE += (a * a + b * b - liveE) * liveK;
	}
	void mutateKeepLevel(const gen::Material& m) {
		float before = ecorce::loudnessOf(liveE);
		if (genSet.level <= 0 || before < -60.f)
			return;
		uint8_t mask = 0;
		for (int l = 0; l < kLayers; l++)
			if (m.a.notes[l] && !((genKeep >> l) & 1))
				mask = static_cast<uint8_t>(mask | (1u << l));
		if (!mask)
			return;
		genTrim.target = before;
		genTrim.start(mask);
		genTrimSerial = engine.sceneSerial;
		genTrimScene = engine.current;
		mutTrim = true;
	}

	float uni() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return (rng >> 8) * (1.f / 16777216.f);
	}

	// --- the knobs ----------------------------------------------------------------
	float& k(int id) { return engine.knob[id]; }
	float kv(int id) const { return engine.knob[id]; }
	static bool isNative(int id) { return id >= kNativeBase && id < kNativeBase + kLayers * 100; }
	static bool isSurf(int id) { return isSurfId(id); }
	static bool isMacro(int id) { return id >= kMacroBase && id < kRackParams; }
	static bool isExtra(int id) { return id >= kExtraBase && id < kMacroBase; }
	/// (ultime v2) A setting of an insert (kInsModRef: the mix's, then each layer's).
	static bool isInsMod(int id) { return id >= kInsModRef && id < kInsModRef + (1 + kLayers) * kInsModStride; }
	/// The native control a macro or a native id names: its layer and index (-1 = none).
	int nativeOf(int id, int& layer) const {
		if (isMacro(id)) {
			layer = (id - kMacroBase) / kMacros;
			return shownAt(engine.layer[layer].want, (id - kMacroBase) % kMacros);
		}
		if (isNative(id)) {
			layer = (id - kNativeBase) / 100;
			int i = (id - kNativeBase) % 100;
			return layer >= 0 && layer < kLayers && i < nativeTable(engine.layer[layer].want).count ? i : -1;
		}
		layer = -1;
		return -1;
	}
	/// A macro (Rack param, 0..1) as the module reads and writes it.
	float macroValue(int l, int i) const {
		int n = shownAt(engine.layer[l].want, i);
		if (n < 0)
			return 0.f;
		const NativeDef& d = nativeTable(engine.layer[l].want).defs[n];
		float v = engine.native[l][engine.layer[l].want][n];
		return nativeNorm(d, v);
	}
	void macroSet(int l, int i, float norm) {
		int n = shownAt(engine.layer[l].want, i);
		if (n < 0)
			return;
		const NativeDef& d = nativeTable(engine.layer[l].want).defs[n];
		float v = nativeAt(d, norm);
		if (d.kind == core::DEV_SWITCH || d.kind == core::DEV_NUMBER)
			v = std::round(v);
		engine.native[l][engine.layer[l].want][n] = v;
		engine.handMovedNative(l, n);  // (v10) the morph leaves it to the hand
	}
	/// An encoder turn on any control: a Rack param of the table (2 % of the
	/// travel per step, a tenth with `fine`; a switch one position), one added
	/// with the charter, a macro or a native control of an engine.
	void turn(int id, int delta, bool fine) {
		if (id < 0 || delta == 0)
			return;
		if (isSurf(id)) {
			surfTurn(id - kSurfBase, delta, fine);
			return;
		}
		if (isInsMod(id)) {  // (ultime v2) a setting of an insert (LIVE)
			insModTurn(id, delta, fine);
			return;
		}
		int l = -1;
		int n = nativeOf(id, l);
		if (n >= 0) {
			const NativeDef& d = nativeTable(engine.layer[l].want).defs[n];
			float& v = engine.native[l][engine.layer[l].want][n];
			if (d.kind == core::DEV_SWITCH)
				v = core::families::stepsValue(d.steps, d.min, d.max, v, delta, fine);  // (familles)
			else if (d.kind == core::DEV_NUMBER)
				v = std::round(v) + (delta > 0 ? 1.f : -1.f);
			else
				v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
			v = v < d.min ? d.min : (v > d.max ? d.max : v);
			engine.handMovedNative(l, n);  // (v10) the morph leaves it to the hand
			return;
		}
		if (isExtra(id)) {
			const ParamDef& d = extraDef(id - kExtraBase);
			float& v = engine.ext[id - kExtraBase];
			if (d.stepped)
				v = std::round(v) + (delta > 0 ? 1.f : -1.f);
			else
				v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
			v = v < d.min ? d.min : (v > d.max ? d.max : v);
			if (id == pX(X_NOTEIN))
				guide.say("NOTES IN: L%d %s", engine.extInt(X_NOTEIN) + 1, kindName(engine.layer[engine.extInt(X_NOTEIN)].want));
			return;
		}
		if (id >= kParamCount)
			return;
		const ParamDef& d = param(id);
		float v = kv(id);
		if (d.stepped) {
			// (v10) bounded above like the mouse's path: past the layers' block the same
			// modulo landed on MOD Shape / Targets, Voyage and Step 8
			if (id >= kBBase && id < kModBase && (id - kBBase) % B_COUNT == B_ENGINE) {
				int layer = (id - kBBase) / B_COUNT;
				int kind = static_cast<int>(std::lround(v));
				// (v6 textures) by families, not by number ((familles) kKindTable; Shift = the next one)
				const int to = core::families::turn(kKindTable.list(), clampi(kind, 0, K_COUNT - 1), delta, fine, [&](int k) { return engine.mayTake(layer, k); });
				if (to == kind)
					return;
				kind = to;
				v = static_cast<float>(kind);
				if (relative(kind))  // (v6) alone on a column it has nothing to treat
					guide.say("L%d ENGINE: %.8s needs a SOURCE", layer + 1, kindName(kind));
				else
					guide.say("L%d %s: %.8s (%.10s)", layer + 1, kKindTable.list().name(kind), kindName(kind), kindRole(kind));
			}
			else
				v = std::round(v) + (delta > 0 ? 1.f : -1.f);
		}
		else
			v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		k(id) = v < d.min ? d.min : (v > d.max ? d.max : v);
		engine.handMoved(id);
		if (id == pG(G_ABSORB_SRC))
			sayAbsorb();
	}

	// --- the surface's own controls (2026-11-03): the doses, AUTO STORE, GEN's -----------
	/// Where a dose lives: the mix's insert MIX, or layer l's.
	float* dosePtr(int n) {
		if (n == S_INSDOSE)
			return &engine.ins.s.mix;
		if (n >= S_LDOSE0 && n < S_LDOSE0 + kLayers)
			return &engine.layerIns[n - S_LDOSE0].s.mix;
		return nullptr;
	}
	/// (2026-11-05) Where a control of FX 6/6 SEND/DUCK lives (engine.coreFx).
	float* coreFxPtr(int n) {
		brume::Engine::CoreFx& f = engine.coreFx;
		if (n >= S_SENDA0 && n < S_SENDA0 + kLayers)
			return &f.sendA[n - S_SENDA0];
		if (n >= S_SENDB0 && n < S_SENDB0 + kLayers)
			return &f.sendB[n - S_SENDB0];
		if (n >= S_SENDC0 && n < S_SENDC0 + kLayers)  // (v1 coherence)
			return &f.sendC[n - S_SENDC0];
		if (n >= S_SENDD0 && n < S_SENDD0 + kLayers)
			return &f.sendD[n - S_SENDD0];
		switch (n) {
			case S_DKSRC: return &f.duckSource;
			case S_DKATK: return &f.duckAttack;
			case S_DKHOLD: return &f.duckHold;
			case S_DKCURVE: return &f.duckCurve;
			default: return nullptr;
		}
	}
	/// (ultime) The controls of the surface a MOD jack (or a route) can move,
	/// past the doses: the layers' SEND A / B, LOW CUT, BASS MONO, Rv Cut and
	/// the detail of the space (all 0..1, read at each sample). Others: none.
	float* modSurfPtr(int n) {
		if (n == S_DKATK || n == S_DKHOLD || n == S_DKCURVE)
			return coreFxPtr(n);
		if (isPulseCtl(n))  // (v2 FRICHE) the macros, the gates and filters (0..1)
			return pulsePtr(n);
		if (isFiltCtl(n))  // (lot2012 filtres)
			return filtPtr(n);
		if ((n >= S_SENDA0 && n < S_SENDA0 + kLayers) || (n >= S_SENDB0 && n < S_SENDB0 + kLayers) || (n >= S_SENDC0 && n < S_SENDD0 + kLayers))  // (v6) + C / D
			return coreFxPtr(n);
		switch (n) {
			case S_LOWCUT: return &engine.fin.lowCut;
			case S_BASSMONO: return &engine.fin.bassMono;
			case S_VERBCUT: return &engine.fin.verbCut;
			case S_RVPRE: return &engine.detail.rvPre;
			case S_RVTONE: return &engine.detail.rvTone;
			case S_RVDIFF: return &engine.detail.rvDiff;
			case S_ECWIDTH: return &engine.detail.ecWidth;
			default: return nullptr;
		}
	}
	float surfValue(int n) const {
		if (isLayerShape(n))
			return engine.filt.shape[shapeLayer(n)].v[shapeIndex(n)];
		if (isPulseCtl(n))  // (v2 FRICHE)
			return pulseValue(n);
		if (isFiltCtl(n))  // (lot2012 filtres)
			return *const_cast<Surface*>(this)->filtPtr(n);
		if (n == S_INSDOSE)
			return engine.ins.s.mix;
		if (n >= S_LDOSE0 && n < S_LDOSE0 + kLayers)
			return engine.layerIns[n - S_LDOSE0].s.mix;
		switch (n) {
			case S_AUTOSTORE: return engine.autoStore ? 1.f : 0.f;
			case S_GENSTYLE: return static_cast<float>(genSet.style);
			case S_GENDENS: return genSet.density;
			case S_GENMUT: return genSet.mutate;
			case S_GENVOY: return genSet.voyage ? 1.f : 0.f;
			case S_PAGE: return static_cast<float>(voySel);
			case S_LEN: return kv(kVoyageDur + voySel);
			case S_VOYAGE: return kv(kVoyageOn) > 0.5f ? 1.f : 0.f;
			case S_FREEZE: return engine.freeze.held ? 1.f : 0.f;
			case S_OCT: return kv(pB(selected, B_OCTAVE));
			case S_CHNEXT: return static_cast<float>(chain.next(chainScene()) + 1);
			case S_CHBARS: return static_cast<float>(chain.times(chainScene()));
			case S_RVPRE: return engine.detail.rvPre;
			case S_RVTONE: return engine.detail.rvTone;
			case S_RVDIFF: return engine.detail.rvDiff;
			case S_ECSYNC: return static_cast<float>(engine.detail.ecSync);
			case S_ECWIDTH: return engine.detail.ecWidth;
			case S_DKSRC: return engine.coreFx.duckSource;
			case S_DKATK: return engine.coreFx.duckAttack;
			case S_DKHOLD: return engine.coreFx.duckHold;
			case S_DKCURVE: return engine.coreFx.duckCurve;
			case S_LOWCUT: return engine.fin.lowCut;  // (FINAL)
			case S_BASSMONO: return engine.fin.bassMono;
			case S_VERBCUT: return engine.fin.verbCut;
			case S_RACKNRG: return static_cast<float>(engine.fin.rackNrg);
			case S_GENTARGET: return static_cast<float>(genSet.target);  // (ultime)
			case S_GENPOOL: return genSet.pool ? 1.f : 0.f;
			case S_GENLVL: return static_cast<float>(genSet.level);  // (r2)
			case S_GENBARS: return static_cast<float>(genSet.bars);
			case S_CHORDS: return static_cast<float>(engine.chordMode);  // (lot 0812C, C7)
			default:
				if (n >= S_MSYNC0 && n < S_MSYNC0 + kMods)  // (FINAL)
					return static_cast<float>(engine.fin.modSync[n - S_MSYNC0]);
				if (n >= S_SENDA0 && n < S_SENDA0 + kLayers)
					return engine.coreFx.sendA[n - S_SENDA0];
				if (n >= S_SENDB0 && n < S_SENDB0 + kLayers)
					return engine.coreFx.sendB[n - S_SENDB0];
				if (n >= S_SENDC0 && n < S_SENDC0 + kLayers)  // (v1 coherence)
					return engine.coreFx.sendC[n - S_SENDC0];
				if (n >= S_SENDD0 && n < S_SENDD0 + kLayers)
					return engine.coreFx.sendD[n - S_SENDD0];
				return 0.f;
		}
	}
	/// Set as the panel sets it (clamped, a switch rounded).
	/// (lot2012 filtres) Where a layer's MODEL or RESO lives (engine.filt).
	float* filtPtr(int n) {
		if (n >= S_FENV0)  // (corrfiltres)
			return &engine.filt.env[clampi(n - S_FENV0, 0, kLayers - 1)];
		if (n >= S_FXFM0)  // (lot2012 restes3)
			return &engine.filt.xfm[clampi(n - S_FXFM0, 0, kLayers - 1)];
		return n < S_FRESO0 ? &engine.filt.model[clampi(n - S_FMODEL0, 0, kLayers - 1)] : &engine.filt.reso[clampi(n - S_FRESO0, 0, kLayers - 1)];
	}
	// --- (v2 FRICHE) the pulse's controls (engine.pulse) -------------------------------------
	float pulseValue(int n) const {
		const friche::Pulse& p = engine.pulse;
		if (n >= S_FDIV0 && n < S_FDIV0 + kLayers)
			return static_cast<float>(p.div[n - S_FDIV0]);
		if (n >= S_FGATE0 && n < S_FGATE0 + kLayers)
			return p.gate[n - S_FGATE0];
		if (n >= S_FFILT0 && n < S_FFILT0 + kLayers)
			return p.filt[n - S_FFILT0];
		switch (n) {
			case S_FROLL: return p.roll;
			case S_FGRIT: return p.grit;
			case S_FLOW: return p.low;
			case S_FMETAL: return p.metal;
			case S_FMOTION: return p.motion;
			default: return p.dark;
		}
	}
	/// Where a float of the pulse lives (not ROLL nor the divisions: whole steps).
	float* pulsePtr(int n) {
		friche::Pulse& p = engine.pulse;
		if (n >= S_FGATE0 && n < S_FGATE0 + kLayers)
			return &p.gate[n - S_FGATE0];
		if (n >= S_FFILT0 && n < S_FFILT0 + kLayers)
			return &p.filt[n - S_FFILT0];
		switch (n) {
			case S_FGRIT: return &p.grit;
			case S_FLOW: return &p.low;
			case S_FMETAL: return &p.metal;
			case S_FMOTION: return &p.motion;
			case S_FDARK: return &p.dark;
			default: return nullptr;
		}
	}
	void pulseSet(int n, float v) {
		friche::Pulse& p = engine.pulse;
		if (v != pulseValue(n))
			p.on = true;  // (corr3) a BRUME's pulse, off until used: turned, it is heard (and saved)
		if (n >= S_FDIV0 && n < S_FDIV0 + kLayers) {
			p.div[n - S_FDIV0] = static_cast<int8_t>(v);
			return;
		}
		if (n == S_FROLL) {
			p.roll = v;
			return;
		}
		if (float* f = pulsePtr(n))
			*f = v;
		if (n >= S_FGATE0 && n < S_FGATE0 + kLayers && v > 0.f && !p.pat[n - S_FGATE0])
			p.pat[n - S_FGATE0] = friche::euclid(5);  // a gate with no step: a pattern to cut with
	}
	void surfSet(int n, float v) {
		if (isLayerShape(n)) {
			// A lock edits a temporary value. Only a direct turn wakes related settings.
			if (mode == MODE_TIME && voyHeld >= 0)
				engine.filt.shape[shapeLayer(n)].v[shapeIndex(n)] = core::shape::clampCtl(shapeIndex(n), v);
			else
				editorSet(kEditSurf + n, v);
			return;
		}
		SurfDef d = surfDef(n);
		v = std::isfinite(v) ? v : d.def;
		if (d.kind == core::DEV_SWITCH)
			v = std::round(v);
		v = v < d.min ? d.min : (v > d.max ? d.max : v);
		if (isPulseCtl(n)) {  // (v2 FRICHE)
			pulseSet(n, v);
			return;
		}
		if (isFiltCtl(n)) {  // (lot2012 filtres)
			*filtPtr(n) = v;
			if (n < S_FRESO0)
				guide.say("L%d FILTER %s", n - S_FMODEL0 + 1, core::ownFilterName(core::ownFilterModel(v)));
			else if (n >= S_FENV0)  // (corrfiltres)
				guide.say("L%d FILTER ENV %+d%%", n - S_FENV0 + 1, static_cast<int>(std::lround(v * 100.f)));
			else if (n >= S_FXFM0)  // (lot2012 restes3)
			{
				const int l = n - S_FXFM0, src = static_cast<int>(std::lround(engine.knob[pB(l, B_SOURCE)]));
				guide.say("L%d XFM %d%% from L%d", l + 1, static_cast<int>(std::lround(v * 100.f)), (src >= 1 && src <= 8 && src - 1 != l ? src - 1 : l ^ 1) + 1);
			}
			return;
		}
		if (float* p = dosePtr(n)) {
			*p = v;
			return;
		}
		if (isClipCtl(n)) {
			clipCtlSet(n, v);
			return;
		}
		if (isChainCtl(n)) {
			chainSet(n, static_cast<int>(std::lround(v)));
			return;
		}
		if (float* q = coreFxPtr(n)) {  // (2026-11-05) SEND/DUCK
			*q = v;
			return;
		}
		if (isDetailCtl(n)) {
			brume::Engine::SpaceDetail& d = engine.detail;
			switch (n) {
				case S_RVPRE: d.rvPre = v; break;
				case S_RVTONE: d.rvTone = v; break;
				case S_RVDIFF: d.rvDiff = v; break;
				case S_ECSYNC: d.ecSync = static_cast<int>(v); break;
				default: d.ecWidth = v; break;
			}
			return;
		}
		if (n >= S_LOWCUT && n < S_MSYNC0 + kMods) {  // (FINAL) the floor, RACK NRG, the modulators on the tempo
			brume::Engine::Fin& f = engine.fin;
			if (n >= S_MSYNC0)
				f.modSync[n - S_MSYNC0] = static_cast<int>(v);
			else if (n == S_LOWCUT)
				f.lowCut = v;
			else if (n == S_BASSMONO)
				f.bassMono = v;
			else if (n == S_VERBCUT)
				f.verbCut = v;
			else
				f.rackNrg = static_cast<int>(v);
			return;
		}
		switch (n) {
			case S_AUTOSTORE:
				if ((v > 0.5f) != engine.autoStore) {
					engine.autoStore = v > 0.5f;
					guide.say(engine.autoStore ? "AUTO STORE: on" : "AUTO STORE: off (hold = store)");
				}
				break;
			case S_GENSTYLE:
				genSet.style = styleTurned(genSet.style, static_cast<int>(std::lround(v)));  // (v2 FRICHE) each machine its own ((v2 styles melo) sixteen)
				guide.say("%s: %.9s (Shift + New)", core::families::styleFamily(gen::styleName(genSet.style)), gen::styleName(genSet.style));
				break;
			case S_GENDENS: genSet.density = v; break;
			case S_GENMUT: genSet.mutate = v; break;
			case S_GENTARGET:  // (ultime)
				genSet.target = static_cast<int>(v);
				guide.say("TARGET: %s", genSet.target == gen::TG_NOTES ? "NOTES (the harmony)" : genSet.target == gen::TG_SOUND ? "SOUND (layers, space)" : "ALL");  // (v10) under 34
				break;
			case S_GENLVL:  // (r2)
				genSet.level = static_cast<int>(v);
				if (genSet.level <= 0)
					genTrim.stop();
				guide.say(genSet.level > 0 ? "GEN LEVEL: out at %d LUFS" : "GEN LEVEL: OFF (as drawn)", genSet.levelLufs() + kGenLvlShown);  // (v10) at the output
				break;
			case S_GENBARS:
				genSet.bars = static_cast<int>(v);
				break;
			case S_CHORDS: {  // (lot 0812C, C7)
				const int m = clampi(static_cast<int>(std::lround(v)), core::CF_OFF, core::CF_PEDAL);
				if (m != engine.chordMode) {
					engine.chordMode = m;
					static const char* const kSay[4] = {"CHORDS: OFF (the atmosphere's)", "CHORDS: ROOT (CANOPEE's)", "CHORDS: TONES (CANOPEE's)",
					                                    "CHORDS: PEDAL (deep on root)"};
					guide.say("%s", kSay[m]);
				}
				break;
			}
			case S_GENPOOL:
				genSet.pool = v > 0.5f;
				guide.say(genSet.pool ? "GEN ENGINES: ALL (Taurus FM Wave)" : "GEN ENGINES: CLASSIC (the nine)");
				break;
			default: genSet.voyage = v > 0.5f; break;
		}
	}
	/// PAS 4/4 CLIP (2026-11-04): a detent = a press of the old row (PAGE <
	/// >, LEN - +, OCT - +, each with its Undo); VOYAGE and FREEZE: right =
	/// on, left = off.
	void clipCtlTurn(int n, int delta) {
		bool up = delta > 0;
		switch (n) {
			case S_PAGE: clipRow(up ? core::ROW_PAGE_NEXT : core::ROW_PAGE_BACK); break;
			case S_LEN: clipRow(up ? core::ROW_LEN_UP : core::ROW_LEN_DOWN); break;
			case S_VOYAGE:
				if ((kv(kVoyageOn) > 0.5f) != up)
					clipRow(CT_VOYAGE);
				break;
			case S_FREEZE:
				if (engine.freeze.held != up)
					clipRow(CT_FREEZE);
				break;
			case S_OCT: clipRow(up ? CT_OCT_UP : CT_OCT_DOWN); break;
			default: break;
		}
	}
	/// The panel's editor sets one (as the Push's encoder would get there).
	void clipCtlSet(int n, float v) {
		switch (n) {
			case S_PAGE:
				voySel = clampi(static_cast<int>(v), 0, kVoyageSteps - 1);
				clipFocus = 0;
				break;
			case S_LEN:
				if (std::fabs(v - kv(kVoyageDur + voySel)) > 1e-6f) {
					keepF("length of voyage step %d", voySel + 1);
					k(kVoyageDur + voySel) = v;
				}
				break;
			case S_VOYAGE:
			case S_FREEZE: {
				bool on = v > 0.5f;
				if (on != (surfValue(n) > 0.5f))
					clipRow(n == S_VOYAGE ? CT_VOYAGE : CT_FREEZE);
				break;
			}
			case S_OCT: {
				int d = static_cast<int>(v) - static_cast<int>(std::lround(kv(pB(selected, B_OCTAVE))));
				for (int i = 0; i < (d < 0 ? -d : d); i++)
					octave(d > 0 ? 1 : -1);
				break;
			}
			default: break;
		}
	}
	void surfTurn(int n, int delta, bool fine) {
		if (isChainCtl(n)) {  // (2026-11-04) a detent = one step
			chainSet(n, static_cast<int>(std::lround(surfValue(n))) + (delta > 0 ? 1 : -1));
			return;
		}
		SurfDef d = surfDef(n);
		float v = surfValue(n);
		if (n == S_GENSTYLE) {  // (familles) the styles of the machine by genre, Shift = the next one
			const int i = core::families::namedTurn(core::families::kStyleVocab, machineStyles(), [this](int k) { return gen::styleName(gen::styleOf(friche, k)); },
			                                        gen::styleIndex(styleIn(genSet.style)), delta, fine);
			v = static_cast<float>(gen::styleOf(friche, i));
		}
		else if (d.kind == core::DEV_SWITCH)
			v = core::families::stepsValue(d.steps, d.min, d.max, v, delta, fine);
		else
			v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		surfSet(n, v);
	}

	// --- the chain of the atmospheres (2026-11-04, core/SceneChain.hpp) -------------------
	/// The atmosphere PAS 5/5 CHAIN shows and sets: the one that plays (1 when none).
	int chainScene() const { return engine.current >= 0 && engine.current < kScenes ? engine.current : 0; }
	bool chainPage() const { return devPage > 0 && tabs.tabOf(devPage) == core::TAB_PAS && tabs.subOf(devPage) == kPasChain; }
	/// Next (0 = none, 1..8) or Bars of the atmosphere that plays (the Undo:
	/// the encoder's gesture, or the panel's).
	void chainSet(int n, int v) {
		int s = chainScene();
		if (n == S_CHNEXT)
			chain.set(s, clampi(v, 0, kScenes) - 1, chain.times(s), core::kChainBarsMax);
		else
			chain.set(s, chain.next(s), clampi(v, 1, core::kChainBarsMax), core::kChainBarsMax);
		chainSay(s);
	}
	/// "CHAIN S1 8 bars > S2", "CHAIN S1: no chain".
	void chainSay(int s) {
		char t[40];
		chain.text(s, true, t, sizeof(t));
		guide.say("CHAIN %s", t);
	}
	/// The gesture: atmosphere `from` held + `to` tapped (the same pair again:
	/// the chain off). One entry of Undo.
	void chainScenes(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes)
			return;
		keepF("chain of scene %s", session::sceneTag(from));
		chain.toggle(from, to);
		chainSay(from);
	}
	/// The panel's menu: `to` < 0 = no chain, else the gesture.
	void chainAsk(int from, int to) {
		if (from < 0 || from >= kScenes)
			return;
		if (to >= 0) {
			if (chain.next(from) != to)  // (2026-11-04) a set: already there, nothing
				chainScenes(from, to);
			return;
		}
		if (!chain.chained(from))
			return;
		keepF("chain of scene %s", session::sceneTag(from));
		chain.unlink(from);
		chainSay(from);
	}
	/// The scene the chain of the one that plays leads to (-1 none): it blinks.
	int chainShownNext() const { return chain.next(engine.current); }
	/// The patch ("sceneChain"): "" when nothing chains; an old patch = unchained.
	void chainSave(char* out, size_t size) const { chain.toText(out, size); }
	void chainLoad(const char* text) {
		chain.fromText(text, core::kChainBarsMax);
		chain.start(engine.current);
	}
	/// The chain at a bar line (onTick): a bar of the atmosphere that plays has
	/// ended; at the end of its bars the next one is called as a tap on the
	/// bar calls it. Not while a scene waits (the hand wins), the voyage runs
	/// (it calls the atmospheres itself) or BRUME rests.
	void chainBar(int64_t tick) {
		if (tick <= 0 || !core::meter::isBarLine(tick) || queued >= 0)
			return;
		if (kv(kVoyageOn) > 0.5f || engine.resting || chain.playing != engine.current) {
			chain.start(engine.current);
			return;
		}
		int n = chain.passEnded();
		if (n >= 0)
			launch(n, false);  // (2026-11-04) no entry of Undo: the chain is not a gesture
	}

	// --- the assignable jacks (core/ModIn.hpp) ---------------------------------------------
	bool cvPage() const { return devPage > 0 && tabs.tabOf(devPage) == core::TAB_MOD && tabs.subOf(devPage) >= 1; }
	bool cvOutPage() const { return cvPage() && tabs.subOf(devPage) == 2; }
	/// FX 2/5 INSERT and 3/5 INSERT 2 (core/Insert.hpp), 4/5 LAYER INSERT and
	/// 5/5 LAYER INSERT 2 (2026-11-03, the selected layer's): which sub-page of
	/// the insert (0, 1), -1 = none of them.
	int fxSub() const { return devPage > 0 && tabs.tabOf(devPage) == core::TAB_FX ? tabs.subOf(devPage) : -1; }
	int insSub() const {
		if (fxSub() >= kFxSends)
			return -1;  // (2026-11-05) FX 7/7 SEND/DUCK, (v1 coherence) 6/7 SENDS: the controls of the page
		return fxSub() >= kFxLayerInsert ? fxSub() - kFxLayerInsert : fxSub() >= kFxInsert ? fxSub() - kFxInsert : -1;
	}
	bool insPage() const { return insSub() >= 0; }
	bool layerInsPage() const { return fxSub() >= kFxLayerInsert && fxSub() < kFxSends; }
	/// The insert the page shows: the selected layer's, or the mix's.
	core::Insert& insShown() { return layerInsPage() ? engine.layerIns[selected] : engine.ins; }
	const core::Insert& insShown() const { return layerInsPage() ? engine.layerIns[selected] : engine.ins; }
	/// "INSERT: Vibe (Uni-Vibe)" for the mix (`l` < 0); "L3 INSERT: Vibe ..." for layer `l`.
	void insSay(int l) {
		char what[48];
		core::insertSayText(l < 0 ? engine.ins.s : engine.layerIns[l].s, what, sizeof(what));
		if (l < 0)
			guide.say("%s", what);
		else
			guide.say("L%d %s", l + 1, what);
	}
	/// A ref of the table for the layer chosen resolved (a ref of a layer as it is).
	int modResolve(int ref) const {
		if (ref < kStarRef || ref >= kInsModRef)  // (ultime v2) an insert's setting: as it is
			return ref;
		int c = ref - kStarRef, l = selected;
		if (c >= kStarIns)  // (ultime v2) the layer chosen's insert
			return kInsModRef + (1 + l) * kInsModStride + (c - kStarIns);
		if (c >= kStarNative)
			return natRef(l, (c - kStarNative) / 100, (c - kStarNative) % 100);
		if (c == kStarDose)
			return kSurfBase + S_LDOSE0 + l;
		if (c == kStarSendA || c == kStarSendB)  // (ultime)
			return kSurfBase + (c == kStarSendA ? S_SENDA0 : S_SENDB0) + l;
		if (c == kStarSendC || c == kStarSendD)  // (v6 textures)
			return kSurfBase + (c == kStarSendC ? S_SENDC0 : S_SENDD0) + l;
		if (c == kStarFGate || c == kStarFFilt)
			return kSurfBase + (c == kStarFGate ? S_FGATE0 : S_FFILT0) + l;
		if (c == kStarFModel || c == kStarFReso)  // (lot2012 filtres)
			return kSurfBase + (c == kStarFModel ? S_FMODEL0 : S_FRESO0) + l;
		if (c == kStarFXfm || c == kStarFEnv)
			return kSurfBase + (c == kStarFXfm ? S_FXFM0 : S_FENV0) + l;
		if (c >= kStarMacro)
			return pMacro(l, c - kStarMacro);
		if (c >= kStarM)
			return pM(l, c - kStarM);
		if (c >= kStarB)
			return pB(l, c - kStarB);
		return pA(l, c);
	}
	/// What a control of a page turns (slotOf: a Rack id, or kNativeBase +
	/// layer * 100 + index) as a ref of the table.
	int refOfSlot(int id) const {
		if (isSurf(id))
			return id;  // a dose: the same number (the others are no target)
		if (isInsMod(id))
			return id;  // (ultime v2) a setting of an insert: its own ref
		if (id >= kNativeBase) {
			int l = (id - kNativeBase) / 100, i = (id - kNativeBase) % 100;
			return l >= 0 && l < kLayers ? natRef(l, engine.layer[l].want, i) : -1;
		}
		return id;
	}
	// --- (ultime v2) the main settings of the inserts as MOD and LIVE targets ----------------
	/// Each sample, the settings of the effect chosen in each insert (0 = the
	/// mix's, 1 + l = layer l's) as the insert holds them; the jacks and the
	/// routes move them here, core::insertModPlay hands the insert what moved,
	/// for this sample only (core/InsertMod.hpp). Nothing aimed: nothing played.
	float insVal[1 + kLayers][core::kInsertModCount] = {};
	core::Insert& insOf(int e) { return e <= 0 ? engine.ins : engine.layerIns[e - 1 < kLayers ? e - 1 : kLayers - 1]; }
	const core::Insert& insOf(int e) const { return e <= 0 ? engine.ins : engine.layerIns[e - 1 < kLayers ? e - 1 : kLayers - 1]; }
	/// Ref -> insert `e`, place `n`, effect `fx`, setting `k` (false: not a setting of the effect chosen).
	bool insModParts(int ref, int& e, int& n, int& fx, int& k) const {
		if (!isInsMod(ref))
			return false;
		e = (ref - kInsModRef) / kInsModStride;
		n = (ref - kInsModRef) % kInsModStride;
		return core::insertModAt(n, fx, k) && insOf(e).s.fx == fx;
	}
	float* insModPtr(int ref, float& lo, float& hi, bool& step) {
		int e, n, fx, k;
		if (!insModParts(ref, e, n, fx, k))
			return nullptr;  // an effect not chosen: nothing to move
		core::insertModRange(fx, k, lo, hi, step);
		return &insVal[e][n];
	}
	/// Audio thread, before the jacks: what each insert holds.
	void insModFill() {
		int places[core::kInsertMain];
		for (int e = 0; e <= kLayers; e++) {
			const core::Insert& ins = insOf(e);
			if (ins.s.fx == core::IFX_NONE)
				continue;
			int c = core::insertModPlaces(ins.s, places);
			for (int i = 0; i < c; i++)
				insVal[e][places[i]] = core::insertModValue(ins.s, places[i]);
		}
	}
	/// After the jacks: what they moved, to the inserts for this sample.
	void insModPlay() {
		for (int e = 0; e <= kLayers; e++)
			if (insOf(e).s.fx != core::IFX_NONE)
				core::insertModPlay(insOf(e), insVal[e], 0);
	}
	/// A LIVE encoder (or a turn) on a setting of an insert: the setting itself.
	void insModTurn(int ref, int delta, bool fine) {
		int e, n, fx, k;
		if (!insModParts(ref, e, n, fx, k) || delta == 0)
			return;
		float& v = insOf(e).s.p[fx][k];
		int steps = core::insertSpec(fx).p[k].steps;
		if (steps > 0)
			v = core::InsertState::clampSetting(v + (delta > 0 ? 1.f : -1.f), steps);
		else
			v = core::InsertState::clampSetting(v + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f), 0);
	}
	/// The ref of what encoder `i` of an INSERT page turns, -1 when it is not
	/// one of the five main settings (the effect, MIX, POSITION, INSERT 2).
	int insModRefOfEncoder(int i) const {
		if (insSub() != 0)
			return -1;
		const core::InsertState& s = insShown().s;
		int k = core::insertSlotOf(s, 0, i, !layerInsPage());
		int place = k >= 0 ? core::insertModPlace(s.fx, k) : -1;
		if (place < 0)
			return -1;
		return layerInsPage() ? kStarRef + kStarIns + place : kInsModRef + place;
	}
	/// (corrfiltres) A layer's filter MODEL: the list grew at its end.
	static bool isFiltModel(int ref) { return isSurf(ref) && ref - kSurfBase >= S_FMODEL0 && ref - kSurfBase < S_FRESO0; }
	/// (lot 2612) How many entries a switch whose list grew had before (a layer's filter MODEL, NATURE's scene), 0 = none.
	int grownOld(int ref) const {
		if (isFiltModel(ref))
			return core::kOwnFiltersOld;
		int l = 0, kd = 0, i = -1;
		if (ref >= kNatRef && ref < kStarRef) {
			if (!nativeRefParts(ref, l, kd, i))
				return 0;
		}
		else if (isMacro(ref)) {
			kd = engine.layer[(ref - kMacroBase) / kMacros].want;
			i = shownAt(kd, (ref - kMacroBase) % kMacros);
		}
		return i >= 0 && i < nativeTable(kd).count ? nativeTable(kd).defs[i].old : 0;
	}
#ifdef PUSHRACK_APP
	// One temporary value per distinct field, so several routes add before rounding.
	struct MatrixMove { int ref; float value; };
	MatrixMove matrixMoves[core::kModIns + core::kModRoutes] = {};
	int matrixMoveCount = 0;
	float* matrixPtr(int ref, float& lo, float& hi, bool& step) {
		const int i = ref - kMatrixRef, l = i / racine::xpm::kAts;
		if (l >= kLayers || engine.layer[l].want != K_XPANDER) return nullptr;
		const auto a = racine::xpm::at(i % racine::xpm::kAts);
		lo = 0.f;
		hi = float(racine::xpm::fieldMax(a.f));
		step = true;
		for (int j = 0; j < matrixMoveCount; j++)
			if (matrixMoves[j].ref == ref) return &matrixMoves[j].value;
		if (matrixMoveCount >= core::kModIns + core::kModRoutes) return nullptr;
		MatrixMove& v = matrixMoves[matrixMoveCount++];
		v.ref = ref;
		v.value = float(xpander::getFieldNative(engine.native[l][K_XPANDER], a.f, a.it));
		return &v.value;
	}
	void playMatrix() {
		for (int j = 0; j < matrixMoveCount; j++) {
			const int i = matrixMoves[j].ref - kMatrixRef, l = i / racine::xpm::kAts;
			if (!(engine.xpLinkedMask & (1u << l))) {
				std::memcpy(engine.xpLinked[l], engine.native[l][K_XPANDER], sizeof(engine.xpLinked[l]));
				engine.xpLinkedMask |= 1u << l;
			}
			const auto a = racine::xpm::at(i % racine::xpm::kAts);
			xpander::setFieldNative(engine.xpLinked[l], a.f, a.it, int(matrixMoves[j].value));
		}
	}
#endif
	/// Where the value of a ref lives, and its real range.
	float* modValuePtr(int ref, float& lo, float& hi, bool& step, bool link = false) {
		if (ref >= kDriftRef && ref < kDriftRef + kLayers) {
			lo = 0.f;
			hi = 1.f;
			step = false;
			return &engine.pulse.drift[ref - kDriftRef];
		}
#ifdef PUSHRACK_APP
		if (link && ref >= kMatrixRef && ref < kNatRef) return matrixPtr(ref, lo, hi, step);
#endif
		if (isInsMod(ref) && (ref - kInsModRef) % kInsModStride >= kSlotBase) {
			const int e = (ref - kInsModRef) / kInsModStride;
			const int part = (ref - kInsModRef) % kInsModStride - kSlotBase;
			core::InsertState& s = insOf(e).s;
			lo = 0.f;
			hi = 1.f;
			step = false;
			if (part == 2 * kSlotWidth - 1) return &s.mix2;
			const bool second = part >= kSlotWidth;
			const int fx = second ? s.fx2 : s.fx, k = part % kSlotWidth;
			if (fx <= core::IFX_NONE || fx >= core::IFX_COUNT || k >= core::insertSpec(fx).count || core::insertSpec(fx).p[k].steps)
				return nullptr;
			// A's five main settings already have a working copy. Sum both kinds of link there.
			const int place = core::insertModPlace(fx, k);
			return link && !second && place >= 0 ? &insVal[e][place] : &s.p[fx][k];
		}
		if (isInsMod(ref))
			return insModPtr(ref, lo, hi, step);  // (ultime v2)
		if (isSurf(ref)) {
			const int n = ref - kSurfBase;
			if (isLayerShape(n)) {
				const SurfDef d = surfDef(n);
				lo = d.min;
				hi = d.max;
				step = d.steps != nullptr;
				return &engine.filt.shape[shapeLayer(n)].v[shapeIndex(n)];
			}
			lo = 0.f;
			hi = 1.f;
			step = false;
			if (float* d = dosePtr(ref - kSurfBase))  // a dose
				return d;
			if (link && n >= S_FENV0 && n < S_FILTEND)
				lo = -1.f;  // keep old automation lanes on their original 0..1 scale
			if (ref - kSurfBase >= S_FMODEL0 && ref - kSurfBase < S_FRESO0) {  // (lot2012 filtres) a model: a switch
				hi = core::kOwnFilters - 1.f;
				step = true;
			}
			return modSurfPtr(ref - kSurfBase);  // (ultime) the sends, the floor, the detail; the others: none
		}
		if (ref >= kNatRef && ref < kStarRef) {
			int l = 0, kd = 0, i = 0;
			if (!nativeRefParts(ref, l, kd, i))  // (ultime) the two spaces of the refs
				return nullptr;
			const NativeTable& t = nativeTable(kd);
			if (l >= kLayers || i >= t.count)
				return nullptr;
			lo = t.defs[i].min;
			hi = t.defs[i].max;
			step = t.defs[i].kind == core::DEV_SWITCH || t.defs[i].kind == core::DEV_NUMBER;
			return &engine.native[l][kd][i];
		}
		if (isMacro(ref)) {
			int l = (ref - kMacroBase) / kMacros, want = engine.layer[l].want;
			int n = shownAt(want, (ref - kMacroBase) % kMacros);
			if (n < 0)
				return nullptr;
			const NativeDef& d = nativeTable(want).defs[n];
			lo = d.min;
			hi = d.max;
			step = d.kind == core::DEV_SWITCH || d.kind == core::DEV_NUMBER;
			return &engine.native[l][want][n];
		}
		if (isExtra(ref)) {
			const ParamDef& d = extraDef(ref - kExtraBase);
			lo = d.min;
			hi = d.max;
			step = d.stepped;
			return &engine.ext[ref - kExtraBase];
		}
		if (ref >= 0 && ref < kParamCount) {
			const ParamDef& d = param(ref);
			lo = d.min;
			hi = d.max;
			step = d.stepped;
			return &engine.knob[ref];
		}
		return nullptr;
	}
	/// A setting as it plays, in the units of the table (a macro 0..1).
	float modRefValue(int ref) {
		float lo = 0.f, hi = 1.f;
		bool step = false;
		float* v = modValuePtr(ref, lo, hi, step);
		if (!v)
			return 0.f;
		if (const int old = isMacro(ref) ? grownOld(ref) : 0)
			return core::grownNorm(static_cast<int>(std::lround(*v - lo)), old);
		return isMacro(ref) ? (hi > lo ? clamp01((*v - lo) / (hi - lo)) : 0.f) : *v;
	}
	/// (corrmod, M11) What the links before link `at` (the jacks, then the routes) made
	/// of `v` before its range: +100 % and -100 % cancel in any order. None = *v.
	float modRaw[core::kModIns + core::kModRoutes] = {};
	float modSum(const float* v, int at) const {
		for (int i = at - 1; i >= 0; i--)
			if ((i < core::kModIns ? modPtr[i] : routePtr[i - core::kModIns]) == v)
				return modRaw[i];
		return *v;
	}
	/// Before a sample of the engine: the cabled jacks onto their controls.
	void modApply() {
		const core::ModTable& t = modTable();
		for (int s = 0; s < core::kModIns; s++) {
			mod.appliedRef[s] = -1;
			modPtr[s] = nullptr;
			if (!mod.active(s) || !t.valid(mod.a.target[s]))
				continue;
			const core::ModTarget& m = t.t[mod.a.target[s]];
			int ref = modResolve(m.ref);
			float lo = m.min, hi = m.max;
			bool step = m.stepped;
			float* v = modValuePtr(ref, lo, hi, step, true);
			if (!v)
				continue;
			// The share of the travel the jack moves (the table's range), on the real one.
			float share = m.max > m.min ? mod.offset(s, t) / (m.max - m.min) : 0.f;
			float x = modSum(v, s) + share * (hi - lo);
			if (const int was = grownOld(ref)) {  // (corrfiltres) the entries of before: the span of a jack
				const float old = static_cast<float>(was - 1);
				x = modSum(v, s) + share * old;
				hi = *v > lo + old ? hi : lo + old;
			}
			modRaw[s] = x;
			x = x < lo ? lo : (x > hi ? hi : x);
			if (step)
				x = std::round(x);
			modWas[s] = *v;
			modPut[s] = x;
			*v = x;
			modPtr[s] = v;
			mod.appliedRef[s] = ref;
			mod.modded[s] = x;
		}
		// (2026-11-05) The routes of MOD: the movement of the layer the setting
		// is on (MOVE n of layer n, as CV OUT's LFO), the selected layer's for
		// the machine's; the pressure of the pads.
		for (int r = 0; r < core::kModRoutes; r++) {
			mod.routeRef[r] = -1;
			routePtr[r] = nullptr;
			if (!mod.routeActive(r) || !t.valid(mod.a.route[r].target))
				continue;
			const core::ModTarget& m = t.t[mod.a.route[r].target];
			int ref = modResolve(m.ref);
			float lo = m.min, hi = m.max;
			bool step = m.stepped;
			float* v = modValuePtr(ref, lo, hi, step, true);
			if (!v)
				continue;
			int l = m.prefix[0] >= '1' && m.prefix[0] <= '0' + kLayers && !m.prefix[1] ? m.prefix[0] - '1' : selected;
			float src = mod.a.route[r].source == core::MSRC_PRESS ? mod.pressNow : engine.modCv[l < kMods ? l : 0] / 5.f;
			float share = m.max > m.min ? mod.routeOffset(r, t, src) / (m.max - m.min) : 0.f;
			float x = modSum(v, core::kModIns + r) + share * (hi - lo);
			if (const int was = grownOld(ref)) {  // (corrfiltres) the entries of before: the span of a jack
				const float old = static_cast<float>(was - 1);
				x = modSum(v, core::kModIns + r) + share * old;
				hi = *v > lo + old ? hi : lo + old;
			}
			modRaw[core::kModIns + r] = x;
			x = x < lo ? lo : (x > hi ? hi : x);
			if (step)
				x = std::round(x);
			routeWas[r] = *v;
			routePut[r] = x;
			*v = x;
			routePtr[r] = v;
			mod.routeRef[r] = ref;
			mod.routeModded[r] = x;
		}
	}
	/// After the sample: the controls back as the knobs hold them (what the
	/// engine wrote meanwhile, a morph, stays).
	void modRestore() {
		for (int r = core::kModRoutes - 1; r >= 0; r--)  // (2026-11-05) the routes first: put on last
			if (routePtr[r]) {
				if (*routePtr[r] == routePut[r])
					*routePtr[r] = routeWas[r];
				routePtr[r] = nullptr;
			}
		for (int s = core::kModIns - 1; s >= 0; s--)
			if (modPtr[s]) {
				if (*modPtr[s] == modPut[s])
					*modPtr[s] = modWas[s];
				modPtr[s] = nullptr;
			}
	}
	/// One sample: the jacks on, the engine, the CV OUT, the jacks off. (The
	/// module sets mod.setJacks() first.)
	// --- (ultime) a file or a take into the Grains layer --------------------------------------
	/// Audio at the Arbhar's rate, made on the UI thread (prepareGrains), swapped
	/// in on the audio thread (nothing allocated, nothing freed there: the
	/// buffer of before goes back in the same box, grainsOut, for the UI thread).
	struct GrainsFile {
		std::vector<float> lr;
		bool stereo = false;
		uint32_t stamp = 0;  // (r1) which content this is (grainsStamp)
		bool hold = true;    // (lot2012 brume2) false: the living capture's, given back from the patch (it goes on over it)
	};
	std::atomic<GrainsFile*> grainsIn{nullptr}, grainsOut{nullptr};
	std::atomic<bool> grainsFreeAsk{false};
	/// (r1, M1) What the layer holds now: the stamp of the box swapped in last
	/// (unique in the process), 0 = the living capture. The module writes
	/// grains.wav again only when it differs from what it wrote last.
	std::atomic<uint32_t> grainsStamp{0};
	static uint32_t nextGrainsStamp() {
		static std::atomic<uint32_t> n{0};
		uint32_t v = n.fetch_add(1, std::memory_order_relaxed) + 1;
		return v ? v : n.fetch_add(1, std::memory_order_relaxed) + 1;
	}
	/// UI thread: `lr` (interleaved stereo, -1..1 at `rate`) resampled to the
	/// grains' rate into a box ready for grainsIn; its first 10 s (full scale = 5 V).
	GrainsFile* prepareGrains(const std::vector<float>& lr, size_t frames, float rate, bool stereo) const {
		const arbhar::Engine& e = engine.grains.e;
		if (e.frames <= 0 || frames == 0 || rate <= 0.f)
			return nullptr;
		auto* f = new GrainsFile;
		f->stereo = stereo;
		f->stamp = nextGrainsStamp();
		f->lr.assign(static_cast<size_t>(e.frames) * 2, 0.f);
		double step = static_cast<double>(rate) / e.fs;
		// A file shorter than the layer's 10 s is repeated over them (SCAN
		// finds it wherever it reads).
		double len = static_cast<double>(frames - 1);
		for (int k = 0; k < e.scanFrames; k++) {
			double p = k * step;
			if (len > 0.0)
				p -= len * std::floor(p / len);
			size_t i0 = static_cast<size_t>(p);
			if (i0 + 1 >= frames)
				i0 = frames >= 2 ? frames - 2 : 0;
			if (frames < 2)
				break;
			float t = static_cast<float>(p - static_cast<double>(i0));
			for (int c = 0; c < 2; c++)
				f->lr[2 * k + c] = 5.f * (lr[2 * i0 + c] + (lr[2 * (i0 + 1) + c] - lr[2 * i0 + c]) * t);  // full scale = 5 V, as Rack's audio
		}
		return f;
	}
	/// UI thread: hand a prepared box to the audio thread (one waiting at most).
	void giveGrains(GrainsFile* f) { delete grainsIn.exchange(f, std::memory_order_acq_rel); }
	/// UI thread: what the audio thread gave back, freed.
	void collectGrains() {
		delete grainsOut.exchange(nullptr, std::memory_order_acq_rel);
		delete tapeOut.exchange(nullptr, std::memory_order_acq_rel);  // (lot2012 brume2)
		delete freezeOut.exchange(nullptr, std::memory_order_acq_rel);
	}
	// --- (lot2012 brume2, BRUME 2) the tape loop and FREEZE kept with the patch ---------------
	/// tape.wav (the loop from its write head on) and freeze.wav (the frozen ring,
	/// oldest first) beside grains.wav, in the patch's folder (Brume.cpp onSave /
	/// onAdd); made here on the UI thread at the engine's rate, swapped in on the
	/// audio thread as the grains (nothing allocated there). Never in the JSON.
	struct MatterFile {
		std::vector<float> lr, half;  // the tape's copy at half the band (TapeLoop::half) too
		bool none = false;  // (corrlis, S3) a set that held none: FREEZE let go, the tape empty (lr, half: zeros)
	};
	std::atomic<MatterFile*> tapeIn{nullptr}, tapeOut{nullptr}, freezeIn{nullptr}, freezeOut{nullptr};
	/// `lr` (interleaved stereo, -1..1 at `rate`, full scale 5 V) into a box the size
	/// of the tape's (`freeze` false) or the freeze's ring; nullptr if nothing fits.
	MatterFile* prepareMatter(bool freeze, const std::vector<float>& lr, size_t frames, float rate) const {
		const int cap = freeze ? engine.freeze.frames : engine.tape.loop.capacity;
		const float sr = freeze ? engine.freeze.sr : engine.tape.loop.sr;
		if (cap <= 0 || frames < 2 || rate <= 0.f)
			return nullptr;
		auto* f = new MatterFile;
		f->lr.assign(static_cast<size_t>(cap) * 2, 0.f);
		const double step = static_cast<double>(rate) / sr;
		const int n = std::min(freeze ? cap : cap - 4, static_cast<int>(static_cast<double>(frames - 1) / step));
		// (corrlis) the loop's length as the file has it: the engine's own is still that of before the patch or the set
		const int fileLen = std::min(cap - 4, static_cast<int>(std::lround(static_cast<double>(frames) / step)));
		for (int k = 0; k < n; k++) {
			const double p = k * step;
			const size_t i0 = std::min(static_cast<size_t>(p), frames - 2);
			const float t = static_cast<float>(p - static_cast<double>(i0));
			for (int c = 0; c < 2; c++)
				f->lr[2 * k + c] = 5.f * (lr[2 * i0 + c] + (lr[2 * (i0 + 1) + c] - lr[2 * i0 + c]) * t);
		}
		if (!freeze) {  // the copy at half the band, as TapeLoop::process writes it, over the loop's length
			const TapeLoop& tp = engine.tape.loop;
			const int len = std::max(1, fileLen);
			f->half.assign(f->lr.size(), 0.f);
			for (int q = 0; q < len && len > 2 * TapeLoop::kHalfSide + 1; q++)
				for (int c = 0; c < 2; c++) {
					float h = 0.f;
					for (int j = 0; j <= 2 * TapeLoop::kHalfSide; j++)
						h += tp.halfTap[j] * f->lr[static_cast<size_t>((q - TapeLoop::kHalfSide + j + len) % len) * 2 + c];
					f->half[static_cast<size_t>(q) * 2 + c] = h;
				}
		}
		return f;
	}
	void giveMatter(bool freeze, MatterFile* f) { delete (freeze ? freezeIn : tapeIn).exchange(f, std::memory_order_acq_rel); }
	/// Audio thread: a box waiting goes in (the write head at its start; FREEZE held).
	void takeMatter() {
		if (!tapeOut.load(std::memory_order_acquire))
			if (MatterFile* f = tapeIn.exchange(nullptr, std::memory_order_acq_rel)) {
				TapeLoop& tp = engine.tape.loop;
				if (f->lr.size() == tp.buf.size() && f->half.size() == tp.half.size()) {
					tp.buf.swap(f->lr);
					tp.half.swap(f->half);
					tp.w = 0;
					tp.capturing = false;
					tp.level = f->none ? 0.f : 0.01f;
				}
				tapeOut.store(f, std::memory_order_release);
			}
		if (!freezeOut.load(std::memory_order_acquire))
			if (MatterFile* f = freezeIn.exchange(nullptr, std::memory_order_acq_rel)) {
				Freeze& fz = engine.freeze;
				if (f->none)
					fz.held = false;
				else if (f->lr.size() == fz.ring.size()) {
					fz.ring.swap(f->lr);
					fz.w = 0;
					fz.held = fz.frozen = true;
				}
				freezeOut.store(f, std::memory_order_release);
			}
	}
	/// Audio thread, at each sample: a box waiting goes into layer alpha of the
	/// grains (held: the living capture stops); the menu's "living capture" lets go.
	void takeGrains() {
		if (grainsFreeAsk.exchange(false, std::memory_order_acq_rel)) {
			engine.grains.held = false;
			grainsStamp.store(0, std::memory_order_release);
			guide.say("GRAINS: the living capture again");
		}
		if (grainsOut.load(std::memory_order_acquire))
			return;  // the box of before not collected yet: this one waits a frame
		GrainsFile* f = grainsIn.exchange(nullptr, std::memory_order_acq_rel);
		if (!f)
			return;
		engine.grains.e.swapLayer(0, f->lr, f->stereo);  // f->lr: the audio of before
		engine.grains.held = f->hold;
		grainsStamp.store(f->hold ? f->stamp : 0u, std::memory_order_release);
		grainsOut.store(f, std::memory_order_release);
		if (f->hold)
			guide.say("GRAINS: the file is held (L%d)", engine.ownerOf(K_GRAINS) + 1);
	}
	~Surface() {
		delete grainsIn.load();
		delete grainsOut.load();
		for (auto* a : {&tapeIn, &tapeOut, &freezeIn, &freezeOut})  // (lot2012 brume2)
			delete a->load();
	}

	void process() {
		if (grainsIn.load(std::memory_order_relaxed) || grainsFreeAsk.load(std::memory_order_relaxed))  // (ultime)
			takeGrains();
		if (tapeIn.load(std::memory_order_relaxed) || freezeIn.load(std::memory_order_relaxed))  // (lot2012 brume2)
			takeMatter();
		bool on = mod.any();
		// (corr3) nobody reads them but the jacks, the routes and CV OUT
		if (on || mod.a.source[0] != core::CVS_OFF || mod.a.source[1] != core::CVS_OFF)
			insModFill();  // (ultime v2) the inserts' settings, before the jacks read them
		if (on) {
			engine.jacksOn();  // (corrlis)
#ifdef PUSHRACK_APP
			matrixMoveCount = 0;
#endif
			modApply();
#ifdef PUSHRACK_APP
			playMatrix();
#endif
			insModPlay();  // (ultime v2) what the jacks and routes moved of the inserts
		}
		else {
			for (int s = 0; s < core::kModIns; s++)
				mod.appliedRef[s] = -1;
			for (int r = 0; r < core::kModRoutes; r++)
				mod.routeRef[r] = -1;
		}
		if (stopAgain > 0 && --stopAgain == 0 && !running)
			tailsCut();  // (v10) Stop again
		engine.penvCents = 100.f * mod.penvSemisNow();  // (lot1512 sounddesign) MOD:PITCH
		engine.process();
#ifdef PUSHRACK_APP
		engine.xpLinkedMask = 0;
#endif
		{  // (lot1512 sounddesign) the eight layers as the parts the followers hear (a layer breathes another)
			static const char* const kParts[brume::kLayers] = {"LAYER 1", "LAYER 2", "LAYER 3", "LAYER 4", "LAYER 5", "LAYER 6", "LAYER 7", "LAYER 8"};
			mod.src.partCount = brume::kLayers;
			mod.src.partNames = kParts;
			for (int l = 0; l < brume::kLayers; l++) {
				mod.src.part[l] = 0.5f * (engine.layer[l].outL + engine.layer[l].outR);
				mod.src.now[core::MSRC_SLOW1 + l] = engine.modCv[l] / 5.f;
			}
		}
		if (!engine.frozen)  // (freeze, 22/11) frozen: nothing heard to measure
			liveListen();  // (r4)
		if (genTrim.busy())
			genTrimTick();  // (r2, S4) a GEN listens to itself, then lands on the level
		if (mod.a.source[0] != core::CVS_OFF || mod.a.source[1] != core::CVS_OFF) {
			cvFrame.lfo = engine.modCv[selected] / 5.f;
			cvFrame.energy = clamp01(engine.knob[pG(G_BREATH)] + engine.rackOffset);
			cvFrame.morph = engine.morph.active ? engine.morphProgress() : 0.f;
			cvFrame.natural[CVN_BREATH] = engine.energy();
			cvFrame.natural[CVN_VOYAGE] = engine.voyageStep >= 0 && engine.voyageLength > 0.f ? clamp01(1.f - engine.voyageLeft / engine.voyageLength) : 0.f;
			cvFrame.natural[CVN_LEVEL] = 0.1f * engine.layer[selected].meter;
			for (int l = 0; l < kLayers; l++)
				cvFrame.natural[CVN_L1 + l] = 0.1f * engine.layer[l].meter;
			const core::ModTable& t = modTable();
			for (int o = 0; o < core::kCvOuts; o++)
				cvOut[o] = mod.outVolts[o] = mod.cvVolts(o, t, cvFrame, [&](int ref) { return modRefValue(modResolve(ref)); });
		}
		else
			cvOut[0] = cvOut[1] = mod.outVolts[0] = mod.outVolts[1] = 0.f;
		if (on) {
			modRestore();
			engine.jacksOff();
		}
	}
	/// A control of a page (slotOf) a cabled jack moves: its value as it plays.
	bool modShown(int id, float& v) const { return mod.modulated(modTable(), refOfSlot(id), v); }
	void keepModSlot(int slot) {
		if (slot >= core::kModSlots) {  // (2026-11-05) MOD held: one entry a hold
			if (mod.gestureKeep())
				keepF("MOD routes%.0d", 0);
			return;
		}
		if (slot < core::kModIns)
			keepF("MOD %d target", slot + 1);
		else
			keepF("CV OUT %d source", slot - core::kModIns + 1);
	}
	/// The encoders of MOD 2/3 CV IN (1-4 targets, 5-8 amounts) and 3/3 CV OUT
	/// (1-2 sources; 3-4 show the volts).
	void modEncoder(int i, int delta) {
		const core::ModTable& t = modTable();
		char msg[48];
		if (!cvOutPage()) {
			if (i < core::kModIns) {
				keepGesture(500 + i, "MOD target");
				mod.turnTarget(i, delta, t, shift);
				mod.assignedText(i, t, msg, sizeof(msg));
				guide.say("%s", msg);
			}
			else {
				keepGesture(510 + i, "MOD amount");
				mod.turnAmount(i - core::kModIns, delta, shift);
			}
			return;
		}
		if (i < core::kCvOuts) {
			keepGesture(520 + i, "CV OUT source");
			mod.turnSource(i, delta, t, shift);
			mod.assignedText(core::kModIns + i, t, msg, sizeof(msg));
			guide.say("%s", msg);
		}
	}
	/// Row 8 on CV IN / CV OUT: LEARN (again = off), Delete + pad = cleared.
	void modPadDown(int col) {
		int slot = core::modPadSlot(col, cvOutPage());
		if (slot < 0)
			return;
		char n[8], msg[48];
		core::ModIn::slotName(slot, n, sizeof(n));
		if (deleteHeld) {
			keepModSlot(slot);
			mod.clear(slot);
			guide.say("%s: cleared", n);
			return;
		}
		mod.learn(slot);
		if (mod.learning == slot)
			mod.learnText(msg, sizeof(msg));
		else
			std::snprintf(msg, sizeof(msg), "%s: learn off", n);
		guide.say("%s", msg);
	}
	/// The right-click menu of a jack (UI thread), taken on the audio thread.
	void takeModAsk() {
		takeInsertAsk();
		takeLiveAsk();
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		keepModSlot(slot);
		mod.applyAsk(slot, index, modTable());
	}

	/// The insert's menu on the panel (UI thread, core::Insert::askEffect),
	/// taken here on the audio thread, with its entry of Undo.
	void takeInsertAsk() {
		core::Insert& ins = engine.ins;
		int f;
		if (ins.takeAsk(f) && (f != ins.s.fx || ins.diced())) {
			keepState("insert");
			ins.s.fx = static_cast<uint8_t>(f);
			ins.diceNow();
			char msg[48];
			ins.sayText(msg, sizeof(msg));
			guide.say("%s", msg);
		}
		// (2026-11-03) The layers' (the editor's FX 4/5 of each layer).
		for (int l = 0; l < kLayers; l++) {
			core::Insert& li = engine.layerIns[l];
			if (!li.takeAsk(f) || (f == li.s.fx && !li.diced()))
				continue;
			keepState("layer insert");
			li.s.fx = static_cast<uint8_t>(f);
			li.diceNow();
			insSay(l);
		}
	}
	/// An encoder of FX 2/5 INSERT or 3/5 INSERT 2 (the mix's), of 4/5 LAYER
	/// INSERT or 5/5 LAYER INSERT 2 (the selected layer's: no POSITION).
	void insertEncoder(int i, int delta) {
		bool onLayer = layerInsPage();
		core::Insert& ins = insShown();
		int sub = insSub();
		if (core::insertSlotOf(ins.s, sub, i, !onLayer) == core::kInsertNothing)
			return;
		keepGesture(onLayer ? 3000 + (selected * 2 + sub) * 8 + i : 800 + 8 * sub + i, core::insertNameOf(ins.s, sub, i, !onLayer));
		uint8_t was = ins.s.fx;
		core::insertTurn(ins.s, sub, i, delta, shift, !onLayer);
		if (onLayer && shift && sub == 0 && i == 2) {
			char say[40];
			core::insertSlotText(ins.s, say, sizeof(say));
			guide.say("L%d %s", selected + 1, say);
		}
		if (ins.s.fx != was)
			insSay(onLayer ? selected : -1);
	}

	// --- Absorb: its source named, a warning when nothing comes in ---------------------
	int absorbSource() const { return clampi(static_cast<int>(std::lround(kv(pG(G_ABSORB_SRC)))), 0, kAbsorbSources - 1); }
	void absorbName(char* out, size_t size) const {
		int s = absorbSource();
		if (s == kAbsorbJack)
			std::snprintf(out, size, "jacks");
		else if (s < kAbsorbLayer1) {
			const char* n = slotName[s - kAbsorbSlot1];
			std::snprintf(out, size, "slot%d %s", s, n[0] ? n : "empty");
		}
		else
			std::snprintf(out, size, "L%d %s", s - kAbsorbLayer1 + 1, kindName(engine.layer[s - kAbsorbLayer1].want));
	}
	bool absorbWarn() const { return engine.absorb && !absorbOk; }
	void sayAbsorb() {
		char n[24];
		absorbName(n, sizeof(n));
		if (!engine.absorb)
			guide.say("ABSORB off (%s)", n);  // (v10) under 34 characters
		else if (!absorbOk)
			guide.say("ABSORB: NO SOURCE (%s)", n);
		else
			guide.say("ABSORB: %s>GRN,SMR", n);  // (v10) under 34 characters
	}

	// --- what an encoder turns now (the automation reads it too) --------------------
	/// A Rack id (a param of the table, one added with the charter, a macro),
	/// -1 = none (or a native control past the macros: not automated).
	int encoderParam(int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		if (accentHeld)
			return enc == 0 ? pG(G_ABSORB_SRC) : enc == 1 ? pG(G_ABSORB_GAIN) : -1;
		if (cvPage())
			return !cvOutPage() && enc >= core::kModIns ? kModAmtId + enc - core::kModIns : -1;  // the amounts, Rack params
		if (devPage > 0) {
			int id = slotOf(devPage, enc);
			return isNative(id) || isSurf(id) ? -1 : id;  // (the surface's own: no Rack param)
		}
		switch (mode) {
			case MODE_LAYERS: return pA(enc, shift ? A_SEND : A_LEVEL);
			case MODE_TIME:
				if (voyHeld >= 0)
					return -1;  // a step of the voyage held: the encoders lock
				if (clipFocus)
					return isSurf(moveParam(modSel, enc)) ? -1 : moveParam(modSel, enc);  // (FINAL) Sync: no Rack param
				return kVoyageDur + enc;
			default: {
				int id = shift ? pA(enc, consoleCtl) : liveParam(enc);
				return isSurf(id) || isInsMod(id) ? -1 : id;  // (ultime v2) an insert's setting: no Rack param
			}
		}
	}

	// --- (r1) automation of what has no Rack param ------------------------------------------
	/// A lane's id past every Rack param: kAutoVirtual + the ref of the MOD table
	/// (a native control of a layer by its engine, the surface's own controls:
	/// Send A/B, LOW CUT, the detail; a setting of an insert by its insert).
	/// Saved by id in the patch; a lane of before keeps its Rack id.
	static constexpr int kAutoVirtual = 1000000;
	/// What encoder `enc` records: a Rack id (encoderParam, as before), else
	/// kAutoVirtual + ref, -1 = nothing.
	int autoLane(int enc) const {
		int id = encoderParam(enc);
		if (id >= 0 || enc < 0 || enc >= push::kEncoders || accentHeld || cvPage())
			return id;
		int ref = -1;
		if (devPage > 0) {
			int s = slotOf(devPage, enc);
			if (mode == MODE_TIME && voyHeld >= 0 && isLayerShape(s - kSurfBase))
				return -1;  // the voyage lock, not the underlying setting
			if (isNative(s) || isSurf(s))
				ref = refOfSlot(s);
			else if (insPage() && insSub() == 0 && enc == 1)  // (corrmod) MIX, the dose
				ref = kSurfBase + (layerInsPage() ? S_LDOSE0 + selected : S_INSDOSE);
			else if (s < 0 && insPage())
				ref = insModRefOfEncoder(enc);
		}
		else if (mode == MODE_TIME) {
			if (clipFocus && voyHeld < 0 && isSurf(moveParam(modSel, enc)))
				ref = moveParam(modSel, enc);
		}
		else if (mode != MODE_LAYERS && !shift) {
			int l = liveParam(enc);
			if (isSurf(l) || isInsMod(l))
				ref = l;
		}
		if (ref < 0)
			return -1;
		ref = modResolve(ref);
		float lo, hi;
		bool step;
		return const_cast<Surface*>(this)->modValuePtr(ref, lo, hi, step) || isInsMod(ref) ? kAutoVirtual + ref : -1;
	}
	static bool autoIsVirtual(int id) { return id >= kAutoVirtual; }
	/// The lane's value as 0..1 (0 when it moves nothing now: an insert's
	/// setting of an effect not chosen).
	float autoReadVirtual(int id) {
		float lo = 0.f, hi = 1.f;
		bool step = false;
		int ref = id - kAutoVirtual;
		int e, n, fx, k;
		if (insModParts(ref, e, n, fx, k)) {
			core::insertModRange(insOf(e).s, fx, k, lo, hi, step);  // (lot2012 restes) the insert's scale
			return hi > lo ? clamp01((insOf(e).s.p[fx][k] - lo) / (hi - lo)) : 0.f;
		}
		float* v = modValuePtr(ref, lo, hi, step);
		if (v && isFiltModel(ref))
			return core::grownNorm(core::ownFilterModel(*v), core::kOwnFiltersOld);
		if (const int old = v ? grownOld(ref) : 0)
			return core::grownNorm(static_cast<int>(std::lround(*v - lo)), old);
		return v && hi > lo ? clamp01((*v - lo) / (hi - lo)) : 0.f;
	}
	/// Audio thread (the lane plays): the setting itself, as an encoder writes it.
	void autoWriteVirtual(int id, float x) {
		float lo = 0.f, hi = 1.f;
		bool step = false;
		int ref = id - kAutoVirtual;
		x = clamp01(x);
		int e, n, fx, k;
		if (insModParts(ref, e, n, fx, k)) {
			if (k < 0 || k >= core::kInsertParams)
				return;
			core::insertModRange(insOf(e).s, fx, k, lo, hi, step);  // (lot2012 restes)
			float v = lo + (hi - lo) * x;
			insOf(e).s.p[fx][k] = core::InsertState::clampSetting(step ? std::round(v) : v, core::insertSpec(fx).p[k].steps);
			return;
		}
		float* v = modValuePtr(ref, lo, hi, step);
		if (!v)
			return;
		if (isFiltModel(ref)) {
			*v = static_cast<float>(core::grownIndex(x, core::kOwnFiltersOld, core::kOwnFilters));
			return;
		}
		if (const int old = grownOld(ref)) {
			*v = lo + static_cast<float>(core::grownIndex(x, old, static_cast<int>(hi - lo + 1.5f)));
			return;
		}
		float y = lo + (hi - lo) * x;
		*v = step ? std::round(y) : y;
	}
	/// Its default as 0..1 (< 0 = none).
	float autoDefaultVirtual(int id) const {
		int ref = id - kAutoVirtual;
		if (isSurf(ref)) {
			SurfDef d = surfDef(ref - kSurfBase);
			if (ref - kSurfBase >= S_FENV0 && ref - kSurfBase < S_FILTEND)
				return clamp01(d.def);  // (corr3) ENV on the lane's range (modValuePtr: 0..1), not on -1..1
			return d.max > d.min ? clamp01((d.def - d.min) / (d.max - d.min)) : -1.f;
		}
		int l = 0, kd = 0, i = 0;
		if (ref >= kNatRef && ref < kStarRef && nativeRefParts(ref, l, kd, i) && i < nativeTable(kd).count) {
			const NativeDef& d = nativeTable(kd).defs[i];
			return d.max > d.min ? nativeNorm(d, d.def) : -1.f;
		}
		return -1.f;
	}
	/// Its name: the MOD table's ("3:PS ResoInt", "Low Cut", "3:FIL.CUTOFF").
	void autoNameVirtual(int id, char* out, size_t size) const {
		int ref = id - kAutoVirtual;
		if (isLayerShape(ref - kSurfBase)) {
			std::snprintf(out, size, "%d:%s", shapeLayer(ref - kSurfBase) + 1, nameOf(ref));
			return;
		}
		const core::ModTable& t = modTable();
		for (int i = 0; i < t.count; i++)
			if (t.t[i].ref == ref) {
				if (t.t[i].prefix[0] && t.t[i].prefix[0] != '*')
					std::snprintf(out, size, "%s:%s", t.t[i].prefix, t.t[i].name);
				else
					std::snprintf(out, size, "%s", t.t[i].name);
				return;
			}
		std::snprintf(out, size, "%s", "SETTING");
	}

	// --- the LIVE page (core/Live.hpp): the eight encoders of PLAY -----------------------------
	core::Live liveSet;
	bool livePage() const { return mode == MODE_FIELD && devPage == 0 && !accentHeld && !gateView; }  // (lot2012 brume2) BRUME's GATE too
	/// A ref of the table as the id turn() takes: a native control of a layer
	/// only while that layer holds its engine (-1 otherwise).
	int liveSlotOf(int r) const {
		if (r >= kDriftRef && r < kNatRef) return -1;  // page controls without a panel slot
		if (r >= kNatRef && r < kStarRef) {
			int l = 0, kd = 0, idx = 0;
			if (!nativeRefParts(r, l, kd, idx))  // (ultime) the two spaces of the refs
				return -1;
			return l < kLayers && engine.layer[l].want == kd ? kNativeBase + l * 100 + idx : -1;
		}
		return r;
	}
	/// What LIVE encoder `i` turns: the control it was given ("*" = the
	/// selected layer), or its own (control `i` of the selected layer).
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		if (!m && friche && i < core::kLiveSlots)
			return fricheLive(i);  // (v2 FRICHE) ROLL GRIT DEPTH METAL MOTION SPACE DARK LEVEL
		return m ? liveSlotOf(modResolve(m->ref)) : i < core::kLiveSlots ? pA(selected, i) : -1;  // page 2: nothing of its own
	}
	/// (v2 FRICHE) The main page of FRICHE: the machine's macros (a LIVE
	/// encoder given another control by LIVE LEARN keeps it, as on BRUME).
	static int fricheLive(int i) {
		static const int ids[8] = {kSurfBase + S_FROLL, kSurfBase + S_FGRIT, kSurfBase + S_FLOW, kSurfBase + S_FMETAL,
		                           kSurfBase + S_FMOTION, pG(G_REV_RETURN), kSurfBase + S_FDARK, pG(G_MASTER)};
		return ids[i & 7];
	}
	/// Push Core's console: LIVE encoder `i`, as PLAY turns it.
	void liveEncoder(int i, int delta, bool fine) {
		int id = liveParam(i);
		if (id < 0)
			return;
		keepGesture(1000 + id, id < kParamCount ? param(id).shortName : "control");
		turn(id, delta, fine);
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		int id = liveParam(i);
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i))
			core::Live::nameOf(*m, name, ns);
		else
			std::snprintf(name, ns, "%s", id >= 0 ? (friche && i < core::kLiveSlots ? fricheLiveName(i) : nameOf(id)) : core::Live::page2(i) ? "--" : "");
		if (id >= 0)
			valueText(id, value, vs);
		else
			std::snprintf(value, vs, "--");
		return liveSet.target(i);
	}
	static const char* fricheLiveName(int i) {
		static const char* const n[8] = {"ROLL", "GRIT", "DEPTH", "METAL", "MOTION", "SPACE", "DARK", "LEVEL"};
		return n[i & 7];
	}
	void liveTouch(int i, bool down) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		liveSet.touch(i, down && livePage() && !shift);
		if (!down || !livePage() || shift || !deleteHeld)
			return;
		char msg[48];
		if (liveSet.assigned(i)) {
			keepState("LIVE back");
			liveSet.reset(i);
		}
		liveSet.assignedText(i, modTable(), param(pA(selected, i)).shortName, msg, sizeof(msg));
		guide.say("%s", msg);
	}
	void liveDevice(int q) {
		char msg[48];
		if (q == 0xFF && livePage() && liveSet.touched) {
			int s = liveSet.arm();
			if (liveSet.learning >= 0)
				liveSet.learnText(msg, sizeof(msg));
			else
				std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", s + 1);
			guide.say("%s", msg);
		}
		else if (q == 0 && liveSet.learning >= 0) {
			std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", liveSet.learning + 1);
			liveSet.cancel();
			guide.say("%s", msg);
		}
	}
	/// Learning: the control of a tab (its ref) takes the place.
	bool liveLearn(int ref) {
		if (ref < 0 || !liveSet.learnWants(modTable(), ref))
			return false;
		char msg[48];
		keepState("LIVE");
		liveSet.learnTurn(modTable(), ref);
		liveSet.assignedText(liveSet.lastLearned, modTable(), "", msg, sizeof(msg));
		guide.say("%s", msg);
		return true;
	}
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		keepState("LIVE");
		liveSet.applyAsk(s, index, modTable());
		char msg[48];
		liveSet.askText(s, modTable(), s < core::kLiveSlots ? param(pA(selected, s)).shortName : "", msg, sizeof(msg));
		guide.say("%s", msg);
	}

	// --- Device: the eight tabs (core/Tabs.hpp) ------------------------------------------
	/// SOURCE has 2 + the native pages of the selected layer's engine past the
	/// macros; the tab shown stays where it is when they change.
	void rebuildTabs() {
		// (v10) + 4/4 PULSE was FRICHE's only; (lot2012 brume2) BRUME's too (its pulse)
		uint8_t plus = static_cast<uint8_t>(kPlusPulse + 1);
		if (tabs.pages[core::TAB_PLUS] != plus) {
			tabs.pages[core::TAB_PLUS] = plus;
			if (nav.sub[core::TAB_PLUS] >= plus)
				nav.sub[core::TAB_PLUS] = 0;
			tabsKind = -1;
		}
		int kind = engine.layer[selected].want;
		if (kind == tabsKind && selected == tabsLayer)
			return;
		int t = tabs.tabOf(devPage), sub = tabs.subOf(devPage);
		tabsKind = kind;
		tabsLayer = selected;
		tabs.pages[core::TAB_SOURCE] = static_cast<uint8_t>(sourcePages(kind));  // (LOT0412 grille) + MATRIX
		if (nav.sub[core::TAB_SOURCE] >= tabs.pages[core::TAB_SOURCE])
			nav.sub[core::TAB_SOURCE] = 0;
		// Track the appended pages from the end when the layer's engine changes.
		auto resizeTab = [&](int tab, int original, int added) {
			const int before = tabs.pages[tab] - added;
			auto remap = [&](int at) {
				if (before > 0 && at >= before)
					return original + at - before;
				return at < original ? at : 0;
			};
			nav.sub[tab] = static_cast<uint8_t>(remap(nav.sub[tab]));
			if (t == tab)
				sub = remap(sub);
			tabs.pages[tab] = static_cast<uint8_t>(original + added);
		};
		resizeTab(core::TAB_FILTRE, filterPages(kind) + 1, 2);
		resizeTab(core::TAB_AMPLI, 1 + envPages(kind), 1);
		devPage = t >= 0 ? tabs.page(t, sub) : 0;
		nav.show(tabs, devPage);
	}
	/// Core's Device button (Instrument::ownDevicePage): 0 = the pages close, a
	/// flat page, or 0xFF Device (the next sub-page of the tab, or the tab shown
	/// last), 0xFE Shift + Device, 0xFD Add Effect (the FX tab).
	/// (ultime v2) Add Effect on FX 6/6 SEND/DUCK: the insert of the channel of
	/// Push Core BRUME is heard on (1 INSERT, 2 with Shift INSERT 2); the module
	/// takes it (Instrument::askChannelInsert) and sets it back to 0.
	int channelInsertWant = 0;
	void devicePage(int q) {
		if (q == 0xFD && fxSub() == kFxSendDuck) {
			channelInsertWant = shift ? 2 : 1;
			guide.say("CORE INSERT%s  Volume = back", shift ? " 2" : "");
			return;
		}
		rebuildTabs();
		liveDevice(q);
		if (q == 0xFF || q == 0xFE)
			q = nav.next(tabs, q == 0xFE);
		else if (q == 0xFD)  // (lot 0812C, gestes, E6) Add Effect: the selected layer's insert, always (as FORET), even empty
			q = tabs.page(core::TAB_FX, kFxLayerInsert);
		q = clampi(q, 0, tabs.total());
		nav.show(tabs, q);
		devPage = q;
	}
	void tabPress(int tab) {
		if (nav.press(tabs, tab))
			devicePage(nav.shown);
	}
	/// What encoder `enc` of page `page` turns for the selected layer: a Rack id,
	/// kNativeBase + layer * 100 + index, or -1.
	// Keep the panel's original pages. Push adds ENV + DRIVE, FOLD, then volume on AMP.
	int shapePage(int page) const {
		const int tab = tabs.tabOf(page);
		if (tab == core::TAB_FILTRE)
			return std::max(0, tabs.subOf(page) - tabs.pages[tab] + 3);
		return tab == core::TAB_AMPLI && tabs.subOf(page) == tabs.pages[tab] - 1 ? 3 : 0;
	}
	int panelPage() const {
		const core::TabSet panel = tabsFor(engine.layer[selected].want, friche);
		return shapePage(devPage) > 0 ? panel.page(core::TAB_FILTRE) : panel.page(tabs.tabOf(devPage), tabs.subOf(devPage));
	}
	int slotOf(int page, int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		const int shape = shapePage(page);
		if (shape > 0) {
			const int i = shape == 1 ? pushshape::filter[enc] : shape == 2 ? pushshape::fold[enc]
			            : enc == 0 ? core::shape::SH_DEC : enc == 1 ? core::shape::SH_SUS : -1;
			return i < 0 ? -1 : core::shape::refOf(kSurfBase + kSurfShape0, selected, i);
		}
		return slotAt(tabs, page, enc, selected, engine.layer[selected].want);
	}

#ifdef PUSHRACK_APP
	// --- ALL SCENES (core/AllScenes.hpp): the settings of an atmosphere's sound -----------------
	Atmos allKept, allLive;
	core::AllMark allMark;
	/// What plays, the engine a layer is about to take (the audio thread changes it at its next pass) as taken.
	void allFill(Atmos& a) const {
		engine.nowInto(a);
		for (int l = 0; l < kLayers; l++) {
			const int kind = clampi(static_cast<int>(std::lround(engine.knob[pB(l, B_ENGINE)])), 0, K_COUNT - 1);
			if (engine.morph.active || kind == engine.layer[l].want || !engine.mayTake(l, kind))
				continue;
			a.param[pB(l, B_ENGINE)] = static_cast<float>(kind);
			std::memcpy(a.native[l], engine.native[l][kind], sizeof(a.native[l]));
		}
	}
	void allTake() {
		allMark.still = 1e-4f;
		allFill(allKept);
	}
	const Atmos& allNow() {
		allFill(allLive);
		return allLive;
	}
	int allScene() const { return engine.current; }
	void allCapture(State& s) const { capture(s); }
	float* allAt(int i) { return i >= 0 && i < kParamCount ? &allKept.param[i] : nullptr; }
	template <class F>
	void allEach(F f) {
		for (int i = 0; i < kScenes; i++)
			if (engine.scene[i].used) {
				if (!((engine.handKept >> i) & 1u)) {  // the hand's copy first, as AUTO STORE
					engine.hand[i] = engine.scene[i];
					engine.handKept = engine.handKept | (1u << i);
				}
				f(engine.scene[i]);
			}
	}
	/// Not the notes held, the mutes, the chord nor FRICHE's pulse. An engine's own controls: the scenes where the layer plays it.
	template <class M>
	static void allVisit(M& m) {
		auto one = [](auto& q, int i) {
			const ParamDef& d = brume::param(i);
			if (d.atmos)
				q.set([i](auto& s) -> auto& { return s.param[i]; }, d.min, d.max, d.kind == core::DEV_SWITCH);
		};
		for (int i = 0; i < kParamCount; i++) {
			bool own = false;
			for (int l = 0; l < kLayers; l++)
				own = own || i == pB(l, B_ENGINE) || i == pB(l, B_MUTE);
			if (!own)
				one(m, i);
		}
		for (int l = 0; l < kLayers; l++) {
			const int e = pB(l, B_ENGINE);
			m.family([e](auto& s) -> auto& { return s.param[e]; }, [&](auto& q) {
				const NativeTable& t = nativeTable(clampi(static_cast<int>(std::lround(q.now.param[e])), 0, K_COUNT - 1));
				for (int k = 0; k < kNativeMax; k++) {
					const bool in = k < t.count;
					q.set([l, k](auto& s) -> auto& { return s.native[l][k]; }, in ? t.defs[k].min : 0.f, in ? t.defs[k].max : 0.f,
					      !in || t.defs[k].kind == core::DEV_SWITCH);
				}
			});
			m.set([l](auto& s) -> auto& { return s.filt.model[l]; }, 0.f, 0.f, true);
			m.set([l](auto& s) -> auto& { return s.filt.reso[l]; }, 0.f, 1.f);
			m.set([l](auto& s) -> auto& { return s.filt.xfm[l]; }, 0.f, 1.f);
			m.set([l](auto& s) -> auto& { return s.filt.env[l]; }, -1.f, 1.f);
			for (int i : kLayerShape)  // (29/12)
				m.set([l, i](auto& s) -> auto& { return s.filt.shape[l].v[i]; }, core::shape::kDefs[i].min, core::shape::kDefs[i].max, core::shape::isSwitch(i));
			core::allInsert(m, [l](auto& s) -> auto& { return s.layerIns[l]; });
		}
		core::allInsert(m, [](auto& s) -> auto& { return s.ins; });
	}
#endif
	// --- undo: sixteen levels, Shift + Undo = redo (core::UndoStack) --------------------
	void capture(State& s) const {
		std::memcpy(s.knob, engine.knob, sizeof(s.knob));
		std::memcpy(s.native, engine.native, sizeof(s.native));
		for (int l = 0; l < kLayers; l++) {
			s.notes[l] = engine.notesOf(l);
			for (int r = 0; r < kRows; r++)
				s.key[l][r] = engine.voice[l][r].on ? engine.voice[l][r].key : 0;
			s.solo[l] = engine.solo[l];
		}
		s.degree = engine.degree;
		for (int i = 0; i < kScenes; i++)
			s.scene[i] = engine.scene[i];
		s.current = engine.current;
		std::memcpy(s.ext, engine.ext, sizeof(s.ext));
		s.absorb = engine.absorb;
		s.mod = mod.a;
		s.ins = engine.ins.s;
		s.live = liveSet.a;
		for (int l = 0; l < kLayers; l++)
			s.layerIns[l] = engine.layerIns[l].s;
		std::memcpy(s.voyLock, engine.voyLock, sizeof(s.voyLock));
		s.autoStore = engine.autoStore;
		s.detail = engine.detail;
		s.gen = genSet;
		s.anchor = anchor;
		s.mutated = mutated;
		s.chain.copyFrom(chain);
		for (int i = 0; i < kScenes; i++)
			s.hand[i] = engine.hand[i];
		s.handKept = engine.handKept;
		s.coreFx = engine.coreFx;  // (2026-11-05)
		s.fin = engine.fin;  // (FINAL)
		s.pulse = engine.pulse;  // (v2 FRICHE)
		s.filt = engine.filt;  // (lot2012 filtres)
		s.morph = engine.morph;
		s.chordMode = engine.chordMode;
	}
	void apply(const State& s) {
		engine.morph.active = false;
		std::memcpy(engine.knob, s.knob, sizeof(s.knob));
		std::memcpy(engine.native, s.native, sizeof(s.native));
		for (int i = 0; i < kScenes; i++)
			engine.scene[i] = s.scene[i];
		for (int l = 0; l < kLayers; l++) {
			engine.setNotes(l, s.notes[l], 1.f, 1.f, s.key[l]);
			engine.solo[l] = s.solo[l];
		}
		engine.current = s.current;
		engine.degree = s.degree;
		std::memcpy(engine.ext, s.ext, sizeof(s.ext));
		engine.coreFx = s.coreFx;  // (2026-11-05)
		engine.fin = s.fin;  // (FINAL)
		engine.pulse = s.pulse;  // (v2 FRICHE)
		engine.chordMode = s.chordMode;
		engine.morph.pulsePending = false;
		engine.filt = s.filt;  // (lot2012 filtres)
		engine.morph.filtPending = false;
		engine.absorb = s.absorb;
		mod.a = s.mod;
		engine.ins.s = s.ins;
		liveSet.a = s.live;
		engine.morph.insPending = false;
		queued = -1;
		for (int l = 0; l < kLayers; l++)
			engine.layerIns[l].s = s.layerIns[l];
		engine.morph.layerInsPending = false;
		for (bool& g : engine.morph.doseGlide)
			g = false;
		if (s.morph.active)  // (corrlis) kept during a morph: it goes on from there (not stopped half way)
			engine.morph = s.morph;
		std::memcpy(engine.voyLock, s.voyLock, sizeof(s.voyLock));
		engine.autoStore = s.autoStore;
		engine.detail = s.detail;
		genSet = s.gen;
		anchor = s.anchor;
		mutated = s.mutated;
		anchorSerial = engine.sceneSerial;
		chain.copyFrom(s.chain);
		for (int i = 0; i < kScenes; i++)
			engine.hand[i] = s.hand[i];
		engine.handKept = s.handKept;
	}
	/// (2026-11-03) An entry of Undo is a change of the material: the next
	/// MUTATE takes a new anchor (but for MUTATE's own entries).
	void edited() {
		if (!inMutate)
			mutated = false;
	}
	void keepState(const char* what) {
		edited();
		genTrim.stop();  // (r2) anything kept in Undo after a GEN: the level stays as it is
		if (State* s = undo.keep("%s", what))
			capture(*s);
	}
	void keepF(const char* fmt, const char* s) {  // (patterns32) "atmosphere B3 cleared"
		edited();
		genTrim.stop();
		if (State* st = undo.keep(fmt, s))
			capture(*st);
	}
	void keepF(const char* fmt, int n) {
		edited();
		genTrim.stop();
		if (State* s = undo.keep(fmt, n))
			capture(*s);
	}
	/// A control that is no part of the material (GEN's settings, AUTO STORE,
	/// MORPH, the master, the breath): turning it keeps MUTATE's anchor (the
	/// amount turned between two presses of New does not move it).
	static bool materialFree(int id) {
		return (id >= kSurfBase + S_AUTOSTORE && id < kSurfBase + S_COUNT && !isPulseCtl(id - kSurfBase) && !isFiltCtl(id - kSurfBase)) || id == pG(G_MORPH) || id == pG(G_MASTER) ||
		       id == pG(G_BREATH);
	}
	// --- (lot 0412 rares2) SOURCE:MATRIX, the Xpander's matrix in full ------------------------
	// Encoder 1 the view (MATRIX, LFO, ENV, RAMP), 2 which slot (1-20), LFO,
	// ENV (1-5) or RAMP (1-4), 3-7 its settings (xpander::turnNative): MATRIX
	// 3 Source 4 Dest 5 Amount (6 shows the slots used); LFO 3 Shape 4 Rate
	// 5 Delay 6 Sync; ENV 3 Delay 4 Attack 5 Decay 6 Sustain 7 Release; RAMP
	// 3 Time, 6-7 the lag's input and time. Not saved (the page's place).
	int xpmView = 0, xpmItem = 0;
	bool xpmPage() const {
		return devPage > 0 && tabs.tabOf(devPage) == core::TAB_SOURCE && engine.layer[selected].want == K_XPANDER &&
		       tabs.subOf(devPage) == 1 + nativePages(K_XPANDER);
	}
	void xpmEncoder(int i, int delta) {
		if (delta == 0)
			return;
		const int dir = delta > 0 ? 1 : -1;
		namespace xm = racine::xpm;
		if (i == 0) {
			xpmView = clampi(xpmView + dir, 0, xm::V_COUNT - 1);
			xpmItem = clampi(xpmItem, 0, xm::itemsOf(xpmView) - 1);
			guide.say("MATRIX: %s", xm::kViewNames[xpmView]);
			return;
		}
		if (i == 1) {
			xpmItem = clampi(xpmItem + dir, 0, xm::itemsOf(xpmView) - 1);
			return;
		}
		const int f = xm::fieldAt(xpmView, i);
		if (f < 0)
			return;
		const int l = selected;
		keepGesture(1000 + kNativeBase + l * 100 + 99, "MATRIX");
		int n = xpander::turnNative(engine.native[l][K_XPANDER], f, xm::fieldIsGlobal(f) ? 0 : xpmItem, delta, shift);
		if (n >= 0)
			engine.handMovedNative(l, n);
	}
	void xpmDraw(core::Canvas& cv) const {
		namespace xm = racine::xpm;
		const float* n = engine.native[selected][K_XPANDER];
		char buf[24];
		cv.setColumn(1, 0, "View");
		cv.setColumn(2, 0, xm::kViewNames[clampi(xpmView, 0, xm::V_COUNT - 1)]);
		static const char* kItem[xm::V_COUNT] = {"Slot", "LFO", "ENV", "Ramp"};
		cv.setColumn(1, 1, kItem[clampi(xpmView, 0, xm::V_COUNT - 1)]);
		std::snprintf(buf, sizeof(buf), "%d/%d", xpmItem + 1, xm::itemsOf(xpmView));
		cv.setColumn(2, 1, buf);
		for (int e = 2; e < push::kEncoders; e++) {
			const int f = xm::fieldAt(xpmView, e);
			if (f < 0) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
				continue;
			}
			cv.setColumn(1, e, xm::kFieldNames[f]);
			xpander::fieldTextNative(n, f, xm::fieldIsGlobal(f) ? 0 : xpmItem, buf, sizeof(buf));
			buf[push::kDisplayColumnWidth] = 0;
			cv.setColumn(2, e, buf);
		}
		if (xpmView == xm::V_MATRIX) {
			cv.setColumn(1, 5, "Used");
			std::snprintf(buf, sizeof(buf), "%d/20", xpander::slotsUsedNative(n));
			cv.setColumn(2, 5, buf);
		}
	}
	void keepGesture(int id, const char* what) {
		// (the encoders' gestures are 1000 + the control)
		if (!materialFree(id - 1000))
			edited();
		if (State* s = undo.keepGesture(id, "%s", what))
			capture(*s);
	}
	/// Undo, or with Shift Redo: "UNDO 3/16 : atmosphere 2 recalled".
	void undoPress(bool redo = false) {
		// (r4, live) Undo while a GEN / MUTATE waits for the bar: that one goes, nothing
		// else (it used to take back the gesture before it, then land anyway).
		if (!redo && pendWhat != PEND_NONE) {
			pendWhat = PEND_NONE;
			tgAsk = -1;  // (lot2012 retourC) the rack's target goes with its GEN
			guide.say("WAITING CANCELLED");
			return;
		}
		char msg[64];
		capture(scratch);
		bool ok = redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg));
		if (ok) {  // (corrlis) nothing to undo (a patch just opened): the level goes on
			genTrim.stop();  // (r2)
			bool heard[kLayers][kRows];
			for (int l = 0; l < kLayers; ++l)
				for (int r = 0; r < kRows; ++r)
					heard[l][r] = engine.voice[l][r].on && !engine.voice[l][r].parked;
			apply(scratch);
			// The clock stopped: the notes that come back wait for Play. A note played now goes on.
			if (!running)
				for (int l = 0; l < kLayers; ++l)
					for (int r = 0; r < kRows; ++r)
						if (engine.voice[l][r].on && !heard[l][r])
							engine.voice[l][r].parked = true;
		}
		guide.say("%s", msg);
	}

	// --- the scenes -------------------------------------------------------------------
	/// What a tap on scene button s does (and Session's pad): on the next bar
	/// while the clock runs, at once when it is stopped.
	void blankScene(int s) {
		if (s < 0 || s >= kScenes || engine.scene[s].used) return;
		keepState("New atmosphere");
		auto& sc = engine.scene[s];
		engine.snapshot(sc);
		std::snprintf(sc.name, sizeof(sc.name), "%s", session::sceneTag(s));
		for (auto& notes : sc.notes) notes = 0;
		tidyKeys(sc);
		sc.pulse = {};
	}
	void askScene(int s, bool now) {
		if (s < 0 || s >= kScenes)
			return;
		if (!engine.scene[s].used) {
			guide.say(holdStores(s) ? "ATMOS %s empty: hold to store" : "ATMOS %s empty", session::sceneTag(s));
			return;
		}
		if (running && !now) {
			queued = s;
			return;
		}
		launch(s);
	}
	// --- silent (2026-11-02): a scene of Session says "nothing" ---------------------
	// The layers fade out (BrumeEngine: kRestSeconds), the space rings out; an
	// atmosphere called (or an empty one asked by Session) fades them back in,
	// on Core's next bar while it runs.
	bool wakeOnBar = false;
	void rest() {
		wakeOnBar = false;
		queued = -1;
		if (engine.resting)
			return;
		engine.resting = true;
		guide.say("BRUME: fading out (scene = back)");
	}
	void wake() {
		wakeOnBar = false;
		engine.resting = false;
	}
	// --- (FINAL) TAILS, FILL -----------------------------------------------------------------
	/// TAILS (Delete + Repeat, the panel's TAILS): the echo, the reverb and its
	/// shimmer emptied in 30 ms (ORAGE's TAILS for its own spaces: the same word).
	void tailsCut() {
		engine.space.cutTails();
		// (fusion: fix-espace / fix-core) the inserts' tails too, the master's and each layer's.
		engine.ins.flush();
		for (core::Insert& li : engine.layerIns)
			li.flush();
		guide.say("TAILS: the space emptied");
	}
	/// FILL: Shift + Accent held here, or the rack FILL of Session (onRackFill).
	bool fillHeld = false, rackFill = false;
	void fillUpdate() {
		bool on = fillHeld || rackFill;
		if (on && !engine.fillOn)
			guide.say("FILL: breath, motion, space open");
		engine.fillOn = on;
	}
	void rackFillOn(bool on) {
		rackFill = on;
		fillUpdate();
	}
	/// Session's pattern s: the scene button's rule; silent, an empty
	/// atmosphere still ends the silence (as it was).
	void sessionScene(int s) {
		if (s < 0 || s >= kScenes)
			return;
		if (!engine.resting || engine.scene[s].used) {
			askScene(s, false);
			return;
		}
		if (running)
			wakeOnBar = true;
		else
			wake();
	}
	/// Atmosphere s now (Undo takes the recall back).
	void launch(int s, bool kept = true) {
		queued = -1;
		if (s >= 0 && s < kScenes && engine.resting)
			wake();  // a scene ends a silence (an empty one too: as it was)
		if (s < 0 || s >= kScenes || !engine.scene[s].used)
			return;
		xfFollow();
		if (kept)
			keepF("atmosphere %s recalled", session::sceneTag(s));
		previous = engine.current;
		engine.goScene(s, engine.morphSeconds());
		chain.start(s);  // (2026-11-04) its bars counted from here
		guide.say("ATMOS %s %s", session::sceneTag(s), engine.scene[s].name);
	}
	void onTick(int64_t tick) {
		xfFollow();
		engine.syncBeat(tick);  // (v2 FRICHE) the engines that pulse and the gates on Core's clock
		if (wakeOnBar && core::meter::isBarLine(tick))
			wake();
		chainBar(tick);  // (2026-11-04) not while a scene waits: that one wins below
		if (queued >= 0 && core::meter::isBarLine(tick))
			launch(queued);
		if (pendingGen() && core::meter::isBarLine(tick))  // (ultime) GEN / MUTATE on the bar
			firePending();
	}
	// --- (2026-11-05) the live rules of the atmospheres --------------------------------------
	/// Atmosphere `s` from its start, now: as it was called (the edits since
	/// dropped: AUTO STORE does not keep them), glided over MORPH, its chain
	/// counted from here. `what`: the entry of Undo.
	void restartScene(int s) {
		if (s < 0 || s >= kScenes || !engine.scene[s].used)
			return;
		keepF("atmosphere %s from its start", session::sceneTag(s));
		queued = -1;
		if (engine.resting)
			wake();
		if (engine.current == s)
			engine.current = -1;  // what plays is not kept into it (AUTO STORE)
		previous = engine.current;
		engine.goScene(s, engine.morphSeconds());
		chain.start(s);
	}
	/// Select + scene (and Session's): the atmosphere as stored by hand, what
	/// AUTO STORE kept since dropped, now. One entry of Undo.
	bool reloadScene(int s) {
		if (s < 0 || s >= kScenes || !engine.scene[s].used) {
			if (s >= 0 && s < kScenes)
				guide.say("%s is empty", session::sceneTag(s));
			return false;
		}
		bool kept = (engine.handKept >> s) & 1u;
		keepF("atmosphere %s reloaded", session::sceneTag(s));
		if (kept) {
			engine.scene[s] = engine.hand[s];
			engine.handDrop(s);
		}
		queued = -1;
		if (engine.resting)
			wake();
		if (engine.current == s)
			engine.current = -1;
		previous = engine.current;
		engine.goScene(s, engine.morphSeconds());
		chain.start(s);
		guide.say("%s RELOADED%s", session::sceneTag(s), kept ? "" : " (as stored)");
		return true;
	}
	/// The atmosphere held whose chain the encoders turn, -1 = none.
	int heldScene() const {
		for (int j = 0; j < kScenes; j++)
			if (sceneDown[j] && (!sceneTaken[j] || sceneTurned[j]))
				return j;
		return -1;
	}
	/// A scene held + encoder 1 / 2: Next / Bars of its chain; the button then
	/// neither recalls nor stores (a store its hold made is given back).
	void heldSceneTurn(int s, int enc, int delta) {
		if (enc < 0 || enc > 1 || delta == 0)
			return;
		if (!sceneTurned[s]) {
			if (sceneStored[s] && storeWasScene == s) {
				engine.scene[s] = storeWas;
				engine.current = storeWasCurrent;
				if (storeWasKept)  // (corr3) Select + scene finds it again
					engine.handKept = engine.handKept | (1u << s);
			}
			storeWasScene = -1;
			sceneTurned[s] = sceneTaken[s] = true;
		}
		keepGesture(1000 + kSurfBase + (enc == 0 ? S_CHNEXT : S_CHBARS), "chain");
		int next = chain.next(s), times = chain.times(s);
		if (enc == 0)
			next = clampi(next + 1 + (delta > 0 ? 1 : -1), 0, kScenes) - 1;
		else
			times += delta;
		chain.set(s, next, times, core::kChainBarsMax);
		chainSay(s);
	}
	/// Delete + scene: cleared.
	void clearScene(int s) {
		if (s < 0 || s >= kScenes || !engine.scene[s].used)
			return;
		keepF("atmosphere %s cleared", session::sceneTag(s));
		engine.handDrop(s);  // (2026-11-05)
		engine.scene[s].used = false;
		chain.unlink(s);  // (2026-11-04) it chains to nothing any more
		if (engine.current == s)
			engine.current = -1;
		guide.say("ATMOS %s cleared", session::sceneTag(s));
	}
	/// Duplicate + scene: the atmosphere that plays (or the drone as it is) copied there.
	/// (lot 0812F finitions) Duplicate + scene + another scene on Session: scene
	/// `from` copied into `to` as it is stored, one entry of Undo.
	void copySceneFrom(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes || from == to)
			return;
		keepF("atmosphere copied to %d", to + 1);
		engine.handDrop(to);  // a copy is stored by hand (as copyScene)
		engine.scene[to] = engine.scene[from];
		chain.link[to] = chain.link[from];
		guide.say("ATMOS %s: a copy of %s", session::sceneTag(to), session::sceneTag(from));
	}
	void copyScene(int s) {
		if (s < 0 || s >= kScenes)
			return;
		keepF("atmosphere copied to %d", s + 1);
		engine.handDrop(s);  // (2026-11-05) a copy is stored by hand
		if (engine.current >= 0 && engine.current != s) {
			engine.scene[s] = engine.scene[engine.current];
			engine.nowInto(engine.scene[s]);  // (corr3) as it plays, the hand's changes with it
			chain.link[s] = chain.link[engine.current];  // (2026-11-04) its chain too
		}
		else
			engine.snapshot(engine.scene[s]);
		guide.say("ATMOS %s: a copy of %s", session::sceneTag(s), engine.current >= 0 ? engine.scene[engine.current].name : "the drone");
	}
	/// (2026-12-01, core/SceneHold.hpp) Atmosphere `s` is stored (its hand copy
	/// goes with it), or a chain starts there. Edited = the atmosphere that plays (engine.current, -1 none).
	bool sceneFilled(int s) const { return engine.scene[s].used || chain.chained(s); }
	bool holdStores(int s) const { return core::sceneHoldStores(s == engine.current, sceneFilled(s)); }
	/// A scene button (or the panel's cell) held: stored, unless that scene is
	/// another one that holds something (nothing changes then).
	void holdScene(int s) {
		if (holdStores(s))
			storeScene(s);
		else
			guide.say("%s", core::SceneFullText(s).text);
	}
	void storeScene(int s) {
		keepF("atmosphere %s stored", session::sceneTag(s));
		engine.store(s);
		guide.say("ATMOS %s stored (%s)", session::sceneTag(s), engine.scene[s].name);
	}

	// --- events ---------------------------------------------------------------------
	void onEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		xfFollow();
		guide.onEvent(e, shift);
		switch (e.type) {
			case T::PadDown:
				if (cvPage() && e.row == core::kModPadRow)
					modPadDown(e.col);  // CV IN / CV OUT: row 8 = LEARN
				else
					padDown(e.row, e.col, e.value);
				break;
			case T::PadUp:
				if (e.row == 7 && e.col == voyHeld)
					voyHeld = -1;
				if (!(cvPage() && e.row == core::kModPadRow))
					padUp(e.row, e.col);
				break;
			case T::PadPressure: {
				int i = e.row * push::kPadCols + e.col;
				if (fieldPad(e.row) && padHeld[i]) {
					float p = e.value / 127.f;
					padPress[i] = std::fmax(padPress[i], p);
					padPressureTo(i, p);
				}
				break;
			}
			case T::ChannelPressure: channelPressure(e.value / 127.f); break;
			case T::LowerButton:
				if (e.down)
					lower(e.index);
				break;
			case T::SceneButton: {
				// (patterns32) Button b = atmosphere b of the rack's page shown (B3 on page B).
				const int b = static_cast<int>(e.index);
				int s = session::buttonPattern(b);
				if (!e.down)
					for (int j = 0; j < kScenes; j++)
						if (sceneDown[j] && session::rowOfScene(j) == b)
							s = j;  // the atmosphere it was pressed on (the page may have moved)
				sceneButton(s, e.down);
				break;
			}
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					break;
				// (2026-11-05) A scene held: encoder 1 = Next, 2 = Bars of its chain.
				if (heldScene() >= 0 && !accentHeld) {
					heldSceneTurn(heldScene(), i, e.delta);
					break;
				}
				if (accentHeld)
					accentTurned = true;
				if (cvPage() && !accentHeld) {
					modEncoder(i, e.delta);
					break;
				}
				if (matrixPage() && !accentHeld) {  // (LOT0412 grille) the MATRIX's eight
					matrixEncoder(i, e.delta);
					break;
				}
				// (2026-11-03) Clip, a step of the voyage held: the encoders lock
				// (a tab's controls with Device, else the selected layer's eight).
				if (mode == MODE_TIME && voyHeld >= 0 && !accentHeld) {
					int lid = insPage() ? (i == 1 ? kSurfBase + (layerInsPage() ? S_LDOSE0 + selected : S_INSDOSE) : -1)
					                    : devPage > 0 ? slotOf(devPage, i) : pA(selected, i);
					if (insPage() && i != 1 && insModRefOfEncoder(i) >= 0)
						lid = modResolve(insModRefOfEncoder(i));  // (r2, D9) encoders 4-8: the main settings lock too
					if (lid >= 0)
						voyLockTurn(voyHeld, lid, e.delta, shift, i);
					break;
				}
				if (insPage() && !accentHeld) {
					// MIX (encoder 2) is the dose: LIVE LEARN and LEARN take it.
					int dose = kSurfBase + (layerInsPage() ? S_LDOSE0 + selected : S_INSDOSE);
					if (i == 1 && insSub() == 0 && liveSet.learning >= 0 && liveLearn(dose))
						break;
					if (i == 1 && insSub() == 0 && mod.learning >= 0 && mod.learnWants(modTable(), dose)) {
						keepModSlot(mod.learning);
						mod.learnTurn(modTable(), dose);
						char msg[48];
						mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
						guide.say("%s", msg);
						break;
					}
					// (ultime v2) Encoders 4-8 (the main settings): LIVE LEARN and LEARN take them too.
					int iref = insModRefOfEncoder(i);
					if (iref >= 0 && liveSet.learning >= 0 && liveLearn(iref))
						break;
					if (iref >= 0 && mod.learning >= 0 && mod.learnWants(modTable(), iref)) {
						keepModSlot(mod.learning);
						mod.learnTurn(modTable(), iref);
						char msg[48];
						mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
						guide.say("%s", msg);
						break;
					}
					insertEncoder(i, e.delta);
					break;
				}
				if (gateActive()) {  // (v2 FRICHE) the GATE view's eight
					gateEncoder(i, e.delta);
					break;
				}
				// (v2 FRICHE) PLAY, a LIVE encoder on a control of the surface (FRICHE's
				// macros, a dose, a send): that control (it has no Rack param).
				if (livePage() && !shift && !cvPage() && isSurf(liveParam(i)) && liveSet.learning < 0 && mod.learning < 0) {
					keepGesture(1000 + liveParam(i), nameOf(liveParam(i)));
					turn(liveParam(i), e.delta, false);
					break;
				}
				// (ultime v2) PLAY, a LIVE encoder given a setting of an insert: that setting.
				if (livePage() && !shift && !cvPage() && isInsMod(liveParam(i))) {
					keepGesture(1000 + liveParam(i), "insert setting");
					turn(liveParam(i), e.delta, false);
					break;
				}
				if (xpmPage() && !accentHeld) {  // (lot 0412 rares2) the Xpander's matrix
					xpmEncoder(i, e.delta);
					break;
				}
				int id = encoderParam(i);
				if (devPage > 0 && !accentHeld)
					id = slotOf(devPage, i);
				else if (mode == MODE_TIME && clipFocus && voyHeld < 0 && !accentHeld && !cvPage())
					id = moveParam(modSel, i);  // (FINAL) Sync, encoder 7
				if (id < 0)
					break;
				// A finger on a LIVE encoder + Device: the control turned takes its place.
				if (liveSet.learning >= 0 && devPage > 0 && !accentHeld && liveLearn(refOfSlot(id)))
					break;
				// A LEARN pad tapped (CV IN / CV OUT): the first control turned, in
				// any tab, is the target (its value does not move).
				int lref = refOfSlot(id);
				if (mod.gesture() && modTable().findRef(modResolve(lref)) >= 0)  // (2026-11-05) the gesture: that layer's
					lref = modResolve(lref);
				if (mod.learning >= 0 && mod.learnWants(modTable(), lref)) {
					keepModSlot(mod.learning);
					mod.learnTurn(modTable(), lref);
					char msg[48];
					mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
					guide.say("%s", msg);
					break;
				}
				if (isSurf(id) && isClipCtl(id - kSurfBase)) {
					clipCtlTurn(id - kSurfBase, e.delta);  // (2026-11-04) PAS 4/4 CLIP: the row's own Undo
					break;
				}
				keepGesture(1000 + id, id < kParamCount ? param(id).shortName : "control");
				turn(id, e.delta, shift && (devPage > 0 || mode == MODE_TIME));
				if (mode == MODE_FIELD && !shift && devPage == 0 && !accentHeld && !liveSet.assigned(i))
					consoleCtl = i;
				break;
			}
			case T::EncoderTouch: {
				int i = static_cast<int>(e.encoder);
				if (i < push::kEncoders) {
					liveTouch(i, e.down);
					touched = e.down ? i : (touched == i ? -1 : touched);
					if (e.down && mode == MODE_FIELD && devPage == 0 && !shift && !liveSet.assigned(i))
						consoleCtl = i;
					if (!e.down)
						undo.endGesture(-1);
				}
				break;
			}
			case T::StripTouch: stripTouched = e.down; break;
			case T::Strip:
				// The strip reports its rest position when the finger leaves: not a gesture.
				if (stripTouched && std::fabs(e.strip - stripRest) > 1e-4f)
					k(pG(G_BREATH)) = clamp01(e.strip);
				break;
			case T::Button: button(e.button, e.down); break;
			default: break;
		}
	}

	/// A row of pads that is the field: all of it in Note, rows 4-1 in Clip.
	/// (v2 FRICHE) Not in the GATE view (the pads are its steps).
	bool fieldPad(int row) const { return !matrixPage() && ((mode == MODE_FIELD && !gateShown()) || (mode == MODE_TIME && row < 4)); }  // (LOT0412 grille) not on the MATRIX

	// --- (v2 FRICHE) THE GATE VIEW: Note again (Note pressed in Note) ------------------------
	// The pads: a row a layer (row 8 = layer 1 ... row 1 = layer 8), a column
	// a step of its gate (steps 1-8, or 9-16: the Octave buttons); lit = the
	// gate opens there, white = the step that plays. A tap = the step on /
	// off (a layer with no gate yet gets one); Delete + a pad = the layer's
	// gate emptied; Duplicate + a pad = its gate on every layer that plays.
	// The encoders: ROLL, the selected layer's DIV, GATE and FILT, MOTION,
	// GRIT, the page, FILL (a euclidean gate of n steps for the layer).
	bool gateView = false;
	int gatePage = 0;  // 0: steps 1-8, 1: steps 9-16
	bool gateActive() const { return gateShown() && !accentHeld; }  // the encoders: Accent held = ABSORB's
	/// (lot 0812C, gestes, E7) The GATE view on the pads: Accent held (ABSORB on
	/// encoders 1-2) no longer hides it (a pad posed a note instead of a step).
	/// (lot2012 brume2) BRUME has it too (Note from KEYS): FRICHE's pulse in BRUME.
	bool gateShown() const { return gateView && mode == MODE_FIELD && devPage == 0 && !cvPage(); }
	static int gateLayerOfRow(int row) { return kLayers - 1 - row; }

	// --- (2026-12-01) THE KEYS VIEW (BRUME): Note again ------------------------------------
	// The pads: a keyboard in key for the selected layer (In / Out = another
	// layer, Octave -/+ its octave). The bottom left pad is its root, a pad to
	// the right one step of the scale, a row up three. The same notes as the
	// field (eight a layer, latched, the pressure, the velocity): a tap on one
	// that sounds takes it away, Delete + it too. A note chosen here is a step
	// of the scale: it follows the key and the mood (Atmos::key).
	bool keysView = false;
	bool keysActive() const { return !friche && keysView && !gateView && mode == MODE_FIELD; }
	// (lot0712) The layout of the keyboard: IN KEY (false, the default: only the
	// notes of the scale, three steps a row) or CHROMATIC (Shift + Note: twelve
	// notes, a fourth a row, those of the scale lit, the others dark and silent:
	// BRUME's notes are steps of the scale). Both saved with the patch ("kview").
	bool keysChroma = false;
	/// The key (step + 1) pad (row, col) plays, 0 = out of the key (CHROMATIC).
	uint8_t keyAt(int row, int col) const {
		if (!keysChroma)
			return keyOfPad(row, col);
		const int k = keyOfOffset(*engine.ctx.scale, chromaOffsetOfPad(row, col));
		return k > 0 && k <= kKeyMax ? static_cast<uint8_t>(k) : 0;
	}
	/// Semitones from C4 of pad (row, col) for the selected layer, in or out of the key.
	int padSemis(int row, int col) const {
		const int l = selected;
		if (!keysChroma)
			return keySemis(*engine.ctx.scale, engine.ctx.root, l, engine.octaveOf(l), keyOfPad(row, col));
		return keySemis(*engine.ctx.scale, engine.ctx.root, l, engine.octaveOf(l), 1) + chromaOffsetOfPad(row, col);
	}
	/// What each pad held plays in the KEYS view (-1: pressed elsewhere): layer * 8 + row.
	int8_t padKey[push::kPadCount] = {};
	struct PadKeyInit {
		explicit PadKeyInit(int8_t* p) {
			for (int i = 0; i < push::kPadCount; i++)
				p[i] = -1;
		}
	} padKeyInit{padKey};
	/// The pitch of a voice in whole semitones (false: a partial, a note from outside).
	bool voiceSemis(int l, int r, int& semis) const {
		const brume::Voice& v = engine.voice[l][r];
		if (v.ext || (!v.key && engine.partials()))
			return false;
		semis = v.key ? keySemis(*engine.ctx.scale, engine.ctx.root, l, engine.octaveOf(l), v.key)
		              : scaleSemis(*engine.ctx.scale, engine.ctx.root, l, engine.octaveOf(l), r);
		return true;
	}
	/// The row of layer `l` that sounds `semis` (`tails`: going out counts too), -1 = none.
	int rowOfSemis(int l, int semis, bool tails) const {
		int found = -1, st = 0;
		for (int r = 0; r < kRows; r++) {
			const brume::Voice& v = engine.voice[l][r];
			if ((v.on || (tails && v.env > 0.f)) && voiceSemis(l, r, st) && st == semis && (found < 0 || v.on))
				found = r;
		}
		return found;
	}
	void keysDown(int row, int col, int velocity) {
		const int i = row * push::kPadCols + col, l = selected;
		const uint8_t key = keyAt(row, col);
		const int semis = padSemis(row, col);
		if (!key) {  // (lot0712) CHROMATIC: a note out of the key plays nothing
			padKey[i] = -2;
			if (!deleteHeld)
				guide.say("%.15s%d: not in the key", theory::noteName(theory::floorMod(semis, 12)), 4 + theory::floorDiv(semis, 12));
			return;
		}
		int r = rowOfSemis(l, semis, false);
		lastColumn = l;
		edited();  // a note by hand: MUTATE's next anchor
		padKey[i] = -2;  // of this view, playing nothing
		if (deleteHeld) {
			if (r >= 0)
				engine.noteOff(l, r);
			return;
		}
		if (engine.resting) {  // as a pad of the field: BRUME comes back
			wake();
			guide.say("BRUME: back (a pad)");
			if (r >= 0 && !engine.voice[l][r].pedal)
				return;
		}
		else {
			char name[32];
			keyName(*engine.ctx.scale, engine.ctx.root, l, engine.octaveOf(l), key, name, sizeof(name));
			guide.say("L%d %s: %s", l + 1, kindName(engine.layer[l].want), name);
		}
		if (r >= 0 && !engine.voice[l][r].pedal) {
			padWasOn[i] = true;
			padKey[i] = static_cast<int8_t>(l * kRows + r);
			return;
		}
		if (r < 0) {  // the same note going out first, else the quietest row that is off
			r = rowOfSemis(l, semis, true);
			for (int k = 0; k < kRows && r < 0; k++)
				if (!engine.voice[l][k].on) {
					r = k;
					for (int m = k + 1; m < kRows; m++)
						if (!engine.voice[l][m].on && engine.voice[l][m].env < engine.voice[l][r].env)
							r = m;
				}
		}
		if (r < 0) {
			guide.say("L%d: 8 notes, take one away", l + 1);
			return;
		}
		padKey[i] = static_cast<int8_t>(l * kRows + r);
		const float vel = clamp01(velocity / 127.f);
		if (engine.extInt(X_VELTO) == VEL_SWELL)
			engine.noteOn(l, r, std::exp2(1.f - 3.f * vel), key);
		else {
			engine.noteOn(l, r, 1.f, key);
			engine.voice[l][r].velGain = 0.35f + 0.65f * vel;
			engine.voice[l][r].force = brume::Engine::forceOf(vel);  // (lot 27)
		}
	}
	/// A pad pressed in the KEYS view let go, whatever the view is now. False: another pad.
	bool keysUp(int i, bool was) {
		const int k = padKey[i];
		if (k == -1)
			return false;
		padKey[i] = -1;
		if (k >= 0) {
			if (was && padWasOn[i] && padFor[i] < kTapSeconds && padPress[i] < kTapPressure) {
				engine.noteOff(k / kRows, k % kRows);
				edited();
			}
			engine.setPressure(k / kRows, k % kRows, 0.f);
		}
		padWasOn[i] = false;
		return true;
	}
	/// The pressure of pad `i` held, to the note it plays.
	void padPressureTo(int i, float p) {
		const int k = padKey[i];
		if (k == -1)
			engine.setPressure(i % push::kPadCols, i / push::kPadCols, p);
		else if (k >= 0)
			engine.setPressure(k / kRows, k % kRows, p);
	}
	/// One pad of the keyboard: its note as it sounds, the roots faint.
	PushColor keysColor(int row, int col) const {
		const int l = selected;
		if (!keyAt(row, col))  // (lot0712) CHROMATIC: out of the key, dark
			return PushColor::Off;
		const int semis = padSemis(row, col);
		const int r = rowOfSemis(l, semis, true);
		if (r >= 0)
			return fieldColor(l, r);
		const bool muted = kv(pB(l, B_MUTE)) > 0.5f || (engine.anySolo() && !engine.solo[l]);
		if (theory::floorMod(semis - engine.ctx.root, 12) == 0) {
			if (muted)
				return PushColor::RedDark;
			// (lot0712) CHROMATIC: the pearl layer's root one step up, above the grey of the key.
			return keysChroma && hueOf(l) == PushColor::White ? PushColor::Grey : shadeOf(l, 0.1f);
		}
		return keysChroma ? PushColor::DarkGrey : PushColor::Off;  // (lot0712) CHROMATIC: the notes of the key
	}
	/// The step that plays for layer `l` (-1: its gate is off).
	int gateStepNow(int l) const {
		if (!engine.pulse.on)
			return -1;
		float sb = indus::divBeats(friche::divOf(engine.pulse, l));
		const friche::Fx& fx = engine.fricheFx;
		if (fx.meter) {  // (lot2012 mesure2) on the bars of the rack's meter (Friche.hpp gateCycle)
			const int c = friche::gateCycle(fx.meter, sb);
			const int k = static_cast<int>(std::floor((static_cast<float>(engine.beat) - static_cast<float>(fx.originBeat)) / sb));
			return ((k % c) + c) % c;
		}
		return static_cast<int>(std::floor(static_cast<float>(engine.beat) / sb)) % friche::kSteps;
	}
	void gateNone(int l) {
		friche::Pulse& p = engine.pulse;
		keepF("L%d gate emptied", l + 1);  // (v10) UNDO n/10 : + it under 34
		p.pat[l] = 0;
		p.gate[l] = 0.f;
		p.acc[l] = 0;  // (corr3) the levels of its steps, its DRIFT
		p.drift[l] = 0.f;
		guide.say("L%d GATE: none", l + 1);
	}
	void gateToAll(int l) {
		friche::Pulse& p = engine.pulse;
		keepF("L%d gate to all", l + 1);
		for (int o = 0; o < kLayers; o++)
			if (o != l && engine.notesOf(o)) {
				p.pat[o] = p.pat[l];
				p.div[o] = p.div[l];
				p.gate[o] = std::fmax(p.gate[o], p.gate[l]);
				p.acc[o] = p.acc[l];  // (corr3) the whole gate
				p.filt[o] = p.filt[l];
				p.drift[o] = p.drift[l];
			}
		guide.say("L%d GATE: to all layers playing", l + 1);
	}
	void gatePad(int row, int col) {
		int l = gateLayerOfRow(row);
		int step = gatePage * 8 + col;
		friche::Pulse& p = engine.pulse;
		selected = l;
		if (deleteHeld)
			return gateNone(l);
		if (duplicateHeld)
			return gateToAll(l);
		if (shift) {  // (lot2012 rosee4) Shift + step: its level (an empty one comes in soft)
			keepF("L%d step level", l + 1);
			edited();
			p.on = true;
			const bool was = (p.pat[l] >> step) & 1;
			p.pat[l] |= static_cast<uint16_t>(1u << step);
			friche::accSet(p, l, step, was ? (friche::accOf(p, l, step) + 1) % friche::kAccLevels : 2);
			if (p.gate[l] <= 0.f)
				p.gate[l] = 1.f;
			guide.say("L%d step %d level %s", l + 1, step + 1, friche::kAccNames[friche::accOf(p, l, step)]);
			return;
		}
		keepF("gate step of layer %d", l + 1);
		edited();
		p.on = true;
		p.pat[l] ^= static_cast<uint16_t>(1u << step);
		if (p.gate[l] <= 0.f) {
			p.gate[l] = 1.f;  // a first step: the gate cuts
			guide.say("L%d GATE on (step %d)", l + 1, step + 1);
		}
		else
			guide.say("L%d step %d %s", l + 1, step + 1, (p.pat[l] >> step) & 1 ? "on" : "off");
	}
	/// What encoder `i` turns in the GATE view (a surface control), -1 none.
	int gateParam(int i) const {
		switch (i) {
			case 0: return kSurfBase + S_FROLL;
			case 1: return kSurfBase + S_FDIV0 + selected;
			case 2: return kSurfBase + S_FGATE0 + selected;
			case 3: return kSurfBase + S_FFILT0 + selected;
			case 4: return kSurfBase + S_FMOTION;
			case 5: return kSurfBase + S_FGRIT;
			default: return -1;  // 7 the page, 8 FILL
		}
	}
	int gateFillAcc = 0;
	// (lot2012 rosee4) FILL's shape last put on each layer (-1 none), while its
	// gate is still that shape; the division the layer had before it.
	int8_t fillShape[kLayers] = {-1, -1, -1, -1, -1, -1, -1, -1};
	int8_t fillDivBefore[kLayers] = {-1, -1, -1, -1, -1, -1, -1, -1};
	int fillShapeOf(int l) const {
		const int s = fillShape[l];
		if (s >= 0 && s < friche::kShapes && engine.pulse.pat[l] == fillPat(friche::kShapeList[s].pat, friche::kShapeList[s].div) && engine.pulse.div[l] == friche::kShapeList[s].div)
			return s;
		return -1;
	}
	// (lot2012 mesure3) FILL's gates in the rack's meter: a gate of 16 read by role over the
	// gate's turn (friche::meterPat), a Euclid of n of 16 over a turn of another division
	// spread over its steps (as GEN's); the count FILL last put (its gate read back).
	int8_t fillCount[kLayers] = {-1, -1, -1, -1, -1, -1, -1, -1};
	uint16_t fillPat(uint16_t pat16, int div) const { return friche::meterPat(pat16, core::meter::id(), div); }
	uint16_t fillEuclid(int n, int l) const {
		const int meter = core::meter::id();
		const int div = friche::divOf(engine.pulse, l);
		const uint16_t e = friche::euclid(n, friche::kSteps, 0);
		if (meter == 0)
			return e;
		const uint16_t m = friche::meterPat(e, meter, div);
		if (m != e || std::fabs(indus::divBeats(div) - 0.25f) < 1e-4f)
			return m;
		const int c = friche::gateCycle(meter, indus::divBeats(div));
		return c >= friche::kSteps ? e : friche::euclid(n > 0 ? std::max(1, static_cast<int>(std::lround(n * c / 16.0))) : 0, c, 0);
	}
	int fillCountOf(int l) const {
		const int n = fillCount[l];
		if (n >= 0 && engine.pulse.pat[l] == fillEuclid(n, l))
			return n;
		return friche::stepsOn(engine.pulse.pat[l]);
	}
	/// DRIFT of layer `l`; `up`: a gate at 0 opens, it is heard at once.
	void driftTo(int l, float to, bool up) {
		friche::Pulse& p = engine.pulse;
		keepGesture(1000 + kSurfBase + S_FEND + 1000 + l, "gate drift");
		p.on = true;
		float& d = p.drift[l];
		d = std::min(1.f, std::max(0.f, to));
		if (d > 0.f && up && p.gate[l] <= 0.f)
			p.gate[l] = 1.f;  // as FILL: heard at once
		guide.say("L%d DRIFT %d%%%s", l + 1, static_cast<int>(std::lround(100.f * d)), d > 0.f ? "" : ": as written");
	}
	/// Where FILL is on layer `l`: 0..16 steps, then the shapes (friche::kShapeList: CLAVE .. TRIP 1/8, their division with them).
	int fillNow(int l) const {
		const int sh = fillShapeOf(l);
		return sh >= 0 ? friche::kSteps + 1 + sh : fillCountOf(l);
	}
	void fillTo(int l, int n) {
		friche::Pulse& p = engine.pulse;
		const int sh = fillShapeOf(l);
		n = clampi(n, 0, friche::kSteps + friche::kShapes);
		keepGesture(1000 + kSurfBase + S_FEND, "gate fill");
		edited();  // (corr3) its number is one of the "free" ones: MUTATE's next anchor all the same
		p.on = true;
		if (n > friche::kSteps) {
			const friche::GateShape& g = friche::kShapeList[n - friche::kSteps - 1];
			if (sh < 0)
				fillDivBefore[l] = p.div[l];  // back under 17: the division of before
			p.div[l] = g.div;
			p.pat[l] = fillPat(g.pat, g.div);  // (lot2012 mesure3) by role in the meter
			fillShape[l] = static_cast<int8_t>(n - friche::kSteps - 1);
			if (p.gate[l] <= 0.f)
				p.gate[l] = 1.f;
			guide.say("L%d FILL %s", l + 1, g.name);
			return;
		}
		if (sh >= 0)
			p.div[l] = fillDivBefore[l];
		fillShape[l] = -1;
		p.pat[l] = fillEuclid(n, l);  // (lot2012 mesure3) in the meter
		fillCount[l] = static_cast<int8_t>(n);
		if (n > 0 && p.gate[l] <= 0.f)
			p.gate[l] = 1.f;
		guide.say("L%d FILL %d/16", l + 1, n);
	}
	void gateEncoder(int i, int delta) {
		if (i == 6) {
			gatePage = delta > 0 ? 1 : 0;
			guide.say("GATE steps %s", gatePage ? "9-16" : "1-8");
			return;
		}
		if (i == 7 && shift) {  // (lot 2512, machines) DRIFT: the gate wanders from turn to turn, home every fourth
			driftTo(selected, std::round(engine.pulse.drift[selected] * 20.f + (delta > 0 ? 1.f : -1.f)) / 20.f, delta > 0);
			return;
		}
		if (i == 7) {
			// FILL: n steps of 16 spread evenly (Euclid), one more or one less a detent.
			fillTo(selected, fillNow(selected) + (delta > 0 ? 1 : -1));
			return;
		}
		int id = gateParam(i);
		if (id < 0)
			return;
		keepGesture(1000 + id, nameOf(id));
		turn(id, delta, shift);
	}
	void gateRender(core::Canvas& cv) const {
		const friche::Pulse& p = engine.pulse;
		for (int row = 0; row < kLayers; row++) {
			int l = gateLayerOfRow(row);
			int now = gateStepNow(l);
			bool cuts = p.gate[l] > 0.f;
			const uint16_t heard = p.drift[l] > 0.f ? engine.fricheFx.ctl[l].heard : p.pat[l];  // (lot 2512, machines) DRIFT
			for (int c = 0; c < 8; c++) {
				int step = gatePage * 8 + c;
				bool on = (p.pat[l] >> step) & 1;
				const float lv = friche::kAccGain[friche::accOf(p, l, step)];  // (lot2012 rosee4) a softer step, dimmer
				PushColor col = on ? shadeOf(l, cuts ? (l == selected ? 0.95f : 0.6f) * (0.4f + 0.6f * lv) : 0.2f) : (l == selected ? PushColor::DarkGrey : PushColor::Off);
				if (cuts && ((heard >> step) & 1) && !on)
					col = shadeOf(l, 0.35f);  // a step that DRIFT moved there
				if (step == now && cuts)
					col = (heard >> step) & 1 ? PushColor::White : PushColor::Grey;
				if (engine.fricheFx.meter && step >= friche::gateCycle(engine.fricheFx.meter, indus::divBeats(friche::divOf(p, l))))
					col = PushColor::Off;  // (lot2012 mesure2) past the gate's turn in the rack's meter
				cv.setPad(row, c, col);
			}
		}
	}
	void gateColumns(core::Canvas& cv) const {
		char buf[24];
		for (int e = 0; e < push::kEncoders; e++) {
			int id = gateParam(e);
			if (id >= 0) {
				cv.setColumn(1, e, nameOf(id));
				valueText(id, buf, sizeof(buf));
				cv.setColumn(2, e, buf);
			}
		}
		cv.setColumn(1, 6, "Page");
		cv.setColumn(2, 6, gatePage ? "9-16" : "1-8");
		if (shift) {  // (lot 2512, machines)
			cv.setColumn(1, 7, "Drift");
			std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::lround(100.f * engine.pulse.drift[selected])));
			cv.setColumn(2, 7, buf);
			return;
		}
		cv.setColumn(1, 7, "Fill");
		const int sh = fillShapeOf(selected);  // (lot2012 rosee4) a shape: its name
		if (sh >= 0)
			std::snprintf(buf, sizeof(buf), "%s", friche::kShapeList[sh].name);
		else
			std::snprintf(buf, sizeof(buf), "%d/16", friche::stepsOn(engine.pulse.pat[selected]));
		cv.setColumn(2, 7, buf);
	}

	// --- (LOT0412 grille) THE MATRIX: the Synthi AKS's patchboard on the pads ----------------
	// Device > SOURCE, its last sub-page (Shift + Device from SOURCE 1) when the
	// selected layer holds the Synthi: the pads are a quarter of the 16 x 16
	// (rows = the sources, row 8 of the pads the first of the half; columns =
	// the destinations), Left / Right the quarter (1-8 x A-H, 1-8 x I-P, 9-16 x
	// A-H, 9-16 x I-P; Shift = the first / the last), or encoder 1. Lit = a pin,
	// in its source's hue (bright white pin, dim green pin, red a red one), grey
	// = a pin of the patch the hand took out. Tap an empty hole = a white pin
	// (Shift: green); tap a pin = out (at the release); a pad held + an encoder
	// = its pin (white, red, green); Shift + a pin = green / white; Delete + a
	// pad = that hole as the patch has it; Delete + Shift + a pad = the whole
	// patchboard as the patch has it. Encoders 3-8: Patch, X-Mod, Rate, Cutoff,
	// Respnse, Trapez. The pins live in the layer's natives (synthidrone::
	// SY_MATRIX): saved, kept by the atmospheres, the Undo, the bank.
	int matQuarter = 0;
	int matHeld = -1;      // the pad held (row * 8 + col), -1: none
	int matLast = -1;      // the hole touched last (row * 16 + col of the patchboard), -1: none
	bool matPosed = false; // the pad held posed its pin (its release takes nothing out)
	bool matTurned = false;  // an encoder turned the pad held's pin
	bool matrixPage() const {
		return devPage > 0 && tabs.tabOf(devPage) == core::TAB_SOURCE && hasMatrix(engine.layer[selected].want) &&
		       tabs.subOf(devPage) == tabs.pages[core::TAB_SOURCE] - 1;
	}
	/// The hole of pad (row, col) in the quarter shown.
	void matHole(int row, int col, int& r, int& c) const {
		r = (matQuarter >> 1) * 8 + (7 - row);
		c = (matQuarter & 1) * 8 + col;
	}
	float* matNatives() { return engine.native[selected][K_SYNTHI]; }
	const float* matNatives() const { return engine.native[selected][K_SYNTHI]; }
	/// The patchboard as it plays for the selected layer (the SOURCE is always pinned:
	/// a column other than SMR always has one, brume::Engine::process).
	void matPins(uint8_t (*m)[synthi::COLS], uint8_t (*base)[synthi::COLS] = nullptr) const {
		synthidrone::composePins(matNatives(), true, m, base);
	}
	int matPinAt(int r, int c) const {
		uint8_t m[synthi::ROWS][synthi::COLS];
		matPins(m);
		return m[r][c];
	}
	/// The hand puts `pin` in hole (r, c): its natives, the morph leaves them, MUTATE's next anchor.
	void matSet(int r, int c, int pin) {
		synthidrone::handSet(matNatives(), true, r, c, pin);
		matTouched();
	}
	void matTouched() {
		engine.handMovedNative(selected, synthidrone::SY_MPATCH);
		for (int w = 0; w < synthidrone::kMatrixWords; w++)
			engine.handMovedNative(selected, synthidrone::SY_MATRIX + w);
		edited();
	}
	void matSay(int r, int c) {
		char hole[8];
		std::snprintf(hole, sizeof(hole), "%c%d", 'A' + c, r + 1);
		guide.say("%.7s %.7s>%.7s: %.7s", hole, synthidrone::kHoleRowNames[r], synthidrone::kHoleColNames[c], synthidrone::pinName(matPinAt(r, c)));
	}
	void matQuarterTo(int q) {
		matQuarter = clampi(q, 0, 3);
		matHeld = -1;
		guide.say("MATRIX rows %s x %s", matQuarter >> 1 ? "9-16" : "1-8", matQuarter & 1 ? "I-P" : "A-H");
	}
	void matrixDown(int row, int col) {
		int r = 0, c = 0;
		matHole(row, col, r, c);
		matLast = r * synthi::COLS + c;
		if (deleteHeld) {
			if (shift) {
				keepState("matrix: the patch's");
				synthidrone::clearHand(matNatives());
				matTouched();
				guide.say("MATRIX: the patch as written");
				return;
			}
			uint8_t base[synthi::ROWS][synthi::COLS], m[synthi::ROWS][synthi::COLS];
			matPins(m, base);
			keepState("pin back to the patch");
			matSet(r, c, base[r][c]);
			matSay(r, c);
			return;
		}
		matHeld = row * push::kPadCols + col;
		matTurned = false;
		matPosed = false;
		int was = matPinAt(r, c);
		if (was == synthi::PIN_NONE) {
			keepState("pin posed");
			matSet(r, c, shift ? synthi::PIN_GREEN : synthi::PIN_WHITE);
			matPosed = true;
		}
		else if (shift) {
			keepState("pin colour");
			matSet(r, c, was == synthi::PIN_GREEN ? synthi::PIN_WHITE : synthi::PIN_GREEN);
			matPosed = true;
		}
		matSay(r, c);
	}
	/// True: the pad was one of the matrix (its release taken).
	bool matrixUp(int row, int col) {
		const int i = row * push::kPadCols + col;
		if (i != matHeld)
			return false;
		matHeld = -1;
		if (matPosed || matTurned || !matrixPage())
			return true;
		int r = 0, c = 0;
		matHole(row, col, r, c);
		if (matPinAt(r, c) != synthi::PIN_NONE) {
			keepState("pin out");
			matSet(r, c, synthi::PIN_NONE);
			matSay(r, c);
		}
		return true;
	}
	/// The encoders of the MATRIX page: a pad held = its pin; else 1 the
	/// quarter, 2 the pin of the hole touched last, 3-8 the patch's controls.
	static constexpr int kMatNatives[6] = {synthidrone::SY_PATCH, synthidrone::SY_XMOD, synthidrone::SY_RATE,
	                                      synthidrone::SY_CUTOFF, synthidrone::SY_RESP, synthidrone::SY_TRAP};
	void matrixEncoder(int i, int delta) {
		if (delta == 0)
			return;
		int hole = -1;
		if (matHeld >= 0) {
			int r = 0, c = 0;
			matHole(matHeld / push::kPadCols, matHeld % push::kPadCols, r, c);
			hole = r * synthi::COLS + c;
			matTurned = true;
		}
		else if (i == 1)
			hole = matLast;
		if (hole >= 0) {
			static const int kOrder[3] = {synthi::PIN_WHITE, synthi::PIN_RED, synthi::PIN_GREEN};
			const int r = hole / synthi::COLS, c = hole % synthi::COLS;
			int was = matPinAt(r, c), at = was == synthi::PIN_RED ? 1 : was == synthi::PIN_GREEN ? 2 : 0;
			if (was == synthi::PIN_NONE)
				at = delta > 0 ? -1 : 3;
			at = clampi(at + (delta > 0 ? 1 : -1), 0, 2);
			if (kOrder[at] != was) {
				keepGesture(3000 + hole, "pin");
				matSet(r, c, kOrder[at]);
			}
			matSay(r, c);
			return;
		}
		if (i == 0) {
			matQuarterTo(matQuarter + (delta > 0 ? 1 : -1));
			return;
		}
		if (i >= 2) {
			int id = kNativeBase + selected * 100 + kMatNatives[i - 2];
			keepGesture(1000 + id, "control");
			turn(id, delta, shift);
		}
	}
	/// A pad of the matrix: its source's hue; white pin bright, green dim, red red; grey = taken out by hand.
	static PushColor matHue(int row) {
		static const PushColor h[synthidrone::SF_COUNT] = {PushColor::Pink, PushColor::Sky, PushColor::Amber, PushColor::Turquoise,
		                                                   PushColor::Lime, PushColor::Orchid, PushColor::Yellow, PushColor::Cyan};
		return h[synthidrone::sourceFamily(row)];
	}
	void matrixRender(core::Canvas& cv) const {
		uint8_t base[synthi::ROWS][synthi::COLS], m[synthi::ROWS][synthi::COLS];
		matPins(m, base);
		for (int row = 0; row < 8; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int r = 0, c = 0;
				matHole(row, col, r, c);
				PushColor pc = PushColor::Off;
				switch (m[r][c]) {
					case synthi::PIN_WHITE: pc = push::light(matHue(r)); break;
					case synthi::PIN_RED: pc = PushColor::Red; break;
					case synthi::PIN_GREEN: pc = push::dim(matHue(r)); break;
					default: pc = base[r][c] != synthi::PIN_NONE ? PushColor::DarkGrey : PushColor::Off; break;
				}
				if (row * push::kPadCols + col == matHeld)
					pc = PushColor::WhiteVerified;
				cv.setPad(row, col, pc);
			}
	}
	/// Lines 2-3 and 4 of the MATRIX page.
	void matrixColumns(core::Canvas& cv) const {
		char buf[24];
		cv.setColumn(1, 0, "Quarter");
		std::snprintf(buf, sizeof(buf), "%s %s", matQuarter >> 1 ? "9-16" : "1-8", matQuarter & 1 ? "I-P" : "A-H");
		cv.setColumn(2, 0, buf);
		cv.setColumn(1, 1, "Pin");
		if (matLast >= 0) {
			const int r = matLast / synthi::COLS, c = matLast % synthi::COLS;
			std::snprintf(buf, sizeof(buf), "%c%d %.3s", 'A' + c, r + 1, synthidrone::pinName(matPinAt(r, c)));
		}
		else
			std::snprintf(buf, sizeof(buf), "--");
		cv.setColumn(2, 1, buf);
		for (int e = 2; e < push::kEncoders; e++)
			columnOf(e, kNativeBase + selected * 100 + kMatNatives[e - 2], buf, sizeof(buf), cv);
		for (int col = 0; col < push::kPadCols; col++)
			cv.setBottomColumn(col, synthidrone::kHoleColShort[(matQuarter & 1) * 8 + col]);
	}
	/// Block 4 of line 1: the pins that play, those the hand put or took out.
	void matrixCount(char* out, size_t size) const {
		uint8_t base[synthi::ROWS][synthi::COLS], m[synthi::ROWS][synthi::COLS];
		matPins(m, base);
		int pins = 0, plus = 0, minus = 0;
		for (int r = 0; r < synthi::ROWS; r++)
			for (int c = 0; c < synthi::COLS; c++) {
				pins += m[r][c] != synthi::PIN_NONE;
				plus += m[r][c] != synthi::PIN_NONE && m[r][c] != base[r][c];
				minus += m[r][c] == synthi::PIN_NONE && base[r][c] != synthi::PIN_NONE;
			}
		std::snprintf(out, size, "PINS %d +%d -%d", pins, plus, minus);
	}
	void padDown(int row, int col, int velocity) {
		int i = row * push::kPadCols + col;
		padHeld[i] = true;
		padFor[i] = 0.f;
		padPress[i] = 0.f;
		padWasOn[i] = false;
		if (gateShown() && !(shift && newHeld)) {  // (v2 FRICHE) the GATE view
			gatePad(row, col);
			return;
		}
		// (2026-11-03) Shift + New held: a pad of the bottom row = GEN in that
		// style, of row 2 = MUTATE of one kind. (ultime) The common rule: ALL on
		// pad 1, then HARMONY LAYERS VOYAGE MOTION SPACE (before: HARMONY on pad 1).
		if (newHeld && (row == 0 || row == 1 || (row == 2 && stylePager.styleAtRow3(col, machineStyles()) >= 0))) {  // (lot 1212 styles) row 3: the page after
			genArmed = false;
			if (row == 0 || row == 2) {
				const int at = row == 2 ? stylePager.styleAtRow3(col, machineStyles()) : stylePager.styleAt(col, machineStyles());  // (v4 balayage) -1: no style under that pad (BRUME's page 3 has four)
				if (at >= 0)
					genPress(gen::styleOf(friche, at));
			}  // (v2 FRICHE) each machine its own ((v2 styles melo) the page shown)
			else if (col == 0)
				mutatePress(gen::MK_ALL);
			else if (col - 1 < gen::MK_COUNT)
				mutatePress(col - 1);
			return;
		}
		if (matrixPage()) {  // (LOT0412 grille) the Synthi's patchboard
			matrixDown(row, col);
			return;
		}
		// (ultime v2) PAS 2/5 GEN: row 8 = KEEP of layer `col` (GEN and MUTATE leave it as it plays).
		if (genPage() && row == 7) {
			keepPadDown |= static_cast<uint8_t>(1u << col);
			genKeep ^= static_cast<uint8_t>(1u << col);
			guide.say("KEEP L%d %.5s (GEN/MUTATE skip it)", col + 1, (genKeep >> col) & 1 ? "on" : "off");
			return;
		}
		if (keysActive()) {
			keysDown(row, col, velocity);
			return;
		}
		if (fieldPad(row)) {
			fieldDown(row, col, velocity);
			return;
		}
		if (mode == MODE_LAYERS)
			trackPad(row, col);
		else if (mode == MODE_TIME)
			timePad(row, col);
	}
	/// A pad of the field: a note that does not sound comes in (its velocity:
	/// the level, or how fast it swells); one that sounds waits for the release
	/// (a short tap takes it away, a held or pressed pad leaves it).
	void fieldDown(int row, int col, int velocity) {
		int i = row * push::kPadCols + col;
		lastColumn = col;
		selected = col;
		edited();  // a note by hand: MUTATE's next anchor
		if (deleteHeld) {
			engine.noteOff(col, row);
			return;
		}
		brume::Voice& v = engine.voice[col][row];
		// (FINAL) Silent (a scene "nothing", the common stop): a pad played by
		// hand always sounds: BRUME comes back (its layers fade in, as a scene
		// brings them), this note with them; a note that sounded stays.
		if (engine.resting) {
			wake();
			guide.say("BRUME: back (a pad)");
			if (v.on && !v.pedal)
				return;
		}
		else if (!friche) {  // (2026-11-30) what the pad plays: "L2 Solina: C5  min 10th"
			char name[32];
			if (v.on && !v.ext && v.key)  // (2026-12-01) a note of the KEYS view on this row
				keyName(*engine.ctx.scale, engine.ctx.root, col, engine.octaveOf(col), v.key, name, sizeof(name));
			else
				padName(*engine.ctx.scale, engine.ctx.root, col, engine.octaveOf(col), row, engine.partials(), engine.bankOf(col), name, sizeof(name));
			guide.say("L%d %s: %s", col + 1, kindName(engine.layer[col].want), name);
		}
		if (v.on && !v.pedal) {
			padWasOn[i] = true;
			return;
		}
		v.pedal = false;
		float vel = clamp01(velocity / 127.f);
		if (engine.extInt(X_VELTO) == VEL_SWELL) {
			engine.noteOn(col, row, std::exp2(1.f - 3.f * vel));  // hard = up to four times faster
		}
		else {
			engine.noteOn(col, row);
			v.velGain = 0.35f + 0.65f * vel;
			v.force = brume::Engine::forceOf(vel);  // (lot 27)
		}
	}
	/// (uifin) The pads show something else: the pressure of the pads held goes with the
	/// view (their notes stay, as when the Push leaves).
	void letPadsGo() {
		for (int i = 0; i < push::kPadCount; i++)
			if (padHeld[i]) {
				padHeld[i] = padWasOn[i] = false;
				padPressureTo(i, 0.f);
				padKey[i] = -1;
			}
	}
	void padUp(int row, int col) {
		int i = row * push::kPadCols + col;
		bool was = padHeld[i];
		padHeld[i] = false;
		if (row == 7 && (keepPadDown >> col) & 1) {  // (ultime v2) a KEEP pad of the page GEN
			keepPadDown = static_cast<uint8_t>(keepPadDown & ~(1u << col));
			return;
		}
		if (row == 7 && col == voyHeld)
			voyHeld = -1;  // the step of the voyage let go (2026-11-03)
		if (matrixUp(row, col))  // (LOT0412 grille)
			return;
		if (keysUp(i, was))
			return;
		if (!was || !fieldPad(row))
			return;
		if (was && padWasOn[i] && padFor[i] < kTapSeconds && padPress[i] < kTapPressure) {
			engine.noteOff(col, row);
			edited();
		}
		padWasOn[i] = false;
		engine.setPressure(col, row, 0.f);
	}
	/// Channel pressure (the Push's default): the pads held, or the column
	/// touched last when none is held.
	void channelPressure(float p) {
		if (mode != MODE_FIELD && mode != MODE_TIME)
			return;
		bool any = false;
		for (int i = 0; i < push::kPadCount; i++)
			if (padHeld[i] && fieldPad(i / push::kPadCols)) {
				padPress[i] = std::fmax(padPress[i], p);
				padPressureTo(i, p);
				any = true;
			}
		if (!any && mode == MODE_FIELD && !gateShown() && !matrixPage())  // (LOT0412 grille) not on the MATRIX
			for (int r = 0; r < kRows; r++)
				engine.setPressure(lastColumn, r, engine.voice[lastColumn][r].on ? p : 0.f);
	}
	/// Track: row 1 mute, row 2 solo, rows 3-8 the level (the lowest lit again = silent).
	void trackPad(int row, int col) {
		// (corrjeu, 24/12) A button held is no level: Mute / Solo = that layer.
		if (row >= 2 && (muteHeld || soloHeld))
			row = muteHeld ? 0 : 1;
		else if (row >= 2 && (deleteHeld || duplicateHeld)) {
			guide.say("TRACK: level kept (%s held)", deleteHeld ? "Delete" : "Duplicate");
			return;
		}
		if (row == 0) {
			keepF("mute of layer %d", col + 1);
			int id = pB(col, B_MUTE);
			k(id) = kv(id) > 0.5f ? 0.f : 1.f;
			engine.handMoved(id);
			guide.say("L%d %s", col + 1, kv(id) > 0.5f ? "MUTED" : "on");  // (uifin) said, as the row's
		}
		else if (row == 1) {
			keepF("solo of layer %d", col + 1);
			engine.solo[col] = !engine.solo[col];
			guide.say("L%d SOLO %s", col + 1, engine.solo[col] ? "on" : "off");
		}
		else {
			int id = pA(col, A_LEVEL);
			float lv = (row - 1) / 6.f;
			if (row == 2 && std::fabs(kv(id) - lv) < 1e-4f)
				lv = 0.f;
			keepF("level of layer %d", col + 1);
			k(id) = lv;
			engine.handMoved(id);
			guide.say("L%d LEVEL %d%%", col + 1, static_cast<int>(std::lround(lv * 100.f)));  // (uifin)
		}
	}
	/// Clip, rows 8-5: the voyage and the movement.
	void timePad(int row, int col) {
		if (row == 7) {
			voySel = col;
			clipFocus = 0;
			// (2026-11-03) Delete + a step: its locks go; held: the encoders lock.
			if (deleteHeld) {
				if (engine.locksOn(col) > 0) {
					keepF("locks of voyage step %d cleared", col + 1);
					engine.clearLocks(col);
				}
				guide.say("VOYAGE STEP %d: no lock", col + 1);
				return;
			}
			voyHeld = col;
			int a = static_cast<int>(std::lround(kv(kVoyageStep + col))) - 1;
			int n = engine.locksOn(col);
			if (n > 0)
				guide.say("VOY %d: %.8s %d bars %d lock%.1s", col + 1, a >= 0 ? engine.scene[a].name : "empty", static_cast<int>(voyageBars(kv(kVoyageDur + col))), n,
				          n > 1 ? "s" : "");  // (lot 0812C, gestes, E5) 34 at most
			else
				guide.say("VOY %d: %s, %d bars", col + 1, a >= 0 ? engine.scene[a].name : "empty", static_cast<int>(voyageBars(kv(kVoyageDur + col))));
		}
		else if (row == 6) {
			clipFocus = 0;
			int id = kVoyageStep + voySel;
			keepF("voyage step %d", voySel + 1);
			const int a = session::shownPage() * session::kScenesPerPage + col + 1;  // (corr3) the page the scene buttons show
			k(id) = std::lround(kv(id)) == a ? 0.f : static_cast<float>(a);
		}
		else if (row == 5) {
			modSel = col;
			clipFocus = 1;
			guide.say("MOD %d: the encoders", col + 1);
		}
		else if (row == 4) {
			clipFocus = 1;
			int m = modSel;
			keepF("modulator %d", m + 1);
			if (col == 7) {
				bool all = std::lround(kv(pM(m, M_LAYER))) == 8;
				k(pM(m, M_LAYER)) = all ? static_cast<float>(m) : 8.f;
				guide.say("MOD %d: %s", m + 1, all ? "its own layer" : "all the layers");
			}
			else {
				int t = static_cast<int>(std::lround(kv(pM(m, M_TARGETS))));
				t ^= 1 << col;
				k(pM(m, M_TARGETS)) = static_cast<float>(t);
				guide.say("MOD %d > %s %s", m + 1, targetName(col), (t >> col) & 1 ? "on" : "off");
			}
			engine.handMoved(pM(m, col == 7 ? M_LAYER : M_TARGETS));  // (corr3) a morph leaves what was changed
		}
	}

	// --- the locks of the voyage (2026-11-03) ----------------------------------------------
	/// What a control of a page (slotOf) is as a lock: a Rack param, a native
	/// control of the engine its layer holds (a macro too), a dose; -1 = none.
	int lockRefOf(int id) const {
		if (isInsMod(id))
			return id;  // (r2, D9) a main setting of an insert (Engine::kRefInsLock)
		if (isSurf(id))
			return id - kSurfBase < S_LDOSE0 + kLayers || isFiltCtl(id - kSurfBase) || isLayerShape(id - kSurfBase) ? id : -1;  // (corr3) + the layers' filters
		if (isMacro(id)) {
			int l = (id - kMacroBase) / kMacros, want = engine.layer[l].want, n = shownAt(want, (id - kMacroBase) % kMacros);
			return n >= 0 ? natRef(l, want, n) : -1;
		}
		if (isNative(id)) {
			int l = (id - kNativeBase) / 100;
			return natRef(l, engine.layer[l].want, (id - kNativeBase) % 100);
		}
		return id >= 0 && id < kParamCount ? id : -1;
	}
	/// The lock of the control of a page on the step held (Clip): true and its value.
	float voyageBase(int st, int ref, float fallback) const {
		int a = engine.voyageAtmos(st);
		if (a >= 0 && a < kScenes && engine.scene[a].used)
			if (const float* p = brume::Engine::atmosRef(const_cast<Atmos&>(engine.scene[a]), ref))
				return *p;
		return fallback;
	}
	float voyagePlayed(int st, const VoyLock& l) const {
		return l.play(voyageBase(st, l.ref, l.lo));
	}
	void voyageStore(int st, int ref, float v) {
		float lo = 0.f, hi = 1.f;
		bool fixed = false;
		const float* p = modValuePtr(ref, lo, hi, fixed);
		float base = voyageBase(st, ref, p ? *p : v);
		if (engine.setLock(st, ref, v) && p && !fixed && hi > lo)
			engine.voyLock[st][engine.lockOf(st, ref)].store(base, v, lo, hi);
	}
	bool lockShown(int id, float& v) const {
		if (mode != MODE_TIME || voyHeld < 0)
			return false;
		int k = engine.lockOf(voyHeld, lockRefOf(id));
		if (k < 0)
			return false;
		v = voyagePlayed(voyHeld, engine.voyLock[voyHeld][k]);
		return true;
	}
	/// A step of the voyage held + encoder `enc` on control `id`: its lock on
	/// the step, turned from where it is (the control itself does not move,
	/// unless the step plays now: heard at once). Delete: that lock off.
	void voyLockTurn(int st, int id, int delta, bool fine, int enc = 0) {
		int ref = lockRefOf(id);
		const char* nm = nameOf(id);
		if (ref < 0 || !brume::Engine::lockable(ref)) {
			guide.say("VOY %d: %s cannot lock", st + 1, nm);
			return;
		}
		if (deleteHeld) {
			if (engine.lockOf(st, ref) >= 0) {
				keepF("lock off, voyage step %d", st + 1);
				engine.clearLock(st, ref);
				guide.say("VOY %d: %s unlocked", st + 1, nm);
			}
			return;
		}
		if (isInsMod(ref)) {  // (r2, D9) a setting of an insert: the lock, from the setting's value
			insLockTurn(st, ref, delta, fine, enc);
			return;
		}
		float lo = 0.f, hi = 1.f;
		bool step = false;
		float* p = modValuePtr(ref, lo, hi, step);
		if (!p)
			return;
		int k = engine.lockOf(st, ref);
		if (k < 0 && engine.locksOn(st) >= kVoyLocks) {
			guide.say("VOY %d: %d locks (Del+step=clear)", st + 1, kVoyLocks);
			return;
		}
		keepGesture(4000 + st * push::kEncoders + enc, "lock of the voyage");
		float was = *p;
		bool held = id >= 0 && id < kParamCount && engine.morph.held[id];
		int nl = -1;
		const int nn = nativeOf(id, nl);  // (corr3) an engine's control: its own mark
		const bool nHeld = nn >= 0 && engine.morph.nHeld[nl][nn];
		if (k >= 0)
			*p = voyagePlayed(st, engine.voyLock[st][k]);
		turn(id, delta, fine);  // the law of the encoder, on the lock's value
		float v = *p;
		*p = was;
		if (id >= 0 && id < kParamCount)
			engine.morph.held[id] = held;
		if (nn >= 0)
			engine.morph.nHeld[nl][nn] = nHeld;
		voyageStore(st, ref, v);
		// The step that plays: heard now.
		if (kv(kVoyageOn) > 0.5f && engine.voyageStep == st) {
			*p = v;
			engine.handMoved(id);
			if (nn >= 0)
				engine.handMovedNative(nl, nn);
		}
		char val[16];
		valuePlain(id, val, sizeof(val), &v);
		guide.say("VOY %d LOCK %s %s", st + 1, nm, val);
	}

	/// (r2, D9) A step of the voyage held + an encoder 4-8 of INSERT / LAYER
	/// INSERT: that setting locked on the step (for the effect chosen; the
	/// step's atmosphere must hold that effect in that insert to hear it).
	void insLockTurn(int st, int ref, int delta, bool fine, int enc) {
		int e, n, fx, k;
		if (!insModParts(ref, e, n, fx, k) || delta == 0)
			return;
		int kk = engine.lockOf(st, ref);
		if (kk < 0 && engine.locksOn(st) >= kVoyLocks) {
			guide.say("VOY %d: %d locks (Del+step=clear)", st + 1, kVoyLocks);
			return;
		}
		keepGesture(4000 + st * push::kEncoders + enc, "lock of the voyage");
		float v = kk >= 0 ? voyagePlayed(st, engine.voyLock[st][kk]) : insOf(e).s.p[fx][k];
		int steps = core::insertSpec(fx).p[k].steps;
		if (steps > 0)
			v = core::InsertState::clampSetting(v + (delta > 0 ? 1.f : -1.f), steps);
		else
			v = core::InsertState::clampSetting(v + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f), 0);
		voyageStore(st, ref, v);
		if (kv(kVoyageOn) > 0.5f && engine.voyageStep == st)
			insOf(e).s.p[fx][k] = v;  // the step that plays: heard now
		char nm[24];
		core::insertModName(fx, k, nm, sizeof(nm));
		char val[16];
		core::insertValueText(fx, k, v, val, sizeof(val));  // (corr3) a switch by its word
		guide.say("VOY %d LOCK %s %s", st + 1, nm, val);
	}

	void select(int l) {
		selected = clampi(l, 0, kLayers - 1);
		guide.say("L%d %s (%s)", selected + 1, kindName(engine.layer[selected].want), kindRole(engine.layer[selected].want));
	}
	void lower(int i) {
		// (2026-11-04) Clip too: the tabs. The voyage step = a pad of row 8, its
		// length = the encoders of Clip (and PAS), VOYAGE = Shift + Clip (and
		// MACHINE 4), FREEZE = Repeat, OCT = the Octave buttons (clipRow, the
		// old row, is no longer called).
		if (devPage > 0 || mode == MODE_TIME) {
			tabPress(i);
			guide.flash = core::Guide::Flash::None;  // the tabs say it, unhidden
			return;
		}
		if (deleteHeld) {
			keepF("notes of layer %d", i + 1);
			engine.clearLayer(i);
			guide.say("L%d: its notes go", i + 1);
			return;
		}
		// (2026-11-05) Mute / solo of a layer, the same gesture on every machine:
		// Shift + its button or Mute held + it = mute; Solo held + it = solo.
		if (shift || muteHeld) {
			// (2026-11-18, fix4) Shift + the button too: an entry of Undo and said
			// (only Mute held + it had them; Track's row 1 has them too).
			int id = pB(i, B_MUTE);
			keepF("mute of layer %d", i + 1);
			k(id) = kv(id) > 0.5f ? 0.f : 1.f;
			engine.handMoved(id);
			guide.say("L%d %s", i + 1, kv(id) > 0.5f ? "MUTED" : "on");
			return;
		}
		if (soloHeld) {
			keepF("solo of layer %d", i + 1);
			engine.solo[i] = !engine.solo[i];
			guide.say("L%d SOLO %s", i + 1, engine.solo[i] ? "on" : "off");
			return;
		}
		selected = i;
	}
	/// The row in Clip: PAGE < > the voyage step, LEN - + its length (halved /
	/// doubled, 1 to 64 bars), VOYAGE, FREEZE, OCT - +.
	void clipRow(int i) {
		switch (i) {
			case core::ROW_PAGE_BACK:
			case core::ROW_PAGE_NEXT:
				voySel = clampi(voySel + (i == core::ROW_PAGE_NEXT ? 1 : -1), 0, kVoyageSteps - 1);
				clipFocus = 0;
				guide.say("VOYAGE STEP %d", voySel + 1);
				break;
			case core::ROW_LEN_DOWN:
			case core::ROW_LEN_UP: {
				int id = kVoyageDur + voySel;
				// (jeu, 25/12) a turn = one Undo: an entry a detent emptied the ten of them
				keepGesture(700 + voySel, "length of a voyage step");
				k(id) = clamp01(kv(id) + (i == core::ROW_LEN_UP ? 1.f : -1.f) / 6.f);
				guide.say("VOYAGE STEP %d: %d bars", voySel + 1, static_cast<int>(voyageBars(kv(id))));
				break;
			}
			case CT_VOYAGE:
				keepState("voyage on / off");
				k(kVoyageOn) = kv(kVoyageOn) > 0.5f ? 0.f : 1.f;
				guide.say(kv(kVoyageOn) > 0.5f ? "VOYAGE: on, atmospheres in turn" : "VOYAGE: off");
				break;
			case CT_FREEZE: freezePress(); break;
			default: octave(i == CT_OCT_UP ? 1 : -1); break;
		}
	}
	void octave(int d) {
		int id = pB(selected, B_OCTAVE);
		keepGesture(720 + selected, "octave of the layer");
		turn(id, d, false);
		guide.say("L%d OCTAVE %+d", selected + 1, static_cast<int>(std::lround(kv(id))));
	}
	void freezePress() {
		engine.freeze.press();
		guide.say(engine.freeze.held ? "FREEZE: held (Repeat again = off)" : "FREEZE: let go, slowly");
	}

	void sceneButton(int s, bool down) {
		if (down) {
			sceneDown[s] = true;
			sceneHeld[s] = 0.f;
			sceneFull[s] = false;
			sceneStored[s] = false;
			sceneTaken[s] = false;
			sceneTurned[s] = false;
			if (guide.select && !deleteHeld && !duplicateHeld) {
				// (2026-11-05) Select + scene: as stored by hand, now.
				sceneTaken[s] = true;
				reloadScene(s);
			}
			else if (deleteHeld) {
				sceneTaken[s] = true;
				clearScene(s);
			}
			else if (duplicateHeld) {
				sceneTaken[s] = true;
				copyScene(s);
			}
			else
				// (2026-11-04) Another atmosphere held: it chains to this one;
				// neither button recalls, the held one does not store (a store
				// its hold made already is taken back).
				for (int j = 0; j < kScenes; j++)
					if (j != s && sceneDown[j] && (!sceneTaken[j] || sceneTurned[j])) {  // (corrjeu) its Bars turned first: chained all the same
						if (sceneStored[j] && storeWasScene == j) {
							engine.scene[j] = storeWas;
							engine.current = storeWasCurrent;
							if (storeWasKept)  // (corr3)
								engine.handKept = engine.handKept | (1u << j);
						}
						storeWasScene = -1;
						sceneTaken[j] = sceneTaken[s] = true;
						chainScenes(j, s);
						break;
					}
			return;
		}
		bool wasDown = sceneDown[s];
		sceneDown[s] = false;
		if (!wasDown || sceneStored[s] || sceneTaken[s] || sceneFull[s])
			return;
		// (2026-11-05) The atmosphere that plays: a tap = nothing (said);
		// Shift + tap = from its start, now.
		if (s == engine.current && engine.scene[s].used && queued != s && !engine.resting) {
			if (shift) {
				restartScene(s);
				guide.say("%s: from its start", session::sceneTag(s));
			}
			else
				guide.say("%s PLAYING  Shift=restart", session::sceneTag(s));
			return;
		}
		askScene(s, shift);
	}

	void button(push::Button b, bool down) {
		using B = push::Button;
		switch (b) {
			case B::Shift: shift = down; break;
			case B::Delete: deleteHeld = down; break;
			case B::Duplicate: duplicateHeld = down; break;
			case B::Mute: muteHeld = down; break;  // (2026-11-05) + a layer's button
			case B::Solo: soloHeld = down; break;
			case B::Repeat:
				// (2026-11-05) FREEZE: a tap = on / off (as before); held longer
				// than a tap = only while held (let go: let go).
				if (down && deleteHeld) {
					tailsCut();  // (FINAL) Delete + Repeat = TAILS: the space emptied
					break;
				}
				if (down) {
					repeatDown = true;
					repeatFor = 0.f;
					freezePress();
					repeatTurnedOn = engine.freeze.held;
				}
				else if (repeatDown) {
					repeatDown = false;
					if (repeatTurnedOn && repeatFor >= kTapSeconds && engine.freeze.held)
						freezePress();
				}
				break;
			case B::Accent:
				// ABSORB: a tap = on / off; held + encoder 1 = its source, 2 = its level.
				// (FINAL) Shift + Accent held = FILL (the charter's live rule 4), as
				// Session's Accent held (the rack FILL): no ABSORB then.
				if (down && shift) {
					fillHeld = true;
					fillUpdate();
					break;
				}
				if (!down && fillHeld) {
					fillHeld = false;
					fillUpdate();
					break;
				}
				if (down) {
					accentHeld = true;
					accentTurned = false;
				}
				else if (accentHeld) {
					accentHeld = false;
					if (!accentTurned) {
						engine.absorb = !engine.absorb;
						sayAbsorb();
					}
				}
				break;
			case B::New:
				// (2026-11-03) New = MUTATE; Shift + New = GEN on release (a pad
				// first: bottom row = that style, row 2 = one kind of MUTATE);
				// Delete + New = back to the anchor.
				if (down && deleteHeld)
					anchorBack();
				else if (down && shift) {
					newHeld = genArmed = true;
					stylePager.reset();  // (v2 styles melo) each press starts on page 1
					guide.say("GEN %.9s: let go (pads: pick)", gen::styleName(genSet.style));
				}
				else if (down)
					mutatePress();
				else if (newHeld) {
					newHeld = false;
					if (genArmed)
						genPress();
					genArmed = false;
				}
				break;
			default:
				// (v2 styles melo) Shift + New held + Left / Right: the page of styles (core/StylePages.hpp).
				if ((b == B::Left || b == B::Right) && newHeld) {
					if (down) {
						genArmed = false;
						stylePager.turn(b == B::Right ? 1 : -1, machineStyles());
						char m[40];
						const bool fr = friche;
						stylePager.say(m, sizeof(m), machineStyles(), [fr](int i) { return gen::styleName(gen::styleOf(fr, i)); });
						guide.say("%s", m);
					}
					break;
				}
				// (lot 0812C, gestes, E7) FRICHE's GATE view: Left / Right = steps 1-8 / 9-16,
				// as the pages of steps of every machine (Octave does it still).
				if ((b == B::Left || b == B::Right) && gateShown()) {
					if (down) {
						int q = core::arrowPage(b, shift, gatePage, 2);
						if (q >= 0) {
							gatePage = q;
							guide.say("GATE steps %s", gatePage ? "9-16" : "1-8");
						}
					}
					break;
				}
				// (LOT0412 grille) The MATRIX: Left / Right = the quarter (Shift: the first / the last).
				if ((b == B::Left || b == B::Right) && matrixPage()) {
					if (down) {
						int q = core::arrowPage(b, shift, matQuarter, 4);
						if (q >= 0)
							matQuarterTo(q);
					}
					break;
				}
				if (!down)
					break;
				switch (b) {
					case B::Note:
						if (mode != MODE_FIELD || devPage == 0)
							letPadsGo();  // (uifin) the pads change (another mode, GATE, KEYS)
						// (v2 FRICHE) Note in Note: the GATE view and back.
						if (friche && mode == MODE_FIELD && devPage == 0) {
							gateView = !gateView;
							guide.say(gateView ? "GATE: row=layer pad=step Oct=page" : "NOTE: the layers' notes");  // (v10) 34
							break;
						}
						// (lot0712) Shift + Note: the KEYS view, the other layout
						// (IN KEY <> CHROMATIC; from the field, KEYS as it was left).
						if (!friche && mode == MODE_FIELD && devPage == 0 && shift) {
							gateView = false;  // (lot2012 brume2)
							if (keysView)
								keysChroma = !keysChroma;
							keysView = true;
							guide.say(keysChroma ? "KEYS CHROMATIC: lit = in key" : "KEYS IN KEY: only the scale");
							break;
						}
						// (2026-12-01) BRUME: the KEYS view and back. (lot2012 brume2) Note
						// in KEYS: the GATE view (FRICHE's pulse in BRUME), Note in GATE: the field.
						if (!friche && mode == MODE_FIELD && devPage == 0) {
							if (gateView) {
								gateView = keysView = false;
								guide.say("FIELD: a column a layer");
								break;
							}
							if (keysView) {
								keysView = false;
								gateView = true;
								guide.say("GATE: rows=layers  Note=field");
								break;
							}
							keysView = !keysView;
							if (keysView)
								guide.say("KEYS L%d: In/Out=layer Note=field", selected + 1);
							else
								guide.say("FIELD: a column a layer");
							break;
						}
						devicePage(0);
						mode = MODE_FIELD;
						gateView = false;
						voyHeld = -1;
						break;
					case B::Track:
						if (mode != MODE_LAYERS)
							letPadsGo();  // (uifin)
						devicePage(0);
						mode = MODE_LAYERS;
						voyHeld = -1;
						guide.say("TRACK: mute 1  solo 2  level 3-8");
						break;
					case B::Clip:
						if (shift) {
							keepState("voyage on / off");
							k(kVoyageOn) = kv(kVoyageOn) > 0.5f ? 0.f : 1.f;
							guide.say(kv(kVoyageOn) > 0.5f ? "VOYAGE: on, atmospheres in turn" : "VOYAGE: off");
							break;
						}
						if (mode != MODE_TIME)
							letPadsGo();  // (uifin)
						devicePage(0);
						mode = MODE_TIME;
						guide.say("CLIP: voy 8-7 move 6-5 field 4-1");
						break;
					case B::In:
					case B::Out: select(selected + (b == B::Out ? 1 : -1)); break;
					case B::Undo: undoPress(shift); break;
					case B::OctaveDown:
					case B::OctaveUp:
						if (gateShown()) {  // (v2 FRICHE) the GATE view's page
							gatePage = b == B::OctaveUp ? 1 : 0;
							guide.say("GATE steps %s", gatePage ? "9-16" : "1-8");
							break;
						}
						octave(b == B::OctaveUp ? 1 : -1);
						break;
					case B::Record: {
						if (shift) {  // (reanalyse 4, manques) Shift + Record = CAPTURE: what the hands set becomes the atmosphere
							if (engine.current >= 0)
								storeScene(engine.current);
							else
								guide.say("CAPTURE: no atmosphere plays");
							break;
						}
						int owner = engine.ownerOf(K_TAPE);

						if (owner < 0)
							guide.say("RECORD: no tape loop column");
						else {
							engine.tape.loop.startCapture();
							guide.say("RECORD: tape takes a loop (L%d)", owner + 1);
						}
						break;
					}
					default: break;
				}
				break;
		}
	}

	/// (Before 2026-11-03 New was this: a new chord for the selected layer, two
	/// or three of its five lowest rows, the root always among them. It is
	/// MUTATE HARMONY now, anchored: Shift + New + the first pad of row 2, the
	/// panel's CHORD.)
	void newChord() { newChordOf(selected); }
	void newChordOf(int l) { mutateApply(nextSeed(mutateSeed), gen::MK_HARMONY, genSet.mutate, "a new chord", clampi(l, 0, kLayers - 1)); }

	// --- GEN and MUTATE (2026-11-03, Gen.hpp) -----------------------------------------------
	static uint32_t nextSeed(uint32_t& s) {
		s = gen::hash32(s + 0x9E3779B9u);
		return s;
	}
	/// What plays, as GEN and MUTATE take it (where a morph is going), and the
	/// voyage's locks.
	void materialNow(gen::Material& m) const {
		m.a = engine.current >= 0 ? engine.scene[engine.current] : engine.scene[0];
		engine.nowInto(m.a);
		m.a.used = true;
		m.level = engine.fin.life;  // (lot 27)
		if (engine.current < 0)
			std::snprintf(m.a.name, sizeof(m.a.name), "drone");
		std::memcpy(m.locks, engine.voyLock, sizeof(m.locks));
	}
	/// The material played: its atmosphere glides there over MORPH (its inserts
	/// stay), its voyage (lengths, steps, locks) at once.
	// (corr melodie, M14) `layerInserts`: a GEN that drew the sound brings its layers'
	// inserts (the JUNO chorus of colour(), the CLIP of the hard styles): written in the
	// atmosphere, they were heard only once the scene was called again (AMBIENT and
	// SHIMMER came out mono: width 0.00 to 0.02).
	void playMaterial(const gen::Material& m, int target, bool layerInserts = false) {
		engine.morphTo(m.a, engine.morphSeconds(), target, false, layerInserts);
		for (int s = 0; s < kVoyageSteps; s++) {
			k(kVoyageDur + s) = m.a.param[kVoyageDur + s];
			k(kVoyageStep + s) = m.a.param[kVoyageStep + s];
		}
		std::memcpy(engine.voyLock, m.locks, sizeof(engine.voyLock));
	}
	/// MUTATE (New): a fresh variation of the anchor, of `kind` (gen::MK_ALL:
	/// a little of each), `amount` 0..1 its distance. The anchor: the
	/// material as it was before the first MUTATE; anything else that changed
	/// it since (a turn, a note, a scene, GEN, a load) makes this one take the
	/// material as it is now. One entry of Undo (the material and the anchor
	/// come back together). For the rack too (Session): audio thread, nothing
	/// allocated; `what` = the entry of Undo.
	// --- (ultime v2) KEEP: row 8 of PAS 2/5 GEN, a pad a layer ------------------------------
	/// Bit l: layer l kept (GEN and MUTATE leave it as it plays: its controls,
	/// its engine and native panel, its notes, its modulator, its insert).
	/// Saved ("gkeep", absent = none kept: GEN and MUTATE as before).
	uint8_t genKeep = 0, keepPadDown = 0;
	brume::Atmos keepNow;  // what plays, for the layers kept (no allocation)
	bool genPage() const { return devPage > 0 && devPage == tabs.page(core::TAB_PAS, 1); }
	/// (corr3) Layer `l` of `was` back into `out`: its controls, its engine, its notes, its
	/// modulator, its insert, its filter and its gate.
	static void keepLayerOf(brume::Atmos& out, const brume::Atmos& was, int l) {
		for (int c = 0; c < A_COUNT; c++)
			out.param[pA(l, c)] = was.param[pA(l, c)];
		for (int c = 0; c < B_COUNT; c++)
			out.param[pB(l, c)] = was.param[pB(l, c)];
		if (l < kMods)
			for (int c = 0; c < M_COUNT; c++)
				out.param[pM(l, c)] = was.param[pM(l, c)];
		out.notes[l] = was.notes[l];
		std::memcpy(out.key[l], was.key[l], sizeof(out.key[l]));
		std::memcpy(out.native[l], was.native[l], sizeof(out.native[l]));
		out.layerIns[l] = was.layerIns[l];
		out.filt.model[l] = was.filt.model[l];  // (lot2012 filtres)
		out.filt.reso[l] = was.filt.reso[l];
		out.filt.xfm[l] = was.filt.xfm[l];  // (lot2012 restes3)
		out.filt.env[l] = was.filt.env[l];
		out.filt.shape[l] = was.filt.shape[l];  // (29/12)
		friche::Pulse& p = out.pulse;
		const friche::Pulse& w = was.pulse;
		if (w.on && !p.on && (w.gate[l] > 0.f || w.filt[l] > 0.f)) {  // the GEN has no pulse: this one's, for the layers kept alone
			p = w;
			for (int i = 0; i < kLayers; i++)
				p.gate[i] = p.filt[i] = p.drift[i] = 0.f;
		}
		p.pat[l] = w.pat[l];
		p.acc[l] = w.acc[l];
		p.div[l] = w.div[l] == friche::kDivRoll && w.roll != p.roll ? static_cast<int8_t>(friche::divOf(w, l)) : w.div[l];
		p.gate[l] = w.on ? w.gate[l] : 0.f;
		p.filt[l] = w.on ? w.filt[l] : 0.f;
		p.drift[l] = w.on ? w.drift[l] : 0.f;
	}
	/// The layers kept back into `out`, as they play now.
	void keepLayers(brume::Atmos& out) {
		if (!genKeep)
			return;
		keepNow = out;
		engine.nowInto(keepNow);
		for (int l = 0; l < kLayers; l++)
			if ((genKeep >> l) & 1)
				keepLayerOf(out, keepNow, l);
	}
	void mutateApply(uint32_t seed, int kind, float amount, const char* what, int layer = -1) {
		if (!mutated || anchorSerial != engine.sceneSerial)
			materialNow(anchor);
		inMutate = true;
		keepState(what && what[0] ? what : "MUTATE");
		inMutate = false;
		// (ultime) MUTATE reads the style of PAS 2/5 GEN, and its Target (New alone).
		gen::mutate(genOut, anchor, seed, kind, amount, layer < 0 ? selected : layer, genSet.style, genSet.target);
		if (engine.fin.life)  // (lot 30)
			gen::openPs3100(genOut.a, *engine.ctx.scale, engine.ctx.root, genKeep, &anchor.a);
		if (friche && (kind == gen::MK_ALL || kind == gen::MK_MOTION))  // (v2 FRICHE) the gates and the macros too
		{
			friche::mutatePulse(genOut.a.pulse, anchor.a.pulse, seed, amount, core::meter::id());  // (lot2012 mesure3)
			friche::Pulse& p = genOut.a.pulse;
			const friche::Pulse& w = anchor.a.pulse;
			const int tg = kind == gen::MK_ALL ? genSet.target : static_cast<int>(gen::TG_ALL);
			if (tg == gen::TG_SOUND) {  // (corr3) the Target: the gates go with the notes
				friche::Pulse kept = w;
				kept.grit = p.grit;
				kept.metal = p.metal;
				kept.motion = p.motion;
				kept.dark = p.dark;
				p = kept;
			}
			else
				friche::mutateDrift(p, seed, amount);  // (lot 2512, machines)
			if (tg == gen::TG_NOTES) {  // the dirt goes with the sound
				p.grit = w.grit;
				p.metal = w.metal;
				p.motion = w.motion;
				p.dark = w.dark;
			}
		}
		keepLayers(genOut.a);  // (ultime v2) KEEP
		previous = -1;  // the scene that plays stays lit while the variation glides in
		playMaterial(genOut, -1);
		mutated = true;
		anchorSerial = engine.sceneSerial;
		mutateKeepLevel(genOut);  // (r4)
		if (kind == gen::MK_HARMONY)
			guide.say("MUTATE HARMONY: L%d a new chord", (layer < 0 ? selected : layer) + 1);
		else if (kind == gen::MK_ALL && genSet.target != gen::TG_ALL)
			guide.say("MUTATE %.8s %d%%  Del+New=back", gen::targetName(genSet.target), static_cast<int>(std::lround(amount * 100.f)));
		else
			guide.say("MUTATE %.8s %d%%  Del+New=back", gen::kindName(kind), static_cast<int>(std::lround(amount * 100.f)));
	}
	/// The rack's MUTATE (Session, wave 2): (seed, kind, amount, the entry of Undo).
	void rackMutate(uint32_t seed, int kind, float amount, const char* undoLabel) { mutateApply(seed, kind, amount, undoLabel); }
	/// (ultime) The common rule of GEN / MUTATE: what plays changes on the next
	/// bar while Core's clock runs (then glides over MORPH as before), at once
	/// when it is stopped; the LED of New blinks while one waits. One waits at
	/// a time (the last asked).
	enum PendWhat { PEND_NONE, PEND_MUTATE, PEND_GEN, PEND_ANCHOR };
	int pendWhat = PEND_NONE, pendKind = gen::MK_ALL;
	bool pendingGen() const { return pendWhat != PEND_NONE; }
	void firePending() {
		int w = pendWhat;
		pendWhat = PEND_NONE;
		if (w != PEND_GEN)
			tgAsk = -1;  // (lot2012 retourC) a rack GEN replaced before its bar: its target goes too
		if (w == PEND_MUTATE)
			mutateNow(pendKind);
		else if (w == PEND_GEN)
			genApply(nextSeed(genSeed), genSet.style, genSet.density, "GEN", true);
		else if (w == PEND_ANCHOR)
			anchorBackNow();
	}
	/// (r1) The common rule's moment: on the bar only while the clock runs AND
	/// BRUME plays (something sounds: not empty, notes on, not at rest, a level
	/// and the Master up); else at once.
	bool playsNow() const {
		char why[24];
		return !machineEmpty() && !silentWhy(why, sizeof(why));
	}
	bool onTheBar() const { return running && playsNow(); }
	void mutateNow(int kind) { mutateApply(nextSeed(mutateSeed), kind, genSet.mutate, kind == gen::MK_ALL ? "MUTATE" : gen::kindName(kind)); }
	/// New (and the panel's MUTATE): the next seed, PAS 2/5's amount.
	void mutatePress(int kind = gen::MK_ALL) {
		if (onTheBar()) {
			pendWhat = PEND_MUTATE;
			pendKind = kind;
			guide.say("MUTATE %s on the bar", kind == gen::MK_ALL ? gen::targetName(genSet.target) : gen::kindName(kind));
			return;
		}
		mutateNow(kind);
	}
	/// Delete + New: back to the anchor (one entry of Undo), on the bar as MUTATE.
	/// (lot2012 retourC) It always cancels what waits for the bar (a GEN, a
	/// MUTATE), even with no variation to bring back.
	void anchorBack() {
		const bool waited = pendWhat == PEND_GEN || pendWhat == PEND_MUTATE;
		pendWhat = PEND_NONE;
		tgAsk = -1;
		if (waited && !(mutated && anchorSerial == engine.sceneSerial)) {
			guide.say("ANCHOR: WAITING CANCELLED");
			return;
		}
		if (onTheBar() && mutated && anchorSerial == engine.sceneSerial) {
			pendWhat = PEND_ANCHOR;
			guide.say("MUTATE: anchor on the bar");
			return;
		}
		anchorBackNow();
	}
	void anchorBackNow() {
		if (!mutated || anchorSerial != engine.sceneSerial) {
			guide.say("MUTATE: no variation");
			return;
		}
		inMutate = true;
		keepState("back to the anchor");
		inMutate = false;
		previous = -1;
		playMaterial(anchor, -1);
		mutated = false;
		mutateKeepLevel(anchor);  // (r4) the anchor where the variation was heard
		guide.say("MUTATE: back to the anchor");
	}
	/// (lot 27) What the last four GEN drew (their engines, their gates), as a number each.
	struct LastDraws {
		uint32_t h[4] = {};
		int at = 0, count = 0;
		bool has(uint32_t v) const { return core::genfresh::Recent::in(h, count, v); }
		void add(uint32_t v) {
			h[at] = v;
			at = (at + 1) & 3;
			count = count < 4 ? count + 1 : 4;
		}
	} lastKinds, lastGates;
	/// The engines that play, whichever their columns.
	static uint32_t kindsOf(const Atmos& a) {
		uint64_t set = 0;
		for (int l = 0; l < kLayers; l++)
			if (a.notes[l] && a.param[pB(l, B_MUTE)] < 0.5f)
				set |= 1ull << (static_cast<int>(std::lround(gen::clampTo(a.param[pB(l, B_ENGINE)], 0.f, K_COUNT - 1.f))) & 63);
		return core::genfresh::mix(static_cast<uint32_t>(set), static_cast<uint32_t>(set >> 32));
	}
	/// The gates of the layers that play, their divisions.
	static uint32_t gatesOf(const Atmos& a) {
		uint32_t h = 2166136261u;
		for (int l = 0; l < kLayers; l++)
			if (a.notes[l] && a.pulse.gate[l] > 0.f)
				h = core::genfresh::mix(h, a.pulse.pat[l] | static_cast<uint32_t>(l) << 16 | static_cast<uint32_t>(a.pulse.div[l] + 2) << 20);
		return h;
	}
	/// GEN: a whole atmosphere in `style` (seed: the same gives the same;
	/// `amount` = its density), into the atmosphere that plays, or the first
	/// empty one (none: it plays, Duplicate + a scene keeps it); PAS 3/3 Voyage on:
	/// the voyage of that atmosphere too, with its locks. A new anchor. One
	/// entry of Undo. For the rack too: audio thread, nothing allocated.
	/// `ownSeed`: a seed nobody asked for (the button's), changed when it draws what just came out.
	void genApply(uint32_t seed, int style, float amount, const char* what, bool ownSeed = false) {
		style = clampi(style, 0, gen::ST_COUNT - 1);
		if (friche != gen::isFricheStyle(style))  // (v2 FRICHE) a rack GEN in the other's style: this machine's own
			style = styleIn(style);
		// (r2, J2) An empty BRUME: this GEN lays a whole atmosphere (Target
		// ALL for this draw only, as ROSEE does); the Target stays as set.
		const int tg = machineEmpty() ? gen::TG_ALL : (tgAsk >= 0 && tgAsk < gen::TG_COUNT ? tgAsk : genSet.target);  // (lot 0812F, scenes) the rack's target first
		tgAsk = -1;
		keepState(what && what[0] ? what : "GEN");
		int target = engine.current >= 0 && engine.scene[engine.current].used ? engine.current : -1;
		// (patterns32) an empty scene of the page shown (its buttons show it), as on the eight of before
		const int first = session::shownPage() * session::kScenesPerPage;
		for (int s = first; s < first + session::kScenesPerPage && s < kScenes && target < 0; s++)
			if (!engine.scene[s].used)
				target = s;
		materialNow(genBase);
		const auto write = [&](uint32_t sd) {
			// (ultime) Its Target (ALL as before) and its engines (CLASSIC as before).
			gen::generate(genOut, genBase, genSet.voyage && tg == gen::TG_ALL ? target : -1, sd, style, amount, tg, genSet.pool, genSet.bars - 2);
			if (gen::isFricheStyle(style))  // (lot2012 rosee4) shapes that are not euclidean, accents
			{
				if (tg != gen::TG_SOUND)  // (corr3) SOUND: the gates stay
					friche::genShapes(genOut.a.pulse, sd, gen::fricheIndex(style), core::meter::id());  // (lot2012 mesure3) in the meter
				if (tg != gen::TG_SOUND && engine.fin.life)
					friche::genAccents(genOut.a.pulse, sd, gen::fricheIndex(style), core::meter::id());  // (lot 27)
				if (tg == gen::TG_ALL)
					friche::genDrift(genOut.a.pulse, sd, gen::fricheIndex(style));  // (lot 2512, machines)
			}
			gen::libertyMaterial(genOut, sd, tg, core::libertyDose(genLiberty, style == gen::ST_BFREE), style, genSet.pool);  // (lot2012 liane) + the engines  // (lot 1212 styles) LIBERTE
		};
		write(seed);
		if (tg != gen::TG_SOUND && engine.fin.life) {
			// (lot 27) Not the engines (Target ALL) nor the gates (FRICHE) of one of the last four GEN: a few
			// seeds further when they come back. A seed the rack asks for is played as it is.
			uint32_t sd = seed;
			const auto again = [&] { return (tg == gen::TG_ALL && lastKinds.has(kindsOf(genOut.a))) || (friche && lastGates.has(gatesOf(genOut.a))); };
			int t = 0;
			for (; ownSeed && t < 8 && again(); t++)
				write(sd = core::genfresh::mix(sd + 0x9E3779B9u, 0x47454E46u) | 1u);
			if (t == 8 && again())
				write(sd = seed);
			if (tg == gen::TG_ALL)
				lastKinds.add(kindsOf(genOut.a));
			lastGates.add(gatesOf(genOut.a));
		}
		keepLayers(genOut.a);  // (ultime v2) KEEP
		// (lot 0812C, C7) A GEN of notes: the chord of its style for that atmosphere.
		if (tg != gen::TG_SOUND)
			genOut.a.degree = static_cast<int8_t>(gen::chordDegree(style, target));
		if (tg != gen::TG_SOUND)  // (corrfiltres, S7) in a register its engines sound in (SOUND: the notes stay)
			gen::raiseRegister(genOut.a, *engine.ctx.scale, engine.ctx.root, genKeep);
		if (tg != gen::TG_NOTES && engine.fin.life)  // (lot 30)
			gen::openPs3100(genOut.a, *engine.ctx.scale, engine.ctx.root, genKeep);
		if (target >= 0) {
			engine.handDrop(target);  // (2026-11-05) GEN stores by hand
			engine.scene[target] = genOut.a;
			previous = engine.current;
			engine.current = target;
		}
		playMaterial(genOut, target, tg != gen::TG_NOTES);  // (corr melodie, M14)
		engine.sceneSerial++;
		mutated = false;
		queued = -1;
		// (r2, S4) a GEN at the level of the factory atmospheres; (2026-11-17, fix)
		// Target NOTES too (the notes move the level as much: 13 dB from a GEN to
		// the next, and NOTES is a new BRUME's Target).
		if (genSet.level > 0) {
			uint8_t drawn = 0;
			for (int l = 0; l < kLayers; l++)
				if (genOut.a.notes[l] && !((genKeep >> l) & 1))
					drawn = static_cast<uint8_t>(drawn | (1u << l));
			genTrim.target = static_cast<float>(genSet.levelLufs()) + gen::fricheHardDb(style);  // (corr melodie, M15)
			genTrim.start(drawn);
			if (friche && gen::fricheHard(style)) {  // (corr2 melodie, M16) their drones swell for 20 bars:
				genTrim.window = GenTrim::kLongWindow;  // listened longer, on a longer memory (the breath
				genTrim.memory = GenTrim::kLongMemory;  // under 4 s stays): 3.7 LU of drift without a gesture
			}
			mutTrim = false;  // (r4)
			genTrimSerial = engine.sceneSerial;
			genTrimScene = engine.current;
			morphTrim = MT_OFF;  // (lot1512 niveaux, M16)
			genTrim.upDb = GenTrim::kMaxUp;
		}
		if (target >= 0)
			guide.say("GEN %s>%s%s", gen::styleName(style), session::sceneTag(target), genSet.voyage ? " +VOYAGE" : "");  // (v6) under 34 characters
		else
			guide.say("GEN %.12s: Dup+scene = keep", gen::styleName(style));
	}
	/// (r2, S4) GEN at the level of the factory atmospheres (brume/GenLevel.hpp):
	/// listened to once settled, its layers' LEVEL moved once. Another
	/// atmosphere (a scene, GEN, the voyage) or MUTATE: nothing done.
	GenTrim genTrim;
	/// (v10) What Gen Lvl shows: the output's LUFS, the trim's target less the
	/// master's 4 dB it listens before (kBack below).
	static constexpr int kGenLvlShown = -4;
	uint32_t genTrimSerial = 0;
	int genTrimScene = -1;
	// (lot1512 niveaux, M16) FRICHE ((lot 27) and a new BRUME): a GEN whose morph moves the LEVELs. The trim waited for the
	// end of the morph (2 to 4 bars) and FRICHE's first bars came 2 to 5 LU over the rest (TEKNO
	// -18.3 / -18.1 / -15.4, then -20 to -22). Now it listens from the GEN and holds the level of
	// what plays (the morph's mix of the two) at its target: its factor goes on both ends of the
	// morph of each LEVEL drawn (the morph itself unchanged); at the morph's end the LEVEL is
	// where the trim has it and it goes on as before. The hand on a LEVEL meanwhile: it stops.
	enum MorphTrim { MT_OFF, MT_ON, MT_DONE };
	int morphTrim = MT_OFF;
	float mtFrom[kLayers] = {}, mtTo[kLayers] = {}, mtLevel[kLayers] = {};
	bool morphTrimTick() {
		if (morphTrim == MT_OFF) {
			for (int l = 0; l < kLayers; l++) {
				const int id = pA(l, A_LEVEL);
				mtFrom[l] = engine.morph.from[id];
				mtTo[l] = mtLevel[l] = engine.morph.to[id];
			}
			morphTrim = MT_ON;
		}
		for (int l = 0; l < kLayers; l++)
			if (((genTrim.layers >> l) & 1) && engine.morph.held[pA(l, A_LEVEL)]) {  // the hand
				genTrim.stop();
				genTrim.upDb = GenTrim::kMaxUp;
				morphTrim = MT_OFF;
				return true;
			}
		genTrim.upDb = 0.f;  // up once the morph is there
		if (!friche && engine.fin.life)  // (lot 30) BRUME: little by little from its middle (a bed left at -28 to -34 for 5 s, then up at once)
			genTrim.upDb = GenTrim::kMaxUp * gen::clampTo((engine.morph.t - 0.4f) / 0.4f, 0.f, 1.f);
		if (morphTrim == MT_ON) {
			constexpr float kBack = 2.2f / Space::kMasterGain;
			genTrim.tick(engine.outL * kBack, engine.outR * kBack, [&](int l) -> float& { return mtLevel[l]; });
			if (genTrim.done)
				morphTrim = MT_DONE;  // landed before the morph's end: stored at its end
		}
		for (int l = 0; l < kLayers; l++)
			if (((genTrim.layers >> l) & 1) && mtTo[l] > 1e-6f) {
				const int id = pA(l, A_LEVEL);
				engine.morph.from[id] = engine.morph.there[l] ? mtLevel[l] : mtFrom[l] * (mtLevel[l] / mtTo[l]);
				engine.morph.to[id] = mtLevel[l];
			}
		return true;
	}
	/// After the morph: the LEVELs as the trim has them (the same value to the bit), then as before.
	void morphTrimEnd() {
		genTrim.upDb = GenTrim::kMaxUp;
		// it listens a whole window from here, as it did after the morph before (the swell that comes
		// after: FULL-ON's, 1.7 dB at bar 6)
		if (genTrim.state == GenTrim::MEASURE)
			genTrim.window = genTrim.t + genTrim.window;
		for (int l = 0; l < kLayers; l++)
			if ((genTrim.layers >> l) & 1) {
				const int id = pA(l, A_LEVEL);
				if (std::fabs(engine.knob[id] - mtLevel[l]) < 1e-5f)
					engine.knob[id] = mtLevel[l];
			}
		if (morphTrim == MT_DONE) {
			genTrim.done = false;
			for (int l = 0; l < kLayers; l++)
				if (((genTrim.layers >> l) & 1) && !mutTrim && genTrimScene >= 0 && genTrimScene < kScenes && engine.scene[genTrimScene].used)
					engine.scene[genTrimScene].param[pA(l, A_LEVEL)] = engine.knob[pA(l, A_LEVEL)];
		}
		morphTrim = MT_OFF;
	}
	/// (corrlis) The level of a GEN (or a MUTATE) still sought when the patch is saved: it goes on
	/// once read, where it was. Nothing under way: no text, a patch as before.
	template <typename A>
	void levelKeep(A& a) {
		genTrim.keep(a);
		a(genTrimScene), a(mutTrim), a(morphTrim), a(mtFrom), a(mtTo), a(mtLevel);
	}
	std::string levelSave() {
		core::KeepOut o;
		if ((genTrim.busy() || morphTrim == MT_DONE) && engine.sceneSerial == genTrimSerial)
			levelKeep(o);
		return o.text;
	}
	/// After load(). A LEVEL that is not where it was left: the hand's, nothing moves.
	void levelLoad(const char* text) {
		core::KeepIn in(text);
		levelKeep(in);
		bool ok = in.whole() && genTrimScene < kScenes && morphTrim >= MT_OFF && morphTrim <= MT_DONE;
		if (ok && morphTrim == MT_OFF && !(genTrim.state == GenTrim::SETTLE && genTrim.t == 0.f))
			for (int l = 0; l < kLayers; l++)
				if ((genTrim.layers >> l) & 1)
					ok = ok && core::keptValue(engine.knob[pA(l, A_LEVEL)], genTrim.set[l]);
		genTrimSerial = engine.sceneSerial;
		genTrim.done = false;
		if (!ok) {
			genTrim.stop();
			genTrim.upDb = GenTrim::kMaxUp;
			morphTrim = MT_OFF;
			mutTrim = false;
		}
	}
	void genTrimTick() {
		if (morphTrim != MT_OFF && !engine.morph.active)  // (lot1512 niveaux, M16)
			morphTrimEnd();
		// (corr melodie, M14) A morph that leaves the LEVELs where they are (a GEN of NOTES:
		// the sound kept, the notes change): the trim listens from the start and leads the
		// LEVELs (the morph holds off them). It waited for the end of the morph (8 s): the new
		// notes played that long at the trim of the GEN before (+2 to +9.8 LU at the second GEN).
		bool levelsStill = engine.morph.active && genTrim.busy();
		for (int l = 0; l < kLayers && levelsStill; l++)
			if ((genTrim.layers >> l) & 1) {
				const int id = pA(l, A_LEVEL);
				levelsStill = engine.morph.held[id] || engine.morph.from[id] == engine.morph.to[id];
			}
		if (levelsStill)
			for (int l = 0; l < kLayers; l++)
				if ((genTrim.layers >> l) & 1)
					engine.morph.held[pA(l, A_LEVEL)] = true;
		// (lot 27) BRUME too: during its morph a GEN was left as it came, up to 11 dB over, for 8 s, then
		// went down at once.
		if ((friche || engine.fin.life) && engine.morph.active && !levelsStill && (genTrim.busy() || morphTrim == MT_DONE) && engine.sceneSerial == genTrimSerial &&
		    engine.current == genTrimScene && !(mutated && !mutTrim) && morphTrimTick())  // (lot1512 niveaux, M16)
			return;
		if (engine.morph.active && !levelsStill && genTrim.state == GenTrim::SETTLE && genTrim.t == 0.f)
			return;  // it glides in over MORPH: listen once it is there
		if (engine.sceneSerial != genTrimSerial || (mutated && !mutTrim) || engine.current != genTrimScene || (engine.morph.active && !levelsStill)) {
			genTrim.stop();
			return;
		}
		// (2026-11-17, fix) Heard before the -4 dB of the master (Space::kMasterGain):
		// Gen Lvl keeps its scale, a GEN lands where the factory atmospheres are.
		constexpr float kBack = 2.2f / Space::kMasterGain;
		genTrim.tick(engine.outL * kBack, engine.outR * kBack, [&](int l) -> float& { return engine.knob[pA(l, A_LEVEL)]; });
		if (genTrim.done) {
			genTrim.done = false;
			for (int l = 0; l < kLayers; l++)
				if ((genTrim.layers >> l) & 1) {
					engine.handMoved(pA(l, A_LEVEL));
					// (corrjeu, S14) a GEN is in its scene; a MUTATE only plays: the scene keeps its LEVELs
					if (!mutTrim && genTrimScene >= 0 && genTrimScene < kScenes && engine.scene[genTrimScene].used)
						engine.scene[genTrimScene].param[pA(l, A_LEVEL)] = engine.knob[pA(l, A_LEVEL)];
				}
		}
	}
	/// The rack's GEN (Session, wave 2): (seed, style, amount = density, the entry of Undo).
	void rackGen(uint32_t seed, int style, float amount, const char* undoLabel) { genApply(seed, style, amount, undoLabel); }
	/// (lot 0812F, scenes) The rack's target for the next genApply (-1: Target), it waits with the GEN.
	int tgAsk = -1;
	/// (lot 0812F, scenes) The rack's GEN into atmosphere `s` that does not
	/// play (Session, a scene held + Shift + New): drawn from what that scene
	/// holds (an empty one: from what plays), in style `style` (-1 the one set;
	/// it stays set, as the rack's GEN of what plays), the rack's seed and
	/// target (-1: Target), the layers KEPT as that scene has them, its chord;
	/// written at once (stored by hand), never played, no voyage drawn (its
	/// locks are the machine's); one entry of Undo. False: `s` plays.
	gen::Material intoBase, intoOut;
	bool genInto(int s, uint32_t seed, int style, int target) {
		if (s < 0 || s >= kScenes || (s == engine.current && !engine.resting))
			return false;
		if (style >= 0 && style < gen::ST_COUNT)
			genSet.style = styleIn(style);
		const int st = genSet.style;
		keepF("rack GEN > atmosphere %s", session::sceneTag(s));
		if (engine.scene[s].used) {
			intoBase.a = engine.scene[s];
			std::memcpy(intoBase.locks, engine.voyLock, sizeof(intoBase.locks));
		}
		else
			materialNow(intoBase);
		intoBase.level = engine.fin.life;  // (lot 27)
		const int tg = machineEmpty() ? gen::TG_ALL : (target >= 0 && target < gen::TG_COUNT ? target : genSet.target);
		uint32_t sd = seed ? seed : genSeed;
		gen::generate(intoOut, intoBase, -1, nextSeed(sd), st, genSet.density, tg, genSet.pool, genSet.bars - 2);
		if (gen::isFricheStyle(st))  // (lot2012 rosee4) shapes that are not euclidean, accents
		{
			if (tg != gen::TG_SOUND)  // (corr3)
				friche::genShapes(intoOut.a.pulse, sd, gen::fricheIndex(st), core::meter::id());  // (lot2012 mesure3)
			if (tg != gen::TG_SOUND && engine.fin.life)
				friche::genAccents(intoOut.a.pulse, sd, gen::fricheIndex(st), core::meter::id());  // (lot 27)
			if (tg == gen::TG_ALL)
				friche::genDrift(intoOut.a.pulse, sd, gen::fricheIndex(st));  // (lot 2512, machines)
		}
		gen::libertyMaterial(intoOut, sd, tg, core::libertyDose(genLiberty, st == gen::ST_BFREE), st, genSet.pool);  // (lot2012 liane) + the engines  // (lot 1212 styles) LIBERTE
		for (int l = 0; l < kLayers; l++)  // KEEP: the layers kept as that atmosphere has them
			if ((genKeep >> l) & 1)
				keepLayerOf(intoOut.a, intoBase.a, l);
		if (tg != gen::TG_SOUND)
			intoOut.a.degree = static_cast<int8_t>(gen::chordDegree(st, s));
		if (tg != gen::TG_SOUND)  // (corrfiltres, S7)
			gen::raiseRegister(intoOut.a, *engine.ctx.scale, engine.ctx.root, genKeep);
		if (tg != gen::TG_NOTES && engine.fin.life)  // (lot 30)
			gen::openPs3100(intoOut.a, *engine.ctx.scale, engine.ctx.root, genKeep);
		intoOut.a.used = true;
		engine.handDrop(s);  // a GEN stores by hand
		engine.scene[s] = intoOut.a;
		guide.say("GEN %.8s>%s (not played)", gen::styleName(st), session::sceneTag(s));
		return true;
	}
	/// Shift + New (let go), the panel's GEN: a new seed; `style` >= 0 (a pad
	/// of the bottom row): that style, kept on PAS 3/3.
	void genPress(int style = -1) {
		if (style >= 0 && style < gen::ST_COUNT)
			genSet.style = styleIn(style);
		if (engine.resting) {  // (corr3) GEN brings the machine back (the rack's does not: Brume.cpp, rackGen)
			if (onTheBar())
				wakeOnBar = true;
			else
				wake();
		}
		if (onTheBar()) {  // (ultime) on the bar; (r1) while it plays
			pendWhat = PEND_GEN;
			guide.say("GEN %.13s > ... on the bar", gen::styleName(genSet.style));
			return;
		}
		genApply(nextSeed(genSeed), genSet.style, genSet.density, "GEN", true);
	}

	/// Notes from outside, every sample (the module: V/OCT + GATE, or the link
	/// of a driver next door): channel n plays row n of the layer Notes in
	/// names, at its own pitch, with its velocity, bend and pressure.
	void notesIn(const core::NoteFrame& f, bool driven) {
		int L = clampi(engine.extInt(X_NOTEIN), 0, kLayers - 1);
		auto off = [&](int layer) {
			keys.feedExpressive(false, f, [](int, int, float) {}, [&](int ch, int) { engine.noteOff(layer, ch & 7); }, [](int, float) {}, [](int, float) {});
		};
		if (noteLayer >= 0 && noteLayer != L)
			off(noteLayer);
		noteLayer = L;
		keys.feedExpressive(
		    driven, f, [&](int ch, int note, float vel) { engine.noteOnExt(L, ch & 7, static_cast<float>(note), 0.35f + 0.65f * (vel > 0.f ? clamp01(vel) : 0.8f)); },
		    [&](int ch, int) { engine.noteOff(L, ch & 7); },
		    [&](int ch, float semis) {
			    brume::Voice& v = engine.voice[L][ch & 7];
			    if (v.ext)
				    v.extSemis = static_cast<float>(keys.note[ch]) + semis;
		    },
		    [&](int ch, float p) { engine.setPressure(L, ch & 7, p); });
	}

	/// Time passes (call it at every sample with 1 / rate, or with a block).
	void advance(float dt) {
		guide.advance(dt);
		undo.advance(dt);
		if (repeatDown)
			repeatFor += dt;  // (2026-11-05) Repeat held: FREEZE only while held
		for (int i = 0; i < push::kPadCount; i++)
			if (padHeld[i])
				padFor[i] += dt;
		for (int s = 0; s < kScenes; s++) {
			if (!sceneDown[s] || sceneStored[s] || sceneTaken[s] || sceneFull[s])
				continue;
			sceneHeld[s] += dt;
			if (sceneHeld[s] >= kHoldSeconds) {
				if (!holdStores(s)) {
					sceneFull[s] = true;
					holdScene(s);  // says it
					continue;
				}
				sceneStored[s] = true;
				storeWas = engine.scene[s];  // (2026-11-04) put back if the hold becomes a chain
				storeWasScene = s;
				storeWasCurrent = engine.current;
				storeWasKept = (engine.handKept >> s) & 1u;
				storeScene(s);
			}
		}
	}

	/// The transport, at every sample.
	/// (v10) Core's transport reset. Stop with the clock already stopped = Core's
	/// TAILS EMPTIED (as FORET, RACINE, ORAGE...): the space and the inserts' tails
	/// too, judged a millisecond later (a Play resets the clock as well). An
	/// infinite space (Nebula, Decay INF) rang on for ever after every note.
	void onTransportReset() {
		if (!running)
			stopAgain = 48;
	}
	int stopAgain = 0;
	/// (lot 0812F finitions) Core's PANIC: TAILS (the space, the inserts), no message.
	void panic() {
		engine.space.cutTails();
		engine.ins.flush();
		for (core::Insert& li : engine.layerIns)
			li.flush();
	}
	/// (lot36) PANIC of the window: the drones let go (one entry of Undo brings their notes back), the space cut.
	void hush() {
		if (engine.anyOn())
			keepState("the notes of every layer");
		engine.hush();
		panic();
	}
	void setRunning(bool run) {
		const bool changed = running != run;
		if (running && !run)
			chain.start(engine.current);  // (2026-11-04) the bars count again from the next start
		running = run;
		if (!run && wakeOnBar)
			wake();
		if (!run && queued >= 0)
			launch(queued);
		if (!run && pendingGen())  // (ultime) the clock stops: what waited comes now
			firePending();
		// A pending scene or GEN can call noteOn(), which un-parks a voice.
		// Park those notes too, once, leaving manual playing available.
		if (changed)
			engine.transportChanged(run);
	}

	/// The Push went to another instrument: nothing stays held.
	void releaseAll() {
		shift = deleteHeld = duplicateHeld = accentHeld = false;
		muteHeld = soloHeld = false;  // (2026-11-05)
		if (fillHeld) {               // (FINAL) Shift + Accent held as the Push leaves: the FILL ends
			fillHeld = false;
			fillUpdate();
		}
		if (repeatDown) {             // Repeat held as the Push leaves: let go
			repeatDown = false;
			if (repeatTurnedOn && repeatFor >= kTapSeconds && engine.freeze.held)
				freezePress();
		}
		newHeld = genArmed = false;
		voyHeld = -1;
		touched = -1;
		for (int i = 0; i < push::kPadCount; i++)
			if (padHeld[i]) {
				padHeld[i] = false;
				padWasOn[i] = false;  // a press that leaves: the note stays
				padPressureTo(i, 0.f);
				padKey[i] = -1;
			}
		for (int s = 0; s < kScenes; s++)
			sceneDown[s] = false;
		stripTouched = false;
		mod.learning = -1;
		liveSet.learning = -1;
		liveSet.untouch();
		guide.release();
	}

	// --- Browse -----------------------------------------------------------------------------
	// (2026-11-04) The sounds page (scene button 6 since patterns32:
	// the 32 scenes take buttons 2-5) starts with EMPTY (layerEmpty).
	// (ultime) Then, on the same page (nothing moved): "? DICE" (an engine and
	// one of its sounds at random for the selected layer) and "? SOUND" (a
	// sound of its engine at random). No position of Browse is saved.
	static constexpr int kBrowseDice = factory::kCount + kScenes + 1 + kSoundsPerKind;
	int browseCount() const { return kBrowseDice + 2; }
	int browseCurrent() const { return engine.current >= 0 ? factory::kCount + engine.current : -1; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const {
		if (index < factory::kCount) {
			std::snprintf(id, idSize, "F%d", index + 1);
			std::snprintf(name, nameSize, "%s", factoryTable()[index].name);
		}
		else if (index < factory::kCount + kScenes) {
			int s = index - factory::kCount;
			std::snprintf(id, idSize, "%s", session::sceneTag(s));
			std::snprintf(name, nameSize, "%s", engine.scene[s].used ? engine.scene[s].name : "empty");
		}
		else if (index == factory::kCount + kScenes) {
			std::snprintf(id, idSize, "L%d.0", selected + 1);
			std::snprintf(name, nameSize, "EMPTY");
		}
		else if (index >= kBrowseDice) {  // (ultime)
			std::snprintf(id, idSize, "L%d.?%d", selected + 1, index - kBrowseDice + 1);
			std::snprintf(name, nameSize, "%s", index == kBrowseDice ? "? DICE" : "? SOUND");
		}
		else {
			int i = index - factory::kCount - kScenes - 1;
			std::snprintf(id, idSize, "L%d.%d", selected + 1, i + 1);
			std::snprintf(name, nameSize, "%s", sound(engine.layer[selected].want, i).name);
		}
	}
	void browsePageName(int page, char* out, size_t size) const {
		if (page == 0)
			std::snprintf(out, size, "factory atmospheres");
		else if (page >= 1 && page <= kScenes / 8)  // (patterns32) A1-A8 ... D1-D8
			std::snprintf(out, size, "scenes %c1-%c8", session::pageLetter(page - 1), session::pageLetter(page - 1));
		else
			std::snprintf(out, size, "L%d %s sounds", selected + 1, kindName(engine.layer[selected].want));
	}
	void browseLoad(int index) {
		if (index < factory::kCount) {
			keepState("atmosphere loaded");
			engine.keepLeaving(engine.voyageStep);  // AUTO STORE: the atmosphere left keeps what it played
			previous = engine.current;
			engine.current = -1;
			if (engine.resting)
				wake();  // (corr3) called by hand: heard
			engine.morphTo(factoryTable()[index], engine.morphSeconds(), -1, false);  // the insert stays
			genSet.style = atmosGenStyle(index);  // (v9 gen browse) GEN's style follows (in the Undo above)
			if (reverbInfinite(factoryTable()[index].param[pG(G_REV_DECAY)]))  // (v6) Nebula: its space never ends
				guide.say("F%d %.10s INF  GEN %.10s", index + 1, factoryTable()[index].name, gen::styleName(genSet.style));
			else
				guide.say("F%d %.9s  GEN style: %.9s", index + 1, factoryTable()[index].name, gen::styleName(genSet.style));
		}
		else if (index < factory::kCount + kScenes)
			askScene(index - factory::kCount, true);
		else if (index == factory::kCount + kScenes)
			layerEmpty(selected);
		else if (index >= kBrowseDice)
			browseDice(index == kBrowseDice);
		else {
			keepState("a layer's sound");
			int kind = engine.layer[selected].want, i = index - factory::kCount - kScenes - 1;
			loadSoundByHand(kind, i, engine.native[selected][kind]);  // (lot 0812B) at the level of the others
			engine.handMovedSound(selected);  // (corr3) a morph leaves it so
			guide.say("L%d %s: %s", selected + 1, kindName(kind), sound(kind, i).name);
		}
	}

	/// (ultime) Browse "? DICE" (`engineToo`): the selected layer takes an
	/// engine at random (one it may take: the grains and the tape stay where
	/// they are) and one of its sounds; "? SOUND": a sound of its engine. One
	/// entry of Undo; the engine swaps in its usual fade.
	uint32_t diceRng = 0x51ED270Bu;
	int diceBelow(int n) {
		diceRng ^= diceRng << 13;
		diceRng ^= diceRng >> 17;
		diceRng ^= diceRng << 5;
		return n <= 1 ? 0 : static_cast<int>((diceRng >> 8) % static_cast<uint32_t>(n));
	}
	void browseDice(bool engineToo) {
		keepState(engineToo ? "dice: engine and sound" : "dice: a sound");
		int l = selected, kind = engine.layer[l].want;
		if (engineToo) {
			int cand[K_COUNT], n = 0;
			for (int k = 0; k < K_COUNT; k++)
				if (k != kind && engine.mayTake(l, k))
					cand[n++] = k;
			if (n)
				kind = cand[diceBelow(n)];
		}
		int snd = diceBelow(kSoundsPerKind);
		loadSoundByHand(kind, snd, engine.native[l][kind]);  // (lot 0812B)
		engine.handMovedSound(l);  // (corr3) a morph leaves it so
		if (kind != engine.layer[l].want) {
			k(pB(l, B_ENGINE)) = static_cast<float>(kind);
			engine.handMoved(pB(l, B_ENGINE));
			engine.requestKind(l, kind);
		}
		guide.say("? DICE L%d: %.11s %.11s", l + 1, kindName(kind), sound(kind, snd).name);
	}

	// --- the bank (User, core/UserBank.hpp): the atmosphere as it plays ------------------
	void userCapture() {
		engine.snapshot(userSnap);
		std::snprintf(userSnap.name, sizeof(userSnap.name), "%s", engine.current >= 0 ? engine.scene[engine.current].name : "drone");
	}
	/// Audio thread: an atmosphere of the bank (userIn), with the morph; Undo takes it back.
	void userApply() {
		keepState("user atmosphere loaded");
		engine.keepLeaving(engine.voyageStep);  // AUTO STORE: the atmosphere left keeps what it played
		previous = engine.current;
		engine.current = -1;
		if (engine.resting)
			wake();  // (corr3) called by hand: heard
		if (friche && !userIn.pulse.on)
			userIn.pulse = engine.pulse;  // (v2 FRICHE) an atmosphere with no pulse (BRUME's): FRICHE keeps its own
		engine.morphTo(userIn, engine.morphSeconds(), -1);
		guide.say("%s loaded: hold empty = keep", userIn.name);
	}
	/// An atmosphere as one line of text: "brumeA 1 <name> <params> <notes> <natives>".
	static std::string atmosText(const Atmos& a) {
		std::string out = "brumeA 1 ";
		char name[9];
		std::snprintf(name, sizeof(name), "%s", a.name[0] ? a.name : "-");
		for (char& c : name)
			if (c == ' ')
				c = '_';
		out += name;
		putFloats(out, a.param, kParamCount);
		char b[16];
		for (int l = 0; l < kLayers; l++) {
			std::snprintf(b, sizeof(b), " %d", a.notes[l]);
			out += b;
		}
		for (int l = 0; l < kLayers; l++)
			putFloats(out, a.native[l], kNativeMax);
		if (a.pulse.on) {  // (v2 FRICHE)
			float pv[friche::kPulseFloats];
			friche::pulseTo(a.pulse, pv);
			out += " pulse";
			putFloats(out, pv, friche::kPulseFloats);
			if (friche::anyAcc(a.pulse)) {  // (lot2012 rosee4) the steps' levels; absent = full
				float av[friche::kAccFloats];
				friche::accTo(a.pulse, av);
				out += " pacc";
				putFloats(out, av, friche::kAccFloats);
			}
			if (friche::anyDrift(a.pulse)) {  // (lot 2512, machines) DRIFT; absent = none
				out += " pdrift";
				putFloats(out, a.pulse.drift, kLayers);
			}
		}
		if (anyKey(a)) {  // (2026-12-01)
			out += " keys";
			putKeys(out, a.key);
		}
		if (layerFiltUsed(a.filt)) {  // (lot2012 filtres) last: a reader of before stops before it
			float fv[kLayerFiltFloats];
			layerFiltTo(a.filt, fv);
			out += " lfilt";
			putFloats(out, fv, kLayerFiltFloats);
		}
		if (layerXfmUsed(a.filt)) {  // (lot2012 restes3) after: a reader of before stops before it
			out += " lxfm";
			putFloats(out, a.filt.xfm, kLayers);
		}
		if (layerFenvUsed(a.filt)) {  // (corrfiltres) after: a reader of before stops before it
			out += " lfenv";
			putFloats(out, a.filt.env, kLayers);
		}
		std::snprintf(b, sizeof(b), " adeg %d", static_cast<int>(a.degree));  // CHORDS: after, a reader of before stops before it
		out += b;
		if (layerShapeUsed(a.filt)) {  // (29/12) after: a reader of before stops before it
			out += " lshape";
			layerShapeTo(a.filt, out);
		}
		if (layerToneUsed(a.filt)) {  // (29/12) after too
			float tv[kLayerToneFloats];
			layerToneTo(a.filt, tv);
			out += " ltone";
			putFloats(out, tv, kLayerToneFloats);
		}
		return out;
	}
	/// (2026-12-01) The notes of the KEYS view, 64 numbers (written only when there are any).
	static void putKeys(std::string& out, const uint8_t key[kLayers][kRows]) {
		char b[8];
		for (int l = 0; l < kLayers; l++)
			for (int r = 0; r < kRows; r++) {
				std::snprintf(b, sizeof(b), " %d", key[l][r]);
				out += b;
			}
	}
	static uint8_t keyFrom(double v) { return v >= 1.0 && v <= kKeyMax ? static_cast<uint8_t>(v) : 0; }
	static bool atmosFromText(const char* text, Atmos& a) {
		if (!text || std::strncmp(text, "brumeA 1 ", 9))
			return false;
		const char* p = text + 9;
		int n = 0;
		while (*p && *p != ' ' && n < 8)
			a.name[n++] = *p == '_' ? ' ' : *p, p++;
		a.name[n] = 0;
		while (*p && *p != ' ')
			p++;
		char* end = nullptr;
		bool ok = true;
		auto num = [&]() -> double {
			double v = std::strtod(p, &end);
			if (end == p) {
				ok = false;
				return 0.0;
			}
			p = end;
			return v;
		};
		for (int i = 0; i < kParamCount; i++)
			a.param[i] = static_cast<float>(num());
		for (int l = 0; l < kLayers; l++)
			a.notes[l] = static_cast<uint8_t>(num());
		for (int l = 0; l < kLayers; l++)
			for (int i = 0; i < kNativeMax; i++)
				a.native[l][i] = static_cast<float>(num());
		// (v2 FRICHE) The pulse, when the text has one (absent: off, as before).
		a.pulse = friche::Pulse();
		while (*p == ' ')
			p++;
		if (ok && !std::strncmp(p, "pulse", 5)) {
			p += 5;
			float pv[friche::kPulseFloats];
			for (float& v : pv)
				v = static_cast<float>(num());
			if (ok)
				friche::pulseFrom(a.pulse, pv);
			while (*p == ' ')
				p++;
			if (ok && !std::strncmp(p, "pacc", 4)) {  // (lot2012 rosee4) the steps' levels
				p += 4;
				float av[friche::kAccFloats];
				for (float& v : av)
					v = static_cast<float>(num());
				if (ok)
					friche::accFrom(a.pulse, av);
				while (*p == ' ')
					p++;
			}
			if (ok && !std::strncmp(p, "pdrift", 6)) {  // (lot 2512, machines)
				p += 6;
				float dv[kLayers];
				for (float& v : dv)
					v = static_cast<float>(num());
				if (ok)
					friche::driftFrom(a.pulse, dv);
			}
		}
		// (2026-12-01) The KEYS view's notes, when the text has them (absent: the field's).
		std::memset(a.key, 0, sizeof(a.key));
		while (*p == ' ')
			p++;
		if (ok && !std::strncmp(p, "keys", 4)) {
			p += 4;
			for (int l = 0; l < kLayers; l++)
				for (int r = 0; r < kRows; r++)
					a.key[l][r] = keyFrom(num());
			tidyKeys(a);
		}
		// (lot2012 filtres) The layers' own filters, when the text has them (absent: the Tone).
		a.filt = brume::LayerFilt();
		while (*p == ' ')
			p++;
		if (ok && !std::strncmp(p, "lfilt", 5)) {
			p += 5;
			float fv[kLayerFiltFloats];
			for (float& v : fv)
				v = static_cast<float>(num());
			if (ok)
				layerFiltFrom(a.filt, fv);
		}
		while (*p == ' ')
			p++;
		if (ok && !std::strncmp(p, "lxfm", 4)) {  // (lot2012 restes3)
			p += 4;
			float xv[kLayers];
			for (float& v : xv)
				v = static_cast<float>(num());
			if (ok)
				for (int l = 0; l < kLayers; l++)
					a.filt.xfm[l] = clampXfm(xv[l]);
		}
		while (*p == ' ')
			p++;
		if (ok && !std::strncmp(p, "lfenv", 5)) {  // (corrfiltres)
			p += 5;
			float ev[kLayers];
			for (float& v : ev)
				v = static_cast<float>(num());
			if (ok)
				for (int l = 0; l < kLayers; l++)
					a.filt.env[l] = clampFenv(ev[l]);
		}
		layerToneRest(a.filt);  // (29/12) not heard before on the Tone: only "ltone" says it
		while (*p == ' ')
			p++;
		if (ok && !std::strncmp(p, "adeg", 4)) {  // absent (a text of before): `a` keeps the degree it had
			p += 4;
			a.degree = static_cast<int8_t>(clampi(static_cast<int>(num()), -12, 12));
		}
		while (*p == ' ')
			p++;
		if (ok && !std::strncmp(p, "lshape", 6)) {  // (29/12)
			p += 6;
			layerShapeFrom(a.filt, num);
		}
		while (*p == ' ')
			p++;
		if (ok && !std::strncmp(p, "ltone", 5)) {  // (29/12)
			p += 5;
			float tv[kLayerToneFloats];
			for (float& v : tv)
				v = static_cast<float>(num());
			if (ok)
				layerToneFrom(a.filt, tv);
		}
		a.used = true;
		return ok;
	}

	// --- the editor of the panel (core/Editor.hpp) ------------------------------------------
	/// Audio thread: what the panel's editor asked, in order, each with its Undo
	/// (a drag of the mouse = one entry, as a gesture of an encoder).
	int takeEditorAsks() {
		core::EditAsk e;
		int n = 0;
		while (editor.take(e)) {
			editorAsk(e);
			n++;
		}
		return n;
	}
	/// A control set from the panel (its ref, core::EditCell::t.ref): as an
	/// encoder sets it (handMoved, the engine of a layer only when it may take it).
	void editorSet(int ref, float v) {
		if (ref >= kEditShape && ref < kEditRefs) {  // (29/12)
			const int l = (ref - kEditShape) / core::shape::SH_COUNT, i = (ref - kEditShape) % core::shape::SH_COUNT;
			core::shape::Set& s = engine.filt.shape[l];
			const float x = core::shape::clampCtl(i, v);
			if (s.v[i] == x)
				return;
			s.v[i] = x;
			if (x == core::shape::kDefs[i].def)
				return;
			s.wake(i, true);
			// the envelope opens a filter that is open already: the Tone comes down half way, or nothing is heard
			if (i <= core::shape::SH_FREL && s.v[core::shape::SH_FAMT] > 0.f && kv(pA(l, A_TONE)) > 0.75f) {
				k(pA(l, A_TONE)) = 0.45f;
				engine.handMoved(pA(l, A_TONE));
			}
			return;
		}
		if (ref >= kEditSurf && ref < kEditShape) {
			surfSet(ref - kEditSurf, v);
			return;
		}
		if (ref >= kEditNative && ref < kEditKind) {
			int l = (ref - kEditNative) / kNativeMax, i = (ref - kEditNative) % kNativeMax, kind = engine.layer[l].want;
			const NativeTable& t = nativeTable(kind);
			if (i >= t.count)
				return;
			const NativeDef& d = t.defs[i];
			v = std::isfinite(v) ? v : d.def;
			if (d.kind == core::DEV_SWITCH || d.kind == core::DEV_NUMBER)
				v = std::round(v);
			engine.native[l][kind][i] = v < d.min ? d.min : (v > d.max ? d.max : v);
			engine.handMovedNative(l, i);  // (v10)
			return;
		}
		if (isMacro(ref)) {
			macroSet((ref - kMacroBase) / kMacros, (ref - kMacroBase) % kMacros, std::isfinite(v) ? v : 0.f);
			return;
		}
		if (isExtra(ref)) {
			const ParamDef& d = extraDef(ref - kExtraBase);
			v = std::isfinite(v) ? v : d.def;
			if (d.stepped)
				v = std::round(v);
			engine.ext[ref - kExtraBase] = v < d.min ? d.min : (v > d.max ? d.max : v);
			return;
		}
		if (ref < 0 || ref >= kParamCount)
			return;
		const ParamDef& d = param(ref);
		v = std::isfinite(v) ? v : d.def;
		if (d.stepped)
			v = std::round(v);
		v = v < d.min ? d.min : (v > d.max ? d.max : v);
		if (ref >= kBBase && ref < kModBase && (ref - kBBase) % B_COUNT == B_ENGINE) {
			int layer = (ref - kBBase) / B_COUNT, kind = static_cast<int>(v);
			if (kind == static_cast<int>(std::lround(kv(ref))))
				return;
			if (!engine.mayTake(layer, kind)) {
				guide.say("L%d: %.13s is on L%d already", layer + 1, kindName(kind), engine.ownerOf(kind) + 1);
				return;
			}
			guide.say("L%d %s: %.8s (%.10s)", layer + 1, kKindTable.list().name(kind), kindName(kind), kindRole(kind));
		}
		k(ref) = v;
		engine.handMoved(ref);
		if (ref == pG(G_ABSORB_SRC))
			sayAbsorb();
	}
#ifdef PUSHRACK_APP
	// --- (app) the steps of its page (core/AppSteps.hpp) -------------------------------------------------------
	// "G0".."G7": a layer. The eight notes it can hold ("no": semitones over its root, kAppOwn: the field's own, none:
	// off; "d": the field's own, to look at) and FRICHE's gate, sixteen steps ("g": 0 closed, else its level).
	// "A": the voyage, eight stages: "s" its atmosphere (-1: skipped), "b" its bars, "lk" its locks.
	// "PN", "PL", "PP": to look at, two a step, four steps an atmosphere: the letters of its name, the level of each layer
	// that holds a note, its gates (fifteen bits; the sixteenth steps in "lk", a bit each: 0x8000 is kNoWord). ----
	enum AppWord { AW_NOTE, AW_OWN, AW_GATE, AW_S, AW_B, AW_LOCKS, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"no", 1.f}, {"d", 1.f}, {"g", 0.01f}, {"s", 1.f}, {"b", 1.f}, {"lk", 1.f}};
	enum AppLine { AL_VOYAGE = kLayers, AL_NAMES, AL_LEVELS, AL_GATES, APP_LINES };
	static constexpr const char* kAppLines[APP_LINES] = {"G0", "G1", "G2", "G3", "G4", "G5", "G6", "G7", "A", "PN", "PL", "PP"};
	static constexpr const char* kAppHeads[2] = {"voy", "part"};  // the stage it is at; how far, in hundredths
	static constexpr int kAppOwn = 1000;
	static_assert(kLayers == 8 && kRows == 8 && kScenes * 4 <= appcore::StepsBoard::kSteps && APP_LINES <= appcore::StepsBoard::kLines, "a line a layer, four steps an atmosphere");
	struct AppWas {  // the voyage before the gesture appWasOf
		float atmos[kVoyageSteps] = {}, bars[kVoyageSteps] = {};
		VoyLock locks[kVoyageSteps][kVoyLocks];
	} appWas;
	int appWasOf = -1;
	void appStep(const core::EditAsk& e) {
		const int l = e.element, i = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (l == AL_VOYAGE)
			appStage(e.a, i, v, e.gesture);
		else if (l >= 0 && l < kLayers)
			appLayer(e.a, l, i, v, e.gesture);
	}
	void appStage(int what, int i, int v, int gesture) {
		if (i < 0 || i >= kVoyageSteps || what == appcore::kStepEnd || what == appcore::kLineMute || what == appcore::kLineSolo)
			return;
		if (appWasOf != gesture) {
			appWasOf = gesture;
			for (int s = 0; s < kVoyageSteps; s++) {
				appWas.atmos[s] = kv(kVoyageStep + s), appWas.bars[s] = kv(kVoyageDur + s);
				for (int n = 0; n < kVoyLocks; n++)
					appWas.locks[s][n] = engine.voyLock[s][n];
			}
		}
		keepGesture(gesture, "voyage");
		switch (what) {
			case appcore::kStepClear:
				k(kVoyageStep + i) = 0.f;
				engine.clearLocks(i);
				break;
			case appcore::kStepCopy:
				if (v >= 0 && v / 128 == AL_VOYAGE && v % 128 < kVoyageSteps) {
					k(kVoyageStep + i) = appWas.atmos[v % 128], k(kVoyageDur + i) = appWas.bars[v % 128];
					for (int n = 0; n < kVoyLocks; n++)
						engine.voyLock[i][n] = appWas.locks[v % 128][n];
				}
				break;
			case AW_S: k(kVoyageStep + i) = static_cast<float>(clampi(v + 1, 0, kScenes)); break;
			case AW_B: k(kVoyageDur + i) = clamp01(std::log2(static_cast<float>(clampi(v, 1, 64))) / 6.f); break;  // voyageBars() the other way
			default: break;
		}
	}
	void appLayer(int what, int l, int i, int v, int gesture) {
		if (what == appcore::kLineMute || what == appcore::kLineSolo) {
			if (what == appcore::kLineMute && (kv(pB(l, B_MUTE)) > 0.5f) != (v != 0))
				panelAction(PA_MUTE, l);
			else if (what == appcore::kLineSolo && engine.solo[l] != (v != 0))
				panelAction(PA_SOLO, l);
			return;
		}
		if (what == AW_NOTE && i >= 0 && i < kRows) {  // as PA_NOTE, or as a pad of KEYS
			keepGesture(gesture, "notes");
			if (engine.resting)
				wake();
			brume::Voice& q = engine.voice[l][i];
			if (v == appcore::kNoWord) {
				q.pedal = false;
				if (q.on)
					engine.noteOff(l, i);
				return;
			}
			const int key = v == kAppOwn || v < 0 ? 0 : brume::keyOfOffset(*engine.ctx.scale, v);
			const uint8_t to = static_cast<uint8_t>(key <= brume::kKeyMax ? key : 0);
			if (q.on && !q.pedal && !q.ext)
				q.key = to;
			else
				q.pedal = false, engine.noteOn(l, i, 1.f, to);
			return;
		}
		if (what == AW_GATE && i >= 0 && i < friche::kSteps) {  // as the pads of GATE
			keepGesture(gesture, "gate");
			edited();
			friche::Pulse& p = engine.pulse;
			p.on = true;
			int acc = 0;
			for (int a = 1; a < friche::kAccLevels; a++)
				if (std::fabs(friche::kAccGain[a] * 100.f - static_cast<float>(v)) < std::fabs(friche::kAccGain[acc] * 100.f - static_cast<float>(v)))
					acc = a;
			friche::accSet(p, l, i, v > 0 ? acc : 0);
			p.pat[l] = static_cast<uint16_t>(v > 0 ? p.pat[l] | 1u << i : p.pat[l] & ~(1u << i));
			if (v > 0 && p.gate[l] <= 0.f)
				p.gate[l] = 1.f;  // a first step: the gate cuts
		}
	}
	/// "voy": go to stage `arg` (its atmosphere; with its locks while the voyage runs).
	void appHead(int what, int arg) {
		if (what != 0 || arg < 0 || arg >= kVoyageSteps)
			return;
		const int a = engine.voyageAtmos(arg);
		if (a < 0 || a >= kScenes || !engine.scene[a].used) {
			guide.say("VOY %d: empty", arg + 1);
			return;
		}
		if (kv(kVoyageOn) > 0.5f && engine.voyageStep >= 0) {
			keepF("voyage step %d", arg + 1);
			engine.voyageGo(arg);
		}
		else
			askScene(a, false);
	}
	/// With the editor's values, while a page is up.
	void publishSteps() {
		appcore::StepsBoard& b = editor.steps;
		if (!b.asked())
			return;
		for (int l = 0; l < kLayers; l++) {
			const float root = engine.rootHz(l);
			const friche::Pulse& p = engine.pulse;
			for (int r = 0; r < kRows; r++) {
				const brume::Voice& q = engine.voice[l][r];
				const float hz = brume::padHz(*engine.ctx.scale, engine.ctx.root, l, engine.octaveOf(l), r, engine.partials(), engine.bankOf(l));
				b.put(l, r, AW_NOTE, !q.on || q.ext ? appcore::kNoWord : q.key ? theory::degreeToSemitone(*engine.ctx.scale, q.key - 1) : kAppOwn);
				b.put(l, r, AW_OWN, hz > 0.f && root > 0.f ? static_cast<int>(std::lround(12.f * std::log2(hz / root))) : 0);
			}
			for (int i = 0; i < friche::kSteps; i++) {
				b.put(l, i, AW_GATE, friche && ((p.pat[l] >> i) & 1) ? static_cast<int>(std::lround(friche::kAccGain[friche::accOf(p, l, i)] * 100.f)) : 0);
				if (i >= kRows)
					b.put(l, i, AW_NOTE, appcore::kNoWord);
			}
			b.lineIs(l, friche::kSteps, friche && running ? gateStepNow(l) : -1, 60 + theory::floorMod(engine.ctx.root, 12) + 12 * brume::kHomeOctave[l]);
			b.lineSays(l, "", kv(pB(l, B_MUTE)) > 0.5f, engine.solo[l]);
		}
		int at = kv(kVoyageOn) > 0.5f ? engine.voyageStep : -1;
		for (int i = 0; i < kVoyageSteps; i++) {
			const int a = engine.voyageAtmos(i);
			b.put(AL_VOYAGE, i, AW_S, a), b.put(AL_VOYAGE, i, AW_B, static_cast<int>(std::lround(voyageBars(kv(kVoyageDur + i))))), b.put(AL_VOYAGE, i, AW_LOCKS, engine.locksOn(i));
			if (at < 0 && a >= 0 && a == engine.current)
				at = i;
		}
		b.lineIs(AL_VOYAGE, kVoyageSteps, at, -1);
		for (int a = 0; a < kScenes; a++) {
			const Atmos& q = engine.scene[a];
			char name[9] = {};
			if (q.used)
				std::snprintf(name, sizeof(name), "%.8s", q.name[0] ? q.name : session::sceneTag(a));
			const auto level = [&](int l) { return q.used && q.notes[l] ? clampi(static_cast<int>(std::lround(100.f * q.param[pA(l, A_LEVEL)])), 1, 100) : 0; };
			const auto gate = [&](int l) { return q.used && q.pulse.on && q.pulse.gate[l] > 0.f ? static_cast<int>(q.pulse.pat[l]) & 0xFFFF : 0; };
			for (int j = 0; j < 4; j++) {
				const int s = 4 * a + j;
				b.put(AL_NAMES, s, AW_S, static_cast<uint8_t>(name[2 * j])), b.put(AL_NAMES, s, AW_B, static_cast<uint8_t>(name[2 * j + 1]));
				b.put(AL_LEVELS, s, AW_S, level(2 * j)), b.put(AL_LEVELS, s, AW_B, level(2 * j + 1));
				b.put(AL_GATES, s, AW_S, gate(2 * j) & 0x7FFF), b.put(AL_GATES, s, AW_B, gate(2 * j + 1) & 0x7FFF);
				b.put(AL_GATES, s, AW_LOCKS, gate(2 * j) >> 15 | gate(2 * j + 1) >> 15 << 1);
			}
		}
		for (int k = AL_NAMES; k <= AL_GATES; k++)
			b.lineIs(k, 4 * kScenes, -1, -1);
		b.headIs(0, at);
		b.headIs(1, engine.voyageStep >= 0 && engine.voyageLength > 0.f ? static_cast<int>(100.f * clamp01(1.f - engine.voyageLeft / engine.voyageLength)) : 0);
		b.shown();
	}
#endif
	void editorAsk(const core::EditAsk& e) {
#ifdef PUSHRACK_APP
		core::AllHand<Surface> all(*this, e.op == core::EA_SET || e.op == core::EA_INSERT);
#endif
		switch (e.op) {
#ifdef PUSHRACK_APP
			case core::EA_STEP: appStep(e); break;
			case core::EA_HEAD: appHead(e.a, e.b); break;
#endif
			case core::EA_SET:
				if (e.a < 0 || e.a >= kEditRefs || (e.a >= kEditKind && e.a < kEditSurf) || (e.a >= kRackParams && e.a < kEditNative))
					break;
			{
				bool was = mutated;
				keepGesture(e.gesture, e.a < kParamCount ? param(e.a).shortName : "control");
				if (materialFree(e.a >= kEditShape ? kSurfBase + S_FMODEL0 : e.a >= kEditSurf ? kSurfBase + e.a - kEditSurf : e.a))
					mutated = was;  // GEN's settings, AUTO STORE, MORPH...: the anchor stays
				editorSet(e.a, e.v);
				break;
			}
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_INSERT: {
				// `b` = the editor's page: FX 4/5, 5/5 are the insert of layer
				// `element` (no POSITION there), any other the mix's (2026-11-03).
				int l = clampi(e.element, 0, kLayers - 1);
				core::TabSet et = tabsFor(engine.layer[l].want, friche);
				bool onLayer = et.tabOf(e.b) == core::TAB_FX && et.subOf(e.b) >= kFxLayerInsert;
				core::Insert& ins = onLayer ? engine.layerIns[l] : engine.ins;
				uint8_t was = ins.s.fx;
				core::InsertState next = ins.s;
				if ((onLayer && e.a == -1) || !core::insertSet(next, e.a, e.v))
					break;
				keepGesture(e.gesture, e.a == -3 ? "insert" : e.a == -2 ? "MIX" : e.a == -1 ? "POSITION" : "insert setting");
				ins.s = next;
				if (ins.s.fx != was)
					insSay(onLayer ? l : -1);
				break;
			}
			case core::EA_LOCK:
			case core::EA_UNLOCK: {
				// (2026-11-03) The locks of voyage step `b` (the panel's LOCKS menu).
				int st = e.b, ref = editorLockRef(e.a, e.element);
				if (st < 0 || st >= kVoyageSteps || ref < 0 || !brume::Engine::lockable(ref))
					break;
				if (e.op == core::EA_UNLOCK) {
					if (engine.lockOf(st, ref) >= 0) {
						keepF("lock off, voyage step %d", st + 1);
						engine.clearLock(st, ref);
					}
					break;
				}
				float v = e.v;
				if (e.a >= kMacroBase && e.a < kRackParams) {
					// A macro's cell: 0..1 of the control's travel.
					float lo = 0.f, hi = 1.f;
					bool step = false;
					if (!modValuePtr(ref, lo, hi, step))
						break;
					v = lo + (hi - lo) * clamp01(v);
					if (step)
						v = std::round(v);
				}
				if (engine.lockOf(st, ref) < 0 && engine.locksOn(st) >= kVoyLocks)
					break;
				keepGesture(e.gesture, "lock of the voyage");
				voyageStore(st, ref, v);
				break;
			}
			case core::EA_MODAMT:
				if (e.a < 0 || e.a >= core::kModIns)
					break;
				keepGesture(e.gesture, "MOD amount");
				mod.a.amount[e.a] = e.v < -1.f ? -1.f : (e.v > 1.f ? 1.f : e.v);
				break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_SCENE: {
				int i = clampi(e.b, 0, kScenes - 1);
				switch (e.a) {
					case core::SC_GO: askScene(i, false); break;
					case core::SC_NOW: askScene(i, true); break;
					case core::SC_STORE: storeScene(i); break;
					case core::SC_HOLD: holdScene(i); break;
					case core::SC_CLEAR: clearScene(i); break;
					case core::SC_COPY: copyScene(i); break;
					case core::SC_CHAIN: chainAsk(i, e.element); break;  // (2026-11-04)
					default: break;
				}
				break;
			}
			case core::EA_ACTION: panelAction(e.a, e.b); break;
			default: break;  // BRUME has no steps: no lock
		}
	}
	/// A button of the panel's editor (PanelAction): what the Push button or
	/// pad does, on the layer `arg` the panel shows.
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): the gestures of the whole machine, then
	/// (FRICHE) Roll, and Fill and Drift of each layer.
	enum MoreSet { MS_ROLL, MS_FILL = 10, MS_DRIFT = 20, MS_XPM = 1000, MS_XPMS = 200 };
	static_assert(racine::xpm::kAts <= MS_XPMS, "the numbers of MoreSet");
	/// Which layers are the Xpander: they have its matrix (racine/XpanderMore.hpp).
	uint32_t appMoreKey() const {
		uint32_t k = 0;
		for (int l = 0; l < kLayers; l++)
			k |= engine.layer[l].want == K_XPANDER ? 1u << l : 0u;
		return k;
	}
	void appMoreMatrix(appcore::MoreList& o) const {
		for (int l = 0; l < kLayers; l++) {
			if (engine.layer[l].want != K_XPANDER)
				continue;
			o.element = l;
			const size_t first = o.out.size();
			racine::xpm::more(o, MS_XPM + l * MS_XPMS, std::to_string(l + 1), [this, l](int f, int it) { return xpander::getFieldNative(engine.native[l][K_XPANDER], f, it); },
			                  [this, l](int f, int it, int v, char* out, int size) {
				                  float n[xpander::XP_COUNT];
				                  std::memcpy(n, engine.native[l][K_XPANDER], sizeof(n));
				                  xpander::setFieldNative(n, f, it, v);
				                  xpander::fieldTextNative(n, f, it, out, size);
			                  });
			for (size_t j = first; j < o.out.size(); j++)
				if (!o.out[j].stepped) o.out[j].mod = modTable().find(o.out[j].key);
		}
		o.element = 0;
	}
	void appMore(appcore::MoreList& o) const {
		appMoreMatrix(o);
		static const char* const kinds[1 + gen::MK_COUNT] = {"ALL", gen::kindName(0), gen::kindName(1), gen::kindName(2), gen::kindName(3), gen::kindName(4)};
		static_assert(gen::MK_COUNT == 5, "the kinds of MUTATE of its page");
		o.kinds(PA_MUTATE, 1 + gen::MK_COUNT, kinds);
		o.flip("ABSORB", "Absorb", PA_ABSORB);
		o.flip("HOLDALL", "Hold Every Note", PA_PEDAL);
		o.button("TAKELOOP", "Take One Loop", PA_TAPE);
		o.button("CUTTAILS", "Cut The Tails", PA_TAILS);
		if (!friche)
			return;
		static const std::vector<std::string> kDiv = [] {
			std::vector<std::string> v(1);
			for (const char* c = indus::kDivSteps; *c; c++)
				if (*c == '|')
					v.emplace_back();
				else
					v.back() += *c;
			return v;
		}();
		o.list("ROLL", "Roll", MS_ROLL, static_cast<int>(kDiv.size()), nullptr, indus::DV_16, [this] { return static_cast<int>(std::lround(engine.pulse.roll)); }).words = [](float v) {
			const size_t i = static_cast<size_t>(std::lround(v));
			return i < kDiv.size() ? kDiv[i] : std::string();
		};
		for (o.element = 0; o.element < kLayers; o.element++) {
			const int l = o.element;
			o.list(o.of("FILL"), "Fill", MS_FILL + l, friche::kSteps + friche::kShapes + 1, nullptr, 0, [this, l] { return fillNow(l); }).words = [](float v) {
				const int n = static_cast<int>(std::lround(v));
				return n <= 0 ? std::string("-") : n <= friche::kSteps ? std::to_string(n) + " OF 16" : std::string(friche::kShapeList[n - friche::kSteps - 1].name);
			};
			const char* key = o.of("DRIFT");
			o.knob(key, "Drift", MS_DRIFT + l, 0.f, [this, l] { return engine.pulse.drift[l]; }).mod = modTable().find(key);
		}
		o.element = 0;
	}
	void appMoreSet(int k, float v) {
		if (k >= MS_XPM) {
			const int l = (k - MS_XPM) / MS_XPMS, at = (k - MS_XPM) % MS_XPMS;
			if (l >= kLayers || at >= racine::xpm::kAts || engine.layer[l].want != K_XPANDER)
				return;
			keepGesture(1000 + kNativeBase + l * 100 + 99, "MATRIX");
			const racine::xpm::At a = racine::xpm::at(at);
			const int n = xpander::setFieldNative(engine.native[l][K_XPANDER], a.f, a.it, static_cast<int>(std::lround(v)));
			if (n >= 0)
				engine.handMovedNative(l, n);
			return;
		}
		if (k == MS_ROLL) {
			keepGesture(1000 + kSurfBase + S_FROLL, "roll");
			edited();
			surfSet(S_FROLL, v);
		}
		else if (k >= MS_FILL && k < MS_FILL + kLayers)
			fillTo(k - MS_FILL, static_cast<int>(std::lround(v)));
		else if (k >= MS_DRIFT && k < MS_DRIFT + kLayers)
			driftTo(k - MS_DRIFT, v, v > engine.pulse.drift[k - MS_DRIFT]);
	}
#endif
	void panelAction(int a, int arg) {
#ifdef PUSHRACK_APP
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(arg));
#endif
		int l = clampi(arg & 15, 0, kLayers - 1);
		switch (a) {
			case PA_NEW: newChordOf(l); break;
			case PA_CLEAR:
				keepF("notes of layer %d", l + 1);
				engine.clearLayer(l);
				guide.say("L%d: its notes go", l + 1);
				break;
			case PA_SOLO:
				keepF("solo of layer %d", l + 1);
				engine.solo[l] = !engine.solo[l];
				guide.say("L%d SOLO %s", l + 1, engine.solo[l] ? "on" : "off");
				break;
			case PA_MUTE: {  // (souris) as Shift + its button
				const int id = pB(l, B_MUTE);
				keepF("mute of layer %d", l + 1);
				k(id) = kv(id) > 0.5f ? 0.f : 1.f;
				engine.handMoved(id);
				guide.say("L%d %s", l + 1, kv(id) > 0.5f ? "MUTED" : "on");
				break;
			}
			case PA_NOTE: {  // (corr3) as a pad: Undo, MUTATE's next anchor, a silent machine comes back
				const int r = clampi(arg >> 4, 0, kRows - 1);
				keepF("a note of layer %d", l + 1);
				const bool back = engine.resting && engine.voice[l][r].on && !engine.voice[l][r].pedal;
				if (engine.resting)
					wake();
				if (!back)
					engine.toggle(l, r);
				break;
			}
			case PA_ABSORB:
				engine.absorb = !engine.absorb;
				sayAbsorb();
				break;
			case PA_FREEZE: freezePress(); break;
			case PA_TAPE: {
				int owner = engine.ownerOf(K_TAPE);
				if (owner < 0)
					guide.say("RECORD: no tape loop column");
				else {
					engine.tape.loop.startCapture();
					guide.say("RECORD: tape takes a loop (L%d)", owner + 1);
				}
				break;
			}
			case PA_VOYAGE:
				keepState("voyage on / off");
				k(kVoyageOn) = kv(kVoyageOn) > 0.5f ? 0.f : 1.f;
				guide.say(kv(kVoyageOn) > 0.5f ? "VOYAGE: on, atmospheres in turn" : "VOYAGE: off");
				break;
			case PA_PEDAL: engine.setSustain(!engine.sustain); break;
			case PA_TARGET: {
				int m = l, t = clampi(arg >> 4, 0, T_COUNT);
				keepF("modulator %d", m + 1);
				if (t == T_COUNT) {
					bool all = std::lround(kv(pM(m, M_LAYER))) == 8;
					k(pM(m, M_LAYER)) = all ? static_cast<float>(m) : 8.f;
					engine.handMoved(pM(m, M_LAYER));
				}
				else {
					int bits = static_cast<int>(std::lround(kv(pM(m, M_TARGETS)))) ^ (1 << t);
					k(pM(m, M_TARGETS)) = static_cast<float>(bits);
					engine.handMoved(pM(m, M_TARGETS));
				}
				break;
			}
			case PA_ATMOS:
				if (arg >= 0 && arg < factory::kCount)
					browseLoad(arg);
				break;
			case PA_SOUND: {
				int i = clampi(arg >> 4, 0, kSoundsPerKind - 1), kind = engine.layer[l].want;
				keepState("a layer's sound");
				loadSoundByHand(kind, i, engine.native[l][kind]);  // (lot 0812B)
				engine.handMovedSound(l);  // (corr3)
				guide.say("L%d %s: %s", l + 1, kindName(kind), sound(kind, i).name);
				break;
			}
			case PA_EMPTY: layerEmpty(l); break;  // (2026-11-04)
#ifdef PUSHRACK_APP
			case PA_NEXT: layerToNext(l); break;
			case PA_GATENONE: gateNone(l); break;
			case PA_GATEALL: gateToAll(l); break;
#endif
			case PA_TAILS: tailsCut(); break;  // (FINAL)
			case PA_USER_SAVE: userSaveAsked = true; break;
			case PA_MUTATE: mutatePress(arg >= 1 && arg <= gen::MK_COUNT ? arg - 1 : gen::MK_ALL); break;
			case PA_GEN: genPress(arg >= 0 && arg < gen::ST_COUNT ? styleIn(arg) : -1); break;
			case PA_ANCHOR: anchorBack(); break;
			case PA_VOYLOCKS: {
				int st = clampi(arg, 0, kVoyageSteps - 1);
				if (engine.locksOn(st) > 0) {
					keepF("locks of voyage step %d cleared", st + 1);
					engine.clearLocks(st);
				}
				break;
			}
			default: break;
		}
	}
	/// (2026-11-03) A ref of the editor as a lock of the voyage (-1: none):
	/// element `element`'s native control of the engine it holds, a macro, a
	/// Rack param, a dose.
	int editorLockRef(int ref, int element) const {
		(void) element;
		if (ref >= kEditShape)
			return isLayerShape(ref - kEditSurf) ? kSurfBase + ref - kEditSurf : -1;
		if (ref >= kEditSurf && ref < kEditRefs)
			return ref - kEditSurf < S_LDOSE0 + kLayers || isFiltCtl(ref - kEditSurf) ? kSurfBase + ref - kEditSurf : -1;
		if (ref >= kEditNative && ref < kEditKind) {
			int l = (ref - kEditNative) / kNativeMax;
			return natRef(l, engine.layer[l].want, (ref - kEditNative) % kNativeMax);
		}
		if (isMacro(ref))
			return lockRefOf(ref);
		return ref >= 0 && ref < kParamCount ? ref : -1;
	}
	/// A lock as the editor shows it: its ref there (-1: not shown, a native
	/// control of an engine the layer does not hold) and its value (a macro's:
	/// 0..1 of its travel).
	int editorRefOfLock(int ref, float v, float& shown) const {
		shown = v;
		if (isSurf(ref))
			return kEditSurf + ref - kSurfBase;
		if (ref >= 0 && ref < kParamCount)
			return ref;
		if (ref >= kNatRef && ref < kStarRef) {
			int l = 0, kd = 0, i = 0;
			if (!nativeRefParts(ref, l, kd, i))  // (ultime) the two spaces of the refs
				return -1;
			if (l >= kLayers || engine.layer[l].want != kd)
				return -1;
			int n = shownIndex(kd, i);
			if (n < 0)
				return -1;
			if (n < kMacros) {
				const NativeDef& d = nativeTable(kd).defs[i];
				shown = nativeNorm(d, v);
				return pMacro(l, n);
			}
			return kEditNative + l * kNativeMax + i;
		}
		return -1;
	}
	/// What the panel's editor shows: every value by its ref (the native
	/// controls of the engine each layer holds, the macros as the module shows
	/// them), the engines and the notes, what the Push shows (the option "follow
	/// the Push"), the state of the buttons. Nothing allocated.
	void publishEditor() {
		for (int i = 0; i < kMods; i++)
			shownModCv[i].store(engine.modCv[i], std::memory_order_relaxed);
		for (int id = 0; id < kRackParams; id++)
			editor.show(id, isMacro(id) ? macroValue((id - kMacroBase) / kMacros, (id - kMacroBase) % kMacros) : isExtra(id) ? engine.ext[id - kExtraBase] : kv(id));
		int solo = 0;
		for (int l = 0; l < kLayers; l++) {
			int kind = engine.layer[l].want, count = nativeTable(kind).count;
			for (int i = 0; i < kNativeMax; i++)
				editor.show(kEditNative + l * kNativeMax + i, i < count ? engine.native[l][kind][i] : 0.f);
			editor.show(kEditKind + l, static_cast<float>(kind));
			editor.show(kEditNotes + l, static_cast<float>(engine.notesOf(l)));
			solo |= engine.solo[l] ? 1 << l : 0;
		}
		editor.pushPage.store(panelPage(), std::memory_order_relaxed);
		editor.pushElement.store(selected, std::memory_order_relaxed);
		editor.showAction(PA_SOLO, solo);
		editor.showAction(PA_ABSORB, engine.absorb);
		editor.showAction(PA_FREEZE, engine.freeze.held);
		editor.showAction(PA_TAPE, engine.tape.loop.capturing);
		editor.showAction(PA_VOYAGE, kv(kVoyageOn) > 0.5f);
		editor.showAction(PA_PEDAL, engine.sustain);
		editor.showAction(PA_ATMOS, engine.current);
		// (2026-11-03) The surface's own controls, MUTATE's anchor, the locks of the voyage.
		for (int n = 0; n < S_COUNT; n++)
			editor.show(kEditSurf + n, surfValue(n));
		for (int l = 0; l < kLayers; l++)  // (29/12)
			for (int i : kLayerShape)
				editor.show(core::shape::refOf(kEditShape, l, i), engine.filt.shape[l].v[i]);
		for (int s = 0; s < kScenes; s++)
			editor.showChain(s, chain.next(s));  // (2026-11-04) the panel's "Chain to..."
		editor.showAction(PA_ANCHOR, mutated && anchorSerial == engine.sceneSerial);
		int withLocks = 0;
		for (int s = 0; s < kVoyageSteps; s++)
			withLocks |= engine.locksOn(s) > 0 ? 1 << s : 0;
		editor.showAction(PA_VOYLOCKS, withLocks);
		int st = editor.lockWanted();
		if (st >= 0 && st < kVoyageSteps) {
			int used = 0;
			for (int k = 0; k < kVoyLocks; k++) {
				const VoyLock& L = engine.voyLock[st][k];
				float v;
				int ref = L.ref >= 0 ? editorRefOfLock(L.ref, voyagePlayed(st, L), v) : -1;
				if (ref >= 0)
					editor.showLock(used++, ref, v, L.mark());
			}
			editor.showLocksEnd(st, used);
		}
		else
			editor.showLocksEnd(-1, 0);
#ifdef PUSHRACK_APP
		publishSteps();
#endif
	}

	// --- the Push view -----------------------------------------------------------------------
	float layerLight(int l) const {
		const LayerState& L = engine.layer[l];
		return clamp01(0.75f + 0.35f * L.modShown);
	}
	/// One pad of the field (row r of layer l).
	PushColor fieldColor(int l, int r) const {
		bool muted = kv(pB(l, B_MUTE)) > 0.5f || (engine.anySolo() && !engine.solo[l]);
		const brume::Voice& v = engine.voice[l][r];
		if (v.flash > 0.f)
			return PushColor::White;
		if (v.on || v.env > 0.f) {
			float lv = clamp01(v.env * layerLight(l) * (1.f + 0.5f * v.swell));
			return muted ? (lv > 0.4f ? PushColor::Red : PushColor::RedDark) : shadeOf(l, lv < 0.05f ? 0.05f : lv);
		}
		// (2026-11-30) BRUME: the key's root glows faintly at every octave, not only on row 1.
		bool mark = r == 0 || (!friche && isTonicPad(*engine.ctx.scale, r, engine.partials(), engine.bankOf(l)));
		return mark ? (muted ? PushColor::RedDark : shadeOf(l, 0.1f)) : PushColor::Off;
	}
	void renderPads(core::Canvas& cv) const {
		renderPadsOf(cv);
		// (v6 textures) Shift + New held: row 1 = the styles of the page shown (the
		// current one white), row 2 = MUTATE (ALL, then its kinds): they were dark.
		if (newHeld) {
			for (int col = 0; col < push::kPadCols; col++) {
				const int at = stylePager.styleAt(col, machineStyles());
				cv.setPad(0, col, at < 0 ? PushColor::Off : (gen::styleOf(friche, at) == genSet.style ? PushColor::White : PushColor::Amber));
				cv.setPad(1, col, col == 0 ? PushColor::Turquoise : (col - 1 < gen::MK_COUNT ? PushColor::Green : PushColor::Off));
				const int a3 = stylePager.styleAtRow3(col, machineStyles());  // (lot 1212 styles) row 3: the page after
				if (a3 >= 0)
					cv.setPad(2, col, gen::styleOf(friche, a3) == genSet.style ? PushColor::White : PushColor::Orange);
			}
		}
		// (ultime v2) PAS 2/5 GEN: row 8 = KEEP of each layer (lit = kept: GEN and MUTATE leave it).
		if (genPage())
			for (int l = 0; l < kLayers; l++)
				cv.setPad(7, l, (genKeep >> l) & 1 ? PushColor::White : shadeOf(l, 0.12f));
	}
	void renderPadsOf(core::Canvas& cv) const {
		if (matrixPage()) {  // (LOT0412 grille)
			matrixRender(cv);
			return;
		}
		if (gateShown()) {  // (v2 FRICHE; lot 0812C: Accent held too)
			gateRender(cv);
			return;
		}
		// An encoder touched on the Field page: the bars of its control.
		// (v2 FRICHE: FRICHE's LIVE page holds the machine's macros, not a layer's: no bars)
		int preview = mode == MODE_FIELD && touched >= 0 && devPage == 0 && !accentHeld && (shift || (!liveSet.assigned(touched) && !friche)) ? (shift ? consoleCtl : touched) : -1;
		if (preview >= 0) {
			for (int l = 0; l < kLayers; l++) {
				int id = pA(l, preview);
				const ParamDef& d = param(id);
				float norm = (kv(id) - d.min) / (d.max - d.min);
				for (int r = 0; r < 8; r++) {
					bool in = norm * 8.f > static_cast<float>(r) + 0.01f;
					bool muted = kv(pB(l, B_MUTE)) > 0.5f;
					cv.setPad(r, l, in ? (muted ? PushColor::RedDim : shadeOf(l, l == selected ? 0.8f : 0.5f)) : PushColor::Off);
				}
			}
			return;
		}
		if (mode == MODE_LAYERS) {
			// The console: row 1 mute, row 2 solo, rows 3-8 the level.
			for (int l = 0; l < kLayers; l++) {
				bool muted = kv(pB(l, B_MUTE)) > 0.5f;
				cv.setPad(0, l, muted ? PushColor::Red : PushColor::RedDark);
				cv.setPad(1, l, engine.solo[l] ? PushColor::Yellow : PushColor::DarkGrey);
				float lv = kv(pA(l, A_LEVEL));
				for (int r = 2; r < 8; r++)
					cv.setPad(r, l, lv >= (r - 1) / 6.f - 0.02f ? shadeOf(l, l == selected ? 0.9f : 0.5f) : PushColor::Off);
			}
			return;
		}
		if (mode == MODE_TIME) {
			for (int c = 0; c < 8; c++) {
				// Row 8: the voyage steps (white = the one playing, lit = it holds one).
				int a = static_cast<int>(std::lround(kv(kVoyageStep + c))) - 1;
				PushColor st = c == engine.voyageStep ? PushColor::White : a >= 0 ? (engine.scene[a].used ? PushColor::Amber : PushColor::RedDim) : PushColor::DarkGrey;
				if (c == voySel && c != engine.voyageStep)
					st = a >= 0 ? push::light(PushColor::Amber) : PushColor::Grey;
				cv.setPad(7, c, st);
				// Row 7: the atmospheres (green = the step's own).
				int mine = static_cast<int>(std::lround(kv(kVoyageStep + voySel))) - 1;
				const int at8 = session::shownPage() * session::kScenesPerPage + c;  // (corr3) the page shown
				cv.setPad(6, c, at8 == mine ? PushColor::Green : engine.scene[at8].used ? push::dark(PushColor::Green) : PushColor::Off);
				// Row 6: the modulators, their value as a brightness.
				float v = engine.move.out(c, engine.knob);
				int at = static_cast<int>(std::lround(kv(pM(c, M_LAYER))));
				PushColor mc = shadeOf(at == 8 ? c : at, 0.15f + 0.8f * (0.5f * v + 0.5f));
				cv.setPad(5, c, c == modSel ? (v > 0.f ? PushColor::White : PushColor::Grey) : mc);
				// Row 5: the selected modulator's targets, then ALL.
				int targets = static_cast<int>(std::lround(kv(pM(modSel, M_TARGETS))));
				if (c < T_COUNT)
					cv.setPad(4, c, (targets >> c) & 1 ? shadeOf(modSel, 0.9f) : PushColor::DarkGrey);
				else
					cv.setPad(4, c, std::lround(kv(pM(modSel, M_LAYER))) == 8 ? PushColor::White : PushColor::DarkGrey);
				// Rows 4-1: the four lowest notes of the field.
				for (int r = 0; r < 4; r++)
					cv.setPad(r, c, fieldColor(c, r));
			}
			return;
		}
		if (keysActive()) {  // (2026-12-01)
			for (int r = 0; r < push::kPadRows; r++)
				for (int c = 0; c < push::kPadCols; c++)
					cv.setPad(r, c, keysColor(r, c));
			return;
		}
		for (int l = 0; l < kLayers; l++)
			for (int r = 0; r < kRows; r++)
				cv.setPad(r, l, fieldColor(l, r));
	}

	void renderButtons(core::Canvas& cv) const {
		if (devPage > 0 || mode == MODE_TIME) {
			// The tabs; in Clip with no page up too (2026-11-04: none shown, all dim).
			core::drawTabs(cv, tabs, devPage, ButtonColor::Green, ButtonColor::Yellow);
			core::tabsLine(cv, tabs, devPage);
		}
		else {
			char name[12];
			for (int l = 0; l < kLayers; l++) {
				bool muted = kv(pB(l, B_MUTE)) > 0.5f;
				bool sounds = engine.layer[l].meter > 0.02f;
				if (l == selected)
					cv.setLower(l, muted ? ButtonColor::Red : ButtonColor::Green, Led::Full);
				else if (muted)
					cv.setLower(l, ButtonColor::Red, Led::Dim);
				else
					cv.setLower(l, ButtonColor::Amber, sounds ? Led::Full : Led::Dim);
				// Line 4: the eight layers' engines (the selected one in capitals).
				std::snprintf(name, sizeof(name), "%.8s", muted ? "muted" : engine.solo[l] ? "solo" : kindName(engine.layer[l].want));
				if (l == selected)
					for (char* q = name; *q; q++)
						*q = static_cast<char>(*q >= 'a' && *q <= 'z' ? *q - 32 : *q);
				cv.setBottomColumn(l, name);
			}
		}
		float t = engine.morphProgress();
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);  // (patterns32) the rack's page shown
			const Atmos& a = engine.scene[s];
			if (s == queued)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else if (s == chainShownNext() && s != engine.current)  // (2026-11-04) where the chain goes: amber, blinking
				cv.setScene(b, ButtonColor::Amber, Led::Blink);
			else if (engine.morph.active && s == engine.morph.target)
				cv.setScene(b, t < 0.33f ? ButtonColor::Yellow : t < 0.66f ? ButtonColor::Yellow : ButtonColor::Green,
				            t < 0.33f ? Led::Dim : t < 0.66f ? Led::Full : Led::Dim);
			else if (engine.morph.active && s == previous)
				cv.setScene(b, ButtonColor::Amber, t < 0.5f ? Led::Full : Led::Dim);
			else if (s == engine.current)
				cv.setScene(b, ButtonColor::Green, Led::Full);
			else
				cv.setScene(b, a.used ? ButtonColor::Amber : ButtonColor::Off, a.used ? Led::Dim : Led::Off);
		}
		machine::drawHeld(cv, push::Button::Shift, shift);
		cv.setButton(push::Button::Clip, mode == MODE_TIME ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Track, mode == MODE_LAYERS ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Accent, engine.absorb ? (absorbWarn() ? Led::Blink : Led::Full) : Led::Dim);
		cv.setButton(push::Button::Repeat, engine.freeze.held ? Led::Full : (engine.freeze.active() ? Led::Blink : Led::Dim));
		cv.setButton(push::Button::New, pendingGen() ? Led::Blink : Led::Dim);  // (ultime) blinks while GEN / MUTATE waits for the bar
		cv.setButton(push::Button::Undo, undo.canUndo() || undo.canRedo() ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Delete, deleteHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Duplicate, duplicateHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Record, engine.tape.loop.capturing ? Led::Blink : (engine.ownerOf(K_TAPE) >= 0 ? Led::Dim : Led::Off));
		cv.setButton(push::Button::Quantize, Led::Off);
		cv.setButton(push::Button::Double, Led::Off);
		cv.setButton(push::Button::In, selected > 0 ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Out, selected < kLayers - 1 ? Led::Dim : Led::Off);
		int oct = static_cast<int>(std::lround(kv(pB(selected, B_OCTAVE))));
		if (gateShown()) {  // (lot 0812C, gestes) the GATE view: Octave shows the page of steps, not the layer's octave
			oct = gatePage ? 1 : -1;
		}
		machine::drawHeld(cv, push::Button::OctaveDown, oct < 0);
		machine::drawHeld(cv, push::Button::OctaveUp, oct > 0);
	}

	/// A value in seven characters (a gap before the next column): a bar of
	/// three and the number, a switch by its name, a number.
	static void formatValue(uint8_t kind, const char* steps, float min, float max, float v, char* out, size_t size) {
		float norm = max > min ? clamp01((v - min) / (max - min)) : 0.f;
		if (kind == core::DEV_SWITCH) {
			if (!core::deviceStepName(steps, static_cast<int>(std::lround(v - min)), out, size))
				std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
			return;
		}
		if (kind == core::DEV_NUMBER) {
			std::snprintf(out, size, "%+d", static_cast<int>(std::lround(v)));
			return;
		}
		// (corr surface, B4 / T9) a percent, as every machine (was a gauge "==   50")
		core::fmtValue(kind == core::DEV_BIPOLAR ? core::FMT_BIP : core::FMT_PCT, kind == core::DEV_BIPOLAR ? 2.f * norm - 1.f : norm, out, size);
	}
	void valueText(int id, char* out, size_t size) const {
		// A cabled MOD jack moves it: the value as it plays, '~' in front.
		float played;
		bool moved = modShown(id, played);
		valuePlain(id, out, size, moved ? &played : nullptr);
		if (moved && size > 2) {
			out[size - 2] = 0;
			std::memmove(out + 1, out, std::strlen(out) + 1);
			out[0] = '~';
			if (std::strlen(out) > 8)
				out[8] = 0;
		}
	}
	/// (LOT2211) A time in eight characters: "0.4s", "12s", "1:30", "20m".
	static void secondsText(float s, char* out, size_t size) {
		if (s < 9.95f)
			std::snprintf(out, size, "%.1fs", s);
		else if (s < 59.5f)
			std::snprintf(out, size, "%ds", static_cast<int>(std::lround(s)));
		else if (s < 599.5f) {
			int t = static_cast<int>(std::lround(s));
			std::snprintf(out, size, "%d:%02d", t / 60, t % 60);
		}
		else
			std::snprintf(out, size, "%dm", static_cast<int>(std::lround(s / 60.f)));
	}
	/// (LOT2211) Bars: "1/4 bar", "2 bar", "1.5 bar".
	static void barsText(float b, char* out, size_t size) {
		if (b < 0.99f)
			std::snprintf(out, size, "1/%d bar", static_cast<int>(std::lround(1.f / (b > 0.01f ? b : 0.01f))));
		else if (std::fabs(b - std::round(b)) < 0.05f)
			std::snprintf(out, size, "%d bar", static_cast<int>(std::lround(b)));
		else
			std::snprintf(out, size, "%.1f bar", b);
	}
	static void hzText(float hz, char* out, size_t size) {
		if (hz <= 0.f)
			std::snprintf(out, size, "off");
		else
			std::snprintf(out, size, "%d Hz", static_cast<int>(std::lround(hz)));
	}
	/// (LOT2211) The targets of a modulator ("none", a word, "LEVEL+1"): the
	/// mask of seven shown as a number (0..127) said nothing.
	static void targetsText(int bits, char* out, size_t size) {
		int n = 0;
		for (int t = 0; t < T_COUNT; t++)
			n += (bits >> t) & 1;
		if (n == 0) {
			std::snprintf(out, size, "none");
			return;
		}
		if (n == 1) {  // (corr surface, B12) one target: its word, not two letters
			static const char* const word[T_COUNT] = {"LEVEL", "TIMBRE", "TONE", "PAN", "SEND", "PITCH", "POSITION"};
			for (int t = 0; t < T_COUNT; t++)
				if ((bits >> t) & 1)
					std::snprintf(out, size, "%s", word[t]);
			return;
		}
		// (corr2 surface, S3 / X5) several targets: the first one's word and how many more
		// ("LEVEL+1", "TIMBRE+2"), no more two-letter codes ("LvTn")
		static const char* const brief[T_COUNT] = {"LEVEL", "TIMBRE", "TONE", "PAN", "SEND", "PITCH", "POS"};
		for (int t = 0; t < T_COUNT; t++)
			if ((bits >> t) & 1) {
				std::snprintf(out, size, "%s+%d", brief[t], n - 1);
				return;
			}
	}
	/// (LOT2211) The value in its unit where BRUME has a law (the screen said
	/// a percentage of the travel for times, bars and frequencies), or "--"
	/// for a control the layer's engine does not hear (Source: only SMR,
	/// Grains, 3Sisters, Tape and Mimeo listen; Src Lvl: Grains, 3Sisters,
	/// Tape; Partials: only with Tuning on partials). False: the plain way.
	bool unitText(int id, float v, char* out, size_t size) const {
		if (isSurf(id)) {
			int n = id - kSurfBase;
			if (isLayerShape(n))
				pushshape::value(shapeIndex(n), v, out, size);
			else if (n == S_LOWCUT)
				hzText(lowCutHz(v), out, size);
			else if (n == S_BASSMONO)
				hzText(bassMonoHz(v), out, size);
			else if (n == S_VERBCUT)
				hzText(verbCutHz(v), out, size);
			else if (n == S_DKATK)  // (corr surface, B4) the duck in ms, as every SEND/DUCK page
				core::fmtValue(core::FMT_MS, engine.duckAttackMs(v), out, size);
			else if (n == S_DKHOLD)
				core::fmtValue(core::FMT_MS, engine.duckHoldMs(v), out, size);
			else
				return false;
			return true;
		}
		if (id == pX(X_DUCKREL)) {
			core::fmtValue(core::FMT_MS, engine.duckReleaseMs(engine.ext[X_DUCKREL]), out, size);  // (an extra: not in kv)
			return true;
		}
		if (id >= kExtraBase)
			return false;
		if (id < kBBase) {
			int c = (id - kABase) % A_COUNT;
			if (c == A_ATTACK)
				std::snprintf(out, size, "%d ms", static_cast<int>(std::lround(1000.f * attackSeconds(v))));
			else if (c == A_RELEASE)
				std::snprintf(out, size, "%d ms", static_cast<int>(std::lround(1000.f * releaseSeconds(v))));
			else
				return false;
			return true;
		}
		if (id < kModBase) {
			int l = (id - kBBase) / B_COUNT, c = (id - kBBase) % B_COUNT;
			int k = engine.layer[l].want;
			// (corr3) + the engines added since; SOURCE names XFM's layer too (Engine::process)
			bool fed = k == K_GRAINS || k == K_SISTERS || k == K_TAPE || k == K_RESONA || k == K_LYRA || k == K_SYNTHI;
			bool listens = fed || k == K_SMR || k == K_MIMEO || k == K_SPECTRAL || engine.filt.xfm[l] > 0.f;
			bool narrow = k == K_SOLINA || k == K_PS3100 || k == K_TAURUS || k == K_MIMEO || k == K_NATURE || k == K_STORM || k == K_TANPURA ||
			              k == K_BINAURAL || k == K_RESONA || k == K_FOURSES;  // they do not read Spread
			// Partials (1-8 / 9-16): only heard with MACHINE > Tuning on partials.
			if ((c == B_SOURCE && !listens) || (c == B_FEED && !fed) || (c == B_SPREAD && narrow) || (c == B_BANK && !engine.partials())) {
				std::snprintf(out, size, "--");
				return true;
			}
			return false;
		}
		if (id < kGlobalBase) {
			int m = (id - kModBase) / M_COUNT, c = (id - kModBase) % M_COUNT;
			if (c == M_TARGETS) {
				targetsText(static_cast<int>(std::lround(v)), out, size);
				return true;
			}
			if (c == M_RATE) {
				int sync = clampi(static_cast<int>(std::lround(surfValue(S_MSYNC0 + m))), 0, kModSyncSteps - 1);
				if (sync > 0)
					barsText(static_cast<float>(kModSyncBars[sync]), out, size);  // on the tempo: Rate does not count
				else
					secondsText(modPeriodSeconds(v), out, size);
				return true;
			}
			return false;
		}
		if (id >= kVoyageDur && id < kVoyageStep) {
			barsText(voyageBars(v), out, size);
			return true;
		}
		switch (id - kGlobalBase) {
			case G_MORPH:
				if (morphBars(v) <= 0.f)
					std::snprintf(out, size, "jump");
				else
					barsText(morphBars(v), out, size);
				return true;
			case G_GLIDE:
				if (glideSeconds(v) < 0.005f)
					std::snprintf(out, size, "off");
				else
					secondsText(glideSeconds(v), out, size);
				return true;
			case G_REV_DECAY:
				if (reverbInfinite(v))
					std::snprintf(out, size, "INF");
				else
					secondsText(reverbSeconds(v), out, size);
				return true;
			case G_FREEZE_SIZE:
				std::snprintf(out, size, "%d ms", static_cast<int>(std::lround(freezeGrainSeconds(v) * 1000.f)));
				return true;
			case G_FREEZE_RELEASE:
				secondsText(freezeReleaseSeconds(v), out, size);
				return true;
			default: return false;
		}
	}
	void valuePlain(int id, char* out, size_t size, const float* as) const {
		if (unitText(id, as ? *as : (isSurf(id) ? surfValue(id - kSurfBase) : (id >= 0 && id < kParamCount ? kv(id) : 0.f)), out, size))
			return;
		if (id == kSurfBase + S_PAGE || id == kSurfBase + S_LEN) {  // (2026-11-04) PAS 4/4 CLIP: as the row said them
			if (id == kSurfBase + S_PAGE)
				std::snprintf(out, size, "step %d", voySel + 1);
			else
				std::snprintf(out, size, "%d bar", static_cast<int>(voyageBars(kv(kVoyageDur + voySel))));
			return;
		}
		if (isSurf(id) && isDetailCtl(id - kSurfBase) && id - kSurfBase != S_ECSYNC && id - kSurfBase != S_ECWIDTH) {
			// (2026-11-05, son) "24 ms", "4.4 kHz", "21" (the 224's own units).
			float v = as ? *as : surfValue(id - kSurfBase);
			if (id - kSurfBase == S_RVPRE)
				std::snprintf(out, size, "%d ms", rvPreMs(v));
			else if (id - kSurfBase == S_RVTONE)
				std::snprintf(out, size, "%.1f kHz", rvToneHz(v) / 1000.f);
			else
				std::snprintf(out, size, "%d", rvDiffusion(v));
			return;
		}
		if (isSurf(id)) {
			SurfDef d = surfDef(id - kSurfBase);
			formatValue(d.kind, d.steps, d.min, d.max, as ? *as : surfValue(id - kSurfBase), out, size);
			return;
		}
		if (isInsMod(id)) {  // (ultime v2) a setting of an insert: "72%", or "--" when its effect is not chosen
			int e, n, fx, k;
			if (insModParts(id, e, n, fx, k))
				core::insertValueText(fx, k, as ? *as : insOf(e).s.p[fx][k], out, size);
			else
				std::snprintf(out, size, "--");
			return;
		}
		int l = -1;
		int n = nativeOf(id, l);
		if (n >= 0) {
			const NativeDef& d = nativeTable(engine.layer[l].want).defs[n];
			formatValue(d.kind, d.steps, d.min, d.max, as ? *as : engine.native[l][engine.layer[l].want][n], out, size);
			return;
		}
		if (isExtra(id)) {
			const ParamDef& d = extraDef(id - kExtraBase);
			formatValue(d.kind, d.steps, d.min, d.max, as ? *as : engine.ext[id - kExtraBase], out, size);
			return;
		}
		if (id == pG(G_ABSORB_SRC)) {
			absorbName(out, size);
			if (size > 8)
				out[8] = 0;
			return;
		}
		const ParamDef& d = param(id);
		formatValue(d.kind, d.steps, d.min, d.max, as ? *as : kv(id), out, size);
	}
	const char* nameOf(int id) const {
		if (isSurf(id))
			return surfDef(id - kSurfBase).name;
		int l = -1;
		int n = nativeOf(id, l);
		if (n >= 0)
			return nativeTable(engine.layer[l].want).defs[n].name;
		if (isExtra(id))
			return extraDef(id - kExtraBase).shortName;
		return id >= 0 && id < kParamCount ? param(id).shortName : "";
	}
	static void timeText(float seconds, char* out, size_t size) {
		int s = static_cast<int>(std::lround(seconds));
		if (s < 60)
			std::snprintf(out, size, "%ds", s);
		else
			std::snprintf(out, size, "%d:%02d", s / 60, s % 60);
	}
	void atmosText(char* out, size_t size) const {
		if (engine.voyageStep >= 0) {
			char t[12];
			timeText(engine.voyageLeft, t, sizeof(t));
			if (engine.morph.active)
				std::snprintf(out, size, "VOY %d>%s %d%%", engine.voyageStep + 1, engine.morph.target >= 0 ? session::sceneTag(engine.morph.target) : "-",
				              static_cast<int>(engine.morphProgress() * 100.f));
			else
				std::snprintf(out, size, "VOY %d %s", engine.voyageStep + 1, t);
		}
		else if (engine.morph.active && engine.morph.target >= 0)
			std::snprintf(out, size, "> %s %.8s %d%%", session::sceneTag(engine.morph.target), engine.scene[engine.morph.target].name,
			              static_cast<int>(engine.morphProgress() * 100.f));
		else if (engine.morph.active)
			std::snprintf(out, size, "> morph %d%%", static_cast<int>(engine.morphProgress() * 100.f));
		else if (engine.current >= 0)
			std::snprintf(out, size, "ATMOS %s %.8s", session::sceneTag(engine.current), engine.scene[engine.current].name);
		else
			std::snprintf(out, size, "ATMOS -");
	}
	void breathText(char* out, size_t size) const {
		float b = engine.energy();
		const char* word = b < 0.15f ? "still" : b < 0.35f ? "calm" : b < 0.6f ? "breath" : b < 0.85f ? "swell" : "full";
		if (friche)  // (v2 FRICHE) the strip is MENACE
			word = b < 0.35f ? "low" : b < 0.6f ? "menace" : b < 0.85f ? "MENACE" : "MENACE!";
		char bar[7] = "......";
		int n = static_cast<int>(b * 6.f + 0.5f);
		for (int i = 0; i < n && i < 6; i++)
			bar[i] = '#';
		std::snprintf(out, size, "%-7s%s", word, bar);
	}
	/// Where we are, for the header: NOTE, TRACK, CLIP, or the tab.
	void where(char* out, size_t size) const {
		if (cvPage())
			std::snprintf(out, size, "MOD:%s", cvOutPage() ? "CV OUT" : "CV IN");  // the jacks' pages say what they are
		else if (layerInsPage())  // the layer's insert: "BRUME  L3:PS-3100  FX:LAYER INSERT"
			std::snprintf(out, size, "%s", insSub() == 1 ? "FX:LAYER INS 2" : "FX:LAYER INSERT");
		else if (insPage())
			core::Insert::title(insSub(), out, size);
		else if (devPage > 0 && tabs.tabOf(devPage) == core::TAB_PAS && tabs.subOf(devPage) == 3)
			std::snprintf(out, size, "SEQ:%s", core::kClipPageName);
		else if (chainPage())
			std::snprintf(out, size, "SEQ:CHAIN");
		else if (fxSub() == kFxSendDuck)  // (dekel vue) its name, as on every machine
			std::snprintf(out, size, "FX:%s", core::kSendDuckPageName);
		else if (fxSub() == kFxSends)  // (v1 coherence)
			std::snprintf(out, size, "FX:%s", core::kSendsPageName);
		else if (shapePage(devPage) > 0)
			tabs.title(devPage, out, size);
		else if (devPage > 0 && tabs.tabOf(devPage) == core::TAB_AMPLI && tabs.subOf(devPage) > 0)  // (lot 7)
			std::snprintf(out, size, "AMP:MOD ENV");
		else if (matrixPage())  // (LOT0412 grille)
			std::snprintf(out, size, "SOURCE:MATRIX");
		else if (xpmPage())  // (lot 0412 rares2)
			std::snprintf(out, size, "SOURCE:MATRIX");
		else if (devPage > 0)
			tabs.title(devPage, out, size);
		else if (gateActive())
			std::snprintf(out, size, "GATE %s", gatePage ? "9-16" : "1-8");  // (v2 FRICHE)
		else if (keysActive())  // (lot0712) the keyboard and its layout
			std::snprintf(out, size, "%s", keysChroma ? "CHROMA" : "KEYS");
		else
			std::snprintf(out, size, "%s", modeName(mode));
	}
	/// The first line, the same on every machine (core::header):
	/// "BRUME  L3:PS-3100  NOTE  ABS FRZ".
	void header(core::Canvas& cv) const {
		char edited[16], w[20], badges[32];
		std::snprintf(edited, sizeof(edited), "L%d:%s", selected + 1, kindName(engine.layer[selected].want));
		where(w, sizeof(w));
		std::snprintf(badges, sizeof(badges), "%s%s%s%s", engine.absorb ? (absorbWarn() ? "ABS? " : "ABS ") : "", engine.freeze.held ? "FRZ " : "",
		              kv(kVoyageOn) > 0.5f ? "VOY " : "", engine.partials() ? "JI" : "");
		size_t n = std::strlen(badges);
		if (n && badges[n - 1] == ' ')
			badges[n - 1] = 0;
		core::modBadge(mod, badges, sizeof(badges));  // a cabled MOD jack has a target
		core::header(cv, machineName(), edited, w, badges);
	}
	/// A Device page: the controls of the selected layer.
	void renderPage(core::Canvas& cv) const {
		if (cvPage()) {
			if (cvOutPage())
				mod.drawOutPage(cv, modTable());
			else
				mod.drawInPage(cv, modTable());
			return;
		}
		if (layerInsPage()) {
			// The layer's insert: the mix's layout, encoder 3 names the layer (one place).
			core::insertDraw(cv, engine.layerIns[selected].s, insSub(), false);
			engine.layerIns[selected].markShown();  // finger on encoder 1 + New = its DICE
			if (insSub() == 0) {
				char who[12];
				std::snprintf(who, sizeof(who), "L%d:%s", selected + 1, kindName(engine.layer[selected].want));
				who[push::kDisplayColumnWidth] = 0;
				cv.setColumn(1, 2, "LAYER");
				cv.setColumn(2, 2, who);
			}
			return;
		}
		if (insPage()) {
			engine.ins.draw(cv, insSub());
			return;
		}
		if (matrixPage()) {  // (LOT0412 grille)
			matrixColumns(cv);
			return;
		}
		if (xpmPage()) {  // (lot 0412 rares2)
			xpmDraw(cv);
			return;
		}
		char buf[24];
		for (int e = 0; e < push::kEncoders; e++) {
			int id = slotOf(devPage, e);
			if (id < 0) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
				continue;
			}
			columnOf(e, id, buf, sizeof(buf), cv);
			// (ultime v2) FX 6/6 SEND/DUCK in the common words: Duck, DuckRel (the
			// same Duck and DuckRel, shown as every machine shows them).
			float lv;
			if (fxSub() == kFxSendDuck && (e == 3 || e == 6) && !lockShown(id, lv))
				cv.setColumn(1, e, e == 3 ? "Duck" : "DuckRel");
		}
	}
	/// (2026-12-24, familles) The name over control `id` at value `v`: the group of the engine,
	/// the family of a long list, else its own name.
	const char* listName(int id, float v) const {
		if (id >= kBBase && id < kModBase && (id - kBBase) % B_COUNT == B_ENGINE)
			return kKindTable.list().name(static_cast<int>(std::lround(v)));
		if (isSurf(id))
			return core::families::columnName(surfDef(id - kSurfBase).steps, v, nameOf(id));
		return nameOf(id);
	}
	/// Column `e` for control `id`: its name and value, or (Clip, a step of
	/// the voyage held, 2026-11-03) its lock on that step: "*" by its name.
	void columnOf(int e, int id, char* buf, size_t size, core::Canvas& cv) const {
		float lv;
		if (lockShown(id, lv)) {
			char name[16];
			std::snprintf(name, sizeof(name), "%.7s*", listName(id, lv));
			name[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, e, name);
			valuePlain(id, buf, size, &lv);
			core::offsetColumn(buf, size, engine.voyLock[voyHeld][engine.lockOf(voyHeld, lockRefOf(id))].mark());
		}
		else {
			cv.setColumn(1, e, isSurf(id) ? listName(id, surfValue(id - kSurfBase)) : id < kParamCount ? listName(id, kv(id)) : nameOf(id));
			valueText(id, buf, size);
		}
		cv.setColumn(2, e, buf);
	}

	/// (FINAL) Why BRUME is silent now, with the gesture (block 4 of line 1,
	/// before the breath): silent after a scene "nothing" or the common stop
	/// (a scene, or a pad, brings it back); every layer muted or at level 0;
	/// every layer out on its own LAYER jack; the Master at 0. False: it plays
	/// (or it is EMPTY, said apart).
	bool silentWhy(char* out, size_t size) const {
		if (machineEmpty())
			return false;
		if (engine.resting) {
			std::snprintf(out, size, "SILENT pad/scene");
			return true;
		}
		bool notes = engine.freeze.held || engine.morph.active;
		for (int l = 0; l < kLayers && !notes; l++)
			notes = engine.notesOf(l) != 0;
		if (!notes) {
			std::snprintf(out, size, "NO NOTES: pads");
			return true;
		}
		bool anyOn = false, anyLevel = false, anyMix = false;
		for (int l = 0; l < kLayers; l++) {
			bool on = !(engine.knob[pB(l, B_MUTE)] > 0.5f) && (!engine.anySolo() || engine.solo[l]);
			bool lev = on && engine.knob[pA(l, A_LEVEL)] > 0.001f;
			anyOn = anyOn || on;
			anyLevel = anyLevel || lev;
			anyMix = anyMix || (lev && !engine.separate[l]);
		}
		if (!anyOn)
			std::snprintf(out, size, "MUTED Shift+row");
		else if (!anyLevel)
			std::snprintf(out, size, "LEVELS 0: Track");
		else if (!anyMix)
			std::snprintf(out, size, "OUT: LAYER jacks");
		else if (engine.knob[pG(G_MASTER)] < 0.005f)
			std::snprintf(out, size, "MASTER 0:MACHINE");
		else
			return false;
		return true;
	}
	void render(core::Canvas& cv, int root, const theory::Scale& scale) {
		(void) root;
		(void) scale;
		rebuildTabs();
		renderPads(cv);
		// CV IN / CV OUT: row 8 = the LEARN pads under their encoders.
		if (cvPage())
			mod.drawPads(cv, cvOutPage(), hueOf(selected) == PushColor::White ? PushColor::Sky : hueOf(selected));
		renderButtons(cv);
		char buf[40];
		header(cv);
		atmosText(buf, sizeof(buf));
		cv.setBlock(0, 2, buf);
		if (mod.learning >= 0)
			mod.learnText(buf, sizeof(buf));  // a LEARN pad tapped: said until a control is turned
		else if (liveSet.learning >= 0)
			liveSet.learnText(buf, sizeof(buf));  // a LIVE encoder learning: the same
		else if (mode == MODE_TIME && voyHeld >= 0)
			std::snprintf(buf, sizeof(buf), "VOY %d held: LOCKS %d", voyHeld + 1, engine.locksOn(voyHeld));  // (2026-11-03)
		else if (chainPage()) {
			char t[32];  // (2026-11-04) PAS 5/5 CHAIN: what follows the atmosphere that plays
			chain.text(chainScene(), true, t, sizeof(t));
			std::snprintf(buf, sizeof(buf), std::strlen(t) <= 11 ? "CHAIN %s" : "%s", t);  // (corr surface) 17 characters: the link alone when "CHAIN" does not fit
		}
		else if (matrixPage())
			matrixCount(buf, sizeof(buf));  // (LOT0412 grille) the pins that play
		else if (silentWhy(buf, sizeof(buf)))
			;  // (FINAL) why BRUME is silent, and the gesture
		else
			breathText(buf, sizeof(buf));
		cv.setBlock(0, 3, buf);
		// An empty BRUME (2026-11-04): how to fill it (the atmospheres on
		// Browse's page 1, the layer's sounds on page 3; Shift + New = GEN).
		if (machineEmpty() && mod.learning < 0 && liveSet.learning < 0 && !chainPage()) {
			cv.setBlock(0, 2, "EMPTY Brws=ATMOS");  // (corr2 surface, S14) 16: off the slot
			cv.setBlock(0, 3, "Shift+New=GEN");  // (r2, J2) GEN fills it all
		}
		// (2026-11-05) A scene held: encoders 1-2 are its chain, said while held.
		int heldS = heldScene();
		if (heldS >= 0) {
			chain.text(heldS, true, buf, sizeof(buf));
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, "1 Next  2 Bars");
		}
		if (accentHeld) {
			// Accent held: Absorb, its source and its level.
			cv.setColumn(1, 0, "AbsSrc");
			absorbName(buf, sizeof(buf));
			buf[8] = 0;
			cv.setColumn(2, 0, buf);
			cv.setColumn(1, 1, "AbsLvl");
			valueText(pG(G_ABSORB_GAIN), buf, sizeof(buf));
			cv.setColumn(2, 1, buf);
			absorbName(buf, sizeof(buf));
			char line[48];
			std::snprintf(line, sizeof(line), "ABSORB %s: %s%s", engine.absorb ? "on" : "off", buf, absorbWarn() ? " - NO SOURCE" : "");
			cv.setBlock(1, 2, line);
		}
		else if (devPage > 0)
			renderPage(cv);
		else if (gateActive())
			gateColumns(cv);  // (v2 FRICHE)
		else {
			switch (mode) {
				case MODE_LAYERS:
					for (int l = 0; l < kLayers; l++) {
						cv.setColumn(1, l, kindName(engine.layer[l].want));
						if (kv(pB(l, B_MUTE)) > 0.5f)
							std::snprintf(buf, sizeof(buf), "MUTED");
						else
							valueText(pA(l, shift ? A_SEND : A_LEVEL), buf, sizeof(buf));
						cv.setColumn(2, l, buf);
					}
					break;
				case MODE_TIME:
					if (voyHeld >= 0) {
						// A step of the voyage held: the selected layer's eight, their locks.
						for (int e = 0; e < push::kEncoders; e++)
							columnOf(e, pA(selected, e), buf, sizeof(buf), cv);
					}
					else if (clipFocus) {
						int m = modSel;
						static const char* const names[kMoveEncoders] = {core::words::kLfoRate, "Depth", "Shape", "Layer", "Offset", "Move", "Sync"};
						for (int e = 0; e < kMoveEncoders; e++) {
							cv.setColumn(1, e, names[e]);
							if (e == 0 && engine.fin.modSync[m] > 0)  // (FINAL) on the tempo: its bars rule
								std::snprintf(buf, sizeof(buf), "%dbar", kModSyncBars[clampi(engine.fin.modSync[m], 0, kModSyncSteps - 1)]);
							else if (e == 0)
								timeText(modPeriodSeconds(kv(pM(m, M_RATE))), buf, sizeof(buf));
							else
								valueText(moveParam(m, e), buf, sizeof(buf));
							cv.setColumn(2, e, buf);
						}
						std::snprintf(buf, sizeof(buf), "MOD %d", m + 1);
						cv.setColumn(1, 7, buf);  // (corr3) the 8th: the 7th is Sync's
						std::snprintf(buf, sizeof(buf), "%+.2f", engine.move.out(m, engine.knob));
						cv.setColumn(2, 7, buf);
					}
					else
						for (int s = 0; s < kVoyageSteps; s++) {
							int a = static_cast<int>(std::lround(kv(kVoyageStep + s))) - 1;
							std::snprintf(buf, sizeof(buf), "%s%.7s", s == voySel ? ">" : "", a >= 0 ? engine.scene[a].name : "-");
							cv.setColumn(1, s, buf);
							std::snprintf(buf, sizeof(buf), "%dbar", static_cast<int>(voyageBars(kv(kVoyageDur + s))));
							cv.setColumn(2, s, a >= 0 ? buf : "");
						}
					break;
				default:
					for (int e = 0; e < push::kEncoders; e++) {
						if (!shift) {
							char name[24];
							liveColumn(e, name, sizeof(name), buf, sizeof(buf));
							cv.setColumn(1, e, name);
							cv.setColumn(2, e, buf);
							continue;
						}
						int id = encoderParam(e);
						std::snprintf(buf, sizeof(buf), "%d %.6s", e + 1, param(id).shortName);
						cv.setColumn(1, e, buf);
						valueText(id, buf, sizeof(buf));
						cv.setColumn(2, e, buf);
					}
					break;
			}
		}
		if (heldS >= 0) {  // (2026-11-05) the chain of the scene held on encoders 1-2
			cv.setColumn(1, 0, "Next");
			if (chain.chained(heldS))
				std::snprintf(buf, sizeof(buf), "%s", session::sceneTag(chain.next(heldS)));
			else
				std::snprintf(buf, sizeof(buf), "--");
			cv.setColumn(2, 0, buf);
			cv.setColumn(1, 1, "Bars");
			std::snprintf(buf, sizeof(buf), "%d bar%s", chain.times(heldS), chain.times(heldS) == 1 ? "" : "s");
			cv.setColumn(2, 1, buf);
		}
		if (matrixPage() && !newHeld)
			core::pageArrows(cv, matQuarter, 4);  // (LOT0412 grille) Left / Right: the quarter
		else if (gateShown() && !newHeld)
			core::pageArrows(cv, gatePage, 2);  // (lot 0812C, gestes, E7) FRICHE's GATE view: the steps 1-8 / 9-16
		guide.apply(cv, shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
		// (02/12) New held: the arrows taken (Core forwards them only then) and the names of the page over row 1
		if (newHeld) {
			const bool fr = friche;
			core::showStylePage(cv, stylePager, machineStyles(), [fr](int i) { return gen::styleName(gen::styleOf(fr, i)); });
		}
		publish();
	}

	/// The names of the buttons (Select / Shift held). The rows of pads are
	/// counted from the bottom (row 1 = the bottom row).
	void legend(core::Legend& l, bool shiftLayer) const {
		char name[9];
		if (devPage > 0 || mode == MODE_TIME) {  // Clip too (2026-11-04): the tabs; (lot 0812C, gestes, E5) Shift too (the row opens them, Shift or not: "MUTE 1-8" lied)
			for (int t = 0; t < core::TAB_COUNT; t++)
				l.setLower(t, t == core::TAB_PLUS ? "+SPACE" : core::kTabNames[t], devPage > 0 && tabs.tabOf(devPage) == t ? "here" : "");
		}
		else
			for (int i = 0; i < kLayers; i++) {
				if (shiftLayer)
					std::snprintf(name, sizeof(name), "MUTE %d", i + 1);
				else
					std::snprintf(name, sizeof(name), "%.8s", kindName(engine.layer[i].want));
				l.setLower(i, name, kv(pB(i, B_MUTE)) > 0.5f ? "muted" : (i == selected ? "select" : ""));
			}
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);  // (patterns32) the rack's page shown
			const Atmos& a = engine.scene[s];
			const char* state = s == queued ? "next" : s == engine.current ? "play" : a.used ? "" : "empty";
			char chained[12];
			if (chain.chained(s)) {  // (2026-11-04) where it goes: "play>S2"
				std::snprintf(chained, sizeof(chained), "%s>%s", state, session::sceneTag(chain.next(s)));
				state = chained;
			}
			l.setScene(b, a.used ? a.name : session::sceneTag(s), state);
		}
		if (shiftLayer) {
			l.setHint("SHIFT+scene: now (playing: restart)  +enc: console  +Clip: voyage");
			l.setHint2("SHIFT+New: GEN (+bottom pad: style, row 2: MUTATE kind)  Delete+New: anchor");
		}
		else {
			if (cvPage())
				l.setHint("%s", cvOutPage() ? core::kCvOutHint : core::kModInHint);
			else if (matrixPage()) {  // (LOT0412 grille)
				l.setHint("MATRIX tap=pin in/out Shift=green held+enc=wht/red/grn </>=quarter");
				l.setHint2("Del+pad=patch's Del+Shift+pad=all  enc3-8 Patch XMod Rate Cut Res Trp");
			}
			else if (layerInsPage())
				l.setHint("%s", insSub() == 1 ? core::kInsert2Hint : "LAYER INSERT: 1 effect (Sh: family) 2 mix 3 A/B (Sh: slide, B band) 4-8");
			else if (insPage())
				l.setHint("%s", insSub() == 1 ? core::kInsert2Hint : core::kInsertHint);
			else if (xpmPage())  // (lot 0412 rares2)
				l.setHint("MATRIX: 1 view  2 slot/LFO/ENV/RAMP  3-7 settings  Shift fine");
			else if (mode == MODE_TIME)
				l.setHint("rows 8-7 voyage (hold a step + enc = lock)  6-5 movement  4-1 field");
			else if (mode == MODE_LAYERS)
				l.setHint("row 1 mute  row 2 solo  rows 3-8 level  enc = level, Shift = send");
			else if (gateShown())  // (v2 FRICHE)
				l.setHint(friche ? "GATE: tap = step  Del+pad = clear  Dup+pad = copy  </> = 9-16  Note = notes"
				                 : "GATE: tap = step  Del+pad = clear  Dup+pad = copy  </> = 9-16  Note = field");  // (lot2012 brume2)
			else if (friche)
				l.setHint("tap = note on, again = off  press = %s  strip = MENACE  Note again = GATE", kPressWords[clampi(engine.extInt(X_PRESSTO), 0, PRESS_COUNT - 1)]);
			else
				l.setHint(keysActive() ? "KEYS: tap = note, again = off  In/Out = layer  Oct = octave  Note = GATE  Shift+Note = layout"
			                       : "tap = note, again = off  press = %s  strip = breath  Note again = KEYS",
			          kPressWords[clampi(engine.extInt(X_PRESSTO), 0, PRESS_COUNT - 1)]);
			// BRUME strikes no notes: its Accent and Repeat are its own (no roll here).
			if (!matrixPage())  // (LOT0412 grille) its own second line
				l.setHint2("Accent=ABSORB (held+enc1=source)  Repeat=FREEZE (held=while held)");
		}
	}

	void publish() {
		engine.ins.publish();
		int back = 1 - shownFront.load(std::memory_order_relaxed);
		Shown& s = shown[back];
		for (int l = 0; l < kLayers; l++) {
			s.level[l] = engine.layer[l].meter;
			s.mod[l] = engine.layer[l].modShown;
			s.kind[l] = engine.layer[l].want;
			s.notes[l] = engine.notesOf(l);
			s.muted[l] = kv(pB(l, B_MUTE)) > 0.5f;
		}
		s.current = engine.current;
		s.queued = queued;
		s.target = engine.morph.active ? engine.morph.target : -1;
		s.morph = engine.morphProgress();
		s.breath = engine.energy();
		s.absorb = engine.absorb;
		s.freeze = engine.freeze.held;
		s.voyage = kv(kVoyageOn) > 0.5f;
		s.voyageStep = engine.voyageStep;
		s.voyageLeft = engine.voyageLeft;
		uint32_t used = 0;  // (patterns32) the 32
		for (int i = 0; i < kScenes; i++)
			used |= engine.scene[i].used ? 1u << i : 0u;
		s.used = used;
		std::snprintf(s.atmos, sizeof(s.atmos), "%s", engine.current >= 0 ? engine.scene[engine.current].name : "");
		shownFront.store(back, std::memory_order_release);
		mod.publish();  // what the panel's jacks show
		liveSet.publish();
	}
	const Shown& front() const { return shown[shownFront.load(std::memory_order_acquire)]; }

	void status(char* buf, size_t size) const {
		char a[40];
		atmosText(a, sizeof(a));
		std::snprintf(buf, size, "%s  %s %d%%%s%s%s", a, friche ? "menace" : "breath", static_cast<int>(engine.energy() * 100.f),
		              engine.absorb ? (absorbWarn() ? "  ABSORB: no source" : "  ABSORB") : "", engine.freeze.held ? "  FREEZE" : "",
		              kv(kVoyageOn) > 0.5f ? "  VOYAGE" : "");
	}

	// --- Session -----------------------------------------------------------------------------
	/// (patterns32) How many atmospheres the patch lists: the eight of before
	/// always, more only up to the last that holds something (a light patch).
	int savedAtmos() const {
		int n = 8;
		for (int s = 8; s < kScenes; s++)
			if (engine.scene[s].used || ((engine.handKept >> s) & 1u) || chain.chained(s) || s == engine.current)
				n = s + 1;
		return n;
	}
	uint32_t usedMask() const {
		uint32_t m = 0;
		for (int s = 0; s < kScenes; s++)
			if (engine.scene[s].used)
				m |= 1u << s;
		return m;
	}

	// --- the patch ------------------------------------------------------------------------------
	// One text field (the module saves it as "state"), version 2 (2026-10-25:
	// the solos at the end; version 1 is read too): the page, the selected
	// layer, Absorb, the native panels of every engine of every column, the
	// notes held, the eight scenes, the solos; since 2026-11-02 the pedal, the
	// voyage where it is and a morph on its way. The Rack params are saved by
	// Rack. Not saved: the audio the grains, the tape loop and the freeze hold.
	// The UI thread calls these (they allocate).
	static void putFloats(std::string& out, const float* v, int n) {
		char b[24];
		for (int i = 0; i < n; i++) {
			std::snprintf(b, sizeof(b), " %.9g", static_cast<double>(v[i]));
			out += b;
		}
	}
	void save(std::string& out) const {
		char b[96];
		// (ultime) Version 3: the number of engines first (a version 1 or 2 has
		// nine lines "n" per layer), then as version 2.
		std::snprintf(b, sizeof(b), "brume 3 %d %d %d %d %d %d\n", K_COUNT, selected, mode, consoleCtl, engine.absorb ? 1 : 0, engine.current);
		out = b;
		for (int l = 0; l < kLayers; l++)
			for (int kd = 0; kd < K_COUNT; kd++) {
				out += "n";
				putFloats(out, engine.native[l][kd], nativeTable(kd).count);
				out += "\n";
			}
		out += "notes";
		for (int l = 0; l < kLayers; l++) {
			std::snprintf(b, sizeof(b), " %d", engine.notesOf(l));
			out += b;
		}
		out += "\n";
		// (patterns32) a light patch: the reader stops at the first line that is not "scene".
		const int saved = savedAtmos();
		for (int s = 0; s < saved; s++) {
			const Atmos& a = engine.scene[s];
			char name[9];
			std::snprintf(name, sizeof(name), "%s", a.name[0] ? a.name : "-");
			for (char& c : name)
				if (c == ' ')
					c = '_';
			std::snprintf(b, sizeof(b), "scene %d %s", a.used ? 1 : 0, name);
			out += b;
			putFloats(out, a.param, kParamCount);
			for (int l = 0; l < kLayers; l++) {
				std::snprintf(b, sizeof(b), " %d", a.notes[l]);
				out += b;
			}
			for (int l = 0; l < kLayers; l++)
				putFloats(out, a.native[l], kNativeMax);
			out += "\n";
		}
		out += "solo";
		for (int l = 0; l < kLayers; l++)
			out += engine.solo[l] ? " 1" : " 0";
		out += "\n";
		// (2026-11-02) What a patch lost before: the voyage where it was, the
		// morph on its way, the pedal. Without them a patch saved with the
		// voyage on started it again from its first step at the load, which
		// recalled that atmosphere over everything the patch held (the rates of
		// the modulators, every knob); one saved during a morph kept the knobs
		// half way and never reached the atmosphere. Each line is optional: a
		// patch of before has none (the voyage starts, no morph, no pedal).
		std::snprintf(b, sizeof(b), "latch %d", engine.sustain ? 1 : 0);
		out += b;
		for (int l = 0; l < kLayers; l++) {
			int m = 0;
			for (int r = 0; r < kRows; r++)
				if (engine.voice[l][r].on && engine.voice[l][r].pedal)
					m |= 1 << r;
			std::snprintf(b, sizeof(b), " %d", m);
			out += b;
		}
		out += "\n";
		std::snprintf(b, sizeof(b), "voyage %d %d", engine.voyageStep, engine.voyageWas ? 1 : 0);
		out += b;
		const float voy[2] = {engine.voyageLeft, engine.voyageLength};
		putFloats(out, voy, 2);
		out += "\n";
		const brume::Engine::Morph& mo = engine.morph;
		if (mo.active) {
			std::snprintf(b, sizeof(b), "morph %d %d", mo.target, mo.insPending ? 1 : 0);
			out += b;
			const float ts[2] = {mo.t, mo.seconds};
			putFloats(out, ts, 2);
			putFloats(out, mo.from, kParamCount);
			putFloats(out, mo.to, kParamCount);
			for (int i = 0; i < kParamCount; i++)
				out += mo.held[i] ? " 1" : " 0";
			for (int l = 0; l < kLayers; l++) {
				out += mo.sameKind[l] ? " 1" : " 0";
				putFloats(out, mo.nFrom[l], kNativeMax);
				putFloats(out, mo.nTo[l], kNativeMax);
			}
			// The atmosphere's insert, by key, to the end of the line.
			char ins[core::kInsertTextMax];
			(mo.insPending ? engine.insComing(0) : mo.insTo).write(ins, sizeof(ins));  // (corrlis) the hand's changes in it
			out += " ins ";
			out += ins;
			out += "\n";
			// (2026-11-03) The layers' inserts it brings half way, the doses it glides.
			if (mo.layerInsPending)
				for (int l = 0; l < kLayers; l++) {
					engine.insComing(1 + l).write(ins, sizeof(ins));
					std::snprintf(b, sizeof(b), "mlins %d ", l);
					out += b;
					out += ins;
					out += "\n";
				}
			for (int k = 0; k <= kLayers; k++)
				if (mo.doseGlide[k]) {
					std::snprintf(b, sizeof(b), "mdose %d", k);
					out += b;
					const float d[2] = {mo.doseFrom[k], mo.doseTo[k]};
					putFloats(out, d, 2);
					out += "\n";
				}
		}
		// (2026-11-03) GEN's settings, the locks of the voyage, MUTATE's anchor
		// (while a variation of it plays). Each line optional: a patch of
		// before has none (no lock, GEN's defaults, no anchor).
		std::snprintf(b, sizeof(b), "gen %d", genSet.style);
		out += b;
		const float g[3] = {genSet.density, genSet.mutate, genSet.voyage ? 1.f : 0.f};
		putFloats(out, g, 3);
		out += "\n";
		auto locks = [&](const char* tag, const VoyLock (*lk)[kVoyLocks]) {
			for (int s = 0; s < kVoyageSteps; s++)
				for (int k = 0; k < kVoyLocks; k++)
					if (lk[s][k].ref >= 0) {
						if (lk[s][k].hi > lk[s][k].lo)
							std::snprintf(b, sizeof(b), "%cdelta %d %d %.9g %.9g", tag[0], s, lk[s][k].ref, lk[s][k].lo, lk[s][k].hi);
						else
							std::snprintf(b, sizeof(b), "%s %d %d", tag, s, lk[s][k].ref);
						out += b;
						putFloats(out, &lk[s][k].v, 1);
						out += "\n";
					}
		};
		locks("vlock", engine.voyLock);
		if (mutated && anchorSerial == engine.sceneSerial) {
			out += "anchor";
			putFloats(out, anchor.a.param, kParamCount);
			for (int l = 0; l < kLayers; l++) {
				std::snprintf(b, sizeof(b), " %d", anchor.a.notes[l]);
				out += b;
			}
			for (int l = 0; l < kLayers; l++)
				putFloats(out, anchor.a.native[l], kNativeMax);
			out += "\n";
			locks("alock", anchor.locks);
		}
		// (2026-12-01) The KEYS view's notes: now (-1), the anchor (-2), the
		// atmospheres; a line only where there are any.
		auto keysLine = [&](int tag, const Atmos& a) {
			if (!anyKey(a))
				return;
			std::snprintf(b, sizeof(b), "keys %d", tag);
			out += b;
			putKeys(out, a.key);
			out += "\n";
		};
		Atmos nowKeys;
		for (int l = 0; l < kLayers; l++)
			for (int r = 0; r < kRows; r++)
				nowKeys.key[l][r] = engine.voice[l][r].on ? engine.voice[l][r].key : 0;
		keysLine(-1, nowKeys);
		if (mutated && anchorSerial == engine.sceneSerial)
			keysLine(-2, anchor.a);
		for (int s = 0; s < saved; s++)
			keysLine(s, engine.scene[s]);
		// (ultime) GEN's Target and engines (absent: ALL and CLASSIC, as before).
		std::snprintf(b, sizeof(b), "gtarget %d %d\n", genSet.target, genSet.pool ? 1 : 0);
		out += b;
		if (genSet.level != 4 || genSet.bars != 2) {  // (r2) absent: -21 LUFS, the style's lengths
			std::snprintf(b, sizeof(b), "glevel %d %d\n", genSet.level, genSet.bars);
			out += b;
		}
		if (genKeep) {  // (ultime v2) KEEP of the page GEN (absent: none kept, the text of before)
			std::snprintf(b, sizeof(b), "gkeep %d\n", genKeep);
			out += b;
		}
		// (v2 FRICHE) The pulses: what plays (-1), MUTATE's anchor (-2), the one
		// a morph brings (-3), each atmosphere's (its number). Absent: off.
		auto pulseLine = [&](int tag, const friche::Pulse& pu) {
			if (!pu.on)
				return;
			float pv[friche::kPulseFloats];
			friche::pulseTo(pu, pv);
			std::snprintf(b, sizeof(b), "pulse %d", tag);
			out += b;
			putFloats(out, pv, friche::kPulseFloats);
			out += "\n";
			if (friche::anyAcc(pu)) {  // (lot2012 rosee4) its steps' levels, after it; absent = full
				float av[friche::kAccFloats];
				friche::accTo(pu, av);
				std::snprintf(b, sizeof(b), "pacc %d", tag);
				out += b;
				putFloats(out, av, friche::kAccFloats);
				out += "\n";
			}
			if (friche::anyDrift(pu)) {  // (lot 2512, machines) DRIFT, after it; absent = none
				std::snprintf(b, sizeof(b), "pdrift %d", tag);
				out += b;
				putFloats(out, pu.drift, kLayers);
				out += "\n";
			}
		};
		pulseLine(-1, engine.pulse);
		if (mutated && anchorSerial == engine.sceneSerial)
			pulseLine(-2, anchor.a.pulse);
		if (engine.morph.active && engine.morph.pulsePending)
			pulseLine(-3, engine.pulseComing());
		for (int s = 0; s < saved; s++)
			if (engine.scene[s].used)
				pulseLine(s, engine.scene[s].pulse);
		// (lot0712) The KEYS view and its layout, last (a reader of before stops
		// at it); absent: the field, IN KEY (a patch of before, a new BRUME).
		if (keysView || keysChroma) {
			std::snprintf(b, sizeof(b), "kview %d %d\n", keysView ? 1 : 0, keysChroma ? 1 : 0);
			out += b;
		}
		// (lot 0812C, C7) CHORDS and the chord of each atmosphere, after the
		// rest (absent: OFF, every atmosphere on the root, as before).
		if (engine.chordMode) {
			std::snprintf(b, sizeof(b), "chord %d\n", engine.chordMode);
			out += b;
		}
		auto degLine = [&](int tag, int d) {
			if (!d)
				return;
			std::snprintf(b, sizeof(b), "adeg %d %d\n", tag, d);
			out += b;
		};
		degLine(-1, engine.degree);
		if (mutated && anchorSerial == engine.sceneSerial)
			degLine(-2, anchor.a.degree);
		for (int s = 0; s < saved; s++)
			if (engine.scene[s].used)
				degLine(s, engine.scene[s].degree);
		// (lot2012 filtres) The layers' own filters, last (a reader of before stops at
		// them): now (-1), the anchor (-2), what a morph brings (-3), the atmospheres.
		// A line only where one is not the Tone of before.
		auto filtLine = [&](int tag, const brume::LayerFilt& f) {
			if (!layerFiltUsed(f))
				return;
			float fv[kLayerFiltFloats];
			layerFiltTo(f, fv);
			std::snprintf(b, sizeof(b), "lfilt %d", tag);
			out += b;
			putFloats(out, fv, kLayerFiltFloats);
			out += "\n";
		};
		// (lot2012 restes3) XFM, after its "lfilt" (which sets the whole filter): "lxfm <tag> x1..x8".
		auto xfmLine = [&](int tag, const brume::LayerFilt& f) {
			if (!layerXfmUsed(f))
				return;
			std::snprintf(b, sizeof(b), "lxfm %d", tag);
			out += b;
			putFloats(out, f.xfm, kLayers);
			out += "\n";
		};
		auto lines = [&](int tag, const brume::LayerFilt& f) {
			filtLine(tag, f);
			xfmLine(tag, f);
			if (layerFenvUsed(f)) {  // (corrfiltres) "lfenv <tag> e1..e8", after its "lfilt"
				std::snprintf(b, sizeof(b), "lfenv %d", tag);
				out += b;
				putFloats(out, f.env, kLayers);
				out += "\n";
			}
			if (layerShapeUsed(f)) {  // (29/12) "lshape <tag> n place value...", after its "lfilt"
				std::snprintf(b, sizeof(b), "lshape %d", tag);
				out += b;
				layerShapeTo(f, out);
				out += "\n";
			}
			if (layerToneUsed(f)) {  // (29/12) "ltone <tag> e1..e8 r1..r8", after its "lfilt" and its "lfenv"
				float tv[kLayerToneFloats];
				layerToneTo(f, tv);
				std::snprintf(b, sizeof(b), "ltone %d", tag);
				out += b;
				putFloats(out, tv, kLayerToneFloats);
				out += "\n";
			}
		};
		lines(-1, engine.filt);
		if (mutated && anchorSerial == engine.sceneSerial)
			lines(-2, anchor.a.filt);
		if (engine.morph.active && engine.morph.filtPending)
			lines(-3, engine.filtComing());
		for (int s = 0; s < saved; s++)
			if (engine.scene[s].used)
				lines(s, engine.scene[s].filt);
	}
	/// The Rack params were set first (the module); the engines and the notes follow them.
	bool load(const char* text) {
		if (!text || (std::strncmp(text, "brume 1", 7) && std::strncmp(text, "brume 2", 7) && std::strncmp(text, "brume 3", 7)))
			return false;
		// (corr flux F3, analyse finale G37) a patch or a set put in place: the Undo of
		// before does not reach into it (an Undo just after a recall gave the old set back).
		undo.clear();
		wake();  // silenced from Session before a set came: the set plays
		queued = tgAsk = -1;
		std::memset(engine.morph.nHeld, 0, sizeof(engine.morph.nHeld));
		// (an2212 robot) A GEN's level still listened to (GEN LEVEL: some seconds) is the sound of
		// before's: it moved the LEVELs of the new one, and held them out of its morph.
		genTrim.stop();
		genTrim.upDb = GenTrim::kMaxUp;
		morphTrim = MT_OFF;
		mutTrim = false;
		bool v3 = !std::strncmp(text, "brume 3", 7);
		// (lot 0812C, C7) A patch without "chord" / "adeg" (every one of before):
		// CHORDS OFF, every atmosphere on the key's root.
		engine.chordMode = core::CF_OFF;
		engine.degree = 0;
		for (Atmos& a : engine.scene)
			a.degree = 0;
		const char* p = text + 7;
		char* end = nullptr;
		auto num = [&]() -> double {
			double v = std::strtod(p, &end);
			if (end == p)
				return 0.0;
			p = end;
			return v;
		};
		auto word = [&](const char* w) {
			while (*p == ' ' || *p == '\n')
				p++;
			size_t n = std::strlen(w);
			if (std::strncmp(p, w, n))
				return false;
			p += n;
			return true;
		};
		// (ultime) Version 3 says how many engines it holds; 1 and 2 held nine.
		int kinds = v3 ? static_cast<int>(num()) : kKindStride;
		if (kinds < 0 || kinds > 256)
			return false;
		selected = std::max(0, std::min(kLayers - 1, static_cast<int>(num())));
		int m = static_cast<int>(num());
		mode = m == 3 ? MODE_TIME : std::max(0, std::min(MODE_COUNT - 1, m));  // 3 was VOYAGE: Clip now
		consoleCtl = std::max(0, std::min(A_COUNT - 1, static_cast<int>(num())));
		engine.absorb = num() > 0.5;
		int cur = static_cast<int>(num());
		// (ultime) One line "n" per engine the text holds, read to its end: an
		// engine the text does not hold (a patch of before: those past the
		// ninth), or a control past those its line holds, starts from BRUME's
		// defaults; a line of an engine this code does not know is passed over.
		for (int l = 0; l < kLayers; l++) {
			for (int kd = 0; kd < K_COUNT; kd++)
				if (kd >= kinds)
					nativeDefaults(kd, engine.native[l][kd]);
			for (int kd = 0; kd < kinds; kd++) {
				if (!word("n"))
					return false;
				float row[kNativeMax] = {};
				int known = kd < K_COUNT ? nativeTable(kd).count : 0;
				if (kd < K_COUNT)
					nativeDefaults(kd, row);
				for (int i = 0;; i++) {
					while (*p == ' ' || *p == '\t' || *p == '\r')
						p++;
					if (!*p || *p == '\n')
						break;
					double v = std::strtod(p, &end);
					if (end == p)
						break;
					p = end;
					if (i < known)
						row[i] = static_cast<float>(v);
				}
				if (kd < K_COUNT)
					std::memcpy(engine.native[l][kd], row, sizeof(row));
			}
		}
		uint8_t notes[kLayers] = {}, keyNow[kLayers][kRows] = {};
		if (word("notes"))
			for (int l = 0; l < kLayers; l++)
				notes[l] = static_cast<uint8_t>(num());
		for (int s = 0; s < kScenes; s++) {
			if (!word("scene")) {
				// (patterns32) B-D it does not list: empty; A1-A8 it does not list (an
				// early patch with no scene lines) stay as they were, as before.
				for (int e = s < 8 ? 8 : s; e < kScenes; e++)
					engine.scene[e] = Atmos();
				break;
			}
			Atmos& a = engine.scene[s];
			std::memset(a.key, 0, sizeof(a.key));  // (2026-12-01) its line comes later, if any
			a.used = num() > 0.5;
			while (*p == ' ')
				p++;
			int n = 0;
			while (*p && *p != ' ' && n < 8)
				a.name[n++] = *p == '_' ? ' ' : *p, p++;
			a.name[n] = 0;
			while (*p && *p != ' ')
				p++;
			for (int i = 0; i < kParamCount; i++)
				a.param[i] = static_cast<float>(num());
			for (int l = 0; l < kLayers; l++)
				a.notes[l] = static_cast<uint8_t>(num());
			for (int l = 0; l < kLayers; l++)
				for (int i = 0; i < kNativeMax; i++)
					a.native[l][i] = static_cast<float>(num());
		}
		for (bool& s : engine.solo)
			s = false;
		if (word("solo"))
			for (int l = 0; l < kLayers; l++)
				engine.solo[l] = num() > 0.5;
		// (2026-11-02) The pedal, the voyage, the morph (absent: a patch of
		// before; a morph or a voyage of the patch played before this load
		// does not go on over it).
		bool latch = false;
		uint8_t pedal[kLayers] = {};
		if (word("latch")) {
			latch = num() > 0.5;
			for (int l = 0; l < kLayers; l++)
				pedal[l] = static_cast<uint8_t>(num());
		}
		engine.voyageStep = -1;
		engine.voyageWas = false;
		engine.voyageLeft = engine.voyageLength = 0.f;
		if (word("voyage")) {
			int st = static_cast<int>(num());
			engine.voyageStep = st >= 0 && st < kVoyageSteps ? st : -1;
			engine.voyageWas = num() > 0.5;
			engine.voyageLeft = static_cast<float>(num());
			engine.voyageLength = static_cast<float>(num());
		}
		brume::Engine::Morph& mo = engine.morph;
		mo.active = false;
		mo.insPending = false;
		mo.layerInsPending = false;
		for (bool& d : mo.doseGlide)
			d = false;
		mo.t = 1.f;
		mo.target = -1;
		std::memset(mo.held, 0, sizeof(mo.held));
		if (word("morph")) {
			mo.target = std::max(-1, std::min(kScenes - 1, static_cast<int>(num())));
			bool pending = num() > 0.5;
			mo.t = std::max(0.f, std::min(1.f, static_cast<float>(num())));
			mo.seconds = static_cast<float>(num());
			for (int i = 0; i < kParamCount; i++)
				mo.from[i] = static_cast<float>(num());
			for (int i = 0; i < kParamCount; i++)
				mo.to[i] = static_cast<float>(num());
			for (int i = 0; i < kParamCount; i++)
				mo.held[i] = num() > 0.5;
			for (int l = 0; l < kLayers; l++) {
				mo.sameKind[l] = num() > 0.5;
				for (int i = 0; i < kNativeMax; i++)
					mo.nFrom[l][i] = static_cast<float>(num());
				for (int i = 0; i < kNativeMax; i++)
					mo.nTo[l][i] = static_cast<float>(num());
			}
			// The insert it brings half way: the rest of the line.
			char ins[core::kInsertTextMax];
			size_t n = 0;
			if (word("ins")) {
				while (*p == ' ')
					p++;
				while (*p && *p != '\n' && n + 1 < sizeof(ins))
					ins[n++] = *p++;
			}
			ins[n] = 0;
			mo.insTo.read(ins);
			mo.insPending = pending;
			mo.active = true;
		}
		// (2026-11-03) The optional lines after it, in any order.
		genSet = GenSettings();
		genKeep = 0;  // (ultime v2) absent: none kept
		keysView = keysChroma = false;  // (lot0712) absent: the field, IN KEY (the view of before)
		// (v2 FRICHE) the pulses come in the lines below (absent: off, a BRUME)
		engine.pulse = friche::Pulse();
		engine.morph.pulsePending = false;
		for (Atmos& sc : engine.scene)
			sc.pulse = friche::Pulse();
		// (lot2012 filtres) the layers' own filters too (absent: the Tone, a patch of before)
		engine.filt = brume::LayerFilt();
		engine.morph.filtPending = false;
		for (Atmos& sc : engine.scene)
			sc.filt = brume::LayerFilt();
		anchor.a.filt = brume::LayerFilt();
		for (int s = 0; s < kVoyageSteps; s++)
			engine.clearLocks(s);
		mutated = false;
		gen::Material& an = anchor;
		bool anchored = false;
		for (int s = 0; s < kVoyageSteps; s++)
			for (int k = 0; k < kVoyLocks; k++)
				an.locks[s][k] = VoyLock();
		auto restOfLine = [&](char* buf, size_t size) {
			size_t n = 0;
			while (*p == ' ')
				p++;
			while (*p && *p != '\n' && n + 1 < size)
				buf[n++] = *p++;
			while (*p && *p != '\n')
				p++;
			buf[n] = 0;
		};
		auto lockLine = [&](VoyLock (*lk)[kVoyLocks], bool relative = false) {
			int s = static_cast<int>(num()), ref = static_cast<int>(num());
			const float lo = relative ? float(num()) : 0.f, hi = relative ? float(num()) : 0.f;
			float v = static_cast<float>(num());
			if (s < 0 || s >= kVoyageSteps || !brume::Engine::lockable(ref) || !std::isfinite(v))
				return;
			for (int k = 0; k < kVoyLocks; k++)
				if (lk[s][k].ref < 0 || lk[s][k].ref == ref) {
					lk[s][k].ref = ref;
					lk[s][k].lo = lo;
					lk[s][k].hi = hi;
					lk[s][k].v = relative ? v : isLayerShape(ref - kSurfBase) ? core::shape::clampCtl(shapeIndex(ref - kSurfBase), v) : v;
					return;
				}
		};
		for (;;) {
			if (word("gen")) {
				genSet.style = clampi(static_cast<int>(num()), 0, gen::ST_COUNT - 1);
				genSet.density = clamp01(static_cast<float>(num()));
				genSet.mutate = clamp01(static_cast<float>(num()));
				genSet.voyage = num() > 0.5;
			}
			else if (word("gtarget")) {  // (ultime)
				genSet.target = clampi(static_cast<int>(num()), 0, gen::TG_COUNT - 1);
				genSet.pool = num() > 0.5;
			}
			else if (word("layout"))  // (r2) SIMPLE / EXPERT; (dekel vue) read, every BRUME is EXPERT
				num();
			else if (word("glevel")) {  // (r2)
				genSet.level = clampi(static_cast<int>(num()), 0, 7);
				genSet.bars = clampi(static_cast<int>(num()), 0, 4);
			}
			else if (word("gkeep"))  // (ultime v2)
				genKeep = static_cast<uint8_t>(clampi(static_cast<int>(num()), 0, 255));
			else if (word("vdelta"))
				lockLine(engine.voyLock, true);
			else if (word("adelta"))
				lockLine(an.locks, true);
			else if (word("vlock"))
				lockLine(engine.voyLock);
			else if (word("alock"))
				lockLine(an.locks);
			else if (word("mlins")) {
				int l = static_cast<int>(num());
				char text[core::kInsertTextMax];
				restOfLine(text, sizeof(text));
				if (l >= 0 && l < kLayers && mo.active) {
					mo.layerInsTo[l].read(text);
					mo.layerInsPending = true;
				}
			}
			else if (word("mdose")) {
				int k = static_cast<int>(num());
				float from = static_cast<float>(num()), to = static_cast<float>(num());
				if (k >= 0 && k <= kLayers && mo.active) {
					mo.doseGlide[k] = true;
					mo.doseFrom[k] = clamp01(from);
					mo.doseTo[k] = clamp01(to);
				}
			}
			else if (word("chord"))  // (lot 0812C, C7)
				engine.chordMode = clampi(static_cast<int>(num()), core::CF_OFF, core::CF_PEDAL);
			else if (word("adeg")) {
				const int tag = static_cast<int>(num());
				const int8_t d = static_cast<int8_t>(clampi(static_cast<int>(num()), -12, 12));
				if (tag == -1)
					engine.degree = d;
				else if (tag == -2)
					an.a.degree = d;
				else if (tag >= 0 && tag < kScenes)
					engine.scene[tag].degree = d;
			}
			else if (word("kview")) {  // (lot0712)
				keysView = num() > 0.5;
				keysChroma = num() > 0.5;
			}
			else if (word("keys")) {  // (2026-12-01)
				int tag = static_cast<int>(num());
				for (int l = 0; l < kLayers; l++)
					for (int r = 0; r < kRows; r++) {
						const uint8_t k = keyFrom(num());
						if (tag == -1)
							keyNow[l][r] = k;
						else if (tag == -2)
							an.a.key[l][r] = k;
						else if (tag >= 0 && tag < kScenes)
							engine.scene[tag].key[l][r] = k;
					}
			}
			else if (word("pulse")) {  // (v2 FRICHE)
				int tag = static_cast<int>(num());
				float pv[friche::kPulseFloats];
				for (float& v : pv)
					v = static_cast<float>(num());
				friche::Pulse pu;
				friche::pulseFrom(pu, pv);
				if (tag == -1)
					engine.pulse = pu;
				else if (tag == -2)
					an.a.pulse = pu;
				else if (tag == -3 && mo.active) {
					mo.pulseTo = pu;
					mo.pulsePending = true;
				}
				else if (tag >= 0 && tag < kScenes)
					engine.scene[tag].pulse = pu;
			}
			else if (word("pacc")) {  // (lot2012 rosee4) the steps' levels of the pulse line before it
				int tag = static_cast<int>(num());
				float av[friche::kAccFloats];
				for (float& v : av)
					v = static_cast<float>(num());
				friche::Pulse* pu = tag == -1 ? &engine.pulse : tag == -2 ? &an.a.pulse : (tag == -3 && mo.active) ? &mo.pulseTo : (tag >= 0 && tag < kScenes) ? &engine.scene[tag].pulse : nullptr;
				if (pu)
					friche::accFrom(*pu, av);
			}
			else if (word("pdrift")) {  // (lot 2512, machines) DRIFT of the pulse line before it
				int tag = static_cast<int>(num());
				float dv[kLayers];
				for (float& v : dv)
					v = static_cast<float>(num());
				friche::Pulse* pu = tag == -1 ? &engine.pulse : tag == -2 ? &an.a.pulse : (tag == -3 && mo.active) ? &mo.pulseTo : (tag >= 0 && tag < kScenes) ? &engine.scene[tag].pulse : nullptr;
				if (pu)
					friche::driftFrom(*pu, dv);
			}
			else if (word("lfilt")) {  // (lot2012 filtres)
				int tag = static_cast<int>(num());
				float fv[kLayerFiltFloats];
				for (float& v : fv)
					v = static_cast<float>(num());
				brume::LayerFilt f;
				layerFiltFrom(f, fv);
				layerToneRest(f);  // (29/12) a RESO on the Tone, not heard before: only "ltone" says it
				if (tag == -1)
					engine.filt = f;
				else if (tag == -2)
					an.a.filt = f;
				else if (tag == -3 && mo.active) {
					mo.filtTo = f;
					mo.filtPending = true;
				}
				else if (tag >= 0 && tag < kScenes)
					engine.scene[tag].filt = f;
			}
			else if (word("lfenv")) {  // (corrfiltres) ENV, after its "lfilt"
				int tag = static_cast<int>(num());
				float ev[kLayers];
				for (float& v : ev)
					v = static_cast<float>(num());
				brume::LayerFilt* f = tag == -1 ? &engine.filt : tag == -2 ? &an.a.filt : (tag == -3 && mo.active) ? &mo.filtTo : (tag >= 0 && tag < kScenes) ? &engine.scene[tag].filt : nullptr;
				if (f)
					for (int l = 0; l < kLayers; l++)
						f->env[l] = layerOnTone(*f, l) ? 0.f : clampFenv(ev[l]);  // (29/12) as its RESO
				if (tag == -3 && mo.active)
					mo.filtPending = true;
			}
			else if (word("ltone")) {  // (29/12) the ENV and the RESO of the layers on the Tone, after its "lfilt"
				int tag = static_cast<int>(num());
				float tv[kLayerToneFloats];
				for (float& v : tv)
					v = static_cast<float>(num());
				brume::LayerFilt* f = tag == -1 ? &engine.filt : tag == -2 ? &an.a.filt : (tag == -3 && mo.active) ? &mo.filtTo : (tag >= 0 && tag < kScenes) ? &engine.scene[tag].filt : nullptr;
				if (f)
					layerToneFrom(*f, tv);
				if (tag == -3 && mo.active)
					mo.filtPending = true;
			}
			else if (word("lshape")) {  // (29/12) the shape of the layers, after its "lfilt"
				int tag = static_cast<int>(num());
				brume::LayerFilt read;
				layerShapeFrom(read, num);
				brume::LayerFilt* f = tag == -1 ? &engine.filt : tag == -2 ? &an.a.filt : (tag == -3 && mo.active) ? &mo.filtTo : (tag >= 0 && tag < kScenes) ? &engine.scene[tag].filt : nullptr;
				if (f)
					for (int l = 0; l < kLayers; l++)
						f->shape[l] = read.shape[l];
				if (tag == -3 && mo.active)
					mo.filtPending = true;
			}
			else if (word("lxfm")) {  // (lot2012 restes3) XFM, after its "lfilt"
				int tag = static_cast<int>(num());
				float xv[kLayers];
				for (float& v : xv)
					v = static_cast<float>(num());
				brume::LayerFilt* f = tag == -1 ? &engine.filt : tag == -2 ? &an.a.filt : (tag == -3 && mo.active) ? &mo.filtTo : (tag >= 0 && tag < kScenes) ? &engine.scene[tag].filt : nullptr;
				if (f)
					for (int l = 0; l < kLayers; l++)
						f->xfm[l] = clampXfm(xv[l]);
				if (tag == -3 && mo.active)
					mo.filtPending = true;
			}
			else if (word("anchor")) {
				for (int i = 0; i < kParamCount; i++)
					an.a.param[i] = static_cast<float>(num());
				for (int l = 0; l < kLayers; l++)
					an.a.notes[l] = static_cast<uint8_t>(num());
				for (int l = 0; l < kLayers; l++)
					for (int i = 0; i < kNativeMax; i++)
						an.a.native[l][i] = static_cast<float>(num());
				an.a.used = true;
				anchored = true;
			}
			else
				break;
		}
		genSet.style = styleIn(genSet.style);  // (v2 FRICHE) each machine its eight styles
		engine.sustain = false;  // the notes below as they are; the pedal after them
		// The engines the params name, at once; then the notes.
		for (int l = 0; l < kLayers; l++) {
			int kd = engine.kindParam(l);
			if (engine.layer[l].want == kd || engine.mayTake(l, kd)) {
				engine.layer[l].want = engine.layer[l].kind = kd;
				engine.layer[l].switchGain = 1.f;
				engine.layer[l].switchWait = 0.f;
			}
		}
		for (int l = 0; l < kLayers; l++) {
			int kd = engine.kindParam(l);
			if (engine.layer[l].want != kd && engine.mayTake(l, kd))
				engine.layer[l].want = engine.layer[l].kind = kd;
			engine.setNotes(l, notes[l], 1.f, 1.f, keyNow[l]);
		}
		// The pedal after the notes (a note it holds is on, and goes when it lifts).
		engine.sustain = latch;
		for (int l = 0; l < kLayers; l++)
			for (int r = 0; r < kRows; r++)
				engine.voice[l][r].pedal = latch && engine.voice[l][r].on && ((pedal[l] >> r) & 1);
		engine.current = std::max(-1, std::min(kScenes - 1, cur));
		rebuildTabs();
		engine.morphFromHere();  // (corrlis)
		mutated = anchored;  // a variation played: Delete + New finds its anchor again
		anchorSerial = engine.sceneSerial;
		voyHeld = -1;
		newHeld = genArmed = false;
		pendWhat = PEND_NONE;  // (ultime) nothing of the patch before waits for the bar
		return true;
	}

	// --- rack transitions (Core wires them at the merge) -----------------------------------------
	void transition(int kind, float progress, int spanTicks = 0) { engine.transition(kind, progress, spanTicks); }
	void rackEnergy(float offset) { engine.rackEnergy(offset); }
	// (2026-11-05) wave 4: the rack crossfader (core/RackXfade.hpp, BrumeEngine).
	void rackXfade(int pattern, float x) { engine.rackXfade(pattern, x); }
	void rackXfadeEnd(int how) {
		engine.rackXfadeEnd(how);
		xfDropAt = how == core::XF_DROP ? static_cast<int64_t>(undo.serial) : -1;
	}
	int64_t xfDropAt = -1;  // DROP: the serial of Undo then, -1 = TAKE
	/// An edit since the DROP: what plays is the atmosphere's own again.
	void xfFollow() {
		if (engine.xfTaken && xfDropAt >= 0 && xfDropAt != static_cast<int64_t>(undo.serial))
			engine.xfTaken = false;
	}
};

}  // namespace pushbrume
