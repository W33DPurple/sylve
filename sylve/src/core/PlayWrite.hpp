#pragma once
// Play and write: what the Automation, Record, Fixed Length, Quantize and
// Double buttons do, the same way on every instrument. Pure C++17, no Rack
// dependency (tests/test_playwrite.cpp); the Instrument base class holds one
// PlayWrite and hands it every Push event before the instrument sees it.
//
// AUTOMATION. An instrument declares what each of its eight encoders turns
// right now (PlayHost::autoTarget: usually a Rack param id) and how to read and
// write that target as 0..1. Automation arms; recording starts on the next
// bar; every encoder under the hand writes the lane of its target; Automation
// again stops. A lane then plays in phase with the bars; the hand wins while an
// encoder is touched (or was just turned).
//
// Storage of a lane: kPoints (1536) values of 16 bits, nothing allocated. A
// point covers `res` ticks: 1 tick up to 16 bars, 2 up to 32, 4 up to 64, 8 up
// to 128 bars (a tick is 1/96 of a bar). A pass starts at one tick per point
// and halves its resolution in place (pairs averaged) each time the 1536
// points are full. Playback interpolates between two points, and between two
// ticks at the audio rate (advance()). When a pass ends, the small moves of a
// new lane are joined by straight lines: two successive holds less than
// kGlideTicks (4 bars) apart and no more than kSmallStep apart (3 % of the
// travel: one click of an encoder is 2 %) become a ramp from the start of the
// first to the start of the second. A slow opening played click by click is
// then a line; a jump, or a hold of more than four bars, stays as played.
//
// RESET. Two touches of an encoder within kDoubleTapSeconds, without turning
// it in between, put what it turns back to its default (PlayHost::autoDefault:
// the configParam default of a Rack param), on the first page of a machine as
// on its Device pages ("CUTOFF reset"). Undo takes it back, and so a turn of an
// encoder: each gesture (a touch, or a turn after a pause on a Push with no
// touch sensor) keeps the value it started from, one level, shared with the
// lanes, the loops and the instrument's own Undo (the last thing done goes).
//
// RECORD, for the instruments that have no note memory: a loop of pad events
// (NoteLoop), eight slots, replayed into the instrument exactly as if the pads
// were pressed (PlayHost::replay), so latch, voice leading and arpeggiators
// work on a loop as on the hands. The machines with their own patterns write
// into them themselves (RecordMode::Own): the buttons are forwarded.
#include "Guide.hpp"
#include "Shared.hpp"
#include "Undo.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace core {

constexpr int kPlayMaxBars = 128;
constexpr int kPlayMaxTicks = kPlayMaxBars * kTicksPerWhole;  // (lot2012 mesure) a cap in ticks: 128 bars of 4/4
/// The most bars a loop or a pass holds in the rack's meter (128 in 4/4).
inline int playMaxBars() { return kPlayMaxTicks / meter::ticksPerBar(); }
/// Fixed Length + scene button (top to bottom), in bars. Shift + the last one: 64.
constexpr int kFixedBars[push::kSceneButtons] = {1, 2, 3, 4, 6, 8, 16, 32};
constexpr int kFixedBarsShift = 64;
/// (lot 1212, longueurs) A loop or a take of FREE length ends on a sixteenth.
constexpr int kFreeGridTicks = kTicksPerWhole / 16;

enum class RecordMode : uint8_t {
	None,  // playing has no meaning here: Record stays dark
	Own,   // the instrument writes into its own pattern: the buttons are forwarded to it
	Loop,  // the note loop below
};

/// What PlayWrite needs from the instrument it belongs to.
struct PlayHost {
	virtual ~PlayHost() = default;
	/// What encoder 0..7 turns right now: an id that stays the same in the patch
	/// (0 or more: CANOPEE's go past 400000), or -1 when it turns nothing that
	/// can be automated.
	virtual int autoTarget(int encoder) const = 0;
	virtual float autoRead(int target) const = 0;        // 0..1
	virtual void autoWrite(int target, float value) = 0;  // 0..1
	virtual RecordMode recordMode() const = 0;
	/// A Loop instrument that takes Record itself just now (CANOPEE in Clip:
	/// the step record of its sequence): Record goes to it, the loop stays.
	virtual bool recordOwnNow() const { return false; }
	/// (lot 0812I, gestes2) A Loop instrument that takes Quantize itself just now
	/// (CANOPEE in Clip: the micro-timing of the line edited, Shift = both):
	/// Quantize goes to it, its LED too, the loop stays.
	virtual bool quantizeOwnNow() const { return false; }
	/// (lot 0812C, gestes, E5) The instrument reads Fixed Length for its own
	/// takes (CHANT, ORAGE, RECOLTE): elsewhere (but a note loop) it is the
	/// length of an automation pass only, and the display says so.
	virtual bool fixedLengthOwn() const { return false; }
	/// The scene buttons do nothing else on this instrument: they are the loops.
	virtual bool loopOnScenes() const = 0;
	/// This pad plays (it is recorded by the note loop).
	virtual bool loopPad(int row, int col) const = 0;
	/// A pad event of the loop, to be handled as if the pad was pressed.
	virtual void replay(const push::PushEvent& e) = 0;
	/// Changes each time the instrument keeps something for its own Undo.
	virtual uint32_t undoStamp() const = 0;
	/// (corrmod) The turns now are links of MOD (held, or a source armed): no value moves.
	virtual bool turnsLink() const { return false; }
	/// The pattern the instrument plays (one-shot lanes start again when it changes), -1 = none.
	virtual int pattern() const = 0;
	/// The latch of the instrument (pedal 1): -1 = it has none, else 0 / 1.
	virtual int latchState() const = 0;
	virtual void latchToggle() = 0;
	/// Two seconds on the display.
	virtual void say(const char* text) = 0;
	/// The default of a target as 0..1 (a double tap on its encoder resets to
	/// it); < 0: it has none, a double tap does nothing.
	virtual float autoDefault(int target) const {
		(void) target;
		return -1.f;
	}
	/// Its name, for the display ("CUTOFF reset").
	virtual void autoName(int target, char* out, size_t size) const {
		(void) target;
		std::snprintf(out, size, "%s", "PARAM");
	}
	/// (reanalyse 4, manques) A switch: its number of places minus one (a Rack
	/// param with snap: max - min); 0 = continuous. For PAGE MUTATE / DICE.
	virtual int autoSteps(int target) const {
		(void) target;
		return 0;
	}
	/// A chord instrument (Push Chords): the loop starts ON its first chord
	/// instead of on the bar line before it, its length is counted from there,
	/// and a recording stopped a little late catches up with its first chord.
	/// A player with no drums does not know where the bar line is.
	virtual bool loopFromFirstNote() const { return false; }
	/// A mark the instrument wrote into the loop itself (PlayWrite::recordAux:
	/// a rest, a chord grown by pressure), played back.
	virtual void replayAux(int pad, int value) {
		(void) pad;
		(void) value;
	}
};

// --- automation lanes ---------------------------------------------------------

struct AutoLane {
	static constexpr int kPoints = 1536;
	enum Mode : uint8_t { Loop, Once };
	int32_t target = -1;  // -1 = free (32 bits: an id above 32767 was cut to 16 before)
	uint8_t res = 1;      // ticks per point: 1, 2, 4 or 8
	uint8_t mode = Loop;
	bool muted = false;
	int32_t length = 0;   // ticks, a whole number of bars; 0 = nothing to play (yet)
	int32_t origin = 0;   // Loop: its first point is on the ticks origin + k * length
	int64_t trig = 0;     // Once: the tick it started from
#ifdef PUSHRACK_APP
	/// A curve of the arrangement says something about that setting: ticks the lane still waits
	/// (Instrument::appHold() at each tick). Nothing of it is saved, the lane goes on right after.
	uint8_t curve = 0;
	bool waits() const { return curve > 0; }
	void wait(int ticks) { curve = static_cast<uint8_t>(ticks); }
	void waited() { curve -= curve > 0; }
#else
	static constexpr bool waits() { return false; }
	static void waited() {}
#endif
	uint16_t points[kPoints];

	bool used() const { return target >= 0; }
	bool has() const { return target >= 0 && length > 0; }
	int count() const { return length / res; }
	static uint16_t pack(float v) {
		v = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		return static_cast<uint16_t>(std::lround(v * 65535.f));
	}
	static float unpack(uint16_t p) { return static_cast<float>(p) / 65535.f; }
	void clear() {
		target = -1;
		length = 0;
		res = 1;
		mode = Loop;
		muted = false;
		origin = 0;
		trig = 0;
#ifdef PUSHRACK_APP
		curve = 0;
#endif
	}
	/// A one-shot lane played to its end: it holds its last value.
	bool done(int64_t tick) const { return mode == Once && tick - trig >= length; }
	/// Ticks from the first point at `tick`.
	int64_t position(int64_t tick) const {
		if (mode == Once) {
			int64_t p = tick - trig;
			return p < 0 ? 0 : (p >= length ? length - 1 : p);
		}
		int64_t p = (tick - origin) % length;
		return p < 0 ? p + length : p;
	}
	/// The value `pos` ticks after the first point, between two points.
	float valueAt(int64_t pos) const {
		int n = count();
		int i = static_cast<int>(pos / res);
		if (i >= n)
			i = n - 1;
		int j = i + 1;
		if (j >= n)
			j = mode == Once ? n - 1 : 0;
		float a = unpack(points[i]), b = unpack(points[j]);
		return a + (b - a) * static_cast<float>(pos % res) / static_cast<float>(res);
	}
	float at(int64_t tick) const { return valueAt(position(tick)); }
	/// Half the resolution, in place: pairs of points are averaged.
	void halve() {
		for (int i = 0; i < kPoints / 2; i++)
			points[i] = static_cast<uint16_t>((static_cast<uint32_t>(points[2 * i]) + points[2 * i + 1] + 1) / 2);
		res = static_cast<uint8_t>(res * 2);
	}
};

constexpr int kAutoLanes = 16;
constexpr int kGlideTicks = 4 * kTicksPerWhole;
constexpr int kSmallStep = 1966;  // 3 % of 65535

struct AutoBank {
	AutoLane lane[kAutoLanes];
	int find(int target) const {
		if (target < 0)
			return -1;
		for (int i = 0; i < kAutoLanes; i++)
			if (lane[i].target == target)
				return i;
		return -1;
	}
	int alloc(int target) {
		for (int i = 0; i < kAutoLanes; i++)
			if (!lane[i].used()) {
				lane[i].clear();
				lane[i].target = static_cast<int32_t>(target);
				return i;
			}
		return -1;
	}
	int count() const {
		int n = 0;
		for (const AutoLane& l : lane)
			n += l.has() ? 1 : 0;
		return n;
	}
};

