#pragma once
// State shared between Push Core and the instruments, and the registry that
// lets them find each other without being adjacent in the rack.
//
// Threading: Rack may run process() of different modules on different
// engine threads in the same frame, so Core never calls into an instrument
// directly. Core writes Transport (atomics) and pushes PushEvents into the
// instrument's queue; the instrument reads both from its own process().
// The registry is a fixed table of atomic pointers: Module constructors and
// destructors (UI thread, no engine lock) add and remove entries while
// Core's process() iterates it, without any reallocation or lock.
#include "../push/Push1.hpp"
#include "Quantum.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>   // (2026-11-13) rackGenText
#include <cstring>
#include <vector>

struct Instrument;

namespace core {

constexpr int kPPQN = 24;             // ticks per quarter note
/// (lot2012 mesure) The old name, kept for tests/ and tools/ only: nothing in
/// src/ uses it. The bar line follows the rack's meter (core/Meter.hpp
/// core::meter); a whole note as a length is core::kTicksPerWhole.
constexpr int kTicksPerBar = 4 * kPPQN;
namespace meter {
inline bool isBarLine(int64_t t);  // core/Meter.hpp (included at the end of this file)
}
constexpr int kSlots = 16;            // instrument slots (2 pages of 8)
constexpr int kSlotPage = 8;          // slots per upper-row page (Shift = page 2)
/// A scene button of a machine held this long stores the scene there (never
/// over another filled one: SceneHold.hpp): the same hand on every machine
/// (FORET, RACINE, CANOPEE, CHANT, ROSEE, BRUME, ORAGE...).
constexpr float kSceneStoreSeconds = 0.5f;

/// Clock, mood and energy published by Core, read by everyone.
struct Transport {
	qt::Timed<bool> running{false};
	qt::Timed<int64_t> tick{0};        // 24 ppqn, only advances while running
	qt::Timed<int64_t> sceneEnd{-1};   // (corrjeu) the tick where the chain of the rack goes to another scene, -1 none (LAST)
	qt::Timed<int64_t> resetCount{0};  // incremented on Reset
	qt::Timed<float> bpm{120.f};
	qt::Timed<float> swing{0.f};       // 0..1 (0 = straight)
	qt::Timed<int> root{0};            // 0 = C
	qt::Timed<int> mood{0};            // index into theory::mood()
	std::atomic<bool> metronome{false};

	// Requests from the machines' own front panels (a RUN/STOP button, a TEMPO
	// or SHUFFLE knob drawn on a module). Like the pattern requests: any module
	// writes, Core takes them in its own process(). No Core in the rack: nothing
	// happens.
	std::atomic<uint32_t> runAsk{0};    // generation << 1 | run
	std::atomic<float> bpmAsk{0.f};     // > 0: the tempo asked for
	std::atomic<float> swingAsk{-1.f};  // >= 0: the swing asked for
	std::atomic<float> bpmGlideAsk{0.f};  // (lot 0812C live) > 0: that tempo over Core's SONG RAMP (SENTIER's next song)
	/// True while a Push Core owns this transport. Without one nobody takes the
	/// requests above, and a machine's own TEMPO / SHUFFLE / RUN controls stay
	/// where the hand leaves them instead of following values nobody sets.
	std::atomic<bool> owned{false};
	/// (2026-11-05, live) CONCERT MODE of Push Core (its menu, saved with it):
	/// Play / Stop stop the music only held half a second or with Shift, and a
	/// double touch of an encoder no longer resets it while the clock runs
	/// (core/PlayWrite.hpp). On unless Core's menu turns it off.
	std::atomic<bool> concert{true};
	/// (lot 0812F finitions) PANIC of Core: one more at each. Every machine
	/// that sees it change empties what would ring for ever (Instrument::onPanic).
	qt::Timed<uint32_t> panicCount{0};
	/// (lot36) PANIC of the application's window, the clock and the sequences playing on. `hushAsk`:
	/// one more asked, any thread. `hushCount`: one more once Core is silent, every machine then
	/// lets go of all it holds and cuts its tails (Instrument::onHush).
	std::atomic<uint32_t> hushAsk{0};
	qt::Timed<uint32_t> hushCount{0};

	void askRun(bool run) {
		uint32_t r = runAsk.load(std::memory_order_relaxed);
		runAsk.store((((r >> 1) + 1) << 1) | (run ? 1u : 0u), std::memory_order_release);
	}
	void askBpm(float bpm) { bpmAsk.store(bpm, std::memory_order_release); }
	void askSwing(float swing) { swingAsk.store(swing, std::memory_order_release); }
	void askBpmGlide(float bpm) { bpmGlideAsk.store(bpm, std::memory_order_release); }  // (lot 0812C live)

