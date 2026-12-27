#pragma once
// LUCIOLE: the table of its controls. Pure C++17, no Rack header: the module
// (src/instruments/Luciole.cpp) configures its Rack params from it, the
// surface (PushLuciole.hpp), the image (facades/LucioleFacade.hpp) and the
// tests read the same table.
//
// LUCIOLE makes no sound: it listens (Core's master with no cable, or its IN
// jacks) and draws. Ids are in saved patches: add at the end, never move.
#include "../../core/Device.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace luciole {

/// (patterns32) the patterns, one per rack scene, A1-D8 (core/ScenePages.hpp).
constexpr int kScenes = 32;

/// The visual scenes, three rows of eight: a column of the top row of pads is a
/// family (the eight of before; the volumes, the liquids, the sky; the figures).
enum Visual {
	SC_MANDEL, SC_JULIA, SC_TUNNEL, SC_MYCEL, SC_LUCIOLE, SC_SPECTRE, SC_PLASMA, SC_FOUGERE,
	// (lot mot5) after them: the numbers saved never move
	SC_BULBE, SC_ATTRACT, SC_GROTTE, SC_CHAMPIS, SC_ETOILES, SC_SCOPE, SC_ENCRE, SC_SOUSBOIS,
	SC_KALEIDO, SC_CHLADNI, SC_GRILLE, SC_CORAIL, SC_CELLULE, SC_DUNES, SC_MOIRE, SC_GLITCH,
	SC_IMAGE,  // (lot 12) the pictures dropped on the panel (Pictures.hpp)
	SC_COUNT
};
constexpr int kSceneCols = 8;
/// (lot 12) The scenes drawn from the sound alone: the image of a rack scene is one of them, as before IMAGE.
constexpr int kDrawnScenes = SC_IMAGE;
constexpr const char* kVisualSteps =
    "MANDEL|JULIA|TUNNEL|MYCELIUM|LUCIOLES|SPECTRE|PLASMA|FOUGERE|BULBE|ATTRACT|GROTTE|CHAMPIS|ETOILES|SCOPE|ENCRE|SOUSBOIS|"
    "KALEIDO|CHLADNI|GRILLE|CORAIL|CELLULE|DUNES|MOIRE|GLITCH|IMAGE";
constexpr const char* kVisualNames[SC_COUNT] = {"MANDEL",  "JULIA",   "TUNNEL", "MYCELIUM", "LUCIOLES", "SPECTRE", "PLASMA", "FOUGERE",
                                                "BULBE",   "ATTRACT", "GROTTE", "CHAMPIS",  "ETOILES",  "SCOPE",   "ENCRE",  "SOUSBOIS",
                                                "KALEIDO", "CHLADNI", "GRILLE", "CORAIL",   "CELLULE",  "DUNES",   "MOIRE",  "GLITCH",
                                                "IMAGE"};
/// The scenes made of points and lines: their trail is TRAIL (MOUVMT), not FEEDBACK.
inline bool pointScene(int s) { return s == SC_MYCEL || s == SC_LUCIOLE || s == SC_FOUGERE || s == SC_ATTRACT || s == SC_SCOPE; }

/// What the music gives (a row of the routing matrix chooses one).
enum Source { SRC_SUB, SRC_GRAVE, SRC_MEDIUM, SRC_AIGU, SRC_KICK, SRC_CAISSE, SRC_CHARLEY, SRC_BRILL, SRC_MONTEE, SRC_TEMPS,
              // (lot mot5) the machine followed (its level, its note over two octaves), the drop, ENERGY
              SRC_MACHINE, SRC_NOTE, SRC_DROP, SRC_ENERGY, SRC_COUNT };
