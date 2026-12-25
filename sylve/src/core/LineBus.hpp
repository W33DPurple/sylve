#pragma once
// (lot1512 sounddesign) FOLLOW: a machine plays the line another one plays,
// live, with no cable and no copy (the owner, 15/12: "jouer la ligne de telle
// machine"). RACINE doubled by SPORE, CHANT's melody doubled by CANOPEE,
// ROSEE's voices played by CANOPEE...
//
// One cell a machine of the rack (the order of kRackMachineKeys). A machine
// that can give its line (Instrument::lineNow: its notes as a NoteFrame, the
// pitch as it moves, the gate, the velocity and accent, the slide, a number a
// note) writes its cell only while a follower asked for it in the last
// samples (nothing at rest). The follower reads the cell of the machine it
// follows, moves it by octaves and semitones, and plays it through its own
// note link, as a driver next door would: it keeps its sound, its effects and
// its own pads. The line followed changes: the follower plays the new notes
// as they come (nothing copied). A loop (A follows B follows A) is refused.
//
// Threading: one writer a cell (the machine), any number of readers (each
// takes a whole frame through a sequence counter, or keeps the last it took).
// Atomics only, nothing allocated. Pure C++17 (tests/test_lot1512_sd_follow.cpp).
#include "Quantum.hpp"
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "NoteLink.hpp"
#include "RackMod.hpp"

namespace core {

constexpr int kLineCells = kRackMachines;

struct LineCell {
	qt::Timed<uint32_t> seq{0};
	qt::Stamp frame{-1000};   // the sample it was written
	qt::Stamp wanted{-1000};  // the last sample a follower asked for it
	qt::Timed<int> follows{-1};        // the cell this machine follows itself (-1 none), for the loops
	qt::Stamp followsAt{-1000};
	qt::Timed<int> channels{0};
	qt::Timed<float> pitch[kLinkVoices] = {};
	qt::Timed<float> gate[kLinkVoices] = {};
	qt::Timed<float> vel[kLinkVoices] = {};
	qt::Timed<float> press[kLinkVoices] = {};
	qt::Timed<uint8_t> slide[kLinkVoices] = {};
	qt::Timed<uint16_t> serial[kLinkVoices] = {};
	qt::Timed<int> step{-1};  // (lot1512, suite) the step its sequencer plays (-1: none), for the follower's locks
	// (lot2012 rosee3) The instrument the line asks for (NoteFrame::instr, instrGen: CHANT's GEN).
	qt::Timed<uint8_t> instr{0};
	qt::Timed<uint16_t> instrGen{0};
};

struct LineBus {
	static constexpr int64_t kStale = 4;      // samples: a line older than that is gone
	static constexpr int64_t kWantFor = 512;  // samples a follower's ask keeps the line written

	LineCell cell[kLineCells];

	static bool valid(int c) { return c >= 0 && c < kLineCells; }
	static bool near(int64_t a, int64_t b, int64_t d) { return a - b >= -d && a - b <= d; }

