#pragma once
// (freeze, 22/11) FREEZE: a machine plays a tape of itself and stops computing
// its voices and its effects. Pure C++17, no Rack header (tests/test_freeze.cpp).
//
// The whole rack asked 1.6 cores (RAPPORT_PERF_cpu.md), the big machines 21 to
// 28 % each, for their synthesis itself. FREEZE takes that away without
// changing the sound:
//   * asked (Select + Record on the Push, FREEZE in the module's menu), the
//     machine wants a tape: allocated off the audio thread (FreezeWorker, or
//     service() in the tests), never in process();
//   * from Core's next downbeat it records, while it plays as ever, the length
//     of its loop (its scene's pattern in whole bars, kMaxBars at most) of all
//     it gives out: its cabled outputs, what it hands to Core with no cable
//     (the mix, the sends to the buses A-D) and what the machine taps itself
//     (FORET's kick on the side-chain bus): one "channel" each;
//   * then it plays the tape back, put back at its start on each cycle's tick
//     of Core, and the machine does not compute its engine (engineOff()); its
//     sequencer goes on (cheap), to start again at the right place;
//   * any change that would change the sound thaws it (thaw(why)): a fade of
//     kFadeSeconds from the tape to the engine, no click, no gap. The engine
//     takes up from where it stopped: tails ring again from the engine;
//   * the loop's seam: the tape holds kSeamSeconds more than the loop (the
//     machine still live at the start of the second cycle), and each later
//     cycle starts on that continuation, faded into the loop's start. A
//     sample where both are the same is that sample (a loop that repeats to
//     the bit is replayed to the bit).
// What the machine received (the side-chain bus, an audio input), its drift,
// its chance and its free LFOs are in the tape: they repeat with the loop.
#include "../push/Push1.hpp"
#include "Shared.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <new>
#include <thread>
#include <vector>

