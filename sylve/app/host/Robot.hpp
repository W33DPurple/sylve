#pragma once
#include <math.hpp>
#include <string>
namespace robot {
/// The mouse and the keys Shift, Ctrl and Alt while a script holds them: the window (Window.cpp, generated) asks
/// here instead of Windows, so the hover, the drags and the wheel go the way of the real ones.
struct Mouse {
	bool on = false;
	rack::math::Vec pos, last;
	int mods = 0;
};
extern Mouse mouse;
/// --robot: the application played by a script of gestures (Robot.cpp lists them), with its window and no card.
/// Returns how many "attendu" lines failed.
int run(const std::string& script);
/// The application open (Porte.cpp): once, before appeng::setListener(); then lines of commands, and what they say. UI thread.
void attach();
std::string live(const std::string& text);
}  // namespace robot