/// The small moves of points [first, last] joined by straight lines (see the
/// top of the file). A plateau is two equal points at least: from the start of
/// one to the start of the next, a ramp, when the two are a small step apart,
/// less than kGlideTicks apart, and nothing between them leaves their range
/// (the top of a wiggle is a plateau too, and must not be joined to the next top).
inline void joinSmallMoves(AutoLane& l, int first, int last) {
	int anchor = -1;
	for (int i = first; i <= last;) {
		int end = i;
		while (end < last && l.points[end + 1] == l.points[i])
			end++;
		if (end > i || i == first) {
			if (anchor >= 0) {
				int a = l.points[anchor], b = l.points[i], span = i - anchor;
				int lo = a < b ? a : b, hi = a < b ? b : a;
				bool join = a != b && hi - lo <= kSmallStep && span * l.res <= kGlideTicks;
				for (int j = anchor + 1; j < i && join; j++)
					join = l.points[j] >= lo && l.points[j] <= hi;
				if (join)
					for (int j = anchor + 1; j < i; j++)
						l.points[j] = static_cast<uint16_t>(std::lround(static_cast<float>(a)
							+ static_cast<float>(b - a) * static_cast<float>(j - anchor) / static_cast<float>(span)));
			}
			anchor = i;
		}
		i = end + 1;
	}
}

// --- the note loop --------------------------------------------------------------

/// (reanalyse 4, manques) CAPTURE: the last pad events played with Record off
/// and the clock running, in a ring (nothing allocated). phraseStart() finds
/// where the phrase that ends now began: the first press after a silence of a
/// bar or more, the newest press not older than two bars.
struct CaptureRing {
	static constexpr int kEvents = 512;
	struct Ev {
		int64_t tick;
		uint8_t pad;
		uint8_t vel;
		bool down;
		int8_t note;  // (clavier) push::PushEvent::note
	};
	Ev ev[kEvents];
	int head = 0;   // where the next one goes
	int count = 0;  // how many are kept (oldest first through at())
	void clear() { count = 0; }
	void keep(const push::PushEvent& e, int64_t tick) {
		Ev& x = ev[head];
		x.tick = tick;
		x.pad = static_cast<uint8_t>(e.row * push::kPadCols + e.col);
		x.down = e.type == push::PushEvent::Type::PadDown;
		x.vel = static_cast<uint8_t>(x.down ? e.value : 0);
		x.note = static_cast<int8_t>(x.down ? e.note : -1);
		head = (head + 1) % kEvents;
		if (count < kEvents)
			count++;
	}
	/// Event `i` (0 = the oldest kept).
	const Ev& at(int i) const { return ev[(head - count + i + kEvents) % kEvents]; }
	/// The index of the first press of the phrase that ends at `now`, -1: none
	/// (nothing pressed in the last two bars).
	int phraseStart(int64_t now, int64_t gap = kTicksPerWhole, int64_t recent = 2 * kTicksPerWhole) const {
		int last = -1;
		for (int i = count - 1; i >= 0; i--)
			if (at(i).down) {
				last = i;
				break;
			}
		if (last < 0 || now - at(last).tick > recent)
			return -1;
		int start = last;
		int64_t t = at(last).tick;
		for (int i = last - 1; i >= 0; i--) {
			if (!at(i).down)
				continue;
			if (t - at(i).tick >= gap || now - at(i).tick >= static_cast<int64_t>(kPlayMaxTicks))
				break;
			start = i;
			t = at(i).tick;
		}
		return start;
	}
};

struct NoteLoop {

	static constexpr int kEvents = 512;
	struct Event {
		uint16_t t;   // ticks from the start of the loop
		uint8_t pad;  // row * 8 + col, bit 7 = down, bit 6 = a mark of the instrument
		uint8_t vel;  // a mark: its value (Chords: 0 = a rest, else the pressure that grew the chord)
		int8_t note = -1;  // (clavier) a press: the MIDI note a keyboard played as it is, -1 = the pad's
		bool aux() const { return (pad & 0x40) != 0; }
		bool down() const { return (pad & 0xC0) == 0x80; }
		bool up() const { return (pad & 0xC0) == 0; }
		int index() const { return pad & 0x3F; }
	};
	int32_t length = 0;  // ticks, a whole number of bars; 0 = empty
	int32_t origin = 0;  // the loop starts on the ticks origin + k * length
	int16_t count = 0;
	Event ev[kEvents];

	bool has() const { return length > 0 && count > 0; }
	void clear() {
		length = 0;
		origin = 0;
		count = 0;
	}
	int position(int64_t tick) const {
		int64_t p = (tick - origin) % length;
		return static_cast<int>(p < 0 ? p + length : p);
	}
	bool add(int t, int padIndex, bool down, int vel, int note = -1) {
		if (count >= kEvents)
			return false;
		ev[count].t = static_cast<uint16_t>(t);
		ev[count].pad = static_cast<uint8_t>((padIndex & 0x3F) | (down ? 0x80 : 0));
		ev[count].vel = static_cast<uint8_t>(vel);
		ev[count].note = static_cast<int8_t>(note);
		count++;
		return true;
	}
	/// A mark of the instrument (neither a press nor a release).
	bool addAux(int t, int padIndex, int value) {
		if (count >= kEvents)
			return false;
		ev[count].t = static_cast<uint16_t>(t);
		ev[count].pad = static_cast<uint8_t>((padIndex & 0x3F) | 0x40);
		ev[count].vel = static_cast<uint8_t>(value);
		ev[count].note = -1;
		count++;
		return true;
	}
	/// The release of the note that event `i` (a down) starts: the nearest up of
	/// the same pad after it, round the loop. -1 when it has none.
	int upOf(int i) const {
		int best = -1, bestGap = 0;
		for (int j = 0; j < count; j++) {
			if (!ev[j].up() || ev[j].index() != ev[i].index())
				continue;
			int gap = (static_cast<int>(ev[j].t) - static_cast<int>(ev[i].t) + length) % length;
			if (gap == 0)
				gap = length;
			if (best < 0 || gap < bestGap) {
				best = j;
				bestGap = gap;
			}
		}
		return best;
	}
	/// Every note start snapped to the nearest multiple of `grid` ticks; a note
	/// keeps its duration.
	void quantize(int grid) {
		if (!has() || grid <= 0)
			return;
		int16_t shift[kEvents];
		for (int i = 0; i < count; i++)
			shift[i] = 0;
		for (int i = 0; i < count; i++) {
			if (!ev[i].down())
				continue;
			int t = ev[i].t;
			int q = ((t + grid / 2) / grid) * grid;
			int d = q - t;
			if (d == 0)
				continue;
			int up = upOf(i);
			shift[i] = static_cast<int16_t>(d);
			if (up >= 0)
				shift[up] = static_cast<int16_t>(d);
		}
		for (int i = 0; i < count; i++)
			ev[i].t = static_cast<uint16_t>(((static_cast<int>(ev[i].t) + shift[i]) % length + length) % length);
	}
	/// Twice as long, played twice. False when it does not fit.
	bool makeDouble() {
		if (!has() || 2 * length > kPlayMaxTicks || 2 * count > kEvents)
			return false;
		for (int i = 0; i < count; i++) {
			ev[count + i] = ev[i];
			ev[count + i].t = static_cast<uint16_t>(ev[i].t + length);
		}
		count = static_cast<int16_t>(2 * count);
		length *= 2;
		return true;
	}
};

// --- the whole thing --------------------------------------------------------------

struct PlayWrite {
	static constexpr int kLoops = 8;
	static constexpr float kTouchSeconds = 0.35f;  // a turn without a touch sensor is a hand for that long
	static constexpr float kTouchHeld = 1e9f;

	// Automation.
	AutoBank bank;
	int fixedBars = 0;            // 0 = the length comes from the gesture
	// (lot 1212, longueurs) Fixed Length + Record: a take or a loop ends where
	// Record goes off (to the sixteenth) instead of on the bar. Saved " T1".
	bool takeFree = false;
	bool takeFreeTaken = false;   // the press of Record was this gesture's: its release too
	bool autoArmed = false, autoRec = false;
	int64_t recStart = 0;
	int recFirst[kAutoLanes], recLast[kAutoLanes];  // points written by this pass, -1 = none
	bool recNew[kAutoLanes] = {};                   // the lane was born in this pass
	float touch[push::kEncoders] = {};              // seconds of hand left on each encoder
	bool laneFull = false;

	// The note loops.
	NoteLoop loops[kLoops];
	int slot = 0;                 // the loop that plays, and that Record writes
	bool loopOn = true;
	int pendingSlot = -1;         // chosen, waits for the bar
	bool recArmed = false, recording = false, recNewLoop = false;
	CaptureRing capture;   // (reanalyse 4, manques) the pads played Record off
	bool capTaken = false;  // the press of Record was CAPTURE's: its release too
	int64_t recOrigin = 0;
	uint64_t recHeldPads = 0;     // pads down in this pass
	uint64_t recDropped = 0;
	uint16_t recDownT[push::kPadCount] = {};
	uint64_t playHeld = 0;        // pads the loop holds down in the instrument
	int recNotes = 0;             // presses recorded by this pass
	int replayPos = 0;            // where in the loop the event being replayed is
	bool restartLoop = false;     // the loop chosen starts from its first chord (loopFromFirstNote)
	int gridIndex = 4;            // core::kRepeatRateTicks: 1/16
	bool recQuant = false;        // notes are snapped as they are recorded

	// Buttons.
	bool deleteHeld = false, autoHeld = false, autoUsed = false, fixedHeld = false;
	bool recHeld = false, recUsed = false, quantHeld = false, quantUsed = false;
	uint8_t sceneTaken = 0, lowerTaken = 0;  // the down was ours: the up is too
	bool pedalLatched = false;

	// One level of undo, shared with the instrument's own (PlayHost::undoStamp).
	enum class UndoKind : uint8_t { None, Lanes, Loop, Param, Page };
	UndoKind undoKind = UndoKind::None;
	bool undone = false;
	uint32_t undoStamp = 0;
	AutoBank undoBank;
	NoteLoop undoLoop;
	int undoSlot = 0;
	int undoTarget = -1;      // UndoKind::Param: the target and the value it had
	float undoValue = 0.f;
	char undoWhat[24] = {};
	// (reanalyse 4, manques) UndoKind::Page: PAGE MUTATE / DICE, eight values at once.
	int undoPageCount = 0;
	int undoPageTarget[push::kEncoders] = {};
	float undoPageValue[push::kEncoders] = {};
	// (corrjeu, 24/12) The entries before the last (RESET, PAGE MUTATE / DICE), one after
	// the other: Undo goes back through them, then through the machine's own; Shift + Undo
	// comes forward. (Undo again was the redo: the entry before was out of reach.)
	struct UndoSmall {
		UndoKind kind = UndoKind::None;
		int n = 0;
		int target[push::kEncoders] = {};
		float value[push::kEncoders] = {};
		uint32_t stamp = 0;
		char what[24] = {};
	};
	static constexpr int kUndoOlder = 15;
	UndoSmall older[kUndoOlder], newer[kUndoOlder];  // newer: undone, `value` = what Redo writes
	int nOlder = 0, nNewer = 0;
	bool undoDownOurs = false;
	UndoPlace place;  // where the machine's own Undo stands: undoStamp and the stamps above are places
	// (corrjeu, 24/12) The first turn of a gesture, before the machine has had it: an entry
	// here only if the machine did not keep that turn in its own Undo (turnDone()).
	struct TurnKeep {
		bool on = false;
		int encoder = 0, target = -1;
		float was = 0.f;
		uint32_t stamp = 0;
	} turn;
	// Double tap on an encoder (RESET), and the gestures Undo can take back.
	static constexpr float kDoubleTapSeconds = 0.3f;
	double tapAt[push::kEncoders] = {-1e9, -1e9, -1e9, -1e9, -1e9, -1e9, -1e9, -1e9};
	bool tapTurned[push::kEncoders] = {};
	bool gestureKept[push::kEncoders] = {};  // the value before this gesture is kept
	// (r4, live) THE FINGER WINS: an encoder held (touched) keeps the value of
	// the hand when the instrument moves its target by itself (a scene on the
	// bar, Session, a transition, MORPH, the crossfader): the knob held no
	// longer jumps back under the finger. A button (Undo, Browse...), a turn
	// or a touch lets the change through (kHandGraceSeconds); another target
	// (a page, a step held) starts again from what it reads. holdHands().
	static constexpr float kHandGraceSeconds = 0.01f;
	int handTarget[push::kEncoders] = {-1, -1, -1, -1, -1, -1, -1, -1};
	float handValue[push::kEncoders] = {};
	double handFree[push::kEncoders] = {};
	double handSaidAt = -1e9;
	int handKept = 0;  // times the hand was kept (tests)