constexpr const char* kSourceSteps = "SUB|LOW|MID|HIGH|KICK|SNARE|HATS|BRILL|RISE|BEAT|MACHINE|NOTE|DROP|ENERGY";
constexpr const char* kSourceNames[SRC_COUNT] = {"SUB", "LOW", "MID", "HIGH", "KICK", "SNARE", "HATS", "BRILL", "RISE", "BEAT", "MACHINE", "NOTE", "DROP", "ENERGY"};
/// What it moves (the eight columns of the matrix).
enum Dest { D_ZOOM, D_SPEED, D_WARP, D_HUE, D_BRIGHT, D_SYM, D_FEEDBACK, D_SHAKE, D_COUNT };
constexpr const char* kDestNames[D_COUNT] = {"ZOOM", "SPEED", "WARP", "HUE", "BRIGHT", "SYM", "FEEDBACK", "SHAKE"};
/// (corr2 surface, S19) the same on the display, as LUCIOLE's own settings (mixed case,
/// seven letters); kDestNames stays the key ("R1_ZOOM": old patches).
constexpr const char* kDestLabels[D_COUNT] = {"Zoom", "Speed", "Warp", "Hue", "Bright", "Sym", "Feedbck", "Shake"};
constexpr int kRoutes = 4;  // the rows of the matrix
/// (lot 12) The same four rows over the loop and the pictures (+LOOP 3-6; the pads while a page of +LOOP is up).
enum LoopDest { L_ZOOM, L_TURN, L_X, L_Y, L_HUE, L_WARP, L_IMAGE, L_IMGWARP, L_COUNT };
constexpr const char* kLoopDestNames[L_COUNT] = {"ZOOM", "TURN", "X", "Y", "HUE", "WARP", "IMAGE", "IMGWARP"};
constexpr const char* kLoopDestLabels[L_COUNT] = {"LpZoom", "LpTurn", "LpX", "LpY", "LpHue", "LpWarp", "ImgLoop", "ImgWarp"};

/// The events of the pads (row 6): held, the pressure is their strength.
enum Event { EV_FLASH, EV_INVERT, EV_FREEZE, EV_ZOOM, EV_STROBE, EV_SHAKE, EV_NOIR, EV_MIROIR, EV_COUNT };
constexpr const char* kEventNames[EV_COUNT] = {"FLASH", "INVERT", "FREEZE", "ZOOM", "STROBE", "SHAKE", "NOIR", "MIROIR"};

/// Eight a row of pads (Shift + a pad: the second row).
enum Palette { PL_FORET, PL_ACIDE, PL_NUIT, PL_BRAISE, PL_AURORE, PL_SPORE, PL_OCEAN, PL_GAMME,
               // (lot mot5) the second row
               PL_NEON, PL_CUIVRE, PL_SAKURA, PL_GLACE, PL_LAVE, PL_TOXINE, PL_LUNE, PL_VITRAIL, PL_COUNT };
constexpr const char* kPaletteSteps = "FORET|ACIDE|NUIT|BRAISE|AURORE|SPORE|OCEAN|GAMME|NEON|BRASS|SAKURA|GLACE|LAVE|TOXINE|LUNE|VITRAIL";
constexpr const char* kPaletteNames[PL_COUNT] = {"FORET", "ACIDE", "NUIT", "BRAISE", "AURORE", "SPORE", "OCEAN", "GAMME",
                                                  "NEON", "BRASS", "SAKURA", "GLACE", "LAVE", "TOXINE", "LUNE", "VITRAIL"};

/// The symmetries of row 7 (SYM).
constexpr int kSymCount = 8;
constexpr int kSymValues[kSymCount] = {1, 2, 3, 4, 5, 6, 8, 12};
constexpr const char* kSymSteps = "1|2|3|4|5|6|8|12";
constexpr const char* kStrobeSteps = "1/16|1/8|1/4|1/2|BAR";
constexpr float kStrobeBeats[5] = {0.25f, 0.5f, 1.f, 2.f, 4.f};
constexpr const char* kAutoSceneSteps = "OFF|1 BAR|2 BARS|4 BARS|8 BARS|16 BARS";
constexpr int kAutoSceneBars[6] = {0, 1, 2, 4, 8, 16};
constexpr const char* kInputSteps = "AUTO|JACKS|MASTER";
enum Input { IN_AUTO, IN_JACKS, IN_MASTER };
/// (lot mot5) The change of scene.
enum Transit { TR_FADE, TR_MELT, TR_ZOOM, TR_IRIS, TR_PIXEL, TR_RANDOM, TR_COUNT };
constexpr const char* kTransitSteps = "FADE|MELT|ZOOM|IRIS|PIXEL|RANDOM";
/// The machine followed: 0 none, then the places of core::kRackMachineKeys.
constexpr const char* kFollowSteps =
    "OFF|FORET|RACINE|CANOPEE|CHANT|ROSEE|BRUME|ORAGE|RECOLTE|SPORE|FRICHE|POLLEN|SOURCE|LIANE|EPINE|GRAINE|ATELIER|LISIERE";
