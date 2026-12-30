#pragma once
// (app, souris) What the application's window reads of a machine and asks of it, whatever the machine:
//   its steps (the grid of the page NOTES), its sounds (the arrows beside its name), its tracks.
// The window sets bits of `want`; process() takes them (one plain load a sample when there is none),
// answers in the fields below under the try-lock, one at a time, nobody waits. An edit is the clip of
// the steps with what was changed of each (ClipStep::from, touch): one entry of the machine's Undo.
#include "StepClip.hpp"
#include "SpscQueue.hpp"

#include <atomic>
#include <cstdint>

namespace core {

struct AppLink {
	enum Want : uint32_t {
		W_STEPS = 1,   // the steps edited, the key, the step that plays
		W_SOUND = 2,   // the sound that plays: its place and its name
		W_LIST = 4,    // kList sounds of the list, from `listFrom`
		W_EDIT = 8,    // `edit` into the steps
		W_GO = 16,     // `go` sounds further (skipping the holes), or the sound `goTo`
		W_TRACK = 32,  // the track `trackTo` chosen
		W_PASTE = 64,  // `edit` in the place of the steps: a whole sequence, moved into the machine's range
		W_BEAT = 128,  // `beat` in the place of its kick, snare, closed and open hats, one entry of its Undo
		W_HUSH = 256,  // PANIC of this machine alone (Instrument::onHush)
		W_LATCH = 512, // its LATCH off
		W_SEQON = 2048,// its steps play again (Instrument::appSeqOn)
		W_SEQOFF = 4096,// they rest, the clock goes on (Instrument::appSeqRest)
		W_AGAIN = 8192, W_AGAIN_ONE = 16384,
		W_SCENE = 1024, // scene commands waiting
	};
	std::atomic<uint32_t> want{0};
	std::atomic<int> go{0}, goTo{-1}, trackTo{0}, listFrom{0};
	struct SceneCommand { int from, to; bool go, now; };
	SpscQueue<SceneCommand, 256> scenes;
	void askScene(int from, int to, bool play, bool now = false) {
		if (scenes.push({from, to, play, now})) ask(W_SCENE);
	}
	std::atomic<int64_t> landsAt{-1};  // the tick of Core where the scene that waits comes in, -1: none waits
	std::atomic<bool> seqOff{false};  // its steps do not play with the clock: SEQ off, or stopped (Instrument::appSeqOff)
	void ask(uint32_t w) { want.fetch_or(w, std::memory_order_release); }

	std::atomic<bool> busy{false};
	bool lock() { return !busy.exchange(true, std::memory_order_acquire); }
	void unlock() { busy.store(false, std::memory_order_release); }

	// Under the lock.
	StepClip steps, edit, beat[4];
	/// W_PASTE, W_BEAT: the window gives them a number with what it puts in `edit` or `beat`, the machine
	/// answers with the same. A number taken back (made equal to took.serial) is not played.
	uint32_t pasteAsk = 0;
	bool pasteBeat = false;
	struct Took {
		uint32_t serial = 0;
		bool done = false;
		int length = 0;     // the steps it kept: less than there were, when it has no room for more
		char why[40] = {};  // not done
	} took;
	uint32_t stepsSerial = 0, soundSerial = 0, listSerial = 0;  // one more each answer
	bool has = false;       // it has steps to show now
	char why[40] = {};      // else, why
	StepTarget target;
	int playing = -1;       // the step heard, -1 = stopped
	int root = 0;           // 0..11
	uint16_t scale = 0xFFF; // the notes of the mood, from C
	uint16_t chord = 0;     // the notes of the chord that sounds, from C; 0 = none known
	/// The chords of the mood, to write with one click: row 0 triad, 1 wide, 2 seventh, 3 ninth, on the
	/// note `pc` (0 = C): `n` notes, in semitones over the lowest. n = 0: not a note of the mood, or no
	/// chord on this machine.
	struct Pile {
		uint8_t n = 0;
		int8_t up[ClipStep::kNotes] = {};
	};
	static constexpr int kPiles = 4;
	Pile pile[kPiles][12];
	int tracks = 1, track = 0;
	char trackName[20] = {};
	bool latch = false;     // LATCH (HOLD, FREEZE) is on: what is played stays; answered with W_SOUND
	int count = 0, current = -1;
	char what[12] = {};     // "SOUND", "KIT"...
	char name[40] = {};     // "A3 DEEP ACID"
	static constexpr int kList = 32;
	struct Item {
		char id[10], name[24];
		bool hole;
	};
	Item list[kList] = {};
	int listAt = 0, listN = 0;
	char page[24] = {};     // what the first eight of the list have in common
};

}  // namespace core
