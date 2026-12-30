#pragma once
#include "../../core/StepOffset.hpp"
// Push ÉPINE — the one-shot sounds of psytrance and psychill, played from the
// Push. Pure C++17, no Rack dependency: tests/test_epine.cpp drives it with
// the host compiler; instruments/Epine.cpp is the Rack module (the jacks, the
// panel, the patch).
//
// The modes (pad rows counted from the bottom, row 1 = the lowest):
// NOTE
//   the 64 pads     64 sounds, a row a family (its colour; row 8 at the top);
//                   the pitch climbs from left to right in a row. Tap = play
//                   (the velocity: louder and brighter); the pressure opens
//                   the sound (PRESS: pitch, tone, rate). QUANT (PAS) = a tap
//                   lands on the next 1/16, 1/8, beat or bar while Core runs.
//                   The pad tapped is the one the encoders edit.
//                   Shift + tap = lock / unlock it (GEN, MUTATE, DICE pass it
//                   by; Shift held shows the locks blinking).
//                   Delete + tap = the pad emptied. Duplicate + tap + tap = the
//                   first pad copied onto the second.
//   encoders        PITCH SWEEP LENGTH SPACE DRIVE TONE SPREAD LEVEL of the pad
//                   chosen (the LIVE page: Device + touch an encoder assigns
//                   one elsewhere); Shift = fine.
//   touch strip     ENERGY: below the middle the sequence thins out, above it
//                   the space grows.
// CLIP = the sequence: a row of pads = the lane of that row of sounds, eight
//   steps (Left / Right: steps 1-8 / 9-16; (lot2012 epine64) up to 64 steps, eight
//   pages; Shift + arrow = the page follows the play; Fixed Length + arrow = LEN - / +,
//   Shift: by 16; Double = the sequence twice, 16 > 32 > 64). Tap an empty step = the pad of that
//   row last played (or chosen) plays there; tap a full step = cleared;
//   Shift + tap = softly. A step held + encoder 1 = which pad of the row,
//   encoder 2 = how hard. Clip again (or Note) = the pads.
//   REC (PAS, encoder 3, or Record alone): taps while Core runs are written
//   where they land. A pad held + Record = SAMPLE.
// DEVICE: SON 1/4 (the eight of Note), 2/4 (FAMILY SHAPE RATE CURVE RESO FM
//   NOISE CRUSH), 3/4 (PAN, LOCK), 4/4 LAYER B (lot 0412: B's FAMILY, MIX,
//   DELAY, TRANS, B's LENGTH TONE SWEEP DRIVE); SORTIE (master, row choke, velocity >
//   tone, pressure depth); FX 1/2 ESPACE (size, decay, damping, width, echo,
//   its time on the tempo, its feedback), 2/2 ENVOIS (Core's buses A-D); MOD
//   (ENERGY; CV IN; CV OUT); PAS (sequence on, quantize, REC, rows muted,
//   AUTO STORE; 2/2 the chain); MACHINE (the style of GEN, GEN TARGET, MUTATE
//   amount); + GLOBAL (eight offsets on every pad: what MOD and LIVE move).
// Everywhere: the row above the pads = the tabs; the scene buttons = the 32
//   patterns (each: the 64 sounds, the sequence, the controls): tap = on the
//   next bar, Shift + tap = now, hold = store (empty or the one that plays),
//   Delete + tap = clear, Duplicate + tap = copy, one held + another = chain.
//   New = MUTATE (a pad held: that pad); a pad held + Shift + New = DICE it;
//   New held + a pad of row 1 = GEN in that style (page 1: PSY FOREST DARKPSY
//   PSYCHILL DUB TEKNO FULL-ON GOA; Right = page 2: HI-TECH AMBIENT DOWNTMPO
//   INDUS); Shift + New = GEN again (a new seed); Delete + New = back to the
//   anchor (the last GEN; lot 0812C, it was an Undo); Fixed Length + New = BAKE
//   (the dice of the last pass written in the steps); a step held + encoder 5
//   = COND (lot 0812F). Undo: sixteen levels, Shift + Undo = redo.
#include "../../core/PlayDir.hpp"  // (corrjeu, M9) DIRECTION
#include "../../core/FmtValue.hpp"  // (corr surface) one way to write a value
#include "../Machine.hpp"
#include "../../core/Editor.hpp"
#include "../../core/ShapeCells.hpp"  // (29/12) the shape of a pad
#include "../../core/GenBar.hpp"  // (lot 0812C, gestes) GEN / MUTATE on the bar
#include "../../core/RackXfade.hpp"  // (lot1512 surface) the rack crossfader
#include "../../core/GenFresh.hpp"  // (lot 30) the length of a new line, the last rhythms
#include "../../core/Guide.hpp"
#include "../../core/Live.hpp"
#include "../../core/ModIn.hpp"
#include "../../core/InsertDice.hpp"  // (29/12) the effects of the whole machine: GEN's settings of one
#include "../../core/InsertMod.hpp"  // its targets of MOD, its locks
#include "../../core/AppInsert.hpp"
#include "../../core/PlayWrite.hpp"  // (lot 0812) RecordMode: Record is ÉPINE's
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"
#include "../../core/StylePages.hpp"
#include "../../core/StepGrammar.hpp"  // (lot 0812F, glisse) COND (kAttrNames), trig conditions, FREEZE
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#include "../../core/StripDose.hpp"  // (corrjeu) the strip at rest
#include "Gen.hpp"
#include "Life.hpp"  // (lot 16) the lines drawn, the movers, the effect of a pad
#include "../LevelMatch.hpp"  // (lot 0812I, niveaux) the GEN matched in level

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <algorithm>

