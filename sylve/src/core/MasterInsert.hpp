#pragma once
// The master insert without a cable: Push Core's Main out goes through an
// effects machine (Push ORAGE) and comes back, the way core::AudioLink brings
// a machine's audio to Core. Rack-free (tests/test_orage.cpp).
//
//   Core, frame f      writes its master of frame f into cell f & 1, then
//                      plays what the insert gave at frame f - 1, when there is
//                      such a sample; else its own master, untouched.
//   insert, frame f    takes Core's master of frame f - 1 (a cell nobody writes
//                      during this frame), processes it, gives it for frame f.
//
// Whatever order (or thread) Rack runs the two modules in, Core plays at frame
// f the insert's processing of its own master of frame f - 2: exactly two
// samples late, never torn. No insert in the rack, or one that did not run
// (bypassed, removed, stopped): the stamps do not match and Core's output is
// its own master, bit for bit, with no delay at all.
//
// One insert at a time: the first one that claims it (by module id) keeps it
// until it lets go.
//
// A second place, after the first (2026-10-25, Push ECORCE, the mastering):
//   post, frame f      takes what the first insert gave at frame f - 1, or,
//                      when there is none, Core's master of frame f - 1;
//                      gives its processing for frame f (takePost / givePost).
//   Core, frame f      plays what the post insert gave at frame f - 1 when
//                      there is such a sample, else as before.
// Both in the rack: ORAGE then ECORCE, three samples late (kLatencyBoth). The
// post place alone: two samples, as an insert alone. The first place alone:
// nothing changes (the post cells keep no stamp of the frame before).
#include "Quantum.hpp"
#include <atomic>
#include <cstdint>

namespace core {

struct MasterInsert {
	static constexpr int kLatency = 2;  // samples, with an insert
	static constexpr int kLatencyBoth = 3;  // samples, with both places taken

	/// Core, at every sample, on what it is about to put on its Main out.
	/// (2026-11-05) Returns what plays: 0 Core's own master, 1 the first
	/// insert's, 2 the post insert's (core::InsertFade smooths a change).
	int apply(int64_t frame, float& left, float& right) {
		Cell& c = toInsert_[frame & 1];
		c.left.store(left, std::memory_order_relaxed);
		c.right.store(right, std::memory_order_relaxed);
		c.frame.store(frame, std::memory_order_release);
		const Cell& p = fromPost_[(frame - 1) & 1];
		if (p.frame.load(std::memory_order_acquire) == frame - 1) {
			left = p.left.load(std::memory_order_relaxed);
			right = p.right.load(std::memory_order_relaxed);
			return 2;
		}
		const Cell& o = fromInsert_[(frame - 1) & 1];
		if (o.frame.load(std::memory_order_acquire) != frame - 1)
			return 0;
		left = o.left.load(std::memory_order_relaxed);
		right = o.right.load(std::memory_order_relaxed);
		return 1;
	}
	/// The insert: Core's master of the previous frame; false when Core did not
	/// write one.
	bool take(int64_t frame, float& left, float& right) const {
		const Cell& c = toInsert_[(frame - 1) & 1];
		if (c.frame.load(std::memory_order_acquire) != frame - 1)
			return false;
		left = c.left.load(std::memory_order_relaxed);
		right = c.right.load(std::memory_order_relaxed);
		return true;
	}
	/// The insert: what Core is to play at the next frame.
	void give(int64_t frame, float left, float right) {
		Cell& c = fromInsert_[frame & 1];
		c.left.store(left, std::memory_order_relaxed);
		c.right.store(right, std::memory_order_relaxed);
		c.frame.store(frame, std::memory_order_release);
	}
	/// One insert at a time. True: `id` has it (now or already).
	bool claim(int64_t id) {
		int64_t none = -1;
		return owner_.compare_exchange_strong(none, id, std::memory_order_acq_rel) || none == id;
	}
	void release(int64_t id) {
		int64_t mine = id;
		owner_.compare_exchange_strong(mine, -1, std::memory_order_acq_rel);
	}
	int64_t owner() const { return owner_.load(std::memory_order_relaxed); }

