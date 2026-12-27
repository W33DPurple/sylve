#pragma once
// (2026-11-19, CERNES) The numbers of the CERNES look (src/core/CHARTE_CERNES.md),
// without Rack: the type scale, the palette, the identity of each module, and
// the layout of the panels drawn in it (FORET, CANOPEE). facades/CernesDraw.hpp
// and facades/Look.hpp draw with them; tests/test_cernes.cpp checks that they
// hold together (no text under the least size, the zones inside the panel and
// apart, the jacks not touching).
//
// Pixels of the panel = points at 100 % zoom. A panel is 380 px high, 15 px a HP.
#include <cstdint>

namespace cernes {

constexpr float kPanelH = 380.f;
constexpr float kHp = 15.f;

// --- the type: one family (Barlow Semi Condensed), two weights ------------------------------
constexpr float kFontTitle = 22.f;    // the module's name, the largest word on the panel
constexpr float kFontBig = 18.f;      // what one looks at while playing (the track, the engine)
constexpr float kFontScreen = 13.f;   // the second line of a screen (the voice, the sound)
constexpr float kFontLabel = 11.f;    // the label of a control or a jack, a key's word
constexpr float kFontSection = 10.f;  // a section's title (capitals, spaced), a jack's target
constexpr float kFontMin = 10.f;      // nothing smaller on a CERNES panel
constexpr float kSectionSpacing = 1.4f;  // the letter spacing of a section's title
constexpr float kTitleSpacing = 2.6f;
/// The editor (facades/Editor.hpp, drawn at 8 pt) is shown magnified: its
/// words come out at 8 x zoom (10.4 px at 1.3).
constexpr float kEditorFont = 8.f;

// --- the grid --------------------------------------------------------------------------------
constexpr float kMargin = 15.f;   // the outer margin, one HP
constexpr float kGutter = 15.f;   // between two zones
constexpr float kHeaderH = 36.f;  // the title band
constexpr float kTop = 44.f;      // the first row under the band
constexpr float kBottom = 372.f;  // the last row's foot (8 px of edge)
constexpr float kJackR = 12.f;    // half a jack (24 px)
constexpr float kJackPitchMin = 2.f * kJackR + 14.f;  // two jacks side by side, a hand's room

// --- the palette (0xRRGGBB) ------------------------------------------------------------------
constexpr uint32_t kInk = 0xEDE3CC;       // cream: the words, the slit of a knob
constexpr uint32_t kInkDim = 0xA69A82;    // a section's title, a second word
constexpr uint32_t kInkFaint = 0x6A604F;  // what is off, an empty place
constexpr uint32_t kWell = 0x0F0C09;      // a screen: black-brown
constexpr uint32_t kWellRim = 0x3A3026;   // its rim
constexpr uint32_t kKey = 0x2C241C;       // a key at rest
constexpr uint32_t kKeyLine = 0x4A3E31;   // its edge
constexpr uint32_t kCapHi = 0x4A3B2C;     // a knob's cap, lit side (the light from above)
constexpr uint32_t kCapLo = 0x1C1610;     // its shade
constexpr uint32_t kBark = 0x0C0906;      // the bark round a knob
constexpr uint32_t kMute = 0xE0614A;      // M lit
constexpr uint32_t kSolo = 0xE8C24A;      // S lit
constexpr uint32_t kRec = 0xE0614A;       // REC, FILL
constexpr uint32_t kLock = 0xF4D050;      // a step whose locks the editor edits

// --- the identity of each module -------------------------------------------------------------
// One language for the collection; each module known at first sight by four
// signs: its WOOD (the tint of the plate), its RESIN (the one colour of what
// lives: lit rings, the outputs' rings, the brand disc), its RINGS (the brand
// disc before the name: N rings, N its rank from the soil to the sky), its
// MOTIF (a silhouette of its own in the title band).
enum Motif : uint8_t {
	M_ROOTS, M_PINES, M_BIRDS, M_LEAVES, M_DROPS, M_MIST, M_BOLT, M_WHEAT, M_BARK,
	M_TRUNK, M_GRID, M_SEED,
	M_SPORE,  // (v2-spore) SPORE: spores bursting
	M_GIRDERS,  // (v2 FRICHE) the roofs and girders of a wasteland of factories
	M_PATH,     // (v3 SENTIER) a path winding through, its stones
	M_SAP,      // (v3 SEVE) the sap rising in the veins
	M_POLLEN,   // (v3 POLLEN) grains of pollen drifting in a stream
	M_VOICE,    // (v3 SOURCE) the waves of a voice, arcs from a mouth
	M_VINES,  // (v3 LIANE) vines twisting from tree to tree
	M_THORNS,  // (lot 0312 EPINE) a bramble: thorny stems, a spark at a tip
};
struct Identity {
	const char* slug;     // the model (plugin.json)
	const char* name;     // as written in the band
	uint8_t rings;        // the brand disc: rings drawn (0 = a seed: the guests)
	bool full;            // the disc filled (Core: the whole trunk)
	uint32_t resin;
	uint32_t wood0, wood1;  // the plate, top to bottom
	uint8_t motif;
};
constexpr Identity kIdentities[] = {
	// The nine machines, from the soil to the sky, then the harvest and the bark.
	{"Racine", "RACINE", 1, false, 0xD0704A, 0x1E1510, 0x120C08, M_ROOTS},
	{"Foret", "FOR\xC3\x8AT", 2, false, 0xE89A3C, 0x1D1711, 0x110D09, M_PINES},
	{"Chant", "CHANT", 3, false, 0xE88AA8, 0x1D1514, 0x110C0C, M_BIRDS},
	{"Canopee", "CANOP\xC3\x89" "E", 4, false, 0x5CCFA6, 0x141A15, 0x0B100C, M_LEAVES},
	{"Rosee", "ROS\xC3\x89" "E", 5, false, 0x8CC8E8, 0x13171A, 0x0B0E10, M_DROPS},
	{"Brume", "BRUME", 6, false, 0xA8B0D0, 0x16161B, 0x0D0D11, M_MIST},
	{"Orage", "ORAGE", 7, false, 0xB088F8, 0x17131D, 0x0D0A12, M_BOLT},
	{"Recolte", "R\xC3\x89" "COLTE", 8, false, 0xE8C25A, 0x1C180F, 0x110E08, M_WHEAT},
	{"Ecorce", "\xC3\x89" "CORCE", 9, false, 0xC8885A, 0x1B140F, 0x100B08, M_BARK},
	// The trunk and its memory.
	{"PushCore", "CORE", 9, true, 0xEDE3CC, 0x1A1612, 0x0F0C0A, M_TRUNK},
	{"Session", "SESSION", 9, false, 0xEDE3CC, 0x1A1612, 0x0F0C0A, M_GRID},
	// The guests: a seed (no ring), the resin of their own, the wood of the
	// machine family they serve most; the motif is a seed with their sign.
	{"Chords", "CHORDS", 0, false, 0x9AD08A, 0x171A14, 0x0E100C, M_SEED},
	{"Knobs", "KNOBS", 0, false, 0xD8B890, 0x1B1712, 0x100D0A, M_SEED},
	{"Turing", "TURING", 0, false, 0x7AC4C8, 0x14181A, 0x0C0F10, M_SEED},
	{"Keys", "KEYS", 0, false, 0xE8A890, 0x1C1513, 0x110C0B, M_SEED},
	{"Grain", "GRAIN", 0, false, 0xC8B4E8, 0x17151B, 0x0E0C11, M_SEED},
	{"Keybed", "KEYBED", 0, false, 0xE8D8A8, 0x1B1812, 0x100E0A, M_SEED},
	{"Steps", "STEPS", 0, false, 0xF0A860, 0x1D1610, 0x110D09, M_SEED},
	{"Chance", "CHANCE", 0, false, 0xB8D870, 0x181A12, 0x0E100B, M_SEED},
	// (v2-spore, 23/11) The tenth machine, after the guests (the ids above do not move):
	// SPORE, the screaming lead. Three rings, as CHANT (it plays under it); an acid resin.
	{"Spore", "SPORE", 3, false, 0xC6E04A, 0x171A10, 0x0D0F09, M_SPORE},
	// (v2 FRICHE) The machines that came after the nine (after the guests: the
	// numbers above are saved in the panels' looks): FRICHE, BRUME's dark twin
	// (its rings: BRUME's, its resin: rust).
	{"Friche", "FRICHE", 6, false, 0xC8602E, 0x1A1310, 0x0F0B09, M_GIRDERS},
	// (v3) The two that conduct the others, no sound of their own: SENTIER (the
	// song mode, a sand path) and SEVE (the global modulation, the sap), nine
	// rings as Session (the whole tree).
	{"Sentier", "SENTIER", 9, false, 0xD8B482, 0x1A1611, 0x0F0C09, M_PATH},
	{"Seve", "SÈ" "VE", 9, false, 0xE89AD0, 0x19131A, 0x0E0B0F, M_SAP},
	// POLLEN, CANOPEE's granular twin: CANOPEE's four rings, the wood of a meadow,
	// a pollen-yellow resin.
	{"Pollen", "POLLEN", 4, false, 0xE8C83A, 0x1B1A10, 0x100F08, M_POLLEN},
	// SOURCE, the voice: CHANT's three rings (it sings), a dusky rose wood, a coral resin.
	{"Source", "SOURCE", 3, false, 0xF0806A, 0x1C1414, 0x110B0B, M_VOICE},
	// (v3 LIANE) The polyrhythm that ties the machines (number 25 once merged
	// after SENTIER, SEVE, POLLEN, SOURCE: kIdLiane finds it by its slug).
	// Four rings, as CANOPEE (the vines climb to the canopy); a moss resin.
	{"Liane", "LIANE", 4, false, 0x9CC85A, 0x161A11, 0x0C0F09, M_VINES},
	// (lot 0312 EPINE) The one-shot sounds of psy (kIdEpine finds it by its slug). Two
	// rings: a bramble of the undergrowth; a psychedelic magenta resin, a plum wood.
	{"Epine", "É" "PINE", 2, false, 0xE060B8, 0x1A1218, 0x0F0A0E, M_THORNS},
	// (lot 1212 GRAINE) The samples, beside RECOLTE (its eight rings: the harvest
	// sown again); a sprouting-green resin, a seed-brown wood, seeds in the band.
	{"Graine", "GRAINE", 8, false, 0x9ED85A, 0x1B1610, 0x100D09, M_SEED},
	// (lot1512 ATELIER) The sound design of ONDE: CANOPEE's four rings (ONDE lives
	// there), a violet wood, an orchid resin, its leaves.
	{"Atelier", "ATELIER", 4, false, 0xC890E8, 0x18131B, 0x0E0B10, M_LEAVES},
	// (LISIERE) The edge of the wood, where ATELIER's sounds are played: four rings, one
	// a track, a clear-green resin, a grey-green wood, the leaves of ATELIER.
	{"Lisiere", "LISI" "È" "RE", 4, false, 0xB4E070, 0x151A14, 0x0B0F0B, M_LEAVES},
	// CONFLUENCE: the table of four decks, where the streams meet the session. Nine rings (it
	// mixes the whole tree), a river blue, a wet wood, the sap of four veins.
	{"Confluence", "CONFLUENCE", 9, false, 0x5AA8F0, 0x12171C, 0x0A0D11, M_SAP},
};
constexpr int kIdentityCount = static_cast<int>(sizeof(kIdentities) / sizeof(kIdentities[0]));
constexpr int kIdRacine = 0, kIdForet = 1, kIdChant = 2, kIdCanopee = 3, kIdRosee = 4, kIdBrume = 5, kIdOrage = 6,
              kIdRecolte = 7, kIdEcorce = 8, kIdCore = 9, kIdSession = 10;
/// (v2-spore) SPORE, after the eight guests; (v2 FRICHE) FRICHE after SPORE.
/// The guests end here; the machines after the nine follow them.
constexpr int kIdGuestsEnd = 19, kIdSpore = 19, kIdFriche = 20;
constexpr int kIdSentier = 21, kIdSeve = 22, kIdPollen = 23, kIdSource = 24;  // (v3) the numbers the pilot reserved
/// (v3 LIANE) The place of an identity by its slug (-1 = none): the machines
/// after FRICHE are found so, whatever order the lots are merged in.
constexpr bool slugIs(const char* a, const char* b) { return *a == *b && (*a == 0 || slugIs(a + 1, b + 1)); }
constexpr int identityOf(const char* slug, int from = 0) {
	return from >= kIdentityCount ? -1 : slugIs(kIdentities[from].slug, slug) ? from : identityOf(slug, from + 1);
}
constexpr int kIdLiane = identityOf("Liane");
static_assert(kIdLiane > kIdFriche, "LIANE after the nine, the guests, SPORE and FRICHE");
constexpr int kIdEpine = identityOf("Epine");  // (lot 0312 EPINE)
static_assert(kIdEpine > kIdFriche, "EPINE after the nine, the guests, SPORE and FRICHE");
constexpr int kIdGraine = identityOf("Graine");  // (lot 1212 GRAINE)
static_assert(kIdGraine > kIdFriche, "GRAINE after the nine, the guests, SPORE and FRICHE");
constexpr int kIdAtelier = identityOf("Atelier");  // (lot1512 ATELIER)
static_assert(kIdAtelier > kIdFriche, "ATELIER after the nine, the guests, SPORE and FRICHE");
constexpr int kIdLisiere = identityOf("Lisiere");
static_assert(kIdLisiere > kIdFriche, "LISIERE after the nine, the guests, SPORE and FRICHE");

// --- a knob: a cut trunk ---------------------------------------------------------------------
// Sizes (radius, px): the big one of a strip or a master, the editor's, a
// strip's second one, the trim of a MOD jack. The rings inside the cap light
// from the heart to the bark as the value grows (the last one in part: the
// value reads finely); the slit is the angle.
constexpr float kKnobBig = 17.f, kKnobMid = 12.f, kKnobSmall = 10.f, kKnobTrim = 9.f;
inline int ringsOf(float r) { return r >= 16.f ? 4 : r >= 11.f ? 3 : 2; }

// --- FORET (98 HP) -----------------------------------------------------------------------------
namespace foretGeom {
constexpr float kW = 98 * kHp;  // 1470 (80 HP before CERNES)
// The pattern screen: the 64 steps of the track chosen (left), the eight tracks (right).
constexpr float kScreenX = kMargin, kScreenY = kTop, kScreenW = 1025.f, kScreenH = 142.f;
constexpr float kGridX = 16.f, kGridY = 30.f, kCellW = 38.f, kGridH = 104.f, kGroupGap = 8.f;  // local to the screen
// The rows of the grid follow the length: one more than the steps written need (2 to 4), the
// discs as big as the rows let them (no rows of empty dots).
inline int gridRows(int length) { int r = (length + 15) / 16 + 1; return r < 2 ? 2 : r > 4 ? 4 : r; }
inline float cellH(int rows) { return kGridH / rows; }
inline float discR(int rows) { float r = cellH(rows) / 2.f - 4.f; return r > 16.f ? 16.f : r; }
constexpr float kTracksX = 672.f, kTracksY = 27.f, kRowH = 14.f, kNameW = 52.f, kMsW = 14.f, kMiniPitch = 3.5f, kMiniGap = 4.f;
// The keys under the screen: the scenes, then the tools of the row of Clip, then ENERGY.
constexpr float kKeysY = 193.f, kKeyH = 20.f, kKeyLabelY = 223.f;
constexpr float kSceneX = kMargin, kSceneW = 30.f, kScenePitch = 34.f;
constexpr float kToolX = 336.f, kToolSmallW = 30.f, kToolW = 52.f;
constexpr float kEnergyX = 780.f, kEnergyW = 260.f;
// The bay of the jacks (right of the screen): MOD IN, CV OUT, MIX; then the tracks' OUT.
constexpr float kBayX = kScreenX + kScreenW + kGutter;  // 1055
constexpr float kBayW = kW - kMargin - kBayX;            // 400
constexpr float kBayPitch = 50.f;
constexpr float kBayTitleY = 52.f, kBayJackY = 80.f, kBayLabelY = 103.f, kBayTrimY = 128.f;
constexpr float kOutTitleY = 166.f, kOutNumY = 184.f, kOutJackY = 208.f;
inline float bayCol(int c) { return kBayX + kBayPitch / 2.f + kBayPitch * c; }
// The bottom row: the editor (left), the nine strips (eight tracks and MASTER).
constexpr float kRowY = 232.f, kRowH3 = kBottom - kRowY;  // 140
constexpr float kEditorX = kMargin, kEditorW = 705.f, kEditorZoom = 1.5f;
constexpr float kStripX = kEditorX + kEditorW + kGutter, kStripW = 80.f;  // 735
constexpr int kStrips = 9;
}  // namespace foretGeom

// --- CANOPEE (84 HP) ---------------------------------------------------------------------------
namespace canopeeGeom {
constexpr float kW = 84 * kHp;  // 1260 (70 HP before CERNES)
// The canopy: SON 1, the morph and the scenes, SON 2.
constexpr float kCardY = kTop, kCardH = 88.f, kCardW = 400.f;
constexpr float kCard1X = kMargin, kCard2X = kW - kMargin - kCardW;  // 15, 845
constexpr float kMidX = kCard1X + kCardW + kGutter, kMidW = kCard2X - kGutter - kMidX;  // 430, 400
constexpr float kMorphY = 82.f, kMorphW = 300.f;
constexpr float kSceneY = 104.f, kSceneW = 28.f, kScenePitch = 34.f, kSceneH = 20.f;
// The editor and the sequence.
constexpr float kRow2Y = 140.f, kRow2H = 166.f;
constexpr float kEditorX = kMargin, kEditorW = 780.f, kEditorZoom = 1.7f;
constexpr float kSeqX = kEditorX + kEditorW + kGutter, kSeqW = kW - kMargin - kSeqX;  // 810, 435
constexpr float kSeqGridY = 22.f, kSeqCellW = 53.f, kSeqCellH = 29.f;  // local
constexpr float kSeqKeysY = 144.f, kSeqKeyH = 20.f;                    // local
// The foot: the jacks, the scope, the lines.
constexpr float kFootY = 314.f, kFootLabelY = 322.f, kFootJackY = 346.f, kFootTargetY = 366.f;
constexpr float kInX = 38.f, kJackPitch = 44.f;
constexpr float kOutX = 232.f;
constexpr float kModX = 520.f, kModPitch = 70.f, kTrimDX = 27.f;
constexpr float kCvX = 816.f;
constexpr float kScopeX = 908.f, kScopeW = 150.f, kLinesX = 1072.f;
}  // namespace canopeeGeom

}  // namespace cernes
