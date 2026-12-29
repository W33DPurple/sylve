#pragma once
// (app, souris) The machine that sits in a slot of Push Core, by its name on the Push: the sources of
// GRAINE and of RECOLTE say it in the panel's menus. UI thread, read again twice a second.
#include "../core/Instrument.hpp"

#include <functional>
#include <string>

namespace facade {
constexpr int kSlotNames = 16;
/// "" = nobody there (or `but`, the machine that asks).
inline std::string slotMachine(int slot, const rack::engine::Module* but = nullptr) {
	static std::string name[kSlotNames];
	static const rack::engine::Module* who[kSlotNames];
	static double at = -1.0;
	const double now = rack::system::getTime();
	if (at < 0.0 || now - at > 0.5) {
		at = now;
		for (int k = 0; k < kSlotNames; k++)
			name[k].clear(), who[k] = nullptr;
		for (int64_t id : APP->engine->getModuleIds())
			if (Instrument* i = dynamic_cast<Instrument*>(APP->engine->getModule(id))) {
				const int k = i->slot.load(std::memory_order_relaxed);
				if (k >= 0 && k < kSlotNames)
					name[k] = i->rackName(), who[k] = i;  // (29/12) CHANT, no longer "CT>CNPE"
			}
	}
	return slot < 0 || slot >= kSlotNames || (but && who[slot] == but) ? std::string() : name[slot];
}
/// The word of a slot in a list of sources: "5 Liane", "slot8 -" when nobody is there. False: `slot` is none.
inline bool slotWord(int slot, const rack::engine::Module* but, char* out, size_t size) {
	if (slot < 0 || slot >= kSlotNames)
		return false;
	const std::string n = slotMachine(slot, but);
	if (n.empty())
		std::snprintf(out, size, "slot%d -", slot + 1);
	else
		std::snprintf(out, size, "%d %s", slot + 1, n.c_str());
	return true;
}
/// The rows "One machine" of a menu of sources: the source `first` + its slot.
inline void slotRows(rack::ui::Menu* menu, const char* label, int first, int now, const rack::engine::Module* but, const std::function<void(float)>& set) {
	menu->addChild(rack::createSubmenuItem(label, now >= first && now < first + kSlotNames ? CHECKMARK_STRING : "", [=](rack::ui::Menu* sub) {
		for (int k = 0; k < kSlotNames; k++) {
			const std::string n = slotMachine(k, but);
			if (!n.empty())
				sub->addChild(rack::createCheckMenuItem(n, rack::string::f("slot %d", k + 1), [=]() { return now == first + k; }, [=]() { set(static_cast<float>(first + k)); }));
		}
		if (sub->children.empty())
			sub->addChild(rack::createMenuLabel("no other machine here"));
	}));
}
}  // namespace facade
