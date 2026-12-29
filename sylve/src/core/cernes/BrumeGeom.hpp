#pragma once
// (2026-11-19, CERNES phase 2) The layout of BRUME in the CERNES look
// (src/core/CHARTE_CERNES.md), without Rack: facades/BrumeFacade.hpp draws
// with it, tests/test_cernes_machines2.cpp checks it. 74 HP (58 before).
//
//   the sky        (top left, the first thing seen) the atmosphere big, the
//                  morph or the voyage, ABSORB / FREEZE / VOYAGE; the eight
//                  layers as layers of mist over the horizon, the spectrum behind
//   the editor     (bottom left, magnified 1.5) everything the Push sets
//   SCENES         (top right) the eight atmospheres as keys, ENERGY under them
//   the bay        (right) IN (ABS L, ABS R, V/OCT, GATE) and OUT L / R; the
//                  eight LAYER OUT in their colours; the eight MODULATOR OUT;
//                  MOD IN 1-4 with their AMOUNT and target, CV OUT 1-2
#include "../CernesGeom.hpp"

namespace cernes {
namespace brumeGeom {
constexpr float kW = 74 * kHp;  // 1110
// The sky and the editor (the left).
constexpr float kSkyX = kMargin, kSkyY = kTop, kSkyW = 720.f, kSkyH = 160.f;  // to 204
constexpr float kLine1Y = 18.f;                                              // local: the atmosphere
constexpr float kLayerBase = kSkyH - 8.f, kLayerGap = 14.f, kLayerTall = 18.f;  // local: the mist
// (souris) M and S of each layer, left of its name.
constexpr float kMuteX = 13.f, kMsW = 16.f, kMsH = 12.f, kSoloX = kMuteX + kMsW + 2.f, kNameX = kSoloX + kMsW + 7.f;
inline float msY(int l) { return kLayerBase - l * kLayerGap - 4.5f - kMsH / 2.f; }
constexpr float kEditorX = kMargin, kEditorY = kSkyY + kSkyH + kGutter, kEditorW = kSkyW;  // 219
constexpr float kEditorH = kBottom - kEditorY;                                             // 153
constexpr float kEditorZoom = 1.5f;
// The right.
constexpr float kRightX = kSkyX + kSkyW + kGutter;  // 750
constexpr float kRightW = kW - kMargin - kRightX;   // 345
constexpr float kSceneTitleY = 50.f, kSceneY = 60.f, kSceneW = 36.f, kScenePitch = 44.f, kSceneH = 24.f;
constexpr float kEnergyY = 104.f;
// The bay.
constexpr float kIoTitleY = 126.f, kIoLabelY = 142.f, kIoJackY = 164.f;
constexpr float kIoPitch = 57.f;
inline float ioCol(int c) { return kRightX + 30.f + kIoPitch * c; }  // ABS L, ABS R, V/OCT, GATE, L, R
constexpr float kLayerTitleY = 192.f, kLayerNumY = 206.f, kLayerJackY = 226.f;
constexpr float kModOutTitleY = 252.f, kModOutNumY = 266.f, kModOutJackY = 286.f;
constexpr float kRowPitch = 43.f;
inline float rowCol(int c) { return kRightX + 22.f + kRowPitch * c; }  // the eight of a row
constexpr float kModTitleY = 312.f, kModJackY = 336.f, kModTargetY = 358.f;
constexpr float kModX = kRightX + 18.f, kModPitch = 66.f, kTrimDX = 26.f;
constexpr float kCvX = kRightX + 282.f, kCvPitch = 44.f;
}  // namespace brumeGeom
}  // namespace cernes
