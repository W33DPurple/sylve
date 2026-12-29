#pragma once
// (2026-11-17, lot SONS2 voix) The voice bus: what the vocoder hears with no
// cable. Pure C++17, no Rack dependency (tests/test_voix.cpp).
//
// THE AUDIO. Each of the eight machines of the rack (core::kRackMachineKeys:
// FORET RACINE CANOPEE CHANT ROSEE BRUME ORAGE RECOLTE) writes, at every
// sample, the sound of its main outputs into its cell (Instrument::shareAudio
// does it for every machine that hands its sound to Push Core, patched or
// not); ORAGE writes what comes into its VOX IN jack (a microphone through
// Rack's audio module) into one more cell, VB_VOX. The vocoder insert
// (machines/insert/house/Voice.hpp) reads the cell of the modulator it is set
// to (MOD) and, for CARRIER = CANOPEE, CANOPEE's cell.
//
// As on the other buses: atomics only, nothing allocated or locked, one
// writer a cell (the first machine of that name; a second one of the same
// name is ignored). A reader takes the last sample written: whatever order
// Rack runs the modules in, it is the sample of this frame or of the one
// before (a modulator a sample late is not heard). A cell nobody wrote for a
// few hundred samples reads silence (a machine removed or bypassed leaves
// nothing behind).
//
// THE SUNG VOWEL. CHANT publishes the vowel of the note it plays (its setting
// VOWEL as the note's lock plays it, 0..1 over A E I O U and the hum M) with
// its gate; the CHOIR engine of CANOPEE (machines/canopee/Choir.hpp), set to
// follow CHANT, sings it.
//
// THE FRAME. The latest frame of the engine (Instrument::shareAudio writes
// it): what a Rack-free effect needs to read the other buses (HarmonyBus).
#include "Quantum.hpp"
#include <atomic>
#include <cmath>
#include <cstdint>

namespace core {

/// The cells: the machines in the order of kRackMachineKeys, then VOX IN.
/// (v2-spore) SPORE after RECOLTE, VOX one further (nothing saves a cell's number).
/// (v6 console) FRICHE, POLLEN, SOURCE, LIANE after SPORE (the order of
/// kRackMachineKeys), VOX after them: the readers name VB_VOX, never its number.
enum VoiceCell {
	VB_FORET,
	VB_RACINE,
	VB_CANOPEE,
	VB_CHANT,
	VB_ROSEE,
	VB_BRUME,
	VB_ORAGE,
	VB_RECOLTE,
	VB_SPORE,
	VB_FRICHE,
	VB_POLLEN,
	VB_SOURCE,
	VB_LIANE,
	VB_EPINE,   // (corr flux F13) after LIANE, the order of kRackMachineKeys
	VB_GRAINE,
	VB_ATELIER,  // (corrmod)
	VB_LISIERE,
	VB_VOX,
	// (lot1512 sounddesign) Core's sounds, for the envelope followers (core/AmpFollow.hpp):
	// its input (guitar, microphone), its master, its four returns. Written by Push Core.
	VB_INPUT,
	VB_MASTER,
	VB_BUSA,
	VB_BUSB,
	VB_BUSC,
	VB_BUSD,
	VB_COUNT
};

struct VoiceBus {
	/// Reads of the same sample before a cell counts as gone (the writer runs
	/// once a frame; a reader may run several times between two of its writes
	/// only if it was removed).
	static constexpr int kStale = 256;

	/// A machine, every sample: its sound (volts). `who`: its module id.
	void write(int cell, int64_t who, int64_t frame, float left, float right) {
		if (cell < 0 || cell >= VB_COUNT)
			return;
		Cell& c = cells_[cell];
		int64_t o = c.owner.load(std::memory_order_relaxed);
		if (o != who) {
			// A cell is free when nobody wrote it for a while.
			int64_t last = c.frame.load(std::memory_order_relaxed);
			if (o != -1 && ((frame - last >= 0 && frame - last < kStale) || qt::justWritten(c.frame, frame)))
				return;
			if (!c.owner.compare_exchange_strong(o, who))
				return;
		}
		c.left.store(std::isfinite(left) ? left : 0.f, std::memory_order_relaxed);
		c.right.store(std::isfinite(right) ? right : 0.f, std::memory_order_relaxed);
		c.frame.store(frame, std::memory_order_release);
		tickFrame(frame);
	}
	/// The engine's frame, as the latest writer saw it.
#ifndef PUSHRACK_APP
	void tickFrame(int64_t frame) { now_.store(frame, std::memory_order_relaxed); }
	int64_t frame() const { return now_.load(std::memory_order_relaxed); }
#else
	// Every machine writes it at every sample, each at its own place in the
	// quantum: what is kept is the frame less the engine's clock, the same for
	// all of them (written once), and each reads its own frame from it.
	static int64_t clock(const qt::Now* w) { return static_cast<int64_t>(w->epoch) * w->n + w->offset; }
	void tickFrame(int64_t frame) {
		const qt::Now* w = qt::now();
		const int64_t base = w ? frame - clock(w) : frame;
		if (now_.load(std::memory_order_relaxed) != base)
			now_.store(base, std::memory_order_relaxed);
	}
	int64_t frame() const {
		const qt::Now* w = qt::now();
		return now_.load(std::memory_order_relaxed) + (w ? clock(w) : 0);
	}
#endif

