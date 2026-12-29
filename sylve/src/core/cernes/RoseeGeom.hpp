#pragma once
// (2026-11-19, CERNES phase 2) The layout of ROSEE in the CERNES look (90 HP,
// 60 before), without Rack: facades/RoseeFacade.hpp draws with it,
// tests/test_cernes_machines1.cpp checks that it holds together.
//
//   the lanes (top left)    the eight voices alive under the sky of the day:
//                           the climate big, a lane a voice, its scope
//   the stages (top middle) the 32 stages of the voice selected as discs, named
//   the bay (top right)     MOD IN 1-4 with their AMOUNT, CV OUT 1-2
//   the keys                the eight climates (scenes), the row of Clip and
//                           the sequencer's actions, ENERGY (the weather)
//   the editor (bottom left)
//   the voices' jacks       (bottom right) OUT / GATE / PITCH of each voice
//                           under its number, POLY, IN, MIX
#include "../CernesGeom.hpp"

namespace cernes {
namespace roseeGeom {

constexpr float kW = 90 * kHp;  // 1350
constexpr float kRow1Y = kTop, kRow1H = 146.f;
// The lanes.
constexpr float kLanesX = kMargin, kLanesW = 372.f;
constexpr float kLaneX0 = 14.f, kLaneW = 43.f;                  // local
constexpr float kLaneNameY = 36.f, kLaneTop = 46.f, kLaneBottom = 104.f;
constexpr float kMsY = 107.f, kMsH = 13.f;  // (souris) M and S of each voice
constexpr float kScopeTop = 122.f, kScopeBottom = 138.f;
// The stages.
constexpr float kStepX = kLanesX + kLanesW + kGutter, kStepW = 618.f;  // 402
constexpr float kGridX = 12.f, kGridY = 30.f, kCellW = 36.f, kGroupGap = 6.f, kCellH = 55.f;  // local, two rows
constexpr float kDiscR = 12.f;
// The bay.
constexpr float kBayX = kStepX + kStepW + kGutter, kBayW = kW - kMargin - kBayX;  // 1035, 300
constexpr float kBayTitleY = 62.f, kBayJackY = 98.f, kBayLabelY = 124.f, kBayTrimY = 156.f;  // spread on the row's height
inline float bayCol(int c) { return kBayX + 25.f + 50.f * c; }
// The keys.
constexpr float kKeysY = kRow1Y + kRow1H + 8.f, kKeyH = 20.f, kKeyLabelY = kKeysY + kKeyH + 10.f;  // 198, 228
constexpr float kSceneX = kMargin, kSceneW = 30.f, kScenePitch = 34.f;
// PAGE < >, LEN - +, REST, TIE, OCT - +, NEW, DOUBLE, UNDO, REDO, PEN (panel x).
constexpr int kTools = 13;
constexpr float kToolX[kTools] = {312.f, 346.f, 388.f, 422.f, 464.f, 516.f, 574.f, 608.f, 650.f, 706.f, 772.f, 828.f, 890.f};
constexpr float kToolW[kTools] = {30.f, 30.f, 30.f, 30.f, 46.f, 46.f, 30.f, 30.f, 50.f, 60.f, 50.f, 50.f, 70.f};
constexpr float kEnergyX = 1000.f, kEnergyW = kW - kMargin - kEnergyX;
// The editor and the voices' jacks.
constexpr float kRow3Y = 238.f;
constexpr float kEditorX = kMargin, kEditorY = kRow3Y, kEditorW = 705.f, kEditorH = kBottom - kRow3Y, kEditorZoom = 1.5f;
constexpr float kJacksX = kEditorX + kEditorW + kGutter, kJacksW = kW - kMargin - kJacksX;  // 735, 600
constexpr float kJackNumY = 250.f;
constexpr float kJackRowY[3] = {272.f, 310.f, 348.f};
constexpr float kRowNameX = kJacksX + 10.f;
constexpr float kVoiceX0 = 800.f, kVoicePitch = 40.f;
inline float voiceX(int v) { return kVoiceX0 + kVoicePitch * v; }
constexpr float kPolyX = 1118.f, kInX = 1194.f, kMixX = 1282.f;  // a column each, the words at the right

}  // namespace roseeGeom
}  // namespace cernes
