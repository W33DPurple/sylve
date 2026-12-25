#pragma once
// (r1, M2) RECOLTE: what the audio thread gives back (the buffers of a take it
// swapped in) goes to the UI thread, which frees it. Never a delete on the
// audio thread, even when the UI has stopped emptying it: a queue, then a
// fixed spare row of places, then (both full, which the room checks of the
// module keep from happening) the buffer is left alone and counted, never
// freed there. No allocation, no lock.
#include "../../core/SpscQueue.hpp"

#include <atomic>
#include <cstddef>

namespace recolte {

template <typename T, size_t N, int Spare>
struct Trash {
	/// What it can hold before the UI empties it.
	static constexpr int kCapacity = static_cast<int>(N) - 1 + Spare;

	/// Audio thread: `p` to the UI thread. False: nowhere to put it (left
	/// alone, counted in `lost`; never freed on this thread).
	bool give(T* p) {
		if (!p)
			return true;
		if (q_.push(p)) {
			count_.fetch_add(1, std::memory_order_acq_rel);
			return true;
		}
		for (auto& s : spare_) {
			T* expected = nullptr;
			if (s.compare_exchange_strong(expected, p, std::memory_order_acq_rel)) {
				count_.fetch_add(1, std::memory_order_acq_rel);
				return true;
			}
		}
		lost_.fetch_add(1, std::memory_order_acq_rel);
		return false;
	}
	/// UI thread: free everything given back. The count freed.
	int collect() {
		int n = 0;
		T* p = nullptr;
		while (q_.pop(p)) {
			delete p;
			n++;
		}
		for (auto& s : spare_)
			if (T* q = s.exchange(nullptr, std::memory_order_acq_rel)) {
				delete q;
				n++;
			}
		count_.fetch_sub(n, std::memory_order_acq_rel);
		return n;
	}
	/// Waiting for the UI (any thread).
	int count() const { return count_.load(std::memory_order_acquire); }
	/// Places left before a give() would fail.
	int room() const { return kCapacity - count(); }
	/// Buffers that found no place (0 unless the room checks were skipped).
	int lost() const { return lost_.load(std::memory_order_acquire); }
	~Trash() { collect(); }

private:
	SpscQueue<T*, N> q_;
	std::atomic<T*> spare_[Spare] = {};
	std::atomic<int> count_{0};
	std::atomic<int> lost_{0};
};

}  // namespace recolte