	/// A reader: the last sample of `cell`; false (and silence) when nobody
	/// writes it. `seen` / `same` belong to the reader (one pair a cell it
	/// reads): they count the reads of the same sample.
	bool read(int cell, float& left, float& right, int64_t& seen, int& same) const {
		left = right = 0.f;
		if (cell < 0 || cell >= VB_COUNT)
			return false;
		const Cell& c = cells_[cell];
		if (c.owner.load(std::memory_order_relaxed) < 0)
			return false;
		int64_t f = c.frame.load(std::memory_order_acquire);
		c.readAt.store(f, std::memory_order_relaxed);  // (lot 0812E dormir) somebody listens to it
		if (f == seen) {
			if (++same > kStale)
				return false;
		}
		else {
			seen = f;
			same = 0;
		}
		left = c.left.load(std::memory_order_relaxed);
		right = c.right.load(std::memory_order_relaxed);
		return true;
	}
	/// (lot 29) A look at `cell` now and then (SEVE's GEN: which machines sound), without keeping its
	/// machine awake; false when nobody wrote it since the last look (`seen`, one a cell).
	bool peek(int cell, float& left, float& right, int64_t& seen) const {
		left = right = 0.f;
		if (!held(cell))
			return false;
		const Cell& c = cells_[cell];
		const int64_t f = c.frame.load(std::memory_order_acquire);
		if (f == seen)
			return false;
		seen = f;
		left = c.left.load(std::memory_order_relaxed);
		right = c.right.load(std::memory_order_relaxed);
		return true;
	}
	/// Does a machine own `cell` (it is on the rack)?
	bool held(int cell) const { return cell >= 0 && cell < VB_COUNT && cells_[cell].owner.load(std::memory_order_relaxed) >= 0; }
	/// (lot 0812E dormir) The writer's frame a reader last read `cell` at
	/// (far in the past: nobody reads it).
	int64_t readAt(int cell) const {
		if (cell < 0 || cell >= VB_COUNT)
			return -(int64_t(1) << 40);
		return cells_[cell].readAt.load(std::memory_order_relaxed);
	}
	/// The writer leaves (removed): its cell is free at once.
	void drop(int64_t who) {
		for (Cell& c : cells_) {
			int64_t o = who;
			if (c.owner.compare_exchange_strong(o, -1))
				c.frame.store(-1000000, std::memory_order_relaxed);
		}
		int64_t o = who;
		if (vowelOwner_.compare_exchange_strong(o, -1))
			vowelFrame_.store(-1000000, std::memory_order_relaxed);
	}

	// --- the sung vowel (CHANT) -----------------------------------------------------------
	/// CHANT, every sample: the vowel of its note (0..1: A E I O U M), its gate.
	void sing(int64_t who, int64_t frame, float vowel, bool gate) {
		int64_t o = vowelOwner_.load(std::memory_order_relaxed);
		if (o != who) {
			int64_t last = vowelFrame_.load(std::memory_order_relaxed);
			if (o != -1 && ((frame - last >= 0 && frame - last < kStale) || qt::justWritten(vowelFrame_, frame)))
				return;
			if (!vowelOwner_.compare_exchange_strong(o, who))
				return;
		}
		vowel_.store(vowel < 0.f ? 0.f : (vowel > 1.f ? 1.f : vowel), std::memory_order_relaxed);
		gate_.store(gate, std::memory_order_relaxed);
		vowelFrame_.store(frame, std::memory_order_release);
	}
	/// The vowel CHANT sings; false when no CHANT publishes (out untouched).
	bool sung(int64_t frame, float& vowel, bool* gate = nullptr) const {
		if (vowelOwner_.load(std::memory_order_relaxed) < 0)
			return false;
		int64_t d = frame - vowelFrame_.load(std::memory_order_acquire);
		if (d < -kStale || d > kStale)
			return false;
		vowel = vowel_.load(std::memory_order_relaxed);
		if (gate)
			*gate = gate_.load(std::memory_order_relaxed);
		return true;
	}

	/// The one of the plugin.
	static VoiceBus& get() {
		static VoiceBus bus;
		return bus;
	}
	/// For the tests: every cell free.
	void clear() {
		for (Cell& c : cells_) {
			c.owner.store(-1);
			c.frame.store(-1000000);
			c.left.store(0.f);
			c.right.store(0.f);
			c.readAt.store(-(int64_t(1) << 40));
		}
		vowelOwner_.store(-1);
		vowelFrame_.store(-1000000);
	}

private:
	struct Cell {
		std::atomic<int64_t> owner{-1};
		qt::Stamp frame{-1000000};
		qt::Timed<float> left{0.f}, right{0.f};
		mutable qt::Stamp readAt{-(int64_t(1) << 40)};  // (lot 0812E dormir)
	};
	Cell cells_[VB_COUNT];
	std::atomic<int64_t> now_{0};
	std::atomic<int64_t> vowelOwner_{-1};
	qt::Stamp vowelFrame_{-1000000};
	qt::Timed<float> vowel_{0.f};
	qt::Timed<bool> gate_{false};
};

}  // namespace core