namespace pushepine {

using namespace epine;
using push::ButtonColor;
using push::Led;
using push::PushColor;

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// --- the tabs -----------------------------------------------------------------------------
// (corr2 surface, S1 / T11 / X3) the charter's tabs (were SON, SORTIE): the same pages, the same numbers
constexpr const char* kTabTitles[core::TAB_COUNT] = {"SOURCE", "FILTER", "AMP", "FX", "MOD", "SEQ", "MACHINE", "+"};
// (corr surface, B6 / B9: T1, T3) PAS 2/3 GEN (Style 1, Target 7, Mutate 8, as every machine); MACHINE: Master on 1.
constexpr core::TabSet kTabs = {{5, 2, 3, 3, 5, 3, 1, 1}, "GLOBAL", kTabTitles};
enum DevPage {
	DP_NONE, DP_SON1, DP_SON2, DP_SON3, DP_SON4, DP_FILE, DP_DIRT, DP_FOLD, DP_SORTIE, DP_DRAWN, DP_ENV, DP_SPACE, DP_SENDS, DP_PADFX, DP_MOD, DP_CVIN, DP_CVOUT, DP_MOVE1, DP_MOVE2, DP_PAS, DP_GEN, DP_CHAIN, DP_MACHINE, DP_PLUS,
	DP_COUNT
};
// Push-only pages. Keep the panel's flat page numbers (including INSERT 1/2).
constexpr core::TabSet kPanelTabs = {{5, 0, 2, 5, 5, 3, 1, 1}, "GLOBAL", kTabTitles};
constexpr int kPanelIns = 11, kPanelIns2 = 12;
constexpr int panelFlat(int p) {
	return p <= DP_FILE ? p : p == DP_ENV || p == DP_DIRT || p == DP_FOLD ? 10 :
	       p <= DP_DRAWN ? p - 2 : p <= DP_PADFX ? p - 3 : p - 1;
}
constexpr int panelPageOf(int p) {
	return p <= DP_FILE ? p : p <= 7 ? p + 2 : p <= 10 ? p + 3 : p <= kPanelIns2 ? 0 : p + 1;
}
constexpr bool panelRoundTrip() {
	for (int p = 1; p <= 22; ++p)
		if (p != kPanelIns && p != kPanelIns2 && panelFlat(panelPageOf(p)) != p)
			return false;
	return true;
}
static_assert(panelRoundTrip() && panelFlat(DP_PADFX) == 10 && panelFlat(DP_PLUS) == 22, "panel pages");
/// A code of the pages: a param id, a knob of the pad chosen (kPad + k), or one of the X_.
constexpr int kPad = 1000;
constexpr int X_FAMILY = 2000, X_LOCK = 2001, X_AUTOSTORE = 2002, X_REC = 2003, X_STYLE = 2004;
/// (lot 0412) SON 4/4, LAYER B: its family (off below the first), mix, delay,
/// transposition, and four of its knobs.
enum LayerCtl { LC_FAM, LC_MIX, LC_DELAY, LC_TRANS, LC_LENGTH, LC_TONE, LC_SWEEP, LC_DRIVE, LC_COUNT };
constexpr int X_LAYER = 2005;  // + LayerCtl
constexpr int X_LAST = X_LAYER + LC_COUNT - 1;
constexpr int kLayerKnob[LC_COUNT] = {-1, -1, -1, -1, K_LENGTH, K_TONE, K_SWEEP, K_DRIVE};
constexpr const char* kLayerNames[LC_COUNT] = {"B Family", "B Mix", "B Delay", "B Trans", "B Length", "B Tone", "B Sweep", "B Drive"};
constexpr const char* kLayerKeys[LC_COUNT] = {"B_FAMILY", "B_MIX", "B_DELAY", "B_TRANS", "B_LENGTH", "B_TONE", "B_SWEEP", "B_DRIVE"};
/// (lot 0412) MACHINE, encoders 4-5: where a take comes from, how long it is
/// (a pad held + Record takes it: Sampler.hpp).
constexpr int X_SMPSRC = X_LAST + 1, X_SMPLEN = X_LAST + 2;
constexpr int X_LIBERTE = X_LAST + 3;  // (corr surface, B9) LIBERTE read on the GEN page (set by Shift + New + enc 8)
/// (lot2012 filtres3) SON 3/3 encoder 3: the pad's filter MODEL (Sound::model).
constexpr int X_FMODEL = X_LAST + 4;
constexpr int X_PULSES = X_LAST + 5, X_ROTATE = X_LAST + 6;  // (corrjeu) the Euclid of the row of the pad chosen
constexpr int X_FENV = X_LAST + 7;  // (corrfiltres) encoder 4: its ENV (Sound::fenv)
constexpr int X_BURST = X_LAST + 8;  // (lot 2512, machines) encoders 5-8: the pad's volley (Burst), + BurstCtl
enum BurstCtl { BU_N, BU_GAP, BU_CLIMB, BU_ACCEL, BU_COUNT };
constexpr const char* kBurstNames[BU_COUNT] = {"Burst", "Gap", "Climb", "Accel"};
constexpr const char* kBurstKeys[BU_COUNT] = {"BURST", "BURST_GAP", "BURST_CLIMB", "BURST_ACCEL"};
constexpr int X_LIFE = X_BURST + BU_COUNT;  // (lot 16) + LifeCtl (Life.hpp)
constexpr int X_DEPTH = X_LIFE + LF_COUNT;  // the depth of the line under the hand: one of three knobs
enum FileCtl { FC_FOLDER, FC_FILE, FC_CHOP, FC_COUNT };  // (lot 16) a file of the disk on the pad chosen (Files.hpp)
constexpr int X_FILE = X_DEPTH + 1;
constexpr const char* kFileCtlNames[FC_COUNT] = {"Folder", "File", "Chop"};
/// (29/12) FX 3/3, encoders 5-8: the first four of the house's INSERT page, on the whole machine (the effect, MIX, PRE / POST
/// or slot B with Shift, its first setting). Its other settings are on the panel.
constexpr int X_INS = X_FILE + FC_COUNT, kPushIns = 4;
constexpr int X_SH = X_INS + kPushIns;
inline int burstGet(const Burst& b, int c) { return c == BU_N ? b.n : c == BU_GAP ? b.gap : c == BU_CLIMB ? b.climb : b.accel; }
inline void burstSet(Burst& b, int c, int v) {
	const int8_t x = static_cast<int8_t>(clampi(v, -100, 100));
	(c == BU_N ? b.n : c == BU_GAP ? b.gap : c == BU_CLIMB ? b.climb : b.accel) = x;
	b.clamp();
}
inline void burstText(const Burst& b, int c, char* out, size_t size) {
	if (c == BU_N)
		b.n == 0 ? std::snprintf(out, size, "off") : std::snprintf(out, size, "x%d %s", b.hits(), b.n > 0 ? "fade" : "rise");
	else if (c == BU_GAP)
		core::deviceStepName(kBurstGapSteps, b.gap, out, size);
	else
		std::snprintf(out, size, c == BU_CLIMB ? "%+dst" : "%+d%%", c == BU_CLIMB ? b.climb : b.accel);
}
/// (corr3) The same from the value alone: the panel's editor.
inline void burstValueText(int c, int v, char* out, size_t size) {
	Burst b;
	burstSet(b, c, v);
	burstText(b, c, out, size);
}
constexpr const char* kFModelSteps = "ORIG|" OWN_FILTER_TAIL;
enum ChainCtl { CH_NEXT, CH_BARS, CH_COUNT };
constexpr const char* kChainCtlNames[CH_COUNT] = {"Next", "Bars"};
constexpr int kFxSendDuck = 1;  // (corrlis) FX 2/2: REVERB/ECHO/DUCK
constexpr int kPageSlots[DP_COUNT][push::kEncoders] = {
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{kPad + K_PITCH, kPad + K_SWEEP, kPad + K_LENGTH, kPad + K_SPACE, kPad + K_DRIVE, kPad + K_TONE, kPad + K_SPREAD, kPad + K_LEVEL},
	{X_FAMILY, kPad + K_SHAPE, kPad + K_RATE, kPad + K_CURVE, kPad + K_RESO, kPad + K_FM, kPad + K_NOISE, kPad + K_CRUSH},
	{kPad + K_PAN, X_LOCK, X_FMODEL, X_FENV, X_BURST + BU_N, X_BURST + BU_GAP, X_BURST + BU_CLIMB, X_BURST + BU_ACCEL},  // (lot2012 filtres3) + the pad's filter MODEL
	{X_LAYER + LC_FAM, X_LAYER + LC_MIX, X_LAYER + LC_DELAY, X_LAYER + LC_TRANS, X_LAYER + LC_LENGTH, X_LAYER + LC_TONE, X_LAYER + LC_SWEEP, X_LAYER + LC_DRIVE},
	{X_FILE + FC_FOLDER, X_FILE + FC_FILE, kPad + K_SHAPE, kPad + K_RATE, kPad + K_CURVE, kPad + K_STRETCH, kPad + K_FORM, X_FILE + FC_CHOP},  // (lot 16)
	{X_SH + core::shape::SH_FAMT, X_SH + core::shape::SH_FATK, X_SH + core::shape::SH_FDEC, X_SH + core::shape::SH_FSUS,
	 X_SH + core::shape::SH_DRIVE, X_SH + core::shape::SH_DTYPE, X_SH + core::shape::SH_DPLACE, -1},
	{X_SH + core::shape::SH_FOLD, X_SH + core::shape::SH_FTYPE, X_SH + core::shape::SH_FSYM, X_SH + core::shape::SH_FLEVEL,
	 X_SH + core::shape::SH_FVEL, X_SH + core::shape::SH_FPLACE, -1, -1},
	// (corr2 surface, S15) AMPLI: Master on MACHINE 1 alone. (lot 7) + the envelopes of the pad chosen on the free
	// encoders, SOURCE's own knobs: its length and curve, its pitch's sweep, its filter's ENV, its level.
	{kPad + K_LENGTH, P_CHOKE, P_VELTONE, P_PRESS, kPad + K_CURVE, kPad + K_SWEEP, X_FENV, kPad + K_LEVEL},
	// (lot 16) DRAWN: a line along the sound, its points
	{X_LIFE + LF_LINE, X_DEPTH, X_LIFE + LF_CYCLE, X_LIFE + LF_FORM, X_LIFE + LF_POINT, X_LIFE + LF_TIME, X_LIFE + LF_VALUE, X_LIFE + LF_BEND},
	{X_SH + core::shape::SH_ATK, X_SH + core::shape::SH_HOLD, X_SH + core::shape::SH_DEC, -1, -1, -1, -1, -1},
	{P_SIZE, P_DECAY, P_DAMP, P_WIDTH, P_ECHO, P_ETIME, P_EFB, P_SPACE},
	{P_SENDA, P_SENDB, P_SENDC, P_SENDD, P_DUCK, -1, P_DUCKREL, -1},  // (corrlis) + DUCK
	{X_LIFE + LF_FX, kPad + K_FXMIX, kPad + K_FXA, kPad + K_FXB, X_INS, X_INS + 1, X_INS + 2, X_INS + 3},  // (lot 16) the effect of the pad; (29/12) the insert
	{P_ENERGY, P_NRG_SEQ, P_NRG_SPACE, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},  // CV IN: the jacks
	{-1, -1, -1, -1, -1, -1, -1, -1},  // CV OUT
	// (lot 16) the two movers of the pad
	{X_LIFE + LF_MOVE + MC_WAVE, X_LIFE + LF_MOVE + MC_TO, X_LIFE + LF_MOVE + MC_RATE, kPad + K_MOVE1, X_LIFE + LF_MOVE + MC_CLIMB, X_LIFE + LF_MOVE + MC_START, X_LIFE + LF_MOVE + MC_STEP, X_LIFE + LF_MOVE + MC_VALUE},
	{X_LIFE + LF_MOVE + MC_COUNT + MC_WAVE, X_LIFE + LF_MOVE + MC_COUNT + MC_TO, X_LIFE + LF_MOVE + MC_COUNT + MC_RATE, kPad + K_MOVE2, X_LIFE + LF_MOVE + MC_COUNT + MC_CLIMB, X_LIFE + LF_MOVE + MC_COUNT + MC_START, X_LIFE + LF_MOVE + MC_COUNT + MC_STEP, X_LIFE + LF_MOVE + MC_COUNT + MC_VALUE},
	{P_SEQ, P_QUANT, X_REC, P_MUTES, X_PULSES, X_ROTATE, -1, X_AUTOSTORE},  // (corrjeu) 5-6
	{X_STYLE, P_LIFE, P_SERIES, -1, -1, X_LIBERTE, P_GENTARGET, P_MUTAMT},  // (corr surface) PAS 2/3 GEN, as every machine
	{-1, -1, -1, -1, -1, -1, -1, -1},  // CHAIN: Next, Bars
	{P_LEVEL, X_SMPSRC, X_SMPLEN, -1, -1, -1, -1, -1},  // (corr surface) Master on 1 (corr2: here alone); GEN went to PAS 2/3
	{P_GPITCH, P_GSWEEP, P_GLENGTH, P_GSPACE, P_GDRIVE, P_GTONE, P_GSPREAD, P_GLEVEL},
};
constexpr bool allShapeKnobs() {
	for (int j : core::shape::kHitList) {
		int n = 0;
		for (int page : {DP_DIRT, DP_FOLD, DP_ENV})
			for (int code : kPageSlots[page])
				n += code == X_SH + j;
		if (n != 1)
			return false;
	}
	return true;
}
static_assert(allShapeKnobs(), "one Push encoder per hit control");
inline bool padPage(int page) { return page == DP_ENV || page == DP_DIRT || page == DP_FOLD || page == DP_SON1 || page == DP_SON2 || page == DP_SON3 || page == DP_SON4 || page == DP_FILE || page == DP_DRAWN || page == DP_PADFX || page == DP_MOVE1 || page == DP_MOVE2; }

// --- MOD, LIVE, the editor: the table of the settings --------------------------------------
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	if (page <= 0 || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders || el != 0)
		return false;
	int id = kPageSlots[page][enc];
	if (id < 0 || id >= P_COUNT)
		return false;
	const ParamDef& d = param(id);
	char key[24];
	controlKey(id, key, sizeof(key));
	m.set(key, "", d.shortName, id, d.min, d.max, stepped(id));
	return true;
}
/// The natural sources of CV OUT: a gate at each hit, the voices' level.
enum Natural { NAT_TRIG, NAT_ENV, NAT_COUNT };
inline const core::CvNatural* naturals() {
	static const core::CvNatural n[NAT_COUNT] = {{"@TRIG", "TRIG", core::CV_GATE}, {"@ENV", "LEVEL", core::CV_UNI}};
	return n;
}
/// (corrmod) The knobs of each pad, targets of MOD, LIVE, the macros and the XL: after
/// every setting of before (saved by key, "12_CUTOFF": none moves).
constexpr int kKnobMod = 4096;  // + pad * K_BASE + knob; (lot 16) then the new ones, pad by pad
constexpr int kKnobModNew = kKnobMod + kPads * K_BASE;
inline int knobModRef(int pad, int k) { return k < K_BASE ? kKnobMod + pad * K_BASE + k : kKnobModNew + pad * K_NEW + k - K_BASE; }
inline bool knobModOf(int ref, int& pad, int& k) {
	if (ref < kKnobMod || ref >= kKnobModNew + kPads * K_NEW)
		return false;
	const bool young = ref >= kKnobModNew;
	const int i = ref - (young ? kKnobModNew : kKnobMod), n = young ? K_NEW : K_BASE;
	pad = i / n;
	k = i % n + (young ? K_BASE : 0);
	return true;
}
/// (29/12) The insert of the whole machine, a target too: its MIX, then the main settings of every effect (core/InsertMod.hpp).
constexpr int kInsDose = kKnobModNew + kPads * K_NEW;
constexpr int kInsRefBase = kInsDose + 1;
inline bool insRef(int ref) { return ref >= kInsDose && ref < kInsRefBase + core::kInsertModCount; }
/// (lot 16) The page of a knob that came with the lines, the movers, the effect.
inline int newKnobPage(int k) {
	return k <= K_DLEVEL ? DP_DRAWN : k == K_MOVE1 ? DP_MOVE1 : k == K_MOVE2 ? DP_MOVE2 : k <= K_FXB ? DP_PADFX : DP_FILE;
}
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 1, describeControl);
		t.setNaturals(naturals(), NAT_COUNT, false);
		for (int pad = 0; pad < kPads; pad++)
			for (int page = DP_SON1; page <= DP_SON3; page++)
				for (int e = 0; e < push::kEncoders; e++) {
					const int k = kPageSlots[page][e] - kPad;
					if (k < 0 || k >= K_COUNT)
						continue;
					core::ModTarget m;
					char key[24], pre[4];
					std::snprintf(pre, sizeof(pre), "%d", pad + 1);
					std::snprintf(key, sizeof(key), "%d_%s", pad + 1, kKnobKeys[k]);
					m.set(key, pre, knob(k).shortName, knobModRef(pad, k), knob(k).min, knob(k).max, false);
					t.add(m, core::TAB_SOURCE, page);
				}
		for (int pad = 0; pad < kPads; pad++)
			for (int k = K_BASE; k < K_COUNT; k++) {
				core::ModTarget m;
				char key[24], pre[4];
				std::snprintf(pre, sizeof(pre), "%d", pad + 1);
				std::snprintf(key, sizeof(key), "%d_%s", pad + 1, kKnobKeys[k]);
				m.set(key, pre, knob(k).shortName, knobModRef(pad, k), knob(k).min, knob(k).max, false);
				t.add(m, kTabs.tabOf(newKnobPage(k)), newKnobPage(k));
			}
		core::ModTarget dose;  // (29/12)
		dose.set("INS_DOSE", "", "Ins Mix", kInsDose, 0.f, 1.f, false);
		t.add(dose, core::TAB_FX, DP_PADFX);
		core::insertModAdd(t, "", "", kInsRefBase, core::TAB_FX, DP_PADFX);
		return &t;
	}();
	return *table;
}
constexpr int kEditChain = P_COUNT;  // + CH_NEXT, CH_BARS
constexpr int kEditAutoStore = kEditChain + CH_COUNT;
constexpr int kEditPad = kEditAutoStore + 1;  // + K_COUNT: the knobs of the pad chosen
constexpr int kEditFamily = kEditPad + K_COUNT;
constexpr int kEditLock = kEditFamily + 1;
constexpr int kEditRec = kEditLock + 1;
constexpr int kEditStyle = kEditRec + 1;
constexpr int kEditLayer = kEditStyle + 1;  // + LayerCtl (lot 0412)
constexpr int kEditSmpSrc = kEditLayer + LC_COUNT;  // (lot 0412) the takes
constexpr int kEditSmpLen = kEditSmpSrc + 1;
constexpr int kEditFModel = kEditSmpLen + 1;  // (lot2012 filtres3) the pad's filter MODEL
constexpr int kEditFEnv = kEditFModel + 1;  // (corrfiltres) its ENV
constexpr int kEditBurst = kEditFEnv + 1;  // (lot 2512, machines) + BurstCtl
constexpr int kEditPulses = kEditBurst + BU_COUNT;  // (corr3) the row of the pad chosen, on the panel; the length
constexpr int kEditRotate = kEditPulses + 1;
constexpr int kEditLength = kEditRotate + 1;
constexpr int kEditLife = kEditLength + 1;  // (lot 16) + LifeCtl
constexpr int kEditDraw = kEditLife + LF_COUNT;  // the panel's mouse: + line * (points + 2): a point put, added, taken away
constexpr int kDrawAdd = kDrawPts, kDrawDel = kDrawPts + 1, kDrawRefs = kDrawPts + 2;
constexpr int kEditFile = kEditDraw + DR_COUNT * kDrawRefs;  // + FileCtl
constexpr int kEditShape = kEditFile + FC_COUNT;  // (29/12) + core::shape::Ctl: Sound::shape of the pad chosen
constexpr int kEditLast = kEditShape + core::shape::SH_COUNT - 1;
constexpr int kEditPadIns = kEditLast + 1;  // choose, mix, 8 settings; explicitly addressed pad
static_assert(kEditPadIns + 9 < core::kEditValuesMax, "the refs of the editor fit");
/// A point in one number (24 bits: a float holds them).
inline float drawPack(int x, int y, int bend) { return static_cast<float>(x | (y + 100) << 8 | (bend + 100) << 16); }
/// (lot 0412) Layer B's controls: their range, their value, set.
inline void layerRange(int c, float& lo, float& hi) {
	switch (c) {
		case LC_FAM: lo = -1.f; hi = static_cast<float>(F_COUNT - 1); break;  // (lot2012 epine2) the seven after SAMPLE too (SAMPLE skipped)
		case LC_MIX: lo = 0.f; hi = 1.f; break;
		case LC_DELAY: lo = 0.f; hi = kLayerDelayMax; break;
		case LC_TRANS: lo = -24.f; hi = 24.f; break;
		default: lo = knob(kLayerKnob[c]).min; hi = knob(kLayerKnob[c]).max; break;
	}
}
inline float layerValue(const Sound& s, int c) {
	const Layer& L = s.layer;
	switch (c) {
		case LC_FAM: return L.on ? static_cast<float>(L.fam) : -1.f;
		case LC_MIX: return L.mix;
		case LC_DELAY: return L.delay;
		case LC_TRANS: return L.trans;
		default: return L.k[kLayerKnob[c]];
	}
}
/// Layer B of `s` takes family `f` (-1 = off); a layer that was off starts at
/// the middle of the family's recipe, its seed from the pad's.
inline void layerFamily(Sound& s, int f, int pad) {
	Layer& L = s.layer;
	if (f < 0) {
		L.on = false;
		return;
	}
	f = clampi(f, 0, F_COUNT - 1);
	if (f == F_SAMPLE)  // (lot2012 epine2) a layer plays no take: stepped over, on the way it was turned
		f = L.on && L.fam > F_SAMPLE ? F_SAMPLE - 1 : F_SAMPLE + 1;
	if (!L.on) {
		L = Layer();
		const Recipe& rc = recipe(f);
		for (int k = 0; k < K_BASE; k++)
			L.k[k] = clampKnob(k, 0.5f * (rc.lo[k] + rc.hi[k]));
		L.seed = hash32(static_cast<uint32_t>(pad * 389 + f + 7) ^ s.seed) | 1u;
		L.on = true;
	}
	L.fam = static_cast<uint8_t>(f);
}
inline void layerSet(Sound& s, int c, float v, int pad) {
	Layer& L = s.layer;
	switch (c) {
		case LC_FAM: layerFamily(s, std::isfinite(v) ? static_cast<int>(std::lround(v)) : -1, pad); break;
		case LC_MIX: L.mix = clampMix(v); break;
		case LC_DELAY: L.delay = clampDelay(v); break;
		case LC_TRANS: L.trans = clampTrans(std::isfinite(v) ? std::round(v * 2.f) * 0.5f : 0.f); break;
		default:
			if (c > 0 && c < LC_COUNT)
				L.k[kLayerKnob[c]] = clampKnob(kLayerKnob[c], v);
			break;
	}
}
/// (corr3) A control of layer B in words from its value: the Push and the panel's editor.
inline void layerValueText(int c, float v, char* out, size_t size) {
	switch (c) {
		case LC_FAM: std::snprintf(out, size, "%s", v < -0.5f ? "OFF" : kFamNames[clampi(static_cast<int>(std::lround(v)), 0, F_COUNT - 1)]); break;
		case LC_MIX: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case LC_DELAY: std::snprintf(out, size, "%dms", static_cast<int>(std::lround(v * 1000.f))); break;
		case LC_TRANS: std::snprintf(out, size, "%+.1fst", static_cast<double>(v)); break;
		default: knobText(kLayerKnob[c], v, out, size); break;
	}
}
inline void layerText(const Sound& s, int c, char* out, size_t size) {
	if (!s.layer.on && c != LC_FAM) {
		std::snprintf(out, size, "--");
		return;
	}
	layerValueText(c, layerValue(s, c), out, size);
}
/// `pad`, `fam`: the pad chosen and its family (-1: empty), what the knobs of SOUND name and move.
/// (lot 16) `fx` its effect, `line` the one drawn: what their knobs are.
inline void editorBuild(core::EditorTable& t, int pad = 0, int fam = -1, int fx = 0, int line = 0) {
	t.build(kPanelTabs, 1, [fam, fx, line](int page, int enc, int el, core::EditCell& c) {
		page = panelPageOf(page);  // (29/12) the insert's two draw themselves
		if (el != 0)
			return false;
		if (page == DP_CHAIN) {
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
		if (page <= 0 || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders)
			return false;
		int code = kPageSlots[page][enc];
		if (code == X_DEPTH)
			code = kPad + K_DPITCH + line;
		if (code >= X_LIFE && code < X_LIFE + LF_COUNT) {  // (lot 16)
			const int lc = code - X_LIFE;
			float lo, hi;
			lifeRange(lc, lo, hi);
			char key[24];
			lifeKey(lc, key, sizeof(key));
			c.t.set(key, "", lifeName(lc), kEditLife + lc, lo, hi, true);
			const Sound rest;
			c.def = static_cast<float>(lifeValue(rest, LifeCursor(), lc));
			c.turned = hi - lo > 15.f || lc == LF_POINT || (lc < LF_FX && lc >= LF_MOVE && (lc - LF_MOVE) % MC_COUNT == MC_STEP);
			return true;
		}
		if (code >= X_FILE && code < X_FILE + FC_COUNT) {
			static const char* const kKeys[FC_COUNT] = {"FILE_FOLDER", "FILE", "FILE_CHOP"};
			static constexpr float kMost[FC_COUNT] = {511.f, 9999.f, 1.f};
			const int f = code - X_FILE;
			c.t.set(kKeys[f], "", kFileCtlNames[f], kEditFile + f, f == FC_FILE ? -1.f : 0.f, kMost[f], true);
			c.def = f == FC_FILE ? -1.f : 0.f;
			c.turned = f != FC_CHOP;
			return true;
		}
		if (code == X_PULSES || code == X_ROTATE || (page == DP_PAS && enc == 6)) {  // (corr3) the panel had no way to them
			const bool pulses = code == X_PULSES, rotate = code == X_ROTATE;
			c.t.set(pulses ? "PULSES" : rotate ? "ROTATE" : "LENGTH", "", pulses ? "Pulses" : rotate ? "Rotate" : "Length",
			        pulses ? kEditPulses : rotate ? kEditRotate : kEditLength, pulses ? 0.f : rotate ? -32.f : 1.f,
			        rotate ? 32.f : static_cast<float>(kStepsMax), true);
			c.def = pulses || rotate ? 0.f : 16.f;
			c.turned = true;
			return true;
		}
		if (code >= kPad && code < kPad + K_COUNT) {
			int k = code - kPad;
			const KnobDef& d = knob(k);
			const char* own = fam >= 0 ? hostKnobName(fam, k) : nullptr;  // (corr3) as the Push names it
			if (k == K_FXA || k == K_FXB)
				own = kPadFxKnobs[clampi(fx, 0, PX_COUNT - 1)][k - K_FXA];
			else if (k <= K_DLEVEL && k >= K_DPITCH)
				own = "Depth";
			// LENGTH and LEVEL are also those of the pattern and of the machine: here the pad's
			c.t.set(k == K_LENGTH ? "PAD_LENGTH" : k == K_LEVEL ? "PAD_LEVEL" : kKnobKeys[k], "", own ? own : d.shortName, kEditPad + k, d.min, d.max, false);
			c.def = d.def;
			return true;
		}
		if (code >= X_LAYER && code <= X_LAST) {  // (lot 0412) LAYER B
			int lc = code - X_LAYER;
			float lo, hi;
			layerRange(lc, lo, hi);
			c.t.set(kLayerKeys[lc], "", kLayerNames[lc], kEditLayer + lc, lo, hi, lc == LC_FAM);
			c.def = lc == LC_FAM ? -1.f : (lc == LC_MIX ? 0.6f : (lc >= LC_LENGTH ? knob(kLayerKnob[lc]).def : 0.f));
			return true;
		}
		if (code == X_SMPSRC) {
			c.t.set("SMP_SOURCE", "", "Source", kEditSmpSrc, 0.f, static_cast<float>(kSmpSources - 1), true);
			c.def = 0.f;
			return true;
		}
		if (code == X_SMPLEN) {
			c.t.set("SMP_LENGTH", "", "Smp Len", kEditSmpLen, 1.f, kSmpMaxSec, false);
			c.def = 2.f;
			return true;
		}
		if (code == X_FMODEL) {  // (lot2012 filtres3)
			c.t.set("FMODEL", "", "Model", kEditFModel, 0.f, static_cast<float>(core::kOwnFilters - 1), true);
			c.def = 0.f;
			return true;
		}
		if (code == X_FENV) {  // (corrfiltres)
			c.t.set("FENV", "", "Env", kEditFEnv, -1.f, 1.f, false);
			c.def = 0.f;
			return true;
		}
		if (code >= X_BURST && code < X_BURST + BU_COUNT) {  // (lot 2512, machines)
			const int b = code - X_BURST;
			static constexpr float kLo[BU_COUNT] = {-kBurstMax, 0.f, -12.f, -50.f}, kHi[BU_COUNT] = {kBurstMax, kBurstGaps - 1, 12.f, 50.f};
			c.t.set(kBurstKeys[b], "", kBurstNames[b], kEditBurst + b, kLo[b], kHi[b], true);
			c.def = b == BU_GAP ? 4.f : 0.f;
			return true;
		}
		switch (code) {
			case X_FAMILY:
				c.t.set("FAMILY", "", "Family", kEditFamily, 0.f, static_cast<float>(F_COUNT - 1), true);
				c.def = 0.f;
				return true;
			case X_LOCK:
				c.t.set("LOCK", "", "Lock", kEditLock, 0.f, 1.f, true);
				c.def = 0.f;
				return true;
			case X_AUTOSTORE:
				c.t.set("AUTOSTORE", "", "AutoStor", kEditAutoStore, 0.f, 1.f, true);
				c.def = 1.f;
				return true;
			case X_REC:
				c.t.set("REC", "", "Rec", kEditRec, 0.f, 1.f, true);
				c.def = 0.f;
				return true;
			case X_STYLE:
				c.t.set("STYLE", "", "Style", kEditStyle, 0.f, static_cast<float>(GS_COUNT - 1), true);
				c.def = 0.f;
				return true;
			default: break;
		}
		if (!describeControl(page, enc, el, c.t))
			return false;
		c.def = param(c.t.ref).def;
		if (param(c.t.ref).unit == U_BITS)
			c.turned = true;
		return true;
	});
	t.setElement(0, "P");
	t.setPage(panelFlat(DP_CVIN), core::EP_EMPTY, "MOD:CV IN (jacks)");
	t.setPage(panelFlat(DP_CVOUT), core::EP_EMPTY, "MOD:CV OUT (jacks)");
	t.setPage(panelFlat(DP_CHAIN), core::EP_CELLS, "SEQ:CHAIN");
	t.setPage(DP_FILE, core::EP_CELLS, "SOURCE:FILE");  // (lot 16)
	t.setPage(panelFlat(DP_DRAWN), core::EP_CELLS, "AMP:DRAWN LINES");
	t.setPage(panelFlat(DP_PADFX), core::EP_CELLS, "FX:THIS PAD'S");
	t.setPage(kPanelIns, core::EP_INSERT, "FX:INSERT");  // (29/12)
	t.setPage(kPanelIns2, core::EP_INSERT2, "FX:INSERT 2");
	t.setPage(panelFlat(DP_MOVE1), core::EP_CELLS, "MOD:MOVER 1");
	t.setPage(panelFlat(DP_MOVE2), core::EP_CELLS, "MOD:MOVER 2");
	core::shape::addCells(t, panelFlat(DP_PADFX), 0, "", kEditShape, core::shape::kHitList, core::shape::kHitCount);  // (29/12)
	t.linkMods(modTable());
	for (int i = 0; i < t.count; i++) {  // (corr3) the knobs of a pad: its own targets ("12_CUTOFF")
		const int k = t.c[i].t.ref - kEditPad;
		if (k < 0 || k >= K_COUNT)
			continue;
		char key[24];
		std::snprintf(key, sizeof(key), "%d_%s", pad + 1, kKnobKeys[k]);
		t.c[i].mod = static_cast<int16_t>(modTable().find(key));
	}
}
/// The buttons of the panel's editor: GEN in a style, MUTATE, DICE, the bank.
enum PanelAction { PA_GEN, PA_MUTATE = PA_GEN + GS_COUNT, PA_DICE, PA_USER_SAVE, PA_LINE, PA_CHOP = PA_LINE + DR_COUNT, PA_CHOPALL, PA_VEL, PA_PROB, PA_STEPCOPY,
                   PA_PAD,  // (app) a gesture of its page on a pad: `b` = PadDo << 16 | the other pad << 8 | the pad
                   PA_COUNT };  // (lot 16) PA_LINE: the line the panel shows (nothing to undo)

enum PadDo { PD_LOCK, PD_DICE, PD_KEEP, PD_PASTE, PD_ONTO, PD_EMPTY, PD_CHOP, PD_CHOPALL, PD_ROW, PD_KIT, PD_SWAP };

/// The colours of a family on the pads.
/// (lot 0412) A knob's name on the pad chosen: what it moves on a hosted family.
inline const char* padKnobName(const Sound& s, int k) {
	if (k == K_FXA || k == K_FXB)  // (lot 16) as its effect names them
		return kPadFxKnobs[s.fx < PX_COUNT ? s.fx : 0][k - K_FXA];
	const char* n = s.on ? hostKnobName(s.fam, k) : nullptr;
	return n ? n : knob(k).shortName;
}
inline PushColor famColor(int f) { return static_cast<PushColor>(kFamHue[clampi(f, 0, F_COUNT - 1)] + 1); }
inline PushColor famDim(int f) { return static_cast<PushColor>(kFamHue[clampi(f, 0, F_COUNT - 1)] + 2); }
inline PushColor famDark(int f) { return static_cast<PushColor>(kFamHue[clampi(f, 0, F_COUNT - 1)] + 3); }
inline PushColor famLight(int f) { return static_cast<PushColor>(kFamHue[clampi(f, 0, F_COUNT - 1)]); }

// --- the patch text of the pads and the sequence ------------------------------------------
inline void soundText(const Sound& s, std::string& out) {
	char b[64];
	std::snprintf(b, sizeof(b), "%d %d %d %u", s.fam, s.on ? 1 : 0, s.lock ? 1 : 0, static_cast<unsigned>(s.seed));
	out += b;
	for (int k = 0; k < K_BASE; k++) {
		std::snprintf(b, sizeof(b), " %.9g", static_cast<double>(s.k[k]));
		out += b;
	}
	// (lot 0412) Layer B, only when on: " L fam seed k... mix delay trans".
	if (s.layer.on) {
		const Layer& L = s.layer;
		std::snprintf(b, sizeof(b), " L %d %u", L.fam, static_cast<unsigned>(L.seed));
		out += b;
		for (int k = 0; k < K_BASE; k++) {
			std::snprintf(b, sizeof(b), " %.9g", static_cast<double>(L.k[k]));
			out += b;
		}
		std::snprintf(b, sizeof(b), " %.9g %.9g %.9g", static_cast<double>(L.mix), static_cast<double>(L.delay), static_cast<double>(L.trans));
		out += b;
	}
	if (s.fam == F_SAMPLE) {  // (lot 0412) the take it plays
		std::snprintf(b, sizeof(b), " S %d", s.slot);
		out += b;
	}
	if (s.model != 0) {  // (lot2012 filtres3) the filter MODEL (absent: ORIG)
		std::snprintf(b, sizeof(b), " F %d", s.model);
		out += b;
	}
	if (s.fenv != 0.f && s.model != 0) {  // (corrfiltres) its ENV (absent: 0); (29/12) without a MODEL: lifeWrite's V
		std::snprintf(b, sizeof(b), " E %.6g", static_cast<double>(s.fenv));
		out += b;
	}
	if (s.burst.n != 0) {  // (lot 2512, machines) its BURST (absent: one hit)
		std::snprintf(b, sizeof(b), " B %d %d %d %d", s.burst.n, s.burst.gap, s.burst.climb, s.burst.accel);
		out += b;
	}
	lifeWrite(s, out);  // (lot 16)
}
/// Reads what soundText wrote (from `p`); returns where it stopped.
inline const char* soundRead(Sound& s, const char* p) {
	char* end = nullptr;
	auto num = [&](double fallback) -> double {
		while (*p == ' ')
			p++;
		if (*p == '\n' || !*p)
			return fallback;
		double v = std::strtod(p, &end);
		if (end == p)
			return fallback;
		p = end;
		return v;
	};
	s = Sound();
	s.fam = static_cast<uint8_t>(clampi(static_cast<int>(num(0.0)), 0, F_COUNT - 1));
	s.on = num(0.0) > 0.5;
	s.lock = num(0.0) > 0.5;
	double sd = num(1.0);
	s.seed = sd >= 1.0 && sd < 4294967296.0 ? static_cast<uint32_t>(sd) : 1u;
	for (int k = 0; k < K_BASE; k++)
		s.k[k] = clampKnob(k, static_cast<float>(num(knob(k).def)));
	// (lot 0412) Layer B (absent in the texts of before: off).
	while (*p == ' ')
		p++;
	if (p[0] == 'L' && p[1] == ' ') {
		p += 2;
		Layer& L = s.layer;
		L.on = true;
		L.fam = static_cast<uint8_t>(clampi(static_cast<int>(num(0.0)), 0, F_COUNT - 1));  // (lot2012 epine2) the seven too
		if (L.fam == F_SAMPLE)
			L.fam = F_SAMPLE - 1;
		double ls = num(1.0);
		L.seed = ls >= 1.0 && ls < 4294967296.0 ? static_cast<uint32_t>(ls) : 1u;
		for (int k = 0; k < K_BASE; k++)
			L.k[k] = clampKnob(k, static_cast<float>(num(knob(k).def)));
		L.mix = clampMix(static_cast<float>(num(0.6)));
		L.delay = clampDelay(static_cast<float>(num(0.0)));
		L.trans = clampTrans(static_cast<float>(num(0.0)));
		while (*p == ' ')
			p++;
	}
	if (p[0] == 'S' && p[1] == ' ') {  // (lot 0412) SAMPLE: its take
		p += 2;
		s.slot = static_cast<uint8_t>(clampi(static_cast<int>(num(0.0)), 0, kSmpSlots + kFiles - 1));
		while (*p == ' ')
			p++;
	}
	if (p[0] == 'F' && p[1] == ' ') {  // (lot2012 filtres3) the filter MODEL
		p += 2;
		s.model = static_cast<uint8_t>(clampi(static_cast<int>(num(0.0)), 0, core::kOwnFilters - 1));
		while (*p == ' ')
			p++;
	}
	if (p[0] == 'E' && p[1] == ' ') {  // (corrfiltres) its ENV
		p += 2;
		const float env = clampFenv(static_cast<float>(num(0.0)));
		s.fenv = s.model != 0 ? env : 0.f;  // (29/12) written without a MODEL before this one: it was not heard, the pad stays as it was
		while (*p == ' ')
			p++;
	}
	if (p[0] == 'B' && p[1] == ' ') {  // (lot 2512, machines) its BURST
		p += 2;
		for (int c = 0; c < BU_COUNT; c++)
			burstSet(s.burst, c, static_cast<int>(clampi(static_cast<int>(num(0.0)), -100, 100)));
		while (*p == ' ')
			p++;
	}
	while (lifeRead(s, p, num))  // (lot 16)
		while (*p == ' ')
			p++;
	return p;
}
/// A kit: one line a pad that holds something ("<tag> <pad> fam on lock seed k...").
inline void kitText(const Kit& kit, const char* tag, std::string& out) {
	char b[32];
	Sound rest;
	for (int i = 0; i < kPads; i++) {
		const Sound& s = kit.pad[i];
		if (!s.on && !s.lock && s.same(rest))
			continue;
		std::snprintf(b, sizeof(b), "%s %d ", tag, i);
		out += b;
		soundText(s, out);
		out += "\n";
	}
	for (int p = 0; p < kPads; ++p) {
		if (!kit.inserts.id[p])
			continue;
		const PadInsert a = kit.inserts.get(p);
		const auto& spec = core::insertSpec(a.fx);
		char line[128];
		std::snprintf(line, sizeof(line), "%s pfx %d %d %s %.9g", tag, p, int(a.generated), spec.key, double(a.mix));
		out += line;
		for (int k = 0; k < spec.count; ++k) {
			std::snprintf(b, sizeof(b), " %.9g", double(a.p[k]));
			out += b;
		}
		out += '\n';
	}
	if (std::fabs(kit.trim - 1.f) > 1e-6f) {  // (lot 0812I, niveaux) the GEN's trim (a kit of before: no line)
		out += tag;
		std::snprintf(b, sizeof(b), " trim %.6g\n", static_cast<double>(kit.trim));
		out += b;
	}
}
/// "pfx pad gen key mix p..." or "trim <g>" after a "<tag> " (a pad line's place): the
/// kit's trim read, true; anything else, false (a pad line). An ÉPINE of before
/// reads the line as a pad it does not have and passes it by.
inline bool trimRead(Kit& kit, const char* p) {
	while (*p == ' ')
		p++;
	if (!std::strncmp(p, "pfx ", 4)) {
		// One line only, shared by the patch, scenes and user bank.
		char line[320] = {}, key[48] = {};
		std::memcpy(line, p, std::min(sizeof(line) - 1, std::strcspn(p, "\r\n")));
		int pad, gen, n = 0;
		if (std::sscanf(line, "pfx %d %d %47s %n", &pad, &gen, key, &n) != 3 || pad < 0 || pad >= kPads)
			return true;
		PadInsert a;
		a.choose(core::insertFind(key));
		if (!a.fx)
			return true;
		a.generated = gen != 0;
		const auto& spec = core::insertSpec(a.fx);
		char* cur = line + n;
		for (int k = -1; k < spec.count; ++k) {
			char* end = nullptr;
			const float v = std::strtof(cur, &end);
			if (end == cur || !std::isfinite(v))
				return true;
			(k < 0 ? a.mix : a.p[k]) = core::InsertState::clampSetting(v, k < 0 ? 0 : spec.p[k].steps);
			cur = end;
		}
		kit.inserts.put(pad, a);
		return true;
	}
	if (std::strncmp(p, "trim ", 5))
		return false;
	kit.trim = clampTrim(static_cast<float>(std::strtod(p + 5, nullptr)));
	return true;
}
/// (lot2012 mesure2) The columns a sequence writes: 16 as before, its length when longer.
inline int seqCols(const Seq& q) { return q.steps() > kSteps ? q.steps() : kSteps; }
inline void seqText(const Seq& q, const char* tag, std::string& out) {
	char b[32];
	const int n = seqCols(q);
	for (int r = 0; r < kRows; r++) {
		bool any = false;
		for (int s = 0; s < n; s++)
			any = any || q.cell[r][s];
		if (!any)
			continue;
		std::snprintf(b, sizeof(b), "%s %d", tag, r);
		out += b;
		for (int s = 0; s < n; s++) {
			std::snprintf(b, sizeof(b), " %d:%d", q.cell[r][s], q.vel[r][s]);
			out += b;
		}
		out += "\n";
	}
}
/// (lot 0812F, glisse, G3) The conditions of the rows that have one:
/// "<tag> <row> c0 c1 ... c15" (core::TrigCond numbers).
/// (lot2012 recolte2) The same for any table of a step (PROB's drop: "prb",
/// RATCH: "rat").
inline void rowsText(const uint8_t (&a)[kRows][kStepsMax], const char* tag, std::string& out, int n = kSteps) {
	char b[32];
	for (int r = 0; r < kRows; r++) {
		bool any = false;
		for (int s = 0; s < n; s++)
			any = any || a[r][s];
		if (!any)
			continue;
		std::snprintf(b, sizeof(b), "%s %d", tag, r);
		out += b;
		for (int s = 0; s < n; s++) {
			std::snprintf(b, sizeof(b), " %d", a[r][s]);
			out += b;
		}
		out += "\n";
	}
}
inline void rowsRead(uint8_t (&a)[kRows][kStepsMax], int r, const char* p, int limit) {
	if (r < 0 || r >= kRows)
		return;
	for (int s = 0; s < kStepsMax; s++) {
		while (*p == ' ')
			p++;
		char* end = nullptr;
		long c = std::strtol(p, &end, 10);
		if (end == p)
			return;
		p = end;
		a[r][s] = static_cast<uint8_t>(c < 0 || c >= limit ? 0 : c);
	}
}
inline void condText(const Seq& q, const char* tag, std::string& out) { rowsText(q.cond, tag, out, seqCols(q)); }
/// (lot2012 mesure2) "<tag> <len>" when the sequence is not of 16 steps.
inline void lenText(const Seq& q, const char* tag, std::string& out) {
	if (q.len == 16)
		return;
	char b[32];
	std::snprintf(b, sizeof(b), "%s %d\n", tag, q.steps());
	out += b;
}
inline void condRowRead(Seq& q, int r, const char* p) { rowsRead(q.cond, r, p, core::kTrigConds); }
/// (lot2012 restes3) MICRO, rows that have one: "<tag> <row> m0 m1 ..." (1/240 of a step);
/// the locks, steps that have one: "<ltag> <row> <step> KEY=v ..." (the knob's value).
inline void extrasText(const Seq& q, const char* tag, const char* ltag, std::string& out) {
	char b[48];
	const int n = seqCols(q);
	for (int r = 0; r < kRows; r++) {
		bool any = false;
		for (int st = 0; st < n; st++)
			any = any || q.micro[r][st];
		if (any) {
			std::snprintf(b, sizeof(b), "%s %d", tag, r);
			out += b;
			for (int st = 0; st < n; st++) {
				std::snprintf(b, sizeof(b), " %d", q.micro[r][st]);
				out += b;
			}
			out += "\n";
		}
		for (int st = 0; st < n; st++) {
			if (!q.locked(r, st))
				continue;
			std::snprintf(b, sizeof(b), "%s %d %d", ltag, r, st);
			out += b;
			const uint8_t* K = q.lockK(r, st);
			for (int i = 0; i < kStepLocks && K[i]; i++) {
				std::snprintf(b, sizeof(b), " %s=%.9g", lockKey(K[i] - 1), static_cast<double>(q.lockV(r, st, i)));
				out += b;
			}
			out += "\n";
		}
	}
}
inline void microRowRead(Seq& q, int r, const char* p) {
	if (r < 0 || r >= kRows)
		return;
	for (int st = 0; st < kStepsMax; st++) {
		char* end = nullptr;
		long m = std::strtol(p, &end, 10);
		if (end == p)
			return;
		p = end;
		q.micro[r][st] = static_cast<int8_t>(m < -kMicroMax ? -kMicroMax : (m > kMicroMax ? kMicroMax : m));
	}
}
/// The rest of a "lck" line (after its row and step): KEY=v ..., the keys a later version
/// adds passed by.
inline void lockRowRead(Seq& q, int r, int st, const char* p) {
	if (r < 0 || r >= kRows || st < 0 || st >= kStepsMax)
		return;
	char w[40];
	for (;;) {
		while (*p == ' ')
			p++;
		int n = 0;
		while (*p && *p != ' ' && *p != '\n' && *p != '\r') {
			if (n + 1 < static_cast<int>(sizeof(w)))
				w[n++] = *p;
			p++;
		}
		w[n] = 0;
		if (!n)
			return;
		char* eq = std::strchr(w, '=');
		if (!eq)
			continue;
		*eq = 0;
		for (int k = 0; k < K_COUNT; k++)
			if (!std::strcmp(kKnobKeys[k], w)) {
				float v = static_cast<float>(std::strtod(eq + 1, nullptr));
				const int i = q.lockSlot(r, st, k, 0.f);
				if (i >= 0)  // (lot2012 epine64) -1: the pool is full
					q.setLockV(r, st, i, core::nativeOffset(v) ? v : clampKnob(k, std::isfinite(v) ? v : knob(k).def));
			}
		for (int k = 0; k < IL_COUNT; k++)  // (29/12) the insert's
			if (!std::strcmp(kInsLockKeys[k], w)) {
				const float v = static_cast<float>(std::strtod(eq + 1, nullptr));
				const int i = q.lockSlot(r, st, K_COUNT + k, 0.f);
				if (i >= 0)
					q.setLockV(r, st, i, core::hasOffset(v) ? v : v > 0.f ? std::min(v, 1.f) : 0.f);
			}
	}
}
/// (29/12) The insert of a patch: "<tag> fx=... mix=..." (core::InsertState::write), nothing when it is as on a new machine.
inline void insertText(const core::InsertState& ins, const char* tag, std::string& out) {
	static const core::InsertState rest;
	if (ins == rest)
		return;
	char b[core::kInsertTextMax];
	ins.write(b, sizeof(b));
	out += tag;
	out += ' ';
	out += b;
	out += '\n';
}
/// The rest of its line, up to its end.
inline void insertRead(core::InsertState& ins, const char* p) {
	const char* end = p;
	while (*end && *end != '\n' && *end != '\r')
		end++;
	ins.read(std::string(p, static_cast<size_t>(end - p)).c_str());
}
constexpr int kRatchMax = 8;  // (lot2012 recolte2) RATCH x1..x8
inline void seqRowRead(Seq& q, int r, const char* p) {
	if (r < 0 || r >= kRows)
		return;
	for (int s = 0; s < kStepsMax; s++) {
		while (*p == ' ')
			p++;
		if (!*p || *p == '\n')
			return;
		char* end = nullptr;
		long c = std::strtol(p, &end, 10);
		if (end == p)
			return;
		p = end;
		long v = 100;
		if (*p == ':') {
			p++;
			v = std::strtol(p, &end, 10);
			p = end;
		}
		q.cell[r][s] = static_cast<int8_t>(clampi(static_cast<int>(c), 0, kCols));
		q.vel[r][s] = static_cast<uint8_t>(clampi(static_cast<int>(v), 0, 127));
	}
}

/// The "pad <i> ..." lines of a text (the bank's kit) into `kit` (emptied first).
inline void kitLoad(Kit& kit, const char* text) {
	kit = Kit();
	const char* p = text;
	while (p && *p) {
		if (!std::strncmp(p, "pad ", 4) && !trimRead(kit, p + 4)) {
			char* end = nullptr;
			long i = std::strtol(p + 4, &end, 10);
			if (end != p + 4 && i >= 0 && i < kPads)
				p = soundRead(kit.pad[i], end);
		}
		while (*p && *p != '\n')
			p++;
		if (*p == '\n')
			p++;
	}
}

// Epine::userDecode calls kitLoad on the UI thread, before userApply
// hands the kit to audio. Keep that handoff out of the stored Kit.
struct IncomingKit : Kit {
	PadRack* rack = nullptr;
	std::atomic<float>* rate = nullptr;
};
inline void kitLoad(IncomingKit& k, const char* text) {
	kitLoad(static_cast<Kit&>(k), text);
	if (k.rack && k.rate)
		k.rack->prepareUi(k.inserts, k.rate->load(), true);
}

struct Surface {
	// (lot 0812, A1) Record belongs to ÉPINE (a pad held + Record = SAMPLE, alone
	// = REC): Epine.cpp returns this as its recordMode(), so PlayWrite hands the
	// button on instead of saying "nothing to record here".
	static constexpr core::RecordMode kRecordMode = core::RecordMode::Own;
	Settings set;          // the controls (the module's params)
	Settings played;       // as they play (MOD over them)
	Kit kit;               // the 64 sounds
	Seq seq;               // the sequence
	epine::Scene scene[kScenes];
	int sceneNow = -1, queued = -1;
	int sel = 0;           // the pad chosen (the encoders edit it)
	bool shift = false, deleteHeld = false, duplicateHeld = false;
	// (lot 0812F, glisse) Fixed Length held (+ New = FREEZE); FILL: Shift +
	// Accent held, or the rack's (Session, Accent held: onRackFill).
	bool fixedHeld = false, accentHeld = false, rackFill = false;
	// (lot 0812F, glisse, G3 / G7) The conditions: PRE (the last result of a
	// conditional step of each row), what the dice decided on the passes (FREEZE).
	bool condPre[kRows] = {true, true, true, true, true, true, true, true};
	core::DiceMemo diceMemo[kRows];
	bool fillNow() const { return rackFill || (accentHeld && shift); }
	bool running = false;
	bool dirty = false;    // the controls moved here: the module writes its params
	bool stripTouched = false;
	bool autoStore = true;
	bool rec = false;      // REC: the taps written into the sequence while Core runs
	// (lot 0412) the takes: where from (0 = AUTO, else 1 + a cell of the voice
	// bus), how long; the machine AUTO means (the module: the last one played on
	// the Push, -1 = none yet); the source's sample (the module hands it)
	int smpSource = 0;
	float smpLen = 2.f;
	int smpAuto = -1;
	float smpInL = 0.f, smpInR = 0.f;
	bool seqView = false;  // Clip: the pads show the sequence
	int seqPage = 0;       // its steps 1-8 or 9-16 ((lot2012 mesure2) 17-24 in 12/8)
	// (lot2012 epine64) eight steps a page, as many pages as the sequence needs (two at
	// least: 16 steps or fewer show 1-8 and 9-16 as before; 64 steps: eight pages)
	int seqPages() const { return seqCols(seq) / kCols + (seqCols(seq) % kCols ? 1 : 0); }
	int viewPage() const { return clampi(seqPage, 0, seqPages() - 1); }
	// (lot2012 epine64) Shift + arrow: the page follows the step that plays (FORET's gesture);
	// an arrow alone holds the page again. Off at first (GRAINE's and ÉPINE's pages stay put:
	// a page of eight steps turns every two beats). Not saved.
	bool pageFollow = false;
	bool engineFrozen = false;
	float rackOffset = 0.f;
	int touched = -1;
	float sceneHeld[kScenes] = {};
	bool sceneFull[kScenes] = {};
	bool sceneDown[kScenes] = {}, sceneStored[kScenes] = {}, sceneTaken[kScenes] = {}, sceneTurned[kScenes] = {};
	core::SceneChain<kScenes> sceneChain;
	int64_t chainOrigin = -1;
	epine::Scene sceneBefore[kScenes];
	int nowBefore[kScenes] = {};
	int64_t tickNow = 0;
	int devPage = 0;
	core::TabNav nav;
	core::Guide guide;
	core::Live liveSet;
	core::EditorLink editor;
	bool userSaveAsked = false;
	core::ModIn mod;
	core::ModLfo routeLfo;
	// The engine.
	epine::Engine engine;
	// (lot 0812I, niveaux, a_son 3.1) The GEN matched in level as it plays
	// (as RACINE, ROSEE, CANOPEE): ÉPINE's draws came out from -21 to -6 LUFS
	// in one style. After a GEN the output is measured (K weighting, 400 ms
	// blocks, 4 s of sound), the kit's trim (Kit::trim, after the Master)
	// glides to kGenLufs, its crests held under kGenCeiling. The Master turned
	// by the hand, a pattern, an Undo, a kit loaded: it stops. Not saved (the
	// trim is, with the kit).
	static constexpr float kGenLufs = -18.f;     // new matches at Master 0.7; saved trims stay put
	static constexpr float kGenCeiling = 8.f;    // volts: the inserts' guard (fbguard::softCeiling)
	levelmatch::Matcher genMatch;
	float genMatchMaster = 0.7f;  // the Master when it started (the hand moves it: it stops)
	float trimHeard = 1.f;        // the trim heard, gliding to kit.trim
	bool genMatchAnchor = false;  // the GEN that started it set the anchor: the trim found goes there too
	bool mutMatchFast = false;  // (corr rythme, C7) the match a MUTATE started: quicker (genMatchStart clears it)
	float mutGlideA = 0.f;
	// (corr rythme, C7) Where the last GEN's match landed (LUFS at Master 0.7, NaN: none yet):
	// a MUTATE is matched to it, not to kGenLufs (a GEN held off -18 by its crests, INDUS
	// -17: the MUTATE after it went to -15, 1.8 LU from the GEN). Not saved.
	float genLanded = __builtin_nanf("");
	float sampleRate = 48000.f;
	float bpm = 120.f;
	float swing = 0.f;
	float pending[kPads] = {};  // QUANT: the taps waiting for their grid (their velocity, 0 = none)
	int seqStep = -1;           // the step that plays
	int trigLeft = 0;           // TRIG out: samples left of its gate
	uint32_t hits = 0;          // every strike (the panel's flashes, the tests)
	float lastVel = 0.f;        // (corr flux F10) the velocity of the last strike: VEL of the routes
	float lastSemis = 0.f;      // (corr2 flux F2) its pitch (semitones: the pad's + every pad's): NOTE of the routes
	// The pads.
	bool padDownNow[kPads] = {};
	int dupStep = -1, dupStepRow = -1;  // (uifin) SEQUENCE: the step Duplicate copies
	/// (uifin) The pads show something else: the pads and the step held are let go (a pad
	/// thought held made New and Record its own).
	void seqViewTo(bool on) {
		if (on != seqView) {
			for (int p = 0; p < kPads; p++)
				if (padDownNow[p]) {
					padDownNow[p] = false;
					engine.pressure(p, 0.f);
				}
			stepHeldRow = stepHeldStep = dupStep = -1;
		}
		seqView = on;
	}
	int dupFrom = -1;           // Duplicate held: the first pad tapped
	int penCol[kRows] = {};     // the sequence: the pad of each row a tap writes
	int stepHeldRow = -1, stepHeldStep = -1;
	bool stepTurned = false, stepWasFull = false;
	// CV OUT.
	float cvOut[core::kCvOuts] = {};
	core::CvFrame cvFrame;
	// GEN.
	bool newHeld = false, newUsed = false;
	bool muteHeld = false;      // (corr3) Mute held: a pad cuts its row
	epine::GenKey coreKey;      // (corr3) Core's key, for the melodic families (the module writes it)
	int genStyle = GS_PSY;
	core::StylePager genPager;
	uint32_t genSeed = 0x6E1A7F35u;
	Kit anchor;                 // what the last GEN made (the rack's ANCHOR comes back to it)
	bool anchorSet = false;
	// The bank (User): the controls and the kit.
	struct UserSnap {
		Settings set;
		Kit kit;
		core::InsertState ins;  // (29/12)
	};
	UserSnap userSnap;
	struct Incoming {
		Settings set;
		IncomingKit kit;
		core::InsertState ins;
	} userIn;
	char userName[9] = {};

	// UndoStack swaps bytes and also saves aside/spare with memcpy. Keep
	// the sparse pools outside those bytes. A snapshot owns one number.
	struct Pools {
		PadPool live, stored[kScenes];
		bool same(const Surface& x) const {
			if (!live.same(x.kit.inserts))
				return false;
			for (int i = 0; i < kScenes; ++i)
				if (!stored[i].same(x.scene[i].kit.inserts))
					return false;
			return true;
		}
	};
	struct State {
		bool energy;  // (jeu, 25/12) kept by a turn of Energy: its Undo gives Energy back (elsewhere it stays the hand's)
		Settings set;
		KitData kit;
		Seq seq;
		epine::SceneData<KitData> scene[kScenes];
		uint8_t pools = 0;
		int sceneNow;
		bool autoStore;
		core::SceneChain<kScenes> chain;
		core::LiveAssign live;
		core::ModAssign mod;
		int smpSource;  // (jeu, 25/12) MACHINE: an Undo there took the gesture before
		float smpLen;
		bool xfKept;
		Places files;  // (lot 16) the files its pads play: their places wait for it
		core::InsertState ins;  // (29/12)
	};
	core::UndoStack<State> undo;
	State scratch;
	// Ring + scratch + Redo aside + spare. Index zero is always empty.
	static constexpr int kPoolBanks = core::UndoStack<State>::kLevels + 4;
	mutable Pools banks[kPoolBanks];
	uint8_t savePools(const State& dst) const {
		if (banks[dst.pools].same(*this))
			return dst.pools;  // dropIdle compares the bytes, including this index
		bool taken[kPoolBanks] = {true};
		for (const auto& e : undo.entry)
			taken[e.state.pools] = true;
		taken[undo.aside.state.pools] = true;
		taken[scratch.pools] = true;
		// spare is only used for comparison, never restored. At least one free.
		uint8_t i = 1;
		while (taken[i])
			++i;
		banks[i].live = kit.inserts;
		for (int j = 0; j < kScenes; ++j)
			banks[i].stored[j] = scene[j].kit.inserts;
		return i;
	}
	template <class D, class S>
	static void copySceneData(D& dst, const S& src) {
		dst.used = src.used;
		std::memcpy(dst.name, src.name, sizeof(dst.name));
		std::memcpy(dst.v, src.v, sizeof(dst.v));
		static_cast<KitData&>(dst.kit) = src.kit;
		dst.seq = src.seq;
		dst.ins = src.ins;
	}

#ifdef PUSHRACK_APP
	/// (app) What each of the 64 pads last sounded like, sixteen columns, 0..56 (all 0: not heard yet): a row of pads each
	/// time the surface is published.
	static constexpr int kSmallCols = 16;
	uint8_t appSmall[kPads][kSmallCols] = {};
	int appSmallRow = 0;
	void appSmallNext() {
		appSmallRow = (appSmallRow + 1) % kRows;
		for (int p = appSmallRow * kCols; p < (appSmallRow + 1) * kCols; p++) {
			const Trace& t = engine.trace[p];
			const int n = kit.pad[p].on ? std::min<int>(t.n, kTraceCols) : 0;
			int peak[kSmallCols] = {}, top = 8;
			for (int i = 0; i < n; i++) {
				int& q = peak[i * kSmallCols / n];
				q = std::max(q, std::max<int>(t.hi[i], -t.lo[i]));
				top = std::max(top, q);
			}
			for (int i = 0; i < kSmallCols; i++)
				appSmall[p][i] = static_cast<uint8_t>(56 * peak[i] / top);
		}
	}
#endif
	// What the panel draws (UI thread): published at each redraw.
	struct Shown {
		PadInsert padInsert, copiedInsert;
		PadPool upcoming, choices;
		int insertCount = 0;
		bool insertFull = false;
		int sceneNow = -1, queued = -1, sel = 0;
		int8_t chainNext[kScenes] = {};
		uint32_t used = 0;
		char name[kScenes][9] = {};
		int8_t fam[kPads] = {};       // -1 = empty
		bool lock[kPads] = {};
		uint8_t lit[kPads] = {};      // 0 silent, 1 rings, 2 just struck
		float k[K_COUNT] = {};        // the pad chosen
		Drawn draw[DR_COUNT];         // (lot 16) its lines, its movers, its effect, where the hand is
		Mover move[kMovers];
		uint8_t fx = 0;
		LifeCursor life;
		Trace trace;                  // what it last sounded like (its own widget paints it: not in paintSig)
		int8_t cell[kRows][kStepsMax] = {};
		int seqStep = -1;
		int seqLen = 16, seqWin = 0;  // (lot2012 epine64) the length; the first of the 16 steps the lane shows
		uint8_t laneVel[kSteps] = {}, laneProb[kSteps] = {};  // (souris) of those 16 steps, on the row of the pad chosen
		float energy = 0.5f;
		bool running = false, autoStore = true, mod = false, rec = false, seqView = false;
		int genStyle = -1;
#ifdef PUSHRACK_APP
		uint8_t mini[kPads][kSmallCols] = {};  // (app) for its page: appSmall
		int8_t pen[kRows] = {};                 // the pad of each row a click writes
#endif
		uint32_t paintSig() const {
			uint32_t h = 2166136261u;
			auto bytes = [&h](const void* p, size_t n) {
				const unsigned char* b = static_cast<const unsigned char*>(p);
				for (size_t i = 0; i < n; i++)
					h = (h ^ b[i]) * 16777619u;
			};
			bytes(&sceneNow, sizeof(sceneNow));
			bytes(&queued, sizeof(queued));
			bytes(&sel, sizeof(sel));
			bytes(chainNext, sizeof(chainNext));
			bytes(&used, sizeof(used));
			bytes(name, sizeof(name));
			bytes(fam, sizeof(fam));
			bytes(lock, sizeof(lock));
			bytes(lit, sizeof(lit));
			for (int i = 0; i < K_COUNT; i++) {
				int q = static_cast<int>(std::lround(k[i] * 100.f));
				bytes(&q, sizeof(q));
			}
			bytes(draw, sizeof(draw));
			bytes(move, sizeof(move));
			bytes(&fx, sizeof(fx));
			bytes(&life, sizeof(life));
			bytes(cell, sizeof(cell));
			bytes(&seqStep, sizeof(seqStep));
			bytes(&seqLen, sizeof(seqLen));
			bytes(&seqWin, sizeof(seqWin));
			bytes(laneVel, sizeof(laneVel));
			bytes(laneProb, sizeof(laneProb));
			int e = static_cast<int>(std::lround(energy * 100.f));
			bytes(&e, sizeof(e));
			bool flags[5] = {running, autoStore, mod, rec, seqView};
			bytes(flags, sizeof(flags));
			bytes(&genStyle, sizeof(genStyle));
			return h;
		}
	};
	Shown shown[2];
	std::atomic<int> shownFront{0};

	// --- (29/12) the insert of the whole machine (core/Insert.hpp): two effects of the house one after the other, their eight
	// settings, MIX, PRE (the pads, before the room and the echo) or POST (all of it). Not one a pad: an effect of the house
	// sounds on after its hit and starts cold, 64 of them would be 16 MB and their tails; a pad keeps its own (PadFx.hpp).
	core::Insert ins;
	/// Another insert (a pattern, Undo, the bank): the slot shown stays, a change of effect fades (core::Insert).
	void insPut(const core::InsertState& s) {
		const uint8_t shown = ins.s.edit;
		ins.s = s;
		ins.s.edit = shown;
		insLockMask = 0;
	}

	Surface() {
		std::memset(struckRow, -1, sizeof(struckRow));
		std::memset(struckStep, -1, sizeof(struckStep));
		engine.sampler.files = &files;  // (lot 16)
		userIn.kit.rack = &engine.padRack;
		userIn.kit.rate = &ins.srShared;
		engine.ins = &ins;  // (29/12)
		param(0);  // the tables, built here (not on the audio thread)
		modTable();
		recipe(0);
		style(0);
		editor.showChains(true);
#ifdef PUSHRACK_APP
		startPads();
		editor.steps.open(kAppLines, kRows + 1, kAppWords, AW_COUNT, kAppHeads, 3);
		editor.steps.lockKey = [](int r, int i) { return kAppKey * (r + 1) + i; };
#endif
		setSampleRate(48000.f);
	}
	void setSampleRate(float sr) {
		sampleRate = sr > 1000.f ? sr : 48000.f;
		engine.setSampleRate(sampleRate);
		ins.setSampleRate(sampleRate);  // (29/12)
		files.rate.store(sampleRate);
		genMatch.setRate(sampleRate);  // (lot 0812I, niveaux)
	}

	// --- the controls -------------------------------------------------------------------
	float energy() const {
		float e = set.v[P_ENERGY] + rackOffset;
		return e < 0.f ? 0.f : (e > 1.f ? 1.f : e);
	}
	const float* now() const { return mod.any() ? played.v : set.v; }
	void turn(int id, int delta, bool fine) {
		if (id < 0 || id >= P_COUNT || delta == 0)
			return;
		const ParamDef& d = param(id);
		float v = set.v[id];
		if (d.unit == U_BITS)
			v = static_cast<float>((static_cast<int>(std::lround(v)) + delta) & 0xFF);
		else if (stepped(id))
			v = std::round(v) + (delta > 0 ? 1.f : -1.f);
		else if (d.unit == U_ST)
			v += static_cast<float>(delta) * (fine ? 0.1f : 0.5f);
		else
			v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		set.v[id] = clampParam(id, v);
		dirty = true;
	}
	void setValue(int id, float v) {
		if (id < 0 || id >= P_COUNT)
			return;
		set.v[id] = clampParam(id, v);
		dirty = true;
	}
	/// The Undo's number of a knob's gesture ((lot 16) the new knobs apart: 16 a pad was the count).
	static int knobGesture(int pad, int k) { return k < K_BASE ? 2000 + 16 * pad + k : 5000 + K_NEW * pad + k; }
	/// A knob of the pad chosen turned.
	void turnKnob(int k, int delta, bool fine) {
		if (k < 0 || k >= K_COUNT || delta == 0)
			return;
		Sound& s = kit.pad[sel];
		const KnobDef& d = knob(k);
		float v = s.k[k];
		if (d.unit == U_ST)
			v += static_cast<float>(delta) * (fine ? 0.1f : 0.5f);
		else
			v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		s.k[k] = clampKnob(k, v);
		engine.retune(sel, s);
	}
	void setKnob(int k, float v) {
		if (k < 0 || k >= K_COUNT)
			return;
		kit.pad[sel].k[k] = clampKnob(k, v);
		engine.retune(sel, kit.pad[sel]);
	}
	void startPads() {
		const int was = sel;
		for (sel = 0; sel < kPads; sel++) {
			kit.inserts.clear(sel);
			kit.pad[sel] = Sound();
			setFamily(sel % 13);
			engine.retune(sel, kit.pad[sel]);
		}
		kit.trim = 1.f;
		sel = was;
	}
	void setFamily(int f) {
		Sound& s = kit.pad[sel];
		f = clampi(f, 0, F_COUNT - 1);
		if (!s.on) {  // an empty pad takes the middle of the family's recipe
			s = Sound();
			const Recipe& rc = recipe(f);
			for (int k = 0; k < K_BASE; k++)
				s.k[k] = clampKnob(k, 0.5f * (rc.lo[k] + rc.hi[k]));
			s.seed = hash32(static_cast<uint32_t>(sel * 977 + f + 1)) | 1u;
			s.on = true;
			s.clean = 1;
		}
		s.fam = static_cast<uint8_t>(f);
	}
	/// What encoder `enc` turns now as a Rack param (the automation reads it), -1 = none.
	int encoderParam(int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		if (devPage > 0) {
			int code = devPage < DP_COUNT ? kPageSlots[devPage][enc] : -1;
			return code >= 0 && code < P_COUNT ? code : -1;
		}
		return liveParam(enc);
	}
	/// The knob of the pad an encoder turns now (Note's own, SON), -1 = none.
	int encoderKnob(int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		if (devPage > 0) {
			int code = devPage < DP_COUNT ? kPageSlots[devPage][enc] : -1;
			if (code == X_DEPTH)  // (lot 16)
				return K_DPITCH + life.line;
			return code >= kPad && code < kPad + K_COUNT ? code - kPad : -1;
		}
		return liveSet.targetOf(modTable(), enc) ? -1 : enc;
	}

	/// (29/12) Which of the four of the insert an encoder turns now (FX 3/3, 5-8), -1 = none; the setting it is for MOD and LIVE
	/// (slot A alone, -1: the effect, its place).
	int encoderIns(int enc) const {
		const int j = devPage == DP_PADFX && enc >= 0 && enc < push::kEncoders ? kPageSlots[devPage][enc] - X_INS : -1;
		return j >= 0 && j < kPushIns ? j : -1;
	}
	int insRefAt(int j) const {
		if (ins.s.edit || ins.s.fx == core::IFX_NONE || (j != 1 && j < 3))
			return -1;
		const int n = ins.s.fx * core::kInsertMain + j - 3;
		int fx, k;
		return j == 1 ? kInsDose : core::insertModAt(n, fx, k) ? kInsRefBase + n : -1;
	}
	void sayInsert() {
		char msg[48];
		ins.sayText(msg, sizeof(msg));
		guide.say("%s", msg);
	}
	void insertTurn(int j, int delta) {
		const int ref = insRefAt(j);
		if (ref >= 0 && ((liveSet.learning >= 0 && liveLearn(ref)) || modLearn(ref)))
			return;
		if (!ins.turns(0, j))
			return;
		keepGesture(600 + j, ins.nameOf(0, j));
		const int was = ins.s.editFx();
		ins.turn(0, j, delta, shift);
		if (ins.s.editFx() != was)
			sayInsert();
	}
	/// Its setting `ref` turned from elsewhere than its page (LIVE).
	void insertRefTurn(int ref, int delta, bool fine) {
		int fx = ins.s.fx, k = -1;
		if (ref != kInsDose && !core::insertModAt(ref - kInsRefBase, fx, k))
			return;
		if (fx == core::IFX_NONE || fx != ins.s.fx) {
			guide.say("INSERT: %s is not the effect chosen", fx == core::IFX_NONE ? "none" : core::insertSpec(fx).name);
			return;
		}
		keepGesture(k < 0 ? 601 : 610 + k, k < 0 ? "MIX" : core::insertSpec(fx).p[k].name);
		const uint8_t shown = ins.s.edit;
		ins.s.edit = 0;
		core::insertTurn(ins.s, k < 0 ? 0 : 1, k < 0 ? 1 : k, delta, fine);
		ins.s.edit = shown;
	}
	/// The effect the menu of the panel asks, or a DICE (UI thread -> here), as every machine.
	void takeInsertAsk() {
		int f;
		if (!ins.takeAsk(f) || (f == ins.s.fx && !ins.diced()))
			return;
		keepText("insert");
		ins.s.spare[2] &= static_cast<uint8_t>(~5);  // the hand's: GEN leaves it
		const int old = ins.s.fx;
		ins.s.fx = static_cast<uint8_t>(f);
		ins.diceNow();
		if (old != ins.s.fx)
			clearAppInsert();
		sayInsert();
	}

	// --- Device ---------------------------------------------------------------------------
	void devicePage(int q) {
		liveDevice(q);
		if (q == 0xFF || q == 0xFE)
			q = nav.next(kTabs, q == 0xFE);
		else if (q == 0xFD)
			q = kTabs.page(core::TAB_FX, nav.sub[core::TAB_FX]);
		q = clampi(q, 0, kTabs.total());
		nav.show(kTabs, q);
		devPage = q;
	}
	bool tabPress(int tab) {
		if (!kTabs.active(tab))
			return false;
		if (devPage > 0 && kTabs.tabOf(devPage) == tab)
			devicePage(0xFF);
		else if (nav.press(kTabs, tab))
			devicePage(nav.shown);
		return true;
	}
	bool cvPage() const { return devPage == DP_CVIN || devPage == DP_CVOUT; }

#ifdef PUSHRACK_APP
	// --- ALL SCENES (core/AllScenes.hpp): the settings of a pattern (keepInto()) ----------------
	struct AllKept {
		float v[P_COUNT];
		Kit kit;
		core::InsertState ins;
	};
	struct AllView {
		float (&v)[P_COUNT];
		Kit& kit;
		core::InsertState& ins;
	};
	AllKept allKept;
	core::AllMark allMark;
	void allTake() {
		for (int i = 0; i < P_COUNT; i++)
			allKept.v[i] = set.v[i];
		allKept.kit = kit;
		allKept.ins = ins.s;
	}
	AllView allNow() { return {set.v, kit, ins.s}; }
	int allScene() const { return sceneNow; }
	void allCapture(State& s) const { capture(s); }
	float* allAt(int i) { return i >= 0 && i < P_COUNT ? &allKept.v[i] : nullptr; }
	template <class F>
	void allEach(F f) {
		for (int s = 0; s < kScenes; s++)
			if (scene[s].used) {
				AllView v{scene[s].v, scene[s].kit, scene[s].ins};
				f(v);
			}
	}
	/// Not the sequence (Seq, Mutes, Quant) nor ENERGY, MUTATE, GEN.
	template <class M>
	static void allVisit(M& m) {
		for (int i = 0; i < P_COUNT; i++) {
			if (i == P_QUANT || i == P_SEQ || i == P_MUTES || i == P_ENERGY || i == P_NRG_SEQ || i == P_NRG_SPACE || i == P_MUTAMT || i == P_GENTARGET || i == P_LIFE || i == P_SERIES)
				continue;
			const ParamDef& d = epine::param(i);
			m.set([i](auto& s) -> auto& { return s.v[i]; }, d.min, d.max, d.unit == U_SWITCH || d.unit == U_BITS);
		}
#define ALL_SET(field, ...) m.set([=](auto& s) -> auto& { return s.kit.pad[p].field; }, __VA_ARGS__)
		for (int p = 0; p < kPads; p++) {
			ALL_SET(fam, 0.f, 0.f, true);
			ALL_SET(on, 0.f, 0.f, true);
			ALL_SET(seed, 0.f, 0.f, true);
			ALL_SET(slot, 0.f, 0.f, true);
			ALL_SET(model, 0.f, 0.f, true);
			ALL_SET(fenv, -1.f, 1.f);
			for (int i : core::shape::kHitList)  // (29/12)
				ALL_SET(shape.v[i], core::shape::kDefs[i].min, core::shape::kDefs[i].max, core::shape::isSwitch(i));
			ALL_SET(layer.on, 0.f, 0.f, true);
			ALL_SET(layer.fam, 0.f, 0.f, true);
			ALL_SET(layer.seed, 0.f, 0.f, true);
			ALL_SET(layer.mix, 0.f, 1.f);
			ALL_SET(layer.delay, 0.f, kLayerDelayMax);
			ALL_SET(layer.trans, -24.f, 24.f);
			ALL_SET(burst.n, 0.f, 0.f, true);
			ALL_SET(burst.gap, 0.f, 0.f, true);
			ALL_SET(burst.climb, -12.f, 12.f);
			ALL_SET(burst.accel, -50.f, 50.f);
			for (int k = 0; k < K_COUNT; k++) {
				const KnobDef& d = epine::knob(k);
				m.set([p, k](auto& s) -> auto& { return s.kit.pad[p].k[k]; }, d.min, d.max, d.unit == U_SWITCH);
				if (k < K_BASE)
					m.set([p, k](auto& s) -> auto& { return s.kit.pad[p].layer.k[k]; }, d.min, d.max, d.unit == U_SWITCH);
			}
			for (int i = 0; i < DR_COUNT; i++) {  // (lot 16)
				ALL_SET(draw[i].n, 0.f, 0.f, true);
				ALL_SET(draw[i].cycle, 0.f, 0.f, true);
				for (int q = 0; q < kDrawPts; q++) {
					ALL_SET(draw[i].x[q], 0.f, 0.f, true);
					ALL_SET(draw[i].y[q], 0.f, 0.f, true);
					ALL_SET(draw[i].bend[q], 0.f, 0.f, true);
				}
			}
			for (int i = 0; i < kMovers; i++) {
				ALL_SET(move[i].wave, 0.f, 0.f, true);
				ALL_SET(move[i].to, 0.f, 0.f, true);
				ALL_SET(move[i].rate, 0.f, 0.f, true);
				ALL_SET(move[i].climb, 0.f, 0.f, true);
				ALL_SET(move[i].start, 0.f, 0.f, true);
				for (int q = 0; q < kMoveSteps; q++)
					ALL_SET(move[i].step[q], 0.f, 0.f, true);
			}
			ALL_SET(fx, 0.f, 0.f, true);
			ALL_SET(clean, 0.f, 0.f, true);
		}
#undef ALL_SET
		core::allInsert(m, [](auto& s) -> auto& { return s.ins; });  // (29/12)
	}
#endif
	// --- undo -----------------------------------------------------------------------------
	void capture(State& s) const {
		s.set = set;
		s.kit = kit;
		s.pools = savePools(s);
		s.seq = seq;
		for (int i = 0; i < kScenes; i++)
			copySceneData(s.scene[i], scene[i]);
		s.sceneNow = sceneNow;
		s.autoStore = autoStore;
		s.chain.copyFrom(sceneChain);
		s.live = liveSet.a;
		s.mod = mod.a;
		s.smpSource = smpSource;
		s.smpLen = smpLen;
		s.xfKept = xfKept;
		s.ins = ins.s;  // (29/12)
		s.files = filesOf(kit);
		for (const epine::Scene& sc : scene)
			if (sc.used)
				s.files.add(filesOf(sc.kit));
	}
	void apply(const State& s) {
		float e = set.v[P_ENERGY];
		set = s.set;
		if (!s.energy)
			set.v[P_ENERGY] = e;  // the strip stays the hand's
		static_cast<KitData&>(kit) = s.kit;
		kit.inserts = banks[s.pools].live;
		genMatch.stop();  // (lot 0812I, niveaux) the kit is another
		seq = s.seq;
		for (int i = 0; i < kScenes; i++) {
			copySceneData(scene[i], s.scene[i]);
			scene[i].kit.inserts = banks[s.pools].stored[i];
		}
		sceneNow = s.sceneNow;
		autoStore = s.autoStore;
		sceneChain.copyFrom(s.chain);
		liveSet.a = s.live;
		mod.a = s.mod;
		smpSource = s.smpSource;
		smpLen = s.smpLen;
		xfKept = s.xfKept;
		xfDropAt = static_cast<int64_t>(undo.serial);
		queued = -1;
		insPut(s.ins);  // (29/12)
		dirty = true;
	}
	void keep(const char* fmt, int n = 0) {
		if (State* s = undo.keep(fmt, n))
			s->energy = false, capture(*s);
	}
	void keep(const char* fmt, const char* tag) {
		if (State* s = undo.keep(fmt, tag))
			s->energy = false, capture(*s);
	}
	void keepText(const char* what) {
		if (State* s = undo.keep("%s", what))
			s->energy = false, capture(*s);
	}
	void keepGesture(int id, const char* what) {
		if (State* s = undo.keepGesture(id, "%s", what)) {
			s->energy = id == 1000 + P_ENERGY;
			capture(*s);
		}
	}
	void undoPress(bool redo) {
		if (!redo && genBar.cancel()) {  // (lot 0812C, gestes, E4) a GEN / MUTATE waiting: that one goes, nothing else
			guide.say("GEN / MUTATE cancelled");
			return;
		}
		char msg[64];
		capture(scratch);
		scratch.energy = undo.entry[(undo.first + undo.count + (redo ? 0 : undo.kLevels - 1)) % undo.kLevels].state.energy;  // the entry about to be swapped: REDO gives Energy too
		if (redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg)))
			apply(scratch);
		guide.say("%s", msg);
	}

	// --- the patterns (scene buttons) --------------------------------------------------------
	void recall(int s) {
		float e = set.v[P_ENERGY];
		for (int k = 0; k < P_COUNT; k++)
			set.v[k] = clampParam(k, scene[s].v[k]);
		set.v[P_ENERGY] = e;
		kit = scene[s].kit;
		engine.padRack.take(kit.inserts, sampleRate, false);
		insPut(scene[s].ins);  // (29/12)
		genMatch.stop();  // (lot 0812I, niveaux)
		seq = scene[s].seq;
		for (int r = 0; r < kRows; r++) {  // (corr3) a step of the pattern left waiting for its MICRO
			if (microQ[r].st >= 0)
				microQ[r].st = -1, early[r] = -1;
			recSkip[r] = -1;
		}
		sceneNow = s;
		xfKept = false;
		dirty = true;
	}
	void keepInto(epine::Scene& sc) const {
		for (int k = 0; k < P_COUNT; k++)
			sc.v[k] = set.v[k];
		sc.kit = kit;
		sc.seq = seq;
		sc.ins = ins.s;  // (29/12)
	}
	void autoKeep() {
		core::tempLeave();  // (corrjeu) TEMP
		if (xfKept) {  // (lot1512 surface) the crossfader kept it already (what played before the slide)
			xfKept = false;
			return;
		}
		if (autoStore && sceneNow >= 0 && scene[sceneNow].used && edited())
			keepInto(scene[sceneNow]);
	}
	// --- (lot1512 surface) the rack crossfader (core/RackXfade.hpp, Session or the XL's
	// fader 8): the machine's controls slide from what played to those of pattern
	// B (the switches at half way), the 64 sounds change at half way; the steps
	// stay (B's come with the launch). ENERGY stays the hand's. TAKE: B's (Core
	// launches it on the bar; the pattern left keeps what played before the
	// slide), BACK: what played, DROP: what is there. Untouched: nothing runs.
	core::XfadeBlend<epine::P_COUNT> xf;
	epine::Kit xfKit;
	core::InsertState xfIns;  // (29/12) with the sounds, at half way
	bool xfKept = false;
	int64_t xfDropAt = -1;  // DROP: undo.serial then; -1 = TAKE (its launch comes)
	/// After a DROP, an edit of the hand makes what plays the pattern's own again.
	void xfSettle() {
		if (xfKept && xfDropAt >= 0 && xfDropAt != static_cast<int64_t>(undo.serial))
			xfKept = false;
	}
	void rackXfade(int p, float x) {
		if (!xf.active()) {
			xfSettle();
			xfHalf = false;
			xfKit = kit;
			xfIns = ins.s;
		}
		xf.begin(set.v, epine::P_COUNT, p < 0 ? kScenes : p);
		const bool valid = p >= 0 && p < kScenes && scene[p].used;
		const float* to = valid ? scene[p].v : xf.from;
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		for (int k = 0; k < epine::P_COUNT; k++)
			if (k != epine::P_ENERGY)
				set.v[k] = epine::clampParam(k, core::XfadeBlend<epine::P_COUNT>::mix(xf.from[k], to[k], x, epine::stepped(k)));
		const bool half = valid && x >= 0.5f;
		if (half != xfHalf) {
			kit = half ? scene[p].kit : xfKit;
			insPut(half ? scene[p].ins : xfIns);
			xfHalf = half;
		}
		dirty = true;
	}
	bool xfHalf = false;
	void rackXfadeEnd(int how) {
		if (!xf.active())
			return;
		const int p = xf.pattern;
		xf.end();
		if (how == core::XF_BACK || p >= kScenes || !scene[p].used) {
			const float e = set.v[epine::P_ENERGY];
			for (int k = 0; k < epine::P_COUNT; k++)
				set.v[k] = xf.from[k];
			set.v[epine::P_ENERGY] = e;
			if (xfHalf) {
				kit = xfKit;
				insPut(xfIns);
			}
		}
		else if (autoStore && sceneNow >= 0 && sceneNow != p && scene[sceneNow].used) {
			// TAKE, and DROP (what is heard stays): the pattern left keeps what played before the slide.
			if (!xfKept) {
				for (int k = 0; k < epine::P_COUNT; k++)
					if (k != epine::P_ENERGY)
						scene[sceneNow].v[k] = xf.from[k];
				scene[sceneNow].kit = xfKit;
				scene[sceneNow].ins = xfIns;
				scene[sceneNow].seq = seq;
			}
			xfKept = true;
			xfDropAt = how == core::XF_DROP ? static_cast<int64_t>(undo.serial) : -1;
		}
		xfHalf = false;
		dirty = true;
	}
	void blankScene(int s) {
		if (s < 0 || s >= kScenes || scene[s].used) return;
		keepText("New pattern");
		auto& sc = scene[s];
		keepInto(sc);
		sc.used = true;
		std::snprintf(sc.name, sizeof(sc.name), "%s", session::sceneTag(s));
		sc.seq.clear();
	}
	void askScene(int s, bool atOnce) {
		if (s < 0 || s >= kScenes)
			return;
		if (!scene[s].used) {
			guide.say(holdStores(s) ? "PATTERN %s empty: hold = store" : "PATTERN %s empty", session::sceneTag(s));
			return;
		}
		if (running && !atOnce) {
			queued = s;
			guide.say("PATTERN %s %s: next bar", session::sceneTag(s), scene[s].name);
			return;
		}
		launch(s);
	}
	void launch(int s, bool kept = true) {
		queued = -1;
		if (s < 0 || s >= kScenes || !scene[s].used)
			return;
		if (xf.active()) {  // launched with the crossfader between the two
			if (s != sceneNow)
				rackXfadeEnd(core::XF_DROP);
			xf.end();
		}
		xfSettle();
		if (kept)
			keep("pattern %s recalled", session::sceneTag(s));
		if (s != sceneNow)
			autoKeep();
		recall(s);
		chainStart();
		guide.say("PATTERN %s %s", session::sceneTag(s), scene[s].name);
	}
	void onTick(int64_t tick) {
		tickNow = tick;
		// (lot2012 recolte2) the samples of a tick, for RATCH and MICRO (24 ticks a beat)
		tickSamples = sampleRate * 60.f / ((bpm > 20.f ? bpm : 120.f) * 24.f);
		if (queued >= 0 && core::meter::isBarLine(tick))
			launch(queued);
		else if (core::meter::isBarLine(tick))
			chainBar(tick);
		{
			core::GenBar::Kind k;
			int a;
			if (genBar.land(tick, k, a))  // (lot 0812C, gestes, E4)
				genBarLand(k, a);
		}
		if (running)
			runTick(tick);
	}
	void setRunning(bool run) {
		if (run != running) {
			sceneChain.start(sceneNow);
			chainOrigin = -1;
			lastSix = -1;
			for (int r = 0; r < kRows; r++)
				recSkip[r] = early[r] = -1;
			if (!run) {
				seqStep = -1;
				hitsDrop();     // (corr3) the hits of the sequence left to come
				insLockMask = 0;
				ins.flush(true);  // (29/12) Stop: the insert's tail goes, as on every machine
				firePending();  // stopped: what waited plays now
			}
		}
		running = run;
		if (!run && queued >= 0)
			launch(queued);
		core::GenBar::Kind k;
		int a;
		if (!run && genBar.take(k, a))  // (lot 0812C) stopped: what waited, now
			genBarLand(k, a);
	}
	bool sceneFilled(int s) const { return scene[s].used || sceneChain.chained(s); }
	bool holdStores(int s) const { return core::sceneHoldStores(s == sceneNow, sceneFilled(s)); }
	void holdScene(int s) {
		if (holdStores(s))
			storeScene(s);
		else
			guide.say("%s", core::SceneFullText(s).text);
	}
	void storeScene(int s) {
		keep("pattern %s stored", session::sceneTag(s));
#ifdef PUSHRACK_APP
		firstLive = false;
#endif
		epine::Scene& sc = scene[s];
		char name[9];
		if (sc.used && sc.name[0])
			std::snprintf(name, sizeof(name), "%s", sc.name);
		else if (sceneNow >= 0 && scene[sceneNow].used)
			std::snprintf(name, sizeof(name), "%s", scene[sceneNow].name);
		else
			std::snprintf(name, sizeof(name), "%.5s%s", kGenNames[clampi(genStyle, 0, GS_COUNT - 1)], session::sceneTag(s));
		sc.used = true;
		std::snprintf(sc.name, sizeof(sc.name), "%s", name);
		keepInto(sc);
		sceneNow = s;
		guide.say("PATTERN %s stored (%s)", session::sceneTag(s), sc.name);
	}
	void chainStart() {
		sceneChain.start(sceneNow);
		chainOrigin = running && core::meter::isBarLine(tickNow) ? tickNow : -1;
	}
	/// (corrjeu) LAST: the bars left before the chain brings another scene, 0 = none.
	int chainBarsLeft() const {
		const int left = sceneChain.playing == sceneNow ? sceneChain.passesLeft() : 0;
		return left > 0 && scene[sceneChain.goesTo()].used ? left + (chainOrigin < 0 ? 1 : 0) : 0;
	}
	void chainBar(int64_t tick) {
		if (sceneChain.playing != sceneNow) {
			sceneChain.start(sceneNow);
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
			guide.say("CHAIN: PATTERN %s empty, goes on", session::sceneTag(n));
			return;
		}
		launch(n, false);
		guide.say("CHAIN > PATTERN %s %s", session::sceneTag(n), scene[n].name);
	}
	int chainEdited() const { return sceneNow >= 0 ? sceneNow : 0; }
	void chainSay(int s) {
		char t[40];
		sceneChain.text(s, true, t, sizeof(t), 'P');
		guide.say("CHAIN %s", t);
	}
	void chainScenes(int from, int to) {
		if (from < 0 || from >= kScenes || to >= kScenes)
			return;
		keep("chain of pattern %s", session::sceneTag(from));
		if (to < 0)
			sceneChain.unlink(from);
		else
			sceneChain.toggle(from, to);
		chainSay(from);
	}
	void chainTurn(int enc, int delta, int held = -1) {
		if (enc < 0 || enc >= CH_COUNT || delta == 0)
			return;
		int s = held >= 0 ? held : chainEdited();
		keepGesture(3000 + enc, "chain");
		int next = sceneChain.next(s), times = sceneChain.times(s);
		if (enc == CH_NEXT)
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
	void chainSave(char* out, size_t size) const { sceneChain.toText(out, size); }
	void chainLoad(const char* text) { sceneChain.fromText(text, core::kChainBarsMax); }
	int heldScene() const {
		for (int j = 0; j < kScenes; j++)
			if (sceneDown[j] && (!sceneTaken[j] || sceneTurned[j]))
				return j;
		return -1;
	}
	void heldSceneTurn(int s, int enc, int delta) {
		if (enc >= CH_COUNT)
			return;
		if (!sceneTurned[s]) {
			if (sceneStored[s]) {
				scene[s] = sceneBefore[s];
				sceneNow = nowBefore[s];
			}
			sceneTurned[s] = sceneTaken[s] = true;
		}
		chainTurn(enc, delta, s);
	}
	bool reloadScene(int s) {
		if (s < 0 || s >= kScenes || !scene[s].used) {
			if (s >= 0 && s < kScenes)
				guide.say("PATTERN %s is empty", session::sceneTag(s));
			return false;
		}
		keep("pattern %s reloaded", session::sceneTag(s));
		recall(s);
		chainStart();
		guide.say("%s %s RELOADED", session::sceneTag(s), scene[s].name);
		return true;
	}
	void clearScene(int s) {
		if (s < 0 || s >= kScenes || !(scene[s].used || sceneChain.chained(s)))
			return;
		keep("pattern %s cleared", session::sceneTag(s));
		scene[s].used = false;
		sceneChain.unlink(s);
		if (sceneNow == s)
			sceneNow = -1;
		if (queued == s)
			queued = -1;
		guide.say("PATTERN %s cleared", session::sceneTag(s));
	}
	/// (lot 0812F finitions) Duplicate + scene + another scene on Session: scene
	/// `from` copied into `to` as it is stored, one entry of Undo.
	void copySceneFrom(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes || from == to)
			return;
		keep("pattern copied to %s", session::sceneTag(to));
		scene[to] = scene[from];
		sceneChain.link[to] = sceneChain.link[from];
		guide.say("SCENE %s copied to %s", session::sceneTag(from), session::sceneTag(to));
	}
	void copyScene(int s) {
		if (s < 0 || s >= kScenes)
			return;
		keep("pattern copied to %s", session::sceneTag(s));
		if (sceneNow >= 0 && sceneNow != s && scene[sceneNow].used) {
			scene[s] = scene[sceneNow];
			keepInto(scene[s]);
			sceneChain.link[s] = sceneChain.link[sceneNow];
		}
		else {
			scene[s].used = true;
			keepInto(scene[s]);
			if (!scene[s].name[0])
				std::snprintf(scene[s].name, sizeof(scene[s].name), "EPINE%s", session::sceneTag(s));
		}
		guide.say("PATTERN %s: a copy", session::sceneTag(s));
	}
	uint32_t usedScenes() const {
		uint32_t m = 0;
		for (int i = 0; i < kScenes; i++)
			if (scene[i].used)
				m |= 1u << i;
		return m;
	}
	/// `withTrim` false: what the hand edited (the star).
	bool edited(bool withTrim = true) const {
		if (sceneNow < 0 || !scene[sceneNow].used)
			return false;
		for (int k = 0; k < P_COUNT; k++)
			if (k != P_ENERGY && std::fabs(scene[sceneNow].v[k] - set.v[k]) > 1e-5f)
				return true;
		// (corrjeu) the trim: the machine measures it by itself after a GEN; AUTO STORE keeps it, the star ignores it
		return !scene[sceneNow].kit.same(kit, withTrim) || !scene[sceneNow].seq.same(seq) || scene[sceneNow].ins != ins.s;
	}
	void sceneButton(int s, bool down) {
		if (down) {
			sceneDown[s] = true;
			sceneHeld[s] = 0.f;
			sceneFull[s] = false;
			sceneStored[s] = sceneTaken[s] = sceneTurned[s] = false;
			if (guide.select && !deleteHeld && !duplicateHeld) {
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
			else {
				for (int j = 0; j < kScenes; j++)
					if (j != s && sceneDown[j] && (!sceneTaken[j] || sceneTurned[j])) {  // (corrjeu) its Bars turned first: chained all the same
						if (sceneStored[j]) {
							scene[j] = sceneBefore[j];
							sceneNow = nowBefore[j];
						}
						sceneTaken[j] = sceneTaken[s] = true;
						chainScenes(j, s);
						break;
					}
			}
			return;
		}
		bool was = sceneDown[s];
		sceneDown[s] = false;
		if (!was || sceneStored[s] || sceneTaken[s] || sceneFull[s])
			return;
		if (s == sceneNow && scene[s].used && queued != s) {
			if (shift) {
				launch(s);
				guide.say("%s %s again, now", session::sceneTag(s), scene[s].name);
			}
			else
				guide.say("%s %s PLAYING Shift=again", session::sceneTag(s), scene[s].name);
			return;
		}
		askScene(s, shift);
	}

	// --- playing ---------------------------------------------------------------------------------
	/// (corr2 rythme, R1) Core's musical mute (Instrument::notesOff, set by the
	/// module): the sequencer, LIANE and TRIG IN strike nothing meanwhile.
	// (corrmod) The knobs of the pads that MOD moves now: what it adds to each.
	struct KnobMod { int16_t pad = -1, k = 0; float add = 0.f; };
	static constexpr int kKnobMods = core::kModIns + core::kModRoutes;
	KnobMod knobMod[kKnobMods];
	int knobMods = 0;
	int knobModLeft = 0;
	uint64_t padsMoved = 0, padsWere = 0;
	bool padMoved(int pad) const { return (padsMoved >> pad) & 1u; }
	void padMove(int pad, Sound& s) const {
		for (int i = 0; i < knobMods; i++)
			if (knobMod[i].pad == pad)
				s.k[knobMod[i].k] = clampKnob(knobMod[i].k, s.k[knobMod[i].k] + knobMod[i].add);
	}
	/// The place in the values of apply() of a setting: a param its id, a pad's knob after them.
	int knobPlace(int ref) const {
		if (ref < P_COUNT)
			return ref;
		if (insRef(ref))
			return insPlace(ref);
		int pad, k;
		if (knobModOf(ref, pad, k))
			for (int i = 0; i < knobMods; i++)
				if (knobMod[i].pad == pad && knobMod[i].k == k)
					return P_COUNT + i;
		return -1;
	}
	float modVals[P_COUNT + kKnobMods + 1 + core::kInsertMain] = {};
	// (29/12) The insert as a sample plays it: the hand's MIX and main settings (slot A), the locks of the step that struck last
	// over them, MOD over both. At kInsAt of the values: MIX, then the five settings. Nothing routed, nothing locked: untouched.
	static constexpr int kInsAt = P_COUNT + kKnobMods;
	uint8_t insLockMask = 0;       // what that step locks (InsLock), until the next step struck, whatever its row
	float insLockVal[IL_COUNT] = {};
	int64_t insLockSix = -1;
	bool insMoved = false, insMods = false;
	float insDoseSet = 1.f;        // the hand's MIX while a sample plays another
	/// The place of a setting of the insert in the values, -1: its effect is not the one chosen.
	int insPlace(int ref) const {
		const int fx = ins.s.fx, n = ref - kInsRefBase;
		if (fx == core::IFX_NONE)
			return -1;
		if (ref == kInsDose)
			return kInsAt;
		int f, k;
		return core::insertModAt(n, f, k) && f == fx ? kInsAt + 1 + n % core::kInsertMain : -1;
	}
	/// Main setting `m` of the effect chosen at `u` (0..1 of its range).
	float insLockAt(int m, float u) const {
		u = core::insertStep(ins.s, m, u);
		float lo, hi;
		bool st;
		core::insertModRange(ins.s, ins.s.fx, core::insertSpec(ins.s.fx).main[m], lo, hi, st);
		const float v = lo + (hi - lo) * u;
		return st ? std::round(v) : v;
	}
	void insertValues() {
		insMoved = ins.s.fx != core::IFX_NONE && (insLockMask || mod.any());
		if (!insMoved)
			return;
		modVals[kInsAt] = insLockMask & (1u << IL_MIX) ? core::insertStep(ins.s, -1, insLockVal[IL_MIX]) : ins.s.mix;
		for (int m = 0; m < core::kInsertMain; m++) {
			const int k = core::insertSpec(ins.s.fx).main[m];
			modVals[kInsAt + 1 + m] = k < 0 ? 0.f : insLockMask & (1u << (IL_MAIN + m)) ? insLockAt(m, insLockVal[IL_MAIN + m]) : ins.s.p[ins.s.fx][k];
		}
	}
	/// Around the sound of one sample: they play, then the hand's MIX is back.
	void insertLend() {
		if (!insMoved)
			return;
		insDoseSet = ins.s.mix;
		const float d = modVals[kInsAt];
		ins.s.mix = !(d > 0.f) ? 0.f : (d > 1.f ? 1.f : d);
		for (int m = 0; m < core::kInsertMain; m++) {
			const int k = core::insertSpec(ins.s.fx).main[m];
			if (k >= 0 && modVals[kInsAt + 1 + m] != ins.s.p[ins.s.fx][k])
				ins.play(ins.s.fx, k, modVals[kInsAt + 1 + m]);
		}
	}
	void insertBack() {
		if (insMoved)
			ins.s.mix = insDoseSet;
	}
	/// Step `st` of row `r` (sixteenth `six`) strikes: what it locks of the insert, with the other rows of that sixteenth.
	void insertStep(int r, int st, int64_t six) {
		if (six != insLockSix)
			insLockSix = six, insLockMask = 0;
		const uint8_t* K = seq.lockK(r, st);
		for (int i = 0; i < kStepLocks && K[i]; i++)
			if (const int k = K[i] - 1 - K_COUNT; k >= 0 && k < IL_COUNT) {
				insLockMask = static_cast<uint8_t>(insLockMask | (1u << k));
				insLockVal[k] = seq.lockV(r, st, i);
			}
	}
	void modApply() {
		const core::ModTable& t = modTable();
		knobMods = 0;
		insMods = false;
		auto want = [&](int target) {
			int pad, k;
			insMods = insMods || (t.valid(target) && insRef(t.t[target].ref));
			if (!t.valid(target) || !knobModOf(t.t[target].ref, pad, k) || knobPlace(t.t[target].ref) >= 0)
				return;
			knobMod[knobMods].pad = static_cast<int16_t>(pad);
			knobMod[knobMods].k = static_cast<int16_t>(k);
			modVals[P_COUNT + knobMods] = kit.pad[pad].k[k];
			knobMods++;
		};
		for (int s = 0; s < core::kModIns; s++)
			want(mod.a.target[s]);
		for (int r = 0; r < core::kModRoutes; r++)
			if (mod.routeActive(r))
				want(mod.a.route[r].target);
		if (!knobMods && !insMods) {  // no pad's knob: the controls where they are
			mod.apply(t, played.v);
			padsMoved = 0;
			return;
		}
		std::memcpy(modVals, played.v, sizeof(float) * P_COUNT);
		mod.apply(t, modVals, [this](int ref) { return knobPlace(ref); });
		std::memcpy(played.v, modVals, sizeof(float) * P_COUNT);
		padsMoved = 0;
		for (int i = 0; i < knobMods; i++) {
			knobMod[i].add = modVals[P_COUNT + i] - kit.pad[knobMod[i].pad].k[knobMod[i].k];
			if (knobMod[i].add != 0.f)
				padsMoved |= uint64_t(1) << knobMod[i].pad;
		}
	}
	/// Every 32 samples: the voices that ring take what MOD makes of their pad, or have it back.
	void modRetune() {
		if (!(padsMoved | padsWere) || --knobModLeft > 0)
			return;
		knobModLeft = 32;
		for (uint64_t all = padsMoved | padsWere; all; all &= all - 1) {  // these pads alone
			const int pad = __builtin_ctzll(all);
			Sound s = kit.pad[pad];
			stepLocks(pad, s);
			padMove(pad, s);
			engine.retune(pad, s);
		}
		padsWere = padsMoved;
	}
	/// (corrmod) The step that struck each pad last, when it has locks: its sound keeps them
	/// while MOD moves it (-1: the hand, a step without).
	int8_t struckRow[kPads], struckStep[kPads];
	static float padPlayed(int k, float base, float v) {
		return core::nativePlay(base, v, knob(k).min, knob(k).max);
	}
	float padBase(int r, int st, int k) const {
		return kit.pad[padOf(r, clampi(seq.cell[r][st] - 1, 0, kCols - 1))].k[k];
	}
	float padLock(int r, int st, int k, float v) const {
		return k < K_COUNT ? padPlayed(k, padBase(r, st, k), v) : v;
	}
	void stepLocks(int pad, Sound& s) const {
		const int r = struckRow[pad], st = struckStep[pad];
		if (r < 0 || st < 0 || !seq.locked(r, st))
			return;
		const uint8_t* K = seq.lockK(r, st);
		for (int i = 0; i < kStepLocks && K[i]; i++)
			if (K[i] <= K_COUNT)  // past them: the insert's (insertStep)
				s.k[K[i] - 1] = padPlayed(K[i] - 1, s.k[K[i] - 1], seq.lockV(r, st, i));
	}
	bool notesOff = false;
	/// Pad `pad` struck now at `vel` (0..1).
	/// (lot2012 restes3) `r`, `st` >= 0: a step of the sequence, its locks on the pad's sound.
	void strike(int pad, float vel, int r = -1, int st = -1) {
		if (pad < 0 || pad >= kPads || engineFrozen)
			return;
		const Sound& kept = kit.pad[pad];
		if (!kept.on)
			return;
		Sound moved;  // (corrmod) its knobs as MOD moves them now
		if (padMoved(pad)) {
			moved = kept;
			padMove(pad, moved);
		}
		const Sound& s = padMoved(pad) ? moved : kept;
		const bool locked = r >= 0 && st >= 0 && seq.locked(r, st);
		struckRow[pad] = static_cast<int8_t>(locked ? r : -1);
		struckStep[pad] = static_cast<int8_t>(locked ? st : -1);
		if (locked) {  // the lock is the step's setting, MOD adds to it (as RACINE, FORET, LIANE...)
			Sound t = kept;
			stepLocks(pad, t);
			padMove(pad, t);
			engine.strike(pad, t, vel, now(), set.on(P_CHOKE));
		}
		else
			engine.strike(pad, s, vel, now(), set.on(P_CHOKE));
		hits++;
		lastVel = vel;  // (corr flux F10)
		lastSemis = s.k[K_PITCH] + now()[P_GPITCH];  // (corr2 flux F2)
		trigLeft = static_cast<int>(0.005f * sampleRate) + 1;
	}
	/// A tap of the hand: now, or on QUANT's grid while Core runs; REC writes it.
	void play(int pad, float vel) {
		int q = clampi(set.step(P_QUANT), 0, Q_COUNT - 1);
		if (running && q != Q_OFF) {
			pending[pad] = vel > 0.01f ? vel : 0.01f;
			return;
		}
		strike(pad, vel);
		if (rec && running) {
			// Unquantized: the nearest sixteenth (a tap a little early lands on its step).
			int64_t six = (tickNow + machine::kTicksPerStep / 2) / machine::kTicksPerStep;
			seqFitEmpty();
			recordHit(pad, seqPos(six), vel);
			recorded(pad, six);
		}
	}
	/// (corr3) A tap written into a step still to come was heard already: that step stays
	/// silent on this pass (it struck twice).
	int64_t recSkip[kRows] = {-1, -1, -1, -1, -1, -1, -1, -1};
	int64_t lastSix = -1;  // the last sixteenth the sequence played
	void recorded(int pad, int64_t six) {
		if (six > lastSix)
			recSkip[rowOf(pad)] = six;
	}
	/// (corr3) The hits of a step or of a BURST still to come: none (Core's mute, Stop).
	void hitsDrop() {
		engine.volleyStop();
		for (int r = 0; r < kRows; r++) {
			ratchN[r] = ratchDone[r] = 0;
			microQ[r].st = -1;
		}
	}
	int stopAgain = 0;  // (corr3) Stop while stopped: samples before the silence (a Play cancels it)
	void onTransportReset() {
		if (!running)
			stopAgain = 48;
	}
	void panic() {
		engine.reset();
		ins.flush();  // (29/12)
		hitsDrop();
		for (float& p : pending)
			p = 0.f;
	}
	/// (lot2012 mesure2) The step of the sequence sixteenth `six` plays, and its pass:
	/// counted from the bar line the rack's meter counts from, over the sequence's
	/// length (12 steps in 3/4 fall on its bar lines; 16 against 3/4 turn across them).
	/// 4/4 from 0, 16 steps: six % 16 and six / 16, as before.
	int seqPos(int64_t six) const {
		const int n = seq.steps();
		const int64_t d = six - core::meter::current().origin / machine::kTicksPerStep;
		if (dir != core::DIR_FORWARD && d >= 0)
			return core::playDirIndex(dir, d, n, 0xE9u);
		return static_cast<int>(((d % n) + n) % n);
	}
	int dir = core::DIR_FORWARD;  // (corrjeu, M9) DIRECTION (core/PlayDir.hpp), the machine's
	int64_t seqPass(int64_t six) const {
		const int n = seq.steps();
		const int64_t d = six - core::meter::current().origin / machine::kTicksPerStep;
		return d >= 0 ? d / n : -((-d + n - 1) / n);
	}
	/// (lot2012 mesure2) An empty sequence recorded into: a bar of the rack's meter.
	void seqFitEmpty() {
		if (rec && seq.empty())
			seq.len = static_cast<uint8_t>(core::meter::stepsPerBar());
	}
	/// (lot2012 epine64) LEN - / + (Fixed Length + arrow in Clip): 1 to 64 steps; the steps
	/// past it are kept (a shorter sequence made longer again finds them). Presses close
	/// together are one entry of Undo.
	void lengthTurn(int d) {
		const int n = clampi(seq.steps() + d, 1, kStepsMax);
		if (n == seq.steps()) {
			guide.say("LEN %d: %s", n, d > 0 ? "the most" : "the least");
			return;
		}
		keepGesture(4100, "length");
		seq.len = lenHand = static_cast<uint8_t>(n);
		seqPage = viewPage();
		guide.say("LEN %d  p %d/%d", n, viewPage() + 1, seqPages());
	}
	/// (lot2012 epine64) DOUBLE (Double): the sequence written twice, 16 > 32 > 64 (each step
	/// with all it carries), to make it longer then vary it by hand.
	void doubleSeq() {
		const int n = seq.steps();
		if (2 * n > kStepsMax) {
			guide.say("DOUBLE: %d steps is the most", kStepsMax);
			return;
		}
		keepText("sequence doubled");
		bool all = true;
		for (int r = 0; r < kRows; r++)
			for (int s = 0; s < n; s++)
				all = seq.copyStep(r, n + s, seq, s) && all;
		seq.len = static_cast<uint8_t>(2 * n);
		guide.say(all ? "DOUBLE: %d steps" : "DOUBLE: %d steps, locks full", 2 * n);
	}
	void recordHit(int pad, int step, float vel) {
		int r = rowOf(pad);
		keepGesture(4000, "REC");
		if (!seq.cell[r][step])  // (corr3) nothing left of the step cleared there
			clearStep(r, step);
		seq.cell[r][step] = static_cast<int8_t>(colOf(pad) + 1);
		seq.vel[r][step] = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(vel * 127.f)), 1, 127));
	}
	void firePending() {
		for (int p = 0; p < kPads; p++)
			if (pending[p] > 0.f) {
				float v = pending[p];
				pending[p] = 0.f;
				strike(p, v);
			}
	}
	bool anyPending() const {
		for (float p : pending)
			if (p > 0.f)
				return true;
		return false;
	}
	/// (corr3) QUANT's grid: Core's swing in eighths too (the "and" of the beat late), as the steps play.
	bool quantDue(int64_t tick, int rate) const {
		if (rate > 2 * machine::kTicksPerStep || !core::swingEighths())
			return orage::gridDue(tick, swing, rate);
		const int64_t six = tick / machine::kTicksPerStep;
		return six * machine::kTicksPerStep % rate == 0 && static_cast<int>(tick % machine::kTicksPerStep) == core::swingTicks(six, swing);
	}
	void runTick(int64_t tick) {
		int q = clampi(set.step(P_QUANT), 0, Q_COUNT - 1);
		if (anyPending() && (q == Q_OFF || quantDue(tick, kQuantTicks[q]))) {  // (corr3) QUANT off: what waited, now
			seqFitEmpty();
			int step = seqPos(tick / machine::kTicksPerStep);
			for (int p = 0; p < kPads; p++)
				if (pending[p] > 0.f) {
					float v = pending[p];
					pending[p] = 0.f;
					strike(p, v);
					if (rec) {
						recordHit(p, step, v);
						recorded(p, tick / machine::kTicksPerStep);
					}
				}
		}
		int64_t six = 0;
		if (!machine::stepStarts(tick, swing, six))
			return;
		seqStep = seqPos(six);
		lastSix = six;
		if (pageFollow && stepHeldRow < 0)  // (lot2012 epine64) Shift + arrow: the page of the step that plays (a step held: it stays)
			seqPage = seqStep / kCols;
		const float* v = now();
		if (v[P_SEQ] < 0.5f)
			return;
		const int mutes = static_cast<int>(std::lround(v[P_MUTES]));
		float e = energy();
		const float drop = e < 0.5f ? (0.5f - e) * 2.f * v[P_NRG_SEQ] : 0.f;
		// (lot2012 restes3) MICRO, GRAINE's way: a step late waits its samples from its own
		// sixteenth; a step early starts from the sixteenth before, the gap to its own (the
		// swing in) less its MICRO. A step on time (all of a patch of before) plays now, as before.
		const double S = static_cast<double>(tickSamples) * machine::kTicksPerStep;
		const bool fine = core::Registry::get().transport.fineSwing.load(std::memory_order_relaxed);
		const bool eighths = core::swingEighths();
		const int nx = seqPos(six + 1);
		for (int r = 0; r < kRows; r++) {
			const int m = seq.micro[r][seqStep];
			if (m == 0 || S <= 0.0)
				stepFire(r, seqStep, six, mutes, drop);
			else if (m > 0)  // (early: taken at the sixteenth before)
				microWait(r, seqStep, six, static_cast<int>(std::lround(m * S / kMicroPerSix)));
			else if (early[r] != six)  // (corr3) no sixteenth before (Play, a pattern): on time
				stepFire(r, seqStep, six, mutes, drop);
			const int mn = seq.micro[r][nx];
			if (mn < 0 && S > 0.0) {
				const double gap = S * (6.0 + core::swingDelayTicks(six + 1, swing, eighths, fine) - core::swingDelayTicks(six, swing, eighths, fine)) / 6.0;
				early[r] = six + 1;
				microWait(r, nx, six + 1, std::max(1, static_cast<int>(std::lround(gap + mn * S / kMicroPerSix))));
			}
		}
	}
	/// Step `st` of row `r` (sixteenth `six`) plays now: COND, ENERGY, PROB, its locks, RATCH.
	void stepFire(int r, int st, int64_t six, int mutes, float drop) {
		int c = seq.cell[r][st];
		if (c <= 0 || ((mutes >> r) & 1))
			return;
		// (lot2012 recolte2) PROB: the step's own dice (none: as before); (corrjeu) BAKE writes it too
		const bool probOk = !(seq.drop[r][st] && unit01(hash32(static_cast<uint32_t>(six * 8 + r) ^ 0x5EEDu)) * 100.f < seq.drop[r][st]);
		if (seq.cond[r][st]) {  // (lot 0812F, glisse)
			const bool ok = condPlays(r, st, seqPass(six));
			if (core::trigCondIsDice(seq.cond[r][st]))
				diceMemo[r].note(seqPass(six), st, ok && probOk);
			if (!ok)
				return;
		}
		else if (seq.drop[r][st])
			diceMemo[r].note(seqPass(six), st, probOk);
		if (drop > 0.f && st != 0 && unit01(hash32(static_cast<uint32_t>(six * 8 + r) ^ 0xE91Eu)) < drop)
			return;
		if (notesOff)  // (corr2 rythme, R1) Core's musical mute: no new hit
			return;
		if (!probOk)
			return;
		if (recSkip[r] == six) {  // (corr3) the hand played it
			recSkip[r] = -1;
			return;
		}
		int pad = padOf(r, clampi(c - 1, 0, kCols - 1));
		float vel = seq.vel[r][st] / 127.f;
		if (kit.pad[pad].on)  // (29/12)
			insertStep(r, st, six);
		strike(pad, vel > 0.f ? vel : 0.8f, r, st);
		// (lot2012 recolte2) RATCH: the other hits of the step, evenly in it (process)
		ratchN[r] = seq.ratch[r][st] + 1;
		ratchDone[r] = 1;
		ratchPad[r] = pad;
		ratchVel[r] = vel > 0.f ? vel : 0.8f;
		ratchPos[r] = 0.f;
		ratchStep[r] = st;  // (lot2012 restes3) its locks on the other hits too
	}
	// (lot2012 restes3) The steps waiting for their MICRO: one a row at most (a row's
	// next step early replaces a late one not played yet: it plays it first).
	struct MicroWait {
		int st = -1, wait = 0, mutes = 0;
		int64_t six = 0;
		float drop = 0.f;
	};
	MicroWait microQ[kRows];
	int64_t early[kRows] = {-1, -1, -1, -1, -1, -1, -1, -1};  // (corr3) the sixteenth each row took early
	void microWait(int r, int st, int64_t six, int wait) {
		MicroWait& q = microQ[r];
		if (q.st >= 0)
			stepFire(r, q.st, q.six, q.mutes, q.drop);
		const float* v = now();
		const float e = energy();
		q.st = st;
		q.six = six;
		q.wait = wait;
		q.mutes = static_cast<int>(std::lround(v[P_MUTES]));
		q.drop = e < 0.5f ? (0.5f - e) * 2.f * v[P_NRG_SEQ] : 0.f;
	}
	void microSample() {
		for (int r = 0; r < kRows; r++) {
			MicroWait& q = microQ[r];
			if (q.st >= 0 && --q.wait <= 0) {
				const int st = q.st;
				q.st = -1;
				stepFire(r, st, q.six, q.mutes, q.drop);
			}
		}
	}
	// (lot2012 recolte2) RATCH: the hits left of each row's step, timed in samples
	// (a step = six ticks at Core's tempo).
	int ratchN[kRows] = {}, ratchDone[kRows] = {}, ratchPad[kRows] = {};
	int ratchStep[kRows] = {};  // (lot2012 restes3) the step whose locks they take
	float ratchVel[kRows] = {}, ratchPos[kRows] = {};
	float tickSamples = 0.f;
	void ratchSample() {
		const float stepLen = tickSamples * machine::kTicksPerStep;
		if (stepLen <= 0.f)
			return;
		for (int r = 0; r < kRows; r++)
			if (ratchDone[r] < ratchN[r]) {
				ratchPos[r] += 1.f;
				if (ratchPos[r] >= stepLen * ratchDone[r] / ratchN[r]) {
					strike(ratchPad[r], ratchVel[r], r, ratchStep[r]);
					ratchDone[r]++;
				}
			}
	}
	// --- (lot 0812F, glisse) the conditions of the steps, FREEZE -----------------------------
	/// Step `st` of row `r` (a condition on it) on pass `pass`: it plays or
	/// not. PRE = this row's last conditional result, NEI = the row below's.
	bool condPlays(int r, int st, int64_t pass) {
		const int c = seq.cond[r][st];
		core::lapIs(static_cast<int64_t>(seq.steps()) * machine::kTicksPerStep);  // (corrjeu) LAST
		const bool ok = core::trigCondPasses(c, pass, fillNow(), condPre[r], r > 0 && condPre[r - 1]);
		if (!core::trigCondReadsOthers(c))
			condPre[r] = ok;
		return ok;
	}
	/// Fixed Length + New: what the dice (PROB, A:B, PRE, NEI) decided on their last
	/// pass written in the steps: a step that played plays always, one that
	/// did not is off. FILL and 1ST stay. One entry of Undo.
	int freezeDice() {
		int n = 0;
		for (int pass = 0; pass < 2; pass++) {
			for (int r = 0; r < kRows; r++)
				for (int st = 0; st < seq.steps(); st++) {
					bool plays = false;
					if (!seq.cell[r][st] || !(seq.cond[r][st] ? core::trigCondIsDice(seq.cond[r][st]) : seq.drop[r][st] > 0) || !diceMemo[r].result(st, plays))
						continue;
					if (pass == 0) {
						n++;
						continue;
					}
					if (!plays)
						clearStep(r, st);  // (corr3) with all it carries
					seq.cond[r][st] = seq.drop[r][st] = 0;
				}
			if (pass == 0) {
				if (n == 0) {
					guide.say("%s", running ? "BAKE: no dice on this pass" : "BAKE: play it a pass first");
					return 0;
				}
				keep("dice frozen");
			}
		}
		for (core::DiceMemo& m : diceMemo)
			m.clear();
		guide.say("BAKE: %d steps written", n);
		return n;
	}
	/// (lot 0412) The cell of the voice bus a take comes from (-1 = none).
	int sampleCell() const { return smpSource > 0 ? smpSource - 1 : smpAuto; }
	const char* sampleSourceName() const {
		int c = sampleCell();
		return c >= 0 && c + 1 < kSmpSources ? kSmpSourceNames[c + 1] : "none";
	}
	/// The source's sample (volts), before process().
	void sampleIn(float l, float r) {
		smpInL = l;
		smpInR = r;
	}
	/// Pad `p` turned SAMPLE, everything open.
	static void bareSample(Sound& s, int p) {
		const bool locked = s.lock;
		s = Sound();
		const Recipe& rc = recipe(F_SAMPLE);
		for (int k = 0; k < K_BASE; k++)
			s.k[k] = clampKnob(k, 0.5f * (rc.lo[k] + rc.hi[k]));
		s.k[K_PITCH] = 0.f;
		s.k[K_SHAPE] = s.k[K_RATE] = s.k[K_CURVE] = 0.f;
		s.k[K_TONE] = 1.f;
		s.k[K_RESO] = s.k[K_DRIVE] = s.k[K_CRUSH] = s.k[K_PAN] = 0.f;
		s.k[K_SPACE] = 0.1f;
		s.fam = F_SAMPLE;
		s.on = true;
		s.lock = locked;
		s.seed = hash32(static_cast<uint32_t>(p + 1)) | 1u;
		s.clean = 1;
	}

	// --- (lot 16) the files of the disk --------------------------------------------------------
	Files files;               // the module gives its decoder and its folders, and starts it
	int fileFolder = 0, fileAt = -1;  // where the hand is on the shelf
	int filePlace(const Sound& s) const { return s.on && s.fam == F_SAMPLE && s.slot >= kSmpSlots ? s.slot - kSmpSlots : -1; }
	Places filesOf(const Kit& k) const {
		Places u;
		for (const Sound& s : k.pad)
			if (filePlace(s) >= 0)
				u.add(filePlace(s));
		return u;
	}
	/// The places a pad of the session plays: what the patch writes.
	Places filesUsed() const {
		Places u = filesOf(kit);
		u.add(filesOf(anchor));
		if (xf.active())
			u.add(filesOf(xfKit));
		for (const epine::Scene& sc : scene)
			if (sc.used)
				u.add(filesOf(sc.kit));
		return u;
	}
	/// Told to the reader: these, and those Undo and Redo would bring back. A whole drop of files
	/// must find room: when it would not, the oldest states of Undo go, as when it is full.
	void filesTell() {
		const Places plays = filesUsed();
		const int played = plays.count(), room = std::min(kPads, (kFiles - played) / 2);
		Places keeps;
		for (;;) {
			keeps = plays;
			for (int i = 0; i < undo.count + undo.redoable; i++)
				keeps.add(undo.entry[(undo.first + i) % undo.kLevels].state.files);
			if (undo.count <= 1 || kFiles - keeps.count() >= room)
				break;
			undo.first = (undo.first + 1) % undo.kLevels;
			undo.count--;
		}
		files.holds(plays, keeps);
	}
	uint32_t dropKept = 0;    // the drop of files Undo has an entry for,
	unsigned dropSerial = 0;  // and where Undo stood then: a gesture between two of them, and it opens another
	/// What the reader has finished (every block of the module).
	void takeFiles() {
		Files::Answer a;
		while (files.answers.pop(a)) {
			if (a.pad < 0 || a.pad >= kPads)
				continue;
			if (a.place < 0) {
				guide.say("FILE: not read (see the panel)");
				continue;
			}
			Sound& s = kit.pad[a.pad];
			if (a.play)
				keepGesture(9000 + a.pad, "file");
			else if (!a.drop || a.drop != dropKept || undo.serial != dropSerial) {
				keepText("files");
				dropKept = a.drop;
				dropSerial = undo.serial;
			}
			if (!(s.on && s.fam == F_SAMPLE)) {
				bareSample(s, a.pad);
				s.k[K_LENGTH] = 1.f;  // the whole of it
			}
			s.k[K_SHAPE] = 0.f;  // from its start: the place kept was the other file's
			s.slot = static_cast<uint8_t>(kSmpSlots + a.place);
			s.layer.on = false;
			dirty = true;
			guide.say("%.23s", files.label[a.place]);
			if (a.play && !running)  // looked for by ear
				engine.strike(a.pad, s, 0.8f, now(), set.on(P_CHOKE));
		}
	}
	const Shelf* shelfHere() {
		const Shelf* sh = files.shelf.load(std::memory_order_acquire);
		if (!sh || sh->folder.empty()) {
			if (!sh)
				files.scanWanted.store(true, std::memory_order_release);
			guide.say(sh ? "no sound in the folders" : "reading the folders...");
			return nullptr;
		}
		return sh;
	}
	void fileTurn(int c, int delta) {
		if (c == FC_CHOP) {
			if (delta > 0 && chopWait <= 0)
				chop(1);
			chopWait = static_cast<int>(0.4f * sampleRate);  // one a gesture
			return;
		}
		const Shelf* sh = shelfHere();
		if (!sh)
			return;
		const int folders = static_cast<int>(sh->folder.size());
		if (c == FC_FOLDER)
			fileGo(clampi(fileFolder, 0, folders - 1) + delta, -1);
		else
			fileGo(fileFolder, fileAt + delta);
	}
	/// The hand on file `at` of a folder (-1: only the folder): it comes on the pad chosen.
	void fileGo(int folder, int at) {
		const Shelf* sh = shelfHere();
		if (!sh)
			return;
		fileFolder = clampi(folder, 0, static_cast<int>(sh->folder.size()) - 1);
		const Shelf::Folder& f = sh->folder[static_cast<size_t>(fileFolder)];
		const int n = static_cast<int>(f.path.size());
		fileAt = clampi(at, -1, n - 1);
		if (fileAt < 0) {
			guide.say("%.23s", f.name);
			return;
		}
		if (kit.pad[sel].lock) {
			guide.say("pad %d locked: Shift+pad", sel + 1);
			return;
		}
		Files::Pick p;
		p.from = sh;
		p.folder = static_cast<int16_t>(fileFolder);
		p.file = static_cast<int16_t>(fileAt);
		p.pad = static_cast<int8_t>(sel);
		files.picks.push(p);
		guide.say("file %d...", fileAt + 1);
	}
	int chopWait = 0;
	/// The hits of the file of the pad chosen, one a pad, from its row up over `rows` rows. A
	/// locked pad stays; each piece ends where the next one starts.
	void chop(int rows) {
		const Sound m = kit.pad[sel];
		const FileTake* f = filePlace(m) >= 0 ? files.at(filePlace(m)) : nullptr;
		if (!f || f->hits < 2) {
			guide.say(f ? "CHOP: one hit only in it" : "CHOP: a file on the pad first");
			return;
		}
		keepText("chop");
		const double span = std::max(1, f->frames - f->head) * 0.95;  // samplePlan's
		const double speed = sampleSpeed(m, resolve(m, set.v, 1.f, 0.f).f0);  // of the file, as the pads will read it
		const int first = padOf(rowOf(sel), 0), last = std::min(kPads, first + rows * kCols);
		int n = 0;
		for (int p = first; p < last && n < f->hits; p++) {
			Sound& s = kit.pad[p];
			if (s.lock && p != sel)
				continue;
			const double at = (f->hit[n] - f->head) / span;
			if (at > 1.0)
				break;
			const int end = n + 1 < f->hits ? f->hit[n + 1] : f->frames;
			const bool locked = s.lock;
			s = m;
			s.lock = locked;
			s.seed = hash32(static_cast<uint32_t>(p + 1)) | 1u;
			s.k[K_SHAPE] = clampKnob(K_SHAPE, static_cast<float>(at));
			s.k[K_RATE] = 0.f;
			const double sec = (end - f->hit[n]) / f->rate / speed;
			s.k[K_LENGTH] = clampKnob(K_LENGTH, std::fmin(0.998f, static_cast<float>(std::log(std::fmax(0.02, sec) / 0.02) / std::log(200.0))));
			n++;
		}
		dirty = true;
		guide.say("CHOP: %d hits, a pad each", n);
	}
	void fileText(int c, char* out, size_t size) const {
		const int here = filePlace(kit.pad[sel]);
		const Shelf* sh = files.shelf.load(std::memory_order_acquire);
		if (c == FC_FOLDER)
			std::snprintf(out, size, "%s", sh && fileFolder < static_cast<int>(sh->folder.size()) ? sh->folder[static_cast<size_t>(fileFolder)].name : "turn");
		else if (here < 0)
			std::snprintf(out, size, "%s", c == FC_FILE && sh ? "turn" : "--");
		else if (c == FC_FILE) {
			const uint8_t st = files.state[here].load(std::memory_order_acquire);
			std::snprintf(out, size, "%s", st == Files::LOST ? "LOST" : st == Files::WAITS ? "reading" : files.label[here]);
		}
		else {
			const FileTake* f = files.at(here);
			std::snprintf(out, size, "%d hits", f ? f->hits : 0);
		}
	}
	/// A pad held + Record: the last LEN seconds of the source into pad `p`.
	void samplePad(int p) {
		if (p < 0 || p >= kPads)
			return;
		if (engine.sampler.grabbing()) {
			guide.say("SAMPLE: a take is running");
			return;
		}
		Sound& s = kit.pad[p];
		// The takes of every pattern stay as long as a slot is free, the pad's own too (its Undo).
		bool used[kSmpSlots] = {}, elsewhere[kSmpSlots] = {};
		int holder[kSmpSlots];  // the pattern left without its take, if it comes to that
		for (int& h : holder)
			h = -1;
		auto mark = [&](const Kit& k, int from) {  // `from`: its pattern, -1 = what plays, kScenes = the anchor
			for (int i = 0; i < kPads; i++)
				if (k.pad[i].on && k.pad[i].fam == F_SAMPLE && k.pad[i].slot < kSmpSlots) {
					const int at = k.pad[i].slot % kSmpSlots;
					used[at] = true;
					if (i != p || (from != -1 && from != sceneNow))
						elsewhere[at] = true;
					if (from >= 0 && from < kScenes && from != sceneNow && holder[at] < 0)
						holder[at] = from;
				}
		};
		mark(kit, -1);
		mark(anchor, kScenes);
		if (xf.active())
			mark(xfKit, -1);
		for (int i = 0; i < kScenes; i++)
			if (scene[i].used)
				mark(scene[i].kit, i);
		int own = s.on && s.fam == F_SAMPLE && s.slot < kSmpSlots ? s.slot : -1;
		if (own >= 0 && elsewhere[own])
			own = -1;  // shared with another pad or pattern (a copy): a slot of its own
		int sl = engine.sampler.pickSlot(own, used);
		const int lost = used[sl] && sl != own ? holder[sl] : -1;
		keep("SAMPLE pad");
		bool quiet = engine.sampler.inLevel < 0.01f;
		engine.sampler.grab(sl, smpLen, sampleSourceName());
		if (!(s.on && s.fam == F_SAMPLE))
			bareSample(s, p);
		// LENGTH: the whole take (lengthSeconds: 20 ms .. 4 s).
		s.k[K_LENGTH] = clampKnob(K_LENGTH, std::log(smpLen / 0.02f) / std::log(200.f));
		s.slot = static_cast<uint8_t>(sl);
		s.layer.on = false;
		sel = p;
		dirty = true;
		if (lost >= 0)
			guide.say("8 takes full: %s loses one", session::sceneTag(lost));
		else if (quiet)
			guide.say("SAMPLE %s: silent?", sampleSourceName());
		else
			guide.say("SAMPLE %s > pad %d", sampleSourceName(), p + 1);
	}
	core::DuckUnder duck;  // (corrlis)
	float duckIn = 0.f;    // the side-chain bus, the module's at each sample
	float sendL = 0.f, sendR = 0.f;  // (29/12) what the sends take: before the insert at POST
	/// One sample (volts). `voiceOn`: the module's switch.
	void process(bool voiceOn, float& l, float& r) {
		engine.padRack.sync(kit.inserts, sampleRate);
		engine.even = drawLaw > 0;  // (lot 30)
		if (chopWait > 0)
			chopWait--;
		ratchSample();  // (lot2012 recolte2)
		microSample();  // (lot2012 restes3)
		engine.sampler.feed(smpInL, smpInR);  // (lot 0412) the ring of the source, the take running
		insertValues();  // (29/12)
		if (mod.any()) {
			played = set;
			modApply();
			for (int k = 0; k < core::kModRoutes; k++)
				if (mod.routeRef[k] >= 0 && mod.routeRef[k] < P_COUNT && stepped(mod.routeRef[k]))
					played.v[mod.routeRef[k]] = mod.routeModded[k] = std::round(played.v[mod.routeRef[k]]);
		}
		else {
			for (int k = 0; k < core::kModRoutes; k++)
				mod.routeRef[k] = -1;
			knobMods = 0;
			padsMoved = 0;
		}
		modRetune();
		if (stopAgain > 0 && --stopAgain == 0 && !running) {  // (corr3) Stop again: the tails out in 10 ms
			hitsDrop();
			engine.silence();
			ins.flush();  // (29/12)
		}
		l = r = sendL = sendR = 0.f;
		if (engineFrozen || !voiceOn) {
			if (engine.padRack.ringing) {
				float a = 0.f, b = 0.f, c = 0.f, d = 0.f;
				engine.padRack.render(a, b, c, d);
			}
			if (ins.sounding()) {  // (29/12) its fades and its tail go on, unheard
				float a = 0.f, b = 0.f;
				ins.pre(a, b);
				ins.post(a, b);
			}
			return;
		}
		const bool awake = engine.busy();
		if (!awake && !ins.sounding())  // asleep: no voice, the space silent; (29/12) nor an insert, that sleeps by itself
			return;
		float e = energy();
		float boost = e > 0.5f ? (e - 0.5f) * 2.f * now()[P_NRG_SPACE] : 0.f;
		if (mutMatchFast && genMatch.active)  // (corr rythme, C7) after a MUTATE: 40 ms, not 150
			trimHeard = trimHeard == kit.trim ? trimHeard : trimHeard + (kit.trim - trimHeard) * mutGlideA;
		else
			levelmatch::glide(trimHeard, kit.trim, sampleRate);  // (lot 0812I, niveaux) at rest when equal (1: as before)
		engine.trim = trimHeard;
		engine.penvSemis = mod.penvSemisNow();  // (lot1512 sounddesign) MOD:PITCH
		insertLend();  // (29/12)
		engine.process(now(), bpm, boost, l, r);
		sendL = l;
		sendR = r;
		ins.post(l, r);  // (29/12) nothing chosen: l, r as they are
		insertBack();
		if (awake && genMatch.active)  // what is heard: the insert that a GEN gave with it
			genMatchFeed(l, r);
		if (now()[P_DUCK] > 0.001f) {  // (corrlis) under the kick, the sends too (they leave from l, r)
			duck.follow(duckIn, now()[P_DUCKREL], sampleRate);
			const float g = duck.gain(now()[P_DUCK]);
			l *= g;
			r *= g;
			sendL *= g;
			sendR *= g;
		}
	}
	/// (lot 0812I, niveaux) Starts the level match of a GEN (what plays now).
	void genMatchStart(bool anchored) {
		const float m = set.v[P_LEVEL];
		if (!(m > 0.05f)) {  // the Master down: nothing to match to
			genMatch.stop();
			return;
		}
		genMatchMaster = m;
		genMatchAnchor = anchored;
		mutMatchFast = false;  // (corr rythme, C7)
		genMatch.start(kGenLufs + 20.f * std::log10(m / 0.7f), kit.trim);
		genMatch.ceiling = kGenCeiling;
		genMatch.riseDb = 3.f;      // up 3 dB a block at most (a first block of a kick alone)
		genMatch.earlyRoom = 1.5f;  // room for crests not heard yet, the first second
		genMatch.every = 2;         // the 20 blocks over 4 s (one or two bars of a loop)
	}
	/// (corrlis) A match still running when the patch is saved goes on once read (after load()).
	template <typename A>
	void levelKeep(A& a) {
		genMatch.keep(a);
		a(genMatchMaster), a(genMatchAnchor), a(mutMatchFast);
	}
	std::string levelSave() {
		core::KeepOut o;
		if (genMatch.active)
			levelKeep(o);
		return o.text;
	}
	void levelLoad(const char* text) {
		core::KeepIn in(text);
		levelKeep(in);
		mutGlideA = 1.f - std::exp(-1.f / (0.04f * sampleRate));
		if (!in.whole() || !core::keptValue(set.v[P_LEVEL], genMatchMaster))
			genMatch.stop();
	}
	/// One sample of the output (volts, after the trim heard).
	void genMatchFeed(float l, float r) {
		if (std::fabs(set.v[P_LEVEL] - genMatchMaster) > 1e-4f) {  // the hand
			genMatch.stop();
			return;
		}
		const float in = trimHeard > 1e-6f ? 1.f / trimHeard : 1.f;
		const bool done = genMatch.feed(l * in, r * in);
		kit.trim = clampTrim(genMatch.want);
		if (done && !mutMatchFast && genMatch.blocks > 0)  // (corr rythme, C7) a GEN's: where it landed
			genLanded = genMatch.measured() + 20.f * std::log10(kit.trim) - 20.f * std::log10(genMatchMaster / 0.7f);
		if (done && genMatchAnchor)
			anchor.trim = kit.trim;
	}
	/// (29/12) A setting of the insert as the hand left it; its value for a macro, the XL (false: its effect is not the one chosen).
	float insHand(int ref) const { return ref == kInsDose ? ins.s.mix : core::insertModValue(ins.s, ref - kInsRefBase); }
	bool insRefGet(int ref, float& v) const {
		if (insPlace(ref) < 0)
			return false;
		v = insHand(ref);
		return true;
	}
	/// (corrmod) A setting of the table as it plays (CV OUT, the finger), and set (a macro, the XL).
	float refPlays(int ref) const {
		if (insRef(ref)) {  // (29/12)
			const int at = insMoved ? insPlace(ref) : -1;
			return at >= 0 ? modVals[at] : insHand(ref);
		}
		int pad, k;
		if (knobModOf(ref, pad, k)) {
			Sound s = kit.pad[pad];
			padMove(pad, s);
			return s.k[k];
		}
		return ref >= 0 && ref < P_COUNT ? now()[ref] : 0.f;
	}
	void refSet(int ref, float v) {
		if (insRef(ref)) {  // (29/12)
			if (ref != kInsDose)
				core::insertRefSet(ins.s, ref - kInsRefBase, v);
			else if (std::isfinite(v))
				ins.s.mix = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			return;
		}
		int pad, k;
		if (!knobModOf(ref, pad, k))
			return;
		kit.pad[pad].k[k] = clampKnob(k, v);
		Sound s = kit.pad[pad];
		padMove(pad, s);
		engine.retune(pad, s);
		dirty = true;
	}
	/// The entry of the table under encoder `enc` now, -1 = none.
	int modRef(int enc) const {
		if (cvPage() || devPage == DP_CHAIN || heldScene() >= 0 || (seqView && stepHeldRow >= 0))
			return -1;
		if (const int j = encoderIns(enc); j >= 0)  // (29/12)
			return insRefAt(j);
		const int k = encoderKnob(enc);
		return k >= 0 ? knobModRef(sel, k) : encoderParam(enc);
	}
	void cvOutputs() {
		if (mod.a.source[0] == core::CVS_OFF && mod.a.source[1] == core::CVS_OFF) {
			cvOut[0] = cvOut[1] = mod.outVolts[0] = mod.outVolts[1] = 0.f;
			return;
		}
		cvFrame.lfo = mod.lfoNow;
		cvFrame.energy = energy();
		cvFrame.morph = 0.f;
		cvFrame.natural[NAT_TRIG] = trigLeft > 0 ? 1.f : 0.f;
		cvFrame.natural[NAT_ENV] = engine.envSum > 1.f ? 1.f : engine.envSum;
		const core::ModTable& t = modTable();
		for (int o = 0; o < core::kCvOuts; o++)
			cvOut[o] = mod.outVolts[o] = mod.cvVolts(o, t, cvFrame, [&](int ref) { return refPlays(ref); });
	}
	void advance(float dt) {
		if (trigLeft > 0)
			trigLeft--;
		guide.advance(dt);
		undo.advance(dt);
		for (int s = 0; s < kScenes; s++) {
			if (!sceneDown[s] || sceneStored[s] || sceneTaken[s] || sceneFull[s])
				continue;
			sceneHeld[s] += dt;
			if (sceneHeld[s] >= core::kSceneStoreSeconds) {
				if (!holdStores(s)) {
					sceneFull[s] = true;
					holdScene(s);
					continue;
				}
				sceneStored[s] = true;
				sceneBefore[s] = scene[s];
				nowBefore[s] = sceneNow;
				storeScene(s);
			}
		}
	}

	// --- GEN, MUTATE, DICE ---------------------------------------------------------------------
	int targetAsk = -1;  // (lot 0812F, scenes) the rack's target for the next genPress (GenTarget, -1: TARGET)
	/// (lot 0812F, scenes) The rack's GEN into pattern `s` that does not play
	/// (Session, a scene held + Shift + New): its pads and / or its sequence
	/// (the target: the rack's, else TARGET) drawn in style `st` from what
	/// that pattern holds (an empty one: a copy of what plays first), the
	/// samples taken kept; written at once, never played; one entry of
	/// Undo. What plays is not touched (nor its anchor). False: `s` plays.
	bool genInto(int s, int st, uint32_t seed, int target) {
		if (s < 0 || s >= kScenes || s == sceneNow || st < 0 || st >= GS_COUNT)
			return false;
		genStyle = st;
		keep("rack GEN > %s", session::sceneTag(s));
		epine::Scene& sc = scene[s];
		if (!sc.used) {  // from what plays, as Duplicate + scene
			sc.used = true;
			keepInto(sc);
			std::snprintf(sc.name, sizeof(sc.name), "%.5s%s", kGenNames[st], session::sceneTag(s));
		}
		int tg = target >= 0 && target < GT_COUNT ? target : clampi(set.step(P_GENTARGET), 0, GT_COUNT - 1);
		if (sc.kit.empty())
			tg = GT_ALL;  // an empty pattern: filled all, as the first GEN
		const uint32_t sd = seed ? seed : genSeed * 1664525u + 1013904223u;
		if (tg != GT_SEQ) {
			genKit(sc.kit, st, sd, &coreKey);
			genTogether(sc.kit, st, sd, &coreKey, set.v[P_LIFE], set.step(P_SERIES));
			kitHeard(sc.kit);
			cleanKit(sc.kit);
			genInsert(sc.ins, st, sd);
			genPadInsert(sc.kit.inserts, sc.kit, sd);
		}
		if (tg != GT_SOUNDS) {
			lineWrite(sc.seq, st, sd, genSeedBack);
		}
		guide.say("GEN %.8s > %s (not played)", kGenNames[st], session::sceneTag(s));
		return true;
	}
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet)
	/// (lot 30) The law of GEN's sequence: 1 a new machine, 0 one saved before (no "law" line: it draws as it
	/// did). 1: a line written in an EMPTY sequence takes 32 steps, 64 in the slow styles (core/GenFresh.hpp:
	/// one bar looped was all GEN wrote, 6000 draws of 6000), a line written keeps its length and so does one
	/// set by hand (lenHand); never a rhythm of the last four draws (PSYCHILL: one of two came back).
	/// (29/12) 2, a new machine: as 1, and GEN may give the whole machine an effect (genInsert).
	int drawLaw = 2;
	uint8_t lenHand = 0;
	bool genSeedBack = false;  // (Epine.cpp rackGen) a seed of before given back by hand: its line, no other
	core::genfresh::Recent genRecent;
	/// (29/12) With new sounds, now and then (15 times in 100, up to 45 with LIFE), one effect of the house on the whole machine at a
	/// small MIX, as ROSEE, FORET, BRUME: from dice of its own (the sounds and the steps of a seed are those of before), only where
	/// the hand put none (slot A free, or filled by a GEN: InsertState::spare[2]); the next GEN that draws none takes it away.
	void genInsert(core::InsertState& to, int st, uint32_t seed) const {
		const bool mine = to.fx != core::IFX_NONE && (to.spare[2] & 1u);
		if (drawLaw < 2 || (to.fx != core::IFX_NONE && !mine))
			return;
		if (mine)
			to.fx = core::IFX_NONE, to.mix = 1.f;
		to.spare[2] &= static_cast<uint8_t>(~5);
		core::insdice::Rng d(hash32(seed ^ 0x1A5E27u));
		if (!(d.uniform() < 0.15f + 0.3f * std::min(1.f, std::max(0.f, set.v[P_LIFE]))))
			return;
		static constexpr uint8_t kSoft[] = {core::IFX_JUNO, core::IFX_P90, core::IFX_ENSEMBLE, core::IFX_DM2, core::IFX_SYNCDLY};
		static constexpr uint8_t kPsy[] = {core::IFX_COMB, core::IFX_FLANGER, core::IFX_VOWEL, core::IFX_P90, core::IFX_SHIFT, core::IFX_SYNCDLY};
		static constexpr uint8_t kHard[] = {core::IFX_CLIP, core::IFX_CRUSH, core::IFX_RING, core::IFX_COMB, core::IFX_FLANGER};
		int which = 1;
		switch (st) {
			case GS_PSYCHILL: case GS_DUB: case GS_AMBIENT: case GS_DOWNTMPO: case GS_PROG: case GS_FUNK: case GS_JAZZ: case GS_HOUSE:
			case GS_DISCO: case GS_SWING: case GS_CLASSIC: case GS_LATIN: case GS_AFRO: which = 0; break;
			case GS_TEKNO: case GS_INDUS: case GS_MENTAL: case GS_ACIDCORE: case GS_TECHNO: case GS_TRIBE: case GS_HARDCORE:
			case GS_DNB: case GS_BREAKS: which = 2; break;
			case GS_FREE: which = d.below(3); break;
			default: break;
		}
		const uint8_t fx = which == 0 ? kSoft[d.below(sizeof(kSoft))] : which == 1 ? kPsy[d.below(sizeof(kPsy))] : kHard[d.below(sizeof(kHard))];
		core::insdice::drawSettings(to, fx, core::insdice::R_DRUMS, d);
		const bool harsh = fx == core::IFX_CLIP || fx == core::IFX_CRUSH || fx == core::IFX_RING || fx == core::IFX_SHIFT;
		to.fx = fx;
		to.mix = (harsh ? 0.12f : 0.18f) + (harsh ? 0.12f : 0.2f) * d.uniform();
		to.spare[2] |= 1u;
	}
	// Independent dice: one pad in one kit out of eight, never a hand edit.
	void genPadInsert(PadPool& pool, const Kit& k, uint32_t seed) const {
		if (drawLaw < 2)
			return;
		for (int p = 0; p < kPads; ++p)
			if (!k.pad[p].lock && !padKept(k.pad[p]) && pool.id[p] && pool.get(p).generated)
				pool.clear(p);
		core::insdice::Rng d(hash32(seed ^ 0x7adf001u));
		if (d.below(8))
			return;
		const int start = d.below(kPads);
		for (int j = 0; j < kPads; ++j) {
			const int p = (start + j) % kPads;
			if (k.pad[p].lock || padKept(k.pad[p]) || pool.id[p] || !pool.room(p))
				continue;
			static constexpr int fx[] = {core::IFX_COMB, core::IFX_P90, core::IFX_FLANGER, core::IFX_JUNO};
			PadInsert a;
			a.choose(fx[d.below(4)]);
			a.generated = true;
			a.mix = 0.12f + 0.12f * d.uniform();
			pool.put(p, a);
			break;
		}
	}
	Kit mutWas;  // the kit before a MUTATE (kitHeard)
	/// What GEN or MUTATE (`was`: the kit before it) drew is heard (padHeard).
	void kitHeard(Kit& k, const Kit* was = nullptr) const {
		if (drawLaw > 0)
			for (int p = 0; p < kPads; p++)
				padHeard(k.pad[p], was ? &was->pad[p] : nullptr);
	}
	void lineWrite(Seq& q, int st, uint32_t seed, bool asked) {
		const int meter = core::meter::id();  // (lot2012 mesure2) bars of the rack's meter
		const float liberty = core::libertyDose(genLiberty, st == GS_FREE);  // (lot 1212 styles) LIBERTE
		if (drawLaw < 1) {
			genSeq(q, st, seed, meter);
			libertySeq(q, seed, liberty);
			return;
		}
		const int bar = barmap::steps(meter);
		if (q.empty() && (q.len == 16 || q.len == bar) && !(&q == &seq && lenHand == q.len))
			q.len = static_cast<uint8_t>(std::min(kStepsMax, bar * core::genfresh::bars(kGenNames[st])));
		const uint8_t len = q.len;
		auto write = [&](uint32_t s) {
			q.len = len;
			genSeqFull(q, st, s, meter);
			libertySeq(q, s, liberty);
		};
		auto kindOf = [&q](int i) {
			if (i >= q.steps())
				return -1;
			for (int r = 0; r < kRows; r++)
				if (q.cell[r][i])
					return 1;
			return 0;
		};
		if (asked) {
			write(seed);
			genRecent.add(kindOf);
		}
		else
			genRecent.draw(seed, write, kindOf);
	}
	// (corr2 surface, S8 / G16) LIBERTE turned where the page shows it (1 % a detent): the next
	// GEN takes it at once; the Instrument adopts it (askLiberty: saved, the same dose as
	// Shift + New + encoder 8) and clears the flag.
	bool libertyTurned = false;
	void libertyTurnHere(int delta) {
		const float v = genLiberty + 0.01f * static_cast<float>(delta);
		genLiberty = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		libertyTurned = true;
	}
	void genPress(int st) {
		if (st < 0 || st >= GS_COUNT)
			return;
		genStyle = st;
		genSeed = genSeed * 1664525u + 1013904223u;
		keep("GEN %s", kGenNames[st]);
		int target = targetAsk >= 0 && targetAsk < GT_COUNT ? targetAsk : clampi(set.step(P_GENTARGET), 0, GT_COUNT - 1);  // (lot 0812F, scenes) the rack's target first
		targetAsk = -1;
		// (lot 0812C, charter Ultime § 1) an empty ÉPINE: the first GEN fills it
		// all, the pads and the sequence, whatever the TARGET (SEQ alone: silent)
		if (machineEmpty())
			target = GT_ALL;
		if (target != GT_SEQ) {
			genKit(kit, st, genSeed, &coreKey);
			genTogether(kit, st, genSeed, &coreKey, set.v[P_LIFE], set.step(P_SERIES));
			kitHeard(kit);
			cleanKit(kit);
			genInsert(ins.s, st, genSeed);
			genPadInsert(kit.inserts, kit, genSeed);
			engine.padRack.take(kit.inserts, sampleRate, false);
			anchor = kit;
			anchorSet = true;
		}
		if (target != GT_SOUNDS) {
			lineWrite(seq, st, genSeed, genSeedBack);
		}
		genSeedBack = false;
		genMatchStart(target != GT_SEQ);  // (lot 0812I, niveaux) then matched in level as it plays
		dirty = true;
		guide.say("GEN %.13s  Delete+New=back", kGenNames[st]);
	}
	/// (ergo) INIT (Delete + Browse): the pad chosen bare (epine::drySound), the locks of the
	/// steps that play it gone but pitch and level. One entry of Undo.