	/// (2026-11-12, final) FINE SWING of Core (on for a new Core, off for a
	/// patch saved before): the off-beat sixteenths late by swing x 3 ticks,
	/// a fraction of a tick included, instead of whole ticks only. Core does
	/// it by publishing `tick` late by that fraction inside the off-beat
	/// sixteenths (swungTick() below): a machine that plays its steps with
	/// machine::stepStarts(tick, swing, ...) gets the fine swing unchanged.
	qt::Timed<bool> fineSwing{false};
	/// How late the off-beat sixteenths are, in ticks (0..3, fraction included):
	/// for a machine that counts samples to its next step by itself.
	qt::Timed<float> swingLate{0.f};
	/// (corr genres, E14 / T34) SWING IN EIGHTHS (Shift + SWING of Core; off for
	/// a new Core and a patch of before): the swing moves the "and" of each beat
	/// (the third sixteenth) by swing x 4 ticks, a triplet eighth at 100 %, and
	/// the fourth by swing x 2 (machine::swingTicks). Off: the off-beat
	/// sixteenths by swing x 3 ticks, as always.
	qt::Timed<bool> swing8{false};
	/// (lot2012 rack) Core's straight position in ticks, the fraction kept
	/// (no swing): a machine with a GROOVE of its own (core/Groove.hpp) makes
	/// its clock from it.
	qt::Timed<double> beatTicks{0.0};
	/// (lot2012 mesure) The rack's meter, its origin and bar number, packed
	/// (core/Meter.hpp meter::State; 0 = 4/4 from tick 0). Core writes it.
	qt::Timed<uint64_t> meter{0};
};

/// (2026-11-12, final) How late the off-beat sixteenth is, in ticks of 24 ppqn,
/// for the swing knob 0..1: whole ticks only as before (50, 58, 67, 75 %), or
/// with FINE SWING the exact value, 50 % + swing x 25 % (1 % per 0.04 of the
/// knob). The whole part is what machine::stepStarts() computes, in the same
/// float arithmetic.
inline float swingDelayTicks(float swing, bool fine) {
	swing = swing < 0.f ? 0.f : (swing > 1.f ? 1.f : swing);
	float d = swing * static_cast<float>(kPPQN / 8);
	return fine ? d : static_cast<float>(static_cast<int>(d));
}

/// (2026-11-12, final) The tick Core publishes at `beatTicks` (the straight
/// position in ticks, fraction included). Without FINE SWING: the straight
/// tick, as always. With it: inside an off-beat sixteenth, late by the
/// fraction of the swing's delay, so that a machine that waits for its whole
/// ticks of delay (machine::stepStarts) starts the step at the exact place.
/// It never goes back; the on-beat ones are on time (with a fraction near a
/// whole tick, the last tick of an off-beat sixteenth may come in the same
/// sample as the next one: Instrument plays every tick in between).
/// (corr genres, E14) `eighths`: the same with the swing in eighths (the
/// third sixteenth of a beat late by swing x 4 ticks, the fourth by swing x 2).
inline int64_t swungTick(double beatTicks, float swing, bool fine, bool eighths = false) {
	if (beatTicks < 0.0)
		return static_cast<int64_t>(beatTicks);
	int64_t straight = static_cast<int64_t>(beatTicks);
	if (!fine)
		return straight;
	if (eighths) {
		constexpr int kStep8 = kPPQN / 4;
		const float sw = swing < 0.f ? 0.f : (swing > 1.f ? 1.f : swing);
		const int64_t q = (straight % (4 * kStep8)) / kStep8;  // which sixteenth of the beat
		const float d = q == 2 ? sw * 4.f : (q == 3 ? sw * 2.f : 0.f);
		const float frac8 = d - static_cast<float>(static_cast<int>(d));
		if (frac8 <= 0.f)
			return straight;
		int64_t late8 = static_cast<int64_t>(beatTicks - static_cast<double>(frac8));
		return late8 < straight - 1 ? straight - 1 : late8;
	}
	float d = swingDelayTicks(swing, true);
	float frac = d - static_cast<float>(static_cast<int>(d));
	if (frac <= 0.f)
		return straight;
	constexpr int kStep = kPPQN / 4;
	int64_t inPair = straight % (2 * kStep);
	if (inPair < kStep)
		return straight;  // on-beat sixteenth: on time
	int64_t late = static_cast<int64_t>(beatTicks - static_cast<double>(frac));
	return late < straight - 1 ? straight - 1 : late;
}

/// What an instrument draws for the Push. Fully redrawn by the instrument
/// at ~60 Hz, then published (double buffer); Core copies the front buffer
/// into its PushSurface, which only sends what changed to the hardware.
struct Canvas {
	push::PadState pads[push::kPadCount];
	push::TriState lower[push::kRowButtons];
	push::TriState scene[push::kSceneButtons];
	push::Led buttons[128];  // only the forwardable buttons are used
	char lines[3][push::kDisplayWidth];
	/// Line 4 of the display, when the instrument claims it (the unified
	/// charter: what the row above the pads does, the tabs of Device); Push Core
	/// keeps its line of instrument names there otherwise.
	char bottom[push::kDisplayWidth];
	bool bottomSet = false;
	/// The instrument takes the arrows Left / Right for this frame (2026-11-04:
	/// the pages of the steps in Clip, core/StepGrammar.hpp pageArrows): Push
	/// Core then forwards them and shows their LEDs from `buttons`.
	bool arrows = false;

