#pragma once
// CONFLUENCE and Push Core, with no cable. CONFLUENCE gives: its decks in the headphones, the
// settings of the strip SESSION (every other channel of Core, under the table's hand). Core gives
// back the level of that strip. Nobody writes: Core plays as if this were not here.
//
// The two levels of the headphones are Core's own (core/Cue.hpp): the table's encoders ask for
// them, and follow when Core's page moves them.
#include "../machines/confluence/Mixer.hpp"
#include "Shared.hpp"
#include "SpscQueue.hpp"

namespace core {

/// From a DJ controller (app/host/Dj.cpp) to the table. `what` under 100: confluence::Do.
struct DeckHand {
	enum : uint8_t { FLIP = 100, TOUCH, JOG, PUSHED, LOOP_OF, FX_MIX };  // the setting `n`; a platter held, turned (`v` revolutions); a push held (`v`); a loop of size `n`; `v`
	uint8_t what = 0;
	int8_t deck = 0;
	int16_t n = 0;
	double v = 0.0;
};

struct DeckBus {
	static DeckBus& get() { static DeckBus b; return b; }

	AudioLink cue;  // the decks sent to the headphones, volts; fresh = the table is there
	// the strip SESSION, as confluence::Strip has it
	std::atomic<float> trim{0.f}, low{0.5f}, mid{0.5f}, high{0.5f}, filter{0.f}, fader{1.f}, cross{1.f};
	std::atomic<bool> phones{false}, split{false};
	// the headphones: asked by the table (-1: nothing), then as they are
	std::atomic<float> askLevel{-1.f}, askBlend{-1.f}, level{-1.f}, blend{-1.f};
	std::atomic<float> peak{0.f};  // of the strip, after its fader
	SpscQueue<DeckHand, 512> hands;  // from the thread that reads the MIDI ports; the first table takes them

	void strip(confluence::Strip& s) const {
		constexpr auto R = std::memory_order_relaxed;
		s.trim = trim.load(R), s.low = low.load(R), s.mid = mid.load(R), s.high = high.load(R);
		s.filter = filter.load(R), s.fader = fader.load(R), s.cue = phones.load(R);
	}
};

}  // namespace core