	// Time between ticks, for the audio-rate glide of the lanes.
	float glideOut[kAutoLanes] = {}, glideGoal[kAutoLanes] = {}, glideStep[kAutoLanes] = {};
	bool gliding[kAutoLanes] = {};
	int samplesSinceTick = 0, samplesPerTick = 0;
	double time = 0.0;
	int64_t lastTick = 0;
	int lastPattern = -1;

	PlayWrite() {
		for (int i = 0; i < kAutoLanes; i++)
			recFirst[i] = recLast[i] = -1;
	}

	// --- what the instrument can do ----------------------------------------------
	bool automates(const PlayHost& h) const {
		for (int e = 0; e < push::kEncoders; e++)
			if (h.autoTarget(e) >= 0)
				return true;
		return bank.count() > 0;
	}
	/// (corrmod) A lane plays `target` now (the hand not on it): it moves by itself.
	bool lanePlays(const PlayHost& h, int target, int64_t tick) const {
		const int i = bank.find(target);
		return i >= 0 && bank.lane[i].has() && !bank.lane[i].muted && !bank.lane[i].waits() && !bank.lane[i].done(tick) && !handOn(h, target);
	}
	int laneOfEncoder(const PlayHost& h, int encoder) const { return bank.find(h.autoTarget(encoder)); }
	bool handOn(const PlayHost& h, int target) const {
		for (int e = 0; e < push::kEncoders; e++)
			if (touch[e] > 0.f && h.autoTarget(e) == target)
				return true;
		return false;
	}
	/// An instrument whose pads are also a hand on an encoder (Knobs' fader wall).
	void touchEncoder(int encoder) {
		if (encoder >= 0 && encoder < push::kEncoders && touch[encoder] < kTouchHeld * 0.5f)
			touch[encoder] = kTouchSeconds;
	}
	static int gridTicks(int index) { return kRepeatRateTicks[index & 7]; }

	// --- undo ---------------------------------------------------------------------
	bool undoSmall() const { return undoKind == UndoKind::Param || undoKind == UndoKind::Page; }
	UndoSmall undoTake() const {
		UndoSmall u;
		u.kind = undoKind;
		u.stamp = undoStamp;
		std::snprintf(u.what, sizeof(u.what), "%s", undoWhat);
		u.n = undoKind == UndoKind::Param ? 1 : undoPageCount;
		for (int i = 0; i < u.n; i++) {
			u.target[i] = undoKind == UndoKind::Param ? undoTarget : undoPageTarget[i];
			u.value[i] = undoKind == UndoKind::Param ? undoValue : undoPageValue[i];
		}
		return u;
	}
	void undoGive(const UndoSmall& u, bool isUndone) {
		undoKind = u.kind;
		undoStamp = u.stamp;
		undone = isUndone;
		std::snprintf(undoWhat, sizeof(undoWhat), "%s", u.what);
		if (u.kind == UndoKind::Param) {
			undoTarget = u.target[0];
			undoValue = u.value[0];
			return;
		}
		undoPageCount = u.n;
		for (int i = 0; i < u.n; i++) {
			undoPageTarget[i] = u.target[i];
			undoPageValue[i] = u.value[i];
		}
	}
	static void undoPush(UndoSmall* list, int& n, const UndoSmall& u) {
		if (n >= kUndoOlder) {
			for (int i = 1; i < n; i++)
				list[i - 1] = list[i];
			n--;
		}
		list[n++] = u;
	}
	/// A new entry is about to be kept: the one that stands goes under it.
	void undoBefore(const PlayHost& h) {
		undoFollow(h);
		if (undoSmall() && !undone)
			undoPush(older, nOlder, undoTake());
		else if (undoKind != UndoKind::None && !undoSmall())
			nOlder = 0;  // lanes, a loop: one level, what is under them is out of reach
		nNewer = 0;
		undoStamp = static_cast<uint32_t>(place.pos);
	}
	/// The machine has had the turn. It kept it itself: the gesture is one entry, its own
	/// (two of them, and one press of Undo in two gave back nothing). It did not: ours.
	void turnDone(const PlayHost& h) {
		if (!turn.on)
			return;
		turn.on = false;
		if (h.undoStamp() != turn.stamp)
			return;
		if (h.autoRead(turn.target) == turn.was) {
			gestureKept[turn.encoder] = false;  // at its end, nothing moved yet: the next turn may
			return;
		}
		char name[16];
		h.autoName(turn.target, name, sizeof(name));
		keepParam(h, turn.target, "%s move", name);
		undoValue = turn.was;
	}
	/// Before anything of the Undo: what the machine kept, undid or redid since.
	void undoFollow(const PlayHost& h) {
		turnDone(h);
		if (!place.follow(h.undoStamp()))
			return;
		nNewer = 0;  // a new gesture: what was undone is not redone any more
		if (undoKind != UndoKind::None && undone) {
			if (nOlder > 0)
				undoGive(older[--nOlder], false);
			else
				undoKind = UndoKind::None;
		}
	}
	/// This press of Undo (`redo`: with Shift) is ours, not the machine's.
	bool undoTakes(const PlayHost& h, bool redo) const {
		const uint32_t at = static_cast<uint32_t>(place.peek(h.undoStamp()));
		if (undoKind == UndoKind::None)
			return false;
		if (redo)
			return undone ? undoStamp == at : nNewer > 0 && newer[nNewer - 1].stamp == at;
		return undone ? nOlder > 0 && older[nOlder - 1].stamp == at : undoStamp == at;
	}
	void undoStep(PlayHost& h, bool redo) {
		if (redo && !undone && nNewer > 0) {
			undoPush(older, nOlder, undoTake());
			undoGive(newer[--nNewer], true);
		}
		else if (!redo && undone && nOlder > 0) {
			undoPush(newer, nNewer, undoTake());
			undoGive(older[--nOlder], false);
		}
		undoPress(h);
	}
	void keepLanes(const PlayHost& h, const char* what) {
		undoBefore(h);
		undoBank = bank;
		undoKind = UndoKind::Lanes;
		undone = false;
		std::snprintf(undoWhat, sizeof(undoWhat), "%s", what);
	}
	void keepLoop(const PlayHost& h, int s, const char* what) {
		undoBefore(h);
		undoLoop = loops[s];
		undoSlot = s;
		undoKind = UndoKind::Loop;
		undone = false;
		std::snprintf(undoWhat, sizeof(undoWhat), "%s", what);
	}
	/// What an encoder turns is about to change: its value kept for Undo.
	void keepParam(const PlayHost& h, int target, const char* fmt, ...) {
		undoBefore(h);
		undoTarget = target;
		undoValue = h.autoRead(target);
		undoKind = UndoKind::Param;
		undone = false;
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(undoWhat, sizeof(undoWhat), fmt, ap);
		va_end(ap);
	}
	/// (reanalyse 4, manques) PAGE MUTATE / DICE is about to write `n` targets:
	/// their values kept for Undo, the whole page in one press.
	void keepPage(const PlayHost& h, const int* targets, int n, const char* what) {
		undoBefore(h);
		undoPageCount = n < 0 ? 0 : (n > push::kEncoders ? push::kEncoders : n);
		for (int i = 0; i < undoPageCount; i++) {
			undoPageTarget[i] = targets[i];
			undoPageValue[i] = h.autoRead(targets[i]);
		}
		undoKind = UndoKind::Page;
		undone = false;
		std::snprintf(undoWhat, sizeof(undoWhat), "%s", what);
	}
	/// Double tap: what encoder `i` turns, back to its default.
	bool resetEncoder(int i, PlayHost& h) {
		int target = h.autoTarget(i);
		if (target < 0)
			return false;
		float def = h.autoDefault(target);
		if (def < 0.f)
			return false;
		char name[16];
		h.autoName(target, name, sizeof(name));
		if (h.autoRead(target) != def)
			keepParam(h, target, "%s reset", name);
		h.autoWrite(target, def);
		sayf(h, "%s reset", name);
		return true;
	}
	/// The last thing that can be taken back is ours, not the instrument's.
	bool undoIsOurs(const PlayHost& h) const { return undoKind != UndoKind::None && static_cast<uint32_t>(place.peek(h.undoStamp())) == undoStamp; }
	void undoPress(PlayHost& h) {
		if (undoKind == UndoKind::Lanes) {
			// The lanes change places; a pass being recorded ends there.
			autoRec = autoArmed = false;
			for (int i = 0; i < kAutoLanes; i++) {
				AutoLane now = bank.lane[i];
				bank.lane[i] = undoBank.lane[i];
				undoBank.lane[i] = now;
				gliding[i] = false;
			}
		}
		else if (undoKind == UndoKind::Param) {
			float now = h.autoRead(undoTarget);
			h.autoWrite(undoTarget, undoValue);
			undoValue = now;
		}
		else if (undoKind == UndoKind::Page) {
			for (int i = 0; i < undoPageCount; i++) {
				float now = h.autoRead(undoPageTarget[i]);
				h.autoWrite(undoPageTarget[i], undoPageValue[i]);
				undoPageValue[i] = now;
			}
		}
		else {
			// The loops change places; a recording into that one ends there.
			if (undoSlot == slot)
				recording = recArmed = recNewLoop = false;
			releaseLoopPads(h);
			NoteLoop now = loops[undoSlot];
			loops[undoSlot] = undoLoop;
			undoLoop = now;
		}
		undone = !undone;
		sayf(h, "%s: %s", undone ? "UNDO" : "REDO", undoWhat);
	}

	static void sayf(PlayHost& h, const char* fmt, ...) {
		char buf[Guide::kTextLen + 1];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(buf, sizeof(buf), fmt, ap);
		va_end(ap);
		h.say(buf);
	}

	// --- automation -----------------------------------------------------------------
	/// The Automation button, as a tap (Knobs' New button calls it too).
	void toggleAuto(bool running, int64_t tick, PlayHost& h) {
		if (autoRec)
			finishAuto(tick, h);
		else if (autoArmed) {
			autoArmed = false;
			h.say("AUTOMATION: off");
		}
		else if (!automates(h))
			h.say("AUTOMATION: no encoder here");
		else {
			autoArmed = true;
			h.say(running ? "AUTOMATION: records at next bar" : "AUTOMATION: armed, press Play");
		}
	}

	void startAuto(int64_t barTick, PlayHost& h) {
		keepLanes(h, "automation pass");
		for (int i = 0; i < kAutoLanes; i++) {
			recFirst[i] = recLast[i] = -1;
			recNew[i] = false;
		}
		autoRec = true;
		autoArmed = false;
		laneFull = false;
		recStart = barTick;
	}

