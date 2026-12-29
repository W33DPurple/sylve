#pragma once
// (v3 LIANE) The layout of LIANE in the CERNES look (60 HP), without Rack:
// facades/LianeFacade.hpp draws with it, tests/test_liane.cpp checks it.
//
//   the lianes    (top left) the four lianes as rows of eight discs: the step
//                 that plays lit, the target and the division beside
//   the bay       (top right) MOD IN 1-4 and their trims, CV OUT 1-2; OUT L/R;
//                 GATE 1-4 and PITCH 1-4 (each liane's jacks)
//   the keys      the scenes, the eight styles of GEN of a page, MUTATE, the page
//   the editor    (the foot, magnified 1.5) everything the Push sets
#include "../CernesGeom.hpp"

namespace cernes {
namespace lianeGeom {
constexpr float kW = 60 * kHp;  // 900
// The lianes' well.
constexpr float kLanesX = kMargin, kLanesY = kTop, kLanesW = 480.f, kLanesH = 120.f;  // to 164
constexpr float kRowY0 = 20.f, kRowPitch = 24.f;  // local: the first row, the next
constexpr float kNameX = 12.f, kMuteX = 67.f, kDiscX = 96.f, kDiscPitch = 34.f, kDiscR = 10.f;
constexpr float kInfoX = kDiscX + 8 * kDiscPitch + 8.f;  // the target, the division
// The bay.
constexpr float kBayX = kLanesX + kLanesW + kGutter;  // 510
constexpr float kBayW = kW - kMargin - kBayX;          // 375
constexpr float kBayPitch = 60.f;
inline float bayCol(int c) { return kBayX + 30.f + kBayPitch * c; }
constexpr float kBayTitleY = 50.f, kBayJackY = 72.f, kBayLabelY = 93.f, kBayTrimY = 112.f;
constexpr float kRow2LabelY = 136.f, kRow2JackY = 158.f;  // GATE 1-4, OUT L R
constexpr float kRow3LabelY = 184.f, kRow3JackY = 206.f;  // PITCH 1-4
// The keys.
constexpr float kKeysY = 172.f, kKeyH = 20.f;                     // the scenes, under the lianes
constexpr float kSceneX = kMargin, kScenePitch = 34.f, kSceneW = 30.f;
// (v4 balayage) the eight styles of the page shown, MUTATE, then the page key
// (1/2 > : the next page of styles): ten keys.
constexpr float kGenY = 200.f, kGenX = kMargin, kGenW = 44.f, kGenPitch = 47.f;
constexpr int kGenKeys = 10;  // 8 styles, MUTATE, the page
// The editor.
constexpr float kEditorX = kMargin, kEditorY = 232.f, kEditorW = kW - 2.f * kMargin, kEditorH = kBottom - kEditorY;  // 870 x 140
constexpr float kEditorZoom = 1.5f;
}  // namespace lianeGeom
}  // namespace cernes
