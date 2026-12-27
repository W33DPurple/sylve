#pragma once
// (appli, 24/12) What one module says to another, when each module plays N
// samples in a row on its own core (the application's engine, app/engine/)
// instead of all of them one sample at a time (Rack's).
//
//   In Rack (PUSHRACK_APP not defined): qt::Timed<T> and qt::Stamp ARE
//   std::atomic<T>: nothing changes, not a bit of the sound.
//
//   In the application: all modules play the same N frames at the same time, in
//   parallel. A Timed cell keeps what its writer stored at each frame of the
//   quantum; another module reads, at frame offset k, what the cell held at
//   offset k of the PREVIOUS quantum. So every link between two modules is a
//   cable N samples long (32 = 0.7 ms), sample accurate, the same whatever the
//   number of threads and the order they run in. The writer itself reads its
//   own stores at once.
//
//   qt::Stamp is a frame number carried that way: read by another module it is
//   moved on by N, so that "written at frame f - 1", "stale after 4 samples" and
//   the ages keep their meaning with no change in the code that tests them.
//
// Which type for a cell shared between modules:
//   Timed   state one module publishes and others follow (a tick, an envelope,
//           an audio sample, a chord, a counter of hits: fetch_add is recorded).
//   Stamp   args.frame published next to it.
//   std::atomic (as before)  a mailbox (one side stores a request, the other
//           takes it with exchange()), an owner claimed by compare_exchange, a
//           value only the UI thread reads or writes, a setting that never
//           needs the sample.
// A thread with no engine context (UI, workers, tests) reads and writes the
// live value; what it stores reaches the modules at the next quantum.
//
// What the engine owes the cells (app/engine/):
//   * the frames of a quantum follow those of the one before, `epoch` goes up by
//     one, `n` is even (core::AudioLink alternates two cells) and stays the same;
//   * at the barrier, no module playing: commit() on every cell of every dirty
//     list (then cleared, its capacity kept), THEN settlePosted();
//   * a module is destroyed between two quanta, after the barrier.
//
// A store of the value the cell holds already costs a compare and records nothing.
// A negative Stamp is "never" (-1, -1000, INT64_MIN...): it is not moved on.
#include <atomic>
#include <cstdint>

#ifndef PUSHRACK_APP

namespace qt {
template <typename T>
using Timed = std::atomic<T>;
using Stamp = std::atomic<int64_t>;
/// (the application) A stamp somebody else stored during this very quantum: the
/// cell it guards is taken, though load() does not say so yet. Rack: load() does.
constexpr bool justWritten(const Stamp&, int64_t) { return false; }
/// The flag of a table built at its first use. (The application) one thread
/// builds it, the others wait: no return between the test and `built = true`.
using Built = bool;
}  // namespace qt
/// A static buffer of text (the application: one a thread).
#define QT_THREAD

#else

#include <cstring>
#include <thread>
#include <type_traits>
#include <vector>

namespace qt {

constexpr int kMaxQuantum = 64;

struct CellBase {
	/// The barrier, no module playing: what was stored during the quantum becomes readable.
	virtual void commit() = 0;
	/// The barrier, after the commits: the live value (stored by a thread outside
	/// the engine) becomes readable.
	virtual void settleLive() = 0;

protected:
	~CellBase() = default;
};

/// What an engine thread is doing. One per thread; `offset` moves at each sample.
struct Now {
	int offset = 0;     // 0..n-1
	int n = 32;         // samples of the quantum
	uint32_t epoch = 1; // the quantum, from 1
	uint32_t who = 0;   // the module that plays (from 1)
	std::vector<CellBase*> dirty;
};

#ifdef _WIN32
// Thread-local storage without mingw's emulated TLS (a function call and a
// lock each): one slot of the thread's block, read by one instruction. Until
// the slot is taken (app/engine/Quantum.cpp, before the other constructors)
// the index names a field of the block Windows leaves null (kNoSlot): a cell
// written by an earlier constructor sees "no engine context", never the slot of
// somebody else.
constexpr unsigned long kNoSlot = 66;  // TEB+0x1690 (Vdm): null in every 64-bit process
extern unsigned long gTlsIndex;        // kNoSlot, then always < 64
inline Now* now() {
	void* p;
	__asm__("movq %%gs:0x1480(,%1,8), %0" : "=r"(p) : "r"(static_cast<uint64_t>(gTlsIndex)));
	return static_cast<Now*>(p);
}
#else
// Linux, macOS: the compiler's own, null until setNow(). __thread and not thread_local: no
// constructor to look for at each access from another file.
extern __thread Now* gNow;
inline Now* now() { return gNow; }
#endif
void setNow(Now* n);
/// A store from outside the engine: settled at the next barrier.
void postLive(CellBase* c);
/// A cell destroyed: out of the list of postLive().
void forget(CellBase* c);
/// The barrier (no module playing, the dirty lists committed): the stores from
/// outside. Never waits: a list being written is taken at the next barrier.
void settlePosted();

template <typename T, bool STAMP>
class Cell final : CellBase {
	static_assert(std::is_trivially_copyable<T>::value, "qt::Timed: a plain value");

public:
	Cell() : Cell(T()) {}
	Cell(T v) : settled_(v), before_(v), live_(v) {}  // NOLINT: as std::atomic
	Cell(const Cell&) = delete;
	Cell& operator=(const Cell&) = delete;
	~Cell() {
		if (posted_.load(std::memory_order_relaxed))
			forget(this);
	}