#ifdef PUSHRACK_APP
	void startAgain() {
		genBar.cancel();
		keepText("Start again");
		const float master = set.v[P_LEVEL];
		set.defaults();
		set.v[P_LEVEL] = master;
		queued = -1;
		seq.clear();
		startPads();
		genMatch.stop();
		insPut(core::InsertState());
		engine.padRack.take(kit.inserts, sampleRate, false);
		for (int r = 0; r < kRows; r++) microQ[r].st = early[r] = recSkip[r] = -1;
		if (sceneNow >= 0) keepInto(scene[sceneNow]);
		dirty = true;
	}
#endif
	void soundInit() {
		if (!kit.pad[sel].on) {
			guide.say("pad %d empty: a FAMILY first", sel + 1);
			return;
		}
		keepText("pad INIT");
		kit.inserts.clear(sel);
		kit.pad[sel] = drySound(kit.pad[sel]);
		engine.retune(sel, kit.pad[sel]);
		const int r = rowOf(sel), c = colOf(sel);
		for (int s = 0; s < kStepsMax; s++)
			if (seq.cell[r][s] == c + 1)
				seq.dryLocks(r, s);
		dirty = true;
		if (const int left = mod.initMods(modTable(), "", false))  // the machine's offsets: every pad's, left
			guide.say("INIT pad %d  %d MOD still on", sel + 1, left);
		else
			guide.say("INIT pad %d: %s bare", sel + 1, kFamNames[kit.pad[sel].fam]);
	}
	int heldPad() const {
		for (int p = 0; p < kPads; p++)
			if (padDownNow[p])
				return p;
		return -1;
	}
	void mutatePress(int pad = -1) {
		if (pad >= 0 && kit.pad[pad].lock) {  // (corr3) as DICE: nothing moved, nothing to undo
			guide.say("pad %d locked: Shift+pad", pad + 1);
			return;
		}
		genSeed = genSeed * 1664525u + 1013904223u;
		float amt = set.v[P_MUTAMT];
		if (pad >= 0 && padKept(kit.pad[pad])) {  // (lot 0812, A17) as DICE: a take is not mutated
			guide.say("pad %d: SAMPLE kept", pad + 1);
			return;
		}
		if (!anchorSet) {  // (lot 0812C, gestes, E3) no GEN yet: what played before the first MUTATE
			anchor = kit;
			anchorSet = true;
		}
		if (pad >= 0) {
			keep("MUTATE pad");
			mutWas = kit;
			Rng r(hash32(genSeed + 0x77u));
			mutateSound(kit.pad[pad], amt, r, &coreKey);
			mutatePadFilter(kit.pad[pad], pad, genStyle, amt, genSeed);  // (corrfiltres, M1)
			mutateLife(kit.pad[pad], pad, genStyle, amt, set.v[P_LIFE], genSeed);
			kitHeard(kit, &mutWas);
			engine.retune(pad, kit.pad[pad]);
			guide.say("MUTATE pad %d", pad + 1);
		}
		else {
			keep("MUTATE");
			mutWas = kit;
			mutateKit(kit, amt, genSeed, genStyle, &coreKey);
			for (int p = 0; p < kPads; p++)
				mutateLife(kit.pad[p], p, genStyle, amt, set.v[P_LIFE], genSeed);
			kitHeard(kit, &mutWas);
			guide.say("MUTATE  Delete+New=back");
		}
		// (corr rythme, C7) matched again as it plays, to the GEN's level (the
		// level heard after a GEN): 4 MUTATE drifted up to 4 LU. The anchor
		// (Delete + New = back) keeps its own trim.
		genMatchStart(false);
		if (genMatch.active) {  // (corr rythme, C7) the louder kit heard 0.6 s at the old trim: faster
			// a bar heard before it climbs (100 ms blocks), then up to a bar more (4 s at most)
			const int bar = static_cast<int>(std::ceil(2400.f / (bpm > 20.f ? bpm : 120.f)));  // 240 s / bpm in tenths
			if (std::isfinite(genLanded))  // the GEN's level, not kGenLufs
				genMatch.target = genLanded + 20.f * std::log10(genMatchMaster / 0.7f);
			genMatch.every = 1;
			genMatch.holdUp = bar < 38 ? bar : 38;
			genMatch.doneBlocks = levelmatch::Matcher::kBlocksMax;  // 4 s of sound
			mutMatchFast = true;
			mutGlideA = 1.f - std::exp(-1.f / (0.04f * sampleRate));
		}
		dirty = true;
	}
	void dicePress(int pad) {
		pad = clampi(pad, 0, kPads - 1);
		if (kit.pad[pad].lock) {
			guide.say("pad %d locked: Shift+pad", pad + 1);
			return;
		}
		genSeed = genSeed * 1664525u + 1013904223u;
		keep("DICE pad");
		dicePad(kit, pad, genStyle, genSeed, &coreKey);
		diceTogether(kit, pad, genStyle, genSeed, &coreKey, set.v[P_LIFE], set.step(P_SERIES));
		if (drawLaw > 0)
			padHeard(kit.pad[pad]);
		kit.pad[pad].clean = 1;
		sel = pad;
		guide.say("DICE pad %d: %s", pad + 1, kFamNames[kit.pad[pad].fam]);
		dirty = true;
	}
	// (lot 0812C, gestes, E4) New's GEN, MUTATE and DICE on the next bar line
	// while the clock runs (stopped: at once), as every machine; New blinks.
	core::GenBar genBar;
	int barTarget = -1;  // (corr3) the rack's target (GenTarget) of the GEN that waits, -1 = TARGET
	void genAsk(int st, int target = -1) {
		barTarget = target;
		if (genBar.ask(core::GenBar::GEN, st, running))
			guide.say("GEN %s on the bar", kGenNames[st < 0 || st >= GS_COUNT ? 0 : st]);
		else
			genBarLand(core::GenBar::GEN, st);
	}
	void mutateAsk(int pad = -1) {
		if (genBar.ask(core::GenBar::MUTATE, pad, running)) {
			if (pad >= 0)
				guide.say("MUTATE pad %d on the bar", pad + 1);
			else
				guide.say("MUTATE on the bar  Undo=cancel");
		}
		else
			mutatePress(pad);
	}
	void diceAsk(int pad) {
		if (genBar.ask(core::GenBar::DICE, pad, running))
			guide.say("DICE pad %d on the bar", pad + 1);
		else
			dicePress(pad);
	}
	void genBarLand(core::GenBar::Kind k, int a) {
		if (k == core::GenBar::GEN) {
			targetAsk = barTarget;
			genPress(a);
			targetAsk = -1;
		}
		else if (k == core::GenBar::MUTATE)
			mutatePress(a);
		else if (k == core::GenBar::DICE)
			dicePress(a);
	}
	void anchorPress() {
		genBar.cancel();  // (lot 0812C) a GEN waiting fell after the anchor
		if (!anchorSet) {
			guide.say("no GEN to come back to");
			return;
		}
		PadPool next = kit.inserts;
		for (int p = 0; p < kPads; ++p)
			if (!kit.pad[p].lock)
				next.clear(p);
		for (int p = 0; p < kPads; ++p)
			if (!kit.pad[p].lock && !next.put(p, anchor.inserts.get(p)))
				return padFull();
		keep("back to the GEN");
		kit.inserts = next;
		for (int p = 0; p < kPads; p++)
			if (!kit.pad[p].lock)
				kit.pad[p] = anchor.pad[p];
		genMatch.stop();  // (lot 0812I, niveaux) the GEN's level with it
		kit.trim = anchor.trim;
		guide.say("back to the last GEN");
		dirty = true;
	}

	// --- the pads ------------------------------------------------------------------------------
	void padDown(int row, int col, int velocity) {
		if (muteHeld) {  // (corr3) Mute held + a pad: its row cut or back
			keepText("mute row");
			set.v[P_MUTES] = static_cast<float>(set.step(P_MUTES) ^ (1 << row));
			dirty = true;
			guide.say("ROW %d %s", row + 1, (set.step(P_MUTES) >> row) & 1 ? "muted" : "plays");
			return;
		}
		if (newHeld && (row == 0 || (row == 2 && genPager.styleAtRow3(col, GS_COUNT) >= 0))) {  // (lot 1212 styles) row 3: the page after
			newUsed = true;
			int st = row == 2 ? genPager.styleAtRow3(col, GS_COUNT) : genPager.styleAt(col, GS_COUNT);
			if (st >= 0)
				genAsk(st);  // (lot 0812C, gestes, E4) on the bar
			return;
		}
		if (cvPage() && row == core::kModPadRow) {
			modPadDown(col);
			return;
		}
		if (seqView) {
			seqPadDown(row, col);
			return;
		}
		int pad = padOf(row, col);
		padDownNow[pad] = true;
		if (shift) {
			keepText("lock");
			kit.pad[pad].lock = !kit.pad[pad].lock;
			sel = pad;
			guide.say("pad %d %s", pad + 1, kit.pad[pad].lock ? "LOCKED" : "unlocked");
			return;
		}
		if (deleteHeld) {
			keepText("pad emptied");
			kit.inserts.clear(pad);
			kit.pad[pad] = Sound();
			sel = pad;
			guide.say("pad %d emptied", pad + 1);
			return;
		}
		if (duplicateHeld) {
			if (dupFrom < 0) {
				dupFrom = pad;
				guide.say("pad %d: tap where to copy", pad + 1);
			}
			else if (dupFrom != pad) {
				const auto a = kit.inserts.get(dupFrom);
				if (a.fx && !kit.inserts.room(pad))
					return padFull();
				keepText("pad copied");
				kit.inserts.put(pad, a);
				bool lk = kit.pad[pad].lock;
				kit.pad[pad] = kit.pad[dupFrom];
				kit.pad[pad].lock = lk;
				guide.say("pad %d > pad %d", dupFrom + 1, pad + 1);
				sel = pad;
				dupFrom = -1;
			}
			return;
		}
		tapPad(pad, velocity / 127.f);
	}
	/// Pad `pad` chosen and played: a tap with nothing held, and (corr3) a click on the panel
	/// (in Clip too, where a tap of the Push writes a step).
	void tapPad(int pad, float vel) {
		const int col = colOf(pad);
		sel = pad;
		penCol[rowOf(pad)] = col;
		const Sound& s = kit.pad[pad];
		if (!s.on) {
			guide.say("empty: Shift+New=GEN");
			return;
		}
		play(pad, vel);
		char n[12];
		knobText(K_PITCH, s.k[K_PITCH], n, sizeof(n));
		guide.say("%.10s %d  %.10s%.10s", kFamNames[s.fam], col + 1, n, s.lock ? " LOCK" : "");
	}
	/// (corr3) A click on step `st` of row `r` on the panel: written with the row's pad, or cleared.
	void panelStep(int r, int st) {
		if (r < 0 || r >= kRows || st < 0 || st >= seq.steps())
			return;
		const bool full = seq.cell[r][st] != 0;
		keepText(full ? "step cleared" : "step");
		clearStep(r, st);
		if (!full) {
			seq.cell[r][st] = static_cast<int8_t>((rowOf(sel) == r ? colOf(sel) : penCol[r]) + 1);
			seq.vel[r][st] = 100;
		}
		guide.say("row %d step %d %s", r + 1, st + 1, full ? "off" : "on");
	}
	void padUp(int row, int col) {
		if (seqView) {
			if (stepHeldRow == row && stepHeldStep % 8 == col) {  // (lot2012 epine64) the finger's pad, whatever the page now
				if (stepWasFull && !stepTurned) {
					keepText("step cleared");
					clearStep(row, stepHeldStep);  // (corr3) its COND, PROB and RATCH too
					guide.say("row %d step %d off", row + 1, stepHeldStep + 1);
				}
				stepHeldRow = stepHeldStep = -1;
				undo.endGesture(-1);
			}
			return;
		}
		padDownNow[padOf(row, col)] = false;
		engine.pressure(padOf(row, col), 0.f);
	}
	void padPressure(int row, int col, int value) {
		if (seqView)
			return;
		engine.pressure(padOf(row, col), value / 127.f);
	}
	// The sequence view (Clip).
	void seqPadDown(int row, int col) {
		int step = viewPage() * 8 + col;
		int8_t& c = seq.cell[row][step];
		if (deleteHeld) {
			keepText("step cleared");
			clearStep(row, step);  // (corr3) its COND, PROB and RATCH too
			guide.say("row %d step %d cleared", row + 1, step + 1);  // (uifin)
			return;
		}
		if (duplicateHeld) {  // (uifin) Duplicate + step + step = copy (all it carries), as FORET; in its row
			if (dupStep < 0 || dupStepRow != row) {
				dupStep = step;
				dupStepRow = row;
				guide.say("COPY STEP %d: tap in row %d", step + 1, row + 1);
			}
			else if (step != dupStep) {
				keepText("step copied");
				if (seq.copyStep(row, step, seq, dupStep))
					guide.say("STEP %d COPIED TO %d", dupStep + 1, step + 1);
				else
					guide.say("STEP %d > %d, no room for locks", dupStep + 1, step + 1);
			}
			return;
		}
		stepHeldRow = row;
		stepHeldStep = step;
		stepTurned = false;
		stepWasFull = c != 0 && !shift;
		if (stepWasFull)  // a full step: cleared at its release, unless an encoder edited it meanwhile
			return;
		int pc = rowOf(sel) == row ? colOf(sel) : penCol[row];
		keepText("step");
		clearStep(row, step);  // (corr3) a new step: always, one hit, on time, no condition, no lock
		c = static_cast<int8_t>(pc + 1);
		seq.vel[row][step] = static_cast<uint8_t>(shift ? 60 : 100);
		const Sound& s = kit.pad[padOf(row, pc)];
		guide.say("step %d: %s %d%s", step + 1, s.on ? kFamNames[s.fam] : "empty", pc + 1, shift ? " soft" : "");
	}
	void stepTurn(int enc, int delta) {
		int r = stepHeldRow, st = stepHeldStep;
		if (r < 0 || st < 0 || delta == 0)
			return;
		keepGesture(4100 + enc, "step");
		stepTurned = true;
		int8_t& c = seq.cell[r][st];
		if (enc == 0) {
			c = static_cast<int8_t>(clampi(c + (delta > 0 ? 1 : -1), 1, kCols));
			guide.say("step %d: pad %d", st + 1, c);
		}
		else if (enc == 1) {
			if (!c)
				c = static_cast<int8_t>(penCol[r] + 1);
			seq.vel[r][st] = static_cast<uint8_t>(clampi(seq.vel[r][st] + delta * 4, 1, 127));
			guide.say("step %d: vel %d", st + 1, seq.vel[r][st]);
		}
		else if (enc == core::SA_COND) {  // (lot 0812F, glisse) encoder 5 = COND, FORET's list
			seq.cond[r][st] = static_cast<uint8_t>(clampi(seq.cond[r][st] + (delta > 0 ? 1 : -1), 0, core::kTrigConds - 1));
			guide.say("step %d: COND %s", st + 1, core::trigCondName(seq.cond[r][st]));
		}
		else if (enc == core::SA_PROB) {  // (lot2012 recolte2) encoder 4 = PROB, by 5 % (Shift: 1 %), FORET's
			int pr = clampi(100 - seq.drop[r][st] + (delta > 0 ? 1 : -1) * (shift ? 1 : 5), 0, 100);
			seq.drop[r][st] = static_cast<uint8_t>(100 - pr);
			guide.say("step %d: PROB %d%%", st + 1, pr);
		}
		else if (enc == core::SA_RATCH) {  // (lot2012 recolte2) encoder 7 = RATCH x1..x8, FORET's
			seq.ratch[r][st] = static_cast<uint8_t>(clampi(seq.ratch[r][st] + (delta > 0 ? 1 : -1), 0, kRatchMax - 1));
			guide.say("step %d: RATCH x%d", st + 1, seq.ratch[r][st] + 1);
		}
		else if (enc == core::SA_MICRO) {  // (lot2012 restes3) encoder 6 = MICRO, 1/24 of a step a click (Shift: 1/240), GRAINE's
			seq.micro[r][st] = static_cast<int8_t>(clampi(seq.micro[r][st] + (delta > 0 ? 1 : -1) * (shift ? 1 : kMicroPerSix / 24), -kMicroMax, kMicroMax));
			char buf[16];
			microText(seq.micro[r][st], buf, sizeof(buf));
			guide.say("step %d: MICRO %s", st + 1, buf);
		}
	}
	/// (lot2012 restes3) MICRO as FORET says it: in 1/24 of a step.
	static void microText(int m, char* out, size_t n) {
		if (m % (kMicroPerSix / 24) == 0)
			std::snprintf(out, n, "%+d/24", m / (kMicroPerSix / 24));
		else
			std::snprintf(out, n, "%+.1f/24", m / static_cast<double>(kMicroPerSix / 24));
	}
	/// (lot2012 restes3) A step held + a knob of a SON tab turned: that knob locked on the
	/// step, for the pad it plays (six at most, GRAINE's; the seventh replaces the oldest).
	void lockTurn(int k, int delta) {
		int r = stepHeldRow, st = stepHeldStep;
		if (r < 0 || st < 0 || k < 0 || k >= K_COUNT || delta == 0 || !seq.cell[r][st])
			return;
		keepGesture(4200 + k, "lock");
		stepTurned = true;
		const Sound& pad = kit.pad[padOf(r, clampi(seq.cell[r][st] - 1, 0, kCols - 1))];
		const int i = seq.lockSlot(r, st, k, pad.k[k]);
		if (i < 0) {  // (lot2012 epine64) the pool of locked steps is full
			guide.say("LOCKS: %d steps locked, the most", kLockPool);
			return;
		}
		const KnobDef& d = knob(k);
		float v = padPlayed(k, pad.k[k], seq.lockV(r, st, i));
		if (d.unit == U_ST)
			v += static_cast<float>(delta) * (shift ? 0.1f : 0.5f);
		else
			v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (shift ? 0.1f : 1.f);
		seq.setLockV(r, st, i, core::nativeStore(pad.k[k], v, d.min, d.max));
		char buf[16];
		padKnobText(pad, k, clampKnob(k, v), buf, sizeof(buf));
		core::offsetColumn(buf, sizeof(buf), core::nativeMark(seq.lockV(r, st, i)));
		guide.say("step %d LOCK %s %s", st + 1, d.shortName, buf);
	}

	// --- MOD: CV IN / CV OUT (the jacks' pages) ---------------------------------------------
	void modEncoder(int i, int delta) {
		const core::ModTable& t = modTable();
		char msg[48];
		if (devPage == DP_CVIN) {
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
	void modPadDown(int col) {
		int slot = core::modPadSlot(col, devPage == DP_CVOUT);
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
	void takeJackAsk() {
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		if (slot < core::kModSlots || mod.gestureKeep())
			keep("MOD jack%.0d", 0);
		mod.applyAsk(slot, index, modTable());
	}

	// --- events ------------------------------------------------------------------------------
	/// (lot 0412) An encoder of LAYER B turned.
	void layerTurn(int c, int delta) {
		if (delta == 0)
			return;
		Sound& s = kit.pad[sel];
		keepGesture(2200 + 16 * sel + c, kLayerNames[c]);
		float v = layerValue(s, c), lo, hi;
		layerRange(c, lo, hi);
		if (c == LC_FAM)
			v += delta > 0 ? 1.f : -1.f;
		else if (c == LC_TRANS)
			v += static_cast<float>(delta) * (shift ? 0.5f : 1.f);
		else
			v += (hi - lo) * 0.02f * static_cast<float>(delta) * (shift ? 0.1f : 1.f);
		layerSet(s, c, v, sel);
		engine.retune(sel, s);
		char buf[16];
		layerText(s, c, buf, sizeof(buf));
		guide.say("pad %d %s %s", sel + 1, kLayerNames[c], buf);
	}
	/// (corrjeu) Step (r, s) emptied, with all it carries.
	void clearStep(int r, int s) {
		seq.cell[r][s] = 0;
		seq.vel[r][s] = seq.cond[r][s] = seq.drop[r][s] = seq.ratch[r][s] = 0;
		seq.clearExtras(r, s);
	}
	/// (corrjeu) The Euclid of the row of the pad chosen (as LIANE's): its hits, and the first one.
	int euclidCount(int& first) const {
		const int r = rowOf(sel);
		int n = 0;
		first = -1;
		for (int k = 0; k < seq.steps(); k++)
			if (seq.cell[r][k]) {
				n++;
				first = first < 0 ? k : first;
			}
		return n;
	}
	/// Pulses: one hit more or less, all spread over the sequence from the first one; a step
	/// that stays a hit keeps all it holds, a new one plays the pad chosen. Rotate: the row's
	/// steps turned by one, with what they hold. One entry of Undo a run.
	void euclidTurn(bool rotate, int delta) {
		int first = -1;
		const int n = euclidCount(first);
		keepGesture(4600 + (rotate ? kRows : 0) + rowOf(sel), rotate ? "Rotate" : "Pulses");
		if (rotate)
			rowRotate(delta);
		else
			euclidTo(n + (delta > 0 ? 1 : -1));
	}
	void rowRotate(int delta) {
		const int r = rowOf(sel), len = seq.steps();
		int first = -1;
		auto turn = [&](auto* a) {
			if (delta > 0)
				std::rotate(a, a + len - 1, a + len);
			else
				std::rotate(a, a + 1, a + len);
		};
		turn(seq.cell[r]);
		turn(seq.vel[r]);
		turn(seq.cond[r]);
		turn(seq.drop[r]);
		turn(seq.ratch[r]);
		turn(seq.micro[r]);
		turn(seq.lockAt[r]);
		guide.say("ROW %d ROTATE: hit 1 on %d", r + 1, euclidCount(first) ? first + 1 : 0);
	}
	int rotDial = 0, rotRow = -1;  // (corr3) the panel's Rotate: what it turned the row of the pad chosen by
	void euclidTo(int to) {
		const int r = rowOf(sel), len = seq.steps();
		int first = -1;
		euclidCount(first);
		to = clampi(to, 0, len);
		const uint8_t vel = first < 0 ? static_cast<uint8_t>(100) : seq.vel[r][first];
		const int from = first < 0 ? 0 : first;
		for (int k = 0; k < len; k++) {
			const bool hit = to > 0 && (((k - from + len) % len) * to) % len < to;
			if (hit && !seq.cell[r][k]) {
				clearStep(r, k);
				seq.cell[r][k] = static_cast<int8_t>(colOf(sel) + 1);
				seq.vel[r][k] = vel;
			}
			else if (!hit)
				clearStep(r, k);
		}
		guide.say("ROW %d PULSES %d/%d", r + 1, to, len);
	}
	LifeCursor life;  // (lot 16) the line, the point, the steps under the hand
	/// (lot 16) An encoder of DRAWN, MOVER 1 / 2, PAD FX turned.
	void lifeTurn(int c, int delta) {
		Sound& s = kit.pad[sel];
		if (!s.on) {
			guide.say("pad %d: empty", sel + 1);
			return;
		}
		const int mc = c >= LF_MOVE && c < LF_FX ? (c - LF_MOVE) % MC_COUNT : -1;
		if (c == LF_POINT && shift) {  // one more after this one, or this one away
			Drawn& d = s.draw[life.line];
			const int pt = clampi(life.pt, 0, d.n - 1);
			keepText(delta > 0 ? "point added" : "point removed");
			bool done = false;
			if (delta > 0) {
				const int a = pt < d.n - 1 ? pt : pt - 1, x = (d.x[a] + d.x[a + 1]) / 2;
				const int at = d.add(x, static_cast<int>(std::lround(100.f * d.at(static_cast<float>(x) / 255.f))));
				if ((done = at > 0))
					life.pt = at;
			}
			else if ((done = d.remove(pt)))
				life.pt = pt - 1;
			engine.retune(sel, s);
			guide.say(done ? "%s LINE: %d points" : delta > 0 ? "%s LINE: %d points, no room" : "%s LINE: %d points, an end stays", kDrawNames[life.line], d.n);
			return;
		}
		float lo, hi;
		lifeRange(c, lo, hi);
		const bool wide = hi - lo > 60.f;
		const int was = lifeValue(s, life, c);
		if (c != LF_LINE && c != LF_POINT && mc != MC_STEP)
			keepGesture(6000 + LF_COUNT * sel + c, lifeName(c));
		epine::lifeSet(s, life, c, was + delta * (wide && !shift ? (c == LF_TIME ? 8 : 5) : 1));
		engine.retune(sel, s);
		char t[16];
		lifeText(s, life, c, lifeValue(s, life, c), t, sizeof(t));
		if (c == LF_POINT)
			guide.say("POINT %s  Shift+turn: add, remove", t);
		else if (lifeDead(s, c))
			guide.say("MOVER %d: turn Wave to STEPS first", (c - LF_MOVE) / MC_COUNT + 1);
		else
			guide.say("pad %d %s %s", sel + 1, lifeName(c), t);
	}
	void specialTurn(int code, int delta) {
		if (code >= X_LIFE && code < X_LIFE + LF_COUNT) {
			lifeTurn(code - X_LIFE, delta);
			return;
		}
		if (code >= X_FILE && code < X_FILE + FC_COUNT) {
			fileTurn(code - X_FILE, delta);
			return;
		}
		switch (code) {
			case X_PULSES:
			case X_ROTATE: euclidTurn(code == X_ROTATE, delta); break;
			case X_AUTOSTORE:
				keepGesture(4500, "AUTO STORE");  // (jeu, 25/12) these four: one Undo a turn, it was one a detent
				autoStore = delta > 0;
				guide.say("AUTO STORE %s", autoStore ? "on: left = kept" : "off");
				break;
			case X_REC:
				rec = delta > 0;
				guide.say("REC %s", rec ? "ON: taps written" : "off");
				break;
			case X_FAMILY: {
				keepGesture(2100, "family");
				int f = core::families::turn(kFamTable.list(), clampi(kit.pad[sel].fam, 0, F_COUNT - 1), delta, shift);  // (familles) by groups, Shift = the next one
				setFamily(f);
				guide.say("pad %d %s: %s", sel + 1, kFamTable.list().name(f), kFamNames[f]);
				break;
			}
			case X_LOCK:
				keepGesture(4504 + sel, "lock");
				kit.pad[sel].lock = delta > 0;
				guide.say("pad %d %s", sel + 1, kit.pad[sel].lock ? "LOCKED" : "unlocked");
				break;
			case X_STYLE:
				genStyle = core::families::styleTurn(kGenNames, genStyle, delta, shift);  // (familles)
				guide.say("%s: %.8s  Shift+New=GEN", core::families::styleFamily(kGenNames[genStyle]), kGenNames[genStyle]);
				break;
			case X_FMODEL: {  // (lot2012 filtres3) the pad's filter MODEL: TONE its cutoff, RESO its resonance
				Sound& s = kit.pad[sel];
				if (!s.on) {
					guide.say("pad %d: empty", sel + 1);
					break;
				}
				keepGesture(4300 + sel, "filter model");
				s.model = static_cast<uint8_t>(core::ownFilterTurn(s.model, delta, shift));  // (familles)
				engine.retune(sel, s);
				guide.say("pad %d FILTER %s", sel + 1, s.model ? core::ownFilterName(s.model) : "ORIG");
				break;
			}
			case X_FENV: {  // (corrfiltres) the strike's level on the filter's cutoff
				Sound& s = kit.pad[sel];
				if (!s.on) {
					guide.say("pad %d: empty", sel + 1);
					break;
				}
				keepGesture(4400 + sel, "filter env");
				s.fenv = clampFenv(std::round((s.fenv + static_cast<float>(delta) * (shift ? 0.01f : 0.05f)) * 100.f) * 0.01f);
				engine.retune(sel, s);
				guide.say("pad %d FILTER ENV %+d%%", sel + 1, static_cast<int>(std::lround(s.fenv * 100.f)));
				break;
			}
			case X_BURST + BU_N: case X_BURST + BU_GAP: case X_BURST + BU_CLIMB: case X_BURST + BU_ACCEL: {
				Sound& s = kit.pad[sel];
				if (!s.on) {
					guide.say("pad %d: empty", sel + 1);
					break;
				}
				const int b = code - X_BURST;
				keepGesture(4700 + 4 * sel + b, "burst");
				int to = burstGet(s.burst, b) + delta * (b == BU_ACCEL && !shift ? 5 : 1);
				if (b == BU_N && (to == 1 || to == -1))  // off, then two hits
					to = s.burst.n == 0 ? 2 * delta : 0;
				burstSet(s.burst, b, to);
				engine.retune(sel, s);
				char t[16];
				burstText(s.burst, b, t, sizeof(t));
				guide.say(b != BU_N && s.burst.n == 0 ? "pad %d %s %s: turn Burst" : "pad %d %s %s", sel + 1, kBurstNames[b], t);
				break;
			}
			case X_LIBERTE:  // (corr2 surface, S8) turned here (was only a hint)
				libertyTurnHere(delta);
				if (genStyle == GS_FREE && genLiberty < core::kFreeFloor)  // (lot2012 retourA) FREE: the dose a GEN plays
					guide.say("FREEDOM %d%%  FREE plays %d%%", static_cast<int>(std::lround(genLiberty * 100.f)), static_cast<int>(std::lround(core::kFreeFloor * 100.f)));
				else
					guide.say("FREEDOM %d%%  next GEN", static_cast<int>(std::lround(genLiberty * 100.f)));
				break;
			case X_SMPSRC:
				keepGesture(4501, "source");
				smpSource = clampi(smpSource + (delta > 0 ? 1 : -1), 0, kSmpSources - 1);
				guide.say("SOURCE %s", smpSource ? kSmpSourceNames[smpSource] : (smpAuto >= 0 ? "AUTO: last played" : "AUTO: none yet"));
				break;
			case X_SMPLEN:
				keepGesture(4502, "sample length");
				smpLen = std::fmin(kSmpMaxSec, std::fmax(1.f, smpLen + (delta > 0 ? 0.25f : -0.25f)));
				guide.say("SAMPLE LEN %.2fs  pad+Record", static_cast<double>(smpLen));
				break;
			default:
				if (code >= X_LAYER && code <= X_LAST)
					layerTurn(code - X_LAYER, delta);
				break;
		}
	}
	void onEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, shift);
		switch (e.type) {
			case T::PadDown: padDown(e.row, e.col, e.value); break;
			case T::PadUp: padUp(e.row, e.col); break;
			case T::PadPressure: padPressure(e.row, e.col, e.value); break;
			case T::LowerButton:
				if (e.down) {
					tabPress(e.index);
					guide.flash = core::Guide::Flash::None;
				}
				break;
			case T::SceneButton: {
				const int b = static_cast<int>(e.index);
				if (b >= push::kSceneButtons)
					break;
				int s = session::buttonPattern(b);
				if (!e.down)
					for (int j = 0; j < kScenes; j++)
						if (sceneDown[j] && session::rowOfScene(j) == b)
							s = j;
				sceneButton(s, e.down);
				break;
			}
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					break;
				if (heldScene() >= 0) {
					heldSceneTurn(heldScene(), i, e.delta);
					break;
				}
				if (seqView && stepHeldRow >= 0) {
					int lk = devPage > 0 ? encoderKnob(i) : -1;  // (lot2012 restes3) a SON tab up: the knob locked on the step
					if (lk >= 0)
						lockTurn(lk, e.delta);
					else
						stepTurn(i, e.delta);
					break;
				}
				if (devPage == DP_CHAIN) {
					chainTurn(i, e.delta);
					break;
				}
				if (cvPage()) {
					modEncoder(i, e.delta);
					break;
				}
				int code = devPage > 0 && devPage < DP_COUNT ? kPageSlots[devPage][i] : -1;
				if (code >= X_SH && code < X_SH + core::shape::SH_COUNT) {
					const int j = code - X_SH;
					const auto& d = core::shape::kDefs[j];
					const float step = d.steps ? 1.f : (d.max - d.min) * (shift ? 0.001f : 0.01f);
					keepGesture(12000 + sel * core::shape::SH_COUNT + j, d.name);
					editorSet(kEditShape + j, kit.pad[sel].shape.v[j] + step * e.delta);
					char word[32];
					core::shape::text(j, kit.pad[sel].shape.v[j], word, sizeof(word));
					guide.say("Pad %d  %s %s", sel + 1, d.name, word);
					break;
				}
				if ((code >= X_FAMILY && code <= X_LIBERTE) || code == X_FMODEL || code == X_PULSES || code == X_ROTATE || code == X_FENV || (code >= X_BURST && code < X_BURST + BU_COUNT) || (code >= X_LIFE && code < X_LIFE + LF_COUNT) || (code >= X_FILE && code < X_FILE + FC_COUNT)) {  // (lot2012 filtres3) + MODEL; (corrfiltres) ENV; (lot 16) Life.hpp
					specialTurn(code, e.delta);
					break;
				}
				if (const int j = encoderIns(i); j >= 0) {  // (29/12)
					insertTurn(j, e.delta);
					break;
				}
				int k = encoderKnob(i);
				if (k >= 0) {
					if (devPage > 0 && liveSet.learning >= 0 && liveLearn(knobModRef(sel, k)))  // (corrmod)
						break;
					if (modLearn(knobModRef(sel, k)))
						break;
					keepGesture(knobGesture(sel, k), knob(k).shortName);
					turnKnob(k, e.delta, shift);
					sayKnob(k);
					break;
				}
				int id = encoderParam(i);
				if (id < 0)
					break;
				if (devPage > 0 && liveSet.learning >= 0 && liveLearn(id))
					break;
				if (modLearn(id))
					break;
				if (id >= P_COUNT) {  // (corrmod) LIVE: a pad's knob
					liveEncoder(i, e.delta, shift);
					break;
				}
				keepGesture(1000 + id, param(id).shortName);
				turn(id, e.delta, shift);
				sayValue(id);
				break;
			}
			case T::EncoderTouch: {
				int i = static_cast<int>(e.encoder);
				if (i < push::kEncoders) {
					liveTouch(i, e.down);
					touched = e.down ? i : (touched == i ? -1 : touched);
					if (!e.down)
						undo.endGesture(-1);
				}
				break;
			}
			case T::StripTouch: stripTouched = e.down; break;
			case T::Strip:
				if (stripTouched && !core::stripAtRest(e.strip)) {  // (corrjeu) the finger leaving is no gesture: ENERGY stays
					set.v[P_ENERGY] = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
					dirty = true;
				}
				break;
			case T::Button: button(e.button, e.down); break;
			default: break;
		}
	}
	void sayValue(int id) {
		char buf[24];
		valueText(id, set.v[id], buf, sizeof(buf));
		guide.say("%s %s", param(id).shortName, buf);
	}
	void sayKnob(int k) {
		char buf[16];
		padKnobText(kit.pad[sel], k, kit.pad[sel].k[k], buf, sizeof(buf));
		guide.say("pad %d %.9s %.9s%.9s", sel + 1, padKnobName(kit.pad[sel], k), buf, kit.pad[sel].on ? "" : " (empty)");
	}
	void button(push::Button b, bool down) {
		using B = push::Button;
		switch (b) {
			case B::Shift: shift = down; break;
			case B::Delete: deleteHeld = down; break;
			case B::FixedLength: fixedHeld = down; break;  // (lot 0812F) + New = FREEZE
			case B::Double:  // (lot2012 epine64) DOUBLE the sequence, FORET's Double: 16 > 32 > 64
				if (down)
					doubleSeq();
				break;
			case B::Accent: accentHeld = down; break;      // (lot 0812F) Shift + Accent held = FILL
			case B::Mute: muteHeld = down; break;          // (corr3) + a pad = its row cut
			case B::Duplicate:
				duplicateHeld = down;
				if (!down)
					dupFrom = dupStep = -1;
				break;
			case B::New:
				if (down) {
					if (fixedHeld && !deleteHeld && !shift) {  // (lot 0812F, glisse, G7) Fixed Length + New = FREEZE
						freezeDice();
						newHeld = false;
						break;
					}
					if (deleteHeld) {  // Delete + New = back to the last GEN (lot 0812C, gestes, E3: it was an Undo; as Session's)
						anchorPress();
						newHeld = false;
						break;
					}
					newHeld = true;
					newUsed = false;
					genPager.reset();
					guide.say("New: up=MUTATE row1=GEN <>=page");
				}
				else if (newHeld) {
					newHeld = false;
					if (!newUsed) {
						int hp = heldPad();
						if (hp >= 0) {  // (lot 0812C, gestes, E4) on the bar
							if (shift)
								diceAsk(hp);
							else
								mutateAsk(hp);
						}
						else if (shift)
							genAsk(genStyle);
						else
							mutateAsk();
					}
				}
				break;
			default:
				if (!down)
					break;
				if (newHeld && (b == B::Left || b == B::Right)) {
					newUsed = true;
					genPager.turn(b == B::Right ? 1 : -1, GS_COUNT);
					char msg[40];
					genPager.say(msg, sizeof(msg), GS_COUNT, [](int i) { return kGenNames[i]; });
					guide.say("%s", msg);
					break;
				}
				switch (b) {
					case B::Note:
						seqViewTo(false);
						devicePage(0);
						break;
					case B::Clip:
						seqViewTo(!seqView);
						devicePage(0);
						guide.say(seqView ? "SEQUENCE  <>=page  FL+<>=LEN" : "PADS");
						break;
					case B::Undo: undoPress(shift); break;
					case B::Record: {  // (lot 0412) a pad held + Record = a take of the source; alone = REC
						int hp = heldPad();
						if (hp >= 0)
							samplePad(hp);
						else {
							rec = !rec;
							guide.say("REC %s", rec ? "ON  pad+Record=SAMPLE" : "off  pad+Record=SAMPLE");
						}
						break;
					}
					case B::Left:
					case B::Right:
						if (seqView) {
							// (lot2012 epine64) FORET's arrows in Clip: Fixed Length + arrow = LEN - / +
							// (Shift: by 16), Shift + arrow = the page follows the play, an arrow = a page.
							const int dir = b == B::Right ? 1 : -1;
							if (fixedHeld)
								lengthTurn(dir * (shift ? 16 : 1));
							else if (shift) {
								pageFollow = true;
								guide.say("PAGE: follows the playhead");
							}
							else {
								seqPage = clampi(viewPage() + dir, 0, seqPages() - 1);  // (lot2012 mesure2) 3 pages for 24 steps
								pageFollow = false;
								guide.say("PAGE %d/%d: steps %d-%d", seqPage + 1, seqPages(), seqPage * 8 + 1, seqPage * 8 + 8);
							}
						}
						else {
							sel = clampi(sel + (b == B::Right ? 1 : -1), 0, kPads - 1);
							guide.say("pad %d", sel + 1);
						}
						break;
					case B::In:  // (corr surface, B20 / T12) In / Out choose the pad, as the element on every machine
					case B::Out:
						sel = clampi(sel + (b == B::Out ? 1 : -1), 0, kPads - 1);
						guide.say("pad %d", sel + 1);
						break;
					default: break;
				}
				break;
		}
	}
	void releaseAll() {
		shift = deleteHeld = duplicateHeld = muteHeld = false;
		dupFrom = dupStep = -1;
		touched = -1;
		newHeld = false;
		liveSet.learning = -1;
		liveSet.untouch();
		for (bool& d : sceneDown)
			d = false;
		for (bool& d : padDownNow)
			d = false;
		stepHeldRow = stepHeldStep = -1;
		stripTouched = false;
		guide.release();
	}
	void rackEnergy(float offset) { rackOffset = offset < -1.f ? -1.f : (offset > 1.f ? 1.f : offset); }

	// --- Browse: the styles of GEN as starts, then the patterns ---------------------------------
	int browseCount() const { return GS_COUNT + kScenes; }
	int browseCurrent() const { return sceneNow >= 0 ? GS_COUNT + sceneNow : -1; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const {
		if (index < GS_COUNT) {
			std::snprintf(id, idSize, "G%d", index + 1);
			std::snprintf(name, nameSize, "%s", kGenNames[index]);
		}
		else {
			int s = index - GS_COUNT;
			std::snprintf(id, idSize, "%s", session::sceneTag(s));
			std::snprintf(name, nameSize, "%s", scene[s].used ? scene[s].name : "empty");
		}
	}
	void browsePageName(int page, char* out, size_t size) const {
		const int genPages = (GS_COUNT + 7) / 8;
		if (page < genPages)
			std::snprintf(out, size, "GEN %d/%d: a style, a new seed", page + 1, genPages);
		else
			std::snprintf(out, size, "%s", "the patterns A1-D8");
	}
	void browseLoad(int index) {
		if (index < GS_COUNT)
			genPress(index);
		else
			askScene(index - GS_COUNT, true);
	}

	// --- the bank (User) ---------------------------------------------------------------------
	/// (corr3) The pads of `k` that play a take (`emptyOnly`: one that is not in this session): a
	/// bank keeps their knobs, not the sound taken.
	int takePads(const Kit& k, bool emptyOnly) const {
		int n = 0;
		for (const Sound& s : k.pad)
			if (s.on && s.fam == F_SAMPLE)
				n += s.slot < kSmpSlots && (!emptyOnly || engine.sampler.slot[s.slot].len <= 0);  // (lot 16) a file: the bank has its path
		return n;
	}
	void userCapture() {
		userSnap.set = set;
		userSnap.kit = kit;
		userSnap.ins = ins.s;
		std::snprintf(userName, sizeof(userName), "%s", sceneNow >= 0 ? scene[sceneNow].name : kGenNames[clampi(genStyle, 0, GS_COUNT - 1)]);
	}
	void userApply() {
		keep("user kit loaded");
		float e = set.v[P_ENERGY];
		set = userIn.set;
		set.v[P_ENERGY] = e;
		kit = userIn.kit;
		engine.padRack.take(kit.inserts, sampleRate, true);
		insPut(userIn.ins);  // (29/12) an entry of before: none
		genMatch.stop();  // (lot 0812I, niveaux)
		sceneNow = -1;
		dirty = true;
		guide.say("USER kit: hold empty = keep");
	}

	// --- the LIVE page -----------------------------------------------------------------------
	bool livePage() const { return devPage == 0; }
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		return m ? m->ref : -1;
	}
	void liveOwnName(int i, char* out, size_t size) const {
		if (i < push::kEncoders)
			std::snprintf(out, size, "%s", knob(i).shortName);
		else if (size)
			out[0] = 0;
	}
	void liveEncoder(int i, int delta, bool fine) {
		int id = liveParam(i);
		if (id >= 0 && id < P_COUNT) {
			keepGesture(1000 + id, param(id).shortName);
			turn(id, delta, fine);
			return;
		}
		if (insRef(id)) {  // (29/12)
			insertRefTurn(id, delta, fine);
			return;
		}
		int pad, k;
		if (knobModOf(id, pad, k)) {  // (corrmod)
			keepGesture(knobGesture(pad, k), knob(k).shortName);
			const int was = sel;
			sel = pad;
			turnKnob(k, delta, fine);
			sel = was;
			dirty = true;
			return;
		}
		if (i < push::kEncoders) {
			keepGesture(2000 + 16 * sel + i, knob(i).shortName);
			turnKnob(i, delta, fine);
		}
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		int id = liveParam(i);
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i))
			core::Live::nameOf(*m, name, ns);
		else if (i < push::kEncoders)
			liveOwnName(i, name, ns);
		else
			std::snprintf(name, ns, "--");
		if (id >= 0 && id < P_COUNT)
			valueText(id, set.v[id], value, vs);
		else if (insRef(id)) {  // (29/12)
			int fx = core::IFX_NONE, k = -1;
			if (insPlace(id) < 0)
				std::snprintf(value, vs, "--");
			else if (id == kInsDose)
				std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(ins.s.mix * 100.f)));
			else if (core::insertModAt(id - kInsRefBase, fx, k))
				core::insertValueText(fx, k, ins.s.p[fx][k], value, vs);
		}
		else if (int pad, k; knobModOf(id, pad, k))  // (corrmod)
			padKnobText(kit.pad[pad], k, kit.pad[pad].k[k], value, vs);
		else if (i < push::kEncoders)
			knobText(i, kit.pad[sel].k[i], value, vs);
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
		char msg[48], own[16];
		if (liveSet.assigned(i)) {
			keepText("LIVE back");
			liveSet.reset(i);
		}
		liveOwnName(i, own, sizeof(own));
		liveSet.assignedText(i, modTable(), own, msg, sizeof(msg));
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
	/// (corrmod) MOD held, or a jack's LEARN: the setting `ref` takes the link, its value does not move.
	bool modLearn(int ref) {
		if (mod.learning < 0 || !mod.learnWants(modTable(), ref))
			return false;
		if (!mod.gesture())
			keepText("MOD jack");
		else if (mod.gestureKeep())
			keepText("MOD routes");
		mod.learnTurn(modTable(), ref);
		char msg[48];
		mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
		guide.say("%s", msg);
		return true;
	}
	bool liveLearn(int ref) {
		if (ref < 0 || !liveSet.learnWants(modTable(), ref))
			return false;
		char msg[48];
		keepText("LIVE");
		liveSet.learnTurn(modTable(), ref);
		liveSet.assignedText(liveSet.lastLearned, modTable(), "", msg, sizeof(msg));
		guide.say("%s", msg);
		return true;
	}
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		keepText("LIVE");
		liveSet.applyAsk(s, index, modTable());
		char msg[48], own[16];
		liveOwnName(s, own, sizeof(own));
		liveSet.askText(s, modTable(), s < core::kLiveSlots ? own : "", msg, sizeof(msg));
		guide.say("%s", msg);
		dirty = true;
	}

	// --- the editor of the panel ---------------------------------------------------------------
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
		if (ref == kEditAutoStore) {
			autoStore = v > 0.5f;
			return;
		}
		if (ref >= kEditPad && ref < kEditPad + K_COUNT) {
			setKnob(ref - kEditPad, v);
			return;
		}
		if (ref >= kEditShape && ref < kEditShape + core::shape::SH_COUNT) {  // (29/12)
			const int i = ref - kEditShape;
			core::shape::Set& s = kit.pad[sel].shape;
			const float x = core::shape::clampCtl(i, v);
			if (s.v[i] != x) {
				s.v[i] = x;
				s.wake(i, false);
				engine.retune(sel, kit.pad[sel]);
			}
			return;
		}
		if (ref == kEditSmpSrc) {
			smpSource = clampi(std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0, 0, kSmpSources - 1);
			return;
		}
		if (ref == kEditSmpLen) {
			smpLen = std::isfinite(v) ? std::fmin(kSmpMaxSec, std::fmax(1.f, v)) : 2.f;
			return;
		}
		if (ref >= kEditLayer && ref < kEditLayer + LC_COUNT) {
			layerSet(kit.pad[sel], ref - kEditLayer, v, sel);
			engine.retune(sel, kit.pad[sel]);
			return;
		}
		int n = std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0;
		if (ref == kEditFamily) {
			setFamily(n);
			return;
		}
		if (ref == kEditLock) {
			kit.pad[sel].lock = n != 0;
			return;
		}
		if (ref == kEditFModel) {  // (lot2012 filtres3)
			kit.pad[sel].model = static_cast<uint8_t>(clampi(n, 0, core::kOwnFilters - 1));
			engine.retune(sel, kit.pad[sel]);
			return;
		}
		if (ref == kEditFEnv) {  // (corrfiltres)
			kit.pad[sel].fenv = clampFenv(v);
			engine.retune(sel, kit.pad[sel]);
			return;
		}
		if (ref >= kEditBurst && ref < kEditBurst + BU_COUNT) {
			burstSet(kit.pad[sel].burst, ref - kEditBurst, n);
			engine.retune(sel, kit.pad[sel]);
			return;
		}
		if (ref >= kEditLife && ref < kEditLife + LF_COUNT) {  // (lot 16)
			lifeSet(kit.pad[sel], life, ref - kEditLife, n);
			engine.retune(sel, kit.pad[sel]);
			return;
		}
		if (ref >= kEditDraw && ref < kEditDraw + DR_COUNT * kDrawRefs) {  // the mouse on a line
			const int line = (ref - kEditDraw) / kDrawRefs, what = (ref - kEditDraw) % kDrawRefs;
			Sound& s = kit.pad[sel];
			Drawn& d = s.draw[line];
			life.line = line;
			const int x = n & 255, y = clampi(((n >> 8) & 255) - 100, -100, 100), bend = clampi(((n >> 16) & 255) - 100, -100, 100);
			if (what == kDrawAdd) {
				const int at = d.add(x, line == DR_LEVEL ? std::max(0, y) : y);
				if (at > 0)
					life.pt = at;
			}
			else if (what == kDrawDel) {
				if (d.remove(n))
					life.pt = clampi(n - 1, 0, d.n - 1);
			}
			else if (what < d.n) {
				d.put(what, x, y, line == DR_LEVEL);
				d.bend[what] = static_cast<int8_t>(bend);
				life.pt = what;
			}
			lineHeard(s, line);
			engine.retune(sel, s);
			return;
		}
		if (ref >= kEditFile && ref < kEditFile + FC_COUNT) {
			if (ref == kEditFile + FC_FOLDER)
				fileGo(n, -1);
			else if (ref == kEditFile + FC_FILE)
				fileGo(fileFolder, n);
			else if (n > 0)
				chop(1);
			return;
		}
		if (ref == kEditRec) {
			rec = n != 0;
			return;
		}
		if (ref == kEditPulses) {  // (corr3)
			euclidTo(n);
			return;
		}
		if (ref == kEditRotate) {
			if (rotRow != rowOf(sel))
				rotRow = rowOf(sel), rotDial = 0;
			n = clampi(n, -32, 32);
			for (; rotDial != n; rotDial += n > rotDial ? 1 : -1)
				rowRotate(n > rotDial ? 1 : -1);
			return;
		}
		if (ref == kEditLength) {
			seq.len = lenHand = static_cast<uint8_t>(clampi(n, 1, kStepsMax));
			seqPage = viewPage();
			return;
		}
		if (ref == kEditStyle) {
			genStyle = clampi(n, 0, GS_COUNT - 1);
			return;
		}
		setValue(ref, v);
	}
	// Main locks belong to the old effect. Keep MIX and unrelated locks.
	void clearAppInsert() {
		insLockMask &= 1u << IL_MIX;
		for (int r = 0; r < kRows; r++)
			for (int i = 0; i < kStepsMax; i++) {
				if (!seq.locked(r, i))
					continue;
				auto& set = seq.lockPool[seq.lockAt[r][i] - 1];
				int n = 0;
				for (int k = 0; k < kStepLocks && set.K[k]; k++)
					if (set.K[k] <= K_COUNT + IL_MAIN) {  // stored key + 1
						set.K[n] = set.K[k];
						set.V[n++] = set.V[k];
					}
				for (int k = n; k < kStepLocks; k++)
					set.K[k] = 0, set.V[k] = 0.f;
				if (!n)
					seq.lockAt[r][i] = 0;
			}
	}
