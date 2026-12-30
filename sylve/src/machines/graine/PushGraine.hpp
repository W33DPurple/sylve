#pragma once
// Push GRAINE — the machine of the samples: play them, tweak them, sequence
// them, launch them at the right moment. Pure C++17, no Rack dependency:
// tests/test_lot1212_graine_*.cpp drive it with the host compiler;
// instruments/Graine.cpp is the Rack module (the jacks, the files, the patch).
//
// Eight SLOTS, a file each (WAV, AIFF, MP3, FLAC, OGG, M4A: Bank.hpp and ReadAny.hpp read it off the audio
// thread, finds its tempo, its attacks, its key). A slot plays in a MODE:
//   ONE       the file (START..END) as a sound; its 16 cue points on the pads
//   LOOP      a loop on Core's tempo (TEMPO: REPITCH = its speed, BEATS = its
//             hits on the tempo, its pitch kept); its 16 cue points jump in it
//   SLICES    its slices on the pads (CUT: ATTACKS, EQUAL, BEAT, HAND)
//   NOTES     played in Core's key on the pads, eight voices, GLIDE
//
// NOTE (the pads, row 8 at the top)
//   row 8          the eight slots: tap = play / launch it (LAUNCH: now, on the
//                  next 1/16, beat, bar, 2 or 4 bars), the slot chosen
//   row 7          choose a slot, silently
//   row 5          stop the slot (on the same grid)
//   rows 1-2       the 16 cue points or slices of the slot chosen (at once);
//                  NOTES: rows 1-4 = the keyboard in Core's key (row 2 = the root)
//   Shift + slot = lock it (GEN passes it by); Delete + slot = the file goes;
//   Duplicate + slot + slot = its settings copied (not its file).
//   PAD (SOURCE 1/3): ONESHOT, GATE (held), LOOP (loops while held),
//   TOGGLE (a tap starts it looping, a tap stops it). CHOKE: a group of slots
//   that silence each other.
// CLIP = the launcher: a column a slot, a row a pattern of the page (Left /
//   Right: A, B, C, D): tap = the slot takes the settings it has in that
//   pattern and is launched (on its grid); tap what plays = stopped.
// Encoders (Note): TUNE START END CUTOFF RESO HOLD DECAY LEVEL of the slot
//   chosen (the LIVE page). Device: SOURCE 1/3 (MODE PAD LAUNCH TEMPO TUNE
//   START END REVERSE), 2/3 (CUT SLICES CHOKE FOLLOW F.BARS GLIDE FINE KEY), 3/3 GRAIN (ON SIZE
//   DENSITY SPRAY PITCH SPEED: 0 = frozen, SPREAD MIX), (moteurs) 5/7 STRETCH, CYCLE, CYC.XF (TEMPO
//   CYCLIC: the old Akai stretch), 6/9 VOICE (TRANSWAV, TAPE, CMI, LM-1, SP1200, DISC, ELASTIC) and TRANSWAV's, 7/9 TAPE's and the
//   converter's, (puces) 9/9 ELASTIC (FORM TIME SIZE FLAT TRACK), (hiphop) 8/9 DISC (MOVE TIME SPAN WEIGHT FADER HAND); a slot in DISC: the touch strip = its record under
//   the finger (Shift + the strip = ENERGY, the strip's elsewhere),
//   FILTRE 1/2 (CUTOFF RESO F.ENV: closes it after the hit, F.DECAY LOWCUT DRIVE
//   CRUSH VEL>FLT), FILTRE 2/2 (TYPE: GRAINE's own or FORET's fourteen kinds,
//   DRV TYPE: SOFT or the hard types, DOWNSMP, EQ LOW, EQ HIGH), AMPLI (ATTACK HOLD on the tempo DECAY LEVEL PAN VEL SEND A
//   SEND B), (lot 7) 2/3 the other envelopes, (lot 20) 3/3 SUSTAIN RELEASE VARY, FX 1/4 ENVOIS, (graine2) 2/4 INSERT and 3/4 INSERT 2 of the slot
//   chosen (an effect of the house, A then B: Shift + encoder 3 shows B; Add
//   Effect opens it), 4/4 SEND/DUCK, MOD (ENERGY, CV IN, CV OUT), PAS,
//   MACHINE, + TRANCHE (the cut by hand).
// Scene buttons: the 32 patterns (the eight slots' settings, the sequence,
//   which slots play): tap = on the next bar, Shift + tap = now, hold = store,
//   Delete + tap = clear, Duplicate + tap = copy, one held + another = chain.
// Shift + Browse (the module): THE FILES; a button of the row above the pads
//   = that file into that slot.
#include "../../core/MachineFreeze.hpp"  // (corrlis) BOUNCE: the loop's length
#include "../../core/ExportRelease.hpp"
#include "../../core/PlayDir.hpp"  // (corrjeu, M9) DIRECTION
#include "../../core/FmtValue.hpp"  // (corr surface) one way to write a value
#include "../Machine.hpp"
#include "../../core/Editor.hpp"  // (graine2) the editor of the panel
#include "../../core/RackXfade.hpp"  // (graine2) the rack crossfader
#include "../../core/GenBar.hpp"
#include "../../core/Bars.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Live.hpp"
#include "../../core/LiveCore.hpp"  // (graine3) PendingMix: Track's mutes on the bar
#include "../../core/ModIn.hpp"
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"
#include "../../core/StepGrammar.hpp"
#include "../../core/StylePages.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#include "../../core/StripDose.hpp"  // (corrjeu) the strip at rest
#include "../../theory/Theory.hpp"
#include "Engine.hpp"
#include "FileGen.hpp"
#include "PadFx.hpp"
#include "Gen.hpp"
#include "../LevelMatch.hpp"  // (corr2 rythme, R14) the soft level of a GEN

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

#include <algorithm>

namespace pushgraine {

using namespace graine;
using push::ButtonColor;
using push::Led;
using push::PushColor;

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// --- the tabs -----------------------------------------------------------------------------
constexpr const char* kTabTitles[core::TAB_COUNT] = {"SOURCE", "FILTER", "AMP", "FX", "MOD", "SEQ", "MACHINE", "+"};
// (graine2) FILTRE 2/2, FX INSERT and INSERT 2; (graine3) SOURCE 4/5 (grain, attacks, levels,
// layers, role), 5/5 LOOP, MOD 2/5 LFO, 3/5 ENV, MACHINE 2/2 (the GEN of files, RESAMPLE's slot).
// (corr surface, B6 / B8 / B9) PAS 1/3 the sequence and the scenes, PAS 2/3 GEN (Style 1, Density 2,
// Target 7, Mutate 8, as every machine), MACHINE one page: Master on 1, RESAMPLE (was MACHINE 1/2, 2/2).
constexpr core::TabSet kTabs = {{9, 2, 3, 4, 5, 3, 1, 1}, "SLICE", kTabTitles};  // (corr surface) "+SLICE": 7 with the "+" (was "+TRANCH" cut)
enum DevPage {
	DP_NONE, DP_SRC1, DP_SRC2, DP_SRC3, DP_SRC4, DP_SRC5, DP_SRC6, DP_SRC7, DP_SRC8, DP_SRC9, DP_FILTRE, DP_FILTRE2, DP_AMPLI, DP_AMPENV, DP_AMPHAND, DP_SENDS, DP_INSERT, DP_INSERT2, DP_DUCK,
	DP_MOD, DP_LFO, DP_MENV, DP_CVIN, DP_CVOUT, DP_PAS, DP_GEN, DP_CHAIN, DP_MACHINE, DP_PLUS,
	DP_COUNT
};
static_assert(DP_COUNT == 29, "twenty-eight pages");
constexpr int kFxSendDuck = 3;  // FX 4/4: SEND/DUCK, the last of FX (the charter, Ultime 4); (graine2) after INSERT, INSERT 2
/// A code of the pages: a param id, a knob of the slot chosen (kKnob + k), or one of the X_.
constexpr int kKnob = 1000;
constexpr int X_STYLE = 2000, X_HANDSEL = 2001, X_HANDPOS = 2002, X_TRKLEN = 2003, X_MUTE = 2004, X_RESSRC = 2005, X_PULSES = 2011, X_ROTATE = 2012;  // (graine2) RESAMPLE's source
constexpr int X_GENFILES = 2006, X_RESDEST = 2007;  // (graine3) the GEN of files, RESAMPLE into a free slot
constexpr int X_RESLEN = 2008;  // (corr flux F7) RESAMPLE's length
constexpr int X_LIBERTE = 2009;
constexpr int X_RESMUTE = 2010, X_LAST = X_ROTATE;  // (lot1512 resample, nuit) RES.MUTE: the machine taken plays on muted  // (corr surface, B9) LIBERTE read on the GEN page (set by Shift + New + enc 8)
/// (graine3) GEN FILES: GEN draws no file, a file for the empty slots, or for all (but those locked).
enum GenFiles { GF_OFF, GF_EMPTY, GF_ALL, GF_COUNT };
constexpr const char* kGenFilesNames[GF_COUNT] = {"OFF", "EMPTY", "ALL"};
enum ResDest { RD_SEL, RD_FREE, RD_COUNT };  // (graine3) RESAMPLE into the slot shown / the first free one
constexpr const char* kResDestNames[RD_COUNT] = {"SLOT", "FREE"};
/// (corr flux F7, analyse finale G40) RESAMPLE's length, as BOUNCE's: FREE (until
/// Record again) or 1 to 16 bars; 4 bars by default (as before: absent = 4).
enum ResLen { RL_FREE, RL_1, RL_2, RL_4, RL_8, RL_16, RL_COUNT };
constexpr int kResLenBars[RL_COUNT] = {0, 1, 2, 4, 8, 16};
constexpr const char* kResLenNames[RL_COUNT] = {"FREE", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars"};
/// (graine2) Where RESAMPLE takes its sound (as RECOLTE, recolte/Sources.hpp): GRAINE's own
/// output (as before), Core's master, the master without GRAINE, the IN jacks, slot 1..16.
// (lot1512 resample, nuit) + RECOLTE's tracks (REC T1-T8, core::recolteTrackTap,
// a muted one too) and Core's returns (BUS A-D, core::busTap), after the slots:
// the saved numbers of before never move.
enum ResSource { RS_OWN, RS_MASTER, RS_MINUS, RS_IN, RS_SLOT1, RS_REC1 = RS_SLOT1 + 16, RS_BUS1 = RS_REC1 + 8, RS_COUNT = RS_BUS1 + 4 };
constexpr float kResGateVolts = 0.3f;  // Shift + Record: it starts when the source goes over (-30 dB of 10 V)
enum ChainCtl { CH_NEXT, CH_BARS, CH_COUNT };
constexpr const char* kChainCtlNames[CH_COUNT] = {"Next", "Bars"};
constexpr int kPageSlots[DP_COUNT][push::kEncoders] = {
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{kKnob + K_MODE, kKnob + K_PADMODE, kKnob + K_LAUNCH, kKnob + K_SYNC, kKnob + K_TUNE, kKnob + K_START, kKnob + K_END, kKnob + K_REVERSE},
	{kKnob + K_CUT, kKnob + K_SLICES, kKnob + K_CHOKE, kKnob + K_FOLLOW, kKnob + K_FBARS, kKnob + K_GLIDE, kKnob + K_FINE, kKnob + K_KEYFIT},
	{kKnob + K_GRAIN, kKnob + K_GSIZE, kKnob + K_GDENS, kKnob + K_GSPRAY, kKnob + K_GPITCH, kKnob + K_GSPEED, kKnob + K_GSPREAD, kKnob + K_GMIX},
	{kKnob + K_GWIN, kKnob + K_GDEV, kKnob + K_GREV, kKnob + K_THRESH, kKnob + K_LEVELS, kKnob + K_LAYER, kKnob + K_ROLE, -1},  // (graine3) SOURCE 4/5
	{kKnob + K_LOOPDIR, kKnob + K_LSTART, kKnob + K_LXFADE, kKnob + K_CUEMODE, kKnob + K_STRETCH, kKnob + K_CYCLEN, kKnob + K_CYCXF, -1},  // (graine3) SOURCE 5 LOOP; (moteurs) STRETCH, CYCLIC
	{kKnob + K_VKIND, kKnob + K_WPOS, kKnob + K_WSCAN, kKnob + K_WSMTH, kKnob + K_WEVEN, -1, -1, -1},  // (moteurs) SOURCE 6/7 VOICE, TRANSWAV
	{kKnob + K_TSOFT, kKnob + K_TWOW, kKnob + K_TTONE, kKnob + K_TLEN, kKnob + K_CRATE, kKnob + K_CIN, kKnob + K_CFILT, kKnob + K_CTRACK},  // (moteurs) 7/8 TAPE, CMI / LM-1 / SP1200
	{kKnob + K_DMOVE, kKnob + K_DTIME, kKnob + K_DSPAN, kKnob + K_DWEIGHT, kKnob + K_DFADER, kKnob + K_DHAND, -1, -1},  // (hiphop) 8/9 DISC
	{kKnob + K_EFORM, kKnob + K_ETIME, kKnob + K_ESIZE, kKnob + K_EFLAT, kKnob + K_ETRACK, -1, -1, -1},  // (puces) 9/9 ELASTIC
	{kKnob + K_CUTOFF, kKnob + K_RESO, kKnob + K_FENV, kKnob + K_FDECAY, kKnob + K_LOWCUT, kKnob + K_DRIVE, kKnob + K_CRUSH, kKnob + K_VELFLT},
	{kKnob + K_FTYPE, kKnob + K_DTYPE, kKnob + K_DOWNSMP, kKnob + K_EQLOW, kKnob + K_EQHIGH, kKnob + K_DPLACE, kKnob + K_FOLD, kKnob + K_FLDTYPE},  // (graine2) FILTRE 2/2; (29/12) 6 to 8
	{kKnob + K_ATTACK, kKnob + K_HOLD, kKnob + K_DECAY, kKnob + K_LEVEL, kKnob + K_PAN, kKnob + K_VEL, kKnob + K_SENDA, kKnob + K_SENDB},
	// (lot 7) AMPLI 2/2: the other envelopes, the same settings as on FILTRE 1/2 and MOD 3/5
	{kKnob + K_FDECAY, kKnob + K_FENV, kKnob + K_PEDEC, kKnob + K_PEAMT, kKnob + K_MEATT, kKnob + K_MEDEC, kKnob + K_MEAMT, kKnob + K_MEDEST},
	{kKnob + K_SUST, kKnob + K_REL, kKnob + K_VARY, kKnob + K_FATT, kKnob + K_FSUS, kKnob + K_FREL, -1, -1},  // (29/12) 4 to 6; (lot 20) AMP 3/3: a note held, and what no two hits have alike
	{P_LEVEL, P_SENDA, P_SENDB, P_SENDC, P_SENDD, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},  // (graine2) FX 2/4 INSERT of the slot chosen (core/Insert.hpp)
	{-1, -1, -1, -1, -1, -1, -1, -1},  // FX 3/4 INSERT 2
	{P_SENDA, P_SENDB, -1, P_DUCK, -1, -1, P_DUCKREL, -1},
	{P_ENERGY, P_NRG_SEQ, P_NRG_FLT, -1, -1, -1, -1, -1},
	{kKnob + K_L1RATE, kKnob + K_L1SHAPE, kKnob + K_L1DEST, kKnob + K_L1AMT, kKnob + K_L2RATE, kKnob + K_L2SHAPE, kKnob + K_L2DEST, kKnob + K_L2AMT},  // (graine3) MOD 2/5 LFO
	{kKnob + K_L1SYNC, kKnob + K_L2SYNC, kKnob + K_MEATT, kKnob + K_MEDEC, kKnob + K_MEDEST, kKnob + K_MEAMT, kKnob + K_PEAMT, kKnob + K_PEDEC},  // MOD 3/5 ENV
	{-1, -1, -1, -1, -1, -1, -1, -1},  // CV IN: the jacks
	{-1, -1, -1, -1, -1, -1, -1, -1},  // CV OUT
	{P_SEQ, X_TRKLEN, X_MUTE, X_PULSES, P_XFADE, P_XA, P_XB, X_ROTATE},  // (corrjeu) 4, 8: the Euclid of the slot  // (corr surface) + the scenes' crossfade (was MACHINE 1/2)
	{X_STYLE, P_GENDENS, X_GENFILES, -1, -1, X_LIBERTE, P_GENTARGET, P_MUTAMT},  // (corr surface) PAS 2/3 GEN, as every machine
	{-1, -1, -1, -1, -1, -1, -1, -1},  // CHAIN: Next, Bars
	{P_LEVEL, X_RESSRC, X_RESDEST, X_RESLEN, X_RESMUTE, -1, -1, -1},  // (corr surface) Master on 1 (also FX 1/4), RESAMPLE ; (corr flux F7) RES.LEN
	{kKnob + K_CUT, kKnob + K_SLICES, kKnob + K_START, kKnob + K_END, X_HANDSEL, X_HANDPOS, -1, -1},
};
/// LIVE's own eight (Note): the slot chosen.
constexpr int kLiveOwn[push::kEncoders] = {K_TUNE, K_START, K_END, K_CUTOFF, K_RESO, K_HOLD, K_DECAY, K_LEVEL};

// --- MOD, LIVE: the table of the settings -------------------------------------------------------
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	if (page <= 0 || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders || el != 0)
		return false;
	int id = kPageSlots[page][enc];
	if (id < 0 || id >= P_COUNT)
		return false;
	if (page == DP_DUCK && (id == P_SENDA || id == P_SENDB))
		return false;  // the same keys as ENVOIS: listed once
	const ParamDef& d = param(id);
	char key[24];
	controlKey(id, key, sizeof(key));
	m.set(key, "", d.shortName, id, d.min, d.max, stepped(id));
	return true;
}
enum Natural { NAT_TRIG, NAT_ENV, NAT_COUNT };
inline const core::CvNatural* naturals() {
	static const core::CvNatural n[NAT_COUNT] = {{"@TRIG", "TRIG", core::CV_GATE}, {"@ENV", "LEVEL", core::CV_UNI}};
	return n;
}
/// (graine3, point 11; the charter, Ultime 6) MOD and LIVE targets beyond the
/// params, after all of before (saved by key: none moves): each slot's insert
/// dose ("3_insdose") and its five main settings (encoders 4-8 of INSERT,
/// "3_ins4".."3_ins8", the effect's own, as FORET's tracks).
constexpr int kInsModRef = 4096;  // + slot * kInsModPer + n (0 = the dose, 1..5 the main settings)
constexpr int kInsModPer = 1 + core::kInsertMain;
constexpr int kInsModCount = kSlots * kInsModPer;
inline bool insModRef(int ref, int& slot, int& n) {
	if (ref < kInsModRef || ref >= kInsModRef + kInsModCount)
		return false;
	slot = (ref - kInsModRef) / kInsModPer;
	n = (ref - kInsModRef) % kInsModPer;
	return true;
}
/// (corrmod) ... and each slot's own knobs ("3_CUTOFF"), after all of before: those
/// with a course (a choice, a count stay the hand's), and REVERSE.
constexpr int kKnobMod = 8192;  // + slot * K_COUNT + knob
inline int knobModRef(int slot, int k) { return kKnobMod + slot * K_COUNT + k; }
inline bool knobModOf(int ref, int& slot, int& k) {
	if (ref < kKnobMod || ref >= kKnobMod + kSlots * K_COUNT)
		return false;
	slot = (ref - kKnobMod) / K_COUNT;
	k = (ref - kKnobMod) % K_COUNT;
	return true;
}
/// (29/12) The settings of the fold that no page of the Push has: the mouse's, and MOD's.
constexpr int kMouseKnobs[4] = {K_FSYM, K_FLEVEL, K_FVEL, K_FPLACE};
inline bool knobModable(int k) { return k == K_REVERSE || (!knobStepped(k) && k != K_THRESH); }
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 1, describeControl);
		t.setNaturals(naturals(), NAT_COUNT, false);
		core::ModTarget m;
		for (int sl = 0; sl < kSlots; sl++) {
			char key[16], pre[4], name[12];
			std::snprintf(pre, sizeof(pre), "%d", sl + 1);
			std::snprintf(key, sizeof(key), "%d_insdose", sl + 1);
			m.set(key, pre, "Dose", kInsModRef + sl * kInsModPer, 0.f, 1.f, false);
			t.add(m, core::TAB_FX, DP_INSERT);
			for (int n = 0; n < core::kInsertMain; n++) {
				std::snprintf(key, sizeof(key), "%d_ins%d", sl + 1, n + 4);
				std::snprintf(name, sizeof(name), "Ins %d", n + 4);
				m.set(key, pre, name, kInsModRef + sl * kInsModPer + 1 + n, 0.f, 1.f, false);
				t.add(m, core::TAB_FX, DP_INSERT);
			}
		}
		for (int sl = 0; sl < kSlots; sl++)
			for (int page = 1; page < DP_PLUS; page++)
				for (int e = 0; e < push::kEncoders; e++) {
					const int k = kPageSlots[page][e] - kKnob;
					if (k < 0 || k >= K_COUNT || !knobModable(k))
						continue;
					char key[24], pre[4];
					std::snprintf(pre, sizeof(pre), "%d", sl + 1);
					std::snprintf(key, sizeof(key), "%d_%s", sl + 1, kKnobKeys[k]);
					m.set(key, pre, knob(k).shortName, knobModRef(sl, k), k == K_FENV ? 0.f : knob(k).min, knob(k).max, knobStepped(k));
					m.wideMin = knob(k).min;  // FENV keeps the old offsets and floor until set below zero
					t.add(m, kTabs.tabOf(page), page);
				}
		for (int sl = 0; sl < kSlots; sl++)  // (29/12)
			for (int k : kMouseKnobs) {
				if (!knobModable(k))
					continue;
				char key[24], pre[4];
				std::snprintf(pre, sizeof(pre), "%d", sl + 1);
				std::snprintf(key, sizeof(key), "%d_%s", sl + 1, kKnobKeys[k]);
				m.set(key, pre, knob(k).shortName, knobModRef(sl, k), knob(k).min, knob(k).max, false);
				t.add(m, core::TAB_FILTRE, DP_FILTRE2);
			}
		return &t;
	}();
	return *table;
}

