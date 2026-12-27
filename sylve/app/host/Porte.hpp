#pragma once
#include <string>
namespace porte {
/// The door: another program of this account (app/outils/sylve.py) reads and plays the application that is
/// open, with the commands of the robot (Robot.cpp lists them). A named pipe, \\.\pipe\NAME: nothing on the
/// network, nothing a web page can reach. Closed unless the owner opens it (Réglages) or --porte NAME.
void step(bool wanted, const std::string& name);  // UI thread, once a frame: opens, closes, answers
void close();
#ifndef _WIN32
/// Linux, macOS: a local socket, NAME.sock, that this account alone can open; and where such files go (XDG_RUNTIME_DIR, TMPDIR).
std::string place(const std::string& file);
#endif
}  // namespace porte
