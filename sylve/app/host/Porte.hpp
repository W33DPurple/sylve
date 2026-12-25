#pragma once
#include <string>
namespace porte {
/// The door: another program of this account (app/outils/sylve.py) reads and plays the application that is
/// open, with the commands of the robot (Robot.cpp lists them). A named pipe, \\.\pipe\NAME: nothing on the
/// network, nothing a web page can reach. Closed unless the owner opens it (Réglages) or --porte NAME.
void step(bool wanted, const std::string& name);  // UI thread, once a frame: opens, closes, answers
void close();
}  // namespace porte