// --- (graine2) the editor of the panel (the charter, section 10) -----------------------------------
// Elements = the eight slots ("1".."8"). The refs: a param P_ (the whole machine)
// is its id; a knob of slot s is kEditKnob + s * K_COUNT + k; then a track's
// LENGTH and MUTE, the GEN style, the chain of the pattern that plays.
constexpr int kEditKnob = 64;
static_assert(P_COUNT <= kEditKnob, "the params before the knobs");
constexpr int kEditTrkLen = kEditKnob + kSlots * K_COUNT;
constexpr int kEditMute = kEditTrkLen + kSlots;
constexpr int kEditStyle = kEditMute + kSlots;
constexpr int kEditChain = kEditStyle + 1;
constexpr int kEditResSrc = kEditChain + CH_COUNT;  // (graine2) RESAMPLE's source
constexpr int kEditGenFiles = kEditResSrc + 1;  // (graine3) GEN of the files
constexpr int kEditResDest = kEditGenFiles + 1;  // (graine3) RESAMPLE's slot
constexpr int kEditResLen = kEditResDest + 1;  // (corr flux F7) RESAMPLE's length
constexpr int kEditResMute = kEditResLen + 1;  // (lot1512 resample, nuit)
constexpr int kEditEnd = kEditResMute + 1;
static_assert(kEditEnd <= core::kEditValuesMax, "the editor's refs fit");
/// The buttons of the panel's editor: what the Push does by a button (arg = the slot shown).
enum EditorAction { EA_PLAY = 1, EA_STOP, EA_GEN, EA_MUTATE, EA_ANCHOR, EA_RESAMPLE, EA_USER_SAVE, EA_TAKE, EA_DROP, EA_SLOTMUTE, EA_SLOTSOLO, EA_COUNT };
inline void editorBuild(core::EditorTable& t) {
	t.build(kTabs, kSlots, [](int page, int enc, int el, core::EditCell& c) {
		if (page <= 0 || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders)
			return false;
		char key[24], pre[4];
		std::snprintf(pre, sizeof(pre), "%d", el + 1);
		if (page == DP_CHAIN) {
			if (enc >= CH_COUNT)
				return false;
			if (enc == CH_NEXT)
				c.t.set("CHAIN_NEXT", "", kChainCtlNames[enc], kEditChain + enc, -1.f, static_cast<float>(kScenes - 1), true);
			else
				c.t.set("CHAIN_BARS", "", kChainCtlNames[enc], kEditChain + enc, 1.f, static_cast<float>(core::kChainBarsMax), true);
			c.def = enc == CH_NEXT ? -1.f : 1.f;
			c.turned = true;
			return true;
		}
		const int code = kPageSlots[page][enc];
		if (code >= kKnob && code < kKnob + K_COUNT) {
			const int k = code - kKnob;
			const KnobDef& d = knob(k);
			std::snprintf(key, sizeof(key), "%d_%s", el + 1, kKnobKeys[k]);
			c.t.set(key, pre, d.shortName, kEditKnob + el * K_COUNT + k, d.min, d.max, knobStepped(k));
			c.def = d.def;
			c.turned = knobStepped(k) && d.max - d.min > 15.f;
			return true;
		}
		if (code == X_TRKLEN) {
			std::snprintf(key, sizeof(key), "%d_TRKLEN", el + 1);
			c.t.set(key, pre, "Length", kEditTrkLen + el, 1.f, static_cast<float>(kStepsMax), true);
			c.def = 16.f;
			c.turned = true;
			return true;
		}
		if (code == X_MUTE) {
			std::snprintf(key, sizeof(key), "%d_TRKMUTE", el + 1);
			c.t.set(key, pre, "Mute", kEditMute + el, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		}
		if (code == X_RESSRC) {
			c.t.set("RES_SOURCE", "", "Res.Src", kEditResSrc, 0.f, static_cast<float>(RS_COUNT - 1), true);
			c.def = 0.f;
			return true;
		}
		if (code == X_STYLE) {
			c.t.set("GEN_STYLE", "", "Style", kEditStyle, 0.f, static_cast<float>(GS_COUNT - 1), true);
			c.def = 0.f;
			return true;
		}
		if (code == X_GENFILES) {  // (graine3)
			c.t.set("GEN_FILES", "", "Gen.File", kEditGenFiles, 0.f, static_cast<float>(GF_COUNT - 1), true);
			c.def = 0.f;
			return true;
		}
		if (code == X_RESDEST) {  // (graine3)
			c.t.set("RES_DEST", "", "Res.Dst", kEditResDest, 0.f, static_cast<float>(RD_COUNT - 1), true);
			c.def = 0.f;
			return true;
		}
		if (code == X_RESLEN) {  // (corr flux F7)
			c.t.set("RES_LENGTH", "", "Res.Len", kEditResLen, 0.f, static_cast<float>(RL_COUNT - 1), true);
			c.def = static_cast<float>(RL_4);
			return true;
		}
		if (code == X_RESMUTE) {  // (lot1512 resample, nuit)
			c.t.set("RES_MUTE", "", "Res.Mute", kEditResMute, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		}
		if (!describeControl(page, enc, 0, c.t))
			return false;
		c.def = param(c.t.ref).def;
		return true;
	});
	for (int i = 0; i < kSlots; i++) {
		char n[4];
		std::snprintf(n, sizeof(n), "%d", i + 1);
		t.setElement(i, n);
	}
	t.setPage(DP_INSERT, core::EP_INSERT, "FX:INSERT");
	t.setPage(DP_INSERT2, core::EP_INSERT2, "FX:INSERT 2");
	t.setPage(DP_CVIN, core::EP_CVIN, "MOD:CV IN");
	t.setPage(DP_CVOUT, core::EP_CVOUT, "MOD:CV OUT");
	t.setPage(DP_CHAIN, core::EP_CELLS, "SEQ:CHAIN");
	for (int el = 0; el < kSlots; el++)  // (29/12)
		for (int n = 0; n < 4 && t.count < core::kEditCellsMax; n++) {
			const int k = kMouseKnobs[n];
			const KnobDef& d = knob(k);
			char key[24], pre[4];
			std::snprintf(pre, sizeof(pre), "%d", el + 1);
			std::snprintf(key, sizeof(key), "%d_%s", el + 1, kKnobKeys[k]);
			core::EditCell c;
			c.t.set(key, pre, d.shortName, kEditKnob + el * K_COUNT + k, d.min, d.max, knobStepped(k));
			c.t.page = c.page = DP_FILTRE2;
			c.t.tab = static_cast<int8_t>(core::TAB_FILTRE);
			c.enc = static_cast<int8_t>(n);
			c.element = static_cast<int8_t>(el);
			c.def = d.def;
			if (c.t.stepped)
				c.kind = core::EK_SWITCH;
			t.c[t.count++] = c;
		}
	t.linkMods(modTable());
}

/// The colour of slot `s` (its pads, its column, the panel).
inline PushColor slotHue(int s) {
	static const PushColor c[kSlots] = {PushColor::Orange, PushColor::Yellow, PushColor::Lime, PushColor::Green,
	                                    PushColor::Turquoise, PushColor::Blue, PushColor::Purple, PushColor::Magenta};
	return c[clampi(s, 0, kSlots - 1)];
}
inline PushColor slotDim(int s) { return push::dark(slotHue(s)); }

// --- the patch's text ------------------------------------------------------------------------------
inline void soundText(const Sound& s, int i, const char* tag, std::string& out) {
	char b[32];
	std::snprintf(b, sizeof(b), "%s %d %d", tag, i, s.lock ? 1 : 0);
	out += b;
	for (int k = 0; k < K_COUNT; k++) {
		std::snprintf(b, sizeof(b), " %s=%.6g", kKnobKeys[k], static_cast<double>(s.k[k]));
		out += b;
	}
	if (s.handMoved()) {  // (graine3) up to 64 cuts: the 16 of before, then the others
		int last = kCues;
		for (int c = kCues; c < kSlicesMax; c++)
			if (s.hand[c] != handDefault(c))
				last = c + 1;
		out += " HAND=";
		for (int c = 0; c < last; c++) {
			std::snprintf(b, sizeof(b), c ? ",%u" : "%u", static_cast<unsigned>(s.hand[c]));
			out += b;
		}
	}
	out += "\n";
}
/// Reads "<lock> KEY=v ..." into `s` (a key not known is passed by: patches of later versions).
inline void soundRead(Sound& s, const char* p) {
	s = Sound();
	char* end = nullptr;
	s.lock = std::strtol(p, &end, 10) != 0;
	p = end;
	while (*p && *p != '\n') {
		while (*p == ' ')
			p++;
		const char* eq = p;
		while (*eq && *eq != '=' && *eq != ' ' && *eq != '\n')
			eq++;
		if (*eq != '=') {
			p = eq;
			continue;
		}
		char key[16] = {};
		size_t n = static_cast<size_t>(eq - p);
		std::memcpy(key, p, n < sizeof(key) - 1 ? n : sizeof(key) - 1);
		p = eq + 1;
		if (!std::strcmp(key, "HAND")) {
			for (int c = 0; c < kSlicesMax && *p && *p != ' ' && *p != '\n'; c++) {
				long v = std::strtol(p, &end, 10);
				if (end == p)
					break;
				s.hand[c] = static_cast<uint16_t>(v < 0 ? 0 : (v > 65535 ? 65535 : v));
				p = end;
				if (*p == ',')
					p++;
			}
			continue;
		}
		double v = std::strtod(p, &end);
		if (end == p)
			continue;
		p = end;
		int k = knobOfKey(key);
		if (k >= 0)
			s.k[k] = clampKnob(k, static_cast<float>(v));
	}
}
inline void kitText(const Kit& kit, const char* tag, std::string& out) {
	for (int i = 0; i < kSlots; i++)
		soundText(kit.slot[i], i, tag, out);
}
/// A track: "<tag> <t> <length> <mute>" then each step on, "i:vel,cue,smp,prob,cond,retrig,len,k0,v0,k1,v1"
/// (lot2012 graine3) then, only for a step that has them, ",k2,v2,..,k5,v5,micro,slide" (absent = none).
inline void trackText(const Track& t, int i, const char* tag, std::string& out) {
	char b[192];
	std::snprintf(b, sizeof(b), "%s %d %d %d", tag, i, t.length, t.mute ? 1 : 0);
	out += b;
	for (int s = 0; s < kStepsMax; s++) {
		const Step& p = t.step[s];
		if (!p.on())
			continue;
		std::snprintf(b, sizeof(b), " %d:%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", s, p.vel, p.cue, p.smp, p.prob, p.cond, p.retrig, p.len, p.lockK[0], p.lockV[0],
		              p.lockK[1], p.lockV[1]);
		out += b;
		bool more = p.micro != 0 || p.slide != 0;  // (lot2012 graine3)
		for (int k = 2; k < kStepLocks; k++)
			more = more || p.lockK[k] != 0xFF;
		if (more) {
			for (int k = 2; k < kStepLocks; k++) {
				std::snprintf(b, sizeof(b), ",%d,%d", p.lockK[k], p.lockV[k]);
				out += b;
			}
			std::snprintf(b, sizeof(b), ",%d,%d", p.micro, p.slide);
			out += b;
		}
	}
	out += "\n";
}
inline void trackRead(Track& t, const char* p) {
	t = Track();
	char* end = nullptr;
	long len = std::strtol(p, &end, 10);
	p = end;
	t.length = static_cast<uint8_t>(len < 1 ? 16 : (len > kStepsMax ? kStepsMax : len));
	t.mute = std::strtol(p, &end, 10) != 0;
	p = end;
	while (*p && *p != '\n') {
		while (*p == ' ')
			p++;
		long s = std::strtol(p, &end, 10);
		if (end == p || *end != ':')
			break;
		p = end + 1;
		constexpr int kVals = 7 + 2 * kStepLocks + 2;  // (lot2012 graine3) 11 before
		long v[kVals] = {0, -1, -1, 100, 0, 1, 0};
		for (int k = 0; k < kStepLocks; k++) {
			v[7 + 2 * k] = 0xFF;
			v[8 + 2 * k] = 0;
		}
		v[kVals - 2] = v[kVals - 1] = 0;
		for (int k = 0; k < kVals; k++) {
			long x = std::strtol(p, &end, 10);
			if (end == p)
				break;
			v[k] = x;
			p = end;
			if (*p == ',')
				p++;
			else
				break;
		}
		while (*p && *p != ' ' && *p != '\n')
			p++;
		if (s < 0 || s >= kStepsMax)
			continue;
		Step& q = t.step[s];
		q.vel = static_cast<uint8_t>(clampi(static_cast<int>(v[0]), 0, 127));
		q.cue = static_cast<int8_t>(clampi(static_cast<int>(v[1]), -1, 63));
		q.smp = static_cast<int8_t>(clampi(static_cast<int>(v[2]), -1, kSlots - 1));
		q.prob = static_cast<uint8_t>(clampi(static_cast<int>(v[3]), 0, 100));
		q.cond = static_cast<uint8_t>(clampi(static_cast<int>(v[4]), 0, core::kTrigConds - 1));
		q.retrig = static_cast<uint8_t>(clampi(static_cast<int>(v[5]), 1, 8));
		q.len = static_cast<uint8_t>(clampi(static_cast<int>(v[6]), 0, kStepsMax));
		for (int k = 0; k < kStepLocks; k++) {
			int lk = static_cast<int>(v[7 + 2 * k]);
			q.lockK[k] = static_cast<uint8_t>(lockKnown(lk) ? lk : 0xFF);
			q.lockV[k] = static_cast<uint16_t>(clampi(static_cast<int>(v[8 + 2 * k]), 0, 766));
		}
		q.micro = static_cast<int8_t>(clampi(static_cast<int>(v[kVals - 2]), -kMicroMax, kMicroMax));
		q.slide = v[kVals - 1] != 0 ? 1 : 0;
	}
}
inline void seqText(const Seq& q, const char* tag, std::string& out) {
	for (int t = 0; t < kSlots; t++)
		if (!q.track[t].empty() || q.track[t].length != 16 || q.track[t].mute)
			trackText(q.track[t], t, tag, out);
}

/// What the Push's lower buttons ask the panel (the facade's keys).
enum PanelAction { PA_MUTATE = 0, PA_GEN = 100 };

struct Surface {
	Settings set;          // the controls (the module's params)
	Settings played;       // as they play (MOD over them)
	Kit kit;               // the eight slots' settings
	Seq seq;               // the sequence (step 2)
	graine::Scene scene[kScenes];
	int sceneNow = -1, queued = -1;
	int sel = 0;           // the slot chosen (the encoders edit it)
	enum View { V_PLAY, V_LAUNCH, V_STEPS, V_TRACK };  // (graine3) V_TRACK: the console
	int view = V_PLAY;
	// (graine3) Track: the row above the pads = the eight slots (Shift / Mute
	// held = mute, Solo held = solo, on the bar while it plays); the encoders =
	// the console of the eight slots (Track again: LEVEL, PAN, SEND A, SEND B).
	enum Console { CK_LEVEL, CK_PAN, CK_SENDA, CK_SENDB, CK_COUNT };
	int consoleKind = CK_LEVEL;
	uint8_t slotMute = 0, slotSolo = 0;
	livecore::PendingMix mutesAsked;
	bool muteHeld = false, soloHeld = false;
	int launchPage = 0;    // CLIP: the patterns A, B, C, D
	bool shift = false, deleteHeld = false, duplicateHeld = false;
	bool running = false;
	bool dirty = false;
	bool stripTouched = false;
	int discSlot = -1;       // (hiphop) the slot whose record is under the finger, -1 = none
	float discRef = -1.f;    // where the finger landed
	bool engineFrozen = false;
	uint32_t swaps = 0;  // (corrlis) a file came or went: the tape of BOUNCE is not the sound any more
	/// (corrlis) BOUNCE: the tracks heard come round together, over the passes of their
	/// A:B conditions; 0 = no step plays (`most`: where the measure stops).
	int64_t freezeLoopTicks(int64_t most) const {
		if (now()[P_SEQ] <= 0.5f)
			return 0;
		int64_t all = 0;
		for (const Track& tr : seq.track) {
			if (tr.mute)
				continue;
			const int len = tr.length < 1 ? 16 : tr.length;
			int64_t passes = 1;
			bool any = false;
			for (int i = 0; i < len && i < kStepsMax; i++)
				if (tr.step[i].on()) {
					int a = 1, b = 1;
					core::trigCondRatio(tr.step[i].cond, a, b);
					passes = core::freezeLcm(passes, b, 840);
					any = true;
				}
			if (any)
				all = core::freezeLcm(all, len * passes * machine::kTicksPerStep, most);
		}
		return all;
	}
	float rackOffset = 0.f;
	int touched = -1;
	float sceneHeld[kScenes] = {};
	bool sceneFull[kScenes] = {};
	bool sceneDown[kScenes] = {}, sceneStored[kScenes] = {}, sceneTaken[kScenes] = {}, sceneTurned[kScenes] = {};
	core::SceneChain<kScenes> sceneChain;
	int64_t chainOrigin = -1;
	graine::Scene sceneBefore[kScenes];
	int nowBefore[kScenes] = {};
	int64_t tickNow = 0;
	int devPage = 0;
	core::TabNav nav;
	core::Guide guide;
	core::Live liveSet;
	core::ModIn mod;
	core::EditorLink editor;  // (graine2) the panel's editor
	bool userSaveAsked = false;  // (graine2) USER of the panel: the module saves into the bank
	/// (graine2) The bank (User, the charter section 5): the eight slots' settings,
	/// their steps, their inserts and the machine's params. The files are the
	/// module's (their paths, UI thread). userSnap: copied on the audio thread
	/// when User is pressed; userIn: decoded on the UI thread, taken by userApply.
	struct UserSnap {
		Kit kit;
		Seq seq;
		core::InsertState ins[kSlots];
		float v[P_COUNT] = {};
		uint32_t fileWas[kSlots] = {};  // userIn: the slots' files before it (fileId), for the Undo
	};
	UserSnap userSnap, userIn;
	/// Slots whose file was not found where the patch or the bank said (a bit a
	/// slot; UI thread sets, the audio thread says it once on the display).
	std::atomic<int> filesMissing{0};
	core::ModLfo routeLfo;
	core::GenBar genBar;
	// The key of Core (the module sets them at each tick).
	int root = 0;
	const theory::Scale* scale = &theory::mood(0);
	// The sound.
	graine::Engine engine;
	graine::Loader loader;
	// The starter is heard only by a hit. It is never a file, a take or a GEN candidate.
	SlotBuf starter;
	bool starterOn = false;
	bool canHit(int s) const {
		if (has(s)) return true;
		return starterOn && s >= 0 && s < kSlots && !buf[s] && !fileId[s].load(std::memory_order_relaxed)
			&& !(filesMissing.load(std::memory_order_relaxed) & (1 << s));
	}
	bool prepareHit(int s) {
		if (!canHit(s)) return false;
		if (!has(s)) engine.buf[s] = &starter;
		return true;
	}
	SlotBuf* buf[kSlots] = {};       // what each slot plays (the audio thread's)
	// (graine2) Browse's preview: the first seconds of the file shown, played once
	// at half level beside the machine (not into RESAMPLE); prevStop = let it go.
	SlotBuf* prevBuf = nullptr;
	SlotBuf* prevOld = nullptr;  // done with, not yet given back
	double prevPos = 0.0;
	bool prevStop = false;
	bool prevAllowed = true;  // FILES is open and PRV on (the module says it)
	SlotBuf* retired[kSlots] = {};   // replaced, freed once no voice reads it
	// (graine3) LAYERS: the slots' other files (index slot + kSlots x layer in the loader).
	SlotBuf* lay[kSlots][kLayers - 1] = {};
	SlotBuf* layRetired[kSlots][kLayers - 1] = {};
	/// Loader indices emptied by Delete (the module forgets their paths; UI thread clears).
	std::atomic<uint32_t> dropped{0};
	bool unloadAsk[kSlots] = {};
	bool layOff[kSlots][kLayers - 1] = {};  // (corr 2212) a layer the set recalled has not
	float sampleRate = 48000.f;
	float bpm = 120.f;
	float swing = 0.f;
	float duckIn = 0.f;              // the side-chain bus's kick, this sample (the module)
	int trigLeft = 0;
	uint32_t hits = 0;
	float lastVel = 0.f;  // (corr flux F10) the velocity of the last hit: VEL of the routes
	float lastSemis = 0.f;  // (corr2 flux F2) its pitch (semitones played): NOTE of the routes
	// The launches waiting for their grid (one per slot: the last asked).
	struct Ask {
		bool on = false;
		bool stop = false;
		Hit hit;
		// CLIP: the pattern tapped (-1 = none), its settings and its grid, taken when it lands:
		// what plays kept them no longer than the tap.
		int from = -1, q = -1;
		Sound sound;
		core::InsertState ins;
	};
	Ask ask[kSlots];
	int clipOf[kSlots];              // the pattern whose settings the slot took last (CLIP), -1
	int64_t launchedAt[kSlots];      // the tick a slot was launched on (FOLLOW), -1
	bool restartOnStart = false;     // launched while stopped: on the tempo when Core starts
	// The pads.
	bool padDownNow[push::kPadRows][push::kPadCols] = {};
	push::NotePlaces places;  // (clavier) the pads that hold a note of a MIDI keyboard
	int8_t noteSlot[push::kPadRows][push::kPadCols] = {};  // the slot each one plays
	int dupFrom = -1;
	int dupStep = -1, dupStepTrack = -1;  // (uifin) STEPS: the step Duplicate copies
	int handSel = 1;                 // + TRANCHE: the slice whose start the hand moves
	int cuePage = 0;                 // (graine3) rows 1-4: slices 1-32 or 33-64 (Octave)
	int penPage = 0;                 // STEPS, rows 1-2: the pen's slices, 16 a page (Octave)
	int noteOct = 0;                 // (graine3) NOTES: the octave of the keyboard (Octave)
	// (step 2) The sequence: STEPS (Clip twice) shows the track of the slot chosen.
	int seqPage = 0;                 // steps 1-32, 33-64, 65-96, 97-128 (graine2: four pages)
	int8_t penCue[kSlots];           // the cue a new step plays (-1 = the slot's own)
	int stepHeld = -1;               // the step held (STEPS), -1
	bool stepTurned = false, stepWasOn = false;
	int seqPos[kSlots];              // the step each track plays, -1
	bool condPre[kSlots] = {true, true, true, true, true, true, true, true};
	bool rackFill = false;           // Session: Accent held (FILL of the conditions)
	uint32_t seqHits = 0;            // the steps played (tests)
	// CV OUT.
	float cvOut[core::kCvOuts] = {};
	core::CvFrame cvFrame;
	// GEN (step 3).
	int genStyle = GS_FOREST;
	uint32_t genSeed = 0x6A3E91C5u;
	/// (lot2012 mesure2) The meter (core::meter::Id) GEN last wrote the sequence in, -1 =
	/// none since the machine was made (read as 4/4): GEN keeps each track's bars. Not saved.
	int8_t genMeter = -1;
	int genMeterWas() const { return genMeter < 0 ? 0 : genMeter; }
	bool newHeld = false, newUsed = false;
	core::StylePager genPager;
	Kit anchorKit;               // what the last GEN made (Delete + New, the rack's ANCHOR)
	Seq anchorSeq;
	bool anchorSet = false;
	int targetAsk = -1;          // the rack's target for the next GEN (GenTarget), -1 = TARGET
	// (step 4) RESAMPLE: Record = GRAINE's own output (after MASTER) into the
	// slot chosen, from the next bar, four bars (stopped: until Record again,
	// 60 s at most). The buffer is made on the UI thread beforehand
	// (prepareResample), handed back there when full (takeResample).
	static constexpr float kResMaxSeconds = 60.f;
	static constexpr int kResBars = 4;  // (corr flux F7) the default of resLen (RL_4)
	struct ResDone {
		SlotBuf* b = nullptr;
		int slot = 0;
		float bpm = 0.f;
		int bars = 0;
		int barTicks = 96;  // of the rack's meter
	};
	std::atomic<SlotBuf*> resSpare{nullptr};
	SpscQueue<ResDone, 4> resDone;
	SlotBuf* resNow = nullptr;
	SlotBuf* resKeep = nullptr;  // a take cancelled: its buffer kept for the next (never freed on the audio thread)
	int resSlot = -1;
	bool resArmed = false, resRecording = false;
	int resFrames = 0;
	// (graine2) Its source (RS_), what the module fetched there this sample, and
	// the start on the sound (Shift + Record: armed until the source goes over kResGateVolts).
	int resSrc = RS_OWN;
	int resDest = RD_SEL;  // (graine3) X_RESDEST
	int resLen = RL_4;     // (corr flux F7) X_RESLEN
	// (lot1512 resample, nuit) RES.MUTE (X_RESMUTE): a slot taken by RESAMPLE
	// plays on when Core mutes it (Instrument::mutedTakeAt). Off: as before.
	bool resMute = false;
	int resBars = 0;       // (corr flux F7) the bars of the take that runs (0 = FREE)
	bool resBounce = false;  // (corr flux F7) a BOUNCE's take: FREE = 4 bars (a scene, not a free take)
	bool recHeld = false, recUsed = false;  // (graine3) Record held + a scene = that scene bounced
	// (lot2012 graine3) RECORD writes: Record armed + the clock running, each hit
	// of the pads is kept with its sample (`recClock`) and written at the next
	// sixteenth into the track of the slot played, on the nearer step, its MICRO
	// the distance to it (the swing in: measured on the steps as they started).
	struct RecHit {
		int t = 0;
		Step s;
		int64_t at = 0;
		int key = -1;  // its pad, where letting it go ends the note (NOTES, PAD on GATE or LOOP)
	};
	struct RecDown {  // a step written while its pad is down
		int key = -1, t = 0, st = 0;
		Step s;
		int64_t at = 0;
	};
	RecDown recDown[8];
	bool recWrite = false, recWriteWas = false, recTakeKept = false;
	int64_t recClock = 0, recStepAt = -1, recSix = -1;
	RecHit recQ[32];
	int recN = 0;
	int ownSlot = -1;  // (lot1512 resample) GRAINE's own slot of the Push (set by the module), -1 = none
	// (graine3, point 9) GEN of the files (X_GENFILES): the slots that want a new
	// file, their role, the style; the module (UI thread) picks and loads them.
	int genFiles = GF_OFF;
	PadFx padFx;  // (graine3, point 8) row 6 held: the SP-404's effects on the output
	std::atomic<uint32_t> fileGenMask{0};
	std::atomic<int> fileGenStyle{0};
	std::atomic<int8_t> fileGenRole[kSlots] = {};
	// (lot2012 retourB) The file of each slot has an id (the module numbers each file it
	// loads: odd = drawn by GEN FILES / MUTATE, even = by hand or the patch, 0 = none
	// known). Undo and the anchor keep the ids; going back, the module (UI thread, the
	// loader's way) loads again a file a draw brought or took away (filesBack).
	std::atomic<uint32_t> fileId[kSlots] = {};
	std::atomic<uint32_t> fileBack[kSlots] = {};
	std::atomic<uint32_t> dropId[kSlots] = {};  // (lot 20) the id of the last file dropped by the mouse
	std::atomic<uint32_t> fileBackMask{0};
	std::atomic<int> fileGenOut{0};  // slots asked a file not served yet (the anchor waits for them)
	uint32_t anchorFile[kSlots] = {};
	bool anchorFilesWait = false;    // the last GEN's files not in yet: the anchor takes them when they are
	// (29/12) The empty slots GEN asked a file for: once it is in, that slot gets its settings and its notes (genLate).
	uint8_t genLateMask = 0;
	int genLateWhat = 0;  // GenTarget of that GEN
	// (lot2012 retour) The slot's file was loaded by hand (Browse, a take, a patch) since the
	// last draw or the last file brought back: Undo and the anchor leave it (module, UI thread).
	std::atomic<bool> fileHand[kSlots] = {};
	// (uifin) The id of the file Delete + slot took out last: Undo brings it back, by hand or not.
	std::atomic<uint32_t> cutId[kSlots] = {};
	/// (lot2012 retour) Slot `s` gives its file and its layers up; a read still on its way
	/// for it is not taken (Loader::cancel). Any thread.
	void unloadSlot(int s) {
		if (s < 0 || s >= kSlots)
			return;
		for (int j = 0; j < kLayers; j++)
			loader.cancel(s + kSlots * j);
		unloadAsk[s] = true;
	}
	/// The drawing of files that waits for the module, dropped. True = some did.
	bool cancelFileGen() {
		genLateMask = 0;
		const uint32_t m = fileGenMask.exchange(0, std::memory_order_acq_rel);
		int n = 0;
		for (int s = 0; s < kSlots; s++)
			n += static_cast<int>((m >> s) & 1u);
		if (n)
			fileGenOut.fetch_sub(n, std::memory_order_acq_rel);
		return n > 0;
	}
	/// The slots' files back to the ids `id` where a draw is involved (the file there
	/// now or the one wanted drawn by GEN): a file loaded by hand stays. A slot empty
	/// then, filled by a draw since: emptied again (audio thread: Undo, the anchor).
	/// `hand` (Undo, Redo): the file Delete + slot took out comes back too, or goes again.
	int filesBack(const uint32_t* id, bool hand = false) {
		uint32_t m = 0;
		int n = 0;
		for (int s = 0; s < kSlots; s++) {
			const uint32_t now = fileId[s].load(std::memory_order_acquire), to = id[s];
			if (to == now) {  // (lot2012 retour) Undo then Redo before the module served the first: that one is void
				fileBackMask.fetch_and(~(1u << s), std::memory_order_acq_rel);
				continue;
			}
			const uint32_t cut = hand ? cutId[s].load(std::memory_order_acquire) : 0;
			if (cut && now == 0 && to == cut && unloadAsk[s]) {  // (uifin) not taken out yet: it stays
				unloadAsk[s] = false;
				fileId[s].store(to, std::memory_order_release);
				n++;
				continue;
			}
			if (cut && to == 0 && now == cut && !fileHand[s].load(std::memory_order_acquire)) {  // (uifin) Redo
				fileId[s].store(0, std::memory_order_release);
				unloadSlot(s);
				n++;
				continue;
			}
			if (!((to | now) & 1u) && !(cut && now == 0 && to == cut))
				continue;
			if (now && fileHand[s].load(std::memory_order_acquire))
				continue;  // (lot2012 retour) a file he loaded by hand since: his, it stays
			if (!hand && now && now == dropId[s].load(std::memory_order_acquire))
				continue;  // (lot 20) dropped by the mouse: Undo takes it back, the anchor leaves it
			if (to == 0) {
				unloadSlot(s);
				n++;
				continue;
			}
			fileBack[s].store(to, std::memory_order_relaxed);
			m |= 1u << s;
			n++;
		}
		if (m)
			fileBackMask.fetch_or(m, std::memory_order_acq_rel);
		return n;
	}
	float resInL = 0.f, resInR = 0.f;
	bool resInOk = false, resGate = false;
	/// The source is wanted this sample (armed or recording, not GRAINE's own): the module fetches it.
	bool resWantsSource() const { return resSrc != RS_OWN && (resArmed || resRecording); }
	int64_t resLeft = -1;   // samples left (-1: until Record)
	float resBpm = 0.f;
	int resBarTicks = 96;   // a bar of the rack's meter when the take began
	// (step 3) The crossfader A <> B: the slots' settings of two patterns, mixed.
	Kit xKit;                    // what plays while it is on (built at the control rate)
	int xCountdown = 0;

	// (graine3, point 13) An Undo level no longer copies the 32 patterns (1.2 MB):
	// each holds the index of each pattern in a pool shared by every level; a
	// pattern is copied into the pool only when it changed since the last level
	// (compared with the copy the pool already holds: two empty patterns are the
	// same). A level: 37 KB, 16 of them; the pool frees what no level holds.
	struct State {
		Settings set;
		Kit kit;
		Seq seq;
		int16_t sc[kScenes];  // (graine3) the patterns: their places in scenePool
		int sceneNow;
		core::SceneChain<kScenes> chain;
		core::LiveAssign live;
		core::ModAssign mod;
		core::InsertState ins[kSlots];  // (graine2) the slots' inserts
		float genTrim = 1.f;  // (corr2 rythme, R14)
		uint32_t genDrawn = 0;  // (corrjeu, S14)
		uint32_t fileId[kSlots] = {};  // (lot2012 retourB) the slots' files (filesBack)
		uint8_t mutes = 0, solos = 0;  // (29/12) Sylve: a mute, a solo is an entry of its own
	};
	core::UndoStack<State> undo;
	State scratch;
	static constexpr int kScenePool = kScenes * 3 + 64;
	graine::Scene scenePool[kScenePool];
	bool poolUsed[kScenePool] = {};
	int16_t sceneAt[kScenes];  // the place in the pool equal to scene[i] now (-1: none yet)
	int poolCopies = 0;        // patterns copied into the pool (the tests count them)
	int16_t poolEmpty = -1;    // a place holding an empty pattern
	static bool sameScene(const graine::Scene& a, const graine::Scene& b) {
		return (!a.used && !b.used) || std::memcmp(&a, &b, sizeof(graine::Scene)) == 0;
	}
	/// The places no level, no pattern of now holds, freed.
	void poolCollect() {
		bool mark[kScenePool] = {};
		for (int i = 0; i < kScenes; i++)
			if (sceneAt[i] >= 0)
				mark[sceneAt[i]] = true;
		const int reach = undo.count + undo.redoable;
		for (int e = 0; e < reach; e++) {
			const State& st = undo.entry[(undo.first + e) % undo.kLevels].state;
			for (int i = 0; i < kScenes; i++)
				if (st.sc[i] >= 0 && st.sc[i] < kScenePool)
					mark[st.sc[i]] = true;
		}
		for (int p = 0; p < kScenePool; p++)
			poolUsed[p] = mark[p];
	}
	int poolFree() {
		for (int pass = 0; pass < 2 + undo.kLevels; pass++) {
			for (int p = 0; p < kScenePool; p++)
				if (!poolUsed[p])
					return p;
			if (pass > 0 && undo.count > 1) {  // full even collected: the oldest level forgotten
				undo.first = (undo.first + 1) % undo.kLevels;
				undo.count--;
			}
			poolCollect();
		}
		return -1;
	}
	/// Pattern `i` as it is now: its place in the pool (copied there if it changed).
	int16_t scenePlace(int i) {
		const int16_t at = sceneAt[i];
		if (at >= 0 && sameScene(scenePool[at], scene[i]))
			return at;
		if (!scene[i].used && poolEmpty >= 0 && poolUsed[poolEmpty] && !scenePool[poolEmpty].used) {  // every empty one shares a place
			sceneAt[i] = poolEmpty;
			return poolEmpty;
		}
		const int p = poolFree();
		if (p < 0)
			return at;  // never (the pool holds three times the patterns)
		scenePool[p] = scene[i];
		poolUsed[p] = true;
		poolCopies++;
		if (!scene[i].used)
			poolEmpty = static_cast<int16_t>(p);
		sceneAt[i] = static_cast<int16_t>(p);
		return static_cast<int16_t>(p);
	}

	// What the panel draws (UI thread): published at each redraw.
	struct Shown {
		int sceneNow = -1, queued = -1, sel = 0, view = 0;
		uint32_t used = 0;
		char name[kScenes][9] = {};
		char file[kSlots][24] = {};
		uint8_t wave[kSlots][64] = {};
		int8_t mode[kSlots] = {};
		int16_t bpm10[kSlots] = {};   // tempo x 10, 0 = none
		int8_t key[kSlots] = {};      // -1 none, 0..11, +12 = minor
		uint8_t lit[kSlots] = {};     // 0 silent, 1 rings, 2 loud
		int8_t head[kSlots] = {};     // the playhead 0..63, -1 none
		uint8_t mix[kSlots] = {};     // (souris) 1 muted, 2 solo, 4 / 8 = waits for the bar (facades/MuteSolo.hpp, which paints it: not in paintSig)
		bool loading = false, running = false, mod = false;
		float energy = 0.5f;
		int genStyle = 0;
#ifdef PUSHRACK_APP
		// (app) For its page (GraineWidget::pageState); not in paintSig. What a file gives is copied when a file or a layer
		// came or went (`swaps`), not at each time.
		uint32_t fileSwaps = 0xFFFFFFFFu;
		uint32_t fileNo[kSlots] = {};                 // another number: another file; 0 = none
		char fullName[kSlots][48] = {};
		char layName[kSlots][kLayers - 1][48] = {};
		uint8_t fine[kSlots][SlotBuf::kFine] = {};
		float seconds[kSlots] = {};
		bool keySure[kSlots] = {};
		uint8_t now[kSlots] = {};                     // 1 it loops, 2 it starts on its grid, 4 it stops on it, 8 GEN passes it by
		uint8_t cuts[kSlots] = {};                    // its parts, and where each starts, 0..65535 of the file
		uint16_t cutAt[kSlots][kSlicesMax] = {};
		float headAt[kSlots] = {-1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f, -1.f};
		uint8_t rec = 0;                              // RESAMPLE: 1 waits, 2 records
		int8_t recSlot = -1;
		int recTenths = 0;                            // what it has, in tenths of a second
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
			bytes(&view, sizeof(view));
			bytes(&used, sizeof(used));
			bytes(name, sizeof(name));
			bytes(file, sizeof(file));
			bytes(wave, sizeof(wave));
			bytes(mode, sizeof(mode));
			bytes(bpm10, sizeof(bpm10));
			bytes(key, sizeof(key));
			bytes(lit, sizeof(lit));
			bytes(head, sizeof(head));
			bool f[3] = {loading, running, mod};
			bytes(f, sizeof(f));
			int e = static_cast<int>(std::lround(energy * 100.f));
			bytes(&e, sizeof(e));
			bytes(&genStyle, sizeof(genStyle));
			return h;
		}
	};
	Shown shown[2];
	std::atomic<int> shownFront{0};

	Surface() {
		engine.tails = true;  // (corr rythme, C14) GRAINE's mutes are musical (A1); the dry cut: Mute held + twice
		param(0);
		modTable();
#ifdef PUSHRACK_APP
		starterOn = true;
		starter.frames = 12000;
		starter.data.resize((starter.frames + kGuardFrames) * 2);
		starter.hits.push_back(0);
		starter.hitDb.push_back(0.f);
		starter.peak = 0.32f;
		for (int i = 0; i < starter.frames; i++) {
			const float x = i / 48000.f;
			starter.data[i * 2] = starter.data[i * 2 + 1] = static_cast<int16_t>(10485.f * std::sin(1643.84f * x) * std::exp(-26.f * x));
		}
		editor.steps.open(kAppLines, kSlots, kAppWords, AW_COUNT, kAppHeads, 1);
		editor.steps.element = true;  // a line = the track of a slot
		editor.steps.lockKey = [](int t, int i) { return kAppKey * (t + 1) + i; };
#endif
		grainWindows();  // (graine3) GRAIN's windows, made here
		for (int i = 0; i < kScenes; i++)  // (graine3) the Undo's pool of patterns
			sceneAt[i] = -1;
		for (int s = 0; s < kSlots; s++) {
			clipOf[s] = -1;
			launchedAt[s] = -1;
			penCue[s] = 0;
			seqPos[s] = -1;
		}
		setSampleRate(48000.f);
	}
	~Surface() {
		for (int s = 0; s < kSlots; s++) {
			delete buf[s];
			delete retired[s];
			for (int j = 0; j < kLayers - 1; j++) {  // (graine3)
				delete lay[s][j];
				delete layRetired[s][j];
			}
		}
		delete prevBuf;  // (graine2)
		delete prevOld;
		delete resSpare.exchange(nullptr);
		delete resNow;
		delete resKeep;
		ResDone d;
		while (resDone.pop(d))
			delete d.b;
	}
	Surface(const Surface&) = delete;
	Surface& operator=(const Surface&) = delete;
	void setSampleRate(float sr) {
		if (resRecording && sr != sampleRate) finishResample();  // keep the take at its original rate
		sampleRate = sr > 1000.f ? sr : 48000.f;
		engine.setSampleRate(sampleRate);
	}

	// --- the files (the audio thread's side) --------------------------------------------------
	// (lot 20) Files dropped by the mouse: the window asked for them already and left here what the
	// slots held before; one entry of Undo for the whole drop.
	uint32_t dropWas[kSlots] = {};
	std::atomic<int> dropIn{0};  // how many files (0: no drop waits)
	void dropKeep() {
		if (!dropIn.load(std::memory_order_acquire))
			return;
		const int n = dropIn.load(std::memory_order_relaxed);
		if (State* s = undo.keep("DROP: %d file(s)", n)) {
			capture(*s);
			std::memcpy(s->fileId, dropWas, sizeof(s->fileId));
		}
		dropIn.store(0, std::memory_order_release);
	}
	/// The buffers the loader made ready, put in their slots; those replaced
	/// handed back once no voice reads them. Nothing allocated or freed here.
	void takeBuffers() {
		// (graine3, point 12) Nothing waiting, nothing to free, nothing to empty: nothing to do.
		bool work = loader.readyMask.load(std::memory_order_acquire) != 0;
		for (int s = 0; s < kSlots && !work; s++) {
			work = retired[s] || unloadAsk[s];
			for (int j = 0; j < kLayers - 1 && !work; j++)
				work = layRetired[s][j] != nullptr || layOff[s][j];
		}
		if (!work)
			return;
		for (int s = 0; s < kSlots; s++) {
			if (retired[s] && !engine.reads(retired[s]) && loader.giveBack(retired[s]))
				retired[s] = nullptr;
			for (int j = 0; j < kLayers - 1; j++) {  // (graine3) the layers, as the slot's file
				SlotBuf*& old = layRetired[s][j];
				if (old && !engine.reads(old) && loader.giveBack(old))
					old = nullptr;
				if (old)
					continue;
				const bool off = unloadAsk[s] || layOff[s][j];
				layOff[s][j] = false;
				if (off && lay[s][j]) {
					old = lay[s][j];
					lay[s][j] = nullptr;
					engine.lay[s][j] = nullptr;
					swaps++;
					continue;
				}
				if (SlotBuf* nb = loader.take(s + kSlots * (j + 1))) {
					if (loader.stale(s + kSlots * (j + 1), nb)) {  // (lot2012 retour) asked before the slot was emptied
						old = nb;  // handed back as a buffer no voice reads
						continue;
					}
					old = lay[s][j];
					lay[s][j] = nb;
					engine.lay[s][j] = nb;
					swaps++;
				}
			}
			if (unloadAsk[s] && !retired[s]) {
				unloadAsk[s] = false;
				engine.fadeSlot(s);
				retired[s] = buf[s];
				buf[s] = nullptr;
				engine.buf[s] = nullptr;
				swaps++;
				ask[s].on = false;
				uint32_t d = 1u << s;
				for (int j = 1; j < kLayers; j++)
					d |= 1u << (s + kSlots * j);
				dropped.fetch_or(d, std::memory_order_acq_rel);
			}
			if (retired[s])
				continue;  // one change at a time
			SlotBuf* b = loader.take(s);
			if (!b)
				continue;
			if (loader.stale(s, b)) {  // (lot2012 retour) asked before the slot was emptied: not his any more
				retired[s] = b;  // handed back at the next pass (no voice reads it)
				continue;
			}
			engine.fadeSlot(s);
			retired[s] = buf[s];
			buf[s] = b;
			engine.buf[s] = b;
			swaps++;
		}
	}
	bool has(int s) const { return s >= 0 && s < kSlots && buf[s] && buf[s]->ok(); }
	bool anyFile() const {
		for (int s = 0; s < kSlots; s++)
			if (has(s))
				return true;
		return false;
	}
	int takeSrc = -1, takeLen = 0;  // (app) RES.SRC and RES.LEN before the take of an example (EA_TAKE), given back after it
	void takeEnds() {
		if (takeSrc < 0)
			return;
		resSrc = takeSrc;
		resLen = takeLen;
		takeSrc = -1;
	}
	/// Slot `s` gives its file up (Delete + slot).
	void dropFile(int s) {
		// (uifin) One entry of Undo: the file (and its layers) come back (filesBack).
		keep("S%d file removed", s + 1);
		cutId[s].store(fileId[s].load(std::memory_order_acquire), std::memory_order_release);
		fileId[s].store(0, std::memory_order_release);
		unloadSlot(s);  // (lot2012 retour) and a read on its way for it is void
		guide.say("S%d: file removed", s + 1);
	}
	/// (graine3) The files of slot `s` (its own and its layers).
	int layerCount(int s) const {
		if (!has(s))
			return 0;
		int n = 1;
		for (int j = 0; j < kLayers - 1; j++)
			n += lay[s][j] && lay[s][j]->ok() ? 1 : 0;
		return n;
	}
	/// (graine3) Where a new layer of slot `s` goes in the loader: the first free one, else the last.
	int nextLayerIndex(int s) const {
		s = clampi(s, 0, kSlots - 1);
		for (int j = 0; j < kLayers - 1; j++)
			if (!lay[s][j])
				return s + kSlots * (j + 1);
		return s + kSlots * (kLayers - 1);
	}
	const SlotBuf* file(int s) const { return has(s) ? buf[s] : nullptr; }
	/// The transposition KEY gives slot `s`: from the file's key to Core's (the
	/// nearest way), 0 when off or the key is not known.
	float keyShiftOf(int s) const {
		const SlotBuf* b = file(s);
		if (!b || b->key < 0 || b->keyConf < kKeySure || !kit.slot[s].on(K_KEYFIT))  // (lot 20) a noise has no key: it was moved up to 6 semitones
			return 0.f;
		int d = ((root - b->key) % 12 + 12) % 12;
		return static_cast<float>(d > 6 ? d - 12 : d);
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
		if (stepped(id))
			v = std::round(v) + (delta > 0 ? 1.f : -1.f);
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
	void turnKnob(int k, int delta, bool fine) {
		if (k < 0 || k >= K_COUNT || delta == 0)
			return;
		Sound& s = kit.slot[sel];
		const KnobDef& d = knob(k);
		float v = s.k[k];
		if (knobStepped(k))
			v = core::families::stepsValue(d.unit == U_SWITCH ? d.steps : nullptr, d.min, d.max, v, delta, fine);  // (familles)
		else if (d.unit == U_ST)
			v += static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		else
			v += (d.max - d.min) * 0.01f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		s.k[k] = clampKnob(k, v);
		if (k == K_DHAND && stepHeld < 0)  // (hiphop) the encoder is the hand: nothing turns yet = the record is taken
			discTake(sel);
	}
	static_assert(K_COUNT <= 120, "keepGesture(2000 + 120 * slot + knob): one id a knob, under 3000");
	int encoderParam(int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		if (devPage > 0) {
			int code = devPage < DP_COUNT ? kPageSlots[devPage][enc] : -1;
			return code >= 0 && code < P_COUNT ? code : -1;
		}
		if (view == V_TRACK)  // (graine3) the console: the slots' knobs
			return -1;
		return liveParam(enc);
	}
	int encoderKnob(int enc) const {
		if (enc < 0 || enc >= push::kEncoders)
			return -1;
		if (devPage > 0) {
			int code = devPage < DP_COUNT ? kPageSlots[devPage][enc] : -1;
			return code >= kKnob && code < kKnob + K_COUNT ? code - kKnob : -1;
		}
		if (view == V_TRACK)  // (graine3)
			return -1;
		return liveSet.targetOf(modTable(), enc) ? -1 : kLiveOwn[enc];
	}

	// --- Device ---------------------------------------------------------------------------
	void devicePage(int q) {
		liveDevice(q);
		if (q == 0xFF || q == 0xFE)
			q = nav.next(kTabs, q == 0xFE);
		else if (q == 0xFD)  // (graine2) Add Effect: INSERT when the slot has an effect, else FX where it was
			q = core::insertAddEffect(engine.ins[sel], kTabs.page(core::TAB_FX, nav.sub[core::TAB_FX]), DP_INSERT);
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
	// (graine2) FX 2/4 INSERT, 3/4 INSERT 2: the insert of the slot chosen (one place, no POSITION).
	bool insPage() const { return devPage == DP_INSERT || devPage == DP_INSERT2; }
	int insSub() const { return devPage == DP_INSERT2 ? 1 : 0; }
	void insertEncoder(int e, int delta) {
		if (liveSet.learning >= 0 && liveLearn(insTargetOf(e)))  // (graine3) LIVE learns an insert setting
			return;
		if (modLearn(insTargetOf(e)))  // (corrmod) MOD held, a jack's LEARN
			return;
		core::InsertState& st = engine.ins[sel].s;
		const int sub = insSub();
		if (core::insertSlotOf(st, sub, e, false) == core::kInsertNothing)
			return;
		keepGesture(6000 + (sel * 2 + sub) * push::kEncoders + e, core::insertNameOf(st, sub, e, false));
		const uint8_t a = st.fx, b = st.fx2;
		core::insertTurn(st, sub, e, delta, shift, false);
		if (shift && sub == 0 && e == 2) {
			char say[40];
			core::insertSlotText(st, say, sizeof(say));
			guide.say("S%d %s", sel + 1, say);
		}
		if (st.fx != a || st.fx2 != b)
			insSay(sel);
		dirty = true;
	}
	/// (graine3) LIVE: slot `sl`'s insert dose (n 0) or main setting n (1..5) turned.
	void insTurn(int sl, int n, int delta, bool fine) {
		core::InsertState& st = engine.ins[clampi(sl, 0, kSlots - 1)].s;
		if (st.fx == core::IFX_NONE)
			return;
		float* p = nullptr;
		if (n == 0)
			p = &st.mix;
		else {
			const core::InsertSpec& sp = core::insertSpec(st.fx);
			const int m = sp.main[n - 1];
			if (m < 0 || m >= sp.count || sp.p[m].steps)
				return;
			p = &st.p[st.fx][m];
		}
		keepGesture(6500 + sl * kInsModPer + n, "insert");
		*p = clamp01(*p + delta * (fine ? 0.002f : 0.02f));
		dirty = true;
	}
	/// (graine3) INSERT, encoder `e` of slot A: the MOD / LIVE target it is (-1: none).
	int insTargetOf(int e) const {
		const core::InsertState& st = engine.ins[sel].s;
		if (insSub() != 0 || st.edit != 0 || st.fx == core::IFX_NONE)
			return -1;
		if (e == 1)
			return kInsModRef + sel * kInsModPer;
		if (e >= 3 && e < 3 + core::kInsertMain)
			return kInsModRef + sel * kInsModPer + e - 2;
		return -1;
	}
	void insSay(int s) {
		char t[48];
		core::insertSayText(engine.ins[s].s, t, sizeof(t));
		guide.say("S%d %s", s + 1, t);
	}
	/// Audio thread: the panel's menu (an effect for slot s, into the slot it shows).
	void takeInsertAsks() {
		for (int s = 0; s < kSlots; s++) {
			int f;
			if (engine.ins[s].ask.load(std::memory_order_relaxed) < 0 || !engine.ins[s].takeAsk(f))  // (graine3) a load at rest, no exchange
				continue;
			keep("S%d insert", s + 1);
			core::InsertState& st = engine.ins[s].s;
			if (engine.ins[s].diced())
				engine.ins[s].diceNow();
			else
				(st.edit ? st.fx2 : st.fx) = static_cast<uint8_t>(f);
			insSay(s);
		}
	}

#ifdef PUSHRACK_APP
	// --- ALL SCENES (core/AllScenes.hpp): the settings of a pattern's slots ----------------------
	struct AllKept {
		float v[P_COUNT];
		Kit kit;
		core::InsertState ins[kSlots];
	} allKept;
	struct AllView {
		float (&v)[P_COUNT];
		Kit& kit;
		core::InsertState* ins;
	};
	core::InsertState allIns[kSlots];
	core::AllMark allMark;
	void allTake() {
		for (int i = 0; i < P_COUNT; i++)
			allKept.v[i] = set.v[i];
		allKept.kit = kit;
		for (int i = 0; i < kSlots; i++)
			allKept.ins[i] = engine.ins[i].s;
	}
	AllView allNow() {
		for (int i = 0; i < kSlots; i++)
			allIns[i] = engine.ins[i].s;
		return {set.v, kit, allIns};
	}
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
	/// Not the sequence, ENERGY, MUTATE, GEN nor the crossfader.
	template <class M>
	static void allVisit(M& m) {
		for (int i = 0; i <= P_DUCKREL; i++) {
			const ParamDef& d = graine::param(i);
			m.set([i](auto& s) -> auto& { return s.v[i]; }, d.min, d.max, d.unit == U_SWITCH);
		}
		for (int p = 0; p < kSlots; p++) {
			for (int k = 0; k < K_COUNT; k++) {
				const KnobDef& d = graine::knob(k);
				m.set([p, k](auto& s) -> auto& { return s.kit.slot[p].k[k]; }, d.min, d.max, d.unit == U_SWITCH);
			}
			for (int c = 0; c < kSlicesMax; c++)
				m.set([p, c](auto& s) -> auto& { return s.kit.slot[p].hand[c]; }, 0.f, 0.f, true);
			core::allInsert(m, [p](auto& s) -> auto& { return s.ins[p]; });
		}
	}
#endif
	// --- undo -----------------------------------------------------------------------------
	void capture(State& s) const {
		s.set = set;
		s.kit = kit;
		s.seq = seq;
		for (int i = 0; i < kScenes; i++)
			s.sc[i] = const_cast<Surface*>(this)->scenePlace(i);  // (graine3) only what changed is copied
		s.sceneNow = sceneNow;
		s.chain.copyFrom(sceneChain);
		s.live = liveSet.a;
		s.mod = mod.a;
		for (int i = 0; i < kSlots; i++)
			s.ins[i] = engine.ins[i].s;
		s.genTrim = genTrim;  // (corr2 rythme, R14)
		s.genDrawn = genDrawn;
		for (int i = 0; i < kSlots; i++)
			s.fileId[i] = fileId[i].load(std::memory_order_acquire);  // (lot2012 retourB)
		s.mutes = slotMute;
		s.solos = slotSolo;
	}
	void apply(const State& s) {
#ifdef PUSHRACK_APP
		slotMute = s.mutes;
		slotSolo = s.solos;
		mutesAsked.clear();
		engine.audible = audibleMask();
#endif
		float e = set.v[P_ENERGY];
		set = s.set;
		set.v[P_ENERGY] = e;
		kit = s.kit;
		seq = s.seq;
		for (int i = 0; i < kScenes; i++) {  // (graine3) from the pool, only those that differ
			const int16_t p = s.sc[i];
			if (p < 0 || p >= kScenePool || p == sceneAt[i])
				continue;
			if (!sameScene(scenePool[p], scene[i]))
				scene[i] = scenePool[p];
			sceneAt[i] = p;
		}
		sceneNow = s.sceneNow;
		sceneChain.copyFrom(s.chain);
		liveSet.a = s.live;
		mod.a = s.mod;
		for (int i = 0; i < kSlots; i++)
			insPut(i, s.ins[i]);
		genTrimSet(s.genTrim);  // (corr2 rythme, R14) the trim of that moment, the match stopped
		genDrawn = s.genDrawn;
		genTrimSpread();  // (corrjeu, S14)
		cancelFileGen();       // (lot2012 retourB) a draw of files that waits goes,
		filesBack(s.fileId, true);   // and the files a draw changed come back
		queued = -1;
		dirty = true;
	}
	// --- (corr2 rythme, R14, U24, G46) the soft level of a GEN ----------------------------------
	// GRAINE's GEN came out anywhere from -31 (AMBIENT) to -10 LUFS (HARDCORE): 21 LU
	// between draws, the sampler's files and the style's dice. After a GEN (new draws
	// only: MUTATE, a kit loaded, a patch of before keep their level), the output is
	// heard as it plays (levelmatch::Matcher: K weighting, 400 ms blocks, the silent
	// ones left out) and a trim glides toward kGenLufs: not up before a bar is heard,
	// 3 dB a block at most, -9 to +12 dB, the crests under kGenCeiling, stopped after
	// 2 s of sound; then it is the GEN's own (saved, "gtrm"; absent = 1, as before).
	// The hand stays free: MASTER (P_LEVEL) after it; turned meanwhile, the match stops.
	static constexpr float kGenLufs = -16.f;
	static constexpr float kGenTrimMin = 0.355f, kGenTrimMax = 3.98f;  // -9, +12 dB
	static constexpr float kGenCeiling = 9.f;  // volts
	float genTrim = 1.f;     // the trim the match leaves (saved)
	float genTrimNow = 1.f;  // the trim heard (glides)
	float genTrimLevel = -1.f;  // P_LEVEL when the match started (the hand moved it: stop)
	levelmatch::Matcher genMatch;
	void genTrimSet(float g) {
		genMatch.stop();
		genTrim = genTrimNow = g > 0.f && std::isfinite(g) ? std::fmin(kGenTrimMax, std::fmax(kGenTrimMin, g)) : 1.f;
	}
	// (corrjeu, S14) Each pattern stored keeps the soft level of its own sounds: it came back
	// at the one of the last GEN. A GEN stored or left by Undo while it was still measured
	// takes the level found since.
	uint32_t genDrawn = 0, genDrawnLast = 0;  // the GEN that plays; the last one drawn
	uint32_t genDrawnDone = 0;                // the last one measured, and its level
	float genTrimDone = 1.f;
	void genTrimRecall(const graine::Scene& sc) {
		genMatch.stop();  // the measure was of what played before
		if (sc.trim > 0.f)
			genTrim = std::fmin(kGenTrimMax, std::fmax(kGenTrimMin, sc.trim));  // heard gliding
		genDrawn = sc.drawn;
	}
	void genTrimSpread() {
		if (!genDrawnDone)
			return;
		if (genDrawn == genDrawnDone)
			genTrim = genTrimDone;
		for (graine::Scene& sc : scene)
			if (sc.used && sc.drawn == genDrawnDone)
				sc.trim = genTrimDone;
	}
	void genTrimStart() {
		genMatch.setRate(sampleRate);
		genMatch.start(kGenLufs, genTrim);
		genMatch.ceiling = kGenCeiling;
		genMatch.riseDb = 3.f;
		genMatch.holdUp = 10;
		genTrimLevel = set.v[P_LEVEL];
		genDrawn = ++genDrawnLast;
	}
	/// (corrlis) A match still running when the patch is saved goes on once read (after load()),
	/// for the scenes that hold this GEN too.
	template <typename A>
	void levelKeep(A& a) {
		genMatch.keep(a);
		a(genTrimLevel);
		for (graine::Scene& sc : scene) {
			bool of = sc.used && sc.drawn == genDrawn;
			a(of);
			if (A::reads && of)
				sc.drawn = 1;
		}
	}
	std::string levelSave() {
		core::KeepOut o;
		if (genMatch.active)
			levelKeep(o);
		return o.text;
	}
	void levelLoad(const char* text) {
		genMatch.setRate(sampleRate);
		core::KeepIn in(text);
		levelKeep(in);
		genDrawn = genDrawnLast = 1;
		if (!in.whole() || !core::keptValue(set.v[P_LEVEL], genTrimLevel))
			genMatch.stop();
	}
	/// One sample of the output BEFORE the trim (after MASTER): the match, the glide.
	void genTrimFeed(float l, float r) {
		if (genMatch.active) {
			if (set.v[P_LEVEL] != genTrimLevel)
				genMatch.stop();
			else {
				const bool done = genMatch.feed(l, r);
				genTrim = std::fmin(kGenTrimMax, std::fmax(kGenTrimMin, genMatch.want));
				if (done) {
					genDrawnDone = genDrawn;
					genTrimDone = genTrim;
					genTrimSpread();
				}
			}
		}
		levelmatch::glide(genTrimNow, genTrim, sampleRate);
	}
	/// (graine2) Slot `i`'s insert takes state `st` (the slot shown, A or B, stays).
	void insPut(int i, const core::InsertState& st) {
		const uint8_t e = engine.ins[i].s.edit;
		engine.ins[i].s = st;
		engine.ins[i].s.edit = e;
		engine.ins[i].s.pos = core::INS_PRE;  // one place
	}
	void keep(const char* fmt, int n = 0) {
		if (State* s = undo.keep(fmt, n))
			capture(*s);
	}
	void keep(const char* fmt, const char* tag) {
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
	void undoPress(bool redo) {
		if (!redo && genBar.cancel()) {
			guide.say("GEN / MUTATE cancelled");
			return;
		}
		char msg[64];
		capture(scratch);
		if (redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg)))
			apply(scratch);
		recTakeKept = false;  // RECORD goes on: what is played next is a take of its own
		guide.say("%s", msg);
	}

	// --- (graine3) Track: the console, the mutes and solos -----------------------------------------
	static constexpr int kConsoleKnob[CK_COUNT] = {K_LEVEL, K_PAN, K_SENDA, K_SENDB};
	bool consoleOn() const { return view == V_TRACK && devPage == 0; }
	uint8_t audibleMask() const {
		uint8_t a = 0;
		for (int s = 0; s < kSlots; s++)
			if (slotSolo ? (slotSolo >> s) & 1u : !((slotMute >> s) & 1u))
				a = static_cast<uint8_t>(a | (1u << s));
		return a;
	}
	void consoleTurn(int s, int delta) {
		const int k = kConsoleKnob[clampi(consoleKind, 0, CK_COUNT - 1)];
		keepGesture(2000 + 120 * s + k, knob(k).shortName);
		const int was = sel;
		sel = s;
		turnKnob(k, delta, shift);
		sayKnob(k);
		sel = was;
		dirty = true;
	}
	void consoleNext() {
		consoleKind = (consoleKind + 1) % CK_COUNT;
		static const char* const n[CK_COUNT] = {"LEVEL", "PAN", "SEND A", "SEND B"};
		guide.say("TRACK: %s of the slots", n[consoleKind]);
	}
	/// A mute (or solo) of slot `s` turned over: on the bar while the clock runs
	/// and GRAINE plays (the same gesture again takes it back), else at once.
	void muteSlot(int s, bool isSolo) {
		s = clampi(s, 0, kSlots - 1);
		const bool now = ((isSolo ? slotSolo : slotMute) >> s) & 1u;
		if (running && engine.busy()) {
			const bool waits = mutesAsked.ask(s, isSolo, !now);
			if (isSolo)
				guide.say("S%d %s", s + 1, !waits ? "solo taken back" : now ? "solo off on the bar" : "SOLO on the bar");
			else
				guide.say("S%d %s", s + 1, !waits ? "mute taken back" : now ? "plays on the bar" : "MUTED on the bar");
			return;
		}
#ifdef PUSHRACK_APP
		keep(isSolo ? (now ? "solo off" : "solo") : now ? "unmute" : "mute");
#endif
		(isSolo ? mutesAsked.solo[s] : mutesAsked.mute[s]) = -1;
		uint8_t& m = isSolo ? slotSolo : slotMute;
		m = static_cast<uint8_t>(m ^ (1u << s));
		engine.audible = audibleMask();
		if (isSolo)
			guide.say("S%d SOLO %s", s + 1, (slotSolo >> s) & 1u ? "on" : "off");
		else
			guide.say("S%d %s", s + 1, (slotMute >> s) & 1u ? "MUTED" : "on");
	}
	void landMutes() {
#ifdef PUSHRACK_APP
		if (mutesAsked.any())
			keep("mutes on the bar");
#endif
		mutesAsked.land([this](int i, bool isSolo, bool value) {
			if (i < 0 || i >= kSlots)
				return;
			uint8_t& m = isSolo ? slotSolo : slotMute;
			m = static_cast<uint8_t>(value ? (m | (1u << i)) : (m & ~(1u << i)));
		});
		engine.audible = audibleMask();
	}
	// (corr rythme, C14, T32) Mute held + the slot's button twice within 300 ms:
	// the slot muted at once and cut dry (5 ms, as every mute was before);
	// the first press did what it always does. True: that was the second press.
	int64_t muteClock = 0;  // samples, counted by process()
	int muteDryWho = -1;
	int64_t muteDryAt = 0;
	bool muteDryTwice(int s) {
		s = clampi(s, 0, kSlots - 1);
		const bool twice = s == muteDryWho && muteClock - muteDryAt < static_cast<int64_t>(0.3f * sampleRate);
		muteDryWho = twice ? -1 : s;
		muteDryAt = muteClock;
		if (!twice)
			return false;
#ifdef PUSHRACK_APP
		keep("mute");
#endif
		mutesAsked.mute[s] = -1;
		slotMute = static_cast<uint8_t>(slotMute | (1u << s));
		engine.audible = audibleMask();
		engine.dry = static_cast<uint8_t>(engine.dry | (1u << s));
		guide.say("S%d CUT dry", s + 1);
		return true;
	}
	/// (corr2 rythme, R3 / R17) The slot cut dry at once (5 ms, as every mute was
	/// before: a loop and a hit alike), what waited for the bar taken back; a
	/// slot muted already: heard again at once.
	void dryCutSlot(int s) {
		s = clampi(s, 0, kSlots - 1);
#ifdef PUSHRACK_APP
		keep((slotMute >> s) & 1u ? "unmute" : "mute");
#endif
		mutesAsked.mute[s] = -1;
		if ((slotMute >> s) & 1u) {
			slotMute = static_cast<uint8_t>(slotMute & ~(1u << s));
			engine.audible = audibleMask();
			guide.say("S%d on", s + 1);
			return;
		}
		slotMute = static_cast<uint8_t>(slotMute | (1u << s));
		engine.audible = audibleMask();
		engine.dry = static_cast<uint8_t>(engine.dry | (1u << s));
		guide.say("S%d CUT dry", s + 1);
	}
	bool muteWaits(int s, bool isSolo) const { return (isSolo ? mutesAsked.solo[s] : mutesAsked.mute[s]) >= 0; }
	/// The row above the pads in Track (no Device page open).
	void trackRow(int s) {
		// (corr2 rythme, R3 / R17, U1) Shift + Mute + the slot's button: dry, now (the
		// two presses within 300 ms went: a second press takes a waiting mute back).
		if (muteHeld && shift) {
			dryCutSlot(s);
			return;
		}
		// (corr2 surface, S6 / U9) Mute held + the row only, as FORÊT (T6): Shift + the row
		// no longer mutes a slot; it chooses the slot, as a plain press.
		if (muteHeld)
			muteSlot(s, false);
		else if (soloHeld)
			muteSlot(s, true);
		else {
			sel = s;
			sayFile(s);
		}
	}

	// --- playing ---------------------------------------------------------------------------------
	/// The hit of slot `s` (its whole region, or cue `cue`; NOTES: `semis`).
	Hit hitOf(int s, int cue, float vel, int key, float semis = 0.f) const {
		Hit h;
		h.slot = s;
		h.cue = cue;
		h.vel = vel;
		h.key = key;
		h.semis = semis;
		return h;
	}
	/// (ergo) INIT (Delete + Browse): the slot chosen keeps its file, its slices, its mode, its
	/// key and its level; no filter, effect, insert, grain, LFO, send, route. The locks of its
	/// steps go but those of what INIT keeps (START, TUNE, LEVEL...). One entry of Undo.
#ifdef PUSHRACK_APP
	void startAgain() {
		genBar.cancel();
		keepText("Start again");
		const float master = set.v[P_LEVEL];
		set.defaults();
		set.v[P_LEVEL] = master;
		queued = -1;
		cancelFileGen();
		slotMute = slotSolo = 0;
		mutesAsked.clear();
		engine.audible = audibleMask();
		genTrimSet(1.f);
		for (int i = 0; i < kSlots; i++) {
			stopSlot(i, true);
			kit.slot[i] = Sound();
			seq.track[i] = Track();
			insPut(i, core::InsertState());
		}
		if (sceneNow >= 0) keepInto(scene[sceneNow]);
		dirty = true;
	}
#endif
	void soundInit() {
		if (!canHit(sel)) {
			guide.say("slot %d empty: Shift+Browse", sel + 1);
			return;
		}
		keepText("slot INIT");
		kit.slot[sel] = drySound(kit.slot[sel]);
		insPut(sel, core::InsertState());
		for (Step& p : seq.track[sel].step)
			for (int i = 0; i < kStepLocks; i++)
				if (p.lockK[i] != 0xFF && !initKeeps(p.lockK[i]) && p.lockK[i] != K_LEVEL)
					p.lockK[i] = 0xFF;
		dirty = true;
		char pre[4];
		std::snprintf(pre, sizeof(pre), "%d", sel + 1);
		if (const int left = mod.initMods(modTable(), pre, true))
			guide.say("INIT slot %d  %d MOD still on", sel + 1, left);
		else
			guide.say("INIT slot %d: the file, bare", sel + 1);
#ifdef PUSHRACK_APP
		firstScene(true);
#endif
	}
	/// Plays hit `h` now (`tick` = the tick it lands on, -1 = off the clock).
	bool play(Hit h, int64_t tick) {
		if (engineFrozen || !prepareHit(h.slot))
			return false;
		engine.bpm = bpm;
		engine.keyShift[h.slot] = keyShiftOf(h.slot);
		h.launchTick = tick;
		const Kit& heard = kitHeard();  // X-FADE: the mix of its two scenes, as what plays already reads
		if (!(knobMods ? engine.strike(h, kitMoved(heard)) : engine.strike(h, heard)))  // (corrmod) START, END... as MOD moves them now
			return false;
		hits++;
		lastVel = h.vel;  // (corr flux F10)
		lastSemis = h.semis + h.xsemis + engine.keyShift[h.slot];  // (corr2 flux F2)
		trigLeft = static_cast<int>(0.005f * sampleRate) + 1;
		launchedAt[h.slot] = tick;
		if (tick < 0 && heard.slot[h.slot].step(K_MODE) == M_LOOP && heard.slot[h.slot].step(K_SYNC) != SY_FREE)
			restartOnStart = true;
		return true;
	}
	/// The steps the engine struck itself (MICRO, a roll): what play() notes of a hit.
	void lateHits() {
		hits += engine.late;
		lastVel = engine.lateVel;
		lastSemis = engine.lateSemis;
		trigLeft = static_cast<int>(0.005f * sampleRate) + 1;
		for (int s = 0; s < kSlots; s++)
			if ((engine.lateSlots >> s) & 1u)
				launchedAt[s] = tickNow;
		engine.late = 0;
		engine.lateSlots = 0;
	}
	/// (hiphop) Slot `s` holds a record (VOICE DISC, a file).
	bool discReady(int s) const { return has(s) && kit.slot[s].step(K_VKIND) == VK_DISC; }
	/// The hand takes the record of slot `s`: the one that turns, else one laid there for it.
	bool discTake(int s) {
		if (!discReady(s))
			return false;
		if (engine.discOf(s))
			return true;
		Hit h = hitOf(s, -1, 1.f, kDiscKey);
		h.hand = true;
		return play(h, -1);
	}
	static constexpr int kDiscKey = 500;  // no pad's key
	void discLetGo() {
		if (discSlot >= 0)
			engine.discHold(discSlot, false);
		discSlot = -1;
	}
	/// A launch of slot `s` (row 8, CLIP, a scene): on the slot's grid while
	/// Core runs, now when it is stopped (or LAUNCH = NOW).
	void launch(int s, const Hit& h) {
		const int q = clampi(kit.slot[s].step(K_LAUNCH), 0, LQ_COUNT - 1);
		if (!running || q == LQ_NOW) {
			ask[s].on = false;
			play(h, running ? tickNow : -1);
			return;
		}
		ask[s].on = true;
		ask[s].stop = false;
		ask[s].from = ask[s].q = -1;
		ask[s].hit = h;
	}
	/// What slot `s` waited for lands: a clip's settings first.
	void askTake(int s) {
		const int from = ask[s].from;
		ask[s].from = -1;
		if (from < 0)
			return;
		keep("slot from %s", session::sceneTag(from));
		kit.slot[s] = ask[s].sound;
		insPut(s, ask[s].ins);  // (graine2) and its insert
		clipOf[s] = from;
	}
	/// The pattern whose launch slot `s` waits for (CLIP), -1.
	int clipWaits(int s) const { return ask[s].on && !ask[s].stop ? (ask[s].from >= 0 ? ask[s].from : clipOf[s]) : -1; }
	void stopSlot(int s, bool atOnce = false) {
		const int q = clampi(kit.slot[s].step(K_LAUNCH), 0, LQ_COUNT - 1);
		if (atOnce || !running || q == LQ_NOW) {
			ask[s].on = false;
			engine.fadeSlot(s, 8.f);
			launchedAt[s] = -1;
			return;
		}
		ask[s].on = true;
		ask[s].stop = true;
		ask[s].from = ask[s].q = -1;
	}
	bool waiting(int s) const { return ask[s].on; }
	/// The launches whose grid this tick is.
	void landAsks(int64_t tick) {
		for (int s = 0; s < kSlots; s++) {
			if (!ask[s].on)
				continue;
			const int q = ask[s].q >= 0 ? ask[s].q : clampi(kit.slot[s].step(K_LAUNCH), 0, LQ_COUNT - 1);
			// The beats and the bars of the rack's meter (4/4: the ticks of before).
			const bool lands = q >= LQ_BAR ? core::meter::isBarLine(tick) && core::meter::barIndex(tick) % (kLaunchTicks[q] / kLaunchTicks[LQ_BAR]) == 0
			                   : q == LQ_BEAT ? core::meter::isBeat(tick) : q == LQ_NOW || tick % kLaunchTicks[q] == 0;
			if (!lands)
				continue;
			ask[s].on = false;
			if (ask[s].stop) {
				engine.fadeSlot(s, 8.f);
				launchedAt[s] = -1;
			}
			else {
				askTake(s);
				play(ask[s].hit, tick);
			}
		}
	}
	/// FOLLOW: at the bar lines, a slot that has looped F.BARS bars goes on.
	void follow(int64_t tick) {
		if (!core::meter::isBarLine(tick))
			return;
		for (int s = 0; s < kSlots; s++) {
			const Sound& so = kit.slot[s];
			const int f = so.step(K_FOLLOW);
			if (f == FO_OFF || launchedAt[s] < 0 || tick <= launchedAt[s] || ask[s].on || !engine.slotPlays(s))
				continue;
			if (tick - launchedAt[s] < core::meter::bars(so.step(K_FBARS)))
				continue;
			int to = -1;
			if (f == FO_SAME)
				to = s;
			else if (f == FO_NEXT || f == FO_RAND) {
				int pick = f == FO_NEXT ? 1 : 1 + static_cast<int>(hash32(static_cast<uint32_t>(tick) * 31u + static_cast<uint32_t>(s)) % (kSlots - 1));
				for (int k = 0; k < kSlots; k++) {
					int c = (s + pick + k) % kSlots;
					if (has(c)) {
						to = c;
						break;
					}
				}
			}
			if (f == FO_STOP || (to >= 0 && to != s)) {
				engine.fadeSlot(s, 8.f);
				launchedAt[s] = -1;
			}
			if (to >= 0)
				play(hitOf(to, -1, 0.9f, -1), tick);
		}
	}

	// --- the patterns (scene buttons) --------------------------------------------------------
	uint8_t playingMask() const {
		uint8_t m = 0;
		for (int s = 0; s < kSlots; s++)
			if (engine.slotLoops(s) || (ask[s].on && !ask[s].stop))
				m = static_cast<uint8_t>(m | (1u << s));
		return m;
	}
	void recall(int s) {
		float e = set.v[P_ENERGY];
		for (int k = 0; k < P_COUNT; k++)
			set.v[k] = clampParam(k, scene[s].v[k]);
		set.v[P_ENERGY] = e;
		kit = scene[s].kit;
		seq = scene[s].seq;
		for (int i = 0; i < kSlots; i++)
			insPut(i, scene[s].ins[i]);
		genTrimRecall(scene[s]);  // (corrjeu, S14)
		sceneNow = s;
		dirty = true;
		// The slots it holds as playing are launched (now: the bar line); the others that loop fade out.
		const uint8_t plays = scene[s].plays;
		for (int k = 0; k < kSlots; k++) {
			bool want = (plays >> k) & 1;
			if (want && has(k)) {
				ask[k].on = false;
				play(hitOf(k, -1, 0.9f, -1), running ? tickNow : -1);
				clipOf[k] = s;
			}
			else if (!want && engine.slotLoops(k)) {
				ask[k].on = false;
				// (lot2012 scene) Core's musical mute's rule: a loop the scene does not hold
				// fades in 1 s (it would never end; was 8 ms), what was hit rings on.
				engine.fadeSlot(k, 1000.f);
				launchedAt[k] = -1;
			}
		}
	}
	void keepInto(graine::Scene& sc) const {
		for (int k = 0; k < P_COUNT; k++)
			sc.v[k] = set.v[k];
		sc.kit = kit;
		sc.seq = seq;
		for (int i = 0; i < kSlots; i++)
			sc.ins[i] = engine.ins[i].s;
		sc.plays = playingMask();
		sc.trim = genTrim;  // (corrjeu, S14)
		sc.drawn = genDrawn;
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
		launchScene(s);
	}
	void launchScene(int s, bool kept = true) {
		core::tempLeave();  // (corrjeu) TEMP
		queued = -1;
		if (s < 0 || s >= kScenes || !scene[s].used)
			return;
		if (kept)
			keep("pattern %s recalled", session::sceneTag(s));
		recall(s);
		chainStart();
		guide.say("PATTERN %s %s", session::sceneTag(s), scene[s].name);
	}
	double straightTicks = -1.0;  // Core's position without the swing (Transport::beatTicks), set before each tick
	void onTick(int64_t tick) {
		tickNow = tick;
		engine.tickAt(tick, straightTicks);
		if (restartOnStart) {  // launched while stopped: from the first tick, on the bars
			restartOnStart = false;
			for (int s = 0; s < kSlots; s++)
				if (engine.slotLoops(s) && kit.slot[s].step(K_MODE) == M_LOOP && kit.slot[s].step(K_SYNC) != SY_FREE && !engine.notesOff)
					play(hitOf(s, -1, 0.9f, -1), tick);
		}
		if (resArmed && !resGate && core::meter::isBarLine(tick))
			startResample();
		if (core::meter::isBarLine(tick) && mutesAsked.any())  // (graine3) Track's mutes
			landMutes();
		if (queued >= 0 && core::meter::isBarLine(tick))
			launchScene(queued);
		else if (core::meter::isBarLine(tick))
			chainBar(tick);
		landAsks(tick);
		follow(tick);
		{
			core::GenBar::Kind k;
			int a;
			if (genBar.land(tick, k, a))
				genBarLand(k, a);
		}
		if (anchorFilesWait && fileGenOut.load(std::memory_order_acquire) <= 0) {  // (lot2012 retourB) the GEN's files in
			for (int s = 0; s < kSlots; s++)
				anchorFile[s] = fileId[s].load(std::memory_order_acquire);
			anchorFilesWait = false;
		}
		if (running)
			runTick(tick);
		engine.bpm = bpm;
		engine.syncTick(tick);
	}
	void setRunning(bool run) {
		const bool stopped = running && !run;
		if (run != running) {
			sceneChain.start(sceneNow);
			chainOrigin = -1;
			for (int64_t& x : early)
				x = -1;
			if (run)
				for (int s = 0; s < kSlots; s++)
					if (engine.slotLoops(s) && kit.slot[s].step(K_MODE) == M_LOOP && kit.slot[s].step(K_SYNC) != SY_FREE)
						restartOnStart = true;
		}
		running = run;
		if (!run) {  // (lot2012 graine3) RECORD: what waits written, the steps' clock again at the start
			recFlushAll();
			recStepAt = recSix = -1;
		}
		if (!run && mutesAsked.any())  // (graine3)
			landMutes();
		if (!run && queued >= 0)
			launchScene(queued);
		// Include loops recalled by a pending scene, but leave later manual
		// hits and the effect tails alone. Cancel outstanding slot launches.
		if (stopped && !core::exportRelease.load(std::memory_order_relaxed))
			for (int s = 0; s < kSlots; s++)
				stopSlot(s, true);
		core::GenBar::Kind k;
		int a;
		if (!run && genBar.take(k, a))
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
		graine::Scene& sc = scene[s];
		char name[9];
		if (sc.used && sc.name[0])
			std::snprintf(name, sizeof(name), "%s", sc.name);
		else if (sceneNow >= 0 && scene[sceneNow].used)
			std::snprintf(name, sizeof(name), "%s", scene[sceneNow].name);
		else
			std::snprintf(name, sizeof(name), "GRAIN%s", session::sceneTag(s));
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
			guide.say("CHAIN: PATTERN %s empty", session::sceneTag(n));
			return;
		}
		launchScene(n, false);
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
	/// (lot36) Pattern `s` = the samples and the settings that play, no step, no loop going on.
	void blankScene(int s) {
		if (s < 0 || s >= kScenes)
			return;
		keep("pattern %s: new", session::sceneTag(s));
		graine::Scene& sc = scene[s];
		keepInto(sc);
		for (graine::Track& t : sc.seq.track)
			for (graine::Step& x : t.step)
				x = graine::Step();
		sc.plays = 0;
		sc.used = true;
		std::snprintf(sc.name, sizeof(sc.name), "GRAIN%s", session::sceneTag(s));
		sceneChain.unlink(s);
	}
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
				std::snprintf(scene[s].name, sizeof(scene[s].name), "GRAIN%s", session::sceneTag(s));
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
	bool edited() const {
		if (sceneNow < 0 || !scene[sceneNow].used)
			return false;
		for (int k = 0; k < P_COUNT; k++)
			if (k != P_ENERGY && std::fabs(scene[sceneNow].v[k] - set.v[k]) > 1e-5f)
				return true;
		for (int i = 0; i < kSlots; i++)
			if (scene[sceneNow].ins[i] != engine.ins[i].s)
				return true;
		return !scene[sceneNow].kit.same(kit) || !scene[sceneNow].seq.same(seq);
	}
	void sceneButton(int s, bool down) {
		if (down && recHeld) {  // (graine3) Record held: that scene bounced into a free slot
			sceneTaken[s] = true;
			bouncePress(s);
			return;
		}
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
				launchScene(s);
				guide.say("%s %s again, now", session::sceneTag(s), scene[s].name);
			}
			else
				guide.say("%s %s PLAYING Shift=again", session::sceneTag(s), scene[s].name);
			return;
		}
		askScene(s, shift);
	}

	// --- (step 3) GEN, MUTATE, the anchor -----------------------------------------------------
	/// The cues slot `s` really has with the settings `so`: CUT on ATTACKS finds fewer than SLICES in a file with fewer.
	int cuesReal(int s, const Sound& so) const {
		const SlotBuf* b = file(s);
		if (!b)
			return cueCount(so);
		double at[kSlicesMax + 1];
		return computeCues(*b, so, cueCount(so), at);
	}
	void slotInfo(SlotInfo* info, const Kit& k) const {
		for (int t = 0; t < kSlots; t++) {
			const SlotBuf* b = file(t);
			info[t].has = b != nullptr;
			info[t].bars = b ? b->bars : 0;
			info[t].steps = b ? b->loopTicks() / 6 : 0;
			info[t].seconds = b ? static_cast<float>(b->seconds()) : 0.f;
			info[t].low = !b ? 0.f : b->low >= 0.f ? b->low : lowShare(*b);  // (corr rythme, C12) read once, with the file
			info[t].cues = b ? cuesReal(t, k.slot[t]) : kSlicesMax;
			info[t].band = b ? b->band : nullptr;  // (lot 20)
			info[t].loud = b ? b->loud : 0.f;
			info[t].rise = b ? b->rise : 0.f;
			info[t].tail = b ? b->tail : 1.f;
		}
	}
	int genTarget() const { return targetAsk >= 0 ? targetAsk : clampi(set.step(P_GENTARGET), 0, GT_COUNT - 1); }
	/// GEN in style `st`: the sounds and / or the phrases (TARGET), what it made the anchor.
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet)
	// (corr2 surface, S8 / G16) LIBERTE turned where the page shows it (1 % a detent): the next
	// GEN takes it at once; the Instrument adopts it (askLiberty: saved, the same dose as
	// Shift + New + encoder 8) and clears the flag.
	bool libertyTurned = false;
	void libertyTurnHere(int delta) {
		const float v = genLiberty + 0.01f * static_cast<float>(delta);
		genLiberty = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		libertyTurned = true;
	}
	/// (corr3) Something to GEN: a file in a slot, or GEN FILES to bring one.
	bool genCan(int st) {
		for (int s = 0; s < kSlots; s++)
			if (has(s))
				return true;
		return genFilesAsk(st, false) > 0;
	}
	void genPress(int st) {
		st = clampi(st, 0, GS_COUNT - 1);
		genStyle = st;
		SlotInfo info[kSlots];
		slotInfo(info, kit);
		bool any = false, bring = false;
		for (const SlotInfo& i : info)
			any = any || i.has;
		if (!any && !genFilesAsk(st, false)) {  // (graine3)
			// (29/12) A GRAINE just added: eight empty slots and GEN FILES off, GEN did nothing. It brings a file to each slot.
			for (int s = 0; s < kSlots && genFiles == GF_OFF; s++)
				bring = bring || !kit.slot[s].lock;
			if (!bring) {
				guide.say("NO BANK: Shift+Browse = files");  // (corr2 rythme, R16, D20) 30 characters
				return;
			}
		}
		keep("GEN %s", kGenNames[st]);
		if (bring)
			genFiles = GF_EMPTY;
		const int files = genFilesAsk(st);  // (lot2012 retourB) asked after Undo kept the files of before
		genSeed = hash32(genSeed + 0x9E3779B9u) | 1u;
		const int tg = genTarget();
		genLateMask = 0;
		genLateWhat = tg;
		for (int s = 0; s < kSlots && files > 0; s++)
			if (!info[s].has && !kit.slot[s].lock)
				genLateMask |= static_cast<uint8_t>(1u << s);
		if (tg != GT_SEQ)
			genKit(kit, info, st, genSeed);
		if (tg != GT_SOUNDS) {
			genSeq(seq, kit, info, st, genSeed, set.v[P_GENDENS], core::meter::id(), genMeterWas());  // (lot2012 mesure2) a bar of the rack's meter
			libertySeqGr(seq, genSeed, core::libertyDose(genLiberty, st == GS_FREE), core::meter::stepsPerBar());  // (lot 1212 styles) LIBERTE
			genMeter = static_cast<int8_t>(core::meter::id());
		}
		anchorKit = kit;
		anchorSeq = seq;
		anchorSet = true;
		anchorFilesWait = files > 0;  // (lot2012 retourB) the anchor keeps the files too, once in
		if (!anchorFilesWait)
			for (int s = 0; s < kSlots; s++)
				anchorFile[s] = fileId[s].load(std::memory_order_acquire);
		genTrimStart();  // (corr2 rythme, R14) the soft level of the new draw
#ifdef PUSHRACK_APP
		firstScene(true);
#endif
		guide.say("GEN %s %s", kGenNames[st], tg == GT_SEQ ? "(phrases)" : tg == GT_SOUNDS ? "(sounds)" : "(all)");
	}
	/// (29/12) The files GEN asked for its empty slots come after it: each takes its settings and its notes when it is in
	/// (GEN had written none, the slot stayed silent until another GEN). A slot that got no file is waited for no more.
	/// Called with the panel's cells, played or stopped.
	void genLate() {
		if (!genLateMask || fileGenOut.load(std::memory_order_acquire) > 0)
			return;
		SlotInfo info[kSlots];
		slotInfo(info, kit);
		uint8_t in = 0;
		for (int s = 0; s < kSlots; s++) {
			const uint8_t bit = static_cast<uint8_t>(1u << s);
			if (!(genLateMask & bit))
				info[s].has = false;
			else if (info[s].has)
				in |= bit;
			else if (!fileId[s].load(std::memory_order_acquire))
				genLateMask &= static_cast<uint8_t>(~bit);
		}
		if (!in)
			return;
		genLateMask &= static_cast<uint8_t>(~in);
		if (genLateWhat != GT_SEQ)
			genKit(kit, info, genStyle, genSeed);
		if (genLateWhat != GT_SOUNDS) {
			Seq q = seq;
			genSeq(q, kit, info, genStyle, genSeed, set.v[P_GENDENS], core::meter::id(), core::meter::id());
			libertySeqGr(q, genSeed, core::libertyDose(genLiberty, genStyle == GS_FREE), core::meter::stepsPerBar());
			for (int s = 0; s < kSlots; s++)
				if ((in >> s) & 1u)
					seq.track[s] = q.track[s];
		}
		if (anchorSet)
			for (int s = 0; s < kSlots; s++)
				if ((in >> s) & 1u) {
					anchorKit.slot[s] = kit.slot[s];
					anchorSeq.track[s] = seq.track[s];
				}
#ifdef PUSHRACK_APP
		// All arrived tracks must already be in A1 when the next edit
		// takes its Undo snapshot, even between two editor refreshes.
		firstScene(true);
#endif
		dirty = true;
	}
	/// (graine3) The role of slot `s` (ROLE, its file's name, its place).
	int roleOf(int s) const {
		const SlotBuf* b = file(s);
		return filegen::slotRole(kit.slot[clampi(s, 0, kSlots - 1)].step(K_ROLE), b ? b->name : nullptr, s);
	}
	/// (graine3) Slot `s` asks the module for a file of its role in style `st`.
	void askFileGen(int s, int st) {
		fileGenRole[s].store(static_cast<int8_t>(roleOf(s)), std::memory_order_relaxed);
		fileGenStyle.store(st, std::memory_order_relaxed);
		if (!(fileGenMask.fetch_or(1u << s, std::memory_order_acq_rel) & (1u << s)))
			fileGenOut.fetch_add(1, std::memory_order_acq_rel);  // (lot2012 retourB)
	}
	/// (graine3) GEN with GEN FILES on: the empty slots (or all not locked) get a file.
	/// `ask` false: only counted (lot2012 retourB: asked once Undo kept the state).
	int genFilesAsk(int st, bool ask = true) {
		if (genFiles == GF_OFF)  // its own switch, whatever TARGET
			return 0;
		int n = 0;
		for (int s = 0; s < kSlots; s++)
			if (!kit.slot[s].lock && (genFiles == GF_ALL || !has(s))) {
				if (ask)
					askFileGen(s, st);
				n++;
			}
		return n;
	}
	void mutatePress() {
		keepText("MUTATE");  // (lot2012 retourB) before the files are asked: Undo keeps those of before
		if (genFiles != GF_OFF) {  // (graine3) MUTATE may change a file or two
			uint32_t r = hash32(genSeed + 0xF11E5u) | 1u;
			for (int s = 0; s < kSlots; s++) {
				r = hash32(r + static_cast<uint32_t>(s));
				if (!kit.slot[s].lock && (genFiles == GF_ALL || !has(s)) && (r & 0xFFFFu) < static_cast<uint32_t>(set.v[P_MUTAMT] * 0.35f * 65536.f))
					askFileGen(s, genStyle);
			}
		}
		SlotInfo info[kSlots];
		slotInfo(info, kit);
		genSeed = hash32(genSeed + 0x51ED27u) | 1u;
		const float amt = set.v[P_MUTAMT];
		const int tg = genTarget();
		if (tg != GT_SEQ)
			mutateKit(kit, info, amt, genSeed);
		if (tg != GT_SOUNDS)
			mutateSeq(seq, kit, info, amt, genSeed);
		guide.say("MUTATE %d%%", static_cast<int>(std::lround(amt * 100.f)));
	}
	void anchorPress() {
		if (!anchorSet) {
			guide.say("ANCHOR: no GEN yet");
			return;
		}
		// (lot2012 retourB) What waits (a GEN, a MUTATE, a drawing of files) goes: the
		// anchor is not drawn over on the next bar; the last GEN's files come back.
		genBar.cancel();
		cancelFileGen();
		keepText("back to the anchor");
		kit = anchorKit;
		seq = anchorSeq;
		const int back = anchorFilesWait ? 0 : filesBack(anchorFile);
		anchorFilesWait = false;
		if (back)
			guide.say("ANCHOR: last GEN + %d file%s", back, back > 1 ? "s" : "");
		else
			guide.say("ANCHOR: the last GEN back");
	}
	int barTarget = -1;  // (corr3) the rack's target (GenTarget) of the GEN that waits, -1 = TARGET
	void genAsk(int st, int target = -1) {
		barTarget = target;
		if (genBar.ask(core::GenBar::GEN, st, running))
			guide.say("GEN %s: next bar", kGenNames[clampi(st, 0, GS_COUNT - 1)]);
		else
			genBarLand(core::GenBar::GEN, st);
	}
	void mutateAsk() {
		if (genBar.ask(core::GenBar::MUTATE, -1, running))
			guide.say("MUTATE: next bar");
		else
			mutatePress();
	}
	void genBarLand(core::GenBar::Kind k, int a) {
		if (k == core::GenBar::GEN) {
			targetAsk = barTarget;
			genPress(a);
			targetAsk = -1;
		}
		else if (k == core::GenBar::MUTATE)
			mutatePress();
	}
	/// The rack's GEN into pattern `s` that does not play: drawn there, never played. False: `s` plays.
	bool genInto(int s, int st, uint32_t seed, int target) {
		if (s < 0 || s >= kScenes || s == sceneNow)
			return false;
		SlotInfo info[kSlots];
		slotInfo(info, scene[s].used ? scene[s].kit : kit);
		keep("GEN into %s", session::sceneTag(s));
		graine::Scene& sc = scene[s];
		if (!sc.used) {
			keepInto(sc);
			sc.used = true;
			std::snprintf(sc.name, sizeof(sc.name), "%.5s%s", kGenNames[clampi(st, 0, GS_COUNT - 1)], session::sceneTag(s));
		}
		const int tg = target >= 0 ? target : genTarget();
		sc.drawn = 0;  // (corrjeu, S14) not the sounds measured any more
		uint32_t sd = seed ? seed : (hash32(genSeed + static_cast<uint32_t>(s)) | 1u);
		if (tg != GT_SEQ)
			genKit(sc.kit, info, st, sd);
		if (tg != GT_SOUNDS) {
			genSeq(sc.seq, sc.kit, info, st, sd, set.v[P_GENDENS], core::meter::id(), genMeterWas());  // (lot2012 mesure2) a bar of the rack's meter
			libertySeqGr(sc.seq, sd, core::libertyDose(genLiberty, st == GS_FREE), core::meter::stepsPerBar());  // (lot 1212 styles) LIBERTE
		}
		guide.say("GEN %s into %s", kGenNames[clampi(st, 0, GS_COUNT - 1)], session::sceneTag(s));
		return true;
	}

	// --- (step 4) RESAMPLE ----------------------------------------------------------------------
	/// UI thread: the buffer of the next take, ready (nothing when one is).
	size_t resSamples() const { return (size_t(kResMaxSeconds * sampleRate) + kGuardFrames) * 2u; }
	// Stream setup only, after setSampleRate has closed any running take.
	void prepareResampleRate() {
		auto sizeForRate = [this](SlotBuf* b) {
			if (b && b->data.size() != resSamples())
				std::vector<int16_t>(resSamples()).swap(b->data);
		};
		sizeForRate(resKeep);
		if (resArmed) sizeForRate(resNow);
		SlotBuf* spare = resSpare.exchange(nullptr, std::memory_order_acq_rel);
		if (!spare) spare = new SlotBuf;
		sizeForRate(spare);
		delete resSpare.exchange(spare, std::memory_order_acq_rel);
	}
	void prepareResample() {
		if (resSpare.load(std::memory_order_acquire))
			return;
		SlotBuf* b = new SlotBuf;
		b->data.assign(resSamples(), 0);
		delete resSpare.exchange(b, std::memory_order_acq_rel);
	}
	int resCapacity() const { return resNow ? std::min(static_cast<int>(kResMaxSeconds * sampleRate), static_cast<int>(resNow->data.size() / 2) - kGuardFrames) : 0; }
	// --- (lot2012 graine3) RECORD writes the sequence ---------------------------------------------
	void recordToggle() {
		recFlushAll();
		recWrite = !recWrite;
		recTakeKept = false;
		guide.say("%s", recWrite ? (running ? "RECORD: the pads write" : "RECORD: armed (Play)") : "RECORD: off");
	}
	/// A hit of the pads for track `t` (its slot), taken if RECORD writes.
	void recTake(int t, const Hit& h, int cue) {
		if (!recWrite || !running || recStepAt < 0 || t < 0 || t >= kSlots || recN >= 32)
			return;
		RecHit& r = recQ[recN++];
		r.t = t;
		r.at = recClock;
		const int pm = kit.slot[t].step(K_PADMODE);
		r.key = pm == PM_GATE || pm == PM_LOOP || kit.slot[t].step(K_MODE) == M_NOTES ? h.key : -1;
		r.s = Step();
		r.s.vel = static_cast<uint8_t>(clampi(static_cast<int>(std::lround(h.vel * 127.f)), 1, 127));
		r.s.cue = static_cast<int8_t>(cue);
		for (int k = 0; k < kStepLocks; k++)
			if (lockKnown(h.lockK[k]))
				r.s.lockSlot(h.lockK[k], h.lockV[k]);
		if (h.xsemis != 0.f)  // 16 LEVELS PITCH: the note as the step's pitch lock
			r.s.lockSlot(kLockSemi, lockQuant(kLockSemi, h.xsemis));
	}
	void recWriteHit(const RecHit& r, int64_t six, int64_t off) {
		if (six < 0)
			return;
		if (!recTakeKept) {  // a take = one Undo
			keep("T%d RECORD", r.t + 1);
			recTakeKept = true;
		}
		Track& tr = seq.track[r.t];
		const int len = tr.length < 1 ? 16 : tr.length;
		Step s = r.s;
		s.micro = static_cast<int8_t>(clampi(static_cast<int>(std::lround(static_cast<double>(off) * kMicroPerSix / sixteenthSamples())), -kMicroMax, kMicroMax));
		const int st = dirPos(six, len, r.t);  // the step that plays then, DIRECTION in
		tr.step[st] = s;
		if (r.key >= 0 && s.len == 0) {  // its pad is still down: its LENGTH when it is let go
			RecDown* d = &recDown[0];
			for (RecDown& e : recDown)
				if (e.key < 0 || e.key == r.key) {
					d = &e;
					break;
				}
			d->key = r.key;
			d->t = r.t;
			d->st = st;
			d->s = s;
			d->at = r.at;
		}
	}
	/// Pad `key` let go: how long it was held is the LENGTH of the step it wrote, or is about to.
	void recLet(int key) {
		auto lenOf = [&](int64_t at) { return static_cast<uint8_t>(clampi(static_cast<int>(std::lround(static_cast<double>(recClock - at) / sixteenthSamples())), 1, kStepsMax)); };
		for (int i = 0; i < recN; i++)
			if (recQ[i].key == key && recQ[i].s.len == 0)
				recQ[i].s.len = lenOf(recQ[i].at);
		for (RecDown& d : recDown)
			if (d.key == key) {
				d.key = -1;
				Step& p = seq.track[d.t].step[d.st];
				if (p.on() && p.len == 0 && p.vel == d.s.vel && p.cue == d.s.cue && p.micro == d.s.micro)  // still that one
					p.len = lenOf(d.at);
			}
	}
	/// At sixteenth `six` (its steps played): the hits of the sixteenth before
	/// go to it or to this one, whichever is nearer.
	void recFlush(int64_t six) {
		for (int i = 0; i < recN; i++) {
			const int64_t back = recQ[i].at - recStepAt, ahead = recClock - recQ[i].at;
			if (ahead < back)
				recWriteHit(recQ[i], six, -ahead);
			else
				recWriteHit(recQ[i], recSix, back);
		}
		recN = 0;
		recSix = six;
		recStepAt = recClock;
	}
	/// Stopped, or Record off: what waits goes to the step before.
	void recFlushAll() {
		for (int i = 0; i < recN; i++)
			recWriteHit(recQ[i], recSix, recQ[i].at - recStepAt);
		recN = 0;
	}
	void resamplePress(bool gate = false) {
		resGate = gate;
		if (resRecording) {
			finishResample();
			return;
		}
		if (resArmed) {
			resArmed = false;
			resKeep = resNow;
			resNow = nullptr;
			takeEnds();
			guide.say("RESAMPLE cancelled");
			return;
		}
		SlotBuf* b = resKeep ? resKeep : resSpare.exchange(nullptr, std::memory_order_acq_rel);
		resKeep = nullptr;
		if (!b) {
			guide.say("RESAMPLE: not ready yet");
			return;
		}
		const int to = resTarget();  // (graine3) the slot shown, or the first free one
		if (to < 0) {
			resKeep = b;
			guide.say("RESAMPLE: no free slot");
			return;
		}
		resNow = b;
		resSlot = to;
		resArmed = true;
		if (resGate)
			guide.say("RESAMPLE > S%d: on the sound", to + 1);
		else if (!running)
			startResample();
		else
			guide.say("RESAMPLE > S%d: next bar", to + 1);
	}
	/// (graine3) Where a take goes: the slot shown, or (RES.DST FREE) the first without a file (-1: none).
	int resTarget() const {
		if (resDest != RD_FREE)
			return sel;
		for (int s = 0; s < kSlots; s++)
			if (!has(s) && !(ask[s].on))
				return s;
		return -1;
	}
	/// (graine3) Record held + scene `s`: that scene from its bar, four bars of it into a free slot.
	void bouncePress(int s) {
		recUsed = true;
		recWrite = recWriteWas;  // (lot2012 graine3) the press of Record was this gesture's
		if (s < 0 || s >= kScenes || !scene[s].used) {
			guide.say("BOUNCE: pattern empty");
			return;
		}
		if (resArmed || resRecording) {  // the take Record started: not this one
			resArmed = resRecording = false;
			if (resNow)
				resKeep = resNow;
			resNow = nullptr;
		}
		const int was = resDest;
		resDest = RD_FREE;
		const bool ready = resKeep || resSpare.load(std::memory_order_acquire);
		if (resTarget() < 0 || !ready) {  // said before the pattern is launched for nothing
			guide.say("%s", ready ? "BOUNCE: no free slot" : "BOUNCE: not ready yet");
			resDest = was;
			resBounce = false;
			return;
		}
		takeSrc = -1;
		resSrc = RS_OWN;
		resBounce = true;  // (corr flux F7)
		const bool wasRunning = running;
		askScene(s, !wasRunning);
		resamplePress(false);
		resDest = was;
		if (resArmed || resRecording)
			guide.say("BOUNCE %s > S%d", session::sceneTag(s), resSlot + 1);
	}
	/// (lot1512 resample) Record held + lower button n: RESAMPLE what the machine
	/// of slot n plays (the upper row's button n; Shift: 9-16; GRAINE's own slot:
	/// its own output), RES.LEN from the next bar, into RES.DST's slot, without a
	/// cable. What Record armed is let go; RES.SRC stays on that slot.
	void takeSlot(int slot) {
		recUsed = true;
		recWrite = recWriteWas;  // (lot2012 graine3) the press of Record was this gesture's
		slot = clampi(slot, 0, 15);
		if (resArmed || resRecording) {  // the take Record started: not this one
			resArmed = resRecording = false;
			if (resNow)
				resKeep = resNow;
			resNow = nullptr;
		}
		takeSrc = -1;
		resSrc = slot == ownSlot ? RS_OWN : RS_SLOT1 + slot;
		resamplePress(false);
		if (resArmed || resRecording) {
			char n[16];
			resSourceName(resSrc, n, sizeof(n));
			guide.say("TAKE %s > S%d", n, resSlot + 1);
		}
	}
	void startResample() {
		resArmed = false;
		resRecording = true;
		resFrames = 0;
		resBpm = running ? bpm : 0.f;
		resBarTicks = core::meter::ticksPerBar();
		resBars = running ? kResLenBars[clampi(resLen, 0, RL_COUNT - 1)] : 0;  // (corr flux F7)
		if (running && resBars == 0 && resBounce)
			resBars = kResBars;
		resBounce = false;
		resLeft = resBars > 0 ? static_cast<int64_t>(resBars * resBarFrames()) : -1;
		if (resBars > 0)
			guide.say("RESAMPLE S%d: %s", resSlot + 1, kResLenNames[clampi(resLen, 0, RL_COUNT - 1)]);
		else
			guide.say("RESAMPLE S%d  Record=stop", resSlot + 1);  // (lot2012 graine3) Record alone stops it
	}
	/// (corr flux F7) The frames of a bar at the take's tempo.
	double resBarFrames() const { return resBarTicks / 24.0 * 60.0 / std::max(20.f, resBpm > 0.f ? resBpm : bpm) * sampleRate; }
	/// (graine2) The preview's sample, added to the output (nothing allocated: the
	/// buffer read by the loader's thread, given back to it when done).
	void previewSample(float& l, float& r) {
		if (prevOld && loader.giveBack(prevOld))  // one given back late (the worker's queue was full)
			prevOld = nullptr;
		if (!prevOld)
			if (SlotBuf* b = loader.takePreview()) {
				prevOld = prevBuf;
				prevBuf = b;
				prevPos = 0.0;
				prevStop = !prevAllowed;  // read after FILES was closed: given back unheard
				if (prevOld && loader.giveBack(prevOld))
					prevOld = nullptr;
			}
		if (!prevBuf)
			return;
		if (prevStop || prevPos >= static_cast<double>(prevBuf->frames)) {
			if (!prevOld) {
				prevStop = false;
				prevOld = prevBuf;
				prevBuf = nullptr;
				if (loader.giveBack(prevOld))
					prevOld = nullptr;
			}
			return;
		}
		float a, b;
		prevBuf->read(prevPos, a, b);
		const float k = 0.5f * kFullScaleVolts / 32768.f;
		l += a * k;
		r += b * k;
		prevPos += static_cast<double>(prevBuf->rate) / static_cast<double>(sampleRate);
	}
	void resGateCheck(float l, float r) {
		if (resArmed && resGate && std::max(std::fabs(l), std::fabs(r)) > kResGateVolts)
			startResample();
	}
	static void resSourceName(int src, char* out, size_t size) {
		static const char* const kNames[RS_SLOT1] = {"OWN", "MASTER", "MST-GRN", "IN"};
		if (src >= 0 && src < RS_SLOT1)
			std::snprintf(out, size, "%s", kNames[src]);
		else if (src >= RS_BUS1)  // (lot1512 resample, nuit)
			std::snprintf(out, size, "BUS %c", 'A' + clampi(src - RS_BUS1, 0, 3));
		else if (src >= RS_REC1)
			std::snprintf(out, size, "REC T%d", clampi(src - RS_REC1, 0, 7) + 1);
		else
			std::snprintf(out, size, "SLOT %d", clampi(src - RS_SLOT1, 0, 15) + 1);
	}
	void resFeed(float l, float r) {
		if (!resRecording)
			return;
		const float k = 32767.f / kFullScaleVolts;
		auto q = [k](float x) {
			float v = x * k;
			return static_cast<int16_t>(v > 32767.f ? 32767 : (v < -32767.f ? -32767 : static_cast<int>(std::lround(v))));
		};
		int16_t* d = resNow->data.data();
		d[static_cast<size_t>(resFrames) * 2] = q(l);
		d[static_cast<size_t>(resFrames) * 2 + 1] = q(r);
		resFrames++;
		if (resFrames >= resCapacity() || (resLeft > 0 && --resLeft == 0))
			finishResample();
	}
	void finishResample() {
		resRecording = false;
		takeEnds();
		if (!resNow)
			return;
		int16_t* d = resNow->data.data();
		for (int i = 0; i < kGuardFrames * 2; i++)
			d[static_cast<size_t>(resFrames) * 2 + i] = 0;
		resNow->frames = resFrames;
		resNow->rate = sampleRate;
		ResDone done;
		done.b = resNow;
		done.slot = resSlot;
		done.bpm = resBpm;
		done.barTicks = resBarTicks;
		// (corr flux F7) the bars asked; FREE (or a take cut by the buffer's end):
		// the whole bars it holds, cut on the last bar line when there is one.
		done.bars = 0;
		if (resBpm > 0.f) {
			const double bar = resBarFrames();
			if (resBars > 0 && resLeft == 0)
				done.bars = resBars;
			else if (resFrames >= static_cast<int>(bar)) {
				done.bars = static_cast<int>(resFrames / bar);
				const int keep = static_cast<int>(std::lround(done.bars * bar));
				if (keep < resFrames) {
					for (int i = keep * 2; i < resFrames * 2; i++)
						d[i] = 0;
					resFrames = keep;
					resNow->frames = resFrames;
				}
			}
		}
		if (resFrames < 64 || !resDone.push(done))
			resKeep = resNow;
		else
			guide.say("RESAMPLE > S%d done", resSlot + 1);
		resNow = nullptr;
	}
	/// UI thread: a take done, analysed and put into its slot. True: one was
	/// (`slot` and the buffer's name say which; the module writes the file).
	bool takeResample(int& slot, SlotBuf*& out) {
		ResDone d;
		if (!resDone.pop(d))
			return false;
		SlotBuf* b = d.b;
		b->data.resize(static_cast<size_t>(b->frames + kGuardFrames) * 2u);
		b->data.shrink_to_fit();
		if (d.bpm > 0.f && d.bars > 0 && d.barTicks != 96)  // another meter than 4/4: its ticks too, read back by analyse()
			std::snprintf(b->name, sizeof(b->name), "graine_res%d_%dBPM_t%d", d.slot + 1, static_cast<int>(std::lround(d.bpm)), d.bars * d.barTicks);
		else if (d.bpm > 0.f)
			std::snprintf(b->name, sizeof(b->name), "graine_res%d_%dBPM", d.slot + 1, static_cast<int>(std::lround(d.bpm)));
		else
			std::snprintf(b->name, sizeof(b->name), "graine_res%d", d.slot + 1);
		analyse(*b);
		if (d.bpm > 0.f) {  // its tempo is Core's, exactly: four bars
			b->bpm = d.bpm;
			b->bpmNamed = true;
			b->bars = d.bars;
			b->ticks = d.barTicks != 96 ? d.bars * d.barTicks : 0;
			b->loopFrames = d.bars * (d.barTicks / 24.0) * 60.0 / d.bpm * b->rate;
		}
		slot = d.slot;
		out = b;
		return true;
	}

	// --- (step 3) the crossfader A <> B -------------------------------------------------------
	/// On when SCENE A and SCENE B (MACHINE) name two patterns that hold something.
	bool xfadeOn() const {
		const float* v = now();
		int a = static_cast<int>(std::lround(v[P_XA])), b = static_cast<int>(std::lround(v[P_XB]));
		return a >= 0 && b >= 0 && a != b && a < kScenes && b < kScenes && scene[a].used && scene[b].used;
	}
	/// (graine2) Where switch `k` of slot `s` goes from A's to B's along X-FADE:
	/// each its own point between 20 % and 80 % (they all flipped at the middle at once).
	static float switchPoint(int s, int k) { return 0.2f + 0.6f * static_cast<float>((s * 7 + k * 13) % 17) / 16.f; }
	/// The slots' settings at X-FADE: A's to B's. A number with notches (SLICES,
	/// TUNE...) walks through the notches between; a switch (MODE, TYPE...) flips
	/// at its own point (switchPoint), one after the other.
	static void mixKit(const Kit& a, const Kit& b, float x, Kit& out) {
		for (int s = 0; s < kSlots; s++) {
			const Sound& sa = a.slot[s];
			const Sound& sb = b.slot[s];
			Sound& o = out.slot[s];
			for (int k = 0; k < K_COUNT; k++) {
				if (!knobStepped(k))
					o.k[k] = sa.k[k] + (sb.k[k] - sa.k[k]) * x;
				else if (knob(k).unit == U_SWITCH)
					o.k[k] = x < switchPoint(s, k) ? sa.k[k] : sb.k[k];
				else
					o.k[k] = std::round(sa.k[k] + (sb.k[k] - sa.k[k]) * x);
			}
			const Sound& near = x < 0.5f ? sa : sb;
			o.lock = near.lock;
			std::memcpy(o.hand, near.hand, sizeof(o.hand));
		}
	}
	/// (graine2) The rack crossfader (core/RackXfade.hpp, Session + Shift + the
	/// strip): the slots' settings slide from what played to those of pattern B
	/// (mixKit: the switches one after the other). TAKE keeps B's, BACK what
	/// played, DROP what is there.
	bool rackX = false;
	int rackXTo = -1;
	Kit rackXFrom;
	void rackXfade(int p, float x) {
		if (!rackX) {
			keep("rack X-FADE");
			rackX = true;
			rackXFrom = kit;
		}
		rackXTo = p >= 0 && p < kScenes && scene[p].used ? p : -1;
		mixKit(rackXFrom, rackXTo >= 0 ? scene[rackXTo].kit : rackXFrom, clamp01(x), kit);
	}
	void rackXfadeEnd(int how) {
		if (!rackX)
			return;
		rackX = false;
		if (how == core::XF_BACK)
			kit = rackXFrom;
		else if (how == core::XF_TAKE && rackXTo >= 0)
			kit = scene[rackXTo].kit;
	}
	/// What plays: the slots' settings, or the crossfader's mix of them.
	// (corrmod) The knobs of the slots that MOD moves now: what it adds to each.
	static constexpr int kKnobMods = core::kModIns + core::kModRoutes;
	static_assert(kKnobMods <= KnobMoves::kMoves, "a place for every link");
	KnobMoves::Move (&knobMod)[KnobMoves::kMoves] = engine.moves.m;  // the engine adds them to the locks
	int knobMods = 0, knobModLeft = 0;
	KitMoved modKit;  // the slots moved alone are copied
	const KitMoved& kitMoved(const Kit& from) {
		modKit.base = &from;
		modKit.mask = 0;
		for (int i = 0; i < knobMods; i++) {
			const int s = knobMod[i].slot;
			if (!((modKit.mask >> s) & 1u)) {
				modKit.mask |= 1u << s;
				modKit.own[s] = from.slot[s];
			}
			float& v = modKit.own[s].k[knobMod[i].k];
			v = movedKnob(knobMod[i].k, v, knobMod[i].add);
		}
		return modKit;
	}
	void playKit(float& l, float& r) {
		const Kit& base = kitHeard();
		if (!knobMods) {
			knobModLeft = 0;
			engine.process(base, l, r);
			if (engine.late)
				lateHits();
			return;
		}
		if (--knobModLeft <= 0) {
			knobModLeft = 16;
			kitMoved(base);
		}
		modKit.base = &base;
		engine.process(modKit, l, r);
		if (engine.late)
			lateHits();
	}
	int knobPlace(int ref) const {
		if (ref < P_COUNT)
			return ref;
		if (ref >= kInsModRef && ref < kInsModRef + kInsModCount)
			return P_COUNT + ref - kInsModRef;
		int sl, k;
		if (knobModOf(ref, sl, k))
			for (int i = 0; i < knobMods; i++)
				if (knobMod[i].slot == sl && knobMod[i].k == k)
					return P_COUNT + kInsModCount + i;
		return -1;
	}
	bool insModWanted() const {
		const core::ModTable& t = modTable();
		int sl, n;
		for (int s = 0; s < core::kModIns; s++)
			if (t.valid(mod.a.target[s]) && insModRef(t.t[mod.a.target[s]].ref, sl, n))
				return true;
		for (int r = 0; r < core::kModRoutes; r++)
			if (mod.routeActive(r) && t.valid(mod.a.route[r].target) && insModRef(t.t[mod.a.route[r].target].ref, sl, n))
				return true;
		return false;
	}
	void knobModsWanted() {
		const core::ModTable& t = modTable();
		knobMods = 0;
		auto want = [&](int target) {
			int sl, k;
			if (!t.valid(target) || !knobModOf(t.t[target].ref, sl, k) || knobPlace(t.t[target].ref) >= 0)
				return;
			knobMod[knobMods].slot = static_cast<int16_t>(sl);
			knobMod[knobMods].k = static_cast<int16_t>(k);
			modVals[P_COUNT + kInsModCount + knobMods] = kit.slot[sl].k[k];
			knobMods++;
		};
		for (int s = 0; s < core::kModIns; s++)
			want(mod.a.target[s]);
		for (int r = 0; r < core::kModRoutes; r++)
			if (mod.routeActive(r))
				want(mod.a.route[r].target);
	}
	/// A setting of the table: as it plays, set (a macro, the XL), the one under an encoder.
	float refPlays(int ref) const {
		int sl, n;
		if (ref >= 0 && ref < P_COUNT)
			return now()[ref];
		if (insModRef(ref, sl, n))
			return insBase(sl, n);
		if (!knobModOf(ref, sl, n))
			return 0.f;
		float v = kit.slot[sl].k[n];
		for (int i = 0; i < knobMods; i++)
			if (knobMod[i].slot == sl && knobMod[i].k == n)
				v = movedKnob(n, v, knobMod[i].add);
		return v;
	}
	bool refGet(int ref, float& v) const {
		int sl, n;
		if (insModRef(ref, sl, n)) {
			const core::InsertState& st = engine.ins[sl].s;
			const core::InsertSpec& sp = core::insertSpec(st.fx);
			const int m = n > 0 && st.fx != core::IFX_NONE ? sp.main[n - 1] : -1;
			if (st.fx == core::IFX_NONE || (n > 0 && (m < 0 || m >= sp.count || sp.p[m].steps)))
				return false;  // nothing there, or a switch
			v = insBase(sl, n);
		}
		else if (knobModOf(ref, sl, n))
			v = kit.slot[sl].k[n];
		else
			return false;
		return true;
	}
	void refSet(int ref, float v) {
		int sl, n;
		if (knobModOf(ref, sl, n))
			kit.slot[sl].k[n] = clampKnob(n, v);
		else if (insModRef(ref, sl, n)) {
			core::InsertState& st = engine.ins[sl].s;
			const int m = n > 0 && st.fx != core::IFX_NONE ? core::insertSpec(st.fx).main[n - 1] : -1;
			if (n == 0)
				st.mix = clamp01(v);
			else if (m >= 0 && m < core::insertSpec(st.fx).count && !core::insertSpec(st.fx).p[m].steps)
				st.p[st.fx][m] = clamp01(v);
		}
		dirty = true;
	}
	int modRef(int enc) const {
		if (cvPage() || devPage == DP_CHAIN || heldScene() >= 0 || (view == V_STEPS && stepHeld >= 0))
			return -1;
		if (consoleOn())
			return knobModRef(enc, kConsoleKnob[clampi(consoleKind, 0, CK_COUNT - 1)]);
		if (insPage())
			return insTargetOf(enc);
		const int k = encoderKnob(enc);
		return k < 0 ? encoderParam(enc) : (knobModable(k) ? knobModRef(sel, k) : -1);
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
	const Kit& kitHeard() {
		if (!xfadeOn())
			return kit;
		if (--xCountdown <= 0) {
			xCountdown = 32;
			const float* v = now();
			int a = static_cast<int>(std::lround(v[P_XA])), b = static_cast<int>(std::lround(v[P_XB]));
			mixKit(scene[a].kit, scene[b].kit, clamp01(v[P_XFADE]), xKit);
		}
		return xKit;
	}

	// --- (step 3) the slices on the display ----------------------------------------------------
	/// 68 characters: the file's wave (" .:|"), '^' where a slice (or cue) starts.
	void sliceLine(char* out, size_t size) const {
		const int W = push::kDisplayWidth;
		if (size < static_cast<size_t>(W + 1)) {
			if (size)
				out[0] = 0;
			return;
		}
		const SlotBuf* b = file(sel);
		if (!b) {
			std::snprintf(out, size, "%s", "no file:         empty slot");  // (corr2 surface, S14) off the slot of the display
			return;
		}
		static const char kLev[5] = {' ', '.', ':', '|', '#'};
		for (int i = 0; i < W; i++) {
			int a = i * kWavePoints / W, z = std::max(a + 1, (i + 1) * kWavePoints / W);
			int m = 0;
			for (int j = a; j < z && j < kWavePoints; j++)
				m = std::max(m, static_cast<int>(b->wave[j]));
			out[i] = kLev[clampi(m * 5 / 256, 0, 4)];
		}
		out[W] = 0;
		const Sound& so = kit.slot[sel];
		const int n = cueCount(so);
		double at[kSlicesMax + 1];
		int got = computeCues(*b, so, n, at);
		for (int c = 0; c < got; c++) {
			int i = clampi(static_cast<int>(at[c] / b->frames * W), 0, W - 1);
			out[i] = c == handSel && devPage == DP_PLUS ? '*' : '^';
		}
		// (graine3) The region's edges (START, END: encoders 3-4) and the head.
		const int a0 = clampi(static_cast<int>(at[0] / b->frames * W), 0, W - 1);
		const int a1 = clampi(static_cast<int>(at[got] / b->frames * W) - 1, 0, W - 1);
		const bool part = at[0] > 0.005 * b->frames || at[got] < 0.995 * b->frames;  // the whole file: no edges
		if (part && out[a0] != '*')
			out[a0] = '[';
		if (part && a1 > a0)
			out[a1] = ']';
		const float ph = engine.playhead(sel);
		if (ph >= 0.f)
			out[clampi(static_cast<int>(ph * W), 0, W - 1)] = '>';
	}

	// --- (step 2) the sequence ------------------------------------------------------------------
	/// The samples of a sixteenth at the tempo.
	double sixteenthSamples() const { return 60.0 / std::max(20.f, bpm) / 4.0 * sampleRate; }
	/// The hit of step `p` of track `t`: its sample (a lock: another slot), its
	/// cue or note, its velocity, its LEN, its locks.
	Hit stepHit(int t, const Step& p) const {
		Hit h;
		h.slot = p.smp >= 0 && p.smp < kSlots ? p.smp : t;
		h.track = t;
		h.vel = p.vel / 127.f;
		const Sound& so = kit.slot[h.slot];
		if (so.step(K_MODE) == M_NOTES) {
			int deg = p.cue >= 0 ? p.cue - kNoteCue0 : 0;
			h.semis = static_cast<float>(theory::degreeToSemitone(*scale, deg));
			h.cue = -1;
		}
		else
			h.cue = p.cue >= 0 && p.cue < kSlicesMax ? p.cue : -1;
		h.gateSamples = p.len > 0 ? static_cast<int64_t>(p.len * sixteenthSamples()) : -1;
		for (int k = 0; k < kStepLocks; k++) {
			h.lockK[k] = p.lockK[k];
			h.lockV[k] = p.lockV[k];
		}
		h.slide = p.slide != 0;  // (lot2012 graine3)
		return h;
	}
	/// (lot2012 mesure2) The step of a track of `len` steps sixteenth `six` plays, and its
	/// pass: counted from the bar line the rack's meter counts from (a track of a bar of
	/// 3/4 falls on its bar lines; 16 steps against 3/4 turn across them). 4/4 from 0:
	/// six % len and six / len, as before.
	static int64_t barSix(int64_t six) { return six - core::meter::current().origin / machine::kTicksPerStep; }
	static int barPos(int64_t six, int len) {
		const int64_t d = barSix(six);
		return static_cast<int>(((d % len) + len) % len);
	}
	/// (corrjeu, M9) The same in the machine's DIRECTION (core/PlayDir.hpp).
	int dir = core::DIR_FORWARD;
	int dirPos(int64_t six, int len, int track) const {
		const int64_t d = barSix(six);
		return dir == core::DIR_FORWARD || d < 0 ? barPos(six, len) : core::playDirIndex(dir, d, len, 0x6Au + static_cast<uint32_t>(track));
	}
	static int64_t barPass(int64_t six, int len) {
		const int64_t d = barSix(six);
		return d >= 0 ? d / len : -((-d + len - 1) / len);
	}
	/// At each sixteenth of Core: every track's step (its own length), PROB,
	/// COND, ENERGY below the middle thinning it out, the rolls (RETRIG).
	int64_t early[kSlots] = {-1, -1, -1, -1, -1, -1, -1, -1};  // (corr3) the sixteenth each track took early
	void runTick(int64_t tick) {
		int64_t six = 0;
		if (!machine::stepStarts(tick, swing, six))
			return;
		const float* v = now();
		const bool on = v[P_SEQ] > 0.5f;
		const float e = energy();
		const float drop = e < 0.5f ? (0.5f - e) * 2.f * v[P_NRG_SEQ] : 0.f;
		// (lot2012 graine3) MICRO: a step late waits its samples from its own
		// sixteenth; a step early starts from the sixteenth before, the gap to its
		// own (the swing in) less its MICRO.
		const double S = sixteenthSamples();
		const bool fine = core::Registry::get().transport.fineSwing.load(std::memory_order_relaxed);
		const bool eighths = core::swingEighths();
		const double gapNext = S * (6.0 + core::swingDelayTicks(six + 1, swing, eighths, fine) - core::swingDelayTicks(six, swing, eighths, fine)) / 6.0;
		for (int t = 0; t < kSlots; t++) {
			const Track& tr = seq.track[t];
			const int len = tr.length < 1 ? 16 : tr.length;
			const int st = dirPos(six, len, t);
			seqPos[t] = st;
			if (!on || tr.mute || engine.notesOff)  // (corr2 rythme, R1) Core's musical mute
				continue;
			const Step& p = tr.step[st];
			if (p.on() && p.micro >= 0)
				stepFire(t, st, six, len, tick, static_cast<int64_t>(std::lround(p.micro * S / kMicroPerSix)), drop);
			else if (p.on() && early[t] != six)  // (corr3) no sixteenth before to take it early (Play, a pattern): on time
				stepFire(t, st, six, len, tick, 0, drop);
			const int nx = dirPos(six + 1, len, t);
			const Step& q = tr.step[nx];
			if (q.on() && q.micro < 0)
				early[t] = six + 1, stepFire(t, nx, six + 1, len, tick, std::max<int64_t>(1, static_cast<int64_t>(std::lround(gapNext + q.micro * S / kMicroPerSix))), drop);
		}
		recFlush(six);  // (lot2012 graine3) what Record took in the sixteenth before
	}
	/// (lot2012 graine3) Step `st` of track `t` (sixteenth `six`): PROB, COND, ENERGY,
	/// then played `delay` samples from now (0 = now, as before), and its roll.
	void stepFire(int t, int st, int64_t six, int len, int64_t tick, int64_t delay, float drop) {
		{
			const Step& p = seq.track[t].step[st];
			const uint32_t dice = hash32(static_cast<uint32_t>(six) * 0x9E3779B1u + static_cast<uint32_t>(t) * 0x85EBCA6Bu);
			if (p.prob < 100 && (dice % 100u) >= p.prob)
				return;
			if (p.cond) {
				core::lapIs(static_cast<int64_t>(len) * machine::kTicksPerStep);  // (corrjeu) LAST
				bool pass = core::trigCondPasses(p.cond, barPass(six, len), rackFill, condPre[t], t > 0 ? condPre[t - 1] : false);
				if (!core::trigCondReadsOthers(p.cond))
					condPre[t] = pass;
				if (!pass)
					return;
			}
			if (drop > 0.f && st != 0 && static_cast<float>((dice >> 8) & 0xFFFF) / 65536.f < drop)
				return;
			Hit h = stepHit(t, p);
			if (!prepareHit(h.slot))
				return;
			h.shift = keyShiftOf(h.slot);  // struck later: in the key of now, and told to MOD and TRIG
			h.shifted = true;
			if (delay <= 0)
				play(h, tick);
			else
				engine.later(h, delay);
			seqHits++;
			if (p.retrig > 1) {  // a roll: the step cut in RETRIG hits, each a little softer
				const double gap = sixteenthSamples() / p.retrig;
				for (int r = 1; r < p.retrig; r++) {
					Hit hr = h;
					hr.vel = h.vel * (1.f - 0.08f * r);
					engine.later(hr, static_cast<int64_t>(gap * r) + (delay > 0 ? delay : 0));
				}
			}
		}
	}
	// STEPS: rows 8-5 = 32 steps of the track of the slot chosen (Left / Right:
	// 1-32 .. 97-128, graine2); row 4 = the track chosen (a step held: its SAMPLE lock);
	// row 3 = the mutes; rows 1-2 = the 16 cues (the pen; a step held: its cue).
	static constexpr int kRowTracks = 3, kRowMutes = 2;
	/// The cue of a pen pad: rows 1-2 = cues 1-16; NOTES: row 1 = the root's
	/// octave, row 2 = the one above (degrees).
	int penCueOf(int row, int col, bool notes) const {
		const int size = scale && scale->size > 0 ? scale->size : 7;
		return notes ? kNoteCue0 + (row == 1 ? size : 0) + col : penPageNow() * 16 + (row == 0 ? 0 : 8) + col;
	}
	int penPages() const { return clampi((cueCount(kit.slot[sel]) + 15) / 16, 1, kSlicesMax / 16); }
	int penPageNow() const { return clampi(penPage, 0, penPages() - 1); }
	/// What the pen writes on the slot chosen: a degree in NOTES (a slice's number there was a
	/// note far under the root), else a slice it has.
	int penNow() const {
		const Sound& so = kit.slot[sel];
		if (so.step(K_MODE) == M_NOTES)
			return penCue[sel] < kNoteCue0 ? kNoteCue0 : penCue[sel];
		return penCue[sel] < cueCount(so) ? penCue[sel] : 0;
	}
	/// Step `p` of the slot chosen plays a slot in NOTES (its cue is a degree).
	const Sound& soundOf(const Step& p) const { return kit.slot[p.smp >= 0 && p.smp < kSlots ? p.smp : sel]; }
	int stepOfPad(int row, int col) const { return seqPage * 32 + (push::kPadRows - 1 - row) * 8 + col; }
	void stepsPadDown(int row, int col, float vel) {
		Track& tr = seq.track[sel];
		if (row >= 4) {
			const int st = stepOfPad(row, col);
			if (st >= kStepsMax)
				return;
			Step& p = tr.step[st];
			if (deleteHeld) {
				if (p.on()) {
					keep("T%d step cleared", sel + 1);
					p = Step();
					guide.say("T%d step %d cleared", sel + 1, st + 1);  // (uifin)
				}
				return;
			}
			if (duplicateHeld) {  // (uifin) Duplicate + step + step = copy (all it carries), as FORET
				if (dupStep < 0 || dupStepTrack != sel) {
					dupStep = st;
					dupStepTrack = sel;
					guide.say("COPY STEP %d: tap where it goes", st + 1);
				}
				else if (st != dupStep) {
					keep("T%d step copied", sel + 1);
					p = tr.step[dupStep];
					guide.say("STEP %d COPIED TO %d", dupStep + 1, st + 1);
				}
				return;
			}
			stepHeld = st;
			stepTurned = false;
			stepWasOn = p.on();
			if (!p.on()) {
				keep("T%d step on", sel + 1);
				p = Step();
				p.vel = static_cast<uint8_t>(clampi(static_cast<int>(vel * 127.f), 1, 127));
				p.cue = kit.slot[sel].step(K_MODE) == M_LOOP ? -1 : static_cast<int8_t>(penNow());
				if (st >= tr.length)
					guide.say("step %d: past LENGTH %d", st + 1, tr.length);
			}
			return;
		}
		if (row == kRowTracks) {
			if (stepHeld >= 0) {  // the step held plays another slot's sample
				Step& p = tr.step[stepHeld];
				keepGesture(10000 + sel * kStepsMax + stepHeld, "sample lock");
				p.smp = static_cast<int8_t>(col == sel || p.smp == col ? -1 : col);
				stepTurned = true;
				guide.say("step %d: sample S%d", stepHeld + 1, (p.smp >= 0 ? p.smp : sel) + 1);
				return;
			}
			sel = col;
			sayFile(col);
			return;
		}
		if (row == kRowMutes) {
			keep("T%d mute", col + 1);
			seq.track[col].mute = !seq.track[col].mute;
			guide.say("T%d %s", col + 1, seq.track[col].mute ? "MUTED" : "plays");
			return;
		}
		// The pens: the cue (NOTES: the degree) of the new steps, or of the step held.
		const bool notes = kit.slot[sel].step(K_MODE) == M_NOTES;
		const int cue = penCueOf(row, col, notes);
		if (stepHeld >= 0) {
			keepGesture(12000 + sel * kStepsMax + stepHeld, "step cue");
			tr.step[stepHeld].cue = static_cast<int8_t>(cue);
			stepTurned = true;
		}
		else
			penCue[sel] = static_cast<int8_t>(cue);
		guide.say(notes ? "note: degree %d" : "cue %d", notes ? cue - kNoteCue0 + 1 : cue + 1);
		if (canHit(sel)) {  // heard, while the pad is held where it would last
			Step p;
			p.vel = 100;
			p.cue = static_cast<int8_t>(cue);
			Hit h = stepHit(sel, p);
			h.key = padKey(row, col);
			if (!notes && kit.slot[sel].step(K_PADMODE) == PM_TOGGLE)  // no pad here ends its loop
				h.gateSamples = static_cast<int64_t>(2.0 * sixteenthSamples());
			noteSlot[row][col] = static_cast<int8_t>(sel);
			play(h, running ? tickNow : -1);
		}
	}
	void stepsPadUp(int row, int col) {
		if (row < 4 || stepHeld < 0 || stepOfPad(row, col) != stepHeld)
			return;
		Step& p = seq.track[sel].step[stepHeld];
		if (stepWasOn && !stepTurned) {
			keep("T%d step off", sel + 1);
			p = Step();
		}
		stepHeld = -1;
	}
	/// A step held + encoder: CUE, VEL, LENGTH, PROB, COND, MICRO, RATCH, SLIDE (the charter's order;
	/// lot2012 graine3: MICRO and SLIDE, "--" before).
	void stepTurn(int enc, int delta) {
		if (stepHeld < 0)
			return;
		Step& p = seq.track[sel].step[stepHeld];
		if (!p.on())
			return;
		keepGesture(5200 + enc, "step");
		stepTurned = true;
		const int d = delta > 0 ? 1 : -1;
		switch (enc) {
			case core::SA_NOTE: p.cue = static_cast<int8_t>(clampi(p.cue + d, -1, soundOf(p).step(K_MODE) == M_NOTES ? kNoteCue0 + 27 : cueCount(soundOf(p)) - 1)); break;
			case core::SA_VEL: p.vel = static_cast<uint8_t>(clampi(p.vel + 4 * d, 1, 127)); break;
			case core::SA_LENGTH: p.len = static_cast<uint8_t>(clampi(p.len + d, 0, kStepsMax)); break;
			case core::SA_PROB: p.prob = static_cast<uint8_t>(clampi(p.prob + 5 * d, 0, 100)); break;
			case core::SA_COND: p.cond = static_cast<uint8_t>(clampi(p.cond + d, 0, core::kTrigConds - 1)); break;
			case core::SA_RATCH: p.retrig = static_cast<uint8_t>(clampi(p.retrig + d, 1, 8)); break;
			case core::SA_MICRO:  // (lot2012 graine3) 1/24 of a step a click, Shift: 1/240
				p.micro = static_cast<int8_t>(clampi(p.micro + d * (shift ? 1 : kMicroPerSix / 24), -kMicroMax, kMicroMax));
				break;
			case core::SA_SLIDE: p.slide = d > 0 ? 1 : 0; break;  // (lot2012 graine3)
			default: return;
		}
		char buf[16];
		stepAttrText(p, enc, buf, sizeof(buf));
		guide.say("step %d %s %s", stepHeld + 1, core::kAttrNames[enc], buf);
	}
	void stepAttrText(const Step& p, int enc, char* out, size_t size) const {
		switch (enc) {
			case core::SA_NOTE:
				if (p.cue < 0)
					std::snprintf(out, size, "WHOLE");
				else if (soundOf(p).step(K_MODE) == M_NOTES)
					std::snprintf(out, size, "deg %d", p.cue - kNoteCue0 + 1);
				else
					std::snprintf(out, size, "cue %d", p.cue + 1);
				break;
			case core::SA_VEL: std::snprintf(out, size, "%d", p.vel); break;
			case core::SA_LENGTH:
				if (p.len == 0)
					std::snprintf(out, size, "SOUND");
				else
					std::snprintf(out, size, "%d/16", p.len);
				break;
			case core::SA_PROB: std::snprintf(out, size, "%d%%", p.prob); break;
			case core::SA_COND: std::snprintf(out, size, "%s", core::trigCondName(p.cond)); break;
			case core::SA_RATCH: std::snprintf(out, size, "x%d", p.retrig); break;
			case core::SA_MICRO:  // (lot2012 graine3) in 1/24 of a step, as FORET says it
				if (p.micro % (kMicroPerSix / 24) == 0)
					std::snprintf(out, size, "%+d/24", p.micro / (kMicroPerSix / 24));
				else
					std::snprintf(out, size, "%+.1f/24", p.micro / static_cast<double>(kMicroPerSix / 24));
				break;
			case core::SA_SLIDE: std::snprintf(out, size, "%s", p.slide ? "ON" : "off"); break;
			default: std::snprintf(out, size, "--"); break;
		}
	}
	/// A step held + a knob turned in a Device tab: that knob locked on the
	/// step (six at most, lot2012 graine3; the seventh replaces the oldest).
	void lockTurn(int k, int delta) {
		if (stepHeld < 0 || k < 0 || k >= K_COUNT)
			return;
		Step& p = seq.track[sel].step[stepHeld];
		if (!p.on())
			return;
		if (k == K_LAUNCH || k == K_FOLLOW || k == K_FBARS || k == K_KEYFIT || k == K_LEVELS || k == K_ROLE) {  // the slot's own: a step does not play them
			stepTurned = true;
			guide.say("%s: no lock on a step", knob(k).shortName);
			return;
		}
		keepGesture(5300 + k, "lock");
		stepTurned = true;
		const float base = kit.slot[p.smp >= 0 && p.smp < kSlots ? p.smp : sel].k[k];
		const int i = p.lockSlot(lockCode(k, base), lockQuant(k, base));
		const KnobDef& d = knob(k);
		float v = lockValue(p.lockK[i], p.lockV[i], base);
		if (knobStepped(k))
			v = core::families::stepsValue(d.unit == U_SWITCH ? d.steps : nullptr, d.min, d.max, v, delta, shift);  // (familles)
		else
			v += (d.max - d.min) * 0.01f * static_cast<float>(delta) * (shift ? 0.25f : 1.f) * 2.5f;
		p.lockK[i] = lockCode(k, v);
		p.lockV[i] = stepKnob(k, base, v);
		char buf[16];
		knobText(k, lockValue(p.lockK[i], p.lockV[i], base), buf, sizeof(buf));
		core::offsetColumn(buf, sizeof(buf), core::unpackStep(p.lockV[i]));
		guide.say("step %d LOCK %s %s", stepHeld + 1, d.shortName, buf);
	}

	/// (graine2) A step held on FX 2/4 INSERT: encoder 2 (MIX) or 4-8 (the main
	/// settings, a continuous one) locked on the step, for the slot shown (A or
	/// B). True: the turn is taken.
	bool insLockTurn(int enc, int delta) {
		if (stepHeld < 0)
			return false;
		Step& p = seq.track[sel].step[stepHeld];
		if (!p.on())
			return false;
		const int slot = p.smp >= 0 ? p.smp : sel;
		const core::InsertState& st = engine.ins[slot].s;
		const bool b = st.edit != 0;
		const int fx = b ? st.fx2 : st.fx;
		if (enc != 1 && enc < 3)
			return false;
		if (fx == core::IFX_NONE) {
			guide.say("%s", b ? "Step lock: slot B empty" : "Step lock: slot A empty");
			return true;
		}
		int code;
		float base;
		if (enc == 1) {
			code = kLockIns + (b ? 6 : 0);
			base = b ? st.mix2 : st.mix;
		}
		else {
			const int m = core::insertSlotOf(st, 0, enc, false);
			if (m < 0 || m >= core::insertSpec(fx).count || core::insertSpec(fx).p[m].steps)
				return false;
			code = kLockIns + (b ? 6 : 0) + 1 + (enc - 3);
			base = st.p[fx][m];
		}
		keepGesture(5300 + code, "lock");
		stepTurned = true;
		const int i = p.lockSlot(code, lockQuant(code, base));  // (lot2012 graine3) six, the oldest goes
		float v = lockValue(code, p.lockV[i], base) + 0.025f * static_cast<float>(delta) * (shift ? 0.25f : 1.f);
		p.lockV[i] = core::packStep(core::stepStore(base, v));
		guide.say("step %d LOCK %s %d%%", stepHeld + 1, enc == 1 ? (b ? "B mix" : "mix") : core::insertNameOf(st, 0, enc, false),
		          static_cast<int>(std::lround(lockValue(code, p.lockV[i], base) * 100.f)));
		return true;
	}

	// --- the pads ------------------------------------------------------------------------------------
	static constexpr int kRowSlots = 7, kRowSelect = 6, kRowStop = 4;
	static constexpr int kRowPadFx = 5;  // (graine3) row 6: the pad effects
	/// NOTES: the semitones of the pad (row, col) in Core's key (row 1 = the
	/// root's octave), -999 = not a key.
	float noteSemis(int row, int col) const {
		if (row < 0 || row > 3)
			return -999.f;
		const int size = scale && scale->size > 0 ? scale->size : 7;
		int degree = (row - 1 + noteOct) * size + col;
		return static_cast<float>(theory::degreeToSemitone(*scale, degree));
	}
	/// NOTES: the degree of a pad (the steps' cue), -999 = not a key.
	int noteDegree(int row, int col) const {
		if (row < 0 || row > 3)
			return -999;
		const int size = scale && scale->size > 0 ? scale->size : 7;
		return (row - 1 + noteOct) * size + col;
	}
	int padKey(int row, int col) const { return row * push::kPadCols + col; }
	/// (clavier) A MIDI keyboard plays the slot chosen in NOTES: the note at which its file is
	/// heard as it is. KEY fits it to the rack's: the tonic by C4; its key not known: C4.
	bool noteKeys() const { return has(sel) && kit.slot[sel].step(K_MODE) == M_NOTES; }
	int noteHome() const {
		const SlotBuf* b = file(sel);
		return 60 + (b && b->key >= 0 && kit.slot[sel].on(K_KEYFIT) ? theory::floorMod(root, 12) : 0);
	}
	/// A key of it: its own note, whatever the pads show. RECORD: the degree, what is left
	/// to the note as the step's pitch lock.
	void noteDown(int row, int col, int note, int velocity) {
		if (!noteKeys())
			return;
		padDownNow[row][col] = true;
		noteSlot[row][col] = static_cast<int8_t>(sel);
		const int semis = note - noteHome(), deg = clampi(theory::pitchToDegree(*scale, 0, semis), -kNoteCue0, 63 - kNoteCue0);
		Hit h = hitOf(sel, -1, velocity <= 0 ? 0.8f : clampi(velocity, 1, 127) / 127.f, padKey(row, col), static_cast<float>(semis));
		play(h, running ? tickNow : -1);
		h.xsemis = static_cast<float>(semis - theory::degreeToSemitone(*scale, deg));
		recTake(sel, h, kNoteCue0 + deg);
	}
	/// (29/12) The notes of another machine (CHANT: WHO PLAYS IT; MOD:FOLLOW), note `c` of its line, volts from C4. The
	/// slot a MIDI keyboard would play: the one chosen, or the first in NOTES when it is not. In another mode: the slot
	/// chosen, moved by the note.
	static constexpr int kLineNotes = 8, kLineKey = 520;  // no pad's key
	int8_t lineSlot[kLineNotes] = {-1, -1, -1, -1, -1, -1, -1, -1};
	void lineDown(int c, float volts, float vel) {
		if (c < 0 || c >= kLineNotes)
			return;
		lineUp(c);
		int s = sel;
		for (int k = 0; k < kSlots && !noteKeys(); k++)
			if (has(k) && kit.slot[k].step(K_MODE) == M_NOTES) {
				s = k;
				break;
			}
		if (!canHit(s))
			return;
		const bool notes = kit.slot[s].step(K_MODE) == M_NOTES;
		const SlotBuf* b = file(s);
		const int home = notes && b && b->key >= 0 && kit.slot[s].on(K_KEYFIT) ? theory::floorMod(root, 12) : 0;
		const float semis = std::max(-48.f, std::min(48.f, 12.f * volts)) - static_cast<float>(home);
		Hit h = hitOf(s, -1, std::max(0.05f, std::min(1.f, vel > 0.f ? vel : 0.8f)), kLineKey + c, notes ? semis : 0.f);
		if (!notes)
			h.xsemis = semis;
		if (play(h, running ? tickNow : -1))
			lineSlot[c] = static_cast<int8_t>(s);
	}
	void lineUp(int c) {
		if (c < 0 || c >= kLineNotes || lineSlot[c] < 0)
			return;
		const int s = lineSlot[c], pm = kit.slot[s].step(K_PADMODE);
		if (kit.slot[s].step(K_MODE) == M_NOTES || pm == PM_GATE || pm == PM_LOOP)
			engine.release(s, kLineKey + c);
		lineSlot[c] = -1;
	}
	void sayFile(int s) {
		const SlotBuf* b = file(s);
		if (!b) {
			guide.say("S%d empty: Shift+Browse", s + 1);
			return;
		}
		guide.say("S%d %.22s", s + 1, b->name);
	}
	void padDown(int row, int col, int velocity) {
		if (row < 0 || row >= push::kPadRows || col < 0 || col >= push::kPadCols)
			return;
		padDownNow[row][col] = true;
		const float vel = velocity <= 0 ? 0.8f : (velocity >= 127 ? 1.f : velocity / 127.f);
		if (newHeld && (row == 0 || (row == 2 && genPager.styleAtRow3(col, GS_COUNT) >= 0))) {  // New held + row 1 = GEN in that style  // (lot 1212 styles) row 3: the page after
			newUsed = true;
			int st = row == 2 ? genPager.styleAtRow3(col, GS_COUNT) : genPager.styleAt(col, GS_COUNT);
			if (st >= 0)
				genAsk(st);
			return;
		}
		if (newHeld)
			newUsed = true;  // (uifin) New held + another pad: the pad's gesture, no MUTATE at New's release (as SEVE)
		if (cvPage() && row == core::kModPadRow) {
			modPadDown(col);
			return;
		}
		if (view == V_LAUNCH) {
			launchPadDown(row, col, vel);
			return;
		}
		if (view == V_STEPS) {
			stepsPadDown(row, col, vel);
			return;
		}
		noteSlot[row][col] = static_cast<int8_t>(row == kRowSlots ? col : sel);
		if (row == kRowSlots || row == kRowSelect) {
			const int s = col;
			if (deleteHeld && row == kRowSlots) {
				if (has(s))
					dropFile(s);
				return;
			}
			if (duplicateHeld) {
				if (dupFrom < 0) {
					dupFrom = s;
					guide.say("S%d: tap the slot to copy to", s + 1);
				}
				else if (dupFrom != s) {
					keep("S%d settings copied", s + 1);
					kit.slot[s] = kit.slot[dupFrom];
					insPut(s, engine.ins[dupFrom].s);  // (graine2) its insert too
					guide.say("S%d settings > S%d", dupFrom + 1, s + 1);
					dupFrom = -1;
				}
				return;
			}
			if (shift && row == kRowSlots) {
				keep("S%d lock", s + 1);
				kit.slot[s].lock = !kit.slot[s].lock;
				guide.say("S%d %s", s + 1, kit.slot[s].lock ? "LOCKED (GEN passes)" : "unlocked");
				return;
			}
			sel = s;
			if (row == kRowSelect) {
				sayFile(s);
				return;
			}
			if (!canHit(s)) {
				sayFile(s);
				return;
			}
			const int pm = kit.slot[s].step(K_PADMODE);
			if (pm == PM_TOGGLE && (engine.slotPlays(s) || (ask[s].on && !ask[s].stop))) {
				stopSlot(s);
				return;
			}
			const Hit h = hitOf(s, -1, vel, padKey(row, col));
			launch(s, h);
			if (kit.slot[s].step(K_MODE) != M_LOOP && kit.slot[s].step(K_LAUNCH) == LQ_NOW)
				recTake(s, h, -1);  // (lot2012 graine3) a hit heard at once: written
			return;
		}
		if (row == kRowStop) {
			if (engine.slotPlays(col) || ask[col].on) {
				stopSlot(col);
				guide.say("S%d stop", col + 1);
			}
			return;
		}
		if (row == kRowPadFx) {  // (graine3) the SP-404's effects, held
			padFx.press(col, sixteenthSamples() * 4.0, sampleRate);
			guide.say("%s (held)", PadFx::name(col));
			return;
		}
		const Sound& so = kit.slot[sel];
		if (so.step(K_MODE) == M_NOTES) {
			float st = noteSemis(row, col);
			if (st > -900.f && canHit(sel)) {
				Hit h = hitOf(sel, -1, vel, padKey(row, col), st);
				play(h, running ? tickNow : -1);
				const int deg = clampi(noteDegree(row, col), -kNoteCue0, 63 - kNoteCue0);  // the rest of the way in the pitch lock, as noteDown
				h.xsemis = st - static_cast<float>(theory::degreeToSemitone(*scale, deg));
				recTake(sel, h, kNoteCue0 + deg);  // (lot2012 graine3) the degree
			}
			return;
		}
		const bool levels = so.step(K_LEVELS) != LV_OFF && devPage != DP_PLUS;
		if (levels && row <= 1) {  // (graine3) 16 LEVELS: rows 1-2, the slot spread over 16 pads
			if (!has(sel)) {
				sayFile(sel);
				return;
			}
			const Hit h = levelHit(row * 8 + col, vel, padKey(row, col));
			play(h, running ? tickNow : -1);
			recTake(sel, h, -1);  // (lot2012 graine3) its level as the step's lock (PITCH: semitones)
			return;
		}
		if (row <= 3) {  // (graine3) rows 1-4: 32 cues a page (Octave: slices 33-64); with LEVELS rows 3-4 = cues 1-16
			int cue = levels ? (row - 2) * 8 + col : padCue(row, col);
			if (!has(sel) && canHit(sel)) {
				const Hit h = hitOf(sel, -1, vel, padKey(row, col), static_cast<float>(col));
				play(h, running ? tickNow : -1);
				recTake(sel, h, -1);
				return;
			}
			if (!has(sel)) {
				sayFile(sel);
				return;
			}
			if (devPage == DP_PLUS && deleteHeld) {  // + TRANCHE, Delete + pad: that cut goes
				removeCut(cue);
				return;
			}
			if (devPage == DP_PLUS && engine.slotPlays(sel)) {  // + TRANCHE while it plays: a cut there (live chop)
				chopNow();
				return;
			}
			if (cue >= cuesReal(sel, so))
				return;  // past the last slice
			if (so.step(K_MODE) == M_LOOP)  // a cue of a loop: a launch from there
				launch(sel, hitOf(sel, cue, vel, padKey(row, col)));
			else {
				const Hit h = hitOf(sel, cue, vel, padKey(row, col));
				play(h, running ? tickNow : -1);
				recTake(sel, h, cue);  // (lot2012 graine3)
			}
		}
	}
	/// (uifin) The pads show something else (`to`): what the fingers hold is let go, and
	/// their releases do nothing more. Note and Track are the same pads: nothing moves.
	void viewTo(int to) {
		const bool playNow = view == V_PLAY || view == V_TRACK, playNext = to == V_PLAY || to == V_TRACK;
		if (to != view && !(playNow && playNext))
			letPadsGo();
		if (to != view)
			stepHeld = dupStep = -1;
		view = to;
	}
	void letPadsGo() {
		for (int r = 0; r < push::kPadRows; r++)
			for (int c = 0; c < push::kPadCols; c++)
				if (padDownNow[r][c]) {
					padDownNow[r][c] = false;
					padLetGo(r, c);
				}
	}
	void padUp(int row, int col) {
		if (row < 0 || row >= push::kPadRows || col < 0 || col >= push::kPadCols || !padDownNow[row][col])
			return;
		padDownNow[row][col] = false;
		if (view == V_STEPS)
			stepsPadUp(row, col);
		padLetGo(row, col);
	}
	void padLetGo(int row, int col) {
		if (view == V_STEPS)
			engine.release(noteSlot[row][col], padKey(row, col));  // the note a pen let hear
		if (view != V_PLAY && view != V_TRACK)  // (graine3) Track's pads are Note's
			return;
		if (row == kRowPadFx) {  // (graine3) let go: the live sound again
			padFx.release(col);
			return;
		}
		const int s = noteSlot[row][col];  // the slot it played, not the one chosen since
		const int pm = kit.slot[s].step(K_PADMODE);
		const bool notes = kit.slot[s].step(K_MODE) == M_NOTES;
		if (pm == PM_GATE || pm == PM_LOOP || notes) {
			engine.release(s, padKey(row, col));
			recLet(padKey(row, col));
			if (ask[s].on && !ask[s].stop && ask[s].hit.key == padKey(row, col))
				ask[s].on = false;  // let go before its grid: nothing
		}
	}
	/// CLIP: column = slot, row 8 = the first pattern of the page.
	int sceneOfRow(int row) const { return launchPage * 8 + (push::kPadRows - 1 - row); }
	void launchPadDown(int row, int col, float vel) {
		const int sc = sceneOfRow(row), s = col;
		if (sc < 0 || sc >= kScenes)
			return;
		if (!scene[sc].used) {
			guide.say("%s empty: hold scene = store", session::sceneTag(sc));
			return;
		}
		if (clipWaits(s) == sc || (clipOf[s] == sc && clipWaits(s) < 0 && engine.slotPlays(s))) {
			stopSlot(s);
			guide.say("S%d %s stop", s + 1, session::sceneTag(sc));
			return;
		}
		if (!has(s)) {
			sayFile(s);
			return;
		}
		sel = s;
		const int q = clampi(scene[sc].kit.slot[s].step(K_LAUNCH), 0, LQ_COUNT - 1);
		Ask& a = ask[s];
		a.from = sc;
		a.sound = scene[sc].kit.slot[s];
		a.ins = scene[sc].ins[s];
		if (running && q != LQ_NOW) {  // on the grid of the pattern tapped, its settings then
			a.on = true;
			a.stop = false;
			a.q = q;
			a.hit = hitOf(s, -1, vel, -1);
		}
		else {
			askTake(s);
			launch(s, hitOf(s, -1, vel, -1));
		}
		guide.say("S%d < %s %s", s + 1, session::sceneTag(sc), scene[sc].name);
	}

	// --- MOD: CV IN / CV OUT -----------------------------------------------------------------------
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

	// --- (graine3) 16 LEVELS (MPC) ------------------------------------------------------------------
	/// Pad `i` (0..15, row 1 then row 2) of slot `sel` as LEVELS spreads it:
	/// PITCH -8..+7 semitones (pad 9 = as it is), FILTER, VELOCITY, START (16
	/// places of the region), DECAY (short to whole).
	static float insBase(const core::InsertState& in, int code) {
		const bool b = code >= kLockIns + 6;
		const int s = (code - kLockIns) % 6;
		if (!s) return b ? in.mix2 : in.mix;
		const int fx = b ? in.fx2 : in.fx, m = core::insertSpec(fx).main[s - 1];
		return m >= 0 && m < core::insertSpec(fx).count ? in.p[fx][m] : 0.f;
	}
	static uint16_t stepKnob(int k, float base, float v) {
		if (knobStepped(k)) return lockQuant(k, v);
		const KnobDef& d = knob(k);
		float span = d.max - d.min;
		return span > 0.f ? core::packStep(core::stepStore((base - d.min) / span, (v - d.min) / span)) : lockQuant(k, v);
	}
	Hit levelHit(int i, float vel, int key) const {
		Hit h = hitOf(sel, -1, vel, key);
		const Sound& so = kit.slot[sel];
		i = clampi(i, 0, 15);
		const float f = (i + 1) / 16.f;
		switch (so.step(K_LEVELS)) {
			case LV_PITCH: h.xsemis = static_cast<float>(i - 8); break;
			case LV_FILTER:
				h.lockK[0] = K_CUTOFF;
				h.lockV[0] = stepKnob(K_CUTOFF, so.k[K_CUTOFF], 0.15f + 0.85f * f);
				break;
			case LV_VEL: h.vel = f; break;
			case LV_START: {
				const float a = clamp01(so.k[K_START]), e = clamp01(so.k[K_END]);
				h.lockK[0] = K_START;
				h.lockV[0] = stepKnob(K_START, so.k[K_START], a + (e > a ? e - a : 1.f - a) * i / 16.f);
				break;
			}
			case LV_DECAY:
				h.lockK[0] = K_DECAY;
				h.lockV[0] = stepKnob(K_DECAY, so.k[K_DECAY], 0.15f + 0.85f * i / 15.f);
				break;
			default: break;
		}
		return h;
	}

	// --- (graine3) the cues on the pads, the live chop ----------------------------------------------
	/// (a slot of 32 cues or fewer has one page, whatever the page of the others)
	int padCue(int row, int col) const { return (cueCount(kit.slot[sel]) > 32 ? cuePage : 0) * 32 + row * 8 + col; }
	/// A cut placed where slot `sel` plays now (the HAND cut takes the cuts heard
	/// first): the slices of TRANCHES, the markers of a long file in ONE.
	/// (app) `have`: the cuts it really has, when they are fewer than SLICES says; 0 = as many as it says.
	bool chopAt(double frac, int have = 0) {
		Sound& so = kit.slot[sel];
		const SlotBuf* b = file(sel);
		if (!b)
			return false;
		keep("S%d chop", sel + 1);
		if (have > 0)
			so.k[K_SLICES] = static_cast<float>(have);
		if (so.step(K_CUT) != CUT_HAND) {
			if (so.step(K_MODE) == M_SLICE)
				handFromCut(so);
			else {  // ONE, BOUCLE: the markers start from the start alone
				for (int c = 0; c < kSlicesMax; c++)
					so.hand[c] = c == 0 ? 0 : 65535;
				so.k[K_SLICES] = 1.f;
			}
			so.k[K_CUT] = CUT_HAND;
		}
		int n = clampi(so.step(K_SLICES), 1, kSlicesMax);
		const double len = static_cast<double>(b->frames);
		double from = clamp01(so.k[K_START]) * len, to = clamp01(so.k[K_END]) * len;
		if (to < from + 64.0) {
			from = 0.0;
			to = len;
		}
		const double r = (frac * len - from) / (to - from);
		if (!(r > 0.0 && r < 1.0) || n >= kSlicesMax) {
			guide.say(n >= kSlicesMax ? "S%d: 64 cuts, no more" : "S%d: outside the region", sel + 1);
			return false;
		}
		const int u = clampi(static_cast<int>(std::lround(r * 65535.0)), 1, 65534);
		int at = n;
		for (int c = 1; c < n; c++)
			if (so.hand[c] > u) {
				at = c;
				break;
			}
		if (std::abs(static_cast<int>(so.hand[at - 1]) - u) < 64 || (at < n && std::abs(static_cast<int>(so.hand[at]) - u) < 64))
			return false;  // a cut is already there
		for (int c = n; c > at; c--)
			so.hand[c] = so.hand[c - 1];
		so.hand[at] = static_cast<uint16_t>(u);
		so.k[K_SLICES] = static_cast<float>(std::max(2, n + 1));
		if (n == 1)
			so.k[K_SLICES] = 2.f;
		handSel = at;
		guide.say("S%d CUT %d at %d%%", sel + 1, at + 1, static_cast<int>(r * 100.0));
		return true;
	}
	bool chopNow() {
		const float ph = engine.playhead(sel);
		return ph >= 0.f && chopAt(ph);
	}
	void removeCut(int c) {
		Sound& so = kit.slot[sel];
		const int n = so.step(K_SLICES);
		if (so.step(K_CUT) != CUT_HAND || c < 1 || c >= n || n <= 2) {
			guide.say("S%d: no cut to remove there", sel + 1);
			return;
		}
		keep("S%d cut removed", sel + 1);
		for (int i = c; i < kSlicesMax - 1; i++)
			so.hand[i] = so.hand[i + 1];
		so.hand[kSlicesMax - 1] = 65535;
		so.k[K_SLICES] = static_cast<float>(n - 1);
		handSel = clampi(handSel, 1, n - 2);
		guide.say("S%d: cut %d removed", sel + 1, c + 1);
	}

	// --- the special encoders ------------------------------------------------------------------------
	/// HAND starts from the cut heard (the attacks, equal parts, the beat):
	/// the slices' starts as fractions of START..END.
	void handFromCut(Sound& so) const {
		const int n = cueCount(so);
		const SlotBuf* b = file(sel);
		double at[kSlicesMax + 1];
		int got = b ? computeCues(*b, so, n, at) : 0;
		for (int c = 0; c < kSlicesMax; c++) {
			double f = c < got && got > 0 && at[got] > at[0] ? (at[c] - at[0]) / (at[got] - at[0]) : 1.0;
			if (!b)
				f = c < n ? static_cast<double>(c) / n : 1.0;
			so.hand[c] = static_cast<uint16_t>(clampi(static_cast<int>(std::lround(f * 65535.0)), 0, 65535));
		}
		for (int c = 1; c < n && c < kSlicesMax; c++)  // in order
			if (so.hand[c] <= so.hand[c - 1])
				so.hand[c] = static_cast<uint16_t>(std::min(65535, so.hand[c - 1] + 1));
	}
	/// (corrjeu) The Euclid of the slot chosen (as LIANE's): its hits in LENGTH, and the first one.
	int euclidCount(int& first) const { return euclidCount(first, sel); }
	int euclidCount(int& first, int slot) const {
		const Track& t = seq.track[slot];
		int n = 0;
		first = -1;
		for (int k = 0; k < clampi(t.length, 1, kStepsMax); k++)
			if (t.step[k].on()) {
				n++;
				first = first < 0 ? k : first;
			}
		return n;
	}
	/// Pulses: one hit more or less, all spread over LENGTH from the first one; a step that
	/// stays a hit keeps all it holds, a new one takes the velocity and the cue of the first.
	/// Rotate: the steps of LENGTH turned by one, with what they hold. One entry of Undo a run.
	void euclidTurn(bool rotate, int delta) {
		int first = -1;
		if (rotate)
			euclidRotate(sel, delta > 0 ? 1 : -1);
		else
			euclidSpread(sel, euclidCount(first) + (delta > 0 ? 1 : -1));
	}
	/// The LENGTH steps of a slot turned by `by`.
	void euclidRotate(int slot, int by) {
		Track& t = seq.track[slot];
		const int len = clampi(t.length, 1, kStepsMax), r = ((by % len) + len) % len;
		int first = -1;
		keepGesture(4600 + kSlots + slot, "Rotate");
		std::rotate(t.step, t.step + len - r, t.step + len);
		guide.say("T%d ROTATE: hit 1 on %d", slot + 1, euclidCount(first, slot) ? first + 1 : 0);
	}
	/// `hits` hits in the LENGTH of a slot.
	void euclidSpread(int slot, int hits) {
		Track& t = seq.track[slot];
		const int len = clampi(t.length, 1, kStepsMax);
		int first = -1;
		euclidCount(first, slot);
		keepGesture(4600 + slot, "Pulses");
		const int to = clampi(hits, 0, len);
		Step model;
		model.vel = first < 0 ? 100 : t.step[first].vel;
		model.cue = first < 0 ? static_cast<int8_t>(-1) : t.step[first].cue;
		const int from = first < 0 ? 0 : first;
		for (int k = 0; k < len; k++) {
			const bool hit = to > 0 && (((k - from + len) % len) * to) % len < to;
			if (hit && !t.step[k].on())
				t.step[k] = model;
			else if (!hit)
				t.step[k] = Step();
		}
		guide.say("T%d PULSES %d/%d", slot + 1, to, len);
	}
	void specialTurn(int code, int delta) {
		if (code == X_LIBERTE) {  // (corr2 surface, S8) turned here (was only a hint)
			libertyTurnHere(delta);
			if (genStyle == GS_FREE && genLiberty < core::kFreeFloor)  // (lot2012 retourD) FREE: the dose a GEN plays
				guide.say("FREEDOM %d%%  FREE plays %d%%", static_cast<int>(std::lround(genLiberty * 100.f)), static_cast<int>(std::lround(core::kFreeFloor * 100.f)));
			else
				guide.say("FREEDOM %d%%  next GEN", static_cast<int>(std::lround(genLiberty * 100.f)));
			return;
		}
		if (code == X_STYLE) {
			genStyle = core::families::styleTurn(kGenNames, genStyle, delta, shift);  // (familles)
			guide.say("STYLE %s: %s", core::families::styleFamily(kGenNames[genStyle]), kGenNames[genStyle]);
		}
		else if (code == X_HANDSEL) {
			const int n = cueCount(kit.slot[sel]);
			handSel = clampi(handSel + (delta > 0 ? 1 : -1), 1, n - 1);
			guide.say("HAND: slice %d", handSel + 1);
		}
		else if (code == X_HANDPOS) {
			keepGesture(4000 + sel, "hand cut");
			Sound& so = kit.slot[sel];
			if (so.step(K_CUT) != CUT_HAND)
				handFromCut(so);
			int lo = handSel > 0 ? so.hand[handSel - 1] + 1 : 0;
			int hi = handSel < cueCount(so) - 1 ? so.hand[handSel + 1] - 1 : 65535;
			int v = clampi(static_cast<int>(so.hand[handSel]) + delta * (shift ? 16 : 256), lo, hi);
			so.hand[handSel] = static_cast<uint16_t>(v);
			so.k[K_CUT] = CUT_HAND;
			guide.say("slice %d at %d%%", handSel + 1, v * 100 / 65535);
		}
		else if (code == X_TRKLEN) {
			keepGesture(4100 + sel, "track length");
			Track& t = seq.track[sel];
			// (graine2) one step at a time, any length 1..kStepsMax (25, 37...); Shift = 16 at a time.
			t.length = static_cast<uint8_t>(clampi(t.length + (delta > 0 ? 1 : -1) * (shift ? 16 : 1), 1, kStepsMax));
			guide.say("T%d LENGTH %d = %s", sel + 1, t.length, core::barsWord(t.length).t);
		}
		else if (code == X_PULSES || code == X_ROTATE)  // (corrjeu)
			euclidTurn(code == X_ROTATE, delta);
		else if (code == X_RESSRC) {  // (graine2)
			resSrc = clampi(resSrc + (delta > 0 ? 1 : -1), 0, RS_COUNT - 1);
			char n[12];
			resSourceName(resSrc, n, sizeof(n));
			guide.say("RESAMPLE from %s", n);
			dirty = true;
		}
		else if (code == X_GENFILES) {  // (graine3)
			genFiles = clampi(genFiles + (delta > 0 ? 1 : -1), 0, GF_COUNT - 1);
			guide.say(genFiles == GF_OFF ? "GEN: the files stay" : genFiles == GF_EMPTY ? "GEN: files for empty slots" : "GEN: new files (not locked)");
			dirty = true;
		}
		else if (code == X_RESDEST) {  // (graine3)
			resDest = clampi(resDest + (delta > 0 ? 1 : -1), 0, RD_COUNT - 1);
			guide.say(resDest == RD_FREE ? "RESAMPLE into a free slot" : "RESAMPLE into the slot shown");
			dirty = true;
		}
		else if (code == X_RESLEN) {  // (corr flux F7)
			resLen = clampi(resLen + (delta > 0 ? 1 : -1), 0, RL_COUNT - 1);
			guide.say(resLen == RL_FREE ? "RESAMPLE: until Record" : "RESAMPLE: %s", kResLenNames[resLen]);
			dirty = true;
		}
		else if (code == X_RESMUTE) {  // (lot1512 resample, nuit)
			resMute = delta > 0;
			guide.say(resMute ? "RES: muted slot taken" : "RES: muted slot stops");
			dirty = true;
		}
		else if (code == X_MUTE) {
			keep("T%d mute", sel + 1);
			seq.track[sel].mute = delta > 0;
			guide.say("T%d %s", sel + 1, seq.track[sel].mute ? "MUTED" : "plays");
		}
	}
	void specialText(int code, char* name, size_t ns, char* value, size_t vs) const {
		if (code == X_LIBERTE) {
			std::snprintf(name, ns, "%s", core::words::kLiberte);
			core::fmtValue(core::FMT_PCT, core::libertyDose(genLiberty, genStyle == GS_FREE), value, vs);  // (lot2012 retourD) the dose played
			return;
		}
		if (code == X_STYLE) {
			std::snprintf(name, ns, "%s", core::families::styleFamily(kGenNames[clampi(genStyle, 0, GS_COUNT - 1)]));
			std::snprintf(value, vs, "%s", kGenNames[clampi(genStyle, 0, GS_COUNT - 1)]);
		}
		else if (code == X_HANDSEL) {
			std::snprintf(name, ns, "Slice");
			std::snprintf(value, vs, "%d", handSel + 1);
		}
		else if (code == X_HANDPOS) {
			std::snprintf(name, ns, "Hand");
			std::snprintf(value, vs, "%d%%", kit.slot[sel].hand[handSel] * 100 / 65535);
		}
		else if (code == X_TRKLEN) {
			std::snprintf(name, ns, "Length");
			std::snprintf(value, vs, "%d", seq.track[sel].length);
		}
		else if (code == X_PULSES || code == X_ROTATE) {  // (corrjeu)
			int first = -1;
			const int n = euclidCount(first);
			std::snprintf(name, ns, code == X_PULSES ? "Pulses" : "Rotate");
			if (code == X_PULSES)
				std::snprintf(value, vs, "%d/%d", n, clampi(seq.track[sel].length, 1, kStepsMax));
			else if (first < 0)
				std::snprintf(value, vs, "--");
			else
				std::snprintf(value, vs, "%d", first + 1);
		}
		else if (code == X_RESSRC) {
			std::snprintf(name, ns, "Res.Src");
			resSourceName(resSrc, value, vs);
		}
		else if (code == X_GENFILES) {  // (graine3)
			std::snprintf(name, ns, "Gen.File");
			std::snprintf(value, vs, "%s", kGenFilesNames[clampi(genFiles, 0, GF_COUNT - 1)]);
		}
		else if (code == X_RESLEN) {  // (corr flux F7)
			std::snprintf(name, ns, "Res.Len");
			std::snprintf(value, vs, "%s", kResLenNames[clampi(resLen, 0, RL_COUNT - 1)]);
		}
		else if (code == X_RESMUTE) {  // (lot1512 resample, nuit)
			std::snprintf(name, ns, "Res.Mute");
			std::snprintf(value, vs, "%s", resMute ? "on" : "off");
		}
		else if (code == X_RESDEST) {
			std::snprintf(name, ns, "Res.Dst");
			std::snprintf(value, vs, "%s", kResDestNames[clampi(resDest, 0, RD_COUNT - 1)]);
		}
		else if (code == X_MUTE) {
			std::snprintf(name, ns, "Mute");
			std::snprintf(value, vs, "%s", seq.track[sel].mute ? "MUTED" : "off");
		}
		else {
			if (ns)
				name[0] = 0;
			if (vs)
				value[0] = 0;
		}
	}

	// --- (graine2) the bank ---------------------------------------------------------------------------
	void userCapture() {
		userSnap.kit = kit;
		userSnap.seq = seq;
		for (int i = 0; i < kSlots; i++)
			userSnap.ins[i] = engine.ins[i].s;
		for (int i = 0; i < P_COUNT; i++)
			userSnap.v[i] = set.v[i];
	}
	void userApply() {
		if (State* s = undo.keep("USER")) {
			capture(*s);
			std::memcpy(s->fileId, userIn.fileWas, sizeof(s->fileId));  // its files came in already
		}
		kit = userIn.kit;
		seq = userIn.seq;
		for (int i = 0; i < kSlots; i++)
			insPut(i, userIn.ins[i]);
		for (int i = 0; i < P_COUNT; i++)
			set.v[i] = clampParam(i, userIn.v[i]);
		dirty = true;
	}
	/// UI thread: a snapshot as text ("snd", "trk", "ins" lines, "par" = the params by key).
	static void userText(const UserSnap& u, std::string& out) {
		kitText(u.kit, "snd", out);
		seqText(u.seq, "trk", out);
		insText(u.ins, "ins", -1, out);
		for (int i = 0; i < P_COUNT; i++) {
			char key[24], b[48];
			controlKey(i, key, sizeof(key));
			std::snprintf(b, sizeof(b), "par %s %.6g\n", key, static_cast<double>(u.v[i]));
			out += b;
		}
	}
	static void userRead(const char* p, UserSnap& u) {
		u.kit = Kit();
		u.seq = Seq();
		for (core::InsertState& st : u.ins)
			st = core::InsertState();
		for (int i = 0; i < P_COUNT; i++)
			u.v[i] = param(i).def;
		while (p && *p) {
			char* end = nullptr;
			if (!std::strncmp(p, "snd ", 4) || !std::strncmp(p, "trk ", 4) || !std::strncmp(p, "ins ", 4)) {
				const char kind = p[0];
				const int i = static_cast<int>(std::strtol(p + 4, &end, 10));
				if (end && i >= 0 && i < kSlots) {
					if (kind == 's')
						soundRead(u.kit.slot[i], end);
					else if (kind == 't')
						trackRead(u.seq.track[i], end);
					else
						insRead(end, u.ins[i]);
				}
			}
			else if (!std::strncmp(p, "par ", 4)) {
				const char* q = p + 4;
				char key[24];
				int n = 0;
				while (*q && *q != ' ' && *q != '\n' && n < 23)
					key[n++] = *q++;
				key[n] = 0;
				const float v = std::strtof(q, &end);
				for (int i = 0; i < P_COUNT; i++) {
					char k2[24];
					controlKey(i, k2, sizeof(k2));
					if (!std::strcmp(k2, key) && end != q)
						u.v[i] = clampParam(i, v);
				}
			}
			while (*p && *p != '\n')
				p++;
			if (*p == '\n')
				p++;
		}
	}
	/// Audio thread: a file the patch or the bank named, not found, said once.
	void sayMissing() {
		const int m = filesMissing.exchange(0, std::memory_order_acq_rel);
		if (!m)
			return;
		int first = 0, n = 0;
		for (int i = kSlots - 1; i >= 0; i--)
			if ((m >> i) & 1) {
				first = i;
				n++;
			}
		if (n > 1)
			guide.say("S%d file moved (+%d missing)", first + 1, n - 1);
		else
			guide.say("S%d: file moved or gone", first + 1);
	}

	// --- (graine2) the editor of the panel -----------------------------------------------------------
	int takeEditorAsks() {
		core::EditAsk e;
		int n = 0;
		while (editor.take(e)) {
			editorAsk(e);
			n++;
		}
		return n;
	}
	/// (29/12) What a hand on `k` needs to be heard (in the same entry of Undo): a filter that is open
	/// has nothing to open, an envelope no amount, a type of fold no fold.
	static void wakeFor(Sound& s, int k) {
		const bool time = k == K_FATT || k == K_FSUS || k == K_FREL || k == K_FDECAY;
		if (time && s.k[K_FENV] == 0.f)
			s.k[K_FENV] = 0.5f;
		if ((time || k == K_FENV) && s.k[K_FENV] > 0.f && s.k[K_CUTOFF] > 0.95f)
			s.k[K_CUTOFF] = 0.45f;
		if ((k == K_FLDTYPE || k == K_FSYM) && !(s.k[K_FOLD] > 0.f) && s.k[K_FLEVEL] == 0.f && !(s.k[K_FVEL] > 0.f))
			s.k[K_FOLD] = 0.35f;
	}
	void editorSet(int ref, float v) {
		if (ref >= 0 && ref < P_COUNT) {
			setValue(ref, std::isfinite(v) ? (stepped(ref) ? std::round(v) : v) : param(ref).def);
			return;
		}
		if (ref >= kEditKnob && ref < kEditTrkLen) {
			const int sl = (ref - kEditKnob) / K_COUNT, k = (ref - kEditKnob) % K_COUNT;
			v = std::isfinite(v) ? v : knob(k).def;
			v = clampKnob(k, knobStepped(k) ? std::round(v) : v);
			const bool wake = v != kit.slot[sl].k[k] && v != knob(k).def;
			kit.slot[sl].k[k] = v;
			if (wake) wakeFor(kit.slot[sl], k);
			return;
		}
		const int x = std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0;
		if (ref >= kEditTrkLen && ref < kEditMute)
			seq.track[ref - kEditTrkLen].length = static_cast<uint8_t>(clampi(x == 0 ? 16 : x, 1, kStepsMax));
		else if (ref >= kEditMute && ref < kEditStyle)
			seq.track[ref - kEditMute].mute = x > 0;
		else if (ref == kEditStyle)
			genStyle = clampi(x, 0, GS_COUNT - 1);
		else if (ref == kEditResSrc)
			resSrc = clampi(x, 0, RS_COUNT - 1);
		else if (ref == kEditGenFiles)  // (graine3)
			genFiles = clampi(x, 0, GF_COUNT - 1);
		else if (ref == kEditResDest)
			resDest = clampi(x, 0, RD_COUNT - 1);
		else if (ref == kEditResLen)  // (corr flux F7)
			resLen = clampi(x, 0, RL_COUNT - 1);
		else if (ref == kEditResMute)  // (lot1512 resample, nuit)
			resMute = x > 0;
		else if (ref >= kEditChain && ref < kEditChain + CH_COUNT) {
			const int sc = chainEdited();
			int next = sceneChain.next(sc), times = sceneChain.times(sc);
			if (ref == kEditChain + CH_NEXT)
				next = std::isfinite(v) ? clampi(x, -1, kScenes - 1) : -1;
			else
				times = clampi(x, 1, core::kChainBarsMax);
			sceneChain.set(sc, next, times, core::kChainBarsMax);
		}
	}
#ifdef PUSHRACK_APP
	// --- (app) the steps of its page (core/AppSteps.hpp): a line a slot -----------------------
	enum AppWord { AW_ON, AW_NOTE, AW_CUE, AW_SMP, AW_VEL, AW_PROB, AW_RATCH, AW_MICRO, AW_COND, AW_LEN, AW_SLIDE, AW_LOCKS, AW_COUNT };
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"s", 1.f}, {"cu", 1.f}, {"sm", 1.f}, {"v", 1.f}, {"p", 1.f}, {"r", 1.f}, {"mi", 1.f}, {"c", 1.f},
	    {"g", 1.f}, {"sl", 1.f}, {"lk", 1.f}};
	static constexpr const char* kAppLines[8] = {"T0", "T1", "T2", "T3", "T4", "T5", "T6", "T7"};
	static constexpr const char* kAppHeads[1] = {"seq"};
	static_assert(kSlots <= 8 && kStepsMax <= 128, "a line a slot");
	static constexpr int kAppKey = 128;  // EditorLink::lockStep from the page: the track + 1, the step
	graine::Seq appWas;                  // the steps before the gesture appWasOf
	int appWasOf = -1;
	/// The sound step `p` of track `t` plays.
	const Sound& appSound(int t, const Step& p) const { return kit.slot[p.smp >= 0 && p.smp < kSlots ? p.smp : t]; }
	void appStep(const core::EditAsk& e) {
		const int t = e.element, i = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (t < 0 || t >= kSlots || i < 0 || i >= kStepsMax)
			return;
		if (e.a == appcore::kLineMute || e.a == appcore::kLineSolo) {
			const bool solo = e.a == appcore::kLineSolo;
			if ((((solo ? slotSolo : slotMute) >> t) & 1) != (v != 0))
				muteSlot(t, solo);
			return;
		}
		if (appWasOf != e.gesture)
			appWasOf = e.gesture, appWas = seq;
		keepGesture(e.gesture, "steps");
		Step& p = seq.track[t].step[i];
		const bool notes = appSound(t, p).step(K_MODE) == M_NOTES;
		switch (e.a) {
			case appcore::kStepClear: p = Step(); return;
			case appcore::kStepCopy:
				if (v >= 0 && v < kSlots * 128 && v % 128 < kStepsMax)
					p = appWas.track[v / 128].step[v % 128];
				return;
			case appcore::kStepEnd: seq.track[t].length = static_cast<uint8_t>(i + 1); return;
			case AW_ON:
				if (!v)
					p = Step();
				else if (!p.on()) {
					p.vel = 100;
					p.cue = static_cast<int8_t>(notes ? kNoteCue0 : -1);
				}
				return;
			default: break;
		}
		if (!p.on())
			return;
		switch (e.a) {
			case AW_NOTE:  // semitones over the root, for a slot in NOTES
				if (notes)
					p.cue = penCue[t] = static_cast<int8_t>(kNoteCue0 + clampi(theory::pitchToDegree(*scale, 0, v), -kNoteCue0, 27));
				break;
			case AW_CUE:
				if (!notes)
					p.cue = static_cast<int8_t>(clampi(v, -1, cueCount(appSound(t, p)) - 1));
				break;
			case AW_SMP: p.smp = static_cast<int8_t>(v < 0 || v == t ? -1 : clampi(v, 0, kSlots - 1)); break;
			case AW_VEL: p.vel = static_cast<uint8_t>(clampi(v, 1, 127)); break;
			case AW_PROB: p.prob = static_cast<uint8_t>(clampi(v, 0, 100)); break;
			case AW_RATCH: p.retrig = static_cast<uint8_t>(clampi(v, 1, 8)); break;
			case AW_MICRO: p.micro = static_cast<int8_t>(clampi(v * (kMicroPerSix / 24), -kMicroMax, kMicroMax)); break;
			case AW_COND: p.cond = static_cast<uint8_t>(clampi(v, 0, core::kTrigConds - 1)); break;  // its page lists core::TrigCond
			case AW_LEN: p.len = static_cast<uint8_t>(clampi(v, 0, kStepsMax)); break;
			case AW_SLIDE: p.slide = v != 0; break;
			default: break;
		}
	}
	void appHead(int what, int arg) {  // -1: the other way
		const bool on = set.v[P_SEQ] > 0.5f;
		if (what != 0 || (arg >= 0 && (arg != 0) == on))
			return;
		keep(on ? "SEQ off" : "SEQ on");
		setValue(P_SEQ, on ? 0.f : 1.f);
	}
	/// A setting on one step (EA_LOCK), or as on the others again: the Push's lockTurn and insLockTurn.
	void appLock(const core::EditAsk& e) {
		const int t = e.b / kAppKey - 1, i = e.b % kAppKey;
		if (e.b < kAppKey || t >= kSlots || i >= kStepsMax || !seq.track[t].step[i].on())
			return;
		Step& p = seq.track[t].step[i];
		int code = -1;
		if (e.a >= kEditKnob && e.a < kEditTrkLen) {
			const int k = (e.a - kEditKnob) % K_COUNT;
			if (k != K_LAUNCH && k != K_FOLLOW && k != K_FBARS && k != K_KEYFIT && k != K_LEVELS && k != K_ROLE)
				code = k;
		}
		else if (core::isEditInsLock(e.a)) {
			const bool b = core::editInsSecond(e.a);
			const core::InsertState& in = engine.ins[p.smp >= 0 && p.smp < kSlots ? p.smp : t].s;
			const int fx = b ? in.fx2 : in.fx, slot = core::editInsSlot(e.a);
			for (int n = 0; n < 6 && fx != core::IFX_NONE; n++) {
				const int m = n ? core::insertSpec(fx).main[n - 1] : -2;
				if (m == slot && (m < 0 || !core::insertSpec(fx).p[m].steps))
					code = kLockIns + (b ? 6 : 0) + n;
			}
		}
		if (code < 0) {
			guide.say("No lock here: a step does not play it");
			return;
		}
		keepGesture(e.gesture, "lock");
		if (e.op == core::EA_UNLOCK) {
			for (int k = 0; k < kStepLocks; k++)
				if (lockKnob(p.lockK[k]) == code)
					p.lockK[k] = 0xFF, p.lockV[k] = 0;
			return;
		}
		const int slot = p.smp >= 0 && p.smp < kSlots ? p.smp : t;
		const float v = std::isfinite(e.v) ? e.v : isInsLock(code) ? 0.5f : knob(code).def;
		const uint16_t q = isInsLock(code) ? core::packStep(core::stepStore(insBase(engine.ins[slot].s, code), v)) : stepKnob(code, kit.slot[slot].k[code], v);
		const int stored = lockCode(code, e.v);
		const int place = p.lockSlot(stored, q);
		p.lockK[place] = stored, p.lockV[place] = q;
	}
	/// The locks of the step its page has open, on the slot of its track.
	void appShowLocks() {
		const int key = editor.lockPass(0, -1), t = key / kAppKey - 1, i = key % kAppKey;
		int n = 0;
		const bool open = key >= kAppKey && t < kSlots && i < kStepsMax;
		if (open) {
			const Step& p = seq.track[t].step[i];
			const core::InsertState& in = engine.ins[p.smp >= 0 && p.smp < kSlots ? p.smp : t].s;
			for (int k = 0; k < kStepLocks; k++) {
				const int c = p.lockK[k];
				if (lockKnob(c) < K_COUNT)
					editor.showLock(n++, kEditKnob + t * K_COUNT + lockKnob(c), lockValue(c, p.lockV[k], kit.slot[p.smp >= 0 && p.smp < kSlots ? p.smp : t].k[lockKnob(c)]), core::unpackStep(p.lockV[k]));
				else if (isInsLock(c)) {
					const int s = (c - kLockIns) % 6;
					const bool b = c - kLockIns >= 6;
					const int fx = b ? in.fx2 : in.fx, m = s && fx != core::IFX_NONE ? core::insertSpec(fx).main[s - 1] : -1;
					if (fx != core::IFX_NONE && (!s || m >= 0))
						editor.showLock(n++, core::editInsLock(t, b, s ? m : -2), lockValue(c, p.lockV[k], insBase(in, c)), core::unpackStep(p.lockV[k]));
				}
			}
		}
		editor.showLocksEnd(open ? key : -1, n);
	}
	/// (29/12) What is written or generated on a new machine is its pattern A1, as on FORET: the song has a block to put. It
	/// stays what is heard until a pattern is stored by hand or another one called.
	bool firstLive = false;
	int firstTurn = 0;
	bool appWritten() const {
		for (const Track& tr : seq.track)
			for (const Step& p : tr.step)
				if (p.on())
					return true;
		return false;
	}
	void firstScene(bool now = false) {
		if ((!now && ++firstTurn % 8) || (sceneNow >= 0 && !firstLive))
			return;
		if (sceneNow < 0) {
			firstLive = false;
			if (usedScenes() || !(appWritten()))
				return;
			std::snprintf(scene[0].name, sizeof(scene[0].name), "%s", "GRAINA1");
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
		for (int t = 0; t < kSlots; t++) {
			const Track& tr = seq.track[t];
			for (int i = 0; i < kStepsMax; i++) {
				const Step& p = tr.step[i];
				const auto put = [&](int w, int v) { b.put(t, i, w, v); };
				const bool notes = appSound(t, p).step(K_MODE) == M_NOTES && p.on();
				put(AW_ON, p.on()), put(AW_NOTE, notes && p.cue >= 0 ? theory::degreeToSemitone(*scale, p.cue - kNoteCue0) : 0), put(AW_CUE, notes ? -1 : p.cue), put(AW_SMP, p.smp);
				put(AW_VEL, p.on() ? p.vel : 100), put(AW_PROB, p.prob), put(AW_RATCH, p.retrig);
				put(AW_MICRO, static_cast<int>(std::lround(p.micro * 24.f / kMicroPerSix))), put(AW_COND, p.cond), put(AW_LEN, p.len), put(AW_SLIDE, p.slide != 0), put(AW_LOCKS, p.lockCount());
			}
			const SlotBuf* f = file(t);
			const bool notes = kit.slot[t].step(K_MODE) == M_NOTES;
			const int home = 60 + (f && f->key >= 0 && kit.slot[t].on(K_KEYFIT) ? theory::floorMod(root, 12) : 0);
			b.lineIs(t, tr.length < 1 ? 16 : tr.length, running && set.v[P_SEQ] > 0.5f ? seqPos[t] : -1, notes ? home : -1);
			b.lineSays(t, f ? f->name : "", (slotMute >> t) & 1, (slotSolo >> t) & 1);
			if (t == sel && notes) {
				const int last = home + theory::degreeToSemitone(*scale, penNow() - kNoteCue0);
				if (last >= 0 && last < 128)
					b.penIs(&last, 1);
			}
		}
		b.headIs(0, set.v[P_SEQ] > 0.5f);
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
			case core::EA_LOCK:
			case core::EA_UNLOCK: appLock(e); break;
#endif
			case core::EA_SET:
				if (e.a < 0 || e.a >= kEditEnd)
					break;
				keepGesture(e.gesture, e.a < P_COUNT ? param(e.a).shortName : e.a < kEditTrkLen ? knob((e.a - kEditKnob) % K_COUNT).shortName : "panel");
				editorSet(e.a, e.v);
				break;
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_SCENE: {
				const int i = clampi(e.b, 0, kScenes - 1);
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
			case core::EA_INSERT: {  // the insert of slot `element` (one place: no POSITION)
				const int sl = clampi(e.element, 0, kSlots - 1);
				core::InsertState next = engine.ins[sl].s;
				if (e.a == -1 || !core::insertSet(next, e.a, e.v))
					break;
				keepGesture(e.gesture, e.a == -3 ? "insert" : e.a == -2 ? "MIX" : "insert setting");
				const bool fxNew = next.fx != engine.ins[sl].s.fx || next.fx2 != engine.ins[sl].s.fx2;
				engine.ins[sl].s = next;
				if (fxNew)
					insSay(sl);
				break;
			}
			default: break;  // the locks of a step: at the Push (Delete or a step held + encoder)
		}
	}
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): the hits of a slot spread, turned; what
	/// starts RESAMPLE.
	enum MoreSet { MS_RESGATE, MS_PULSES = 10, MS_ROTATE = 20 };
	void appMore(appcore::MoreList& o) const {
		static const char* const start[2] = {"ON THE NEXT BAR", "WHEN IT SOUNDS"};
		o.list("RES_GATE", "Starts", MS_RESGATE, 2, start, 0, [this] { return resGate ? 1 : 0; });
		for (o.element = 0; o.element < kSlots; o.element++) {
			const int s = o.element;
			o.list(o.of("PULSES"), "Hits", MS_PULSES + s, kStepsMax + 1, nullptr, 0, [this, s] { int first = -1; return euclidCount(first, s); })
				.words = [this, s](float v) { return std::to_string(static_cast<int>(std::lround(v))) + " / " + std::to_string(static_cast<int>(seq.track[s].length)); };
			o.list(o.of("ROTATE"), "First Hit", MS_ROTATE + s, kStepsMax, nullptr, 0, [this, s] { int first = -1; euclidCount(first, s); return first < 0 ? 0 : first; })
				.words = [](float v) { return "step " + std::to_string(static_cast<int>(std::lround(v)) + 1); };
		}
		o.element = 0;
	}
	void appMoreSet(int k, float v) {
		const int n = static_cast<int>(std::lround(v));
		if (k == MS_RESGATE)
			resGate = n > 0;
		else if (k >= MS_PULSES && k < MS_PULSES + kSlots)
			euclidSpread(k - MS_PULSES, n);
		else if (k >= MS_ROTATE && k < MS_ROTATE + kSlots) {
			int first = -1;
			if (euclidCount(first, k - MS_ROTATE) && n != first)
				euclidRotate(k - MS_ROTATE, n - first);
		}
	}
