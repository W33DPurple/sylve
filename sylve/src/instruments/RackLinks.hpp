#pragma once
// (2026-11-12, phase finale) What RACINE and CHANT find in the rack the same
// way: the publisher of chords they follow (FROM), a bass machine by its type,
// an instrument CHANT plays wherever it sits (TARGET). Included by the module
// files only (it needs Rack's Model): Racine.cpp, Chant.cpp.
//
//   harmonyPublisher(frame, src)  the module id whose chords are followed:
//       CS_AUTO = a CANOPEE, else a Push Chords, else the lowest id (RACINE's
//       rule since 2026-11-05); CS_CANOPEE / CS_CHORDS = only that kind; -1 =
//       none publishes. It walks the registry: call it a few times a second,
//       not every sample (RACINE: four times a second).
//   isBassMachine(inst)           RACINE, by its model's slug ("Racine"), no
//       longer by the name it shows on the Push.
#include "../core/ChordFollow.hpp"
#include "../core/HarmonyLink.hpp"
#include "../core/Instrument.hpp"

namespace links {

inline int harmonyRank(const Instrument* inst) {
	if (!inst || !inst->model)
		return 2;
	return inst->model->slug == "Canopee" ? 0 : inst->model->slug == "Chords" ? 1 : 2;
}

inline int64_t harmonyPublisher(int64_t frame, int src) {
	core::HarmonyBus& bus = core::HarmonyBus::get();
	int64_t ids[core::HarmonyBus::kCells];
	int n = bus.publishers(frame, ids, core::HarmonyBus::kCells);
	int64_t best = -1;
	int bestRank = 99;
	for (int k = 0; k < n; k++) {
		int rank = 2;
		core::Registry::get().forEach([&](Instrument* inst) {
			if (inst->id == ids[k])
				rank = harmonyRank(inst);
		});
		if ((src == core::CS_CANOPEE && rank != 0) || (src == core::CS_CHORDS && rank != 1))
			continue;
		if (rank < bestRank || (rank == bestRank && ids[k] < best)) {
			best = ids[k];
			bestRank = rank;
		}
	}
	return best;
}

inline bool isBassMachine(const Instrument* inst) { return inst && inst->model && inst->model->slug == "Racine"; }

}  // namespace links
