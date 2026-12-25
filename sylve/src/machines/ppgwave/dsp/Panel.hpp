#pragma once
// PushRack's, not the replica's: one line so that two files copied unchanged
// from the Wave 2.2 replica find the table of its params where they look for it.
//
// In the replica, tools/presets.hpp (the factory presets) and src/Layout.hpp
// (the place of every control on the panel) both say `#include "dsp/Panel.hpp"`,
// which is src/dsp/Panel.hpp there. Here the engine headers are in the folder
// above (see ../../README.txt), next to the copies of those two files.
#include "../Panel.hpp"
