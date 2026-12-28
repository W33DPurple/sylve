#pragma once
// What the module CONFLUENCE and the application's page share: the table itself, the effects of its
// decks, what the page tells the Push. The page finds it with dynamic_cast<Seat*>(module).
#include "../../core/Insert.hpp"
#include "Confluence.hpp"
#include <array>

namespace confluence {

/// The pieces the Push can choose, best first; made by the window, read by the audio thread.
struct Shelf {
	struct Row { uint64_t id = 0; char line[69] = {}; };
	std::vector<Row> row;
};

struct Seat {
	Table table;
	core::Insert fx[kDecks];
	/// Window's thread: what is on each deck. `want`: to be loaded, at `at` seconds.
	struct Piece { uint64_t id = 0; std::string path; double at = 0.0; bool want = false, wait = false; uint32_t turn = 0; } piece[kDecks];
	std::atomic<int64_t> loadAsk{0};    // from the Push: (id << 3 | deck << 1 | 1), 0 nothing; id 0: the one chosen in the page
	std::atomic<uint32_t> shelfAsk{0};  // the Push opened its list: bring it up to date
	std::atomic<uint32_t> stemAsk{0};   // from the Push: the pieces of these decks (a bit each) to be taken apart
	std::atomic<uint32_t> stemState{0}; // from the window, a byte a deck: 0 the piece is whole, 1 it waits, 2 it is on the bench, 3 its parts are read; +4: there is no model; +8: it is coming
	/// From the window: a setting of an effect (core::insertSet: -3 the effect, -2 its mix, 0..7).
	struct FxAsk { int8_t deck = 0, slot = 0; float v = 0.f; };
	SpscQueue<FxAsk, 128> fxAsks;

	virtual ~Seat() { delete shelf_.exchange(nullptr); delete old_; }
	virtual int64_t seatId() const = 0;

	void setTitle(int d, const std::string& s) {  // window's thread
		const int k = 1 - titleAt_[d].load(std::memory_order_relaxed);
		std::snprintf(title_[d][k], sizeof(title_[d][k]), "%s", s.c_str());
		titleAt_[d].store(k, std::memory_order_release);
	}
	const char* title(int d) const { return title_[d][titleAt_[d].load(std::memory_order_acquire)]; }
	/// Window's thread, no more than once a second: the one before the last is freed then.
	void setShelf(std::unique_ptr<Shelf> s) { delete old_; old_ = shelf_.exchange(s.release(), std::memory_order_acq_rel); }
	const Shelf* shelf() const { return shelf_.load(std::memory_order_acquire); }
	/// From the window, for a deck.
	void ask(Do what, int d, double v = 0.0, int n = 0) { table.fromWindow.push({what, int8_t(d), int16_t(n), v}); }

private:
	char title_[kDecks][2][64] = {};
	std::atomic<int> titleAt_[kDecks] = {};
	std::atomic<Shelf*> shelf_{nullptr};
	Shelf* old_ = nullptr;
};

}  // namespace confluence
