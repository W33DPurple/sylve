#pragma once
// Push LIANE — the polyrhythm that ties the machines together, played from the
// Push. Pure C++17, no Rack dependency: tests/test_liane.cpp drives it with
// the host compiler; instruments/Liane.cpp is the Rack module (the jacks, the
// links to the other machines, the panel).
//
// Four lianes (Engine.hpp): each divides Core's clock (DIV 1..16, the rhythm
// generators of the Subharmonicon) and walks eight steps whose bits and notes
// CHAOS turns at each round (the Labyrinth). Each plays a machine of the rack
// with no cable (TARGET), or the voice of its own (OWN), or only its jacks (CV).
//
// The modes of every machine (pad rows counted from the bottom, row 1 = the
// lowest):
// NOTE
//   rows 5-8         the four lianes (row 8 = liane 1), a pad a step: lit in
//                    the colour of its target when it plays, dim when silent,
//                    dark past LENGTH, white when it just played. Tap = the
//                    step on / off (the liane is chosen too); Shift + tap =
//                    LENGTH ends there.
//   row 4            pads 1-4: choose the liane; 5-8: mute it (red).
//   rows 1-2         DIV of the liane chosen (1..16): a tap changes the
//                    polyrhythm as it plays; Shift + tap = its SHIFT (0..15).
//   row 3            its TARGET: OWN FORET RACINE CANOPEE ROSEE BRUME SPORE
//                    FRICHE (a machine absent is dark); Shift + a pad = CV.
//   encoders         (the LIVE page) the eight notes of the liane chosen (the
//                    Subharmonicon's step knobs); Shift = fine.
//   touch strip      ENERGY: below the middle the lianes thin out, above it
//                    CHAOS rises and from 0.85 every hit rolls.
// DEVICE: the tabs VOIX (SOURCE; 2/2 CUIVRE: the CS-80 brass layer, off by
//   default: Cuivre ON, Level, Brill, Swell, Attack, Detune, Chorus, Chord;
//   while it is on, the pressure of any pad swells it: Brass.hpp), FILTRE, AMPLI, ENVOIS (FX), MOD (ENERGY;
//   CV IN; CV OUT), LIANE (PAS: the liane chosen; 2/3 its target, lane, bits,
//   mute, AUTO STORE; 3/3 the chain), MACHINE (RATE, RESET, CHAOS, TRANSPOSE),
//   + LIANES (the four DIVs and DENSITYs at once).
// Everywhere: the row above the pads = the tabs; the scene buttons = the 32
//   patterns (the rack's page shown): tap = on the next bar (stopped: now),
//   Shift + tap = now, hold = store (an empty pattern or the one that plays,
//   never over another filled one: core/SceneHold.hpp), Delete + tap =
//   clear, Duplicate + tap =
//   the pattern playing copied there, one held + another tapped = the first
//   chains to the second. AUTO STORE (PAS 2/3, encoder 8): leaving a pattern
//   keeps what was changed in it. A pattern holds every control but ENERGY.
//   New = MUTATE; New held + a pad of row 1 = GEN in that style (page 1:
//   POLY TRIBE TEKNO PSY DARK CHILL LABY EUCLID; New held + Right = page 2:
//   HARDCORE HI-TECH GOA FOREST AMBIENT DOWNTMPO HARDTEK FULL-ON, Left =
//   back, the display names the page); Shift + New = GEN again (the last
//   style, a new seed); Delete + New = Undo. Undo = sixteen levels, Shift +
//   Undo = redo. User = the bank (the controls).
// (lot 0612) Brought to the level of the other machines:
//   NOTES   in SCALE, a step's number reads "+2 B": the degree, then the note
//           it plays (Core's root and scale, OCT, TRANSPOSE; Core's names).
//   INSERT  FX 2/3 INSERT, 3/3 INSERT 2: the house insert (core/Insert.hpp)
//           on the voice of its own (OWN + CUIVRE), the same pages and gestures
//           as RACINE's; PRE = before the sends (Core's buses take its sound),
//           POST = after them (the out only). In the Undo, each pattern, the
//           bank ("insert", "sceneInserts"); none = the sound of before.
//   SENDS   FX 1/3: encoders 1-4 the machine's sends (the masters), 5-8
//           the liane chosen's dose of each (100 % = as before). The voice is
//           one (mono, the newest hit strikes it): the sends follow the liane
//           whose note it plays now, glided over 5 ms (no click). A liane that
//           plays another machine goes through that machine's sends.
//   LOCKS   a step held (rows 5-8) + an encoder = that step's lock (as
//           RACINE): Send A-D, its Gate, its Velocity, Cutoff, Reso, F.Env,
//           Decay, Drive; Delete + a step held + the encoder = that lock off.
//           A step with locks is lit in the lock hue. A tap on a step that is
//           on turns it off at the release (short, no encoder turned).
// (lot 0712) The rest of the charter:
//   INSERT  its MIX ("INS_DOSE") and the five main settings of every effect
//           (core/InsertMod.hpp, "INS_<effect>_<n>") are targets of MOD 1-4,
//           of the routes, of CV OUT and of LIVE; LEARN from encoders 2 and
//           4-8 of FX 2/3 INSERT. A step held there + encoder 2 or 4-8 =
//           that step's lock (MIX, encoders 4-8 whatever the effect, as
//           RACINE). Nothing routed and nothing locked: the sound of before.
//   EDITOR  the panel's editor writes the locks of a step (its disc, right
//           click: "Locks"), as every machine with steps (EA_LOCK).
//   BANK    the bank keeps the locks too ("locks"; an entry of before: none).
#include "../../core/ModSpan.hpp"  // (corrfiltres) modGrown
#include "../../core/Words.hpp"  // (corr surface) the words of the display
#include "../Machine.hpp"
#include "../../core/Editor.hpp"
#include "../../core/GenBar.hpp"  // (lot 0812C, gestes) GEN / MUTATE on the bar
#include "../../core/GenFresh.hpp"  // (lot 27) a GEN that does not come back on itself
#include "../../core/RackXfade.hpp"  // (lot1512 surface) the rack crossfader
#include "../../core/Guide.hpp"
#include "../../core/Insert.hpp"       // (lot 0612) the house insert
#include "../../core/InsertMod.hpp"    // (lot 0712) its settings as targets of MOD and LIVE
#include "../../core/StepGrammar.hpp"  // (lot 0612) core::lockHue
#include "../../core/LockGlide.hpp"  // (lot 0812F, glisse) the locks that slide
#include "../../core/Live.hpp"
#include "../../core/ModIn.hpp"
#include "../../core/SceneChain.hpp"
#include "../../core/StylePages.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#include "../../core/StripDose.hpp"  // (corrjeu) the strip at rest
#include "Brass.hpp"
#include "Engine.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace pushliane {

using namespace liane;
using machine::Context;
using push::ButtonColor;
using push::Led;
using push::PushColor;

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// --- the tabs -----------------------------------------------------------------------------
// (corr2 surface, S1 / T11 / X3) the charter's tabs (were VOIX, ENVOIS, LIANE): the same pages, the same numbers
constexpr const char* kTabTitles[core::TAB_COUNT] = {"SOURCE", "FILTER", "AMP", "FX", "MOD", "SEQ", "MACHINE", "+"};
// (lot 0612) FX 2/3 INSERT, 3/3 INSERT 2 (the pages are not saved: their numbers may move)
constexpr core::TabSet kTabs = {{2, 1, 2, 4, 3, 3, 1, 1}, "LIANES", kTabTitles};  // (lot 0312) SOURCE 2/2 = CUIVRE
enum DevPage { DP_NONE, DP_SOURCE, DP_CUIVRE, DP_FILTRE, DP_AMPLI, DP_AMPENV, DP_FX, DP_INSERT, DP_INSERT2, DP_DUCK, DP_MOD, DP_CVIN, DP_CVOUT, DP_PAS, DP_PAS2, DP_CHAIN, DP_MACHINE, DP_PLUS, DP_COUNT };
static_assert(DP_COUNT == 18, "seventeen pages");
constexpr int kFxSendDuck = 3;  // (corrlis) FX 4/4: REVERB/ECHO/DUCK, the last of FX as everywhere
/// A code of the pages: a param id, or the liane chosen's control k (kSel + k), or AUTO STORE.
constexpr int kSel = 1000;
constexpr int X_AUTOSTORE = 2000;
/// (lot 0612) The liane chosen's dose of the machine's send b (FX 1/3, encoders 5-8).
constexpr int kSelSend = 1100;
/// (lot2012 liane) PAS 2/3: the liane chosen's euclid tools (they rewrite its
/// BITS: Pulses spread over its LEN, Rotate turns them) and its own RATE.
constexpr int X_PULSES = 2001, X_ROTATE = 2002;
constexpr int kSelRate = 1200;
/// (lot 2512, machines) PAS 3/3 encoder 3: the liane chosen's LINK to the one before.
constexpr int kSelLink = 1300;
inline bool euclidTool(int code) { return code == X_PULSES || code == X_ROTATE; }
enum ChainCtl { CH_NEXT, CH_BARS, CH_COUNT };
/// (ergo) PAS 3/3 encoder 8: LIBERTE of the next GEN, one finger (Shift + New + encoder 8 stays).
constexpr int kLibertyEnc = 7;
constexpr const char* kChainCtlNames[CH_COUNT] = {"Next", "Bars"};
constexpr int kPageSlots[DP_COUNT][push::kEncoders] = {
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{P_WAVE, P_SUB1, P_SUB2, P_INTERVAL, P_SUBMIX, P_GLIDE, P_TRANSPOSE, -1},
	{P_BRASS, P_BR_LEVEL, P_BR_BRILL, P_BR_SWELL, P_BR_ATTACK, P_BR_DETUNE, P_BR_CHORUS, P_BR_CHORD},  // (lot 0312) CUIVRE
	{P_CUTOFF, P_RESO, P_FENV, P_FATK, P_FDEC, P_FMODEL, P_FOLD, P_FTYPE},  // (lot2012 filtres) 6 the filter's MODEL; (29/12) 7 and 8
	{P_ATK, P_DEC, P_DRIVE, P_DTYPE, P_LEVEL, P_SUSTAIN, P_VELVOL, P_TRIM},  // (lot 27) 6 to 8
	{P_FATK, P_FDEC, P_FENV, P_BR_ATTACK, P_REL, P_FSUS, P_FREL, P_DPLACE},  // (29/12) 5 to 8; (lot 7) AMPLI 2/2: the other envelopes, FILTRE's and CUIVRE's own settings
	{P_SENDA, P_SENDB, P_SENDC, P_SENDD, kSelSend + 0, kSelSend + 1, kSelSend + 2, kSelSend + 3},  // (lot 0612) + the liane chosen's
	{-1, -1, -1, -1, -1, -1, -1, -1},  // (lot 0612) INSERT: the insert's own
	{-1, -1, -1, -1, -1, -1, -1, -1},  // (lot 0612) INSERT 2
	{P_SENDA, P_SENDB, -1, P_DUCK, -1, -1, P_DUCKREL, -1},  // (corrlis) DUCK, GRAINE's encoders
	{P_ENERGY, P_NRG_DENS, P_NRG_CHAOS, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},  // CV IN: the jacks
	{-1, -1, -1, -1, -1, -1, -1, -1},  // CV OUT
	{kSel + LP_DIV, kSel + LP_SHIFT, kSel + LP_LEN, kSel + LP_DENS, kSel + LP_OCT, kSel + LP_MODE, kSel + LP_GATE, kSel + LP_VEL},
	{kSel + LP_TARGET, kSel + LP_LANE, kSel + LP_BITS, kSel + LP_MUTE, X_PULSES, X_ROTATE, kSelRate, X_AUTOSTORE},  // (lot2012 liane) 5-7
	{-1, -1, kSelLink, -1, -1, -1, P_GENWHAT, -1},  // CHAIN: Next, Bars, (lot 2512, machines) Link, what GEN draws, LIBERTE
	{P_LEVEL, P_RATE, P_RESET, P_CHAOS, P_TRANSPOSE, P_ACCENT, P_PHRASE, -1},  // (corr surface, B6 / T1) Master on 1 (also AMPLI 5); (lot 27) 6 and 7
	{laneParam(0, LP_DIV), laneParam(1, LP_DIV), laneParam(2, LP_DIV), laneParam(3, LP_DIV),
	 laneParam(0, LP_DENS), laneParam(1, LP_DENS), laneParam(2, LP_DENS), laneParam(3, LP_DENS)},
};
inline bool lanePage(int page) { return page == DP_PAS || page == DP_PAS2 || page == DP_CHAIN; }
/// The param a code stands for, the liane chosen being `lane`.
inline int codeParam(int code, int lane) {
	if (code >= kSel && code < kSel + LP_COUNT)
		return laneParam(clampi(lane, 0, kLanes - 1), code - kSel);
	if (code >= kSelSend && code < kSelSend + 4)  // (lot 0612)
		return laneSendParam(clampi(lane, 0, kLanes - 1), code - kSelSend);
	if (code == kSelRate)  // (lot2012 liane)
		return P_LRATE + clampi(lane, 0, kLanes - 1);
	if (code == kSelLink)  // (lot 2512, machines)
		return P_LINK + clampi(lane, 0, kLanes - 1);
	return code >= 0 && code < P_COUNT ? code : -1;
}

// --- MOD, LIVE, the editor: the table of the settings --------------------------------------
/// Element 0 = the machine (the voice, the clock), 1..4 = the lianes (the pages LIANE).
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	if (page <= 0 || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders)
		return false;
	int code = kPageSlots[page][enc];
	if (code < 0 || code == X_AUTOSTORE || euclidTool(code))
		return false;
	bool sel = code >= kSel;
	if (sel != (el > 0))
		return false;
	int id = codeParam(code, el - 1);
	if (id < 0)
		return false;
	const ParamDef& d = param(id);
	char key[24], pre[4] = "";
	controlKey(id, key, sizeof(key));
	if (laneOf(id) >= 0)
		std::snprintf(pre, sizeof(pre), "%d", laneOf(id) + 1);
	else if (laneOfSend(id) >= 0)  // (lot 0612)
		std::snprintf(pre, sizeof(pre), "%d", laneOfSend(id) + 1);
	m.set(key, pre, d.shortName, id, d.min, d.max, stepped(id));
	return true;
}
/// The natural sources of CV OUT: the pitch and the gate of each liane, the voice's envelope.
enum Natural { NAT_P1, NAT_P2, NAT_P3, NAT_P4, NAT_G1, NAT_G2, NAT_G3, NAT_G4, NAT_ENV, NAT_COUNT };
inline const core::CvNatural* naturals() {
	static const core::CvNatural n[NAT_COUNT] = {
		{"@P1", "PITCH 1", core::CV_PITCH}, {"@P2", "PITCH 2", core::CV_PITCH}, {"@P3", "PITCH 3", core::CV_PITCH}, {"@P4", "PITCH 4", core::CV_PITCH},
		{"@G1", "GATE 1", core::CV_GATE},   {"@G2", "GATE 2", core::CV_GATE},   {"@G3", "GATE 3", core::CV_GATE},   {"@G4", "GATE 4", core::CV_GATE},
		{"@ENV", "VOICE", core::CV_UNI},
	};
	return n;
}
// (lot 0712) THE INSERT'S SETTINGS AS TARGETS (core/InsertMod.hpp, as RACINE):
// its MIX ("INS_DOSE", kDoseRef) and the five main settings of every effect
// ("INS_<effect>_<n>", kInsRefBase + place), after the controls and the refs
// of the editor (kEditChain..kEditAutoStore), never saved by number (keys).
// Process() hands MOD a table of kModVals values: the controls, then these.
constexpr int kDoseRef = P_COUNT + 8;
constexpr const char* kDoseKey = "INS_DOSE";
constexpr int kInsRefBase = kDoseRef + 1;
constexpr int kModVals = kInsRefBase + core::kInsertModCount;
constexpr bool insRef(int ref) { return ref >= kInsRefBase && ref < kModVals; }
static_assert(kModVals <= core::kEditValuesMax, "the refs the editor may publish");

/// (29/12) The settings of the fold that no page of the Push has: the mouse's (editorBuild), and MOD's.
constexpr int kMouseOnly[4] = {P_FSYM, P_FLEVEL, P_FVEL, P_FPLACE};
inline void mouseControl(int id, core::ModTarget& m) {
	char key[24];
	controlKey(id, key, sizeof(key));
	m.set(key, "", param(id).shortName, id, param(id).min, param(id).max, stepped(id));
}

inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 1 + kLanes, describeControl);
		core::modGrown(t, [](int id) { return id == P_FMODEL; }, core::kOwnFiltersOld);  // (corrfiltres)
		core::modGrown(t, [](int id) { return id >= 0 && id < laneParam(kLanes, 0) && (id - laneParam(0, 0)) % (laneParam(1, 0) - laneParam(0, 0)) == LP_MODE; }, MD_FIX + 1);  // (circuits) MUSE
		// The notes of the lianes (the LIVE page's), after the pages.
		for (int l = 0; l < kLanes; l++)
			for (int s = 0; s < kSteps; s++) {
				int id = stepParam(l, s);
				char key[24], pre[4];
				controlKey(id, key, sizeof(key));
				std::snprintf(pre, sizeof(pre), "%d", l + 1);
				core::ModTarget m;
				m.set(key, pre, param(id).shortName, id, param(id).min, param(id).max, true);
				t.add(m, core::TAB_PAS, kTabs.page(core::TAB_PAS, 0));
			}
		for (int id : kMouseOnly) {  // (29/12)
			core::ModTarget m;
			mouseControl(id, m);
			t.add(m, core::TAB_FILTRE, DP_FILTRE);
		}
		{  // (lot 0712) then the insert's MIX and the main settings of every effect
			core::ModTarget m;
			m.set(kDoseKey, "", "Dose", kDoseRef, 0.f, 1.f, false);
			t.add(m, core::TAB_FX, DP_INSERT);
			core::insertModAdd(t, "", "", kInsRefBase, core::TAB_FX, DP_INSERT);
		}
		t.setNaturals(naturals(), NAT_COUNT, false);
		return &t;
	}();
	return *table;
}
constexpr int kEditChain = P_COUNT;               // + CH_NEXT, CH_BARS
constexpr int kEditAutoStore = kEditChain + CH_COUNT;
static_assert(kDoseRef > kEditAutoStore, "(lot 0712) the insert's refs after the editor's");
inline void editorBuild(core::EditorTable& t) {
	t.build(kTabs, 1 + kLanes, [](int page, int enc, int el, core::EditCell& c) {
		if (page == DP_CHAIN && kPageSlots[page][enc] < 0) {
			if (el != 0 || enc >= CH_COUNT)
				return false;
			if (enc == CH_NEXT)
				c.t.set("CHAIN_NEXT", "", kChainCtlNames[enc], kEditChain + enc, -1.f, static_cast<float>(kScenes - 1), true);
			else
				c.t.set("CHAIN_BARS", "", kChainCtlNames[enc], kEditChain + enc, 1.f, static_cast<float>(core::kChainBarsMax), true);
			c.def = enc == CH_NEXT ? -1.f : 1.f;
			c.turned = enc == CH_BARS;
			return true;
		}
		if (page == DP_PAS2 && enc == 7) {
			if (el != 0)
				return false;
			c.t.set("AUTOSTORE", "", "AutoStor", kEditAutoStore, 0.f, 1.f, true);
			c.def = 1.f;
			return true;
		}
		if (!describeControl(page, enc, el, c.t))
			return false;
		c.def = param(c.t.ref).def;
		if (param(c.t.ref).unit == U_BITS)
			c.turned = true;
		return true;
	});
	t.setElement(0, "M");
	for (int l = 0; l < kLanes; l++) {
		char n[4];
		std::snprintf(n, sizeof(n), "%d", l + 1);
		t.setElement(1 + l, n);
	}
	t.setPage(DP_CVIN, core::EP_EMPTY, "MOD:CV IN (jacks)");
	t.setPage(DP_CVOUT, core::EP_EMPTY, "MOD:CV OUT (jacks)");
	t.setPage(DP_AMPENV, core::EP_CELLS, "AMP:FILTER+BRASS ENV");  // (lot 7)
	t.setPage(DP_CHAIN, core::EP_CELLS, "SEQ:CHAIN");  // (corr2 surface, S1)
	t.setPage(DP_INSERT, core::EP_INSERT, "FX:INSERT");  // (lot 0612) (corr2 surface, S1)
	t.setPage(DP_INSERT2, core::EP_INSERT2, "FX:INSERT 2");
	for (int k = 0; k < 4 && t.count < core::kEditCellsMax; k++) {  // (29/12)
		core::EditCell c;
		mouseControl(kMouseOnly[k], c.t);
		c.t.page = c.page = DP_FILTRE;
		c.t.tab = static_cast<int8_t>(kTabs.tabOf(DP_FILTRE));
		c.enc = static_cast<int8_t>(k);
		c.element = 0;
		c.def = param(kMouseOnly[k]).def;
		if (c.t.stepped)
			c.kind = core::EK_SWITCH;
		t.c[t.count++] = c;
	}
	t.linkMods(modTable());
}
/// The buttons of the panel's editor: GEN in a style, MUTATE, the bank.
enum PanelAction { PA_GEN, PA_MUTATE = PA_GEN + GS_COUNT, PA_USER_SAVE, PA_STEPCOPY,
                   PA_LINE,  // (app) the list LINES of its page: PA_LINE + LineDo, `b` = the liane
                   PA_HEAR = PA_LINE + 5,  // (app) a step heard from its page, the clock stopped: hearStep()
                   PA_COUNT };
enum LineDo { LD_ON, LD_OFF, LD_TURN, LD_NEXT, LD_UNLOCK };

/// The colour of a target on the pads.
inline PushColor targetColor(int t) {
	static const PushColor c[TG_COUNT] = {PushColor::Lime,   PushColor::Amber,  PushColor::Red,   PushColor::Green, PushColor::Sky,  PushColor::Purple,
	                                      PushColor::Yellow, PushColor::Orange, PushColor::White, PushColor::Red,   PushColor::Amber,
	                                      PushColor::Pink,   PushColor::Sky};  // (corr flux F14) (corr2 flux F7)
	return c[clampi(t, 0, TG_COUNT - 1)];
}
inline PushColor targetDim(int t) {
	static const PushColor c[TG_COUNT] = {PushColor::GreenDim,   PushColor::AmberDark,  PushColor::RedDark,   PushColor::GreenDark,
	                                      PushColor::BlueDark,   PushColor::OrchidDark, PushColor::YellowDark, PushColor::AmberDark,
	                                      PushColor::DarkGrey,   PushColor::RedDark,    PushColor::AmberDark,
	                                      PushColor::OrchidDark, PushColor::BlueDark};  // (corr flux F14) (corr2 flux F7)
	return c[clampi(t, 0, TG_COUNT - 1)];
}

/// What the module reads of a liane at each sample (its jacks, its links).
struct LaneOut {
	int gateLeft = 0;
	bool low = false;      // one sample low: a new hit on a gate still high
	float volts = 0.f;
	float vel = 0.f;
	int degree = 0;
	uint16_t serial = 0;   // a new number at each hit (the note link's)
	uint32_t order = 0;    // the machine's count of hits when this one came (the newest wins a mono synth)
	bool gate() const { return gateLeft > 0 && !low; }
};

struct Surface {
	Settings set;          // the controls (the module's params)
	Settings played;       // as they play (MOD over them)
	liane::Scene scene[kScenes];
	int sceneNow = -1, queued = -1;
	int sel = 0;           // the liane chosen
	bool shift = false, deleteHeld = false, duplicateHeld = false;
	bool running = false;
	bool dirty = false;    // the controls moved here: the module writes its params
	bool stripTouched = false;
	bool autoStore = true;
	bool engineFrozen = false;  // (FREEZE) the tape plays: the voice is not computed
	float rackOffset = 0.f;
	int touched = -1;
	float sceneHeld[kScenes] = {};
	bool sceneFull[kScenes] = {};  // (2026-12-01) held on another filled scene: nothing stored, nothing at its release
	bool sceneDown[kScenes] = {}, sceneStored[kScenes] = {}, sceneTaken[kScenes] = {}, sceneTurned[kScenes] = {};
	core::SceneChain<kScenes> sceneChain;
	int64_t chainOrigin = -1;
	liane::Scene sceneBefore[kScenes];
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
	Lianes lianes;
	Voice voice;
	liane::Brass brass;              // (lot 0312) CUIVRE, off by default
	float brassL = 0.f, brassR = 0.f;  // its sample (volts), added to the voice's by the module
	float sampleRate = 48000.f;
	float bpm = 120.f;
	const theory::Scale* scale = &theory::mood(0);
	int root = 0;
	float swing = 0.f;
	LaneOut lane[kLanes];
	uint32_t hitCount = 0;
	Fire fired[16];
	int firedCount = 0;    // the hits of this sample (the module reads them, then clears)
	// The machines of the rack (the module, a few times a second): present, and
	// whether their link took LIANE (a synth driven by another: refused).
	bool present[TG_COUNT] = {true, false, false, false, false, false, false, false, true, false, false, false, false};  // (corr2 flux F7)
	bool refused[TG_COUNT] = {};
	// CV OUT.
	float cvOut[core::kCvOuts] = {};
	core::CvFrame cvFrame;
	// GEN.
	bool newHeld = false, newUsed = false;
	int dupLane = -1, dupStep = -1;  // (uifin) the step Duplicate copies
	int genStyle = GS_POLY;
	core::StylePager genPager;  // (v4 balayage) the page of styles under New held (row 1)
	uint32_t genSeed = 0x2C1B3C6Du;
	// The bank.
	Settings userSnap, userIn;
	char userName[9] = {};
	core::InsertState userSnapIns, userInIns;  // (lot 0612) the insert is sound: in the bank
	StepLocks userSnapLocks, userInLocks;      // (lot 0712) the locks of the steps too

	// (lot 0612) THE INSERT (core/Insert.hpp): on the voice of its own (OWN +
	// CUIVRE); the hand's (ins.s) and each pattern's.
	core::Insert ins;
	core::InsertState sceneIns[kScenes];
	core::InsertState insBefore[kScenes];  // a hold that stored, given back (as sceneBefore)
	// (lot 0612) THE LOCKS of the steps (the hand's; each pattern keeps its own in Scene).
	StepLocks locks;
	int heldLane = -1, heldStep = -1;  // the step held (rows 5-8), -1 none
	float heldTime = 0.f;
	bool heldTurned = false, heldWasOn = false, heldDelete = false;  // heldDelete: (lot 0812C) Delete was held at the press
	static constexpr float kHoldSeconds = 0.3f;  // as RACINE: a longer press is a hold, not a tap
	// What the newest note of the OWN voice locked (its step's locks of the
	// voice and the sends), until the next one. ownLane: its liane (-1 none yet).
	int ownLane = -1;
	uint32_t voiceMask = 0;  // (lot 0712) 32 bits: the insert's locks too
	float voiceLock[LK_COUNT] = {};
	// (lot 0812F, glisse, G2) The OWN voice's note slides its locks (a step
	// with StepLocks::glide) to the next step's of its liane, every 16 samples.
	core::GlideClock voiceGlide;  // in samples
	uint32_t glideFromMask = 0, glideToMask = 0;
	float glideFrom[LK_COUNT] = {}, glideTo[LK_COUNT] = {};
	int glideTick = 0;
	Settings locked;  // the controls with those locks, for the sample
	// (lot 0712) What MOD and the insert's locks move: the controls (as they
	// play), then the insert's MIX and the places of its effect (kModVals);
	// the MIX the hand set, given back after the sample (finish()).
	float modVals[kModVals] = {};
	/// (lot 0712) `played` was filled by the last sample: before it (a patch
	/// loaded with a MOD cable, the first tick runs before the first sample)
	/// the lianes read the controls, not the defaults (a whole turn was silent).
	bool playedFresh = false;
	const float* playedNow() const { return mod.any() && playedFresh ? played.v : set.v; }
	float doseSet = 0.f;
	bool doseLent = false;
	// (lot 0612) ENVOIS PAR LIANE: the four sends as they play (the machine's x
	// the dose of the liane the voice plays, its locks), glided when they move.
	float send[4] = {}, sendNow[4] = {};
	bool sendGliding = false;
	float sendCoef = 1.f;
	float sendL = 0.f, sendR = 0.f, outL = 0.f, outR = 0.f;  // the sample (finish())

	struct State {
		bool energy;  // (jeu, 25/12) kept by a turn of Energy: its Undo gives Energy back (elsewhere it stays the hand's)
		Settings set;
		liane::Scene scene[kScenes];
		int sceneNow;
		bool autoStore;
		core::SceneChain<kScenes> chain;
		core::LiveAssign live;
		core::ModAssign mod;
		core::InsertState ins;                  // (lot 0612)
		core::InsertState sceneIns[kScenes];
		StepLocks locks;
		bool xfKept;
		liane::GenRateLoan loan;
	};
	core::UndoStack<State> undo;
	State scratch;

	// What the panel draws (UI thread): published at each redraw.
	struct Shown {
		int sceneNow = -1, queued = -1, sel = 0;
		int8_t chainNext[kScenes] = {};
		uint32_t used = 0;
		char name[kScenes][9] = {};
		uint8_t bits[kLanes] = {}, liveBits[kLanes] = {};
		int8_t step[kLanes] = {}, len[kLanes] = {}, div[kLanes] = {}, target[kLanes] = {}, laneNo[kLanes] = {};
		int8_t notes[kLanes][kSteps] = {};
		bool mute[kLanes] = {}, present[TG_COUNT] = {}, refused[TG_COUNT] = {};
		float flash[kLanes] = {};
		float energy = 0.5f, level = 0.f;
		bool running = false, autoStore = true, mod = false;
		int genStyle = -1;  // (v4 balayage) the last GEN style (the panel lights its key)
		/// (v10, perf) What the panel's drawing reads, for its signature
		/// (facades/LianeFacade.hpp): a flash only as the drawing uses it (lit
		/// over 0.2), the level not at all. Until v10 the whole struct went in,
		/// two floats that fall every block with it: the screen painted again at
		/// every frame while it played (v8: 97 calls, 357 us a frame).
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
			bytes(bits, sizeof(bits));
			bytes(liveBits, sizeof(liveBits));
			bytes(step, sizeof(step));
			bytes(len, sizeof(len));
			bytes(div, sizeof(div));
			bytes(target, sizeof(target));
			bytes(laneNo, sizeof(laneNo));
			bytes(notes, sizeof(notes));
			bytes(mute, sizeof(mute));
			bytes(present, sizeof(present));
			bytes(refused, sizeof(refused));
			for (int l = 0; l < kLanes; l++) {
				unsigned char lit = flash[l] > 0.2f ? 1 : 0;
				bytes(&lit, 1);
			}
			int e = static_cast<int>(std::lround(energy * 100.f));
			bytes(&e, sizeof(e));
			bool flags[3] = {running, autoStore, mod};
			bytes(flags, sizeof(flags));
			bytes(&genStyle, sizeof(genStyle));
			return h;
		}
	};
	Shown shown[2];
	std::atomic<int> shownFront{0};

	Surface() {
		param(0);       // the table, built here (not on the audio thread)
		modTable();
		lianes.locks = &locks;  // (lot 0612) GATE and VELOCITY locks, read at each hit
		editor.showChains(true);
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, kLanes, kAppWords, AW_COUNT, kAppHeads, 1);
		editor.steps.lockKey = [](int l, int i) { return l * kSteps + i; };
