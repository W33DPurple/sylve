#pragma once
// (lot1512 son, 4) THE NOTE OF THE BASS, without a cable: RACINE publishes the note its line
// plays (the fundamental, MIDI), FORÊT's kick can follow it (KIT 2/3 COUCHES S, encoder 8,
// K.BASS: off by default). Pure C++17, no Rack dependency (tests/test_lot1512_son_kickbass.cpp).
//
// As SidechainBus / HarmonyBus: a publisher writes at every sample, into a cell with its module
// id and the frame, the note it holds (the last note struck: a rest keeps it, the kick follows
// the line, not its gates); a reader takes the live cell with the lowest id (the first RACINE
// placed: the choice does not flicker). A cell older than a few samples is nobody's: a RACINE
// removed leaves nothing. Atomics only, nothing allocated or locked.
//
//   publisher, every sample:   core::BassBus::get().publish(id, args.frame, midi);
//   reader:                    int midi = core::BassBus::get().read(args.frame);  // -1: nobody
#include "Quantum.hpp"
#include <atomic>
#include <cmath>
#include <cstdint>

namespace core {

struct BassBus {
	static constexpr int kCells = 4;
	static constexpr int64_t kStale = 4;  // samples

	/// The publisher, every sample: `midi` the note of its line (-1 = none yet). False: no free cell.
	bool publish(int64_t who, int64_t frame, int midi) {
		int mine = -1;
		for (int i = 0; i < kCells && mine < 0; i++)
			if (cell_[i].owner.load(std::memory_order_relaxed) == who)
				mine = i;
		for (int i = 0; i < kCells && mine < 0; i++) {
			int64_t o = cell_[i].owner.load(std::memory_order_relaxed);
			if (o == -1 || !(live(i, frame) || qt::justWritten(cell_[i].frame, frame)))
				if (cell_[i].owner.compare_exchange_strong(o, who))
					mine = i;
		}
		if (mine < 0)
			return false;
		cell_[mine].note.store(midi < -1 ? -1 : (midi > 127 ? 127 : midi), std::memory_order_relaxed);
		cell_[mine].frame.store(frame, std::memory_order_release);
		return true;
	}
	void drop(int64_t who) {
		for (Cell& c : cell_) {
			int64_t o = who;
			if (c.owner.compare_exchange_strong(o, -1))
				c.frame.store(-1000, std::memory_order_relaxed);
		}
	}
	/// The note of the live publisher with the lowest id; -1: nobody publishes (or no note yet).
	int read(int64_t frame) const {
		int best = -1;
		int64_t bestId = 0;
		for (int i = 0; i < kCells; i++) {
			if (!live(i, frame))
				continue;
			const int64_t o = cell_[i].owner.load(std::memory_order_relaxed);
			if (o < 0 || (best >= 0 && o >= bestId))
				continue;
			best = i;
			bestId = o;
		}
		return best < 0 ? -1 : cell_[best].note.load(std::memory_order_relaxed);
	}
	static BassBus& get() {
		static BassBus bus;
		return bus;
	}
	/// The tests: every cell free.
	void clear() {
		for (Cell& c : cell_) {
			c.owner.store(-1, std::memory_order_relaxed);
			c.frame.store(-1000, std::memory_order_relaxed);
			c.note.store(-1, std::memory_order_relaxed);
		}
	}

  private:
	struct Cell {
		std::atomic<int64_t> owner{-1};
		qt::Stamp frame{-1000};
		qt::Timed<int> note{-1};
	};
	Cell cell_[kCells];
	bool live(int i, int64_t frame) const {
		const int64_t f = cell_[i].frame.load(std::memory_order_acquire);
		return f >= frame - kStale && f <= frame + kStale;
	}
};

/// (lot1512 son, 4) The kick's note for a bass note: its pitch class between 43 and 62 Hz (F1 to
/// B1: five of the twelve classes), else its fifth there (C, C#, D, D#, E: G1 .. B1). The Hz.
inline float kickHzForBass(int midi) {
	if (midi < 0)
		return 0.f;
	const int pc = midi % 12;
	auto place = [](int cls) {
		// the note of class `cls` in octave 1 (MIDI 24 = C1, 32.7 Hz) or 2
		int m = 24 + cls;
		float hz = 440.f * std::exp2((static_cast<float>(m) - 69.f) / 12.f);
		if (hz < 43.f) {
			m += 12;
			hz *= 2.f;
		}
		return hz;
	};
	const float hz = place(pc);
	if (hz >= 43.f && hz < 62.f)
		return hz;
	return place((pc + 7) % 12);  // the fifth
}

}  // namespace core