	Canvas() { clear(); }
	void clear();
	void setPad(int row, int col, push::PushColor color,
	            push::PadAnim anim = push::PadAnim::Steady, push::PushColor color2 = push::PushColor::Off);
	void setLower(int index, push::ButtonColor color, push::Led led = push::Led::Full);
	void setScene(int index, push::ButtonColor color, push::Led led = push::Led::Full);
	void setButton(push::Button b, push::Led led);
	void setLine(int line, const char* text);
	void setColumn(int line, int col, const char* text);
	/// (corr2 fusion) The same without the buses' words (contract 5): a setting that is
	/// itself called REVERB / ECHO / GRAINS (an insert's, Core's FX page), not a send.
	void setColumnAsIs(int line, int col, const char* text);
	void setBlock(int line, int block, const char* text);
	/// Line 4 (claims it for this frame).
	void setBottom(const char* text);
	void setBottomColumn(int col, const char* text);
};

/// Pattern scenes. An instrument that holds several patterns (a slot, a
/// variation, a snapshot...) publishes here which one plays, which one waits
/// and which ones hold something; anyone (the Session page, a pad of the
/// instrument itself) asks for a pattern through `request`. No call between
/// modules: the owner reads the request in its own process() and changes
/// pattern on its own boundary (its next bar, the end of its pass).
///
/// A request may also say "on the bar" (a whole-rack scene with EVERYBODY ON
/// THE BAR): the owner then holds it until the next bar line and takes the
/// pattern there, from its first step, whatever its own boundary is (see
/// Launcher below). And it may say "stop", for the owners that can be silent
/// (a note loop, the sequence of the SH-101, a progression of Chords, FORET,
/// CANOPEE, ROSEE, BRUME). A stop may say "on the bar" too (2026-11-02): it
/// then waits for the bar line, as a pattern does.
struct PatternLink {
	// (patterns32, 2026-11-22) up to 32 patterns: the nine machines keep one per
	// rack scene (A1-D8, core/ScenePages.hpp); every other instrument still
	// publishes its eight (kLegacy). `used` holds a bit for each of the 32.
	static constexpr int kMax = 32;
	static constexpr int kLegacy = 8;
	static constexpr uint32_t kOnBar = 0x80;  // in the low byte of a request
	static constexpr uint32_t kNow = 0x40;   // force launch, bypass the instrument's own quantization
	static constexpr uint32_t kStop = 0x7F;   // the pattern number that means "stop"
	static constexpr uint32_t kCancel = 0x7E; // "forget what waits for the bar" (2026-11-02)
	qt::Timed<int> count{0};       // patterns the instrument has (0 = none)
	qt::Timed<int> current{-1};    // the one playing
	qt::Timed<int> queued{-1};     // the one waiting for the boundary, -1 = none
	qt::Timed<uint32_t> used{0};   // bit n: pattern n holds something
	qt::Timed<uint32_t> request{0};  // generation << 8 | flags and pattern
	/// A press on the pattern that plays stops it (the owner takes kStop).
	qt::Timed<bool> stoppable{false};
	/// The instrument plays nothing (2026-11-02). By default: no pattern plays.
	/// A machine that can play with no pattern called (BRUME loaded from
	/// Browse, CANOPEE before its first scene) says it itself.
	qt::Timed<bool> silent{true};

	/// What was asked for.
	struct Ask {
		int pattern = -1;  // -1 = nothing
		bool onBar = false;
		bool stop = false;
		bool cancel = false;  // what waits for the bar is forgotten
		bool now = false;
		explicit operator bool() const { return pattern >= 0 || stop || cancel; }
	};

