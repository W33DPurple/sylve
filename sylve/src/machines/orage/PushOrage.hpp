#pragma once
// Push ORAGE — the performance effects and the sound of the transitions,
// played from the Push. Pure C++17, no Rack dependency: tests/test_orage.cpp
// drives it with the host compiler; instruments/Orage.cpp is the Rack module.
//
// ORAGE sits on the master: what Push Core mixes goes through it (a cable from
// Core's Main out, or no cable at all: core/MasterInsert.hpp).
//
// The four modes of every machine (the unified charter, § 1; pad rows counted
// from the bottom, row 1 = the lowest):
// NOTE (the play page)
//   pads, rows 3-8   48 effects, a family a row (Params.hpp): hold = on, let
//                    go = off (a short release, a sixty-fourth note); Shift +
//                    pad = latched (again: off). Press harder = deeper;
//                    velocity = how fast it comes in (3 ms to a beat). Several
//                    at once go through the chain in a fixed order (FILTER >
//                    CUT > REPEAT > DESTROY > RISER > SPACE, or the two other
//                    orders of the ORDER button). Delete + pad = that effect's
//                    controls back to where they started.
//   pads, rows 1-2   (2026-11-04) THE FAVOURITES: sixteen of the 48 effects
//                    (kFavs), each the same effect as its pad above (v4
//                    balayage: or a VARIANT of it, kFavVar: SIREN UP, SIREN
//                    DN, TRILL, SHEPARD, SHEP DN, WHOOSH, its KIND forced
//                    while it plays, the knob untouched). The
//                    transitions moved to Clip (rows 2-1 there). Record with
//                    no slot held = record into the slot edited if empty,
//                    else the first empty one.
//   display          line 4 = the eight effects of the row touched last; the
//                    header "NOTE:FILTER"; Shift held = the map of the rows.
//   encoders         1-4 the four controls of the effect held last (nothing
//                    held: of the last one touched), 5 ENERGY, 6 the depth of
//                    its LFO, 7 TRANS AMT, 8 BASE
//   touch strip      ENERGY: the depth of everything held; nothing held, the
//                    intensity macro (high-pass, drive and space together) and
//                    the depth of the latched effects with it. Shift + strip =
//                    the SCENE CROSSFADER (as the Octatrack's): from the state
//                    that plays (left) to a scene (right: the next stored
//                    scene, or the scene button tapped while the strip is
//                    touched); let go at the right end = that scene plays, at
//                    the left end = back as it was, in between = the mix stays.
//   row above pads   UNLATCH | TAILS | QUANT | TRANS | RETURN | BYPASS | HOLD | ORDER
//                    (2026-11-12: RETURN, see kLowerNames; SEND is in Device)
// CLIP: the transition editor, the layout of every machine: rows 8-5 = the
//   time of the slot edited, a pad an eighth, a row a bar (row 8 = bar 1,
//   read like a text; PAGE < > for bars 5-16), its brightness the level of
//   the lane drawn; row 4 = the lane's family (pads 1-6) or ENERGY (pad 7),
//   row 3 = the effect of that family; rows 2-1 = the sixteen slots (tap =
//   edit it, Shift + tap = play it, hold + Record = record it: the pads turn
//   into the effects, Note, to play it; Delete + slot = clear). DRAWING: tap
//   an empty pad = that level (the pad's velocity; Shift = soft), a short tap
//   on a lit one = erased, a pad held + another one = a line from the first
//   to the second (to an empty one: the level held up to there), a pad held
//   + encoder 2 (VEL) = its level, Delete + pad = cleared, Duplicate + a pad +
//   another = copied. No pad held, the eight encoders are the levels of the
//   eight pads of the row touched last. Row: PAGE <, PAGE >, LEN -, LEN +,
//   LAND, PLAY, CLR LANE, CLEAR. An empty slot drawn in becomes a transition
//   of Fixed Length bars (4 when free).
// TRACK: the console of the families: a column a family (1-6), row 1 mute,
//   row 2 solo, rows 3-8 its level; column 7 the transition sounds (row 1
//   on/off, rows 3-8 TRANS AMT), column 8 ENERGY. Encoders 1-6 the levels, 7
//   TRANS AMT, 8 ENERGY. Row: as Note.
// DEVICE: the eight tabs of every machine (core/Tabs.hpp): SOURCE (the effect
//   selected: its four controls, encoder 5 chooses it, its family's level,
//   BASE, QUANT), FILTRE (the filters and the kills, 6 sub-pages), AMPLI (the
//   family levels, then destroy, silence, gap), FX (the spaces, then PUMP,
//   the DUCK by the kick and MONO), MOD (the LFO of the effect selected, on
//   Core's clock; then CV IN and CV OUT, the assignable jacks), PAS (the repeats, then the risers and their bars), MACHINE
//   (ENERGY, MORPH, TRANS, TRANS AMT, CEILING, ORDER, RACK NRG, HOLD), +
//   COURBES (the slot: its number, stretch, depth, landing, the lane drawn;
//   the pads are the editor). Device again = the next sub-page of the tab,
//   Add Effect = FX. The pads stay those of the mode.
// Everywhere: scene buttons = the eight ORAGE scenes (the whole machine:
//   latched effects, every control, the LFOs, the families): tap = there on
//   the next bar, Shift = now, hold = store (an empty scene or the one that
//   plays, never over another filled one: core/SceneHold.hpp), Delete =
//   clear, Duplicate = the
//   scene that plays copied there; published to Session. Repeat held = a roll
//   of the repeat buffer, the scene buttons its rate. Undo = sixteen levels
//   (a scene recalled, a control turned, a curve drawn...), Shift + Undo =
//   redo. User = the bank: the eight scenes and the sixteen slots.
// THE ASSIGNABLE JACKS (core/ModIn.hpp, as on RACINE): four MOD inputs, each
// with its amount knob (-100 % ... +100 %, +50 % by default), add their CV to
// the control chosen without moving it (+5 V at +100 % = the whole travel, kept
// in range): a control of any effect ("LP:RANGE"), the LFO of any effect
// ("LP:LFO RATE"), or of the effect held last ("*:CTRL 1", "*:LFO RATE",
// "*:LEVEL": it follows focusA()), the family levels, ENERGY, MORPH, TRANS,
// TRANS AMT, BASE, QUANT, ORDER, DUCK, DUCK REL, RACK NRG. Never CEILING, SEND,
// BYPASS nor HOLD: ORAGE is on the master (modExcluded()). Two CV OUT give LFO
// (the LFO of the effect held last), ENERGY (as applied), MORPH (a scene
// morphing in, or the crossfader), FX DEPTH (how deep the effect held last
// plays), PMP/DUCK (what PUMP and DUCK take away), or any control as it
// plays. Device > MOD has three sub-pages: 1/3 the LFO, 2/3 CV IN (encoders
// 1-4 the targets, 5-8 the amounts), 3/3 CV OUT (encoders 1-2 the sources, 3-4
// their volts); on both the top row of pads is LEARN (tap, then turn any
// control in any tab or in Note: the target, its value does not move; tap
// again = off; Delete + pad = cleared). A modulated value shows '~', the header
// MOD. Saved with the patch, kept by Undo; the scenes, presets and the bank
// leave them alone. The jacks play through modKnob / `live` (modJacks()), read
// before the LFOs; with no cabled jack on a target, live = knob: as before.
// The first line of the display is the header of every machine:
// "ORAGE  LP  NOTE  S2 INS"; line 4 names the row above the pads (or the tabs).
// THE LIVE PAGE (core/Live.hpp, the charter § 11, 2026-10-26): the eight
// encoders of NOTE are ORAGE's live page. Each stays what it was (1-4 the
// effect held last, 5 ENERGY, 6 its LFO depth, 7 TRANS AMT, 8 BASE) until it
// is given another control: a finger on the encoder, Device, then turn any
// control of any tab ("LIVE 3 > FX:SPACE"; its value does not move; Note =
// learn off); Delete + a finger on the encoder = back to its own. It turns as
// its tab turns it (a "*" control follows the effect held last), Undo takes
// it back; in the patch ("live", by key), not in the scenes nor the bank.
// Right-click the module > LIVE = the same; Push Core's console turns them.
//
// THE EDITOR OF THE PANEL (core/Editor.hpp, 2026-10-26, as on RACINE): every
// control the Push turns, with the mouse, on the panel. Its cells come from the
// same description as the jacks (describeControl -> editorBuild: the 31 pages
// of the eight tabs, the names the Push writes; SOURCE and MOD show the effect
// selected (the last pad played, or Effect), rebuilt when it changes; the
// routing of the master (CEILING, SEND, BYPASS, HOLD), no target, has its
// cells too; the settings of COURBES (slot, stretch, depth, land, lane); CV IN
// / CV OUT drawn by Core; the views: LP and HP as filters, the LFO of the
// effect selected). The panel asks (Surface::editor, a core::EditorLink);
// takeEditorAsks() does it on the audio thread, each with its Undo (a drag =
// one entry). The buttons (PanelAction): UNDO REDO UNLATCH TAILS LATCH FX
// PRESET USER (the bar), RESET (SOURCE: Delete + pad), the families on / solo
// (MACHINE: the pads of Track), PLAY LAND LEN - LEN + CLR LANE CLEAR SLOTS
// (+ COURBES: the row of Clip). publishEditor() shows the values, the page the
// Push shows, the state of the buttons.
//
// (2026-11-05) THE LIVE BATCH (rapport_orage, the charter's live rules):
// - The SWITCHES (KILL x3, SILENCE, GAP, MONO, the repeats, STUTTER, REVERSE,
//   HALFSPD, GATER, TAPESTOP, FREEZE) play at 100 % from the press; pressure
//   shortens the gate of a repeat and opens the duty of GATER. The DOSERS
//   (filters, spaces, destroy, risers...) keep BASE + pressure + the strip.
//   Accent held = everything struck at 100 %. A pad held: a dose gauge on line 1.
// - Velocity = how slowly it comes in: FILTER and SPACE only; the rest in 3 ms.
// - The strip with nothing held is TENSION (the macro: high-pass, drive, space;
//   the Rack param keeps its id); with a pad held, the dose of what is held. It
//   no longer moves the latched effects: hold a latched pad to dose it again.
//   RACK NRG is DEPTH for a new ORAGE (an old patch keeps what it saved).
// - KEEP: a pad held + a tap on Shift (or pedal 1) = latched as it plays, the
//   dose frozen (Shift + pad still latches). A latched pad held and let go
//   keeps the dose the strip gave it.
// - The RISERS (NOISE UP, PITCH UP, SWEEP, DOWNLIFT, ROLL, REVCYM) go on the
//   touch and run to their downbeat ("NOISE UP 2/4"); a new touch, or Delete +
//   the pad, stops it.
// - Note's encoders 5-8: TENSION, COLOR (the DJ filter, centre = a wire), the
//   LFO depth of the effect, ECHO (a throw into DELAY, then DUB). TRANS AMT and
//   BASE are in Device (MACHINE, SOURCE).
// - The row above the pads in Note: UNLATCH TAILS QUANT TRANS - BYPASS HOLD
//   ORDER, lit when on (SEND, the routing, stays in Device).
//   (2026-11-12, final) Button 5 = RETURN (kLowerNames).
//
// (2026-11-12) THE FINAL PHASE: SEND is ignored as the master insert (it
// silenced the set), NO INPUT is said with what to do (Feed), BYPASS fades in
// 15 ms and empties the chain, RETURN, TENSION shown while up, a rack CUT
// opens 6 ms before its landing, the rack FILL (and Shift + Accent) throws the
// master into DELAY, SEND and BYPASS left the page of the levels (MACHINE 3/3).
// - Scenes: tap on the one that plays = nothing ("S3 PLAYING  Shift=restart"),
//   Shift + it = recalled now; Select + scene = recalled as stored; a scene held
//   + encoder 1 / 2 = Next / Bars of its chain.
// - The FAVOURITES are the player's: Duplicate + an effect + a favourite = that
//   favourite plays it ("FAV 2.4 = SPRING"); Delete + a changed favourite = the
//   factory one. In the patch and the bank, in the Undo, not in the scenes.
// - Browse: a preset loads its settings and latches nothing; Shift + it = as
//   before (loaded and latched).
// - Pan & Send held on any machine or page of Core (core/OrageOverlay.hpp): the
//   pads, the row, encoders 1-4, the strip, Record and the scene buttons are
//   ORAGE's Note (overlay below); encoders 5-8 stay with the machine.
// - The colours of the rows: FILTER magenta, REPEAT lime, SPACE sky, DESTROY
//   amber, RISER yellow, CUT cyan. KILL LO starts at ~240 Hz. The limiter bends
//   the last 3 dB (tanh) before its hard net; with an ECORCE after ORAGE on
//   Core's master, ORAGE's ceiling goes to its top (ECORCE limits).
//
// (2026-11-19, reanalysis 3) Delete + Repeat = TAILS (as on BRUME, from every
// page); Shift + UNLATCH = the latched effects off on the next 1 (RETURN's
// rule); Stop with the clock stopped (Core's TAILS EMPTIED) empties the
// spaces; the RPT pads' third control SHUFFLE (Chain::shuffleSlice).
#include "../Machine.hpp"
#include "../../core/Words.hpp"  // (corr2 surface, S7) the buses by their real word
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/ScenePages.hpp"  // (patterns32) 32 scenes, the rack page on the buttons
#include "../../core/RackXfade.hpp"  // (r2) the rack crossfader
#include "../../core/Device.hpp"
#include "../../core/DuckLaw.hpp"
#include "../../core/Editor.hpp"
#include "../../core/Guide.hpp"
#include "../../core/Live.hpp"
#include "../../core/LiveLanes.hpp"
#include "../../core/MasterInsert.hpp"  // (lot 9) who goes in
#include "../../core/ModIn.hpp"
#include "../../core/StepGrammar.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../core/AllScenes.hpp"
#include "Chain.hpp"
#include "KnobLanes.hpp"
#include "Styles.hpp"  // (v2 styles melo) GEN: the transitions of a style
#include "Units.hpp"  // (2026-11-05) wave 3: Hz, s, ms, bits on the controls that have a unit
#include "XyPad.hpp"  // (2026-11-05) wave 3: the XY pad (Double)

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace pushorage {

using namespace orage;
using machine::Context;
/// (lot2012 mesure) A bar of the rack's meter in ticks (the slots, the risers, the countdowns).
inline int barT() { return core::meter::ticksPerBar(); }
/// The longest bar of the meters (12/8): what a slot saved in any meter may hold.
constexpr int kMaxBarTicks = 24 * core::meter::kStepTicks;

// --- the storm palette ----------------------------------------------------------
/// One hue a family (row), two neighbouring rows always far apart (2026-11-05,
/// rapport_orage #3: FILTER and REPEAT were two night blues): magenta, lime, sky,
/// amber (the fire), lightning yellow, cyan. The transitions are slate and white.
constexpr push::PushColor kHue[kFamilies] = {push::PushColor::Magenta, push::PushColor::Lime, push::PushColor::Sky,
                                             push::PushColor::Amber, push::PushColor::Yellow, push::PushColor::Cyan};
constexpr push::PushColor kSlate = push::PushColor::DarkGrey;
constexpr push::PushColor kSlotHue = push::PushColor::Grey;
constexpr push::PushColor kEnergyHue = push::PushColor::White;

enum Mode { MODE_NOTE, MODE_CLIP, MODE_TRACK };
enum Lower { L_UNLATCH, L_TAILS, L_QUANT, L_TRANS, L_RETURN, L_BYPASS, L_HOLD, L_ORDER, L_SEND = L_RETURN /* its old name */ };
// (2026-11-05) The switches flipped during a song are back on the row (lit = on),
// and stay in Device; SEND (the routing, set once) only in Device.
// (2026-11-12, final) Button 5 = RETURN, back to the plain master on the next
// downbeat: the pads held (or latched and held) let go on the next 1 (the
// kick back on the bar), nothing held = TENSION glides to 0 by the next 1;
// Shift = now. Lit while it has something to do (dark = nothing to return).
constexpr const char* kLowerNames[push::kRowButtons] = {"UNLATCH", "TAILS", "QUANT", "TRANS", "RETURN", "BYPASS", "HOLD", "ORDER"};
/// The row above the pads in Clip, no pad held: the grammar of every machine
/// (PAGE < > LEN - +) and four tools of ORAGE.
enum ClipLower { CL_LAND = core::ROW_TOOL1, CL_PLAY, CL_CLRLANE, CL_CLEAR };
constexpr const char* kClipLowerNames[push::kRowButtons] = {"PAGE <", "PAGE >", "LEN -", "LEN +", "LAND", "PLAY", "CLR LANE", "CLEAR"};
constexpr const char* kOrderShort[kOrders] = {"FLT 1ST", "RPT 1ST", "DST LAST"};
constexpr const char* kKindNames[5] = {"", "BUILD", "CUT", "BREAKDWN", "FADE"};
constexpr float kHoldSeconds = core::kSceneStoreSeconds;  // a scene button held that long stores
/// (2026-11-12, final) A CUT of the rack opens this long before its landing
/// (the silence goes in 1 ms: 6 time constants, the first kick comes whole).
constexpr float kCutOpenSeconds = 0.006f;
/// (lot 23) What a slot lets go on a tick leaves over the 10 ms before it: the front of the kick of the drop comes back
/// whole (the effects went over the 20 ms after it, on top of it).
constexpr float kLeaveSeconds = 0.010f, kLeaveEarly = 0.001f;
/// How much of it is left, `u` from 1 to 0 over that time. The effects are whole down to a quarter (the weight of
/// the chain, min(1, 4 a)): quickly there, then the crossfade to the dry, round at both ends (no click).
inline float leaveShape(float u) {
	if (u >= 0.65f)
		return 0.25f + 0.75f * std::min(1.f, (u - 0.65f) / 0.35f);
	const float x = std::max(0.f, u) / 0.65f;
	return 0.25f * x * x * (3.f - 2.f * x);
}
/// (2026-11-12, final) BYPASS in and out (core::InsertFade's time).
constexpr float kBypassSeconds = 0.015f;
constexpr int kMaxEvents = 1536;       // per recorded transition
constexpr int kEnergyLane = kEffects;  // the strip, in a recorded transition
constexpr int kLanes = kEffects + 1;
/// The transition editor: a pad is an eighth note, a row of pads a bar (in 4/4;
/// in another meter rows of 8 eighths, the meter's beats marked: lot2012 mesure).
constexpr int kCellTicks = kWholeTicks / push::kPadCols;
constexpr float kCellHoldSeconds = 0.3f;  // a pad held that long is looked at, not erased
constexpr float kSoftLevel = 40.f / 127.f, kPlainLevel = 100.f / 127.f;  // Shift + pad, as Shift + step

/// Pad (row 0 = bottom) to effect, -1 = a transition slot.
constexpr int effectAt(int row, int col) { return row >= 2 ? (7 - row) * kPerFamily + col : -1; }
constexpr int slotAt(int row, int col) { return row <= 1 ? (1 - row) * 8 + col : -1; }
constexpr int rowOf(int effect) { return 7 - effect / kPerFamily; }

// --- (2026-11-04) ORAGE at first sight -------------------------------------------------
// The transitions left Note's pads (they live in Clip, rows 2-1). Note's two
// lowest rows are THE FAVOURITES: sixteen of the 48 effects, the most telling
// ones, at hand under the six family rows. A favourite IS that effect (the
// same pad of the chain: held, latched, its controls, its LFO, lit the same as
// its twin above, in its family's colour). Row 1 (the lowest) = the moves of
// every set (LP, HP, KILL LO, the repeats, the throws), row 2 = the moments.
//
// (v4 balayage) A favourite can carry a VARIANT: its effect with a KIND forced
// while it plays (the sounds hidden in a fourth control: REVCYM's SIREN UP /
// SIREN DN / TRILL, PITCH UP's SHEPARD, DOWNLIFT's SHEPARD falling and
// WHOOSH). The control itself never moves: let go (the tail done), the effect
// is as its knobs say. A new ORAGE has SIREN UP and SHEPARD among its
// favourites (in place of CRUSH and SWEEP, which stay on their rows above).
constexpr int kFavs[2][8] = {
	{E_LP, E_HP, E_KILLLO, E_RPT8, E_RPT16, E_REVERB, E_DELAY, E_DUB},
	{E_GATER, E_STUTTER, E_TAPESTOP, E_REVCYM, E_FREEZE, E_NOISEUP, E_PITCHUP, E_IMPACT},
};
/// (v4 balayage) The favourites of before v4 (a patch saved before the favourites had none: it gets these).
constexpr int kFavsV1[2][8] = {
	{E_LP, E_HP, E_KILLLO, E_RPT8, E_RPT16, E_REVERB, E_DELAY, E_DUB},
	{E_GATER, E_STUTTER, E_TAPESTOP, E_CRUSH, E_FREEZE, E_NOISEUP, E_SWEEP, E_IMPACT},
};
struct FavVariant {
	int effect, control, value;
	const char* name;  // what the display and the panel call the favourite (8 characters)
};
enum FavVar : int { FV_NONE = -1, FV_SIREN_UP, FV_SIREN_DN, FV_TRILL, FV_SHEPARD, FV_SHEP_DN, FV_WHOOSH,
	FV_OLD_LO, FV_OLD_MID, FV_OLD_HI, FV_SPECTRUM,  // (lot 6, effets) the bar before under a kill, the frozen spectrum
	FV_SCRUB, FV_BACKSPIN, FV_FLANGE, FV_SPLASH, FV_REESE,  // (lot 9, orage2); fifteen at the most (Shown::variants)
	kFavVars };
constexpr FavVariant kFavVar[kFavVars] = {
	{E_REVCYM, 3, RCK_SIREN_UP, "SIREN UP"}, {E_REVCYM, 3, RCK_SIREN_DN, "SIREN DN"}, {E_REVCYM, 3, RCK_TRILL, "TRILL"},
	{E_PITCHUP, 1, kPitchUpShepard, "SHEPARD"}, {E_DOWNLIFT, 3, DLK_SHEPARD, "SHEP DN"}, {E_DOWNLIFT, 3, DLK_WHOOSH, "WHOOSH"},
	{E_KILLLO, 1, 1, "OLD LOW"}, {E_KILLMID, 1, 1, "OLD MID"}, {E_KILLHI, 1, 1, "OLD HIGH"}, {E_FREEZE, 0, 3, "SPECTRUM"},
	{E_REVERSE, 1, 1, "SCRUB"}, {E_TAPESTOP, 2, 4, "BACKSPIN"}, {E_PHASER, 2, 1, "FLANGE"}, {E_SPRING, 1, 1, "SPLASH"}, {E_DOWNLIFT, 3, DLK_REESE, "REESE"},
};
static_assert(kFavVars <= 15, "a variant in four bits");
/// The variants of the factory's favourites (FV_NONE = the effect as its knobs say).
constexpr int kFavVarsFactory[2][8] = {
	{FV_NONE, FV_NONE, FV_NONE, FV_NONE, FV_NONE, FV_NONE, FV_NONE, FV_NONE},
	{FV_NONE, FV_NONE, FV_NONE, FV_SIREN_UP, FV_NONE, FV_NONE, FV_SHEPARD, FV_NONE},
};
/// (v4 balayage) The variant effect `e` plays in Shown::variants (FV_NONE: none).
constexpr int kVarFx = 11;
constexpr int kVarEffects[kVarFx] = {E_PITCHUP, E_DOWNLIFT, E_REVCYM, E_KILLLO, E_KILLMID, E_KILLHI, E_FREEZE,  // (lot 6, effets) the last four
	E_REVERSE, E_TAPESTOP, E_PHASER, E_SPRING};  // (lot 9, orage2)
inline int shownVariant(uint64_t packed, int e) {
	for (int i = 0; i < kVarFx; i++)
		if (kVarEffects[i] == e)
			return static_cast<int>((packed >> (4 * i)) & 0xFu) - 1;
	return FV_NONE;
}
/// Variant `v` belongs to `effect`.
constexpr bool favVarFits(int v, int effect) { return v >= 0 && v < kFavVars && kFavVar[v].effect == effect; }
/// The variant of `effect` whose KIND is `kindPos` (on its control), FV_NONE for a plain one.
inline int favVarOfKind(int effect, int kindPos) {
	for (int v = 0; v < kFavVars; v++)
		if (kFavVar[v].effect == effect && kFavVar[v].value == kindPos)
			return v;
	return FV_NONE;
}
/// Note: the effect of a pad (row 0 = bottom): the favourites on rows 1-2, a
/// family a row on rows 3-8.
constexpr int noteEffectAt(int row, int col) {
	return row < 0 || row > 7 || col < 0 || col > 7 ? -1 : row >= 2 ? effectAt(row, col) : kFavs[row][col];
}
/// What the display calls a row of Note (the header: "NOTE:FILTER").
inline const char* noteRowName(int row) { return row >= 2 && row <= 7 ? kFamilyNames[7 - row] : "FAVS"; }
/// Shift held in Note: the map of the pads, three lines of two rows, each a
/// name ("8 FILTER") and three of its effects under the encoders; line 4 what
/// Shift does. Every name fits its column (eight characters).
constexpr const char* kShiftMap[3][push::kEncoders] = {
	{"8 FILTER", "LP", "HP", "SCREAM", "7 REPEAT", "RPT 1/8", "STUTTER", "GATE"},
	{"6 SPACE", "REVERB", "DELAY", "DUB", "5DESTROY", "CRUSH", "DRIVE", "TAPESTOP"},
	{"4 RISER", "NOISE UP", "SWEEP", "IMPACT", "3 CUT", "KILL LO", "SILENCE", "PUMP"},
};
constexpr const char* kShiftMapBottom[4] = {"1-2 FAVOURITES", "Shift+pad=LATCH", "pad+Shift=KEEP", "Shift+strip=XF"};

constexpr bool isOneShot(int e) { return e == E_IMPACT || e == E_SUBDROP; }
/// (2026-11-05) The switches: on / off effects, at 100 % from the press (a kill
/// kills, a roll replaces the sound); the pressure does something else there.
constexpr bool isSwitchFx(int e) {
	return e == E_KILLLO || e == E_KILLMID || e == E_KILLHI || e == E_SILENCE || e == E_GAP || e == E_MONO
	       || (e >= E_RPT4 && e <= E_GATER) || e == E_TAPESTOP || e == E_FREEZE;
}
/// (2026-11-05) Only these come in at the speed of the velocity (an opening);
/// every other effect arrives in 3 ms, on time.
constexpr bool velocityFade(int e) { return (familyOf(e) == F_FILTER || familyOf(e) == F_SPACE) && !isSwitchFx(e); }
constexpr bool isRiser(int e) { return familyOf(e) == F_RISER && !isOneShot(e); }
constexpr bool isRepeat(int e) { return e >= E_RPT4 && e <= E_HALF; }
/// QUANT: these wait for the next sixteenth. The filters and the space come
/// in at once (a throw is a gesture), the repeats have their own grid, a riser
/// counts its bars from where it is.
constexpr bool quantised(int e) { return familyOf(e) == F_DESTROY || (familyOf(e) == F_CUT && e != E_SILENCE) || isOneShot(e); }

// --- the Device tabs (the unified charter, § 2) ---------------------------------------
// (2026-11-05, rapport_orage #10) The tabs re-dealt, a family or a role a tab:
// FILTRE the filters and the kills, AMPLI destroy and the dynamics (SILENCE,
// GAP, PUMP, DUCK, MONO), FX the eight spaces, PAS the eight repeats, MACHINE
// its settings (with COLOR and ECHO), then the families, then the CHAIN of the
// scenes (with MORPH and HOLD), + TRANSIT (once + COURBES) the slot and its
// curves, the tools of Clip, then the risers. The header names the family
// ("FX 2/4 SPACE"). A param keeps its id and its key: an old patch, its LIVE
// page and its MOD jacks find every control where it now is.
enum DevPage {
	DP_NONE,
	DP_SOURCE,
	DP_FILTRE, DP_FILTRE_LAST = DP_FILTRE + 5,
	DP_AMPLI, DP_AMPLI_LAST = DP_AMPLI + 5,
	DP_FX, DP_FX_LAST = DP_FX + 4,  // (2026-11-05, son) + FX 5/5 "224": the character of the five 224s
	DP_MOD,
	DP_CVIN, DP_CVOUT,  // MOD 2/3 and 3/3: the assignable jacks (core/ModIn.hpp)
	DP_PAS, DP_PAS_LAST = DP_PAS + 4,  // (lot 9, orage2) + REPEAT 5/5 FEEL: triplets, dotted; COMB's tuning, the siren's bend
	DP_MACHINE, DP_MACHINE_LAST = DP_MACHINE + 2,
	DP_CURVES, DP_CURVES_LAST = DP_CURVES + 5,  // + TRANSIT: 1 the slot (the pads are the editor), 2 CLIP, 3-6 the risers
	// (r2) + TRANSIT 7/7 SEND C: how much of each machine (its Push slot) ORAGE
	// takes when it is the rack's Send C (the menu); after every page of before
	// (kTabs, the panel's editor, keep their 34).
	DP_SENDC,
	DP_COUNT
};
constexpr int kDevPages = DP_COUNT - 1;
// (corr surface, B11/T8) The tabs named by what they hold, the families of the panel
// (FILTER, DESTROY, SPACE, REPEAT), as ECORCE (TabSet::names); "+" = TRANS (7 with
// the "+", was "+TRANSI" cut). The places do not move.
constexpr const char* kTabTitles[core::TAB_COUNT] = {"SOURCE", "FILTER", "DESTROY", "SPACE", "MOD", "REPEAT", "MACHINE", "+"};
constexpr core::TabSet kTabs = {{1, 6, 6, 5, 3, 5, 3, 6}, "TRANS", kTabTitles};
// (r2) The tabs: every page of before at its place, + SEND C at the end of
// + TRANSIT. (dekel vue) SIMPLE (MACHINE 3/3 encoder 5) is gone: every ORAGE
// is EXPERT, a patch saved SIMPLE too ("layout" read, not kept).
constexpr core::TabSet kTabsExpert = {{1, 6, 6, 5, 3, 5, 3, 7}, "TRANS", kTabTitles};
/// + TRANSIT 2/6 CLIP (2026-11-04 in PAS): what left the row of Clip, an encoder each.
constexpr int DP_PASCLIP = DP_CURVES + 1;
/// MACHINE 3/3 CHAIN (2026-11-04 in PAS, core/SceneChain.hpp): the scene that
/// follows the one that plays, after how many bars (a pass is a bar on ORAGE).
constexpr int DP_PASCHAIN = DP_MACHINE_LAST;
/// (2026-11-05) The family a page shows, for the header ("FX 2/4 SPACE").
inline const char* pageFamily(int page) {
	if (page >= DP_FILTRE && page <= DP_FILTRE_LAST)
		return page - DP_FILTRE < 4 ? "FILTER" : "CUT";
	if (page >= DP_AMPLI && page <= DP_AMPLI_LAST)
		return page - DP_AMPLI < 4 ? "DESTROY" : page - DP_AMPLI == 4 ? "CUT" : "DYNAMIC";
	if (page >= DP_FX && page <= DP_FX_LAST)
		return "SPACE";
	if (page >= DP_PAS && page <= DP_PAS_LAST)
		return page == DP_PAS_LAST ? "FEEL" : "REPEAT";
	if (page == DP_MACHINE + 1)
		return "FAMILIES";
	if (page == DP_PASCHAIN)
		return "CHAIN";
	if (page == DP_PASCLIP)
		return "CLIP";
	if (page == DP_SENDC)
		return "SEND C";
	if (page > DP_PASCLIP && page <= DP_CURVES_LAST)
		return "RISER";
	return "";
}
/// What an encoder of a page turns: a Rack param id, or kSel + k (control k of
/// the effect selected), kSelLfo + k (its LFO), kSelLevel (its family's level),
/// kExtra + a setting that is no Rack param, -1 = nothing.
constexpr int kSel = 1000, kSelLfo = 1100, kSelLevel = 1200, kExtra = 2000;
// (2026-11-03) X_KNOBS: the machines' knobs of the slot at its landing (RETURN
// / KEEP); X_PLAYS: the kind of Session transition the slot plays (the TRANS
// MAP); X_SOUND: for that kind, the slot alone or with ORAGE's own sound.
// (2026-11-04) X_PAGE ... X_CLEAR: PAS 9/9 CLIP, the old row of Clip (PAGE < >,
// LEN - +, LAND, PLAY, CLR LANE, CLEAR) as encoders under the same names.
// (2026-11-04) X_CHNEXT, X_CHBARS: PAS 10/10 CHAIN, Next and Bars of the scene that plays.
enum Extra { X_FX, X_SLOT, X_STRETCH, X_DEPTH, X_LAND, X_LANE, X_KNOBS, X_PLAYS, X_SOUND, X_PAGE, X_LEN, X_PLAY, X_CLRLANE, X_CLEAR,
	X_CHNEXT, X_CHBARS,
	X_XYX, X_XYY,  // (2026-11-05) wave 3: MOD 1/3, the two controls the XY pad plays (Double) for the effect selected
	X_SC0, X_SC7 = X_SC0 + 7,  // (r2) + TRANSIT 7/7 SEND C: each Push slot's send
	X_AUTOSTORE,  // (v1 coherence) MACHINE 3/3 encoder 5: AUTO STORE, as every machine
	X_XYDOSE,     // (lot1512 liste) MOD 1/3 encoder 8: the XY pad's dose, FULL (whatever the press) or PRESS
	X_LIBERTE,    // (ergo) + TRANSIT 2/7 CLIP encoder 8: LIBERTE of the next GEN, one finger (Shift + New + encoder 8 stays)
	X_COUNT };
constexpr const char* kExtraNames[X_COUNT] = {"Effect", "Slot", "Stretch", "Depth", "Land", "Lane", "Knobs", "Plays", "Sound", "PAGE", "LEN", "PLAY", "CLR LANE", "CLEAR",
	"Next", "Bars", "XY X", "XY Y", "Send C 1", "Send C 2", "Send C 3", "Send C 4", "Send C 5", "Send C 6", "Send C 7", "Send C 8", "AutoStor",
	"XY Dose", "FREEDOM"};  // (lot1512 liste) (ergo)
struct PageSlots {
	int s[push::kEncoders];
};
/// Two effects on a page, four controls each.
constexpr PageSlots fxPair(int a, int b) {
	return {{fxParam(a, 0), fxParam(a, 1), fxParam(a, 2), fxParam(a, 3), fxParam(b, 0), fxParam(b, 1), fxParam(b, 2), fxParam(b, 3)}};
}
constexpr PageSlots kPageSlots[DP_COUNT] = {
	{{-1, -1, -1, -1, -1, -1, -1, -1}},
	// SOURCE: the effect selected (the last pad played, or encoder 5).
	{{kSel + 0, kSel + 1, kSel + 2, kSel + 3, kExtra + X_FX, kSelLevel, G_BASE, G_QUANT}},
	// FILTRE: the filters, then the kills and the breakdown filter.
	fxPair(E_LP, E_HP), fxPair(E_SCREAM, E_COMB), fxPair(E_PHASER, E_VOWEL), fxPair(E_SMILE, E_WAH),
	fxPair(E_KILLLO, E_KILLMID), fxPair(E_KILLHI, E_CLOSE),
	// AMPLI (2026-11-05): destroy, then the dynamics: SILENCE and GAP, then PUMP,
	// the DUCK by the kick (SC IN or the side-chain bus) and MONO.
	fxPair(E_CRUSH, E_DOWNSMP), fxPair(E_DRIVE, E_FUZZ), fxPair(E_GLITCH, E_WOW), fxPair(E_TAPESTOP, E_RADIO),
	fxPair(E_SILENCE, E_GAP),
	{{fxParam(E_PUMP, 0), fxParam(E_PUMP, 1), fxParam(E_PUMP, 2), fxParam(E_PUMP, 3), G_DUCK, G_DUCK_REL, fxParam(E_MONO, 0),
	  fxParam(E_MONO, 3)}},
	// FX: the eight spaces.
	fxPair(E_REVERB, E_DELAY), fxPair(E_DUB, E_FREEZE), fxPair(E_SHIMMER, E_SPRING), fxPair(E_WASH, E_ROOM),
	// (2026-11-05, son) FX 5/5 "224": the bass time, the diffusion and the
	// mode enhancement of the five Lexicon 224s (REVERB, FREEZE, SHIMMER, WASH, ROOM).
	{{G_LEX_BASS, G_LEX_DIFF, G_LEX_MOD, -1, -1, -1, -1, -1}},
	// MOD: the LFO of the effect selected.
	// (2026-11-05) wave 3: 6-7 the axes of the XY pad of that effect (Double).
	// (lot1512 liste) 8 XY Dose: FULL, the effect at 100 % under the finger whatever the press (the Push 1's is light).
	{{kSelLfo + LFO_RATE, kSelLfo + LFO_SHAPE, kSelLfo + LFO_DEST, kSelLfo + LFO_DEPTH, kExtra + X_FX, kExtra + X_XYX, kExtra + X_XYY, kExtra + X_XYDOSE}},
	// MOD 2/3 CV IN and 3/3 CV OUT: the jacks (core::ModIn), no control of their own.
	{{-1, -1, -1, -1, -1, -1, -1, -1}},
	{{-1, -1, -1, -1, -1, -1, -1, -1}},
	// PAS: the grid of the repeats (the roll, as on every machine).
	fxPair(E_RPT4, E_RPT8), fxPair(E_RPT16, E_RPT32), fxPair(E_STUTTER, E_REVERSE), fxPair(E_HALF, E_GATER),
	// (lot 9, orage2) PAS 5/5 FEEL: the six on the grid straight, in triplets or dotted;
	// COMB in Core's scale (or its chord); the dose that bends the siren.
	{{G_FEEL + 0, G_FEEL + 1, G_FEEL + 2, G_FEEL + 3, G_FEEL + 4, G_FEEL + 5, G_COMB_TUNE, G_SIREN_BEND}},
	// MACHINE (2026-11-05): the settings (TENSION, COLOR and ECHO first), the
	// families (their levels, SEND, BYPASS), the CHAIN of the scenes (with MORPH
	// and HOLD).
	{{G_ENERGY, G_COLOR, G_ECHO, G_TRANS, G_TRANS_AMT, G_CEILING, G_ORDER, G_RACK_NRG}},
	// (2026-11-12, final) MACHINE 2/3 = the eight encoders of Track (the six
	// levels, TRANS AMT, TENSION); SEND and BYPASS, the routing, moved away from
	// the levels to MACHINE 3/3 encoders 7-8 (a level turned one encoder too
	// far no longer cuts the master).
	{{G_LEVEL + 0, G_LEVEL + 1, G_LEVEL + 2, G_LEVEL + 3, G_LEVEL + 4, G_LEVEL + 5, G_TRANS_AMT, G_ENERGY}},
	{{kExtra + X_CHNEXT, kExtra + X_CHBARS, G_MORPH, G_HOLD, kExtra + X_AUTOSTORE, -1, G_SEND, G_BYPASS}},  // (dekel vue) 5: Layout gone; (v1 coherence) 5: AutoStor
	// + TRANSIT: the slot edited and the lane drawn (the pads are the editor),
	// the old row of Clip, then the risers (sounds of transition) and their bars.
	{{kExtra + X_SLOT, kExtra + X_STRETCH, kExtra + X_DEPTH, kExtra + X_LAND, kExtra + X_LANE, kExtra + X_KNOBS, kExtra + X_PLAYS,
	  kExtra + X_SOUND}},
	{{kExtra + X_PAGE, kExtra + X_LEN, kExtra + X_LAND, kExtra + X_PLAY, kExtra + X_CLRLANE, kExtra + X_CLEAR, -1, kExtra + X_LIBERTE}},
	fxPair(E_NOISEUP, E_PITCHUP), fxPair(E_SWEEP, E_IMPACT), fxPair(E_SUBDROP, E_DOWNLIFT), fxPair(E_ROLL, E_REVCYM),
	// (r2) SEND C: the send of each Push slot (1-8).
	{{kExtra + X_SC0, kExtra + X_SC0 + 1, kExtra + X_SC0 + 2, kExtra + X_SC0 + 3, kExtra + X_SC0 + 4, kExtra + X_SC0 + 5, kExtra + X_SC0 + 6, kExtra + X_SC0 + 7}},
};
static_assert(1 + 6 + 6 + 5 + 3 + 5 + 3 + 7 == kDevPages, "the tabs count their pages");
static_assert(1 + 6 + 6 + 5 + 3 + 5 + 3 + 6 + 1 == kDevPages, "kTabs counts the pages, SEND C after them (r2)");
constexpr int extraOf(int page, int enc) {
	return page <= DP_NONE || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders || kPageSlots[page].s[enc] < kExtra
	           ? -1
	           : kPageSlots[page].s[enc] - kExtra;
}

// --- the assignable jacks (core/ModIn.hpp) -------------------------------------------
// The targets: every control of every effect ("LP:RANGE", on the tab that
// shows it), the LFO of every effect ("LP:LFO RATE", MOD), the levels of the
// families, ENERGY, MORPH, TRANS, TRANS AMT, BASE, QUANT, ORDER, DUCK, DUCK
// REL, RACK NRG; and "the effect held last" ('*': "*:CTRL 1", "*:LFO RATE",
// "*:LEVEL"), which follows the hands. Not the routing of the master: CEILING,
// SEND, BYPASS and HOLD are no target (a cable must not open the limiter nor
// cut the master).
/// "*" targets: their ref is the code of kPageSlots (kSel + k, kSelLfo + k,
/// kSelLevel), resolved at each sample to the effect focusA(); their value in
/// apply() is the control's travel 0..1, in modKnob after the P_COUNT params.
enum SelSlot { SEL_CTRL = 0, SEL_LFO = kFxParams, SEL_LEVEL = kFxParams + kLfoParams, kSelSlots };
constexpr int selSlotOf(int ref) {
	return ref >= kSelLevel && ref < kExtra ? SEL_LEVEL : ref >= kSelLfo ? SEL_LFO + ref - kSelLfo : ref >= kSel ? SEL_CTRL + ref - kSel : -1;
}
/// The param a "*" slot is on effect `e`, -1 = none (a control the effect has not).
constexpr int selParam(int e, int slot) {
	return slot < SEL_LFO ? (kFx[e].p[slot].name ? fxParam(e, slot) : -1) : slot < SEL_LEVEL ? lfoParam(e, slot - SEL_LFO) : G_LEVEL + familyOf(e);
}
/// The params no MOD jack reaches: the routing of the master.
constexpr bool modExcluded(int id) { return id == G_CEILING || id == G_SEND || id == G_BYPASS || id == G_HOLD; }
/// An effect's tag, the first word of its first control: "LP", "Scr", "R16".
inline void fxTag(int e, char* out, size_t size) {
	const char* n = nullptr;
	for (int k = 0; k < kFxParams && !n; k++)
		n = kFx[e].p[k].name;
	int i = 0;
	for (; n && n[i] && n[i] != ' ' && i + 1 < static_cast<int>(size); i++)
		out[i] = n[i];
	out[i] = 0;
}
/// An effect in a key: its name, letters and digits ("RPT14", "KILLLO").
/// (v1 cohérence) The name an effect had when its keys were made: PHASE 90 (the
/// insert's name for the same p90 engine) was PHASER, GATE (the insert's name
/// for the chop on the tempo) was GATER. Keys never move.
inline const char* fxKeyName(int e) { return e == E_PHASER ? "PHASER" : e == E_GATER ? "GATER" : kFx[e].name; }
inline void fxKey(int e, char* out, size_t size) {
	size_t j = 0;
	for (const char* c = fxKeyName(e); *c && j + 1 < size; c++)
		if ((*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9'))
			out[j++] = *c;
	out[j] = 0;
}
constexpr const char* kLfoKeys[kLfoParams] = {"RATE", "SHAPE", "DEST", "DEPTH"};
/// (2026-11-05) Where the "*" slots sit in modKnob: after every param of the
/// surface (COLOR and ECHO are params past the MOD amounts).
constexpr int kSelBase = P_ALL;
/// The CV OUT sources of ORAGE's own, after LFO (the LFO of the effect held
/// last), ENERGY (as it is applied) and MORPH (a scene morphing in, or the
/// crossfader).
enum CvNaturalId { CVN_DEPTH, CVN_DUCK, CVN_COUNT };
constexpr core::CvNatural kCvNaturals[CVN_COUNT] = {
	{"@FXDEPTH", "FX DEPTH", core::CV_UNI},  // how deep the effect held last plays now
	{"@DUCK", "PMP/DUCK", core::CV_UNI},     // what PUMP and DUCK take away from the master
};
/// What encoder `enc` of flat page `page` turns for element `el`, as a target
/// of the jacks and a cell of the editor of the panel: element 0 is '*' (the
/// effect selected) and the controls of the machine, elements 1-48 the effects
/// (they only add their LFO on MOD: their controls are on their own pages
/// already). False = nothing there, or the routing of the master.
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	if (page <= DP_NONE || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders)
		return false;
	int s = kPageSlots[page].s[enc];
	if (s < 0 || s >= kExtra)
		return false;
	char key[24], tag[8], fk[16];
	if (s >= kSel) {
		int slot = selSlotOf(s);
		if (el == 0) {
			if (slot == SEL_LEVEL)
				m.set("SEL_LEVEL", "*", "Level", s, 0.f, 1.f, false);
			else if (slot >= SEL_LFO) {
				std::snprintf(key, sizeof(key), "SEL_LFO_%s", kLfoKeys[slot - SEL_LFO]);
				m.set(key, "*", kLfoNames[slot - SEL_LFO], s, 0.f, 1.f, false);
			}
			else {
				char n[12];
				std::snprintf(key, sizeof(key), "SEL_%d", slot + 1);
				std::snprintf(n, sizeof(n), "Ctrl %d", slot + 1);
				m.set(key, "*", n, s, 0.f, 1.f, false);
			}
			return true;
		}
		if (slot < SEL_LFO || slot >= SEL_LEVEL)
			return false;
		int e = el - 1, id = lfoParam(e, slot - SEL_LFO);
		fxTag(e, tag, sizeof(tag));
		fxKey(e, fk, sizeof(fk));
		std::snprintf(key, sizeof(key), "%s_LFO_%s", fk, kLfoKeys[slot - SEL_LFO]);
		ParamRange r = paramRange(id);
		m.set(key, tag, kLfoNames[slot - SEL_LFO], id, r.min, r.max, paramSwitch(id));
		return true;
	}
	if (el != 0 || modExcluded(s))
		return false;
	ParamRange r = paramRange(s);
	if (s < G_ENERGY) {
		int e = s / kFxParams, k = s % kFxParams;
		const char* n = kFx[e].p[k].name;
		if (!n)
			return false;
		const char* sp = std::strchr(n, ' ');
		fxTag(e, tag, sizeof(tag));
		fxKey(e, fk, sizeof(fk));
		std::snprintf(key, sizeof(key), "%s_%d", fk, k + 1);
		m.set(key, tag, sp ? sp + 1 : n, s, r.min, r.max, paramSwitch(s));
		return true;
	}
	const char* k = nullptr;
	const char* n = nullptr;
	char lv[12];
	switch (s) {
		case G_ENERGY: k = "ENERGY"; n = "Tension"; break;  // (2026-11-05) the key stays (patches), the name is TENSION
		case G_COLOR: k = "COLOR"; n = "Color"; break;
		case G_ECHO: k = "ECHO"; n = "Echo"; break;
		case G_MORPH: k = "MORPH"; n = "Morph"; break;
		case G_TRANS: k = "TRANS"; n = "Trans"; break;
		case G_TRANS_AMT: k = "TRANS_AMT"; n = "TransAmt"; break;
		case G_BASE: k = "BASE"; n = "Base"; break;
		case G_QUANT: k = "QUANT"; n = "Quant"; break;
		case G_ORDER: k = "ORDER"; n = "Order"; break;
		case G_DUCK: k = "DUCK"; n = "Duck"; break;
		case G_DUCK_REL: k = "DUCK_REL"; n = "Duck Rel"; break;
		case G_RACK_NRG: k = "RACK_NRG"; n = "Rack Nrg"; break;
		case G_LEX_BASS: k = "LEX_BASS"; n = "224 Bass"; break;
		case G_LEX_DIFF: k = "LEX_DIFF"; n = "224 Diff"; break;
		case G_LEX_MOD: k = "LEX_MOD"; n = "224 Mod"; break;
		case G_COMB_TUNE: k = "COMB_TUNE"; n = "Cmb Tune"; break;  // (lot 9)
		case G_SIREN_BEND: k = "SIREN_BEND"; n = "Sir Bend"; break;
		default:
			if (s >= G_FEEL && s < G_FEEL + kFeels) {
				fxKey(kFeelFx[s - G_FEEL], fk, sizeof(fk));
				std::snprintf(key, sizeof(key), "FEEL_%s", fk);
				k = key;
				n = kFeelNames[s - G_FEEL];
				break;
			}
			if (s >= G_LEVEL && s < G_LEVEL + kFamilies) {
				std::snprintf(key, sizeof(key), "LEVEL_%s", kFamilyNames[s - G_LEVEL]);
				std::snprintf(lv, sizeof(lv), "%s Lv", kFamilyNames[s - G_LEVEL]);
				k = key;
				n = lv;
			}
			break;
	}
	if (!k)
		return false;
	m.set(k, "", n, s, r.min, r.max, paramSwitch(s));
	return true;
}
/// What a MOD jack can aim at, built once from the tabs (kPageSlots).
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 1 + kEffects, describeControl);
		t.setNaturals(kCvNaturals, CVN_COUNT, true);
		return &t;
	}();
	return *table;
}
/// 164 controls (SONS4: DOWNLIFT and REVCYM KIND), 192 LFO controls, 18 of the machine (COLOR and ECHO since
/// 2026-11-05), 9 of '*', 3 of the 224 (FX 5/5, 2026-11-05 son), 12 of the lot 9 (FEEL, FLNG, SCRUB, HIT).
constexpr int kModTargetCount = 402;  // (reana3) + the four SHUFFLE of the RPT pads (386 before)
static_assert(device::kModAmounts == core::kModIns, "the amounts of the MOD jacks are Rack params");

// --- presets of the Browse list -----------------------------------------------------
struct Tweak {
	int param = -1;
	float value = 0.f;
};
struct Preset {
	const char* name;  // eight characters
	int fx[3];         // latched, -1 = none
	Tweak tweak[8];
};
constexpr Tweak kNoTweak = {-1, 0.f};
constexpr Preset kPresets[] = {
	{"DUB ECHO", {E_DUB, -1, -1}, {{fxParam(E_DUB, 1), 0.75f}}},
	{"LO-FI", {E_CRUSH, E_WOW, -1}, {{fxParam(E_CRUSH, 0), 0.25f}, {fxParam(E_CRUSH, 3), 0.6f}}},
	{"TELEPHON", {E_RADIO, -1, -1}, {{fxParam(E_RADIO, 1), 0.15f}}},
	{"PUMPING", {E_PUMP, -1, -1}, {{fxParam(E_PUMP, 3), 0.7f}}},
	{"BIG HALL", {E_REVERB, -1, -1}, {{fxParam(E_REVERB, 0), 0.75f}, {fxParam(E_REVERB, 3), 0.5f}}},
	{"SHIMMER", {E_SHIMMER, -1, -1}, {}},
	{"SPRINGS", {E_SPRING, -1, -1}, {{fxParam(E_SPRING, 3), 0.6f}}},
	{"TAPE", {E_WOW, E_DRIVE, -1}, {{fxParam(E_WOW, 2), 0.2f}, {fxParam(E_DRIVE, 0), 0.3f}, {fxParam(E_DRIVE, 3), 0.5f}}},
	{"GATE 16", {E_GATER, -1, -1}, {}},
	{"HALFTIME", {E_HALF, -1, -1}, {}},
	{"NIGHT", {E_CLOSE, E_ROOM, -1}, {{fxParam(E_CLOSE, 0), 0.5f}}},
	{"PHASE 90", {E_PHASER, -1, -1}, {}},
	{"ROBOT", {E_COMB, E_VOWEL, -1}, {{fxParam(E_COMB, 1), 0.9f}}},
	{"WIDE OFF", {E_MONO, -1, -1}, {}},
	{"DESERT", {E_DELAY, E_SPRING, -1}, {{fxParam(E_DELAY, 0), 3.f}}},
	{"SCREAMER", {E_SCREAM, -1, -1}, {{fxParam(E_SCREAM, 0), 0.5f}}},
	// Psytrance (TODO(verify) by ear): the 303 build (the LP opening over
	// four bars on its LFO, resonant and driven), the trance gate on the
	// sixteenths, the low end killed before the drop (with the high-pass
	// half open), the dub echo thrown at the end of a phrase.
	{"BUILD303", {E_LP, -1, -1},
	 {{fxParam(E_LP, 0), 0.2f}, {fxParam(E_LP, 1), 0.8f}, {fxParam(E_LP, 2), 0.55f}, {lfoParam(E_LP, LFO_RATE), 6.f},
	  {lfoParam(E_LP, LFO_SHAPE), static_cast<float>(SH_SAWUP)}, {lfoParam(E_LP, LFO_DEST), 1.f}, {lfoParam(E_LP, LFO_DEPTH), 0.7f}}},
	{"TRANCEGT", {E_GATER, -1, -1}, {{fxParam(E_GATER, 0), 1.f}, {fxParam(E_GATER, 1), 0.45f}, {fxParam(E_GATER, 2), 1.f}, {fxParam(E_GATER, 3), 1.f}}},
	{"PRE DROP", {E_KILLLO, E_HP, -1}, {{fxParam(E_KILLLO, 3), 1.f}, {fxParam(E_HP, 0), 0.3f}, {fxParam(E_HP, 1), 0.5f}}},
	{"DUB END", {E_DUB, -1, -1}, {{fxParam(E_DUB, 0), 3.f}, {fxParam(E_DUB, 1), 0.85f}, {fxParam(E_DUB, 2), 0.4f}, {fxParam(E_DUB, 3), 0.9f}}},
	// (2026-11-19, reana3) the beat shuffler: RPT 1/16 with SHUFFLE (the
	// sixteenths of the last bar out of order, some backwards). Named
	// "RPT SHUF" at the fusion: the insert SHUFFLE of core is another thing.
	{"RPT SHUF", {E_RPT16, -1, -1}, {{fxParam(E_RPT16, 2), 0.6f}, {fxParam(E_RPT16, 1), 0.f}}},
};
constexpr int kPresetCount = sizeof(kPresets) / sizeof(kPresets[0]);

// --- what is kept ---------------------------------------------------------------------
/// The play settings a scene keeps besides the effects (the charter: a scene
/// is the whole machine). Not kept: MORPH (how a scene comes), CEILING, SEND,
/// BYPASS, HOLD and RACK NRG (the rack around ORAGE).
constexpr int kSceneGlobals[] = {G_TRANS, G_TRANS_AMT, G_BASE, G_QUANT, G_ORDER, G_LEVEL + 0, G_LEVEL + 1,
                                 G_LEVEL + 2, G_LEVEL + 3, G_LEVEL + 4, G_LEVEL + 5, G_DUCK, G_DUCK_REL};
constexpr int kSceneGlobalCount = sizeof(kSceneGlobals) / sizeof(kSceneGlobals[0]);
constexpr int kLfoCount = kEffects * kLfoParams;
struct Scene {
	bool used = false;
	uint64_t latched = 0;
	float value[kEffects * kFxParams] = {};
	float energy = 0.f;
	// Since the unified charter: the LFOs, the play settings and the families.
	// A scene of an older patch has full = false: its recall leaves them alone.
	bool full = false;
	float lfo[kLfoCount] = {};
	float glob[kSceneGlobalCount] = {};
	uint8_t fam = 0x3F, solo = 0;
	uint8_t dose[kEffects] = {};  // of each latched effect KEEP froze: 1 + its percent, 0 = none (BASE and the strip)
};
struct Event {
	uint16_t tick;
	uint8_t lane;   // an effect, or kEnergyLane
	uint8_t value;  // 0..255
};
struct Slot {
	int bars = 0;  // 0 = empty
	int count = 0;
	float depth = 1.f;  // how deep it plays back
	bool land = true;   // an impact on its last downbeat
	Event ev[kMaxEvents];
	// (2026-11-03) The machines' knobs turned through ORAGE's deck while it was
	// recorded (KnobLanes.hpp); none in a slot of before.
	KnobLanes knobs;
	bool used() const { return bars > 0; }
	/// Emptied (Delete + pad, CLEAR, Init): no curve, no knob.
	void empty() {
		bars = 0;
		count = 0;
		depth = 1.f;
		land = true;
		knobs.clear();
	}
};

// --- the patch (text, so that the tests read it as the module writes it) ----------
inline void hex64(uint64_t v, char* out, size_t size) { std::snprintf(out, size, "%016llx", static_cast<unsigned long long>(v)); }
inline uint64_t parse64(const char* t) { return t ? std::strtoull(t, nullptr, 16) : 0; }
/// The moves of a slot: eight hex digits each (tick, lane, value).
inline void encodeEvents(const Slot& s, std::string& out) {
	out.clear();
	out.reserve(static_cast<size_t>(s.count) * 8);
	char b[12];
	for (int i = 0; i < s.count; i++) {
		std::snprintf(b, sizeof(b), "%04x%02x%02x", s.ev[i].tick, s.ev[i].lane, s.ev[i].value);
		out += b;
	}
}
inline void decodeEvents(const char* text, Slot& s) {
	s.count = 0;
	size_t n = text ? std::strlen(text) / 8 : 0;
	for (size_t k = 0; k < n && s.count < kMaxEvents; k++) {
		char b[9];
		std::memcpy(b, text + 8 * k, 8);
		b[8] = 0;
		unsigned long word = std::strtoul(b, nullptr, 16);
		Event e{static_cast<uint16_t>(word >> 16), static_cast<uint8_t>((word >> 8) & 0xFF), static_cast<uint8_t>(word & 0xFF)};
		if (e.lane < kLanes && e.tick < 16 * kMaxBarTicks)
			s.ev[s.count++] = e;
	}
}

// --- the editor of the panel (core/Editor.hpp, the lot "tout au Rack") ---------------
/// The refs of the editor: the Rack params (their ids), the '*' slots of the
/// effect selected (kSel + k, kSelLfo + k, kSelLevel), the settings that are no
/// param (kExtra + X_...): all under core::kEditValuesMax.
static_assert(kExtra + X_COUNT < core::kEditValuesMax, "the refs of the editor");
/// The buttons of the panel's editor (core::EditorLink::act): what the Push does
/// on ORAGE by a button or a pad, and no encoder turns. Their state is published
/// (EditorLink::action) for the panel to light them.
enum PanelAction {
	PA_UNLATCH,     // the row: UNLATCH
	PA_TAILS,       // the row: TAILS (the reverbs cut)
	PA_LATCH,       // Shift + pad: effect `arg` latched / off (-1 = the effect selected)
	PA_FX_RESET,    // Delete + pad: the controls of effect `arg` back to where they started (-1 = selected)
	PA_PRESET,      // Browse: factory preset `arg`
	PA_USER_SAVE,   // User: save the set (the module does it: Surface::userSaveAsked)
	PA_FAM_ON,      // Track, row 1: family PA_FAM_ON + f on / off (six ids)
	PA_SOLO = PA_FAM_ON + kFamilies,  // Track, row 2: family PA_SOLO + f soloed (six ids)
	PA_SLOT_PLAY = PA_SOLO + kFamilies,  // Clip: PLAY the slot edited (again: stop)
	PA_SLOT_LAND,   // Clip: LAND (an impact on its last downbeat)
	PA_LEN_DOWN,    // Clip: LEN - / LEN + (a bar)
	PA_LEN_UP,
	PA_LANE_CLEAR,  // Clip: CLR LANE
	PA_SLOT_CLEAR,  // Clip: CLEAR
	PA_SLOT_TAP,    // a slot's pad tapped: slot `arg` plays from the next bar (again: stop)
	PA_SLOT_COPY,   // Duplicate + a slot + another: the slot edited copied into slot `arg`
	PA_LATCHED_LO,  // (no button) the effects latched, 0-31 and 32-47, for the panel's menu
	PA_LATCHED_HI,
	PA_TEN_RETURN,  // (2026-11-12, final) RETURN with nothing held: TENSION to 0 by the next downbeat
	PA_SLOT_GEN,    // (mouse) Shift + New: GEN into the slot edited, which plays at the next bar if the clock runs
	PA_SLOT_FILL,   // (mouse) slot arg / 256 (the one edited past the last) filled: arg % 256 = 1-4 BUILD CUT BREAKDOWN FADE, 0 GEN, 16 + n GEN in style n
	PA_WHO,         // (lot 9, orage2) who goes in: op * 32 + part (WhoOp); its state = the parts past ORAGE
	PA_HOLD,        // (mouse) effect arg / 256 held by the mouse, arg % 256 - 100 = the drag in % (up +); its state = effect + 1, * 256, + its dose in %
	PA_HOLD_END,    // (mouse) let go: arg / 2 the effect, arg % 2 = a click (latched / off, as before)
	PA_DRAW,        // (mouse) a curve of the slot edited: drawArg()
	PA_FAV,         // (mouse) favourite arg % 16 (row * 8 + column) = effect arg / 256, its variant arg / 16 % 16 - 1
	PA_SLOT_TWICE,  // (app) the slot edited, every curve twice as long
	PA_FAV_HOLD,    // (app) favourite `arg` (row * 8 + column) held by the mouse, as its variant plays it; then PA_HOLD, PA_HOLD_END
	PA_COUNT
};
static_assert(PA_COUNT <= core::kEditActionsMax, "the buttons of the editor");

/// (lot 9, orage2) PA_DRAW: the stroke of lane `ln` (0-48, kEnergyLane) at eighth `cell` (0-127) and `v`
/// (0..1); `first` = the mouse has just come down (an entry of Undo). Between two cells: a line.
/// `erase`: the whole curve of that lane taken away.
constexpr int drawArg(bool first, int ln, int cell, float v, bool erase = false) {
	return (erase ? 1 << 21 : 0) | (first ? 1 << 20 : 0) | (ln & 63) << 14 | (cell & 127) << 7 | (v <= 0.f ? 0 : v >= 1.f ? 100 : static_cast<int>(v * 100.f + 0.5f));
}
/// (lot 9, orage2) What the panel draws of the slot edited (one lane a family, then TENSION),
/// written by the audio thread while the panel asks (`wanted`, counted down).
struct DrawView {
	static constexpr int kRows = kFamilies + 1, kCells = 128;
	std::atomic<int> wanted{0};
	std::atomic<int> laneOf[kFamilies];  // the panel: the effect drawn on each family's line
	std::atomic<int> slot{0}, bars{0}, cells{0}, at{-1};  // at: the eighth that plays, -1 = it does not
	std::atomic<uint64_t> used{0};  // the lanes with a move
	std::atomic<uint8_t> level[kRows][kCells];
	DrawView() {
		for (int f = 0; f < kFamilies; f++)
			laneOf[f].store(f * kPerFamily);
		for (auto& row : level)
			for (auto& c : row)
				c.store(0);
	}
};

// --- (lot 9, orage2) what is held, as settings ----------------------------------------
/// Each effect, then each variant of a favourite: 0 = let go, 1 = held in full.
constexpr int kHolds = kEffects + kFavVars;
constexpr int holdFx(int h) { return h < kEffects ? h : kFavVar[h - kEffects].effect; }
inline const char* holdName(int h) { return h < kEffects ? kFx[h].name : kFavVar[h - kEffects].name; }

// --- (lot 9, orage2) who goes in ------------------------------------------------------
// As Core's master insert, ORAGE may leave some of the rack alone: a part of the
// master (a channel of Core, or the returns of the sends) in ORAGE's effects, or past
// them (core::MasterInsert::setBeside). Nobody past it = the whole master, as before.
enum WhoOp { WHO_TOGGLE, WHO_ONLY, WHO_ALL, WHO_NOKICK };
/// The parts there now, in Core's order: the channels somebody plays, the returns last.
inline int partsThere(int8_t (&out)[core::MasterInsert::kReturns + 1]) {
	int n = 0;
	char name[9];
	for (int ch = 0; ch < core::MasterInsert::kChannels; ch++)
		if (core::masterInsert().channelName(ch, name))
			out[n++] = static_cast<int8_t>(ch);
	out[n++] = core::MasterInsert::kReturns;
	return n;
}
inline void partName(int part, char (&out)[9]) {
	if (part >= core::MasterInsert::kReturns)
		std::snprintf(out, sizeof(out), "RETURNS");
	else if (!core::masterInsert().channelName(part, out))
		std::snprintf(out, sizeof(out), "CH %d", part + 1);
}

/// What the panel draws (written at the redraw and at every sample, read by the
/// UI thread).
struct Shown {
	static constexpr int kRing = 1024;
	std::atomic<float> preL[kRing], preR[kRing], postL[kRing], postR[kRing];
	std::atomic<int> ringPos{0};
	std::atomic<uint64_t> active{0}, latched{0}, held{0};
	std::atomic<uint64_t> variants{0};  // (v4 balayage) the variant each effect plays: (v + 1) in 4 bits, at 4 * its place in kVarEffects
	std::atomic<uint32_t> scenesUsed{0};
	std::atomic<int> sceneNow{-1}, sceneNext{-1};
	std::atomic<float> energy{0.f};
	std::atomic<int> kind{0};
	std::atomic<float> progress{0.f};   // of the transition, or of a riser
	std::atomic<float> barsLeft{0.f};
	std::atomic<int> order{0};
	std::atomic<int> slotPlaying{-1}, slotRecording{-1};
	std::atomic<int> mode{0};
	std::atomic<uint32_t> famOn{0x3F}, solo{0};
	std::atomic<float> xfade{-1.f};     // the scene crossfader, -1 = not in use
	Shown() {
		for (int i = 0; i < kRing; i++) {
			preL[i].store(0.f);
			preR[i].store(0.f);
			postL[i].store(0.f);
			postR[i].store(0.f);
		}
	}
};

/// The params as Device sees them (to name and read them like a page does).
struct KnobParams : core::DeviceParams {
	const float* knob;
	explicit KnobParams(const float* k) : knob(k) {}
	float deviceMin(int id) const override { return paramRange(id).min; }
	float deviceMax(int id) const override { return paramRange(id).max; }
	float deviceGet(int id) const override { return knob[id]; }
	void deviceSet(int, float) override {}
};

/// The value of the LFO of an effect at clock position `pos` (ticks): 0..1.
inline float lfoValue(int shape, int rate, int effect, double pos) {
	double period = kLfoTicks[rate < 0 ? 0 : (rate >= kLfoRates ? kLfoRates - 1 : rate)];
	double cycles = pos / period;
	float ph = static_cast<float>(cycles - std::floor(cycles));
	switch (shape) {
		case SH_TRI: return ph < 0.5f ? 2.f * ph : 2.f - 2.f * ph;
		case SH_SAWUP: return ph;
		case SH_SAWDN: return 1.f - ph;
		case SH_SQUARE: return ph < 0.5f ? 1.f : 0.f;
		case SH_SH: {
			uint32_t x = static_cast<uint32_t>(static_cast<int64_t>(std::floor(cycles))) * 2654435761u + static_cast<uint32_t>(effect) * 40503u;
			x ^= x >> 15;
			x *= 0x2c1b3c6du;
			x ^= x >> 12;
			return (x >> 8) * (1.f / 16777216.f);
		}
		default: return 0.5f - 0.5f * std::cos(6.2831853f * ph);
	}
}

#ifdef PUSHRACK_APP
/// (app) What the page of ORAGE (res/pages/orage.js) shows that no setting says: written with the editor's values, read by
/// the UI thread (OrageWidget::appDo).
struct PageView {
	std::atomic<uint16_t> slot[kSlots];     // its bars (0 = empty) + 32 * the transition of the Session that plays it
	std::atomic<uint16_t> fav[16];          // row * 8 + column: the effect * 16 + its variant + 1
	std::atomic<uint8_t> amount[kEffects];  // how much of it is heard, in %
	std::atomic<int> playing{-1};           // the slot; + 16 = it waits for the bar
	std::atomic<int> along{-1};             // how far what moves is, in 1/256; -1 = nothing moves
	std::atomic<int> left{0};               // its bars left, in tenths
	PageView() {
		for (auto& a : slot)
			a.store(0);
		for (auto& a : fav)
			a.store(0);
		for (auto& a : amount)
			a.store(0);
	}
};
#endif

struct Surface {
	DrawView drawView;  // (lot 9, orage2) the curves of the slot edited, while the panel draws them (not in `shown`: the display is not painted for them)
	Chain chain;
	float knob[P_ALL];        // (2026-11-05) P_ALL: COLOR and ECHO after the MOD amounts' place
	float playKnob[P_ALL];  // knob[] with the LFOs on the controls (what the chain reads then)
	bool dirty = false;  // knob[] moved here: the module writes the params

	struct Pad {
		bool held = false, latched = false;
		bool parked = false;
		float transportGain = 1.f;
		bool cvHeld = false;  // the GATE input holds it
		bool waiting = false, releaseWaiting = false;  // QUANT: for the grid
		bool shot = false;  // IMPACT, SUBDROP let go before the grid: struck there all the same, then off
		float pressure = 0.f;
		int velocity = 100;
		uint32_t serial = 0;  // order of the presses
		Env env;
		// (2026-11-05) KEEP: the dose frozen when it was latched as it played
		// (-1 = none: a latched pad plays BASE and the strip). A riser let go
		// that runs on to its downbeat.
		float lockDose = -1.f;
		bool riserRun = false;
		bool redose = false;  // held while latched: let go, it keeps the dose the strip gave it
		// (2026-11-12, final) RETURN: latched until the next downbeat, it fades
		// out over the tick before it and is off on the 1 (not saved: a gesture).
		bool barRelease = false;
		// (lot 9, orage2) Latched by the hand (not by a scene or a preset); the dose of the mouse, -1 = not its.
		bool byHand = false;
		float mouse = -1.f;
	};
	Pad pad[kEffects];
	uint32_t serial = 0;
	// (lot 9, orage2) WHAT IS HELD, AS SETTINGS: the module has a param an effect (and a
	// variant), 0 = let go. The hand's holds are written there (handHolds()), what is
	// written there by a curve of the arrangement or a MIDI map holds the effect (holdTo()).
	float holdAsk[kHolds] = {};                      // written there by somebody else
	float arr[kEffects] = {}, arrS[kEffects] = {};   // each effect's, glided
	uint32_t arrSn[kEffects] = {};
	bool arrAny = false;                             // something held that way (else: nothing to compute)
	float holdShown[kHolds] = {};                    // the hand's, as the params have them
	double holdSince[kHolds] = {}, holdDoseAt = 0.0;
	bool holdAny = false;
	bool playCurve = false;                          // the slot that plays was launched there
	int mouseFx = -1;                                // the effect the mouse holds, its dose at the press
	float mouseFrom = 0.f;
	bool mouseWas = false, mouseDead = false;        // latched before; that press stopped a riser
	float trans[kEffects] = {}, transS[kEffects] = {};    // a rack transition
	float replay[kEffects] = {}, replayS[kEffects] = {};  // a recorded one
	uint32_t replaySn[kEffects] = {}, replaySerial = 0;    // its lanes in the order they came up
	float user[kEffects] = {};                            // this sample: env x depth
	// (lot 23) The depth heard: it follows the hand over a few ms (a tap elsewhere on the strip, a
	// fast drag moved a filter in one sample), and stays where it was once let go (the mouse let
	// go at 10 % threw the effect to 60 % for the length of its release).
	float doseNow[kEffects] = {};
	int lastFocus = E_LP;
	// (2026-11-04) Note: the row of pads touched last (row 0 = the lowest; the
	// display names its eight pads, line 4), and the effect each pad held
	// plays (a favourite and its twin above may both be held: let go of one,
	// the effect stays).
	int noteRow = 0;
	int8_t padFx[push::kPadRows][push::kPadCols];
	float holdEnergy = 0.5f;    // the strip while effects are held (and the latched ones)
	float energyOffset = 0.f;    // rackEnergy()
	float cvEnergy = 0.f;        // the ENERGY input, -1..+1
	float macroS = 0.f;
	bool famOn[kFamilies] = {true, true, true, true, true, true};
	uint8_t solo = 0;            // bit f: family f soloed (Track, row 2)
	int mode = MODE_NOTE;
	int devPage = DP_NONE;       // the Device page up (the flat pages of kTabs), 0 = none
	core::TabNav nav;
	bool deleteHeld = false, duplicateHeld = false, repeatHeld = false;
	// (r1) Shift + New fires when New is let go (the common rule); a pad held +
	// a tap on Shift = KEPT when Shift is let go, unless New came in between.
	bool shotArmed = false, shiftLockArmed = false;
	bool muteHeld = false, soloHeld = false;  // (lot 0812, A12) Core passes them on: the row is ignored meanwhile
	// (v2 styles melo) Shift + New held: row 1 = GEN a transition of a style into
	// the slot edited, the arrows its pages (styles::, core/StylePages.hpp).
	core::StylePager stylePager;
	uint32_t transSeed = 0x2545F491u;
	int transStyle = 0;
	styles::Plan transPlan;
	bool fixedHeld = false;  // (2026-11-04) Fixed Length + a pad of Clip = the slot's length
	// (2026-11-05) Accent held = everything struck at 100 %; Select held + a scene
	// = recalled as stored; Pan & Send held on another machine (core/OrageOverlay.hpp):
	// ORAGE's Note under the hands, whatever its own page.
	bool accentHeld = false, selectHeld = false, overlay = false;
	// (2026-11-05) The favourites, the player's: favs[row][col] (row 0 = the lowest).
	int8_t favs[2][8];
	int8_t favVar[2][8];  // (v4 balayage) each one's variant (FV_NONE: the effect as its knobs say)
	int8_t variantOn[kEffects];  // (v4 balayage) the variant an effect plays now (a favourite started it), -1 none
	int dupFx = -1;  // Duplicate held: the effect touched first (Note), -1 none
	int dupVar = FV_NONE;  // (v4 balayage) and its variant
	bool ecorceAfter = false;  // an ECORCE limits after ORAGE (the module says)
	// (2026-11-05) wave 3: THE XY PAD (XyPad.hpp). Double in Note = the 64 pads
	// are the XY pad of the effect selected (xyOn, not saved: a view); the two
	// controls each effect plays there (xyAxis: in the patch "xyAxes", the Undo;
	// not in the scenes nor the bank); the hand on it (xy).
	bool xyOn = false;
	// (lot1512 liste) XY Dose FULL: the effect under the finger at 100 %, whatever the press
	// (a new ORAGE; "xyFull" absent in a patch of before: the press, as before). Select +
	// encoder 1 / 2 on the XY pad = its X / Y axis, without opening MOD 1/3.
	bool xyFull = false;
	// (lot1512 liste, 14) SEVERAL EFFECTS UNDER ONE FINGER: pads held in Note when Double
	// opens the XY pad: the last held is the XY pad's effect (its axes), the others (two at
	// most, not the repeats) go under the finger with it: on with it, its dose, off with it.
	// Not saved (a view).
	int8_t xyWith[2] = {-1, -1};
	bool isXyWith(int e) const { return e >= 0 && (xyWith[0] == e || xyWith[1] == e); }
	int8_t xyAxis[kEffects][2];
	XyHand xy;
	bool xyKeeping = false;
	float xyGlide = 0.f, xyBack = 0.f, xyBackSpace = 0.f;  // per sample (setSampleRate)
	core::EncFire encFire[push::kEncoders];  // (2026-11-04) PAS 9/9 CLIP: PLAY, CLR LANE, CLEAR once a gesture
	int rollRate = 4;
	float rollEnv = 0.f;
	bool stripTouched = false;
	bool insert = false;  // the module says: ORAGE is Core's master insert
	// (lot 9, orage2) Who goes PAST ORAGE, a bit a part (core::MasterInsert): in the
	// patch and the Undo, not in the scenes nor the bank. kickParts: the channels whose
	// machine publishes a kick (the module looks). whoPage: Mute / Solo held + the row.
	uint32_t beside = 0, kickParts = 0;
	int whoPage = 0;
	// (2026-11-12, final) Where the master comes from (the module says, every
	// sample): a cable, the insert, a send bus, or nothing (and why). The
	// display says it when nothing comes; SEND is ignored as the insert (it
	// would leave the whole set silent).
	enum Feed { FEED_CABLE, FEED_INSERT, FEED_BUS, FEED_OFF, FEED_TAKEN, FEED_BUS_TAKEN, FEED_NO_CORE };
	int feed = FEED_CABLE;
	/// SEND as it plays: never while ORAGE is the master insert.
	bool sendOn() const { return on(G_SEND) && !insert; }
	bool unfed() const { return feed >= FEED_OFF; }
	// (2026-11-12, final) BYPASS in and out over 15 ms (core::InsertFade's time);
	// once bypassed the chain is emptied, nothing frozen comes back.
	float bypassMix = 0.f;  // 0 = the chain, 1 = the dry master
	bool bypassEmpty = true;
	// (2026-11-12, final) RETURN with nothing held: TENSION glides to 0 by the
	// next downbeat (from tenFrom at tenStart to 0 at tenEnd, ticks).
	bool tenReturn = false;
	float tenFrom = 0.f;
	double tenStart = 0.0, tenEnd = 1.0;
	// (2026-11-12, final) FILL: the rack's (Session, Accent held) or the hand's
	// (Shift + Accent): the master thrown into DELAY while it is held.
	bool fillRack = false, fillHand = false;
	float fillS = 0.f;  // its send, smoothed
	bool filling() const { return fillRack || fillHand; }
	int gateFx = E_LP;    // the GATE input: channel n holds effect gateFx + n
	bool gateWas[16] = {}, slotWas[16] = {};
	float duckEnv = 0.f;
	core::DuckGain duckLaw;  // (lot22)
	int impactLeft = 0;   // samples of the IMPACT trigger still out
	float outProgress = 0.f;

	// Clock.
	float sr = 48000.f;
	float coefSr = -1.f, coefDose = 1.f, coefLetGo = 0.f, coefFill = 0.f, coefGlide = 0.f, coefFast = 0.f, coefMacro = 0.f;  // (r4 perf)
	float coefColor = 0.f, colorS = 0.f;  // (v10) COLOR glides over 20 ms (a jump clicked)
	float duckRelAt = -1.f, duckRelSr = -1.f, duckRelCoef = 0.f;                             // (r4 perf)
	int64_t tick = 0;
	float tickPhase = 0.f;   // samples since the last tick
	bool extTick = false;
	int64_t extTickValue = 0;
	bool wasRunning = false;
	Clock clk;
	double samples = 0.0;    // since the start (for the scene buttons held)

	// Scenes.
	Scene scene[kScenes];
	int sceneNow = -1, sceneNext = -1;
	double sceneDown[kScenes];
	bool sceneDone[kScenes] = {};
	bool sceneFull[kScenes] = {};  // (2026-12-01) held on another filled scene: nothing stored, nothing at its release
	// (2026-11-04) THE CHAIN OF THE SCENES (core/SceneChain.hpp; `chain` is the
	// chain of the effects): a scene held + another tapped = the first chains
	// to the second; at the end of its bars (a pass = a bar on ORAGE) the next
	// one is recalled as a tap on the bar recalls it. In the patch
	// ("sceneChain"), the Undo; not in the scenes nor the bank.
	core::SceneChain<kScenes> sceneChain;
	bool runningNow = false;  // the transport, for the chain (the ticks run when it is stopped)
	// A hold that stored (half a second) before a second button made it a
	// chain: what that scene was, put back (the held button never stores).
	Scene storeWas;
	int storeWasScene = -1, storeWasNow = -1;
	int dupSource = -1;
	bool morphing = false;
	double morphStart = 0.0, morphLen = 1.0;
	float morphFrom[P_COUNT] = {}, morphTo[P_COUNT] = {};
	bool morphMask[P_COUNT] = {};

	// The scene crossfader (Shift + strip).
	bool xfTouch = false, xfOn = false;
	bool xfNew = false;  // the crossfade began with the touch that lasts
	int xfB = -1, xfPick = -1;
	float xfPos = 0.f;
	float xfFrom[P_COUNT] = {}, xfTo[P_COUNT] = {};
	bool xfMask[P_COUNT] = {};
	uint64_t xfOnlyA = 0, xfOnlyB = 0;
	float xfGain[kEffects];

	// Recorded transitions.
	Slot slot[kSlots];
	bool slotHeld[kSlots] = {};
	bool slotUsed[kSlots] = {};  // the press did something else than a tap
	int selected = 0;            // CLIP: the slot edited
	int recSlot = -1;
	bool recArmed = false, recOn = false;
	int64_t recStart = 0;
	int recBars = 4;
	uint8_t recLast[kLanes] = {};
	bool recFull = false;
	int playSlot = -1;
	bool playArmed = false;
	int64_t playStart = 0;
	int playIndex = 0;
	uint64_t leaving = 0;     // (lot 23) the effects the slot lets go on the next tick
	bool leavingAll = false;  // the next tick is its end
	int fixedBars = 0;  // Fixed Length (from the module, PlayWrite's)
	// The editor (Clip).
	int clipPage = 0;      // four bars a page
	int lane = E_LP;       // the lane drawn: an effect, or kEnergyLane
	int heldCell = -1;     // the pad of time held
	double cellDown = 0.0;
	bool cellUsed = false;
	int dupCell = -1;
	int cursorRow = 0;     // the row of pads the encoders draw (0 = row 8)
	int knobView = -1;     // (2026-11-03) Clip: the machine's knob lane shown (row 4, pad 8), -1 = none

	// A rack transition (charter: transition(), rackEnergy()).
	int tKind = 0;
	float tProg = 0.f, tStep = 1.f / (4 * kWholeTicks);
	float tLastProg = 0.f;
	bool tCut = false, tLanded = false;

	// THE MACHINES' KNOBS AND THE LINK WITH SESSION (2026-11-03, KnobLanes.hpp,
	// core/LiveLanes.hpp). `lanes`: the module's link with Core (the turns heard
	// through ORAGE's deck, the turns of a slot played back); nullptr = nobody
	// listens (a slot plays its effects only). The TRANS MAP: the slot each kind
	// of Session transition plays (index 1-4 = BUILD, CUT, BREAKDOWN, FADE; -1
	// = ORAGE's built-in sound only, the default), stretched to the
	// transition's length, alone (mapOnly) or on top of the built-in sound.
	core::LaneLink* lanes = nullptr;
	KnobPlayer kplay;
	int8_t mapSlot[5] = {-1, -1, -1, -1, -1};
	bool mapOnly[5] = {true, true, true, true, true};
	bool playStretch = false;  // the slot playing is a Session transition's (its time = the progress)
	int stretchAt = 0;         // where it is, in the slot's ticks
	bool tOwnOff = false;      // the built-in sound of the transition is replaced by its slot
	bool recKnobFull = false;  // the slot recording has no room for more knobs (said once)

	core::Guide guide;
	Shown shown;

	// The assignable jacks (core/ModIn.hpp): what is assigned (mod.a, in the
	// patch and the Undo, not in the scenes nor the bank), the jacks now, the
	// learn gesture. The amounts are Rack params of the module (after P_COUNT).
	// While a cabled jack has a target, modKnob is knob[] with the jacks on
	// (then the "*" slots, 0..1, after the P_COUNT params) and `live` points
	// to it: what the chain and the surface play from. Otherwise live = knob.
	core::ModIn mod;
	core::CvFrame cvFrame;
	float modKnob[kSelBase + kSelSlots] = {};
	const float* live = knob;
	int modSelId[kSelSlots];  // the param each "*" slot moved at the last sample, -1 none
	bool chainRan = false;    // the chain processed this sample (PMP/DUCK)
	bool cvPage() const { return devPage == DP_CVIN || devPage == DP_CVOUT; }

	// The editor of the panel (core/Editor.hpp): what it asks, what it shows.
	core::EditorLink editor;
	bool userSaveAsked = false;  // the panel's SAVE: the module saves (Instrument::userCapture)

	// Sixteen levels of undo, and redo (core/Undo.hpp): the whole machine.
	struct State {
		float knob[P_ALL];
		Scene scene[kScenes];
		Slot slot[kSlots];
		uint64_t latched;
		uint8_t dose[kEffects];  // as a scene's
		uint8_t fam, solo;
		int sceneNow, selected;
		core::ModAssign mod;  // the jacks: Undo takes a change of target back (the bank leaves them)
		core::LiveAssign live;  // the LIVE page (core/Live.hpp): the same
		int8_t mapSlot[5];      // the TRANS MAP (2026-11-03)
		bool mapOnly[5];
		core::SceneChain<kScenes> sceneChain;  // (2026-11-04) the chain of the scenes (the table)
		int8_t favs[2][8];                     // (2026-11-05) the favourites
		int8_t favVar[2][8];                   // (v4 balayage) their variants
		int8_t xyAxis[kEffects][2];            // (2026-11-05) wave 3: the axes of the XY pad
		bool xyFull;                           // (lot2012 orage2) XY Dose (MOD 1/3 encoder 8): Undo and the bank
		bool autoStore;                        // AUTO STORE and the SEND C: Undo (not the bank)
		float sendC[8];
		uint32_t beside;                       // (lot 9) who goes past ORAGE: the same
	};
	core::UndoStack<State> undo;
	State scratch;  // the state now, while an Undo swaps it
	// The bank (User, core/UserBank.hpp): the eight scenes, the sixteen slots
	// and the controls. userSnap is taken when User is pressed, userIn is
	// filled by the UI thread from a file.
	State userSnap, userIn;
	bool userInMap = false;  // userIn has a TRANS MAP (a set saved since 2026-11-03)
	bool userInFavs = false;  // (2026-11-05) userIn has favourites (else they stay)
	bool userInXy = false;    // (lot2012 orage2) userIn has the XY Dose (else it stays)

	Surface() {
		for (int i = 0; i < P_ALL; i++)
			knob[i] = playKnob[i] = paramRange(i).def;
		chain.knob = knob;
		factoryFavs();
		std::memcpy(xyAxis, kXyDefault, sizeof(xyAxis));  // (2026-11-05) wave 3
		for (double& d : sceneDown)
			d = -1.0;
		for (float& g : xfGain)
			g = 1.f;
		for (int& id : modSelId)
			id = -1;
		std::memset(padFx, -1, sizeof(padFx));
		std::memset(variantOn, -1, sizeof(variantOn));
		setSampleRate(48000.f);
		modTable();  // built here, not on the audio thread
		editor.showChains(true);  // (2026-11-04) the panel's "Chain to..."
		// (2026-11-03) Page 2 of Core's deck (core/Live.hpp): LIVE 9-14 the six
		// family levels, 15 TRANS AMT, 16 ENERGY (the encoders of TRACK).
		for (int f = 0; f < kFamilies; f++)
			liveSet.setDefault(core::kLiveSlots + f, modTable().findRef(G_LEVEL + f));
		liveSet.setDefault(core::kLiveSlots + 6, modTable().findRef(G_TRANS_AMT));
		liveSet.setDefault(core::kLiveSlots + 7, modTable().findRef(G_ENERGY));
	}
	void setSampleRate(float rate) {
		sr = rate;
		chain.setSampleRate(rate);
		// (2026-11-05) wave 3: the XY pad glides from pad to pad in ~12 ms; let go,
		// back to the controls in ~20 ms (a space in ~0.4 s: its tail does not jump).
		xyGlide = 1.f - std::exp(-1.f / (0.012f * rate));
		xyBack = 1.f - std::exp(-1.f / (0.02f * rate));
		xyBackSpace = 1.f - std::exp(-1.f / (0.4f * rate));
	}
	/// (2026-11-05) The favourites of the factory (kFavs).
	void factoryFavs() {
		for (int r = 0; r < 2; r++)
			for (int c = 0; c < 8; c++) {
				favs[r][c] = static_cast<int8_t>(kFavs[r][c]);
				favVar[r][c] = static_cast<int8_t>(kFavVarsFactory[r][c]);
			}
	}
	/// (v4 balayage) The favourites of before v4 (a patch from before the favourites).
	void factoryFavsV1() {
		for (int r = 0; r < 2; r++)
			for (int c = 0; c < 8; c++) {
				favs[r][c] = static_cast<int8_t>(kFavsV1[r][c]);
				favVar[r][c] = static_cast<int8_t>(FV_NONE);
			}
	}
	/// (v4 balayage) The variant favourite (row, col) plays (FV_NONE: none, or a row above).
	int favVariant(int row, int col) const {
		if (row < 0 || row > 1 || col < 0 || col > 7)
			return FV_NONE;
		return favVarFits(favVar[row][col], favs[row][col]) ? favVar[row][col] : static_cast<int>(FV_NONE);
	}
	/// (v4 balayage) What the display calls pad (row, col) of Note: a variant's name, else its effect's.
	const char* noteName(int row, int col) const {
		int v = favVariant(row, col);
		if (v >= 0)
			return kFavVar[v].name;
		int e = noteFx(row, col);
		return e >= 0 ? kFx[e].name : "";
	}
	/// (v4 balayage) The variant the KIND of `effect` is at now (FV_NONE: a plain one).
	int kindVariantNow(int effect) const {
		for (int v = 0; v < kFavVars; v++)
			if (kFavVar[v].effect == effect)
				return favVarOfKind(effect, static_cast<int>(std::lround(knob[fxParam(effect, kFavVar[v].control)])));
		return FV_NONE;
	}
	/// Note: the effect of a pad (row 0 = bottom), the favourites the player's.
	int noteFx(int row, int col) const {
		return row < 0 || row > 7 || col < 0 || col > 7 ? -1 : row >= 2 ? effectAt(row, col) : favs[row][col];
	}
	void reset() {
		chain.reset();
		for (Pad& p : pad)
			p = Pad();
		std::memset(padFx, -1, sizeof(padFx));
		for (int e = 0; e < kEffects; e++)
			trans[e] = transS[e] = replay[e] = replayS[e] = arr[e] = arrS[e] = 0.f;
		std::memset(holdAsk, 0, sizeof(holdAsk));  // (lot 9)
		std::memset(holdShown, 0, sizeof(holdShown));
		arrAny = holdAny = playCurve = false;
		mouseFx = -1;
		recArmed = recOn = false;
		recSlot = -1;
		playSlot = -1;
		playArmed = false;
		tKind = 0;
		morphing = false;
		sceneNext = -1;
		xfOn = xfTouch = false;
		for (float& g : xfGain)
			g = 1.f;
		heldCell = dupCell = -1;
		tenReturn = false;  // (2026-11-12, final) RETURN's glide, the FILL
		fillRack = fillHand = false;
		fillS = 0.f;
	}

	// --- params ---------------------------------------------------------------------
	/// A setting as it plays (the MOD jacks on: `live`); knob[] is where it is set.
	float g(int id) const { return live[id]; }
	bool on(int id) const { return live[id] > 0.5f; }
	void setKnob(int id, float v) {
		ParamRange r = paramRange(id);
		v = clampf(v, r.min, r.max);
		if (paramSwitch(id))
			v = std::round(v);
		if (knob[id] != v) {
			knob[id] = v;
			dirty = true;
		}
	}
	/// The law of every encoder of the house (2 % of the travel, Shift a tenth;
	/// a switch one position a turn).
	void nudge(int id, int delta, bool fine) {
		if (id < 0 || delta == 0)
			return;
		ParamRange r = paramRange(id);
		if (paramSwitch(id))
			setKnob(id, std::round(knob[id]) + (delta > 0 ? 1.f : -1.f));
		else
			setKnob(id, knob[id] + (r.max - r.min) * 0.02f * delta * (fine ? 0.1f : 1.f));
	}
	static const char* paramName(int id) {
		if (id < 0)
			return "";
		if (id < G_ENERGY)
			return kFx[id / kFxParams].p[id % kFxParams].name ? kFx[id / kFxParams].p[id % kFxParams].name : "";
		if (const char* n = extraDef(id).name)
			return n;
		for (int p = 0; p < device::kMap.count; p++)
			for (const core::DeviceControl& c : device::kMap.pages[p].control)
				if (c.param == id)
					return c.name;
		return "";
	}
	/// (v10) A name as a column of the display shows it: 8 characters fill the
	/// cell and glued to the next one ("Scr ResoScr Drv": 31 on 36 pages); the
	/// first space goes ("ScrReso"), the cell keeps a gap.
	static const char* cellName(const char* n, char* buf, size_t size) {
		if (!n || std::strlen(n) < 8 || size < 2)
			return n ? n : "";
		size_t o = 0;
		bool dropped = false;
		for (const char* q = n; *q && o + 1 < size; q++) {
			if (*q == ' ' && !dropped) {
				dropped = true;
				continue;
			}
			buf[o++] = *q;
		}
		buf[o] = 0;
		return buf;
	}
	/// (2026-11-05) A control of the effect the header names, without its tag:
	/// "Time", not "Rvb Time" (Note's encoders 1-4, SOURCE). The Device pages of
	/// two effects keep the tag.
	static const char* shortName(int id) {
		const char* n = paramName(id);
		if (id >= 0 && id < G_ENERGY)
			if (const char* sp = std::strchr(n, ' '))
				if (sp[1])
					return sp + 1;
		return n;
	}
	/// A control's value on the display: as it plays, with '~' in front, while
	/// a cabled MOD jack moves it (core/ModIn.hpp).
	void valueShown(int id, char* out, size_t size) const {
		float played;
		if (!modulated(id, played)) {
			paramValue(id, out, size);
			return;
		}
		char t[24];
		paramValue(id, t, sizeof(t), live);
		std::snprintf(out, size, "~%s", t);
		if (size > static_cast<size_t>(push::kDisplayColumnWidth))
			out[push::kDisplayColumnWidth] = 0;
	}
	void paramValue(int id, char* out, size_t size, const float* from = nullptr) const { paramValueIn(from ? from : knob, id, out, size); }
	/// Param `id` as the display writes it, read in `src` (the panel's editor
	/// calls it with the values the surface published).
	static void paramValueIn(const float* src, int id, char* out, size_t size) {
		if (size)
			out[0] = 0;
		if (id < 0)
			return;
		core::DeviceControl c{id, "", DEV_DIAL, nullptr};
		if (id < G_ENERGY) {
			const FxParamDef& d = kFx[id / kFxParams].p[id % kFxParams];
			if (!d.name)
				return;
			if (fxUnitText(id / kFxParams, id % kFxParams, src[id], out, size))
				return;  // (2026-11-05) wave 3: its unit ("420Hz", "1.8s"), read from the chain's formula
			c.kind = d.kind;
			c.steps = d.steps;
		}
		else if (extraDef(id).name) {
			ExtraDef x = extraDef(id);
			c.kind = x.kind;
			c.steps = x.steps;
			// (2026-11-05) COLOR: "LP 40%", "WIRE", "HP 40%".
			if (id == G_COLOR) {
				float cv = src[id] - 0.5f;
				if (std::fabs(cv) <= kColorWire)
					std::snprintf(out, size, "WIRE");
				else
					std::snprintf(out, size, "%s %d%%", cv < 0.f ? "LP" : "HP", static_cast<int>(std::lround(std::fabs(cv) * 200.f)));
				return;
			}
			// The LFO's destination: the name of the control it moves.
			if (isLfoParam(id) && (id - G_LFO) % kLfoParams == LFO_DEST) {
				int e = (id - G_LFO) / kLfoParams, d = static_cast<int>(std::lround(src[id]));
				const char* n = d == 0 ? "AMOUNT" : (kFx[e].p[d - 1].name ? kFx[e].p[d - 1].name : "--");
				std::snprintf(out, size, "%s", n);
				return;
			}
		}
		else
			for (int p = 0; p < device::kMap.count; p++)
				for (const core::DeviceControl& dc : device::kMap.pages[p].control)
					if (dc.param == id)
						c = dc;
		KnobParams kp(src);
		core::deviceValue(c, kp, out, size);
	}

	// --- undo -------------------------------------------------------------------------
	uint8_t famMask() const {
		uint8_t m = 0;
		for (int f = 0; f < kFamilies; f++)
			m |= famOn[f] ? 1u << f : 0u;
		return m;
	}
#ifdef PUSHRACK_APP
	// --- ALL SCENES (core/AllScenes.hpp): the settings of a scene (storeInto()) -----------------
	Scene allKept, allLive;
	core::AllMark allMark;
	void allFill(Scene& s) const {
		std::memcpy(s.value, knob, sizeof(s.value));
		std::memcpy(s.lfo, knob + G_LFO, sizeof(s.lfo));
		for (int i = 0; i < kSceneGlobalCount; i++)
			s.glob[i] = knob[kSceneGlobals[i]];
	}
	void allTake() { allFill(allKept); }
	const Scene& allNow() {
		allFill(allLive);
		return allLive;
	}
	int allScene() const { return sceneNow; }
	void allCapture(State& st) const { capture(st); }
	float* allAt(int id) {
		if (id >= 0 && id < kEffects * kFxParams)
			return &allKept.value[id];
		if (id >= G_LFO && id < G_LFO + kLfoCount)
			return &allKept.lfo[id - G_LFO];
		for (int i = 0; i < kSceneGlobalCount; i++)
			if (kSceneGlobals[i] == id)
				return &allKept.glob[i];
		return nullptr;
	}
	template <class F>
	void allEach(F f) {
		for (int s = 0; s < kScenes; s++) {
			if (!scene[s].used)
				continue;
			if (scene[s].full)
				f(scene[s]);
			else {  // a scene of an older patch keeps its effects only
				Scene t = scene[s];
				f(t);
				std::memcpy(scene[s].value, t.value, sizeof(t.value));
			}
		}
	}
	/// Not what the pads hold (latches, solo, families) nor ENERGY.
	template <class M>
	static void allVisit(M& m) {
		auto one = [&m](int id, auto at) {
			const ParamRange r = paramRange(id);
			m.set(at, r.min, r.max, paramSwitch(id));
		};
		for (int i = 0; i < kEffects * kFxParams; i++)
			one(i, [i](auto& s) -> auto& { return s.value[i]; });
		for (int i = 0; i < kLfoCount; i++)
			one(G_LFO + i, [i](auto& s) -> auto& { return s.lfo[i]; });
		for (int i = 0; i < kSceneGlobalCount; i++)
			one(kSceneGlobals[i], [i](auto& s) -> auto& { return s.glob[i]; });
	}
#endif
	void capture(State& st) const {
		std::memcpy(st.knob, knob, sizeof(knob));
		std::memcpy(st.scene, scene, sizeof(scene));
		std::memcpy(st.slot, slot, sizeof(slot));
		st.latched = latchedMask();
		dosesTo(st.dose);
		st.fam = famMask();
		st.solo = solo;
		st.sceneNow = sceneNow;
		st.selected = selected;
		st.mod = mod.a;
		st.live = liveSet.a;
		std::memcpy(st.mapSlot, mapSlot, sizeof(mapSlot));
		std::memcpy(st.mapOnly, mapOnly, sizeof(mapOnly));
		st.sceneChain.copyFrom(sceneChain);
		std::memcpy(st.favs, favs, sizeof(favs));
		std::memcpy(st.favVar, favVar, sizeof(favVar));  // (v4 balayage)
		std::memcpy(st.xyAxis, xyAxis, sizeof(xyAxis));  // (2026-11-05) wave 3
		st.xyFull = xyFull;  // (lot2012 orage2)
		st.autoStore = autoStore;
		std::memcpy(st.sendC, sendC, sizeof(sendC));
		st.beside = beside;  // (lot 9)
	}
	static bool sameSlot(const Slot& a, const Slot& b) {
		if (a.bars != b.bars || a.count != b.count || a.depth != b.depth || a.land != b.land || !a.knobs.same(b.knobs))
			return false;
		return std::memcmp(a.ev, b.ev, sizeof(Event) * static_cast<size_t>(a.count)) == 0;
	}
	void applyState(const State& st) {
		for (int i = 0; i < P_ALL; i++)
			if (isParam(i) && knob[i] != st.knob[i]) {
				knob[i] = st.knob[i];
				dirty = true;
			}
		std::memcpy(scene, st.scene, sizeof(scene));
		if (playSlot >= 0 && !sameSlot(slot[playSlot], st.slot[playSlot]))
			stopReplay();
		std::memcpy(slot, st.slot, sizeof(slot));
		applyLatched(st.latched, st.dose);
		for (int f = 0; f < kFamilies; f++)
			famOn[f] = (st.fam >> f) & 1u;
		solo = st.solo;
		sceneNow = st.sceneNow < kScenes ? st.sceneNow : -1;
		selected = st.selected >= 0 && st.selected < kSlots ? st.selected : 0;
		morphing = false;
		sceneNext = -1;
		xfOnlyA &= ~st.latched;  // what comes back latched stays
		xfOnlyB &= ~st.latched;
		xfDrop();
		for (int i = 0; i < core::kModIns; i++)
			dirty = dirty || mod.a.amount[i] != st.mod.amount[i];  // the amounts are Rack params
		mod.a = st.mod;
		liveSet.a = st.live;
		for (int k = 0; k < 5; k++) {
			mapSlot[k] = st.mapSlot[k] >= 0 && st.mapSlot[k] < kSlots ? st.mapSlot[k] : -1;
			mapOnly[k] = st.mapOnly[k];
		}
		sceneChain.copyFrom(st.sceneChain);
		for (int r = 0; r < 2; r++)
			for (int c = 0; c < 8; c++)
			{
				favs[r][c] = st.favs[r][c] >= 0 && st.favs[r][c] < kEffects ? st.favs[r][c] : static_cast<int8_t>(kFavs[r][c]);
				favVar[r][c] = static_cast<int8_t>(favVarFits(st.favVar[r][c], favs[r][c]) ? static_cast<int>(st.favVar[r][c]) : static_cast<int>(FV_NONE));  // (v4 balayage)
			}
		// (2026-11-05) wave 3: the axes of the XY pad.
		for (int e = 0; e < kEffects; e++)
			for (int k = 0; k < 2; k++)
				xyAxis[e][k] = xyAxisValid(e, st.xyAxis[e][k]) ? st.xyAxis[e][k] : kXyDefault[e][k];
		xyFull = st.xyFull;  // (lot2012 orage2) XY Dose
		autoStore = st.autoStore;
		std::memcpy(sendC, st.sendC, sizeof(sendC));
		beside = st.beside;  // (lot 9)
	}
	/// The doses KEEP froze, as a scene and the patch hold them.
	uint8_t doseOf(int e) const {
		const Pad& p = pad[e];
		return p.latched && p.lockDose >= 0.f ? static_cast<uint8_t>(1 + std::lround(100.f * clampf(p.lockDose, 0.f, 1.f))) : 0;
	}
	void dosesTo(uint8_t* d) const {
		for (int e = 0; e < kEffects; e++)
			d[e] = doseOf(e);
	}
	void applyLatched(uint64_t mask, const uint8_t* dose) {
		for (int e = 0; e < kEffects; e++) {
			bool want = (mask >> e) & 1u;
			if (want && (!pad[e].latched || pad[e].barRelease)) {  // RETURN was to let it go on the 1: it stays
				pad[e].barRelease = false;
				latch(e, clk, 100);
			}
			else if (!want && pad[e].latched)
				unlatch(e);
			if (want && doseOf(e) != dose[e])  // latched already too: its dose is the one asked for
				pad[e].lockDose = 0.01f * static_cast<float>(static_cast<int>(dose[e]) - 1);
		}
	}
	/// Before a gesture that changes the machine: one entry of the sixteen.
	void keep(const char* fmt, int n = 0) {
		if (State* st = undo.keep(fmt, n))
			capture(*st);
	}
	void keep(const char* fmt, const char* s) {  // (patterns32) "scene B3 recalled"
		if (State* st = undo.keep(fmt, s))
			capture(*st);
	}
	/// Before a turn of an encoder: one entry for the whole gesture.
	void keepGesture(int id, const char* what) {
		if (State* st = undo.keepGesture(id, "%s", what))
			capture(*st);
	}
	/// (lot 9, orage2) Who goes in, by the mouse or the Push: a part in / past it, this one
	/// only (again: all), all, all but the machines with a kick (again: all). A machine
	/// that comes later goes in.
	void who(int op, int part = 0) {
		if (!insert) {
			guide.say("WHO GOES IN: only as the insert");
			return;
		}
		int8_t parts[core::MasterInsert::kReturns + 1];
		const int n = partsThere(parts);
		uint32_t there = 0;
		for (int i = 0; i < n; i++)
			there |= 1u << parts[i];
		part = Chain::clampi(part, 0, core::MasterInsert::kReturns);
		const uint32_t bit = 1u << part;
		const uint32_t kick = kickParts & there;
		uint32_t want = 0;
		if (op == WHO_TOGGLE)
			want = beside ^ bit;
		else if (op == WHO_ONLY)
			want = (beside & there) == (there & ~bit) ? 0u : there & ~bit;
		else if (op == WHO_NOKICK) {
			if (!kick) {
				guide.say("NO KICK: no kick machine here");
				return;
			}
			want = beside == kick ? 0u : kick;
		}
		if (want != beside)
			keep("who goes in");
		beside = want;
		char name[9];
		partName(part, name);
		if (!(beside & there))
			guide.say("INTO ORAGE: everybody");
		else if (op == WHO_NOKICK)
			guide.say("INTO ORAGE: all but the kick");
		else if (op == WHO_ONLY)
			guide.say("INTO ORAGE: %s only", name);
		else
			guide.say("%s: %s", name, beside & bit ? "past ORAGE, dry" : "into ORAGE");
	}
	/// Mute or Solo held: the part under button `i` of the row, -1 none, -2 the next page.
	int whoAt(int i) const {
		int8_t parts[core::MasterInsert::kReturns + 1];
		const int n = partsThere(parts), last = push::kRowButtons - 1;
		if (n <= push::kRowButtons)
			return i < n ? parts[i] : -1;
		if (i == last)
			return -2;
		const int k = (whoPage * last < n ? whoPage * last : 0) + i;
		return k < n ? parts[k] : -1;
	}
	void whoPress(int i, bool only) {
		const int part = whoAt(i);
		if (part >= 0)
			who(only ? WHO_ONLY : WHO_TOGGLE, part);
		else if (part == -2) {
			int8_t parts[core::MasterInsert::kReturns + 1];
			whoPage = (whoPage + 1) * (push::kRowButtons - 1) < partsThere(parts) ? whoPage + 1 : 0;
		}
	}
	/// Mute or Solo held: the row and the display say who goes in.
	void drawWho(core::Canvas& cv) const {
		cv.setLine(1, "");
		cv.setLine(2, "");
		char bottom[push::kDisplayWidth + 1];
		std::snprintf(bottom, sizeof(bottom), "%s", !insert ? "ORAGE is not Core's master insert: who goes in is not played"
		                                         : soloHeld ? "SOLO + a button: this one only goes into ORAGE (again: all)"
		                                                    : "MUTE + a button: past ORAGE, dry (again: into it)");
		for (int i = 0; i < push::kRowButtons; i++) {
			const int part = whoAt(i);
			if (part == -1) {
				cv.setLower(i, push::ButtonColor::Off, push::Led::Off);
				continue;
			}
			if (part == -2) {
				cv.setLower(i, push::ButtonColor::Amber, push::Led::Dim);
				cv.setColumn(1, i, "more");
				continue;
			}
			char name[9];
			partName(part, name);
			const bool past = (beside >> part) & 1u;
			cv.setLower(i, past ? push::ButtonColor::Amber : push::ButtonColor::Green, past ? push::Led::Dim : push::Led::Full);
			cv.setColumn(1, i, name);
			cv.setColumn(2, i, past ? "past" : "in");
		}
		cv.setBottom(bottom);
	}
	/// (corrmod, M18) INIT (Delete held + Browse), as on the machines that had it: the effect
	/// the pages show: its controls, its LFO and its links; its family's level, the scenes
	/// and the transitions stay.
	void startAgain() {
		keep("Start again");
		unlatchAll();
		stopReplay();
		finishRecording(true);
		for (int i = 0; i < P_ALL; i++)
			if (isParam(i)) setKnob(i, paramRange(i).def);
		for (bool& f : famOn) f = true;
		solo = 0;
		sceneNext = -1;
		if (sceneNow >= 0) storeInto(sceneNow);
	}
	void soundInit() {
		const int e = focusA();
		if (e < 0 || e >= kEffects)
			return;
		keep("INIT %s", kFx[e].name);
		for (int k = 0; k < kFxParams; k++)
			setKnob(fxParam(e, k), paramRange(fxParam(e, k)).def);
		for (int k = 0; k < kLfoParams; k++)
			setKnob(lfoParam(e, k), paramRange(lfoParam(e, k)).def);
		dirty = true;
		const int left = mod.initModsOf(modTable(), [e](const core::ModTarget& m) {
			for (int k = 0; k < kFxParams; k++)
				if (m.ref == fxParam(e, k))
					return true;
			for (int k = 0; k < kLfoParams; k++)
				if (m.ref == lfoParam(e, k))
					return true;
			return false;
		});
		char msg[48];
		core::ModIn::initText(msg, sizeof(msg), kFx[e].name, left);
		guide.say("%s", msg);
	}
	void keepSlot(int s, const char* fmt, int n) {
		(void) s;
		keep(fmt, n);
	}
	/// (v2 styles melo) GEN: a transition of style `st` (styles::Style) into the
	/// slot edited: its bars, its landing, its lanes (a value a sixteenth, a move
	/// written only where the value changes), the strip's ENERGY. One entry of
	/// Undo; the slot plays as a slot drawn by hand (PLAY, Shift + its pad).
	float genLiberty = 0.f;  // (lot 1212 styles) Instrument's LIBERTE (libertySet)
	int libertyTurns = 0;    // (ergo) detents of the page's LIBERTE, taken by the Instrument after the event
	void genTransition(int st, uint32_t seed) {
		if (st < 0 || st >= styles::TS_COUNT)
			return;
		styles::Plan& pl = transPlan;  // a member (1.3 kB): two ORAGE never share it
		int bars = 4;
		bool land = true;
		constexpr int kTicks16 = kWholeTicks / 16;
		styles::plan(st, seed, pl, bars, land, genLiberty, barT() / kTicks16, core::meter::beatTicks() / kTicks16);  // (lot 1212 styles) LIBERTE
		int s = selected >= 0 && selected < kSlots ? selected : 0;
		writePlan(s, "GEN T%d", pl, bars, land);
		transStyle = st;
		guide.say("GEN T%d %.8s: %d bars%.8s", s + 1, styles::kStyleNames[st], bars, land ? " +LAND" : "");
	}
	/// A plan into slot `s`, one entry of Undo.
	void writePlan(int s, const char* what, const styles::Plan& pl, int bars, bool land) {
		if (playSlot == s)
			stopReplay();
		keepSlot(s, what, s + 1);
		Slot& sl = slot[s];
		sl.empty();
		sl.bars = bars;
		sl.land = land;
		sl.depth = 1.f;
		constexpr int kTicks16 = kWholeTicks / 16;
		int last[styles::kPlanLanes];
		for (int& l : last)
			l = -1;
		for (int i = 0; i < pl.steps && sl.count < kMaxEvents; i++)
			for (int m = 0; m < styles::kPlanLanes && sl.count < kMaxEvents; m++) {
				if (pl.lane[m] < 0 || pl.v[m][i] == last[m])
					continue;
				last[m] = pl.v[m][i];
				sl.ev[sl.count++] = Event{static_cast<uint16_t>(i * kTicks16), static_cast<uint8_t>(pl.lane[m]), pl.v[m][i]};
			}
	}
	/// The panel's GEN and MODEL (PA_SLOT_FILL): slot `s` edited, filled, and
	/// played from the next bar when the clock runs.
	void slotFill(int s, int what) {
		if (s >= 0 && s < kSlots)
			selectSlot(s);
		if (what >= 1 && what <= 4) {
			int bars = 4;
			bool land = true;
			if (!styles::model(what, barT() / (kWholeTicks / 16), transPlan, bars, land))
				return;
			writePlan(selected, "MODEL T%d", transPlan, bars, land);
			guide.say("T%d = %s: %d bar%s", selected + 1, kKindNames[what], bars, bars > 1 ? "s" : "");
		}
		else {
			transSeed = transSeed * 1664525u + 1013904223u + static_cast<uint32_t>(tick);
			genTransition(what >= 16 ? what - 16 : transStyle, transSeed);
		}
		if (runningNow && slot[selected].used())
			tapSlot(selected);
	}
	void genTransitionPress(int col, bool row3 = false) {
		int st = row3 ? stylePager.styleAtRow3(col, styles::TS_COUNT) : stylePager.styleAt(col, styles::TS_COUNT);  // (lot 1212 styles) row 3: the page after
		if (st < 0)
			return;
		transSeed = transSeed * 1664525u + 1013904223u + static_cast<uint32_t>(tick);
		genTransition(st, transSeed);
	}
	void keepScene(int s, const char* fmt, int n) {
		(void) s;
		keep(fmt, n);
	}
	void keepScene(int s, const char* fmt, const char* tag) {  // (patterns32)
		(void) s;
		keep(fmt, tag);
	}
	/// Undo, or with Shift Redo: "UNDO 3/16 : scene 2 recalled".
	void undoPress(bool redo = false) {
		char msg[64];
		capture(scratch);
		bool ok = redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg));
		if (ok) {
			applyState(scratch);
			// (2026-11-19, reana3) What waited for the 1 (RETURN, Shift + UNLATCH)
			// no longer waits: the effects are as they were, and stay.
			for (Pad& p : pad)
				p.barRelease = false;
		}
		guide.say("%s", msg);
	}
	uint32_t undoSerial() const { return undo.serial; }

	// --- who has the encoders ---------------------------------------------------------
	/// The effects held, the last pressed first.
	int heldOrder(int which) const {
		int best = -1, second = -1;
		for (int e = 0; e < kEffects; e++) {
			if (!pad[e].held)
				continue;
			if (best < 0 || pad[e].serial > pad[best].serial) {
				second = best;
				best = e;
			}
			else if (second < 0 || pad[e].serial > pad[second].serial)
				second = e;
		}
		return which == 0 ? best : second;
	}
	bool anyHeld() const { return heldOrder(0) >= 0; }
	int focusA() const {
		int a = heldOrder(0);
		return a >= 0 ? a : lastFocus;
	}
	int focusB() const { return heldOrder(1); }
	/// (2026-11-05) Pan & Send held elsewhere: ORAGE is its Note, whatever its page.
	bool paged() const { return devPage > DP_NONE && !overlay; }
	/// (2026-11-18, fix4) A page of ORAGE's own is shown (a Device tab, Clip,
	/// Track): Core's deck of a machine (core/LiveLanes.hpp) leaves the encoders
	/// to it; Note gives them back to the deck.
	bool ownEncoders() const { return paged() || view() != MODE_NOTE; }
	/// What the pads show: the mode's, or the editor on "+" COURBES.
	int view() const { return overlay ? static_cast<int>(MODE_NOTE) : devPage == DP_CURVES ? static_cast<int>(MODE_CLIP) : mode; }
	/// The Rack param encoder `enc` of Device page `page` turns, -1 = none (or a setting that is no param).
	int pageParam(int page, int enc) const {
		if (page <= DP_NONE || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders)
			return -1;
		int s = kPageSlots[page].s[enc];
		if (s < 0 || s >= kExtra)
			return -1;
		int e = focusA();
		if (s >= kSelLevel)
			return G_LEVEL + familyOf(e);
		if (s >= kSelLfo)
			return lfoParam(e, s - kSelLfo);
		if (s >= kSel)
			return kFx[e].p[s - kSel].name ? fxParam(e, s - kSel) : -1;
		if (s < G_ENERGY && !kFx[s / kFxParams].p[s % kFxParams].name)
			return -1;
		return s;
	}
	/// The Rack param encoder `i` turns as the Push stands, -1 = nothing (or no
	/// param: the editor's levels, a setting of a slot). Automation follows it.
	int encoderParam(int i) const {
		if (i < 0 || i >= push::kEncoders)
			return -1;
		if (paged())
			return pageParam(devPage, i);
		if (view() == MODE_CLIP)
			return -1;
		if (mode == MODE_TRACK)
			return i < kFamilies ? G_LEVEL + i : (i == 6 ? G_TRANS_AMT : G_ENERGY);
		return liveParam(i);
	}

	// --- the LIVE page (core/Live.hpp): the eight encoders of NOTE -----------------------
	core::Live liveSet;
	bool livePage() const { return !paged() && view() == MODE_NOTE; }
	/// A target's ref onto a param: "*" follows the effect held last (as on its tab).
	int liveResolve(int s) const {
		int e = focusA();
		if (s >= kSelLevel && s < kExtra)
			return G_LEVEL + familyOf(e);
		if (s >= kSelLfo && s < kExtra)
			return lfoParam(e, s - kSelLfo);
		if (s >= kSel && s < kExtra)
			return kFx[e].p[s - kSel].name ? fxParam(e, s - kSel) : -1;
		return s;
	}
	/// The param LIVE encoder `i` turns: the one it was given, or its own.
	int liveParam(int i) const {
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i))
			return liveResolve(m->ref);
		return liveOwn(i);
	}
	/// What encoder `i` of NOTE turns of its own (as before the LIVE page).
	int liveOwn(int i) const {
		if (i < 0 || i >= core::kLiveSlots)
			return -1;
		int e = focusA();
		if (i < 4)
			return kFx[e].p[i].name ? fxParam(e, i) : -1;
		// (2026-11-05) Heard at once: TENSION, COLOR, the LFO depth, ECHO (TRANS
		// AMT and BASE, set once, are in Device: MACHINE, SOURCE).
		static constexpr int kNoteGlobals[4] = {G_ENERGY, G_COLOR, -1, G_ECHO};
		return i == 6 ? lfoParam(e, LFO_DEPTH) : kNoteGlobals[i - 4];
	}
	/// The gesture of the Undo for LIVE encoder `i` turning `id`.
	int liveGesture(int i, int id) const { return liveSet.assigned(i) ? 3000 + id : 10 * MODE_NOTE + i; }
	/// Push Core's console: LIVE encoder `i`, as NOTE turns it.
	void liveEncoder(int i, int delta, bool fine) {
		int id = i >= 0 && i < core::kLiveAll ? liveParam(i) : -1;  // LIVE 9-16: page 2 of Core's deck
		if (id < 0)
			return;
		keepGesture(liveGesture(i, id), paramName(id));
		nudge(id, delta, fine);
		if (id < G_ENERGY)
			lastFocus = id / kFxParams;
		else if (isLfoParam(id))
			lastFocus = (id - G_LFO) / kLfoParams;
	}
	int liveColumn(int i, char* name, size_t ns, char* value, size_t vs) const {
		int id = liveParam(i);
		if (const core::ModTarget* m = liveSet.targetOf(modTable(), i)) {
			// (2026-11-04) A "*" control (the effect held last): its real name, "Rvb Time", not "Ctrl 1".
			if (m->prefix[0] == '*' && id >= 0 && paramName(id)[0])
				std::snprintf(name, ns, "%s", paramName(id));
			else
				core::Live::nameOf(*m, name, ns);
		}
		else
			std::snprintf(name, ns, "%s", id < 0 && core::Live::page2(i) ? "--" : i < 4 ? shortName(id) : paramName(id));
		valueShown(id, value, vs);
		return liveSet.target(i);
	}
	/// The name encoder `i` has of its own (what Delete + a finger brings back).
	const char* liveOwnName(int i) const { return paramName(liveOwn(i)); }
	void liveTouch(int i, bool down) {
		if (i < 0 || i >= core::kLiveSlots)
			return;
		liveSet.touch(i, down && livePage());
		if (!down || !livePage() || !deleteHeld)
			return;
		char msg[48];
		if (liveSet.assigned(i)) {
			keep("LIVE back");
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
		else if (q == DP_NONE && liveSet.learning >= 0) {
			std::snprintf(msg, sizeof(msg), "LIVE %d: learn off", liveSet.learning + 1);
			liveSet.cancel();
			guide.say("%s", msg);
		}
	}
	/// Learning: the control of a tab (its param) takes the place.
	bool liveLearn(int id) {
		if (!liveSet.learnWants(modTable(), id))
			return false;
		char msg[48];
		keep("LIVE");
		liveSet.learnTurn(modTable(), id);
		liveSet.assignedText(liveSet.lastLearned, modTable(), "", msg, sizeof(msg));
		guide.say("%s", msg);
		return true;
	}
	void takeLiveAsk() {
		int s, index;
		if (!liveSet.takeAsk(s, index))
			return;
		keep("LIVE");
		liveSet.applyAsk(s, index, modTable());
		char msg[48];
		liveSet.askText(s, modTable(), s < core::kLiveSlots ? liveOwnName(s) : "", msg, sizeof(msg));
		guide.say("%s", msg);
	}

	// --- the Device tabs --------------------------------------------------------------
	/// Core's Device button (Instrument::ownDevicePage): 0 = no page, a flat
	/// page of kTabs, 0xFF Device (the next sub-page of the tab, or the tab
	/// shown last), 0xFE Shift + Device, 0xFD Add Effect (FX).
	void devicePage(int q) {
		liveDevice(q);
		if (q == 0xFF || q == 0xFE)
			q = nav.next(tabs(), q == 0xFE);
		else if (q == 0xFD)
			q = tabs().page(core::TAB_FX, nav.sub[core::TAB_FX]);
		q = dpOf(q);
		if (q == devPage)
			return;
		int before = view();
		nav.show(tabs(), flatOf(q));
		devPage = q;
		if (view() != before) {
			heldCell = dupCell = -1;
			slotsLeft();
		}
	}
	/// (2026-11-04 fix) The view changed under a slot held in Clip: its release
	/// plays nothing (it launched the slot in Note).
	void slotsLeft() {
		for (int s = 0; s < kSlots; s++)
			if (slotHeld[s])
				slotUsed[s] = true;
	}
	void tabPress(int tab) {
		if (nav.press(tabs(), tab))
			devicePage(nav.shown);
	}
	// --- the tabs (dekel vue: SIMPLE gone, every ORAGE is EXPERT) ---------------------------
	const core::TabSet& tabs() const { return kTabsExpert; }
	/// A flat page -> its DevPage (0 = none).
	int dpOf(int flat) const { return flat <= 0 || flat > kDevPages ? DP_NONE : flat; }
	/// A DevPage -> its flat page (0 = none).
	int flatOf(int dp) const { return dp <= DP_NONE || dp > kDevPages ? 0 : dp; }
	// --- (r2) SEND C: ORAGE as the rack's third send, fed by each machine --------------------
	// The module (Orage.cpp, the menu "Push Core's Send C") sums what each Push
	// slot's machine hands to Core (core::AudioLink, no cable) times its send
	// here, and hands ORAGE's out to Core as its own channel. Saved by the
	// module ("sendC"; absent: off, every send 0).
	float sendC[8] = {};
	char sendCName[8][9] = {};  // the machine of each slot (the module, twice a second)
	void setMode(int m) {
		int before = view();
		devicePage(DP_NONE);
		if (m != mode)
			heldCell = dupCell = -1;
		mode = m;
		if (view() != before)
			slotsLeft();
	}

	// --- the pads ---------------------------------------------------------------------
	float beatSeconds(float bpm) const { return 60.f / std::max(bpm, 20.f); }
	void gateOn(int e, const Clock& c, bool now) {
		Pad& p = pad[e];
		float v = clampf((p.velocity - 1) / 126.f, 0.f, 1.f);
		float spb = c.spt * kPPQN / sr;  // seconds a beat
		// (2026-11-05) The velocity's fade: FILTER and SPACE only; the rest on time.
		float attack = velocityFade(e) ? 0.003f + (1.f - v) * (1.f - v) * spb : 0.003f;
		float release = std::max(0.004f, 0.5f * c.spt / sr);  // (lot 23) 10 ms at 125 (30 before): the 1 comes back whole
		if (e == E_SILENCE)
			attack = release = 0.001f + 0.03f * k(E_SILENCE, 1);
		p.env.setTimes(attack, release, sr);
		p.releaseWaiting = p.shot = false;
		if (!now && ((quantised(e) && on(G_QUANT)) || (e == E_SILENCE && silenceRate() > 0))) {
			p.waiting = true;
			return;
		}
		open(e, c);
	}
	int silenceRate() const {
		static const int kRate[4] = {0, 6, 12, 24};
		return kRate[Chain::clampi(static_cast<int>(std::lround(live[fxParam(E_SILENCE, 0)])), 0, 3)];
	}
	float k(int e, int c) const { return live[fxParam(e, c)]; }
	void open(int e, const Clock& c) {
		Pad& p = pad[e];
		p.waiting = false;
		p.parked = false;
		p.env.gate = true;
		if (e == E_FREEZE)
			freezeGrabUntil = c.pos + grabTicks();
		if (isRiser(e))
			startRiser(e, c);
		else if (isOneShot(e))
			fire(e, c, depthOf(e));
	}
	double freezeGrabUntil = -1.0;
	double grabTicks() const {
		static const int kGrab[4] = {6, 12, 24, 12};  // (lot 6, effets) SPECTRUM: an eighth
		return kGrab[Chain::clampi(static_cast<int>(std::lround(k(E_FREEZE, 0))), 0, 3)];
	}
	/// (lot 0812B basse) `landAt` >= 0: the tick it lands on (a slot played
	/// back: the slot's end, the drop), not its own Bars.
	void startRiser(int e, const Clock& c, double landAt = -1.0) {
		int bars = 1 << Chain::clampi(static_cast<int>(std::lround(k(e, 0))), 0, 4);
		double pos = c.pos;
		if (landAt > pos + 1.0 && e != E_DOWNLIFT) {
			chain.startRiser(e, pos, landAt, c.tick);
			return;
		}
		double bar = core::meter::current().barStartD(pos);
		double land;
		if (e == E_DOWNLIFT)
			land = pos + bars * barT();
		else if (pos - bar < barT() / 8.0)  // just after a bar line: it counts from that bar
			land = bar + bars * barT();
		else {
			// (2026-11-18, fix2) Conductor::landingTick's rule: less than a beat
			// before the next bar line, it lands one bar further (tapped on the
			// "1", the clock still a hair before the bar line, it played nothing).
			double next = bar + barT();
			if (next - pos < barT() / 4.0)
				next += barT();
			land = next + (bars - 1) * barT();
		}
		chain.startRiser(e, pos, land, c.tick);
	}
	/// (lot 23) `dose` says how hard it falls (the hand's was always whole, and came back 4 dB
	/// under it from a recording): 100 % whole, 60 % -2.2 dB, 30 % -5.2.
	void fire(int e, const Clock& c, float dose) {
		chain.startRiser(e, c.pos, c.pos + 1.0, c.tick);
		chain.voice[e - E_NOISEUP].gain = std::sqrt(clampf(dose, 0.f, 1.f));
		if (e == E_IMPACT)
			impactLeft = static_cast<int>(0.001f * sr) + 1;  // the IMPACT output: a 1 ms trigger
	}
	void gateOff(int e) {
		Pad& p = pad[e];
		if (isOneShot(e) && p.waiting) {  // a short tap: it sounds on the grid (tickEvent closes it)
			p.shot = true;
			return;
		}
		p.waiting = false;
		if (e == E_SILENCE && silenceRate() > 0 && p.env.gate) {
			p.releaseWaiting = true;
			return;
		}
		p.env.gate = false;
	}
	void latch(int e, const Clock& c, int velocity) {
		Pad& p = pad[e];
		p.latched = true;
		p.byHand = false;  // (lot 9) the hand says so after it
		p.lockDose = -1.f;
		p.velocity = velocity;
		gateOn(e, c, false);
	}
	/// IMPACT, SUBDROP with HOLD, Shift or the mouse: struck at every press, never latched.
	void strike(int e, int velocity) {
		Pad& p = pad[e];
		p.latched = p.barRelease = false;
		p.lockDose = -1.f;
		p.pressure = 0.f;
		p.velocity = velocity;
		p.env.gate = false;
		gateOn(e, clk, false);
		p.shot = true;
		guide.say("%s", kFx[e].name);
	}
	void unlatch(int e) {
		Pad& p = pad[e];
		if (isOneShot(e))
			p.waiting = false;
		p.latched = false;
		p.lockDose = -1.f;
		p.barRelease = false;
		if (!p.held && !p.cvHeld)
			gateOff(e);
	}
	void unlatchAll() {
		xfDrop();
		for (int e = 0; e < kEffects; e++)
			if (pad[e].latched)
				unlatch(e);
	}
	/// (2026-11-17, fix) The UNLATCH button: all off, and the tails of the
	/// space effects it lets go fade out over 1.5 s, then are emptied (a
	/// latched loop no longer keeps sounding after "all off").
	void unlatchButton() {
		unsigned spaces = 0;
		for (int e = E_REVERB; e <= E_ROOM; e++)
			if (pad[e].latched && !pad[e].held && !pad[e].cvHeld)
				spaces |= 1u << (e - E_REVERB);
		unlatchAll();
		if (spaces)
			chain.fadeTails(spaces, 1.5f);
		// A riser tapped runs to its downbeat (4 bars): "all off" stops those not
		// held (a riser of a Session transition goes on).
		for (int e = E_NOISEUP; e <= E_REVCYM; e++)
			if (chain.riserOn(e) && !chain.voice[e - E_NOISEUP].external && !pad[e].held && !pad[e].cvHeld)
				chain.stopRiser(e);
	}
	/// (2026-11-19, reana3) Shift + UNLATCH: the latched effects (the hand's,
	/// not those a GATE input holds) stay as they play until the next 1, then
	/// go, as RETURN lets the pads held go (the kick back on the bar, whole;
	/// the spaces ring on). A pad held keeps playing. Shift + RETURN, or
	/// UNLATCH, still does it at once.
	void unlatchOnBar() {
		int n = 0;
		for (int e = 0; e < kEffects; e++) {
			Pad& p = pad[e];
			if (!p.latched || p.held || p.cvHeld || p.barRelease)
				continue;
			if (n == 0)
				keep("UNLATCH on the 1");
			if (p.lockDose < 0.f && !isSwitchFx(e))
				p.lockDose = depthOf(e);
			p.redose = false;
			p.barRelease = true;
			n++;
		}
		if (n)
			guide.say("UNLATCH: %d off on the next 1", n);
		else
			guide.say("UNLATCH: nothing latched");
	}
	uint64_t latchedMask() const {
		uint64_t m = 0;
		for (int e = 0; e < kEffects; e++)
			if (pad[e].latched)
				m |= uint64_t(1) << e;
		return m;
	}
	/// The depth of an effect: BASE, and the pressure for the rest; the strip
	/// (holdEnergy: the effects held, and the latched ones, which follow the
	/// strip too), the rack's energy and the ENERGY input.
	/// (2026-11-05) A switch plays at 100 %, and everything with Accent held; a
	/// pad latched as it played keeps the dose it had (KEEP).
	float depthOf(int e) const {
		const Pad& p = pad[e];
		if (accentHeld || isSwitchFx(e))
			return 1.f;
		if (xyFull && xy.fx >= 0 && (xy.fx == e || isXyWith(e)) && p.held)  // (lot1512 liste) XY Dose FULL
			return 1.f;
		if (p.mouse >= 0.f && p.held)  // (lot 9) the height of the mouse
			return p.mouse;
		if (p.latched && !p.held && p.lockDose >= 0.f)
			return p.lockDose;
		return handDose(e, p.pressure);
	}
	float handDose(int e, float pressure) const {
		(void) e;
		float base = g(G_BASE);
		float d = base + (1.f - base) * pressure;
		float energy = clampf(holdEnergy + energyOffset + cvEnergy, 0.f, 1.f);
		return clampf(d * (0.4f + 1.2f * energy), 0.f, 1.f);
	}
	/// (2026-11-05) KEEP: the pads held now, latched as they play (the dose
	/// frozen). A pad held + a tap on Shift, or pedal 1. True = some were.
	bool lockHeld() {
		if (xy.fx >= 0 && !xyKeeping)
			return xyKeep();  // (2026-11-05) wave 3: a finger on the XY pad: kept where it is
		int n = 0, last = -1;
		for (int e = 0; e < kEffects; e++) {
			Pad& p = pad[e];
			if (!p.held)
				continue;
			if (n == 0)
				keep("kept as it plays");
			p.lockDose = isSwitchFx(e) ? -1.f : depthOf(e);
			p.latched = p.byHand = true;
			p.riserRun = false;
			p.redose = false;
			p.barRelease = false;  // (2026-11-12, final) KEEP wins over a RETURN asked
			n++;
			last = e;
		}
		if (n == 1)
			guide.say("%s: KEPT %d%%", kFx[last].name, static_cast<int>(std::lround(100.f * depthOf(last))));
		else if (n > 1)
			guide.say("KEPT: %d effects", n);
		return n > 0;
	}

	// --- (2026-11-12, final) RETURN: the plain master back on the next downbeat ----------
	/// The next downbeat after clock position `pos` (ticks).
	static double nextBar(double pos) { return core::meter::current().nextBarD(pos); }
	/// An effect off now, whoever held it (the hand, a latch, a RETURN waiting).
	void releaseNow(int e) {
		Pad& p = pad[e];
		p.held = p.latched = p.redose = p.riserRun = p.barRelease = p.shot = false;
		p.lockDose = -1.f;
		if (p.cvHeld)
			return;  // the GATE input still holds it
		p.waiting = p.releaseWaiting = false;
		p.env.gate = false;
		if (isRiser(e))
			chain.stopRiser(e);
	}
	/// Something RETURN would do now: pads held, or TENSION up.
	bool returnHas() const { return anyHeld() || knob[G_ENERGY] > 0.f || latchedMask(); }
	/// Something RETURN waits for the downbeat to finish.
	bool returnWaiting() const {
		if (tenReturn)
			return true;
		for (const Pad& p : pad)
			if (p.barRelease)
				return true;
		return false;
	}
	/// Button 5 of Note's row (and Track's, and Pan & Send's). Pads held: each
	/// latched as it plays (as KEEP) until the next 1, the fingers may let go;
	/// it fades out over the tick before the 1 and is off on it (the kick back
	/// on the bar, whole). Nothing held: TENSION glides to 0 by the next 1.
	/// `now` (Shift): at once. True = something to return.
	bool returnPress(bool now) {
		int n = 0, last = -1;
		// (2026-11-18, fix4) HOLD on (every press latches, pedal 1 too): no pad is
		// ever held, so RETURN found nothing ("hold KILL LO, RETURN, the bass on
		// the 1" did nothing). There the latched effects are the hand's: they go.
		// (corrjeu, 24/12) The same without HOLD: no pad under the hand, the effects
		// latched with Shift (KILL LO) go too, and TENSION with them: the plain master.
		const bool holdMode = !anyHeld();
		for (int e = 0; e < kEffects; e++) {
			Pad& p = pad[e];
			if (!(p.held || (holdMode && p.latched && !p.cvHeld)))
				continue;
			if (n == 0)
				keep("RETURN");
			n++;
			last = e;
			if (now) {
				releaseNow(e);
				continue;
			}
			p.lockDose = isSwitchFx(e) ? -1.f : depthOf(e);
			p.byHand = p.byHand || p.held;
			p.latched = true;
			p.redose = false;
			p.riserRun = false;
			p.barRelease = true;
		}
		if (n > 0) {
			if (n == 1)
				guide.say("%s: %s", kFx[last].name, now ? "off" : "off on the next 1");
			else
				guide.say("RETURN: %d effects %s", n, now ? "off" : "off on the 1");  // (v10) under 34
			if (!holdMode || knob[G_ENERGY] <= 0.f)
				return true;
		}
		if (knob[G_ENERGY] <= 0.f) {
			guide.say("RETURN: nothing up (hold pads)");
			return false;
		}
		if (n == 0)
			keep("TENSION to 0");
		if (now) {
			tenReturn = false;
			setKnob(G_ENERGY, 0.f);
			if (n == 0)
				guide.say("TENSION: 0");
			return true;
		}
		tenReturn = true;
		tenFrom = tenShown = knob[G_ENERGY];
		tenStart = clk.pos;
		tenEnd = nextBar(clk.pos);
		if (tenEnd - tenStart < kPPQN)  // less than a beat left: a glide, not a jump (the 1 after)
			tenEnd += barT();
		if (n == 0)
			guide.say("TENSION: to 0 on the next 1");
		return true;
	}
	/// (2026-11-12, final) FILL held / let go: the rack's (Session, Accent held:
	/// Instrument::onRackFill) or the hand's (Shift + Accent). While either holds
	/// it, the master is thrown into DELAY (as ECHO at half: its time and
	/// feedback, FX 1/5), and the echoes ring on when it is let go: the end of
	/// a phrase, on top of the other machines' own fills (nothing replaced).
	void fill(bool on, bool rack) {
		bool was = filling();
		(rack ? fillRack : fillHand) = on;
		if (filling() && !was)
			guide.say("FILL: thrown into DELAY");
	}
	/// At every sample: TENSION gliding to 0 (any other hand on it stops the glide).
	void tensionReturn() {
		if (!tenReturn)
			return;
		double span = tenEnd - tenStart;
		float x = span > 0.0 ? clampf(static_cast<float>((clk.pos - tenStart) / span), 0.f, 1.f) : 1.f;
		float want = tenFrom * (1.f - x);
		if (std::fabs(knob[G_ENERGY] - tenShown) > 1e-6f) {  // moved by another hand: it has it
			tenReturn = false;
			return;
		}
		setKnob(G_ENERGY, x >= 1.f ? 0.f : want);
		tenShown = knob[G_ENERGY];
		if (x >= 1.f)
			tenReturn = false;
	}
	float tenShown = 0.f;  // what the glide wrote last
	/// At every tick: the pads RETURN let go on the downbeat.
	void barReleaseTick(const Clock& c) {
		int64_t toBar = barT() - core::meter::tickInBar(c.tick);
		if (toBar != 1 && toBar != barT())
			return;
		for (int e = 0; e < kEffects; e++) {
			Pad& p = pad[e];
			if (!p.barRelease)
				continue;
			if (toBar == 1) {
				// The tick before the 1: out over it, to nothing on the downbeat.
				p.env.down = std::max(p.env.value, 1e-6f) / std::max(1.f, c.spt);
				p.env.gate = false;
				p.waiting = p.releaseWaiting = false;
				continue;
			}
			bool fading = !p.env.gate && p.env.value < 0.05f;  // the tick before did its fade
			releaseNow(e);
			if (!fading)
				p.env.down = 1.f / std::max(1.f, 0.003f * sr);  // asked inside the last tick: 3 ms
		}
	}

	// --- (ultime v2) New: MUTATE of the effect held, around its anchor --------------------
	// New = the controls of the effect held (the one pressed last; none held:
	// the one touched last) move around their anchor (its controls as they were
	// before the first New; a turn by hand since = a new anchor); its level / mix
	// (the fourth control) stays. Delete + New = back to the anchor. Shift + New
	// = a shot of a favourite drawn at random: latched to the next downbeat (as
	// RETURN lets go). Nothing saved: a gesture (one entry of Undo each).
	float mutAnchor[kEffects][kFxParams] = {};
	float mutOut[kEffects][kFxParams] = {};
	bool mutHas[kEffects] = {};
	uint32_t mutRng = 0x6D2B79F5u;
	float mutUni() {
		mutRng ^= mutRng << 13;
		mutRng ^= mutRng >> 17;
		mutRng ^= mutRng << 5;
		return (mutRng >> 8) * (1.f / 16777216.f);
	}
	/// The effect New mutates: the pad held pressed last, else the one touched last.
	int mutTarget() const {
		int e = -1;
		uint32_t s = 0;
		for (int i = 0; i < kEffects; i++)
			if (pad[i].held && (e < 0 || pad[i].serial > s)) {
				e = i;
				s = pad[i].serial;
			}
		return e >= 0 ? e : std::min(std::max(lastFocus, 0), kEffects - 1);
	}
	/// Its controls are still what the last New left (no hand since).
	bool mutStill(int e) const {
		if (!mutHas[e])
			return false;
		for (int k2 = 0; k2 < kFxParams; k2++)
			if (knob[fxParam(e, k2)] != mutOut[e][k2])
				return false;
		return true;
	}
	void newPress(bool shiftDown) {
		// (lot1512 surface) "a button, a family": Shift + New = GEN as on every
		// machine (a transition of the last style, a new seed, into the slot
		// edited); the favourite's SHOT moved to Fixed Length + New.
		if (shiftDown) {
			transSeed = transSeed * 1664525u + 1013904223u + static_cast<uint32_t>(tick);
			genTransition(transStyle, transSeed);
			return;
		}
		if (fixedHeld && !deleteHeld) {
			favShot();
			return;
		}
		int e = mutTarget();
		if (deleteHeld) {
			if (!mutStill(e)) {
				guide.say("MUTATE %s: no variation", kFx[e].name);
				return;
			}
			keep("back to the anchor");
			for (int k2 = 0; k2 < kFxParams; k2++)
				setKnob(fxParam(e, k2), mutAnchor[e][k2]);
			mutHas[e] = false;
			guide.say("MUTATE %s: anchor back", kFx[e].name);  // (v10) under 34
			return;
		}
		keep("MUTATE");
		mutRng ^= static_cast<uint32_t>(serial * 2654435761u + static_cast<uint32_t>(e) * 40503u + static_cast<uint32_t>(tick));
		if (!mutRng)
			mutRng = 0x6D2B79F5u;
		mutateOne(e);
		guide.say("MUTATE %s  Del+New=back", kFx[e].name);
	}
	/// (r2) Effect `e`'s controls around their anchor (the caller kept the Undo, drew the dice).
	void mutateOne(int e) {
		if (!mutStill(e))
			for (int k2 = 0; k2 < kFxParams; k2++)
				mutAnchor[e][k2] = knob[fxParam(e, k2)];
		for (int k2 = 0; k2 < (kFx[e].p[kFxParams - 1].kind == DEV_SWITCH ? kFxParams : kFxParams - 1); k2++) {  // the fourth (level / mix) stays; (SONS4) a KIND there moves
			const FxParamDef& d = kFx[e].p[k2];
			if (!d.name)
				continue;
			int id = fxParam(e, k2);
			ParamRange r = paramRange(id);
			float v = mutAnchor[e][k2];
			if (d.steps == kOldNames && v < 0.5f)
				continue;  // (lot 6, effets) a kill stays a kill
			if (d.steps == kOldNames)
				r.min = 1.f;
			if (d.kind == DEV_SWITCH && (std::strstr(d.name, "Kind") || std::strstr(d.name, "Range"))) {
				// (2026-11-18, fix2) A KIND (Pu Range, Dl Kind, Rc Kind): any other
				// position, not only the neighbours of the anchor (WHOOSH, SIREN DN,
				// TRILL, SHEPARD UP were never drawn from the factory settings).
				int n = static_cast<int>(std::lround(r.max - r.min)) + 1;
				int a = static_cast<int>(std::lround(v - r.min));
				if (n > 1 && mutUni() < 0.35f)
					v = r.min + static_cast<float>((a + 1 + std::min(n - 2, static_cast<int>(mutUni() * (n - 1)))) % n);
			}
			else if (d.kind == DEV_SWITCH) {
				if (mutUni() < 0.35f)
					v = std::round(v) + (mutUni() < 0.5f ? -1.f : 1.f);
				if (v < r.min || v > r.max)
					v = std::round(mutAnchor[e][k2]) + (v < r.min ? 1.f : -1.f);
			}
			else
				v += (mutUni() + mutUni() - 1.f) * 0.25f * (r.max - r.min);
			setKnob(id, v);
		}
		for (int k2 = 0; k2 < kFxParams; k2++)
			mutOut[e][k2] = knob[fxParam(e, k2)];
		mutHas[e] = true;
	}
	// --- (r2) the rack's GEN / MUTATE / ANCHOR (Session, a scene held + New) ---------------
	// ORAGE was "without". MUTATE = every effect latched now (none: the one
	// touched last) around its anchor, as New does to the one held; GEN = a
	// favourite's shot, as Shift + New; ANCHOR = every effect MUTATE moved and
	// nobody turned since, back. `seed` 0 = ORAGE's own dice. One entry of Undo.
	void rackMutate(uint32_t seed) {
		if (seed)
			mutRng = seed;
		keep("rack MUTATE");
		int n = 0;
		for (int e = 0; e < kEffects; e++)
			if (pad[e].latched) {
				mutateOne(e);
				n++;
			}
		if (!n)
			mutateOne(mutTarget());
		guide.say("MUTATE rack: %d fx  Del+New=back", n ? n : 1);
	}
	void rackGen(uint32_t seed) {
		if (seed)
			mutRng = seed;
		favShot();
	}
	/// (lot 0812F gensons) The rack's GEN in a style of the rack (styles::Style):
	/// a transition of it into the slot edited (genTransition: its Undo, its words).
	void rackGenStyle(uint32_t seed, int st) {
		if (seed)
			transSeed = seed;
		else
			transSeed = transSeed * 1664525u + 1013904223u + static_cast<uint32_t>(tick);
		genTransition(st, transSeed);
	}
	void rackAnchor() {
		bool any = false;
		for (int e = 0; e < kEffects && !any; e++)
			any = mutStill(e);
		if (!any) {
			guide.say("MUTATE: no variation to leave");
			return;
		}
		keep("back to the anchors");
		for (int e = 0; e < kEffects; e++)
			if (mutStill(e)) {
				for (int k2 = 0; k2 < kFxParams; k2++)
					setKnob(fxParam(e, k2), mutAnchor[e][k2]);
				mutHas[e] = false;
			}
		guide.say("MUTATE: back to the anchors");
	}
	/// Fixed Length + New (lot1512 surface; Shift + New before): one of the
	/// sixteen favourites at random, latched to the next downbeat.
	void favShot() {
		int fr = mutUni() < 0.5f ? 0 : 1, fc = std::min(static_cast<int>(mutUni() * 8.f), 7);
		int e = favs[fr][fc];
		if (e < 0 || e >= kEffects)
			return;
		variantOn[e] = static_cast<int8_t>(favVariant(fr, fc));  // (v4 balayage) a SIREN shot is a siren
		variantNow(e);
		Pad& p = pad[e];
		if (!p.latched) {
			p.pressure = 0.f;
			latch(e, clk, 100);
			p.byHand = true;
		}
		p.barRelease = true;
		lastFocus = e;
		guide.say("SHOT: %.12s on the downbeat", noteName(fr, fc));  // (v6) shorter
	}
	void padDown(int e, int velocity, const Context& c) {
		Pad& p = pad[e];
		lastFocus = e;
		// (2026-11-05) A riser running on to its downbeat: a new touch (or
		// Delete + the pad) stops it.
		if (p.riserRun && !c.shift) {
			p.riserRun = false;
			gateOff(e);
			chain.stopRiser(e);
			guide.say("%s: stopped", kFx[e].name);
			return;
		}
		// (lot 0812F finitions) Select + WAH / VOWEL / RADIO = LOW KEEP off / on
		// (the kick and the bass kept under the effect: on by default).
		if (selectHeld && orage::Chain::lowKeepBit(e) >= 0) {
			chain.setLowKeep(e, !chain.lowKept(e));
			guide.say("%s: LOW KEEP %s", kFx[e].name, chain.lowKept(e) ? "on" : "off");
			return;
		}
		if (deleteHeld) {
			keep("controls reset");
			for (int k2 = 0; k2 < kFxParams; k2++)
				setKnob(fxParam(e, k2), paramRange(fxParam(e, k2)).def);
			guide.say("%s: controls reset", kFx[e].name);
			return;
		}
		if (c.shift || on(G_HOLD)) {
			if (isOneShot(e)) {
				strike(e, velocity);
				return;
			}
			if (p.latched) {
				unlatch(e);
				guide.say("%s: off", kFx[e].name);
			}
			else {
				p.pressure = 0.f;
				latch(e, clk, velocity);
				p.byHand = true;
				guide.say("%s: latched", kFx[e].name);
			}
			return;
		}
		if (!p.held && !p.env.gate) {
			p.pressure = 0.f;
			p.velocity = velocity;
			gateOn(e, clk, false);
		}
		else if (!p.env.gate || p.releaseWaiting)
			gateOn(e, clk, false);
		p.redose = p.latched && !p.held;
		p.held = true;
		p.serial = ++serial;
		// A fresh hand: the depth starts in the middle, unless latched effects
		// play (they keep the depth the strip gave them).
		if (!anyOtherHeld(e) && !latchedMask())
			holdEnergy = 0.5f;
	}
	bool anyOtherHeld(int e) const {
		for (int i = 0; i < kEffects; i++)
			if (i != e && pad[i].held)
				return true;
		return false;
	}
	void padUp(int e) {
		Pad& p = pad[e];
		if (!p.held)
			return;
		p.held = false;
		// (2026-11-05) A latched pad held again and let go: it keeps the dose
		// the strip gave it (its pressure gone). A riser runs on to its downbeat.
		if (p.latched && p.redose && !isSwitchFx(e) && !accentHeld)
			p.lockDose = handDose(e, 0.f);
		p.redose = false;
		if (!p.latched && !p.cvHeld && isRiser(e) && p.env.gate && chain.riserOn(e) && !chain.sirenVoice(e)) {  // (SONS4) the siren stops with the hand
			p.riserRun = true;
			return;
		}
		if (!p.latched && !p.cvHeld)
			gateOff(e);
	}
	/// (2026-11-04) A pad of Note let go: its effect is let go unless its twin
	/// (a favourite and its family's pad) is still held.
	void noteRelease(int row, int col) {
		if (row < 0 || row >= push::kPadRows || col < 0 || col >= push::kPadCols)
			return;
		int fx = padFx[row][col];
		padFx[row][col] = -1;
		if (fx < 0)
			fx = effectAt(row, col);  // as before: a pad pressed in another view
		if (fx < 0)
			return;
		// (2026-11-04 fix) That one too: let go only when no pad holds the effect.
		for (int r = 0; r < push::kPadRows; r++)
			for (int c2 = 0; c2 < push::kPadCols; c2++)
				if (padFx[r][c2] == fx)
					return;
		padUp(fx);
	}
	/// (2026-11-05) THE FAVOURITES ARE THE PLAYER'S. Duplicate held: the first
	/// effect touched (any pad of Note), then a favourite = that favourite plays
	/// it. Delete + a favourite changed = the factory one back (unchanged: Delete
	/// + pad resets its controls, as before). True = the press was this gesture.
	bool favouriteGesture(int row, int col, int fx) {
		bool fav = row < 2;
		if (deleteHeld && fav && (favs[row][col] != kFavs[row][col] || favVar[row][col] != kFavVarsFactory[row][col])) {
			keep("favourite back");
			favs[row][col] = static_cast<int8_t>(kFavs[row][col]);
			favVar[row][col] = static_cast<int8_t>(kFavVarsFactory[row][col]);
			guide.say("FAV %d.%d = %.14s (factory)", row + 1, col + 1, noteName(row, col));
			return true;
		}
		if (!duplicateHeld)
			return false;
		if (dupFx < 0 || !fav) {
			// (v4 balayage) The variant in use goes with it: a favourite's own, else
			// the KIND its knob is at (REVCYM turned to SIREN UP gives a SIREN UP).
			dupFx = fx;
			dupVar = fav && favVariant(row, col) >= 0 ? favVariant(row, col) : kindVariantNow(fx);
			guide.say("%s > tap a favourite pad", dupVar >= 0 ? kFavVar[dupVar].name : kFx[fx].name);
			return true;
		}
		if (favs[row][col] != dupFx || favVar[row][col] != dupVar) {
			keep("favourite");
			favs[row][col] = static_cast<int8_t>(dupFx);
			favVar[row][col] = static_cast<int8_t>(favVarFits(dupVar, dupFx) ? dupVar : FV_NONE);
		}
		guide.say("FAV %d.%d = %s", row + 1, col + 1, noteName(row, col));
		dupFx = -1;
		dupVar = FV_NONE;
		return true;
	}
	/// (2026-11-05) Pan & Send held on another machine or page of Core: ORAGE's
	/// Note under the hands (core/OrageOverlay.hpp). Let go: its own page again;
	/// what is latched plays on, a pad still held is let go by its release.
	void setOverlay(bool on) {
		if (on == overlay)
			return;
		int before = view();
		overlay = on;
		if (view() != before) {
			heldCell = dupCell = -1;
			slotsLeft();
		}
	}
	// --- (2026-11-05) wave 3: THE XY PAD (XyPad.hpp) ----------------------------------------
	/// The 64 pads are the XY pad: Double tapped in Note (Pan & Send held too).
	bool xyActive() const { return xyOn && !paged() && view() == MODE_NOTE; }
	/// Double: the XY pad on / off. Only in Note (lit there; dark elsewhere: nothing).
	void xyToggle() {
		if (paged() || view() != MODE_NOTE)
			return;
		xyOn = !xyOn;
		int e = focusA();
		xyWith[0] = xyWith[1] = -1;  // (lot1512 liste, 14)
		if (xyOn) {
			int n = 0;
			for (int w = 0; w < kEffects && n < 2; w++)
				if (w != e && pad[w].held && !(w >= E_RPT4 && w <= E_RPT32))
					xyWith[n++] = static_cast<int8_t>(w);
			if (n)
				lastFocus = e;  // the last held stays the effect of the pad when the hand lets go
		}
		if (xyOn && xyWith[0] >= 0)
			guide.say("XY %.8s +%.8s%s%.8s", kFx[e].name, kFx[xyWith[0]].name, xyWith[1] >= 0 ? " +" : "", xyWith[1] >= 0 ? kFx[xyWith[1]].name : "");
		else if (xyOn)
			guide.say("XY %.9s:%.9s/%.9s", kFx[e].name, xyAxisName(e, xyAxis[e][0]),  // (v6) shorter
			          xyAxisName(e, xyAxis[e][1]));
		else
			guide.say("XY PAD off: effects on the pads");
	}
	/// A pad of the XY pad pressed. Delete + a pad = the axes of the effect back
	/// to the factory's.
	void xyDown(int row, int col, int velocity) {
		if (deleteHeld) {
			int e = focusA();
			if (xyAxis[e][0] != kXyDefault[e][0] || xyAxis[e][1] != kXyDefault[e][1]) {
				keep("XY axes back");
				xyAxis[e][0] = kXyDefault[e][0];
				xyAxis[e][1] = kXyDefault[e][1];
			}
			guide.say("XY %s: factory axes", kFx[e].name);
			return;
		}
		if (duplicateHeld)
			return;
		bool first = xy.count == 0;
		xy.push(row * push::kPadCols + col);
		if (first) {
			xy.base = focusA();
			xy.kept = false;
		}
		xyMove(row, col, velocity, first);
		if (first)  // (lot1512 liste, 14) the effects that go with it
			for (int8_t w : xyWith)
				if (w >= 0 && w != xy.fx)
					xyPress(w, velocity);
	}
	/// The finger is on pad (row, col): the effect there (RATE: the division),
	/// its two controls' values.
	void xyMove(int row, int col, int velocity, bool first) {
		int b = xy.base;
		if (b < 0)
			return;
		int ax = xyAxis[b][0], ay = xyAxis[b][1];
		int e = xyPlayed(b, ax, ay, col, row);
		xy.col = col;
		xy.row = row;
		if (e != xy.fx) {
			if (xy.fx >= 0)
				padUp(xy.fx);
			xyPress(e, velocity);
			xy.fx = e;
		}
		for (int k = 0; k < 2; k++) {
			int id = xyParam(e, k ? ay : ax);
			float t = id >= 0 ? xyValue(id, xyTravel(k ? row : col)) : 0.f;
			// A new control (or a new hand): there at once, unless the controls
			// still glide back from the hand before (the same control).
			bool fromTail = first && xy.tailFx >= 0 && xy.tailParam[k] == id;
			if (id != xy.param[k] && !fromTail)
				xy.now[k] = t;
			xy.param[k] = id;
			xy.target[k] = t;
		}
		xy.tailFx = -1;
		xy.tailParam[0] = xy.tailParam[1] = -1;
	}
	/// The effect under the finger held, as a pad of Note held (no latch here:
	/// the hand latches with KEEP).
	void xyPress(int e, int velocity) {
		Pad& p = pad[e];
		lastFocus = e;
		p.riserRun = false;
		if (!p.held && !p.env.gate) {
			p.pressure = 0.f;
			p.velocity = velocity;
			gateOn(e, clk, false);
		}
		else if (!p.env.gate || p.releaseWaiting)
			gateOn(e, clk, false);
		p.redose = p.latched && !p.held;
		p.held = true;
		p.serial = ++serial;
		if (!anyOtherHeld(e) && !latchedMask())
			holdEnergy = 0.5f;
	}
	/// A pad of the XY pad let go (true: it was one). The last finger: the
	/// effect let go and its controls glide back, unless KEPT (Shift held, HOLD).
	bool xyUp(int cell, bool shift) {
		if (!xy.remove(cell))
			return false;
		if (xy.count > 0) {
			int t = xy.top();
			xyMove(t / push::kPadCols, t % push::kPadCols, xy.fx >= 0 ? pad[xy.fx].velocity : 100, false);
			return true;
		}
		int e = xy.fx;
		if (e < 0) {
			xy.clear();
			return true;
		}
		if ((shift || on(G_HOLD)) && !xy.kept)
			xyKeep();
		if (xy.kept)
			for (int k = 0; k < 2; k++)
				if (xy.param[k] >= 0)
					setKnob(xy.param[k], xy.target[k]);  // where the finger left them (the KEEP's Undo covers it)
		if (!xy.kept) {
			xy.tailFx = e;
			xy.tailParam[0] = xy.param[0];
			xy.tailParam[1] = xy.param[1];
		}
		padUp(e);
		for (int8_t w : xyWith)  // (lot1512 liste, 14) off with it (KEPT: latched with it by the KEEP, as pads held)
			if (w >= 0 && w != e && pad[w].held)
				padUp(w);
		xy.clear();
		return true;
	}
	/// KEEP on the XY pad: the effect latched as it plays (its dose), its two
	/// controls set where the finger is. One entry of Undo (the controls of before).
	bool xyKeep() {
		if (xy.fx < 0)
			return false;
		xyKeeping = true;
		bool any = lockHeld();  // its Undo: the controls as they were (the hand plays over them)
		xyKeeping = false;
		for (int k = 0; k < 2; k++)
			if (xy.param[k] >= 0)
				setKnob(xy.param[k], xy.target[k]);
		xy.kept = true;
		return any;
	}
	/// MOD 1/3, encoders 6-7 (XY X, XY Y): the axis `k` of the effect selected.
	/// RATE on one axis only.
	void xyAxisTurn(int k, int step) {
		int e = focusA();
		int a = xyAxisStep(e, xyAxis[e][k], step);
		if (a == XA_RATE && xyAxis[e][1 - k] == XA_RATE)
			a = xyAxisStep(e, a, step);
		if (a != xyAxis[e][k] && !(a == XA_RATE && xyAxis[e][1 - k] == XA_RATE)) {
			keepGesture(608 + k, "XY axis");
			xyAxis[e][k] = static_cast<int8_t>(a);
		}
		guide.say("XY %.8s: %.8s = %.8s", kFx[e].name, k ? "Y" : "X", xyAxisName(e, xyAxis[e][k]));
	}
	/// The panel's editor: axis `k` of the effect selected = `a` (an axis it can have).
	void xyAxisSet(int k, int a, int gesture) {
		int e = focusA();
		if (!xyAxisValid(e, a) || a == xyAxis[e][k] || (a == XA_RATE && xyAxis[e][1 - k] == XA_RATE))
			return;
		keepGesture(gesture, "XY axis");
		xyAxis[e][k] = static_cast<int8_t>(a);
	}
	/// Each sample, after the LFOs and the pressure: the finger's two controls
	/// into playKnob[] (gliding from pad to pad; a switch at once); let go, they
	/// glide back to the controls (a switch when the effect is out).
	void xyControls() {
		bool finger = xy.fx >= 0;
		if (!finger && xy.tailFx < 0)
			return;
		bool copied = chain.knob == playKnob;
		auto put = [&](int id, float v) {
			if (!copied) {
				std::memcpy(playKnob, live, sizeof(playKnob));
				copied = true;
			}
			playKnob[id] = v;
		};
		if (finger) {
			for (int k = 0; k < 2; k++) {
				int id = xy.param[k];
				if (id < 0)
					continue;
				xy.now[k] = paramSwitch(id) ? xy.target[k] : xy.now[k] + (xy.target[k] - xy.now[k]) * xyGlide;
				put(id, xy.now[k]);
			}
		}
		else {
			int e = xy.tailFx;
			float a = familyOf(e) == F_SPACE ? xyBackSpace : xyBack;
			bool done = true;
			for (int k = 0; k < 2; k++) {
				int id = xy.tailParam[k];
				if (id < 0)
					continue;
				float to = copied ? playKnob[id] : live[id];
				if (paramSwitch(id)) {
					if (pad[e].env.value > 0.f) {
						put(id, xy.now[k]);
						done = false;
					}
					continue;
				}
				ParamRange r = paramRange(id);
				xy.now[k] += (to - xy.now[k]) * a;
				if (std::fabs(to - xy.now[k]) > 1e-4f * (r.max - r.min)) {
					put(id, xy.now[k]);
					done = false;
				}
			}
			if (done)
				xy.tailFx = -1;
		}
		if (copied)
			chain.knob = playKnob;
	}
	/// The GATE input: channel n holds effect gateFx + n (as a pad held, velocity 100).
	void cvDown(int e) {
		Pad& p = pad[e];
		p.cvHeld = true;
		if (!p.held && !p.env.gate) {
			p.pressure = 0.f;
			p.velocity = 100;
			gateOn(e, clk, false);
		}
		else if (!p.env.gate || p.releaseWaiting)
			gateOn(e, clk, false);
	}
	void cvUp(int e) {
		Pad& p = pad[e];
		if (!p.cvHeld)
			return;
		p.cvHeld = false;
		if (!p.held && !p.latched)
			gateOff(e);
	}

	// --- the transition slots ------------------------------------------------------------
	void slotDown(int s) {
		slotHeld[s] = true;
		slotUsed[s] = false;
		if (view() == MODE_CLIP)
			selectSlot(s);
		if (deleteHeld) {
			slotUsed[s] = true;
			if (slot[s].used()) {
				keepSlot(s, "T%d cleared", s + 1);
				slot[s].empty();
				if (playSlot == s)
					stopReplay();
				guide.say("T%d: cleared", s + 1);
			}
			return;
		}
		if (duplicateHeld) {
			slotUsed[s] = true;
			if (dupSource < 100) {
				if (!slot[s].used()) {
					guide.say("T%d: empty, nothing to copy", s + 1);
					return;
				}
				dupSource = 100 + s;
				guide.say("COPY T%d: to which slot?", s + 1);
			}
			else {
				int from = dupSource - 100;
				keepSlot(s, "T%d replaced", s + 1);
				slot[s] = slot[from];
				dupSource = -1;
				guide.say("T%d copied to T%d", from + 1, s + 1);
			}
		}
	}
	void selectSlot(int s) {
		if (s != selected)
			clipPage = 0;
		selected = s;
	}
	void slotUp(int s, bool shift) {
		if (!slotHeld[s])
			return;
		slotHeld[s] = false;
		if (slotUsed[s])
			return;
		if (view() == MODE_CLIP && !shift)
			return;  // a tap selects it
		tapSlot(s);
	}
	void tapSlot(int s) {
		if (s < 0 || s >= kSlots)
			return;
		if (!slot[s].used()) {
			guide.say("T%d: empty (hold it + Record)", s + 1);
			return;
		}
		if (playSlot == s && (playArmed || replaying())) {
			stopReplay();
			guide.say("T%d: stop", s + 1);
			return;
		}
		stopReplay();
		playSlot = s;
		playArmed = true;
		guide.say("T%d: from the next bar, %d bar%.4s", s + 1, slot[s].bars, slot[s].bars > 1 ? "s" : "");
	}
	bool replaying() const { return playSlot >= 0 && !playArmed; }
	void stopReplay(bool glide = false) {
		playSlot = -1;
		leaving = 0, leavingAll = false;
		playArmed = playCurve = false;
		for (float& r : replay)
			r = 0.f;
		replayEnergy = -1.f;
		// The machines' knobs it moved: back where they were (RETURN) or left (KEEP).
		// (2026-11-17, fix) glide: at a landing / the end of a slot, over an eighth (returnStep in tickEvent).
		kplay.stop([this](const KnobLane& l, int d) { knobSend(l, d); }, glide);
		playStretch = false;
	}
	// --- the machines' knobs (KnobLanes.hpp, core/LiveLanes.hpp) -----------------------------
	/// A turn of a slot played back, for Core to send to the machine.
	void knobSend(const KnobLane& l, int d) {
		while (lanes && d) {
			int part = d > 30000 ? 30000 : d < -30000 ? -30000 : d;
			core::KnobTurn t;
			t.id = l.id;
			t.slot = l.slot;
			t.fine = l.fine;
			t.delta = static_cast<int16_t>(part);
			lanes->play.push(t);
			d -= part;
		}
	}
	/// A turn Core sent through ORAGE's deck: written in the slot recording.
	void knobHeard(const core::KnobTurn& t) {
		if (!recOn || recSlot < 0 || !t.delta)
			return;
		int64_t at = tick - recStart;
		if (at < 0 || at >= int64_t(recBars) * barT())
			return;
		Slot& sl = slot[recSlot];
		if (!sl.knobs.record(static_cast<int>(at), t.id, t.slot, t.fine != 0, t.delta) && !recKnobFull) {
			recKnobFull = true;
			guide.say("T%d: no room for more knobs", recSlot + 1);
		}
	}
	/// The kind of Session transition slot `s` plays (the TRANS MAP), 0 = none.
	int kindOf(int s) const {
		for (int k = 1; k < 5; k++)
			if (mapSlot[k] == s)
				return k;
		return 0;
	}
	/// Slot `s` plays kind `k` of Session's transitions (0 = none): one slot a
	/// kind, one kind a slot here.
	void mapSet(int s, int k) {
		if (s < 0 || s >= kSlots || k < 0 || k > 4 || kindOf(s) == k)
			return;
		keep("TRANS MAP");
		for (int8_t& m : mapSlot)
			if (m == s)
				m = -1;
		if (k > 0)
			mapSlot[k] = static_cast<int8_t>(s);
		if (k > 0)
			guide.say("T%d plays the %.10s of Session", s + 1, kKindNames[k]);
		else
			guide.say("T%d: no Session transition", s + 1);
	}
	float replayEnergy = -1.f;
	void recordPress() {
		if (recArmed || recOn) {
			finishRecording(true);
			return;
		}
		int s = -1;
		for (int i = 0; i < kSlots; i++)
			if (slotHeld[i])
				s = i;
		// (2026-11-04) The slots live in Clip. There: hold one + Record, and the
		// pads turn back into the effects (Note) to play what is recorded.
		// Elsewhere, nothing held: the slot edited if it is empty, otherwise the
		// first empty one (never over a recording without asking for it).
		bool fromClip = s >= 0 && view() == MODE_CLIP;
		if (s < 0) {
			if (view() == MODE_CLIP) {
				guide.say("RECORD: hold a slot + Record");
				return;
			}
			s = !slot[selected].used() ? selected : firstEmptySlot();
			if (s < 0) {
				guide.say("RECORD: 16 used. Clip: hold one");
				return;
			}
			selectSlot(s);
		}
		else
			slotUsed[s] = true;
		recSlot = s;
		recArmed = true;
		recBars = fixedBars > 0 ? std::min(fixedBars, 16) : 4;
		if (fromClip)
			setMode(MODE_NOTE);
		if (fixedBars > 16)  // (lot 0812C, gestes, E7) Fixed Length 32 / 64: a slot holds 16, said
			guide.say("REC T%d: next bar, 16 bars (max)", s + 1);
		else
			guide.say("REC T%d: next bar, %d bar%s", s + 1, recBars, recBars > 1 ? "s" : "");
	}
	// --- (reanalyse 4, manques) CAPTURE: Shift + Record ------------------------------------------
	// The moves of the effects and the strip with no recording, a tick each
	// change, in a ring; Shift + Record writes the last bars of them (Fixed
	// Length, else 4) into a slot as a recording would have (the slot edited if
	// empty, else the first empty one). The machines' knobs are not in it.
	struct CapEv {
		int64_t tick;
		uint8_t lane, value;
	};
	static constexpr int kCapEvents = 1024;
	CapEv capEv[kCapEvents];
	int capHead = 0, capCount = 0;
	uint8_t capLast[kLanes] = {};
	void capTick(int64_t t) {
		for (int ln = 0; ln < kLanes; ln++) {
			float v = ln == kEnergyLane ? knob[G_ENERGY] : user[ln];
			uint8_t q = static_cast<uint8_t>(std::lround(clampf(v, 0.f, 1.f) * 255.f));
			if (q == capLast[ln])
				continue;
			capLast[ln] = q;
			capEv[capHead] = CapEv{t, static_cast<uint8_t>(ln), q};
			capHead = (capHead + 1) % kCapEvents;
			if (capCount < kCapEvents)
				capCount++;
		}
	}
	void captureSlot() {
		if (recArmed || recOn) {
			guide.say("CAPTURE: a recording runs");
			return;
		}
		int bars = fixedBars > 0 ? std::min(fixedBars, 16) : 4;
		int64_t end = tick;
		int64_t start = core::meter::current().origin + ((end - core::meter::current().origin - int64_t(bars) * barT() + barT() - 1) / barT()) * barT();
		if (start < 0)
			start = 0;
		int s = !slot[selected].used() ? selected : firstEmptySlot();
		if (s < 0) {
			guide.say("CAPTURE: 16 used. Clip: hold one");
			return;
		}
		// What each lane held at the start, then the moves after it.
		uint8_t held[kLanes] = {};
		int moves = 0;
		for (int i = 0; i < capCount; i++) {
			const CapEv& e = capEv[(capHead - capCount + i + kCapEvents) % kCapEvents];
			if (e.tick < start)
				held[e.lane] = e.value;
			else if (e.tick < end)
				moves++;
		}
		if (moves == 0) {
			guide.say("CAPTURE: nothing played lately");
			return;
		}
		keepSlot(s, "T%d captured", s + 1);
		Slot& sl = slot[s];
		sl.empty();
		sl.bars = bars;
		for (int ln = 0; ln < kLanes; ln++)
			if (held[ln] || ln == kEnergyLane)
				sl.ev[sl.count++] = Event{0, static_cast<uint8_t>(ln), held[ln]};
		for (int i = 0; i < capCount && sl.count < kMaxEvents; i++) {
			const CapEv& e = capEv[(capHead - capCount + i + kCapEvents) % kCapEvents];
			if (e.tick >= start && e.tick < end)
				sl.ev[sl.count++] = Event{static_cast<uint16_t>(e.tick - start), e.lane, e.value};
		}
		selectSlot(s);
		capCount = 0;
		guide.say("CAPTURE T%d: %d bar%.4s, %d moves", s + 1, bars, bars > 1 ? "s" : "", moves);
	}
	int firstEmptySlot() const {
		for (int i = 0; i < kSlots; i++)
			if (!slot[i].used())
				return i;
		return -1;
	}
	void finishRecording(bool early) {
		if (recOn && recSlot >= 0) {
			Slot& sl = slot[recSlot];
			int64_t done = tick - recStart;
			if (early) {
				int bars = static_cast<int>((done + barT() - 1) / barT());
				sl.bars = std::max(1, std::min(bars, recBars));
			}
			if (recFull)
				guide.say("T%d FULL: %d moves, the end is cut", recSlot + 1, sl.count);
			else if (recKnobFull)  // (2026-11-17, fix) said at the end too (it was written over here)
				guide.say("T%d: %d bar%.5s, knobs full (%d)", recSlot + 1, sl.bars, sl.bars > 1 ? "s" : "", sl.knobs.count);
			else
				guide.say("T%d: %d bar%s, %d moves", recSlot + 1, sl.bars, sl.bars > 1 ? "s" : "", sl.count);
		}
		else if (recArmed)
			guide.say("REC: cancelled");
		recArmed = recOn = false;
		recSlot = -1;
	}

	// --- the editor (Clip): curves drawn on the time ----------------------------------------
	int slotTicks(const Slot& s) const { return s.bars * barT(); }
	/// (lot2012 mesure) Eighths of the slot: 8 a bar in 4/4 (a row a bar); in another
	/// meter the rows stay of 8 eighths, the time running on, its beats lit (cellPad).
	int slotCells(const Slot& s) const { return slotTicks(s) / kCellTicks; }
	/// The raw value of lane `ln` in effect at tick `t` (the last move at or before it).
	static uint8_t laneRaw(const Slot& s, int ln, int t) {
		uint8_t v = 0;
		for (int n = 0; n < s.count && s.ev[n].tick <= t; n++)
			if (s.ev[n].lane == ln)
				v = s.ev[n].value;
		return v;
	}
	/// The level of lane `ln` over [from, to): its highest, the value held at
	/// the start counted.
	static float laneMax(const Slot& s, int ln, int from, int to) {
		if (!s.used())
			return 0.f;
		uint8_t m = 0, held = 0;
		for (int n = 0; n < s.count; n++) {
			const Event& ev = s.ev[n];
			if (ev.lane != ln)
				continue;
			if (ev.tick <= from)
				held = ev.value;
			else if (ev.tick < to)
				m = std::max(m, ev.value);
		}
		return std::max(m, held) / 255.f;
	}
	float cellLevel(const Slot& s, int ln, int cell) const {
		return cell >= slotCells(s) ? 0.f : laneMax(s, ln, cell * kCellTicks, (cell + 1) * kCellTicks);
	}
	static bool insertEvent(Slot& s, Event e) {
		if (s.count >= kMaxEvents)
			return false;
		int at = s.count;
		while (at > 0 && s.ev[at - 1].tick > e.tick)
			at--;
		for (int n = s.count; n > at; n--)
			s.ev[n] = s.ev[n - 1];
		s.ev[at] = e;
		s.count++;
		return true;
	}
	/// Lane `ln` at `v` over [from, to): its moves there replaced by one, what
	/// played at `to` given back there. False: the slot is full.
	bool setRange(Slot& s, int ln, int from, int to, float v) {
		int len = slotTicks(s);
		to = std::min(to, len);
		if (from < 0 || from >= to)
			return true;
		uint8_t q = static_cast<uint8_t>(std::lround(clampf(v, 0.f, 1.f) * 255.f));
		uint8_t after = laneRaw(s, ln, to);
		bool atTo = false;
		int out = 0;
		for (int n = 0; n < s.count; n++) {
			const Event& ev = s.ev[n];
			if (ev.lane == ln && ev.tick == to)
				atTo = true;
			if (!(ev.lane == ln && ev.tick >= from && ev.tick < to))
				s.ev[out++] = ev;
		}
		s.count = out;
		bool ok = insertEvent(s, Event{static_cast<uint16_t>(from), static_cast<uint8_t>(ln), q});
		if (ok && !atTo && to < len && after != q)
			ok = insertEvent(s, Event{static_cast<uint16_t>(to), static_cast<uint8_t>(ln), after});
		if (!ok)
			guide.say("T%d FULL: %d moves", selected + 1, kMaxEvents);
		return ok;
	}
	bool setCell(int cell, float v) {
		const bool ok = setRange(slot[selected], lane, cell * kCellTicks, (cell + 1) * kCellTicks, v);
		slotMoved();
		return ok;
	}
	/// The moves of the slot edited have changed. If it plays, it goes on from where it is: the next move is found
	/// again, each effect stands where its curve says now (an effect whose curve is gone lets go).
	void slotMoved() {
		if (playSlot != selected || !replaying())
			return;
		const Slot& s = slot[selected];
		const int64_t at = playStretch ? stretchAt : tick - playStart;
		int now[kLanes];
		std::fill(now, now + kLanes, -1);
		for (playIndex = 0; playIndex < s.count && s.ev[playIndex].tick <= at; playIndex++)
			if (s.ev[playIndex].lane < kLanes)
				now[s.ev[playIndex].lane] = s.ev[playIndex].value;
		for (int e = 0; e < kEffects; e++) {
			const float to = clampf(static_cast<float>(std::max(0, now[e])) / 255.f * s.depth, 0.f, 1.f);
			if (replay[e] <= 0.f && to > 0.f)
				replaySn[e] = ++replaySerial;
			replay[e] = to;
		}
		replayEnergy = now[kEnergyLane] < 0 ? -1.f : static_cast<float>(now[kEnergyLane]) / 255.f;
	}
	/// An empty slot drawn in: a transition of Fixed Length bars (4 when free).
	void ensureSlot() {
		Slot& s = slot[selected];
		if (s.used())
			return;
		s.bars = fixedBars > 0 ? std::min(fixedBars, 16) : 4;
		s.count = 0;
		s.depth = 1.f;
		s.land = true;
	}
	/// A pad held (`a`) and another one (`b`): a line from the first to the
	/// second, or the level held up to an empty one (a tie).
	void drawLine(int a, int b) {
		Slot& s = slot[selected];
		if (a == b || !s.used())
			return;
		keep("T%d line drawn", selected + 1);
		int lo = std::min(a, b), hi = std::max(a, b);
		float va = cellLevel(s, lane, a), vb = cellLevel(s, lane, b);
		if (vb <= 0.f) {
			setRange(s, lane, lo * kCellTicks, (hi + 1) * kCellTicks, va);
			slotMoved();
			guide.say("T%d: held up to %d.%d", selected + 1, b / 8 + 1, b % 8 + 1);
			return;
		}
		float vlo = a < b ? va : vb, vhi = a < b ? vb : va;
		int t0 = lo * kCellTicks, t1 = hi * kCellTicks;
		const int kStepTicks = kPPQN / 8;  // a thirty-second: smooth enough, a few moves a pad
		for (int t = t0; t < t1; t += kStepTicks)
			if (!setRange(s, lane, t, t + kStepTicks, vlo + (vhi - vlo) * static_cast<float>(t - t0) / static_cast<float>(t1 - t0)))
				return slotMoved();
		setRange(s, lane, t1, t1 + kCellTicks, vhi);
		slotMoved();
		guide.say("T%d: a line %d.%d > %d.%d", selected + 1, a / 8 + 1, a % 8 + 1, b / 8 + 1, b % 8 + 1);
	}
	const char* laneName() const { return knobView >= 0 ? "KNOBS" : lane >= kEffects ? "TENSION" : kFx[lane].name; }
	/// The machines of the knob lanes of the slot edited, three letters (the
	/// module fills them in at the redraw: ORAGE does not know the other
	/// machines; "" = not in the rack, its lane sleeps).
	char knobWho[kKnobLanes][4] = {};
	mutable char knobNameBuf[16] = {};
	/// "RAC:2" (RACINE, its LIVE encoder 2), "--:2" asleep, "-" no lane.
	const char* knobLaneName(int ln) const {
		char* buf = knobNameBuf;
		const KnobLane* l = ln >= 0 && ln < kKnobLanes ? &slot[selected].knobs.lane[ln] : nullptr;
		if (!l || !l->on())
			std::snprintf(buf, sizeof(knobNameBuf), "%d: -", ln + 1);
		else
			std::snprintf(buf, sizeof(knobNameBuf), "%s:%d%s", knobWho[ln][0] ? knobWho[ln] : "--", l->slot + 1, l->fine ? "f" : "");
		return buf;
	}
	/// The level of the knob lane shown over a pad: how far it is from its start.
	float knobCellLevel(const Slot& s, int ln, int cell) const {
		if (!s.used() || cell >= slotCells(s) || !s.knobs.lane[ln].on())
			return 0.f;
		int reach = s.knobs.reach(ln);
		if (reach <= 0)
			return 0.f;
		int from = cell * kCellTicks, to = from + kCellTicks;
		int m = std::abs(s.knobs.posAt(ln, from));
		for (int n = 0; n < s.knobs.count; n++) {
			const KnobEvent& e = s.knobs.ev[n];
			if (e.lane == ln && e.tick >= from && e.tick < to)
				m = std::max(m, std::abs(static_cast<int>(e.pos)));
		}
		float v = static_cast<float>(m) / static_cast<float>(reach);
		return m > 0 ? std::max(v, 0.1f) : (s.knobs.movesIn(ln, from, to) ? 0.1f : 0.f);
	}
	push::PushColor laneHue() const { return lane >= kEffects ? kEnergyHue : kHue[familyOf(lane)]; }
	void clipPadDown(int row, int col, int velocity, const Context& c) {
		Slot& s = slot[selected];
		int cell = core::stepAt(row, col, clipPage);
		if (cell >= 0) {
			cursorRow = push::kPadRows - 1 - row;
			if (knobView >= 0) {
				// A machine's knob lane is recorded, not drawn (Record + a slot pad).
				guide.say("KNOB %.8s: recorded (CLR LANE)", knobLaneName(knobView));
				return;
			}
			if (fixedHeld) {
				// (2026-11-04) Fixed Length + a pad: the slot lasts up to its bar (LEN - + of the row before).
				keep("T%d length", selected + 1);
				ensureSlot();
				slotBars(cell / push::kPadCols + 1);
				return;
			}
			if (s.used() && cell >= slotCells(s)) {
				guide.say("T%d: %d bar%.5s (Fixed Len + pad)", selected + 1, s.bars, s.bars > 1 ? "s" : "");
				return;
			}
			if (deleteHeld) {
				if (s.used() && cellLevel(s, lane, cell) > 0.f) {
					keep("T%d pad cleared", selected + 1);
					setCell(cell, 0.f);
				}
				return;
			}
			if (duplicateHeld) {
				if (dupCell < 0) {
					dupCell = cell;
					guide.say("COPY %d.%d: to which pad?", cell / 8 + 1, cell % 8 + 1);
				}
				else if (s.used()) {
					keep("T%d pad copied", selected + 1);
					setCell(cell, cellLevel(s, lane, dupCell));
					dupCell = -1;
				}
				return;
			}
			if (heldCell >= 0 && heldCell != cell) {
				drawLine(heldCell, cell);
				cellUsed = true;
				return;
			}
			heldCell = cell;
			cellDown = samples;
			cellUsed = false;
			float lv = cellLevel(s, lane, cell);
			if (lv <= 0.f) {
				keep("T%d drawn", selected + 1);
				ensureSlot();
				float v = c.shift ? kSoftLevel : clampf(velocity / 127.f, 0.1f, 1.f);
				setCell(cell, v);
				cellUsed = true;
			}
			else if (c.shift) {
				keep("T%d soft / plain", selected + 1);
				setCell(cell, lv > 0.5f ? kSoftLevel : kPlainLevel);
				cellUsed = true;
			}
			return;
		}
		if (row == 3) {
			// The lane's family (pads 1-6) or ENERGY (pad 7); pad 8 (2026-11-03):
			// the machines' knobs the slot carries, row 3 their lanes.
			if (col == 7) {
				int first = 0;
				while (first < kKnobLanes - 1 && !s.knobs.lane[first].on())
					first++;
				knobView = knobView >= 0 ? -1 : first;
				if (knobView >= 0)
					guide.say("KNOBS of T%d: %d lane%.5s (row 3)", selected + 1, s.knobs.lanes(), s.knobs.lanes() == 1 ? "" : "s");
				else
					guide.say("LANE %s", laneName());
				return;
			}
			knobView = -1;
			if (col < kFamilies)
				lane = col * kPerFamily + (lane < kEffects ? lane % kPerFamily : 0);
			else if (col == 6)
				lane = kEnergyLane;
			else
				return;
			guide.say("LANE %s", laneName());
			if (deleteHeld)
				clipLower(CL_CLRLANE);  // (2026-11-04) Delete + a lane pad = CLR LANE of the row before
			return;
		}
		if (row == 2 && knobView >= 0) {
			knobView = col;
			guide.say("KNOB %s", knobLaneName(col));
			if (deleteHeld)
				clipLower(CL_CLRLANE);
			return;
		}
		if (row == 2 && lane < kEffects) {
			lane = familyOf(lane) * kPerFamily + col;
			guide.say("LANE %s", laneName());
			if (deleteHeld)
				clipLower(CL_CLRLANE);
		}
	}
	void clipPadUp(int row, int col) {
		int cell = core::stepAt(row, col, clipPage);
		if (cell < 0 || cell != heldCell)
			return;
		Slot& s = slot[selected];
		if (!cellUsed && samples - cellDown < kCellHoldSeconds * sr && s.used()) {
			keep("T%d pad erased", selected + 1);
			setCell(cell, 0.f);
		}
		heldCell = -1;
	}
	/// The selected slot lasts `bars` (1-16): what is past the end is cut.
	void slotBars(int bars) {
		Slot& s = slot[selected];
		bars = std::max(1, std::min(16, bars));
		if (bars < s.bars) {
			int out = 0;
			for (int n = 0; n < s.count; n++)
				if (s.ev[n].tick < bars * barT())
					s.ev[out++] = s.ev[n];
			s.count = out;
			s.knobs.cut(bars * barT());
			slotMoved();
		}
		s.bars = bars;
		clipPage = std::min(clipPage, core::pagesOf(slotCells(s)) - 1);
		guide.say("T%d: %d bar%s", selected + 1, s.bars, s.bars > 1 ? "s" : "");
	}
	/// The old row of Clip (PAGE < > LEN - + LAND PLAY CLR LANE CLEAR): the
	/// panel's buttons since 2026-11-04 (the Push's row is the tabs).
	void clipLower(int i) {
		Slot& s = slot[selected];
		if (heldCell >= 0)
			return;  // a pad held: the row has nothing to say (dark)
		int pages = core::pagesOf(s.used() ? slotCells(s) : core::kStepsPerPage);
		switch (i) {
			case core::ROW_PAGE_BACK: clipPage = std::max(0, clipPage - 1); break;
			case core::ROW_PAGE_NEXT: clipPage = std::min(pages - 1, clipPage + 1); break;
			case core::ROW_LEN_DOWN:
			case core::ROW_LEN_UP: {
				bool wasUsed = s.used();
				keep("T%d length", selected + 1);
				ensureSlot();
				slotBars(wasUsed ? s.bars + (i == core::ROW_LEN_UP ? 1 : -1) : s.bars);
				break;
			}
			case CL_LAND:
				keep("T%d land", selected + 1);
				s.land = !s.land;
				guide.say("T%d LAND: %s", selected + 1, s.land ? "impact" : "none");
				break;
			case CL_PLAY: tapSlot(selected); break;
			case CL_CLRLANE:
				if (s.used() && knobView >= 0) {
					if (s.knobs.lane[knobView].on()) {
						keep("T%d knob lane cleared", selected + 1);
						guide.say("T%d: knob %s cleared", selected + 1, knobLaneName(knobView));
						s.knobs.erase(knobView);
					}
				}
				else if (s.used()) {
					keep("T%d lane cleared", selected + 1);
					int out = 0;
					for (int n = 0; n < s.count; n++)
						if (s.ev[n].lane != lane)
							s.ev[out++] = s.ev[n];
					s.count = out;
					slotMoved();
					guide.say("T%d: %s cleared", selected + 1, laneName());
				}
				break;
			case CL_CLEAR:
				if (s.used()) {
					keepSlot(selected, "T%d cleared", selected + 1);
					s.empty();
					if (playSlot == selected)
						stopReplay();
					guide.say("T%d: cleared", selected + 1);
				}
				break;
			default: break;
		}
	}
	/// The first cell of the row the encoders draw.
	int encoderCell(int i) const { return clipPage * core::kStepsPerPage + cursorRow * push::kPadCols + i; }
	void clipEncoder(int i, int delta, bool fine) {
		Slot& s = slot[selected];
		if (knobView >= 0)
			return;  // a knob lane is recorded, not drawn
		if (heldCell >= 0) {
			// A pad held: its attributes, the charter's; VEL = its level.
			if (i != core::SA_VEL || !s.used())
				return;
			keepGesture(500, "level of a pad");
			setCell(heldCell, cellLevel(s, lane, heldCell) + delta * (fine ? 1.f : 5.f) / 127.f);
			cellUsed = true;
			return;
		}
		int cell = encoderCell(i);
		if (s.used() && cell >= slotCells(s))
			return;
		keepGesture(400 + i, "curve drawn");
		ensureSlot();
		setCell(cell, cellLevel(s, lane, cell) + 0.02f * delta * (fine ? 0.1f : 1.f));
	}
	/// A setting of a Device page that is no Rack param.
	void extraTurn(int x, int delta) {
		int step = delta > 0 ? 1 : -1;
		Slot& s = slot[selected];
		switch (x) {
			case X_FX:
				lastFocus = (lastFocus + step + kEffects) % kEffects;
				guide.say("EFFECT %s", kFx[lastFocus].name);
				break;
			case X_SLOT: selectSlot(std::max(0, std::min(kSlots - 1, selected + step))); break;
			case X_STRETCH:
				if (s.used()) {
					keepGesture(600, "stretch");
					int bars = std::max(1, std::min(16, s.bars + step));
					// The curves stretch with it.
					for (int n = 0; n < s.count; n++)
						s.ev[n].tick = static_cast<uint16_t>(std::min<int64_t>(bars * barT() - 1, int64_t(s.ev[n].tick) * bars / s.bars));
					s.knobs.stretch(s.bars, bars, barT());
					s.bars = bars;
				}
				break;
			case X_DEPTH:
				keepGesture(601, "depth of a slot");
				s.depth = clampf(s.depth + 0.02f * delta, 0.f, 1.5f);
				break;
			case X_LAND:
				keepGesture(602, "land");
				s.land = delta > 0;
				break;
			case X_LANE:
				knobView = -1;
				lane = std::max(0, std::min(kEnergyLane, lane + step));
				break;
			case X_KNOBS:
				if ((delta > 0) != s.knobs.keep) {
					keepGesture(603, "knobs at the landing");
					s.knobs.keep = delta > 0;
					guide.say("T%d: knobs %s", selected + 1, s.knobs.keep ? "stay where left (KEEP)" : "go back (RETURN)");  // (v10) under 34
				}
				break;
			case X_PLAYS: mapSet(selected, std::max(0, std::min(4, kindOf(selected) + step))); break;
			case X_SOUND: {
				int k = kindOf(selected);
				if (k > 0 && mapOnly[k] != (delta < 0)) {
					keepGesture(604, "TRANS MAP sound");
					mapOnly[k] = delta < 0;
				}
				break;
			}
			// (2026-11-04) PAS 9/9 CLIP: the old row of Clip, a detent = a press.
			case X_PAGE: {
				int pages = core::pagesOf(s.used() ? slotCells(s) : core::kStepsPerPage);
				clipPage = std::max(0, std::min(pages - 1, clipPage + step));
				guide.say("PAGE %d/%d", clipPage + 1, pages);
				break;
			}
			case X_LEN: {
				keepGesture(605, "length of a slot");
				bool wasUsed = s.used();
				ensureSlot();
				slotBars(wasUsed ? s.bars + step : s.bars);
				break;
			}
			// (2026-11-04) PAS 10/10 CHAIN.
			case X_CHNEXT:
			case X_CHBARS:
				keepGesture(x == X_CHNEXT ? 606 : 607, "chain");
				sceneChainSet(x, static_cast<int>(std::lround(extraValue(x))) + step);
				break;
			case X_XYX:  // (2026-11-05) wave 3: the axes of the XY pad
			case X_XYY: xyAxisTurn(x == X_XYY ? 1 : 0, step); break;
			case X_AUTOSTORE:  // (v1 coherence)
				if ((step > 0) != autoStore) {
					keepGesture(630, "AUTO STORE");
					autoStore = step > 0;
					guide.say("AUTO STORE %s", autoStore ? "on: a scene left keeps what played" : "off");
				}
				break;
			case X_XYDOSE:  // (lot1512 liste)
				if ((step > 0) != xyFull)
					keepGesture(631, "XY DOSE");  // (lot2012 orage2) Undo takes it back
				xyFull = step > 0;
				guide.say("%s", xyFull ? "XY DOSE FULL: 100 % under finger" : "XY DOSE: the press of the pad");
				break;
			case X_LIBERTE: libertyTurns += delta; break;  // (ergo) the Instrument's own (Orage.cpp: saved, said there)
			default:
				if (x >= X_SC0 && x <= X_SC7) {  // (r2) SEND C
					keepGesture(620 + x - X_SC0, "send C");
					float& v = sendC[x - X_SC0];
					v = clampf(v + 0.02f * static_cast<float>(delta), 0.f, 1.f);
					guide.say("SEND C %d %s: %d%%", x - X_SC0 + 1, sendCName[x - X_SC0][0] ? sendCName[x - X_SC0] : "--", static_cast<int>(std::lround(v * 100.f)));
				}
				break;
		}
	}
	/// PAS 9/9 CLIP: PLAY, CLR LANE, CLEAR are actions, once a gesture (two
	/// detents of a finger on the encoder: core::EncFire), as the row's buttons.
	static constexpr bool isFire(int x) { return x == X_PLAY || x == X_CLRLANE || x == X_CLEAR; }
	void extraFire(int x) {
		switch (x) {
			case X_PLAY: clipLowerNow(CL_PLAY); break;
			case X_CLRLANE: clipLowerNow(CL_CLRLANE); break;
			case X_CLEAR: clipLowerNow(CL_CLEAR); break;
			default: break;
		}
	}
	void extraText(int x, char* out, size_t size) const {
		const Slot& s = slot[selected];
		switch (x) {
			case X_FX: std::snprintf(out, size, "%s", kFx[focusA()].name); break;
			case X_SLOT: std::snprintf(out, size, "T%d", selected + 1); break;
			case X_STRETCH:
				if (s.used())
					std::snprintf(out, size, "%d bar%s", s.bars, s.bars > 1 ? "s" : "");
				else
					std::snprintf(out, size, "-");
				break;
			case X_DEPTH: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(s.depth * 100.f))); break;
			case X_LAND: std::snprintf(out, size, "%s", s.land ? "impact" : "none"); break;
			case X_LANE: std::snprintf(out, size, "%s", laneName()); break;
			case X_KNOBS:
			case X_PLAYS:
			case X_SOUND: extraTextIn(x, extraValue(x), out, size); break;
			case X_PAGE: std::snprintf(out, size, "%d/%d", clipPage + 1, core::pagesOf(s.used() ? slotCells(s) : core::kStepsPerPage)); break;
			case X_LEN: std::snprintf(out, size, "%d bar%s", s.bars, s.bars > 1 ? "s" : ""); break;
			case X_PLAY: std::snprintf(out, size, "%s", playSlot == selected && playSlot >= 0 ? "on" : "off"); break;
			case X_CLRLANE: std::snprintf(out, size, "%s", s.used() ? (knobView >= 0 ? knobLaneName(knobView) : laneName()) : "-"); break;
			case X_CLEAR: std::snprintf(out, size, "%s", s.used() ? "turn" : "empty"); break;
			case X_CHNEXT:
			case X_CHBARS: extraTextIn(x, extraValue(x), out, size); break;
			case X_XYX:
			case X_XYY: extraTextIn(x, extraValue(x), out, size, focusA()); break;
			case X_AUTOSTORE: std::snprintf(out, size, "%s", autoStore ? "on" : "off"); break;  // (v1 coherence)
			case X_XYDOSE: std::snprintf(out, size, "%s", xyFull ? "FULL" : "PRESS"); break;  // (lot1512 liste)
			case X_LIBERTE:  // (ergo) the dose a GEN plays (FREE: at least 50 %), as GRAINE's page
				std::snprintf(out, size, "%d%%", core::libertyPercent(core::libertyDose(genLiberty, transStyle == styles::TS_FREE)));
				break;
			default:
				if (x >= X_SC0 && x <= X_SC7)  // (r2)
					std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(sendC[x - X_SC0] * 100.f)));
				else if (size)
					out[0] = 0;
				break;
		}
	}
	/// The value of a setting of + COURBES the editor of the panel shows (2026-11-03).
	float extraValue(int x) const {
		const Slot& s = slot[selected];
		int k = kindOf(selected);
		switch (x) {
			case X_KNOBS: return s.knobs.keep ? 1.f : 0.f;
			case X_PLAYS: return static_cast<float>(k);
			case X_SOUND: return k > 0 ? (mapOnly[k] ? 0.f : 1.f) : 2.f;
			case X_PAGE: return static_cast<float>(clipPage);
			case X_LEN: return static_cast<float>(s.bars);
			case X_PLAY: return playSlot == selected && playSlot >= 0 ? 1.f : 0.f;
			case X_CHNEXT: return static_cast<float>(sceneChain.next(chainScene()) + 1);
			case X_CHBARS: return static_cast<float>(sceneChain.times(chainScene()));
			case X_XYX: return static_cast<float>(xyAxis[focusA()][0]);  // (2026-11-05) wave 3
			case X_XYY: return static_cast<float>(xyAxis[focusA()][1]);
			case X_AUTOSTORE: return autoStore ? 1.f : 0.f;  // (v1 coherence)
			case X_XYDOSE: return xyFull ? 1.f : 0.f;  // (lot1512 liste)
			default: return x >= X_SC0 && x <= X_SC7 ? sendC[x - X_SC0] : 0.f;
		}
	}

	// --- scenes -----------------------------------------------------------------------------
	uint32_t usedScenes() const {
		uint32_t m = 0;
		for (int s = 0; s < kScenes; s++)
			if (scene[s].used)
				m |= 1u << s;
		return m;
	}
	/// (v1 coherence) AUTO STORE (MACHINE 3/3, encoder 5; "autoStore" in the patch,
	/// absent = off: an old patch's scenes play as they were saved; a new ORAGE: on),
	/// as every machine: the scene left keeps what played when another is launched
	/// (a morph on its way: where it was going). The scene that plays, tapped again,
	/// comes back as stored (as before: the gesture of an effect machine).
	bool autoStore = true;
	/// What plays, into scene `s` (no entry of Undo: the recall's covers it).
	void storeInto(int s) {
		Scene& sc = scene[s];
		const float* k = knob;
		float now[P_COUNT];
		if (morphing) {  // a morph on its way: where it was going, the hand's controls on top
			for (int i = 0; i < P_COUNT; i++)
				now[i] = morphMask[i] ? morphTo[i] : knob[i];
			k = now;
		}
		sc.used = true;
		sc.latched = latchedMask();
		dosesTo(sc.dose);
		std::memcpy(sc.value, k, sizeof(sc.value));
		sc.energy = knob[G_ENERGY];
		sc.full = true;
		std::memcpy(sc.lfo, k + G_LFO, sizeof(sc.lfo));
		for (int i = 0; i < kSceneGlobalCount; i++)
			sc.glob[i] = k[kSceneGlobals[i]];
		sc.fam = famMask();
		sc.solo = solo;
	}
	/// (2026-12-01, core/SceneHold.hpp) Scene `s` is stored, or a chain starts
	/// there. Edited = the scene that plays (sceneNow, -1 none).
	bool sceneFilled(int s) const { return scene[s].used || sceneChain.chained(s); }
	bool holdStores(int s) const { return core::sceneHoldStores(s == sceneNow, sceneFilled(s)); }
	/// A scene button (or the panel's cell) held: stored, unless that scene is
	/// another one that holds something (nothing changes then).
	void holdScene(int s) {
		if (holdStores(s)) {
			storeScene(s);
			return;
		}
		// Duplicate + scene needs a scene that plays; Delete + scene, a stored one.
		bool copies = sceneNow >= 0 && scene[sceneNow].used;
		if (copies || scene[s].used)
			guide.say("%s", core::SceneFullText(s, copies).text);
		else
			guide.say("%s CHAINED: hold + enc 1 = none", session::sceneTag(s));
	}
	void storeScene(int s) {
		xfDrop();
		keepScene(s, "scene %s stored", session::sceneTag(s));
		bool m = morphing;
		morphing = false;  // a store by hand: what is heard now
		storeInto(s);
		morphing = m;
		sceneNow = s;
		guide.say("SCENE %s: stored", session::sceneTag(s));
	}
	/// What scene `sc` sets, over the controls now: `to` and which ids (`mask`).
	void sceneTargets(const Scene& sc, float* to, bool* mask) const {
		for (int i = 0; i < P_COUNT; i++) {
			to[i] = knob[i];
			mask[i] = false;
		}
		for (int i = 0; i < kEffects * kFxParams; i++) {
			to[i] = sc.value[i];
			mask[i] = true;
		}
		if (!sc.full)
			return;
		for (int i = 0; i < kLfoCount; i++) {
			to[G_LFO + i] = sc.lfo[i];
			mask[G_LFO + i] = true;
		}
		for (int i = 0; i < kSceneGlobalCount; i++) {
			to[kSceneGlobals[i]] = sc.glob[i];
			mask[kSceneGlobals[i]] = true;
		}
	}
	/// The scene now: its latched effects in (the others out), its controls
	/// gliding there over MORPH. Undo takes it back.
	void applyScene(int s, const Clock& c, bool kept = true) {
		core::tempLeave();  // (corrjeu) TEMP
		const Scene& sc = scene[s];
		if (!sc.used)
			return;
		// The rack crossfader left it between the two: it keeps what played before the slide (an edit since: what plays).
		const bool slid = autoStore && xfLeftOf >= 0 && xfLeftOf == sceneNow && sceneNow != s && (rackXf || xfDropAt == static_cast<int64_t>(undo.serial));
		xfLeftOf = -1;
		xfDrop();
		if (kept)
			keep("scene %s recalled", session::sceneTag(s));
		// (v1 coherence) AUTO STORE: the scene left (another one launched; the scene that
		// plays tapped again comes back as stored, the gesture of an effect machine).
		if (slid)
			scene[sceneNow] = xfLeft;
		else if (autoStore && sceneNow >= 0 && sceneNow < kScenes && sceneNow != s && scene[sceneNow].used)
			storeInto(sceneNow);
		applyLatched(sc.latched, sc.dose);
		sceneTargets(sc, morphTo, morphMask);
		int morph = kMorphTicks[Chain::clampi(static_cast<int>(std::lround(g(G_MORPH))), 0, kMorphSteps - 1)];
		if (morph > 0) {
			std::memcpy(morphFrom, knob, sizeof(morphFrom));
			morphStart = c.pos;
			morphLen = morph;
			morphing = true;
		}
		else {
			for (int i = 0; i < P_COUNT; i++)
				if (morphMask[i])
					setKnob(i, morphTo[i]);
			morphing = false;
		}
		setKnob(G_ENERGY, sc.energy);
		if (sc.full) {
			for (int f = 0; f < kFamilies; f++)
				famOn[f] = (sc.fam >> f) & 1u;
			solo = sc.solo;
		}
		sceneNow = s;
		sceneNext = -1;
		sceneChain.start(s);  // (2026-11-04) its bars counted from here
		guide.say("SCENE %s", session::sceneTag(s));
	}
	// --- the chain of the scenes (2026-11-04, core/SceneChain.hpp) ---------------------
	/// The scene PAS 10/10 CHAIN shows and sets: the one that plays (1 when none).
	int chainScene() const { return sceneNow >= 0 && sceneNow < kScenes ? sceneNow : 0; }
	/// Next (0 = none, 1..8) or Bars of that scene (the caller kept the Undo).
	void sceneChainSet(int x, int v) {
		int s = chainScene();
		if (x == X_CHNEXT)
			sceneChain.set(s, Chain::clampi(v, 0, kScenes) - 1, sceneChain.times(s), core::kChainBarsMax);
		else
			sceneChain.set(s, sceneChain.next(s), Chain::clampi(v, 1, core::kChainBarsMax), core::kChainBarsMax);
		sceneChainSay(s);
	}
	/// "CHAIN S1 8 bars > S2", "CHAIN S1: no chain".
	void sceneChainSay(int s) {
		char t[40];
		sceneChain.text(s, true, t, sizeof(t));
		guide.say("CHAIN %s", t);
	}
	/// The gesture: scene `from` held + `to` tapped (the same pair again: the
	/// chain off). One entry of Undo.
	void chainScenes(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes)
			return;
		keep("chain of scene %s", session::sceneTag(from));
		sceneChain.toggle(from, to);
		sceneChainSay(from);
	}
	/// The panel's menu: `to` < 0 = no chain, else the gesture.
	void chainAsk(int from, int to) {
		if (from < 0 || from >= kScenes)
			return;
		if (to >= 0) {
			if (sceneChain.next(from) != to)  // (2026-11-04) a set: already there, nothing
				chainScenes(from, to);
			return;
		}
		if (!sceneChain.chained(from))
			return;
		keep("chain of scene %s", session::sceneTag(from));
		sceneChain.unlink(from);
		sceneChainSay(from);
	}
	/// The patch ("sceneChain"): "" when nothing chains; an old patch = unchained.
	void sceneChainSave(char* out, size_t size) const { sceneChain.toText(out, size); }
	void sceneChainLoad(const char* text) {
		sceneChain.fromText(text, core::kChainBarsMax);
		sceneChain.start(sceneNow);
	}
	/// At a bar line while the transport runs (tickEvent): a bar of the scene
	/// that plays has ended; at the end of its bars the next one is recalled
	/// as a tap on the bar recalls it. Not while a scene waits (the hand wins)
	/// nor while the crossfader holds the mix.
	void chainBar(const Clock& c) {
		int64_t t = c.tick;
		if (!runningNow || t <= 0 || !core::meter::isBarLine(t) || sceneNext >= 0)
			return;
		if (xfOn || sceneChain.playing != sceneNow) {
			sceneChain.start(sceneNow);
			return;
		}
		int n = sceneChain.passEnded();
		if (n >= 0 && scene[n].used)
			applyScene(n, c, false);  // (2026-11-04) no entry of Undo: the chain is not a gesture
	}
	/// A tap, or Session: on the next bar while the clock runs; at once when
	/// it is stopped, or with `now`.
	void blankScene(int s) {
		if (s < 0 || s >= kScenes || scene[s].used) return;
		keep("New scene %s", session::sceneTag(s));
		storeInto(s);
		scene[s].latched = 0;
		scene[s].energy = 0.f;
	}
	void askScene(int s, bool now, bool running) {
		if (s < 0 || s >= kScenes)
			return;
		if (!scene[s].used) {
			guide.say(holdStores(s) ? "SCENE %s: empty (hold to store)" : "SCENE %s: empty", session::sceneTag(s));
			return;
		}
		if (now || !running)
			applyScene(s, clk);
		else {
			sceneNext = s;
			guide.say("SCENE %s: on the next bar", session::sceneTag(s));
		}
	}
	void sceneDownEvent(int s, const Context& c) {
		sceneFull[s] = false;
		if (xfTouch) {
			// The strip touched with Shift: this scene is the right end of the crossfader.
			sceneDone[s] = true;
			sceneDown[s] = -1.0;
			xfPick = s;
			const bool same = xfOn && xfNew;  // this touch began it: what played stays the left end, the finger where it is
			const float at = xfPos;
			xfBegin(true, same);
			if (same)
				xfMove(at);
			return;
		}
		if (repeatHeld) {
			rollRate = s;
			guide.say("ROLL %s", core::kRepeatRateNames[s]);
			sceneDone[s] = true;
			return;
		}
		if (deleteHeld) {
			sceneDone[s] = true;
			clearScene(s);
			return;
		}
		// (2026-11-05) Select + scene = the scene as stored (no AUTO STORE here:
		// a recall, now), one entry of Undo.
		if (selectHeld) {
			sceneDone[s] = true;
			reloadStoredScene(s);
			return;
		}
		if (duplicateHeld) {
			sceneDone[s] = true;
			copyScene(s);
			return;
		}
		// (2026-11-04) Another scene held: it chains to this one; neither
		// button recalls, the held one does not store (a store its hold made
		// already is taken back).
		for (int j = 0; j < kScenes; j++)
			if (j != s && sceneDown[j] >= 0.0) {
				if (sceneDone[j] && storeWasScene == j) {
					scene[j] = storeWas;
					sceneNow = storeWasNow;
				}
				else if (sceneDone[j])
					continue;  // taken by something else
				storeWasScene = -1;
				sceneDone[j] = true;
				sceneDone[s] = true;
				sceneDown[s] = -1.0;
				chainScenes(j, s);
				return;
			}
		(void) c;
		sceneDown[s] = samples;
		sceneDone[s] = false;
	}
	/// Delete + scene button: the scene cleared.
	void clearScene(int s) {
		if (s < 0 || s >= kScenes || !scene[s].used)
			return;
		keepScene(s, "scene %s cleared", session::sceneTag(s));
		scene[s].used = false;
		sceneChain.unlink(s);  // (2026-11-04) it chains to nothing any more
		if (sceneNow == s)
			sceneNow = -1;
		if (sceneNext == s)
			sceneNext = -1;
		guide.say("SCENE %s: cleared", session::sceneTag(s));
	}
	/// Duplicate + scene button: as on every machine, the scene that plays
	/// copied into the one touched.
	/// (lot 0812F finitions) Duplicate + scene + another scene on Session: scene
	/// `from` copied into `to` as it is stored, one entry of Undo.
	void copySceneFrom(int from, int to) {
		if (from < 0 || from >= kScenes || to < 0 || to >= kScenes || from == to)
			return;
		keepScene(to, "scene %s replaced", session::sceneTag(to));
		scene[to] = scene[from];
		sceneChain.link[to] = sceneChain.link[from];
		guide.say("SCENE %s copied to %s", session::sceneTag(from), session::sceneTag(to));
	}
	void copyScene(int s) {
		if (s < 0 || s >= kScenes)
			return;
		if (sceneNow < 0 || !scene[sceneNow].used) {
			guide.say("SCENE %s: none plays, no copy", session::sceneTag(s));
			return;
		}
		if (sceneNow == s) {
			guide.say("%s plays: Dup + another scene", session::sceneTag(s));
			return;
		}
		keepScene(s, "scene %s replaced", session::sceneTag(s));
		scene[s] = scene[sceneNow];
		sceneChain.link[s] = sceneChain.link[sceneNow];  // (2026-11-04) its chain too
		guide.say("SCENE %s copied to %s", session::sceneTag(sceneNow), session::sceneTag(s));
	}
	void sceneUpEvent(int s, const Context& c) {
		if (storeWasScene == s)
			storeWasScene = -1;  // (2026-11-04) the hold that stored is over
		if (sceneDown[s] < 0.0) {
			sceneDone[s] = false;
			return;
		}
		sceneDown[s] = -1.0;
		if (sceneDone[s] || sceneFull[s]) {
			sceneDone[s] = sceneFull[s] = false;
			return;
		}
		// (2026-11-05) The scene that plays: a tap says so, Shift + it = again, now.
		if (s == sceneNow && scene[s].used && sceneNext < 0 && !xfOn) {
			if (c.shift)
				applyScene(s, clk);
			else
				guide.say("%s PLAYING  Shift=restart", session::sceneTag(s));
			return;
		}
		askScene(s, c.shift, c.running);
	}
	/// (2026-11-05, Instrument::reloadStoredScene) Select + scene, here or from
	/// Session: the scene as stored, now. False = nothing stored there.
	bool reloadStoredScene(int s) {
		if (s < 0 || s >= kScenes || !scene[s].used) {
			if (s >= 0 && s < kScenes)
				guide.say(holdStores(s) ? "SCENE %s: empty (hold to store)" : "SCENE %s: empty", session::sceneTag(s));
			return false;
		}
		applyScene(s, clk);
		guide.say("%s RELOADED", session::sceneTag(s));
		return true;
	}
	/// (2026-11-05) The scene button held, -1 none (the last one pressed).
	int sceneHeldNow() const {
		int s = -1;
		double t = -1.0;
		for (int i = 0; i < kScenes; i++)
			if (sceneDown[i] >= 0.0 && sceneDown[i] > t) {
				s = i;
				t = sceneDown[i];
			}
		return s;
	}
	/// (2026-11-05) A scene held + encoder 1 = Next, 2 = Bars of its chain (as
	/// Session does). The held button neither recalls nor stores then (a store
	/// its hold made already is taken back). True = the turn was this.
	bool sceneChainEncoder(int i, int delta) {
		int s = sceneHeldNow();
		if (s < 0 || i > 1 || delta == 0 || xfTouch || repeatHeld)
			return false;
		if (storeWasScene == s && sceneDone[s]) {
			scene[s] = storeWas;
			sceneNow = storeWasNow;
			storeWasScene = -1;
		}
		sceneDone[s] = true;
		if (State* st = undo.keepGesture(6000 + s * 2 + i, "chain of scene %s", session::sceneTag(s)))
			capture(*st);
		if (i == 0) {
			int nx = Chain::clampi(sceneChain.next(s) + 1 + (delta > 0 ? 1 : -1), 0, kScenes);
			sceneChain.set(s, nx - 1, sceneChain.times(s), core::kChainBarsMax);
		}
		else
			sceneChain.set(s, sceneChain.next(s), Chain::clampi(sceneChain.times(s) + (delta > 0 ? 1 : -1), 1, core::kChainBarsMax),
			               core::kChainBarsMax);
		sceneChainSay(s);
		return true;
	}

	// --- the scene crossfader (Shift + strip, as the Octatrack's) ------------------------------
	/// The right end: the scene picked (a scene button while the strip is
	/// touched), or the next stored scene after the one that plays.
	int xfTarget() const {
		if (xfPick >= 0 && scene[xfPick].used && xfPick != sceneNow)
			return xfPick;
		for (int k2 = 1; k2 <= kScenes; k2++) {
			int s = ((sceneNow < 0 ? -1 : sceneNow) + k2 + kScenes) % kScenes;
			if (scene[s].used && s != sceneNow)
				return s;
		}
		return -1;
	}
	/// The strip touched with Shift: the left end is what plays now, the
	/// right end the scene. `retarget`: a scene button picked another one.
	/// `toLeft`: the one it replaces goes back to its left end, wherever the finger is.
	void xfBegin(bool retarget = false, bool toLeft = false) {
		if (xfOn && !retarget)
			return;  // the mix stays where it was left: the strip goes on from it
		if (xfOn) {
			const int pick = xfPick;  // xfCommit forgets it
			xfCommit(!toLeft && xfPos >= 0.5f);
			xfPick = pick;
		}
		int b = xfTarget();
		if (b < 0) {
			xfPick = -1;
			guide.say("XFADE: store a second scene first");
			return;
		}
		keep("crossfade to scene %s", session::sceneTag(b));
		xfB = b;
		std::memcpy(xfFrom, knob, sizeof(xfFrom));
		sceneTargets(scene[b], xfTo, xfMask);
		xfTo[G_ENERGY] = scene[b].energy;
		xfMask[G_ENERGY] = true;
		uint64_t a = latchedMask(), bm = scene[b].latched;
		xfOnlyA = a & ~bm;
		xfOnlyB = bm & ~a;
		for (int e = 0; e < kEffects; e++)
			if (((a & bm) >> e) & 1u)
				pad[e].barRelease = false;  // both ends want it: a RETURN asked no longer takes it
		for (int e = 0; e < kEffects; e++)
			if ((xfOnlyB >> e) & 1u) {
				latch(e, clk, 100);
				if (scene[b].dose[e])
					pad[e].lockDose = 0.01f * static_cast<float>(scene[b].dose[e] - 1);
			}
		morphing = false;
		xfOn = true;
		xfMove(0.f);
		guide.say("XFADE > SCENE %s", session::sceneTag(b));
	}
	void xfMove(float x) {
		if (!xfOn)
			return;
		xfPos = clampf(x, 0.f, 1.f);
		for (int i = 0; i < P_COUNT; i++) {
			if (!xfMask[i])
				continue;
			if (paramSwitch(i))
				setKnob(i, xfPos >= 0.5f ? xfTo[i] : xfFrom[i]);
			else
				setKnob(i, lerpf(xfFrom[i], xfTo[i], xfPos));
		}
		for (int e = 0; e < kEffects; e++)
			xfGain[e] = (xfOnlyA >> e) & 1u ? 1.f - xfPos : ((xfOnlyB >> e) & 1u ? xfPos : 1.f);
	}
	/// Let go: at an end, that end plays; in between, the mix stays.
	void xfRelease() {
		if (!xfOn)
			return;
		if (xfPos >= 0.98f)
			xfCommit(true);
		else if (xfPos <= 0.02f)
			xfCommit(false);
	}
	/// The crossfade is over: `toB` = the scene plays (the effects only of the
	/// left end go), else the left end (those only of the scene go).
	void xfCommit(bool toB) {
		if (!xfOn)
			return;
		xfMove(toB ? 1.f : 0.f);
		uint64_t out = toB ? xfOnlyA : xfOnlyB;
		for (int e = 0; e < kEffects; e++) {
			if ((out >> e) & 1u)
				unlatch(e);
			xfGain[e] = 1.f;
		}
		if (toB) {
			const Scene& sc = scene[xfB];
			if (sc.full) {
				for (int f = 0; f < kFamilies; f++)
					famOn[f] = (sc.fam >> f) & 1u;
				solo = sc.solo;
			}
			sceneNow = xfB;
			guide.say("SCENE %s (crossfaded)", session::sceneTag(xfB));
		}
		xfOn = false;
		xfPick = -1;
		rackXf = false;
	}
	/// Something else takes the machine (a scene, Undo, UNLATCH): the
	/// crossfade ends on its nearer end, the controls stay as they are.
	void xfDrop() {
		if (!xfOn)
			return;
		uint64_t out = xfPos >= 0.5f ? xfOnlyA : xfOnlyB;
		for (int e = 0; e < kEffects; e++) {
			if ((out >> e) & 1u)
				unlatch(e);
			xfGain[e] = 1.f;
		}
		xfOn = false;
		xfPick = -1;
		rackXf = false;
	}
	// --- (r2) the RACK crossfader (Session, Shift + strip; core/RackXfade.hpp) -----------------
	// ORAGE's own crossfader, driven by the rack's: the effects only of the
	// scene come in as the hand goes up, those only of what plays go out, the
	// controls glide (the switches at half way). Before r2 ORAGE stayed as it
	// was and jumped to the scene when the hand let go at the top (jeu.md).
	bool rackXf = false;  // the crossfade is the rack's (not ORAGE's own strip)
	Scene xfLeft;           // the scene that plays as it was when the hand came (AUTO STORE)
	int xfLeftOf = -1;      // which one, -1 = none
	int64_t xfDropAt = -1;  // DROP: the serial of Undo then
	void rackXfade(int p, float x) {
		if (p < 0 || p >= kScenes || !scene[p].used || (p == sceneNow && !xfOn)) {
			if (xfOn && rackXf)
				xfMove(0.f);  // rack scene B asks nothing of ORAGE: back where it was
			return;
		}
		if (!xfOn || xfB != p) {
			if (!xfOn && !(xfLeftOf >= 0 && xfLeftOf == sceneNow && xfDropAt == static_cast<int64_t>(undo.serial))) {
				xfLeftOf = -1;
				if (autoStore && sceneNow >= 0 && sceneNow < kScenes && scene[sceneNow].used) {
					const Scene stored = scene[sceneNow];
					storeInto(sceneNow);
					xfLeft = scene[sceneNow];
					scene[sceneNow] = stored;
					xfLeftOf = sceneNow;
				}
			}
			xfPick = p;
			xfBegin(xfOn);
			if (!xfOn)
				return;
			rackXf = true;
		}
		if (rackXf)
			xfMove(x);
	}
	void rackXfadeEnd(int how) {
		if (!xfOn || !rackXf)
			return;
		rackXf = false;
		if (how == core::XF_TAKE) {
			if (xfLeftOf >= 0 && xfLeftOf == sceneNow && xfB != sceneNow)
				scene[xfLeftOf] = xfLeft;  // the scene left keeps what played before the slide
			xfLeftOf = -1;
			xfCommit(true);  // rack scene B is launched (on the bar): the sound is there already
		}
		else if (how == core::XF_BACK) {
			xfLeftOf = -1;
			xfCommit(false);
		}
		else {
			xfDrop();
			xfDropAt = static_cast<int64_t>(undo.serial);
		}
	}

	// --- events ----------------------------------------------------------------------------
	void onEvent(const push::PushEvent& e, const Context& c) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, c.shift);
		// (lot 0812, A12) A pad held + Shift = KEEP when Shift is let go, but only
		// if nothing else passed meanwhile: Shift for a fine turn, a scene now,
		// the strip, Accent (FILL), another pad, a button... is not a KEEP.
		if (shiftLockArmed) {
			const bool other = (e.type == T::Encoder) || (e.type == T::StripTouch && e.down) || (e.type == T::Strip)
			                   || (e.down && (e.type == T::PadDown || e.type == T::SceneButton || e.type == T::LowerButton || e.type == T::UpperButton
			                                  || (e.type == T::Button && e.button != push::Button::Shift)));
			if (other)
				shiftLockArmed = false;
		}
		switch (e.type) {
			case T::PadDown: {
				// (v2 styles melo) Shift + New held + a pad of row 1: GEN a transition
				// of that style into the slot edited (the shot of a favourite is off).
				if (shotArmed && (e.row == 0 || (e.row == 2 && stylePager.styleAtRow3(e.col, styles::TS_COUNT) >= 0))) {  // (lot 1212 styles) row 3: the page after
					shotArmed = false;
					genTransitionPress(e.col, e.row == 2);
					break;
				}
				// CV IN / CV OUT: row 8 is LEARN (a pad let go there still goes
				// to the view: nothing hangs).
				if (cvPage() && e.row == core::kModPadRow) {
					modPadDown(e.col);
					break;
				}
				if (view() == MODE_TRACK) {
					trackPad(e.row, e.col);
					break;
				}
				// (2026-11-04) The slots are Clip's only; Note's rows 1-2 are the favourites.
				int s = slotAt(e.row, e.col);
				if (s >= 0 && view() == MODE_CLIP) {
					slotDown(s);
					break;
				}
				if (view() == MODE_CLIP)
					clipPadDown(e.row, e.col, e.value, c);
				else if (xyActive())
					xyDown(e.row, e.col, e.value);  // (2026-11-05) wave 3: the XY pad
				else {
					int fx = noteFx(e.row, e.col);
					if (fx < 0)
						break;
					noteRow = e.row;
					if (favouriteGesture(e.row, e.col, fx))
						break;
					// (v4 balayage) A favourite with a variant plays it; any other pad
					// of that effect plays it as its knobs say.
					variantOn[fx] = static_cast<int8_t>(favVariant(e.row, e.col));
					variantNow(fx);
					padDown(fx, e.value, c);
					if (pad[fx].held)
						padFx[e.row][e.col] = static_cast<int8_t>(fx);
				}
				break;
			}
			case T::PadUp: {
				if (xyUp(e.row * push::kPadCols + e.col, c.shift))  // (2026-11-05) wave 3: a finger of the XY pad
					break;
				int s = slotAt(e.row, e.col);
				if (s >= 0 && slotHeld[s]) {  // held in Clip, let go anywhere
					slotUp(s, c.shift);
					break;
				}
				if (view() == MODE_CLIP)
					clipPadUp(e.row, e.col);
				noteRelease(e.row, e.col);
				break;
			}
			case T::PadPressure: {
				int row = e.row, col = e.col;
				// (2026-11-05) wave 3: the XY pad: the finger's pressure = the dose.
				if (xy.has(row * push::kPadCols + col)) {
					if (row * push::kPadCols + col == xy.top() && xy.fx >= 0) {
						pad[xy.fx].pressure = e.value / 127.f;
						for (int8_t w : xyWith)  // (lot1512 liste, 14) the effects with it: the same dose
							if (w >= 0 && pad[w].held)
								pad[w].pressure = e.value / 127.f;
					}
					break;
				}
				int fx = row < push::kPadRows && col < push::kPadCols && padFx[row][col] >= 0 ? padFx[row][col] : effectAt(row, col);
				if (fx >= 0 && pad[fx].held)
					pad[fx].pressure = e.value / 127.f;
				break;
			}
			case T::Pedal: {
				// (2026-11-05) Pedal 1 with pads held: they are KEPT (PlayWrite gives
				// the pedal to latchToggle() first: Orage.cpp calls lockHeld()).
				break;
			}
			case T::ChannelPressure:
				for (Pad& p : pad)
					if (p.held)
						p.pressure = e.value / 127.f;
				break;
			case T::Strip:
				// The strip reports its rest position when the finger leaves it:
				// not a gesture, ENERGY (or the depth) stays where it was left.
				if ((!stripTouched && !xfTouch) || std::fabs(e.strip - push::stripValue(8192)) <= 1e-4f)
					break;
				if (xfTouch) {
					xfMove(e.strip);
					break;
				}
				// (2026-11-05) One rule: the strip doses what is held, else it is
				// TENSION (the latched effects: hold one again to dose it).
				if (anyHeld())
					holdEnergy = e.strip;
				else
					setKnob(G_ENERGY, e.strip);
				break;
			case T::StripTouch:
				if (e.down) {
					xfTouch = c.shift;
					stripTouched = !xfTouch;
					if (xfTouch) {
						xfNew = !xfOn;
						xfBegin();
					}
				}
				else {
					if (xfTouch)
						xfRelease();
					stripTouched = xfTouch = false;
				}
				break;
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i < push::kEncoders)
					encoderTurn(i, e.delta, c);
				break;
			}
			case T::EncoderTouch: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					break;
				liveTouch(i, e.down);
				if (!e.down) {
					encFire[i].release();
					undo.endGesture(-1);
					break;
				}
				int id = encoderParam(i);
				if (id < 0)
					break;
				char v[16];
				paramValue(id, v, sizeof(v));
				guide.say("%s: %s", paramName(id), v);
				if (id < G_ENERGY && !paged())
					lastFocus = id / kFxParams;
				break;
			}
			case T::LowerButton:
				// (lot 0812, A12) Mute or Solo held (the charter: Mute + button = mute
				// an element): the row's switch is not flipped by mistake (Mute + 6 was
				// BYPASS of the master). (lot 9) The elements: who goes into ORAGE.
				if (e.down && (muteHeld || soloHeld))
					whoPress(e.index, soloHeld);
				else if (e.down)
					lowerDown(e.index, c.shift);
				break;
			case T::SceneButton: {
				// (patterns32) Button b = scene b of the rack's page shown (B3 on
				// page B); Repeat held: the eight rates of the roll.
				const int b = static_cast<int>(e.index);
				if (b >= push::kSceneButtons)
					break;
				if (e.down && repeatHeld && !xfTouch) {
					rollRate = b;
					guide.say("ROLL %s", core::kRepeatRateNames[b]);
					break;
				}
				int s = session::buttonPattern(b);
				if (!e.down)
					for (int j = 0; j < kScenes; j++)
						if (sceneDown[j] >= 0.0 && session::rowOfScene(j) == b)
							s = j;  // the scene it was pressed on (the page may have moved)
				if (e.down)
					sceneDownEvent(s, c);
				else
					sceneUpEvent(s, c);
				break;
			}
			case T::Button:
				switch (e.button) {
					case push::Button::Delete: deleteHeld = e.down; break;
					case push::Button::Mute: muteHeld = e.down; break;  // (lot 0812, A12)
					case push::Button::Solo: soloHeld = e.down; break;
					// (ultime v2) New = MUTATE of the effect held, Delete + New = back, Shift + New = a favourite's shot.
					// (r1) Shift + New: on release, as every machine. (lot1512 surface) Shift + New
					// = GEN (the last style again), Fixed Length + New = the favourite's shot.
					case push::Button::New:
						if (e.down) {
							shiftLockArmed = false;  // Shift was the shot's, not a KEEP
							if (c.shift) {
								shotArmed = true;
								stylePager.reset();  // (v2 styles melo) each press starts on page 1
							}
							else
								newPress(false);
						}
						else if (shotArmed) {
							shotArmed = false;
							newPress(true);
						}
						break;
					// (2026-11-05) A pad held + a tap on Shift = KEPT as it plays;
					// (r1) when Shift is let go (Shift + New in between = the shot only).
					case push::Button::Shift:
						if (e.down)
							shiftLockArmed = !deleteHeld && view() == MODE_NOTE && anyHeld();
						else if (shiftLockArmed) {
							shiftLockArmed = false;
							if (!deleteHeld && view() == MODE_NOTE)
								lockHeld();
						}
						break;
					case push::Button::Accent:
						accentHeld = e.down;
						// (2026-11-12, final) Shift + Accent = FILL (the charter's live
						// rule 4): the roll of Repeat while it is held (Accent too).
						if (e.down && c.shift)
							fill(true, false);
						else if (!e.down && fillHand)
							fill(false, false);
						else if (e.down)
							guide.say("ACCENT: everything at 100 %%");
						break;
					case push::Button::Select: selectHeld = e.down; break;
					case push::Button::PanSend: setOverlay(e.down); break;
					case push::Button::FixedLength: fixedHeld = e.down; break;
					// (2026-11-05) wave 3: Double (a tap: Instrument's RATE gesture
					// plays it when let go) = the XY pad on / off, in Note.
					case push::Button::Double:
						if (e.down)
							xyToggle();
						break;
					// (2026-11-04) Clip: the arrows = PAGE < > (Shift: the first / the
					// last); Fixed Length + an arrow = LEN - / + (a bar).
					case push::Button::Left:
					case push::Button::Right:
						if (shotArmed && c.shift) {  // (v2 styles melo) Shift + New held: the pages of styles
							if (e.down) {
								stylePager.turn(e.button == push::Button::Right ? 1 : -1, styles::TS_COUNT);
								char m[40];
								stylePager.say(m, sizeof(m), styles::TS_COUNT, [](int st) { return styles::kStyleNames[st]; });
								guide.say("%s", m);
							}
						}
						else if (e.down && view() == MODE_CLIP && fixedHeld)
							clipLower(e.button == push::Button::Right ? core::ROW_LEN_UP : core::ROW_LEN_DOWN);
						else if (e.down && view() == MODE_CLIP) {
							const Slot& sl = slot[selected];
							int to = core::arrowPage(e.button, c.shift, clipPage, core::pagesOf(sl.used() ? slotCells(sl) : core::kStepsPerPage));
							if (to >= 0)
								clipPage = to;
						}
						break;
					case push::Button::Duplicate:
						duplicateHeld = e.down;
						if (!e.down)
							dupSource = dupCell = dupFx = -1;
						break;
					case push::Button::Repeat:
						// (2026-11-19, reana3) Delete + Repeat = TAILS, as on BRUME
						// (the same word, the same gesture; reached from every page,
						// Device and Clip too, where the row is the tabs). No roll.
						if (e.down && deleteHeld) {
							chain.cutTails();
							guide.say("TAILS: cut");
							break;
						}
						repeatHeld = e.down;
						if (e.down)
							guide.say("ROLL %.9s   scenes = its rate", core::kRepeatRateNames[rollRate & 7]);
						break;
					case push::Button::Record:
						if (e.down && c.shift)
							captureSlot();  // (reanalyse 4, manques) Shift + Record = CAPTURE
						else if (e.down)
							recordPress();
						break;
					case push::Button::Undo:
						if (e.down)
							undoPress(c.shift);  // Shift + Undo = redo
						break;
					case push::Button::Note:
						if (e.down)
							setMode(MODE_NOTE);
						break;
					case push::Button::Clip:
						if (e.down) {
							setMode(MODE_CLIP);
							guide.say("CLIP: T%d, lane %s", selected + 1, laneName());
						}
						break;
					case push::Button::Track:
						if (e.down) {
							setMode(MODE_TRACK);
							guide.say("TRACK: the families");
						}
						break;
					default: break;
				}
				break;
			default:
				break;
		}
	}
	void encoderTurn(int i, int delta, const Context& c) {
		if (sceneChainEncoder(i, delta))
			return;
		if (cvPage()) {
			modEncoder(i, delta, c.shift);
			return;
		}
		// A LEARN pad tapped (CV IN / CV OUT): the first control turned, in any
		// tab or in Note / Track, is the target; its value does not move.
		if (mod.learning >= 0) {
			int id = encoderParam(i);
			if (mod.gesture() && id >= kSel && id < kExtra) {  // (2026-11-05) the gesture: that effect's control
				int j = selSlotOf(id), pid = j >= 0 ? selParam(focusA(), j) : -1;
				if (pid >= 0)
					id = pid;
			}
			if (mod.learnWants(modTable(), id)) {
				char msg[48];
				keepModSlot(mod.learning);
				mod.learnTurn(modTable(), id);
				mod.assignedText(mod.lastLearned, modTable(), msg, sizeof(msg));
				guide.say("%s", msg);
				return;
			}
		}
		// A finger on a LIVE encoder + Device: the control turned takes its place.
		if (liveSet.learning >= 0 && paged() && liveLearn(encoderParam(i)))
			return;
		if (paged()) {
			int x = extraOf(devPage, i);
			if (x >= 0) {
				if (!isFire(x))
					extraTurn(x, delta);
				else if (encFire[i].turn(delta) > 0)
					extraFire(x);
				return;
			}
		}
		else if (view() == MODE_CLIP) {
			clipEncoder(i, delta, c.shift);
			return;
		}
		if (xyActive() && selectHeld && i < 2) {  // (lot1512 liste) Select + encoder 1 / 2: the XY pad's X / Y axis
			xyAxisTurn(i, delta > 0 ? 1 : -1);
			return;
		}
		// (lot2012 orage2) Select + encoder 3: the XY pad's effect (as MOD 1/3
		// encoder 5, still there); it takes the place of the control 3 there.
		if (xyActive() && selectHeld && i == 2) {
			extraTurn(X_FX, delta);
			return;
		}
		int id = encoderParam(i);
		if (id < 0)
			return;
		keepGesture(livePage() ? liveGesture(i, id) : (paged() ? 100 + devPage * push::kEncoders : 10 * mode) + i, paramName(id));
		nudge(id, delta, c.shift);
		if (id < G_ENERGY)
			lastFocus = id / kFxParams;
		else if (isLfoParam(id))
			lastFocus = (id - G_LFO) / kLfoParams;
	}
	void toggle(int id) { setKnob(id, knob[id] > 0.5f ? 0.f : 1.f); }
	/// (2026-11-05) A switch of the row: one entry of Undo, said.
	void rowSwitch(int id, const char* name) {
		keep(name);
		toggle(id);
		guide.say("%s: %s", name, knob[id] > 0.5f ? "on" : "off");
	}
	/// The transition pad held (rows 1-2), -1 none: the last one pressed.
	int slotHeldNow() const {
		int s = -1;
		for (int i = 0; i < kSlots; i++)
			if (slotHeld[i])
				s = i;
		return s;
	}
	/// (2026-11-03) A transition pad held, Note or Clip, no Device tab: the row
	/// above the pads is the TRANS MAP of that slot, 1 BUILD 2 CUT 3 BREAKDOWN
	/// 4 FADE (the one it plays lit); the same again = none; 5-8 dark. The
	/// encoders of + COURBES (7 PLAYS) stay the other way.
	bool slotMapRow() const { return !paged() && view() == MODE_CLIP && slotHeldNow() >= 0; }  // Clip only (2026-11-04 fix: the slots left Note)
	void slotMapButton(int i) {
		int s = slotHeldNow();
		if (s < 0)
			return;
		slotUsed[s] = true;  // the release does not play it
		if (i < 0 || i > 3) {
			guide.say("T%d: BUILD CUT BRKDWN FADE (row)", s + 1);
			return;
		}
		int k = i + 1;
		mapSet(s, kindOf(s) == k ? 0 : k);
		if (kindOf(s) == k && !slot[s].used())
			guide.say("T%d = %.11s (empty: hold+Rec)", s + 1, kKindNames[k]);  // (v10) under 34
	}
	void lowerDown(int i, bool shift = false) {
		if (slotMapRow()) {
			slotMapButton(i);
			return;
		}
		// A Device page is up, or Clip (2026-11-04): the row is the eight tabs.
		// PAGE went to the arrows, LEN to Fixed Length + a pad (or + an
		// arrow: a bar less / more), LAND to
		// +COURBES 4 (X_LAND), PLAY to Shift + a slot pad, CLR LANE to Delete + a
		// lane pad, CLEAR to Delete + a slot pad.
		if (paged() || view() == MODE_CLIP) {
			tabPress(i);
			guide.flash = core::Guide::Flash::None;  // the tabs say it, unhidden
			return;
		}
		// Note and Track: the switches of the machine.
		switch (i) {
			case L_UNLATCH:
				if (shift) {
					shiftLockArmed = false;  // Shift was UNLATCH's, not a KEEP of the pads held
					unlatchOnBar();  // (2026-11-19, reana3) Shift + UNLATCH: all off on the next 1
				}
				else {
					unlatchButton();
					guide.say("UNLATCH: all off");
				}
				break;
			case L_TAILS: chain.cutTails(); guide.say("TAILS: cut"); break;
			// (2026-11-05) The switches flipped during a song are back (lit = on),
			// and stay in Device; SEND (the routing) only there: button 5 is dark.
			case L_QUANT: rowSwitch(G_QUANT, "QUANT"); break;
			case L_TRANS: rowSwitch(G_TRANS, "TRANS"); break;
			case L_RETURN: returnPress(shift); break;  // (2026-11-12, final)
			case L_BYPASS: rowSwitch(G_BYPASS, "BYPASS"); break;
			case L_HOLD: rowSwitch(G_HOLD, "HOLD"); break;
			case L_ORDER: {
				keep("ORDER");
				int o = (Chain::clampi(static_cast<int>(std::lround(knob[G_ORDER])), 0, kOrders - 1) + 1) % kOrders;
				setKnob(G_ORDER, static_cast<float>(o));
				guide.say("ORDER: %s", kOrderShort[o]);
				break;
			}
			default: break;
		}
	}
	/// TRACK: a column a family; row 1 mute, row 2 solo, rows 3-8 the level.
	/// Column 7 the transition sounds (row 1 on / off, rows 3-8 their amount),
	/// column 8 ENERGY.
	static float faderLevel(int row) { return (row - 1) / 6.f; }
	void trackPad(int row, int col) {
		if (col < kFamilies) {
			if (row == 0) {
				keep("family mute");
				famOn[col] = !famOn[col];
				guide.say("%s: %s", kFamilyNames[col], famOn[col] ? "on" : "muted");
			}
			else if (row == 1) {
				keep("family solo");
				solo ^= static_cast<uint8_t>(1u << col);
				guide.say("%s: %s", kFamilyNames[col], (solo >> col) & 1u ? "solo" : "solo off");
			}
			else {
				keep("family level");
				setKnob(G_LEVEL + col, faderLevel(row));
			}
			return;
		}
		if (col == 6) {
			if (row == 0) {
				keep("TRANS");
				toggle(G_TRANS);
			}
			else if (row >= 2) {
				keep("TRANS AMT");
				setKnob(G_TRANS_AMT, faderLevel(row));
			}
			return;
		}
		if (row >= 2) {
			keep("TENSION");  // (2026-11-18, fix4) an entry of Undo, as the other columns
			setKnob(G_ENERGY, faderLevel(row));
		}
	}
	/// A family heard: on, and soloed when some family is.
	bool familyHeard(int f) const { return famOn[f] && (!solo || ((solo >> f) & 1u)); }
	/// The Push went to another instrument: the hands are off.
	void releaseAll() {
		xy.clear();  // (2026-11-05) wave 3: the hand off the XY pad (its effect let go below)
		for (int e = 0; e < kEffects; e++)
			padUp(e);
		std::memset(padFx, -1, sizeof(padFx));
		for (bool& h : slotHeld)
			h = false;
		deleteHeld = duplicateHeld = repeatHeld = fixedHeld = false;
		shotArmed = shiftLockArmed = false;  // (r1)
		muteHeld = soloHeld = false;  // (lot 0812)
		fillHand = false;  // (2026-11-12, final) the hand's FILL (the rack's stays the rack's)
		if (xfTouch)
			xfRelease();
		stripTouched = xfTouch = false;
		heldCell = dupCell = -1;
		mod.learning = -1;
		liveSet.learning = -1;
		liveSet.untouch();
		guide.release();
	}

	// --- the editor of the panel (core/Editor.hpp) ----------------------------------------------
	/// The param a ref of the editor turns now: a param, or a '*' slot of the
	/// effect selected; -1 = none (a setting that is no param, or nothing there).
	int editorParam(int ref) const {
		if (isParam(ref))
			return ref;
		if (ref >= kSel && ref < kExtra)
			return selParam(focusA(), selSlotOf(ref));
		return -1;
	}
	/// Audio thread: what the panel's editor asked, in order, each with its
	/// Undo (a drag of the mouse = one entry, as a gesture of an encoder).
	void takeEditorAsks(const Context& c) {
		core::EditAsk e;
		while (editor.take(e))
			editorAsk(e, c);
	}
	void editorAsk(const core::EditAsk& e, const Context& c) {
#ifdef PUSHRACK_APP
		core::AllHand<Surface> all(*this, e.op == core::EA_SET || e.op == core::EA_INSERT);
#endif
		switch (e.op) {
			case core::EA_SET: {
				if (!std::isfinite(e.v))
					break;
				if (e.a >= kExtra) {
					editorExtra(e.a - kExtra, e.v, e.gesture);
					break;
				}
				int id = editorParam(e.a);
				if (id < 0)
					break;
				keepGesture(e.gesture, paramName(id));
				setKnob(id, e.v);
				// As an encoder of the Push: the effect touched is the one selected.
				if (id < G_ENERGY)
					lastFocus = id / kFxParams;
				else if (isLfoParam(id))
					lastFocus = (id - G_LFO) / kLfoParams;
				break;
			}
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_MODAMT:
				if (e.a < 0 || e.a >= core::kModIns)
					break;
				keepGesture(e.gesture, "MOD amount");
				mod.a.amount[e.a] = clampf(e.v, -1.f, 1.f);
				dirty = true;  // the amounts are Rack params
				break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_SCENE: {
				int s = Chain::clampi(e.b, 0, kScenes - 1);
				switch (e.a) {
					case core::SC_GO: askScene(s, false, c.running); break;
					case core::SC_NOW: askScene(s, true, c.running); break;
					case core::SC_STORE: storeScene(s); break;
					case core::SC_HOLD: holdScene(s); break;
					case core::SC_CLEAR: clearScene(s); break;
					case core::SC_COPY: copyScene(s); break;
					case core::SC_CHAIN: chainAsk(s, e.element); break;  // (2026-11-04)
					default: break;
				}
				break;
			}
			case core::EA_ACTION: panelAction(e.a, e.b); break;
			default: break;  // no insert, no steps to lock
		}
	}
	/// A setting of a Device page that is no Rack param, set by the panel to `v`.
	void editorExtra(int x, float v, int gesture) {
		int n = static_cast<int>(std::lround(v));
		Slot& s = slot[selected];
		switch (x) {
			case X_FX:
				lastFocus = Chain::clampi(n, 0, kEffects - 1);
				guide.say("EFFECT %s", kFx[lastFocus].name);
				break;
			case X_SLOT: selectSlot(Chain::clampi(n, 0, kSlots - 1)); break;
			case X_STRETCH: {
				int bars = Chain::clampi(n, 1, 16);
				if (!s.used() || bars == s.bars)
					break;
				keepGesture(gesture, "stretch");
				for (int k = 0; k < s.count; k++)
					s.ev[k].tick = static_cast<uint16_t>(std::min<int64_t>(bars * barT() - 1, int64_t(s.ev[k].tick) * bars / s.bars));
				s.knobs.stretch(s.bars, bars, barT());
				s.bars = bars;
				break;
			}
			case X_DEPTH:
				keepGesture(gesture, "depth of a slot");
				s.depth = clampf(v, 0.f, 1.5f);
				break;
			case X_LAND:
				if ((n > 0) != s.land) {
					keepGesture(gesture, "land");
					s.land = n > 0;
				}
				break;
			case X_LANE:
				knobView = -1;
				lane = Chain::clampi(n, 0, kEnergyLane);
				break;
			case X_KNOBS:
				if ((n > 0) != s.knobs.keep) {
					keepGesture(gesture, "knobs at the landing");
					s.knobs.keep = n > 0;
				}
				break;
			case X_PLAYS: mapSet(selected, Chain::clampi(n, 0, 4)); break;
			case X_SOUND: {
				int k = kindOf(selected);
				if (k > 0 && n >= 0 && n <= 1 && mapOnly[k] != (n == 0)) {
					keepGesture(gesture, "TRANS MAP sound");
					mapOnly[k] = n == 0;
				}
				break;
			}
			// (2026-11-04) PAS 9/9 CLIP.
			case X_PAGE: clipPage = Chain::clampi(n, 0, core::pagesOf(s.used() ? slotCells(s) : core::kStepsPerPage) - 1); break;
			case X_LEN:
				if (n != s.bars) {
					keepGesture(gesture, "length of a slot");
					ensureSlot();
					slotBars(n);
				}
				break;
			case X_PLAY:
				if ((n > 0) != (playSlot == selected && playSlot >= 0))
					clipLowerNow(CL_PLAY);
				break;
			case X_CLRLANE:
			case X_CLEAR:
				if (n > 0)
					extraFire(x);
				break;
			// (2026-11-04) PAS 10/10 CHAIN.
			case X_CHNEXT:
			case X_CHBARS:
				if (n != static_cast<int>(std::lround(extraValue(x)))) {
					keepGesture(gesture, "chain");
					sceneChainSet(x, n);
				}
				break;
			case X_SC0: case X_SC0 + 1: case X_SC0 + 2: case X_SC0 + 3: case X_SC0 + 4: case X_SC0 + 5: case X_SC0 + 6: case X_SC7:
				if (sendC[x - X_SC0] != clampf(v, 0.f, 1.f))
					keepGesture(gesture, "send C");
				sendC[x - X_SC0] = clampf(v, 0.f, 1.f);  // (r2)
				break;
			case X_AUTOSTORE:  // (v1 coherence)
				if ((n > 0) != autoStore) {
					keepGesture(gesture, "AUTO STORE");
					autoStore = n > 0;
				}
				break;
			case X_XYX:  // (2026-11-05) wave 3: the axes of the XY pad (dekel vue: X_XYX no longer falls into the layout)
			case X_XYY: xyAxisSet(x == X_XYY ? 1 : 0, Chain::clampi(n, XA_NONE, XA_RATE), gesture); break;
			case X_XYDOSE:  // (lot1512 liste)
				if ((n > 0) != xyFull)
					keepGesture(gesture, "XY DOSE");  // (lot2012 orage2)
				xyFull = n > 0;
				break;
			default: break;
		}
	}
	// --- (lot 9, orage2) what is held, as settings (the module: Orage.cpp) -----------------
	/// How much the hand holds effect `e` now, 0 = it does not. Not what a GATE input
	/// holds, nor what a scene latched (the scene does it again).
	float handHeld(int e) const {
		const Pad& p = pad[e];
		if (!p.env.gate || !(p.held || p.riserRun || p.shot || (p.latched && p.byHand)))
			return 0.f;
		return isOneShot(e) ? 1.f : std::max(0.01f, depthOf(e));
	}
	/// Once a block: tell(h, v) what the hand has changed. A press lasts two ticks at least
	/// there (who writes it down looks once a tick), a dose moves at the pace of the panel.
	template <class F>
	void handHolds(F tell) {
		float now[kHolds];
		bool any = false;
		for (int e = 0; e < kEffects; e++) {
			const float v = handHeld(e);
			if (v <= 0.f)
				continue;
			if (!any)
				std::memset(now, 0, sizeof(now));
			any = true;
			now[favVarFits(variantOn[e], e) ? kEffects + variantOn[e] : e] = 0.01f * std::round(100.f * v);
		}
		if (!any && !holdAny)
			return;
		if (!any)
			std::memset(now, 0, sizeof(now));
		holdAny = any;
		const bool dose = samples - holdDoseAt >= 256.0;
		if (dose)
			holdDoseAt = samples;
		for (int h = 0; h < kHolds; h++) {
			if (now[h] == holdShown[h])
				continue;
			if (now[h] > 0.f ? holdShown[h] > 0.f && !dose : samples - holdSince[h] < 2.2 * clk.spt) {
				holdAny = true;
				continue;
			}
			if (holdShown[h] <= 0.f)
				holdSince[h] = samples;
			holdShown[h] = now[h];
			tell(h, now[h]);
		}
	}
	/// A curve (or a MIDI map) holds `h` at `v` (0 = lets go): the effect of a pad, without
	/// the pad. A riser starts then and counts its bars; an impact strikes.
	void holdTo(int h, float v) {
		v = clampf(v, 0.f, 1.f);
		if (h < 0 || h >= kHolds || holdAsk[h] == v)
			return;
		holdAsk[h] = v;
		const int e = holdFx(h);
		float to = holdAsk[e];
		int var = FV_NONE;
		for (int i = 0; i < kFavVars; i++)
			if (kFavVar[i].effect == e && holdAsk[kEffects + i] > to) {
				to = holdAsk[kEffects + i];
				var = i;
			}
		const Pad& p = pad[e];
		const bool hand = p.held || p.latched || p.cvHeld || p.riserRun;
		const float was = arr[e];
		arr[e] = to;
		if (to > 0.f) {
			arrAny = true;
			if (!hand) {
				variantOn[e] = static_cast<int8_t>(var);
				variantNow(e);
			}
			if (was <= 0.f) {
				arrSn[e] = ++replaySerial;
				if (e == E_FREEZE)
					freezeGrabUntil = clk.pos + grabTicks();
				if (isOneShot(e))
					fire(e, clk, to);
				else if (isRiser(e) && (!chain.riserOn(e) || chain.voice[e - E_NOISEUP].stopping))
					startRiser(e, clk);
			}
		}
		else if (was > 0.f && isRiser(e) && !hand)
			chain.stopRiser(e);
	}
	/// The slot the hand launched and that plays now, 1-16 (0 = none).
	int handSlot() const { return replaying() && !playStretch && !playCurve ? playSlot + 1 : 0; }
	/// A curve launches slot `n` (1-16) at once, on the bar line it has just crossed; 0 stops it.
	void playTo(int n) {
		if (n <= 0) {
			if (playCurve)
				stopReplay(true);
			return;
		}
		const int s = n - 1;
		if (s >= kSlots || !slot[s].used())
			return;
		stopReplay();
		const int64_t in = core::meter::tickInBar(clk.tick);
		playSlot = s;
		playCurve = true;
		playStart = clk.tick - (in <= 2 ? in : 0);
		playIndex = 0;
		kplay.start(slot[s].knobs, [this](const KnobLane& l, int d) { knobSend(l, d); });
		replayTo(slot[s], clk.tick - playStart, clk);
	}
	// --- (lot 9, orage2) an effect under the mouse ------------------------------------------
	/// The mouse holds effect `e`: as its pad, at the dose a latch would have, then `drag`
	/// (-1 .. 1, up = more). A switch is on in full; up = its pressure.
	void mouseHold(int e, float drag) {
		if (e < 0 || e >= kEffects)
			return;
		Pad& p = pad[e];
		if (mouseFx != e) {
			if (mouseFx >= 0)
				mouseLet(mouseFx, false);
			mouseFx = lastFocus = e;
			mouseWas = p.latched;
			mouseDead = p.riserRun;
			if (mouseDead) {  // it runs on to its downbeat: stopped, as its pad does
				p.riserRun = false;
				gateOff(e);
				chain.stopRiser(e);
				guide.say("%s: stopped", kFx[e].name);
				return;
			}
			if (!p.held && !anyHeld() && !latchedMask())
				holdEnergy = 0.5f;
			if (!p.held)
				p.pressure = 0.f;
			mouseFrom = depthOf(e);
			if (!p.env.gate || p.releaseWaiting) {
				p.velocity = 100;
				gateOn(e, clk, false);
			}
			p.held = true;
			p.serial = ++serial;
		}
		if (mouseDead)
			return;
		if (isSwitchFx(e))
			p.pressure = clampf(drag, 0.f, 1.f);
		else
			p.mouse = clampf(mouseFrom + drag, 0.f, 1.f);
	}
	/// Let go. `click`: latched, or off when it was; else off (a latched one keeps the dose,
	/// a riser runs on to its downbeat). A pad of the Push still on it keeps it.
	void mouseLet(int e, bool click) {
		if (mouseFx != e || e < 0)
			return;
		Pad& p = pad[e];
		const float dose = p.mouse;
		mouseFx = -1;
		p.mouse = -1.f;
		if (mouseDead || !p.held)
			return;
		p.pressure = 0.f;
		for (const auto& row : padFx)
			for (int8_t fx : row)
				if (fx == e)
					return;
		if (isOneShot(e) || (!click && !mouseWas)) {
			padUp(e);
			return;
		}
		if (!click) {
			if (dose >= 0.f && dose != mouseFrom) {
				p.held = false;  // (the state before: latched, at its dose)
				keep("a dose");
				p.lockDose = dose;
			}
			padUpLatched(e);
			return;
		}
		p.held = false;
		if (mouseWas) {
			keep("effect off");
			unlatch(e);
			guide.say("%s: off", kFx[e].name);
			return;
		}
		keep("effect latched");
		p.latched = p.byHand = true;
		p.lockDose = -1.f;
		p.barRelease = p.redose = false;
		guide.say("%s: latched", kFx[e].name);
	}
	void padUpLatched(int e) { pad[e].held = pad[e].redose = false; }
	/// (lot 9, orage2) A stroke of the mouse on a curve of the slot edited (drawArg()).
	int drawnLane = -1, drawnCell = -1;
	float drawnAt = 0.f;
	double drawnWhen = -1e9;
	void drawStroke(int arg) {
		const bool first = (arg >> 20) & 1;
		const int ln = (arg >> 14) & 63, cell = (arg >> 7) & 127;
		const float v = std::min(1.f, 0.01f * static_cast<float>(arg & 127));
		if (ln >= kLanes)
			return;
		if ((arg >> 21) & 1) {
			Slot& was = slot[selected];
			if (!was.used())
				return;
			if (drawnLane != ln || samples - drawnWhen > 0.7 * sr)  // (else the double click's first press kept it: one Undo)
				keep("curve erased");
			int out = 0;
			for (int n = 0; n < was.count; n++)
				if (was.ev[n].lane != ln)
					was.ev[out++] = was.ev[n];
			was.count = out;
			slotMoved();
			lane = ln;
			drawnCell = -1;
			guide.say("T%d: %s erased", selected + 1, laneName());
			return;
		}
		drawnWhen = samples;
		keepGesture(core::kEditGestureBase - 7, "curve drawn");
		ensureSlot();
		Slot& s = slot[selected];
		const int last = slotCells(s) - 1, to = std::min(cell, last);
		if (first || drawnLane != ln || drawnCell < 0)
			drawnCell = to, drawnAt = v;
		lane = ln;
		drawnLane = ln;
		const int a = std::min(drawnCell, last), n = std::abs(to - a);
		if (n == 0)
			setRange(s, ln, to * kCellTicks, (to + 1) * kCellTicks, v);
		// A slope in thirty-seconds, as drawLine() (a filter in eighths would climb by steps).
		const int parts = v == drawnAt || n > 16 ? 1 : 4, sub = kCellTicks / parts;
		bool room = true;
		for (int i = 1; i <= n && room; i++) {
			const int c = a + (to > a ? i : -i);
			for (int j = 0; j < parts && room; j++) {
				const float x = (static_cast<float>(i - 1) + static_cast<float>(to > a ? j + 1 : parts - j) / static_cast<float>(parts)) / static_cast<float>(n);
				room = setRange(s, ln, c * kCellTicks + j * sub, c * kCellTicks + (j + 1) * sub, drawnAt + (v - drawnAt) * x);
			}
		}
		slotMoved();
		drawnCell = to;
		drawnAt = v;
	}
	/// The curves of the slot edited, for the panel that draws them (one pass over its moves).
	void publishDraw() {
		DrawView& d = drawView;
		const Slot& s = slot[selected];
		const int cells = s.used() ? std::min(slotCells(s), DrawView::kCells) : 0;
		const int empty = (fixedBars > 0 ? std::min(fixedBars, 16) : 4) * barT() / kCellTicks;  // ensureSlot()'s
		int rowOfLane[kLanes];
		for (int& r : rowOfLane)
			r = -1;
		for (int f = 0; f < kFamilies; f++)
			rowOfLane[Chain::clampi(d.laneOf[f].load(std::memory_order_relaxed), f * kPerFamily, f * kPerFamily + kPerFamily - 1)] = f;
		rowOfLane[kEnergyLane] = kFamilies;
		uint8_t top[DrawView::kRows][DrawView::kCells] = {}, held[DrawView::kRows] = {};
		int from[DrawView::kRows] = {};
		uint64_t used = 0;
		// Each cell: the highest of what it holds at its start and of its moves.
		auto holdUpTo = [&](int r, int cell) {
			for (; from[r] <= cell && from[r] < cells; from[r]++)
				top[r][from[r]] = std::max(top[r][from[r]], held[r]);
		};
		for (int n = 0; cells > 0 && n < s.count; n++) {
			const Event& ev = s.ev[n];
			if (ev.lane >= kLanes)
				continue;
			if (ev.value)
				used |= uint64_t(1) << ev.lane;
			const int r = rowOfLane[ev.lane], c = ev.tick / kCellTicks;
			if (r < 0 || c >= cells)
				continue;
			holdUpTo(r, ev.tick % kCellTicks ? c : c - 1);
			held[r] = ev.value;
			top[r][c] = std::max(top[r][c], ev.value);
			from[r] = std::max(from[r], ev.tick % kCellTicks ? c + 1 : c);
		}
		for (int r = 0; r < DrawView::kRows; r++) {
			holdUpTo(r, cells - 1);
			for (int c = 0; c < DrawView::kCells; c++)
				d.level[r][c].store(top[r][c], std::memory_order_relaxed);
		}
		d.used.store(used, std::memory_order_relaxed);
		d.slot.store(selected, std::memory_order_relaxed);
		d.bars.store(s.used() ? s.bars : 0, std::memory_order_relaxed);
		d.cells.store(s.used() ? cells : std::min(empty, DrawView::kCells), std::memory_order_relaxed);
		d.at.store(replaying() && playSlot == selected && !playStretch ? static_cast<int>(tick - playStart) / kCellTicks : -1, std::memory_order_relaxed);
	}
	/// Shift + pad (or HOLD on): effect `e` latched, or off when it was.
	void latchPress(int e) {
		if (e < 0 || e >= kEffects)
			return;
		Pad& p = pad[e];
		lastFocus = e;
		if (isOneShot(e)) {
			strike(e, 100);
			return;
		}
		if (p.latched) {
			unlatch(e);
			guide.say("%s: off", kFx[e].name);
		}
		else {
			p.pressure = 0.f;
			latch(e, clk, 100);
			p.byHand = true;
			guide.say("%s: latched", kFx[e].name);
		}
	}
	/// A button of the panel's editor (PanelAction): what the Push's button or
	/// pad does, by the same functions.
#ifdef PUSHRACK_APP
	// (app) The settings the panel has no knob for (core/AppMore.hpp), and what its page draws.
	enum MoreSet { MS_STYLE };
	void appMore(appcore::MoreList& l) const {
		l.list("STYLE", "Style", MS_STYLE, styles::TS_COUNT, styles::kStyleNames, 0, [this] { return transStyle; });
	}
	void appMoreSet(int k, float v) {
		if (k == MS_STYLE)  // what the next GEN writes: no Undo, as its page of styles on the Push
			transStyle = Chain::clampi(static_cast<int>(std::lround(v)), 0, styles::TS_COUNT - 1);
	}
	PageView pageView;
	void publishPage() {
		constexpr auto kLoose = std::memory_order_relaxed;
		PageView& p = pageView;
		for (int s = 0; s < kSlots; s++)
			p.slot[s].store(static_cast<uint16_t>((slot[s].used() ? slot[s].bars : 0) + 32 * kindOf(s)), kLoose);
		for (int f = 0; f < 16; f++)
			p.fav[f].store(static_cast<uint16_t>(favs[f / 8][f % 8] * 16 + favVariant(f / 8, f % 8) + 1), kLoose);
		for (int e = 0; e < kEffects; e++) {
			const float v = chain.amount[e] <= 0.f && familyOf(e) == F_RISER && chain.riserOn(e) ? 1.f : chain.amount[e];
			p.amount[e].store(static_cast<uint8_t>(std::lround(100.f * clampf(v, 0.f, 1.f))), kLoose);
		}
		p.playing.store(playSlot < 0 ? -1 : playSlot + (playArmed ? 16 : 0), kLoose);
		float along = -1.f, left = 0.f;
		const float bar = static_cast<float>(barT());
		if (tKind)
			along = tProg, left = ticksLeft() / bar;
		else if (replaying()) {
			const float len = static_cast<float>(std::max(1, slot[playSlot].bars)) * bar, at = clampf(static_cast<float>(tick - playStart), 0.f, len);
			along = at / len, left = (len - at) / bar;
		}
		else if (chain.riserShown > 0.f)
			along = chain.riserShown, left = riserBarsLeft();
		p.along.store(along < 0.f ? -1 : static_cast<int>(256.f * clampf(along, 0.f, 1.f)), kLoose);
		p.left.store(static_cast<int>(std::lround(10.f * std::max(0.f, left))), kLoose);
	}
#endif
	void panelAction(int a, int arg) {
#ifdef PUSHRACK_APP
		if (a >= appcore::kMoreAct)
			return appMoreSet(a - appcore::kMoreAct, appcore::moreOf(arg));
#endif
		if (a >= PA_FAM_ON && a < PA_FAM_ON + kFamilies) {
			trackPad(0, a - PA_FAM_ON);
			return;
		}
		if (a >= PA_SOLO && a < PA_SOLO + kFamilies) {
			trackPad(1, a - PA_SOLO);
			return;
		}
		switch (a) {
			case PA_UNLATCH: lowerDownNote(L_UNLATCH); break;
			case PA_TAILS: lowerDownNote(L_TAILS); break;
			case PA_LATCH: latchPress(arg < 0 ? focusA() : arg); break;
			case PA_FX_RESET: {
				int e = arg < 0 ? focusA() : arg;
				if (e < 0 || e >= kEffects)
					break;
				keep("controls reset");
				for (int k = 0; k < kFxParams; k++)
					setKnob(fxParam(e, k), paramRange(fxParam(e, k)).def);
				lastFocus = e;
				guide.say("%s: controls reset", kFx[e].name);
				break;
			}
			case PA_PRESET:
				if (arg >= 0 && arg < kPresetCount)
					loadPreset(arg, clk);
				break;
			case PA_USER_SAVE: userSaveAsked = true; break;
			case PA_TEN_RETURN:  // (2026-11-12, final) the panel holds no pad: TENSION only
				if (knob[G_ENERGY] > 0.f || arg == 1)  // 1: its page, the effects that stay on too
					returnPress(false);
				break;
			case PA_SLOT_PLAY: clipLowerNow(CL_PLAY); break;
			case PA_SLOT_LAND: clipLowerNow(CL_LAND); break;
			case PA_LEN_DOWN: clipLowerNow(core::ROW_LEN_DOWN); break;
			case PA_LEN_UP: clipLowerNow(core::ROW_LEN_UP); break;
			case PA_LANE_CLEAR: clipLowerNow(CL_CLRLANE); break;
			case PA_SLOT_CLEAR: clipLowerNow(CL_CLEAR); break;
			case PA_SLOT_TAP: tapSlot(arg); break;
			case PA_SLOT_GEN: slotFill(-1, 0); break;
			case PA_SLOT_FILL: slotFill(arg / 256, arg % 256); break;
			case PA_WHO: who(arg / 32, arg % 32); break;  // (lot 9)
			case PA_HOLD: mouseHold(arg / 256, 0.01f * static_cast<float>(arg % 256 - 100)); break;
			case PA_HOLD_END: mouseLet(arg / 2, arg % 2 != 0); break;
			case PA_DRAW: drawStroke(arg); break;
			case PA_FAV_HOLD: {
				const int row = (arg & 15) / 8, col = arg & 7, e = favs[row][col];
				if (e < 0 || e >= kEffects)
					break;
				variantOn[e] = static_cast<int8_t>(favVariant(row, col));
				mouseHold(e, 0.f);
				break;
			}
			case PA_FAV: {
				const int row = (arg & 15) / 8, col = arg & 7, e = Chain::clampi(arg / 256, 0, kEffects - 1), v = ((arg >> 4) & 15) - 1;
				keep("favourite");
				favs[row][col] = static_cast<int8_t>(e);
				favVar[row][col] = static_cast<int8_t>(favVarFits(v, e) ? v : FV_NONE);
				guide.say("FAV %d.%d = %s", row + 1, col + 1, noteName(row, col));
				break;
			}
			case PA_SLOT_COPY:
				if (arg < 0 || arg >= kSlots || arg == selected)
					break;
				if (!slot[selected].used()) {
					guide.say("T%d: empty, nothing to copy", selected + 1);
					break;
				}
				keepSlot(arg, "T%d replaced", arg + 1);
				slot[arg] = slot[selected];
				guide.say("T%d copied to T%d", selected + 1, arg + 1);
				break;
			case PA_SLOT_TWICE: {
				Slot& s = slot[selected];
				if (!s.used() || s.bars * 2 > 16) {
					guide.say(s.used() ? "T%d: 16 bars is the most" : "T%d: empty", selected + 1);
					break;
				}
				keep("T%d twice as long", selected + 1);
				for (int n = 0; n < s.count; n++)
					s.ev[n].tick = static_cast<uint16_t>(s.ev[n].tick * 2);
				for (int n = 0; n < s.knobs.count; n++)
					s.knobs.ev[n].tick = static_cast<uint16_t>(s.knobs.ev[n].tick * 2);
				s.bars *= 2;
				slotMoved();
				guide.say("T%d: %d bars", selected + 1, s.bars);
				break;
			}
			default: break;
		}
	}
	/// The row of Note / Track (UNLATCH, TAILS...), whatever the Push shows.
	void lowerDownNote(int i) {
		if (i == L_UNLATCH) {
			unlatchButton();
			guide.say("UNLATCH: all off");
		}
		else if (i == L_TAILS) {
			chain.cutTails();
			guide.say("TAILS: cut");
		}
	}
	/// The row of Clip (on the slot edited), whatever the Push shows; a pad held
	/// of the editor of the Push does not stop it.
	void clipLowerNow(int i) {
		int held = heldCell;
		heldCell = -1;
		clipLower(i);
		heldCell = held;
	}
	/// What the panel's editor shows: every value by its ref, the page the Push
	/// shows (the option "follow the Push"), the state of the buttons. Nothing
	/// allocated.
	void publishEditor() {
		for (int id = 0; id < P_ALL; id++)
			if (isParam(id))
				editor.show(id, knob[id]);
		int e = focusA();
		for (int k = 0; k < kSelSlots; k++) {
			int id = selParam(e, k);
			int ref = k < SEL_LFO ? kSel + k : k < SEL_LEVEL ? kSelLfo + k - SEL_LFO : kSelLevel;
			editor.show(ref, id >= 0 ? knob[id] : 0.f);
		}
		const Slot& s = slot[selected];
		editor.show(kExtra + X_FX, static_cast<float>(e));
		editor.show(kExtra + X_SLOT, static_cast<float>(selected));
		editor.show(kExtra + X_STRETCH, static_cast<float>(s.used() ? s.bars : 0));
		editor.show(kExtra + X_DEPTH, s.depth);
		editor.show(kExtra + X_LAND, s.land ? 1.f : 0.f);
		editor.show(kExtra + X_LANE, static_cast<float>(lane));
		for (int x : {X_KNOBS, X_PLAYS, X_SOUND, X_PAGE, X_LEN, X_PLAY, X_CLRLANE, X_CLEAR, X_CHNEXT, X_CHBARS, X_XYX, X_XYY, X_AUTOSTORE, X_XYDOSE})
			editor.show(kExtra + x, extraValue(x));
		for (int x = X_SC0; x <= X_SC7; x++)  // (r2)
			editor.show(kExtra + x, extraValue(x));
		for (int sc = 0; sc < kScenes; sc++)
			editor.showChain(sc, sceneChain.next(sc));  // (2026-11-04) the panel's "Chain to..."
		editor.pushPage.store(devPage, std::memory_order_relaxed);
		editor.pushElement.store(0, std::memory_order_relaxed);
		uint64_t lat = latchedMask();
		editor.showAction(PA_LATCH, static_cast<int>((lat >> e) & 1u));
		editor.showAction(PA_LATCHED_LO, static_cast<int>(static_cast<uint32_t>(lat & 0xFFFFFFFFu)));
		editor.showAction(PA_LATCHED_HI, static_cast<int>(static_cast<uint32_t>(lat >> 32)));
		for (int f = 0; f < kFamilies; f++) {
			editor.showAction(PA_FAM_ON + f, famOn[f] ? 1 : 0);
			editor.showAction(PA_SOLO + f, (solo >> f) & 1u);
		}
		editor.showAction(PA_SLOT_PLAY, playSlot == selected && playSlot >= 0 ? 1 : 0);
		editor.showAction(PA_SLOT_LAND, s.land ? 1 : 0);
		editor.showAction(PA_SLOT_TAP, playSlot);
		editor.showAction(PA_WHO, static_cast<int>(beside));
		editor.showAction(PA_HOLD, mouseFx < 0 ? 0 : (mouseFx + 1) * 256 + static_cast<int>(std::lround(100.f * depthOf(mouseFx))));
		if (const int w = drawView.wanted.load(std::memory_order_relaxed); w > 0) {  // (lot 9) the panel draws the curves
			drawView.wanted.store(w - 1, std::memory_order_relaxed);
			if (w % 6 == 0)
				publishDraw();
		}
#ifdef PUSHRACK_APP
		publishPage();
#endif
		editor.showLocksEnd(-1, 0);
	}
	/// A setting of the editor that is no param, as the display writes it.
	/// (2026-11-05) wave 3: `focus` = the effect selected (the axes of the XY pad name its controls).
	static void extraTextIn(int x, float v, char* out, size_t size, int focus = -1) {
		int n = static_cast<int>(std::lround(v));
		switch (x) {
			case X_XYX:
			case X_XYY:
				if (focus >= 0 && focus < kEffects && xyAxisValid(focus, n))
					std::snprintf(out, size, "%s", xyAxisName(focus, n));
				else
					std::snprintf(out, size, "%s", n == XA_RATE ? "Rate" : n < 0 ? "--" : "-");
				break;
			case X_FX: std::snprintf(out, size, "%s", kFx[Chain::clampi(n, 0, kEffects - 1)].name); break;
			case X_SLOT: std::snprintf(out, size, "T%d", Chain::clampi(n, 0, kSlots - 1) + 1); break;
			case X_STRETCH:
				if (n > 0)
					std::snprintf(out, size, "%d bar%s", n, n > 1 ? "s" : "");
				else
					std::snprintf(out, size, "-");
				break;
			case X_DEPTH: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
			case X_LAND: std::snprintf(out, size, "%s", n > 0 ? "impact" : "none"); break;
			case X_LANE: std::snprintf(out, size, "%s", n >= kEffects ? "TENSION" : kFx[Chain::clampi(n, 0, kEffects - 1)].name); break;
			case X_KNOBS: std::snprintf(out, size, "%s", n > 0 ? "KEEP" : "RETURN"); break;
			case X_PLAYS: std::snprintf(out, size, "%s", n > 0 && n < 5 ? kKindNames[n] : "-"); break;
			case X_SOUND: std::snprintf(out, size, "%s", n == 0 ? "only" : n == 1 ? "+ORAGE" : "-"); break;
			case X_PAGE: std::snprintf(out, size, "%d", n + 1); break;
			case X_LEN: std::snprintf(out, size, "%d bar%s", n, n > 1 ? "s" : ""); break;
			case X_PLAY: std::snprintf(out, size, "%s", n > 0 ? "on" : "off"); break;
			case X_CLRLANE:
			case X_CLEAR: std::snprintf(out, size, "%s", n > 0 ? "now" : "-"); break;
			case X_CHNEXT:
				if (n > 0 && n <= kScenes)
					std::snprintf(out, size, "%s", session::sceneTag(n - 1));  // (patterns32) "B3"
				else
					std::snprintf(out, size, "--");
				break;
			case X_CHBARS: std::snprintf(out, size, "%d bar%s", n, n > 1 ? "s" : ""); break;
			case X_XYDOSE: std::snprintf(out, size, "%s", n > 0 ? "FULL" : "PRESS"); break;  // (lot1512 liste)
			case X_AUTOSTORE: std::snprintf(out, size, "%s", n > 0 ? "on" : "off"); break;
			default:
				if (x >= X_SC0 && x <= X_SC7)  // SEND C
					std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
				else if (size)
					out[0] = 0;
				break;
		}
	}

	// --- the rack transitions (charter) ---------------------------------------------------
	/// kind: 0 none, 1 BUILD, 2 CUT, 3 BREAKDOWN, 4 FADE; progress 0 -> 1 over
	/// the waiting bars, once a tick; 1 on the landing downbeat, then kind 0.
	/// (2026-11-17, fix) `spanTicks` (> 0): the ticks from its start to its
	/// landing, as Core's plan says; the pace is right from the first tick (it
	/// was guessed as 4 bars until the second: a short CUT came in late).
	void transition(int kind, float progress, int spanTicks = 0) {
		if (kind < 0 || kind > 4)
			kind = 0;
		if (kind == 0) {
			if (tKind != 0)
				endTransition();
			return;
		}
		if (kind != tKind) {
			endTransition();
			tKind = kind;
			tLastProg = progress;
			tStep = spanTicks > 0 ? 1.f / static_cast<float>(spanTicks) : 1.f / (4 * kWholeTicks);
			tLanded = false;
			mapStart(kind);
		}
		else if (progress > tLastProg) {
			tStep = progress - tLastProg;
			tLastProg = progress;
		}
		tProg = clampf(progress, 0.f, 1.f);
		if (playStretch && !tLanded)
			mapDrive(tProg);
		if (tProg >= 1.f && !tLanded) {
			tLanded = true;
			land();
		}
	}
	/// The energy of the rack, from Session: offset -1..+1.
	void rackEnergy(float offset) { energyOffset = clampf(offset, -1.f, 1.f); }
	float transAmount() const { return on(G_TRANS) ? g(G_TRANS_AMT) : 0.f; }
	float ticksLeft() const { return tStep > 0.f ? (1.f - tProg) / tStep : 0.f; }
	// --- the TRANS MAP (2026-11-03): a Session transition plays a recorded slot ---------
	/// The slot kind `k` plays, -1 = ORAGE's built-in sound only (or TRANS off).
	int mappedSlot(int k) const {
		int s = k > 0 && k < 5 ? mapSlot[k] : -1;
		return s >= 0 && s < kSlots && slot[s].used() && on(G_TRANS) ? s : -1;
	}
	/// A Session transition starts: its slot, stretched to its length.
	void mapStart(int k) {
		int s = mappedSlot(k);
		if (s < 0)
			return;
		stopReplay();  // a slot that was playing gives way (its knobs as it says)
		playSlot = s;
		playArmed = false;
		playStretch = true;
		playIndex = 0;
		stretchAt = 0;
		kplay.start(slot[s].knobs, [this](const KnobLane& l, int d) { knobSend(l, d); });
		tOwnOff = mapOnly[k];
		guide.say("%s plays T%d%s", kKindNames[k], s + 1, tOwnOff ? "" : " + ORAGE");
	}
	/// The progress of the transition is the slot's time.
	void mapDrive(float p) {
		if (!playStretch || playSlot < 0)
			return;
		const Slot& s = slot[playSlot];
		int64_t len = int64_t(s.bars) * barT();
		int64_t at = static_cast<int64_t>(std::floor(clampf(p, 0.f, 1.f) * static_cast<float>(len)));
		if (at >= len)
			at = len - 1;
		stretchAt = static_cast<int>(at);
		replayTo(s, at, clk);
	}
	/// The landing of a Session transition that played a slot: its impact
	/// (LAND, unless the built-in sound gives one), its knobs back or kept.
	void mapLand() {
		if (!playStretch || playSlot < 0)
			return;
		bool landIt = slot[playSlot].land;
		float depth = std::min(1.f, slot[playSlot].depth);
		bool builtInImpact = !tOwnOff && (tKind == 1 || tKind == 2) && transAmount() > 0.f;
		stopReplay(true);
		if (landIt && !builtInImpact)
			fire(E_IMPACT, clk, depth);
	}
	void land() {
		mapLand();
		if (tOwnOff) {
			for (float& t : trans)
				t = 0.f;
			return;
		}
		float a = transAmount();
		if (tKind == 1 || tKind == 2) {
			for (int e : {E_NOISEUP, E_PITCHUP, E_SWEEP})
				if (chain.voice[e - E_NOISEUP].external)
					chain.stopRiser(e);
			if (a > 0.f)
				fire(E_IMPACT, clk, a);
		}
		if (tKind == 3 && chain.voice[E_DOWNLIFT - E_NOISEUP].external)
			chain.stopRiser(E_DOWNLIFT);
		for (float& t : trans)
			t = 0.f;
	}
	void endTransition() {
		for (int e = E_NOISEUP; e <= E_REVCYM; e++)
			if (chain.voice[e - E_NOISEUP].external && !isOneShot(e))
				chain.stopRiser(e);
		for (float& t : trans)
			t = 0.f;
		tKind = 0;
		tProg = 0.f;
		tLanded = false;
		// A Session transition cancelled before its landing: its slot stops.
		if (playStretch)
			stopReplay(true);
		tOwnOff = false;
	}
	/// The progress of the transition at this sample (between its ticks).
	float transitionNow() const { return clampf(tProg + tStep * clampf(tickPhase / std::max(clk.spt, 1.f), 0.f, 1.f), 0.f, 1.f); }
	/// At every sample of a transition: what each kind asks of the effects.
	void driveTransition() {
		if (tKind == 0 || tLanded || tOwnOff)
			return;
		float a = transAmount();
		float p = transitionNow();
		switch (tKind) {
			case 1:  // BUILD: noise and pitch rising, the master's high-pass opening up
				if (a > 0.f) {
					chain.driveRiser(E_NOISEUP, p, clk);
					chain.driveRiser(E_PITCHUP, p, clk);
					chain.driveRiser(E_SWEEP, p, clk);
				}
				trans[E_NOISEUP] = a;
				trans[E_PITCHUP] = 0.7f * a;
				trans[E_SWEEP] = 0.85f * a;
				break;
			case 2: {  // CUT: the last beat silent
				// (2026-11-12, final) ...and open again 5 ms before the landing: the
				// silence (1 ms) is gone when the first kick of the drop strikes.
				float samplesLeft = (1.f - p) / std::max(tStep, 1e-6f) * clk.spt;
				bool last = ticksLeft() <= kPPQN + 0.5f && samplesLeft > kCutOpenSeconds * sr;
				trans[E_SILENCE] = last ? clampf(1.5f * a, 0.f, 1.f) : 0.f;  // a cut is a cut
				break;
			}
			case 3:  // BREAKDOWN: the filter closes, the space opens, a downlifter
				if (a > 0.f)
					chain.driveRiser(E_DOWNLIFT, p, clk);
				trans[E_DOWNLIFT] = a;
				trans[E_CLOSE] = 0.85f * a * p;
				trans[E_REVERB] = 0.6f * a * p;
				break;
			case 4:  // FADE: a long swell of space
				trans[E_WASH] = 0.8f * a * p;
				trans[E_CLOSE] = 0.3f * a * p;
				break;
			default: break;
		}
	}

	// --- the clock ------------------------------------------------------------------------
	/// A tick of Push Core (the module calls it before the sample of that tick).
	void onTick(int64_t t) {
		extTick = true;
		extTickValue = t;
	}
	/// Core's transport reset: what waited for the grid comes in now.
	void onTransportReset() {
		for (int e = 0; e < kEffects; e++)
			if (pad[e].waiting)
				open(e, clk);
		// (2026-11-19, reana3) Stop with the clock already stopped = Core's
		// TAILS EMPTIED: ORAGE's spaces too (a latched FREEZE, DELAY or DUB rang
		// on for more than 30 s after it), judged a millisecond later (a Play
		// resets the clock as well). The latched effects stay latched.
		if (!runningNow)
			stopAgain = 48;
	}
	int stopAgain = 0;  // (reana3) samples before a Stop again is judged
	/// The ticks went back to `to` (Play: Core's begin again at 0, and ORAGE counts
	/// alone while the clock is stopped): what was counted from an old tick goes on
	/// where it was. Called before `tick` changes.
	void clockBack(int64_t to) {
		const int64_t by = to - tick;
		if (recOn && recSlot >= 0) {
			Slot& s = slot[recSlot];
			if (s.count <= 1 && !s.knobs.count && core::meter::isBarLine(to)) {  // nothing played yet: it starts with the Play
				recStart = to;
				s.count = 0;
				std::memset(recLast, 0, sizeof(recLast));
			}
			else
				finishRecording(true);
		}
		if (replaying() && !playArmed && !playStretch) {  // the slot from its start, on the bar
			const int s = playSlot;
			stopReplay();
			playSlot = s;
			playArmed = true;
		}
		morphStart += by;
		tenStart += by;
		tenEnd = barAfter(tenEnd + by);
		if (freezeGrabUntil >= 0.0)
			freezeGrabUntil = std::max(0.0, freezeGrabUntil + by);
		for (int e = E_NOISEUP; e <= E_REVCYM; e++) {
			RiserVoice& v = chain.voice[e - E_NOISEUP];
			if (!v.on || v.external)
				continue;
			v.start += by;
			v.startTick += by;
			v.land = isRiser(e) && e != E_DOWNLIFT ? barAfter(v.land + by) : v.land + by;
		}
		chain.rep.startTick += by;
		for (CapEv& e : capEv)
			e.tick += by;
	}
	double barAfter(double pos) const {  // the bar line at `pos` or after
		const double bar = core::meter::current().barStartD(pos);
		return pos - bar > 1e-3 ? bar + barT() : bar;
	}
	/// (lot 0812F finitions) Core's PANIC: what HOLD (or Shift) latched let go,
	/// the risers stopped, the spaces emptied (a latched FREEZE, DELAY, DUB rang
	/// on for ever). HOLD itself stays as set.
	void panic() {
		unlatchAll();
		for (int e = E_NOISEUP; e <= E_REVCYM; e++)
			if (chain.riserOn(e))
				chain.stopRiser(e);
		chain.cutTails();
	}
	void tickEvent(const Clock& c) {
		int64_t t = c.tick;
		// QUANT: what waited for the sixteenth.
		bool sixteenth = Chain::placeDue(t, c.swing, kStep, c.swing8);
		int silRate = silenceRate();
		for (int e = 0; e < kEffects; e++) {
			Pad& p = pad[e];
			int rate = e == E_SILENCE ? silRate : kStep;
			bool due = e == E_SILENCE ? (rate > 0 && Chain::placeDue(t, c.swing, rate, c.swing8)) : sixteenth;
			if (p.shot && !p.waiting) {  // struck a tick ago (long enough for a recording to hold it)
				p.shot = false;
				if (!p.held && !p.latched && !p.cvHeld)
					p.env.gate = false;
			}
			if (p.waiting && due)
				open(e, c);
			if (p.releaseWaiting && due) {
				p.releaseWaiting = false;
				p.env.gate = false;
			}
		}
		barReleaseTick(c);  // (2026-11-12, final) RETURN: off on the downbeat
		chainBar(c);  // (2026-11-04) the chain of the scenes; not while one waits (below: that one wins)
		// A scene waiting for the bar.
		if (sceneNext >= 0 && core::meter::isBarLine(t))
			applyScene(sceneNext, c);
		// Recording.
		if (recArmed && core::meter::isBarLine(t)) {
			recArmed = false;
			recOn = true;
			recStart = t;
			recFull = false;
			Slot& s = slot[recSlot];
			keepSlot(recSlot, "T%d recorded over", recSlot + 1);
			s.bars = recBars;
			s.count = 0;
			s.knobs.clear();
			recKnobFull = false;
			std::memset(recLast, 0, sizeof(recLast));
		}
		if (recOn) {
			int64_t at = t - recStart;
			Slot& s = slot[recSlot];
			if (at >= int64_t(recBars) * barT()) {
				finishRecording(false);
			}
			else {
				for (int lane2 = 0; lane2 < kLanes; lane2++) {
					float v = lane2 == kEnergyLane ? knob[G_ENERGY] : user[lane2];
					uint8_t q = static_cast<uint8_t>(std::lround(clampf(v, 0.f, 1.f) * 255.f));
					if (q != recLast[lane2] || (at == 0 && lane2 == kEnergyLane)) {
						if (s.count >= kMaxEvents) {
							if (!recFull)
								guide.say("T%d FULL: the end is cut", recSlot + 1);
							recFull = true;
							break;
						}
						s.ev[s.count++] = Event{static_cast<uint16_t>(at), static_cast<uint8_t>(lane2), q};
						recLast[lane2] = q;
					}
				}
			}
		}
		else if (!recArmed)
			capTick(t);  // (reanalyse 4, manques) for CAPTURE
		// (2026-11-17, fix) The knobs of a slot that ended going back, a share a tick.

		kplay.returnStep([this](const KnobLane& l, int d) { knobSend(l, d); });
		// Replay.
		if (playArmed && core::meter::isBarLine(t)) {
			playArmed = false;
			playStart = t;
			playIndex = 0;
			for (float& r : replay)
				r = 0.f;
			kplay.start(slot[playSlot].knobs, [this](const KnobLane& l, int d) { knobSend(l, d); });
		}
		if (playSlot >= 0 && !playArmed && !playStretch) {
			const Slot& s = slot[playSlot];
			int64_t at = t - playStart;
			if (at >= int64_t(s.bars) * barT()) {
				bool landIt = s.land;
				stopReplay(true);
				if (landIt)
					fire(E_IMPACT, c, std::min(1.f, s.depth));
			}
			else
				replayTo(s, at, c);
		}
	}
	/// (lot 0812B basse) Where the slot playing ends, in ticks of the clock: its
	/// bars from its start, or (stretched by a Session transition) the landing.
	double slotLandTick(const Slot& s, const Clock& c) const {
		if (playStretch)
			return tStep > 0.f ? c.pos + static_cast<double>(ticksLeft()) : -1.0;
		return static_cast<double>(playStart) + static_cast<double>(s.bars) * barT();
	}
	/// The slot playing, its moves up to tick `at` of it (and the machines' knobs).
	void replayTo(const Slot& s, int64_t at, const Clock& c) {
		while (playIndex < s.count && s.ev[playIndex].tick <= at) {
			const Event& ev = s.ev[playIndex++];
			float v = ev.value / 255.f;
			if (ev.lane == kEnergyLane)
				replayEnergy = v;
			else if (ev.lane < kEffects) {
				const float was = replay[ev.lane], to = clampf(v * s.depth, 0.f, 1.f);
				replay[ev.lane] = to;
				if (was <= 0.f && to > 0.f) {
					replaySn[ev.lane] = ++replaySerial;
					if (ev.lane == E_FREEZE)  // as its pad: it takes what plays now
						freezeGrabUntil = c.pos + grabTicks();
				}
				// A riser played back starts its voice, counted from here.
				// (lot 0812B basse) It lands on the slot's end (the drop): with its own
				// Bars (4 from the factory) the PITCH UP of an 8-bar FULL-ON landed
				// in the middle, the SWEEP of a 4-bar GOA at 50 % on the drop.
				if (isRiser(ev.lane) && v > 0.f && !chain.riserOn(ev.lane))
					startRiser(ev.lane, c, slotLandTick(s, c));
				if (isOneShot(ev.lane) && v > 0.f && !chain.riserOn(ev.lane))
					fire(ev.lane, c, v);
			}
		}
		kplay.to(s.knobs, static_cast<int>(at), [this](const KnobLane& l, int d) { knobSend(l, d); });
		// (lot 23) What goes at the next tick (a stretched slot: its landing alone, its ticks are not the clock's).
		leaving = 0;
		leavingAll = playStretch ? ticksLeft() <= 1.5f : at + 1 >= slotTicks(s);
		if (leavingAll)
			leaving = ~uint64_t(0);
		else if (!playStretch)
			for (int i = playIndex; i < s.count && s.ev[i].tick <= at + 1; i++)
				if (s.ev[i].lane < kEffects) {
					const uint64_t bit = uint64_t(1) << s.ev[i].lane;
					leaving = s.ev[i].value ? leaving & ~bit : leaving | bit;
				}
	}
	/// (lot 23) An effect a slot, a transition or a curve let go: as Env (10 ms, fast first).
	float letGo(float v) const { return std::max(0.f, v - coefLetGo * (0.25f + 3.f * v)); }

	// --- audio --------------------------------------------------------------------------------
	struct In {
		float l = 0.f, r = 0.f;
		float sc = 0.f;
		bool scConnected = false;
		float scBus = 0.f;      // the side-chain bus (core/Sidechain.hpp), 0..1
		bool busLive = false;
		float bpm = 120.f;
		float energyCv = 0.f;   // the ENERGY input, volts
		bool energyCvOn = false;
		int gateChannels = 0;   // the GATE input: channel n holds effect gateFx + n
		float gate[16] = {};
		int slotChannels = 0;   // the SLOT input: a trigger plays the slot edited (poly: channel n = T n+1)
		float slotTrig[16] = {};
		// The assignable jacks (core/ModIn.hpp): MOD 1-4 in volts, which are
		// cabled, and which CV OUT are.
		float mod[core::kModIns] = {};
		bool modWired[core::kModIns] = {};
		bool cvOutWired[core::kCvOuts] = {};
		bool ecorceAfter = false;  // (2026-11-05) an ECORCE limits after ORAGE on Core's master
	};
	/// The inputs of the module, once a sample.
	void cvInputs(const In& in) {
		cvEnergy = in.energyCvOn ? clampf(in.energyCv / 10.f, -1.f, 1.f) : 0.f;
		for (int ch = 0; ch < 16; ch++) {
			bool was = gateWas[ch];
			bool high = ch < in.gateChannels && (was ? in.gate[ch] > 0.5f : in.gate[ch] >= 1.f);
			if (high != was) {
				int e = (gateFx + ch) % kEffects;
				if (high)
					cvDown(e);
				else
					cvUp(e);
				gateWas[ch] = high;
			}
			bool sWas = slotWas[ch];
			bool sHigh = ch < in.slotChannels && (sWas ? in.slotTrig[ch] > 0.5f : in.slotTrig[ch] >= 1.f);
			if (sHigh && !sWas)
				tapSlot(in.slotChannels > 1 ? ch : selected);
			slotWas[ch] = sHigh;
		}
	}
	/// The LFOs of the effects, at this sample: AMOUNT ones scale `a` (in
	/// process()), CTRL ones write playKnob[], which the chain reads then.
	void lfoControls() {
		bool any = false;
		for (int e = 0; e < kEffects; e++) {
			float depth = live[lfoParam(e, LFO_DEPTH)];
			if (depth <= 0.f)
				continue;
			int dest = static_cast<int>(core::fast::lroundExact(live[lfoParam(e, LFO_DEST)]));
			if (dest <= 0 || !kFx[e].p[dest - 1].name)
				continue;
			if (!any) {
				std::memcpy(playKnob, live, sizeof(playKnob));
				any = true;
			}
			int id = fxParam(e, dest - 1);
			ParamRange r = paramRange(id);
			float u = lfoValue(static_cast<int>(core::fast::lroundExact(live[lfoParam(e, LFO_SHAPE)])),
			                   static_cast<int>(core::fast::lroundExact(live[lfoParam(e, LFO_RATE)])), e, clk.pos);
			playKnob[id] = clampf(live[id] + depth * (u - 0.5f) * (r.max - r.min), r.min, r.max);
		}
		chain.knob = any ? playKnob : live;
	}
	/// (2026-11-05) The pressure on a switch: a repeat's gate shorter (the
	/// chop of the roll), GATER's duty open. Over the LFOs, into playKnob[].
	void pressureControls() {
		bool copied = chain.knob == playKnob;
		for (int e = E_RPT4; e <= E_GATER; e++) {
			const Pad& p = pad[e];
			if (!p.held || p.pressure <= 0.f || (e > E_RPT32 && e != E_GATER))
				continue;
			if (!copied) {
				std::memcpy(playKnob, live, sizeof(playKnob));
				copied = true;
			}
			int id = e == E_GATER ? fxParam(e, 1) : fxParam(e, 0);
			float v = playKnob[id];
			playKnob[id] = e == E_GATER ? v + (1.f - v) * p.pressure : v * (1.f - 0.75f * p.pressure);
		}
		if (copied)
			chain.knob = playKnob;
	}
	/// (v4 balayage) A favourite's variant: the KIND of its effect forced in
	/// playKnob[] while the effect plays (held, latched, waiting for the grid,
	/// its envelope or its voice still sounding); then the variant is done and
	/// the effect is as its knobs say (the knob itself never moved).
	bool variantAlive(int e) const {
		const Pad& p = pad[e];
		return p.held || p.latched || p.cvHeld || p.waiting || p.riserRun || p.env.gate || p.env.value > 0.f ||
		       (familyOf(e) == F_RISER && chain.riserOn(e)) || arr[e] > 0.f || arrS[e] > 0.f;
	}
	/// The press of a variant favourite: its KIND in what the chain reads at
	/// once (a riser opened on the press reads it there: a siren from its
	/// first sample); variantControls() keeps it then, sample by sample.
	void variantNow(int e) {
		int v = variantOn[e];
		if (!favVarFits(v, e))
			return;
		if (chain.knob != playKnob) {
			std::memcpy(playKnob, live, sizeof(playKnob));
			chain.knob = playKnob;
		}
		playKnob[fxParam(e, kFavVar[v].control)] = static_cast<float>(kFavVar[v].value);
	}
	void variantControls() {
		bool copied = chain.knob == playKnob;
		for (int e : kVarEffects) {
			int v = variantOn[e];
			if (v < 0)
				continue;
			if (!favVarFits(v, e) || !variantAlive(e)) {
				variantOn[e] = -1;
				continue;
			}
			if (!copied) {
				std::memcpy(playKnob, live, sizeof(playKnob));
				copied = true;
			}
			playKnob[fxParam(e, kFavVar[v].control)] = static_cast<float>(kFavVar[v].value);
		}
		if (copied)
			chain.knob = playKnob;
	}
	float lfoAmount(int e) const {
		float depth = live[lfoParam(e, LFO_DEPTH)];
		if (depth <= 0.f || core::fast::lroundExact(live[lfoParam(e, LFO_DEST)]) != 0)
			return 1.f;
		float u = lfoValue(static_cast<int>(core::fast::lroundExact(live[lfoParam(e, LFO_SHAPE)])), static_cast<int>(core::fast::lroundExact(live[lfoParam(e, LFO_RATE)])),
		                   e, clk.pos);
		return 1.f - depth * (1.f - u);
	}
	/// One sample. `l`, `r`: the master in, the master out.
	void process(float& l, float& r, const In& in, const Context& c) {
		samples += 1.0;
		guide.advance(1.f / sr);
		undo.advance(1.f / sr);
		cvInputs(in);
		// --- clock: Core's ticks while it runs, ours at its tempo otherwise.
		clk.sr = sr;
		clk.spt = sr * 60.f / (std::max(in.bpm, 20.f) * kPPQN);
		clk.swing = c.swing;
		clk.swing8 = core::swingEighths();  // (lot2012 orage2) the repeats follow it
		clk.root = c.root;
		clk.degrees = c.scale->semis;  // (lot 9) COMB in the scale
		clk.degreeCount = c.scale->size;
		clk.sc = in.sc;
		clk.scConnected = in.scConnected;
		clk.scBus = in.scBus;
		clk.busLive = in.busLive;
		clk.tickNow = false;
		if (extTick && c.running) {
			if (extTickValue < tick)
				clockBack(extTickValue);
			tick = extTickValue;
			tickPhase = 0.f;
			clk.tickNow = true;
		}
		else {
			tickPhase += 1.f;
			if (!c.running && tickPhase >= clk.spt) {
				tickPhase -= clk.spt;
				tick++;
				clk.tickNow = true;
			}
		}
		extTick = false;
		if (c.running != wasRunning)
			for (auto& p : pad) p.parked = !c.running;
		if (c.running && !wasRunning)
			tickPhase = 0.f;
		if (!c.running && wasRunning)
			sceneChain.start(sceneNow);  // (2026-11-04) the bars count again from the next start
		if (stopAgain > 0 && --stopAgain == 0 && !c.running)
			chain.cutTails();  // (reana3) Stop again: the spaces emptied, as Core's returns
		runningNow = c.running;
		wasRunning = c.running;
		clk.tick = tick;
		clk.pos = static_cast<double>(tick) + std::min(1.f, tickPhase / clk.spt);
		if (clk.tickNow)
			tickEvent(clk);
		driveTransition();

		// --- the scene buttons held: store.
		for (int s = 0; s < kScenes; s++)
			if (sceneDown[s] >= 0.0 && !sceneDone[s] && !sceneFull[s] && samples - sceneDown[s] >= kHoldSeconds * sr) {
				if (!holdStores(s)) {
					sceneFull[s] = true;
					holdScene(s);  // says it
					continue;
				}
				storeWas = scene[s];  // (2026-11-04) put back if the hold becomes a chain
				storeWasScene = s;
				storeWasNow = sceneNow;
				storeScene(s);
				sceneDone[s] = true;
			}
		// --- the morph of a scene.
		if (morphing) {
			float x = std::max(0.f, static_cast<float>((clk.pos - morphStart) / morphLen));
			if (x >= 1.f) {
				x = 1.f;
				morphing = false;
			}
			for (int i = 0; i < P_COUNT; i++) {
				if (!morphMask[i])
					continue;
				if (paramSwitch(i))
					setKnob(i, x >= 1.f ? morphTo[i] : morphFrom[i]);
				else
					setKnob(i, lerpf(morphFrom[i], morphTo[i], x));
			}
		}
		tensionReturn();  // (2026-11-12, final) RETURN: TENSION gliding to 0
		if (freezeGrabUntil >= 0.0 && clk.pos >= freezeGrabUntil)
			freezeGrabUntil = -1.0;
		chain.freezeGrab = freezeGrabUntil >= 0.0;
		modJacks(in);
		lfoControls();
		pressureControls();
		variantControls();  // (v4 balayage) a favourite's variant: its KIND while it plays
		xyControls();  // (2026-11-05) wave 3: the finger on the XY pad

		// (2026-11-05) A riser let go has reached its downbeat: its pad is free.
		for (int e = E_NOISEUP; e <= E_REVCYM; e++)
			if (pad[e].riserRun && !chain.riserOn(e)) {
				pad[e].riserRun = false;
				if (!pad[e].held && !pad[e].latched && !pad[e].cvHeld)
					gateOff(e);
			}
		// (2026-11-05) COLOR (centre = the wire: the stage does not run) and ECHO,
		// a throw into DELAY (first half of the knob) then DUB (second half).
		float col = g(G_COLOR) - 0.5f;
		float colorTo = std::fabs(col) <= kColorWire ? 0.f : clampf((col - (col > 0.f ? kColorWire : -kColorWire)) / (0.5f - kColorWire), -1.f, 1.f);
		if (coefSr != sr)
			coefColor = 1.f - std::exp(-1.f / (0.02f * sr));
		// (v10) COLOR glides (20 ms): turned fast, by a CV or a scene without MORPH it
		// stepped the filter (9 clicks in 10, 1.79 V); back at the wire it stops again
		colorS += (colorTo - colorS) * coefColor;
		if (std::fabs(colorTo - colorS) < 1e-4f)
			colorS = colorTo;
		chain.color = colorS;
		float echo = g(G_ECHO);
		float echoDelay = clampf(2.f * echo, 0.f, 1.f), echoDub = clampf(2.f * echo - 1.f, 0.f, 1.f);
		// (2026-11-12, final) FILL: the master thrown into DELAY while held (in
		// and out over 4 ms: the echoes repeat no step).
		// (r4 perf) the constant coefficients once per sample rate (four exp of
		// MinGW's x87 libm at every sample before); the same numbers, to the bit.
		if (coefSr != sr) {
			coefSr = sr;
			coefDose = 1.f - std::exp(-1.f / (0.008f * sr));
			coefLetGo = 1.f / (0.01f * sr);
			coefFill = 1.f - std::exp(-1.f / (0.004f * sr));
			coefGlide = 1.f - std::exp(-1.f / (0.004f * sr));
			coefFast = 1.f - std::exp(-1.f / (0.001f * sr));
			coefMacro = 1.f - std::exp(-1.f / (0.03f * sr));
		}
		fillS += ((filling() ? 1.f : 0.f) - fillS) * coefFill;
		if (!filling() && fillS < 1e-4f)
			fillS = 0.f;
		echoDelay = std::max(echoDelay, fillS);
		ecorceAfter = in.ecorceAfter;
		chain.ceilingMax = in.ecorceAfter;
		chain.lexBass = g(G_LEX_BASS);  // (2026-11-05, son) FX 5/5 "224"
		chain.lexDiff = g(G_LEX_DIFF);
		chain.lexMod = static_cast<int>(std::lround(g(G_LEX_MOD)));
		// --- the amounts.
		const float glide = coefGlide;
		const float fast = coefFast;  // a cut: 1 ms
		int repeatOwner = -1;
		uint32_t best = 0;
		bool arrLeft = false;
		const float leaveLeft = (clk.spt - tickPhase) / sr - kLeaveEarly;  // (lot 23) 1 ms of the dry before the tick
		const bool leave = leaving && leaveLeft < kLeaveSeconds;
		const float leaveAt = leave ? leaveShape(leaveLeft / kLeaveSeconds) : 1.f;
		for (int e = 0; e < kEffects; e++) {
			Pad& p = pad[e];
			const bool fresh = p.env.value <= 0.f;
			float env = p.env.step();
			if (env > 0.f && (fresh || p.env.gate)) {
				const float to = depthOf(e);
				doseNow[e] = fresh ? to : doseNow[e] + (to - doseNow[e]) * coefDose;
			}
			p.transportGain = p.parked ? std::fmax(0.f, p.transportGain - 50.f / sr) : std::fmin(1.f, p.transportGain + 50.f / sr);
			user[e] = env > 0.f ? env * doseNow[e] * xfGain[e] * p.transportGain : 0.f;
			float tr = trans[e] <= 0.f && e != E_SILENCE ? letGo(transS[e]) : transS[e] + (trans[e] - transS[e]) * (e == E_SILENCE ? fast : glide);
			transS[e] = tr < 1e-4f && trans[e] <= 0.f ? 0.f : tr;
			float rp = leave && (leaving >> e & 1) && !isRiser(e) && !isOneShot(e) ? std::min(replayS[e], replay[e] * leaveAt) : replay[e] <= 0.f ? letGo(replayS[e]) : replayS[e] + (replay[e] - replayS[e]) * glide;
			replayS[e] = rp < 1e-4f && replay[e] <= 0.f ? 0.f : rp;
			float a = std::max(user[e], std::max(transS[e], replayS[e]));
			if (arrAny) {  // (lot 9, orage2) held by a curve
				float ar = arr[e] <= 0.f && e != E_SILENCE ? letGo(arrS[e]) : arrS[e] + (arr[e] - arrS[e]) * (e == E_SILENCE ? fast : glide);
				arrS[e] = ar < 1e-4f && arr[e] <= 0.f ? 0.f : ar;
				a = std::max(a, arrS[e]);
				arrLeft |= arrS[e] > 0.f || arr[e] > 0.f;
			}
			if (e == E_DELAY && echoDelay > a)
				a = echoDelay;
			else if (e == E_DUB && echoDub > a)
				a = echoDub;
			if (a > 0.f)
				a *= lfoAmount(e);
			chain.amount[e] = a;
			if (isRepeat(e) && a > 0.f) {
				// The hand first (the last pad), then the lane of a slot that came up last;
				// one that only fades out gives the buffer to any other.
				uint32_t sn = p.held || p.latched ? 0x40000000u + p.serial : arr[e] > 0.f ? 1u + arrSn[e] : replay[e] > 0.f ? 1u + replaySn[e] : replayS[e] > 0.f || arrS[e] > 0.f ? 0u : 1u;
				if (repeatOwner < 0 || sn > best) {
					repeatOwner = e;
					best = sn;
				}
			}
		}
		arrAny = arrLeft;
		// Repeat held: a roll of the buffer, unless a repeat pad has it.
		rollEnv = repeatHeld ? std::min(1.f, rollEnv + 1.f / (0.003f * sr)) : std::max(0.f, rollEnv - 1.f / (std::max(0.005f, 1.5f * clk.spt / sr) * sr));
		chain.repeatOwner = repeatOwner;
		chain.rollTicks = core::kRepeatRateTicks[rollRate & 7];
		chain.rollAmount = repeatOwner < 0 ? rollEnv : 0.f;
		for (int f = 0; f < kFamilies; f++)
			chain.famOn[f] = familyHeard(f);
		// The intensity macro: the strip with nothing held, the rack's energy
		// (unless RACK NRG says the depth only) and the ENERGY input.
		const bool leaveMacro = leave && leavingAll && replayEnergy >= 0.f;
		float energy = replayEnergy >= 0.f ? replayEnergy : g(G_ENERGY);
		if (leaveMacro)
			energy = lerpf(std::min(energy, g(G_ENERGY)), energy, leaveAt);
		float rack = rackMacro();
		float target = clampf(energy + rack + cvEnergy, 0.f, 1.f);
		macroS = leaveMacro && target < macroS ? target : macroS + (target - macroS) * coefMacro;
		if (target <= 0.f && macroS < 1e-5f)
			macroS = 0.f;
		chain.macro = macroS;
		chain.rackDim = energyOffset < 0.f ? -energyOffset : 0.f;  // (fix2) the rack's ENERGY under 0

		float inL = l, inR = r;
		chainRan = false;
		// (2026-11-12, final) SEND only off the master insert: there it would
		// leave the whole set silent (the display says it is ignored).
		chain.noSend = insert;
		// (2026-11-12, final) BYPASS in and out over 15 ms (was a step from one
		// sample to the next): the chain runs while it fades, the dry master
		// comes in over it; once bypassed the chain is emptied (no tail frozen
		// in it comes back when BYPASS goes off), and it comes back clean.
		float bypassTo = on(G_BYPASS) ? 1.f : 0.f;
		if (bypassMix != bypassTo) {
			float step = 1.f / std::max(1.f, kBypassSeconds * sr);
			bypassMix = bypassTo > bypassMix ? std::min(bypassTo, bypassMix + step) : std::max(bypassTo, bypassMix - step);
		}
		if (bypassMix >= 1.f) {
			if (!bypassEmpty) {
				chain.empty();
				bypassEmpty = true;
			}
			chain.idle(l, r);
		}
		else {
			bypassEmpty = false;
			if (chain.active()) {
				chain.process(l, r, clk);
				chainRan = true;
			}
			else {
				chain.idle(l, r);
				if (sendOn())
					l = r = 0.f;  // on a send: only what ORAGE adds
			}
			if (bypassMix > 0.f) {
				l += (inL - l) * bypassMix;
				r += (inR - r) * bypassMix;
			}
		}
		// (2026-11-18, fix2) The rack's ENERGY under 0: the master a little
		// lower (up to -3 dB at -1, glides over 50 ms; BYPASS takes it away; on
		// a send nothing). At 0 nothing runs.
		if (chain.rackDim > 0.f || chain.rackDimS > 0.f) {
			chain.rackDimS += (chain.rackDim - chain.rackDimS) * chain.rackDimK;
			if (chain.rackDim <= 0.f && chain.rackDimS < 1e-5f)
				chain.rackDimS = 0.f;
			if (!sendOn()) {
				float gdim = 1.f - Chain::kRackDimMax * chain.rackDimS * (1.f - bypassMix);
				l *= gdim;
				r *= gdim;
			}
		}
		// DUCK: the whole master under the kick (SC IN, else the side-chain bus).
		// (2026-11-12, final) It goes with BYPASS's fade; a source that is gone
		// (or not a number) lets it go: it cannot stay down.
		float duck = g(G_DUCK);
		if (duck > 0.f && bypassMix < 1.f) {
			float x = in.scConnected ? clampf(std::fabs(in.sc) / 5.f, 0.f, 1.f) : (in.busLive ? clampf(in.scBus, 0.f, 1.f) : 0.f);
			if (!std::isfinite(x))
				x = 0.f;
			float dr = g(G_DUCK_REL);
			if (dr != duckRelAt || sr != duckRelSr) {  // (r4 perf) worked out when DuckRel moves
				duckRelAt = dr;
				duckRelSr = sr;
				duckRelCoef = 1.f - std::exp(-1.f / ((0.03f + 0.4f * dr) * sr));
			}
			float rel = duckRelCoef;
			duckEnv = x > duckEnv ? x : duckEnv + (x - duckEnv) * rel;
			if (duckEnv < 1e-6f || !std::isfinite(duckEnv))
				duckEnv = 0.f;
			float gain = 1.f - (1.f - duckLaw.of(duck, duckEnv, sr)) * (1.f - bypassMix);  // (lot22) core/DuckLaw.hpp
			l *= gain;
			r *= gain;
		}
		else
			duckEnv = 0.f;
		// The outputs: the IMPACT trigger, the progress of what moves.
		if (impactLeft > 0)
			impactLeft--;
		if (tKind && !tLanded)
			outProgress = transitionNow();
		else if (replaying()) {
			float len = static_cast<float>(std::max(1, slot[playSlot].bars) * barT());
			outProgress = clampf((static_cast<float>(tick - playStart) + std::min(1.f, tickPhase / clk.spt)) / len, 0.f, 1.f);
		}
		else
			outProgress = clampf(chain.riserShown, 0.f, 1.f);
		cvOuts();
		publish(inL, inR, l, r);
	}

	// --- the assignable jacks: MOD 2/3 CV IN, 3/3 CV OUT (core/ModIn.hpp) ---------------
	/// The travel 0..1 of param `id` in `v`.
	static float travel(int id, float v) {
		ParamRange r = paramRange(id);
		return r.max > r.min ? (v - r.min) / (r.max - r.min) : 0.f;
	}
	/// Each sample, before the LFOs: the four jacks onto modKnob, which `live`
	/// points to while a cabled jack has a target (else live = knob: the sound
	/// of before, untouched). A "*" target moves the control of the effect held
	/// last (focusA()) by its travel.
	void modJacks(const In& in) {
		mod.setJacks(in.mod, in.modWired, in.cvOutWired);
		for (int& id : modSelId)
			id = -1;
		if (!mod.any()) {
			live = knob;
			return;
		}
		std::memcpy(modKnob, knob, sizeof(knob));
		int e = focusA();
		float before[kSelSlots];
		for (int j = 0; j < kSelSlots; j++) {
			int id = selParam(e, j);
			before[j] = modKnob[kSelBase + j] = id >= 0 ? travel(id, knob[id]) : 0.f;
		}
		// (2026-11-05) The routes of MOD: the LFO of the effect the control
		// belongs to (its own Rate and Shape), the effect held for the others.
		const core::ModTable& mt = modTable();
		mod.apply(mt, modKnob, [e](int ref) {
			if (ref < kSel)
				return ref;
			int j = selSlotOf(ref);
			return j >= 0 && selParam(e, j) >= 0 ? kSelBase + j : -1;
		}, [this, e, &mt](int src, int t) {
			if (src == core::MSRC_PRESS)
				return mod.pressNow;
			int ref = mt.valid(t) ? mt.t[t].ref : -1;
			int fx = isLfoParam(ref) ? (ref - G_LFO) / kLfoParams : ref >= kFxParamBase && ref < G_ENERGY ? (ref - kFxParamBase) / kFxParams : e;
			return 2.f * lfoValue(static_cast<int>(std::lround(knob[lfoParam(fx, LFO_SHAPE)])), static_cast<int>(std::lround(knob[lfoParam(fx, LFO_RATE)])), fx, clk.pos) - 1.f;
		});
		for (int s = 0; s < core::kModIns; s++) {
			int r = mod.appliedRef[s];
			if (r < kSelBase)
				continue;
			int j = r - kSelBase, id = selParam(e, j);
			if (id < 0 || modSelId[j] >= 0)
				continue;
			modSelId[j] = id;
			ParamRange pr = paramRange(id);
			modKnob[id] = clampf(modKnob[id] + (modKnob[r] - before[j]) * (pr.max - pr.min), pr.min, pr.max);
		}
		live = modKnob;
	}
	/// A cabled jack moves param `id`: its value as it plays into `v`.
	bool modulated(int id, float& v) const {
		if (!isParam(id) || live == knob)
			return false;
		bool moved = mod.modulated(modTable(), id, v);
		for (int j = 0; j < kSelSlots && !moved; j++)
			moved = modSelId[j] == id;
		if (moved)
			v = live[id];
		return moved;
	}
	/// The two CV OUT, at the end of the sample.
	void cvOuts() {
		if (mod.a.source[0] == core::CVS_OFF && mod.a.source[1] == core::CVS_OFF) {  // nothing asks
			mod.outVolts[0] = mod.outVolts[1] = 0.f;
			return;
		}
		int e = focusA();
		float u = lfoValue(static_cast<int>(std::lround(live[lfoParam(e, LFO_SHAPE)])), static_cast<int>(std::lround(live[lfoParam(e, LFO_RATE)])), e,
		                   clk.pos);
		cvFrame.lfo = 2.f * u - 1.f;
		cvFrame.energy = anyHeld() ? clampf(holdEnergy + energyOffset + cvEnergy, 0.f, 1.f) : macroS;
		cvFrame.morph = xfOn ? xfPos : (morphing ? clampf(static_cast<float>((clk.pos - morphStart) / morphLen), 0.f, 1.f) : 0.f);
		cvFrame.natural[CVN_DEPTH] = clampf(chain.amount[e], 0.f, 1.f);
		float pump = chainRan ? chain.pumpShown : 0.f;
		float duck = g(G_DUCK) > 0.f ? clampf(duckLaw.taken(), 0.f, 1.f) : 0.f;
		cvFrame.natural[CVN_DUCK] = 1.f - (1.f - pump) * (1.f - duck);
		const float* played = chain.knob ? chain.knob : live;
		for (int o = 0; o < core::kCvOuts; o++)
			mod.outVolts[o] = mod.cvVolts(o, modTable(), cvFrame, [&](int ref) {
				if (ref < kSel)
					return played[ref];
				int id = selParam(e, selSlotOf(ref));
				return id >= 0 ? travel(id, played[id]) : 0.f;
			});
	}
	/// An entry of Undo before the target of MOD n (slot 0..3) or the source of
	/// CV OUT n (4..5) changes.
	void keepModSlot(int slot) {
		if (slot >= core::kModSlots) {  // (2026-11-05) MOD held: one entry a hold
			if (mod.gestureKeep())
				keep("MOD routes");
			return;
		}
		if (slot < core::kModIns)
			keep("MOD %d target", slot + 1);
		else
			keep("CV OUT %d source", slot - core::kModIns + 1);
	}
	/// The encoders of CV IN (1-4 the targets, 5-8 the amounts) and of CV OUT
	/// (1-2 the sources).
	void modEncoder(int i, int delta, bool fine) {
		const core::ModTable& t = modTable();
		char msg[48];
		if (devPage == DP_CVIN) {
			if (i < core::kModIns) {
				keepGesture(500 + i, "MOD target");
				mod.turnTarget(i, delta, t, fine);
				mod.assignedText(i, t, msg, sizeof(msg));
				guide.say("%s", msg);
			}
			else {
				keepGesture(510 + i, "MOD amount");
				mod.turnAmount(i - core::kModIns, delta, fine);
				dirty = true;  // the amounts are Rack params
			}
			return;
		}
		if (i < core::kCvOuts) {
			keepGesture(520 + i, "CV OUT source");
			mod.turnSource(i, delta, t, fine);
			mod.assignedText(core::kModIns + i, t, msg, sizeof(msg));
			guide.say("%s", msg);
		}
	}
	/// Row 8 on CV IN / CV OUT: LEARN (again = off), Delete + pad = cleared.
	void modPadDown(int col) {
		int slot = core::modPadSlot(col, devPage == DP_CVOUT);
		if (slot < 0)
			return;
		char msg[48], n[8];
		core::ModIn::slotName(slot, n, sizeof(n));
		if (deleteHeld) {
			keepModSlot(slot);
			mod.clear(slot);
			guide.say("%s: cleared (Undo)", n);
			return;
		}
		mod.learn(slot);
		if (mod.learning == slot)
			mod.learnText(msg, sizeof(msg));
		else
			std::snprintf(msg, sizeof(msg), "%s: learn off", n);
		guide.say("%s", msg);
	}
	/// The right-click menu of a jack (UI thread, core::ModIn::askSet), taken
	/// here on the audio thread, with its entry of Undo.
	void takeModAsk() {
		takeLiveAsk();
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		keepModSlot(slot);
		mod.applyAsk(slot, index, modTable());
	}
	bool impactOut() const { return impactLeft > 0; }

	void publish(float inL, float inR, float outL, float outR) {
		int i = shown.ringPos.load(std::memory_order_relaxed);
		shown.preL[i].store(inL, std::memory_order_relaxed);
		shown.preR[i].store(inR, std::memory_order_relaxed);
		shown.postL[i].store(outL, std::memory_order_relaxed);
		shown.postR[i].store(outR, std::memory_order_relaxed);
		shown.ringPos.store((i + 1) % Shown::kRing, std::memory_order_relaxed);
	}
	/// At the redraw: what the panel shows.
	void publishState() {
		uint64_t act = 0, held = 0;
		for (int e = 0; e < kEffects; e++) {
			if (chain.amount[e] > 0.f || chain.running[e])
				act |= uint64_t(1) << e;
			if (pad[e].held)
				held |= uint64_t(1) << e;
		}
		shown.active.store(act, std::memory_order_relaxed);
		shown.held.store(held, std::memory_order_relaxed);
		uint64_t vars = 0;  // (v4 balayage)
		for (int i = 0; i < kVarFx; i++)
			if (variantOn[kVarEffects[i]] >= 0)
				vars |= static_cast<uint64_t>(variantOn[kVarEffects[i]] + 1) << (4 * i);
		shown.variants.store(vars, std::memory_order_relaxed);
		shown.latched.store(latchedMask(), std::memory_order_relaxed);
		shown.scenesUsed.store(usedScenes(), std::memory_order_relaxed);
		shown.sceneNow.store(sceneNow, std::memory_order_relaxed);
		shown.sceneNext.store(xfOn ? xfB : sceneNext, std::memory_order_relaxed);
		shown.energy.store(anyHeld() ? holdEnergy : tensionNow(), std::memory_order_relaxed);
		shown.order.store(static_cast<int>(std::lround(g(G_ORDER))), std::memory_order_relaxed);
		shown.mode.store(view(), std::memory_order_relaxed);
		shown.slotPlaying.store(playSlot, std::memory_order_relaxed);
		shown.slotRecording.store(recOn || recArmed ? recSlot : -1, std::memory_order_relaxed);
		shown.famOn.store(famMask(), std::memory_order_relaxed);
		shown.solo.store(solo, std::memory_order_relaxed);
		shown.xfade.store(xfOn ? xfPos : -1.f, std::memory_order_relaxed);
		mod.publish();
		liveSet.publish();
		if (tKind) {
			shown.kind.store(tKind, std::memory_order_relaxed);
			shown.progress.store(tProg, std::memory_order_relaxed);
			shown.barsLeft.store(ticksLeft() / barT(), std::memory_order_relaxed);
		}
		else {
			shown.kind.store(0, std::memory_order_relaxed);
			float p = chain.riserShown;
			shown.progress.store(p, std::memory_order_relaxed);
			shown.barsLeft.store(riserBarsLeft(), std::memory_order_relaxed);
		}
	}
	float riserBarsLeft() const {
		float left = 0.f;
		for (int e = E_NOISEUP; e <= E_REVCYM; e++) {
			const RiserVoice& v = chain.voice[e - E_NOISEUP];
			if (v.on && !v.external && isRiser(e) && e != E_DOWNLIFT)
				left = std::max(left, static_cast<float>((v.land - clk.pos) / barT()));
		}
		return left;
	}

	// --- the Push view ------------------------------------------------------------------------
	/// What the chain does now, in its order: "LP>RPT 1/8>REVERB".
	void chainText(char* buf, size_t size) const {
		buf[0] = 0;
		int order = Chain::clampi(static_cast<int>(std::lround(g(G_ORDER))), 0, kOrders - 1);
		size_t used = 0;
		for (int s = 0; s < kFamilies; s++) {
			int f = kOrder[order][s];
			for (int e = f * kPerFamily; e < (f + 1) * kPerFamily; e++) {
				if (chain.amount[e] <= 0.f && !(familyOf(e) == F_RISER && chain.riserOn(e)))
					continue;
				int n = std::snprintf(buf + used, size - used, "%s%s", used ? ">" : "", kFx[e].name);
				if (n < 0 || used + static_cast<size_t>(n) >= size)
					return;
				used += static_cast<size_t>(n);
			}
		}
	}
	/// The look of cell `cell` of the slot edited (core::stepColor).
	push::PadState cellPad(int cell, int playCell) const {
		const Slot& s = slot[selected];
		core::StepLook l;
		l.inLength = !s.used() || cell < slotCells(s);
		float lv = knobView >= 0 ? knobCellLevel(s, knobView, cell) : cellLevel(s, lane, cell);
		l.note = lv > 0.f;
		l.vel = static_cast<int>(std::lround(lv * 127.f));
		l.playhead = cell == playCell || cell == heldCell;
		l.beat = core::meter::current().isBeat(static_cast<int64_t>(cell) * kCellTicks + core::meter::current().origin);  // a beat of the rack's meter (4/4: every other eighth)
		return core::stepColor(l, knobView >= 0 ? push::PushColor::Green : laneHue());
	}
	void renderClipPads(core::Canvas& cv) const {
		using push::PushColor;
		const Slot& sl = slot[selected];
		int playCell = replaying() && playSlot == selected ? static_cast<int>((playStretch ? stretchAt : tick - playStart) / kCellTicks) : -1;
		for (int i = 0; i < core::kStepsPerPage; i++) {
			int cell = clipPage * core::kStepsPerPage + i;
			push::PadState ps = cellPad(cell, playCell);
			cv.setPad(core::stepRow(cell), core::stepCol(cell), ps.color, ps.anim, ps.color2);
		}
		// Row 4: the families (pads 1-6) and ENERGY (7); row 3: the effects of the family.
		auto moves = [&](int from, int to) {
			for (int n = 0; n < sl.count; n++)
				if (sl.ev[n].lane >= from && sl.ev[n].lane < to && sl.ev[n].value > 0)
					return true;
			return false;
		};
		int laneFam = lane < kEffects ? familyOf(lane) : -1;
		for (int f = 0; f < kFamilies; f++) {
			bool has = sl.used() && moves(f * kPerFamily, (f + 1) * kPerFamily);
			cv.setPad(3, f, f == laneFam ? push::light(kHue[f]) : has ? kHue[f] : push::dark(kHue[f]));
		}
		bool energyMoves = sl.used() && moves(kEnergyLane, kEnergyLane + 1);
		cv.setPad(3, 6, lane == kEnergyLane ? PushColor::White : energyMoves ? PushColor::Grey : kSlate);
		// Pad 8 (2026-11-03): the machines' knobs the slot carries; row 3 their lanes.
		bool knobs = sl.used() && sl.knobs.any();
		cv.setPad(3, 7, knobView >= 0 ? PushColor::GreenLight : knobs ? PushColor::Green : PushColor::Off);
		if (knobView >= 0) {
			if (laneFam >= 0)
				cv.setPad(3, laneFam, kHue[laneFam]);
			for (int col = 0; col < kKnobLanes; col++) {
				bool on = sl.knobs.lane[col].on();
				cv.setPad(2, col, col == knobView ? (on ? PushColor::GreenLight : PushColor::White) : on ? PushColor::Green : PushColor::Off);
			}
			return;
		}
		for (int col = 0; col < push::kPadCols; col++) {
			if (laneFam < 0) {
				cv.setPad(2, col, PushColor::Off);
				continue;
			}
			int e = laneFam * kPerFamily + col;
			bool has = sl.used() && moves(e, e + 1);
			cv.setPad(2, col, e == lane ? push::light(kHue[laneFam]) : has ? kHue[laneFam] : push::dark(kHue[laneFam]));
		}
	}
	void renderSlotPads(core::Canvas& cv, bool clip) const {
		using push::PushColor;
		using push::PadAnim;
		for (int s = 0; s < kSlots; s++) {
			int row = 1 - s / 8, col = s % 8;
			const Slot& sl = slot[s];
			bool rec = recSlot == s && (recOn || recArmed);
			if (rec)
				cv.setPad(row, col, PushColor::Red, recOn ? PadAnim::PulseBeat : PadAnim::BlinkQuarter, push::dark(PushColor::Red));
			else if (playSlot == s)
				cv.setPad(row, col, PushColor::White, playArmed ? PadAnim::BlinkQuarter : PadAnim::PulseBeat, kSlotHue);
			else if (clip && s == selected)
				cv.setPad(row, col, sl.used() ? PushColor::White : kSlate);
			else
				cv.setPad(row, col, sl.used() ? kSlotHue : PushColor::Off);
		}
	}
	void renderTrackPads(core::Canvas& cv) const {
		using push::PushColor;
		for (int col = 0; col < push::kPadCols; col++) {
			PushColor hue = col < kFamilies ? kHue[col] : (col == 6 ? PushColor::Green : PushColor::White);
			float lv = col < kFamilies ? g(G_LEVEL + col) : (col == 6 ? g(G_TRANS_AMT) : g(G_ENERGY));
			int lit = static_cast<int>(std::lround(lv * 6.f));
			bool heard = col < kFamilies ? familyHeard(col) : (col == 6 ? on(G_TRANS) : true);
			for (int row = 2; row < push::kPadRows; row++)
				cv.setPad(row, col, row - 1 <= lit && lit > 0 ? (heard ? hue : push::dark(hue)) : PushColor::Off);
			if (col < kFamilies) {
				cv.setPad(0, col, famOn[col] ? push::dim(hue) : PushColor::Red);
				cv.setPad(1, col, (solo >> col) & 1u ? PushColor::Yellow : push::dark(hue));
			}
			else if (col == 6) {
				cv.setPad(0, col, on(G_TRANS) ? push::dim(hue) : PushColor::Red);
				cv.setPad(1, col, PushColor::Off);
			}
			else {
				cv.setPad(0, col, PushColor::Off);
				cv.setPad(1, col, PushColor::Off);
			}
		}
	}
	void renderNotePads(core::Canvas& cv) const {
		using push::PushColor;
		using push::PadAnim;
		// (2026-11-04) Rows 1-2: the favourites, each lit as its twin above.
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				int e = noteFx(row, col);
				int fam = familyOf(e);
				PushColor hue = kHue[fam];
				const Pad& p = pad[e];
				if (!familyHeard(fam))
					cv.setPad(row, col, PushColor::Off);
				else if (p.held || p.cvHeld)
					cv.setPad(row, col, push::light(hue));
				else if (p.latched)
					cv.setPad(row, col, hue, PadAnim::PulseBeat, push::dark(hue));
				else if (chain.amount[e] > 0.f || (familyOf(e) == F_RISER && chain.riserOn(e)))
					cv.setPad(row, col, hue);  // played by a transition or a recording
				else if (p.waiting)
					cv.setPad(row, col, push::dim(hue), PadAnim::BlinkQuarter, PushColor::Off);
				else
					cv.setPad(row, col, push::dim(hue));
			}
	}
	void render(core::Canvas& cv, const Context& c) const {
		using push::Led;
		using push::ButtonColor;
		using push::PushColor;
		// (2026-11-03) Core's deck on ORAGE's page: an effect pad held in Note
		// takes encoders 1-4 back (core/LiveLanes.hpp).
		if (lanes) {
			lanes->fxHeld.store(view() == MODE_NOTE && anyHeld(), std::memory_order_relaxed);
			// (2026-11-18, fix4) A page of its own (Device, Clip, Track): the encoders are ORAGE's.
			lanes->ownPage.store(ownEncoders(), std::memory_order_relaxed);
		}
		const bool beatLit = (clk.tick % kPPQN) < kPPQN / 2;
		// Pads: those of the mode (Device does not change them), the editor on "+".
		switch (view()) {
			case MODE_TRACK: renderTrackPads(cv); break;
			case MODE_CLIP:
				renderClipPads(cv);
				renderSlotPads(cv, true);
				break;
			default:
				if (xyActive())
					renderXyPads(cv);  // (2026-11-05) wave 3: the XY pad
				else
					renderNotePads(cv);  // (2026-11-04) no slots in Note: the favourites
				break;
		}
		if (cvPage())
			mod.drawPads(cv, devPage == DP_CVOUT, kHue[0]);
		// Row above the pads, and line 4 of the display that names it.
		if (slotMapRow()) {
			// A transition pad held: its Session transition (2026-11-03).
			static const char* const kMapNames[push::kRowButtons] = {"BUILD", "CUT", "BRKDWN", "FADE", "", "", "", ""};
			int k = kindOf(slotHeldNow());
			for (int i = 0; i < push::kRowButtons; i++)
				cv.setLower(i, i < 4 ? (k == i + 1 ? ButtonColor::Green : ButtonColor::Amber) : ButtonColor::Off,
				            i < 4 ? (k == i + 1 ? Led::Full : Led::Dim) : Led::Off);
			core::rowLine(cv, kMapNames);
		}
		else if (paged() || view() == MODE_CLIP) {
			// The tabs; in Clip with no page up too (2026-11-04: none shown, all dim).
			core::drawTabs(cv, tabs(), paged() ? flatOf(devPage) : 0, ButtonColor::Amber);
			core::tabsLine(cv, tabs(), paged() ? flatOf(devPage) : 0);
		}
		else {
			cv.setLower(L_UNLATCH, latchedMask() ? ButtonColor::Yellow : ButtonColor::Off, latchedMask() ? Led::Full : Led::Off);
			cv.setLower(L_TAILS, ButtonColor::Amber, Led::Dim);
			// (2026-11-05) The switches: lit = on (dim = off, it acts); 5 dark.
			cv.setLower(L_QUANT, ButtonColor::Green, on(G_QUANT) ? Led::Full : Led::Dim);
			cv.setLower(L_TRANS, ButtonColor::Green, on(G_TRANS) ? Led::Full : Led::Dim);
			// (2026-11-12, final) RETURN: lit when it has something to return,
			// blinking while it waits for the downbeat, dark = nothing up.
			cv.setLower(L_RETURN, returnWaiting() || returnHas() ? ButtonColor::Yellow : ButtonColor::Off,
			            returnWaiting() ? Led::Blink : returnHas() ? Led::Full : Led::Off);
			cv.setLower(L_BYPASS, ButtonColor::Red, on(G_BYPASS) ? Led::Full : Led::Dim);
			cv.setLower(L_HOLD, ButtonColor::Yellow, on(G_HOLD) ? Led::Full : Led::Dim);
			cv.setLower(L_ORDER, ButtonColor::Amber, std::lround(g(G_ORDER)) != 0 ? Led::Full : Led::Dim);
			if (view() == MODE_NOTE && xyActive())
				xyLine(cv);  // (2026-11-05) wave 3: the two axes and their values
			else if (view() == MODE_NOTE)
				padNamesLine(cv);  // (2026-11-04) what is under the fingers (UNLATCH, TAILS: Select names them)
			else
				core::rowLine(cv, kLowerNames);
		}
		if (view() == MODE_CLIP) {  // the pads are the time (Clip, or the tab +COURBES)
			const Slot& sl = slot[selected];
			if (fixedHeld) {  // Fixed Length held: the arrows = LEN - / +
				cv.arrows = true;
				cv.setButton(push::Button::Left, sl.used() && sl.bars > 1 ? Led::Full : Led::Dim);
				cv.setButton(push::Button::Right, sl.used() && sl.bars < 16 ? Led::Full : Led::Dim);
			}
			else
				core::pageArrows(cv, clipPage, core::pagesOf(sl.used() ? slotCells(sl) : core::kStepsPerPage));
		}
		// Scene buttons: the playing one lit, the next one blinking, used dim.
		for (int b = 0; b < push::kSceneButtons; b++) {
			const int s = session::buttonPattern(b);  // (patterns32) the rack's page shown
			if (repeatHeld)
				cv.setScene(b, b == rollRate ? ButtonColor::Green : ButtonColor::Amber, b == rollRate ? Led::Full : Led::Dim);
			else if (xfOn && s == xfB)
				cv.setScene(b, ButtonColor::Yellow, Led::Blink);
			else if (s == sceneNext)
				cv.setScene(b, ButtonColor::Green, Led::Blink);
			else if (s != sceneNow && s == sceneChain.next(sceneNow) && scene[s].used)  // (2026-11-04) where the chain goes
				cv.setScene(b, ButtonColor::Amber, Led::Blink);
			else if (s == sceneNow && scene[s].used)
				cv.setScene(b, ButtonColor::Green, Led::Full);
			else if (scene[s].used)
				cv.setScene(b, ButtonColor::Amber, Led::Dim);
			else
				cv.setScene(b, ButtonColor::Off, Led::Off);
		}
		machine::drawHeld(cv, push::Button::Shift, c.shift);
		machine::drawHeld(cv, push::Button::Repeat, repeatHeld);
		machine::drawHeld(cv, push::Button::Accent, accentHeld);  // (2026-11-05) held = everything at 100 %
		cv.setButton(push::Button::Clip, mode == MODE_CLIP ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Track, mode == MODE_TRACK ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Record, recOn ? (beatLit ? Led::Full : Led::Dim) : recArmed ? Led::Blink : Led::Dim);
		cv.setButton(push::Button::Delete, deleteHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::Duplicate, duplicateHeld ? Led::Full : Led::Dim);
		cv.setButton(push::Button::New, Led::Dim);  // (ultime v2) MUTATE of the effect held
		cv.setButton(push::Button::Undo, undo.canUndo() || undo.canRedo() ? Led::Dim : Led::Off);
		// (2026-11-05) wave 3: Double = the XY pad, in Note (lit = on; dark elsewhere).
		cv.setButton(push::Button::Double, !paged() && view() == MODE_NOTE ? (xyOn ? Led::Full : Led::Dim) : Led::Off);
		renderDisplay(cv);
		if (muteHeld || soloHeld)
			drawWho(cv);  // (lot 9)
		else if (c.shift && !guide.encoderBusy() && shiftMapShown())
			drawShiftMap(cv);
		guide.apply(cv, c.shift, [&](core::Legend& l, bool shiftLayer) { legend(l, shiftLayer); });
		// (02/12) Shift + New held: the arrows taken (Core forwards them only then; before, Shift +
		// an arrow went to Core's deck) and the names of the page of transitions over row 1
		if (shotArmed && c.shift)
			core::showStylePage(cv, stylePager, styles::TS_COUNT, [](int st) { return styles::kStyleNames[st]; });
	}
	// --- (2026-11-04) the names of the pads ------------------------------------------------------
	/// Line 4 in Note: the eight effects of the row touched last, over their
	/// columns ("LP  HP  KILL LO  RPT 1/8 ..." on the favourites at first).
	void padNamesLine(core::Canvas& cv) const {
		for (int col = 0; col < push::kPadCols; col++)
			cv.setBottomColumn(col, noteName(noteRow, col));  // (v4 balayage) a variant by its name
	}
	/// (2026-11-05) wave 3: the XY pad on the pads, in the colour of the effect's
	/// family: the column of X and the row of Y lit (where the finger is, or where
	/// the controls are), the finger white; RATE: the four divisions two columns
	/// each, every other one a shade brighter.
	void renderXyPads(core::Canvas& cv) const {
		using push::PushColor;
		int b = xy.fx >= 0 ? xy.base : focusA();
		int ax = xyAxis[b][0], ay = xyAxis[b][1];
		PushColor hue = kHue[familyOf(b)];
		int cx = -1, cy = -1;
		if (xy.fx >= 0) {
			cx = ax == XA_NONE ? -1 : xy.col;
			cy = ay == XA_NONE ? -1 : xy.row;
		}
		else {
			auto at = [&](int a) {
				if (a == XA_RATE)
					return 2 * (b - E_RPT4);
				int id = xyParam(b, a);
				return id >= 0 ? xyCellOf(id, knob[id]) : -1;
			};
			cx = at(ax);
			cy = at(ay);
		}
		for (int row = 0; row < push::kPadRows; row++)
			for (int col = 0; col < push::kPadCols; col++) {
				bool zone = (ax == XA_RATE && (col / 2) % 2 == 1) || (ay == XA_RATE && (row / 2) % 2 == 1);
				PushColor c = zone ? push::dim(hue) : push::dark(hue);
				if (col == cx || row == cy)
					c = hue;
				if (col == cx && row == cy)
					c = xy.fx >= 0 ? PushColor::White : push::light(hue);
				cv.setPad(row, col, c);
			}
	}
	/// (2026-11-05) wave 3: line 4 on the XY pad: the effect, its two axes and
	/// their values (where the finger is, or where the controls are), what to do.
	void xyLine(core::Canvas& cv) const {
		int b = xy.fx >= 0 ? xy.base : focusA();
		int e = xy.fx >= 0 ? xy.fx : b;
		char v[2][16];
		for (int k = 0; k < 2; k++) {
			int a = xyAxis[b][k], id = xyParam(e, a);
			v[k][0] = 0;
			if (a == XA_RATE)
				std::snprintf(v[k], sizeof(v[k]), "%s", kFx[e].name + 4);  // "RPT 1/16" -> "1/16"
			else if (id >= 0) {
				float shown[P_ALL];
				std::memcpy(shown, knob, sizeof(shown));
				if (xy.fx >= 0 && xy.param[k] == id)
					shown[id] = xy.target[k];
				paramValueIn(shown, id, v[k], sizeof(v[k]));
			}
		}
		char line[push::kDisplayWidth + 8];
		std::snprintf(line, sizeof(line), "XY %-8s X %s %-7s Y %s %-7s %s", kFx[e].name, xyAxisName(e, xyAxis[b][0]), v[0],
		              xyAxisName(e, xyAxis[b][1]), v[1],
		              xy.fx >= 0 ? (xy.kept ? "KEPT" : "Shift=KEEP") : selectHeld ? "enc1-2=axes 3=fx" : "Select+enc 3=fx");  // (lot2012 orage2) enc 3 = the effect
		line[push::kDisplayWidth] = 0;
		cv.setBottom(line);
	}
	/// Shift held in Note (nothing else going on): the map of the pads in the
	/// place of the legend of the scenes.
	bool shiftMapShown() const {
		return !paged() && view() == MODE_NOTE && !xfTouch && !xfOn && !repeatHeld && mod.learning < 0 && liveSet.learning < 0 && !xyActive();
	}
	void drawShiftMap(core::Canvas& cv) const {
		for (int line = 0; line < 3; line++) {
			cv.setLine(line, "");
			for (int i = 0; i < push::kEncoders; i++)
				cv.setColumn(line, i, kShiftMap[line][i]);
		}
		char bottom[push::kDisplayWidth + 1];
		std::memset(bottom, ' ', sizeof(bottom));
		bottom[push::kDisplayWidth] = 0;
		for (int b = 0; b < 4; b++) {
			const char* t = kShiftMapBottom[b];
			size_t n = std::min(std::strlen(t), static_cast<size_t>(push::kDisplayBlockWidth - 1));
			std::memcpy(bottom + b * push::kDisplayBlockWidth, t, n);
		}
		cv.setBottom(bottom);
	}
	/// The first line, the same on every machine (core::header): "ORAGE  LP  NOTE  S2 INS".
	void header(core::Canvas& cv) const {
		char edited[16], where[32], badges[40];
		if (view() == MODE_CLIP)
			std::snprintf(edited, sizeof(edited), "T%d:%s", selected + 1, laneName());
		else if (view() == MODE_TRACK && !paged())
			std::snprintf(edited, sizeof(edited), "FAMILIES");
		else
			std::snprintf(edited, sizeof(edited), "%s", kFx[focusA()].name);
		if (cvPage())
			std::snprintf(where, sizeof(where), "MOD:%s", devPage == DP_CVIN ? "CV IN" : "CV OUT");
		else if (devPage == DP_PASCLIP) {  // (v10) "+TRANSIT 2/7 CLIP" as its neighbours (was "TRANSIT:CLIP")
			char t[16];
			tabs().title(flatOf(devPage), t, sizeof(t));
			std::snprintf(where, sizeof(where), "%s %s", t, core::kClipPageName);
		}
		else if (devPage == DP_PASCHAIN)
			std::snprintf(where, sizeof(where), "MACHINE:CHAIN");
		else if (paged()) {
			char t[16];  // (2026-11-05) the family the page shows: "FX 2/4 SPACE"
			tabs().title(flatOf(devPage), t, sizeof(t));
			const char* fam = pageFamily(devPage);
			if (fam[0] && std::strncmp(t, fam, std::strlen(fam)) == 0)
				fam = "";  // (corr surface) the tab says it already: "SPACE 2/5", not "SPACE 2/5 SPACE"
			std::snprintf(where, sizeof(where), "%s%s%s", t, fam[0] ? " " : "", fam);
		}
		else if (view() == MODE_CLIP)
			std::snprintf(where, sizeof(where), "CLIP P%d", clipPage + 1);
		else if (view() == MODE_TRACK)
			std::snprintf(where, sizeof(where), "TRACK");
		else  // (2026-11-04) the row under the fingers: "NOTE:FILTER", "NOTE:FAVS"
			std::snprintf(where, sizeof(where), "NOTE:%s", xyActive() ? "XY" : noteRowName(noteRow));  // (2026-11-05) wave 3
		char sc[12] = "";
		if (sceneNext >= 0)
			std::snprintf(sc, sizeof(sc), "%s>%s", session::sceneTag(sceneNow), session::sceneTag(sceneNext));
		else if (sceneNow >= 0)
			std::snprintf(sc, sizeof(sc), "%s", session::sceneTag(sceneNow));
		std::snprintf(badges, sizeof(badges), "%s%s%s%s%s%s", sc, on(G_BYPASS) ? " BYPASS" : "", insert ? " INS" : "", on(G_HOLD) ? " LATCH" : "",
		              sendOn() ? " SEND" : "", recOn || recArmed ? " REC" : "");
		core::modBadge(mod, badges, sizeof(badges));  // a cabled MOD jack has a target
		core::header(cv, "ORAGE", edited, where, badges[0] == ' ' ? badges + 1 : badges);
	}
	void renderDisplay(core::Canvas& cv) const {
		char buf[48];
		header(cv);
		// Block 3: what the chain does, the slot, or the crossfader.
		if (xfOn) {
			char bar[9];
			int n = static_cast<int>(std::lround(xfPos * 8.f));
			for (int i = 0; i < 8; i++)
				bar[i] = i < n ? '#' : '.';
			bar[8] = 0;
			std::snprintf(buf, sizeof(buf), "XF %s>%s %s", session::sceneTag(sceneNow), session::sceneTag(xfB), bar);
		}
		else if (view() == MODE_CLIP) {
			const Slot& sl = slot[selected];
			if (sl.used() && knobView >= 0)
				std::snprintf(buf, sizeof(buf), "KNOB %s %s", knobLaneName(knobView), sl.knobs.keep ? "KEEP" : "RETURN");
			else if (sl.used())
				std::snprintf(buf, sizeof(buf), "%d bar%s %d mv", sl.bars, sl.bars > 1 ? "s" : "", sl.count);
			else
				std::snprintf(buf, sizeof(buf), "T%d empty", selected + 1);
		}
		else if (view() == MODE_TRACK && !paged())
			std::snprintf(buf, sizeof(buf), "%s%s", kOrderShort[Chain::clampi(static_cast<int>(std::lround(g(G_ORDER))), 0, 2)],
			              solo ? " SOLO" : "");
		else if (view() == MODE_NOTE && anyHeld() && focusB() < 0)
			doseGauge(focusA(), buf, sizeof(buf));  // (2026-11-05) one pad held: how deep it plays
		else
			chainText(buf, sizeof(buf));
		cv.setBlock(0, 2, buf);
		statusRight(buf, sizeof(buf));
		if (devPage == DP_PASCHAIN) {
			char t[32];  // (2026-11-04) PAS 10/10 CHAIN: what follows the scene that plays
			sceneChain.text(chainScene(), true, t, sizeof(t));
			std::snprintf(buf, sizeof(buf), std::strlen(t) <= 11 ? "CHAIN %s" : "%s", t);  // (corr surface) 17 characters: the link alone when "CHAIN" does not fit
		}
		cv.setBlock(0, 3, buf);
		// (2026-11-12, final) Why ORAGE is silent, and what to do: nothing comes
		// in (the master insert off, taken, or no Push Core), or SEND set while it
		// is the master insert (ignored there: it would silence the set).
		char why[48];
		if (inputWhy(why, sizeof(why)) && !xfOn) {
			cv.setBlock(0, 2, why);
			cv.setBlock(0, 3, std::strlen(why) > static_cast<size_t>(push::kDisplayBlockWidth) ? why + push::kDisplayBlockWidth : "");
		}
		// (2026-11-05) A scene button held: encoders 1-2 = Next and Bars of its chain.
		int held = sceneHeldNow();
		if (held >= 0 && samples - sceneDown[held] >= 0.15 * sr && !xfTouch && !repeatHeld && !cvPage()) {
			char t[32];
			sceneChain.text(held, true, t, sizeof(t));
			std::snprintf(buf, sizeof(buf), "%s HELD", session::sceneTag(held));
			cv.setBlock(0, 2, buf);
			std::snprintf(buf, sizeof(buf), "%s", t);
			cv.setBlock(0, 3, buf);
			cv.setLine(1, "");
			cv.setLine(2, "");
			cv.setColumn(1, 0, "Next");
			cv.setColumn(1, 1, "Bars");
			int nx = sceneChain.next(held);
			if (nx >= 0)
				std::snprintf(buf, sizeof(buf), "%s", session::sceneTag(nx));
			else
				std::snprintf(buf, sizeof(buf), "none");
			cv.setColumn(2, 0, buf);
			std::snprintf(buf, sizeof(buf), "%d", sceneChain.times(held));
			cv.setColumn(2, 1, buf);
			bool empty = holdStores(held);  // (2026-12-01) not used, but chained: no store
			cv.setColumn(1, 3, scene[held].used ? "tap=on" : empty ? "hold=" : "empty,");
			cv.setColumn(2, 3, scene[held].used ? "the bar" : empty ? "store" : "chained");
			return;
		}
		// A LEARN pad tapped: said until a control is turned (or the pad again).
		if (mod.learning >= 0) {
			char t[40];
			mod.learnText(t, sizeof(t));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, std::strlen(t) > static_cast<size_t>(push::kDisplayBlockWidth) ? t + push::kDisplayBlockWidth : "");
		}
		core::liveLearnLine(liveSet, cv);  // a LIVE encoder learning: the same
		// Lines 2-3: the eight encoders.
		char v[16];
		if (devPage == DP_CVIN) {
			mod.drawInPage(cv, modTable());
			return;
		}
		if (devPage == DP_CVOUT) {
			mod.drawOutPage(cv, modTable());
			return;
		}
		if (paged()) {
			for (int i = 0; i < push::kEncoders; i++) {
				int x = extraOf(devPage, i);
				if (x >= 0) {
					char nb[24];
					if (x >= X_SC0 && x <= X_SC7) {  // (corr2 surface, S7) bus C by its real word ("GRAIN 1", was "SendC 1")
						char bw[8];
						core::words::busShort(2, 5, bw, sizeof(bw));
						std::snprintf(nb, sizeof(nb), "%s %d", bw, x - X_SC0 + 1);
						cv.setColumn(1, i, nb);
					}
					else
						cv.setColumn(1, i, cellName(kExtraNames[x], nb, sizeof(nb)));  // (v10)
					extraText(x, v, sizeof(v));
					cv.setColumn(2, i, v);
					continue;
				}
				int id = pageParam(devPage, i);
				int slotRef = kPageSlots[devPage].s[i];
				char nb[24];
				cv.setColumn(1, i, cellName(slotRef >= kSel && slotRef < kSelLfo ? shortName(id) : paramName(id), nb, sizeof(nb)));  // (2026-11-05) SOURCE: the header names the effect; (v10) 7 at most
				valueShown(id, v, sizeof(v));
				cv.setColumn(2, i, v);
			}
			return;
		}
		if (view() == MODE_CLIP) {
			const Slot& sl = slot[selected];
			if (heldCell >= 0) {
				// A pad held: the attributes of every machine; VEL = its level.
				core::StepAttrs a;
				a.vel = static_cast<int>(std::lround(cellLevel(sl, lane, heldCell) * 127.f));
				core::StepLimits lim;
				lim.has = 1u << core::SA_VEL;
				core::drawAttrs(cv, a, lim, "--", nullptr);
				return;
			}
			for (int i = 0; i < push::kEncoders; i++) {
				int cell = encoderCell(i);
				std::snprintf(v, sizeof(v), "%d.%d", cell / 8 + 1, cell % 8 + 1);
				cv.setColumn(1, i, v);
				if (sl.used() && cell >= slotCells(sl))
					std::snprintf(v, sizeof(v), "--");
				else if (knobView >= 0)
					std::snprintf(v, sizeof(v), "%+d", sl.knobs.posAt(knobView, cell * kCellTicks));
				else
					std::snprintf(v, sizeof(v), "%d%%", static_cast<int>(std::lround(cellLevel(sl, lane, cell) * 100.f)));
				cv.setColumn(2, i, v);
			}
			return;
		}
		for (int i = 0; i < push::kEncoders; i++) {
			if (livePage()) {
				char name[24];
				liveColumn(i, name, sizeof(name), v, sizeof(v));
				cv.setColumn(1, i, name);
				cv.setColumn(2, i, v);
				continue;
			}
			int id = encoderParam(i);
			char nb[24];
			cv.setColumn(1, i, cellName(paramName(id), nb, sizeof(nb)));  // (v10) 7 at most
			valueShown(id, v, sizeof(v));
			if (mode == MODE_TRACK && i < kFamilies && !familyHeard(i))
				std::snprintf(v, sizeof(v), "%s", famOn[i] ? "solo'd" : "off");
			cv.setColumn(2, i, v);
		}
	}
	/// (2026-11-12, final) Why ORAGE plays nothing or less than asked, in two
	/// blocks of line 1 (what, then what to do); false = all is well.
	bool inputWhy(char* buf, size_t size) const {
		const char* a = nullptr;
		const char* b = nullptr;
		switch (feed) {
			case FEED_OFF: a = "NO INPUT: cable"; b = "IN or menu INSERT"; break;
			case FEED_TAKEN: a = "NO INPUT: other"; b = "ORAGE has INSERT"; break;
			case FEED_BUS_TAKEN: a = "NO INPUT: send"; b = "bus: other ORAGE"; break;
			case FEED_NO_CORE: a = "NO INPUT: no"; b = "Push Core master"; break;
			default: break;
		}
		if (!a && insert && on(G_SEND) && !tKind) {
			char t[40];
			chainText(t, sizeof(t));
			if (!t[0]) {
				a = "SEND ignored:";
				b = "ORAGE is INSERT";
			}
		}
		if (!a)
			return false;
		std::snprintf(buf, size, "%-*s%s", push::kDisplayBlockWidth, a, b);
		return true;
	}
	/// The right block of the first line: the transition and its countdown,
	/// a recording, or the energy. (2026-11-12, final) TENSION up is never
	/// hidden: after the countdown when there is one ("BUILD 2.5 TEN40%").
	void statusRight(char* buf, size_t size) const {
		statusMain(buf, size);
		float en = tensionNow();
		if (en > 0.f && std::strncmp(buf, "TEN", 3) != 0) {
			size_t n = std::strlen(buf);
			int pc = std::max(1, static_cast<int>(std::lround(100.f * en)));
			std::snprintf(buf + n, size > n ? size - n : 0, " TEN%d%%", pc);
			if (std::strlen(buf) > static_cast<size_t>(push::kDisplayBlockWidth))  // the block is 17: shorter
				std::snprintf(buf + n, size > n ? size - n : 0, " T%d%%", pc);
		}
	}
	void statusMain(char* buf, size_t size) const {
		if (tKind && playStretch && playSlot >= 0) {
			std::snprintf(buf, size, "%s>T%d %.1f", kKindNames[tKind], playSlot + 1, static_cast<double>(ticksLeft() / barT()));
			return;
		}
		if (tKind) {
			std::snprintf(buf, size, "%s %.1f", kKindNames[tKind], static_cast<double>(ticksLeft() / barT()));
			return;
		}
		if (recOn) {
			std::snprintf(buf, size, "REC T%d %.1f", recSlot + 1, static_cast<double>((recBars * barT() - (tick - recStart)) / float(barT())));
			return;
		}
		if (replaying()) {
			std::snprintf(buf, size, "T%d %.1f", playSlot + 1,
			              static_cast<double>((slot[playSlot].bars * barT() - (tick - playStart)) / float(barT())));
			return;
		}
		// (2026-11-05) A riser running to its downbeat: "NOISE UP 2/4".
		int re = -1;
		float left = 0.f;
		for (int e = E_NOISEUP; e <= E_REVCYM; e++) {
			const RiserVoice& v = chain.voice[e - E_NOISEUP];
			if (v.on && !v.external && isRiser(e) && static_cast<float>((v.land - clk.pos) / barT()) > left) {
				left = static_cast<float>((v.land - clk.pos) / barT());
				re = e;
			}
		}
		if (re >= 0) {
			const RiserVoice& v = chain.voice[re - E_NOISEUP];
			int total = std::max(1, static_cast<int>(std::ceil((v.land - v.start) / barT() - 1e-6)));
			int now = Chain::clampi(static_cast<int>(std::floor((clk.pos - v.start) / barT())) + 1, 1, total);
			std::snprintf(buf, size, "%s %d/%d", kFx[re].name, now, total);
			return;
		}
		// TENSION: the strip with nothing held (the macro), as it plays.
		float en = tensionNow();
		// (corr2 surface, S18 / B12) TENSION in a word (was the code "TEN"): its bar of 8 at 0,
		// of 5 with the percentage ("TENSION 40% ##...", 17 characters, the block)
		const int pc = std::max(1, static_cast<int>(std::lround(100.f * en)));
		const int cells = en > 0.f ? (pc >= 100 ? 4 : 5) : 8;
		int bars = static_cast<int>(std::lround(en * static_cast<float>(cells)));
		char bar[9];
		for (int i = 0; i < cells; i++)
			bar[i] = i < bars ? '#' : '.';
		bar[cells] = 0;
		if (en > 0.f)
			std::snprintf(buf, size, "TENSION %d%% %s", pc, bar);
		else
			std::snprintf(buf, size, "TENSION %s", bar);
	}
	/// (2026-11-12, final) TENSION as it plays: the strip's, the rack's (RACK
	/// NRG) and the ENERGY input.
	float tensionNow() const { return clampf(g(G_ENERGY) + rackMacro() + cvEnergy, 0.f, 1.f); }
	/// (2026-11-17, fix) What the rack's ENERGY adds to the TENSION: all of it
	/// (ALL), half of it with DEPTH (was nothing: with nothing held the strip of
	/// Session left a new ORAGE as it was).
	float rackMacro() const { return on(G_RACK_NRG) ? kRackDepthMacro * energyOffset : energyOffset; }
	static constexpr float kRackDepthMacro = 0.5f;
	/// (2026-11-05) The dose of the effect played: "######.. 72%" (a switch, or
	/// Accent: full).
	void doseGauge(int e, char* buf, size_t size) const {
		float d = pad[e].env.gate || pad[e].held ? depthOf(e) : 0.f;
		// (lot2012 orage2) A riser held: the bar it is in ("RISE 2/4 100%"); its
		// first bars are quiet, the count says it runs.
		if (isRiser(e) && e != E_DOWNLIFT && pad[e].held) {
			const RiserVoice& v = chain.voice[e - E_NOISEUP];
			if (v.on && !v.external && !v.siren) {
				int bars = std::max(1, static_cast<int>(std::lround((v.land - v.start) / barT())));
				int now = Chain::clampi(static_cast<int>(std::floor((clk.pos - v.start) / barT())) + 1, 1, bars);
				std::snprintf(buf, size, "RISE %d/%d %d%%", now, bars, static_cast<int>(std::lround(d * 100.f)));
				return;
			}
		}
		int n = static_cast<int>(std::lround(d * 8.f));
		char bar[9];
		for (int i = 0; i < 8; i++)
			bar[i] = i < n ? '#' : '.';
		bar[8] = 0;
		std::snprintf(buf, size, "%s %d%%", bar, static_cast<int>(std::lround(d * 100.f)));
	}
	void legend(core::Legend& l, bool shiftLayer) const {
		if (shiftLayer && shiftMapShown())
			return;  // (2026-11-04) Shift in Note: the map of the pads (drawShiftMap) says it
		for (int b = 0; b < push::kSceneButtons; b++) {
			if (repeatHeld) {
				l.setScene(b, "ROLL", core::kRepeatRateNames[b]);
				continue;
			}
			const int s = session::buttonPattern(b);  // (patterns32) the rack's page shown
			const char* state = s == sceneNow && scene[s].used ? "play" : s == sceneNext ? "next" : scene[s].used ? "used" : "empty";
			if (sceneChain.chained(s))  // (2026-11-04) where it goes: "B1 play>B2"
				l.setSceneF(b, shiftLayer ? "NOW" : "SCENE", "%s %s>%s", session::sceneTag(s), state, session::sceneTag(sceneChain.next(s)));
			else
				l.setSceneF(b, shiftLayer ? "NOW" : "SCENE", "%s %s", session::sceneTag(s), state);
		}
		if (shiftLayer) {
			l.setHint("Shift + pad = latch   Shift + scene = there now");
			l.setHint2("Shift+strip = xfade  Shift+UNLATCH = off on 1  Shift+Undo = redo");
			return;
		}
		if (paged() || view() == MODE_CLIP)  // Clip too (2026-11-04): the tabs
			for (int t = 0; t < core::TAB_COUNT; t++)
				l.setLower(t, t == core::TAB_PLUS ? "+TRANSIT" : core::kTabNames[t], "");
		if (paged()) {
			if (devPage == DP_CVIN)
				l.setHint("%s", core::kModInHint);
			else if (devPage == DP_CVOUT)
				l.setHint("%s", core::kCvOutHint);
			else
				l.setHint("Device = next sub-page   Add Effect = FX   Note = back");
			return;
		}
		if (view() == MODE_CLIP) {
			l.setHint("rows 8-5 time (a row = a bar)  4 family  3 effect  2-1 slots");
			l.setHint2("tap = draw  hold + other pad = line  hold + enc 2 = level");
			return;
		}
		l.setLower(L_UNLATCH, kLowerNames[L_UNLATCH], latchedMask() ? "some" : "none");
		l.setLower(L_TAILS, kLowerNames[L_TAILS], "");
		// (2026-11-05) The switches of the row, as they are.
		l.setLower(L_QUANT, kLowerNames[L_QUANT], on(G_QUANT) ? "on" : "off");
		l.setLower(L_TRANS, kLowerNames[L_TRANS], on(G_TRANS) ? "on" : "off");
		l.setLower(L_RETURN, kLowerNames[L_RETURN], returnWaiting() ? "on the 1" : anyHeld() || (on(G_HOLD) && latchedMask()) ? "pads>1" : knob[G_ENERGY] > 0.f ? "TEN>0" : "");
		l.setLower(L_BYPASS, kLowerNames[L_BYPASS], on(G_BYPASS) ? "on" : "off");
		l.setLower(L_HOLD, kLowerNames[L_HOLD], on(G_HOLD) ? "on" : "off");
		l.setLower(L_ORDER, kLowerNames[L_ORDER], kOrderShort[Chain::clampi(static_cast<int>(std::lround(g(G_ORDER))), 0, kOrders - 1)]);
		if (view() == MODE_TRACK) {
			l.setHint("column = family: row 1 mute, 2 solo, 3-8 level; 7 TRANS, 8 TENSION");
			return;
		}
		l.setHint("hold = on  Shift+pad = latch  pad+Shift = keep  strip = TENSION");
		l.setHint2("rows 1-2 favourites  Accent = all 100%  Clip = transitions");
	}
	void status(char* buf, size_t size) const {
		char chainBuf[40];
		chainText(chainBuf, sizeof(chainBuf));
		char why[48];
		if (unfed() && inputWhy(why, sizeof(why)))  // (2026-11-12, final) nothing comes in: why
			std::snprintf(buf, size, "%s", why);
		else if (on(G_BYPASS))
			std::snprintf(buf, size, "bypass");
		else if (tKind)
			std::snprintf(buf, size, "%s %.1f bars", kKindNames[tKind], static_cast<double>(ticksLeft() / barT()));
		else if (chainBuf[0])
			std::snprintf(buf, size, "%s", chainBuf);
		else
			std::snprintf(buf, size, "%s", insert ? "master insert, clear" : "clear");
	}

	// --- presets (Browse), init, the bank (User) ------------------------------------------------
	/// (2026-11-05) A preset loads its settings (the controls and LFOs of its
	/// effects) and latches nothing: what plays on the master is the scenes'
	/// and the hands' business. `latchIt` (Shift + the preset) = as before:
	/// everything else let go, its effects latched.
	void loadPreset(int n, const Clock& c, bool latchIt = false) {
		if (n < 0 || n >= kPresetCount)
			return;
		const Preset& p = kPresets[n];
		keep("preset %d", n + 1);
		if (latchIt)
			unlatchAll();
		for (int e : p.fx)
			if (e >= 0) {
				for (int k2 = 0; k2 < kFxParams; k2++)
					setKnob(fxParam(e, k2), paramRange(fxParam(e, k2)).def);
				for (int k2 = 0; k2 < kLfoParams; k2++)
					setKnob(lfoParam(e, k2), paramRange(lfoParam(e, k2)).def);
			}
		for (const Tweak& t : p.tweak)
			if (t.param >= 0)
				setKnob(t.param, t.value);
		if (latchIt)
			for (int e : p.fx)
				if (e >= 0) {
					latch(e, c, 100);
					pad[e].byHand = true;
				}
		guide.say(latchIt ? "PRESET %s: latched" : "PRESET %s: set, play it", p.name);
	}
	/// Everything back to the start: controls, scenes, slots, families (Undo takes it back).
	void init() {
		keep("init");
		unlatchAll();
		stopReplay();
		finishRecording(true);
		for (int i = 0; i < P_ALL; i++)
			if (isParam(i))
				setKnob(i, paramRange(i).def);
		for (Scene& sc : scene)
			sc = Scene();
		factoryFavs();
		std::memcpy(xyAxis, kXyDefault, sizeof(xyAxis));  // (2026-11-05) wave 3
		for (Slot& sl : slot) {
			sl.empty();
			sl.knobs.keep = false;
		}
		for (bool& f : famOn)
			f = true;
		solo = 0;
		beside = 0;  // (lot 9) the whole master goes in
		sceneNow = sceneNext = -1;
		sceneChain.clear();  // (2026-11-04) nothing chains
		selected = 0;
		lane = E_LP;
		clipPage = 0;
		guide.say("ORAGE: init (Undo takes it back)");
	}
	/// User pressed (audio thread): the set into userSnap.
	void userCapture() { capture(userSnap); }
	/// A set of the bank (userIn) in place of this one; the routing (SEND,
	/// BYPASS, CEILING) stays. Undo takes it back.
	void userApply() {
		keep("user set loaded");
		float send = knob[G_SEND], bypass = knob[G_BYPASS], ceiling = knob[G_CEILING];
		// (2026-11-05) COLOR and ECHO are the hand's (not in the bank); the
		// favourites come with a set that has them.
		userIn.knob[G_COLOR] = knob[G_COLOR];
		userIn.knob[G_ECHO] = knob[G_ECHO];
		// (2026-11-05, son) The 224's character is the machine's (a set has none).
		// (lot 9) The feel, COMB's tuning, the siren's bend too.
		for (int id = G_LEX_BASS; id < P_ALL; id++)
			userIn.knob[id] = knob[id];
		if (!userInFavs) {
			std::memcpy(userIn.favs, favs, sizeof(favs));
			std::memcpy(userIn.favVar, favVar, sizeof(favVar));  // (v4 balayage)
		}
		std::memcpy(userIn.xyAxis, xyAxis, sizeof(xyAxis));  // (2026-11-05) wave 3: the XY pad's axes are the machine's (not in the bank)
		if (!userInXy)  // (lot2012 orage2) a set of before has no XY Dose: it stays
			userIn.xyFull = xyFull;
		userIn.autoStore = autoStore;  // never in the bank: they stay
		userIn.beside = beside;
		std::memcpy(userIn.sendC, sendC, sizeof(sendC));
		core::ModAssign jacks = mod.a;  // the jacks are the player's cabling: the bank leaves them
		userIn.mod = jacks;
		userIn.live = liveSet.a;  // the LIVE page too
		if (!userInMap) {  // a set of before the TRANS MAP (2026-11-03): the map stays
			std::memcpy(userIn.mapSlot, mapSlot, sizeof(mapSlot));
			std::memcpy(userIn.mapOnly, mapOnly, sizeof(mapOnly));
		}
		applyState(userIn);
		setKnob(G_SEND, send);
		setKnob(G_BYPASS, bypass);
		setKnob(G_CEILING, ceiling);
		guide.say("USER SET loaded (Undo = back)");
	}
};

/// A setting of a Device page that is no param (COURBES, the effect selected)
/// as a cell of the editor: its ref is kExtra + x.
inline bool describeExtra(int x, core::EditCell& c) {
	switch (x) {
		case X_FX: c.t.set("X_FX", "", kExtraNames[x], kExtra + x, 0.f, static_cast<float>(kEffects - 1), true); c.def = E_LP; return true;
		case X_SLOT: c.t.set("X_SLOT", "", kExtraNames[x], kExtra + x, 0.f, static_cast<float>(kSlots - 1), true); c.def = 0.f; return true;
		case X_STRETCH:
			c.t.set("X_STRETCH", "", kExtraNames[x], kExtra + x, 0.f, 16.f, true);
			c.def = 4.f;
			c.turned = true;  // bars: turned, not listed
			return true;
		case X_DEPTH: c.t.set("X_DEPTH", "", kExtraNames[x], kExtra + x, 0.f, 1.5f, false); c.def = 1.f; return true;
		case X_LAND: c.t.set("X_LAND", "", kExtraNames[x], kExtra + x, 0.f, 1.f, true); c.def = 1.f; return true;
		case X_LANE: c.t.set("X_LANE", "", kExtraNames[x], kExtra + x, 0.f, static_cast<float>(kEnergyLane), true); c.def = E_LP; return true;
		// (2026-11-03) The machines' knobs at the landing, the TRANS MAP.
		case X_KNOBS: c.t.set("X_KNOBS", "", kExtraNames[x], kExtra + x, 0.f, 1.f, true); c.def = 0.f; return true;
		case X_PLAYS: c.t.set("X_PLAYS", "", kExtraNames[x], kExtra + x, 0.f, 4.f, true); c.def = 0.f; return true;
		case X_SOUND: c.t.set("X_SOUND", "", kExtraNames[x], kExtra + x, 0.f, 2.f, true); c.def = 0.f; return true;
		// (2026-11-04) PAS 9/9 CLIP: the old row of Clip (CLR LANE, CLEAR: set = done).
		case X_PAGE: c.t.set("X_PAGE", "", kExtraNames[x], kExtra + x, 0.f, 3.f, true); c.def = 0.f; return true;
		case X_LEN:
			c.t.set("X_LEN", "", kExtraNames[x], kExtra + x, 1.f, 16.f, true);
			c.def = 4.f;
			c.turned = true;
			return true;
		case X_PLAY: c.t.set("X_PLAY", "", kExtraNames[x], kExtra + x, 0.f, 1.f, true); c.def = 0.f; return true;
		case X_CLRLANE: c.t.set("X_CLRLANE", "", kExtraNames[x], kExtra + x, 0.f, 1.f, true); c.def = 0.f; return true;
		case X_CLEAR: c.t.set("X_CLEAR", "", kExtraNames[x], kExtra + x, 0.f, 1.f, true); c.def = 0.f; return true;
		// (2026-11-04) PAS 10/10 CHAIN: Next (0 = none), Bars.
		case X_CHNEXT: c.t.set("X_CHNEXT", "", kExtraNames[x], kExtra + x, 0.f, static_cast<float>(kScenes), true); c.def = 0.f; return true;
		case X_CHBARS:
			c.t.set("X_CHBARS", "", kExtraNames[x], kExtra + x, 1.f, static_cast<float>(core::kChainBarsMax), true);
			c.def = 1.f;
			c.turned = true;
			return true;
		// (2026-11-05) wave 3: the axes of the XY pad (-1 none, 0-3 a control, 4 RATE).
		case X_AUTOSTORE:  // (v1 coherence)
			c.t.set("X_AUTOSTORE", "", kExtraNames[x], kExtra + x, 0.f, 1.f, true);
			c.def = 1.f;
			return true;
		case X_XYDOSE:  // (lot1512 liste)
			c.t.set("X_XYDOSE", "", kExtraNames[x], kExtra + x, 0.f, 1.f, true);
			c.def = 1.f;
			return true;
		case X_XYX:
		case X_XYY:
			c.t.set(x == X_XYX ? "X_XYX" : "X_XYY", "", kExtraNames[x], kExtra + x, static_cast<float>(XA_NONE), static_cast<float>(XA_RATE), true);
			c.def = x == X_XYX ? 0.f : 1.f;
			return true;
		default:
			if (x >= X_SC0 && x <= X_SC7) {  // (r2) SEND C
				static const char* const keys[8] = {"X_SC1", "X_SC2", "X_SC3", "X_SC4", "X_SC5", "X_SC6", "X_SC7", "X_SC8"};
				c.t.set(keys[x - X_SC0], "", kExtraNames[x], kExtra + x, 0.f, 1.f, false);
				c.def = 0.f;
				return true;
			}
			return false;
	}
}
/// The cells of the editor: the 31 pages of the eight tabs, from the same
/// description as the jacks (describeControl), named as the Push names them;
/// SOURCE and MOD: the effect selected (`focus`: its controls, its LFO, its
/// family's level, rebuilt when it changes); the routing of the master, no
/// target of the jacks, has its cells too; the settings that are no param;
/// CV IN / CV OUT drawn by Core; LP and HP as filters, the LFO of the effect
/// selected.
inline void editorBuild(core::EditorTable& t, int focus = E_LP) {
	focus = Chain::clampi(focus, 0, kEffects - 1);
	t.build(kTabsExpert, 1, [focus](int page, int enc, int, core::EditCell& c) {  // (r2) + SEND C at the end
		if (page <= DP_NONE || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders)
			return false;
		int s = kPageSlots[page].s[enc];
		if (s < 0)
			return false;
		if (s >= kExtra)
			return describeExtra(s - kExtra, c);
		int id = s >= kSel ? selParam(focus, selSlotOf(s)) : s;
		if (id < 0 || (id < G_ENERGY && !kFx[id / kFxParams].p[id % kFxParams].name))
			return false;  // the effect has nothing there: an empty column, as at the Push
		ParamRange r = paramRange(id);
		if (!describeControl(page, enc, 0, c.t)) {
			if (!modExcluded(id))
				return false;
			// The routing of the master: no target of the jacks, a cell all the same.
			c.t.set(id == G_CEILING ? "CEILING" : id == G_SEND ? "SEND" : id == G_BYPASS ? "BYPASS" : "HOLD", "", "", id, r.min, r.max, paramSwitch(id));
		}
		// The '*' cells turn the param of the effect selected: its range, its kind.
		c.t.min = r.min;
		c.t.max = r.max;
		c.t.stepped = paramSwitch(id);
		c.def = r.def;
		std::snprintf(c.t.name, sizeof(c.t.name), "%s", Surface::paramName(id));
		return true;
	});
	t.setPage(DP_CVIN, core::EP_CVIN, "MOD:CV IN");
	t.setPage(DP_CVOUT, core::EP_CVOUT, "MOD:CV OUT");
	t.addView(core::EV_FILTER, DP_FILTRE, 0, "LP", fxParam(E_LP, 0), fxParam(E_LP, 1));
	t.addView(core::EV_FILTER, DP_FILTRE, 0, "HP", fxParam(E_HP, 0), fxParam(E_HP, 1));
	t.addView(core::EV_LFO, DP_MOD, 0, "LFO", kSelLfo + LFO_RATE, kSelLfo + LFO_SHAPE, kSelLfo + LFO_DEPTH);
	t.linkMods(modTable());
}

}  // namespace pushorage
