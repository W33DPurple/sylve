#pragma once
// (app) The menu of a machine opens the help page of the application (key H), said by the window (app/ui/Shell.cpp).
#include <cstdint>
namespace appcore { inline void (*openHelp)(int64_t machine) = nullptr; }
