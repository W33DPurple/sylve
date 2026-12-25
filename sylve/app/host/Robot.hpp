#pragma once
#include <string>
namespace robot {
/// --robot: the application played by a script of gestures (Robot.cpp lists them), with its window and no card.
/// Returns how many "attendu" lines failed.
int run(const std::string& script);
/// The application open (Porte.cpp): once, before appeng::setListener(); then lines of commands, and what they say. UI thread.
void attach();
std::string live(const std::string& text);
}  // namespace robot
