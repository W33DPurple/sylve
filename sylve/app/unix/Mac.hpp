#pragma once
// What only macOS has (Mac.cpp). Apart from the rest: Apple's headers have a Rect of their own.
#ifdef __APPLE__
#include <string>
namespace mac {
/// The screen does not go to sleep, until told otherwise. UI thread.
void stayAwake(bool on);
/// The session double clicked in the Finder to open the application, "" = none. After window::init().
std::string opened();
}  // namespace mac
#endif
