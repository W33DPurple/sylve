#pragma once
// (lot22) The settings of a channel's strip the MIXER of the application shows (Mouse.hpp).
namespace clairiere {
enum MouseSet : unsigned char {
	ST_HIGH, ST_MID, ST_LOW, ST_KILL_HIGH, ST_KILL_MID, ST_KILL_LOW, ST_FILTER, ST_DRIVE, ST_GATE, ST_COMP, ST_RATIO, ST_WIDTH,
	ST_DUCK, ST_UNDER, ST_SHAPE, ST_ATTACK, ST_HOLD, ST_RELEASE, ST_BAND,
	ST_KEY, ST_LENGTH,             // of the rack: the key every duck listens to
	ST_CURVE, ST_THRESH, ST_MAKEUP,  // not shown: what SHAPE and COMP write, for Undo
	kMouseSets
};
/// ST_UNDER and ST_KEY: the position of a channel (0..15). Position 0 = FORET's kick; 9 = its hits (UNDER), the clock (KEY).
constexpr int keyPosition(int channel) { return channel < 8 ? channel + 1 : channel + 2; }
constexpr int kKeyPositions = 18;
}  // namespace clairiere
