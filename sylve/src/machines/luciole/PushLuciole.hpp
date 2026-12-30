#pragma once
// Push LUCIOLE — the image of the music, played from the Push. Pure C++17, no
// Rack dependency (tools/luciole_planche.cpp drives it with the host compiler);
// instruments/Luciole.cpp is the Rack module (the jacks, Core's master, the
// patch) and facades/LucioleFacade.hpp draws the image (OpenGL shaders).
//
// LUCIOLE makes no sound. It listens (Analyse.hpp: four bands, the onsets
// KICK / CAISSE / CHARLEY, the brilliance, MONTEE and DROP), reads Core's
// clock, key and scale, and publishes all of it with its controls (Look)
// for the image, about 190 times a second.
//
// The modes of every machine (pad rows counted from the bottom, row 1 = the
// lowest):
// NOTE
//   row 8            the scenes: tap = MANDEL JULIA TUNNEL MYCELIUM LUCIOLES
//                    SPECTRE PLASMA FOUGERE; on the column lit = the next
//                    variant. (lot mot5) Shift + tap = the scene behind that
//                    pad: BULBE ATTRACT GROTTE CHAMPIS ETOILES SCOPE ENCRE
//                    SOUSBOIS, again KALEIDO CHLADNI GRILLE CORAIL CELLULE
//                    DUNES MOIRE GLITCH, again the first (Shift held: the pads
//                    take the colour of what they would give, the display its
//                    name). The scene shown beats with Core.
//   row 7            the events, held: FLASH INVERT FREEZE ZOOM STROBE SHAKE
//                    NOIR MIROIR; the pressure is their strength; Shift + tap
//                    = latched (again: off).
//   row 6            the eight palettes (FORET ACIDE NUIT BRAISE AURORE SPORE
//                    OCEAN GAMME = the colour of Core's scale); Shift + tap =
//                    the eight behind (NEON CUIVRE SAKURA GLACE LAVE TOXINE
//                    LUNE VITRAIL), again the first.
//   row 5            the symmetry: 1 2 3 4 5 6 8 12.
//   rows 1-4         the routing matrix: row 4 = source 1 ... row 1 = source 4,
//                    a column a destination (ZOOM SPEED WARP HUE BRIGHT SYM
//                    FEEDBACK SHAKE). Tap = on / off; held + an encoder = how
//                    much; Shift + tap = that row listens to source n (SUB
//                    GRAVE MEDIUM AIGU KICK CAISSE CHARLEY BRILL). A cell lights
//                    with what its source gives now.
//   encoders         the LIVE page (lot 0712, core/Live.hpp): by default Zoom
//                    Speed Warp Detail Hue Feedbck BeatSync Depth; a finger on
//                    one + Device, then a control of a tab = that control
//                    there; Delete + the finger = back.
//                    (lot 12) While a page of +IMAGE is up, rows 1-4 are its
//                    own: page 1 the pictures (32: tap = that one; the one shown
//                    tapped again = the scene IMAGE), the others the matrix of the
//                    LOOP (the same rows and sources, the same gestures).
//   touch strip      ENERGY: brighter, faster, deeper reactions upward.
//   Left / Right     the scene before / after.
// DEVICE: SCENE, REACT (1/5 the sources, the gain, the smoothing, the onsets,
//   the depth; 2-5/5 a row of the matrix each), COULEUR, MOD (lot 0712: 1/2
//   CV IN = what MOD 1-4 move, encoders 1-4 the target, 5-8 the amount, row 8
//   pads 1-4 LEARN, Delete + pad = cleared; 2/2 CV OUT = what CV OUT 1-2
//   give: what it hears, the LFO, a control), MOUVMT (the beat,
//   the strobe, the rotation, the shake, the flow, the trail), MACHINE
//   (1/2 ENERGY, AUTO SCENE every n bars, a scene a drop, CAPTURE = the image
//   alone, INPUT, AUTO STORE; 2/2 LINK, lot mot5: the machine followed and how
//   much, what a rack scene with no pattern here does, the quality, the image
//   on another screen). LUMIERE (lot mot5): the halo, the relief, the trails
//   that grow and turn, the prism, the grain, the change of scene; 2/2 MIX (lot
//   12): a second scene over the first, rows 1-4 choose it. +IMAGE (lot 12):
//   1/7 the pictures dropped on the panel (which one, what brings the next,
//   its part in the scene: loop, bends, colours, palette), 2/7 and 3/7 the
//   feedback loop, 4-7/7 a row of its matrix each.
// Everywhere: the scene buttons = the 32 patterns (the rack's page shown),
//   the common gestures (core/SceneHold.hpp); New = MUTATE; New held + a pad
//   of row 1 = GEN in that style (FORET PSY DARK CHILL TRANCE SPORE COSMOS
//   TRIBE; row 3: ACID TECHNO RAVE DUB AMBIENT DISCO GLITCH RITUEL); Shift + New = GEN again; Delete + New = back to the anchor. Undo = sixteen
//   levels (ten: the state is big), Shift + Undo = redo. User = the bank.
//   MOD (Add Track) held + an encoder = a route of the LFO (a sine of one bar)
//   on that control (core/ModIn.hpp); Shift + MOD = the MOD tab. All but the
//   pads' events, the strip and the matrix taps is on the panel's editor too
//   (core/Editor.hpp: every tab, LIVE, GEN, MUTATE, the scenes).
#include "../Machine.hpp"
#include "../../core/Editor.hpp"
#include "../../core/GenBar.hpp"  // (lot 0812C, gestes) GEN / MUTATE on the bar
#include "../../core/Guide.hpp"
#include "../../core/Live.hpp"
#include "../../core/Meter.hpp"
#include "../../core/ModIn.hpp"
#include "../../core/SceneChain.hpp"
#include "../../core/SceneHold.hpp"
#include "../../core/RackXfade.hpp"  // (lot2012 console2) the rack crossfader
#include "../../core/ScenePages.hpp"
#include "../../core/StylePages.hpp"
#include "../../core/Tabs.hpp"
#include "../../core/Undo.hpp"
#include "../../core/StripDose.hpp"  // (corrjeu) the strip at rest
#include "Analyse.hpp"
#include "Params.hpp"
#include "Pictures.hpp"  // (lot 12) its Shelf

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace pushluciole {

using namespace luciole;
using push::ButtonColor;
using push::Led;
using push::PushColor;

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float clampf(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

// --- the tabs -----------------------------------------------------------------------------
constexpr const char* kTabTitles[core::TAB_COUNT] = {"SCENE", "REACT", "COLOR", "LIGHT", "MOD", "MOTION", "MACHINE", "+IMAGE"};
// (lot 0712) MOD 1/2 CV IN, 2/2 CV OUT (the pages are not saved: their numbers may move)
constexpr core::TabSet kTabs = {{1, 5, 1, 2, 2, 1, 2, 7}, "IMAGE", kTabTitles};
enum DevPage { DP_NONE, DP_SCENE, DP_REACT, DP_ROW1, DP_ROW2, DP_ROW3, DP_ROW4, DP_COULEUR, DP_LUMIERE, DP_MIX, DP_CVIN, DP_CVOUT, DP_MOUV, DP_MACHINE, DP_LINK,
               DP_IMAGE, DP_LOOP, DP_LPCOLOR, DP_LROW1, DP_LROW2, DP_LROW3, DP_LROW4, DP_COUNT };  // (lot 12)
static_assert(DP_COUNT == 22, "twenty-one pages");
constexpr int X_AUTOSTORE = 2000;
constexpr int kPageSlots[DP_COUNT][push::kEncoders] = {
	{P_ZOOM, P_SPEED, P_WARP, P_DETAIL, P_HUE, P_FEEDBACK, P_BEATSYNC, P_DEPTH},  // NOTE
	{P_SCENE, P_VARIANT, P_ZOOM, P_SPEED, P_SYM, P_DETAIL, P_WARP, P_FEEDBACK},
	{P_SRC1, P_SRC2, P_SRC3, P_SRC4, P_GAIN, P_SMOOTH, P_ONSET, P_DEPTH},
	{cellParam(0, 0), cellParam(0, 1), cellParam(0, 2), cellParam(0, 3), cellParam(0, 4), cellParam(0, 5), cellParam(0, 6), cellParam(0, 7)},
	{cellParam(1, 0), cellParam(1, 1), cellParam(1, 2), cellParam(1, 3), cellParam(1, 4), cellParam(1, 5), cellParam(1, 6), cellParam(1, 7)},
	{cellParam(2, 0), cellParam(2, 1), cellParam(2, 2), cellParam(2, 3), cellParam(2, 4), cellParam(2, 5), cellParam(2, 6), cellParam(2, 7)},
	{cellParam(3, 0), cellParam(3, 1), cellParam(3, 2), cellParam(3, 3), cellParam(3, 4), cellParam(3, 5), cellParam(3, 6), cellParam(3, 7)},
	{P_PALETTE, P_HUE, P_SPREAD, P_SAT, P_BRIGHT, P_CONTRAST, P_KEYFOLLOW, P_HUEBEAT},
	{P_GLOW, P_RELIEF, P_TRZOOM, P_TRTURN, P_CHROMA, P_GRAIN, P_FADE, P_TRANSIT},  // (lot mot5)
	{P_SCENE, P_VARIANT, P_SCENEB, P_VARIANTB, P_AB, P_ABHOW, P_ABMOVE, -1},  // (lot 12) two scenes at once
	{-1, -1, -1, -1, -1, -1, -1, -1},  // (lot 0712) CV IN: the jacks
	{-1, -1, -1, -1, -1, -1, -1, -1},  // (lot 0712) CV OUT
	{P_BEATSYNC, P_STROBEDIV, P_ROTATE, P_SHAKE, P_FLOW, P_TRAIL, P_ZOOMBEAT, P_BARKICK},
	{P_ENERGY, P_AUTOSCENE, P_DROPSCENE, P_CLEAN, P_INPUT, -1, -1, X_AUTOSTORE},
	{P_FOLLOW, P_FOLLOWAMT, P_RACKSCN, P_QUALITY, P_SCREEN, -1, -1, -1},  // (lot mot5)
	{P_PIC, P_PICNEXT, P_PICORDER, P_PICFADE, P_PICLOOP, P_PICWARP, P_PICTINT, P_PICPAL},  // (lot 12)
	{P_FEEDBACK, P_TRZOOM, P_TRTURN, P_LPX, P_LPY, P_LPWARP, P_LPTIME, P_LPEDGE},
	{P_LPMIX, P_LPHUE, P_LPSAT, P_LPSHARP, P_LPHOLD, P_LPIN, P_LPSYM, -1},
	{loopCell(0, 0), loopCell(0, 1), loopCell(0, 2), loopCell(0, 3), loopCell(0, 4), loopCell(0, 5), loopCell(0, 6), loopCell(0, 7)},
	{loopCell(1, 0), loopCell(1, 1), loopCell(1, 2), loopCell(1, 3), loopCell(1, 4), loopCell(1, 5), loopCell(1, 6), loopCell(1, 7)},
	{loopCell(2, 0), loopCell(2, 1), loopCell(2, 2), loopCell(2, 3), loopCell(2, 4), loopCell(2, 5), loopCell(2, 6), loopCell(2, 7)},
	{loopCell(3, 0), loopCell(3, 1), loopCell(3, 2), loopCell(3, 3), loopCell(3, 4), loopCell(3, 5), loopCell(3, 6), loopCell(3, 7)},
};
constexpr const char* kSubPages = "SOURCES|ROW 1|ROW 2|ROW 3|ROW 4";
constexpr const char* kModSubPages = "CV IN|CV OUT";  // (lot 0712)
constexpr const char* kMachineSubPages = "IMAGE|LINK";  // (lot mot5)
constexpr const char* kLightSubPages = "LIGHT|MIX";
constexpr const char* kImageSubPages = "IMAGE|LOOP|COLOR|ROW 1|ROW 2|ROW 3|ROW 4";  // (lot 12)
enum ChainCtl { CH_NEXT, CH_BARS, CH_COUNT };
constexpr const char* kChainCtlNames[CH_COUNT] = {"Next", "Bars"};

/// The colours of the Push for the scenes, the events, the palettes, the destinations.
inline PushColor sceneColor(int s) {
	static const PushColor c[SC_COUNT] = {PushColor::Orchid, PushColor::Magenta, PushColor::Pink, PushColor::Lime,
	                                      PushColor::Yellow, PushColor::Cyan, PushColor::Sky, PushColor::Green,
	                                      PushColor::Amber, PushColor::Cyan, PushColor::Ocean, PushColor::Spring,
	                                      PushColor::Blue, PushColor::Lime, PushColor::Turquoise, PushColor::Green,
	                                      PushColor::Lime, PushColor::Amber, PushColor::Pink, PushColor::Red,
	                                      PushColor::Spring, PushColor::Yellow, PushColor::Magenta, PushColor::Cyan,
	                                      PushColor::Sky};
	return c[clampi(s, 0, SC_COUNT - 1)];
}
/// (lot 12) The colour of the Push nearest to a picture's.
inline PushColor nearColor(uint32_t rgb) {
	static const PushColor all[] = {PushColor::Red, PushColor::Amber, PushColor::Yellow, PushColor::Lime, PushColor::Green, PushColor::Spring, PushColor::Turquoise,
	                                PushColor::Cyan, PushColor::Sky, PushColor::Ocean, PushColor::Blue, PushColor::Orchid, PushColor::Magenta, PushColor::Pink};
	const int r = rgb >> 16 & 255, g = rgb >> 8 & 255, b = rgb & 255;
	const int mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
	if (mx - mn < 30)
		return PushColor::Grey;
	PushColor best = PushColor::Grey;
	float least = 1e9f;
	for (PushColor c : all) {  // by the hue: both at full light and full colour
		const uint32_t p = push::paletteRgb(c);
		const int pr = p >> 16 & 255, pg = p >> 8 & 255, pb = p & 255;
		const int px = pr > pg ? (pr > pb ? pr : pb) : (pg > pb ? pg : pb), pn = pr < pg ? (pr < pb ? pr : pb) : (pg < pb ? pg : pb);
		if (px <= pn)
			continue;
		auto off = [&](int v, int pv) { return static_cast<float>(v - mn) / static_cast<float>(mx - mn) - static_cast<float>(pv - pn) / static_cast<float>(px - pn); };
		const float a = off(r, pr), b1 = off(g, pg), c1 = off(b, pb), d = a * a + b1 * b1 + c1 * c1;
		if (d < least) {
			least = d;
			best = c;
		}
	}
	return best;
}
inline PushColor eventColor(int e) {
	static const PushColor c[EV_COUNT] = {PushColor::Yellow, PushColor::Grey, PushColor::Sky, PushColor::Turquoise,
	                                      PushColor::Amber, PushColor::Red, PushColor::Blue, PushColor::Magenta};
	return c[clampi(e, 0, EV_COUNT - 1)];
}
inline PushColor paletteColor(int p) {
	static const PushColor c[PL_COUNT] = {PushColor::Green, PushColor::Lime, PushColor::Blue, PushColor::Red,
	                                      PushColor::Spring, PushColor::Orchid, PushColor::Ocean, PushColor::Amber,
	                                      PushColor::Magenta, PushColor::Amber, PushColor::Pink, PushColor::Cyan,
	                                      PushColor::Red, PushColor::Lime, PushColor::Grey, PushColor::Orchid};
	return c[clampi(p, 0, PL_COUNT - 1)];
}
inline PushColor destColor(int d) {
	static const PushColor c[D_COUNT] = {PushColor::Sky, PushColor::Yellow, PushColor::Orchid, PushColor::Pink,
	                                     PushColor::Amber, PushColor::Turquoise, PushColor::Ocean, PushColor::Red};
	return c[clampi(d, 0, D_COUNT - 1)];
}
inline PushColor loopDestColor(int d) {
	static const PushColor c[L_COUNT] = {PushColor::Sky, PushColor::Turquoise, PushColor::Lime, PushColor::Green,
	                                     PushColor::Pink, PushColor::Orchid, PushColor::Yellow, PushColor::Amber};
	return c[clampi(d, 0, L_COUNT - 1)];
}
/// A lit level 0..1 in the four shades of a hue (the palette of the Push 1: a group of four).
inline PushColor shade(PushColor c, float level) {
	if (level <= 0.f)
		return PushColor::Off;
	if (level > 0.7f)
		return push::light(c);
	if (level > 0.4f)
		return c;
	if (level > 0.15f)
		return push::dim(c);
	return push::dark(c);
}

// --- (lot 0712) MOD, LIVE, the editor: the table of the settings -----------------------------
/// One element (LUCIOLE has no tracks). Every control a page of Device turns,
/// by its key (the bank's, the patterns'), its id as ref.
inline bool describeAny(int page, int enc, int el, core::ModTarget& m) {
	if (el != 0 || page <= 0 || page >= DP_COUNT || enc < 0 || enc >= push::kEncoders)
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
/// What MOD, the routes and LIVE may aim at: all but CAPTURE, INPUT and (lot
/// mot5) RackScn, Quality, Screen (the hand's: what the panel shows, what is
/// listened to).
inline bool modulable(int id) { return id == P_ENERGY || !machineOnly(id); }
inline bool describeControl(int page, int enc, int el, core::ModTarget& m) {
	return describeAny(page, enc, el, m) && modulable(m.ref);
}
/// The natural sources of CV OUT: what LUCIOLE hears (the same as its own jacks).
enum Natural { NAT_SUB, NAT_GRAVE, NAT_MEDIUM, NAT_AIGU, NAT_KICK, NAT_CAISSE, NAT_CHARLEY, NAT_BRILL, NAT_MONTEE, NAT_DROP, NAT_COUNT };
inline const core::CvNatural* naturals() {
	static const core::CvNatural n[NAT_COUNT] = {
		{"@SUB", "SUB", core::CV_UNI},         {"@GRAVE", "LOW", core::CV_UNI},   {"@MEDIUM", "MID", core::CV_UNI},
		{"@AIGU", "HIGH", core::CV_UNI},       {"@KICK", "KICK", core::CV_GATE},    {"@CAISSE", "SNARE", core::CV_GATE},
		{"@CHARLEY", "HATS", core::CV_GATE}, {"@BRILL", "BRILL", core::CV_UNI},   {"@MONTEE", "RISE", core::CV_UNI},
		{"@DROP", "DROP", core::CV_GATE},
	};
	return n;
}
inline const core::ModTable& modTable() {
	static const core::ModTable* table = [] {
		static core::ModTable t;
		t.build(kTabs, 1, describeControl);
		t.setNaturals(naturals(), NAT_COUNT, true);  // the LFO: a sine of one bar (core::ModLfo)
		return &t;
	}();
	return *table;
}
constexpr int kEditAutoStore = P_COUNT;  // the editor's ref of AUTO STORE (MACHINE, encoder 8)
inline void editorBuild(core::EditorTable& t) {
	t.build(kTabs, 1, [](int page, int enc, int el, core::EditCell& c) {
		if (page == DP_MACHINE && enc == 7) {
			if (el != 0)
				return false;
			c.t.set("AUTOSTORE", "", "AutoStor", kEditAutoStore, 0.f, 1.f, true);
			c.def = 1.f;
			return true;
		}
		if (!describeAny(page, enc, el, c.t))
			return false;
		c.def = param(c.t.ref).def;
		return true;
	});
	t.setElement(0, "L");
	t.setPage(DP_CVIN, core::EP_CVIN, "MOD:CV IN");
	t.setPage(DP_CVOUT, core::EP_CVOUT, "MOD:CV OUT");
	t.linkMods(modTable());
}
/// The buttons of the panel's editor: GEN in a style, MUTATE, the bank, the scene before / after.
/// (lot 12) Open pictures, the next one.
enum PanelAction { PA_GEN, PA_MUTATE = PA_GEN + GS_COUNT, PA_USER_SAVE, PA_SCENE_BACK, PA_SCENE_NEXT, PA_PIC_OPEN, PA_PIC_NEXT,
                   PA_ANCHOR,  // (app) Delete + New: back to the last GEN
                   PA_EVENT,   // (app) the event `b` % 8: `b` / 8 = 0 let go, 1 held, 2 latched, or off again
                   PA_COUNT };

/// GEN: what each style draws. (lot mot5) Six scenes, four palettes; the scenes
/// and the palettes that come twice come twice as often.
struct StyleDef {
	uint8_t scenes[6];
	uint8_t palettes[4];
	float speedLo, speedHi, fbLo, fbHi, react;
	uint8_t syms[3];
	float glow, relief, tunnel, prism, grain;  // the middle of the light: halo, relief, trails that grow, prism, grain
	uint8_t transit;
};
inline const StyleDef& styleDef(int s) {
	static const StyleDef d[GS_COUNT] = {
		{{SC_MYCEL, SC_FOUGERE, SC_LUCIOLE, SC_SOUSBOIS, SC_CHAMPIS, SC_KALEIDO}, {PL_FORET, PL_SPORE, PL_TOXINE, PL_AURORE},
		 0.1f, 0.35f, 0.4f, 0.7f, 0.5f, {0, 1, 0}, 0.5f, 0.3f, 0.f, 0.15f, 0.15f, TR_MELT},  // FORET
		{{SC_TUNNEL, SC_JULIA, SC_PLASMA, SC_BULBE, SC_KALEIDO, SC_MOIRE}, {PL_ACIDE, PL_AURORE, PL_NEON, PL_VITRAIL},
		 0.45f, 0.85f, 0.3f, 0.6f, 0.85f, {5, 6, 7}, 0.5f, 0.35f, 0.35f, 0.5f, 0.05f, TR_ZOOM},  // PSY
		{{SC_MANDEL, SC_TUNNEL, SC_SPECTRE, SC_GROTTE, SC_CELLULE, SC_SOUSBOIS}, {PL_BRAISE, PL_NUIT, PL_LAVE, PL_LUNE},
		 0.3f, 0.6f, 0.5f, 0.8f, 0.7f, {3, 5, 0}, 0.4f, 0.45f, 0.1f, 0.4f, 0.45f, TR_MELT},  // DARK
		{{SC_PLASMA, SC_FOUGERE, SC_MANDEL, SC_ENCRE, SC_ETOILES, SC_DUNES}, {PL_OCEAN, PL_AURORE, PL_SAKURA, PL_GLACE},
		 0.05f, 0.25f, 0.6f, 0.9f, 0.35f, {0, 1, 0}, 0.45f, 0.2f, 0.f, 0.1f, 0.1f, TR_FADE},  // CHILL
		{{SC_SPECTRE, SC_TUNNEL, SC_LUCIOLE, SC_GRILLE, SC_ETOILES, SC_ATTRACT}, {PL_ACIDE, PL_GAMME, PL_NEON, PL_OCEAN},
		 0.55f, 1.f, 0.2f, 0.5f, 1.f, {5, 7, 6}, 0.65f, 0.2f, 0.4f, 0.4f, 0.f, TR_ZOOM},  // TRANCE
		{{SC_MYCEL, SC_LUCIOLE, SC_PLASMA, SC_CHAMPIS, SC_CORAIL, SC_CELLULE}, {PL_SPORE, PL_FORET, PL_TOXINE, PL_SAKURA},
		 0.2f, 0.5f, 0.45f, 0.75f, 0.6f, {0, 2, 4}, 0.5f, 0.4f, 0.f, 0.25f, 0.1f, TR_MELT},  // SPORE
		{{SC_JULIA, SC_MANDEL, SC_FOUGERE, SC_ETOILES, SC_ETOILES, SC_ATTRACT}, {PL_NUIT, PL_OCEAN, PL_GLACE, PL_NEON},
		 0.1f, 0.4f, 0.5f, 0.85f, 0.5f, {0, 1, 2}, 0.6f, 0.2f, 0.2f, 0.3f, 0.1f, TR_ZOOM},  // COSMOS
		{{SC_TUNNEL, SC_SPECTRE, SC_MYCEL, SC_KALEIDO, SC_GROTTE, SC_CHLADNI}, {PL_BRAISE, PL_GAMME, PL_CUIVRE, PL_LAVE},
		 0.35f, 0.7f, 0.3f, 0.6f, 0.8f, {2, 3, 5}, 0.45f, 0.4f, 0.15f, 0.2f, 0.25f, TR_IRIS},  // TRIBE
		{{SC_SCOPE, SC_PLASMA, SC_MOIRE, SC_CELLULE, SC_JULIA, SC_CORAIL}, {PL_TOXINE, PL_ACIDE, PL_NEON, PL_TOXINE},
		 0.4f, 0.85f, 0.2f, 0.6f, 1.f, {0, 3, 5}, 0.55f, 0.4f, 0.2f, 0.6f, 0.1f, TR_MELT},  // ACID
		{{SC_SPECTRE, SC_MOIRE, SC_SCOPE, SC_CHLADNI, SC_GLITCH, SC_DUNES}, {PL_LUNE, PL_NUIT, PL_LUNE, PL_LAVE},
		 0.35f, 0.7f, 0.f, 0.4f, 0.9f, {0, 1, 3}, 0.35f, 0.25f, 0.f, 0.3f, 0.35f, TR_PIXEL},  // TECHNO
		{{SC_GRILLE, SC_TUNNEL, SC_GLITCH, SC_KALEIDO, SC_SPECTRE, SC_ETOILES}, {PL_NEON, PL_ACIDE, PL_VITRAIL, PL_NEON},
		 0.6f, 1.f, 0.1f, 0.5f, 1.f, {1, 5, 7}, 0.7f, 0.2f, 0.5f, 0.6f, 0.f, TR_RANDOM},  // RAVE
		{{SC_ENCRE, SC_DUNES, SC_GROTTE, SC_PLASMA, SC_CORAIL, SC_SOUSBOIS}, {PL_FORET, PL_CUIVRE, PL_NUIT, PL_BRAISE},
		 0.05f, 0.3f, 0.6f, 0.92f, 0.7f, {0, 0, 1}, 0.4f, 0.35f, -0.1f, 0.35f, 0.35f, TR_FADE},  // DUB
		{{SC_ENCRE, SC_ETOILES, SC_FOUGERE, SC_SOUSBOIS, SC_ATTRACT, SC_CHLADNI}, {PL_GLACE, PL_SAKURA, PL_AURORE, PL_LUNE},
		 0.02f, 0.18f, 0.65f, 0.95f, 0.25f, {0, 0, 1}, 0.55f, 0.15f, 0.05f, 0.1f, 0.1f, TR_FADE},  // AMBIENT
		{{SC_CELLULE, SC_GRILLE, SC_SPECTRE, SC_KALEIDO, SC_PLASMA, SC_SCOPE}, {PL_NEON, PL_CUIVRE, PL_SAKURA, PL_VITRAIL},
		 0.35f, 0.65f, 0.1f, 0.45f, 0.9f, {0, 3, 5}, 0.65f, 0.25f, 0.1f, 0.3f, 0.05f, TR_IRIS},  // DISCO
		{{SC_GLITCH, SC_GLITCH, SC_MOIRE, SC_SCOPE, SC_BULBE, SC_TUNNEL}, {PL_NEON, PL_LUNE, PL_TOXINE, PL_GLACE},
		 0.4f, 0.95f, 0.f, 0.55f, 1.f, {0, 1, 3}, 0.4f, 0.3f, 0.f, 0.9f, 0.4f, TR_PIXEL},  // GLITCH
		{{SC_CHAMPIS, SC_CHLADNI, SC_BULBE, SC_KALEIDO, SC_GROTTE, SC_LUCIOLE}, {PL_LAVE, PL_CUIVRE, PL_VITRAIL, PL_SPORE},
		 0.15f, 0.45f, 0.4f, 0.75f, 0.75f, {0, 5, 7}, 0.5f, 0.45f, 0.1f, 0.2f, 0.2f, TR_IRIS},  // RITUEL
	};
	return d[clampi(s, 0, GS_COUNT - 1)];
}

/// (lot 12) GEN: the loop of each style. How often it moves; how far (zoom, turn, slide, hue, bend); blur < 0 < sharp;
/// its two mixes (the first twice as often), its edges, its echo.
struct LoopStyle {
	float often, zoom, turn, slide, hue, warp, sharp;
	uint8_t mix[2], edge, echo;
};
inline const LoopStyle& loopStyle(int s) {
	static const LoopStyle d[GS_COUNT] = {
		{0.5f, 0.15f, 0.10f, 0.10f, 0.10f, 0.35f, -0.20f, {LM_MAX, LM_SCREEN}, LE_STRETCH, LT_OFF},   // FORET
		{0.8f, 0.50f, 0.40f, 0.10f, 0.50f, 0.40f, 0.30f, {LM_MAX, LM_DIFFER}, LE_MIRROR, LT_OFF},     // PSY
		{0.6f, 0.25f, 0.15f, 0.15f, 0.08f, 0.40f, 0.35f, {LM_MAX, LM_KEY}, LE_BLACK, LT_HALF},        // DARK
		{0.6f, 0.10f, 0.08f, 0.15f, 0.15f, 0.25f, -0.35f, {LM_SCREEN, LM_MAX}, LE_STRETCH, LT_OFF},   // CHILL
		{0.8f, 0.60f, 0.25f, 0.05f, 0.30f, 0.10f, 0.15f, {LM_ADD, LM_MAX}, LE_MIRROR, LT_HALF},       // TRANCE
		{0.6f, 0.15f, 0.20f, 0.10f, 0.20f, 0.60f, -0.10f, {LM_MAX, LM_SCREEN}, LE_MIRROR, LT_OFF},    // SPORE
		{0.7f, 0.35f, 0.30f, 0.05f, 0.25f, 0.20f, 0.00f, {LM_ADD, LM_SCREEN}, LE_BLACK, LT_OFF},      // COSMOS
		{0.6f, 0.30f, 0.50f, 0.05f, 0.15f, 0.20f, 0.20f, {LM_MAX, LM_KEY}, LE_REPEAT, LT_HALF},       // TRIBE
		{0.8f, 0.30f, 0.30f, 0.20f, 0.80f, 0.70f, 0.35f, {LM_DIFFER, LM_MAX}, LE_MIRROR, LT_QUARTER}, // ACID
		{0.7f, 0.40f, 0.05f, 0.30f, 0.05f, 0.10f, 0.35f, {LM_MAX, LM_DIFFER}, LE_REPEAT, LT_QUARTER}, // TECHNO
		{0.8f, 0.70f, 0.30f, 0.20f, 0.70f, 0.10f, 0.25f, {LM_ADD, LM_DIFFER}, LE_REPEAT, LT_QUARTER}, // RAVE
		{0.9f, 0.15f, 0.05f, 0.20f, 0.05f, 0.30f, -0.30f, {LM_MAX, LM_SCREEN}, LE_STRETCH, LT_BEAT},  // DUB
		{0.8f, 0.06f, 0.05f, 0.08f, 0.10f, 0.40f, -0.40f, {LM_SCREEN, LM_MAX}, LE_STRETCH, LT_OFF},   // AMBIENT
		{0.5f, 0.40f, 0.50f, 0.05f, 0.50f, 0.05f, 0.15f, {LM_ADD, LM_MAX}, LE_MIRROR, LT_HALF},       // DISCO
		{0.8f, 0.20f, 0.10f, 0.60f, 0.30f, 0.30f, 0.60f, {LM_DIFFER, LM_KEY}, LE_REPEAT, LT_QUARTER}, // GLITCH
		{0.7f, 0.30f, 0.60f, 0.05f, 0.15f, 0.30f, 0.10f, {LM_MAX, LM_KEY}, LE_MIRROR, LT_BEAT},       // RITUEL
	};
	return d[clampi(s, 0, GS_COUNT - 1)];
}

struct Surface {
	Settings set;
	Settings played;       // (lot 0712) as they play: MOD and the routes over the controls
	luciole::Scene scene[kScenes];
	int sceneNow = -1, queued = -1;
	bool shift = false, deleteHeld = false, duplicateHeld = false;
	bool running = false;
	bool dirty = false;  // the controls moved here: the module writes its params
	bool stripTouched = false;
	bool autoStore = true;
	float rackOffset = 0.f;
	int touched = -1;
	float sceneHeld[kScenes] = {};
	bool sceneFull[kScenes] = {};
	bool sceneDown[kScenes] = {}, sceneStored[kScenes] = {}, sceneTaken[kScenes] = {}, sceneTurned[kScenes] = {};
	core::SceneChain<kScenes> sceneChain;
	int64_t chainOrigin = -1;
	luciole::Scene sceneBefore[kScenes];
	int nowBefore[kScenes] = {};
	int64_t tickNow = 0;
	int devPage = 0;
	core::TabNav nav;
	core::Guide guide;
	bool userSaveAsked = false;
	// The matrix: a cell held (route * 8 + dest, -1 none) and the amount a tap gives back.
	// (lot 12) The loop's cells follow: + kCells.
	static constexpr int kCells = kRoutes * D_COUNT;
	static_assert(static_cast<int>(D_COUNT) == static_cast<int>(L_COUNT), "the two matrices lie on the same pads");
	int cellHeld = -1;
	bool cellTurned = false;
	float cellMemory[2 * kCells] = {};
	static int idOfCell(int cell) { return cell < kCells ? P_CELL + cell : P_LCELL + cell - kCells; }
	static const char* destOfCell(int cell) { return cell < kCells ? kDestNames[cell % D_COUNT] : kLoopDestLabels[cell % L_COUNT]; }
	/// (lot 12) The pictures: how many there are (Pictures.hpp fills it), the one shown, what moves it.
	Shelf shelf;
	int picAt = 0, picBase = 0, picWay = 1;
	bool picFresh = true;  // just chosen: the bar line it falls on does not bring the next
	uint32_t picSeed = 0x2545F491u, picKicks = 0, picSnares = 0;
	std::atomic<bool> openAsked{false};  // the panel's button: its widget opens the files
	// The events (not saved): held, latched, their strength now.
	float evLevel[EV_COUNT] = {};
	std::atomic<bool> evHeld[EV_COUNT] = {}, evLatch[EV_COUNT] = {};  // (its page reads them)
	// GEN.
	bool newHeld = false, newUsed = false;
	int genStyle = GS_FORET;
	core::StylePager genPager;
	uint32_t genSeed = 0x6C8E9CF5u;
	// The bank.
	Settings userSnap, userIn;
	char userName[9] = {};
	// (lot 0712) MOD 1-4, CV OUT 1-2, the routes of MOD held (core/ModIn.hpp), LIVE
	// (core/Live.hpp) and the panel's editor (core/Editor.hpp), as LIANE.
	core::ModIn mod;
	core::ModLfo routeLfo;  // the routes' LFO: a sine of one bar at Core's tempo
	core::CvFrame cvFrame;
	float cvOut[core::kCvOuts] = {};
	core::Live liveSet;
	core::EditorLink editor;
	// What it hears, and Core's clock.
	Analyser an;
	float sampleRate = 48000.f;
	float bpm = 120.f;
	int root = 0;
	uint32_t keyRgb = 0x40C040;
	bool minor = false;
	double beat = 0.0;       // Core's beats, between its ticks too
	int64_t samplesSinceTick = 0;
	int barsSince = 0;
	uint32_t dropsSeen = 0;
	bool listening = false;
	int publishLeft = 0;
	uint32_t lookSerial = 0;
	Look look[2];
	std::atomic<int> lookFront{0};
	// (lot mot5) The other machines of the rack (Luciole.cpp reads the buses): the one
	// followed, and every envelope.
	LinkHear link;
	float mach[kMachines] = {};
	int rackShown = -1;  // the rack scene whose image was drawn (RackScn), -1 none

	struct State {
		Settings set;
		luciole::Scene scene[kScenes];
		int sceneNow;
		bool autoStore;
		core::SceneChain<kScenes> chain;
		core::LiveAssign live;  // (lot 0712) in the Undo, not in the patterns nor the bank
		core::ModAssign mod;
		bool xfKept;
	};
	core::UndoStack<State> undo;
	State scratch;

	Surface() {
		param(0);  // the table, built here (not on the audio thread)
		modTable();
		editor.showChains(true);
		for (int r = 0; r < kRoutes; r++)
			for (int d = 0; d < D_COUNT; d++)
				cellMemory[r * D_COUNT + d] = kDefCells[r][d] > 0.f ? kDefCells[r][d] : 0.5f;
		for (int c = 0; c < kCells; c++)
			cellMemory[kCells + c] = 0.5f;
		setSampleRate(48000.f);
	}
	void setSampleRate(float sr) {
		sampleRate = sr > 1000.f ? sr : 48000.f;
		an.setSampleRate(sampleRate);
		link.setSampleRate(sampleRate);
	}

	// --- the controls -------------------------------------------------------------------
	float energy() const {
		float e = playedV()[P_ENERGY] + rackOffset;  // (lot 0712) MOD may move it
		return e < 0.f ? 0.f : (e > 1.f ? 1.f : e);
	}
	void turn(int id, int delta, bool fine) {
		if (id < 0 || id >= P_COUNT || delta == 0)
			return;
		if (id == P_PIC) {  // (lot 12) from the one shown, among the ones there are
			picGo(clampi(picShown() + (delta > 0 ? 1 : -1), 0, std::max(0, shelf.count.load(std::memory_order_relaxed) - 1)));
			return;
		}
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
	// --- (lot 12) the pictures ----------------------------------------------------------
	int picShown() const {
		const int n = shelf.count.load(std::memory_order_relaxed);
		return n > 0 ? ((picAt % n) + n) % n : 0;
	}
	/// Picture `i`, chosen: the sequence goes on from there.
	void picGo(int i) {
		setValue(P_PIC, static_cast<float>(i));
		picAt = picBase = set.step(P_PIC);
		picWay = 1;
		picFresh = true;
	}
	/// The next one, as Order says.
	void picStep() {
		const int n = shelf.count.load(std::memory_order_relaxed);
		if (n < 2)
			return;
		const int at = picShown(), order = static_cast<int>(std::lround(playedV()[P_PICORDER]));
		if (order == PO_RANDOM) {
			picSeed ^= picSeed << 13;
			picSeed ^= picSeed >> 17;
			picSeed ^= picSeed << 5;
			picAt = (at + 1 + static_cast<int>(picSeed % static_cast<uint32_t>(n - 1))) % n;
		}
		else if (order == PO_SWING) {
			if (at + picWay < 0 || at + picWay >= n)
				picWay = -picWay;
			picAt = at + picWay;
		}
		else
			picAt = (at + 1) % n;
	}
	int picNext() const { return static_cast<int>(std::lround(playedV()[P_PICNEXT])); }
	void picTick(int64_t tick) {
		bool on = false;
		switch (picNext()) {
			case PN_HALF: on = core::meter::isBeat(tick) || core::meter::tickInBar(tick) % (core::kPPQN / 2) == 0; break;
			case PN_BEAT: on = core::meter::isBeat(tick); break;
			case PN_BEATS2: on = core::meter::isBeat(tick) && core::meter::beatInBar(tick) % 2 == 0; break;
			case PN_BAR: on = core::meter::isBarLine(tick); break;
			case PN_BARS2: on = core::meter::isBarLine(tick) && core::meter::barIndex(tick) % 2 == 0; break;
			case PN_BARS4: on = core::meter::isBarLine(tick) && core::meter::barIndex(tick) % 4 == 0; break;
			default: break;
		}
		if (on && !picFresh)
			picStep();
		picFresh = false;
	}
	/// Something of the image comes from the picture.
	bool picUsed() const {
		return set.step(P_SCENE) == SC_IMAGE || set.step(P_SCENEB) == SC_IMAGE + 1 || set.v[P_PICLOOP] > 0.f || set.v[P_PICWARP] > 0.f || set.v[P_PICTINT] > 0.f || set.v[P_PICPAL] > 0.f;
	}
	/// Files dropped, or opened (the module): the first of them is shown.
	void picDropped(int first) {
		keepText("pictures");
		picGo(clampi(first, 0, kPictures - 1));
		if (!picUsed()) {
			autoScene = -1;
			setValue(P_SCENE, SC_IMAGE);
		}
		guide.say("PICTURE %d", set.step(P_PIC) + 1);
	}
	/// (lot 12) LIGHT 2/2: the pads of rows 1-4 choose scene B; the lit one: its next variant; the last one: OFF.
	bool mixPads() const { return devPage == DP_MIX; }
	static constexpr int kOffPad = kPictures - 1;
	void mixPad(int i) {
		if (i >= SC_COUNT && i != kOffPad)
			return;
		keepText("scene B");
		if (i == kOffPad) {
			setValue(P_SCENEB, 0.f);
			guide.say("SCENE B off");
		}
		else if (set.step(P_SCENEB) == i + 1) {
			setValue(P_VARIANTB, static_cast<float>((set.step(P_VARIANTB) + 1) % 4));
			guide.say("B: %s variant %d", kVisualNames[i], set.step(P_VARIANTB) + 1);
		}
		else {
			setValue(P_SCENEB, static_cast<float>(i + 1));
			guide.say("B: %s  A>B %d%%", kVisualNames[i], static_cast<int>(std::lround(set.v[P_AB] * 100.f)));
		}
	}
	bool picturePads() const { return devPage == DP_IMAGE; }
	bool loopPads() const { return devPage >= DP_LOOP && devPage <= DP_LROW4; }
	void picturePad(int i) {
		const int n = shelf.count.load(std::memory_order_relaxed);
		if (i >= std::max(1, n)) {
			guide.say(n > 0 ? "PICTURES: %d (drop more)" : "NO PICTURE: drop some on the panel", n);
			return;
		}
		keepText("picture");
		if ((i == picShown() || !picUsed()) && set.step(P_SCENE) != SC_IMAGE) {
			autoScene = -1;
			setValue(P_SCENE, SC_IMAGE);
		}
		picGo(i);
		if (n > 0)
			guide.say("PICTURE %d OF %d", i + 1, n);
		else
			guide.say("SCENE IMAGE (drop a picture)");
	}
	int encoderParam(int enc) const {
		if (enc < 0 || enc >= push::kEncoders || devPage < 0 || devPage >= DP_COUNT)
			return -1;
		if (devPage == 0)  // (lot 0712) Note: the LIVE page
			return liveParam(enc);
		int code = kPageSlots[devPage][enc];
		return code >= 0 && code < P_COUNT ? code : -1;
	}

	// --- Device ---------------------------------------------------------------------------
	void devicePage(int q) {
		liveDevice(q);
		if (q == 0xFF || q == 0xFE)
			q = nav.next(kTabs, q == 0xFE);
		else if (q == 0xFD)
			q = kTabs.page(core::TAB_FX, nav.sub[core::TAB_FX]);  // no FX tab: the pages close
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
		s.xfKept = xfKept;
	}
	void apply(const State& s) {
		autoScene = rackShown = -1;  // (corr3)
		for (int k = 0; k < P_COUNT; k++)
			if (!machineOnly(k))  // the strip and the machine stay the hand's
				set.v[k] = s.set.v[k];
		for (int i = 0; i < kScenes; i++)
			scene[i] = s.scene[i];
		sceneNow = s.sceneNow;
		autoStore = s.autoStore;
		sceneChain.copyFrom(s.chain);
		liveSet.a = s.live;
		mod.a = s.mod;
		xfKept = s.xfKept;
		xfDropAt = static_cast<int64_t>(undo.serial);
		queued = -1;
		dirty = true;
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
	/// (corrmod, M18) INIT (Delete held + Browse), as on the machines that had it: the picture
	/// as a new module draws it; the scene, its variant and what it listens to stay; its links gone.
	static bool initParam(int id) {
		return (id > P_VARIANT && id != P_GAIN && id < P_ENERGY) || (id >= P_GLOW && id <= P_TRANSIT) || (id >= P_PICNEXT && id < P_COUNT);
	}
	void soundInit() {
		keepText("INIT picture");
		for (int i = 0; i < P_COUNT; i++)
			if (initParam(i))
				set.v[i] = param(i).def;
		dirty = true;
		const int left = mod.initModsOf(modTable(), [](const core::ModTarget& m) { return m.ref >= 0 && m.ref < P_COUNT && initParam(m.ref); });
		char msg[48];
		core::ModIn::initText(msg, sizeof(msg), "picture", left);
		guide.say("%s", msg);
	}
	void undoPress(bool redo) {
		if (!redo && genBar.cancel()) {  // (lot 0812C, gestes, E4) a GEN / MUTATE waiting: that one goes, nothing else
			guide.say("GEN / MUTATE cancelled");
			return;
		}
		char msg[64];
		capture(scratch);
		if (redo ? undo.redo(scratch, msg, sizeof(msg)) : undo.undo(scratch, msg, sizeof(msg)))
			apply(scratch);
		guide.say("%s", msg);
	}

	// --- the patterns (scene buttons) --------------------------------------------------------
	void recall(int s) {
		autoScene = rackShown = -1;  // (corr3)
		for (int k = 0; k < P_COUNT; k++)
			if (!machineOnly(k))
				set.v[k] = clampParam(k, scene[s].v[k]);
		picGo(set.step(P_PIC));  // (lot 12) its picture, not the one the sequence was at
		sceneNow = s;
		xfKept = false;
		anchored = false;  // (lot 0812C, gestes) a pattern recalled: the next MUTATE anchors there
		dirty = true;
	}
	// --- (lot2012 console2) the rack crossfader (core/RackXfade.hpp: Session, Shift + the
	// strip, or the XL's fader 8): the image slides from what it shows to its pattern
	// in rack scene B, as ECORCE and SEVE do: the continuous controls glide (zoom,
	// speed, warp, colours, the matrix's amounts), the switches (the scene of image,
	// the palette, the symmetry) change at half way; ENERGY and the machine's own
	// settings stay. TAKE: B's (Core launches it on the bar), BACK: what played,
	// DROP: what is there.
	core::XfadeBlend<luciole::P_COUNT> xf;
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
		xf.begin(set.v, luciole::P_COUNT, p < 0 ? kScenes : p);
		const bool valid = p >= 0 && p < kScenes && scene[p].used;
		x = x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
		for (int k = 0; k < luciole::P_COUNT; k++)
			if (!machineOnly(k))
				set.v[k] = clampParam(k, core::XfadeBlend<luciole::P_COUNT>::mix(xf.from[k], valid ? scene[p].v[k] : xf.from[k], x, luciole::stepped(k)));
		dirty = true;
	}
	void rackXfadeEnd(int how) {
		if (!xf.active())
			return;
		const int p = xf.pattern;
		xf.end();
		if (how == core::XF_BACK || p >= kScenes || !scene[p].used)
			for (int k = 0; k < luciole::P_COUNT; k++)
				if (!machineOnly(k))
					set.v[k] = xf.from[k];
		if (how != core::XF_BACK && p < kScenes && scene[p].used && autoStore && sceneNow >= 0 && sceneNow != p && scene[sceneNow].used) {
			// TAKE, and DROP (what is shown stays): the pattern left keeps what it showed before the slide.
			if (!xfKept)
				for (int k = 0; k < luciole::P_COUNT; k++)
					if (!machineOnly(k))
						scene[sceneNow].v[k] = xf.from[k];
			xfKept = true;
			xfDropAt = how == core::XF_DROP ? static_cast<int64_t>(undo.serial) : -1;
		}
		dirty = true;
	}
	/// (corr3) AUTO SCENE and DropScn change the image shown, not the pattern: it keeps the scene
	/// the hand had chosen. -1: the scene shown is the hand's.
	int handScene = -1, autoScene = -1;
	float ownValue(int k) const { return k == P_SCENE && autoScene >= 0 && set.step(P_SCENE) == autoScene ? static_cast<float>(handScene) : set.v[k]; }
	bool edited() const {
		if (sceneNow < 0 || !scene[sceneNow].used)
			return false;
		for (int k = 0; k < P_COUNT; k++)
			if (!machineOnly(k) && std::fabs(scene[sceneNow].v[k] - ownValue(k)) > 1e-5f)
				return true;
		return false;
	}
	void autoKeep() {
		core::tempLeave();  // (corrjeu) TEMP
		if (xfKept) {  // the crossfader kept it already
			xfKept = false;
			return;
		}
		if (autoStore && sceneNow >= 0 && scene[sceneNow].used && edited())
			for (int k = 0; k < P_COUNT; k++)
				scene[sceneNow].v[k] = ownValue(k);
	}
	void askScene(int s, bool now) {
		if (s < 0 || s >= kScenes)
			return;
		if (!scene[s].used) {
			guide.say(holdStores(s) ? "PATTERN %s empty: hold = store" : "PATTERN %s empty", session::sceneTag(s));
			return;
		}
		// (lot 0812, A11) The one that plays, asked again on the bar (Session's
		// pad, the editor): nothing, as the scene button (its touches stay).
		// Now (Shift): from its start, as before.
		if (!now && s == sceneNow && queued != s) {
			guide.say("%s %s PLAYING Shift=again", session::sceneTag(s), scene[s].name);
			return;
		}
		if (running && !now) {
			queued = s;
			guide.say("PATTERN %s %s: next bar", session::sceneTag(s), scene[s].name);
			return;
		}
		launch(s);
	}
	/// (lot mot5) A scene of the rack (Session, a song): the pattern of LUCIOLE of that
	/// number, or, when it holds nothing, what RackScn says: an image of its own,
	/// always the same for that rack scene. SCENE: another visual scene, the controls
	/// stay; GEN: a whole image in the GEN style.
	void rackAsk(int s, bool now) {
		if (s < 0 || s >= kScenes)
			return;
		if (scene[s].used || set.step(P_RACKSCN) == RS_OFF) {
			rackShown = -1;
			askScene(s, now);
			return;
		}
		if (s == rackShown && queued < 0)
			return;
		if (running && !now) {
			queued = s;
			guide.say("RACK %s: its image, next bar", session::sceneTag(s));
			return;
		}
		rackDraw(s);
	}
	void rackDraw(int s) {
		queued = -1;
		const bool whole = set.step(P_RACKSCN) == RS_GEN;
		if (xf.active()) {
			rackXfadeEnd(core::XF_DROP);
			xf.end();
		}
		xfSettle();
		keep("image of rack scene %s", session::sceneTag(s));
		autoKeep();
		sceneNow = -1;
		rackShown = s;
		anchored = false;
		if (whole) {
			const uint32_t dice = genSeed;  // New's dice go on where they were
			gen(genStyle, 0x9E3779B9u * static_cast<uint32_t>(s + 1));
			genSeed = dice;
		}
		else {
			// Neighbours differ: 7 and 24 have no common divisor.
			setValue(P_SCENE, static_cast<float>((s * 7 + 2) % kDrawnScenes));  // (lot 12) not IMAGE, which may have no picture
			setValue(P_VARIANT, static_cast<float>((s / 3) % 4));
		}
		guide.say("RACK %s: %s", session::sceneTag(s), kVisualNames[clampi(set.step(P_SCENE), 0, SC_COUNT - 1)]);
	}
	/// What waited for the bar: a pattern, or the image of a rack scene.
	void land(int s) {
		if (s >= 0 && s < kScenes && !scene[s].used && set.step(P_RACKSCN) != RS_OFF)
			rackDraw(s);
		else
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
		samplesSinceTick = 0;
		if (core::meter::isBarLine(tick)) {
			if (queued >= 0)
				land(queued);
			else
				chainBar(tick);
			barsSince++;
			int every = kAutoSceneBars[clampi(set.step(P_AUTOSCENE), 0, 5)];
			if (every > 0 && barsSince >= every) {
				barsSince = 0;
				nextVisual(1, false);
			}
		}
		core::GenBar::Kind k;
		int a;
		if (genBar.land(tick, k, a))  // (lot 0812C, gestes, E4)
			genBarLand(k, a);
		picTick(tick);
	}
	void setRunning(bool run) {
		if (run != running) {
			sceneChain.start(sceneNow);
			chainOrigin = -1;
			barsSince = 0;
			if (run) {  // (lot 12) from the picture chosen
				picAt = picBase;
				picWay = 1;
				picFresh = true;
			}
		}
		running = run;
		if (!run && queued >= 0)
			land(queued);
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
	void blankScene(int s) {
		if (s < 0 || s >= kScenes || scene[s].used) return;
		keepText("New scene");
		auto& sc = scene[s];
		sc.used = true;
		std::snprintf(sc.name, sizeof(sc.name), "%s", session::sceneTag(s));
		for (int k = 0; k < P_COUNT; k++) sc.v[k] = set.v[k];
	}
	void storeScene(int s) {
		keep("pattern %s stored", session::sceneTag(s));
		autoScene = -1;  // (corr3) what one sees is what one stores
		luciole::Scene& sc = scene[s];
		char name[9];
		if (sc.used && sc.name[0])
			std::snprintf(name, sizeof(name), "%s", sc.name);
		else
			std::snprintf(name, sizeof(name), "%.6s%s", kVisualNames[clampi(set.step(P_SCENE), 0, SC_COUNT - 1)], session::sceneTag(s));
		sc.used = true;
		std::snprintf(sc.name, sizeof(sc.name), "%s", name);
		for (int k = 0; k < P_COUNT; k++)
			sc.v[k] = set.v[k];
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
	void chainTurn(int enc, int delta, int held) {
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
	void chainCtlText(int c, char* out, size_t size, int held) const {
		int s = held >= 0 ? held : chainEdited();
		if (c == CH_NEXT)
			std::snprintf(out, size, "%s", sceneChain.chained(s) ? session::sceneTag(sceneChain.next(s)) : "--");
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
			sceneChain.link[s] = sceneChain.link[sceneNow];
		}
		else if (!scene[s].name[0])
			std::snprintf(scene[s].name, sizeof(scene[s].name), "LUCI%s", session::sceneTag(s));
		scene[s].used = true;
		for (int k = 0; k < P_COUNT; k++)
			scene[s].v[k] = set.v[k];
		guide.say("PATTERN %s: a copy", session::sceneTag(s));
	}
	uint32_t usedScenes() const {
		uint32_t m = 0;
		for (int i = 0; i < kScenes; i++)
			if (scene[i].used)
				m |= 1u << i;
		return m;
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

	// --- what it hears (audio thread, every sample) ---------------------------------------------
	/// One sample of what LUCIOLE listens to (volts). `have`: a signal source exists.
	/// True: what it hears moved (one sample in sixteen).
	bool process(float l, float r, bool have) {
		listening = have;
		const bool moved = an.process(l, r);
		const double perBeat = 60.0 / (bpm > 1.f ? bpm : 120.f) * sampleRate;
		samplesSinceTick++;
		if (running) {
			const double perTick = perBeat / core::kPPQN;
			double frac = static_cast<double>(samplesSinceTick) / perTick;
			beat = (static_cast<double>(tickNow) + (frac < 1.0 ? frac : 1.0)) / core::kPPQN;
		}
		else  // stopped: at rest at the end of its bar, where every pulse of the beat is 0 (it ran on: a kick nobody played)
			beat = (std::floor(beat * 0.25) + 1.0) * 4.0 - 1e-3;
		if (an.drops != dropsSeen) {
			dropsSeen = an.drops;
			if (set.on(P_DROPSCENE))
				nextVisual(1, false);
			if (picNext() == PN_DROP)
				picStep();
		}
		const uint32_t kicks = link.on || link.noteOn ? link.hit.count : an.kick.count;  // (lot 12) what strikes the image
		if (kicks != picKicks) {
			picKicks = kicks;
			if (picNext() == PN_KICK)
				picStep();
		}
		if (an.snare.count != picSnares) {
			picSnares = an.snare.count;
			if (picNext() == PN_SNARE)
				picStep();
		}
		return moved;
	}
	// --- (lot 0712) MOD 1-4, the routes, CV OUT ----------------------------------------------------
	bool modOn = false;  // a cabled jack has a target, or a route moves something
	/// The controls as they play: MOD and the routes over the hand's (no MOD: the hand's).
	const float* playedV() const { return modOn ? played.v : set.v; }
	/// Every 32 samples (the module, after ModIn::setJacks): the routes' LFO
	/// runs on, then the jacks and the routes over the controls, each kept in
	/// its range, a switch rounded. The image reads `played` at the next Look.
	void modBlock(float dt) {
		mod.lfoNow = routeLfo.advance(dt, bpm);
		modOn = mod.any();
		if (!modOn) {
			for (int k = 0; k < core::kModRoutes; k++)
				mod.routeRef[k] = -1;
			return;
		}
		played = set;
		mod.apply(modTable(), played.v);
		for (int k = 0; k < P_COUNT; k++)
			played.v[k] = clampParam(k, played.v[k]);
		for (int j = 0; j < core::kModIns; j++)
			if (mod.appliedRef[j] >= 0 && mod.appliedRef[j] < P_COUNT)
				mod.modded[j] = played.v[mod.appliedRef[j]];
		for (int k = 0; k < core::kModRoutes; k++)
			if (mod.routeRef[k] >= 0 && mod.routeRef[k] < P_COUNT)
				mod.routeModded[k] = played.v[mod.routeRef[k]];
	}
	/// Every sample, after process(): CV OUT 1-2 (what it hears, the LFO, a control as it plays).
	void cvOutputs() {
		if (mod.a.source[0] == core::CVS_OFF && mod.a.source[1] == core::CVS_OFF) {
			cvOut[0] = cvOut[1] = mod.outVolts[0] = mod.outVolts[1] = 0.f;
			return;
		}
		cvFrame.lfo = mod.lfoNow;
		cvFrame.energy = energy();
		cvFrame.morph = 0.f;
		for (int b = 0; b < B_COUNT; b++)
			cvFrame.natural[NAT_SUB + b] = clampf(an.band[b] * 2.f);  // the band jacks' scale (band * 20 V)
		cvFrame.natural[NAT_KICK] = an.kick.pulse > 0.92f ? 1.f : 0.f;
		cvFrame.natural[NAT_CAISSE] = an.snare.pulse > 0.92f ? 1.f : 0.f;
		cvFrame.natural[NAT_CHARLEY] = an.hat.pulse > 0.85f ? 1.f : 0.f;
		cvFrame.natural[NAT_BRILL] = clampf(an.centroid * 1.5f);
		cvFrame.natural[NAT_MONTEE] = clampf(an.build);
		cvFrame.natural[NAT_DROP] = an.drop > 0.98f ? 1.f : 0.f;
		const core::ModTable& t = modTable();
		const float* v = playedV();
		for (int o = 0; o < core::kCvOuts; o++)
			cvOut[o] = mod.outVolts[o] = mod.cvVolts(o, t, cvFrame, [v](int ref) { return ref >= 0 && ref < P_COUNT ? v[ref] : 0.f; });
	}

	/// The scene `delta` after the one shown (AUTO SCENE, a drop, the arrows).
	void nextVisual(int delta, bool say) {
		const int was = set.step(P_SCENE);
		int s = (was + delta + SC_COUNT) % SC_COUNT;
		if (!say && s == SC_IMAGE && shelf.count.load(std::memory_order_relaxed) == 0)  // (lot 12) by itself, only with a picture
			s = (s + (delta < 0 ? -1 : 1) + SC_COUNT) % SC_COUNT;
		if (say)
			autoScene = -1;  // (corr3) the hand's
		else {
			if (was != autoScene)
				handScene = was;
			autoScene = s;
		}
		setValue(P_SCENE, static_cast<float>(s));
		if (say)
			guide.say("SCENE %s", kVisualNames[s]);
	}
	/// The events fall when let go (a short tail, the image eases out).
	void advance(float dt) {
		guide.advance(dt);
		undo.advance(dt);
		const float fall = std::exp(-dt / 0.08f);
		for (int e = 0; e < EV_COUNT; e++)
			if (!evHeld[e] && !evLatch[e])
				evLevel[e] = evLevel[e] < 0.002f ? 0.f : evLevel[e] * fall;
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
	double barNumber = 0.0;  // (corr3) the bar that plays, or the last one
	/// What the image reads: the controls, what it hears, the clock (the back buffer, then swapped).
	void publishLook(float rackE) {
		int back = 1 - lookFront.load(std::memory_order_relaxed);
		Look& k = look[back];
		std::memcpy(k.v, playedV(), sizeof(k.v));  // (lot 0712) as they play (MOD)
		for (int b = 0; b < B_COUNT; b++) {
			k.band[b] = an.band[b];
			k.bandSlow[b] = an.bandSlow[b];
		}
		k.kick = an.kick.pulse;
		k.snare = an.snare.pulse;
		k.hat = an.hat.pulse;
		k.kicks = an.kick.count;
		k.snares = an.snare.count;
		k.hats = an.hat.count;
		k.drops = an.drops;
		k.centroid = an.centroid;
		k.build = an.build;
		k.drop = an.drop;
		k.level = an.level;
		k.beat = beat;
		if (running) {  // (corr3) in the rack's meter
			const core::meter::State m = core::meter::current();
			const double at = beat * core::kPPQN, tpb = m.ticksPerBar(), in = at - m.barStartD(at);
			barNumber = static_cast<double>(m.originBar) + std::floor((at - static_cast<double>(m.origin)) / tpb);
			k.barPhase = static_cast<float>(in / tpb);
			k.barBeat = in / core::kPPQN;
			const core::meter::Def& d = core::meter::def(m.id);
			double from = 0.0, to = tpb;
			for (int b = 0; b < d.beats; b++) {
				const double t = d.beatAt[b] * core::meter::kStepTicks;
				if (t <= in)
					from = t;
				else {
					to = t;
					break;
				}
			}
			k.beatPhase = static_cast<float>((in - from) / (to - from));
		}
		else {  // at rest at the end of the bar: every pulse of the beat is 0
			k.barPhase = 0.9997f;
			k.beatPhase = 0.999f;
			k.barBeat = 0.0;
		}
		k.barNumber = barNumber;
		k.bpm = bpm;
		k.running = running;
		k.root = root;
		k.keyRgb = keyRgb;
		k.minor = minor;
		for (int e = 0; e < EV_COUNT; e++)
			k.ev[e] = evLevel[e];
		const int base = static_cast<int>(std::lround(k.v[P_PIC]));  // (lot 12) MOD, or Rack, chose another
		if (base != picBase) {
			picBase = picAt = base;
			picWay = 1;
		}
		k.picture = picShown();
		k.energy = energy();
		k.rackEnergy = rackE;
		k.serial = ++lookSerial;
		k.listening = listening;
		for (int m = 0; m < kMachines; m++)  // (lot mot5)
			k.mach[m] = mach[m];
		k.linkOn = link.on || link.noteOn;
		k.link = link.level;
		k.strike = link.hit.pulse;
		k.linkHits = link.hit.count;
		k.note = link.note;
		k.noteOn = link.noteOn;
		lookFront.store(back, std::memory_order_release);
	}
	const Look& front() const { return look[lookFront.load(std::memory_order_acquire)]; }

	// --- GEN and MUTATE ------------------------------------------------------------------------
	struct Rng {
		uint32_t s = 1;
		uint32_t next() {
			s ^= s << 13;
			s ^= s >> 17;
			s ^= s << 5;
			return s;
		}
		float uni() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
		int pick(int n) { return n > 0 ? static_cast<int>(next() % static_cast<uint32_t>(n)) : 0; }
	};
	Rng rng() {
		genSeed = genSeed * 1664525u + 1013904223u;
		Rng r;
		r.s = genSeed ? genSeed : 1u;
		r.next();
		return r;
	}
	/// A new image in style `st`: a scene of the style, a palette, the moves, a routing.
	void gen(int st, uint32_t seedOverride = 0) {
		if (seedOverride)
			genSeed = seedOverride;
		Rng r = rng();
		const StyleDef& d = styleDef(st);
		float* v = set.v;
		auto range = [&](float lo, float hi) { return lo + (hi - lo) * r.uni(); };
		v[P_SCENE] = d.scenes[r.pick(6)];
		v[P_VARIANT] = static_cast<float>(r.pick(4));
		v[P_ZOOM] = range(0.2f, 0.8f);
		v[P_SPEED] = range(d.speedLo, d.speedHi);
		v[P_SYM] = d.syms[r.pick(3)];
		v[P_DETAIL] = range(0.3f, 0.9f);
		v[P_WARP] = range(0.1f, 0.3f + 0.5f * d.react);
		v[P_FEEDBACK] = range(d.fbLo, d.fbHi);
		v[P_PALETTE] = d.palettes[r.pick(4)];
		v[P_HUE] = r.uni();
		v[P_SPREAD] = range(0.3f, 0.8f);
		v[P_SAT] = range(0.55f, 1.f);
		v[P_CONTRAST] = range(0.4f, 0.7f);
		v[P_HUEBEAT] = r.uni() < 0.3f ? range(0.2f, 1.f) : 0.f;
		v[P_BEATSYNC] = range(0.2f, 0.4f + 0.6f * d.react);
		v[P_ROTATE] = r.uni() < 0.5f ? 0.f : range(-0.5f, 0.5f);
		v[P_SHAKE] = range(0.f, 0.5f * d.react);
		v[P_FLOW] = range(0.1f, 0.7f);
		v[P_TRAIL] = range(0.4f, 0.9f);
		v[P_ZOOMBEAT] = range(0.f, 0.6f * d.react);
		v[P_BARKICK] = range(0.f, 0.6f);
		v[P_DEPTH] = range(0.4f, 0.5f + 0.5f * d.react);
		// (lot mot5) The light and the change of scene.
		v[P_GLOW] = d.glow + range(-0.2f, 0.25f);
		v[P_RELIEF] = d.relief + range(-0.2f, 0.25f);
		v[P_TRZOOM] = r.uni() < 0.4f ? 0.f : d.tunnel + range(-0.25f, 0.25f);
		v[P_TRTURN] = r.uni() < 0.65f ? 0.f : range(-0.35f, 0.35f);
		v[P_CHROMA] = d.prism + range(-0.15f, 0.2f);
		v[P_GRAIN] = d.grain + range(-0.1f, 0.1f);
		v[P_FADE] = range(0.2f, 0.75f - 0.3f * d.react);
		v[P_TRANSIT] = r.uni() < 0.6f ? d.transit : static_cast<float>(r.pick(TR_COUNT));
		// The routing: the four usual sources, one sometimes swapped; 1-3 cells a row.
		for (int k = 0; k < kRoutes; k++)
			v[P_SRC1 + k] = static_cast<float>(kDefSrc[k]);
		if (r.uni() < 0.5f) {
			static const int extra[4] = {SRC_CAISSE, SRC_CHARLEY, SRC_BRILL, SRC_MONTEE};
			v[P_SRC1 + 2 + r.pick(2)] = static_cast<float>(extra[r.pick(4)]);
		}
		for (int k = 0; k < kRoutes * D_COUNT; k++)
			v[P_CELL + k] = 0.f;
		for (int row = 0; row < kRoutes; row++) {
			int cells = 1 + r.pick(3);
			for (int c = 0; c < cells; c++)
				v[cellParam(row, r.pick(D_COUNT))] = range(0.25f, 0.4f + 0.6f * d.react);
		}
		genLoop(r, st);
		for (int k = 0; k < P_COUNT; k++)
			v[k] = clampParam(k, v[k]);
		genStyle = st;
		dirty = true;
	}
	/// (lot 12) GEN: the loop in the way of the style, and the pictures when there are some.
	void genLoop(Rng& r, int st) {
		const LoopStyle& l = loopStyle(st);
		const StyleDef& d = styleDef(st);
		float* v = set.v;
		auto range = [&](float lo, float hi) { return lo + (hi - lo) * r.uni(); };
		auto both = [&](float most) { return (r.uni() < 0.5f ? -1.f : 1.f) * most * range(0.35f, 1.f); };
		for (int k = P_PICLOOP; k <= P_LCELL_END; k++)
			v[k] = param(k).def;
		const bool moves = r.uni() < l.often;
		if (moves) {
			v[P_FEEDBACK] = std::max(v[P_FEEDBACK], range(0.72f, 0.96f));  // a loop is seen when it lasts
			if (r.uni() < 0.7f)
				v[P_TRZOOM] = (r.uni() < 0.25f ? -1.f : 1.f) * l.zoom * range(0.35f, 1.f);
			if (r.uni() < 0.5f)
				v[P_TRTURN] = both(l.turn);
			if (r.uni() < 0.4f)
				v[r.uni() < 0.5f ? P_LPX : P_LPY] = both(l.slide);
			if (r.uni() < 0.6f)
				v[P_LPHUE] = both(l.hue);
			if (r.uni() < 0.5f)
				v[P_LPWARP] = both(l.warp);
			if (r.uni() < 0.7f)
				v[P_LPSHARP] = l.sharp + range(-0.2f, 0.2f);
			if (r.uni() < 0.5f)
				v[P_LPSAT] = range(-0.08f, 0.25f);
			v[P_LPMIX] = l.mix[r.pick(3) == 2 ? 1 : 0];
			v[P_LPEDGE] = r.uni() < 0.7f ? l.edge : static_cast<float>(r.pick(LE_COUNT));
			if (r.uni() < 0.45f)
				v[P_LPTIME] = l.echo;
			if (r.uni() < 0.25f)
				v[P_LPHOLD] = range(0.3f, 0.9f);
			if (r.uni() < 0.35f) {
				v[P_LPIN] = range(0.3f, 0.9f);
				v[P_LPHOLD] = std::max(v[P_LPHOLD], range(0.2f, 0.7f));
			}
			if (v[P_LPMIX] == LM_ADD || v[P_LPMIX] == LM_SCREEN) {  // these two pile up: less of the scene, more edge
				v[P_LPIN] = std::min(v[P_LPIN], range(0.25f, 0.45f));
				v[P_LPSHARP] = std::max(v[P_LPSHARP], range(0.25f, 0.6f));
			}
			else if (v[P_LPHOLD] > 0.f)  // what lasts needs edges, or it ends as flat colours
				v[P_LPSHARP] = std::max(v[P_LPSHARP], range(0.2f, 0.5f));
			if (r.uni() < 0.15f)
				v[P_LPSYM] = d.syms[r.pick(3)];
			for (int n = 1 + r.pick(3); n > 0; n--)
				v[loopCell(r.pick(kRoutes), r.pick(L_IMAGE))] = range(0.2f, 0.35f + 0.45f * d.react);
		}
		const int n = shelf.count.load(std::memory_order_relaxed);
		if (n > 0 && r.uni() < 0.6f) {
			v[P_PIC] = static_cast<float>(r.pick(n));
			static const uint8_t next[] = {PN_HAND, PN_BARS4, PN_BARS2, PN_BAR, PN_BEATS2, PN_SNARE, PN_KICK, PN_BEAT};
			v[P_PICNEXT] = next[r.pick(3 + static_cast<int>(5.f * d.react))];
			v[P_PICORDER] = static_cast<float>(r.pick(PO_COUNT));
			v[P_PICFADE] = range(0.f, 0.6f - 0.5f * d.react);
			const int how = r.pick(5);
			if (how < 2) {
				v[P_SCENE] = SC_IMAGE;
				if (moves) {  // it covers everything: the loop shows where it lets it
					const bool key = r.uni() < 0.4f;
					if (key)
						v[P_LPMIX] = LM_KEY;
					v[P_LPIN] = key ? range(0.75f, 1.f) : range(0.3f, 0.6f);
					v[P_LPHOLD] = range(0.2f, 0.7f);
					v[P_LPSHARP] = std::max(v[P_LPSHARP], range(0.2f, 0.5f));
				}
			}
			if (how == 0 || how == 2)
				v[P_PICLOOP] = range(0.35f, 0.9f);
			if (how == 3)
				v[P_PICTINT] = range(0.5f, 1.f);
			if (how == 2 || how == 4)
				v[P_PICWARP] = range(0.25f, 0.8f);
			if (r.uni() < 0.5f)
				v[P_PICPAL] = range(0.5f, 1.f);
			if (v[P_PICLOOP] > 0.f)
				v[loopCell(r.pick(kRoutes), L_IMAGE)] = range(0.2f, 0.7f);
		}
		picFresh = true;
		// Two scenes at once, now and then: another of the style.
		for (int k = P_SCENEB; k <= P_ABMOVE; k++)
			v[k] = param(k).def;
		if (r.uni() < 0.15f + 0.2f * d.react) {
			const int b = d.scenes[r.pick(6)];
			if (b != static_cast<int>(v[P_SCENE])) {
				v[P_SCENEB] = static_cast<float>(b + 1);
				v[P_VARIANTB] = static_cast<float>(r.pick(4));
				v[P_ABHOW] = static_cast<float>(1 + r.pick(AH_COUNT - 1));
				v[P_AB] = range(0.3f, 0.65f);
				if (r.uni() < 0.4f) {
					v[P_ABMOVE] = static_cast<float>(1 + r.pick(AM_COUNT - 1));
					v[P_AB] = range(0.f, 0.35f);
				}
			}
		}
	}
	/// (lot 12) MUTATE: two or three controls of the loop move, sometimes how it mixes, a cell of its matrix, the picture.
	void mutateLoop(Rng& r) {
		float* v = set.v;
		static const int of[] = {P_TRTURN, P_LPX, P_LPY, P_LPWARP, P_LPHUE, P_LPSAT, P_LPSHARP};
		for (int n = 1 + r.pick(3); n > 0; n--) {
			const int id = of[r.pick(static_cast<int>(sizeof(of) / sizeof(of[0])))];
			v[id] = clampParam(id, v[id] * 0.85f + 0.3f * (r.uni() * 2.f - 1.f));
		}
		if (r.uni() < 0.15f)
			v[P_LPMIX] = static_cast<float>(r.pick(LM_COUNT));
		if (r.uni() < 0.15f)
			v[P_LPEDGE] = static_cast<float>(r.pick(LE_COUNT));
		if (r.uni() < 0.35f) {
			const int c = loopCell(r.pick(kRoutes), r.pick(picUsed() ? static_cast<int>(L_COUNT) : static_cast<int>(L_IMAGE)));
			v[c] = v[c] > 0.f ? (r.uni() < 0.3f ? 0.f : clampParam(c, v[c] + 0.2f * (r.uni() * 2.f - 1.f))) : 0.2f + 0.4f * r.uni();
		}
		static const int doses[] = {P_PICLOOP, P_PICWARP, P_PICTINT, P_PICPAL};
		for (int id : doses)
			if (v[id] > 0.f)
				v[id] = clampParam(id, v[id] + 0.25f * (r.uni() * 2.f - 1.f));
		if (set.step(P_SCENEB) > 0) {
			v[P_AB] = clampParam(P_AB, v[P_AB] + 0.3f * (r.uni() * 2.f - 1.f));
			if (r.uni() < 0.25f)
				v[P_VARIANTB] = static_cast<float>(r.pick(4));
			if (r.uni() < 0.25f)
				v[P_ABHOW] = static_cast<float>(r.pick(AH_COUNT));
		}
		const int n = shelf.count.load(std::memory_order_relaxed);
		if (n > 1 && picUsed() && r.uni() < 0.35f)
			picGo((picShown() + 1 + r.pick(n - 1)) % n);
	}
	/// (lot 0812F, scenes) The rack's GEN into pattern `s` that does not play
	/// (Session, a scene held + Shift + New): a new image in style `st` drawn
	/// over what that pattern holds (an empty one: over what plays); written
	/// at once, never shown; one entry of Undo. What plays is not touched
	/// (nor its anchor). False: `s` plays.
	float intoLive[P_COUNT] = {};
	bool genInto(int s, int st, uint32_t seed) {
		if (s < 0 || s >= kScenes || s == sceneNow || st < 0 || st >= GS_COUNT)
			return false;
		keep("rack GEN > %s", session::sceneTag(s));
		luciole::Scene& sc = scene[s];
		std::memcpy(intoLive, set.v, sizeof(intoLive));
		const bool wasDirty = dirty;
		if (sc.used)
			for (int k = 0; k < P_COUNT; k++)
				if (!machineOnly(k))
					set.v[k] = clampParam(k, sc.v[k]);
		gen(st, seed);
		if (!sc.used)
			std::snprintf(sc.name, sizeof(sc.name), "%.5s%s", kGenNames[st], session::sceneTag(s));
		sc.used = true;
		for (int k = 0; k < P_COUNT; k++)
			sc.v[k] = set.v[k];
		std::memcpy(set.v, intoLive, sizeof(intoLive));  // what plays, as it was
		dirty = wasDirty;
		guide.say("GEN %.8s > %s (not shown)", kGenNames[st], session::sceneTag(s));
		return true;
	}
	void genPress(int st) {
		if (st < 0 || st >= GS_COUNT)
			return;
		keepText("GEN");
		gen(st);
		anchorTake();  // (lot 0812C, gestes, E3) the GEN is the anchor
		guide.say("GEN %.14s: %.14s", kGenNames[st], kVisualNames[clampi(set.step(P_SCENE), 0, SC_COUNT - 1)]);
	}
	void mutate() {
		Rng r = rng();
		float* v = set.v;
		static const int moving[] = {P_ZOOM, P_SPEED, P_DETAIL, P_WARP, P_FEEDBACK, P_HUE, P_SPREAD, P_SAT, P_FLOW, P_TRAIL, P_ZOOMBEAT, P_ROTATE,
		                             P_GLOW, P_RELIEF, P_TRZOOM, P_CHROMA};  // the scene and the palette stay: the same idea
		for (int id : moving) {
			const ParamDef& d = param(id);
			v[id] = clampParam(id, v[id] + (d.max - d.min) * 0.12f * (r.uni() * 2.f - 1.f));
		}
		if (r.uni() < 0.35f)
			v[P_VARIANT] = static_cast<float>(r.pick(4));
		if (r.uni() < 0.5f) {  // one cell of the matrix moves
			int c = P_CELL + r.pick(kRoutes * D_COUNT);
			v[c] = v[c] > 0.f ? (r.uni() < 0.3f ? 0.f : clampParam(c, v[c] + 0.2f * (r.uni() * 2.f - 1.f))) : 0.3f + 0.4f * r.uni();
		}
		mutateLoop(r);
		dirty = true;
	}
	void mutatePress() {
		keepText("MUTATE");
		if (!anchored)
			anchorTake();  // (lot 0812C, gestes, E3) what played before the first MUTATE
		mutate();
		guide.say("MUTATE  Delete+New=back");
	}
	// (lot 0812C, gestes, E3) Delete + New = back to the anchor (the last GEN, or
	// what played before the first MUTATE), as every machine; it was an Undo.
	// The machine's own controls (as a pattern recall) stay the hand's.
	float anchorV[P_COUNT] = {};
	std::atomic<bool> anchored{false};  // (its page reads it)
	void anchorTake() {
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
		keepText("back to the anchor");
		for (int k = 0; k < P_COUNT; k++)
			if (!machineOnly(k))
				set.v[k] = clampParam(k, anchorV[k]);
		dirty = true;
		guide.say("LUCIOLE: back to the anchor");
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
	static constexpr int kSceneRow = 7, kEventRow = 6, kPaletteRow = 5, kSymRow = 4;
	/// (lot mot5) Shift + a pad of the scenes: the next one of its column (the first is the
	/// tap's), of the palettes: the second row and back.
	int sceneBehind(int col) const {
		const int sc = clampi(set.step(P_SCENE), 0, SC_COUNT - 1);
		if (sc % kSceneCols != col)
			return col + kSceneCols;
		return sc + kSceneCols < SC_COUNT ? sc + kSceneCols : col;  // (lot 12) twenty-five: IMAGE after KALEIDO
	}
	int paletteBehind(int col) const { return set.step(P_PALETTE) == col + 8 ? col : col + 8; }
	static int routeOfRow(int row) { return row >= 0 && row < kRoutes ? kRoutes - 1 - row : -1; }
	void padDown(int row, int col, int vel) {
		if (newHeld && (row == 0 || (row == 2 && genPager.styleAtRow3(col, GS_COUNT) >= 0))) {  // (lot 1212 styles) row 3: the page after
			newUsed = true;
			int st = row == 2 ? genPager.styleAtRow3(col, GS_COUNT) : genPager.styleAt(col, GS_COUNT);
			if (st >= 0)
				genAsk(st);  // (lot 0812C, gestes, E4) on the bar
			return;
		}
		if (newHeld)
			newUsed = true;  // (uifin) New held + another pad: the pad's gesture, no MUTATE at New's release (as SEVE)
		if (cvPage() && row == core::kModPadRow) {  // (lot 0712) the jacks' LEARN pads
			modPadDown(col);
			return;
		}
		if (row == kSceneRow) {
			keepText("scene");
			const int sc = clampi(set.step(P_SCENE), 0, SC_COUNT - 1);
			if (shift) {  // (lot mot5) the scene behind the pad
				const int to = sceneBehind(col);
				setValue(P_SCENE, static_cast<float>(to));
				guide.say("SCENE %s", kVisualNames[to]);
			}
			else if (sc % kSceneCols == col) {
				setValue(P_VARIANT, static_cast<float>((set.step(P_VARIANT) + 1) % 4));
				guide.say("%s variant %d", kVisualNames[sc], set.step(P_VARIANT) + 1);
			}
			else {
				setValue(P_SCENE, static_cast<float>(col));
				guide.say("SCENE %s", kVisualNames[col]);
			}
			return;
		}
		if (row == kEventRow) {
			if (shift) {
				evLatch[col] = !evLatch[col];
				evLevel[col] = evLatch[col] ? (vel > 0 ? 0.3f + 0.7f * static_cast<float>(vel) / 127.f : 1.f) : 0.f;
				guide.say("%s %s", kEventNames[col], evLatch[col] ? "LATCHED" : "off");
				return;
			}
			evHeld[col] = true;
			evLevel[col] = 0.3f + 0.7f * static_cast<float>(vel) / 127.f;
			return;
		}
		if (row == kPaletteRow) {
			keepText("palette");
			const int to = shift ? paletteBehind(col) : col;  // (lot mot5) Shift: the second row
			setValue(P_PALETTE, static_cast<float>(to));
			guide.say(to == PL_GAMME ? "PALETTE GAMME: Core's scale" : "PALETTE %s", kPaletteNames[to]);
			return;
		}
		if (row == kSymRow) {
			keepText("symmetry");
			setValue(P_SYM, static_cast<float>(col));
			guide.say("SYMMETRY %d", kSymValues[col]);
			return;
		}
		int r = routeOfRow(row);
		if (r < 0)
			return;
		if (picturePads()) {  // (lot 12)
			picturePad(r * push::kPadCols + col);
			return;
		}
		if (mixPads()) {
			mixPad(r * push::kPadCols + col);
			return;
		}
		if (shift) {
			keepText("source");
			setValue(P_SRC1 + r, static_cast<float>(col));
			guide.say("ROW %d listens to %s", r + 1, kSourceNames[col]);
			return;
		}
		cellHeld = r * D_COUNT + col + (loopPads() ? kCells : 0);
		cellTurned = false;
	}
	void padUp(int row, int col) {
		if (row == kEventRow) {
			evHeld[col] = false;
			return;
		}
		int r = routeOfRow(row);
		if (r < 0 || cellHeld < 0 || cellHeld % kCells != r * D_COUNT + col)
			return;
		const int cell = cellHeld, id = idOfCell(cell);
		cellHeld = -1;
		if (cellTurned)
			return;
		keepText("route");
		if (set.v[id] > 0.f) {
			cellMemory[cell] = set.v[id];
			setValue(id, 0.f);
			guide.say("%.13s > %.13s off", kSourceNames[clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)], destOfCell(cell));
		}
		else {
			setValue(id, cellMemory[cell]);
			guide.say("%.13s > %.13s %d%%", kSourceNames[clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)], destOfCell(cell),
			          static_cast<int>(std::lround(set.v[id] * 100.f)));
		}
	}
	void padPressure(int row, int col, int value) {
		if (row == kEventRow && evHeld[col])
			evLevel[col] = 0.31f + 0.69f * static_cast<float>(value) / 127.f;  // (corr3) over 0.3: a light finger let FREEZE go
	}

	// --- events ------------------------------------------------------------------------------
	void onEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, shift);
		switch (e.type) {
			case T::PadDown: padDown(e.row, e.col, e.value); break;
			case T::PadUp: padUp(e.row, e.col); break;
			case T::PadPressure: padPressure(e.row, e.col, e.value); break;
			case T::ChannelPressure:  // (corr3) the Push as it opens: one pressure for all
				for (int c = 0; c < EV_COUNT; c++)
					padPressure(kEventRow, c, e.value);
				break;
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
				if (cvPage()) {  // (lot 0712) CV IN / CV OUT: the jacks
					modEncoder(i, e.delta);
					break;
				}
				if (cellHeld >= 0) {  // a cell held: any encoder = how much
					int id = idOfCell(cellHeld);
					if (!cellTurned)
						keepText("route amount");
					cellTurned = true;
					turn(id, e.delta, shift);
					guide.say("ROW %d > %s %d%%", cellHeld % kCells / D_COUNT + 1, destOfCell(cellHeld), static_cast<int>(std::lround(set.v[id] * 100.f)));
					break;
				}
				if (devPage > 0 && devPage < DP_COUNT && kPageSlots[devPage][i] == X_AUTOSTORE) {
					keepText("AUTO STORE");
					autoStore = e.delta > 0;
					guide.say("AUTO STORE %s", autoStore ? "on: left = kept" : "off");
					break;
				}
				int id = encoderParam(i);
				if (id < 0)
					break;
				// (lot 0712) LIVE learn (a tab's control), then MOD learn or MOD held: the value does not move.
				if (devPage > 0 && liveSet.learning >= 0 && liveLearn(id))
					break;
				if (mod.learning >= 0 && mod.learnWants(modTable(), id)) {
					if (!mod.gesture())
						keepText("MOD learn");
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
				sayValue(id);
				break;
			}
			case T::EncoderTouch: {
				int i = static_cast<int>(e.encoder);
				if (i < push::kEncoders) {
					liveTouch(i, e.down);  // (lot 0712)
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
		if (id >= P_CELL && id < P_PALETTE)
			guide.say("ROW %d > %s %s", (id - P_CELL) / D_COUNT + 1, kDestNames[(id - P_CELL) % D_COUNT], buf);
		else if (id >= P_LCELL && id <= P_LCELL_END)
			guide.say("ROW %d > %s %s", (id - P_LCELL) / L_COUNT + 1, kLoopDestLabels[(id - P_LCELL) % L_COUNT], buf);
		else if (id == P_PIC)
			guide.say("PICTURE %d OF %d", picShown() + 1, shelf.count.load(std::memory_order_relaxed));
		else
			guide.say("%s %s", param(id).shortName, buf);
	}
	void button(push::Button b, bool down) {
		using B = push::Button;
		switch (b) {
			case B::Shift: shift = down; break;
			case B::Delete: deleteHeld = down; break;
			case B::Duplicate: duplicateHeld = down; break;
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
					guide.say("New: up=MUTATE rows 1,3=GEN");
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
				switch (b) {
					case B::Note:
					case B::Clip: devicePage(0); break;
					case B::Undo: undoPress(shift); break;
					case B::Left:
					case B::Right:
						if (newHeld)
							newUsed = true;  // (uifin) the arrow, no MUTATE at New's release (the sixteen styles: rows 1 and 3)
						keepText("scene");
						nextVisual(b == B::Right ? 1 : -1, true);
						break;
					default: break;
				}
				break;
		}
	}
	void releaseAll() {
		shift = deleteHeld = duplicateHeld = false;
		touched = -1;
		newHeld = false;
		cellHeld = -1;
		liveSet.learning = -1;  // (lot 0712)
		liveSet.untouch();
		mod.learning = -1;
		for (bool& d : sceneDown)
			d = false;
		for (int e = 0; e < EV_COUNT; e++)
			evHeld[e] = false;
		stripTouched = false;
		guide.release();
	}
	void rackEnergy(float offset) { rackOffset = offset < -1.f ? -1.f : (offset > 1.f ? 1.f : offset); }

	// --- (lot 0712) MOD: CV IN / CV OUT (the jacks' pages, as LIANE) ---------------------------------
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
				dirty = true;  // the amounts are Rack params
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
			keepText("MOD jack cleared");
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
	/// The panel's menus of the jacks and "Modulate by" (UI thread asks), on the audio thread.
	void takeJackAsk() {
		int slot, index;
		if (!mod.takeAsk(slot, index))
			return;
		if (slot < core::kModSlots || mod.gestureKeep())
			keepText("MOD jack");
		mod.applyAsk(slot, index, modTable());
	}

	// --- (lot 0712) the LIVE page: the eight encoders of Note ------------------------------------------
	bool livePage() const { return devPage == 0; }
	int liveParam(int i) const {
		if (i < 0 || i >= core::kLiveAll)
			return -1;
		const core::ModTarget* m = liveSet.targetOf(modTable(), i);
		if (m)
			return m->ref;
		return i < push::kEncoders ? kPageSlots[0][i] : -1;
	}
	void liveOwnName(int i, char* out, size_t size) const {
		int id = i >= 0 && i < push::kEncoders ? kPageSlots[0][i] : -1;
		std::snprintf(out, size, "%s", id >= 0 ? param(id).shortName : "--");
	}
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
		else if (i < push::kEncoders)
			liveOwnName(i, name, ns);
		else
			std::snprintf(name, ns, "--");
		if (id >= 0 && id < P_COUNT)
			valueShown(id, value, vs);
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
	/// A control's value as the display writes it: "~" and the value it plays at while MOD moves it.
	void valueShown(int id, char* out, size_t size) const {
		if (id == P_PIC) {  // (lot 12) the one shown, of how many
			const int n = shelf.count.load(std::memory_order_relaxed);
			if (n > 0)
				std::snprintf(out, size, "%d/%d", picShown() + 1, n);
			else
				std::snprintf(out, size, "none");
			return;
		}
		float v = set.v[id];
		bool modded = modOn && mod.modulated(modTable(), id, v);
		char buf[24];
		valueText(id, v, buf, sizeof(buf));
		std::snprintf(out, size, "%s%s", modded ? "~" : "", buf);
	}

	// --- (lot 0712) the editor of the panel -----------------------------------------------------------
	int takeEditorAsks() {
		core::EditAsk e;
		int n = 0;
		while (editor.take(e)) {
			editorAsk(e);
			n++;
		}
		return n;
	}
	void editorAsk(const core::EditAsk& e) {
		switch (e.op) {
			case core::EA_SET:
				if (e.a < 0 || e.a > kEditAutoStore)
					break;
				keepGesture(e.gesture, e.a < P_COUNT ? param(e.a).shortName : "AUTO STORE");
				if (e.a == kEditAutoStore)
					autoStore = e.v > 0.5f;
				else if (e.a == P_PIC)
					picGo(clampi(static_cast<int>(std::lround(e.v)), 0, std::max(0, shelf.count.load(std::memory_order_relaxed) - 1)));
				else
					setValue(e.a, e.v);
				break;
			case core::EA_END: undo.endGesture(-1); break;
			case core::EA_UNDO: undoPress(e.a != 0); break;
			case core::EA_MODAMT:
				if (e.a >= 0 && e.a < core::kModIns) {
					keepGesture(510 + e.a, "MOD amount");
					mod.a.amount[e.a] = e.v < -1.f ? -1.f : (e.v > 1.f ? 1.f : e.v);
					dirty = true;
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
				if (e.a == PA_EVENT)
					eventDo(e.b & 7, e.b >> 3);
				else
					panelAction(e.a);
				break;
			default: break;
		}
	}
#ifdef PUSHRACK_APP
	// (app) What the panel has no knob for (core/AppMore.hpp): the style of the next GEN.
	enum MoreSet { MS_STYLE };
	void appMore(appcore::MoreList& l) const {
		l.list("STYLE", "Style", MS_STYLE, GS_COUNT, kGenNames, GS_FORET, [this] { return genStyle; });
	}
	void appMoreSet(int k, float v) {
		if (k == MS_STYLE)  // what the next GEN makes: no Undo, as its page of styles on the Push
			genStyle = clampi(static_cast<int>(std::lround(v)), 0, GS_COUNT - 1);
	}
#endif
	/// (app) An event with the mouse, as its pad.
	void eventDo(int ev, int how) {
		if (ev < 0 || ev >= EV_COUNT)
			return;
		if (how == 2) {
			evLatch[ev] = !evLatch[ev];
			evLevel[ev] = evLatch[ev] ? 1.f : 0.f;
			guide.say("%s %s", kEventNames[ev], evLatch[ev] ? "LATCHED" : "off");
			return;
		}
		evHeld[ev] = how == 1;
		if (how == 1)
			evLevel[ev] = 1.f;
	}
	/// The panel's buttons: the same functions as the Push's.
	void panelAction(int a) {
		if (a >= PA_GEN && a < PA_GEN + GS_COUNT)
			genAsk(a - PA_GEN);  // (corr3) on the bar line while it runs, as New
		else if (a == PA_MUTATE)
			mutateAsk();
		else if (a == PA_USER_SAVE)
			userSaveAsked = true;
		else if (a == PA_SCENE_BACK || a == PA_SCENE_NEXT) {
			keepText("scene");
			nextVisual(a == PA_SCENE_NEXT ? 1 : -1, true);
		}
		else if (a == PA_PIC_OPEN)
			openAsked.store(true, std::memory_order_release);
		else if (a == PA_PIC_NEXT)
			picturePad((picShown() + 1) % std::max(1, shelf.count.load(std::memory_order_relaxed)));
		else if (a == PA_ANCHOR)
			anchorPress();
	}
	/// What the panel reads (about 30 times a second, the audio thread): no allocation.
	void publishEditor() {
		for (int id = 0; id < P_COUNT; id++)
			editor.show(id, id == P_PIC ? static_cast<float>(picShown()) : set.v[id]);
		editor.show(kEditAutoStore, autoStore ? 1.f : 0.f);
		editor.pushPage.store(devPage, std::memory_order_relaxed);
		editor.pushElement.store(0, std::memory_order_relaxed);
		for (int g = 0; g < GS_COUNT; g++)
			editor.showAction(PA_GEN + g, genStyle == g ? 1 : 0);
		for (int i = 0; i < kScenes; i++)
			editor.showChain(i, sceneChain.next(i));
		mod.publish();
	}

	// --- Browse: the styles of GEN, then the patterns -------------------------------------------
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
		if (page < core::StylePager::pages(GS_COUNT))
			std::snprintf(out, size, "%s", "GEN: a style, a new image");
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
		std::snprintf(userName, sizeof(userName), "%s", sceneNow >= 0 ? scene[sceneNow].name : kGenNames[genStyle]);
	}
	void userApply() {
		keepText("user image loaded");
		autoScene = rackShown = -1;  // (corr3)
		for (int k = 0; k < P_COUNT; k++)
			if (!machineOnly(k))
				set.v[k] = userIn.v[k];
		sceneNow = -1;
		dirty = true;
		guide.say("USER image: hold empty = keep");
	}

	// --- the Push view -------------------------------------------------------------------------
	void renderPads(core::Canvas& cv) const {
		const Look& k = look[lookFront.load(std::memory_order_relaxed)];
		double f = running ? beat - std::floor(beat) : 0.0;  // stopped: the scene's pad stays lit
		const float pulse = static_cast<float>((1.0 - f) * (1.0 - f));
		const int sc = clampi(set.step(P_SCENE), 0, SC_COUNT - 1), pl = clampi(set.step(P_PALETTE), 0, PL_COUNT - 1);
		for (int c = 0; c < push::kPadCols; c++) {
			// (lot mot5) Shift held: what the pads would give.
			if (shift)
				cv.setPad(kSceneRow, c, c == sc % kSceneCols && pulse > 0.5f ? PushColor::White : sceneColor(sceneBehind(c)));
			else
				cv.setPad(kSceneRow, c, c == sc % kSceneCols ? (pulse > 0.5f ? PushColor::White : push::light(sceneColor(sc))) : push::dim(sceneColor(c)));
			cv.setPad(kEventRow, c, evLevel[c] > 0.05f ? shade(eventColor(c), 0.45f + 0.55f * evLevel[c]) : push::dark(eventColor(c)));
			cv.setPad(kPaletteRow, c, shift ? paletteColor(paletteBehind(c)) : c == pl % 8 ? push::light(paletteColor(pl)) : push::dark(paletteColor(c)));
			cv.setPad(kSymRow, c, c == set.step(P_SYM) ? PushColor::SkyLight : (c <= set.step(P_SYM) ? PushColor::SkyDark : PushColor::Off));
		}
		const bool pics = picturePads(), loop = loopPads();  // (lot 12)
		const int count = shelf.count.load(std::memory_order_relaxed), shownPic = picShown();
		for (int row = 0; row < kRoutes; row++) {
			int r = routeOfRow(row);
			if (mixPads()) {
				for (int c = 0; c < push::kPadCols; c++) {
					const int i = r * push::kPadCols + c;
					cv.setPad(row, c, i == kOffPad ? PushColor::RedDark : i >= SC_COUNT ? PushColor::Off : set.step(P_SCENEB) == i + 1 ? (pulse > 0.5f ? PushColor::White : push::light(sceneColor(i)))
					                  : push::dark(sceneColor(i)));
				}
				continue;
			}
			if (pics) {
				for (int c = 0; c < push::kPadCols; c++) {
					const int i = r * push::kPadCols + c;
					const uint32_t rgb = shelf.rgb[i].load(std::memory_order_relaxed);  // 0: not read yet, or never
					cv.setPad(row, c, i >= std::max(1, count) ? PushColor::Off : i == shownPic ? (pulse > 0.5f ? PushColor::White : rgb ? push::light(nearColor(rgb)) : PushColor::Grey)
					                  : rgb ? push::dim(nearColor(rgb)) : PushColor::DarkGrey);
				}
				continue;
			}
			float src = clampf(sourceNow(k, clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)));
			for (int c = 0; c < D_COUNT; c++) {
				float a = loop ? set.loop(r, c) : set.cell(r, c);
				PushColor col = a <= 0.f ? PushColor::Off : shade(loop ? loopDestColor(c) : destColor(c), 0.1f + a * (0.25f + 0.75f * src));
				if (cellHeld == r * D_COUNT + c + (loop ? kCells : 0))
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
		if (cvPage())  // (lot 0712) the top row: the jacks' LEARN pads
			mod.drawPads(cv, devPage == DP_CVOUT, PushColor::Yellow);
	}
	static float sourceNow(const Look& k, int s) {
		switch (s) {
			case SRC_SUB: return k.band[B_SUB] * 2.f;
			case SRC_GRAVE: return k.band[B_GRAVE] * 2.f;
			case SRC_MEDIUM: return k.band[B_MEDIUM] * 2.f;
			case SRC_AIGU: return k.band[B_AIGU] * 2.f;
			case SRC_KICK: return k.kick;
			case SRC_CAISSE: return k.snare;
			case SRC_CHARLEY: return k.hat;
			case SRC_BRILL: return k.centroid * 1.5f;
			case SRC_MONTEE: return k.build;
			case SRC_MACHINE: return k.link * 2.f;  // (lot mot5)
			case SRC_NOTE: return k.linkOn ? (k.note + 24.f) / 48.f : 0.f;
			case SRC_DROP: return k.drop;
			case SRC_ENERGY: return k.energy;
			default: {
				double f = k.beat - std::floor(k.beat);
				return static_cast<float>((1.0 - f) * (1.0 - f));
			}
		}
	}
	void renderButtons(core::Canvas& cv) const {
		core::drawTabs(cv, kTabs, devPage, ButtonColor::Green, ButtonColor::Yellow);
		if (devPage <= 0)
			for (int t = 0; t < core::TAB_COUNT; t++)
				cv.setLower(t, kTabs.active(t) ? ButtonColor::Yellow : ButtonColor::Off, kTabs.active(t) ? Led::Dim : Led::Off);
		core::tabsLine(cv, kTabs, devPage);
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
		cv.setButton(push::Button::New, newHeld ? Led::Full : genBar.waiting() ? Led::Blink : Led::Dim);  // (lot 0812C) blinks while a GEN / MUTATE waits
		cv.arrows = true;  // (lot 0812, A11) ◄ ► are LUCIOLE's (the visual scene before / after), not Core's
		cv.setButton(push::Button::Left, Led::Dim);
		cv.setButton(push::Button::Right, Led::Dim);
	}
	void header(core::Canvas& cv) const {
		char ed[16], w[20], badges[24];
		if (sceneNow >= 0)
			std::snprintf(ed, sizeof(ed), "%s:%s%s", session::sceneTag(sceneNow), scene[sceneNow].name, edited() ? "*" : "");
		else
			std::snprintf(ed, sizeof(ed), "custom");
		if (devPage > 0)
			kTabs.title(devPage, w, sizeof(w));
		else
			std::snprintf(w, sizeof(w), "NOTE");
		std::snprintf(badges, sizeof(badges), "%s", autoStore ? "AUTO" : "");  // (corr2 surface, S3) a word (was "AS")
		core::modBadge(mod, badges, sizeof(badges));  // (lot 0712) MOD while a jack or a route moves something
		core::header(cv, "LUCIOLE", ed, w, badges);
	}
	/// Line 1, right: the scene and what it hears ("TUNNEL 2 x6", "K.H BLD40 128").
	void hearing(core::Canvas& cv) const {
		char a[24], b[24];
		const int sc = clampi(set.step(P_SCENE), 0, SC_COUNT - 1);
		std::snprintf(a, sizeof(a), "%s %d x%d", kVisualNames[sc], set.step(P_VARIANT) + 1, kSymValues[clampi(set.step(P_SYM), 0, kSymCount - 1)]);
		if (!listening)
			std::snprintf(b, sizeof(b), "NO SIGNAL");
		else
			std::snprintf(b, sizeof(b), "%c%c%c BLD%02d %3d", an.kick.pulse > 0.4f ? 'K' : '.', an.snare.pulse > 0.4f ? 'C' : '.', an.hat.pulse > 0.4f ? 'H' : '.',
			              clampi(static_cast<int>(an.build * 99.f), 0, 99), static_cast<int>(std::lround(bpm)));
		cv.setBlock(0, 2, a);
		cv.setBlock(0, 3, b);
	}
	void renderControls(core::Canvas& cv) const {
		char buf[24], name[24];
		for (int e = 0; e < push::kEncoders; e++) {
			if (devPage == 0) {  // (lot 0712) the LIVE page
				liveColumn(e, name, sizeof(name), buf, sizeof(buf));
				cv.setColumn(1, e, name);
				cv.setColumn(2, e, buf);
				continue;
			}
			int code = devPage >= 0 && devPage < DP_COUNT ? kPageSlots[devPage][e] : -1;
			if (code == X_AUTOSTORE) {
				cv.setColumn(1, e, "AutoStor");
				cv.setColumn(2, e, autoStore ? "ON" : "off");
				continue;
			}
			int id = encoderParam(e);
			if (id < 0) {
				cv.setColumn(1, e, "");
				cv.setColumn(2, e, "");
				continue;
			}
			cv.setColumn(1, e, param(id).shortName);
			valueShown(id, buf, sizeof(buf));
			cv.setColumn(2, e, buf);
		}
		if (devPage >= DP_ROW1 && devPage <= DP_ROW4) {  // the row's source, over the matrix
			int r = devPage - DP_ROW1;
			char t[34];
			std::snprintf(t, sizeof(t), "ROW %d: %s >", r + 1, kSourceNames[clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)]);
			cv.setBlock(0, 2, t);
		}
		if (devPage >= DP_LROW1 && devPage <= DP_LROW4) {  // (lot 12)
			const int r = devPage - DP_LROW1;
			char t[34];
			std::snprintf(t, sizeof(t), "ROW %d: %s >", r + 1, kSourceNames[clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)]);
			cv.setBlock(0, 2, t);
		}
		if (devPage == DP_IMAGE && shelf.count.load(std::memory_order_relaxed) == 0)
			cv.setBlock(0, 2, "DROP PNG OR JPG");
	}
	/// (lot 0712) CV IN: the four targets and their amounts; CV OUT: the two sources.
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
		hearing(cv);
		renderControls(cv);
		if (cvPage())
			renderMod(cv);
		if (mod.learning >= 0 && mod.learning < core::kModSlots) {
			char t[48];
			mod.learnText(t, sizeof(t));
			cv.setBlock(0, 2, t);
			cv.setBlock(0, 3, "");
		}
		if (liveSet.learning >= 0)
			core::liveLearnLine(liveSet, cv);
		if (cellHeld >= 0) {
			char t[34];
			int r = cellHeld % kCells / D_COUNT;
			std::snprintf(t, sizeof(t), "%s>%s", kSourceNames[clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)], destOfCell(cellHeld));
			cv.setBlock(0, 2, t);
			std::snprintf(t, sizeof(t), "turn = %d%%", static_cast<int>(std::lround(set.v[idOfCell(cellHeld)] * 100.f)));  // (corr3) 17 letters a block
			cv.setBlock(0, 3, t);
		}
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
		if (shift && !guide.select && devPage == 0 && !newHeld && heldScene() < 0 && cellHeld < 0) {  // (lot mot5) the scenes behind the top row, by name
			for (int c = 0; c < kSceneCols; c++)  // (corr3) after the legend of Shift, which wrote over them
				cv.setColumn(1, c, kVisualNames[sceneBehind(c)]);
		}
		if (newHeld) {
			core::showStylePage(cv, genPager, GS_COUNT, [](int i) { return kGenNames[i]; });
			cv.setLine(1, "GEN: pad of row 1 or 3");  // all sixteen are named: no page, the arrows stay the scene's
			cv.setButton(push::Button::Left, Led::Dim);
			cv.setButton(push::Button::Right, Led::Dim);
		}
		liveSet.publish();
	}
	void legend(core::Legend& l, bool shiftLayer) const {
		for (int t = 0; t < core::TAB_COUNT; t++)
			l.setLower(t, kTabs.active(t) ? kTabTitles[t] : "", kTabs.tabOf(devPage) == t ? "here" : "");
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
			l.setHint("SHIFT+scene/palette: the one behind  +event: latch");
			l.setHint2("SHIFT+matrix: source  +New: GEN again  +Undo: redo");
		}
		else if (cvPage()) {  // (lot 0712)
			l.setHint(devPage == DP_CVIN ? core::kModInHint : core::kCvOutHint);
			l.setHint2("MOD held + turn = LFO route  Shift+MOD = CV IN");  // (lot 0812C, gestes, E5) it has no LFO page
		}
		else if (picturePads()) {  // (lot 12)
			l.setHint("rows 1-4: the pictures, the lit one again = scene IMAGE");
			l.setHint2("drop PNG or JPG files, or a folder, on the panel");
		}
		else if (mixPads()) {
			l.setHint("rows 1-4: scene B, the lit one again = its variant");
			l.setHint2("last pad: B off  A > B: the fade  AB Move: what moves it");
		}
		else if (loopPads()) {
			l.setHint("rows 1-4: matrix of the LOOP: tap, hold+encoder");
			l.setHint2("SHIFT+matrix: source of the row  New: MUTATE");
		}
		else {
			l.setHint("row8 scene row7 events row6 palette row5 sym");
			l.setHint2("rows 1-4: matrix (hold+enc)  strip: ENERGY  New: MUTATE");
		}
	}

	// --- the patch -----------------------------------------------------------------------------
	// One text field (the module saves it as "state"), version 1: the pattern
	// recalled, AUTO STORE, the GEN style, then the patterns that hold something
	// ("scene <n> <used> <name> <values...>"). The controls are Rack params.
	// The UI thread calls these (they allocate).
	void save(std::string& out) const {
		char b[96];
		std::snprintf(b, sizeof(b), "luciole 1 %d %d %d\n", sceneNow, autoStore ? 1 : 0, genStyle);
		out = b;
		for (int i = 0; i < kScenes; i++) {
			const luciole::Scene& sc = scene[i];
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
		if (!text || std::strncmp(text, "luciole 1", 9))
			return false;
		const char* p = text + 9;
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
		autoScene = rackShown = -1;  // (corr3)
		autoStore = num(1.0) > 0.5;
		genStyle = clampi(static_cast<int>(num(0.0)), 0, GS_COUNT - 1);
		genBar.cancel();  // (corr 2212) a GEN waiting was the patch's of before
		queued = -1;
		for (luciole::Scene& sc : scene)
			sc = luciole::Scene();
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
			luciole::Scene& sc = scene[i];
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

	void status(char* buf, size_t size) const {
		const int sc = clampi(set.step(P_SCENE), 0, SC_COUNT - 1);
		std::snprintf(buf, size, "%s%s  %s %d  %s", sceneNow >= 0 ? scene[sceneNow].name : "custom", edited() ? "*" : "", kVisualNames[sc],
		              set.step(P_VARIANT) + 1, listening ? "listening" : "no signal");
	}
};

}  // namespace pushluciole