namespace core {

/// What a machine hands to Core with no cable: the first channels of a tape.
enum FreezeShare { FZS_L, FZS_R, FZS_AL, FZS_AR, FZS_BL, FZS_BR, FZS_CL, FZS_CR, FZS_DL, FZS_DR, FZS_COUNT };

enum FreezeState : int {
	FZ_OFF,    // live
	FZ_ASKED,  // a tape asked of the worker
	FZ_ARMED,  // the tape here: waiting for Core's downbeat
	FZ_REC,    // recording (and playing as ever)
	FZ_PLAY,   // FROZEN: the tape plays, the engine is not computed
	FZ_FADE,   // thawing: the tape fades into the engine
};

/// Why it thawed (or why it was refused): the display says it.
enum FreezeWhy : int {
	FZW_NONE,
	FZW_HAND,       // the gesture again, the menu
	FZW_PAD,        // a pad, its pressure, the strip, a pedal
	FZW_ENCODER,    // an encoder turned
	FZW_BUTTON,     // a button that acts
	FZW_SCENE,      // a scene asked, a scene button, another scene playing
	FZW_KNOB,       // a param moved (the mouse, a macro, the console)
	FZW_TEMPO,      // Core's tempo or swing
	FZW_TRANSPORT,  // Play / Stop, back to the start
	FZW_SCALE,      // Core's key or mood
	FZW_CABLE,      // a cable in or out
	FZW_CV,         // a cabled input moved
	FZW_NOTES,      // notes from a driver next door
	FZW_EDIT,       // an edit of the machine (its Undo kept something)
	FZW_RACK,       // the rack: GEN / MUTATE, a transition, ENERGY, FILL, a crossfade
	FZW_LONG,       // the loop did not fit its tape
	FZW_MEMORY,     // no memory for the tape
	FZW_RATE,       // the sample rate changed
	FZW_STOPPED,    // refused: the clock is stopped
	FZW_TOO_LONG,   // refused: the loop is longer than kMaxSeconds
	FZW_VOICE,      // the built-in voice switched
	FZW_LIVE,       // (v6, F1) refused: a route reads a living source (SEVE, RACK LFO, KICK, another machine) or LIANE hits it
	FZW_SEVE,       // (v6, F2) refused: a param of it is a target of SEVE's own
	FZW_FM,         // (fm_wt) the sound of another machine is its FM (RACINE, SPORE: FM From)
	FZW_COUNT
};

inline const char* freezeWhyText(int why) {
	static const char* const kText[FZW_COUNT] = {
	    "",          "by hand",      "a pad",          "an encoder",  "a button", "a scene",       "a knob",
	    "the tempo", "the transport", "the key",       "a cable",     "a CV moved", "notes from outside", "an edit",
	    "the rack",  "the loop was too long", "no memory", "the sample rate", "Play first", "the loop is too long",
	    "the voice", "a live route", "SEVE target", "FM From is on"};
	return why >= 0 && why < FZW_COUNT ? kText[why] : "";
}

/// The tape: `frames` frames of `channels` floats, interleaved.
struct FreezeTape {
	int channels = 0;
	int64_t frames = 0;
	std::vector<float> data;
	FreezeTape(int c, int64_t f) : channels(c), frames(f), data(static_cast<size_t>(c) * static_cast<size_t>(f), 0.f) {}
};

/// A Push event that thaws a frozen machine (its reason), 0 = none. The
/// gesture itself (Select + Record) is the caller's, before this.
inline int freezeEventWhy(const push::PushEvent& e) {
	using T = push::PushEvent::Type;
	using B = push::Button;
	switch (e.type) {
		case T::PadDown:
		case T::PadUp:
		case T::PadPressure:
		case T::ChannelPressure:
		case T::Strip:
		case T::Pedal:
			return FZW_PAD;
		case T::Encoder:
			return e.delta != 0 ? FZW_ENCODER : FZW_NONE;
		case T::LowerButton:
		case T::UpperButton:
			return e.down ? FZW_BUTTON : FZW_NONE;
		case T::SceneButton:
			return e.down ? FZW_SCENE : FZW_NONE;
		case T::Button:
			switch (e.button) {
				// What only shows, moves around or is held for another gesture.
				case B::Shift: case B::Select: case B::Note: case B::Session: case B::Device: case B::Browse:
				case B::User: case B::Left: case B::Right: case B::Up: case B::Down: case B::In: case B::Out:
				case B::OctaveUp: case B::OctaveDown: case B::Track: case B::Clip: case B::Volume: case B::PanSend:
				case B::Master: case B::Metronome: case B::TapTempo: case B::Stop: case B::Play: case B::AddEffect:
				case B::AddTrack: case B::Delete: case B::Duplicate: case B::FixedLength: case B::Automation:
				case B::Quantize: case B::Accent: case B::Scales:
					return FZW_NONE;
				default:
					return FZW_BUTTON;  // New, Undo, Double, Mute, Solo, Repeat, Record...
			}
		default:
			return FZW_NONE;
	}
}

/// What a machine asked to freeze compares at each sample: Core's clock and
/// key, its scene and its note loop, its Undo, its voice, the sample rate.
struct FreezeSeen {
	bool run = false;
	int64_t reset = 0;
	float bpm = 0.f, swing = 0.f;
	int root = 0, mood = 0;
	int pattern = -1, loop = -1;
	uint32_t undo = 0;
	bool voice = true;
	float sampleRate = 0.f;
};
/// Why `now` is not `was` (FZW_NONE: the same sound).
inline int freezeChanged(const FreezeSeen& was, const FreezeSeen& now) {
	if (now.run != was.run || now.reset != was.reset)
		return FZW_TRANSPORT;
	if (now.bpm != was.bpm || now.swing != was.swing)
		return FZW_TEMPO;
	if (now.root != was.root || now.mood != was.mood)
		return FZW_SCALE;
	if (now.pattern != was.pattern || now.loop != was.loop)
		return FZW_SCENE;
	if (now.undo != was.undo)
		return FZW_EDIT;
	if (now.voice != was.voice)
		return FZW_VOICE;
	if (now.sampleRate != was.sampleRate)
		return FZW_RATE;
	return FZW_NONE;
}

/// The length of a loop in ticks: `ticks` of the machine's pattern rounded up
/// to whole bars of Core, kMaxBars at most (1 at least). (lot2012 mesure step 2)
/// The bars are the rack's meter (`barTicks`, 96 in 4/4: as before): a 16-step
/// pattern in 3/4 freezes on 2 bars of 3/4, a 12-step one on 1.
inline int freezeLoopBars(int64_t ticks, int maxBars, int barTicks = meter::ticksPerBar()) {
	if (ticks <= 0)
		return 1;
	const int64_t tpb = barTicks > 0 ? barTicks : kTicksPer16Steps;
	int64_t bars = (ticks + tpb - 1) / tpb;
	return static_cast<int>(bars < 1 ? 1 : (bars > maxBars ? maxBars : bars));
}

inline int64_t freezeGcd(int64_t a, int64_t b) {
	while (b) {
		int64_t t = a % b;
		a = b;
		b = t;
	}
	return a < 0 ? -a : a;
}
/// The least common multiple of two lengths (a polymeter's cycle), capped.
inline int64_t freezeLcm(int64_t a, int64_t b, int64_t cap) {
	if (a <= 0)
		return b;
	if (b <= 0)
		return a;
	int64_t g = freezeGcd(a, b);
	int64_t l = a / g * b;
	return l > cap ? cap : l;
}

// --- (lot0212) the modulations on the tempo in the loop's length ---------------------------
// "I cannot really freeze if a modulation lasts more than the bar": the loop
// held the sequences only. Now it holds too each modulation of the machine on
// Core's tempo that runs (an LFO in divisions of the clock, a modulator of N
// bars, an A:B condition's passes are the sequence's): the common multiple of
// all, in whole bars, kMaxBars at most; past it the display says the length the
// loop had. A modulation in Hz cannot loop on the bars: the sequences' length
// stays, the display says it. Nothing on the tempo runs: the length of before.

/// How far a loop is measured (bars) before kMaxBars cuts it: what the display says.
constexpr int kFreezeMeasureBars = 999;

/// The modulations on the tempo a machine's loop must hold besides its
/// sequences (Instrument::freezeMods, the machines fill it; ModIn::freezeLfos).
struct FreezeMods {
	/// Periods in 1/kSub of Core's tick: a RATE (3/4, 2/3...) times a triplet
	/// or a track's SPEED lands on it.
	static constexpr int64_t kSub = 144;
	static constexpr int64_t kCap = static_cast<int64_t>(kFreezeMeasureBars) * kTicksPer16Steps * kSub;
	int64_t sub = 0;    // the common multiple of the periods, 0 = none
	bool free = false;  // a modulation in Hz runs (not looped exactly)
	/// A modulation of `subTicks` / kSub ticks of Core.
	void period(int64_t subTicks) {
		if (subTicks > 0)
			sub = freezeLcm(sub, subTicks, kCap);
	}
	void ticks(int64_t t) { period(t * kSub); }
	void hz() { free = true; }
	bool any() const { return sub > 0; }
};

/// The ticks the tape asks for: `seq`, the sequences' (freezeLoopTicks), as
/// ever when no modulation on the tempo runs; else the common multiple of its
/// whole bars and the modulations' periods (whole bars itself), measured up
/// to kFreezeMeasureBars.
inline int64_t freezeLoopWith(int64_t seq, const FreezeMods& m, int barTicks = meter::ticksPerBar()) {
	if (m.sub <= 0)
		return seq;
	const int64_t tpb = barTicks > 0 ? barTicks : kTicksPer16Steps;  // the rack's bar (lot2012 mesure)
	int64_t bars = seq <= 0 ? 1 : (seq + tpb - 1) / tpb;
	bars = bars > kFreezeMeasureBars ? kFreezeMeasureBars : bars;
	return freezeLcm(bars * tpb * FreezeMods::kSub, m.sub, FreezeMods::kCap) / FreezeMods::kSub;
}

/// What the display says once FREEZE is asked: `bars` recorded from Core's
/// next bar; the loop asked (`wantedTicks`) longer than that (kMaxBars cut
/// it); a modulation in Hz that does not loop.
inline void freezeAskText(char* out, size_t size, int bars, int64_t wantedTicks, bool freeMod) {
	if (!out || !size)
		return;
	int want = freezeLoopBars(wantedTicks, kFreezeMeasureBars);
	if (want > bars)
		std::snprintf(out, size, "BOUNCE: %d bar%s (the loop is %d%s: cut)", bars, bars == 1 ? "" : "s", want, want >= kFreezeMeasureBars ? "+" : "");
	else if (freeMod)
		std::snprintf(out, size, "BOUNCE: %d bar%s (free LFO: not looped exactly)", bars, bars == 1 ? "" : "s");
	else
		std::snprintf(out, size, "BOUNCE: %d bar%s from Core's next bar, then BOUNCED (a change = live)", bars, bars == 1 ? "" : "s");
}

struct MachineFreeze {
	static constexpr int kMaxBars = 16;
	static constexpr double kMaxSeconds = 64.0;  // the tape: 16 bars down to 60 BPM
	static constexpr float kFadeSeconds = 0.010f;
	static constexpr float kSeamSeconds = 0.020f;

