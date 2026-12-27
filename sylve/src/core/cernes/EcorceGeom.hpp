#pragma once
// (2026-11-19, CERNES phase 2) The layout of ECORCE in the CERNES look
// (src/core/CHARTE_CERNES.md), without Rack: facades/EcorceFacade.hpp draws
// with it. (lot 9) 72 HP (50 before): the graph.
//
//   the graph      (top left, the first thing seen) the spectrum before and
//                  after under the curve of the EQ, its handles; the reduction
//                  of the last seconds, the stereo
//   the editor     (under it, magnified 1.5) everything the Push sets
//   the meter      (top right) the peaks, the gain reduction, SHORT TERM big
//                  against the target, the other figures beside
//   the reference  its wave, HEAR, MATCH and how much
//   MASTERS, PADS  the eight masters, the row of the pads (CUT EQ GLUE LIMIT
//                  MONO LOWS RESET A/B), four keys a line
//   the jacks      IN L, IN R, ENERGY; TARGET, OUT L, OUT R
#include "../CernesGeom.hpp"

namespace cernes {
namespace ecorceGeom {
constexpr float kW = 72 * kHp;  // 1080
// The left column: the graph, the editor.
constexpr float kLeftW = 720.f;
constexpr float kGraphX = kMargin, kGraphY = kTop, kGraphW = kLeftW, kGraphH = 180.f;  // to 224
// Local to the graph's well: the plot, the block on its right.
constexpr float kPlotX = 32.f, kPlotY = 10.f, kPlotW = 500.f, kPlotH = 150.f;  // the frequencies under it
constexpr float kSideX = 552.f, kSideW = kGraphW - 12.f - kSideX;              // 156
constexpr float kHistY = 22.f, kHistH = 78.f;
constexpr float kStereoY = 120.f, kLowsY = 139.f, kWarnY = 163.f;
constexpr float kEditorX = kMargin, kEditorY = 232.f, kEditorW = kLeftW, kEditorH = kBottom - kEditorY;  // 720 x 140
constexpr float kEditorZoom = 1.5f;
// The right column.
constexpr float kRightX = kMargin + kLeftW + kGutter;  // 750
constexpr float kRightW = kW - kMargin - kRightX;      // 315
// The meter's well, and local to it: the five bars, the loudness, the figures.
constexpr float kMeterX = kRightX, kMeterY = kTop, kMeterW = kRightW, kMeterH = 98.f;  // to 142
constexpr float kBarW = 10.f, kBarTop = 18.f, kBarBottom = 78.f;
inline float barX(int i) { return i < 3 ? 12.f + 19.f * i : 80.f + 25.f * (i - 3); }  // IN L R | GLUE LIM
constexpr float kLufsX = 138.f, kLufsY = 23.f, kLufsFont = 28.f;
constexpr float kFigX = 218.f, kFigRight = kMeterW - 10.f;
// The reference's well.
constexpr float kRefX = kRightX, kRefY = 148.f, kRefW = kRightW, kRefH = 74.f;  // to 222
constexpr float kRefPad = 9.f, kWaveY = 19.f, kWaveH = 24.f, kRefKeyY = 48.f, kRefKeyH = 20.f, kRefKeyW = 62.f;
constexpr float kAmountX = 146.f, kAmountW = 118.f;
// The keys: the masters, the pads, two lines of four.
constexpr float kKeyPitch = 80.f, kKeyW = 75.f, kKeyH = 22.f, kKeyLine = 24.f;
constexpr float kMastersY = 229.f, kPadsY = 281.f;
inline float keyX(int i) { return kRightX + (i & 3) * kKeyPitch; }
inline float keyY(float top, int i) { return top + (i >> 2) * kKeyLine; }
// The jacks, one row: IN L, IN R, ENERGY | TARGET, OUT L, OUT R.
constexpr float kBayPitch = 52.5f, kBayLabelY = 337.f, kBayY = 358.f;
inline float bayCol(int c) { return kRightX + kBayPitch * (0.5f + c); }
}  // namespace ecorceGeom
}  // namespace cernes
