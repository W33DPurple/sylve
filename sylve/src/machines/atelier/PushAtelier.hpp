#pragma once
// Push ATELIER (lot1512 atelier) — the sound-design machine, played from the
// Push: one sound of ONDE with everything the lot gave it (Atelier.hpp), made
// by GEN, moved by MUTATE, thrown by LIBERTE, shaped page by page, linked by a
// source held and an encoder, drawn on the pads, sequenced, sent to the ONDE
// of the other machines or rendered into a sample. Pure C++17, no Rack
// dependency: tests/test_lot1512_atelier_push.cpp drives it.
//
// Threads: the surface is the audio thread's (the module's process()). It plays
// the engine (notes), moves its params at once (an encoder heard with no delay)
// and posts every gesture to the worker (Atelier::post), which keeps the sound,
// its Undo and its history, and publishes it back (Atelier::take).
//
//   Device       the tabs (charter): SOURCE (8 pages: OSC, UNI of the oscillator
//                chosen by In / Out, SUB NOISE, FOLD, MORPH, OSC MORE, GEN TABLES, USER), FILTRE (2),
//                AMPLI (ENV 1 2, ENV 3, ENV 4), FX (the six effects: encoders
//                1-6 = the effect of each slot, one after the other, Shift =
//                a family at a time, Delete = the slot emptied; 7 = FX MIX;
//                2 the MIX of each; 3-8 the settings of effect 1-6), MOD (MATRIX, VLFO: the
//                one chosen, In / Out or encoder 8, its Delay and Smooth with it, MOD, MOD 2, CV IN, CV OUT), PAS (the sequencer), CURVES (A and B,
//                16 points each), +ATELIER (style, family, MUTATE's amount,
//                the history, where SEND goes, RENDER's key and length, the
//                cost of the sound's circuits)
//   no page up   encoders = ONDE's first eight (Table, Pos, WarpAmt, Unison,
//                Detune, Cutoff, Reso, Snd M1)
//   lower row    (no page up) PLAY | SEQ | DRAW | GEN | MUTATE | LIBERTE |
//                SEND | RENDER; (a page up) the eight tabs
//   scene        held = a source (VLFO 1-4, ENV 2, ENV 3, VEL, SND M1; Shift:
//                VLFO 5-8, ENV 4, RANDOM, NOTE, RND NOTE): an encoder turned
//                meanwhile = the link from it to that setting (the 16 links)
//   New          MUTATE; Shift + New = GEN; Delete + New = back to the anchor
//   Shift + GEN  (lower row, no page up) +ATELIER 2/4: the settings of GEN, LIBERTE on
//                encoder 8 alone; 3/4 KEEP; New and Shift + New leave the page up (atgen)
//   Delete + the encoder of a setting: every link onto it deleted, it does not move (atgen)
//   Delete + GEN (lower row, no page up) INIT: one saw, no filter, link or effect (atgen)
//   Undo         Undo (16 levels); Shift + Undo = Redo
//   pads PLAY    a keyboard in Core's key (three degrees a row, as Keys)
//   pads SEQ     rows 8-5 = 32 steps (Left / Right: the page), rows 4-1 the
//                keyboard: a step tapped = the last key played there; a step
//                held + keys = its notes (up to four); a step held + encoders
//                1-4 = NOTE (all its notes), VEL, GATE, PROB; a short tap on a
//                full step = cleared; Delete + step = cleared; (lot2012 atelier4)
//                a step held + a step further = TIE up to there (again: untied),
//                a step held + encoder 8 = SLIDE; (corrlis) no step held, no page
//                open: the encoders = the notes of the eight steps of the row
//                touched last (a degree of the mood; Shift = an octave); the edits in ATELIER's Undo;
//                (atelier6) Double = the pattern twice as long, copied (16 > 32 > 64);
//                Duplicate held + a step + another = the first copied with its locks
//   Record       (atelier6) the pads write the pattern that plays: the nearest step,
//                VEL, GATE (TIE past four steps), chords of four; a take = one Undo
//   Shift + the encoder of Table, Table B, Dest, a filter's type = the next group (Jump.hpp)
//   pads DRAW    the curve (A, or B: DRAW again), eight points a page (Left /
//                Right: points 1-8, 9-16): a column = a point, a row = its value;
//                (lot2012 atelier3) DRAW a third time = TABLE: the table DRAWN
//                (Table switch, the last), frames A-D along Pos, each a WAVE
//                (16 / 32 points, Left / Right) or HARM (harmonics 1-32, a row =
//                6 dB, the bottom row = off); encoders FRAME FRAMES VIEW POINTS
//                COPY> FROM, OSC 1's Table and Pos
//   Octave       the keyboard by octaves
#include "Atelier.hpp"
#include "Jump.hpp"
#include "Pen.hpp"
#include "Lines.hpp"  // (lot2012 styles3) GEN of notes: the rhythms and contours of each style
#include "Seq.hpp"
#include "../Machine.hpp"
#include "../../core/ModSpan.hpp"  // (corrfiltres) modGrown
#include "../../core/ArpEngine.hpp"  // (lot2012 arp) PAS 2/2 ARP
#include "../../core/Editor.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Live.hpp"
#include "../../core/ModIn.hpp"
#include "../../core/NoteLink.hpp"
#include "../../core/SceneHold.hpp"  // (atgen) the rack's page of scenes
#include "../../core/Shared.hpp"     // kSceneStoreSeconds
#include "../../core/StepGrammar.hpp"
#include "../../core/StripDose.hpp"  // (corrjeu)
#include "../../core/Tabs.hpp"
#include "../../core/MeterGen.hpp"  // (lot2012 mesure2b) the rack's meter

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pushatelier {

using machine::Context;
using push::ButtonColor;
using push::Led;
using push::PushColor;

constexpr PushColor kHue = PushColor::Orchid;
constexpr const char* kTabOwn[core::TAB_COUNT] = {"SOURCE", "FILTER", "AMP", "FX", "MOD", "SEQ", "CURVES", ""};
/// (lot1512 atelier, charter) FX 2/8 = the mixes of the six slots; MOD 5, 6 = CV IN, CV OUT.
/// (parts D, E) CURVES 5-8 = the time of each point; +ATELIER 4/4 = the options.
/// (lot2012 drive) FILTRE 3/3 = FILT DRIVE: the two drive types.
/// (lot2012 atelier3) SOURCE 8/8 = USER: the files of USER 1-8 (after GEN TABLES).
/// (atgen) +ATELIER 2/4 GEN (its settings), 3/4 KEEP (what stays through it). The pages most
/// used come first in their tab: MOD 1/6 MATRIX. No setting depends on
/// that order: its ref is ONDE's param, its key in the patch names ONDE's page (keyOf), not its place.
/// (atelier6) One page for the three oscillators, one for their unison, one for the eight
/// VLFO (Delay and Smooth with them): In / Out choose which. SOURCE 12 -> 8, MOD 11 -> 6.
constexpr core::TabSet kTabs = {{8, 3, 4, 8, 6, 2, 8, 6}, "ATELIER", kTabOwn};  // (lot2012 arp) PAS 2/2 ARP
constexpr int kDevPages = 8 + 3 + 4 + 8 + 6 + 2 + 8 + 6;
/// (atelier6) The panel's editor keeps a page for each: the mouse sees them all, no choice to make first.
constexpr core::TabSet kPanelTabs = {{12, 3, 4, 8, 11, 2, 8, 6}, "ATELIER", kTabOwn};
constexpr int kSubArp = 1;  // (lot2012 arp) PAS 2/2: the arpeggiator of the keyboard
constexpr int kSubTimes = 4;
constexpr int kSubGen = 1, kSubKeep = 2, kSubOptions = 3;  // (atgen)
constexpr int kSubBlend = 4;  // (1.4) +ATELIER 5/6: two sounds made one (Blender.hpp)
constexpr int kSubImage = 5;  // (1.6) +ATELIER 6/6: a picture made a sound (Imager.hpp)
constexpr int kSubOsc = 0, kSubUni = 1, kSubUser = 7;
constexpr int kSubMatrix = 0, kSubVlfo = 1, kSubCvIn = 4, kSubCvOut = 5, kSubFxMix = 1;
constexpr int kPanelCvIn = 9, kPanelCvOut = 10;
constexpr int kSubFxSet = 2;  // (atelier fx) FX 3/8 .. 8/8: the settings of the effect of slot 1-6
/// (atelier6) The pages of several: the oscillator, the VLFO chosen.
constexpr int8_t kPgOsc = -2, kPgUni = -3, kPgVlfo = -4;
/// (lot 7) AMP: an envelope a page (onde::kEnvPageParams), + 0..3.
constexpr int8_t kPgEnv = 100;
static_assert(kPgEnv > onde::kPagesAll, "past ONDE's pages");
/// ONDE's page of each sub-page (-1: a page of ATELIER's own).
constexpr int8_t kOndePage[core::TAB_COUNT][8] = {
	{kPgOsc, kPgUni, 7, 6, 17, 16, 28, -1},  // (lot2012 atelier3) 8: USER (ATELIER's own)
	{8, 9, onde::kPageDrive, -1, -1, -1, -1, -1},
	{kPgEnv, kPgEnv + 1, kPgEnv + 2, kPgEnv + 3, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{15, kPgVlfo, 14, 23, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1},
	{24, 25, 26, 27, -1, -1, -1, -1},  // CURVES 5-8: the times (ATELIER's own)
	{-1, -1, -1, -1, -1, -1, -1, -1},
};
/// The same for the panel's pages.
constexpr int8_t kPanelPage[core::TAB_COUNT][12] = {
	{0, 1, 2, 3, 7, 6, 4, 5, 17, 16, 28, -1},
	{8, 9, onde::kPageDrive, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	{kPgEnv, kPgEnv + 1, kPgEnv + 2, kPgEnv + 3, -1, -1, -1, -1, -1, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	{15, 12, 13, 14, 23, 18, 19, 20, 21, -1, -1, -1},
	{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	{24, 25, 26, 27, -1, -1, -1, -1, -1, -1, -1, -1},  // CURVES 5-8: the times (ATELIER's own)
	{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};
constexpr const char* kSubNames[core::TAB_COUNT] = {
	"OSC|UNI|SUBNOIS|FOLD|MORPH|MORE|GENTAB|USER", "FILT1|FILT2|DRIVE", "AMPENV|FLTENV|MODENV3|MODENV4", "FX|MIX|SET1|SET2|SET3|SET4|SET5|SET6",
	"MATRIX|VLFO|MOD|MOD2|CVIN|CVOUT", "SEQ|ARP", "A1-8|A9-16|B1-8|B9-16|TA1-8|TA9-16|TB1-8|TB9-16", "ATELIER|GEN|KEEP|OPTIONS|BLEND|IMAGE"};

enum View { V_PLAY, V_SEQ, V_DRAW, V_COUNT };
enum Lower { L_PLAY, L_SEQ, L_DRAW, L_GEN, L_MUTATE, L_LIBERTE, L_SEND, L_RENDER };
constexpr const char* kLowerNames[push::kRowButtons] = {"PLAY", "SEQ", "DRAW", "GEN", "MUTATE", "FREEDOM", "SEND", "RENDER"};
/// The sources of the scene buttons (top first); Shift: the second bank.
constexpr int kSrcBank[2][push::kSceneButtons] = {
	{onde::SRC_LFO1, onde::SRC_LFO2, onde::SRC_LFO3, onde::SRC_LFO4, onde::SRC_ENV2, onde::SRC_ENV3, onde::SRC_VEL, onde::SRC_M1},
	{onde::SRC_LFO5, onde::SRC_LFO6, onde::SRC_LFO7, onde::SRC_LFO8, onde::SRC_ENV4, onde::SRC_RANDOM, onde::SRC_NOTE, onde::SRC_RNDNOTE},
};
enum PlusEnc { PE_STYLE, PE_FAMILY, PE_MUTAMT, PE_HISTORY, PE_SEND, PE_RKEY, PE_RLEN, PE_COST };
constexpr const char* kPlusNames[push::kEncoders] = {"Style", "Family", "Mut Amt", "History", "Send to", "Rnd Key", "Rnd Len", "Cost"};
constexpr const char* kPasNames[push::kEncoders] = {"Length", "Rate", "Transp", "Pattern", "", "", "", ""};
constexpr const char* kStepNames[push::kEncoders] = {"NOTE", "VEL", "GATE", "PROB", "COND", "", "", "SLIDE"};  // (lot2012 atelier3) COND; (lot2012 atelier4) SLIDE
constexpr int kRowDegrees = 3;
constexpr int kKeyRows = 4;  // the keyboard under the steps (SEQ)

/// The cost of the sound, in % of a core for three voices: RACINE's circuits as
/// measured by tools/lot1512_atelier_models.cpp (303 8, LADDER 9, MS-20 20,
/// POLIVOKS 14, SEM 1.9, WASP 40, JUPITER 8, PROPHET 11, POLYSIX 4, ODYSSEY 25,
/// LPG 29, BELGRAD 20; FORMANT, HP24, BP not measured: as their neighbours),
/// ONDE with its own filters 3; the unison and 16 voices on top.
inline float costOf(const float* v) {
	static const float kModel[onde::kCircuits] = {8.f, 9.f, 20.f, 14.f, 1.9f, 40.f, 8.f, 11.f, 4.f, 25.f, 29.f, 6.f, 6.f, 5.f, 20.f, 14.f, 20.f};
	float c = 3.f;
	for (int f = 0; f < 2; f++) {
		const int t = static_cast<int>(v[onde::filtP(f, onde::FP_TYPE)]);
		if (onde::modelFilter(t))
			c += kModel[t - onde::F_MODEL];
	}
	for (int k = 0; k < onde::kOsc; k++)
		if (v[onde::oscP(k, onde::OP_LEVEL)] > 0.01f)
			c += 0.15f * (v[onde::oscP(k, onde::OP_UNISON)] - 1.f);
	return c * (v[onde::P_VOICES] > 8.5f ? 2.f : 1.f);
}

// --- (charter § 8, 10, 11) MOD, CV OUT, LIVE, the editor: the table of the settings -----------
// A ref = ONDE's param id (the MATRIX's four and AUX: their virtual id, V_SRC..V_AUX,
// the link chosen); the settings of ATELIER's own pages after them (kEdit*).
constexpr int kEditFxFam = 1000;   // FX 1: the effect of slot 1-6 (its place in core::insertWalk)
constexpr int kEditFxMix = 1010;   // FX 2/8: the mix of slot 1-6
constexpr int kEditDuck = 1016;    // (corrlis) FX 2/8: DUCK, its release
constexpr int kEditPas = 1020;     // PAS: Length, Rate, Transp, Pattern
constexpr int kEditPlus = 1030;    // +ATELIER: Style .. Rnd Len (PlusEnc)
constexpr int kEditTime = 1040;   // CURVES 5-8: the time of point 1-16 of A, then of B
constexpr int kEditOpt = 1080;    // +ATELIER 2/2: the options (atelier::Opt)
constexpr int kEditGen = 1084;    // (atgen) +ATELIER 2/4: atelier::GenKnob, then LIBERTE
constexpr int kEditKeep = 1092;   // (atgen) +ATELIER 3/4: atelier::KeepPart
constexpr int kEditFxSet = 1100;   // (atelier fx) FX 3-8: setting 1-8 of slot 1-6 (in its own units)
constexpr int kEditEnd = kEditFxSet + 8 * onde::kFxSlots;
constexpr int kEditBlend = kEditEnd;  // (1.4) +ATELIER 5/6 BLEND: atelier::BlendKnob
constexpr const char* kBlendKeys[atelier::kBlendKnobs] = {"BLEND_A", "BLEND_B", "BLEND_AMOUNT", "BLEND_LOCK", "BLEND_SHAPE", "BLEND_SPLIT", "BLEND_ROOM", "BLEND_PITCH"};
constexpr int kEditImage = kEditBlend + atelier::kBlendKnobs;  // (1.6) +ATELIER 6/6 IMAGE: atelier::ImageKnob
constexpr const char* kImageKeys[atelier::kImageKnobs] = {"IMAGE_READ", "IMAGE_LENGTH", "IMAGE_CONTRAST", "IMAGE_FLOOR", "IMAGE_EDGES", "IMAGE_TOP", "IMAGE_KEY", "IMAGE_WIDTH"};
static_assert(atelier::kImageKnobs == push::kEncoders, "an encoder each");
constexpr const char* kOptNames[atelier::kOpts] = {"A Timed", "B Timed", "Oversmp"};
constexpr const char* kOptKeys[atelier::kOpts] = {"OPT_TIMED_A", "OPT_TIMED_B", "OPT_OVERSAMPLE"};
constexpr int kGenLiberty = atelier::kGenKnobs;  // (atgen) encoder 8 of the GEN page: the Instrument's LIBERTE
static_assert(kGenLiberty == push::kEncoders - 1 && kEditGen + push::kEncoders <= kEditKeep && kEditKeep + atelier::kKeeps <= kEditFxSet, "the GEN page");
constexpr const char* kGenKeys[push::kEncoders] = {"GEN_MOD", "GEN_SPEED", "GEN_LENGTH", "GEN_BRIGHT", "GEN_DIRT", "GEN_RICH", "GEN_FX", "GEN_LIBERTE"};
constexpr const char* kKeepKeys[atelier::kKeeps] = {"KEEP_OSC", "KEEP_FILTER", "KEEP_ENV", "KEEP_MOD", "KEEP_FX"};
inline void optText(int o, int x, char* out, size_t n) {
	static const char* const kOs[3] = {"OFF", "2X", "4X"};
	if (o == atelier::OPT_OVERSAMPLE)
		std::snprintf(out, n, "%s", kOs[x < 0 ? 0 : (x > 2 ? 2 : x)]);
	else
		std::snprintf(out, n, "%s", x ? "ON" : "OFF");
}
/// (corrlis) DUCK (0) or its release (1).
inline void duckText(int k, float x, char* out, size_t n) {
	if (k == 0)
		std::snprintf(out, n, "%d %%", static_cast<int>(std::lround(x * 100.f)));
	else
		std::snprintf(out, n, "%dms", static_cast<int>(std::lround(core::duckUnderSeconds(x) * 1000.f)));
}
/// A time of a point (ONDE's seconds() of the knob), as ENV's times read.
inline void timeText(float x, char* out, size_t n) {
	const float sec = onde::Engine::seconds(onde::clamp01(x));
	if (sec < 1.f)
		std::snprintf(out, n, "%.0fms", static_cast<double>(sec * 1000.f));
	else
		std::snprintf(out, n, "%.2fs", static_cast<double>(sec));
}
/// The first word of the key of the settings of each page of ONDE: the names ATELIER's pages
/// had when the patches took them (a page moved or merged since keeps them; never changed).
constexpr const char* kKeyWords[onde::kPagesAll] = {
	"OSC1", "UNI1", "OSC2", "UNI2", "OSC3", "UNI3", "FOLD", "SUBNOIS", "FILT1", "FILT2", "ENV12", "ENV3", "VLFO12", "VLFO34", "MOD", "MATRIX",
	"MORE", "MORPH", "VLFO56", "VLFO78", "DELAY", "SMOOTH", "ENV4", "MOD2", "A1-8", "A9-16", "B1-8", "B9-16", "GENTAB", "DRIVE"};
/// (atelier6) What flat page `page` holds: 3 oscillators, 8 VLFO, or one thing.
inline int elementsOf(int page) {
	const int t = kTabs.tabOf(page);
	const int pg = t < 0 ? -1 : kOndePage[t][kTabs.subOf(page)];
	return pg == kPgOsc || pg == kPgUni ? onde::kOsc : pg == kPgVlfo ? onde::kLfosAll : 1;
}
constexpr int kElements = onde::kLfosAll;
constexpr int kEncLfo = 7;  // VLFO: encoder 8 = which one
/// What ONDE id encoder `enc` of flat page `page` turns for its element `el` (-1: none, or a page of ATELIER's own).
inline int pageOnde(int page, int enc, int el) {
	const int t = kTabs.tabOf(page), sub = kTabs.subOf(page);
	if (t < 0 || enc < 0 || enc >= push::kEncoders || el < 0 || el >= elementsOf(page))
		return -1;
	const int pg = kOndePage[t][sub];
	if (pg == kPgOsc || pg == kPgUni)
		return onde::kPageParams[2 * el + (pg == kPgUni ? 1 : 0)][enc];
	if (pg == kPgVlfo)
		return enc < onde::LF_COUNT ? onde::lfoP(el, enc) : enc == 4 ? onde::P_LFODLY + el : enc == 5 ? onde::P_LFOSMTH + el : -1;
	return pg < 0 ? -1 : pg >= kPgEnv ? onde::kEnvPageParams[pg - kPgEnv][enc] : onde::kPageParams[pg][enc];
}
/// The same for the panel's flat page `page`.
inline int panelOnde(int page, int enc) {
	const int t = kPanelTabs.tabOf(page);
	if (t < 0 || enc < 0 || enc >= push::kEncoders)
		return -1;
	const int pg = kPanelPage[t][kPanelTabs.subOf(page)];
	return pg < 0 ? -1 : pg >= kPgEnv ? onde::kEnvPageParams[pg - kPgEnv][enc] : onde::kPageParams[pg][enc];
}
/// The panel's page of what the Push shows (the editor follows it).
inline int panelPageOf(int page, int el) {
	const int t = kTabs.tabOf(page), sub = kTabs.subOf(page);
	if (t < 0)
		return 0;
	const int pg = kOndePage[t][sub];
	int want = pg;
	if (pg == kPgOsc || pg == kPgUni)
		want = 2 * el + (pg == kPgUni ? 1 : 0);
	else if (pg == kPgVlfo)
		want = el < 4 ? 12 + el / 2 : 18 + (el - 4) / 2;  // ONDE's VLFO 1 2, 3 4, 5 6, 7 8
	if (want >= 0)
		for (int s = 0; s < kPanelTabs.pages[t]; s++)
			if (kPanelPage[t][s] == want)
				return kPanelTabs.page(t, s);
	if (t == core::TAB_SOURCE)
		return kPanelTabs.page(t, kPanelTabs.pages[t] - 1);  // USER
	if (t == core::TAB_MOD)
		return kPanelTabs.page(t, sub == kSubCvIn ? kPanelCvIn : kPanelCvOut);
	return kPanelTabs.page(t, sub);
}
/// The range of id `id` (a virtual one: the param of link 1 it stands for).
inline const onde::ParamDef& defOf(int id) {
	if (id >= onde::V_SRC && id < onde::V_END)
		return onde::params()[onde::linkP(0, id - onde::V_SRC)];
	if (id == onde::V_AUX)
		return onde::params()[onde::P_LINKAUX];
	return onde::params()[id];
}
/// The key of an ONDE id, from its page of ONDE: "OSC1_3_POS" (saved in the patch).
inline const char* keyOf(int id) {
	static char keys[onde::V_AUX + 1][24];
	static bool built = [] {
		for (int pg = 0; pg < onde::kPagesAll; pg++)
			for (int e = 0; e < push::kEncoders; e++) {
				const int x = onde::kPageParams[pg][e];
				if (x < 0 || x > onde::V_AUX)
					continue;
				char name[16];
				size_t k = 0;
				for (const char* c = defOf(x).name; *c && k + 1 < sizeof(name); c++)
					if ((*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9'))
						name[k++] = *c;
					else if (*c >= 'a' && *c <= 'z')
						name[k++] = static_cast<char>(*c - 'a' + 'A');
				name[k] = 0;
				std::snprintf(keys[x], sizeof(keys[x]), "%s_%d_%s", kKeyWords[pg], e + 1, name);
			}
		std::snprintf(keys[onde::P_FVEL], sizeof(keys[onde::P_FVEL]), "DRIVE_FOLDVEL");  // (29/12) the panel's, no encoder
		return true;
	}();
	(void) built;
	return id >= 0 && id <= onde::V_AUX ? keys[id] : "";
}
/// A setting a jack, a route or LIVE may move: not a switch of the structure
/// (a table, a type, a mode, the voices: they would jump), not what the worker
/// builds (the GEN tables), not what the host keeps (TUNE, LINK, QUALITY).
inline bool modulable(int id) {
	if (id < 0 || id >= onde::P_COUNT || onde::keptParam(id))
		return false;
	if (id >= onde::P_GENT && id < onde::P_GENT + 4 * onde::kGenTables)
		return false;
	if (id < onde::P_SUBLVL && (id % onde::OP_COUNT == onde::OP_OCT || id % onde::OP_COUNT == onde::OP_SEMI))
		return true;
	return id == onde::P_SUBOCT || !onde::params()[id].stepped;
}
/// Setting `id` as a page shows it: its key, its range.
inline bool describeId(int id, core::ModTarget& m) {
	if (id < 0 || id > onde::V_AUX)
		return false;
	const onde::ParamDef& d = defOf(id);
	m.set(keyOf(id), "", d.name, id, d.lo, d.hi, d.stepped);
	return true;
}
/// FX 1/8, encoder 7 (the same page on the Push and on the panel).
inline bool fxMixAt(const core::TabSet& tabs, int page, int enc) { return tabs.tabOf(page) == core::TAB_FX && tabs.subOf(page) == 0 && enc == 6; }
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	const int id = fxMixAt(kTabs, page, enc) ? (el == 0 ? static_cast<int>(onde::P_FXMIX) : -1) : pageOnde(page, enc, el);
	return describeId(id, m) && modulable(m.ref);
}
/// The natural sources of CV OUT: the loudest voice's amplitude envelope, the
/// last key (V/oct, C4 = 0 V), a key held, the last velocity.
enum Natural { NAT_ENV, NAT_PITCH, NAT_GATE, NAT_VEL, NAT_COUNT };
inline const core::CvNatural* naturals() {
	static const core::CvNatural n[NAT_COUNT] = {
		{"@ENV", "ENV", core::CV_UNI}, {"@PITCH", "PITCH", core::CV_PITCH}, {"@GATE", "GATE", core::CV_GATE}, {"@VEL", "VEL", core::CV_UNI}};
	return n;
}
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, kElements, describeControl);
		core::modGrown(t, [](int id) { return id >= 0 && id < onde::P_COUNT && onde::isFiltType(id); }, onde::kFiltAllOld);  // (corrfiltres)
		t.setNaturals(naturals(), NAT_COUNT, true);  // the LFO: the routes' (a sine of one bar)
		return &t;
	}();
	return *table;
}
constexpr const char* kPasKeys[4] = {"PAS_LENGTH", "PAS_RATE", "PAS_TRANSP", "PAS_PATTERN"};
constexpr const char* kPlusKeys[7] = {"AT_STYLE", "AT_FAMILY", "AT_MUTAMT", "AT_HISTORY", "AT_SENDTO", "AT_RNDKEY", "AT_RNDLEN"};
/// `fx` (atelier fx): the effect of each slot, whose settings FX 3-8 show (null: none);
/// the panel builds the table again when one changes, always with eight cells a page.
/// (1.7) `sends`: how many addresses SEND has now (core::SendList).
inline void editorBuild(core::EditorTable& t, const int* fx = nullptr, int sounds = atelier::BP_FILES, int sends = onde::kSendTargets) {
	t.build(kPanelTabs, 1, [fx, sounds, sends](int page, int enc, int el, core::EditCell& c) {
		if (el != 0)
			return false;
		const int tab = kPanelTabs.tabOf(page), sub = kPanelTabs.subOf(page);
		char key[24];
		if (tab == core::TAB_FX && sub >= kSubFxSet) {  // (atelier fx) the settings of the slot's effect, in their own units
			const int k = sub - kSubFxSet;
			std::snprintf(key, sizeof(key), "FX_%d_SET_%d", k + 1, enc + 1);
			const core::InsertSpec& sp = core::insertSpec(fx ? fx[k] : static_cast<int>(core::IFX_NONE));
			if (enc >= sp.count) {
				c.t.set(key, "", "--", kEditFxSet + 8 * k + enc, 0.f, 1.f, false);
				c.kind = core::EK_TEXT;
				return true;
			}
			const core::InsertParam& q = sp.p[enc];
			c.t.set(key, "", q.name, kEditFxSet + 8 * k + enc, 0.f, q.steps > 1 ? static_cast<float>(q.steps - 1) : 1.f, q.steps > 0);
			c.def = q.def;
			return true;
		}
		if (tab == core::TAB_FX && enc < onde::kFxSlots) {
			std::snprintf(key, sizeof(key), sub == 0 ? "FX_%d_EFFECT" : "FX_%d_MIX", enc + 1);
			if (sub == 0)
				c.t.set(key, "", "Effect", kEditFxFam + enc, 0.f, static_cast<float>(core::IFX_COUNT - 1), true);
			else
				c.t.set(key, "", "Mix", kEditFxMix + enc, 0.f, 1.f, false);
			std::snprintf(c.t.name, sizeof(c.t.name), "FX %d%s", enc + 1, sub == 0 ? "" : " Mix");
			c.def = sub == 0 ? 0.f : 0.5f;  // (atelier fx) the effect: a list, a click opens it
			return true;
		}
		if (tab == core::TAB_FX && sub == kSubFxMix) {  // (corrlis) DUCK
			c.t.set(enc == 6 ? "DUCK" : "DUCKREL", "", enc == 6 ? "Duck" : "Release", kEditDuck + enc - 6, 0.f, 1.f, false);
			c.def = enc == 6 ? 0.f : core::kDuckUnderRelease;
			return true;
		}
		if (tab == core::TAB_PAS && sub == 0 && enc < 4) {
			static const float lo[4] = {1.f, 0.f, -24.f, 0.f}, hi[4] = {static_cast<float>(atelier::kSeqSteps), static_cast<float>(atelier::kRates - 1), 24.f,
			                                                              static_cast<float>(atelier::kSeqPatterns - 1)};
			static const float def[4] = {16.f, 1.f, 0.f, 0.f};
			c.t.set(kPasKeys[enc], "", kPasNames[enc], kEditPas + enc, lo[enc], hi[enc], true);
			c.def = def[enc];
			c.turned = enc != 1;
			return true;
		}
		if (tab == core::TAB_MACHINE && sub >= kSubTimes) {  // (part D) the time of each point
			const int k = (sub - kSubTimes) * push::kEncoders + enc;
			std::snprintf(key, sizeof(key), "CURVE_%c_T%d", k < onde::kCurvePts ? 'A' : 'B', k % onde::kCurvePts + 1);
			char nm[8];
			std::snprintf(nm, sizeof(nm), "T%c%d", k < onde::kCurvePts ? 'A' : 'B', k % onde::kCurvePts + 1);
			c.t.set(key, "", nm, kEditTime + k, 0.f, 1.f, false);
			c.def = atelier::kTimeDefault;
			return true;
		}
		if (tab == core::TAB_PLUS && sub == kSubOptions) {  // (parts D, E) the options
			if (enc >= atelier::kOpts)
				return false;
			c.t.set(kOptKeys[enc], "", kOptNames[enc], kEditOpt + enc, 0.f, static_cast<float>(atelier::kOptMax[enc]), true);
			c.def = 0.f;
			return true;
		}
		if (tab == core::TAB_PLUS && sub == kSubGen) {  // (atgen)
			if (enc == kGenLiberty) {
				c.t.set(kGenKeys[enc], "", "Freedom", kEditGen + enc, 0.f, 1.f, false);
				c.def = 0.f;
				return true;
			}
			c.t.set(kGenKeys[enc], "", atelier::kGenKnobNames[enc], kEditGen + enc, static_cast<float>(atelier::kGenLo[enc]),
			        static_cast<float>(atelier::kGenHi[enc]), true);
			c.def = static_cast<float>(atelier::kGenDef[enc]);
			c.turned = true;
			return true;
		}
		if (tab == core::TAB_PLUS && sub == kSubBlend) {  // (1.4)
			const bool pick = enc <= atelier::BK_B, pitch = enc == atelier::BK_PITCH;
			c.t.set(kBlendKeys[enc], "", atelier::kBlendNames[enc], kEditBlend + enc, pitch ? -24.f : 0.f, pick ? static_cast<float>(sounds - 1) : pitch ? 24.f : 1.f, pick || pitch);
			c.def = atelier::kBlendDef[enc];
			c.turned = pitch || (pick && sounds > 40);
			return true;
		}
		if (tab == core::TAB_PLUS && sub == kSubImage) {  // (1.6)
			c.t.set(kImageKeys[enc], "", atelier::kImageNames[enc], kEditImage + enc, 0.f, atelier::kImageMax[enc], atelier::imageStepped(enc));
			c.def = atelier::kImageDef[enc];
			return true;
		}
		if (tab == core::TAB_PLUS && sub == kSubKeep) {
			if (enc >= atelier::kKeeps)
				return false;
			c.t.set(kKeepKeys[enc], "", atelier::kKeepNames[enc], kEditKeep + enc, 0.f, 1.f, true);
			c.def = 0.f;
			return true;
		}
		if (tab == core::TAB_PLUS && enc < PE_COST) {
			static const float lo[7] = {0.f, 0.f, 0.05f, 0.f, 0.f, 24.f, 0.5f};
			const float hi[7] = {static_cast<float>(atelier::kStyles - 1), static_cast<float>(atelier::kFamilies - 1), 1.f, static_cast<float>(atelier::kHistory - 1),
			                            static_cast<float>(sends > 2 ? sends - 1 : 1), 96.f, 30.f};
			static const float def[7] = {static_cast<float>(onde::ST_PSY), static_cast<float>(onde::R_LEAD), 0.3f, 0.f, 0.f, 60.f, 4.f};
			c.t.set(kPlusKeys[enc], "", kPlusNames[enc], kEditPlus + enc, lo[enc], hi[enc], enc != PE_MUTAMT && enc != PE_RLEN);
			c.def = def[enc];
			c.turned = enc == PE_HISTORY || enc == PE_RKEY || (enc == PE_SEND && sends > 40);
			return true;
		}
		if (!describeId(fxMixAt(kPanelTabs, page, enc) ? static_cast<int>(onde::P_FXMIX) : panelOnde(page, enc), c.t))
			return false;
		const onde::ParamDef& d = defOf(c.t.ref);
		c.def = d.def;
		c.turned = d.stepped && d.hi - d.lo > 15.f;
		return true;
	});
	if (core::EditCell c; t.count < core::kEditCellsMax && describeId(onde::P_FVEL, c.t)) {  // (29/12) the velocity on the fold of the mix: no encoder left for it
		c.t.page = c.page = static_cast<int16_t>(kPanelTabs.page(core::TAB_FILTRE, 2));
		c.t.tab = core::TAB_FILTRE;
		c.enc = 0;
		c.element = 0;
		c.def = onde::params()[onde::P_FVEL].def;
		t.c[t.count++] = c;
	}
	t.setElement(0, "A");
	for (int k = 0; fx && k < onde::kFxSlots; k++) {
		char title[24];
		std::snprintf(title, sizeof(title), "FX %d %s", k + 1, core::insertSpec(fx[k]).name);
		t.setPage(kPanelTabs.page(core::TAB_FX, kSubFxSet + k), core::EP_CELLS, title);
	}
	t.setPage(kPanelTabs.page(core::TAB_MOD, kPanelCvIn), core::EP_CVIN, "MOD:CV IN");
	t.setPage(kPanelTabs.page(core::TAB_MOD, kPanelCvOut), core::EP_CVOUT, "MOD:CV OUT");
	t.linkMods(modTable());
}
/// The buttons of the panel's editor: the Push's gestures with no encoder.
enum PanelAction { PA_GEN, PA_MUTATE, PA_LIBERTE, PA_SEND, PA_RENDER, PA_IMAGE, PA_COUNT };
#ifdef PUSHRACK_APP
/// (app) What its page asks of the table DRAWN (EditorLink::act). A point: the wave 0-3, + 4 its harmonics, the point << 3, + 256
/// the first of a stroke, the value 0..65535 << 9. An operation: atelier::DrawOp, the wave << 4, what it takes << 8.
constexpr int kPageDrawPt = 1000, kPageDrawOp = 1001;
#endif

struct Surface {
	atelier::Atelier* at = nullptr;  // the module's
	atelier::Seq seq;
	float liberty = 0.f;
	core::XfadeBlend<onde::P_COUNT> fade;
	int retryRecall = -1;
	core::Guide guide;
	core::TabNav nav;
	int devPage = 0;
	int oscSel = 0, lfoSel = 0;  // (atelier6) the oscillator of OSC / UNI, the VLFO of VLFO
	View view = V_PLAY;
	int octave = 0;
	int drawCurve = 0, drawHalf = 0, drawHeld = 0;
	// (lot2012 atelier3) DRAW TABLE (drawCurve 2): the frame edited, the page of the
	// points, what the pads show (the surface's copy, the worker's once it has served).
	int drawFrame = 0, drawPage = 0;
	atelier::Drawn drawLocal;
	core::EncFire drawFire[3];  // VIEW, COPY >, FROM: once a touch
	int heldSrc = -1;     // a scene button held: its source
	int heldStep = -1;    // a step held (SEQ)
	int heldPad = -1;     // (atelier6) the pad that holds it
	uint64_t padDraw = 0; // (atelier6) the pads that went down on the drawing
	// (lot2012 atelier3) The locks of the step playing (ONDE params, released at the
	// next step), Fixed Length held (a lock's condition).
	int lockedNow[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
	float lockedStored[8] = {};
	float lockedVal[8] = {};  // (lot2012 atelier4) their values (played again over a publication)
	// The sound's own value under a lock that plays: what the worker published, or, when an edit
	// is still on its way there (lockedMoved), the value kept here.
	float lockedBase[8] = {};
	bool lockedMoved[8] = {};
	float baseOf(int p) const {
		for (int k = 0; k < 8; k++)
			if (lockedNow[k] == p) {
				for (const Owed& o : owed)
					if (o.p == p)
						return o.x;
				return lockedMoved[k] ? lockedBase[k] : at->shown().s.v[p];
			}
		return eng().v[p];
	}
	/// The sound's value turned: heard at once, or under the lock until its step ends.
	/// True: a lock of the step plays over it.
	void refreshLock(int k, float base) {
		const int p = lockedNow[k];
		eng().v[p] = lockedVal[k] = lockReal(p, core::stepPlay(onde::lockNorm(p, base), lockedStored[k]));
	}
	bool setBase(int p, float x) {
		for (int k = 0; k < 8; k++)
			if (lockedNow[k] == p) {
				lockedBase[k] = x;
				refreshLock(k, x);
				lockedMoved[k] = true;
				return true;
			}
		eng().v[p] = x;
		return false;
	}
	// (lot2012 atelier4) The Undo of the sequence: each gesture that edits it keeps the
	// pattern before (seqKeep) and posts A_SEQKEEP, an entry in ATELIER's Undo; when
	// the worker takes that entry back (or forward), seqUndos / seqRedos move and
	// seqUndoSync() swaps the pattern. One entry a gesture (a step held, a run of turns).
	struct SeqSnap {
		atelier::Pattern p;
		int idx = 0, rate = 1, transpose = 0;
		bool patternOnly = false;
		arp::ArpSettings arp;  // (lot2012 arp) the arpeggiator, kept as the sequence
	};
	// (lot2012 arp) The arpeggiator of the keyboard (core/ArpEngine.hpp, CANOPEE's
	// engine), PAS 2/2 ARP: on, the keys held go into it and it plays the notes.
	arp::Arp arpA;
	arp::FreeClock arpFree;  // clock stopped: its own, at Core's tempo
	uint32_t arpDice = 1;
	static constexpr int kSeqUndo = atelier::kUndo;
	std::unique_ptr<SeqSnap[]> seqUndoBuf{new SeqSnap[kSeqUndo]}, seqRedoBuf{new SeqSnap[kSeqUndo]};
	int seqUndoHead = 0, seqUndoN = 0, seqRedoN = 0;
	uint32_t seqUndoSeen = 0, seqRedoSeen = 0;
	bool seqKept = false;  // this gesture has its entry
	bool fixedHeld = false;
	bool heldUsed = false, heldWasOn = false;
	bool heldPen = false;  // the step held was empty: it got the last note played, the first key takes its place
	int stepPage = 0;
	// (atelier6) RECORD: the pads write; the pattern whose entry of Undo is this take's
	// (-1: none yet, the next note opens one), what it wrote and could not.
	bool recOn = false;
	int recKept = -1, recNotes = 0, recFull = 0;
	int dupStep = -1;  // (atelier6) Duplicate held: the step to copy
	int pen = 60;
	atelier::PenKey penKey;
	bool deleteHeld = false;
	int8_t padKey[push::kPadCount];
	// the gesture of an encoder: one Undo for a run of turns
	int runParam = -1;
	float runLeft = 0.f;
	// +ATELIER
	int style = onde::ST_PSY, family = onde::R_LEAD;
	float mutAmt = 0.3f;
	atelier::GenSet genSet;       // (atgen) the settings of GEN and KEEP, chosen before it
	bool libertyTurned = false;  // (atgen) LIBERTE turned here: the Instrument adopts it (askLiberty), as GRAINE's
	int history = 0, renderKey = 60;
	// (1.7) SEND: where it goes (kept with the patch), every address of the session (the window's thread makes the list),
	// the one its page chose, the one chosen as the window reads it.
	core::SendTo sendTo;
	core::SendList sendList;
	core::WordBox<core::SendTo> sendAsk, sendNow;
	uint32_t sendAskSeen = 0;
	int sendAt = -1;  // where it was in the list last
	int sendIndex() {
		if (core::SendTo t; !sendList.at(sendAt, t) || !t.same(sendTo))
			sendAt = sendList.find(sendTo);
		return sendAt;
	}
	void sendChoose(const core::SendTo& t) {
		sendTo = t;
		sendNow.put(t);
	}
	/// What `turns` further in the list is; `whole`: the first place of another machine.
	void sendTurn(int d, bool whole) {
		const int n = sendList.count();
		core::SendTo t;
		int i = sendList.find(sendTo);
		if (whole)
			d = d < 0 ? -1 : 1;
		for (int k = 0; k < n; k++) {
			i = (((i < 0 && d < 0 ? 0 : i) + d) % n + n) % n;
			if (!sendList.at(i, t))
				return;
			if (!whole || t.id != sendTo.id)
				break;
		}
		if (whole && d < 0) {  // backwards too: its first place, not its last
			core::SendTo b;
			while (i > 0 && sendList.at(i - 1, b) && b.id == t.id && b.way == t.way)
				t = b, i--;
		}
		if (n > 0) {
			sendChoose(t);
			guide.say("SEND TO %s", t.name);
		}
	}
	/// SEND: to the address chosen. Its machine is no longer there: said, and nothing goes anywhere else.
	void sendPress() {
		core::SendTo t;
		if (sendList.at(sendIndex(), t)) {
			if (t.gone) {
				guide.say("%.26s IS GONE", sendTo.name);
				return;
			}
			sendChoose(t);  // its name of now
		}
		post(atelier::A_SEND, renderKey, renderLen, 0, 0, false, 0, &sendTo);
	}
	float renderLen = 4.f;
	uint32_t dice = 0x9E3779B9u;
	uint32_t saidSeen = 0;
	// (charter § 8, 10, 11) MOD 1-4, CV OUT 1-2 and the routes (core/ModIn.hpp),
	// LIVE (core/Live.hpp), the panel's editor (core/Editor.hpp). Not in ATELIER's
	// Undo (the sound's, the worker's): the player's cabling, as the duck.
	core::ModIn mod;
	core::ModLfo routeLfo;  // the routes' LFO: a sine of one bar at Core's tempo
	core::CvFrame cvFrame;
	float cvOut[core::kCvOuts] = {};
	core::Live liveSet;
	core::EditorLink editor;
	int editGesture = -1;  // the editor's gesture going on (one Undo for a drag)
	// The settings the jacks and the routes move, as they were before each sample.
	int modRef[core::kModIns + core::kModRoutes] = {};
	float modBase[core::kModIns + core::kModRoutes] = {};
	int modN = 0;
	// (lot2012 atelier3) SOURCE USER: the slot chosen, the file the encoder points at
	// (loaded when it stops), what the worker named last.
	int userSlot = 0;
	int userAt = -1;       // -1: not turned since the slot was chosen
	float userWait = 0.f;  // seconds before the file turned is loaded
	bool userTurned = false;
	float userShowLeft = 0.f;
	uint32_t fileSeen = 0;
	char fileShown[40] = {};
	core::EncFire userFire[2];  // RND, CLEAR: once a touch
	// (1.4) BLEND: the sound the encoder went to last (-1: the worker's), what it named last.
	int blendAt[2] = {-1, -1};
	float blendLeft = 0.f;
	uint32_t blendTitleSeen = 0;
	bool blendUp = false;
	/// (1.6) The panel shows the row of BLEND (its picture, its files): written by the panel.
	std::atomic<bool> blendRow{false};
#ifdef PUSHRACK_APP
	std::atomic<bool> pageImage{false};  // (app) the page of the machine shows IMAGE
#endif

	Surface() {
		for (int8_t& k : padKey)
			k = -1;
		modTable();  // the table, built here (not on the audio thread)
		keyOf(0);
#ifdef PUSHRACK_APP
		editor.steps.open(kAppLines, 1, kAppWords, AW_COUNT);
#endif
	}
	onde::Engine& eng() const { return *at->eng; }
	uint32_t nextSeed() {
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		return dice;
	}

	// --- pages ---------------------------------------------------------------------------------
	int tab() const { return kTabs.tabOf(devPage); }
	int sub() const { return kTabs.subOf(devPage); }
	/// ONDE's page up (-1: none, a page of ATELIER's own, VLFO, or an envelope's).
	int ondePage() const {
		const int t = tab();
		if (t < 0)
			return -1;
		const int pg = kOndePage[t][sub()];
		return pg == kPgOsc ? 2 * oscSel : pg == kPgUni ? 2 * oscSel + 1 : pg < 0 || pg >= kPgEnv ? -1 : pg;
	}
	// --- (atelier6) OSC, UNI, VLFO: which one ------------------------------------------------
	bool vlfoPage() const { return tab() == core::TAB_MOD && sub() == kSubVlfo; }
	int element() const {
		const int n = elementsOf(devPage);
		return n == onde::kOsc ? oscSel : n > 1 ? lfoSel : 0;
	}
	/// "OSC 2", "UNI 2", "VLFO 5".
	void elementName(char* out, size_t n) const {
		std::snprintf(out, n, "%s %d", vlfoPage() ? "VLFO" : sub() == kSubUni ? "UNI" : "OSC", element() + 1);
	}
	/// In / Out (round). False: this page has one thing.
	bool elementStep(int d) {
		const int n = elementsOf(devPage);
		if (n <= 1)
			return false;
		int& sel = n == onde::kOsc ? oscSel : lfoSel;
		sel = (sel + d + n) % n;
		runLeft = 0.f;
		char nm[12], v[24];
		elementName(nm, sizeof(nm));
		eng().valueText(pageOnde(devPage, vlfoPage() ? 0 : sub() == kSubUni ? 0 : 1, sel), v, sizeof(v));
		guide.say("%s: %s", nm, v);  // its shape, its table, its detune
		return true;
	}
	void devicePage(int q) {
		liveDevice(q);
		if (q == 0xFF || q == 0xFE)
			q = nav.next(kTabs, q == 0xFE);
		else if (q == 0xFD)
			q = kTabs.page(core::TAB_FX, nav.sub[core::TAB_FX]);
		nav.show(kTabs, q);
		if (userTurned && nav.shown != devPage)
			userLoad();
		devPage = nav.shown;
		if (userPage())  // (lot2012 atelier3) the folder read again, as RACINE's TABLE page
			post(atelier::A_USERSCAN);
	}
	// --- (lot2012 atelier3) SOURCE USER: the files of USER 1-8 ------------------------------
	bool userPage() const { return tab() == core::TAB_SOURCE && sub() == kSubUser; }
	/// The file turned to, into the slot (the encoder stopped, or left).
	void userLoad() {
		if (!userTurned)
			return;
		userTurned = false;
		post(atelier::A_USERFILE, userAt, 0.f, static_cast<uint8_t>(userSlot));
	}
	/// Encoders 1 SLOT, 2 FILE (the sorted list of the folder, then the plugin's
	/// twelve; the name on the screen, loaded when the encoder stops), 3 RND (a
	/// file drawn at random), 4 CLEAR, 7 OSC 1's table.
	void turnUser(int i, int delta, bool fine) {
		const int d = delta > 0 ? 1 : -1;
		switch (i) {
			case 0:
				userLoad();
				userSlot = machine::nudgeStepped(userSlot, d, 0, onde::kUserSlots - 1);
				userAt = -1;
				break;
			case 1: {
				const int n = at->filesCount.load(std::memory_order_acquire);
				if (userAt < 0) {
					userAt = at->userIdx[userSlot].load(std::memory_order_relaxed);
					if (userAt < 0)
						userAt = d > 0 ? -1 : (n > 0 ? n : 0);
				}
				userAt += fine ? d : delta;
				userAt = userAt < 0 ? 0 : (n > 0 && userAt >= n ? n - 1 : userAt);
				post(atelier::A_USERPEEK, userAt);
				userTurned = true;
				userWait = 0.4f;
				userShowLeft = 2.f;
				break;
			}
			case 2:
				if (userFire[0].turn(delta)) {
					userTurned = false;
					userAt = -1;
					userShowLeft = 2.f;
					post(atelier::A_USERFILE, 0, 0.f, static_cast<uint8_t>(userSlot), 1, false, nextSeed());
				}
				break;
			case 3:
				if (userFire[1].turn(delta)) {
					userTurned = false;
					userAt = -1;
					post(atelier::A_USERCLEAR, 0, 0.f, static_cast<uint8_t>(userSlot));
				}
				break;
			case 6: turnOnde(onde::oscP(0, onde::OP_TABLE), delta, fine); break;
			default: break;
		}
	}
	void userColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		const neurotable::Table* t = at->shelf->raw(userSlot);
		const bool named = t && t->name[0];
		const bool show = userShowLeft > 0.f && fileShown[0];
		const char* nm = show ? fileShown : named ? t->name : "";
		switch (i) {
			case 0:
				std::snprintf(name, ns, "Slot");
				std::snprintf(value, vs, "USER %d", userSlot + 1);
				break;
			case 1:
				std::snprintf(name, ns, "File");
				if (userTurned)
					std::snprintf(value, vs, "turn...");
				else if (at->shelf->loading[userSlot].load(std::memory_order_relaxed))
					std::snprintf(value, vs, "...");
				else
					std::snprintf(value, vs, "%s", !named ? "empty" : t->frames > 0 ? "loaded" : "MISSING");
				break;
			case 2:
				std::snprintf(name, ns, "RND");
				std::snprintf(value, vs, "turn");
				break;
			case 3:
				std::snprintf(name, ns, "Clear");
				std::snprintf(value, vs, "%s", named ? "turn" : "--");
				break;
			case 4:
			case 5: {  // the file's name on two columns
				const size_t at0 = i == 4 ? 0 : 8;
				if (i == 4)
					std::snprintf(name, ns, "%s", show ? "Turned" : "Name");
				if (std::strlen(nm) > at0)
					std::snprintf(value, vs, "%.8s", nm + at0);
				else if (i == 4)
					std::snprintf(value, vs, "--");
				break;
			}
			case 6:
				std::snprintf(name, ns, "Osc1 Tb");
				valueOf(onde::oscP(0, onde::OP_TABLE), value, vs);
				break;
			case 7: {
				const int n = at->filesCount.load(std::memory_order_acquire);
				std::snprintf(name, ns, "Files");
				if (n >= 0)
					std::snprintf(value, vs, "%d WAV", n);
				else
					std::snprintf(value, vs, "--");
				break;
			}
			default: break;
		}
	}
	/// The ONDE param id (virtual ids of the MATRIX included) on encoder `i`, -1 = none.
	int ondeId(int i) const {
		if (devPage > 0)
			return pageOnde(devPage, i, element());
		return onde::kFirst[i];
	}

	// --- keys ------------------------------------------------------------------------------------
	int keyAt(const Context& c, int row, int col) const {
		const int k = 48 + theory::degreePitch(*c.scale, c.root, col + kRowDegrees * row, octave);
		return k < 0 ? 0 : (k > 127 ? 127 : k);
	}
	bool keyboardPad(int row) const { return view == V_PLAY || (view == V_SEQ && row < kKeyRows); }

	// --- gestures ----------------------------------------------------------------------------------
	void post(uint8_t kind, int p = 0, float x = 0.f, uint8_t a = 0, uint8_t b = 0, bool first = false, uint32_t seed = 0, const core::SendTo* to = nullptr) {
		atelier::Ask q;
		q.kind = kind;
		q.p = p;
		q.x = x;
		q.a = a;
		q.b = b;
		q.first = first ? 1 : 0;
		q.seed = seed;
		q.set = genSet;
		q.law = static_cast<uint8_t>(lawNow());
		if (to)
			q.to = *to;
		if (!at->post(q))
			guide.say("ATELIER: busy, again");
		else if (first || (kind != atelier::A_EDIT && kind != atelier::A_LINK && kind != atelier::A_USERSCAN && kind != atelier::A_USERPEEK && kind != atelier::A_UNDO
		                   && kind != atelier::A_REDO && kind != atelier::A_RENDER && kind != atelier::A_SEND && kind != atelier::A_FXMIX && kind != atelier::A_FXTURN
		                   && kind != atelier::A_FXSET && kind != atelier::A_DRAWN && kind != atelier::A_DRAWPT && kind != atelier::A_EXTRA
		                   && kind != atelier::A_BLEND && kind != atelier::A_IMAGE))
			stamp++;
	}
	uint32_t stamp = 0;  // (corrmod) entries of Undo asked so far (Instrument::undoStamp)
	uint32_t undoMoves = 0;  // (corrjeu, 24/12) one more an Undo or a redo that did something, as core::UndoStack's serial
	// (corrmod) A setting moved by a rack macro, the XL, a lane: heard at once, given to the
	// worker 20 times a second at most (its queue), without an entry of Undo.
	struct Owed { int p = -1; float x = 0.f; };
	Owed owed[24];
	float owedLeft = 0.f;
	/// The entry of the table under encoder `enc` now, -1 = none.
	int modRefAt(int enc) const {
		if (enc < 0 || enc >= push::kEncoders || cvPage() || userPage() || blendPage() || imagePage() || heldSrc >= 0 || (view == V_SEQ && heldStep >= 0) || (vlfoPage() && enc == kEncLfo)
		    || (devPage == 0 && drawTable()))
			return -1;
		if (devPage == 0) {
			const int id = liveParam(enc);
			return id >= 0 ? id : static_cast<int>(onde::kFirst[enc]);
		}
		if (fxMixAt(kTabs, devPage, enc))
			return onde::P_FXMIX;
		return pageOnde(devPage, enc, element());
	}
	bool refGet(int ref, float& v) const {
		const int p = eng().pageParam(ref);
		if (p < 0 || p >= onde::P_COUNT)
			return false;
		v = baseOf(p);
		return true;
	}
	void refSet(int ref, float x) {
		const int p = eng().pageParam(ref);
		if (p < 0 || p >= onde::P_COUNT)
			return;
		const onde::ParamDef& d = onde::params()[p];
		x = onde::clampf(d.stepped ? std::round(x) : x, d.lo, d.hi);
		if (x == baseOf(p))
			return;
		setBase(p, x);
		for (Owed& o : owed)
			if (o.p == p || o.p < 0) {
				o.p = p;
				o.x = x;
				return;
			}
		post(atelier::A_EDIT, p, x);  // more than its places at once
	}
	void owedStep(float dt) {
		if ((owedLeft -= dt) > 0.f || owed[0].p < 0)
			return;
		owedLeft = 0.05f;
		for (Owed& o : owed)
			if (o.p >= 0) {
				post(atelier::A_EDIT, o.p, o.x);
				o.p = -1;
			}
	}
	/// After Atelier::take(): what the worker does not have yet stays heard.
	void owedAgain() {
		for (bool& m : lockedMoved)
			m = false;  // the publication has the edits posted
		for (const Owed& o : owed)
			if (o.p >= 0)
				eng().v[o.p] = o.x;
	}
	uint32_t histGestures = 0, histLost = 0;
	/// After Atelier::take(): the history stands on the gesture just made, and goes back
	/// with its entry when the oldest one drops.
	void historyFollow() {
		const atelier::Atelier::Pub& sh = at->shown();
		if (sh.histLost != histLost) {
			history = std::max(0, history - static_cast<int>(sh.histLost - histLost));
			histLost = sh.histLost;
		}
		if (sh.histGestures != histGestures) {
			histGestures = sh.histGestures;
			history = std::max(0, sh.hist - 1);
		}
	}
	bool firstOfRun(int key) {
		const bool first = key != runParam || runLeft <= 0.f;
		runParam = key;
		runLeft = 1.f;
		return first;
	}
	/// (atgen) Delete + GEN (lower row): the sound from nothing, to be made by hand.
	/// The locks of the pattern that plays go with the sound (its notes, VEL, GATE, PROB, COND,
	/// SLIDE, TIE stay), in the same entry of Undo; no note held is touched.
	int modsOn() const {
		int n = 0;
		for (int i = 0; i < core::kModIns; i++)
			n += mod.a.target[i] >= 0 && mod.a.amount[i] != 0.f;
		for (int r = 0; r < core::kModRoutes; r++)
			n += mod.routeActive(r);
		return n;
	}
	void initPress(bool whole = false) {
		if (retryRecall >= 0) {
			guide.say("ATELIER: busy, again");
			return;
		}
		atelier::Pattern& p = seq.now();
		bool locks = whole;
		for (const atelier::SeqStep& s : p.s)
			locks = locks || s.locks.count() > 0;
		atelier::Ask a;
		a.kind = atelier::A_INIT;
		a.first = locks;
		a.p = modsOn();
		if (!at->post(a)) {
			guide.say("ATELIER: busy, again");
			return;
		}
		stamp++;
		guide.say("INIT...");
		runLeft = 0.f;
		if (!locks)
			return;
		seqKeepAt(seq.cur, true);
		applyLocks(nullptr);
		if (whole) {
			p = atelier::Pattern();
#ifdef PUSHRACK_APP
			appRest = false;
#endif
		}
		for (atelier::SeqStep& s : p.s)
			s.locks.clear();
	}
	/// (atgen) A GEN of the sound with everything chosen before it.
	void postGen(uint32_t sd) {
		post(atelier::A_GEN, 0, core::libertyDose(liberty, style == atelier::AS_FREE), static_cast<uint8_t>(style), static_cast<uint8_t>(family), false, sd);
	}
	void genPress() {
		const uint32_t sd = nextSeed();
		postGen(sd);
		genFeedback(sd);
	}
	void genFeedback(uint32_t sd) {
		if (arpA.pat & arp::kPatDice)  // (lot2012 atelier5) a motif the dice drew: GEN draws it again (as CANOPEE's)
			arpA.pat = arp::patDraw(sd ^ 0xA2F1u);
		guide.say("GEN %s %s...", atelier::kFamilyNames[family], atelier::kStyleNames[style]);
	}
	void mutatePress() { post(atelier::A_MUTATE, 0, mutAmt, 0, 0, false, nextSeed()); }
	void anchorPress() { post(atelier::A_ANCHOR); }
	void reloadScene(int p) { post(atelier::A_ANCHOR, 0, 0.f, static_cast<uint8_t>(p + 1)); }  // (corrlis)
	void libertePress() {
		post(atelier::A_LIBERTE, 0, 0.f, 0, 0, false, nextSeed());
		guide.say("FREEDOM...");
	}
	/// A param of ONDE turned: heard at once, kept by the worker (its Undo, its history).
	void editParam(int p, float x) {
		const onde::ParamDef& d = onde::params()[p];
		x = onde::clampf(x, d.lo, d.hi);
		if (d.stepped)
			x = std::round(x);
		const float was = baseOf(p);
		x = onde::shapesTurn(eng().v, p, was, x);  // (lot2012 onde) ANALOG's Pos stops on its shapes
		if (x == was)
			return;  // at its end: no empty entry of Undo
		const bool first = firstOfRun(p);
		if (setBase(p, x)) {  // the display shows the lock: the sound's own value, said
			char b[24];
			eng().textOf(p, x, b, sizeof(b));
			guide.say("%s: %s (a lock plays)", d.name, b);
		}
		post(atelier::A_EDIT, p, x, 0, 0, first);
	}
	/// LEARN (LIVE, a MOD jack, a route of MOD held): the setting turned becomes the
	/// target; its value does not move. True: the turn was taken.
	bool learnHook(int id, bool live) {
		if (live && liveSet.learning >= 0 && liveLearn(id))
			return true;
		const core::ModTable& t = modTable();
		if (mod.learning < 0 || !mod.learnWants(t, id))
			return false;
		mod.learnTurn(t, id);
		char msg[64];
		mod.assignedText(mod.lastLearned, t, msg, sizeof(msg));
		guide.say("%.34s", msg);
		return true;
	}
	void sayJump(int p, const atelier::Jump& j) {
		char b[24];
		eng().textOf(p, static_cast<float>(j.to), b, sizeof(b));
		guide.say("%s > %s: %s", onde::params()[p].name, j.group, b);
	}
	onde::UnlinkTurn unlink;
	void turnOnde(int id, int delta, bool fine, bool liveLearnOk = true) {
		if (learnHook(id, liveLearnOk))
			return;
		onde::Engine& e = eng();
		const int p = e.pageParam(id);
		if (p < 0 || p >= onde::P_COUNT)
			return;
		const int pg = ondePage();
		if (deleteHeld && (pg < 0 || onde::kPageParams[pg][0] != onde::V_SRC)) {  // (atgen) the links onto it go, it stays
			const int n = onde::deleteLinksTo(e.v, p);
			if (n) {
				post(atelier::A_UNLINKTO, p, 0.f, 0, 0, true);
				runLeft = 0.f;
			}
			char msg[40];
			if (unlink.text(p, onde::params()[p].name, n, msg, sizeof(msg)))
				guide.say("%s", msg);
			return;
		}
		if (heldSrc >= 0) {  // a source held: the link from it to that setting
			if (onde::destOf(p) <= 0) {
				guide.say("no link to this one");
				return;
			}
			const float amt = static_cast<float>(delta) * (fine ? 0.0025f : 0.01f);
			const bool first = firstOfRun(1000 + p);
			const int k = e.linkTurn(heldSrc, p, amt);
			char msg[40];
			if (k < 0)
				std::snprintf(msg, sizeof(msg), "the 16 links are taken");
			else
				e.linkText(k, msg, sizeof(msg));
			guide.say("%s", msg);
			post(atelier::A_LINK, p, amt, static_cast<uint8_t>(heldSrc & 255), static_cast<uint8_t>(heldSrc >> 8), first);
			return;
		}
		const onde::ParamDef& d = onde::params()[p];
		float x = baseOf(p);
		{  // (atelier6, familles) a long list: in its family, Shift = the next one, and its name
			const atelier::Jump j = atelier::jumpOf(p, static_cast<int>(std::lround(x)), delta, fine);
			if (j.to >= 0) {
				editParam(p, static_cast<float>(j.to));
				sayJump(p, j);
				return;
			}
		}
		if (id == onde::V_SRC || id == onde::V_AUX)
			x = static_cast<float>(onde::sourceStep(static_cast<int>(std::lround(x)), delta, fine));
		else if (d.stepped)
			x = std::round(x) + (delta > 0 ? 1.f : -1.f);
		else
			x += (d.hi - d.lo) * 0.01f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		editParam(p, x);
	}
	/// (inserts6) MATRIX, Delete + encoder 1-4: the link shown deleted (one Undo a gesture:
	/// the turns after the first find it empty). True: taken.
	bool matrixDelete(int i) {
		const int pg = ondePage();
		if (!deleteHeld || i > 3 || pg < 0 || onde::kPageParams[pg][0] != onde::V_SRC)
			return false;
		const int k = eng().iv(onde::P_LINK);
		if (const int n = onde::deleteLink(eng().v, k)) {
			post(atelier::A_UNLINK, 0, 0.f, static_cast<uint8_t>(k), 0, true);
			runLeft = 0.f;
			char msg[40];
			onde::deletedText(k, n, msg, sizeof(msg));
			guide.say("%s", msg);
		}
		return true;
	}
	void turnFx(int i, int delta, bool fine) {
		const onde::FxState& fx = at->shown().s.fx;
		if (sub() >= kSubFxSet) {  // (atelier fx) the settings of one effect
			const int k = sub() - kSubFxSet;
			if (core::insertSlotOf(fx.slot[k], 1, i) != core::kInsertNothing)
				post(atelier::A_FXTURN, delta, fine ? 1.f : 0.f, static_cast<uint8_t>(k), static_cast<uint8_t>(i), firstOfRun(2100 + 8 * k + i));
			return;
		}
		if (i < onde::kFxSlots) {
			const core::InsertState& sl = fx.slot[i];
			if (sub() == kSubFxMix) {
				if (sl.fx == core::IFX_NONE)
					return;
				post(atelier::A_FXMIX, 0, onde::clampf(sl.mix + 0.02f * static_cast<float>(delta), 0.f, 1.f), static_cast<uint8_t>(i), 0, firstOfRun(2000 + i));
				return;
			}
			// (atelier fx) before: a family, an effect of it drawn; a family the dice
			// leaves out whole (SCREAM) held the encoder there, "none" out of reach.
			const bool first = firstOfRun(2010 + i);
			if (deleteHeld)
				post(atelier::A_FXPICK, core::IFX_NONE, 0.f, static_cast<uint8_t>(i), 0, first);
			else
				post(atelier::A_FXSTEP, delta > 0 ? 1 : -1, 0.f, static_cast<uint8_t>(i), fine ? 1 : 0, first);
			return;
		}
		if (i == 6 && sub() == 0)
			turnOnde(onde::P_FXMIX, delta, fine);
		else if (sub() == kSubFxMix)  // (corrlis) DUCK, its release
			turnExtra(atelier::kExtraDuck + i - onde::kFxSlots, delta, fine);
	}
	void turnPas(int i, int delta) {
		atelier::Pattern& pt = seq.now();
		const int d = delta > 0 ? 1 : -1;
		if (i <= 2) {
			const int was = i == 0 ? pt.len : i == 1 ? seq.rate : seq.transpose;
			const int to = i == 0   ? machine::nudgeStepped(pt.len, d, 1, atelier::kSeqSteps)
			               : i == 1 ? machine::nudgeStepped(seq.rate, d, 0, atelier::kRates - 1)
			                        : machine::nudgeStepped(seq.transpose, d, -24, 24);
			if (to == was)
				return;  // at its end: no empty entry of Undo
			if (firstOfRun(4200 + i))  // (lot2012 atelier4) LEN, RATE, TRANSPOSE: one Undo a run of turns
				seqKeep();
		}
		switch (i) {
			case 0:
				pt.len = machine::nudgeStepped(pt.len, d, 1, atelier::kSeqSteps);
				handLen[seq.cur] = static_cast<uint8_t>(pt.len);
				break;
			case 1:
				seq.rate = machine::nudgeStepped(seq.rate, d, 0, atelier::kRates - 1);
				break;
			case 2:
				seq.transpose = machine::nudgeStepped(seq.transpose, d, -24, 24);
				break;
			case 3: {
				const int p = machine::nudgeStepped(seq.queued >= 0 ? seq.queued : seq.cur, d, 0, atelier::kSeqPatterns - 1);
				askPattern(p, true);
				break;
			}
			default:
				break;
		}
	}
	void turnPlus(int i, int delta, bool fine) {
		const int d = delta > 0 ? 1 : -1;
		switch (i) {
			case PE_STYLE:  // (familles)
				style = core::families::styleTurn(atelier::kStyleNames, style, d, fine);
				guide.say("STYLE %s: %s", core::families::styleFamily(atelier::kStyleNames[style]), atelier::kStyleNames[style]);
				break;
			case PE_FAMILY:  // (lot8) Shift: the group after
				family = atelier::familyTurn(family, d, fine);
				guide.say("FAMILY %s: %s", atelier::kGroupNames[atelier::groupOf(family)], atelier::kFamilyNames[family]);
				break;
			case PE_MUTAMT: mutAmt = onde::clampf(mutAmt + 0.05f * static_cast<float>(d), 0.05f, 1.f); break;
			case PE_HISTORY: {
				const int n = at->shown().hist;
				if (n <= 0)
					return;
				history = machine::nudgeStepped(history, d, 0, n - 1);
				post(atelier::A_REPLAY, history, 0.f, 0, 0, firstOfRun(kNoteRun + 1000));  // one Undo a run of turns
				break;
			}
			case PE_SEND: sendTurn(d, fine); break;  // (1.7) Shift: the next machine
			case PE_RKEY: renderKey = machine::nudgeStepped(renderKey, d * (fine ? 1 : 12), 24, 96); break;
			case PE_RLEN: renderLen = onde::clampf(renderLen + 0.5f * static_cast<float>(d), 0.5f, 30.f); break;
			default: break;
		}
	}
	// --- (atgen) +ATELIER GEN and KEEP: chosen before GEN, heard at the next one -------------
	bool genPage() const { return tab() == core::TAB_PLUS && sub() == kSubGen; }
	// --- (1.4) +ATELIER BLEND: A and B, how they melt; the pads of rows 8 and 7 hear and give ----
	bool blendPage() const { return tab() == core::TAB_PLUS && sub() == kSubBlend; }
	void turnBlend(int i, int delta, bool fine) {
		const atelier::Blender& b = at->blend;
		if (i <= atelier::BK_B) {  // Shift: ten sounds at a time
			if (blendAt[i] < 0) blendAt[i] = static_cast<int>(b.shown[i].load());
			blendAt[i] = std::max(0, std::min(b.count.load() - 1, blendAt[i] + delta * (fine ? 10 : 1)));
			blendLeft = 1.f;
			post(atelier::A_BLEND, blendAt[i], 0.f, atelier::BO_PICK, static_cast<uint8_t>(i));
			return;
		}
		const float x = b.shown[i].load();
		blendKnob(i, i == atelier::BK_PITCH ? x + static_cast<float>(delta * (fine ? 12 : 1)) : x + (fine ? 0.002f : 0.02f) * static_cast<float>(delta));
	}
	void blendKnob(int i, float x) {
		x = i == atelier::BK_PITCH ? onde::clampf(x, -24.f, 24.f) : onde::clamp01(x);
		at->blend.shown[i] = x;  // the next click starts from there
		post(atelier::A_BLEND, 0, x, atelier::BO_KNOB, static_cast<uint8_t>(i));
	}
	void blendColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		const atelier::Blender& b = at->blend;
		std::snprintf(name, ns, "%s", atelier::kBlendNames[i]);
		if (i <= atelier::BK_B) std::snprintf(value, vs, "%.8s", b.title[i]);
		else if (i == atelier::BK_LOCK && b.ready.load() && !b.locks.load()) std::snprintf(value, vs, "no pitch");
		else atelier::blendText(i, b.shown[i].load(), value, vs);
	}
	/// The pads of the page. Row 8: hear A, B, the blend; the blend as a WAV; the next sound of the rack into A, into B;
	/// A and B swapped; another dose. Row 7: the blend as a wavetable in USER 1-8 (Shift: the whole sound with it).
	bool blendPad(int row, int col, bool shift) {
		atelier::Blender& b = at->blend;
		if (row == push::kPadRows - 2) {
			post(atelier::A_BLEND, 0, 0.f, shift ? atelier::BO_SOUND : atelier::BO_TABLE, static_cast<uint8_t>(col), true);
			return true;
		}
		if (row != push::kPadRows - 1) return false;
		switch (col) {
			case 0: case 1: case 2: b.hear(col); break;
			case 3: post(atelier::A_BLEND, 0, 0.f, atelier::BO_WAV); break;
			case 4: case 5:
				b.arm(col - 4);
				guide.say(b.wants() ? "TAKE %c: play the sound, anywhere" : "TAKE %c: given up", 'A' + col - 4);
				break;
			case 6: post(atelier::A_BLEND, 0, 0.f, atelier::BO_SWAP); break;
			default: post(atelier::A_BLEND, 0, 0.f, atelier::BO_DICE, 0, false, nextSeed()); break;
		}
		return true;
	}
	void blendPads(core::Canvas& cv) const {
		const atelier::Blender& b = at->blend;
		const bool wait = b.busy.load() || !b.ready.load();
		for (int col = 0; col < push::kPadCols; col++) {
			PushColor c = col == 0 ? PushColor::Amber : col == 1 ? PushColor::Cyan : col == 2 ? PushColor::White : col == 3 ? PushColor::Green : col < 6 ? PushColor::Red : kHue;
			if (col < 4 && wait) c = push::dark(c);
			if ((col == 4 || col == 5) && !(b.wants() && b.takeFor == col - 4)) c = push::dark(c);
			cv.setPad(push::kPadRows - 1, col, c);
			cv.setPad(push::kPadRows - 2, col, at->shown().s.user[col] ? PushColor::Green : push::dark(PushColor::Green));
		}
	}
	// --- (1.6) +ATELIER IMAGE: how the picture is read; the pads of row 8 play and change it, row 7 gives it ----
	bool imagePage() const { return tab() == core::TAB_PLUS && sub() == kSubImage; }
	void turnImage(int i, int delta, bool fine) {
		atelier::Imager& m = at->image;
		m.set(i, m.knob[i].load() + (atelier::imageStepped(i) ? static_cast<float>(delta) : (fine ? 0.002f : 0.02f) * static_cast<float>(delta)));
	}
	void imageColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		std::snprintf(name, ns, "%s", atelier::kImageNames[i]);
		atelier::imageText(i, at->image.knob[i].load(), at->image.scan(), value, vs);
	}
	/// Row 8: heard (again: silence), over and over, GEN, MUTATE, Undo, Redo, black, a WAV. Row 7: a wavetable in USER 1-8
	/// (Shift: ATELIER's whole sound with it).
	bool imagePad(int row, int col, bool shift) {
		atelier::Imager& m = at->image;
		if (row == push::kPadRows - 2) {
			post(atelier::A_IMAGE, 0, 0.f, shift ? atelier::IO_SOUND : atelier::IO_TABLE, static_cast<uint8_t>(col), true);
			return true;
		}
		if (row != push::kPadRows - 1) return false;
		switch (col) {
			case 0: m.press(); break;
			case 1: m.loop = !m.loop.load(); break;
			case 2: post(atelier::A_IMAGE, 0, 0.f, atelier::IO_GEN, 0, false, nextSeed()); break;
			case 3: post(atelier::A_IMAGE, 0, 0.f, atelier::IO_MUTATE, 0, false, nextSeed()); break;
			case 4: post(atelier::A_IMAGE, 0, 0.f, atelier::IO_UNDO); break;
			case 5: post(atelier::A_IMAGE, 0, 0.f, atelier::IO_REDO); break;
			case 6: post(atelier::A_IMAGE, 0, 0.f, atelier::IO_CLEAR); break;
			default: post(atelier::A_IMAGE, 0, 0.f, atelier::IO_WAV); break;
		}
		return true;
	}
	void imagePads(core::Canvas& cv) const {
		const atelier::Imager& m = at->image;
		const bool none = m.blank.load();
		static const PushColor kRow[push::kPadCols] = {PushColor::White, PushColor::Cyan, kHue, kHue, PushColor::Amber, PushColor::Amber, PushColor::Red, PushColor::Green};
		for (int col = 0; col < push::kPadCols; col++) {
			const bool lit = col == 0 ? m.playing.load() : col == 1 ? m.loop.load() : col == 2 ? true : col < 6 ? !none : false;
			cv.setPad(push::kPadRows - 1, col, lit ? kRow[col] : push::dark(kRow[col]));
			cv.setPad(push::kPadRows - 2, col, at->shown().s.user[col] ? PushColor::Green : push::dark(PushColor::Green));
		}
	}
	bool keepPage() const { return tab() == core::TAB_PLUS && sub() == kSubKeep; }
	void libertyHere(float x) {
		liberty = onde::clamp01(x);
		libertyTurned = true;
	}
	void turnGen(int i, int delta, bool fine) {
		if (i == kGenLiberty)
			libertyHere(liberty + 0.01f * static_cast<float>(delta));
		else
			genSet.turn(i, delta, fine);
	}
	void turnKeep(int i, int delta) {
		if (i >= atelier::kKeeps)
			return;
		genSet.setKeep(i, delta > 0);
		guide.say("KEEP %s: %s", atelier::kKeepNames[i], genSet.keeps(i) ? "stays through GEN" : "off");
	}
	void genColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		if (i != kGenLiberty) {
			std::snprintf(name, ns, "%s", atelier::kGenKnobNames[i]);
			atelier::genKnobText(i, genSet.k[i], value, vs);
			return;
		}
		std::snprintf(name, ns, "Freedom");
		const int hand = core::libertyPercent(liberty), played = core::libertyPercent(core::libertyDose(liberty, style == atelier::AS_FREE));
		if (played != hand)
			std::snprintf(value, vs, "%d>%d%%", hand, played);  // FREE plays at least 50 %
		else
			std::snprintf(value, vs, "%d %%", hand);
	}
	/// (parts D, E) A time of a point or an option: heard at once, kept by the worker.
	void setExtra(int k, float x, bool first) {
		at->extraNow(k, x);
		const float now = k < atelier::kExtraTimes ? at->ctNow[k / onde::kCurvePts][k % onde::kCurvePts]
		                  : k >= atelier::kExtraDuck ? at->duckNow[k - atelier::kExtraDuck]
		                                            : static_cast<float>(at->optNow[k - atelier::kExtraTimes]);
		post(atelier::A_EXTRA, k, now, 0, 0, first);
	}
	void turnExtra(int k, int delta, bool fine) {
		const bool first = firstOfRun(4000 + k);
		if (k < atelier::kExtraTimes) {
			const float x = at->ctNow[k / onde::kCurvePts][k % onde::kCurvePts];
			setExtra(k, x + static_cast<float>(delta) * (fine ? 0.002f : 0.01f), first);
			return;
		}
		if (k >= atelier::kExtraDuck) {  // (corrlis)
			const float x = at->duckNow[k - atelier::kExtraDuck];
			setExtra(k, deleteHeld ? (k == atelier::kExtraDuck ? 0.f : core::kDuckUnderRelease) : x + static_cast<float>(delta) * (fine ? 0.001f : 0.01f), first);
			return;
		}
		const int o = k - atelier::kExtraTimes;
		setExtra(k, static_cast<float>(at->optNow[o] + (delta > 0 ? 1 : -1)), first);
		char v[12];
		optText(o, at->optNow[o], v, sizeof(v));
		guide.say("%s %s", kOptNames[o], v);
	}
	void encoder(int i, int delta, bool fine) {
		if (i < 0 || i >= push::kEncoders || delta == 0)
			return;
		sceneMute = true;  // (atgen) a scene held: a link, no pattern when it is let go
		if (vlfoPage() && i == kEncLfo) {  // (atelier6) which VLFO, a step held or not
			lfoSel = machine::nudgeStepped(lfoSel, delta > 0 ? 1 : -1, 0, onde::kLfosAll - 1);
			runLeft = 0.f;
			return;
		}
		if (view == V_SEQ && heldStep >= 0) {
			const int lp = lockParam(i);  // (lot2012 atelier3) a page open: the lock of that setting
			if (lp >= 0)
				lockTurn(lp, delta, fine);
			else
				turnStep(i, delta);
			return;
		}
		if (cvPage()) {
			modEncoder(i, delta, fine);
			return;
		}
		if (devPage == 0 && drawTable()) {  // (lot2012 atelier3)
			turnTable(i, delta, fine);
			return;
		}
		if (devPage == 0) {
			liveEncoder(i, delta, fine);
			return;
		}
		const int t = tab();
		if (t == core::TAB_FX)
			turnFx(i, delta, fine);
		else if (t == core::TAB_PAS && sub() == kSubArp)
			turnArp(i, delta, fine);  // (lot2012 arp)
		else if (t == core::TAB_PAS)
			turnPas(i, delta);
		else if (t == core::TAB_PLUS && sub() == kSubOptions) {
			if (i < atelier::kOpts)
				turnExtra(atelier::kExtraTimes + i, delta, fine);
		}
		else if (genPage())  // (atgen)
			turnGen(i, delta, fine);
		else if (keepPage())
			turnKeep(i, delta);
		else if (blendPage())  // (1.4)
			turnBlend(i, delta, fine);
		else if (imagePage())  // (1.6)
			turnImage(i, delta, fine);
		else if (t == core::TAB_PLUS)
			turnPlus(i, delta, fine);
		else if (t == core::TAB_MACHINE && sub() >= kSubTimes)
			turnExtra((sub() - kSubTimes) * push::kEncoders + i, delta, fine);
		else if (userPage())
			turnUser(i, delta, fine);
		else if (!matrixDelete(i)) {
			const int id = ondeId(i);
			if (id >= 0)
				turnOnde(id, delta, fine);
		}
	}

	// --- MOD: CV IN / CV OUT (charter § 8) ----------------------------------------------------
	bool cvPage() const { return tab() == core::TAB_MOD && (sub() == kSubCvIn || sub() == kSubCvOut); }
	bool cvOutPage() const { return tab() == core::TAB_MOD && sub() == kSubCvOut; }
	void modEncoder(int i, int delta, bool fine) {
		const core::ModTable& t = modTable();
		char msg[64];
		if (!cvOutPage()) {
			if (i < core::kModIns) {
				mod.turnTarget(i, delta, t, fine);
				mod.assignedText(i, t, msg, sizeof(msg));
				guide.say("%.34s", msg);
			}
			else
				mod.turnAmount(i - core::kModIns, delta, fine);
			return;
		}
		if (i < core::kCvOuts) {
			mod.turnSource(i, delta, t, fine);
			mod.assignedText(core::kModIns + i, t, msg, sizeof(msg));
			guide.say("%.34s", msg);
		}
	}
	void modPadDown(int col) {
		const int slot = core::modPadSlot(col, cvOutPage());
		if (slot < 0)
			return;
		char n[8], msg[64];
		core::ModIn::slotName(slot, n, sizeof(n));
		if (deleteHeld) {
			mod.clear(slot);
			guide.say("%s: cleared", n);
			return;
		}
		mod.learn(slot);
		if (mod.learning == slot)
			mod.learnText(msg, sizeof(msg));
		else
			std::snprintf(msg, sizeof(msg), "%s: learn off", n);
		guide.say("%.34s", msg);
	}
	/// The right-click menus of the jacks (UI thread), taken here.
	void takeJackAsk() {
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		mod.applyAsk(slot, index, modTable());
		char msg[64];
		mod.assignedText(slot, modTable(), msg, sizeof(msg));
		guide.say("%.34s", msg);
	}
	/// One sample of the sound, the jacks and the routes on the settings as the
	/// engine reads them (put before, taken back after: the encoders, the patch
	/// and the editor keep the settings themselves). No jack, no route: the
	/// engine as before, to the bit.
	void process(float& l, float& r) {
		if (!mod.any() && !mod.anyRoute()) {
			at->process(l, r);
			return;
		}
		const core::ModTable& t = modTable();
		float* v = eng().v;
		modN = 0;
		auto keep = [&](int index) {
			if (!t.valid(index))
				return;
			const int ref = t.t[index].ref;
			if (ref < 0 || ref >= onde::P_COUNT)
				return;
			for (int k = 0; k < modN; k++)
				if (modRef[k] == ref)
					return;
			modRef[modN] = ref;
			modBase[modN++] = v[ref];
		};
		for (int s = 0; s < core::kModIns; s++)
			if (mod.active(s))
				keep(mod.a.target[s]);
		for (int k = 0; k < core::kModRoutes; k++)
			if (mod.routeActive(k))
				keep(mod.a.route[k].target);
		mod.apply(t, v);
		at->process(l, r);
		for (int k = 0; k < modN; k++)
			v[modRef[k]] = modBase[k];
	}
	/// The CV OUT, after process(): its sources as they play.
	void cvOutputs() {
		if (mod.a.source[0] == core::CVS_OFF && mod.a.source[1] == core::CVS_OFF) {
			cvOut[0] = cvOut[1] = mod.outVolts[0] = mod.outVolts[1] = 0.f;
			return;
		}
		cvFrame.lfo = mod.lfoNow;
		cvFrame.natural[NAT_ENV] = at->envNow;
		cvFrame.natural[NAT_PITCH] = static_cast<float>(at->lastKey - 60) / 12.f;
		cvFrame.natural[NAT_GATE] = at->heldN > 0 ? 1.f : 0.f;
		cvFrame.natural[NAT_VEL] = static_cast<float>(at->lastVel) / 127.f;
		const core::ModTable& t = modTable();
		for (int o = 0; o < core::kCvOuts; o++)
			cvOut[o] = mod.outVolts[o] = mod.cvVolts(o, t, cvFrame, [&](int ref) {
				float x = ref >= 0 && ref < onde::P_COUNT ? eng().v[ref] : 0.f;
				mod.modulated(t, ref, x);
				return x;
			});
	}

	// --- LIVE (charter § 11): the eight encoders with no page up -------------------------------
	bool livePage() const { return devPage == 0 && !(view == V_SEQ && heldStep >= 0) && !notesPage(); }
	int liveParam(int i) const {
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		return m ? m->ref : -1;
	}
	/// (corrjeu) TEMP: the param of ONDE encoder `i` turns now, or -1.
	int tempParam(int i) const {
		if (i < 0 || i >= push::kEncoders || (view == V_SEQ && heldStep >= 0) || cvPage() || (vlfoPage() && i == kEncLfo) || (devPage == 0 && drawTable()))
			return -1;
		int id = devPage == 0 ? liveParam(i) : ondeId(i);
		if (devPage == 0 && id < 0)
			id = onde::kFirst[i];
		const int p = id < 0 ? -1 : eng().pageParam(id);
		return p < onde::P_COUNT && p >= 0 && onde::params()[p].hi > onde::params()[p].lo ? p : -1;
	}
	void liveEncoder(int i, int delta, bool fine) {
		const int id = liveParam(i);
		if (id >= 0)
			turnOnde(id, delta, fine, false);
		else if (i >= 0 && i < push::kEncoders)
			turnOnde(onde::kFirst[i], delta, fine, false);
	}
	/// A value as the display writes it, '~' before it while a jack or a route moves it.
	void valueOf(int id, char* out, size_t n) const {
		const int p = eng().pageParam(id);
		float x = 0.f;
		if (p >= 0 && p < onde::P_COUNT && mod.modulated(modTable(), p, x)) {
			char b[24];
			eng().textOf(p, x, b, sizeof(b));
			std::snprintf(out, n, "~%s", b);
			return;
		}
		eng().valueText(id, out, n);
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		int id = liveParam(i);
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i))
			core::Live::nameOf(*m, name, ns);
		else if (i >= 0 && i < push::kEncoders) {
			std::snprintf(name, ns, "%s", onde::kFirstNames[i]);
			id = onde::kFirst[i];
		}
		else
			std::snprintf(name, ns, "--");
		if (id >= 0)
			valueOf(id, value, vs);
		else
			std::snprintf(value, vs, "--");
		return liveSet.target(i);
	}
	void liveTouch(int i, bool down, bool shift) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		liveSet.touch(i, down && livePage() && !shift);
		if (!down || !livePage() || shift || !deleteHeld)
			return;
		char msg[64];
		liveSet.reset(i);
		liveSet.assignedText(i, modTable(), onde::kFirstNames[i], msg, sizeof(msg));
		guide.say("%.34s", msg);
	}
	void liveDevice(int q) {
		char msg[64];
		if (q == 0xFF && livePage() && liveSet.touched) {
			const int s = liveSet.arm();
			if (liveSet.learning >= 0)
				liveSet.learnText(msg, sizeof(msg));
			else
				std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", s + 1);
			guide.say("%.34s", msg);
		}
		else if (q == 0 && liveSet.learning >= 0) {
			std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", liveSet.learning + 1);
			liveSet.cancel();
			guide.say("%.34s", msg);
		}
	}
	bool liveLearn(int ref) {
		if (ref < 0 || !liveSet.learnWants(modTable(), ref))
			return false;
		char msg[64];
		liveSet.learnTurn(modTable(), ref);
		liveSet.assignedText(liveSet.lastLearned, modTable(), "", msg, sizeof(msg));
		guide.say("%.34s", msg);
		return true;
	}
	/// The module's LIVE menu and Push Core's deck (UI thread), taken here.
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		liveSet.applyAsk(s, index, modTable());
		char msg[64];
		liveSet.askText(s, modTable(), s >= 0 && s < core::kLiveSlots ? onde::kFirstNames[s] : "", msg, sizeof(msg));
		guide.say("%.34s", msg);
	}

	// --- the panel's editor (charter § 10) -----------------------------------------------------
	int takeEditorAsks() {
		core::EditAsk e;
		int n = 0;
		while (editor.take(e)) {
			editorAsk(e);
			n++;
		}
		return n;
	}
	void editorSet(int ref, float v, bool first) {
		if (ref >= 0 && ref <= onde::V_AUX) {
			const int p = eng().pageParam(ref);
			if (p < 0 || p >= onde::P_COUNT)
				return;
			const float x = std::isfinite(v) ? v : onde::params()[p].def;
			if (first)
				runLeft = 0.f;  // a new gesture: a new entry of Undo
			const int up = x != onde::params()[p].def ? onde::foldToWake(eng().v, p) : -1;
			editParam(p, x);
			if (up >= 0) {  // (29/12) a type chosen on a fold at 0: it opens, in the same entry of Undo
				runParam = up;
				editParam(up, onde::kFoldWoken);
				runParam = p;
			}
			return;
		}
		if (ref >= kEditTime && ref < kEditTime + atelier::kExtraTimes) {
			if (first)
				runLeft = 0.f;
			setExtra(ref - kEditTime, std::isfinite(v) ? v : atelier::kTimeDefault, firstOfRun(4000 + ref - kEditTime));
			return;
		}
		if (ref >= kEditOpt && ref < kEditOpt + atelier::kOpts) {
			setExtra(atelier::kExtraTimes + ref - kEditOpt, std::isfinite(v) ? v : 0.f, true);
			return;
		}
		if (ref == kEditGen + kGenLiberty) {  // (atgen)
			libertyHere(std::isfinite(v) ? v : 0.f);
			return;
		}
		if (ref >= kEditGen && ref < kEditGen + atelier::kGenKnobs) {
			genSet.set(ref - kEditGen, std::isfinite(v) ? static_cast<int>(std::lround(v)) : atelier::kGenDef[ref - kEditGen]);
			return;
		}
		if (ref >= kEditBlend && ref < kEditBlend + atelier::kBlendKnobs) {  // (1.4)
			const int k = ref - kEditBlend;
			const float to = std::isfinite(v) ? v : atelier::kBlendDef[k];
			if (k <= atelier::BK_B) post(atelier::A_BLEND, static_cast<int>(std::lround(to)), 0.f, atelier::BO_PICK, static_cast<uint8_t>(k));
			else blendKnob(k, to);
			return;
		}
		if (ref >= kEditImage && ref < kEditImage + atelier::kImageKnobs) {  // (1.6)
			at->image.set(ref - kEditImage, std::isfinite(v) ? v : atelier::kImageDef[ref - kEditImage]);
			return;
		}
		if (ref >= kEditKeep && ref < kEditKeep + atelier::kKeeps) {
			genSet.setKeep(ref - kEditKeep, v > 0.5f);
			return;
		}
		const int x = std::isfinite(v) ? static_cast<int>(std::lround(v)) : 0;
		if (ref >= kEditPas && ref <= kEditPas + 2 && first)
			seqKeep();  // (lot2012 atelier4) the panel's LEN / RATE / TRANSPOSE: one Undo a drag
		if (ref >= kEditFxFam && ref < kEditFxFam + onde::kFxSlots) {
			const int k = ref - kEditFxFam;
			const int w = x < 0 ? 0 : (x >= core::IFX_COUNT ? core::IFX_COUNT - 1 : x);
			post(atelier::A_FXPICK, core::insertWalk().order[w], 0.f, static_cast<uint8_t>(k), 0, first);
		}
		else if (ref >= kEditFxSet && ref < kEditEnd)
			post(atelier::A_FXSET, 0, std::isfinite(v) ? v : 0.f, static_cast<uint8_t>((ref - kEditFxSet) / 8),
			     static_cast<uint8_t>((ref - kEditFxSet) % 8), first);
		else if (ref >= kEditFxMix && ref < kEditFxMix + onde::kFxSlots)
			post(atelier::A_FXMIX, 0, onde::clampf(std::isfinite(v) ? v : 0.5f, 0.f, 1.f), static_cast<uint8_t>(ref - kEditFxMix), 0, first);
		else if (ref == kEditDuck || ref == kEditDuck + 1)
			setExtra(atelier::kExtraDuck + ref - kEditDuck, std::isfinite(v) ? v : 0.f, first);
		else if (ref == kEditPas)
			handLen[seq.cur] = static_cast<uint8_t>(seq.now().len = x < 1 ? 1 : (x > atelier::kSeqSteps ? atelier::kSeqSteps : x));
		else if (ref == kEditPas + 1)
			seq.rate = x < 0 ? 0 : (x >= atelier::kRates ? atelier::kRates - 1 : x);
		else if (ref == kEditPas + 2)
			seq.transpose = x < -24 ? -24 : (x > 24 ? 24 : x);
		else if (ref == kEditPas + 3)
			askPattern(x < 0 ? 0 : (x >= atelier::kSeqPatterns ? atelier::kSeqPatterns - 1 : x), true);
		else if (ref >= kEditPlus && ref < kEditPlus + PE_COST) {
			switch (ref - kEditPlus) {
				case PE_STYLE: style = x < 0 ? 0 : (x >= atelier::kStyles ? atelier::kStyles - 1 : x); break;
				case PE_FAMILY: family = x < 0 ? 0 : (x >= atelier::kFamilies ? atelier::kFamilies - 1 : x); break;
				case PE_MUTAMT: mutAmt = onde::clampf(std::isfinite(v) ? v : 0.3f, 0.05f, 1.f); break;
				case PE_HISTORY:
					if (at->shown().hist > 0 && x != history) {
						history = x < 0 ? 0 : (x >= at->shown().hist ? at->shown().hist - 1 : x);
						post(atelier::A_REPLAY, history, 0.f, 0, 0, first);
					}
					break;
				case PE_SEND:
					if (core::SendTo t; sendList.at(x, t))
						sendChoose(t);
					break;
				case PE_RKEY: renderKey = x < 24 ? 24 : (x > 96 ? 96 : x); break;
				case PE_RLEN: renderLen = onde::clampf(std::isfinite(v) ? v : 4.f, 0.5f, 30.f); break;
				default: break;
			}
		}
	}