	int passMaxTicks() const { return std::min(fixedBars > 0 ? fixedBars : playMaxBars(), playMaxBars()) * meter::ticksPerBar(); }

	/// The pass ends: the lanes born in it take their length (Fixed Length, or
	/// the real duration rounded to the bar).
	void finishAuto(int64_t tick, PlayHost& h) {
		autoRec = false;
		int64_t ticks = tick - recStart;
		int bars = fixedBars > 0 ? fixedBars : static_cast<int>((ticks + meter::ticksPerBar() / 2) / meter::ticksPerBar());
		bars = bars < 1 ? 1 : (bars > playMaxBars() ? playMaxBars() : bars);
		int length = bars * meter::ticksPerBar();
		int born = 0, touched = 0;
		for (int i = 0; i < kAutoLanes; i++) {
			AutoLane& l = bank.lane[i];
			if (recFirst[i] >= 0)
				touched++;
			if (!recNew[i]) {
				recFirst[i] = recLast[i] = -1;
				continue;
			}
			recNew[i] = false;
			while (length / l.res > AutoLane::kPoints) {
				l.halve();
				recFirst[i] /= 2;
				recLast[i] /= 2;
			}
			int n = length / l.res;
			if (recFirst[i] < 0 || recFirst[i] >= n) {
				l.clear();  // nothing written inside the length
				touched--;
				recFirst[i] = recLast[i] = -1;
				continue;
			}
			if (recLast[i] >= n)
				recLast[i] = n - 1;
			for (int p = 0; p < recFirst[i]; p++)
				l.points[p] = l.points[recFirst[i]];
			for (int p = recLast[i] + 1; p < n; p++)
				l.points[p] = l.points[recLast[i]];
			joinSmallMoves(l, recFirst[i], recLast[i]);
			l.length = length;
			l.origin = static_cast<int32_t>(recStart % length);
			l.trig = recStart;
			born++;
			recFirst[i] = recLast[i] = -1;
		}
		if (touched == 0) {
			undoKind = UndoKind::None;  // nothing changed: nothing to take back
			h.say("AUTOMATION: nothing written");
		}
		else if (born > 0)
			sayf(h, "AUTOMATION: %d lane%s, %d bar%s", born, born > 1 ? "s" : "", bars, bars > 1 ? "s" : "");
		else
			sayf(h, "AUTOMATION: %d lane%s rewritten", touched, touched > 1 ? "s" : "");
	}

	/// One tick of a pass: every encoder under the hand writes its lane.
	void recordTick(int64_t tick, PlayHost& h) {
		for (int e = 0; e < push::kEncoders; e++) {
			if (touch[e] <= 0.f)
				continue;
			int target = h.autoTarget(e);
			if (target < 0)
				continue;
			int i = bank.find(target);
			if (i < 0) {
				i = bank.alloc(target);
				if (i < 0) {
					if (!laneFull)
						sayf(h, "AUTOMATION: %d lanes, no room", kAutoLanes);
					laneFull = true;
					continue;
				}
				recNew[i] = true;
			}
			AutoLane& l = bank.lane[i];
			uint16_t v = AutoLane::pack(h.autoRead(target));
			gliding[i] = false;
			if (!recNew[i]) {  // a lane that exists is rewritten in place
				if (l.done(tick))
					continue;
				l.points[l.position(tick) / l.res] = v;
				recFirst[i] = 0;
				continue;
			}
			int p = static_cast<int>((tick - recStart) / l.res);
			while (p >= AutoLane::kPoints && l.res < 8) {
				l.halve();
				recFirst[i] /= 2;
				recLast[i] /= 2;
				p = static_cast<int>((tick - recStart) / l.res);
			}
			if (p < 0 || p >= AutoLane::kPoints)
				continue;
			if (recFirst[i] < 0)
				recFirst[i] = p;
			else
				for (int q = recLast[i] + 1; q < p; q++)
					l.points[q] = l.points[recLast[i]];  // the hand left and came back: the value held
			l.points[p] = v;
			if (p > recLast[i])
				recLast[i] = p;
		}
	}

	void eraseLane(int i, PlayHost& h) {
		keepLanes(h, "lane erased");
		bank.lane[i].clear();
		recNew[i] = false;
		recFirst[i] = recLast[i] = -1;
		gliding[i] = false;
		h.say("AUTOMATION: lane erased");
	}
	void eraseAll(PlayHost& h) {
		if (bank.count() == 0 && !autoRec) {
			h.say("AUTOMATION: no lane to erase");
			return;
		}
		keepLanes(h, "all lanes erased");
		autoRec = autoArmed = false;
		for (int i = 0; i < kAutoLanes; i++) {
			bank.lane[i].clear();
			recNew[i] = false;
			recFirst[i] = recLast[i] = -1;
			gliding[i] = false;
		}
		h.say("AUTOMATION: all lanes erased");
	}
	/// Automation held + the button under an encoder: loop, once, muted.
	void cycleLane(int encoder, int64_t tick, PlayHost& h) {
		int i = laneOfEncoder(h, encoder);
		if (i < 0 || !bank.lane[i].has()) {
			sayf(h, "AUTOMATION %d: no lane", encoder + 1);
			return;
		}
		AutoLane& l = bank.lane[i];
		if (l.muted) {
			l.muted = false;
			l.mode = AutoLane::Loop;
			sayf(h, "AUTOMATION %d: loop", encoder + 1);
		}
		else if (l.mode == AutoLane::Loop) {
			l.mode = AutoLane::Once;
			l.trig = tick;  // it plays now, once
			sayf(h, "AUTOMATION %d: once", encoder + 1);
		}
		else {
			l.muted = true;
			sayf(h, "AUTOMATION %d: muted", encoder + 1);
		}
	}
	/// Shift + Double: every lane twice as long, played twice.
	void doubleLanes(PlayHost& h) {
		int n = 0;
		for (const AutoLane& l : bank.lane)
			n += l.has() && 2 * l.length <= kPlayMaxTicks ? 1 : 0;
		if (n == 0) {
			h.say("DOUBLE: no lane to double");
			return;
		}
		keepLanes(h, "lanes doubled");
		for (int i = 0; i < kAutoLanes; i++) {
			AutoLane& l = bank.lane[i];
			if (!l.has() || 2 * l.length > kPlayMaxTicks)
				continue;
			if (2 * l.count() > AutoLane::kPoints)
				l.halve();
			int c = l.length / l.res;
			for (int p = 0; p < c; p++)
				l.points[c + p] = l.points[p];
			l.length *= 2;
			gliding[i] = false;
		}
		sayf(h, "DOUBLE: %d lane%s twice as long", n, n > 1 ? "s" : "");
	}
#ifdef PUSHRACK_APP
	/// (app) A lane made to last `ticks`, whole bars: the same curve, slower or faster. False: no lane there, or it is being written.
	bool stretchLane(int i, int ticks, PlayHost& h) {
		if (i < 0 || i >= kAutoLanes || !bank.lane[i].has() || autoRec || ticks <= 0 || ticks == bank.lane[i].length || ticks > kPlayMaxTicks)
			return false;
		int res = 1;
		while (res < 8 && ticks / res > AutoLane::kPoints)
			res *= 2;
		if (ticks / res > AutoLane::kPoints)
			return false;
		keepLanes(h, "lane stretched");
		const AutoLane& was = undoBank.lane[i];  // as it was, kept for Undo
		AutoLane& l = bank.lane[i];
		for (int p = 0; p < ticks / res; p++)
			l.points[p] = AutoLane::pack(was.valueAt(static_cast<int64_t>(p) * res * was.length / ticks));
		l.res = static_cast<uint8_t>(res);
		l.length = ticks;
		gliding[i] = false;
		h.say("AUTOMATION: its length changed");
		return true;
	}
	/// (app) A curve drawn with the mouse over the lane of `target`: `count` places (0..255) from place `from` of the kDrawn along
	/// its length, straight between them. No lane there: one of `ticks`, flat at `flat`, before. `first`: a new gesture, one Undo.
	static constexpr int kDrawn = 65;
	bool drawLane(int target, int ticks, float flat, int from, int count, const uint8_t* v, bool first, PlayHost& h) {
		if (autoRec || target < 0 || from < 0 || count < 1 || from + count > kDrawn || ticks <= 0 || ticks > kPlayMaxTicks)
			return false;
		int i = bank.find(target);
		if (first || i < 0 || !bank.lane[i].has())
			keepLanes(h, "lane drawn");
		if (i < 0)
			i = bank.alloc(target);
		if (i < 0) {
			h.say("AUTOMATION: no lane left");
			return false;
		}
		AutoLane& l = bank.lane[i];
		if (!l.has()) {
			int res = 1;
			while (res < 8 && ticks / res > AutoLane::kPoints)
				res *= 2;
			l.res = static_cast<uint8_t>(res);
			l.length = ticks;
			for (int p = 0; p < l.count() && p < AutoLane::kPoints; p++)
				l.points[p] = AutoLane::pack(flat);
		}
		const int n = l.count();
		for (int k = 0; k < count; k++) {
			const int to = (from + k) * n / (kDrawn - 1), at = k ? (from + k - 1) * n / (kDrawn - 1) : to;
			const float b = static_cast<float>(v[k]) / 255.f, a = k ? static_cast<float>(v[k - 1]) / 255.f : b;
			for (int p = at; p <= to && p < n; p++)
				l.points[p] = AutoLane::pack(to > at ? a + (b - a) * static_cast<float>(p - at) / static_cast<float>(to - at) : b);
		}
		gliding[i] = false;
		return true;
	}
#endif
	/// One-shot lanes start again (Play, a pattern change).
	void retrigger(int64_t tick) {
		for (AutoLane& l : bank.lane)
			if (l.has() && l.mode == AutoLane::Once)
				l.trig = tick;
	}