	// --- the second place, after the first (ECORCE) -------------------------------------
	/// What the first insert gave at the previous frame, else Core's master of
	/// the previous frame; false when neither was written.
	bool takePost(int64_t frame, float& left, float& right) const {
		const Cell& o = fromInsert_[(frame - 1) & 1];
		if (o.frame.load(std::memory_order_acquire) == frame - 1) {
			left = o.left.load(std::memory_order_relaxed);
			right = o.right.load(std::memory_order_relaxed);
			return true;
		}
		return take(frame, left, right);
	}
	/// What Core is to play at the next frame (it wins over the first place).
	void givePost(int64_t frame, float left, float right) {
		Cell& c = fromPost_[frame & 1];
		c.left.store(left, std::memory_order_relaxed);
		c.right.store(right, std::memory_order_relaxed);
		c.frame.store(frame, std::memory_order_release);
	}
	/// One post insert at a time. True: `id` has it (now or already).
	bool claimPost(int64_t id) {
		int64_t none = -1;
		return postOwner_.compare_exchange_strong(none, id, std::memory_order_acq_rel) || none == id;
	}
	void releasePost(int64_t id) {
		int64_t mine = id;
		postOwner_.compare_exchange_strong(mine, -1, std::memory_order_acq_rel);
	}
	int64_t ownerPost() const { return postOwner_.load(std::memory_order_relaxed); }
	/// (lot 0812) The post insert masters (ECORCE with a stage in), or passes the
	/// sound through (ECORCE on BYPASS: every stage out). Core keeps its rack
	/// makeup for a post insert that passes through (core/RackLevel.hpp): an
	/// ECORCE on BYPASS took the post place and cut 4 dB from the whole rack.
	void setPostMasters(bool on) { postMasters_.store(on, std::memory_order_relaxed); }
	bool postMasters() const { return postMasters_.load(std::memory_order_relaxed); }

private:
	struct Cell {
		qt::Timed<float> left{0.f}, right{0.f};
		qt::Stamp frame{INT64_MIN};  // no frame yet (frame - 1 is never this)
	};
	Cell toInsert_[2], fromInsert_[2];
	std::atomic<int64_t> owner_{-1};
	Cell fromPost_[2];
	std::atomic<int64_t> postOwner_{-1};
	qt::Timed<bool> postMasters_{true};  // (lot 0812)
};

/// (2026-11-05, sound batch) The change of what plays on Core's Main out
/// without a click: ORAGE or ECORCE bypassed, removed, put in. When the place
/// that plays changes (MasterInsert::apply's answer), the new sound comes in
/// over kSeconds while the old one goes: Core's own master when that was the
/// old one (it is still there), else the last sample the insert gave, held
/// and faded (it is gone: a held value fading is a slope, not a step). In a
/// steady state it does nothing: the sample is untouched.
struct InsertFade {
	static constexpr float kSeconds = 0.015f;
	int src = -1;
	float g = 1.f, step = 1.f / 720.f;
	int old = 0;
	float heldL = 0.f, heldR = 0.f, lastL = 0.f, lastR = 0.f;
	void setSampleRate(float sr) { step = 1.f / (kSeconds * (sr > 1000.f ? sr : 48000.f)); }
	/// `now`: apply()'s answer; `rawL/R`: Core's own master of this frame;
	/// `l`, `r`: what apply() left (changed here during a fade).
	void process(int now, float rawL, float rawR, float& l, float& r) {
		if (src < 0)
			src = now;
		if (now != src) {
			old = src;
			src = now;
			heldL = lastL;
			heldR = lastR;
			g = 0.f;
		}
		if (g < 1.f) {
			g = g + step < 1.f ? g + step : 1.f;
			float ol = old == 0 ? rawL : heldL;
			float orr = old == 0 ? rawR : heldR;
			l = ol + g * (l - ol);
			r = orr + g * (r - orr);
		}
		lastL = l;
		lastR = r;
	}
};

/// The one of the rack (one plugin, one table).
inline MasterInsert& masterInsert() {
	static MasterInsert m;
	return m;
}

}  // namespace core
