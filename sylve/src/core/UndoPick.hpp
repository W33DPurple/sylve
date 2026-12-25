#pragma once
// (corr2 surface, S9 / G17, 14/12) Undo on Volume: the last gesture of the two, the console's
// (a fader, a mute) or the machine's shown (a GEN, an edit), by the time each was kept.
// Before: the console first whenever it had anything to take back (a fader of ten minutes
// ago), the machine only with an empty console (T5 almost never came). Core watches both
// serials every frame (watch); a machine newly shown starts with no gesture seen (its
// history of before is older than anything done here). Pure C++17, no Rack.
#include <cstdint>

namespace core {

struct UndoPick {
	uint32_t consoleSeen = 0, machineSeen = 0;
	const void* machineWho = nullptr;
	double consoleAt = -1.0, machineAt = -1.0;
	bool primed = false;

	/// Every frame: `consoleSerial` (Core's Undo, one more each entry), the machine shown
	/// (`who`, nullptr = none) and its Instrument::undoStamp().
	void watch(double now, uint32_t consoleSerial, const void* who, uint32_t machineStamp) {
		if (!primed) {
			primed = true;
			consoleSeen = consoleSerial;
		}
		else if (consoleSerial != consoleSeen) {
			consoleSeen = consoleSerial;
			consoleAt = now;
		}
		if (who != machineWho) {
			machineWho = who;
			machineSeen = machineStamp;
			machineAt = -1.0;
		}
		else if (who && machineStamp != machineSeen) {
			machineSeen = machineStamp;
			machineAt = now;
		}
	}
	/// True: Undo goes to the machine shown (its last gesture is the newer one).
	bool machineFirst() const { return machineWho && machineAt >= 0.0 && machineAt > consoleAt; }
};

}  // namespace core
