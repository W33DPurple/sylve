#pragma once
// (2026-11-19, CERNES phase 2, lot invites; 2026-11-20 on volume2's Core: 16
// channels, 4 buses; the console view) Push Core in CERNES, without Rack.
//   left    the jacks of channels 1-8: IN L / R, DIRECT L / R, a line each
//   centre  by default the CONSOLE: the transport (a screen: tempo, root and
//           mood, the state of the Push; PLAY, CLICK; TEMPO, SWING, MASTER),
//           then the 16 channels in two rows of 8 strips of one size (number,
//           name in its colour, pan, fader + VU, M S). The key PADS (right
//           band) shows instead the virtual Push, played with the mouse
//           (VirtualPush, 480 px, the same box).
//   right   the band of the device's state and PADS, then the bay in titled
//           groups: MAIN and CUE, CLOCK (its input, its outputs, CLICK), QUANT
//           (its input, V/OCT, SCALE) with ROOT / MOOD, then the four BUSES A-D
//           one line each: SEND L / R, RETURN L / R, LEVEL
// 48 HP before (two strips of 8 HP around the Push): 62 HP. core/PushCore.cpp
// draws with these numbers; tests/test_cernes_invites.cpp checks them.
#include "../CernesGeom.hpp"

namespace cernes {
namespace coreGeom {

constexpr int kHpWide = 62;
constexpr float kW = kHpWide * kHp;                       // 930
constexpr float kLeftW = 210.f;                            // 14 HP
constexpr float kDeviceW = 480.f;                          // VirtualPush's box (core/PushLayout.hpp kRightX - kLeftWidth)
constexpr float kRightX = kLeftW + kDeviceW;               // 690
constexpr float kRightW = kW - kRightX;                    // 240
constexpr int kChannels = 16, kJackChannels = 8, kBuses = 4;

// --- the jacks of channels 1-8 (left) ----------------------------------------------------------
constexpr float kNumX = kMargin + 9.f;                     // the channel's number, in its colour
constexpr float kInLX = 58.f, kInRX = 96.f;                // IN L / R
constexpr float kDirLX = 144.f, kDirRX = 182.f;            // DIRECT L / R (before the fader)
constexpr float kGroupY = 46.f;                            // IN, DIRECT over their columns
constexpr float kSideY = 59.f;                             // L, R under them
constexpr float kRowY0 = 80.f, kRowPitch = 38.f;           // the eight lines
constexpr float rowY(int i) { return kRowY0 + i * kRowPitch; }

// --- the console (centre) ----------------------------------------------------------------------
constexpr float kConX0 = kLeftW, kConX1 = kRightX;
// The transport line.
constexpr float kTrY0 = 42.f, kTrH = 50.f;                 // the screen's well
constexpr float kScreenX = kConX0 + kMargin, kScreenW = 150.f;
constexpr float kKeyW = 38.f, kKeyH = 22.f;                // PLAY, CLICK: a key, its word under it
constexpr float kKeyY = kTrY0 + 7.f;
constexpr float kPlayX = kScreenX + kScreenW + 16.f;       // left of PLAY
constexpr float kClickX = kPlayX + kKeyW + 10.f;
constexpr float kTrKnobY = kTrY0 + 18.f;                   // TEMPO, SWING, MASTER
constexpr float kTrLabelY = kTrY0 + 42.f;                  // the words under the keys and knobs
constexpr float kTempoX = kClickX + kKeyW + 36.f, kSwingX = kTempoX + 58.f, kMasterX = kConX1 - kMargin - 30.f;
// The strips: two rows of eight, one size.
constexpr float kStripW = (kConX1 - kConX0) / 8.f;         // 60
constexpr float kStripY0 = 100.f, kStripH = 136.f;
constexpr float stripX(int i) { return kConX0 + kStripW * (i % 8); }
constexpr float stripCx(int i) { return stripX(i) + kStripW / 2.f; }
constexpr float stripY(int i) { return kStripY0 + kStripH * (i / 8); }
constexpr float kNumDy = 10.f;                             // the number
constexpr float kNameDy = 24.f;                            // the name, in its colour
constexpr float kPanDy = 46.f;                             // the pan knob
constexpr float kFaderDy0 = 62.f, kFaderLen = 52.f;        // the fader's track, top to bottom
constexpr float kFaderDx = -8.f, kVuDx = 8.f, kVuW = 4.f;  // the track and the VU, from the strip's centre
constexpr float kMsDy = 120.f, kMsW = 18.f, kMsH = 14.f, kMsGap = 3.f;
constexpr float msX(int i) { return stripCx(i) - kMsW - kMsGap / 2.f; }  // M; S at msX + kMsW + kMsGap
constexpr float msY(int i) { return stripY(i) + kMsDy; }

// --- the bay (right) ---------------------------------------------------------------------------
constexpr float kBayX0 = kRightX + kMargin, kBayX1 = kW - kMargin;  // 705 .. 915
constexpr float kPadsW = 42.f, kPadsH = 20.f;              // the key PADS, in the band
constexpr float kPadsX = kBayX1 - kPadsW, kPadsY = (kHeaderH - kPadsH) / 2.f;
constexpr float kBayPitch = 42.f;                          // five places a line
constexpr float bayX(int c) { return kBayX0 + kBayPitch * (c + 0.5f); }
constexpr float kLineTitleY0 = 46.f, kLinePitch = 58.f;    // a group's title, its labels, its jacks
constexpr float lineTitleY(int l) { return kLineTitleY0 + l * kLinePitch; }
constexpr float lineLabelY(int l) { return lineTitleY(l) + 15.f; }
constexpr float lineJackY(int l) { return lineTitleY(l) + 35.f; }
constexpr int kLines = 3;  // MAIN · CUE, CLOCK, QUANT · ROOT / MOOD

// The buses: a letter, then SEND L R, RETURN L R, LEVEL.
constexpr float kBusTitleY = lineTitleY(kLines) + 6.f;     // 226
constexpr float kBusLetterX = kBayX0 + 8.f;
constexpr float kBusX0 = kBayX0 + 19.f, kBusPitch = 39.f;
constexpr float busX(int c) { return kBusX0 + kBusPitch * (c + 0.5f); }
constexpr float kBusRowY0 = kBusTitleY + 25.f, kBusRowPitch = 32.f;
constexpr float busY(int b) { return kBusRowY0 + b * kBusRowPitch; }

}  // namespace coreGeom
}  // namespace cernes
