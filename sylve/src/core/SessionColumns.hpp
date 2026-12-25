#pragma once
// The columns of the Session page, from the rack (the Rack side of
// core/Session.hpp): one per instrument in rack order, then a second one for each
// instrument that has both patterns of its own and note loops. Push Core fills
// its page with it, the Push Session module its matrix on the screen.
//
// Only atomics of the instruments are read (their PatternLinks, what Core
// wrote about their mixer channel, their lane count): no call into them, and
// nothing allocated.
#include "Instrument.hpp"
#include "Session.hpp"
#include "Guests.hpp"  // (réanalyse 4)

#include <cstdio>

namespace session {

/// `owners`: for each column, the instrument behind it (may be nullptr when
/// the caller does not need it). The pointers are good for the frame they
/// were read in (core::Registry, "Lifetime").
inline void fillColumns(View& v, Instrument** owners) {
	Instrument* found[core::Registry::kMaxInstruments];
	int keys[core::Registry::kMaxInstruments];
	int n = 0;
	core::Registry::get().forEach([&](Instrument* inst) {
		if (!inst->takesSlot() || n >= core::Registry::kMaxInstruments)
			return;  // Push Session itself is not a column
		int order = inst->order.load(std::memory_order_relaxed);
		int key = order >= 0 ? order : core::Registry::kMaxInstruments;  // not numbered yet: last
		int at = n;
		while (at > 0 && keys[at - 1] > key) {
			found[at] = found[at - 1];
			keys[at] = keys[at - 1];
			at--;
		}
		found[at] = inst;
		keys[at] = key;
		n++;
	});
	int count = 0;
	auto add = [&](Instrument* inst, core::PatternLink* link, bool loops, bool both) {
		if (count >= kMaxColumns)
			return;
		Column& c = v.columns[count];
		c.link = link;
		c.loops = loops;
		// Its name in the scene map: the module id, which a saved patch keeps.
		c.key = SceneMap::keyOf(inst->id, loops);
		if (loops && both) {
			// The loops of an instrument that also has patterns: "CHORD LP".
			std::snprintf(v.nameBuf[count], sizeof(v.nameBuf[count]), "%.5s LP", inst->pushName());
			c.name = v.nameBuf[count];
		}
		else
			c.name = inst->pushName();
		c.kind = inst->rackKind();
		c.color = inst->pushColor();
		uint8_t mix = inst->mixShown.load(std::memory_order_relaxed);
		c.canMute = mix & 1u;
		c.muted = mix & 2u;
		c.sounds = mix & 4u;
		c.lanes = inst->laneCount.load(std::memory_order_relaxed) > 0;
		if (owners)
			owners[count] = inst;
		count++;
	};
	for (int i = 0; i < n; i++) {
		Instrument* inst = found[i];
		bool own = inst->patterns.count.load(std::memory_order_relaxed) > 0;
		bool loops = inst->loops.count.load(std::memory_order_relaxed) > 0;
		if (own)
			add(inst, &inst->patterns, false, loops);
		if (loops && !own)
			add(inst, &inst->loops, true, false);
		// (2026-11-05) wave 3: twin row. A synth played by CHANT / Chords and left
		// out of the row (core/TwinRow.hpp) has no column of its own: it was only
		// "it sounds"; its machine's column says it.
		// (réanalyse 4) A guest machine (core/Guests.hpp) keeps it: Grain, Keybed
		// sound by themselves, their column mutes them.
		bool guest = inst->model && guests::isGuest(inst->model->slug.c_str());
		if (!own && !loops && (inst->twinHost.load(std::memory_order_relaxed) < 0 || guest))
			add(inst, nullptr, false, false);
	}
	// (corrjeu, 24/12) The loops of the machines that have patterns too (CANOPEE,
	// POLLEN, SOURCE) come after every machine: the columns stay under the names
	// and the buttons of the row. The scenes find them by their key, not by place.
	for (int i = 0; i < n; i++)
		if (found[i]->patterns.count.load(std::memory_order_relaxed) > 0 && found[i]->loops.count.load(std::memory_order_relaxed) > 0)
			add(found[i], &found[i]->loops, true, true);
	v.count = count;
	v.clampPage();
}

}  // namespace session
