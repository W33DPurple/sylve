#pragma once
// (lot 0312 ÉPINE) The layout of ÉPINE in the CERNES look (60 HP), without
// Rack: facades/EpineFacade.hpp draws with it, tests/test_epine.cpp checks it.
//
//   the pads      (top left) the 64 pads as an 8 x 8 grid of discs in the
//                 colour of their family (lit when they ring), the pad chosen
//                 beside: its family, its eight knobs, the lane of its row
//   the bay       (top right) MOD IN 1-4 and their trims, CV OUT 1-2; TRIG IN,
//                 TRIG OUT, OUT L / R
//   the keys      the scenes, the eight styles of GEN of a page, MUTATE, DICE,
//                 the page
//   the editor    (the foot, magnified 1.5) everything the Push sets
#include "../CernesGeom.hpp"

namespace cernes {
namespace epineGeom {
constexpr float kW = 60 * kHp;  // 900
// The pads' well.
constexpr float kPadsX = kMargin, kPadsY = kTop, kPadsW = 480.f, kPadsH = 124.f;  // to 168
constexpr float kCell = 14.f, kDiscR = 5.5f;
constexpr float kGridX = kPadsX + 12.f, kGridY = kPadsY + 6.f;  // the grid: row 8 at the top
constexpr float kInfoX = kGridX + 8 * kCell + 16.f;             // the pad chosen
constexpr float kInfoW = kPadsX + kPadsW - kInfoX - 10.f;
// The bay.
constexpr float kBayX = kPadsX + kPadsW + kGutter;  // 510
constexpr float kBayW = kW - kMargin - kBayX;       // 375
constexpr float kBayPitch = 60.f;
inline float bayCol(int c) { return kBayX + 30.f + kBayPitch * c; }
constexpr float kBayTitleY = 50.f, kBayJackY = 72.f, kBayLabelY = 93.f, kBayTrimY = 112.f;
constexpr float kRow2LabelY = 138.f, kRow2JackY = 160.f;  // TRIG IN, TRIG OUT, OUT L R
// The keys.
constexpr float kKeysY = 176.f, kKeyH = 20.f;  // the scenes, under the pads
constexpr float kSceneX = kMargin, kScenePitch = 34.f, kSceneW = 30.f;
// The eight styles of the page shown, MUTATE, DICE, the page key: eleven keys.
constexpr float kGenY = 202.f, kGenX = kMargin, kGenW = 40.f, kGenPitch = 43.f;
constexpr int kGenKeys = 11;
// The editor.
constexpr float kEditorX = kMargin, kEditorY = 230.f, kEditorW = kW - 2.f * kMargin, kEditorH = kBottom - kEditorY;  // 870 x 142
constexpr float kEditorZoom = 1.5f;
}  // namespace epineGeom
}  // namespace cernes
