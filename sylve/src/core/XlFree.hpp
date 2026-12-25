#pragma once
// (lot 0612, xlultime) The LAUNCH CONTROL XL's FREE controls: a control of the
// XL given to any control of any PushRack machine (LEARN: side Mute, a control
// of the XL, then the Push's encoder of that control; core/XlModes.hpp), and
// the controls of ORAGE FX. Pure C++17, no Rack header (tests/test_launch_xl.cpp).
//
// As everywhere in Core: Core never calls into a machine. One cell a control
// of the XL (48): Core writes where the cell goes (module, target, kind)
// behind a sequence (odd while it writes), then a value and a count; the
// machine the cell goes to, in its own process(), writes its control, then
// publishes where it is (every 32 samples, and right after a write), for the
// XL's pickup. A cell gets its address only when its control of the XL moves,
// and its first move only waits for where the control is (the pickup): no
// jump, ever. Nothing allocates, nothing locks.
#include <atomic>
#include <cstdint>

namespace xlfree {

constexpr int kCells = 48;  // the XL's 24 knobs, 8 faders, 16 buttons
/// How a cell writes (the values of core::MK_AUTO / core::MK_PARAM).
enum Kind : uint8_t {
	K_AUTO = 0,   // the machine's autoWrite(target): what the Push's encoders turn
	K_PARAM = 1,  // its setParamNorm(target): a Rack param of the module
};
constexpr int kPublishEvery = 32;

struct Cell {
	std::atomic<uint32_t> addr{0};  // odd while Core writes the address
	std::atomic<int64_t> module{-1};
	std::atomic<int32_t> target{-1};
	std::atomic<uint8_t> kind{K_AUTO};
	std::atomic<float> ask{0.f};       // Core's value (0..1)
	std::atomic<uint32_t> askSeq{0};   // bumped by Core with each value
	std::atomic<float> now{-1.f};      // the machine: where its control is
	std::atomic<uint32_t> nowAddr{1};  // the address `now` is of (1 = none yet: addresses are even)
	std::atomic<float> took{-1.f};     // where it was right after the last value taken
	std::atomic<uint32_t> doneSeq{0};  // the last count taken
};

struct Bus {
	Cell cell[kCells];
	std::atomic<uint32_t> generation{0};

	/// Core: cell `c` goes to (`module`, `target`, `kind`); returns its address
	/// (even). The value is not written: the machine waits for a count.
	uint32_t address(int c, int64_t module, int target, int kind) {
		if (c < 0 || c >= kCells)
			return 0;
		Cell& x = cell[c];
		uint32_t a = x.addr.load(std::memory_order_relaxed);
		x.addr.store(a + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		x.module.store(module, std::memory_order_relaxed);
		x.target.store(target, std::memory_order_relaxed);
		x.kind.store(static_cast<uint8_t>(kind), std::memory_order_relaxed);
		x.addr.store(a + 2, std::memory_order_release);
		generation.fetch_add(1, std::memory_order_release);
		return a + 2;
	}
	/// Core: where the control of cell `c` is, if its machine has said it
	/// for the address `a` (false: not yet).
	bool now(int c, uint32_t a, float& v) const {
		if (c < 0 || c >= kCells)
			return false;
		const Cell& x = cell[c];
		if (x.nowAddr.load(std::memory_order_acquire) != a)
			return false;
		v = x.now.load(std::memory_order_relaxed);
		return v >= 0.f;
	}
	/// Core: value `v` for cell `c` (taken at the machine's next sample).
	void send(int c, float v) {
		if (c < 0 || c >= kCells)
			return;
		Cell& x = cell[c];
		x.ask.store(v, std::memory_order_relaxed);
		x.askSeq.store(x.askSeq.load(std::memory_order_relaxed) + 1, std::memory_order_release);
	}
};

/// The one of the plugin (only the primary Push Core writes it).
inline Bus& bus() {
	static Bus b;
	return b;
}

/// The machine's side: the cells that go to it.
struct Owner {
	uint32_t gen = 0xFFFFFFFFu;
	int n = 0;
	int publish = 0;
	uint8_t cells[kCells] = {};
	uint32_t addr[kCells] = {};
	int32_t target[kCells] = {};
	uint8_t kind[kCells] = {};
	uint32_t done[kCells] = {};
};

/// Audio thread of machine `self`, every sample: `write(kind, target, v)`
/// a value Core sent, `read(kind, target)` where the control is (0..1).
/// Nothing goes to it: one atomic load.
template <typename W, typename R>
void step(int64_t self, Bus& bus, Owner& o, W&& write, R&& read) {
	const uint32_t g = bus.generation.load(std::memory_order_acquire);
	if (g != o.gen) {
		bool clean = true;
		o.n = 0;
		for (int c = 0; c < kCells; c++) {
			Cell& x = bus.cell[c];
			const uint32_t a = x.addr.load(std::memory_order_acquire);
			if (a & 1u) {
				clean = false;
				continue;
			}
			const int64_t m = x.module.load(std::memory_order_relaxed);
			const int32_t t = x.target.load(std::memory_order_relaxed);
			const uint8_t k = x.kind.load(std::memory_order_relaxed);
			std::atomic_thread_fence(std::memory_order_acquire);
			if (x.addr.load(std::memory_order_relaxed) != a) {
				clean = false;
				continue;
			}
			if (m != self || t < 0)
				continue;
			if (o.addr[c] != a) {  // a new address: what was asked before is not this control's
				o.addr[c] = a;
				o.done[c] = x.askSeq.load(std::memory_order_acquire);
			}
			o.cells[o.n++] = static_cast<uint8_t>(c);
			o.target[c] = t;
			o.kind[c] = k;
		}
		if (clean)
			o.gen = g;
		o.publish = kPublishEvery;  // where they are, at once
	}
	if (o.n == 0)
		return;
	for (int i = 0; i < o.n; i++) {
		const int c = o.cells[i];
		Cell& x = bus.cell[c];
		const uint32_t s = x.askSeq.load(std::memory_order_acquire);
		if (s == o.done[c])
			continue;
		if (x.addr.load(std::memory_order_relaxed) != o.addr[c])
			continue;  // moved elsewhere: the next sample looks again
		write(o.kind[c], o.target[c], x.ask.load(std::memory_order_relaxed));
		o.done[c] = s;
		x.took.store(read(o.kind[c], o.target[c]), std::memory_order_relaxed);
		x.doneSeq.store(s, std::memory_order_release);
	}
	if (++o.publish < kPublishEvery)
		return;
	o.publish = 0;
	for (int i = 0; i < o.n; i++) {
		const int c = o.cells[i];
		Cell& x = bus.cell[c];
		x.now.store(read(o.kind[c], o.target[c]), std::memory_order_relaxed);
		x.nowAddr.store(o.addr[c], std::memory_order_release);
	}
}

}  // namespace xlfree