#ifdef PUSHRACK_APP
	// --- (app) the steps of its page (core/AppSteps.hpp): a line a row, "s" the pad of the row; then the 64 pads,
	// to look at: which family each one plays, which ones GEN passes by ---------------------------------------
	enum AppWord { AW_ON, AW_PAD, AW_VEL, AW_PROB, AW_RATCH, AW_MICRO, AW_COND, AW_LOCKS, AW_FAMILY, AW_KEPT, AW_INS, AW_FX, AW_MIX, AW_Q1, AW_Q2, AW_Q3, AW_Q4, AW_Q5, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"s", 1.f}, {"v", 1.f}, {"p", 1.f}, {"r", 1.f}, {"mi", 1.f}, {"c", 1.f}, {"lk", 1.f}, {"fa", 1.f}, {"ve", 1.f},
	    {"ins", 1.f}, {"ef", 1.f}, {"mix", 0.01f},
	    {"q1", 1.f}, {"q2", 1.f}, {"q3", 1.f}, {"q4", 1.f}, {"q5", 1.f}};  // (29/12) its dose of the insert, as RACINE
	static constexpr const char* kAppLines[9] = {"T0", "T1", "T2", "T3", "T4", "T5", "T6", "T7", "PADS"};
	static constexpr const char* kAppHeads[3] = {"seq", "pad", "models"};
	static_assert(kRows == 8 && kPads <= 128 && kStepsMax <= 128, "a line a row, one for the pads");
	static constexpr int kAppKey = 128;  // EditorLink::lockStep from the page: the row + 1, the step
	Seq appWas;                          // the steps before the gesture appWasOf
	int appWasOf = -1;
	void appStep(const core::EditAsk& e) {
		const int r = e.element, i = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (r < 0 || r >= kRows || i < 0 || i >= kStepsMax)
			return;
		if (e.a == appcore::kLineMute) {
			if (((set.step(P_MUTES) >> r) & 1) != (v != 0)) {
				keepText("mute row");
				set.v[P_MUTES] = static_cast<float>(set.step(P_MUTES) ^ (1 << r));
				dirty = true;
			}
			return;
		}
		if (e.a == appcore::kLineSolo)
			return;
		if (appWasOf != e.gesture)
			appWasOf = e.gesture, appWas = seq;
		keepGesture(e.gesture, "steps");
		int8_t& c = seq.cell[r][i];
		// 0 follows the effect, 1..1001 holds a normalized value (including zero).
		if (e.a >= AW_Q1 && e.a < AW_COUNT) {
			const int m = e.a - AW_Q1, fx = ins.s.fx;
			const int slot = core::insertSpec(fx).main[m];
			if (slot < 0 || v < 0 || v > 1001)
				return;
			const int key = K_COUNT + IL_MAIN + m;
			if (!v)
				stepLockOff(r, i, key);
			else if (stepLockAt(r, i, K_COUNT + IL_MIX) >= 0) {
				const float u = static_cast<float>(v - 1) * 0.001f;
				stepLockSet(r, i, key, u);
			}
			return;
		}
		switch (e.a) {
			case appcore::kStepClear: clearStep(r, i); return;
			case appcore::kStepCopy: {
				const int q = v / 128, k = v % 128;
				if (v < 0 || q >= kRows || k >= kStepsMax)
					return;
				clearStep(r, i);
				c = appWas.cell[q][k];
				seq.vel[r][i] = appWas.vel[q][k], seq.cond[r][i] = appWas.cond[q][k], seq.drop[r][i] = appWas.drop[q][k];
				seq.ratch[r][i] = appWas.ratch[q][k], seq.micro[r][i] = appWas.micro[q][k];
				const uint8_t* K = appWas.lockK(q, k);
				for (int l = 0; l < kStepLocks && K[l]; l++)
					if (seq.lockSlot(r, i, K[l] - 1, appWas.lockV(q, k, l)) < 0) {
						guide.say("LOCKS: %d steps locked, the most", kLockPool);
						return;
					}
				return;
			}
			case appcore::kStepEnd:  // the eight rows are as long
				seq.len = lenHand = static_cast<uint8_t>(i + 1);
				seqPage = viewPage();
				return;
			case AW_ON:
				if (!v)
					clearStep(r, i);
				else if (!c) {
					clearStep(r, i);
					c = static_cast<int8_t>(penCol[r] + 1);
					seq.vel[r][i] = 100;
				}
				return;
			default: break;
		}
		if (!c)
			return;
		switch (e.a) {
			case AW_PAD:
				c = static_cast<int8_t>(clampi(v + 1, 1, kCols));
				penCol[r] = c - 1;
				break;
			case AW_VEL: seq.vel[r][i] = static_cast<uint8_t>(clampi(v, 1, 127)); break;
			case AW_PROB: seq.drop[r][i] = static_cast<uint8_t>(100 - clampi(v, 0, 100)); break;
			case AW_RATCH: seq.ratch[r][i] = static_cast<uint8_t>(clampi(v - 1, 0, kRatchMax - 1)); break;
			case AW_MICRO: seq.micro[r][i] = static_cast<int8_t>(clampi(v * (kMicroPerSix / 24), -kMicroMax, kMicroMax)); break;
			case AW_COND: seq.cond[r][i] = static_cast<uint8_t>(clampi(v, 0, core::kTrigConds - 1)); break;  // its page lists core::TrigCond
			case AW_INS:  // (29/12) reuse the effect in this family; none: this step as the others
				if (v > 0)
					insertOnStep(r, i, appcore::insertNth(v, core::insertSpec(ins.s.fx).family == v ? appcore::insertPlace(ins.s.fx) : 0), true);
				else
					for (int k = 0; k < IL_COUNT; k++)
						stepLockOff(r, i, K_COUNT + k);
				break;
			case AW_FX:
				if (stepLockAt(r, i, K_COUNT + IL_MIX) >= 0 && ins.s.fx != core::IFX_NONE)
					insertOnStep(r, i, appcore::insertNth(core::insertSpec(ins.s.fx).family, v), true);
				break;
			case AW_MIX:
				if (stepLockAt(r, i, K_COUNT + IL_MIX) >= 0)
					stepLockSet(r, i, K_COUNT + IL_MIX, 0.01f * static_cast<float>(clampi(v, 0, 100)));
				break;
			default: break;
		}
	}
	/// "seq": the sequence plays or not (-1: the other way). "pad": pad `arg` / 128 chosen, played at `arg` % 128 (0: no).
	void appHead(int what, int arg) {
		if (what == 1) {
			const int p = arg / 128, vel = arg % 128;
			if (arg < 0 || p >= kPads)
				return;
			if (vel)
				tapPad(p, vel / 127.f);
			else
				sel = p, penCol[rowOf(p)] = colOf(p);
			return;
		}
		const bool on = set.v[P_SEQ] > 0.5f;
		if (what != 0 || (arg >= 0 && (arg != 0) == on))
			return;
		keepText("sequence");
		set.v[P_SEQ] = on ? 0.f : 1.f;
		dirty = true;
	}
	/// (29/12) Lock `k` of step `i` of row `r` (a knob, or K_COUNT + one of the insert's): its place (-1: none), set, taken off.
	int stepLockAt(int r, int i, int k) const {
		const uint8_t* K = seq.lockK(r, i);
		for (int l = 0; l < kStepLocks && K[l]; l++)
			if (K[l] == k + 1)
				return l;
		return -1;
	}
	bool stepLockSet(int r, int i, int k, float v, bool newInsert = false) {
		if (seq.lockK(r, i)[kStepLocks - 1] && stepLockAt(r, i, k) < 0) {
			guide.say("LOCKS: six on this step already");
			return false;
		}
		if (k < K_COUNT)
			v = core::nativeStore(padBase(r, i, k), v, knob(k).min, knob(k).max);
		else
			v = newInsert ? core::stepStore(0.f, v) : core::insertStep(ins.s, k - K_COUNT - IL_MAIN, v, true);
		const int l = seq.lockSlot(r, i, k, v);
		if (l < 0)
			guide.say("LOCKS: %d steps locked, the most", kLockPool);
		else
			seq.setLockV(r, i, l, v);
		return l >= 0;
	}
	void stepLockOff(int r, int i, int k) {
		if (stepLockAt(r, i, k) < 0)
			return;
		const Seq::LockSet was = seq.lockPool[seq.lockAt[r][i] - 1];
		const int8_t micro = seq.micro[r][i];
		seq.clearExtras(r, i);
		seq.micro[r][i] = micro;
		for (int l = 0; l < kStepLocks && was.K[l]; l++)
			if (was.K[l] != k + 1)
				seq.lockSlot(r, i, was.K[l] - 1, was.V[l]);
	}
	/// Effect `fx` of the insert chosen from step `i` of row `r`, as LIANE, RACINE: none before, or the same = heard on this step
	/// only (MIX 0, locked at 100 here); another one takes its place on every step. `dose`: the step has its own MIX in both.
	void insertOnStep(int r, int i, int fx, bool dose) {
		if (fx <= core::IFX_NONE || fx >= core::IFX_COUNT)
			return;
		const bool here = ins.s.fx == core::IFX_NONE || ins.s.fx == fx;
		if ((here || dose) && stepLockAt(r, i, K_COUNT + IL_MIX) < 0) {
			if (!stepLockSet(r, i, K_COUNT + IL_MIX, 1.f, ins.s.fx == core::IFX_NONE))
				return;
			if (ins.s.fx == core::IFX_NONE)
				ins.s.mix = 0.f;
		}
		if (ins.s.fx != fx) {
			clearAppInsert();
			ins.s.spare[2] &= static_cast<uint8_t>(~5);  // the hand's: GEN leaves it
		}
		ins.s.fx = static_cast<uint8_t>(fx);
		guide.say(here ? "step %d: %s, on it only" : "step %d: %s, on every step", i + 1, core::insertSpec(fx).name);
	}
	/// EA_LOCK, EA_UNLOCK on a cell of the insert: its effect, its MIX, its main settings (slot A).
	void insertStepAsk(const core::EditAsk& e, int r, int i) {
		const int slot = core::editInsSlot(e.a);
		const bool off = e.op == core::EA_UNLOCK;
		if (core::editInsSecond(e.a) || !std::isfinite(e.v))
			return;
		if (slot == -3) {
			if (off)
				return;
			keepGesture(e.gesture, "insert of a step");
			insertOnStep(r, i, static_cast<int>(std::lround(e.v)), false);
			return;
		}
		int k = slot == -2 ? static_cast<int>(IL_MIX) : -1;
		float v = e.v;
		for (int m = 0; m < core::kInsertMain && slot >= 0 && ins.s.fx != core::IFX_NONE; m++)
			if (core::insertSpec(ins.s.fx).main[m] == slot) {
				float lo, hi;
				bool stp;
				core::insertModRange(ins.s, ins.s.fx, slot, lo, hi, stp);
				k = IL_MAIN + m;
				v = hi > lo ? (e.v - lo) / (hi - lo) : 0.f;
				break;
			}
		if (k < 0) {
			guide.say("No lock here: its MIX and its five main settings");
			return;
		}
		keepGesture(e.gesture, "lock");
		if (off)
			stepLockOff(r, i, K_COUNT + k);
		else
			stepLockSet(r, i, K_COUNT + k, v < 0.f ? 0.f : (v > 1.f ? 1.f : v));
	}
	/// A knob of the pad on one step (EA_LOCK), or as on the others again: the Push's lockTurn.
	void appLock(const core::EditAsk& e) {
		const int r = e.b / kAppKey - 1, i = e.b % kAppKey, k = e.a - kEditPad;
		if (e.b < kAppKey || r >= kRows || i >= kStepsMax || !seq.cell[r][i])
			return;
		if (core::isEditInsLock(e.a)) {  // (29/12)
			insertStepAsk(e, r, i);
			return;
		}
		if (k < 0 || k >= K_COUNT) {
			guide.say("No lock here: the knobs of a pad and the insert only");
			return;
		}
		keepGesture(e.gesture, "lock");
		if (e.op == core::EA_UNLOCK)
			stepLockOff(r, i, k);
		else
			stepLockSet(r, i, k, clampKnob(k, std::isfinite(e.v) ? e.v : knob(k).def));
	}
	/// The locks of the step its page has open.
	void appShowLocks() {
		const int key = editor.lockPass(0, -1), r = key / kAppKey - 1, i = key % kAppKey;
		const bool open = key >= kAppKey && r < kRows && i < kStepsMax;
		int n = 0;
		if (open) {
			const uint8_t* K = seq.lockK(r, i);
			for (int l = 0; l < kStepLocks && K[l]; l++)
				lockShow(n, K[l] - 1, padLock(r, i, K[l] - 1, seq.lockV(r, i, l)), core::nativeMark(seq.lockV(r, i, l)));
		}
		editor.showLocksEnd(open ? key : -1, n);
	}
	/// (29/12) What is written or generated on a new machine is its pattern A1, as on FORET: the song has a block to put. It
	/// stays what is heard until a pattern is stored by hand or another one called.
	bool firstLive = false;
	int firstTurn = 0;
	bool appWritten() const {
		for (int r = 0; r < kRows; r++)
			for (int i = 0; i < kStepsMax; i++)
				if (seq.cell[r][i])
					return true;
		return false;
	}
	void firstScene() {
		if (++firstTurn % 8 || (sceneNow >= 0 && !firstLive))
			return;
		if (sceneNow < 0) {
			firstLive = false;
			if (usedScenes() || !(appWritten()))
				return;
			std::snprintf(scene[0].name, sizeof(scene[0].name), "%s", "KIT A1");
			scene[0].used = firstLive = true;
			keepInto(scene[0]);
			sceneNow = 0;
			chainStart();
		}
		else if (sceneNow != 0 || !scene[0].used)
			firstLive = false;
		else if (edited()) {
			keepInto(scene[0]);
		}
	}
	/// With the editor's values, while a page is up.
	void publishSteps() {
		appcore::StepsBoard& b = editor.steps;
		firstScene();
		if (!b.asked())
			return;
		const int family = ins.s.fx == core::IFX_NONE ? 0 : static_cast<int>(core::insertSpec(ins.s.fx).family), nth = family ? appcore::insertPlace(ins.s.fx) : 0;
		for (int r = 0; r < kRows; r++) {
			for (int i = 0; i < kStepsMax; i++) {
				const auto put = [&](int w, int v) { b.put(r, i, w, v); };
				const bool on = seq.cell[r][i] != 0;
				int locks = 0;
				for (const uint8_t* K = seq.lockK(r, i); locks < kStepLocks && K[locks];)
					locks++;
				put(AW_ON, on), put(AW_PAD, on ? seq.cell[r][i] - 1 : 0), put(AW_VEL, on ? seq.vel[r][i] : 100), put(AW_PROB, 100 - seq.drop[r][i]), put(AW_RATCH, seq.ratch[r][i] + 1);
				put(AW_MICRO, static_cast<int>(std::lround(seq.micro[r][i] * 24.f / kMicroPerSix))), put(AW_COND, seq.cond[r][i]), put(AW_LOCKS, locks);
				const int dose = family ? stepLockAt(r, i, K_COUNT + IL_MIX) : -1;  // (29/12)
				put(AW_INS, dose >= 0 ? family : 0), put(AW_FX, dose >= 0 ? nth : 0), put(AW_MIX, dose >= 0 ? static_cast<int>(std::lround(100.f * core::insertStep(ins.s, -1, seq.lockV(r, i, dose)))) : 50);
				for (int m = 0; m < core::kInsertMain; m++) {
					const int pos = stepLockAt(r, i, K_COUNT + IL_MAIN + m);
					put(AW_Q1 + m, pos < 0 ? 0 : 1 + static_cast<int>(std::lround(1000.f * core::insertStep(ins.s, m, seq.lockV(r, i, pos)))));
				}
			}
			b.lineIs(r, seq.steps(), running && set.v[P_SEQ] > 0.5f ? seqStep : -1, -1);
			b.lineSays(r, "", (set.step(P_MUTES) >> r) & 1, false);
		}
		for (int p = 0; p < kPads; p++)
			b.put(kRows, p, AW_ON, kit.pad[p].on), b.put(kRows, p, AW_FAMILY, kit.pad[p].fam), b.put(kRows, p, AW_KEPT, kit.pad[p].lock);
		b.lineIs(kRows, kPads, -1, -1);
		b.headIs(0, set.v[P_SEQ] > 0.5f), b.headIs(1, sel);
		b.headIs(2, ins.s.modelScale());  // FILTER+ lock range, including older sessions
		b.shown();
	}