	/// The machine: is its line wanted now? (one atomic load)
	bool wanted(int c, int64_t frame) const {
		return valid(c) && near(frame, cell[c].wanted.load(std::memory_order_relaxed), kWantFor);
	}
	void publish(int c, int64_t frame, const NoteFrame& f, int step = -1) {
		if (!valid(c))
			return;
		LineCell& k = cell[c];
		uint32_t s = k.seq.load(std::memory_order_relaxed);
		k.seq.store(s + 1);
		int n = f.channels < 0 ? 0 : (f.channels > kLinkVoices ? kLinkVoices : f.channels);
		k.channels.store(n, std::memory_order_relaxed);
		for (int i = 0; i < n; i++) {
			k.pitch[i].store(f.pitch[i], std::memory_order_relaxed);
			k.gate[i].store(f.gate[i], std::memory_order_relaxed);
			k.vel[i].store(f.vel[i], std::memory_order_relaxed);
			k.press[i].store(f.press[i], std::memory_order_relaxed);
			k.slide[i].store(f.slide[i], std::memory_order_relaxed);
			k.serial[i].store(f.serial[i], std::memory_order_relaxed);
		}
		k.step.store(step, std::memory_order_relaxed);
		k.instr.store(f.instr, std::memory_order_relaxed);  // (lot2012 rosee3)
		k.instrGen.store(f.instrGen, std::memory_order_relaxed);
		k.frame.store(frame, std::memory_order_relaxed);
		k.seq.store(s + 2);
	}
	/// The follower, every sample: asks for the line of `c` and reads it.
	/// False: nothing fresh (the machine is gone, asleep or gives no line).
	bool read(int c, int64_t frame, NoteFrame& out, int* step = nullptr) {
		if (!valid(c))
			return false;
		LineCell& k = cell[c];
		if (k.wanted.load(std::memory_order_relaxed) != frame)
			k.wanted.store(frame, std::memory_order_relaxed);
		if (!near(frame, k.frame.load(std::memory_order_relaxed), kStale))
			return false;
		for (int tries = 0; tries < 4; tries++) {
			uint32_t s1 = k.seq.load();
			if (s1 & 1u)
				continue;
			NoteFrame f;
			f.channels = k.channels.load(std::memory_order_relaxed);
			f.channels = f.channels < 0 ? 0 : (f.channels > kLinkVoices ? kLinkVoices : f.channels);
			for (int i = 0; i < f.channels; i++) {
				f.pitch[i] = k.pitch[i].load(std::memory_order_relaxed);
				f.gate[i] = k.gate[i].load(std::memory_order_relaxed);
				f.vel[i] = k.vel[i].load(std::memory_order_relaxed);
				f.press[i] = k.press[i].load(std::memory_order_relaxed);
				f.slide[i] = k.slide[i].load(std::memory_order_relaxed);
				f.serial[i] = k.serial[i].load(std::memory_order_relaxed);
			}
			const int st = k.step.load(std::memory_order_relaxed);
			f.instr = k.instr.load(std::memory_order_relaxed);  // (lot2012 rosee3)
			f.instrGen = k.instrGen.load(std::memory_order_relaxed);
			if (k.seq.load() == s1) {
				out = f;
				if (step)
					*step = st;
				return true;
			}
		}
		return false;
	}
	/// The follower says whom it follows (every sample it follows), for the loops.
	void setFollows(int self, int c, int64_t frame) {
		if (!valid(self))
			return;
		cell[self].follows.store(c, std::memory_order_relaxed);
		cell[self].followsAt.store(frame, std::memory_order_relaxed);
	}
	/// True: `self` following `c` would close a loop (c follows ... self).
	bool loops(int self, int c, int64_t frame) const {
		int at = c;
		for (int hop = 0; hop <= kLineCells && valid(at); hop++) {
			if (at == self)
				return true;
			const LineCell& k = cell[at];
			if (!near(frame, k.followsAt.load(std::memory_order_relaxed), kWantFor))
				return false;
			at = k.follows.load(std::memory_order_relaxed);
		}
		return false;
	}
	static LineBus& get();
};

inline LineBus gLineBus;
inline LineBus& LineBus::get() { return gLineBus; }

/// What the follower plays of the line: moved by octaves and semitones, and
/// for a one-voice machine the voice that sounds (the newest note, else the
/// first channel), a chord kept whole for a machine of more voices.
inline NoteFrame followLine(const NoteFrame& in, int octaves, int semis, int voices) {
	NoteFrame f = in;
	const float move = static_cast<float>(octaves) + static_cast<float>(semis) / 12.f;
	if (voices <= 1 && f.channels > 1) {
		int pick = -1;
		for (int i = 0; i < f.channels; i++)
			if (f.gate[i] >= 1.f && (pick < 0 || static_cast<uint16_t>(f.serial[i] - f.serial[pick]) < 0x8000u))
				pick = i;
		pick = pick < 0 ? 0 : pick;
		NoteFrame m;
		m.channels = 1;
		m.pitch[0] = f.pitch[pick];
		m.gate[0] = f.gate[pick];
		m.vel[0] = f.vel[pick];
		m.press[0] = f.press[pick];
		m.slide[0] = f.slide[pick];
		m.serial[0] = f.serial[pick];
		m.instr = f.instr;  // (lot2012 rosee3)
		m.instrGen = f.instrGen;
		f = m;
	}
	else if (f.channels > voices && voices > 0)
		f.channels = voices;
	if (move != 0.f)
		for (int i = 0; i < f.channels; i++)
			f.pitch[i] += move;
	return f;
}

/// (lot1512 sounddesign, suite) FOLLOW's options: only some notes of the line
/// (a condition on the notes counted, as the steps' conditions read) and later
/// (a delay in steps of the clock). Pure, one a follower (made when it follows).
enum FollowCond { FC_ALL, FC_1_2, FC_2_2, FC_1_3, FC_2_3, FC_3_3, FC_1_4, FC_4_4, FC_HALF, kFollowConds };
constexpr const char* kFollowCondNames[kFollowConds] = {"ALL", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "4:4", "50%"};
constexpr int kFollowDelays = 7;
constexpr const char* kFollowDelayNames[kFollowDelays] = {"0", "1/32", "1/16", "1/8", "3/16", "1/4", "1/2"};
constexpr float kFollowDelaySteps[kFollowDelays] = {0.f, 0.5f, 1.f, 2.f, 3.f, 4.f, 8.f};  // in 1/16

inline bool followKeeps(int cond, uint32_t n, uint32_t& rng) {
	switch (cond) {
		case FC_1_2: return n % 2u == 0u;
		case FC_2_2: return n % 2u == 1u;
		case FC_1_3: return n % 3u == 0u;
		case FC_2_3: return n % 3u == 1u;
		case FC_3_3: return n % 3u == 2u;
		case FC_1_4: return n % 4u == 0u;
		case FC_4_4: return n % 4u == 3u;
		case FC_HALF:
			rng = rng * 1664525u + 1013904223u;
			return (rng >> 31) != 0u;
		default: return true;
	}
}

/// (lot1512, suite) The notes of a followed line as starts and ends, for a
/// machine that plays them itself (CHANT, ROSEE): on(channel, volts, vel,
/// slide) when a note starts (a new number, or its gate rising), off(channel)
/// when its gate falls (or the channel is gone).
struct FollowEdges {
	uint16_t serial[kLinkVoices] = {};
	bool gate[kLinkVoices] = {};
	template <class On, class Off>
	void feed(const NoteFrame& f, int voices, On on, Off off) {
		for (int c = 0; c < kLinkVoices && c < voices; c++) {
			const bool g = c < f.channels && f.gate[c] >= 1.f;
			const bool fresh = g && (!gate[c] || (f.serial[c] != 0 && f.serial[c] != serial[c]));
			if (gate[c] && !g)
				off(c);
			if (fresh)
				on(c, f.pitch[c], f.vel[c], f.slide[c] != 0 && gate[c]);
			gate[c] = g;
			serial[c] = c < f.channels ? f.serial[c] : 0;
		}
	}
};

struct FollowShaper {
	static constexpr int kQ = 256;  // changes of the line kept for the delay (a change = a note on or off)
	struct Ev {
		int64_t at = 0;
		NoteFrame f;
	};
	Ev q[kQ];
	int head = 0, count = 0;
	NoteFrame pushed, out;
	bool primed = false;
	uint16_t seenSerial[kLinkVoices] = {};
	bool seenGate[kLinkVoices] = {};
	bool keep[kLinkVoices] = {};
	uint32_t notes[kLinkVoices] = {};
	uint32_t rng = 0x9E3779B9u;