	// --- across threads ------------------------------------------------------------------
	/// The UI (the module's menu): 1 = FREEZE or thaw, taken by process().
	std::atomic<int> menuAsk{0};
	/// What the panel shows: the state, the bars, the bar being recorded.
	std::atomic<int> shownState{FZ_OFF};
	std::atomic<int> shownBars{0};
	std::atomic<int> shownBar{0};
	/// The tape asked: a new number = allocate allocFrames x allocChannels.
	std::atomic<uint32_t> allocAsk{0};
	std::atomic<int64_t> allocFrames{0};
	std::atomic<int> allocChannels{0};
	std::atomic<bool> allocFailed{false};
	std::atomic<FreezeTape*> ready{nullptr};  // worker -> audio
	std::atomic<FreezeTape*> spent{nullptr};  // audio -> worker (to free)
	std::atomic<uint64_t> tapeBytes{0};      // what the tape holds now (the panel, the tests)

	// --- the audio thread ------------------------------------------------------------------
	int state = FZ_OFF;
	FreezeTape* tape = nullptr;
	FreezeTape* spentHeld[4] = {};  // the slot was busy: given at a next sample
	int channels = 0;
	int bars = 0, loopTicks = 0;
	int barTicks = kTicksPer16Steps;  // the rack's bar when FREEZE was asked
	int64_t startTick = -1;
	int64_t loopLen = 0;  // frames of the loop, known on the tick that ends it
	int64_t seam = 0;     // frames past it (the second cycle's start, live)
	int64_t recPos = 0, playPos = 0;
	int64_t cycles = 0;   // cycles played back since FROZEN
	float sampleRate = 48000.f;
	int fadeLen = 0, fadeLeft = 0;
	int why = FZW_NONE;   // the last thaw's (or refusal's) reason
	uint32_t asked = 0;   // the number of the last ask
	// This sample (begin()): where it writes or reads.
	int64_t at_ = -1;
	bool seamOn_ = false;
	int64_t seamAt_ = 0;
	float seamG_ = 0.f, fadeG_ = 1.f;

