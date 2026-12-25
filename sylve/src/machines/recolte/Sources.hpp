#pragma once
// Where Push RECOLTE takes its sound, without a cable (pure C++17, tested):
//   MASTER  Push Core's master as it goes to its Main out, before the insert
//           (core::MasterInsert::take: the frame before, as ORAGE gets it);
//   slot n  the instrument of slot n of the Push, what it hands to Core when
//           its own outputs are unpatched (core::AudioLink, as BRUME's ABSORB);
//   jacks   the IN L/R jacks (R empty: L on both sides).
//   MASTER-RECOLTE (2026-11-05, wave 3) Core's master without RECOLTE's own
//           channel (core/MasterMinus.hpp), so a capture never takes its own
//           loops back; no Core writing it: MASTER, as above.
// False: nothing comes from there now (no Core, no instrument in that slot,
// its outputs cabled elsewhere): the display says NO SIGNAL.
#include "../../core/MasterInsert.hpp"
#include "../../core/MasterMinus.hpp"  // (2026-11-05) wave 3
#include "../../core/ChannelTap.hpp"   // (lot 1212 jointures) CH n IN / FX
#include "../../core/Shared.hpp"
#include "RecolteEngine.hpp"

namespace recolte {

inline bool fetchSource(int src, int64_t frame, const core::MasterInsert& master, const core::AudioLink* slotLink, bool jacksIn,
                        float jackL, float jackR, float& l, float& r) {
	l = r = 0.f;
	if (src == kSrcMaster)
		return master.take(frame, l, r);
	if (src == kSrcMasterMinus) {  // (2026-11-05) wave 3
		if (core::masterMinus().read(frame - 1, l, r))
			return true;
		return master.take(frame, l, r);
	}
	if (src >= kSrcChIn1 && src < kSrcChFx1 + kSrcChs) {  // (lot 1212 jointures) a channel of Core
		bool post = src >= kSrcChFx1;
		return core::channelTap(src - (post ? kSrcChFx1 : kSrcChIn1), post).read(frame - 1, l, r);
	}
	if (src >= kSrcBus1 && src < kSrcBus1 + kSrcBuses)  // (lot1512 resample, nuit) a return of Core
		return core::busTap(src - kSrcBus1).read(frame - 1, l, r);
	if (trackSource(src) >= 0)  // (lot1512 resample) RECOLTE T n: the engine takes it itself (Engine::tapL)
		return true;
	if (src == kSrcJacks) {
		l = jackL;
		r = jackR;
		return jacksIn;
	}
	if (!slotLink || slotLink->patched.load(std::memory_order_relaxed))
		return false;
	return slotLink->read(frame - 1, l, r);
}

}  // namespace recolte