	// --- the note loop ----------------------------------------------------------------
	void releaseLoopPads(PlayHost& h) {
		for (int p = 0; p < push::kPadCount && playHeld; p++)
			if ((playHeld >> p) & 1)
				h.replay(push::PushEvent::padUp(p / push::kPadCols, p % push::kPadCols));
		playHeld = 0;
	}
	int recTime(int64_t tick) const {
		const NoteLoop& l = loops[slot];
		if (!recNewLoop)
			return l.position(tick);
		int64_t t = tick - recOrigin;
		return static_cast<int>(t < 0 ? 0 : t);
	}
	void startLoopRecording(int64_t tick, PlayHost& h) {
		// The first note IS the start of the loop, on every instrument: never
		// early, never late, and no dead time in front of it (on the grid when
		// Quantize records). The length is whole bars, so the loop keeps its
		// place against the bars pass after pass.
		int g = gridTicks(gridIndex);
		recOrigin = recQuant ? ((tick + g / 2) / g) * g : tick;
		recNotes = 0;
		keepLoop(h, slot, "loop recorded");
		loops[slot].clear();
		recording = recNewLoop = true;
		recArmed = false;
		recHeldPads = recDropped = 0;
		loopOn = true;
	}
	void recordPad(const push::PushEvent& e, int64_t tick) {
		NoteLoop& l = loops[slot];
		int p = e.row * push::kPadCols + e.col;
		uint64_t bit = uint64_t(1) << p;
		int limit = recNewLoop ? kPlayMaxTicks : l.length;
		int t = recTime(tick);
		if (e.type == push::PushEvent::Type::PadDown) {
			if (recQuant) {
				int g = gridTicks(gridIndex);
				t = ((t + g / 2) / g) * g;
				if (!recNewLoop)
					t %= limit;
			}
			// Room is kept for the release of every note being held.
			int held = 0;
			for (uint64_t m = recHeldPads; m; m &= m - 1)
				held++;
			if (t >= limit || l.count + held + 2 > NoteLoop::kEvents)
				return;
			if (recHeldPads & bit)
				l.add(t, p, false, 0);  // struck again without a release in between
			l.add(t, p, true, e.value, e.note);
			recNotes++;
			recHeldPads |= bit;
			recDownT[p] = static_cast<uint16_t>(t);
		}
		else if (recHeldPads & bit) {
			recHeldPads &= ~bit;
			if (recNewLoop && t <= recDownT[p])
				t = recDownT[p] + 1;  // the start was snapped past the release
			if (t >= limit)
				t = limit - 1;
			l.add(t, p, false, 0);
		}
	}
	/// A mark of the instrument at `tick`, while a pass records (else nothing).
	void recordAux(int padIndex, int value, int64_t tick) {
		if (!recording)
			return;
		NoteLoop& l = loops[slot];
		int limit = recNewLoop ? kPlayMaxTicks : l.length;
		int t = recTime(tick);
		if (t >= limit)
			t = limit - 1;
		int held = 0;
		for (uint64_t m = recHeldPads; m; m &= m - 1)
			held++;
		if (l.count + held + 1 > NoteLoop::kEvents)
			return;
		l.addAux(t, padIndex, value);
	}
	/// The length a new loop gets if the pass ends at `tick`, in bars: Fixed
	/// Length, else the bars up to the last note struck (a silence of Delete
	/// counts as a note), so the loop ends with the last note and not where
	/// Record was pressed. A pad still held lasts until `tick`, rounded to the
	/// nearest bar line (a chord held while Record is pressed a little late
	/// does not grow the loop by a bar).
	int closingBars(int64_t tick) const {
		int bars = fixedBars;
		if (bars <= 0) {
			const NoteLoop& l = loops[slot];
			int64_t last = -1;
			for (int i = 0; i < l.count; i++)
				if ((l.ev[i].aux() || l.ev[i].down()) && l.ev[i].t > last)
					last = l.ev[i].t;
			int64_t gone = tick - recOrigin;
			if (last < 0)
				last = gone - 1;  // nothing yet: the time gone by
			bars = static_cast<int>(last / meter::ticksPerBar()) + 1;
			int held = static_cast<int>((gone + meter::ticksPerBar() / 2) / meter::ticksPerBar());
			if (recHeldPads != 0 && held > bars)
				bars = held;
		}
		return bars < 1 ? 1 : (bars > playMaxBars() ? playMaxBars() : bars);
	}
	/// `upTo`: the last tick of the clock already behind us (a chord instrument
	/// catches up to there); the default is none.
	void finishLoop(int64_t tick, PlayHost& h, int64_t upTo = -1) {
		NoteLoop& l = loops[slot];
		recording = recArmed = false;
		if (!recNewLoop) {  // an overdub: the notes still held end here
			for (int p = 0; p < push::kPadCount; p++)
				if ((recHeldPads >> p) & 1)
					l.add(l.position(tick), p, false, 0);
			recHeldPads = 0;
			sayf(h, "RECORD: loop %d overdubbed", slot + 1);
			return;
		}
		int64_t ticks = tick - recOrigin;
		int bars = closingBars(tick);
		int length = bars * meter::ticksPerBar();
		// (lot 1212, longueurs) FREE: the loop ends where Record went off, on the
		// nearest sixteenth (Fixed Length still wins); not turned to the bars.
		const bool free = takeFree && fixedBars <= 0 && ticks > 0;
		if (free) {
			int64_t q = (ticks + kFreeGridTicks / 2) / kFreeGridTicks * kFreeGridTicks;
			length = static_cast<int>(q < kFreeGridTicks ? kFreeGridTicks : (q > kPlayMaxTicks ? kPlayMaxTicks : q));
		}
		int now = static_cast<int>(ticks < 0 ? 0 : (ticks >= length ? length - 1 : ticks));
		// What was played after the end is dropped, a note across it ends with it.
		int n = 0;
		uint64_t dropped = 0;
		for (int i = 0; i < l.count; i++) {
			NoteLoop::Event e = l.ev[i];
			uint64_t bit = uint64_t(1) << e.index();
			if (e.aux()) {
				if (e.t < length)
					l.ev[n++] = e;
				continue;
			}
			if (e.down()) {
				if (e.t >= length) {
					dropped |= bit;
					continue;
				}
				dropped &= ~bit;
			}
			else {
				if (dropped & bit)
					continue;
				if (e.t >= length)
					e.t = static_cast<uint16_t>(length - 1);
			}
			l.ev[n++] = e;
		}
		l.count = static_cast<int16_t>(n);
		for (int p = 0; p < push::kPadCount; p++)
			if (((recHeldPads & ~dropped) >> p) & 1)
				l.add(now > recDownT[p] ? now : (recDownT[p] + 1 < length ? recDownT[p] + 1 : length - 1), p, false, 0);
		recHeldPads = 0;
		recNewLoop = false;
		if (l.count == 0) {
			loops[slot] = undoLoop;  // nothing played: the slot stays as it was
			undoKind = UndoKind::None;
			h.say("RECORD: nothing played");
			return;
		}
		l.length = length;
		l.origin = static_cast<int32_t>(recOrigin % length);
		if (free)
			sayf(h, "RECORD: loop %d, %d steps", slot + 1, length / kFreeGridTicks);
		else if (!h.loopFromFirstNote()) {
			// Played against the bars: the loop is turned round so that it starts
			// on a bar line, each note where it fell in its bar. It then keeps its
			// place when the transport starts again, a patch is loaded or the
			// loop is quantized (the grid is the bars' grid).
			int o = static_cast<int>(meter::tickInBar(recOrigin));
			if (o > 0) {
				for (int i = 0; i < l.count; i++)
					l.ev[i].t = static_cast<uint16_t>((l.ev[i].t + o) % length);
				for (int i = 1; i < l.count; i++) {  // in time order again (stable, nothing allocated)
					NoteLoop::Event e = l.ev[i];
					int j = i;
					for (; j > 0 && l.ev[j - 1].t > e.t; j--)
						l.ev[j] = l.ev[j - 1];
					l.ev[j] = e;
				}
				l.origin = static_cast<int32_t>((recOrigin - o) % length);
			}
		}
		if (!free)
			sayf(h, "RECORD: loop %d, %d bar%s", slot + 1, bars, bars > 1 ? "s" : "");
		// Stopped after the last note: the loop is already that far into a later
		// pass, in its place against the bars. A chord instrument plays what
		// that pass holds so far, so the chord of the moment is there and not
		// one whole pass later; the others go on from where the pass is.
		if (h.loopFromFirstNote() && loopOn && upTo >= recOrigin + length) {
			int64_t pass = recOrigin + ((upTo - recOrigin) / length) * length;
			for (int64_t k = pass; k <= upTo; k++)
				playPosition(l.position(k), h);
		}
	}
	/// The events of the loop that plays at position `pos`: the releases and
	/// the rests first (a pad struck again sounds again), then the presses,
	/// then what grew a chord that was just struck.
	void playPosition(int pos, PlayHost& h) {
		const NoteLoop& l = loops[slot];
		replayPos = pos;
		for (int pass = 0; pass < 3; pass++)
			for (int i = 0; i < l.count; i++) {
				const NoteLoop::Event& e = l.ev[i];
				if (e.t != pos)
					continue;
				int p = e.index();
				uint64_t bit = uint64_t(1) << p;
				if (e.aux()) {
					if (pass != 1 && (e.vel == 0) == (pass == 0))
						h.replayAux(p, e.vel);
					continue;
				}
				if (pass == 2 || e.down() != (pass == 1))
					continue;
				if (e.down()) {
					if (recHeldPads & bit)
						continue;  // the hand is on this pad right now
					playHeld |= bit;
					push::PushEvent d = push::PushEvent::padDown(p / push::kPadCols, p % push::kPadCols, e.vel ? e.vel : 1);
					d.note = e.note;  // (clavier)
					h.replay(d);
				}
				else if (playHeld & bit) {
					playHeld &= ~bit;
					h.replay(push::PushEvent::padUp(p / push::kPadCols, p % push::kPadCols));
				}
			}
	}
	/// (reanalyse 4, manques) Shift + Record: the phrase the hands just played
	/// (Record off) becomes the loop of the slot, as if Record had been on:
	/// from its first note (after a bar of silence at least), its length the
	/// bars up to its last note (Fixed Length if set), turned round to start
	/// on a bar line. Undo takes the slot back.
	void captureLoop(bool running, int64_t tick, PlayHost& h) {
		int from = capture.phraseStart(tick);
		if (!running || from < 0) {
			h.say(running ? "CAPTURE: nothing played lately" : "CAPTURE: play, then Shift+Rec");
			return;
		}
		const CaptureRing::Ev& first = capture.at(from);
		startLoopRecording(first.tick, h);
		recOrigin = first.tick;  // the first note itself, never snapped back
		for (int i = from; i < capture.count; i++) {
			const CaptureRing::Ev& c = capture.at(i);
			push::PushEvent e = c.down ? push::PushEvent::padDown(c.pad / push::kPadCols, c.pad % push::kPadCols, c.vel ? c.vel : 1)
			                           : push::PushEvent::padUp(c.pad / push::kPadCols, c.pad % push::kPadCols);
			e.note = c.note;  // (clavier)
			recordPad(e, c.tick);
		}
		finishLoop(tick, h, lastTick);
		capture.clear();
		if (loops[slot].has())
			sayf(h, "CAPTURE: loop %d, %d bar%s", slot + 1, loops[slot].length / meter::ticksPerBar(), loops[slot].length > meter::ticksPerBar() ? "s" : "");
	}
	/// The Record button as a tap.
	void toggleRecord(bool running, int64_t tick, PlayHost& h) {
		if (recording)
			finishLoop(tick, h, lastTick);
		else if (recArmed) {
			recArmed = false;
			h.say("RECORD: off");
		}
		else if (!running)
			h.say("RECORD: press Play first");
		else if (loops[slot].has()) {  // the loop plays: what is played is added to it
			keepLoop(h, slot, "loop overdubbed");
			recording = true;
			recNewLoop = false;
			recHeldPads = recDropped = 0;
			loopOn = true;
			sayf(h, "RECORD: overdub loop %d", slot + 1);
		}
		else {
			recArmed = true;
			if (!h.loopFromFirstNote())
				sayf(h, "RECORD: play, loop %d starts", slot + 1);
			else if (fixedBars > 0)
				sayf(h, "RECORD: play a chord, %d bar%s", fixedBars, fixedBars > 1 ? "s" : "");
			else
				sayf(h, "RECORD: play a chord, Record = end");
		}
	}
	void chooseLoop(int s, bool running, PlayHost& h) {
		if (deleteHeld) {
			if (!loops[s].has()) {
				sayf(h, "LOOP %d: empty", s + 1);
				return;
			}
			if (recording && s == slot)
				recording = recNewLoop = false;
			keepLoop(h, s, "loop cleared");
			if (s == slot)
				releaseLoopPads(h);
			loops[s].clear();
			sayf(h, "LOOP %d: cleared", s + 1);
			return;
		}
		if (recording) {
			h.say("RECORD: stop it first");
			return;
		}
		if (s == slot && pendingSlot < 0) {
			loopOn = !loopOn;
			if (!loopOn)
				releaseLoopPads(h);
			sayf(h, "LOOP %d: %s", s + 1, !loops[s].has() ? "empty" : loopOn ? "plays" : "stopped");
			return;
		}
		if (running && loopOn && loops[slot].has()) {
			pendingSlot = s == slot ? -1 : s;
			sayf(h, "LOOP %d: at next bar", s + 1);
		}
		else {
			releaseLoopPads(h);
			slot = s;
			pendingSlot = -1;
			loopOn = true;
			sayf(h, "LOOP %d: %s", s + 1, loops[s].has() ? "plays" : "empty");
		}
	}
	/// The Session page: loop `s` plays. Not a toggle (the pad of the loop that
	/// plays asks for stopLoop() instead). `now`: on the bar line already (a
	/// whole-rack scene on the bar); otherwise the loop that plays ends its bar
	/// first, as with the scene button.
	void launchLoop(int s, bool running, bool now, PlayHost& h) {
		if (s < 0 || s >= kLoops || recording)
			return;
		if (s == slot && loopOn) {
			pendingSlot = -1;  // changed my mind
			return;
		}
		if (!now && running && loopOn && loops[slot].has())
			pendingSlot = s;
		else {
			releaseLoopPads(h);
			slot = s;
			pendingSlot = -1;
			loopOn = true;
			restartLoop = now;  // a scene on the bar: from its first chord (loopFromFirstNote)
		}
	}
	void stopLoop(PlayHost& h) {
		pendingSlot = -1;
		if (recording)
			return;
		if (loopOn) {
			loopOn = false;
			releaseLoopPads(h);
		}
	}
	/// What the Session page shows of the loops.
	int loopPlaying() const { return loopOn && loops[slot].has() ? slot : -1; }
	uint32_t loopsUsed() const {
		uint32_t mask = 0;
		for (int s = 0; s < kLoops; s++)
			mask |= loops[s].has() ? 1u << s : 0u;
		return mask;
	}
	void quantizeLoop(PlayHost& h) {
		if (!loops[slot].has()) {
			h.say("QUANTIZE: no loop here");
			return;
		}
		keepLoop(h, slot, "loop quantized");
		releaseLoopPads(h);
		// A loop that starts on its first chord may start off the grid: the whole
		// loop moves to the grid first, so its first chord stays its first.
		int g = gridTicks(gridIndex);
		NoteLoop& ql = loops[slot];
		if (ql.origin % g != 0)
			ql.origin = static_cast<int32_t>((((ql.origin + g / 2) / g) * g) % ql.length);
		loops[slot].quantize(gridTicks(gridIndex));
		sayf(h, "QUANTIZE: loop %d to %s", slot + 1, kRepeatRateNames[gridIndex]);
	}
	void doubleLoop(PlayHost& h) {
		NoteLoop& l = loops[slot];
		if (!l.has()) {
			h.say("DOUBLE: no loop here");
			return;
		}
		if (2 * l.length > kPlayMaxTicks || 2 * l.count > NoteLoop::kEvents) {
			h.say("DOUBLE: the loop is too long");
			return;
		}
		keepLoop(h, slot, "loop doubled");
		l.makeDouble();
		sayf(h, "DOUBLE: loop %d, %d bars", slot + 1, l.length / meter::ticksPerBar());
	}