#ifdef PUSHRACK_APP
	// --- (app) its steps on its page (core/AppSteps.hpp): the pattern edited -------------------
	enum AppWord { AW_ON, AW_TIE, AW_NOTE, AW_NOTE4 = AW_NOTE + atelier::kStepNotes - 1, AW_VEL, AW_PROB, AW_GATE, AW_SLIDE, AW_COND, AW_LOCKS, AW_COUNT };
	static_assert(atelier::kStepNotes == 4, "a word a note");
	static constexpr appcore::StepWord kAppWords[AW_COUNT] = {{"on", 1.f}, {"t", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"n[]", 1.f}, {"v", 1.f}, {"p", 1.f}, {"g", 0.25f},
	    {"sl", 1.f}, {"c", 1.f}, {"lk", 1.f}};
	static constexpr const char* kAppLines[1] = {"A"};
	int appLow = 48;            // the note of a step whose semitones are 0: the root under the keys
	atelier::Pattern appWas;    // the pattern before the gesture appWasOf
	int appWasOf = -1;
	/// The entry of Undo of a gesture of the page. False: the worker is busy, nothing must be written.
	bool appKeep(int gesture) {
		if (appWasOf == gesture)
			return true;
		if (!seqKeepOf(seq.cur, true))
			return false;
		appWasOf = gesture;
		appWas = seq.now();
		return true;
	}
	/// One word of one step, asked by the page: one entry of Undo a gesture.
	void appStep(const core::EditAsk& e) {
		const int i = e.b, v = static_cast<int>(std::lround(std::isfinite(e.v) ? e.v : 0.f));
		if (e.element != 0 || i < 0 || i >= atelier::kSeqSteps || !appKeep(e.gesture))
			return;
		const auto lim = [](int x, int lo, int hi) { return x < lo ? lo : (x > hi ? hi : x); };
		atelier::Pattern& pt = seq.now();
		atelier::SeqStep& s = pt.s[i];
		if (e.a >= AW_NOTE && e.a <= AW_NOTE4) {  // semitones over the root; the list ends with kNoWord
			s.note[e.a - AW_NOTE] = static_cast<int8_t>(v == appcore::kNoWord ? -1 : lim(appLow + v, 0, 127));
			if (e.a == AW_NOTE && s.on())
				s.tie = 0, pen = s.note[0];
			return;
		}
		switch (e.a) {
			case appcore::kStepClear: s.clear(); break;
			case appcore::kStepCopy:
				if (v >= 0 && v < atelier::kSeqSteps)
					s = appWas.s[v];
				break;
			case appcore::kStepEnd: handLen[seq.cur] = static_cast<uint8_t>(pt.len = i + 1); break;
			case AW_ON:
				if (v)
					s.tie = 0;
				if (v && !s.on())
					s.note[0] = static_cast<int8_t>(lim(appLow, 0, 127));
				else if (!v && !s.tie)
					for (int8_t& n : s.note)
						n = -1;
				break;
			case AW_TIE:
				if (v && !s.tie)
					s.clear();
				s.tie = v != 0;
				break;
			case AW_VEL: s.vel = static_cast<uint8_t>(lim(v, 1, 127)); break;
			case AW_PROB: s.prob = static_cast<uint8_t>(lim(v, 0, 100)); break;
			case AW_GATE: s.gate = static_cast<uint8_t>(lim(v, 1, 16)); break;
			case AW_SLIDE: s.slide = v != 0; break;
			case AW_COND: s.cond = static_cast<uint8_t>(lim(v, 0, core::kTrigConds - 1)); break;  // its page lists core::TrigCond
			default: break;
		}
	}
	/// A setting of the sound on one step (EA_LOCK), or as on the others again: the Push's lockTurn.
	void appLock(const core::EditAsk& e) {
		if (e.b < 0 || e.b >= atelier::kSeqSteps)
			return;
		const int p = e.a >= 0 && e.a <= onde::V_AUX ? eng().pageParam(e.a) : -1;
		if (p < 0 || p >= onde::P_COUNT) {
			guide.say("No lock here: the sound's settings only");
			return;
		}
		auto to = seq.now().s[e.b].locks;
		if (e.op == core::EA_UNLOCK)
			to.remove(p);
		else if (!to.set(p, core::stepStore(onde::lockNorm(p, baseOf(p)), onde::lockNorm(p, std::isfinite(e.v) ? e.v : onde::params()[p].def), onde::params()[p].stepped))) {
			guide.say("LOCKS: eight on this step already");
			return;
		}
		if (appKeep(e.gesture))
			seq.now().s[e.b].locks = to;
	}
	/// With the editor's values: the locks of the step the page has open, its steps while it is up. `root`: of the rack's key.
	void publishSteps(int root) {
		const int open = editor.lockPass(0, -1);
		int used = 0;
		if (open >= 0 && open < atelier::kSeqSteps) {
			const auto& l = seq.now().s[open].locks;
			for (int k = 0; k < l.kMax; k++) {
				if (l.id[k] < 0 || l.id[k] >= onde::P_COUNT)
					continue;
				editor.showLock(used++, l.id[k], onde::lockReal(l.id[k], core::stepPlay(onde::lockNorm(l.id[k], baseOf(l.id[k])), l.value[k])), l.value[k]);
				for (int id = onde::V_SRC; id <= onde::V_AUX; id++)
					if (eng().pageParam(id) == l.id[k])
						editor.showLock(used++, id, onde::lockReal(l.id[k], core::stepPlay(onde::lockNorm(l.id[k], baseOf(l.id[k])), l.value[k])), l.value[k]);
			}
		}
		editor.showLocksEnd(open >= 0 && open < atelier::kSeqSteps ? open : -1, used);
		appcore::StepsBoard& b = editor.steps;
		if (!b.asked())
			return;
		appLow = 48 + (root % 12 + 12) % 12;
		const atelier::Pattern& pt = seq.now();
		for (int i = 0; i < atelier::kSeqSteps; i++) {
			const atelier::SeqStep& s = pt.s[i];
			const auto put = [&](int w, int v) { b.put(0, i, w, v); };
			const bool on = s.on() && !s.tie;
			int8_t n[atelier::kStepNotes];
			int c = 0;
			for (int8_t k : s.note)
				if (on && k >= 0)
					n[c++] = k;
			std::sort(n, n + c);
			put(AW_ON, on), put(AW_TIE, s.tie != 0);
			for (int k = 0; k < atelier::kStepNotes; k++)
				put(AW_NOTE + k, k < c ? n[k] - appLow : appcore::kNoWord);
			put(AW_VEL, s.vel), put(AW_PROB, s.prob), put(AW_GATE, s.gate), put(AW_SLIDE, s.slide != 0), put(AW_COND, s.cond), put(AW_LOCKS, s.locks.count());
		}
		b.lineIs(0, pt.len, seq.readStep(), appLow);
		b.penIs(&pen, 1);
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
			case core::EA_SET: {
				const bool first = e.gesture != editGesture;
				editGesture = e.gesture;
				editorSet(e.a, e.v, first);
				break;
			}
			case core::EA_END:
				editGesture = -1;
				runLeft = 0.f;
				break;
			case core::EA_MODAMT:
				if (e.a >= 0 && e.a < core::kModIns)
					mod.a.amount[e.a] = onde::clampf(e.v, -1.f, 1.f);
				break;
			case core::EA_UNDO: post(e.a ? atelier::A_REDO : atelier::A_UNDO); break;
			case core::EA_ACTION:
#ifdef PUSHRACK_APP
				if (e.a >= appcore::kMoreAct) {
					appMoreSet(e.a - appcore::kMoreAct, appcore::moreOf(e.b));
					break;
				}
				if (e.a == kPageDrawPt) {
					const float x = static_cast<float>((e.b >> 9) & 0xFFFF) / 65535.f;
					const uint8_t kind = e.b & 4 ? atelier::DK_HARM : atelier::DK_WAVE;
					post(atelier::A_DRAWPT, (e.b >> 3) & 31, kind == atelier::DK_HARM ? x : 2.f * x - 1.f, static_cast<uint8_t>(e.b & 3), kind, (e.b & 256) != 0);
					break;
				}
				if (e.a == kPageDrawOp) {
					post(atelier::A_DRAWOP, (e.b >> 8) & 63, 0.f, static_cast<uint8_t>(e.b & 15), static_cast<uint8_t>((e.b >> 4) & 3));
					break;
				}
#endif
				panelAction(e.a);
				break;
			case core::EA_SCENE: panelScene(e.a, e.b); break;
			default: break;  // no step locks, no insert of Core's: ATELIER has none
		}
	}
	/// A pattern's key of the panel (`op`: core's SC_*), as a scene button of the Push.
	void panelScene(int op, int p) {
		if (p < 0 || p >= atelier::kSeqPatterns)
			return;
		const char* tag = session::sceneTag(p);
		switch (op) {
			case core::SC_GO:
				askPattern(p, true);
				guide.say(seq.queued == p ? "%s next" : "%s plays", tag);
				break;
			case core::SC_NOW:
				askPattern(p, false);
				guide.say("%s plays", tag);
				break;
			case core::SC_HOLD:
				if (p != seq.cur && slotUsed(p))
					guide.say("%s is full: not written over", tag);
				else
					copySlot(seq.cur, p);
				break;
			case core::SC_STORE:
			case core::SC_COPY: copySlot(seq.cur, p); break;
			case core::SC_CLEAR:
				if (clearSlot(p))
					guide.say("%s: emptied", tag);
				break;
			default: break;
		}
	}
