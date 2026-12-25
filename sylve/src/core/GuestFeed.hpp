#pragma once
// (réanalyse 4, 2026-11-19) A GUEST AS A MOD SOURCE, WITH NO CABLE. Pure
// C++17, no Rack header (tests/test_invites.cpp).
//
// Every Instrument holds one GuestFeed (Instrument::guestFeed). A guest
// machine (core/Guests.hpp: a Push Turing against FORET, RACINE...) writes
// four volts there at every sample; the machine's ModIn (core/ModIn.hpp) reads
// them in setJacks() as if they came from its four MOD jacks, for each jack
// that has NO cable: a cable always wins, and a jack with no target does
// nothing, as before. The targets and amounts are the MOD ones (Device > MOD >
// CV IN, or the right-click menu of the jack): nothing new to learn.
//
// The rules are those of the note link (core/NoteLink.hpp): one writer at a
// time (the first that writes owns the feed until it stops, a second one is
// refused), atomics only, nothing allocated or locked. The writer bumps a
// counter at each write; the reader calls the feed dead when the counter has
// not moved for kStale of its samples (the guest removed, moved away), and
// the jacks go back to silence.
#include "Quantum.hpp"
#include <atomic>
#include <cmath>
#include <cstdint>

namespace core {

struct GuestFeed {
	static constexpr int kVolts = 4;
	/// Reader samples without a write before the feed is nobody's.
	static constexpr int kStale = 4;

	// --- the writer (the guest, its audio thread) ---------------------------------
	/// `who`: the guest's module id; `name`: a string literal ("TURING");
	/// `mask`: which of the four volts it gives. False: another guest has it.
	bool write(int64_t who, const float* volts, uint8_t mask, const char* name) {
		int64_t o = owner_.load(std::memory_order_relaxed);
		if (o != who) {
			if (o != -1 && quiet_.load(std::memory_order_relaxed) < kStale)
				return false;
			if (!owner_.compare_exchange_strong(o, who))
				return false;
		}
		for (int i = 0; i < kVolts; i++) {
			float v = volts && ((mask >> i) & 1u) ? volts[i] : 0.f;
			v_[i].store(std::isfinite(v) ? (v < -10.f ? -10.f : (v > 10.f ? 10.f : v)) : 0.f, std::memory_order_relaxed);
		}
		mask_.store(mask, std::memory_order_relaxed);
		name_.store(name, std::memory_order_relaxed);
		seq_.fetch_add(1, std::memory_order_release);
		return true;
	}
	/// The guest lets go (its side switched off): the feed is free at once.
	void drop(int64_t who) {
		int64_t o = who;
		if (owner_.compare_exchange_strong(o, -1))
			mask_.store(0, std::memory_order_relaxed);
	}

	// --- the reader (the machine, its audio thread, once a sample) ---------------
	/// Which volts are live now (bit i = volt i). Call once per sample.
	uint8_t take(float* out) {
		uint32_t s = seq_.load(std::memory_order_acquire);
		if (s != seen_) {
			seen_ = s;
			quiet_.store(0, std::memory_order_relaxed);
		}
		else {
			int q = quiet_.load(std::memory_order_relaxed);
			if (q < kStale)
				quiet_.store(q + 1, std::memory_order_relaxed);
		}
		if (quiet_.load(std::memory_order_relaxed) >= kStale || owner_.load(std::memory_order_relaxed) < 0) {
			for (int i = 0; i < kVolts; i++)
				out[i] = 0.f;
			return 0;
		}
		uint8_t m = mask_.load(std::memory_order_relaxed);
		for (int i = 0; i < kVolts; i++)
			out[i] = (m >> i) & 1u ? v_[i].load(std::memory_order_relaxed) : 0.f;
		return m;
	}
	/// Who feeds it (for the displays), nullptr = nobody. Any thread.
	const char* feeder() const {
		return owner_.load(std::memory_order_relaxed) >= 0 && quiet_.load(std::memory_order_relaxed) < kStale
		           ? name_.load(std::memory_order_relaxed)
		           : nullptr;
	}
	int64_t ownerId() const { return owner_.load(std::memory_order_relaxed); }

private:
	std::atomic<int64_t> owner_{-1};
	qt::Timed<uint32_t> seq_{0};
	qt::Timed<uint8_t> mask_{0};
	qt::Timed<float> v_[kVolts] = {};
	qt::Timed<const char*> name_{nullptr};
	qt::Timed<int> quiet_{kStale};
	uint32_t seen_ = 0;  // the reader's alone
};

}  // namespace core
