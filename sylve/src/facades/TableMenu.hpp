#pragma once
// (2026-12-02, lot fm_wt) The menu of the player's wavetables (RACINE, SPORE:
// machines/neurotable/UserTable.hpp): a file for sound A or B, the eight slots
// (load, cycle, empty), the folder the Push walks. The worker reads the files.
#include "../machines/neurotable/UserTable.hpp"

#include <osdialog.h>

#include <cstdlib>
#include <string>

namespace facade {

/// A WAV chosen in a window, "" = none. It opens in `folder`.
inline std::string pickWavetable(const std::string& folder) {
	osdialog_filters* filters = osdialog_filters_parse("WAV:wav,WAV");
	char* p = osdialog_file(OSDIALOG_OPEN, folder.empty() ? nullptr : folder.c_str(), nullptr, filters);
	osdialog_filters_free(filters);
	std::string path = p ? p : "";
	std::free(p);
	return path;
}

/// `M`: a module with tableForSound(sound, path).
template <class M>
void addTablesMenu(ui::Menu* menu, M* m, neurotable::Shelf* shelf, const char* family) {
	menu->addChild(createSubmenuItem(string::f("Wavetables (%s)", family), "", [m, shelf](ui::Menu* sub) {
		for (int snd = 0; snd < 2; snd++)
			sub->addChild(createMenuItem(snd ? "Load a WAV for sound B..." : "Load a WAV for sound A...", "", [m, shelf, snd]() {
				std::string path = pickWavetable(shelf->folder());
				if (!path.empty() && !m->tableForSound(snd, path))
					osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "USER 1 to 8 are full: empty one first.");
			}));
		// (lot 0812C genre) The twelve tables of the plugin (res/wavetables), for A or B.
		sub->addChild(createSubmenuItem("Factory wavetables", "", [m, shelf](ui::Menu* fac) {
			for (const std::string& path : shelf->factoryFiles()) {
				std::string name = neurotable::stemOf(path);
				fac->addChild(createSubmenuItem(name, "", [m, path](ui::Menu* ab) {
					for (int snd = 0; snd < 2; snd++)
						ab->addChild(createMenuItem(snd ? "for sound B" : "for sound A", "", [m, path, snd]() {
							if (!m->tableForSound(snd, path))
								osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, "USER 1 to 8 are full: empty one first.");
						}));
				}));
			}
		}));
		sub->addChild(createMenuItem("Open the folder (Documents/PushRack/Wavetables)", "", [shelf]() {
			std::string f = shelf->folder();
			if (!f.empty())
				system::openDirectory(f);
		}));
		sub->addChild(new ui::MenuSeparator);
		for (int s = 0; s < neurotable::kSlots; s++)
			sub->addChild(createSubmenuItem(shelf->label(s), "", [shelf, s](ui::Menu* slot) {
				slot->addChild(createMenuItem("Load a WAV...", "", [shelf, s]() {
					std::string path = pickWavetable(shelf->folder());
					if (!path.empty())
						shelf->askFile(s, path);
				}));
				slot->addChild(createSubmenuItem("Cycle", neurotable::kCycleNames[shelf->cycleOf(s)], [shelf, s](ui::Menu* cy) {
					for (int k = 0; k < neurotable::CY_COUNT; k++)
						cy->addChild(createCheckMenuItem(neurotable::kCycleNames[k], "", [shelf, s, k]() { return shelf->cycleOf(s) == k; },
						                                 [shelf, s, k]() { shelf->askCycle(s, k); }));
				}));
				slot->addChild(createMenuItem("Empty this slot", "", [shelf, s]() { shelf->askClear(s); }));
			}));
	}));
}

}  // namespace facade
