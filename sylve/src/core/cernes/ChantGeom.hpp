#pragma once
// (2026-11-19, CERNES phase 2) The layout of CHANT in the CERNES look (80 HP,
// 68 before), without Rack: facades/ChantFacade.hpp draws with it,
// tests/test_cernes_machines1.cpp checks that it holds together.
//
//   the title band        who plays its notes (a key: the list of the machines)
//   the song (top left)   the phrase as a line (the melody, the counter), the
//                         chord big, the harmony guide, the eight transforms
//   the steps (top right) the 64 steps of the phrase as discs, named
//   the keys              the eight phrases (scenes) and ENERGY; the row of
//                         Clip (PAGE, LENGTH, REST, TIE, OCTAVE), PEN, PHRASE, GRID
//   the bay (bottom left) MOD IN, CV OUT, KEYS IN; MELODY, COUNTER, CLOCK, END,
//                         TRIG IN (GEN, MUTATE; 2026-12-10)
//   the editor (bottom right)
#include "../CernesGeom.hpp"

namespace cernes {
namespace chantGeom {

constexpr float kW = 80 * kHp;  // 1200
// The song.
constexpr float kSongX = kMargin, kSongY = kTop, kSongW = 465.f, kSongH = 146.f;
constexpr float kLineX = 12.f, kLineY = 32.f, kLineW = 318.f, kLineH = 70.f;    // local: the phrase line
constexpr float kGuideX = 12.f, kGuideY = 110.f, kGuideW = 318.f, kGuideH = 28.f;  // local: one octave from the root
constexpr float kTrX = 342.f, kTrY = 33.f, kTrW = 52.f, kTrPitchX = 58.f, kTrH = 22.f, kTrPitchY = 27.f;  // local: 2 x 4
// (souris) Who plays its notes: a key in the title band, before the tag.
constexpr float kPlaysX = 560.f, kPlaysY = 8.f, kPlaysW = 360.f, kPlaysH = 20.f;
// The steps.
constexpr float kStepX = kSongX + kSongW + kGutter, kStepY = kTop, kStepW = kW - kMargin - kStepX, kStepH = kSongH;  // 495, 690
constexpr float kGridX = 12.f, kGridY = 32.f, kGridH = 106.f, kCellW = 40.f, kGroupGap = 6.f;  // local
inline int gridRows(int length) { int r = (length + 15) / 16 + 1; return r < 2 ? 2 : r > 4 ? 4 : r; }
inline float cellH(int rows) { return kGridH / rows; }
inline bool stacked(int rows) { return cellH(rows) >= 40.f; }
inline float discR(int rows) {
	float r = stacked(rows) ? cellH(rows) / 2.f - 10.f : cellH(rows) / 2.f - 4.f;
	r = r > 13.f ? 13.f : r;
	return r < 8.f ? 8.f : r;
}
// The keys.
constexpr float kKeysY = kSongY + kSongH + 8.f, kKeyH = 20.f, kKeyLabelY = kKeysY + kKeyH + 10.f;  // 198, 228
constexpr float kSceneX = kMargin, kSceneW = 30.f, kScenePitch = 34.f;
constexpr float kEnergyX = 300.f, kEnergyW = kSongX + kSongW - kEnergyX;  // to 480
// The row of Clip (panel x): PAGE < >, LEN - +, REST, TIE, OCT - +, then PEN, PHRASE, GRID.
constexpr float kToolX[11] = {495.f, 529.f, 571.f, 605.f, 647.f, 701.f, 759.f, 793.f, 841.f, 933.f, 1055.f};
constexpr float kToolW[11] = {30.f, 30.f, 30.f, 30.f, 48.f, 48.f, 30.f, 30.f, 84.f, 114.f, 72.f};
// The bay and the editor.
constexpr float kRow3Y = 238.f;
constexpr float kBayX = kMargin, kBayW = kSongW;
constexpr float kBayTitleY = 248.f, kBayJackY = 270.f, kBayTargetY = 291.f;
constexpr float kOutTitleY = 311.f, kOutLabelY = 327.f, kOutJackY = 350.f;
constexpr float kModX0 = 40.f, kModPitch = 62.f, kTrimDX = 26.f;
constexpr float kCvX[2] = {304.f, 348.f};
constexpr float kKeysInX[2] = {414.f, 458.f};
// (2026-12-10) The nine outputs closer (46 px apart before), for TRIG IN: GEN, MUTATE.
constexpr float kOutX[9] = {36.f, 74.f, 112.f, 150.f, 188.f, 236.f, 274.f, 322.f, 360.f};
constexpr float kTrigInX[2] = {416.f, 454.f};
inline float modX(int i) { return kModX0 + kModPitch * i; }
constexpr float kEditorX = kStepX, kEditorY = kRow3Y, kEditorW = kStepW, kEditorH = kBottom - kRow3Y, kEditorZoom = 1.5f;

}  // namespace chantGeom
}  // namespace cernes