#endif
#ifdef PUSHRACK_APP
	// --- (app) what its page shows (Shown), and asks beyond the buttons of the panel (GraineWidget::appDo) ---
	const SlotBuf* appBuf[kSlots] = {};
	uint32_t appNo[kSlots] = {};
	uint32_t appFiles = 0;
	uint8_t appCuts[kSlots] = {};
	uint16_t appCutAt[kSlots][kSlicesMax] = {};
	int appTurn = 0;
	void appShow(Shown& s) {
		for (int k = 0; k < kSlots; k++)
			if (appBuf[k] != buf[k]) {
				appBuf[k] = buf[k];
				appNo[k] = has(k) ? ++appFiles : 0u;
				appCuts[k] = 0;
			}
		appTurn = (appTurn + 1) % kSlots;  // the cuts of one slot at a time: the attacks of a file are many
		if (const SlotBuf* f = file(appTurn)) {
			double at[kSlicesMax + 1];
			const Sound& so = kit.slot[appTurn];
			const int n = computeCues(*f, so, cueCount(so), at);
			for (int c = 0; c < n; c++)
				appCutAt[appTurn][c] = static_cast<uint16_t>(clampi(static_cast<int>(std::lround(at[c] * 65535.0 / f->frames)), 0, 65535));
			appCuts[appTurn] = static_cast<uint8_t>(n);
		}
		const bool files = s.fileSwaps != swaps;
		s.fileSwaps = swaps;
		for (int k = 0; k < kSlots; k++) {
			const SlotBuf* f = file(k);
			s.fileNo[k] = appNo[k];
			s.cuts[k] = appCuts[k];
			std::copy(appCutAt[k], appCutAt[k] + kSlicesMax, s.cutAt[k]);
			s.headAt[k] = engine.playhead(k);
			s.now[k] = static_cast<uint8_t>((engine.slotLoops(k) ? 1 : 0) | (ask[k].on ? (ask[k].stop ? 4 : 2) : 0) | (kit.slot[k].lock ? 8 : 0));
			if (!files)
				continue;
			std::snprintf(s.fullName[k], sizeof(s.fullName[k]), "%s", f ? f->name : "");
			for (int j = 0; j < kLayers - 1; j++)
				std::snprintf(s.layName[k][j], sizeof(s.layName[k][j]), "%s", f && lay[k][j] ? lay[k][j]->name : "");
			s.seconds[k] = f ? static_cast<float>(f->seconds()) : 0.f;
			s.keySure[k] = f && f->key >= 0 && f->keyConf >= kKeySure;
			if (f)
				std::copy(f->fine, f->fine + SlotBuf::kFine, s.fine[k]);
			else
				std::fill(s.fine[k], s.fine[k] + SlotBuf::kFine, static_cast<uint8_t>(0));
		}
		s.rec = resRecording ? 2 : resArmed ? 1 : 0;
		s.recSlot = static_cast<int8_t>(resArmed || resRecording ? resSlot : -1);
		s.recTenths = resRecording ? static_cast<int>(resFrames * 10.f / sampleRate) : 0;
	}
	/// `arg` = the slot + 16 x v + 2048 x at (vers_ in res/pages/graine.js). v: a part + 1, the semitones + 64, the cut or the slot
	/// copied to. at: 2 x the velocity + 1 when it is not held, or where, 0..65535 of the file.
	enum AppAct { AA_HIT = 900, AA_NOTE, AA_LEVEL, AA_LET, AA_CHOP, AA_UNCUT, AA_CUT_TO, AA_COPY, AA_LOCK, AA_BARE, AA_OUT, AA_END };
	static constexpr int kPageKey = 501;  // no pad's key: what the mouse holds down
	int appHeld = -1;                     // its slot, -1 = nothing
	/// The mouse lets go, as a pad does (padLetGo).
	void appLet() {
		if (appHeld < 0)
			return;
		const int s = appHeld, pm = kit.slot[s].step(K_PADMODE);
		appHeld = -1;
		if (pm != PM_GATE && pm != PM_LOOP && kit.slot[s].step(K_MODE) != M_NOTES)
			return;
		engine.release(s, kPageKey);
		recLet(kPageKey);
		if (ask[s].on && !ask[s].stop && ask[s].hit.key == kPageKey)
			ask[s].on = false;
	}
	/// A pad of slot `s`, by the mouse (padDown): the slot (`v` 0) or its part `v` (AA_HIT), a note, one of the 16 LEVELS.
	/// `held`: until appLet(); else a pad that needs a finger is let go by itself.
	void appHit(int a, int s, int v, int velocity, bool held) {
		appLet();
		const Sound& so = kit.slot[s];
		const int pm = so.step(K_PADMODE), mode = so.step(K_MODE);
		const bool whole = a == AA_HIT && v == 0;
		if (whole && pm == PM_TOGGLE && (engine.slotPlays(s) || (ask[s].on && !ask[s].stop))) {
			stopSlot(s);
			return;
		}
		if (a == AA_HIT && v > cuesReal(s, so))
			return;  // past the last part
		const float vel = clampi(velocity, 1, 127) / 127.f;
		Hit h = a == AA_LEVEL ? levelHit(v, vel, kPageKey) : hitOf(s, a == AA_HIT ? v - 1 : -1, vel, kPageKey, a == AA_NOTE ? static_cast<float>(v - 64) : 0.f);
		if (held)
			appHeld = s;
		else if (pm == PM_GATE || pm == PM_LOOP || mode == M_NOTES)
			h.gateSamples = static_cast<int64_t>(0.35f * sampleRate);
		if (a == AA_HIT && (whole || mode == M_LOOP))
			launch(s, h);
		else
			play(h, running ? tickNow : -1);
		if (!held)
			h.key = -1;  // RECORD: nothing will say how long it lasted
		if (whole) {
			if (mode != M_LOOP && so.step(K_LAUNCH) == LQ_NOW)
				recTake(s, h, -1);
		}
		else if (a == AA_NOTE) {  // the degree, what is left in the pitch lock (noteDown)
			const int semis = v - 64, deg = clampi(theory::pitchToDegree(*scale, 0, semis), -kNoteCue0, 63 - kNoteCue0);
			h.xsemis = static_cast<float>(semis - theory::degreeToSemitone(*scale, deg));
			recTake(s, h, kNoteCue0 + deg);
		}
		else if (a == AA_LEVEL || mode != M_LOOP)
			recTake(s, h, a == AA_HIT ? v - 1 : -1);
	}
	/// The part START..END of file `b`, as computeCues takes it.
	static void appPart(const Sound& so, const SlotBuf& b, double& from, double& to) {
		const double len = static_cast<double>(b.frames);
		from = clamp01(so.k[K_START]) * len;
		to = clamp01(so.k[K_END]) * len;
		if (to < from + 64.0) {
			from = 0.0;
			to = len;
		}
	}
	/// The cuts slot `s` has now become cuts by hand: as many, at the same places.
	void appHand(int s) {
		Sound& so = kit.slot[s];
		const SlotBuf* b = file(s);
		if (!b || (so.step(K_CUT) == CUT_HAND && (cueCount(so) <= kCues || so.handMoved())))
			return;
		double at[kSlicesMax + 1], from = 0.0, to = 0.0;
		const int n = computeCues(*b, so, cueCount(so), at);
		appPart(so, *b, from, to);
		for (int c = 0; c < kSlicesMax; c++)
			so.hand[c] = c < n ? static_cast<uint16_t>(clampi(static_cast<int>(std::lround((at[c] - from) / (to - from) * 65535.0)), 0, 65535)) : static_cast<uint16_t>(65535);
		so.k[K_CUT] = static_cast<float>(CUT_HAND);
		so.k[K_SLICES] = static_cast<float>(std::max(2, n));
	}
	void appAct(int a, int arg) {
		const int s = clampi(arg & 15, 0, kSlots - 1), v = arg >> 4 & 127, at = arg >> 11 & 65535;
		if (a == AA_LET) {
			appLet();
			return;
		}
		sel = s;
		Sound& so = kit.slot[s];
		if (a == AA_LOCK) {
			keep("S%d lock", s + 1);
			so.lock = !so.lock;
			guide.say("S%d %s", s + 1, so.lock ? "LOCKED (GEN passes)" : "unlocked");
			return;
		}
		if (a == AA_COPY) {
			const int to = clampi(v, 0, kSlots - 1);
			if (to == s)
				return;
			keep("S%d settings copied", to + 1);
			kit.slot[to] = so;
			insPut(to, engine.ins[s].s);
			guide.say("S%d settings > S%d", s + 1, to + 1);
			sel = to;
			return;
		}
		const SlotBuf* b = file(s);
		if (!b) {
			sayFile(s);
			return;
		}
		switch (a) {
			case AA_HIT:
			case AA_NOTE:
			case AA_LEVEL: appHit(a, s, v, at >> 1 & 127, (at & 1) == 0); break;
			case AA_CHOP: {  // a cut there; refused, nothing changes
				const bool found = so.step(K_MODE) == M_SLICE && so.step(K_CUT) != CUT_HAND;  // ATTACKS may find fewer than SLICES: as many as there are
				const int n = found ? std::max(2, cuesReal(s, so)) : so.step(K_CUT) == CUT_HAND ? so.step(K_SLICES) : 1;
				double from = 0.0, to = 0.0;
				appPart(so, *b, from, to);
				const double x = at / 65535.0 * static_cast<double>(b->frames);
				if (n >= kSlicesMax || !(x > from && x < to)) {
					guide.say(n >= kSlicesMax ? "S%d: 64 cuts, no more" : "S%d: outside the region", s + 1);
					break;
				}
				chopAt(at / 65535.0, found ? n : 0);
				break;
			}
			case AA_UNCUT:
			case AA_CUT_TO: {
				const int n = cuesReal(s, so);
				if (v < 1 || v >= n || (a == AA_UNCUT && n <= 2)) {
					guide.say("S%d: no cut to %s there", s + 1, a == AA_UNCUT ? "remove" : "move");
					break;
				}
				if (a == AA_UNCUT)
					keep("S%d cut removed", s + 1);
				else
					keepGesture(4000 + s, "hand cut");
				appHand(s);
				if (a == AA_UNCUT) {
					for (int c = v; c < kSlicesMax - 1; c++)
						so.hand[c] = so.hand[c + 1];
					so.hand[kSlicesMax - 1] = 65535;
					so.k[K_SLICES] = static_cast<float>(std::max(2, so.step(K_SLICES) - 1));
					handSel = clampi(handSel, 1, std::max(1, n - 2));
					guide.say("S%d: cut %d removed", s + 1, v + 1);
					break;
				}
				double from = 0.0, to = 0.0;
				appPart(so, *b, from, to);
				const int lo = (v > 1 ? static_cast<int>(so.hand[v - 1]) : 0) + 64, hi = (v + 1 < std::min(so.step(K_SLICES), kSlicesMax) ? static_cast<int>(so.hand[v + 1]) : 65535) - 64;
				if (lo <= hi)
					so.hand[v] = static_cast<uint16_t>(clampi(static_cast<int>(std::lround((at / 65535.0 * b->frames - from) / (to - from) * 65535.0)), lo, hi));
				handSel = v;
				guide.say("S%d CUT %d at %d%%", s + 1, v + 1, so.hand[v] * 100 / 65535);
				break;
			}
			case AA_BARE: soundInit(); break;
			case AA_OUT: dropFile(s); break;
			default: break;
		}
	}
