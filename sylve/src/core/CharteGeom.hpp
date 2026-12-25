#pragma once
// (2026-11-19, REANALYSE4 panneaux) The numbers of the chart of the panels
// (facades/Charte.hpp draws with them), without Rack: tests/test_charte.cpp
// checks that they hold together (the column inside every panel, the foot
// under the editors, the least size of a text).
//
// Pixels of the panel = points at 100 % zoom. A panel is 380 px high.

namespace charte {

constexpr float kPanelH = 380.f;

// --- text ----------------------------------------------------------------------------------
constexpr float kMinFont = 7.5f;      // nothing smaller on a panel
constexpr float kLabelFont = 8.f;     // the label of a jack, a section's title
constexpr float kTitleFont = 18.f;    // the machine's name
constexpr float kSubtitleFont = 8.f;  // what it is, beside the name

// --- the title band --------------------------------------------------------------------------
constexpr float kHeaderH = 30.f;
constexpr float kTitleX = 12.f, kTitleY = 15.5f;
constexpr float kTagFromRight = 236.f;        // the PUSH tag: x = width - this (its status 170 px)
constexpr float kTagStatus = 170.f;
constexpr float kTagFromRightNarrow = 176.f;  // ECORCE, RECOLTE (status 110 px)
constexpr float kTagStatusNarrow = 110.f;
constexpr float kTagW = 50.f;                 // the tag itself (facade::PushTag)
constexpr float kInsertFromRight = 300.f;     // the insert's centre: x = width - this
constexpr float kInsertW = 112.f;

// --- the column of the assignable jacks ------------------------------------------------------
constexpr float kColW = 120.f;  // 8 HP at the right edge
constexpr float kColTop = 36.f, kColBottom = 376.f;
constexpr float kModRowY[4] = {72.f, 122.f, 172.f, 222.f};
constexpr float kCvOutY[2] = {288.f, 334.f};
constexpr float kModJackDX = 30.f, kModKnobDX = 82.f, kModLabelDX = 56.f;  // from the column's left edge
constexpr float kJackR = 12.f;  // half a PJ301M
inline float colX(float panelW) { return panelW - kColW; }

// --- the foot ----------------------------------------------------------------------------------
constexpr float kFootTop = 316.f;
constexpr float kFootLabelY = 328.f;  // the label, above the jack
constexpr float kFootJackY = 354.f;   // the jack's centre

}  // namespace charte
