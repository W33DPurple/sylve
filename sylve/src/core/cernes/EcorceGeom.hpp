#pragma once
// (2026-11-19, CERNES phase 2) The layout of ECORCE in the CERNES look
// (src/core/CHARTE_CERNES.md), without Rack: facades/EcorceFacade.hpp draws
// with it, tests/test_cernes_machines2.cpp checks it. 50 HP (24 before).
//
//   the meter      (top left, the first thing seen) the peaks, the gain
//                  reduction, SHORT TERM big against the target, the other
//                  figures beside
//   the jacks      (top right) IN L, IN R, ENERGY; TARGET, OUT L, OUT R; ENERGY
//   MASTERS        the eight masters as keys, their names in them
//   PADS           the row of the pads (CUT EQ GLUE LIMIT MONO BASSES RESET A/B)
//   the editor     (the foot, magnified 1.5) everything the Push sets
#include "../CernesGeom.hpp"

namespace cernes {
namespace ecorceGeom {
constexpr float kW = 50 * kHp;  // 750
// The meter's well.
constexpr float kMeterX = kMargin, kMeterY = kTop, kMeterW = 505.f, kMeterH = 116.f;  // to 160
// Local to the well: the five bars, the loudness.
constexpr float kBarX = 18.f, kBarW = 12.f, kBarPitch = 24.f, kGrGap = 14.f;
constexpr float kBarTop = 26.f, kBarBottom = kMeterH - 22.f;
inline float barX(int i) { return kBarX + i * kBarPitch + (i >= 3 ? kGrGap : 0.f); }  // IN L R | GLUE LIM
constexpr float kLufsX = 170.f, kLufsY = 48.f, kLufsFont = 40.f;
constexpr float kFigX = 350.f, kFigRight = kMeterW - 14.f;  // INTEGRATED, MOMENTARY, TRUE PEAK
// The jacks, right of the meter.
constexpr float kBayX = kMeterX + kMeterW + kGutter;  // 535
constexpr float kBayW = kW - kMargin - kBayX;          // 200
constexpr float kBayPitch = 66.f;
inline float bayCol(int c) { return kBayX + 34.f + kBayPitch * c; }
constexpr float kInLabelY = 52.f, kInJackY = 76.f;
constexpr float kOutLabelY = 106.f, kOutJackY = 130.f;
constexpr float kEnergyY = 155.f;
// The keys: the masters, the pads.
constexpr float kRowLabelX = kMargin, kKeysX = 92.f, kKeyW = 76.f, kKeyPitch = 81.f, kKeyH = 22.f;
constexpr float kMastersY = 170.f, kPadsY = 199.f;
// The editor.
constexpr float kEditorX = kMargin, kEditorY = 232.f, kEditorW = kW - 2.f * kMargin, kEditorH = kBottom - kEditorY;  // 720 x 140
constexpr float kEditorZoom = 1.5f;
}  // namespace ecorceGeom
}  // namespace cernes
