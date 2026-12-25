#pragma once
// The send buses without a cable: Push Core's Send A (or B) goes to an effect
// of the rack declared on that bus (Push ORAGE, its menu "On a send bus of
// Push Core"), and what the effect gives back is Return A (or B), at the
// level of Core's Return A (B) knob, added to the cables of RETURN A (B).
// The same handshake as the master insert (core/MasterInsert.hpp), on cells
// of its own: Rack-free (tests/test_clairiere.cpp).
//
//   Core, frame f      writes its send of frame f into cell f & 1, then adds
//                      what the effect gave at frame f - 1, when there is such
//                      a sample; nothing otherwise.
//   effect, frame f    takes Core's send of frame f - 1, processes it, gives
//                      it for frame f.
//
// Whatever order Rack runs the two modules in, the return is the effect's
// processing of the send two samples earlier. No effect on the bus (removed,
// bypassed, another bus chosen): the stamps do not match and Core adds
// nothing, its sound is the one it had without the bus.
//
// One effect per bus: the first that claims it (by module id) keeps it until
// it lets go.
#include "Quantum.hpp"
#include <atomic>
#include <cstdint>

namespace core {

struct SendBus {
	static constexpr int kLatency = 2;  // samples

	/// Core, at every sample: its send of frame `frame`.
	void post(int64_t frame, float left, float right) {
		Cell& c = toFx_[frame & 1];
		c.left.store(left, std::memory_order_relaxed);
		c.right.store(right, std::memory_order_relaxed);
		c.frame.store(frame, std::memory_order_release);
	}
	/// Core, after post(): what the effect gives back for this frame; false
	/// (and nothing to add) when no effect ran.
	bool collect(int64_t frame, float& left, float& right) const {
		const Cell& o = fromFx_[(frame - 1) & 1];
		if (o.frame.load(std::memory_order_acquire) != frame - 1)
			return false;
		left = o.left.load(std::memory_order_relaxed);
		right = o.right.load(std::memory_order_relaxed);
		return true;
	}
	/// The effect: Core's send of the previous frame; false when Core did not
	/// write one.
	bool take(int64_t frame, float& left, float& right) const {
		const Cell& c = toFx_[(frame - 1) & 1];
		if (c.frame.load(std::memory_order_acquire) != frame - 1)
			return false;
		left = c.left.load(std::memory_order_relaxed);
		right = c.right.load(std::memory_order_relaxed);
		return true;
	}
	/// The effect: its return, for Core's next frame.
	void give(int64_t frame, float left, float right) {
		Cell& c = fromFx_[frame & 1];
		c.left.store(left, std::memory_order_relaxed);
		c.right.store(right, std::memory_order_relaxed);
		c.frame.store(frame, std::memory_order_release);
	}
	/// One effect at a time. True: `id` has it (now or already).
	bool claim(int64_t id) {
		int64_t none = -1;
		return owner_.compare_exchange_strong(none, id, std::memory_order_acq_rel) || none == id;
	}
	void release(int64_t id) {
		int64_t mine = id;
		owner_.compare_exchange_strong(mine, -1, std::memory_order_acq_rel);
	}
	int64_t owner() const { return owner_.load(std::memory_order_relaxed); }

private:
	struct Cell {
		qt::Timed<float> left{0.f}, right{0.f};
		qt::Stamp frame{INT64_MIN};
	};
	Cell toFx_[2], fromFx_[2];
	std::atomic<int64_t> owner_{-1};
};

constexpr int kSendBuses = 4;  // A, B, C, D (2026-11-20, volume2: were A, B)

/// The buses of the rack (one plugin, one table): 0 = Send A .. 3 = Send D.
inline SendBus& sendBus(int bus) {
	static SendBus b[kSendBuses];
	return b[bus <= 0 ? 0 : (bus >= kSendBuses ? kSendBuses - 1 : bus)];
}

}  // namespace core