constexpr int kFollowCount = 18;
/// What a rack scene without a pattern of LUCIOLE does: nothing, its own visual scene, its own GEN.
enum RackScn { RS_OFF, RS_SCENE, RS_GEN };
constexpr const char* kRackScnSteps = "OFF|SCENE|GEN";
constexpr const char* kQualitySteps = "AUTO|FULL|HALF|LOW";
constexpr const char* kScreenSteps = "OFF|WINDOW|SCREEN 2";
// (lot 12) The pictures, then the loop.
constexpr int kPictures = 32;  // at most: the four rows of pads of SCENE 2/2
constexpr const char* kPictureSteps = "1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25|26|27|28|29|30|31|32";
enum PicNext { PN_HAND, PN_HALF, PN_BEAT, PN_BEATS2, PN_BAR, PN_BARS2, PN_BARS4, PN_KICK, PN_SNARE, PN_DROP, PN_COUNT };
constexpr const char* kPicNextSteps = "HAND|1/2 BEAT|BEAT|2 BEATS|BAR|2 BARS|4 BARS|KICK|SNARE|DROP";
enum PicOrder { PO_NEXT, PO_RANDOM, PO_SWING, PO_COUNT };
constexpr const char* kPicOrderSteps = "IN ORDER|RANDOM|SWING";
enum LoopTime { LT_OFF, LT_QUARTER, LT_HALF, LT_BEAT, LT_BEATS2, LT_COUNT };
constexpr const char* kLoopTimeSteps = "OFF|1/4 BEAT|1/2 BEAT|BEAT|2 BEATS";
constexpr float kLoopBeats[LT_COUNT] = {0.f, 0.25f, 0.5f, 1.f, 2.f};
enum LoopEdge { LE_STRETCH, LE_BLACK, LE_REPEAT, LE_MIRROR, LE_COUNT };
constexpr const char* kLoopEdgeSteps = "STRETCH|BLACK|REPEAT|MIRROR";
enum LoopMix { LM_MAX, LM_ADD, LM_SCREEN, LM_DIFFER, LM_KEY, LM_COUNT };
constexpr const char* kLoopMixSteps = "MAX|ADD|SCREEN|DIFFER|KEY";
/// Two scenes at once: B (0 OFF, then the scenes), how it lies on A, what moves the fade.
constexpr const char* kSceneBSteps =
    "OFF|MANDEL|JULIA|TUNNEL|MYCELIUM|LUCIOLES|SPECTRE|PLASMA|FOUGERE|BULBE|ATTRACT|GROTTE|CHAMPIS|ETOILES|SCOPE|ENCRE|SOUSBOIS|"
    "KALEIDO|CHLADNI|GRILLE|CORAIL|CELLULE|DUNES|MOIRE|GLITCH|IMAGE";
enum AbHow { AH_FADE, AH_MAX, AH_ADD, AH_SCREEN, AH_DIFFER, AH_MASK, AH_KEY, AH_BEND, AH_COLOR, AH_COUNT };
constexpr const char* kAbHowSteps = "FADE|MAX|ADD|SCREEN|DIFFER|MASK|KEY|BEND|COLOR";
enum AbMove { AM_HAND, AM_BEAT, AM_BAR, AM_BARS4, AM_SLOW, AM_KICK, AM_SNARE, AM_BASS, AM_RISE, AM_COUNT };
constexpr const char* kAbMoveSteps = "HAND|BEAT|BAR|4 BARS|SLOW|KICK|SNARE|BASS|RISE";

