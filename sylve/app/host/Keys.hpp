#pragma once
// Notes without a Push. The computer's keys and the mouse (app/ui/Play.cpp) and any
// MIDI keyboard play the pads of the machine shown, in the scale, as a Push would:
// what they play is heard, lit and recorded the same way. A MIDI keyboard may also play
// its own notes, in the scale or not (asPlayed): the pad is then only a place.
#include "../../src/core/PadAsk.hpp"

#include <atomic>
#include <string>
#include <vector>

namespace keys {
// UI thread
void target(int64_t machine, const std::string& slug);  // the machine played, -1 = none
void show();                                            // it takes the pads now, on its notes
void pad(bool down, int row, int col, int velocity);
bool note(bool down, int midi, int velocity);           // a note as it is, from the page of the machine. false: the line is full, ask again
void press(push::Button b);                             // a button of the Push, down and up
void chord(int64_t machine, push::Button held, const push::PushEvent& down, const push::PushEvent& up);  // a button held, another one or a pad tapped: on the notes of that machine
void letGo();                                           // what the MIDI keyboards hold, their pedal too
void step(double now);                                  // the MIDI keyboards come and go
void close();                                           // before the drivers go

extern std::string midi;                // sylve.json: "" = every keyboard found, "-" = none, else its name
extern std::atomic<bool> asPlayed;      // sylve.json: its keys play their own notes, else those of the scale
std::string bare(std::string port);      // its name without the number the driver puts behind it
std::vector<std::string> inputs();      // what may be one: no Push, no Launch Control
std::string playing();                  // those that are open, "" = none
std::string busy();                     // those another program holds, "" = none
// the same ports heard for their knobs (Control.hpp), whether they are a keyboard or not
void controllers(bool every, const std::vector<std::string>& names);  // every one found (LEARN), those named
struct Seen {
	std::string name;
	enum { CLOSED, OPEN, HELD } state = CLOSED;  // HELD: by another program
};
std::vector<Seen> seen();               // what was found at the last look
std::string nameOf(uint32_t tag);       // of a port open, by its control::tagOf
void away(bool on);                     // nothing is heard: a file is being written (Export.hpp)
bool heard();                           // a note came within the last half second

struct Layout {
	int rows = 8;       // rows of pads that are a keyboard in the scale, from the lowest; 0 = none
	int base = 48;      // the MIDI note of the lowest pad (a keyboard), or of pad 1
	int across = 8;     // no keyboard: how many pads a row before the next one
	int most = 64;      // the pads a MIDI keyboard reaches: none where they are no notes
	const char* what = "";
	const char* midi = "";  // what a MIDI keyboard should know there
};
Layout layout(const std::string& slug);
}  // namespace keys
