#pragma once
// (2026-11-19, CERNES phase 2, lot invites) Push Session in CERNES, without
// Rack: the band, the screen of the columns (what each instrument plays), the
// clip matrix (the pads, at the scale of Push Core's device: the same
// millimetres as core/PushLayout.hpp, so a click lands on the same pad) and
// the scene buttons. The strip of before (90 px of frames and help lines) is
// gone: the panel is the matrix. instruments/Session.cpp draws with these
// numbers; tests/test_cernes_invites.cpp checks them.
#include "../CernesGeom.hpp"
#include "../PushLayout.hpp"

namespace cernes {
namespace sessionGeom {

constexpr int kHpWide = 25;             // 29 HP before (a strip of 90 px, then the pads)
constexpr float kW = kHpWide * kHp;     // 375
constexpr float kScale = pushpanel::kScale;  // px a millimetre of the device, as on Core
/// The device's millimetre at the panel's left edge, less a margin: the pads
/// start one HP in (the crop of before plus kGridDX px).
constexpr float kGridDX = 9.f;
constexpr float kOriginX = -pushpanel::kSessionCropX * kScale + kGridDX;

constexpr float colX(int c) { return kOriginX + pushlayout::kPadCx[c] * kScale; }
constexpr float padW() { return pushlayout::kPadW * kScale; }
constexpr float padTop() { return (pushlayout::kPadCy[7] - pushlayout::kPadH / 2.f) * kScale; }   // the top row
constexpr float padBottom() { return (pushlayout::kPadCy[0] + pushlayout::kPadH / 2.f) * kScale; }
constexpr float sceneX() { return kOriginX + pushlayout::kScene[0].cx * kScale; }
constexpr float sceneRight() { return kOriginX + (pushlayout::kScene[0].cx + pushlayout::kScene[0].w / 2.f) * kScale; }

// The screen over the pads: the line (the status, the page of scenes, ON THE
// BAR), then a column head over each pad column (its instrument, the pattern
// it plays) and over the scene buttons (SCENE, the page).
constexpr float kScreenX = kMargin, kScreenY = kTop;
constexpr float kScreenW = kW - 2.f * kMargin;
constexpr float kScreenBottomGap = 8.f;
constexpr float screenH() { return padTop() - kScreenBottomGap - kScreenY; }
constexpr float kLineY = 13.f;    // local
constexpr float kNameY = 40.f;    // local: the instrument (11 px)
constexpr float kStateY = 60.f;   // local: its pattern (13 px)

}  // namespace sessionGeom
}  // namespace cernes