	MachineFreeze() = default;
	MachineFreeze(const MachineFreeze&) = delete;
	MachineFreeze& operator=(const MachineFreeze&) = delete;
	~MachineFreeze() {
		delete tape;
		for (FreezeTape* t : spentHeld)
			delete t;
		delete ready.exchange(nullptr);
		delete spent.exchange(nullptr);
	}

	bool active() const { return state != FZ_OFF; }
	/// The machine computes nothing of its engine this sample.
	bool engineOff() const { return state == FZ_PLAY; }
	bool frozen() const { return state == FZ_PLAY || state == FZ_FADE; }

	/// Audio thread: FREEZE asked. `loopTicksWanted`: the machine's pattern in
	/// ticks; `extra`: channels past the shares (the machine's taps, then its
	/// cabled outputs). FZW_NONE = asked; else why not (nothing done).
	int ask(int64_t loopTicksWanted, float sr, float bpm, bool running, int extra) {
		if (state != FZ_OFF)
			return FZW_NONE;
		if (!running) {
			why = FZW_STOPPED;
			return FZW_STOPPED;
		}
		sampleRate = sr > 1.f ? sr : 48000.f;
		// (lot2012 mesure) whole bars of the rack's meter, taken on the ask.
		barTicks = meter::ticksPerBar();
		bars = freezeLoopBars(loopTicksWanted, kMaxBars, barTicks);
		loopTicks = bars * barTicks;
		double spt = static_cast<double>(sampleRate) * 60.0 / (static_cast<double>(bpm > 1.f ? bpm : 120.f) * kPPQN);
		double loopFrames = loopTicks * spt;
		if (loopFrames > kMaxSeconds * sampleRate) {
			why = FZW_TOO_LONG;
			return FZW_TOO_LONG;
		}
		channels = FZS_COUNT + (extra > 0 ? extra : 0);
		int64_t frames = static_cast<int64_t>(std::ceil(loopFrames + 2.0 * spt)) + 64 + static_cast<int64_t>(std::ceil(kSeamSeconds * sampleRate));
		allocFailed.store(false, std::memory_order_relaxed);
		allocFrames.store(frames, std::memory_order_relaxed);
		allocChannels.store(channels, std::memory_order_relaxed);
		asked = allocAsk.load(std::memory_order_relaxed) + 1;
		allocAsk.store(asked, std::memory_order_release);
		state = FZ_ASKED;
		why = FZW_NONE;
		startTick = -1;
		loopLen = seam = recPos = playPos = cycles = 0;
		publish();
		return FZW_NONE;
	}