#endif
		setSampleRate(48000.f);
	}
	void setSampleRate(float sr) {
		sampleRate = sr > 1000.f ? sr : 48000.f;
		voice.setSampleRate(sampleRate);
		brass.setSampleRate(sampleRate);
		ins.setSampleRate(sampleRate);  // (lot 0612)
		sendCoef = 1.f - std::exp(-1.f / (0.005f * sampleRate));
	}

	// --- the controls -------------------------------------------------------------------
	float energy() const {
		float e = set.v[P_ENERGY] + rackOffset;
		return e < 0.f ? 0.f : (e > 1.f ? 1.f : e);
	}
	void turn(int id, int delta, bool fine) {
		if (id < 0 || id >= P_COUNT || delta == 0)
			return;
		const ParamDef& d = param(id);
		float v = set.v[id];
		if (d.unit == U_BITS)  // the bits: one step's bit a detent, from the first
			v = static_cast<float>((static_cast<int>(std::lround(v)) + delta) & 0xFF);
		else if (stepped(id))
			v = core::families::stepsValue(d.unit == U_SWITCH ? d.steps : nullptr, d.min, d.max, v, delta, fine);  // (familles)
		else
			v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		set.v[id] = clampParam(id, v);
		dirty = true;
	}
	/// (lot2012 liane) PAS 2/3 encoders 5-6 on the liane chosen: Pulses = its
	/// hits spread over its LEN (Bjorklund), from the step of its first hit;
	/// Rotate = its LEN steps turned by one a detent. They write BITS (Undo,
	/// scenes, the patch keep it as a tap on a step); the steps past LEN stay.
	void euclidTurn(bool rotate, int delta) {
		int first = -1;
		if (rotate)
			euclidDo(sel, true, delta);
		else
			euclidDo(sel, false, euclidCount(sel, first) + (delta > 0 ? 1 : -1));
	}
	/// The hits in the LEN of a liane, the step of the first one (-1: none).
	int euclidCount(int l, int& first) const {
		const int len = clampi(set.lane(l, LP_LEN), 1, kSteps), bits = set.lane(l, LP_BITS) & ((1 << len) - 1);
		int n = 0;
		first = -1;
		for (int k = 0; k < len; k++)
			if ((bits >> k) & 1) {
				n++;
				first = first < 0 ? k : first;
			}
		return n;
	}
	/// Turned by `x`, or `x` hits.
	void euclidDo(int l, bool rotate, int x) {
		const int len = clampi(set.lane(l, LP_LEN), 1, kSteps), mask = (1 << len) - 1;
		const int all = set.lane(l, LP_BITS) & 0xFF, bits = all & mask;
		int first = -1;
		euclidCount(l, first);
		int out = bits;
		if (rotate) {
			const int r = ((x % len) + len) % len;
			out = ((bits << r) | (bits >> (len - r))) & mask;
		}
		else
			out = euclidBits(clampi(x, 0, len), len, first < 0 ? 0 : first);
		keepGesture(1000 + laneParam(l, LP_BITS), rotate ? "Rotate" : "Pulses");
		setValue(laneParam(l, LP_BITS), static_cast<float>((all & ~mask) | out));
		char b[24];
		valueText(laneParam(l, LP_BITS), set.v[laneParam(l, LP_BITS)], b, sizeof(b));
		guide.say("LIANE %d %s %s", l + 1, rotate ? "ROTATE" : "PULSES", b);
	}
	void setValue(int id, float v) {
		if (id < 0 || id >= P_COUNT)
			return;
		set.v[id] = clampParam(id, v);
		for (int l = 0; l < kLanes; l++)
			if (id == laneParam(l, LP_MODE))
				Lianes::museFirst(set.v, l);
		dirty = true;
	}
	/// What encoder `enc` turns now (the automation reads it too), -1 = none.
	int encoderParam(int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		if (devPage > 0)
			return devPage < DP_COUNT ? codeParam(kPageSlots[devPage][enc], sel) : -1;
		return liveParam(enc);
	}

	// --- Device ---------------------------------------------------------------------------
	void devicePage(int q) {
		liveDevice(q);
		if (q == 0xFF || q == 0xFE)
			q = nav.next(kTabs, q == 0xFE);
		else if (q == 0xFD)  // Add Effect: (lot 0612) INSERT when an effect is chosen, else ENVOIS
			q = core::insertAddEffect(ins, kTabs.page(core::TAB_FX, nav.sub[core::TAB_FX]), DP_INSERT);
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
	// --- ALL SCENES (core/AllScenes.hpp): the voice, the brass, the sends of a pattern ----------
	struct AllKept {
		float v[P_COUNT];
		core::InsertState ins;
	} allKept;
	struct AllView {
		float (&v)[P_COUNT];
		core::InsertState& ins;
	};
	core::AllMark allMark;
	void allTake() {
		for (int i = 0; i < P_COUNT; i++)
			allKept.v[i] = set.v[i];
		allKept.ins = ins.s;
	}
	AllView allNow() { return {set.v, ins.s}; }
	int allScene() const { return sceneNow; }
	void allCapture(State& s) const { capture(s); }
	float* allAt(int i) { return i >= 0 && i < P_COUNT ? &allKept.v[i] : nullptr; }
	template <class F>
	void allEach(F f) {
		for (int s = 0; s < kScenes; s++)
			if (scene[s].used) {
				AllView v{scene[s].v, sceneIns[s]};
				f(v);
			}
	}
	/// Not the lianes (their steps, lengths, rates, mutes), CHAOS nor ENERGY.
	template <class M>
	static void allVisit(M& m) {
		for (int i = 0; i < P_COUNT; i++) {
			if (!((i >= P_WAVE && i <= P_SENDD) || (i >= P_BRASS && i <= P_FMODEL) || i == P_DUCK || i == P_DUCKREL || i == P_SUSTAIN || i == P_VELVOL || i >= P_TRIM))
				continue;
			const ParamDef& d = liane::param(i);
			m.set([i](auto& s) -> auto& { return s.v[i]; }, d.min, d.max, d.unit == U_SWITCH);
		}
		core::allInsert(m, [](auto& s) -> auto& { return s.ins; });
	}
#endif
	// --- undo -----------------------------------------------------------------------------
	void capture(State& s) const {
		s.set = set;
		for (int i = 0; i < kScenes; i++)
			s.scene[i] = scene[i];
		s.sceneNow = sceneNow;
		s.autoStore = autoStore;
		s.chain.copyFrom(sceneChain);
		s.live = liveSet.a;
		s.mod = mod.a;
		s.ins = ins.s;  // (lot 0612)
		for (int i = 0; i < kScenes; i++)
			s.sceneIns[i] = sceneIns[i];
		s.locks = locks;
		s.xfKept = xfKept;
		s.loan = rateLoan;
	}
	void apply(const State& s) {
		float e = set.v[P_ENERGY];
		set = s.set;
		if (!s.energy)
			set.v[P_ENERGY] = e;  // the strip stays the hand's
		for (int i = 0; i < kScenes; i++)
			scene[i] = s.scene[i];
		sceneNow = s.sceneNow;
		autoStore = s.autoStore;
		sceneChain.copyFrom(s.chain);
		liveSet.a = s.live;
		mod.a = s.mod;
		ins.s = s.ins;  // (lot 0612) a change of effect fades (core::Insert)
		for (int i = 0; i < kScenes; i++)
			sceneIns[i] = s.sceneIns[i];
		locks = s.locks;
		xfKept = s.xfKept;
		rateLoan = s.loan;
		xfDropAt = static_cast<int64_t>(undo.serial);
		queued = -1;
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
	/// (corrmod, M18) INIT (Delete held + Browse), as on the machines that had it: the voice
	/// bare (its wave stays; filter open, no drive, no brass, no insert, no send), the
	/// locks that colour it and its links gone; the interval, the level, the lianes stay.
	static bool initParam(int id) {
		return (id >= P_WAVE && id < P_LEVEL && id != P_WAVE && id != P_INTERVAL) || (id >= P_SENDA && id <= P_SENDD) || (id >= P_BRASS && id <= P_BR_CHORD) || id == P_FMODEL || id == P_SUSTAIN || id >= P_TRIM;
	}
#ifdef PUSHRACK_APP
	void startAgain() {
		genBar.cancel();
		keepText("Start again");
		const float master = set.v[P_LEVEL];
		set.fresh();
		set.v[P_LEVEL] = master;
		queued = -1;
		locks.clearAll();
		rateLoan = {};
		ins.s.clear();
		if (sceneNow >= 0) keepInto(sceneNow);
		dirty = true;
	}
#endif
	void soundInit() {
		keepText("INIT voice");
		for (int i = 0; i < P_COUNT; i++)
			if (initParam(i))
				set.v[i] = param(i).def;
		set.v[P_CUTOFF] = param(P_CUTOFF).max;
		set.v[P_RESO] = param(P_RESO).min;
		set.v[P_FENV] = param(P_FENV).min < 0.f ? 0.f : param(P_FENV).min;
		set.v[P_DRIVE] = 0.f;
		for (int i = P_SENDA; i <= P_SENDD; i++)
			set.v[i] = 0.f;
		ins.s.clear();
		for (int l = 0; l < kLanes; l++)
			for (int s = 0; s < kSteps; s++)
				for (int k = 0; k < LK_COUNT; k++)
					if (k != LK_GATE && k != LK_VEL && locks.has(l, s, k))
						locks.clear(l, s, k);
		dirty = true;
		const int left = mod.initModsOf(modTable(), [](const core::ModTarget& m) {
			char pre[8];
			return (m.ref >= 0 && m.ref < P_COUNT && initParam(m.ref)) || core::insertTargetOf(m.key, pre, sizeof(pre));
		});
		char msg[48];
		core::ModIn::initText(msg, sizeof(msg), "voice", left);
		guide.say("%s", msg);
	}
	void undoPress(bool redo) {
		if (!redo && genBar.cancel()) {  // (lot 0812C, gestes, E4) a GEN / MUTATE waiting: that one goes, nothing else
			guide.say("GEN / MUTATE cancelled");
			return;
		}
		char msg[64];
		capture(scratch);
		scratch.energy = undo.entry[(undo.first + undo.count + (redo ? 0 : undo.kLevels - 1)) % undo.kLevels].state.energy;  // the entry about to be swapped: REDO gives Energy too
		if (redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg))) {
			apply(scratch);
			mutBase.back(set.v);  // (lot2012 styles3) the next MUTATE starts from what those lines stood on
		}
		guide.say("%s", msg);
	}

	// --- the patterns (scene buttons) --------------------------------------------------------
	void recall(int s) {
		float e = set.v[P_ENERGY];
		for (int k = 0; k < P_COUNT; k++)
			set.v[k] = clampParam(k, scene[s].v[k]);
		set.v[P_ENERGY] = e;
		locks = scene[s].locks;  // (lot 0612)
		ins.s = sceneIns[s];
		rateLoan = scene[s].loan;
		sceneNow = s;
		xfKept = false;
		anchored = false;  // (lot 0812C, gestes) a pattern recalled: the next MUTATE anchors there
		dirty = true;
	}
	/// AUTO STORE: the pattern left keeps what was changed in it.
	void autoKeep() {
		core::tempLeave();  // (corrjeu) TEMP
		if (xfKept) {  // (lot1512 surface) the crossfader kept it already (what played before the slide)
			xfKept = false;
			return;
		}
		if (autoStore && sceneNow >= 0 && scene[sceneNow].used && edited()) {
			for (int k = 0; k < P_COUNT; k++)
				scene[sceneNow].v[k] = set.v[k];
			scene[sceneNow].locks = locks;  // (lot 0612)
			scene[sceneNow].loan = rateLoan;
			sceneIns[sceneNow] = ins.s;
		}
	}
	void blankScene(int s) {
		if (s < 0 || s >= kScenes || scene[s].used) return;
		keepText("New pattern");
		auto& sc = scene[s];
		keepInto(s);
		sc.used = true;
		std::snprintf(sc.name, sizeof(sc.name), "%s", session::sceneTag(s));
		for (int l = 0; l < kLanes; l++)
			sc.v[laneParam(l, LP_BITS)] = 0.f;
		sc.locks.clearAll();
	}
	void askScene(int s, bool now) {
		if (s < 0 || s >= kScenes)
			return;
		if (!scene[s].used) {
			guide.say(holdStores(s) ? "PATTERN %s empty: hold = store" : "PATTERN %s empty", session::sceneTag(s));
			return;
		}
		if (running && !now) {
			queued = s;
			guide.say("PATTERN %s %s: next bar", session::sceneTag(s), scene[s].name);  // (v10) 37 characters with HARDCORE before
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
	// --- (lot1512 surface) the rack crossfader (core/RackXfade.hpp, Session or the XL's
	// fader 8): the controls slide from what played to those of pattern B, the
	// switches at half way; ENERGY stays the hand's. TAKE: B's (Core launches it
	// on the bar; the pattern left keeps what played before the slide, AUTO
	// STORE), BACK: what played, DROP: what is there. Untouched: nothing runs.
	core::XfadeBlend<liane::P_COUNT> xf;
	bool xfKept = false;
	int64_t xfDropAt = -1;  // DROP: undo.serial then; -1 = TAKE (its launch comes)
	/// After a DROP, an edit of the hand makes what plays the pattern's own again.
	void xfSettle() {
		if (xfKept && xfDropAt >= 0 && xfDropAt != static_cast<int64_t>(undo.serial))
			xfKept = false;
	}
	void rackXfade(int p, float x) {
		if (!xf.active())
			xfSettle();
		xf.begin(set.v, liane::P_COUNT, p < 0 ? kScenes : p);
		const bool valid = p >= 0 && p < kScenes && scene[p].used;
		const float* to = valid ? scene[p].v : xf.from;
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		for (int k = 0; k < liane::P_COUNT; k++)
			if (k != liane::P_ENERGY)
				set.v[k] = liane::clampParam(k, core::XfadeBlend<liane::P_COUNT>::mix(xf.from[k], to[k], x, liane::stepped(k)));
		dirty = true;
	}
	void rackXfadeEnd(int how) {
		if (!xf.active())
			return;
		const int p = xf.pattern;
		xf.end();
		if (how == core::XF_BACK || p >= kScenes || !scene[p].used) {
			const float e = set.v[liane::P_ENERGY];
			for (int k = 0; k < liane::P_COUNT; k++)
				set.v[k] = xf.from[k];
			set.v[liane::P_ENERGY] = e;
		}
		else if (autoStore && sceneNow >= 0 && sceneNow != p && scene[sceneNow].used) {
			// TAKE, and DROP (what is heard stays): the pattern left keeps what played before the slide,
			// its locks and its insert too (the slide does not touch them).
			if (!xfKept) {
				for (int k = 0; k < liane::P_COUNT; k++)
					if (k != liane::P_ENERGY)
						scene[sceneNow].v[k] = xf.from[k];
				scene[sceneNow].locks = locks;
				scene[sceneNow].loan = rateLoan;
				sceneIns[sceneNow] = ins.s;
			}
			xfKept = true;
			xfDropAt = how == core::XF_DROP ? static_cast<int64_t>(undo.serial) : -1;
		}
		dirty = true;
	}
	void onTick(int64_t tick) {
		tickNow = tick;
		if (queued >= 0 && core::meter::isBarLine(tick))
			launch(queued);
		else if (core::meter::isBarLine(tick))
			chainBar(tick);
		{
			core::GenBar::Kind k;
			int a;
			if (genBar.land(tick, k, a))  // (lot 0812C, gestes, E4) after the pattern of the bar
				genBarLand(k, a);
		}
		if (running)
			runTick(tick);
	}
	bool parked = false;
	float transportGain = 1.f;
	void setRunning(bool run) {
		if (run != running) {
			sceneChain.start(sceneNow);
			chainOrigin = -1;
			if (!run) {
				lianes.reset();
				parked = true;
				for (auto& o : lane) o.gateLeft = 0;
				voice.gateLeft = 0;
				ins.flush(true);  // (lot 0612) Stop empties the insert's tail (core::Insert::flush, as every machine)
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
	/// (2026-12-01, core/SceneHold.hpp) Pattern `s` is stored (its controls), or a chain starts
	/// there. Edited = the pattern that plays (sceneNow, -1 none).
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
	void keepInto(int s) {
		liane::Scene& sc = scene[s];
		for (int k = 0; k < P_COUNT; k++)
			sc.v[k] = set.v[k];
		sc.locks = locks;  // (lot 0612)
		sc.loan = rateLoan;
		sceneIns[s] = ins.s;
	}
	void storeScene(int s) {
		keep("pattern %s stored", session::sceneTag(s));
#ifdef PUSHRACK_APP
		firstLive = false;
#endif
		liane::Scene& sc = scene[s];
		char name[9];
		if (sc.used && sc.name[0])
			std::snprintf(name, sizeof(name), "%s", sc.name);
		else if (sceneNow >= 0 && scene[sceneNow].used)
			std::snprintf(name, sizeof(name), "%s", scene[sceneNow].name);
		else
			std::snprintf(name, sizeof(name), "%s%s", genStyle >= 0 ? kGenNames[genStyle] : "LIANE", session::sceneTag(s));
		sc.used = true;
		std::snprintf(sc.name, sizeof(sc.name), "%s", name);
		keepInto(s);
		sceneNow = s;
		guide.say("PATTERN %s stored (%s)", session::sceneTag(s), sc.name);
	}
	void chainStart() {
		sceneChain.start(sceneNow);
		chainOrigin = running && core::meter::isBarLine(tickNow) ? tickNow : -1;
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
				sceneIns[s] = insBefore[s];  // (lot 0612)
				sceneNow = nowBefore[s];
			}
			sceneTurned[s] = sceneTaken[s] = true;
		}
		chainTurn(enc, delta, s);
	}
	/// Select + scene (and Session's): the pattern as stored, now (the edits dropped).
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
		sceneIns[to] = sceneIns[from];  // its insert, stored apart
		sceneChain.link[to] = sceneChain.link[from];
		guide.say("SCENE %s copied to %s", session::sceneTag(from), session::sceneTag(to));
	}
	void copyScene(int s) {
		if (s < 0 || s >= kScenes)
			return;
		keep("pattern copied to %s", session::sceneTag(s));
		if (sceneNow >= 0 && sceneNow != s && scene[sceneNow].used) {
			scene[s] = scene[sceneNow];
			for (int k = 0; k < P_COUNT; k++)
				scene[s].v[k] = set.v[k];
			sceneChain.link[s] = sceneChain.link[sceneNow];
		}
		else {
			scene[s].used = true;
			for (int k = 0; k < P_COUNT; k++)
				scene[s].v[k] = set.v[k];
			if (!scene[s].name[0])
				std::snprintf(scene[s].name, sizeof(scene[s].name), "LIANE%s", session::sceneTag(s));
		}
		scene[s].locks = locks;  // (lot 0612) what plays, as its controls
		scene[s].loan = rateLoan;
		sceneIns[s] = ins.s;
		guide.say("PATTERN %s: a copy", session::sceneTag(s));
	}
	uint32_t usedScenes() const {
		uint32_t m = 0;
		for (int i = 0; i < kScenes; i++)
			if (scene[i].used)
				m |= 1u << i;
		return m;
	}
	bool edited() const {
		if (sceneNow < 0 || !scene[sceneNow].used)
			return false;
		for (int k = 0; k < P_COUNT; k++)
			if (k != P_ENERGY && std::fabs(scene[sceneNow].v[k] - set.v[k]) > 1e-5f)
				return true;
		return scene[sceneNow].locks != locks || sceneIns[sceneNow] != ins.s;  // (lot 0612)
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
							sceneIns[j] = insBefore[j];  // (lot 0612)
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
				guide.say("%s %s PLAYING Shift=again", session::sceneTag(s), scene[s].name);  // (v10) 35 with HARDCORE before
			return;
		}
		askScene(s, shift);
	}

	// --- the lianes at a tick ----------------------------------------------------------------
	void runTick(int64_t tick) {
		Clock c;
		c.scale = scale;
		c.root = root;
		c.swing = swing;
		c.bpm = bpm;
		c.sampleRate = sampleRate;
		c.energy = energy();
		const float* v = playedNow();
		lianes.tick(tick, v, c, [&](const Fire& f) { hit(f, v); });
		if (core::meter::isBarLine(tick))  // (lot 0312) CUIVRE's chord, after the bar line's hits
			brass.bar(v, running && !notesOff, *scale, root);
	}
	/// (corr2 rythme, R1) Core's musical mute (Instrument::notesOff, set by the
	/// module): LIANE's own voice, CUIVRE and the GATE / PITCH jacks take no new
	/// note (the note playing ends as it would); its hits on the other machines go
	/// on (their notes: each machine's own mute rules them).
	bool notesOff = false;
	bool jackHeld[kLanes] = {};    // a hit while notesOff: its GATE jack stays low
	float jackVolts[kLanes] = {};  // the PITCH jack: the last note not held
	void hit(const Fire& f, const float* v) {
		LaneOut& o = lane[f.lane];
		jackHeld[f.lane] = notesOff;
		if (!notesOff)
			jackVolts[f.lane] = f.volts;
		o.low = o.gateLeft > 0;
		o.gateLeft = f.gateSamples;
		o.volts = f.volts;
		o.vel = f.vel;
		o.degree = f.degree;
		o.serial = static_cast<uint16_t>(o.serial == 0xFFFFu ? 1u : o.serial + 1u);
		o.order = ++hitCount;
		if (static_cast<int>(std::lround(v[laneParam(f.lane, LP_TARGET)])) == TG_OWN && !notesOff) {
			parked = false;
			voice.note(f.lane, f.volts, f.vel, f.gateSamples);
			// (lot 0612) the sends and the voice follow this note's liane and step locks
			ownLane = f.lane;
			voiceMask = 0;
			if (locks.any(f.lane, f.step))
				for (int k = 0; k < LK_COUNT; k++)
					if (k != LK_GATE && k != LK_VEL && locks.has(f.lane, f.step, k)) {
						voiceMask |= 1u << k;
						voiceLock[k] = locks.val[f.lane][f.step][k];
					}
			glideStart(f);  // (lot 0812F, glisse) its locks slide, or not
		}
		if (!notesOff)
			brass.hit(f.degree, (static_cast<int>(std::lround(v[laneParam(f.lane, LP_MODE)])) == MD_SCALE || static_cast<int>(std::lround(v[laneParam(f.lane, LP_MODE)])) == MD_MUSE) && !f.roll,
		          core::meter::isBarLine(tickNow));
		if (firedCount < static_cast<int>(sizeof(fired) / sizeof(fired[0])))
			fired[firedCount++] = f;
	}
	// --- (lot 0812F, glisse, G2) the locks that slide -----------------------------------------
	/// A lock that never slides: a switch, a number, the insert's (its own unit).
	static bool glideJumps(int k, int lane) {
		if (k == LK_GATE || k == LK_VEL || lockIsInsert(k))
			return true;
		const int id = lockParam(k, lane);
		return id < 0 || stepped(id);
	}
	/// The OWN voice struck by `f`: when its step slides, its locks go to
	/// those of the next step of its liane that is on, over the steps between.
	void glideStart(const Fire& f) {
		voiceGlide.stop();
		if (f.roll || !locks.glides(f.lane, f.step) || f.nextGap <= 0 || !(f.span > 0.f))
			return;
		const int s2 = f.nextStep;
		glideFromMask = glideToMask = 0;
		for (int k = 0; k < LK_COUNT; k++) {
			if (glideJumps(k, f.lane))
				continue;
			if (locks.has(f.lane, f.step, k)) {
				glideFromMask |= 1u << k;
				glideFrom[k] = locks.val[f.lane][f.step][k];
			}
			if (locks.has(f.lane, s2, k)) {
				glideToMask |= 1u << k;
				glideTo[k] = locks.val[f.lane][s2][k];
			}
		}
		if (!(glideFromMask | glideToMask))
			return;
		voiceGlide.start(static_cast<double>(f.span) * f.nextGap);
		glideTick = 0;
		glideApply();
	}
	/// The locks of the note where the slide is: from its own (or the
	/// control's) to the next step's (or the control's), in the controls' units.
	void glideApply() {
		const float ph = voiceGlide.phase();
		const int lane = ownLane < 0 ? 0 : ownLane;
		const uint32_t both = glideFromMask | glideToMask;
		for (int k = 0; k < LK_COUNT; k++) {
			if (!((both >> k) & 1))
				continue;
			const int id = lockParam(k, lane);
			const bool to = (glideToMask >> k) & 1;
			if (!to && ph >= 1.f) {
				voiceMask &= ~(1u << k);  // at the end: the control's own value again
				continue;
			}
			const float base = set.v[id];
			voiceLock[k] = core::lockSlideAt((glideFromMask >> k) & 1 ? StepLocks::play(id, base, glideFrom[k]) : base, to ? StepLocks::play(id, base, glideTo[k]) : base, ph);
			voiceMask |= 1u << k;
		}
	}
	/// (lot1512 surface) Step held + Accent: its accent, as on every machine
	/// (a VEL lock at 100 %, or that lock off). Nothing held: nothing.
	void accentToggle() {
		if (heldLane < 0 || heldStep < 0)
			return;
		heldTurned = true;
		keepText("accent of a step");
		const bool on = !(locks.has(heldLane, heldStep, LK_VEL) && locks.get(heldLane, heldStep, LK_VEL, set.v[laneParam(heldLane, LP_VEL)]) >= 0.99f);
		if (on)
			locks.set(heldLane, heldStep, LK_VEL, core::nativeStore(set.v[laneParam(heldLane, LP_VEL)], 1.f, 0.f, 1.f));
		else
			locks.clear(heldLane, heldStep, LK_VEL);
		guide.say("L%d S%d: ACCENT %s", heldLane + 1, heldStep + 1, on ? "on" : "off");
	}
	/// Step held + Shift + Accent (lot1512 surface; Accent alone before): its
	/// locks slide (or not) to the next step's.
	void glideToggle() {
		if (heldLane < 0 || heldStep < 0)
			return;
		heldTurned = true;
		keepText("slide of a step");
		const bool on = !locks.glides(heldLane, heldStep);
		locks.setGlide(heldLane, heldStep, on);
		guide.say("L%d S%d: SLIDE LOCK %s", heldLane + 1, heldStep + 1, on ? "ON" : "off");
	}

	/// One sample of the voice (volts); the lianes' gates run down. `voiceOn`: the module's switch.
	float process(bool voiceOn) {
		giveDoseBack();  // (lot 0712) a sample without finish() (a tool): the hand's MIX first
		if (voiceGlide.on) {  // (lot 0812F, glisse) the locks that slide
			voiceGlide.advance(1.0);
			if (++glideTick >= 16) {
				glideTick = 0;
				glideApply();
			}
		}
		// (lot 0612) The locks of the OWN voice's note over the controls, then MOD over them.
		const Settings* base = &set;
		if (voiceMask & ~kInsLockMask) {
			locked = set;
			for (int k = 0; k < LK_COUNT; k++)
				if (((voiceMask >> k) & 1) && !lockIsInsert(k)) {
					int id = lockParam(k, ownLane < 0 ? 0 : ownLane);
					locked.v[id] = clampParam(id, StepLocks::play(id, set.v[id], voiceLock[k]));
				}
			base = &locked;
		}
		const bool modOn = mod.any();
		// (lot 0712) The insert's MIX and its main settings as the hand set them,
		// the note's locks over them (as RACINE: before MOD), only when something
		// may move them; nothing routed, nothing locked: the insert untouched.
		const bool insLocked = (voiceMask & kInsLockMask) && ins.s.fx != core::IFX_NONE;
		if (modOn || insLocked)
			insertValues(insLocked);
		if (modOn) {
			std::memcpy(modVals, base->v, sizeof(base->v));
			const core::ModTable& t = modTable();
			mod.apply(t, modVals);
			for (int k = 0; k < core::kModRoutes; k++)
				if (mod.routeRef[k] >= 0 && mod.routeRef[k] < P_COUNT && stepped(mod.routeRef[k]))
					modVals[mod.routeRef[k]] = mod.routeModded[k] = std::round(modVals[mod.routeRef[k]]);
			std::memcpy(played.v, modVals, sizeof(played.v));
			playedFresh = true;
		}
		else {
			playedFresh = false;
			for (int k = 0; k < core::kModRoutes; k++)
				mod.routeRef[k] = -1;
		}
		if (modOn || insLocked) {  // the insert plays them for this sample (core::Insert::play; MIX lent)
			doseSet = ins.s.mix;
			doseLent = true;
			const float d = modVals[kDoseRef];
			ins.s.mix = !(d > 0.f) ? 0.f : (d > 1.f ? 1.f : d);
			core::insertModPlay(ins, modVals, kInsRefBase);
		}
		const float* v = mod.any() ? played.v : base->v;
		sendsOf(v);
		bool vco1 = false, vco2 = false;
		for (int l = 0; l < kLanes; l++)
			if (aimsAt(v, l, TG_OWN) && !(v[laneParam(l, LP_MUTE)] > 0.5f))
				(l & 1 ? vco2 : vco1) = true;
		voice.playedBy(vco1, vco2);
		float y = 0.f;
		if (!engineFrozen && voiceOn && !voice.asleep()) {
			voice.penvOct = mod.penvSemisNow() / 12.f;  // (lot1512 sounddesign) MOD:PITCH
			voice.alive = drawLaw >= kDrawLawPro;  // (lot 27)
			y = voice.process(v);
		}
		else if (engineFrozen || !voiceOn)
			voice.gateLeft = 0;
		// (lot 0312) CUIVRE: off, nothing computed and brassL / brassR stay 0.
		brassL = brassR = 0.f;
		const bool brassOn = v[P_BRASS] > 0.5f && running && !engineFrozen && voiceOn && !notesOff;
		if (brassOn || brass.awake)
			brass.process(v, brassOn, mod.pressNow, *scale, root, brassL, brassR);
		transportGain = parked ? std::fmax(0.f, transportGain - 50.f / sampleRate) : std::fmin(1.f, transportGain + 50.f / sampleRate);
		return y * transportGain;
	}
	/// (lot 0612) The four sends as they play: the machine's (a lock of the note
	/// in it) x the dose of the liane the voice plays. All doses at 100 % and no
	/// lock: the machine's exactly (the sends of before, to the sample);
	/// otherwise glided over 5 ms (the voice changes liane at each note).
	void sendsOf(const float* v) {
		bool want = (voiceMask & 0xF) != 0;
		float dose[4] = {1.f, 1.f, 1.f, 1.f};
		if (ownLane >= 0)
			for (int b = 0; b < 4; b++) {
				dose[b] = v[laneSendParam(ownLane, b)];
				want = want || dose[b] != 1.f;
			}
		if (!want && !sendGliding) {  // the machine's sends, as before
			for (int b = 0; b < 4; b++)
				send[b] = sendNow[b] = v[P_SENDA + b];
			return;
		}
		// Away from them (or coming back): glided, until they are the machine's again exactly.
		bool there = true;
		for (int b = 0; b < 4; b++) {
			const float tgt = v[P_SENDA + b] * dose[b];
			sendNow[b] += (tgt - sendNow[b]) * sendCoef;
			if (std::fabs(tgt - sendNow[b]) < 1e-6f)
				sendNow[b] = tgt;
			else
				there = false;
			send[b] = sendNow[b];
		}
		sendGliding = want || !there;
	}
	/// (lot 0612) The end of the sample, after process(): the voice and CUIVRE
	/// through the insert: PRE before the sends (sendL / sendR: what Core's
	/// buses take), POST after them (outL / outR: the out). No effect: the
	/// sound of before, to the sample (pre() and post() return at once).
	void finish(float y) {
		float l = y + brassL, r = y + brassR;
		ins.pre(l, r);
		sendL = l;
		sendR = r;
		ins.post(l, r);
		outL = l;
		outR = r;
		giveDoseBack();  // (lot 0712) the MIX MOD or a lock played: the hand's again
	}
	core::DuckUnder duck;  // (corrlis)
	/// (corrlis) After finish(): the out and the sends under the kick (`sc`: the side-chain bus).
	void duckOut(const float* v, float sc) {
		if (!(v[P_DUCK] > 0.001f))
			return;
		duck.follow(sc, v[P_DUCKREL], sampleRate);
		const float g = duck.gain(v[P_DUCK]);
		outL *= g;
		outR *= g;
		sendL *= g;
		sendR *= g;
	}
	/// (lot 0712) The insert's MIX and the places of its effect into modVals
	/// (the hand's), then, `withLocks`, the locks of the OWN voice's note.
	void insertValues(bool withLocks) {
		modVals[kDoseRef] = ins.s.mix;
		int places[core::kInsertMain];
		const int n = core::insertModPlaces(ins.s, places);
		for (int i = 0; i < n; i++)
			modVals[kInsRefBase + places[i]] = core::insertModValue(ins.s, places[i]);
		if (!withLocks)
			return;
		if ((voiceMask >> LK_INSMIX) & 1u)
			modVals[kDoseRef] = core::insertStep(ins.s, -1, voiceLock[LK_INSMIX]);
		for (int m = 0; m < core::kInsertMain; m++) {
			const int k = insLockKind(m);
			int place;
			float v;
			if (((voiceMask >> k) & 1u) && insLockValue(m, voiceLock[k], place, v))
				modVals[kInsRefBase + place] = v;
		}
	}
	/// (lot 0712) A lock of encoder 4-8 (`m`) of INSERT, `norm` 0..1, as the
	/// effect chosen plays it: its place and its value; false when the effect
	/// has nothing there (as RACINE's insLockPlace).
	bool insLockValue(int m, float norm, int& place, float& v) const {
		norm = core::insertStep(ins.s, m, norm);
		const int fx = ins.s.fx;
		const int k = m >= 0 && m < core::kInsertMain ? core::insertSpec(fx).main[m] : -1;
		place = core::insertModPlace(fx, k);
		if (place < 0)
			return false;
		float lo, hi;
		bool st;
		core::insertModRange(ins.s, fx, k, lo, hi, st);  // (lot2012 restes) the insert's scale
		v = lo + (hi - lo) * norm;
		if (st)
			v = std::round(v);
		return true;
	}
	void giveDoseBack() {
		if (doseLent) {
			ins.s.mix = doseSet;
			doseLent = false;
		}
	}
	/// (lot 0712) The value of a target that is no control: the insert's MIX or
	/// a main setting of an effect (as the hand set it).
	float extraValue(int ref) const {
		if (ref == kDoseRef)
			return doseLent ? doseSet : ins.s.mix;
		return insRef(ref) ? core::insertModValue(ins.s, ref - kInsRefBase) : 0.f;
	}
	/// After the sample: CV OUT 1-2.
	void cvOutputs() {
		if (mod.a.source[0] == core::CVS_OFF && mod.a.source[1] == core::CVS_OFF) {
			cvOut[0] = cvOut[1] = mod.outVolts[0] = mod.outVolts[1] = 0.f;
			return;
		}
		cvFrame.lfo = mod.lfoNow;
		cvFrame.energy = energy();
		cvFrame.morph = 0.f;
		for (int l = 0; l < kLanes; l++) {
			cvFrame.natural[NAT_P1 + l] = lane[l].volts;
			cvFrame.natural[NAT_G1 + l] = lane[l].gate() ? 1.f : 0.f;
		}
		cvFrame.natural[NAT_ENV] = voice.aenv.level;
		const core::ModTable& t = modTable();
		for (int o = 0; o < core::kCvOuts; o++)
			cvOut[o] = mod.outVolts[o] = mod.cvVolts(o, t, cvFrame, [&](int ref) {
				float v;  // (corrmod, M14) as it plays: with MOD on it
				if (mod.modulated(t, ref, v))
					return v;
				return ref >= 0 && ref < P_COUNT ? set.v[ref] : extraValue(ref);
			});
	}
	/// The end of a sample (after the module read the lianes' jacks and links):
	/// the gates run down, the one sample low of a new hit is over.
	void advance(float dt) {
		for (LaneOut& o : lane) {
			o.low = false;
			if (o.gateLeft > 0)
				o.gateLeft--;
		}
#ifdef PUSHRACK_APP
		if (hearLeft > 0)
			hearLeft--;
#endif
		guide.advance(dt);
		undo.advance(dt);
		lianes.advance(dt);
		if (heldLane >= 0)
			heldTime += dt;  // (lot 0612)
		for (int s = 0; s < kScenes; s++) {
			if (!sceneDown[s] || sceneStored[s] || sceneTaken[s] || sceneFull[s])
				continue;
			sceneHeld[s] += dt;
			if (sceneHeld[s] >= core::kSceneStoreSeconds) {
				if (!holdStores(s)) {
					sceneFull[s] = true;
					holdScene(s);  // says it
					continue;
				}
				sceneStored[s] = true;
				sceneBefore[s] = scene[s];
				insBefore[s] = sceneIns[s];  // (lot 0612)
				nowBefore[s] = sceneNow;
				storeScene(s);
			}
		}
	}

	// --- GEN and MUTATE ------------------------------------------------------------------------
	liane::GenRateLoan rateLoan;  // (v6) HI-TECH's 1/32, given back by the next GEN; the pattern's that plays (Scene::loan)
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet)
	int libertyTurns = 0;    // (ergo) detents of the page's LIBERTE, taken by the Instrument after the event
	// Session GEN writes the target directly. A filled pattern keeps its own
	// routing, locks and insert. A new pattern starts from the live controls.
	bool genInto(int s, uint32_t seed, int style) {
		if (s < 0 || s >= kScenes || s == sceneNow)
			return false;
		const int st = style >= 0 && style < GS_COUNT ? style : clampi(genStyle, 0, GS_COUNT - 1);
		keep("GEN %s", session::sceneTag(s));
		auto& dst = scene[s];
		if (!dst.used) {
			for (int k = 0; k < P_COUNT; ++k)
				dst.v[k] = set.v[k];
			dst.locks = locks;
			sceneIns[s] = ins.s;
			dst.loan = rateLoan;
		}
		const uint32_t draw = (seed ? seed : genSeed) * 1664525u + 1013904223u;
		genAll(st, draw, dst.v, &dst.loan);
		dst.used = true;
		std::snprintf(dst.name, sizeof(dst.name), "%.5s%.3s", kGenNames[st], session::sceneTag(s));
		guide.say("GEN %s into %s", kGenNames[st], session::sceneTag(s));
		return true;
	}
	/// (lot 27) The law of GEN's draws ("drawLaw" in the patch, absent = 1: a patch of before draws,
	/// and its voice strikes, as they did); a new LIANE: the last one (Liane.cpp).
	int drawLaw = kDrawLaw1;
	core::genfresh::Recent genRecent;  // the rhythms of the last draws
	/// The OWN voice as a new LIANE has it: nobody chose a sound.
	bool voiceUntouched(const float* v) const {
		for (int k = P_WAVE; k <= P_DTYPE; k++)
			if (std::fabs(v[k] - liane::param(k).def) > 1e-4f)
				return false;
		for (int k = P_REL; k < P_COUNT; k++)  // (29/12)
			if (std::fabs(v[k] - liane::param(k).def) > 1e-4f)
				return false;
		return v[P_FMODEL] < 0.5f && !(v[P_BRASS] > 0.5f) && v[P_SUSTAIN] > 0.999f;
	}
	/// What this GEN draws: Target; on an empty LIANE whose voice nobody touched, the sound too
	/// (BRUME and ROSEE do so): every first GEN played the same saw.
	int genWhat(const float* v) const {
		const int what = clampi(static_cast<int>(std::lround(set.v[P_GENWHAT])), 0, GW_COUNT - 1);
		if (drawLaw < kDrawLawPro || what != GW_LINES || !voiceUntouched(v))
			return what;
		bool empty = true, own = false;
		for (int l = 0; l < kLanes; l++) {
			empty = empty && !(static_cast<int>(std::lround(v[laneParam(l, LP_BITS)])) & 0xFF);
			own = own || aimsAt(v, l, TG_OWN);
		}
		return empty && own ? static_cast<int>(GW_ALL) : what;
	}
	/// (lot 2512, machines) What Target says: the lines (and their LINK), the sound of OWN, both.
	void genAll(int st, uint32_t draw, float* v, GenRateLoan* loan) {
		const int what = genWhat(v);
		if (what != GW_SOUND) {
			auto lines = [&](uint32_t seed) {
				genLianes(st, seed, v, loan, scale, drawLaw);  // (lot 0812, A8) the degrees of the scale that plays
				libertyLianes(seed, core::libertyDose(genLiberty, st == GS_FREE), v);  // (lot 1212 styles) LIBERTE
				liane::genLinks(st, seed, v);
			};
			if (drawLaw < kDrawLawPro)
				lines(draw);
			else {  // (lot 27) never the rhythm of one of the last four
				const liane::GenRateLoan lent = loan ? *loan : liane::GenRateLoan();
				float was[P_COUNT];
				std::copy(v, v + P_COUNT, was);
				draw = genRecent.draw(
				    draw,
				    [&](uint32_t seed) {
					    std::copy(was, was + P_COUNT, v);
					    if (loan)
						    *loan = lent;
					    lines(seed);
				    },
				    [&](int i) { return liane::lineKind(v, i); });
			}
		}
		if (what != GW_LINES)
			liane::genVoice(st, draw, v, drawLaw);
		liane::Brass::gen(st, draw, v);  // (lot 0312) CUIVRE dosed in the style, when it is on
		if (what != GW_LINES)  // the filter is the sound's: LINES leaves it
			liane::genFilterModel(st, draw, v);  // (corrfiltres, M1)
		if (what != GW_LINES && drawLaw >= kDrawLawPro) {  // (lot 27) the new sound at the level of a new LIANE's
			float volts[2], peak = 0.f;
			bool plays[2];
			voiceNotes(v, volts, plays);
			liane::Settings plain;
			const float target = probe.loudness(plain.v, volts, plays, peak), is = probe.loudness(v, volts, plays, peak);
			v[P_TRIM] = Probe::trimFor(target, is, peak);
		}
	}
	Probe probe;  // (lot 27) how loud a sound is, before it plays
	/// The notes the OWN voice plays in `v`: the middle of the lines of each VCO.
	void voiceNotes(const float* v, float* volts, bool* plays) const {
		Clock c;
		c.scale = scale;
		c.root = root;
		int n[2] = {};
		volts[0] = volts[1] = 0.f;
		for (int l = 0; l < kLanes; l++) {
			if (!aimsAt(v, l, TG_OWN) || v[laneParam(l, LP_MUTE)] > 0.5f)
				continue;
			const int bits = static_cast<int>(std::lround(v[laneParam(l, LP_BITS)]));
			for (int s = 0; s < kSteps; s++)
				if ((bits >> s) & 1) {
					int degree = 0;
					volts[l & 1] += Lianes::pitchOf(v, l, static_cast<int>(std::lround(v[stepParam(l, s)])), c, degree);
					n[l & 1]++;
				}
		}
		for (int o = 0; o < 2; o++) {
			plays[o] = n[o] > 0;
			volts[o] = n[o] ? volts[o] / static_cast<float>(n[o]) : 0.f;
		}
		if (!plays[0] && !plays[1])
			plays[0] = true, volts[0] = -1.f + static_cast<float>(root) / 12.f;
	}
	void genPress(int st) {
		if (st < 0 || st >= GS_COUNT)
			return;
		genStyle = st;
		genSeed = genSeed * 1664525u + 1013904223u;
		keep("GEN lianes");
		const bool sound = genWhat(set.v) != clampi(static_cast<int>(std::lround(set.v[P_GENWHAT])), 0, GW_COUNT - 1);
		genAll(st, genSeed, set.v, &rateLoan);
		dirty = true;
		anchorTake();  // (lot 0812C, gestes, E3) the GEN is the anchor
		if (sound)  // (lot 27)
			guide.say("GEN %.8s + its sound%s", kGenNames[st], running ? "" : ": Play");
		else if (running)
			guide.say("GEN %.13s  hold empty=keep", kGenNames[st]);
		else  // (corrjeu, 24/12) nothing sounds before the clock runs
			guide.say("GEN %.13s  stopped: Play", kGenNames[st]);
	}
	void mutatePress() {
		genSeed = genSeed * 1664525u + 1013904223u;
		keep("MUTATE");
		if (!anchored)
			anchorTake();  // (lot 0812C, gestes, E3) what played before the first MUTATE
		// (lot2012 styles3) From the last GEN (or what played before the first MUTATE) and
		// what the hand wrote since, no longer from the last MUTATE.
		mutBase.start(set.v);
		const int what = clampi(static_cast<int>(std::lround(set.v[P_GENWHAT])), 0, GW_COUNT - 1);  // (lot 2512, machines)
		if (what != GW_SOUND) {
			mutateLianes(genSeed, 0.5f, set.v);
			liane::mutateLinks(genStyle, genSeed, 0.5f, set.v);
		}
		float volts[2], peak = 0.f, before = 0.f;
		bool plays[2];
		const bool keepLoud = what != GW_LINES && drawLaw >= kDrawLawPro;  // (lot 27)
		if (keepLoud) {
			voiceNotes(set.v, volts, plays);
			before = probe.loudness(set.v, volts, plays, peak);
		}
		if (what != GW_LINES)
			liane::mutateVoice(genSeed, 0.5f, set.v);
		liane::Brass::mutate(genSeed, set.v);
		if (what != GW_LINES)
			liane::mutateFilterModel(genStyle, genSeed, 0.5f, set.v);  // (corrfiltres, M1)
		if (keepLoud) {
			const float is = probe.loudness(set.v, volts, plays, peak);
			set.v[P_TRIM] = Probe::trimFor(before + set.v[P_TRIM], is, peak);
		}
		mutBase.done(set.v);
		dirty = true;
		guide.say("MUTATE  Delete+New=back");
	}
	// (lot 0812C, gestes, E3) Delete + New = back to the anchor (the last GEN, or
	// what played before the first MUTATE), as every machine; it was an Undo.
	// ENERGY stays the hand's. A pattern recalled is a new start (no anchor).
	float anchorV[P_COUNT] = {};
	bool anchored = false;
	MutBase mutBase;  // (lot2012 styles3) what MUTATE starts from (Engine.hpp)
	void anchorTake() {
		mutBase.take(set.v);
		for (int k = 0; k < P_COUNT; k++)
			anchorV[k] = set.v[k];
		anchored = true;
	}
	void anchorPress() {
		genBar.cancel();
		if (!anchored) {
			guide.say("ANCHOR: none (GEN makes one)");
			return;
		}
		keep("back to the anchor");
		float e = set.v[P_ENERGY];
		for (int k = 0; k < P_COUNT; k++)
			set.v[k] = clampParam(k, anchorV[k]);
		set.v[P_ENERGY] = e;
		mutBase.take(set.v);
		dirty = true;
		guide.say("LIANE: back to the anchor");
	}
	// (lot 0812C, gestes, E4) New's GEN and MUTATE on the next bar line while
	// the clock runs (stopped: at once), as every machine; New blinks meanwhile.
	core::GenBar genBar;
	void genAsk(int st) {
		if (genBar.ask(core::GenBar::GEN, st, running))
			guide.say("GEN %s on the bar", kGenNames[st < 0 || st >= GS_COUNT ? 0 : st]);
		else
			genPress(st);
	}
	void mutateAsk() {
		if (genBar.ask(core::GenBar::MUTATE, -1, running))
			guide.say("MUTATE on the bar  Undo=cancel");
		else
			mutatePress();
	}
	void genBarLand(core::GenBar::Kind k, int a) {
		if (k == core::GenBar::GEN)
			genPress(a);
		else if (k == core::GenBar::MUTATE)
			mutatePress();
	}

	// --- the pads ------------------------------------------------------------------------------
	static constexpr int kTargetRow = 2, kDivRow0 = 0, kDivRow1 = 1, kChooseRow = 3, kLaneRow0 = 4;
	static int laneOfRow(int row) { return row >= kLaneRow0 ? (push::kPadRows - 1 - row) : -1; }
	void padDown(int row, int col) {
		if (newHeld && (row == 0 || (row == 2 && genPager.styleAtRow3(col, GS_COUNT) >= 0))) {  // (lot 1212 styles) row 3: the page after
			newUsed = true;
			int st = row == 2 ? genPager.styleAtRow3(col, GS_COUNT) : genPager.styleAt(col, GS_COUNT);
			if (st >= 0)
				genAsk(st);  // (lot 0812C, gestes, E4) on the bar
			return;
		}
		if (newHeld)
			newUsed = true;  // (uifin) New held + another pad: the pad's gesture, no MUTATE at New's release (as SEVE)
		if (cvPage() && row == core::kModPadRow) {
			modPadDown(col);
			return;
		}
		int l = laneOfRow(row);
		if (l >= 0) {
			sel = l;
			if (duplicateHeld) {  // (uifin) Duplicate + step + step = copy: its note, its locks, its slide
				if (dupStep < 0) {
					dupLane = l;
					dupStep = col;
					guide.say("COPY L%d S%d: tap where it goes", l + 1, col + 1);
				}
				else if (l != dupLane || col != dupStep) {
					copyStep(dupLane, dupStep, l, col);
				}
				return;
			}
			if (shift) {
				keepText("length");
				setValue(laneParam(l, LP_LEN), static_cast<float>(col + 1));
				guide.say("LIANE %d: LENGTH %d", l + 1, col + 1);
				return;
			}
			// (lot 0612, as RACINE) held: an encoder locks this step. A step off
			// comes on at once; a step on goes off at the release (a short tap,
			// no encoder turned).
			heldLane = l;
			heldStep = col;
			heldTime = 0.f;
			heldTurned = false;
			heldWasOn = set.bit(l, col);
			heldDelete = deleteHeld;
			char nt[12];
			noteText(l, col, nt, sizeof(nt));
			if (deleteHeld) {  // (lot 0812C, gestes, E7) Delete + step = cleared at the release (+ encoder = that lock off)
				guide.say("L%d S%d: up=clear  enc=lock off", l + 1, col + 1);
				return;
			}
			if (heldWasOn) {
				// (lot 0812C, gestes, E5) an encoder locks only on a page of Device
				guide.say(devPage > 0 ? "L%d S%d %s  hold+enc=lock" : "L%d S%d %s  Device+enc=lock", l + 1, col + 1, nt);
				return;
			}
			keepText("step on / off");
			setValue(laneParam(l, LP_BITS), static_cast<float>(set.lane(l, LP_BITS) | (1 << col)));
			guide.say("LIANE %d step %d ON  %s", l + 1, col + 1, nt);
			return;
		}
		if (row == kChooseRow) {
			if (col < kLanes) {
				sel = col;
				guide.say("LIANE %d: /%d > %s", sel + 1, set.lane(sel, LP_DIV), kTargetNames[clampi(set.lane(sel, LP_TARGET), 0, TG_COUNT - 1)]);
			}
			else {
				int m = col - kLanes;
				keepText("mute");
				setValue(laneParam(m, LP_MUTE), set.lane(m, LP_MUTE) ? 0.f : 1.f);
				guide.say("LIANE %d %s", m + 1, set.lane(m, LP_MUTE) ? "MUTED" : "on");
			}
			return;
		}
		if (row == kTargetRow) {
			int t = shift ? TG_CV : col;
			keepText("target");
			setValue(laneParam(sel, LP_TARGET), static_cast<float>(t));
			if (!present[t])
				guide.say("L%d>%s: not in rack", sel + 1, kTargetNames[t]);
			else if (refused[t])
				guide.say("L%d>%.13s: taken by another", sel + 1, kTargetNames[t]);
			else if (targetHasLane(t))
				guide.say("L%d>%.9s %d (Lane: SEQ 2/3)", sel + 1, kTargetNames[t], set.lane(sel, LP_LANE));
			else
				guide.say("LIANE %d > %s", sel + 1, kTargetNames[t]);
			return;
		}
		// rows 1-2: DIV 1..16 (Shift: SHIFT 0..15).
		int n = (row == kDivRow1 ? 8 : 0) + col + 1;
		if (shift) {
			keepText("shift");
			setValue(laneParam(sel, LP_SHIFT), static_cast<float>(n - 1));
			guide.say("LIANE %d: SHIFT %d", sel + 1, n - 1);
		}
		else {
			keepText("division");
			setValue(laneParam(sel, LP_DIV), static_cast<float>(n));
			guide.say("LIANE %d: every %d  (%s)", sel + 1, n, divFeel(n));
		}
	}
	static const char* divFeel(int n) {
		static const char* const f[17] = {"", "the pulse", "eighths", "dotted 8th", "quarters", "5 against 4", "dotted 4th", "7 against 4",
		                                  "halves", "9", "10", "11", "dotted half", "13", "14", "15", "a bar"};
		return f[clampi(n, 0, 16)];
	}
	void padUp(int row, int col) {
		int l = laneOfRow(row);
		if (l < 0 || l != heldLane || col != heldStep)
			return;
		if (heldDelete) {  // (lot 0812C, gestes, E7) Delete + step: off, its locks gone
			if (!heldTurned) {
				keepText("step cleared");
				setValue(laneParam(l, LP_BITS), static_cast<float>(set.lane(l, LP_BITS) & ~(1 << col)));
				locks.mask[l][col] = 0;
				for (int k = 0; k < LK_COUNT; k++)
					locks.val[l][col][k] = 0.f;
				locks.setGlide(l, col, false);  // (lot 0812F)
				guide.say("LIANE %d step %d cleared", l + 1, col + 1);
			}
			heldLane = heldStep = -1;
			heldDelete = false;
			return;
		}
		if (heldWasOn && !heldTurned && heldTime < kHoldSeconds) {  // (lot 0612) a tap on a step on: off
			keepText("step on / off");
			setValue(laneParam(l, LP_BITS), static_cast<float>(set.lane(l, LP_BITS) & ~(1 << col)));
			char nt[12];
			noteText(l, col, nt, sizeof(nt));
			guide.say("LIANE %d step %d off  %s", l + 1, col + 1, nt);
		}
		heldLane = heldStep = -1;
	}
	/// (lot 0612) Step `s` of liane `l` as it reads: "+2 B" (SCALE), "1/4", "root".
	void noteText(int l, int s, char* out, size_t size) const {
		stepNoteText(set.v, l, set.step(stepParam(l, s)), *scale, root, out, size);
	}
	/// (lot 0612) The step held: encoder `id` locks it (or, Delete held, unlocks).
	/// False: not a lock of that step (the encoder turns as always).
	bool lockTurn(int id, int delta, bool fine) {
		if (heldLane < 0 || heldStep < 0)
			return false;
		heldTurned = true;
		const int k = lockKindOf(id, heldLane);
		if (k < 0)
			return false;
		const int l = heldLane, st = heldStep;
		if (deleteHeld) {
			if (locks.has(l, st, k)) {
				keep("lock off step %d", st + 1);
				locks.clear(l, st, k);
				guide.say("L%d S%d: %s unlocked", l + 1, st + 1, param(id).shortName);
			}
			return true;
		}
		keepGesture(700 + k, "lock of a step");
		const ParamDef& d = param(id);
		float v = locks.get(l, st, k, set.v[id]);
		v += (d.max - d.min) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		v = clampParam(id, v);
		const int target = lockParam(k, l);
		locks.set(l, st, k, core::nativeStore(set.v[target], v, param(target).min, param(target).max, stepped(target)));
		char buf[16];
		valueText(id, v, buf, sizeof(buf));
		guide.say("L%d S%d: %s %s", l + 1, st + 1, d.shortName, buf);
		return true;
	}
	// --- (lot 0612) the insert's pages -------------------------------------------------------
	bool insPage() const { return devPage == DP_INSERT || devPage == DP_INSERT2; }
	int insSub() const { return devPage == DP_INSERT2 ? 1 : 0; }
	/// An encoder of FX 2/3 INSERT or 3/3 INSERT 2 (RACINE's gesture).
	void insertEncoder(int i, int delta, bool fine) {
		const int sub = insSub();
		if (!ins.turns(sub, i))
			return;
		keepGesture(600 + 8 * sub + i, ins.nameOf(sub, i));
		uint8_t was = ins.s.fx;
		ins.turn(sub, i, delta, fine);
		if (ins.s.fx != was) {
			char msg[48];
			ins.sayText(msg, sizeof(msg));
			guide.say("%s", msg);
		}
	}
	/// (lot 0712) Encoder 2 (MIX) or 4-8 of FX 2/3 INSERT: what learns (a
	/// MOD jack, MOD held, LIVE) takes that setting as its target; a step held
	/// = that step's lock (Delete too = off), as RACINE. False: it turns. Slot
	/// B on the page (Shift + encoder 3): its own encoders, as before.
	int insRefAt(int i) const {
		if (ins.s.edit || ins.s.fx == core::IFX_NONE)
			return -1;
		const int m = i - 3;
		if (i == 1)
			return kDoseRef;
		const int place = m >= 0 && m < core::kInsertMain ? core::insertModPlace(ins.s.fx, core::insertSpec(ins.s.fx).main[m]) : -1;
		return place < 0 ? -1 : kInsRefBase + place;
	}
	/// (corrmod) The entry of the table under encoder `enc`, -1 = none; the insert's, read and set.
	int modRef(int enc) const {
		if (enc < 0 || enc >= push::kEncoders || cvPage() || heldLane >= 0)
			return -1;
		return devPage == DP_INSERT ? insRefAt(enc) : devPage == DP_INSERT2 ? -1 : encoderParam(enc);
	}
	bool refGet(int ref, float& v) const {
		if (ref == kDoseRef && ins.s.fx != core::IFX_NONE) {
			v = ins.s.mix;
			return true;
		}
		return insRef(ref) && core::insertRefGet(ins.s, ref - kInsRefBase, v);
	}
	void refSet(int ref, float v) {
		if (ref == kDoseRef)
			ins.s.mix = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		else if (insRef(ref))
			core::insertRefSet(ins.s, ref - kInsRefBase, v);
	}
	bool insExtraEncoder(int i, int delta, bool fine) {
		if (ins.s.edit || ins.s.fx == core::IFX_NONE)
			return false;
		const int m = i - 3;
		const int ref = insRefAt(i);
		if (ref < 0)
			return false;
		const core::ModTable& t = modTable();
		if (mod.learning >= 0 && mod.learnWants(t, ref)) {
			if (!mod.gesture())
				keepText("MOD jack");
			else if (mod.gestureKeep())
				keepText("MOD routes");
			mod.learnTurn(t, ref);
			char msg[48];
			mod.assignedText(mod.lastLearned, t, msg, sizeof(msg));
			guide.say("%s", msg);
			return true;
		}
		if (liveSet.learning >= 0 && liveLearn(ref))
			return true;
		if (heldLane < 0 || heldStep < 0)
			return false;
		heldTurned = true;
		lockInsTurn(i == 1 ? -1 : m, delta, fine);
		return true;
	}
	/// (lot 0712) The step held: its lock of the insert's MIX (`m` -1) or of
	/// encoder 4-8 (`m` 0..4), turned from where it is (the lock, else the
	/// setting) by the law of the encoder; kept 0..1 over the setting's range.
	void lockInsTurn(int m, int delta, bool fine) {
		const int l = heldLane, st = heldStep, k = insLockKind(m);
		const int fx = ins.s.fx;
		const int kk = m < 0 ? -1 : core::insertSpec(fx).main[m];
		const char* name = m < 0 ? "MIX" : core::insertSpec(fx).p[kk].name;
		if (deleteHeld) {
			if (locks.has(l, st, k)) {
				keep("lock off step %d", st + 1);
				locks.clear(l, st, k);
				guide.say("L%d S%d: %s unlocked", l + 1, st + 1, name);
			}
			return;
		}
		keepGesture(700 + k, "lock of a step");
		core::InsertState probe = ins.s;
		probe.edit = 0;
		if (locks.has(l, st, k)) {
			int place;
			float v;
			if (m < 0)
				probe.mix = core::insertStep(ins.s, -1, locks.val[l][st][k]);
			else if (insLockValue(m, locks.val[l][st][k], place, v))
				probe.p[fx][kk] = v;
		}
		core::insertTurn(probe, 0, m < 0 ? 1 : 3 + m, delta, fine);
		float norm;
		char t[24];
		if (m < 0) {
			norm = probe.mix;
			std::snprintf(t, sizeof(t), "%d%%", static_cast<int>(std::lround(norm * 100.f)));
		}
		else {
			const float v = probe.p[fx][kk];
			float lo, hi;
			bool stp;
			core::insertModRange(probe, fx, kk, lo, hi, stp);  // (lot2012 restes)
			norm = hi > lo ? (v - lo) / (hi - lo) : 0.f;
			core::insertValueText(fx, kk, v, t, sizeof(t));
		}
		locks.set(l, st, k, core::insertStep(ins.s, m, norm, true));
		guide.say("L%d S%d: %s %s", l + 1, st + 1, name, t);
	}
	/// (lot 0712) A target that is no control (LIVE, the Note page): the
	/// insert's MIX or a main setting of its effect, as INSERT turns it. False:
	/// `id` is neither.
	bool extraTurn(int id, int delta, bool fine) {
		if (id != kDoseRef && !insRef(id))
			return false;
		int fx = ins.s.fx, k = -1;
		if (insRef(id) && !core::insertModAt(id - kInsRefBase, fx, k))
			return true;  // an empty place (never in the table)
		if (fx == core::IFX_NONE || fx != ins.s.fx) {
			guide.say("LIVE: %.8s not in INSERT", fx == core::IFX_NONE ? "insert" : core::insertSpec(fx).name);
			return true;
		}
		int enc = 1;
		for (int m = 0; m < core::kInsertMain && k >= 0; m++)
			if (core::insertSpec(fx).main[m] == k)
				enc = 3 + m;
		keepGesture(1000 + id, k < 0 ? "MIX" : core::insertSpec(fx).p[k].name);
		core::InsertState probe = ins.s;
		probe.edit = 0;  // slot A's, whatever the page shows
		core::insertTurn(probe, 0, enc, delta, fine);
		ins.s.mix = probe.mix;
		if (k >= 0)
			ins.s.p[fx][k] = probe.p[fx][k];
		char t[24];
		if (k < 0)
			std::snprintf(t, sizeof(t), "%d%%", static_cast<int>(std::lround(ins.s.mix * 100.f)));
		else
			core::insertValueText(fx, k, ins.s.p[fx][k], t, sizeof(t));
		guide.say("INSERT %s %s", k < 0 ? "MIX" : core::insertSpec(fx).p[k].name, t);
		return true;
	}
	/// The insert's menu on the panel (UI thread, core::Insert::askEffect), taken
	/// here on the audio thread, with its entry of Undo.
	void takeInsertAsk() {
		int f;
		if (!ins.takeAsk(f) || (f == ins.s.fx && !ins.diced()))
			return;
		keep("insert");
		ins.s.fx = static_cast<uint8_t>(f);
		ins.diceNow();
		char msg[48];
		ins.sayText(msg, sizeof(msg));
		guide.say("%s", msg);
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
	void onEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, shift);
		switch (e.type) {
			case T::PadDown: padDown(e.row, e.col); break;
			case T::PadUp: padUp(e.row, e.col); break;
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
				if (devPage == DP_CHAIN && i == kLibertyEnc) {  // (ergo) the Instrument's own (Liane.cpp: saved, said there)
					libertyTurns += e.delta;
					break;
				}
				if (devPage == DP_CHAIN && kPageSlots[DP_CHAIN][i] < 0) {
					chainTurn(i, e.delta);
					break;
				}
				if (cvPage()) {
					modEncoder(i, e.delta);
					break;
				}
				if (insPage()) {  // (lot 0612) the insert's pages: its own encoders
					// (lot 0712) INSERT: MIX and 4-8 learn, or lock the step held (as RACINE)
					if (devPage == DP_INSERT && insExtraEncoder(i, e.delta, shift))
						break;
					if (heldLane >= 0)
						heldTurned = true;
					insertEncoder(i, e.delta, shift);
					break;
				}
				if (devPage > 0 && devPage < DP_COUNT && kPageSlots[devPage][i] == X_AUTOSTORE) {
					keepText("AUTO STORE");
					autoStore = e.delta > 0;
					guide.say("AUTO STORE %s", autoStore ? "on: left = kept" : "off");
					break;
				}
				if (devPage > 0 && devPage < DP_COUNT && euclidTool(kPageSlots[devPage][i])) {  // (lot2012 liane)
					euclidTurn(kPageSlots[devPage][i] == X_ROTATE, e.delta);
					break;
				}
				int id = encoderParam(i);
				if (id < 0)
					break;
				if (devPage > 0 && liveSet.learning >= 0 && liveLearn(id))
					break;
				if (heldLane >= 0 && mod.learning < 0 && liveSet.learning < 0 && lockTurn(id, e.delta, shift))
					break;  // (lot 0612) a step held: its lock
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
				if (extraTurn(id, e.delta, shift))  // (lot 0712) LIVE on the insert's MIX or a setting
					break;
				keepGesture(1000 + id, param(id).shortName);
				turn(id, e.delta, shift);
				if (id >= P_LINK && id < P_LINK + kLanes) {  // (lot 2512, machines)
					static constexpr const char* kSays[LN_COUNT] = {"on its own", "only with it", "only when it rests", "bar 1 of 2", "bar 2 of 2", "bar 4 of 4", "its tune", "its tune turned over", "its note + mine", "the note it leaves"};
					const int l = id - P_LINK;
					guide.say("L%d <- L%d: %s", l + 1, l ? l : kLanes, kSays[linkOf(set.v, l)]);
				}
				else if (id == P_GENWHAT) {
					static constexpr const char* kSays[GW_COUNT] = {"GEN draws the lines", "GEN draws the OWN sound", "GEN: lines + OWN sound"};
					guide.say("%s", kSays[clampi(static_cast<int>(std::lround(set.v[id])), 0, GW_COUNT - 1)]);
				}
				else if (id == P_BRASS)  // (lot 0312) CUIVRE
					guide.say(set.on(P_BRASS) ? "BRASS ON: press pads = swell" : "BRASS off");
				else if (laneOfSend(id) >= 0 && set.lane(laneOfSend(id), LP_TARGET) != TG_OWN) {
					char buf[16];  // (lot 0612) a liane on another machine: that machine's sends
					valueText(id, set.v[id], buf, sizeof(buf));
					guide.say("L%d %s %s (OWN only)", laneOfSend(id) + 1, param(id).shortName, buf);
				}
				else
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
		int l = laneOf(id);
		if (l >= 0 && laneKind(id) >= LP_S1)
			noteText(l, laneKind(id) - LP_S1, buf, sizeof(buf));  // (lot 0612) "+2 B"
		else
			valueText(id, set.v[id], buf, sizeof(buf));
		if (laneOfSend(id) >= 0)  // (lot 0612)
			l = laneOfSend(id);
		if (l >= 0)
			guide.say("LIANE %d %s %s", l + 1, param(id).shortName, buf);
		else
			guide.say("%s %s", param(id).shortName, buf);
	}
	void button(push::Button b, bool down) {
		using B = push::Button;
		switch (b) {
			case B::Shift: shift = down; break;
			case B::Delete: deleteHeld = down; break;
			case B::Duplicate:
				duplicateHeld = down;
				dupStep = -1;
				break;
			// (lot 0812F, glisse) a step held + Accent = SLIDE LOCK; (lot1512 surface)
			// "a button, a family": Accent = the step's accent, Shift + Accent = SLIDE LOCK.
			case B::Accent:
				if (down && shift)
					glideToggle();
				else if (down)
					accentToggle();
				break;
			case B::New:
				if (down) {
					if (deleteHeld) {  // Delete + New = back to the anchor (lot 0812C, gestes, E3: it was an Undo)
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
						if (shift)
							genAsk(genStyle);  // (lot 0812C, gestes, E4) on the bar
						else
							mutateAsk();
					}
				}
				break;
			default:
				if (!down)
					break;
				if (newHeld && (b == B::Left || b == B::Right)) {  // (v4 balayage) the page of styles
					newUsed = true;
					genPager.turn(b == B::Right ? 1 : -1, GS_COUNT);
					char msg[40];
					genPager.say(msg, sizeof(msg), GS_COUNT, [](int i) { return kGenNames[i]; });
					guide.say("%s", msg);
					break;
				}
				switch (b) {
					case B::Note:
					case B::Clip:
						devicePage(0);
						break;
					case B::Undo: undoPress(shift); break;
					case B::Left:
					case B::Right:
					case B::In:  // (corr surface, B20 / T12) In / Out choose the liane, as the element on every machine
					case B::Out:
						sel = clampi(sel + (b == B::Right || b == B::Out ? 1 : -1), 0, kLanes - 1);
						guide.say("LIANE %d", sel + 1);
						break;
					default: break;
				}
				break;
		}
	}
	void releaseAll() {
		shift = deleteHeld = duplicateHeld = false;
		dupStep = -1;
		heldLane = heldStep = -1;  // (lot 0612)
		touched = -1;
		newHeld = false;
		liveSet.learning = -1;
		liveSet.untouch();
		for (bool& d : sceneDown)
			d = false;
		stripTouched = false;
		guide.release();
	}
	void rackEnergy(float offset) { rackOffset = offset < -1.f ? -1.f : (offset > 1.f ? 1.f : offset); }

	// --- Browse: the sixteen styles of GEN as starts (two pages), then the patterns -----------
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
	void userCapture() {
		userSnap = set;
		userSnapIns = ins.s;  // (lot 0612)
		userSnapLocks = locks;  // (lot 0712)
		std::snprintf(userName, sizeof(userName), "%s", sceneNow >= 0 ? scene[sceneNow].name : kGenNames[genStyle]);
	}
	void userApply() {
		keep("user lianes loaded");
		float e = set.v[P_ENERGY];
		set = userIn;
		set.v[P_ENERGY] = e;
		ins.s = userInIns;  // (lot 0612) an entry from before the insert: none
		locks = userInLocks;  // (lot 0712) an entry from before the locks: none
		sceneNow = -1;
		dirty = true;
		guide.say("USER lianes: hold empty = keep");
	}

	// --- the LIVE page -----------------------------------------------------------------------
	bool livePage() const { return devPage == 0; }
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		return m ? m->ref : i < kSteps ? stepParam(sel, i) : -1;
	}
	void liveOwnName(int i, char* out, size_t size) const { std::snprintf(out, size, "%d:Step %d", sel + 1, i + 1); }
	void liveEncoder(int i, int delta, bool fine) {
		int id = liveParam(i);
		if (id < 0 || extraTurn(id, delta, fine))  // (lot 0712) the insert's MIX, a setting
			return;
		if (id >= P_COUNT)
			return;
		keepGesture(1000 + id, param(id).shortName);
		turn(id, delta, fine);
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		int id = liveParam(i);
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i))
			core::Live::nameOf(*m, name, ns);
		else if (i < kSteps)
			std::snprintf(name, ns, "Step %d", i + 1);  // (corr surface, B2) the liane is in the title ("NOTE L1"): "1:Step 21:Step 3" glued
		else
			std::snprintf(name, ns, "--");
		if (id >= 0 && id < P_COUNT) {
			int l = laneOf(id);
			if (l >= 0 && laneKind(id) >= LP_S1)
				noteText(l, laneKind(id) - LP_S1, value, vs);  // (lot 0612) "+2 B"
			else
				valueText(id, set.v[id], value, vs);
		}
		else if (id == kDoseRef)  // (lot 0712) the insert's MIX, "--" with no effect
			std::snprintf(value, vs, ins.s.fx != core::IFX_NONE ? "%d%%" : "--", static_cast<int>(std::lround(ins.s.mix * 100.f)));
		else if (insRef(id)) {  // (lot 0712) a setting of an effect, "--" when it is not the one chosen
			int fx, k;
			if (core::insertModAt(id - kInsRefBase, fx, k) && fx == ins.s.fx) {
				core::insertValueText(fx, k, ins.s.p[fx][k], value, vs);
				if (vs > static_cast<size_t>(push::kDisplayColumnWidth))
					value[push::kDisplayColumnWidth] = 0;  // a column, as the insert's pages
			}
			else
				std::snprintf(value, vs, "--");
		}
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
		if ((ref == P_FTYPE || ref == P_FSYM) && !(set.v[P_FOLD] > 0.f) && set.v[P_FLEVEL] == 0.f && !(set.v[P_FVEL] > 0.f))
			setValue(P_FOLD, 0.35f);  // (29/12) a type of fold is heard as it is chosen
		setValue(ref, v);
	}
