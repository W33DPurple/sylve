#pragma once
// "Find a sound...": a file looked for by a word or on the map of the sounds, in the window of the application
// (app/ui/Finder.cpp). Nothing in VCV Rack.
#include "../plugin.hpp"
#include <functional>
#ifdef PUSHRACK_APP
#include "AppLinks.hpp"
#endif

namespace facade {
/// `first`: what brings the machine to the place the menu is about.
inline void addFindSound(ui::Menu* menu, engine::Module* m, std::function<void()> first = nullptr) {
#ifdef PUSHRACK_APP
	if (!m || !AppLinks::get().find)
		return;
	const int64_t id = m->id;
	menu->addChild(createMenuItem("Find a sound...", RACK_MOD_CTRL_NAME "+F", [id, first]() {
		if (first)
			first();
		AppLinks::get().find(id);
	}));
#else
	(void) menu;
	(void) m;
	(void) first;
#endif
}
}  // namespace facade