	/// Audio thread: thaw (or give up an ask, a recording).
	void thaw(int reason) {
		if (state == FZ_OFF || state == FZ_FADE)
			return;
		why = reason;
		if (state == FZ_PLAY) {
			fadeLen = std::max(1, static_cast<int>(std::lround(kFadeSeconds * sampleRate)));
			fadeLeft = fadeLen;
			state = FZ_FADE;
			publish();
			return;
		}
		stop();
	}

	/// Audio thread: one tick of Core's clock (running).
	void onTick(int64_t tick) {
		switch (state) {
			case FZ_ARMED:
				if (meter::isBarLine(tick)) {  // the rack's bar line (lot2012 mesure)
					state = FZ_REC;
					startTick = tick;
					recPos = 0;
					loopLen = 0;
					publish();
				}
				break;
			case FZ_REC:
				if (loopLen == 0 && tick >= startTick + loopTicks) {
					loopLen = recPos;
					int64_t s = static_cast<int64_t>(std::lround(kSeamSeconds * sampleRate));
					seam = std::max<int64_t>(1, std::min(s, loopLen / 4));
				}
				if ((tick - startTick) % barTicks == 0)
					publish();
				break;
			case FZ_PLAY:
			case FZ_FADE:
				if (tick > startTick && (tick - startTick) % loopTicks == 0) {
					playPos = 0;
					cycles++;
				}
				break;
			default:
				break;
		}
	}