#ifdef PUSHRACK_APP
	/// (app) What the panel has no knob for, for its page (core/AppMore.hpp): the arpeggio (its tables: atelierEditor).
	void appMore(appcore::MoreList& o) const { o.arpeggio(0, arp::ARP_MODES); }
	void appMoreSet(int k, float v) {
		if (k < 0 || k > 6)
			return;
		if (firstOfRun(4300 + k))
			seqKeep();
		if (k == 0)
			arpSwitch(v > 0.5f);
		else
			appcore::arpSet(arpA, k, v, arp::ARP_MODES, static_cast<uint32_t>(style * 7919) ^ (arpDice++ * 0x9E37u));
	}
#endif
	/// A button of the panel's editor: the same functions as the Push's.
	void panelAction(int a) {
		switch (a) {
			case PA_GEN: genPress(); break;
			case PA_MUTATE: mutatePress(); break;
			case PA_LIBERTE: libertePress(); break;
			case PA_SEND: sendPress(); break;
			case PA_RENDER:
				post(atelier::A_RENDER, renderKey, renderLen);
				guide.say("RENDER %.1f s...", static_cast<double>(renderLen));
				break;
			case PA_IMAGE: at->image.view = !at->image.view.load(); break;  // (1.6)
			default: break;
		}
	}
	/// What the panel shows (the module, 30 times a second): nothing allocated.
	void publishEditor() {
#ifdef PUSHRACK_APP
		appcore::showArpeggio(editor, arpA);
#endif
		const float* v = eng().v;
		for (int p = 0; p < onde::P_COUNT; p++)
			editor.show(p, v[p]);
		for (int p : lockedNow)  // a lock plays: the panel turns the sound's own value
			if (p >= 0)
				editor.show(p, baseOf(p));
		for (int id = onde::V_SRC; id <= onde::V_AUX; id++) {
			const int p = eng().pageParam(id);
			editor.show(id, p >= 0 && p < onde::P_COUNT ? baseOf(p) : 0.f);
		}
		editor.lockPass(1, -1);  // (28/12) and where the lock takes it
		int heard = 0;
		for (int k = 0; k < 8; k++) {
			if (lockedNow[k] < 0)
				continue;
			editor.showLock(heard++, lockedNow[k], lockedVal[k]);
			for (int id = onde::V_SRC; id <= onde::V_AUX; id++)
				if (eng().pageParam(id) == lockedNow[k])
					editor.showLock(heard++, id, lockedVal[k]);
		}
		editor.showLocksEnd(-1, heard);
		const onde::FxState& fx = at->shown().s.fx;
		for (int k = 0; k < onde::kFxSlots; k++) {
			const core::InsertState& sl = fx.slot[k];
			editor.show(kEditFxFam + k, static_cast<float>(core::insertWalk().at[sl.fx < core::IFX_COUNT ? sl.fx : 0]));
			editor.show(kEditFxMix + k, sl.mix);
			const core::InsertSpec& sp = core::insertSpec(sl.fx);
			for (int i = 0; i < 8; i++)
				editor.show(kEditFxSet + 8 * k + i, i < sp.count ? sl.p[sl.fx][i] : 0.f);
		}
		for (int k = 0; k < 2; k++)
			editor.show(kEditDuck + k, at->duckNow[k]);
		editor.show(kEditPas, static_cast<float>(seq.now().len));
		editor.show(kEditPas + 1, static_cast<float>(seq.rate));
		editor.show(kEditPas + 2, static_cast<float>(seq.transpose));
		editor.show(kEditPas + 3, static_cast<float>(seq.queued >= 0 ? seq.queued : seq.cur));
		const int sends = sendIndex();  // (1.7)
		const float plus[PE_COST] = {static_cast<float>(style), static_cast<float>(family), mutAmt, static_cast<float>(history),
		                             static_cast<float>(sends < 0 ? 0 : sends), static_cast<float>(renderKey), renderLen};
		for (int i = 0; i < PE_COST; i++)
			editor.show(kEditPlus + i, plus[i]);
		for (int i = 0; i < atelier::kGenKnobs; i++)  // (atgen)
			editor.show(kEditGen + i, static_cast<float>(genSet.k[i]));
		editor.show(kEditGen + kGenLiberty, liberty);
		for (int i = 0; i < atelier::kKeeps; i++)
			editor.show(kEditKeep + i, genSet.keeps(i) ? 1.f : 0.f);
		for (int k = 0; k < atelier::kExtraTimes; k++)
			editor.show(kEditTime + k, at->ctNow[k / onde::kCurvePts][k % onde::kCurvePts]);
		for (int o = 0; o < atelier::kOpts; o++)
			editor.show(kEditOpt + o, static_cast<float>(at->optNow[o]));
		for (int k = 0; k < atelier::kBlendKnobs; k++)  // (1.4)
			editor.show(kEditBlend + k, at->blend.shown[k].load());
		{  // BLEND works while its page is up, here or on the panel
			const bool up = blendPage() || blendRow.load(std::memory_order_relaxed);
			if (up != blendUp) post(atelier::A_BLEND, up ? 1 : 0, 0.f, atelier::BO_OPEN), blendUp = up;
		}
		{  // (1.6) IMAGE too
			atelier::Imager& m = at->image;
			for (int k = 0; k < atelier::kImageKnobs; k++)
				editor.show(kEditImage + k, m.knob[k].load());
			bool up = imagePage() || m.view.load();
#ifdef PUSHRACK_APP
			up = up || pageImage.load(std::memory_order_relaxed);
#endif
			if (m.up.exchange(up) && !up) m.stop();  // nothing goes round behind a page that is gone
			editor.showAction(PA_IMAGE, m.view.load() ? 1 : 0);
		}
		editor.pushPage.store(panelPageOf(devPage, element()), std::memory_order_relaxed);
		editor.pushElement.store(0, std::memory_order_relaxed);
		mod.publish();
		liveSet.publish();
	}

	// --- the sequencer ---------------------------------------------------------------------------
	int stepPages() const { return (seq.now().len + core::kStepsPerPage - 1) / core::kStepsPerPage; }
	// (corrlis) SEQ with no page open, no step nor scene held: the notes of eight steps on the encoders, as
	// LISIERE and RACINE (the row the last step touched is on). LIVE's settings stay on them in PLAY.
	static constexpr int kNoteRun = 0x40000000;  // firstOfRun's keys
	int lastStep = 0;
	bool notesPage() const { return view == V_SEQ && heldStep < 0 && devPage == 0 && heldSrc < 0; }
	int noteStep(int i) const {
		const int first = core::kStepsPerPage * stepPage;
		const int row = lastStep >= first && lastStep < first + core::kStepsPerPage ? (lastStep - first) / push::kPadCols : 0;
		return first + push::kPadCols * row + i;
	}
	void noteTurn(int i, int delta, const Context& c) {
		const int st = i < 0 || i >= push::kEncoders ? -1 : noteStep(i);
		if (st < 0 || st >= seq.now().len || !delta || !c.scale)
			return;
		if (firstOfRun(kNoteRun + st) && !seqKeepOf(seq.cur, false)) {
			runLeft = 0.f;  // no entry of Undo: nothing written
			return;
		}
		atelier::SeqStep& s = seq.now().s[st];
		const int d = delta > 0 ? 1 : -1;
		if (!s.on()) {  // a rest or a tie becomes the last key played
			s.tie = 0;
			s.note[0] = static_cast<int8_t>(pen);
		}
		else
			for (int8_t& n : s.note)
				if (n >= 0) {
					const int to = c.shift ? n + 12 * d : atelier::scaleStep(*c.scale, c.root, n, d);
					if (to >= 0 && to <= 127)
						n = static_cast<int8_t>(to);
				}
		pen = s.note[0];
		lastStep = st;
	}
	void noteColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		const int st = noteStep(i);
		if (st >= seq.now().len) {
			std::snprintf(name, ns, "%d", st + 1);
			std::snprintf(value, vs, "..");
			return;
		}
		const atelier::SeqStep& s = seq.now().s[st];
		std::snprintf(name, ns, (guide.touched >> i & 1u) ? "[%d%s]" : "%d%s", st + 1, s.slide ? "s" : "");
		int more = 0;
		for (int8_t n : s.note)
			more += n >= 0;
		if (!s.on())
			std::snprintf(value, vs, s.tie ? "tie" : "--");
		else if (more > 1)
			std::snprintf(value, vs, "%s%d+%d", theory::noteName(s.note[0] % 12), s.note[0] / 12 - 1, more - 1);
		else
			std::snprintf(value, vs, "%s%d", theory::noteName(s.note[0] % 12), s.note[0] / 12 - 1);
	}
	// Rack scenes own their pattern and sound. Global rate, transpose and
	// arp remain shared, just as on the pattern selector.
	void soundRecall(int p) {
		atelier::Ask a;
		a.kind = atelier::A_RECALL;
		a.p = p;
		retryRecall = at->post(a) ? -1 : p;
	}
	void fadeApply() {
		if (!fade.active())
			return;
		const auto& sh = at->shown();
		if (fade.taken && sh.active == fade.pattern) {
			fade.end();
			return;
		}
		if (fade.pattern == sh.active || !(sh.occupied & (1u << fade.pattern)))
			return;
		for (int k = 0; k < onde::P_COUNT; k++)
			if (!onde::keptParam(k))
				eng().v[k] = fade.mix(fade.from[k], sh.targets[fade.pattern][k], fade.x, onde::params()[k].stepped);
		locksAgain();
	}
	void fadeEnd(int how) {
		if (!fade.active())
			return;
		if (how == core::XF_TAKE) {
			fade.x = 1.f;
			fade.taken = true;
			fadeApply();  // retain the endpoint until the quantized launch
			return;
		}
		if (how == core::XF_BACK) {
			for (int k = 0; k < onde::P_COUNT; k++)
				if (!onde::keptParam(k))
					eng().v[k] = fade.from[k];
			locksAgain();
		}
		fade.end();
	}
	void fadeMove(int p, float x) {
		if (!atelier::Atelier::validSlot(p) || p == at->shown().active || !(at->shown().occupied & (1u << p))) {
			fadeEnd(core::XF_BACK);
			return;
		}
		if (fade.taken)
			fade.end();
		const bool start = !fade.active();
		fade.begin(eng().v, onde::P_COUNT, p);
		if (start)
			for (int k : lockedNow)
				if (k >= 0)
					fade.from[k] = at->shown().s.v[k];
		fade.x = onde::clamp01(x);
		fadeApply();
	}
	bool sceneEdit(atelier::Ask a, const atelier::Pattern* notes) {
		if (!atelier::Atelier::validSlot(a.p) || retryRecall >= 0)
			return false;
		a.first = notes != nullptr;
		if (!at->post(a)) {
			guide.say("ATELIER: busy, again");
			return false;
		}
		stamp++;
		if (notes) {
			seqKeepAt(a.p, true);
			if (a.p == seq.cur) {
				seq.allOff([&](int k) { seqNoteOff(k); });
				applyLocks(nullptr);
			}
			seq.pat[a.p] = *notes;
		}
		return true;
	}
	bool copyScene(int from, int to) {
		if (!atelier::Atelier::validSlot(from) || from == to)
			return false;
		atelier::Ask a;
		a.kind = atelier::A_COPY;
		a.a = static_cast<uint8_t>(from);
		a.p = to;
		return sceneEdit(a, &seq.pat[from]);
	}
	/// (lot8) How long the RISER or FALLER that plays runs, in beats (0: none).
	float playedBeats() const { return atelier::fams::beatsOf(eng().v); }
	/// (1.6) The law of GEN's draws (atelier::kDrawLaw1 ..): a machine of before keeps its own; a seed of
	/// before given back on Session plays by the first (the module sets `seedOfBefore` around it).
	int drawLaw = atelier::kDrawLaw1;
	bool seedOfBefore = false;
	int lawNow() const { return seedOfBefore ? atelier::kDrawLaw1 : drawLaw; }
	/// The rhythms of the last lines GEN wrote, and the length of each pattern last set by hand.
	core::genfresh::Recent genRecent;
	uint8_t handLen[atelier::kSeqPatterns] = {};
	bool generateScene(int dst, uint32_t sd, int st, bool notes, bool sound, const Context& c, uint32_t rackSound = 0) {
		if (!atelier::Atelier::validSlot(dst) || (!notes && !sound) || (notes && !c.scale))
			return false;
		if (st < 0 || st >= atelier::kStyles)
			st = style;
		atelier::Ask a;
		a.kind = atelier::A_INTO;
		a.p = dst;
		a.a = static_cast<uint8_t>(st);
		a.b = static_cast<uint8_t>(sound ? family : static_cast<int>(atelier::kFamilies));
		a.seed = sd;
		a.x = core::libertyDose(liberty, st == atelier::AS_FREE);
		a.set = genSet;
		a.law = static_cast<uint8_t>(lawNow());
		if (!notes)
			return sceneEdit(a, nullptr);
		atelier::Pattern line;
		const int len = seq.pat[dst].any() ? seq.pat[dst].len : lawNow() >= atelier::kDrawLaw2 ? atelier::lines::freshLen(seq.pat[dst].len, handLen[dst], st) : barLen();
		// (lot8) a RISER's line is as long as its rise: the one this seed draws, or the scene's own sound
		const float beats = !atelier::fams::travels(family) ? 0.f
		                    : sound ? onde::kDivBeats[atelier::fams::travelDiv(family, sd, 0.01f * static_cast<float>(genSet.k[atelier::GK_LENGTH]))]
		                            : playedBeats();
		auto write = [&](uint32_t s) {
			line = atelier::Pattern();
			line.len = len;
			atelier::Dice d(s ^ 0xB42FCDA5u);
			core::Liberty freedom(a.x, s);
			if (!atelier::fams::line(line, family, beats > 0.f ? beats : 4.f, barLen(), d, freedom, *c.scale, c.root, lawNow() >= atelier::kDrawLaw2))
				atelier::lines::write(line, st, family == onde::R_BASS ? 36 : 60, d, freedom, *c.scale, c.root);
			if (lawNow() >= atelier::kDrawLaw2 && family == atelier::FAM_ALIEN)
				atelier::fams::holdOn(line);
		};
		if (lawNow() >= atelier::kDrawLaw2)
			genRecent.draw(sd, write, [&](int i) { return atelier::seqKind(line, i); });
		else
			write(sd);
		// Rack GEN keeps the original sound generator and separate line seed.
		// sceneEdit posts once and only writes the line on success.
		if (rackSound) {
			a.kind = atelier::A_GEN;
			a.seed = rackSound;
			a.b = static_cast<uint8_t>(family);
		}
		return sceneEdit(a, &line);
	}
	void askPattern(int p, bool queue) {
		if (p < 0 || p >= atelier::kSeqPatterns)
			return;
		if (queue && seq.pos >= 0)
			seq.queued = p == seq.cur ? -1 : p;
		else {
			if (seq.cur != p) {
				seq.allOff([&](int k) { seqNoteOff(k); });
				applyLocks(nullptr);
				soundRecall(p);
			}
			seq.cur = p;
			seq.queued = -1;
		}
	}
	// --- (atgen) the scene buttons: a tap = the pattern, held + an encoder = a link ------------
	// As on every machine: a short tap (nothing turned) launches the pattern of the rack's page
	// shown, at the end of the one playing (stopped: now); Delete + scene empties it; Duplicate +
	// scene copies the one that plays there, Duplicate + scene + another scene the first into the
	// second. Held: the source of a link, as before; with Shift, the second bank (links alone).
	int sceneBtn = -1, sceneSlot = -1;  // the button held and its pattern
	bool sceneMute = false;             // it launches nothing: turned, Shift, Delete
	float sceneHeldFor = 0.f;
	bool dupHeld = false;
	int dupFrom = -1, dupBtn = -1;      // Duplicate held: the first scene pressed
	bool slotUsed(int p) const { return ((seq.used() | at->shown().occupied) >> p) & 1u; }
	const char* slotState(int p) const { return p == seq.queued ? "next" : p == seq.cur ? "play" : slotUsed(p) ? "used" : ""; }
	bool clearSlot(int p) {
		if (!atelier::Atelier::validSlot(p))
			return false;
		atelier::Ask a;
		a.kind = atelier::A_CLEARSLOT;
		a.p = p;
		atelier::Pattern none;
		none.len = barLen();
		handLen[p] = 0;
		return sceneEdit(a, &none);
	}
	void copySlot(int from, int to) {
		if (from == to)
			guide.say("%s is the one playing: no copy", session::sceneTag(to));
		else if (copyScene(from, to))
			guide.say("%s: copy of %s", session::sceneTag(to), session::sceneTag(from));
	}
	void sceneDown(int b, bool shift) {
		const int p = session::buttonPattern(b);
		if (guide.select && !deleteHeld && !dupHeld) {  // (corrlis) its sound as last stored, then as a tap
			reloadScene(p);
			if (p != seq.cur)
				askPattern(p, true);
			return;
		}
		if (deleteHeld) {
			if (clearSlot(p))
				guide.say("%s: emptied", session::sceneTag(p));
			return;
		}
		if (dupHeld) {
			dupStep = -1;  // (atelier6) scenes now, not steps
			if (dupFrom >= 0 && dupBtn != b) {
				copySlot(dupFrom, p);
				dupFrom = -1;  // its button let go copies nothing more
			}
			else {
				dupFrom = p;
				dupBtn = b;
			}
			return;
		}
		sceneMute = shift || sceneBtn >= 0;  // two at once: links
		sceneBtn = b;
		sceneSlot = p;
		sceneHeldFor = 0.f;
		heldSrc = kSrcBank[shift ? 1 : 0][b % push::kSceneButtons];
	}
	void sceneUp(int b) {
		if (b == dupBtn) {
			if (dupFrom >= 0)
				copySlot(seq.cur, dupFrom);
			dupFrom = dupBtn = -1;
			return;
		}
		if (b != sceneBtn)
			return;
		const bool tap = !sceneMute && sceneHeldFor < core::kSceneStoreSeconds;
		sceneBtn = heldSrc = -1;
		if (!tap)
			return;
		const int p = sceneSlot, waited = seq.queued;
		const char* tag = session::sceneTag(p);
		askPattern(p, true);
		if (seq.queued == p)
			guide.say("%s after %s", tag, session::sceneTag(seq.cur));
		else if (waited >= 0)
			guide.say("%s plays on (%s: off)", tag, session::sceneTag(waited));
		else
			guide.say("%s%s", tag, seq.pos >= 0 ? " plays" : "");
	}
	void turnStep(int i, int delta) {
		atelier::SeqStep& st = seq.now().s[heldStep];
		heldUsed = true;
		const int d = delta > 0 ? 1 : -1;
		auto turn = [i, d](atelier::SeqStep& s) {
			switch (i) {
				case 0:
					for (int8_t& n : s.note)
						if (n >= 0)
							n = static_cast<int8_t>(machine::nudgeStepped(n, d, 0, 127));
					break;
				case 1: s.vel = static_cast<uint8_t>(machine::nudgeStepped(s.vel, d * 4, 1, 127)); break;
				case 2: s.gate = static_cast<uint8_t>(machine::nudgeStepped(s.gate, d, 1, 16)); break;
				case 3: s.prob = static_cast<uint8_t>(machine::nudgeStepped(s.prob, d * 5, 0, 100)); break;
				case 4:  // (lot2012 atelier3) the trig condition, the common list
					s.cond = static_cast<uint8_t>(machine::nudgeStepped(s.cond, d, 0, core::kTrigConds - 1));
					break;
				case 7: s.slide = d > 0 ? 1 : 0; break;  // (lot2012 atelier4) SLIDE: its notes glide into the next step's
				default: break;
			}
		};
		if (i == 0)
			heldPen = false;  // its note turned: chosen
		atelier::SeqStep to = st;
		turn(to);
		if (std::memcmp(&to, &st, sizeof(to))) {  // at its end: no empty entry of Undo
			seqTouch();
			turn(st);
		}
		if (i == 4)
			guide.say("STEP %d: %s", heldStep + 1, st.cond ? core::trigCondName(st.cond) : "always");
		else if (i == 7)
			guide.say("STEP %d: SLIDE %s", heldStep + 1, st.slide ? "ON" : "off");
	}
	// --- (lot2012 atelier4) the Undo of the sequence ------------------------------------------
	SeqSnap seqSnapNow(int idx, bool only = false) const {
		SeqSnap n;
		n.idx = idx;
		n.patternOnly = only;
		n.p = seq.pat[idx];
		n.rate = seq.rate;
		n.transpose = seq.transpose;
		n.arp.from(arpA);  // (lot2012 arp)
		return n;
	}
	void seqSnapPut(const SeqSnap& n) {
		seq.pat[n.idx < 0 || n.idx >= atelier::kSeqPatterns ? 0 : n.idx] = n.p;
		if (n.patternOnly)
			return;
		seq.rate = n.rate;
		seq.transpose = n.transpose;
		arpApply(n.arp);  // (lot2012 arp)
	}
	/// Before an edit of the sequence: the pattern edited kept, an entry of Undo.
	void seqKeepAt(int idx, bool only) {
		if (recOn) {  // (atelier6) another gesture: the take so far is in its own entry, the next note opens another
			seq.recFlush();
			recKept = -1;
		}
		seqUndoBuf[seqUndoHead] = seqSnapNow(idx, only);
		seqUndoHead = (seqUndoHead + 1) % kSeqUndo;
		seqUndoN = seqUndoN < kSeqUndo ? seqUndoN + 1 : kSeqUndo;
		seqRedoN = 0;
	}
	void seqKeep() { seqKeepOf(seq.cur, false); }
	/// (corrjeu, M10) The steps of another machine in the place of the pattern edited, one Undo.
	/// False: the worker is busy, nothing written.
	bool seqPaste(const atelier::Pattern& p, bool edit = false) {
		if (!seqKeepOf(seq.cur, true))
			return false;
		if (edit) {  // (souris) the grid of the application: what sounds goes on
			seq.now() = p;
			return true;
		}
		seq.allOff([&](int k) { seqNoteOff(k); });
		applyLocks(nullptr);
		seq.now() = p;
		heldStep = dupStep = -1;
		return true;
	}
	/// False: no place for its entry of Undo (nothing must be written then).
	bool seqKeepOf(int idx, bool only) {
		atelier::Ask a;
		a.kind = atelier::A_SEQKEEP;
		if (!at->post(a)) {
			guide.say("ATELIER: busy, again");
			return false;
		}
		seqKeepAt(idx, only);
		stamp++;
		return true;
	}
	// --- (atelier6) DOUBLE, a step copied, RECORD ---------------------------------------------
	void doublePress() {
		if (2 * seq.now().len > atelier::kSeqSteps) {
			guide.say("DOUBLE: %d steps is the most", atelier::kSeqSteps);
			return;
		}
		if (!seqKeepOf(seq.cur, true))
			return;
		seq.doubleUp();
		guide.say(seq.now().len > core::kStepsPerPage ? "DOUBLE: %d steps  < > = page" : "DOUBLE: %d steps", seq.now().len);
	}
	/// Duplicate held: the first step pressed is copied onto the next ones.
	void dupStepAt(int st) {
		dupFrom = -1;  // a scene pressed before it is copied nowhere
		const atelier::SeqStep& s = seq.now().s[st];
		if (dupStep < 0) {
			if (!s.on() && !s.tie) {
				guide.say("STEP %d is empty: nothing to copy", st + 1);
				return;
			}
			dupStep = st;
			guide.say("COPY STEP %d: tap where", st + 1);
			return;
		}
		if (st == dupStep) {
			guide.say("COPY STEP %d: tap another step", st + 1);
			return;
		}
		if (!seqKeepOf(seq.cur, true))
			return;
		seq.copyStep(dupStep, st);
		guide.say(st < seq.now().len ? "STEP %d = copy of %d" : "STEP %d = copy of %d (past Length)", st + 1, dupStep + 1);
	}
	void recordPress(bool running) {
		if (recOn) {
			recordOff();
			if (recFull > 0)
				guide.say("RECORD off: %d notes (%d lost: full)", recNotes, recFull);
			else if (recNotes > 0)
				guide.say("RECORD off: %d notes  Undo = back", recNotes);
			else
				guide.say("RECORD off");
			return;
		}
		recOn = true;
		recKept = -1;
		recNotes = recFull = 0;
		guide.say(running ? "RECORD: the pads write P%d" : "RECORD armed: Play writes in P%d", seq.cur + 1);
	}
	void recordOff() {
		if (recOn)
			seq.recFlush();
		recOn = false;
		recKept = -1;
	}
	/// A key of the pads: written while it is recorded (a step held edits that step instead).
	void recordKey(int k, int v, bool running) {
		if (!recOn || !running || (view == V_SEQ && heldStep >= 0))
			return;
		const atelier::Seq::RecAt a = seq.recAt();
		if (recKept != a.pat) {
			if (!seqKeepOf(a.pat, true))
				return;
			recKept = a.pat;
		}
		if (seq.recSteal(k) && k >= 0 && k < 128)
			seqArpKey[k] = false;  // the pad's own press and release now
		if (seq.recOn(a, k, v))
			recNotes++;
		else {
			recFull++;
			guide.say("STEP %d is full: four notes", a.step + 1);
		}
	}
	/// Once a gesture (a step held: its first edit).
	void seqTouch() {
		if (!seqKept)
			seqKeep();
		seqKept = true;
	}
	/// The worker took an entry of the sequence back (or forward): the pattern swapped.
	void seqUndoSync() {
		const uint32_t u = at->seqUndos.load(std::memory_order_acquire), r = at->seqRedos.load(std::memory_order_acquire);
		if (seqUndoSeen != u || seqRedoSeen != r) {  // (atelier6) in a take: what comes next is another
			seq.recForget();
			recKept = -1;
		}
		while (seqUndoSeen != u) {
			seqUndoSeen++;
			if (seqUndoN <= 0)
				continue;
			seqUndoHead = (seqUndoHead + kSeqUndo - 1) % kSeqUndo;
			seqUndoN--;
			const SeqSnap& was = seqUndoBuf[seqUndoHead];
			if (seqRedoN < kSeqUndo)
				seqRedoBuf[seqRedoN++] = seqSnapNow(was.idx, was.patternOnly);
			seqSnapPut(was);
		}
		while (seqRedoSeen != r) {
			seqRedoSeen++;
			if (seqRedoN <= 0)
				continue;
			const SeqSnap& to = seqRedoBuf[--seqRedoN];
			seqUndoBuf[seqUndoHead] = seqSnapNow(to.idx, to.patternOnly);
			seqUndoHead = (seqUndoHead + 1) % kSeqUndo;
			seqUndoN = seqUndoN < kSeqUndo ? seqUndoN + 1 : kSeqUndo;
			seqSnapPut(to);
		}
	}
	/// A patch read: the worker's Undo is empty, so is this one.
	void seqUndoReset() {
		seqUndoN = seqRedoN = 0;
		recOn = false;  // (atelier6)
		recKept = -1;
		seqUndoSeen = at->seqUndos.load(std::memory_order_acquire);
		seqRedoSeen = at->seqRedos.load(std::memory_order_acquire);
	}
	/// A publication of the worker took the sound's values over the locks of the step playing: again.
	void locksAgain() {
		for (int k = 0; k < 8; k++)
			if (lockedNow[k] >= 0)
				refreshLock(k, baseOf(lockedNow[k]));
	}
	// --- (lot2012 atelier3) the locks of a step ------------------------------------------------
	/// The ONDE param on encoder `i` of the page open (-1: none, or a page of ATELIER's own).
	int lockParam(int i) const {
		if (devPage == 0 || cvPage())
			return -1;
		const int id = ondeId(i);
		if (id < 0)
			return -1;
		const int p = eng().pageParam(id);
		return p >= 0 && p < onde::P_COUNT ? p : -1;
	}
	static float lockReal(int p, float v) {
		return onde::lockReal(p, v);
	}
	/// A step held + an encoder of a page: that setting locked on the step (Delete:
	/// the lock off; Fixed Length: the lock's condition). Heard at once.
	void lockTurn(int p, int delta, bool fine) {
		atelier::SeqStep& st = seq.now().s[heldStep];
		heldUsed = true;
		const onde::ParamDef& d = onde::params()[p];
		const int l = st.locks.find(p);
		if (deleteHeld) {
			if (l >= 0) {
				seqTouch();
				st.locks.remove(p);
				guide.say("STEP %d: %.8s unlocked", heldStep + 1, d.name);
			}
			return;
		}
		if (fixedHeld) {
			if (l < 0)
				return;
			seqTouch();
			st.locks.cond[l] = static_cast<uint8_t>(machine::nudgeStepped(st.locks.cond[l], delta > 0 ? 1 : -1, 0, core::kTrigConds - 1));
			guide.say("STEP %d %.8s: %s", heldStep + 1, d.name, st.locks.cond[l] ? core::trigCondName(st.locks.cond[l]) : "always");
			return;
		}
		const float span = d.hi - d.lo > 0.f ? d.hi - d.lo : 1.f;
		float v = core::stepPlay(onde::lockNorm(p, baseOf(p)), st.locks.get(p, onde::lockNorm(p, baseOf(p))));
		const atelier::Jump j = atelier::jumpOf(p, static_cast<int>(std::lround(lockReal(p, v))), delta, fine);  // (atelier6)
		if (j.to >= 0)
			v = onde::lockNorm(p, static_cast<float>(j.to));
		else if (onde::isFiltType(p))  // (corrfiltres) the list of before keeps its places
			v = onde::lockNorm(p, onde::lockReal(p, v) + (delta > 0 ? 1.f : -1.f));
		else if (d.stepped)
			v += static_cast<float>(delta > 0 ? 1 : -1) / span;
		else
			v += static_cast<float>(delta) * (fine ? 0.001f : 0.01f);
		auto to = st.locks;
		if (!to.set(p, core::stepStore(onde::lockNorm(p, baseOf(p)), v, d.stepped))) {
			guide.say("LOCKS: eight on this step already");
			return;
		}
		if (std::memcmp(&to, &st.locks, sizeof(to))) {  // at its end: no empty entry of Undo
			seqTouch();
			st.locks.set(p, core::stepStore(onde::lockNorm(p, baseOf(p)), v, d.stepped));
		}
		lockHear(p, st.locks.get(p, v));
		if (j.to >= 0)
			sayJump(p, j);
	}
	/// Param `p` played at `x` until the next step.
	void lockHear(int p, float x) {
		int* free = nullptr;
		for (int& q : lockedNow)
			if (q == p)
				free = &q;
		for (int& q : lockedNow)
			if (!free && q < 0) {
				free = &q;
				lockedBase[&q - lockedNow] = eng().v[p];
				lockedMoved[&q - lockedNow] = !fade.active() && static_cast<int32_t>(at->shown().serial - at->postedN.load(std::memory_order_relaxed)) < 0;
			}
		if (!free)
			return;
		*free = p;
		lockedStored[free - lockedNow] = x;
		x = lockReal(p, core::stepPlay(onde::lockNorm(p, baseOf(p)), x));
		lockedVal[free - lockedNow] = x;
		eng().v[p] = x;
	}
	/// The locks of the step before released (the sound's values back), those of `st` played.
	void applyLocks(const atelier::SeqStep* st) {
		for (int& q : lockedNow)
			if (q >= 0) {
				const float base = baseOf(q);
				eng().v[q] = base;
				q = -1;
			}
		if (!st)
			return;
		for (int l = 0; l < st->locks.kMax; l++) {
			const int p = st->locks.id[l];
			if (p < 0 || p >= onde::P_COUNT)
				continue;
			if (st->locks.cond[l] && !core::trigCondPasses(st->locks.cond[l], seq.loop, seq.fill, seq.pre, false))
				continue;
			lockHear(p, st->locks.value[l]);
		}
	}
	void stepDown(int st, int vel) {
		if (dupHeld) {  // (atelier6)
			dupStepAt(st);
			return;
		}
		atelier::SeqStep& s = seq.now().s[st];
		if (deleteHeld) {
			if (s.on() || s.tie) {
				seqKeep();  // (lot2012 atelier4)
				s.clear();
			}
			return;
		}
		if (heldStep >= 0 && st > heldStep) {  // (lot2012 atelier4) a step held + a step further: TIE up to there
			atelier::Pattern& pt = seq.now();
			bool all = true;
			for (int k = heldStep + 1; k <= st; k++)
				all = all && pt.s[k].tie;
			seqTouch();
			for (int k = heldStep + 1; k <= st; k++) {
				if (all)
					pt.s[k].tie = 0;  // tied already: untied
				else {
					pt.s[k].clear();
					pt.s[k].tie = 1;
				}
			}
			heldUsed = true;
			guide.say(all ? "UNTIE %d-%d" : "TIE %d > %d", heldStep + 1, st + 1);
			return;
		}
		heldStep = lastStep = st;
		heldUsed = false;
		seqKept = false;  // (lot2012 atelier4) a new gesture
		heldWasOn = s.on() || s.tie;
		heldPen = !heldWasOn;
		if (!s.on() && !s.tie) {
			seqTouch();
			s.note[0] = static_cast<int8_t>(pen);
			s.vel = static_cast<uint8_t>(vel < 1 ? 1 : vel);
			heldUsed = true;  // written: its release keeps it
		}
	}
	void stepUp(int st) {
		if (st != heldStep)
			return;
		if (heldWasOn && !heldUsed) {
			seqTouch();
			seq.now().s[st].clear();
		}
		heldStep = -1;
		seqKept = false;
	}
	// --- (lot2012 arp) the arpeggiator of the keyboard -----------------------------------------
	struct ArpSink : arp::NoteSink {
		Surface* s = nullptr;
		void sinkOn(int note, int velocity) override { s->at->noteOn(note, velocity); }
		void sinkOff(int note) override { s->at->noteOff(note); }
	};
	ArpSink arpSink() {
		ArpSink k;
		k.s = this;
		return k;
	}
	/// A key of the pads: to the arpeggio when it is on, to the voices otherwise.
	void keyOn(int k, int v) {
		if (arpA.on)
			arpA.press(k, v);
		else
			at->noteOn(k, v);
	}
	void keyOff(int k) {
		if (arpA.on)
			arpA.release(k);
		else
			at->noteOff(k);
	}
	void arpSwitch(bool on) {
		if (arpA.on == on)
			return;
		ArpSink sk = arpSink();
		arpA.stop(sk);
		arpA.clear();
		for (bool& b : seqArpKey)  // the sequence's keys went with clear(): its next step finds the new way
			b = false;
		for (int8_t k : padKey)  // the keys held move between the voices and the arpeggio
			if (k >= 0) {
				if (on)
					at->noteOff(k);
				else
					at->noteOn(k, 100);
			}
		for (const Linked& l : linked)  // (souris) and those another machine holds
			if (l.down && on)
				at->noteOff(l.key);
			else if (l.down)
				at->noteOn(l.key, 100);
		arpA.on = on;
		if (on)
			for (int8_t k : padKey)
				if (k >= 0)
					arpA.press(k, 100);
		for (Linked& l : linked) {
			l.arp = on && l.down && arpA.find(l.key) < 0;
			if (l.arp)
				arpA.press(l.key, 100);
		}
	}

	// --- (souris) the notes of another machine: CHANT, CHORDS beside it, a line it follows ------
	struct Linked {
		bool down = false;  // its gate is up, on `key`
		bool arp = false;   // it gave that key to the arpeggio (the hand had not)
		int key = -1;
		uint16_t serial = 0;
		float volts = 0.f;
	} linked[core::kLinkVoices];
	bool padHolds(int k) const {
		for (int8_t p : padKey)
			if (p == k)
				return true;
		return false;
	}
	/// The voice of `l` is its own: no pad, no other voice of the link holds the same key.
	bool ownVoice(const Linked& l) const {
		for (const Linked& o : linked)
			if (&o != &l && o.down && o.key == l.key)
				return false;
		return !arpA.on && !padHolds(l.key);
	}
	void linkOn(Linked& l, int k, int vel) {
		l.down = true;
		l.key = k;
		l.arp = arpA.on && arpA.find(k) < 0;
		if (l.arp) {
			const bool latch = arpA.latch;
			arpA.latch = false;  // HOLD is the hand's: what it kept stays, a note given here ends
			arpA.press(k, vel);
			arpA.latch = latch;
		}
		else if (!arpA.on)
			at->noteOn(k, vel);
	}
	void linkOff(Linked& l) {
		if (l.arp && !padHolds(l.key)) {
			const int i = arpA.find(l.key);
			if (i >= 0)
				arpA.remove(i);
		}
		else if (!l.arp && ownVoice(l))
			at->noteOff(l.key);
		l.down = l.arp = false;
	}
	/// What the link says, every sample, as keys (through the arpeggio when it is on). A note that numbers
	/// itself starts at a new number; its pitch that moves under the same one, or a slide, is a glide.
	void linkNotes(bool driven, const core::NoteFrame& f) {
		for (int ch = 0; ch < core::kLinkVoices; ch++) {
			Linked& l = linked[ch];
			if (!driven || ch >= f.channels || f.gate[ch] < 1.f) {
				if (l.down)
					linkOff(l);
				continue;
			}
			const float volts = std::isfinite(f.pitch[ch]) ? f.pitch[ch] : 0.f, semis = 60.f + 12.f * volts;
			const int k = std::max(0, std::min(127, static_cast<int>(std::lround(semis))));
			const uint16_t id = f.serial[ch];
			bool strike = !l.down || (id ? id != l.serial && !f.slide[ch] : k != l.key);
			if (!strike && k != l.key && std::fabs(semis - static_cast<float>(l.key)) > 0.75f) {
				if (ownVoice(l) && at->keyDown[l.key] && at->slideTo(l.key, k, at->lastVel))
					l.key = k;
				else
					strike = std::fabs(volts - l.volts) < 1e-5f;  // where the glide ends
			}
			if (strike) {
				if (l.down)
					linkOff(l);
				const float vel = std::isfinite(f.vel[ch]) ? f.vel[ch] : 0.8f;
				linkOn(l, k, std::max(1, std::min(127, static_cast<int>(std::lround(127.f * vel)))));
			}
			l.serial = id;
			l.volts = volts;
		}
	}
	void arpApply(const arp::ArpSettings& s) {
		arpSwitch(s.on);
		arpA.mode = s.mode;
		arpA.rate = s.rate;
		arpA.gate = s.gate;
		arpA.octaves = s.octaves < 1 ? 1 : (s.octaves > 3 ? 3 : s.octaves);
		arpA.setLatch(s.latch);
		arpA.pat = s.pat;
	}
	/// The patch's text (absent or not one: off, the defaults).
	void arpLoad(const char* now) {
		arp::ArpSettings s;
		if (!s.read(now ? now : ""))
			s = arp::ArpSettings();
		arpApply(s);
	}
	void turnArp(int i, int delta, bool fine) {
		if (i == 7)
			return;
		if (firstOfRun(4300 + i))  // one Undo a run of turns, as the sequence's
			seqKeep();
		if (i == 0) {
			if ((delta > 0) != arpA.on) {
				arpSwitch(delta > 0);
				guide.say(arpA.on ? "ARP ON: hold keys (PLAY)" : "ARP OFF");
			}
			return;
		}
		if (arp::arpPageTurn(arpA, i, delta, fine, arp::ARP_MODES, static_cast<uint32_t>(style * 7919) ^ (arpDice++ * 0x9E37u))) {
			char v[16];
			arp::arpPageValue(arpA, i, v, sizeof(v));
			guide.say("ARP %s: %s", arp::kArpPageLabels[i], v);
		}
	}
	/// Clock stopped (each block of `dt` s): the arpeggio on its own clock, at `bpm`.
	void arpIdle(float dt, float bpm, const Context& c) {
		if (!arpA.on || dt <= 0.f)
			return;
		ArpSink sk = arpSink();
		arpA.swing = c.swing;
		arpFree.sample(bpm, 1.f / dt, [&](int64_t t) { arpA.onTick(t, sk); });
	}

	// (2026-12-21) The sequence through the arpeggio when it is on: a step of Clip
	// sounds as the same key held on the pads does (before: the arpeggio took the
	// pads only, a step played its bare note). A key the sequence gave to the
	// arpeggio is taken back from it, whatever ARP became meanwhile.
	bool seqArpKey[128] = {};
	void seqNoteOn(int k, int v) {
		if (arpA.on && k >= 0 && k < 128) {
			arpA.press(k, v);
			seqArpKey[k] = true;
		}
		else
			at->noteOn(k, v);
	}
	void seqNoteOff(int k) {
		if (k >= 0 && k < 128 && seqArpKey[k]) {
			seqArpKey[k] = false;
			arpA.release(k);
		}
		else
			at->noteOff(k);
	}
	int64_t meterOriginSeen = 0;  // (lot2012 mesure2b) the meter's origin last seen (Core)
	/// (lot2012 mesure2b) An empty pattern's length: a bar of the rack's meter at 1/16
	/// (16 in 4/4, as before; 12 in 3/4 and 6/8, 24 in 12/8).
	static int barLen() { return core::metergen::barLength(16, atelier::kSeqSteps); }
	std::atomic<bool> rejoin{false};  // a pattern of another length or RATE was read (the patch, a Set) while it plays
	/// The clock ran before the pattern came (a machine added, a Set read), or it went back: the
	/// step under way at tick `t` of its bar, so that the next one falls where it is written.
	/// From a bar line (Play): step 1, as ever.
	void joinBar(int64_t t, float swing) {
		rejoin.store(false, std::memory_order_relaxed);
		if (seq.pos >= 0) {
			if (recOn)
				seq.recFlush();
			seq.allOff([&](int k) { seqNoteOff(k); });
		}
		const int rt = atelier::kRateTicks[seq.rate < 0 || seq.rate >= atelier::kRates ? 1 : seq.rate], len = std::max(1, static_cast<int>(seq.now().len));
		const int64_t step = t / rt;
		const int delay = rt == machine::kTicksPerStep ? core::swingTicks(step, swing) : 0;
		const int64_t begun = static_cast<int>(t % rt) > delay ? step : step - 1;  // the last step begun (Seq::onTick's rule)
		const int64_t first = (core::meter::barStart(t) + rt - 1) / rt;
		seq.loop = 0;
		seq.rtWas = 0;
		seq.pos = begun < first || (begun + 1) * rt >= core::meter::nextBar(t) ? -1 : static_cast<int>((begun - first) % len);
	}
	bool fillHand = false, rackFill = false;  // FILL: Shift + Accent held, the rack's (Session, Accent)
	bool appRest = false;  // SEQ OFF on its page: the steps rest, the keys and the arpeggio go on
	void tick(int64_t t, const Context& c) {
		penKey.follow(c.scale, c.root, &pen, 1);
		if (appRest) {
			if (seq.pos >= 0) {
				seq.stop([&](int k) { seqNoteOff(k); });
				applyLocks(nullptr);
			}
			if (fade.active())
				fadeApply();
			ArpSink sk = arpSink();
			arpA.swing = c.swing;
			arpA.onTick(t, sk);
			return;
		}
		// (lot2012 mesure2b) The meter changed on this bar line (Core): the pattern starts
		// again on it, step 1 on the new meter's first bar (a 4/4 never changed: never).
		{
			const int64_t o = core::meter::current().origin;
			if (o != meterOriginSeen) {
				meterOriginSeen = o;
				if (t == o && o > 0 && seq.pos >= 0)
					seq.pos = seq.now().len - 1;  // the next step is the first (a pattern queued starts there)
			}
		}
		if (seq.pos < 0 || t <= seq.clock || rejoin.load(std::memory_order_relaxed))
			joinBar(t, c.swing);
		if (seq.pos >= 0 && t > seq.clock + 1) {  // switched off meanwhile: it goes on where it would be
			seq.allOff([&](int k) { seqNoteOff(k); });
			seq.skipped = true;
		}
		// The sequence first: its step's key is in the arpeggio when the arpeggio reads its own grid.
		seq.fill = fillHand || rackFill;
		const int before = seq.cur;
		seq.onTick(t, c.swing, [&](int k, int v) { seqNoteOn(k, v); }, [&](int k) { seqNoteOff(k); }, [&](const atelier::SeqStep* st) { applyLocks(st); },
		           [&](int from, int to, int v) { return arpA.on ? false : at->slideTo(from, to, v); });  // (lot2012 atelier4) SLIDE (none through the arpeggio)
		if (before != seq.cur) {
			soundRecall(seq.cur);
			if (recOn)
				seq.recFlush(seq.cur);  // (atelier6) the keys held from the pattern before end there
		}
		if (fade.active())
			fadeApply();
		{  // (lot2012 arp) the arpeggio of the keyboard, on Core's clock and swing
			ArpSink sk = arpSink();
			arpA.swing = c.swing;
			arpA.onTick(t, sk);
		}
	}
	/// Core's PANIC: the voices and the arpeggio's keys let go (ARP, its Hold and the pattern stay).
	void panic() {
		seq.allOff([&](int k) { seqNoteOff(k); });
		ArpSink sk = arpSink();
		arpA.stop(sk);
		arpA.clear();
		for (bool& b : seqArpKey)
			b = false;
		at->eng->kill();
		for (bool& d : at->keyDown)
			d = false;
		at->heldN = 0;
	}
	void transportStopped() {
		if (recOn) {  // (atelier6) the take ends, Record stays armed
			seq.recFlush();
			recKept = -1;
		}
		seq.stop([&](int k) { seqNoteOff(k); });
		applyLocks(nullptr);  // (lot2012 atelier3)
	}

	// --- events --------------------------------------------------------------------------------
	void lower(int i, bool shift = false) {
		if (devPage > 0) {
			nav.press(kTabs, i);
			devPage = nav.shown;
			return;
		}
		switch (i) {
			case L_PLAY: view = V_PLAY; break;
			case L_SEQ: view = V_SEQ; break;
			case L_DRAW:  // (lot2012 atelier3) CURVE A, CURVE B, then TABLE (DRAWN)
				if (view == V_DRAW)
					drawCurve = (drawCurve + 1) % 3;
				view = V_DRAW;
				if (drawTable()) {
					drawLocal = at->shown().s.drawn;
					drawPage = 0;
					guide.say("DRAW: TABLE (DRAWN)");
				}
				else
					guide.say("DRAW: CURVE %c", drawCurve ? 'B' : 'A');
				break;
			case L_GEN:
				if (deleteHeld)  // (atgen)
					initPress();
				else if (shift)  // its settings; New and Shift + New leave the page up
					devicePage(kTabs.page(core::TAB_PLUS, kSubGen));
				else
					genPress();
				break;
			case L_MUTATE: mutatePress(); break;
			case L_LIBERTE: libertePress(); break;
			case L_SEND: sendPress(); break;
			case L_RENDER:
				post(atelier::A_RENDER, renderKey, renderLen);
				guide.say("RENDER %.1f s...", static_cast<double>(renderLen));
				break;
			default: break;
		}
	}
	// --- (lot2012 atelier3) DRAW TABLE: the table DRAWN on the pads ---------------------------
	bool drawTable() const { return view == V_DRAW && drawCurve == 2; }
	int drawPages() const { return drawLocal.kind[drawFrame] == atelier::DK_HARM ? atelier::kDrawHarm / 8 : drawLocal.points() / 8; }
	/// A harmonic's level on the rows: row 0 off, rows 1-7 = -36 dB .. 0 dB by 6 dB.
	static float harmLevel(int row) { return row <= 0 ? 0.f : std::pow(10.f, static_cast<float>(row - (push::kPadRows - 1)) * 6.f / 20.f); }
	static int harmRow(float lv) {
		if (lv < 0.012f)
			return 0;
		const int r = static_cast<int>(std::lround(push::kPadRows - 1 + 20.f * std::log10(lv) / 6.f));
		return r < 1 ? 1 : (r > push::kPadRows - 1 ? push::kPadRows - 1 : r);
	}
	void drawTableAt(int row, int col) {
		atelier::Drawn& d = drawLocal;
		const int f = drawFrame, kind = d.kind[f], i = drawPage * 8 + col;
		float x;
		if (kind == atelier::DK_HARM) {
			if (i >= atelier::kDrawHarm)
				return;
			x = harmLevel(row);
			d.h[f][i] = x;
		}
		else {
			if (i >= d.points())
				return;
			x = -1.f + 2.f * static_cast<float>(row) / static_cast<float>(push::kPadRows - 1);
			d.w[f][i] = x;
		}
		const bool first = drawHeld == 0 && firstOfRun(3100 + f);
		drawHeld++;
		post(atelier::A_DRAWPT, i, x, static_cast<uint8_t>(f), static_cast<uint8_t>(kind), first);
	}
	void drawOp(int op, int arg = 0) { post(atelier::A_DRAWOP, arg, 0.f, static_cast<uint8_t>(op), static_cast<uint8_t>(drawFrame)); }
	/// Encoders of DRAW TABLE: 1 FRAME (A-D), 2 FRAMES (1-4 along Pos), 3 VIEW (WAVE <>
	/// HARM), 4 POINTS (16 / 32), 5 COPY > (the frame into the next), 6 FROM (OSC 1's
	/// shape at its place), 7 OSC 1's Table, 8 its Pos.
	void turnTable(int i, int delta, bool fine) {
		const int d = delta > 0 ? 1 : -1;
		switch (i) {
			case 0:
				drawFrame = machine::nudgeStepped(drawFrame, d, 0, atelier::kDrawFrames - 1);
				if (drawPage >= drawPages())
					drawPage = 0;
				guide.say("DRAWN: frame %c", 'A' + drawFrame);
				break;
			case 1: {
				const int n = machine::nudgeStepped(drawLocal.framesUsed(), d, 1, atelier::kDrawFrames);
				drawLocal.frames = static_cast<uint8_t>(n);
				drawOp(atelier::DO_FRAMES, n);
				break;
			}
			case 2:
				if (drawFire[0].turn(delta)) {
					drawLocal.flip(drawFrame);
					drawPage = 0;
					drawOp(atelier::DO_VIEW);
				}
				break;
			case 3: {
				const int n = d > 0 ? atelier::kDrawPts : 16;
				if (n != drawLocal.points()) {
					drawLocal.setPoints(n);
					drawPage = 0;
					drawOp(atelier::DO_POINTS, n);
				}
				break;
			}
			case 4:
				if (drawFire[1].turn(delta))
					drawOp(atelier::DO_COPY);
				break;
			case 5:
				if (drawFire[2].turn(delta))
					drawOp(atelier::DO_FROM);
				break;
			case 6: turnOnde(onde::oscP(0, onde::OP_TABLE), delta, fine); break;
			case 7: turnOnde(onde::oscP(0, onde::OP_POS), delta, fine); break;
			default: break;
		}
	}
	void tableColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		const atelier::Drawn& d = drawLocal;
		static const char* kNames[8] = {"Frame", "Frames", "View", "Points", "Copy >", "From", "Osc1 Tb", "Osc1 Pos"};
		std::snprintf(name, ns, "%s", kNames[i]);
		switch (i) {
			case 0: std::snprintf(value, vs, "%c%s", 'A' + drawFrame, drawFrame >= d.framesUsed() ? " off" : ""); break;
			case 1: std::snprintf(value, vs, "%d", d.framesUsed()); break;
			case 2: std::snprintf(value, vs, "%s", d.kind[drawFrame] == atelier::DK_HARM ? "HARM" : "WAVE"); break;
			case 3: std::snprintf(value, vs, "%d", d.points()); break;
			case 4: std::snprintf(value, vs, "%s", drawFrame + 1 < atelier::kDrawFrames ? "turn" : "--"); break;
			case 5: std::snprintf(value, vs, "OSC 1"); break;
			case 6: valueOf(onde::oscP(0, onde::OP_TABLE), value, vs); break;
			case 7: valueOf(onde::oscP(0, onde::OP_POS), value, vs); break;
			default: break;
		}
	}
	void drawAt(int row, int col) {
		const int p = (drawCurve ? onde::P_CURVEB : onde::P_CURVEA) + drawHalf * 8 + col;
		const float x = -1.f + 2.f * static_cast<float>(row) / static_cast<float>(push::kPadRows - 1);
		const bool first = drawHeld == 0 && firstOfRun(3000 + drawCurve);
		drawHeld++;
		eng().v[p] = x;
		post(atelier::A_DRAWN, p, x, 0, 0, first);
	}
	bool bendTouch = false;
	core::StripDose strip;  // (corrjeu) the strip alone = Snd M1
	bool stripTurns(float v) const { return bendTouch ? !core::stripAtRest(v) : strip.turns(v, baseOf(onde::P_M1)); }
	void stripTo(float v) {
		const float at1 = baseOf(onde::P_M1);
		if (strip.follow(v, at1) && v != at1)
			editParam(onde::P_M1, v);
		stripSay();
	}
	void stripSay() {
		guide.say(strip.caught || strip.last < 0.f ? "STRIP = Snd M1   %d%%" : "STRIP = Snd M1   slide to %d%%", static_cast<int>(std::lround(100.f * baseOf(onde::P_M1))));
	}
	void bendBy(float semis) { eng().handBend = semis; }
	void onEvent(const push::PushEvent& e, const Context& c) {
		penKey.follow(c.scale, c.root, &pen, 1);
		using T = push::PushEvent::Type;
		guide.onEvent(e, c.shift);
		switch (e.type) {
			case T::PadDown: {
				const int pad = e.row * push::kPadCols + e.col;
				if (e.note >= 0) {  // (clavier) a MIDI keyboard: its own note, whatever the pads show
					if (padKey[pad] >= 0) {
						seq.recOff(padKey[pad]);
						keyOff(padKey[pad]);
					}
					padKey[pad] = e.note;
					pen = e.note;
					recordKey(e.note, e.value, c.running);
					keyOn(e.note, e.value);
					break;
				}
				if (blendPage() && blendPad(e.row, e.col, c.shift))  // (1.4)
					break;
				if (imagePage() && imagePad(e.row, e.col, c.shift))  // (1.6)
					break;
				if (cvPage() && e.row == core::kModPadRow) {
					modPadDown(e.col);
					break;
				}
				if (drawTable()) {
					padDraw |= uint64_t(1) << pad;
					drawTableAt(e.row, e.col);
					break;
				}
				if (view == V_DRAW) {
					padDraw |= uint64_t(1) << pad;
					drawAt(e.row, e.col);
					break;
				}
				if (view == V_SEQ && !keyboardPad(e.row)) {
					const int st = core::stepAt(e.row, e.col, stepPage);
					if (st >= 0 && st < atelier::kSeqSteps) {
						const int was = heldStep;
						stepDown(st, e.value);
						if (heldStep != was || heldStep == st)
							heldPad = pad;
					}
					break;
				}
				const int k = keyAt(c, e.row, e.col);
				padKey[pad] = static_cast<int8_t>(k);
				pen = k;
				recordKey(k, e.value, c.running);  // (atelier6)
				keyOn(k, e.value);  // (lot2012 arp) through the arpeggio when it is on
				if (view == V_SEQ && heldStep >= 0) {
					atelier::SeqStep& st = seq.now().s[heldStep];
					seqTouch();  // (lot2012 atelier4)
					if ((!heldUsed && heldWasOn) || heldPen)
						for (int8_t& n : st.note)
							n = -1;
					heldPen = false;
					st.tie = 0;  // (lot2012 atelier4) a note on a TIE: a step of its own
					st.toggle(k);
					if (!st.on())
						st.note[0] = static_cast<int8_t>(k);
					heldUsed = true;
				}
				break;
			}
			case T::PadUp: {
				const int pad = e.row * push::kPadCols + e.col;
				// (atelier6) What the pad did when it went down decides, not the view shown now: a key
				// held from PLAY into DRAW kept sounding, a point or a step held stayed held.
				if (padDraw >> pad & 1u) {
					padDraw &= ~(uint64_t(1) << pad);
					drawHeld = drawHeld > 0 ? drawHeld - 1 : 0;
					break;
				}
				if (padKey[pad] >= 0) {
					seq.recOff(padKey[pad]);  // (atelier6) its length
					keyOff(padKey[pad]);  // (lot2012 arp)
					padKey[pad] = -1;
					break;
				}
				if (heldStep >= 0 && pad == heldPad) {
					if (view != V_SEQ || core::stepAt(e.row, e.col, stepPage) != heldStep)
						heldUsed = true;  // the view or the page turned meanwhile: the step is not erased
					stepUp(heldStep);
				}
				break;
			}
			case T::Encoder:
				if (notesPage())  // (corrlis)
					noteTurn(static_cast<int>(e.encoder), e.delta, c);
				else
					encoder(static_cast<int>(e.encoder), e.delta, c.shift);
				break;
			case T::EncoderTouch:
				if (!e.down) {
					runLeft = 0.f;
					if (userPage() && static_cast<int>(e.encoder) == 1)
						userLoad();  // (lot2012 atelier3) the finger left FILE: loaded now
					for (core::EncFire& f : userFire)
						f.release();
					for (core::EncFire& f : drawFire)
						f.release();
				}
				liveTouch(static_cast<int>(e.encoder), e.down, c.shift);
				break;
			case T::StripTouch:  // (corrjeu) as RACINE: Shift + strip = the bend, two semitones each way, springing back
				bendTouch = e.down && c.shift;
				bendBy(0.f);
				runLeft = 0.f;  // a touch = one entry of Undo
				strip.up();
				if (e.down && !c.shift) {  // alone: the dose of Snd M1
					strip.down();
					stripSay();
				}
				break;
			case T::Strip:
				if (bendTouch)
					bendBy(4.f * (std::max(0.f, std::min(1.f, e.strip)) - 0.5f));
				else if (strip.touched)
					stripTo(e.strip);
				break;
			case T::LowerButton:
				if (e.down)
					lower(e.index, c.shift);
				break;
			case T::SceneButton:
				if (e.down)  // (atgen)
					sceneDown(e.index, c.shift);
				else
					sceneUp(e.index);
				break;
			case T::Button:
				button(e.button, e.down, c);
				break;
			default:
				break;
		}
	}
	void button(push::Button b, bool down, const Context& c) {
		using B = push::Button;
		if (b == B::Delete) {
			deleteHeld = down;
			unlink.release();
			return;
		}
		if (b == B::Duplicate) {  // (atgen) + scene: a copy
			dupHeld = down;
			dupStep = -1;
			if (!down)
				dupFrom = -1;
			else if (view == V_SEQ && heldStep >= 0) {  // (atelier6) a step held already: that one
				heldUsed = true;
				dupStepAt(heldStep);
			}
			return;
		}
		if (b == B::FixedLength) {  // (lot2012 atelier3) held + a step held + a locked setting: its condition
			fixedHeld = down;
			return;
		}
		if (b == B::Accent) {  // Shift + Accent held = FILL, as everywhere
			fillHand = down && c.shift;
			if (fillHand)
				guide.say("FILL");
			return;
		}
		if (!down)
			return;
		switch (b) {
			case B::New:
				if (c.shift)
					genPress();
				else if (deleteHeld)
					anchorPress();  // (fus2312) as every machine; LIBERTE: its button of the lower row
				else
					mutatePress();
				break;
			case B::Undo:
				post(c.shift ? atelier::A_REDO : atelier::A_UNDO);
				if ((c.shift ? at->shown().redos : at->shown().undos) > 0)
					undoMoves++;
				if (strip.touched) {
					strip.down();
					runLeft = 0.f;
				}
				break;
			case B::Double: doublePress(); break;  // (atelier6)
			case B::In:
			case B::Out: elementStep(b == B::Out ? 1 : -1); break;
			case B::Record: recordPress(c.running); break;
			// (2026-12-22) Clip = the steps, Note = the keys, as on RACINE (Core closed
			// the page before Note; Clip closes it here): SEQ was on its lower button only.
			case B::Clip:
				devicePage(0);
				view = V_SEQ;
				guide.say("SEQ: steps, keys  Note = PLAY");
				break;
			case B::Note:
				if (view == V_SEQ)
					view = V_PLAY;
				break;
			case B::OctaveUp:
			case B::OctaveDown:
				octave = std::max(-3, std::min(3, octave + (b == B::OctaveUp ? 1 : -1)));
				guide.say("OCTAVE: %+d", octave);  // (corrjeu)
				break;
			case B::Left:
			case B::Right:
				if (view == V_SEQ) {
					const int p = core::arrowPage(b, c.shift, stepPage, stepPages());
					if (p >= 0)
						stepPage = p;
				}
				else if (drawTable()) {
					const int n = drawPages();
					drawPage = b == B::Right ? (drawPage + 1 < n ? drawPage + 1 : n - 1) : (drawPage > 0 ? drawPage - 1 : 0);
				}
				else if (view == V_DRAW)
					drawHalf = b == B::Right ? 1 : 0;
				break;
			default: break;
		}
	}
	/// Time passes (a block of `dt` seconds): the guide, the runs of the encoders, what the worker said.
	void advance(float dt) {
		owedStep(dt);  // (corrmod)
		guide.advance(dt);
		if (core::SendTo t; sendAsk.take(sendAskSeen, t))  // (1.7) chosen on its page
			sendChoose(t);
		if (sceneBtn >= 0)
			sceneHeldFor += dt;
		if (runLeft > 0.f && !strip.caught)
			runLeft -= dt;
		const uint32_t n = at->saidN.load(std::memory_order_acquire);
		if (n != saidSeen) {
			char t[40];
			std::memcpy(t, at->saidText, sizeof(t));
			t[sizeof(t) - 1] = 0;
			if (at->saidN.load(std::memory_order_acquire) == n) {
				saidSeen = n;
				guide.say("%s", t);
			}
		}
		if (stepPage >= stepPages())
			stepPage = 0;
		// (lot2012 atelier3) USER: the file turned loaded when the encoder stops; the
		// name the worker gives; what the shelf says (a file refused, missing).
		// (lot2012 atelier3) DRAW TABLE: the worker's drawing once it holds every ask posted
		if (drawTable() && drawHeld == 0 && static_cast<int32_t>(at->shown().serial - at->postedN) >= 0)
			drawLocal = at->shown().s.drawn;
		if (userTurned && (userWait -= dt) <= 0.f)
			userLoad();
		if (userShowLeft > 0.f)
			userShowLeft -= dt;
		if (blendLeft > 0.f && (blendLeft -= dt) <= 0.f)  // (1.4)
			blendAt[0] = blendAt[1] = -1;
		if (const uint32_t tn = at->blend.titleN.load(std::memory_order_acquire); tn != blendTitleSeen) {
			blendTitleSeen = tn;
			if (blendPage()) guide.say("%.16s + %.16s", at->blend.title[0], at->blend.title[1]);
		}
		const uint32_t fn = at->fileN.load(std::memory_order_acquire);
		if (fn != fileSeen) {
			std::memcpy(fileShown, at->fileText, sizeof(fileShown));
			fileShown[sizeof(fileShown) - 1] = 0;
			if (at->fileN.load(std::memory_order_acquire) == fn)
				fileSeen = fn;
		}
		neurotable::News nw;
		while (at->shelf->news.pop(nw))
			if (nw.why != neurotable::W_OK)
				guide.say("U%d %.12s: %s", nw.slot + 1, nw.name, neurotable::whyText(nw.why));
	}
	void releaseAll() {
		bendTouch = false;
		strip.up();
		bendBy(0.f);
		recordOff();  // (atelier6) another machine in hand: the pads write nothing when it comes back
		dupStep = -1;
		for (int8_t& k : padKey)
			if (k >= 0) {
				keyOff(k);  // (lot2012 arp) HOLD keeps the arpeggio's notes
				k = -1;
			}
		heldSrc = heldStep = -1;
		sceneBtn = dupFrom = dupBtn = -1;
		dupHeld = false;
		drawHeld = 0;
		padDraw = 0;
		deleteHeld = fixedHeld = false;
		fillHand = false;
		mod.learning = -1;
		liveSet.learning = -1;
		liveSet.untouch();
		guide.release();
	}

	// --- the display -----------------------------------------------------------------------------
	void encoderText(int i, char* name, size_t ns, char* value, size_t vs) const {
		name[0] = value[0] = 0;
		if (vlfoPage() && i == kEncLfo) {  // (atelier6)
			std::snprintf(name, ns, "LFO");
			std::snprintf(value, vs, "%d / %d", lfoSel + 1, onde::kLfosAll);
			return;
		}
		if (notesPage()) {  // (corrlis)
			noteColumn(i, name, ns, value, vs);
			return;
		}
		if (view == V_SEQ && heldStep >= 0 && lockParam(i) >= 0) {  // (lot2012 atelier3) the step's lock
			const int p = lockParam(i);
			const atelier::SeqStep& st = seq.now().s[heldStep];
			std::snprintf(name, ns, "%s", onde::params()[p].name);
			const int l = st.locks.find(p);
			if (l < 0)
				std::snprintf(value, vs, "--");
			else if (fixedHeld)
				std::snprintf(value, vs, "%s", st.locks.cond[l] ? core::trigCondName(st.locks.cond[l]) : "always");
			else {
				char b[24];
				eng().textOf(p, lockReal(p, core::stepPlay(onde::lockNorm(p, baseOf(p)), st.locks.value[l])), b, sizeof(b));
				core::offsetColumn(b, sizeof(b), st.locks.value[l]);
				std::snprintf(value, vs, core::hasOffset(st.locks.value[l]) ? "%s" : "L%s", b);
			}
			return;
		}
		if (view == V_SEQ && heldStep >= 0) {
			const atelier::SeqStep& st = seq.now().s[heldStep];
			std::snprintf(name, ns, "%s", kStepNames[i]);
			if (i == 0)
				std::snprintf(value, vs, "%s%d", st.on() ? theory::noteName(st.note[0] % 12) : "--", st.on() ? st.note[0] / 12 - 1 : 0);
			else if (i == 1)
				std::snprintf(value, vs, "%d", st.vel);
			else if (i == 2)
				std::snprintf(value, vs, "%d/4", st.gate);
			else if (i == 3)
				std::snprintf(value, vs, "%d %%", st.prob);
			else if (i == 4)
				std::snprintf(value, vs, "%s", st.cond ? core::trigCondName(st.cond) : "always");
			else if (i == 7)  // (lot2012 atelier4)
				std::snprintf(value, vs, "%s", st.slide ? "ON" : "off");
			return;
		}
		if (devPage == 0 && drawTable() && !cvPage()) {  // (lot2012 atelier3)
			tableColumn(i, name, ns, value, vs);
			return;
		}
		const int t = tab();
		if (t == core::TAB_FX) {
			const onde::FxState& fx = at->shown().s.fx;
			if (sub() >= kSubFxSet) {  // (atelier fx)
				const core::InsertState& sl = fx.slot[sub() - kSubFxSet];
				if (sl.fx != core::IFX_NONE)
					core::insertColumn(sl, 1, i, name, ns, value, vs);
				else if (i == 0) {
					std::snprintf(name, ns, "FX %d", sub() - kSubFxSet + 1);
					std::snprintf(value, vs, "none");
				}
				return;
			}
			if (i < onde::kFxSlots && sub() == kSubFxMix) {
				std::snprintf(name, ns, "Mix %d", i + 1);
				const core::InsertState& sl = fx.slot[i];
				if (sl.fx == core::IFX_NONE)
					std::snprintf(value, vs, "--");
				else
					std::snprintf(value, vs, "%d %%", static_cast<int>(std::lround(sl.mix * 100.f)));
			}
			else if (i < onde::kFxSlots) {
				std::snprintf(name, ns, "FX %d", i + 1);
				const core::InsertState& sl = fx.slot[i];
				std::snprintf(value, vs, "%s", sl.fx == core::IFX_NONE ? "--" : core::kInsertSpecs[sl.fx].name);
			}
			else if (sub() == kSubFxMix) {  // (corrlis)
				std::snprintf(name, ns, "%s", i == 6 ? "Duck" : "Release");
				duckText(i - 6, at->duckNow[i - 6], value, vs);
			}
			else if (i == 6) {
				std::snprintf(name, ns, "%s", onde::params()[onde::P_FXMIX].name);
				eng().valueText(onde::P_FXMIX, value, vs);
			}
			return;
		}
		if (t == core::TAB_PAS && sub() == kSubArp) {  // (lot2012 arp)
			std::snprintf(name, ns, "%s", arp::kArpPageLabels[i]);
			arp::arpPageValue(arpA, i, value, vs);
			return;
		}
		if (t == core::TAB_PAS) {
			std::snprintf(name, ns, "%s", kPasNames[i]);
			if (i == 0)
				std::snprintf(value, vs, "%d", seq.now().len);
			else if (i == 1)
				std::snprintf(value, vs, "%s", atelier::kRateNames[seq.rate]);
			else if (i == 2)
				std::snprintf(value, vs, "%+d st", seq.transpose);
			else if (i == 3)
				std::snprintf(value, vs, seq.queued >= 0 ? "%d>%d" : "%d", seq.cur + 1, seq.queued + 1);
			return;
		}
		if (t == core::TAB_PLUS && sub() == kSubOptions) {
			if (i < atelier::kOpts) {
				std::snprintf(name, ns, "%s", kOptNames[i]);
				optText(i, at->optNow[i], value, vs);
			}
			return;
		}
		if (genPage()) {  // (atgen)
			genColumn(i, name, ns, value, vs);
			return;
		}
		if (blendPage()) {  // (1.4)
			blendColumn(i, name, ns, value, vs);
			return;
		}
		if (imagePage()) {  // (1.6)
			imageColumn(i, name, ns, value, vs);
			return;
		}
		if (keepPage()) {
			if (i < atelier::kKeeps) {
				std::snprintf(name, ns, "%s", atelier::kKeepNames[i]);
				std::snprintf(value, vs, "%s", genSet.keeps(i) ? "KEEP" : "off");
			}
			return;
		}
		if (t == core::TAB_MACHINE && sub() >= kSubTimes) {
			const int k = (sub() - kSubTimes) * push::kEncoders + i;
			std::snprintf(name, ns, "T%c%d", k < onde::kCurvePts ? 'A' : 'B', k % onde::kCurvePts + 1);
			timeText(at->ctNow[k / onde::kCurvePts][k % onde::kCurvePts], value, vs);
			return;
		}
		if (userPage()) {
			userColumn(i, name, ns, value, vs);
			return;
		}
		if (t == core::TAB_PLUS) {
			std::snprintf(name, ns, "%s", i == PE_STYLE ? core::families::styleFamily(atelier::kStyleNames[style])
			                                  : i == PE_FAMILY ? atelier::kGroupNames[atelier::groupOf(family)] : kPlusNames[i]);
			switch (i) {
				case PE_STYLE: std::snprintf(value, vs, "%s", atelier::kStyleNames[style]); break;
				case PE_FAMILY: std::snprintf(value, vs, "%s", atelier::kFamilyNames[family]); break;
				case PE_MUTAMT: std::snprintf(value, vs, "%d %%", static_cast<int>(std::lround(mutAmt * 100.f))); break;
				case PE_HISTORY: std::snprintf(value, vs, "%d/%d", at->shown().hist ? history + 1 : 0, at->shown().hist); break;
				case PE_SEND: std::snprintf(value, vs, "%s", sendTo.brief); break;
				case PE_RKEY: std::snprintf(value, vs, "%s%d", theory::noteName(renderKey % 12), renderKey / 12 - 1); break;
				case PE_RLEN: std::snprintf(value, vs, "%.1f s", static_cast<double>(renderLen)); break;
				case PE_COST: std::snprintf(value, vs, "~%d %%", static_cast<int>(std::lround(costOf(eng().v)))); break;
				default: break;
			}
			return;
		}
		if (devPage == 0) {
			liveColumn(i, name, ns, value, vs);
			return;
		}
		const int id = ondeId(i);
		if (id < 0)
			return;
		const int p = eng().pageParam(id);
		if (p < 0 || p >= onde::P_COUNT)
			return;
		std::snprintf(name, ns, "%s", onde::params()[p].name);
		valueOf(id, value, vs);
	}
	void where(char* out, size_t n) const {
		if (tab() == core::TAB_FX && sub() >= kSubFxSet) {  // (atelier fx) the effect the page sets
			const int k = sub() - kSubFxSet;
			std::snprintf(out, n, "FX %d %s", k + 1, core::insertSpec(at->shown().s.fx.slot[k].fx).name);
		}
		else if (elementsOf(devPage) > 1)  // (atelier6) "OSC 2": what In / Out chose
			elementName(out, n);
		else if (tab() == core::TAB_AMPLI)  // (corrjeu) whose four settings these are
			std::snprintf(out, n, "AMP:%s", onde::kEnvPageNames[sub() < 0 || sub() >= onde::kEnvsAll ? 0 : sub()]);
		else if (devPage > 0)
			kTabs.title(devPage, out, n);
		else if (view == V_SEQ)
			std::snprintf(out, n, "SEQ P%d", seq.cur + 1);
		else if (drawTable())
			std::snprintf(out, n, "TABLE %c%d", 'A' + drawFrame, drawPage + 1);
		else if (view == V_DRAW)
			std::snprintf(out, n, "DRAW %c%d", drawCurve ? 'B' : 'A', drawHalf + 1);
		else
			std::snprintf(out, n, "PLAY");
	}
	void legend(core::Legend& l, bool shift) const {
		for (int i = 0; i < push::kRowButtons; i++)
			l.setLower(i, i == L_GEN && deleteHeld ? "INIT" : shift && i == L_GEN ? "GEN SET" : kLowerNames[i]);  // (atgen)
		for (int i = 0; i < push::kSceneButtons; i++)
		{  // (atgen) the pattern (tap) and the source (held + an encoder)
			const int p = session::buttonPattern(i);
			char n[12];
			std::snprintf(n, sizeof(n), "%s %s", session::sceneTag(p), slotState(p));
			l.setScene(i, n, onde::sourceName(kSrcBank[shift ? 1 : 0][i]));
		}
		std::snprintf(l.hint, sizeof(l.hint), "%s", shift ? "SHIFT+New=GEN  +strip=bend  +GEN=its page" : view == V_SEQ ? "Record=pads write  Double=x2  Dup+step+step=copy  Del+step=clear"
		                                                                                       : "scene tap=pattern held+turn=link  New=MUTATE  Clip=SEQ  strip=Snd M1");
	}
	void render(core::Canvas& cv, const Context& c) const {
		char ed[24], wh[24], badges[16] = "";
		const atelier::Atelier::Pub& sh = at->shown();
		std::snprintf(ed, sizeof(ed), "%s", atelier::kFamilyNames[sh.family]);
		where(wh, sizeof(wh));
		if (seq.pos >= 0)
			std::snprintf(badges, sizeof(badges), "%s", recOn ? "REC" : "SEQ");
		core::header(cv, "ATELIER", ed, wh, badges);
		if (heldSrc >= 0) {
			char b[24];
			std::snprintf(b, sizeof(b), "LINK %s", onde::sourceName(heldSrc));
			cv.setBlock(0, 2, b);
		}
		else
			cv.setBlock(0, 2, atelier::kStyleNames[sh.style]);
		for (int i = 0; i < push::kEncoders; i++) {
			char n[24], v[24];
			encoderText(i, n, sizeof(n), v, sizeof(v));
			n[7] = 0;
			v[push::kDisplayColumnWidth] = 0;
			cv.setColumn(1, i, n);
			cv.setColumn(2, i, v);
		}
		if (cvPage()) {
			if (cvOutPage())
				mod.drawOutPage(cv, modTable());
			else
				mod.drawInPage(cv, modTable());
		}
		if (blendPage() && !guide.saying()) {  // (1.4) what the pads do
			cv.setBlock(0, 2, "Pads A  B  BLEND ");
			cv.setBlock(0, 3, "WAV TK SWAP DICE ");
		}
		if (imagePage() && !guide.saying()) {  // (1.6)
			cv.setBlock(0, 2, "HEAR LOOP GEN MUT");
			cv.setBlock(0, 3, "UNDO REDO CLR WAV");
		}
		core::liveLearnLine(liveSet, cv);
		if (mod.learning >= 0 && mod.learning < core::kModSlots) {
			char t[40];
			mod.learnText(t, sizeof(t));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, std::strlen(t) > static_cast<size_t>(push::kDisplayBlockWidth) ? t + push::kDisplayBlockWidth : "");
		}
		if (devPage > 0) {
			core::drawTabs(cv, kTabs, devPage, ButtonColor::Amber, ButtonColor::Yellow);
			core::tabsLine(cv, kTabs, devPage);
		}
		else {
			for (int i = 0; i < push::kRowButtons; i++) {
				const bool viewOn = (i == L_PLAY && view == V_PLAY) || (i == L_SEQ && view == V_SEQ) || (i == L_DRAW && view == V_DRAW);
				cv.setLower(i, i <= L_DRAW ? (viewOn ? ButtonColor::Green : ButtonColor::Yellow) : ButtonColor::Amber, viewOn ? Led::Full : Led::Dim);
			}
			core::rowLine(cv, kLowerNames);
		}
		for (int i = 0; i < push::kSceneButtons; i++) {
			const int p = session::buttonPattern(i);  // (atgen) the patterns, coloured as RACINE's scenes
			if (sceneBtn == i && heldSrc >= 0 && sceneMute)
				cv.setScene(i, ButtonColor::Yellow, Led::Full);  // the source of a link
			else if (p == seq.queued)
				cv.setScene(i, ButtonColor::Green, Led::Blink);
			else if (p == seq.cur)
				cv.setScene(i, ButtonColor::Green, Led::Full);
			else
				cv.setScene(i, slotUsed(p) ? ButtonColor::Amber : ButtonColor::Off, Led::Dim);
		}
		renderPads(cv, c);
		if (cvPage())
			mod.drawPads(cv, cvOutPage(), kHue);
		if (blendPage())  // (1.4)
			blendPads(cv);
		if (imagePage())  // (1.6)
			imagePads(cv);
		machine::drawHeld(cv, push::Button::Delete, deleteHeld);
		machine::drawHeld(cv, push::Button::Duplicate, dupHeld);
		cv.setButton(push::Button::New, Led::Full);
		cv.setButton(push::Button::Record, !recOn ? Led::Dim : c.running ? Led::Blink : Led::Full);  // (atelier6)
		if (elementsOf(devPage) > 1) {
			cv.setButton(push::Button::In, Led::Dim);
			cv.setButton(push::Button::Out, Led::Dim);
		}
		cv.setButton(push::Button::Double, 2 * seq.now().len <= atelier::kSeqSteps ? Led::Dim : Led::Off);
		cv.setButton(push::Button::Undo, sh.undos > 0 ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Accent, fillHand || rackFill ? Led::Full : Led::Dim);
		cv.setButton(push::Button::OctaveUp, octave < 3 ? Led::Full : Led::Dim);
		cv.setButton(push::Button::OctaveDown, octave > -3 ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Clip, view == V_SEQ ? Led::Full : Led::Dim);  // (2026-12-22)
		if (view == V_SEQ)
			core::pageArrows(cv, stepPage, stepPages());
		else if (drawTable())
			core::pageArrows(cv, drawPage, drawPages());
		else if (view == V_DRAW)
			core::pageArrows(cv, drawHalf, 2);
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shift) { legend(l, shift); });
	}
	void keyPad(core::Canvas& cv, const Context& c, int row, int col) const {
		const int degree = theory::floorMod(col + kRowDegrees * row, c.scale->size);
		const int pad = row * push::kPadCols + col;
		bool inStep = false;
		if (view == V_SEQ && heldStep >= 0) {
			const int k = keyAt(c, row, col);
			for (int8_t n : seq.now().s[heldStep].note)
				inStep = inStep || n == k;
		}
		const PushColor pc = padKey[pad] >= 0 ? PushColor::White
		                     : inStep ? PushColor::Green
		                     : degree == 0 ? kHue
		                     : theory::isThirdOrFifth(*c.scale, degree) ? push::dim(kHue) : PushColor::DarkGrey;
		cv.setPad(row, col, pc);
	}
	void renderPads(core::Canvas& cv, const Context& c) const {
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				if (drawTable()) {
					const atelier::Drawn& d = drawLocal;
					const int f = drawFrame, i = drawPage * 8 + col;
					const PushColor hue = d.kind[f] == atelier::DK_HARM ? PushColor::Amber : PushColor::Green;
					if (d.kind[f] == atelier::DK_HARM) {
						const int vr = harmRow(d.h[f][i]);
						cv.setPad(row, col, vr > 0 && row == vr ? hue : vr > 0 && row < vr ? push::dark(hue) : PushColor::Off);
					}
					else {
						const int vr = i < d.points() ? static_cast<int>(std::lround((d.w[f][i] + 1.f) * 0.5f * (push::kPadRows - 1))) : -1;
						const int zero = (push::kPadRows - 1) / 2;
						const bool bar = vr >= 0 && ((row >= zero && row <= vr) || (row <= zero && row >= vr));
						cv.setPad(row, col, row == vr ? hue : bar ? push::dark(hue) : PushColor::Off);
					}
					continue;
				}
				if (view == V_DRAW) {
					const int p = (drawCurve ? onde::P_CURVEB : onde::P_CURVEA) + drawHalf * 8 + col;
					const int vr = static_cast<int>(std::lround((eng().v[p] + 1.f) * 0.5f * (push::kPadRows - 1)));
					const int zero = (push::kPadRows - 1) / 2;
					const bool bar = (row >= zero && row <= vr) || (row <= zero && row >= vr);
					cv.setPad(row, col, row == vr ? (drawCurve ? PushColor::Cyan : kHue) : bar ? push::dark(drawCurve ? PushColor::Cyan : kHue) : PushColor::Off);
					continue;
				}
				if (keyboardPad(row)) {
					keyPad(cv, c, row, col);
					continue;
				}
				const int st = core::stepAt(row, col, stepPage);
				const atelier::Pattern& pt = seq.now();
				core::StepLook look;
				look.inLength = st >= 0 && st < pt.len;
				if (st >= 0 && st < atelier::kSeqSteps) {
					const atelier::SeqStep& s = pt.s[st];
					look.note = s.on() || s.tie;  // (lot2012 atelier4) a TIE lit, half bright
				look.legato = s.tie || (st > 0 && pt.s[st - 1].slide && s.on());
					look.vel = s.vel;
					look.unsure = s.prob < 100 || s.cond;  // (lot2012 atelier3) a condition, the locks
					look.locked = s.locks.count() > 0;
					look.playhead = st == seq.readStep() || st == heldStep || st == dupStep;
					look.beat = seq.rate == 1 ? core::metergen::stepIsBeat(st, pt.len) : st % 4 == 0;  // (lot2012 mesure2b) at 1/16: the meter's beats
				}
				const push::PadState ps = core::stepColor(look, kHue);
				cv.setPad(row, col, ps.color, ps.anim, ps.color2);
			}
	}
	void status(char* out, size_t n) const {
		char wh[24];
		where(wh, sizeof(wh));
		std::snprintf(out, n, "%s %s, %s", atelier::kFamilyNames[at->shown().family], atelier::kStyleNames[at->shown().style], wh);
	}
};

}  // namespace pushatelier