#endif
	void padInsertEdit(const core::EditAsk& e) {
		const int pad = e.element, k = e.a - kEditPadIns - 2;
		if (pad < 0 || pad >= kPads || !std::isfinite(e.v))
			return;
		auto& pool = kit.inserts;
		auto a = pool.get(pad);
		if (k == -2) {
			const int lane = e.b;
			if (lane >= 0 && (lane > 2 * kPadInserts || engine.padRack.spare.load() != -1))
				return;
			const int fx = clampi(int(e.v), 0, core::IFX_COUNT - 1);
			if (fx && !pool.room(pad)) {
				if (lane >= 0)
					engine.padRack.accept(lane, -1);
				return padFull();
			}
			if (a.fx != fx) {
				keepText("pad insert");
				a.choose(fx);
				pool.put(pad, a);
				fullTicks = 0;
			}
			if (lane >= 0)
				engine.padRack.accept(lane, int(pool.id[pad]) - 1);
			return;
		}
		if (!a.fx || a.fx != e.b || k < -1 || k >= core::insertSpec(a.fx).count)
			return;
		float& dst = k < 0 ? a.mix : a.p[k];
		const float v = core::InsertState::clampSetting(e.v, k < 0 ? 0 : core::insertSpec(a.fx).p[k].steps);
		if (dst == v)
			return;
		keepGesture(e.gesture, "pad insert");
		dst = v;
		a.generated = false;
		pool.put(pad, a);
	}
	void editorAsk(const core::EditAsk& e) {
		if (e.op == core::EA_SET && e.a >= kEditPadIns && e.a <= kEditPadIns + 9)
			return padInsertEdit(e);
#ifdef PUSHRACK_APP
		core::AllHand<Surface> all(*this, e.op == core::EA_SET || e.op == core::EA_INSERT);
#endif
		switch (e.op) {
#ifdef PUSHRACK_APP
			case core::EA_STEP: appStep(e); break;
			case core::EA_HEAD: appHead(e.a, e.b); break;
			case core::EA_LOCK:
			case core::EA_UNLOCK: appLock(e); break;
#endif
			case core::EA_SET:
				if (e.a < 0 || e.a > kEditLast)
					break;
				if (e.a < kEditFile || e.a >= kEditShape)  // (lot 16) a folder looked at changes nothing; a file, CHOP have their own
					keepGesture(e.gesture, e.a < P_COUNT ? param(e.a).shortName : "pad");
				editorSet(e.a, e.v);
				break;
			case core::EA_INSERT: {  // (29/12) the insert, as RACINE, LIANE
				core::InsertState next = ins.s;
				if (!core::insertSet(next, e.a, e.v))
					break;
				keepGesture(e.gesture, e.a == -3 ? "insert" : e.a == -2 ? "MIX" : e.a == -1 ? "POSITION" : "insert setting");
				if (e.a == -3)
					next.spare[2] &= static_cast<uint8_t>(next.edit ? ~10 : ~5);  // the hand's: GEN leaves it
				if (next.fx != ins.s.fx)
					clearAppInsert();
				ins.s = next;
				if (e.a == -3)
					sayInsert();
				break;
			}
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_MODAMT:
				if (e.a >= 0 && e.a < core::kModIns) {
					keepGesture(510 + e.a, "MOD amount");
					mod.a.amount[e.a] = e.v < -1.f ? -1.f : (e.v > 1.f ? 1.f : e.v);
				}
				break;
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
			case core::EA_ACTION:
				panelAction(e.a, e.b);
				if (e.a == PA_PAD && e.element > 0) {
					const int p = e.b & 255, i = e.element - 1;
					const bool copied = p < kPads && i <= 2 * kPadInserts && kit.inserts.id[p] &&
					                    engine.padRack.lane[i].want.same(kit.inserts.get(p));
					engine.padRack.accept(i, copied ? int(kit.inserts.id[p]) - 1 : -1);
				}
				break;
			default: break;
		}
	}
	/// (souris) The velocity, the probability of a step of the lane dragged (facades/StepDrag.hpp): the same drag going
	/// on (bit 20), the row (16-18), the step (8-15), the value.
	static int stepArg(int r, int st, int v, bool goesOn) { return (goesOn ? 1 << 20 : 0) | r << 16 | st << 8 | v; }
	void stepSet(int b, bool prob) {
		const int r = (b >> 16) & 7, st = (b >> 8) & 0xFF, v = b & 0xFF;
		if (st >= seq.steps() || !seq.cell[r][st])
			return;
		if (!((b >> 20) & 1))
			keepText(prob ? "probability of a step" : "velocity of a step");
		if (prob)
			seq.drop[r][st] = static_cast<uint8_t>(100 - std::min(100, v));
		else
			seq.vel[r][st] = static_cast<uint8_t>(std::max(1, std::min(127, v)));
	}
	/// (app) The gestures of the page of ÉPINE on pad `pad`: PadDo. As the Push's (padDown), an entry of Undo each.
	void padFull() {
		guide.say("PAD INSERTS FULL (16/16) - free one");
		fullTicks = 120;
	}
	int fullTicks = 0;
	Sound padClip;
	PadInsert clipInsert;
	bool padClipOn = false;
	void padPut(int pad, const Sound& s) {
		const bool lk = kit.pad[pad].lock;
		kit.pad[pad] = s;
		kit.pad[pad].lock = lk;
		sel = pad;
	}
	void padDo(int b) {
		const int what = b >> 16, from = (b >> 8) & 0xFF, pad = b & 0xFF;
		if (pad >= kPads || from >= kPads)
			return;
		switch (what) {
			case PD_LOCK:
				keepText("lock");
				kit.pad[pad].lock = !kit.pad[pad].lock;
				guide.say("pad %d %s", pad + 1, kit.pad[pad].lock ? "LOCKED" : "unlocked");
				break;
			case PD_DICE: diceAsk(pad); break;
			case PD_KEEP:
				padClip = kit.pad[pad];
				clipInsert = kit.inserts.get(pad);
				padClipOn = true;
				guide.say("pad %d copied", pad + 1);
				break;
			case PD_PASTE:
				if (!padClipOn)
					break;
				if (clipInsert.fx && !kit.inserts.room(pad))
					return padFull();
				keepText("pad pasted");
				kit.inserts.put(pad, clipInsert);
				padPut(pad, padClip);
				guide.say("pasted on pad %d", pad + 1);
				break;
			case PD_SWAP: {
				if (from == pad)
					break;
				keepText("pads swapped");
				const Sound old = kit.pad[pad];
				padPut(pad, kit.pad[from]);
				padPut(from, old);
				engine.padRack.swapPads(pad, from);
				std::swap(kit.inserts.id[pad], kit.inserts.id[from]);
				++kit.inserts.revision;
				sel = pad;
				guide.say("pads %d <> %d", from + 1, pad + 1);
				break;
			}
			case PD_ONTO: {
				if (from == pad)
					break;
				const Sound s = kit.pad[from];
				const auto a = kit.inserts.get(from);
				if (a.fx && !kit.inserts.room(pad))
					return padFull();
				keepText("pad copied");
				kit.inserts.put(pad, a);
				padPut(pad, s);
				guide.say("pad %d > pad %d", from + 1, pad + 1);
				break;
			}
			case PD_EMPTY:
				keepText("pad emptied");
				kit.inserts.clear(pad);
				kit.pad[pad] = Sound();
				guide.say("pad %d emptied", pad + 1);
				break;
			case PD_CHOP:
			case PD_CHOPALL:
				sel = pad;
				chop(what == PD_CHOP ? 1 : kRows);
				break;
			case PD_ROW:
				keepText("row cleared");
				for (int s = 0; s < kStepsMax; s++)
					clearStep(rowOf(pad), s);
				guide.say("row %d cleared", rowOf(pad) + 1);
				break;
			case PD_KIT:  // the pads locked stay, as in GEN
				keepText("pads emptied");
				for (int p = 0; p < kPads; ++p)
					if (!kit.pad[p].lock) {
						kit.pad[p] = Sound();
						kit.inserts.clear(p);
					}
				guide.say("64 PADS EMPTIED (Undo)");
				break;
			default: break;
		}
	}
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): the cycle of the three lines of the pad,
	/// all there at once (the panel has the one of the line open).
	void appMore(appcore::MoreList& o) const {
		static const char* const key[DR_COUNT] = {"CYCLE_PITCH", "CYCLE_TONE", "CYCLE_LEVEL"};
		for (int d = 0; d < DR_COUNT; d++)
			o.list(key[d], "Cycle", d, kDrawCycleN, nullptr, 0, [this, d] { return static_cast<int>(kit.pad[sel].draw[d].cycle); }).words = [](float v) {
				char b[16];
				epine::listName(kDrawCycles, static_cast<int>(std::lround(v)), b, sizeof(b));
				return std::string(b);
			};
	}
	void appMoreSet(int k, float v) {
		if (k < 0 || k >= DR_COUNT)
			return;
		keepGesture(9100 + k, "Cycle");
		kit.pad[sel].draw[k].cycle = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(v)), 0, kDrawCycleN - 1));
		engine.retune(sel, kit.pad[sel]);
	}
