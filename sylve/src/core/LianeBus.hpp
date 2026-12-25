#pragma once
// (2026-11-23, lot v3 LIANE) The hits LIANE gives with no cable to the
// machines that take no notes: FORET (a hit on one of its eight tracks) and
// ROSEE (a strike of one of its eight voices, on a degree of the key). Pure
// C++17, no Rack dependency (tests/test_liane.cpp). The synths (RACINE,
// CANOPEE, BRUME, SPORE, FRICHE) are played through their note link instead
// (core/NoteLink.hpp), with its rules.
//
// Each lane is a counter: LIANE adds one at every hit (with its velocity and
// its degree); the machine keeps the last count it saw and plays a hit when
// the count moves. Nothing allocated or locked, any thread, any order of the
// modules: a hit written after the machine read this frame is played on the
// next one (a sample late). Two LIANEs may hit the same lane (the counts add).
// A machine that starts reading takes the count as it is (no old hit plays).
#include "Quantum.hpp"
#include <atomic>
#include <cstdint>

namespace core {

constexpr int kLianeLanes = 8;

struct LianeHits {
	enum Cell { LH_FORET, LH_ROSEE, LH_EPINE, LH_GRAINE, LH_COUNT };  // (corr flux F14) EPINE's pads, GRAINE's slots

	/// LIANE: a hit on `lane` (0..7) of `cell`, at `vel` (0..1), on `degree`
	/// (ROSEE: a degree of its key; FORET does not read it).
	void hit(int cell, int lane, float vel, int degree) {
		if (cell < 0 || cell >= LH_COUNT || lane < 0 || lane >= kLianeLanes)
			return;
		Lane& l = lanes_[cell][lane];
		l.vel.store(vel < 0.f ? 0.f : (vel > 1.f ? 1.f : vel), std::memory_order_relaxed);
		l.degree.store(degree, std::memory_order_relaxed);
		l.count.fetch_add(1u, std::memory_order_release);
	}

	/// What a machine keeps of the bus: the count seen on each lane.
	struct Reader {
		uint32_t seen[kLianeLanes] = {};
		bool primed = false;
		/// Hits on any lane since the reader started (for a status line).
		uint32_t heard = 0;
		// (v6) Not the cell's first reader: the owner's beat last seen, and how
		// long it stood still (an owner removed is replaced).
		uint32_t ownerBeatSeen = 0;
		uint32_t ownerStill = 0;
		Reader() = default;
		Reader(const Reader&) = delete;
		Reader& operator=(const Reader&) = delete;
		~Reader();  // lets go of the cells it owns (the machine removed)
	};
	/// (v6) Reader `r` gone: the cells it owned are free at once.
	void release(const Reader* r) {
		for (auto& o : owner_) {
			const void* x = r;
			o.compare_exchange_strong(x, nullptr);
		}
	}
	/// (v6) Two FORET (or two ROSEE): the hits went to both. The first reader
	/// of a cell owns it; another one plays nothing until the owner has stood
	/// still for kOwnerStill of its calls (removed, bypassed): then it takes over.
	static constexpr uint32_t kOwnerStill = 8u * 48000u;
	/// A machine, every sample (or block): true when `lane` was hit since the
	/// last call; its velocity and degree in `vel` / `degree`.
	bool take(int cell, Reader& r, int lane, float& vel, int& degree) const {
		if (cell < 0 || cell >= LH_COUNT || lane < 0 || lane >= kLianeLanes)
			return false;
		const void* me = &r;
		const void* own = owner_[cell].load(std::memory_order_acquire);
		if (own != me) {
			uint32_t b = ownerBeat_[cell].load(std::memory_order_relaxed);
			bool free = own == nullptr;
			if (!free) {
				if (b != r.ownerBeatSeen) {
					r.ownerBeatSeen = b;
					r.ownerStill = 0;
				}
				else if (++r.ownerStill > kOwnerStill)
					free = true;
			}
			if (!free || !owner_[cell].compare_exchange_strong(own, me)) {
				r.seen[lane] = lanes_[cell][lane].count.load(std::memory_order_relaxed);  // no old hit once it owns
				r.primed = true;
				return false;
			}
		}
		if (lane == 0)
			ownerBeat_[cell].fetch_add(1u, std::memory_order_relaxed);
		if (!r.primed) {
			for (int i = 0; i < kLianeLanes; i++)
				r.seen[i] = lanes_[cell][i].count.load(std::memory_order_acquire);
			r.primed = true;
			return false;
		}
		const Lane& l = lanes_[cell][lane];
		uint32_t c = l.count.load(std::memory_order_acquire);
		if (c == r.seen[lane])
			return false;
		r.seen[lane] = c;
		vel = l.vel.load(std::memory_order_relaxed);
		degree = l.degree.load(std::memory_order_relaxed);
		r.heard++;
		return true;
	}
	/// Quick test: anything on `cell` since the reader's counts (no lane taken).
	bool any(int cell, const Reader& r) const {
		if (cell < 0 || cell >= LH_COUNT || !r.primed)
			return cell >= 0 && cell < LH_COUNT && !r.primed;
		for (int i = 0; i < kLianeLanes; i++)
			if (lanes_[cell][i].count.load(std::memory_order_relaxed) != r.seen[i])
				return true;
		return false;
	}

	static LianeHits& get() {
		static LianeHits bus;
		return bus;
	}

private:
	struct Lane {
		qt::Timed<uint32_t> count{0};
		qt::Timed<float> vel{0.f};
		qt::Timed<int> degree{0};
	};
	Lane lanes_[LH_COUNT][kLianeLanes];
	mutable std::atomic<const void*> owner_[LH_COUNT] = {};
	mutable std::atomic<uint32_t> ownerBeat_[LH_COUNT] = {};
};
inline LianeHits::Reader::~Reader() { LianeHits::get().release(this); }

}  // namespace core