#ifdef PUSHRACK_APP
	// --- (app) the steps of its page (core/AppSteps.hpp): a line a liane, eight discs. "s" the disc's number, as the
	// liane's MODE reads it; "tic": where the clock is, 96 a bar, what its page turns the lianes by ----------------
	enum AppWord { AW_ON, AW_NOTE, AW_SLIDE, AW_LOCKS, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"s", 1.f}, {"gl", 1.f}, {"lk", 1.f}};
	static constexpr const char* kAppLines[4] = {"T0", "T1", "T2", "T3"};
	static constexpr const char* kAppHeads[1] = {"tic"};
	static_assert(kLanes == 4, "a line a liane");
	struct AppWas {  // the steps before the gesture appWasOf
		float note[kLanes][kSteps] = {};
		int bits[kLanes] = {};
		StepLocks locks;
	} appWas;
	int appWasOf = -1;
	void appStep(const core::EditAsk& e) {
		const int l = e.element, i = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (l < 0 || l >= kLanes || i < 0 || i >= kSteps || e.a == appcore::kLineMute || e.a == appcore::kLineSolo)  // its Mute is a setting
			return;
		if (appWasOf != e.gesture) {
			appWasOf = e.gesture;
			for (int q = 0; q < kLanes; q++) {
				appWas.bits[q] = set.lane(q, LP_BITS);
				for (int k = 0; k < kSteps; k++)
					appWas.note[q][k] = set.v[stepParam(q, k)];
			}
			appWas.locks = locks;
		}
		keepGesture(e.gesture, "steps");
		const auto lit = [&](bool on) { setValue(laneParam(l, LP_BITS), static_cast<float>(on ? set.lane(l, LP_BITS) | 1 << i : set.lane(l, LP_BITS) & ~(1 << i))); };
		switch (e.a) {
			case appcore::kStepClear:  // off, as the other discs; its number stays
				lit(false);
				for (int k = 0; k < LK_COUNT; k++)
					locks.clear(l, i, k);
				locks.setGlide(l, i, false);
				break;
			case appcore::kStepCopy: {
				const int q = v / 128, from = v % 128;
				if (v < 0 || q >= kLanes || from >= kSteps)
					break;
				lit((appWas.bits[q] >> from) & 1);
				setValue(stepParam(l, i), appWas.note[q][from]);
				locks.mask[l][i] = appWas.locks.mask[q][from];
				for (int k = 0; k < LK_COUNT; k++)
					locks.val[l][i][k] = appWas.locks.val[q][from][k];
				locks.setGlide(l, i, appWas.locks.glides(q, from));
				break;
			}
			case appcore::kStepEnd: setValue(laneParam(l, LP_LEN), static_cast<float>(i + 1)); break;
			case AW_ON: lit(v != 0); break;
			case AW_NOTE: setValue(stepParam(l, i), static_cast<float>(clampi(v, kStepMin, kStepMax))); break;
			case AW_SLIDE: locks.setGlide(l, i, v != 0); break;
			default: break;
		}
	}
	int hearLeft = 0;  // samples the links to the other machines stay open for a step heard
	/// Step `s` of liane `l` heard from its page while the clock is stopped, its number `n` (the page's: the change may
	/// still be on its way), played to the machine this liane plays. Not its LINK nor its chances: the step alone.
	void hearStep(int l, int s, int n) {
		if (running)
			return;
		const float* v = playedNow();
		Clock c;
		c.scale = scale;
		c.root = root;
		Fire f;
		f.lane = l;
		f.step = s;
		f.volts = Lianes::pitchOf(v, l, static_cast<int>(std::lround(v[laneParam(l, LP_MODE)])) == MD_MUSE ? 0 : n, c, f.degree);
		f.vel = std::max(0.05f, std::min(1.f, locks.get(l, s, LK_VEL, v[laneParam(l, LP_VEL)])));
		f.gateSamples = static_cast<int>(0.2f * sampleRate);
		hearLeft = f.gateSamples + static_cast<int>(0.05f * sampleRate);
		hit(f, v);
	}
	/// The list LINES of its page, on liane `l`. An entry of Undo each.
	void lineDo(int what, int l) {
		const auto bits = [&](int b) { setValue(laneParam(l, LP_BITS), static_cast<float>(b)); };
		switch (what) {
			case LD_ON: keep("liane %d every step on", l + 1), bits((1 << kSteps) - 1); break;
			case LD_OFF: keep("liane %d every step off", l + 1), bits(0); break;
			case LD_TURN: {  // the steps it plays, one later, the last first: number, on, locks, slide
				const int n = clampi(set.lane(l, LP_LEN), 1, kSteps), was = set.lane(l, LP_BITS);
				const StepLocks from = locks;
				float note[kSteps];
				keep("liane %d one step later", l + 1);
				for (int i = 0; i < kSteps; i++)
					note[i] = set.v[stepParam(l, i)];
				int now = was;
				for (int i = 0; i < n; i++) {
					const int to = (i + 1) % n;
					now = (was >> i) & 1 ? now | 1 << to : now & ~(1 << to);
					setValue(stepParam(l, to), note[i]);
					putLocks(l, to, from, l, i);
				}
				bits(now);
				break;
			}
			case LD_NEXT: {  // its steps, their locks, its length, its division, its mode, as "Copy its steps"
				const int to = (l + 1) % kLanes;
				const StepLocks from = locks;
				float lane[LP_COUNT];
				keep("liane %d copied to the next", l + 1);
				for (int k = 0; k < LP_COUNT; k++)
					lane[k] = set.v[laneParam(l, k)];
				for (int k : {LP_MODE, LP_DIV, LP_LEN, LP_BITS})  // the mode first: MUSE writes steps of its own
					setValue(laneParam(to, k), lane[k]);
				for (int i = 0; i < kSteps; i++) {
					setValue(stepParam(to, i), lane[LP_S1 + i]);
					putLocks(to, i, from, l, i);
				}
				break;
			}
			case LD_UNLOCK:
				keep("liane %d unlocked", l + 1);
				for (int i = 0; i < kSteps; i++)
					putLocks(l, i, StepLocks(), l, i);
				break;
			default: break;
		}
	}
	/// Step `i` of liane `l` gets the locks and the slide of a step of `from`.
	void putLocks(int l, int i, const StepLocks& from, int fl, int fi) {
		locks.mask[l][i] = from.mask[fl][fi];
		for (int k = 0; k < LK_COUNT; k++)
			locks.val[l][i][k] = from.val[fl][fi][k];
		locks.setGlide(l, i, from.glides(fl, fi));
		dirty = true;
	}
	/// (29/12) What is written or generated on a new machine is its pattern A1, as on FORET: the song has a block to put. It
	/// stays what is heard until a pattern is stored by hand or another one called.
	bool firstLive = false;
	int firstTurn = 0;
	bool appWritten() const {
		for (int l = 0; l < kLanes; l++)
			for (int i = 0; i < kSteps; i++)
				if (set.bit(l, i))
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
			std::snprintf(scene[0].name, sizeof(scene[0].name), "%s", "LIANEA1");
			scene[0].used = firstLive = true;
			keepInto(0);
			sceneNow = 0;
			chainStart();
		}
		else if (sceneNow != 0 || !scene[0].used)
			firstLive = false;
		else if (edited()) {
			keepInto(0);
		}
	}
	/// With the editor's values, while a page is up.
	void publishSteps() {
		appcore::StepsBoard& b = editor.steps;
		firstScene();
		if (!b.asked())
			return;
		for (int l = 0; l < kLanes; l++) {
			for (int i = 0; i < kSteps; i++) {
				int n = 0;
				for (int k = 0; k < LK_COUNT; k++)
					n += locks.has(l, i, k);
				b.put(l, i, AW_ON, set.bit(l, i)), b.put(l, i, AW_NOTE, set.step(stepParam(l, i))), b.put(l, i, AW_SLIDE, locks.glides(l, i)), b.put(l, i, AW_LOCKS, n);
			}
			b.lineIs(l, clampi(set.lane(l, LP_LEN), 1, kSteps), running ? lianes.stepNow[l] : -1, -1);
		}
		b.headIs(0, running ? static_cast<int>(tickNow & 0x3FFFFFFF) : -1);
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
#endif
			case core::EA_SET:
				if (e.a < 0 || e.a > kEditAutoStore)
					break;
				keepGesture(e.gesture, e.a < P_COUNT ? param(e.a).shortName : "chain");
				editorSet(e.a, e.v);
				break;
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_LOCK:  // (lot 0712) the panel's editor: the lock of step b (liane * 8 + step), as the Push
			case core::EA_UNLOCK: editorLock(e); break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_INSERT: {  // (lot 0612) the insert from the panel's editor, as RACINE
				uint8_t was = ins.s.fx;
				core::InsertState next = ins.s;
				if (!core::insertSet(next, e.a, e.v))
					break;
				keepGesture(e.gesture, e.a == -3 ? "insert" : e.a == -2 ? "MIX" : e.a == -1 ? "POSITION" : "insert setting");
				ins.s = next;
				if (ins.s.fx != was) {
					char msg[48];
					ins.sayText(msg, sizeof(msg));
					guide.say("%s", msg);
				}
				break;
			}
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
#ifdef PUSHRACK_APP
				if (e.a >= appcore::kMoreAct) {
					appMoreSet(e.a - appcore::kMoreAct, appcore::moreOf(e.b));
					break;
				}
#endif
				if (e.a >= PA_GEN && e.a < PA_GEN + GS_COUNT)
					genAsk(e.a - PA_GEN);  // (corr3) on the bar line while it runs, as New
				else if (e.a == PA_MUTATE)
					mutateAsk();
				else if (e.a == PA_USER_SAVE)
					userSaveAsked = true;
				else if (e.a == PA_STEPCOPY && (e.b >> 8) != (e.b & 0xFF) && (e.b >> 8) < kLanes * kSteps && (e.b & 0xFF) < kLanes * kSteps)  // (28/12) from (8-15), to: a liane * 8 + a step
					copyStep((e.b >> 8) / kSteps, (e.b >> 8) % kSteps, (e.b & 0xFF) / kSteps, (e.b & 0xFF) % kSteps);
#ifdef PUSHRACK_APP
				else if (e.a == PA_HEAR)
					hearStep(e.b & 3, clampi(e.b >> 2 & 15, 0, kSteps - 1), clampi((e.b >> 6) - 64, kStepMin, kStepMax));
				else if (e.a >= PA_LINE && e.a < PA_HEAR && e.b >= 0 && e.b < kLanes)
					lineDo(e.a - PA_LINE, e.b);
#endif
				break;
			default: break;
		}
	}
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): the hits of each liane spread, turned; the
	/// style GEN takes.
	enum MoreSet { MS_STYLE, MS_PULSES = 10, MS_ROTATE = 20 };
	void appMore(appcore::MoreList& o) const {
		o.list("GEN_STYLE", "Style", MS_STYLE, GS_COUNT, kGenNames, GS_POLY, [this] { return genStyle; });
		for (int l = 0; l < kLanes; l++) {
			o.element = 1 + l;  // 0 is the machine
			const std::string n = std::to_string(1 + l);
			o.list(appcore::wordKept(n + "_PULSES"), "Hits", MS_PULSES + l, kSteps + 1, nullptr, 0, [this, l] { int first; return euclidCount(l, first); })
				.words = [this, l](float v) { return std::to_string(static_cast<int>(std::lround(v))) + " / " + std::to_string(set.lane(l, LP_LEN)); };
			o.list(appcore::wordKept(n + "_ROTATE"), "First Hit", MS_ROTATE + l, kSteps, nullptr, 0, [this, l] { int first; euclidCount(l, first); return first < 0 ? 0 : first; })
				.words = [](float v) { return "step " + std::to_string(static_cast<int>(std::lround(v)) + 1); };
		}
		o.element = 0;
	}
	void appMoreSet(int k, float v) {
		const int n = static_cast<int>(std::lround(v));
		if (k == MS_STYLE)
			genStyle = clampi(n, 0, GS_COUNT - 1);
		else if (k >= MS_PULSES && k < MS_PULSES + kLanes)
			euclidDo(k - MS_PULSES, false, n);
		else if (k >= MS_ROTATE && k < MS_ROTATE + kLanes) {
			int first = -1;
			if (euclidCount(k - MS_ROTATE, first) && n != first)
				euclidDo(k - MS_ROTATE, true, n - first);
		}
	}
