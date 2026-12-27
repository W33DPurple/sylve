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
//   that grow and turn, the prism, the grain, the change of scene.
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
constexpr const char* kTabTitles[core::TAB_COUNT] = {"SCENE", "REACT", "COLOR", "LIGHT", "MOD", "MOTION", "MACHINE", "+"};
// (lot 0712) MOD 1/2 CV IN, 2/2 CV OUT (the pages are not saved: their numbers may move)
constexpr core::TabSet kTabs = {{1, 5, 1, 1, 2, 1, 2, 0}, "", kTabTitles};
enum DevPage { DP_NONE, DP_SCENE, DP_REACT, DP_ROW1, DP_ROW2, DP_ROW3, DP_ROW4, DP_COULEUR, DP_LUMIERE, DP_CVIN, DP_CVOUT, DP_MOUV, DP_MACHINE, DP_LINK, DP_COUNT };
static_assert(DP_COUNT == 14, "thirteen pages");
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
	{-1, -1, -1, -1, -1, -1, -1, -1},  // (lot 0712) CV IN: the jacks
	{-1, -1, -1, -1, -1, -1, -1, -1},  // (lot 0712) CV OUT
	{P_BEATSYNC, P_STROBEDIV, P_ROTATE, P_SHAKE, P_FLOW, P_TRAIL, P_ZOOMBEAT, P_BARKICK},
	{P_ENERGY, P_AUTOSCENE, P_DROPSCENE, P_CLEAN, P_INPUT, -1, -1, X_AUTOSTORE},
	{P_FOLLOW, P_FOLLOWAMT, P_RACKSCN, P_QUALITY, P_SCREEN, -1, -1, -1},  // (lot mot5)
};
constexpr const char* kSubPages = "SOURCES|ROW 1|ROW 2|ROW 3|ROW 4";
constexpr const char* kModSubPages = "CV IN|CV OUT";  // (lot 0712)
constexpr const char* kMachineSubPages = "IMAGE|LINK";  // (lot mot5)
enum ChainCtl { CH_NEXT, CH_BARS, CH_COUNT };
constexpr const char* kChainCtlNames[CH_COUNT] = {"Next", "Bars"};

/// The colours of the Push for the scenes, the events, the palettes, the destinations.
inline PushColor sceneColor(int s) {
	static const PushColor c[SC_COUNT] = {PushColor::Orchid, PushColor::Magenta, PushColor::Pink, PushColor::Lime,
	                                      PushColor::Yellow, PushColor::Cyan, PushColor::Sky, PushColor::Green,
	                                      PushColor::Amber, PushColor::Cyan, PushColor::Ocean, PushColor::Spring,
	                                      PushColor::Blue, PushColor::Lime, PushColor::Turquoise, PushColor::Green,
	                                      PushColor::Lime, PushColor::Amber, PushColor::Pink, PushColor::Red,
	                                      PushColor::Spring, PushColor::Yellow, PushColor::Magenta, PushColor::Cyan};
	return c[clampi(s, 0, SC_COUNT - 1)];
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
enum PanelAction { PA_GEN, PA_MUTATE = PA_GEN + GS_COUNT, PA_USER_SAVE, PA_SCENE_BACK, PA_SCENE_NEXT, PA_COUNT };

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
	int cellHeld = -1;
	bool cellTurned = false;
	float cellMemory[kRoutes * D_COUNT] = {};
	// The events (not saved): held, latched, their strength now.
	float evLevel[EV_COUNT] = {};
	bool evHeld[EV_COUNT] = {}, evLatch[EV_COUNT] = {};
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
		return (id > P_VARIANT && id != P_GAIN && id < P_ENERGY) || (id >= P_GLOW && id <= P_TRANSIT);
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
			setValue(P_SCENE, static_cast<float>((s * 7 + 2) % SC_COUNT));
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
	}
	void setRunning(bool run) {
		if (run != running) {
			sceneChain.start(sceneNow);
			chainOrigin = -1;
			barsSince = 0;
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
		const int was = set.step(P_SCENE), s = (was + delta + SC_COUNT) % SC_COUNT;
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
		for (int k = 0; k < P_COUNT; k++)
			v[k] = clampParam(k, v[k]);
		genStyle = st;
		dirty = true;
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
	bool anchored = false;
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
		return sc % kSceneCols == col ? (sc + kSceneCols) % SC_COUNT : col + kSceneCols;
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
		if (shift) {
			keepText("source");
			setValue(P_SRC1 + r, static_cast<float>(col));
			guide.say("ROW %d listens to %s", r + 1, kSourceNames[col]);
			return;
		}
		cellHeld = r * D_COUNT + col;
		cellTurned = false;
	}
	void padUp(int row, int col) {
		if (row == kEventRow) {
			evHeld[col] = false;
			return;
		}
		int r = routeOfRow(row);
		if (r < 0 || cellHeld != r * D_COUNT + col)
			return;
		cellHeld = -1;
		if (cellTurned)
			return;
		int id = cellParam(r, col);
		keepText("route");
		if (set.v[id] > 0.f) {
			cellMemory[r * D_COUNT + col] = set.v[id];
			setValue(id, 0.f);
			guide.say("%.13s > %.13s off", kSourceNames[clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)], kDestNames[col]);
		}
		else {
			setValue(id, cellMemory[r * D_COUNT + col]);
			guide.say("%.13s > %.13s %d%%", kSourceNames[clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)], kDestNames[col],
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
					int id = P_CELL + cellHeld;
					if (!cellTurned)
						keepText("route amount");
					cellTurned = true;
					turn(id, e.delta, shift);
					guide.say("ROW %d > %s %d%%", cellHeld / D_COUNT + 1, kDestNames[cellHeld % D_COUNT], static_cast<int>(std::lround(set.v[id] * 100.f)));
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
			case core::EA_ACTION: panelAction(e.a); break;
			default: break;
		}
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
	}
	/// What the panel reads (about 30 times a second, the audio thread): no allocation.
	void publishEditor() {
		for (int id = 0; id < P_COUNT; id++)
			editor.show(id, set.v[id]);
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
		for (int row = 0; row < kRoutes; row++) {
			int r = routeOfRow(row);
			float src = clampf(sourceNow(k, clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)));
			for (int c = 0; c < D_COUNT; c++) {
				float a = set.cell(r, c);
				PushColor col = a <= 0.f ? PushColor::Off : shade(destColor(c), 0.1f + a * (0.25f + 0.75f * src));
				if (cellHeld == r * D_COUNT + c)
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
			int r = cellHeld / D_COUNT, d = cellHeld % D_COUNT;
			std::snprintf(t, sizeof(t), "%s>%s", kSourceNames[clampi(set.step(P_SRC1 + r), 0, SRC_COUNT - 1)], kDestNames[d]);
			cv.setBlock(0, 2, t);
			std::snprintf(t, sizeof(t), "turn = %d%%", static_cast<int>(std::lround(set.cell(r, d) * 100.f)));  // (corr3) 17 letters a block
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