/// GEN: the styles (New held + a pad of row 1).
enum GenStyle { GS_FORET, GS_PSY, GS_DARK, GS_CHILL, GS_TRANCE, GS_SPORE, GS_COSMOS, GS_TRIBE,
                // (lot mot5) the second page
                GS_ACID, GS_TECHNO, GS_RAVE, GS_DUB, GS_AMBIENT, GS_DISCO, GS_GLITCH, GS_RITUEL, GS_COUNT };
constexpr const char* kGenNames[GS_COUNT] = {"FORET", "PSY", "DARK", "CHILL", "TRANCE", "SPORE", "COSMOS", "TRIBE",
                                              "ACID", "TECHNO", "RAVE", "DUB", "AMBIENT", "DISCO", "GLITCH", "RITUEL"};

enum Param {
	// SCENE
	P_SCENE, P_VARIANT, P_ZOOM, P_SPEED, P_SYM, P_DETAIL, P_WARP, P_FEEDBACK,
	// REACTION 1/5: the sources of the four rows, the input gain, the smoothing, the onsets, the depth
	P_SRC1, P_SRC2, P_SRC3, P_SRC4, P_GAIN, P_SMOOTH, P_ONSET, P_DEPTH,
	// REACTION 2-5/5: the matrix, row r column d = P_CELL + r * D_COUNT + d
	P_CELL,
	// COULEUR
	P_PALETTE = P_CELL + kRoutes * D_COUNT, P_HUE, P_SPREAD, P_SAT, P_BRIGHT, P_CONTRAST, P_KEYFOLLOW, P_HUEBEAT,
	// MOUVEMENT
	P_BEATSYNC, P_STROBEDIV, P_ROTATE, P_SHAKE, P_FLOW, P_TRAIL, P_ZOOMBEAT, P_BARKICK,
	// MACHINE
	P_ENERGY, P_AUTOSCENE, P_DROPSCENE, P_CLEAN, P_INPUT,
	// (lot mot5) LIGHT (the tab FX), then LINK (MACHINE 2/2)
	P_GLOW, P_RELIEF, P_TRZOOM, P_TRTURN, P_CHROMA, P_GRAIN, P_FADE, P_TRANSIT,
	P_FOLLOW, P_FOLLOWAMT, P_RACKSCN, P_QUALITY, P_SCREEN,
	// (lot 12) the pictures (SCENE 2/2)
	P_PIC, P_PICNEXT, P_PICORDER, P_PICFADE, P_PICLOOP, P_PICWARP, P_PICTINT, P_PICPAL,
	// the loop (+LOOP 1-2/6; FEEDBACK, TRZOOM and TRTURN are there too)
	P_LPX, P_LPY, P_LPWARP, P_LPTIME, P_LPEDGE, P_LPMIX, P_LPHUE, P_LPSAT, P_LPSHARP, P_LPHOLD, P_LPIN, P_LPSYM,
	// its matrix (+LOOP 3-6/6): row r column d = P_LCELL + r * L_COUNT + d
	P_LCELL, P_LCELL_END = P_LCELL + kRoutes * L_COUNT - 1,
	// two scenes at once (LIGHT 2/2)
	P_SCENEB, P_VARIANTB, P_AB, P_ABHOW, P_ABMOVE,
	P_COUNT
};
/// The controls of the patches of before: the module keeps their Rack ids (the MOD amounts came after them).
constexpr int kParamsV1 = P_INPUT + 1;
constexpr int cellParam(int route, int dest) { return P_CELL + route * D_COUNT + dest; }
constexpr int loopCell(int route, int dest) { return P_LCELL + route * L_COUNT + dest; }
/// Not part of a pattern (the machine's, the hand's): the strip, the capture mode, the input.
inline bool machineOnly(int id) { return id == P_ENERGY || id == P_CLEAN || id == P_INPUT || id == P_RACKSCN || id == P_QUALITY || id == P_SCREEN; }

enum Unit : uint8_t { U_PCT, U_SWITCH, U_BIP, U_DB };

struct ParamDef {
	char name[32];      // the Rack param's name
	char shortName[9];  // eight characters at most, over its encoder
	float min, max, def;
	Unit unit;
	const char* steps;  // U_SWITCH: the positions, '|' between them
};