	/// Audio thread, before the machine's sample: the tape that came, where
	/// this sample writes or reads.
	void begin() {
		for (FreezeTape*& h : spentHeld)
			if (h && !spent.load(std::memory_order_relaxed)) {
				spent.store(h, std::memory_order_release);
				h = nullptr;
			}
		if (state == FZ_OFF) {
			// (a plain load first: no locked exchange at every sample)
			if (ready.load(std::memory_order_relaxed))
				if (FreezeTape* late = ready.exchange(nullptr, std::memory_order_acq_rel))
					give(late);  // given up before it came
			at_ = -1;
			return;
		}
		if (state == FZ_ASKED) {
			if (allocFailed.load(std::memory_order_relaxed)) {
				why = FZW_MEMORY;
				stop();
				return;
			}
			FreezeTape* t = ready.exchange(nullptr, std::memory_order_acq_rel);
			if (t && (t->channels != channels || t->frames < allocFrames.load(std::memory_order_relaxed)))
				give(t), t = nullptr;  // an older ask's
			if (t) {
				tape = t;
				tapeBytes.store(static_cast<uint64_t>(t->data.size()) * sizeof(float), std::memory_order_relaxed);
				state = FZ_ARMED;
				publish();
			}
			at_ = -1;
			return;
		}
		if (state == FZ_ARMED) {
			at_ = -1;
			return;
		}
		if (state == FZ_REC) {
			if (recPos >= tape->frames) {
				why = FZW_LONG;
				stop();
				return;
			}
			at_ = recPos;
			// Past the loop's end (the second cycle's start, live): what is heard
			// fades into the loop's start already, as each later cycle will.
			seamOn_ = loopLen > 0 && recPos >= loopLen;
			if (seamOn_) {
				seamAt_ = recPos - loopLen;
				seamG_ = static_cast<float>(seamAt_) / static_cast<float>(seam);
			}
			return;
		}
		// FZ_PLAY / FZ_FADE: the frame read.
		int64_t p = playPos;
		seamOn_ = p < seam && loopLen + p < tape->frames;
		if (seamOn_)
			seamG_ = static_cast<float>(p) / static_cast<float>(seam);
		at_ = std::min(p, tape->frames - 1);
		if (state == FZ_FADE)
			fadeG_ = 1.f - static_cast<float>(fadeLeft) / static_cast<float>(fadeLen);
	}

	/// Channel `ch` of this sample: `live` is what the machine computed. It
	/// records it, or gives the tape's value instead (or both, fading).
	float tap(int ch, float live) {
		if (at_ < 0 || ch < 0 || ch >= channels)
			return live;
		if (state == FZ_REC) {
			tape->data[static_cast<size_t>(at_ * channels + ch)] = live;
			if (!seamOn_)
				return live;
			float b = tape->data[static_cast<size_t>(seamAt_ * channels + ch)];
			return live == b ? b : live + (b - live) * seamG_;
		}
		float t = read(ch);
		if (state == FZ_PLAY)
			return t;
		return t + (live - t) * fadeG_;  // FZ_FADE
	}
	float read(int ch) const {
		const float* d = tape->data.data();
		float b = d[at_ * channels + ch];
		if (!seamOn_)
			return b;
		float a = d[(loopLen + at_) * channels + ch];
		return a == b ? b : a + (b - a) * seamG_;
	}

	/// Audio thread, after the machine's sample.
	void end() {
		if (state == FZ_REC) {
			recPos++;
			if (loopLen > 0 && recPos >= loopLen + seam) {
				state = FZ_PLAY;
				playPos = seam;  // the second cycle is that far already (it played live)
				cycles = 1;
				publish();
			}
			return;
		}
		if (state == FZ_PLAY)
			playPos++;
		else if (state == FZ_FADE) {
			playPos++;
			if (--fadeLeft <= 0)
				stop();
		}
	}

	void publish() {
		shownState.store(state, std::memory_order_relaxed);
		shownBars.store(bars, std::memory_order_relaxed);
	}
	/// The bar being recorded, from Core's tick (the display).
	int recBar(int64_t tick) const {
		if (state != FZ_REC || startTick < 0)
			return 0;
		int64_t b = (tick - startTick) / barTicks + 1;
		return static_cast<int>(b < 1 ? 1 : (b > bars ? bars : b));
	}