	// --- events -------------------------------------------------------------------------
	/// Every Push event of the instrument, before it. True: the event was ours,
	/// the instrument does not get it.
	bool onEvent(const push::PushEvent& e, bool shift, bool running, int64_t tick, PlayHost& h) {
		using T = push::PushEvent::Type;
		RecordMode mode = h.recordMode();
		switch (e.type) {
			case T::Button:
				if (e.down)
					handGraceAll();  // (r4) a button's change goes through (Undo, Browse...)
				switch (e.button) {
					case push::Button::Delete:
						deleteHeld = e.down;
						return false;
					case push::Button::Automation:
						if (e.down) {
							autoHeld = true;
							autoUsed = true;
							if (deleteHeld)
								eraseAll(h);
							else if (autoRec || autoArmed)
								toggleAuto(running, tick, h);
							else
								autoUsed = false;  // a tap arms at the release, unless a lane button comes first
						}
						else {
							autoHeld = false;
							if (!autoUsed)
								toggleAuto(running, tick, h);
						}
						return true;
					case push::Button::FixedLength:
						fixedHeld = e.down;
						return false;  // the step machines read it too (+ step = last step)
					case push::Button::Record:
						// (lot 1212, longueurs) Fixed Length + Record: takes FREE / to the bar.
						if (e.down && fixedHeld) {
							takeFree = !takeFree;
							takeFreeTaken = true;
							h.say(takeFree ? "TAKES: FREE, end at Record" : "TAKES: to the bar");
							return true;
						}
						if (!e.down && takeFreeTaken) {
							takeFreeTaken = false;
							return true;
						}
						if ((mode == RecordMode::Own || h.recordOwnNow()) && !(capTaken && !e.down))  // (lot 2012) a CAPTURE's release stays here
							return false;
						if (mode == RecordMode::None) {
							if (e.down)
								h.say("RECORD: nothing to record here");
							return true;
						}
						// (reanalyse 4, manques) Shift + Record = CAPTURE: what the hands
						// just played becomes the loop, without Record pressed before.
						if (e.down && shift && !recording && !recArmed) {
							captureLoop(running, tick, h);
							capTaken = true;
							return true;
						}
						if (!e.down && capTaken) {
							capTaken = false;
							return true;
						}
						if (e.down) {
							recHeld = true;
							recUsed = true;
							if (recording || recArmed)
								toggleRecord(running, tick, h);
							else
								recUsed = false;  // a tap arms at the release, unless a scene button comes first
						}
						else {
							recHeld = false;
							if (!recUsed)
								toggleRecord(running, tick, h);
						}
						return true;
					case push::Button::Quantize:
						if (mode == RecordMode::Loop && h.quantizeOwnNow() && !quantHeld)
							return false;  // (lot 0812I, gestes2) the instrument's own (its release too)
						if (mode != RecordMode::Loop)
							return mode == RecordMode::None;
						if (e.down) {
							quantHeld = true;
							quantUsed = false;
						}
						else {
							quantHeld = false;
							if (!quantUsed)
								quantizeLoop(h);
						}
						return true;
					case push::Button::Double:
						if (shift) {
							if (e.down)
								doubleLanes(h);
							return true;
						}
						if (mode != RecordMode::Loop)
							return mode == RecordMode::None;
						if (e.down)
							doubleLoop(h);
						return true;
					case push::Button::Undo:
						// (corrjeu, 24/12) The press said whose it is; its release follows it.
						if (e.down) {
							undoFollow(h);
							undoDownOurs = undoTakes(h, shift);
							if (undoDownOurs)
								undoStep(h, shift);
							else
								place.pressed(shift);
						}
						return undoDownOurs;
					default:
						return false;
				}
			case T::SceneButton: {
				uint8_t bit = static_cast<uint8_t>(1u << (e.index & 7));
				if (!e.down) {
					bool ours = (sceneTaken & bit) != 0;
					sceneTaken = static_cast<uint8_t>(sceneTaken & ~bit);
					return ours;
				}
				int i = e.index & 7;
				if (fixedHeld) {
					int bars = shift && i == push::kSceneButtons - 1 ? kFixedBarsShift : kFixedBars[i];
					fixedBars = fixedBars == bars ? 0 : bars;
					if (fixedBars && mode != RecordMode::Loop && !h.fixedLengthOwn())  // (lot 0812C, gestes, E5) what it sets here
						sayf(h, "FIXED LENGTH: %d bar%s (automation)", fixedBars, fixedBars > 1 ? "s" : "");
					else if (fixedBars)
						sayf(h, "FIXED LENGTH: %d bar%s", fixedBars, fixedBars > 1 ? "s" : "");
					else
						h.say("FIXED LENGTH: free (the gesture)");
				}
				else if (quantHeld && mode == RecordMode::Loop) {
					quantUsed = true;
					if (gridIndex == i && recQuant) {
						recQuant = false;
						sayf(h, "QUANTIZE: grid %s, record free", kRepeatRateNames[i]);
					}
					else {
						gridIndex = i;
						recQuant = true;
						sayf(h, "QUANTIZE: grid %s, record too", kRepeatRateNames[i]);
					}
				}
				else if (mode == RecordMode::Loop && (recHeld || h.loopOnScenes())) {
					recUsed = true;
					chooseLoop(i, running, h);
				}
				else
					return false;
				sceneTaken |= bit;
				return true;
			}
			case T::LowerButton: {
				uint8_t bit = static_cast<uint8_t>(1u << (e.index & 7));
				if (!e.down) {
					bool ours = (lowerTaken & bit) != 0;
					lowerTaken = static_cast<uint8_t>(lowerTaken & ~bit);
					return ours;
				}
				if (!autoHeld)
					return false;
				autoUsed = true;
				cycleLane(e.index & 7, tick, h);
				lowerTaken |= bit;
				return true;
			}
			case T::EncoderTouch: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					return false;
				touch[i] = e.down ? kTouchHeld : kTouchSeconds;
				handGrace(i);  // (r4) the finger takes the value as it is (a double tap may reset it)
				if (e.down && deleteHeld) {
					int l = laneOfEncoder(h, i);
					if (l >= 0)
						eraseLane(l, h);
				}
				else if (e.down) {
					gestureKept[i] = false;  // a new gesture: its first turn is kept for Undo
					// (2026-11-05, live) CONCERT MODE: no reset while the clock runs.
					bool guarded = running && core::Registry::get().transport.concert.load(std::memory_order_relaxed);
					if (!guarded && !tapTurned[i] && time - tapAt[i] <= kDoubleTapSeconds && resetEncoder(i, h))
						tapAt[i] = -1e9;
					else {
						tapAt[i] = time;
						tapTurned[i] = false;
					}
				}
				return false;
			}
			case T::Encoder: {
				int i = static_cast<int>(e.encoder);
				if (i >= push::kEncoders)
					return false;
				if (deleteHeld) {
					int l = laneOfEncoder(h, i);
					if (l >= 0) {
						eraseLane(l, h);
						return true;  // the turn erased: it does not move the knob too
					}
				}
				tapTurned[i] = true;
				handGrace(i);  // (r4) the hand moves it: read again after the turn
				// Undo: the value before the gesture (a touch, or with no touch
				// sensor a turn after a pause), before the instrument moves it.
				if (touch[i] < kTouchHeld * 0.5f && touch[i] <= 0.f)
					gestureKept[i] = false;
				if (!gestureKept[i] && !h.turnsLink() && !autoRec && !autoArmed && !deleteHeld) {  // (a pass being written: Undo is the pass; Delete + turn is not a move)
					turnDone(h);
					turn.target = h.autoTarget(i);
					turn.on = turn.target >= 0;
					turn.encoder = i;
					if (turn.on) {
						turn.was = h.autoRead(turn.target);
						turn.stamp = h.undoStamp();
					}
					gestureKept[i] = true;
				}
				if (touch[i] < kTouchHeld * 0.5f)
					touch[i] = kTouchSeconds;  // no touch sensor (virtual Push): the turn is the hand
				return false;
			}
			case T::PadDown:
			case T::PadUp:
				if (mode != RecordMode::Loop || (e.note < 0 && !h.loopPad(e.row, e.col)))
					return false;
				if (e.type == T::PadDown && recArmed && !recording && running)
					startLoopRecording(tick, h);
				if (recording)
					recordPad(e, tick);
				else if (running)
					capture.keep(e, tick);  // (reanalyse 4) for CAPTURE (Shift + Record)
				return false;
			case T::Pedal:
				if (e.index == 0) {
					// Pedal 1: the latch of the instrument, while the foot is down.
					int latch = h.latchState();
					if (latch < 0)
						return true;
					if (e.down && latch == 0) {
						h.latchToggle();
						pedalLatched = true;
					}
					else if (!e.down && pedalLatched) {
						pedalLatched = false;
						if (h.latchState() == 1)
							h.latchToggle();
					}
				}
				return true;
			default:
				return false;
		}
	}

	/// The Push went to another instrument: nothing stays held. What plays goes on.
	void onFocusLost(PlayHost& h) {
		deleteHeld = autoHeld = fixedHeld = recHeld = quantHeld = false;
		sceneTaken = lowerTaken = 0;
		for (float& t : touch)
			t = 0.f;
		if (pedalLatched) {
			pedalLatched = false;
			if (h.latchState() == 1)
				h.latchToggle();
		}
	}

	// --- clock ----------------------------------------------------------------------------
	void onTransportReset() {
		// Play starts everything from its first bar.
		for (AutoLane& l : bank.lane) {
			l.origin = 0;
			l.trig = 0;
		}
		for (NoteLoop& l : loops)
			l.origin = 0;
		lastPattern = -1;
	}

	/// The transport stopped: what was being recorded ends, the loop lets go of its notes.
	void onStop(PlayHost& h) {
		if (autoRec)
			finishAuto(lastTick + 1, h);
		if (recording)
			finishLoop(lastTick + 1, h);
		recArmed = false;
		releaseLoopPads(h);
		for (bool& g : gliding)
			g = false;
	}

	/// One 24 ppqn tick, before the instrument's own.
	void onTick(int64_t tick, PlayHost& h) {
		lastTick = tick;
		samplesPerTick = samplesSinceTick;
		samplesSinceTick = 0;
		bool bar = meter::isBarLine(tick);

		// Automation.
		if (bar && autoArmed)
			startAuto(tick, h);
		if (autoRec && tick - recStart >= passMaxTicks())
			finishAuto(tick, h);
		int pattern = h.pattern();
		if (pattern != lastPattern) {
			if (lastPattern >= 0 || tick == 0)
				retrigger(tick);
			lastPattern = pattern;
		}
		if (autoRec)
			recordTick(tick, h);
		for (int i = 0; i < kAutoLanes; i++) {
			AutoLane& l = bank.lane[i];
			gliding[i] = false;
			const bool waits = l.waits();
			l.waited();
			if (!l.has() || l.muted || waits || l.done(tick) || handOn(h, l.target))
				continue;
			float now = l.at(tick), next = l.at(tick + 1);
			h.autoWrite(l.target, now);
			if (next != now && samplesPerTick > 1 && !l.done(tick + 1)) {
				gliding[i] = true;
				glideOut[i] = now;
				glideGoal[i] = next;
				glideStep[i] = (next - now) / static_cast<float>(samplesPerTick);
			}
		}

		// The note loop.
		if (recording && recNewLoop && tick - recOrigin >= passMaxTicks())
			finishLoop(tick, h, tick - 1);
		if (bar && pendingSlot >= 0) {
			releaseLoopPads(h);
			slot = pendingSlot;
			pendingSlot = -1;
			loopOn = true;
			restartLoop = true;
		}
		NoteLoop& l = loops[slot];
		if (restartLoop) {
			restartLoop = false;
			if (h.loopFromFirstNote() && l.has() && !recording)
				l.origin = static_cast<int32_t>(tick % l.length);
		}
		if (!loopOn || !l.has() || (recording && recNewLoop))
			return;
		playPosition(l.position(tick), h);
	}

	/// Every sample: the hands leave the encoders, the lanes glide between two ticks.
	void advance(float seconds, PlayHost& h) {
		time += seconds;
		samplesSinceTick++;
		bool held = false;
		for (float& t : touch) {
			if (t > 0.f && t < kTouchHeld * 0.5f)
				t -= seconds;
			held |= t >= kTouchHeld * 0.5f;
		}
		if (held)
			holdHands(h);
		else
			std::fill_n(handTarget, push::kEncoders, -1);
		// With no automation gliding, skip the per-lane checks.
		static constexpr bool still[kAutoLanes] = {};
		if (std::memcmp(gliding, still, sizeof(gliding)) == 0)
			return;
		for (int i = 0; i < kAutoLanes; i++) {
			if (!gliding[i])
				continue;
			if (bank.lane[i].waits()) {
				gliding[i] = false;
				continue;
			}
			float v = glideOut[i] + glideStep[i];
			if ((glideStep[i] > 0.f && v >= glideGoal[i]) || (glideStep[i] < 0.f && v <= glideGoal[i])) {
				v = glideGoal[i];
				gliding[i] = false;
			}
			glideOut[i] = v;
			h.autoWrite(bank.lane[i].target, v);
		}
	}

	/// THE FINGER WINS: what encoder `e` turns may move freely for a moment
	/// (the hand or a button moved it); then it is read again.
	void handGrace(int e) {
		if (e < 0 || e >= push::kEncoders)
			return;
		handTarget[e] = -1;
		handFree[e] = time + kHandGraceSeconds;
	}
	void handGraceAll() {
		for (int e = 0; e < push::kEncoders; e++)
			handGrace(e);
	}
	/// Every sample (advance()): an encoder held whose target moved without
	/// the hand gets the hand's value back.
	void holdHands(PlayHost& h) {
		for (int e = 0; e < push::kEncoders; e++) {
			if (touch[e] < kTouchHeld * 0.5f) {
				handTarget[e] = -1;
				continue;
			}
			int target = h.autoTarget(e);
			if (target < 0) {
				handTarget[e] = -1;
				continue;
			}
			float v = h.autoRead(target);
			if (target != handTarget[e] || time < handFree[e] || !std::isfinite(handValue[e])) {
				handTarget[e] = target;
				handValue[e] = v;
				continue;
			}
			if (std::fabs(v - handValue[e]) > 1e-4f) {
				h.autoWrite(target, handValue[e]);
				handKept++;
				if (time - handSaidAt > 1.0) {
					handSaidAt = time;
					char name[16];
					h.autoName(target, name, sizeof(name));
					sayf(h, "%.10s held: hand kept", name);
				}
			}
		}
	}

	// --- display ----------------------------------------------------------------------------
	bool blink() const { return std::fmod(time, 0.5) < 0.25; }

	void loopLeds(Canvas& cv) const {
		using push::ButtonColor;
		using push::Led;
		for (int s = 0; s < kLoops; s++) {
			if (s == slot && recording)
				cv.setScene(s, ButtonColor::Red, blink() ? Led::Full : Led::Dim);
			else if (s == slot && recArmed)
				cv.setScene(s, ButtonColor::Red, Led::Blink);
			else if (s == pendingSlot)
				cv.setScene(s, ButtonColor::Green, Led::Blink);
			else if (s == slot)
				cv.setScene(s, loops[s].has() && loopOn ? ButtonColor::Green : ButtonColor::Yellow, loops[s].has() && loopOn ? Led::Full : Led::Dim);
			else
				cv.setScene(s, loops[s].has() ? ButtonColor::Amber : ButtonColor::Off, Led::Dim);
		}
	}
	void loopNames(Legend& l) const {
		char name[9];
		for (int s = 0; s < kLoops; s++) {
			std::snprintf(name, sizeof(name), "LOOP %d", s + 1);
			const NoteLoop& n = loops[s];
			if (s == slot && recording)
				l.setScene(s, name, "REC");
			else if (!n.has())
				l.setScene(s, name, s == slot ? "here" : "empty");
			else if (s == slot && loopOn)
				l.setSceneF(s, name, "play %d", n.length / meter::ticksPerBar());
			else
				l.setSceneF(s, name, "%d bar", n.length / meter::ticksPerBar());
		}
	}

	/// After the instrument drew its view: the five buttons, the marks beside
	/// the names of the automated encoders (on display line `nameLine`), what
	/// is being recorded, and what a held button offers. `covered`: Select or
	/// Shift has a legend over the lines.
	void draw(Canvas& cv, bool shift, bool covered, int nameLine, const PlayHost& h) const {
		using push::Button;
		using push::Led;
		RecordMode mode = h.recordMode();
		bool autoCan = automates(h);
		int lanes = bank.count();
		cv.setButton(Button::Automation, !autoCan ? Led::Off : autoRec ? (blink() ? Led::Full : Led::Off) : autoArmed ? Led::Blink
		                               : autoHeld || lanes > 0 ? Led::Full : Led::Dim);
		if (autoCan || mode != RecordMode::None)
			cv.setButton(Button::FixedLength, fixedHeld || fixedBars > 0 ? Led::Full : Led::Dim);
		if (mode == RecordMode::Loop) {
			if (!h.recordOwnNow())
				cv.setButton(Button::Record, recording ? (blink() ? Led::Full : Led::Off) : recArmed ? Led::Blink
				                           : recHeld || (loopOn && loops[slot].has()) ? Led::Full : Led::Dim);
			if (!h.quantizeOwnNow())  // (lot 0812I, gestes2) CANOPEE in Clip lights its own
				cv.setButton(Button::Quantize, quantHeld || recQuant ? Led::Full : Led::Dim);
			cv.setButton(Button::Double, loops[slot].has() && 2 * loops[slot].length <= kPlayMaxTicks ? Led::Dim : Led::Off);
			if (h.loopOnScenes())
				loopLeds(cv);
		}
		if (shift && lanes > 0)
			cv.setButton(Button::Double, Led::Dim);
		if (undoIsOurs(h))
			cv.setButton(Button::Undo, Led::Dim);

		// A held button says what it offers.
		Legend l;
		char name[9];
		if (fixedHeld) {
			for (int s = 0; s < push::kSceneButtons; s++) {
				int bars = shift && s == push::kSceneButtons - 1 ? kFixedBarsShift : kFixedBars[s];
				std::snprintf(name, sizeof(name), "%d BAR%s", bars, bars > 1 ? "S" : "");
				l.setScene(s, name, bars == fixedBars ? "on" : "");
			}
			l.setHint(takeFree ? "FIXED LEN + scene = bars  + step = last  + Rec = takes to bar" : "FIXED LEN + scene = bars  + step = last  + Rec = FREE takes");
		}
		else if (quantHeld && mode == RecordMode::Loop) {
			for (int s = 0; s < push::kSceneButtons; s++)
				l.setScene(s, kRepeatRateNames[s], s == gridIndex ? (recQuant ? "rec" : "on") : "");
			l.setHint("QUANTIZE + scene = grid; notes snap while recording (again = free)");
		}
		else if (recHeld && mode == RecordMode::Loop) {
			loopNames(l);
			loopLeds(cv);
			l.setHint("RECORD + scene = loop (again = stop it)   Delete + that = clear");
		}
		else if (autoHeld && autoCan) {
			for (int e = 0; e < push::kEncoders; e++) {
				int i = laneOfEncoder(h, e);
				if (i < 0 || !bank.lane[i].has()) {
					if (h.autoTarget(e) >= 0)
						l.setLower(e, "-");
					continue;
				}
				const AutoLane& a = bank.lane[i];
				l.setLowerF(e, a.muted ? "MUTED" : a.mode == AutoLane::Once ? "ONCE" : "LOOP", "%d bar", a.length / meter::ticksPerBar());
			}
			l.setHint("+ button under an encoder = loop / once / muted   Delete + this: all");
		}
		if (!l.empty()) {
			drawLegend(cv, l, false);
			return;
		}
		if (covered)
			return;

		// The marks: * a lane, > a lane played once, - a muted lane, R being written.
		if (nameLine >= 0 && nameLine < 3)
			for (int e = 0; e < push::kEncoders; e++) {
				int i = laneOfEncoder(h, e);
				if (i < 0)
					continue;
				const AutoLane& a = bank.lane[i];
				bool writing = autoRec && recFirst[i] >= 0 && touch[e] > 0.f;
				if (!a.has() && !writing)
					continue;
				cv.lines[nameLine][push::displayColumnOffset(e) + push::kDisplayColumnWidth - 1] =
					writing ? 'R' : a.muted ? '-' : a.mode == AutoLane::Once ? '>' : '*';
			}
		char buf[push::kDisplayBlockWidth + 1];
		buf[0] = 0;
		if (recording && recNewLoop) {
			// The bar being recorded; with Fixed Length the bars still to come,
			// else the length the loop gets if Record is pressed now.
			int64_t in = lastTick - recOrigin;
			int barNow = static_cast<int>((in < 0 ? 0 : in) / meter::ticksPerBar()) + 1;
			if (fixedBars > 0)
				std::snprintf(buf, sizeof(buf), "REC %d/%d left %d", barNow, fixedBars, fixedBars - barNow);
			else
				std::snprintf(buf, sizeof(buf), "REC %d, stop=%d bar", barNow, closingBars(lastTick + 1));
		}
		else if (recording)
			std::snprintf(buf, sizeof(buf), "OVERDUB LOOP %d", slot + 1);
		else if (recArmed)
			std::snprintf(buf, sizeof(buf), h.loopFromFirstNote() ? "REC: play a chord" : "REC: play a note");
		else if (autoRec && fixedBars > 0)
			std::snprintf(buf, sizeof(buf), "AUTO REC %d/%d", static_cast<int>((lastTick - recStart) / meter::ticksPerBar()) + 1, fixedBars);
		else if (autoRec)
			std::snprintf(buf, sizeof(buf), "AUTO REC bar %d", static_cast<int>((lastTick - recStart) / meter::ticksPerBar()) + 1);
		else if (autoArmed)
			std::snprintf(buf, sizeof(buf), "AUTO: next bar");
		if (buf[0])
			cv.setBlock(0, 3, buf);
	}

	// --- persistence --------------------------------------------------------------------------
	// One line of text: "pw1 F<bars> G<grid> Q<0|1> S<slot> O<0|1>", then a
	// group per lane, "L<target>,<length>,<res>,<mode>,<muted>:" and four
	// hexadecimal digits per point, and a group per loop,
	// "N<slot>,<length>:" and eight digits per event. Not for the audio thread.
	static void hex(std::string& out, uint32_t v, int digits) {
		static const char kHex[] = "0123456789abcdef";
		for (int d = digits - 1; d >= 0; d--)
			out.push_back(kHex[(v >> (4 * d)) & 15]);
	}
	static int digit(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
	static bool unhex(const char*& p, int digits, uint32_t& v) {
		v = 0;
		for (int d = 0; d < digits; d++) {
			int x = digit(p[d]);
			if (x < 0)
				return false;
			v = v * 16 + static_cast<uint32_t>(x);
		}
		p += digits;
		return true;
	}
	bool anything() const {
		if (bank.count() > 0 || fixedBars != 0 || gridIndex != 4 || recQuant || slot != 0 || !loopOn || takeFree)
			return true;
		for (const NoteLoop& l : loops)
			if (l.has())
				return true;
		return false;
	}
	void save(std::string& out) const {
		char buf[64];
		std::snprintf(buf, sizeof(buf), "pw1 F%d G%d Q%d S%d O%d", fixedBars, gridIndex, recQuant ? 1 : 0, slot, loopOn ? 1 : 0);
		out = buf;
		if (takeFree)
			out += " T1";  // (lot 1212, longueurs) absent = to the bar, as before
		for (const AutoLane& l : bank.lane) {
			if (!l.has())
				continue;
			std::snprintf(buf, sizeof(buf), " L%d,%d,%d,%d,%d:", l.target, l.length, l.res, l.mode, l.muted ? 1 : 0);
			out += buf;
			for (int p = 0; p < l.count(); p++)
				hex(out, l.points[p], 4);
		}
		for (int s = 0; s < kLoops; s++) {
			const NoteLoop& l = loops[s];
			if (!l.has())
				continue;
			// (lot 1212, longueurs) A loop of FREE length (not whole bars) says its origin.
			if (l.length % kTicksPerWhole != 0)
				std::snprintf(buf, sizeof(buf), " N%d,%d,%d:", s, l.length, l.origin);
			else
				std::snprintf(buf, sizeof(buf), " N%d,%d:", s, l.length);
			out += buf;
			for (int i = 0; i < l.count; i++) {
				hex(out, l.ev[i].t, 4);
				hex(out, l.ev[i].pad, 2);
				hex(out, l.ev[i].vel, 2);
			}
			// (clavier) The notes a MIDI keyboard played as they are, an event each (ff = the pad's).
			bool own = false;
			for (int i = 0; i < l.count; i++)
				own = own || l.ev[i].note >= 0;
			if (own) {
				std::snprintf(buf, sizeof(buf), " K%d:", s);
				out += buf;
				for (int i = 0; i < l.count; i++)
					hex(out, static_cast<uint8_t>(l.ev[i].note), 2);
			}
		}
	}
	/// (an2212 robot) Nothing recorded, the grid of a new module (a patch without "pushPlay", Initialize).
	void loadNone() { load("pw1 F0 G4 Q0 S0 O1"); }
	/// False when the text is not ours (nothing is changed then).
	bool load(const char* text) {
		if (!text || std::strncmp(text, "pw1 ", 4) != 0)
			return false;
		int f = 0, g = 4, q = 0, s = 0, o = 1;
		if (std::sscanf(text, "pw1 F%d G%d Q%d S%d O%d", &f, &g, &q, &s, &o) != 5)
			return false;
		for (AutoLane& l : bank.lane)
			l.clear();
		for (NoteLoop& l : loops)
			l.clear();
		fixedBars = f < 0 || f > kPlayMaxBars ? 0 : f;
		takeFree = false;
		gridIndex = g & 7;
		recQuant = q != 0;
		slot = s < 0 || s >= kLoops ? 0 : s;
		loopOn = o != 0;
		autoArmed = autoRec = recArmed = recording = recNewLoop = false;
		restartLoop = false;
		pendingSlot = -1;
		playHeld = 0;
		undoKind = UndoKind::None;
		int next = 0;
		for (const char* p = std::strchr(text, ' '); p; p = std::strchr(p, ' ')) {
			p++;
			if (*p == 'L') {
				int target, length, res, mode, muted, used = 0;
				if (std::sscanf(p, "L%d,%d,%d,%d,%d:%n", &target, &length, &res, &mode, &muted, &used) != 5 || used == 0)
					continue;
				bool ok = next < kAutoLanes && target >= 0 && (res == 1 || res == 2 || res == 4 || res == 8)
				       && length > 0 && length <= kPlayMaxTicks && length % kFreeGridTicks == 0 && length / res <= AutoLane::kPoints;
				if (!ok)
					continue;
				AutoLane& l = bank.lane[next];
				const char* d = p + used;
				int n = length / res;
				bool good = true;
				for (int i = 0; i < n && good; i++) {
					uint32_t v;
					good = unhex(d, 4, v);
					l.points[i] = static_cast<uint16_t>(v);
				}
				if (!good)
					continue;
				l.target = static_cast<int32_t>(target);
				l.length = length;
				l.res = static_cast<uint8_t>(res);
				l.mode = mode == AutoLane::Once ? AutoLane::Once : AutoLane::Loop;
				l.muted = muted != 0;
				next++;
			}
			else if (*p == 'T')
				takeFree = p[1] == '1';
			else if (*p == 'K') {  // (clavier) after the loop it is of
				int index, used = 0;
				if (std::sscanf(p, "K%d:%n", &index, &used) != 1 || used == 0 || index < 0 || index >= kLoops)
					continue;
				const char* d = p + used;
				uint32_t n;
				for (int i = 0; i < loops[index].count && unhex(d, 2, n); i++)
					loops[index].ev[i].note = static_cast<int8_t>(n < 128 ? static_cast<int>(n) : -1);
			}
			else if (*p == 'N') {
				int index, length, origin = 0, used = 0;
				// (lot 1212, longueurs) "N<s>,<len>,<origin>:" a loop of FREE length
				// (sixteenths), else "N<s>,<len>:" whole bars as before.
				bool freeLen = std::sscanf(p, "N%d,%d,%d:%n", &index, &length, &origin, &used) == 3 && used > 0;
				if (!freeLen && (std::sscanf(p, "N%d,%d:%n", &index, &length, &used) != 2 || used == 0))
					continue;
				if (index < 0 || index >= kLoops || length <= 0 || length > kPlayMaxTicks || length % (freeLen ? kFreeGridTicks : kTicksPerWhole) != 0)
					continue;
				NoteLoop& l = loops[index];
				l.origin = freeLen ? static_cast<int32_t>(((origin % length) + length) % length) : 0;
				const char* d = p + used;
				while (l.count < NoteLoop::kEvents) {
					uint32_t t, pad, vel;
					if (!unhex(d, 4, t) || !unhex(d, 2, pad) || !unhex(d, 2, vel))
						break;
					if (static_cast<int>(t) >= length)
						continue;
					if (pad & 0x40)
						l.addAux(static_cast<int>(t), static_cast<int>(pad & 0x3F), static_cast<int>(vel));
					else
						l.add(static_cast<int>(t), static_cast<int>(pad & 0x3F), (pad & 0x80) != 0, static_cast<int>(vel));
				}
				l.length = l.count > 0 ? length : 0;
			}
		}
		return true;
	}
	/// A lane as older patches hold it (Push Knobs: one value per tick).
	bool importLane(int target, int lengthTicks, const float* perTick, bool muted) {
		if (lengthTicks <= 0 || lengthTicks > AutoLane::kPoints || lengthTicks % kTicksPerWhole != 0 || bank.find(target) >= 0)
			return false;
		int i = bank.alloc(target);
		if (i < 0)
			return false;
		AutoLane& l = bank.lane[i];
		for (int t = 0; t < lengthTicks; t++)
			l.points[t] = AutoLane::pack(perTick[t]);
		l.length = lengthTicks;
		l.muted = muted;
		return true;
	}
};

}  // namespace core
