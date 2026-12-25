#pragma once
// (2026-11-19, CERNES phase 2) The layout of RACINE in the CERNES look (72 HP,
// 48 before), without Rack: facades/RacineFacade.hpp draws with it,
// tests/test_cernes_machines1.cpp checks that it holds together.
//
//   main (left)    the pattern screen (the 64 steps as discs, named), the keys
//                  under it (the scenes, LATCH ROLL SEQ ACCENT, OCT), the editor
//   column (right) the sound (A, the morph, B, the scope and the two bands),
//                  the bay of every jack (MOD IN / CV OUT, IN / MIX, OUT)
#include "../CernesGeom.hpp"

namespace cernes {
namespace racineGeom {

constexpr float kW = 72 * kHp;  // 1080
// The pattern screen.
constexpr float kScreenX = kMargin, kScreenY = kTop, kScreenW = 705.f, kScreenH = 146.f;
constexpr float kGridX = 12.f, kGridY = 32.f, kGridH = 106.f, kCellW = 41.f, kGroupGap = 6.f;  // local
inline int gridRows(int length) { int r = (length + 15) / 16 + 1; return r < 2 ? 2 : r > 4 ? 4 : r; }
inline float cellH(int rows) { return kGridH / rows; }
/// A row tall enough: the disc above, its note under it; else side by side.
inline bool stacked(int rows) { return cellH(rows) >= 40.f; }
inline float discR(int rows) {
	float r = stacked(rows) ? cellH(rows) / 2.f - 10.f : cellH(rows) / 2.f - 4.f;
	r = r > 13.f ? 13.f : r;
	return r < 8.f ? 8.f : r;
}
// The keys under the screen.
constexpr float kKeysY = kScreenY + kScreenH + 8.f, kKeyH = 20.f, kKeyLabelY = kKeysY + kKeyH + 10.f;  // 198, 228
constexpr float kSceneX = kMargin, kSceneW = 30.f, kScenePitch = 34.f;
constexpr float kPlayX = 312.f, kPlayW = 54.f, kPlayPitch = 60.f;  // LATCH ROLL SEQ ACCENT
constexpr float kOctX = 572.f, kOctW = 30.f, kOctPitch = 34.f;     // OCT - +
// The editor.
constexpr float kEditorX = kMargin, kEditorY = 238.f, kEditorW = kScreenW, kEditorH = kBottom - kEditorY, kEditorZoom = 1.5f;
// The column: the sound, then the bay.
constexpr float kColX = kScreenX + kScreenW + kGutter, kColW = kW - kMargin - kColX;  // 735, 330
constexpr float kSoundY = kTop, kSoundH = kScreenH;
constexpr float kRowAY = 16.f, kRowBY = 38.f, kMorphY = 62.f, kDoseY = 78.f;  // local
constexpr float kMorphX0 = 16.f, kMorphX1 = kColW - 16.f;
constexpr float kScopeX = 12.f, kScopeY = 88.f, kScopeW = 250.f, kScopeH = 50.f;  // local
constexpr float kBandsX = kScopeX + kScopeW + 12.f;                             // SUB, BODY meters
constexpr float kBayY = kKeysY;
constexpr float kBayTitleY = 208.f, kBayJackY = 232.f, kBayLabelY = 253.f, kBayTrimY = 274.f;
constexpr float kRow2LabelY = 296.f, kRow2JackY = 316.f, kRow3LabelY = 340.f, kRow3JackY = 360.f;
constexpr float kBayPitch = 50.f;
inline float bayCol(int c) { return kColX + 30.f + kBayPitch * c + (c >= 4 ? 20.f : 0.f); }  // MOD 0-3, then 4-5
// Row 3: CV GATE | SUB BODY | SEND.
inline float outCol(int i) { return kColX + 30.f + kBayPitch * i + (i >= 2 ? 10.f : 0.f) + (i >= 4 ? 25.f : 0.f); }

}  // namespace racineGeom
}  // namespace cernes
