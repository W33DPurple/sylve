#pragma once
// (v3 SENTIER) The panel of SENTIER in CERNES, without Rack: the tag, the
// screen of the song (its sections on the left, the 32 songs of the set on
// the right), the keys under it, the jacks. instruments/Sentier.cpp draws
// with these numbers; tests/test_sentier.cpp checks they hold together.
#include "../CernesGeom.hpp"

namespace cernes {
namespace sentierGeom {

constexpr int kHpWide = 26;
constexpr float kW = kHpWide * kHp;  // 390
constexpr float kTagX = kMargin, kTagY = 40.f, kTagW = kW - 2.f * kMargin;
// The screen.
constexpr float kScreenX = kMargin, kScreenY = 62.f, kScreenW = kW - 2.f * kMargin, kScreenH = 190.f;
constexpr float kListX = 8.f, kListY = 26.f, kListW = 232.f, kRowH = 15.f;  // local to the screen
constexpr int kRows = static_cast<int>((kScreenH - kListY - 6.f) / kRowH);    // 10 sections shown
constexpr float kSongsX = 252.f, kSongsY = 26.f, kSongW = 25.f, kSongH = 18.f;  // a 4 x 8 grid (A-D across)
// The keys.
constexpr int kKeys = 7;
constexpr float kKeysY = 262.f, kKeyH = 20.f, kKeyGap = 6.f;
constexpr float kKeyW = (kW - 2.f * kMargin - (kKeys - 1) * kKeyGap) / kKeys;
constexpr float keyX(int i) { return kMargin + i * (kKeyW + kKeyGap); }
// The jacks: NEXT RESET HOLD in, SECTION BAR END POS SCENE out.
constexpr int kJacks = 8;
constexpr float kJackLabelY = 306.f, kJackY = 334.f;
constexpr float kJackPitch = (kW - 2.f * kMargin) / kJacks;
constexpr float jackX(int i) { return kMargin + kJackPitch * (i + 0.5f); }

}  // namespace sentierGeom
}  // namespace cernes
