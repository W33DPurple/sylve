#pragma once
// (souris) The whole pattern copied, pasted, doubled, cleared with the mouse: the same lines, the same
// words, on every machine with steps, behind the button PATTERN of its grid and in the menu of a scene
// (core/PatternMenu.hpp draws them):
//   Copy pattern
//   Paste pattern                                      16 steps
//   Double pattern (same notes, twice as long)
//   Clear pattern                                      the sound stays
// The clipboard of core/StepClip.hpp carries notes from a machine to another one; this one stays between
// the scenes of a machine (and two machines of a kind) and loses nothing: each step whole (velocity,
// probability, locks...) and the length. Never the sound, nor the chain of the scene.
// The menu asks (Instrument::askPattern); the machine does it on its audio thread (Instrument::patternDo),
// one entry of its Undo. Pure C++17, nothing allocated.
#include <atomic>
#include <cstdint>

namespace core {

enum PatternOp : uint8_t { PT_NONE, PT_COPY, PT_PASTE, PT_DOUBLE, PT_CLEAR };
/// What a machine can (Instrument::patternCan).
enum PatternCan : uint8_t { PC_NONE = 0, PC_PATTERN = 1, PC_TRACK = 2 };
/// What patternDo() answers.
enum PatternDid : uint8_t { PD_NO, PD_YES, PD_EDITED };  // PD_EDITED: done, on the pattern the steps are edited of

struct PatternAsk {
	uint8_t op = PT_NONE;
	int scene = -1;  // -1 = the one edited (the grid of steps)
	int track = -1;  // one track of it alone, -1 = all of it
	uint32_t pack() const { return static_cast<uint32_t>(op) | static_cast<uint32_t>(scene + 1) << 8 | static_cast<uint32_t>(track + 1) << 16; }
	static PatternAsk of(uint32_t w) {
		PatternAsk a;
		a.op = static_cast<uint8_t>(w & 0xFF);
		a.scene = static_cast<int>((w >> 8) & 0xFF) - 1;
		a.track = static_cast<int>((w >> 16) & 0xFF) - 1;
		return a;
	}
};

/// What was copied of one kind of machine (`P`: plain data), one for the application. A try-lock, as
/// StepBoard: held a moment, on the audio thread of a machine; the menu reads `length` only.
template <class P>
struct PatternBoard {
	std::atomic<bool> busy{false};
	std::atomic<int> length{0};  // steps, 0 = nothing copied
	P p{};
	/// `write(P&)`. False: busy.
	template <class F>
	bool put(int steps, F write) {
		if (busy.exchange(true, std::memory_order_acquire))
			return false;
		write(p);
		length.store(steps, std::memory_order_relaxed);
		busy.store(false, std::memory_order_release);
		return true;
	}
	/// `read(const P&)`. False: nothing copied, or busy.
	template <class F>
	bool take(F read) {
		if (length.load(std::memory_order_relaxed) <= 0 || busy.exchange(true, std::memory_order_acquire))
			return false;
		read(static_cast<const P&>(p));
		busy.store(false, std::memory_order_release);
		return true;
	}
	int steps() const { return length.load(std::memory_order_relaxed); }
};
template <class P>
inline PatternBoard<P>& patternBoard() {
	static PatternBoard<P> board;
	return board;
}

constexpr const char* kPatternEmpty = "nothing copied yet";

}  // namespace core
