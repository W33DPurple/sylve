#pragma once
// (app) The settings a hand has just turned, wherever it was: an encoder of the Push, the
// Launch Control XL, the mouse on a panel, a MIDI controller, a curve of the arrangement.
// Read at the end of a quantum by the arrangement, which keeps what is played as curves
// (app/engine/Arrangement.cpp) and tells the window (the LEARN of the MIDI controllers).
// Written by the thread of any machine and by the window: a lock held for a few stores.
#include <atomic>
#include <cstdint>

namespace appcore {
struct Touch {
	int64_t module = -1;
	int32_t key = -1;   // what Instrument::macroRead / appWrite call it
	uint8_t how = 0;    // a core::MacroKind
	float was = -1.f;   // 0..1, right before the turn; < 0: not known
};
struct Touched {
	static constexpr uint32_t kSize = 64;
	void post(const Touch& t) {
		if (!lock()) return;
		last_ = t, count_++;
		bool there = false;  // turned again before it was read: its first `was` stands
		for (uint32_t k = r_; k != w_ && !there; k++) there = q_[k % kSize].module == t.module && q_[k % kSize].key == t.key && q_[k % kSize].how == t.how;
		if (!there && w_ - r_ < kSize) q_[w_++ % kSize] = t, any_.store(true, std::memory_order_relaxed);
		busy_.clear(std::memory_order_release);
	}
	bool take(Touch& t) {
		if (!any_.load(std::memory_order_relaxed) || !lock()) return false;
		const bool got = r_ != w_;
		if (got) t = q_[r_++ % kSize];
		else any_.store(false, std::memory_order_relaxed);
		busy_.clear(std::memory_order_release);
		return got;
	}
	/// The last setting a hand turned, for a window that waits for one (KNOBS: LEARN): `seen` = how many it knew of. False: none since.
	bool since(uint32_t& seen, Touch& t) {
		if (!lock()) return false;
		const bool got = seen != count_;
		seen = count_;
		if (got) t = last_;
		busy_.clear(std::memory_order_release);
		return got;
	}
	static Touched& get() {
		static Touched t;
		return t;
	}

private:
	bool lock() {
		for (int k = 0; k < 4000; k++)
			if (!busy_.test_and_set(std::memory_order_acquire)) return true;
		return false;
	}
	std::atomic_flag busy_ = ATOMIC_FLAG_INIT;
	std::atomic<bool> any_{false};
	Touch q_[kSize];
	uint32_t w_ = 0, r_ = 0, count_ = 0;
	Touch last_;
};
}  // namespace appcore
