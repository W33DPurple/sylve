#pragma once
// Push RECOLTE — the live audio looper, designed for the Push. Pure C++17, no
// Rack header: tests/test_recolte.cpp drives it with the host compiler.
//
// Eight stereo tracks of loops on the eight columns of pads (and the eight
// encoders, the eight buttons of the row above the pads), on Push Core's bars.
// The unified charter of the machines (25/10/2026): the same gestures as
// BRUME, its neighbour of eight columns.
//   Note   JEU     column = a track, rows 8-1 = its eight slices (top = the
//                  first; bright = loud, white = the head). Tap = that slice
//                  on the next 1/16 (Device > PAS, QUANT), then the loop is
//                  back in phase; hold = the slice loops; a stopped track
//                  starts there. Encoders: the selected track (Level, Pan,
//                  Filter, Reso, Half, Rev, Source, Mute); Shift + encoder n:
//                  track n's control last touched (a console).
//   Clip   CAPTURE column = a track, rows 8-1 = its bars (16 bars: PAGE < > =
//                  bars 1-8 / 9-16; red = being captured, white = the bar
//                  playing). Tap = select the track, again = play / stop on
//                  the next bar (Shift: now). Row above the pads: PAGE < >,
//                  LEN - + (the bars of the selected track: its next capture,
//                  or a loop played shorter / repeated longer), RETRO, DUB,
//                  SOURCE, MON. Encoders: the eight tracks' sources.
//   Track  CONSOLE row 1 mute, row 2 solo, rows 3-8 the level (a fader);
//                  encoders = the levels, Shift = the filters.
//   Device         the tabs (core/Tabs.hpp) of the selected track: SOURCE
//                  (source, input gain, monitor), FILTRE (filter, reso, the
//                  sweep of the strip), AMPLI (level, pan, mute, master), FX
//                  (space, stutter rate, crossfade; (lot 0812H) FX 4/4
//                  encoders 5-8 CRUSH RING COMB WOW of the track, the
//                  deformations of the module Grain), PAS (slice quantize,
//                  half, reverse), MACHINE (master, input gain, quantize,
//                  crossfade, space).
// Everywhere: the row above the pads selects a track (Shift: mute it; Delete:
// clear it; Duplicate: the selected track copied there) in Note and Track;
// In / Out = the track before / after. New = capture into the selected track
// (or the one whose button or pad is held) from the next bar, the length of
// Fixed Length when it is set (Fixed Length + scene: 1, 2, 4, 8, 16 bars),
// else the track's own (LEN); New again = cancel. Record = the same on an
// empty track, OVERDUB on a track that holds a loop (passes of one loop;
// Record again = the pass ends, then the dub stops). Shift + Record (or
// RETRO; lot1512 surface: Shift + New = GEN) = RETRO: the last bars played, already in memory, become
// the loop (it goes on in phase). Repeat held = STUTTER: every playing track
// repeats its last 1/16 (scene buttons while Repeat is held = the rate; let
// go with Shift down: it stays). Octave - = HALF speed of the selected track,
// Octave + = REVERSE. Accent = monitor the IN jacks. The strip = SWEEP, a
// filter on the whole output (centre = open, down = low-pass, up = high-pass;
// it stays where it is left). Scene buttons = the eight scenes, the state of
// the eight tracks (which loops play, which are muted): tap = on the next bar,
// Shift + tap = now, hold = store (an empty scene or the one that plays,
// never over another filled one: core/SceneHold.hpp), Delete + tap = clear,
// Duplicate + tap =
// the scene playing copied there. Undo = sixteen levels (Shift + Undo = redo):
// the audio of the last take replaced comes back (capture, retro, the last
// overdub pass, a clear, a copy); an older one is said lost. User = the eight
// loops into the bank as WAV files (Browse > User to load them back).
// THE CHAIN OF THE SCENES (2026-11-04, core/SceneChain.hpp, RACINE's gesture):
// a scene held + another scene tapped = the scene held chains to the other
// (the same pair again = off); after its bars, RECOLTE goes there by itself on
// the bar line, as a tap of its button would. A pass is one bar: Device > PAS
// 3/3 CHAIN, Next (the scene that follows the scene playing) and Bars (how many
// bars before it, 1-64). A scene waiting by hand goes first. The next scene of
// the one playing blinks yellow. Saved with the patch ("sceneChain"), in the
// Undo; Delete + scene takes its chain off, Duplicate + scene copies it. The
// panel: Ctrl + click a scene = "Chain to..." (right click stays "store").
// THE LIVE BATCH (2026-11-05, charter "Live rules"):
//   * the scene that plays: a tap = nothing (the display says "S3 PLAYING
//     Shift=restart"); Shift + tap = its tracks start again from bar 1 now;
//     Select + scene = recall it (RECOLTE has no AUTO STORE); a scene held +
//     encoder 1 = Next, encoder 2 = Bars of its chain (shown while held);
//   * Note's encoders: Level, Pan, Filter, Reso, Half, Rev, KEEP (what an
//     overdub pass keeps of the one before: the feedback) and START (the
//     slice the loop starts on): Source is in SOURCE and Clip, Mute is Shift
//     + the track's button, or Mute held + it (Solo held + it = solo);
//   * Delete + a track's button (or a pad of it) clears its loop only when
//     pressed again within a second ("DELETE LOOP 3? again"); Undo as before;
//   * the memory of RETRO follows its source, not the track selected: a track
//     of another source selected loses nothing (the display says what the
//     memory holds); turning the Source of the selected track moves it;
//   * the strip is SWEEP and says so; RACK NRG (MACHINE) decides what
//     Session's ENERGY does here: off (the default) or the sweep;
//   * an empty RECOLTE says "EMPTY  New=REC  Shift+Rec=RETRO" (lot1512 surface);
//   * the LIVE page (core/Live.hpp) = the eight encoders of Note, and the
//     editor of the panel (core/Editor.hpp): every tab, for each track.
#include "../../core/ModSpan.hpp"  // (corrfiltres) modGrown
#include "../../core/FmtValue.hpp"  // (corr surface) one way to write a value
#include "../../core/Editor.hpp"
#include "../../core/DuckLaw.hpp"
#include "../../core/SharedFxPage.hpp"  // (dekel vue) the names of REVERB/ECHO/DUCK
#include "../../core/Guide.hpp"
#include "../../core/RackNrg.hpp"  // (lot 0812B) the rack's reach of its ENERGY
#include "../../core/InsertMod.hpp"
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"  // (patterns32) 32 scenes, the rack page on the buttons
#include "../../core/RackXfade.hpp"  // (r2) the rack crossfader
#include "../../core/SliceShelf.hpp"  // (2026-11-05) wave 3: a slice for FORET
#include "../../core/SpscQueue.hpp"
#include "../../core/StepGrammar.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../Machine.hpp"
#include "RecolteEngine.hpp"
#include "../../core/Liberty.hpp"
#include "../../core/GenFresh.hpp"  // (lot 29) mix(): what the last GEN were
#include "BreakGen.hpp"  // (lot2012 recolte2) the steps GEN in the rack's genre
#include "TempoDetect.hpp"  // (2026-12-11, long WAV) the tempo of a file loaded
#include "../../core/InputStrip.hpp"  // (lot 0812H entree) "IN -12dB", "IN CLIP"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../rosee/PushShape.hpp"

namespace pushrecolte {

using namespace recolte;
using push::ButtonColor;
using push::Led;
using push::PushColor;

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

/// The pages, on the buttons Note, Track and Clip (saved: never renumbered).
enum Mode { MODE_NOTE, MODE_TRACK, MODE_CLIP, MODE_COUNT };
inline const char* modeName(int m) {
	static const char* const n[MODE_COUNT] = {"NOTE", "TRACK", "CLIP"};
	return n[m >= 0 && m < MODE_COUNT ? m : 0];
}
constexpr float kHoldSeconds = core::kSceneStoreSeconds;

/// The hue of each track.
inline PushColor hueOf(int t) {
	static const PushColor h[kTracks] = {PushColor::Amber, PushColor::Lime, PushColor::Turquoise, PushColor::Sky,
	                                     PushColor::Blue, PushColor::Orchid, PushColor::Pink, PushColor::Yellow};
	return h[t & 7];
}
inline PushColor shadeOf(int t, float level) {
	PushColor h = hueOf(t);
	if (level <= 0.f)
		return PushColor::Off;
	return level > 0.7f ? push::light(h) : level > 0.4f ? h : level > 0.15f ? push::dim(h) : push::dark(h);
}

/// The row above the pads in Clip: the grammar's PAGE < > LEN - + (the bars),
/// then RECOLTE's four.
enum ClipTool { CT_RETRO = core::ROW_TOOL1, CT_DUB, CT_SOURCE, CT_MON };
constexpr const char* kClipRowNames[push::kRowButtons] = {"PAGE <", "PAGE >", "LEN -", "LEN +", "RETRO", "DUB", "SOURCE", "MON"};
/// (2026-11-04) PAS 2/2 CLIP: the old row of Clip as six encoders, under the
/// same names (PAGE < > and LEN - + one encoder each). Their "ids" on that
/// page are kClipCtl + the encoder: no Rack param, nothing saved.
// (r1) 7 SL GEN (right: a new order of the slices; left: the loop intact),
// 8 SL AMT (how far the order goes from the loop): the GEN of RECOLTE, New
// staying the capture.
enum ClipCtl { CC_PAGE, CC_LEN, CC_RETRO, CC_DUB, CC_SOURCE, CC_MON, CC_SGEN, CC_SAMT, CC_COUNT };
constexpr const char* kClipCtlNames[CC_COUNT] = {"PAGE", "LEN", "RETRO", "DUB", "SOURCE", "MON", "SL GEN", "SL AMT"};
constexpr int kClipCtl = 10000;
/// (2026-11-04) PAS 3/3 CHAIN: Next and Bars of the scene playing (no Rack
/// param, saved as "sceneChain"); their "ids" follow those of CLIP.
enum ChainCtl { CH_NEXT, CH_BARS, CH_COUNT };
constexpr const char* kChainCtlNames[CH_COUNT] = {"Next", "Bars"};
constexpr int kChainCtl = kClipCtl + CC_COUNT;

// --- (2026-11-05) the tabs, what each encoder of a page turns, as free functions ------
// (the MOD-style table of the LIVE page and the editor are built from them)
/// (2026-11-13, ultime) MOD 1/1: the LFO of the routes of MOD (core::ModLfo:
/// Rate, Shape, Sync; no Rack param, saved as "modLfo"); their "ids" follow CHAIN's.
enum LfoCtl { LF_RATE, LF_SHAPE, LF_SYNC, LF_COUNT };
constexpr int kLfoCtl = kChainCtl + CH_COUNT;
/// (2026-11-13, ultime) FX 2/3 TRK INSERT, 3/3 TRK INSERT 2: the insert of the
/// selected track (core::Insert, as FORET's tracks): its encoders are the
/// insert's own (no Rack param).
constexpr int kInsertCtl = kLfoCtl + LF_COUNT;  // + the encoder
/// (2026-12-11, long WAV) AMPLI encoders 7-8 of the track: the tempo of the
/// file it holds (File BPM: Core's tempo / it = the speed; Shift = fine) and
/// its gestures (x2 /2: right = x2, left = /2, once a turn; Shift + it = RAW
/// on / off). No Rack param: in the take (Undo), saved as "f" lines.
enum FileCtl { FC_BPM, FC_X2, FC_COUNT };
constexpr int kFileCtl = 20000;
constexpr const char* kFileCtlNames[FC_COUNT] = {"File BPM", "x2 /2"};
inline bool isFileCtl(int id) { return id >= kFileCtl && id < kFileCtl + FC_COUNT; }
/// (lot1512 liste) RECOLTE's DUCK (it had none: "RECOLTE has no duck"): the machine under
/// the kick (core::SidechainBus, FORET's), its main out and its sends to Core's buses.
/// FX 1/4 encoders 6-7 (FX 4/4 SEND/DUCK is full: sends A-D, CRUSH RING COMB WOW): Depth
/// 0..100 %, Release (20 ms .. 2 s, as GRAINE's). No Rack param: "duck", "duckRel" in the
/// patch (absent: 0, as before: no duck, nothing read).
enum DuckCtl { DK_DEPTH, DK_REL, DK_COUNT };
constexpr int kDuckCtl = 20100;
constexpr const char* kDuckCtlNames[DK_COUNT] = {"Duck", "DuckRel"};
inline bool isDuckCtl(int id) { return id >= kDuckCtl && id < kDuckCtl + DK_COUNT; }
/// (lot2012 recolte2) PAS 3/3 CHAIN encoder 4: STYLE of the steps' GEN (OWN or a
/// genre of the rack; no Rack param, saved "stepStyle"); encoder 3 is the
/// track's GRID (a Rack param).
constexpr int kStyleCtl = 20200;
/// (lot 29) SEQ 3/3 encoder 5: Vel>Vol, the force of a pad on the slice it plays (no Rack param,
/// saved "velVol"; absent: 0, as before).
constexpr int kVelCtl = 20201;
inline float duckReleaseSeconds(float v) { return 0.02f * std::pow(100.f, v < 0.f ? 0.f : (v > 1.f ? 1.f : v)); }
/// The gain of the duck at this sample (`env` follows the kick: up at once, down at `relCoef`).
struct Ducker {
	float depth = 0.f, rel = 0.5f;  // Release 0.5 = 200 ms
	float env = 0.f;
	core::DuckGain law;  // (lot22)
	float gain(float sc, float relCoef, float sampleRate) {
		if (!(depth > 0.001f)) {
			env = 0.f;
			return 1.f;
		}
		env = sc > env ? sc : env * relCoef;
		return law.of(depth, env, sampleRate);
	}
};
constexpr core::TabSet kTabs = {{2, 1, 1, 4, 3, 3, 1, 0}, ""};  // (moteurs) SOURCE 2/2 GENES  // (r1) MOD 2/3 CV IN, 3/3 CV OUT (the jacks, as the other machines)  // (2026-11-04) PAS 2/3 = CLIP, 3/3 = CHAIN; (2026-11-13) FX 2-3/4 inserts, MOD 1/1 LFO; (ultime v2) FX 4/4 SEND/DUCK
/// (ultime v2) FX 4/4 SEND/DUCK, the last sub-page of FX (the charter): the
/// track's SEND A / SEND B (the same params as FX 1/4); RECOLTE has no duck
/// of its own (encoders 3-4 SEND C / D; (lot 0812H) 5-8 CRUSH RING COMB WOW). Add Effect there =
/// the insert of Core's channel.
constexpr int kFxSendDuck = 3;
/// (r1) GRAINS of each track: SOURCE 1/1 encoders 5-8 (ON, SIZE, DENS,
/// SPRAY; no Rack param), refs kGrRef + track * kGrStride + GR_*, MOD targets
/// ("3_GRAINS", "3_GRSIZE"...); in the engine (Engine::grain), saved in the
/// state ("g" lines, absent: off).
constexpr int kGrRef = 200000, kGrStride = 16;
// (lot 0812H, modules) then CRUSH RING COMB WOW (GR_CRUSH..GR_WOW, Grain's
// deformations), on FX 4/4 encoders 5-8, MOD targets "3_CRUSH"...
inline bool isGrRef(int id) { return id >= kGrRef && id < kGrRef + kTracks * kGrStride && (id - kGrRef) % kGrStride < GR_EVERY; }
constexpr const char* kGrNames[GR_EVERY] = {"Grains", "Gr Size", "Gr Dens", "Gr Spray", "Crush", "Ring", "Comb", "Wow",
                                            "Genes", "V.Speed", "GeneSize", "Slide", "Morph", "Organize", "Shift", "Wear"};  // (moteurs)  // (corr2 surface, S7) "Grains": its own grains, not the bus GRAINS (capitals = a bus of Core)
constexpr const char* kGrKeys[GR_EVERY] = {"GRAINS", "GRSIZE", "GRDENS", "GRSPRAY", "CRUSH", "RING", "COMB", "WOW",
                                           "GENES", "GNSPEED", "GNSIZE", "GNSLIDE", "GNMORPH", "GNORG", "GNSHIFT", "WEAR"};
/// (moteurs) SOURCE 2/2 GENES, encoder 7: a splice marked where it records or
/// plays (right, once a turn), the nearest one taken away (left).
constexpr int kMarkCtl = 20300;
/// What encoder `enc` of flat page `page` turns for track `s`: a Rack id, a
/// pseudo-control (kClipCtl..., kChainCtl...), or -1.
inline int slotAt(int page, int enc, int s) {
	int t = kTabs.tabOf(page);
	if (enc < 0 || enc >= push::kEncoders || t < 0)
		return -1;
	switch (t) {
		case core::TAB_SOURCE: {  // (2026-11-05) KEEP: what an overdub keeps
			if (kTabs.subOf(page) == 1)  // (moteurs) 2/2 GENES
				return enc == 6 ? kMarkCtl : kGrRef + s * kGrStride + (enc == 7 ? GN_SHIFT : GN_ON + enc);  // 8 SHIFT
			const int c[8] = {pT(s, T_SOURCE), pG(G_INGAIN), pG(G_MONITOR), pKeep(s), -1, -1, -1, -1};
			if (enc >= 4)  // (r1) GRAINS
				return kGrRef + s * kGrStride + (enc - 4);
			return c[enc];
		}
		case core::TAB_FILTRE: {
			const int c[8] = {pT(s, T_FILTER), pT(s, T_RESO), pG(G_SWEEP), pThru(s), pMuteTake, pFModel(s), pFEnv(s), kGrRef + s * kGrStride + GN_WEAR};  // (moteurs) 8 WEAR
			// (lot1512 resample) 4 THRU, 5 MUTED TAKE; (lot2012 filtres3) 6 MODEL; (corrfiltres) 7 its ENV
			return c[enc];
		}
		case core::TAB_AMPLI: {  // (v2) 5 FADE, (v6, R7) 6 QUANT
			// (2026-12-11, long WAV) 7 File BPM, 8 x2 /2 (RAW)
			const int c[8] = {pT(s, T_LEVEL), pT(s, T_PAN), pT(s, T_MUTE), pG(G_MASTER), pFade(s), pQuant(s), kFileCtl + FC_BPM, kFileCtl + FC_X2};
			return c[enc];
		}
		case core::TAB_FX: {
			// (2026-11-05) 4-5: the track's SEND A / SEND B to Core's shared reverb / echo.
			if (kTabs.subOf(page) == kFxSendDuck) {  // (ultime v2) FX 4/4 SEND/DUCK
				const int c[8] = {pSendA(s), pSendB(s), pSendC(s), pSendD(s), -1, -1, -1, -1};  // (v1 coherence) 3-4: Core's buses C, D
				if (enc >= 4)  // (lot 0812H, modules) 5-8: CRUSH RING COMB WOW
					return kGrRef + s * kGrStride + GR_CRUSH + (enc - 4);
				return c[enc];
			}
			if (kTabs.subOf(page) >= 1)  // (2026-11-13, ultime) FX 2/4, 3/4: the track's insert
				return kInsertCtl + enc;
			const int c[8] = {pG(G_SPACE), pG(G_STUT), pG(G_XFADE), pSendA(s), pSendB(s), kDuckCtl + DK_DEPTH, kDuckCtl + DK_REL, -1};  // (lot1512 liste) 6-7 DUCK
			return c[enc];
		}
		case core::TAB_MOD:  // (2026-11-13, ultime) the LFO of the routes; (r1) 2/3 CV IN, 3/3 CV OUT: the jacks
			return kTabs.subOf(page) == 0 && enc < LF_COUNT ? kLfoCtl + enc : -1;
		case core::TAB_PAS: {
			if (kTabs.subOf(page) == 1)  // (2026-11-04) PAS 2/3 CLIP
				return enc < CC_COUNT ? kClipCtl + enc : -1;
			if (kTabs.subOf(page) == 2)  // (2026-11-04) PAS 3/3 CHAIN
				return enc < CH_COUNT ? kChainCtl + enc : enc == 2 ? pGrid(s) : enc == 3 ? kStyleCtl : enc == 4 ? kVelCtl : -1;  // (lot2012 recolte2) 3 GRID, 4 STYLE
			// (2026-11-05) START; (son) PITCH: the loop keeps its pitch when the tempo moves it
			// (2026-11-13, ultime) 6 SLICES (eighths | onsets), 7 TRANSPOSE, 8 PLAY (loop | one-shot)
			const int c[8] = {pG(G_QUANT), pT(s, T_HALF), pT(s, T_REV), pStart(s), pPitch(s), pSlices(s), pTranspose(s), pOneShot(s)};
			return c[enc];
		}
		case core::TAB_MACHINE: {  // (2026-11-05) RACK NRG
			const int c[8] = {pG(G_MASTER), pG(G_INGAIN), pG(G_QUANT), pG(G_XFADE), pG(G_SPACE), pG(G_RACKNRG), pMorph, pUndo};  // (lot1512 resample, nuit) 7 MORPH, 8 AUDIO UNDO
			return c[enc];
		}
		default: return -1;
	}
}
/// (2026-11-05) The eight encoders of Note for track `t` (the LIVE page's
/// own): Level, Pan, Filter, Reso, Half, Rev, KEEP, START.
inline int noteParam(int t, int i) {
	static const int c[6] = {T_LEVEL, T_PAN, T_FILTER, T_RESO, T_HALF, T_REV};
	if (i < 0 || i >= push::kEncoders)
		return -1;
	return i == 6 ? pKeep(t) : i == 7 ? pStart(t) : pT(t, c[i]);
}
/// The keys of the controls (the patch's "live", the editor).
inline void controlKey(int id, char* out, size_t size) {
	static const char* const kT[T_COUNT] = {"LEVEL", "PAN", "FILTER", "RESO", "HALF", "REV", "SOURCE", "MUTE"};
	static const char* const kG[G_COUNT] = {"MASTER", "SPACE", "QUANT", "STUTTER", "MONITOR", "INGAIN", "SWEEP", "XFADE", "RACKNRG"};
	int t = trackOf(id);
	if (id < 0 || id >= kParamCount)
		std::snprintf(out, size, "%s", "");
	else if (id == pMuteTake)  // (lot1512 resample, nuit) one for the module
		std::snprintf(out, size, "%s", "MUTETAKE");
	else if (id == pMorph)
		std::snprintf(out, size, "%s", "MORPH");
	else if (id == pUndo)
		std::snprintf(out, size, "%s", "UNDODEPTH");
	else if (id >= pShape0)  // (29/12)
		std::snprintf(out, size, "%d_%s", t + 1, core::shape::kDefs[shapeCtl(id)].key);
	else if (id >= pFEnv0)  // (corrfiltres)
		std::snprintf(out, size, "%d_FENV", t + 1);
	else if (id >= pGrid0)  // (lot2012 recolte2)
		std::snprintf(out, size, "%d_GRID", t + 1);
	else if (id >= pFModel0)  // (lot2012 filtres3)
		std::snprintf(out, size, "%d_FMODEL", t + 1);
	else if (id < kGlobalBase)
		std::snprintf(out, size, "%d_%s", t + 1, kT[id % T_COUNT]);
	else if (id < kTrackExtraBase)
		std::snprintf(out, size, "%s", kG[id - kGlobalBase]);
	else
		std::snprintf(out, size, "%d_%s", t + 1,
		              id < pStart(0)       ? "KEEP"
		              : id < pSendA(0)     ? "START"
		              : id < pSendB(0)     ? "SENDA"
		              : id < pPitch(0)     ? "SENDB"
		              : id < pSlices(0)    ? "PITCH"
		              : id < pTranspose(0) ? "SLICES"  // (2026-11-13, ultime)
		              : id < pOneShot(0)   ? "TRANSPOSE"
		              : id < pSendC(0)     ? "PLAY"
		              : id < pSendD(0)     ? "SENDC"  // (v1 coherence)
		              : id < pFade(0)      ? "SENDD"
		              : id < pQuant(0)     ? "FADE"  // (v2)
		              : id < pThru(0)      ? "QUANT"  // (v6)
		                                   : "THRU");  // (lot1512 resample)
}
/// A control of a tab as the LIVE page and the editor know it (the jacks'
/// description, core/ModIn.hpp): the eight tracks are the elements.
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	int id = slotAt(page, enc, el);
	if (id < 0 || id >= kParamCount)
		return false;
	const ParamDef& d = param(id);
	char key[24], pre[4] = "";
	controlKey(id, key, sizeof(key));
	if (trackOf(id) >= 0)
		std::snprintf(pre, sizeof(pre), "%d", trackOf(id) + 1);
	m.set(key, pre, d.shortName, id, d.min, d.max, d.stepped);
	return true;
}
/// The table is the list of its settings, for the MOD jacks ((r1): MOD 1-4,
/// CV OUT 1-2, as the other machines), the routes, the LIVE page (LEARN, the
/// menu, the patch's keys) and the editor.
/// (ultime v2) The main settings of each track's insert (core/InsertMod.hpp,
/// encoders 4-8 of TRK INSERT) as targets of the routes of MOD and of LIVE:
/// "3INS_FILTER_1", ref kInsModRef + track * kInsModStride + place (past
/// every pseudo-control). Saved by key.
constexpr int kInsModRef = 100000, kInsModStride = 1000;
static_assert(core::kInsertModCount < kInsModStride, "one insert's places fit its stride");
inline bool isInsMod(int id) { return id >= kInsModRef && id < kInsModRef + kTracks * kInsModStride; }
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, kTracks, describeControl);
		core::modGrown(t, [](int id) { return id >= pFModel0 && id < pFModel0 + kTracks; }, core::kOwnFiltersOld);  // (corrfiltres)
		for (int tr = 0; tr < kTracks; tr++) {  // (ultime v2) after everything of before
			char pre[4];
			std::snprintf(pre, sizeof(pre), "%d", tr + 1);
			core::insertModAdd(t, pre, pre, kInsModRef + tr * kInsModStride, core::TAB_FX, kTabs.page(core::TAB_FX, 1));
		}
		for (int tr = 0; tr < kTracks; tr++)  // (r1) GRAINS, after them
			for (int g = 0; g < GR_COUNT; g++) {
				char pre[4], key[24];
				std::snprintf(pre, sizeof(pre), "%d", tr + 1);
				std::snprintf(key, sizeof(key), "%d_%s", tr + 1, kGrKeys[g]);
				core::ModTarget m;
				m.set(key, pre, kGrNames[g], kGrRef + tr * kGrStride + g, 0.f, 1.f, g == GR_ON);
				t.add(m, core::TAB_SOURCE, kTabs.page(core::TAB_SOURCE, 0));
			}
		for (int tr = 0; tr < kTracks; tr++)  // (lot 0812H, modules) CRUSH RING COMB WOW, after them
			for (int g = GR_CRUSH; g < GR_ALL; g++) {
				char pre[4], key[24];
				std::snprintf(pre, sizeof(pre), "%d", tr + 1);
				std::snprintf(key, sizeof(key), "%d_%s", tr + 1, kGrKeys[g]);
				core::ModTarget m;
				m.set(key, pre, kGrNames[g], kGrRef + tr * kGrStride + g, 0.f, 1.f, false);
				t.add(m, core::TAB_FX, kTabs.page(core::TAB_FX, kFxSendDuck));
			}
		for (int tr = 0; tr < kTracks; tr++)  // (moteurs) GENES, after them
			for (int g = GN_ON; g < GN_SHIFT; g++) {
				char pre[4], key[24];
				std::snprintf(pre, sizeof(pre), "%d", tr + 1);
				std::snprintf(key, sizeof(key), "%d_%s", tr + 1, kGrKeys[g]);
				core::ModTarget m;
				m.set(key, pre, kGrNames[g], kGrRef + tr * kGrStride + g, 0.f, 1.f, g == GN_ON);
				t.add(m, core::TAB_SOURCE, kTabs.page(core::TAB_SOURCE, 1));
			}
		for (int tr = 0; tr < kTracks; tr++)  // (moteurs) SHIFT and WEAR, after them
			for (int g = GN_SHIFT; g < GR_EVERY; g++) {
				char pre[4], key[24];
				std::snprintf(pre, sizeof(pre), "%d", tr + 1);
				std::snprintf(key, sizeof(key), "%d_%s", tr + 1, kGrKeys[g]);
				core::ModTarget m;
				m.set(key, pre, kGrNames[g], kGrRef + tr * kGrStride + g, 0.f, 1.f, false);
				t.add(m, g == GN_WEAR ? core::TAB_FILTRE : core::TAB_SOURCE, g == GN_WEAR ? kTabs.page(core::TAB_FILTRE, 0) : kTabs.page(core::TAB_SOURCE, 1));
			}
		for (int id = pShape0; id < kParamCount; id++) {  // (29/12) the shape of each track, after them
			char pre[4], key[24];
			std::snprintf(pre, sizeof(pre), "%d", trackOf(id) + 1);
			controlKey(id, key, sizeof(key));
			core::ModTarget m;
			m.set(key, pre, param(id).shortName, id, param(id).min, param(id).max, param(id).stepped);
			t.add(m, core::TAB_FILTRE, kTabs.page(core::TAB_FILTRE, 0));
		}
		t.setNaturals(nullptr, 0, false);
		return &t;
	}();
	return *table;
}
/// The editor's refs past the params: the chain of the scene playing (PAS 3/3).
constexpr int kEditChain = kParamCount;  // + CH_NEXT, CH_BARS
/// (r1) Then the GRAINS of each track (track * GR_COUNT + GR_*).
constexpr int kEditGrain = kEditChain + CH_COUNT;
/// (v10 console) Then SL AMT (one for the machine) and the LFO of MOD (Rate, Shape, Sync).
constexpr int kEditSliceAmt = kEditGrain + kTracks * GR_COUNT;
constexpr int kEditLfo = kEditSliceAmt + 1;
constexpr int kEditEnd = kEditLfo + core::ModLfo::kKnobs;
/// (lot 0812H, modules) Then CRUSH RING COMB WOW of each track (track * 4 + GR_* - GR_CRUSH).
constexpr int kEditDeform = kEditEnd;
constexpr int kEditDeformEnd = kEditDeform + kTracks * (GR_ALL - GR_CRUSH);
/// (2026-12-11, long WAV) Then the File BPM of each track (-1: no file; 0: RAW).
constexpr int kEditFileBpm = kEditDeformEnd;
constexpr int kEditFileEnd = kEditFileBpm + kTracks;
/// (moteurs) Then the GENES of each track.
constexpr int kEditGene = kEditFileEnd;
constexpr int kEditGeneEnd = kEditGene + kTracks * (GR_EVERY - GN_ON);
/// (app) Then what the Push alone had: DUCK, its release, the style of the steps' GEN (0 = its own), Vel>Vol, VARY of each
/// track, the slices sent to FORET at their pitch.
constexpr int kEditDuck = kEditGeneEnd, kEditStyle = kEditDuck + DK_COUNT, kEditVelVol = kEditStyle + 1, kEditVary = kEditVelVol + 1, kEditStretch = kEditVary + kTracks, kEditMore = kEditStretch + 1;
static_assert(kEditMore <= core::kEditValuesMax, "the editor's values fit");
/// The cells of the panel's editor: every tab for each track (the elements
/// 1-8), the Push's names; PAS 2/3 CLIP is the tab's buttons (its encoders
/// are presses of the old row of Clip), PAS 3/3 CHAIN its two cells.
inline void editorBuild(core::EditorTable& t) {
	t.build(kTabs, kTracks, [](int page, int enc, int el, core::EditCell& c) {
#ifdef PUSHRACK_APP  // Sylve: what only the Push had, at its places there (VARY is Shift + SL AMT)
		{
			const auto one = [&c](const char* key, const char* name, int ref, float hi, bool stepped, float def) {
				c.t.set(key, "", name, ref, 0.f, hi, stepped);
				c.def = def;
				return true;
			};
			const int tab = kTabs.tabOf(page), sub = kTabs.subOf(page);
			if (tab == core::TAB_FX && sub == 0 && (enc == 5 || enc == 6))
				return one(enc == 5 ? "DUCK" : "DUCKREL", kDuckCtlNames[enc == 5 ? DK_DEPTH : DK_REL], kEditDuck + (enc == 5 ? DK_DEPTH : DK_REL), 1.f, false, enc == 5 ? 0.f : 0.5f);
			if (tab == core::TAB_PAS && sub == 2 && enc == 3)
				return one("STYLE", "Style", kEditStyle, static_cast<float>(core::rackgen::kGenres), true, 0.f);
			if (tab == core::TAB_PAS && sub == 2 && enc == 4)
				return one("VELVOL", "Vel>Vol", kEditVelVol, 1.f, false, 0.f);
			if (tab == core::TAB_PAS && sub == 1 && enc == (CC_SAMT + 2) % push::kEncoders)
				return one("STRETCH", "Stretch", kEditStretch, 1.f, true, 0.f);
			if (tab == core::TAB_PAS && sub == 1 && enc == (CC_SAMT + 1) % push::kEncoders) {
				char key[24], pre[4];
				std::snprintf(key, sizeof(key), "%d_VARY", el + 1);
				std::snprintf(pre, sizeof(pre), "%d", el + 1);
				c.t.set(key, pre, "Vary", kEditVary + el, 0.f, 1.f, false);
				c.def = 0.f;
				return true;
			}
		}
#endif
		if (kTabs.tabOf(page) == core::TAB_PAS && kTabs.subOf(page) == 2) {
#ifdef PUSHRACK_APP
			if (enc == CH_COUNT) {  // GRID, its encoder on the Push: the panel had no place for it
				char key[24], pre[4];
				std::snprintf(key, sizeof(key), "%d_GRID", el + 1);
				std::snprintf(pre, sizeof(pre), "%d", el + 1);
				c.t.set(key, pre, "Grid", pGrid(el), 0.f, 1.f, true);
				c.def = param(pGrid(el)).def;
				return true;
			}
#endif
			if (enc >= CH_COUNT)
				return false;
			if (enc == CH_NEXT)
				c.t.set("CHAIN_NEXT", "", kChainCtlNames[enc], kEditChain + enc, -1.f, static_cast<float>(kScenes - 1), true);
			else
				c.t.set("CHAIN_BARS", "", kChainCtlNames[enc], kEditChain + enc, 1.f, static_cast<float>(core::kChainBarsMax), true);
			c.def = enc == CH_NEXT ? -1.f : 1.f;
			c.turned = enc == CH_BARS;
			return true;
		}
		if (kTabs.tabOf(page) == core::TAB_SOURCE && kTabs.subOf(page) == 1) {  // (moteurs) GENES
			if (enc == 6)  // the marks: the Push's encoder, the panel's button
				return false;
			const int g = enc == 7 ? static_cast<int>(GN_SHIFT) : GN_ON + enc;
			char key[24], pre[4];
			std::snprintf(key, sizeof(key), "%d_%s", el + 1, kGrKeys[g]);
			std::snprintf(pre, sizeof(pre), "%d", el + 1);
			c.t.set(key, pre, kGrNames[g], kEditGene + el * (GR_EVERY - GN_ON) + (g - GN_ON), 0.f, 1.f, g == GN_ON);
			c.def = grainDefault(g);
			return true;
		}
		if (kTabs.tabOf(page) == core::TAB_FILTRE && enc == 7) {  // (moteurs) WEAR
			char key[24], pre[4];
			std::snprintf(key, sizeof(key), "%d_%s", el + 1, kGrKeys[GN_WEAR]);
			std::snprintf(pre, sizeof(pre), "%d", el + 1);
			c.t.set(key, pre, kGrNames[GN_WEAR], kEditGene + el * (GR_EVERY - GN_ON) + (GN_WEAR - GN_ON), 0.f, 1.f, false);
			c.def = 0.f;
			return true;
		}
		if (kTabs.tabOf(page) == core::TAB_SOURCE && enc >= 4 && enc < 4 + GR_COUNT) {  // (r1) GRAINS
			int g = enc - 4;
			char key[24], pre[4];
			std::snprintf(key, sizeof(key), "%d_%s", el + 1, kGrKeys[g]);
			std::snprintf(pre, sizeof(pre), "%d", el + 1);
			c.t.set(key, pre, kGrNames[g], kEditGrain + el * GR_COUNT + g, 0.f, 1.f, g == GR_ON);
			c.def = kGrainDefaults[g];
			return true;
		}
		if (kTabs.tabOf(page) == core::TAB_FX && kTabs.subOf(page) == kFxSendDuck && enc >= 4) {  // (lot 0812H) CRUSH RING COMB WOW
			int g = GR_CRUSH + enc - 4;
			char key[24], pre[4];
			std::snprintf(key, sizeof(key), "%d_%s", el + 1, kGrKeys[g]);
			std::snprintf(pre, sizeof(pre), "%d", el + 1);
			c.t.set(key, pre, kGrNames[g], kEditDeform + el * (GR_ALL - GR_CRUSH) + (g - GR_CRUSH), 0.f, 1.f, false);
			c.def = 0.f;
			return true;
		}
		if (kTabs.tabOf(page) == core::TAB_AMPLI && enc == 6) {  // (2026-12-11, long WAV) File BPM (0 = RAW)
			char key[24], pre[4];
			std::snprintf(key, sizeof(key), "%d_FILEBPM", el + 1);
			std::snprintf(pre, sizeof(pre), "%d", el + 1);
			c.t.set(key, pre, kFileCtlNames[FC_BPM], kEditFileBpm + el, 0.f, recolte::kFileBpmMax, false);
			c.def = 0.f;
			return true;
		}
		if (kTabs.tabOf(page) == core::TAB_PAS && kTabs.subOf(page) == 1) {  // (v10) SL AMT, where the Push has it
			if (enc != CC_SAMT)
				return false;
			c.t.set("SLICE_AMOUNT", "", kClipCtlNames[CC_SAMT], kEditSliceAmt, 0.f, 1.f, false);
			c.def = 0.5f;
			return true;
		}
		if (kTabs.tabOf(page) == core::TAB_MOD && kTabs.subOf(page) == 0) {  // (v10) the LFO of MOD
			if (enc >= core::ModLfo::kKnobs)
				return false;
			static const char* const kKeys[core::ModLfo::kKnobs] = {"LFO_RATE", "LFO_SHAPE", "LFO_SYNC"};
			static const float kMost[core::ModLfo::kKnobs] = {core::ModLfo::kRates - 1.f, core::ModLfo::kShapes - 1.f, 1.f};
			c.t.set(kKeys[enc], "", core::ModLfo::kKnobLabels[enc], kEditLfo + enc, 0.f, kMost[enc], true);
			c.def = enc == core::ModLfo::K_RATE ? static_cast<float>(core::ModLfo::kRateBar) : 0.f;
			return true;
		}
		if (!describeControl(page, enc, el, c.t))
			return false;
		c.def = param(c.t.ref).def;
		return true;
	});
	for (int i = 0; i < kTracks; i++) {
		char n[4];
		std::snprintf(n, sizeof(n), "%d", i + 1);
		t.setElement(i, n);
	}
	t.setPage(kTabs.page(core::TAB_PAS, 1), core::EP_CELLS, "SEQ:CLIP (+ buttons)");  // (v10) SL AMT
	t.setPage(kTabs.page(core::TAB_PAS, 2), core::EP_CELLS, "SEQ:CHAIN");
	// (2026-11-13, ultime) the track's insert (FORET's pages), the LFO of MOD (the Push).
	t.setPage(kTabs.page(core::TAB_FX, 1), core::EP_INSERT, "FX:TRK INSERT");
	t.setPage(kTabs.page(core::TAB_FX, 2), core::EP_INSERT2, "FX:TRK INSERT 2");
	t.setPage(kTabs.page(core::TAB_FX, kFxSendDuck), core::EP_CELLS, "FX:REVERB/ECHO");  // (dekel vue) once SEND/DUCK
	t.setPage(kTabs.page(core::TAB_MOD, 0), core::EP_CELLS, "MOD:LFO");  // (v10) was on the Push only
	t.setPage(kTabs.page(core::TAB_MOD, 1), core::EP_EMPTY, "MOD:CV IN (jacks)");  // (r1)
	t.setPage(kTabs.page(core::TAB_MOD, 2), core::EP_EMPTY, "MOD:CV OUT (jacks)");
	for (int id = pShape0; id < kParamCount && t.count < core::kEditCellsMax; id++) {  // (29/12) the shape of each track on the panel
		char key[24], pre[4];
		const ParamDef& d = param(id);
		core::EditCell c;
		controlKey(id, key, sizeof(key));
		std::snprintf(pre, sizeof(pre), "%d", trackOf(id) + 1);
		c.t.set(key, pre, d.shortName, id, d.min, d.max, d.stepped);
		c.t.page = c.page = static_cast<int16_t>(kTabs.page(core::TAB_FILTRE, 0));
		c.t.tab = static_cast<int8_t>(core::TAB_FILTRE);
		c.enc = static_cast<int8_t>((id - pShape0) / kTracks % core::kEditCols);
		c.element = static_cast<int8_t>(trackOf(id));
		c.def = d.def;
		c.help = d.name;
		if (c.t.stepped)
			c.kind = c.positions() <= 3 ? core::EK_SWITCH : core::EK_LIST;
		t.c[t.count++] = c;
	}
	t.linkMods(modTable());
}
/// The buttons of the panel's editor: what the Push does by a button.
/// `arg` = the track the panel shows. Their state is published.
enum PanelAction {
	PA_NEW,       // New: a capture into the track from the next bar (again: cancelled)
	PA_RETRO,     // Shift + New: the last bars of the memory
	PA_DUB,       // Record: overdub (a capture on an empty track); again = the pass ends
	PA_PLAY,      // Clip: play / stop on the bar
	PA_MUTE,      // Shift + its button
	PA_SOLO,      // Solo held + its button
	PA_HALF,      // Octave -
	PA_REV,       // Octave +
	PA_STUTTER,   // Repeat (latched on the panel; again = off)
	PA_MONITOR,   // Accent
	PA_LEN_DOWN,  // LEN - of the track (Fixed Length + Left)
	PA_LEN_UP,    // LEN + (Fixed Length + Right)
	PA_CLEAR,     // Delete + its button (the panel: at once, Undo brings it back)
	PA_USER_SAVE, // User
	PA_SCRATCH,   // (reana3) Shift + Repeat: the scratch of the track (latched on the panel; again = off)
	PA_SCRATCH_MOVE,  // (reana3) the next move of the scratch (the scenes while Repeat is held)
	PA_SLGEN,     // (v10 console) SL GEN to the right: a new order of the track's slices
	PA_SLBACK,    // (v10 console) SL GEN to the left: the loop intact
	PA_FILE_X2,   // (2026-12-11, long WAV) the file's tempo x2 (AMPLI encoder 8 to the right)
	PA_FILE_HALF, // its tempo /2 (encoder 8 to the left)
	PA_FILE_RAW,  // RAW on / off: its own speed (Shift + encoder 8)
	PA_MARK,      // (moteurs) a splice here (GENES)
	PA_UNMARK,    // (moteurs) the nearest splice goes
	PA_COUNT
};

/// A scene: which tracks play, which are muted.
/// (lot 0812G recolte2) And the steps of the tracks it holds (laneMask): a
/// scene stored now holds all eight lanes; a scene of before holds none, its
/// recall leaves the steps as they are (the sound of before).
struct Scene {
	bool used = false;
	uint8_t play = 0, mute = 0;
	uint8_t laneMask = 0;
	LaneStep lane[kTracks][kLaneSteps];
	// (lot1512 resample, nuit) The settings when it was stored, for MORPH (the
	// rack crossfader toward this scene). A recall never applies them; a scene
	// of before has none (MORPH toward it: the settings stay).
	bool knobs = false;
	float knob[kParamCount] = {};
	float grain[kTracks][GR_EVERY] = {};  // (lot1512 resample, nuit) GRAINS and the deformations, for MORPH; (moteurs) GENES
	Scene() {
		for (auto& t : grain)
			for (int g = GN_ON; g < GR_EVERY; g++)
				t[g] = grainDefault(g);
	}
};

/// What the panel's mouse asks (UI thread -> audio thread).
struct MouseCmd {
	// (2026-11-04) CHAIN: scene `track` chains to scene `arg` (the same again:
	// off; -1: no chain).
	// (2026-11-05) wave 3: SLICE_COPY = slice `arg` of track `track` for FORET (core/SliceShelf.hpp).
	// (2026-11-13, ultime) SLICE_ALL = the eight slices of track `track` for FORET.
	// (sons2, breaks) BREAK_COPY = the whole loop of track `track` and its hits, a break for FORET.
	// (lot 0812G recolte2) STEP = step `arg` of track `track` tapped (empty: the
	// slice it is in; full: off), as a tap in the view STEPS with no pen.
	enum Kind : uint8_t { SELECT, TOGGLE, SLICE, CAPTURE, RETRO, CLEAR, SCENE, UNDO, DUB, CHAIN, SLICE_COPY, SLICE_ALL, BREAK_COPY, STEP } kind = SELECT;
	int8_t track = 0, arg = 0;
};

struct Surface {
	recolte::Engine engine;
	int mode = MODE_NOTE;
	int consoleCtl = T_LEVEL;
	bool shift = false, deleteHeld = false, duplicateHeld = false, repeatHeld = false, repeatLatched = false;
	bool fixedHeld = false;  // (2026-11-04) Fixed Length + a pad of Clip = the track's length
	// (reana3) SCRATCH (Scratch.hpp): Shift + Repeat held = the moves on the
	// selected track (scenes = the move), let go with Shift = it stays;
	// Shift + the strip = the platter. The move is a way of playing: not saved.
	bool scratchHeld = false, scratchLatched = false, repeatScratch = false, stripScratch = false;
	int scratchMove = SC_BABY;
	// (r2, J6) FILL as the charter: Shift + Accent held (fillHand) or the rack
	// FILL (Session, Accent held: fillRack) = STUTTER while held, at the rate
	// of MACHINE's STUTTER. Accent alone keeps MONITOR IN (the gesture learnt).
	bool fillHand = false, fillRack = false, fillStut = false;
	void fillUpdate() {
		bool want = fillHand || fillRack;
		engine.fillIs(want);  // (lot 0812F recolte) the steps' FILL condition
		if (want && !fillStut && !engine.stutter) {
			fillStut = true;  // a STUTTER already on (Repeat) is not the FILL's to stop
			engine.stutSkip = engine.fillLanes();  // the tracks with FILL steps play them
			engine.setStutter(true);
			guide.say("FILL: STUTTER %s", core::kRepeatRateNames[clampi(engine.ki(pG(G_STUT)), 0, 7)]);
		}
		else if (!want && fillStut) {
			fillStut = false;
			if (!repeatHeld && !repeatLatched)
				engine.setStutter(false);
		}
	}
	void rackFill(bool on) {
		fillRack = on;
		fillUpdate();
	}
	// (r2) KEYS: one slice played chromatically from the 64 pads (rows a
	// fourth apart, the slice as recorded at the second row from the bottom,
	// first pad; TRANSPOSE on top), as a sampler. Note held + a slice pad =
	// that slice; a tap on Note = back to the slices. The track's loop rests
	// meanwhile (in phase). Not saved: a way of playing.
	bool noteHeld = false, noteUsed = false;
#ifdef PUSHRACK_APP
	/// (app) A slice clicked on the page while the clock is stopped sounds by the way of KEYS: no keyboard for all that.
	bool appHear = false;
	void appHeard() {
		if (appHear)
			engine.keysEnd();
		appHear = false;
	}
	bool keysOn() const { return engine.keysTrack >= 0 && mode == MODE_NOTE && !appHear; }
#else
	bool keysOn() const { return engine.keysTrack >= 0 && mode == MODE_NOTE; }
#endif
	/// (lot2012 recolte2) SLICES 16 / 32 / 64 on the selected track: Note's 64
	/// pads are its slices (from the top left, eight a row: 16 = rows 8-7,
	/// 32 = rows 8-5, 64 = every pad); the row above the pads still selects a
	/// track. 8 slices: a column a track, as before.
	bool fineNote() const {
		const int t = sel();
		return mode == MODE_NOTE && !keysOn() && engine.nSl(t) > kSlices && !engine.track[t].take.empty() && !capturing(t);
	}
	/// The track and the slice of a pad of Note (-1: no slice there).
	void padSlice(int row, int col, int& t, int& k) const {
		if (fineNote()) {
			t = sel();
			k = (7 - row) * 8 + col;
			if (k >= engine.nSl(t))
				k = -1;
			return;
		}
		t = col;
		k = 7 - row;
	}
	static int keysSemis(int row, int col) { return col + 5 * (7 - row) - 5; }
	void keysBegin(int t, int k) {
#ifdef PUSHRACK_APP
		appHeard();
#endif
		const bool loop = !engine.shotPath(t);
		engine.keysEnd();
		if (loop)
			engine.beginJump(t);  // the loop fades out (it stopped dead)
		engine.keysTrack = t;
		engine.keysSlice = clampi(k, 0, engine.nSl(t) - 1);
		engine.selected = t;
		mode = MODE_NOTE;
		guide.say("KEYS T%d sl%d  row7 pad1 = as is", t + 1, engine.keysSlice + 1);  // (reana2) where it plays as recorded (keysSemis 0)
	}
	void keysLeave() {
		if (engine.keysTrack >= 0)
			guide.say("T%d: the slices", engine.keysTrack + 1);
		engine.keysEnd();
	}
	// (r2) The RACK crossfader (Session, Shift + strip; core/RackXfade.hpp).
	// A scene of RECOLTE is which tracks play and which are muted: the tracks
	// only in what plays fade out as the hand goes up, those only in the scene
	// fade in (started in phase, unmuted, at 0), the others stay. Let go at the
	// top: the scene (launched on the bar by Core: the sound is there); at the
	// bottom: what played (the tracks it started stop, the mutes come back).
	// Before r2 RECOLTE stayed as it was and jumped at 90 % (jeu.md).
	int xfScene = -1;
	uint8_t xfA = 0, xfStarted = 0, xfUnmuted = 0;
	/// Track `t` plays its take by hits: heard whether its loop is started or not.
	bool shots(int t) const { return engine.shotPath(t) && !engine.track[t].take.empty(); }
	uint8_t audibleMask() const {
		uint8_t m = 0;
		for (int t = 0; t < kTracks; t++) {
			if ((engine.goingOn(t) || shots(t)) && engine.knob[pT(t, T_MUTE)] <= 0.5f)  // (v2)
				m = static_cast<uint8_t>(m | (1u << t));
		}
		return m;
	}
	// (lot1512 resample, nuit) MORPH: the settings when the hand came, slid
	// toward scene B's while it moves (morphGoing: MORPH was on then).
	float morphFrom[kParamCount] = {};
	float morphFromGrain[kTracks][GR_EVERY] = {};
	bool morphGoing = false;
	static const bool* morphMask() {
		static const struct M {
			bool m[kParamCount];
			M() {
				for (int i = 0; i < kParamCount; i++)
					m[i] = morphable(i);
			}
		} mask;
		return mask.m;
	}
	void morphTo(int p, float x) {
		const bool* mm = morphMask();
		const bool to = p >= 0 && p < kScenes && scene[p].used && scene[p].knobs;
		for (int i = 0; i < kParamCount; i++)
			if (mm[i])
				engine.knob[i] = to ? morphFrom[i] + (scene[p].knob[i] - morphFrom[i]) * x : morphFrom[i];
		// GRAINS' SIZE DENS SPRAY and the deformations (not GRAINS on / off)
		for (int t = 0; t < kTracks; t++)
			for (int g = GR_SIZE; g < GR_EVERY; g++) {
				if (g == GN_ON)
					continue;
				const float a = morphFromGrain[t][g];
				engine.grain[t][g] = to ? a + (scene[p].grain[t][g] - a) * x : a;
			}
	}
	void rackXfade(int p, float x) {
		if (xfScene < 0) {
			xfA = audibleMask();
			xfStarted = xfUnmuted = 0;
			engine.xfHold = true;
			engine.xfGlide = 0.02f;
			morphGoing = engine.kb(pMorph);  // (lot1512 resample, nuit) off: nothing slides
			if (morphGoing) {
				std::memcpy(morphFrom, engine.knob, sizeof(morphFrom));
				for (int t = 0; t < kTracks; t++)
					for (int g = 0; g < GR_EVERY; g++)
						morphFromGrain[t][g] = engine.grain[t][g];
			}
		}
		if (morphGoing)
			morphTo(p, p >= 0 && p < kScenes && scene[p].used ? x : 0.f);
		bool valid = p >= 0 && p < kScenes && scene[p].used;
		xfScene = valid ? p : (xfScene < 0 ? kScenes : xfScene);  // kScenes: B asks nothing (back to what played)
		if (!valid)
			x = 0.f;
		uint8_t b = valid ? static_cast<uint8_t>(scene[p].play & ~scene[p].mute) : xfA;
		for (int t = 0; valid && t < kTracks; t++)
			if (shots(t) && !((scene[p].mute >> t) & 1))
				b = static_cast<uint8_t>(b | (1u << t));
		for (int t = 0; t < kTracks; t++) {
			bool inA = (xfA >> t) & 1, inB = (b >> t) & 1;
			if (inB && !inA && x > 0.f && !engine.track[t].take.empty()) {
				if (!engine.track[t].playing && !shots(t)) {
					engine.askPlay(t, true, true, false);  // (v2) the crossfader is the fade
					xfStarted = static_cast<uint8_t>(xfStarted | (1u << t));
				}
				if (engine.knob[pT(t, T_MUTE)] > 0.5f) {
					engine.knob[pT(t, T_MUTE)] = 0.f;
					xfUnmuted = static_cast<uint8_t>(xfUnmuted | (1u << t));
				}
			}
			engine.xfgT[t] = inA && inB ? 1.f : inA ? 1.f - x : inB ? x : 1.f;
		}
	}
	void rackXfadeEnd(int how) {
		if (xfScene < 0)
			return;
		int s = xfScene;
		xfScene = -1;
		engine.xfHold = false;
		engine.xfGlide = 0.3f;
		if (morphGoing) {  // (lot1512 resample, nuit) B taken: its settings; back: the ones of before; another scene: as they are
			morphGoing = false;
			if (how == core::XF_TAKE)
				morphTo(s, 1.f);
			else if (how == core::XF_BACK || s >= kScenes)
				morphTo(-1, 0.f);
		}
		if (how == core::XF_TAKE && s < kScenes && scene[s].used)
			launch(s);  // the tracks of the scene, now (Core launches it on the bar too)
		else if (how == core::XF_BACK || s >= kScenes) {
			for (int t = 0; t < kTracks; t++) {
				if ((xfStarted >> t) & 1)
					engine.askPlay(t, false, true, false);  // (v2)
				if ((xfUnmuted >> t) & 1)
					engine.knob[pT(t, T_MUTE)] = 1.f;
			}
		}
		for (int t = 0; t < kTracks; t++)
			engine.xfgT[t] = 1.f;  // what plays glides back to its LEVEL; what stopped is silent
	}
	int touched = -1;
	bool padHeld[push::kPadCount] = {};
	int lowerHeld = -1;  // a track button held (New / Record go to that track)
	// (lot1512 resample) Record held (no Shift, no Select) + a button of the
	// lower row = TAKE that slot's machine (takeSlot); recTrack: the track Record acted on.
	bool recHeld = false;
	int recTrack = 0;
	int barPage = 0;     // Clip: bars 1-8 or 9-16
	int fixedBars = 0;   // Core's Fixed Length (the module copies it in)
	Scene scene[kScenes];
	int current = -1, queued = -1;
	float sceneHeld[kScenes] = {};
	bool sceneFull[kScenes] = {};  // (2026-12-01) held on another filled scene: nothing stored, nothing at its release
	bool sceneDown[kScenes] = {}, sceneStored[kScenes] = {}, sceneTaken[kScenes] = {};
	// (2026-11-04) The chain of the scenes: the table (the patch, the Undo) and
	// its count of bars; the bar line the count starts from (-1: the next one).
	// A scene stored by a hold that turns into a chain gesture gets back what
	// it held before (sceneBefore, currentBefore).
	core::SceneChain<kScenes> sceneChain;
	int64_t chainOrigin = -1;
	Scene sceneBefore[kScenes];
	int currentBefore[kScenes] = {};
	bool stripTouched = false;
	float stripRest;
	core::Guide guide;
	int devPage = 0;
	core::TabNav nav;
	// Only the Push gains pages. The panel and MOD keep their flat indices.
	const core::TabSet tabs = {{2, 3, 2, 4, 3, 3, 1, 0}, ""};  // (2026-11-04) PAS 2/3 = CLIP, 3/3 = CHAIN
	core::EncFire encFire[push::kEncoders];  // (2026-11-04) PAS 2/2 CLIP: RETRO, DUB once a gesture
	// (2026-11-05) The live batch: Mute / Solo held (+ a track's button), the
	// loop asked to be cleared (Delete + its button: again within a second),
	// a scene held whose chain the encoders turned, the LIVE page, the editor
	// of the panel, Session's ENERGY.
	bool muteHeld = false, soloHeld = false;
	int clearAsked = -1;
	float clearLeft = 0.f;
	bool sceneTurned[kScenes] = {};
	core::Live liveSet;
	// (2026-11-05) MOD by gesture (core/ModIn.hpp): no jacks, only the routes;
	// RECOLTE has no LFO, they take a sine of one bar at the tempo. Put on the
	// knobs around the engine's sample (routesOn / routesOff), as BRUME does.
	core::ModIn mod;
	core::ModLfo routeLfo;
	float routeWas[core::kModRoutes] = {}, routePut[core::kModRoutes] = {};
	// (r1) The four MOD jacks (the module sets mod.setJacks() first): put on
	// the knobs (and the inserts' settings) before the routes, taken off after.
	float jackWas[core::kModIns] = {}, jackPut[core::kModIns] = {};
	int jackRef[core::kModIns] = {-1, -1, -1, -1};
	float* jackP[core::kModIns] = {};
	float* routeP[core::kModRoutes] = {};
	/// (r1) Where a ref of the table lives for the jacks and the routes: a Rack
	/// param (not SOURCE nor MUTE), a setting of the GRAINS of a track; nullptr else.
	float* modValueAt(int r) {
		if (isGrRef(r))
			return &engine.grain[(r - kGrRef) / kGrStride][(r - kGrRef) % kGrStride];
		if (r < 0 || r >= kParamCount || unmoddable(r))
			return nullptr;
		return &engine.knob[r];
	}
	/// (corrmod, M11) What the links before link `at` (the jacks, then the routes) made
	/// of `r` before its range: +100 % and -100 % cancel in any order. None = `v`.
	float modRaw[core::kModIns + core::kModRoutes] = {};
	float modSum(int r, int at, float v) const {
		for (int i = at - 1; i >= 0; i--)
			if ((i < core::kModIns ? mod.appliedRef[i] : mod.routeRef[i - core::kModIns]) == r)
				return modRaw[i];
		return v;
	}
	void routesOn() {
		const core::ModTable& t = modTable();
		if (!mod.any()) {  // (r1) the jacks too (nothing cabled: as before)
			for (int k = 0; k < core::kModRoutes; k++)
				mod.routeRef[k] = -1;
			for (int s = 0; s < core::kModIns; s++)
				mod.appliedRef[s] = jackRef[s] = -1;
			return;
		}
		int before[kTracks];
		for (int i = 0; i < kTracks; i++)
			before[i] = playSnap(i);
		insModFill();  // (ultime v2) the inserts' settings, before the routes move them
		for (int s = 0; s < core::kModIns; s++) {  // (r1) the jacks
			mod.appliedRef[s] = jackRef[s] = -1;
			if (!mod.active(s) || !t.valid(mod.a.target[s]))
				continue;
			const core::ModTarget& m = t.t[mod.a.target[s]];
			int r = m.ref;
			if (isInsMod(r)) {
				int tr, n, fx, kk;
				if (!insModParts(r, tr, n, fx, kk))
					continue;
				float v = modSum(r, s, insVal[tr][n]) + mod.offset(s, t);
				modRaw[s] = v;
				v = v < m.min ? m.min : (v > m.max ? m.max : v);
				if (m.stepped)
					v = std::round(v);
				insVal[tr][n] = mod.modded[s] = v;
				mod.appliedRef[s] = r;
				continue;
			}
			float* p = modValueAt(r);
			jackP[s] = nullptr;
			if (!p)
				continue;
			float v = modSum(r, s, *p) + mod.offset(s, t);
			modRaw[s] = v;
			v = v < m.min ? m.min : (v > m.max ? m.max : v);
			if (m.stepped)
				v = std::round(v);
			jackWas[s] = *p;
			jackPut[s] = *p = mod.modded[s] = v;
			jackP[s] = p;
			mod.appliedRef[s] = jackRef[s] = r;
		}
		for (int k = 0; k < core::kModRoutes; k++) {
			int r = mod.routeActive(k) && t.valid(mod.a.route[k].target) ? t.t[mod.a.route[k].target].ref : -1;
			mod.routeRef[k] = -1;
			if (isInsMod(r)) {  // (ultime v2) a main setting of a track's insert
				insRoute(k, r, t);
				continue;
			}
			routeP[k] = nullptr;
			float* p = modValueAt(r);  // (2026-11-13, ultime, D.1) no route on SOURCE, MUTE; (r1) the GRAINS too
			if (!p)
				continue;
			const core::ModTarget& m = t.t[mod.a.route[k].target];
			float v = modSum(r, core::kModIns + k, *p) + mod.routeOffset(k, t, mod.a.route[k].source == core::MSRC_PRESS ? mod.pressNow : mod.lfoNow);
			modRaw[core::kModIns + k] = v;
			v = v < m.min ? m.min : (v > m.max ? m.max : v);
			if (m.stepped)
				v = std::round(v);
			routeWas[k] = *p;
			routePut[k] = *p = mod.routeModded[k] = v;
			routeP[k] = p;
			mod.routeRef[k] = r;
		}
		// (2026-11-13, ultime, D.1) A route that moves START, HALF or REV: the
		// track back on the clock with its crossfade, as a turn by hand does
		// (changed()), only when what it plays changes.
		for (int i = 0; i < kTracks; i++) {
			bool routed = false;
			for (int k = 0; k < core::kModRoutes; k++) {
				int r = mod.routeRef[k];
				routed = routed || r == pStart(i) || r == pT(i, T_HALF) || r == pT(i, T_REV);
			}
			for (int s = 0; s < core::kModIns; s++) {  // (r1) a jack as a route
				int r = jackRef[s];
				routed = routed || r == pStart(i) || r == pT(i, T_HALF) || r == pT(i, T_REV);
			}
			if (!routed) {
				modSnap[i] = -1;
				continue;
			}
			int now = playSnap(i), was = modSnap[i] >= 0 ? modSnap[i] : before[i];
			if (now != was)
				engine.resync(i);
			modSnap[i] = now;
		}
		// (ultime v2) What the routes moved of the inserts, for this sample only.
		for (int i = 0; i < kTracks; i++)
			if (engine.trackIns[i].s.fx != core::IFX_NONE)
				core::insertModPlay(engine.trackIns[i], insVal[i], 0);
	}
	// --- (ultime v2) the main settings of the tracks' inserts as targets ----------------------
	/// Each sample (with a route), what each insert holds of its effect chosen;
	/// a route moves its place, core::insertModPlay hands it to the insert.
	float insVal[kTracks][core::kInsertModCount] = {};
	void insModFill() {
		int places[core::kInsertMain];
		for (int i = 0; i < kTracks; i++) {
			const core::InsertState& s = engine.trackIns[i].s;
			if (s.fx == core::IFX_NONE)
				continue;
			int c = core::insertModPlaces(s, places);
			for (int j = 0; j < c; j++)
				insVal[i][places[j]] = core::insertModValue(s, places[j]);
		}
	}
	/// Ref -> track, place, effect, setting (false: the effect is not the one chosen).
	bool insModParts(int ref, int& tr, int& n, int& fx, int& kk) const {
		if (!isInsMod(ref))
			return false;
		tr = (ref - kInsModRef) / kInsModStride;
		n = (ref - kInsModRef) % kInsModStride;
		return core::insertModAt(n, fx, kk) && engine.trackIns[tr].s.fx == fx;
	}
	void insRoute(int k, int r, const core::ModTable& t) {
		int tr, n, fx, kk;
		if (!insModParts(r, tr, n, fx, kk))
			return;
		const core::ModTarget& m = t.t[mod.a.route[k].target];
		float v = modSum(r, core::kModIns + k, insVal[tr][n]) + mod.routeOffset(k, t, mod.a.route[k].source == core::MSRC_PRESS ? mod.pressNow : mod.lfoNow);
		modRaw[core::kModIns + k] = v;
		v = v < m.min ? m.min : (v > m.max ? m.max : v);
		if (m.stepped)
			v = std::round(v);
		insVal[tr][n] = mod.routeModded[k] = v;
		mod.routeRef[k] = r;
	}
	/// LIVE (or a turn) on a setting of an insert: the setting itself.
	void insModTurn(int ref, int delta, bool fine) {
		int tr, n, fx, kk;
		if (!insModParts(ref, tr, n, fx, kk) || delta == 0)
			return;
		float& v = engine.trackIns[tr].s.p[fx][kk];
		int steps = core::insertSpec(fx).p[kk].steps;
		if (steps > 0)
			v = core::InsertState::clampSetting(v + (delta > 0 ? 1.f : -1.f), steps);
		else
			v = core::InsertState::clampSetting(v + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f), 0);
	}
	/// The ref of what encoder `e` of TRK INSERT turns, -1 when it is not one of the five main settings.
	/// (corrmod) The entry of the table a MOD turn of encoder `e` takes now, -1 = none.
	int modRefUnder(int e) const {
		if (e < 0 || e >= push::kEncoders)
			return -1;
		if (insertSub() >= 0)
			return insModRefOfEncoder(e);
		if (devPage > 0 && isGrRef(slotOf(devPage, e)))
			return slotOf(devPage, e);
		return encoderParam(e);
	}
	int insModRefOfEncoder(int e) const {
		if (insertSub() != 0)
			return -1;
		const core::InsertState& s = engine.trackIns[sel()].s;
		int kk = core::insertSlotOf(s, 0, e, false);
		int place = kk >= 0 ? core::insertModPlace(s.fx, kk) : -1;
		return place < 0 ? -1 : kInsModRef + sel() * kInsModStride + place;
	}
	// --- (r2) automation of what has no Rack param (modulation.md D-N1) -----------------------
	// The five main settings of a track's insert (TRK INSERT, the LIVE page)
	// and the GRAINS of a track (SOURCE enc 5-8) record on a lane past every
	// Rack param: kAutoVirtual + the ref of the MOD table, as BRUME (r1). The
	// lanes of before (Rack params) do not move.
	static constexpr int kAutoVirtual = 1000000;
	static bool autoIsVirtual(int id) { return id >= kAutoVirtual; }
	/// What encoder `enc` records: a Rack param, kAutoVirtual + ref, -1 = nothing.
	int autoLane(int enc) const {
		int id = encoderParam(enc);
		if (id >= 0 || enc < 0 || enc >= push::kEncoders)
			return id;
		int ref = -1;
		if (devPage > 0) {
			int s = slotOf(devPage, enc);
			if (isGrRef(s))
				ref = s;
			else if (insertSub() == 0)
				ref = insModRefOfEncoder(enc);
		}
		else if (mode != MODE_TRACK && mode != MODE_CLIP && !shift) {
			int l = liveParam(enc);
			if (isInsMod(l) || isGrRef(l))
				ref = l;
		}
		return ref >= 0 ? kAutoVirtual + ref : -1;
	}
	/// The lane's value as 0..1 (0 when it moves nothing now: a setting of an effect not chosen).
	float autoReadVirtual(int id) const {
		int ref = id - kAutoVirtual;
		if (isGrRef(ref))
			return clamp01(engine.grain[(ref - kGrRef) / kGrStride][(ref - kGrRef) % kGrStride]);
		int tr, n, fx, kk;
		if (!insModParts(ref, tr, n, fx, kk) || kk < 0 || kk >= core::kInsertParams)
			return 0.f;
		float lo, hi;
		bool step;
		core::insertModRange(engine.trackIns[tr].s, fx, kk, lo, hi, step);
		return hi > lo ? clamp01((engine.trackIns[tr].s.p[fx][kk] - lo) / (hi - lo)) : 0.f;
	}
	/// Audio thread (the lane plays): the setting itself, as an encoder writes it.
	void autoWriteVirtual(int id, float x) {
		int ref = id - kAutoVirtual;
		x = clamp01(x);
		if (isGrRef(ref)) {
			int g = (ref - kGrRef) % kGrStride;
			engine.grain[(ref - kGrRef) / kGrStride][g] = grainSwitch(g) ? std::round(x) : x;
			return;
		}
		int tr, n, fx, kk;
		if (!insModParts(ref, tr, n, fx, kk) || kk < 0 || kk >= core::kInsertParams)
			return;
		float lo, hi;
		bool step;
		core::insertModRange(engine.trackIns[tr].s, fx, kk, lo, hi, step);
		float v = lo + (hi - lo) * x;
		engine.trackIns[tr].s.p[fx][kk] = core::InsertState::clampSetting(step ? std::round(v) : v, core::insertSpec(fx).p[kk].steps);
	}
	/// Its default as 0..1 (< 0 = none).
	float autoDefaultVirtual(int id) const {
		int ref = id - kAutoVirtual;
		if (isGrRef(ref))
			return grainDefault((ref - kGrRef) % kGrStride);  // (lot 0812H) the deformations: 0
		int fx, kk;
		if (!isInsMod(ref) || !core::insertModAt((ref - kInsModRef) % kInsModStride, fx, kk) || kk < 0 || kk >= core::kInsertParams)
			return -1.f;
		float lo, hi;
		bool step;
		core::insertModRange(engine.trackIns[(ref - kInsModRef) / kInsModStride].s, fx, kk, lo, hi, step);
		float d = core::insertSpec(fx).p[kk].def;
		return hi > lo ? clamp01((d - lo) / (hi - lo)) : -1.f;
	}
	/// Its name: the MOD table's ("3:Gr Size", "3:FIL.CUTOFF").
	void autoNameVirtual(int id, char* out, size_t size) const {
		int ref = id - kAutoVirtual;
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
	/// (2026-11-13, ultime) START, HALF and REV of track `t` as one number.
	int playSnap(int t) const { return engine.startSlice(t) | (engine.half(t) ? 8 : 0) | (engine.rev(t) ? 16 : 0); }
	int modSnap[kTracks] = {-1, -1, -1, -1, -1, -1, -1, -1};
	/// (2026-11-13, ultime, D.1) Settings no route of MOD may move: SOURCE (each
	/// step emptied the memory of RETRO) and MUTE (a switch, Mute's own gesture).
	static bool unmoddable(int id) { return id >= 0 && id < kGlobalBase && (id % T_COUNT == T_SOURCE || id % T_COUNT == T_MUTE); }
	void routesOff() {
		for (int k = core::kModRoutes - 1; k >= 0; k--) {
			if (mod.routeRef[k] >= 0 && routeP[k] && *routeP[k] == routePut[k])  // (ultime v2) an insert's setting: nothing to put back
				*routeP[k] = routeWas[k];
			routeP[k] = nullptr;
		}
		for (int s = core::kModIns - 1; s >= 0; s--) {  // (r1) the jacks, put on first: off last
			if (jackRef[s] >= 0 && jackP[s] && *jackP[s] == jackPut[s])
				*jackP[s] = jackWas[s];
			jackRef[s] = -1;
			jackP[s] = nullptr;
		}
	}
	// --- (r1) CV OUT 1-2 (the module reads cvOut after the sample) -------------------------
	float cvOut[core::kCvOuts] = {};
	core::CvFrame cvFrame;
	/// After the engine's sample (routes still on: what plays): the two CV OUT.
	void cvOutputs() {
		if (mod.a.source[0] == core::CVS_OFF && mod.a.source[1] == core::CVS_OFF) {
			cvOut[0] = cvOut[1] = mod.outVolts[0] = mod.outVolts[1] = 0.f;
			return;
		}
		cvFrame.lfo = mod.lfoNow;
		cvFrame.energy = clamp01(0.5f + rackOffset);
		cvFrame.morph = 0.f;
		const core::ModTable& t = modTable();
		for (int o = 0; o < core::kCvOuts; o++)
			cvOut[o] = mod.outVolts[o] = mod.cvVolts(o, t, cvFrame, [&](int ref) {
				if (isInsMod(ref)) {
					int tr, n, fx, kk;
					float v;  // (corrmod, M14) as it plays
					return !insModParts(ref, tr, n, fx, kk) ? 0.f : mod.modulated(t, ref, v) ? v : engine.trackIns[tr].s.p[fx][kk];
				}
				return ref >= 0 && ref < kParamCount ? engine.knob[ref] : 0.f;
			});
	}
	/// (r1) MOD 2/3 CV IN, 3/3 CV OUT: the jacks' pages (BRUME's).
	bool cvPage() const { return devPage > 0 && tabs.tabOf(devPage) == core::TAB_MOD && tabs.subOf(devPage) >= 1; }
	bool cvOutPage() const { return cvPage() && tabs.subOf(devPage) == 2; }
	/// Encoders: CV IN 1-4 targets, 5-8 amounts; CV OUT 1-2 sources.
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
			keep("MOD jack %d cleared", slot + 1);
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
	void takeJackAsk() {
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		if (slot < core::kModSlots || mod.gestureKeep())
			keep("MOD jack%.0d", 0);
		mod.applyAsk(slot, index, modTable());
	}
	core::EditorLink editor;
	bool userSaveAsked = false;
	float rackOffset = 0.f;
	// The names of the instruments of the slots (the module, twice a second).
	char slotName[kSrcSlots][9] = {};
	bool sourceOk = true;  // something comes from the ring's source
	SpscQueue<MouseCmd, 64> mouse;
	/// What Undo keeps (sixteen levels): the knobs, the loops' descriptions
	/// (their audio: the engine's spare, one take), the scenes.
	/// (lot2012 epine2) A scene as Undo keeps it: all of it but its steps (8 KB a scene, 64
	/// steps x 8 tracks), which sit in a block of lanePool shared by every level that holds the
	/// same steps. Before, each of the 16 levels held the 32 scenes' steps: 4.3 MB.
	struct SceneKept {
		bool used;
		uint8_t play, mute, laneMask;
		bool knobs;
		float knob[kParamCount];
		float grain[kTracks][GR_EVERY];
		int16_t block;  // its steps: lanePool[block]
	};
	struct State {
		float knob[kParamCount];
		Take take[kTracks];
		int bars[kTracks];
		bool playing[kTracks];
		bool solo[kTracks];
		SceneKept scene[kScenes];  // (lot2012 epine2) the steps in lanePool
		int current;
		core::SceneChain<kScenes> chain;  // (2026-11-04) the table only
		core::LiveAssign live;            // (2026-11-05) the LIVE page
		core::ModAssign mod;              // (2026-11-05) the routes of MOD
		core::InsertState ins[kTracks];   // (2026-11-13, ultime) the tracks' inserts
		int lfo;                          // (2026-11-13, ultime) the LFO of MOD (ModLfo::pack)
		uint8_t order[kTracks][kSlices];  // (r1) the GEN of slices
		bool orderOn[kTracks];
		float grain[kTracks][16];         // (r1) GRAINS
		float sliceAmt;                   // (v10 console) SL AMT
		float laneVary[kTracks];          // (lot 2512, machines) VARY
		LaneStep lane[kTracks][kLaneSteps];  // (lot 0812F recolte, G11) the steps
		float duckDepth, duckRel;            // (lot1512 liste) the DUCK
		int stepStyle;                       // (lot2012 epine2) PAS 3/3 STYLE
		float velVol;                        // (lot 29) PAS 3/3 Vel>Vol
	};
	core::UndoStack<State> undo;
	State scratch;
	/// (lot2012 epine2) The steps of the scenes the Undo holds: one block a different set of
	/// steps of a scene. A level keeps a block number a scene; a gesture that changes no
	/// scene's steps adds no block. 96 blocks (768 KB): the 32 scenes now and 64 changes; when
	/// none is free, the oldest level of the Undo goes (as when the 16 are full).
	struct LaneBlock {
		LaneStep lane[kTracks][kLaneSteps];
	};
	static constexpr int kLaneBlocks = 96;
	mutable LaneBlock lanePool[kLaneBlocks];
	mutable int16_t liveBlock[kScenes] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	                                      -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
	static_assert(kScenes == 32, "liveBlock: one -1 a scene");
	/// The blocks a level reachable by Undo or Redo holds, and `filling`'s (being written).
	void laneMarks(const State& filling, bool* used) const {
		for (int b = 0; b < kLaneBlocks; b++)
			used[b] = false;
		auto mark = [&](const State& s) {
			for (int i = 0; i < kScenes; i++)
				if (s.scene[i].block >= 0 && s.scene[i].block < kLaneBlocks)
					used[s.scene[i].block] = true;
		};
		mark(filling);
		const int N = decltype(undo)::kLevels;
		for (int e = 0; e < undo.count + undo.redoable && e < N; e++)
			mark(undo.entry[(undo.first + e) % N].state);
	}
	/// The block holding scene `i`'s steps now, for level `filling`: the one it had if they did
	/// not change, else a free one (the oldest levels forgotten if none is).
	int16_t laneBlockFor(int i, const State& filling) const {
		const size_t bytes = sizeof(scene[i].lane);
		const int16_t had = liveBlock[i];
		if (had >= 0 && had < kLaneBlocks && std::memcmp(lanePool[had].lane, scene[i].lane, bytes) == 0)
			return had;
		bool used[kLaneBlocks];
		auto& u = const_cast<core::UndoStack<State>&>(undo);
		for (int guard = 0; guard <= decltype(undo)::kLevels + 1; guard++) {
			laneMarks(filling, used);
			for (int16_t b = 0; b < kLaneBlocks; b++)
				if (!used[b]) {
					std::memcpy(lanePool[b].lane, scene[i].lane, bytes);
					liveBlock[i] = b;
					return b;
				}
			const bool fillingInRing = &filling != &scratch;
			if (u.count > (fillingInRing ? 1 : 0)) {  // the oldest level goes
				u.first = (u.first + 1) % decltype(undo)::kLevels;
				u.count--;
			}
			else if (u.redoable > 0)
				u.redoable = 0;
			else
				break;
		}
		return 0;  // never: the level being written holds 32 blocks at most
	}
	// The bank (User): what the module writes as WAV next to the JSON.
	struct Snap {
		float knob[kParamCount];
		int bars[kTracks], recBars[kTracks];
		bool playing[kTracks];
		Scene scene[kScenes];
		// (lot 0812G recolte2) The steps of the tracks (lanes false: an entry
		// of before, its recall leaves the steps as they are).
		bool lanes = false;
		LaneStep lane[kTracks][kLaneSteps];
	};
	Snap userSnap, userIn;
	// What the panel draws (UI thread): published at each redraw.
	struct Shown {
		float peak[kTracks][kOverview] = {};
		float head[kTracks] = {};  // 0..1 of the take's frames, -1 = still
		float meter[kTracks] = {};
		int bars[kTracks] = {}, bar[kTracks] = {};
		bool empty[kTracks] = {}, playing[kTracks] = {}, queued[kTracks] = {}, muted[kTracks] = {}, solo[kTracks] = {};
		bool rec[kTracks] = {}, armed[kTracks] = {}, dub[kTracks] = {};
		int recDone[kTracks] = {};
		char source[kTracks][12] = {};
		int selected = 0, current = -1, queuedScene = -1, ringBars = 0;
		int8_t chainNext[kScenes] = {};  // (2026-11-04) for the panel's menu ((patterns32) written at each publish)
		uint32_t used = 0;  // (patterns32) the 32
		bool stutter = false, running = false;
		float bpm = 120.f;
		int clearAsked = -1;  // (2026-11-05) a loop asked to be deleted (the panel shows it)
		float mark[kTracks][kSlices] = {};  // (2026-11-13, ultime) where each slice starts, 0..1 of the take (SLICES onsets move them)
		uint8_t missing = 0;                // (2026-11-13, ultime) the tracks whose WAV was not found
		uint8_t insert[kTracks] = {};       // (2026-11-13, ultime) the effect of each track's insert (IFX_NONE = none)
		// (lot 0812G recolte2) The steps of the selected track: its slice (-1 the
		// loop as it is), its flags (LaneFlag), StepMark bits; the step playing.
		int8_t laneSlice[kLaneLoopSteps] = {};  // (lot2012 recolte2) the sixteen of the page shown
		uint8_t laneFlags[kLaneLoopSteps] = {};
		uint8_t laneMark[kLaneLoopSteps] = {};
		int8_t laneNow = -1;
		int8_t laneCount = kLaneLoopSteps;  // the steps there on the page shown (12 in 3/4)
		bool laneAny = false;
#ifdef PUSHRACK_APP
		// (app) For its page. The take of each loop: its shape, its number (0: none), where each slice starts, the marks of
		// GENES, 0..10000 of the take; the order of its eighths; where it is in the loop as it is heard; the file it is.
		uint8_t fine[kTracks][kFine] = {};
		uint32_t take[kTracks] = {};
		int slices[kTracks] = {}, start[kTracks] = {}, marks[kTracks] = {};
		int16_t cut[kTracks][kMaxSlices] = {}, markAt[kTracks][genes::kSplicesMax] = {};
		uint8_t order[kTracks][kSlices] = {};
		bool ordered[kTracks] = {}, waits[kTracks] = {}, file[kTracks] = {};
		float phase[kTracks] = {}, fileBpm[kTracks] = {};
		int keysTrack = -1, keysSlice = 0;
		bool scratch = false;
#endif
	};
	enum StepMark : uint8_t { SM_ON = 1, SM_LOCK = 2, SM_DICE = 4, SM_SLIDE = 8 };
	Shown shown[2];
	std::atomic<int> shownFront{0};

	explicit Surface(int framesPerBuffer = kDefaultFrames, bool lazyBuffers = false) : engine(framesPerBuffer, lazyBuffers) {  // (v10) lazy: the module
		stripRest = push::stripValue(8192);
		modTable();               // (2026-11-05) built here, not on the audio thread
		editor.showChains(true);  // the panel's "Chain to..."
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, kTracks, kAppWords, AW_COUNT);
		editor.steps.lockKey = [](int t, int i) { return kAppKey * (t + 1) + i; };
#endif
	}

	void setSampleRate(float sr) {
		engine.sr = sr;
		for (core::Insert& i : engine.trackIns)  // (2026-11-13, ultime) never on the audio thread
			i.setSampleRate(sr);
	}
	recolte::Engine& en() { return engine; }
	float& k(int id) { return engine.knob[id]; }
	float kv(int id) const { return engine.knob[id]; }
	int sel() const { return engine.selected; }

	// --- what an encoder turns -----------------------------------------------------------
	int encoderParam(int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		if (devPage > 0) {
			int id = slotOf(devPage, enc);
			return id >= kClipCtl ? -1 : id;  // PAS 2/2 CLIP: no Rack param (clipCtlAt)
		}
		switch (mode) {
			case MODE_TRACK: return pT(enc, shift ? T_FILTER : T_LEVEL);
			case MODE_CLIP: return stepView ? stepEncParam(sel(), enc) : pT(enc, T_SOURCE);  // (lot 0812F recolte) STEPS: the track's
			default: {
				int id = shift ? noteParam(enc, consoleCtl) : liveParam(enc);  // (2026-11-05) the LIVE page
				return isInsMod(id) || isGrRef(id) ? -1 : id;  // (ultime v2) an insert's setting, (r1) GRAINS: no Rack param
			}
		}
	}
	/// The control of PAS 2/2 CLIP encoder `enc` turns (CC_*), -1 = another page.
	int clipCtlAt(int enc) const {
		int id = devPage > 0 ? slotOf(devPage, enc) : -1;
		return id >= kClipCtl && id < kClipCtl + CC_COUNT ? id - kClipCtl : -1;
	}
	/// The control of PAS 3/3 CHAIN encoder `enc` turns (CH_*), -1 = another page.
	int chainCtlAt(int enc) const {
		int id = devPage > 0 ? slotOf(devPage, enc) : -1;
		return id >= kChainCtl && id < kChainCtl + CH_COUNT ? id - kChainCtl : -1;
	}
	/// (2026-11-13, ultime) FX 2/3, 3/3: the sub-page of the insert (0, 1), -1 = another page.
	int insertSub() const {
		if (devPage <= 0 || tabs.tabOf(devPage) != core::TAB_FX || tabs.subOf(devPage) < 1 || tabs.subOf(devPage) >= kFxSendDuck)
			return -1;  // (ultime v2) FX 4/4 SEND/DUCK: not the insert
		return tabs.subOf(devPage) - 1;
	}
	/// (2026-11-13, ultime) The control of MOD 1/1 encoder `enc` (LF_*), -1 = another page.
	int lfoCtlAt(int enc) const {
		int id = devPage > 0 ? slotOf(devPage, enc) : -1;
		return id >= kLfoCtl && id < kLfoCtl + LF_COUNT ? id - kLfoCtl : -1;
	}
	/// (2026-11-13, ultime) An encoder of the track's insert: the insert's law
	/// (core::insertTurn, one place: no POSITION), an entry of Undo a gesture.
	void insertEncoder(int e, int delta) {
		int sub = insertSub(), t = sel();
		core::InsertState& st = engine.trackIns[t].s;
		if (sub < 0 || core::insertSlotOf(st, sub, e, false) == core::kInsertNothing)
			return;
		keepGesture(4000 + (t * 2 + sub) * push::kEncoders + e, core::insertNameOf(st, sub, e, false));
		uint8_t was = st.fx;
		core::insertTurn(st, sub, e, delta, shift, false, false);  // no step locks there: Shift + encoder 3 = B's BAND
		if (shift && sub == 0 && e == 2 && st.edit) {
			char say[40];
			core::insertSlotText(st, say, sizeof(say));
			guide.say("T%d %s", t + 1, say);
		}
		if (st.fx != was)
			insSay(t);
	}
	void insSay(int t) {
		char what[48];
		core::insertSayText(engine.trackIns[t].s, what, sizeof(what));
		guide.say("T%d %s", t + 1, what);
	}
	/// (2026-11-13, ultime) The panel's menu of the insert (UI thread asks), taken here.
	void takeInsertAsks() {
		for (int t = 0; t < kTracks; t++) {
			int f;
			core::Insert& ti = engine.trackIns[t];
			if (!ti.takeAsk(f) || (f == ti.s.fx && !ti.diced()))
				continue;
			keep("T%d insert", t + 1);
			ti.s.fx = static_cast<uint8_t>(f);
			ti.diceNow();
			insSay(t);
		}
	}
	/// (2026-11-13, ultime) MOD 1/1: the LFO's Rate, Shape, Sync (core::ModLfo).
	void lfoTurn(int c, int delta) {
		keepGesture(5000 + c, core::ModLfo::knobLabel(c));
		routeLfo.turn(c, delta);
		char v[16];
		routeLfo.knobText(c, v, sizeof(v));
		guide.say("MOD LFO %s: %s", core::ModLfo::knobLabel(c), v);
	}
	/// (2026-11-05) The table now lives outside (slotAt): the LIVE page and
	/// the editor read the same.
	int panelPage(int page) const {
		const int tab = tabs.tabOf(page), sub = tabs.subOf(page);
		if (tab < 0)
			return 0;
		if ((tab == core::TAB_FILTRE || tab == core::TAB_AMPLI) && sub > 0)
			return kTabs.page(core::TAB_FILTRE, 0);  // all shape cells
		return kTabs.page(tab, sub);
	}
	int slotOf(int page, int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		const int tab = tabs.tabOf(page), sub = tabs.subOf(page);
		if (tab == core::TAB_FILTRE && sub > 0) {
			const int i = sub == 1 ? pushshape::filter[enc] : pushshape::fold[enc];
			return i < 0 || i == core::shape::SH_FREL ? -1 : pShape(sel(), i);
		}
		if (tab == core::TAB_AMPLI && sub == 1) {
			constexpr int hit[] = {core::shape::SH_ATK, core::shape::SH_HOLD, core::shape::SH_DEC};
			return enc < 3 ? pShape(sel(), hit[enc]) : -1;
		}
		return slotAt(panelPage(page), enc, sel());
	}
	/// PAS 2/2 CLIP (2026-11-04): an encoder of the old row of Clip turned.
	/// PAGE, LEN, SOURCE: a detent = a press of the row (LEN: the next
	/// length, bar by bar, Shift 1 2 4 8 16); MON: right = on, left = off; RETRO, DUB: once a
	/// gesture (core::EncFire), as the row's buttons.
	void clipCtlTurn(int i, int c, int delta) {
		int t = sel(), step = delta > 0 ? 1 : -1;
		switch (c) {
			case CC_PAGE: clipRow(step > 0 ? core::ROW_PAGE_NEXT : core::ROW_PAGE_BACK); break;
			case CC_LEN: clipRow(step > 0 ? core::ROW_LEN_UP : core::ROW_LEN_DOWN); break;
			case CC_RETRO:
				if (encFire[i].turn(delta) > 0)
					retroPress(t);
				break;
			case CC_DUB:
				if (encFire[i].turn(delta) > 0)
					recordPress(t);
				break;
			case CC_SOURCE: {
				int id = pT(t, T_SOURCE);
				keepGesture(2000 + id, "source");
				k(id) = static_cast<float>((engine.sourceOf(t) + (step > 0 ? 1 : kSources - 1)) % kSources);
				changed(id);
				break;
			}
			case CC_MON:
				if ((kv(pG(G_MONITOR)) > 0.5f) != (step > 0))
					clipRow(CT_MON);
				break;
			case CC_SGEN: {  // (r1); (r2, J7) on the next bar while the track plays
				int f = encFire[i].turn(delta);
				if (f > 0)
					sliceAsk(t, 1);
				else if (f < 0)
					sliceAsk(t, -1);
				break;
			}
			case CC_SAMT:
				keepGesture(kEditSliceAmt, "SL AMT");  // (v10) it was not in the Undo
				sliceAmt = clamp01(sliceAmt + 0.05f * static_cast<float>(step));
				guide.say("SLICE GEN amount: %d%%", static_cast<int>(std::lround(sliceAmt * 100.f)));
				break;
			default: break;
		}
	}
	// --- (r1) the GEN of slices -----------------------------------------------------------
	// (r2, J7) The common rule's moment: on the next bar while the track plays
	// and the clock runs (the LED of New blinks while one waits), else at once.
	int8_t slicePend[kTracks] = {};  // 1 = SL GEN, -1 = the loop intact, 0 = none
	float slicePendAmt[kTracks] = {};  // its amount (< 0: SL AMT)
	bool slicePending() const {
		for (int t = 0; t < kTracks; t++)
			if (slicePend[t])
				return true;
		return false;
	}
	void sliceAsk(int t, int what, float amt = -1.f) {
		// (lot2012 retourC) The anchor on an intact loop with a GEN waiting (SL GEN,
		// the steps' GEN / MUTATE): the wait cancelled, said; nothing else to bring back.
		if (what < 0 && slicePend[t] > 0 && !engine.orderOn[t]) {
			slicePend[t] = 0;
			guide.say("T%d ANCHOR: WAITING CANCELLED", t + 1);
			return;
		}
		if (engine.running && engine.track[t].playing && !engine.track[t].take.empty()) {
			slicePend[t] = static_cast<int8_t>(what);
			slicePendAmt[t] = amt;
			guide.say("T%d %s ... on the bar", t + 1, what > 0 ? "SLICE GEN" : "slices back");
			return;
		}
		slicePend[t] = 0;
		if (what > 0)
			sliceGen(t, amt);
		else
			sliceAnchor(t);
	}
	// (r2) The rack's GEN / MUTATE / ANCHOR (Session, a scene held + New):
	// RECOLTE was "without". GEN = SL GEN of every track that plays (SL AMT),
	// MUTATE = the same, half as far, ANCHOR = their loops intact; each on the
	// bar as SL GEN. `seed` 0 = RECOLTE's own dice.
	void rackSlices(uint32_t seed, int what, float amt) {
		if (seed)
			sliceRng = seed;
		// (lot2012 retourC) The rack's ANCHOR: a GEN waiting on an intact loop is cancelled.
		int dropped = 0;
		if (what < 0)
			for (int t = 0; t < kTracks; t++)
				if (slicePend[t] > 0 && !engine.orderOn[t]) {
					slicePend[t] = 0;
					dropped++;
				}
		int n = 0;
		for (int t = 0; t < kTracks; t++)
			if (engine.track[t].playing && !engine.track[t].take.empty() && (what > 0 || engine.orderOn[t])) {
				sliceAsk(t, what, amt);
				n++;
			}
		if (!n && dropped)
			guide.say("ANCHOR (rack): %d WAIT CANCELLED", dropped);
		else if (!n)
			guide.say(what > 0 ? "GEN (rack): no loop plays" : "ANCHOR (rack): every loop intact");
	}
	/// (lot2012 recolte2) The rack's GEN with a genre (`style` = the genre, -1 =
	/// none: SL GEN as before): the STYLE of the steps becomes it and the steps'
	/// GEN in that style is drawn for every track that plays, on the bar.
	void rackGen(uint32_t seed, int style = -1) {
		if (style < 0 || style >= core::rackgen::kGenres) {
			rackSlices(seed, 1, -1.f);
			return;
		}
		stepStyle = style;
		if (seed)
			sliceRng = seed;
		int n = 0;
		for (int t = 0; t < kTracks; t++)
			if (engine.track[t].playing && !engine.track[t].take.empty()) {
				laneAsk(t, kLaneGen);
				n++;
			}
		if (!n)
			guide.say("GEN %s (rack): no loop plays", core::rackgen::genreName(style));
	}
	/// (lot 0812G recolte2) The rack's GEN into scene `s` that does not play
	/// (Session: that scene held + Shift + New): the steps' GEN (SL GEN's draw
	/// at SL AMT, as Shift + New in the view STEPS) written into the scene's
	/// lanes of the tracks it plays (with a loop), at once, never launched, one
	/// entry of Undo. An empty scene: what plays first (as Duplicate + scene).
	/// What plays is not touched. False: nothing written (said why).
	bool genInto(int s, uint32_t seed, int style = -1) {
		if (s < 0 || s >= kScenes || s == current)
			return false;
		Scene base = scene[s];
		if (!base.used) {  // an empty scene: what plays, as storeScene would hold it
			base.used = true;
			base.play = base.mute = 0;
			for (int t = 0; t < kTracks; t++) {
				if (engine.goingOn(t))
					base.play |= static_cast<uint8_t>(1u << t);
				if (kv(pT(t, T_MUTE)) > 0.5f)
					base.mute |= static_cast<uint8_t>(1u << t);
			}
			sceneLanesOut(base);
		}
		uint8_t drawn = 0;
		for (int t = 0; t < kTracks; t++)
			if (((base.play >> t) & 1u) && !engine.track[t].take.empty())
				drawn = static_cast<uint8_t>(drawn | (1u << t));
		if (!drawn) {
			guide.say("GEN %s: no loop plays there", session::sceneTag(s));
			return false;
		}
		keep("scene %s GEN", session::sceneTag(s));
		const int liveStyle = stepStyle;
		const uint32_t liveRng = sliceRng;
		if (style >= 0 && style < core::rackgen::kGenres)  // (lot2012 recolte2) the rack's genre
			stepStyle = style;
		if (seed)
			sliceRng = seed;
		int n = 0;
		for (int t = 0; t < kTracks; t++)
			if ((drawn >> t) & 1u) {
				laneDrawInto(t, base.lane[t], false, sliceAmt);
				n++;
			}
		stepStyle = liveStyle;
		sliceRng = liveRng;
		base.laneMask = static_cast<uint8_t>(base.laneMask | drawn);
		scene[s] = base;
		guide.say("GEN %s: %d tracks' steps", session::sceneTag(s), n);
		return true;
	}
	void rackMutate(uint32_t seed) { rackSlices(seed, 1, 0.5f * sliceAmt); }
	void rackAnchor() { rackSlices(0, -1, -1.f); }
	void sliceFire() {
		for (int t = 0; t < kTracks; t++)
			if (slicePend[t]) {
				int w = slicePend[t];
				slicePend[t] = 0;
				if (w == kLaneGen || w == kLaneMutate || w == kLaneOff)  // (lot 0812F recolte) the steps
					laneDo(t, w);
				else if (w > 0)
					sliceGen(t, slicePendAmt[t]);
				else
					sliceAnchor(t);
			}
	}
	float sliceAmt = 0.5f;
	// (lot1512 liste, 23) A slice of a FILE take for FORET: false = VARI (sped up, the
	// pitch follows: the default), true = STRETCH (time-stretched when written, the pitch
	// kept). Shift + Duplicate with no pad held, or the menu. Saved (`sliceStretch`).
	bool sliceStretch = false;
	float genLiberty = 0.f;  // Instrument persists pushLiberty.
	uint32_t sliceRng = 0x9E3779B9u;
	float sliceUni() {
		sliceRng ^= sliceRng << 13;
		sliceRng ^= sliceRng >> 17;
		sliceRng ^= sliceRng << 5;
		return (sliceRng >> 8) * (1.f / 16777216.f);
	}
	/// A new order of track `t`'s eight slices (moves, reversals, repeats, as
	/// far from the loop as SL AMT; the downbeat mostly stays), at once, one
	/// entry of Undo. Audio thread, nothing allocated.
	void sliceGen(int t, float amt = -1.f) {
		if (engine.track[t].take.empty()) {
			guide.say("T%d: no loop to cut (New = REC)", t + 1);
			return;
		}
		keep("T%d SLICE GEN", t + 1);
		uint8_t* o = engine.sliceOrder[t];
		float a = amt >= 0.f ? amt : sliceAmt;  // (r2) the rack's MUTATE: half as far
		drawOrder(o, a);
		if (amt < 0.f && genLiberty > 0.f) {  // GEN only, never rack MUTATE
			core::Liberty dice(genLiberty, sliceRng ^ 0x51CEu);
			for (int k = 1; k < kSlices; ++k)
				if (dice.roll(0.65f))
					o[k] = static_cast<uint8_t>(dice.below(kSlices) | (dice.roll(0.35f) ? 8 : 0));
		}
		engine.orderOn[t] = true;
		if (engine.genesHeard(t)) {  // (moteurs) its genes drawn too, as far as SL AMT
			const float ga = amt >= 0.f ? clamp01(amt) : sliceAmt;
			auto to = [&](int g, float want) { engine.grain[t][g] = clamp01(engine.grain[t][g] + (want - engine.grain[t][g]) * ga); };
			to(GN_SIZE, 0.7f * sliceUni());
			to(GN_SLIDE, sliceUni());
			to(GN_MORPH, sliceUni());
			to(GN_ORG, sliceUni());
			if (sliceUni() < 0.35f * ga)  // SHIFT now and then: a clock of it, else as it was
				engine.grain[t][GN_SHIFT] = 0.12f + 0.3f * sliceUni();
		}
		char txt[12];
		for (int k = 0; k < kSlices; k++)
			txt[k] = static_cast<char>((o[k] & 8 ? 'a' : '1') + (o[k] & 7));
		txt[kSlices] = 0;
		guide.say("T%d SLICE GEN %s  left=back", t + 1, txt);
	}
	/// (lot 0812F recolte) SL GEN's draw, alone (the steps' GEN draws with it).
	void drawOrder(uint8_t* o, float a) {
		bool moved = false;
		for (int tries = 0; tries < 8 && !moved; tries++) {
			for (int k = 0; k < kSlices; k++) {
				o[k] = static_cast<uint8_t>(k);
				bool keepDown = k == 0 && sliceUni() < 0.75f;
				if (!keepDown && sliceUni() < 0.25f + 0.6f * a)
					o[k] = static_cast<uint8_t>(std::min(kSlices - 1, static_cast<int>(sliceUni() * kSlices)));
				if (k > 0 && sliceUni() < 0.3f * a)
					o[k] = o[k - 1] & 7;  // a repeat
				if (!keepDown && sliceUni() < 0.3f * a)
					o[k] |= 8;  // backwards
			}
			for (int k = 0; k < kSlices; k++)
				moved = moved || o[k] != k;
		}
	}
	/// The loop intact again (the anchor), at once.
	void sliceAnchor(int t) {
		if (!engine.orderOn[t]) {
			guide.say("T%d: loop intact (right=SLICE GEN)", t + 1);
			return;
		}
		keep("T%d slices back", t + 1);
		engine.orderOn[t] = false;
		guide.say("T%d: the loop intact", t + 1);
	}
	// --- (lot 0812F recolte, G11) the view STEPS: the steps of the selected track ------------
	// Shift + Clip opens it (Clip alone: back to the clips). Rows 8-7 = the 16
	// steps over the loop, row 6 = the tracks, rows 4-1 = what the step held
	// gets (no step held: the pen, what a tap on an empty step writes): row 4
	// the eight slices, row 3 REV HALF STUT CUT LOOP 1:2 2:2 50%, row 2 VOL
	// 1/8..8/8, row 1 FILTER (low-pass left, high-pass right); a lit flag or
	// lock again = off. A step held + the encoders: SLICE VOL FILTER PROB COND - - SLIDE
	// (Delete + VOL / FILTER = that lock off). No step held: LEVEL PAN FILTER
	// RESO HALF REV STUTTER of the track, SL AMT. Shift + New = GEN of the steps
	// (SL GEN's draw, SL AMT), New = MUTATE (a few steps), Delete + New = the
	// steps off (the loop as it is); on the bar while the track plays.
	bool stepView = false;
	bool stepsOpen() const { return mode == MODE_CLIP && stepView; }
	int stepHeld = -1;          // the step held (0..15)
	bool stepHeldFull = false;  // it held something when pressed
	bool stepTouched = false;   // it changed while held
	float stepHeldFor = 0.f;
	int stepDupFrom = -1;  // Duplicate + a step + another
	LaneStep pen;          // empty: a tap writes the slice the step is in
	static constexpr int kStepRowA = 7, kStepRowB = 6, kStepTrackRow = 5;
	static constexpr int kSliceRow = 3, kFlagRow = 2, kVolRow = 1, kFiltRow = 0;
	static constexpr int kStepGesture = 900000;  // + track * 64 + step (Undo of a held step's turns)
	// (lot2012 recolte2) GRID BAR: up to 64 steps, sixteen a page on rows 8-7.
	// Row 5: pads 1-4 = the pages (tap = that page stays shown, again = the
	// page follows the head, the default), pad 8 = GRID (loop | bar).
	static constexpr int kStepPageRow = 4;
	int stepPage = -1;  // -1 = the page follows the head
	int stepPages(int t) const { return (engine.laneN(t) + 15) / 16; }
	int stepPageShown() const {
		const int t = sel(), n = stepPages(t);
		if (stepPage >= 0 && stepPage < n)
			return stepPage;
		const Track& tr = engine.track[t];
		if (stepHeld >= 0)
			return clampi(stepHeld / 16, 0, n - 1);
		if (tr.playing && engine.running && !tr.take.empty())
			return clampi(engine.laneStepAt(t, tr.phase * engine.playFrames(t)) / 16, 0, n - 1);
		return 0;
	}
	/// (lot2012 epine2) Row 4 shows eight slices of the track's 8 / 16 / 32 / 64: the bank of
	/// eight. Row 5 pads 5 and 6 = the bank before / after (lit when the track has more than
	/// eight); -1 = the bank of the slice the step held (or the pen) plays.
	int sliceBank = -1;
	int sliceBanks(int t) const { return std::max(1, (engine.nSl(t) + 7) / 8); }
	int sliceBankShown() const {
		const int t = sel(), n = sliceBanks(t);
		if (sliceBank >= 0 && sliceBank < n)
			return sliceBank;
		const LaneStep& s = stepHeld >= 0 ? engine.lane[t][stepHeld] : pen;
		return s.slice >= 0 ? clampi(s.slice / 8, 0, n - 1) : 0;
	}
	/// The slice a step is in (an empty step tapped: that slice), over the track's GRID and SLICES.
	int sliceOfStep(int t, int k) const { return clampi(k * engine.nSl(t) / std::max(1, engine.laneN(t)), 0, engine.nSl(t) - 1); }
	static float filtPad(int col) {
		static const float v[8] = {-0.8f, -0.6f, -0.4f, -0.2f, 0.2f, 0.4f, 0.6f, 0.8f};
		return v[clampi(col, 0, 7)];
	}
	static int stepOfPad(int row, int col) { return row == kStepRowA ? col : row == kStepRowB ? 8 + col : -1; }
	static int stepEncParam(int t, int enc) {
		static const int c[7] = {T_LEVEL, T_PAN, T_FILTER, T_RESO, T_HALF, T_REV, -1};
		if (enc == 6)
			return pG(G_STUT);
		return enc >= 0 && enc < 6 ? pT(t, c[enc]) : -1;
	}
	/// "s3 REV HALF v50 LP40 50% 1:2" (what a step does, for the line).
	float volStore(int t, float v) const { return core::stepStore(kv(pT(t, T_LEVEL)), v); }
	float filtStore(int t, float v) const { return core::stepStore((kv(pT(t, T_FILTER)) + 1.f) * 0.5f, (v + 1.f) * 0.5f); }
	float volPlayed(int t, float v) const { return core::stepPlay(kv(pT(t, T_LEVEL)), v); }
	float filtPlayed(int t, float v) const {
		return core::hasOffset(v) ? 2.f * core::stepPlay((kv(pT(t, T_FILTER)) + 1.f) * 0.5f, v) - 1.f : v;
	}
	void stepText(const LaneStep& s, char* out, size_t size) const {
		if (!s.on()) {
			std::snprintf(out, size, "empty");
			return;
		}
		char b[64];
		int n = std::snprintf(b, sizeof(b), "%s", s.slice >= 0 ? "" : "loop");
		if (s.slice >= 0)
			n += std::snprintf(b + n, sizeof(b) - n, s.part > 4 ? "s%d+%d" : "s%d", s.slice + 1, (s.part - 1) / 4);  // (lot 29) PART: so many steps into it
		static const char* const fl[4] = {" REV", " HALF", " STUT", " CUT"};
		for (int i = 0; i < 4; i++)
			if (s.flags & (1 << i))
				n += std::snprintf(b + n, sizeof(b) - n, "%s", fl[i]);
		if (s.vol >= 0.f)
			n += std::snprintf(b + n, sizeof(b) - n, " v%d", static_cast<int>(std::lround(volPlayed(sel(), s.vol) * 100.f)));
		if (s.filt > -1.5f)
			n += std::snprintf(b + n, sizeof(b) - n, " %s%d", filtPlayed(sel(), s.filt) < 0.f ? "LP" : "HP", static_cast<int>(std::lround(std::fabs(filtPlayed(sel(), s.filt)) * 99.f)));
		if (s.prob < 100)
			n += std::snprintf(b + n, sizeof(b) - n, " %d%%", s.prob);
		if (s.cond)
			n += std::snprintf(b + n, sizeof(b) - n, " %s", core::trigCondName(s.cond));
		if (s.glide)
			std::snprintf(b + n, sizeof(b) - n, " SLIDE");
		std::snprintf(out, size, "%s", b);
	}
	/// (lot 0812G recolte2) The panel's tap on step `k` of track `t`: empty =
	/// the slice it is in, full = off; one entry of Undo.
	void stepTap(int t, int k) {
		engine.selected = t;
		LaneStep& s = engine.lane[t][k];
		if (s.on()) {
			keep("T%d step off", t + 1);
			s = LaneStep{};
			engine.laneChanged(t);
			guide.say("T%d STEP %d off", t + 1, k + 1);
			return;
		}
		keep("T%d step", t + 1);
		s.slice = static_cast<int8_t>(sliceOfStep(t, k));
		engine.laneChanged(t);
		stepSay(t, k);
	}
	void stepSay(int t, int k) {
		char b[40];
		stepText(engine.lane[t][k], b, sizeof(b));
		guide.say("T%d STEP %d %.20s", t + 1, k + 1, b);
	}
	void stepPadDown(int row, int col) {
		int t = sel();
		int k = stepOfPad(row, col);
		if (row == kStepPageRow) {  // (lot2012 recolte2) the pages, GRID
			if (col == 7) {
				keep("T%d grid", t + 1);
				engine.knob[pGrid(t)] = engine.kb(pGrid(t)) ? 0.f : 1.f;
				stepPage = -1;
				guide.say("T%d GRID %s: %d steps", t + 1, engine.kb(pGrid(t)) ? "bar" : "loop", engine.laneN(t));
			}
			else if (col < 4 && col < stepPages(t)) {
				stepPage = stepPage == col ? -1 : col;
				if (stepPage < 0)
					guide.say("T%d STEPS page follows", t + 1);
				else
					guide.say("T%d STEPS %d-%d (again=follow)", t + 1, col * 16 + 1, col * 16 + 16);
			}
			else if ((col == 4 || col == 5) && sliceBanks(t) > 1) {  // (lot2012 epine2) the slices' bank on row 4
				sliceBank = clampi(sliceBankShown() + (col == 5 ? 1 : -1), 0, sliceBanks(t) - 1);
				guide.say("T%d row 4: SLICES %d-%d", t + 1, sliceBank * 8 + 1, std::min(sliceBank * 8 + 8, engine.nSl(t)));
			}
			return;
		}
		if (k >= 0)
			k += 16 * stepPageShown();
		if (k >= engine.laneN(t))
			return;
		if (k >= 0) {
			LaneStep& s = engine.lane[t][k];
			if (deleteHeld) {
				if (s.on()) {
					keep("T%d step off", t + 1);
					s = LaneStep{};
					engine.laneChanged(t);
				}
				guide.say("T%d STEP %d off", t + 1, k + 1);
				return;
			}
			if (duplicateHeld) {
				if (stepDupFrom < 0) {
					stepDupFrom = k;
					guide.say("T%d STEP %d > (a step)", t + 1, k + 1);
				}
				else if (stepDupFrom != k) {
					keep("T%d step copied", t + 1);
					s = engine.lane[t][stepDupFrom];
					engine.laneChanged(t);
					guide.say("T%d STEP %d > %d", t + 1, stepDupFrom + 1, k + 1);
				}
				return;
			}
			stepHeld = k;
			sliceBank = -1;  // (lot2012 epine2) row 4 shows the bank of the step's slice
			stepHeldFor = 0.f;
			stepTouched = false;
			stepHeldFull = s.on();
			if (!stepHeldFull) {
				keep("T%d step", t + 1);
				s = pen;
				if (!s.on())
					s.slice = static_cast<int8_t>(sliceOfStep(t, k));  // no pen: the slice it is in
				engine.laneChanged(t);
			}
			stepSay(t, k);
			return;
		}
		if (row == kStepTrackRow) {
			select(col);
			return;
		}
		if (row > kSliceRow)
			return;
		bool onStep = stepHeld >= 0;
		const int bankSlice = sliceBankShown() * 8 + col;  // (lot2012 epine2) row 4: the bank shown
		if (row == kSliceRow && bankSlice >= engine.nSl(t))
			return;
		if (onStep && !stepTouched)
			keep("T%d step", t + 1);
		LaneStep& s = onStep ? engine.lane[t][stepHeld] : pen;
		if (row == kSliceRow) {
			sliceBank = bankSlice / 8;  // the bank stays where it was picked
			s.slice = static_cast<int8_t>(bankSlice);  // the loop as it is: LOOP (row 3, pad 5)
			s.part = 0;
		}
		else if (row == kFlagRow) {
			switch (col) {
				case 0: s.flags ^= LF_REV; break;
				case 1: s.flags ^= LF_HALF; break;
				case 2: s.flags ^= LF_STUT; break;
				case 3: s.flags ^= LF_CUT; break;
				case 4: s.slice = -1; s.part = 0; break;
				case 5:
				case 6: {
					int c = core::trigRatioCond(col - 4, 2);
					s.cond = static_cast<uint8_t>(s.cond == c ? core::TC_NONE : c);
					break;
				}
				default: s.prob = static_cast<uint8_t>(s.prob < 100 ? 100 : 50); break;
			}
		}
		else if (row == kVolRow) {
			float v = (col + 1) / 8.f;
			s.vol = std::fabs(volPlayed(t, s.vol) - v) < 1e-4f ? kLaneNoVol : volStore(t, v);
		}
		else {
			float v = filtPad(col);
			s.filt = std::fabs(filtPlayed(t, s.filt) - v) < 1e-4f ? kLaneNoFilt : filtStore(t, v);
		}
		if (onStep) {
			stepTouched = true;
			engine.laneChanged(t);
			pen = s;
			stepSay(t, stepHeld);
		}
		else {
			char b[40];
			stepText(pen, b, sizeof(b));
			guide.say("PEN %.26s", b);
		}
	}
	void stepPadUp(int row, int col) {
		int k = stepOfPad(row, col);
		if (k < 0 || stepHeld < 0 || k != stepHeld % 16)  // (lot2012 recolte2) the page of the step held
			return;
		k = stepHeld;
		int t = sel();
		// A brief tap on a step that held something, nothing changed: off.
		if (stepHeldFull && !stepTouched && stepHeldFor < 0.3f && engine.lane[t][k].on()) {
			keep("T%d step off", t + 1);
			engine.lane[t][k] = LaneStep{};
			engine.laneChanged(t);
			guide.say("T%d STEP %d off", t + 1, k + 1);
		}
		stepHeld = -1;
	}
	/// An encoder in the view STEPS (Device closed), or VOL / FILTER of a tab
	/// with a step held (`enc` 1 / 2).
	void stepEncoder(int enc, int delta) {
		int t = sel();
		if (stepHeld < 0) {
			if (enc == 7 && shift) {  // (lot 2512, machines) VARY: the steps that change by themselves
				keepGesture(kEditSliceAmt + 1000 + t, "steps VARY");
				engine.setVary(t, std::round(engine.laneVary[t] * 20.f + (delta > 0 ? 1.f : -1.f)) / 20.f);
				guide.say("T%d VARY %d%%%s", t + 1, static_cast<int>(std::lround(engine.laneVary[t] * 100.f)), engine.laneVary[t] > 0.f ? "  home every 4" : ": as written");
				return;
			}
			if (enc == 7) {
				keepGesture(kEditSliceAmt, "SL AMT");
				sliceAmt = clamp01(sliceAmt + 0.05f * static_cast<float>(delta > 0 ? 1 : -1));
				guide.say("STEPS GEN amount: %d%%", static_cast<int>(std::lround(sliceAmt * 100.f)));
				return;
			}
			int id = stepEncParam(t, enc);
			if (id < 0)
				return;
			keepGesture(1000 + id, nameOf(id));
			turn(id, delta, shift);
			return;
		}
		LaneStep& s = engine.lane[t][stepHeld];
		const float by = 0.02f * static_cast<float>(delta) * (shift ? 0.1f : 1.f);
		keepGesture(kStepGesture + t * kLaneSteps + stepHeld, "step");
		switch (enc) {
			case 0: s.slice = static_cast<int8_t>(clampi(s.slice + (delta > 0 ? 1 : -1), -1, engine.nSl(t) - 1)); s.part = 0; break;
			case 1: s.vol = deleteHeld ? kLaneNoVol : volStore(t, (s.vol < 0.f ? kv(pT(t, T_LEVEL)) : volPlayed(t, s.vol)) + by); break;
			case 2: s.filt = deleteHeld ? kLaneNoFilt : filtStore(t, (s.filt < -1.5f ? kv(pT(t, T_FILTER)) : filtPlayed(t, s.filt)) + by); break;
			case 5: {  // (lot1512 resample, nuit) TAKE: own, or another track's take at this step
				int v = deleteHeld ? -1 : clampi(s.take + (delta > 0 ? 1 : -1), -1, kTracks - 1);
				if (v == t)
					v = clampi(v + (delta > 0 ? 1 : -1), -1, kTracks - 1);
				s.take = static_cast<int8_t>(v == t ? -1 : v);
				break;
			}
			case 3:
			case 4:
			case 7: {
				core::StepLimits lim;
				lim.condCount = core::kTrigConds;
				lim.pitchSlide = false;
				lim.lockSlide = true;
				core::StepAttrs a;
				a.prob = s.prob;
				a.cond = s.cond;
				a.glide = s.glide;
				core::attrTurn(enc == 3 ? core::SA_PROB : enc == 4 ? core::SA_COND : core::SA_SLIDE, delta, shift, a, lim);
				s.prob = static_cast<uint8_t>(clampi(a.prob, 0, 100));
				s.cond = static_cast<uint8_t>(clampi(a.cond, 0, core::kTrigConds - 1));
				s.glide = a.glide ? 1 : 0;
				break;
			}
			default: return;
		}
		stepTouched = true;
		engine.laneChanged(t);
		pen = s;
		stepSay(t, stepHeld);
	}
	/// The encoders' columns with a step held (lines 2-3).
	void stepColumns(core::Canvas& cv) const {
		static const char* const names[8] = {"SLICE", "VOL", "FILTER", "PROB", "COND", "TAKE", "--", "SLIDE"};  // (lot1512 resample, nuit) 6 TAKE
		const LaneStep& s = engine.lane[sel()][clampi(stepHeld, 0, kLaneSteps - 1)];
		char b[16];
		for (int e = 0; e < 8; e++) {
			cv.setColumn(1, e, names[e]);
			switch (e) {
				case 0:
					if (s.slice >= 0)
						std::snprintf(b, sizeof(b), "%d", s.slice + 1);
					else
						std::snprintf(b, sizeof(b), "loop");
					break;
				case 1:
					if (s.vol >= 0.f)
						std::snprintf(b, sizeof(b), "%d%%", static_cast<int>(std::lround(volPlayed(sel(), s.vol) * 100.f)));
					else
						std::snprintf(b, sizeof(b), "--");
					break;
				case 2:
					if (s.filt > -1.5f)
						std::snprintf(b, sizeof(b), "%s %d", filtPlayed(sel(), s.filt) < 0.f ? "LP" : "HP", static_cast<int>(std::lround(std::fabs(filtPlayed(sel(), s.filt)) * 99.f)));
					else
						std::snprintf(b, sizeof(b), "--");
					break;
				case 3: std::snprintf(b, sizeof(b), "%d%%", s.prob); break;
				case 4: std::snprintf(b, sizeof(b), "%s", core::trigCondName(s.cond)); break;
				case 7: std::snprintf(b, sizeof(b), "%s", s.glide ? "LOCK" : "off"); break;
				case 5:  // (lot1512 resample, nuit)
					if (s.take >= 0)
						std::snprintf(b, sizeof(b), "T%d", s.take + 1);
					else
						std::snprintf(b, sizeof(b), "own");
					break;
				default: std::snprintf(b, sizeof(b), "--"); break;
			}
			if (e == 1 || e == 2) core::offsetColumn(b, sizeof(b), e == 1 ? s.vol : s.filt);
			cv.setColumn(2, e, b);
		}
	}
	void renderSteps(core::Canvas& cv) const {
		const int t = sel();
		const Track& tr = engine.track[t];
		const PushColor hue = hueOf(t);
		int now = -1;
		if (tr.playing && engine.running && !tr.take.empty())
			now = engine.laneStepAt(t, tr.phase * engine.playFrames(t));
		const int page = stepPageShown(), pages = stepPages(t);  // (lot2012 recolte2)
		for (int c = 0; c < 8; c++) {
			PushColor col = PushColor::Off;
			if (c < 4 && c < pages)
				col = c == page ? (stepPage == c ? PushColor::White : hueOf(t)) : (now >= 0 && now / 16 == c ? push::dim(hueOf(t)) : PushColor::DarkGrey);
			if (c == 7)
				col = engine.kb(pGrid(t)) ? PushColor::Sky : PushColor::DarkGrey;
			if ((c == 4 || c == 5) && sliceBanks(t) > 1) {  // (lot2012 epine2) the slices' bank before / after
				const int bk = sliceBankShown();
				col = (c == 4 ? bk > 0 : bk < sliceBanks(t) - 1) ? PushColor::Amber : PushColor::AmberDark;
			}
			cv.setPad(kStepPageRow, c, col);
		}
		const int bank8 = sliceBankShown() * 8;  // (lot2012 epine2)
		for (int i = 0; i < 16; i++) {
			const int k = page * 16 + i;
			const LaneStep& s = engine.lane[t][k];
			core::StepLook lk;
			lk.note = s.on();
			lk.locked = s.locked();
			lk.unsure = s.on() && (s.prob < 100 || s.cond != 0);
			lk.playhead = k == now || k == stepHeld;
			lk.beat = laneBeat(t, k);  // (lot2012 mesure2) the beats of the take's meter (4/4: k % 4 == 0)
			lk.vel = s.slice >= 0 ? 100 : 70;  // the loop as it is (flags only): dimmer
			push::PadState p = core::stepColor(lk, hue);
			if (s.on() && (s.flags & LF_CUT) && !lk.playhead)
				p.color = PushColor::RedDim;
			if (k >= engine.laneN(t))
				p.color = PushColor::Off;
			cv.setPad(i < 8 ? kStepRowA : kStepRowB, i % 8, p.color, p.anim, p.color2);
		}
		for (int c = 0; c < kTracks; c++) {
			PushColor col = engine.track[c].take.empty() ? PushColor::Off : push::dark(hueOf(c));
			if (engine.laneOn[c])
				col = push::dim(hueOf(c));
			if (c == t)
				col = engine.track[c].take.empty() ? PushColor::Grey : hueOf(c);
			cv.setPad(kStepTrackRow, c, col);
		}
		const LaneStep& s = stepHeld >= 0 ? engine.lane[t][stepHeld] : pen;
		const PushColor on = stepHeld >= 0 ? PushColor::White : push::light(hue);
		for (int c = 0; c < 8; c++) {
			cv.setPad(kSliceRow, c, bank8 + c >= engine.nSl(t) ? PushColor::Off : s.slice == bank8 + c ? on : push::dark(hue));
			bool f = c < 4 ? (s.flags & (1 << c)) != 0
			         : c == 4 ? s.slice < 0
			         : c < 7  ? s.cond == core::trigRatioCond(c - 4, 2)
			                  : s.prob < 100;
			cv.setPad(kFlagRow, c, f ? on : (c == 3 ? PushColor::RedDark : PushColor::DarkGrey));
			cv.setPad(kVolRow, c, std::fabs(volPlayed(t, s.vol) - (c + 1) / 8.f) < 1e-4f ? on : (s.vol >= 0.f && (c + 1) / 8.f <= volPlayed(t, s.vol) ? push::dim(hue) : PushColor::DarkGrey));
			cv.setPad(kFiltRow, c, std::fabs(filtPlayed(t, s.filt) - filtPad(c)) < 1e-4f ? on : (c < 4 ? PushColor::BlueDark : PushColor::AmberDark));
		}
	}
	// GEN / MUTATE / off of the steps, on the bar while the track plays (as SL GEN).
	enum { kLaneGen = 2, kLaneMutate = 3, kLaneOff = -2 };
	void laneAsk(int t, int what) {
		if (engine.running && engine.track[t].playing && !engine.track[t].take.empty()) {
			slicePend[t] = static_cast<int8_t>(what);
			slicePendAmt[t] = -1.f;
			guide.say("T%d STEPS %.6s ... on the bar", t + 1, what == kLaneGen ? "GEN" : what == kLaneMutate ? "MUTATE" : "off");
			return;
		}
		laneDo(t, what);
	}
	void laneDo(int t, int what) {
		if (what == kLaneOff) {
			if (!engine.laneOn[t]) {
				guide.say("T%d: no steps (Shift+New=GEN)", t + 1);
				return;
			}
			keep("T%d steps off", t + 1);
			engine.laneClear(t);
			guide.say("T%d STEPS off: the loop", t + 1);
			return;
		}
		if (engine.track[t].take.empty()) {
			guide.say("T%d: no loop (New=REC)", t + 1);
			return;
		}
		bool mutate = what == kLaneMutate && engine.laneOn[t];
		keep(mutate ? "T%d STEPS MUTATE" : "T%d STEPS GEN", t + 1);
		// (lot 29) The first GEN of a track: its steps are sixteenths (GRID BAR). Sixteen steps over
		// four bars are quarter notes: no figure of a break can be written with them.
		const bool finer = !mutate && !engine.laneOn[t] && !engine.kb(pGrid(t)) && engine.track[t].bars > 1;
		if (finer)
			engine.knob[pGrid(t)] = 1.f;
		// (lot 29) GEN: none of the last four again; MUTATE: something moves.
		const uint32_t was = laneHash(t);
		for (int tries = 0; tries < 16; tries++) {
			laneDraw(t, mutate, sliceAmt);
			const uint32_t h = laneHash(t);
			bool again = h == was;
			for (uint32_t r : laneLast[t])
				again = again || (!mutate && h == r);
			if (!again)
				break;
		}
		laneLast[t][laneLastAt[t]++ & 3] = laneHash(t);
		engine.laneChanged(t);
		guide.say("T%d STEPS %s%s", t + 1, mutate ? "MUTATE" : "GEN", finer ? "  GRID bar" : "");
	}
	/// (lot 29) What the steps of track `t` play, in one number; the last four GEN of each track.
	uint32_t laneHash(int t) const {
		uint32_t h = 2166136261u;
		for (int k = 0; k < engine.laneN(t); k++) {
			const LaneStep& q = engine.lane[t][k];
			h = core::genfresh::mix(h, static_cast<uint32_t>((q.slice + 1) | (q.flags << 8) | (q.part << 12)));
		}
		return h;
	}
	uint32_t laneLast[kTracks][4] = {};
	uint8_t laneLastAt[kTracks] = {};
	/// GEN: SL GEN's order of the slices written into the sixteen steps (two a
	/// slice), with a few flags and locks as far as `a` (SL AMT); MUTATE: one
	/// to three steps of the lane change. Audio thread, nothing allocated.
	void laneDraw(int t, bool mutate, float a) { laneDrawInto(t, engine.lane[t], mutate, a); }
	/// (lot2012 recolte2) The style of the steps' GEN: a genre of the rack
	/// (BreakGen.hpp: its family of cuts), -1 = OWN (the draw of before). The
	/// rack's GEN brings its genre; PAS 3/3 encoder 4 turns it. Saved "stepStyle".
	int stepStyle = -1;
	/// (lot 0812G recolte2) The same draw into any lane (a scene's) of track `t`
	/// ((lot2012 recolte2) over its GRID's steps and its SLICES).
	void laneDrawInto(int t, LaneStep* L, bool mutate, float a) {
		laneDrawBase(t, L, mutate, a);
		if (mutate || !(genLiberty > 0.f))
			return;
		// Independent dice keep the next track's draw identical at every dose.
		core::Liberty dice(genLiberty, sliceRng ^ 0xC075u);
		const int n = engine.laneN(t), slices = engine.nSl(t);
		for (int k = 1; k < n; ++k) {
			if (!dice.roll(laneBeat(t, k) ? 0.18f : 0.62f))
				continue;
			auto& step = L[k];
			engine.lanePlace(t, step, dice.below(slices) * n / slices);  // (lot 29) its place, whatever the step before
			step.flags &= ~LF_CUT;
			if (dice.roll(0.45f))
				step.flags ^= dice.below(2) ? LF_REV : LF_STUT;
		}
	}
	void laneDrawBase(int t, LaneStep* L, bool mutate, float a) {
		const int n = engine.laneN(t), N = engine.nSl(t);
		if (!mutate && stepStyle >= 0 && breakgen::familyOf(stepStyle) >= 0) {
			styledDraw(t, L, a);
			return;
		}
		if (!mutate) {
			uint8_t o[kSlices];
			drawOrder(o, a);
			const int per = N / kSlices;  // slices an eighth
			for (int k = 0; k < kLaneSteps; k++) {
				if (k >= n) {
					L[k] = LaneStep{};
					continue;
				}
				LaneStep s;
				const int pos = k * N / n, g = pos / per, in = pos % per;
				int j = o[g] & 7;
				bool back = (o[g] & 8) != 0;
				// (lot 29) the step's own place in the eighth it takes (backwards: from its end)
				const int m = n % kSlices == 0 ? n / kSlices : 0, off = m ? k % m : 0;
				auto place = [&] {
					if (m)
						engine.lanePlace(t, s, j * m + (back ? m - 1 - off : off));
					else
						s.slice = static_cast<int8_t>(j * per + in);
				};
				if (j != g || back)
					place();
				if (back)
					s.flags |= LF_REV;
				if (k > 0 && sliceUni() < 0.15f * a)
					s.flags |= LF_STUT;
				if (k > 0 && sliceUni() < 0.08f * a)
					s.flags |= LF_HALF;
				if (!laneBeat(t, k) && sliceUni() < 0.12f * a)
					s.flags |= LF_CUT;
				if (sliceUni() < 0.12f * a)
					s.vol = volStore(t, 0.4f + 0.5f * sliceUni());
				if (sliceUni() < 0.1f * a)
					s.filt = filtStore(t, sliceUni() < 0.5f ? -0.3f - 0.4f * sliceUni() : 0.2f + 0.4f * sliceUni());
				if ((s.flags & LF_STUT) && s.slice < 0)
					place();  // a repeat of the slice it is in
				L[k] = s;
			}
			return;
		}
		int m = 1 + static_cast<int>(sliceUni() * (1.f + 2.f * a));
		for (int i = 0; i < m; i++) {
			int k = std::min(n - 1, static_cast<int>(sliceUni() * n));
			LaneStep& s = L[k];
			float r = sliceUni();
			if (r < 0.5f) {
				// (lot 29) any step of the lane, at its own place (one in N + 1: the loop as it is)
				const float u = sliceUni() * static_cast<float>(N + 1);
				if (u < 1.f) {
					s.slice = -1;
					s.part = 0;
				}
				else
					engine.lanePlace(t, s, std::min(n - 1, static_cast<int>((u - 1.f) / static_cast<float>(N) * static_cast<float>(n))));
			}
			else if (r < 0.75f) {
				static const uint8_t f[3] = {LF_REV, LF_HALF, LF_STUT};
				s.flags ^= f[std::min(2, static_cast<int>(sliceUni() * 3.f))];
			}
			else if (!laneBeat(t, k))
				s.flags ^= LF_CUT;
		}
	}
	/// (lot2012 recolte2) GEN in the style: a template of the genre's family
	/// (one of four, by the seed) on each sixteen steps of the lane; each
	/// block of sixteen may draw another as far as SL AMT; the family's spice
	/// (STUT, HALF, CUT, REV) and a few VOL accents as far as SL AMT.
	/// (lot2012 mesure2) Lane step `k` of track `t` begins a beat of its take's meter
	/// (a bar of the lane = laneN / bars steps: the meter's sixteenths or its eighths).
	/// 4/4: k % 4 == 0, as before.
	bool laneBeat(int t, int k) const {
		const int m = engine.track[t].take.meter, bs = engine.barSteps(t);
		if (bs == 16 || m == 0)
			return k % 4 == 0;
		const int per = engine.laneN(t) / std::max(1, engine.kb(pGrid(t)) ? engine.track[t].bars : 1);
		if (per == bs)
			return barmap::isBeat(m, k % per);
		if (per * 2 == bs)
			return barmap::isBeat(m, (k % per) * 2);
		return k % 4 == 0;
	}
	/// (lot2012 mesure2) The block of a template: a bar of the take's meter (16 in 4/4).
	/// Its step `j` reads the template's sixteenth of the same role (barmap::col44); the
	/// sixteenth `q` a template plays lands on the step of that role in the block.
	int laneBlock(int t) const {
		const int bs = engine.barSteps(t);
		if (bs == 16)
			return 16;
		const int per = engine.laneN(t) / std::max(1, engine.kb(pGrid(t)) ? engine.track[t].bars : 1);
		return per == bs ? bs : 16;
	}
	void styledDraw(int t, LaneStep* L, float a) {
		const int n = engine.laneN(t);
		const int fam = breakgen::familyOf(stepStyle);
		const uint8_t spice = breakgen::spiceOf(fam);
		breakgen::Cut cut[16];
		const int blk = laneBlock(t), mtr = blk == 16 ? 0 : engine.track[t].take.meter;  // (lot2012 mesure2)
		// (lot2012 styles3) A genre with figures of its own draws one, or two halves.
		const int own = breakgen::ownOf(stepStyle), nTpl = own >= 0 ? breakgen::kOwnTemplates : breakgen::kTemplates;
		int tpl = std::min(nTpl - 1, static_cast<int>(sliceUni() * nTpl));
		breakgen::Cut before;  // (lot 29) the step before in its block, and how many alike in a row
		int alike = 0;
		for (int k = 0; k < kLaneSteps; k++) {
			if (k >= n) {
				L[k] = LaneStep{};
				continue;
			}
			if (k % blk == 0) {
				if (k > 0 && sliceUni() < 0.5f * a)
					tpl = std::min(nTpl - 1, static_cast<int>(sliceUni() * nTpl));
				if (own >= 0) {
					const bool halves = sliceUni() < 0.5f;
					const int other = std::min(nTpl - 1, static_cast<int>(sliceUni() * nTpl));
					breakgen::parseOwn(own, tpl, halves ? other : tpl, cut);
				}
				else {  // (lot 29) the family's too: the first half of one, the second of another
					const bool halves = sliceUni() < 0.5f;
					const int other = std::min(nTpl - 1, static_cast<int>(sliceUni() * nTpl));
					breakgen::parseHalves(fam, tpl, halves ? other : tpl, cut);
				}
				// (lot 29) its answer: the last beat of the last bar (one bar in four else) says something else
				const bool last = k + blk >= n;
				if (sliceUni() < (last ? 0.35f + 0.65f * a : 0.25f * a))
					breakgen::answer(cut, static_cast<int>(sliceUni() * breakgen::kAnswers), spice);
				alike = 0;
				before = breakgen::Cut{};
			}
			const int col = mtr ? barmap::col44(mtr, k % blk) : k % 16;
			const breakgen::Cut c = col >= 0 ? cut[col] : breakgen::Cut{};
			LaneStep s;
			if (c.on) {
				if (c.q >= 0) {
					int j = c.q;
					if (mtr) {  // the step of the block whose role is that sixteenth's (else the same place in time)
						j = c.q * blk / 16;
						for (int x = 0; x < blk; x++)
							if (barmap::col44(mtr, x) == c.q) {
								j = x;
								break;
							}
					}
					const int at = (k / blk) * blk + j;  // that step of the same sixteen
					// (lot 29) "4h 4h": the half speed goes on through the second one
					alike = before.on && before.q == c.q && before.flags == c.flags && (c.flags & LF_HALF) ? alike + 1 : 0;
					engine.lanePlace(t, s, at, 2 * alike);
				}
				s.flags = c.flags;
			}
			before = c;
			if (!laneBeat(t, k) && sliceUni() < 0.18f * a) {
				if (s.slice < 0 && !(spice & LF_CUT))
					engine.lanePlace(t, s, k);
				s.flags ^= spice;
			}
			if (laneBeat(t, k) && sliceUni() < 0.1f * a)
				s.vol = volStore(t, 0.6f + 0.4f * sliceUni());
			L[k] = s;
		}
	}
	void clipCtlText(int c, char* out, size_t size) const {
		int t = sel();
		switch (c) {
			case CC_PAGE: std::snprintf(out, size, "%d-%d", barPage * 8 + 1, barPage * 8 + 8); break;
			case CC_LEN: std::snprintf(out, size, "%d bar", engine.track[t].bars); break;
			case CC_RETRO: std::snprintf(out, size, "%d bar", std::min(lengthFor(t), engine.ringBars())); break;
			case CC_DUB: std::snprintf(out, size, "%s", engine.dub.on ? "on" : "off"); break;
			case CC_SOURCE:  // (v10) an encoder's cell: 8 characters ("12 CANOPEE" was cut)
				sourceName(engine.sourceOf(t), out, size);
				if (size > 8)
					out[8] = 0;
				break;
			case CC_MON:  // (lot 0812H entree) "on 2X": Core hears the same IN on a channel too
				std::snprintf(out, size, "%s", kv(pG(G_MONITOR)) > 0.5f ? (inAlsoCore.load(std::memory_order_relaxed) > 0 ? "on 2X" : "on") : "off");
				break;
			case CC_SGEN: std::snprintf(out, size, "%s", engine.orderOn[t] ? "drawn" : "intact"); break;  // (r1)
			case CC_SAMT: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(sliceAmt * 100.f))); break;
			default:
				if (size)
					out[0] = 0;
				break;
		}
		if (size > 8)
			out[8] = 0;
	}
	/// HALF, REV and PLAY of the track an overdub writes: refused (startDub() refuses them too).
	bool dubHolds(int id) {
		if (!engine.dub.on)
			return false;
		const int t = engine.dub.track;
		if (id != pT(t, T_HALF) && id != pT(t, T_REV) && id != pOneShot(t))
			return false;
		guide.say("T%d: stop the overdub first", t + 1);
		return true;
	}
	/// A turn: 2 % of the travel a step (a tenth with `fine`), a switch one position.
	void turn(int id, int delta, bool fine) {
		if (isGrRef(id) && delta != 0) {  // (r1) GRAINS
			float& v = engine.grain[(id - kGrRef) / kGrStride][(id - kGrRef) % kGrStride];
			if (grainSwitch((id - kGrRef) % kGrStride))
				v = delta > 0 ? 1.f : 0.f;
			else
				v = clamp01(v + 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f));
			return;
		}
		if (id < 0 || id >= kParamCount || delta == 0 || dubHolds(id))
			return;
		const ParamDef& d = param(id);
		float v = kv(id);
		if (d.stepped)
			v = core::families::stepsValue(d.kind == core::DEV_SWITCH ? d.steps : nullptr, d.min, d.max, v, delta, fine);  // (familles)
		else
			v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		k(id) = v < d.min ? d.min : (v > d.max ? d.max : v);
		changed(id);
	}
	/// (29/12) What a hand on setting `id` of a track's shape needs to be heard (core::shape::Set::wake):
	/// a time of an envelope, its amount; the filter's, on a low-pass wide open, closes it half way.
	void shapeWakes(int id) {
		const int t = trackOf(id), i = shapeCtl(id);
		core::shape::Set s;
		for (int n : core::shape::kHitList)
			s.v[n] = kv(pShape(t, n));
		if (s.wake(i, false))
			for (int n : core::shape::kHitList)
				k(pShape(t, n)) = s.v[n];
		if (i <= core::shape::SH_FREL && s.v[core::shape::SH_FAMT] > 0.f && engine.ki(pFModel(t)) == 0 && std::fabs(kv(pT(t, T_FILTER))) < 0.02f)
			k(pT(t, T_FILTER)) = -0.5f;
	}
	/// After a knob moved (here or on the panel): what follows it.
	void changed(int id) {
		if (id >= pShape0 && id < kParamCount && kv(id) != param(id).def)
			shapeWakes(id);
		if (id == pG(G_RACKNRG))
			applyRack();
		if (id >= pStart(0) && id < pStart(0) + kTracks)
			engine.resync(trackOf(id));  // (2026-11-05) START: heard at once, crossfaded
		if (id >= pSlices(0) && id < pSlices(0) + kTracks) {
			// (2026-11-13, ultime) the slices move: the loop goes on in phase.
			int t = trackOf(id);
			engine.resync(t);
			if (engine.onsetsAsked(t) && !engine.track[t].take.empty() && !engine.onsetsOn(t))
				guide.say("T%d SLICES onsets: %s", t + 1,
				          !engine.onsetsReady(t) ? "listening..." : engine.rev(t) ? "equal (REV)" : "equal (LEN)");
			else  // (lot2012 recolte2) 16 / 32 / 64: past 8, Note's 64 pads are the selected track's slices
				guide.say("T%d SLICES %d%s", t + 1, engine.nSl(t), engine.nSl(t) > kSlices ? "  Note pads = slices" : "");
		}
		if (id >= pOneShot(0) && id < pOneShot(0) + kTracks) {
			// (2026-11-13, ultime) PLAY: the loop fades out (one-shot) or back in phase (loop).
			int t = trackOf(id);
			Track& tr = engine.track[t];
			if (engine.kb(id)) {
				engine.beginJump(t);
				if (tr.playing && !tr.take.empty() && tr.gain > 0.f)
					tr.xfLeft = tr.xfLen;
			}
			else
				engine.resync(t);
			tr.os = false;
		}
		if (id < kGlobalBase) {
			int t = id / T_COUNT, c = id % T_COUNT;
			if (c == T_HALF || c == T_REV)
				engine.resync(t);
			if (c == T_SOURCE) {
				char n[16];
				sourceName(engine.sourceOf(t), n, sizeof(n));
				if (engine.cap_.active && engine.cap_.track == t) {  // the capture goes on with the source it began with
					guide.say("T%d SOURCE %.8s: next capture", t + 1, n);
					return;
				}
				// (2026-11-05) The memory follows the Source of the selected track:
				// what it held of another source is gone, the display says so.
				if (t == sel() && engine.sourceOf(t) != engine.memSrc && engine.ringBars() > 0) {
					char was[16];
					sourceName(engine.memSrc, was, sizeof(was));
					guide.say("T%d %.8s: mem %.8s lost", t + 1, n, was);
				}
				else
					guide.say("T%d SOURCE: %s", t + 1, n);
			}
		}
	}
	/// (2026-11-05) Session's ENERGY (-1..+1): RACK NRG off = nothing; SWEEP =
	/// it moves the sweep from where the strip left it.
	void rackEnergy(float offset) {
		rackOffset = offset < -1.f ? -1.f : (offset > 1.f ? 1.f : offset);
		applyRack();
	}
	void applyRack() { engine.rackSweep = core::reachMode(engine.ki(pG(G_RACKNRG)), 0, 1) == 1 ? rackOffset : 0.f; }  // (lot 0812B) the rack's ALL

	// --- names --------------------------------------------------------------------
	void sourceName(int src, char* out, size_t size) const {
		if (src == kSrcMaster)
			std::snprintf(out, size, "MASTER");
		else if (src == kSrcMasterMinus)  // (2026-11-05) wave 3: the master without RECOLTE
			std::snprintf(out, size, "MST-REC");  // (corr2 surface, S14) 7: off the slot (was MAST-REC)
		else if (src >= kSrcBus1 && src < kSrcBus1 + kSrcBuses)  // (lot1512 resample, nuit) "BUS A"
			std::snprintf(out, size, "BUS %c", 'A' + (src - kSrcBus1));
		else if (trackSource(src) >= 0)  // (lot1512 resample) a track of RECOLTE: "T3 OUT"
			std::snprintf(out, size, "T%d OUT", trackSource(src) + 1);
		else if (src >= kSrcChIn1 && src < kSrcChFx1 + kSrcChs)  // (lot 1212 jointures) "CH3 IN", "CH3 FX"
			std::snprintf(out, size, "CH%d %s", (src - kSrcChIn1) % kSrcChs + 1, src >= kSrcChFx1 ? "FX" : "IN");
		else if (src == kSrcJacks) {
			// (lot 0812H entree) IN, with what comes in: "IN -12dB", "IN CLIP", "IN --"
			// (a cable, nothing on it), "IN none" (no cable in IN L).
			if (!engine.jacksCabled)
				std::snprintf(out, size, "IN none");
			else
				inputstrip::peakText(out, size, engine.jackLevel, engine.jackClip > 0);
		}
		else {
			const char* n = slotName[clampi(src - kSrcSlot1, 0, kSrcSlots - 1)];
			if (n[0])
				std::snprintf(out, size, "%d %s", src, n);
			else
				std::snprintf(out, size, "slot%d -", src);
		}
	}
	static void formatValue(const ParamDef& d, float v, char* out, size_t size) {
		float norm = d.max > d.min ? clamp01((v - d.min) / (d.max - d.min)) : 0.f;
		if (d.kind == core::DEV_SWITCH) {
			if (!core::deviceStepName(d.steps, static_cast<int>(std::lround(v - d.min)), out, size))
				std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
			return;
		}
		if (d.kind == core::DEV_NUMBER) {
			std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
			return;
		}
		// (corr surface, B4 / T9) a percent, as every machine (was a gauge "==   50")
		core::fmtValue(d.kind == core::DEV_BIPOLAR ? core::FMT_BIP : core::FMT_PCT, d.kind == core::DEV_BIPOLAR ? 2.f * norm - 1.f : norm, out, size);
	}
	/// (moteurs) A setting of GENES as text (the panel's editor too).
	static void geneText(int g, float v, char* out, size_t size) {
		if (g == GN_SPEED) {
			const double s = genes::speedOf(v);
			if (std::fabs(s) < 0.03)
				std::snprintf(out, size, "stop");
			else
				std::snprintf(out, size, "%s%+.0fst", s < 0.0 ? "<" : "", 12.0 * std::log2(std::fabs(s)));
		}
		else if (g == GN_SIZE && v <= 0.004f)
			std::snprintf(out, size, "whole");
		else if (g == GN_MORPH && v >= genes::kTouch && v <= genes::kFour)
			std::snprintf(out, size, "x%.1f", genes::overlapOf(v));
		else if (g == GN_MORPH)
			std::snprintf(out, size, v < genes::kTouch ? "gap %d%%" : "wild%d%%",
			              static_cast<int>(std::lround(100.f * (v < genes::kTouch ? 1.f - v / genes::kTouch : (v - genes::kFour) / (1.f - genes::kFour)))));
		else if (g == GN_SHIFT) {
			const int c = genes::shiftClock(v);
			const double x = genes::scanOf(v);
			if (c >= 0)
				std::snprintf(out, size, "%s", genes::kShiftNames[c]);
			else if (x == 0.0)
				std::snprintf(out, size, "freeze");
			else if (x > 0.0)
				std::snprintf(out, size, "x%.2f", x);
			else
				std::snprintf(out, size, "off");
		}
		else if (g == GN_WEAR)
			std::snprintf(out, size, v > 0.f ? "%d turns" : "new", static_cast<int>(std::lround(recolte::Wear::turnsOf(v))));
		else if (g == GN_ON)
			std::snprintf(out, size, "%s", v > 0.5f ? "on" : "off");
		else
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
	}
	void valueText(int id, char* out, size_t size) const {
		if (id < 0) {
			if (size)
				out[0] = 0;
			return;
		}
		if (isGrRef(id)) {  // (r1) GRAINS
			int tr = (id - kGrRef) / kGrStride, g = (id - kGrRef) % kGrStride;
			float v = engine.grain[tr][g];
			if (g >= GN_SPEED) {
				geneText(g, v, out, size);
				if (g == GN_ORG) {  // the splice it picks ("whole": the take, none marked)
					const int n = engine.spliceCount(tr), k = engine.spliceNow(tr);
					if (engine.markCount(tr) > 0)
						std::snprintf(out, size, "%d/%d", k + 1, n);
					else if (k > 0)
						std::snprintf(out, size, "sl%d/%d", k, n - 1);
					else
						std::snprintf(out, size, "whole");
				}
				return;
			}
			if (grainSwitch(g))
				std::snprintf(out, size, "%s", v > 0.5f ? "on" : "off");
			else if (g == GR_SIZE)
				std::snprintf(out, size, "%d ms", static_cast<int>(std::lround(grainSizeSeconds(v) * 1000.f)));
			else if (g == GR_DENS)
				std::snprintf(out, size, "%.1f/s", static_cast<double>(grainDensityHz(v)));
			else if (g >= GR_CRUSH && v <= 0.f)  // (lot 0812H) a deformation at 0
				std::snprintf(out, size, "off");
			else
				std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
			return;
		}
		if (isInsMod(id)) {  // (ultime v2) a main setting of a track's insert (LIVE): "72%", "--" when not chosen
			int tr, n, fx, kk;
			if (insModParts(id, tr, n, fx, kk))
				core::insertValueText(fx, kk, engine.trackIns[tr].s.p[fx][kk], out, size);
			else
				std::snprintf(out, size, "--");
			return;
		}
		if (id == kMarkCtl) {  // (moteurs)
			const int n = capturing(sel()) ? engine.ringMarks : engine.markCount(sel());
			std::snprintf(out, size, n == 1 ? "%d cut" : "%d cuts", n);
			return;
		}
		if (isFileCtl(id)) {  // (2026-12-11, long WAV)
			fileCtlText(sel(), id - kFileCtl, out, size);
			return;
		}
		if (id == kStyleCtl) {  // (lot2012 recolte2)
			std::snprintf(out, size, "%s", stepStyle >= 0 ? core::rackgen::genreName(stepStyle) : "OWN");
			return;
		}
		if (id == kVelCtl) {  // (lot 29)
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(engine.velVol * 100.f)));
			return;
		}
		if (isDuckCtl(id)) {  // (lot1512 liste)
			if (id == kDuckCtl + DK_DEPTH)
				std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(ducker.depth * 100.f)));
			else
				std::snprintf(out, size, "%dms", static_cast<int>(std::lround(duckReleaseSeconds(ducker.rel) * 1000.f)));
			return;
		}
		if (id >= pPitch(0) && id < pPitch(0) + kTracks && engine.inKeeps(id - pPitch(0))) {  // (corr flux F9) an IN take, the tempo moved
			std::snprintf(out, size, "keeps IN");
			return;
		}
		if (id >= kInsertCtl) {  // (2026-11-13, ultime) the track's insert
			char name[16];
			int sub = insertSub();
			core::insertColumn(engine.trackIns[sel()].s, sub < 0 ? 0 : sub, id - kInsertCtl, name, sizeof(name), out, size, false);
			if (size > 8)
				out[8] = 0;
			return;
		}
		if (id >= kLfoCtl) {  // (2026-11-13, ultime) the LFO of MOD
			routeLfo.knobText(id - kLfoCtl, out, size);
			return;
		}
		if (id >= kChainCtl && id < kChainCtl + CH_COUNT) {
			chainCtlText(id - kChainCtl, out, size);
			return;
		}
		if (id >= kClipCtl) {
			clipCtlText(id - kClipCtl, out, size);
			return;
		}
		if (id < kGlobalBase && id % T_COUNT == T_SOURCE) {
			sourceName(engine.sourceOf(id / T_COUNT), out, size);
			if (size > 8)
				out[8] = 0;
			return;
		}
		if (id >= pShape0 && id < kParamCount) {  // (29/12)
			pushshape::value(shapeCtl(id), kv(id), out, size);
			return;
		}
		if (id >= pKeep(0) && id < pKeep(0) + kTracks) {  // (2026-11-05) KEEP: what a pass keeps
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(kv(id) * 100.f)));
			return;
		}
		if (id < kGlobalBase && id % T_COUNT == T_FILTER) {
			float v = kv(id);
			if (engine.ki(pFModel(id / T_COUNT)) != 0) {  // (lot2012 filtres3) a MODEL: the knob is its cutoff
				float hz = 20.f * std::exp2((v + 1.f) * 5.1f);
				if (hz < 1000.f)
					std::snprintf(out, size, "%dHz", static_cast<int>(std::lround(hz)));
				else
					std::snprintf(out, size, "%.1fkHz", static_cast<double>(hz * 0.001f));
				return;
			}
			if (std::fabs(v) < 0.02f)
				std::snprintf(out, size, "open");
			else
				std::snprintf(out, size, "%s %2d", v < 0.f ? "LP" : "HP", static_cast<int>(std::lround(std::fabs(v) * 99.f)));
			return;
		}
		formatValue(param(id), kv(id), out, size);
	}
	const char* nameOf(int id) const {
		if (isGrRef(id))  // (r1)
			return kGrNames[(id - kGrRef) % kGrStride];
		if (isInsMod(id)) {  // (ultime v2) a main setting of a track's insert
			int tr, n, fx, kk;
			return insModParts(id, tr, n, fx, kk) ? core::insertSpec(fx).p[kk].name : "insert";
		}
		if (id == kMarkCtl)  // (moteurs)
			return "Splice";
		if (isFileCtl(id))  // (2026-12-11, long WAV)
			return kFileCtlNames[id - kFileCtl];
		if (isDuckCtl(id))  // (lot1512 liste)
			return kDuckCtlNames[id - kDuckCtl];
		if (id == kStyleCtl)  // (lot2012 recolte2)
			return "Style";
		if (id == kVelCtl)  // (lot 29)
			return "Vel>Vol";
		if (id >= kInsertCtl) {  // (2026-11-13, ultime)
			int sub = insertSub();
			return core::insertNameOf(engine.trackIns[sel()].s, sub < 0 ? 0 : sub, id - kInsertCtl, false);
		}
		if (id >= kLfoCtl)
			return core::ModLfo::knobLabel(id - kLfoCtl);
		return id >= kChainCtl && id < kChainCtl + CH_COUNT ? kChainCtlNames[id - kChainCtl]
		       : id >= kClipCtl                            ? kClipCtlNames[id - kClipCtl]
		       : id >= 0                                   ? param(id).shortName
		                                                   : "";
	}

	// --- undo: sixteen levels, Shift + Undo = redo -----------------------------------------
	void capture(State& s) const {
		std::memcpy(s.knob, engine.knob, sizeof(s.knob));
		for (int t = 0; t < kTracks; t++) {
			s.take[t] = engine.track[t].take;
			s.bars[t] = engine.track[t].bars;
			s.playing[t] = engine.goingOn(t) || (engine.track[t].playing && engine.track[t].queuedStop);  // (v2) fading out: stopped
			s.solo[t] = engine.solo[t];
		}
		for (int i = 0; i < kScenes; i++) {  // (lot2012 epine2) the steps by their block
			SceneKept& k = s.scene[i];
			const Scene& sc = scene[i];
			k.used = sc.used;
			k.play = sc.play;
			k.mute = sc.mute;
			k.laneMask = sc.laneMask;
			k.knobs = sc.knobs;
			std::memcpy(k.knob, sc.knob, sizeof(k.knob));
			std::memcpy(k.grain, sc.grain, sizeof(k.grain));
			k.block = laneBlockFor(i, s);
		}
		s.current = current;
		s.chain.copyFrom(sceneChain);
		s.live = liveSet.a;
		s.mod = mod.a;
		for (int t = 0; t < kTracks; t++)
			s.ins[t] = engine.trackIns[t].s;
		s.lfo = routeLfo.pack();
		std::memcpy(s.order, engine.sliceOrder, sizeof(s.order));  // (r1)
		std::memcpy(s.orderOn, engine.orderOn, sizeof(s.orderOn));
		std::memcpy(s.grain, engine.grain, sizeof(s.grain));
		s.sliceAmt = sliceAmt;  // (v10)
		std::memcpy(s.laneVary, engine.laneVary, sizeof(s.laneVary));
		for (int t = 0; t < kTracks; t++)  // (lot 0812F recolte)
			for (int k = 0; k < kLaneSteps; k++)
				s.lane[t][k] = engine.lane[t][k];
		s.duckDepth = ducker.depth;  // (lot1512 liste)
		s.duckRel = ducker.rel;
		s.stepStyle = stepStyle;  // (lot2012 epine2)
		s.velVol = engine.velVol;  // (lot 29)
	}
	int lostAudio = 0;
	void apply(const State& s) {
		std::memcpy(engine.knob, s.knob, sizeof(s.knob));
		lostAudio = 0;
		for (int t = 0; t < kTracks; t++) {
			Track& tr = engine.track[t];
			if (!engine.restoreTake(t, s.take[t]))
				lostAudio++;
			tr.bars = s.bars[t];
			engine.solo[t] = s.solo[t];
			bool play = s.playing[t] && !tr.take.empty();
			if (play != engine.goingOn(t))  // (v2) a fade going out counts as stopped
				engine.askPlay(t, play, true, false);  // (v2) a state put back: no fade
			engine.resync(t);
		}
		for (int i = 0; i < kScenes; i++) {  // (lot2012 epine2) the steps from their block
			const SceneKept& k = s.scene[i];
			Scene& sc = scene[i];
			sc.used = k.used;
			sc.play = k.play;
			sc.mute = k.mute;
			sc.laneMask = k.laneMask;
			sc.knobs = k.knobs;
			std::memcpy(sc.knob, k.knob, sizeof(k.knob));
			std::memcpy(sc.grain, k.grain, sizeof(k.grain));
			const int16_t b = k.block >= 0 && k.block < kLaneBlocks ? k.block : 0;
			std::memcpy(sc.lane, lanePool[b].lane, sizeof(sc.lane));
			liveBlock[i] = b;
		}
		current = s.current;
		sceneChain.copyFrom(s.chain);
		liveSet.a = s.live;
		mod.a = s.mod;
		for (int t = 0; t < kTracks; t++)
			engine.trackIns[t].s = s.ins[t];
		routeLfo.unpack(s.lfo);
		std::memcpy(engine.sliceOrder, s.order, sizeof(s.order));  // (r1)
		std::memcpy(engine.orderOn, s.orderOn, sizeof(s.orderOn));
		std::memcpy(engine.grain, s.grain, sizeof(s.grain));
		sliceAmt = s.sliceAmt;  // (v10)
		std::memcpy(engine.laneVary, s.laneVary, sizeof(s.laneVary));  // before laneChanged()
		for (int t = 0; t < kTracks; t++) {  // (lot 0812F recolte)
			for (int k = 0; k < kLaneSteps; k++)
				engine.lane[t][k] = s.lane[t][k];
			engine.laneChanged(t);
		}
		ducker.depth = s.duckDepth;  // (lot1512 liste)
		ducker.rel = s.duckRel;
		stepStyle = s.stepStyle;  // (lot2012 epine2)
		engine.velVol = s.velVol;  // (lot 29)
		queued = -1;
		applyRack();
	}
	void keep(const char* fmt, int n) {
		if (State* s = undo.keep(fmt, n))
			capture(*s);
	}
	void keep(const char* fmt, const char* tag) {  // (patterns32) "scene B3 stored"
		if (State* s = undo.keep(fmt, tag))
			capture(*s);
	}
	void keepGesture(int id, const char* what) {
		if (State* s = undo.keepGesture(id, "%s", what))
			capture(*s);
	}
	/// (corrjeu M11, corrmod M18) INIT (Delete held + Browse): the track chosen keeps its take,
	/// its steps, its slices, its source, its level and its mute; pan, filter, speed, reverse,
	/// start, pitch, sends, GRAINS and insert as new, their links gone. One entry of Undo.
	void startAgain() {
		for (int t = 0; t < kTracks; t++) slicePend[t] = 0;
		keep("Start again", 0);
		for (int i = 0; i < kParamCount; i++)
			if (i != pG(G_MASTER)) k(i) = param(i).def;
		for (int t = 0; t < kTracks; t++) {
			engine.solo[t] = false;
			engine.askPlay(t, false, true);
			engine.laneClear(t);
			for (int g = 0; g < GR_EVERY; g++) engine.grain[t][g] = grainDefault(g);
			engine.trackIns[t].s.clear();
		}
		queued = -1;
		if (current >= 0) {
			scene[current].play = scene[current].mute = 0;
			sceneLanesOut(scene[current]);
		}
	}
	void soundInit() {
		const int t = sel();
		keep("track %d INIT", t + 1);
		const int ids[] = {pT(t, T_PAN), pT(t, T_FILTER), pT(t, T_RESO), pT(t, T_HALF), pT(t, T_REV), pStart(t), pPitch(t),
		                   pTranspose(t), pSendA(t), pSendB(t), pSendC(t), pSendD(t), pFModel(t)};
		for (int id : ids)
			k(id) = param(id).def;
		k(pFEnv(t)) = 0.f;
		for (int id = pShape0 + t; id < kParamCount; id += kTracks)  // (29/12)
			k(id) = param(id).def;
		for (int g = 0; g < GR_EVERY; g++)
			engine.grain[t][g] = grainDefault(g);
		engine.trackIns[t].s.clear();
		const int left = mod.initModsOf(modTable(), [&](const core::ModTarget& m) {
			for (int id : ids)
				if (m.ref == id)
					return true;
			if (m.ref >= pFEnv0 && m.ref < kParamCount && trackOf(m.ref) == t)  // (29/12)
				return true;
			return (isGrRef(m.ref) && (m.ref - kGrRef) / kGrStride == t) || (isInsMod(m.ref) && (m.ref - kInsModRef) / kInsModStride == t);
		});
		char what[12], msg[48];
		std::snprintf(what, sizeof(what), "track %d", t + 1);
		core::ModIn::initText(msg, sizeof(msg), what, left);
		guide.say("%s", msg);
	}
	void undoPress(bool redo = false) {
		if (engine.dub.on) {
			engine.dropDub();
			guide.say("UNDO: pass dropped, dub stopped");
			return;
		}
		if (engine.cap_.armed || engine.cap_.active) {
			engine.cancelCapture();
			guide.say("UNDO: the capture is cancelled");
			return;
		}
		// (lot2012 retourC) Undo while a SL GEN / the steps' GEN waits for the bar:
		// that one goes, nothing else (as BRUME, FORET).
		if (!redo && slicePending()) {
			for (int t = 0; t < kTracks; t++)
				slicePend[t] = 0;
			guide.say("WAITING CANCELLED");
			return;
		}
		char msg[64];
		capture(scratch);
		bool ok = redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg));
		if (ok) {
			apply(scratch);
			if (lostAudio)
				std::snprintf(msg + std::min<size_t>(std::strlen(msg), 40), sizeof(msg) - std::min<size_t>(std::strlen(msg), 40), " (audio lost)");
		}
		guide.say("%s", msg);
	}

	// --- the gestures of the loops ----------------------------------------------------------
	/// The track New and Record act on: the one whose button or pad is held, else the selected one.
	int target() const {
		if (lowerHeld >= 0)
			return lowerHeld;
		if ((mode == MODE_NOTE || mode == MODE_CLIP) && !stepsOpen() && !fineNote())  // (lot 0812F recolte) a step pad is no track; (lot2012 recolte2) nor a fine slice
			for (int i = 0; i < push::kPadCount; i++)
				if (padHeld[i])
					return i % push::kPadCols;
		return sel();
	}
	/// The bars of a capture into `t`: Core's Fixed Length when set, else the track's own.
	int lengthFor(int t) const {
		int b = fixedBars > 0 ? fixedBars : engine.track[t].bars;
		return clampi(b, 1, kMaxBars);
	}
	void select(int t) {
		engine.selected = clampi(t, 0, kTracks - 1);
		char n[16];
		sourceName(engine.sourceOf(engine.selected), n, sizeof(n));
		// (2026-11-05) The memory stays on its source: said when it is another.
		if (engine.sourceOf(engine.selected) != engine.memSrc) {
			char m[16];
			sourceName(engine.memSrc, m, sizeof(m));
			guide.say("T%d %.8s  RETRO=mem %.8s", engine.selected + 1, n, m);
		}
		else
			guide.say("T%d  %s", engine.selected + 1, n);
	}
	/// (2026-11-05) A track's button (or pad) pressed in Note or Track: the
	/// selection, without the words when nothing needs saying.
	void pick(int t) {
		t = clampi(t, 0, kTracks - 1);
		if (engine.sourceOf(t) != engine.memSrc && t != sel())
			select(t);
		else
			engine.selected = t;
	}
	/// (2026-11-05) A capture or a RETRO from MASTER while RECOLTE plays: its
	/// own loops are in Push Core's master, so in the take. Said, not hidden.
	bool selfInMaster(int src, int t) const {
		if (src != kSrcMaster)
			return false;
		for (int i = 0; i < kTracks; i++)
			if (i != t && engine.track[i].playing && !engine.track[i].take.empty() && engine.audible(i) && !engine.separate[i])
				return true;
		return false;
	}
	void sayRefusal(int r, const char* what, int t) {
		switch (r) {
			case recolte::Engine::R_STOPPED: guide.say("%.8s: press Play (bars)", what); break;
			case recolte::Engine::R_BUSY: guide.say("%.8s: one at a time (Undo)", what); break;
			case recolte::Engine::R_TOO_LONG: guide.say("%.8s: %d bar %dBPM max %d", what, lengthFor(t), static_cast<int>(engine.bpm), engine.barsThatFit()); break;
			case recolte::Engine::R_EMPTY: guide.say("%s: T%d is empty", what, t + 1); break;
			case recolte::Engine::R_MASTER: guide.say("%.8s: not MASTER (self-dub)", what); break;
			case recolte::Engine::R_MODES: guide.say("%.8s: HALF/REV off first", what); break;
			case recolte::Engine::R_NOTHING: guide.say("%.8s: nothing in memory", what); break;
			case recolte::Engine::R_SELF: guide.say("%.8s: not its own out", what); break;  // (lot1512 resample)
			default: break;
		}
	}
	/// New: a capture from the next bar (again: cancelled).
	void capturePress(int t) {
		if ((engine.cap_.armed || engine.cap_.active) && engine.cap_.track == t) {
			engine.cancelCapture();
			guide.say("REC T%d: cancelled", t + 1);
			return;
		}
		int bars = lengthFor(t);
		int r = engine.armCapture(t, bars);
		if (r) {
			sayRefusal(r, "REC", t);
			return;
		}
		// The take changes on the last bar line; the entry keeps the one before.
		keep("capture T%d", t + 1);
		char n[16];
		sourceName(engine.sourceOf(t), n, sizeof(n));
		if (selfInMaster(engine.sourceOf(t), t))  // (2026-11-05) its own loops are in the master
			guide.say("REC T%d %dbar: RECOLTE in MASTER", t + 1, bars);
		else
			guide.say("REC T%d %dbar %.8s next bar", t + 1, bars, n);
	}
	void retroPress(int t) {
		if (t != sel())
			select(t);
		int bars = lengthFor(t);
		if (!engine.busy())
			keep("retro T%d", t + 1);
		int got = 0;
		int memWas = engine.ringSrc;
		bool self = selfInMaster(memWas, t);
		int r = engine.retro(t, bars, got);
		if (r) {
			sayRefusal(r, "RETRO", t);
			return;
		}
		// (2026-11-05) The memory, whatever the track's own source: said when
		// it is another (the track keeps its Source for its next capture).
		char m[16];
		sourceName(memWas, m, sizeof(m));
		if (memWas != engine.sourceOf(t))
			guide.say("RETRO T%d: %dbar of %.8s (mem)", t + 1, got, m);
		else if (self)
			guide.say("RETRO T%d %dbar: RECOLTE in MASTER", t + 1, got);
		else if (got < bars)
			guide.say("RETRO T%d: only %dbar in memory", t + 1, got);
		else
			guide.say("RETRO T%d: the last %d bar%s", t + 1, got, got > 1 ? "s" : "");
	}
	/// Record: overdub on a loop, a capture on an empty track; again = stop.
	void recordPress(int t) {
		if (engine.cap_.armed || engine.cap_.active) {
			capturePress(engine.cap_.track);
			return;
		}
		if (engine.dub.on) {
			// (v6, R6) the input goes out now (in 4 ms), the pass ends at the loop's end.
			int dt = engine.dub.track + 1;
			bool waited = engine.dub.waiting;
			engine.stopDub();
			if (waited)
				guide.say("DUB T%d: let go", dt);
			else
				guide.say("DUB T%d: input off, pass ends", dt);
			return;
		}
		if (engine.track[t].take.empty()) {
			capturePress(t);
			return;
		}
		int r = engine.startDub(t);
		if (r) {
			sayRefusal(r, "DUB", t);
			return;
		}
		guide.say("DUB T%d: from next bar Rec=end", t + 1);  // (v6, R5) armed, starts on the bar line
	}
	/// (lot1512 resample) Record held + lower button n: TAKE what the machine of
	/// slot n (the upper row's button n; Shift: 9-16) plays, without a cable:
	/// what Record armed is let go, the track (the one Record acted on when it
	/// is empty, else the first empty one, else that one) takes the slot as its
	/// Source and captures LEN bars from the next bar line. Undo = before.
	void takeSlot(int slot) {
		slot = clampi(slot, 0, kSrcSlots - 1);
		int t = clampi(recTrack, 0, kTracks - 1);
		if ((engine.cap_.armed || engine.cap_.active) && engine.cap_.track == t)
			engine.cancelCapture();  // what Record armed on an empty track
		if (engine.dub.on && engine.dub.waiting)
			engine.dropDub();  // what Record armed on a loop
		if (!engine.track[t].take.empty())
			for (int u = 0; u < kTracks; u++)
				if (engine.track[u].take.empty()) {
					t = u;
					break;
				}
		const int src = kSrcSlot1 + slot;
		const int id = pT(t, T_SOURCE);
		keep("take into T%d", t + 1);
		k(id) = static_cast<float>(src);
		changed(id);
		engine.selected = t;
		const int bars = lengthFor(t);
		int r = engine.armCapture(t, bars);
		if (r) {
			sayRefusal(r, "TAKE", t);
			return;
		}
		const char* n = slotName[slot];
		if (n[0])
			guide.say("TAKE %.8s>T%d %dbar", n, t + 1, bars);
		else
			guide.say("TAKE slot%d>T%d %dbar", slot + 1, t + 1, bars);
	}
	void clearTrack(int t) {
		if (engine.track[t].take.empty() && !(engine.cap_.track == t))
			return;
		if (engine.dub.on && engine.dub.track != t) {
			// (v6, R1) the dub writes the spare that Delete would use: one at a time.
			guide.say("DUB T%d on: Delete after", engine.dub.track + 1);
			return;
		}
		keep("T%d cleared", t + 1);
		engine.clear(t);
		missing &= ~(1 << t);
		guide.say("T%d: cleared (Undo = back)", t + 1);
	}
	/// (2026-11-05) Delete + a track's button or pad: a loop goes only on a
	/// second press within a second ("DELETE LOOP 3? again"); an empty track
	/// that waits for its capture is let go at once (nothing to lose).
	static constexpr float kClearSeconds = 1.f;
	void askClear(int t) {
		t = clampi(t, 0, kTracks - 1);
		if (engine.track[t].take.empty()) {
			clearAsked = -1;
			if (capturing(t))
				clearTrack(t);
			else
				guide.say("T%d is empty", t + 1);
			return;
		}
		if (clearAsked == t && clearLeft > 0.f) {
			clearAsked = -1;
			clearTrack(t);
			return;
		}
		clearAsked = t;
		clearLeft = kClearSeconds;
		guide.say("DELETE LOOP %d? again", t + 1);
	}
	// (2026-11-05) wave 3: A SLICE FOR FORET (core/SliceShelf.hpp). A slice
	// held (a pad of Note) + Duplicate: that slice of the take, as recorded
	// (not stretched, nor HALF, nor REVERSE), copied a block a sample into the
	// shelf's buffer; the panels write it as a WAV file, FORET's REC 1. Nothing
	// of RECOLTE changes (no entry of Undo).
	struct SliceJob {
		int track = -1, slice = 0;
		uint32_t gen = 0;
		int from = 0, len = 0, pos = 0;  // frames of the take
		int16_t* dst = nullptr;
	} sliceJob;
	static constexpr int kSliceBlock = 2048;  // frames copied a sample
	/// Duplicate pressed: the slice whose pad is held (Note), if any.
	bool anyPadHeld() const {
		for (int i = 0; i < push::kPadCount; i++)
			if (padHeld[i])
				return true;
		return false;
	}
	void sliceCopyHeld() {
		if (mode != MODE_NOTE || devPage != 0)
			return;
		for (int i = 0; i < push::kPadCount; i++)
			if (padHeld[i]) {
				int t = 0, k = 0;  // (lot2012 recolte2) past 8 SLICES: the selected track's
				padSlice(i / push::kPadCols, i % push::kPadCols, t, k);
				if (shift)  // (sons2, breaks) Shift: the whole loop as a break (was: the eight slices, now the panel's menu)
					breakCopy(t);
				else if (k >= 0)
					sliceCopy(t, k);
				return;
			}
	}
	void sliceCopy(int t, int k) {
		t = clampi(t, 0, kTracks - 1);
		k = clampi(k, 0, engine.nSl(t) - 1);
		const Track& tr = engine.track[t];
		if (tr.take.empty() || tr.copying) {
			guide.say("SLICE: T%d holds no loop", t + 1);
			return;
		}
		core::SliceShelf& shelf = core::SliceShelf::get();
		if (sliceJob.track >= 0 || shelf.busy()) {
			guide.say("SLICE: the last is still coming");
			return;
		}
		int16_t* dst = shelf.begin();
		if (!dst) {
			guide.say("SLICE: no room for it");
			return;
		}
		sliceJob.track = t;
		sliceJob.slice = k;
		sliceJob.gen = tr.take.gen;
		// (2026-11-13, ultime) the edges of SLICES (eighths, or onsets).
		int from = 0, end = 0;
		engine.sliceSpan(t, k, from, end);
		sliceJob.from = from;
		sliceJob.len = std::max(1, std::min(end - sliceJob.from, shelf.capFrames));
		sliceJob.pos = 0;
		sliceJob.dst = dst;
		if (allLeft == 0)
			guide.say("SLICE T%d:%d > FORET: REC 1", t + 1, k + 1);
	}
	// (sons2, breaks) A BREAK FOR FORET (Shift + a slice held + Duplicate; the
	// panel's menu): the whole take as recorded, its hits as the file's cue
	// points ("REC ... T3-BRK2": two bars). On FORET, Duplicate + Browse puts it
	// on a track: one slice a hit, SLICE (the NOTE of a step) picks one; an
	// empty track gets the break as it was played. The take must have been
	// listened to (its hits known: 30 ms after a capture).
	void breakCopy(int t) {
		t = clampi(t, 0, kTracks - 1);
		const Track& tr = engine.track[t];
		if (tr.take.empty() || tr.copying) {
			guide.say("BREAK: T%d holds no loop", t + 1);
			return;
		}
		if (!engine.onsetsReady(t)) {
			guide.say("BREAK: T%d still listening, again", t + 1);
			return;
		}
		core::SliceShelf& shelf = core::SliceShelf::get();
		if (sliceJob.track >= 0 || allLeft > 0 || shelf.busy()) {
			guide.say("BREAK: a copy is on its way");
			return;
		}
		int16_t* dst = shelf.begin();
		if (!dst) {
			guide.say("BREAK: no room for it");
			return;
		}
		sliceJob.track = t;
		sliceJob.slice = -1;
		sliceJob.gen = tr.take.gen;
		sliceJob.from = 0;
		sliceJob.len = std::max(1, std::min(tr.take.frames, shelf.capFrames));
		sliceJob.pos = 0;
		sliceJob.dst = dst;
		int marks[core::SliceShelf::kMarksMax];
		int n = 0;
		for (int k = 0; k < engine.hitCount[t] && n < core::SliceShelf::kMarksMax; k++)
			if (engine.hitAt[t][k] < sliceJob.len)
				marks[n++] = engine.hitAt[t][k];
		shelf.setMarks(marks, n);
		guide.say("T%d %d slices > FORET Dupl+Browse", t + 1, n);
	}
	// (2026-11-13, ultime) THE EIGHT SLICES AT ONCE (the panel's menu; Shift +
	// a slice held + Duplicate): eight jobs, one after the other on the shelf,
	// slice 8 first, so that the newest, REC 1, is slice 1 ... REC 8 slice 8.
	int allTrack = -1, allLeft = 0;
	uint32_t allGen = 0;
	void sliceCopyAll(int t) {
		t = clampi(t, 0, kTracks - 1);
		const Track& tr = engine.track[t];
		if (tr.take.empty() || tr.copying) {
			guide.say("SLICES: T%d holds no loop", t + 1);
			return;
		}
		if (sliceJob.track >= 0 || allLeft > 0 || core::SliceShelf::get().busy()) {
			guide.say("SLICES: a copy is on its way");
			return;
		}
		allTrack = t;
		allGen = tr.take.gen;
		allLeft = kSlices;
		guide.say("SLICES T%d > FORET: REC 1-8", t + 1);
	}
	/// The next of the eight, when the shelf is free (each sample, from poll()).
	void sliceAllRun() {
		if (allLeft <= 0 || sliceJob.track >= 0 || core::SliceShelf::get().busy())
			return;
		if (engine.track[allTrack].take.gen != allGen) {
			allLeft = 0;
			guide.say("SLICES: the loop changed, again");
			return;
		}
		int k = allLeft - 1;
		sliceCopy(allTrack, k);
		if (sliceJob.track >= 0)
			allLeft--;
		else
			allLeft = 0;  // refused (said by sliceCopy)
		if (allLeft == 0 && sliceJob.track >= 0)
			guide.say("SLICES T%d: 8 on their way", allTrack + 1);
	}
	/// A block of the slice on its way (each sample, from poll()).
	void sliceRun() {
		if (sliceJob.track < 0)
			return;
		core::SliceShelf& shelf = core::SliceShelf::get();
		const Track& tr = engine.track[sliceJob.track];
		int cap = engine.cap;
		if (tr.take.gen != sliceJob.gen || cap <= 0 || tr.buf < 0 || tr.buf >= recolte::kBuffers) {
			shelf.abort();  // the loop changed under it (a pass ended, a clear): nothing
			guide.say("SLICE: loop changed, copy again");
			sliceJob = SliceJob();
			return;
		}
		const std::vector<int16_t>& b = engine.buffer[tr.buf];
		int n = std::min(kSliceBlock, sliceJob.len - sliceJob.pos);
		for (int i = 0; i < n; i++) {
			size_t a = static_cast<size_t>((tr.take.start + sliceJob.from + sliceJob.pos + i) % engine.wrapOf(tr.take)) * 2;
			size_t d = static_cast<size_t>(sliceJob.pos + i) * 2;
			if (a + 1 < b.size()) {
				sliceJob.dst[d] = b[a];
				sliceJob.dst[d + 1] = b[a + 1];
			}
			else
				sliceJob.dst[d] = sliceJob.dst[d + 1] = 0;
		}
		sliceJob.pos += n;
		if (sliceJob.pos >= sliceJob.len) {
			char what[16];
			if (sliceJob.slice < 0)  // (sons2, breaks) a break: its bars in its name
				std::snprintf(what, sizeof(what), "T%d-BRK%d", sliceJob.track + 1, std::max(1, tr.take.recBars));
			else
				std::snprintf(what, sizeof(what), "T%d-S%d", sliceJob.track + 1, sliceJob.slice + 1);
			// (lot1512 liste, 23) A file's take plays at Core's tempo by its speed (bpm / its
			// BPM): the slice is written at the rate that gives that speed, so that FORET
			// plays it at the patch's tempo (as RECOLTE does: the pitch goes with it). A
			// capture, RAW, a file of no known BPM: its own rate, as before.
			const float speed = static_cast<float>(engine.fileSpeed(sliceJob.track));
			const bool sped = speed > 0.25f && speed < 4.f;
			if (sped && sliceStretch)  // (lot1512 liste, 23) STRETCH: its own rate, its length to the tempo
				shelf.stretch = 1.f / speed;
			shelf.finish(sliceJob.len, tr.take.recRate * (sped && !sliceStretch ? speed : 1.f), what);
			sliceJob = SliceJob();
		}
	}

	void duplicateTo(int dst) {
		int src = sel();
		if (dst == src)
			return;
		if (engine.track[src].take.empty()) {
			guide.say("DUPLICATE: T%d is empty", src + 1);
			return;
		}
		keep("T%d copied", dst + 1);
		int r = engine.duplicate(src, dst);
		if (r)
			sayRefusal(r, "DUPLICATE", src);
		else
			guide.say("T%d: a copy of T%d", dst + 1, src + 1);
	}
	void togglePlay(int t, bool now) {
		Track& tr = engine.track[t];
		if (tr.take.empty()) {
			guide.say("T%d is empty: New = capture", t + 1);
			return;
		}
		bool goingOn = engine.goingOn(t);  // (v2) a track fading out is going off
		bool on = !goingOn;
		bool back = on && tr.fadingOut;
		engine.askPlay(t, on, now);
		if (engine.fadeOn(t) && engine.running) {  // (v2) FADE: said with its length
			char len[16];
			core::deviceStepName(kFadeSteps, engine.ki(pFade(t)), len, sizeof(len));
			guide.say("T%d: fade %s %s%s", t + 1, on ? "in" : "out", len, back || now ? "" : " on bar");
		}
		else
			guide.say("T%d: %s%s", t + 1, on ? "play" : "stop", engine.running && !now ? " on the bar" : "");
	}
	/// (2026-12-11, long WAV) The lengths LEN steps through for track `t`:
	/// every bar from 1 to 16 ((lot 1212, longueurs) 1, 2, 4, 8, 16 before: the
	/// owner wants no steps; Shift + LEN jumps to the next power of two), and a
	/// file's whole bars past 16 (37: its full loop).
	static constexpr int kChoicesMax = kMaxBars + 1;
	int barChoices(int t, int* out) const {
		int n = 0;
		for (int c = 1; c <= kMaxBars; c++)
			out[n++] = c;
		int rb = engine.track[t].take.isFile() ? engine.track[t].take.recBars : 0;
		if (rb > kMaxBars)
			out[n++] = rb;
		return n;
	}
	/// The index of the first choice at or above `bars` (the last one past them all).
	static int choiceAt(const int* c, int n, int bars) {
		int i = 0;
		while (i < n - 1 && c[i] < bars)
			i++;
		return i;
	}
	/// Fixed Length + a pad of Clip: track `t` lasts up to that bar, the
	/// nearest length it has above (every bar to 16, lot 1212).
	void setBarsTo(int t, int bars) {
		const Track& tr = engine.track[t];
		int c[kChoicesMax];
		int n = barChoices(t, c);
		int want = choiceAt(c, n, bars), at = choiceAt(c, n, tr.bars);
		if (want != at)
			setBars(t, want - at);
	}
	void setBars(int t, int dir) {
		Track& tr = engine.track[t];
		if ((engine.cap_.track == t && (engine.cap_.armed || engine.cap_.active)) || (engine.dub.on && engine.dub.track == t)) {
			guide.say("LEN: T%d is being recorded", t + 1);
			return;
		}
		int c[kChoicesMax];
		int n = barChoices(t, c);
		int i = choiceAt(c, n, tr.bars);
		if (shift && tr.bars <= kMaxBars) {  // (lot 1212, longueurs) Shift: the next power of two, as LEN went before
			int p = 1;
			if (dir > 0)
				while (p <= tr.bars)
					p *= 2;
			else
				while (p * 2 < tr.bars)
					p *= 2;
			i = choiceAt(c, n, p < kMaxBars ? p : kMaxBars);
		}
		else if (dir < 0 && c[i] > tr.bars && i > 0)  // (2026-12-11) between two choices: LEN - = the one under
			i--;
		else
			i = clampi(i + dir, 0, n - 1);
		if (c[i] == tr.bars)
			return;
		keep("length of T%d", t + 1);
		tr.bars = c[i];
		engine.resync(t);
		if (tr.take.empty())
			guide.say("T%d: next capture %dbar", t + 1, tr.bars);
		else
			guide.say("T%d: plays %dbar (rec %d)", t + 1, tr.bars, tr.take.recBars);
	}
	void toggleKnob(int id, const char* name) {
		if (dubHolds(id))
			return;
		if (State* s = undo.keep("%s", name))
			capture(*s);
		k(id) = kv(id) > 0.5f ? 0.f : 1.f;
		changed(id);
		if (id < kGlobalBase)
			guide.say("T%d %s: %s", id / T_COUNT + 1, name, kv(id) > 0.5f ? "on" : "off");
		else if (id == pG(G_MONITOR) && kv(id) > 0.5f && inAlsoCore.load(std::memory_order_relaxed) > 0)
			guide.say("MON IN on: Core ch %d too = 2x", inAlsoCore.load(std::memory_order_relaxed));  // (lot 0812H entree)
		else
			guide.say("%s: %s", name, kv(id) > 0.5f ? "on" : "off");
	}
	/// (2026-12-09, lot 0812H entree) The channel of Core (1-8) that the same
	/// output feeding IN L feeds too, 0 = none: MONITOR IN on then plays it
	/// twice (set by the panel, UI thread, from the cables).
	std::atomic<int> inAlsoCore{0};

	// --- the scenes -------------------------------------------------------------------
	void blankScene(int s) {
		if (s < 0 || s >= kScenes || scene[s].used) return;
		keep("New scene %s", session::sceneTag(s));
#ifdef PUSHRACK_APP
		// The first empty scene would stop every loop and replace the live lanes.
		// Keep them in A1 as part of this edit, without replacing a stored scene.
		if (current < 0 && !usedMask()) {
			bool written = false;
			for (int t = 0; t < kTracks && !written; ++t) {
				written = engine.goingOn(t);
				for (int i = 0; i < kLaneSteps && !written; ++i)
					written = engine.lane[t][i].on();
			}
			if (written) {
				fillScene(scene[0]);
				current = 0;
				chainStart();
				if (s == 0) return;
			}
		}
#endif
		auto& sc = scene[s];
		sc = Scene();
		sc.used = sc.knobs = true;
		sc.laneMask = 0xff;
		std::memcpy(sc.knob, engine.knob, sizeof(sc.knob));
		for (int t = 0; t < kTracks; t++)
			for (int g = 0; g < GR_EVERY; g++)
				sc.grain[t][g] = engine.grain[t][g];
	}
	void askScene(int s, bool now) {
		if (s < 0 || s >= kScenes)
			return;
		if (!scene[s].used) {
			guide.say(holdStores(s) ? "SCENE %s empty: hold = store" : "SCENE %s empty", session::sceneTag(s));
			return;
		}
		if (engine.running && !now) {
			queued = s;
			return;
		}
		launch(s);
	}
	/// Scene `s` now (on the bar line when Core runs: the tracks that start begin there).
	void launch(int s, bool kept = true) {
		queued = -1;
		if (s < 0 || s >= kScenes || !scene[s].used)
			return;
		if (kept)
			keep("scene %s recalled", session::sceneTag(s));
		for (int t = 0; t < kTracks; t++) {
			Track& tr = engine.track[t];
			bool play = (scene[s].play >> t) & 1;
			k(pT(t, T_MUTE)) = (scene[s].mute >> t) & 1 ? 1.f : 0.f;
			if (play && !tr.take.empty() && (!tr.playing || tr.fadingOut))  // (v2) fading out: back
				engine.askPlay(t, true, true);
			else if (!play && tr.playing && !tr.fadingOut)
				engine.askPlay(t, false, true);
		}
		sceneLanesIn(scene[s]);  // (lot 0812G recolte2) its steps
		current = s;
		chainStart();
		guide.say("SCENE %s", session::sceneTag(s));
	}
	/// (2026-12-01, core/SceneHold.hpp) Scene `s` is stored (what plays, what is muted), or a chain starts
	/// there. Edited = the scene that plays (current, -1 none).
	bool sceneFilled(int s) const { return scene[s].used || sceneChain.chained(s); }
	bool holdStores(int s) const { return core::sceneHoldStores(s == current, sceneFilled(s)); }
	/// A scene button (or the panel's cell) held: stored, unless that scene is
	/// another one that holds something (nothing changes then).
	void holdScene(int s) {
		if (holdStores(s))
			storeScene(s);
		else
			guide.say("%s", core::SceneFullText(s).text);
	}
	void storeScene(int s) {
		keep("scene %s stored", session::sceneTag(s));
		fillScene(scene[s]);
		current = s;
		guide.say("SCENE %s stored", session::sceneTag(s));
	}
	void fillScene(Scene& sc) {
		sc.used = true;
		sc.play = sc.mute = 0;
		for (int t = 0; t < kTracks; t++) {
			if (engine.goingOn(t))  // (v2) fading out: not in the scene
				sc.play |= static_cast<uint8_t>(1u << t);
			if (kv(pT(t, T_MUTE)) > 0.5f)
				sc.mute |= static_cast<uint8_t>(1u << t);
		}
		sceneLanesOut(sc);  // (lot 0812G recolte2) the steps of the eight tracks
		std::memcpy(sc.knob, engine.knob, sizeof(sc.knob));  // (lot1512 resample, nuit) for MORPH
		for (int t = 0; t < kTracks; t++)
			for (int g = 0; g < GR_EVERY; g++)
				sc.grain[t][g] = engine.grain[t][g];
		sc.knobs = true;
	}
	/// (lot 0812G recolte2) The steps of every track into scene `sc` (it holds all eight now).
	void sceneLanesOut(Scene& sc) const {
		std::memcpy(sc.lane, engine.lane, sizeof(sc.lane));
		sc.laneMask = 0xFF;
	}
	/// (lot 0812G recolte2) The steps scene `sc` holds, on their tracks (a lane
	/// that changes only; a scene of before holds none: nothing changes).
	/// Audio thread, nothing allocated.
	void sceneLanesIn(const Scene& sc) {
		for (int t = 0; t < kTracks; t++) {
			if (!((sc.laneMask >> t) & 1u))
				continue;
			bool same = true;
			for (int k = 0; k < kLaneSteps && same; k++)
				same = engine.lane[t][k] == sc.lane[t][k];
			if (same)
				continue;
			std::memcpy(engine.lane[t], sc.lane[t], sizeof(engine.lane[t]));
			engine.laneChanged(t);
		}
	}
	/// Delete + scene (and the panel): cleared, its chain with it.
	void clearScene(int s) {
		if (s < 0 || s >= kScenes || !(scene[s].used || sceneChain.chained(s)))
			return;
		keep("scene %s cleared", session::sceneTag(s));
		scene[s].used = false;
		scene[s].laneMask = 0;  // (lot 0812G recolte2) its steps go with it
		sceneChain.unlink(s);  // (2026-11-04) its chain goes with it
		if (current == s)
			current = -1;
		guide.say("SCENE %s cleared", session::sceneTag(s));
	}
	/// Duplicate + scene (and the panel): the scene playing copied there.
	/// (lot 0812F finitions) Duplicate + scene + another scene on Session: scene
	/// `from` copied into `to` as it is stored, one entry of Undo.
	void copySceneFrom(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes || from == to)
			return;
		keep("scene copied to %d", to + 1);
		scene[to] = scene[from];
		sceneChain.link[to] = sceneChain.link[from];
		guide.say("SCENE %s copied to %s", session::sceneTag(from), session::sceneTag(to));
	}
	void copyScene(int s) {
		if (s < 0 || s >= kScenes)
			return;
		if (current >= 0 && current != s) {
			keep("scene copied to %d", s + 1);
			scene[s] = scene[current];
#ifdef PUSHRACK_APP
			sceneLanesOut(scene[s]);  // (29/12) the steps as they play, those just written too
#endif
			sceneChain.link[s] = sceneChain.link[current];  // (2026-11-04) its chain too
			guide.say("SCENE %s: a copy of %s", session::sceneTag(s), session::sceneTag(current));
		}
		else
			storeScene(s);
	}
	/// Core's tick: a scene waiting for the bar (else the chain), then the engine.
#ifdef PUSHRACK_APP
	// A temporary pluck for an empty lane. Never written into a recording buffer.
	bool starterOn = true;
	struct Starter {
		float phase = 0.f, inc = 0.f, gain = 0.f;
	} starter[kTracks];
	float starterDecay = 0.f;
	void pluck(int t, int semis, float force) {
		if (!starterOn || !engine.track[t].take.empty() || !engine.audible(t)) return;
		starter[t] = {0.f, 1643.84f * std::exp2(clampi(semis, -36, 36) / 12.f) / engine.sr, force * 1.5f};
		starterDecay = std::exp(-24.f / engine.sr);
	}
	void starterSample() {
		for (int t = 0; t < kTracks; ++t) {
			auto& s = starter[t];
			if (s.gain < 0.0001f) continue;
			if (!engine.track[t].take.empty() || !engine.audible(t)) {
				s.gain = 0.f;
				continue;
			}
			const float x = s.gain * std::sin(s.phase) * kv(pT(t, T_LEVEL)) * kv(pG(G_MASTER));
			s.gain *= starterDecay;
			s.phase += s.inc;
			engine.outL += x;
			engine.outR += x;
		}
	}
#endif
	void onTick(int64_t tick) {
		engine.tick = tick;
		if (core::meter::isBarLine(tick) && slicePending())
			sliceFire();  // (r2, J7)
		if (queued >= 0 && core::meter::isBarLine(tick))
			launch(queued);
		else if (core::meter::isBarLine(tick))
			chainBar(tick);
		engine.onTick(tick);
#ifdef PUSHRACK_APP
		if (starterOn && tick >= 0 && tick % (core::kPPQN / 4) == 0) {
			const auto step = tick / (core::kPPQN / 4);
			for (int t = 0; t < kTracks; t++) {
				if (!engine.track[t].take.empty()) continue;
				const int n = engine.laneN(t), i = static_cast<int>(step % n);
				const auto& s = engine.lane[t][i];
				if (!s.on() || (s.flags & LF_CUT)) continue;
				engine.laneHear(t, i, step / n);
				engine.laneDraw(t, i, step / n);
				if (engine.laneFires(t, i)) pluck(t, s.slice, s.vol >= 0.f ? volPlayed(t, s.vol) : 0.8f);
			}
		}
#endif
	}
	void setRunning(bool run) {
		if (run != engine.running) {  // (2026-11-04) Play, Stop: the chain counts again
			sceneChain.start(current);
			chainOrigin = -1;
		}
#ifdef PUSHRACK_APP
		if (run)
			appHeard();
#endif
		engine.running = run;
		if (!run && queued >= 0)
			launch(queued);
		if (!run && slicePending())
			sliceFire();  // (r2, J7) stopped: what waited, now
	}
	uint32_t usedMask() const {
		uint32_t m = 0;
		for (int s = 0; s < kScenes; s++)
			if (scene[s].used)
				m |= 1u << s;
		return m;
	}

	// --- the chain of the scenes (2026-11-04, core/SceneChain.hpp) ----------------------
	/// A recall: the scene playing counts its bars from this bar line (a recall
	/// between two: from the next one).
	void chainStart() {
		sceneChain.start(current);
		chainOrigin = engine.running && core::meter::isBarLine(engine.tick) ? engine.tick : -1;
	}
	/// A bar line with no scene waiting: a pass of the scene playing has ended;
	/// after its bars, the scene it chains to, as a recall on this bar line.
	/// (corrjeu) LAST: the bars left before the chain brings another scene, 0 = none.
	int chainBarsLeft() const {
		const int left = sceneChain.playing == current ? sceneChain.passesLeft() : 0;
		return left > 0 && scene[sceneChain.goesTo()].used ? left + (chainOrigin < 0 ? 1 : 0) : 0;
	}
	void chainBar(int64_t tick) {
		if (sceneChain.playing != current) {  // the scene playing changed without a recall (store, clear, Undo)
			sceneChain.start(current);
			chainOrigin = tick;
			return;
		}
		if (chainOrigin < 0 || tick < chainOrigin) {
			chainOrigin = tick;
			return;
		}
		if (tick == chainOrigin)
			return;
		int n = sceneChain.passEnded();
		if (n < 0)
			return;
		if (!scene[n].used) {
			guide.say("CHAIN %s empty, %s on", session::sceneTag(n), session::sceneTag(current));
			return;
		}
		launch(n, false);  // (2026-11-04) no entry of Undo: the chain is not a gesture
		guide.say("CHAIN > SCENE %s", session::sceneTag(n));
	}
	/// The scene PAS 3/3 CHAIN edits: the one playing (else scene 1).
	int chainEdited() const { return current >= 0 ? current : 0; }
	void chainSay(int s) {
		char t[40];
		sceneChain.text(s, true, t, sizeof(t));
		guide.say("CHAIN %s", t);
	}
	/// A scene held + another tapped (or the panel's menu): `from` chains to
	/// `to`, the same pair again = off; `to` -1 = no chain. One entry of Undo.
	void chainScenes(int from, int to) {
		if (from < 0 || from >= kScenes || to >= kScenes)
			return;
		keep("chain of scene %s", session::sceneTag(from));
		if (to < 0)
			sceneChain.unlink(from);
		else
			sceneChain.toggle(from, to);
		chainSay(from);
	}
	/// PAS 3/3 CHAIN: Next one scene a detent ("--" = none), Bars 1-64.
	/// (2026-11-05) `s` >= 0: that scene's (a scene held + encoder 1 / 2).
	void chainCtlTurn(int i, int c, int delta, int held = -1) {
		int s = held >= 0 ? held : chainEdited();
		keepGesture(3000 + i, "chain");
		int next = sceneChain.next(s), times = sceneChain.times(s);
		if (c == CH_NEXT)
			next = clampi(next + 1 + (delta > 0 ? 1 : -1), 0, kScenes) - 1;
		else
			times += delta;
		sceneChain.set(s, next, times, core::kChainBarsMax);
		chainSay(s);
	}
	void chainCtlText(int c, char* out, size_t size, int held = -1) const {
		int s = held >= 0 ? held : chainEdited();
		if (c == CH_NEXT) {
			if (sceneChain.chained(s))
				std::snprintf(out, size, "%s", session::sceneTag(sceneChain.next(s)));
			else
				std::snprintf(out, size, "--");
		}
		else
			std::snprintf(out, size, "%d bar%s", sceneChain.times(s), sceneChain.times(s) == 1 ? "" : "s");
	}
	// --- (2026-11-05) the live rules of the scenes ----------------------------------------
	/// The scene held whose chain the encoders turn (encoder 1 Next, 2 Bars),
	/// -1 = none: a scene button down that no other gesture took.
	int heldScene() const {
		for (int j = 0; j < kScenes; j++)
			if (sceneDown[j] && (!sceneTaken[j] || sceneTurned[j]))
				return j;
		return -1;
	}
	/// A scene held + encoder 1 / 2: its chain. The button then neither
	/// recalls nor stores (a store its hold made already is given back).
	void heldSceneTurn(int s, int enc, int delta) {
		if (enc >= CH_COUNT)
			return;
		if (!sceneTurned[s]) {
			if (sceneStored[s]) {
				scene[s] = sceneBefore[s];
				current = currentBefore[s];
			}
			sceneTurned[s] = sceneTaken[s] = true;
		}
		chainCtlTurn(enc, enc, delta, s);
	}
	/// A tap on the scene that plays: nothing but the words; Shift + tap: it
	/// starts again from its first bar, now (its tracks in phase on the beat).
	void restartScene(int s) {
		if (s < 0 || s >= kScenes || !scene[s].used)
			return;
		launch(s);
		for (int t = 0; t < kTracks; t++) {
			Track& tr = engine.track[t];
			if (!((scene[s].play >> t) & 1) || !tr.playing || tr.take.empty())
				continue;
			engine.beginJump(t);
			tr.startTick = core::meter::barStart(engine.tick);
			tr.phase = engine.phaseNow(t);
			tr.corr = 0.0;
			tr.ov = false;
			tr.pendSlice = -1;
		}
		guide.say("%s: from its start", session::sceneTag(s));
	}
	/// Select + scene: the scene as stored, now (RECOLTE has no AUTO STORE:
	/// a recall). One entry of Undo. Session's Select + scene does the same.
	bool reloadScene(int s) {
		if (s < 0 || s >= kScenes || !scene[s].used) {
			if (s >= 0 && s < kScenes)
				guide.say("%s is empty", session::sceneTag(s));
			return false;
		}
		launch(s);
		guide.say("%s RELOADED", session::sceneTag(s));
		return true;
	}

	/// The patch ("sceneChain"): "" when nothing chains; nullptr = an old patch.
	void chainSave(char* out, size_t size) const { sceneChain.toText(out, size); }
	void chainLoad(const char* text) { sceneChain.fromText(text, core::kChainBarsMax); }

	// --- Device ------------------------------------------------------------------------
	/// (ultime v2) FX 4/4 SEND/DUCK shown.
	bool sendDuckPage() const { return devPage > 0 && tabs.tabOf(devPage) == core::TAB_FX && tabs.subOf(devPage) == kFxSendDuck; }
	/// (ultime v2) Add Effect on FX 4/4 SEND/DUCK: the insert of the channel of
	/// Push Core RECOLTE is heard on (1 INSERT, 2 with Shift INSERT 2); the
	/// module takes it (Instrument::askChannelInsert) and sets it back to 0.
	int channelInsertWant = 0;
	void devicePage(int q) {
		if (q == 0xFD && sendDuckPage()) {
			channelInsertWant = shift ? 2 : 1;
			guide.say("Core ch. insert%.2s (Volume=back)", shift ? " 2" : "");
			return;
		}
		liveDevice(q);  // (2026-11-05) a finger on a LIVE encoder + Device = LEARN
		if (q == 0xFF || q == 0xFE)
			q = nav.next(tabs, q == 0xFE);
		else if (q == 0xFD)  // (lot 0812C, gestes, E6) Add Effect: the selected track's insert, FX 2/4, always (as FORET), even empty
			q = tabs.page(core::TAB_FX, 1);
		q = clampi(q, 0, tabs.total());
		nav.show(tabs, q);
		devPage = q;
	}
	void tabPress(int tab) {
		if (nav.press(tabs, tab))
			devicePage(nav.shown);
	}

	// --- events ---------------------------------------------------------------------
	void onEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, shift);
		switch (e.type) {
			case T::PadDown: padDown(e.row, e.col, static_cast<float>(e.value) / 127.f); break;
			case T::PadUp: padUp(e.row, e.col); break;
			case T::LowerButton:
				if (e.down)
					lower(e.index);
				else if (lowerHeld == e.index)
					lowerHeld = -1;
				break;
			case T::SceneButton: {
				// (patterns32) Button b = scene b of the rack's page shown (B3 on
				// page B); Repeat held: the button (the stutter's rate, the scratch).
				const int b = static_cast<int>(e.index);
				if (b >= push::kSceneButtons)
					break;
				int s = e.down && repeatHeld ? b : session::buttonPattern(b);
				if (!e.down)
					for (int j = 0; j < kScenes; j++)
						if (sceneDown[j] && session::rowOfScene(j) == b)
							s = j;  // the scene it was pressed on (the page may have moved)
				sceneButton(s, e.down);
				break;
			}
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					break;
				// (2026-11-05) A scene held: encoder 1 = Next, 2 = Bars of its chain.
				if (heldScene() >= 0) {
					heldSceneTurn(heldScene(), i, e.delta);
					break;
				}
				// (lot 0812F recolte, G11) STEPS: the step held's (or the track's);
				// in a tab, a step held + LEVEL / FILTER = its VOL / FILTER lock.
				if (stepsOpen() && devPage == 0) {
					stepEncoder(i, e.delta);
					break;
				}
				if (stepsOpen() && stepHeld >= 0 && devPage > 0 && (encoderParam(i) == pT(sel(), T_LEVEL) || encoderParam(i) == pT(sel(), T_FILTER))) {
					stepEncoder(encoderParam(i) == pT(sel(), T_LEVEL) ? 1 : 2, e.delta);
					break;
				}
				if (insertSub() >= 0) {  // (2026-11-13, ultime) FX 2/3, 3/3: the track's insert
					// (ultime v2) Encoders 4-8 (the main settings): LIVE LEARN and MOD held take them.
					int iref = insModRefOfEncoder(i);
					if (iref >= 0 && liveSet.learning >= 0 && liveLearn(iref))
						break;
					if (iref >= 0 && mod.learning >= 0 && mod.learnWants(modTable(), iref)) {  // (corrmod) a jack's LEARN too
						if (!mod.gesture() || mod.gestureKeep())
							keep("MOD routes%.0d", 0);
						mod.learnTurn(modTable(), iref);
						char msg[48];
						mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
						guide.say("%s", msg);
						break;
					}
					insertEncoder(i, e.delta);
					break;
				}
				// (ultime v2) Note, a LIVE encoder given a setting of an insert: that setting.
				if (livePage() && !shift && isInsMod(liveParam(i))) {
					liveEncoder(i, e.delta, false);
					break;
				}
				if (cvPage()) {  // (r1) MOD 2/3 CV IN, 3/3 CV OUT
					modEncoder(i, e.delta);
					break;
				}
				if (devPage > 0 && isGrRef(slotOf(devPage, i))) {  // (r1) SOURCE 5-8: GRAINS (MOD held, LEARN: as a control)
					int gid = slotOf(devPage, i);
					if (liveSet.learning >= 0 && liveLearn(gid))
						break;
					if (mod.learning >= 0 && mod.learnWants(modTable(), gid)) {  // (corrmod) a jack's LEARN too
						if (!mod.gesture() || mod.gestureKeep())
							keep("MOD routes%.0d", 0);
						mod.learnTurn(modTable(), gid);
						char msg[48];
						mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
						guide.say("%s", msg);
						break;
					}
					keepGesture(1000 + gid, nameOf(gid));
					turn(gid, e.delta, shift);
					char v[16];
					valueText(gid, v, sizeof(v));
					guide.say("T%d %s: %s", sel() + 1, nameOf(gid), v);
					break;
				}
				if (lfoCtlAt(i) >= 0) {  // (2026-11-13, ultime) MOD 1/1: the LFO
					lfoTurn(lfoCtlAt(i), e.delta);
					break;
				}
				if (clipCtlAt(i) >= 0) {
					clipCtlTurn(i, clipCtlAt(i), e.delta);
					break;
				}
				if (chainCtlAt(i) >= 0) {
					chainCtlTurn(i, chainCtlAt(i), e.delta);
					break;
				}
				if (devPage > 0 && isFileCtl(slotOf(devPage, i))) {  // (2026-12-11, long WAV) AMPLI 7-8
					fileCtlTurn(i, slotOf(devPage, i) - kFileCtl, e.delta);
					break;
				}
				if (devPage > 0 && slotOf(devPage, i) == kMarkCtl) {  // (moteurs) SOURCE 2/2 7: a splice
					if (const int f = encFire[i].turn(e.delta))
						splice(sel(), f > 0);
					break;
				}
				if (devPage > 0 && slotOf(devPage, i) == kStyleCtl) {  // (lot2012 recolte2) PAS 3/3 4: STYLE of the steps' GEN
					keepGesture(kStyleCtl, "STEPS style");  // (lot2012 epine2) in the Undo now
					// (familles) OWN first, then the genres by families; Shift = the next one
					stepStyle = core::families::namedTurn(core::families::kStyleVocab, core::rackgen::kGenres + 1, [](int k) { return k ? core::rackgen::genreName(k - 1) : "FREE"; },
					                                      stepStyle + 1, e.delta, shift) - 1;
					guide.say("STEPS %s: %s", stepStyle >= 0 ? core::families::styleFamily(core::rackgen::genreName(stepStyle)) : "GEN", stepStyle >= 0 ? core::rackgen::genreName(stepStyle) : "OWN");
					break;
				}
				if (devPage > 0 && slotOf(devPage, i) == kVelCtl) {  // (lot 29) PAS 3/3 5: Vel>Vol
					const float v = engine.velVol + static_cast<float>(e.delta) * (shift ? 0.002f : 0.01f), n = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
					if (n != engine.velVol) {
						keepGesture(kVelCtl, "Vel>Vol");
						engine.velVol = n;
						guide.say(n > 0.f ? "Vel>Vol %d%%: soft pad = soft slice" : "Vel>Vol 0: every pad alike", static_cast<int>(std::lround(n * 100.f)));
					}
					break;
				}
				if (devPage > 0 && isDuckCtl(slotOf(devPage, i))) {  // (lot1512 liste) FX 1/4 6-7: DUCK
					duckTurn(slotOf(devPage, i) - kDuckCtl, e.delta);
					break;
				}
				int id = encoderParam(i);
				if (id < 0)
					break;
				// (2026-11-05) A finger on a LIVE encoder + Device: the control
				// turned in a tab takes its place (its value does not move).
				if (devPage > 0 && liveSet.learning >= 0 && liveLearn(id))
					break;
				// (2026-11-13, ultime, D.1) SOURCE and MUTE take no route.
				if (mod.gesture() && unmoddable(id)) {
					guide.say("MOD: not on %s", nameOf(id));
					break;
				}
				// (2026-11-05) MOD held: the control turned is modulated (its value does not move).
				if (mod.learning >= 0 && mod.learnWants(modTable(), id)) {  // (corrmod) a jack's LEARN too
					if (!mod.gesture() || mod.gestureKeep())
						keep("MOD routes%.0d", 0);
					mod.learnTurn(modTable(), id);
					char msg[48];
					mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
					guide.say("%s", msg);
					break;
				}
				keepGesture(1000 + id, nameOf(id));
				turn(id, e.delta, shift && (devPage > 0 || mode != MODE_NOTE));
				if (mode == MODE_NOTE && !shift && devPage == 0 && !liveSet.assigned(i))
					consoleCtl = i;
				break;
			}
			case T::EncoderTouch: {
				int i = static_cast<int>(e.encoder);
				if (i < push::kEncoders) {
					liveTouch(i, e.down);  // (2026-11-05) the LIVE page: LEARN, Delete = back
					touched = e.down ? i : (touched == i ? -1 : touched);
					if (e.down && mode == MODE_NOTE && devPage == 0 && !shift && !liveSet.assigned(i))
						consoleCtl = i;
					if (!e.down) {
						encFire[i].release();
						undo.endGesture(-1);
					}
				}
				break;
			}
			case T::StripTouch:
				stripTouched = e.down;
				// (reana3) Shift + the strip = the platter of the scratch.
				if (e.down && shift) {
					if (engine.scratchHand(sel())) {
						stripScratch = true;
						scratchLatched = false;
						guide.say("SCRATCH T%d: strip = record", sel() + 1);
					}
					else
						guide.say("SCRATCH: T%d not playing", sel() + 1);
					break;
				}
				if (!e.down && stripScratch) {
					stripScratch = false;
					engine.scratchEnd();
					break;
				}
				if (e.down)
					saySweep();  // (2026-11-05) the strip is no ENERGY here: it says its name
				break;
			case T::Strip:
				if (stripScratch) {
					engine.scratchHandAt(e.strip);  // (reana3)
					break;
				}
				if (stripTouched && std::fabs(e.strip - stripRest) > 1e-4f) {
					k(pG(G_SWEEP)) = std::max(-1.f, std::min(1.f, e.strip * 2.f - 1.f));
					saySweep();
				}
				break;
			case T::Button: button(e.button, e.down); break;
			default: break;
		}
	}

	/// (2026-11-05) The strip names itself: "SWEEP (strip) LP 40".
	void saySweep() {
		float v = kv(pG(G_SWEEP));
		if (std::fabs(v) < 0.02f)
			guide.say("SWEEP (strip = filter): open");
		else
			guide.say("SWEEP (strip=filter): %.2s %d", v < 0.f ? "LP" : "HP", static_cast<int>(std::lround(std::fabs(v) * 99.f)));
	}

	void padDown(int row, int col, float force = 0.7f) {
		int i = row * push::kPadCols + col;
		padHeld[i] = true;
		int t = col;
		if (cvPage() && row == core::kModPadRow) {  // (r1) the jacks' LEARN
			modPadDown(col);
			return;
		}
		if (stepsOpen()) {  // (lot 0812F recolte, G11)
			stepPadDown(row, col);
			return;
		}
		if (mode == MODE_TRACK) {
			trackPad(row, col);
			return;
		}
		if (fineNote())
			t = sel();  // (lot2012 recolte2) SLICES past 8: every pad is the selected track's
		if (deleteHeld) {
			askClear(t);  // (2026-11-05) again within a second
			return;
		}
		if (duplicateHeld) {
			duplicateTo(t);
			return;
		}
		if (mode == MODE_CLIP && fixedHeld) {
			engine.selected = t;
			setBarsTo(t, barPage * 8 + (push::kPadRows - row));
			return;
		}
		if (mode == MODE_CLIP) {
			if (t != sel()) {
				engine.selected = t;
				const Track& tr = engine.track[t];
				if (!tr.playing && !tr.take.empty())
					togglePlay(t, shift);
				else
					select(t);
			}
			else
				togglePlay(t, shift);
			return;
		}
		// (r2) KEYS: the pads are the slice's notes.
		if (keysOn()) {
			engine.keysNote(keysSemis(row, col), force);
			return;
		}
		if (engine.cap_.active && engine.cap_.track == t) {  // (moteurs) while it records, a pad of its column = a splice
			splice(t, true);
			return;
		}
		int sk = 7 - row;  // (lot2012 recolte2) past 8 SLICES: the selected track's slice of this pad
		padSlice(row, col, t, sk);
		if (sk < 0)
			return;
		// (r2) Note held + a slice: that slice on the pads, chromatic (KEYS).
		if (noteHeld && !engine.track[t].take.empty()) {
			noteUsed = true;
			keysBegin(t, sk);
			return;
		}
		// Note: a slice.
		engine.selected = t;
		if (engine.track[t].take.empty()) {
#ifdef PUSHRACK_APP
			pluck(t, sk, force);
#endif
			select(t);
			return;
		}
		if (engine.kb(pOneShot(t))) {  // (2026-11-13, ultime) PLAY one-shot: at once, no clock needed
			engine.shot(t, sk, force);
			return;
		}
		if (!engine.running) {
			guide.say("T%d: press Play (slices on bars)", t + 1);
			return;
		}
		engine.slice(t, sk, true, force);
	}
	/// (moteurs) GENES: a splice marked on track `t` (else the nearest one taken away).
	void splice(int t, bool add) {
		const int n = add ? engine.markNow(t) : engine.unmark(t);
		if (n < 0)
			guide.say(add ? "T%d: no splice here (full, or too near)" : "T%d: no splice to take away", t + 1);
		else
			guide.say(add ? "T%d SPLICE %d marked" : "T%d: %d splices left", t + 1, n);
	}
	/// (uifin) The pads show something else: the slices held are let go with the view.
	void padsLeave(int m) {
		if (m != mode)
			for (int i = 0; i < push::kPadCount; i++)
				if (padHeld[i]) {
					padHeld[i] = false;
					if (mode == MODE_NOTE) {
						engine.sliceRelease(i % push::kPadCols);
						engine.sliceRelease(sel());  // SLICES past 8: the pads are its
					}
				}
	}
	void padUp(int row, int col) {
		int i = row * push::kPadCols + col;
		if (!padHeld[i])
			return;  // (uifin) let go with the view before
		padHeld[i] = false;
		if (cvPage() && row == core::kModPadRow)
			return;  // (r1) a LEARN pad
		if (stepsOpen())
			stepPadUp(row, col);  // (lot 0812F recolte, G11)
		if (mode != MODE_NOTE)
			return;
		if (fineNote()) {  // (lot2012 recolte2) every pad is the selected track's
			for (int j = 0; j < push::kPadCount; j++)
				if (padHeld[j])
					return;
			engine.sliceRelease(sel());
			return;
		}
		for (int r = 0; r < push::kPadRows; r++)
			if (padHeld[r * push::kPadCols + col])
				return;
		engine.sliceRelease(col);
	}
	/// Track: row 1 mute, row 2 solo, rows 3-8 the level (the lowest lit again = silent).
	void trackPad(int row, int col) {
		if (row == 0)
			muteTrack(col);  // (uifin) the same, and said
		else if (row == 1)
			soloTrack(col);
		else {
			int id = pT(col, T_LEVEL);
			float lv = (row - 1) / 6.f;
			if (row == 2 && std::fabs(kv(id) - lv) < 1e-4f)
				lv = 0.f;
			keep("level of T%d", col + 1);
			k(id) = lv;
			guide.say("T%d LEVEL %d%%", col + 1, static_cast<int>(std::lround(lv * 100.f)));  // (uifin)
		}
	}
	void lower(int i) {
		// (2026-11-04) Clip too: the tabs. PAGE = the arrows, LEN = Fixed Length
		// + a pad (or + an arrow: shorter / longer), RETRO = Shift + Record (lot1512 surface: Shift + New = GEN), DUB = Record, SOURCE =
		// the encoders of Clip, MON = Accent (clipRow, the old row, is no longer
		// called).
		// (reana2) Mute / Solo held + the row = that track's mute / solo in
		// Clip and on a page too (the charter's gesture; a tab means nothing there).
		if ((devPage > 0 || mode == MODE_CLIP) && (muteHeld || soloHeld)) {
			if (muteHeld)
				muteTrack(i);
			else
				soloTrack(i);
			return;
		}
		if (recHeld) {  // (lot1512 resample) Record held: TAKE the machine of slot i (Shift: 9-16)
			takeSlot(i + (shift ? 8 : 0));
			guide.flash = core::Guide::Flash::None;
			return;
		}
		if (devPage > 0 || mode == MODE_CLIP) {
			tabPress(i);
			guide.flash = core::Guide::Flash::None;
			return;
		}
		if (deleteHeld) {
			askClear(i);  // (2026-11-05) again within a second
			return;
		}
		if (duplicateHeld) {
			duplicateTo(i);
			return;
		}
		// (2026-11-05) Mute / solo of a track, the same gesture on every
		// machine: Shift + its button or Mute held + it = mute; Solo held + it = solo.
		if (shift || muteHeld) {
			muteTrack(i);
			return;
		}
		if (soloHeld) {
			soloTrack(i);
			return;
		}
		lowerHeld = i;
		pick(i);
	}
	void muteTrack(int t) {
		int id = pT(t, T_MUTE);
		keep("mute of T%d", t + 1);
		k(id) = kv(id) > 0.5f ? 0.f : 1.f;
		guide.say("T%d %s", t + 1, kv(id) > 0.5f ? "MUTED" : "on");
	}
	void soloTrack(int t) {
		keep("solo of T%d", t + 1);
		engine.solo[t] = !engine.solo[t];
		guide.say("T%d SOLO %s", t + 1, engine.solo[t] ? "on" : "off");
	}
	void clipRow(int i) {
		int t = sel();
		switch (i) {
			case core::ROW_PAGE_BACK:
			case core::ROW_PAGE_NEXT:
				barPage = i == core::ROW_PAGE_NEXT ? 1 : 0;
				guide.say("BARS %d-%d", barPage * 8 + 1, barPage * 8 + 8);
				break;
			case core::ROW_LEN_DOWN:
			case core::ROW_LEN_UP: setBars(t, i == core::ROW_LEN_UP ? 1 : -1); break;
			case CT_RETRO: retroPress(t); break;
			case CT_DUB: recordPress(t); break;
			case CT_SOURCE: {
				int id = pT(t, T_SOURCE);
				keepGesture(2000 + id, "source");
				int s = (engine.sourceOf(t) + (shift ? kSources - 1 : 1)) % kSources;
				k(id) = static_cast<float>(s);
				changed(id);
				break;
			}
			default: toggleKnob(pG(G_MONITOR), "MONITOR"); break;
		}
	}
	void sceneButton(int s, bool down) {
		if (down) {
			sceneDown[s] = true;
			sceneHeld[s] = 0.f;
			sceneFull[s] = false;
			sceneStored[s] = false;
			sceneTaken[s] = false;
			sceneTurned[s] = false;
			if (guide.select && !repeatHeld && !deleteHeld && !duplicateHeld) {
				// (2026-11-05) Select + scene: as stored (a recall, now).
				// (reana2) On the bar as a tap goes (Shift = now), as FORET
				// and RACINE; the scene that plays (or Play stopped): at once.
				sceneTaken[s] = true;
				if (s != current && engine.running && !shift && scene[s].used) {
					queued = s;
					guide.say("%s RELOADED: next bar", session::sceneTag(s));
				}
				else
					reloadScene(s);
			}
			else if (repeatHeld && scratchHeld) {  // (reana3) the scratch's move
				sceneTaken[s] = true;
				scratchMove = s;
				engine.scratchMove(s);
				guide.say("SCRATCH %s", kScratchNames[s]);
			}
			else if (repeatHeld) {
				sceneTaken[s] = true;
				k(pG(G_STUT)) = static_cast<float>(s);
				engine.stutterTicks = core::kRepeatRateTicks[s];
				if (engine.stutter) {
					engine.setStutter(false);
					engine.setStutter(true);
				}
				guide.say("STUTTER %s", core::kRepeatRateNames[s]);
			}
			else if (deleteHeld) {
				sceneTaken[s] = true;
				clearScene(s);
			}
			else if (duplicateHeld) {
				sceneTaken[s] = true;
				copyScene(s);
			}
			else {
				// (2026-11-04) A scene held + this one: the held one chains to
				// this one; neither recalls nor stores. A hold that stored
				// already gives back what the scene held.
				for (int j = 0; j < kScenes; j++)
					if (j != s && sceneDown[j] && (!sceneTaken[j] || sceneTurned[j])) {  // (corrjeu) its Bars turned first: chained all the same
						if (sceneStored[j]) {
							scene[j] = sceneBefore[j];
							current = currentBefore[j];
						}
						sceneTaken[j] = sceneTaken[s] = true;
						chainScenes(j, s);
						break;
					}
			}
			return;
		}
		bool wasDown = sceneDown[s];
		sceneDown[s] = false;
		if (!wasDown || sceneStored[s] || sceneTaken[s] || sceneFull[s])
			return;
		// (2026-11-05) The scene that plays: a tap = nothing (said); Shift +
		// tap = from its start, now.
		if (s == current && scene[s].used && queued != s) {
			if (shift)
				restartScene(s);
			else
				guide.say("%s PLAYING  Shift=restart", session::sceneTag(s));
			return;
		}
		askScene(s, shift);
	}
	void button(push::Button b, bool down) {
		using B = push::Button;
		if (b == B::Record && !down)  // (lot1512 resample)
			recHeld = false;
		switch (b) {
			case B::Shift: shift = down; break;
			case B::Delete: deleteHeld = down; break;
			case B::Duplicate:
				duplicateHeld = down;
				if (!down)
					stepDupFrom = -1;  // (lot 0812F recolte)
				if (down && shift && mode == MODE_NOTE && devPage == 0 && !anyPadHeld()) {  // (lot1512 liste, 23)
					sliceStretch = !sliceStretch;
					guide.say(sliceStretch ? "SLICE>FORET: STRETCH (pitch kept)" : "SLICE>FORET: VARI (pitch follows)");
				}
				else if (down)
					sliceCopyHeld();  // (2026-11-05) wave 3: a slice held + Duplicate = that slice for FORET
				break;
			case B::FixedLength: fixedHeld = down; break;
			case B::Mute: muteHeld = down; break;  // (2026-11-05) + a track's button
			case B::Solo: soloHeld = down; break;
			// (2026-11-04) Clip: the arrows = bars 1-8 / 9-16 (PAGE < > before);
			// Fixed Length + an arrow = LEN - / + of the track selected.
			case B::Left:
			case B::Right:
				if (down && mode == MODE_CLIP && devPage == 0 && fixedHeld)
					setBars(sel(), b == B::Right ? 1 : -1);
				else if (down && mode == MODE_CLIP && devPage == 0 && longOnes()) {
					barPage = b == B::Right ? 1 : 0;
					guide.say("BARS %d-%d", barPage * 8 + 1, barPage * 8 + 8);
				}
				break;
			case B::Note:  // Note (as before, on the press); (r2) it leaves KEYS, and held + a slice pad = KEYS
				if (down) {
					padsLeave(MODE_NOTE);
					keysLeave();
					devicePage(0);
					mode = MODE_NOTE;
				}
				noteHeld = down;
				noteUsed = false;
				break;
			case B::Accent:  // (r2, J6) Shift + Accent held = FILL; Accent alone = MONITOR IN
				if (down && shift) {
					fillHand = true;
					fillUpdate();
				}
				else if (down)
					toggleKnob(pG(G_MONITOR), "MONITOR IN");
				else if (fillHand) {
					fillHand = false;
					fillUpdate();
				}
				break;
			case B::Repeat:
				// (reana3) SCRATCH: Shift + Repeat; Repeat again stops one that stays.
				if (down && (shift || scratchLatched)) {
					repeatScratch = true;
					if (scratchLatched) {
						scratchLatched = false;
						engine.scratchEnd();
						guide.say("SCRATCH off");
					}
					else if (engine.scratchBegin(sel(), scratchMove)) {
						scratchHeld = repeatHeld = true;
						guide.say("SCRATCH T%d %.9s scenes=move", sel() + 1, kScratchNames[scratchMove]);
					}
					else
						guide.say("SCRATCH: T%d not playing", sel() + 1);
					break;
				}
				if (!down && repeatScratch) {
					repeatScratch = false;
					repeatHeld = false;
					if (scratchHeld) {
						scratchHeld = false;
						if (shift) {
							scratchLatched = true;
							guide.say("SCRATCH stays (Repeat = stop)");
						}
						else
							engine.scratchEnd();
					}
					break;
				}
				if (down) {
					repeatHeld = true;
					repeatLatched = false;
					engine.setStutter(true);
					guide.say("STUTTER %.5s scenes=its rate", core::kRepeatRateNames[clampi(engine.ki(pG(G_STUT)), 0, 7)]);
				}
				else {
					repeatHeld = false;
					if (shift && !repeatLatched) {
						repeatLatched = true;
						guide.say("STUTTER stays (Repeat = stop)");
					}
					else {
						repeatLatched = false;
						if (fillHand || fillRack)
							fillStut = true;  // (r2) the FILL still held keeps it, until let go
						else
							engine.setStutter(false);
					}
				}
				break;
			default:
				if (!down)
					break;
				switch (b) {
					case B::Track:
						padsLeave(MODE_TRACK);
						keysLeave();  // (r2)
						devicePage(0);
						mode = MODE_TRACK;
						guide.say("TRACK: row1 mute 2 solo 3-8 level");
						break;
					case B::Clip:
						padsLeave(MODE_CLIP);
						keysLeave();  // (r2)
						devicePage(0);
						mode = MODE_CLIP;
						// (lot 0812F recolte, G11) Shift + Clip = the steps of the track selected
						stepView = shift;
						stepHeld = -1;
						if (stepView)
							guide.say("T%d STEPS Shift+New=GEN", sel() + 1);
						else
							guide.say("CLIP tap=play/stop FixLen+pad=len");
						break;
					case B::In:
					case B::Out: select(sel() + (b == B::Out ? 1 : -1)); break;
					case B::Undo: undoPress(shift); break;
					case B::New:
						if (stepsOpen()) {  // (lot 0812F recolte, G11) the steps' GEN / MUTATE / off
							laneAsk(sel(), deleteHeld ? kLaneOff : shift ? kLaneGen : kLaneMutate);
							break;
						}
						if (deleteHeld) {
							// (reana2) Delete + New = back to the anchor, as on every
							// machine (and Session's Delete + New for RECOLTE): the
							// loop intact (SL GEN undone), on the bar when it plays.
							// It armed a capture that replaced the loop.
							sliceAsk(target(), -1);
							break;
						}
						// (lot1512 surface) "a button, a family": Shift + New = GEN on
						// every machine: here the steps of the track in every view
						// (RETRO stays on Shift + Record; Shift + New did it before).
						if (shift)
							laneAsk(sel(), kLaneGen);
						else
							capturePress(target());
						break;
					case B::Record:
						if (guide.select) {  // (lot 0812C, gestes, E7) Select + Record is FREEZE elsewhere: said, nothing recorded
							guide.say("BOUNCE: not on RECOLTE");
							break;
						}
						if (shift)
							retroPress(target());
						else {
							recHeld = true;  // (lot1512 resample) held + a lower button = TAKE
							recTrack = target();
							recordPress(recTrack);
						}
						break;
					case B::Double: guide.say("DOUBLE: nothing on RECOLTE"); break;  // (corrjeu)
					case B::OctaveDown: toggleKnob(pT(sel(), T_HALF), "HALF"); break;
					case B::OctaveUp: toggleKnob(pT(sel(), T_REV), "REV"); break;
					default: break;
				}
				break;
		}
	}
	/// The panel's mouse (drained by the module on the audio thread).
	void mouseCmd(const MouseCmd& c) {
		int t = clampi(c.track, 0, kTracks - 1);
		switch (c.kind) {
			case MouseCmd::SELECT: select(t); break;
			case MouseCmd::TOGGLE: engine.selected = t; togglePlay(t, false); break;
			case MouseCmd::SLICE: {
				// `arg` = the mark clicked, an eighth of the marks: slice j of the take as
				// drawn; the loop counts from START, and from the end in REV.
				engine.selected = t;
				const int n = engine.nSl(t), j = clampi(c.arg, 0, kSlices - 1) * (n / kSlices), st = engine.startSlice(t);
				if (!engine.track[t].take.empty() && engine.kb(pOneShot(t)))  // (2026-11-13, ultime)
					engine.shot(t, j);
				else if (!engine.track[t].take.empty() && engine.running)
					engine.slice(t, (engine.rev(t) ? n - 1 - j + st : j - st + n) % n, false);
				break;
			}
			case MouseCmd::CAPTURE: engine.selected = t; capturePress(t); break;
			case MouseCmd::RETRO: retroPress(t); break;
			case MouseCmd::CLEAR: clearTrack(t); break;
			case MouseCmd::SCENE:
				if (c.arg < 0)
					holdScene(clampi(-c.arg - 1, 0, kScenes - 1));  // (2026-12-01) not over another filled scene
				else
					askScene(clampi(c.arg, 0, kScenes - 1), false);
				break;
			case MouseCmd::UNDO: undoPress(false); break;
			case MouseCmd::STEP:
				if (const int k = c.arg + (t == sel() ? 16 * stepPageShown() : 0); k >= 0 && k < engine.laneN(t))  // past the last step (3/4): nothing
					stepTap(t, k);
				break;  // (lot2012 recolte2) + the page shown  // (lot 0812G recolte2)
			case MouseCmd::DUB: engine.selected = t; recordPress(t); break;
			case MouseCmd::SLICE_COPY: sliceCopy(t, clampi(c.arg, 0, engine.nSl(t) - 1)); break;  // (2026-11-05) wave 3
			case MouseCmd::SLICE_ALL: sliceCopyAll(t); break;                               // (2026-11-13, ultime)
			case MouseCmd::BREAK_COPY: breakCopy(t); break;                                 // (sons2, breaks)
			case MouseCmd::CHAIN:  // (2026-11-04) a set: already there, nothing (the menu may be older)
				if (c.arg < 0 || sceneChain.next(c.track) != c.arg)
					chainScenes(c.track, c.arg);
				break;
		}
	}

	/// What the engine did, said (call it after each sample).
	void poll() {
		sliceRun();  // (2026-11-05) wave 3: a slice on its way to FORET
		sliceAllRun();  // (2026-11-13, ultime) the eight, one after the other
		int ev = engine.event, t = engine.eventTrack;
		if (ev == recolte::Engine::EV_NONE)
			return;
		engine.event = recolte::Engine::EV_NONE;
		switch (ev) {
			case recolte::Engine::EV_CAPTURE_STARTED: guide.say("REC T%d: recording %d bar%s", t + 1, engine.cap_.bars, engine.cap_.bars > 1 ? "s" : ""); break;
			case recolte::Engine::EV_CAPTURED: guide.say("T%d: %dbar captured, plays", t + 1, engine.track[t].bars); break;
			case recolte::Engine::EV_TOO_LONG: guide.say("REC T%d: too long at this tempo", t + 1); break;
			case recolte::Engine::EV_COPIED: guide.say("T%d: copied", t + 1); break;
			case recolte::Engine::EV_DUB_STARTED: guide.say("DUB T%d: %dbar passes Rec=end", t + 1, engine.track[t].bars); break;
			case recolte::Engine::EV_DUB_PASS:
			case recolte::Engine::EV_DUB_ENDED: {
				// Each pass is an entry of the Undo: the take before it.
				if (State* s = undo.keep("overdub pass T%d", t + 1)) {
					capture(*s);
					s->take[t] = engine.passOld;
				}
				guide.say(ev == recolte::Engine::EV_DUB_ENDED ? "DUB T%d ended, Undo=last pass" : "DUB T%d: a pass more", t + 1);
				break;
			}
			default: break;
		}
	}

	/// Time passes (call it at every sample with 1 / rate).
	void advance(float dt) {
		guide.advance(dt);
		undo.advance(dt);
		if (stepHeld >= 0)
			stepHeldFor += dt;  // (lot 0812F recolte)
		if (clearLeft > 0.f && (clearLeft -= dt) <= 0.f)
			clearAsked = -1;  // (2026-11-05) Delete + a track again: too late, asked again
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
				sceneBefore[s] = scene[s];
				currentBefore[s] = current;
				storeScene(s);
			}
		}
	}
	void releaseAll() {
		shift = deleteHeld = duplicateHeld = false;
		muteHeld = soloHeld = false;  // (2026-11-05)
		// (reana2) Note held (each pad would open KEYS), Fixed Length (each pad of
		// Clip a length), Shift + Accent (the FILL's STUTTER): their release may
		// go elsewhere.
		noteHeld = noteUsed = false;
		fixedHeld = false;
		if (fillHand) {
			fillHand = false;
			fillUpdate();
		}
		clearAsked = -1;
		liveSet.learning = -1;
		liveSet.untouch();
		if (repeatHeld && !repeatLatched && !scratchHeld)
			engine.setStutter(false);
		if (scratchHeld || stripScratch)
			engine.scratchEnd();  // (reana3) a scratch held lets go; one that stays stays
		scratchHeld = stripScratch = repeatScratch = false;
		repeatHeld = false;
		touched = -1;
		lowerHeld = -1;
		recHeld = false;  // (lot1512 resample)
		stepHeld = stepDupFrom = -1;  // (lot 0812F recolte)
		for (int i = 0; i < push::kPadCount; i++)
			if (padHeld[i]) {
				padHeld[i] = false;
				engine.sliceRelease(i % push::kPadCols);
				engine.sliceRelease(sel());  // (lot2012 recolte2) SLICES past 8: the pads are its
			}
		for (bool& s : sceneDown)
			s = false;
		stripTouched = false;
		guide.release();
	}

	// --- Browse: the eight scenes ---------------------------------------------------------
	int browseCount() const { return kScenes; }
	int browseCurrent() const { return current; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const {
		std::snprintf(id, idSize, "%s", session::sceneTag(index));
		std::snprintf(name, nameSize, "%s", scene[index].used ? "scene" : "empty");
	}
	void browseLoad(int index) { askScene(index, true); }

	// --- the bank (User) ----------------------------------------------------------------
	void userCapture() {
		std::memcpy(userSnap.knob, engine.knob, sizeof(userSnap.knob));
		for (int t = 0; t < kTracks; t++) {
			userSnap.bars[t] = engine.track[t].bars;
			userSnap.recBars[t] = engine.track[t].take.recBars;
			userSnap.playing[t] = engine.track[t].playing;
		}
		for (int s = 0; s < kScenes; s++)
			userSnap.scene[s] = scene[s];
		std::memcpy(userSnap.lane, engine.lane, sizeof(userSnap.lane));  // (lot 0812G recolte2)
		userSnap.lanes = true;
	}
	/// Audio thread, after the module swapped the takes in: the rest of the snapshot.
	void userApply() {
		float own[pFModel0 - kSnapV9Knobs];  // (lot1512 resample, nuit) the module's: MUTED TAKE, MORPH, AUDIO UNDO
		std::memcpy(own, engine.knob + kSnapV9Knobs, sizeof(own));
		std::memcpy(engine.knob, userIn.knob, sizeof(userIn.knob));  // (lot2012 filtres3) the tracks' MODEL with them
		std::memcpy(engine.knob + kSnapV9Knobs, own, sizeof(own));
		for (int t = 0; t < kTracks; t++) {
			engine.track[t].bars = clampi(userIn.bars[t], 1, kMaxFileBars);
			bool play = userIn.playing[t] && !engine.track[t].take.empty();
			engine.askPlay(t, play, true, false);  // (v2) no fade
		}
		for (int s = 0; s < kScenes; s++)
			scene[s] = userIn.scene[s];
		if (userIn.lanes)  // (lot 0812G recolte2) its steps (an entry of before: as they are)
			for (int t = 0; t < kTracks; t++) {
				std::memcpy(engine.lane[t], userIn.lane[t], sizeof(engine.lane[t]));
				engine.laneChanged(t);
			}
		current = -1;
		applyRack();  // (2026-11-05)
		for (int t = 0; t < kTracks; t++)
			engine.resync(t);
	}
	/// (2026-11-05) Version 2: the controls of the live batch (RACK NRG, KEEP,
	/// START) after the 72 of version 1; a version 1 entry reads them at their
	/// defaults.
	static constexpr int kSnapV1Knobs = kGlobalBase + 8;
	/// (2026-11-05, sound batch) Version 3: SEND A / SEND B of each track after
	/// the controls of version 2 (read at 0 from a version 2 entry).
	/// (2026-11-05, son) Version 4: PITCH of each track after the sends; a
	/// version 2 or 3 entry reads it at its default (follows).
	static constexpr int kSnapV2Knobs = kTrackExtraBase + 2 * kTracks;
	static constexpr int kSnapV3Knobs = kTrackExtraBase + 4 * kTracks;
	/// (2026-11-13, ultime) Version 5: SLICES, TRANSPOSE, PLAY after PITCH; a
	/// version 4 entry reads them at their defaults.
	static constexpr int kSnapV4Knobs = kTrackExtraBase + 5 * kTracks;
	/// (v1 coherence) Version 6: SEND C, SEND D after PLAY; a version 5 entry reads them at 0.
	static constexpr int kSnapV5Knobs = kParamCountOld;
	/// (v2) Version 7: FADE after SEND D; a version 6 entry reads it off.
	static constexpr int kSnapV6Knobs = kTrackExtraBase + 10 * kTracks;
	/// (v6) Version 8: QUANT after FADE; a version 7 entry reads it at "bar".
	static constexpr int kSnapV7Knobs = kTrackExtraBase + 11 * kTracks;
	/// (lot1512 resample) Version 9: THRU after QUANT; a version 8 entry reads it off.
	static constexpr int kSnapV8Knobs = kTrackExtraBase + 12 * kTracks;
	/// (lot1512 resample, nuit) MUTED TAKE is the module's, not a snapshot's:
	/// version 9 stops before it, a recall keeps it.
	static constexpr int kSnapV9Knobs = pMuteTake;
	/// (29/12) The ENV of track `t` is on its own filter (ORIG), where it was not heard before.
	static bool envOnOrig(const float* knob, int t) { return core::ownFilterModel(knob[pFModel(t)]) == 0; }
	/// What a patch says when one is ("envOrig"): one that does not say it was made before, its ENV on ORIG at 0.
	bool envOrigUsed() const {
		for (int t = 0; t < kTracks; t++)
			if (envOnOrig(engine.knob, t) && engine.knob[pFEnv(t)] != 0.f)
				return true;
		return false;
	}
	static std::string snapText(const Snap& s) {
		std::string out = "recolteU A";  // (lot1512 resample, nuit) A: + the scenes' settings and the steps' TAKE, last
		char b[48];
		for (int i = 0; i < kSnapV9Knobs; i++) {
			std::snprintf(b, sizeof(b), " %.6g", static_cast<double>(s.knob[i]));
			out += b;
		}
		for (int t = 0; t < kTracks; t++) {
			std::snprintf(b, sizeof(b), " %d %d %d", s.bars[t], s.recBars[t], s.playing[t] ? 1 : 0);
			out += b;
		}
		for (int i = 0; i < kScenes; i++) {
			std::snprintf(b, sizeof(b), " %d %d %d", s.scene[i].used ? 1 : 0, s.scene[i].play, s.scene[i].mute);
			out += b;
		}
		// (lot 0812G recolte2) The steps, after everything a reader of before reads
		// (it stops there): " L", the 32 scenes' lane masks, how many steps,
		// then each step set: scene (-1 = the tracks' own) track step slice
		// flags vol filt prob cond slide. Still "recolteU 8".
		if (s.lanes) {
			out += " L";
			int n = 0;
			for (int i = 0; i < kScenes; i++) {
				std::snprintf(b, sizeof(b), " %d", s.scene[i].laneMask);
				out += b;
			}
			auto each = [&](auto&& f) {
				for (int i = -1; i < kScenes; i++)
					for (int t = 0; t < kTracks; t++)
						for (int k = 0; k < kLaneSteps; k++) {
							const LaneStep& q = i < 0 ? s.lane[t][k] : s.scene[i].lane[t][k];
							if ((i < 0 || ((s.scene[i].laneMask >> t) & 1u)) && !(q == LaneStep{}))
								f(i, t, k, q);
						}
			};
			each([&](int, int, int, const LaneStep&) { n++; });
			std::snprintf(b, sizeof(b), " %d", n);
			out += b;
			each([&](int i, int t, int k, const LaneStep& q) {
				std::snprintf(b, sizeof(b), " %d %d %d %d %d %.9g %.9g %d %d %d", i, t, k, q.slice, q.flags, static_cast<double>(q.vol),
				              static_cast<double>(q.filt), q.prob, q.cond, q.glide);
				out += b;
			});
			// (lot1512 resample, nuit) Version A, after everything a reader of
			// before reads: " X", how many, then "scene track step take" for each
			// step that plays another track (scene -1 = the tracks' own).
			int nx = 0;
			each([&](int, int, int, const LaneStep& q) { nx += q.take >= 0 ? 1 : 0; });
			std::snprintf(b, sizeof(b), " X %d", nx);
			out += b;
			each([&](int i, int t, int k, const LaneStep& q) {
				if (q.take < 0)
					return;
				std::snprintf(b, sizeof(b), " %d %d %d %d", i, t, k, q.take);
				out += b;
			});
			int np = 0;  // (lot 29) " P", how many, then "scene track step part": the steps GEN wrote (none: the text of before)
			each([&](int, int, int, const LaneStep& q) { np += q.part ? 1 : 0; });
			if (np) {
				std::snprintf(b, sizeof(b), " P %d", np);
				out += b;
				each([&](int i, int t, int k, const LaneStep& q) {
					if (!q.part)
						return;
					std::snprintf(b, sizeof(b), " %d %d %d %d", i, t, k, q.part);
					out += b;
				});
			}
		}
		// (lot1512 resample, nuit) Version A: " K", how many scenes hold settings,
		// then for each: scene, its MORPH settings away from their default
		// (count, then id value), its GRAINS and deformations (8 x 7 values).
		{
			const bool* mm = morphMask();
			int nk = 0;
			for (int i = 0; i < kScenes; i++)
				nk += s.scene[i].used && s.scene[i].knobs ? 1 : 0;
			std::snprintf(b, sizeof(b), " K %d", nk);
			out += b;
			for (int i = 0; i < kScenes; i++) {
				const Scene& c = s.scene[i];
				if (!c.used || !c.knobs)
					continue;
				int n = 0;
				for (int j = 0; j < kParamCount; j++)
					n += mm[j] && c.knob[j] != param(j).def ? 1 : 0;
				std::snprintf(b, sizeof(b), " %d %d", i, n);
				out += b;
				for (int j = 0; j < kParamCount; j++)
					if (mm[j] && c.knob[j] != param(j).def) {
						std::snprintf(b, sizeof(b), " %d %.6g", j, static_cast<double>(c.knob[j]));
						out += b;
					}
				for (int t = 0; t < kTracks; t++)
					for (int g = GR_SIZE; g < GR_ALL; g++) {
						std::snprintf(b, sizeof(b), " %.6g", static_cast<double>(c.grain[t][g]));
						out += b;
					}
			}
		}
		// (lot2012 filtres3) The tracks' filter MODEL, last, when one is not ORIG:
		// " M" and eight (a reader of before stops before it; absent: ORIG).
		bool anyModel = false;
		for (int t = 0; t < kTracks; t++)
			anyModel = anyModel || s.knob[pFModel(t)] != 0.f;
		if (anyModel) {
			out += " M";
			for (int t = 0; t < kTracks; t++) {
				std::snprintf(b, sizeof(b), " %d", core::ownFilterModel(s.knob[pFModel(t)]));
				out += b;
			}
		}
		// (lot2012 recolte2) The tracks' GRID, last, when one is BAR: " G" and eight (absent: LOOP).
		bool anyGrid = false;
		for (int t = 0; t < kTracks; t++)
			anyGrid = anyGrid || s.knob[pGrid(t)] > 0.5f;
		if (anyGrid) {
			out += " G";
			for (int t = 0; t < kTracks; t++)
				out += s.knob[pGrid(t)] > 0.5f ? " 1" : " 0";
		}
		// (corrfiltres) The tracks' filter ENV, last, when one is not 0: " E" and eight. (29/12) The ones of
		// a track on ORIG apart, " V" and eight: before, an ENV without a MODEL was not heard (snapFromText).
		for (int orig = 0; orig < 2; orig++) {
			bool any = false;
			for (int t = 0; t < kTracks; t++)
				any = any || (envOnOrig(s.knob, t) == (orig == 1) && s.knob[pFEnv(t)] != 0.f);
			if (!any)
				continue;
			out += orig ? " V" : " E";
			for (int t = 0; t < kTracks; t++) {
				std::snprintf(b, sizeof(b), " %.6g", envOnOrig(s.knob, t) == (orig == 1) ? static_cast<double>(s.knob[pFEnv(t)]) : 0.0);
				out += b;
			}
		}
		// (29/12) The tracks' shape, last, when one is not at rest: " H", how many, then the place in its block and the value.
		int nh = 0;
		for (int i = pShape0; i < kParamCount; i++)
			nh += s.knob[i] != param(i).def ? 1 : 0;
		if (nh) {
			std::snprintf(b, sizeof(b), " H %d", nh);
			out += b;
			for (int i = pShape0; i < kParamCount; i++)
				if (s.knob[i] != param(i).def) {
					std::snprintf(b, sizeof(b), " %d %.6g", i - pShape0, static_cast<double>(s.knob[i]));
					out += b;
				}
		}
		return out;
	}
	static bool snapFromText(const char* text, Snap& s) {
		if (!text || (std::strncmp(text, "recolteU 1", 10) && std::strncmp(text, "recolteU 2", 10) && std::strncmp(text, "recolteU 3", 10)
		              && std::strncmp(text, "recolteU 4", 10) && std::strncmp(text, "recolteU 5", 10) && std::strncmp(text, "recolteU 6", 10)
		              && std::strncmp(text, "recolteU 7", 10) && std::strncmp(text, "recolteU 8", 10) && std::strncmp(text, "recolteU 9", 10)
		              && std::strncmp(text, "recolteU A", 10)))
			return false;
		int knobs = text[9] == '1'   ? kSnapV1Knobs
		            : text[9] == '2' ? kSnapV2Knobs
		            : text[9] == '3' ? kSnapV3Knobs
		            : text[9] == '4' ? kSnapV4Knobs
		            : text[9] == '5' ? kSnapV5Knobs
		            : text[9] == '6' ? kSnapV6Knobs
		            : text[9] == '7' ? kSnapV7Knobs
		            : text[9] == '8' ? kSnapV8Knobs  // (lot1512 resample)
		                             : kSnapV9Knobs;
		const char* p = text + 10;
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
			s.knob[i] = i < knobs ? static_cast<float>(num()) : param(i).def;
		if (const char* m = std::strstr(text, " M ")) {  // (lot2012 filtres3) the tracks' MODEL (snapText, last)
			const char* q = m + 2;
			for (int t = 0; t < kTracks; t++) {
				char* e2 = nullptr;
				double v = std::strtod(q, &e2);
				if (e2 == q)
					break;
				q = e2;
				s.knob[pFModel(t)] = static_cast<float>(core::ownFilterModel(static_cast<float>(v)));
			}
		}
		if (const char* g = std::strstr(text, " G ")) {  // (lot2012 recolte2) the tracks' GRID (snapText, last)
			const char* q = g + 2;
			for (int t = 0; t < kTracks; t++) {
				char* e2 = nullptr;
				double v = std::strtod(q, &e2);
				if (e2 == q)
					break;
				q = e2;
				s.knob[pGrid(t)] = v > 0.5 ? 1.f : 0.f;
			}
		}
		for (int orig = 0; orig < 2; orig++) {  // (corrfiltres) the tracks' filter ENV (snapText, last); (29/12) an " E" of a track on ORIG: not heard then, not now
			const char* m = std::strstr(text, orig ? " V " : " E ");
			if (!m)
				continue;
			const char* q = m + 2;
			for (int t = 0; t < kTracks; t++) {
				char* e2 = nullptr;
				float v = static_cast<float>(std::strtod(q, &e2));
				if (e2 == q)
					break;
				q = e2;
				if (envOnOrig(s.knob, t) == (orig == 1))
					s.knob[pFEnv(t)] = std::isfinite(v) ? std::fmin(1.f, std::fmax(-1.f, v)) : 0.f;
			}
		}
		if (const char* m = std::strstr(text, " H ")) {  // (29/12) the tracks' shape (snapText, last)
			char* e2 = nullptr;
			const char* q = m + 2;
			const long n = std::strtol(q, &e2, 10);
			for (long j = 0; j < n && e2 != q; j++) {
				q = e2;
				const long i = std::strtol(q, &e2, 10);
				if (e2 == q)
					break;
				q = e2;
				const float v = static_cast<float>(std::strtod(q, &e2));
				if (e2 != q && i >= 0 && i < kParamCount - pShape0)
					s.knob[pShape0 + i] = core::shape::clampCtl(shapeCtl(pShape0 + static_cast<int>(i)), v);
			}
		}
		for (int t = 0; t < kTracks; t++) {
			s.bars[t] = clampi(static_cast<int>(num()), 1, kMaxFileBars);  // (2026-12-11) a long file: more than 16
			s.recBars[t] = clampi(static_cast<int>(num()), 0, kMaxFileBars);
			s.playing[t] = num() > 0.5;
		}
		for (int i = 0; i < kScenes; i++) {
			if (i >= 8) {  // (patterns32) an entry of before holds eight: the others empty
				const char* q = p;
				while (*q == ' ')
					q++;
				if (!*q) {
					for (int e = i; e < kScenes; e++)
						s.scene[e] = Scene();
					break;
				}
			}
			s.scene[i].used = num() > 0.5;
			s.scene[i].play = static_cast<uint8_t>(num());
			s.scene[i].mute = static_cast<uint8_t>(num());
		}
		// (lot 0812G recolte2) The steps, when the entry has them.
		s.lanes = false;
		for (Scene& c : s.scene) {
			c.laneMask = 0;
			c.knobs = false;  // (lot1512 resample, nuit) an entry before A: no settings
		}
		if (!ok)
			return false;
		while (*p == ' ')
			p++;
		if (*p == 'K')  // (lot1512 resample, nuit) A without steps
			return snapSettings(p, s, num) && ok;
		if (*p != 'L')
			return true;
		p++;
		s.lanes = true;
		for (int t = 0; t < kTracks; t++)
			for (int k = 0; k < kLaneSteps; k++)
				s.lane[t][k] = LaneStep{};
		for (Scene& c : s.scene) {
			c.laneMask = static_cast<uint8_t>(clampi(static_cast<int>(num()), 0, 255));
			for (int t = 0; t < kTracks; t++)
				for (int k = 0; k < kLaneSteps; k++)
					c.lane[t][k] = LaneStep{};
		}
		int n = clampi(static_cast<int>(num()), 0, (kScenes + 1) * kTracks * kLaneSteps);
		for (int j = 0; j < n && ok; j++) {
			int i = clampi(static_cast<int>(num()), -1, kScenes - 1);
			int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
			int k = clampi(static_cast<int>(num()), 0, kLaneSteps - 1);
			readStep(i < 0 ? s.lane[t][k] : s.scene[i].lane[t][k], num);
		}
		// (lot1512 resample, nuit) Version A: the steps' TAKE, then the scenes' settings.
		while (*p == ' ')
			p++;
		if (ok && *p == 'X') {
			p++;
			int nx = clampi(static_cast<int>(num()), 0, (kScenes + 1) * kTracks * kLaneSteps);
			for (int j = 0; j < nx && ok; j++) {
				int i = clampi(static_cast<int>(num()), -1, kScenes - 1);
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				int k = clampi(static_cast<int>(num()), 0, kLaneSteps - 1);
				int v = clampi(static_cast<int>(num()), -1, kTracks - 1);
				(i < 0 ? s.lane[t][k] : s.scene[i].lane[t][k]).take = static_cast<int8_t>(v == t ? -1 : v);
			}
			while (*p == ' ')
				p++;
		}
		if (ok && *p == 'P') {  // (lot 29) PART
			p++;
			int np = clampi(static_cast<int>(num()), 0, (kScenes + 1) * kTracks * kLaneSteps);
			for (int j = 0; j < np && ok; j++) {
				int i = clampi(static_cast<int>(num()), -1, kScenes - 1);
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				int k = clampi(static_cast<int>(num()), 0, kLaneSteps - 1);
				(i < 0 ? s.lane[t][k] : s.scene[i].lane[t][k]).part = static_cast<uint8_t>(clampi(static_cast<int>(num()), 0, 255));
			}
			while (*p == ' ')
				p++;
		}
		if (ok && *p == 'K')
			return snapSettings(p, s, num) && ok;
		return ok;
	}
	/// (lot1512 resample, nuit) Version A's " K" (snapText): the scenes' settings for MORPH.
	template <typename Num>
	static bool snapSettings(const char*& p, Snap& s, Num&& num) {
		p++;
		int nk = clampi(static_cast<int>(num()), 0, kScenes);
		for (int j = 0; j < nk; j++) {
			Scene& c = s.scene[clampi(static_cast<int>(num()), 0, kScenes - 1)];
			for (int i = 0; i < kParamCount; i++)
				c.knob[i] = param(i).def;
			int n = clampi(static_cast<int>(num()), 0, kParamCount);
			for (int a = 0; a < n; a++) {
				int id = static_cast<int>(num());
				double v = num();
				if (id >= 0 && id < kParamCount && morphable(id) && std::isfinite(v))
					c.knob[id] = std::max(param(id).min, std::min(param(id).max, static_cast<float>(v)));
			}
			for (int t = 0; t < kTracks; t++) {
				for (int g = GR_SIZE; g < GR_ALL; g++) {
					const double v = num();
					c.grain[t][g] = std::isfinite(v) ? clamp01(static_cast<float>(v)) : grainDefault(g);
				}
				for (int g = GN_ON; g < GR_EVERY; g++)
					c.grain[t][g] = grainDefault(g);
			}
			c.knobs = true;
		}
		return true;
	}

	// --- (2026-11-05) the LIVE page (core/Live.hpp): the eight encoders of Note -------------
	bool livePage() const { return mode == MODE_NOTE && devPage == 0; }
	/// What LIVE encoder `i` turns: the setting it was given (a track's own:
	/// "3:Level"), or its own (the selected track's Note control `i`).
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		return m ? m->ref : i < core::kLiveSlots ? noteParam(sel(), i) : -1;  // page 2: nothing of its own
	}
	/// Push Core's console (or the panel): LIVE encoder `i`, as Note turns it.
	void liveEncoder(int i, int delta, bool fine) {
		int id = liveParam(i);
		if (isInsMod(id)) {  // (ultime v2) a main setting of a track's insert
			keepGesture(1000 + id, "insert setting");
			insModTurn(id, delta, fine);
			return;
		}
		if (isGrRef(id)) {  // (r1) GRAINS
			keepGesture(1000 + id, nameOf(id));
			turn(id, delta, fine);
			return;
		}
		if (id < 0 || id >= kParamCount)
			return;
		keepGesture(1000 + id, nameOf(id));
		turn(id, delta, fine);
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		int id = liveParam(i);
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i))
			core::Live::nameOf(*m, name, ns);
		else
			std::snprintf(name, ns, "%s", id >= 0 ? nameOf(id) : core::Live::page2(i) ? "--" : "");
		if (id >= 0)
			valueText(id, value, vs);
		else
			std::snprintf(value, vs, "--");
		return liveSet.target(i);
	}
	void liveTouch(int i, bool down) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		liveSet.touch(i, down && livePage() && !shift);
		if (!down || !livePage() || shift || !deleteHeld)
			return;
		char msg[48];
		if (liveSet.assigned(i)) {
			keep("LIVE back", 0);
			liveSet.reset(i);
		}
		liveSet.assignedText(i, modTable(), nameOf(noteParam(sel(), i)), msg, sizeof(msg));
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
	/// Learning: the control of a tab (its id) takes the place.
	bool liveLearn(int ref) {
		if (ref < 0 || !liveSet.learnWants(modTable(), ref))
			return false;
		char msg[48];
		keep("LIVE", 0);
		liveSet.learnTurn(modTable(), ref);
		liveSet.assignedText(liveSet.lastLearned, modTable(), "", msg, sizeof(msg));
		guide.say("%s", msg);
		return true;
	}
	/// The right-click menu's ask (UI thread), taken on the audio thread.
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		keep("LIVE", 0);
		liveSet.applyAsk(s, index, modTable());
		char msg[48];
		liveSet.askText(s, modTable(), s < core::kLiveSlots ? nameOf(noteParam(sel(), s)) : "", msg, sizeof(msg));
		guide.say("%s", msg);
	}

	// --- (2026-11-05) the editor of the panel (core/Editor.hpp) -------------------------------
	/// Audio thread: what the panel asked, in order, each with its Undo (a
	/// drag of the mouse = one entry, as a gesture of an encoder).
	int takeEditorAsks() {
		core::EditAsk e;
		int n = 0;
		while (editor.take(e)) {
			editorAsk(e);
			n++;
		}
		return n;
	}
	void editorSet(int ref, float v) {
		if (ref >= kEditChain && ref < kEditChain + CH_COUNT) {
			int s = chainEdited(), next = sceneChain.next(s), times = sceneChain.times(s);
			int x = std::isfinite(v) ? static_cast<int>(std::lround(v)) : -1;
			if (ref == kEditChain + CH_NEXT)
				next = clampi(x, -1, kScenes - 1);
			else
				times = clampi(x, 1, core::kChainBarsMax);
			sceneChain.set(s, next, times, core::kChainBarsMax);
			return;
		}
		if (ref >= kEditGrain && ref < kEditGrain + kTracks * GR_COUNT) {  // (r1) GRAINS
			int t = (ref - kEditGrain) / GR_COUNT, g = (ref - kEditGrain) % GR_COUNT;
			v = std::isfinite(v) ? clamp01(v) : kGrainDefaults[g];
			engine.grain[t][g] = g == GR_ON ? std::round(v) : v;
			return;
		}
		if (ref >= kEditDeform && ref < kEditDeformEnd) {  // (lot 0812H) CRUSH RING COMB WOW
			int t = (ref - kEditDeform) / (GR_ALL - GR_CRUSH), g = GR_CRUSH + (ref - kEditDeform) % (GR_ALL - GR_CRUSH);
			engine.grain[t][g] = std::isfinite(v) ? clamp01(v) : 0.f;
			return;
		}
		if (ref == kEditSliceAmt) {  // (v10)
			sliceAmt = std::isfinite(v) ? clamp01(v) : 0.5f;
			return;
		}
		if (ref >= kEditDuck && ref < kEditMore) {
			v = std::isfinite(v) ? v : 0.f;
			if (ref < kEditStyle)
				(ref - kEditDuck == DK_DEPTH ? ducker.depth : ducker.rel) = clamp01(v);
			else if (ref == kEditStyle)
				stepStyle = clampi(static_cast<int>(std::lround(v)), 0, core::rackgen::kGenres) - 1;
			else if (ref == kEditVelVol)
				engine.velVol = clamp01(v);
			else if (ref == kEditStretch)
				sliceStretch = v > 0.5f;
			else
				engine.setVary(ref - kEditVary, clamp01(v));
			return;
		}
		if (ref >= kEditGene && ref < kEditGeneEnd) {  // (moteurs) GENES
			const int n = GR_EVERY - GN_ON, t = (ref - kEditGene) / n, g = GN_ON + (ref - kEditGene) % n;
			v = std::isfinite(v) ? clamp01(v) : grainDefault(g);
			engine.grain[t][g] = grainSwitch(g) ? std::round(v) : v;
			return;
		}
		if (ref >= kEditFileBpm && ref < kEditFileEnd) {  // (2026-12-11, long WAV) under 30 = RAW
			int t = ref - kEditFileBpm;
			if (!std::isfinite(v))
				return;
			if (v < recolte::kFileBpmMin)
				engine.setFileTempo(t, engine.track[t].take.fileBpm, true);
			else
				engine.setFileTempo(t, std::min(v, recolte::kFileBpmMax), false);
			return;
		}
		if (ref >= kEditLfo && ref < kEditEnd) {  // (v10) the LFO of MOD
			int x = std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0;
			switch (ref - kEditLfo) {
				case core::ModLfo::K_RATE: routeLfo.rate = clampi(x, 0, core::ModLfo::kRates - 1); break;
				case core::ModLfo::K_SHAPE: routeLfo.shape = clampi(x, 0, core::ModLfo::kShapes - 1); break;
				default: routeLfo.sync = x > 0; break;
			}
			return;
		}
		if (ref < 0 || ref >= kParamCount)
			return;
		const ParamDef& d = param(ref);
		v = std::isfinite(v) ? v : d.def;
		if (d.stepped)
			v = std::round(v);
		k(ref) = v < d.min ? d.min : (v > d.max ? d.max : v);
		changed(ref);
	}
#ifdef PUSHRACK_APP
	// --- (app) the steps of its page (core/AppSteps.hpp): a line a loop. "cu" the slice (-1: the loop as it is), "tk" the
	// loop it plays (-1: its own), "lv" and "fi" its volume and its filter, 0..1 as the page draws them, or none ------
	enum AppWord { AW_ON, AW_SLICE, AW_TAKE, AW_REV, AW_HALF, AW_STUT, AW_CUT, AW_PROB, AW_COND, AW_SLIDE, AW_VOL, AW_FILTER, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"cu", 1.f}, {"tk", 1.f}, {"rv", 1.f}, {"hf", 1.f}, {"st", 1.f}, {"ct", 1.f}, {"p", 1.f}, {"c", 1.f}, {"sl", 1.f},
	    {"lv", 0.001f}, {"fi", 0.0005f}};
	static constexpr const char* kAppLines[8] = {"T0", "T1", "T2", "T3", "T4", "T5", "T6", "T7"};
	static_assert(kTracks == 8 && kLaneSteps <= 128, "a line a loop");
	static constexpr int kAppKey = 128;  // EditorLink::lockStep from the page: the loop + 1, the step
	LaneStep appWas[kTracks][kLaneSteps];  // the steps before the gesture appWasOf
	int appWasOf = -1;
	void appStep(const core::EditAsk& e) {
		const int t = e.element, i = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (t < 0 || t >= kTracks || i < 0 || i >= kLaneSteps)
			return;
		if (e.a == appcore::kLineMute || e.a == appcore::kLineSolo) {
			if (e.a == appcore::kLineMute && (kv(pT(t, T_MUTE)) > 0.5f) != (v != 0))
				muteTrack(t);
			else if (e.a == appcore::kLineSolo && engine.solo[t] != (v != 0))
				soloTrack(t);
			return;
		}
		if (e.a == appcore::kStepEnd)
			return;  // as many steps as its bars and its GRID say (engine.laneN)
		if (appWasOf != e.gesture) {
			appWasOf = e.gesture;
			std::memcpy(static_cast<void*>(appWas), engine.lane, sizeof(appWas));
		}
		keepGesture(e.gesture, "steps");
		LaneStep& s = engine.lane[t][i];
		const auto flag = [&](int f) { s.flags = static_cast<uint8_t>(v ? s.flags | f : s.flags & ~f); };
		switch (e.a) {
			case appcore::kStepClear: s = LaneStep{}; break;
			case appcore::kStepCopy:
				if (v >= 0 && v / 128 < kTracks && v % 128 < kLaneSteps) {
					s = appWas[v / 128][v % 128];
					if (s.take == t)
						s.take = -1;
				}
				break;
			case AW_ON:
				if (!v)
					s = LaneStep{};
				else if (!s.on())
					s.slice = static_cast<int8_t>(sliceOfStep(t, i));
				break;
			case AW_SLICE: s.slice = static_cast<int8_t>(clampi(v, -1, engine.nSl(t) - 1)), s.part = 0; break;
			case AW_TAKE: s.take = static_cast<int8_t>(v == t ? -1 : clampi(v, -1, kTracks - 1)); break;
			case AW_REV: flag(LF_REV); break;
			case AW_HALF: flag(LF_HALF); break;
			case AW_STUT: flag(LF_STUT); break;
			case AW_CUT: flag(LF_CUT); break;
			case AW_PROB: s.prob = static_cast<uint8_t>(clampi(v, 0, 100)); break;
			case AW_COND: s.cond = static_cast<uint8_t>(clampi(v, 0, core::kTrigConds - 1)); break;  // its page lists core::TrigCond
			case AW_SLIDE: s.glide = v ? 1 : 0; break;
			case AW_VOL: s.vol = v == appcore::kNoWord ? kLaneNoVol : volStore(t, static_cast<float>(v) * 0.001f); break;
			case AW_FILTER: s.filt = v == appcore::kNoWord ? kLaneNoFilt : filtStore(t, static_cast<float>(v) * 0.001f - 1.f); break;
			default: break;
		}
		engine.laneChanged(t);
	}
	/// LEVEL or FILTER of the loop on one step (EA_LOCK), or as on the others again: no other setting is kept by a step.
	void appLock(const core::EditAsk& e) {
		const int t = e.b / kAppKey - 1, i = e.b % kAppKey;
		if (e.b < kAppKey || t >= kTracks || i >= kLaneSteps)
			return;
		const bool vol = e.a == pT(t, T_LEVEL);
		if (!vol && e.a != pT(t, T_FILTER)) {
			guide.say("A step keeps LEVEL and FILTER only");
			return;
		}
		keepGesture(e.gesture, "step");
		LaneStep& s = engine.lane[t][i];
		const bool none = e.op == core::EA_UNLOCK || !std::isfinite(e.v);
		if (vol)
			s.vol = none ? kLaneNoVol : volStore(t, e.v);
		else
			s.filt = none ? kLaneNoFilt : filtStore(t, e.v);
		engine.laneChanged(t);
	}
	/// With the editor's values: the locks of the step the page has open, its steps while it is up.
	void publishSteps() {
		const int key = editor.lockPass(0, -1), ot = key / kAppKey - 1, oi = key % kAppKey;
		const bool open = key >= kAppKey && ot < kTracks && oi < kLaneSteps;
		int used = 0;
		if (open) {
			const LaneStep& s = engine.lane[ot][oi];
			if (s.vol >= 0.f)
				editor.showLock(used++, pT(ot, T_LEVEL), volPlayed(ot, s.vol), s.vol);
			if (s.filt > -1.5f)
				editor.showLock(used++, pT(ot, T_FILTER), filtPlayed(ot, s.filt), s.filt);
		}
		editor.showLocksEnd(open ? key : -1, used);
		appcore::StepsBoard& b = editor.steps;
		if (!b.asked())
			return;
		for (int t = 0; t < kTracks; t++) {
			for (int i = 0; i < kLaneSteps; i++) {
				const LaneStep& s = engine.lane[t][i];
				const auto put = [&](int w, int v) { b.put(t, i, w, v); };
				put(AW_ON, s.on()), put(AW_SLICE, s.slice), put(AW_TAKE, s.take), put(AW_REV, (s.flags & LF_REV) != 0), put(AW_HALF, (s.flags & LF_HALF) != 0);
				put(AW_STUT, (s.flags & LF_STUT) != 0), put(AW_CUT, (s.flags & LF_CUT) != 0), put(AW_PROB, s.prob), put(AW_COND, s.cond), put(AW_SLIDE, s.glide != 0);
				put(AW_VOL, s.vol >= 0.f ? static_cast<int>(std::lround(volPlayed(t, s.vol) * 1000.f)) : appcore::kNoWord);
				put(AW_FILTER, s.filt > -1.5f ? static_cast<int>(std::lround((filtPlayed(t, s.filt) + 1.f) * 1000.f)) : appcore::kNoWord);
			}
			const Track& tr = engine.track[t];
			b.lineIs(t, engine.laneN(t), tr.playing && engine.running && !tr.take.empty() ? engine.laneStepAt(t, tr.phase * engine.playFrames(t)) : -1, -1);
			b.lineSays(t, "", kv(pT(t, T_MUTE)) > 0.5f, engine.solo[t]);
		}
		b.shown();
	}
#endif
	void editorAsk(const core::EditAsk& e) {
		switch (e.op) {
#ifdef PUSHRACK_APP
			case core::EA_STEP: appStep(e); break;
			case core::EA_LOCK:
			case core::EA_UNLOCK: appLock(e); break;
#endif
			case core::EA_SET:
				if (e.a < 0 || e.a >= kEditMore)  // (r1) the GRAINS, (v10) SL AMT and the LFO, (lot 0812H) the deformations, (2026-12-11) File BPM too
					break;
				keepGesture(e.gesture, e.a < kParamCount      ? nameOf(e.a)
				                       : e.a >= kEditVary     ? "steps VARY"
				                       : e.a >= kEditVelVol   ? "Vel>Vol"
				                       : e.a >= kEditStyle    ? "STEPS style"
				                       : e.a >= kEditDuck     ? "DUCK"
				                       : e.a >= kEditGene     ? "genes"
				                       : e.a >= kEditFileBpm  ? "File BPM"
				                       : e.a >= kEditDeform   ? "deform"
				                       : e.a >= kEditLfo      ? "LFO"
				                       : e.a >= kEditSliceAmt ? "SL AMT"
				                       : e.a >= kEditGrain    ? "grains"
				                                              : "chain");
				editorSet(e.a, e.v);
				break;
			case core::EA_END: undo.endGesture(-1); break;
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
					case core::SC_CHAIN:
						if (e.element < 0 || sceneChain.next(i) != e.element)
							chainScenes(i, e.element);
						break;
					default: break;
				}
				break;
			}
			case core::EA_ACTION: panelAction(e.a, e.b); break;
			case core::EA_INSERT: {  // (2026-11-13, ultime) the insert of track `element` (one place: no POSITION)
				int t = clampi(e.element, 0, kTracks - 1);
				core::Insert& ins = engine.trackIns[t];
				uint8_t was = ins.s.fx;
				core::InsertState next = ins.s;
				if (e.a == -1 || !core::insertSet(next, e.a, e.v))
					break;
				keepGesture(e.gesture, e.a == -3 ? "insert" : e.a == -2 ? "MIX" : "insert setting");
				ins.s = next;
				if (ins.s.fx != was)
					insSay(t);
				break;
			}
			default: break;  // no steps, no jacks
		}
	}
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): the length of each loop, its file that keeps
	/// its own speed, the move of the scratch.
	enum MoreSet { MS_MOVE, MS_BARS = 10, MS_RAW = 30 };
	void appMore(appcore::MoreList& o) const {
		o.list("SCRATCH_MOVE", "Move", MS_MOVE, SC_COUNT, kScratchNames, SC_BABY, [this] { return scratchMove; });
		for (o.element = 0; o.element < kTracks; o.element++) {
			const int t = o.element;
			o.add(o.of("BARS"), "Length", 1.f, static_cast<float>(kMaxBars), 4.f, true, [this, t] { return static_cast<float>(engine.track[t].bars); }, o.sets(MS_BARS + t))
				.words = [](float v) { return std::to_string(static_cast<int>(std::lround(v))) + (v > 1.5f ? " bars" : " bar"); };
			o.toggle(o.of("RAW"), "Never Follow The Tempo", MS_RAW + t, false, [this, t] { return engine.track[t].take.raw; });
		}
		o.element = 0;
	}
	void appMoreSet(int k, float v) {
		const int n = static_cast<int>(std::lround(v));
		if (k == MS_MOVE) {
			scratchMove = clampi(n, 0, SC_COUNT - 1);
			engine.scratchMove(scratchMove);
		}
		else if (k >= MS_BARS && k < MS_BARS + kTracks)
			setBarsTo(k - MS_BARS, clampi(n, 1, kMaxBars));
		else if (k >= MS_RAW && k < MS_RAW + kTracks && (n > 0) != engine.track[k - MS_RAW].take.raw)
			fileRaw(k - MS_RAW, n > 0);
	}
#endif
#ifdef PUSHRACK_APP
	/// (app) What its page asks beyond the buttons of the panel (RecolteWidget::appDo). `arg`: the track, then the slice,
	/// the semitones + 64, the mark or the track copied to, then where, 0..10000 of the take.
	enum AppAct { AA_SLICE = 900, AA_PLACE, AA_KEYS, AA_KEYS_OFF, AA_NOTE, AA_MARK, AA_UNMARK, AA_MARK_TO, AA_COPY, AA_GIVE, AA_END };
	static int appArg(int t, int v = 0, int at = 0) { return (t & 15) | (v & 127) << 4 | (at & 16383) << 11; }
	void appAct(int a, int arg) {
		const int t = clampi(arg & 15, 0, kTracks - 1), v = arg >> 4 & 127, at = arg >> 11 & 16383;
		const Take& take = engine.track[t].take;
		const int n = engine.nSl(t), frame = static_cast<int>(static_cast<int64_t>(at) * take.frames / 10000);
		if (a == AA_KEYS_OFF) {
			appHeard();
			keysLeave();
			return;
		}
		if (take.empty()) {
			if (a == AA_NOTE || a == AA_SLICE || a == AA_PLACE) pluck(t, a == AA_NOTE ? v - 64 : v, 0.8f);
			guide.say("T%d is empty: New = capture", t + 1);
			return;
		}
		switch (a) {
			case AA_SLICE:    // the slice as recorded, by its number
			case AA_PLACE: {  // the one under `at`, of the loop as it is heard (NEW ORDER): its cuts are where the engine has them
				int j = clampi(v, 0, n - 1), rec = j;  // the same one, as it was recorded
				if (a == AA_PLACE) {
					const double tl = std::min(at, 9999) / 10000.0 * engine.playFrames(t);
					const int x = engine.sliceOfTl(t, engine.orderTl(t, tl)), s = engine.startSlice(t);
					j = engine.sliceOfTl(t, tl);
					rec = (engine.rev(t) ? n - 1 - x + s : x + s) % n;
				}
				engine.selected = t;
				if (!appHear && engine.keysTrack >= 0)
					keysLeave();
				appHeard();
				if (engine.kb(pOneShot(t)))
					engine.shot(t, rec);
				else if (!engine.running) {
					appHear = true;
					engine.keysTrack = t;
					engine.keysSlice = rec;
					engine.keysNote(0);
				}
				else
					engine.slice(t, a == AA_PLACE ? j : (engine.rev(t) ? n - 1 - j + engine.startSlice(t) : j - engine.startSlice(t) + n) % n, false);
				break;
			}
			case AA_KEYS: keysBegin(t, v); break;
			case AA_NOTE:
				if (keysOn() && engine.keysTrack == t)
					engine.keysNote(v - 64);
				break;
			case AA_MARK: {
				genes::Marks* m = engine.marksFor(take.gen);
				if (m && m->add(frame, take.frames))
					guide.say("T%d SPLICE %d marked", t + 1, m->n);
				else
					guide.say("T%d: no splice here (full, or too near)", t + 1);
				break;
			}
			case AA_UNMARK:
			case AA_MARK_TO: {
				genes::Marks* m = engine.marksFor(take.gen);
				if (!m || v >= m->n)
					break;
				const int was = m->at[v];
				m->removeNear(was);
				if (a == AA_UNMARK)
					guide.say("T%d: %d splices left", t + 1, m->n);
				else if (!m->add(frame, take.frames))
					m->add(was, take.frames);
				break;
			}
			case AA_COPY:
				engine.selected = t;
				duplicateTo(clampi(v, 0, kTracks - 1));
				break;
			case AA_GIVE: sliceCopy(t, clampi(v, 0, n - 1)); break;  // for FORET
			default: break;
		}
	}
#endif
	/// A button of the panel's editor: what the Push's button does, on the
	/// track `arg` the panel shows (the selection follows, as a pad does).
	void panelAction(int a, int arg) {
#ifdef PUSHRACK_APP
		if (a >= AA_SLICE && a < AA_END)
			return appAct(a, arg);
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(arg));
#endif
		int t = clampi(arg & 15, 0, kTracks - 1);
		switch (a) {
			case PA_NEW: engine.selected = t; capturePress(t); break;
			case PA_RETRO: retroPress(t); break;
			case PA_DUB: engine.selected = t; recordPress(t); break;
			case PA_PLAY: engine.selected = t; togglePlay(t, false); break;
			case PA_MUTE: muteTrack(t); break;
			case PA_SOLO: soloTrack(t); break;
			case PA_HALF: toggleKnob(pT(t, T_HALF), "HALF"); break;
			case PA_REV: toggleKnob(pT(t, T_REV), "REV"); break;
			case PA_STUTTER:
				// The panel has no button to hold: a click = on (as Shift + Repeat), again = off.
				repeatLatched = !engine.stutter;
				engine.setStutter(!engine.stutter);
				guide.say(engine.stutter ? "STUTTER stays (again = stop)" : "STUTTER off");
				break;
			case PA_MONITOR: toggleKnob(pG(G_MONITOR), "MONITOR IN"); break;
			case PA_LEN_DOWN: setBars(t, -1); break;
			case PA_LEN_UP: setBars(t, 1); break;
			case PA_CLEAR: clearTrack(t); break;
			case PA_USER_SAVE: userSaveAsked = true; break;
			case PA_SCRATCH:  // (reana3) as Shift + Repeat let go with Shift: it stays; again = off
				if (engine.scr.on() && engine.scr.held) {
					scratchLatched = false;
					engine.scratchEnd();
					guide.say("SCRATCH off");
				}
				else if (engine.scratchBegin(t, scratchMove)) {
					engine.selected = t;
					scratchLatched = true;
					guide.say("SCRATCH T%d %.9s again=off", t + 1, kScratchNames[scratchMove]);
				}
				else
					guide.say("SCRATCH: T%d not playing", t + 1);
				break;
			case PA_SCRATCH_MOVE:
				scratchMove = (scratchMove + 1) % SC_COUNT;
				engine.scratchMove(scratchMove);
				guide.say("SCRATCH move: %s", kScratchNames[scratchMove]);
				break;
			case PA_SLGEN: sliceAsk(t, 1); break;  // (v10)
			case PA_SLBACK: sliceAsk(t, -1); break;
			case PA_FILE_X2: fileTimes(t, 2.f); break;  // (2026-12-11, long WAV)
			case PA_FILE_HALF: fileTimes(t, 0.5f); break;
			case PA_FILE_RAW: fileRaw(t, !engine.track[t].take.raw); break;
			case PA_MARK: splice(t, true); break;  // (moteurs)
			case PA_UNMARK: splice(t, false); break;
			default: break;
		}
	}
	/// What the panel shows (the module, 30 times a second): nothing allocated.
	void publishEditor() {
		for (int id = 0; id < kParamCount; id++)
			editor.show(id, kv(id));
		int s = chainEdited();
		editor.show(kEditChain + CH_NEXT, static_cast<float>(sceneChain.next(s)));
		editor.show(kEditChain + CH_BARS, static_cast<float>(sceneChain.times(s)));
		for (int t = 0; t < kTracks; t++)  // (r1) GRAINS
			for (int g = 0; g < GR_COUNT; g++)
				editor.show(kEditGrain + t * GR_COUNT + g, engine.grain[t][g]);
		for (int t = 0; t < kTracks; t++)  // (lot 0812H) CRUSH RING COMB WOW
			for (int g = GR_CRUSH; g < GR_ALL; g++)
				editor.show(kEditDeform + t * (GR_ALL - GR_CRUSH) + (g - GR_CRUSH), engine.grain[t][g]);
		for (int t = 0; t < kTracks; t++)  // (moteurs) GENES
			for (int g = GN_ON; g < GR_EVERY; g++)
				editor.show(kEditGene + t * (GR_EVERY - GN_ON) + (g - GN_ON), engine.grain[t][g]);
		editor.show(kEditSliceAmt, sliceAmt);  // (v10)
		editor.show(kEditDuck + DK_DEPTH, ducker.depth);
		editor.show(kEditDuck + DK_REL, ducker.rel);
		editor.show(kEditStyle, static_cast<float>(stepStyle + 1));
		editor.show(kEditVelVol, engine.velVol);
		editor.show(kEditStretch, sliceStretch ? 1.f : 0.f);
		for (int t = 0; t < kTracks; t++)
			editor.show(kEditVary + t, engine.laneVary[t]);
		for (int t = 0; t < kTracks; t++) {  // (2026-12-11, long WAV)
			const Take& fk = engine.track[t].take;
			editor.show(kEditFileBpm + t, !fk.isFile() ? -1.f : fk.raw ? 0.f : fk.fileBpm);
		}
		editor.show(kEditLfo + core::ModLfo::K_RATE, static_cast<float>(routeLfo.rate));
		editor.show(kEditLfo + core::ModLfo::K_SHAPE, static_cast<float>(routeLfo.shape));
		editor.show(kEditLfo + core::ModLfo::K_SYNC, routeLfo.sync ? 1.f : 0.f);
		editor.pushPage.store(panelPage(devPage), std::memory_order_relaxed);
		editor.pushElement.store(sel(), std::memory_order_relaxed);
		int play = 0, mute = 0, solo = 0, half = 0, rev = 0, rec = 0, dub = 0;
		for (int t = 0; t < kTracks; t++) {
			play |= engine.goingOn(t) ? 1 << t : 0;  // (v2)
			mute |= kv(pT(t, T_MUTE)) > 0.5f ? 1 << t : 0;
			solo |= engine.solo[t] ? 1 << t : 0;
			half |= engine.half(t) ? 1 << t : 0;
			rev |= engine.rev(t) ? 1 << t : 0;
			rec |= capturing(t) ? 1 << t : 0;
			dub |= engine.dub.on && engine.dub.track == t ? 1 << t : 0;
		}
		editor.showAction(PA_PLAY, play);
		editor.showAction(PA_MUTE, mute);
		editor.showAction(PA_SOLO, solo);
		editor.showAction(PA_HALF, half);
		editor.showAction(PA_REV, rev);
		editor.showAction(PA_NEW, rec);
		editor.showAction(PA_DUB, dub);
		editor.showAction(PA_STUTTER, engine.stutter);
		editor.showAction(PA_SCRATCH, engine.scr.on() && engine.scr.held);  // (reana3)
		editor.showAction(PA_MONITOR, kv(pG(G_MONITOR)) > 0.5f);
		for (int i = 0; i < kScenes; i++)
			editor.showChain(i, sceneChain.next(i));
		for (core::Insert& ti : engine.trackIns)  // (2026-11-13, ultime) for the panel's insert pages
			ti.publish();
#ifdef PUSHRACK_APP
		publishSteps();
#endif
	}
	/// (2026-11-05) Nothing to play yet: every track empty, nothing captured.
	bool machineEmpty() const {
		if (engine.cap_.armed || engine.cap_.active || engine.copy.dst >= 0)
			return false;
		for (const Track& tr : engine.track)
			if (!tr.take.empty())
				return false;
		return true;
	}

	// --- the Push view ------------------------------------------------------------------
	bool capturing(int t) const { return (engine.cap_.armed || engine.cap_.active) && engine.cap_.track == t; }
	bool muted(int t) const { return !engine.audible(t); }
	void renderPads(core::Canvas& cv) const {
		bool blink = (static_cast<int>(engine.tick / 6) & 1) == 0;
		if (mode == MODE_TRACK) {
			for (int t = 0; t < kTracks; t++) {
				bool m = kv(pT(t, T_MUTE)) > 0.5f;
				cv.setPad(0, t, m ? PushColor::Red : PushColor::RedDark);
				cv.setPad(1, t, engine.solo[t] ? PushColor::Yellow : PushColor::DarkGrey);
				float lv = kv(pT(t, T_LEVEL));
				for (int r = 2; r < 8; r++)
					cv.setPad(r, t, lv >= (r - 1) / 6.f - 0.02f ? shadeOf(t, t == sel() ? 0.9f : 0.5f) : PushColor::Off);
			}
			return;
		}
		if (stepsOpen()) {  // (lot 0812F recolte, G11)
			renderSteps(cv);
			return;
		}
		if (keysOn()) {  // (r2) KEYS: the slice on a chromatic keyboard (rows a fourth apart)
			int now = engine.track[engine.keysTrack].os ? engine.track[engine.keysTrack].osSemis : -999;
			for (int r = 0; r < 8; r++)
				for (int c = 0; c < 8; c++) {
					int n = keysSemis(r, c);
					PushColor col = n == now ? PushColor::White : n == 0 ? hueOf(engine.keysTrack) : ((n % 12) + 12) % 12 == 0 ? push::dim(hueOf(engine.keysTrack)) : push::dark(hueOf(engine.keysTrack));
					cv.setPad(r, c, col);
				}
			return;
		}
		if (fineNote()) {  // (lot2012 recolte2) the selected track's 16 / 32 / 64 slices
			const int t = sel(), N = engine.nSl(t);
			const Track& tr = engine.track[t];
			const bool m = muted(t), oneShot = engine.kb(pOneShot(t));
			const bool dubbing = engine.dub.on && engine.dub.track == t;
			const int now = oneShot ? engine.shotSlice(t) : engine.sliceNow(t);
			for (int r = 0; r < 8; r++)
				for (int c = 0; c < 8; c++) {
					const int k = (7 - r) * 8 + c;
					PushColor col = PushColor::Off;
					if (k < N) {
						float lv = 0.2f + 0.8f * engine.sliceLevel(t, k);
						col = tr.playing || oneShot ? shadeOf(t, lv) : push::dark(hueOf(t));
						if (m)
							col = lv > 0.5f ? PushColor::RedDim : PushColor::RedDark;
						if (k % 8 == 0 && !(tr.playing || oneShot))
							col = push::dim(hueOf(t));  // the first of each row of eight
						if (k == now)
							col = dubbing ? PushColor::Red : PushColor::White;
						if (tr.pendSlice == k)
							col = PushColor::Green;
					}
					cv.setPad(r, c, col);
				}
			return;
		}
		for (int t = 0; t < kTracks; t++) {
			const Track& tr = engine.track[t];
			bool m = muted(t);
			if (capturing(t)) {
				// Red: the bars captured so far; the first pad blinks while it waits for the bar.
				int done = engine.cap_.active ? static_cast<int>((engine.tick - engine.cap_.startTick) / (barmap::steps(engine.cap_.meter) * (core::kPPQN / 4))) : -1;
				for (int r = 0; r < 8; r++) {
					int bar = mode == MODE_CLIP ? barPage * 8 + (7 - r) : (7 - r) * engine.cap_.bars / 8;
					PushColor c = bar < engine.cap_.bars ? PushColor::RedDark : PushColor::Off;
					if (bar <= done && bar < engine.cap_.bars)
						c = bar == done ? PushColor::Red : PushColor::RedDim;
					if (done < 0 && r == 7)
						c = blink ? PushColor::Red : PushColor::RedDark;
					cv.setPad(r, t, c);
				}
				continue;
			}
			if (tr.take.empty()) {
				for (int r = 0; r < 8; r++) {
					PushColor c = PushColor::Off;
					if (t == sel()) {
						int n = mode == MODE_CLIP ? tr.bars - barPage * 8 : 8;
						c = (7 - r) < n ? PushColor::DarkGrey : PushColor::Off;
						if (r == 7)
							c = PushColor::Grey;
					}
					cv.setPad(r, t, c);
				}
				continue;
			}
			bool dubbing = engine.dub.on && engine.dub.track == t;
			if (mode == MODE_CLIP) {
				int playing = engine.barNow(t);
				for (int r = 0; r < 8; r++) {
					int bar = barPage * 8 + (7 - r);
					PushColor c = PushColor::Off;
					if (bar < tr.bars) {
						bool rec = bar < tr.take.recBars;
						c = tr.playing ? (rec ? push::dim(hueOf(t)) : push::dark(hueOf(t))) : (rec ? push::dark(hueOf(t)) : PushColor::DarkGrey);
						if (m)
							c = PushColor::RedDark;
						if (bar == playing)
							c = dubbing ? PushColor::Red : PushColor::White;
						if (tr.queuedStart && bar == 0)
							c = blink ? PushColor::Green : push::dark(hueOf(t));
						if ((tr.queuedStop || tr.fadingOut) && bar == playing)  // (v2) FADE out
							c = blink ? PushColor::White : PushColor::Grey;
					}
					cv.setPad(r, t, c);
				}
				continue;
			}
			bool oneShot = engine.kb(pOneShot(t));  // (2026-11-13, ultime) the slice playing once is white
			int now = oneShot ? engine.shotSlice(t) : engine.sliceNow(t);
			for (int r = 0; r < 8; r++) {
				int k = 7 - r;
				float lv = 0.2f + 0.8f * engine.sliceLevel(t, k);
				PushColor c = tr.playing || oneShot ? shadeOf(t, lv) : push::dark(hueOf(t));
				if (m)
					c = lv > 0.5f ? PushColor::RedDim : PushColor::RedDark;
				if (k == now)
					c = dubbing ? PushColor::Red : PushColor::White;
				if (tr.pendSlice == k)
					c = PushColor::Green;
				cv.setPad(r, t, c);
			}
		}
	}

	/// A track longer than 8 bars: Clip has a second page of bars.
	bool longOnes() const {
		for (const Track& tr : engine.track)
			if (tr.bars > 8)
				return true;
		return false;
	}
	void renderButtons(core::Canvas& cv) const {
		if (devPage > 0) {
			core::drawTabs(cv, tabs, devPage, ButtonColor::Green, ButtonColor::Yellow);
			core::tabsLine(cv, tabs, devPage);
		}
		else if (mode == MODE_CLIP) {
			// (2026-11-04) The tabs, none shown; the arrows = bars 1-8 / 9-16.
			core::drawTabs(cv, tabs, 0, ButtonColor::Green, ButtonColor::Yellow);
			core::tabsLine(cv, tabs, 0);
			if (fixedHeld) {  // Fixed Length held: the arrows = LEN - / +
				cv.arrows = true;
				cv.setButton(push::Button::Left, engine.track[sel()].bars > 1 ? Led::Full : Led::Dim);
				cv.setButton(push::Button::Right, engine.track[sel()].bars < 16 ? Led::Full : Led::Dim);
			}
			else if (longOnes())
				core::pageArrows(cv, barPage, 2);
		}
		else {
			char name[12];
			for (int t = 0; t < kTracks; t++) {
				const Track& tr = engine.track[t];
				bool m = kv(pT(t, T_MUTE)) > 0.5f;
				if (capturing(t) || clearAsked == t)  // (2026-11-05) a loop asked to go: blinks
					cv.setLower(t, ButtonColor::Red, Led::Blink);
				else if (t == sel())
					cv.setLower(t, m ? ButtonColor::Red : ButtonColor::Green, Led::Full);
				else if (m)
					cv.setLower(t, ButtonColor::Red, Led::Dim);
				else
					cv.setLower(t, tr.take.empty() ? ButtonColor::Off : ButtonColor::Amber, tr.playing ? Led::Full : Led::Dim);
				char src[16];
				sourceName(engine.sourceOf(t), src, sizeof(src));
				std::snprintf(name, sizeof(name), "%.8s", m ? "muted" : engine.solo[t] ? "solo" : src);
				if (t == sel())
					for (char* q = name; *q; q++)
						*q = static_cast<char>(*q >= 'a' && *q <= 'z' ? *q - 32 : *q);
				cv.setBottomColumn(t, name);
			}
		}
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);  // (patterns32) the rack's page shown
			if (repeatHeld) {
				bool on = b == clampi(engine.ki(pG(G_STUT)), 0, 7);
				cv.setScene(b, on ? ButtonColor::Yellow : ButtonColor::Amber, on ? Led::Full : Led::Dim);
			}
			else if (s == queued)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else if (s == current)
				cv.setScene(b, ButtonColor::Green, Led::Full);
			else if (s == sceneChain.next(current))  // (2026-11-04) where the chain goes next
				cv.setScene(b, ButtonColor::Yellow, Led::Blink);
			else
				cv.setScene(b, scene[s].used ? ButtonColor::Amber : ButtonColor::Off, scene[s].used ? Led::Dim : Led::Off);
		}
		machine::drawHeld(cv, push::Button::Shift, shift);
		cv.setButton(push::Button::Clip, mode == MODE_CLIP ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Track, mode == MODE_TRACK ? Led::Full : Led::Dim);
		bool rec = engine.cap_.armed || engine.cap_.active;
		cv.setButton(push::Button::New, rec || slicePending() ? Led::Blink : Led::Dim);  // (r2, J7) a SL GEN waits
		cv.setButton(push::Button::Record, rec || engine.dub.on ? Led::Blink : Led::Dim);
		cv.setButton(push::Button::Repeat, engine.stutter || engine.scr.on() ? Led::Full : Led::Dim);  // (reana3) or a scratch
		cv.setButton(push::Button::Accent, kv(pG(G_MONITOR)) > 0.5f ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Undo, undo.canUndo() || undo.canRedo() || rec || engine.dub.on ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Delete, deleteHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Duplicate, duplicateHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Quantize, Led::Off);
		cv.setButton(push::Button::Double, Led::Off);
		cv.setButton(push::Button::In, sel() > 0 ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Out, sel() < kTracks - 1 ? Led::Dim : Led::Off);
		machine::drawHeld(cv, push::Button::OctaveDown, engine.half(sel()));
		machine::drawHeld(cv, push::Button::OctaveUp, engine.rev(sel()));
	}

	void where(char* out, size_t size) const {
		if (devPage > 0 && tabs.tabOf(devPage) == core::TAB_PAS && tabs.subOf(devPage) == 1)
			std::snprintf(out, size, "SEQ:%s", core::kClipPageName);
		else if (onChainPage())
			std::snprintf(out, size, "SEQ:CHAIN");
		else if (insertSub() >= 0)  // (2026-11-13, ultime)
			std::snprintf(out, size, "%s", insertSub() == 1 ? "FX:TRK INSERT 2" : "FX:TRK INSERT");
		else if (sendDuckPage())  // (ultime v2)
			std::snprintf(out, size, "FX:%s", core::kSendPageName);  // (dekel vue) once SEND/DUCK: RECOLTE has no duck
		else if (devPage > 0 && tabs.tabOf(devPage) == core::TAB_MOD)
			std::snprintf(out, size, "%s", cvOutPage() ? "MOD:CV OUT" : cvPage() ? "MOD:CV IN" : "MOD:LFO");  // (r1)
		else if (devPage > 0)
			tabs.title(devPage, out, size);
		else if (stepsOpen())
			std::snprintf(out, size, "STEPS");  // (lot 0812F recolte)
		else if (mode == MODE_CLIP)
			std::snprintf(out, size, "CLIP %d-%d", barPage * 8 + 1, barPage * 8 + 8);
		else
			std::snprintf(out, size, "%s", modeName(mode));
	}
	/// "RECOLTE  T3:4BAR  NOTE  REC STUT".
	void header(core::Canvas& cv) const {
		char edited[16], w[20], badges[32];
		std::snprintf(edited, sizeof(edited), "T%d:%dBAR", sel() + 1, engine.track[sel()].bars);
		where(w, sizeof(w));
		bool rec = engine.cap_.armed || engine.cap_.active;
		std::snprintf(badges, sizeof(badges), "%s%s%s%s%s", rec ? "REC " : "", engine.dub.on ? "DUB " : "", engine.stutter ? "STUT " : "",
		              engine.scr.on() ? "SCR " : "", kv(pG(G_MONITOR)) > 0.5f ? "MON" : "");  // (reana3) SCR: a scratch
		size_t n = std::strlen(badges);
		if (n && badges[n - 1] == ' ')
			badges[n - 1] = 0;
		core::header(cv, "RECOLTE", edited, w, badges);
	}
	void trackText(int t, char* out, size_t size) const {
		const Track& tr = engine.track[t];
		if (capturing(t)) {
			if (engine.cap_.armed)
				std::snprintf(out, size, "REC T%d next bar", t + 1);
			else
				std::snprintf(out, size, "REC T%d %d/%d", t + 1, static_cast<int>((engine.tick - engine.cap_.startTick) / (barmap::steps(engine.cap_.meter) * (core::kPPQN / 4))) + 1, engine.cap_.bars);
		}
		else if (engine.dub.on && engine.dub.track == t)
			std::snprintf(out, size, "DUB T%d %d%%", t + 1, static_cast<int>(100 * engine.dub.written / std::max(1, engine.dub.playFrames)));
		else if (tr.copying)
			std::snprintf(out, size, "T%d copying", t + 1);
		else if (tr.take.empty() && ((missing >> t) & 1))  // (2026-11-13, ultime, D.6)
			std::snprintf(out, size, "T%d WAV MISSING", t + 1);
		else if (tr.take.empty())
			std::snprintf(out, size, "T%d empty", t + 1);
		else if (tr.playing)
			std::snprintf(out, size, "T%d PLAY %d/%d", t + 1, engine.barNow(t) + 1, tr.bars);
		else
			std::snprintf(out, size, "T%d stop %dbar", t + 1, tr.bars);
	}
	void memoryText(char* out, size_t size) const {
		char n[16];
		sourceName(engine.ringSrc < 0 ? engine.sourceOf(sel()) : engine.ringSrc, n, sizeof(n));
		if (!sourceOk)
			std::snprintf(out, size, "%.8s: NO SIGNAL", n);
		else
			std::snprintf(out, size, "mem %dbar %.8s", engine.ringBars(), n);
	}

	bool onChainPage() const { return devPage > 0 && tabs.tabOf(devPage) == core::TAB_PAS && tabs.subOf(devPage) == 2; }
	void render(core::Canvas& cv) {
		renderPads(cv);
		if (cvPage())  // (r1) row 8 = the jacks' LEARN
			mod.drawPads(cv, cvOutPage(), push::PushColor::Lime);
		renderButtons(cv);
		header(cv);
		char buf[40];
		trackText(sel(), buf, sizeof(buf));
		cv.setBlock(0, 2, buf);
		memoryText(buf, sizeof(buf));
		cv.setBlock(0, 3, buf);
		if (onChainPage()) {  // (2026-11-04) the chain of the scene playing
			sceneChain.text(chainEdited(), true, buf, sizeof(buf));
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, "scene+scene=chain");
		}
		// (2026-11-05) An empty RECOLTE says how to fill it.
		if (machineEmpty() && !onChainPage() && missing) {  // (2026-11-13, ultime, D.6) why it is silent
			cv.setBlock(0, 2, "WAV MISSING");
			cv.setBlock(0, 3, "menu: Load a WAV");
		}
		else if (machineEmpty() && !onChainPage()) {
			cv.setBlock(0, 2, "EMPTY  New=REC");
			cv.setBlock(0, 3, "Shift+Rec=RETRO");  // (lot1512 surface) Shift + New = GEN now
		}
		else if (stepsOpen() && devPage == 0) {  // (lot 0812F recolte) the step held, else the pen
			char st[40];
			stepText(stepHeld >= 0 ? engine.lane[sel()][stepHeld] : pen, st, sizeof(st));
			if (stepHeld >= 0)
				std::snprintf(buf, sizeof(buf), "STEP %d %.20s", stepHeld + 1, st);
			else
				std::snprintf(buf, sizeof(buf), "PEN %.24s", st);
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, engine.laneOn[sel()] ? "New=MUTATE Del+New=off" : "Shift+New = GEN");
		}
		if (liveSet.learning >= 0)
			core::liveLearnLine(liveSet, cv);  // (2026-11-05) LIVE 3: TURN A CONTROL
		if (insertSub() >= 0)  // (2026-11-13, ultime) the track's insert, as FORET draws it
			core::insertDraw(cv, engine.trackIns[sel()].s, insertSub(), false), engine.trackIns[sel()].markShown();  // finger on encoder 1 + New = its DICE
		else if (cvPage()) {  // (r1) the jacks
			if (cvOutPage())
				mod.drawOutPage(cv, modTable());
			else
				mod.drawInPage(cv, modTable());
		}
		else if (devPage > 0) {
			for (int e = 0; e < push::kEncoders; e++) {
				int id = slotOf(devPage, e);
				cv.setColumn(1, e, nameOf(id));
				valueText(id, buf, sizeof(buf));
				cv.setColumn(2, e, buf);
			}
			// (ultime v2) "no duck AddFx= Core ch insert" was on 5-6: (lot 0812H) CRUSH RING COMB WOW there now
		}
		else if (stepsOpen() && stepHeld >= 0)
			stepColumns(cv);  // (lot 0812F recolte, G11)
		else
			for (int e = 0; e < push::kEncoders; e++) {
				if (stepsOpen() && e == 7) {  // (lot 0812F recolte) SL AMT
					cv.setColumn(1, e, shift ? "Vary" : "SL AMT");  // (lot 2512, machines)
					std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::lround((shift ? engine.laneVary[sel()] : sliceAmt) * 100.f)));
					cv.setColumn(2, e, buf);
					continue;
				}
				int id = encoderParam(e);
				if (mode == MODE_NOTE && !shift) {  // (2026-11-05) the LIVE page
					char name[24];
					liveColumn(e, name, sizeof(name), buf, sizeof(buf));
					cv.setColumn(1, e, name);
					cv.setColumn(2, e, buf);
					continue;
				}
				if (mode == MODE_NOTE && shift)
					std::snprintf(buf, sizeof(buf), "%d %.6s", e + 1, nameOf(id));
				else if (mode != MODE_NOTE)
					std::snprintf(buf, sizeof(buf), "T%d %.5s", e + 1, nameOf(id));
				else
					std::snprintf(buf, sizeof(buf), "%s", id < kParamCount && param(id).kind == core::DEV_SWITCH ? core::families::columnName(param(id).steps, kv(id), nameOf(id)) : nameOf(id));
				cv.setColumn(1, e, buf);
				valueText(id, buf, sizeof(buf));
				cv.setColumn(2, e, buf);
			}
		// (2026-11-05) A scene held: encoders 1-2 are its chain, said while held.
		int hs = heldScene();
		if (hs >= 0) {
			char t[40];
			sceneChain.text(hs, true, t, sizeof(t));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, "1 Next  2 Bars");
			for (int c = 0; c < CH_COUNT; c++) {
				cv.setColumn(1, c, kChainCtlNames[c]);
				chainCtlText(c, buf, sizeof(buf), hs);
				cv.setColumn(2, c, buf);
			}
		}
		guide.apply(cv, shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
		publish();
	}

	/// The names of the buttons (Select / Shift held).
	void legend(core::Legend& l, bool shiftLayer) const {
		char name[9];
		if (devPage > 0 || mode == MODE_CLIP) {  // Clip too (2026-11-04): the tabs; (reana2) Shift too: Shift + the row = the tab there
			for (int t = 0; t < core::TAB_COUNT; t++)
				if (tabs.active(t))
					l.setLower(t, core::kTabNames[t], devPage > 0 && tabs.tabOf(devPage) == t ? "here" : "");
		}
		else
			for (int t = 0; t < kTracks; t++) {
				if (shiftLayer)
					std::snprintf(name, sizeof(name), "MUTE %d", t + 1);
				else
					std::snprintf(name, sizeof(name), "TRACK %d", t + 1);
				l.setLower(t, name, kv(pT(t, T_MUTE)) > 0.5f ? "muted" : (t == sel() ? "select" : ""));
			}
		for (int b = 0; b < push::kSceneButtons; b++) {
			if (repeatHeld && scratchHeld) {  // (reana3) the scratch's moves
				l.setScene(b, "SCRATCH", kScratchShort[b]);
				continue;
			}
			if (repeatHeld) {
				l.setScene(b, "STUTTER", core::kRepeatRateNames[b]);
				continue;
			}
			const int s = session::buttonPattern(b);  // (patterns32) the rack's page shown
			std::snprintf(name, sizeof(name), "SCENE %s", session::sceneTag(s));
			// (2026-11-04) a scene that chains: where it goes ("play>S2").
			char state[9];
			const char* st = s == queued ? "next" : s == current ? "play" : "";
			if (sceneChain.chained(s)) {
				std::snprintf(state, sizeof(state), "%s>%s", st, session::sceneTag(sceneChain.next(s)));
				st = state;
			}
			l.setScene(b, scene[s].used ? name : "empty", st);
		}
		if (shiftLayer && stepsOpen()) {  // (lot 0812F recolte, G11)
			l.setHint("SHIFT+New = GEN of the steps  SHIFT+Clip = STEPS  +Undo=redo");
			l.setHint2("New=MUTATE  Delete+New=steps off  Delete+step=off  Dup+step+step");
		}
		else if (shiftLayer) {
			l.setHint("SHIFT+Rec = RETRO  SHIFT+New = GEN  SHIFT+scene = now  +Undo=redo");  // (lot1512 surface)
			// (lot 0812C, gestes, E5) Shift + Repeat is the SCRATCH ("stays" is Repeat first, Shift as it goes)
			l.setHint2("%s", devPage > 0 || mode == MODE_CLIP ? "Mute/Solo held+row = mute/solo  +enc=fine  +Rpt=SCRATCH  +strip=deck"
			                                                        : "SHIFT+row = mute (Mute/Solo held+row)  +enc=console  +Rpt=SCRATCH");
		}
		else {
			if (stepsOpen())  // (lot 0812F recolte, G11)
				l.setHint("rows 8-7 steps  6 tracks  4 slices  3 flags  2 VOL  1 FILTER");
			else if (mode == MODE_CLIP)
				l.setHint("tap = select, again = play/stop on the bar  enc = sources");
			else if (mode == MODE_TRACK)
				l.setHint("row 1 mute  row 2 solo  rows 3-8 level  enc = level, Shift = filter");
			else
				l.setHint("pads = the 8 slices of each track  hold = loop it  strip = SWEEP");
			if (stepsOpen())
				l.setHint2("step held+enc=SLICE VOL FILTER PROB COND SLIDE  Shift+New=GEN");
			else
				l.setHint2("New=REC Record=DUB Repeat=STUTTER Oct-/+ HALF/REV Select+scn=reload");
		}
	}

	void publish() {
		int back = 1 - shownFront.load(std::memory_order_relaxed);
		Shown& s = shown[back];
		for (int t = 0; t < kTracks; t++) {
			const Track& tr = engine.track[t];
			std::copy(engine.peak[t], engine.peak[t] + kOverview, s.peak[t]);
			s.empty[t] = tr.take.empty();
			s.playing[t] = tr.playing;
			s.queued[t] = tr.queuedStart || tr.queuedStop;
			s.muted[t] = kv(pT(t, T_MUTE)) > 0.5f;
			s.solo[t] = engine.solo[t];
			s.bars[t] = capturing(t) ? engine.cap_.bars : tr.bars;  // a take under way: its own length
			s.bar[t] = engine.barNow(t);
			s.meter[t] = tr.meter;
			s.rec[t] = capturing(t) && engine.cap_.active;
			s.armed[t] = capturing(t) && engine.cap_.armed;
			s.recDone[t] = s.rec[t] ? static_cast<int>((engine.tick - engine.cap_.startTick) / (barmap::steps(engine.cap_.meter) * (core::kPPQN / 4))) : 0;
			s.dub[t] = engine.dub.on && engine.dub.track == t;
			if (tr.playing && !tr.take.empty()) {
				double c = std::fmod(engine.contentOf(t, engine.timeline(t)), static_cast<double>(tr.take.frames));
				if (c < 0.0)
					c += tr.take.frames;
				s.head[t] = static_cast<float>(c / tr.take.frames);
			}
			else
				s.head[t] = -1.f;
			sourceName(engine.sourceOf(t), s.source[t], sizeof(s.source[t]));
			for (int k = 0; k < kSlices; k++) {  // (2026-11-13, ultime) (lot2012 recolte2) past 8 SLICES: each eighth's first
				int a = 0, b = 0;
				engine.sliceSpan(t, k * (engine.nSl(t) / kSlices), a, b);
				s.mark[t][k] = tr.take.frames > 0 ? static_cast<float>(a) / tr.take.frames : static_cast<float>(k) / kSlices;
			}
			s.insert[t] = engine.trackIns[t].s.fx;
#ifdef PUSHRACK_APP
			if (s.take[t] != (tr.take.empty() ? 0u : engine.anaGen[t])) {
				s.take[t] = tr.take.empty() ? 0u : engine.anaGen[t];
				std::copy(engine.fine[t], engine.fine[t] + kFine, s.fine[t]);
			}
			const auto part = [&tr](int frame) { return static_cast<int16_t>(tr.take.frames > 0 ? static_cast<int64_t>(frame) * 10000 / tr.take.frames : 0); };
			s.slices[t] = engine.nSl(t);
			s.start[t] = engine.startSlice(t);
			for (int j = 0; j < s.slices[t]; j++) {
				int a = 0, b = 0;
				engine.sliceSpan(t, j, a, b);
				s.cut[t][j] = part(a);
			}
			const genes::Marks* mk = tr.take.empty() ? nullptr : engine.marksOf(tr.take.gen);
			s.marks[t] = mk ? mk->n : 0;
			for (int j = 0; j < s.marks[t]; j++)
				s.markAt[t][j] = part(mk->at[j]);
			std::copy(engine.sliceOrder[t], engine.sliceOrder[t] + kSlices, s.order[t]);
			s.ordered[t] = engine.orderOn[t];
			s.waits[t] = slicePend[t] != 0;
			s.file[t] = tr.take.isFile();
			s.fileBpm[t] = tr.take.raw ? 0.f : tr.take.fileBpm;
			s.phase[t] = tr.playing && engine.running && !tr.take.empty() ? static_cast<float>(engine.timeline(t) / std::max(1.0, engine.playFrames(t))) : -1.f;
			// a slice played by itself: where that one is
			if (engine.shotPath(t))
				s.head[t] = s.phase[t] = tr.os && tr.take.frames > 0 ? static_cast<float>(tr.osPos / tr.take.frames) : -1.f;
#endif
		}
#ifdef PUSHRACK_APP
		s.keysTrack = appHear ? -1 : engine.keysTrack;
		s.keysSlice = engine.keysSlice;
		s.scratch = engine.scr.on() && engine.scr.held;
#endif
		s.missing = static_cast<uint8_t>(missing);
		{  // (lot 0812G recolte2) the steps of the selected track
			const int t = sel();
			const Track& tr = engine.track[t];
			s.laneAny = engine.laneOn[t];
			const int pg = 16 * stepPageShown();  // (lot2012 recolte2) the page shown
			s.laneCount = static_cast<int8_t>(clampi(engine.laneN(t) - pg, 0, kLaneLoopSteps));
			s.laneNow = static_cast<int8_t>(tr.playing && engine.running && !tr.take.empty() ? engine.laneStepAt(t, tr.phase * engine.playFrames(t)) - pg : -1);
			for (int k = 0; k < kLaneLoopSteps; k++) {
				const LaneStep& q = engine.lane[t][pg + k];
				s.laneSlice[k] = q.slice;
				s.laneFlags[k] = q.flags;
				s.laneMark[k] = static_cast<uint8_t>((q.on() ? SM_ON : 0) | (q.locked() ? SM_LOCK : 0)
				                                     | (q.on() && (q.prob < 100 || q.cond != 0) ? SM_DICE : 0) | (q.glide ? SM_SLIDE : 0));
			}
		}
		s.selected = sel();
		s.current = current;
		s.queuedScene = queued;
		for (int i = 0; i < kScenes; i++)
			s.chainNext[i] = static_cast<int8_t>(sceneChain.next(i));
		s.used = usedMask();
		s.ringBars = engine.ringBars();
		s.stutter = engine.stutter;
		s.running = engine.running;
		s.bpm = engine.bpm;
		s.clearAsked = clearAsked;  // (2026-11-05)
		shownFront.store(back, std::memory_order_release);
		liveSet.publish();  // (2026-11-05) for the LIVE menu
	}
	const Shown& front() const { return shown[shownFront.load(std::memory_order_acquire)]; }

	/// (patterns32) How many scenes the patch lists: the eight of before
	/// always, more only up to the last that holds something.
	int savedScenes() const {
		int n = 8;
		for (int s = 8; s < kScenes; s++)
			if (scene[s].used || sceneChain.chained(s) || s == current)
				n = s + 1;
		return n;
	}
	void status(char* buf, size_t size) const {
		char a[32], m[32];
		trackText(sel(), a, sizeof(a));
		memoryText(m, sizeof(m));
		std::snprintf(buf, size, "%s  %s%s", a, m, engine.stutter ? "  STUTTER" : "");
	}

	// --- the patch ---------------------------------------------------------------------
	// One text field (the module saves it as "state"), version 1: the selected
	// track, the mode, the scene playing, then a line per track (its bars, the
	// bars and the rate it was recorded at, playing, solo), then the scenes.
	// The knobs are Rack params; the audio is in WAV files (the module).
	void save(std::string& out) const {
		char b[96];
		std::snprintf(b, sizeof(b), "recolte 1 %d %d %d\n", sel(), mode, current);
		out = b;
		for (int t = 0; t < kTracks; t++) {
			const Track& tr = engine.track[t];
			std::snprintf(b, sizeof(b), "t %d %d %.9g %d %d\n", tr.bars, tr.take.recBars, static_cast<double>(tr.take.recRate),
			              tr.playing ? 1 : 0, engine.solo[t] ? 1 : 0);
			out += b;
		}
		for (int s = 0; s < savedScenes(); s++) {  // (patterns32) a light patch: the reader stops at the first line that is not "s"
			std::snprintf(b, sizeof(b), "s %d %d %d\n", scene[s].used ? 1 : 0, scene[s].play, scene[s].mute);
			out += b;
		}
		// (r1) The GEN of slices: a line per track whose order is drawn (none: the
		// loops intact, the text of before), then SL AMT when turned.
		for (int t = 0; t < kTracks; t++)
			if (engine.orderOn[t]) {
				const uint8_t* o = engine.sliceOrder[t];
				std::snprintf(b, sizeof(b), "o %d %d %d %d %d %d %d %d %d\n", t, o[0], o[1], o[2], o[3], o[4], o[5], o[6], o[7]);
				out += b;
			}
		if (sliceAmt != 0.5f) {
			std::snprintf(b, sizeof(b), "a %.4g\n", static_cast<double>(sliceAmt));
			out += b;
		}
		// (lot 0812F recolte, G11) The steps: a line per step set (none: the text of before).
		for (int t = 0; t < kTracks; t++)
			for (int k = 0; k < kLaneSteps; k++) {
				const LaneStep& p = engine.lane[t][k];
				if (p == LaneStep{})
					continue;
				std::snprintf(b, sizeof(b), "p %d %d %d %d %.9g %.9g %d %d %d\n", t, k, p.slice, p.flags, static_cast<double>(p.vol),
				              static_cast<double>(p.filt), p.prob, p.cond, p.glide);
				out += b;
			}
		// (r1) GRAINS of a track whose settings moved (none: off, the text of before).
		for (int t = 0; t < kTracks; t++) {
			const float* g = engine.grain[t];
			bool moved = false;
			for (int k = 0; k < GR_COUNT; k++)
				moved = moved || g[k] != kGrainDefaults[k];
			if (moved) {
				std::snprintf(b, sizeof(b), "g %d %.6g %.6g %.6g %.6g\n", t, static_cast<double>(g[GR_ON]), static_cast<double>(g[GR_SIZE]),
				              static_cast<double>(g[GR_DENS]), static_cast<double>(g[GR_SPRAY]));
				out += b;
			}
		}
		// (lot 0812G recolte2) The steps of the scenes, last (a reader of before
		// stops there): "h scene mask" for a scene that holds lanes, then a line
		// "q scene track step ..." per step set. None: the text of before.
		for (int sc = 0; sc < savedScenes(); sc++) {
			const Scene& c = scene[sc];
			if (!c.laneMask)
				continue;
			std::snprintf(b, sizeof(b), "h %d %d\n", sc, c.laneMask);
			out += b;
			for (int t = 0; t < kTracks; t++)
				for (int k = 0; k < kLaneSteps; k++) {
					const LaneStep& p = c.lane[t][k];
					if (!((c.laneMask >> t) & 1u) || p == LaneStep{})
						continue;
					std::snprintf(b, sizeof(b), "q %d %d %d %d %d %.9g %.9g %d %d %d\n", sc, t, k, p.slice, p.flags, static_cast<double>(p.vol),
					              static_cast<double>(p.filt), p.prob, p.cond, p.glide);
					out += b;
				}
		}
		// (lot 0812H, modules) Grain's deformations of a track that has one (none: the text of before).
		for (int t = 0; t < kTracks; t++)
			if (engine.deformed(t)) {
				const float* g = engine.grain[t];
				std::snprintf(b, sizeof(b), "d %d %.6g %.6g %.6g %.6g\n", t, static_cast<double>(g[GR_CRUSH]), static_cast<double>(g[GR_RING]),
				              static_cast<double>(g[GR_COMB]), static_cast<double>(g[GR_WOW]));
				out += b;
			}
		// (2026-12-11, long WAV) A track that holds a file: "f track content
		// fileBpm raw" (its frames of audio, its tempo, RAW). None: the text of before.
		for (int t = 0; t < kTracks; t++) {
			const Take& fk = engine.track[t].take;
			if (!fk.isFile())
				continue;
			std::snprintf(b, sizeof(b), "f %d %d %.6g %d\n", t, fk.content, static_cast<double>(fk.fileBpm), fk.raw ? 1 : 0);
			out += b;
		}
		// (lot2012 mesure2) A take recorded in another meter than 4/4: "w track meter". None: 4/4.
		for (int t = 0; t < kTracks; t++)
			if (!engine.track[t].take.empty() && engine.track[t].take.meter != 0) {
				std::snprintf(b, sizeof(b), "w %d %d\n", t, engine.track[t].take.meter);
				out += b;
			}
		// (lot1512 resample, nuit) MORPH: a scene's settings, "k scene n id value ..."
		// (the ones away from their default; a scene of before: no line).
		for (int sc = 0; sc < savedScenes(); sc++) {
			const Scene& c = scene[sc];
			if (!c.used || !c.knobs)
				continue;
			const bool* mm = morphMask();
			int n = 0;
			for (int i = 0; i < kParamCount; i++)
				n += mm[i] && c.knob[i] != param(i).def ? 1 : 0;
			std::snprintf(b, sizeof(b), "k %d %d", sc, n);
			out += b;
			for (int i = 0; i < kParamCount; i++)
				if (mm[i] && c.knob[i] != param(i).def) {
					std::snprintf(b, sizeof(b), " %d %.6g", i, static_cast<double>(c.knob[i]));
					out += b;
				}
			out += "\n";
			for (int t = 0; t < kTracks; t++) {  // its GRAINS and deformations: "j scene track size dens spray crush ring comb wow"
				bool moved = false;
				for (int g = GR_SIZE; g < GR_ALL; g++)
					moved = moved || c.grain[t][g] != grainDefault(g);
				if (!moved)
					continue;
				std::snprintf(b, sizeof(b), "j %d %d", sc, t);
				out += b;
				for (int g = GR_SIZE; g < GR_ALL; g++) {
					std::snprintf(b, sizeof(b), " %.6g", static_cast<double>(c.grain[t][g]));
					out += b;
				}
				out += "\n";
			}
		}
		// (lot1512 resample, nuit) TAKE of a step: "x track step take", of a scene's
		// step "y scene track step take" (none: the text of before).
		for (int t = 0; t < kTracks; t++)
			for (int k = 0; k < kLaneSteps; k++)
				if (engine.lane[t][k].take >= 0) {
					std::snprintf(b, sizeof(b), "x %d %d %d\n", t, k, engine.lane[t][k].take);
					out += b;
				}
		for (int sc = 0; sc < savedScenes(); sc++)
			for (int t = 0; t < kTracks; t++)
				for (int k = 0; k < kLaneSteps; k++)
					if (((scene[sc].laneMask >> t) & 1u) && scene[sc].lane[t][k].take >= 0) {
						std::snprintf(b, sizeof(b), "y %d %d %d %d\n", sc, t, k, scene[sc].lane[t][k].take);
						out += b;
					}
		// (corr flux F9) A take captured from the IN jacks: "i track" (none: the text of before, follows).
		for (int t = 0; t < kTracks; t++)
			if (engine.track[t].take.fromIn && !engine.track[t].take.empty()) {
				std::snprintf(b, sizeof(b), "i %d\n", t);
				out += b;
			}
		// A take of the master, how much louder it plays: "mk track gain" (none: 1, as before).
		for (int t = 0; t < kTracks; t++)
			if (engine.track[t].take.make != 1.f && !engine.track[t].take.empty()) {
				std::snprintf(b, sizeof(b), "mk %d %.5g\n", t, static_cast<double>(engine.track[t].take.make));
				out += b;
			}
		// (moteurs) GENES, last: "e track on speed size slide morph organize (shift wear)", the splices of a
		// take "v track n frame ...", a scene's for MORPH "z scene track ..." (none: the text of before).
		auto geneLine = [&](const float* g) {
			for (int k = GN_ON; k < GR_EVERY; k++) {
				std::snprintf(b, sizeof(b), " %.6g", static_cast<double>(g[k]));
				out += b;
			}
			out += "\n";
		};
		auto geneMoved = [](const float* g) {
			for (int k = GN_ON; k < GR_EVERY; k++)
				if (g[k] != grainDefault(k))
					return true;
			return false;
		};
		for (int t = 0; t < kTracks; t++)
			if (geneMoved(engine.grain[t])) {
				std::snprintf(b, sizeof(b), "e %d", t);
				out += b;
				geneLine(engine.grain[t]);
			}
		for (int t = 0; t < kTracks; t++)
			if (const genes::Marks* m = engine.marksOf(engine.track[t].take.gen))
				if (m->n > 0) {
					std::snprintf(b, sizeof(b), "v %d %d", t, m->n);
					out += b;
					for (int i = 0; i < m->n; i++) {
						std::snprintf(b, sizeof(b), " %d", m->at[i]);
						out += b;
					}
					out += "\n";
				}
		for (int sc = 0; sc < savedScenes(); sc++)
			for (int t = 0; t < kTracks; t++)
				if (scene[sc].used && scene[sc].knobs && geneMoved(scene[sc].grain[t])) {
					std::snprintf(b, sizeof(b), "z %d %d", sc, t);
					out += b;
					geneLine(scene[sc].grain[t]);
				}
		// (lot 29) Last: PART of the steps GEN wrote, "u track step part", of a scene's "r scene track step part"
		// (none: the text of before; a reader of before stops there, the steps play from their slices' starts).
		for (int sc = -1; sc < savedScenes(); sc++)
			for (int t = 0; t < kTracks; t++)
				for (int k = 0; k < kLaneSteps; k++) {
					if (sc >= 0 && !((scene[sc].laneMask >> t) & 1u))
						continue;
					const int part = sc < 0 ? engine.lane[t][k].part : scene[sc].lane[t][k].part;
					if (!part)
						continue;
					if (sc < 0)
						std::snprintf(b, sizeof(b), "u %d %d %d\n", t, k, part);
					else
						std::snprintf(b, sizeof(b), "r %d %d %d %d\n", sc, t, k, part);
					out += b;
				}
	}
	/// (lot 0812F recolte, lot 0812G recolte2) The fields of a step after its
	/// numbers (slice flags vol filt prob cond slide), read and bounded.
	template <typename Num>
	static void readStep(LaneStep& q, Num&& num) {
		q.slice = static_cast<int8_t>(clampi(static_cast<int>(num()), -1, kMaxSlices - 1));
		q.flags = static_cast<uint8_t>(clampi(static_cast<int>(num()), 0, LF_ALL));
		float v = static_cast<float>(num()), f = static_cast<float>(num());
		q.vol = (v >= 0.f && v <= 1.f) || core::hasOffset(v) ? v : kLaneNoVol;
		q.filt = (f >= -1.f && f <= 1.f) || core::hasOffset(f) ? f : kLaneNoFilt;
		q.prob = static_cast<uint8_t>(clampi(static_cast<int>(num()), 0, 100));
		q.cond = static_cast<uint8_t>(clampi(static_cast<int>(num()), 0, core::kTrigConds - 1));
		q.glide = num() > 0.5 ? 1 : 0;
	}
	/// (moteurs) The genes of an "e" or a "z" line.
	template <typename Num>
	static void readGenes(float* g, Num&& num) {
		for (int k = GN_ON; k < GR_EVERY; k++) {
			const double v = num();
			g[k] = std::isfinite(v) ? clamp01(static_cast<float>(v)) : grainDefault(k);
		}
	}
	/// (r1) Every track's slices in order, SL AMT 50 %, GRAINS off (a text
	/// without them; r2: Initialize too).
	void resetSlicesAndGrains() {
		for (int t = 0; t < kTracks; t++)
			engine.orderOn[t] = false;
		for (int t = 0; t < kTracks; t++)
			engine.laneClear(t);  // (lot 0812F recolte) no steps
		sliceAmt = 0.5f;
		for (int t = 0; t < kTracks; t++)
			for (int k = 0; k < GR_EVERY; k++)  // (lot 0812H) and the deformations off, (moteurs) the genes
				engine.grain[t][k] = grainDefault(k);
	}
	/// What the patch says of each take (the module applies it when its WAV arrives).
	int loadRecBars[kTracks] = {}, loadBars[kTracks] = {};
	bool loadPlaying[kTracks] = {};
	// (2026-12-11, long WAV) The "f" lines: a file's content, tempo, RAW (0: not a file).
	int loadContent[kTracks] = {};
	float loadFileBpm[kTracks] = {};
	bool loadRaw[kTracks] = {};
	bool loadFromIn[kTracks] = {};  // (corr flux F9) the "i" lines
	float loadMake[kTracks] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};  // the "mk" lines
	static_assert(kTracks == 8, "loadMake: one a track");
	genes::Marks loadMarks[kTracks];  // (moteurs) the "v" lines
	int8_t loadMeter[kTracks] = {};  // (lot2012 mesure2) the "w" lines
	/// (v10 console) A mask of tracks as read (NaN, a negative, too big: bounded).
	static int maskOf(double v) { return v >= 0.0 && v <= 255.0 ? static_cast<int>(v) : 0; }
	bool load(const char* text) {
		if (!text || std::strncmp(text, "recolte 1", 9))
			return false;
		const char* p = text + 9;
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
		// (v10 console) What was going on belongs to the state replaced: a
		// capture or an overdub went on writing under the new one.
		engine.cancelCapture();
		engine.dropDub();
		engine.selected = clampi(static_cast<int>(num()), 0, kTracks - 1);
		mode = clampi(static_cast<int>(num()), 0, MODE_COUNT - 1);
		current = clampi(static_cast<int>(num()), -1, kScenes - 1);
		for (Scene& c : scene) {
			c.laneMask = 0;  // (lot 0812G recolte2) a patch of before: no scene holds steps
			c.knobs = false;  // (lot1512 resample, nuit) nor settings
		}
		for (int t = 0; t < kTracks; t++) {
			if (!word("t"))
				return false;
			loadBars[t] = clampi(static_cast<int>(num()), 1, kMaxFileBars);  // (2026-12-11) a long file: more than 16
			loadRecBars[t] = clampi(static_cast<int>(num()), 0, kMaxFileBars);
			num();  // the rate: the WAV says it
			loadPlaying[t] = num() > 0.5;
			engine.solo[t] = num() > 0.5;
			loadContent[t] = 0;  // (2026-12-11) a file only when an "f" line says so
			loadFromIn[t] = false;  // (corr flux F9) IN only when an "i" line says so
			loadMake[t] = 1.f;
			loadMarks[t] = genes::Marks();  // (moteurs)
			loadMeter[t] = 0;  // (lot2012 mesure2) 4/4 unless a "w" line says
			engine.setTakeMeter(t, 0);
			loadFileBpm[t] = 0.f;
			loadRaw[t] = false;
			engine.track[t].bars = loadBars[t];
		}
		for (int s = 0; s < kScenes; s++) {
			if (!word("s")) {
				for (int e = s < 8 ? 8 : s; e < kScenes; e++)  // (patterns32) B-D it does not list: empty (A1-A8: as they were, as before)
					scene[e] = Scene();
				break;
			}
			scene[s].used = num() > 0.5;
			scene[s].play = static_cast<uint8_t>(maskOf(num()));  // (v10) a negative number's cast is undefined
			scene[s].mute = static_cast<uint8_t>(maskOf(num()));
		}
		// (r1) The orders of the slices, SL AMT (absent: intact, 50 %); GRAINS: absent = off.
		resetSlicesAndGrains();
		while (true) {
			if (word("o")) {
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				for (int k = 0; k < kSlices; k++)
					engine.sliceOrder[t][k] = static_cast<uint8_t>(clampi(static_cast<int>(num()), 0, 15));
				engine.orderOn[t] = true;
			}
			else if (word("a"))
				sliceAmt = clamp01(static_cast<float>(num()));
			else if (word("g")) {
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				for (int k = 0; k < GR_COUNT; k++)
					engine.grain[t][k] = clamp01(static_cast<float>(num()));
			}
			else if (word("d")) {  // (lot 0812H, modules) Grain's deformations
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				for (int k = GR_CRUSH; k < GR_ALL; k++) {
					const double v = num();
					engine.grain[t][k] = std::isfinite(v) ? clamp01(static_cast<float>(v)) : 0.f;
				}
			}
			else if (word("p")) {  // (lot 0812F recolte, G11) a step
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				int k = clampi(static_cast<int>(num()), 0, kLaneSteps - 1);
				readStep(engine.lane[t][k], num);
				engine.laneChanged(t);
			}
			else if (word("h")) {  // (lot 0812G recolte2) a scene that holds lanes
				Scene& c = scene[clampi(static_cast<int>(num()), 0, kScenes - 1)];
				c.laneMask = static_cast<uint8_t>(maskOf(num()));
				for (int t = 0; t < kTracks; t++)
					for (int k = 0; k < kLaneSteps; k++)
						c.lane[t][k] = LaneStep{};
			}
			else if (word("f")) {  // (2026-12-11, long WAV) a track that holds a file
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				double c = num(), fb = num(), raw = num();
				loadContent[t] = std::isfinite(c) && c > 0.0 && c <= kMaxFileFrames ? static_cast<int>(c) : 0;
				loadFileBpm[t] = std::isfinite(fb) && fb >= kFileBpmMin && fb <= kFileBpmMax ? static_cast<float>(fb) : 0.f;
				loadRaw[t] = raw > 0.5;
			}
			else if (word("w")) {  // (lot2012 mesure2) the meter a take was recorded in
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				loadMeter[t] = static_cast<int8_t>(core::meter::clampId(static_cast<int>(num())));
			}
			else if (word("i"))  // (corr flux F9) a take captured from the IN jacks
				loadFromIn[clampi(static_cast<int>(num()), 0, kTracks - 1)] = true;
			else if (word("mk")) {
				const int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				loadMake[t] = static_cast<float>(num());
			}
			else if (word("u")) {  // (lot 29) PART of a step
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				int k = clampi(static_cast<int>(num()), 0, kLaneSteps - 1);
				engine.lane[t][k].part = static_cast<uint8_t>(clampi(static_cast<int>(num()), 0, 255));
			}
			else if (word("r")) {  // (lot 29) of a scene's step
				int sc = clampi(static_cast<int>(num()), 0, kScenes - 1);
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				int k = clampi(static_cast<int>(num()), 0, kLaneSteps - 1);
				scene[sc].lane[t][k].part = static_cast<uint8_t>(clampi(static_cast<int>(num()), 0, 255));
			}
			else if (word("x")) {  // (lot1512 resample, nuit) TAKE of a step
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				int k = clampi(static_cast<int>(num()), 0, kLaneSteps - 1);
				int v = clampi(static_cast<int>(num()), -1, kTracks - 1);
				engine.lane[t][k].take = static_cast<int8_t>(v == t ? -1 : v);
				engine.laneChanged(t);
			}
			else if (word("y")) {  // (lot1512 resample, nuit) TAKE of a scene's step
				int sc = clampi(static_cast<int>(num()), 0, kScenes - 1);
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				int k = clampi(static_cast<int>(num()), 0, kLaneSteps - 1);
				int v = clampi(static_cast<int>(num()), -1, kTracks - 1);
				scene[sc].lane[t][k].take = static_cast<int8_t>(v == t ? -1 : v);
			}
			else if (word("e")) {  // (moteurs) GENES of a track
				const int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				readGenes(engine.grain[t], num);
			}
			else if (word("z")) {  // (moteurs) of a scene
				Scene& c = scene[clampi(static_cast<int>(num()), 0, kScenes - 1)];
				const int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				readGenes(c.grain[t], num);
			}
			else if (word("v")) {  // (moteurs) the splices of a take
				genes::Marks& m = loadMarks[clampi(static_cast<int>(num()), 0, kTracks - 1)];
				m = genes::Marks();
				const int n = clampi(static_cast<int>(num()), 0, genes::kSplicesMax);
				for (int i = 0; i < n; i++) {
					const double f = num();
					if (f > 0.0 && f <= kMaxFileFrames)
						m.add(static_cast<int>(f), kMaxFileFrames + 240);
				}
			}
			else if (word("j")) {  // (lot1512 resample, nuit) a scene's GRAINS and deformations for MORPH
				Scene& c = scene[clampi(static_cast<int>(num()), 0, kScenes - 1)];
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				for (int g = GR_SIZE; g < GR_ALL; g++) {
					const double v = num();
					c.grain[t][g] = std::isfinite(v) ? clamp01(static_cast<float>(v)) : grainDefault(g);
				}
			}
			else if (word("k")) {  // (lot1512 resample, nuit) a scene's settings for MORPH
				Scene& c = scene[clampi(static_cast<int>(num()), 0, kScenes - 1)];
				int n = clampi(static_cast<int>(num()), 0, kParamCount);
				for (int i = 0; i < kParamCount; i++)
					c.knob[i] = param(i).def;
				for (int t = 0; t < kTracks; t++)
					for (int g = 0; g < GR_EVERY; g++)
						c.grain[t][g] = grainDefault(g);
				for (int j = 0; j < n; j++) {
					int id = static_cast<int>(num());
					double v = num();
					if (id >= 0 && id < kParamCount && morphable(id) && std::isfinite(v))
						c.knob[id] = std::max(param(id).min, std::min(param(id).max, static_cast<float>(v)));
				}
				c.knobs = true;
			}
			else if (word("q")) {  // (lot 0812G recolte2) a step of a scene
				int sc = clampi(static_cast<int>(num()), 0, kScenes - 1);
				int t = clampi(static_cast<int>(num()), 0, kTracks - 1);
				int k = clampi(static_cast<int>(num()), 0, kLaneSteps - 1);
				readStep(scene[sc].lane[t][k], num);
			}
			else
				break;
		}
		undo.clear();
		return true;
	}
	/// (2026-11-13, ultime) A WAV file chosen by hand (the panel's menu, Shift +
	/// Browse), read on the UI thread, into track `t` (audio thread): by the
	/// spare (Undo brings back the take it replaces), PITCH stretch, the level
	/// at 50 % when the file is loud (a normalised file is 10 V: RECOLTE bends
	/// over 6 V). `peak`: the file's, 0..1 of the full scale. One entry of Undo.
	/// (2026-12-11, long WAV) The whole file, never rounded to 1, 2, 4, 8, 16
	/// bars: played at Core's tempo / its own (`g`, found on the UI thread by
	/// guessTempo(): its name's "124 bpm" first, else TempoDetect.hpp), its
	/// loop the whole bars it lasts at that speed ("T1 voix: 92.0 BPM > 118
	/// x1.28"). Not sure of its tempo: RAW, its own speed ("T1: BPM ? set
	/// File BPM"); AMPLI 7-8 correct it.
	bool fileLoaded(int t, std::vector<int16_t>& data, int frames, float rate, float peak, const char* name, recolte::TempoGuess g) {
		t = clampi(t, 0, kTracks - 1);
		keep("T%d file loaded", t + 1);
		bool sure = g.bpm >= recolte::kFileBpmMin && g.bpm <= recolte::kFileBpmMax && g.confidence >= recolte::kTempoSure;
		bool undoable = false;
		if (!engine.loadFile(t, data, frames, rate, 1, undoable)) {
			guide.say("LOAD T%d: does not fit the memory", t + 1);
			return false;
		}
		engine.track[t].take.content = frames;
		engine.track[t].take.fileBpm = 0.f;
		engine.setFileTempo(t, g.bpm, !sure);
		k(pPitch(t)) = 2.f;  // (sons2, breaks) PITCH stretch (was keeps): the hits whole at any tempo
		// (r1, S1) A continuous law (it was 50 % past half the full scale, all or
		// nothing: 0.49 and 0.51 came out 5.7 dB apart): past half the full
		// scale, the level brings the file's peak back to half of it.
		if (peak > 0.5f)
			k(pT(t, T_LEVEL)) = clamp01(k(pT(t, T_LEVEL)) * 0.5f / peak);
		engine.resync(t);
		const char* n = name && name[0] ? name : "file";
		if (!sure)
			guide.say(undoable ? "T%d: BPM ? set File BPM" : "T%d: BPM ? RAW, no audio Undo", t + 1);
		else if (undoable)
			guide.say("T%d %.5s: %.1f BPM > %.0f x%.2f", t + 1, n, static_cast<double>(g.bpm), static_cast<double>(engine.bpm), engine.fileSpeed(t));
		else  // a dub on another track held the spare
			guide.say("T%d %.1fBPM x%.2f no audio Undo", t + 1, static_cast<double>(g.bpm), engine.fileSpeed(t));
		return true;
	}
	/// (2026-12-11, long WAV) The tempo of a file (UI thread, or a test: it
	/// allocates): a "124 bpm" in its name wins (sure), else the analysis.
	static recolte::TempoGuess guessTempo(const int16_t* data, int frames, float rate, const char* name) {
		float named = breakcut::bpmOfName(name);
		if (named > 0.f) {
			recolte::TempoGuess g;
			g.bpm = named;
			g.confidence = 1.f;
			return g;
		}
		return recolte::detectTempo(data, frames, rate);
	}
	/// (tests, the rigs of before) The tempo found here, then fileLoaded().
	bool fileLoaded(int t, std::vector<int16_t>& data, int frames, float rate, float peak, const char* name) {
		recolte::TempoGuess g = guessTempo(data.data(), std::min<int>(frames, static_cast<int>(data.size() / 2)), rate, name);
		return fileLoaded(t, data, frames, rate, peak, name, g);
	}
	/// (2026-12-11, long WAV) AMPLI 7-8 of track `t`: what they show.
	void fileCtlText(int t, int c, char* out, size_t size) const {
		const Take& fk = engine.track[t].take;
		if (!fk.isFile())
			std::snprintf(out, size, "--");
		else if (c == FC_BPM)
			std::snprintf(out, size, fk.raw ? "RAW" : "%.1f", static_cast<double>(fk.fileBpm));
		else if (fk.raw)
			std::snprintf(out, size, "RAW x1");
		else
			std::snprintf(out, size, "x%.2f", engine.fileSpeed(t));
	}
	/// (lot1512 liste) RECOLTE's DUCK: the kick of FORET (side-chain bus) on the machine.
	Ducker ducker;
	void duckTurn(int k, int delta) {
		float& v = k == DK_DEPTH ? ducker.depth : ducker.rel;
		float n = v + delta * (shift ? 0.002f : 0.02f);
		n = n < 0.f ? 0.f : (n > 1.f ? 1.f : n);
		if (n == v)
			return;
		keepGesture(9100 + k, k == DK_DEPTH ? "DUCK" : "DUCK release");
		v = n;
		char t[16];
		valueText(kDuckCtl + k, t, sizeof(t));
		guide.say("%s %s%s", k == DK_DEPTH ? "DUCK" : "DUCK REL", t, k == DK_DEPTH && n > 0.f ? " under the kick" : "");
	}
	void fileCtlTurn(int i, int c, int delta) {
		int t = sel();
		if (c == FC_BPM) {
			const Take& fk = engine.track[t].take;
			if (!fk.isFile()) {
				guide.say("T%d: no file (Shift+Browse)", t + 1);
				return;
			}
			float from = fk.fileBpm > 0.f ? fk.fileBpm : std::round(engine.bpm * 10.f) / 10.f;  // RAW: leaves it
			float b = from + delta * (shift ? 0.1f : 1.f);
			b = std::max(recolte::kFileBpmMin, std::min(recolte::kFileBpmMax, std::round(b * 10.f) / 10.f));
			fileTempo(t, b, false, true);
			return;
		}
		int f = encFire[i].turn(delta);
		if (!f)
			return;
		if (shift)
			fileRaw(t, f > 0);
		else
			fileTimes(t, f > 0 ? 2.f : 0.5f);
	}
	/// The file's tempo times `x` (x2, /2), within 30..300 BPM.
	void fileTimes(int t, float x) {
		const Take& fk = engine.track[t].take;
		if (!fk.isFile()) {
			guide.say("T%d: no file (Shift+Browse)", t + 1);
			return;
		}
		float from = fk.fileBpm > 0.f ? fk.fileBpm : engine.bpm;
		float b = from * x;
		if (b < recolte::kFileBpmMin || b > recolte::kFileBpmMax) {
			guide.say("T%d: %.1f BPM out of 30-300", t + 1, static_cast<double>(b));
			return;
		}
		fileTempo(t, b, false, false);
	}
	void fileRaw(int t, bool on) {
		const Take& fk = engine.track[t].take;
		if (!fk.isFile()) {
			guide.say("T%d: no file (Shift+Browse)", t + 1);
			return;
		}
		if (!on && fk.fileBpm <= 0.f) {
			guide.say("T%d: set File BPM first", t + 1);
			return;
		}
		fileTempo(t, fk.fileBpm, on, false);
	}
	/// One change of the file's tempo, in the Undo (a turn: one gesture).
	void fileTempo(int t, float bpm, bool raw, bool gesture) {
		if (gesture)
			keepGesture(6000 + t, "File BPM");
		else
			keep(raw ? "T%d RAW" : "T%d File BPM", t + 1);
		if (!engine.setFileTempo(t, bpm, raw)) {
			guide.say("T%d: busy, File BPM later", t + 1);
			return;
		}
		const Track& tr = engine.track[t];
		if (tr.take.raw)
			guide.say("T%d RAW: own speed, %d bar", t + 1, tr.take.recBars);
		else
			guide.say("T%d %.1f BPM x%.2f %d bar", t + 1, static_cast<double>(tr.take.fileBpm), engine.fileSpeed(t), tr.take.recBars);
	}
	/// (2026-11-13, ultime, D.6) The tracks whose WAV the patch names but did not
	/// find (set by the module on the UI thread, said once here).
	std::atomic<int> missingAsk{0};
	std::atomic<int> loadFailAsk{0};  // (2026-11-13, ultime) a file chosen that does not read
	std::atomic<int> tooLongAsk{0};   // (2026-12-11, long WAV) a file past the ceiling (5 min at 48 kHz)
	std::atomic<int> saveFailAsk{0};  // (2026-11-13, ultime, D.5) a loop not written with the patch
	int missing = 0;
	void takeMissing() {
		if (int f = tooLongAsk.exchange(0, std::memory_order_acq_rel)) {
			for (int t = 0; t < kTracks; t++)
				if ((f >> t) & 1) {
					guide.say("LOAD T%d: over 5 min, refused", t + 1);
					break;
				}
		}
		if (int f = loadFailAsk.exchange(0, std::memory_order_acq_rel)) {
			for (int t = 0; t < kTracks; t++)
				if ((f >> t) & 1) {
					guide.say("LOAD T%d: not a WAV it reads", t + 1);
					break;
				}
		}
		if (int f = saveFailAsk.exchange(0, std::memory_order_acq_rel)) {
			for (int t = 0; t < kTracks; t++)
				if ((f >> t) & 1) {
					guide.say("SAVE: T%d not written, save again", t + 1);
					break;
				}
		}
		int m = missingAsk.exchange(0, std::memory_order_acq_rel);
		if (!m)
			return;
		missing |= m;
		for (int t = 0; t < kTracks; t++)
			if ((m >> t) & 1) {
				guide.say("T%d: track%d.wav missing", t + 1, t + 1);
				break;
			}
	}
	/// A take read from the patch's folder: into track `t` with what the patch said.
	bool loadTake(int t, std::vector<int16_t>& data, int frames, float rate) {
		if (!engine.load(t, data, frames, rate, loadRecBars[t], loadBars[t]))
			return false;
		if (loadContent[t] > 0)  // (2026-12-11, long WAV) the file it was: File BPM turns it again
			engine.setFileInfo(t, loadContent[t], loadFileBpm[t], loadRaw[t]);
		engine.setFromIn(t, loadFromIn[t]);  // (corr flux F9)
		engine.setMake(t, loadMake[t]);
		engine.setTakeMeter(t, loadMeter[t]);  // (lot2012 mesure2)
		if (loadMarks[t].n > 0)  // (moteurs) its splices
			if (genes::Marks* m = engine.marksFor(engine.track[t].take.gen))
				for (int i = 0; i < loadMarks[t].n; i++)
					m->add(loadMarks[t].at[i], engine.track[t].take.frames);
		if (loadPlaying[t])
			engine.askPlay(t, true, true, false);  // (v2) no fade
		return true;
	}
};

}  // namespace pushrecolte