	/// Any thread: ask the instrument to go to `pattern`.
	void ask(int pattern, bool onBar = false, bool now = false) {
		uint32_t r = request.load(std::memory_order_relaxed);
		request.store((((r >> 8) + 1) << 8) | static_cast<uint32_t>(pattern & 0x7F) | (onBar ? kOnBar : 0u) | (now ? kNow : 0u),
		              std::memory_order_release);
	}
	/// Any thread: ask the instrument to stop what it plays (`onBar`: on the
	/// next bar line, EVERYBODY ON THE BAR; else at once, as before).
	void askStop(bool onBar = false) { ask(static_cast<int>(kStop), onBar); }
	/// Any thread: what waits for the bar is not to land (the instrument goes on).
	void askCancel() { ask(static_cast<int>(kCancel)); }
	/// Owner: what was asked for since the last call.
	Ask takeAsk() {
		Ask a;
		uint32_t r = request.load(std::memory_order_acquire);
		if (r == seen_)
			return a;
		seen_ = r;
		uint32_t p = r & 0x7Fu;
		a.stop = p == kStop;
		a.cancel = p == kCancel;
		a.now = p >= kNow && p < kNow + kMax;
		a.pattern = a.stop || a.cancel ? -1 : static_cast<int>(a.now ? p - kNow : p);
		a.onBar = (r & kOnBar) != 0 && !a.cancel;
		return a;
	}
	/// Owner: the pattern asked for since the last call, or -1.
	int take() { return takeAsk().pattern; }
	/// (2026-11-05, live) Select + a rack scene on the Session page: pattern
	/// `n` back to what was stored there by hand (Instrument::reloadStoredScene,
	/// called by the owner in its own process(), before the asks above).
	qt::Timed<uint32_t> reload{0};  // generation << 8 | pattern
	void askReload(int n) {
		if (n < 0 || n >= kMax)
			return;
		uint32_t r = reload.load(std::memory_order_relaxed);
		reload.store((((r >> 8) + 1) << 8) | static_cast<uint32_t>(n), std::memory_order_release);
	}
	/// Owner: the pattern to reload since the last call, or -1.
	int takeReload() {
		uint32_t r = reload.load(std::memory_order_acquire);
		if (r == reloadSeen_)
			return -1;
		reloadSeen_ = r;
		return static_cast<int>(r & 0xFFu);
	}
	/// (lot 0812) Duplicate + a rack scene on the Session page: the machine
	/// copies what it plays into its pattern `n` (its own Duplicate + scene
	/// button, Instrument::rackCopyScene, called by the owner in its own
	/// process(), before the asks). `copies`: the owner can (it says so).
	std::atomic<bool> copies{false};
	/// (lot 0812F finitions) Duplicate + a rack scene + another on Session: the
	/// machine copies its pattern `from` (what the first scene asks of it) into
	/// its pattern `to` (Instrument::rackCopySceneFrom). `copiesFrom`: it can.
	std::atomic<bool> copiesFrom{false};
	/// (corrjeu) THE COPIES ASKED, IN ORDER. One place for the last copy lost the others:
	/// SENTIER's GEN derives three scenes at once, one was copied and the song played empty
	/// sections. A ring now: one writer (Push Core's audio thread), one reader (the owner's
	/// process()), nothing allocated, nobody waits. Full: the ask is refused (false) and
	/// the caller says so. A copy may start from a scene an ask before it fills (holds()).
	struct Copy {
		enum Op : uint8_t { PLAYING, FROM, CLEAR } op = PLAYING;  // what plays into `to`, `from` into `to`, `to` emptied
		int from = -1, to = -1;
	};
	static constexpr uint32_t kCopyRing = 32;
	std::atomic<uint32_t> copyOps[kCopyRing] = {};
	qt::Timed<uint32_t> copyHead{0};
	std::atomic<uint32_t> copyTail{0};  // asked, done
	bool askCopy(int n) { return n >= 0 && n < kMax && pushCopy(Copy::PLAYING, 0, n); }
	bool askCopyFrom(int from, int to) {
		return from >= 0 && from < kMax && to >= 0 && to < kMax && from != to && pushCopy(Copy::FROM, from, to);
	}
	/// Pattern `n` emptied (SENTIER's Undo of a GEN that filled it), one entry of the owner's Undo.
	bool askClear(int n) { return n >= 0 && n < kMax && pushCopy(Copy::CLEAR, 0, n); }
	/// Writer: pattern `n` holds something, or will once the copies asked are done.
	bool holds(int n) const {
		const uint32_t tail = copyTail.load(std::memory_order_acquire), head = copyHead.load(std::memory_order_relaxed);
		bool h = n >= 0 && n < kMax && ((used.load(std::memory_order_relaxed) >> n) & 1u);
		for (uint32_t k = tail; k != head; k++) {
			const Copy c = unpackCopy(copyOps[k % kCopyRing].load(std::memory_order_relaxed));
			if (c.to == n)
				h = c.op != Copy::CLEAR;
		}
		return h;
	}
	/// Owner: copies wait (a plain load, at every sample).
	bool copyPending() const { return copyHead.load(std::memory_order_acquire) != copyTail.load(std::memory_order_relaxed); }
	/// Owner: the oldest copy asked (false: none); copyDone() once it is made: its pattern
	/// is in `used` before the writer sees it gone from the ring.
	bool nextCopy(Copy& c) const {
		if (!copyPending())
			return false;
		c = unpackCopy(copyOps[copyTail.load(std::memory_order_relaxed) % kCopyRing].load(std::memory_order_relaxed));
		return true;
	}
	void copyDone(const Copy& c, bool done = true) {
		const uint32_t bit = 1u << (c.to & 31);
		if (done && c.op == Copy::CLEAR)
			used.store(used.load(std::memory_order_relaxed) & ~bit, std::memory_order_relaxed);
		else if (done)
			used.store(used.load(std::memory_order_relaxed) | bit, std::memory_order_relaxed);
		copyTail.store(copyTail.load(std::memory_order_relaxed) + 1, std::memory_order_release);
	}
	/// Owner: what the others see. `quiet`: it plays nothing (-1 = no pattern plays).
	void publish(int n, int now, int next, uint32_t usedMask, bool canStop = false, int quiet = -1) {
		count.store(n < kMax ? n : kMax, std::memory_order_relaxed);
		current.store(now, std::memory_order_relaxed);
		queued.store(next, std::memory_order_relaxed);
		used.store(usedMask, std::memory_order_relaxed);
		stoppable.store(canStop, std::memory_order_relaxed);
		silent.store(quiet < 0 ? now < 0 : quiet != 0, std::memory_order_relaxed);
	}

private:
	static Copy unpackCopy(uint32_t v) {
		Copy c;
		c.op = static_cast<Copy::Op>(v >> 24);
		c.from = static_cast<int>((v >> 8) & 0xFFu);
		c.to = static_cast<int>(v & 0xFFu);
		return c;
	}
	bool pushCopy(Copy::Op op, int from, int to) {
		const uint32_t head = copyHead.load(std::memory_order_relaxed);
		if (head - copyTail.load(std::memory_order_acquire) >= kCopyRing)
			return false;
		copyOps[head % kCopyRing].store(static_cast<uint32_t>(op) << 24 | static_cast<uint32_t>(from) << 8 | static_cast<uint32_t>(to),
		                                std::memory_order_relaxed);
		copyHead.store(head + 1, std::memory_order_release);
		return true;
	}
	uint32_t seen_ = 0;
	uint32_t reloadSeen_ = 0;
};

/// What an owner does with the requests of its PatternLink (the Instrument
/// base class holds one per link; tests/test_session.cpp drives the machines
/// through it). A request "on the bar" waits here for the bar line; the others
/// go to the instrument at once, which applies its own rule.
struct Launcher {
	enum What : uint8_t {
		Nothing,
		Select,  // the instrument's own rule (its pattern button)
		Launch,  // now, from the first step
		Stop,
	};
	struct Act {
		What what = Nothing;
		int pattern = -1;
	};
	int held = -1;  // asked for the next bar
	bool heldStop = false;  // a stop asked for the next bar (2026-11-02)

