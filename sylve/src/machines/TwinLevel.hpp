#pragma once
// (lot 0812B, niveaux) The level of each factory sound of a twin (Wasp, Taurus,
// DX7, CZ-101, PPG): a trim on the twin's output, read from the sound called
// last (its `sound`, saved with the patch), so that a patch of before that
// plays that sound plays at the new level and the twin's own VOLUME keeps
// where the hand put it. The replica's tables (dsp/, presets.hpp) are not
// touched. Measured by tools/lot0812b_niveaux.cpp (PART_TWINS): each sound
// brought to +-2 LU of the median of its twin (the Wasp to that of the other
// monos), a boost never taking its peak past 9 V. Pure C++17, nothing
// allocated: the lookup runs once each time the sound changes.
#include <cmath>
#include <cstring>

namespace twinlevel {

struct Entry {
	const char* label;  // the name the Browse list shows
	int db10;           // tenths of dB
};

struct Trim {
	int seen = -2;       // the sound the target was read for
	float target = 1.f;  // the trim of that sound
	float now = 1.f;     // glides to it (10 ms): no step when a sound is called
	bool off = false;    // CANOPEE's hosts: its own table (canopee/Levels.hpp) sets the level
	/// The trim of the output for sound `sound`, from `table`: `label(sound,
	/// buf, size)` writes the name of a factory sound and returns true (false:
	/// not one of them, the trim is then `none`). Asked once a change.
	template <int N, class Label>
	float step(int sound, const Entry (&table)[N], Label label, float none = 1.f) {
		if (off)
			return 1.f;
		if (sound != seen) {
			bool first = seen == -2;
			seen = sound;
			target = none;
			char name[24] = "";
			if (label(sound, name, sizeof(name)))
				for (const Entry& e : table)
					if (std::strcmp(e.label, name) == 0) {
						target = std::pow(10.f, static_cast<float>(e.db10) / 200.f);
						break;
					}
			if (first)
				now = target;
		}
		now += (target - now) * 0.0021f;  // about 10 ms at 48 kHz
		return now;
	}
};

}  // namespace twinlevel