	T load(std::memory_order = std::memory_order_seq_cst) const {
		const Now* w = now();
		if (!w)
			return live_.load(std::memory_order_acquire);
		if (writer_.load(std::memory_order_relaxed) == w->who)
			return own(w);
		T v = settled_;
		if (epoch_ + 1u == w->epoch) {
			const uint64_t m = prevMask_ & (~uint64_t(0) >> (63 - w->offset));
			v = m ? hist_[prev_][63 - __builtin_clzll(m)] : before_;
		}
		if constexpr (STAMP)
			v = v < 0 ? v : static_cast<T>(v + w->n);
		return v;
	}
	/// The live value, whoever stored it (justWritten()).
	T latest() const { return live_.load(std::memory_order_acquire); }
	operator T() const { return load(); }

	void store(T v, std::memory_order = std::memory_order_seq_cst) {
		Now* w = now();
		if (w && writer_.load(std::memory_order_relaxed) == w->who && same(v, own(w)))
			return;
		live_.store(v, std::memory_order_release);
		record(w, v);
	}
	T operator=(T v) {
		store(v);
		return v;
	}

	// Read-modify-write: on the live value (two modules may meet on it), and
	// recorded for those who only load().
	T exchange(T v, std::memory_order = std::memory_order_seq_cst) {
		T was = live_.exchange(v, std::memory_order_acq_rel);
		record(now(), v);
		return was;
	}
	template <typename U>
	T fetch_add(U d, std::memory_order = std::memory_order_seq_cst) {
		T was = live_.fetch_add(d, std::memory_order_acq_rel);
		record(now(), static_cast<T>(was + d));
		return was;
	}
	bool compare_exchange_strong(T& expected, T v, std::memory_order = std::memory_order_seq_cst, std::memory_order = std::memory_order_seq_cst) {
		if (!live_.compare_exchange_strong(expected, v, std::memory_order_acq_rel, std::memory_order_acquire))
			return false;
		record(now(), v);
		return true;
	}

private:
	static bool same(const T& a, const T& b) { return std::memcmp(&a, &b, sizeof(T)) == 0; }
	uint64_t claimOf(const Now* w) const { return (uint64_t(w->epoch) << 32) | w->who; }
	/// The writer's own view: its last store. Not the live value, which another
	/// module (or the UI) may be moving right now.
	T own(const Now* w) const {
		return claim_.load(std::memory_order_relaxed) == claimOf(w) ? hist_[prev_ ^ 1][63 - __builtin_clzll(curMask_)] : settled_;
	}
	void record(Now* w, T v) {
		if (!w) {
			writer_.store(0, std::memory_order_relaxed);
			if (!posted_.exchange(true, std::memory_order_seq_cst))
				postLive(this);
			return;
		}
		// One module writes a cell during a quantum; a second one in the same
		// quantum only moves the live value (settled at the barrier).
		const uint64_t mine = claimOf(w);
		uint64_t c = claim_.load(std::memory_order_acquire);
		if (c != mine) {
			if ((c >> 32) == w->epoch || !claim_.compare_exchange_strong(c, mine, std::memory_order_acq_rel))
				return;
			curMask_ = 0;
			if (writer_.load(std::memory_order_relaxed) != w->who)
				writer_.store(w->who, std::memory_order_relaxed);
			w->dirty.push_back(this);
		}
		hist_[prev_ ^ 1][w->offset] = v;
		curMask_ |= uint64_t(1) << w->offset;
	}
	void commit() override {
		epoch_ = static_cast<uint32_t>(claim_.load(std::memory_order_relaxed) >> 32);
		before_ = settled_;
		prevMask_ = curMask_;
		prev_ ^= 1;
		settled_ = live_.load(std::memory_order_acquire);
	}
	void settleLive() override {
		// A full barrier between the two: a store that comes in between posts again.
		posted_.exchange(false, std::memory_order_seq_cst);
		settled_ = live_.load(std::memory_order_seq_cst);
	}

	// What the readers read: written at the barrier (and once by a new writer).
	std::atomic<uint32_t> writer_{0};
	uint32_t epoch_ = 0xFFFFFFF0u;  // the quantum prevMask_ tells of (none yet)
	uint64_t prevMask_ = 0;
	uint32_t prev_ = 0;  // which half of hist_ is that quantum's
	T settled_, before_;
	// What the writer writes at each sample: on cache lines of its own.
	char gapA_[64];
	std::atomic<T> live_;
	std::atomic<uint64_t> claim_{0};
	uint64_t curMask_ = 0;
	std::atomic<bool> posted_{false};
	char gapB_[64];
	T hist_[2][kMaxQuantum]{};
};

template <typename T>
using Timed = Cell<T, false>;
using Stamp = Cell<int64_t, true>;
/// A stamp somebody else stored during this very quantum (its live value within
/// a quantum of `frame`): the cell it guards is taken, though load() does not say so yet.
inline bool justWritten(const Stamp& s, int64_t frame) {
	const Now* w = now();
	const int64_t d = frame - s.latest();
	const int64_t n = w ? w->n : kMaxQuantum;
	return d < n && d > -n;
}

/// The flag of a table built at its first use: whoever finds it down builds the
/// table, the others wait for `built = true`.
class Built {
public:
	constexpr Built(bool) {}  // NOLINT: as bool
	operator bool() {
		if (state_.load(std::memory_order_acquire) == 2)
			return true;
		int down = 0;
		if (state_.compare_exchange_strong(down, 1, std::memory_order_acquire))
			return false;
		while (state_.load(std::memory_order_acquire) != 2)
			std::this_thread::yield();
		return true;
	}
	void operator=(bool) { state_.store(2, std::memory_order_release); }

private:
	std::atomic<int> state_{0};
};
}  // namespace qt
#define QT_THREAD thread_local

#endif