	/// A request just taken from the link. `count`: the patterns the owner has.
	Act onAsk(const PatternLink::Ask& a, int count, bool running) {
		Act act;
		if (a.cancel) {
			held = -1;
			heldStop = false;
			return act;
		}
		if (a.stop) {
			held = -1;
			// On the bar (EVERYBODY ON THE BAR): it waits for the bar line, as a
			// pattern does. Else at once, as it always was.
			heldStop = a.onBar && running;
			if (!heldStop)
				act.what = Stop;
			return act;
		}
		if (a.pattern < 0 || a.pattern >= count)
			return act;
		heldStop = false;
		if (a.onBar && running) {
			held = a.pattern;
			return act;
		}
		held = -1;
		act.what = a.now && running ? Launch : Select;
		act.pattern = a.pattern;
		return act;
	}
	/// A tick of the clock, before the instrument plays it.
	Act onTick(int64_t tick) {
		Act act;
		if (!meter::isBarLine(tick))
			return act;
		if (held >= 0) {
			act.what = Launch;
			act.pattern = held;
			held = -1;
		}
		else if (heldStop) {
			act.what = Stop;
			heldStop = false;
		}
		return act;
	}
	/// The transport is stopped: what waited for a bar is taken now.
	Act onStopped() {
		Act act;
		if (held >= 0) {
			act.what = Select;
			act.pattern = held;
			held = -1;
		}
		else if (heldStop) {
			act.what = Stop;
			heldStop = false;
		}
		return act;
	}
	/// What the link shows as waiting: ours first, then the instrument's own.
	int queued(int own) const { return held >= 0 ? held : own; }
};

/// Audio without a cable. A machine whose own audio outputs are unpatched
/// hands its stereo signal over here at every sample, and Push Core mixes it on
/// a channel of its mixer: the machine is heard as soon as it is in the rack.
/// A cable in one of the machine's audio outputs takes it out of this path, so
/// nothing is ever heard twice.
///
/// Rack runs the modules of a sample in an order it does not promise, on
/// several threads when asked to. So the owner writes the sample of frame f in
/// cell f & 1, and Core reads at frame f the cell of frame f - 1: that cell
/// was finished during the previous sample and nobody writes it during this
/// one. The signal is always exactly one sample late, never torn, never
/// repeated. A machine that did not run (bypassed, removed) leaves a frame
/// number that does not match: Core reads silence.
struct AudioLink {
	/// Owner, at every sample: `patched` says its own outputs carry the signal.
	void write(int64_t frame, float left, float right, bool isPatched) {
		patched.store(isPatched, std::memory_order_relaxed);
		used_.store(true, std::memory_order_relaxed);
		if (isPatched)
			return;
		Cell& c = cells_[frame & 1];
		c.left.store(left, std::memory_order_relaxed);
		c.right.store(right, std::memory_order_relaxed);
		c.frame.store(frame, std::memory_order_release);
	}
	/// Core: the sample of `frame` (the previous one), false when there is none.
	/// (lot 0812E dormir) Any other reader (ORAGE, ROSEE, RECOLTE, a BRUME's
	/// ABSORB) leaves the frame it read at: somebody listens to the machine
	/// (Instrument::nobodyHears). Core passes `byCore` (it says so itself).
	bool read(int64_t frame, float& left, float& right, bool byCore = false) const {
		if (!byCore)
			otherReadAt_.store(frame, std::memory_order_relaxed);
		const Cell& c = cells_[frame & 1];
		if (c.frame.load(std::memory_order_acquire) != frame)
			return false;
		left = c.left.load(std::memory_order_relaxed);
		right = c.right.load(std::memory_order_relaxed);
		return true;
	}
	/// True for an instrument that hands its audio over (it called write()).
	bool used() const { return used_.load(std::memory_order_relaxed); }
	/// (lot 0812E dormir) The frame another module than Core last read it at.
	int64_t otherReadAt() const { return otherReadAt_.load(std::memory_order_relaxed); }
	qt::Timed<bool> patched{false};

private:
	struct Cell {
		qt::Timed<float> left{0.f}, right{0.f};
		qt::Stamp frame{-1};
	};
	Cell cells_[2];
	std::atomic<bool> used_{false};
	mutable qt::Stamp otherReadAt_{-(int64_t(1) << 40)};  // (lot 0812E dormir)
};

/// The level shown for a mixer channel: it jumps to a peak and falls back by
/// itself. A channel that stops being mixed (muted, taken by its direct
/// output, its source gone) must keep falling: decay() is what a sample calls
/// when it has no peak to feed.
struct Meter {
	static constexpr float kFall = 0.9995f;  // per sample
	float value = 0.f;
	void feed(float peak) { value = peak > value ? peak : value * kFall; }
	void decay() { value *= kFall; }
};

/// Global registry: one Transport, the table of instruments.
///
/// Lifetime. An instrument is in the table from its constructor (or onAdd) to
/// its onRemove, which Rack calls with the engine stopped, before the module is
/// destroyed: once a process() call is running, every pointer it reads from
/// the table stays valid until it returns. Nobody may keep an Instrument*
/// from one frame to the next without checking it again. Two ways to do that:
///   * a Ref (refOf / resolve): the cell and the stamp the cell had; it gives
///     nullptr as soon as the instrument left, even if another one took the
///     cell (or the same address) since;
///   * `generation`, which changes at every add and remove: a reader checks
///     what it holds only when the number moved.
struct Registry {
	static constexpr int kMaxInstruments = 64;
	static Registry& get();
	Transport transport;
	std::atomic<Instrument*> entries[kMaxInstruments];
	std::atomic<uint32_t> stamps[kMaxInstruments];  // one more at every add in the cell
	std::atomic<uint32_t> generation{0};            // one more at every add and remove
	/// EVERYBODY ON THE BAR (Shift + Session, saved by Push Core): a whole-rack
	/// scene lands on the next bar line for every instrument, instead of each
	/// one's own boundary. Read by whoever launches a scene.
	std::atomic<bool> sceneOnBar{true};
	/// (lot2012 rack) The GROOVE of the machine in each cell (core/Groove.hpp,
	/// groove::Set::pack), written by the primary Push Core from its
	/// channels; 0 = Core's ticks as before.
	qt::Timed<uint32_t> groove[kMaxInstruments];

