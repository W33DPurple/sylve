#pragma once
// (2026-11-19, CERNES phase 2) The layout of RECOLTE in the CERNES look
// (src/core/CHARTE_CERNES.md), without Rack: facades/RecolteFacade.hpp draws
// with it, tests/test_cernes_machines2.cpp checks it. 80 HP (36 before).
//
//   the lanes      (left, full height, the first thing seen) the eight takes
//                  as waveforms, their head, slices, state; PLAY REC RETRO CLEAR
//                  as keys at the left of each lane
//   the track      (top right) the track chosen big in its colour, its state
//   SCENES         (top right) the eight scenes as keys, the tempo under them
//   the editor     (right, magnified 1.5) everything the Push sets
//   the foot       IN L / R, MOD 1-4 with their AMOUNT and target, CV OUT 1-2,
//                  TRACK OUT 1-8 in their colours, OUT L / R
#include "../CernesGeom.hpp"

namespace cernes {
namespace recolteGeom {
constexpr float kW = 80 * kHp;  // 1200
// The lanes' well.
constexpr float kLanesX = kMargin, kLanesY = kTop, kLanesW = 450.f, kLanesH = 256.f;  // to 300
// Local to the well.
constexpr float kLane0Y = 9.f, kLanePitch = 30.f, kLaneH = 28.f;
constexpr float kNameX = 12.f;                         // the number and the source, the bars under
constexpr float kKeyX = 86.f, kKeySize = 22.f, kKeyPitch = 25.f;
constexpr float kMsX = kKeyX + 4 * kKeyPitch - 1.f, kMsW = 34.f;  // (souris) M and S
constexpr float kWaveX = kMsX + kMsW + 5.f;            // 224
constexpr float kWaveW = kLanesW - kWaveX - 10.f;      // 216
// The right: the track chosen, the scenes, the editor.
constexpr float kRightX = kLanesX + kLanesW + kGutter;  // 480
constexpr float kRightW = kW - kMargin - kRightX;       // 705
constexpr float kCardY = kTop, kCardW = 320.f, kCardH = 80.f;
constexpr float kScenesX = kRightX + kCardW + kGutter;  // 815
constexpr float kSceneTitleY = 52.f, kSceneY = 64.f, kSceneW = 40.f, kScenePitch = 46.f, kSceneH = 24.f;
constexpr float kTempoY = 110.f;
constexpr float kEditorY = kCardY + kCardH + kGutter;  // 139
constexpr float kEditorH = 300.f - kEditorY;            // 161
constexpr float kEditorZoom = 1.5f;
// The foot.
constexpr float kFootY = 314.f, kFootLabelY = 322.f, kFootJackY = 346.f, kFootTargetY = 366.f;
constexpr float kInX = 38.f, kJackPitch = 44.f;           // IN L, IN R
constexpr float kModX = 148.f, kModPitch = 70.f, kTrimDX = 27.f;
constexpr float kCvX = 448.f;                             // CV 1, CV 2
constexpr float kTrackX = 578.f, kTrackPitch = 52.f;      // T1..T8
constexpr float kOutX = 1060.f, kOutPitch = 52.f;         // L, R
}  // namespace recolteGeom
}  // namespace cernes
