#pragma once
// The harmony of the moment, without a cable: what chord a Push Chords plays,
// for the instruments that follow it (Push Chant). Pure C++17, no Rack
// dependency (tests/test_chant.cpp).
//
// A Chords anywhere in the rack publishes, at every sample, the chord it plays
// (its notes as pitch classes, its root, its degree and flavour) into a cell of
// the bus; a follower reads the bus in its own process(). As in NoteLink, no
// call between the modules: atomics only, one 32-bit word per cell so a reader
// never sees half a chord, nothing allocated or locked. A cell whose frame is
// older than a few samples is nobody's: a Chords removed leaves nothing behind.
// With several Chords in the rack the follower takes the one with the lowest
// module id (the first one placed), so the choice does not flicker.
//
// Any instrument may publish (the unified charter: CANOPEE's chords for CHANT):
// at every sample, HarmonyBus::get().publish(id, args.frame,
// HarmonyFrame::fromPitches(volts, n)) with the notes it plays, n = 0 when it
// is silent (an empty frame keeps its cell, chord = false).
#include "Quantum.hpp"
#include <atomic>
#include <cstdint>

namespace core {

struct HarmonyFrame {
	bool chord = false;     // a chord sounds now (held or latched)
	uint16_t mask = 0;      // bit n: pitch class n (0 = C) is a note of the chord
	int rootPc = 0;         // the chord's root, 0..11
	int degree = -1;        // its degree in the mood, 0..7 (7 = I an octave up), -1 = none
	int flavor = 0;         // theory::ChordFlavor
	// (corr2 melodie, M20, contract 4) the root of the chord that comes next, 0..11, when the
	// publisher's progression knows it (CANOPEE's sequence playing); -1 = unknown (a hand, a
	// patch of before, a publisher that does not say). Packed in bits 26-29 (0 = unknown).
	int nextRootPc = -1;
	bool any() const { return (mask & 0xFFF) != 0; }
	/// A chord from the notes a synth plays (CANOPEE's own chords, a keyboard):
	/// `volts` 1 V/oct (0 V = C4), the `n` notes that sound. The root is the
	/// lowest note; degree -1 and flavour 0 (unknown: a follower reads the mask).
	/// No note: an empty frame (chord false).
	static HarmonyFrame fromPitches(const float* volts, int n) {
		HarmonyFrame f;
		float low = 1e9f;
		for (int i = 0; i < n; i++) {
			int semis = static_cast<int>(volts[i] * 12.f + (volts[i] >= 0.f ? 0.5f : -0.5f));
			int pc = ((semis % 12) + 12) % 12;
			f.mask = static_cast<uint16_t>(f.mask | (1u << pc));
			if (volts[i] < low) {
				low = volts[i];
				f.rootPc = pc;
			}
		}
		f.chord = f.mask != 0;
		return f;
	}
	uint32_t pack() const {
		return (mask & 0xFFFu) | (static_cast<uint32_t>(rootPc & 15) << 12) | (static_cast<uint32_t>((degree + 1) & 15) << 16)
		       | (static_cast<uint32_t>(flavor & 15) << 20) | (chord ? 1u << 24 : 0u) | (1u << 25)
		       | (nextRootPc >= 0 && nextRootPc < 12 ? static_cast<uint32_t>(nextRootPc + 1) << 26 : 0u);  // (corr2 melodie, M20)
	}
	static HarmonyFrame unpack(uint32_t w) {
		HarmonyFrame f;
		f.mask = static_cast<uint16_t>(w & 0xFFFu);
		f.rootPc = static_cast<int>((w >> 12) & 15u) % 12;
		f.degree = static_cast<int>((w >> 16) & 15u) - 1;
		f.flavor = static_cast<int>((w >> 20) & 15u);
		f.chord = ((w >> 24) & 1u) != 0;
		const int nx = static_cast<int>((w >> 26) & 15u);  // (corr2 melodie, M20) 0: unknown
		f.nextRootPc = nx >= 1 && nx <= 12 ? nx - 1 : -1;
		return f;
	}
};

struct HarmonyBus {
	static constexpr int kCells = 8;
	static constexpr int64_t kStale = 4;  // samples

	/// The driver (a Chords), every sample. False: no free cell.
	bool publish(int64_t who, int64_t frame, const HarmonyFrame& f) {
		int mine = -1;
		for (int i = 0; i < kCells && mine < 0; i++)
			if (cell_[i].owner.load(std::memory_order_relaxed) == who)
				mine = i;
		for (int i = 0; i < kCells && mine < 0; i++) {
			int64_t o = cell_[i].owner.load(std::memory_order_relaxed);
			if (o == -1 || !(live(i, frame) || qt::justWritten(cell_[i].frame, frame))) {
				if (cell_[i].owner.compare_exchange_strong(o, who))
					mine = i;
			}
		}
		if (mine < 0)
			return false;
		cell_[mine].word.store(f.pack(), std::memory_order_relaxed);
		cell_[mine].frame.store(frame, std::memory_order_release);
		return true;
	}
	/// The follower: the harmony of the live driver with the lowest id. False:
	/// nobody publishes (out is left empty).
	bool read(int64_t frame, HarmonyFrame& out, int64_t* who = nullptr) const {
		int best = -1;
		int64_t bestId = 0;
		for (int i = 0; i < kCells; i++) {
			if (!live(i, frame))
				continue;
			int64_t o = cell_[i].owner.load(std::memory_order_relaxed);
			if (o < 0 || (best >= 0 && o >= bestId))
				continue;
			best = i;
			bestId = o;
		}
		out = HarmonyFrame();
		if (best < 0)
			return false;
		uint32_t w = cell_[best].word.load(std::memory_order_relaxed);
		if (!(w & (1u << 25)))
			return false;
		out = HarmonyFrame::unpack(w);
		if (who)
			*who = bestId;
		return true;
	}
	// (2026-11-05) wave 3: chord follow (core/ChordFollow.hpp, RACINE).
	/// The harmony of publisher `who` only. False: it does not publish now.
	bool readFrom(int64_t who, int64_t frame, HarmonyFrame& out) const {
		out = HarmonyFrame();
		for (int i = 0; i < kCells; i++) {
			if (who < 0 || cell_[i].owner.load(std::memory_order_relaxed) != who || !live(i, frame))
				continue;
			uint32_t w = cell_[i].word.load(std::memory_order_relaxed);
			if (!(w & (1u << 25)))
				return false;
			out = HarmonyFrame::unpack(w);
			return true;
		}
		return false;
	}
	/// The module ids publishing now (at most `max`), how many.
	int publishers(int64_t frame, int64_t* ids, int max) const {
		int n = 0;
		for (int i = 0; i < kCells && n < max; i++)
			if (live(i, frame)) {
				int64_t o = cell_[i].owner.load(std::memory_order_relaxed);
				if (o >= 0)
					ids[n++] = o;
			}
		return n;
	}
	/// The one of the plugin (the modules of one Rack share it).
	static HarmonyBus& get() {
		static HarmonyBus bus;
		return bus;
	}

private:
	bool live(int i, int64_t frame) const {
		int64_t d = frame - cell_[i].frame.load(std::memory_order_acquire);
		return d >= -kStale && d <= kStale;
	}
	struct Cell {
		std::atomic<int64_t> owner{-1};
		qt::Stamp frame{-1000};
		qt::Timed<uint32_t> word{0};
	};
	Cell cell_[kCells];
};

}  // namespace core