	/// A handle on a registered instrument that can be kept: 0 = nobody.
	using Ref = uint32_t;

	Registry() {
		for (auto& e : entries)
			e.store(nullptr, std::memory_order_relaxed);
		for (auto& s : stamps)
			s.store(0, std::memory_order_relaxed);
		for (auto& g : groove)
			g.store(0, std::memory_order_relaxed);
	}
	void add(Instrument* i);
	void remove(Instrument* i);
	bool contains(const Instrument* i) const;
	/// The handle of a registered instrument, 0 when it is not in the table.
	Ref refOf(const Instrument* i) const {
		if (!i)
			return 0;
		for (int c = 0; c < kMaxInstruments; c++)
			if (entries[c].load(std::memory_order_acquire) == i)
				return ((stamps[c].load(std::memory_order_acquire) & 0xFFFFFFu) << 8) | static_cast<uint32_t>(c + 1);
		return 0;
	}
	/// The instrument behind a handle, nullptr when it left the table. Two
	/// atomic loads, no scan: fit for every sample. The pointer is read before
	/// the stamp and add() writes the stamp before the pointer, so a newcomer in
	/// the same cell is never taken for the one the handle was made for.
	Instrument* resolve(Ref ref) const {
		int c = static_cast<int>(ref & 0xFFu) - 1;
		if (c < 0 || c >= kMaxInstruments)
			return nullptr;
		Instrument* p = entries[c].load(std::memory_order_acquire);
		if (!p || (stamps[c].load(std::memory_order_acquire) & 0xFFFFFFu) != ref >> 8)
			return nullptr;
		return p;
	}
	/// Calls f(Instrument*) for every registered instrument (any thread).
	template <typename F>
	void forEach(F&& f) const {
		for (const auto& e : entries)
			if (Instrument* p = e.load(std::memory_order_acquire))
				f(p);
	}
};

/// Buttons Core forwards to the focused instrument (with their default
/// meaning documented in the README). The arrows stay with Core: Left /
/// Right = instrument page 1 / 2, Up / Down = previous / next instrument;
/// (lot 0812I, gestes2) unless the instrument claims Left / Right for the
/// frame (Canvas::arrows: fifteen machines do, for their pages or elements).
constexpr push::Button kForwardedButtons[] = {
	push::Button::Shift, push::Button::Delete, push::Button::Undo, push::Button::Duplicate,
	push::Button::New, push::Button::Repeat, push::Button::Accent,
	push::Button::OctaveDown, push::Button::OctaveUp,
	push::Button::Mute, push::Button::Solo,  // Core keeps them while its fader wall is up
	push::Button::Select,  // held: the display names the buttons (core/Guide.hpp)
	// Play and write (core/PlayWrite.hpp): the same on every instrument.
	push::Button::Automation, push::Button::Record, push::Button::FixedLength,
	push::Button::Quantize, push::Button::Double,
	// The sounds of the focused instrument (core/Browse.hpp).
	push::Button::Browse,
	// The edit page and the console page of the machines that have them (FORET: Clip = steps, Track = mix).
	push::Button::Clip, push::Button::Track,
	// In / Out (under Device and Browse): the sound edited of the machines that
	// have two, A and B (RACINE, CANOPEE: In = A, Out = B). Dark elsewhere.
	push::Button::In, push::Button::Out,
	// The unified charter (§ 4): User = the machine's own bank (Browse: FACTORY /
	// USER), Add Effect = Device on the FX tab (core/Tabs.hpp). Pan & Send
	// stays Core's.
	push::Button::User, push::Button::AddEffect,
	// (2026-11-05) Add Track = MOD: held + an encoder = that setting modulated
	// by the machine's LFO (core/ModIn.hpp, Instrument::modGestureEvent).
	push::Button::AddTrack,
};
constexpr int kForwardedButtonCount = sizeof(kForwardedButtons) / sizeof(kForwardedButtons[0]);
/// (2026-11-13, ultime) The rack's GEN / MUTATE / ANCHOR (Session: a scene
/// held + New): what Push Core asks a machine (Instrument::askRack), what the
/// machine's process() takes. The numbers travel in an atomic.
enum RackGenAsk : int { RACKGEN_NONE = 0, RACKGEN_GEN = 1, RACKGEN_MUTATE = 2, RACKGEN_ANCHOR = 3 };
/// The gesture: Delete + New = back to the anchors, Shift + New = GEN, New = MUTATE.
inline int rackGenGesture(bool shift, bool del) { return del ? RACKGEN_ANCHOR : (shift ? RACKGEN_GEN : RACKGEN_MUTATE); }
/// The words of the Session page for it: `scene` its label, `asked` the
/// machines asked, `without` those of the scene that have no GEN.
inline void rackGenText(int what, const char* scene, int asked, int without, char* out, size_t size) {
	if (asked <= 0) {
		std::snprintf(out, size, "%s: no machine with GEN / MUTATE plays here", scene);
		return;
	}
	const char* m = asked == 1 ? "machine" : "machines";
	switch (what) {
		case RACKGEN_GEN: std::snprintf(out, size, "GEN %s: %d %s  (Undo on each)", scene, asked, m); break;
		case RACKGEN_ANCHOR: std::snprintf(out, size, "%s: %d %s back to the anchor", scene, asked, m); break;
		default: std::snprintf(out, size, "MUTATE %s: %d %s  Del+New=back", scene, asked, m); break;
	}
	if (without > 0) {
		size_t n = std::strlen(out);
		if (n + 1 < size)
			std::snprintf(out + n, size - n, "  (%d without)", without);
	}
}

inline bool isForwardedButton(push::Button b) {
	for (push::Button f : kForwardedButtons)
		if (f == b)
			return true;
	return false;
}

/// Repeat rates on the scene buttons (top to bottom), in ticks at 24 ppqn.
constexpr int kRepeatRateTicks[push::kSceneButtons] = {24, 16, 12, 8, 6, 4, 3, 2};
constexpr const char* kRepeatRateNames[push::kSceneButtons] = {
	"1/4", "1/4t", "1/8", "1/8t", "1/16", "1/16t", "1/32", "1/32t"};

/// (corr genres, E14 / T34) Core's SWING IN EIGHTHS (Transport::swing8).
inline bool swingEighths() { return Registry::get().transport.swing8.load(std::memory_order_relaxed); }
/// (corr genres, E14 / T34) The whole ticks the swing puts sixteenth
/// `sixteenth` late, the law of every machine (machine::stepStarts, FORET's
/// steps, CANOPEE's arpeggio, CHANT): in sixteenths (as always) the off-beat
/// ones by swing x half a step (3 ticks); in eighths the third of each beat
/// (the "and") by swing x 4 ticks (the triplet eighth, 2:1, at 100 %), the
/// fourth by swing x 2 (it stays between the "and" and the next beat).
inline int swingTicks(int64_t sixteenth, float swing, bool eighths) {
	if (!eighths)
		return sixteenth % 2 == 1 ? static_cast<int>(swing * (kPPQN / 8)) : 0;
	const int64_t q = sixteenth % 4;
	return q == 2 ? static_cast<int>(swing * 4.f) : (q == 3 ? static_cast<int>(swing * 2.f) : 0);
}
inline int swingTicks(int64_t sixteenth, float swing) { return swingTicks(sixteenth, swing, swingEighths()); }
/// (corr2 genres, N1 / E14, U28, contract 3) Core's swing law in ticks of 24
/// ppqn, a fraction included: how late sixteenth `sixteenth` plays. `fine` =
/// Core's FINE SWING (Transport::fineSwing, key "fineSwing": on for a new Core
/// and once a genre pad set the swing; absent = the law of before, whole ticks
/// only, = swingTicks to the tick). Core plays the fraction by publishing its
/// tick late inside the swung sixteenth (swungTick), so machine::stepStarts
/// gets it to the sample; a machine that writes its own micro-timing (FORET
/// hitTick, CHANT n.micro, CANOPEE's arpeggio) takes the larger of its micro
/// and this, never the sum.
inline float swingDelayTicks(int64_t sixteenth, float swing, bool eighths, bool fine) {
	const float sw = swing < 0.f ? 0.f : (swing > 1.f ? 1.f : swing);
	float d = 0.f;
	if (!eighths)
		d = sixteenth % 2 == 1 ? sw * static_cast<float>(kPPQN / 8) : 0.f;
	else {
		const int64_t q = sixteenth % 4;
		d = q == 2 ? sw * 4.f : (q == 3 ? sw * 2.f : 0.f);
	}
	return fine ? d : static_cast<float>(static_cast<int>(d));
}
/// (corr2 genres, N3 / G43, U27) The swing as the MPC and the Elektron say it:
/// where the swung note falls, in % of its pair (sixteenths: "16 54%", 50 =
/// straight, 75 = the dotted) or of the beat for the "and" (eighths: "8T 66%",
/// 67 = the triplet), as it plays (whole ticks without FINE SWING). 7 chars.
inline void swingPlaceText(char* buf, size_t size, float swing, bool eighths, bool fine) {
	const float d = swingDelayTicks(eighths ? 2 : 1, swing, eighths, fine);
	const float span = static_cast<float>(eighths ? kPPQN : kPPQN / 2);  // the beat, or a pair of sixteenths
	const int place = static_cast<int>((span * 0.5f + d) * 100.f / span + 0.5f);
	std::snprintf(buf, size, "%s %d%%", eighths ? "8T" : "16", place);
}

}  // namespace core

// (lot2012 mesure) the rack's meter (needs Registry, declared above)
#include "Meter.hpp"