	void reset() {
		head = count = 0;
		primed = false;
		pushed = out = NoteFrame();
		for (int i = 0; i < kLinkVoices; i++) {
			seenSerial[i] = 0;
			seenGate[i] = false;
			keep[i] = true;
			notes[i] = 0;
		}
	}
	/// The line as the follower plays it at `frame`: `cond` (FollowCond) on its
	/// notes, `delay` samples later.
	NoteFrame step(const NoteFrame& in, int64_t frame, int64_t delay, int cond) {
		NoteFrame f = in;
		if (cond != FC_ALL)
			for (int i = 0; i < f.channels && i < kLinkVoices; i++) {
				const bool g = f.gate[i] >= 1.f;
				const bool fresh = g && (!seenGate[i] || (f.serial[i] != 0 && f.serial[i] != seenSerial[i]));
				if (fresh)
					keep[i] = followKeeps(cond, notes[i]++, rng);
				seenGate[i] = g;
				seenSerial[i] = f.serial[i];
				if (!keep[i])
					f.gate[i] = 0.f;
			}
		if (delay <= 0) {
			count = 0;
			return f;
		}
		if (!primed || std::memcmp(&f, &pushed, sizeof(f)) != 0) {
			primed = true;
			pushed = f;
			if (count == kQ) {  // full: the oldest plays now
				out = q[head].f;
				head = (head + 1) % kQ;
				count--;
			}
			Ev& e = q[(head + count) % kQ];
			e.at = frame;
			e.f = f;
			count++;
		}
		while (count > 0 && q[head].at <= frame - delay) {
			out = q[head].f;
			head = (head + 1) % kQ;
			count--;
		}
		return out;
	}
};

}  // namespace core
