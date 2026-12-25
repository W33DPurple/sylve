#pragma once
// (2026-11-19, CERNES phase 2) The layout of ORAGE in the CERNES look
// (src/core/CHARTE_CERNES.md), without Rack: facades/OrageFacade.hpp draws
// with it, tests/test_cernes_machines2.cpp checks it. 82 HP (58 before).
//
//   the chain      (top, the first thing seen) the six families in the order
//                  they run, each the map of its row of pads: its eight effects,
//                  lit when they play (a click = the family on / off)
//   the storm      (top right) the transition as a rising arc and its countdown,
//                  TENSION, what is recorded / played
//   the editor     (left, magnified 1.5) everything the Push sets
//   SCENES         (right) the eight scenes as keys, the mode / the crossfader
//   the scope      (right) before / after, left over right, the spectrum;
//                  UNLATCH, MASTER INSERT, what GATE plays
//   the foot       IN L / R, SC, ENERGY, GATE, SLOT, VOX; IMPACT, PROGRESS;
//                  OUT L / R; MOD 1-4 with AMOUNT and target; CV OUT 1-2;
//                  what the encoders of Core play, the TRANS MAP
#include "../CernesGeom.hpp"

namespace cernes {
namespace orageGeom {
constexpr float kW = 82 * kHp;  // 1230
// The chain.
constexpr float kChainX = kMargin, kChainY = kTop, kChainW = 905.f, kChainH = 100.f;  // to 144
constexpr float kCardX = 6.f, kCardY = 8.f, kCardW = 136.f, kCardPitch = 150.f, kCardH = 86.f;  // local
constexpr float kFxRow0 = 32.f, kFxRowPitch = 15.f;                                         // local to a card
// The storm, right of the chain.
constexpr float kStormX = kChainX + kChainW + kGutter;  // 935
constexpr float kStormW = kW - kMargin - kStormX;       // 280
constexpr float kArcCx = kStormX + 52.f, kArcCy = 94.f, kArcR = 38.f;
constexpr float kTensionX = kStormX + 120.f, kTensionTitleY = 54.f, kTensionY = 66.f;
constexpr float kStateY = 96.f;
// The editor.
constexpr float kRow2Y = kChainY + kChainH + kGutter;  // 159
constexpr float kRow2H = 304.f - kRow2Y;               // 145
constexpr float kEditorX = kMargin, kEditorW = 705.f, kEditorZoom = 1.5f;
// The right of the editor.
constexpr float kRightX = kEditorX + kEditorW + kGutter;  // 735
constexpr float kRightW = kW - kMargin - kRightX;         // 480
constexpr float kSceneTitleY = kRow2Y + 6.f, kSceneY = kRow2Y + 16.f, kSceneW = 40.f, kScenePitch = 46.f, kSceneH = 24.f;
constexpr float kModeX = kRightX + 8 * kScenePitch + 6.f;
constexpr float kScopeX = kRightX, kScopeY = kRow2Y + 52.f, kScopeW = 290.f, kScopeH = 304.f - (kRow2Y + 52.f);  // 93
constexpr float kSideX = kScopeX + kScopeW + kGutter, kSideW = kW - kMargin - (kScopeX + kScopeW + kGutter);   // 160
constexpr float kUnlatchY = kScopeY + 2.f, kUnlatchH = 24.f;
constexpr float kInsertLineY = kScopeY + 46.f, kGateLineY = kScopeY + 68.f;
// The foot.
constexpr float kFootY = 314.f, kFootLabelY = 322.f, kFootJackY = 346.f, kFootTargetY = 366.f;
constexpr float kInX = 36.f, kInPitch = 44.f;           // IN L, IN R, SC, ENERGY, GATE, SLOT, VOX
constexpr float kOutX = 366.f, kOutPitch = 48.f;        // IMPACT, PROGRESS
constexpr float kMainX = 488.f, kMainPitch = 44.f;      // OUT L, OUT R
constexpr float kModX = 598.f, kModPitch = 70.f, kTrimDX = 27.f;
constexpr float kCvX = 898.f, kCvPitch = 44.f;
constexpr float kLinesX = 1000.f;                       // the encoders of Core, the TRANS MAP
}  // namespace orageGeom
}  // namespace cernes
