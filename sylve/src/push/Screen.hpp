#pragma once
// The picture of the Push 2 and 3: 960 x 160 pixels in place of the four lines of 68 characters
// of the Push 1. Pure C++17: the machines keep writing their four lines, this file draws them.
//
// From top to bottom:
//   the row above the display    what its eight buttons do (the tabs of the page)
//   line 1                       the machine, its sound, the page
//   lines 2 and 3                under each encoder: its name, its value, a bar when the text gives one
//   the row below the display    what its eight buttons do (the machines), or a sentence when Sylve has one
#include <cstdint>
#include <cstddef>

namespace push {

constexpr int kScreenWidth = 960;
constexpr int kScreenHeight = 160;

/// What line 4 of the Push 1 says at the moment.
enum class Line4 : uint8_t {
	Sentence,  // a message: it takes the whole strip
	Below,     // the names of the row below the display (20..27: the machines)
	Above,     // the names of the row above the display (102..109: the tabs, the tools)
};

/// Everything the picture is drawn from. Plain data, copied from one thread to the other.
struct ScreenState {
	char line[4][68];
	char above[68];         // the row above when line 4 is about something else; spaces = nothing known
	char below[68];         // the row below when line 4 is about something else
	Line4 role = Line4::Sentence;
	bool apart = false;     // line 1 is four texts of 17 that do not run into each other (the page without a machine)
	uint8_t touched = 0;    // bit n = a finger on encoder n
	uint32_t accent = 0xEDE3CC;  // the colour of the machine shown
	uint32_t aboveLed[8] = {};   // the light of each button beside the picture, 0 = off
	uint32_t belowLed[8] = {};
	ScreenState();
	bool operator==(const ScreenState& o) const;
	bool operator!=(const ScreenState& o) const { return !(*this == o); }
};

/// The colour of a machine by its slug, given by the application; without it, its colour on the pads.
using MachineColour = uint32_t (*)(const char* slug);
inline MachineColour& machineColour() {
	static MachineColour f = nullptr;
	return f;
}

/// A value with a length: "47%", "-12%", "C", "L30". False when the text gives none.
bool barOf(const char* text, int size, float& value, bool& centred);

/// Draws the state in `rgb` (kScreenWidth * kScreenHeight * 3 bytes, red first).
void drawScreen(const ScreenState& s, uint8_t* rgb);

}  // namespace push
