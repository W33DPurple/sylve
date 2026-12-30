#pragma once
// Push ECORCE — the mastering of the rack, at the very end of the master,
// played from the Push. Pure C++17, no Rack dependency: tests/test_ecorce.cpp
// drives it with the host compiler; instruments/Ecorce.cpp is the Rack module.
//
// ECORCE sits after ORAGE on Push Core's master without a cable (the second
// place of core/MasterInsert.hpp), or anywhere with cables in IN L / R. The
// chain (Chain.hpp) is fixed: CUT (Altec 9067B) > EQ (API 550B) > GLUE (LA-2A)
// > LIMIT (Neve 2254) > safety ceiling, then the meter (BS.1770 loudness,
// true peak, gain reduction).
//
// The modes of every machine (pad rows counted from the bottom, row 1 = the
// lowest):
// NOTE (and Clip: ECORCE has no steps, Clip shows the same page)
//   pads, row 1      CUT | EQ | GLUE | LIMIT | MONO | BASSES | RESET | A/B.
//                    The four stages: tap = in / out (dark red = out). MONO,
//                    BASSES (a 150 Hz low-pass) and A/B (A = the input as it
//                    came, at the loudness of the master: louder does not
//                    pass for better): tap = on / off, hold = only while
//                    held. RESET: the integrated loudness and the highest
//                    true peak start again.
//   pads, rows 2-8   the meter, a column each: IN, OUT L, OUT R (peak, rows
//                    from -48 to -1 dBFS, the top one red), GLUE and LIMIT
//                    (gain reduction, from the top down: 0.5 to 9 dB), and
//                    the loudness against the target: MOMENTARY, SHORT,
//                    INTEGRATED (the row at the target lit green, the top one
//                    red: more than 1 LU over it). A tap on a column names it
//                    and gives its value.
//   encoders         INPUT, LO CUT, HI CUT, GLUE (peak reduction), AIR (the
//                    550B's high band), DRIVE, CEILING, OUTPUT; Shift = fine.
//   touch strip      ENERGY (0 = neutral, it stays where it is left): more
//                    glue, air, drive and width, each by its amount (MOD).
// TRACK: the same eight as faders, a column each (rows 1-8 its value).
// DEVICE: the eight tabs of every machine (core/Tabs.hpp): SOURCE (input,
//   width, balance, bass in mono), FILTRE (the 9067B), AMPLI (the LA-2A: in,
//   peak reduction, gain, mode, emphasis, mix), FX (the 550B: 1/2 the four
//   bands, frequency and gain; 2/2 in, the two shapes), MOD (ENERGY and what
//   it moves), PAS (dark: no steps), MACHINE (the 2254: in, drive, level,
//   recovery; safety, ceiling, target, output), + MESURE (the meter in
//   figures; encoders 7 TARGET, 8 A/B MATCH). Device again = the next
//   sub-page, Add Effect = FX.
// Everywhere: the row above the pads = the eight tabs (a press opens that
//   tab; on the tab shown: its next sub-page); the scene buttons = the eight
//   masters (CLUB, STREAM, CHILL, PSY LOUD, DUB, VINYL, LIVESAFE, BYPASS at
//   first): tap = on the next bar (stopped: now), Shift + tap = now, hold =
//   store (an empty master or the one that plays, never over another filled
//   one, the factory ones included: core/SceneHold.hpp), Delete + tap =
//   clear, Duplicate + tap = the master playing copied there. A master holds every control but ENERGY (the hand's). Undo =
//   sixteen levels, Shift + Undo = redo. User = the bank (the controls).
// The first line is the header of every machine: "ECORCE  3:CHILL  NOTE  A INS";
// its right half the loudness (S short term, I integrated), the true peak and
// the gain reduction.
// THE CHAIN OF THE MASTERS (2026-11-04, core/SceneChain.hpp, RACINE's
// gesture): a scene button held + another tapped = the master held chains to
// the other (the same pair again = off); after its bars, ECORCE recalls it by
// itself on the bar line, as a tap of its button would. A pass is one bar:
// Device > MACHINE 2/2 CHAIN (PAS stays dark: no steps), Next (the master that
// follows the one playing) and Bars (1-64). A master waiting by hand goes
// first. The next one of the master playing blinks yellow. Saved with the
// patch ("sceneChain"), in the Undo; Delete + scene takes its chain off,
// Duplicate + scene copies it. The panel: right click a master = "Chain to...".
// THE LIVE BATCH (2026-11-05, charter "Live rules"):
//   * a new ECORCE (and Initialize) starts on master 8, BYPASS, named: it
//     touches nothing until a master is chosen; an old patch loads as saved;
//   * the tabs say what they are: INPUT, CUT, GLUE, EQ, ENERGY, (PAS dark),
//     LIMIT, +MESURE (the same places, core::TabSet::names);
//   * Note's encoder 1 is TARGET (the loudness the meter aims at; Input is
//     on INPUT 1); the eight of Note are the LIVE page (core/Live.hpp);
//   * the master that plays: a tap = nothing (said), Shift + tap = recalled
//     again now (the edits dropped); Select + scene = recalled now; a scene
//     held + encoder 1 / 2 = Next / Bars of its chain (said while held);
//   * the true peak over 0 dBTP (held 1.5 s): ECORCE's button of the upper
//     row blinks red, whatever machine has the Push (Instrument::slotAlarm);
//   * the editor of the panel (core/Editor.hpp): every tab, its buttons.
// THE SOUND BATCH (2026-11-05, Chain.hpp, Ceiling.hpp):
//   * GLUE, encoder 7: SC HP, the LA-2A's side chain high-passed (off, 60,
//     90, 120, 150 Hz): the kick no longer pumps the glue;
//   * LIMIT 3/3 CEILING (after CHAIN, which stays 2/2): Safety, Ceiling,
//     CeilType (true pk: the look-ahead true-peak limiter, the default; soft
//     1x: the old ceiling), CeilRel (10, 30, 100, 300 ms, auto), Clip (0 to
//     +6 dB into the 4x clipper in front of the limiter; 0 = out).
// (v2 ECORCE / RECOLTE, 2026-11-23):
//   * LEARN: Shift + RESET (row 1, pad 7; the panel: Shift + click on RESET,
//     or the menu) listens to the master and sets INPUT so that the short
//     term loudness lands on TARGET (rounds of 3.5 s, at most five, the
//     slope of the glue and the limiter measured as it goes); one entry of
//     Undo; RESET or Shift + RESET again stops it; a master recalled, an
//     INPUT turned by hand, Undo stop it too. Refused on BYPASS (nothing to
//     push the level into). Block 4 of the first line shows it as it runs.
//   * BYPASS is still how a new ECORCE starts (it goes onto Core's master by
//     itself: a master chosen in its place would change the loudness of the
//     whole rack the moment the module is added). It is now said where one
//     looks: the header's badge BYPASS (when every stage is out and nothing
//     else moves the sound, whatever the master is named), the panel's line
//     "BYPASS: touches nothing, pick a master".
//   * With every stage out (CUT, EQ, GLUE, MULTI, LIMIT, Safety), ENERGY no
//     longer moves anything: before, the strip (or Session's ENERGY) still
//     gave up to +2 dB of level and 15 % of width through a BYPASS master.
// (lot 0812, the force of the master):
//   * a new ECORCE (and Initialize) starts on a GEN of kStartStyle, LEARN
//     on: it waits for the sound, then sets the level in three rounds. An
//     old patch loads as saved (its BYPASS included: the Rack params and the
//     "state" are read over the start). Undo, or Delete + New = master 8
//     BYPASS. On BYPASS (every stage out) Core keeps its makeup of +4 dB
//     (core/MasterInsert.hpp postMasters): before, an ECORCE on BYPASS cut 4 dB
//     from the whole rack;
//   * the LEARN that follows a GEN lowers OUTPUT, not INPUT: the glue and the
//     2254 keep the work the style gave them (INPUT down 5 to 12 dB took the
//     style away). Above TARGET: OUTPUT down; under it: OUTPUT back to the
//     GEN's, then INPUT up. LEARN by hand (Shift + RESET) still sets INPUT;
//   * DELTA (Shift + A/B) said: pad A/B red, badge DELTA, the panel; off when
//     the Push goes to another machine;
//   * MUTATE sets the anchor as GEN does (Delete + New = what played before
//     the variations); Delete + New stops LEARN and glides; LEARN stops
//     wherever INPUT or OUTPUT is set (Browse, User, the panel, the knobs).
// (lot 9):
//   * EQ 2/2: 7 = EQ M/S (the four bands on the whole, the middle or the
//     sides), 8 = RefMatch;
//   * +METER 2/2: the reference (Reference.hpp; the file is dropped on the
//     panel). 1 Hear = in the place of the master, at its loudness, 2 RefMatch =
//     how much of the tone correction, 3 Measure (a turn) = MATCH measured
//     again. RefMatch turned up when nothing was measured yet measures first;
//   * the panel's graph (Scope.hpp, Response.hpp): fed only while it is watched.
// (lot 10):
//   * EQ 3/8 to 8/8: the six precise bands (Peq.hpp), one a page: Type, Freq, Gain, Q, Part
//     (stereo, mid, sides), Dyn and Thr (0 dB = still), Listen = that band alone (not a control:
//     it goes with the page, and with the Push);
//   * LIMIT 3/3: CeilType's four new ceilings (Finish.hpp), CeilLink;
//   * GEN listens (Ear.hpp): what comes in is measured while its LEARN runs, and corrected by the first
//     four precise bands, PUSH, the width and the bass in mono, in the GEN's entry of Undo;
//   * +METER 3/3: the loudness range, PLR, PSR, what three ways of playing it will do to its level.
#include "../Machine.hpp"
#include "../../core/Editor.hpp"
#include "../../core/Guide.hpp"
#include "../../core/RackXfade.hpp"  // (lot1512 surface) the rack crossfader
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"  // (patterns32) 32 masters, the rack page on the buttons
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#include "../../core/ModSpan.hpp"  // (lot 10) CeilType grew
#include "Chain.hpp"
#include "Ear.hpp"  // (lot 10) GEN listens
#include "Reference.hpp"  // (lot 9)
#include "Scope.hpp"
#include "Styles.hpp"  // (v2 styles melo) GEN: a master in a style
#include "../../core/StylePages.hpp"  // (v4 balayage) New held + Left / Right: the page of styles
#include "../../core/StripDose.hpp"  // (corrjeu) the strip at rest

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace pushecorce {

using namespace ecorce;
using machine::Context;
using push::ButtonColor;
using push::Led;
using push::PushColor;

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

enum Mode { MODE_NOTE, MODE_TRACK, MODE_COUNT };
/// Row 1 of the pads.
enum Tool { T_CUT, T_EQ, T_GLUE, T_LIMIT, T_MONO, T_BASS, T_RESET, T_AB, T_COUNT };
constexpr const char* kToolNames[T_COUNT] = {"CUT", "EQ", "GLUE", "LIMIT", "MONO", "LOWS", "RESET", "A/B"};
/// The stage a tool switches (its IN param), -1 = a listening aid.
constexpr int kToolParam[T_COUNT] = {P_CUT_IN, P_EQ_IN, P_GLUE_IN, P_LIM_IN, -1, -1, -1, -1};
/// The meter columns (rows 2-8).
enum MeterCol { M_IN, M_OUTL, M_OUTR, M_GLUE, M_LIM, M_MOM, M_SHORT, M_INT, M_COUNT };
constexpr const char* kMeterNames[M_COUNT] = {"IN", "OUT L", "OUT R", "GLUE GR", "LIM GR", "MOMENT", "SHORT", "INTEGR"};
/// The eight on the encoders (Note) and the faders (Track).
/// (2026-11-05) TARGET in the place of Input (Input stays on INPUT 1).
constexpr int kMain[push::kEncoders] = {P_TARGET, P_CUT_LO, P_CUT_HI, P_GLUE_PEAK, P_EQ_G4, P_DRIVE, P_CEIL, P_OUT};
constexpr const char* kMainNames[push::kEncoders] = {"Target", "LoCut", "HiCut", "Glue", "Air", "Push", "Ceiling", "Output"};  // (v1 cohérence) PUSH, once Drive: DRIVE = a saturation elsewhere
/// (2026-11-05) The master a new ECORCE starts on: BYPASS (the eighth).
/// (lot 0812) Still recalled first (Undo, Delete + New go back to it); then a GEN.
constexpr int kStartMaster = 7;
/// (lot 0812) The style of a new ECORCE's GEN (Styles.hpp).
constexpr int kStartStyle = styles::MS_FULLON;
constexpr float kHoldSeconds = core::kSceneStoreSeconds;  // a scene button held that long stores
constexpr float kTapSeconds = 0.3f;                       // a listening pad held longer: only while held
/// Peak meter rows (dBFS), gain reduction rows (dB, from the top), loudness
/// rows (LU from the target).
constexpr float kPeakRows[7] = {-48.f, -36.f, -24.f, -18.f, -12.f, -6.f, -1.f};
constexpr float kGrRows[7] = {0.5f, 1.f, 2.f, 3.f, 4.5f, 6.f, 9.f};
constexpr float kLuRows[7] = {-18.f, -12.f, -8.f, -5.f, -3.f, -1.f, 1.f};

// --- the Device tabs (the unified charter, § 1) -------------------------------------------
// (2026-11-04) MACHINE 2/2 CHAIN: the chain of the masters, Next and Bars
// (no param: Surface::chainTurn). DP_MESURE moved one on: the pages are not saved.
// (2026-11-05) The real names over the same places (the fingers' memory).
// (v10 console, pass 2) PAS (dark before) = GEN: Style on encoder 1, Mutate on 8, as the
// charter's GEN pages. The pages after it moved one on: they are not saved.
constexpr const char* kTabTitles[core::TAB_COUNT] = {"INPUT", "CUT", "GLUE", "EQ", "ENERGY", "GEN", "LIMIT", "+"};
// (2026-11-05, the sound batch) LIMIT 3/3 CEILING: the last stage.
// (2026-11-18, SONS4) GLUE 2/2 MULTI: the multiband compressor.
// (lot2012 console2) GLUE 3/3 BUS: the VCA bus compressor (GLUE MODE VCA).
// (lot 10) EQ 3/8 to 8/8: the precise bands; +METER 3/3: the figures of the piece.
constexpr core::TabSet kTabs = {{1, 1, 3, 8, 1, 1, 3, 3}, "METER", kTabTitles};  // (lot 9) +METER 2/2: the reference
constexpr int kDevPages = 21;
enum DevPage { DP_NONE, DP_SOURCE, DP_FILTRE, DP_AMPLI, DP_MULTI, DP_BUS, DP_FX1, DP_FX2, DP_PQ1, DP_PQ6 = DP_PQ1 + kPeqBands - 1, DP_MOD, DP_GEN, DP_MACHINE, DP_CHAIN, DP_CEIL, DP_MESURE, DP_REF, DP_FIGURES, DP_COUNT };
static_assert(DP_COUNT == kDevPages + 1, "a page a line of kPageSlots");
#define PQ_PAGE(k) {peqParam(k, PQ_TYPE), peqParam(k, PQ_FREQ), peqParam(k, PQ_GAIN), peqParam(k, PQ_Q), peqParam(k, PQ_PART), peqParam(k, PQ_DYN), peqParam(k, PQ_THR), -1}
enum ChainCtl { CH_NEXT, CH_BARS, CH_COUNT };
constexpr const char* kChainCtlNames[CH_COUNT] = {"Next", "Bars"};
constexpr int kPageSlots[DP_COUNT][push::kEncoders] = {
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{P_INPUT, P_WIDTH, P_BALANCE, P_MONOBASS, P_WID_LO, P_WID_HI, P_WID_LOX, P_WID_HIX},  // (lot2012 console2) 5-8: the widths of the lows and highs
	{P_CUT_IN, P_CUT_LO, P_CUT_HI, -1, -1, -1, -1, -1},
	{P_GLUE_IN, P_GLUE_PEAK, P_GLUE_GAIN, P_GLUE_MODE, P_GLUE_EMPH, P_GLUE_MIX, P_GLUE_SCHP, -1},
	// (2026-11-18, SONS4) GLUE 2/2 MULTI.
	{P_MB_IN, P_MB_DEPTH, P_MB_TIME, P_MB_STYLE, P_MB_LOX, P_MB_HIX, P_MB_LOW, P_MB_HIGH},
	// (lot2012 console2) GLUE 3/3 BUS: the mode (VCA puts it in), its law, the make-up, the mix, the SC HP it shares.
	{P_GLUE_MODE, P_BUS_THR, P_BUS_RATIO, P_BUS_ATK, P_BUS_REL, P_GLUE_GAIN, P_GLUE_MIX, P_GLUE_SCHP},
	{P_EQ_F1, P_EQ_G1, P_EQ_F2, P_EQ_G2, P_EQ_F3, P_EQ_G3, P_EQ_F4, P_EQ_G4},
	{P_EQ_IN, P_EQ_LOSHELF, P_EQ_HISHELF, P_DEQ_FREQ, P_DEQ_THR, P_DEQ_DEPTH, P_EQ_MS, P_RM_AMT},  // (lot2012 console2) 4-6: the dynamic EQ
	PQ_PAGE(0), PQ_PAGE(1), PQ_PAGE(2), PQ_PAGE(3), PQ_PAGE(4), PQ_PAGE(5),  // (lot 10) 8: Listen (not a control)
	{P_ENERGY, P_NRG_GLUE, P_NRG_AIR, P_NRG_DRIVE, P_NRG_WIDTH, -1, -1, -1},
	// (v10, pass 2) GEN: Style, Mutate (not controls).
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{P_LIM_IN, P_DRIVE, P_LIM_LEVEL, P_LIM_REC, P_SAFE, P_CEIL, P_TARGET, P_OUT},
	// MACHINE 2/2 CHAIN: Next, Bars (not controls).
	{-1, -1, -1, -1, -1, -1, -1, -1},
	// (2026-11-05) LIMIT 3/3 CEILING.
	{P_SAFE, P_CEIL, P_CEIL_TYPE, P_CEIL_REL, P_CLIP, P_DRV_TYPE, P_CEIL_LINK, -1},  // (lot2012 console2) 6: the drive circuit
	// MESURE: columns 1-6 are figures of the meter, not controls.
	{-1, -1, -1, -1, -1, -1, P_TARGET, P_MATCH},
	// (lot 9) +METER 2/2: 1 Hear, 3 Measure (not controls), 4-7 figures.
	{-1, P_RM_AMT, -1, -1, -1, -1, -1, -1},
	// (lot 10) +METER 3/3: figures.
	{-1, -1, -1, -1, -1, -1, P_TARGET, P_CEIL},
};
#undef PQ_PAGE
/// (lot 10) The precise band of a page, -1 = none.
constexpr int bandOfPage(int page) { return page >= DP_PQ1 && page <= DP_PQ6 ? page - DP_PQ1 : -1; }
constexpr int kListenEnc = 7;

// --- (2026-11-05) the LIVE page and the editor: the settings of the tabs ------------------
/// The keys of the controls (the patch's "live", the editor).
inline void controlKey(int id, char* out, size_t size) {
	if (id >= P_PQ1 && id < P_COUNT) {  // (lot 10) "PQ3_FREQ"
		static const char* const f[kPqFields] = {"TYPE", "FREQ", "GAIN", "Q", "PART", "DYN", "THR"};
		std::snprintf(out, size, "PQ%d_%s", (id - P_PQ1) / kPqFields + 1, f[(id - P_PQ1) % kPqFields]);
		return;
	}
	static const char* const k[P_PQ1] = {
		"INPUT", "WIDTH", "BALANCE", "MONOBASS", "CUT_IN", "CUT_LO", "CUT_HI", "GLUE_IN", "GLUE_PEAK", "GLUE_GAIN", "GLUE_MODE", "GLUE_EMPH", "GLUE_MIX",
		"EQ_IN", "EQ_F1", "EQ_G1", "EQ_F2", "EQ_G2", "EQ_F3", "EQ_G3", "EQ_F4", "EQ_G4", "EQ_LOSHELF", "EQ_HISHELF", "ENERGY", "NRG_GLUE", "NRG_AIR",
		"NRG_DRIVE", "NRG_WIDTH", "LIM_IN", "DRIVE", "LIM_LEVEL", "LIM_REC", "SAFE", "CEIL", "TARGET", "OUT", "MATCH",
		"GLUE_SCHP", "CEIL_TYPE", "CEIL_REL", "CLIP",
		"MB_IN", "MB_DEPTH", "MB_TIME", "MB_STYLE", "MB_LOX", "MB_HIX", "MB_LOW", "MB_HIGH",
		"BUS_THR", "BUS_RATIO", "BUS_ATK", "BUS_REL", "WID_LO", "WID_HI", "WID_LOX", "WID_HIX",  // (lot2012 console2)
		"DEQ_FREQ", "DEQ_THR", "DEQ_DEPTH", "DRV_TYPE",
		"EQ_MS", "RM_AMT", "RM_B1", "RM_B2", "RM_B3", "RM_B4", "RM_B5", "RM_B6", "RM_B7", "RM_B8", "RM_B9",  // (lot 9)
		"CEIL_LINK"};
	std::snprintf(out, size, "%s", id >= 0 && id < P_PQ1 ? k[id] : "");
}
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	(void) el;
	int id = page > 0 && page < DP_COUNT && enc >= 0 && enc < push::kEncoders ? kPageSlots[page][enc] : -1;
	if (id < 0 || id >= P_COUNT)
		return false;
	const ParamDef& d = param(id);
	char key[24];
	controlKey(id, key, sizeof(key));
	m.set(key, "", d.shortName, id, d.min, d.max, stepped(id));
	return true;
}
/// ECORCE has no MOD jacks: the table is the list of its settings, for the
/// LIVE page (LEARN, the menu, the patch's keys) and the editor.
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 1, describeControl);
		core::modGrown(t, [](int ref) { return ref == P_CEIL_TYPE; }, 2);  // (lot 10) a route of before moves it as before
		t.setNaturals(nullptr, 0, false);
		return &t;
	}();
	return *table;
}
/// The editor's refs past the params: the chain of the master playing (MACHINE 2/2).
constexpr int kEditChain = P_COUNT;  // + CH_NEXT, CH_BARS
constexpr int kEditGenStyle = kEditChain + CH_COUNT, kEditGenMutate = kEditGenStyle + 1,  // (v10, pass 2)
	kEditRefHear = kEditGenMutate + 1,  // (lot 9)
	kEditListen = kEditRefHear + 1, kEditEnd = kEditListen + kPeqBands;  // (lot 10)