	// --- the worker (any thread but the audio one) ---------------------------------------
	uint32_t served = 0;
	/// The tape asked, allocated; a spent one freed. True: it did something.
	bool service() {
		bool did = false;
		uint32_t a = allocAsk.load(std::memory_order_acquire);
		if (a != served) {
			served = a;
			int64_t f = allocFrames.load(std::memory_order_relaxed);
			int c = allocChannels.load(std::memory_order_relaxed);
			FreezeTape* t = nullptr;
			try {
				t = new FreezeTape(c, f);
			}
			catch (const std::bad_alloc&) {
				t = nullptr;
			}
			if (t)
				delete ready.exchange(t, std::memory_order_acq_rel);
			else
				allocFailed.store(true, std::memory_order_relaxed);
			did = true;
		}
		if (FreezeTape* s = spent.exchange(nullptr, std::memory_order_acq_rel)) {
			delete s;
			did = true;
		}
		return did;
	}

private:
	void give(FreezeTape* t) {
		if (!t)
			return;
		FreezeTape* expected = nullptr;
		if (spent.compare_exchange_strong(expected, t, std::memory_order_acq_rel))
			return;
		for (FreezeTape*& h : spentHeld)
			if (!h) {
				h = t;
				return;
			}
		// Never: two tapes at most exist for one freeze (the one it had, a late
		// one), and nothing is freed on the audio thread.
	}
	void stop() {
		give(tape);
		tape = nullptr;
		tapeBytes.store(0, std::memory_order_relaxed);
		state = FZ_OFF;
		at_ = -1;
		fadeLeft = 0;
		publish();
	}
};

/// The thread that allocates and frees the tapes of every machine (a look
/// every 5 ms). It runs while one machine at least is registered: started by
/// the first add(), stopped by the last remove() (the UI thread, never the
/// audio one).
struct FreezeWorker {
	static FreezeWorker& get() {
		static FreezeWorker w;
		return w;
	}
	void add(MachineFreeze* f) {
		std::lock_guard<std::mutex> lock(mu_);
		if (std::find(list_.begin(), list_.end(), f) != list_.end())
			return;
		list_.push_back(f);
		if (!thread_.joinable()) {
			stop_ = false;
			thread_ = std::thread([this] { run(); });
		}
	}
	void remove(MachineFreeze* f) {
		std::thread done;
		{
			std::lock_guard<std::mutex> lock(mu_);
			list_.erase(std::remove(list_.begin(), list_.end(), f), list_.end());
			if (list_.empty() && thread_.joinable()) {
				stop_ = true;
				done = std::move(thread_);
			}
		}
		if (done.joinable())
			done.join();
	}
	~FreezeWorker() {
		std::thread done;
		{
			std::lock_guard<std::mutex> lock(mu_);
			list_.clear();
			stop_ = true;
			done = std::move(thread_);
		}
		if (done.joinable())
			done.join();
	}

private:
	std::mutex mu_;
	std::vector<MachineFreeze*> list_;
	std::thread thread_;
	bool stop_ = false;
	void run() {
		for (;;) {
			{
				std::lock_guard<std::mutex> lock(mu_);
				if (stop_)
					return;
				for (MachineFreeze* f : list_)
					f->service();
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
	}
};

/// The values a frozen machine watches (its params, its cabled inputs): a
/// copy taken once, then a few compared at each sample (round robin).
struct FreezeWatch {
	std::vector<float> was;
	size_t next = 0;
	/// Off the audio thread: room for `n` values.
	void reserve(size_t n) {
		if (was.size() < n)
			was.assign(n, 0.f);
	}
	/// Audio thread: the copy (n <= the room).
	template <class Get>
	void take(size_t n, Get get) {
		n = std::min(n, was.size());
		for (size_t i = 0; i < n; i++)
			was[i] = get(i);
		next = 0;
	}
	/// Audio thread: `count` of them compared; true = one moved.
	template <class Get>
	bool moved(size_t n, size_t count, Get get) {
		n = std::min(n, was.size());
		if (n == 0)
			return false;
		for (size_t k = 0; k < count && k < n; k++) {
			if (next >= n)
				next = 0;
			float v = get(next);
			if (!(v == was[next]) && !(v != v && was[next] != was[next]))
				return true;
			next++;
		}
		return false;
	}
};

}  // namespace core