#endif
	/// A button of the panel's editor, on the slot `arg` the panel shows (the Push's same functions).
	void panelAction(int a, int arg) {
#ifdef PUSHRACK_APP
		if (a >= AA_HIT && a < AA_END)
			return appAct(a, arg);
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(arg));
#endif
		const int sl = clampi(arg & 7, 0, kSlots - 1);
		switch (a) {
			case EA_PLAY:
				sel = sl;
				onEvent(push::PushEvent::padDown(kRowSlots, sl, 100));
				onEvent(push::PushEvent::padUp(kRowSlots, sl));
				break;
			case EA_STOP: stopSlot(sl); break;
			case EA_SLOTMUTE: muteSlot(sl, false); break;  // (souris) Mute held + its button
			case EA_SLOTSOLO: muteSlot(sl, true); break;
			case EA_GEN: genAsk(genStyle); break;  // (corr3) on the bar line while it runs, as New
			case EA_MUTATE: mutateAsk(); break;
			case EA_ANCHOR: anchorPress(); break;
			case EA_RESAMPLE:
				sel = sl;
				// (app, souris) No slot has a file: its own output is silence, the take is of the others.
				if (resSrc == RS_OWN && !resArmed && !resRecording && !anyFile()) {
					resSrc = RS_MINUS;
					dirty = true;
					editor.says.store("No slot has a file yet: RESAMP records the other machines (Res.Src is now MST-GRN)", std::memory_order_release);
				}
				resamplePress(resGate);  // (app) on the bar, or when it sounds: what its page says
				break;
			case EA_TAKE: {  // (app) the help's example: four bars of the others into the slot `arg`
				if (resArmed || resRecording || has(sl))
					break;
				sel = sl;
				const int to = resDest;
				takeSrc = resSrc;
				takeLen = resLen;
				resSrc = RS_MINUS;
				resLen = RL_4;
				resDest = RD_SEL;
				resamplePress();
				resDest = to;
				if (!resArmed && !resRecording)
					takeEnds();
				break;
			}
			case EA_DROP:  // (app) its take put back: the slot is empty again (Delete + slot)
				if (resArmed || resRecording) {
					resArmed = resRecording = false;
					if (resNow)
						resKeep = resNow;
					resNow = nullptr;
				}
				takeEnds();
				if (has(sl)) {
					stopSlot(sl, true);
					dropFile(sl);
				}
				break;
			case EA_USER_SAVE: userSaveAsked = true; break;
			default: break;
		}
	}
	/// What the panel shows (the module, 30 times a second): nothing allocated.
	void publishEditor() {
		for (int id = 0; id < P_COUNT; id++)
			editor.show(id, set.v[id]);
		for (int sl = 0; sl < kSlots; sl++) {
			for (int k = 0; k < K_COUNT; k++)
				editor.show(kEditKnob + sl * K_COUNT + k, kit.slot[sl].k[k]);
			editor.show(kEditTrkLen + sl, static_cast<float>(seq.track[sl].length));
			editor.show(kEditMute + sl, seq.track[sl].mute ? 1.f : 0.f);
		}
#ifdef PUSHRACK_APP
		appShowLocks();
#endif
		// (28/12) The locks of the step's voice that sounds, on the slot the panel shows.
		editor.lockPass(1, -1);
		int heard = 0;
		const int on = editor.panelElement.load(std::memory_order_relaxed);
		if (const Voice* y = running && on >= 0 && on < kSlots ? engine.youngest(on) : nullptr)
			for (int i = 0; i < kStepLocks; i++) {
				const int k = y->lockK[i];
				if (k >= 0 && lockKnob(k) < K_COUNT) {
					editor.showLock(heard++, kEditKnob + on * K_COUNT + lockKnob(k), lockValue(k, y->lockV[i], kit.slot[on].k[lockKnob(k)]));
					continue;
				}
				if (!isInsLock(k))
					continue;
				const int n = (k - kLockIns) % 6;  // 0 the slot's MIX, then its main settings (Engine.hpp)
				const bool b = k - kLockIns >= 6;
				const core::InsertState& in = engine.ins[on].s;
				const int fx = b ? in.fx2 : in.fx, m = n && fx != core::IFX_NONE ? core::insertSpec(fx).main[n - 1] : -1;
				if (fx != core::IFX_NONE && (!n || m >= 0))
					editor.showLock(heard++, core::editInsLock(on, b, n ? m : -2), lockValue(k, y->lockV[i], insBase(in, k)));
			}
		editor.showLocksEnd(-1, heard);
		editor.show(kEditStyle, static_cast<float>(genStyle));
		editor.show(kEditResSrc, static_cast<float>(resSrc));
		editor.show(kEditGenFiles, static_cast<float>(genFiles));  // (graine3)
		editor.show(kEditResDest, static_cast<float>(resDest));
		editor.show(kEditResLen, static_cast<float>(resLen));  // (corr flux F7)
		editor.show(kEditResMute, resMute ? 1.f : 0.f);  // (lot1512 resample, nuit)
		const int sc = chainEdited();
		editor.show(kEditChain + CH_NEXT, static_cast<float>(sceneChain.next(sc)));
		editor.show(kEditChain + CH_BARS, static_cast<float>(sceneChain.times(sc)));
		editor.pushPage.store(devPage, std::memory_order_relaxed);
		editor.pushElement.store(sel, std::memory_order_relaxed);
		editor.showAction(EA_PLAY, playingMask());
		editor.showAction(EA_RESAMPLE, resArmed || resRecording);
		for (int i = 0; i < kScenes; i++)
			editor.showChain(i, sceneChain.next(i));
		for (core::Insert& in : engine.ins)
			in.publish();
#ifdef PUSHRACK_APP
		publishSteps();
#endif
	}

	// --- events ------------------------------------------------------------------------------
	void onEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, shift);
		switch (e.type) {
			case T::PadDown:
				if (places.mine(e))
					noteDown(e.row, e.col, e.note, e.value);  // (clavier)
				else
					padDown(e.row, e.col, e.value);
				break;
			case T::PadUp:
				if (places.mine(e)) {
					padDownNow[e.row][e.col] = false;
					engine.release(noteSlot[e.row][e.col], padKey(e.row, e.col));
				}
				else
					padUp(e.row, e.col);
				break;
			case T::LowerButton:
				if (e.down && recHeld) {  // (lot1512 resample) Record held: TAKE the machine of slot n (Shift: 9-16)
					takeSlot(static_cast<int>(e.index) + (shift ? 8 : 0));
					guide.flash = core::Guide::Flash::None;
				}
				else if (e.down && consoleOn() && e.index < kSlots) {  // (graine3) Track: the slots
					trackRow(e.index);
					guide.flash = core::Guide::Flash::None;
				}
				else if (e.down) {
					tabPress(e.index);
					guide.flash = core::Guide::Flash::None;
					if (muteHeld || soloHeld)  // (corrjeu)
						guide.say(muteHeld ? "MUTE a slot: Track, Mute + it" : "SOLO a slot: Track, Solo + it");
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
				if (view == V_STEPS && stepHeld >= 0) {  // a step held: its attributes, or (a Device tab) a lock
					int lk = devPage > 0 ? encoderKnob(i) : -1;
					if (lk >= 0)
						lockTurn(lk, e.delta);
					else if (insPage() && insSub() == 0 && insLockTurn(i, e.delta))
						;  // (graine2) the insert's MIX / main settings locked on the step
					else
						stepTurn(i, e.delta);
					break;
				}
				if (consoleOn()) {  // (graine3) Track: the console of the eight slots
					if (!modLearn(modRef(i)))
						consoleTurn(i, e.delta);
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
				if (insPage()) {  // (graine2)
					insertEncoder(i, e.delta);
					break;
				}
				int code = devPage > 0 && devPage < DP_COUNT ? kPageSlots[devPage][i] : -1;
				if (code >= X_STYLE && code <= X_LAST) {
					specialTurn(code, e.delta);
					break;
				}
				int k = encoderKnob(i);
				if (k >= 0) {
					if (devPage > 0 && liveSet.learning >= 0 && liveLearn(knobModRef(sel, k)))  // (corrmod)
						break;
					if (modLearn(knobModRef(sel, k)))
						break;
					keepGesture(2000 + 120 * sel + k, knob(k).shortName);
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
				if (id >= P_COUNT) {  // (corrmod) LIVE: an insert's setting, a slot's knob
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
			case T::StripTouch:
				stripTouched = e.down;
				discLetGo();
				if (e.down && !shift && discTake(sel)) {  // (hiphop) DISC: the finger on the record
					discSlot = sel;
					discRef = -1.f;
					engine.discHold(sel, true);
				}
				break;
			case T::Strip:
				if (stripTouched && discSlot >= 0) {  // (hiphop)
					if (core::stripAtRest(e.strip))
						break;
					if (discRef < 0.f)
						discRef = e.strip;
					engine.discMove(discSlot, e.strip - discRef);
					break;
				}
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
	/// (graine3) A knob of slot `s` as shown: an LFO's rate as its note (synced) or in Hz.
	void slotKnobText(int s, int k, char* out, size_t size) const {
		const Sound& so = kit.slot[clampi(s, 0, kSlots - 1)];
		if (k == K_L1RATE || k == K_L2RATE) {
			if (so.on(k == K_L1RATE ? K_L1SYNC : K_L2SYNC))
				std::snprintf(out, size, "%s", kLfoSyncNames[lfoSyncIndex(so.k[k])]);
			else {
				const float hz = lfoFreeHz(so.k[k]);
				std::snprintf(out, size, hz < 1.f ? "%.2fHz" : "%.1fHz", static_cast<double>(hz));
			}
			return;
		}
		if (so.step(K_VKIND) == VK_SP && k == K_CRATE && clocked::rateOf(so.k[k]) >= clocked::kSpClock) {  // (hiphop)
			std::snprintf(out, size, "26.04k");
			return;
		}
		if (so.step(K_VKIND) == VK_SP && k == K_CTRACK) {
			const int close = static_cast<int>(std::lround((1.f - so.k[k]) * 100.f));
			std::snprintf(out, size, close > 0 ? "CLOSE%d" : "FIXED", close);
			return;
		}
		knobText(k, so.k[k], out, size);
	}
	void sayKnob(int k) {
		char buf[16];
		slotKnobText(sel, k, buf, sizeof(buf));
		const Sound& so = kit.slot[sel];
		if ((k == K_GRAIN || k == K_LOOPDIR || k == K_LSTART || k == K_LXFADE) && so.step(K_MODE) == M_LOOP && so.step(K_SYNC) != SY_FREE) {
			guide.say("%s %s: at Tempo FREE", knob(k).shortName, buf);  // a loop on the tempo does not read them
			return;
		}
		guide.say("S%d %s %s", sel + 1, knob(k).shortName, buf);
	}
	void button(push::Button b, bool down) {
		using B = push::Button;
		if (b == B::Record && !down)  // (graine3)
			recHeld = false;
		switch (b) {
			case B::Shift: shift = down; break;
			case B::Mute:  // (graine3) held + a slot of Track's row
				muteHeld = down;
				if (down)
					muteDryWho = -1;  // (corr rythme, C14) the two presses of a dry cut: within one hold of Mute
				break;
			case B::Solo: soloHeld = down; break;
			case B::Delete: deleteHeld = down; break;
			case B::Duplicate:
				duplicateHeld = down;
				if (!down)
					dupFrom = dupStep = -1;
				break;
			case B::New:  // New = MUTATE, Shift + New = GEN, New + row 1 = GEN in a style, Delete + New = the anchor
				if (down) {
					if (deleteHeld) {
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
						viewTo(V_PLAY);
						devicePage(0);
						guide.say("NOTE: play the slots");
						break;
					case B::Track:  // (graine3) the console; again = the next kind
						if (view == V_TRACK && devPage == 0)
							consoleNext();
						else {
							viewTo(V_TRACK);
							stepHeld = -1;
							guide.say("TRACK: the console of the slots");
						}
						devicePage(0);
						break;
					case B::OctaveUp:  // (graine3) NOTES: the octave; else slices 33-64 on rows 1-4
					case B::OctaveDown: {
						const int d = b == B::OctaveUp ? 1 : -1;
						if (kit.slot[sel].step(K_MODE) == M_NOTES) {
							noteOct = clampi(noteOct + d, -2, 2);
							guide.say("NOTES: octave %+d", noteOct);
						}
						else if (view == V_STEPS && penPages() > 1) {
							penPage = clampi(penPageNow() + d, 0, penPages() - 1);
							guide.say("PEN: cues %d-%d", penPage * 16 + 1, penPage * 16 + 16);
						}
						else if (cueCount(kit.slot[sel]) <= 32)
							guide.say("S%d: %d cues", sel + 1, cueCount(kit.slot[sel]));
						else {
							cuePage = clampi(cuePage + d, 0, 1);
							guide.say("PADS: cues %d-%d", cuePage * 32 + 1, cuePage * 32 + 32);
						}
						break;
					}
					case B::In:  // (graine3) the slot before / after, as FORET's tracks
					case B::Out:
						stepHeld = -1;  // the step held was the other slot's
						sel = (sel + (b == B::Out ? 1 : kSlots - 1)) % kSlots;
						sayFile(sel);
						break;
					case B::Clip:  // Clip = the launcher; again = the steps; again = the launcher
						viewTo(view == V_LAUNCH ? V_STEPS : V_LAUNCH);
						stepHeld = -1;
						devicePage(0);
						guide.say(view == V_STEPS ? "STEPS of S%d  <> = pages of 32" : "CLIP: launch  <> = A B C D", sel + 1);
						break;
					case B::Undo: undoPress(shift); break;
					case B::Record:  // (graine3) held + a scene = bounce
						recHeld = true;
						recUsed = false;
						recWriteWas = recWrite;
						// (lot2012 graine3) Record = RECORD (the pads write the sequence), as
						// CANOPEE, RACINE, SPORE; Shift + Record = RESAMPLE from the next bar,
						// again while armed = on the sound; Record alone stops or cancels it.
						if (shift) {
							if (resArmed && !resGate && !resRecording) {
								resGate = true;
								guide.say("RESAMPLE > S%d: on the sound", resSlot + 1);
							}
							else
								resamplePress(false);
						}
						else if (resArmed || resRecording)
							resamplePress(resGate);
						else
							recordToggle();
						break;
					case B::Left:
					case B::Right:
						if (view == V_STEPS) {
							stepHeld = -1;
							seqPage = clampi(seqPage + (b == B::Right ? 1 : -1), 0, kStepsMax / 32 - 1);
							guide.say("steps %d-%d", seqPage * 32 + 1, seqPage * 32 + 32);
						}
						else if (view == V_LAUNCH) {
							launchPage = clampi(launchPage + (b == B::Right ? 1 : -1), 0, kScenes / 8 - 1);
							guide.say("CLIP: patterns %c1-%c8", 'A' + launchPage, 'A' + launchPage);
						}
						else {
							sel = clampi(sel + (b == B::Right ? 1 : -1), 0, kSlots - 1);
							sayFile(sel);
						}
						break;
					default: break;
				}
				break;
		}
	}
	void releaseAll() {
		shift = deleteHeld = duplicateHeld = false;
		newHeld = false;  // (uifin) its release comes after: no MUTATE of the machine left
		muteHeld = soloHeld = false;  // (graine3)
		dupFrom = dupStep = -1;
		touched = -1;
		liveSet.learning = -1;
		liveSet.untouch();
		for (bool& d : sceneDown)
			d = false;
		letPadsGo();  // (uifin) here: the releases that come after find nothing held
		stripTouched = false;
		discLetGo();  // (hiphop)
		stepHeld = -1;
		guide.release();
	}
	void rackEnergy(float offset) { rackOffset = offset < -1.f ? -1.f : (offset > 1.f ? 1.f : offset); }

	// --- Browse: the patterns ----------------------------------------------------------------------
	int browseCount() const { return kScenes; }
	int browseCurrent() const { return sceneNow; }
	void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const {
		if (index < 0 || index >= kScenes) {
			if (idSize)
				id[0] = 0;
			if (nameSize)
				name[0] = 0;
			return;
		}
		std::snprintf(id, idSize, "%s", session::sceneTag(index));
		std::snprintf(name, nameSize, "%s", scene[index].used ? scene[index].name : "--");
	}
	void browsePageName(int page, char* out, size_t size) const { std::snprintf(out, size, "PATTERNS %c", 'A' + clampi(page, 0, 3)); }
	void browseLoad(int index) {
		if (index >= 0 && index < kScenes)
			askScene(index, !running);
	}

	// --- the LIVE page -----------------------------------------------------------------------
	bool livePage() const { return devPage == 0 && view != V_TRACK; }  // (graine3) Track: the console
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		return m ? m->ref : -1;
	}
	void liveOwnName(int i, char* out, size_t size) const {
		if (i < push::kEncoders)
			std::snprintf(out, size, "%s", knob(kLiveOwn[i]).shortName);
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
		int sl, n;
		if (insModRef(id, sl, n)) {  // (graine3) an insert's dose or main setting
			insTurn(sl, n, delta, fine);
			return;
		}
		if (knobModOf(id, sl, n)) {  // (corrmod)
			keepGesture(2000 + 120 * sl + n, knob(n).shortName);
			const int was = sel;
			sel = sl;
			turnKnob(n, delta, fine);
			sel = was;
			dirty = true;
			return;
		}
		if (i < push::kEncoders) {
			keepGesture(2000 + 120 * sel + kLiveOwn[i], knob(kLiveOwn[i]).shortName);
			turnKnob(kLiveOwn[i], delta, fine);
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
		int isl, in_;
		if (id >= 0 && id < P_COUNT)
			valueText(id, set.v[id], value, vs);
		else if (insModRef(id, isl, in_))  // (graine3)
			std::snprintf(value, vs, "%d%%", static_cast<int>(std::lround(insBase(isl, in_) * 100.f)));
		else if (knobModOf(id, isl, in_))  // (corrmod)
			slotKnobText(isl, in_, value, vs);
		else if (i < push::kEncoders)
			knobText(kLiveOwn[i], kit.slot[sel].k[kLiveOwn[i]], value, vs);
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

	// --- the sound ---------------------------------------------------------------------------------
	/// One sample (volts). The sends: A and B (the slots' amounts in), C and D.
	float sendL[4] = {}, sendR[4] = {};
	void process(bool voiceOn, float& l, float& r) {
		muteClock++;  // (corr rythme, C14)
		recClock++;  // (lot2012 graine3) RECORD's clock
		processSound(voiceOn, l, r);
		if (resSrc == RS_OWN) {
			resGateCheck(l, r);
			resFeed(l, r);
		}
		else {  // (graine2) another source, fetched by the module
			const float il = resInOk ? resInL : 0.f, ir = resInOk ? resInR : 0.f;
			resGateCheck(il, ir);
			resFeed(il, ir);
		}
		if (prevBuf || prevOld || loader.preview.load(std::memory_order_relaxed))
			previewSample(l, r);
	}
	/// (graine3, point 11) The params and the inserts' targets in one array for
	/// ModIn::apply; what it made of the inserts' goes to the engine (this sample).
	float modVals[P_COUNT + kInsModCount + core::kModIns + core::kModRoutes] = {};
	float insBase(int sl, int n) const {
		const core::InsertState& st = engine.ins[sl].s;
		if (n == 0)
			return st.mix;
		const core::InsertSpec& sp = core::insertSpec(st.fx);
		const int m = sp.main[n - 1];
		return st.fx != core::IFX_NONE && m >= 0 && m < sp.count ? st.p[st.fx][m] : 0.f;
	}
	void insModApply() {
		knobModsWanted();  // (corrmod)
		engine.moves.count = knobMods;
		const bool insToo = insModWanted();
		if (!knobMods && !insToo) {  // no slot's knob nor insert: the controls where they are
			mod.apply(modTable(), played.v);
			return;
		}
		std::memcpy(modVals, played.v, sizeof(float) * P_COUNT);
		for (int i = 0; insToo && i < kInsModCount; i++)
			modVals[P_COUNT + i] = insBase(i / kInsModPer, i % kInsModPer);
		if (mod.any())
			mod.apply(modTable(), modVals, [this](int ref) { return knobPlace(ref); });
		for (int i = 0; i < knobMods; i++)
			knobMod[i].add = modVals[P_COUNT + kInsModCount + i] - kit.slot[knobMod[i].slot].k[knobMod[i].k];
		std::memcpy(played.v, modVals, sizeof(float) * P_COUNT);
		for (int i = 0; insToo && i < kInsModCount; i++) {
			const float b = modVals[P_COUNT + i];
			const float base = insBase(i / kInsModPer, i % kInsModPer);
			if (b != base) {
				engine.insMod[i / kInsModPer][i % kInsModPer] = b;
				engine.insModOn = true;
			}
		}
	}
	float duckRelAt = -1.f, duckRelSr = 0.f;  // what the duck's return was worked out for
	void processSound(bool voiceOn, float& l, float& r) {
		dropKeep();  // (lot 20)
		takeBuffers();
		takeInsertAsks();  // (graine2)
		if (filesMissing.load(std::memory_order_relaxed))
			sayMissing();
		if (engine.insModOn)  // (graine3)
			engine.insModClear();
		if (mod.any()) {
			played = set;
			insModApply();
			for (int k = 0; k < core::kModRoutes; k++)
				if (mod.routeRef[k] >= 0 && mod.routeRef[k] < P_COUNT && stepped(mod.routeRef[k]))
					played.v[mod.routeRef[k]] = mod.routeModded[k] = std::round(played.v[mod.routeRef[k]]);
		}
		else {
			for (int k = 0; k < core::kModRoutes; k++)
				mod.routeRef[k] = -1;
			knobMods = engine.moves.count = 0;
		}
		l = r = 0.f;
		for (int i = 0; i < 4; i++)
			sendL[i] = sendR[i] = 0.f;
		if (engineFrozen || !voiceOn)
			return;
		if (!engine.busy()) {
			if (padFx.on()) {  // (graine3) a loop or a tail of the pad effects goes on
				float a = 0.f, b = 0.f;
				padFx.process(a, b);
				l = a * now()[P_LEVEL] * genTrimNow;  // (corr2 rythme, R14)
				r = b * now()[P_LEVEL] * genTrimNow;
			}
			else
				padFx.idle();
			return;
		}
		const float* v = now();
		float e = energy();
		engine.energyFlt = (e - 0.5f) * 2.f * v[P_NRG_FLT];
		engine.duckDepth = v[P_DUCK];
		if (v[P_DUCKREL] != duckRelAt || sampleRate != duckRelSr) {
			duckRelAt = v[P_DUCKREL];
			duckRelSr = sampleRate;
			engine.duckRelCoef = std::exp(-1.f / (duckReleaseSeconds(duckRelAt) * sampleRate));
		}
		engine.sc = duckIn;
		engine.bpm = bpm;
		float el, er;
		{  // (lot1512 sounddesign) MOD:PITCH on the free reading
			const float pe = mod.penvSemisNow();
			engine.penvMul = pe == 0.f ? 1.0 : std::exp2(static_cast<double>(pe) / 12.0);
		}
		playKit(el, er);
		padFx.process(el, er);  // (graine3)
		genTrimFeed(el * v[P_LEVEL], er * v[P_LEVEL]);  // (corr2 rythme, R14) heard before the trim
		const float m = v[P_LEVEL] * genTrimNow;
		l = el * m;
		r = er * m;
		const float mAB = padFx.on() ? m * (1.f - padFx.mix) : m;  // the slots' sends are taken before a pad effect: they give way to it
		sendL[0] = engine.sendAL * mAB * v[P_SENDA];
		sendR[0] = engine.sendAR * mAB * v[P_SENDA];
		sendL[1] = engine.sendBL * mAB * v[P_SENDB];
		sendR[1] = engine.sendBR * mAB * v[P_SENDB];
		sendL[2] = l * v[P_SENDC];
		sendR[2] = r * v[P_SENDC];
		sendL[3] = l * v[P_SENDD];
		sendR[3] = r * v[P_SENDD];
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
		float lv = 0.f;
		for (int s = 0; s < kSlots; s++)
			lv = std::fmax(lv, engine.level(s));
		cvFrame.natural[NAT_ENV] = lv;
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

	// --- the display -------------------------------------------------------------------------------
	PushColor slotPadColor(int s) const {
		if (!has(s))
			return s == sel ? PushColor::DarkGrey : PushColor::Off;
		float lv = engine.level(s);
		if (lv > 0.5f)
			return PushColor::White;
		if (lv > 0.02f)
			return slotHue(s);
		return s == sel ? slotHue(s) : slotDim(s);
	}
	void renderSteps(core::Canvas& cv) const {
		const Track& tr = seq.track[sel];
		const PushColor hue = slotHue(sel), dim = slotDim(sel);
		for (int row = 4; row < push::kPadRows; row++)
			for (int c = 0; c < push::kPadCols; c++) {
				const int st = stepOfPad(row, c);
				const Step& p = tr.step[st];
				PushColor col = PushColor::Off;
				if (st >= tr.length)
					col = p.on() ? PushColor::DarkGrey : PushColor::Off;
				else if (p.on())
					col = p.smp >= 0 ? slotHue(p.smp) : (p.vel >= 90 ? hue : dim);
				else if (barmap::isBeat(core::meter::id(), st))  // (lot2012 mesure2) the beats of the rack's meter (4/4: st % 4 == 0)
					col = PushColor::DarkGrey;
				if (tr.mute && p.on() && st < tr.length)
					col = PushColor::RedDark;
				if (running && seqPos[sel] == st)
					col = p.on() ? PushColor::White : PushColor::Grey;
				if (st == stepHeld)
					col = PushColor::White;
				if (p.on() && (p.locks() || p.cond || p.prob < 100) && col != PushColor::White)
					cv.setPad(row, c, col, push::PadAnim::PulseQuarter, push::dark(col));
				else
					cv.setPad(row, c, col);
			}
		for (int c = 0; c < kSlots; c++) {
			PushColor tcol = c == sel ? PushColor::White : (seq.track[c].empty() ? slotDim(c) : slotHue(c));
			if (stepHeld >= 0) {
				int smp = tr.step[stepHeld].smp;
				tcol = c == (smp >= 0 ? smp : sel) ? PushColor::White : (has(c) ? slotDim(c) : PushColor::Off);
			}
			cv.setPad(kRowTracks, c, tcol);
			cv.setPad(kRowMutes, c, seq.track[c].mute ? PushColor::Red : (seq.track[c].empty() ? PushColor::Off : PushColor::Green));
		}
		const bool notes = kit.slot[sel].step(K_MODE) == M_NOTES;
		const int heldCue = stepHeld >= 0 ? tr.step[stepHeld].cue : penNow();
		for (int row = 0; row < 2; row++)
			for (int c = 0; c < push::kPadCols; c++) {
				int cue = penCueOf(row, c, notes);
				PushColor col = cue == heldCue ? PushColor::White : (c % 4 == 0 ? hue : dim);
				if (!notes && kit.slot[sel].step(K_MODE) == M_SLICE && cue >= kit.slot[sel].step(K_SLICES))
					col = PushColor::Off;
				cv.setPad(row, c, col);
			}
	}
	void renderPads(core::Canvas& cv) const {
		if (view == V_STEPS)
			renderSteps(cv);
		else if (view == V_LAUNCH) {
			for (int row = 0; row < push::kPadRows; row++)
				for (int s = 0; s < kSlots; s++) {
					const int sc = sceneOfRow(row);
					PushColor col = PushColor::Off;
					if (scene[sc].used)
						col = (scene[sc].plays >> s) & 1 ? slotDim(s) : PushColor::DarkGrey;
					if (!has(s) && scene[sc].used)
						col = PushColor::DarkGrey;
					if (clipOf[s] == sc && engine.slotPlays(s))
						col = PushColor::Green;
					if (ask[s].on && (ask[s].stop ? clipOf[s] : clipWaits(s)) == sc)
						cv.setPad(row, s, ask[s].stop ? PushColor::Red : PushColor::Green, push::PadAnim::PulseQuarter, PushColor::Off);
					else
						cv.setPad(row, s, col);
				}
		}
		else {
			for (int s = 0; s < kSlots; s++) {
				PushColor c = slotPadColor(s);
				if (ask[s].on)
					cv.setPad(kRowSlots, s, ask[s].stop ? PushColor::Red : c, push::PadAnim::PulseQuarter, PushColor::Off);
				else if (shift && kit.slot[s].lock)
					cv.setPad(kRowSlots, s, c, push::PadAnim::BlinkTwoBeats, PushColor::White);
				else
					cv.setPad(kRowSlots, s, c);
				cv.setPad(kRowSelect, s, s == sel ? PushColor::White : (has(s) ? PushColor::DarkGrey : PushColor::Off));
				cv.setPad(kRowPadFx, s, padFx.fx == s ? PushColor::White : PushColor::Purple);  // (graine3) the pad effects
				cv.setPad(kRowStop, s, engine.slotPlays(s) ? PushColor::Red : (has(s) ? PushColor::RedDark : PushColor::Off));
			}
			const Sound& so = kit.slot[sel];
			const bool notes = so.step(K_MODE) == M_NOTES;
			const PushColor hue = slotHue(sel), dim = slotDim(sel);
			const int n = notes ? 0 : cuesReal(sel, so);
			for (int row = 0; row < 4; row++)
				for (int c = 0; c < push::kPadCols; c++) {
					PushColor col = PushColor::Off;
					if (has(sel)) {
						if (notes) {
							const int size = scale && scale->size > 0 ? scale->size : 7;
							int d = noteDegree(row, c);
							col = ((d % size) + size) % size == 0 ? hue : dim;
						}
						else if (so.step(K_LEVELS) != LV_OFF && devPage != DP_PLUS && row <= 1)  // (graine3) 16 LEVELS
							col = row * 8 + c == 8 ? PushColor::White : (row == 1 ? hue : dim);
						else {  // (graine3) rows 1-4, 32 cues a page
							int cue = so.step(K_LEVELS) != LV_OFF && devPage != DP_PLUS ? (row - 2) * 8 + c : padCue(row, c);
							col = cue < n ? (cue % 4 == 0 ? hue : dim) : PushColor::Off;
							if (devPage == DP_PLUS && cue == handSel && cue < n)
								col = PushColor::White;
						}
					}
					if (padDownNow[row][c] && col != PushColor::Off)
						col = PushColor::White;
					cv.setPad(row, c, col);
				}
		}
		if (newHeld)
			for (int c = 0; c < push::kPadCols; c++) {
				int st = genPager.styleAt(c, GS_COUNT);
				cv.setPad(0, c, st < 0 ? PushColor::Off : (st == genStyle ? PushColor::White : (c < 4 ? PushColor::Lime : PushColor::Turquoise)));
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
		else if (consoleOn()) {  // (graine3) Track: the slots; red = muted, blink = waits for the bar
			for (int t = 0; t < kSlots; t++) {
				const bool waits = muteWaits(t, false) || muteWaits(t, true);
				const bool heard = (engine.audible >> t) & 1u;
				ButtonColor c = (slotSolo >> t) & 1u ? ButtonColor::Green : (heard ? ButtonColor::Yellow : ButtonColor::Red);
				cv.setLower(t, has(t) || ((slotMute | slotSolo) >> t) & 1u ? c : ButtonColor::Off,
				            waits ? Led::Blink : (t == sel ? Led::Full : Led::Dim));
			}
		}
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
		cv.setButton(push::Button::Duplicate, duplicateHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Note, view == V_PLAY ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Track, view == V_TRACK ? Led::Full : Led::Dim);  // (graine3)
		{
			const bool notes = kit.slot[sel].step(K_MODE) == M_NOTES;
			cv.setButton(push::Button::OctaveUp, notes ? (noteOct < 2 ? Led::Dim : Led::Off) : ((view == V_STEPS && penPages() > 1 ? penPageNow() < penPages() - 1 : cuePage == 0 && cueCount(kit.slot[sel]) > 32) ? Led::Dim : Led::Off));
			cv.setButton(push::Button::OctaveDown, notes ? (noteOct > -2 ? Led::Dim : Led::Off) : ((view == V_STEPS && penPages() > 1 ? penPageNow() > 0 : cuePage > 0 && cueCount(kit.slot[sel]) > 32) ? Led::Dim : Led::Off));
		}
		cv.setButton(push::Button::Mute, muteHeld ? Led::Full : (slotMute ? Led::Dim : Led::Off));
		cv.setButton(push::Button::Solo, soloHeld ? Led::Full : (slotSolo ? Led::Dim : Led::Off));
		cv.setButton(push::Button::Clip, view == V_LAUNCH ? Led::Full : (view == V_STEPS ? Led::Blink : Led::Dim));
		cv.setButton(push::Button::New, newHeld ? Led::Full : genBar.waiting() ? Led::Blink : Led::Dim);
		cv.setButton(push::Button::Record, resRecording ? Led::Full : (resArmed ? Led::Blink : (recWrite ? (running ? Led::Blink : Led::Full) : Led::Dim)));
		if (newHeld)
			core::pageArrows(cv, genPager.page, core::StylePager::pages(GS_COUNT));
		else if (view == V_STEPS)
			core::pageArrows(cv, seqPage, kStepsMax / 32);
		else if (view == V_LAUNCH)
			core::pageArrows(cv, launchPage, kScenes / 8);
		else {
			cv.setButton(push::Button::Left, sel > 0 ? Led::Dim : Led::Off);
			cv.setButton(push::Button::Right, sel < kSlots - 1 ? Led::Dim : Led::Off);
		}
	}
	void where(char* out, size_t size) const {
		if (insPage())  // (graine2)
			std::snprintf(out, size, "%s", insSub() ? "FX:INSERT 2" : "FX:INSERT");
		else if (devPage == DP_AMPENV)  // (lot 7)
			std::snprintf(out, size, "AMP:FLT PIT MOD ENV");
		else if (devPage == DP_AMPHAND)  // (lot 20)
			std::snprintf(out, size, "AMP:SUSTAIN VARY");
		else if (devPage > 0)
			kTabs.title(devPage, out, size);
		else
			std::snprintf(out, size, "%s", view == V_LAUNCH ? "CLIP" : (view == V_STEPS ? "STEPS" : (view == V_TRACK ? "TRACK" : "PLAY")));
	}
	void header(core::Canvas& cv) const {
		char ed[16], w[20], badges[32];
		if (sceneNow >= 0)
			std::snprintf(ed, sizeof(ed), "%s:%s%s", session::sceneTag(sceneNow), scene[sceneNow].name, edited() ? "*" : "");
		else
			std::snprintf(ed, sizeof(ed), "custom");
		where(w, sizeof(w));
		std::snprintf(badges, sizeof(badges), "%s%s%s%s", loader.busy.load() > 0 ? "LOAD " : "", mod.any() ? "MOD " : "", engineFrozen ? "BNC " : "",
		              xfadeOn() ? "XF" : "");
		core::header(cv, "GRAINE", ed, w, badges);
	}
	/// "S3 Ghosthack_Underg" / "150 F#m 0:08 BOUCLE"
	void slotBlocks(core::Canvas& cv) const {
		char a[40], b[40];
		const SlotBuf* f = file(sel);
		if (!f) {
			std::snprintf(a, sizeof(a), "S%d empty", sel + 1);
			std::snprintf(b, sizeof(b), "Sh+Brws=FILES");
		}
		else {
			char key[8] = "", tempo[12] = "";
			if (f->key >= 0)
				std::snprintf(key, sizeof(key), " %s%s", kKeyNames[f->key], f->minor ? "m" : "");
			if (f->bpm > 0.f)
				std::snprintf(tempo, sizeof(tempo), "%.0f%s", static_cast<double>(f->bpm), f->bpmNamed ? "" : "?");
			int secs = static_cast<int>(f->seconds());
			char mode[16];
			knobText(K_MODE, kit.slot[sel].k[K_MODE], mode, sizeof(mode));
			std::snprintf(a, sizeof(a), "%sS%d %.13s", kit.slot[sel].lock ? "*" : "", sel + 1, f->name);
			std::snprintf(b, sizeof(b), "%s%s %d:%02d %.8s", tempo[0] ? tempo : "--", key, secs / 60, secs % 60, mode);
			if (layerCount(sel) > 1) {  // (graine3) its layers
				const size_t at = std::strlen(b);
				std::snprintf(b + at, sizeof(b) - at, " x%d", layerCount(sel));
			}
		}
		cv.setBlock(0, 2, a);
		cv.setBlock(0, 3, b);
	}
	void renderControls(core::Canvas& cv) const {
		char buf[24], name[24];
		if (consoleOn()) {  // (graine3) Track: a column a slot
			const int k = kConsoleKnob[clampi(consoleKind, 0, CK_COUNT - 1)];
			for (int e = 0; e < kSlots; e++) {
				const SlotBuf* f = file(e);
				std::snprintf(name, sizeof(name), "%d %.6s", e + 1, f ? f->name : "--");
				cv.setColumn(1, e, name);
				knobText(k, kit.slot[e].k[k], buf, sizeof(buf));
				const bool muted = (slotMute >> e) & 1u, solo = (slotSolo >> e) & 1u;
				if (muted || solo) {
					char mark[48];
					std::snprintf(mark, sizeof(mark), "%c %s", muted ? 'M' : 'S', buf);
					cv.setColumn(2, e, mark);
				}
				else
					cv.setColumn(2, e, buf);
			}
			return;
		}
		for (int e = 0; e < push::kEncoders; e++) {
			if (devPage == 0) {
				liveColumn(e, name, sizeof(name), buf, sizeof(buf));
				cv.setColumn(1, e, name);
				cv.setColumn(2, e, buf);
				continue;
			}
			int code = devPage < DP_COUNT ? kPageSlots[devPage][e] : -1;
			if (code >= X_STYLE && code <= X_LAST) {
				specialText(code, name, sizeof(name), buf, sizeof(buf));
				cv.setColumn(1, e, name);
				cv.setColumn(2, e, buf);
				continue;
			}
			if (code >= kKnob && code < kKnob + K_COUNT) {
				int k = code - kKnob;
				if (k == K_SENDA || k == K_SENDB) {  // (corr2 surface, S7) the bus's real word ("Sl REV" before)
					char bw[8], nm[12];
					core::words::busShort(k - K_SENDA, 4, bw, sizeof(bw));
					std::snprintf(nm, sizeof(nm), "Sl %s", bw);
					cv.setColumn(1, e, nm);
				}
				else
					cv.setColumn(1, e, knob(k).unit == U_SWITCH ? core::families::columnName(knob(k).steps, kit.slot[sel].k[k], knob(k).shortName) : knob(k).shortName);
				slotKnobText(sel, k, buf, sizeof(buf));
				for (int i = 0; i < knobMods; i++)
					if (knobMod[i].slot == sel && knobMod[i].k == k) {  // (corrmod) as it plays, '~'
						buf[0] = '~';
						knobText(k, refPlays(knobModRef(sel, k)), buf + 1, sizeof(buf) - 1);
						break;
					}
				cv.setColumn(2, e, buf);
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
	void render(core::Canvas& cv) {
		renderPads(cv);
		renderButtons(cv);
		header(cv);
		slotBlocks(cv);
		renderControls(cv);
		if (cvPage())
			renderMod(cv);
		if (insPage())  // (graine2) the slot chosen's insert
			core::insertDraw(cv, engine.ins[sel].s, insSub(), false), engine.ins[sel].markShown();  // finger on encoder 1 + New = its DICE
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
		if (view == V_STEPS && stepHeld >= 0) {
			const Step& p = seq.track[sel].step[stepHeld];
			char buf[16];
			for (int i = 0; i < push::kEncoders; i++) {
				bool own = true;  // (lot2012 graine3) MICRO and SLIDE are GRAINE's too
				if (devPage > 0 && (encoderKnob(i) >= 0 || (insPage() && (i == 1 || i >= 3)))) {
					const int slot = p.smp >= 0 && p.smp < kSlots ? p.smp : sel;
					const auto& in = engine.ins[slot].s;
					const int k = encoderKnob(i);
					const int code = k >= 0 ? k : kLockIns + (in.edit ? 6 : 0) + (i == 1 ? 0 : i - 2);
					for (int j = 0; j < kStepLocks; ++j) {
						if (lockKnob(p.lockK[j]) != code) continue;
						const float base = k >= 0 ? kit.slot[slot].k[k] : insBase(in, code);
						const float v = lockValue(p.lockK[j], p.lockV[j], base);
						if (k >= 0) knobText(k, v, buf, sizeof(buf));
						else std::snprintf(buf, sizeof(buf), "%.0f%%", v * 100.f);
						core::offsetColumn(buf, sizeof(buf), core::unpackStep(p.lockV[j]));
						cv.setColumn(2, i, buf);
					}
					continue;
				}  // a Device tab: the knobs (graine2: the insert's), a turn locks them
				cv.setColumn(1, i, own ? core::kAttrNames[i] : "--");
				stepAttrText(p, i, buf, sizeof(buf));
				cv.setColumn(2, i, own ? buf : "");
			}
			std::snprintf(buf, sizeof(buf), "T%d STEP %d", sel + 1, stepHeld + 1);
			cv.setBlock(0, 2, buf);
			std::snprintf(buf, sizeof(buf), "LOCKS %d/%d", p.lockCount(), kStepLocks);  // (lot2012 graine3)
			cv.setBlock(0, 3, p.locks() ? buf : "Device+enc = LOCK");
		}
		if (devPage == DP_PLUS) {  // + TRANCHE: the wave and the slices on line 4
			char line[push::kDisplayWidth + 1];
			sliceLine(line, sizeof(line));
			cv.setBottom(line);
		}
		guide.apply(cv, shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
		if (newHeld)
			core::showStylePage(cv, genPager, GS_COUNT, [](int i) { return kGenNames[i]; });
		liveSet.publish();
	}
	void legend(core::Legend& l, bool shiftLayer) const {
		for (int t = 0; t < core::TAB_COUNT; t++)
			l.setLower(t, !kTabs.active(t) ? "" : t == core::TAB_PLUS ? "+SLICE" : kTabTitles[t], kTabs.tabOf(devPage) == t ? "here" : "");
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
			l.setHint("SHIFT+slot: lock  SHIFT+New: GEN  SHIFT+Browse: FILES");
			l.setHint2("SHIFT+scene: now  SHIFT+Undo: redo  SHIFT+enc: fine");
		}
		else if (insPage()) {  // (graine2)
			l.setHint("%s", insSub() ? core::kInsert2Hint : "INSERT of the slot: 1 effect 2 mix 3 A/B (Sh: slide, B band) 4-8");
			l.setHint2("row7 = choose the slot  Add Effect = here  B after A");
		}
		else if (view == V_STEPS) {
			l.setHint("STEPS: rows8-5 steps  row4 track  row3 mutes  rows1-2 cue pen");
			l.setHint2("step held: enc=attrs, Device+enc=LOCK, row4=SAMPLE  Clip=launch");
		}
		else if (consoleOn()) {  // (graine3)
			for (int t = 0; t < kSlots; t++) {
				char n[8];
				std::snprintf(n, sizeof(n), "S%d", t + 1);
				l.setLower(t, n, (slotMute >> t) & 1u ? "mute" : (slotSolo >> t) & 1u ? "solo" : "");
			}
			l.setHint("TRACK: enc = the slots  Track again: LEVEL PAN SND A/B");
			l.setHint2("row: choose  Mute+row: mute  Solo+row: solo (bar)");
		}
		else if (view == V_LAUNCH) {
			l.setHint("CLIP: a column a slot, a row a pattern  <> = A B C D");
			l.setHint2("tap = launch  again = stop  Rec=WRITE  Shift+Rec=RESAMPLE");
		}
		else {
			l.setHint("row8: play slot  row7: choose  row5: stop  rows1-2: cues");
			l.setHint2("enc: the slot  Clip: launcher, again: steps  New: MUTATE");
		}
	}

	void publishState() {
		int back = 1 - shownFront.load(std::memory_order_relaxed);
		Shown& s = shown[back];
		s.sceneNow = sceneNow;
		s.queued = queued;
		s.sel = sel;
		s.view = view;
		s.used = usedScenes();
		for (int i = 0; i < kScenes; i++)
			std::snprintf(s.name[i], sizeof(s.name[i]), "%s", scene[i].used ? scene[i].name : "");
		for (int k = 0; k < kSlots; k++) {
			const SlotBuf* f = file(k);
			std::snprintf(s.file[k], sizeof(s.file[k]), "%s", f ? f->name : "");
			for (int w = 0; w < 64; w++)
				s.wave[k][w] = f ? static_cast<uint8_t>(std::max(f->wave[2 * w], f->wave[2 * w + 1])) : 0;
			s.mode[k] = static_cast<int8_t>(kit.slot[k].step(K_MODE));
			s.bpm10[k] = static_cast<int16_t>(f && f->bpm > 0.f ? std::lround(f->bpm * 10.f) : 0);
			s.key[k] = static_cast<int8_t>(f && f->key >= 0 ? f->key + (f->minor ? 12 : 0) : -1);
			float lv = engine.level(k);
			s.lit[k] = static_cast<uint8_t>(lv > 0.5f ? 2 : (lv > 0.02f ? 1 : 0));
			float ph = engine.playhead(k);
			s.mix[k] = static_cast<uint8_t>(((slotMute >> k) & 1u) | ((slotSolo >> k) & 1u) << 1 | (muteWaits(k, false) ? 4u : 0u) | (muteWaits(k, true) ? 8u : 0u));
			s.head[k] = static_cast<int8_t>(ph < 0.f ? -1 : clampi(static_cast<int>(ph * 64.f), 0, 63));
		}
		s.loading = loader.busy.load() > 0;
		s.running = running;
		s.mod = mod.any();
		s.energy = energy();
		s.genStyle = genStyle;
		for (int k = 0; k < kSlots; k++)  // (graine2) the inserts, for the panel
			engine.ins[k].publish();
#ifdef PUSHRACK_APP
		appShow(s);
#endif
		shownFront.store(back, std::memory_order_release);
	}
	const Shown& front() const { return shown[shownFront.load(std::memory_order_acquire)]; }

	// --- the patch -----------------------------------------------------------------------------
	// One text field (the module saves it as "state"), version 1: the pattern
	// recalled, the slot chosen, the style; the slots' settings ("snd ..."),
	// the tracks ("trk ..."), then the patterns that hold something ("scene <n>
	// <used> <name> <plays> <values...>" followed by their "ssnd <n> ..." and
	// "strk <n> ..." lines). The files are the module's ("files" in the JSON).
	// The UI thread calls these (they allocate).
	void save(std::string& out) const {
		char b[96];
		std::snprintf(b, sizeof(b), "graine 1 %d %d %d\n", sceneNow, sel, genStyle);
		out = b;
		if (starterOn) out += "starter 1\n";
		if (resSrc != RS_OWN) {  // (graine2) RESAMPLE's source; absent = its own output
			std::snprintf(b, sizeof(b), "res %d\n", resSrc);
			out += b;
		}
		if (resMute)  // (lot1512 resample, nuit) RES.MUTE; absent = off
			out += "rmute 1\n";
		if (resLen != RL_4) {  // (corr flux F7) RESAMPLE's length; absent = 4 bars
			std::snprintf(b, sizeof(b), "rlen %d\n", resLen);
			out += b;
		}
		if (slotMute || slotSolo) {  // (graine3) Track's mutes and solos; absent = none
			std::snprintf(b, sizeof(b), "mix %d %d\n", slotMute, slotSolo);
			out += b;
		}
		if (genFiles != GF_OFF || resDest != RD_SEL) {  // (graine3) GEN FILES, RES.DST; absent = off, the slot shown
			std::snprintf(b, sizeof(b), "gfil %d %d\n", genFiles, resDest);
			out += b;
		}
		if (genTrim != 1.f) {  // (corr2 rythme, R14) the soft level of the last GEN; absent = 1, as before
			std::snprintf(b, sizeof(b), "gtrm %.5f\n", static_cast<double>(genTrim));
			out += b;
		}
		kitText(kit, "snd", out);
		seqText(seq, "trk", out);
		{  // (graine2) the slots' inserts not as new: "ins <slot> <InsertState::write()>"
			core::InsertState now[kSlots];
			for (int k = 0; k < kSlots; k++)
				now[k] = engine.ins[k].s;
			insText(now, "ins", -1, out);
		}
		for (int i = 0; i < kScenes; i++) {
			const graine::Scene& sc = scene[i];
			if (!sc.used && !sceneChain.chained(i))
				continue;
			char name[9];
			std::snprintf(name, sizeof(name), "%s", sc.name[0] ? sc.name : "-");
			for (char& c : name)
				if (c == ' ')
					c = '_';
			std::snprintf(b, sizeof(b), "scene %d %d %s %d", i, sc.used ? 1 : 0, name, sc.plays);
			out += b;
			for (int k = 0; k < P_COUNT; k++) {
				std::snprintf(b, sizeof(b), " %.6g", static_cast<double>(sc.v[k]));
				out += b;
			}
			out += "\n";
			char tag[16];
			for (int k = 0; k < kSlots; k++) {
				std::snprintf(tag, sizeof(tag), "ssnd %d", i);
				soundText(sc.kit.slot[k], k, tag, out);
			}
			if (sc.used && sc.trim > 0.f) {  // (corrjeu, S14) absent = a scene of before
				std::snprintf(b, sizeof(b), "strim %d %.5f\n", i, static_cast<double>(sc.trim));
				out += b;
			}
			std::snprintf(tag, sizeof(tag), "strk %d", i);
			seqText(sc.seq, tag, out);
			insText(sc.ins, "sins", i, out);  // (graine2)
		}
	}
	/// (graine2) Lines "<kind> [<scene>] <slot> <text>" of the inserts not as new.
	static void insText(const core::InsertState* ins, const char* kind, int scene, std::string& out) {
		static const core::InsertState kNew;
		std::unique_ptr<char[]> text(new char[core::kInsertTextMax]);
		for (int k = 0; k < kSlots; k++) {
			if (ins[k] == kNew)
				continue;
			ins[k].write(text.get(), core::kInsertTextMax);
			char head[24];
			if (scene >= 0)
				std::snprintf(head, sizeof(head), "%s %d %d ", kind, scene, k);
			else
				std::snprintf(head, sizeof(head), "%s %d ", kind, k);
			out += head;
			out += text.get();
			out += "\n";
		}
	}
	static void insRead(const char* q, core::InsertState& ins) {
		std::string t;
		while (*q == ' ')
			q++;
		while (*q && *q != '\n' && *q != '\r')
			t += *q++;
		ins.read(t.c_str());
		ins.pos = core::INS_PRE;
		ins.edit = 0;
	}
	bool load(const char* text) {
		if (!text || std::strncmp(text, "graine 1", 8))
			return false;
		starterOn = std::strstr(text, "\nstarter 1\n") && starter.ok();
		const char* p = text + 8;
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
		// (corr 2212) what waited, and the anchor, were the kit's of before
		genBar.cancel();
		cancelFileGen();
		fileBackMask.store(0, std::memory_order_release);
		anchorSet = anchorFilesWait = false;
		targetAsk = -1;
		queued = -1;
		sel = clampi(static_cast<int>(num(0.0)), 0, kSlots - 1);
		genStyle = clampi(static_cast<int>(num(0.0)), 0, GS_COUNT - 1);
		kit = Kit();
		seq = Seq();
		for (graine::Scene& sc : scene)
			sc = graine::Scene();
		for (int k = 0; k < kSlots; k++)  // (graine2) none in a patch of before
			insPut(k, core::InsertState());
		resSrc = RS_OWN;
		resLen = RL_4;  // (corr flux F7)
		resMute = false;  // (lot1512 resample, nuit)
		slotMute = slotSolo = 0;  // (graine3)
		genFiles = GF_OFF;
		resDest = RD_SEL;
		genTrimSet(1.f);  // (corr2 rythme, R14) absent: as before
		genDrawn = genDrawnDone = 0;
		mutesAsked.clear();
		while (*p) {
			while (*p && *p != '\n')
				p++;
			if (*p == '\n')
				p++;
			if (!std::strncmp(p, "snd ", 4)) {
				p += 4;
				int i = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kSlots)
					soundRead(kit.slot[i], p);
			}
			else if (!std::strncmp(p, "trk ", 4)) {
				p += 4;
				int t = static_cast<int>(num(-1.0));
				if (t >= 0 && t < kSlots)
					trackRead(seq.track[t], p);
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
				int plays = static_cast<int>(num(0.0));
				if (i < 0 || i >= kScenes)
					continue;
				graine::Scene& sc = scene[i];
				sc.used = used;
				sc.plays = static_cast<uint8_t>(plays & 0xFF);
				sc.trim = 0.f;  // (corrjeu, S14) "strim" says it
				sc.drawn = 0;
				std::snprintf(sc.name, sizeof(sc.name), "%s", std::strcmp(name, "-") ? name : "");
				for (int k = 0; k < P_COUNT; k++)
					sc.v[k] = clampParam(k, static_cast<float>(num(param(k).def)));
			}
			else if (!std::strncmp(p, "ssnd ", 5)) {
				p += 5;
				int i = static_cast<int>(num(-1.0));
				int k = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kScenes && k >= 0 && k < kSlots)
					soundRead(scene[i].kit.slot[k], p);
			}
			else if (!std::strncmp(p, "strk ", 5)) {
				p += 5;
				int i = static_cast<int>(num(-1.0));
				int t = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kScenes && t >= 0 && t < kSlots)
					trackRead(scene[i].seq.track[t], p);
			}
			else if (!std::strncmp(p, "mix ", 4)) {  // (graine3)
				p += 4;
				slotMute = static_cast<uint8_t>(clampi(static_cast<int>(num(0.0)), 0, 255));
				slotSolo = static_cast<uint8_t>(clampi(static_cast<int>(num(0.0)), 0, 255));
			}
			else if (!std::strncmp(p, "gfil ", 5)) {  // (graine3)
				p += 5;
				genFiles = clampi(static_cast<int>(num(0.0)), 0, GF_COUNT - 1);
				resDest = clampi(static_cast<int>(num(0.0)), 0, RD_COUNT - 1);
			}
			else if (!std::strncmp(p, "strim ", 6)) {  // (corrjeu, S14)
				p += 6;
				const int i = static_cast<int>(num(-1.0));
				const float g = static_cast<float>(num(0.0));
				if (i >= 0 && i < kScenes)
					scene[i].trim = g > 0.f && std::isfinite(g) ? std::fmin(kGenTrimMax, std::fmax(kGenTrimMin, g)) : 0.f;
			}
			else if (!std::strncmp(p, "gtrm ", 5)) {  // (corr2 rythme, R14)
				p += 5;
				genTrimSet(static_cast<float>(num(1.0)));
			}
			else if (!std::strncmp(p, "rmute ", 6)) {  // (lot1512 resample, nuit)
				p += 6;
				resMute = num(0.0) > 0.5;
			}
			else if (!std::strncmp(p, "rlen ", 5)) {  // (corr flux F7)
				p += 5;
				resLen = clampi(static_cast<int>(num(3.0)), 0, RL_COUNT - 1);
			}
			else if (!std::strncmp(p, "res ", 4)) {  // (graine2)
				p += 4;
				resSrc = clampi(static_cast<int>(num(0.0)), 0, RS_COUNT - 1);
			}
			else if (!std::strncmp(p, "ins ", 4)) {  // (graine2)
				p += 4;
				int k = static_cast<int>(num(-1.0));
				if (k >= 0 && k < kSlots) {
					core::InsertState st;
					insRead(p, st);
					insPut(k, st);
				}
			}
			else if (!std::strncmp(p, "sins ", 5)) {
				p += 5;
				int i = static_cast<int>(num(-1.0));
				int k = static_cast<int>(num(-1.0));
				if (i >= 0 && i < kScenes && k >= 0 && k < kSlots)
					insRead(p, scene[i].ins[k]);
			}
		}
		engine.audible = audibleMask();  // (graine3)
		sceneNow = clampi(nowScene, -1, kScenes - 1);
		if (sceneNow >= 0 && !scene[sceneNow].used)
			sceneNow = -1;
		queued = -1;
		undo.clear();
		for (int i = 0; i < kScenes; i++)  // (graine3) the pool starts again
			sceneAt[i] = -1;
		poolCollect();
		return true;
	}

	void status(char* buf, size_t size) const {
		int on = 0;
		for (int s = 0; s < kSlots; s++)
			on += has(s) ? 1 : 0;
		std::snprintf(buf, size, "%s%s  %d files  %s", sceneNow >= 0 ? scene[sceneNow].name : "custom", edited() ? "*" : "", on,
		              kGenNames[clampi(genStyle, 0, GS_COUNT - 1)]);
	}
};

}  // namespace pushgraine