#endif
	/// A step onto another: its note, its locks, its slide.
	void copyStep(int fl, int fs, int l, int col) {
		keepText("step copied");
		const int bit = 1 << col;
		setValue(laneParam(l, LP_BITS), static_cast<float>(set.bit(fl, fs) ? set.lane(l, LP_BITS) | bit : set.lane(l, LP_BITS) & ~bit));
		setValue(stepParam(l, col), set.v[stepParam(fl, fs)]);
		locks.mask[l][col] = locks.mask[fl][fs];
		for (int k = 0; k < LK_COUNT; k++)
			locks.val[l][col][k] = locks.val[fl][fs][k];
		locks.setGlide(l, col, locks.glides(fl, fs));
		guide.say("L%d S%d COPIED TO L%d S%d", fl + 1, fs + 1, l + 1, col + 1);
	}
	/// (28/12) The insert on step `st` of liane `l` from the panel, as RACINE's: its MIX, its main settings; the
	/// effect chosen from there, none before or the same = heard on this step only (MIX 0, locked at 100 here).
	void insertStepAsk(const core::EditAsk& e, int l, int st) {
		const int slot = core::editInsSlot(e.a);
		const bool off = e.op == core::EA_UNLOCK;
		if (core::editInsSecond(e.a) || !std::isfinite(e.v))
			return;
		if (slot == -3) {
			const int fx = static_cast<int>(std::lround(e.v));
			if (off || fx <= core::IFX_NONE || fx >= core::IFX_COUNT)
				return;
			const bool here = ins.s.fx == core::IFX_NONE || ins.s.fx == fx;
			keepGesture(e.gesture, "insert of a step");
			ins.s.fx = static_cast<uint8_t>(fx);
			if (here) {
				locks.set(l, st, LK_INSMIX, core::stepStore(0.f, 1.f));
				ins.s.mix = 0.f;
			}
			guide.say(here ? "L%d S%d: %s, on it only" : "L%d S%d: %s, on every step", l + 1, st + 1, core::insertSpec(fx).name);
			return;
		}
		int k = slot == -2 ? static_cast<int>(LK_INSMIX) : -1;
		float v = e.v;
		for (int m = 0; m < core::kInsertMain && slot >= 0 && ins.s.fx != core::IFX_NONE; m++)
			if (core::insertSpec(ins.s.fx).main[m] == slot) {
				float lo, hi;
				bool stp;
				core::insertModRange(ins.s, ins.s.fx, slot, lo, hi, stp);
				k = insLockKind(m);
				v = hi > lo ? (e.v - lo) / (hi - lo) : 0.f;
				break;
			}
		if (k < 0)
			return;
		if (off) {
			if (locks.has(l, st, k)) {
				keep("lock off step %d", st + 1);
				locks.clear(l, st, k);
				guide.say("L%d S%d: insert unlocked", l + 1, st + 1);
			}
			return;
		}
		keepGesture(e.gesture, "lock of a step");
		locks.set(l, st, k, core::insertStep(ins.s, k - LK_INS4, v, true));
	}
	/// (lot 0712) EA_LOCK / EA_UNLOCK: `e.b` the step (liane * 8 + step, the
	/// step grid's menu sets EditorLink::lockStep), `e.a` the control; only the
	/// controls a step locks at the Push (lockKindOf), in their units.
	void editorLock(const core::EditAsk& e) {
		if (e.b < 0 || e.b >= kLanes * kSteps)
			return;
		const int l = e.b / kSteps, st = e.b % kSteps;
		if (core::isEditInsLock(e.a)) {  // (28/12) the insert's: they stayed at the Push, the panel moved every step
			insertStepAsk(e, l, st);
			return;
		}
		const int k = e.a >= 0 && e.a < P_COUNT ? lockKindOf(e.a, l) : -1;
		if (k < 0) {
			guide.say("L%d S%d: %s has no lock", l + 1, st + 1, e.a >= 0 && e.a < P_COUNT ? param(e.a).shortName : "it");
			return;
		}
		if (e.op == core::EA_UNLOCK) {
			if (locks.has(l, st, k)) {
				keep("lock off step %d", st + 1);
				locks.clear(l, st, k);
				guide.say("L%d S%d: %s unlocked", l + 1, st + 1, param(e.a).shortName);
			}
			return;
		}
		keepGesture(e.gesture, "lock of a step");
		const float v = lockClamp(k, l, e.v);
		const int target = lockParam(k, l);
		locks.set(l, st, k, core::nativeStore(set.v[target], v, param(target).min, param(target).max, stepped(target)));
		char buf[16];
		valueText(e.a, v, buf, sizeof(buf));
		guide.say("L%d S%d: %s %s", l + 1, st + 1, param(e.a).shortName, buf);
	}
	/// The insert's lock `m` (-1 MIX, 0.. its main settings) at `u`: the slot of the editor and its value there. False: none.
	bool editInsLockAt(int m, float u, int& slot, float& v) const {
		u = core::insertStep(ins.s, m, u);
		slot = m < 0 ? -2 : ins.s.fx != core::IFX_NONE ? core::insertSpec(ins.s.fx).main[m] : -1;
		v = u;
		if (slot >= 0) {
			float lo, hi;
			bool stp;
			core::insertModRange(ins.s, ins.s.fx, slot, lo, hi, stp);
			v = lo + (hi - lo) * u;
			if (stp)
				v = std::round(v);
		}
		return slot != -1;
	}
	void publishEditor() {
		for (int id = 0; id < P_COUNT; id++)
			editor.show(id, set.v[id]);
		{  // (lot 0712) the locks of the step the panel edits 
			const int w = editor.lockPass(0, -1);
			if (w >= 0 && w < kLanes * kSteps) {
				const int l = w / kSteps, st = w % kSteps;
				int used = 0;
				for (int k = 0; k < LK_COUNT; k++)
					if (!lockIsInsert(k) && locks.has(l, st, k))
						editor.showLock(used++, lockParam(k, l), locks.get(l, st, k, set.v[lockParam(k, l)]), core::nativeMark(locks.val[l][st][k]));
				for (int m = -1; m < core::kInsertMain; m++) {  // (28/12) the insert's too
					const int k = insLockKind(m);
					int slot;
					float v;
					if (locks.has(l, st, k) && editInsLockAt(m, locks.val[l][st][k], slot, v))
						editor.showLock(used++, core::editInsLock(0, false, slot), v, locks.val[l][st][k]);
				}
				editor.showLocksEnd(w, used);
			}
			// (28/12) Those the OWN voice sounds with now, as they slide: they hold until its next note.
			editor.lockPass(1, -1);
			int used = 0;
			if (running && ownLane >= 0 && voiceMask) {
				for (int k = 0; k < LK_COUNT; k++)
					if (!lockIsInsert(k) && ((voiceMask >> k) & 1u))
						editor.showLock(used++, lockParam(k, ownLane), StepLocks::play(lockParam(k, ownLane), set.v[lockParam(k, ownLane)], voiceLock[k]));
				for (int m = -1; m < core::kInsertMain; m++) {
					const int k = insLockKind(m);
					int slot;
					float v;
					if (((voiceMask >> k) & 1u) && editInsLockAt(m, voiceLock[k], slot, v))
						editor.showLock(used++, core::editInsLock(0, false, slot), v);
				}
			}
			editor.showLocksEnd(-1, used);
		}
		int s = chainEdited();
		editor.show(kEditChain + CH_NEXT, static_cast<float>(sceneChain.next(s)));
		editor.show(kEditChain + CH_BARS, static_cast<float>(sceneChain.times(s)));
		editor.show(kEditAutoStore, autoStore ? 1.f : 0.f);
		editor.pushPage.store(devPage, std::memory_order_relaxed);
		editor.pushElement.store(lanePage(devPage) ? 1 + sel : 0, std::memory_order_relaxed);
		for (int g = 0; g < GS_COUNT; g++)
			editor.showAction(PA_GEN + g, genStyle == g ? 1 : 0);
		for (int i = 0; i < kScenes; i++)
			editor.showChain(i, sceneChain.next(i));
#ifdef PUSHRACK_APP
		publishSteps();
#endif
	}

	// --- the Push view -------------------------------------------------------------------------
	PushColor stepColor(int l, int s) const {
		int len = clampi(set.lane(l, LP_LEN), 1, kSteps);
		int t = clampi(set.lane(l, LP_TARGET), 0, TG_COUNT - 1);
		if (s >= len)
			return PushColor::Off;
		bool on = running && lianes.turnOf[l] >= 0 ? ((lianes.liveBits[l] >> s) & 1) : set.bit(l, s);
		if (running && lianes.stepNow[l] == s && lianes.flash[l] > 0.3f && on)
			return PushColor::White;
		if (set.lane(l, LP_MUTE))
			return on ? PushColor::RedDark : PushColor::Off;
		if (running && lianes.stepNow[l] == s)
			return on ? PushColor::White : PushColor::DarkGrey;
		if (l == heldLane && s == heldStep)  // (lot 0612) the step held
			return PushColor::White;
		if (on && locks.any(l, s))  // (lot 0612) a step with locks: the lock hue (core::lockHue, as every machine)
			return core::lockHue(l == sel ? targetColor(t) : targetDim(t));
		return on ? (l == sel ? targetColor(t) : targetDim(t)) : (l == sel ? PushColor::DarkGrey : PushColor::Off);
	}
	void renderPads(core::Canvas& cv) const {
		for (int l = 0; l < kLanes; l++)
			for (int s = 0; s < kSteps; s++)
				cv.setPad(push::kPadRows - 1 - l, s, stepColor(l, s));
		for (int c = 0; c < kLanes; c++) {
			int t = clampi(set.lane(c, LP_TARGET), 0, TG_COUNT - 1);
			cv.setPad(kChooseRow, c, c == sel ? PushColor::White : targetDim(t));
			cv.setPad(kChooseRow, kLanes + c, set.lane(c, LP_MUTE) ? PushColor::Red : PushColor::DarkGrey);
		}
		int tsel = clampi(set.lane(sel, LP_TARGET), 0, TG_COUNT - 1);
		for (int t = 0; t < 8; t++) {
			PushColor col = !present[t] ? PushColor::Off : t == tsel ? targetColor(t) : targetDim(t);
			if (t == tsel && refused[t])
				col = PushColor::Red;
			cv.setPad(kTargetRow, t, col);
		}
		int div = set.lane(sel, LP_DIV), shiftV = set.lane(sel, LP_SHIFT);
		for (int r = 0; r < 2; r++)
			for (int c = 0; c < 8; c++) {
				int n = r * 8 + c + 1;
				PushColor col = n == div ? targetColor(tsel) : (n - 1 == shiftV && shift ? PushColor::Sky : (n % 4 == 0 ? PushColor::DarkGrey : PushColor::Off));
				cv.setPad(r, c, col);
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
		core::drawTabs(cv, kTabs, devPage, ButtonColor::Green, ButtonColor::Yellow);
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
		cv.setButton(push::Button::In, sel > 0 ? Led::Dim : Led::Off);  // (corr surface, B20) the liane before / after
		cv.setButton(push::Button::Out, sel < kLanes - 1 ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Duplicate, duplicateHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::New, newHeld ? Led::Full : genBar.waiting() ? Led::Blink : Led::Dim);  // (lot 0812C) blinks while a GEN / MUTATE waits
		if (newHeld)  // (v4 balayage) the pages of styles ((02/12) the arrows taken: render, showStylePage)
			core::pageArrows(cv, genPager.page, core::StylePager::pages(GS_COUNT));
		else {
			cv.setButton(push::Button::Left, sel > 0 ? Led::Dim : Led::Off);
			cv.setButton(push::Button::Right, sel < kLanes - 1 ? Led::Dim : Led::Off);
		}
	}
	void where(char* out, size_t size) const {
		if (insPage())
			core::Insert::title(insSub(), out, size);  // (lot 0612) "FX:INSERT", "FX:INSERT 2"
		else if (devPage == DP_AMPENV)  // (lot 7)
			std::snprintf(out, size, "AMP:FLT+BRASS ENV");
		else if (devPage > 0)
			kTabs.title(devPage, out, size);
		else
			std::snprintf(out, size, "NOTE L%d", sel + 1);
	}
	void header(core::Canvas& cv) const {
		char ed[16], w[20], badges[32];
		if (sceneNow >= 0)
			std::snprintf(ed, sizeof(ed), "%s:%s%s", session::sceneTag(sceneNow), scene[sceneNow].name, edited() ? "*" : "");
		else
			std::snprintf(ed, sizeof(ed), "custom");
		where(w, sizeof(w));
		std::snprintf(badges, sizeof(badges), "%s%s%s", mod.any() ? "MOD " : "", engineFrozen ? "BNC " : "", autoStore ? "AUTO" : "");  // (corr surface, B12) AUTO STORE in a word (was "AS")
		core::header(cv, "LIANE", ed, w, badges);
	}
	/// The four lianes on the two blocks of line 1: "1/2OWN 2/3FOR4".
	void laneBlocks(core::Canvas& cv) const {
		char buf[2][40];
		for (int b = 0; b < 2; b++) {
			buf[b][0] = 0;
			for (int k = 0; k < 2; k++) {
				int l = b * 2 + k;
				int t = clampi(set.lane(l, LP_TARGET), 0, TG_COUNT - 1);
				char one[20];
				if (targetHasLane(t))
					std::snprintf(one, sizeof(one), "%s%d/%d%s%d ", l == sel ? ">" : "", l + 1, set.lane(l, LP_DIV), kTargetShort[t], set.lane(l, LP_LANE));
				else
					std::snprintf(one, sizeof(one), "%s%d/%d%s ", l == sel ? ">" : "", l + 1, set.lane(l, LP_DIV), kTargetShort[t]);
				if (set.lane(l, LP_MUTE))
					std::snprintf(one, sizeof(one), "%s%d MUTE ", l == sel ? ">" : "", l + 1);
				std::strncat(buf[b], one, sizeof(buf[b]) - std::strlen(buf[b]) - 1);
			}
			cv.setBlock(0, 2 + b, buf[b]);
		}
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
			if (code == X_AUTOSTORE) {
				cv.setColumn(1, e, "AutoStor");
				cv.setColumn(2, e, autoStore ? "ON" : "off");
				continue;
			}
			if (euclidTool(code)) {  // (lot2012 liane) the hits in LEN, the first hit's step
				const int len = clampi(set.lane(sel, LP_LEN), 1, kSteps), bits = set.lane(sel, LP_BITS) & ((1 << len) - 1);
				int n = 0, first = -1;
				for (int k = 0; k < len; k++)
					if ((bits >> k) & 1) {
						n++;
						first = first < 0 ? k : first;
					}
				cv.setColumn(1, e, code == X_PULSES ? "Pulses" : "Rotate");
				std::snprintf(buf, sizeof(buf), code == X_PULSES ? "%d/%d" : "%d", code == X_PULSES ? n : first + 1, len);
				cv.setColumn(2, e, code == X_ROTATE && n == 0 ? "--" : buf);
				continue;
			}
			int id = encoderParam(e);
			if (id < 0 || id >= P_COUNT) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
				continue;
			}
			const int lk = heldLane >= 0 ? lockKindOf(id, heldLane) : -1;  // (lot 0612) a step held: its locks
			if (devPage == DP_PLUS)  // (corr surface, B2) 7 at most: "1:Dens" (was "1:Densit" glued to "2:Densit")
				std::snprintf(name, sizeof(name), std::strlen(param(id).shortName) > 5 ? "%d:%.4s" : "%d:%s", laneOf(id) + 1, param(id).shortName);
			else if (laneOfSend(id) >= 0) {  // (lot 0612) "2:Send A"; (corr surface) "2:REV", the buses by their words
				char bw[8];  // (corr2 surface, S7) the bus's real word (was the word of before, fixed)
				core::words::busShort((id - P_LSEND) % 4, 5, bw, sizeof(bw));
				std::snprintf(name, sizeof(name), "%d:%s", laneOfSend(id) + 1, bw);
			}
			else if (lk >= 0 && locks.has(heldLane, heldStep, lk))
				std::snprintf(name, sizeof(name), "%.7s*", param(id).shortName);  // '*' on the name, as RACINE
			else
				std::snprintf(name, sizeof(name), "%s", param(id).unit == U_SWITCH ? core::families::columnName(param(id).steps, set.v[id], param(id).shortName) : param(id).shortName);
			cv.setColumn(1, e, name);
			if (lk >= 0 && locks.has(heldLane, heldStep, lk)) {
				valueText(id, locks.get(heldLane, heldStep, lk, set.v[id]), buf, sizeof(buf));
				core::offsetColumn(buf, sizeof(buf), core::nativeMark(locks.val[heldLane][heldStep][lk]));
				cv.setColumn(2, e, buf);
				continue;
			}
			if (laneKind(id) == LP_TARGET) {
				int t = clampi(set.step(id), 0, TG_COUNT - 1);
				std::snprintf(buf, sizeof(buf), "%s%s", kTargetNames[t], !present[t] ? "?" : refused[t] ? "!" : "");
			}
			else if (id == P_INTERVAL && !intervalActive())
				std::snprintf(buf, sizeof(buf), "--");  // (v10) both VCOs played: Interval does nothing (v8)
			else
				valueText(id, set.v[id], buf, sizeof(buf));
			cv.setColumn(2, e, buf);
		}
	}
	/// (v10) Interval moves the second VCO only while one VCO alone gets the
	/// lianes (Voice::process): the lianes on OWN, not muted, all on VCO 1
	/// (lianes 1, 3) or all on VCO 2 (2, 4).
	bool intervalActive() const {
		bool vco1 = false, vco2 = false;
		for (int l = 0; l < kLanes; l++)
			if (static_cast<int>(std::lround(set.v[laneParam(l, LP_TARGET)])) == TG_OWN && !(set.v[laneParam(l, LP_MUTE)] > 0.5f))
				(l & 1 ? vco2 : vco1) = true;
		return vco1 != vco2;
	}
	/// (corr surface, B1) The common pages of ModIn, as FORET, RACINE, CANOPEE: the
	/// target alone ("Cutoff", "--") under its tab, never "MOD 1 > " cut at 8.
	void renderMod(core::Canvas& cv) const {
		if (devPage == DP_CVIN)
			mod.drawInPage(cv, modTable());
		else
			mod.drawOutPage(cv, modTable());
	}
	/// (02/12) No step on in any liane: a new or initialized LIANE, silent.
	bool machineEmpty() const {
		for (int l = 0; l < kLanes; l++)
			if (set.lane(l, LP_BITS) & 0xFF)
				return false;
		return true;
	}
	void render(core::Canvas& cv) {
		renderPads(cv);
		renderButtons(cv);
		header(cv);
		laneBlocks(cv);
		// (02/12) An empty LIANE says how to fill it, as BRUME and ROSEE (Browse = the styles of GEN).
		if (machineEmpty() && devPage != DP_CHAIN && mod.learning < 0 && liveSet.learning < 0) {
			cv.setBlock(0, 2, "EMPTY Brws=STYLES");
			cv.setBlock(0, 3, " Shift+New=GEN");  // (corr2 surface, S14) a space after the slot
		}
		renderControls(cv);
		if (cvPage())
			renderMod(cv);
		if (insPage())
			ins.draw(cv, insSub());  // (lot 0612) the insert's pages, as RACINE's
		if (devPage == DP_INSERT && heldLane >= 0)
			insLocksShown(cv);  // (lot 0712) the step held: its locks of MIX and 4-8
		if (devPage == DP_FX && set.lane(sel, LP_TARGET) != TG_OWN) {
			char b[24];  // (lot 0612) enc 5-8 dose the OWN voice only: say it
			std::snprintf(b, sizeof(b), "L%d>%s: its sends", sel + 1, kTargetShort[clampi(set.lane(sel, LP_TARGET), 0, TG_COUNT - 1)]);
			cv.setBlock(0, 3, b);
		}
		if (heldLane >= 0 && devPage > 0 && (!insPage() || (devPage == DP_INSERT && ins.s.fx != core::IFX_NONE && !ins.s.edit)) && !cvPage() &&
		    devPage != DP_CHAIN) {
			char b[24];  // (lot 0612) the step held
			std::snprintf(b, sizeof(b), "L%d S%d: enc=lock", heldLane + 1, heldStep + 1);
			cv.setBlock(0, 2, b);
		}
		if (devPage == DP_CHAIN) {
			char buf[40];
			for (int i = 0; i < push::kEncoders; i++) {
				cv.setColumn(1, i, i < CH_COUNT ? kChainCtlNames[i] : "");
				if (i < CH_COUNT)
					chainCtlText(i, buf, sizeof(buf));
				else
					buf[0] = 0;
				if (kPageSlots[DP_CHAIN][i] >= 0) {  // (lot 2512, machines) Link of the liane chosen, Target
					const int id = encoderParam(i);
					char name[12];
					std::snprintf(name, sizeof(name), id == P_GENWHAT ? "Target" : "%d:Link", sel + 1);
					cv.setColumn(1, i, name);
					valueText(id, set.v[id], buf, sizeof(buf));
				}
				if (i == kLibertyEnc) {  // (ergo) the dose a GEN plays (FREE: at least 50 %), as GRAINE's page
					cv.setColumn(1, i, "FREEDOM");
					std::snprintf(buf, sizeof(buf), "%d%%", core::libertyPercent(core::libertyDose(genLiberty, genStyle == GS_FREE)));
				}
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
		// (02/12) New held: the arrows taken (Core forwards them only then) and the names of the page over row 1
		if (newHeld)
			core::showStylePage(cv, genPager, GS_COUNT, [](int i) { return kGenNames[i]; });
		liveSet.publish();
	}
	/// (lot 0712) FX 2/3 INSERT, a step held: its locks of MIX and of
	/// encoders 4-8 in their place, '*' on the name (as RACINE). Slot B on the
	/// page: nothing (its encoders are its own).
	void insLocksShown(core::Canvas& cv) const {
		if (ins.s.edit || ins.s.fx == core::IFX_NONE || heldStep < 0)
			return;
		for (int e = 1; e < push::kEncoders; e++) {
			if (e == 2)
				continue;
			const int m = e == 1 ? -1 : e - 3, k = insLockKind(m);
			if (!locks.has(heldLane, heldStep, k) || !ins.turns(0, e))
				continue;
			char nm[16], val[24];
			core::insertColumn(ins.s, 0, e, nm, sizeof(nm), val, sizeof(val));
			const float n = m < 0 ? core::insertStep(ins.s, m, locks.val[heldLane][heldStep][k]) : locks.val[heldLane][heldStep][k];
			int place;
			float v;
			if (m < 0)
				std::snprintf(val, sizeof(val), "%d%%", static_cast<int>(std::lround(n * 100.f)));
			else if (insLockValue(m, n, place, v)) {
				int fx, kk;
				core::insertModAt(place, fx, kk);
				core::insertValueText(fx, kk, v, val, sizeof(val));
			}
			char star[16];
			std::snprintf(star, sizeof(star), "%.7s*", nm);
			core::offsetColumn(val, sizeof(val), locks.val[heldLane][heldStep][k]);
			val[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, e, star);
			cv.setColumn(2, e, val);
		}
	}
	void legend(core::Legend& l, bool shiftLayer) const {
		for (int t = 0; t < core::TAB_COUNT; t++)
			l.setLower(t, !kTabs.active(t) ? "" : t == core::TAB_PLUS ? "+LIANES" : kTabTitles[t], kTabs.tabOf(devPage) == t ? "here" : "");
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
		if (insPage()) {  // (lot 0612)
			l.setHint("%s", devPage == DP_INSERT2 ? core::kInsert2Hint : core::kInsertHint);
			l.setHint2("Add Effect = INSERT  Device = back");
		}
		else if (shiftLayer) {
			l.setHint("SHIFT+step: length  +div: shift  +target: CV only");
			l.setHint2("SHIFT+New: GEN again  SHIFT+scene: now  SHIFT+Undo: redo");
		}
		else {
			l.setHint("rows 5-8: the lianes' steps  row 4: choose/mute  row 3: target");
			l.setHint2("rows 1-2: DIV 1-16  enc: notes  strip: ENERGY  New: MUTATE");
		}
	}

	void publishState() {
		int back = 1 - shownFront.load(std::memory_order_relaxed);
		Shown& s = shown[back];
		s.sceneNow = sceneNow;
		s.queued = queued;
		s.sel = sel;
		for (int i = 0; i < kScenes; i++) {
			s.chainNext[i] = static_cast<int8_t>(sceneChain.next(i));
			std::snprintf(s.name[i], sizeof(s.name[i]), "%s", scene[i].used ? scene[i].name : "");
		}
		s.used = usedScenes();
		for (int l = 0; l < kLanes; l++) {
			s.bits[l] = static_cast<uint8_t>(set.lane(l, LP_BITS));
			s.liveBits[l] = running && lianes.turnOf[l] >= 0 ? lianes.liveBits[l] : s.bits[l];
			s.step[l] = static_cast<int8_t>(running ? lianes.stepNow[l] : -1);
			s.len[l] = static_cast<int8_t>(set.lane(l, LP_LEN));
			s.div[l] = static_cast<int8_t>(set.lane(l, LP_DIV));
			s.target[l] = static_cast<int8_t>(set.lane(l, LP_TARGET));
			s.laneNo[l] = static_cast<int8_t>(set.lane(l, LP_LANE));
			s.mute[l] = set.lane(l, LP_MUTE) != 0;
			s.flash[l] = lianes.flash[l];
			for (int k = 0; k < kSteps; k++)
				s.notes[l][k] = static_cast<int8_t>(set.step(stepParam(l, k)));
		}
		for (int t = 0; t < TG_COUNT; t++) {
			s.present[t] = present[t];
			s.refused[t] = refused[t];
		}
		s.energy = energy();
		s.level = voice.level;
		s.running = running;
		s.autoStore = autoStore;
		s.mod = mod.any();
		s.genStyle = genStyle;
		ins.publish();  // (lot 0612) the panel's label and editor
		shownFront.store(back, std::memory_order_release);
	}
	const Shown& front() const { return shown[shownFront.load(std::memory_order_acquire)]; }

	// --- the patch -----------------------------------------------------------------------------
	// One text field (the module saves it as "state"), version 1: the pattern
	// recalled, the liane chosen, AUTO STORE, then the patterns that hold
	// something ("scene <n> <used> <name> <values...>"). The controls are Rack
	// params, saved by Rack. The UI thread calls these (they allocate).
	void save(std::string& out) const {
		char b[96];
		std::snprintf(b, sizeof(b), "liane 1 %d %d %d %u\n", sceneNow, sel, autoStore ? 1 : 0, static_cast<unsigned>(genStyle));
		out = b;
		for (int i = 0; i < kScenes; i++) {
			const liane::Scene& sc = scene[i];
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
		}
	}
	bool load(const char* text) {
		if (!text || std::strncmp(text, "liane 1", 7))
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
		int now = static_cast<int>(num(-1.0));
		sel = clampi(static_cast<int>(num(0.0)), 0, kLanes - 1);
		autoStore = num(1.0) > 0.5;
		genStyle = clampi(static_cast<int>(num(0.0)), 0, GS_COUNT - 1);
		genBar.cancel();  // (corr 2212) a GEN waiting was the patch's of before
		anchored = false;  // Delete + New brought back the lianes of the set of before
		for (liane::Scene& sc : scene)
			sc = liane::Scene();
		for (core::InsertState& si : sceneIns)  // (lot 0612) the module reads "sceneInserts" after
			si.clear();
		while (*p) {
			while (*p && *p != '\n')
				p++;
			if (*p == '\n')
				p++;
			if (std::strncmp(p, "scene ", 6))
				break;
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
			liane::Scene& sc = scene[i];
			sc.used = used;
			std::snprintf(sc.name, sizeof(sc.name), "%s", std::strcmp(name, "-") ? name : "");
			for (int k = 0; k < P_COUNT; k++)
				sc.v[k] = clampParam(k, static_cast<float>(num(param(k).def)));
		}
		sceneNow = clampi(now, -1, kScenes - 1);
		if (sceneNow >= 0 && !scene[sceneNow].used)
			sceneNow = -1;
		queued = -1;
		undo.clear();
		return true;
	}

	// (lot 0612) The locks as text (the patch's "locks", "sceneLocks"): a step
	// "<liane><step>" (1-based) then its locks by key, ';' after each step:
	// "13 CUTOFF=0.25000 SENDA=0.50000;24 GATE=0.90000;". Empty = none. The
	// values are the controls' own (Send 0..1, F.Env -1..1...). UI thread.
	static void locksWrite(const StepLocks& L, std::string& out) {
		out.clear();
		char b[48];
		for (int l = 0; l < kLanes; l++)
			for (int st = 0; st < kSteps; st++) {
				if (!L.any(l, st) && !L.glides(l, st))
					continue;
				std::snprintf(b, sizeof(b), "%d%d", l + 1, st + 1);
				out += b;
				if (L.glides(l, st))  // (lot 0812F, glisse) a LIANE of before skips the key
					out += " SLIDE=1";
				for (int k = 0; k < LK_COUNT; k++)
					if (L.has(l, st, k)) {
						std::snprintf(b, sizeof(b), " %s=%.9g", kLockKeys[k], static_cast<double>(L.val[l][st][k]));
						out += b;
					}
				out += ";";
			}
	}
	/// Reads locksWrite()'s text (nullptr or "": none). An unknown key is skipped.
	static void locksRead(const char* text, StepLocks& L) {
		L.clearAll();
		const char* p = text;
		while (p && *p) {
			while (*p == ' ' || *p == ';')
				p++;
			if (!*p)
				break;
			int l = -1, st = -1;
			if (p[0] >= '1' && p[0] <= '0' + kLanes && p[1] >= '1' && p[1] <= '0' + kSteps) {
				l = p[0] - '1';
				st = p[1] - '1';
				p += 2;
			}
			p = core::readLocks(
			    p,
			    [](const char* key) {
				    for (int k = 0; k < LK_COUNT; k++)
					    if (!std::strcmp(key, kLockKeys[k]))
						    return k;
				    return std::strcmp(key, "SLIDE") ? -1 : LK_COUNT;  // (lot 0812F)
			    },
			    [&](int k, float v) {
				    if (l < 0 || !std::isfinite(v))
					    return;
				    if (k == LK_COUNT) {  // (lot 0812F, glisse) the step slides
					    L.setGlide(l, st, v > 0.5f);
					    return;
				    }
				    L.set(l, st, k, (lockIsInsert(k) ? core::hasOffset(v) : core::nativeOffset(v)) ? v : lockClamp(k, l, v));  // (lot 0712) the insert's 0..1
			    });
		}
	}

	void status(char* buf, size_t size) const {
		int on = 0;
		for (int l = 0; l < kLanes; l++)
			on += !set.lane(l, LP_MUTE);
		std::snprintf(buf, size, "%s%s  %d lianes  /%d /%d /%d /%d", sceneNow >= 0 ? scene[sceneNow].name : "custom", edited() ? "*" : "", on,
		              set.lane(0, LP_DIV), set.lane(1, LP_DIV), set.lane(2, LP_DIV), set.lane(3, LP_DIV));
	}
};

}  // namespace pushliane