/// The routing of a new LUCIOLE: the sub breathes the zoom and the light,
/// the kick shakes and warps, the medium turns the colours, the highs speed up.
constexpr float kDefCells[kRoutes][D_COUNT] = {
	{0.45f, 0.f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0.f},   // SUB
	{0.f, 0.f, 0.35f, 0.f, 0.f, 0.f, 0.f, 0.4f},    // KICK
	{0.f, 0.f, 0.f, 0.3f, 0.f, 0.f, 0.15f, 0.f},    // MEDIUM
	{0.f, 0.35f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f},     // AIGU
};
constexpr int kDefSrc[kRoutes] = {SRC_SUB, SRC_KICK, SRC_MEDIUM, SRC_AIGU};

inline const ParamDef& param(int id) {
	struct Table {
		ParamDef d[P_COUNT];
		Table() {
			auto set = [this](int i, const char* name, const char* sh, float lo, float hi, float def, Unit u, const char* steps = nullptr) {
				ParamDef& p = d[i];
				std::snprintf(p.name, sizeof(p.name), "%s", name);
				std::snprintf(p.shortName, sizeof(p.shortName), "%s", sh);
				p.min = lo;
				p.max = hi;
				p.def = def;
				p.unit = u;
				p.steps = steps;
			};
			set(P_SCENE, "Scene", "Scene", 0.f, SC_COUNT - 1, SC_TUNNEL, U_SWITCH, kVisualSteps);
			set(P_VARIANT, "Variant", "Variant", 0.f, 3.f, 0.f, U_SWITCH, "1|2|3|4");
			set(P_ZOOM, "Zoom", "Zoom", 0.f, 1.f, 0.4f, U_PCT);
			set(P_SPEED, "Speed", "Speed", 0.f, 1.f, 0.35f, U_PCT);
			set(P_SYM, "Symmetry", "Sym", 0.f, kSymCount - 1, 0.f, U_SWITCH, kSymSteps);
			set(P_DETAIL, "Detail", "Detail", 0.f, 1.f, 0.5f, U_PCT);
			set(P_WARP, "Warp", "Warp", 0.f, 1.f, 0.25f, U_PCT);
			set(P_FEEDBACK, "Feedback (trails)", "Feedbck", 0.f, 1.f, 0.4f, U_PCT);
			char n[32], sh[9];
			for (int r = 0; r < kRoutes; r++) {
				std::snprintf(n, sizeof(n), "Row %d source", r + 1);
				std::snprintf(sh, sizeof(sh), "Src %d", r + 1);
				set(P_SRC1 + r, n, sh, 0.f, SRC_COUNT - 1, static_cast<float>(kDefSrc[r]), U_SWITCH, kSourceSteps);
			}
			set(P_GAIN, "Input gain", "Gain", -12.f, 24.f, 0.f, U_DB);
			set(P_SMOOTH, "Smoothing", "Smooth", 0.f, 1.f, 0.35f, U_PCT);
			set(P_ONSET, "Onset sensitivity", "Onsets", 0.f, 1.f, 0.5f, U_PCT);
			set(P_DEPTH, "Reaction depth", "Depth", 0.f, 1.f, 0.7f, U_PCT);
			for (int r = 0; r < kRoutes; r++)
				for (int k = 0; k < D_COUNT; k++) {
					std::snprintf(n, sizeof(n), "Row %d > %s", r + 1, kDestNames[k]);
					std::snprintf(sh, sizeof(sh), "%.8s", kDestLabels[k]);
					set(cellParam(r, k), n, sh, 0.f, 1.f, kDefCells[r][k], U_PCT);
				}
			set(P_PALETTE, "Palette", "Palette", 0.f, PL_COUNT - 1, PL_FORET, U_SWITCH, kPaletteSteps);
			set(P_HUE, "Hue", "Hue", 0.f, 1.f, 0.f, U_PCT);
			set(P_SPREAD, "Colour spread", "Spread", 0.f, 1.f, 0.5f, U_PCT);
			set(P_SAT, "Saturation", "Satur", 0.f, 1.f, 0.75f, U_PCT);
			set(P_BRIGHT, "Brightness", "Bright", 0.f, 1.f, 0.7f, U_PCT);
			set(P_CONTRAST, "Contrast", "Contrst", 0.f, 1.f, 0.5f, U_PCT);
			set(P_KEYFOLLOW, "Colours follow Core's key", "KeyFollw", 0.f, 1.f, 1.f, U_SWITCH, "OFF|ON");
			set(P_HUEBEAT, "Hue step on the bar", "HueBar", 0.f, 1.f, 0.f, U_PCT);
			set(P_BEATSYNC, "Moves on the beat", "BeatSync", 0.f, 1.f, 0.5f, U_PCT);
			set(P_STROBEDIV, "Strobe division", "StrbDiv", 0.f, 4.f, 1.f, U_SWITCH, kStrobeSteps);
			set(P_ROTATE, "Rotation", "Rotate", -1.f, 1.f, 0.f, U_BIP);
			set(P_SHAKE, "Shake", "Shake", 0.f, 1.f, 0.2f, U_PCT);
			set(P_FLOW, "Flow (drift)", "Flow", 0.f, 1.f, 0.3f, U_PCT);
			set(P_TRAIL, "Trail (scenes of points)", "Trail", 0.f, 1.f, 0.6f, U_PCT);
			set(P_ZOOMBEAT, "Zoom pulse on the beat", "ZoomBeat", 0.f, 1.f, 0.3f, U_PCT);
			set(P_BARKICK, "Pulse on the bar", "BarKick", 0.f, 1.f, 0.3f, U_PCT);
			set(P_ENERGY, "Energy (the strip)", "Energy", 0.f, 1.f, 0.5f, U_PCT);
			set(P_AUTOSCENE, "Next scene every", "AutoScn", 0.f, 5.f, 0.f, U_SWITCH, kAutoSceneSteps);
			set(P_DROPSCENE, "Next scene on a drop", "DropScn", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON");
			set(P_CLEAN, "Capture mode (image only)", "Capture", 0.f, 1.f, 0.f, U_SWITCH, "OFF|ON");
			set(P_INPUT, "Listen to", "Input", 0.f, 2.f, IN_AUTO, U_SWITCH, kInputSteps);
			set(P_GLOW, "Glow (halo of the lights)", "Glow", 0.f, 1.f, 0.45f, U_PCT);
			set(P_RELIEF, "Relief", "Relief", 0.f, 1.f, 0.3f, U_PCT);
			set(P_TRZOOM, "Loop: out / in", "LpZoom", -1.f, 1.f, 0.f, U_BIP);
			set(P_TRTURN, "Loop: turn", "LpTurn", -1.f, 1.f, 0.f, U_BIP);
			set(P_CHROMA, "Colours pulled apart", "Prism", 0.f, 1.f, 0.35f, U_PCT);
			set(P_GRAIN, "Grain", "Grain", 0.f, 1.f, 0.15f, U_PCT);
			set(P_FADE, "Change of scene: time", "Fade", 0.f, 1.f, 0.4f, U_PCT);
			set(P_TRANSIT, "Change of scene: how", "Transit", 0.f, TR_COUNT - 1, TR_MELT, U_SWITCH, kTransitSteps);
			set(P_FOLLOW, "Machine followed", "Follow", 0.f, kFollowCount - 1, 0.f, U_SWITCH, kFollowSteps);
			set(P_FOLLOWAMT, "Machine followed: how much", "FolwAmt", 0.f, 1.f, 0.7f, U_PCT);
			set(P_RACKSCN, "A rack scene with no pattern here", "RackScn", 0.f, 2.f, RS_SCENE, U_SWITCH, kRackScnSteps);
			set(P_QUALITY, "Quality", "Quality", 0.f, 3.f, 0.f, U_SWITCH, kQualitySteps);
			set(P_SCREEN, "The image on another screen", "Screen", 0.f, 2.f, 0.f, U_SWITCH, kScreenSteps);
			set(P_PIC, "Picture", "Picture", 0.f, kPictures - 1, 0.f, U_SWITCH, kPictureSteps);
			set(P_PICNEXT, "Next picture on", "NextOn", 0.f, PN_COUNT - 1, PN_HAND, U_SWITCH, kPicNextSteps);
			set(P_PICORDER, "Pictures: order", "Order", 0.f, PO_COUNT - 1, PO_NEXT, U_SWITCH, kPicOrderSteps);
			set(P_PICFADE, "Pictures: fade", "ImgFade", 0.f, 1.f, 0.2f, U_PCT);
			set(P_PICLOOP, "Picture into the loop", "ImgLoop", 0.f, 1.f, 0.f, U_PCT);
			set(P_PICWARP, "Picture bends the scene", "ImgWarp", 0.f, 1.f, 0.f, U_PCT);
			set(P_PICTINT, "Picture colours the scene", "ImgTint", 0.f, 1.f, 0.f, U_PCT);
			set(P_PICPAL, "Palette from the picture", "ImgPal", 0.f, 1.f, 0.f, U_PCT);
			set(P_LPX, "Loop: slides left / right", "LpX", -1.f, 1.f, 0.f, U_BIP);
			set(P_LPY, "Loop: slides down / up", "LpY", -1.f, 1.f, 0.f, U_BIP);
			set(P_LPWARP, "Loop: its light bends it", "LpWarp", -1.f, 1.f, 0.f, U_BIP);
			set(P_LPTIME, "Loop: echo", "LpEcho", 0.f, LT_COUNT - 1, LT_OFF, U_SWITCH, kLoopTimeSteps);
			set(P_LPEDGE, "Loop: past the edges", "LpEdge", 0.f, LE_COUNT - 1, LE_STRETCH, U_SWITCH, kLoopEdgeSteps);
			set(P_LPMIX, "Loop: the scene over it", "LpMix", 0.f, LM_COUNT - 1, LM_MAX, U_SWITCH, kLoopMixSteps);
			set(P_LPHUE, "Loop: the hue drifts", "LpHue", -1.f, 1.f, 0.f, U_BIP);
			set(P_LPSAT, "Loop: greyer / more colour", "LpSat", -1.f, 1.f, 0.f, U_BIP);
			set(P_LPSHARP, "Loop: blur / sharp", "LpSharp", -1.f, 1.f, 0.f, U_BIP);
			set(P_LPHOLD, "Loop: keeps itself alive", "LpHold", 0.f, 1.f, 0.f, U_PCT);
			set(P_LPIN, "Loop: the scene enters", "LpIn", 0.f, 1.f, 1.f, U_PCT);
			set(P_LPSYM, "Loop: folded each turn", "LpSym", 0.f, kSymCount - 1, 0.f, U_SWITCH, kSymSteps);
			for (int r = 0; r < kRoutes; r++)
				for (int k = 0; k < L_COUNT; k++) {
					std::snprintf(n, sizeof(n), "Row %d > %s", r + 1, kLoopDestLabels[k]);
					set(loopCell(r, k), n, kLoopDestLabels[k], 0.f, 1.f, 0.f, U_PCT);
				}
			set(P_SCENEB, "Scene B (over the scene)", "Scene B", 0.f, SC_COUNT, 0.f, U_SWITCH, kSceneBSteps);
			set(P_VARIANTB, "Variant of scene B", "Vari B", 0.f, 3.f, 0.f, U_SWITCH, "1|2|3|4");
			set(P_AB, "Fade from A to B", "A > B", 0.f, 1.f, 0.5f, U_PCT);
			set(P_ABHOW, "Scene B: how it mixes", "AB Mix", 0.f, AH_COUNT - 1, AH_FADE, U_SWITCH, kAbHowSteps);
			set(P_ABMOVE, "Fade A to B: moved by", "AB Move", 0.f, AM_COUNT - 1, AM_HAND, U_SWITCH, kAbMoveSteps);
		}
	};
	static const Table t;
	return t.d[id < 0 ? 0 : (id >= P_COUNT ? P_COUNT - 1 : id)];
}

inline bool stepped(int id) { return param(id).unit == U_SWITCH; }

inline float clampParam(int id, float v) {
	const ParamDef& d = param(id);
	if (!std::isfinite(v))
		v = d.def;
	if (stepped(id))
		v = std::round(v);
	return v < d.min ? d.min : (v > d.max ? d.max : v);
}

/// The key of a control (the bank, the patch's patterns read by key).
inline void controlKey(int id, char* out, size_t size) {
	static const char* const keys[] = {"SCENE", "VARIANT", "ZOOM", "SPEED", "SYM", "DETAIL", "WARP", "FEEDBACK",
	                                   "SRC1", "SRC2", "SRC3", "SRC4", "GAIN", "SMOOTH", "ONSET", "DEPTH"};
	static const char* const tail[] = {"PALETTE", "HUE", "SPREAD", "SAT", "BRIGHT", "CONTRAST", "KEYFOLLOW", "HUEBEAT",
	                                   "BEATSYNC", "STROBEDIV", "ROTATE", "SHAKE", "FLOW", "TRAIL", "ZOOMBEAT", "BARKICK",
	                                   "ENERGY", "AUTOSCENE", "DROPSCENE", "CLEAN", "INPUT",
	                                   "GLOW", "RELIEF", "TRZOOM", "TRTURN", "CHROMA", "GRAIN", "FADE", "TRANSIT",
	                                   "FOLLOW", "FOLLOWAMT", "RACKSCN", "QUALITY", "SCREEN",
	                                   "PICTURE", "PICNEXT", "PICORDER", "PICFADE", "PICLOOP", "PICWARP", "PICTINT", "PICPAL",
	                                   "LPX", "LPY", "LPWARP", "LPTIME", "LPEDGE", "LPMIX", "LPHUE", "LPSAT", "LPSHARP", "LPHOLD", "LPIN", "LPSYM"};
	static const char* const last[] = {"SCENEB", "VARIANTB", "AB", "ABHOW", "ABMOVE"};
	static_assert(sizeof(tail) / sizeof(tail[0]) == P_LCELL - P_PALETTE && sizeof(last) / sizeof(last[0]) == P_COUNT - 1 - P_LCELL_END, "a key for every control");
	if (id >= 0 && id < P_CELL)
		std::snprintf(out, size, "%s", keys[id]);
	else if (id >= P_CELL && id < P_PALETTE)
		std::snprintf(out, size, "R%d_%s", (id - P_CELL) / D_COUNT + 1, kDestNames[(id - P_CELL) % D_COUNT]);
	else if (id >= P_PALETTE && id < P_LCELL)
		std::snprintf(out, size, "%s", tail[id - P_PALETTE]);
	else if (id >= P_LCELL && id <= P_LCELL_END)
		std::snprintf(out, size, "L%d_%s", (id - P_LCELL) / L_COUNT + 1, kLoopDestNames[(id - P_LCELL) % L_COUNT]);
	else if (id > P_LCELL_END && id < P_COUNT)
		std::snprintf(out, size, "%s", last[id - P_LCELL_END - 1]);
	else if (size)
		out[0] = 0;
}

inline void valueText(int id, float v, char* out, size_t size) {
	const ParamDef& d = param(id);
	int n = static_cast<int>(std::lround(v));
	switch (d.unit) {
		case U_PCT: std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_BIP: std::snprintf(out, size, "%+d%%", static_cast<int>(std::lround(v * 100.f))); break;
		case U_DB: std::snprintf(out, size, "%+.1fdB", static_cast<double>(v)); break;
		case U_SWITCH: {
			char buf[24];
			if (d.steps && core::deviceStepName(d.steps, n - static_cast<int>(d.min), buf, sizeof(buf)))
				std::snprintf(out, size, "%s", buf);
			else
				std::snprintf(out, size, "%d", n);
			break;
		}
	}
}

struct Settings {
	float v[P_COUNT];
	Settings() { defaults(); }
	void defaults() {
		for (int i = 0; i < P_COUNT; i++)
			v[i] = param(i).def;
	}
	int step(int id) const { return static_cast<int>(std::lround(v[id])); }
	bool on(int id) const { return v[id] > 0.5f; }
	float cell(int r, int d) const { return v[cellParam(r, d)]; }
	float loop(int r, int d) const { return v[loopCell(r, d)]; }
};

struct Scene {
	bool used = false;
	char name[9] = {};
	float v[P_COUNT] = {};
};

}  // namespace luciole
