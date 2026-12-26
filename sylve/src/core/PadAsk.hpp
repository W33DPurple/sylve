#pragma once
// (app) The pads played without a Push: the computer's keys and the mouse
// (app/ui/Play.cpp), a MIDI keyboard (app/host/Keys.cpp). Push Core takes them
// one by one on its audio thread, as those of a Push.
#include "../push/Push1.hpp"

#include <cstdint>

namespace appcore {
struct PadAsk {
	int64_t machine = -1;  // the machine they are for: it takes the pads first (-1: whichever has them)
	bool notes = false;    // its page of notes, if it shows another one
	push::PushEvent e;     // None: only the two above
};
/// Audio thread: the next one due at `frame`, false = none (app/host/Keys.cpp).
bool nextPad(int64_t frame, PadAsk& out);
}  // namespace appcore
