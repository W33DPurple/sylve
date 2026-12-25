#pragma once
// (lot 1212 GRAINE) The layout of GRAINE in the CERNES look (48 HP), without
// Rack: facades/GraineFacade.hpp draws with it, tests/test_lot1212_graine_*.cpp
// check it.
//
//   the slots     (top) eight columns, a slot each: its file's name, its wave
//                 and where it plays, its tempo and key, its mode; a click =
//                 the Push's tap on row 8 (plays it, chooses it)
//   the patterns  (middle) the 32 scenes, A1-D8, the one that plays lit
//   the bay       (foot) MOD IN 1-4 and their trims, CV OUT 1-2; TRIG IN,
//                 TRIG OUT, OUT L / R
#include "../CernesGeom.hpp"

namespace cernes {
namespace graineGeom {
constexpr float kW = 48 * kHp;  // 720: the slots, the patterns, the bay (the panel's left part)
// (lot 1212 graine2) The panel: 80 HP, the editor of the panel on the right
// (the charter, section 10: every tab of Device for the slot shown).
constexpr float kPanelW = 80 * kHp;  // 1200
constexpr float kEditorX = kW, kEditorY = kTop, kEditorW = kPanelW - kMargin - kEditorX, kEditorH = kBottom - kTop;  // 465 x 328
constexpr float kEditorZoom = 1.2f;
// The slots' well.
constexpr float kSlotsX = kMargin, kSlotsY = kTop, kSlotsW = kW - 2.f * kMargin, kSlotsH = 150.f;
constexpr float kColW = (kSlotsW - 16.f) / 8.f;
inline float colX(int c) { return kSlotsX + 8.f + kColW * c; }
constexpr float kNameY = kSlotsY + 14.f, kWaveY = kSlotsY + 28.f, kWaveH = 60.f, kInfoY = kSlotsY + 104.f, kModeY = kSlotsY + 122.f;
// The patterns.
constexpr float kScenesY = kSlotsY + kSlotsH + 10.f, kSceneH = 16.f;
constexpr float kScenePitch = (kW - 2.f * kMargin) / 8.f;
// The bay.
constexpr float kBayY = kScenesY + 4.f * (kSceneH + 4.f) + 14.f;
constexpr float kBayPitch = (kW - 2.f * kMargin) / 12.f;  // (graine2) twelve: IN L / R added
static_assert(kBayPitch >= kJackPitchMin, "two jacks side by side");
inline float bayCol(int c) { return kMargin + kBayPitch * (c + 0.5f); }
constexpr float kBayLabelY = kBayY, kBayJackY = kBayY + 22.f, kBayTrimY = kBayY + 52.f, kBayModLabelY = kBayY + 40.f;
static_assert(kBayTrimY + 12.f < kBottom, "the bay fits");
}  // namespace graineGeom
}  // namespace cernes