#endif
	void panelAction(int a, int b = 0) {
#ifdef PUSHRACK_APP
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(b));
#endif
		if (a == PA_PAD)
			padDo(b);
		else if (a == PA_VEL || a == PA_PROB)
			stepSet(b, a == PA_PROB);
		else if (a == PA_STEPCOPY) {  // (28/12) row (16-19), from (8-15), to: as Duplicate + a step + another
			const int r = (b >> 16) & 7, from = (b >> 8) & 0xFF, to = b & 0xFF;
			if (from == to || from >= seq.steps() || to >= seq.steps())
				return;
			keepText("step copied");
			if (seq.copyStep(r, to, seq, from))
				guide.say("STEP %d COPIED TO %d", from + 1, to + 1);
			else
				guide.say("STEP %d > %d, no room for locks", from + 1, to + 1);
		}
		else if (a >= PA_GEN && a < PA_GEN + GS_COUNT)  // (corr3) on the bar line while it runs, as New
			genAsk(a - PA_GEN);
		else if (a == PA_MUTATE)
			mutateAsk();
		else if (a == PA_DICE)
			diceAsk(sel);
		else if (a == PA_USER_SAVE)
			userSaveAsked = true;
		else if (a == PA_CHOP || a == PA_CHOPALL)
			chop(a == PA_CHOP ? 1 : kRows);
		else if (a >= PA_LINE && a < PA_LINE + DR_COUNT)
			life.line = a - PA_LINE, life.pt = std::min(life.pt, kit.pad[sel].draw[life.line].n - 1);
	}
	/// (29/12) Lock `k` (a knob of a pad, or one of the insert's) at place `n` of the panel's list, which goes on.
	void lockShow(int& n, int k, float v, float mark = 0.f) {
		if (k < K_COUNT) {
			editor.showLock(n++, kEditPad + k, v, mark);
			return;
		}
		const int m = k - K_COUNT - IL_MAIN, slot = m < 0 ? -2 : ins.s.fx != core::IFX_NONE ? core::insertSpec(ins.s.fx).main[m] : -1;
		if (slot != -1)  // its effect has that setting
			editor.showLock(n++, core::editInsLock(0, false, slot), m < 0 ? core::insertStep(ins.s, -1, v) : insLockAt(m, v), v);
	}
	void publishEditor() {
		for (int id = 0; id < P_COUNT; id++)
			editor.show(id, set.v[id]);
		int s = chainEdited();
		editor.show(kEditChain + CH_NEXT, static_cast<float>(sceneChain.next(s)));
		editor.show(kEditChain + CH_BARS, static_cast<float>(sceneChain.times(s)));
		editor.show(kEditAutoStore, autoStore ? 1.f : 0.f);
		for (int k = 0; k < K_COUNT; k++)
			editor.show(kEditPad + k, kit.pad[sel].k[k]);
#ifdef PUSHRACK_APP
		appShowLocks();
#endif
		// (28/12) The locks of the step that struck this pad last: they hold until its next hit.
		editor.lockPass(1, -1);
		int heard = 0;
		if (const int r = struckRow[sel], st = struckStep[sel]; running && r >= 0 && st >= 0 && seq.locked(r, st)) {
			const uint8_t* K = seq.lockK(r, st);
			for (int i = 0; i < kStepLocks && K[i]; i++)
				if (K[i] <= K_COUNT)
					lockShow(heard, K[i] - 1, padLock(r, st, K[i] - 1, seq.lockV(r, st, i)));
		}
		for (int k = 0; k < IL_COUNT && running; k++)  // (29/12) the insert's: until the next step struck, whatever its row
			if (insLockMask & (1u << k))
				lockShow(heard, K_COUNT + k, insLockVal[k]);
		editor.showLocksEnd(-1, heard);
		editor.show(kEditFamily, static_cast<float>(kit.pad[sel].fam));
		editor.show(kEditLock, kit.pad[sel].lock ? 1.f : 0.f);
		editor.show(kEditRec, rec ? 1.f : 0.f);
		editor.show(kEditFile + FC_FOLDER, static_cast<float>(fileFolder));
		editor.show(kEditFile + FC_FILE, static_cast<float>(fileAt));
		editor.show(kEditFile + FC_CHOP, 0.f);
		filesTell();
		editor.show(kEditStyle, static_cast<float>(genStyle));
		for (int c = 0; c < LC_COUNT; c++)
			editor.show(kEditLayer + c, layerValue(kit.pad[sel], c));
		editor.show(kEditSmpSrc, static_cast<float>(smpSource));
		editor.show(kEditSmpLen, smpLen);
		editor.show(kEditFModel, static_cast<float>(kit.pad[sel].model));  // (lot2012 filtres3)
		editor.show(kEditFEnv, kit.pad[sel].fenv);
		for (int i : core::shape::kHitList)  // (29/12)
			editor.show(kEditShape + i, kit.pad[sel].shape.v[i]);
		for (int c = 0; c < BU_COUNT; c++)
			editor.show(kEditBurst + c, static_cast<float>(burstGet(kit.pad[sel].burst, c)));
		for (int c = 0; c < LF_COUNT; c++)  // (lot 16)
			editor.show(kEditLife + c, static_cast<float>(lifeValue(kit.pad[sel], life, c)));
		if (rotRow != rowOf(sel))  // (corr3)
			rotRow = rowOf(sel), rotDial = 0;
		int first = -1;
		editor.show(kEditPulses, static_cast<float>(euclidCount(first)));
		editor.show(kEditRotate, static_cast<float>(rotDial));
		editor.show(kEditLength, static_cast<float>(seq.steps()));
		editor.pushPage.store(panelFlat(devPage), std::memory_order_relaxed);
		editor.pushElement.store(0, std::memory_order_relaxed);
		for (int g = 0; g < GS_COUNT; g++)
			editor.showAction(PA_GEN + g, genStyle == g ? 1 : 0);
		for (int i = 0; i < kScenes; i++)
			editor.showChain(i, sceneChain.next(i));
#ifdef PUSHRACK_APP
		publishSteps();
#endif
	}

	// --- the Push view -------------------------------------------------------------------------
	PushColor padColor(int pad) const {
		const Sound& s = kit.pad[pad];
		if (!s.on)
			return pad == sel ? PushColor::DarkGrey : PushColor::Off;
		float lv = engine.padLevel(pad);
		if (lv > 0.5f)
			return PushColor::White;
		if (lv > 0.02f)
			return famLight(s.fam);
		return pad == sel ? famColor(s.fam) : famDim(s.fam);
	}
	void renderPads(core::Canvas& cv) const {
		if (seqView) {
			for (int r = 0; r < kRows; r++)
				for (int c = 0; c < kCols; c++) {
					int step = viewPage() * 8 + c;
					int cell = step < seq.steps() ? seq.cell[r][step] : 0;  // (lot2012 mesure2) past its length: dark
					int mutes = set.step(P_MUTES);
					PushColor col = PushColor::Off;
					if (step >= seq.steps()) {
					}
					else if (cell) {
						const Sound& s = kit.pad[padOf(r, cell - 1)];
						int f = s.on ? s.fam : 0;
						col = (mutes >> r) & 1 ? PushColor::RedDark : (seq.vel[r][step] >= 90 ? famColor(f) : famDim(f));
					}
					else if (barmap::isBeat(core::meter::id(), step))  // (lot2012 mesure2) the beats of the rack's meter (4/4: step % 4 == 0)
						col = PushColor::DarkGrey;
					if (running && seqStep == step)
						col = cell ? PushColor::White : PushColor::Grey;
					if (cell && seq.locked(r, step) && col != PushColor::White && !((mutes >> r) & 1))  // (lot2012 restes3) a locked step
						col = core::lockHue(col);
					if (cell && (seq.cond[r][step] || seq.drop[r][step]) && col != PushColor::White)  // (lot 0812F) a condition (lot2012 recolte2: or a PROB): pulsing
						cv.setPad(r, c, col, push::PadAnim::PulseQuarter, push::dark(col));
					else
						cv.setPad(r, c, col);
				}
		}
		else {
			for (int p = 0; p < kPads; p++) {
				PushColor col = padColor(p);
				if (shift && kit.pad[p].lock)
					cv.setPad(rowOf(p), colOf(p), col, push::PadAnim::BlinkTwoBeats, PushColor::White);
				else
					cv.setPad(rowOf(p), colOf(p), col);
			}
		}
		if (newHeld)
			for (int c = 0; c < push::kPadCols; c++) {
				int st = genPager.styleAt(c, GS_COUNT);
				PushColor pc = genPager.page == 0 ? (c < 4 ? PushColor::Lime : PushColor::Turquoise) : (c < 4 ? PushColor::Red : PushColor::Orange);
				cv.setPad(0, c, st < 0 ? PushColor::Off : (st == genStyle ? PushColor::White : pc));
			}
		if (newHeld)
			core::drawStyleRow3(cv, genPager, GS_COUNT, genStyle, PushColor::Sky);  // (lot 1212 styles) row 3: the page after
		if (cvPage())
			for (int c = 0; c < push::kPadCols; c++) {
				int slot = core::modPadSlot(c, devPage == DP_CVOUT);
				cv.setPad(core::kModPadRow, c, slot < 0 ? PushColor::Off : mod.learning == slot ? PushColor::White : PushColor::Purple);
			}
	}
	void renderButtons(core::Canvas& cv) const {
		core::drawTabs(cv, kTabs, devPage, ButtonColor::Red, ButtonColor::Yellow);
		if (devPage > 0)
			core::tabsLine(cv, kTabs, devPage);
		else {
			for (int t = 0; t < core::TAB_COUNT; t++)
				cv.setLower(t, kTabs.active(t) ? ButtonColor::Yellow : ButtonColor::Off, kTabs.active(t) ? Led::Dim : Led::Off);
			core::tabsLine(cv, kTabs, 0);
		}
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);
			if (s == queued)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else if (s == sceneNow)
				cv.setScene(b, ButtonColor::Green, Led::Full);
			else if (s == sceneChain.next(sceneNow))
				cv.setScene(b, ButtonColor::Yellow, Led::Blink);
			else
				cv.setScene(b, scene[s].used ? ButtonColor::Amber : ButtonColor::Off, scene[s].used ? Led::Dim : Led::Off);
		}
		machine::drawHeld(cv, push::Button::Shift, shift);
		cv.setButton(push::Button::Undo, undo.canUndo() || undo.canRedo() ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Delete, deleteHeld ? Led::Full : Led::Dim);
		if (muteHeld || set.step(P_MUTES))  // (corr3) a row cut
			cv.setButton(push::Button::Mute, Led::Full);
		cv.setButton(push::Button::In, sel > 0 ? Led::Dim : Led::Off);  // (corr surface, B20) the pad before / after
		cv.setButton(push::Button::Out, sel < kPads - 1 ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Duplicate, duplicateHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::New, newHeld ? Led::Full : genBar.waiting() ? Led::Blink : Led::Dim);  // (lot 0812C) blinks while a GEN / MUTATE waits
		cv.setButton(push::Button::Clip, seqView ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Record, engine.sampler.grabbing() ? Led::Blink : (rec ? Led::Full : Led::Dim));
		if (newHeld)
			core::pageArrows(cv, genPager.page, core::StylePager::pages(GS_COUNT));
		else if (seqView)
			core::pageArrows(cv, viewPage(), seqPages());
		else {
			cv.setButton(push::Button::Left, sel > 0 ? Led::Dim : Led::Off);
			cv.setButton(push::Button::Right, sel < kPads - 1 ? Led::Dim : Led::Off);
		}
	}
	void where(char* out, size_t size) const {
		if (devPage > 0)
			kTabs.title(devPage, out, size);
		else {
			const int pg = viewPage();  // (lot2012 epine64) "SEQ 1-8", "SEQ 9-16", "SEQ17-24" ... "SEQ57-64"
			if (!seqView)
				std::snprintf(out, size, "PADS");
			else if (pg < 2)
				std::snprintf(out, size, "%s", pg ? "SEQ 9-16" : "SEQ 1-8");
			else
				std::snprintf(out, size, "SEQ%d-%d", pg * 8 + 1, pg * 8 + 8);
		}
	}
	void header(core::Canvas& cv) const {
		char ed[16], w[20], badges[32];
		if (sceneNow >= 0)
			std::snprintf(ed, sizeof(ed), "%s:%s%s", session::sceneTag(sceneNow), scene[sceneNow].name, edited(false) ? "*" : "");
		else
			std::snprintf(ed, sizeof(ed), "custom");
		where(w, sizeof(w));
		std::snprintf(badges, sizeof(badges), "%s%s%s%s", rec ? "REC " : "", mod.any() ? "MOD " : "", engineFrozen ? "BNC " : "", autoStore ? "AUTO" : "");  // (corr2 surface, S3) AUTO STORE in a word, as LIANE (was "AS")
		core::header(cv, "EPINE", ed, w, badges);
	}
	/// The pad chosen on the two blocks of line 1: "ZAP 3 +2.0st L".
	void padBlocks(core::Canvas& cv) const {
		const Sound& s = kit.pad[sel];
		char a[40], b[40], len[12];
		if (!s.on) {
			std::snprintf(a, sizeof(a), "pad %d empty", sel + 1);
			std::snprintf(b, sizeof(b), "Shift+New=GEN");
		}
		else {
			knobText(K_LENGTH, s.k[K_LENGTH], len, sizeof(len));
			std::snprintf(a, sizeof(a), "%s%s R%d C%d", s.lock ? "*" : "", kFamNames[s.fam], rowOf(sel) + 1, colOf(sel) + 1);
			std::snprintf(b, sizeof(b), "%s %s", len, kGenNames[clampi(genStyle, 0, GS_COUNT - 1)]);
		}
		cv.setBlock(0, 2, a);
		cv.setBlock(0, 3, b);
	}
	void renderControls(core::Canvas& cv) const {
		char buf[24], name[24];
		for (int e = 0; e < push::kEncoders; e++) {
			if (devPage == 0) {
				liveColumn(e, name, sizeof(name), buf, sizeof(buf));
				cv.setColumn(1, e, name);
				cv.setColumn(2, e, buf);
				continue;
			}
			int code = devPage < DP_COUNT ? kPageSlots[devPage][e] : -1;
			const Sound& s = kit.pad[sel];
			if (code >= X_LIFE && code < X_LIFE + LF_COUNT) {  // (lot 16)
				const int c = code - X_LIFE;
				cv.setColumn(1, e, lifeName(c));
				lifeText(s, life, c, lifeValue(s, life, c), buf, sizeof(buf));
				cv.setColumn(2, e, s.on && !lifeDead(s, c) ? buf : "--");
				continue;
			}
			if (code >= X_FILE && code < X_FILE + FC_COUNT) {
				cv.setColumn(1, e, kFileCtlNames[code - X_FILE]);
				fileText(code - X_FILE, buf, sizeof(buf));
				cv.setColumn(2, e, buf);
				continue;
			}
			if (code >= X_SH && code < X_SH + core::shape::SH_COUNT) {
				const int j = code - X_SH;
				cv.setColumn(1, e, j == core::shape::SH_DRIVE ? "Drive2" : core::shape::kDefs[j].name);
				core::shape::text(j, s.shape.v[j], buf, sizeof(buf));
				cv.setColumn(2, e, buf);
				continue;
			}
			if (code >= X_INS && code < X_INS + kPushIns) {  // (29/12) not Insert::draw: New + encoder 1 would DICE it
				core::insertColumn(ins.s, 0, code - X_INS, name, sizeof(name), buf, sizeof(buf));
				cv.setColumn(1, e, name);
				cv.setColumn(2, e, buf);
				continue;
			}
			if (code == X_DEPTH)
				code = kPad + K_DPITCH + life.line;
			switch (code) {
				case X_AUTOSTORE:
					cv.setColumn(1, e, "AutoStor");
					cv.setColumn(2, e, autoStore ? "ON" : "off");
					continue;
				case X_PULSES:  // (corrjeu)
				case X_ROTATE: {
					int first = -1;
					const int n = euclidCount(first);
					if (code == X_PULSES)
						std::snprintf(buf, sizeof(buf), "%d/%d", n, seq.steps());
					else if (first < 0)
						std::snprintf(buf, sizeof(buf), "--");
					else
						std::snprintf(buf, sizeof(buf), "%d", first + 1);
					cv.setColumn(1, e, code == X_PULSES ? "Pulses" : "Rotate");
					cv.setColumn(2, e, buf);
					continue;
				}
				case X_REC:
					cv.setColumn(1, e, "Rec");
					cv.setColumn(2, e, rec ? "ON" : "off");
					continue;
				case X_FAMILY:
					cv.setColumn(1, e, s.on ? kFamTable.list().name(s.fam) : "Family");  // (familles) line 1 = the group
					cv.setColumn(2, e, s.on ? kFamNames[s.fam] : "--");
					continue;
				case X_LOCK:
					cv.setColumn(1, e, "Lock");
					cv.setColumn(2, e, s.lock ? "LOCKED" : "off");
					continue;
				case X_STYLE:
					cv.setColumn(1, e, core::families::styleFamily(kGenNames[clampi(genStyle, 0, GS_COUNT - 1)]));
					cv.setColumn(2, e, kGenNames[clampi(genStyle, 0, GS_COUNT - 1)]);
					continue;
				case X_FMODEL:  // (lot2012 filtres3)
					cv.setColumn(1, e, s.on ? core::families::columnName(kFModelSteps, s.model, "Model") : "Model");
					cv.setColumn(2, e, !s.on ? "--" : (s.model ? core::ownFilterName(s.model) : "ORIG"));
					continue;
				case X_FENV:  // (corrfiltres)
					cv.setColumn(1, e, "Env");
					std::snprintf(buf, sizeof(buf), "%+d%%", static_cast<int>(std::lround(s.fenv * 100.f)));
					cv.setColumn(2, e, s.on ? buf : "--");
					continue;
				case X_BURST + BU_N: case X_BURST + BU_GAP: case X_BURST + BU_CLIMB: case X_BURST + BU_ACCEL:  // (lot 2512, machines)
					cv.setColumn(1, e, kBurstNames[code - X_BURST]);
					burstText(s.burst, code - X_BURST, buf, sizeof(buf));
					cv.setColumn(2, e, s.on && (code == X_BURST || s.burst.n != 0) ? buf : "--");
					continue;
				case X_LIBERTE:
					cv.setColumn(1, e, core::words::kLiberte);
					core::fmtValue(core::FMT_PCT, core::libertyDose(genLiberty, genStyle == GS_FREE), buf, sizeof(buf));  // (lot2012 retourA) the dose played
					cv.setColumn(2, e, buf);
					continue;
				default: break;
			}
			if (code == X_SMPSRC) {
				cv.setColumn(1, e, "Source");
				if (smpSource == 0)
					std::snprintf(buf, sizeof(buf), "A:%s", smpAuto >= 0 ? kSmpSourceNames[smpAuto + 1] : "--");
				cv.setColumn(2, e, smpSource ? kSmpSourceNames[smpSource] : buf);
				continue;
			}
			if (code == X_SMPLEN) {
				cv.setColumn(1, e, engine.sampler.grabbing() ? "TAKING" : "Smp Len");
				std::snprintf(buf, sizeof(buf), "%.2fs", static_cast<double>(smpLen));
				cv.setColumn(2, e, buf);
				continue;
			}
			if (code >= X_LAYER && code <= X_LAST) {
				cv.setColumn(1, e, kLayerNames[code - X_LAYER]);
				layerText(s, code - X_LAYER, buf, sizeof(buf));
				cv.setColumn(2, e, s.on ? buf : "--");
				continue;
			}
			if (code >= kPad && code < kPad + K_COUNT) {
				int k = code - kPad;
				buf[0] = 0;
				cv.setColumn(1, e, k >= K_DPITCH && k <= K_DLEVEL ? "Depth" : padKnobName(kit.pad[sel], k));
				for (int i = 0; i < knobMods && !buf[0]; i++)
					if (knobMod[i].pad == sel && knobMod[i].k == k)  // (corrmod) as it plays, '~'
						buf[0] = '~';
				padKnobText(s, k, refPlays(knobModRef(sel, k)), buf + (buf[0] ? 1 : 0), sizeof(buf) - 1);
				cv.setColumn(2, e, s.on ? buf : "--");
				continue;
			}
			if (code < 0 || code >= P_COUNT) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
				continue;
			}
			cv.setColumn(1, e, param(code).shortName);
			valueText(code, set.v[code], buf, sizeof(buf));
			cv.setColumn(2, e, buf);
		}
	}
	/// (corr surface, B1) The common pages of ModIn, as FORET, RACINE, CANOPEE: the
	/// target alone ("Cutoff", "--") under its tab, never "MOD 1 > " cut at 8.
	void renderMod(core::Canvas& cv) const {
		if (devPage == DP_CVIN)
			mod.drawInPage(cv, modTable());
		else
			mod.drawOutPage(cv, modTable());
	}
	bool machineEmpty() const { return kit.empty(); }
	void render(core::Canvas& cv) {
		renderPads(cv);
		renderButtons(cv);
		header(cv);
		padBlocks(cv);
		if (machineEmpty() && devPage != DP_CHAIN && mod.learning < 0 && liveSet.learning < 0) {
			cv.setBlock(0, 2, "EMPTY Brws=STYLE");
			cv.setBlock(0, 3, " Shift+New=GEN");  // (corr2 surface, S14) a space after the slot
		}
		else if (seqView && stepHeldRow < 0) {  // (lot2012 epine64) the length and the page: "LEN 48  p 2/6"
			char lb[24];
			std::snprintf(lb, sizeof(lb), "LEN %d  p %d/%d%s", seq.steps(), viewPage() + 1, seqPages(), pageFollow ? " F" : "");
			cv.setBlock(0, 3, lb);
		}
		renderControls(cv);
		if (cvPage())
			renderMod(cv);
		if (seqView && stepHeldRow >= 0) {
			char buf[24];
			int c = seq.cell[stepHeldRow][stepHeldStep];
			cv.setColumn(1, 0, "Pad");
			std::snprintf(buf, sizeof(buf), "%d", c);
			cv.setColumn(2, 0, c ? buf : "--");
			cv.setColumn(1, 1, "Vel");
			std::snprintf(buf, sizeof(buf), "%d", seq.vel[stepHeldRow][stepHeldStep]);
			cv.setColumn(2, 1, buf);
			for (int e = 2; e < push::kEncoders; e++) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
			}
			cv.setColumn(1, core::SA_COND, core::kAttrNames[core::SA_COND]);  // (lot 0812F, glisse)
			cv.setColumn(2, core::SA_COND, core::trigCondName(seq.cond[stepHeldRow][stepHeldStep]));
			cv.setColumn(1, core::SA_PROB, core::kAttrNames[core::SA_PROB]);  // (lot2012 recolte2)
			std::snprintf(buf, sizeof(buf), "%d%%", 100 - seq.drop[stepHeldRow][stepHeldStep]);
			cv.setColumn(2, core::SA_PROB, buf);
			cv.setColumn(1, core::SA_RATCH, core::kAttrNames[core::SA_RATCH]);
			std::snprintf(buf, sizeof(buf), "x%d", seq.ratch[stepHeldRow][stepHeldStep] + 1);
			cv.setColumn(2, core::SA_RATCH, buf);
			cv.setColumn(1, core::SA_MICRO, core::kAttrNames[core::SA_MICRO]);  // (lot2012 restes3)
			microText(seq.micro[stepHeldRow][stepHeldStep], buf, sizeof(buf));
			cv.setColumn(2, core::SA_MICRO, buf);
			// (lot2012 restes3) A SON tab up: its knobs are the step's locks ("--" = the pad's own).
			int nLocks = 0;
			const uint8_t* heldK = seq.lockK(stepHeldRow, stepHeldStep);
			for (int i = 0; i < kStepLocks && heldK[i]; i++)
				nLocks++;
			bool lockView = false;
			for (int e = 0; e < push::kEncoders; e++) {
				const int k = devPage > 0 ? encoderKnob(e) : -1;
				if (k < 0)
					continue;
				lockView = true;
				cv.setColumn(1, e, knob(k).shortName);
				buf[0] = 0;
				for (int i = 0; i < nLocks; i++)
					if (heldK[i] == k + 1) {
						const float v = seq.lockV(stepHeldRow, stepHeldStep, i);
						knobText(k, padLock(stepHeldRow, stepHeldStep, k, v), buf, sizeof(buf));
						core::offsetColumn(buf, sizeof(buf), core::nativeMark(v));
					}
				cv.setColumn(2, e, buf[0] ? buf : "--");
			}
			if (lockView || nLocks) {
				std::snprintf(buf, sizeof(buf), "LOCKS %d/%d", nLocks, kStepLocks);
				cv.setBlock(0, 3, buf);
			}
		}
		if (devPage == DP_CHAIN) {
			char buf[40];
			for (int i = 0; i < push::kEncoders; i++) {
				cv.setColumn(1, i, i < CH_COUNT ? kChainCtlNames[i] : "");
				if (i < CH_COUNT)
					chainCtlText(i, buf, sizeof(buf));
				else
					buf[0] = 0;
				cv.setColumn(2, i, buf);
			}
			sceneChain.text(chainEdited(), true, buf, sizeof(buf), 'P');
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, "scene+scene=chain");
		}
		if (liveSet.learning >= 0)
			core::liveLearnLine(liveSet, cv);
		int hs = heldScene();
		if (hs >= 0) {
			char buf[40];
			sceneChain.text(hs, true, buf, sizeof(buf), 'P');
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, "1 Next  2 Bars");
			for (int i = 0; i < push::kEncoders; i++) {
				cv.setColumn(1, i, i < CH_COUNT ? kChainCtlNames[i] : "");
				if (i < CH_COUNT)
					chainCtlText(i, buf, sizeof(buf), hs);
				else
					buf[0] = 0;
				cv.setColumn(2, i, buf);
			}
		}
		guide.apply(cv, shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
		if (newHeld)
			core::showStylePage(cv, genPager, GS_COUNT, [](int i) { return kGenNames[i]; });
		liveSet.publish();
	}
	void legend(core::Legend& l, bool shiftLayer) const {
		for (int t = 0; t < core::TAB_COUNT; t++)
			l.setLower(t, !kTabs.active(t) ? "" : t == core::TAB_PLUS ? "+GLOBAL" : kTabTitles[t], kTabs.tabOf(devPage) == t ? "here" : "");
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);
			char state[9];
			const char* st = s == queued ? "next" : s == sceneNow ? "play" : "";
			if (sceneChain.chained(s)) {
				std::snprintf(state, sizeof(state), "%s>%s", st, session::sceneTag(sceneChain.next(s)));
				st = state;
			}
			l.setScene(b, scene[s].used ? scene[s].name : session::sceneTag(s), st);
		}
		if (shiftLayer) {
			l.setHint("SHIFT+pad: lock  SHIFT+New: GEN again  pad+SHIFT+New: DICE");
			l.setHint2("SHIFT+scene: now  SHIFT+Undo: redo  SHIFT+enc: fine");
		}
		else if (seqView) {
			l.setHint("CLIP: row = lane, tap = step on/off  <>=page  SHIFT+<>=follow");
			l.setHint2("FixLen+<>=LEN (SH 16) Double=x2 step+enc1/2=pad/vel Del+step=clr");
		}
		else if (devPage == DP_DIRT || devPage == DP_FOLD || devPage == DP_ENV) {
			l.setHint(devPage == DP_DIRT ? "1-4 filter envelope  5-7 second drive" :
			          devPage == DP_FOLD ? "1-6 fold: amount type symmetry envelope velocity position" :
			                               "1-3 attack hold decay");
			l.setHint2("Tap a pad to edit it. Shift + encoder for fine changes.");
		}
		else if (devPage == DP_PADFX) {  // (29/12)
			l.setHint("enc 1-4: this pad's own effect  5-8: one on the whole machine");
			l.setHint2("5 effect (Sh: family) 6 mix 7 PRE/POST (Sh: slot B) 8 setting");
		}
		else {
			l.setHint("pads: 64 sounds, a row a family  Clip: the sequence");
			l.setHint2("enc: the pad tapped  New: MUTATE  New+row1: GEN  strip: ENERGY");
		}
	}

	void publishState() {
		int back = 1 - shownFront.load(std::memory_order_relaxed);
		Shown& s = shown[back];
		s.sceneNow = sceneNow;
		s.queued = queued;
		s.sel = sel;
		s.padInsert = kit.inserts.get(sel);
		const int ahead = queued >= 0 ? queued : running && sceneNow >= 0 ? sceneChain.next(sceneNow) : -1;
		if (genBar.kind == core::GenBar::GEN && queued < 0 && (barTarget >= 0 ? barTarget : set.step(P_GENTARGET)) != GT_SEQ) {
			s.upcoming = kit.inserts;
			genPadInsert(s.upcoming, kit, genSeed * 1664525u + 1013904223u);
			if (s.upcoming.same(kit.inserts))
				s.upcoming = PadPool{};
		}
		else if (ahead >= 0 && ahead < kScenes && ahead != sceneNow && scene[ahead].used && scene[ahead].kit.inserts.used &&
		         !scene[ahead].kit.inserts.same(kit.inserts))
			s.upcoming = scene[ahead].kit.inserts;
		else if (s.upcoming.used)
			s.upcoming = PadPool{};
		s.choices = kit.inserts;
		s.insertCount = 0;
		for (int p = 0; p < kPads; ++p)
			if (kit.inserts.id[p])
				++s.insertCount;
		if (s.insertCount < kPadInserts)
			fullTicks = 0;
		s.insertFull = fullTicks > 0;
		if (fullTicks > 0)
			--fullTicks;
		s.copiedInsert = clipInsert;
		for (int i = 0; i < kScenes; i++) {
			s.chainNext[i] = static_cast<int8_t>(sceneChain.next(i));
			std::snprintf(s.name[i], sizeof(s.name[i]), "%s", scene[i].used ? scene[i].name : "");
		}
		s.used = usedScenes();
		for (int p = 0; p < kPads; p++) {
			s.fam[p] = static_cast<int8_t>(kit.pad[p].on ? kit.pad[p].fam : -1);
			s.lock[p] = kit.pad[p].lock;
			float lv = engine.padLevel(p);
			s.lit[p] = static_cast<uint8_t>(lv > 0.5f ? 2 : (lv > 0.02f ? 1 : 0));
		}
		for (int k = 0; k < K_COUNT; k++)
			s.k[k] = kit.pad[sel].k[k];
		std::copy(kit.pad[sel].draw, kit.pad[sel].draw + DR_COUNT, s.draw);
		std::copy(kit.pad[sel].move, kit.pad[sel].move + kMovers, s.move);
		s.fx = kit.pad[sel].fx;
		s.life = life;
		s.trace = engine.trace[sel];
		std::memcpy(s.cell, seq.cell, sizeof(s.cell));
		s.seqStep = running ? seqStep : -1;
		// (lot2012 epine64) the panel's lane: 16 steps, those of the page in Clip, else of the step that plays
		s.seqLen = seq.steps();
		s.seqWin = s.seqLen <= kSteps ? 0 : ((seqView || s.seqStep < 0 ? viewPage() * kCols : s.seqStep) / kSteps) * kSteps;
		for (int i = 0; i < kSteps; i++) {
			const int r = rowOf(sel), st = s.seqWin + i;
			const bool there = st < kStepsMax && seq.cell[r][st] != 0;
			s.laneVel[i] = there ? seq.vel[r][st] : 0;
			s.laneProb[i] = static_cast<uint8_t>(there ? 100 - clampi(seq.drop[r][st], 0, 100) : 100);
		}
		s.energy = energy();
		s.running = running;
		s.autoStore = autoStore;
		s.mod = mod.any();
		s.rec = rec;
		s.seqView = seqView;
		s.genStyle = genStyle;
#ifdef PUSHRACK_APP
		appSmallNext();
		std::memcpy(s.mini, appSmall, sizeof(s.mini));
		for (int r = 0; r < kRows; r++)
			s.pen[r] = static_cast<int8_t>(rowOf(sel) == r ? colOf(sel) : penCol[r]);
#endif
		ins.publish();  // (29/12)
		shownFront.store(back, std::memory_order_release);
	}
	const Shown& front() const { return shown[shownFront.load(std::memory_order_acquire)]; }

	// --- the patch -----------------------------------------------------------------------------
	// One text field (the module saves it as "state"), version 1: the pattern
	// recalled, the pad chosen, AUTO STORE, the style; the kit ("pad ..."), the
	// sequence ("seq ..."), then the patterns that hold something ("scene <n>
	// <used> <name> <values...>" followed by their "spad <n> ..." and "sseq <n>
	// ..." lines). The controls are Rack params, saved by Rack. The UI thread
	// calls these (they allocate).
	void save(std::string& out) const {
		char b[96];
		std::snprintf(b, sizeof(b), "epine 1 %d %d %d %d\n", sceneNow, sel, autoStore ? 1 : 0, genStyle);
		out = b;
		if (drawLaw > 0) {  // (lot 30)
			std::snprintf(b, sizeof(b), "law %d %d\n", drawLaw, lenHand);
			out += b;
		}
		kitText(kit, "pad", out);
		seqText(seq, "seq", out);
		condText(seq, "cnd", out);  // (lot 0812F, glisse) the conditions, rows that have one
		rowsText(seq.drop, "prb", out, seqCols(seq));   // (lot2012 recolte2) PROB, rows that have one
		rowsText(seq.ratch, "rat", out, seqCols(seq));  // (lot2012 recolte2) RATCH
		lenText(seq, "len", out);  // (lot2012 mesure2)
		extrasText(seq, "mic", "lck", out);  // (lot2012 restes3) MICRO, the steps' locks
		insertText(ins.s, "ins", out);  // (29/12)
		// (lot 0412) the takes: the source, the length; each take's start and
		// origin (its sound: epine_smp<N>.wav beside the patch, the module)
		std::snprintf(b, sizeof(b), "smp %d %.6g\n", smpSource, static_cast<double>(smpLen));
		out += b;
		for (int i = 0; i < kSmpSlots; i++) {
			const SampleSlot& ss = engine.sampler.slot[i];
			if (ss.len <= 0)
				continue;
			std::snprintf(b, sizeof(b), "smpslot %d %d %s\n", i, ss.head, ss.from[0] ? ss.from : "-");
			out += b;
		}
		for (int i = 0; i < kScenes; i++) {
			const epine::Scene& sc = scene[i];
			if (!sc.used && !sceneChain.chained(i))
				continue;
			char name[9];
			std::snprintf(name, sizeof(name), "%s", sc.name[0] ? sc.name : "-");
			for (char& c : name)
				if (c == ' ')
					c = '_';
			std::snprintf(b, sizeof(b), "scene %d %d %s", i, sc.used ? 1 : 0, name);
			out += b;
			for (int k = 0; k < P_COUNT; k++) {
				std::snprintf(b, sizeof(b), " %.6g", static_cast<double>(sc.v[k]));
				out += b;
			}
			out += "\n";
			char tag[16];
			std::snprintf(tag, sizeof(tag), "spad %d", i);
			kitText(sc.kit, tag, out);
			std::snprintf(tag, sizeof(tag), "sseq %d", i);
			seqText(sc.seq, tag, out);
			std::snprintf(tag, sizeof(tag), "scnd %d", i);  // (lot 0812F, glisse)
			condText(sc.seq, tag, out);
			std::snprintf(tag, sizeof(tag), "sprb %d", i);  // (lot2012 recolte2)
			rowsText(sc.seq.drop, tag, out, seqCols(sc.seq));
			std::snprintf(tag, sizeof(tag), "srat %d", i);
			rowsText(sc.seq.ratch, tag, out, seqCols(sc.seq));
			std::snprintf(tag, sizeof(tag), "slen %d", i);  // (lot2012 mesure2)
			lenText(sc.seq, tag, out);
			char ltag[16];  // (lot2012 restes3)
			std::snprintf(tag, sizeof(tag), "smic %d", i);
			std::snprintf(ltag, sizeof(ltag), "slck %d", i);
			extrasText(sc.seq, tag, ltag, out);
			std::snprintf(tag, sizeof(tag), "sins %d", i);  // (29/12)
			insertText(sc.ins, tag, out);
		}
	}
	bool load(const char* text) {
		if (!text || std::strncmp(text, "epine 1", 7))
			return false;
		const char* p = text + 7;
		char* end = nullptr;
		auto num = [&](double fallback) -> double {
			while (*p == ' ')
				p++;
			if (*p == '\n' || !*p)
				return fallback;
			double v = std::strtod(p, &end);
			if (end == p)
				return fallback;
			p = end;
			return v;
		};
		int nowScene = static_cast<int>(num(-1.0));
		sel = clampi(static_cast<int>(num(0.0)), 0, kPads - 1);
		autoStore = num(1.0) > 0.5;
		genStyle = clampi(static_cast<int>(num(0.0)), 0, GS_COUNT - 1);
		smpSource = 0;  // (lot 0412) a patch of before: AUTO, 2 s
		smpLen = 2.f;
		kit = Kit();
		seq = Seq();
		drawLaw = 0, lenHand = 0;  // (lot 30) a patch of before: its law
		ins.s.clear();  // (29/12)
		insLockMask = 0;
		genRecent.clear();
		genMatch.stop();  // (lot 0812I, niveaux)
		genBar.cancel();  // (corr 2212) what waited, and the anchor, were the kit's of before
		anchorSet = false;
		for (epine::Scene& sc : scene)
			sc = epine::Scene();
		while (*p) {
			while (*p && *p != '\n')
				p++;
			if (*p == '\n')
				p++;
			if (!std::strncmp(p, "pad ", 4) && trimRead(kit, p + 4)) {
			}  // (lot 0812I, niveaux) the kit's trim
			else if (!std::strncmp(p, "pad ", 4)) {
				p += 4;
				int i = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kPads)
					p = soundRead(kit.pad[i], p);
			}
			else if (!std::strncmp(p, "seq ", 4)) {
				p += 4;
				int r = static_cast<int>(num(-1.0));
				seqRowRead(seq, r, p);
			}
			else if (!std::strncmp(p, "law ", 4)) {  // (lot 30)
				p += 4;
				drawLaw = clampi(static_cast<int>(num(0.0)), 0, 2);
				lenHand = static_cast<uint8_t>(clampi(static_cast<int>(num(0.0)), 0, kStepsMax));
			}
			else if (!std::strncmp(p, "len ", 4)) {  // (lot2012 mesure2) the sequence's length
				p += 4;
				seq.len = static_cast<uint8_t>(clampi(static_cast<int>(num(16.0)), 1, kStepsMax));
			}
			else if (!std::strncmp(p, "slen ", 5)) {
				p += 5;
				int i = static_cast<int>(num(-1.0));
				int n = static_cast<int>(num(16.0));
				if (i >= 0 && i < kScenes)
					scene[i].seq.len = static_cast<uint8_t>(clampi(n, 1, kStepsMax));
			}
			else if (!std::strncmp(p, "cnd ", 4)) {  // (lot 0812F, glisse) the conditions
				p += 4;
				int r = static_cast<int>(num(-1.0));
				condRowRead(seq, r, p);
			}
			else if (!std::strncmp(p, "scnd ", 5)) {
				p += 5;
				int i = static_cast<int>(num(-1.0));
				int r = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kScenes)
					condRowRead(scene[i].seq, r, p);
			}
			else if (!std::strncmp(p, "prb ", 4) || !std::strncmp(p, "rat ", 4)) {  // (lot2012 recolte2) PROB, RATCH
				const bool prb = p[0] == 'p';
				p += 4;
				int r = static_cast<int>(num(-1.0));
				if (prb)
					rowsRead(seq.drop, r, p, 101);
				else
					rowsRead(seq.ratch, r, p, kRatchMax);
			}
			else if (!std::strncmp(p, "sprb ", 5) || !std::strncmp(p, "srat ", 5)) {
				const bool prb = p[1] == 'p';
				p += 5;
				int i = static_cast<int>(num(-1.0));
				int r = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kScenes) {
					if (prb)
						rowsRead(scene[i].seq.drop, r, p, 101);
					else
						rowsRead(scene[i].seq.ratch, r, p, kRatchMax);
				}
			}
			else if (!std::strncmp(p, "mic ", 4) || !std::strncmp(p, "smic ", 5)) {  // (lot2012 restes3) MICRO
				const bool sc = p[0] == 's';
				p += sc ? 5 : 4;
				int i = sc ? static_cast<int>(num(-1.0)) : 0;
				int r = static_cast<int>(num(-1.0));
				if (!sc)
					microRowRead(seq, r, p);
				else if (i >= 0 && i < kScenes)
					microRowRead(scene[i].seq, r, p);
			}
			else if (!std::strncmp(p, "lck ", 4) || !std::strncmp(p, "slck ", 5)) {  // (lot2012 restes3) the steps' locks
				const bool sc = p[0] == 's';
				p += sc ? 5 : 4;
				int i = sc ? static_cast<int>(num(-1.0)) : 0;
				int r = static_cast<int>(num(-1.0));
				int st = static_cast<int>(num(-1.0));
				if (!sc)
					lockRowRead(seq, r, st, p);
				else if (i >= 0 && i < kScenes)
					lockRowRead(scene[i].seq, r, st, p);
			}
			else if (!std::strncmp(p, "ins ", 4))  // (29/12) the insert of the whole machine
				insertRead(ins.s, p + 4);
			else if (!std::strncmp(p, "sins ", 5)) {
				p += 5;
				int i = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kScenes)
					insertRead(scene[i].ins, p);
			}
			else if (!std::strncmp(p, "smp ", 4)) {  // (lot 0412)
				p += 4;
				smpSource = clampi(static_cast<int>(num(0.0)), 0, kSmpSources - 1);
				float len = static_cast<float>(num(2.0));
				smpLen = std::isfinite(len) ? std::fmin(kSmpMaxSec, std::fmax(1.f, len)) : 2.f;
			}
			else if (!std::strncmp(p, "smpslot ", 8)) {  // the take's sound comes from its file (the module)
				p += 8;
				int i = static_cast<int>(num(-1.0));
				int head = static_cast<int>(num(0.0));
				while (*p == ' ')
					p++;
				char from[9] = {};
				int n = 0;
				while (*p && *p != ' ' && *p != '\n') {
					if (n < 8)
						from[n++] = *p;
					p++;
				}
				if (i >= 0 && i < kSmpSlots) {
					engine.sampler.slot[i].head = head < 0 ? 0 : head;
					std::snprintf(engine.sampler.slot[i].from, sizeof(engine.sampler.slot[i].from), "%s", std::strcmp(from, "-") ? from : "");
				}
			}
			else if (!std::strncmp(p, "scene ", 6)) {
				p += 6;
				int i = static_cast<int>(num(-1.0));
				bool used = num(0.0) > 0.5;
				while (*p == ' ')
					p++;
				char name[9] = {};
				int n = 0;
				while (*p && *p != ' ' && *p != '\n') {
					if (n < 8)
						name[n++] = *p == '_' ? ' ' : *p;
					p++;
				}
				if (i < 0 || i >= kScenes)
					continue;
				epine::Scene& sc = scene[i];
				sc.used = used;
				std::snprintf(sc.name, sizeof(sc.name), "%s", std::strcmp(name, "-") ? name : "");
				for (int k = 0; k < P_COUNT; k++)
					sc.v[k] = clampParam(k, static_cast<float>(num(param(k).def)));
			}
			else if (!std::strncmp(p, "spad ", 5)) {
				p += 5;
				int i = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kScenes && trimRead(scene[i].kit, p))  // (lot 0812I, niveaux)
					continue;
				int pad = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kScenes && pad >= 0 && pad < kPads)
					p = soundRead(scene[i].kit.pad[pad], p);
			}
			else if (!std::strncmp(p, "sseq ", 5)) {
				p += 5;
				int i = static_cast<int>(num(-1.0));
				int r = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kScenes)
					seqRowRead(scene[i].seq, r, p);
			}
		}
		sceneNow = clampi(nowScene, -1, kScenes - 1);
		if (sceneNow >= 0 && !scene[sceneNow].used)
			sceneNow = -1;
		queued = -1;
		trimHeard = kit.trim;  // (lot 0812I, niveaux) heard at once, no glide from 1
		engine.padRack.loadUi(kit.inserts, sampleRate);
		ins.restart();  // (29/12) from its start, as a patch opened
		undo.clear();
		return true;
	}

	void status(char* buf, size_t size) const {
		int on = 0;
		for (const Sound& s : kit.pad)
			on += s.on;
		std::snprintf(buf, size, "%s%s  %d sounds  %s", sceneNow >= 0 ? scene[sceneNow].name : "custom", edited(false) ? "*" : "", on,
		              kGenNames[clampi(genStyle, 0, GS_COUNT - 1)]);
	}
};

}  // namespace pushepine
