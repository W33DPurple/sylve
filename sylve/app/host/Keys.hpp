#pragma once
// Notes without a Push. The computer's keys and the mouse (app/ui/Play.cpp) and any
// MIDI keyboard play the pads of the machine shown, in the scale, as a Push would:
// what they play is heard, lit and recorded the same way.
#include "../../src/core/PadAsk.hpp"

#include <string>
#include <vector>

namespace keys {
// UI thread
void target(int64_t machine, const std::string& slug);  // the machine played, -1 = none
void show();                                            // it takes the pads now, on its notes
void pad(bool down, int row, int col, int velocity);
void press(push::Button b);                             // a button of the Push, down and up
void step(double now);                                  // the MIDI keyboards come and go
void close();                                           // before the drivers go

extern std::string midi;                // sylve.json: "" = every keyboard found, "-" = none, else its name
std::vector<std::string> inputs();      // what may be one: no Push, no Launch Control
std::string playing();                  // those that are open, "" = none
bool heard();                           // a note came within the last half second

struct Layout {
	int rows = 8;       // rows of pads that are a keyboard in the scale, from the lowest; 0 = none
	int base = 48;      // the MIDI note of the lowest pad (a keyboard), or of pad 1
	int across = 8;     // no keyboard: how many pads a row before the next one
	int most = 64;      // the pads a MIDI keyboard reaches: none where they are no notes
	const char* what = "";
};
Layout layout(const std::string& slug);
}  // namespace keys