constexpr int kGenStyleEnc = 0, kGenMutateEnc = 7;
constexpr int kRefHearEnc = 0, kRefMeasureEnc = 2;  // (lot 9)
inline void editorBuild(core::EditorTable& t) {
	t.build(kTabs, 1, [](int page, int enc, int el, core::EditCell& c) {
		if (page == DP_GEN) {  // (v10, pass 2)
			if (enc == kGenStyleEnc)
				c.t.set("GEN_STYLE", "", "Style", kEditGenStyle, 0.f, static_cast<float>(styles::MS_COUNT - 1), true);
			else if (enc == kGenMutateEnc)
				c.t.set("GEN_MUTATE", "", "Mutate", kEditGenMutate, 0.f, 1.f, false);
			else
				return false;
			c.def = enc == kGenMutateEnc ? 0.35f : 0.f;
			c.turned = true;
			return true;
		}
		if (page == DP_REF && enc == kRefHearEnc) {  // (lot 9) MATCH is a button of the tab
			c.t.set("REF_HEAR", "", "Hear", kEditRefHear, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		}
		if (bandOfPage(page) >= 0 && enc == kListenEnc) {  // (lot 10)
			char key[16];
			std::snprintf(key, sizeof(key), "PQ%d_LISTEN", bandOfPage(page) + 1);
			c.t.set(key, "", "Listen", kEditListen + bandOfPage(page), 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		}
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
		if (!describeControl(page, enc, el, c.t))
			return false;
		c.def = param(c.t.ref).def;
		if (c.t.ref == P_LIM_LEVEL)
			c.turned = true;  // seventeen half decibels: a knob
		return true;
	});
	t.setElement(0, "");
	t.setPage(DP_CHAIN, core::EP_CELLS, "LIMIT:CHAIN");
	t.setPage(DP_REF, core::EP_CELLS, "+METER:REF");  // (lot 9)
	for (int k = 0; k < kPeqBands; k++) {  // (lot 10)
		char title[16];
		std::snprintf(title, sizeof(title), "EQ:BAND P%d", k + 1);
		t.setPage(DP_PQ1 + k, core::EP_CELLS, title);
	}
	t.linkMods(modTable());
}
/// The buttons of the panel's editor: row 1 of the pads, the bank.
enum PanelAction {
	PA_TOOL,                   // PA_TOOL + t: pad t of row 1 (a click is a tap); lit = in / on
	PA_USER_SAVE = PA_TOOL + 8,  // User
	PA_GEN,     // (v10, pass 2) Shift + New: a master of the style shown
	PA_MUTATE,  // New
	PA_ANCHOR,  // Delete + New: back to before the GENs
	PA_REF_HEAR,   // (lot 9) the reference in the place of the master
	PA_REF_MATCH,  // the tone measured against it
	PA_LISTEN,     // (lot 10) PA_LISTEN + k: the precise band k alone; + kPeqBands: none
	PA_LISTEN_OFF = PA_LISTEN + kPeqBands,
	PA_NAME,  // (app) the name of the master that plays: `b` = its first four letters, PA_NAME + 1 the four others, and it is written
	PA_COUNT = PA_NAME + 2
};

/// A loudness in five characters ("-13.8", "--").
inline void luText(float lufs, char* out, size_t size) {
	if (lufs <= kNoLoudness + 1.f)
		std::snprintf(out, size, "--");
	else
		std::snprintf(out, size, "%.1f", static_cast<double>(lufs));
}

struct Surface {
	Chain chain;
	Settings set;
	Monitor mon;
	ecorce::Scene scene[kScenes];
	int sceneNow = -1, queued = -1;
	int mode = MODE_NOTE;
	bool shift = false, deleteHeld = false, duplicateHeld = false;
	bool running = false, insert = false;
	bool dirty = false;  // the controls moved here: the module writes its params
	bool stripTouched = false;
	float rackOffset = 0.f;  // the rack's ENERGY (Session), -1..+1
	float cvEnergy = 0.f;    // the ENERGY jack (+-10 V = +-1)
	int touched = -1;
	// The listening pads: held since when, and whether the press turned them on.
	float toolFor[T_COUNT] = {};
	bool toolDown[T_COUNT] = {}, toolTurnedOn[T_COUNT] = {};
	float sceneHeld[kScenes] = {};
	bool sceneFull[kScenes] = {};  // (2026-12-01) held on another filled scene: nothing stored, nothing at its release
	bool sceneDown[kScenes] = {}, sceneStored[kScenes] = {}, sceneTaken[kScenes] = {};
	// (2026-11-04) The chain of the masters: the table (the patch, the Undo),
	// the bar line its count starts from (-1: the next one); a master stored
	// by a hold that turns into a chain gesture gets back what it held.
	core::SceneChain<kScenes> sceneChain;
	int64_t chainOrigin = -1;
	ecorce::Scene sceneBefore[kScenes];
	int nowBefore[kScenes] = {};
	int64_t tickNow = 0;
	int devPage = 0;
	core::TabNav nav;
	core::Guide guide;
	// (2026-11-05) The live batch: a scene held whose chain the encoders
	// turned, the LIVE page, the editor of the panel.
	bool sceneTurned[kScenes] = {};
	core::Live liveSet;
	core::EditorLink editor;
	bool userSaveAsked = false;
	// (2026-11-05) MOD by gesture (core/ModIn.hpp): no jacks, only the routes;
	// ECORCE has no LFO, they take a sine of one bar at the tempo. `played` =
	// the controls with the routes on (the knobs do not move).
	core::ModIn mod;
	core::ModLfo routeLfo;
	Settings played;
	// (lot 9) The reference; the tone of the master for MATCH (measured only while there is
	// one); what the panel's graph draws.
	Reference ref;
	ToneBank tone;
	ScopeFeed scope;
	float refOurs = kNoLoudness, refGain = 0.f;  // the loudness of the master (LUFS, slow), the gain of the reference
	int refTick = 0;
	double sinceTick = 0.0;                      // seconds since onTick()
	float tempoNow = 120.f;                      // the module gives it
	std::atomic<float> seekAsk{-1.f};            // the panel: a click on its wave
	/// What Undo keeps: every control and the eight masters.
	struct State {
		Settings set;
		ecorce::Scene scene[kScenes];
		int sceneNow;
		core::SceneChain<kScenes> chain;  // (2026-11-04) the table only
		core::LiveAssign live;            // (2026-11-05) the LIVE page
		core::ModAssign mod;              // (2026-11-05) the routes of MOD
	};
	core::UndoStack<State> undo;
	State scratch;
	// The bank (User): the controls.
	Settings userSnap, userIn;
	char userName[9] = {};
	// What the panel draws (UI thread): published at each redraw.
	struct Shown {
		float in = 0.f, out[2] = {}, glueGr = 0.f, limGr = 0.f, ceilGr = 0.f;
		float mom = kNoLoudness, shortTerm = kNoLoudness, integrated = kNoLoudness, target = -14.f;
		float tp = kNoLoudness, tpMost = kNoLoudness, matchDb = 0.f, energy = 0.f;
		int sceneNow = -1, queued = -1;
		int8_t chainNext[kScenes] = {};  // (2026-11-04) for the panel ((patterns32) written at each publish)
		uint32_t used = 0;  // (patterns32) the 32
		bool before = false, mono = false, bass = false, insert = false;
		bool stage[4] = {};
		bool bypass = false;  // (v2) bypassed()
		int8_t learn = -1;    // (v2) the round of LEARN, -1 = not learning
		bool learnOut = false;  // (lot 0812) LEARN moves OUTPUT (after a GEN)
		bool delta = false;     // (lot 0812) DELTA on
		bool ref = false;       // (lot 9) the reference heard; its bars on the rack's; the loudness of the master beside its own
		bool refBars = false;
		float ours = kNoLoudness, toneFor = 0.f, dynCut = 0.f, sampleRate = 48000.f;
		EngineParams engine;    // (lot 9) what the engines play: MOD and ENERGY in
		int8_t listen = -1;     // (lot 10) the precise band heard alone
		float peqMove[kPeqBands] = {};  // what the dynamic ones do now, dB
		float range = 0.f, plr = 0.f, psr = 0.f;
		char name[kScenes][9] = {};
	};
	Shown shown[2];
	std::atomic<int> shownFront{0};

	/// (2026-11-17) load() moved the master that plays to today's (factoryUpdate()):
	/// the module moves its knobs the same way (updatePanel()).
	bool updatedNow = false;
	int loadedVersion = 3;  // (FIX5) the line's version: 1 before 17/11, 2 before 19/11
	void updatePanel(float* v) const {
		if (!updatedNow || sceneNow < 0)
			return;
		if (loadedVersion <= 1)
			ecorce::factoryUpdate(scene[sceneNow].name, v);
		if (loadedVersion <= 2)
			ecorce::factoryUpdate5(scene[sceneNow].name, v);  // (FIX5)
	}

	Surface() {
		for (int i = 0; i < kScenes; i++)  // (patterns32) the factory in A1-A8, B-D empty
			if (i < 8)
				presetScene(i, scene[i]);
			else
				scene[i] = ecorce::Scene();
		modTable();               // (2026-11-05) built here, not on the audio thread
		editor.showChains(true);  // the panel's "Chain to..."
	}
	/// (2026-11-05) A new ECORCE (the module's constructor, Initialize): on
	/// BYPASS, named, recalled (ENERGY stays the hand's). No Undo: a start.
	void startBypass() {
		recall(kStartMaster);
		queued = -1;
	}
	/// (lot 0812) A new ECORCE (the module's constructor, Initialize): BYPASS
	/// recalled (what Undo and Delete + New go back to), then a GEN of
	/// kStartStyle, its LEARN waiting for the sound. An old patch is read over
	/// it (load() stops the LEARN).
	void startFresh() {
		startBypass();
		genQueued = false;
		bool was = running;
		running = false;  // now, not on a bar
		genMasterPress(kStartStyle, false);  // the initial master has no earlier level
		running = was;
		learnWait = true;  // a rack that is silent now: LEARN when it plays
		learnRound = -1;
		learnAuto = false;
	}

	void setSampleRate(float sr) {
		chain.setSampleRate(sr);
		tone.setSampleRate(sr);  // (lot 9)
		ear.setSampleRate(sr);   // (lot 10)
	}

	// --- (lot 10) a precise band alone, the ear of GEN ---------------------------------------------
	/// The band `k` alone (-1 = the master again). One that is off is not there to be heard.
	void listenTo(int k) {
		if (k >= 0 && (set.step(peqParam(k, PQ_TYPE)) == PQT_OFF || !set.on(P_EQ_IN))) {
			guide.say(set.on(P_EQ_IN) ? "P%d is off: Type first" : "P%d: the EQ is OUT", k + 1);
			k = -1;
		}
		else if (k != mon.listen)
			guide.say(k >= 0 ? "LISTEN: band P%d alone" : "LISTEN off", k + 1);
		mon.listen = k;
	}
	Ear ear;
	char earSaid[40] = {};
	bool earOn = false;  // it measures what comes in, for the GEN that plays
	/// The GEN's first measure is due: what the mix lacks, put in the controls (the GEN's own entry of Undo).
	void earApply() {
		if (!earOn)
			return;
		earOn = false;
		const EarReading now = ear.read();
		if (now.seconds >= 3.f && earCorrect(now, genStyle, genSeed, set, earSaid, sizeof(earSaid)))
			dirty = true;
	}

	// --- (lot 9) the reference, MATCH ----------------------------------------------------------
	/// The place in the bar of the rack now, 0..1.
	double barPhase() const {
		const double bar = core::meter::ticksPerBar(), t = core::meter::tickInBar(tickNow) + std::min(1.0, sinceTick * tempoNow * 24.0 / 60.0);
		return bar > 0.0 ? t / bar : 0.0;
	}
	/// The length of a bar in the reference's frames when its bars can fall on the rack's, else 0.
	double refBar() const { return running && core::meter::ticksPerBar() == 96 ? ref.barFrames(tempoNow) : 0.0; }
	void refAlign(double over) {
		const double bar = refBar();
		if (bar > 0.0 && std::fabs(ref.drift(barPhase(), bar)) > over)
			ref.align(barPhase(), bar);
	}
	void refHear(bool on) {
		if (on == mon.ref)
			return;
		if (on && !ref.sound()) {
			guide.say("REF: drop a WAV on the panel");
			return;
		}
		mon.ref = on;
		if (on) {
			refAlign(0.0);
			refGain = refGainWanted();
			guide.say("REF: %.18s", ref.sound()->name.c_str());
		}
		else
			guide.say("REF off: THE MASTER");
	}
	/// What brings the reference to the loudness of the master (to TARGET before anything was heard), in dB.
	float refGainWanted() const {
		const RefSound* s = ref.sound();
		if (!s || s->lufs <= Loudness::kLowest)
			return 0.f;
		const float d = (refOurs > -60.f ? refOurs : set.v[P_TARGET]) - s->lufs;
		return d < -24.f ? -24.f : (d > 24.f ? 24.f : d);
	}
	/// Before the chain, at every sample: the reference taken, its sample.
	void refStep(float sampleRate) {
		if (ref.take()) {
			tone.restart();
			if (!ref.sound())
				mon.ref = false;
			else if (mon.ref)
				refAlign(0.0);
		}
		if (seekAsk.load(std::memory_order_relaxed) >= 0.f) {
			ref.seek(seekAsk.exchange(-1.f, std::memory_order_acq_rel));
			refAlign(0.0);
		}
		if (!mon.ref && chain.gRef.now <= 0.f)
			return;
		ref.next(sampleRate, mon.refL, mon.refR);
		const float g = dbToGain(refGain);
		mon.refL *= g;
		mon.refR *= g;
	}
	/// After it: the loudness and the tone of the master, for the reference.
	void refListen(float sampleRate) {
		if (!ref.sound())
			return;
		if (!chain.doze.asleep)
			tone.process(chain.tapOut[0], chain.tapOut[1]);
		if (--refTick > 0)
			return;
		refTick = static_cast<int>(0.1f * sampleRate);
		const float now = chain.outMeter.shortTerm();
		if (now > -50.f)  // slowly, a break more slowly still: the reference does not move with every fill
			refOurs = refOurs <= -60.f ? now : refOurs + (now > refOurs - 8.f ? 0.05f : 0.01f) * (now - refOurs);
		refGain += 0.2f * (refGainWanted() - refGain);
	}
	/// MATCH: the nine bands from what was heard of the master and the reference's; one entry of
	/// Undo (`kept` false: the gesture of RefMatch has it). False: it cannot, and it is said.
	bool matchPress(bool kept = true) {
		const RefSound* s = ref.sound();
		if (!s) {
			guide.say("MATCH: drop a reference first");
			return false;
		}
		if (tone.seconds() < 2.f) {
			guide.say("MATCH: let the rack play 2 s");
			return false;
		}
		if (kept)
			keepText("MATCH");
		float ours[kMatchBands], now[kMatchBands], to[kMatchBands];
		for (int i = 0; i < kMatchBands; i++) {
			ours[i] = tone.db(i);
			now[i] = set.v[P_RM_AMT] * set.v[P_RM_B1 + i];
		}
		matchGains(ours, s->tone, now, chain.sampleRate, to);
		int most = 0;
		for (int i = 0; i < kMatchBands; i++) {
			set.v[P_RM_B1 + i] = to[i];
			if (std::fabs(to[i]) > std::fabs(to[most]))
				most = i;
		}
		if (kept && set.v[P_RM_AMT] < 0.01f)
			set.v[P_RM_AMT] = 0.5f;
		tone.restartMean();  // heard again with the correction in: another MATCH goes on from there
		dirty = true;
		guide.say("MATCH: %s %+.1f dB at most", kMatchNames[most], static_cast<double>(to[most]));
		return true;
	}
	bool matchMeasured() const {
		for (int i = 0; i < kMatchBands; i++)
			if (set.v[P_RM_B1 + i] != 0.f)
				return true;
		return false;
	}
	/// RefMatch turned up with nothing measured yet: measured first.
	void matchTurned(int id) {
		if (id == P_RM_AMT && set.v[P_RM_AMT] > 0.f && !matchMeasured())
			matchPress(false);
	}

	// --- (v2, 2026-11-23) BYPASS said, LEARN ------------------------------------------------
	/// Every stage out: CUT, EQ, GLUE, MULTI, LIMIT and the safety ceiling.
	bool stagesOut() const {
		return !set.on(P_CUT_IN) && !set.on(P_EQ_IN) && !set.on(P_GLUE_IN) && !set.on(P_MB_IN) && !set.on(P_LIM_IN) && !set.on(P_SAFE)
		       && !(set.v[P_RM_AMT] > 0.f && matchMeasured());  // (lot 9)
	}
	/// ECORCE touches nothing: every stage out and every gain, the width, the
	/// balance and the bass in mono at rest (the factory BYPASS).
	bool bypassed() const {
		auto zero = [this](int id) { return std::fabs(set.v[id]) < 1e-4f; };
		return stagesOut() && zero(P_INPUT) && zero(P_OUT) && zero(P_DRIVE) && zero(P_BALANCE) && std::fabs(set.v[P_WIDTH] - 1.f) < 1e-4f
		       && set.step(P_MONOBASS) == 0;
	}
	static constexpr float kLearnRoundSeconds = 3.5f;  // the short term (3 s) and the glide
	static constexpr int kLearnRounds = 5;             // measures at most
	static constexpr float kLearnClose = 0.5f;         // LU: close enough
	int learnRound = -1;                               // -1 = not learning
	float learnFor = 0.f;
	float learnPrevIn = 0.f, learnPrevOut = 0.f;
	bool learnHasPrev = false;
	bool learnRan = false;  // the transport ran during this LEARN: a Stop makes it wait
	// (v10 console, pass 2) LEARN by itself after a GEN that plays: the GEN
	// wrote its TARGET, not the INPUT that reaches it (up to 5 LU over it with
	// a rack at -13 LUFS). After the GEN's glide, three measures at most, in the
	// GEN's entry of Undo; INPUT turned, a master, an Undo or a click on LEARN end it.
	bool learnAuto = false;
	// (lot 0812) LEARN on a fresh machine moves OUTPUT (after the glue and the
	// 2254: the style keeps its work), INPUT only to come up to TARGET once
	// OUTPUT is back to the GEN's. learnParam: what the round moves.
	int learnParam = P_INPUT;
	float learnOutAtGen = 0.f;  // OUTPUT as the GEN made it
	bool learnWait = false;     // (lot 0812) a new ECORCE: LEARN starts when sound comes
	static constexpr int kLearnAutoRounds = 4;     // (lot 9) 3 before
	static constexpr float kLearnAutoGlide = 1.f;  // INPUT comes over, no jump in the set
	/// (lot 9) OUTPUT takes 4 dB of the way down, INPUT the rest: with a rack louder than the style
	/// expects, OUTPUT alone went down by 8 dB behind a chain pushed as hard: a master crushed (5.9 dB
	/// of crest) whose peaks stopped 5 dB under the ceiling, and quieter than its TARGET.
	static constexpr float kLearnOutMost = 4.f;
	bool learning() const { return learnRound >= 0; }
	// A style changes the character of the master. Keep the gain heard just
	// before GEN, even across a stop. Compare energies, never individual peaks.
	// Only the first seconds of signal set the controls. Later dynamics are free.
	double lastIn = 0., lastOut = 0., blockIn = 0., blockOut = 0.;
	float keepGain = 0.f;
	int blockFrames = 0, matchedBlocks = 0;
	bool matchGen = false;
	void matchOutput(float delta) {
		// Prefer OUTPUT so the glue and the drive still see the style's levels.
		const float want = set.v[P_OUT] + delta;
		set.v[P_OUT] = std::clamp(want, param(P_OUT).min, param(P_OUT).max);
		set.v[P_INPUT] = std::clamp(set.v[P_INPUT] + (want - set.v[P_OUT]), param(P_INPUT).min, param(P_INPUT).max);
		dirty = true;
	}
	void measureGain() {
		const float* x = chain.tapIn;
		const float* y = chain.tapOut;
		blockIn += x[0] * x[0] + x[1] * x[1];
		blockOut += y[0] * y[0] + y[1] * y[1];
		if (++blockFrames < chain.sampleRate * 0.1f)
			return;
		const bool signal = blockIn > blockFrames * 1e-5 && blockOut > blockFrames * 1e-5;
		if (signal) {
			lastIn = lastIn * 0.8 + blockIn;
			lastOut = lastOut * 0.8 + blockOut;
			if (matchGen && matchedBlocks < 24) {
				const float gap = keepGain - 10.f * std::log10(float(lastOut / lastIn));
				if (std::fabs(gap) > 0.15f)
					matchOutput(std::clamp(gap * 0.45f, -3.f, 3.f));
				++matchedBlocks;
			}
		}
		blockFrames = 0;
		blockIn = blockOut = 0.;
	}
	void learnAfterGen() {
		learnStop();
		chain.carryLimit(4.f * kGenGlideSeconds);  // (lot 9)
		learnOutAtGen = set.v[P_OUT];
		if (stagesOut())
			return;  // a sleeping chain starts measuring when the signal returns
		learnAuto = true;
		earOn = true;  // (lot 10)
		ear.restart();
		learnRound = 0;
		learnFor = -kGenGlideSeconds;  // the levels come over first
		learnHasPrev = false;
		learnRan = running;
		learnParam = P_OUT;
	}
	/// (lot 0812) A new ECORCE waiting for the sound: three seconds of it in
	/// (the short term), then the LEARN after a GEN.
	void learnWaitStep() {
		if (!learnWait || learning() || chain.doze.asleep || chain.inMeter.shortTerm() <= -60.f)
			return;
		learnWait = false;
		if (stagesOut())
			return;
		learnOutAtGen = set.v[P_OUT];
		learnAuto = true;
		earOn = true;  // (lot 10)
		ear.restart();
		learnRound = 0;
		learnFor = 0.f;
		learnHasPrev = false;
		learnRan = running;
		learnParam = P_OUT;
	}
	/// Shift + RESET: LEARN starts (or stops when it runs).
	void learnPress() {
		if (learning()) {
			learnStop();
			guide.say("LEARN stopped: INPUT %+.1fdB", static_cast<double>(set.v[P_INPUT]));
			return;
		}
		if (stagesOut()) {
			guide.say("LEARN: BYPASS, pick a master");
			return;
		}
		if (chain.doze.asleep) {  // (v6, E7) its meters stood still in the silence
			guide.say("LEARN: no sound in");
			return;
		}
		keepText("learn the input");
		matchGen = false;
		learnAuto = false;
		learnWait = false;
		learnParam = P_INPUT;
		learnRound = 0;
		learnFor = 0.f;
		learnHasPrev = false;
		learnRan = running;
		guide.say("LEARN: listening (target %d)", static_cast<int>(std::lround(set.v[P_TARGET])));
	}
	void learnStop() {
		matchGen = false;
		learnRound = -1;
		learnAuto = false;
		learnWait = false;  // (lot 0812)
		earOn = false;      // (lot 10)
	}
	/// The end of a round: the short term against TARGET, INPUT moved by the
	/// gap over the slope the last move showed (the glue and the limiter give
	/// less than a decibel for a decibel).
	void learnStep() {
		float out = chain.outMeter.shortTerm(), target = set.v[P_TARGET];
		learnFor = learnAuto ? 0.4f - kLearnAutoGlide : 0.f;  // (lot 9) three seconds after the glide: the end of the louder ones counted, it stopped 0.7 LU too low
		if (out <= -60.f) {
			bool said = !learnAuto;
			learnStop();
			if (said)
				guide.say("LEARN: no sound, stopped");
			return;
		}
		float gap = target - out;
		const bool heardNow = earOn;  // (lot 10) what it hears moves the level: one round more at least
		earSaid[0] = 0;
		earApply();
		if (matchGen) {  // manual LEARN can still aim at the style's LUFS target
			learnStop();
			if (earSaid[0]) guide.say("GEN heard: %s", earSaid);
			return;
		}
		// (lot 0812) On a fresh machine: OUTPUT down (over TARGET), back up to the GEN's,
		// then INPUT (under it). By hand: INPUT, as before.
		int id = P_INPUT;
		if (learnAuto && (gap < 0.f || set.v[P_OUT] < learnOutAtGen - 0.05f))
			id = P_OUT;
		const float outLeast = std::max(param(P_OUT).min, learnOutAtGen - kLearnOutMost);
		if (learnAuto && gap < 0.f && set.v[P_OUT] <= outLeast + 0.05f)  // (lot 9)
			id = P_INPUT;
		if (id != learnParam) {
			learnParam = id;
			learnHasPrev = false;  // the slope of the other one says nothing
		}
		const char* nm = id == P_OUT ? "OUT" : "IN";
		float in = set.v[id];
		if (std::fabs(gap) <= kLearnClose && !heardNow) {
			learnStop();
			guide.say("LEARNED: %.7s %+.1fdB hold=keep", id == P_OUT ? "OUTPUT" : "INPUT", static_cast<double>(in));
			return;
		}
		float slope = 1.f;
		if (learnHasPrev && std::fabs(in - learnPrevIn) > 0.2f) {
			slope = (out - learnPrevOut) / (in - learnPrevIn);
			slope = slope < 0.25f ? 0.25f : (slope > 1.f ? 1.f : slope);
		}
		const ParamDef& d = param(id);
		float next = in + gap / slope;
		next = next < d.min ? d.min : (next > d.max ? d.max : next);
		if (id == P_OUT && next > learnOutAtGen)
			next = learnOutAtGen;  // up: OUTPUT no higher than the GEN's (then INPUT)
		if (learnAuto && id == P_OUT && next < outLeast) {  // (lot 9) the rest in the same round, by INPUT
			const float rest = next - outLeast;
			next = outLeast;
			set.v[P_INPUT] = std::max(param(P_INPUT).min, set.v[P_INPUT] + rest);
		}
		learnPrevIn = in;
		learnPrevOut = out;
		learnHasPrev = !heardNow;  // the tone moved too: the level it gives says nothing of the slope
		if (std::fabs(next - in) < 0.05f && !heardNow) {
			learnStop();
			guide.say("LEARN: %.6s at its end, %+.1f LU", id == P_OUT ? "OUTPUT" : "INPUT", static_cast<double>(-gap));
			return;
		}
		set.v[id] = next;
		dirty = true;
		if (learnAuto)
			chain.glideLevels(kLearnAutoGlide);  // (v10)
		if (++learnRound >= (learnAuto ? kLearnAutoRounds : kLearnRounds)) {
			learnStop();
			guide.say("LEARNED~ %.7s %+.1fdB hold=keep", nm, static_cast<double>(next));
			return;
		}
		if (earSaid[0]) {
			guide.say("GEN heard: %s", earSaid);
			return;
		}
		guide.say("LEARN %d/%d: %.1f LUFS %.4s %+.1f", learnRound + 1, learnAuto ? kLearnAutoRounds : kLearnRounds, static_cast<double>(out), nm,
		          static_cast<double>(next));
	}

	// --- the controls ---------------------------------------------------------------------
	float energy() const { return energy(set.v[P_ENERGY]); }
	/// (corr3) `base`: the ENERGY of the controls as MOD plays them (process()).
	float energy(float base) const {
		if (stagesOut())  // (v2) BYPASS: the strip moves nothing
			return 0.f;
		float e = base + rackOffset + cvEnergy;
		return e < 0.f ? 0.f : (e > 1.f ? 1.f : e);
	}
	/// An encoder turn: a switch one position, a knob 2 % of its travel (a tenth
	/// with `fine`).
	void turn(int id, int delta, bool fine) {
		if (id < 0 || id >= P_COUNT || delta == 0)
			return;
		const ParamDef& d = param(id);
		if ((id == P_INPUT || id == P_OUT) && (learning() || learnWait))  // (v2) the hand takes INPUT back ((lot 0812) OUTPUT too)
			learnStop();
		chain.handLevel(id);  // (corr3)
		float v = set.v[id];
		if (stepped(id))
			v = std::round(v) + (delta > 0 ? 1.f : -1.f);
		else if (id >= P_PQ1) {  // (lot 10) a tenth of an octave, half a dB, 1 dB of threshold; Shift: a fiftieth, 0.1 dB
			const float grid = d.unit == U_OCT ? 0.02f : d.unit == U_Q ? 0.02f : 0.1f;
			v = grid * std::round((v + static_cast<float>(delta) * grid * (fine ? 1.f : d.unit == U_DBFS ? 10.f : 5.f)) / grid);
		}
		else
			v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		set.v[id] = v < d.min ? d.min : (v > d.max ? d.max : v);
		dirty = true;
		matchTurned(id);  // (lot 9)
	}
	/// What encoder `enc` turns now (the automation reads it too), -1 = none.
	int encoderParam(int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		if (devPage > 0)
			return slotOf(devPage, enc);
		return liveParam(enc);  // (2026-11-05) the LIVE page: kMain, or what LEARN gave
	}
	static int slotOf(int page, int enc) {
		return page > 0 && page < DP_COUNT && enc >= 0 && enc < push::kEncoders ? kPageSlots[page][enc] : -1;
	}

	// --- Device: the eight tabs -------------------------------------------------------------
	/// Core's Device button (Instrument::ownDevicePage): 0 = the pages close, a
	/// flat page, or 0xFF Device, 0xFE Shift + Device, 0xFD Add Effect.
	void devicePage(int q) {
		liveDevice(q);  // (2026-11-05) a finger on a LIVE encoder + Device = LEARN
		if (q == 0xFF || q == 0xFE)
			q = nav.next(kTabs, q == 0xFE);
		else if (q == 0xFD)
			q = kTabs.page(core::TAB_FX, nav.sub[core::TAB_FX]);
		q = clampi(q, 0, kTabs.total());
		nav.show(kTabs, q);
		devPage = q;
		if (mon.listen >= 0 && bandOfPage(q) != mon.listen)  // (lot 10) it goes with its page, on to the next band
			listenTo(bandOfPage(q));
	}
	/// A button of the row above the pads: that tab (on the tab shown, its next
	/// sub-page). False: the tab is dark (none is now).
	bool tabPress(int tab) {
		if (!kTabs.active(tab))
			return false;
		if (devPage > 0 && kTabs.tabOf(devPage) == tab)
			devicePage(0xFF);
		else if (nav.press(kTabs, tab))
			devicePage(nav.shown);
		return true;
	}

#ifdef PUSHRACK_APP
	// --- ALL SCENES (core/AllScenes.hpp): the settings of a master -------------------------------
	struct AllKept {
		float v[P_COUNT];
	};
	AllKept allKept;
	core::AllMark allMark;
	void allTake() {
		for (int i = 0; i < P_COUNT; i++)
			allKept.v[i] = set.v[i];
	}
	auto& allNow() { return set; }
	int allScene() const { return sceneNow; }
	void allCapture(State& s) const { capture(s); }
	float* allAt(int i) { return i >= 0 && i < P_COUNT ? &allKept.v[i] : nullptr; }
	template <class F>
	void allEach(F f) {
		for (int s = 0; s < kScenes; s++)
			if (scene[s].used)
				f(scene[s]);
	}
	template <class M>
	static void allVisit(M& m) {
		for (int i = 0; i < P_COUNT; i++) {
			const ParamDef& d = ecorce::param(i);
			if (i != P_ENERGY)
				m.set([i](auto& s) -> auto& { return s.v[i]; }, d.min, d.max, d.unit == U_SWITCH);
		}
	}
#endif
	// --- undo -----------------------------------------------------------------------------
	void capture(State& s) const {
		s.set = set;
		for (int i = 0; i < kScenes; i++)
			s.scene[i] = scene[i];
		s.sceneNow = sceneNow;
		s.chain.copyFrom(sceneChain);
		s.live = liveSet.a;
		s.mod = mod.a;
	}
	void apply(const State& s) {
		learnStop();  // (v2)
		float e = set.v[P_ENERGY];
		set = s.set;
		set.v[P_ENERGY] = e;  // the strip stays the hand's
		for (int i = 0; i < kScenes; i++)
			scene[i] = s.scene[i];
		sceneNow = s.sceneNow;
		sceneChain.copyFrom(s.chain);
		liveSet.a = s.live;
		mod.a = s.mod;
		queued = -1;
		glideDrop();
		dirty = true;
	}
	/// Another master comes: the levels no longer take a GEN's time (1.5 s without
	/// its limiter), a GEN / MUTATE that waits for its bar is let go.
	void glideDrop() {
		if (chain.slowLeft > 0)
			chain.glideLevels(0.02f);
	}
	void genDrop() { genQueued = genFull = false; }
	void keep(const char* fmt, int n = 0) {
		if (State* s = undo.keep(fmt, n))
			capture(*s);
	}
	void keep(const char* fmt, const char* tag) {  // (patterns32) "master B3 stored"
		if (State* s = undo.keep(fmt, tag))
			capture(*s);
	}
	void keepText(const char* what) {
		if (State* s = undo.keep("%s", what))
			capture(*s);
	}
	void keepGesture(int id, const char* what) {
		if (State* s = undo.keepGesture(id, "%s", what))
			capture(*s);
	}
	/// (corrmod, M18) INIT (Delete held + Browse), as on the machines that had it: the master
	/// bare: no cut, glue, multiband, EQ, width nor push; the levels, the target, the
	/// limiter and the ceiling stay; its links gone.
	static bool initParam(int id) {
		return !(id == P_INPUT || id == P_BALANCE || id == P_ENERGY || (id >= P_LIM_IN && id <= P_MATCH && id != P_DRIVE) || id == P_CEIL_TYPE || id == P_CEIL_REL || id == P_CEIL_LINK);
	}
	void startAgain() {
		genDrop();
		keepText("Start again");
		const float out = set.v[P_OUT];
		set.defaults();
		set.v[P_OUT] = out;
		queued = -1;
		if (sceneNow >= 0)
			for (int k = 0; k < P_COUNT; k++) scene[sceneNow].v[k] = set.v[k];
		dirty = true;
	}
	void soundInit() {
		genDrop();
		keepText("INIT master");
		for (int i = 0; i < P_COUNT; i++)
			if (initParam(i))
				set.v[i] = param(i).def;
		set.v[P_GLUE_IN] = 0.f;
		dirty = true;
		const int left = mod.initModsOf(modTable(), [](const core::ModTarget& m) { return m.ref >= 0 && m.ref < P_COUNT && initParam(m.ref); });
		char msg[48];
		core::ModIn::initText(msg, sizeof(msg), "master", left);
		guide.say("%s", msg);
	}
	void undoPress(bool redo) {
		// (lot2012 retour) A GEN / MUTATE that waits for its bar has no Undo entry yet (genApply
		// keeps it on the bar): Undo took an older gesture back and the GEN landed all the same
		// (his own, or the rack's Undo after the rack's GEN). Undo now drops what waits.
		if (!redo && genQueued) {
			genQueued = genFull = false;
			guide.say("GEN / MUTATE: WAITING CANCELLED");
			return;
		}
		char msg[64];
		capture(scratch);
		if (redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg)))
			apply(scratch);
		if (!redo && rackFrom >= 0 && genStyle == rackTo && std::strstr(msg, "GEN master"))
			genStyle = rackFrom, rackFrom = -1;
		guide.say("%s", msg);
	}

	// --- the masters (scene buttons) --------------------------------------------------------
	/// A master's controls into the chain (ENERGY stays the hand's).
	void recall(int s) {
		learnStop();  // (v2) a master: its own INPUT
		genDrop();
		glideDrop();
		chain.carryLimit(0.4f);  // (lot 9)
		float e = set.v[P_ENERGY];
		for (int k = 0; k < P_COUNT; k++)
			set.v[k] = scene[s].v[k];
		set.v[P_ENERGY] = e;
		sceneNow = s;
		dirty = true;
	}
	// --- (lot1512 surface) the rack crossfader (core/RackXfade.hpp, Session or the XL's
	// fader 8): the master's controls slide from what played to those of master
	// B, the switches at half way; ENERGY stays the hand's. TAKE: B's (Core
	// launches it on the bar), BACK: what played, DROP: what is there.
	core::XfadeBlend<ecorce::P_COUNT> xf;
	void rackXfade(int p, float x) {
		xf.begin(set.v, ecorce::P_COUNT, p < 0 ? kScenes : p);
		const bool valid = p >= 0 && p < kScenes && scene[p].used;
		const float* to = valid ? scene[p].v : xf.from;
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		for (int k = 0; k < ecorce::P_COUNT; k++)
			if (k != ecorce::P_ENERGY)
				set.v[k] = core::XfadeBlend<ecorce::P_COUNT>::mix(xf.from[k], to[k], x, ecorce::stepped(k));
		dirty = true;
	}
	void rackXfadeEnd(int how) {
		if (!xf.active())
			return;
		const int p = xf.pattern;
		xf.end();
		if (how == core::XF_BACK || p >= kScenes || !scene[p].used) {
			const float e = set.v[ecorce::P_ENERGY];
			for (int k = 0; k < ecorce::P_COUNT; k++)
				set.v[k] = xf.from[k];
			set.v[ecorce::P_ENERGY] = e;
		}
		dirty = true;
	}
	void askScene(int s, bool now) {
		if (s < 0 || s >= kScenes)
			return;
		if (!scene[s].used) {
			guide.say(holdStores(s) ? "MASTER %s empty: hold = store" : "MASTER %s empty", session::sceneTag(s));
			return;
		}
		if (running && !now) {
			genDrop();  // it landed on the bar in place of this one
			queued = s;
			guide.say("%s %s: next bar", session::sceneTag(s), scene[s].name);
			return;
		}
		launch(s);
	}
	void launch(int s, bool kept = true) {
		queued = -1;
		if (s < 0 || s >= kScenes || !scene[s].used)
			return;
		if (kept)
			keep("master %s recalled", session::sceneTag(s));
		recall(s);
		chainStart();
		guide.say("MASTER %s %s", session::sceneTag(s), scene[s].name);
	}
	void onTick(int64_t tick) {
		tickNow = tick;
		sinceTick = 0.0;  // (lot 9)
		if (mon.ref && core::meter::isBarLine(tick))
			refAlign(0.015);  // the tempo moved, or its end came: on the bar again
		if (genQueued && core::meter::isBarLine(tick)) {
			bool full = genFull;
			genApply();  // (v6, E2) on the bar line
			if (full)
				guide.say("GEN %s: target %d", styles::kStyleNames[genStyle], static_cast<int>(std::lround(set.v[P_TARGET])));
			else  // (v10, pass 2) a MUTATE said GEN
				guide.say("MUTATE %s", styles::kStyleNames[genStyle]);
			return;
		}
		if (queued >= 0 && core::meter::isBarLine(tick))
			launch(queued);
		else if (core::meter::isBarLine(tick))
			chainBar(tick);
	}
	void setRunning(bool run) {
		if (run != running) {  // (2026-11-04) Play, Stop: the chain counts again
			sceneChain.start(sceneNow);
			chainOrigin = -1;
			if (run)  // (lot 9) Play is one's own mix (and the application writes its files so): the reference goes
				refHear(false);
		}
		running = run;
		if (!run && genQueued)
			genApply();
		if (!run && queued >= 0)
			launch(queued);
	}
	/// (2026-12-01, core/SceneHold.hpp) Master `s` is stored (a factory one counts), or a chain starts
	/// there. Edited = the master that plays (sceneNow, -1 none).
	bool sceneFilled(int s) const { return scene[s].used || sceneChain.chained(s); }
	bool holdStores(int s) const { return core::sceneHoldStores(s == sceneNow, sceneFilled(s)); }
	/// A scene button (or the panel's cell) held: stored, unless that scene is
	/// another one that holds something (nothing changes then).
	void holdScene(int s) {
		if (holdStores(s))
			storeScene(s);
		else
			guide.say("%s", core::SceneFullText(s).text);
	}
	void blankScene(int s) {
		if (s < 0 || s >= kScenes || scene[s].used) return;
		keepText("New scene");
		auto& sc = scene[s];
		sc.used = true;
		std::snprintf(sc.name, sizeof(sc.name), "%s", session::sceneTag(s));
		for (int k = 0; k < P_COUNT; k++) sc.v[k] = set.v[k];
	}
	void storeScene(int s) {
		keep("master %s stored", session::sceneTag(s));
		ecorce::Scene& sc = scene[s];
		char name[9];
		if (sc.used && sc.name[0])
			std::snprintf(name, sizeof(name), "%s", sc.name);
		else if (sceneNow >= 0 && scene[sceneNow].used)
			std::snprintf(name, sizeof(name), "%s", scene[sceneNow].name);
		else
			std::snprintf(name, sizeof(name), "MASTER%s", session::sceneTag(s));
		sc.used = true;
		std::snprintf(sc.name, sizeof(sc.name), "%s", name);
		for (int k = 0; k < P_COUNT; k++)
			sc.v[k] = set.v[k];
		sceneNow = s;
		guide.say("MASTER %s stored (%s)", session::sceneTag(s), sc.name);
	}
	// --- the chain of the masters (2026-11-04, core/SceneChain.hpp) -------------------------
	/// A recall: the master playing counts its bars from this bar line (a
	/// recall between two: from the next one).
	void chainStart() {
		sceneChain.start(sceneNow);
		chainOrigin = running && core::meter::isBarLine(tickNow) ? tickNow : -1;
	}
	/// A bar line with no master waiting: a pass has ended; after its bars, the
	/// master it chains to, recalled on this bar line.
	void chainBar(int64_t tick) {
		if (sceneChain.playing != sceneNow) {  // changed without a recall (store, clear, Undo, Browse)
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
			guide.say("CHAIN: %s empty, goes on", session::sceneTag(n));
			return;
		}
		launch(n, false);  // (2026-11-04) no entry of Undo: the chain is not a gesture
		guide.say("CHAIN > MASTER %s %s", session::sceneTag(n), scene[n].name);
	}
	/// The master MACHINE 2/2 CHAIN edits: the one playing (else the first).
	int chainEdited() const { return sceneNow >= 0 ? sceneNow : 0; }
	void chainSay(int s) {
		char t[40];
		sceneChain.text(s, true, t, sizeof(t), 'M');
		guide.say("CHAIN %s", t);
	}
	/// A scene held + another tapped (or the panel's menu): `from` chains to
	/// `to`, the same pair again = off; `to` -1 = no chain. One entry of Undo.
	void chainScenes(int from, int to) {
		if (from < 0 || from >= kScenes || to >= kScenes)
			return;
		keep("chain of master %s", session::sceneTag(from));
		if (to < 0)
			sceneChain.unlink(from);
		else
			sceneChain.toggle(from, to);
		chainSay(from);
	}
	/// MACHINE 2/2 CHAIN, encoder 1 Next (a master a detent, "--" = none),
	/// encoder 2 Bars (1-64). One entry of Undo a gesture.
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
	/// The patch ("sceneChain"): "" when nothing chains; nullptr = an old patch.
	void chainSave(char* out, size_t size) const { sceneChain.toText(out, size); }
	void chainLoad(const char* text) { sceneChain.fromText(text, core::kChainBarsMax); }

	// --- (2026-11-05) the live rules of the masters ----------------------------------------
	/// The master held whose chain the encoders turn, -1 = none.
	int heldScene() const {
		for (int j = 0; j < kScenes; j++)
			if (sceneDown[j] && (!sceneTaken[j] || sceneTurned[j]))
				return j;
		return -1;
	}
	/// A master held + encoder 1 / 2: Next / Bars of its chain; the button
	/// then neither recalls nor stores (a store its hold made is given back).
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
	/// Select + scene (and Session's): the master as stored, now (ECORCE has
	/// no AUTO STORE: a recall). One entry of Undo.
	bool reloadScene(int s) {
		if (s < 0 || s >= kScenes || !scene[s].used) {
			if (s >= 0 && s < kScenes)
				guide.say("MASTER %s is empty", session::sceneTag(s));
			return false;
		}
		launch(s);
		guide.say("%s %s RELOADED", session::sceneTag(s), scene[s].name);
		return true;
	}
	/// The true peak over 0 dBTP (held 1.5 s by the meter): the upper row's
	/// button of ECORCE blinks red, whatever has the Push.
	bool peakAlarm() const { return chain.truePeak.heldDb() > 0.f; }
	/// Delete + scene (and the panel): cleared, its chain with it.
	void clearScene(int s) {
		if (s < 0 || s >= kScenes || !(scene[s].used || sceneChain.chained(s)))
			return;
		keep("master %s cleared", session::sceneTag(s));
		scene[s].used = false;
		sceneChain.unlink(s);
		if (sceneNow == s)
			sceneNow = -1;
		if (queued == s)
			queued = -1;
		guide.say("MASTER %s cleared", session::sceneTag(s));
	}
	/// Duplicate + scene (and the panel): the master playing copied there.
	/// (lot 0812F finitions) Duplicate + scene + another scene on Session: scene
	/// `from` copied into `to` as it is stored, one entry of Undo.
	void copySceneFrom(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes || from == to)
			return;
		keep("master copied to %s", session::sceneTag(to));
		scene[to] = scene[from];
		sceneChain.link[to] = sceneChain.link[from];
		guide.say("SCENE %s copied to %s", session::sceneTag(from), session::sceneTag(to));
	}
	void copyScene(int s) {
		if (s < 0 || s >= kScenes)
			return;
		keep("master copied to %s", session::sceneTag(s));
		if (sceneNow >= 0 && sceneNow != s && scene[sceneNow].used) {
			scene[s] = scene[sceneNow];
			for (int k = 0; k < P_COUNT; k++)
				scene[s].v[k] = set.v[k];  // as it plays, touched up
			sceneChain.link[s] = sceneChain.link[sceneNow];
		}
		else {
			scene[s].used = true;
			for (int k = 0; k < P_COUNT; k++)
				scene[s].v[k] = set.v[k];
			if (!scene[s].name[0])
				std::snprintf(scene[s].name, sizeof(scene[s].name), "MASTER%s", session::sceneTag(s));
		}
		guide.say("MASTER %s: a copy of %s", session::sceneTag(s), sceneNow >= 0 ? scene[sceneNow].name : "the controls");
	}

	uint32_t usedScenes() const {
		uint32_t m = 0;
		for (int i = 0; i < kScenes; i++)
			if (scene[i].used)
				m |= 1u << i;
		return m;
	}
	/// The controls differ from the master recalled (the header marks it "*").
	bool edited() const {
		if (sceneNow < 0 || !scene[sceneNow].used)
			return false;
		for (int k = 0; k < P_COUNT; k++)
			if (k != P_ENERGY && std::fabs(scene[sceneNow].v[k] - set.v[k]) > 1e-5f)
				return true;
		return false;
	}

	void sceneButton(int s, bool down) {
		if (down) {
			sceneDown[s] = true;
			sceneHeld[s] = 0.f;
			sceneFull[s] = false;
			sceneStored[s] = sceneTaken[s] = false;
			sceneTurned[s] = false;
			if (guide.select && !deleteHeld && !duplicateHeld) {
				// (2026-11-05) Select + scene: the master as stored, now.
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
				// (2026-11-04) A scene held + this one: the held one chains to
				// this one; neither recalls nor stores. A hold that stored
				// already gives back what the master held.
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
		// (2026-11-05) The master that plays: a tap = nothing (said); Shift +
		// tap = recalled again now (the edits dropped: its start).
		sceneTap(s, shift);
	}
	/// (corr3) The same for a click on its key of the panel.
	void sceneTap(int s, bool again) {
		if (s == sceneNow && scene[s].used && queued != s) {
			if (again) {
				launch(s);
				guide.say("%s %s again, now", session::sceneTag(s), scene[s].name);
			}
			else
				guide.say("%s %s plays Shift=again", session::sceneTag(s), scene[s].name);
			return;
		}
		askScene(s, again);
	}

	// --- the pads ---------------------------------------------------------------------------
	bool& aid(int t) { return t == T_MONO ? mon.mono : t == T_BASS ? mon.bass : mon.before; }
	bool aidOn(int t) const { return t == T_MONO ? mon.mono : t == T_BASS ? mon.bass : mon.before; }
	void sayAid(int t) {
		if (t == T_AB) {
			if (mon.before)
				guide.say(set.on(P_MATCH) ? "A: BEFORE, matched %+.1f dB" : "A: BEFORE, no match",
				          static_cast<double>(chain.matchGainDb()));
			else
				guide.say("B: THE MASTER");
		}
		else
			guide.say("%s %s", t == T_MONO ? "MONO" : "LOWS ALONE (150 Hz)", aidOn(t) ? "on" : "off");
	}
	void toolDownAt(int t) {
		toolDown[t] = true;
		toolFor[t] = 0.f;
		if (kToolParam[t] >= 0) {
			int id = kToolParam[t];
			char what[24];
			std::snprintf(what, sizeof(what), "%s in / out", kToolNames[t]);
			keepText(what);
			set.v[id] = set.on(id) ? 0.f : 1.f;
			dirty = true;
			guide.say("%s %s", kToolNames[t], set.on(id) ? "IN" : "OUT (bypassed)");
			return;
		}
		if (t == T_RESET && (shift || learning())) {  // (v2) LEARN
			learnPress();
			return;
		}
		if (t == T_RESET) {
			chain.resetMeter();
			guide.say("METER: LUFS-I, TP reset");
			return;
		}
		if (t == T_AB && shift) {  // (v6, E5) Shift + A/B = DELTA: what the chain takes away ((lot 0812) pad red, badge)
			deltaPress();
			return;
		}
		aid(t) = !aid(t);
		if (t == T_AB && mon.before)
			mon.delta = false;
		toolTurnedOn[t] = aid(t);
		sayAid(t);
	}
	void deltaPress() {  // (corr3) the panel's too (Shift + click on A/B, the menu)
		mon.delta = !mon.delta;
		if (mon.delta)
			mon.before = false;  // both: the sound before less itself, silence
		toolTurnedOn[T_AB] = false;
		guide.say(mon.delta ? "DELTA: what it takes away" : "DELTA off");
	}
	void toolUpAt(int t) {
		if (!toolDown[t])
			return;
		toolDown[t] = false;
		// A listening pad held longer than a tap: only while it was held.
		if (kToolParam[t] < 0 && t != T_RESET && toolFor[t] >= kTapSeconds && toolTurnedOn[t]) {
			aid(t) = false;
			sayAid(t);
		}
	}
	/// A meter pad: its column named, with its value.
	void meterTap(int col) {
		char a[12], b[12];
		switch (col) {
			case M_IN: guide.say("IN peak %.1f dBFS", static_cast<double>(TruePeak::dbtp(chain.peakIn))); break;
			case M_OUTL:
			case M_OUTR:
				guide.say("OUT %.7s pk %.1f TP %.1f dBTP", col == M_OUTL ? "L" : "R",  // (v6, E8) 34 characters with -10.0 each
				          static_cast<double>(TruePeak::dbtp(chain.peakOut[col - M_OUTL])), static_cast<double>(chain.truePeak.heldDb()));
				break;
			case M_GLUE: guide.say("GLUE (LA-2A) reduces %.1f dB", static_cast<double>(chain.glueGr)); break;
			case M_LIM: guide.say("LIMIT (2254) reduces %.1f dB", static_cast<double>(chain.limGr)); break;
			default: {
				float l = col == M_MOM ? chain.outMeter.momentary() : col == M_SHORT ? chain.outMeter.shortTerm() : chain.outMeter.integrated();
				luText(l, a, sizeof(a));
				std::snprintf(b, sizeof(b), "%d", static_cast<int>(std::lround(set.v[P_TARGET])));
				guide.say("%.7s %.7s LUFS tgt %.7s", kMeterNames[col], a, b);  // (v6, E8)
				break;
			}
		}
	}
	// --- (v2 styles melo) GEN: a master in a style (Styles.hpp) -------------------------------
	// New held + a pad of the bottom row (Shift or not: the rule's Shift + New
	// + row 1) = a master of that style into what plays; New let go without a
	// pad = another of the last style (a new seed). One entry of Undo each.
	bool newHeld = false, newUsed = false, newShift = false;
	int genStyle = styles::MS_TEKNO;
	core::StylePager stylePager;  // (v4 balayage) New held + Left / Right: page 1 (the eight of before) or 2
	uint32_t genSeed = 0x1B873593u;
	// (v6, E2) The clock running, a GEN waits for the next bar line, and its
	// level comes in over 1.5 s (it jumped +12 dB in 20 ms, mid-bar).
	static constexpr float kGenGlideSeconds = 1.5f;
	Settings genNext;
	bool genQueued = false;
	bool genFull = false;  // (v10, pass 2) what waits holds a GEN (its own INPUT, then LEARN), not a MUTATE alone
	float mutateAmount = kMutateAmount;  // (v10, pass 2) GEN's page, encoder 8
	// (v6, E3) What Delete + New brings back: the master before the first GEN
	// of a run (the scene it came from).
	Settings genAnchor;
	int genAnchorScene = -1;
	bool genAnchored = false;
	void genMasterPress(int st, bool preserve = true) {
		if (st < 0 || st >= styles::MS_COUNT)
			return;
		genStyle = st;
		genSeed = genSeed * 1664525u + 1013904223u;
		if (!genAnchored || sceneNow >= 0) {
			genAnchor = set;
			genAnchorScene = sceneNow;
			genAnchored = true;
		}
		genNext = genQueued ? genNext : set;
		genFull = true;
		styles::genMaster(st, genSeed, genNext);
		int tgt = static_cast<int>(std::lround(genNext.v[P_TARGET]));
		if (running) {
			genQueued = true;
			guide.say("GEN %.12s tgt %d: next bar", styles::kStyleNames[st], tgt);
			return;
		}
		genApply(preserve);
		guide.say("GEN %s: target %d", styles::kStyleNames[st], tgt);
	}
	/// (lot 0812I kickbasse) THE STYLE OF THE RACK. Chosen on Session (Shift +
	/// New held + a pad of rows 1-3): the style of the next GEN, nothing
	/// played (as SENTIER). The rack's GEN (a scene + Shift + New): a GEN of
	/// that style (`st` < 0: its own), the rack's seed; on the bar and glided
	/// as its own GEN, so that a calm piece's master (PSYCHILL -14) goes to a
	/// loud one's (FOREST -12, FULL-ON -9) with the rack's style.
	void rackStyleTake(int st) {
		if (st < 0 || st >= styles::MS_COUNT || st == genStyle)
			return;
		genStyle = st;
		guide.say("GEN %.8s (rack)  Shift+New", styles::kStyleNames[st]);
	}
	void rackGenStyle(uint32_t seed, int st) {
		if (seed)
			genSeed = seed;  // genMasterPress steps it: the rack's seed, the same master
		if (st >= 0 && st < styles::MS_COUNT && st != genStyle) {
			if (rackFrom < 0 || genStyle != rackTo)
				rackFrom = genStyle;
			rackTo = st;
		}
		genMasterPress(st >= 0 && st < styles::MS_COUNT ? st : genStyle);
	}
	int rackFrom = -1, rackTo = -1;  // the hand's style before a GEN asked with another one (an example of the help): Undo gives it back
	void genApply(bool preserve = true) {
		genQueued = false;
		bool full = genFull;
		genFull = false;
		keep(full ? "GEN master" : "MUTATE master");
		float e = set.v[P_ENERGY], in = set.v[P_INPUT], out = set.v[P_OUT];
		const float previous = in + out + set.v[P_DRIVE] + set.v[P_CLIP];
		const float measured = matchGen ? keepGain : lastIn > 0. && lastOut > 0. ? 10.f * std::log10(float(lastOut / lastIn)) : 0.f;
		set = genNext;
		set.v[P_ENERGY] = e;
		if (!full) {
			set.v[P_INPUT] = in;  // (v10, pass 2) a MUTATE keeps what the hand or LEARN set meanwhile
			set.v[P_OUT] = out;   // (lot 0812) OUTPUT too (what the LEARN after a GEN sets)
		}
		sceneNow = -1;
		dirty = true;
		chain.glideLevels(kGenGlideSeconds);
		if (full) {
			learnAfterGen();
			if (!preserve) {
				lastIn = lastOut = blockIn = blockOut = 0.;
				blockFrames = 0;
				return;
			}
			// Start close while the first block arrives. LEARN still analyses
			// the spectrum. Its style-dependent target must not undo the match.
			keepGain = std::clamp(measured, -24.f, 24.f);
			matchGen = true;
			matchedBlocks = blockFrames = 0;
			blockIn = blockOut = lastIn = lastOut = 0.;
			matchOutput(previous - set.v[P_INPUT] - set.v[P_DRIVE] - set.v[P_CLIP]);
			chain.glideLevels(0.04f);
		}
	}
	/// (v10 console) New tapped = MUTATE, as everywhere (it was a whole GEN of the
	/// master): the master moves a third of the way towards another of its last
	/// style (a new seed); the levels, the target, the safety and the switches
	/// in / out stay. Queued on the bar and glided as a GEN.
	static bool mutable_(int k) {
		switch (k) {
			case P_INPUT: case P_OUT: case P_ENERGY: case P_TARGET: case P_MATCH: case P_SAFE: case P_CEIL: case P_CEIL_TYPE:
			case P_CUT_IN: case P_GLUE_IN: case P_EQ_IN: case P_LIM_IN: case P_MB_IN: case P_EQ_LOSHELF: case P_EQ_HISHELF:
			case P_GLUE_MODE: case P_MONOBASS:
			// (lot2012 console2) what the hand chose of the new stages stays
			case P_BUS_THR: case P_BUS_RATIO: case P_BUS_ATK: case P_BUS_REL: case P_WID_LO: case P_WID_HI: case P_WID_LOX: case P_WID_HIX:
			case P_DEQ_FREQ: case P_DEQ_THR: case P_DEQ_DEPTH: case P_DRV_TYPE:
			case P_EQ_MS: case P_RM_AMT:  // (lot 9)
				return false;
			default: return k < P_RM_B1;  // (lot 10) nor the link, nor the precise bands
		}
	}
	static constexpr float kMutateAmount = 0.35f;
	/// (29/11) A style draws few settings (HARD: one moved at a press): the
	/// glue, the EQ, the width and MULTI's depth are nudged too, never their
	/// levels. The nudge (a step for the switches: 1), 0 = not nudged.
	static float nudgeOf(int k) {
		switch (k) {
			case P_GLUE_PEAK: return 0.06f;
			case P_GLUE_EMPH: case P_GLUE_MIX: case P_MB_DEPTH: return 0.1f;
			case P_WIDTH: return 0.06f;
			case P_EQ_F1: case P_EQ_F2: case P_EQ_F3: case P_EQ_F4:
			case P_EQ_G1: case P_EQ_G2: case P_EQ_G3: case P_EQ_G4: return 1.f;
			default: return 0.f;
		}
	}
	void mutatePress() {
		{
			const Settings& at = genQueued ? genNext : set;
			if (!at.on(P_CUT_IN) && !at.on(P_GLUE_IN) && !at.on(P_EQ_IN) && !at.on(P_LIM_IN) && !at.on(P_MB_IN)) {
				guide.say("BYPASS: Shift+New = GEN");  // nothing of it would be heard
				return;
			}
		}
		genSeed = genSeed * 1664525u + 1013904223u;
		// (lot 0812) An anchor as GEN sets it: Delete + New = what played before
		// the variations (a master recalled since: that one).
		if (!genAnchored || sceneNow >= 0) {
			genAnchor = set;
			genAnchorScene = sceneNow;
			genAnchored = true;
		}
		Settings other = set;
		styles::genMaster(genStyle, genSeed, other);
		Settings from = genQueued ? genNext : set;
		if (!genQueued)
			genFull = false;  // (over a GEN that waits: still a GEN)
		genNext = from;
		// (pass 2) The small moves and the switches follow Mutate too: as many
		// as before at 35 %, none at 0 % (the switches stepped all the same).
		const float scale = mutateAmount / kMutateAmount;
		const float stepAt = 1.f - 0.4f * scale;  // a step past it (two times in five at 35 %)
		uint32_t d = genSeed ^ 0x9E3779B9u;
		for (int k = 0; k < P_COUNT; k++) {
			if (!mutable_(k))
				continue;
			const ParamDef& pd = param(k);
			float a = from.v[k], b = other.v[k];
			if (pd.unit == U_SWITCH) {  // a step towards the other, one time in three
				d = d * 1664525u + 1013904223u;
				if (b != a && static_cast<float>((d >> 8) % 3000) < 1000.f * scale)
					genNext.v[k] = a + (b > a ? 1.f : -1.f);
			}
			else
				genNext.v[k] = a + mutateAmount * (b - a);
			float nudge = mutateAmount > 0.f ? nudgeOf(k) : 0.f;
			if (nudge > 0.f) {
				d = d * 1664525u + 1013904223u;
				float u = static_cast<float>(d >> 8) / 16777216.f * 2.f - 1.f;  // -1..1
				if (nudge == 1.f)  // a step, two times in five
					u = u < -stepAt ? -1.f : (u > stepAt ? 1.f : 0.f);
				else
					u *= scale < 1.5f ? scale : 1.5f;
				// Never further than three nudges from the style's master (many presses).
				float to = genNext.v[k] + nudge * u;
				if (std::fabs(to - b) <= 3.f * nudge || std::fabs(to - b) < std::fabs(genNext.v[k] - b))
					genNext.v[k] = to;
			}
			genNext.v[k] = genNext.v[k] < pd.min ? pd.min : (genNext.v[k] > pd.max ? pd.max : genNext.v[k]);
		}
		if (running) {
			genQueued = true;
			guide.say("MUTATE %s: next bar", styles::kStyleNames[genStyle]);
			return;
		}
		genApply();
		guide.say("MUTATE %.12s  Shift+New=GEN", styles::kStyleNames[genStyle]);
	}
	/// (v10 console, pass 2) An encoder of the GEN page: the style of the next
	/// GEN / MUTATE (nothing played yet), how far MUTATE goes.
	void genTurn(int enc, int delta, bool fine) {
		if (delta == 0)
			return;
		if (enc == kGenStyleEnc) {
			genStyle = core::families::styleTurn(styles::kStyleNames, genStyle, delta, fine);  // (familles) by genre, Shift = the next one
			guide.say("%s: %.8s  Shift+New=GEN", core::families::styleFamily(styles::kStyleNames[genStyle]), styles::kStyleNames[genStyle]);
		}
		else if (enc == kGenMutateEnc) {
			float v = mutateAmount + static_cast<float>(delta) * (fine ? 0.002f : 0.01f);
			mutateAmount = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		}
	}
	/// (v6, E3) Delete + New: back to the master before the GENs.
	void genBack() {
		genQueued = false;
		learnStop();  // (lot 0812) the LEARN of the GEN no longer writes over the anchor
		if (!genAnchored) {
			guide.say("no GEN to undo");
			return;
		}
		if (genAnchorScene >= 0 && scene[genAnchorScene].used) {
			launch(genAnchorScene);
			glideBack();
			return;
		}
		keep("back to the anchor");
		float e = set.v[P_ENERGY];
		set = genAnchor;
		set.v[P_ENERGY] = e;
		sceneNow = -1;
		dirty = true;
		glideBack();
		guide.say("back to before the GEN");
	}
	/// (lot 0812) As the GEN came: no jump back; at once to a master without a limiter
	/// nor a ceiling (the levels stayed up 2 s with nothing to hold them).
	void glideBack() { chain.glideLevels(set.on(P_LIM_IN) || set.on(P_SAFE) ? kGenGlideSeconds : 0.02f); }
	void padDown(int row, int col) {
		if (newHeld && (row == 0 || (row == 2 && stylePager.styleAtRow3(col, styles::MS_COUNT) >= 0))) {  // (v2 styles melo)  // (lot 1212 styles) row 3: the page after
			newUsed = true;
			genMasterPress(row == 2 ? stylePager.styleAtRow3(col, styles::MS_COUNT) : stylePager.styleAt(col, styles::MS_COUNT));  // (v4 balayage) the page shown (-1: none there)
			return;
		}
		if (newHeld)
			newUsed = true;  // (uifin) New held + another pad: the pad's gesture, no MUTATE at New's release (as SEVE)
		if (mode == MODE_TRACK) {
			fader(row, col);
			return;
		}
		if (row == 0)
			toolDownAt(col);
		else
			meterTap(col);
	}
	/// (uifin) The pads show something else: a listening pad held is let go with the view.
	void modeTo(int m) {
		if (m != mode)
			for (int t = 0; t < T_COUNT; t++)
				toolUpAt(t);
		mode = m;
	}
	void padUp(int row, int col) {
		if (mode != MODE_TRACK && row == 0)
			toolUpAt(col);
	}
	static constexpr int kOutZeroRow = 4;  // Output's pad at -0.75 dB: 0 dB instead
	/// Track: column c is kMain[c], row r (0 = bottom) sets it to (r + 1) / 8 of its range.
	void fader(int row, int col) {
		const int id = liveParam(col);  // (corr3) what the display names over the column (kMain, or LEARN's)
		if (id < 0 || id >= P_COUNT)
			return;
		const ParamDef& d = param(id);
		float f = static_cast<float>(row + 1) / 8.f;
		float v = d.min + f * (d.max - d.min);
		if (stepped(id))
			v = std::round(v);
		const float lit = 8.f * (set.v[id] - d.min) / (d.max - d.min);
		if (row == 0 && lit > 0.01f && lit <= 1.01f)  // (corr3) the lowest pad lit, again: the minimum (as BRUME, ROSEE)
			v = d.min;
		if (id == P_OUT && row == kOutZeroRow)  // its 0 dB, between two pads
			v = 0.f;
		if (id == P_INPUT || id == P_OUT)
			learnStop();
		chain.handLevel(id);
		keepText(param(id).shortName);
		set.v[id] = v;
		dirty = true;
		char buf[16];
		valueText(id, v, buf, sizeof(buf));
		guide.say("%s %s", param(id).shortName, buf);
	}

	// --- events -----------------------------------------------------------------------------
	void onEvent(const push::PushEvent& e, const Context& c) {
		using T = push::PushEvent::Type;
		(void) c;
		guide.onEvent(e, shift);
		switch (e.type) {
			case T::PadDown: padDown(e.row, e.col); break;
			case T::PadUp: padUp(e.row, e.col); break;
			case T::LowerButton:
				if (e.down) {
					tabPress(e.index);
					guide.flash = core::Guide::Flash::None;  // the tabs say it
				}
				break;
			case T::SceneButton: {
				// (patterns32) Button b = master b of the rack's page shown (B3 on page B).
				const int b = static_cast<int>(e.index);
				if (b >= push::kSceneButtons)
					break;
				int s = session::buttonPattern(b);
				if (!e.down)
					for (int j = 0; j < kScenes; j++)
						if (sceneDown[j] && session::rowOfScene(j) == b)
							s = j;  // the master it was pressed on (the page may have moved)
				sceneButton(s, e.down);
				break;
			}
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					break;
				// (2026-11-05) A master held: encoder 1 = Next, 2 = Bars of its chain.
				if (heldScene() >= 0) {
					heldSceneTurn(heldScene(), i, e.delta);
					break;
				}
				if (devPage == DP_CHAIN) {  // (2026-11-04) MACHINE 2/2 CHAIN
					chainTurn(i, e.delta);
					break;
				}
				if (devPage == DP_GEN) {  // (v10, pass 2)
					genTurn(i, e.delta, shift);
					break;
				}
				if (devPage == DP_REF && (i == kRefHearEnc || i == kRefMeasureEnc)) {  // (lot 9)
					if (i == kRefHearEnc)
						refHear(e.delta > 0);
					else if (e.delta != 0 && refMeasureRest <= 0.f) {
						matchPress();
						refMeasureRest = 1.f;  // the other detents of the same gesture
					}
					break;
				}
				if (bandOfPage(devPage) >= 0 && i == kListenEnc) {  // (lot 10)
					if (e.delta != 0 && (e.delta > 0) != (mon.listen >= 0))
						listenTo(e.delta > 0 ? bandOfPage(devPage) : -1);
					break;
				}
				int id = encoderParam(i);
				if (id < 0) {
					if (devPage == DP_FIGURES)
						guide.say("+METER 3/3: 1-6 read only");
					if (devPage == DP_REF)  // (lot 9)
						guide.say("+METER 2/3: 4-7 read only");
					if (devPage == DP_MESURE && i < 6)  // (corrjeu) a reading, said
						guide.say("+METER 1-6:      read only");
					break;
				}
				// (2026-11-05) A finger on a LIVE encoder + Device: the control
				// turned in a tab takes its place (its value does not move).
				if (devPage > 0 && liveSet.learning >= 0 && liveLearn(id))
					break;
				// (2026-11-05) MOD held: the control turned is modulated (its value does not move).
				if (mod.learning >= 0 && mod.learnWants(modTable(), id)) {  // (corrmod) a jack's LEARN too
					if (!mod.gesture())
						keepText("MOD jack");
					else if (mod.gestureKeep())
						keepText("MOD routes");
					mod.learnTurn(modTable(), id);
					char msg[48];
					mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
					guide.say("%s", msg);
					break;
				}
				keepGesture(1000 + id, param(id).shortName);
				turn(id, e.delta, shift);
				break;
			}
			case T::EncoderTouch: {
				int i = static_cast<int>(e.encoder);
				if (i < push::kEncoders) {
					liveTouch(i, e.down);  // (2026-11-05) the LIVE page
					touched = e.down ? i : (touched == i ? -1 : touched);
					if (!e.down)
						undo.endGesture(-1);
				}
				break;
			}
			case T::StripTouch: stripTouched = e.down; break;
			case T::Strip:
				// ENERGY follows the finger and stays where it is left (the rest
				// position the strip reports when the finger leaves is not followed).
				if (stripTouched && !core::stripAtRest(e.strip)) {  // (corrjeu) the finger leaving is no gesture: ENERGY stays
					set.v[P_ENERGY] = e.strip < 0.f ? 0.f : (e.strip > 1.f ? 1.f : e.strip);
					dirty = true;
				}
				break;
			case T::Button: button(e.button, e.down); break;
			default: break;
		}
	}
	void button(push::Button b, bool down) {
		using B = push::Button;
		switch (b) {
			case B::Shift: shift = down; break;
			case B::Delete: deleteHeld = down; break;
			case B::Duplicate: duplicateHeld = down; break;
			case B::New:  // (v2 styles melo) GEN: a master in a style
				if (down && deleteHeld) {  // (v6, E3) Delete + New = the anchor, as everywhere
					genBack();
					newHeld = false;
					break;
				}
				if (down) {
					newHeld = true;
					newUsed = false;
					newShift = shift;  // (v10) Shift + New = GEN, New = MUTATE
					stylePager.reset();  // (v4 balayage) each press starts on page 1
					guide.say(shift ? "New: up=GEN row1=style <>=page" : "New: up=MUTATE row1=GEN <>=page");  // (uifin) what New does now
				}
				else if (newHeld) {
					newHeld = false;
					if (!newUsed) {
						if (newShift || shift)
							genMasterPress(genStyle);
						else
							mutatePress();
					}
				}
				break;
			default:
				// (v4 balayage) New held + Left / Right: the page of styles (core/StylePages.hpp).
				if ((b == B::Left || b == B::Right) && newHeld) {
					if (down) {
						newUsed = true;  // the arrows are not a GEN
						stylePager.turn(b == B::Right ? 1 : -1, styles::MS_COUNT);
						char m[40];
						stylePager.say(m, sizeof(m), styles::MS_COUNT, [](int s) { return styles::kStyleNames[s]; });
						guide.say("%s", m);
					}
					break;
				}
				if (!down)
					break;
				switch (b) {
					case B::Note:
					case B::Clip:
						devicePage(0);
						modeTo(MODE_NOTE);
						if (b == B::Clip)
							guide.say("No steps: Clip = the meter");
						break;
					case B::Track:
						devicePage(0);
						modeTo(MODE_TRACK);
						guide.say("TRACK: the 8 controls as faders");
						break;
					case B::Undo: undoPress(shift); break;
					default: break;
				}
				break;
		}
	}

	/// Time passes (at every sample with 1 / rate, or a block).
	float refMeasureRest = 0.f;  // (lot 9)
	void advance(float dt) {
		sinceTick += dt;  // (lot 9)
		refMeasureRest -= refMeasureRest > 0.f ? dt : 0.f;
		guide.advance(dt);
		undo.advance(dt);
		if (learning()) {  // (v2) LEARN
			learnRan = learnRan || running;
			if ((learnRan && !running) || chain.doze.asleep) {
				learnFor = 0.f;  // stopped, or nothing comes in: a whole round again when it plays
				learnHasPrev = false;
			}
			else if ((learnFor += dt) >= kLearnRoundSeconds)
				learnStep();
		}
		if (mon.listen >= 0 && set.step(peqParam(mon.listen, PQ_TYPE)) == PQT_OFF)
			mon.listen = -1;  // (lot 10) a GEN, a master, Undo took the band away
		learnWaitStep();  // (lot 0812) a new ECORCE: when the sound comes
		for (int t = 0; t < T_COUNT; t++)
			if (toolDown[t])
				toolFor[t] += dt;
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
				nowBefore[s] = sceneNow;
				storeScene(s);
			}
		}
	}
	/// One stereo sample through the chain.
	void process(float& l, float& r) {
		refStep(chain.sampleRate);  // (lot 9) nothing without a reference heard
		chainStep(l, r);
		measureGain();
		refListen(chain.sampleRate);
		if (earOn && !chain.doze.asleep)  // (lot 10)
			ear.process(chain.tapIn[0], chain.tapIn[1]);
		scope.push(chain.tapIn, chain.tapOut, chain.glueGr, chain.limGr + chain.ceilGr, chain.sampleRate);
	}
	void chainStep(float& l, float& r) {
		// (2026-11-05) The routes of MOD over the controls as they play.
		if (mod.anyRoute()) {
			played = set;
			const core::ModTable& t = modTable();
			mod.apply(t, played.v);
			for (int k = 0; k < core::kModRoutes; k++)
				if (mod.routeRef[k] >= 0 && stepped(mod.routeRef[k]))
					played.v[mod.routeRef[k]] = mod.routeModded[k] = std::round(played.v[mod.routeRef[k]]);
			chain.process(played, energy(played.v[P_ENERGY]), mon, l, r);
			return;
		}
		for (int k = 0; k < core::kModRoutes; k++)
			mod.routeRef[k] = -1;
		chain.process(set, energy(), mon, l, r);
	}

	/// The Push went to another instrument: nothing stays held (a listening
	/// pad held is let go as if released).
	void releaseAll() {
		shift = deleteHeld = duplicateHeld = false;
		newHeld = newShift = false;  // (uifin) its release comes after: no MUTATE of the machine left
		touched = -1;
		liveSet.learning = -1;  // (2026-11-05)
		liveSet.untouch();
		for (int t = 0; t < T_COUNT; t++)
			toolUpAt(t);
		mon.delta = false;  // (lot 0812) the master no longer plays only what the chain takes away, unseen
		mon.ref = false;    // (lot 9) nor the reference
		mon.listen = -1;    // (lot 10) nor a band alone
		for (bool& d : sceneDown)
			d = false;
		stripTouched = false;
		guide.release();
	}
	void rackEnergy(float offset) { rackOffset = offset < -1.f ? -1.f : (offset > 1.f ? 1.f : offset); }

	// --- Browse: the eight factory masters, then the eight scene buttons -----------------------
	int browseCount() const { return kPresetCount + kScenes; }
	int browseCurrent() const { return sceneNow >= 0 ? kPresetCount + sceneNow : -1; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const {
		if (index < kPresetCount) {
			std::snprintf(id, idSize, "F%d", index + 1);
			std::snprintf(name, nameSize, "%s", preset(index).name);
		}
		else {
			int s = index - kPresetCount;
			std::snprintf(id, idSize, "%s", session::sceneTag(s));
			std::snprintf(name, nameSize, "%s", scene[s].used ? scene[s].name : "empty");
		}
	}
	void browsePageName(int page, char* out, size_t size) const {
		std::snprintf(out, size, "%s", page == 0 ? "factory masters" : "the masters A1-D8");  // (patterns32)
	}
	void browseLoad(int index) {
		if (index < kPresetCount) {
			learnStop();  // (lot 0812) its own INPUT
			genDrop();
			glideDrop();
			keep("factory master loaded");
			float e = set.v[P_ENERGY];
			presetInto(index, set);
			set.v[P_ENERGY] = e;
			sceneNow = -1;
			dirty = true;
			guide.say("FACTORY %s  hold empty=keep", preset(index).name);  // (FIX5) 34 characters
		}
		else
			askScene(index - kPresetCount, true);
	}

	// --- the bank (User) ---------------------------------------------------------------------
	void userCapture() {
		userSnap = set;
		std::snprintf(userName, sizeof(userName), "%s", sceneNow >= 0 ? scene[sceneNow].name : "custom");
	}
	void userApply() {
		learnStop();  // (lot 0812) its own INPUT
		genDrop();
		glideDrop();
		keep("user master loaded");
		float e = set.v[P_ENERGY];
		set = userIn;
		set.v[P_ENERGY] = e;
		sceneNow = -1;
		dirty = true;
		guide.say("USER master: hold empty = keep");
	}

	// --- (2026-11-05) the LIVE page (core/Live.hpp): the eight encoders of Note -------------
	bool livePage() const { return devPage == 0; }
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		return m ? m->ref : i < core::kLiveSlots ? kMain[i] : -1;
	}
	const char* liveOwnName(int i) const { return i >= 0 && i < push::kEncoders ? kMainNames[i] : ""; }
	void liveEncoder(int i, int delta, bool fine) {
		int id = liveParam(i);
		if (id < 0 || id >= P_COUNT)
			return;
		keepGesture(1000 + id, param(id).shortName);
		turn(id, delta, fine);
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		int id = liveParam(i);
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i))
			core::Live::nameOf(*m, name, ns);
		else
			std::snprintf(name, ns, "%s", i < push::kEncoders ? liveOwnName(i) : "--");
		if (id >= 0 && id < P_COUNT)
			valueText(id, set.v[id], value, vs);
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
			keepText("LIVE back");
			liveSet.reset(i);
		}
		liveSet.assignedText(i, modTable(), liveOwnName(i), msg, sizeof(msg));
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
		if (mod.takeAsk(s, index)) {  // (app LIENS) the routes asked with the mouse
			if (mod.gestureKeep())
				keepText("MOD routes");
			mod.applyAsk(s, index, modTable());
		}
		if (!liveSet.takeAsk(s, index))
			return;
		keepText("LIVE");
		liveSet.applyAsk(s, index, modTable());
		char msg[48];
		liveSet.askText(s, modTable(), s < core::kLiveSlots ? liveOwnName(s) : "", msg, sizeof(msg));
		guide.say("%s", msg);
		dirty = true;
	}

	// --- (2026-11-05) the editor of the panel (core/Editor.hpp) -------------------------------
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
		if (ref == kEditGenStyle) {  // (v10, pass 2)
			genStyle = clampi(std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0, 0, styles::MS_COUNT - 1);
			return;
		}
		if (ref == kEditGenMutate) {
			mutateAmount = !std::isfinite(v) ? kMutateAmount : (v < 0.f ? 0.f : (v > 1.f ? 1.f : v));
			return;
		}
		if (ref == kEditRefHear) {  // (lot 9)
			refHear(v > 0.5f);
			return;
		}
		if (ref >= kEditListen && ref < kEditListen + kPeqBands) {  // (lot 10)
			if (v > 0.5f || mon.listen == ref - kEditListen)
				listenTo(v > 0.5f ? ref - kEditListen : -1);
			return;
		}
		if (ref < 0 || ref >= P_COUNT)
			return;
		if (ref == P_INPUT || ref == P_OUT)  // (lot 0812) the panel takes the level: LEARN stops
			learnStop();
		chain.handLevel(ref);  // (corr3)
		const ParamDef& d = param(ref);
		v = std::isfinite(v) ? v : d.def;
		if (stepped(ref))
			v = std::round(v);
		set.v[ref] = v < d.min ? d.min : (v > d.max ? d.max : v);
		dirty = true;
		matchTurned(ref);  // (lot 9)
	}
	void editorAsk(const core::EditAsk& e) {
#ifdef PUSHRACK_APP
		core::AllHand<Surface> all(*this, e.op == core::EA_SET || e.op == core::EA_INSERT);
#endif
		switch (e.op) {
			case core::EA_SET:
				if (e.a < 0 || e.a >= kEditEnd)
					break;
				if (e.a < kEditGenStyle)  // (v10, pass 2) GEN's two are not in the Undo (nothing plays them)
					keepGesture(e.gesture, e.a < P_COUNT ? param(e.a).shortName : "chain");
				editorSet(e.a, e.v);
				break;
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_SCENE: {
				int i = clampi(e.b, 0, kScenes - 1);
				switch (e.a) {
					case core::SC_GO: sceneTap(i, false); break;  // (corr3) the master that plays: its edits stay
					case core::SC_NOW: sceneTap(i, true); break;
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
#ifdef PUSHRACK_APP
				if (e.a >= appcore::kMoreAct) {
					appMoreSet(e.a - appcore::kMoreAct, appcore::moreOf(e.b));
					break;
				}
#endif
				if (e.a >= PA_TOOL && e.a < PA_TOOL + T_COUNT) {
					toolDownAt(e.a - PA_TOOL);
					toolDown[e.a - PA_TOOL] = false;  // a click is a tap
				}
				else if (e.a == PA_USER_SAVE)
					userSaveAsked = true;
				else if (e.a == PA_GEN)  // (v10, pass 2) GEN, MUTATE, the anchor with the mouse
					genMasterPress(genStyle);
				else if (e.a == PA_MUTATE)
					mutatePress();
				else if (e.a == PA_ANCHOR)
					genBack();
				else if (e.a == PA_REF_HEAR)  // (lot 9)
					refHear(!mon.ref);
				else if (e.a == PA_REF_MATCH)
					matchPress();
				else if (e.a >= PA_LISTEN && e.a <= PA_LISTEN_OFF)  // (lot 10)
					listenTo(e.a == PA_LISTEN_OFF ? -1 : e.a - PA_LISTEN);
				else if (e.a == PA_NAME || e.a == PA_NAME + 1)
					nameMaster(e.a - PA_NAME, static_cast<uint32_t>(e.b), e.element);
				break;
			default: break;
		}
	}
#ifdef PUSHRACK_APP
	// (app) What the panel has no knob for (core/AppMore.hpp): LEARN, Shift + RESET on the Push.
	enum MoreSet { MS_LEARN };
	void appMore(appcore::MoreList& l) const {
		l.button("LEARN", "Learn the input", appcore::kMoreAct + MS_LEARN, static_cast<int>(appcore::kMoreUnit)).get = [this] { return learning() ? 1.f : 0.f; };
	}
	void appMoreSet(int k, float v) {
		if (k == MS_LEARN && v > 0.5f)
			learnPress();
	}
#endif
	/// (app) Four letters of the name of master `s` (the one that played when it was asked); the last four write it.
	char nameAsked[9] = {};
	void nameMaster(int part, uint32_t letters, int s) {
		for (int i = 0; i < 4; i++)
			nameAsked[part * 4 + i] = static_cast<char>((letters >> (8 * i)) & 0x7F);
		if (part == 0 || s < 0 || s >= kScenes || !scene[s].used)
			return;
		keep("master %s renamed", session::sceneTag(s));
		std::snprintf(scene[s].name, sizeof(scene[s].name), "%s", nameAsked);
		guide.say("SCENE %s: %s", session::sceneTag(s), scene[s].name);
	}
	/// What the panel shows (the module, 30 times a second): nothing allocated.
	void publishEditor() {
		for (int id = 0; id < P_COUNT; id++)
			editor.show(id, set.v[id]);
		int s = chainEdited();
		editor.show(kEditChain + CH_NEXT, static_cast<float>(sceneChain.next(s)));
		editor.show(kEditChain + CH_BARS, static_cast<float>(sceneChain.times(s)));
		editor.show(kEditGenStyle, static_cast<float>(genStyle));  // (v10, pass 2)
		editor.show(kEditGenMutate, mutateAmount);
		editor.show(kEditRefHear, mon.ref ? 1.f : 0.f);  // (lot 9)
		for (int k = 0; k < kPeqBands; k++) {  // (lot 10)
			editor.show(kEditListen + k, mon.listen == k ? 1.f : 0.f);
			editor.showAction(PA_LISTEN + k, mon.listen == k);
		}
		editor.showAction(PA_REF_HEAR, mon.ref);
		editor.showAction(PA_REF_MATCH, set.v[P_RM_AMT] > 0.f && matchMeasured());
		editor.pushPage.store(devPage, std::memory_order_relaxed);
		editor.pushElement.store(0, std::memory_order_relaxed);
		for (int t = 0; t < T_COUNT; t++)
			editor.showAction(PA_TOOL + t, kToolParam[t] >= 0 ? set.on(kToolParam[t]) : (t != T_RESET && aidOn(t)));
		for (int i = 0; i < kScenes; i++)
			editor.showChain(i, sceneChain.next(i));
	}

	// --- the Push view -------------------------------------------------------------------------
	static PushColor toolHue(int t) {
		static const PushColor h[T_COUNT] = {PushColor::Sky, PushColor::Lime, PushColor::Amber, PushColor::Orange,
		                                     PushColor::White, PushColor::Purple, PushColor::Grey, PushColor::Green};
		return h[t];
	}
	PushColor toolColor(int t) const {
		if (kToolParam[t] >= 0)
			return set.on(kToolParam[t]) ? toolHue(t) : PushColor::RedDark;
		if (t == T_RESET)
			return learning() ? PushColor::Turquoise : PushColor::DarkGrey;  // (v2) LEARN runs
		if (t == T_AB)
			return mon.delta ? PushColor::Red : (mon.before ? PushColor::Amber : PushColor::GreenDim);  // (lot 0812) DELTA red
		return aidOn(t) ? PushColor::White : PushColor::DarkGrey;
	}
	/// How many rows (0..7) of a meter column are lit, and their colour.
	int meterRows(int col) const {
		auto count = [](const float* rows, float v) {
			int n = 0;
			for (int i = 0; i < 7; i++)
				n += v >= rows[i];
			return n;
		};
		switch (col) {
			case M_IN: return count(kPeakRows, TruePeak::dbtp(chain.peakIn));
			case M_OUTL:
			case M_OUTR: return count(kPeakRows, TruePeak::dbtp(chain.peakOut[col - M_OUTL]));
			case M_GLUE: return count(kGrRows, chain.glueGr);
			case M_LIM: return count(kGrRows, chain.limGr + chain.ceilGr);
			default: {
				float l = col == M_MOM ? chain.outMeter.momentary() : col == M_SHORT ? chain.outMeter.shortTerm() : chain.outMeter.integrated();
				return l <= kNoLoudness + 1.f ? 0 : count(kLuRows, l - set.v[P_TARGET]);
			}
		}
	}
	PushColor meterColor(int col, int r) const {
		// r: 0 = row 2 (lowest of the meter) .. 6 = row 8.
		if (col == M_GLUE || col == M_LIM)
			return r >= 5 ? PushColor::Red : r >= 3 ? PushColor::Orange : PushColor::Amber;
		if (col >= M_MOM)
			return r == 6 ? PushColor::Red : r == 5 ? PushColor::Green : PushColor::Turquoise;
		return r == 6 ? PushColor::Red : r == 5 ? PushColor::Amber : r == 4 ? PushColor::Yellow : PushColor::Green;
	}
	void renderPads(core::Canvas& cv) const {
		if (mode == MODE_TRACK) {
			for (int c = 0; c < push::kPadCols; c++) {
				const int id = liveParam(c);  // (corr3) as fader()
				if (id < 0 || id >= P_COUNT) {
					for (int r = 0; r < push::kPadRows; r++)
						cv.setPad(r, c, PushColor::Off);
					continue;
				}
				const ParamDef& d = param(id);
				float norm = (set.v[id] - d.min) / (d.max - d.min);
				const bool zero = id == P_OUT && std::fabs(set.v[id]) < 0.01f;  // Output at 0 dB: its pad on top
				for (int r = 0; r < push::kPadRows; r++)
					cv.setPad(r, c, (zero ? r <= kOutZeroRow : norm * 8.f > static_cast<float>(r) + 0.01f) ? (c == touched ? PushColor::White : PushColor::Sky) : PushColor::Off);
			}
			renderStyles(cv);
			return;
		}
		for (int t = 0; t < T_COUNT; t++)
			cv.setPad(0, t, toolColor(t));
		for (int c = 0; c < M_COUNT; c++) {
			int n = meterRows(c);
			for (int r = 0; r < 7; r++) {
				bool lit;
				if (c == M_GLUE || c == M_LIM)
					lit = r >= 7 - n;  // gain reduction falls from the top
				else
					lit = r < n;
				int colourRow = c == M_GLUE || c == M_LIM ? 6 - r : r;
				cv.setPad(r + 1, c, lit ? meterColor(c, colourRow) : (c >= M_MOM && r == 5 ? PushColor::GreenDark : PushColor::Off));
			}
		}
		renderStyles(cv);
	}
	/// New held: the styles of GEN, the last one white, over what the pads show ((corr3) in Track
	/// too; row 3 was drawn under the meter).
	void renderStyles(core::Canvas& cv) const {
		if (!newHeld)
			return;
		for (int c = 0; c < push::kPadCols; c++) {
			const int st = stylePager.styleAt(c, styles::MS_COUNT);  // (v4 balayage) the page shown
			cv.setPad(0, c, st < 0 ? PushColor::Off : st == genStyle ? PushColor::White : stylePager.page ? PushColor::Amber : st < 5 ? PushColor::Orange : PushColor::Sky);
		}
		core::drawStyleRow3(cv, stylePager, styles::MS_COUNT, genStyle, PushColor::Amber);  // (lot 1212 styles) row 3: the page after
	}
	void renderButtons(core::Canvas& cv) const {
		core::drawTabs(cv, kTabs, devPage, ButtonColor::Green, ButtonColor::Yellow);
		if (devPage > 0)
			core::tabsLine(cv, kTabs, devPage);
		else {
			// No page up: the row still opens the tabs, all dim.
			for (int t = 0; t < core::TAB_COUNT; t++)
				cv.setLower(t, kTabs.active(t) ? ButtonColor::Yellow : ButtonColor::Off, kTabs.active(t) ? Led::Dim : Led::Off);
			core::tabsLine(cv, kTabs, 0);
		}
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);  // (patterns32) the rack's page shown
			if (s == queued)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else if (s == sceneNow)
				cv.setScene(b, ButtonColor::Green, Led::Full);
			else if (s == sceneChain.next(sceneNow))  // (2026-11-04) where the chain goes next
				cv.setScene(b, ButtonColor::Yellow, Led::Blink);
			else
				cv.setScene(b, scene[s].used ? ButtonColor::Amber : ButtonColor::Off, scene[s].used ? Led::Dim : Led::Off);
		}
		machine::drawHeld(cv, push::Button::Shift, shift);
		cv.setButton(push::Button::Clip, mode == MODE_NOTE ? Led::Full : Led::Dim);  // (v10) lit in its mode (both branches were Dim)
		cv.setButton(push::Button::Track, mode == MODE_TRACK ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Undo, undo.canUndo() || undo.canRedo() ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Delete, deleteHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Duplicate, duplicateHeld ? Led::Full : Led::Dim);
		for (push::Button b : {push::Button::Accent, push::Button::Repeat, push::Button::Record, push::Button::Quantize,
		                       push::Button::Double, push::Button::In, push::Button::Out, push::Button::OctaveDown, push::Button::OctaveUp})
			cv.setButton(b, Led::Off);
		// (v2 styles melo) GEN: a master in a style; (v10) blinks while a GEN / MUTATE waits for the bar
		cv.setButton(push::Button::New, newHeld ? Led::Full : (genQueued ? Led::Blink : Led::Dim));
	}
	void where(char* out, size_t size) const {
		if (devPage == DP_CHAIN)
			std::snprintf(out, size, "LIMIT 2/3 CHAIN");  // (fusion4) its tab is LIMIT
		else if (devPage > 0)
			kTabs.title(devPage, out, size);
		else
			std::snprintf(out, size, "%s", mode == MODE_TRACK ? "TRACK" : "NOTE");
	}
	/// "ECORCE  3:CHILL*  NOTE  A MONO INS".
	void header(core::Canvas& cv) const {
		char edited[16], w[20], badges[32];
		if (sceneNow >= 0)
			std::snprintf(edited, sizeof(edited), "%s:%s%s", session::sceneTag(sceneNow), scene[sceneNow].name, this->edited() ? "*" : "");
		else
			std::snprintf(edited, sizeof(edited), "custom");
		where(w, sizeof(w));
		// (v2) BYPASS said whatever the master is named (the factory's name says it already).
		bool byp = bypassed() && !(sceneNow >= 0 && !std::strcmp(scene[sceneNow].name, "BYPASS") && !this->edited());
		std::snprintf(badges, sizeof(badges), "%s%s%s%s%s%s%s%s", byp ? "BYPASS " : "", mon.listen >= 0 ? "LISTEN " : "", mon.ref ? "REF " : "", mon.delta ? "DELTA " : "", mon.before ? "A " : "",
		              mon.mono ? "MONO " : "", mon.bass ? "BASS " : "", insert ? "INS" : "");  // (lot 0812) DELTA
		size_t n = std::strlen(badges);
		if (n && badges[n - 1] == ' ')
			badges[n - 1] = 0;
		core::header(cv, "ECORCE", edited, w, badges);
	}
	void loudnessBlocks(core::Canvas& cv) const {
		char a[12], b[12], buf[40];
		luText(chain.outMeter.shortTerm(), a, sizeof(a));
		luText(chain.outMeter.integrated(), b, sizeof(b));
		std::snprintf(buf, sizeof(buf), "S %s  I %s", a, b);
		cv.setBlock(0, 2, buf);
		luText(chain.truePeak.heldDb(), a, sizeof(a));
		std::snprintf(buf, sizeof(buf), "TP %s GR %.1f", a, static_cast<double>(chain.glueGr + chain.limGr + chain.ceilGr));
		if (learning())  // (v2) LEARN: its round and the input now
			std::snprintf(buf, sizeof(buf), "LEARN%d %s%+.1f", learnRound + 1, learnParam == P_OUT ? "OUT" : "IN",
			              static_cast<double>(set.v[learnParam == P_OUT ? P_OUT : P_INPUT]));  // (lot 0812) OUTPUT after a GEN
		cv.setBlock(0, 3, buf);
	}
	void renderControls(core::Canvas& cv) const {
		char buf[24];
		for (int e = 0; e < push::kEncoders; e++) {
			int id = encoderParam(e);
			if (devPage == 0) {  // (2026-11-05) the LIVE page
				char name[24];
				liveColumn(e, name, sizeof(name), buf, sizeof(buf));
				cv.setColumn(1, e, name);
				cv.setColumn(2, e, buf);
				continue;
			}
			if (id < 0 || id >= P_COUNT) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
				continue;
			}
			cv.setColumn(1, e, devPage == 0 ? kMainNames[e] : param(id).shortName);
			valueText(id, set.v[id], buf, sizeof(buf));
			cv.setColumn(2, e, buf);
		}
	}
	/// + MESURE: the meter in figures over encoders 1-6.
	void renderMeasure(core::Canvas& cv) const {
		char buf[16];
		static const char* const names[6] = {"MOMENT", "SHORT", "INTEGR", "TRUE PK", "GLUE GR", "LIM GR"};
		float v[6] = {chain.outMeter.momentary(), chain.outMeter.shortTerm(), chain.outMeter.integrated(), chain.truePeak.mostDb(),
		              chain.glueGr, chain.limGr + chain.ceilGr};
		for (int i = 0; i < 6; i++) {
			cv.setColumn(1, i, names[i]);
			if (i < 4)
				luText(v[i], buf, sizeof(buf));
			else
				std::snprintf(buf, sizeof(buf), "%.1fdB", static_cast<double>(v[i]));
			cv.setColumn(2, i, buf);
		}
	}
	/// (lot 9) +METER 2/2: the reference, its figures beside the master's.
	void renderRef(core::Canvas& cv) const {
		char buf[16];
		const RefSound* s = ref.sound();
		cv.setColumn(1, kRefHearEnc, "Hear");
		cv.setColumn(2, kRefHearEnc, !s ? "no file" : mon.ref ? "REF" : "master");
		cv.setColumn(1, kRefMeasureEnc, "Measure");
		cv.setColumn(2, kRefMeasureEnc, !s ? "--" : tone.seconds() < 2.f ? "wait" : "turn");
		cv.setColumn(1, 3, "RefLUFS");
		luText(s ? s->lufs : kNoLoudness, buf, sizeof(buf));
		cv.setColumn(2, 3, buf);
		cv.setColumn(1, 4, "OurLUFS");
		luText(refOurs, buf, sizeof(buf));
		cv.setColumn(2, 4, s ? buf : "--");
		cv.setColumn(1, 5, "RefBPM");
		std::snprintf(buf, sizeof(buf), s && s->tempo.bpm > 0.0 ? "%.1f" : "--", s ? s->tempo.bpm : 0.0);
		cv.setColumn(2, 5, buf);
		cv.setColumn(1, 6, "Bars");
		cv.setColumn(2, 6, !s ? "--" : refBar() > 0.0 ? "aligned" : "free");
	}
	/// (lot 10) +METER 3/3: the figures of the whole piece since RESET, and what will be done to its level.
	void renderFigures(core::Canvas& cv) const {
		static const char* const names[6] = {"Range", "PLR", "PSR", "Song-14", "Clip-14", "Song-16"};
		const float i = chain.outMeter.integrated(), top = chain.truePeak.mostDb();
		const bool there = i > kNoLoudness + 1.f;
		const float v[6] = {chain.outMeter.range(), plr(), psr(), playedAt(PL_SONG14, i, top), playedAt(PL_CLIP14, i, top), playedAt(PL_SONG16, i, top)};
		char buf[16];
		for (int k = 0; k < 6; k++) {
			cv.setColumn(1, k, names[k]);
			std::snprintf(buf, sizeof(buf), !there ? "--" : k == 0 ? "%.1fLU" : k < 3 ? "%.1fdB" : "%+.1fdB", static_cast<double>(v[k]));
			cv.setColumn(2, k, buf);
		}
	}
	/// The highest peak over the loudness: of the piece, of the last three seconds. dB, 0 = nothing heard.
	float plr() const { return over(chain.truePeak.mostDb(), chain.outMeter.integrated()); }
	float psr() const { return over(chain.truePeak.recentDb(), chain.outMeter.shortTerm()); }
	static float over(float top, float loud) { return loud > kNoLoudness + 1.f && top > kNoLoudness + 1.f ? top - loud : 0.f; }
	void render(core::Canvas& cv, const Context& c) {
		(void) c;
		renderPads(cv);
		renderButtons(cv);
		header(cv);
		loudnessBlocks(cv);
		renderControls(cv);
		if (devPage == DP_MESURE)
			renderMeasure(cv);
		if (devPage == DP_REF)  // (lot 9)
			renderRef(cv);
		if (devPage == DP_FIGURES)  // (lot 10)
			renderFigures(cv);
		if (bandOfPage(devPage) >= 0) {
			const int k = bandOfPage(devPage);
			char buf[16];
			cv.setColumn(1, kListenEnc, "Listen");
			const float by = chain.peqRunning ? chain.peq.moved(k) : 0.f;
			if (mon.listen != k && std::fabs(by) >= 0.05f)
				std::snprintf(buf, sizeof(buf), "%+.1fdB", static_cast<double>(by));  // what it does now, as long as nobody listens
			else
				std::snprintf(buf, sizeof(buf), "%s", mon.listen == k ? "ON" : "off");
			cv.setColumn(2, kListenEnc, buf);
		}
		if (devPage == DP_GEN) {  // (v10, pass 2)
			char buf[16];
			cv.setColumn(1, kGenStyleEnc, core::families::styleFamily(styles::kStyleNames[genStyle]));
			cv.setColumn(2, kGenStyleEnc, styles::kStyleNames[genStyle]);
			cv.setColumn(1, kGenMutateEnc, "Mutate");
			std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::lround(mutateAmount * 100.f)));
			cv.setColumn(2, kGenMutateEnc, buf);
		}
		if (devPage == DP_CHAIN) {  // (2026-11-04) the chain of the master playing
			char buf[40];
			for (int i = 0; i < CH_COUNT; i++) {
				cv.setColumn(1, i, kChainCtlNames[i]);
				chainCtlText(i, buf, sizeof(buf));
				cv.setColumn(2, i, buf);
			}
			sceneChain.text(chainEdited(), true, buf, sizeof(buf), 'M');
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, "scene+scene=chain");
		}
		if (liveSet.learning >= 0)
			core::liveLearnLine(liveSet, cv);  // (2026-11-05) LIVE 3: TURN A CONTROL
		// (2026-11-05) A master held: encoders 1-2 are its chain, said while held.
		int hs = heldScene();
		if (hs >= 0) {
			char buf[40];
			sceneChain.text(hs, true, buf, sizeof(buf), 'M');
			cv.setBlock(0, 2, buf);
			cv.setBlock(0, 3, "1 Next  2 Bars");
			for (int i = 0; i < CH_COUNT; i++) {
				cv.setColumn(1, i, kChainCtlNames[i]);
				chainCtlText(i, buf, sizeof(buf), hs);
				cv.setColumn(2, i, buf);
			}
			for (int i = CH_COUNT; i < push::kEncoders; i++) {
				cv.setColumn(1, i, "");
				cv.setColumn(2, i, "");
			}
		}
		guide.apply(cv, shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
		// (02/12) New held: the arrows taken (Core forwards them only then) and the names of the page over row 1
		if (newHeld)
			core::showStylePage(cv, stylePager, styles::MS_COUNT, [](int s) { return styles::kStyleNames[s]; });
		liveSet.publish();  // (2026-11-05) for the LIVE menu
	}

	/// The names of the buttons (Select / Shift held).
	void legend(core::Legend& l, bool shiftLayer) const {
		for (int t = 0; t < core::TAB_COUNT; t++)
			l.setLower(t, !kTabs.active(t) ? "" : t == core::TAB_PLUS ? "+METER" : kTabTitles[t],  // (2026-11-05) the real names
			           kTabs.tabOf(devPage) == t ? "here" : "");
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);  // (patterns32) the rack's page shown
			// (2026-11-04) a master that chains: where it goes ("play>B2").
			char state[9];
			const char* st = s == queued ? "next" : s == sceneNow ? "play" : "";
			if (sceneChain.chained(s)) {
				std::snprintf(state, sizeof(state), "%s>%s", st, session::sceneTag(sceneChain.next(s)));
				st = state;
			}
			l.setScene(b, scene[s].used ? scene[s].name : session::sceneTag(s), st);
		}
		if (shiftLayer) {
			l.setHint("SHIFT+scene: now  SHIFT+enc: fine  +Undo: redo  +RESET: LEARN");
			l.setHint2("hold = store (empty, playing)  Delete+scene=clear  Dup+scene=copy");
		}
		else if (mode == MODE_TRACK)
			l.setHint("TRACK: a column a control, rows 1-8 its value  strip = ENERGY");
		else {
			l.setHint("row 1: CUT EQ GLUE LIMIT in/out, MONO LOWS A/B: hold = held");
			l.setHint2("rows 2-8: meter vs target  strip=ENERGY  Select+scene=reload");
		}
	}

	void publishState() {
		int back = 1 - shownFront.load(std::memory_order_relaxed);
		Shown& s = shown[back];
		s.in = chain.peakIn;
		s.out[0] = chain.peakOut[0];
		s.out[1] = chain.peakOut[1];
		s.glueGr = chain.glueGr;
		s.limGr = chain.limGr;
		s.ceilGr = chain.ceilGr;
		s.mom = chain.outMeter.momentary();
		s.shortTerm = chain.outMeter.shortTerm();
		s.integrated = chain.outMeter.integrated();
		s.target = set.v[P_TARGET];
		s.tp = chain.truePeak.heldDb();
		s.tpMost = chain.truePeak.mostDb();
		s.matchDb = chain.matchGainDb();
		s.energy = energy();
		s.sceneNow = sceneNow;
		s.queued = queued;
		for (int i = 0; i < kScenes; i++)
			s.chainNext[i] = static_cast<int8_t>(sceneChain.next(i));
		s.used = usedScenes();  // (patterns32)
		s.before = mon.before;
		s.mono = mon.mono;
		s.bass = mon.bass;
		s.insert = insert;
		for (int t = 0; t < 4; t++)
			s.stage[t] = set.on(kToolParam[t]);
		s.bypass = bypassed();  // (v2)
		s.learn = static_cast<int8_t>(learnRound);
		s.learnOut = learnParam == P_OUT;  // (lot 0812)
		s.delta = mon.delta;
		s.ref = mon.ref;  // (lot 9)
		s.refBars = refBar() > 0.0;
		s.ours = refOurs;
		s.toneFor = std::min(2.f, tone.seconds());
		s.dynCut = chain.deqShown;
		s.sampleRate = chain.sampleRate;
		s.engine = chain.p;
		s.listen = static_cast<int8_t>(mon.listen);  // (lot 10)
		for (int k = 0; k < kPeqBands; k++)
			s.peqMove[k] = chain.peqRunning ? chain.peq.moved(k) : 0.f;
		s.range = chain.outMeter.range();
		s.plr = plr();
		s.psr = psr();
		for (int i = 0; i < kScenes; i++)
			std::snprintf(s.name[i], sizeof(s.name[i]), "%s", scene[i].used ? scene[i].name : "");
		shownFront.store(back, std::memory_order_release);
	}
	const Shown& front() const { return shown[shownFront.load(std::memory_order_acquire)]; }

	// --- the patch ------------------------------------------------------------------------------
	// One text field (the module saves it as "state"), version 1: the master
	// recalled, the mode, GEN's style and MUTATE's amount, then the eight masters. The controls are Rack params,
	// saved by Rack. Not saved: A/B, MONO, BASSES (listening aids) and the meter.
	// The UI thread calls these (they allocate).
	void save(std::string& out) const {
		char b[64];
		std::snprintf(b, sizeof(b), "ecorce 3 %d %d %d %.4g\n", sceneNow, mode, genStyle, static_cast<double>(mutateAmount));  // (2026-11-17) 2: after factoryUpdate(); (FIX5) 3: after factoryUpdate5()
		out = b;
		// (patterns32) The eight of before always, more only up to the last master
		// that holds something (a light patch; the reader stops at the first line
		// that is not "scene").
		int saved = 8;
		for (int i = 8; i < kScenes; i++)
			if (scene[i].used || sceneChain.chained(i) || i == sceneNow)
				saved = i + 1;
		for (int i = 0; i < saved; i++) {
			const ecorce::Scene& sc = scene[i];
			char name[9];
			std::snprintf(name, sizeof(name), "%s", sc.name[0] ? sc.name : "-");
			for (char& c : name)
				if (c == ' ')
					c = '_';
			std::snprintf(b, sizeof(b), "scene %d %s", sc.used ? 1 : 0, name);
			out += b;
			for (int k = 0; k < P_COUNT; k++) {
				std::snprintf(b, sizeof(b), " %.9g", static_cast<double>(sc.v[k]));
				out += b;
			}
			out += "\n";
		}
	}
	/// A line of a master holds the controls of its time: those added since
	/// take their default.
	bool load(const char* text) {
		if (!text || (std::strncmp(text, "ecorce 1", 8) && std::strncmp(text, "ecorce 2", 8) && std::strncmp(text, "ecorce 3", 8)))
			return false;
		bool before17 = text[7] == '1';  // (2026-11-17) its CLUB and PSY LOUD: factoryUpdate()
		loadedVersion = text[7] - '0';    // (FIX5) 1 or 2: STREAM, CHILL, DUB, LIVESAFE: factoryUpdate5()
		updatedNow = false;
		const char* p = text + 8;
		char* end = nullptr;
		auto num = [&](double fallback, bool& got) -> double {
			while (*p == ' ')
				p++;
			got = false;
			if (*p == '\n' || !*p)
				return fallback;
			double v = std::strtod(p, &end);
			if (end == p)
				return fallback;
			p = end;
			got = true;
			return v;
		};
		bool got = false;
		int now = static_cast<int>(num(-1.0, got));
		int m = static_cast<int>(num(0.0, got));
		const double style = num(genStyle, got), amount = num(static_cast<double>(mutateAmount), got);  // absent (a patch of before): as they are
		if (style >= 0.0 && style < styles::MS_COUNT)
			genStyle = static_cast<int>(style);
		if (amount >= 0.0 && amount <= 1.0)
			mutateAmount = static_cast<float>(amount);
		for (int i = 0; i < kScenes; i++) {
			while (*p && *p != '\n')
				p++;
			if (*p == '\n')
				p++;
			if (std::strncmp(p, "scene ", 6)) {
				for (int e = i < 8 ? 8 : i; e < kScenes; e++)  // (patterns32) B-D it does not list: empty (A1-A8 not listed: as they were, as before)
					scene[e] = ecorce::Scene();
				break;
			}
			p += 6;
			ecorce::Scene& sc = scene[i];
			sc.used = num(0.0, got) > 0.5;
			while (*p == ' ')
				p++;
			int n = 0;
			while (*p && *p != ' ' && *p != '\n' && n < 8)
				sc.name[n++] = *p == '_' ? ' ' : *p, p++;
			sc.name[n] = 0;
			if (!std::strcmp(sc.name, "-"))
				sc.name[0] = 0;
			while (*p && *p != ' ' && *p != '\n')
				p++;
			for (int k = 0; k < P_COUNT; k++) {
				const ParamDef& d = param(k);
				float v = static_cast<float>(num(d.def, got));
				if (!std::isfinite(v))
					v = d.def;  // (v10) a NaN passed the bounds (both comparisons false)
				sc.v[k] = v < d.min ? d.min : (v > d.max ? d.max : v);
			}
			if (before17 && ecorce::factoryUpdate(sc.name, sc.v) && i == clampi(now, -1, kScenes - 1))
				updatedNow = true;
			if (loadedVersion <= 2 && ecorce::factoryUpdate5(sc.name, sc.v) && i == clampi(now, -1, kScenes - 1))
				updatedNow = true;  // (FIX5)
		}
		sceneNow = clampi(now, -1, kScenes - 1);
		if (sceneNow >= 0 && !scene[sceneNow].used)
			sceneNow = -1;
		mode = clampi(m, 0, MODE_COUNT - 1);
		queued = -1;
		genQueued = false;  // (v10) a GEN waiting for its bar no longer overwrites the set recalled
		learnStop();          // (lot 0812) the LEARN of a new ECORCE's start too (learnWait)
		genAnchored = false;  // (lot 0812) Delete + New: not to the start's BYPASS
		undo.clear();
		return true;
	}

	void status(char* buf, size_t size) const {
		char a[12], b[12];
		luText(chain.outMeter.shortTerm(), a, sizeof(a));
		luText(chain.outMeter.integrated(), b, sizeof(b));
		std::snprintf(buf, size, "%s%s  S %s  I %s LUFS%s", sceneNow >= 0 ? scene[sceneNow].name : "custom", edited() ? "*" : "", a, b,
		              mon.ref ? "  REFERENCE" : mon.delta ? "  DELTA" : (mon.before ? "  A: BEFORE" : ""));  // (lot 0812) DELTA
	}
};

}  // namespace pushecorce
